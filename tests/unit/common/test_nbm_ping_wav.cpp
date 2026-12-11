// IC8TEM-Claude (6/12, voce 9a): spezzoni WAV dei ping MSK144 decodificati.
#include <QtTest>
#include "widgets/NbmPingWav.hpp"

// IC8TEM-Claude (11/12, voce 182): istante UTC in ms per le prove del nome del WAV
static qint64 utcMs (int y, int mo, int d, int h, int mi, int s, int ms = 0)
{
  return QDateTime {QDate {y, mo, d}, QTime {h, mi, s, ms}, Qt::UTC}.toMSecsSinceEpoch ();
}

class TestNbmPingWav : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void one_ping_is_five_seconds ()
  {
    auto const s = nbm::pingSlices ({7.3}, 12000, 30 * 12000);
    QCOMPARE (s.size (), 1);
    QCOMPARE (s[0].first, int (std::floor (6.3 * 12000)));   // voce 148: 1 s prima, 4 s dopo
    QCOMPARE (s[0].first + s[0].count, int (std::ceil (11.3 * 12000)));
    QCOMPARE (s[0].t, 7.3);
  }

  void close_decodes_share_one_file ()
  {
    // due righe dello stesso ping (W e M della doppia passata) e un ping lontano, in ordine sparso
    auto const s = nbm::pingSlices ({20.0, 7.3, 7.6}, 12000, 30 * 12000);
    QCOMPARE (s.size (), 2);
    QCOMPARE (s[0].t, 7.3);
    QCOMPARE (s[0].first + s[0].count, int (std::ceil (11.6 * 12000)));
    QCOMPARE (s[1].t, 20.0);
  }

  void clipped_at_the_edges ()
  {
    auto const s = nbm::pingSlices ({0.1, 29.5}, 12000, 30 * 12000);
    QCOMPARE (s.size (), 2);
    QCOMPARE (s[0].first, 0);
    QCOMPARE (s[1].first + s[1].count, 30 * 12000);
    QCOMPARE (s[0].count, 5 * 12000);   // voce 148: al bordo restano 5 s (JT6M vuole almeno 3,9 s)
    QCOMPARE (s[1].count, 5 * 12000);
  }

  // IC8TEM-Claude (11/12, voce 182): nome del WAV di fine periodo
  void wav_name_end_of_period ()
  {
    // salvataggio al 92% e alla fine del periodo 16:16:30 (T/R 30 s): nome del periodo in corso
    QCOMPARE (nbm::wavPeriodName (utcMs (2026, 12, 9, 16, 16, 57, 600), 30.0), QString {"261209_161630"});
    QCOMPARE (nbm::wavPeriodName (utcMs (2026, 12, 9, 16, 16, 59, 985), 30.0), QString {"261209_161630"});
    // salvataggio in ritardo, dopo il cambio di periodo (meno di meta' periodo): ancora il periodo appena finito
    QCOMPARE (nbm::wavPeriodName (utcMs (2026, 12, 9, 16, 17, 0, 40), 30.0), QString {"261209_161630"});
    QCOMPARE (nbm::wavPeriodName (utcMs (2026, 12, 9, 16, 17, 14, 999), 30.0), QString {"261209_161630"});
    // da meta' periodo in poi: il periodo in corso (come WSJT-X)
    QCOMPARE (nbm::wavPeriodName (utcMs (2026, 12, 9, 16, 17, 15, 0), 30.0), QString {"261209_161700"});
  }

  void wav_name_short_periods ()
  {
    // T/R 15, 10, 5 s: salvataggio al 92% e subito dopo la fine
    QCOMPARE (nbm::wavPeriodName (utcMs (2026, 12, 7, 15, 39, 28, 800), 15.0), QString {"261207_153915"});
    QCOMPARE (nbm::wavPeriodName (utcMs (2026, 12, 7, 15, 39, 30, 100), 15.0), QString {"261207_153915"});
    QCOMPARE (nbm::wavPeriodName (utcMs (2026, 12, 7, 15, 39, 19, 200), 10.0), QString {"261207_153910"});
    QCOMPARE (nbm::wavPeriodName (utcMs (2026, 12, 7, 15, 39, 24, 600), 5.0), QString {"261207_153920"});
    QCOMPARE (nbm::wavPeriodName (utcMs (2026, 12, 7, 15, 39, 25, 200), 5.0), QString {"261207_153920"});
  }

  void wav_name_clock_correction ()
  {
    // il difetto vero: PC indietro di 2,5 s (correzione voce 2 di -2,5 s). Il periodo corretto 15:39:20-25 (T/R 5 s)
    // si salva al 92% = 15:39:24.600 corretto; l'orologio grezzo del PC segna 15:39:22.100, prima di meta' periodo:
    // la regola sull'orologio grezzo dava il periodo prima (153915), quella sull'orologio corretto il periodo giusto
    qint64 const corrected = utcMs (2026, 12, 7, 15, 39, 24, 600);
    qint64 const pc = corrected - 2500;
    QCOMPARE (nbm::wavPeriodName (pc, 5.0), QString {"261207_153915"});          // prima (orologio grezzo): sbagliato
    QCOMPARE (nbm::wavPeriodName (corrected, 5.0), QString {"261207_153920"});   // ora (orologio corretto)
  }

  void wav_name_midnight ()
  {
    // periodo 23:59:30 salvato dopo la mezzanotte UTC: data del giorno prima
    QCOMPARE (nbm::wavPeriodName (utcMs (2026, 12, 10, 0, 0, 0, 200), 30.0), QString {"261209_235930"});
    QCOMPARE (nbm::wavPeriodName (utcMs (2026, 12, 9, 23, 59, 59, 900), 30.0), QString {"261209_235930"});
    QCOMPARE (nbm::wavPeriodName (utcMs (2026, 12, 10, 0, 0, 29, 900), 30.0), QString {"261210_000000"});
  }

  void wav_name_same_as_wsjtx_rule ()
  {
    // sull'orologio giusto la regola nuova da' lo stesso nome della vecchia (secondi interi, n < T/2 -> n + T),
    // per ogni istante di due minuti a passi di 0,1 s e per T/R 5, 10, 15, 30 s
    for (double const tr : {5.0, 10.0, 15.0, 30.0})
      for (qint64 ms = utcMs (2026, 12, 9, 16, 16, 0); ms < utcMs (2026, 12, 9, 16, 18, 0); ms += 100)
        {
          auto const now = QDateTime::fromMSecsSinceEpoch (ms, Qt::UTC);
          int n = int (std::fmod (double (now.time ().second ()), tr));
          if (n < tr / 2) n = n + int (tr);
          QCOMPARE (nbm::wavPeriodName (ms, tr), now.addSecs (-n).toString ("yyMMdd_hhmmss"));
        }
  }

  void nothing_to_save ()
  {
    QVERIFY (nbm::pingSlices ({}, 12000, 360000).isEmpty ());
    QVERIFY (nbm::pingSlices ({-1.0}, 12000, 360000).isEmpty ());
    QVERIFY (nbm::pingSlices ({40.0}, 12000, 360000).isEmpty ());   // oltre l'audio disponibile
    QVERIFY (nbm::pingSlices ({5.0}, 12000, 0).isEmpty ());
  }
};

QTEST_GUILESS_MAIN (TestNbmPingWav)
#include "test_nbm_ping_wav.moc"
