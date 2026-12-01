#pragma once

#include <QString>

class IPasswordHasher
{
public:
    virtual ~IPasswordHasher() = default;

    virtual QString generateSalt() const = 0;
    virtual QString hash(const QString& password, const QString& salt) const = 0;
    virtual bool verify(const QString& password, const QString& salt,
                        const QString& expectedHash) const = 0;
};

class Sha256PasswordHasher : public IPasswordHasher
{
public:
    explicit Sha256PasswordHasher(int iterations = DefaultIterations);

    QString generateSalt() const override;
    QString hash(const QString& password, const QString& salt) const override;
    bool verify(const QString& password, const QString& salt,
                const QString& expectedHash) const override;

    static constexpr int DefaultIterations = 10000;
    static constexpr int SaltBytes = 16;

private:
    int m_iterations;
};
