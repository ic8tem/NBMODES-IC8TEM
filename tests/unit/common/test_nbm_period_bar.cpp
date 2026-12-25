// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (19/12, voce 527, IT9SVJ: «la barra di avanzamento dei secondi appaia in tutte le gui, con il timeout
// di conteggio»): i conti della barra del periodo (widgets/NbmPeriodBar.hpp), uguali in tutte le viste. Prova che:
//  - il conto alla rovescia va da ceil(periodo) a 1 e non scrive mai «0 s», in FT4 (7,5 s), FT8 (15 s), MSK144
//    (15 e 30 s) e Q65 (30, 60, 120, 300 s);
//  - pari e dispari si alternano anche a mezzanotte UTC; «mio periodo» segue Tx pari/1o;
//  - la barra avanza da 0 a 1000 e in FT8 cambia scritta una volta al secondo (si ridisegna solo allora: PC vecchi; in
//    FT4 due, perche' i secondi che restano cambiano a x,5 e l'ora a x,0, come gia' nella 1.11.0);
//  - periodo 0 (all'avvio, prima del modo) vale 15 s come prima; i colori sono quelli della vista normale.
#include <QtTest>
#include <QSet>
#include "widgets/NbmPeriodBar.hpp"

namespace pb = nbm::periodbar;

class TestNbmPeriodBar : public QObject
{
  Q_OBJECT

private slots:
  void countdown_data ()
  {
    QTest::addColumn<double> ("period");
    QTest::addColumn<int> ("first");   // secondi scritti all'inizio del periodo
    QTest::newRow ("FT4 7,5 s") << 7.5 << 8;
    QTest::newRow ("FT8 15 s") << 15.0 << 15;
    QTest::newRow ("MSK144 15 s") << 15.0 << 15;
    QTest::newRow ("MSK144 30 s") << 30.0 << 30;
    QTest::newRow ("Q65 60 s") << 60.0 << 60;
    QTest::newRow ("Q65 120 s") << 120.0 << 120;
    QTest::newRow ("Q65 300 s") << 300.0 << 300;
  }

  // a passi di 100 ms in due periodi interi: i secondi scendono, mai sotto 1, mai sopra l'inizio; la barra sale
  void countdown ()
  {
    QFETCH (double, period);
    QFETCH (int, first);
    qint64 const perMs = qint64 (period * 1000);
    qint64 const base = qint64 (1734600000000LL / perMs) * perMs;   // inizio di un periodo (19/12/2024 circa)
    auto const s0 = pb::compute (base, period, true);
    QCOMPARE (s0.left, first);
    QCOMPARE (s0.value, 0);
    int prevLeft = s0.left, prevValue = -1;
    qint64 prevIndex = s0.index;
    QSet<int> seen;
    for (qint64 t = base; t < base + 2 * perMs; t += 100)
      {
        auto const s = pb::compute (t, period, true);
        QVERIFY2 (s.left >= 1 && s.left <= first, qPrintable (QStringLiteral ("t=%1 left=%2").arg (t - base).arg (s.left)));
        QVERIFY (s.value >= 0 && s.value <= 1000);
        if (s.index == prevIndex)
          {
            QVERIFY (s.left <= prevLeft);    // dentro il periodo scende soltanto
            QVERIFY (s.value >= prevValue);  // e la barra sale soltanto
          }
        else
          {
            QCOMPARE (s.index, prevIndex + 1);
            QCOMPARE (s.left, first);        // periodo nuovo: riparte dall'inizio
            QVERIFY (s.even != pb::compute (t - 100, period, true).even);
          }
        if (s.index == s0.index) seen.insert (s.left);
        prevLeft = s.left;
        prevValue = s.value;
        prevIndex = s.index;
      }
    // ogni secondo da «first» a 1 compare (conto alla rovescia senza buchi)
    for (int k = 1; k <= first; ++k) QVERIFY2 (seen.contains (k), qPrintable (QStringLiteral ("manca %1 s").arg (k)));
    // nell'ultimo decimo di secondo «1 s», non «0 s»
    QCOMPARE (pb::compute (base + perMs - 1, period, true).left, 1);
  }

  void ft4_half_seconds ()
  {
    // FT4: i periodi iniziano a 0 / 7,5 / 15 / 22,5 s del minuto. 7,0 s dopo l'inizio resta mezzo secondo: «1 s»
    qint64 const minute = 1734600000000LL / 60000 * 60000;
    auto const a = pb::compute (minute + 7000, 7.5, true);
    QCOMPARE (a.left, 1);
    QVERIFY (a.even);
    auto const b = pb::compute (minute + 7500, 7.5, true);
    QVERIFY (!b.even);
    QCOMPARE (b.left, 8);
    QCOMPARE (pb::compute (minute + 7500 + 3700, 7.5, true).left, 4);   // restano 3,8 s
  }

  void midnight ()
  {
    // 86400 s / 15 s = 5760 periodi (pari): l'ultimo del giorno e' dispari, il primo del giorno dopo pari
    qint64 const day = 1734566400000LL;   // una mezzanotte UTC
    auto const last = pb::compute (day - 1, 15.0, true);
    auto const firstNext = pb::compute (day, 15.0, true);
    QVERIFY (!last.even);
    QVERIFY (firstNext.even);
    QCOMPARE (firstNext.index, qint64 (0));
    QCOMPARE (last.left, 1);
    // anche in FT4 (11520 periodi) e Q65 300 s (288 periodi)
    QVERIFY (!pb::compute (day - 1, 7.5, true).even);
    QVERIFY (!pb::compute (day - 1, 300.0, true).even);
  }

  void mine_follows_tx_first ()
  {
    qint64 const minute = 1734600000000LL / 60000 * 60000;
    // Tx pari/1o acceso: il mio e' il periodo pari (00 e 30 in FT8)
    QVERIFY (pb::compute (minute + 1000, 15.0, true).mine);
    QVERIFY (!pb::compute (minute + 16000, 15.0, true).mine);
    // spento: il mio e' il dispari (15 e 45)
    QVERIFY (!pb::compute (minute + 1000, 15.0, false).mine);
    QVERIFY (pb::compute (minute + 16000, 15.0, false).mine);
  }

  void one_text_change_per_second ()
  {
    // la scritta (ora e secondi che restano) cambia una volta al secondo: il timer di 200 ms ridisegna solo allora
    qint64 const base = 1734600000000LL / 15000 * 15000;
    int changes = 0;
    QString prev;
    for (qint64 t = base; t < base + 15000; t += 200)
      {
        auto const s = pb::compute (t, 15.0, true);
        QString const text = QStringLiteral ("%1|%2").arg (t / 1000).arg (s.left);
        if (text != prev) ++changes;
        prev = text;
      }
    QCOMPARE (changes, 15);
  }

  void zero_period_is_fifteen ()
  {
    auto const s = pb::compute (1734600000000LL / 15000 * 15000, 0.0, true);
    QCOMPARE (s.left, 15);
    QCOMPARE (pb::compute (1734600000000LL / 15000 * 15000, -1.0, true).left, 15);
  }

  // voce 786, DK5EW: «it should stay green in active TX/RX session in RX mode»
  void greenInSession ()
  {
    QVERIFY (pb::green (false, true, true));     // Abilita TX acceso, ascolto l'altro: verde
    QVERIFY (pb::green (true, true, true));
    QVERIFY (!pb::green (false, true, false));   // monitor spento: non si riceve
    QVERIFY (!pb::green (false, false, true));   // solo ascolto: come prima, verde solo il mio periodo
    QVERIFY (pb::green (true, false, true));
    // Q65-60, TX nel secondo periodo: nel primo minuto non e' il mio, ma in sessione resta verde
    auto const s = pb::compute (30000, 60.0, false);
    QVERIFY (!s.mine);
    QCOMPARE (QString {pb::color (false, pb::green (s.mine, true, true), true)}, QStringLiteral ("#2e9e48"));
    QCOMPARE (QString {pb::color (true, pb::green (s.mine, true, true), true)}, QStringLiteral ("#d93025"));
  }

  void colors ()
  {
    QCOMPARE (QString {pb::color (true, true, false)}, QStringLiteral ("#d93025"));    // in TX rosso, sempre
    QCOMPARE (QString {pb::color (true, false, true)}, QStringLiteral ("#d93025"));
    QCOMPARE (QString {pb::color (false, true, false)}, QStringLiteral ("#2e9e48"));   // mio periodo verde
    QCOMPARE (QString {pb::color (false, true, true)}, QStringLiteral ("#2e9e48"));
    QCOMPARE (QString {pb::color (false, false, false)}, QStringLiteral ("#9aa0a6"));  // ascolto grigio
    QCOMPARE (QString {pb::color (false, false, true)}, QStringLiteral ("#56607a"));   // piu' scuro sui temi scuri
  }
};

QTEST_GUILESS_MAIN (TestNbmPeriodBar)
#include "test_nbm_period_bar.moc"
