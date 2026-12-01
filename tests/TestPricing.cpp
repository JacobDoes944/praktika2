#include "fakes/FakeRepositories.h"
#include "domain/Pricing.h"

#include <QtTest>

class TestPricing : public QObject
{
    Q_OBJECT

private slots:
    void basePrice_data();
    void basePrice();
    void annualPlan_givesServiceDiscount();
    void preliminary_rejectsInactivePlanAndService();

    void lateFee_data();
    void lateFee();

    void t5_completeWithLateFeeAndLoyaltyDiscount();
    void t5_completeWithoutDiscountForNewMember();
    void t5_earlyTerminationGivesNoRefund();
    void t5_cannotCompleteTwice();
    void t5_paidDateInFutureRejected();

    void t6_cancelFutureSubscription();
    void t6_cannotCancelStartedSubscription();
};

void TestPricing::basePrice_data()
{
    QTest::addColumn<QString>("type");
    QTest::addColumn<qint64>("basePrice");
    QTest::addColumn<int>("days");
    QTest::addColumn<qint64>("expected");

    QTest::newRow("Mėnesinė 30 d.") << "Monthly" << qint64(3500) << 30 << qint64(3500);
    QTest::newRow("Mėnesinė 31 d.") << "Monthly" << qint64(3500) << 31 << qint64(7000);
    QTest::newRow("Mėnesinė 90 d.") << "Monthly" << qint64(5500) << 90 << qint64(16500);
    QTest::newRow("Metinė 365 d.") << "Annual" << qint64(35000) << 365 << qint64(35000);
    QTest::newRow("Metinė 366 d.") << "Annual" << qint64(35000) << 366 << qint64(70000);
    QTest::newRow("Dienos 1 d.") << "DayPass" << qint64(800) << 1 << qint64(800);
    QTest::newRow("Dienos 2 d.") << "DayPass" << qint64(800) << 2 << qint64(1600);
}

void TestPricing::basePrice()
{
    QFETCH(QString, type);
    QFETCH(qint64, basePrice);
    QFETCH(int, days);
    QFETCH(qint64, expected);

    std::unique_ptr<Membership> plan = MembershipFactory::create(type, 1, "Planas", Money::fromCents(basePrice));
    QCOMPARE(plan->calculateBasePrice(days).cents(), expected);
}

void TestPricing::annualPlan_givesServiceDiscount()
{
    FakeWorld w;
    PricingCalculator calc;
    const DateRange year(QDate(2027, 1, 1), QDate(2028, 1, 1));
    const auto price = calc.preliminary(*w.plans.findById(w.annual), year, w.services.findByIds({ w.sauna }));
    QCOMPARE(price.serviceDiscountPercent, 20);
    QCOMPARE(price.servicesPrice.cents(), qint64(23360));
    QCOMPARE(price.total.cents(), qint64(35000 + 23360));

    const DateRange month(QDate(2027, 1, 1), QDate(2027, 1, 31));
    const auto monthly = calc.preliminary(*w.plans.findById(w.monthly), month, w.services.findByIds({ w.sauna }));
    QCOMPARE(monthly.serviceDiscountPercent, 0);
    QCOMPARE(monthly.total.cents(), qint64(3500 + 80 * 30));
}

void TestPricing::preliminary_rejectsInactivePlanAndService()
{
    FakeWorld w;
    PricingCalculator calc;
    const DateRange month(QDate(2027, 1, 1), QDate(2027, 1, 31));
    QVERIFY_THROWS_EXCEPTION(BusinessRuleException,
                             calc.preliminary(*w.plans.findById(w.oldMonthly), month, {}));
    QVERIFY_THROWS_EXCEPTION(BusinessRuleException,
                             calc.preliminary(*w.plans.findById(w.monthly), month, w.services.findByIds({ w.oldService })));
}

void TestPricing::lateFee_data()
{
    QTest::addColumn<QDate>("paid");
    QTest::addColumn<int>("lateDays");
    QTest::addColumn<qint64>("fee");

    const QDate start(2026, 11, 1);
    QTest::newRow("apmokėta iš anksto") << start.addDays(-3) << 0 << qint64(0);
    QTest::newRow("paskutinė termino diena") << start.addDays(7) << 0 << qint64(0);
    QTest::newRow("1 d. vėluoja") << start.addDays(8) << 1 << qint64(50);
    QTest::newRow("10 d. vėluoja") << start.addDays(17) << 10 << qint64(500);
    QTest::newRow("40 d. – riba 20 %") << start.addDays(47) << 40 << qint64(2000);
    QTest::newRow("100 d. – vis tiek 20 %") << start.addDays(107) << 100 << qint64(2000);
}

void TestPricing::lateFee()
{
    QFETCH(QDate, paid);
    QFETCH(int, lateDays);
    QFETCH(qint64, fee);
    const QDate start(2026, 11, 1);
    QCOMPARE(LateFeePolicy::lateDays(start, paid), lateDays);
    QCOMPARE(LateFeePolicy::calculate(Money::fromCents(10000), start, paid).cents(), fee);
}

void TestPricing::t5_completeWithLateFeeAndLoyaltyDiscount()
{
    FakeWorld w;
    const int id = w.addExistingSubscription(w.ona, w.monthly, QDate(2026, 11, 15), QDate(2026, 12, 15), 5000);
    const FinalAmount a = w.subscriptionService.complete(*w.manager, id, FakeWorld::today(), FakeWorld::today(),
                                                         FakeWorld::today());
    QCOMPARE(a.lateDays, 8);
    QCOMPARE(a.lateFee.cents(), qint64(200));
    QCOMPARE(a.discount.cents(), qint64(250));
    QCOMPARE(a.total.cents(), qint64(4950));

    const auto saved = w.subscriptions.findById(id);
    QCOMPARE(saved->status(), SubscriptionStatus::Completed);
    QCOMPARE(saved->finalPrice()->cents(), qint64(4950));
    QCOMPARE(saved->paidDate(), FakeWorld::today());
    QVERIFY(w.auditRepo.contains("COMPLETE_SUBSCRIPTION"));
}

void TestPricing::t5_completeWithoutDiscountForNewMember()
{
    FakeWorld w;
    const int id = w.addExistingSubscription(w.petras, w.monthly, QDate(2026, 11, 20), QDate(2026, 12, 20), 3500);
    const FinalAmount a = w.subscriptionService.complete(*w.manager, id, FakeWorld::today(), QDate(2026, 11, 21),
                                                         FakeWorld::today());
    QCOMPARE(a.lateFee.cents(), qint64(0));
    QCOMPARE(a.discount.cents(), qint64(0));
    QCOMPARE(a.total.cents(), qint64(3500));
}

void TestPricing::t5_earlyTerminationGivesNoRefund()
{
    FakeWorld w;
    const int id = w.addExistingSubscription(w.petras, w.monthly, QDate(2026, 11, 20), QDate(2026, 12, 20), 3500);
    const FinalAmount a = w.subscriptionService.complete(*w.manager, id, QDate(2026, 11, 25), QDate(2026, 11, 20),
                                                         FakeWorld::today());
    QCOMPARE(a.total.cents(), qint64(3500));
    QCOMPARE(w.subscriptions.findById(id)->actualEndDate(), QDate(2026, 11, 25));
}

void TestPricing::t5_cannotCompleteTwice()
{
    FakeWorld w;
    const int id = w.addExistingSubscription(w.petras, w.monthly, QDate(2026, 11, 20), QDate(2026, 12, 20), 3500);
    w.subscriptionService.complete(*w.manager, id, FakeWorld::today(), FakeWorld::today(), FakeWorld::today());
    QVERIFY_THROWS_EXCEPTION(BusinessRuleException,
                             w.subscriptionService.complete(*w.manager, id, FakeWorld::today(), FakeWorld::today(),
                                                            FakeWorld::today()));
}

void TestPricing::t5_paidDateInFutureRejected()
{
    FakeWorld w;
    const int id = w.addExistingSubscription(w.petras, w.monthly, QDate(2026, 11, 20), QDate(2026, 12, 20), 3500);
    QVERIFY_THROWS_EXCEPTION(ValidationException,
                             w.subscriptionService.complete(*w.manager, id, FakeWorld::today(), QDate(2026, 12, 5),
                                                            FakeWorld::today()));
    QCOMPARE(w.subscriptions.findById(id)->status(), SubscriptionStatus::Active);
}

void TestPricing::t6_cancelFutureSubscription()
{
    FakeWorld w;
    const int id = w.subscriptionService.create(*w.manager, w.petras, w.monthly,
                                                DateRange(QDate(2026, 12, 10), QDate(2027, 1, 9)), {}, FakeWorld::today());
    w.subscriptionService.cancel(*w.manager, id, FakeWorld::today());
    const auto s = w.subscriptions.findById(id);
    QCOMPARE(s->status(), SubscriptionStatus::Cancelled);
    QCOMPARE(s->finalPrice()->cents(), qint64(0));

    QVERIFY(!w.subscriptions.hasOverlappingActive(w.petras, s->period()));
}

void TestPricing::t6_cannotCancelStartedSubscription()
{
    FakeWorld w;
    const int id = w.addExistingSubscription(w.ona, w.monthly, QDate(2026, 11, 15), QDate(2026, 12, 15), 5000);
    QVERIFY_THROWS_EXCEPTION(BusinessRuleException, w.subscriptionService.cancel(*w.manager, id, FakeWorld::today()));
    QCOMPARE(w.subscriptions.findById(id)->status(), SubscriptionStatus::Active);
}

QTEST_GUILESS_MAIN(TestPricing)
#include "TestPricing.moc"
