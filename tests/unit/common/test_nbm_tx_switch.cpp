// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, voce 0): cambio della TX gia' in aria quando la fase tardiva trova la risposta del DX;
// 22/12, voce 555: cambio in corsa scelto dall'operatore, sempre e subito, senza il tetto di 4,4 s.
// Decisioni pure di widgets/NbmTxSwitch.hpp sui toni VERI dei messaggi (copiati da ft8code/ft4code 3.3.0).
#include <QtTest>
#include <memory>
#include <vector>

#include "widgets/NbmLogGuard.hpp"
#include "widgets/NbmTxSwitch.hpp"

using namespace nbm::txswitch;

namespace
{
  // toni come li stampa ft8code (gruppi separati da spazi) / ft4code (con la rampa 0 in testa e in coda)
  std::vector<int> tones (QString s, bool ft4 = false)
  {
    s.remove (' ');
    if (ft4) s = s.mid (1, s.size () - 2);
    std::vector<int> t;
    for (auto c : s) t.push_back (c.digitValue ());
    return t;
  }

  // FT8, ft8code 3.3.0
  QString const kTx1 = "3140652 03224752360520755201056053754 3140652 41161424601106115422764723663 3140652";   // K1ABC IC8TEM JN70
  QString const kTx2 = "3140652 03224752360520755201746253547 3140652 60175706621200635100263715370 3140652";   // K1ABC IC8TEM -05
  QString const kTx3 = "3140652 03224752360520755202746253626 3140652 73501150604621200630456107750 3140652";   // K1ABC IC8TEM R-05
  QString const kTx4 = "3140652 03224752360520755201745542271 3140652 15376747146626576517421055061 3140652";   // K1ABC IC8TEM RR73
  QString const kTx5 = "3140652 03224752360520755201745602352 3140652 67376404660241340056744730774 3140652";   // K1ABC IC8TEM 73
  QString const kTxB = "3140652 52405324410520755201056052242 3140652 13665672005024115561030743240 3140652";   // JA1XYZ IC8TEM JN70 (altra stazione)
  QString const kCq  = "3140652 00000000110520755201056053543 3140652 57073525501437143405247452221 3140652";   // CQ IC8TEM JN70
  // FT4, ft4code 3.3.0
  QString const k4Tx2 = "0 0132 10022302133323002213321322111 1023 03301113310101300310210331013 2310 22223233223223013121203011213 3201 0";
  QString const k4Tx3 = "0 0132 10022302133323002213321322111 1023 33301113310310331202002232312 2310 00021210333120002103002130323 3201 0";
  QString const k4Tx4 = "0 0132 10022302133323002213321322111 1023 03301332302213203330200200110 2310 02021102112112232323022012312 3201 0";
  QString const k4Cq  = "0 0132 10331123303131002213321322111 1023 01031133310102012000321011302 2310 12110013130013313000222220112 3201 0";
}

// Voci 621 e 622: un QSO finito a meta' del mio 73, coi passi di mainwindow_txswitch.cpp (nbmTxSwitchHeard,
// nbmTxSwitchOweConfirmed, nbmTxSwitchLogHeld) e del cambio di banda (contesto nuovo, DX call e Tx5 restano)
namespace
{
  struct SimQso
  {
    QString band;
    std::shared_ptr<bool> asked;   // registrazione chiesta (QsoCompletion::logState)
    qint64 atMs {0};               // voce 649: ora della conferma
  };

  struct SimStation
  {
    QString place {"FT8|20m"};
    std::shared_ptr<bool> context {std::make_shared<bool> (false)};
    SentReport report;
    bool signoff {false};          // Tx5 scelto, stato SIGNOFF
    bool my73InAir {false};        // entrato a periodo iniziato: si registra a fine TX
    qint64 now {1000000};
    QString dx {"K1ABC"};          // voce 649: campo DX call
    bool cq {false};               // Tx6
    qint64 loggedAt {0};
    QHash<QString, qint64> guard;  // nominativo, banda e modo dei QSO nel log (m_nbmLogGuard)
    QSet<QString> alone;
    ConfirmedQso<SimQso> confirmed;
    OwedLogs<SimQso> owed;
    QStringList log;

    void sendReport () {report = {"K1ABC", "R-10", now, place};}
    bool rr73 ()
    {
      std::optional<SimQso> before;
      if (auto const * const w = confirmed.waiting ()) before = *w;
      bool const kept = confirmed.heard ("K1ABC", now, signoff, report.samePlace ("K1ABC", place, now)
                                         , [this] {return SimQso {place, context, now};});
      signoff = true;
      auto const * const w = confirmed.waiting ();
      if (before && (!w || w->asked != before->asked) && !*before->asked) writeAlone (*before);
      return kept;
    }
    void write (SimQso const& q) {if (!*q.asked) {*q.asked = true; log << q.band;}}
    // nbmTxSwitchLogHeld: la guardia dei 10 minuti con la banda e il modo della conferma
    void writeAlone (SimQso const& q)
    {
      auto const band = q.band.section ('|', 1), mode = q.band.section ('|', 0, 0);
      if (!nbm::logguard::allowLog (guard, true, "K1ABC", band, mode, now)) return;
      write (q);
      loggedAt = q.atMs;
      alone << nbm::logguard::key ("K1ABC", band, mode);
      nbm::logguard::noteLogged (guard, "K1ABC", band, mode, now);
    }
    // un giro di guiUpdate (nbmTxSwitchLeftBehind)
    LeftBehind tick (bool closing = false)
    {
      auto const * const held = confirmed.waiting ();
      if (!held) return LeftBehind::No;
      if (*held->asked || (dx == "K1ABC" && *context && !anotherQsoHere (held->band, place, report.place))) {confirmed.settle (); return LeftBehind::No;}
      auto const why = leftBehind ({confirmed.base (), dx, cq, owed.contains ("K1ABC") || my73InAir, closing, confirmed.ageMs (now)});
      if (why == LeftBehind::No) return why;
      auto const q = *held;
      confirmed.settle ();
      writeAlone (q);
      return why;
    }
    void wait (qint64 ms) {for (qint64 const end = now + ms; now < end; now += 1000) tick (); tick ();}
    // pulsante Log QSO
    bool button ()
    {
      auto const band = place.section ('|', 1), mode = place.section ('|', 0, 0);
      if (nbm::logguard::alreadyLoggedAlone (guard, alone, dx, band, mode, now))
        {
          alone.remove (nbm::logguard::key (dx, band, mode));
          return false;
        }
      if (confirmed.waiting () && !anotherQsoHere (confirmed.waiting ()->band, place, report.place)) confirmed.settle ();
      logByHand ();
      nbm::logguard::noteLogged (guard, dx, band, mode, now);
      return true;
    }
    void logByHand () {*context = true; log << place;}
    void change (QString const& to) {place = to; context = std::make_shared<bool> (false);}
    void oweConfirmed ()
    {
      auto const * const held = confirmed.of ("K1ABC", now);
      if (!held) return;
      Before73 const s {signoff, true, true, *held->asked || *context, owed.contains ("K1ABC") || my73InAir};
      if (oweBefore73 (s)) owed.add ({"K1ABC", false, true, now, *held, true});
    }
    void flush () {for (auto const& e : owed.ready ({}, now)) write (e.data);}
    void clickOther () {oweConfirmed (); signoff = false; change (place); flush ();}
    // parte il mio 73 (guiUpdate, nbmTxSwitchLogElsewhere): dove va nel log
    void my73Starts ()
    {
      if (auto const * const w = confirmed.waiting ())   // nbmTxSwitchMyFinal
        {
          auto const q = *w;
          confirmed.settle ();
          if (anotherQsoHere (q.band, place, report.place) && !*q.asked) writeAlone (q);
        }
      auto const * const held = confirmed.of ("K1ABC", now, 600000);
      if (held && closesElsewhere (held->band, place, report.place)) {if (!*context) write (*held);}
      else write ({place, context});
    }
    void close ()
    {
      oweConfirmed ();
      if (my73InAir) write ({place, context});
      flush ();
    }
  };
}

class TestNbmTxSwitch : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void layoutMatchesModulator ()
  {
    QCOMPARE (tones (kTx2).size (), size_t (79));
    QCOMPARE (tones (k4Tx2, true).size (), size_t (103));
    // FT8: primo simbolo a 0,5 s, 0,16 s l'uno; FT4: rampa a 0,3 s, primo Costas a 0,348 s
    QCOMPARE (symbolStartS (layout ("FT8"), 0), 0.5);
    QVERIFY (qAbs (symbolStartS (layout ("FT4"), 0) - 0.348) < 1e-9);
    QCOMPARE (symbolAt (layout ("FT8"), 4.70), 26);
    QVERIFY (symbolAt (layout ("FT8"), 0.2) < 0);
  }

  // stesso QSO: i due nominativi (58 bit) sono uguali, il primo simbolo diverso e' il 26 (Tx1->Tx2, Tx2->Tx3) o
  // poco dopo (RR73, 73): prima di 4,4 s il messaggio in aria e' esattamente il nuovo
  void sameQsoSharesTheCallsigns ()
  {
    auto const t1 = tones (kTx1), t2 = tones (kTx2), t3 = tones (kTx3), t4 = tones (kTx4), t5 = tones (kTx5);
    QCOMPARE (firstDiff (t1.data (), t3.data (), 79), 26);
    QCOMPARE (firstDiff (t2.data (), t3.data (), 79), 26);
    QCOMPARE (firstDiff (t2.data (), t4.data (), 79), 29);
    QCOMPARE (firstDiff (t4.data (), t5.data (), 79), 30);
    QVERIFY (qAbs (exactLimitS ("FT8", 26) - 4.42) < 1e-9);
    auto const d = decide ("FT8", t2.data (), t3.data (), 4.3, Who::Operator);
    QCOMPARE (d.kind, Kind::Exact);
    QCOMPARE (d.wrong, 0);
    QCOMPARE (decide ("FT8", t2.data (), t2.data (), 9.0, Who::Operator).kind, Kind::Same);
  }

  void crossMessageDiffersFromTheStart ()
  {
    auto const cq = tones (kCq), t2 = tones (kTx2);
    QCOMPARE (firstDiff (cq.data (), t2.data (), 79), 8);
    // a 1 s e' in aria il simbolo 3 (sincronismo): niente di sbagliato ancora, cambio esatto
    QCOMPARE (decide ("FT8", cq.data (), t2.data (), 1.0, Who::Operator).kind, Kind::Exact);
    // CQ -> risposta: automatico finche' si decodifica (FT8 4,0 s, FT4 2,0 s); a 2 s 3 simboli dati diversi, a 3 s 9
    QCOMPARE (crossLimitS ("FT8"), 4.0);
    QCOMPARE (crossLimitS ("FT4"), 2.0);
    auto const at2 = decide ("FT8", cq.data (), t2.data (), 2.0, Who::Automatic);
    QCOMPARE (at2.kind, Kind::Mixed);
    QCOMPARE (at2.wrong, 3);
    QCOMPARE (differingDataSymbols ("FT8", cq.data (), t2.data (), 3.0), 9);
    QCOMPARE (decide ("FT8", cq.data (), t2.data (), 4.1, Who::Automatic).kind, Kind::TooLate);
  }

  // Voce 555 (IC8TEM: «mi serve cambio in corsa e togliere la regola dei 4,4sec»): la scelta dell'operatore va in aria
  // a qualunque secondo, per un'altra stazione e per un altro messaggio, in FT8 e in FT4
  void operatorNeverTooLate ()
  {
    auto const t1 = tones (kTx1), tb = tones (kTxB), t2 = tones (kTx2), t4 = tones (kTx4);
    auto const a = tones (k4Tx2, true), b = tones (k4Tx4, true), cq = tones (k4Cq, true);
    for (int i = 5; i <= 135; ++i)
      {
        double const t = i / 10.0;
        QVERIFY (decide ("FT8", t1.data (), tb.data (), t, Who::Operator).kind != Kind::TooLate);
        QVERIFY (decide ("FT8", t2.data (), t4.data (), t, Who::Operator).kind != Kind::TooLate);
        QVERIFY (decide ("FT8", t2.data (), t4.data (), t, Who::Operator, true).kind != Kind::TooLate);
        QVERIFY (decide ("FT4", a.data (), b.data (), t / 2.0, Who::Operator).kind != Kind::TooLate);
        QVERIFY (decide ("FT4", cq.data (), b.data (), t / 2.0, Who::Operator).kind != Kind::TooLate);
      }
    // il vecchio tetto di 4,4 s non c'e' piu'
    QCOMPARE (decide ("FT8", t2.data (), t4.data (), 4.6, Who::Operator).kind, Kind::Exact);
    // tardi: in aria va lo stesso, ma l'operatore sa che il messaggio intero parte al periodo dopo
    QCOMPARE (decide ("FT8", t1.data (), tb.data (), 9.0, Who::Operator).kind, Kind::Late);
    QCOMPARE (decide ("FT8", t2.data (), t4.data (), 9.0, Who::Operator).kind, Kind::Late);
    QCOMPARE (decide ("FT8", t2.data (), t2.data (), 9.0, Who::Operator).kind, Kind::Same);
  }

  // cambi automatici, stesso QSO: esatto, poi pochi simboli sbagliati finche' si decodifica (FT8 5,0 s, FT4 2,5 s)
  void automaticWhileDecodable ()
  {
    auto const t2 = tones (kTx2), t3 = tones (kTx3), t4 = tones (kTx4);
    double const exact = exactLimitS ("FT8", 29);
    QCOMPARE (decide ("FT8", t2.data (), t4.data (), exact - 0.05, Who::Automatic).kind, Kind::Exact);
    auto const mixed = decide ("FT8", t2.data (), t4.data (), exact + 0.05, Who::Automatic);
    QCOMPARE (mixed.kind, Kind::Mixed);
    QCOMPARE (mixed.wrong, 1);
    QCOMPARE (mixed.limitS, 5.0);
    QCOMPARE (decide ("FT8", t2.data (), t3.data (), 4.4, Who::Automatic).kind, Kind::Exact);
    QCOMPARE (decide ("FT8", t2.data (), t3.data (), 4.8, Who::Automatic).kind, Kind::Mixed);
    QCOMPARE (decide ("FT8", t2.data (), t3.data (), 5.1, Who::Automatic).kind, Kind::TooLate);
    // a 5,5 s gia' 4 simboli dati diversi (29-32)
    QCOMPARE (differingDataSymbols ("FT8", t2.data (), t4.data (), 5.5), 4);
    QCOMPARE (decide ("FT8", t2.data (), t4.data (), 7.5, Who::Automatic).kind, Kind::TooLate);
    // mai con un SMSG per quella stazione
    QCOMPARE (decide ("FT8", t2.data (), t4.data (), 1.0, Who::Automatic, true).kind, Kind::TooLate);
  }

  // Voce 555: tornando sulla stazione lasciata il rapporto mandato e' il suo, non vuoto e non quello dell'altra
  void sentReportComesBack ()
  {
    SentReport const r {QStringLiteral ("K1ABC"), QStringLiteral ("-05"), 1000, {}};
    QCOMPARE (r.forCall ("K1ABC", 31000), QStringLiteral ("-05"));
    QVERIFY (r.forCall ("JA1XYZ", 31000).isEmpty ());
    QVERIFY (r.forCall ("", 31000).isEmpty ());
    QVERIFY (r.forCall ("K1ABC", 1000 + 600000).isEmpty ());
    QVERIFY (SentReport {}.forCall ("", 0).isEmpty ());
  }

  // Voce 555: RR73/73 messo in aria troppo tardi: il QSO non e' chiuso, l'RR73 intero parte dopo
  void lateSignoffDoesNotCloseTheQso ()
  {
    QVERIFY (signoffCut (Kind::Late, true));
    QVERIFY (!signoffCut (Kind::Late, false));
    QVERIFY (!signoffCut (Kind::Exact, true));
    QVERIFY (!signoffCut (Kind::Mixed, true));
    QVERIFY (!signoffCut (Kind::Same, true));   // partito a inizio periodo
  }

  // Voce 555 (IC8TEM 22/12: «Toglierlo del tutto»): clic dell'operatore in FT8 a TX ferma: si parte a qualunque secondo
  // finche' resta un simbolo utile; partenze automatiche e FT4 col limite di prima
  void clickStartsAtAnySecond ()
  {
    double const lim8 = 4.5, lim4 = 1.8, sw = 0.7;   // nbmTxLateLimitS, ritardo TX 0,2 s + buffer 0,5 s
    QCOMPARE (startDecision ("FT8", 0.2, lim8, true, sw), Start::Normal);
    QCOMPARE (startDecision ("FT8", 4.5, lim8, false, sw), Start::Normal);
    for (int i = 46; i <= 111; ++i)
      {
        QCOMPARE (startDecision ("FT8", i / 10.0, lim8, true, sw), Start::LateClick);
        QCOMPARE (startDecision ("FT8", i / 10.0, lim8, false, sw), Start::Wait);   // sequenza, MA, W2, Caccia
      }
    // ultimo simbolo dati (71) in aria a 11,86 s: meno la commutazione della radio
    QVERIFY (qAbs (lastUsefulStartS ("FT8", 0.0) - 11.86) < 1e-9);
    QVERIFY (qAbs (lastUsefulStartS ("FT8", sw) - 11.16) < 1e-9);
    QCOMPARE (startDecision ("FT8", 11.2, lim8, true, sw), Start::NoTime);
    QCOMPARE (startDecision ("FT8", 14.0, lim8, true, sw), Start::NoTime);
    QCOMPARE (startDecision ("FT8", 14.0, lim8, false, sw), Start::Wait);
    // un ritardo TX lungo accorcia il tempo utile
    QCOMPARE (startDecision ("FT8", 10.9, lim8, true, 1.5), Start::NoTime);
    // FT4 resta com'era, anche col clic
    QCOMPARE (startDecision ("FT4", 1.8, lim4, true, sw), Start::Normal);
    QCOMPARE (startDecision ("FT4", 2.5, lim4, true, sw), Start::Wait);
  }

  // Voce 747: in FT4 la casella sposta il limite della partenza a TX ferma; di serie, e in FT8, non cambia niente
  void ft4LateReplyIsTheOperatorsChoice ()
  {
    QCOMPARE (lateStartLimitS ("FT4", 7.5, false, 0.2), 1.8);
    QCOMPARE (lateStartLimitS ("FT8", 15., false, 0.2), 4.5);
    QCOMPARE (lateStartLimitS ("FT8", 15., true, 0.2), 4.5);
    double const late = lateStartLimitS ("FT4", 7.5, true, 0.2);
    QVERIFY (late > 1.8);
    QVERIFY (late + 0.1 + 0.2 <= kFt4LateAudioS + 1e-9);   // l'audio esce entro il punto misurato
    QCOMPARE (startDecision ("FT4", 2.0, 1.8, false, 0.7), Start::Wait);
    QCOMPARE (startDecision ("FT4", 2.0, late, false, 0.7), Start::Normal);
    QCOMPARE (startDecision ("FT4", late + 0.05, late, false, 0.7), Start::Wait);
    QCOMPARE (startDecision ("FT4", late + 0.05, late, true, 0.7), Start::Wait);
    // ritardo TX lungo: si accorcia, ma mai sotto il limite di sempre; valori assurdi non lo allungano
    QVERIFY (lateStartLimitS ("FT4", 7.5, true, 0.3) < late);
    QCOMPARE (lateStartLimitS ("FT4", 7.5, true, 1.5), 1.8);
    QVERIFY (lateStartLimitS ("FT4", 7.5, true, -1.) <= kFt4LateAudioS);
    QCOMPARE (lateStartLimitS ("FT4", 0., false, 0.2), 1.8);   // periodo non ancora noto
    QCOMPARE (lateStartLimitS ("FT4", 3., true, 0.2), 1.5);
    // oltre 1,8 s un RR73/73 non chiude il QSO; entro, o in FT8, come prima
    QVERIFY (!startedCut ("FT4", 1.8, 7.5));
    QVERIFY (startedCut ("FT4", 2.0, 7.5));
    QVERIFY (!startedCut ("FT8", 6.0, 15.));
    QVERIFY (signoffCutNow (true, false, Kind::Same, startedCut ("FT4", 2.0, 7.5), false));
  }

  // Voce 555: un RR73/73 partito o cambiato troppo tardi non chiude il QSO, nemmeno se dopo cambia solo la frequenza
  void lateStartedSignoffDoesNotCount ()
  {
    QVERIFY (signoffCutNow (true, false, Kind::Same, true, false));     // TX partita tardi con l'RR73
    QVERIFY (!signoffCutNow (false, false, Kind::Same, true, false));   // non e' un RR73/73
    QVERIFY (!signoffCutNow (true, false, Kind::Same, false, false));   // TX normale a inizio periodo
    QVERIFY (!signoffCutNow (true, false, Kind::Same, false, true));    // periodo dopo: l'RR73 intero conta
    QVERIFY (signoffCutNow (true, true, Kind::Same, false, true));      // stessa TX, onda rifatta uguale
    QVERIFY (signoffCutNow (true, true, Kind::Late, false, false));     // cambio in corsa tardivo
    QVERIFY (signoffCutNow (true, true, Kind::Exact, true, false));     // cambio in una TX partita tardi
    QVERIFY (!signoffCutNow (true, true, Kind::Exact, false, false));
  }

  // Voce 555: mai un QSO registrato con il nominativo sbagliato
  void pendingLogBelongsToItsStation ()
  {
    PendingLog none;
    QVERIFY (!none.active ());
    QVERIFY (!logAtTxEnd (none, false, true));
    PendingLog const p {"K1ABC", true, true};
    QVERIFY (logAtTxEnd (p, false, true));
    QVERIFY (!logAtTxEnd (p, true, true));     // Halt prima della fine
    QVERIFY (!logAtTxEnd (p, false, false));   // TX tagliata (Tx 1° cambiato, watchdog)
  }

  // Regola del 22/12 (voce 225): riga che conferma il QSO
  void whoConfirms ()
  {
    auto const c = [] (char const * m) {auto const r = confirmation (m); return r.to + '|' + r.from;};
    QCOMPARE (c ("IC8TEM K1ABC RR73"), QString {"IC8TEM|K1ABC"});
    QCOMPARE (c ("IC8TEM K1ABC RRR"), QString {"IC8TEM|K1ABC"});
    QCOMPARE (c ("IC8TEM <PJ4/K1ABC> 73"), QString {"IC8TEM|PJ4/K1ABC"});
    QCOMPARE (c ("IC8TEM RR73; JA1XYZ <K1ABC> -08"), QString {"IC8TEM|K1ABC"});
    for (auto m : {"IC8TEM K1ABC R-12", "IC8TEM K1ABC -12", "IC8TEM K1ABC JN70", "CQ K1ABC FN42", "IC8TEM <...> 73", "73", ""})
      QCOMPARE (c (m), QString {"|"});
  }

  // Caso 1: lui ha gia' confermato, il mio 73 si interrompe (clic su un altro, Ferma TX, watchdog): si registra
  void confirmedQsoIsLoggedEvenIfMy73IsCut ()
  {
    OwedLogs<QString> owed;
    owed.add ({"K1ABC", false, true, 1000, "K1ABC -05 -12 14074000"});
    QVERIFY (owed.ready ("K1ABC", 1000).isEmpty ());           // il 73 intero sta per ripartire: si aspetta
    auto const l = owed.ready ("JA1XYZ", 2000);                // in aria c'e' un'altra stazione
    QCOMPARE (l.size (), 1);
    QCOMPARE (l[0].data, QString {"K1ABC -05 -12 14074000"});   // caso 3: dati di quel QSO
    QVERIFY (!l[0].noDialog);                                  // 73: la finestra di conferma resta all'operatore
    QVERIFY (owed.ready ({}, 3000).isEmpty ());                // caso 3: una volta sola
    QVERIFY (!owed.heard ("K1ABC", 4000));
    // Ferma TX, watchdog: subito; il 73 intero che non parte mai: dopo due periodi
    owed.add ({"K1ABC", false, true, 1000, "a"});
    QVERIFY (owed.ready ({}, 20000, 30000).isEmpty ());
    QCOMPARE (owed.ready ({}, 31000, 30000).size (), 1);
    owed.add ({"K1ABC", false, true, 1000, "a"});
    QCOMPARE (owed.ready ({}, 1000).size (), 1);
  }

  // Caso 2: il mio RR73 interrotto senza la sua conferma resta fuori; se la conferma arriva dopo si registra allora
  void unconfirmedRr73WaitsForHisConfirmation ()
  {
    OwedLogs<QString> owed;
    owed.add ({"K1ABC", true, false, 1000, "K1ABC"});
    owed.add ({"JA1XYZ", true, false, 2000, "JA1XYZ"});
    QVERIFY (owed.ready ({}, 1000000).isEmpty ());
    QVERIFY (!owed.heard ("W9ZZZ", 30000));
    auto const e = owed.heard ("K1ABC", 31000);
    QVERIFY (e && e->noDialog);
    QCOMPARE (e->data, QString {"K1ABC"});
    QVERIFY (!owed.heard ("K1ABC", 46000));        // caso 3: il suo 73 ripetuto non lo registra due volte
    QVERIFY (owed.contains ("JA1XYZ"));
    QVERIFY (!owed.heard ("JA1XYZ", 700000));      // piu' di 10 minuti dopo: e' un altro QSO
  }

  // Lui ripete l'RR73 mentre il mio 73 tagliato sta per ripartire intero: non si registra ora (spegnerebbe la TX)
  void repeatedConfirmationKeepsMy73Going ()
  {
    OwedLogs<QString> owed;
    owed.add ({"K1ABC", false, false, 1000, "K1ABC", true});
    QVERIFY (!owed.heard ("K1ABC", 16000, true));
    QVERIFY (owed.contains ("K1ABC"));
    QCOMPARE (owed.ready ({}, 31000, 30000).size (), 1);      // se il 73 non riparte: confermato, si registra
    owed.add ({"K1ABC", false, true, 1000, "K1ABC", true});
    QVERIFY (owed.heard ("K1ABC", 16000, false));             // TX spenta: si registra subito
    owed.add ({"K1ABC", true, false, 1000, "K1ABC", false});
    QVERIFY (owed.heard ("K1ABC", 16000, true));              // era il mio RR73: il suo 73 chiude
  }

  // Caso 3: RR73 poi 73 alla stessa stazione, o il messaggio intero al periodo dopo: un QSO solo
  void oneLogPerQso ()
  {
    OwedLogs<QString> owed;
    owed.add ({"K1ABC", true, false, 1000, "prima"});
    owed.add ({"K1ABC", false, true, 2000, "dopo"});
    auto const e = owed.take ("K1ABC");            // parte intero: lo registra guiUpdate
    QVERIFY (e && e->noDialog && e->confirmed);
    QVERIFY (!owed.contains ("K1ABC"));
    QVERIFY (owed.ready ({}, 9000).isEmpty ());
    owed.add ({"", true, true, 1000, "vuoto"});
    QVERIFY (owed.ready ({}, 9000).isEmpty ());
  }

  // Voce 586: Multi Answer spenta mentre l'RR73 entrato a periodo iniziato e' ancora in aria: il QSO resta della MA
  void maSwitchedOffBeforeTheEndOfTx ()
  {
    QVERIFY (logAsCurrentQso (true, true, true));
    QVERIFY (logAsCurrentQso (true, false, false));
    QVERIFY (!logAsCurrentQso (true, true, false));
    QVERIFY (!logAsCurrentQso (true, false, true));
    QVERIFY (!logAsCurrentQso (false, true, true));
  }

  // Voce 587: RR73 suo arrivato, il mio 73 rimandato al periodo dopo, e intanto un clic su un altro
  void confirmedQsoIsOwedBeforeMy73 ()
  {
    Before73 const ok {true, true, true, false, false};
    QVERIFY (oweBefore73 (ok));
    auto s = ok; s.my73Due = false; QVERIFY (!oweBefore73 (s));
    s = ok; s.confirmed = false; QVERIFY (!oweBefore73 (s));   // Tx5 scelto a mano: lui non ha chiuso
    s = ok; s.logging = false; QVERIFY (!oweBefore73 (s));     // registrazione spenta: come alla partenza del 73
    s = ok; s.logAsked = true; QVERIFY (!oweBefore73 (s));     // gia' registrato, o finestra annullata
    s = ok; s.owed = true; QVERIFY (!oweBefore73 (s));
    // si passa a un altro: va nel log; se invece il 73 parte, lo registra guiUpdate e qui non resta niente
    OwedLogs<QString> owed;
    owed.add ({"K1ABC", false, true, 1000, "qso"});
    QCOMPARE (owed.ready ("W2XYZ", 2000).size (), 1);
  }

  // Voce 621: RR73, cambio di banda (o di modo) prima del mio 73, clic su un'altra stazione
  void bandChangeKeepsTheOldBand ()
  {
    SimStation s;
    s.sendReport ();
    QVERIFY (s.rr73 ());
    s.change ("FT8|15m");
    s.clickOther ();
    QCOMPARE (s.log, QStringList {"FT8|20m"});
    s.close ();                                       // e chiudendo dopo non si raddoppia
    QCOMPARE (s.log, QStringList {"FT8|20m"});

    SimStation m;
    m.sendReport ();
    m.rr73 ();
    m.change ("FT4|20m");
    m.clickOther ();
    QCOMPARE (m.log, QStringList {"FT8|20m"});
  }

  // Voce 621: lo stesso, ma il QSO era gia' stato registrato a mano, prima o dopo il cambio di banda
  void loggedByHandIsNotLoggedTwice ()
  {
    SimStation s;
    s.sendReport ();
    s.rr73 ();
    s.logByHand ();
    s.change ("FT8|15m");
    s.clickOther ();
    QCOMPARE (s.log, QStringList {"FT8|20m"});

    SimStation after;
    after.sendReport ();
    after.rr73 ();
    after.change ("FT8|15m");
    after.logByHand ();
    after.clickOther ();
    QCOMPARE (after.log.size (), 1);
  }

  // Voce 621: la riga dell'RR73 esce quando la banda e' gia' cambiata (PC lento)
  void lateLineAfterTheBandChange ()
  {
    SimStation first;                                 // prima conferma: i dati di adesso sarebbero sbagliati, non si tiene
    first.sendReport ();
    first.change ("FT8|15m");
    QVERIFY (!first.rr73 ());
    first.clickOther ();
    QVERIFY (first.log.isEmpty ());

    SimStation again;                                 // ripetizione: restano i dati della prima
    again.sendReport ();
    again.rr73 ();
    again.change ("FT8|15m");
    QVERIFY (again.rr73 ());
    again.clickOther ();
    QCOMPARE (again.log, QStringList {"FT8|20m"});

    SimStation next;                                  // QSO nuovo con lo stesso, sulla banda nuova: dati nuovi
    next.sendReport ();
    next.rr73 ();
    next.logByHand ();
    next.change ("FT8|15m");
    next.signoff = false;
    next.now += 60000;
    next.sendReport ();
    QVERIFY (next.rr73 ());
    next.clickOther ();
    QCOMPARE (next.log, (QStringList {"FT8|20m", "FT8|15m"}));

    ConfirmedQso<QString> q;                          // un altro nominativo, o troppo tardi
    q.heard ("K1ABC", 1000, false, true, [] {return QString {"qso"};});
    QVERIFY (q.of ("K1ABC", 120999));
    QVERIFY (!q.of ("K1ABC", 121000));
    QVERIFY (!q.of ("W2XYZ", 2000));
    QVERIFY (!q.of ({}, 2000));
    QVERIFY (SentReport {}.samePlace ("K1ABC", "FT8|20m", 1000));   // contest: nessun rapporto in aria, non si sa
  }

  // Voce 621: banda cambiata con la manopola, Abilita TX resta acceso e il mio 73 parte sulla banda nuova
  void my73OnTheNewBand ()
  {
    SimStation s;
    s.sendReport ();
    s.rr73 ();
    s.change ("FT8|15m");
    s.my73Starts ();
    s.my73Starts ();                                  // e se si ripete non si registra di nuovo
    QCOMPARE (s.log, QStringList {"FT8|20m"});

    SimStation same;                                  // senza cambio: come sempre
    same.sendReport ();
    same.rr73 ();
    same.my73Starts ();
    QCOMPARE (same.log, QStringList {"FT8|20m"});

    SimStation again;                                 // QSO nuovo sui 15 m, il 73 mandato a mano senza la sua conferma
    again.sendReport ();
    again.rr73 ();
    again.my73Starts ();
    again.change ("FT8|15m");
    again.sendReport ();
    again.my73Starts ();
    QCOMPARE (again.log, (QStringList {"FT8|20m", "FT8|15m"}));
  }

  // Voce 622: chiusura del programma prima del mio 73, o col 73 gia' in aria: sempre un QSO
  void closingBeforeMy73LogsOnce ()
  {
    SimStation s;
    s.sendReport ();
    s.rr73 ();
    s.close ();
    QCOMPARE (s.log, QStringList {"FT8|20m"});
    s.close ();                                       // Windows si spegne, poi closeEvent
    QCOMPARE (s.log.size (), 1);

    SimStation inAir;
    inAir.sendReport ();
    inAir.rr73 ();
    inAir.my73InAir = true;
    inAir.close ();
    QCOMPARE (inAir.log, QStringList {"FT8|20m"});

    SimStation moved;
    moved.sendReport ();
    moved.rr73 ();
    moved.change ("FT8|15m");
    moved.close ();
    QCOMPARE (moved.log, QStringList {"FT8|20m"});
  }

  // Voce 649: RR73 ricevuto e il mio 73 mai partito: il QSO va nel log quando il sospeso verrebbe buttato via, coi dati di allora
  void confirmedQsoIsNeverLost ()
  {
    auto const confirmed = [] {SimStation s; s.sendReport (); s.rr73 (); s.now += 5000; return s;};

    auto expired = confirmed ();
    auto const at = expired.now - 5000;
    expired.wait (110000);
    QVERIFY (expired.log.isEmpty ());                 // il 73 puo' ancora partire
    expired.wait (10000);
    QCOMPARE (expired.log, QStringList {"FT8|20m"});
    QCOMPARE (expired.loggedAt, at);                  // ora della conferma, non di adesso
    expired.wait (300000);
    QCOMPARE (expired.log.size (), 1);

    auto cq = confirmed ();
    cq.cq = true;
    QCOMPARE (cq.tick (), LeftBehind::CqChosen);
    QCOMPARE (cq.log, QStringList {"FT8|20m"});

    auto cleared = confirmed ();
    cleared.change ("FT4|40m");                       // col cambio di modo o di banda il DX si puo' cancellare
    cleared.dx.clear ();
    cleared.cq = true;
    QCOMPARE (cleared.tick (), LeftBehind::DxCleared);
    QCOMPARE (cleared.log, QStringList {"FT8|20m"});

    auto other = confirmed ();
    other.dx = "W2XYZ";                               // scritto a mano, nessun clic
    QCOMPARE (other.tick (), LeftBehind::OtherDx);
    QCOMPARE (other.log, QStringList {"FT8|20m"});

    auto closing = confirmed ();                      // 73 non ancora scelto (Auto Seq spento): chiude
    closing.signoff = false;
    closing.close ();
    QCOMPARE (closing.tick (true), LeftBehind::Closing);
    QCOMPARE (closing.log, QStringList {"FT8|20m"});

    // la stessa stazione conferma sulla banda nuova mentre il primo QSO aspetta ancora: due QSO, nessuno perso
    auto twice = confirmed ();
    twice.change ("FT8|15m");
    twice.signoff = false;
    twice.now += 60000;
    twice.sendReport ();
    twice.rr73 ();
    QCOMPARE (twice.log, QStringList {"FT8|20m"});
    twice.cq = true;
    twice.tick ();
    QCOMPARE (twice.log, (QStringList {"FT8|20m", "FT8|15m"}));

    // idem, ma il secondo lo chiudo io (il mio RR73) o lo registro a mano prima che il primo scada
    auto mine = confirmed ();
    mine.change ("FT8|15m");
    mine.sendReport ();
    mine.my73Starts ();
    QCOMPARE (mine.log, (QStringList {"FT8|20m", "FT8|15m"}));
    auto hand = confirmed ();
    hand.change ("FT8|15m");
    hand.sendReport ();
    QVERIFY (hand.button ());
    hand.wait (130000);
    QCOMPARE (hand.log, (QStringList {"FT8|15m", "FT8|20m"}));
  }

  // Voce 649: quando il 73 parte, o il QSO e' gia' nel log, non si aggiunge niente
  void confirmedQsoIsNotDoubled ()
  {
    SimStation normal;
    normal.sendReport ();
    normal.rr73 ();
    normal.my73Starts ();
    normal.cq = true;                                 // guiUpdate torna al Tx6 appena parte il 73
    normal.wait (200000);
    QCOMPARE (normal.log, QStringList {"FT8|20m"});

    SimStation byHand;                                // registrato a mano, poi DX cancellato
    byHand.sendReport ();
    byHand.rr73 ();
    QVERIFY (byHand.button ());
    byHand.dx.clear ();
    byHand.wait (200000);
    QCOMPARE (byHand.log.size (), 1);

    SimStation retyped;                               // idem, ma il nominativo riscritto ha un contesto nuovo
    retyped.sendReport ();
    retyped.rr73 ();
    retyped.context = std::make_shared<bool> (false);
    QVERIFY (retyped.button ());
    retyped.context = std::make_shared<bool> (false);
    retyped.dx.clear ();
    retyped.tick ();
    QCOMPARE (retyped.log.size (), 1);

    SimStation moved;                                 // banda cambiata, pulsante, e il log cancella il DX call
    moved.sendReport ();
    moved.rr73 ();
    moved.change ("FT8|15m");
    QVERIFY (moved.button ());
    moved.context = std::make_shared<bool> (false);
    moved.dx.clear ();
    moved.tick ();
    QCOMPARE (moved.log.size (), 1);

    SimStation after;                                 // registrato da solo, poi il pulsante: fermo la prima volta
    after.sendReport ();
    after.rr73 ();
    after.cq = true;
    after.tick ();
    after.now += 20000;
    QVERIFY (!after.button ());
    QCOMPARE (after.log.size (), 1);
    QVERIFY (after.button ());                        // premuto di nuovo registra sempre (V11)
    QCOMPARE (after.log.size (), 2);

    SimStation later;                                 // registrato da solo sui 20 m, il 73 parte dopo sui 15 m
    later.sendReport ();
    later.rr73 ();
    later.change ("FT8|15m");
    later.wait (150000);
    later.my73Starts ();
    QCOMPARE (later.log, QStringList {"FT8|20m"});
  }

  // Voce 649: chi lo registra gia' (in sospeso, 73 in aria) ha la precedenza; alla chiusura no
  void leftBehindReasons ()
  {
    Waiting73 const ok {"K1ABC", "K1ABC", false, false, false, 5000};
    QCOMPARE (leftBehind (ok), LeftBehind::No);
    auto s = ok; s.ageMs = kConfirmedMs; QCOMPARE (leftBehind (s), LeftBehind::Expired);
    s = ok; s.cq = true; QCOMPARE (leftBehind (s), LeftBehind::CqChosen);
    s.covered = true; QCOMPARE (leftBehind (s), LeftBehind::No);
    s.closing = true; QCOMPARE (leftBehind (s), LeftBehind::CqChosen);
    s = ok; s.closing = true; QCOMPARE (leftBehind (s), LeftBehind::Closing);
    s = ok; s.dxBase.clear (); QCOMPARE (leftBehind (s), LeftBehind::DxCleared);
    s = ok; s.dxBase = "W2XYZ"; s.cq = true; QCOMPARE (leftBehind (s), LeftBehind::OtherDx);
  }

  // Voce 588: la fase tardiva accende insieme i due segni (mainwindow_late.cpp); il secondo canale SDR solo il suo
  void lateConfirmationIsHeard ()
  {
    QVERIFY (lateLineConfirms (true, true, false));
    QVERIFY (!lateLineConfirms (true, true, true));    // riga MS dubbia
    QVERIFY (!lateLineConfirms (false, true, false));  // secondo canale SDR
    QVERIFY (!lateLineConfirms (false, false, false)); // decoder normale: passa da un'altra strada
  }

  // Voce 588: il filtro a priori deve sapere di chi si aspetta ancora la conferma
  void whoIsStillOwed ()
  {
    OwedLogs<QString> owed;
    QVERIFY (owed.bases ().isEmpty ());
    owed.add ({"K1ABC", true, false, 1000, "a"});
    owed.add ({"W2XYZ", false, true, 2000, "b"});
    QCOMPARE (owed.bases (), (QStringList {"K1ABC", "W2XYZ"}));
    owed.take ("K1ABC");
    QCOMPARE (owed.bases (), QStringList {"W2XYZ"});
  }

  // Voce 555: TX tagliata prima della fine dei simboli dati = RR73 non arrivato
  void cutTxDoesNotLog ()
  {
    QVERIFY (txComplete ("FT8", 13.64));   // fine normale
    QVERIFY (txComplete ("FT8", 12.6));
    QVERIFY (txComplete ("FT8", 16.2));    // finestra ferma: fine letta nel periodo dopo
    for (double t : {1.0, 5.0, 9.0, 12.0}) QVERIFY (!txComplete ("FT8", t));
    QVERIFY (txComplete ("FT4", 6.04));
    QVERIFY (!txComplete ("FT4", 4.0));
  }

  // Voce 555: la stazione nuova non eredita il rapporto ricevuto dalla vecchia
  void clickedReport ()
  {
    QCOMPARE (reportToMe ("IC8TEM JA1XYZ -12", "IC8TEM", "IC8TEM"), QString {"-12"});
    QCOMPARE (reportToMe ("IC8TEM JA1XYZ R+03", "IC8TEM", "IC8TEM"), QString {"+03"});
    QCOMPARE (reportToMe ("<IC8TEM/P> JA1XYZ -07", "IC8TEM/P", "IC8TEM"), QString {"-07"});
    QCOMPARE (reportToMe ("K1ABC RR73; IC8TEM <PJ4/K1ABC> -10", "IC8TEM", "IC8TEM"), QString {"-10"});
    QVERIFY (reportToMe ("CQ JA1XYZ PM95", "IC8TEM", "IC8TEM").isEmpty ());
    QVERIFY (reportToMe ("K1ABC JA1XYZ -12", "IC8TEM", "IC8TEM").isEmpty ());   // rapporto per un altro
    QVERIFY (reportToMe ("IC8TEM JA1XYZ PM95", "IC8TEM", "IC8TEM").isEmpty ());
    QVERIFY (reportToMe ("IC8TEM JA1XYZ RR73", "IC8TEM", "IC8TEM").isEmpty ());
    QVERIFY (reportToMe ("", "IC8TEM", "IC8TEM").isEmpty ());
  }

  // voce 643, revisione: il rapporto ricevuto cambia solo con una riga per me che viene dal mio DX. Righe dei registri di IC8TEM
  void reportOnlyFromMyDx ()
  {
    auto const get = [] (char const * message, char const * dx) {return reportFromDx (message, "IC8TEM", "IC8TEM", dx);};
    QCOMPARE (get ("IC8TEM A33AA +11", "A33AA"), QString {"+11"});
    QVERIFY (get ("R6NA A33AA +12", "A33AA").isEmpty ());        // 15/12, tardiva: nel log c'e' +12
    QCOMPARE (get ("IC8TEM W0LGQ -14", "W0LGQ"), QString {"-14"});
    QVERIFY (get ("KB3DQI W0LGQ -09", "W0LGQ").isEmpty ());      // 8/12, tardiva: nel log c'e' -09
    QVERIFY (get ("IK0PEA JA1JQM R-26", "JA1JQM").isEmpty ());   // 10/12, doppio clic: nel log di R0CBI c'e' -26 e non -08
    QVERIFY (get ("IC8TEM W1XYZ -05", "A33AA").isEmpty ());      // per me, ma da un altro
    QCOMPARE (get ("IC8TEM W1XYZ -05", ""), QString {"-05"});    // nessun QSO in corso
    // righe doppie: il rapporto e' per la seconda stazione
    QVERIFY (get ("IC8TEM RR73; S54E <4S7KKG> -14", "4S7KKG").isEmpty ());
    QVERIFY (get ("R6ON RR73; RA7A <A33AA> +08", "A33AA").isEmpty ());
    QCOMPARE (get ("SP2LQR RR73; IC8TEM <4S7KKG> -08", "4S7KKG"), QString {"-08"});
    // nominativi composti: conta quello base
    QCOMPARE (get ("IC8TEM <PJ4/K1ABC> R-10", "K1ABC"), QString {"-10"});
    QCOMPARE (get ("IC8TEM K1ABC/P R+03", "K1ABC"), QString {"+03"});
    QVERIFY (get ("IC8TEM K1ABCD -03", "K1ABC").isEmpty ());
    // prefisso e suffisso insieme: la base sta in mezzo. Stazione vera dei registri, in aria il 7, 15, 16 e 20/12
    QCOMPARE (get ("IC8TEM <SV8/LB9CJ/P> -06", "LB9CJ"), QString {"-06"});
    QCOMPARE (get ("IC8TEM <EA/F4HEX/M> R-11", "F4HEX"), QString {"-11"});
    QVERIFY (get ("PA3BGQ <SV8/LB9CJ/P> -08", "LB9CJ").isEmpty ());
    // JT65, JT9 e JT4: un DX composto risponde con «DE», senza il mio nominativo
    QCOMPARE (get ("DE PJ4/K1ABC R-10", "K1ABC"), QString {"-10"});
    QVERIFY (get ("DE PJ4/K1ABC R-10", "A33AA").isEmpty ());
    QVERIFY (get ("DE PJ4/K1ABC R-10", "").isEmpty ());
    QCOMPARE (get ("IC8TEM/P K1ABC -03", "K1ABC"), QString {"-03"});
    QCOMPARE (get ("SP2LQR RR73; IC8TEM <EM35UARL> -04", "EM35UARL"), QString {"-04"});
    QCOMPARE (get ("<IC8TEM K1ABC> R+07", "K1ABC"), QString {"+07"});   // MSK144, messaggi brevi
    QVERIFY (get ("IC8TEM A33AA RR73", "A33AA").isEmpty ());
    QVERIFY (get ("IC8TEM", "A33AA").isEmpty ());
  }

  // Voce 555: split «Fake It»: a meta' TX il dial non si muove, l'audio non deve uscire dalla banda passante
  void audioStaysInThePassband ()
  {
    QCOMPARE (audioForSwitch (1800.0, 1500.0, true), 1800.0);
    QCOMPARE (audioForSwitch (3400.0, 1500.0, true), 1500.0);
    QCOMPARE (audioForSwitch (-200.0, 1500.0, true), 1500.0);
    QCOMPARE (audioForSwitch (3400.0, 1500.0, false), 3400.0);   // senza split decide l'operatore
    QCOMPARE (audioForSwitch (3400.0, 0.0, true), 3400.0);       // nessuna onda prima
  }

  void ft4SecondDataBlock ()
  {
    auto const a = tones (k4Tx2, true), b = tones (k4Tx3, true), c = tones (k4Tx4, true), cq = tones (k4Cq, true);
    QCOMPARE (firstDiff (a.data (), b.data (), 103), 37);
    QCOMPARE (firstDiff (a.data (), c.data (), 103), 42);
    QVERIFY (firstDiff (cq.data (), a.data (), 103) < 8);
    QVERIFY (qAbs (exactLimitS ("FT4", 37) - 2.052) < 1e-9);
    QCOMPARE (decide ("FT4", a.data (), c.data (), 2.0, Who::Automatic).kind, Kind::Exact);
    QCOMPARE (decide ("FT4", a.data (), c.data (), 2.15, Who::Automatic).kind, Kind::Exact);
    QCOMPARE (decide ("FT4", a.data (), c.data (), 2.45, Who::Automatic).kind, Kind::Mixed);
    QCOMPARE (decide ("FT4", a.data (), c.data (), 2.6, Who::Automatic).kind, Kind::TooLate);
  }

  void syncSymbolsNeverCountAsWrong ()
  {
    // dal simbolo 30 al 45 in aria: dati 30-35 (6), Costas 36-42 (0), dati 43-46 (4, compreso quello che segue)
    double const t = symbolStartS (layout ("FT8"), 45);
    QCOMPARE (wrongDataSymbols ("FT8", 30, t), 10);
    QCOMPARE (wrongDataSymbols ("FT8", 36, symbolStartS (layout ("FT8"), 40)), 0);
  }

  // voce 674: JT65 con OOO/RO e Q65 Pile-up, nel log i rapporti del QSO di prima
  void reportsStayWithTheirStation_data ()
  {
    QTest::addColumn<QStringList> ("steps");   // quello che si legge nel campo DX call, un passo dopo l'altro
    QTest::addColumn<bool> ("kept");           // i rapporti di quando c'era il primo valgono ancora alla fine
    QTest::newRow ("altra stazione") << QStringList {"DK5EW", "F1TTN"} << false;
    QTest::newRow ("Pulisci DX, poi un'altra") << QStringList {"DK5EW", "", "F1TTN"} << false;
    QTest::newRow ("rapporto arrivato a campo vuoto") << QStringList {"", "F1TTN"} << true;
    QTest::newRow ("a campo vuoto, scritto a mano") << QStringList {"", "F", "F1", "F1T", "F1TT", "F1TTN"} << true;
    QTest::newRow ("a campo vuoto, composto a mano") << QStringList {"", "P", "PJ", "PJ4", "PJ4/", "PJ4/K", "PJ4/K1"} << true;
    QTest::newRow ("stesso nominativo base") << QStringList {"K1ABC", "PJ4/K1ABC", "K1ABC/P"} << true;
    QTest::newRow ("minuscole") << QStringList {"DK5EW", "dk5ew"} << true;
    QTest::newRow ("lettera mancante aggiunta") << QStringList {"DK5E", "DK5EW"} << true;
    QTest::newRow ("ultima lettera corretta") << QStringList {"DK5EQ", "DK5E", "DK5EW"} << false;
    QTest::newRow ("cancellato a mano e riscritto") << QStringList {"DK5EW", "DK5E", "DK5", "DK", "D", "DL", "DL7"} << false;
    QTest::newRow ("due lettere in piu', non a mano") << QStringList {"IK0A", "IK0ABC"} << false;
  }
  void reportsStayWithTheirStation ()
  {
    QFETCH (QStringList, steps);
    QFETCH (bool, kept);
    ReportOwner owner;
    bool lost = false;
    for (int i = 0; i < steps.size (); ++i)
      {
        bool const changed = owner.changed (steps[i], Radio::base_callsign (steps[i]));
        if (i) lost = lost || changed; else QVERIFY (!changed);
      }
    QCOMPARE (!lost, kept);
  }

  // il campo DX call passa davvero dalla regola, e il clic su «IC8TEM F1TTN -05» prende il rapporto di F1TTN
  void dxCallFieldAsksTheOwner ()
  {
    auto const source = [] (char const * file) {
        QFile f {QStringLiteral (NBM_SOURCE_DIR "/") + QString::fromLatin1 (file)};
        return f.open (QIODevice::ReadOnly) ? QString::fromUtf8 (f.readAll ()).simplified () : QString {};
      };
    auto const main = source ("widgets/mainwindow.cpp");
    int const at = main.indexOf ("void MainWindow::on_dxCallEntry_textChanged (QString const& call)");
    QVERIFY (at > 0);
    auto const body = main.mid (at, main.indexOf ("void MainWindow::on_dxCallEntry_editingFinished", at) - at);
    QVERIFY (body.contains ("m_nbmRptOwner.changed (call, Radio::base_callsign (call)) && SpecOp::FOX != m_specOp "
                            "&& !(nbmMaServing () && nbmMaSlotsEffective () > 1)) { m_rptSent.clear (); m_rptRcvd.clear (); }"));
    QVERIFY (source ("widgets/mainwindow_txswitch.cpp").contains ("if (!report.isEmpty ()) m_rptRcvd = report; } "
                                                                  "if (m_tune || (m_mode != \"FT8\" && m_mode != \"FT4\")) return;"));
  }

  void latencyIsBounded ()
  {
    QVERIFY (qAbs (latencyS () - 0.5) < 1e-9);
    QCOMPARE (latencyS (0.0), 0.1);
    QCOMPARE (latencyS (5.0), 1.0);
  }
};

QTEST_GUILESS_MAIN (TestNbmTxSwitch)
#include "test_nbm_tx_switch.moc"
