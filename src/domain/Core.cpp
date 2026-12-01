#include "domain/Core.h"

#include <QChar>
#include <cstdlib>
#include <QRegularExpression>

Money Money::fromCents(qint64 cents)
{
    return Money(cents);
}

Money Money::fromDouble(double euros)
{
    return Money(qRound64(euros * 100.0));
}

Money Money::percent(double percent) const
{
    return Money(qRound64(static_cast<double>(m_cents) * percent / 100.0));
}

QString Money::toString() const
{
    const qint64 absolute = m_cents < 0 ? -m_cents : m_cents;
    const QString sign = m_cents < 0 ? QStringLiteral("-") : QString();
    return QStringLiteral("%1%2,%3 €")
        .arg(sign)
        .arg(absolute / 100)
        .arg(absolute % 100, 2, 10, QChar('0'));
}

QString Money::toPlainString() const
{
    const qint64 absolute = m_cents < 0 ? -m_cents : m_cents;
    const QString sign = m_cents < 0 ? QStringLiteral("-") : QString();
    return QStringLiteral("%1%2.%3")
        .arg(sign)
        .arg(absolute / 100)
        .arg(absolute % 100, 2, 10, QChar('0'));
}

DateRange::DateRange(const QDate& start, const QDate& end)
    : m_start(start)
    , m_end(end)
{
    if (!m_start.isValid() || !m_end.isValid())
        throw ValidationException(QStringLiteral("Nurodyta neteisinga data."));
    if (m_end <= m_start)
        throw ValidationException(QStringLiteral("Pabaigos data turi būti vėlesnė už pradžios datą."));
}

int DateRange::days() const
{
    return static_cast<int>(m_start.daysTo(m_end));
}

bool DateRange::overlaps(const DateRange& other) const
{
    return m_start < other.m_end && other.m_start < m_end;
}

bool DateRange::contains(const QDate& date) const
{
    return date >= m_start && date < m_end;
}

QString DateRange::toString() const
{
    return QStringLiteral("%1 – %2")
        .arg(m_start.toString(Qt::ISODate), lastDay().toString(Qt::ISODate));
}

namespace {

bool matchesWhole(const QString& pattern, const QString& text)
{
    const QRegularExpression re(QRegularExpression::anchoredPattern(pattern));
    return re.match(text).hasMatch();
}

}

namespace Validation {

QString emailPattern()
{
    return QStringLiteral("[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\\.[A-Za-z]{2,}");
}

QString phonePattern()
{
    return QStringLiteral("\\+?[0-9]{8,15}");
}

QString usernamePattern()
{
    return QStringLiteral("[A-Za-z0-9_.]{3,30}");
}

QString personNamePattern()
{
    return QStringLiteral("\\p{L}[\\p{L} '-]{1,49}");
}

bool isValidEmail(const QString& email)        { return matchesWhole(emailPattern(), email.trimmed()); }
bool isValidPhone(const QString& phone)        { return matchesWhole(phonePattern(), phone.trimmed()); }
bool isValidUsername(const QString& username)  { return matchesWhole(usernamePattern(), username); }
bool isValidPersonName(const QString& name)    { return matchesWhole(personNamePattern(), name.trimmed()); }

QString passwordProblem(const QString& password)
{
    if (password.length() < 8)
        return QStringLiteral("Slaptažodis turi būti bent 8 simbolių.");

    bool hasLetter = false;
    bool hasDigit = false;
    for (const QChar ch : password) {
        hasLetter = hasLetter || ch.isLetter();
        hasDigit = hasDigit || ch.isDigit();
    }
    if (!hasLetter || !hasDigit)
        return QStringLiteral("Slaptažodyje turi būti bent viena raidė ir vienas skaitmuo.");
    return {};
}

}
