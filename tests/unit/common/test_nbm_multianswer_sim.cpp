// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (5/12, prove simulate): Multi Answer e RR73 tardivo con decodifiche finte, senza radio ne' TX.
// Le decisioni sono quelle di MainWindow spostate senza cambiarle in widgets/NbmMaLogic.hpp. Qui un piccolo
// simulatore rifa' il passo multi-slot di nbmMaMultiStep (1 avanzamento degli slot, 2 slot liberi dalla coda,
// 3 messaggi del prossimo periodo, al massimo uno per slot) e conta le registrazioni.
#include <QTest>
#include <QHash>
#include <QList>
#include <QStringList>

#include "widgets/NbmMaLogic.hpp"
#include "logbook/NbmMaLogFile.hpp"   // IC8TEM-Claude (22/12, voce 553)

#include <QDateTime>
#include <QDir>

namespace
{
  // stessi campi di MainWindow::NbmMaEntry / NbmMaSlot usati dalle decisioni
  struct Entry
  {
    QString call;
    QString line;
    int snr {-99};
    int hz {0};
    int km {-1};
    QString tag;
    int score {0};
    qint64 ms {0};
    int first {-1};
    QString sent, rcvd, grid;
    bool rFirst {false};
    bool tx1 {false};
    bool qso {false};
    int path {0};
    int trendAdj {0};
    bool answered {false};
  };

  struct Slot
  {
    QString call;
    QString grid;
    QString sent;
    QString rcvd;
    int state {0};
    int tries {0};
    bool logged {false};
    QString rr73At;
    bool rFirst {false};
    bool tx1 {false};
    QString since;
    bool answered {false};
    bool bye {false};
    Entry entry;                       // voce 884
  };

  Entry entry (QString const& call, int score, qint64 ms, int first = -1)
  {
    Entry e;
    e.call = call;
    e.line = QStringLiteral ("000000 -10  0.1 1500 ~  IC8TEM %1 JN70").arg (call);
    e.score = score;
    e.ms = ms;
    e.first = first;
    return e;
  }

  QList<Slot> slotList (int n)
  {
    QList<Slot> l;
    for (int i = 0; i < n; ++i) l << Slot {};
    return l;
  }

  qint64 const kT0 = 1764936000000;   // 5/12 12:00:00 UTC

  // simulatore del MAP (Multi Answer, slot simultanei): stessa sequenza di nbmMaMultiStep
  struct MapSim
  {
    QString my {QStringLiteral ("IC8TEM")};
    QString myGrid {QStringLiteral ("JN70FU")};
    int nmax {2};
    int tries {4};
    bool smsg {true};
    bool txFirst {false};
    bool drain {false};                // voce 884: slot portati a uno
    QList<Entry> queue;
    QList<Slot> slots_;
    QHash<QString, qint64> logged;     // m_nbmMaLogged
    QStringList logBook;               // QSO registrati, in ordine
    QStringList closed, noAnswer, skipped;
    qint64 now {kT0};

    // un periodo decodificato: rx = terza parola di chi mi ha chiamato, firstRun/finalPass come le passate del decoder
    QStringList step (QString const& period, QHash<QString, QString> const& rx, bool firstRun = true, bool finalPass = true)
    {
      for (int i = slots_.size () - 1; i >= 0; --i)
        {
          auto& sl = slots_[i];
          switch (nbm::ma::slotStep (sl, rx.value (sl.call), firstRun, finalPass, period, tries,
                                     nbm::ma::recentlyLogged (logged, sl.call, now)))
            {
            case nbm::ma::SlotStep::Keep:
            case nbm::ma::SlotStep::RogerLaterPass: break;
            case nbm::ma::SlotStep::Closed: closed << sl.call; slots_.removeAt (i); break;
            case nbm::ma::SlotStep::NoAnswer: noAnswer << sl.call; slots_.removeAt (i); break;
            }
        }
      if (drain) nbm::ma::drainReports (slots_, queue);
      auto const answerable = [this] (Entry const& q) {return nbm::ma::answerable (q.first, txFirst);};
      while (!drain && nbm::ma::busySlots (slots_, period) < nmax && !queue.isEmpty ())
        {
          int const best = nbm::ma::pickBest (queue, answerable);
          if (best < 0) break;
          auto const e = queue.takeAt (best);
          Slot sl;
          sl.call = e.call;
          sl.sent = e.sent.isEmpty () ? QStringLiteral ("-10") : e.sent;
          sl.rFirst = e.rFirst;
          sl.rcvd = e.rcvd;
          sl.tx1 = e.tx1;
          sl.since = period;
          sl.answered = e.answered;
          if (nbm::ma::slotStart (sl, rx.value (sl.call), nbm::ma::recentlyLogged (logged, sl.call, now))
              == nbm::ma::SlotStart::SkipClosedLogged)
            {
              skipped << sl.call;
              continue;
            }
          slots_ << sl;
        }
      auto msgs = nbm::ma::composeTx (slots_, smsg, my, period,
          [this] (Slot const& sl) {logBook << sl.call; nbm::ma::noteLogged (logged, sl.call, now);},
          [] (Slot const&, QString const&) {}, myGrid, nmax);
      while (msgs.size () > nmax) msgs.removeLast ();   // m_nbmMaTxMsgs: i < nmax
      return msgs;
    }
  };
}

class TestNbmMultiAnswerSim : public QObject
{
  Q_OBJECT

private slots:
  // --- coda -------------------------------------------------------------------------------------

  // voce 196 (11/12): Multi Answer seriale anche in Q65; la chiave del periodo vale anche per «hhmm» (Q65-60)
  void q65ModeServedAndPeriodKey ()
  {
    QVERIFY (nbm::ma::modeServed ("FT8", false));
    QVERIFY (nbm::ma::modeServed ("FT4", false));
    QVERIFY (nbm::ma::modeServed ("Q65", true));
    QVERIFY (!nbm::ma::modeServed ("Q65", false));     // Q65 solo col Pile-up
    QVERIFY (!nbm::ma::modeServed ("JT65", true));
    QVERIFY (!nbm::ma::modeServed ("MSK144", false));
    QVERIFY (nbm::ma::qsoInProgressWords ({"IC8TEM", "K1ABC", "R", "FN42"}));
    QVERIFY (nbm::ma::qsoInProgressWords ({"IC8TEM", "K1ABC", "R-12"}));
    QVERIFY (nbm::ma::qsoInProgressWords ({"IC8TEM", "K1ABC", "RRR"}));
    QVERIFY (!nbm::ma::qsoInProgressWords ({"IC8TEM", "K1ABC", "FN42"}));
    QVERIFY (!nbm::ma::qsoInProgressWords ({"IC8TEM", "K1ABC", "R"}));
    QCOMPARE (nbm::ma::queueExpiryMs (15000), qint64 (240000));
    QCOMPARE (nbm::ma::queueExpiryMs (300000), qint64 (1800000));
    QCOMPARE (nbm::ma::holdAfterLogMs (15000, false, 4), qint64 (15500));
    QCOMPARE (nbm::ma::holdAfterLogMs (60000, true, 4), qint64 (450000));   // voce 677: 4 RRR e i loro ascolti
    QCOMPARE (nbm::ma::holdAfterLogMs (60000, true, 1), qint64 (90000));
    QCOMPARE (nbm::ma::periodKey ("123015 -10  0.2 1234 ~  IC8TEM K1ABC FN42"), QString {"123015"});
    QCOMPARE (nbm::ma::periodKey ("1621 -24  2.6 1002 :  IC8TEM VK7MO QE38"), QString {"1621"});
    QCOMPARE (nbm::ma::periodKey ("1621 -12  2.5 1010 :  IC8TEM W7GJ R-12"), nbm::ma::periodKey ("1621 -24  2.6 1002 :  IC8TEM VK7MO QE38"));
  }

  void queueOrderScoreThenOldest ()
  {
    QList<Entry> q {entry ("K1AAA", 100, kT0 + 2000), entry ("JA1BBB", 3000, kT0 + 5000), entry ("VK2CCC", 3000, kT0 + 1000)};
    auto const all = [] (Entry const&) {return true;};
    QCOMPARE (nbm::ma::pickBest (q, all), 2);              // novita' 3000 a pari punteggio: chi chiama da piu' tempo
    q[2].score = 100;
    QCOMPARE (nbm::ma::pickBest (q, all), 1);
    QCOMPARE (nbm::ma::pickBest (QList<Entry> {}, all), -1);
  }

  // --- voce 200: spareggio della tratta aperta (idea di F4NJU/FT8-Autopilot) ---------------------

  void pathScoreDayNightBands ()
  {
    // 21/6 12:00 UTC: sole alto in Europa e in Africa, in Giappone sono le 21 locali (buio)
    qint64 const noonJune = QDateTime {QDate {2026, 6, 21}, QTime {12, 0}, Qt::UTC}.toMSecsSinceEpoch ();
    qint64 const midnightDec = QDateTime {QDate {2026, 12, 21}, QTime {0, 0}, Qt::UTC}.toMSecsSinceEpoch ();
    // JN70 (Napoli) - IO91 (Londra), 1600 km: a mezzogiorno 20 m aperta, 160 m chiusa
    int const day20 = nbm::ma::pathScore (noonJune, 14.074, "JN70", "IO91");
    int const day160 = nbm::ma::pathScore (noonJune, 1.840, "JN70", "IO91");
    QVERIFY2 (day20 > 70, qPrintable (QString::number (day20)));
    QVERIFY2 (day160 < 25, qPrintable (QString::number (day160)));
    // a mezzanotte di dicembre il contrario
    int const night20 = nbm::ma::pathScore (midnightDec, 14.074, "JN70", "IO91");
    int const night160 = nbm::ma::pathScore (midnightDec, 1.840, "JN70", "IO91");
    QVERIFY2 (night160 > 70, qPrintable (QString::number (night160)));
    QVERIFY2 (night20 < day20, qPrintable (QString::number (night20)));
    // 10 m: a mezzogiorno in Europa con l'Africa (giorno ai due capi) meglio che col Giappone (notte a JA)
    int const af10 = nbm::ma::pathScore (noonJune, 28.074, "JN70", "KG33");
    int const ja10 = nbm::ma::pathScore (noonJune, 28.074, "JN70", "PM95");
    QVERIFY2 (af10 > ja10, qPrintable (QStringLiteral ("%1 %2").arg (af10).arg (ja10)));
    // non si sa: locatore mancante o sbagliato, VHF senza modello
    QCOMPARE (nbm::ma::pathScore (noonJune, 14.074, "JN70", ""), 50);
    QCOMPARE (nbm::ma::pathScore (noonJune, 14.074, "JN70", "ZZ99"), 50);
    QCOMPARE (nbm::ma::pathScore (noonJune, 144.174, "JN70", "IO91"), 50);
    // SFI e Kp solo se noti: SFI alto aiuta i 10 m, Kp alto penalizza le tratte vicine al polo
    QVERIFY (nbm::ma::pathScore (noonJune, 28.074, "JN70", "KG33", 180) >= af10);
    int const polar = nbm::ma::pathScore (midnightDec, 3.573, "KP20", "KP03");
    QVERIFY (nbm::ma::pathScore (midnightDec, 3.573, "KP20", "KP03", -1, 7) < polar);
    // sempre 0-100
    for (int h = 0; h < 24; h += 3)
      for (double f : {1.84, 3.573, 7.074, 10.136, 14.074, 18.1, 21.074, 24.915, 28.074})
        {
          int const x = nbm::ma::pathScore (midnightDec + h * 3600000LL, f, "JN70", "PM95", 300, 9);
          QVERIFY (x >= 0 && x <= 100);
        }
  }

  void pathOnlyBreaksTies ()
  {
    auto const all = [] (Entry const&) {return true;};
    // stesso punteggio: vince la tratta piu' aperta anche se ha chiamato dopo
    QList<Entry> q {entry ("K1AAA", 100, kT0), entry ("G4BBB", 100, kT0 + 3000)};
    q[0].path = 20; q[1].path = 80;
    QCOMPARE (nbm::ma::pickBest (q, all), 1);
    // punteggio diverso: la tratta non conta
    q[0].score = 101;
    QCOMPARE (nbm::ma::pickBest (q, all), 0);
    // stessa tratta: chi chiama da piu' tempo, come prima
    q[0].score = 100; q[0].path = 80;
    QCOMPARE (nbm::ma::pickBest (q, all), 0);
    // spareggio spento (path 0 per tutti): ordine di prima
    q[0].path = q[1].path = 0;
    QCOMPARE (nbm::ma::pickBest (q, all), 0);
    // le precedenze restano sopra: «a meta' QSO» con tratta chiusa batte un CQ con tratta aperta
    QList<Entry> r {entry ("DL5EAG", 26, kT0 + 5000), entry ("EX8ABQ", 26, kT0)};
    r[0].qso = true; r[0].path = 5; r[1].path = 95;
    QCOMPARE (nbm::ma::pickBest (r, all), 0);
    // «rispondi subito» resta davanti a tutti
    r << entry ("VK2CCC", 26, kT0 + 9000);
    r[2].path = 0;
    nbm::ma::promoteToTop (r, 2, kT0 + 9000);
    QCOMPARE (r[nbm::ma::pickBest (r, all)].call, QString {"VK2CCC"});
    // fra due «rispondi subito» conta l'ordine dell'operatore, non la tratta (revisione)
    r << entry ("JA1DDD", 26, kT0 + 12000);
    r[3].path = 99;
    nbm::ma::promoteToTop (r, 3, kT0 + 12000);
    QCOMPARE (r[nbm::ma::pickBest (r, all)].call, QString {"VK2CCC"});
    // Caccia: stessa regola su punteggi interi
    QVERIFY (nbm::ma::pathBreaksTie (3000, 70, 3000, 40));
    QVERIFY (!nbm::ma::pathBreaksTie (3000, 70, 3001, 40));
    QVERIFY (!nbm::ma::pathBreaksTie (3000, 0, 3000, 0));
    // chi richiama aggiorna la tratta (cambia con l'ora)
    Entry again = entry ("G4BBB", 100, kT0 + 60000);
    again.path = 33;
    QList<Entry> s {entry ("G4BBB", 100, kT0)};
    QVERIFY (nbm::ma::queueRefresh (s, again));
    QCOMPARE (s[0].path, 33);
  }

  void queueQsoInProgressFirst ()
  {
    // 6/12, log 13:11-13:13: ordine per distanza; DL5EAG (1336 km) mi manda R+16, EX8ABQ e UK8APK (cliccati, 4500-5000 km)
    // e DH3KR (locatore) aspettano: prima si chiude il QSO di DL5EAG, poi l'ordine solito
    QList<Entry> q {entry ("DL5EAG", 26, kT0), entry ("DH3KR", 24, kT0 + 1000), entry ("EX8ABQ", 99, kT0 + 2000), entry ("UK8APK", 90, kT0 + 3000)};
    q[0].qso = true;
    q[2].tx1 = q[3].tx1 = true;
    auto const all = [] (Entry const&) {return true;};
    QCOMPARE (nbm::ma::pickBest (q, all), 0);
    q.removeAt (0);
    QCOMPARE (nbm::ma::pickBest (q, all), 1);              // poi la distanza come prima
    // «rispondi subito» resta davanti a tutti
    q.prepend (entry ("DL5EAG", 26, kT0));
    q[0].qso = true;
    nbm::ma::promoteToTop (q, 3, kT0 + 5000);
    QCOMPARE (q[nbm::ma::pickBest (q, all)].call, QString {"UK8APK"});
    // richiama con il locatore (non piu' a meta' QSO): vale il messaggio nuovo
    auto again = entry ("DL5EAG", 26, kT0 + 9000);
    QVERIFY (nbm::ma::queueRefresh (q, again));
    QVERIFY (!q[1].qso);
    QVERIFY (nbm::ma::qsoInProgress ("R+16") && nbm::ma::qsoInProgress ("R-07") && nbm::ma::qsoInProgress ("RRR"));
    QVERIFY (!nbm::ma::qsoInProgress ("-07") && !nbm::ma::qsoInProgress ("RR73") && !nbm::ma::qsoInProgress ("JO31"));
  }

  // --- voce 182 (10/12, idea di VU3EXH dal firmware sBITX): andamento dell'SNR -----------------

  void snrTrendRisingFallingFlat ()
  {
    nbm::ma::SnrTrend t;
    // chi chiama ogni 2 periodi: -18, -15, -12 -> sale; -5, -9, -12 -> cala; -10, -11, -10 -> stabile
    for (auto const& [p, snr] : std::initializer_list<std::pair<qint64, int>> {{100, -18}, {102, -15}, {104, -12}})
      t.note ("UP1", p, snr);
    for (auto const& [p, snr] : std::initializer_list<std::pair<qint64, int>> {{100, -5}, {102, -9}, {104, -12}})
      t.note ("DN1", p, snr);
    for (auto const& [p, snr] : std::initializer_list<std::pair<qint64, int>> {{100, -10}, {102, -11}, {104, -10}})
      t.note ("FL1", p, snr);
    t.note ("ONE", 104, -20);
    QCOMPARE (t.trend ("UP1", 104), 1);
    QCOMPARE (t.trend ("DN1", 104), -1);
    QCOMPARE (t.trend ("FL1", 104), 0);
    QCOMPARE (t.trend ("ONE", 104), 0);        // un passaggio solo: non si sa
    QCOMPARE (t.trend ("NONE", 104), 0);
    // stesso periodo letto da piu' passate del decoder: vale il piu' forte, non un passaggio in piu'
    t.note ("ONE", 104, -14);
    QCOMPARE (t.trend ("ONE", 104), 0);
    // passaggi vecchi (oltre 8 periodi) non contano: UP1 non si sente da 10 periodi
    QCOMPARE (t.trend ("UP1", 114), 0);
    t.note ("X", 120, -10);                     // un periodo nuovo pulisce le stazioni sparite
    QCOMPARE (t.size (), 1);
    // al massimo 4 passaggi: i vecchi escono
    for (int i = 0; i < 6; ++i) t.note ("LONG", 200 + 2 * i, i < 4 ? -20 : -10);
    QCOMPARE (t.trend ("LONG", 210), 1);
  }

  void snrTrendPeriodIndex ()
  {
    // FT8: 15 s; la riga 235945 letta alle 00:00:02 del giorno dopo appartiene al giorno prima
    qint64 const midnight = 1765411200000;     // 11/12/2025 00:00:00 UTC
    qint64 const a = nbm::ma::periodIndex (midnight + 2000, 23 * 3600 + 59 * 60 + 45, 15.0);
    qint64 const b = nbm::ma::periodIndex (midnight + 16000, 0, 15.0);
    QCOMPARE (b - a, qint64 (1));
    QCOMPARE (nbm::ma::periodIndex (midnight + 20000, 15, 15.0) - b, qint64 (1));
  }

  void snrTrendModeChangeRestarts ()
  {
    // 11/12, revisione: da FT4 (indici ~doppi) a FT8 i campioni FT4 sembravano «nel futuro», la pulizia si fermava e i
    // campioni FT8 nuovi venivano buttati. Ora un indice molto piu' basso riparte da zero
    nbm::ma::SnrTrend t;
    t.note ("K1ABC", 2000, -20);
    t.note ("K1ABC", 2002, -10);
    QCOMPARE (t.trend ("K1ABC", 2002), 1);
    t.note ("K1ABC", 1001, -5);        // FT8: indice dimezzato
    t.note ("K1ABC", 1002, -15);
    QCOMPARE (t.trend ("K1ABC", 1002), -1);   // solo i campioni FT8
    QCOMPARE (t.size (), 1);
  }

  void snrTrendInsideGroupsOnly ()
  {
    QCOMPARE (nbm::ma::trendAdjust (1, 1), 3);
    QCOMPARE (nbm::ma::trendAdjust (-1, 1), -5);
    QCOMPARE (nbm::ma::trendAdjust (0, 10), 0);
    QCOMPARE (nbm::ma::trendAdjust (-1, 10), -50);
    auto const all = [] (Entry const&) {return true;};
    // ordine «il piu' forte» (punteggio = SNR): -10 che cala (-15) perde con -12 che sale (-9)
    QList<Entry> q {entry ("DOWN", -10, kT0), entry ("UP", -12, kT0 + 1000)};
    QCOMPARE (nbm::ma::pickBest (q, all), 0);
    q[0].trendAdj = nbm::ma::trendAdjust (-1, 1);
    q[1].trendAdj = nbm::ma::trendAdjust (1, 1);
    QCOMPARE (nbm::ma::pickBest (q, all), 1);
    // ma le precedenze restano sopra: chi e' a meta' QSO (anche se cala) passa davanti a chi sale
    q[0].qso = true;
    QCOMPARE (nbm::ma::pickBest (q, all), 0);
    // e «rispondi subito» resta davanti a tutti, senza sommare niente al punteggio massimo
    q << entry ("NOW", 0, kT0 + 2000);
    q[2].trendAdj = -50;
    nbm::ma::promoteToTop (q, 2, kT0 + 3000);
    QCOMPARE (q[nbm::ma::pickBest (q, all)].call, QString {"NOW"});
    QCOMPARE (nbm::ma::rankedScore (q[0]), std::numeric_limits<int>::max ());
    // una novita' (3000) non viene scavalcata da un bonus (al massimo +30 con i km)
    QList<Entry> r {entry ("DXCC", 3000 + 10, kT0), entry ("NEAR", 2500 + 390, kT0 + 1000)};
    r[0].trendAdj = nbm::ma::trendAdjust (-1, 10);
    r[1].trendAdj = nbm::ma::trendAdjust (1, 10);
    QCOMPARE (nbm::ma::pickBest (r, all), 0);
    // richiamata: l'andamento nuovo vale (queueRefresh)
    auto again = entry ("NEAR", 2890, kT0 + 9000);
    again.trendAdj = -50;
    QVERIFY (nbm::ma::queueRefresh (r, again));
    QCOMPARE (r[1].trendAdj, -50);
  }

  void queueOnlyOppositePeriod ()
  {
    // io trasmetto nel 1o periodo (pari): si serve solo chi trasmette nel 2o; chi non si sa (-1) si serve sempre
    QVERIFY (!nbm::ma::answerable (1, true));
    QVERIFY (nbm::ma::answerable (0, true));
    QVERIFY (nbm::ma::answerable (1, false));
    QVERIFY (!nbm::ma::answerable (0, false));
    QVERIFY (nbm::ma::answerable (-1, true));
    QList<Entry> q {entry ("DL1AAA", 3000, kT0, 1), entry ("F5BBB", 10, kT0 + 9000, 0)};
    auto const ok = [] (Entry const& e) {return nbm::ma::answerable (e.first, true);};
    QCOMPARE (nbm::ma::pickBest (q, ok), 1);               // il DXCC nuovo e' nel mio stesso periodo: non mi sente
  }

  void queueRepeatedCallKeepsPlace ()
  {
    QList<Entry> q {entry ("K1AAA", 10, kT0), entry ("G4NSO", 20, kT0 + 1000), entry ("EA1CCC", 30, kT0 + 2000)};
    q[1].sent = "-07"; q[1].rcvd = "-12"; q[1].grid = "IO91"; q[1].rFirst = true;   // rimesso in coda dalla tacca
    auto again = entry ("G4NSO", 20, kT0 + 30000);
    again.snr = -3;
    QVERIFY (nbm::ma::queueRefresh (q, again));
    QCOMPARE (q.size (), 3);
    QCOMPARE (q[1].call, QString {"G4NSO"});                // resta al suo posto
    QCOMPARE (q[1].ms, kT0 + 30000);
    QCOMPARE (q[1].snr, -3);
    QVERIFY (q[1].sent.isEmpty () && q[1].rcvd.isEmpty () && q[1].grid.isEmpty () && !q[1].rFirst);   // vale il messaggio nuovo
    QVERIFY (!nbm::ma::queueRefresh (q, entry ("ZL1DDD", 5, kT0)));   // nuovo: lo aggiunge il chiamante
    QCOMPARE (q.size (), 3);
  }

  void answerNowGoesToTop ()
  {
    // «rispondi subito» con gli slot: in cima alla coda, con l'ora attuale (con 0 la pulizia dei 16 periodi la cancellava)
    QList<Entry> q {entry ("JA1BBB", 3000, kT0), entry ("K1AAA", 0, kT0 + 1000), entry ("G4NSO", 50, kT0 + 2000)};
    qint64 const now = kT0 + 20 * 60000;
    nbm::ma::promoteToTop (q, 1, now);
    QCOMPARE (q[0].call, QString {"K1AAA"});
    QCOMPARE (q[0].ms, now);
    QCOMPARE (nbm::ma::pickBest (q, [] (Entry const&) {return true;}), 0);   // davanti anche al DXCC nuovo
    QVERIFY (!(now - q[0].ms > 16 * 15000));                                   // la pulizia della coda non lo tocca
  }

  void busySlotsIgnoreWaitingRr73 ()
  {
    QList<Slot> s = slotList (3);
    s[0].state = 2; s[0].rr73At = "120000";   // RR73 in aria il periodo prima: aspetta solo la chiusura
    s[1].state = 2; s[1].rr73At = "120030";   // RR73 deciso in questa passata: occupa ancora il posto
    s[2].state = 0;
    QCOMPARE (nbm::ma::busySlots (s, QString {"120030"}), 2);
  }

  // --- niente doppia registrazione entro 10 minuti -------------------------------------------------

  void relogGuardTenMinutes ()
  {
    QHash<QString, qint64> logged;
    nbm::ma::noteLogged (logged, "G4NSO", kT0);
    QVERIFY (nbm::ma::recentlyLogged (logged, "G4NSO", kT0 + 56000));          // log 13:00-13:01: 56 s dopo
    QVERIFY (nbm::ma::recentlyLogged (logged, "G4NSO/P", kT0 + 56000));        // stesso nominativo base
    QVERIFY (nbm::ma::recentlyLogged (logged, "G4NSO", kT0 + 599999));
    QVERIFY (!nbm::ma::recentlyLogged (logged, "G4NSO", kT0 + 600000));
    QVERIFY (!nbm::ma::recentlyLogged (logged, "K1AAA", kT0 + 1000));
    nbm::ma::noteLogged (logged, "K1AAA", kT0 + 600001);                       // registrandone un altro si pulisce
    QCOMPARE (logged.size (), 1);
    nbm::ma::noteLogged (logged, QString {}, kT0 + 600002);                    // nominativo vuoto: solo pulizia
    QCOMPARE (logged.size (), 1);
  }

  void answerNowAfterLogNoDuplicate ()
  {
    // G4NSO registrato, 56 s dopo l'operatore lo rimette in uno slot («rispondi subito») e lui manda R-10:
    // lo slot parte dall'RR73 ma il QSO non si registra di nuovo
    MapSim m;
    nbm::ma::noteLogged (m.logged, "G4NSO", kT0);
    m.now = kT0 + 56000;
    m.queue << entry ("G4NSO", std::numeric_limits<int>::max (), m.now);
    auto const msgs = m.step ("130030", {{"G4NSO", "R-10"}});
    QCOMPARE (msgs, QStringList {"G4NSO IC8TEM RR73"});
    QVERIFY (m.logBook.isEmpty ());
    // e se manda gia' l'RR73 ed e' registrato non entra nemmeno in uno slot
    MapSim m2;
    nbm::ma::noteLogged (m2.logged, "G4NSO", kT0);
    m2.now = kT0 + 56000;
    m2.queue << entry ("G4NSO", 1, m2.now);
    QVERIFY (m2.step ("130030", {{"G4NSO", "RR73"}}).isEmpty ());
    QCOMPARE (m2.skipped, QStringList {"G4NSO"});
    QVERIFY (m2.logBook.isEmpty ());
  }

  // --- slot simultanei: QSO interi con decodifiche finte -------------------------------------------

  // --- 6/12, IC8TEM: «se io clicco ed aggiungo un call, devi partire dal messaggio tx1 e non dal tx2» ------

  void clickedCallStartsWithTx1 ()
  {
    MapSim m;
    auto a = entry ("JA1AAA", 100, kT0);
    a.line = "000000 -10  0.1 1500 ~  CQ JA1AAA PM95";
    a.tx1 = true;
    m.queue << a;
    QCOMPARE (m.step ("120000", {}), (QStringList {"JA1AAA IC8TEM JN70"}));   // Tx1: nominativi e locatore a 4
    QVERIFY (m.slots_[0].tx1);
    QCOMPARE (m.step ("120030", {}), (QStringList {"JA1AAA IC8TEM JN70"}));   // nessuna risposta: Tx1 di nuovo
    QCOMPARE (m.slots_[0].tries, 1);
    // risponde col rapporto: R+rapporto, prove azzerate
    QCOMPARE (m.step ("120100", {{"JA1AAA", "-12"}}), (QStringList {"JA1AAA IC8TEM R-10"}));
    QVERIFY (!m.slots_[0].tx1);
    QCOMPARE (m.slots_[0].rcvd, QString {"-12"});
    QCOMPARE (m.slots_[0].tries, 0);
    // il suo RR73 chiude: RR73 e registrazione una volta
    QCOMPARE (m.step ("120130", {{"JA1AAA", "RR73"}}), (QStringList {"JA1AAA IC8TEM 73"}));   // voce 831
    QCOMPARE (m.logBook, (QStringList {"JA1AAA"}));
  }

  void clickedCallAnswersWithGridOrRoger ()
  {
    MapSim m;
    auto a = entry ("K1BBB", 100, kT0); a.tx1 = true;
    auto b = entry ("VK2CCC", 50, kT0 + 1000); b.tx1 = true;
    m.queue << a << b;
    QCOMPARE (m.step ("120000", {}), (QStringList {"K1BBB IC8TEM JN70", "VK2CCC IC8TEM JN70"}));
    // K1BBB mi risponde col locatore: il rapporto; VK2CCC salta a R+rapporto: RR73
    QCOMPARE (m.step ("120030", {{"K1BBB", "FN42"}, {"VK2CCC", "R-05"}}),
              (QStringList {"VK2CCC RR73; K1BBB <IC8TEM> -10"}));
    QCOMPARE (m.logBook, (QStringList {"VK2CCC"}));
    QVERIFY (!m.slots_[0].tx1);
  }

  void clickedCallIgnoresForeignRr73 ()
  {
    MapSim m;
    auto a = entry ("JA1AAA", 100, kT0); a.tx1 = true;
    m.queue << a;
    m.step ("120000", {});
    // un RR73 (di un QSO vecchio o d'altri) non fa partire niente: resta il Tx1
    QCOMPARE (m.step ("120030", {{"JA1AAA", "RR73"}}), (QStringList {"JA1AAA IC8TEM JN70"}));
    QVERIFY (m.slots_[0].tx1);
    QVERIFY (m.logBook.isEmpty ());
  }

  void clickedCallNoAnswerFreesSlot ()
  {
    MapSim m;
    m.tries = 2;
    auto a = entry ("JA1AAA", 100, kT0); a.tx1 = true;
    m.queue << a;
    m.step ("120000", {});
    m.step ("120030", {});
    QVERIFY (m.step ("120100", {}).isEmpty ());
    QCOMPARE (m.noAnswer, (QStringList {"JA1AAA"}));
  }

  void clickedCallAlreadyCallingMeSkipsTx1 ()
  {
    // cliccato, ma in questo periodo mi ha gia' chiamato col locatore: si parte dal rapporto
    MapSim m;
    auto a = entry ("JA1AAA", 100, kT0); a.tx1 = true;
    m.queue << a;
    QCOMPARE (m.step ("120000", {{"JA1AAA", "PM95"}}), (QStringList {"JA1AAA IC8TEM -10"}));
    QVERIFY (!m.slots_[0].tx1);
  }

  void smsgNeverCarriesTx1 ()
  {
    MapSim m;
    Slot a; a.call = "JA1AAA"; a.state = 1; a.sent = "-10";
    Slot b; b.call = "K1BBB"; b.tx1 = true; b.sent = "-10";
    m.slots_ << a << b;
    QCOMPARE (m.step ("120000", {{"JA1AAA", "R-07"}}), (QStringList {"JA1AAA IC8TEM RR73", "K1BBB IC8TEM JN70"}));
  }

  void tx1NonstandardCalls ()
  {
    QList<Slot> s;
    Slot a; a.call = "PJ4/K1ABC"; a.tx1 = true;
    s << a;
    QCOMPARE (nbm::ma::composeTx (s, true, QString {"IC8TEM"}, QString {"120000"}, [] (Slot const&) {},
                                  [] (Slot const&, QString const&) {}, QString {"JN70FU"}),
              (QStringList {"<PJ4/K1ABC> IC8TEM JN70"}));
    QList<Slot> t;
    Slot b; b.call = "JA1AAA"; b.tx1 = true;
    t << b;
    QCOMPARE (nbm::ma::composeTx (t, true, QString {"IT9/IC8TEM"}, QString {"120000"}, [] (Slot const&) {},
                                  [] (Slot const&, QString const&) {}, QString {"JN70FU"}),
              (QStringList {"<JA1AAA> IT9/IC8TEM"}));
  }

  // IC8TEM-Claude (6/12, IC8TEM: «non va il multi answer con i call composti», log 10:25 OZ99X): rapporti e RR73
  // con nominativi non standard fra < > come genStdMsgs (prima «OZ99X IC8TEM -09» non si codificava)
  void reportAndRr73NonstandardCalls ()
  {
    auto none = [] (Slot const&) {};
    auto noEven = [] (Slot const&, QString const&) {};
    QList<Slot> s;
    Slot a; a.call = "OZ99X"; a.sent = "-09";
    s << a;
    QCOMPARE (nbm::ma::composeTx (s, true, QString {"IC8TEM"}, QString {"102500"}, none, noEven),
              QStringList {"<OZ99X> IC8TEM -09"});
    s[0].rFirst = true;
    QCOMPARE (nbm::ma::composeTx (s, true, QString {"IC8TEM"}, QString {"102500"}, none, noEven),
              QStringList {"<OZ99X> IC8TEM R-09"});
    s[0].rFirst = false;
    s[0].state = 1;
    QCOMPARE (nbm::ma::composeTx (s, true, QString {"IC8TEM"}, QString {"102530"}, none, noEven),
              QStringList {"OZ99X <IC8TEM> RR73"});
    // suo composto (EA8/OZ1ABC) e mio composto (IT9/IC8TEM)
    QList<Slot> t;
    Slot b; b.call = "EA8/OZ1ABC"; b.sent = "-12";
    t << b;
    QCOMPARE (nbm::ma::composeTx (t, true, QString {"IC8TEM"}, QString {"102500"}, none, noEven),
              QStringList {"<EA8/OZ1ABC> IC8TEM -12"});
    QList<Slot> u;
    Slot c; c.call = "JA1AAA"; c.sent = "-12";
    u << c;
    QCOMPARE (nbm::ma::composeTx (u, true, QString {"IT9/IC8TEM"}, QString {"102500"}, none, noEven),
              QStringList {"JA1AAA <IT9/IC8TEM> -12"});
    u[0].state = 1;
    QCOMPARE (nbm::ma::composeTx (u, true, QString {"IT9/IC8TEM"}, QString {"102530"}, none, noEven),
              QStringList {"<JA1AAA> IT9/IC8TEM RR73"});
    // revisione: accanto a un nominativo fra < > niente /P o /R nel rapporto (il packer lo rifiuta); l'RR73 li tiene
    QList<Slot> p;
    Slot d; d.call = "OZ99X"; d.sent = "-09";
    p << d;
    QCOMPARE (nbm::ma::composeTx (p, true, QString {"IC8TEM/P"}, QString {"102500"}, none, noEven),
              QStringList {"<OZ99X> IC8TEM -09"});
    p[0].state = 1;
    QCOMPARE (nbm::ma::composeTx (p, true, QString {"IC8TEM/P"}, QString {"102530"}, none, noEven),
              QStringList {"OZ99X <IC8TEM/P> RR73"});
    QList<Slot> q;
    Slot e; e.call = "DL1ABC/P"; e.sent = "-12";
    q << e;
    QCOMPARE (nbm::ma::composeTx (q, true, QString {"IT9/IC8TEM"}, QString {"102500"}, none, noEven),
              QStringList {"DL1ABC <IT9/IC8TEM> -12"});
    QList<Slot> r;
    Slot f; f.call = "OZ99X"; f.tx1 = true;
    r << f;
    QCOMPARE (nbm::ma::composeTx (r, true, QString {"IC8TEM/P"}, QString {"102500"}, none, noEven, QString {"JN70FU"}),
              QStringList {"<OZ99X> IC8TEM JN70"});
    // SMSG: il messaggio composto porta solo nominativi standard, il non standard va da solo
    QList<Slot> v = slotList (2);
    v[0].call = "JF4GRK"; v[0].state = 1;
    v[1].call = "OZ99X"; v[1].sent = "-16";
    QCOMPARE (nbm::ma::composeTx (v, true, QString {"IC8TEM"}, QString {"102600"}, none, noEven),
              (QStringList {"JF4GRK IC8TEM RR73", "<OZ99X> IC8TEM -16"}));
    QList<Slot> w = slotList (2);
    w[0].call = "OZ99X"; w[0].state = 1;
    w[1].call = "JF4GRK"; w[1].sent = "-16";
    QCOMPARE (nbm::ma::composeTx (w, true, QString {"IC8TEM"}, QString {"102600"}, none, noEven),
              (QStringList {"OZ99X <IC8TEM> RR73", "JF4GRK IC8TEM -16"}));
    // IC8TEM-Claude (12/12, voce 261, regola di MSHV): tutti e due non standard, il rapporto va con due hash
    QList<Slot> x;
    Slot g; g.call = "LZ2020HV"; g.sent = "-09";
    x << g;
    QCOMPARE (nbm::ma::composeTx (x, true, QString {"YW18FIFA"}, QString {"102500"}, none, noEven),
              QStringList {"<LZ2020HV> <YW18FIFA> -09"});
    x[0].state = 1;
    QCOMPARE (nbm::ma::composeTx (x, true, QString {"YW18FIFA"}, QString {"102530"}, none, noEven),
              QStringList {"LZ2020HV <YW18FIFA> RR73"});
    // un /P davanti a un /R: «<suo> miobase -09» (prima «IK0NHT/R IC8TEM/P -09», che non si codifica)
    QList<Slot> y;
    Slot h; h.call = "IK0NHT/R"; h.sent = "-09";
    y << h;
    QCOMPARE (nbm::ma::composeTx (y, true, QString {"IC8TEM/P"}, QString {"102500"}, none, noEven),
              QStringList {"<IK0NHT/R> IC8TEM -09"});
    y[0].tx1 = true;
    QCOMPARE (nbm::ma::composeTx (y, true, QString {"IC8TEM/P"}, QString {"102500"}, none, noEven, QString {"JN70FU"}),
              QStringList {"<IK0NHT/R> IC8TEM/P"});
  }

  // IC8TEM-Claude (6/12, IC8TEM: «entro 3 secondi ... inserire in chiamata sul periodo»; log 11:30:02 DK1ZB)
  void answerInPeriodWithin3s ()
  {
    auto const ms = [] (QString const& iso) {
      auto t = QDateTime::fromString (iso, Qt::ISODateWithMs);
      t.setTimeSpec (Qt::UTC);
      return t.toMSecsSinceEpoch ();
    };
    // DK1ZB ha chiamato nel periodo 112945, trovato a 11:30:02.19: si risponde nel periodo 113000
    QVERIFY (nbm::ma::answerInPeriod (ms ("2026-12-06T11:30:02.190"), 15.0, QString {"112945"}, 3.0));
    // oltre i 3 s no
    QVERIFY (!nbm::ma::answerInPeriod (ms ("2026-12-06T11:30:03.300"), 15.0, QString {"112945"}, 3.0));
    // riga di due periodi prima (fonte lenta): no, va solo in coda
    QVERIFY (!nbm::ma::answerInPeriod (ms ("2026-12-06T11:30:17.000"), 15.0, QString {"112945"}, 3.0));
    // FT4 (7,5 s) con il limite decodificabile di 1,8 s
    QVERIFY (nbm::ma::answerInPeriod (ms ("2026-12-06T11:30:08.900"), 7.5, QString {"113000"}, 1.8));
    QVERIFY (!nbm::ma::answerInPeriod (ms ("2026-12-06T11:30:09.400"), 7.5, QString {"113000"}, 1.8));
    // a cavallo della mezzanotte UTC
    QVERIFY (nbm::ma::answerInPeriod (ms ("2026-12-07T00:00:01.000"), 15.0, QString {"235945"}, 3.0));
    QVERIFY (!nbm::ma::answerInPeriod (ms ("2026-12-06T11:30:01.000"), 15.0, QString {}, 3.0));

    // riga tardiva gia' superata o no
    // banda tranquilla: la MA e' ancora al periodo di due fa, la riga del periodo appena finito vale in pieno
    QVERIFY (!nbm::ma::lateLineStale (ms ("2026-12-06T11:30:02.000"), 15.0, QString {"112945"}, QString {"112930"}));
    // stesso periodo della MA: non superata
    QVERIFY (!nbm::ma::lateLineStale (ms ("2026-12-06T11:30:02.000"), 15.0, QString {"112945"}, QString {"112945"}));
    // due periodi prima: superata
    QVERIFY (nbm::ma::lateLineStale (ms ("2026-12-06T11:30:17.000"), 15.0, QString {"112945"}, QString {"112930"}));
    // FT8, passata anticipata del periodo 113000 gia' fatta a 11:30:12: la riga lenta di 112945 non la riporta indietro
    QVERIFY (nbm::ma::lateLineStale (ms ("2026-12-06T11:30:13.000"), 15.0, QString {"112945"}, QString {"113000"}));
  }

  // IC8TEM-Claude (22/12, voce 611, revisione della 590; registro dell'8/12 08:14:29, EU1BO DK7JK trovato a 6,5 s): in FT4
  // la fase tardiva finisce prima della fine del periodo. La mia TX deve ancora partire: chi chiama si serve subito
  void lateLineBeforeItsPeriodEnds ()
  {
    auto const ms = [] (QString const& iso) {
      auto t = QDateTime::fromString (iso, Qt::ISODateWithMs);
      t.setTimeSpec (Qt::UTC);
      return t.toMSecsSinceEpoch ();
    };
    QVERIFY (nbm::ma::linePeriodOpen (ms ("2026-12-06T11:30:06.400"), 7.5, QString {"113000"}));
    QVERIFY (nbm::ma::linePeriodOpen (ms ("2026-12-06T11:30:14.200"), 7.5, QString {"113007"}));   // periodo FT4 da 7,5 a 15
    QVERIFY (nbm::ma::linePeriodOpen (ms ("2026-12-06T11:30:14.200"), 15.0, QString {"113000"}));
    // periodo gia' finito: decide answerInPeriod, con il suo limite di secondi
    QVERIFY (!nbm::ma::linePeriodOpen (ms ("2026-12-06T11:30:07.600"), 7.5, QString {"113000"}));
    QVERIFY (!nbm::ma::linePeriodOpen (ms ("2026-12-06T11:30:14.200"), 15.0, QString {"112945"}));
    QVERIFY (!nbm::ma::linePeriodOpen (ms ("2026-12-06T11:30:14.200"), 15.0, QString {}));
    // riga del periodo in corso: mai superata, anche se la MA e' rimasta indietro (decoder principale senza righe)
    QVERIFY (!nbm::ma::lateLineStale (ms ("2026-12-06T11:30:06.400"), 7.5, QString {"113000"}, QString {"112945"}));
    QVERIFY (!nbm::ma::lateLineStale (ms ("2026-12-06T11:30:14.200"), 15.0, QString {"113000"}, QString {"112930"}));
    // riga lenta del periodo prima con la MA gia' al periodo in corso: superata, come prima
    QVERIFY (nbm::ma::lateLineStale (ms ("2026-12-06T11:30:06.400"), 7.5, QString {"112952"}, QString {"113000"}));
  }

  void lateReportAnswersTx1 ()
  {
    Slot sl; sl.call = "JA1AAA"; sl.tx1 = true; sl.sent = "-10";
    QCOMPARE (nbm::ma::lateLine (sl, QString {"-15"}, QString {"120000"}, false), nbm::ma::LateStep::None);
    QVERIFY (!sl.tx1);
    QVERIFY (sl.rFirst);
    QCOMPARE (sl.rcvd, QString {"-15"});
  }

  void queueRefreshDropsTx1WhenCalled ()
  {
    QList<Entry> q;
    auto a = entry ("JA1AAA", 100, kT0); a.tx1 = true;
    q << a;
    auto b = entry ("JA1AAA", 100, kT0 + 15000);   // ora mi chiama (riga indirizzata a me)
    QVERIFY (nbm::ma::queueRefresh (q, b));
    QVERIFY (!q[0].tx1);
  }

  void twoSlotsFullQso ()
  {
    MapSim m;
    auto a = entry ("JA1AAA", 3000, kT0);
    auto b = entry ("RN6MA", 100, kT0 + 1000);
    b.rFirst = true; b.rcvd = "-18"; b.sent = "-08";   // mi ha chiamato col rapporto (20 m 075715): R+rapporto
    m.queue << a << b;
    QCOMPARE (m.step ("120000", {}), (QStringList {"JA1AAA IC8TEM -10", "RN6MA IC8TEM R-08"}));
    // JA1AAA manda R-07, RN6MA il suo RR73: entrambi al RR73, registrati una volta sola
    QCOMPARE (m.step ("120030", {{"JA1AAA", "R-07"}, {"RN6MA", "RR73"}}),
              (QStringList {"JA1AAA IC8TEM RR73", "RN6MA IC8TEM 73"}));   // voce 831: RN6MA ha gia' chiuso, gli va il 73
    QCOMPARE (m.logBook, (QStringList {"JA1AAA", "RN6MA"}));
    QCOMPARE (m.slots_[0].rcvd, QString {"-07"});
    // periodo dopo: niente R ripetuto; alla prima passata (non finale) gli slot aspettano, alla finale si chiudono
    QVERIFY (m.step ("120100", {}, true, false).isEmpty ());
    QCOMPARE (m.slots_.size (), 2);
    QVERIFY (m.step ("120100", {}, false, true).isEmpty ());
    QVERIFY (m.slots_.isEmpty ());
    QCOMPARE (m.closed.size (), 2);
    QCOMPARE (m.logBook.size (), 2);
  }

  // IC8TEM-Claude (29/12, voce 831, IW0QOX 14:58:45 «IW0QOX SH6SSH RR73» -> «SH6SSH IW0QOX RR73»; IC8TEM: «siamo su tx5»):
  // a chi ha gia' chiuso va il 73; a chi manda R+rapporto resta l'RR73, che e' la mia conferma
  void closedPartnerGets73 ()
  {
    for (auto const& end : {QStringLiteral ("RR73"), QStringLiteral ("73"), QStringLiteral ("RRR")})
      {
        MapSim m;
        auto a = entry ("SH6SSH", 100, kT0);
        a.rFirst = true; a.rcvd = "-10"; a.sent = "-08";
        m.queue << a;
        QCOMPARE (m.step ("145815", {}), QStringList {"SH6SSH IC8TEM R-08"});
        QCOMPARE (m.step ("145845", {{"SH6SSH", end}}, true, false), QStringList {"SH6SSH IC8TEM 73"});
        QCOMPARE (m.step ("145845", {{"SH6SSH", end}}, false, true), QStringList {"SH6SSH IC8TEM 73"});   // passata dopo: resta il 73
        QCOMPARE (m.logBook, QStringList {"SH6SSH"});
        QVERIFY (m.step ("145915", {}).isEmpty ());
        QCOMPARE (m.closed, QStringList {"SH6SSH"});
        QCOMPARE (m.logBook, QStringList {"SH6SSH"});
      }
    // R+rapporto: RR73; se poi ripete l'R dopo il mio 73 non aveva finito, torna l'RR73 e il registro non raddoppia
    MapSim r;
    auto b = entry ("SH6SSH", 100, kT0);
    b.rFirst = true; b.rcvd = "-10"; b.sent = "-08";
    r.queue << b << entry ("K1ABC", 10, kT0);
    r.step ("145815", {});
    QCOMPARE (r.step ("145845", {{"SH6SSH", "RR73"}, {"K1ABC", "R-05"}}), (QStringList {"SH6SSH IC8TEM 73", "K1ABC IC8TEM RR73"}));
    QCOMPARE (r.step ("145915", {{"SH6SSH", "R-10"}}), QStringList {"SH6SSH IC8TEM RR73"});
    QCOMPARE (r.logBook, (QStringList {"SH6SSH", "K1ABC"}));
  }

  void closedPartner73OtherPaths ()
  {
    // ripete l'RRR perche' non ha copiato il 73: di nuovo 73
    Slot again; again.call = "SH6SSH"; again.rFirst = true; again.state = 2; again.rr73At = "145845"; again.bye = true; again.logged = true;
    QCOMPARE (nbm::ma::slotStep (again, QString {"RRR"}, true, true, QString {"145915"}, 4, true), nbm::ma::SlotStep::Keep);
    QCOMPARE (nbm::ma::finalMessage (again, QString {"IC8TEM"}), QString {"SH6SSH IC8TEM 73"});
    // un RR73 dubbio nella prima passata, poi nello stesso periodo l'R+rapporto sicuro: gli serve l'RR73
    Slot d; d.call = "SH6SSH"; d.rFirst = true; d.state = 2; d.rr73At = "145845"; d.bye = true;
    QCOMPARE (nbm::ma::slotStep (d, QString {"R-10"}, false, true, QString {"145845"}, 4, true), nbm::ma::SlotStep::Keep);
    QCOMPARE (nbm::ma::finalMessage (d, QString {"IC8TEM"}), QString {"SH6SSH IC8TEM RR73"});
    // slot nuovo per chi ha gia' chiuso senza registrazione
    Slot n; n.call = "SH6SSH"; n.sent = "-08";
    QCOMPARE (nbm::ma::slotStart (n, QString {"RR73"}, false), nbm::ma::SlotStart::ClosedNotLogged);
    QCOMPARE (nbm::ma::finalMessage (n, QString {"IC8TEM"}), QString {"SH6SSH IC8TEM 73"});
    // fase tardiva
    Slot l; l.call = "SH6SSH"; l.sent = "-08"; l.rFirst = true;
    QCOMPARE (nbm::ma::lateLine (l, QString {"RR73"}, QString {"145845"}, false), nbm::ma::LateStep::Rr73Next);
    QCOMPARE (nbm::ma::finalMessage (l, QString {"IC8TEM"}), QString {"SH6SSH IC8TEM 73"});
    // nominativi non standard: stesse forme dell'RR73
    Slot z; z.call = "OZ99X"; z.bye = true;
    QCOMPARE (nbm::ma::finalMessage (z, QString {"IC8TEM"}), QString {"OZ99X <IC8TEM> 73"});
    // SMSG: il messaggio composto porta solo l'RR73, quindi il 73 va da solo
    QList<Slot> s = slotList (2);
    s[0].call = "JF4GRK"; s[0].state = 1; s[0].bye = true;
    s[1].call = "IQ4JO"; s[1].sent = "-15";
    QCOMPARE (nbm::ma::composeTx (s, true, QString {"IC8TEM"}, QString {"071130"}, [] (Slot const&) {}, [] (Slot const&, QString const&) {}),
              (QStringList {"JF4GRK IC8TEM 73", "IQ4JO IC8TEM -15"}));
    // e' in aria? (registrazione a fine TX): vale il 73 come l'RR73, mai il rapporto o un altro nominativo
    QVERIFY (nbm::ma::isFinalFor (QString {"SH6SSH IC8TEM 73"}, QString {"SH6SSH"}));
    QVERIFY (nbm::ma::isFinalFor (QString {"OZ99X <IC8TEM> RR73"}, QString {"OZ99X"}));
    QVERIFY (nbm::ma::isFinalFor (QString {"JF4GRK RR73; IQ4JO <IC8TEM> -16"}, QString {"JF4GRK"}));
    QVERIFY (!nbm::ma::isFinalFor (QString {"JF4GRK RR73; IQ4JO <IC8TEM> -16"}, QString {"IQ4JO"}));
    QVERIFY (!nbm::ma::isFinalFor (QString {"SH6SSH IC8TEM R-08"}, QString {"SH6SSH"}));
    QVERIFY (!nbm::ma::isFinalFor (QString {"SH6SSH IC8TEM 73"}, QString {"K1ABC"}));
  }

  void smsgCompositeEvenReport ()
  {
    // un RR73 e un rapporto nuovo nello stesso messaggio; il rapporto dispari diventa pari (5 bit, 15 m 071130)
    QList<Slot> s = slotList (2);
    s[0].call = "JF4GRK"; s[0].state = 1;
    s[1].call = "IQ4JO"; s[1].sent = "-15";
    QStringList logged, even;
    auto const msgs = nbm::ma::composeTx (s, true, QString {"IC8TEM"}, QString {"071130"},
        [&logged] (Slot const& sl) {logged << sl.call;},
        [&even] (Slot const& sl, QString const& e) {even << sl.sent + ">" + e;});
    QCOMPARE (msgs, QStringList {"JF4GRK RR73; IQ4JO <IC8TEM> -16"});
    QCOMPARE (even, QStringList {"-15>-16"});
    QCOMPARE (s[1].sent, QString {"-16"});                 // si registra il rapporto davvero mandato
    QCOMPARE (logged, QStringList {"JF4GRK"});
    QCOMPARE (s[0].state, 2);
    QCOMPARE (s[0].rr73At, QString {"071130"});
    // chi aspetta R+rapporto non va nel messaggio composto (porta solo un rapporto senza R)
    QList<Slot> t = slotList (2);
    t[0].call = "JF4GRK"; t[0].state = 1;
    t[1].call = "RN6MA"; t[1].sent = "-08"; t[1].rFirst = true;
    QCOMPARE (nbm::ma::composeTx (t, true, QString {"IC8TEM"}, QString {"071200"}, [] (Slot const&) {}, [] (Slot const&, QString const&) {}),
              (QStringList {"JF4GRK IC8TEM RR73", "RN6MA IC8TEM R-08"}));
    // limiti del messaggio composto: da -30 a +32
    QList<Slot> u = slotList (2);
    u[0].call = "AA1A"; u[0].state = 1;
    u[1].call = "BB2B"; u[1].sent = "+35";
    QCOMPARE (nbm::ma::composeTx (u, true, QString {"IC8TEM"}, QString {"071230"}, [] (Slot const&) {}, [] (Slot const&, QString const&) {}),
              QStringList {"AA1A RR73; BB2B <IC8TEM> +32"});
  }

  void rr73NotCopiedRepeatedWithoutRelog ()
  {
    MapSim m;
    m.queue << entry ("W3FAY", 10, kT0);
    m.step ("120000", {});
    QCOMPARE (m.step ("120030", {{"W3FAY", "R-01"}}), QStringList {"W3FAY IC8TEM RR73"});
    QCOMPARE (m.logBook, QStringList {"W3FAY"});
    // non ha copiato l'RR73 e ripete R-01: si ripete l'RR73 senza registrare di nuovo
    QCOMPARE (m.step ("120100", {{"W3FAY", "R-01"}}), QStringList {"W3FAY IC8TEM RR73"});
    QCOMPARE (m.logBook, QStringList {"W3FAY"});
    // poi il suo RR73 (o niente) alla passata finale: chiuso, sempre un QSO solo
    QVERIFY (m.step ("120130", {{"W3FAY", "RR73"}}).isEmpty ());
    QCOMPARE (m.closed, QStringList {"W3FAY"});
    QCOMPARE (m.logBook, QStringList {"W3FAY"});
  }

  void noAnswerOnlyAtFinalPass ()
  {
    MapSim m;
    m.tries = 2;
    m.queue << entry ("3A2LF", 10, kT0);
    m.step ("120000", {}, true, false);                    // slot nuovo: rapporto, nessuna prova contata
    QCOMPARE (m.slots_.size (), 1);
    QCOMPARE (m.slots_[0].tries, 0);
    m.step ("120030", {}, true, false);                    // prova 1
    m.step ("120100", {}, true, false);                    // prova 2, ma non e' la passata finale: resta
    QCOMPARE (m.slots_.size (), 1);
    QCOMPARE (m.slots_[0].tries, 2);
    m.step ("120100", {}, false, true);                    // passata finale dello stesso periodo: slot libero
    QVERIFY (m.slots_.isEmpty ());
    QCOMPARE (m.noAnswer, QStringList {"3A2LF"});
    QVERIFY (m.logBook.isEmpty ());
  }

  // --- 18/12, voce 499 (IC8TEM: «3 solo se non ha mai risposto») ----------------------------------

  void silentTriesLimit ()
  {
    QCOMPARE (nbm::ma::triesLimit (4, false), 3);    // mai risposto: 3
    QCOMPARE (nbm::ma::triesLimit (4, true), 4);     // a meta' QSO: l'impostazione
    QCOMPARE (nbm::ma::triesLimit (7, false), 3);
    QCOMPARE (nbm::ma::triesLimit (7, true), 7);
    QCOMPARE (nbm::ma::triesLimit (2, false), 2);    // impostazione sotto 3: vale per tutti
    QCOMPARE (nbm::ma::triesLimit (0, true), 1);
    // risposta: solo in un periodo dopo quello della partenza; al rapporto contano rapporto, R+rapporto, RRR;
    // il locatore (chiamata ripetuta, non mi ha copiato) e RR73/73 (QSO vecchio) no; al Tx1 anche il locatore
    QVERIFY (!nbm::ma::answeredNow (QString {"-12"}, 0, false, "120000", "120000"));
    QVERIFY (!nbm::ma::answeredNow (QString {}, 0, false, "120030", "120000"));
    QVERIFY (!nbm::ma::answeredNow (QString {"RR73"}, 0, false, "120030", "120000"));
    QVERIFY (!nbm::ma::answeredNow (QString {"73"}, 0, false, "120030", "120000"));
    QVERIFY (!nbm::ma::answeredNow (QString {"RR73"}, 0, true, "120030", "120000"));
    QVERIFY (!nbm::ma::answeredNow (QString {"FN42"}, 0, false, "120030", "120000"));
    QVERIFY (nbm::ma::answeredNow (QString {"FN42"}, 0, true, "120030", "120000"));
    QVERIFY (nbm::ma::answeredNow (QString {"RR73"}, 2, false, "120030", "120000"));
    QVERIFY (nbm::ma::answeredNow (QString {"-12"}, 0, false, "120030", "120000"));
    QVERIFY (nbm::ma::answeredNow (QString {"R-12"}, 0, false, "120030", "120000"));
    QVERIFY (nbm::ma::answeredNow (QString {"RRR"}, 0, false, "120030", "120000"));
    // seriale: la risposta della fase tardiva del periodo dopo conta, la chiamata di partenza no
    QVERIFY (!nbm::ma::answeredNow (QString {"-15"}, 0, false, "120000", "120000"));
    QVERIFY (nbm::ma::answeredNow (QString {"-15"}, 0, false, "120030", "120000"));
  }

  void neverAnsweredLeavesAfterThree ()
  {
    MapSim m;                                              // impostazione 4
    m.queue << entry ("3A2LF", 10, kT0);
    m.step ("120000", {{"3A2LF", "JN33"}});                // la sua chiamata: slot nuovo, nessuna prova
    m.step ("120000", {{"3A2LF", "JN33"}}, false, true);   // ridecodificata nella passata finale: non e' una risposta
    QVERIFY (!m.slots_[0].answered);
    m.step ("120030", {});                                 // prova 1
    m.step ("120100", {});                                 // prova 2
    QCOMPARE (m.slots_.size (), 1);
    m.step ("120130", {}, true, false);                    // prova 3, prima passata: resta fino alla finale
    QCOMPARE (m.slots_.size (), 1);
    m.step ("120130", {}, false, true);                    // passata finale: slot libero dopo 3
    QVERIFY (m.slots_.isEmpty ());
    QCOMPARE (m.noAnswer, QStringList {"3A2LF"});
    // mi richiama: torna in coda e riparte da capo (di nuovo «mai risposto», prove da zero)
    m.queue << entry ("3A2LF", 10, kT0 + 200000);
    m.step ("120300", {{"3A2LF", "JN33"}});
    QCOMPARE (m.slots_.size (), 1);
    QCOMPARE (m.slots_[0].tries, 0);
    QVERIFY (!m.slots_[0].answered);
  }

  void answeredOnceKeepsTheSetting ()
  {
    MapSim m;                                              // impostazione 4
    m.queue << entry ("JA1AAA", 10, kT0);
    m.step ("120000", {{"JA1AAA", "PM95"}});
    m.step ("120030", {{"JA1AAA", "-12"}});                // mi risponde (non copia il mio R): prova 1
    QVERIFY (m.slots_[0].answered);
    m.step ("120100", {});                                 // 2
    m.step ("120130", {});                                 // 3: con 4 di impostazione resta
    QCOMPARE (m.slots_.size (), 1);
    QVERIFY (m.noAnswer.isEmpty ());
    m.step ("120200", {});                                 // 4: slot libero
    QCOMPARE (m.noAnswer, QStringList {"JA1AAA"});
  }

  void neverAnsweredRr73DoesNotCount ()
  {
    // un RR73 di un QSO vecchio mentre gli mando il rapporto non lo fa contare come «ha risposto»
    MapSim m;
    m.queue << entry ("K1AAA", 10, kT0);
    m.step ("120000", {});
    m.step ("120030", {{"K1AAA", "RR73"}});
    QVERIFY (!m.slots_[0].answered);
    // e nemmeno la sua chiamata ripetuta col locatore (non mi ha copiato): lasciato dopo 3
    m.step ("120100", {{"K1AAA", "FN42"}});
    QVERIFY (!m.slots_[0].answered);
    m.step ("120130", {});
    QCOMPARE (m.noAnswer, QStringList {"K1AAA"});
  }

  void lateLineAnswerCounts ()
  {
    // la risposta trovata solo dalla fase tardiva (L) conta, la sua chiamata di partenza ritrovata tardi no
    Slot sl; sl.call = "WB3BBG"; sl.sent = "-08"; sl.since = "124800";
    QCOMPARE (nbm::ma::lateLine (sl, QString {"FN20"}, QString {"124800"}, false), nbm::ma::LateStep::None);
    QVERIFY (!sl.answered);
    QCOMPARE (nbm::ma::lateLine (sl, QString {"-04"}, QString {"124830"}, false), nbm::ma::LateStep::None);
    QVERIFY (sl.answered);
    // da qui vale l'impostazione: alla terza prova senza risposta resta
    sl.tries = 2;
    QCOMPARE (nbm::ma::slotStep (sl, QString {}, true, true, QString {"124900"}, 4, false), nbm::ma::SlotStep::Keep);
    QCOMPARE (sl.tries, 3);
  }

  void backToQueueRemembersAnswer ()
  {
    // rimesso in coda dalla tacca dopo avermi risposto: nello slot nuovo vale ancora l'impostazione
    MapSim m;
    auto a = entry ("DL5EAG", 10, kT0);
    a.sent = "-07"; a.answered = true;
    m.queue << a;
    m.step ("120000", {});
    QVERIFY (m.slots_[0].answered);
    m.step ("120030", {}); m.step ("120100", {}); m.step ("120130", {});
    QCOMPARE (m.slots_.size (), 1);
    m.step ("120200", {});
    QCOMPARE (m.noAnswer, QStringList {"DL5EAG"});
  }

  void weakRogerInLaterPass ()
  {
    // collaudo 15 m: R-16 di JF4GRK solo nella passata dopo la prima: si passa all'RR73 senza contare prove
    Slot sl;
    sl.call = "JF4GRK"; sl.tries = 3;
    QCOMPARE (nbm::ma::slotStep (sl, QString {}, true, false, QString {"071100"}, 4, false), nbm::ma::SlotStep::Keep);
    QCOMPARE (sl.tries, 4);
    QCOMPARE (nbm::ma::slotStep (sl, QString {"R-16"}, false, false, QString {"071100"}, 4, false), nbm::ma::SlotStep::RogerLaterPass);
    QCOMPARE (sl.state, 1);
    QCOMPARE (sl.tries, 0);
    QCOMPARE (sl.rcvd, QString {"-16"});
    QVERIFY (!sl.logged);
    // una passata successiva con il solo rapporto aggiorna il ricevuto, non chiude lo slot prima della finale
    Slot s2;
    s2.call = "IQ4JO"; s2.tries = 4;
    QCOMPARE (nbm::ma::slotStep (s2, QString {"-13"}, false, false, QString {"071100"}, 4, false), nbm::ma::SlotStep::Keep);
    QCOMPARE (s2.rcvd, QString {"-13"});
    QCOMPARE (nbm::ma::slotStep (s2, QString {"-13"}, false, true, QString {"071100"}, 4, false), nbm::ma::SlotStep::NoAnswer);
  }

  void slotStartFromWhatWasSent ()
  {
    // G3TKT: QSO avviato a mano, poi in uno slot: si parte da quello che mi ha mandato nel periodo
    Slot r; r.call = "G3TKT";
    QCOMPARE (nbm::ma::slotStart (r, QString {"R+10"}, false), nbm::ma::SlotStart::FromRoger);
    QCOMPARE (r.state, 1); QCOMPARE (r.rcvd, QString {"+10"}); QVERIFY (!r.logged);
    Slot rrr; rrr.call = "G3TKT";
    QCOMPARE (nbm::ma::slotStart (rrr, QString {"RRR"}, true), nbm::ma::SlotStart::FromRoger);
    QVERIFY (rrr.logged);                                  // gia' registrato: RR73 senza registrare
    Slot p; p.call = "RN6MA";
    QCOMPARE (nbm::ma::slotStart (p, QString {"-18"}, false), nbm::ma::SlotStart::Normal);
    QVERIFY (p.rFirst); QCOMPARE (p.rcvd, QString {"-18"});
    Slot n; n.call = "K1AAA";
    QCOMPARE (nbm::ma::slotStart (n, QString {}, false), nbm::ma::SlotStart::Normal);
    QCOMPARE (n.state, 0); QVERIFY (!n.rFirst);
  }

  // --- RR73 tardivo -----------------------------------------------------------------------------------

  void lateRogerAdvancesSlot ()
  {
    // log 12:48:49: «IC8TEM WB3BBG R-04» trovato solo dalla fase tardiva, 4,9 s dopo l'inizio della mia TX
    Slot sl; sl.call = "WB3BBG"; sl.sent = "-08"; sl.tries = 1;
    QCOMPARE (nbm::ma::lateLine (sl, QString {"R-04"}, QString {"124830"}, false), nbm::ma::LateStep::Rr73Next);
    QCOMPARE (sl.state, 1); QCOMPARE (sl.tries, 0); QCOMPARE (sl.rcvd, QString {"-04"}); QVERIFY (!sl.logged);
    // al periodo dopo parte l'RR73 (non il -08 ripetuto) e il QSO si registra una volta
    QList<Slot> s {sl};
    QStringList logged;
    auto const msgs = nbm::ma::composeTx (s, true, QString {"IC8TEM"}, QString {"124900"},
                                          [&logged] (Slot const& x) {logged << x.call;}, [] (Slot const&, QString const&) {});
    QCOMPARE (msgs, QStringList {"WB3BBG IC8TEM RR73"});
    QCOMPARE (logged, QStringList {"WB3BBG"});
  }

  void lateRogerAfterRr73RepeatsWithoutRelog ()
  {
    // RR73 gia' mandato (e registrato) il periodo prima; la fase tardiva trova il suo R-04 ripetuto: si ripete
    // l'RR73 senza registrare di nuovo
    Slot sl; sl.call = "WB3BBG"; sl.state = 2; sl.rr73At = "124900"; sl.logged = true; sl.rcvd = "-04";
    QCOMPARE (nbm::ma::lateLine (sl, QString {"R-04"}, QString {"124930"}, false), nbm::ma::LateStep::RepeatRr73);
    QCOMPARE (sl.state, 1);
    QVERIFY (sl.logged);
    QList<Slot> s {sl};
    int logs = 0;
    QCOMPARE (nbm::ma::composeTx (s, true, QString {"IC8TEM"}, QString {"125000"}, [&logs] (Slot const&) {++logs;},
                                  [] (Slot const&, QString const&) {}),
              QStringList {"WB3BBG IC8TEM RR73"});
    QCOMPARE (logs, 0);
    // RR73 deciso proprio per questo periodo: la riga tardiva non cambia niente
    Slot same; same.call = "WB3BBG"; same.state = 2; same.rr73At = "124930"; same.logged = true;
    QCOMPARE (nbm::ma::lateLine (same, QString {"R-04"}, QString {"124930"}, false), nbm::ma::LateStep::None);
    QCOMPARE (same.state, 2);
  }

  void lateRr73AfterQsoClosedIsIgnored ()
  {
    // il suo RR73 arriva tardi, dopo che ho mandato l'RR73 e registrato: nessun passo, nessuna nuova registrazione
    Slot sl; sl.call = "IK0NHT"; sl.state = 2; sl.rr73At = "130000"; sl.logged = true;
    QCOMPARE (nbm::ma::lateLine (sl, QString {"RR73"}, QString {"130030"}, true), nbm::ma::LateStep::None);
    QCOMPARE (sl.state, 2);
    // alla passata finale del periodo lo slot si chiude
    QCOMPARE (nbm::ma::slotStep (sl, QString {"RR73"}, true, true, QString {"130030"}, 4, true), nbm::ma::SlotStep::Closed);
    // e se poi richiama con l'RR73 entro 10 minuti non rientra in uno slot (ne' si registra)
    Slot again; again.call = "IK0NHT";
    QCOMPARE (nbm::ma::slotStart (again, QString {"RR73"}, true), nbm::ma::SlotStart::SkipClosedLogged);
    // se invece il QSO NON era registrato: un RR73 e lo si registra
    Slot notLogged; notLogged.call = "IK0NHT";
    QCOMPARE (nbm::ma::slotStart (notLogged, QString {"73"}, false), nbm::ma::SlotStart::ClosedNotLogged);
    QCOMPARE (notLogged.state, 1);
    QVERIFY (!notLogged.logged);
  }

  void lateRr73ClosesReportFirstQso ()
  {
    // RN6MA mi aveva chiamato col rapporto (R+rapporto mio): il suo RR73 tardivo chiude il QSO come un R-xx
    Slot sl; sl.call = "RN6MA"; sl.rFirst = true; sl.rcvd = "-18";
    QCOMPARE (nbm::ma::lateLine (sl, QString {"RR73"}, QString {"075730"}, false), nbm::ma::LateStep::Rr73Next);
    QCOMPARE (sl.state, 1);
    QCOMPARE (sl.rcvd, QString {"-18"});                   // il rapporto ricevuto resta quello di prima
    // senza R+rapporto mandato, un RR73 tardivo non fa avanzare (non e' una conferma del mio rapporto)
    Slot plain; plain.call = "K1AAA";
    QCOMPARE (nbm::ma::lateLine (plain, QString {"RR73"}, QString {"075730"}, false), nbm::ma::LateStep::None);
    QCOMPARE (plain.state, 0);
    // rapporto semplice nella fase tardiva: si ricorda, lo slot resta al rapporto
    QCOMPARE (nbm::ma::lateLine (plain, QString {"-12"}, QString {"075730"}, false), nbm::ma::LateStep::None);
    QCOMPARE (plain.rcvd, QString {"-12"});
  }

  void lateRogerForAlreadyLoggedStation ()
  {
    // fase tardiva per una stazione registrata da meno di 10 minuti (ad esempio dall'auto-sequenza normale):
    // RR73 si', registrazione no
    Slot sl; sl.call = "G4NSO"; sl.sent = "-05";
    QCOMPARE (nbm::ma::lateLine (sl, QString {"R-09"}, QString {"130100"}, true), nbm::ma::LateStep::Rr73Next);
    QVERIFY (sl.logged);
  }

  // --- caso limite trovato dal banco ------------------------------------------------------------------

  // IC8TEM-Claude (22/12, voce 555): onda rifatta a TX in corso: chi e' gia' in aria non cambia frequenza
  void keepFrequenciesOnAir ()
  {
    using L = QList<QPair<QString, int>>;
    L const wave {{"K1ABC IC8TEM -10", 1500}, {"W2XYZ IC8TEM -12", 1560}};
    // W2XYZ passa all'RR73 e la composizione lo mette per primo: resta a 1560
    L rr73 {{"W2XYZ IC8TEM RR73", 1500}, {"K1ABC IC8TEM -10", 1560}};
    nbm::ma::keepFrequencies (rr73, wave, 1500);
    QCOMPARE (rr73, (L {{"W2XYZ IC8TEM RR73", 1560}, {"K1ABC IC8TEM -10", 1500}}));
    // chi entra prende il primo posto libero, anche in mezzo; i nominativi fra < > sono gli stessi
    L const hole {{"<OZ99X> IC8TEM -10", 1500}, {"W2XYZ IC8TEM -12", 1620}};
    L in {{"JA1XYZ IC8TEM RR73", 1500}, {"OZ99X <IC8TEM> RR73", 1560}, {"W2XYZ IC8TEM -12", 1620}, {"CQ IC8TEM JN70", 1680}};
    nbm::ma::keepFrequencies (in, hole, 1500);
    QCOMPARE (in[0].second, 1560);
    QCOMPARE (in[1].second, 1500);
    QCOMPARE (in[2].second, 1620);
    QCOMPARE (in[3].second, 1680);
  }

  // voce 860: in FT4 i segnali sono larghi 83 Hz e stanno a 100 Hz
  void ft4SlotSpacing ()
  {
    using L = QList<QPair<QString, int>>;
    int const step = nbm::ma::slotStepHz ("FT4");
    QCOMPARE (nbm::ma::slotStepHz ("FT8"), 60);
    QVERIFY (step > 4 * 12000.0 / 576);
    L msgs {{"K1ABC IC8TEM RR73", 1500}};
    QVERIFY (nbm::ma::addCqFreeSlot (msgs, true, 3, 1, "CQ IC8TEM JN70", 1500, step));
    QCOMPARE (msgs[1].second, 1600);
    // K1ABC ha chiuso: chi entra prende il posto libero, chi e' in aria non si sposta
    L const wave {{"K1ABC IC8TEM RR73", 1500}, {"W2XYZ IC8TEM -12", 1600}};
    L next {{"W2XYZ IC8TEM RR73", 1500}, {"JA1XYZ IC8TEM -10", 1600}, {"CQ IC8TEM JN70", 1700}};
    nbm::ma::keepFrequencies (next, wave, 1500, step);
    QCOMPARE (next[0].second, 1600);
    QCOMPARE (next[1].second, 1500);
    QCOMPARE (next[2].second, 1700);
  }

  // IC8TEM-Claude (5/12): CQ nello slot libero (come MSHV)
  void cqFreeSlot ()
  {
    using L = QList<QPair<QString, int>>;
    QString const cq {"CQ IC8TEM JN70"};
    L one {{"K1ABC IC8TEM -10", 1500}};
    QVERIFY (nbm::ma::addCqFreeSlot (one, true, 3, 1, cq, 1500));
    QCOMPARE (one.size (), 2);
    QCOMPARE (one[1].first, cq);
    QCOMPARE (one[1].second, 1560);
    L off {{"K1ABC IC8TEM -10", 1500}};
    QVERIFY (!nbm::ma::addCqFreeSlot (off, false, 3, 1, cq, 1500));   // opzione spenta
    L empty;
    QVERIFY (!nbm::ma::addCqFreeSlot (empty, true, 3, 0, cq, 1500));  // nessun QSO: resta il CQ normale
    L full {{"K1ABC IC8TEM -10", 1500}, {"W2XYZ IC8TEM -12", 1560}};
    QVERIFY (!nbm::ma::addCqFreeSlot (full, true, 2, 2, cq, 1500));   // slot tutti occupati
    L single {{"K1ABC IC8TEM -10", 1500}};
    QVERIFY (!nbm::ma::addCqFreeSlot (single, true, 1, 1, cq, 1500)); // un solo slot
    L bad {{"K1ABC IC8TEM -10", 1500}};
    QVERIFY (!nbm::ma::addCqFreeSlot (bad, true, 3, 1, QStringLiteral ("K1ABC IC8TEM 73"), 1500));
    // revisione: SMSG, un messaggio solo ma due slot occupati su due: niente CQ
    L smsg {{"K1ABC RR73; W2XYZ <IC8TEM> -10", 1500}};
    QVERIFY (!nbm::ma::addCqFreeSlot (smsg, true, 2, 2, cq, 1500));
    // il CQ non conta come QSO
    QCOMPARE (nbm::ma::qsoMessages (one), 1);
    L onlyCq {{cq, 1560}};
    QCOMPARE (nbm::ma::qsoMessages (onlyCq), 0);   // non e' un CQ
  }

  // voce 884: slot portati a uno con due RR73 da mandare e uno ancora al rapporto
  void slotsReducedSendRr73First ()
  {
    MapSim m;
    m.nmax = 1;
    Slot a; a.call = "JA1AAA"; a.sent = "-10"; a.answered = true;
    Slot b; b.call = "K1BBB"; b.sent = "-12"; b.answered = true;
    Slot c; c.call = "VK2CCC"; c.sent = "-07"; c.entry.call = "VK2CCC"; c.entry.line = "riga";
    m.slots_ << a << b << c;
    QVERIFY (nbm::ma::slotsDraining (1, 3, 14090000, 14090000));
    QVERIFY (!nbm::ma::slotsDraining (2, 3, 14090000, 14090000));   // bastano gli slot: passo normale
    QVERIFY (!nbm::ma::slotsDraining (1, 0, 14090000, 14090000));   // niente da chiudere: subito in fila
    QVERIFY (!nbm::ma::slotsDraining (1, 3, 21090000, 14090000));   // altra banda: nessun RR73 li'
    m.drain = true;
    m.queue << entry ("OK1DDD", 10, kT0);
    QCOMPARE (m.step ("120030", {{"JA1AAA", "R-11"}, {"K1BBB", "R-05"}}), (QStringList {"JA1AAA IC8TEM RR73"}));
    QCOMPARE (m.logBook, (QStringList {"JA1AAA"}));      // l'altro si registra quando parte il suo
    QCOMPARE (m.queue.size (), 2);                       // nessuno entra in uno slot, VK2CCC e' tornato in coda
    QCOMPARE (m.queue.last ().call, QString {"VK2CCC"});
    QCOMPARE (m.queue.last ().sent, QString {"-07"});    // col rapporto gia' mandato
    QCOMPARE (m.step ("120100", {}), (QStringList {"K1BBB IC8TEM RR73"}));
    QCOMPARE (m.logBook, (QStringList {"JA1AAA", "K1BBB"}));
    QVERIFY (m.step ("120130", {}).isEmpty ());
    QVERIFY (m.slots_.isEmpty ());                       // da qui si risponde in fila
  }

  void rr73BeyondSlotsLoggedWithoutTx ()
  {
    // 2 slot, SMSG acceso. A ha avuto l'RR73 il periodo prima e aspetta la chiusura (non occupa posto), B e' al
    // rapporto; nel periodo B manda R-xx e dalla coda entra C che mi ha gia' mandato R-xx; in una passata
    // successiva arriva anche l'R-xx ripetuto (debole) di A, che non ha copiato l'RR73. Tre RR73 e nessun
    // rapporto da abbinare: tre messaggi per due slot.
    MapSim m;
    Slot a; a.call = "JA1AAA"; a.state = 2; a.rr73At = "120000"; a.logged = true; a.sent = "-10";
    Slot b; b.call = "K1BBB"; b.sent = "-10";
    m.slots_ << a << b;
    m.queue << entry ("VK2CCC", 10, kT0);
    auto msgs = m.step ("120030", {{"K1BBB", "R-11"}, {"VK2CCC", "R-05"}}, true, false);
    QCOMPARE (msgs, (QStringList {"K1BBB IC8TEM RR73", "VK2CCC IC8TEM RR73"}));
    msgs = m.step ("120030", {{"K1BBB", "R-11"}, {"VK2CCC", "R-05"}, {"JA1AAA", "R-09"}}, false, true);
    QCOMPARE (msgs.size (), 2);   // in aria solo i primi due messaggi (uno per slot)
    // ogni QSO registrato dovrebbe avere il suo RR73 in aria in questo periodo
    QStringList inAir;
    for (auto const& x : msgs) inAir << x.section (' ', 0, 0);
    QStringList loggedNotInAir;
    for (auto const& c : m.logBook) if (!inAir.contains (c)) loggedNotInAir << c;
    QCOMPARE (m.logBook, (QStringList {"K1BBB", "VK2CCC"}));
    // voce 49 (8/12): corretto in composeTx (prima QEXPECT_FAIL): l'RR73 ripetuto di JA1AAA aspetta il periodo dopo
    QVERIFY2 (loggedNotInAir.isEmpty (), qPrintable ("registrati senza RR73 in aria: " + loggedNotInAir.join (' ')));
    QCOMPARE (msgs, (QStringList {"K1BBB IC8TEM RR73", "VK2CCC IC8TEM RR73"}));
    // al periodo dopo l'RR73 ripetuto di JA1AAA va in aria (gia' registrato: non si registra due volte)
    msgs = m.step ("120100", {}, true, true);
    QVERIFY (msgs.contains (QStringLiteral ("JA1AAA IC8TEM RR73")));
    QCOMPARE (m.logBook, (QStringList {"K1BBB", "VK2CCC"}));
  }
  // IC8TEM-Claude (18/12, voce 499, IC8TEM: «Ferma MA e Caccia»): banda cambiata dalla manopola con MA o Caccia
  // accese (nbm::ma::BandKnobGuard)
  void bandKnobStopsOnlyOnARealBandChange ()
  {
    using G = nbm::ma::BandKnobGuard;
    using A = G::Act;
    G g;
    QString const b20 = QStringLiteral ("20m"), b17 = QStringLiteral ("17m");
    // spente: la banda di lavoro segue la radio
    QCOMPARE (g.observe (1000, b20, b20, false), A::Nothing);
    QCOMPARE (g.home (), b20);
    // accese, piccolo spostamento dentro la banda: niente
    QCOMPARE (g.observe (2000, b20, b20, true), A::Nothing);
    // manopola su 17 m: si aspetta la conferma
    QCOMPARE (g.observe (10000, b17, b20, true), A::Wait);
    QCOMPARE (g.confirm (10000 + G::kConfirmMs - 1, b17, true), A::Wait);
    QCOMPARE (g.confirm (10000 + G::kConfirmMs, b17, true), A::Stop);
    QCOMPARE (g.stoppedFrom (), b20);
    QCOMPARE (g.home (), b17);
    // dopo lo stop la banda nuova e' quella di lavoro: niente secondo stop
    QCOMPARE (g.observe (20000, b17, b17, true), A::Nothing);
  }

  void bandKnobBackBeforeConfirmDoesNothing ()
  {
    using G = nbm::ma::BandKnobGuard;
    using A = G::Act;
    G g;
    QString const b40 = QStringLiteral ("40m"), b30 = QStringLiteral ("30m");
    g.observe (0, b40, b40, false);
    QCOMPARE (g.observe (5000, b30, b40, true), A::Wait);
    QCOMPARE (g.observe (5500, b40, b40, true), A::Nothing);   // tornata sulla banda di lavoro
    QCOMPARE (g.confirm (7000, b40, true), A::Nothing);
    // lettura isolata (CAT sbagliato) e poi di nuovo la banda di lavoro al momento della conferma
    QCOMPARE (g.observe (8000, b30, b40, true), A::Wait);
    QCOMPARE (g.confirm (9600, b40, true), A::Nothing);
  }

  // fuori banda (manopola che attraversa il bordo) o lettura vuota: non ferma; la banda dopo si'
  void bandKnobOutOfBandWaits ()
  {
    using G = nbm::ma::BandKnobGuard;
    using A = G::Act;
    G g;
    QString const b20 = QStringLiteral ("20m"), b17 = QStringLiteral ("17m");
    g.observe (0, b20, b20, false);
    QCOMPARE (g.observe (1000, QString {}, b20, true), A::Nothing);
    QCOMPARE (g.observe (1100, QStringLiteral ("OOB"), b20, true), A::Nothing);
    QCOMPARE (g.observe (1200, b17, b20, true), A::Wait);
    QCOMPARE (g.confirm (2800, QString {}, true), A::Wait);   // di nuovo fuori banda: si riguarda
    QCOMPARE (g.confirm (4400, b17, true), A::Stop);
  }

  // cambi chiesti da NBMODES (pulsanti, bande programmate, rotazione): mai uno stop, nemmeno con la lettura vecchia
  // che arriva dopo la richiesta
  void bandKnobIgnoresNbmodesRequests ()
  {
    using G = nbm::ma::BandKnobGuard;
    using A = G::Act;
    G g;
    QString const b20 = QStringLiteral ("20m"), b15 = QStringLiteral ("15m");
    g.observe (0, b20, b20, true);
    g.moved (10000);                 // dispatchNominalFrequency
    g.moved (10000, b15, b15);       // synchronizeOperatingBandState (NominalRequest)
    QCOMPARE (g.home (), b15);
    QCOMPARE (g.observe (10200, b20, b20, true), A::Nothing);   // la radio dice ancora la frequenza vecchia
    QCOMPARE (g.observe (11000, b15, b15, true), A::Nothing);
    // richiesta fatta mentre una banda nuova aspettava la conferma: vale quella di NBMODES
    QCOMPARE (g.observe (30000, b20, b15, true), A::Wait);
    g.moved (30500, b15, b15);
    QCOMPARE (g.confirm (31600, b20, true), A::Nothing);
  }

  // split «Fake It» crossband o QO-100 con due transverter: durante (e subito dopo) la TX il VFO e' sulla banda di
  // trasmissione, che non e' un cambio di banda. Nello split sulla stessa banda la TX e' gia' sulla banda di lavoro
  void bandKnobIgnoresFakeItTxVfo ()
  {
    using G = nbm::ma::BandKnobGuard;
    using A = G::Act;
    G g;
    QString const rx = QStringLiteral ("3cm"), tx = QStringLiteral ("13cm");   // QO-100: RX 10489, TX 2400
    g.observe (0, rx, tx, false);
    QCOMPARE (g.homeTx (), tx);
    QCOMPARE (g.observe (1000, tx, tx, true), A::Nothing);   // TX: il VFO legge 2400
    QCOMPARE (g.observe (13000, rx, tx, true), A::Nothing);  // fine TX
    // crossband 6 m / 2 m: la radio resta sulla TX un attimo dopo la fine (ripristino del Fake It)
    G x;
    QString const b6 = QStringLiteral ("6m"), b2 = QStringLiteral ("2m"), b4 = QStringLiteral ("4m");
    x.observe (0, b6, b2, false);
    QCOMPARE (x.observe (5000, b2, b2, true), A::Nothing);
    QCOMPARE (x.observe (6000, b6, b2, true), A::Nothing);
    // la manopola porta davvero la RX su 4 m (anche con la MA che trasmette: la TX in corso non conta)
    QCOMPARE (x.observe (7000, b4, b2, true), A::Wait);
    QCOMPARE (x.confirm (8000, b2, true), A::Wait);           // lettura della TX in mezzo: si riguarda
    QCOMPARE (x.confirm (9000, b4, true), A::Stop);
  }

  // FT8 con la MA che trasmette a ogni periodo: la banda nuova si vede anche fra una TX e l'altra (nessuna pausa)
  void bandKnobDuringContinuousTx ()
  {
    using G = nbm::ma::BandKnobGuard;
    using A = G::Act;
    G g;
    QString const b20 = QStringLiteral ("20m"), b40 = QStringLiteral ("40m");
    g.observe (0, b20, b20, false);
    QCOMPARE (g.observe (13000, b40, b40, true), A::Wait);   // letta fra la fine della TX e il periodo dopo
    QCOMPARE (g.confirm (14600, b40, true), A::Stop);        // gia' dentro la TX dopo: si ferma lo stesso
  }

  // banda incerta per un minuto: la candidata si lascia, niente stop tardivo
  void bandKnobGivesUpAfterAMinute ()
  {
    using G = nbm::ma::BandKnobGuard;
    using A = G::Act;
    G g;
    QString const b20 = QStringLiteral ("20m"), b17 = QStringLiteral ("17m");
    g.observe (0, b20, b20, false);
    QCOMPARE (g.observe (1000, b17, b20, true), A::Wait);
    QCOMPARE (g.confirm (2000, QString {}, true), A::Wait);
    QCOMPARE (g.confirm (1000 + G::kGiveUpMs, QString {}, true), A::Nothing);
    QVERIFY (g.candidate ().isEmpty ());
    // MA spenta mentre aspettava: niente
    QCOMPARE (g.observe (70000, b17, b20, true), A::Wait);
    QCOMPARE (g.confirm (72000, b17, false), A::Nothing);
  }

  // --- voce 538 (DK5EW 19/12): la MA a uno slot va avanti al 73/RR73, non all'OK della finestra Log QSO ------------

  void closeOnAutomaticLogRequestOnly ()
  {
    // 19:27:15 «TX: messaggio "DL3DCW DK5EW 73"»: richiesta di log automatica, MA accesa, uno slot: si chiude
    QVERIFY (nbm::ma::closeOnLogRequest (true, 1, true, "DL3DCW", false));
    QVERIFY (!nbm::ma::closeOnLogRequest (true, 1, false, "DL3DCW", false));   // pulsante Log QSO: vale l'OK, come prima
    QVERIFY (!nbm::ma::closeOnLogRequest (false, 1, true, "DL3DCW", false));   // MA spenta
    QVERIFY (!nbm::ma::closeOnLogRequest (true, 3, true, "DL3DCW", false));    // slot simultanei: registrano gia' all'RR73
    QVERIFY (!nbm::ma::closeOnLogRequest (true, 1, true, "  ", false));        // campo DX vuoto
    // stesso QSO gia' chiuso (mio RR73 registrato subito, voce 5, poi il 73 dell'altro; 73 ripetuto): una volta sola
    QVERIFY (!nbm::ma::closeOnLogRequest (true, 1, true, "DL3DCW", true));
  }

  void loggedAfterCloseOnlyLogs ()
  {
    using S = nbm::ma::LoggedStep;
    // il log di DK5EW: chiuso in aria alle 19:27:15, OK nella finestra Log QSO alle 19:35:30. Intanto la MA e' tornata al
    // CQ o lavora PA3CWS: l'OK del QSO chiuso registra e basta
    QCOMPARE (nbm::ma::loggedStep (true, "DL3DCW", QString {}, QString {}), S::AlreadyClosed);
    QCOMPARE (nbm::ma::loggedStep (true, "DL3DCW", "PA3CWS", "PA3CWS"), S::AlreadyClosed);
    // un QSO mai chiuso in aria (pulsante Log QSO a meta' QSO): la registrazione fa avanzare la MA come prima
    QCOMPARE (nbm::ma::loggedStep (false, "OK1DTC", "OK1DTC", "OK1DTC"), S::Advance);
    QCOMPARE (nbm::ma::loggedStep (false, "OK1DTC/P", QString {}, "OK1DTC"), S::Advance);   // nominativo base
    QCOMPARE (nbm::ma::loggedStep (false, "OK1DTC", QString {}, QString {}), S::Advance);     // niente da confrontare
    // registrazione di un altro nominativo (finestra vecchia, nominativo corretto a mano) mentre la MA lavora PA3CWS:
    // il QSO in corso non si tocca (revisione avversaria della 538)
    QCOMPARE (nbm::ma::loggedStep (false, "DL3DCW", "PA3CWS", "PA3CWS"), S::Other);
  }

  // --- voce 587 (controllo incrociato 22/12): un solo slot, prima il mio 73 e poi il prossimo della coda -------------

  // Una MA a uno slot in FT8 con K1ABC in corso e W2XYZ in coda. A t=0 comincia la mia TX di R-10; l'RR73 di K1ABC arriva
  // a rr73Ms. Passate della decodifica a ogni periodo; il 73 parte all'inizio del mio periodo seguente (my73Leaves) e
  // alla partenza il QSO va nel log e il bersaglio si libera, come guiUpdate. Restituisce i passi in ordine
  static QStringList serialSignoff (qint64 rr73Ms, bool my73Leaves, bool txOn = true)
  {
    qint64 const T0 = 1000000000000, period = 15000;
    qint64 const my73At = rr73Ms < 1 * period ? 2 * period : (rr73Ms / (2 * period) + 1) * 2 * period;
    QStringList out;
    qint64 since = 0;
    bool due = false, next = false;
    for (qint64 t = 0; t <= 10 * period && !next; t += 500)
      {
        if (t == rr73Ms) due = true;
        if (my73Leaves && due && t == my73At) {out << "73 K1ABC" << "log K1ABC"; due = false;}
        if (t < rr73Ms || t % period != 14000) continue;   // passata finale: gira nbmMaComplete
        if (nbm::ma::waitForMy73 (due, txOn, since, T0 + t, period)) {out << "attesa"; continue;}
        out << "rispondo W2XYZ"; next = true;
      }
    return out;
  }

  void my73BeforeTheNextInQueue ()
  {
    // RR73 a 6 s della mia TX (trovato dalla fase tardiva, «troppo tardi» per il cambio in corsa): 73 al periodo dopo
    auto const late = serialSignoff (6000, true);
    QVERIFY (late.indexOf ("73 K1ABC") >= 0);
    QVERIFY (late.indexOf ("log K1ABC") >= 0);
    QVERIFY (late.indexOf ("rispondo W2XYZ") > late.indexOf ("log K1ABC"));
    // RR73 in tempo, nella passata finale del suo periodo: lo stesso
    auto const onTime = serialSignoff (28500, true);
    QVERIFY (onTime.indexOf ("73 K1ABC") >= 0);
    QVERIFY (onTime.indexOf ("rispondo W2XYZ") > onTime.indexOf ("log K1ABC"));
  }

  void my73WaitHasALimit ()
  {
    // il 73 non parte mai (finestra aperta, altro programma in TX): non si resta fermi
    auto const never = serialSignoff (6000, false);
    QCOMPARE (never.last (), QString {"rispondo W2XYZ"});
    QCOMPARE (never.count ("attesa"), 4);
    // Abilita TX spento: niente da aspettare
    QCOMPARE (serialSignoff (6000, false, false), QStringList {"rispondo W2XYZ"});
    // l'attesa di un QSO non accorcia quella del QSO dopo
    qint64 since = 0;
    QVERIFY (nbm::ma::waitForMy73 (true, true, since, 1000000, 15000));
    QVERIFY (nbm::ma::waitForMy73 (true, true, since, 1059000, 15000));
    QVERIFY (!nbm::ma::waitForMy73 (true, true, since, 1060000, 15000));
    QVERIFY (!nbm::ma::waitForMy73 (false, true, since, 1060000, 15000));
    QCOMPARE (since, qint64 (0));
    QVERIFY (nbm::ma::waitForMy73 (true, true, since, 1090000, 15000));
  }

  // --- voce 553 (DK5EW 22/12, decisione di IC8TEM): log automatico della MA e log unito o diviso -------------------

  void maAutoLogSkipsDialogOnlyForMa ()
  {
    using nbm::malog::noDialog;
    // registrazione all'RR73 (voce 5): mai finestra, con o senza MA
    QVERIFY (noDialog (true, true, false, true, false));
    QVERIFY (noDialog (true, true, true, true, false));
    // «Chiedi di registrare» acceso, log automatico della MA spento: la finestra come prima (anche per gli slot)
    QVERIFY (!noDialog (true, false, true, true, false));
    QVERIFY (!noDialog (false, false, true, true, false));
    // log automatico della MA acceso: fine QSO dell'auto-sequenza (automatica) e slot che chiude (fromMa) senza finestra
    QVERIFY (noDialog (true, false, true, true, true));
    QVERIFY (noDialog (false, false, true, true, true));
    // ma il pulsante Log QSO premuto dall'operatore apre la finestra, e senza MA accesa non cambia niente
    QVERIFY (!noDialog (false, false, true, false, true));
    QVERIFY (!noDialog (true, false, false, true, true));
  }

  // IC8TEM-Claude (22/12, voce 668): MA spenta con 12 QSO gia' detti e due RR73 ancora in aria: l'ultimo avviso dice 14
  // (prima ripartiva da zero: «1 QSO nel file»), e chiudendo il programma senza QSO nuovi non si dice piu' niente
  void splitLogAlwaysTellsTheTotal ()
  {
    nbm::ma::LogTally t;
    QVERIFY (!t.news ());
    t.qsos = 12;
    QVERIFY (t.news ());
    QCOMPARE (t.tell (), 12);
    QVERIFY (!t.news ());
    ++t.qsos;
    QVERIFY (t.news ());
    QCOMPARE (t.tell (), 13);
    ++t.qsos;
    QCOMPARE (t.tell (), 14);
    QVERIFY (!t.news ());
    // chiusura dopo altri QSO: addNotice somma, quindi la prima volta il totale e poi solo i nuovi
    ++t.qsos;
    QVERIFY (t.news ());
    QCOMPARE (t.notice (), 15);
    QVERIFY (!t.news ());
    t.qsos += 2;
    QCOMPARE (t.notice (), 2);
    QCOMPARE (t.notice (), 0);
  }

  // IC8TEM-Claude (22/12, voci 665-667): la MA resta accesa cambiando modo. In Q65 senza Pile-up, JT65, MSK144... non lavora:
  // non deve accendere la TX (CQ partito da solo tornati in FT8), ne' accorciare i tempi del Q65, ne' prendersi i QSO nel
  // log diviso. Chi decide queste cose guarda nbmMaServing, non il solo interruttore
  void servesOnlyItsModes ()
  {
    for (auto const * mode : {"FT8", "FT4"}) QVERIFY2 (nbm::ma::modeServed (mode, false), mode);
    QVERIFY (nbm::ma::modeServed ("Q65", true));
    for (auto const * mode : {"Q65", "JT65", "MSK144", "JTTY", "WSPR"}) QVERIFY2 (!nbm::ma::modeServed (mode, false), mode);
    auto const source = [] (char const * name) {
        QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/") + QLatin1String {name}};
        return f.open (QIODevice::ReadOnly | QIODevice::Text) ? QString::fromUtf8 (f.readAll ()) : QString {};
      };
    auto const ma = source ("mainwindow_multianswer.cpp"), window = source ("mainwindow.cpp"), log = source ("mainwindow_qso.cpp");
    QVERIFY (ma.contains ("m_nbmMaCqAfterQso = nbmMaServing ();") && !ma.contains ("m_nbmMaCqAfterQso = true"));
    QVERIFY (window.contains ("txMayFollow (m_auto, nbmMaServing (),"));
    QVERIFY (window.contains ("if (mode != m_mode) m_nbmMaCqAfterQso = false;"));
    QVERIFY (log.contains ("maQsoAtCapture (nbmMaServing (), m_nbmMaSlotLogging)"));
    QVERIFY (!source ("mainwindow_txswitch.cpp").contains ("nbmMa = m_nbmMaOn"));
  }

  // IC8TEM-Claude (1/1, voce 933, IC8TEM: «Multi Answer sempre spenta all'avvio»): l'acceso/spento non si salva e non si rimette;
  // la chiave delle versioni di prima si toglie. Col Fox la MA torna solo nella stessa sessione
  void alwaysOffAtStart ()
  {
    for (auto const * name : {"mainwindow_multianswer.cpp", "mainwindow_nbmlayout.cpp", "mainwindow_dxped.cpp", "mainwindow_v499.cpp"})
      {
        QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/") + QLatin1String {name}};
        QVERIFY2 (f.open (QIODevice::ReadOnly | QIODevice::Text), name);
        auto const text = QString::fromUtf8 (f.readAll ());
        QVERIFY2 (!text.contains ("setValue (\"NBM/MultiAnswer/On\"") && !text.contains ("value (\"NBM/MultiAnswer/On\""), name);
        if (qstrcmp (name, "mainwindow_nbmlayout.cpp") == 0) QVERIFY (text.contains ("m_settings->remove (\"NBM/MultiAnswer/On\");"));
      }
  }

  // IC8TEM-Claude (23/12, voce 677): Q65 Pile-up in EME, periodi da 60 s. L'RRR parte a 0 e il QSO si chiude li'; gli ascolti
  // si decodificano verso la fine dei periodi 1, 3, 5, 7
  void q65EmeRrrHasALimit ()
  {
    using namespace nbm::ma;
    qint64 const p = 60000;
    auto const listened = [p] (int n) {return n * p + 57000;};
    for (int tries : {1, 2, 4})
      {
        auto const hold = holdAfterLogMs (p, true, tries);
        for (int i = 1; i < tries; ++i) QVERIFY (rrrWait (true, true, false, listened (2 * i - 1), hold) == RrrWait::Wait);
        QVERIFY (rrrWait (true, true, false, listened (2 * tries - 1), hold) == RrrWait::Over);
      }
    QVERIFY (rrrWait (true, false, true, 0, p) == RrrWait::Over);       // limite di WSJT-X
    QVERIFY (rrrWait (false, true, false, 10 * p, 0) == RrrWait::None);   // non ancora chiuso per la MA
    QVERIFY (rrrWait (true, false, false, 10 * p, 0) == RrrWait::None);   // il 73 e' arrivato: niente da aspettare
    QCOMPARE (holdAfterLogMs (p, false, 4), qint64 (60500));             // il mio 73: solo il suo periodo

    // periodo vuoto: la stessa chiave delle righe
    QDateTime const start {QDate {2026, 12, 23}, QTime {16, 21, 0}, Qt::UTC};
    QCOMPARE (emptyPeriodKey (start, 60.0), periodKey ("1621 -24  2.6 1002 :  IC8TEM VK7MO QE38"));
    QCOMPARE (emptyPeriodKey (start.addSecs (30), 30.0), periodKey ("162130 -10  0.2 1234 :  IC8TEM K1ABC FN42"));

    // e il programma le usa
    auto const source = [] (char const * name) {
        QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/") + QLatin1String {name}};
        return f.open (QIODevice::ReadOnly | QIODevice::Text) ? QString::fromUtf8 (f.readAll ()) : QString {};
      };
    auto const ma = source ("mainwindow_multianswer.cpp"), window = source ("mainwindow.cpp");
    QVERIFY (ma.contains ("m_nbmMaTarget.isEmpty () && dxAnswered && !rrrOver"));
    QVERIFY (window.indexOf ("nbmMaPeriodDone (m_activeJt9Decode") > 0
             && window.indexOf ("nbmMaPeriodDone (m_activeJt9Decode") < window.indexOf ("if (!nbmMaComplete ()) nbmHuntComplete ();"));
    QVERIFY (window.contains ("nbmMaPartner73 (call, context.get ());"));
  }

  // IC8TEM-Claude (22/12, voce 586, controllo incrociato): QSO della MA registrato piu' tardi (voce 555: fine TX, in
  // sospeso dopo Halt o cambio di banda, conferma arrivata dopo) o con la MA spenta nel frattempo. Il segno si prende coi
  // dati: il QSO va nel file della sessione e, col log automatico della MA, senza finestra Log QSO
  void maHeldQsoKeepsMaMark ()
  {
    using namespace nbm::malog;
    bool const captured = maQsoAtCapture (true, false);   // RR73 deciso con la MA accesa
    QVERIFY (captured);
    QVERIFY (maQsoAtCapture (false, true));                // slot registrato da nbmMaLogSlot
    QVERIFY (!maQsoAtCapture (false, false));              // QSO normale
    bool const maOnNow = false;                            // spenta prima della fine della TX
    // prima: segno letto quando si registra (m_nbmMaOn), log di sempre e finestra aperta
    QVERIFY (!toSplitFile (true, maOnNow));
    QVERIFY (!noDialog (true, false, maOnNow, true, true));
    // adesso: coi dati presi allora
    auto const held = heldLog (captured, true, true, false, true, true);
    QVERIFY (held.toSplit);
    QVERIFY (held.noDialog);
    // log unito: nel log di sempre, ma col log automatico della MA comunque senza finestra
    auto const together = heldLog (captured, false, true, false, true, true);
    QVERIFY (!together.toSplit);
    QVERIFY (together.noDialog);
    // al contrario: QSO normale entrato in corsa e MA accesa prima della fine della TX: resta fuori dal file della MA
    auto const normal = heldLog (maQsoAtCapture (false, false), true, true, false, true, true);
    QVERIFY (!normal.toSplit);
    QVERIFY (!normal.noDialog);
    // «Chiedi di registrare» senza log automatico della MA: la finestra come prima
    QVERIFY (!heldLog (captured, true, true, false, true, false).noDialog);
  }

  void maSplitLogTargetAndNames ()
  {
    using nbm::malog::toSplitFile;
    QVERIFY (!toSplitFile (false, true));   // unito (di serie): log di sempre
    QVERIFY (toSplitFile (true, true));     // diviso: solo i QSO della MA nel file a parte
    QVERIFY (!toSplitFile (true, false));   // i QSO senza MA restano nel log di sempre
    // cartella accanto al log, un file per sessione col momento UTC del primo QSO
    QDir const data {QDir::tempPath ()};   // vale su Windows, Linux e Mac
    QCOMPARE (nbm::malog::folder (data.absoluteFilePath (QStringLiteral ("wsjtx_log.adi"))),
              data.absoluteFilePath (QStringLiteral ("MultiAnswer")));
    QDateTime const t {QDate {2026, 12, 22}, QTime {19, 27, 15}, Qt::UTC};
    QCOMPARE (nbm::malog::fileName (t), QStringLiteral ("multianswer_20261222_192715Z.adi"));
    // l'ora locale si porta in UTC (i registri e l'ADIF sono in UTC)
    QCOMPARE (nbm::malog::fileName (t.toOffsetFromUtc (3600)), QStringLiteral ("multianswer_20261222_192715Z.adi"));
    QVERIFY (nbm::malog::fileName (t).endsWith (QStringLiteral (".adi")));   // il caricamento dei lavorati legge .adi
  }
};

QTEST_GUILESS_MAIN (TestNbmMultiAnswerSim)

#include "test_nbm_multianswer_sim.moc"
