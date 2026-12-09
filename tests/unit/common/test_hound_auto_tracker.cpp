// IC8TEM-Claude (9/12, voce 7): Hound automatico con decodifiche finte di un Fox.
// Nessuna radio e nessuna trasmissione: solo le scelte del Tracker.
#include <QtTest>

#include "HoundAutoTracker.hpp"

using namespace HoundAuto;

namespace
{
  Decode dec (QString const& msg, int f, qint64 p) {return Decode {msg, f, p};}

  Context normal (QString const& dx = {})
  {
    Context c;
    c.myCall = "IC8TEM";
    c.normalFt8 = true;
    c.dxCall = dx;
    return c;
  }

  Context hound (bool tx = false)
  {
    Context c;
    c.myCall = "IC8TEM";
    c.houndActive = true;
    c.txEnabled = tx;
    c.dxCall = "KH1/KH7Z";
    return c;
  }
}

class TestHoundAutoTracker : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void foxNeedsTwoPeriods ()
  {
    Tracker t;
    QCOMPARE (t.observe (dec ("K1ABC RR73; W9XYZ <KH1/KH7Z> -08", 600, 100), normal ()), Action::None);
    QVERIFY (!t.foxKnown ());
    // stesso periodo, altro slot: non basta
    QCOMPARE (t.observe (dec ("DL1AA RR73; JA1BB <KH1/KH7Z> -12", 660, 100), normal ()), Action::None);
    QCOMPARE (t.observe (dec ("W9XYZ RR73; G4ABC <KH1/KH7Z> -03", 600, 102), normal ()), Action::SwitchToHound);
    QVERIFY (t.foxKnown ());
    QCOMPARE (t.foxCall (), QString {"KH7Z"});
    QCOMPARE (t.foxFrequency (), 600);
  }

  void ordinaryMessagesNeverSwitch ()
  {
    Tracker t;
    for (int p = 0; p < 10; ++p)
      {
        QCOMPARE (t.observe (dec ("CQ IK8XYZ JN70", 1500, p), normal ()), Action::None);
        QCOMPARE (t.observe (dec ("IK8XYZ IC8TEM JN70", 1200, p), normal ()), Action::None);
        QCOMPARE (t.observe (dec ("IC8TEM IK8XYZ RR73", 1200, p), normal ()), Action::None);
      }
    QVERIFY (!t.foxKnown ());
  }

  void noSwitchWhileBusyOrDisabled ()
  {
    Tracker t;
    t.observe (dec ("K1ABC RR73; W9XYZ <KH1/KH7Z> -08", 600, 100), normal ());
    auto busy = normal ("IK8XYZ");   // sto lavorando un'altra stazione
    QCOMPARE (t.observe (dec ("W9XYZ RR73; G4ABC <KH1/KH7Z> -03", 600, 102), busy), Action::None);
    auto tx = normal ();
    tx.txEnabled = true;
    QCOMPARE (t.observe (dec ("G4ABC RR73; F5AAA <KH1/KH7Z> -03", 600, 104), tx), Action::None);
    auto off = normal ();
    off.enabled = false;
    QCOMPARE (t.observe (dec ("F5AAA RR73; EA1AA <KH1/KH7Z> -03", 600, 106), off), Action::None);
    auto special = normal ();
    special.normalFt8 = false;   // contest o altra attivita' speciale
    QCOMPARE (t.observe (dec ("EA1AA RR73; OH1AA <KH1/KH7Z> -03", 600, 108), special), Action::None);
    // DX gia' sul Fox (doppio clic): si passa
    QCOMPARE (t.observe (dec ("OH1AA RR73; SP1AA <KH1/KH7Z> -03", 600, 110), normal ("KH1/KH7Z")), Action::SwitchToHound);
  }

  void queueAndMyPosition ()
  {
    Tracker t;
    t.observe (dec ("K1ABC RR73; W9XYZ <KH1/KH7Z> -08", 600, 100), normal ());
    t.observe (dec ("W9XYZ RR73; G4ABC <KH1/KH7Z> -03", 600, 101), normal ());
    t.switchedToHound (101);
    // chiamanti prima di me
    t.observe (dec ("KH1/KH7Z JA1AA PM95", 1200, 102), hound ());
    t.observe (dec ("KH1/KH7Z DL2BB JO62", 1500, 102), hound ());
    t.observe (dec ("KH1/KH7Z F5CC JN18", 1800, 102), hound ());
    QCOMPARE (t.tick (103, hound (true)), Action::None);   // da qui chiamo anch'io
    t.observe (dec ("KH1/KH7Z JA1AA PM95", 1200, 103), hound (true));
    t.observe (dec ("KH1/KH7Z DL2BB JO62", 1500, 103), hound (true));
    t.observe (dec ("KH1/KH7Z F5CC JN18", 1800, 103), hound (true));
    t.observe (dec ("KH1/KH7Z W1DD FN42", 2100, 104), hound (true));   // arrivato dopo di me
    auto q = t.queue (104);
    QVERIFY (q.valid);
    QCOMPARE (q.callers, 4);
    QCOMPARE (q.myPosition, 4);
    // il Fox lavora JA1AA e DL2BB: io salgo
    t.observe (dec ("JA1AA KH1/KH7Z -10", 600, 104), hound (true));
    t.observe (dec ("JA1AA RR73; DL2BB <KH1/KH7Z> -11", 600, 106), hound (true));
    q = t.queue (106);
    QCOMPARE (q.myPosition, 2);
    QVERIFY (q.qsoPerMinute > 0.0);
    QVERIFY (q.waitMinutes >= 1);
    // un chiamante che sparisce da piu' di un minuto esce dalla coda
    q = t.queue (110);
    QCOMPARE (q.callers, 0);
  }

  void returnAfterRr73 ()
  {
    Tracker t;
    t.observe (dec ("K1ABC RR73; W9XYZ <KH1/KH7Z> -08", 600, 100), normal ());
    QCOMPARE (t.observe (dec ("W9XYZ RR73; G4ABC <KH1/KH7Z> -03", 600, 101), normal ()), Action::SwitchToHound);
    t.switchedToHound (101);
    QVERIFY (t.autoActive ());
    QCOMPARE (t.tick (102, hound (true)), Action::None);
    // il Fox mi chiama col rapporto: si resta in Hound
    QCOMPARE (t.observe (dec ("G4ABC RR73; IC8TEM <KH1/KH7Z> -09", 600, 103), hound (true)), Action::None);
    QCOMPARE (t.tick (104, hound (true)), Action::None);
    // RR73 per me (messaggio composto): ritorno un periodo dopo, per il log
    QCOMPARE (t.observe (dec ("IC8TEM RR73; OK1AA <KH1/KH7Z> -12", 600, 105), hound (true)), Action::None);
    QCOMPARE (t.tick (105, hound (false)), Action::None);
    QCOMPARE (t.tick (106, hound (false)), Action::ReturnToNormal);
    QCOMPARE (t.lastReturnReason (), ReturnReason::QsoComplete);
    t.returnedToNormal ();
    QVERIFY (!t.autoActive ());
    // stesso Fox gia' collegato: niente nuovo passaggio automatico
    QCOMPARE (t.observe (dec ("OK1AA RR73; SP2AA <KH1/KH7Z> -12", 600, 108), normal ()), Action::None);
    // ma un doppio clic sul Fox si' (DX = Fox)
    QCOMPARE (t.observe (dec ("SP2AA RR73; LZ1AA <KH1/KH7Z> -12", 600, 110), normal ("KH1/KH7Z")), Action::SwitchToHound);
  }

  void returnAfterPlainRr73 ()
  {
    Tracker t;
    t.observe (dec ("K1ABC RR73; W9XYZ <KH1/KH7Z> -08", 600, 100), normal ());
    t.observe (dec ("W9XYZ RR73; G4ABC <KH1/KH7Z> -03", 600, 101), normal ());
    t.switchedToHound (101);
    QCOMPARE (t.observe (dec ("IC8TEM KH1/KH7Z RR73", 600, 104), hound (true)), Action::None);
    QCOMPARE (t.tick (105, hound ()), Action::ReturnToNormal);
    QCOMPARE (t.lastReturnReason (), ReturnReason::QsoComplete);
  }

  void returnWhenFoxSilent ()
  {
    Tracker t;
    t.observe (dec ("K1ABC RR73; W9XYZ <KH1/KH7Z> -08", 600, 100), normal ());
    t.observe (dec ("W9XYZ RR73; G4ABC <KH1/KH7Z> -03", 600, 101), normal ());
    t.switchedToHound (101);
    // i Hound continuano a chiamare ma il Fox tace: fine DXpedition
    for (qint64 p = 102; p < 101 + Tracker::silentPeriods; ++p)
      {
        t.observe (dec ("KH1/KH7Z JA1AA PM95", 1200, p), hound (true));
        QCOMPARE (t.tick (p, hound (true)), Action::None);
      }
    QCOMPARE (t.tick (101 + Tracker::silentPeriods, hound (true)), Action::ReturnToNormal);
    QCOMPARE (t.lastReturnReason (), ReturnReason::FoxSilent);
    t.returnedToNormal ();
    QVERIFY (!t.foxKnown ());
  }

  void manualExitSuppresses ()
  {
    Tracker t;
    t.observe (dec ("K1ABC RR73; W9XYZ <KH1/KH7Z> -08", 600, 100), normal ());
    t.observe (dec ("W9XYZ RR73; G4ABC <KH1/KH7Z> -03", 600, 101), normal ());
    t.switchedToHound (101);
    // l'operatore toglie l'Hound a mano: il Tracker non decide piu' ritorni
    QCOMPARE (t.tick (102, normal ()), Action::None);
    t.manualExit (102);
    QVERIFY (!t.autoActive ());
    QCOMPARE (t.observe (dec ("G4ABC RR73; F5AAA <KH1/KH7Z> -03", 600, 104), normal ()), Action::None);
    QCOMPARE (t.observe (dec ("F5AAA RR73; EA1AA <KH1/KH7Z> -03", 600, 102 + Tracker::suppressPeriods), normal ()),
              Action::SwitchToHound);
  }

  void silentFoxForgottenInNormalMode ()
  {
    Tracker t;
    t.observe (dec ("K1ABC RR73; W9XYZ <KH1/KH7Z> -08", 600, 100), normal ("IK8XYZ"));
    t.observe (dec ("W9XYZ RR73; G4ABC <KH1/KH7Z> -03", 600, 101), normal ("IK8XYZ"));
    QVERIFY (t.foxKnown ());
    QCOMPARE (t.tick (101 + Tracker::silentPeriods, normal ()), Action::None);
    QVERIFY (!t.foxKnown ());
  }

  void baseCalls ()
  {
    QCOMPARE (Tracker::baseCall ("<KH1/KH7Z>"), QString {"KH7Z"});
    QCOMPARE (Tracker::baseCall ("ic8tem/p"), QString {"IC8TEM"});
    QCOMPARE (Tracker::baseCall ("EA8/IC8TEM"), QString {"IC8TEM"});
  }
};

QTEST_GUILESS_MAIN (TestHoundAutoTracker)
#include "test_hound_auto_tracker.moc"
