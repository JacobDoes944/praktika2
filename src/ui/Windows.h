#pragma once

#include "domain/Accounts.h"
#include "ui/Dialogs.h"

#include <QDialog>
#include <memory>
#include <QMainWindow>

class AppContext;
class QLabel;
class QLineEdit;

class LoginDialog : public QDialog
{
public:
    explicit LoginDialog(AppContext& context, QWidget* parent = nullptr);

    std::shared_ptr<UserAccount> user() const { return m_user; }

private:
    void tryLogin();
    void openRegistration();

    AppContext& m_context;
    QLineEdit* m_username;
    QLineEdit* m_password;
    QLabel* m_error;
    std::shared_ptr<UserAccount> m_user;
};

class AppContext;
class QDateEdit;
class QLineEdit;

class RegisterDialog : public FormDialog
{
public:
    explicit RegisterDialog(AppContext& context, QWidget* parent = nullptr);

    QString registeredUsername() const;

protected:
    bool validateForm() override;

private:
    AppContext& m_context;
    QLineEdit* m_firstName;
    QLineEdit* m_lastName;
    QLineEdit* m_email;
    QLineEdit* m_phone;
    QDateEdit* m_birthDate;
    QLineEdit* m_username;
    QLineEdit* m_password;
    QLineEdit* m_repeat;
};

class AppContext;
class QTabWidget;
class RefreshableWidget;
class UserAccount;

class RoleWindow : public QMainWindow
{
    Q_OBJECT

public:
    ~RoleWindow() override = default;

    static std::unique_ptr<RoleWindow> create(AppContext& context, std::shared_ptr<UserAccount> user);

    bool logoutRequested() const { return m_logoutRequested; }

signals:
    void closed();

protected:
    RoleWindow(AppContext& context, std::shared_ptr<UserAccount> user, const QString& title);

    void addTab(RefreshableWidget* widget, const QString& title);
    void closeEvent(QCloseEvent* event) override;

    AppContext& m_context;
    std::shared_ptr<UserAccount> m_user;

private:
    void changePassword();
    void logout();
    void showAbout();
    void refreshCurrentTab();

    QTabWidget* m_tabs;
    bool m_logoutRequested = false;
};

class AdminWindow : public RoleWindow
{
public:
    AdminWindow(AppContext& context, std::shared_ptr<UserAccount> user);
};

class ManagerWindow : public RoleWindow
{
public:
    ManagerWindow(AppContext& context, std::shared_ptr<UserAccount> user);
};

class MemberWindow : public RoleWindow
{
public:
    MemberWindow(AppContext& context, std::shared_ptr<UserAccount> user);
};
