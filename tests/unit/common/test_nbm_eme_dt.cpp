// IC8TEM-Claude (11/12, voce 192 = proposta Q12 di studi/PROPOSTE-Q65.md): «DT?» sulle decodifiche EME aiutate
// con DT lontano dal ritardo della Luna, in Q65 e JT65 (solo logica, widgets/NbmEmeDt.hpp).
#include <QTest>

#include "widgets/NbmEmeDt.hpp"

#include <limits>

class TestNbmEmeDt : public QObject
{
  Q_OBJECT

private slots:
  void active_only_q65_jt65_with_eme_delay ()
  {
    using nbm::emedt::active;
    QVERIFY (active ("Q65", true, true));
    QVERIFY (active ("JT65", true, true));
    QVERIFY (!active ("Q65", true, false));      // senza ritardo EME: ionoscatter, aircraft scatter
    QVERIFY (!active ("Q65", false, true));
    QVERIFY (!active ("FT8", true, true));
    QVERIFY (!active ("JT4", true, true));
  }

  void assisted_tags ()
  {
    using nbm::emedt::assisted;
    QVERIFY (assisted ("1200 -26  0.3 1000 :  IK0TST K1JT FN20            q3"));
    QVERIFY (assisted ("1200 -26  0.3 1000 :  IK0TST K1JT FN20            q2*"));
    QVERIFY (assisted ("1200 -26  0.3 1000 :  IK0TST K1JT FN20            q3#"));
    QVERIFY (assisted ("1200 -27 -0.4  950 #  CQ DL7APA JO62              d5"));
    QVERIFY (assisted ("1200 -27 -0.4  950 #  CQ DL7APA JO62              d*3"));
    QVERIFY (assisted ("1200 -27 -0.4  950 #  CQ DL7APA JO62              a12"));
    QVERIFY (!assisted ("1200 -23  0.2 1000 :  CQ W3SZ FN20                q0"));
    QVERIFY (!assisted ("1200 -27 -0.4  950 #  CQ DL7APA JO62              f"));
    QVERIFY (!assisted ("1200 -27 -0.4  950 #  CQ DL7APA JO62              f3"));
    QVERIFY (!assisted ("1200 -27  2.4  950 #  CQ D5ABC JO62"));      // nominativi in maiuscolo, mai sigle
  }

  void suspicious_only_far_from_moon_delay ()
  {
    using nbm::emedt::suspicious;
    QString const q3 {"1200 -26  x   1000 :  IK0TST K1JT FN20            q3"};
    QVERIFY (!suspicious (true, q3, 2.5));
    QVERIFY (!suspicious (true, q3, 1.4));        // orologio indietro di ~1 s: ancora plausibile
    QVERIFY (!suspicious (true, q3, 3.6));
    QVERIFY (suspicious (true, q3, 0.3));         // falso picco (Primer EME a microonde p.13)
    QVERIFY (suspicious (true, q3, 4.0));
    QVERIFY (!suspicious (false, q3, 0.3));       // fuori dall'EME niente
    QVERIFY (!suspicious (true, "1200 -23  0.2 1000 :  CQ W3SZ FN20  q0", 0.2));   // senza aiuti: niente
    QVERIFY (!suspicious (true, q3, std::numeric_limits<double>::quiet_NaN ()));
  }
};

QTEST_GUILESS_MAIN (TestNbmEmeDt)
#include "test_nbm_eme_dt.moc"
