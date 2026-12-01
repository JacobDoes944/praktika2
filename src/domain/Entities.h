#pragma once

#include "domain/Core.h"

#include <QDate>
#include <QString>
#include <optional>
#include <vector>

class Member
{
public:
    Member() = default;

    int id() const { return m_id; }
    void setId(int id) { m_id = id; }

    const QString& firstName() const { return m_firstName; }
    void setFirstName(const QString& firstName);
    const QString& lastName() const { return m_lastName; }
    void setLastName(const QString& lastName);
    QString fullName() const { return m_firstName + QLatin1Char(' ') + m_lastName; }

    const QString& email() const { return m_email; }
    void setEmail(const QString& email);
    const QString& phone() const { return m_phone; }
    void setPhone(const QString& phone);

    const QDate& birthDate() const { return m_birthDate; }
    void setBirthDate(const QDate& birthDate, const QDate& today = QDate::currentDate());

    const QDate& healthCertValidUntil() const { return m_healthCertValidUntil; }
    void setHealthCertValidUntil(const QDate& validUntil) { m_healthCertValidUntil = validUntil; }
    bool hasHealthCert() const { return m_healthCertValidUntil.isValid(); }

    MemberStatus status() const { return m_status; }
    void setStatus(MemberStatus status) { m_status = status; }

    const QDate& registeredAt() const { return m_registeredAt; }
    void setRegisteredAt(const QDate& date) { m_registeredAt = date; }
    int yearsInClub(const QDate& onDate) const;

    QString eligibilityProblem(const DateRange& period) const;
    bool isEligibleFor(const DateRange& period) const { return eligibilityProblem(period).isEmpty(); }

    static constexpr int MinimumAge = 14;

private:
    int m_id = 0;
    QString m_firstName;
    QString m_lastName;
    QString m_email;
    QString m_phone;
    QDate m_birthDate;
    QDate m_healthCertValidUntil;
    MemberStatus m_status = MemberStatus::Active;
    QDate m_registeredAt = QDate::currentDate();
};

class Service
{
public:
    Service() = default;
    Service(int id, const QString& name, const Money& pricePerDay,
            const QString& description = {}, bool isActive = true);

    int id() const { return m_id; }
    void setId(int id) { m_id = id; }

    const QString& name() const { return m_name; }
    void setName(const QString& name);

    const QString& description() const { return m_description; }
    void setDescription(const QString& description) { m_description = description.trimmed(); }

    Money pricePerDay() const { return m_pricePerDay; }
    void setPricePerDay(const Money& price);

    bool isActive() const { return m_isActive; }
    void setActive(bool active) { m_isActive = active; }

private:
    int m_id = 0;
    QString m_name;
    QString m_description;
    Money m_pricePerDay = Money::fromCents(1);
    bool m_isActive = true;
};

struct SubscriptionServiceLine
{
    int serviceId = 0;
    QString serviceName;
    Money price;
};

class Subscription
{
public:
    Subscription(int memberId, int planId, int createdByUserId, const DateRange& period,
                 const Money& preliminaryPrice,
                 std::vector<SubscriptionServiceLine> services = {});

    int id() const { return m_id; }
    void setId(int id) { m_id = id; }

    int memberId() const { return m_memberId; }
    int planId() const { return m_planId; }
    int createdByUserId() const { return m_createdByUserId; }
    const DateRange& period() const { return m_period; }
    const std::vector<SubscriptionServiceLine>& services() const { return m_services; }

    SubscriptionStatus status() const { return m_status; }
    Money preliminaryPrice() const { return m_preliminaryPrice; }
    Money servicesTotal() const;

    const QDate& paidDate() const { return m_paidDate; }
    const QDate& actualEndDate() const { return m_actualEndDate; }
    Money lateFee() const { return m_lateFee; }
    Money discount() const { return m_discount; }
    std::optional<Money> finalPrice() const { return m_finalPrice; }

    bool isActive() const { return m_status == SubscriptionStatus::Active; }
    bool isActiveOn(const QDate& date) const { return isActive() && m_period.contains(date); }
    bool isExpired(const QDate& today) const { return isActive() && today >= m_period.end(); }

    void complete(const QDate& actualEndDate, const QDate& paidDate,
                  const Money& lateFee, const Money& discount);
    void cancel(const QDate& today);

    void restoreState(SubscriptionStatus status, const QDate& paidDate, const QDate& actualEndDate,
                      const Money& lateFee, const Money& discount,
                      std::optional<Money> finalPrice);

private:
    int m_id = 0;
    int m_memberId = 0;
    int m_planId = 0;
    int m_createdByUserId = 0;
    DateRange m_period;
    SubscriptionStatus m_status = SubscriptionStatus::Active;
    Money m_preliminaryPrice;
    QDate m_paidDate;
    QDate m_actualEndDate;
    Money m_lateFee;
    Money m_discount;
    std::optional<Money> m_finalPrice;
    std::vector<SubscriptionServiceLine> m_services;
};
