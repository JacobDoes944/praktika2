#include "ui/Dialogs.h"
#include "ui/UiCommon.h"
#include "domain/Core.h"
#include "domain/Memberships.h"
#include "app/App.h"
#include "domain/Pricing.h"

#include <QDialogButtonBox>
#include <QPushButton>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QVBoxLayout>
#include <QCheckBox>
#include <QComboBox>
#include <algorithm>
#include <QDateEdit>
#include <QHBoxLayout>
#include <QDoubleSpinBox>
#include <QPlainTextEdit>
#include <QListWidget>
#include <QSpinBox>

FormDialog::FormDialog(QWidget* parent)
    : QDialog(parent)
{
    setModal(true);
}

void FormDialog::accept()
{
    if (!validateForm())
        return;
    if (m_onSave && !UiMessages::run(this, m_onSave))
        return;
    QDialog::accept();
}

QDialogButtonBox* FormDialog::createButtons(const QString& okText)
{
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(okText);
    buttons->button(QDialogButtonBox::Cancel)->setText("Atšaukti");
    connect(buttons, &QDialogButtonBox::accepted, this, &FormDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &FormDialog::reject);
    return buttons;
}

ChangePasswordDialog::ChangePasswordDialog(QWidget* parent)
    : FormDialog(parent)
    , m_current(new QLineEdit(this))
    , m_new(new QLineEdit(this))
    , m_repeat(new QLineEdit(this))
{
    setWindowTitle("Slaptažodžio keitimas");
    for (QLineEdit* e : { m_current, m_new, m_repeat })
        e->setEchoMode(QLineEdit::Password);

    auto* form = new QFormLayout;
    form->addRow("Dabartinis slaptažodis:", m_current);
    form->addRow("Naujas slaptažodis:", m_new);
    form->addRow("Pakartokite naują:", m_repeat);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(new QLabel("Bent 8 simboliai, bent viena raidė ir vienas skaitmuo."));
    layout->addWidget(createButtons());
}

QString ChangePasswordDialog::currentPassword() const { return m_current->text(); }
QString ChangePasswordDialog::newPassword() const { return m_new->text(); }

bool ChangePasswordDialog::validateForm()
{
    FormErrors errors;
    errors.check(!m_current->text().isEmpty(), m_current, "Įveskite dabartinį slaptažodį.");
    const QString problem = Validation::passwordProblem(m_new->text());
    errors.check(problem.isEmpty(), m_new, problem);
    errors.check(m_new->text() == m_repeat->text(), m_repeat, "Nauji slaptažodžiai nesutampa.");
    return errors.showIfAny(this);
}

UserDialog::UserDialog(const UserAccount* existing, const std::vector<std::shared_ptr<Member>>& members,
                       QWidget* parent)
    : FormDialog(parent)
    , m_isNew(existing == nullptr)
    , m_username(new QLineEdit(this))
    , m_password(new QLineEdit(this))
    , m_repeat(new QLineEdit(this))
    , m_role(new QComboBox(this))
    , m_member(new QComboBox(this))
    , m_active(new QCheckBox("Paskyra aktyvi", this))
{
    setWindowTitle(m_isNew ? "Nauja paskyra" : "Paskyros redagavimas");
    setMinimumWidth(420);

    UiValidators::setUsernameValidator(m_username);
    m_password->setEchoMode(QLineEdit::Password);
    m_repeat->setEchoMode(QLineEdit::Password);
    for (Role r : { Role::Administrator, Role::Manager, Role::Member })
        m_role->addItem(displayName(r), static_cast<int>(r));
    m_member->addItem("—", 0);
    for (const auto& m : members)
        m_member->addItem(QString("%1 (%2)").arg(m->fullName(), m->email()), m->id());
    m_active->setChecked(true);

    if (existing) {
        m_username->setText(existing->username());
        m_role->setCurrentIndex(m_role->findData(static_cast<int>(existing->role())));
        m_member->setCurrentIndex(std::max(0, m_member->findData(existing->linkedMemberId())));
        m_active->setChecked(existing->isActive());
    } else {
        m_role->setCurrentIndex(m_role->findData(static_cast<int>(Role::Member)));
    }
    updateMemberEnabled();
    connect(m_role, &QComboBox::currentIndexChanged, this, [this] { updateMemberEnabled(); });

    auto* form = new QFormLayout;
    form->addRow("Prisijungimo vardas*:", m_username);
    if (m_isNew) {
        form->addRow("Slaptažodis*:", m_password);
        form->addRow("Pakartokite*:", m_repeat);
    }
    form->addRow("Rolė*:", m_role);
    form->addRow("Susietas narys:", m_member);
    if (!m_isNew)
        form->addRow("", m_active);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(createButtons());
}

void UserDialog::updateMemberEnabled()
{
    const bool isMember = role() == Role::Member;
    m_member->setEnabled(isMember);
    if (!isMember)
        m_member->setCurrentIndex(0);
}

QString UserDialog::username() const { return m_username->text().trimmed(); }
QString UserDialog::password() const { return m_password->text(); }
Role UserDialog::role() const { return static_cast<Role>(m_role->currentData().toInt()); }
int UserDialog::memberId() const { return m_member->currentData().toInt(); }
bool UserDialog::isActive() const { return m_active->isChecked(); }

bool UserDialog::validateForm()
{
    FormErrors errors;
    errors.check(Validation::isValidUsername(username()), m_username,
                 "Prisijungimo vardas: 3–30 simbolių (raidės, skaičiai, _ ir .).");
    if (m_isNew) {
        const QString problem = Validation::passwordProblem(m_password->text());
        errors.check(problem.isEmpty(), m_password, problem);
        errors.check(m_password->text() == m_repeat->text(), m_repeat, "Slaptažodžiai nesutampa.");
    }
    errors.check(role() != Role::Member || memberId() > 0, m_member, "Nario paskyrai pasirinkite narį.");
    return errors.showIfAny(this);
}

static QDateEdit* makeDateEdit(QWidget* parent)
{
    auto* edit = new QDateEdit(parent);
    edit->setCalendarPopup(true);
    edit->setDisplayFormat("yyyy-MM-dd");
    return edit;
}

MemberDialog::MemberDialog(const Member* existing, QWidget* parent)
    : FormDialog(parent)
    , m_firstName(new QLineEdit(this))
    , m_lastName(new QLineEdit(this))
    , m_email(new QLineEdit(this))
    , m_phone(new QLineEdit(this))
    , m_birthDate(makeDateEdit(this))
    , m_hasCert(new QCheckBox("Pateikta, galioja iki:", this))
    , m_certUntil(makeDateEdit(this))
    , m_status(new QComboBox(this))
{
    setWindowTitle(existing ? "Nario redagavimas" : "Naujas narys");
    setMinimumWidth(420);
    if (existing)
        m_original = *existing;

    UiValidators::setPersonNameValidator(m_firstName);
    UiValidators::setPersonNameValidator(m_lastName);
    UiValidators::setPhoneValidator(m_phone);
    m_birthDate->setMaximumDate(QDate::currentDate());
    for (MemberStatus s : { MemberStatus::Active, MemberStatus::Suspended, MemberStatus::Blocked })
        m_status->addItem(displayName(s), static_cast<int>(s));

    m_firstName->setText(m_original.firstName());
    m_lastName->setText(m_original.lastName());
    m_email->setText(m_original.email());
    m_phone->setText(m_original.phone());
    m_birthDate->setDate(m_original.birthDate().isValid() ? m_original.birthDate()
                                                          : QDate::currentDate().addYears(-20));
    m_hasCert->setChecked(m_original.hasHealthCert());
    m_certUntil->setDate(m_original.hasHealthCert() ? m_original.healthCertValidUntil()
                                                    : QDate::currentDate().addYears(1));
    m_certUntil->setEnabled(m_hasCert->isChecked());
    m_status->setCurrentIndex(m_status->findData(static_cast<int>(m_original.status())));
    connect(m_hasCert, &QCheckBox::toggled, m_certUntil, &QWidget::setEnabled);

    auto* certRow = new QHBoxLayout;
    certRow->addWidget(m_hasCert);
    certRow->addWidget(m_certUntil);

    auto* form = new QFormLayout;
    form->addRow("Vardas*:", m_firstName);
    form->addRow("Pavardė*:", m_lastName);
    form->addRow("El. paštas*:", m_email);
    form->addRow("Telefonas*:", m_phone);
    form->addRow("Gimimo data*:", m_birthDate);
    form->addRow("Sveikatos pažyma:", certRow);
    form->addRow("Statusas:", m_status);
    if (existing)
        form->addRow("Registruotas:", new QLabel(m_original.registeredAt().toString("yyyy-MM-dd")));

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(createButtons());
}

Member MemberDialog::member() const
{
    Member m = m_original;
    m.setFirstName(m_firstName->text());
    m.setLastName(m_lastName->text());
    m.setEmail(m_email->text());
    m.setPhone(m_phone->text());
    m.setBirthDate(m_birthDate->date());
    m.setHealthCertValidUntil(m_hasCert->isChecked() ? m_certUntil->date() : QDate());
    m.setStatus(static_cast<MemberStatus>(m_status->currentData().toInt()));
    return m;
}

bool MemberDialog::validateForm()
{
    FormErrors errors;
    errors.check(Validation::isValidPersonName(m_firstName->text().trimmed()), m_firstName, "Neteisingas vardas.");
    errors.check(Validation::isValidPersonName(m_lastName->text().trimmed()), m_lastName, "Neteisinga pavardė.");
    errors.check(Validation::isValidEmail(m_email->text().trimmed()), m_email, "Neteisingas el. pašto formatas.");
    errors.check(Validation::isValidPhone(m_phone->text().trimmed()), m_phone,
                 "Telefono numeris: 8–15 skaitmenų, gali prasidėti „+“.");
    errors.check(m_birthDate->date().addYears(Member::MinimumAge) <= QDate::currentDate(), m_birthDate,
                 QString("Narys turi būti ne jaunesnis nei %1 metų.").arg(Member::MinimumAge));
    return errors.showIfAny(this);
}

PlanDialog::PlanDialog(const Membership* existing, QWidget* parent)
    : FormDialog(parent)
    , m_type(new QComboBox(this))
    , m_name(new QLineEdit(this))
    , m_price(new QDoubleSpinBox(this))
    , m_description(new QPlainTextEdit(this))
    , m_active(new QCheckBox("Parduodamas (aktyvus)", this))
    , m_rule(new QLabel(this))
{
    setWindowTitle(existing ? "Plano redagavimas" : "Naujas narystės planas");
    setMinimumWidth(460);

    for (const QString& type : MembershipFactory::availableTypes())
        m_type->addItem(MembershipFactory::typeDisplayName(type), type);
    UiValidators::setupMoneyBox(m_price);
    m_name->setMaxLength(60);
    m_description->setMaximumHeight(70);
    m_rule->setWordWrap(true);
    m_rule->setStyleSheet("color: #31708f;");
    m_active->setChecked(true);

    if (existing) {
        m_type->setCurrentIndex(m_type->findData(existing->typeName()));
        m_type->setEnabled(false);
        m_name->setText(existing->name());
        m_price->setValue(existing->basePrice().toDouble());
        m_description->setPlainText(existing->description());
        m_active->setChecked(existing->isActive());
        m_originalPrice = existing->basePrice();
    } else {
        m_price->setValue(30.0);
    }
    updateRule();
    connect(m_type, &QComboBox::currentIndexChanged, this, [this] { updateRule(); });

    auto* form = new QFormLayout;
    form->addRow("Tipas*:", m_type);
    form->addRow("Kainodara:", m_rule);
    form->addRow("Pavadinimas*:", m_name);
    form->addRow("Bazinė kaina*:", m_price);
    form->addRow("Aprašymas:", m_description);
    form->addRow("", m_active);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(createButtons());
}

void PlanDialog::updateRule()
{
    auto sample = MembershipFactory::create(typeName(), 0, "Pavyzdys", Money::fromCents(100));
    m_rule->setText(QString("%1 Trukmė: %2–%3 d.")
                        .arg(sample->pricingRule()).arg(sample->minDays()).arg(sample->maxDays()));
}

QString PlanDialog::typeName() const { return m_type->currentData().toString(); }
QString PlanDialog::name() const { return m_name->text().trimmed(); }
Money PlanDialog::basePrice() const { return Money::fromDouble(m_price->value()); }
QString PlanDialog::description() const { return m_description->toPlainText().trimmed(); }
bool PlanDialog::isActive() const { return m_active->isChecked(); }
bool PlanDialog::priceChanged() const { return basePrice() != m_originalPrice; }

bool PlanDialog::validateForm()
{
    FormErrors errors;
    errors.check(name().size() >= 2 && name().size() <= 60, m_name, "Pavadinimas turi būti 2–60 simbolių.");
    errors.check(basePrice().cents() > 0, m_price, "Kaina turi būti didesnė už 0.");
    return errors.showIfAny(this);
}

ServiceDialog::ServiceDialog(const Service* existing, bool canEditInfo, bool canEditPrice, QWidget* parent)
    : FormDialog(parent)
    , m_name(new QLineEdit(this))
    , m_price(new QDoubleSpinBox(this))
    , m_description(new QPlainTextEdit(this))
    , m_active(new QCheckBox("Teikiama (aktyvi)", this))
{
    setWindowTitle(existing ? "Paslaugos redagavimas" : "Nauja paslauga");
    setMinimumWidth(420);

    UiValidators::setupMoneyBox(m_price);
    m_name->setMaxLength(60);
    m_description->setMaximumHeight(70);
    m_active->setChecked(true);

    if (existing) {
        m_name->setText(existing->name());
        m_price->setValue(existing->pricePerDay().toDouble());
        m_description->setPlainText(existing->description());
        m_active->setChecked(existing->isActive());
        m_originalPrice = existing->pricePerDay();
    } else {
        m_price->setValue(1.0);
    }

    m_name->setEnabled(canEditInfo);
    m_description->setEnabled(canEditInfo);
    m_active->setEnabled(canEditInfo);
    m_price->setEnabled(canEditPrice || !existing);

    auto* form = new QFormLayout;
    form->addRow("Pavadinimas*:", m_name);
    form->addRow("Kaina už dieną*:", m_price);
    form->addRow("Aprašymas:", m_description);
    form->addRow("", m_active);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(createButtons());
}

QString ServiceDialog::name() const { return m_name->text().trimmed(); }
QString ServiceDialog::description() const { return m_description->toPlainText().trimmed(); }
Money ServiceDialog::pricePerDay() const { return Money::fromDouble(m_price->value()); }
bool ServiceDialog::isActive() const { return m_active->isChecked(); }
bool ServiceDialog::priceChanged() const { return pricePerDay() != m_originalPrice; }

bool ServiceDialog::validateForm()
{
    FormErrors errors;
    errors.check(name().size() >= 2 && name().size() <= 60, m_name, "Pavadinimas turi būti 2–60 simbolių.");
    errors.check(pricePerDay().cents() > 0, m_price, "Kaina turi būti didesnė už 0.");
    return errors.showIfAny(this);
}

SubscriptionDialog::SubscriptionDialog(AppContext& context, const UserAccount& actor, int presetMemberId,
                                       QWidget* parent)
    : FormDialog(parent)
    , m_context(context)
    , m_actor(actor)
    , m_plans(context.plans().listActive())
    , m_member(new QComboBox(this))
    , m_plan(new QComboBox(this))
    , m_rule(new QLabel(this))
    , m_start(new QDateEdit(this))
    , m_days(new QSpinBox(this))
    , m_end(new QLabel(this))
    , m_services(new QListWidget(this))
    , m_preview(new QLabel(this))
{
    setWindowTitle("Nauja narystė");
    setMinimumWidth(520);

    for (const auto& m : context.members().list(actor)) {
        QString text = QString("%1 – %2").arg(m->fullName(), displayName(m->status()));
        if (!m->hasHealthCert())
            text += ", be pažymos";
        m_member->addItem(text, m->id());
    }
    if (presetMemberId > 0)
        m_member->setCurrentIndex(std::max(0, m_member->findData(presetMemberId)));

    for (const auto& p : m_plans)
        m_plan->addItem(QString("%1 (%2, %3)").arg(p->name(), p->typeDisplayName(), p->basePrice().toString()),
                        p->id());

    m_rule->setWordWrap(true);
    m_rule->setStyleSheet("color: #31708f;");
    m_start->setCalendarPopup(true);
    m_start->setDisplayFormat("yyyy-MM-dd");
    m_start->setMinimumDate(QDate::currentDate());
    m_start->setDate(QDate::currentDate());
    m_days->setSuffix(" d.");

    for (const auto& s : context.catalog().listActive()) {
        auto* item = new QListWidgetItem(QString("%1 – %2/d.").arg(s->name(), s->pricePerDay().toString()), m_services);
        item->setData(Qt::UserRole, s->id());
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Unchecked);
    }
    m_services->setMaximumHeight(150);
    m_preview->setWordWrap(true);
    m_preview->setTextFormat(Qt::RichText);
    m_preview->setMinimumHeight(90);
    m_preview->setStyleSheet("QLabel { background: #f7f7f7; padding: 6px; border: 1px solid #ddd; }");

    auto* form = new QFormLayout;
    form->addRow("Narys*:", m_member);
    form->addRow("Planas*:", m_plan);
    form->addRow("", m_rule);
    form->addRow("Pradžia*:", m_start);
    form->addRow("Trukmė*:", m_days);
    form->addRow("Galioja iki:", m_end);
    form->addRow("Paslaugos:", m_services);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(new QLabel("<b>Kaina:</b>"));
    layout->addWidget(m_preview);
    layout->addWidget(createButtons("Sudaryti narystę"));

    connect(m_plan, &QComboBox::currentIndexChanged, this, [this] { onPlanChanged(); });
    connect(m_member, &QComboBox::currentIndexChanged, this, [this] { updatePreview(); });
    connect(m_start, &QDateEdit::dateChanged, this, [this] { updatePreview(); });
    connect(m_days, &QSpinBox::valueChanged, this, [this] { updatePreview(); });
    connect(m_services, &QListWidget::itemChanged, this, [this] { updatePreview(); });

    onPlanChanged();

    setOnSave([this] {
        m_context.subscriptions().create(m_actor, memberId(), planId(), period(), serviceIds());
    });
}

const Membership* SubscriptionDialog::currentPlan() const
{
    const int index = m_plan->currentIndex();
    return index >= 0 && index < static_cast<int>(m_plans.size()) ? m_plans[static_cast<size_t>(index)].get()
                                                                   : nullptr;
}

void SubscriptionDialog::onPlanChanged()
{
    if (const Membership* plan = currentPlan()) {
        m_days->setRange(plan->minDays(), plan->maxDays());
        m_days->setValue(plan->minDays());
        m_rule->setText(plan->pricingRule());
    }
    updatePreview();
}

int SubscriptionDialog::memberId() const { return m_member->currentData().toInt(); }
int SubscriptionDialog::planId() const { return m_plan->currentData().toInt(); }

DateRange SubscriptionDialog::period() const
{
    return DateRange(m_start->date(), m_start->date().addDays(m_days->value()));
}

QList<int> SubscriptionDialog::serviceIds() const
{
    QList<int> ids;
    for (int i = 0; i < m_services->count(); ++i)
        if (m_services->item(i)->checkState() == Qt::Checked)
            ids << m_services->item(i)->data(Qt::UserRole).toInt();
    return ids;
}

void SubscriptionDialog::updatePreview()
{
    if (!currentPlan() || memberId() == 0) {
        m_preview->setText("Pasirinkite narį ir planą.");
        return;
    }
    const DateRange range = period();
    m_end->setText(QString("%1 imtinai (paskutinė diena)").arg(range.lastDay().toString("yyyy-MM-dd")));
    try {
        const PriceBreakdown price =
            m_context.subscriptions().previewPrice(m_actor, memberId(), planId(), range, serviceIds());
        QString html = QString("Planas už %1 d.: <b>%2</b><br>").arg(price.days).arg(price.planPrice.toString());
        for (const auto& line : price.lines)
            html += QString("&nbsp;&nbsp;+ %1: %2<br>").arg(line.serviceName.toHtmlEscaped(), line.price.toString());
        if (price.serviceDiscountPercent > 0)
            html += QString("<i>Paslaugoms taikoma %1 % nuolaida (metinė narystė)</i><br>")
                        .arg(price.serviceDiscountPercent);
        html += QString("<span style='font-size:13pt'>Preliminari kaina: <b>%1</b></span>").arg(price.total.toString());
        m_preview->setText(html);
    } catch (const AppException& e) {
        m_preview->setText(QString("<span style='color:#c9302c'>%1</span>").arg(e.userMessage().toHtmlEscaped()));
    }
}

bool SubscriptionDialog::validateForm()
{
    FormErrors errors;
    errors.check(memberId() > 0, m_member, "Pasirinkite narį.");
    errors.check(planId() > 0, m_plan, "Pasirinkite planą.");
    errors.check(m_start->date() >= QDate::currentDate(), m_start, "Pradžia negali būti praeityje.");
    return errors.showIfAny(this);
}

ExtendSubscriptionDialog::ExtendSubscriptionDialog(AppContext& context, const UserAccount& actor,
                                                   const Subscription& subscription, const QString& description,
                                                   QWidget* parent)
    : FormDialog(parent)
    , m_context(context)
    , m_actor(actor)
    , m_subscription(subscription)
    , m_newEnd(new QDateEdit(this))
    , m_preview(new QLabel(this))
{
    setWindowTitle(QString("Narystės Nr. %1 pratęsimas").arg(subscription.id()));
    setMinimumWidth(440);

    const QDate oldEnd = subscription.period().end();
    m_newEnd->setCalendarPopup(true);
    m_newEnd->setDisplayFormat("yyyy-MM-dd");
    m_newEnd->setMinimumDate(oldEnd.addDays(1));
    m_newEnd->setDate(oldEnd.addMonths(1));
    m_preview->setWordWrap(true);
    m_preview->setTextFormat(Qt::RichText);

    auto* form = new QFormLayout;
    form->addRow("Narystė:", new QLabel(description));
    form->addRow("Dabar galioja:", new QLabel(subscription.period().toString()));
    form->addRow("Tęsinys nuo:", new QLabel(oldEnd.toString("yyyy-MM-dd")));
    form->addRow("Nauja pabaiga*:", m_newEnd);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(new QLabel("<small>Pratęsimas sukuria naują narystę su tuo pačiu planu ir paslaugomis.</small>"));
    layout->addWidget(m_preview);
    layout->addWidget(createButtons("Pratęsti"));

    connect(m_newEnd, &QDateEdit::dateChanged, this, [this] { updatePreview(); });
    updatePreview();

    setOnSave([this] { m_context.subscriptions().extend(m_actor, m_subscription.id(), newEnd()); });
}

QDate ExtendSubscriptionDialog::newEnd() const
{
    return m_newEnd->date();
}

void ExtendSubscriptionDialog::updatePreview()
{
    QList<int> ids;
    for (const auto& line : m_subscription.services())
        ids << line.serviceId;
    try {
        const DateRange range(m_subscription.period().end(), newEnd());
        const auto price = m_context.subscriptions().previewPrice(m_actor, m_subscription.memberId(),
                                                                  m_subscription.planId(), range, ids);
        m_preview->setText(QString("Tęsinio kaina (%1 d.): <b>%2</b>").arg(price.days).arg(price.total.toString()));
    } catch (const AppException& e) {
        m_preview->setText(QString("<span style='color:#c9302c'>%1</span>").arg(e.userMessage().toHtmlEscaped()));
    }
}

bool ExtendSubscriptionDialog::validateForm()
{
    return newEnd() > m_subscription.period().end();
}

CompleteSubscriptionDialog::CompleteSubscriptionDialog(AppContext& context, const UserAccount& actor,
                                                       const Subscription& subscription,
                                                       const QString& description, QWidget* parent)
    : FormDialog(parent)
    , m_context(context)
    , m_actor(actor)
    , m_subscription(subscription)
    , m_actualEnd(new QDateEdit(this))
    , m_paidDate(new QDateEdit(this))
    , m_preview(new QLabel(this))
{
    setWindowTitle(QString("Narystės Nr. %1 užbaigimas").arg(subscription.id()));
    setMinimumWidth(460);

    const QDate today = QDate::currentDate();
    for (QDateEdit* e : { m_actualEnd, m_paidDate }) {
        e->setCalendarPopup(true);
        e->setDisplayFormat("yyyy-MM-dd");
    }
    m_actualEnd->setDateRange(subscription.period().start(), subscription.period().end());
    m_actualEnd->setDate(std::min(today, subscription.period().end()));
    m_paidDate->setMaximumDate(today);
    m_paidDate->setDate(today);
    m_preview->setTextFormat(Qt::RichText);
    m_preview->setStyleSheet("QLabel { background: #f7f7f7; padding: 6px; border: 1px solid #ddd; }");

    auto* form = new QFormLayout;
    form->addRow("Narystė:", new QLabel(description));
    form->addRow("Laikotarpis:", new QLabel(subscription.period().toString()));
    form->addRow("Apmokėti iki:", new QLabel(LateFeePolicy::dueDate(subscription.period().start())
                                                  .toString("yyyy-MM-dd")));
    form->addRow("Faktinė pabaiga*:", m_actualEnd);
    form->addRow("Apmokėjimo data*:", m_paidDate);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(m_preview);
    layout->addWidget(new QLabel("<small>Delspinigiai: 0,5 % už kiekvieną vėlavimo dieną (daugiausia 20 %). "
                                 "Lojalumo nuolaida: 5 %, jei narys klube ≥ 2 metus. "
                                 "Nutraukus anksčiau, pinigai negrąžinami.</small>"));
    layout->addWidget(createButtons("Užbaigti ir apmokėti"));

    connect(m_actualEnd, &QDateEdit::dateChanged, this, [this] { updatePreview(); });
    connect(m_paidDate, &QDateEdit::dateChanged, this, [this] { updatePreview(); });
    updatePreview();

    setOnSave([this] {
        m_context.subscriptions().complete(m_actor, m_subscription.id(), actualEnd(), paidDate());
    });
}

QDate CompleteSubscriptionDialog::actualEnd() const { return m_actualEnd->date(); }
QDate CompleteSubscriptionDialog::paidDate() const { return m_paidDate->date(); }

void CompleteSubscriptionDialog::updatePreview()
{
    try {
        const FinalAmount a = m_context.subscriptions().previewCompletion(m_actor, m_subscription.id(),
                                                                          actualEnd(), paidDate());
        m_preview->setText(QString("Preliminari kaina: %1<br>"
                                   "Delspinigiai (vėluota %2 d.): + %3<br>"
                                   "Lojalumo nuolaida: − %4<br>"
                                   "<span style='font-size:13pt'>Mokėti: <b>%5</b></span>")
                               .arg(a.preliminary.toString())
                               .arg(a.lateDays)
                               .arg(a.lateFee.toString(), a.discount.toString(), a.total.toString()));
    } catch (const AppException& e) {
        m_preview->setText(QString("<span style='color:#c9302c'>%1</span>").arg(e.userMessage().toHtmlEscaped()));
    }
}

bool CompleteSubscriptionDialog::validateForm()
{
    FormErrors errors;
    errors.check(paidDate() <= QDate::currentDate(), m_paidDate, "Apmokėjimo data negali būti ateityje.");
    errors.check(actualEnd() >= m_subscription.period().start(), m_actualEnd,
                 "Faktinė pabaiga negali būti ankstesnė už pradžią.");
    return errors.showIfAny(this);
}
