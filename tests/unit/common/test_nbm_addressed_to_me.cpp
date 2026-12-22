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

  // voce 643: della riga doppia di una DXpedition resta il messaggio per me, coi segni nelle loro colonne
  void dualLine ()
  {
    auto const head = QStringLiteral ("092530 -18  0.1  251 ~  ");
    auto const line = [&] (QString const& text, QString const& mark) {return head + text.leftJustified (38) + mark;};
    auto const dual = QStringLiteral ("IU0XBI RR73; S54E <4S7KKG> -14");
    auto const same = [&] (QString const& text, QString const& me, QString const& mine) {
        for (auto const& mark : {"", "(L)", "a7 (L)"})
          QCOMPARE (nbm::dualLineForMe (line (text, mark), me), mine.isEmpty () ? QString {} : line (mine, mark));
      };
    same (dual, "IU0XBI", "IU0XBI 4S7KKG RR73");
    same (dual, "S54E/P", "S54E 4S7KKG -14");
    same (dual, "4S7KKG", {});                                    // sono io che trasmetto
    same (dual, "IK0NHT", {});
    same (dual, "", {});
    same ("IU0XBI RR73; S54E <...> -14", "IU0XBI", "IU0XBI ... RR73");
    same ("<9A/IK0NHT> RR73; S54E <4S7KKG> -14", "IK0NHT", "<9A/IK0NHT> 4S7KKG RR73");
    same ("IU0XBI 4S7KKG RR73", "IU0XBI", {});                    // messaggio normale: non si tocca
    // «?» del motore sensibile, ultimo carattere del testo
    QCOMPARE (nbm::dualLineForMe (head + dual.leftJustified (36) + "? a2", "S54E"), head + QString {"S54E 4S7KKG -14"}.leftJustified (36) + "? a2");
    QCOMPARE (nbm::dualLineForMe (head + dual, "IU0XBI").trimmed (), head + "IU0XBI 4S7KKG RR73");
  }
};

QTEST_APPLESS_MAIN (TestNbmAddressedToMe)
#include "test_nbm_addressed_to_me.moc"
