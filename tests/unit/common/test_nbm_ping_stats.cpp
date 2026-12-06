// IC8TEM-Claude (6/12, voce 9d): ping del periodo MS (decodificati o no) e statistica della sessione.
#include <QtTest>
#include "widgets/NbmPingStats.hpp"

using nbm::PingSeg;

class TestNbmPingStats : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void decoded_with_margin ()
  {
    PingSeg const s {7.0, 7.4, 12.0, 1500.0};
    QVERIFY (nbm::pingDecoded (s, {7.2}));
    QVERIFY (nbm::pingDecoded (s, {6.6}));    // trama che comincia poco prima del tratto sopra soglia
    QVERIFY (nbm::pingDecoded (s, {7.8}));
    QVERIFY (!nbm::pingDecoded (s, {8.0}));
    QVERIFY (!nbm::pingDecoded (s, {}));
  }

  void session_counts ()
  {
    nbm::PingSessionStats st;
    st.addPeriod ({{3.0, 3.2, 8.0, 0}, {10.0, 11.0, 15.0, 0}}, {10.1, 10.4});   // 2 ping, 1 decodificato, 2 righe
    st.addPeriod ({}, {});                                                    // periodo vuoto: non conta
    st.addPeriod ({{20.0, 20.1, 6.0, 0}}, {});                                // ping non decodificato
    QCOMPARE (st.periods, 2);
    QCOMPARE (st.pings, 3);
    QCOMPARE (st.decodedPings, 1);
    QCOMPARE (st.decodes, 2);
    QCOMPARE (st.percentDecoded (), 33);
    QCOMPARE (st.averageMs (), (200 + 1000 + 100) / 3);
    QCOMPARE (st.longestMs, 1000);
    QCOMPARE (st.bestDb, 15.0);
  }

  void empty_session ()
  {
    nbm::PingSessionStats st;
    QCOMPARE (st.percentDecoded (), 0);
    QCOMPARE (st.averageMs (), 0);
  }
};

QTEST_GUILESS_MAIN (TestNbmPingStats)
#include "test_nbm_ping_stats.moc"
