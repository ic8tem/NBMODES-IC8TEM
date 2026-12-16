#include <QtTest>
#include "widgets/NbmAddressedToMe.hpp"

class TestNbmAddressedToMe : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void messages ()
  {
    QVERIFY (nbm::addressedToMe ("IU1TKT M0ZJB JO02", "IU1TKT"));
    QVERIFY (nbm::addressedToMe ("<IU1TKT> RA4HG -16", "IU1TKT"));
    QVERIFY (nbm::addressedToMe ("IU1TKT/P IC8TEM R-05", "iu1tkt"));
    QVERIFY (nbm::addressedToMe ("IU1TKT IC8TEM 73", "IU1TKT/P"));
    QVERIFY (nbm::addressedToMe ("K1ABC RR73; IU1TKT <KH1Z> -10", "IU1TKT"));
    QVERIFY (nbm::addressedToMe ("TU; IU1TKT K1ABC R 579 MA", "IU1TKT/P"));
    QVERIFY (!nbm::addressedToMe ("K1ABC RR73; W1AW <KH1Z> -10", "IU1TKT"));
    QVERIFY (!nbm::addressedToMe ("CQ IU1TKT JN35", "IU1TKT"));
    QVERIFY (!nbm::addressedToMe ("M0ZJB IU1TKT -10", "IU1TKT"));   // sono io che chiamo
    QVERIFY (!nbm::addressedToMe ("IU1TKT", "IU1TKT"));
    QVERIFY (!nbm::addressedToMe ("IU1TKT M0ZJB JO02", ""));
  }
};

QTEST_APPLESS_MAIN (TestNbmAddressedToMe)
#include "test_nbm_addressed_to_me.moc"
