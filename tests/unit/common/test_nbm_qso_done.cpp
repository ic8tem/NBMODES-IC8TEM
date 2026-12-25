// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (24/12, voci 769 e 770, DK5EW): fine del QSO, pulizia da sola e ritorno al CQ (widgets/NbmQsoDone.hpp)
#include <QtTest>

#include "widgets/NbmQsoDone.hpp"

using namespace nbm::qsodone;

class TestNbmQsoDone final : public QObject
{
  Q_OBJECT

  static Final sent (bool my73 = false)
  {
    Final f;
    f.call = "DK5EW";
    f.my73 = my73;
    f.startMs = 600000;
    f.trPeriod = 60.0;
    f.cq = true;
    return f;
  }
  static Now at (qint64 ms)
  {
    Now n;
    n.ms = ms;
    n.enabled = n.sameContact = n.logged = true;
    return n;
  }

private Q_SLOTS:
  void heard_data ()
  {
    QTest::addColumn<QString> ("message");
    QTest::addColumn<bool> ("my73");
    QTest::addColumn<int> ("expected");
    auto row = [] (char const * name, char const * m, bool my73, Heard h) {QTest::newRow (name) << QString {m} << my73 << int (h);};
    row ("73", "IC8TEM DK5EW 73", false, Heard::Done);
    row ("73 con hash e coda q0", "<IC8TEM> DK5EW 73   q0", true, Heard::Done);
    row ("RR73 dopo il mio RR73", "IC8TEM DK5EW RR73", false, Heard::Done);
    row ("RR73 dopo il mio 73", "IC8TEM DK5EW RR73", true, Heard::Again);
    row ("RRR dopo il mio 73", "IC8TEM DK5EW RRR", true, Heard::Again);
    row ("R+rapporto", "IC8TEM DK5EW R-12", false, Heard::Again);
    row ("R locatore", "IC8TEM DK5EW R JN48", false, Heard::Again);
    row ("portatile", "IC8TEM DK5EW/P 73", false, Heard::Done);
    row ("a un altro", "IK0NHT DK5EW 73", false, Heard::Nothing);
    row ("da un altro", "IC8TEM IK0NHT 73", false, Heard::Nothing);
    row ("CQ", "CQ DK5EW JN48", false, Heard::Nothing);
  }
  void heard ()
  {
    QFETCH (QString, message);
    QFETCH (bool, my73);
    QFETCH (int, expected);
    QCOMPARE (int (nbm::qsodone::heard (sent (my73), message, "IC8TEM")), expected);
  }

  void clear ()
  {
    auto f = sent ();
    QVERIFY (!clearNow (f, at (630000)));   // il mio finale e' appena finito
    QVERIFY (!clearNow (f, at (715000)));   // ascolto
    QVERIFY (!clearNow (f, at (725000)));   // la decodifica puo' ancora arrivare
    QVERIFY (clearNow (f, at (744000)));
    auto n = at (744000);
    n.logged = false; QVERIFY (!clearNow (f, n));   // finestra Log QSO ancora aperta, annullata o registrazione spenta
    n = at (744000); n.transmitting = true; QVERIFY (!clearNow (f, n));
    n = at (744000); n.decoding = true; QVERIFY (!clearNow (f, n));
    n = at (744000); n.sameContact = false; QVERIFY (!clearNow (f, n));
    n = at (744000); n.otherDriver = true; QVERIFY (!clearNow (f, n));
    n = at (744000); n.enabled = false; QVERIFY (!clearNow (f, n));
    n = at (744000); n.autoTx = true; n.ntx = 4; QVERIFY (!clearNow (f, n));   // RR73 ripetuto
    n.ntx = 6; QVERIFY (clearNow (f, n));                                       // CQ
    // 73 ricevuto: subito, ma non col mio messaggio in aria
    note (f, Heard::Done);
    QVERIFY (clearNow (f, at (712000)));
    n = at (712000); n.transmitting = true; QVERIFY (!clearNow (f, n));
    // voce 788: il CQ e' gia' in aria, il 73 e' arrivato: subito, senza aspettare che finisca
    n.autoTx = true; n.ntx = 6; n.cqOnAir = true; QVERIFY (clearNow (f, n));
    n.logged = false; QVERIFY (!clearNow (f, n));
    n.logged = true; n.ntx = 4; QVERIFY (!clearNow (f, n));
    f.cleared = true; QVERIFY (!clearNow (f, at (744000)));
  }

  void asksAgain ()
  {
    auto f = sent ();
    note (f, Heard::Again);
    QVERIFY (!clearNow (f, at (744000)));
    QVERIFY (!clearNow (f, at (3600000)));   // resta finche' decide l'operatore
    QVERIFY (cqStep (f, at (720100)) == Cq::Wait);
    note (f, Heard::Done);
    QVERIFY (clearNow (f, at (840000)));
    note (f, Heard::Again);                  // un vecchio R+rapporto dopo il 73 non riapre il QSO
    QVERIFY (clearNow (f, at (840000)));
  }

  void backToCq ()
  {
    auto f = sent ();
    QVERIFY (cqStep (f, at (640000)) == Cq::Wait);
    QVERIFY (cqStep (f, at (719000)) == Cq::Wait);
    QVERIFY (cqStep (f, at (720100)) == Cq::Go);
    QVERIFY (cqStep (f, at (735000)) == Cq::Wait);   // troppo tardi in questo periodo
    QVERIFY (cqStep (f, at (781000)) == Cq::Go);     // nel suo: parte al prossimo mio
    auto n = at (720100);
    n.decoding = true; QVERIFY (cqStep (f, n) == Cq::Wait);
    n = at (720100); n.transmitting = true; QVERIFY (cqStep (f, n) == Cq::Wait);
    n = at (720100); n.enabled = false; QVERIFY (cqStep (f, n) == Cq::Drop);
    n = at (720100); n.autoTx = true; QVERIFY (cqStep (f, n) == Cq::Drop);
    n.ntx = 4; QVERIFY (cqStep (f, n) == Cq::Wait);   // RR73 ripetuto
    n = at (720100); n.otherDriver = true; QVERIFY (cqStep (f, n) == Cq::Drop);
    QVERIFY (cqStep (f, at (720000 + 6 * 60000 + 1)) == Cq::Drop);
    note (f, Heard::Done);
    QVERIFY (cqStep (f, at (712000)) == Cq::Go);
    f.cq = false; QVERIFY (cqStep (f, at (720100)) == Cq::Drop);   // non chiamavo CQ
    QVERIFY (cqStep (Final {}, at (720100)) == Cq::Drop);
  }
};

QTEST_GUILESS_MAIN (TestNbmQsoDone)
#include "test_nbm_qso_done.moc"
