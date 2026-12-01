#pragma once

#include "services/SubscriptionServices.h"

#include <QWidget>
#include <QHash>
#include <QString>

class AppContext;
class UserAccount;

class RefreshableWidget : public QWidget
{
public:
    RefreshableWidget(AppContext& context, const UserAccount& actor, QWidget* parent = nullptr)
        : QWidget(parent)
        , m_context(context)
        , m_actor(actor)
    {
    }

    virtual void refresh() = 0;

protected:
    AppContext& m_context;
    const UserAccount& m_actor;
};

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

class MembersWidget : public RefreshableWidget
{
public:
    MembersWidget(AppContext& context, const UserAccount& actor, QWidget* parent = nullptr);
    void refresh() override;

private:
    void addMember();
    void editMember();
    void deleteMember();

    QLineEdit* m_search;
    QComboBox* m_status;
    QTableWidget* m_table;
    QLabel* m_count;
};

class QTableWidget;

class UsersWidget : public RefreshableWidget
{
public:
    UsersWidget(AppContext& context, const UserAccount& actor, QWidget* parent = nullptr);
    void refresh() override;

private:
    void addUser();
    void editUser();
    void resetPassword();
    void deleteUser();

    QTableWidget* m_table;
};

class QTableWidget;

class PlansWidget : public RefreshableWidget
{
public:
    PlansWidget(AppContext& context, const UserAccount& actor, QWidget* parent = nullptr);
    void refresh() override;

private:
    void addPlan();
    void editPlan();
    void deletePlan();

    QTableWidget* m_table;
};

class QTableWidget;

class ServicesWidget : public RefreshableWidget
{
public:
    ServicesWidget(AppContext& context, const UserAccount& actor, QWidget* parent = nullptr);
    void refresh() override;

private:
    void addService();
    void editService();
    void deleteService();

    QTableWidget* m_table;
};

class QComboBox;
class QLabel;
class QLineEdit;
class QTableWidget;
class Subscription;

class SubscriptionsWidget : public RefreshableWidget
{
public:
    SubscriptionsWidget(AppContext& context, const UserAccount& actor, bool onlyMine, QWidget* parent = nullptr);
    void refresh() override;

private:
    void createSubscription();
    void extendSubscription();
    void completeSubscription();
    void cancelSubscription();
    void showDetails();
    QString describe(const Subscription& subscription) const;

    bool m_onlyMine;
    QHash<int, QString> m_memberNames;
    QHash<int, QString> m_planNames;

    QLineEdit* m_search;
    QComboBox* m_status;
    QTableWidget* m_table;
    QLabel* m_details;
};

class QDateEdit;
class QLabel;
class QTableWidget;

class ReportWidget : public RefreshableWidget
{
public:
    ReportWidget(AppContext& context, const UserAccount& actor, QWidget* parent = nullptr);
    void refresh() override;

private:
    void exportCsv();

    QDateEdit* m_from;
    QDateEdit* m_to;
    QTableWidget* m_table;
    QLabel* m_totals;
    RevenueReport m_report;
};

class QTableWidget;

class AuditWidget : public RefreshableWidget
{
public:
    AuditWidget(AppContext& context, const UserAccount& actor, QWidget* parent = nullptr);
    void refresh() override;

private:
    QTableWidget* m_table;
};

class QLabel;
class QLineEdit;

class ProfileWidget : public RefreshableWidget
{
public:
    ProfileWidget(AppContext& context, const UserAccount& actor, QWidget* parent = nullptr);
    void refresh() override;

private:
    void save();

    QLabel* m_info;
    QLineEdit* m_email;
    QLineEdit* m_phone;
};
