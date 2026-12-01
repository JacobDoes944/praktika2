#include "ui/UiCommon.h"
#include "domain/Core.h"

#include <QDebug>
#include <QMessageBox>
#include <QPushButton>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QRegularExpression>
#include <QRegularExpressionValidator>

namespace UiMessages {

void showError(QWidget* parent, const AppException& error)
{
    QString title = "Klaida";
    QMessageBox::Icon icon = QMessageBox::Warning;
    if (dynamic_cast<const ValidationException*>(&error)) {
        title = "Neteisingi duomenys";
    } else if (dynamic_cast<const BusinessRuleException*>(&error)) {
        title = "Veiksmas negalimas";
    } else if (dynamic_cast<const PermissionDeniedException*>(&error)) {
        title = "Nėra teisės";
        icon = QMessageBox::Critical;
    } else if (dynamic_cast<const AuthenticationException*>(&error)) {
        title = "Prisijungimas";
    } else if (dynamic_cast<const NotFoundException*>(&error)) {
        title = "Nerasta";
    } else if (auto db = dynamic_cast<const DatabaseException*>(&error)) {
        title = "Duomenų bazės klaida";
        icon = QMessageBox::Critical;
        qWarning() << "DB klaida:" << db->technicalDetails();
    }
    QMessageBox box(icon, title, error.userMessage(), QMessageBox::Ok, parent);
    box.exec();
}

void showUnexpected(QWidget* parent, const std::exception& error)
{
    qWarning() << "Netikėta klaida:" << error.what();
    QMessageBox::critical(parent, "Netikėta klaida",
                          "Įvyko netikėta klaida. Veiksmas neatliktas.\n\n" + QString::fromUtf8(error.what()));
}

void info(QWidget* parent, const QString& text)
{
    QMessageBox::information(parent, "Informacija", text);
}

void warning(QWidget* parent, const QString& text)
{
    QMessageBox::warning(parent, "Patikrinkite duomenis", text);
}

bool confirm(QWidget* parent, const QString& text)
{
    QMessageBox box(QMessageBox::Question, "Patvirtinimas", text, QMessageBox::NoButton, parent);
    QPushButton* yes = box.addButton("Taip", QMessageBox::YesRole);
    box.addButton("Ne", QMessageBox::NoRole);
    box.exec();
    return box.clickedButton() == yes;
}

}

namespace UiValidators {

static void setPattern(QLineEdit* edit, const QString& pattern)
{
    edit->setValidator(new QRegularExpressionValidator(QRegularExpression(pattern), edit));
}

void setUsernameValidator(QLineEdit* edit)
{
    setPattern(edit, Validation::usernamePattern());
    edit->setMaxLength(30);
}

void setPhoneValidator(QLineEdit* edit)
{
    setPattern(edit, Validation::phonePattern());
    edit->setPlaceholderText("+37061234567");
}

void setPersonNameValidator(QLineEdit* edit)
{
    setPattern(edit, Validation::personNamePattern());
    edit->setMaxLength(50);
}

void setupMoneyBox(QDoubleSpinBox* box)
{
    box->setDecimals(2);
    box->setRange(0.01, 99999.99);
    box->setSingleStep(1.0);
    box->setSuffix(" €");
    box->setLocale(QLocale(QLocale::Lithuanian, QLocale::Lithuania));
}

}

void FormErrors::check(bool ok, QWidget* field, const QString& message)
{
    if (!field)
        return;
    if (ok) {
        field->setStyleSheet(QString());
        return;
    }
    field->setStyleSheet("border: 1px solid #d9534f; background: #fff3f3;");
    m_messages << message;
    if (!m_firstInvalid)
        m_firstInvalid = field;
}

bool FormErrors::showIfAny(QWidget* parent) const
{
    if (m_messages.isEmpty())
        return true;
    UiMessages::warning(parent, "Pataisykite pažymėtus laukus:\n\n• " + m_messages.join("\n• "));
    if (m_firstInvalid)
        m_firstInvalid->setFocus();
    return false;
}
