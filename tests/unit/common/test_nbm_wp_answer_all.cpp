// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 133): «se il wait and pounce fa cq, poi le risposte arrivano da stazioni già a log o su
// stessa banda o altre bande: serve rispondere a tutti: mi metti tickbox». Decisione pura «rispondo / non rispondo»
// (nbm::wp::answerReply, nbm::huntScore), salvataggio della spunta e spunta nella finestra ⚙ di Caccia W&P+.
#include <QtTest/QtTest>

#include <QCheckBox>
#include <QSettings>
#include <QTemporaryDir>

#include "widgets/NbmHunt.hpp"
#include "widgets/NbmWaitPounce.hpp"

namespace wp = nbm::wp;

class TestNbmWpAnswerAll : public QObject
{
  Q_OBJECT

private:
  static wp::ReplyFacts reply (bool toMyCq, bool onBand, bool otherBand)
  {
    wp::ReplyFacts f;
    f.repliesToMyCq = toMyCq;
    f.workedOnBand = onBand;
    f.workedOtherBand = otherBand;
    return f;
  }

  static nbm::HuntCandidate caller (bool workedOnBand)
  {
    nbm::HuntCandidate c;
    c.call = QStringLiteral ("DL1ABC");
    c.callsMe = true;
    c.snr = -12;
    c.workedCallBand = workedOnBand;
    return c;
  }

private Q_SLOTS:
  // filtri «già lavorati sulla banda» e «lavorati oggi» accesi: i casi della richiesta, spunta OFF e ON
  void answerReplyMatrix_data ()
  {
    QTest::addColumn<bool> ("answerAll");
    QTest::addColumn<bool> ("toMyCq");
    QTest::addColumn<bool> ("onBand");
    QTest::addColumn<bool> ("otherBand");
    QTest::addColumn<bool> ("answer");
    //                                         spunta  mio CQ  banda  altre  rispondo
    QTest::newRow ("nuovo, spunta OFF")            << false << true  << false << false << true;
    QTest::newRow ("nuovo, spunta ON")             << true  << true  << false << false << true;
    QTest::newRow ("a log stessa banda, OFF")      << false << true  << true  << false << false;
    QTest::newRow ("a log stessa banda, ON")       << true  << true  << true  << false << true;
    QTest::newRow ("a log altra banda, OFF")       << false << true  << false << true  << false;
    QTest::newRow ("a log altra banda, ON")        << true  << true  << false << true  << true;
    QTest::newRow ("a log tutte e due, ON")        << true  << true  << true  << true  << true;
    // non risponde al mio CQ (CQ di un altro, caccia): la spunta non cambia niente
    QTest::newRow ("CQ altrui a log, ON")          << true  << false << true  << false << false;
    QTest::newRow ("CQ altrui a log altra, ON")    << true  << false << false << true  << false;
    QTest::newRow ("CQ altrui nuovo, ON")          << true  << false << false << false << true;
  }

  void answerReplyMatrix ()
  {
    QFETCH (bool, answerAll);
    QFETCH (bool, toMyCq);
    QFETCH (bool, onBand);
    QFETCH (bool, otherBand);
    QFETCH (bool, answer);
    wp::WorkedFilters w;
    w.onBand = true;
    w.anyBand = true;
    QCOMPARE (wp::answerReply (answerAll, reply (toMyCq, onBand, otherBand), w), answer);
  }

  // filtri spenti: si risponde sempre, come prima (la spunta non toglie niente)
  void noFiltersAlwaysAnswer ()
  {
    wp::WorkedFilters none;
    for (bool all : {false, true})
      for (bool cq : {false, true})
        for (bool b : {false, true})
          for (bool o : {false, true})
            QVERIFY (wp::answerReply (all, reply (cq, b, o), none));
  }

  void exemptOnlyRepliesToMyCq ()
  {
    QVERIFY (!wp::exemptFromWorkedFilters (false, false));
    QVERIFY (!wp::exemptFromWorkedFilters (false, true));
    QVERIFY (!wp::exemptFromWorkedFilters (true, false));
    QVERIFY (wp::exemptFromWorkedFilters (true, true));
  }

  // Caccia W&P+: chi mi chiama gia' a log sulla banda
  void huntCallerWorkedOnBand ()
  {
    nbm::HuntSettings s;
    QVERIFY (!s.answerAllCallers);                                    // spenta di serie
    QCOMPARE (nbm::huntScore (s, caller (true), nullptr), -1);        // OFF: scartato come oggi
    QVERIFY (nbm::huntScore (s, caller (false), nullptr) > 49000);   // nuovo: risposto come oggi
    s.answerAllCallers = true;
    int const worked = nbm::huntScore (s, caller (true), nullptr);
    QVERIFY (worked > 49000);                                        // ON: risposto, nella fascia di chi mi chiama
    QCOMPARE (worked, nbm::huntScore (s, caller (false), nullptr));   // stesso ordine di un nuovo
  }

  // gia' a log su altre bande: chi mi chiama non e' mai stato scartato per le altre bande, ON o OFF
  void huntCallerWorkedOtherBand ()
  {
    nbm::HuntSettings s;
    auto c = caller (false);
    c.newDxcc = false;
    c.newGridBand = false;
    c.newCallBand = false;
    QVERIFY (nbm::huntScore (s, c, nullptr) > 49000);
    s.answerAllCallers = true;
    QVERIFY (nbm::huntScore (s, c, nullptr) > 49000);
  }

  // l'ordine della coda resta: la coda di priorita' viene prima, poi chi mi chiama; fra chi mi chiama il piu' forte
  void huntOrderKept ()
  {
    nbm::HuntSettings s;
    s.answerAllCallers = true;
    s.queue = QStringList {QStringLiteral ("VK9XX")};
    nbm::HuntCandidate q;
    q.call = QStringLiteral ("VK9XX");
    auto weak = caller (true);
    weak.snr = -20;
    auto strong = caller (false);
    strong.call = QStringLiteral ("OH2XYZ");
    strong.snr = 5;
    int const sq = nbm::huntScore (s, q, nullptr), sw = nbm::huntScore (s, weak, nullptr), ss = nbm::huntScore (s, strong, nullptr);
    QVERIFY (sq > ss && ss > sw && sw > 0);
    // i CQ degli altri gia' a log non si chiamano, nemmeno con la spunta (e nemmeno se in coda)
    q.workedCallBand = true;
    QCOMPARE (nbm::huntScore (s, q, nullptr), -1);
    nbm::HuntCandidate cq;
    cq.call = QStringLiteral ("JA1ABC");
    cq.newDxcc = true;
    cq.workedCallBand = true;
    QCOMPARE (nbm::huntScore (s, cq, nullptr), -1);
  }

  // «rispondi a tutti» comprende «rispondi a chi mi chiama»
  void answerAllImpliesCallers ()
  {
    nbm::HuntSettings s;
    s.answerCallers = false;
    QCOMPARE (nbm::huntScore (s, caller (false), nullptr), -1);
    s.answerAllCallers = true;
    QVERIFY (nbm::huntScore (s, caller (true), nullptr) > 49000);
  }

  void savedInSettings ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QSettings ini {dir.filePath (QStringLiteral ("prova.ini")), QSettings::IniFormat};
    nbm::HuntSettings a;
    a.load (&ini);
    QVERIFY (!a.answerAllCallers);                 // ini senza la chiave: spenta (comportamento di oggi)
    a.answerAllCallers = true;
    a.save (&ini);
    ini.sync ();
    QCOMPARE (ini.value (QStringLiteral ("NBM/Hunt/AnswerAllCallers")).toBool (), true);
    nbm::HuntSettings b;
    b.load (&ini);
    QVERIFY (b.answerAllCallers);
  }

  // la spunta nella finestra ⚙ di Caccia W&P+
  void dialogCheckBox ()
  {
    nbm::HuntSettings s;
    nbm::HuntDialog d {&s, nullptr};
    auto * box = d.findChild<QCheckBox *> (QStringLiteral ("nbmHuntAnswerAll"));
    QVERIFY (box);
    QVERIFY (!box->isChecked ());
    QSignalSpy changed {&d, &nbm::HuntDialog::changed};
    box->setChecked (true);
    QVERIFY (s.answerAllCallers);
    QCOMPARE (changed.count (), 1);
    box->setChecked (false);
    QVERIFY (!s.answerAllCallers);
  }
};

QTEST_MAIN (TestNbmWpAnswerAll)
#include "test_nbm_wp_answer_all.moc"
