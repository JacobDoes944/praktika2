#include "ui/Widgets.h"
#include "app/App.h"
#include "ui/UiCommon.h"
#include "ui/Dialogs.h"
#include "domain/Core.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHash>
#include <QInputDialog>
#include <QStringList>
#include <QDateEdit>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>

MembersWidget::MembersWidget(AppContext& context, const UserAccount& actor, QWidget* parent)
    : RefreshableWidget(context, actor, parent)
    , m_search(new QLineEdit(this))
    , m_status(new QComboBox(this))
    , m_table(new QTableWidget(this))
    , m_count(new QLabel(this))
{
    m_search->setPlaceholderText("Paieška: vardas, pavardė, el. paštas, telefonas…");
    m_search->setClearButtonEnabled(true);
    m_status->addItem("Visi statusai", -1);
    for (MemberStatus s : { MemberStatus::Active, MemberStatus::Suspended, MemberStatus::Blocked })
        m_status->addItem(displayName(s), static_cast<int>(s));

    Tables::setup(m_table, { "Nr.", "Vardas, pavardė", "El. paštas", "Telefonas", "Gimimo data",
                             "Pažyma galioja iki", "Statusas", "Registruotas" });

    auto* filters = new QHBoxLayout;
    filters->addWidget(m_search, 1);
    filters->addWidget(m_status);

    auto* buttons = new QHBoxLayout;
    if (actor.can(Permission::ManageMembers)) {
        auto* add = new QPushButton("Naujas narys");
        auto* edit = new QPushButton("Redaguoti");
        auto* remove = new QPushButton("Ištrinti");
        buttons->addWidget(add);
        buttons->addWidget(edit);
        buttons->addWidget(remove);
        connect(add, &QPushButton::clicked, this, [this] { addMember(); });
        connect(edit, &QPushButton::clicked, this, [this] { editMember(); });
        connect(remove, &QPushButton::clicked, this, [this] { deleteMember(); });
        connect(m_table, &QTableWidget::cellDoubleClicked, this, [this] { editMember(); });
    }
    buttons->addStretch();
    buttons->addWidget(m_count);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(filters);
    layout->addWidget(m_table);
    layout->addLayout(buttons);

    connect(m_search, &QLineEdit::textChanged, this, [this] { refresh(); });
    connect(m_status, &QComboBox::currentIndexChanged, this, [this] { refresh(); });
}

void MembersWidget::refresh()
{
    UiMessages::run(this, [this] {
        const auto members = m_context.members().search(m_actor, m_search->text());
        const int statusFilter = m_status->currentData().toInt();
        const QDate today = QDate::currentDate();

        Tables::clear(m_table);
        for (const auto& m : members) {
            if (statusFilter >= 0 && static_cast<int>(m->status()) != statusFilter)
                continue;
            const QString cert = m->hasHealthCert() ? m->healthCertValidUntil().toString("yyyy-MM-dd")
                                                    : QString("neįvesta");
            const int row = Tables::addRow(m_table, m->id(),
                { QString::number(m->id()), m->fullName(), m->email(), m->phone(),
                  m->birthDate().toString("yyyy-MM-dd"), cert, displayName(m->status()),
                  m->registeredAt().toString("yyyy-MM-dd") });
            if (!m->hasHealthCert() || m->healthCertValidUntil() < today)
                m_table->item(row, 5)->setForeground(QColor("#c9302c"));
            if (m->status() != MemberStatus::Active)
                m_table->item(row, 6)->setForeground(QColor("#c9302c"));
        }
        Tables::finish(m_table);
        m_count->setText(QString("Rodoma narių: %1").arg(m_table->rowCount()));
    });
}

void MembersWidget::addMember()
{
    MemberDialog dialog(nullptr, this);
    dialog.setOnSave([&] { m_context.members().create(m_actor, dialog.member()); });
    if (dialog.exec() == QDialog::Accepted)
        refresh();
}

void MembersWidget::editMember()
{
    const int id = Tables::selectedId(m_table);
    if (id == 0) {
        UiMessages::info(this, "Pasirinkite narį sąraše.");
        return;
    }
    UiMessages::run(this, [&] {
        const auto member = m_context.members().getById(m_actor, id);
        MemberDialog dialog(member.get(), this);
        dialog.setOnSave([&] { m_context.members().update(m_actor, dialog.member()); });
        if (dialog.exec() == QDialog::Accepted)
            refresh();
    });
}

void MembersWidget::deleteMember()
{
    const int id = Tables::selectedId(m_table);
    if (id == 0) {
        UiMessages::info(this, "Pasirinkite narį sąraše.");
        return;
    }
    const QString name = m_table->item(m_table->currentRow(), 1)->text();
    if (!UiMessages::confirm(this, QString("Ar tikrai ištrinti narį „%1“?").arg(name)))
        return;
    if (UiMessages::run(this, [&] { m_context.members().remove(m_actor, id); }))
        refresh();
}

UsersWidget::UsersWidget(AppContext& context, const UserAccount& actor, QWidget* parent)
    : RefreshableWidget(context, actor, parent)
    , m_table(new QTableWidget(this))
{
    Tables::setup(m_table, { "Nr.", "Prisijungimo vardas", "Rolė", "Susietas narys", "Būsena" });

    auto* add = new QPushButton("Nauja paskyra");
    auto* edit = new QPushButton("Redaguoti");
    auto* reset = new QPushButton("Nustatyti naują slaptažodį");
    auto* remove = new QPushButton("Ištrinti");
    auto* buttons = new QHBoxLayout;
    for (QPushButton* b : { add, edit, reset, remove })
        buttons->addWidget(b);
    buttons->addStretch();

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(m_table);
    layout->addLayout(buttons);

    connect(add, &QPushButton::clicked, this, [this] { addUser(); });
    connect(edit, &QPushButton::clicked, this, [this] { editUser(); });
    connect(reset, &QPushButton::clicked, this, [this] { resetPassword(); });
    connect(remove, &QPushButton::clicked, this, [this] { deleteUser(); });
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this] { editUser(); });
}

void UsersWidget::refresh()
{
    UiMessages::run(this, [this] {
        QHash<int, QString> memberNames;
        for (const auto& m : m_context.members().list(m_actor))
            memberNames.insert(m->id(), m->fullName());

        Tables::clear(m_table);
        for (const auto& u : m_context.users().listUsers(m_actor)) {
            const int row = Tables::addRow(m_table, u->id(),
                { QString::number(u->id()), u->username(), u->roleDisplayName(),
                  u->linkedMemberId() ? memberNames.value(u->linkedMemberId()) : QString("—"),
                  u->isActive() ? QString("Aktyvi") : QString("Išjungta") });
            if (!u->isActive())
                Tables::colorRow(m_table, row, QColor("#eeeeee"));
        }
        Tables::finish(m_table);
    });
}

void UsersWidget::addUser()
{
    UiMessages::run(this, [&] {
        UserDialog dialog(nullptr, m_context.members().list(m_actor), this);
        dialog.setOnSave([&] {
            m_context.users().createUser(m_actor, dialog.username(), dialog.password(), dialog.role(),
                                         dialog.memberId());
        });
        if (dialog.exec() == QDialog::Accepted)
            refresh();
    });
}

void UsersWidget::editUser()
{
    const int id = Tables::selectedId(m_table);
    if (id == 0) {
        UiMessages::info(this, "Pasirinkite paskyrą sąraše.");
        return;
    }
    UiMessages::run(this, [&] {
        std::shared_ptr<UserAccount> user;
        for (const auto& u : m_context.users().listUsers(m_actor))
            if (u->id() == id)
                user = u;
        if (!user)
            throw NotFoundException("Paskyra nerasta.");
        UserDialog dialog(user.get(), m_context.members().list(m_actor), this);
        dialog.setOnSave([&] {
            m_context.users().updateUser(m_actor, id, dialog.username(), dialog.role(), dialog.memberId(),
                                         dialog.isActive());
        });
        if (dialog.exec() == QDialog::Accepted)
            refresh();
    });
}

void UsersWidget::resetPassword()
{
    const int id = Tables::selectedId(m_table);
    if (id == 0) {
        UiMessages::info(this, "Pasirinkite paskyrą sąraše.");
        return;
    }
    bool ok = false;
    const QString password = QInputDialog::getText(this, "Naujas slaptažodis",
                                                   "Naujas slaptažodis (≥ 8 simboliai, raidė ir skaitmuo):",
                                                   QLineEdit::Password, QString(), &ok);
    if (!ok)
        return;
    const QString problem = Validation::passwordProblem(password);
    if (!problem.isEmpty()) {
        UiMessages::warning(this, problem);
        return;
    }
    if (UiMessages::run(this, [&] { m_context.users().resetPassword(m_actor, id, password); }))
        UiMessages::info(this, "Slaptažodis pakeistas. Praneškite jį naudotojui.");
}

void UsersWidget::deleteUser()
{
    const int id = Tables::selectedId(m_table);
    if (id == 0) {
        UiMessages::info(this, "Pasirinkite paskyrą sąraše.");
        return;
    }
    const QString name = m_table->item(m_table->currentRow(), 1)->text();
    if (!UiMessages::confirm(this, QString("Ar tikrai ištrinti paskyrą „%1“?\n"
                                           "Jei darbuotojas yra sudaręs narysčių, paskyrą geriau išjungti.").arg(name)))
        return;
    if (UiMessages::run(this, [&] { m_context.users().removeUser(m_actor, id); }))
        refresh();
}

PlansWidget::PlansWidget(AppContext& context, const UserAccount& actor, QWidget* parent)
    : RefreshableWidget(context, actor, parent)
    , m_table(new QTableWidget(this))
{
    Tables::setup(m_table, { "Nr.", "Pavadinimas", "Tipas", "Bazinė kaina", "Trukmė", "Kainodara", "Būsena", "Aprašymas" });

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(m_table);

    if (actor.can(Permission::ManagePlans)) {
        auto* add = new QPushButton("Naujas planas");
        auto* edit = new QPushButton("Redaguoti / keisti kainą");
        auto* remove = new QPushButton("Ištrinti");
        auto* buttons = new QHBoxLayout;
        buttons->addWidget(add);
        buttons->addWidget(edit);
        buttons->addWidget(remove);
        buttons->addStretch();
        layout->addLayout(buttons);
        connect(add, &QPushButton::clicked, this, [this] { addPlan(); });
        connect(edit, &QPushButton::clicked, this, [this] { editPlan(); });
        connect(remove, &QPushButton::clicked, this, [this] { deletePlan(); });
        connect(m_table, &QTableWidget::cellDoubleClicked, this, [this] { editPlan(); });
    }
}

void PlansWidget::refresh()
{
    UiMessages::run(this, [this] {
        const auto plans = m_actor.can(Permission::ManagePlans) ? m_context.plans().listAll()
                                                                : m_context.plans().listActive();
        Tables::clear(m_table);
        for (const auto& p : plans) {
            const int row = Tables::addRow(m_table, p->id(),
                { QString::number(p->id()), p->name(), p->typeDisplayName(), p->basePrice().toString(),
                  QString("%1–%2 d.").arg(p->minDays()).arg(p->maxDays()), p->pricingRule(),
                  p->isActive() ? QString("Parduodamas") : QString("Nebeparduodamas"), p->description() });
            if (!p->isActive())
                Tables::colorRow(m_table, row, QColor("#eeeeee"));
        }
        Tables::finish(m_table);
    });
}

void PlansWidget::addPlan()
{
    PlanDialog dialog(nullptr, this);
    dialog.setOnSave([&] {
        m_context.plans().create(m_actor, dialog.typeName(), dialog.name(), dialog.basePrice(), dialog.description());
    });
    if (dialog.exec() == QDialog::Accepted)
        refresh();
}

void PlansWidget::editPlan()
{
    const int id = Tables::selectedId(m_table);
    if (id == 0) {
        UiMessages::info(this, "Pasirinkite planą sąraše.");
        return;
    }
    UiMessages::run(this, [&] {
        const auto plan = m_context.plans().getById(id);
        PlanDialog dialog(plan.get(), this);
        dialog.setOnSave([&] {
            m_context.plans().update(m_actor, id, dialog.name(), dialog.description(), dialog.isActive());
            if (dialog.priceChanged())
                m_context.plans().changePrice(m_actor, id, dialog.basePrice());
        });
        if (dialog.exec() == QDialog::Accepted)
            refresh();
    });
}

void PlansWidget::deletePlan()
{
    const int id = Tables::selectedId(m_table);
    if (id == 0) {
        UiMessages::info(this, "Pasirinkite planą sąraše.");
        return;
    }
    if (!UiMessages::confirm(this, "Ar tikrai ištrinti planą?\nJei jis jau naudotas narystėse, "
                                   "geriau pažymėkite jį kaip nebeparduodamą."))
        return;
    if (UiMessages::run(this, [&] { m_context.plans().remove(m_actor, id); }))
        refresh();
}

ServicesWidget::ServicesWidget(AppContext& context, const UserAccount& actor, QWidget* parent)
    : RefreshableWidget(context, actor, parent)
    , m_table(new QTableWidget(this))
{
    Tables::setup(m_table, { "Nr.", "Pavadinimas", "Kaina už dieną", "Būsena", "Aprašymas" });

    const bool canManage = actor.can(Permission::ManageServices);
    const bool canPrice = actor.can(Permission::EditServicePrices);

    auto* buttons = new QHBoxLayout;
    if (canManage) {
        auto* add = new QPushButton("Nauja paslauga");
        buttons->addWidget(add);
        connect(add, &QPushButton::clicked, this, [this] { addService(); });
    }
    if (canManage || canPrice) {
        auto* edit = new QPushButton(canManage ? "Redaguoti" : "Keisti kainą");
        buttons->addWidget(edit);
        connect(edit, &QPushButton::clicked, this, [this] { editService(); });
        connect(m_table, &QTableWidget::cellDoubleClicked, this, [this] { editService(); });
    }
    if (canManage) {
        auto* remove = new QPushButton("Ištrinti");
        buttons->addWidget(remove);
        connect(remove, &QPushButton::clicked, this, [this] { deleteService(); });
    }
    buttons->addStretch();

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(m_table);
    layout->addLayout(buttons);
}

void ServicesWidget::refresh()
{
    UiMessages::run(this, [this] {
        Tables::clear(m_table);
        for (const auto& s : m_context.catalog().listAll()) {
            const int row = Tables::addRow(m_table, s->id(),
                { QString::number(s->id()), s->name(), s->pricePerDay().toString(),
                  s->isActive() ? QString("Teikiama") : QString("Neteikiama"), s->description() });
            if (!s->isActive())
                Tables::colorRow(m_table, row, QColor("#eeeeee"));
        }
        Tables::finish(m_table);
    });
}

void ServicesWidget::addService()
{
    ServiceDialog dialog(nullptr, true, true, this);
    dialog.setOnSave([&] {
        m_context.catalog().create(m_actor, dialog.name(), dialog.description(), dialog.pricePerDay());
    });
    if (dialog.exec() == QDialog::Accepted)
        refresh();
}

void ServicesWidget::editService()
{
    const int id = Tables::selectedId(m_table);
    if (id == 0) {
        UiMessages::info(this, "Pasirinkite paslaugą sąraše.");
        return;
    }
    std::shared_ptr<Service> service;
    for (const auto& s : m_context.catalog().listAll())
        if (s->id() == id)
            service = s;
    if (!service)
        return;

    const bool canManage = m_actor.can(Permission::ManageServices);
    const bool canPrice = m_actor.can(Permission::EditServicePrices);
    ServiceDialog dialog(service.get(), canManage, canPrice, this);
    dialog.setOnSave([&] {
        if (canManage)
            m_context.catalog().updateInfo(m_actor, id, dialog.name(), dialog.description(), dialog.isActive());
        if (canPrice && dialog.priceChanged())
            m_context.catalog().changePrice(m_actor, id, dialog.pricePerDay());
    });
    if (dialog.exec() == QDialog::Accepted)
        refresh();
}

void ServicesWidget::deleteService()
{
    const int id = Tables::selectedId(m_table);
    if (id == 0) {
        UiMessages::info(this, "Pasirinkite paslaugą sąraše.");
        return;
    }
    if (!UiMessages::confirm(this, "Ar tikrai ištrinti paslaugą?\nJei ji jau naudota narystėse, "
                                   "geriau pažymėkite ją kaip neteikiamą."))
        return;
    if (UiMessages::run(this, [&] { m_context.catalog().remove(m_actor, id); }))
        refresh();
}

SubscriptionsWidget::SubscriptionsWidget(AppContext& context, const UserAccount& actor, bool onlyMine,
                                         QWidget* parent)
    : RefreshableWidget(context, actor, parent)
    , m_onlyMine(onlyMine)
    , m_search(new QLineEdit(this))
    , m_status(new QComboBox(this))
    , m_table(new QTableWidget(this))
    , m_details(new QLabel(this))
{
    m_search->setPlaceholderText("Paieška pagal narį arba planą…");
    m_search->setClearButtonEnabled(true);
    m_status->addItem("Visos būsenos", -1);
    for (SubscriptionStatus s : { SubscriptionStatus::Active, SubscriptionStatus::Completed, SubscriptionStatus::Cancelled })
        m_status->addItem(displayName(s), static_cast<int>(s));
    m_status->addItem("Pasibaigusios, neužbaigtos", 100);

    Tables::setup(m_table, { "Nr.", "Narys", "Planas", "Pradžia", "Pabaiga", "Dienos", "Būsena",
                             "Preliminari", "Delspinigiai", "Nuolaida", "Galutinė", "Apmokėta" });
    m_details->setWordWrap(true);
    m_details->setStyleSheet("color: #555;");

    auto* filters = new QHBoxLayout;
    if (!onlyMine)
        filters->addWidget(m_search, 1);
    filters->addWidget(m_status);
    if (onlyMine)
        filters->addStretch();

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(filters);
    layout->addWidget(m_table);
    layout->addWidget(m_details);

    if (!onlyMine && actor.can(Permission::ManageSubscriptions)) {
        auto* create = new QPushButton("Nauja narystė");
        auto* extend = new QPushButton("Pratęsti");
        auto* complete = new QPushButton("Užbaigti / apmokėti");
        auto* cancel = new QPushButton("Atšaukti");
        auto* buttons = new QHBoxLayout;
        for (QPushButton* b : { create, extend, complete, cancel })
            buttons->addWidget(b);
        buttons->addStretch();
        layout->addLayout(buttons);
        connect(create, &QPushButton::clicked, this, [this] { createSubscription(); });
        connect(extend, &QPushButton::clicked, this, [this] { extendSubscription(); });
        connect(complete, &QPushButton::clicked, this, [this] { completeSubscription(); });
        connect(cancel, &QPushButton::clicked, this, [this] { cancelSubscription(); });
    }

    connect(m_search, &QLineEdit::textChanged, this, [this] { refresh(); });
    connect(m_status, &QComboBox::currentIndexChanged, this, [this] { refresh(); });
    connect(m_table, &QTableWidget::itemSelectionChanged, this, [this] { showDetails(); });
}

void SubscriptionsWidget::refresh()
{
    UiMessages::run(this, [this] {
        m_memberNames.clear();
        if (m_actor.can(Permission::ViewMembers)) {
            for (const auto& m : m_context.members().list(m_actor))
                m_memberNames.insert(m->id(), m->fullName());
        } else if (m_actor.can(Permission::EditOwnProfile)) {
            const auto me = m_context.members().myProfile(m_actor);
            m_memberNames.insert(me->id(), me->fullName());
        }
        m_planNames.clear();
        for (const auto& p : m_context.plans().listAll())
            m_planNames.insert(p->id(), QString("%1 (%2)").arg(p->name(), p->typeDisplayName()));

        const auto subscriptions = m_onlyMine ? m_context.subscriptions().listMine(m_actor)
                                              : m_context.subscriptions().listAll(m_actor);
        const int statusFilter = m_status->currentData().toInt();
        const QString text = m_search->text().trimmed();
        const QDate today = QDate::currentDate();

        Tables::clear(m_table);
        for (const auto& s : subscriptions) {
            const QString member = m_memberNames.value(s->memberId());
            const QString plan = m_planNames.value(s->planId());
            if (statusFilter == 100 ? !s->isExpired(today)
                                    : (statusFilter >= 0 && static_cast<int>(s->status()) != statusFilter))
                continue;
            if (!text.isEmpty() && !member.contains(text, Qt::CaseInsensitive) && !plan.contains(text, Qt::CaseInsensitive))
                continue;

            const auto finalPrice = s->finalPrice();
            const int row = Tables::addRow(m_table, s->id(),
                { QString::number(s->id()), member, plan,
                  s->period().start().toString("yyyy-MM-dd"), s->period().lastDay().toString("yyyy-MM-dd"),
                  QString::number(s->period().days()), displayName(s->status()),
                  s->preliminaryPrice().toString(),
                  s->lateFee().isZero() ? QString() : s->lateFee().toString(),
                  s->discount().isZero() ? QString() : s->discount().toString(),
                  finalPrice ? finalPrice->toString() : QString(),
                  s->paidDate().isValid() ? s->paidDate().toString("yyyy-MM-dd") : QString() });
            if (s->isExpired(today))
                Tables::colorRow(m_table, row, QColor("#fcf8e3"));
            else if (s->isActiveOn(today))
                Tables::colorRow(m_table, row, QColor("#dff0d8"));
            else if (s->status() == SubscriptionStatus::Cancelled)
                Tables::colorRow(m_table, row, QColor("#eeeeee"));
        }
        Tables::finish(m_table);
        m_details->setText(QString("Rodoma narysčių: %1. Žalia – galioja šiandien, geltona – pasibaigė, "
                                   "reikia užbaigti.").arg(m_table->rowCount()));
    });
}

QString SubscriptionsWidget::describe(const Subscription& s) const
{
    return QString("Nr. %1, %2, %3").arg(s.id()).arg(m_memberNames.value(s.memberId()), m_planNames.value(s.planId()));
}

void SubscriptionsWidget::showDetails()
{
    const int id = Tables::selectedId(m_table);
    if (id == 0)
        return;
    UiMessages::run(this, [&] {
        const auto s = m_context.subscriptions().findById(m_actor, id);
        QStringList services;
        for (const auto& line : s->services())
            services << QString("%1 (%2)").arg(line.serviceName, line.price.toString());
        m_details->setText(QString("<b>%1</b> | %2 | Paslaugos: %3")
                               .arg(describe(*s).toHtmlEscaped(), s->period().toString(),
                                    services.isEmpty() ? QString("nėra") : services.join(", ").toHtmlEscaped()));
    });
}

void SubscriptionsWidget::createSubscription()
{
    UiMessages::run(this, [&] {
        SubscriptionDialog dialog(m_context, m_actor, 0, this);
        if (dialog.exec() == QDialog::Accepted) {
            refresh();
            UiMessages::info(this, "Narystė sudaryta.");
        }
    });
}

void SubscriptionsWidget::extendSubscription()
{
    const int id = Tables::selectedId(m_table);
    if (id == 0) {
        UiMessages::info(this, "Pasirinkite narystę sąraše.");
        return;
    }
    UiMessages::run(this, [&] {
        const auto s = m_context.subscriptions().findById(m_actor, id);
        if (!s->isActive())
            throw BusinessRuleException("Pratęsti galima tik aktyvią narystę.");
        ExtendSubscriptionDialog dialog(m_context, m_actor, *s, describe(*s), this);
        if (dialog.exec() == QDialog::Accepted)
            refresh();
    });
}

void SubscriptionsWidget::completeSubscription()
{
    const int id = Tables::selectedId(m_table);
    if (id == 0) {
        UiMessages::info(this, "Pasirinkite narystę sąraše.");
        return;
    }
    UiMessages::run(this, [&] {
        const auto s = m_context.subscriptions().findById(m_actor, id);
        if (!s->isActive())
            throw BusinessRuleException("Užbaigti galima tik aktyvią narystę.");
        CompleteSubscriptionDialog dialog(m_context, m_actor, *s, describe(*s), this);
        if (dialog.exec() == QDialog::Accepted) {
            refresh();
            const auto done = m_context.subscriptions().findById(m_actor, id);
            UiMessages::info(this, QString("Narystė užbaigta. Sumokėta: %1").arg(done->finalPrice()->toString()));
        }
    });
}

void SubscriptionsWidget::cancelSubscription()
{
    const int id = Tables::selectedId(m_table);
    if (id == 0) {
        UiMessages::info(this, "Pasirinkite narystę sąraše.");
        return;
    }
    if (!UiMessages::confirm(this, "Ar tikrai atšaukti narystę? Atšaukti galima tik dar neprasidėjusią narystę."))
        return;
    if (UiMessages::run(this, [&] { m_context.subscriptions().cancel(m_actor, id); }))
        refresh();
}

ReportWidget::ReportWidget(AppContext& context, const UserAccount& actor, QWidget* parent)
    : RefreshableWidget(context, actor, parent)
    , m_from(new QDateEdit(this))
    , m_to(new QDateEdit(this))
    , m_table(new QTableWidget(this))
    , m_totals(new QLabel(this))
{
    const QDate today = QDate::currentDate();
    for (QDateEdit* e : { m_from, m_to }) {
        e->setCalendarPopup(true);
        e->setDisplayFormat("yyyy-MM-dd");
    }
    m_from->setDate(QDate(today.year(), 1, 1));
    m_to->setDate(today);

    Tables::setup(m_table, { "Narystė", "Apmokėta", "Narys", "Planas", "Tipas", "Preliminari",
                             "Delspinigiai", "Nuolaida", "Galutinė suma" });
    m_totals->setTextFormat(Qt::RichText);

    auto* build = new QPushButton("Sudaryti ataskaitą");
    auto* exportButton = new QPushButton("Eksportuoti į CSV…");
    auto* top = new QHBoxLayout;
    top->addWidget(new QLabel("Apmokėta nuo:"));
    top->addWidget(m_from);
    top->addWidget(new QLabel("iki:"));
    top->addWidget(m_to);
    top->addWidget(build);
    top->addStretch();
    top->addWidget(exportButton);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(top);
    layout->addWidget(m_table);
    layout->addWidget(m_totals);

    connect(build, &QPushButton::clicked, this, [this] { refresh(); });
    connect(exportButton, &QPushButton::clicked, this, [this] { exportCsv(); });
}

void ReportWidget::refresh()
{
    UiMessages::run(this, [this] {
        m_report = m_context.reports().revenue(m_actor, m_from->date(), m_to->date());
        Tables::clear(m_table);
        for (const auto& r : m_report.rows)
            Tables::addRow(m_table, r.subscriptionId,
                { QString::number(r.subscriptionId), r.paidDate.toString("yyyy-MM-dd"), r.memberName,
                  r.planName, r.planType, r.preliminary.toString(), r.lateFee.toString(),
                  r.discount.toString(), r.total.toString() });
        Tables::finish(m_table);
        m_totals->setText(QString("Narysčių: <b>%1</b> &nbsp; Preliminari suma: %2 &nbsp; Delspinigiai: %3 &nbsp; "
                                  "Nuolaidos: %4 &nbsp; <span style='font-size:12pt'>Pajamos: <b>%5</b></span>")
                              .arg(m_report.rows.size())
                              .arg(m_report.totalPreliminary.toString(), m_report.totalLateFees.toString(),
                                   m_report.totalDiscounts.toString(), m_report.totalRevenue.toString()));
    });
}

void ReportWidget::exportCsv()
{
    if (m_report.rows.empty()) {
        UiMessages::info(this, "Ataskaita tuščia. Pirmiausia sudarykite ataskaitą su duomenimis.");
        return;
    }
    const QString suggested = QDir::home().filePath(QString("pajamos_%1_%2.csv")
                                                        .arg(m_report.from.toString("yyyyMMdd"),
                                                             m_report.to.toString("yyyyMMdd")));
    const QString path = QFileDialog::getSaveFileName(this, "Išsaugoti ataskaitą", suggested, "CSV failai (*.csv)");
    if (path.isEmpty())
        return;
    if (UiMessages::run(this, [&] { m_context.reports().exportCsv(m_actor, m_report, path); }))
        UiMessages::info(this, "Ataskaita išsaugota:\n" + QDir::toNativeSeparators(path));
}

AuditWidget::AuditWidget(AppContext& context, const UserAccount& actor, QWidget* parent)
    : RefreshableWidget(context, actor, parent)
    , m_table(new QTableWidget(this))
{
    Tables::setup(m_table, { "Laikas (UTC)", "Naudotojas", "Veiksmas", "Objektas", "Nr.", "Informacija" });
    auto* reload = new QPushButton("Atnaujinti");
    auto* buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(reload);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(m_table);
    layout->addLayout(buttons);
    connect(reload, &QPushButton::clicked, this, [this] { refresh(); });
}

void AuditWidget::refresh()
{
    UiMessages::run(this, [this] {
        Tables::clear(m_table);
        for (const auto& e : m_context.audit().recent(m_actor, 500)) {
            const int row = Tables::addRow(m_table, e.id,
                { e.createdAt, e.username.isEmpty() ? QString("—") : e.username, e.action, e.entity,
                  e.entityId ? QString::number(e.entityId) : QString(), e.details });
            if (e.action == QLatin1String("LOGIN_FAILED"))
                Tables::colorRow(m_table, row, QColor("#f2dede"));
        }
        Tables::finish(m_table);
    });
}

ProfileWidget::ProfileWidget(AppContext& context, const UserAccount& actor, QWidget* parent)
    : RefreshableWidget(context, actor, parent)
    , m_info(new QLabel(this))
    , m_email(new QLineEdit(this))
    , m_phone(new QLineEdit(this))
{
    m_info->setTextFormat(Qt::RichText);
    m_info->setWordWrap(true);
    UiValidators::setPhoneValidator(m_phone);

    auto* infoBox = new QGroupBox("Mano duomenys");
    auto* infoLayout = new QVBoxLayout(infoBox);
    infoLayout->addWidget(m_info);
    infoLayout->addWidget(new QLabel("<small>Vardą, gimimo datą ir sveikatos pažymą keičia klubo vadybininkas.</small>"));

    auto* contactBox = new QGroupBox("Kontaktai");
    auto* form = new QFormLayout(contactBox);
    form->addRow("El. paštas:", m_email);
    form->addRow("Telefonas:", m_phone);
    auto* saveButton = new QPushButton("Išsaugoti kontaktus");
    auto* row = new QHBoxLayout;
    row->addStretch();
    row->addWidget(saveButton);
    form->addRow(row);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(infoBox);
    layout->addWidget(contactBox);
    layout->addStretch();

    connect(saveButton, &QPushButton::clicked, this, [this] { save(); });
}

void ProfileWidget::refresh()
{
    UiMessages::run(this, [this] {
        const auto me = m_context.members().myProfile(m_actor);
        const QDate today = QDate::currentDate();
        const int years = me->yearsInClub(today);
        QString cert = me->hasHealthCert() ? me->healthCertValidUntil().toString("yyyy-MM-dd") : QString("neįvesta");
        if (!me->hasHealthCert() || me->healthCertValidUntil() < today)
            cert = QString("<span style='color:#c9302c'>%1 – pateikite naują pažymą</span>").arg(cert);

        m_info->setText(QString("<h3>%1</h3>"
                                "Gimimo data: %2<br>"
                                "Statusas: <b>%3</b><br>"
                                "Sveikatos pažyma galioja iki: %4<br>"
                                "Klube nuo: %5 (%6 m.)<br>%7")
                            .arg(me->fullName().toHtmlEscaped(), me->birthDate().toString("yyyy-MM-dd"),
                                 displayName(me->status()), cert, me->registeredAt().toString("yyyy-MM-dd"))
                            .arg(years)
                            .arg(years >= 2 ? QString("<span style='color:#3c763d'>Jums taikoma 5 % lojalumo nuolaida.</span>")
                                            : QString("Lojalumo nuolaida (5 %) taikoma nuo 2 metų narystės.")));
        m_email->setText(me->email());
        m_phone->setText(me->phone());
    });
}

void ProfileWidget::save()
{
    FormErrors errors;
    errors.check(Validation::isValidEmail(m_email->text().trimmed()), m_email, "Neteisingas el. pašto formatas.");
    errors.check(Validation::isValidPhone(m_phone->text().trimmed()), m_phone,
                 "Telefono numeris: 8–15 skaitmenų, gali prasidėti „+“.");
    if (!errors.showIfAny(this))
        return;
    if (UiMessages::run(this, [&] { m_context.members().updateOwnProfile(m_actor, m_email->text(), m_phone->text()); })) {
        UiMessages::info(this, "Kontaktai išsaugoti.");
        refresh();
    }
}
