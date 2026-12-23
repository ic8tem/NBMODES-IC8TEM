// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (4/12, prove simulate): allarme risorse (nbm::ResourceAlarm) alimentato con sequenze
// simulate di misure ogni 10 s. Solo logica: nessuna misura vera dei processi, niente radio, niente rete.
#include <QtTest>

#include <QList>
#include <QStringList>

#include "widgets/NbmResources.hpp"

namespace
{
  // IC8TEM-Claude (4/12, prove simulate): righe di un tipo dato (ALLARME o rientrato) per una risorsa
  int countLines (QStringList const& lines, QString const& kind, QString const& what)
  {
    int n = 0;
    for (auto const& l : lines)
      if (l.contains (kind) && l.contains (QStringLiteral (": %1 al ").arg (what))) ++n;
    return n;
  }

  // IC8TEM-Claude (4/12, prove simulate): evento registrato con l'indice della misura che lo ha prodotto
  struct Event
  {
    int sample;
    QString line;
  };

  // IC8TEM-Claude (4/12, prove simulate): passa una sequenza all'allarme e raccoglie gli eventi
  QList<Event> feed (nbm::ResourceAlarm & alarm, QList<nbm::ResourceShare> const& seq, int firstIndex = 0)
  {
    QList<Event> out;
    for (int i = 0; i < seq.size (); ++i)
      for (auto const& l : alarm.update (seq[i]))
        out << Event {firstIndex + i, l};
    return out;
  }

  QStringList linesOf (QList<Event> const& ev)
  {
    QStringList l;
    for (auto const& e : ev) l << e.line;
    return l;
  }

  // IC8TEM-Claude (4/12, prove simulate): periodo FT8 di 15 s su un PC a 2 nuclei. Il decoder lavora 3 s al
  // 100% di un nucleo (= 50% del PC) a partire dal secondo 'decStart' di ogni periodo; 'base' è il carico
  // fisso del programma. Ogni misura (10 s) è la media del carico secondo per secondo nel suo intervallo,
  // come fa la lettura del tempo CPU fra due campioni
  QList<nbm::ResourceShare> ft8Bursts (int samples, double base, int decStart, bool decoder = true,
                                       int t0 = 0, double ram = 10.)
  {
    QList<nbm::ResourceShare> seq;
    for (int k = 0; k < samples; ++k)
      {
        double busy = 0;
        for (int s = 0; s < 10; ++s)
          {
            int const t = t0 + 10 * k + s;
            int const inPeriod = ((t % 15) - decStart + 15) % 15;
            busy += base + (decoder && inPeriod < 3 ? 50. : 0.);
          }
        nbm::ResourceShare r;
        r.ramPct = ram;
        r.cpuPct = busy / 10.;
        seq << r;
      }
    return seq;
  }

  nbm::ResourceShare share (double ram, double cpu)
  {
    nbm::ResourceShare r;
    r.ramPct = ram;
    r.cpuPct = cpu;
    return r;
  }
}

class TestNbmResourcesSim
  : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  // IC8TEM-Claude (4/12, prove simulate): soglie e finestra come documentate (30/25%, 6 misure = 60 s)
  void constantsMatchDocumentation ()
  {
    QCOMPARE (nbm::ResourceAlarm::kOn, 30.);
    QCOMPARE (nbm::ResourceAlarm::kOff, 25.);
    QCOMPARE (nbm::ResourceAlarm::kWindow, 6);
  }

  // IC8TEM-Claude (4/12, prove simulate): carico fisso al 20% per un'ora (360 misure), la prima senza CPU
  // (serve una seconda lettura): nessuna riga, allarmi spenti, media 20%
  void steadyTwentyPercentIsSilent ()
  {
    nbm::ResourceAlarm alarm;
    QList<nbm::ResourceShare> seq;
    seq << share (20., -1.);
    for (int i = 1; i < 360; ++i) seq << share (20., 20.);
    auto const ev = feed (alarm, seq);
    QVERIFY2 (ev.isEmpty (), qPrintable (linesOf (ev).join ('\n')));
    QVERIFY (!alarm.ramOn ());
    QVERIFY (!alarm.cpuOn ());
    QCOMPARE (alarm.average ().ramPct, 20.);
    QCOMPARE (alarm.average ().cpuPct, 20.);
  }

  // IC8TEM-Claude (4/12, prove simulate): niente decisione prima di 60 s, anche con misure altissime
  void noDecisionBeforeFullWindow ()
  {
    nbm::ResourceAlarm alarm;
    for (int i = 0; i < nbm::ResourceAlarm::kWindow - 1; ++i)
      QVERIFY (alarm.update (share (10., 90.)).isEmpty ());
    QVERIFY (!alarm.cpuOn ());
    auto const l = alarm.update (share (10., 90.));
    QCOMPARE (l.size (), 1);
    QVERIFY (l[0].startsWith ("RISORSE ALLARME: CPU al 90.0%"));
    QVERIFY (alarm.cpuOn ());
  }

  // IC8TEM-Claude (4/12, prove simulate): raffiche del decoder FT8 (3 s al 100% di un nucleo su 2 nuclei)
  // sopra un carico fisso del 18%: le singole misure toccano il 33% (sopra il 30%) ma la media su 60 s
  // (4 periodi esatti) resta al 28%: mai un allarme, a ogni fase del decoder nel periodo
  void ft8BurstsBelowThresholdNeverAlarm_data ()
  {
    QTest::addColumn<int> ("decStart");
    for (int p = 0; p < 15; ++p)
      QTest::newRow (qPrintable (QStringLiteral ("decoder al secondo %1").arg (p))) << p;
  }

  void ft8BurstsBelowThresholdNeverAlarm ()
  {
    QFETCH (int, decStart);
    auto const seq = ft8Bursts (360, 18., decStart);
    // le misure singole oscillano: una decisione su una misura sola accenderebbe e spegnerebbe
    double mx = 0, mn = 100;
    for (auto const& s : seq) {mx = qMax (mx, s.cpuPct); mn = qMin (mn, s.cpuPct);}
    QVERIFY (mn < 25.);
    // a ogni fase almeno una raffica cade intera dentro una misura (18% + 15% = 33%)
    QVERIFY2 (mx >= 30., qPrintable (QString::number (mx)));

    nbm::ResourceAlarm alarm;
    auto const ev = feed (alarm, seq);
    QVERIFY2 (ev.isEmpty (), qPrintable (linesOf (ev).join ('\n')));
    QVERIFY (!alarm.cpuOn ());
    QVERIFY (qAbs (alarm.average ().cpuPct - 28.) < 1e-9);
  }

  // IC8TEM-Claude (4/12, prove simulate): stesse raffiche sopra un carico fisso del 22% (media 32%): un solo
  // ALLARME a finestra piena, nessun rientro finché il decoder lavora (le misure scendono al 22%, sotto il
  // 25%, ma la media no); poi il decoder si ferma e il carico va al 5%: un solo rientrato
  void ft8BurstsAboveThresholdOneAlarmOneRecovery_data ()
  {
    QTest::addColumn<int> ("decStart");
    for (int p = 0; p < 15; ++p)
      QTest::newRow (qPrintable (QStringLiteral ("decoder al secondo %1").arg (p))) << p;
  }

  void ft8BurstsAboveThresholdOneAlarmOneRecovery ()
  {
    QFETCH (int, decStart);
    int const busySamples = 180;   // 30 minuti di decodifica
    auto busy = ft8Bursts (busySamples, 22., decStart);
    auto idle = ft8Bursts (60, 5., decStart, false, 10 * busySamples);

    nbm::ResourceAlarm alarm;
    auto ev = feed (alarm, busy);
    QCOMPARE (ev.size (), 1);
    QCOMPARE (ev[0].sample, nbm::ResourceAlarm::kWindow - 1);
    QVERIFY2 (ev[0].line.startsWith ("RISORSE ALLARME: CPU al 32.0% del PC in media negli ultimi 60 s (soglia 30%)"),
              qPrintable (ev[0].line));
    QVERIFY (alarm.cpuOn ());
    QVERIFY (!alarm.ramOn ());

    auto ev2 = feed (alarm, idle, busySamples);
    QCOMPARE (ev2.size (), 1);
    QCOMPARE (countLines (linesOf (ev2), "RISORSE rientrato", "CPU"), 1);
    QVERIFY2 (ev2[0].line.contains ("(sotto il 25%)"), qPrintable (ev2[0].line));
    QVERIFY (!alarm.cpuOn ());
    // il rientro arriva entro 60 s dalla fine della decodifica
    QVERIFY (ev2[0].sample >= busySamples && ev2[0].sample < busySamples + nbm::ResourceAlarm::kWindow);
  }

  // IC8TEM-Claude (4/12, prove simulate): salita lenta dal 20,25% al 35% (+0,5% ogni 10 s), poi fermo al 35%,
  // poi calo netto al 24%. Media dell'ultimo minuto: alla misura k vale 19 + 0,5 k, quindi l'ALLARME arriva
  // alla misura 22 con la media al 30,0% esatto (la soglia è >=), non alla prima misura sopra il 30% (la 20).
  // Dopo il calo la media scende al 25,8% con 5 misure al 24% (ancora sopra il 25%) e al 24,0% con la sesta:
  // un solo rientrato, alla sesta misura al 24%. In mezzo nessun'altra riga
  void slowClimbThenDrop_data ()
  {
    QTest::addColumn<bool> ("ram");
    QTest::newRow ("CPU") << false;
    QTest::newRow ("RAM") << true;
  }

  void slowClimbThenDrop ()
  {
    QFETCH (bool, ram);
    QList<double> values;
    for (int k = 0; k < 30; ++k) values << 20.25 + 0.5 * k;   // 20,25 ... 34,75
    int const climbEnd = values.size ();
    for (int k = 0; k < 20; ++k) values << 35.;
    int const dropAt = values.size ();
    for (int k = 0; k < 60; ++k) values << 24.;

    QList<nbm::ResourceShare> seq;
    for (double v : values) seq << (ram ? share (v, 5.) : share (5., v));
    QString const what = ram ? "RAM" : "CPU";

    int firstAbove = -1;
    for (int i = 0; i < values.size (); ++i) if (values[i] >= 30.) {firstAbove = i; break;}
    QCOMPARE (firstAbove, 20);
    QVERIFY (climbEnd > 22);

    nbm::ResourceAlarm alarm;
    auto const ev = feed (alarm, seq);
    auto const lines = linesOf (ev);
    QCOMPARE (ev.size (), 2);
    QCOMPARE (countLines (lines, "RISORSE ALLARME", what), 1);
    QCOMPARE (countLines (lines, "RISORSE rientrato", what), 1);

    QCOMPARE (ev[0].sample, 22);
    QCOMPARE (ev[0].line, QStringLiteral ("RISORSE ALLARME: %1 al 30.0% del PC in media negli ultimi 60 s (soglia 30%)").arg (what));
    QCOMPARE (ev[1].sample, dropAt + 5);
    QCOMPARE (ev[1].line, QStringLiteral ("RISORSE rientrato: %1 al 24.0% del PC in media negli ultimi 60 s (sotto il 25%)").arg (what));

    QCOMPARE (ram ? alarm.ramOn () : alarm.cpuOn (), false);
    QCOMPARE (ram ? alarm.cpuOn () : alarm.ramOn (), false);
  }

  // IC8TEM-Claude (4/12, prove simulate): misure rumorose attorno alla soglia dopo l'allarme (fra 24% e 31%,
  // media ~27,5%): fra 25% e 30% l'allarme non si spegne e non si riaccende (niente oscillazioni nel verboso)
  void noisyAroundThresholdDoesNotFlap ()
  {
    nbm::ResourceAlarm alarm;
    QList<nbm::ResourceShare> seq;
    for (int i = 0; i < 6; ++i) seq << share (10., 40.);
    // rumore deterministico: 24, 31, 26, 29, 27, 28 ripetuti (media 27,5%)
    static double const noise[] {24., 31., 26., 29., 27., 28.};
    for (int i = 0; i < 300; ++i) seq << share (10., noise[i % 6]);
    auto const ev = feed (alarm, seq);
    QCOMPARE (ev.size (), 1);
    QCOMPARE (countLines (linesOf (ev), "RISORSE ALLARME", "CPU"), 1);
    QVERIFY (alarm.cpuOn ());

    // e partendo da spento lo stesso rumore non accende mai
    nbm::ResourceAlarm quiet;
    QList<nbm::ResourceShare> seq2;
    for (int i = 0; i < 300; ++i) seq2 << share (10., noise[i % 6]);
    QVERIFY (feed (quiet, seq2).isEmpty ());
    QVERIFY (!quiet.cpuOn ());
  }

  // IC8TEM-Claude (22/12, voce 522, dal registro di IW2DNI del 19/12): «MEMORIA: +N MB in <fase>» solo da 50 MB in su
  void memoryStepLine ()
  {
    auto const phase = QStringLiteral ("via completa di CALL3");
    // picco gia' reso alla fine: e' quello che conta
    QCOMPARE (nbm::memoryStepText (812.2, 1057.4, 824.0, phase),
              QStringLiteral ("MEMORIA: +245 MB in via completa di CALL3 (tutto il programma: da 812 a 1057 MB, alla fine 824 MB)"));
    // cresce e resta
    QCOMPARE (nbm::memoryStepText (812., 812., 900., phase),
              QStringLiteral ("MEMORIA: +88 MB in via completa di CALL3 (tutto il programma: da 812 a 900 MB, alla fine 900 MB)"));
    QCOMPARE (nbm::memoryStepText (812., 861.9, 820., phase), QString {});   // sotto la soglia
    QCOMPARE (nbm::memoryStepText (812., 700., 600., phase), QString {});    // scende
    QCOMPARE (nbm::memoryStepText (-1., -1., -1., phase), QString {});       // nessuna misura (Linux)
  }

  // la misura vera: 80 MB presi e resi dentro la fase
  void memoryStepSeesATemporaryPeak ()
  {
    nbm::MemoryStep step {"prova"};
    if (nbm::ownCommitMB () < 0) QSKIP ("qui la memoria impegnata non si misura");
    QCOMPARE (step.text (), QString {});
    {
      QByteArray const big (80 * 1024 * 1024, 'x');
      QCOMPARE (big.at (big.size () / 2), 'x');
      step.sample ();
    }
    auto const text = step.text ();
    QVERIFY2 (text.startsWith (QStringLiteral ("MEMORIA: +")) && text.contains (QStringLiteral (" MB in prova (tutto il programma: da ")), qPrintable (text));
    auto const mb = text.section (QLatin1Char {'+'}, 1).section (QLatin1Char {' '}, 0, 0).toInt ();
    QVERIFY2 (mb >= 75 && mb <= 100, qPrintable (text));
  }
};

QTEST_GUILESS_MAIN (TestNbmResourcesSim)

#include "test_nbm_resources_sim.moc"
