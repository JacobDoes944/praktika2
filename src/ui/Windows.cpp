#include "ui/Windows.h"
#include "app/App.h"
#include "ui/UiCommon.h"
#include "domain/Entities.h"
#include "domain/Core.h"
#include "ui/Dialogs.h"
#include "ui/Widgets.h"
#include "domain/Accounts.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QCloseEvent>
#include <QDir>
#include <QMenuBar>
#include <QMessageBox>
#include <QStatusBar>
#include <QTabWidget>

LoginDialog::LoginDialog(AppContext& context, QWidget* parent)
    : QDialog(parent)
    , m_context(context)
    , m_username(new QLineEdit(this))
    , m_password(new QLineEdit(this))
    , m_error(new QLabel(this))
{
    setWindowTitle("Sporto klubas – prisijungimas");
    setMinimumWidth(380);

    auto* title = new QLabel("<h2>Sporto klubo narystės sistema</h2>");
    title->setAlignment(Qt::AlignCenter);

    UiValidators::setUsernameValidator(m_username);
    m_username->setPlaceholderText("prisijungimo vardas");
    m_password->setEchoMode(QLineEdit::Password);
    m_password->setPlaceholderText("slaptažodis");
    m_error->setStyleSheet("color: #c9302c;");
    m_error->setWordWrap(true);
    m_error->hide();

    auto* form = new QFormLayout;
    form->addRow("Vardas:", m_username);
    form->addRow("Slaptažodis:", m_password);

    auto* loginButton = new QPushButton("Prisijungti");
    loginButton->setDefault(true);
    auto* registerButton = new QPushButton("Registruotis");
    auto* cancelButton = new QPushButton("Išeiti");
    auto* buttons = new QHBoxLayout;
    buttons->addWidget(registerButton);
    buttons->addStretch();
    buttons->addWidget(cancelButton);
    buttons->addWidget(loginButton);

    auto* hint = new QLabel("<small>Demonstraciniai duomenys: admin / Admin123!, "
                            "vadybininkas / Vadyb123!, jonas / Narys123!</small>");
    hint->setWordWrap(true);
    hint->setStyleSheet("color: gray;");

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(title);
    layout->addLayout(form);
    layout->addWidget(m_error);
    layout->addLayout(buttons);
    layout->addWidget(hint);

    connect(loginButton, &QPushButton::clicked, this, &LoginDialog::tryLogin);
    connect(registerButton, &QPushButton::clicked, this, &LoginDialog::openRegistration);
    connect(cancelButton, &QPushButton::clicked, this, &LoginDialog::reject);
}

void LoginDialog::tryLogin()
{
    m_error->hide();
    if (m_username->text().trimmed().isEmpty() || m_password->text().isEmpty()) {
        m_error->setText("Įveskite prisijungimo vardą ir slaptažodį.");
        m_error->show();
        return;
    }
    try {
        m_user = m_context.auth().login(m_username->text(), m_password->text());
        accept();
    } catch (const AuthenticationException& e) {
        m_error->setText(e.userMessage());
        m_error->show();
        m_password->clear();
        m_password->setFocus();
    } catch (const AppException& e) {
        UiMessages::showError(this, e);
    }
}

void LoginDialog::openRegistration()
{
    RegisterDialog dialog(m_context, this);
    if (dialog.exec() == QDialog::Accepted) {
        m_username->setText(dialog.registeredUsername());
        m_password->clear();
        m_password->setFocus();
        UiMessages::info(this, "Registracija sėkminga. Dabar galite prisijungti.\n\n"
                               "Narystę sudarys klubo vadybininkas, kai pateiksite sveikatos pažymą.");
    }
}

RegisterDialog::RegisterDialog(AppContext& context, QWidget* parent)
    : FormDialog(parent)
    , m_context(context)
    , m_firstName(new QLineEdit(this))
    , m_lastName(new QLineEdit(this))
    , m_email(new QLineEdit(this))
    , m_phone(new QLineEdit(this))
    , m_birthDate(new QDateEdit(this))
    , m_username(new QLineEdit(this))
    , m_password(new QLineEdit(this))
    , m_repeat(new QLineEdit(this))
{
    setWindowTitle("Nario registracija");
    setMinimumWidth(420);

    UiValidators::setPersonNameValidator(m_firstName);
    UiValidators::setPersonNameValidator(m_lastName);
    UiValidators::setPhoneValidator(m_phone);
    UiValidators::setUsernameValidator(m_username);
    m_email->setPlaceholderText("vardas@pastas.lt");
    m_birthDate->setCalendarPopup(true);
    m_birthDate->setDisplayFormat("yyyy-MM-dd");
    m_birthDate->setDate(QDate::currentDate().addYears(-20));
    m_birthDate->setMaximumDate(QDate::currentDate());
    m_password->setEchoMode(QLineEdit::Password);
    m_repeat->setEchoMode(QLineEdit::Password);

    auto* form = new QFormLayout;
    form->addRow("Vardas*:", m_firstName);
    form->addRow("Pavardė*:", m_lastName);
    form->addRow("El. paštas*:", m_email);
    form->addRow("Telefonas*:", m_phone);
    form->addRow("Gimimo data*:", m_birthDate);
    form->addRow("Prisijungimo vardas*:", m_username);
    form->addRow("Slaptažodis*:", m_password);
    form->addRow("Pakartokite slaptažodį*:", m_repeat);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(new QLabel("<small>* privalomi laukai. Narys turi būti ne jaunesnis nei 14 metų.</small>"));
    layout->addWidget(createButtons("Registruotis"));

    setOnSave([this] {
        RegistrationData data;
        data.firstName = m_firstName->text();
        data.lastName = m_lastName->text();
        data.email = m_email->text();
        data.phone = m_phone->text();
        data.birthDate = m_birthDate->date();
        data.username = m_username->text();
        data.password = m_password->text();
        m_context.auth().registerMember(data);
    });
}

QString RegisterDialog::registeredUsername() const
{
    return m_username->text().trimmed();
}

bool RegisterDialog::validateForm()
{
    FormErrors errors;
    errors.check(Validation::isValidPersonName(m_firstName->text().trimmed()), m_firstName, "Neteisingas vardas.");
    errors.check(Validation::isValidPersonName(m_lastName->text().trimmed()), m_lastName, "Neteisinga pavardė.");
    errors.check(Validation::isValidEmail(m_email->text().trimmed()), m_email, "Neteisingas el. pašto formatas.");
    errors.check(Validation::isValidPhone(m_phone->text().trimmed()), m_phone,
                 "Telefono numeris: 8–15 skaitmenų, gali prasidėti „+“.");
    const QDate birth = m_birthDate->date();
    errors.check(birth.addYears(Member::MinimumAge) <= QDate::currentDate(), m_birthDate,
                 QString("Narys turi būti ne jaunesnis nei %1 metų.").arg(Member::MinimumAge));
    errors.check(Validation::isValidUsername(m_username->text().trimmed()), m_username,
                 "Prisijungimo vardas: 3–30 simbolių (raidės, skaičiai, _ ir .).");
    const QString problem = Validation::passwordProblem(m_password->text());
    errors.check(problem.isEmpty(), m_password, problem);
    errors.check(m_password->text() == m_repeat->text(), m_repeat, "Slaptažodžiai nesutampa.");
    return errors.showIfAny(this);
}

RoleWindow::RoleWindow(AppContext& context, std::shared_ptr<UserAccount> user, const QString& title)
    : m_context(context)
    , m_user(std::move(user))
    , m_tabs(new QTabWidget(this))
{
    setWindowTitle(QString("Sporto klubas – %1 (%2)").arg(title, m_user->username()));
    resize(1150, 680);
    setCentralWidget(m_tabs);

    QMenu* account = menuBar()->addMenu("&Paskyra");
    account->addAction("Keisti slaptažodį…", this, [this] { changePassword(); });
    account->addSeparator();
    account->addAction("Atsijungti", this, [this] { logout(); });
    account->addAction("Išeiti", this, [this] { close(); });
    QMenu* help = menuBar()->addMenu("&Pagalba");
    help->addAction("Apie programą", this, [this] { showAbout(); });

    statusBar()->addWidget(new QLabel(QString("Prisijungęs: %1 | Rolė: %2")
                                          .arg(m_user->username(), m_user->roleDisplayName())));

    connect(m_tabs, &QTabWidget::currentChanged, this, [this] { refreshCurrentTab(); });
}

std::unique_ptr<RoleWindow> RoleWindow::create(AppContext& context, std::shared_ptr<UserAccount> user)
{
    switch (user->role()) {
    case Role::Administrator: return std::make_unique<AdminWindow>(context, std::move(user));
    case Role::Manager:       return std::make_unique<ManagerWindow>(context, std::move(user));
    case Role::Member:        return std::make_unique<MemberWindow>(context, std::move(user));
    }
    return nullptr;
}

void RoleWindow::addTab(RefreshableWidget* widget, const QString& title)
{
    m_tabs->addTab(widget, title);
}

void RoleWindow::refreshCurrentTab()
{
    if (auto* widget = dynamic_cast<RefreshableWidget*>(m_tabs->currentWidget()))
        widget->refresh();
}

void RoleWindow::changePassword()
{
    ChangePasswordDialog dialog(this);
    dialog.setOnSave([&] { m_context.auth().changePassword(*m_user, dialog.currentPassword(), dialog.newPassword()); });
    if (dialog.exec() == QDialog::Accepted)
        UiMessages::info(this, "Slaptažodis pakeistas.");
}

void RoleWindow::logout()
{
    m_logoutRequested = true;
    close();
}

void RoleWindow::showAbout()
{
    QMessageBox::about(this, "Apie programą",
                       QString("<b>Sporto klubo narystės valdymo sistema</b><br>"
                               "C++17, Qt %1, SQLite.<br><br>Duomenų bazė:<br>%2")
                           .arg(QString::fromLatin1(qVersion()),
                                QDir::toNativeSeparators(m_context.databasePath()).toHtmlEscaped()));
}

void RoleWindow::closeEvent(QCloseEvent* event)
{
    QMainWindow::closeEvent(event);
    emit closed();
}

AdminWindow::AdminWindow(AppContext& context, std::shared_ptr<UserAccount> user)
    : RoleWindow(context, std::move(user), "Administratorius")
{
    const UserAccount& actor = *m_user;
    addTab(new UsersWidget(m_context, actor, this), "Naudotojai ir rolės");
    addTab(new ServicesWidget(m_context, actor, this), "Paslaugos");
    addTab(new MembersWidget(m_context, actor, this), "Nariai");
    addTab(new SubscriptionsWidget(m_context, actor, false, this), "Narystės");
    addTab(new ReportWidget(m_context, actor, this), "Pajamų ataskaita");
    addTab(new AuditWidget(m_context, actor, this), "Auditas");
}

ManagerWindow::ManagerWindow(AppContext& context, std::shared_ptr<UserAccount> user)
    : RoleWindow(context, std::move(user), "Vadybininkas")
{
    const UserAccount& actor = *m_user;
    addTab(new SubscriptionsWidget(m_context, actor, false, this), "Narystės");
    addTab(new MembersWidget(m_context, actor, this), "Nariai");
    addTab(new PlansWidget(m_context, actor, this), "Narystės planai");
    addTab(new ServicesWidget(m_context, actor, this), "Paslaugų kainos");
    addTab(new ReportWidget(m_context, actor, this), "Pajamų ataskaita");
}

MemberWindow::MemberWindow(AppContext& context, std::shared_ptr<UserAccount> user)
    : RoleWindow(context, std::move(user), "Narys")
{
    const UserAccount& actor = *m_user;
    addTab(new ProfileWidget(m_context, actor, this), "Mano profilis");
    addTab(new SubscriptionsWidget(m_context, actor, true, this), "Mano narystės");
    addTab(new PlansWidget(m_context, actor, this), "Klubo planai");
}
