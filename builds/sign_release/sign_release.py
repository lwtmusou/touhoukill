#!/usr/bin/env python3
"""Release signing helper for QSanguosha updates.

Signature scheme (must match UpdateVerifier in the game):

    ECDSA over SHA-256, NIST P-256 (prime256v1)
    .sig file = 64 raw bytes, r || s, 32 bytes each, big-endian
    no header, no key id, no ASN.1

Only the openssl command line tool is required, no Python crypto package.

Usage:
    sign_release.py keygen --name alice --out keys/
    sign_release.py sign   --key keys/alice.pem UpdatePack.7z UpdateScript.lua ...
    sign_release.py verify --pub keys/alice.pub.der UpdatePack.7z UpdatePack.7z.sig
    sign_release.py selftest

`keygen` prints the C array to paste into src/core/updateverifier.cpp.
"""

import argparse
import os
import subprocess
import sys
import tempfile

OPENSSL = os.environ.get("OPENSSL", "openssl")
SIG_SIZE = 64


def run(args, **kwargs):
    return subprocess.run(args, check=True, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE, **kwargs)


def der_read_tlv(data, offset):
    """Return (tag, value_start, value_length) for one DER TLV."""
    tag = data[offset]
    length = data[offset + 1]
    offset += 2
    if length & 0x80:
        count = length & 0x7F
        length = int.from_bytes(data[offset:offset + count], "big")
        offset += count
    return tag, offset, length


def der_signature_to_raw(der):
    """ECDSA-Sig-Value SEQUENCE { r INTEGER, s INTEGER } -> r||s, 32 bytes each."""
    tag, start, length = der_read_tlv(der, 0)
    if tag != 0x30:
        raise ValueError("signature is not a DER SEQUENCE")

    tag, r_start, r_len = der_read_tlv(der, start)
    if tag != 0x02:
        raise ValueError("r is not a DER INTEGER")
    tag, s_start, s_len = der_read_tlv(der, r_start + r_len)
    if tag != 0x02:
        raise ValueError("s is not a DER INTEGER")

    r = der[r_start:r_start + r_len].lstrip(b"\x00")
    s = der[s_start:s_start + s_len].lstrip(b"\x00")
    if len(r) > 32 or len(s) > 32:
        raise ValueError("r or s does not fit in 32 bytes")

    return r.rjust(32, b"\x00") + s.rjust(32, b"\x00")


def raw_to_der_signature(raw):
    """r||s -> DER SEQUENCE, needed only when handing the signature back to openssl."""
    if len(raw) != SIG_SIZE:
        raise ValueError("raw signature must be 64 bytes")

    def integer(chunk):
        value = chunk.lstrip(b"\x00") or b"\x00"
        if value[0] & 0x80:
            value = b"\x00" + value
        return b"\x02" + bytes([len(value)]) + value

    body = integer(raw[:32]) + integer(raw[32:])
    return b"\x30" + bytes([len(body)]) + body


def cmd_keygen(args):
    os.makedirs(args.out, exist_ok=True)
    priv = os.path.join(args.out, args.name + ".pem")
    pub_der = os.path.join(args.out, args.name + ".pub.der")

    run([OPENSSL, "ecparam", "-name", "prime256v1", "-genkey", "-noout", "-out", priv])
    run([OPENSSL, "ec", "-in", priv, "-pubout", "-outform", "DER", "-out", pub_der])

    key = open(pub_der, "rb").read()[-65:]
    if key[0] != 0x04:
        raise SystemExit("unexpected public key encoding, expected uncompressed point")

    print("private key: %s  (keep offline, never commit)" % priv)
    print("public key : %s" % pub_der)
    print()
    print("paste into src/core/updateverifier.cpp:")
    print()
    print("    {%s}," % ", ".join("0x%02x" % b for b in key))
    return 0


def sign_one(key, path):
    with tempfile.TemporaryDirectory() as tmp:
        der_path = os.path.join(tmp, "sig.der")
        run([OPENSSL, "dgst", "-sha256", "-sign", key, "-out", der_path, path])
        raw = der_signature_to_raw(open(der_path, "rb").read())

    out = path + ".sig"
    with open(out, "wb") as fp:
        fp.write(raw)
    return out


def cmd_sign(args):
    if not os.path.isfile(args.key):
        raise SystemExit("private key not found: %s" % args.key)

    for path in args.files:
        out = sign_one(args.key, path)
        print("%s -> %s (%d bytes)" % (path, out, os.path.getsize(out)))
    return 0


def verify_one(pub_der, path, sig_path):
    # pub_der is the SubjectPublicKeyInfo file openssl wrote; the game embeds the
    # trailing 65-byte uncompressed point of it.
    key = open(pub_der, "rb").read()[-65:]
    if key[0] != 0x04:
        return False, "public key is not an uncompressed P-256 point"

    raw = open(sig_path, "rb").read()
    if len(raw) != SIG_SIZE:
        return False, "signature is %d bytes, expected %d" % (len(raw), SIG_SIZE)

    with tempfile.TemporaryDirectory() as tmp:
        der_path = os.path.join(tmp, "sig.der")
        with open(der_path, "wb") as fp:
            fp.write(raw_to_der_signature(raw))

        result = subprocess.run([OPENSSL, "dgst", "-sha256", "-verify", pub_der,
                                 "-keyform", "DER", "-signature", der_path, path],
                                stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if result.returncode != 0:
        return False, result.stderr.decode("utf-8", "replace").strip()
    return True, os.path.basename(path)


def cmd_verify(args):
    ok, detail = verify_one(args.pub, args.file, args.sig)
    print(("OK   %s" % args.file) if ok else ("FAIL %s: %s" % (args.file, detail)))
    return 0 if ok else 1


def cmd_selftest(args):
    """Sign a few payloads with a throwaway key and check every edge we care about."""
    with tempfile.TemporaryDirectory() as tmp:
        name = os.path.join(tmp, "self")
        run([OPENSSL, "ecparam", "-name", "prime256v1", "-genkey", "-noout", "-out", name + ".pem"])
        run([OPENSSL, "ec", "-in", name + ".pem", "-pubout", "-outform", "DER", "-out", name + ".pub.der"])

        cases = {
            "empty": b"",
            "one byte": b"x",
            "json like": b'{"Base":{"LatestVersion":"0.10.12"}}\n',
            "blockish": bytes(range(256)) * 400,
        }
        failures = 0
        for label, payload in cases.items():
            path = os.path.join(tmp, "payload.bin")
            open(path, "wb").write(payload)
            sig = sign_one(name + ".pem", path)
            ok, detail = verify_one(name + ".pub.der", path, sig)
            print("%-10s signed %d bytes, verify %s" % (label, len(payload), "OK" if ok else detail))
            failures += 0 if ok else 1

            # A single flipped bit must be rejected.
            raw = bytearray(open(sig, "rb").read())
            raw[10] ^= 0x01
            open(sig, "wb").write(bytes(raw))
            ok, _ = verify_one(name + ".pub.der", path, sig)
            print("%-10s tampered signature rejected: %s" % (label, "yes" if not ok else "NO"))
            failures += 0 if not ok else 1

    print("selftest %s" % ("passed" if failures == 0 else "FAILED"))
    return 0 if failures == 0 else 1


def main():
    parser = argparse.ArgumentParser(description="Sign QSanguosha update artefacts")
    sub = parser.add_subparsers(dest="command", required=True)

    p = sub.add_parser("keygen", help="generate a P-256 key pair")
    p.add_argument("--name", required=True)
    p.add_argument("--out", default=".")
    p.set_defaults(func=cmd_keygen)

    p = sub.add_parser("sign", help="write <file>.sig next to each file")
    p.add_argument("--key", required=True, help="private key in PEM")
    p.add_argument("files", nargs="+")
    p.set_defaults(func=cmd_sign)

    p = sub.add_parser("verify", help="check one signature")
    p.add_argument("--pub", required=True, help="public key, DER or PEM")
    p.add_argument("file")
    p.add_argument("sig")
    p.set_defaults(func=cmd_verify)

    p = sub.add_parser("selftest", help="sign and verify throwaway payloads")
    p.set_defaults(func=cmd_selftest)

    args = parser.parse_args()
    return args.func(args)


if __name__ == "__main__":
    sys.exit(main())
