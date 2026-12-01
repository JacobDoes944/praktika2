#pragma once

#include "domain/Entities.h"
#include "domain/Accounts.h"
#include "domain/Core.h"
#include "domain/Memberships.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <functional>
#include <memory>
#include <vector>
#include <QList>

class FormDialog : public QDialog
{
public:
    explicit FormDialog(QWidget* parent = nullptr);

    void setOnSave(std::function<void()> onSave) { m_onSave = std::move(onSave); }
    void accept() override;

protected:
    virtual bool validateForm() = 0;

    QDialogButtonBox* createButtons(const QString& okText = "Išsaugoti");

private:
    std::function<void()> m_onSave;
};

class QLineEdit;

class ChangePasswordDialog : public FormDialog
{
public:
    explicit ChangePasswordDialog(QWidget* parent = nullptr);

    QString currentPassword() const;
    QString newPassword() const;

protected:
    bool validateForm() override;

private:
    QLineEdit* m_current;
    QLineEdit* m_new;
    QLineEdit* m_repeat;
};

class QCheckBox;
class QComboBox;
class QLineEdit;

class UserDialog : public FormDialog
{
public:
    UserDialog(const UserAccount* existing, const std::vector<std::shared_ptr<Member>>& members,
               QWidget* parent = nullptr);

    QString username() const;
    QString password() const;
    Role role() const;
    int memberId() const;
    bool isActive() const;

protected:
    bool validateForm() override;

private:
    void updateMemberEnabled();

    bool m_isNew;
    QLineEdit* m_username;
    QLineEdit* m_password;
    QLineEdit* m_repeat;
    QComboBox* m_role;
    QComboBox* m_member;
    QCheckBox* m_active;
};

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLineEdit;

class MemberDialog : public FormDialog
{
public:
    explicit MemberDialog(const Member* existing, QWidget* parent = nullptr);

    Member member() const;

protected:
    bool validateForm() override;

private:
    Member m_original;
    QLineEdit* m_firstName;
    QLineEdit* m_lastName;
    QLineEdit* m_email;
    QLineEdit* m_phone;
    QDateEdit* m_birthDate;
    QCheckBox* m_hasCert;
    QDateEdit* m_certUntil;
    QComboBox* m_status;
};

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;

class PlanDialog : public FormDialog
{
public:
    explicit PlanDialog(const Membership* existing, QWidget* parent = nullptr);

    QString typeName() const;
    QString name() const;
    Money basePrice() const;
    QString description() const;
    bool isActive() const;
    bool priceChanged() const;

protected:
    bool validateForm() override;

private:
    void updateRule();

    Money m_originalPrice;
    QComboBox* m_type;
    QLineEdit* m_name;
    QDoubleSpinBox* m_price;
    QPlainTextEdit* m_description;
    QCheckBox* m_active;
    QLabel* m_rule;
};

class QCheckBox;
class QDoubleSpinBox;
class QLineEdit;
class QPlainTextEdit;

class ServiceDialog : public FormDialog
{
public:
    ServiceDialog(const Service* existing, bool canEditInfo, bool canEditPrice, QWidget* parent = nullptr);

    QString name() const;
    QString description() const;
    Money pricePerDay() const;
    bool isActive() const;
    bool priceChanged() const;

protected:
    bool validateForm() override;

private:
    Money m_originalPrice;
    QLineEdit* m_name;
    QDoubleSpinBox* m_price;
    QPlainTextEdit* m_description;
    QCheckBox* m_active;
};

class AppContext;
class QComboBox;
class QDateEdit;
class QLabel;
class QListWidget;
class QSpinBox;
class UserAccount;

class SubscriptionDialog : public FormDialog
{
public:
    SubscriptionDialog(AppContext& context, const UserAccount& actor, int presetMemberId = 0,
                       QWidget* parent = nullptr);

    int memberId() const;
    int planId() const;
    DateRange period() const;
    QList<int> serviceIds() const;

protected:
    bool validateForm() override;

private:
    void onPlanChanged();
    void updatePreview();
    const Membership* currentPlan() const;

    AppContext& m_context;
    const UserAccount& m_actor;
    std::vector<std::shared_ptr<Membership>> m_plans;

    QComboBox* m_member;
    QComboBox* m_plan;
    QLabel* m_rule;
    QDateEdit* m_start;
    QSpinBox* m_days;
    QLabel* m_end;
    QListWidget* m_services;
    QLabel* m_preview;
};

class AppContext;
class QDateEdit;
class QLabel;
class UserAccount;

class ExtendSubscriptionDialog : public FormDialog
{
public:
    ExtendSubscriptionDialog(AppContext& context, const UserAccount& actor, const Subscription& subscription,
                             const QString& description, QWidget* parent = nullptr);

    QDate newEnd() const;

protected:
    bool validateForm() override;

private:
    void updatePreview();

    AppContext& m_context;
    const UserAccount& m_actor;
    Subscription m_subscription;
    QDateEdit* m_newEnd;
    QLabel* m_preview;
};

class AppContext;
class QDateEdit;
class QLabel;
class UserAccount;

class CompleteSubscriptionDialog : public FormDialog
{
public:
    CompleteSubscriptionDialog(AppContext& context, const UserAccount& actor, const Subscription& subscription,
                               const QString& description, QWidget* parent = nullptr);

    QDate actualEnd() const;
    QDate paidDate() const;

protected:
    bool validateForm() override;

private:
    void updatePreview();

    AppContext& m_context;
    const UserAccount& m_actor;
    Subscription m_subscription;
    QDateEdit* m_actualEnd;
    QDateEdit* m_paidDate;
    QLabel* m_preview;
};
