#include "data/DatabaseManager.h"
#include "data/SqliteRepositories.h"
#include "domain/Accounts.h"
#include "domain/Pricing.h"
#include "security/Security.h"

#include <QFile>
#include <QtTest>
#include <memory>

class TestSqliteRepositories : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void t9_seedLoaded();
    void t9_schemaScriptSplit();
    void t9_polymorphicObjectsFromDatabase();
    void t9_seedPasswordsVerify();
    void t9_seedPricesMatchCalculator();
    void t9_crudWithLithuanianLetters();
    void t9_uniqueEmailTranslated();
    void t9_foreignKeyProtectsHistory();
    void t9_overlapTriggerIsSecondLineOfDefence();
    void t9_subscriptionWithServicesAndCascade();
    void t9_transactionRollback();

private:
    std::unique_ptr<DatabaseManager> m_db;
    int m_counter = 0;
};

void TestSqliteRepositories::init()
{
    m_db = std::make_unique<DatabaseManager>(QString("test_%1").arg(++m_counter));
    m_db->open(":memory:");
    m_db->initializeIfEmpty(true);
}

void TestSqliteRepositories::cleanup()
{
    m_db.reset();
}

void TestSqliteRepositories::t9_seedLoaded()
{
    QCOMPARE(int(SqliteMemberRepository(*m_db).findAll().size()), 10);
    QCOMPARE(int(SqliteUserRepository(*m_db).findAll().size()), 10);
    QCOMPARE(int(SqliteMembershipPlanRepository(*m_db).findAll().size()), 10);
    QCOMPARE(int(SqliteServiceRepository(*m_db).findAll().size()), 8);
    QCOMPARE(int(SqliteSubscriptionRepository(*m_db).findAll().size()), 10);
    m_db->initializeIfEmpty(true);
    QCOMPARE(int(SqliteMemberRepository(*m_db).findAll().size()), 10);
}

void TestSqliteRepositories::t9_schemaScriptSplit()
{
    QFile file(":/sql/schema.sql");
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(DatabaseManager::splitSqlScript(QString::fromUtf8(file.readAll())).size(), 13);
}

void TestSqliteRepositories::t9_polymorphicObjectsFromDatabase()
{
    SqliteMembershipPlanRepository plans(*m_db);
    QCOMPARE(plans.findById(1)->typeName(), QString("Monthly"));
    QCOMPARE(plans.findById(5)->typeName(), QString("Annual"));
    QCOMPARE(plans.findById(8)->typeName(), QString("DayPass"));
    QCOMPARE(plans.findById(5)->serviceDiscountPercent(), 20);

    SqliteUserRepository users(*m_db);
    QCOMPARE(users.findByUsername("admin")->role(), Role::Administrator);
    QCOMPARE(users.findByUsername("vadybininkas")->role(), Role::Manager);
    QCOMPARE(users.findByUsername("jonas")->linkedMemberId(), 1);
}

void TestSqliteRepositories::t9_seedPasswordsVerify()
{
    SqliteUserRepository users(*m_db);
    Sha256PasswordHasher hasher;
    const auto check = [&](const char* name, const char* password) {
        auto u = users.findByUsername(name);
        return u && hasher.verify(password, u->passwordSalt(), u->passwordHash());
    };
    QVERIFY(check("admin", "Admin123!"));
    QVERIFY(check("vadybininkas", "Vadyb123!"));
    QVERIFY(check("jonas", "Narys123!"));
    QVERIFY(!check("admin", "Narys123!"));
}

void TestSqliteRepositories::t9_seedPricesMatchCalculator()
{
    SqliteSubscriptionRepository subscriptions(*m_db);
    SqliteMembershipPlanRepository plans(*m_db);
    SqliteServiceRepository services(*m_db);
    PricingCalculator calc;
    for (const auto& s : subscriptions.findAll()) {
        QList<int> ids;
        for (const auto& line : s->services())
            ids << line.serviceId;
        auto plan = plans.findById(s->planId());
        plan->setActive(true);
        const auto price = calc.preliminary(*plan, s->period(), services.findByIds(ids));
        QVERIFY2(price.total == s->preliminaryPrice(), qPrintable(QString("Narystė #%1").arg(s->id())));
    }
}

void TestSqliteRepositories::t9_crudWithLithuanianLetters()
{
    SqliteMemberRepository members(*m_db);
    Member m;
    m.setFirstName("Žydrūnas");
    m.setLastName("Šimkus");
    m.setEmail("zydrunas@example.lt");
    m.setPhone("+37060000011");
    m.setBirthDate(QDate(2000, 1, 1));
    m.setHealthCertValidUntil(QDate(2027, 12, 31));
    const int id = members.add(m);

    auto loaded = members.findById(id);
    QCOMPARE(loaded->fullName(), QString("Žydrūnas Šimkus"));
    QCOMPARE(loaded->healthCertValidUntil(), QDate(2027, 12, 31));
    QCOMPARE(int(members.search("Šimk").size()), 1);

    loaded->setStatus(MemberStatus::Suspended);
    members.update(*loaded);
    QCOMPARE(members.findById(id)->status(), MemberStatus::Suspended);

    members.remove(id);
    QVERIFY(!members.findById(id));
}

void TestSqliteRepositories::t9_uniqueEmailTranslated()
{
    SqliteMemberRepository members(*m_db);
    Member copy = *members.findById(1);
    copy.setEmail("JONAS.PETRAITIS@gmail.com");
    try {
        members.add(copy);
        QFAIL("Turėjo būti išmesta DatabaseException");
    } catch (const DatabaseException& e) {
        QCOMPARE(e.userMessage(), QString("Toks el. paštas jau užregistruotas."));
        QVERIFY(!e.technicalDetails().isEmpty());
    }
}

void TestSqliteRepositories::t9_foreignKeyProtectsHistory()
{
    QVERIFY_THROWS_EXCEPTION(DatabaseException, SqliteMemberRepository(*m_db).remove(1));
    QVERIFY(SqliteMemberRepository(*m_db).findById(1));
    QVERIFY_THROWS_EXCEPTION(DatabaseException, SqliteMembershipPlanRepository(*m_db).remove(1));
}

void TestSqliteRepositories::t9_overlapTriggerIsSecondLineOfDefence()
{
    SqliteSubscriptionRepository subscriptions(*m_db);
    QVERIFY(subscriptions.hasOverlappingActive(2, DateRange(QDate(2026, 12, 1), QDate(2026, 12, 31))));
    Subscription overlap(2, 1, 2, DateRange(QDate(2026, 12, 1), QDate(2026, 12, 31)), Money::fromCents(3500));
    try {
        subscriptions.add(overlap);
        QFAIL("Trigeris turėjo atmesti persidengiančią narystę");
    } catch (const DatabaseException& e) {
        QCOMPARE(e.userMessage(), QString("Narys jau turi aktyvią narystę šiam laikotarpiui."));
    }
    Subscription next(2, 1, 2, DateRange(QDate(2026, 12, 15), QDate(2027, 1, 14)), Money::fromCents(3500));
    QVERIFY(subscriptions.add(next) > 0);
}

void TestSqliteRepositories::t9_subscriptionWithServicesAndCascade()
{
    SqliteSubscriptionRepository subscriptions(*m_db);
    std::vector<SubscriptionServiceLine> lines{ { 1, "Sauna", Money::fromCents(2400) }, { 3, "Spintelė", Money::fromCents(900) } };
    Subscription s(4, 1, 2, DateRange(QDate(2027, 1, 1), QDate(2027, 1, 31)), Money::fromCents(6800), lines);
    const int id = subscriptions.add(s);
    auto loaded = subscriptions.findById(id);
    QCOMPARE(int(loaded->services().size()), 2);
    QCOMPARE(loaded->servicesTotal().cents(), qint64(3300));

    loaded->complete(QDate(2027, 1, 31), QDate(2027, 1, 3), Money(), Money());
    subscriptions.update(*loaded);
    QCOMPARE(subscriptions.findById(id)->status(), SubscriptionStatus::Completed);

    subscriptions.remove(id);
    QSqlQuery q = m_db->prepare("SELECT COUNT(*) FROM SubscriptionServices WHERE SubscriptionId = :id");
    q.bindValue(":id", id);
    m_db->exec(q, "cascade");
    QVERIFY(q.next());
    QCOMPARE(q.value(0).toInt(), 0);
}

void TestSqliteRepositories::t9_transactionRollback()
{
    SqliteServiceRepository services(*m_db);
    {
        TransactionGuard tx(*m_db);
        services.add(Service(0, "Laikina", Money::fromCents(10)));
        QCOMPARE(int(services.findAll().size()), 9);
    }
    QCOMPARE(int(services.findAll().size()), 8);
}

QTEST_GUILESS_MAIN(TestSqliteRepositories)
#include "TestSqliteRepositories.moc"
