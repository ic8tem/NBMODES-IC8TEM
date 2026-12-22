#include <QtTest>

#include "MessageFilterRules.hpp"

class TestMSK144FilterRules : public QObject
{
    Q_OBJECT

private slots:
    void testBlacklist()
    {
        MessageFilterLogic::FilterContext ctx;
        ctx.filtersForWord2 = true;
        ctx.blacklisted = true;
        ctx.blacklistKeywords = QStringList() << "K1ABC";

        auto result = MessageFilterRules::evaluateMSK144Text("060522 -10  0.3  815 # CQ K1ABC FN20", "K1ABC", ctx).result;
        QVERIFY(result.filtered);
        QVERIFY(result.shouldReturn);
    }

    void testWhitelist()
    {
        MessageFilterLogic::FilterContext ctx;
        ctx.filtersForWord2 = true;
        ctx.whitelisted = true;
        ctx.whitelistKeywords = QStringList() << "K1ABC";

        auto result1 = MessageFilterRules::evaluateMSK144Text("060522 -10  0.3  815 # CQ K1ABC FN20", "K1ABC", ctx).result;
        QVERIFY(!result1.filtered);
        QVERIFY(!result1.shouldReturn);

        auto result2 = MessageFilterRules::evaluateMSK144Text("060522 -10  0.3  815 # CQ W1AW FN20", "W1AW", ctx).result;
        QVERIFY(result2.filtered);
        QVERIFY(result2.shouldReturn);
    }

    void testBypass()
    {
        MessageFilterLogic::FilterContext ctx;
        ctx.bypass = true;
        ctx.filtersForWord2 = true;
        ctx.blacklisted = true;
        ctx.blacklistKeywords = QStringList() << "K1ABC";

        auto result = MessageFilterRules::evaluateMSK144Text("060522 -10  0.3  815 # CQ K1ABC FN20", "K1ABC", ctx).result;
        QVERIFY(!result.filtered);
        QVERIFY(!result.shouldReturn);
    }

    void testDirectionalCQ()
    {
        MessageFilterLogic::FilterContext ctx;
        ctx.filtersForWord2 = true;
        ctx.blacklisted = true;
        ctx.blacklistKeywords = QStringList() << "K1ABC";

        auto result = MessageFilterRules::evaluateMSK144Text("060522 -10  0.3  815 # CQ DX K1ABC FN20", "K1ABC", ctx).result;
        QVERIFY(result.filtered);
        QVERIFY(result.shouldReturn);
    }

    void testAlwaysPass()
    {
        MessageFilterLogic::FilterContext ctx;
        ctx.filtersForWord2 = true;
        ctx.alwaysPass = true;
        ctx.blacklisted = true;
        ctx.passKeywords = QStringList() << "K1ABC";
        ctx.blacklistKeywords = QStringList() << "K1ABC";

        auto result = MessageFilterRules::evaluateMSK144Text("060522 -10  0.3  815 # CQ K1ABC FN20", "K1ABC", ctx).result;
        QVERIFY(!result.filtered);
        QVERIFY(!result.shouldReturn);
    }

    // voce 616: la riga per me o del DX in corso non si butta: si nasconde solo in Attivita' di banda e il W&P non cambia
    void testMineIsOnlyHiddenOnTheLeft()
    {
        MessageFilterLogic::FilterContext ctx;
        ctx.alwaysShown = true;
        ctx.pounce = true;
        ctx.respondPolicy = AutoRespondPolicy::MaxDistance;
        for (bool const blacklist : {true, false}) {
            ctx.blacklisted = blacklist;
            ctx.blacklistKeywords = QStringList() << "W1AW";
            ctx.whitelisted = !blacklist;
            ctx.whitelistKeywords = QStringList() << "JA";
            for (bool const caller : {false, true}) {
                ctx.filtersForWord2 = caller;
                auto result = MessageFilterRules::evaluateMSK144Text("060522 -10  0.3  815 ~  K1ABC W1AW -08", "W1AW", ctx).result;
                QVERIFY(result.filtered);
                QVERIFY(!result.shouldReturn);
                QVERIFY(!result.resetPoints);
            }
        }
        ctx.bypass = true;
        QVERIFY(!MessageFilterRules::evaluateMSK144Text("060522 -10  0.3  815 ~  K1ABC W1AW -08", "W1AW", ctx).result.filtered);
    }

    // voce 617: con «guarda solo il nominativo di chi chiama» conta il mittente ricevuto, non le parole del testo
    void testTheCallerDecidesAlone()
    {
        MessageFilterLogic::FilterContext ctx;
        ctx.blacklisted = true;
        ctx.blacklistKeywords = QStringList() << "KH7Z";
        ctx.filtersForWord2 = true;
        QVERIFY(MessageFilterRules::evaluateMSK144Text("060522 -10  0.3  815 ~  K1ABC RR73; W9XYZ <KH7Z> -08", "KH7Z", ctx).result.filtered);
        QVERIFY(!MessageFilterRules::evaluateMSK144Text("060522 -10  0.3  815 ~  KH7Z W1AW -08", "W1AW", ctx).result.filtered);
        QVERIFY(!MessageFilterRules::evaluateMSK144Text("060522 -10  0.3  815 ~  KH7Z", QString {}, ctx).result.filtered);
    }

    void testScoringPounceResetsScores()
    {
        MessageFilterLogic::FilterContext ctx;
        ctx.filtersForWord2 = true;
        ctx.filtersForWaitAndPounceOnly = true;
        ctx.blacklisted = true;
        ctx.blacklistKeywords = QStringList() << "K1ABC";
        ctx.pounce = true;
        ctx.respondPolicy = AutoRespondPolicy::MaxDistance;

        auto result = MessageFilterRules::evaluateMSK144Text(
          "060522 -10  0.3  815 # CQ K1ABC FN20", "K1ABC", ctx).result;
        QVERIFY(result.resetPoints);

        ctx.respondPolicy = AutoRespondPolicy::First;
        result = MessageFilterRules::evaluateMSK144Text(
          "060522 -10  0.3  815 # CQ K1ABC FN20", "K1ABC", ctx).result;
        QVERIFY(!result.resetPoints);
    }
};

QTEST_MAIN(TestMSK144FilterRules)
#include "test_msk144_filter_rules.moc"
