// Command line front end for UpdateVerifier, used to check that the C++ side
// and builds/sign_release/sign_release.py agree on the .sig format.
//
//   updateverify <payload> <signature.sig> <public key, PEM/DER>
//   updateverify <payload> <signature.sig> --embedded
//
// The public key may be either the DER SubjectPublicKeyInfo that openssl writes
// or the raw 65 byte uncompressed point that gets compiled into the game.
// `--embedded` skips the key argument and asks exactly what the game asks, which
// is how a release signature is checked before it is published.

#include <QCoreApplication>
#include <QFile>
#include <QTextStream>

#include "updateverifier.h"

static QByteArray readAll(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return QByteArray();
    return file.readAll();
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QTextStream out(stdout);

    const QStringList args = QCoreApplication::arguments();
    if (args.size() != 4) {
        out << "usage: updateverify <payload> <signature.sig> <public key | --embedded>\n";
        return 2;
    }

    const QByteArray payload = readAll(args.at(1));
    const QByteArray signature = readAll(args.at(2));

    if (signature.size() != UpdateVerifier::SignatureSize) {
        out << "FAIL signature is " << signature.size() << " bytes, expected "
            << UpdateVerifier::SignatureSize << "\n";
        return 1;
    }

    if (args.at(3) == QLatin1String("--embedded")) {
        const int key = UpdateVerifier::matchingKey(payload, signature);
        out << (key >= 0 ? "OK  " : "FAIL") << " " << payload.size() << " bytes, embedded key "
            << (key >= 0 ? UpdateVerifier::keyName(key) : QString("none"))
            << (UpdateVerifier::keysConfigured() ? "" : " (no key configured in this build)")
            << "\n";
        return key >= 0 ? 0 : 1;
    }

    QByteArray public_key = readAll(args.at(3));

    // A DER SubjectPublicKeyInfo ends with the uncompressed point.
    if (public_key.size() > UpdateVerifier::PublicKeySize)
        public_key = public_key.right(UpdateVerifier::PublicKeySize);

    if (public_key.size() != UpdateVerifier::PublicKeySize) {
        out << "FAIL public key is " << public_key.size() << " bytes, expected "
            << UpdateVerifier::PublicKeySize << "\n";
        return 1;
    }

    const bool ok = UpdateVerifier::verifyWithKey(payload, signature, public_key);
    out << (ok ? "OK  " : "FAIL") << " " << payload.size() << " bytes, signature "
        << signature.size() << " bytes\n";
    return ok ? 0 : 1;
}
