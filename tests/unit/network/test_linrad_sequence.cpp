// IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): prove dei pacchetti persi
// nella ricezione dalla rete di MAP65 e QMAP (Network/LinradSequence.hpp)
#include <QtTest>
#include "Network/LinradSequence.hpp"

class TestLinradSequence : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void counts_the_missing_packets ()
  {
    LinradSequence s;
    std::uint16_t b = 65500;                              // si passa dallo zero nel mezzo
    for (int i = 0; i < 100; ++i) QCOMPARE (s.missing (b++), 0);
    b += 5;
    QCOMPARE (s.missing (b++), 5);
    QCOMPARE (s.missing (b++), 0);
  }

  void ignores_repeated_and_late_packets ()
  {
    LinradSequence s;
    std::uint16_t b = 10;
    for (int i = 0; i < 100; ++i) s.missing (b++);
    QCOMPARE (s.missing (std::uint16_t (b - 1)), -1);     // ripetuto
    QCOMPARE (s.missing (std::uint16_t (b - 3)), -1);     // arrivato in ritardo
    QCOMPARE (s.missing (b), 0);
  }

  // chi non numera i pacchetti come Linrad (sempre lo stesso numero, o a due a due) si riceve come prima
  void leaves_other_numberings_alone ()
  {
    LinradSequence fixed;
    for (int i = 0; i < 300; ++i) QCOMPARE (fixed.missing (7), 0);
    LinradSequence twos;
    for (int i = 0; i < 300; ++i) QCOMPARE (twos.missing (std::uint16_t (2 * i)), 0);
  }

  void restart_of_the_sender ()
  {
    LinradSequence s;
    std::uint16_t b = 40000;
    for (int i = 0; i < 100; ++i) s.missing (b++);
    QVERIFY (s.missing (0) > 0);                          // riparte da zero: sembra un buco lungo...
    QCOMPARE (LinradSequence::fill (25000, 10000, 174, 96000, 950000), 112);   // ...ma non si va oltre l'orologio
    QCOMPARE (s.missing (1), 0);
    s.reset ();
    QCOMPARE (s.missing (30000), 0);
  }

  // MAP65 e QMAP aperti, si chiude NBMODES e parte un programma che manda sempre lo stesso numero: dopo un secondo si torna
  // a ricevere (prima si restava sordi per sempre)
  void another_sender_with_a_fixed_number ()
  {
    LinradSequence s;
    std::uint16_t b = 100;
    for (int i = 0; i < 100; ++i) s.missing (b++);
    int refused = 0;
    for (int i = 0; i < 2000; ++i) refused += s.missing (150) < 0;
    QVERIFY2 (refused >= 500 && refused < 560, qPrintable (QString::number (refused)));
  }

  // il programma fermo due secondi a cavallo del minuto: quello che era in coda non sposta il minuto nuovo
  void queue_from_the_minute_before ()
  {
    int k = 0;
    for (int i = 0; i < 1100; ++i)                        // due secondi di pacchetti letti in un colpo, un secondo dopo lo zero
      if (!LinradSequence::early (1000, 96000, k)) k += 174;
    QVERIFY2 (k >= 120000 && k < 120400, qPrintable (QString::number (k)));      // un quarto di secondo avanti, non uno
    QVERIFY (!LinradSequence::early (0, 96000, 0));
    QVERIFY (!LinradSequence::early (30000, 96000, 30 * 96000 + 9600));
    QVERIFY (LinradSequence::early (30000, 96000, 31 * 96000));
  }

  void fill_stops_at_the_clock ()
  {
    QCOMPARE (LinradSequence::fill (3, 10000, 174, 96000, 900000), 3);
    QCOMPARE (LinradSequence::fill (3, 10000, 174, 96000, 970000), 0);        // gia' avanti sull'orologio
    QCOMPARE (LinradSequence::fill (0, 10000, 174, 96000, 0), 0);
    QCOMPARE (LinradSequence::fill (-1, 10000, 174, 96000, 0), 0);
  }
};

QTEST_GUILESS_MAIN (TestLinradSequence)
#include "test_linrad_sequence.moc"
