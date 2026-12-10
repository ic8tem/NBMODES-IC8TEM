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

  // voce 89: chi non chiama da un minuto si toglie in tick (). La coda resta quella del modello (attivi = ultima
  // chiamata entro callerWindow, chi torna dopo la pausa riparte dal fondo) per due ore di DXpedition con 600
  // chiamanti, e l'elenco interno non cresce oltre i chiamanti recenti
  void oldCallersForgottenSameQueue ()
  {
    Tracker t;
    t.observe (dec ("K1ABC RR73; W9XYZ <KH1/KH7Z> -08", 600, 100), normal ());
    t.observe (dec ("W9XYZ RR73; G4ABC <KH1/KH7Z> -03", 600, 101), normal ());
    t.switchedToHound (101);
    struct M {qint64 first; qint64 last;};
    QHash<QString, M> model;
    qint64 myFirst = -1;
    int maxTracked = 0;
    for (qint64 p = 102; p < 102 + 480; ++p)   // 480 periodi FT8 = 2 ore
      {
        bool const tx = p >= 110;
        QCOMPARE (t.tick (p, hound (tx)), Action::None);
        if (tx && myFirst < 0) myFirst = p;
        for (int k = -1; k < 600; ++k)
          {
            if (k < 0)   // il Fox trasmette in ogni periodo (QSO con stazioni che non sono fra i chiamanti)
              {
                t.observe (dec (QStringLiteral ("Z%1AA RR73; Z%1BB <KH1/KH7Z> -08").arg (p % 10), 600, p), hound (tx));
                continue;
              }
            // ognuno resta 15 minuti (60 periodi) e chiama a fasi, 3 periodi su 11; alcuni fanno pause lunghe
            qint64 const born = 102 + (k * 420) / 600;
            if (p < born || p >= born + 60 || (p + k) % 11 >= 3 || (k % 7 == 0 && (p / 20) % 2)) continue;
            auto const call = QStringLiteral ("W%1%2%3X").arg (k % 10).arg (QChar ('A' + (k / 10) / 26)).arg (QChar ('A' + (k / 10) % 26));
            t.observe (dec (QStringLiteral ("KH1/KH7Z %1 AA00").arg (call), 1000 + k, p), hound (tx));
            auto it = model.find (call);
            if (it == model.end ()) model.insert (call, M {p, p});
            else {if (p - it->last >= Tracker::callerWindow) it->first = p; it->last = p;}
          }
        int callers = 0, ahead = 0;
        for (auto const& m : model)
          if (p - m.last < Tracker::callerWindow) {++callers; if (myFirst >= 0 && m.first < myFirst) ++ahead;}
        auto const q = t.queue (p);
        QVERIFY (q.valid);
        QCOMPARE (q.callers, callers);
        if (myFirst >= 0) QCOMPARE (q.myPosition, ahead + 1);
        maxTracked = std::max (maxTracked, t.trackedCallers ());
        QVERIFY (t.trackedCallers () <= callers + 600);   // al piu' i chiamanti di questo periodo in piu'
      }
    qInfo ("chiamanti distinti %d, al massimo in memoria %d", int (model.size ()), maxTracked);
    QVERIFY (maxTracked < int (model.size ()));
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

  // voce 117: SuperFox in FT8 normale, righe della prova SuperFox (Decode::superFox)
  static Decode sf (QString const& msg, qint64 p)
  {
    Decode d {msg, 750, p};
    d.superFox = true;
    return d;
  }

  void superFoxNeedsTwoPeriods ()
  {
    Tracker t;
    QCOMPARE (t.observe (sf ("K1RAA K1JT -01", 200), normal ()), Action::None);
    QCOMPARE (t.observe (sf ("K1RAB K1JT RR73", 200), normal ()), Action::None);   // stesso periodo: non basta
    QVERIFY (!t.foxKnown ());
    QCOMPARE (t.observe (sf ("CQ K1JT FN20", 202), normal ()), Action::SwitchToHound);
    QVERIFY (t.foxKnown ());
    QVERIFY (t.foxIsSuperFox ());
    QCOMPARE (t.foxCall (), QString {"K1JT"});
    QCOMPARE (t.foxFrequency (), 750);
  }

  void superFoxNeverFromNormalFt8 ()
  {
    // gli stessi testi come messaggi FT8 normali (senza la marca della prova SuperFox): mai un Fox
    Tracker t;
    for (int p = 0; p < 10; ++p)
      {
        QCOMPARE (t.observe (dec ("CQ K1JT FN20", 1500, p), normal ()), Action::None);
        QCOMPARE (t.observe (dec ("K1RAA K1JT -01", 1500, p), normal ()), Action::None);
        QCOMPARE (t.observe (dec ("K1RAB K1JT RR73", 1500, p), normal ()), Action::None);
        QCOMPARE (t.observe (dec ("$VERIFY$ K1JT 123456", 1500, p), normal ()), Action::None);
      }
    QVERIFY (!t.foxKnown ());
    QVERIFY (!t.foxIsSuperFox ());
  }

  void superFoxFreeTextAndJunkIgnored ()
  {
    Tracker t;
    for (int p = 0; p < 6; ++p)
      {
        QCOMPARE (t.observe (sf ("HELLO SUPERFOX", p), normal ()), Action::None);       // testo libero
        QCOMPARE (t.observe (sf ("2S/IZFUZBRXJF", p), normal ()), Action::None);
        QCOMPARE (t.observe (sf ("K1RAA ABCDEF -01", p), normal ()), Action::None);     // non e' un nominativo
        QCOMPARE (t.observe (sf ("K1RAA K1JT JN70", p), normal ()), Action::None);      // non e' un messaggio del Fox
      }
    QVERIFY (!t.foxKnown ());
  }

  void superFoxClassicFoxStaysClassic ()
  {
    // un Fox classico (messaggi composti) resta classico: Hound senza SuperFox
    Tracker t;
    t.observe (dec ("K1ABC RR73; W9XYZ <KH1/KH7Z> -08", 600, 100), normal ());
    QCOMPARE (t.observe (dec ("W9XYZ RR73; G4ABC <KH1/KH7Z> -03", 600, 102), normal ()), Action::SwitchToHound);
    QVERIFY (!t.foxIsSuperFox ());
    // un candidato SuperFox e uno classico con lo stesso nominativo non si sommano
    Tracker u;
    u.observe (sf ("K1RAA KH7Z -01", 100), normal ());
    QCOMPARE (u.observe (dec ("W9XYZ RR73; G4ABC <KH1/KH7Z> -03", 600, 102), normal ()), Action::None);
    QVERIFY (!u.foxKnown ());
  }

  void superFoxQsoAndReturn ()
  {
    Tracker t;
    t.observe (sf ("K1RAA K1JT -01", 200), normal ());
    QCOMPARE (t.observe (sf ("K1RAB K1JT -02", 202), normal ()), Action::SwitchToHound);
    t.switchedToHound (202);
    auto h = hound (true);
    h.dxCall = "K1JT";
    // in Hound SuperFox le righe arrivano dal decoder ufficiale, senza la marca
    t.observe (dec ("K1JT IC8TEM JN70", 1200, 203), h);
    t.observe (dec ("$VERIFY$ K1JT 123456", 750, 204), h);
    t.observe (dec ("IC8TEM K1JT -05", 750, 204), h);
    QCOMPARE (t.tick (205, h), Action::None);
    t.observe (dec ("IC8TEM K1JT RR73", 750, 206), h);
    QCOMPARE (t.tick (206, h), Action::None);
    QCOMPARE (t.tick (207, h), Action::ReturnToNormal);
    QCOMPARE (t.lastReturnReason (), ReturnReason::QsoComplete);
  }

  void superFoxDisabledOrBusy ()
  {
    Tracker t;
    auto off = normal ();
    off.enabled = false;
    t.observe (sf ("K1RAA K1JT -01", 200), off);
    QCOMPARE (t.observe (sf ("K1RAB K1JT -02", 202), off), Action::None);   // riconosciuto, ma niente passaggio
    QVERIFY (t.foxIsSuperFox ());
    auto tx = normal ();
    tx.txEnabled = true;
    QCOMPARE (t.observe (sf ("K1RAC K1JT -03", 204), tx), Action::None);
    QCOMPARE (t.observe (sf ("K1RAD K1JT -04", 206), normal ("IK8XYZ")), Action::None);
  }

  void superFoxLines ()
  {
    // righe di nbm_superfox.txt: formato di sfox_unpack '(i6.6,i4,f5.1,i5,1x,"~",2x,a)'
    auto l = Tracker::parseSuperFoxLine ("120000 -12  0.4    3 ~  K1RAA K1JT -01");
    QVERIFY (l.valid);
    QCOMPARE (l.utc, QString {"120000"});
    QCOMPARE (l.snr, -12);
    QCOMPARE (l.offset, 3);
    QCOMPARE (l.message, QString {"K1RAA K1JT -01"});
    l = Tracker::parseSuperFoxLine ("093030   5 -0.1  -12 ~  $VERIFY$ K1JT 123456");
    QVERIFY (l.valid);
    QCOMPARE (l.snr, 5);
    QCOMPARE (l.offset, -12);
    QVERIFY (!Tracker::parseSuperFoxLine ("").valid);
    QVERIFY (!Tracker::parseSuperFoxLine ("garbage").valid);
    QCOMPARE (Tracker::superFoxCall ("CQ K1JT FN20"), QString {"K1JT"});
    QCOMPARE (Tracker::superFoxCall ("K1RAA KH1/KH7Z RR73"), QString {"KH1/KH7Z"});
    QCOMPARE (Tracker::superFoxCall ("$VERIFY$ K1JT 123456"), QString {"K1JT"});
    QCOMPARE (Tracker::superFoxCall ("HELLO SUPERFOX"), QString {});
    QCOMPARE (Tracker::superFoxCall ("K1RAA K1JT JN70"), QString {});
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
