// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 452, IK3BNO): spia AUDIO con isteresi e fascia «ingresso saturo», conteggio delle
// decodifiche nei periodi vuoti (widgets/NbmStatoSpie.hpp).
#include <QtTest>
#include "widgets/NbmStatoSpie.hpp"

using namespace nbm::spie;

class TestNbmStatoSpie : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void rawBandsAsBefore ()
  {
    QCOMPARE (rawAudioBand (5.f, 20.f), int (TooLow));
    QCOMPARE (rawAudioBand (15.f, 30.f), int (Low));
    QCOMPARE (rawAudioBand (30.f, 40.f), int (Ok));
    QCOMPARE (rawAudioBand (45.f, 50.f), int (Ok));     // 45 esatti: ancora OK (prima «a > 45»)
    QCOMPARE (rawAudioBand (45.5f, 50.f), int (High));
    QCOMPARE (rawAudioBand (66.f, 70.f), int (TooHigh));
    QCOMPARE (rawAudioBand (30.f, 85.f), int (TooHigh)); // picco
  }

  // il caso di IK3BNO: media che oscilla attorno a 45 dB. Prima 28 cambi in 6 minuti, ora uno solo
  void hysteresisAt45 ()
  {
    float const levels[] = {44.8f, 45.3f, 44.9f, 45.2f, 44.6f, 45.4f, 44.7f, 45.1f, 44.9f, 45.3f};
    int band = -1, changes = 0, oldBand = -1, oldChanges = 0;
    for (float a : levels)
      {
        int const b = audioBand (a, 50.f, band);
        if (band >= 0 && b != band) ++changes;
        band = b;
        int const ob = rawAudioBand (a, 50.f);
        if (oldBand >= 0 && ob != oldBand) ++oldChanges;
        oldBand = ob;
      }
    QCOMPARE (oldChanges, 9);
    QCOMPARE (changes, 1);
    QCOMPARE (band, int (High));
    QCOMPARE (audioBand (43.5f, 50.f, High), int (High));   // non ancora sotto 43
    QCOMPARE (audioBand (42.9f, 50.f, High), int (Ok));
  }

  void goesUpAtOnce ()
  {
    QCOMPARE (audioBand (45.2f, 50.f, Ok), int (High));
    QCOMPARE (audioBand (70.f, 75.f, Ok), int (TooHigh));
    QCOMPARE (audioBand (21.f, 30.f, Low), int (Ok));
    QCOMPARE (audioBand (30.f, 40.f, -1), int (Ok));
  }

  void goesDownSeveralBands ()
  {
    QCOMPARE (audioBand (5.f, 10.f, TooHigh), int (TooLow));
    QCOMPARE (audioBand (44.f, 50.f, TooHigh), int (High));  // sotto 63, ma non sotto 43
    QCOMPARE (audioBand (19.f, 30.f, Ok), int (Ok));         // 19 non e' sotto 18
    QCOMPARE (audioBand (17.5f, 30.f, Ok), int (Low));
    QCOMPARE (audioBand (9.f, 20.f, Low), int (Low));        // 9 non e' sotto 8
  }

  void peakHysteresis ()
  {
    QCOMPARE (audioBand (50.f, 86.f, High), int (TooHigh));
    QCOMPARE (audioBand (50.f, 84.f, TooHigh), int (TooHigh)); // picco ancora sopra 83
    QCOMPARE (audioBand (50.f, 80.f, TooHigh), int (High));
  }

  void clippedWins ()
  {
    QCOMPARE (audioBand (45.f, 50.f, Ok, true), int (Clipped));
    QCOMPARE (audioBand (5.f, 10.f, -1, true), int (Clipped));
    QCOMPARE (audioBand (44.f, 50.f, Clipped, false), int (Ok));  // smesso: fascia del livello
    QCOMPARE (audioBand (46.f, 50.f, Clipped, false), int (High));
  }

  // IC8TEM-Claude (22/12, voce 574, IK0NHT): audio tutto a zero: «muto», non «alza il livello»
  void silentIsNotTooLow ()
  {
    QCOMPARE (audioBand (0.f, 0.f, -1), int (Silent));
    QCOMPARE (audioBand (-12.f, 0.f, TooLow), int (Silent));    // solo ±1: media sotto zero
    QCOMPARE (audioBand (9.f, 0.f, Low), int (Low));            // la media sta ancora scendendo (nel registro 9 dB, picco 0)
    QCOMPARE (audioBand (5.f, 0.f, Low), int (TooLow));
    QCOMPARE (audioBand (0.4f, 6.f, TooLow), int (TooLow));     // pochissimo, ma qualcosa c'e'
    QCOMPARE (audioBand (0.4f, 6.f, Silent), int (Silent));     // rumore della scheda: resta «muto»
    QCOMPARE (audioBand (0.4f, 9.5f, Silent), int (Silent));    // 3 unita'
    QCOMPARE (audioBand (0.4f, 12.1f, Silent), int (TooLow));   // 4 unita': c'e' qualcosa
    QCOMPARE (audioBand (1.f, 6.f, Silent), int (TooLow));      // o la media sale
    QCOMPARE (audioBand (30.f, 45.f, Silent), int (Ok));
    QCOMPARE (audioBand (0.f, 0.f, Silent, true), int (Clipped));
  }

  // revisione: radio spenta, scheda col suo rumore: picco 0 e 6 dB alternati. Una sola fascia, non due al secondo
  void cardNoiseKeepsOneBand ()
  {
    int state = -1, changes = 0;
    for (int i = 0; i < 1000; ++i)
      {
        int const now = audioBand (-1.5f, i % 3 ? 6.f : 0.f, state);
        if (state >= 0 && now != state) ++changes;
        state = now;
      }
    QCOMPARE (state, int (Silent));
    QVERIFY2 (changes <= 1, qPrintable (QString::number (changes)));
  }

  void clippedRecentlyWindow ()
  {
    qint64 const t = 1000000;
    QVERIFY (!clippedRecently (-1, t, 15.));
    QVERIFY (clippedRecently (t, t, 15.));
    QVERIFY (clippedRecently (t, t + 32000, 15.));    // due periodi FT8 + 2 s
    QVERIFY (!clippedRecently (t, t + 32001, 15.));
    QVERIFY (clippedRecently (t, t + 17000, 7.5));
    QVERIFY (!clippedRecently (t, t + 17001, 7.5));
    QVERIFY (!clippedRecently (t, t - 1, 15.));       // orologio indietro
  }

  // IK3BNO, 20:04:29: «DECODIFICA FT8: 6 righe ()» per il periodo delle 20:04:15, in cui trasmetteva: era il
  // numero del periodo prima
  void staleCount ()
  {
    QDateTime const p1 {QDate {2026, 12, 16}, QTime {20, 4, 0}, Qt::UTC};
    QDateTime const p2 = p1.addSecs (15);
    QCOMPARE (periodKey (p1), QStringLiteral ("200400"));
    QVERIFY (!countIsStale (QStringLiteral ("200400"), periodKey (p1)));
    QVERIFY (countIsStale (QStringLiteral ("200400"), periodKey (p2)));
    QVERIFY (!countIsStale (QStringLiteral ("200400"), QString {}));    // periodo sconosciuto: si lascia com'e'
    QVERIFY (countIsStale (QString {}, periodKey (p2)));               // nessuna riga dall'avvio
    QDateTime const midnight {QDate {2026, 12, 17}, QTime {0, 0, 15}, Qt::UTC};
    QCOMPARE (periodKey (midnight), QStringLiteral ("000015"));
    QDateTime const ft4 {QDate {2026, 12, 16}, QTime {20, 0, 7, 500}, Qt::UTC};
    QCOMPARE (periodKey (ft4), QStringLiteral ("200007"));             // FT4: secondi troncati come nelle righe
    QCOMPARE (periodKey (QDateTime {}), QString {});
  }
};

QTEST_GUILESS_MAIN (TestNbmStatoSpie)
#include "test_nbm_stato_spie.moc"
