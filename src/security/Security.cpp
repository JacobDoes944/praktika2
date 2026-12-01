#include "security/Security.h"

#include <QByteArray>
#include <QCryptographicHash>
#include <QRandomGenerator>

Sha256PasswordHasher::Sha256PasswordHasher(int iterations)
    : m_iterations(iterations < 1 ? 1 : iterations)
{
}

QString Sha256PasswordHasher::generateSalt() const
{
    QByteArray bytes(SaltBytes, Qt::Uninitialized);
    for (int i = 0; i < bytes.size(); ++i)
        bytes[i] = static_cast<char>(QRandomGenerator::system()->bounded(256));
    return QString::fromLatin1(bytes.toHex());
}

QString Sha256PasswordHasher::hash(const QString& password, const QString& salt) const
{
    const QByteArray data = (salt + password).toUtf8();
    QByteArray digest = QCryptographicHash::hash(data, QCryptographicHash::Sha256);
    for (int i = 1; i < m_iterations; ++i)
        digest = QCryptographicHash::hash(digest + data, QCryptographicHash::Sha256);
    return QString::fromLatin1(digest.toHex());
}

bool Sha256PasswordHasher::verify(const QString& password, const QString& salt,
                                  const QString& expectedHash) const
{
    const QByteArray actual = hash(password, salt).toLatin1();
    const QByteArray expected = expectedHash.toLatin1();
    if (actual.size() != expected.size())
        return false;

    unsigned char difference = 0;
    for (int i = 0; i < actual.size(); ++i)
        difference |= static_cast<unsigned char>(actual[i] ^ expected[i]);
    return difference == 0;
}
