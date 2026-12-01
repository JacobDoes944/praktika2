#include "fakes/FakeRepositories.h"
#include "domain/Accounts.h"

#include <QtTest>

class TestPermissions : public QObject
{
    Q_OBJECT

private slots:
    void roleMatrix_data();
    void roleMatrix();

    void t3_memberCannotChangePlanPrice();
    void t3_administratorCannotCreateSubscription();
    void t3_managerCanChangePrice();
    void t3_disabledAccountHasNoRights();
    void t3_memberSeesOnlyOwnSubscriptions();
    void t3_onlyAdministratorManagesUsers();
    void t3_memberEditsOnlyOwnProfile();
};

void TestPermissions::roleMatrix_data()
{
    QTest::addColumn<int>("role");
    QTest::addColumn<int>("permission");
    QTest::addColumn<bool>("allowed");

    const auto A = int(Role::Administrator), M = int(Role::Manager), N = int(Role::Member);
    QTest::newRow("admin: naudotojai") << A << int(Permission::ManageUsers) << true;
    QTest::newRow("admin: auditas") << A << int(Permission::ViewAudit) << true;
    QTest::newRow("admin: narystės sudaryti") << A << int(Permission::ManageSubscriptions) << false;
    QTest::newRow("admin: plano kaina") << A << int(Permission::EditPlanPrices) << false;
    QTest::newRow("vadyb.: narystės") << M << int(Permission::ManageSubscriptions) << true;
    QTest::newRow("vadyb.: plano kaina") << M << int(Permission::EditPlanPrices) << true;
    QTest::newRow("vadyb.: naudotojai") << M << int(Permission::ManageUsers) << false;
    QTest::newRow("vadyb.: auditas") << M << int(Permission::ViewAudit) << false;
    QTest::newRow("narys: savo narystės") << N << int(Permission::ViewOwnSubscriptions) << true;
    QTest::newRow("narys: savo profilis") << N << int(Permission::EditOwnProfile) << true;
    QTest::newRow("narys: visos narystės") << N << int(Permission::ViewAllSubscriptions) << false;
    QTest::newRow("narys: plano kaina") << N << int(Permission::EditPlanPrices) << false;
}

void TestPermissions::roleMatrix()
{
    QFETCH(int, role);
    QFETCH(int, permission);
    QFETCH(bool, allowed);
    std::unique_ptr<UserAccount> user =
        UserFactory::create(Role(role), 1, "testas", QString(64, 'a'), QString(32, 'b'), true, role == int(Role::Member) ? 1 : 0);
    QCOMPARE(user->can(Permission(permission)), allowed);
    if (allowed)
        user->requirePermission(Permission(permission));
    else
        QVERIFY_THROWS_EXCEPTION(PermissionDeniedException, user->requirePermission(Permission(permission)));
}

void TestPermissions::t3_memberCannotChangePlanPrice()
{
    FakeWorld w;
    QVERIFY_THROWS_EXCEPTION(PermissionDeniedException,
                             w.planService.changePrice(*w.onaAccount, w.monthly, Money::fromCents(100)));
    QCOMPARE(w.plans.findById(w.monthly)->basePrice().cents(), qint64(3500));
    QVERIFY(!w.auditRepo.contains("CHANGE_PLAN_PRICE"));
}

void TestPermissions::t3_administratorCannotCreateSubscription()
{
    FakeWorld w;
    QVERIFY_THROWS_EXCEPTION(PermissionDeniedException,
                             w.subscriptionService.create(*w.admin, w.ona, w.monthly,
                                                          DateRange(QDate(2026, 12, 1), QDate(2026, 12, 31)), {},
                                                          FakeWorld::today()));
    QCOMPARE(w.subscriptions.count(), 0);
}

void TestPermissions::t3_managerCanChangePrice()
{
    FakeWorld w;
    w.planService.changePrice(*w.manager, w.monthly, Money::fromCents(3900));
    QCOMPARE(w.plans.findById(w.monthly)->basePrice().cents(), qint64(3900));
    QVERIFY(w.auditRepo.contains("CHANGE_PLAN_PRICE"));
}

void TestPermissions::t3_disabledAccountHasNoRights()
{
    FakeWorld w;
    auto disabled = w.manager->clone();
    disabled->setActive(false);
    QVERIFY_THROWS_EXCEPTION(PermissionDeniedException,
                             w.planService.changePrice(*disabled, w.monthly, Money::fromCents(3900)));
}

void TestPermissions::t3_memberSeesOnlyOwnSubscriptions()
{
    FakeWorld w;
    const int onaSub = w.addExistingSubscription(w.ona, w.monthly, QDate(2026, 11, 15), QDate(2026, 12, 15), 5000);
    const int petrasSub = w.addExistingSubscription(w.petras, w.monthly, QDate(2026, 11, 15), QDate(2026, 12, 15), 5000);

    QCOMPARE(int(w.subscriptionService.listMine(*w.onaAccount).size()), 1);
    QVERIFY(w.subscriptionService.findById(*w.onaAccount, onaSub));
    QVERIFY_THROWS_EXCEPTION(PermissionDeniedException, w.subscriptionService.findById(*w.onaAccount, petrasSub));
    QVERIFY_THROWS_EXCEPTION(PermissionDeniedException, w.subscriptionService.listAll(*w.onaAccount));
    QCOMPARE(int(w.subscriptionService.listAll(*w.manager).size()), 2);
}

void TestPermissions::t3_onlyAdministratorManagesUsers()
{
    FakeWorld w;
    QVERIFY_THROWS_EXCEPTION(PermissionDeniedException,
                             w.userService.createUser(*w.manager, "naujas", "Slapta123", Role::Manager));
    const int id = w.userService.createUser(*w.admin, "naujas", "Slapta123", Role::Manager);
    QCOMPARE(w.users.findById(id)->role(), Role::Manager);
    QVERIFY_THROWS_EXCEPTION(BusinessRuleException,
                             w.userService.updateUser(*w.admin, w.admin->id(), "admin", Role::Manager, 0, true));
}

void TestPermissions::t3_memberEditsOnlyOwnProfile()
{
    FakeWorld w;
    w.memberService.updateOwnProfile(*w.onaAccount, "ona.nauja@example.lt", "+37069999999");
    QCOMPARE(w.members.findById(w.ona)->email(), QString("ona.nauja@example.lt"));
    QCOMPARE(w.members.findById(w.petras)->email(), QString("petras@example.lt"));
    QVERIFY_THROWS_EXCEPTION(PermissionDeniedException, w.memberService.list(*w.onaAccount));
    QVERIFY_THROWS_EXCEPTION(PermissionDeniedException, w.memberService.updateOwnProfile(*w.manager, "x@y.lt", "+37060000000"));
}

QTEST_GUILESS_MAIN(TestPermissions)
#include "TestPermissions.moc"
