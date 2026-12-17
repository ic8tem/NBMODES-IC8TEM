// IC8TEM-Claude (6/12, COMMIT-MANCANTI voce 37, JTDX-2 «nascondi il proprio continente»): prove del filtro
// delle decodifiche (logbook/NbmFilters.hpp) con il continente del mio nominativo.
#include <QtTest>
#include "logbook/NbmFilters.hpp"

class TestNbmDecodeFilter : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void hidesMyContinentOnly ()
  {
    nbm::DecodeFilter f;
    f.enabled = true;
    f.hideMyContinent = true;
    f.myContinent = QStringLiteral ("EU");
    QVERIFY (!f.accept ("JN70", "EU", "Italy", "I", true));
    QVERIFY (!f.accept ({}, "eu", "Germany", "DL", true));            // maiuscole e minuscole
    QVERIFY (f.accept ("PM95", "AS", "Japan", "JA", true));
    QVERIFY (f.accept ("FN31", "NA", "United States", "K", true));
    QVERIFY (f.accept ({}, {}, {}, {}, true));                        // continente sconosciuto: si mostra
  }

  void offOrUnknownDoesNotHide ()
  {
    nbm::DecodeFilter f;
    f.enabled = true;
    f.myContinent = QStringLiteral ("EU");
    QVERIFY (f.accept ("JN70", "EU", "Italy", "I", true));            // casella spenta
    f.hideMyContinent = true;
    f.myContinent.clear ();
    QVERIFY (f.accept ("JN70", "EU", "Italy", "I", true));            // mio continente non noto
    f.myContinent = QStringLiteral ("EU");
    f.enabled = false;
    QVERIFY (f.accept ("JN70", "EU", "Italy", "I", true));            // filtri spenti
  }

  void combinesWithContinentPills ()
  {
    nbm::DecodeFilter f;
    f.enabled = true;
    f.hideMyContinent = true;
    f.myContinent = QStringLiteral ("EU");
    f.continents = {QStringLiteral ("EU"), QStringLiteral ("AS")};
    QVERIFY (!f.accept ("JN70", "EU", "Italy", "I", true));           // la pillola EU accesa non basta
    QVERIFY (f.accept ("PM95", "AS", "Japan", "JA", true));
    QVERIFY (!f.accept ("FN31", "NA", "United States", "K", true));   // NA non ammesso dalle pillole
  }

  // IC8TEM-Claude (8/12, osservazione O5): rapporti e 73 non hanno un locatore; il DX in corso passa sempre
  void senderAndGridCleaned ()
  {
    QString call {"<NY0V>"}, grid {"R-10"};
    nbm::filterSenderAndGrid (call, grid);
    QCOMPARE (call, QString {"NY0V"});
    QVERIFY (grid.isEmpty ());
    for (auto const& g : {"73", "RR73", "RRR", "-15"})
      {
        QString c {"NY0V"}, gg {QString::fromLatin1 (g)};
        nbm::filterSenderAndGrid (c, gg);
        QVERIFY2 (gg.isEmpty (), g);
      }
    QString c2 {"NY0V"}, g2 {"EN34"};
    nbm::filterSenderAndGrid (c2, g2);
    QCOMPARE (g2, QString {"EN34"});
    QString c3 {"..."}, g3;
    nbm::filterSenderAndGrid (c3, g3);
    QVERIFY (c3.isEmpty ());
  }

  // IC8TEM-Claude (10/12, voce 145, IC8TEM: «ad esempio DL, OK, HB9 ... da me le stazioni passano comunque»)
  void prefixLikeEntries ()
  {
    for (auto const& e : {"HB9", "9A", "S5", "OK", "DL", "I", "hb9", "VK9X", "4X"})
      QVERIFY2 (nbm::DecodeFilter::looksLikePrefix (QString::fromLatin1 (e)), e);
    // nomi di paese: mai cercati come prefissi («SPAIN» darebbe la Polonia, «USA» la Russia)
    for (auto const& e : {"SPAIN", "ITALY", "USA", "GERMANY", "HB9/P", "", "D-L"})
      QVERIFY2 (!nbm::DecodeFilter::looksLikePrefix (QString::fromLatin1 (e)), e);
  }

  void excludesCountriesByWrittenPrefix ()
  {
    nbm::DecodeFilter f;
    f.enabled = true;
    f.dxccNo = nbm::DecodeFilter::parseList ("DL, OK, HB9");
    // quello che carica il filtro trova in cty.dat il paese di ogni prefisso scritto
    f.dxccNoNames = QStringList {"Fed. Rep. of Germany", "Czech Republic", "Switzerland"};
    QVERIFY (!f.accept ("JO62", "EU", "Fed. Rep. of Germany", "DL", true));
    QVERIFY (!f.accept ("JN79", "EU", "Czech Republic", "OK", true));
    QVERIFY (!f.accept ("JN47", "EU", "Switzerland", "HB", true));   // «HB9» scritto, cty.dat dice «HB»
    QVERIFY (!f.accept ({}, "eu", "SWITZERLAND", "HB", true));       // maiuscole/minuscole, riga senza locatore
    QVERIFY (f.accept ("JN70", "EU", "Italy", "I", true));
    QVERIFY (f.accept ("JN95", "EU", "Liechtenstein", "HB0", true)); // HB9 non e' HB0
    QVERIFY (f.accept ({}, {}, {}, {}, true));                       // paese sconosciuto: si mostra
    f.enabled = false;
    QVERIFY (f.accept ("JN47", "EU", "Switzerland", "HB", true));    // filtri spenti
  }

  void onlyCountriesByWrittenPrefix ()
  {
    nbm::DecodeFilter f;
    f.enabled = true;
    f.dxccYes = nbm::DecodeFilter::parseList ("HB9");
    f.dxccYesNames = QStringList {"Switzerland"};
    QVERIFY (f.accept ("JN47", "EU", "Switzerland", "HB", true));
    QVERIFY (!f.accept ("JO62", "EU", "Fed. Rep. of Germany", "DL", true));
    f.dxccYesNames.clear ();                                         // senza cty.dat vale solo il confronto di prima
    QVERIFY (!f.accept ("JN47", "EU", "Switzerland", "HB", true));
    f.dxccYes = nbm::DecodeFilter::parseList ("Switzerland");        // il nome del paese funziona come prima
    QVERIFY (f.accept ("JN47", "EU", "Switzerland", "HB", true));
  }

  // 17/12 (IC8TEM: «correggi anche i Filtri DXCC per Germany»): vale anche il nome abbreviato che si vede sullo schermo
  void countryByShortName ()
  {
    nbm::DecodeFilter f;
    f.enabled = true;
    f.dxccYes = nbm::DecodeFilter::parseList ("Germany");
    QVERIFY (f.accept ("JO62", "EU", "Fed. Rep. of Germany", "DL", true, false, "Germany"));
    QVERIFY (!f.accept ("JN47", "EU", "Switzerland", "HB", true, false, "Switzerland"));
    QVERIFY (!f.accept ("JO62", "EU", "Fed. Rep. of Germany", "DL", true));   // senza nome breve: come prima
    f.dxccYes.clear ();
    f.dxccNo = nbm::DecodeFilter::parseList ("germany");
    QVERIFY (!f.accept ("JO62", "EU", "Fed. Rep. of Germany", "DL", true, false, "Germany"));
    QVERIFY (!f.accept ("JO62", "EU", "Fed. Rep. of Germany", "DL", true, true, "Germany"));   // anche nei modi MS
    QVERIFY (f.accept ("JN47", "EU", "Switzerland", "HB", true, false, "Switzerland"));
  }

  // voce 145 (modi MS): solo i paesi; continenti, mio continente, quadrati e «solo nuovi» non tolgono righe
  void countriesOnlyInMsModes ()
  {
    nbm::DecodeFilter f;
    f.enabled = true;
    f.hideMyContinent = true;
    f.myContinent = QStringLiteral ("EU");
    f.continents = {QStringLiteral ("AS")};
    f.gridNo = QStringList {"JN70"};
    f.onlyNew = true;
    f.dxccNo = QStringList {"OK"};
    QVERIFY (f.accept ("JN70", "EU", "Italy", "I", false, true));                // tutto il resto spento
    QVERIFY (!f.accept ("JN79", "EU", "Czech Republic", "OK", true, true));      // il paese escluso vale
    QVERIFY (!f.accept ("JN70", "EU", "Italy", "I", false));                     // FT8: come prima
  }

  void currentDxAlwaysPasses ()
  {
    auto const base = [] (QString const& c) {return c.section ('/', 0, 0);};
    QStringList const dx {"NY0V", QString {}};
    QVERIFY (nbm::involvesCurrentDx ("IK1XYZ NY0V RR73", dx, +base));
    QVERIFY (nbm::involvesCurrentDx ("CQ NY0V/P EN34", dx, +base));
    QVERIFY (nbm::involvesCurrentDx ("<NY0V> K1ABC -12", dx, +base));
    QVERIFY (!nbm::involvesCurrentDx ("IK1XYZ NY0VA RR73", dx, +base));
    QVERIFY (!nbm::involvesCurrentDx ("CQ K1ABC FN31", QStringList {QString {}, QString {}}, +base));
  }

  // IC8TEM-Claude (10/12, voce 114): come decide nbmFilterAccepts, con la regola ferma di IC8TEM:
  // i messaggi per me non si nascondono MAI, nemmeno se vengono dal mio continente
  static QString baseCall (QString const& c)
  {
    // come Radio::base_callsign: tra le parti separate da '/' la piu' lunga con una cifra
    QString best;
    for (auto const& p : c.split ('/'))
      if (p.size () > best.size () && p.contains (QRegularExpression {"[0-9]"})) best = p;
    return best.isEmpty () ? c : best;
  }

  static bool shown (nbm::DecodeFilter const& f, QString const& msg, QString const& myCall,
                     QStringList const& dx, QString const& continent)
  {
    return nbm::alwaysShown (msg, myCall, dx, &baseCall) || f.accept ({}, continent, {}, {}, true);
  }

  void myContinentHiddenButNeverLinesForMe ()
  {
    nbm::DecodeFilter f;
    f.enabled = true;
    f.hideMyContinent = true;
    f.myContinent = QStringLiteral ("EU");
    QStringList const noDx {QString {}, QString {}};
    QString const me {"I0TST"};
    // il mio continente si nasconde
    QVERIFY (!shown (f, "CQ DL1ABC JO62", me, noDx, "EU"));
    QVERIFY (!shown (f, "F5XYZ DL1ABC -12", me, noDx, "EU"));
    // gli altri continenti si vedono
    QVERIFY (shown (f, "CQ JA1ABC PM95", me, noDx, "AS"));
    QVERIFY (shown (f, "CQ K1ABC FN31", me, noDx, "NA"));
    QVERIFY (shown (f, "CQ ZS6ABC KG33", me, noDx, "AF"));
    // una riga per me, dal mio continente, si vede sempre
    QVERIFY (shown (f, "I0TST DL1ABC JO62", me, noDx, "EU"));
    QVERIFY (shown (f, "I0TST DL1ABC R-07", me, noDx, "EU"));
    QVERIFY (shown (f, "<I0TST> DL1ABC RR73", me, noDx, "EU"));      // nominativo col segno <>
    QVERIFY (shown (f, "I0TST F5XYZ/P 73", me, noDx, "EU"));
    // anche se sono portatile o con prefisso: la riga col mio nominativo base resta
    QVERIFY (shown (f, "I0TST DL1ABC JO62", QStringLiteral ("I0TST/P"), noDx, "EU"));
    QVERIFY (shown (f, "IS0/I0TST DL1ABC -05", me, noDx, "EU"));
    // ... ma un nominativo che solo comincia come il mio non e' il mio
    QVERIFY (!shown (f, "I0TSTA DL1ABC JO62", QStringLiteral ("I0TST/P"), noDx, "EU"));
    // il DX del QSO in corso si vede anche se e' del mio continente
    QVERIFY (shown (f, "F5XYZ DL1ABC RR73", me, QStringList {"DL1ABC", QString {}}, "EU"));
    // scelta spenta: nessun cambio
    f.hideMyContinent = false;
    QVERIFY (shown (f, "CQ DL1ABC JO62", me, noDx, "EU"));
    // senza il mio nominativo nessuna riga e' «per me»
    QVERIFY (!nbm::addressedToMe ("I0TST DL1ABC JO62", QString {}, &baseCall));
  }

};

QTEST_GUILESS_MAIN (TestNbmDecodeFilter)
#include "test_nbm_decode_filter.moc"
