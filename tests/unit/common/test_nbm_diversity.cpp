// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 450, IV3DXW: «combinare più ricevitori»; IC8TEM: «Strada 1 subito», «Solo per
// KiwiSDR/remoti»): sorgente lontana, freno delle risposte automatiche e contatori S+R / solo S / solo R del doppio
// ascolto (widgets/NbmDiversity.hpp).
#include <QtTest>
#include <QElapsedTimer>
#include "widgets/NbmDiversity.hpp"
#include "widgets/nbm_dual_listen.hpp"
#include "widgets/NbmLineTime.hpp"

using namespace nbm::diversity;

namespace
{
  // 16/12/2026 10:30:00 UTC
  qint64 const k1030 = QDateTime {QDate {2026, 12, 16}, QTime {10, 30, 0}, Qt::UTC}.toMSecsSinceEpoch ();
}

class TestNbmDiversity : public QObject
{
  Q_OBJECT
private slots:
  void hostOfAddresses ()
  {
    QCOMPARE (hostOf ("kiwi.example.org:8073 pwd=segreta ritardo=0.8"), QStringLiteral ("kiwi.example.org"));
    QCOMPARE (hostOf ("ws://192.168.1.20:8073/"), QStringLiteral ("192.168.1.20"));
    QCOMPARE (hostOf ("sdr://10.0.0.5:5555"), QStringLiteral ("10.0.0.5"));
    QCOMPARE (hostOf ("localhost:40001#2"), QStringLiteral ("localhost"));
    QCOMPARE (hostOf ("[::1]:1234"), QStringLiteral ("::1"));
    QCOMPARE (hostOf ("127.0.0.1:1234 gain=30 ppm=-2"), QStringLiteral ("127.0.0.1"));
    QCOMPARE (hostOf ("  RaspberryPi  "), QStringLiteral ("raspberrypi"));
    QCOMPARE (hostOf (""), QString {});
  }

  void localHosts ()
  {
    for (auto const* h : {"", "localhost", "127.0.0.1", "127.0.0.1:1234", "::1", "[::1]:5555", "192.168.1.20:5555",
                          "10.1.2.3", "172.16.0.9", "172.31.255.1", "169.254.3.4", "fe80::1", "fd12::5", "raspberrypi:1234",
                          "shack.local", "sdr.lan:8073", "pi.home.arpa"})
      QVERIFY2 (isLocalHost (QString::fromLatin1 (h)), h);
    for (auto const* h : {"kiwi.example.org:8073", "8.8.8.8", "172.32.0.1", "192.169.1.1", "2001:db8::1",
                          "sdr.hamradio.si", "11.0.0.1"})
      QVERIFY2 (!isLocalHost (QString::fromLatin1 (h)), h);
  }

  void remoteSources ()
  {
    // IC8TEM: «kiwisdr, kiwisdr-audio, spyserver»: sempre lontani
    QVERIFY (remoteSource ("kiwisdr", "192.168.1.9:8073"));
    QVERIFY (remoteSource ("kiwisdr-audio", ""));
    QVERIFY (remoteSource ("spyserver", "127.0.0.1:5555"));
    // «rtl_tcp/TCI solo se l'host non è locale» (SDRangel come rtl_tcp)
    QVERIFY (!remoteSource ("rtl_tcp", "127.0.0.1:1234"));
    QVERIFY (!remoteSource ("rtl_tcp", "192.168.1.30:1234"));
    QVERIFY (remoteSource ("rtl_tcp", "rtl.example.net:1234"));
    QVERIFY (!remoteSource ("tci", "localhost:40001"));
    QVERIFY (remoteSource ("tci", "sunsdr.example.com:40001#2"));
    QVERIFY (!remoteSource ("sdrangel", "127.0.0.1:8091"));
    QVERIFY (remoteSource ("sdrangel", "93.184.216.34:8091"));
    // sorgenti collegate a questo PC
    for (auto const* b : {"file", "extio", "sdrplay", "ic7610", "soundiq", ""})
      QVERIFY2 (!remoteSource (QString::fromLatin1 (b), "kiwi.example.org"), b);
  }

  // IC8TEM: «Funzione pura con test (sorgente remota sì/no, riga S/R/S+R, automatico o clic)»: tutti gli 12 casi
  void brakeTable ()
  {
    for (bool remote : {false, true})
      for (auto kind : {Kind::Radio, Kind::Both, Kind::SdrOnly})
        for (bool automatic : {false, true})
          {
            bool const expected = remote && kind == Kind::SdrOnly && automatic;
            QCOMPARE (blockAuto (remote, kind, automatic), expected);
          }
    // il clic dell'operatore non si ferma mai
    QVERIFY (!blockAuto (true, Kind::SdrOnly, false));
    // SDR locale: resta com'e'
    QVERIFY (!blockAuto (false, Kind::SdrOnly, true));
  }

  // voce 457 (verifica 451, punto 7): un periodo dell'SDR conta solo se ha almeno l'80 % dei campioni a 12 kHz
  void sdrPeriodComplete ()
  {
    using nbm::diversity::sdrPeriodComplete;
    QVERIFY (sdrPeriodComplete (180000, 15000));    // FT8 intero
    QVERIFY (sdrPeriodComplete (144000, 15000));    // FT8 all'80 %
    QVERIFY (!sdrPeriodComplete (143999, 15000));
    QVERIFY (!sdrPeriodComplete (36000, 15000));    // KiwiSDR ricollegato a 12 s: 3 s di audio
    QVERIFY (!sdrPeriodComplete (144, 15000));      // prima bastava questo
    QVERIFY (sdrPeriodComplete (72000, 7500));      // FT4 all'80 %
    QVERIFY (!sdrPeriodComplete (71999, 7500));
    QVERIFY (!sdrPeriodComplete (0, 15000));
    QVERIFY (!sdrPeriodComplete (180000, 0));
  }

  // voce 457 (verifica 451 R3-8): dove fermare la ricerca del segno cercando dal fondo
  void lineTimeStop ()
  {
    using nbm::linetime::olderThan;
    QVERIFY (olderThan (QStringLiteral ("123000 -12  0.1 1500 ~  CQ IK0NHT JN61"), QStringLiteral ("123015")));
    QVERIFY (!olderThan (QStringLiteral ("123015 -12  0.1 1500 ~  CQ IK0NHT JN61"), QStringLiteral ("123015")));
    QVERIFY (!olderThan (QStringLiteral ("123030 -12  0.1 1500 ~  CQ IK0NHT JN61"), QStringLiteral ("123015")));  // periodo dopo
    QVERIFY (!olderThan (QStringLiteral ("---- 20m ----"), QStringLiteral ("123015")));                         // separatore
    QVERIFY (olderThan (QStringLiteral ("235945 -12"), QStringLiteral ("000015")));                            // mezzanotte
    QVERIFY (!olderThan (QStringLiteral ("000030 -12"), QStringLiteral ("235945")));
    QVERIFY (olderThan (QStringLiteral ("1229 -12"), QStringLiteral ("1230")));                                // hhmm
    QVERIFY (!olderThan (QStringLiteral ("126000 x"), QStringLiteral ("123015")));                             // non un orario
    QVERIFY (!olderThan (QStringLiteral ("123000"), QStringLiteral ("")));
    QVERIFY (!olderThan (QStringLiteral ("123000 x"), QStringLiteral ("123015"), 60));   // riga tardiva vicina: avanti
    QVERIFY (olderThan (QStringLiteral ("122900 x"), QStringLiteral ("123015"), 60));
  }

  void settingsCache ()   // voce 457 (verifica 451 R2-5)
  {
    using nbm::diversity::cacheStale;
    QVERIFY (cacheStale (10000, 0, 2000));      // mai letti
    QVERIFY (!cacheStale (11999, 10000, 2000));
    QVERIFY (cacheStale (12000, 10000, 2000));
    QVERIFY (cacheStale (9000, 10000, 2000));   // orologio indietro
  }

  void lineTimes ()
  {
    QCOMPARE (lineMs (k1030 + 5000, "103000"), k1030);
    QCOMPARE (lineMs (k1030, "102945"), k1030 - 15000);
    // mezzanotte: riga delle 23:59:45 letta alle 00:00:10 del giorno dopo
    qint64 const midnight = QDateTime {QDate {2026, 12, 17}, QTime {0, 0, 10}, Qt::UTC}.toMSecsSinceEpoch ();
    QCOMPARE (lineMs (midnight, "235945"), midnight - 25000);
    QCOMPARE (lineMs (k1030, "ab"), qint64 (-1));
    QCOMPARE (lineMs (k1030, "246000"), qint64 (-1));
    // FT4: 10:30:07,5 si scrive 103007 e deve stare nel periodo che parte a 7,5 s
    QCOMPARE (periodIndex (lineMs (k1030, "103007"), 7500), (k1030 + 7500) / 7500);
    QCOMPARE (periodIndex (lineMs (k1030, "103022"), 7500), (k1030 + 22500) / 7500);
    QCOMPARE (periodIndex (lineMs (k1030, "103015"), 7500), (k1030 + 15000) / 7500);
    // FT8 e ping MSK144 a meta' periodo
    QCOMPARE (periodIndex (lineMs (k1030, "103015"), 15000), (k1030 + 15000) / 15000);
    QCOMPARE (periodIndex (lineMs (k1030, "103014"), 15000), k1030 / 15000);
  }

  void countsBothSdrOnlyRadioOnly ()
  {
    Ledger l;
    l.setPeriodMs (15000, k1030);
    auto const key = [] (char const* m) {return nbm::dual::key (QString::fromLatin1 (m));};
    qint64 const p0 = k1030;
    // radio: tre righe; SDR: due in comune (una 4 dB meglio), una sola sua
    l.noteRadio (p0, "40m", key ("CQ EA5OL IM99"), "103000", "CQ EA5OL IM99", -12);
    l.noteRadio (p0, "40m", key ("IU8ABC DL1XYZ JO62"), "103000", "IU8ABC DL1XYZ JO62", -5);
    l.noteRadio (p0, "40m", key ("CQ JA1ABC PM95"), "103000", "CQ JA1ABC PM95", -20);
    l.noteSdrDecoded (p0, "40m");
    auto const hit = l.noteBoth (p0, "40m", key ("CQ EA5OL IM99"), -8);
    QVERIFY (hit.found);
    QCOMPARE (hit.radioDb, -12);
    QCOMPARE (bothMark (hit.radioDb, -8), QStringLiteral ("S+R, S +4 dB"));
    QCOMPARE (bothMark (-5, -9), QStringLiteral ("S+R"));
    QVERIFY (l.noteBoth (p0, "40m", key ("IU8ABC DL1XYZ JO62"), -9).found);
    // la stessa riga una seconda volta (un altro ping) non si conta di nuovo
    QVERIFY (!l.noteBoth (p0, "40m", key ("IU8ABC DL1XYZ JO62"), -9).found);
    l.noteSdrOnly (p0, "40m", key ("CQ OH2XX KP20"), -15);
    // il periodo resta aperto finche' non sono passati due periodi
    QVERIFY (l.flush (p0 + 30000).periods.isEmpty ());
    auto const r = l.flush (p0 + 46000);
    QCOMPARE (r.periods.size (), 1);
    auto const& c = r.periods.first ();
    QCOMPARE (c.band, QStringLiteral ("40m"));
    QVERIFY (c.sdrDecoded);
    QCOMPARE (c.tally.both, 2);          // la ripetuta non conta
    QCOMPARE (c.tally.sdrOnly, 1);
    QCOMPARE (c.tally.radioOnly, 1);
    QCOMPARE (c.radioOnly.first ().msg, QStringLiteral ("CQ JA1ABC PM95"));
    QCOMPARE (c.tally.dbN, 2);
    QCOMPARE (c.tally.dbSum, (-8 + 12) + (-9 + 5));
    QCOMPARE (c.tally.sdrBetter, 1);
    QCOMPARE (c.tally.radioBetter, 1);
    QCOMPARE (percent (c.tally.sdrOnly, c.tally), 25);
    QCOMPARE (l.currentBlock ().value ("40m").total (), 4);
  }

  // l'SDR non arriva (flusso fermo, modo non gestito): le righe della radio non diventano «solo R»
  void noRadioOnlyWithoutSdr ()
  {
    Ledger l;
    l.noteRadio (k1030, "20m", "CQ K1ABC FN42", "103000", "CQ K1ABC FN42", -10);
    auto const r = l.flush (k1030 + 60000);
    QVERIFY (r.periods.isEmpty ());
    QVERIFY (l.currentBlock ().isEmpty ());
  }

  // orologi un po' diversi: la riga dell'SDR trova quella della radio nel periodo accanto
  void adjacentPeriodMatches ()
  {
    Ledger l;
    auto const k = nbm::dual::key ("CQ EA5OL IM99");
    // orologi un po' diversi: la radio scrive il periodo prima di quello dell'SDR
    l.noteRadio (k1030, "40m", k, "103000", "CQ EA5OL IM99", -12);
    l.noteSdrDecoded (k1030 + 15000, "40m");
    QVERIFY (l.noteBoth (k1030 + 15000, "40m", k, -11).found);
    auto const r = l.flush (k1030 + 90000);
    int both = 0, ronly = 0;
    for (auto const& p : r.periods) {both += p.tally.both; ronly += p.tally.radioOnly;}
    QCOMPARE (both, 1);
    QCOMPARE (ronly, 0);
  }

  // riga riassuntiva ogni 15 minuti: il blocco 10:30-10:45 si chiude quando si chiude un periodo dopo le 10:45
  void blocksOfFifteenMinutes ()
  {
    Ledger l;
    for (qint64 t = k1030; t < k1030 + 16 * 60000; t += 15000)
      {
        l.noteSdrDecoded (t, "40m");
        l.noteSdrOnly (t, "40m", "CQ OH2XX KP20", -15);
      }
    auto const r = l.flush (k1030 + 17 * 60000);
    QCOMPARE (r.blocks.size (), 1);
    QCOMPARE (r.blocks.first ().startMs, k1030);
    QCOMPARE (r.blocks.first ().byBand.value ("40m").sdrOnly, 60);   // 15 minuti = 60 periodi FT8
    QCOMPARE (l.lastBlock ().startMs, k1030);
    QCOMPARE (l.currentBlockStartMs (), k1030 + 15 * 60000);
    QCOMPARE (l.totals ().value ("40m").sdrOnly, r.periods.size ());
  }

  // per banda: un cambio di banda a meta' blocco tiene separati i conti
  void perBand ()
  {
    Ledger l;
    l.noteSdrDecoded (k1030, "40m");
    l.noteSdrOnly (k1030, "40m", "CQ OH2XX KP20", -15);
    l.noteSdrDecoded (k1030 + 15000, "20m");
    l.noteSdrOnly (k1030 + 15000, "20m", "CQ OH2XX KP20", -15);
    l.noteSdrOnly (k1030 + 15000, "20m", "CQ OH2YY KP20", -16);
    l.flush (k1030 + 120000);
    QCOMPARE (l.currentBlock ().value ("40m").sdrOnly, 1);
    QCOMPARE (l.currentBlock ().value ("20m").sdrOnly, 2);
  }

  // cambio di modo: i periodi finiti si chiudono col passo vecchio, quello in corso si scarta; le righe del modo
  // vecchio che arrivano dopo non rinascono col passo nuovo (revisione 16/12, punto 10)
  void modeChangeClosesOpenPeriods ()
  {
    Ledger l;
    l.noteSdrDecoded (k1030, "40m");
    l.noteSdrOnly (k1030, "40m", "CQ OH2XX KP20", -15);
    l.noteSdrOnly (k1030 + 15000, "40m", "CQ OH2YY KP20", -15);   // periodo in corso al cambio
    auto const r = l.setPeriodMs (7500, k1030 + 20000);
    QCOMPARE (r.periods.size (), 1);
    QCOMPARE (r.periods.first ().tally.sdrOnly, 1);
    QCOMPARE (l.periodMs (), qint64 (7500));
    l.noteSdrOnly (k1030 + 16000, "40m", "CQ OH2ZZ KP20", -15);   // riga FT8 tardiva: scartata
    l.noteSdrDecoded (k1030 + 30000, "40m");                      // primo periodo FT4 dopo il cambio
    l.noteSdrOnly (k1030 + 30000, "40m", "CQ OH2ZZ KP20", -15);
    auto const c = l.closeAll ();
    QCOMPARE (c.periods.size (), 1);
    QCOMPARE (c.periods.first ().startMs, k1030 + 30000);
    QCOMPARE (l.totals ().value ("40m").sdrOnly, 2);
    QVERIFY (l.setPeriodMs (7500, k1030 + 40000).periods.isEmpty ());   // stesso passo: niente
  }

  // revisione 16/12, punto 1: una riga che arriva dopo la chiusura del suo periodo non lo fa rinascere (niente
  // doppio conto, niente blocco di 15 minuti all'indietro)
  void lateLineAfterClose ()
  {
    Ledger l;
    qint64 const last = k1030 + 14 * 60000 + 45000;   // ultimo periodo del blocco 10:30
    l.noteRadio (last, "40m", "CQ EA5OL IM99", "104445", "CQ EA5OL IM99", -12);
    l.noteSdrDecoded (last, "40m");
    l.noteSdrDecoded (last + 15000, "40m");           // primo periodo del blocco 10:45
    auto const r = l.flush (last + 61000);
    QCOMPARE (r.periods.size (), 2);
    QCOMPARE (r.blocks.size (), 1);
    QCOMPARE (r.periods.first ().tally.radioOnly, 1);
    QVERIFY (!l.noteBoth (last, "40m", "CQ EA5OL IM99", -10).found);   // l'SDR in ritardo: scartata
    l.noteSdrOnly (last, "40m", "CQ OH2XX KP20", -15);
    auto const r2 = l.closeAll ();
    QVERIFY (r2.periods.isEmpty ());
    QVERIFY (r2.blocks.isEmpty ());
    QCOMPARE (l.currentBlockStartMs (), k1030 + 15 * 60000);
    QCOMPARE (l.totals ().value ("40m").both, 0);
    QCOMPARE (l.totals ().value ("40m").radioOnly, 1);
  }

  // revisione 16/12, punto 3: tre ping MSK144 dello stesso CQ sull'SDR e uno sulla radio = un S+R; tre ping di un
  // altro messaggio solo sull'SDR = un solo S
  void repeatedPingsCountOnce ()
  {
    Ledger l;
    l.noteRadio (k1030, "2m", "CQ IK0NHT JN61", "103003", "CQ IK0NHT JN61", 2);
    l.noteSdrDecoded (k1030, "2m");
    QVERIFY (l.noteBoth (k1030 + 3000, "2m", "CQ IK0NHT JN61", 4).found);
    QVERIFY (!l.noteBoth (k1030 + 7000, "2m", "CQ IK0NHT JN61", 5).found);
    QVERIFY (!l.noteBoth (k1030 + 11000, "2m", "CQ IK0NHT JN61", 1).found);
    for (int i = 0; i < 3; ++i) l.noteSdrOnly (k1030 + 2000 + i * 4000, "2m", "CQ IZ7NLJ JN80", 3);
    auto const t = l.closeAll ().periods.first ().tally;
    QCOMPARE (t.both, 1);
    QCOMPARE (t.sdrOnly, 1);
    QCOMPARE (t.radioOnly, 0);
    QCOMPARE (t.dbN, 1);
  }

  // revisione 16/12, punto 4: l'SDR da' la riga «solo S», poi la fase tardiva della radio trova la stessa: S+R
  void sdrOnlyThenLateRadio ()
  {
    Ledger l;
    l.noteSdrDecoded (k1030, "40m");
    l.noteSdrOnly (k1030, "40m", "CQ EA5OL IM99", -18, "103000", "CQ EA5OL IM99");
    // voce 771: la riga dell'SDR gia' a video torna indietro, per cambiarle il segno; una volta sola
    auto const late = l.noteRadio (k1030, "40m", "CQ EA5OL IM99", "103000", "CQ EA5OL IM99", -21);
    QVERIFY (late.found);
    QCOMPARE (late.sdrDb, -18);
    QCOMPARE (late.hms, QStringLiteral ("103000"));
    QCOMPARE (late.msg, QStringLiteral ("CQ EA5OL IM99"));
    QVERIFY (!l.noteRadio (k1030, "40m", "CQ EA5OL IM99", "103000", "CQ EA5OL IM99", -21).found);
    QVERIFY (!l.noteRadio (k1030, "40m", "CQ K1ABC FN42", "103000", "CQ K1ABC FN42", -21).found);
    auto const t = l.closeAll ().periods.first ().tally;
    QCOMPARE (t.both, 1);
    QCOMPARE (t.sdrOnly, 0);
    QCOMPARE (t.radioOnly, 1);   // K1ABC, solo sulla radio
    QCOMPARE (t.dbN, 1);
    QCOMPARE (t.sdrBetter, 1);
  }

  // revisione 16/12, punto 2: «solo R» solo nel periodo esatto che l'SDR ha decodificato, non in quello accanto
  void radioOnlyOnlyInDecodedPeriod ()
  {
    Ledger l;
    l.noteRadio (k1030, "40m", "CQ EA5OL IM99", "103000", "CQ EA5OL IM99", -12);
    l.noteSdrDecoded (k1030 + 15000, "40m");   // il periodo 103000 l'SDR non l'ha avuto intero
    l.closeAll ();
    QCOMPARE (l.totals ().value ("40m").radioOnly, 0);
  }

  // tetti: niente crescita senza limite con orari strani o righe ripetute
  void limits ()
  {
    Ledger l;
    for (int i = 0; i < 1000; ++i)
      l.noteRadio (k1030, "40m", QString::number (i), "103000", QString::number (i), -10);
    l.noteSdrDecoded (k1030, "40m");
    auto const r = l.flush (k1030 + 60000);
    QCOMPARE (r.periods.first ().tally.radioOnly, 500);
    for (int i = 0; i < 200; ++i) l.noteSdrOnly (k1030 + i * 3600000LL, "40m", "CQ OH2XX KP20", -15);   // al massimo 64 aperti
    QVERIFY (l.closeAll ().periods.size () <= 64);
    l.noteSdrOnly (-5, "40m", "CQ OH2XX KP20", -15);   // orario non valido: ignorato
    Ledger m;
    for (int i = 0; i < 1000; ++i) m.noteSdrOnly (k1030, "40m", QString::number (i), -15);   // righe diverse: tetto alle chiavi
    QCOMPARE (m.closeAll ().periods.first ().tally.sdrOnly, 1000);
  }

  // costo: un periodo FT8 affollato (60 righe della radio, 50 dell'SDR) per 240 periodi (un'ora)
  void costOfOneHour ()
  {
    Ledger l;
    QElapsedTimer e;
    e.start ();
    for (int p = 0; p < 240; ++p)
      {
        qint64 const t = k1030 + p * 15000LL;
        for (int i = 0; i < 60; ++i)
          l.noteRadio (t, "40m", QStringLiteral ("CQ K%1ABC FN42").arg (i), "103000", QStringLiteral ("CQ K%1ABC FN42").arg (i), -10);
        l.noteSdrDecoded (t, "40m");
        for (int i = 0; i < 50; ++i)
          {
            if (i < 45) l.noteBoth (t, "40m", QStringLiteral ("CQ K%1ABC FN42").arg (i), -9);
            else l.noteSdrOnly (t, "40m", QStringLiteral ("CQ S%1ABC FN42").arg (i), -15);
          }
        l.flush (t + 1000);
      }
    auto const ms = e.elapsed ();
    qInfo () << "un'ora di contatori (240 periodi, 110 righe a periodo):" << ms << "ms";
    QVERIFY (ms < 2000);
    QCOMPARE (l.totals ().value ("40m").both + l.totals ().value ("40m").sdrOnly, 237 * 50);
  }

  // IC8TEM (16/12): «Segnale remoto nell'UDP». Nominativi di una riga per il Free Text
  void callsOfWords ()
  {
    QCOMPARE (callsOf ("CQ DX K1ABC FN42"), QStringList {"K1ABC"});
    QCOMPARE (callsOf ("IU8ABC EA8/DL1XYZ R-12"), (QStringList {"IU8ABC", "DL1XYZ"}));
    QCOMPARE (callsOf ("<PJ4/K1ABC> W9XYZ RR73"), (QStringList {"K1ABC", "W9XYZ"}));
    QCOMPARE (callsOf ("IC8TEM IK0NHT JN61"), (QStringList {"IC8TEM", "IK0NHT"}));
    QVERIFY (callsOf ("TNX 73 GL").isEmpty ());
    QVERIFY (callsOf ("").isEmpty ());
    // chi trasmette (revisione 16/12, punto 2)
    QCOMPARE (senderOf ("CQ EA5OL IM99"), QStringLiteral ("EA5OL"));
    QCOMPARE (senderOf ("CQ DX K1ABC FN42"), QStringLiteral ("K1ABC"));
    QCOMPARE (senderOf ("CQ POTA EA8/K1ABC"), QStringLiteral ("K1ABC"));
    QCOMPARE (senderOf ("QRZ K1ABC"), QStringLiteral ("K1ABC"));
    QCOMPARE (senderOf ("VP8XX IK0NHT JN61"), QStringLiteral ("IK0NHT"));
    QCOMPARE (senderOf ("W9XYZ <EA5OL> -12"), QStringLiteral ("EA5OL"));
    QVERIFY (senderOf ("TNX 73 GL").isEmpty ());
    QVERIFY (senderOf ("CQ").isEmpty ());
  }

  // Reply di un altro programma: fermato solo sulla riga «solo S» lontana (stessa ora, stesso messaggio) che la radio
  // non ha sentito
  void udpReplyGuard ()
  {
    RemoteGuard g;
    qint64 const now = k1030 + 20000;
    QVERIFY (!g.blockReply (now, "103015", "CQ EA5OL IM99"));   // niente righe lontane: tutto libero
    g.noteSdrOnly (k1030 + 15000, "CQ EA5OL IM99                        ");
    QVERIFY (g.active ());
    QVERIFY (g.blockReply (now, "103015", "CQ EA5OL IM99"));
    QVERIFY (g.blockReply (now, "103015", "CQ  EA5OL IM99 "));  // spazi come nella riga a video
    QVERIFY (!g.blockReply (now, "103000", "CQ EA5OL IM99"));   // altro periodo
    QVERIFY (!g.blockReply (now, "103015", "CQ K1ABC FN42"));   // altra riga
    QVERIFY (g.blockReply (now, "1030", "CQ EA5OL IM99"));      // modi con l'ora in minuti
    QVERIFY (!g.blockReply (now, "xx", "CQ EA5OL IM99"));
    g.noteRadio (k1030 + 15000, "CQ EA5OL IM99");               // la radio l'ha sentita (fase tardiva): libero
    QVERIFY (!g.blockReply (now, "103015", "CQ EA5OL IM99"));
    // revisione 16/12, punto 7: la radio sente adesso la stessa stazione con un'altra riga: il Reply e' libero
    RemoteGuard r;
    r.noteSdrOnly (k1030 + 15000, "CQ EA5OL IM99");
    QVERIFY (r.blockReply (now, "103015", "CQ EA5OL IM99"));
    r.noteRadio (k1030 + 60000, "IU8ABC EA5OL -12");
    QVERIFY (!r.blockReply (k1030 + 70000, "103015", "CQ EA5OL IM99"));
    // dopo 15 minuti la riga si dimentica
    RemoteGuard h;
    h.noteSdrOnly (k1030, "CQ EA5OL IM99");
    h.prune (k1030 + 16 * 60000);
    QVERIFY (!h.active ());
  }

  // Free Text da trasmettere: fermato verso una stazione sentita negli ultimi 3 minuti solo da righe «solo S» lontane
  void udpFreeTextGuard ()
  {
    RemoteGuard g;
    g.noteSdrOnly (k1030, "CQ EA5OL IM99");
    g.noteSdrOnly (k1030, "IC8TEM DL1XYZ JO62");
    g.noteRadio (k1030, "CQ K1ABC FN42");
    qint64 const now = k1030 + 30000;
    QVERIFY (g.blockFreeText (now, "EA5OL IC8TEM JN70"));
    QVERIFY (g.blockFreeText (now, "  dl1xyz IC8TEM -10"));
    QVERIFY (!g.blockFreeText (now, "K1ABC IC8TEM JN70"));    // sentita dalla radio
    QVERIFY (!g.blockFreeText (now, "W9XYZ IC8TEM JN70"));    // mai sentita: non e' un problema di questa voce
    QVERIFY (!g.blockFreeText (now, "CQ IC8TEM JN70"));
    QVERIFY (!g.blockFreeText (now, "TNX 73 GL"));
    QVERIFY (!g.blockFreeText (now, ""));
    QVERIFY (!g.blockFreeText (k1030 + 4 * 60000, "EA5OL IC8TEM JN70"));   // piu' di 3 minuti fa
    g.noteRadio (k1030 + 45000, "IU8ABC EA5OL -12");          // poi la radio la sente: libero
    QVERIFY (!g.blockFreeText (k1030 + 50000, "EA5OL IC8TEM JN70"));

    // revisione 16/12, punto 2: pileup. Il DX VP8XX lo sente solo l'SDR remoto, la radio sente chi lo chiama: bloccato
    RemoteGuard p;
    p.noteSdrOnly (k1030, "CQ VP8XX GD18");
    p.noteRadio (k1030 + 15000, "VP8XX IK0NHT JN61");
    p.noteRadio (k1030 + 15000, "VP8XX IZ7NLJ JN80");
    QVERIFY (p.blockFreeText (k1030 + 30000, "VP8XX IC8TEM JN70"));
    QVERIFY (p.remoteOnlyCall (k1030 + 30000, "VP8XX"));       // Configure con DX call
    QVERIFY (p.remoteOnlyCall (k1030 + 30000, "<VP8XX>"));
    // ... e chi e' solo nominato in una riga «solo S» non diventa «sentito solo dall'SDR»
    p.noteSdrOnly (k1030 + 15000, "W9XYZ EA5OL -12");
    QVERIFY (!p.blockFreeText (k1030 + 30000, "W9XYZ IC8TEM JN70"));
    QVERIFY (p.blockFreeText (k1030 + 30000, "EA5OL IC8TEM JN70"));

    // revisione 16/12, punto 4: la radio l'ha sentita 10 minuti fa (finestra della radio 15 minuti): libero
    RemoteGuard q;
    q.noteRadio (k1030, "CQ K2ABC FN31");
    q.noteSdrOnly (k1030 + 10 * 60000, "CQ K2ABC FN31");
    QVERIFY (!q.blockFreeText (k1030 + 10 * 60000 + 5000, "K2ABC IC8TEM JN70"));
    QVERIFY (!q.remoteOnlyCall (k1030 + 10 * 60000 + 5000, "K2ABC"));
    q.noteSdrOnly (k1030 + 17 * 60000, "CQ K2ABC FN31");      // 17 minuti dopo la radio: bloccato
    QVERIFY (q.remoteOnlyCall (k1030 + 17 * 60000 + 5000, "K2ABC"));
  }

  // tetto: righe ricordate al massimo kMaxLines, costo basso anche con un'ora di righe
  void udpGuardLimits ()
  {
    RemoteGuard g;
    QElapsedTimer e;
    e.start ();
    for (int i = 0; i < 5000; ++i) g.noteSdrOnly (k1030 + i * 300, QStringLiteral ("CQ K%1ABC FN42").arg (i));
    for (int i = 0; i < 100; ++i) g.blockReply (k1030 + 1500000, "105400", QStringLiteral ("CQ K%1ABC FN42").arg (i));
    for (int i = 0; i < 100; ++i) g.blockFreeText (k1030 + 1500000, QStringLiteral ("K%1ABC IC8TEM JN70").arg (i));
    qInfo () << "5000 righe lontane e 200 risposte UDP:" << e.elapsed () << "ms";
    QVERIFY (e.elapsed () < 2000);
    QVERIFY (g.blockReply (k1030 + 1500000, "105459", "CQ K4997ABC FN42"));   // l'ultima riga c'e' ancora
  }
};

QTEST_GUILESS_MAIN (TestNbmDiversity)
#include "test_nbm_diversity.moc"
