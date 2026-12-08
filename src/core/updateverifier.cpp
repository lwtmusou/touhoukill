#include "updateverifier.h"

#include <QDebug>

#include "crypto/p256.h"

namespace {

// Release public keys, 65 bytes each: 0x04 || X || Y.
//
// ALL THREE ARE PLACEHOLDERS RIGHT NOW. A zero-filled slot is treated as "no
// key", so verification fails until they are replaced with the real keys by
// whoever holds the private halves. The pairing private keys must never enter
// this repository.
const unsigned char kReleaseKeys[UpdateVerifier::KeyCount][UpdateVerifier::PublicKeySize] = {
    {0x00},   // slot 1, Fsu0413
    {0x00},   // slot 2, MataraOkina
    {0x00},   // slot 3, lwtmusou
};

const char *const kReleaseKeyNames[UpdateVerifier::KeyCount] = {
    "release-1",
    "release-2",
    "release-3",
};

bool isKeyConfigured(const unsigned char *key)
{
    for (int i = 0; i < UpdateVerifier::PublicKeySize; ++i) {
        if (key[i] != 0x00)
            return true;
    }
    return false;
}

} // namespace

bool UpdateVerifier::verifyWithKey(const QByteArray &payload, const QByteArray &signature,
                                   const QByteArray &public_key)
{
    if (signature.size() != SignatureSize || public_key.size() != PublicKeySize)
        return false;

    // p256_verify() takes non-const pointers, it does not write through them.
    uint8_t *message = reinterpret_cast<uint8_t *>(const_cast<char *>(payload.constData()));
    uint8_t *sig = reinterpret_cast<uint8_t *>(const_cast<char *>(signature.constData()));
    const uint8_t *key = reinterpret_cast<const uint8_t *>(public_key.constData());

    return p256_verify(message, static_cast<size_t>(payload.size()), sig, key) == P256_SUCCESS;
}

int UpdateVerifier::matchingKey(const QByteArray &payload, const QByteArray &signature)
{
    for (int i = 0; i < KeyCount; ++i) {
        if (!isKeyConfigured(kReleaseKeys[i]))
            continue;

        const QByteArray key(reinterpret_cast<const char *>(kReleaseKeys[i]), PublicKeySize);
        if (verifyWithKey(payload, signature, key))
            return i;
    }
    return -1;
}

bool UpdateVerifier::verify(const QByteArray &payload, const QByteArray &signature)
{
    if (!keysConfigured()) {
        qWarning() << "update: no release key is configured, refusing to trust anything";
        return false;
    }
    return matchingKey(payload, signature) >= 0;
}

QString UpdateVerifier::keyName(int index)
{
    if (index < 0 || index >= KeyCount)
        return QString();
    return QString::fromLatin1(kReleaseKeyNames[index]);
}

bool UpdateVerifier::keysConfigured()
{
    for (int i = 0; i < KeyCount; ++i) {
        if (isKeyConfigured(kReleaseKeys[i]))
            return true;
    }
    return false;
}
