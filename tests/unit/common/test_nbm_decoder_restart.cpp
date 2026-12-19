// IC8TEM-Claude (18/12, voce 496, IC8TEM: «Riavvio da solo»): decoder che si chiude da solo, decisione pura
// (widgets/NbmDecoderRestart.hpp)
#include <QtTest>

#include "widgets/NbmDecoderRestart.hpp"

using namespace nbm::decrestart;

class TestNbmDecoderRestart : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void primaUscitaSoloRiavvio ()
  {
    State s;
    auto const d = onExit (s, 1000, false);
    QVERIFY (d.restart);
    QVERIFY (!d.warn);
    QVERIFY (d.saveWav);
    QCOMPARE (d.inWindow, 1);
  }

  void chiusuraDelProgramma ()
  {
    State s;
    auto const d = onExit (s, 1000, true);
    QVERIFY (!d.restart);
    QVERIFY (!d.warn);
    QVERIFY (!d.saveWav);
    QCOMPARE (s.times.size (), 0);
  }

  void avvisoAllaTerzaIn10Minuti ()
  {
    State s;
    QVERIFY (!onExit (s, 0, false).warn);
    QVERIFY (!onExit (s, 240000, false).warn);
    auto const d = onExit (s, 599000, false);   // tre in meno di 10 minuti
    QVERIFY (d.restart);
    QVERIFY (d.warn);
    QCOMPARE (d.inWindow, 3);
  }

  void treMaDistanti ()
  {
    State s;
    onExit (s, 0, false);
    onExit (s, 300000, false);
    auto const d = onExit (s, 600000, false);   // la prima e' uscita dalla finestra (10 minuti esatti)
    QVERIFY (d.restart);
    QVERIFY (!d.warn);
    QCOMPARE (d.inWindow, 2);
  }

  void avvisoNonRipetutoAOgniPeriodo ()
  {
    // decoder che esce a ogni periodo FT8: riavvio sempre, avviso una volta ogni 10 minuti
    State s;
    int warns = 0, restarts = 0;
    for (qint64 t = 0; t < 1200000; t += 15000)   // 20 minuti, 80 uscite
      {
        auto const d = onExit (s, t, false);
        restarts += d.restart;
        warns += d.warn;
      }
    QCOMPARE (restarts, 80);
    QCOMPARE (warns, 2);   // a 30 s e a 10 minuti e 30 s
  }

  void soloGliUltimi5Wav ()
  {
    // sessione generale: si tengono gli ultimi 5 NBMODES-decoder-*.wav, si cancellano solo i nostri
    QStringList names {"NBMODES-decoder-20261218-101500Z.wav", "NBMODES-decoder-20261218-090000Z.wav",
                       "NBMODES-decoder-20261217-235959Z.wav", "NBMODES-decoder-20261218-101515Z.wav",
                       "NBMODES-decoder-20261218-101530Z.wav", "NBMODES-decoder-20261218-101545Z.wav",
                       "NBMODES-decoder-20261218-101600Z.wav",
                       "NBMODES-decoder-vecchio.wav", "foto.wav", "NBMODES-assistenza-20261218-1000Z.zip",
                       "NBMODES-decoder-20261210-101500Z.wav.txt"};
    QCOMPARE (wavsToDelete (names), (QStringList {"NBMODES-decoder-20261217-235959Z.wav",
                                                  "NBMODES-decoder-20261218-090000Z.wav"}));
    QVERIFY (wavsToDelete (names.mid (0, 5)).isEmpty ());
    QVERIFY (wavsToDelete ({}).isEmpty ());
    // il WAV si salva sempre (la cartella resta piccola grazie a wavsToDelete)
    State s;
    for (int i = 0; i < 20; ++i) QVERIFY (onExit (s, i * 3600000LL, false).saveWav);
  }

  void frenoSeEsceDiContinuo ()
  {
    State s;
    QCOMPARE (onExit (s, 0, false).delayMs, 0);
    QCOMPARE (onExit (s, 10000, false).delayMs, 0);
    QCOMPARE (onExit (s, 20000, false).delayMs, 5000);
    QCOMPARE (onExit (s, 30000, false).delayMs, 15000);
    QCOMPARE (onExit (s, 40000, false).delayMs, 60000);
    QCOMPARE (onExit (s, 50000, false).delayMs, 60000);
    // un minuto tranquillo dopo: di nuovo subito
    State t;
    onExit (t, 0, false);
    onExit (t, 10000, false);
    QCOMPARE (onExit (t, 200000, false).delayMs, 0);
  }

  void riproveDelSostituto ()
  {
    QCOMPARE (startRetryDelayMs (1), 5000);
    QCOMPARE (startRetryDelayMs (2), 15000);
    QCOMPARE (startRetryDelayMs (3), 60000);
    QCOMPARE (startRetryDelayMs (kStartRetries + 1), 0);
  }

  void orologioIndietro ()
  {
    State s;
    onExit (s, 500000, false);
    onExit (s, 510000, false);
    auto const d = onExit (s, 1000, false);   // non dovrebbe succedere (orologio monotono): le uscite «future» si scordano
    QVERIFY (d.restart);
    QCOMPARE (d.inWindow, 1);
    QVERIFY (!d.warn);
  }
};

QTEST_GUILESS_MAIN (TestNbmDecoderRestart)

#include "test_nbm_decoder_restart.moc"
