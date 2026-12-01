#pragma once

#include <QString>
#include <stdexcept>
#include <QtGlobal>
#include <QDate>

class AppException : public std::runtime_error
{
public:
    explicit AppException(const QString& userMessage)
        : std::runtime_error(userMessage.toStdString())
        , m_userMessage(userMessage)
    {
    }

    const QString& userMessage() const noexcept { return m_userMessage; }

private:
    QString m_userMessage;
};

class ValidationException : public AppException
{
public:
    using AppException::AppException;
};

class BusinessRuleException : public AppException
{
public:
    using AppException::AppException;
};

class PermissionDeniedException : public AppException
{
public:
    using AppException::AppException;
};

class AuthenticationException : public AppException
{
public:
    using AppException::AppException;
};

class NotFoundException : public AppException
{
public:
    using AppException::AppException;
};

class DatabaseException : public AppException
{
public:
    DatabaseException(const QString& userMessage, const QString& technicalDetails)
        : AppException(userMessage)
        , m_technicalDetails(technicalDetails)
    {
    }

    const QString& technicalDetails() const noexcept { return m_technicalDetails; }

private:
    QString m_technicalDetails;
};

class Money
{
public:
    Money() = default;

    static Money fromCents(qint64 cents);
    static Money fromDouble(double euros);

    qint64 cents() const { return m_cents; }
    double toDouble() const { return static_cast<double>(m_cents) / 100.0; }

    bool isZero() const { return m_cents == 0; }
    bool isPositive() const { return m_cents > 0; }
    bool isNegative() const { return m_cents < 0; }

    Money percent(double percent) const;

    QString toString() const;
    QString toPlainString() const;

    Money operator+(const Money& other) const { return Money(m_cents + other.m_cents); }
    Money operator-(const Money& other) const { return Money(m_cents - other.m_cents); }
    Money operator*(qint64 factor) const { return Money(m_cents * factor); }
    Money& operator+=(const Money& other) { m_cents += other.m_cents; return *this; }
    Money& operator-=(const Money& other) { m_cents -= other.m_cents; return *this; }

    bool operator==(const Money& other) const { return m_cents == other.m_cents; }
    bool operator!=(const Money& other) const { return m_cents != other.m_cents; }
    bool operator<(const Money& other) const { return m_cents < other.m_cents; }
    bool operator<=(const Money& other) const { return m_cents <= other.m_cents; }
    bool operator>(const Money& other) const { return m_cents > other.m_cents; }
    bool operator>=(const Money& other) const { return m_cents >= other.m_cents; }

private:
    explicit Money(qint64 cents) : m_cents(cents) {}

    qint64 m_cents = 0;
};

class DateRange
{
public:
    DateRange(const QDate& start, const QDate& end);

    const QDate& start() const { return m_start; }
    const QDate& end() const { return m_end; }
    QDate lastDay() const { return m_end.addDays(-1); }

    int days() const;
    bool overlaps(const DateRange& other) const;
    bool contains(const QDate& date) const;

    QString toString() const;

private:
    QDate m_start;
    QDate m_end;
};

enum class MemberStatus { Active, Suspended, Blocked };
enum class SubscriptionStatus { Active, Completed, Cancelled };

inline QString toDbString(MemberStatus status)
{
    switch (status) {
    case MemberStatus::Active:    return QStringLiteral("Active");
    case MemberStatus::Suspended: return QStringLiteral("Suspended");
    case MemberStatus::Blocked:   return QStringLiteral("Blocked");
    }
    return {};
}

inline QString displayName(MemberStatus status)
{
    switch (status) {
    case MemberStatus::Active:    return QStringLiteral("Aktyvus");
    case MemberStatus::Suspended: return QStringLiteral("Sustabdytas");
    case MemberStatus::Blocked:   return QStringLiteral("Užblokuotas");
    }
    return {};
}

inline MemberStatus memberStatusFromDb(const QString& text)
{
    if (text == QLatin1String("Active"))    return MemberStatus::Active;
    if (text == QLatin1String("Suspended")) return MemberStatus::Suspended;
    if (text == QLatin1String("Blocked"))   return MemberStatus::Blocked;
    throw ValidationException(QStringLiteral("Nežinomas nario statusas: %1").arg(text));
}

inline QString toDbString(SubscriptionStatus status)
{
    switch (status) {
    case SubscriptionStatus::Active:    return QStringLiteral("Active");
    case SubscriptionStatus::Completed: return QStringLiteral("Completed");
    case SubscriptionStatus::Cancelled: return QStringLiteral("Cancelled");
    }
    return {};
}

inline QString displayName(SubscriptionStatus status)
{
    switch (status) {
    case SubscriptionStatus::Active:    return QStringLiteral("Aktyvi");
    case SubscriptionStatus::Completed: return QStringLiteral("Užbaigta");
    case SubscriptionStatus::Cancelled: return QStringLiteral("Atšaukta");
    }
    return {};
}

inline SubscriptionStatus subscriptionStatusFromDb(const QString& text)
{
    if (text == QLatin1String("Active"))    return SubscriptionStatus::Active;
    if (text == QLatin1String("Completed")) return SubscriptionStatus::Completed;
    if (text == QLatin1String("Cancelled")) return SubscriptionStatus::Cancelled;
    throw ValidationException(QStringLiteral("Nežinoma narystės būsena: %1").arg(text));
}

namespace Validation {

QString emailPattern();
QString phonePattern();
QString usernamePattern();
QString personNamePattern();

bool isValidEmail(const QString& email);
bool isValidPhone(const QString& phone);
bool isValidUsername(const QString& username);
bool isValidPersonName(const QString& name);

QString passwordProblem(const QString& password);

}
