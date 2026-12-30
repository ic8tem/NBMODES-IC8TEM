// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 5 + V11): registrazione del QSO quando parte il mio RR73 e guardia contro il doppio
// log (stesso nominativo, banda e modo entro 10 minuti una volta sola; il pulsante Log QSO registra sempre).
// Decisioni pure di widgets/NbmLogGuard.hpp, usate da MainWindow::guiUpdate, scheduleLogQso e acceptQSO.
// In fondo un piccolo simulatore rifa' la sequenza di un QSO (parte il mio RR73, arriva il 73 dell'altro) e
// conta le registrazioni.
#include <QTest>
#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QFile>
#include <QHash>
#include <QStringList>
#include <QTemporaryDir>
#include <QTime>

#include "widgets/NbmLogGuard.hpp"
#include "logbook/NbmLogTail.hpp"

using namespace nbm::logguard;

namespace
{
  qint64 const t0 = 1765238400000LL;   // ora qualunque
  qint64 const minute = 60000;

  QStringList parts (QString const& msg) {return msg.split (' ', Qt::SkipEmptyParts);}

  EndOfQso ordinaryEnd (bool rr73)
  {
    EndOfQso s;
    s.endMessage = true;
    s.rr73 = rr73;
    return s;
  }

  // simulatore minimo: le registrazioni automatiche e a mano passano dalla guardia come in scheduleLogQso, quelle
  // accettate sono segnate come in acceptQSO
  struct Logbook
  {
    QHash<QString, qint64> guard;
    int written {0};
    bool request (bool automatic, QString const& call, QString const& band, QString const& mode, qint64 now)
    {
      if (!allowLog (guard, automatic, call, band, mode, now)) return false;
      ++written;
      noteLogged (guard, call, band, mode, now);
      return true;
    }
  };

  // IC8TEM-Claude (22/12, voce 512, IC8TEM: «QSO doppio dopo un riavvio»): «adesso» delle prove della coda del log,
  // 22/12/2026 08:30:00 UTC, e un record come lo scrive logbook/AdifQso.cpp (campi minuscoli, <eor> in fondo)
  qint64 const tailNow = QDateTime {QDate {2026, 12, 22}, QTime {8, 30, 0}, Qt::UTC}.toMSecsSinceEpoch ();

  QByteArray adifField (QByteArray const& name, QByteArray const& value)
  {
    return '<' + name + ':' + QByteArray::number (value.size ()) + '>' + value + ' ';
  }

  QByteArray nbmRecord (QByteArray const& call, QByteArray const& timeOff, QByteArray const& mode = "FT8",
                        QByteArray const& submode = {}, QByteArray const& band = "20m",
                        QByteArray const& freq = "14.074000")
  {
    QByteArray r = adifField ("call", call) + adifField ("gridsquare", "JN61") + adifField ("mode", mode);
    if (!submode.isEmpty ()) r += adifField ("submode", submode);
    r += adifField ("rst_sent", "-10") + adifField ("rst_rcvd", "-12") + adifField ("qso_date", "20261222")
      + adifField ("time_on", "081500") + adifField ("qso_date_off", "20261222") + adifField ("time_off", timeOff)
      + adifField ("band", band) + adifField ("freq", freq) + adifField ("station_callsign", "IC8TEM")
      + "<eor>\n";
    return r;
  }

  QByteArray const adifHeader = "ADIF Export\n<adif_ver:5>3.1.1\n<programid:15>NBMODES-IC8TEM\n<eoh>\n";
}

class TestNbmLogGuard : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  // V11: stesso nominativo, banda e modo entro 10 minuti -> una volta sola
  void two_finals_in_a_row ()   // voce 843
  {
    auto const w = [] (char const * m) {return QString::fromLatin1 (m).split (' ');};
    QVERIFY (otherPartner (w ("JA2ORW IC8TEM RR73"), w ("JH1HEJ IC8TEM RR73")));
    QVERIFY (!otherPartner (w ("JA2ORW IC8TEM RR73"), w ("JA2ORW IC8TEM RR73")));
    QVERIFY (!otherPartner (w ("<JA2ORW/P> IC8TEM RR73"), w ("JA2ORW IC8TEM 73")));
    QVERIFY (!otherPartner (w ("TNX 73 GL"), w ("JH1HEJ IC8TEM RR73")));
    QVERIFY (!otherPartner (w ("73"), w ("JH1HEJ IC8TEM RR73")));
  }

  void sameQsoWithinTenMinutesLogsOnce ()
  {
    QHash<QString, qint64> g;
    noteLogged (g, "IK0ABC", "20m", "FT8", t0);
    QVERIFY (recentlyLogged (g, "IK0ABC", "20m", "FT8", t0 + 30000));
    QVERIFY (!allowLog (g, true, "IK0ABC", "20m", "FT8", t0 + 9 * minute));
    QVERIFY (recentlyLogged (g, "ik0abc ", "20M", "ft8", t0 + minute));   // maiuscole/spazi non contano
  }

  void otherBandOrModeIsANewQso ()
  {
    QHash<QString, qint64> g;
    noteLogged (g, "IK0ABC", "20m", "FT8", t0);
    QVERIFY (allowLog (g, true, "IK0ABC", "40m", "FT8", t0 + minute));
    QVERIFY (allowLog (g, true, "IK0ABC", "20m", "FT4", t0 + minute));
    QVERIFY (allowLog (g, true, "IK0XYZ", "20m", "FT8", t0 + minute));
  }

  void afterTenMinutesLogsAgain ()
  {
    QHash<QString, qint64> g;
    noteLogged (g, "IK0ABC", "20m", "FT8", t0);
    QVERIFY (!allowLog (g, true, "IK0ABC", "20m", "FT8", t0 + kWindowMs - 1));
    QVERIFY (allowLog (g, true, "IK0ABC", "20m", "FT8", t0 + kWindowMs));
    // le voci scadute si tolgono alla registrazione seguente
    noteLogged (g, "IK0XYZ", "20m", "FT8", t0 + 11 * minute);
    QCOMPARE (g.size (), 1);
  }

  void manualButtonAlwaysLogs ()
  {
    QHash<QString, qint64> g;
    noteLogged (g, "IK0ABC", "20m", "FT8", t0);
    QVERIFY (allowLog (g, false, "IK0ABC", "20m", "FT8", t0 + minute));
  }

  void portableCountsAsSameCall ()
  {
    QHash<QString, qint64> g;
    noteLogged (g, "IK0ABC/P", "6m", "MSK144", t0);
    QVERIFY (recentlyLogged (g, "IK0ABC", "6m", "MSK144", t0 + minute));
  }

  void emptyCallIsNeverAGuardHit ()
  {
    QHash<QString, qint64> g;
    noteLogged (g, "", "20m", "FT8", t0);
    QVERIFY (g.isEmpty ());
    QVERIFY (allowLog (g, true, "", "20m", "FT8", t0));
  }

  // voce 5: il mio RR73 che parte registra subito, senza finestra, anche con le opzioni di log spente
  void myRr73LogsImmediately ()
  {
    QVERIFY (carriesRr73 (parts ("IK0ABC IC8TEM RR73")));
    QVERIFY (!carriesRr73 (parts ("IK0ABC IC8TEM 73")));
    QVERIFY (!carriesRr73 (parts ("IK0ABC IC8TEM RRR")));
    QCOMPARE (endLog (ordinaryEnd (true)), EndLog::AutoAtRr73);
    auto s = ordinaryEnd (true);
    s.loggingEnabled = true;
    QCOMPARE (endLog (s), EndLog::AutoAtRr73);
  }

  // 73 semplice o RRR: resta il comportamento di WSJT-X
  void plain73KeepsUpstreamRules ()
  {
    auto s = ordinaryEnd (false);
    QCOMPARE (endLog (s), EndLog::CeaseTx);
    s.loggingEnabled = true;
    QCOMPARE (endLog (s), EndLog::Upstream);
  }

  void exclusions ()
  {
    EndOfQso none;
    QCOMPARE (endLog (none), EndLog::NotEnd);
    auto s = ordinaryEnd (true);
    s.maDriving = true;
    QCOMPARE (endLog (s), EndLog::MaHandles);        // MA a slot: registra nbmMaLogSlot
    s = ordinaryEnd (true);
    s.tune = true;
    QCOMPARE (endLog (s), EndLog::CeaseTx);
    s = ordinaryEnd (true);
    s.calling = true;
    QCOMPARE (endLog (s), EndLog::CeaseTx);
    s = ordinaryEnd (true);
    s.ownLogPath = true;                              // Fox/Hound/NCCC Sprint: come prima
    QCOMPARE (endLog (s), EndLog::CeaseTx);
    s.loggingEnabled = true;
    QCOMPARE (endLog (s), EndLog::Upstream);
    s = ordinaryEnd (true);
    s.hasDxCall = false;                              // RR73 scritto a mano senza DX
    QCOMPARE (endLog (s), EndLog::CeaseTx);
  }

  // sequenza completa: parte il mio RR73 (log), arriva il 73 dell'altro (log automatico chiesto di nuovo,
  // bloccato), ripeto l'RR73 (bloccato), il pulsante Log QSO registra comunque; 11 minuti dopo nuovo QSO
  void simulatedQsoLogsOnce ()
  {
    Logbook lb;
    QCOMPARE (endLog (ordinaryEnd (carriesRr73 (parts ("IK0ABC IC8TEM RR73")))), EndLog::AutoAtRr73);
    QVERIFY (lb.request (true, "IK0ABC", "20m", "FT8", t0));               // parte il mio RR73
    QVERIFY (!lb.request (true, "IK0ABC", "20m", "FT8", t0 + 15000));      // il suo 73
    QVERIFY (!lb.request (true, "IK0ABC", "20m", "FT8", t0 + 30000));      // RR73 ripetuto
    QCOMPARE (lb.written, 1);
    QVERIFY (lb.request (false, "IK0ABC", "20m", "FT8", t0 + 45000));      // pulsante Log QSO
    QCOMPARE (lb.written, 2);
    QVERIFY (lb.request (true, "IK0ABC", "40m", "FT8", t0 + 2 * minute));  // altra banda
    QVERIFY (!lb.request (true, "IK0ABC", "20m", "FT8", t0 + 10 * minute)); // 10 min dal pulsante
    QVERIFY (lb.request (true, "IK0ABC", "20m", "FT8", t0 + 11 * minute));
    QCOMPARE (lb.written, 4);
  }

  // IC8TEM-Claude (18/12, voce 497, IC8TEM: «Lo registra e avvisa»): QSO doppio entro 10 minuti, chiesto prima di
  // noteLogged; il QSO si registra lo stesso (qui si conta solo l'avviso)
  void duplicateWarnsButLogs ()
  {
    QHash<QString, qint64> g;
    qint64 const t0 = 1000000000;
    qint64 const minute = 60000;
    QCOMPARE (duplicateAgeMs (g, "IK0ABC", "20m", "FT8", t0), qint64 (-1));   // primo QSO: niente
    noteLogged (g, "IK0ABC", "20m", "FT8", t0);
    QCOMPARE (duplicateAgeMs (g, "IK0ABC/P", "20m", "ft8", t0 + 3 * minute), qint64 (3 * minute));   // stesso base
    QCOMPARE (duplicateAgeMs (g, "IK0ABC", "40m", "FT8", t0 + minute), qint64 (-1));    // altra banda
    QCOMPARE (duplicateAgeMs (g, "IK0ABC", "20m", "FT4", t0 + minute), qint64 (-1));    // altro modo
    QCOMPARE (duplicateAgeMs (g, "IK0ABD", "20m", "FT8", t0 + minute), qint64 (-1));    // altra stazione
    QCOMPARE (duplicateAgeMs (g, "IK0ABC", "20m", "FT8", t0 + 10 * minute), qint64 (-1));   // oltre 10 minuti
    QCOMPARE (duplicateAgeMs (g, "", "20m", "FT8", t0), qint64 (-1));
  }

  // Voce 589: lo stesso QSO chiesto due volte prima che il primo sia scritto nel log (recentlyLogged non lo vede ancora)
  void sameQsoStillInTheQueue ()
  {
    qint64 const t0 = 3000000000, minute = 60000;
    auto const a = key ("IK0ABC", "20m", "FT8");
    QVERIFY (allowLog ({}, true, "IK0ABC", "20m", "FT8", t0));   // la guardia dei 10 minuti da sola lo lascia passare
    QVERIFY (sameQso (a, t0, key ("IK0ABC/P", "20M", "ft8"), t0 + 15000));
    QVERIFY (sameQso (a, t0 + 15000, a, t0));
    QVERIFY (!sameQso (a, t0, key ("IK0ABC", "40m", "FT8"), t0));
    QVERIFY (!sameQso (a, t0, key ("IK0ABC", "20m", "FT4"), t0));
    QVERIFY (!sameQso (a, t0, key ("IK0ABD", "20m", "FT8"), t0));
    QVERIFY (!sameQso (a, t0, a, t0 + 10 * minute));   // rilavorato dopo, con la finestra del primo ancora aperta
  }

  // Multi Answer a slot: tre stazioni registrate nello stesso periodo non sono doppi fra loro; solo un secondo log della
  // stessa stazione lo e'. L'avviso non crea registrazioni: si contano quelle fatte
  void multiAnswerSlotsNoFalseDuplicates ()
  {
    QHash<QString, qint64> g;
    qint64 const t0 = 2000000000;
    int written = 0, warned = 0;
    auto log = [&] (QString const& call, qint64 t) {
      if (duplicateAgeMs (g, call, "20m", "FT8", t) >= 0) ++warned;
      noteLogged (g, call, "20m", "FT8", t);
      ++written;
    };
    log ("JF4GRK", t0);
    log ("IQ4JO", t0 + 200);
    log ("<PA1HD/P>", t0 + 400);
    QCOMPARE (warned, 0);
    log ("IQ4JO", t0 + 4 * 60000);   // IQ4JO richiama e si rifa' il QSO
    QCOMPARE (warned, 1);
    QCOMPARE (written, 4);
  }

  // IC8TEM-Claude (22/12, voce 512, IC8TEM: «QSO doppio dopo un riavvio»): QSO recenti dalla coda del log ADIF

  // la coda comincia a meta' di un record: quel pezzo si scarta, i record interi dopo si leggono
  void tailCutInsideRecordIsSkipped ()
  {
    QByteArray const full = adifHeader + nbmRecord ("IK0AAA", "082500") + nbmRecord ("IK0BBB", "082600");
    int const cut = full.indexOf ("IK0AAA") + 2;          // dentro il nominativo del primo record
    auto const r = nbm::logtail::recentQsos (full.mid (cut), false, tailNow, kWindowMs);
    QCOMPARE (r.size (), 1);
    QCOMPARE (r.at (0).call, QString {"IK0BBB"});
    // senza nemmeno un <eor> non c'e' un record intero
    QVERIFY (nbm::logtail::recentQsos (nbmRecord ("IK0AAA", "082500").left (40), false, tailNow, kWindowMs).isEmpty ());
    // dall'inizio del file: intestazione saltata, tutti e due
    QCOMPARE (nbm::logtail::recentQsos (full, true, tailNow, kWindowMs).size (), 2);
  }

  // 5 minuti fa si', 11 minuti fa no; campi del record letti
  void onlyLastTenMinutes ()
  {
    QByteArray const log = adifHeader + nbmRecord ("IK0OLD", "081900") + nbmRecord ("IK0NEW", "082500");
    auto const r = nbm::logtail::recentQsos (log, true, tailNow, kWindowMs);
    QCOMPARE (r.size (), 1);
    QCOMPARE (r.at (0).call, QString {"IK0NEW"});
    QCOMPARE (r.at (0).band, QString {"20m"});
    QCOMPARE (r.at (0).mode, QString {"FT8"});
    QCOMPARE (r.at (0).freqMHz, 14.074);
    QCOMPARE (r.at (0).atMs, tailNow - 5 * minute);
    // esattamente 10 minuti fa: fuori (la guardia vale meno di 10 minuti)
    QVERIFY (nbm::logtail::recentQsos (adifHeader + nbmRecord ("IK0EDGE", "082000"), true, tailNow, kWindowMs).isEmpty ());
  }

  // FT4 e' MODE MFSK e SUBMODE FT4: conta il SUBMODE, come nbm::qsoKey
  void ft4UsesSubmode ()
  {
    auto const r = nbm::logtail::recentQsos (adifHeader + nbmRecord ("IK0FT4", "082800", "MFSK", "FT4", "2m", "144.174000"),
                                             true, tailNow, kWindowMs);
    QCOMPARE (r.size (), 1);
    QCOMPARE (r.at (0).mode, QString {"FT4"});
    QCOMPARE (r.at (0).band, QString {"2m"});
    QCOMPARE (r.at (0).freqMHz, 144.174);
  }

  // log di un altro programma: campi MAIUSCOLI con tipo, <EOR> maiuscolo, CRLF, TIME_OFF a 4 cifre
  void foreignAdifUppercaseTypedCrlf ()
  {
    QByteArray const log = "Generated by XYZ\r\n<ADIF_VER:5>3.1.0\r\n<EOH>\r\n"
      "<CALL:6:S>DL5EAG <MODE:3:S>FT8 <QSO_DATE:8:D>20261222 <TIME_ON:6:T>082400\r\n"
      "<QSO_DATE_OFF:8:D>20261222 <TIME_OFF:4:T>0825 <BAND:3>40M <FREQ:8:N>7.074000\r\n<EOR>\r\n";
    auto const r = nbm::logtail::recentQsos (log, true, tailNow, kWindowMs);
    QCOMPARE (r.size (), 1);
    QCOMPARE (r.at (0).call, QString {"DL5EAG"});
    QCOMPARE (r.at (0).band, QString {"40M"});
    QCOMPARE (r.at (0).mode, QString {"FT8"});
    QCOMPARE (r.at (0).freqMHz, 7.074);
    QCOMPARE (r.at (0).atMs, tailNow - 5 * minute);     // 08:25 a 4 cifre
    // la stessa coda tagliata dopo l'intestazione: CRLF e maiuscole anche senza fromStart
    QByteArray const two = log + log;
    QCOMPARE (nbm::logtail::recentQsos (two.mid (two.indexOf ("<CALL") + 3), false, tailNow, kWindowMs).size (), 1);
  }

  // senza qso_date_off/time_off si usa qso_date + time_on; senza date valide il record si scarta
  void withoutDateOffUsesTimeOn ()
  {
    QByteArray const log = adifField ("call", "IK0ON") + adifField ("mode", "FT8") + adifField ("qso_date", "20261222")
      + adifField ("time_on", "0827") + adifField ("band", "20m") + "<eor>\n"
      + adifField ("call", "IK0NODATE") + adifField ("mode", "FT8") + adifField ("time_on", "082700") + "<eor>\n"
      + adifField ("call", "IK0BAD") + adifField ("mode", "FT8") + adifField ("qso_date", "20261322")
      + adifField ("time_on", "082700") + "<eor>\n"
      + adifField ("call", "") + adifField ("mode", "FT8") + adifField ("qso_date", "20261222")
      + adifField ("time_on", "082700") + "<eor>\n";
    auto const r = nbm::logtail::recentQsos (log, true, tailNow, kWindowMs);   // file senza intestazione
    QCOMPARE (r.size (), 1);
    QCOMPARE (r.at (0).call, QString {"IK0ON"});
    QCOMPARE (r.at (0).atMs, tailNow - 3 * minute);
  }

  // ora nel futuro: oltre 2 minuti scartata, entro 2 minuti messa a «adesso»
  void futureTimeClamped ()
  {
    QByteArray const log = adifHeader + nbmRecord ("IK0FAR", "083300") + nbmRecord ("IK0NEAR", "083130");
    auto const r = nbm::logtail::recentQsos (log, true, tailNow, kWindowMs);
    QCOMPARE (r.size (), 1);
    QCOMPARE (r.at (0).call, QString {"IK0NEAR"});
    QCOMPARE (r.at (0).atMs, tailNow);
  }

  // un record in fondo senza <eor> (scrittura interrotta) non conta
  void unfinishedLastRecordIgnored ()
  {
    QByteArray const rec = nbmRecord ("IK0HALF", "082800");
    QByteArray const log = adifHeader + nbmRecord ("IK0FULL", "082700") + rec.left (rec.size () - 8);
    auto const r = nbm::logtail::recentQsos (log, true, tailNow, kWindowMs);
    QCOMPARE (r.size (), 1);
    QCOMPARE (r.at (0).call, QString {"IK0FULL"});
  }

  // readTail: file grande -> solo la fine e fromStart falso; file piccolo -> tutto e fromStart vero; assente -> vuoto
  void readTailReadsOnlyTheEnd ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QString const big = dir.filePath ("big.adi");
    QByteArray content = adifHeader;
    for (int i = 0; i < 200; ++i) content += nbmRecord ("IK0OLD", "070000");
    content += nbmRecord ("IK0LAST", "082900");
    {
      QFile f {big};
      QVERIFY (f.open (QIODevice::WriteOnly));
      QCOMPARE (f.write (content), qint64 (content.size ()));
    }
    bool fromStart = true;
    auto const tail = nbm::logtail::readTail (big, 1000, &fromStart);
    QVERIFY (!fromStart);
    QCOMPARE (tail.size (), 1000);
    QCOMPARE (tail, content.right (1000));
    auto const r = nbm::logtail::recentQsos (tail, fromStart, tailNow, kWindowMs);
    QCOMPARE (r.size (), 1);
    QCOMPARE (r.at (0).call, QString {"IK0LAST"});

    QString const small = dir.filePath ("small.adi");
    QByteArray const smallContent = adifHeader + nbmRecord ("IK0ONE", "082900");
    {
      QFile f {small};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write (smallContent);
    }
    fromStart = false;
    QCOMPARE (nbm::logtail::readTail (small, nbm::logtail::kTailBytes, &fromStart), smallContent);
    QVERIFY (fromStart);

    fromStart = true;
    QVERIFY (nbm::logtail::readTail (dir.filePath ("manca.adi"), nbm::logtail::kTailBytes, &fromStart).isEmpty ());
    QVERIFY (!fromStart);
    QVERIFY (nbm::logtail::readTail (dir.filePath ("manca.adi"), nbm::logtail::kTailBytes, nullptr).isEmpty ());
  }

  // dopo il riavvio: la guardia si riempie dalla coda del log; lo stesso nominativo/banda/modo e' bloccato, un altro
  // modo (o un'altra stazione) no; dopo i 10 minuti dal QSO vero si registra di nuovo
  void guardRefilledAfterRestart ()
  {
    QByteArray const log = adifHeader + nbmRecord ("IK0ABC/P", "082600", "MFSK", "FT4", "20m")
      + nbmRecord ("IK0XYZ", "081000");                  // 20 minuti fa: non entra
    QHash<QString, qint64> guard;
    for (auto const& q : nbm::logtail::recentQsos (log, true, tailNow, kWindowMs))
      guard.insert (key (q.call, q.band, q.mode), q.atMs);
    QCOMPARE (guard.size (), 1);
    QVERIFY (!allowLog (guard, true, "IK0ABC", "20m", "FT4", tailNow + minute));   // l'RR73 ripetuto dopo il riavvio
    QVERIFY (allowLog (guard, true, "IK0ABC", "20m", "FT8", tailNow + minute));    // altro modo
    QVERIFY (allowLog (guard, true, "IK0ABC", "40m", "FT4", tailNow + minute));    // altra banda
    QVERIFY (allowLog (guard, true, "IK0XYZ", "20m", "FT8", tailNow + minute));    // QSO vecchio
    QVERIFY (allowLog (guard, false, "IK0ABC", "20m", "FT4", tailNow + minute));   // il pulsante Log QSO sempre
    QVERIFY (allowLog (guard, true, "IK0ABC", "20m", "FT4", tailNow + 6 * minute)); // 10 minuti dal QSO (08:26)
    // la stessa cosa con noteLogged (che toglie anche le voci scadute)
    QHash<QString, qint64> g2;
    for (auto const& q : nbm::logtail::recentQsos (log, true, tailNow, kWindowMs))
      noteLogged (g2, q.call, q.band, q.mode, q.atMs);
    QCOMPARE (duplicateAgeMs (g2, "IK0ABC", "20m", "FT4", tailNow), qint64 (4 * minute));
  }

  // voce 512: riempimento della guardia dei 10 minuti (dalla voce 624 vale anche per la Multi Answer) come lo fa
  // MainWindow all'avvio: solo la mia
  // stazione, banda dalla frequenza, vince l'ora piu' recente fra il log e il file della Multi Answer
  void seedGuardsFromTail ()
  {
    QByteArray const log = adifHeader + nbmRecord ("IK0ABC", "082200") + nbmRecord ("IK0ABC", "082600");
    QByteArray other = nbmRecord ("DL1AAA", "082700");
    other.replace ("<station_callsign:6>IC8TEM", "<station_callsign:6>IZ8XXX");   // un altro mio nominativo
    QByteArray const noStation = adifField ("call", "G4ABC") + adifField ("mode", "FT8") + adifField ("qso_date", "20261222")
      + adifField ("time_on", "082800") + adifField ("band", "20M") + "<eor>\n";
    auto qsos = nbm::logtail::recentQsos (log + other + noStation, true, tailNow, kWindowMs);
    QCOMPARE (qsos.size (), 4);
    QCOMPARE (qsos.at (0).station, QStringLiteral ("IC8TEM"));
    QHash<QString, qint64> guard;
    int const n = nbm::logtail::seedGuards (qsos, "IC8TEM/P", [] (nbm::logtail::RecentQso const& q) {
        return q.freqMHz > 14 && q.freqMHz < 14.35 ? QStringLiteral ("20m") : QString {};
      }, guard);
    QCOMPARE (n, 3);   // DL1AAA e' di IZ8XXX
    QVERIFY (!allowLog (guard, true, "IK0ABC", "20m", "FT8", tailNow));
    QCOMPARE (duplicateAgeMs (guard, "IK0ABC", "20m", "FT8", tailNow), qint64 (4 * minute));   // l'ultimo, 08:26
    QVERIFY (allowLog (guard, true, "DL1AAA", "20m", "FT8", tailNow));
    QVERIFY (!allowLog (guard, true, "G4ABC", "20m", "FT8", tailNow));   // senza FREQ: campo BAND
    // un QSO gia' nella guardia con un'ora piu' recente resta com'e'
    guard.insert (key ("IK0ABC", "20m", "FT8"), tailNow);
    nbm::logtail::seedGuards (qsos, "IC8TEM", {}, guard);
    QCOMPARE (guard.value (key ("IK0ABC", "20m", "FT8")), tailNow);
  }

  // IC8TEM-Claude (22/12, voce 624, seconda revisione delle voci unite): la guardia che la Multi Answer a slot consulta
  // (nbmMaRecentlyLogged: sl.logged in slotStep, slotStart e lateLine) guarda nominativo, banda e modo. Caso: K1ABC fatto
  // in 20 m FT8, riavvio (guardia rimessa dalla coda del log), entro 10 minuti K1ABC mi segue in 15 m e manda R-10: prima
  // (solo nominativo) RR73 in aria e QSO non registrato; adesso registrato. Stessa banda e modo: uno solo
  void maGuardBandAndMode ()
  {
    QByteArray const log = adifHeader + adifField ("call", "K1ABC") + adifField ("mode", "FT8") + adifField ("qso_date", "20261222")
      + adifField ("time_on", "082500") + adifField ("freq", "14.075500") + adifField ("station_callsign", "IC8TEM") + "<eor>\n";
    auto const qsos = nbm::logtail::recentQsos (log, true, tailNow, kWindowMs);
    QCOMPARE (qsos.size (), 1);
    auto const bandOf = [] (nbm::logtail::RecentQso const& q) {
        return q.freqMHz > 14 && q.freqMHz < 14.35 ? QStringLiteral ("20m") : QStringLiteral ("15m");
      };
    QHash<QString, qint64> guard;   // MainWindow::m_nbmLogGuard dopo il riavvio
    QCOMPARE (nbm::logtail::seedGuards (qsos, "IC8TEM", bandOf, guard), 1);
    qint64 const later = tailNow + minute;   // 6 minuti dopo il QSO
    QVERIFY (!recentlyLogged (guard, "K1ABC", "15m", "FT8", later));     // altra banda: si registra
    QVERIFY (!recentlyLogged (guard, "K1ABC", "20m", "FT4", later));     // altro modo: si registra
    QVERIFY (recentlyLogged (guard, "K1ABC", "20m", "FT8", later));      // stessa banda e modo: no
    QVERIFY (recentlyLogged (guard, "K1ABC/P", "20m", "FT8", later));    // nominativo base, come prima
    QVERIFY (!recentlyLogged (guard, "K1ABC", "20m", "FT8", tailNow + 6 * minute));   // dopo 10 minuti si'
    // nella stessa sessione: il QSO in 15 m entra nella guardia (acceptQSO) e ferma solo il doppione in 15 m
    noteLogged (guard, "K1ABC", "15m", "FT8", later);
    QVERIFY (recentlyLogged (guard, "K1ABC", "15m", "FT8", later + 30000));
    QVERIFY (recentlyLogged (guard, "K1ABC", "20m", "FT8", later + 30000));
    QVERIFY (!recentlyLogged (guard, "K1ABC", "40m", "FT8", later + 30000));
  }
};

QTEST_GUILESS_MAIN (TestNbmLogGuard)

#include "test_nbm_log_guard.moc"
