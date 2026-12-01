#include "fakes/FakeRepositories.h"

#include <QtTest>

class TestSubscriptionRules : public QObject
{
    Q_OBJECT

private slots:
    void dateRangeOverlap_data();
    void dateRangeOverlap();

    void t1_createValidSubscription();
    void t1_overlappingSubscriptionRejected();
    void t1_adjacentSubscriptionAllowed();
    void t1_extendCreatesFollowingSubscription();

    void t2_ineligibleMember_data();
    void t2_ineligibleMember();

    void t4_invalidInput_data();
    void t4_invalidInput();
    void t4_endBeforeStartRejectedByDateRange();
    void t4_inactivePlanAndService();
    void t4_unknownServiceAndMember();
};

void TestSubscriptionRules::dateRangeOverlap_data()
{
    QTest::addColumn<QDate>("s2");
    QTest::addColumn<QDate>("e2");
    QTest::addColumn<bool>("overlaps");
    QTest::newRow("tas pats") << QDate(2026, 12, 1) << QDate(2026, 12, 31) << true;
    QTest::newRow("viduje") << QDate(2026, 12, 10) << QDate(2026, 12, 11) << true;
    QTest::newRow("dalinai prieš") << QDate(2026, 11, 20) << QDate(2026, 12, 2) << true;
    QTest::newRow("gretimas po") << QDate(2026, 12, 31) << QDate(2027, 1, 30) << false;
    QTest::newRow("gretimas prieš") << QDate(2026, 11, 1) << QDate(2026, 12, 1) << false;
    QTest::newRow("toli") << QDate(2027, 3, 1) << QDate(2027, 4, 1) << false;
}

void TestSubscriptionRules::dateRangeOverlap()
{
    QFETCH(QDate, s2);
    QFETCH(QDate, e2);
    QFETCH(bool, overlaps);
    const DateRange first(QDate(2026, 12, 1), QDate(2026, 12, 31));
    const DateRange second(s2, e2);
    QCOMPARE(first.overlaps(second), overlaps);
    QCOMPARE(second.overlaps(first), overlaps);
}

void TestSubscriptionRules::t1_createValidSubscription()
{
    FakeWorld w;
    const DateRange period(QDate(2026, 12, 1), QDate(2026, 12, 31));
    const int id = w.subscriptionService.create(*w.manager, w.ona, w.monthly, period, { w.sauna, w.trainer },
                                                FakeWorld::today());
    const auto s = w.subscriptions.findById(id);
    QVERIFY(s);
    QCOMPARE(s->status(), SubscriptionStatus::Active);
    QCOMPARE(s->memberId(), w.ona);
    QCOMPARE(s->createdByUserId(), w.manager->id());
    QCOMPARE(int(s->services().size()), 2);
    QCOMPARE(s->preliminaryPrice().cents(), qint64(3500 + (80 + 300) * 30));
    QVERIFY(w.auditRepo.contains("CREATE_SUBSCRIPTION"));
}

void TestSubscriptionRules::t1_overlappingSubscriptionRejected()
{
    FakeWorld w;
    w.subscriptionService.create(*w.manager, w.ona, w.monthly, DateRange(QDate(2026, 12, 1), QDate(2026, 12, 31)), {},
                                 FakeWorld::today());
    QVERIFY_THROWS_EXCEPTION(BusinessRuleException,
                             w.subscriptionService.create(*w.manager, w.ona, w.monthly,
                                                          DateRange(QDate(2026, 12, 15), QDate(2027, 1, 14)), {},
                                                          FakeWorld::today()));
    QCOMPARE(w.subscriptions.count(), 1);
}

void TestSubscriptionRules::t1_adjacentSubscriptionAllowed()
{
    FakeWorld w;
    w.subscriptionService.create(*w.manager, w.ona, w.monthly, DateRange(QDate(2026, 12, 1), QDate(2026, 12, 31)), {},
                                 FakeWorld::today());
    w.subscriptionService.create(*w.manager, w.ona, w.monthly, DateRange(QDate(2026, 12, 31), QDate(2027, 1, 30)), {},
                                 FakeWorld::today());
    QCOMPARE(w.subscriptions.count(), 2);
}

void TestSubscriptionRules::t1_extendCreatesFollowingSubscription()
{
    FakeWorld w;
    const int first = w.subscriptionService.create(*w.manager, w.ona, w.monthly,
                                                   DateRange(QDate(2026, 12, 1), QDate(2026, 12, 31)), { w.sauna },
                                                   FakeWorld::today());
    const int second = w.subscriptionService.extend(*w.manager, first, QDate(2027, 1, 30), FakeWorld::today());
    const auto s = w.subscriptions.findById(second);
    QCOMPARE(s->period().start(), QDate(2026, 12, 31));
    QCOMPARE(s->planId(), w.monthly);
    QCOMPARE(int(s->services().size()), 1);
}

void TestSubscriptionRules::t2_ineligibleMember_data()
{
    QTest::addColumn<QString>("who");
    QTest::newRow("pažyma baigėsi") << "tomas";
    QTest::newRow("sustabdytas") << "egle";
    QTest::newRow("užblokuotas") << "ieva";
    QTest::newRow("be pažymos") << "darius";
}

void TestSubscriptionRules::t2_ineligibleMember()
{
    QFETCH(QString, who);
    FakeWorld w;
    const int memberId = who == "tomas" ? w.tomas : who == "egle" ? w.egle : who == "ieva" ? w.ieva : w.darius;
    QVERIFY_THROWS_EXCEPTION(BusinessRuleException,
                             w.subscriptionService.create(*w.manager, memberId, w.monthly,
                                                          DateRange(QDate(2026, 12, 1), QDate(2026, 12, 31)), {},
                                                          FakeWorld::today()));
    QCOMPARE(w.subscriptions.count(), 0);
}

void TestSubscriptionRules::t4_invalidInput_data()
{
    QTest::addColumn<QString>("plan");
    QTest::addColumn<QDate>("start");
    QTest::addColumn<int>("days");
    QTest::newRow("pradžia praeityje") << "monthly" << QDate(2026, 11, 1) << 30;
    QTest::newRow("mėnesinė per trumpa (10 d.)") << "monthly" << QDate(2026, 12, 1) << 10;
    QTest::newRow("mėnesinė per ilga (400 d.)") << "monthly" << QDate(2026, 12, 1) << 400;
    QTest::newRow("metinė per trumpa (100 d.)") << "annual" << QDate(2026, 12, 1) << 100;
    QTest::newRow("dienos bilietas 8 d.") << "daypass" << QDate(2026, 12, 1) << 8;
}

void TestSubscriptionRules::t4_invalidInput()
{
    QFETCH(QString, plan);
    QFETCH(QDate, start);
    QFETCH(int, days);
    FakeWorld w;
    const int planId = plan == "monthly" ? w.monthly : plan == "annual" ? w.annual : w.dayPass;
    QVERIFY_THROWS_EXCEPTION(ValidationException,
                             w.subscriptionService.create(*w.manager, w.ona, planId,
                                                          DateRange(start, start.addDays(days)), {}, FakeWorld::today()));
    QCOMPARE(w.subscriptions.count(), 0);
}

void TestSubscriptionRules::t4_endBeforeStartRejectedByDateRange()
{
    QVERIFY_THROWS_EXCEPTION(ValidationException, (void)DateRange(QDate(2026, 12, 10), QDate(2026, 12, 1)));
    QVERIFY_THROWS_EXCEPTION(ValidationException, (void)DateRange(QDate(2026, 12, 10), QDate(2026, 12, 10)));
}

void TestSubscriptionRules::t4_inactivePlanAndService()
{
    FakeWorld w;
    const DateRange period(QDate(2026, 12, 1), QDate(2026, 12, 31));
    QVERIFY_THROWS_EXCEPTION(BusinessRuleException,
                             w.subscriptionService.create(*w.manager, w.ona, w.oldMonthly, period, {}, FakeWorld::today()));
    QVERIFY_THROWS_EXCEPTION(BusinessRuleException,
                             w.subscriptionService.create(*w.manager, w.ona, w.monthly, period, { w.oldService },
                                                          FakeWorld::today()));
}

void TestSubscriptionRules::t4_unknownServiceAndMember()
{
    FakeWorld w;
    const DateRange period(QDate(2026, 12, 1), QDate(2026, 12, 31));
    QVERIFY_THROWS_EXCEPTION(NotFoundException,
                             w.subscriptionService.create(*w.manager, w.ona, w.monthly, period, { 999 }, FakeWorld::today()));
    QVERIFY_THROWS_EXCEPTION(NotFoundException,
                             w.subscriptionService.create(*w.manager, 999, w.monthly, period, {}, FakeWorld::today()));
}

QTEST_GUILESS_MAIN(TestSubscriptionRules)
#include "TestSubscriptionRules.moc"
