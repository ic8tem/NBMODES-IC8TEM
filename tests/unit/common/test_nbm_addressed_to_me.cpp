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
    // voce 702: prefisso lungo quanto il nominativo
    QCOMPARE (nbm::addressBase ("VP2V/WE9G"), QString {"WE9G"});
    QCOMPARE (nbm::addressBase ("<DU3/W6QT>"), QString {"W6QT"});
    QCOMPARE (nbm::addressBase ("K1A/QRP"), QString {"K1A"});
    QCOMPARE (nbm::addressBase ("IC8TEM/P"), QString {"IC8TEM"});
    QVERIFY (nbm::addressedToMe ("WE9G K1ABC -10", "VP2V/WE9G"));
    QVERIFY (nbm::addressedToMe ("<VP2V/WE9G> K1ABC -10", "VP2V/WE9G"));
    QVERIFY (nbm::addressedToMe ("K1ABC RR73; WE9G <KH1Z> -10", "VP2V/WE9G"));
    QVERIFY (!nbm::addressedToMe ("VP2V/W1AW K1ABC -10", "VP2V/WE9G"));   // un altro della stessa spedizione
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
    same (dual, "IU0XBI", "IU0XBI <4S7KKG> RR73");
    same (dual, "S54E/P", "S54E <4S7KKG> -14");
    // revisione: un DX dal nominativo speciale fuori dalle <> diventa un testo libero e la sequenza non lo segue
    same ("SP2LQR RR73; IC8TEM <EM35UARL> -04", "IC8TEM", "IC8TEM <EM35UARL> -04");
    same ("IC8TEM RR73; SP2LQR <VP2V/WE9G> -04", "IC8TEM", "IC8TEM <VP2V/WE9G> RR73");
    same (dual, "4S7KKG", {});                                    // sono io che trasmetto
    same (dual, "IK0NHT", {});
    same (dual, "", {});
    same ("IU0XBI RR73; S54E <...> -14", "IU0XBI", "IU0XBI ... RR73");
    same ("<9A/IK0NHT> RR73; S54E <4S7KKG> -14", "IK0NHT", "<9A/IK0NHT> <4S7KKG> RR73");
    same ("<...> RR73; IC8TEM <A33AA> -08", "IC8TEM", "IC8TEM <A33AA> -08");   // l'altra stazione non e' risolta
    same ("IU0XBI 4S7KKG RR73", "IU0XBI", {});                    // messaggio normale: non si tocca
    // il mio prefisso e' lungo quanto il nominativo: nella riga doppia c'e' solo il nominativo
    same ("WE9G RR73; K1ABC <A33AA> -12", "VP2V/WE9G", "WE9G <A33AA> RR73");
    same ("K1ABC RR73; WE9G <A33AA> -12", "VP2V/WE9G", "WE9G <A33AA> -12");
    same ("K1ABC RR73; W1AW <A33AA> -12", "VP2V/WE9G", {});
    same ("K1ABC RR73; HB9 <A33AA> -12", "HB9/IC8TEM", {});       // un prefisso corto non e' il mio nominativo
    // «?» del motore sensibile, ultimo carattere del testo
    QCOMPARE (nbm::dualLineForMe (head + dual.leftJustified (36) + "? a2", "S54E"), head + QString {"S54E <4S7KKG> -14"}.leftJustified (36) + "? a2");
    QCOMPARE (nbm::dualLineForMe (head + dual, "IU0XBI").trimmed (), head + "IU0XBI <4S7KKG> RR73");
    // solo il messaggio, come lo guarda la fase tardiva prima degli elenchi dei nominativi
    QVERIFY (!nbm::dualLineForMe ("IC8TEM RR73; OH4JFN <A33AA> -18         a8 (L)", "IC8TEM/P").isEmpty ());
    QVERIFY (nbm::dualLineForMe ("UN7GBX RR73; OH4JFN <A33AA> -18         a8 (L)", "IC8TEM").isEmpty ());
  }
};

QTEST_APPLESS_MAIN (TestNbmAddressedToMe)
#include "test_nbm_addressed_to_me.moc"
