#ifndef UPDATEVERIFIER_H
#define UPDATEVERIFIER_H

#include <QByteArray>
#include <QString>

// Signature scheme used by the auto-updater.
//
//   algorithm  ECDSA over SHA-256, NIST P-256 (prime256v1)
//   .sig body  exactly 64 bytes: r || s, 32 bytes each, big-endian
//   .sig file  the body and nothing else: no header, no key id, no ASN.1
//   payload    the raw bytes of the file being signed, never a re-serialised
//              form (re-encoding JSON would change the bytes and break it)
//
// Any one of the three release keys is enough to accept a signature, so a
// release can be signed by whoever is available. The keys are compiled into
// the executable; there is no key id in the file, so all of them are tried.
class UpdateVerifier
{
public:
    enum {
        SignatureSize = 64,
        PublicKeySize = 65,   // 0x04 || X || Y, uncompressed
        KeyCount = 3
    };

    // True when `signature` is a valid signature over `payload` by any release key.
    static bool verify(const QByteArray &payload, const QByteArray &signature);

    // Index into the release key table of the key that signed, or -1. Logging only.
    static int matchingKey(const QByteArray &payload, const QByteArray &signature);

    // Entry point for the release script's self check and for tests, where the
    // key is not one of the embedded ones. `public_key` must be 65 bytes.
    static bool verifyWithKey(const QByteArray &payload, const QByteArray &signature,
                              const QByteArray &public_key);

    // Human readable name of a release key, empty for an out of range index.
    static QString keyName(int index);

    // False while the release keys are still zero-filled placeholders. The
    // updater refuses to trust anything in that state.
    static bool keysConfigured();
};

#endif // UPDATEVERIFIER_H
