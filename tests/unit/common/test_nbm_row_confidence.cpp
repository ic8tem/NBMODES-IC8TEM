// IC8TEM-Claude (31/12, voce 920): sicurezza della riga nel fumetto (widgets/NbmRowConfidence.hpp), su righe come si leggono in finestra
#include <QtTest>

#include "widgets/NbmJtdxLine.hpp"
#include "widgets/NbmRowConfidence.hpp"

using namespace nbm::rowconf;

class TestNbmRowConfidence final : public QObject
{
  Q_OBJECT

  Q_SLOT void rows_data ()
  {
    QTest::addColumn<QString> ("row");
    QTest::addColumn<int> ("level");
    QTest::addColumn<int> ("why");
    auto add = [] (char const * name, QString const& row, Level l, Why w) {QTest::newRow (name) << row << int (l) << int (w);};
    add ("FT8", "174130  -5  0.1 2868 ~  CQ DJ1SL JO42                         Germania", Level::Sure, Why::Clean);
    add ("FT4", "174137  -5 -0.1 2868 +  CQ DJ1SL JO42                         Germania", Level::Sure, Why::Clean);
    add ("ora e minuti", "1741  -5  0.1 2868 ~  CQ DJ1SL JO42", Level::Sure, Why::Clean);
    add ("a priori", "174130 -18  0.1 2868 ~  IC8TEM DJ1SL -12                      a3  Germania", Level::Good, Why::Priori);
    add ("tardiva", "174130 -21  0.1 2868 ~  CQ DJ1SL JO42                         (L)  Germania", Level::Good, Why::Late);
    add ("tardiva a priori", "174130 -21  0.1 2868 ~  IC8TEM DJ1SL -12                      a7 (L)", Level::Good, Why::PrioriLate);
    add ("dubbia", "174130 -23  0.1 2868 ~  CQ DJ1SL JO42                       ?     Germania", Level::Edge, Why::Question);
    add ("per me senza elenco", "174130 -24  0.1 2868 ~  IC8TEM DJ1SL JO42 [?] Germania a2", Level::Edge, Why::Question);   // voce 938
    add ("per me senza elenco ne' sigla", "174130 -24  0.1 2868 ~  IC8TEM DJ1SL JO42 [?] Germania", Level::Edge, Why::Question);
    // come escono davvero in finestra: spazi unificatori e pallino LoTW davanti alla marca
    for (bool lotw : {false, true})
      {
        auto const shown = [lotw] (char const * tail) {
            return nbm::jtdxLine::style (QStringLiteral ("060522 -24  0.3  815 ~  IC8TEM DJ1SL JO42") + QChar::Nbsp + QLatin1String (tail), lotw).text;
          };
        add (lotw ? "[?] col pallino" : "[?] in finestra", shown ("a2 [?] Germania"), Level::Edge, Why::Question);
        add (lotw ? "[?] col pallino, senza sigla" : "[?] in finestra, senza sigla", shown ("[?] Germania"), Level::Edge, Why::Question);
      }
    add ("dubbia a priori", "174130 -23  0.1 2868 ~  IC8TEM DJ1SL -12                    ? a2", Level::Edge, Why::Question);
    add ("triangolo", QString {"174130 -12  0.1 2868 ~  CQ EO35UARL  UR "} + QChar (0x26A0), Level::Edge, Why::Warning);
    add ("nominativo con a", "174130  -5  0.1 2868 ~  A71A A2NEW LG29", Level::Sure, Why::Clean);
    add ("trasmessa", "174130  Tx      1500 ~  CQ IC8TEM JN70", Level::None, Why::None);
    add ("Q65", "1741  -5  0.1 1500 :  CQ DJ1SL JO42   q0", Level::None, Why::None);
    add ("separatore", "--------- 31/12 17:41:30 ------- 20m --------", Level::None, Why::None);
    add ("vuota", "", Level::None, Why::None);
  }

  Q_SLOT void rows ()
  {
    QFETCH (QString, row);
    auto const r = of (row);
    QTEST (int (r.level), "level");
    QTEST (int (r.why), "why");
  }
};

QTEST_GUILESS_MAIN (TestNbmRowConfidence)
#include "test_nbm_row_confidence.moc"
