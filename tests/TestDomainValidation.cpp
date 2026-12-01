#include "domain/Entities.h"
#include "domain/Core.h"
#include "domain/Memberships.h"

#include <QtTest>

class TestDomainValidation : public QObject
{
    Q_OBJECT

private slots:
    void t7_planPriceMustBePositive_data();
    void t7_planPriceMustBePositive();
    void t7_servicePriceMustBePositive();
    void t7_unknownPlanType();
    void t7_email_data();
    void t7_email();
    void t7_phone_data();
    void t7_phone();
    void t7_memberAge();
    void t7_password_data();
    void t7_password();
    void money_formatting();
    void money_percentRounding();
};

void TestDomainValidation::t7_planPriceMustBePositive_data()
{
    QTest::addColumn<qint64>("price");
    QTest::newRow("0 €") << qint64(0);
    QTest::newRow("-5 €") << qint64(-500);
}

void TestDomainValidation::t7_planPriceMustBePositive()
{
    QFETCH(qint64, price);
    auto plan = MembershipFactory::create("Monthly", 1, "Mėnesio", Money::fromCents(3500));
    QVERIFY_THROWS_EXCEPTION(ValidationException, plan->setBasePrice(Money::fromCents(price)));
    QCOMPARE(plan->basePrice().cents(), qint64(3500));
    QVERIFY_THROWS_EXCEPTION(ValidationException, MembershipFactory::create("Annual", 0, "X plan", Money::fromCents(price)));
}

void TestDomainValidation::t7_servicePriceMustBePositive()
{
    Service sauna(1, "Sauna", Money::fromCents(80));
    QVERIFY_THROWS_EXCEPTION(ValidationException, sauna.setPricePerDay(Money::fromCents(0)));
    QCOMPARE(sauna.pricePerDay().cents(), qint64(80));
    QVERIFY_THROWS_EXCEPTION(ValidationException, sauna.setName("S"));
}

void TestDomainValidation::t7_unknownPlanType()
{
    QVERIFY_THROWS_EXCEPTION(ValidationException, MembershipFactory::create("Weekly", 0, "Savaitė", Money::fromCents(1000)));
}

void TestDomainValidation::t7_email_data()
{
    QTest::addColumn<QString>("email");
    QTest::addColumn<bool>("valid");
    QTest::newRow("teisingas") << "jonas@gmail.com" << true;
    QTest::newRow("su tašku") << "jonas.petraitis@stud.viko.lt" << true;
    QTest::newRow("be @") << "jonas.gmail.com" << false;
    QTest::newRow("be domeno") << "jonas@" << false;
    QTest::newRow("tarpas") << "jo nas@gmail.com" << false;
    QTest::newRow("tuščias") << "" << false;
}

void TestDomainValidation::t7_email()
{
    QFETCH(QString, email);
    QFETCH(bool, valid);
    QCOMPARE(Validation::isValidEmail(email), valid);
    Member m;
    if (valid) {
        m.setEmail(email);
        QCOMPARE(m.email(), email);
    } else {
        QVERIFY_THROWS_EXCEPTION(ValidationException, m.setEmail(email));
        QVERIFY(m.email().isEmpty());
    }
}

void TestDomainValidation::t7_phone_data()
{
    QTest::addColumn<QString>("phone");
    QTest::addColumn<bool>("valid");
    QTest::newRow("+370") << "+37061234567" << true;
    QTest::newRow("8...") << "861234567" << true;
    QTest::newRow("per trumpas") << "+3706" << false;
    QTest::newRow("raidės") << "+3706123abc7" << false;
}

void TestDomainValidation::t7_phone()
{
    QFETCH(QString, phone);
    QFETCH(bool, valid);
    QCOMPARE(Validation::isValidPhone(phone), valid);
}

void TestDomainValidation::t7_memberAge()
{
    const QDate today(2026, 11, 30);
    Member m;
    m.setBirthDate(QDate(2012, 11, 30), today);
    QCOMPARE(m.birthDate(), QDate(2012, 11, 30));
    QVERIFY_THROWS_EXCEPTION(ValidationException, m.setBirthDate(QDate(2012, 12, 1), today));
    QCOMPARE(m.birthDate(), QDate(2012, 11, 30));
    QVERIFY_THROWS_EXCEPTION(ValidationException, m.setBirthDate(QDate(2027, 1, 1), today));
}

void TestDomainValidation::t7_password_data()
{
    QTest::addColumn<QString>("password");
    QTest::addColumn<bool>("valid");
    QTest::newRow("tinkamas") << "Slapta123" << true;
    QTest::newRow("per trumpas") << "Ab1" << false;
    QTest::newRow("be skaitmens") << "Slaptazodis" << false;
    QTest::newRow("be raidės") << "12345678" << false;
}

void TestDomainValidation::t7_password()
{
    QFETCH(QString, password);
    QFETCH(bool, valid);
    QCOMPARE(Validation::passwordProblem(password).isEmpty(), valid);
}

void TestDomainValidation::money_formatting()
{
    QCOMPARE(Money::fromCents(1250).toString(), QString("12,50 €"));
    QCOMPARE(Money::fromCents(5).toString(), QString("0,05 €"));
    QCOMPARE(Money::fromCents(1250).toPlainString(), QString("12.50"));
    QCOMPARE(Money::fromDouble(12.345).cents(), qint64(1235));
}

void TestDomainValidation::money_percentRounding()
{
    QCOMPARE(Money::fromCents(10600).percent(1.5).cents(), qint64(159));
    QCOMPARE(Money::fromCents(16500).percent(5).cents(), qint64(825));
    QCOMPARE(Money::fromCents(1560).percent(5).cents(), qint64(78));
}

QTEST_GUILESS_MAIN(TestDomainValidation)
#include "TestDomainValidation.moc"
