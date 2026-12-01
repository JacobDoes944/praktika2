#include "fakes/FakeRepositories.h"

#include <QRegularExpression>
#include <QSet>
#include <QtTest>

class TestPasswordHasher : public QObject
{
    Q_OBJECT

private slots:
    void t8_hashFormat();
    void t8_sameInputSameHash();
    void t8_differentSaltDifferentHash();
    void t8_verify();
    void t8_saltIsRandom();
    void t8_matchesSeedData();
    void t8_passwordNotStoredInPlainText();

    void login_success();
    void login_wrongPasswordAndUnknownUserSameMessage();
    void login_disabledAccount();
    void register_createsMemberAndAccount();
    void register_duplicateEmailRejected();
    void changePassword();
};

static const QRegularExpression hex64("^[0-9a-f]{64}$");

void TestPasswordHasher::t8_hashFormat()
{
    Sha256PasswordHasher hasher;
    QVERIFY(hex64.match(hasher.hash("Admin123!", hasher.generateSalt())).hasMatch());
}

void TestPasswordHasher::t8_sameInputSameHash()
{
    Sha256PasswordHasher hasher;
    const QString salt = hasher.generateSalt();
    QCOMPARE(hasher.hash("Narys123!", salt), hasher.hash("Narys123!", salt));
}

void TestPasswordHasher::t8_differentSaltDifferentHash()
{
    Sha256PasswordHasher hasher;
    QVERIFY(hasher.hash("Narys123!", hasher.generateSalt()) != hasher.hash("Narys123!", hasher.generateSalt()));
}

void TestPasswordHasher::t8_verify()
{
    Sha256PasswordHasher hasher;
    const QString salt = hasher.generateSalt();
    const QString stored = hasher.hash("Slapta123", salt);
    QVERIFY(hasher.verify("Slapta123", salt, stored));
    QVERIFY(!hasher.verify("slapta123", salt, stored));
    QVERIFY(!hasher.verify("Slapta1234", salt, stored));
    QVERIFY(!hasher.verify("", salt, stored));
}

void TestPasswordHasher::t8_saltIsRandom()
{
    Sha256PasswordHasher hasher;
    QSet<QString> salts;
    for (int i = 0; i < 50; ++i)
        salts.insert(hasher.generateSalt());
    QCOMPARE(salts.size(), 50);
    QCOMPARE(hasher.generateSalt().size(), 32);
}

void TestPasswordHasher::t8_matchesSeedData()
{
    Sha256PasswordHasher hasher;
    QVERIFY(hasher.verify("Admin123!", "84b71c28845634d310bda6516f668b47",
                          "aa111fa617a9b3c880b042d8a4067863721b1bac93b80b53a83c65d35d7bcc43"));
    QVERIFY(hasher.verify("Vadyb123!", "da866f9011d5896e53b4e298558d07c3",
                          "f2668add4c8b31fb34c9a202eef70045bae40293d91d94f8f5879f05527ec862"));
}

void TestPasswordHasher::t8_passwordNotStoredInPlainText()
{
    FakeWorld w;
    auto admin = w.users.findByUsername("admin");
    QVERIFY(!admin->passwordHash().contains("Admin123!"));
    QCOMPARE(admin->passwordHash().size(), 64);
}

void TestPasswordHasher::login_success()
{
    FakeWorld w;
    auto user = w.auth.login("ADMIN", "Admin123!");
    QCOMPARE(user->role(), Role::Administrator);
    QVERIFY(w.auditRepo.contains("LOGIN"));
}

void TestPasswordHasher::login_wrongPasswordAndUnknownUserSameMessage()
{
    FakeWorld w;
    QString wrongPassword, unknownUser;
    try { w.auth.login("admin", "Blogas123"); } catch (const AuthenticationException& e) { wrongPassword = e.userMessage(); }
    try { w.auth.login("nera", "Blogas123"); } catch (const AuthenticationException& e) { unknownUser = e.userMessage(); }
    QVERIFY(!wrongPassword.isEmpty());
    QCOMPARE(wrongPassword, unknownUser);
    QVERIFY(w.auditRepo.contains("LOGIN_FAILED"));
}

void TestPasswordHasher::login_disabledAccount()
{
    FakeWorld w;
    auto manager = w.users.findByUsername("vadybininkas");
    manager->setActive(false);
    w.users.update(*manager);
    QVERIFY_THROWS_EXCEPTION(AuthenticationException, w.auth.login("vadybininkas", "Vadyb123!"));
}

void TestPasswordHasher::register_createsMemberAndAccount()
{
    FakeWorld w;
    RegistrationData data;
    data.firstName = "Žydrūnas";
    data.lastName = "Šimkus";
    data.email = "zydrunas@example.lt";
    data.phone = "+37060000011";
    data.birthDate = QDate(2000, 1, 1);
    data.username = "zydrunas";
    data.password = "Slapta123";
    const int userId = w.auth.registerMember(data, FakeWorld::today());

    auto user = w.auth.login("zydrunas", "Slapta123");
    QCOMPARE(user->id(), userId);
    QCOMPARE(user->role(), Role::Member);
    QCOMPARE(w.members.findById(user->linkedMemberId())->fullName(), QString("Žydrūnas Šimkus"));
    QCOMPARE(w.tx.committed, 1);
}

void TestPasswordHasher::register_duplicateEmailRejected()
{
    FakeWorld w;
    RegistrationData data;
    data.firstName = "Ona";
    data.lastName = "Kita";
    data.email = "ONA@example.lt";
    data.phone = "+37060000011";
    data.birthDate = QDate(2000, 1, 1);
    data.username = "kitaona";
    data.password = "Slapta123";
    const int before = w.members.count();
    QVERIFY_THROWS_EXCEPTION(ValidationException, w.auth.registerMember(data, FakeWorld::today()));
    QCOMPARE(w.members.count(), before);
}

void TestPasswordHasher::changePassword()
{
    FakeWorld w;
    auto ona = w.auth.login("ona", "Narys123!");
    QVERIFY_THROWS_EXCEPTION(AuthenticationException, w.auth.changePassword(*ona, "Blogas123", "Naujas123"));
    QVERIFY_THROWS_EXCEPTION(ValidationException, w.auth.changePassword(*ona, "Narys123!", "trumpas"));
    w.auth.changePassword(*ona, "Narys123!", "Naujas123");
    QVERIFY(w.auth.login("ona", "Naujas123"));
    QVERIFY_THROWS_EXCEPTION(AuthenticationException, w.auth.login("ona", "Narys123!"));
}

QTEST_GUILESS_MAIN(TestPasswordHasher)
#include "TestPasswordHasher.moc"
