#pragma once

#include "domain/Core.h"

#include <QString>
#include <memory>
#include <QStringList>

class Membership
{
public:
    virtual ~Membership() = default;

    int id() const { return m_id; }
    void setId(int id) { m_id = id; }

    const QString& name() const { return m_name; }
    void setName(const QString& name);

    const QString& description() const { return m_description; }
    void setDescription(const QString& description) { m_description = description.trimmed(); }

    Money basePrice() const { return m_basePrice; }
    void setBasePrice(const Money& price);

    bool isActive() const { return m_isActive; }
    void setActive(bool active) { m_isActive = active; }

    void validatePeriod(const DateRange& period) const;

    virtual Money calculateBasePrice(int days) const = 0;
    virtual QString typeName() const = 0;
    virtual QString typeDisplayName() const = 0;
    virtual QString pricingRule() const = 0;
    virtual int minDays() const = 0;
    virtual int maxDays() const = 0;
    virtual std::unique_ptr<Membership> clone() const = 0;

    virtual int serviceDiscountPercent() const { return 0; }

protected:
    Membership(int id, const QString& name, const Money& basePrice,
               const QString& description, bool isActive);
    Membership(const Membership&) = default;
    Membership& operator=(const Membership&) = default;

    static qint64 periodsStarted(int days, int periodDays);
    void requirePositiveDays(int days) const;

private:
    int m_id = 0;
    QString m_name;
    QString m_description;
    Money m_basePrice;
    bool m_isActive = true;
};

class MonthlyMembership : public Membership
{
public:
    MonthlyMembership(int id, const QString& name, const Money& basePrice,
                      const QString& description = {}, bool isActive = true);

    Money calculateBasePrice(int days) const override;
    QString typeName() const override { return QStringLiteral("Monthly"); }
    QString typeDisplayName() const override { return QStringLiteral("Mėnesinė"); }
    QString pricingRule() const override;
    int minDays() const override { return 30; }
    int maxDays() const override;
    std::unique_ptr<Membership> clone() const override;
};

class AnnualMembership : public Membership
{
public:
    AnnualMembership(int id, const QString& name, const Money& basePrice,
                      const QString& description = {}, bool isActive = true);

    Money calculateBasePrice(int days) const override;
    QString typeName() const override { return QStringLiteral("Annual"); }
    QString typeDisplayName() const override { return QStringLiteral("Metinė"); }
    QString pricingRule() const override;
    int minDays() const override { return 365; }
    int maxDays() const override;
    std::unique_ptr<Membership> clone() const override;

    int serviceDiscountPercent() const override { return 20; }
};

class DayPassMembership : public Membership
{
public:
    DayPassMembership(int id, const QString& name, const Money& basePrice,
                      const QString& description = {}, bool isActive = true);

    Money calculateBasePrice(int days) const override;
    QString typeName() const override { return QStringLiteral("DayPass"); }
    QString typeDisplayName() const override { return QStringLiteral("Dienos bilietas"); }
    QString pricingRule() const override;
    int minDays() const override { return 1; }
    int maxDays() const override;
    std::unique_ptr<Membership> clone() const override;
};

class MembershipFactory
{
public:
    static std::unique_ptr<Membership> create(const QString& typeName, int id, const QString& name,
                                              const Money& basePrice,
                                              const QString& description = {},
                                              bool isActive = true);

    static QStringList availableTypes();
    static QString typeDisplayName(const QString& typeName);
};
