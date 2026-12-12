// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (13/12, voce 381, IC8TEM: «iw2dni è utente sunsdr, ed usa protocollo tci: se attiva la sorgente sdr in
// ricezione, come fa ad accorgersi che sta realmente ricevendo la seconda fonte?»): regole della riga «SDR» del
// riquadro Stato (widgets/nbm_sdr_status.hpp).
#include <QtTest>
#include "widgets/nbm_sdr_status.hpp"

using nbm::sdrstatus::Level;
using nbm::sdrstatus::Stats;
using nbm::sdrstatus::level;

class TestNbmSdrStatus : public QObject
{
  Q_OBJECT
private slots:
  void regularStreamIsGreen ()
  {
    Stats s {"TCI I/Q localhost:40001 RX1", 192000, 14074000, true, 191000, 0, -1, 30000, false};
    QCOMPARE (level (s), Level::Ok);
  }

  // col TCI, finche' il server non manda il dds, il centro e' quello della finestra (28 MHz di serie): giallo
  void waitingForDdsIsYellow ()
  {
    Stats s {"TCI I/Q localhost:40001 RX1", 192000, 28000000, false, 192000, 0, -1, 30000, false};
    QCOMPARE (level (s), Level::Wait);
  }

  // nei primi secondi «non collegato» e «nessun campione» sono la connessione in corso, dopo sono un guasto
  void startGrace ()
  {
    Stats s {"TCI I/Q localhost:40001 RX1", 192000, 28000000, false, 0, 1, -1, 2000, false};
    QCOMPARE (level (s), Level::Wait);
    s.upMs = nbm::sdrstatus::kStartGraceMs;
    QCOMPARE (level (s), Level::Bad);
    s.health = 0;
    s.upMs = 1000;
    QCOMPARE (level (s), Level::Wait);
    s.upMs = 60000;
    QCOMPARE (level (s), Level::Bad);
    s.health = 2;
    s.upMs = 1000;
    QCOMPARE (level (s), Level::Wait);
    s.upMs = 7000;
    QCOMPARE (level (s), Level::Bad);
  }

  // ricevitore estraneo, tutto a zero e tentativi finiti: la seconda fonte non si riceve, anche se i campioni arrivano
  void wrongStreamIsRed ()
  {
    Stats s {"TCI I/Q localhost:40001 RX1", 192000, 14074000, true, 192000, 3, 1, 1000, false};
    QCOMPARE (level (s), Level::Bad);
    s.health = 4;
    QCOMPARE (level (s), Level::Bad);
    s.health = 5;
    s.iqPerSec = 0;
    QCOMPARE (level (s), Level::Bad);
  }

  // meno di meta' dei campioni attesi: flusso a singhiozzo (rete o PC lento), giallo
  void irregularStreamIsYellow ()
  {
    Stats s {"SDRplay RSP", 2000000, 144300000, true, 900000, 0, -1, 30000, true};
    QCOMPARE (level (s), Level::Wait);
    s.iqPerSec = 1000000;
    QCOMPARE (level (s), Level::Ok);
  }

  // revisione: in TX (SunSDR: I/Q fermo o a zero) niente rosso, salvo i tentativi finiti
  void transmitIsNotRed ()
  {
    Stats s {"TCI I/Q localhost:40001 RX1", 192000, 14074000, true, 0, 0, -1, 60000, false, true};
    QCOMPARE (level (s), Level::Wait);
    s.health = 4;
    QCOMPARE (level (s), Level::Wait);
    s.health = 5;
    QCOMPARE (level (s), Level::Bad);
    s.tx = false;
    s.health = 0;
    QCOMPARE (level (s), Level::Bad);
  }

  void colors ()
  {
    QCOMPARE (QString {nbm::sdrstatus::levelColor (Level::Ok)}, QStringLiteral ("#139650"));
    QCOMPARE (QString {nbm::sdrstatus::levelColor (Level::Bad)}, QStringLiteral ("#d93025"));
    QVERIFY (QString {nbm::sdrstatus::levelColor (Level::Wait)} != QString {nbm::sdrstatus::levelColor (Level::Ok)});
  }

  // doppio ascolto alla stessa frequenza: il secondo canale si decodifica solo in MSK144, FT8 e FT4
  void dualModes ()
  {
    QVERIFY (nbm::sdrstatus::dualModeHandled (QStringLiteral ("FT8")));
    QVERIFY (nbm::sdrstatus::dualModeHandled (QStringLiteral ("FT4")));
    QVERIFY (nbm::sdrstatus::dualModeHandled (QStringLiteral ("MSK144")));
    QVERIFY (!nbm::sdrstatus::dualModeHandled (QStringLiteral ("Q65")));
    QVERIFY (!nbm::sdrstatus::dualModeHandled (QStringLiteral ("JT65")));
    QVERIFY (!nbm::sdrstatus::dualModeHandled (QString {}));
  }
};

QTEST_GUILESS_MAIN (TestNbmSdrStatus)
#include "test_nbm_sdr_status.moc"
