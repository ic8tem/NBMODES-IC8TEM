// IC8TEM-Claude (6/12, COMMIT-MANCANTI voce 37, JTDX-2 «nascondi il proprio continente»): prove del filtro
// delle decodifiche (logbook/NbmFilters.hpp) con il continente del mio nominativo.
#include <QtTest>
#include <QFile>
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

  // voce 600: chi non ha un paese noto (marittimi mobili, prefissi nuovi) per AD1CCty e' di «UN», che non e' un continente:
  // con i continenti scelti spariva. Paesi, quadrati e «solo nuovi» decidono come prima
  void unknownCountryIsOfNoContinent ()
  {
    QVERIFY (source ("logbook/AD1CCty.cpp").contains ("case Continent::SA: return \"SA\"; default: return \"UN\"; }"));
    QVERIFY (source ("logbook/AD1CCty.cpp").contains (
        "if (exact_search.endsWith (\"/MM\") || exact_search.endsWith (\"/AM\")) return {};"));
    nbm::DecodeFilter f;
    f.enabled = true;
    f.continents = {QStringLiteral ("EU"), QStringLiteral ("AS")};
    QVERIFY (f.accept ({}, "UN", {}, {}, true));
    QVERIFY (f.accept ("IM67", "UN", {}, {}, true));
    QVERIFY (!f.accept ("FN31", "NA", "United States", "K", true));   // un continente non scelto si nasconde come prima
    f.hideMyContinent = true;
    f.myContinent = QStringLiteral ("UN");                            // il mio nominativo non riconosciuto
    QVERIFY (f.accept ({}, "UN", {}, {}, true));
    f.dxccYes = QStringList {"I"};
    QVERIFY (!f.accept ({}, "UN", {}, {}, true));                     // «mostra solo» un paese: il suo non si sa
    f.dxccYes.clear ();
    f.gridNo = QStringList {"IM67"};
    QVERIFY (!f.accept ("IM67", "UN", {}, {}, true));
    f.gridNo.clear ();
    f.onlyNew = true;
    QVERIFY (!f.accept ({}, "UN", {}, {}, false));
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

  // voce 644: la finestra dice «4 o 6 caratteri», ma nei messaggi ce ne sono 4: una voce a 6 in «mostra solo» toglieva tutti
  void sixCharacterGrids ()
  {
    nbm::DecodeFilter f;
    f.enabled = true;
    for (auto const& entry : {"KN05AB", "kn05ab", "KN05A*", "KN05*", "KN05", "KN0*", "K*"})
      {
        f.gridYes = QStringList {entry};
        QVERIFY2 (f.accept ("KN05", "EU", "Romania", "YO", true), entry);
        QVERIFY2 (!f.accept ("JN70", "EU", "Italy", "I", true), entry);
        QVERIFY2 (f.accept ({}, "EU", "Italy", "I", true), entry);          // senza locatore nel messaggio si vede
      }
    f.gridYes.clear ();
    f.gridNo = QStringList {"KN05AB", "JN61*"};                             // «nascondi» non toglie tutto il quadrato
    QVERIFY (f.accept ("KN05", "EU", "Romania", "YO", true));
    QVERIFY (!f.accept ("JN61", "EU", "Italy", "I", true));
    f.gridNo = QStringList {"KN05"};
    QVERIFY (!f.accept ("KN05", "EU", "Romania", "YO", true));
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

  // IC8TEM-Claude (28/12, voce 803, DD0VF): le righe della sua foto, FT8, con Germania e Rep. Ceca in «nascondi». shownLine
  // decide come nbmFilterHides: la regola della vista, poi il paese di chi trasmette
  static bool shownLine (QString const& msg, bool qsoOpen, QString const& me = QStringLiteral ("DD0VF"))
  {
    nbm::DecodeFilter f;
    f.enabled = true;
    f.dxccNo = QStringList {"DL", "OK"};
    auto const sender = msg.section (QStringLiteral ("; "), -1).split (' ').value (1).remove ('<').remove ('>');
    QString const prefix = sender.startsWith ("DL") || sender.startsWith ("DO") ? "DL" : sender.startsWith ("OK") ? "OK" : "T7";
    return nbm::alwaysInView (msg, me, {"T77RN", "T77RN"}, &baseCall, qsoOpen) || f.accept ({}, "EU", {}, prefix, true);
  }

  void localStationsCallingTheWorkedDx ()
  {
    QStringList const locals {"T77RN DL4DWA JO61", "T77RN DL4DWA R-11", "T77RN DL4DWA 73",
                              "T77RN OK1UM JO60", "T77RN OK1UM R+02", "T77RN OK1UM 73"};
    for (auto const& l : locals)
      {
        QVERIFY2 (!shownLine (l, false), qPrintable (l));   // QSO finito: nascoste
        QVERIFY2 (shownLine (l, true), qPrintable (l));     // QSO in corso: si vede chi chiama sopra il DX
        // sequenza, Multi Answer e Caccia non cambiano
        QVERIFY2 (nbm::alwaysShown (l, "DD0VF", {"T77RN", "T77RN"}, &baseCall), qPrintable (l));
      }
    // le righe del DX e quelle per me si vedono sempre, prima, durante e dopo
    for (bool const open : {false, true})
      for (auto const& l : QStringList {"CQ T77RN JN63", "IZ4DJD T77RN +05", "DO1AYJ T77RN JN63", "DD0VF T77RN R-05",
                                        "DD0VF T77RN RR73", "I2WDK T77RN -13", "DL4DWA T77RN RR73",
                                        "DL4DWA RR73; OK1UM <T77RN> -10", "DD0VF DL4DWA JO61", "<DD0VF> OK1UM -10",
                                        "OK1UM RR73; DD0VF <DL4DWA> -10"})
        QVERIFY2 (shownLine (l, open), qPrintable (l));
    // altri modi di chiamare il DX: nominativo fra <>, con /P, riga doppia, gara
    for (auto const& l : QStringList {"<T77RN> DL4DWA -10", "T77RN/P DL4DWA JO61", "K1ABC RR73; T77RN <DL4DWA> -10",
                                      "TU; T77RN DL4DWA 579 001"})
      {
        QVERIFY2 (!shownLine (l, false), qPrintable (l));
        QVERIFY2 (shownLine (l, true), qPrintable (l));
      }
    QVERIFY (shownLine ("T77RN I2WDK JN45", false));        // chi non e' escluso continua a vedersi
    QVERIFY (!shownLine ("CQ DL4DWA JO61", true));          // chi e' escluso e non chiama il DX resta nascosto
    QVERIFY (!nbm::onlyCallsCurrentDx ("T77RN", {"T77RN"}, &baseCall));
    QVERIFY (!nbm::onlyCallsCurrentDx ("T77RN DL4DWA 73", {QString {}, QString {}}, &baseCall));
  }

  // voce 803: quando il QSO col DX e' in corso
  void theQsoWithTheDxIsOpen ()
  {
    auto const open = [] (bool dx, bool tx, bool pastCq, bool logged) {
        nbm::DxQso q;
        q.hasDx = dx;
        q.txOn = tx;
        q.pastCq = pastCq;
        q.logged = logged;
        return q.open ();
      };
    QVERIFY (open (true, true, true, false));
    QVERIFY (!open (false, true, true, false));
    QVERIFY (!open (true, false, true, false));    // Abilita TX spenta a fine QSO, o DX solo scelto
    QVERIFY (!open (true, true, false, false));    // sto chiamando CQ col DX di prima nella casella
    QVERIFY (!open (true, true, true, true));      // gia' registrato, ultimo 73 in aria
    auto const layout = source ("widgets/mainwindow_nbmlayout.cpp");
    for (auto const * what : {
          "q.hasDx = !m_hisCall.isEmpty (); q.txOn = m_auto; "
            "q.pastCq = m_QSOProgress != CALLING || !m_nbmMaTarget.isEmpty (); "
            "q.logged = m_qsoCompletion && m_qsoCompletion->logState != QsoCompletion::LogState::None "
            "&& m_qsoCompletion->matches (m_hisCall, m_mode, nominalRxBand (), m_TRperiod); return q.open ();",
          "return nbm::alwaysInView (decoded.message (), m_config.my_callsign (), "
            "{Radio::base_callsign (ui->dxCallEntry->text ().trimmed ()), Radio::base_callsign (m_hisCall)}, "
            "+baseOf, nbmDxQsoOpen ());"})
      QVERIFY2 (layout.contains (QString::fromLatin1 (what)), what);
    // le scelte «nascondi messaggi» (solo CQ/RR73/73, <...>, DXCC sconosciuti) hanno la stessa regola
    QVERIFY (source ("widgets/mainwindow.cpp").contains ("visibilityContext.involvesCurrentDx = nbm::dxInView ("));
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
    // ... ma un nominativo che solo comincia come il mio, o che lo contiene, non e' il mio
    QVERIFY (!shown (f, "I0TSTA DL1ABC JO62", QStringLiteral ("I0TST/P"), noDx, "EU"));
    QVERIFY (!shown (f, "I0TSTA DL1ABC JO62", me, noDx, "EU"));
    QVERIFY (!shown (f, "OI0TST DL1ABC JO62", me, noDx, "EU"));
    // le altre forme di una riga per me: DXpedition, gara, testo libero
    QVERIFY (shown (f, "F5XYZ RR73; I0TST <DL1ABC> -12", me, noDx, "EU"));
    QVERIFY (shown (f, "TU; I0TST DL1ABC 579 001", me, noDx, "EU"));
    QVERIFY (shown (f, "73 I0TST?", me, noDx, "EU"));
    // il DX del QSO in corso si vede anche se e' del mio continente
    QVERIFY (shown (f, "F5XYZ DL1ABC RR73", me, QStringList {"DL1ABC", QString {}}, "EU"));
    // scelta spenta: nessun cambio
    f.hideMyContinent = false;
    QVERIFY (shown (f, "CQ DL1ABC JO62", me, noDx, "EU"));
    // senza il mio nominativo nessuna riga e' «per me»
    QVERIFY (!nbm::addressedToMe ("I0TST DL1ABC JO62", QString {}, &baseCall));
  }

  // IC8TEM-Claude (22/12, voce 561, IK0NHT): col filtro sugli europei MW7 e PA0 si vedevano in Frequenza RX.
  // La riga e' descritta come fa MainWindow::nbmRxFrequencyHides
  static bool hiddenRight (nbm::DecodeFilter const& f, QString const& msg, QStringList const& dx,
                           QString const& continent, bool worked = false, bool averaged = false, bool qsoOpen = true)
  {
    nbm::RxFrequencyLine line;
    line.averaged = averaged;
    line.alwaysShown = nbm::alwaysInView (msg, QStringLiteral ("I0TST"), dx, &baseCall, qsoOpen);
    line.hiddenByVisibility = worked;
    return nbm::hiddenInRxFrequency (f, line, [&] {return f.accept ({}, continent, {}, {}, true);});
  }

  void rxFrequencyFilterIsOptional ()
  {
    nbm::DecodeFilter f;
    f.enabled = true;
    f.hideMyContinent = true;
    f.myContinent = QStringLiteral ("EU");
    QStringList const dx {"VK2WN", QString {}};
    QString const european {"IU1TST MW7TST IO73"};
    // di serie resta tutto com'era: chi e' sulla frequenza RX si vede
    QVERIFY (!f.forRxFrequency);
    QVERIFY (!hiddenRight (f, european, dx, "EU"));
    QVERIFY (!hiddenRight (f, european, dx, "EU", true));
    f.forRxFrequency = true;
    QVERIFY (hiddenRight (f, european, dx, "EU"));
    QVERIFY (hiddenRight (f, "PP1TST PA0TST JO21", dx, "EU"));
    QVERIFY (!hiddenRight (f, "CQ JA1TST PM95", dx, "AS"));
    QVERIFY (hiddenRight (f, "CQ JA1TST PM95", dx, "AS", true));       // nascosta dai gia' lavorati
    // per me, del DX in corso (anche chi lo chiama) e medie: sempre
    QVERIFY (!hiddenRight (f, "I0TST PD1TST JO21", dx, "EU", true));
    QVERIFY (!hiddenRight (f, "VK2WN MW7TST IO73", dx, "EU", true));
    QVERIFY (!hiddenRight (f, "PD3TST VK2WN QG61", dx, "OC", true));
    // voce 803: a QSO finito chi chiama il DX segue i filtri, le righe del DX no
    QVERIFY (hiddenRight (f, "VK2WN MW7TST IO73", dx, "EU", false, false, false));
    QVERIFY (!hiddenRight (f, "PD3TST VK2WN QG61", dx, "OC", true, false, false));
    QVERIFY (!hiddenRight (f, european, dx, "EU", true, true));
    // «Filtri» spenti: contano solo gli altri filtri
    f.enabled = false;
    QVERIFY (!hiddenRight (f, european, dx, "EU"));
    QVERIFY (hiddenRight (f, european, dx, "EU", true));
  }

  // revisione: con «decodifiche» spenta (filtri solo per il cluster) la riga si vede in Attivita' di banda, quindi anche qui
  void rxFrequencyFollowsTheDecodesPill ()
  {
    nbm::DecodeFilter f;
    f.enabled = true;
    f.forRxFrequency = true;
    f.hideMyContinent = true;
    f.myContinent = QStringLiteral ("EU");
    QStringList const noDx;
    QVERIFY (hiddenRight (f, "IU1TST MW7TST IO73", noDx, "EU"));
    f.forDecodes = false;
    QVERIFY (!hiddenRight (f, "IU1TST MW7TST IO73", noDx, "EU"));
    QVERIFY (hiddenRight (f, "IU1TST MW7TST IO73", noDx, "EU", true));   // gli altri filtri non dipendono dalla pillola
  }

  // revisione: «TNX 73 GL» del DX in corso non porta nominativi (cty.dat non trova «73», «GL» sarebbe l'Inghilterra)
  void rxFrequencyKeepsTheFreeTextOfTheQso ()
  {
    nbm::DecodeFilter f;
    f.enabled = true;
    f.forRxFrequency = true;
    auto const rejected = [] {return false;};
    nbm::RxFrequencyLine line;
    line.hiddenByVisibility = true;
    QVERIFY (nbm::hiddenInRxFrequency (f, line, rejected));      // testo libero senza un DX in corso: come a sinistra
    line.freeTextInQso = true;
    QVERIFY (!nbm::hiddenInRxFrequency (f, line, rejected));
    line.hiddenByCqOnly = true;
    QVERIFY (!nbm::hiddenInRxFrequency (f, line, rejected));
  }

  // revisione: anche «CQ/73» nasconde righe in Attivita' di banda; e la finestra Filtri si interroga solo se serve
  void rxFrequencyFollowsCqOnly ()
  {
    nbm::DecodeFilter f;
    int asked {0};
    auto const accepts = [&asked] {++asked; return true;};
    nbm::RxFrequencyLine line;
    line.hiddenByCqOnly = true;
    QVERIFY (!nbm::hiddenInRxFrequency (f, line, accepts));      // di serie: spento
    f.forRxFrequency = true;
    QVERIFY (nbm::hiddenInRxFrequency (f, line, accepts));       // «Filtri» spenti: CQ/73 non dipende da loro
    line.alwaysShown = true;
    QVERIFY (!nbm::hiddenInRxFrequency (f, line, accepts));
    line = nbm::RxFrequencyLine {};
    QVERIFY (!nbm::hiddenInRxFrequency (f, line, accepts));
    QCOMPARE (asked, 0);
    f.enabled = true;
    QVERIFY (!nbm::hiddenInRxFrequency (f, line, accepts));
    QCOMPARE (asked, 1);
  }

  // IC8TEM-Claude (22/12, voce 576): che cosa toccano le pillole di «Si applica a» e «solo per W&P e CQ: il primo (si
  // vede tutto)». Prima «Wait and Pounce» non faceva niente, e con «solo per W&P…» i paesi sparivano lo stesso
  void pillsDecideWhatTheFiltersTouch_data ()
  {
    QTest::addColumn<bool> ("enabled");
    QTest::addColumn<bool> ("forDecodes");
    QTest::addColumn<bool> ("forWaitPounce");
    QTest::addColumn<bool> ("onlyForPounce");
    QTest::addColumn<bool> ("hides");
    QTest::addColumn<bool> ("limits");
    QTest::newRow ("di serie") << false << true << false << false << false << false;
    QTest::newRow ("Filtri accesi") << true << true << false << false << true << false;
    QTest::newRow ("... e Wait and Pounce") << true << true << true << false << true << true;
    QTest::newRow ("solo per W&P: si vede tutto") << true << true << false << true << false << true;
    QTest::newRow ("solo per W&P e Wait and Pounce") << true << true << true << true << false << true;
    QTest::newRow ("decodifiche spenta") << true << false << false << false << false << false;
    QTest::newRow ("decodifiche spenta, Wait and Pounce") << true << false << true << false << false << true;
    QTest::newRow ("Filtri spenti: le pillole non contano") << false << true << true << true << false << false;
  }

  void pillsDecideWhatTheFiltersTouch ()
  {
    QFETCH (bool, enabled);
    QFETCH (bool, forDecodes);
    QFETCH (bool, forWaitPounce);
    QFETCH (bool, onlyForPounce);
    nbm::DecodeFilter f;
    QVERIFY (!f.forWaitPounce);      // di serie il W&P sceglie come prima
    f.enabled = enabled;
    f.forDecodes = forDecodes;
    f.forWaitPounce = forWaitPounce;
    QTEST (f.hidesLines (onlyForPounce), "hides");
    QTEST (f.limitsPounce (onlyForPounce), "limits");
    // Frequenza RX (voce 561) segue la stessa regola; CQ/73 non e' un filtro di questa finestra e vale sempre
    f.forRxFrequency = true;
    nbm::RxFrequencyLine line;
    line.onlyForPounce = onlyForPounce;
    QTEST (nbm::hiddenInRxFrequency (f, line, [] {return false;}), "hides");
    QVERIFY (!nbm::hiddenInRxFrequency (f, line, [] {return true;}));
    line.hiddenByCqOnly = true;
    QVERIFY (nbm::hiddenInRxFrequency (f, line, [] {return true;}));
  }

  // voce 576: righe tardive «(L)» e a priori confermate, le stesse regole delle righe normali
  void lateAndConfirmedLinesFollowTheNormalRules_data ()
  {
    QTest::addColumn<bool> ("keyword");
    QTest::addColumn<bool> ("visibility");
    QTest::addColumn<bool> ("filters");
    QTest::addColumn<bool> ("onlyForPounce");
    QTest::addColumn<bool> ("alwaysShown");
    QTest::addColumn<bool> ("mineOnlyLeft");
    QTest::addColumn<int> ("view");
    int const everywhere = int (nbm::LineView::Everywhere), right = int (nbm::LineView::RxFrequencyOnly),
      nowhere = int (nbm::LineView::Nowhere);
    QTest::newRow ("nessun filtro") << false << false << false << false << false << false << everywhere;
    QTest::newRow ("parola chiave") << true << false << false << false << false << false << nowhere;
    // voce 616: per me o del DX in corso le parole chiave fanno come «gia' lavorata» qui sotto (decideKeywordFilter)
    QTest::newRow ("gia' lavorata") << false << true << false << false << false << false << nowhere;
    QTest::newRow ("gia' lavorata, chiama me") << false << true << false << false << true << false << right;
    QTest::newRow ("gia' lavorata, chiama me, W&P armato") << false << true << false << false << true << true << everywhere;
    QTest::newRow ("continente") << false << false << true << false << false << false << nowhere;
    // voce 803: a QSO finito chi chiama il DX da un paese escluso; in Frequenza RX come le righe normali
    QTest::newRow ("paese escluso, chiama il DX lavorato") << false << false << true << false << true << false << right;
    QTest::newRow ("solo per W&P: parola chiave o gia' lavorata") << false << true << false << true << false << false << everywhere;
    QTest::newRow ("solo per W&P: gia' lavorata, chiama me") << false << true << false << true << true << false << everywhere;
  }

  void lateAndConfirmedLinesFollowTheNormalRules ()
  {
    QFETCH (int, view);
    QFETCH (bool, keyword);
    QFETCH (bool, visibility);
    QFETCH (bool, filters);
    QFETCH (bool, onlyForPounce);
    QFETCH (bool, alwaysShown);
    QFETCH (bool, mineOnlyLeft);
    nbm::LineFacts line;
    line.keywordRejected = keyword;
    line.hiddenByVisibility = visibility;
    line.hiddenByFilters = filters;
    line.onlyForPounce = onlyForPounce;
    line.alwaysShown = alwaysShown;
    line.mineOnlyLeft = mineOnlyLeft;
    QCOMPARE (int (nbm::lineView (line)), view);
  }

  // revisione della voce 576: chi chiama me ed e' nascosto da una scelta «Nascondi» sta in Frequenza RX; se quella
  // finestra non lo scrive resta in Attivita' di banda, mai in nessuna delle due
  void aLineForMeIsAlwaysInOneOfTheTwoWindows ()
  {
    using nbm::mineOnlyLeft;
    QVERIFY (!mineOnlyLeft (true, true, false, false));     // la scrive Frequenza RX, come sempre
    QVERIFY (mineOnlyLeft (true, true, true, false));       // W&P armato, o Best S+P armato in FT4
    QVERIFY (mineOnlyLeft (true, false, false, false));     // «IC8TEM K1ABC» fuori dalla frequenza RX per IC8TEM/P
    QVERIFY (!mineOnlyLeft (false, true, true, false));     // non per me: l'operatore ha scelto di nasconderla
    QVERIFY (!mineOnlyLeft (false, false, true, false));
    QVERIFY (!mineOnlyLeft (true, true, true, true));       // Fox: le due finestre hanno altri usi

    auto const main = source ("widgets/mainwindow.cpp");
    auto const late = source ("widgets/mainwindow_late.cpp");
    QVERIFY (main.contains ("bool const hiddenLeft = filtered && !nbmMineOnlyLeft (decodedtext0);"));
    QVERIFY (main.contains ("DecodeOutputPlan::shouldDisplayLeft(bAvgMsg, decodeContext.mode, decodeContext.specOp, hiddenLeft, "
                            "m_config.filters_for_Wait_and_Pounce_only())"));
    // la stessa condizione chiude la finestra e fa tenere la riga a sinistra
    QVERIFY (main.contains ("if (!nbmRightClosed ()) { "));
    QVERIFY (late.contains ("return pounce || (m_bestSP.armed () && m_mode == \"FT4\");"));
    QVERIFY (late.contains ("return nbmLateRouting (dt).displayRight && !nbmRightClosed ();"));
    // chiusa vuol dire anche: nascosta dalle due liste QO-100, o mai usata da chi chiama (riga «S» del doppio ascolto)
    QVERIFY (late.contains ("return nbm::mineOnlyLeft (routing.forUs || nbm::addressedToMe (dt.message (), "
                            "m_config.my_callsign (), +baseOf), routing.displayRight, rightNotUsed || nbmRightClosed () "
                            "|| !ui->rh_decodes_widget->isVisibleTo (this), SpecOp::FOX == m_specOp);"));
    QVERIFY (main.contains ("bool const hiddenLeft = filtered && (m_nbmLateLine || !nbmMineOnlyLeft (decodedtext, true));"));
    QVERIFY (main.contains ("if ((!hiddenLeft or m_config.filters_for_Wait_and_Pounce_only()) && !nbmFiltriHide && !nbmFoxQueueLeft ()) {"));
    // una media non passa mai da sinistra: se e' per me e la destra e' chiusa, ci va
    QVERIFY (main.contains ("} else if (bAvgMsg && for_us) { ui->decodedTextBrowser->displayDecodedText (decodedtext0,"));
  }

  static QString source (char const * file)
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/") + QString::fromLatin1 (file)};
    if (!f.open (QIODevice::ReadOnly | QIODevice::Text)) return {};
    // i commenti non contano: una chiamata solo commentata non deve sembrare codice
    static QRegularExpression const comment {QStringLiteral ("(?:^|(?<=[\\s;{}),]))//[^\\n]*")};
    auto code = QString::fromUtf8 (f.readAll ()).remove (comment).simplified ();
    // voce 659: la mia eco dal satellite si vede sempre e salta i filtri. Qui si guarda la regola di tutte le altre righe
    static QVector<QPair<QString, QString>> const echo {
      {"= nbmEcho || applyFiltering", "= applyFiltering"},
      {"filtered = !nbmEcho && (filtered || hiddenByFilters);", "filtered = filtered || hiddenByFilters;"},
      {"keptLeft && !nbmEcho && nbmFilterHides", "keptLeft && nbmFilterHides"},
      {"(nbmEcho || !nbmCqOnlyHides (decodedtext1))", "!nbmCqOnlyHides (decodedtext1)"}};
    for (auto const& e : echo) code.replace (e.first, e.second);
    return code;
  }

  // seconda revisione: il cambio della scelta va nel registro («OPZIONE nome: prima -> dopo»). L'elenco delle chiavi da
  // saltare conteneva «RxFreq» senza fine riga e saltava anche questa
  void theChoiceIsWrittenInTheLog ()
  {
    auto const layout = source ("widgets/mainwindow_nbmlayout.cpp");
    QString const opening {QStringLiteral ("static QRegularExpression const skip {R\"(")};
    int const at = layout.indexOf (opening);
    QVERIFY (at >= 0);
    int const from = at + opening.size ();
    int const to = layout.indexOf (QStringLiteral (")\"};"), from);
    QVERIFY (to > from);
    QRegularExpression const skip {layout.mid (from, to - from)};
    QVERIFY2 (skip.isValid (), qPrintable (skip.errorString ()));
    for (auto const * key : {"NBM/Filter/ForRxFrequency", "NBM/Filter/ForDecodes", "NBM/Filter/OnlyNew", "NBM/Filter/On"})
      QVERIFY2 (!skip.match (QString::fromLatin1 (key)).hasMatch (), key);
    // RxFreq_old si riscrive a ogni cambio della frequenza RX: riempirebbe il registro
    for (auto const * key : {"Common/RxFreq", "RxFreq_old", "Common/FST4W_RxFreq", "Common/TxFreq", "TxFreq_old", "Common/DialFreq",
                             "MainWindow/geometry"})
      QVERIFY2 (skip.match (QString::fromLatin1 (key)).hasMatch (), key);
  }

  // I tre punti che scrivono una decodifica in Frequenza RX passano dalla regola: periodo, riga tardiva, AP confermata
  void everyDecodePathAsksTheRule ()
  {
    auto const main = source ("widgets/mainwindow.cpp");
    QVERIFY (main.contains ("if (bDisplayRight && !nbmRxFrequencyHides (decodedtext0, "
                            "hiddenByFilters && !m_config.filters_for_Wait_and_Pounce_only (), bAvgMsg, for_us)) {"));
    // seconda revisione: «Riduci decodifiche false» nasconde a sinistra anche con Bypass, ma non e' un filtro: a destra no
    QVERIFY (main.contains ("bool hiddenByFilters {false}; applyExperimentalFT8Filter(decodedtext, filtered);"));
    // voce 871: le righe tolte vanno comunque a JTAlert e GridTracker
    QVERIFY (main.contains ("bool const goOn = applyFiltering(decodedtext, hiddenByFilters, &classification); "
                            "filtered = filtered || hiddenByFilters; "
                            "if (!goOn) { postDecode (true, decodedtext.string (), nbmDoubtful);"));
    QVERIFY (main.contains ("nbmLateRight = nbmLateShowRight (decodedtext) && !nbmRxFrequencyHides (decodedtext, filtered, "
                            "false, nbmLateRouting (decodedtext).forUs);"));
    QVERIFY (source ("widgets/mainwindow_apfilter.cpp").contains (
        "bool const right = nbmLateShowRight (dt) && !nbmRxFrequencyHides (dt, false, false, nbmLateRouting (dt).forUs);"));
    // voce 616: le parole chiave sanno se la riga e' per me o del DX in corso, nei due percorsi. Voce 617: il mittente
    QVERIFY (main.contains ("keywordContext.alwaysShown = (keywordContext.blacklistEnabled || keywordContext.whitelistEnabled) "
                            "&& (nbmFilterAlwaysShown (decodedtext) || nbmFreeTextInQso (decodedtext)); "
                            "auto keywordDecision = DecodeOutputPlan::decideKeywordFilter(decodedtext, keywordContext);"));
    QVERIFY (main.contains ("ctx.alwaysShown = (ctx.blacklisted || ctx.whitelisted) && nbmFilterAlwaysShown (decodedtext); "
                            "auto filterResult = MessageFilterLogic::evaluateMSK144(decodedtext, ctx, &m_logBook);"));
    QVERIFY (source ("MessageFilterLogic.cpp").contains (
        "if (ctx.filtersForWord2) decodedtext.deCallAndGrid(caller, callerGrid); "
        "auto evaluation = MessageFilterRules::evaluateMSK144Text(decodedtext.string(), caller, ctx);"));
    // la regola: istruzioni intere, cosi' si vedono anche un «!» perso, due argomenti scambiati o il valore di serie
    auto const layout = source ("widgets/mainwindow_nbmlayout.cpp");
    int const start = layout.indexOf ("bool MainWindow::nbmRxFrequencyHides (");
    QVERIFY (start >= 0);
    auto const body = layout.mid (start, layout.indexOf ("bool MainWindow::nbmFilterAccepts (", start) - start);
    for (auto const * what : {
          "nbmRxFrequencyHides (DecodedText const& decoded, bool hiddenByVisibility, bool averaged, bool forUs) {",
          "if (!m_nbmFilter.forRxFrequency) return false;",
          "line.averaged = averaged;",
          "line.alwaysShown = forUs || nbmFilterAlwaysInView (decoded);",
          "line.freeTextInQso = nbmFreeTextInQso (decoded);",
          "line.hiddenByVisibility = hiddenByVisibility;",
          "line.onlyForPounce = m_config.filters_for_Wait_and_Pounce_only ();",
          "line.hiddenByCqOnly = nbmCqOnlyHides (decoded);",
          "return nbm::hiddenInRxFrequency (m_nbmFilter, line, [this, &decoded] {return nbmFilterPasses (decoded);});"})
      QVERIFY2 (body.contains (QString::fromLatin1 (what)), what);
    // la pillola: spenta di serie, letta, salvata, spenta da «Ripristina»; e la finestra di sinistra usa la stessa CQ/73
    for (auto const * what : {
          "bool MainWindow::nbmCqOnlyHides (DecodedText const& decoded) const { if (!nbmCqOnlyFilters ()) return false; "
            "QString text = decoded.string (); QStringList words = decoded.messageWords (); "
            "if (ui->actionHide_AP_info->isVisible () && ui->actionHide_AP_info->isChecked ()) { text.remove ('?'); "
            "words.replaceInStrings (QStringLiteral (\"?\"), QString {}); } "
            "return !nbm::listen::keptByCqOnly (text, words, m_config.highlight_73 ()); }",
          "f.forRxFrequency = m_settings->value (\"NBM/Filter/ForRxFrequency\", false).toBool ();",
          "fRx->setChecked (m_settings->value (\"NBM/Filter/ForRxFrequency\", false).toBool ());",
          "fRx->setChecked (false);",
          "m_settings->setValue (\"NBM/Filter/ForRxFrequency\", fRx->isChecked ());",
          "bool MainWindow::nbmFreeTextInQso (DecodedText const& decoded) const { "
            "return (!ui->dxCallEntry->text ().trimmed ().isEmpty () || !m_hisCall.isEmpty ()) "
            "&& DecodeOutputPlan::freeTextWithoutSender (decoded); }",
          "bool MainWindow::nbmFilterAccepts (DecodedText const& decoded) { return nbmFilterAlwaysShown (decoded) || nbmFilterPasses (decoded); }"})
      QVERIFY2 (layout.contains (QString::fromLatin1 (what)), what);
    QVERIFY (source ("widgets/displaytext.cpp").contains (
        "if (nbm::listen::keptByCqOnly (decodedText.string (), messageWords, m_config->highlight_73 ()))"));
  }

  // voce 597, seguito: il periodo si conta fuori dalla riga vuota, nei due percorsi delle righe (radio; meteor scatter e secondo
  // canale). Che cosa fa il conto e' in test_displaytext, il programma intero in test_wsjtx_wait_features
  void periodsAreCountedApartFromTheBlankLine ()
  {
    auto const main = source ("widgets/mainwindow.cpp");
    int const heard = main.indexOf ("if (!decodeContext.diskData) ui->decodedTextBrowser->nbmPeriodHeard (line_read, decodeContext.trPeriod);");
    int const filters = main.indexOf ("bool const goOn = applyFiltering(decodedtext, hiddenByFilters, &classification);");
    // la vista si sposta, e il separatore si scrive, solo per una riga che si vedra': contano anche la finestra Filtri e «CQ/73»
    int const line = main.indexOf ("bool const keptLeft = !hiddenLeft || m_config.filters_for_Wait_and_Pounce_only (); "
                                   "bool const hiddenByWindow = keptLeft && nbmFilterHides (decodedtext1); "
                                   "bool const writtenLeft = keptLeft && !hiddenByWindow && !nbmCqOnlyHides (decodedtext1); "
                                   "if (!decodeContext.diskData && writtenLeft) "
                                   "ui->decodedTextBrowser->nbmPeriodLine (line_read, decodeContext.trPeriod);");
    int const blank = main.indexOf ("if (m_config.insert_blank () && (line_read.left(ntime) != m_tBlankLine)");
    QVERIFY (heard > 0 && heard < filters && filters < line && line < blank);
    QVERIFY (main.indexOf ("if (SpecOp::FOX != m_specOp && writtenLeft) {", blank) > 0);
    QVERIFY (main.contains ("bDisplayPoints, classification, hiddenByWindow);"));
    QVERIFY (main.contains ("if (hiddenByFilters) return; bool displayed;"));
    int const fastHeard = main.indexOf ("if (!m_nbmLateLine && !m_diskData) ui->decodedTextBrowser->nbmPeriodHeard (text, m_TRperiod);");
    int const fastFilters = main.indexOf ("auto filterResult = MessageFilterLogic::evaluateMSK144(decodedtext, ctx, &m_logBook);");
    // la riga in mezzo e' della voce 794: la copia del Ricercato in Frequenza RX sa se la riga e' scritta a sinistra
    int const fast = main.indexOf ("bool const writtenLeft = !nbmCqOnlyHides (decodedtext); "
                                   "nbmCopy.writtenLeft = writtenLeft; "
                                   "if (!m_diskData && writtenLeft) ui->decodedTextBrowser->nbmPeriodLine (text, m_TRperiod);");
    // anche una riga tardiva o a priori confermata puo' essere la prima che si vede del suo periodo
    QVERIFY (source ("widgets/mainwindow_apfilter.cpp").contains ("ui->decodedTextBrowser->nbmPeriodLine (e.d.line, m_TRperiod);"));
    int const fastBlank = main.indexOf ("if (!m_nbmLateLine && m_config.insert_blank() && !BlankLineInserted");
    QVERIFY (fastHeard > 0 && fastHeard < fastFilters && fastFilters < fast && fast < fastBlank);
    QVERIFY (main.indexOf ("if (writtenLeft) {", fastBlank) > 0);
    for (int const from : {blank, fastBlank})
      QVERIFY (!main.mid (from, 400).contains ("ui->decodedTextBrowser->new_period ();"));
  }

  // voce 576: ogni punto passa dalla regola. Il comportamento col programma intero e' in test_wsjtx_wait_features
  void everyChoiceOfACallAsksThePill ()
  {
    auto const main = source ("widgets/mainwindow.cpp");
    auto const layout = source ("widgets/mainwindow_nbmlayout.cpp");
    auto const late = source ("widgets/mainwindow_late.cpp");
    auto const ap = source ("widgets/mainwindow_apfilter.cpp");
    // la vista: righe normali, meteor scatter, tardive, a priori confermate
    QVERIFY (main.contains ("bool const hiddenByWindow = keptLeft && nbmFilterHides (decodedtext1);"));
    QVERIFY (main.contains ("bool const nbmFiltriHide = !m_nbmLateLine && !nbmMsDoubt && !nbmMsText && nbmFilterHides (decodedtext);"));
    QVERIFY (main.contains ("filters_for_Wait_and_Pounce_only()) && !nbmFiltriHide && !nbmFoxQueueLeft ()) {"));
    QVERIFY (late.contains ("auto const view = nbmLineView (DecodedText {l}); if (view == nbm::LineView::Nowhere) { ++hidden; "
                            "LOG_INFO (\"FASE TARDIVA \" << utc.toStdString () << \" (\" << src.toStdString () << \"): nuova ma nascosta dai filtri: \" "
                            "<< l.toStdString ()); write_all (\"Rx\", DecoderAnnotations::late_marked (l)); "   // voce 723: resta in ALL.TXT
                            "static QRegularExpression const apriori {QStringLiteral (\"\\\\sa[0-9]+\\\\s*$\")}; "
                            "postDecode (true, DecoderAnnotations::late_marked (l), limit || apriori.match (l).hasMatch ()); continue; }"));   // voce 871
    // una volta sola: segnata come vista prima dei filtri, e le fonti dopo la saltano
    int const known = late.indexOf ("if (nbmLateAlreadySeen (msg)) {++known; continue;}");
    int const noted = late.indexOf ("m_nbmLateSeen[msg] = QDateTime::currentMSecsSinceEpoch ();", known);
    QVERIFY (known > 0 && noted > known && late.indexOf ("if (view == nbm::LineView::Nowhere)", noted) > noted);
    QVERIFY (late.contains ("m_nbmLateHideLeft = hideLeft;"));
    // voce 643, revisione: la riga doppia per me dal mio DX non passa dagli elenchi; il rapporto ricevuto passa sempre dalla regola
    // «per me e dal mio DX», mai da DecodedText::report
    QVERIFY (late.contains ("if (nbm::dualLineForMe (m.captured (5), m_config.my_callsign ()).isEmpty () "
                            "&& !nbmLatePlausible (msg, &why))"));
    QVERIFY (main.contains ("? nbm::dualLineForMe (decodedtext.string (), m_config.my_callsign ()) : QString {}; if (!dual.isEmpty ())"));
    QVERIFY (!main.contains ("<([^>]+)>\\s*([+-]\\d+)?"));   // una regola sola per le righe doppie
    QVERIFY (!main.contains (",m_rptRcvd)") && !main.contains (", m_rptRcvd)"));
    QVERIFY (main.contains ("!nbmStar && !(m_nbmLateLine && nbmMsDoubt) && (m_nbmLateLine || !m_nbmSecondChannelLine)) nbmTakeReport (decodedtext);"));
    // il registro non dice che una riga tardiva guida la sequenza dove si vede soltanto
    QVERIFY (main.contains ("bool const drives = SpecOp::FOX != now.specOp && now.autoEnabled && now.autoSequenceEnabled; "
                            "LOG_INFO (\"FASE TARDIVA: riga per il QSO in corso, \" << (drives ? \"guida la sequenza: \" : \"solo mostrata: \")"));
    QVERIFY (late.contains ("if (view == nbm::LineView::RxFrequencyOnly) { hideLeft = true;"));
    QVERIFY (ap.contains ("auto const view = nbmLineView (dt); if (view == nbm::LineView::Nowhere) { "
                          "LOG_INFO (what << \" ma nascosta dai filtri: \" << e.d.line.simplified ()); return; }"));   // voce 646: «what» dice se confermata o del Bypass
    QVERIFY (ap.contains ("if (view == nbm::LineView::Everywhere && !nbmFoxQueueLeft ()) { if (!nbmCqOnlyHides (dt) && e.startsPeriod (QDateTime::currentMSecsSinceEpoch ())) "
                         "ui->decodedTextBrowser->nbmPeriodLine (e.d.line, m_TRperiod); ui->decodedTextBrowser->displayDecodedText (dt,"));
    // nessuno interroga la finestra Filtri per conto suo: resta solo dentro le tre regole
    for (auto const * text : {&main, &late, &ap})
      {
        QVERIFY (!text->contains ("m_nbmFilter."));
        QVERIFY (!text->contains ("!nbmFilterAccepts ("));
        QVERIFY (!text->contains ("nbmFilterPasses ("));
      }
    // la scelta di chi chiamare: W&P e «CQ:», Best S+P, Caccia (la coda e chi chiama me restano fuori)
    QVERIFY (main.contains ("bool const pounceCq = pounce && text.contains(\" CQ \") && m_config.Wait_features_enabled() "
                            "&& !nbmDirectedCqNotForMe (decodedtext.message ())"));
    QVERIFY (main.contains ("&& !nbmFilterSkipsCall (decodedtext, \"W&P\");"));
    for (auto const * who : {"First", "Distance", "Priority", "Maximum", "Minimum"})
      QVERIFY2 (main.contains (QStringLiteral ("bool const selectPounce%1 = pounceCq && ").arg (QString::fromLatin1 (who))), who);
    QVERIFY (main.contains ("if (nbmFilterSkipsCall (message, \"Best S+P\")) return {};"));
    QVERIFY (layout.contains ("if (!callsMe && !(m_nbmHunt.queueOn && m_nbmHunt.queue.contains (facts.sender)) "
                              "&& nbmFilterSkipsCall (d, \"CACCIA\")) continue;"));
    for (auto const * what : {
          "return m_nbmFilter.hidesLines (m_config.filters_for_Wait_and_Pounce_only ()) && !nbmFilterAlwaysInView (decoded) && !nbmFilterPasses (decoded);",
          "if (!m_nbmFilter.limitsPounce (m_config.filters_for_Wait_and_Pounce_only ()) || nbmFilterAccepts (decoded)) return false;",
          // voce 599: «passa sempre» in un punto solo, cosi' vale per la vista, per Frequenza RX e per la scelta di chi chiamare
          "newOnBand, nbmIsMsMode (), id.abbreviated_name) || nbmAlwaysPassWord (decoded); }",
          "bool MainWindow::nbmAlwaysPassWord (DecodedText const& decoded) const { if (!m_config.AlwaysPass ()) return false; "
            "DecodeOutputPlan::KeywordFilterContext words; words.specOp = m_specOp; "
            "words.filterBySecondWord = m_config.filters_for_word2 (); words.alwaysPass = true; "
            "words.passKeywords = m_config.pass_keywords (); return DecodeOutputPlan::alwaysPasses (decoded, words); }",
          "if (!m_config.AlwaysPass () || m_specOp != SpecOp::NONE) return false; auto const words = m_config.pass_keywords (); "
            "return m_config.filters_for_word2 () ? MessageFilter::startsWithAny (call, words) : MessageFilter::containsAny (call, words);",
          // voci 599 e 600: gli spot del cluster (la regola e' in hiddenClusterSpots)
          "if (nbm::hidesClusterSpot (m_nbmFilter, looked_up.dxcc.name.isEmpty (), "
            "m_nbmHideUnknownDxcc && m_nbmHideUnknownDxcc->isChecked (), [&] {return m_nbmFilter.accept (grid.left (4), "
            "QString {AD1CCty::continent (looked_up.continent)}, looked_up.dxcc.name, looked_up.dxcc.primary_prefix, isNew, false, "
            "looked_up.dxcc.abbreviated_name);}, [&] {return nbmAlwaysPassCall (dx);})) continue;",
          // l'elenco si aggiorna subito, non al prossimo spot: Filtri accesi o spenti, finestra Filtri, filtri tolti
          "(m_nbmHideNonLotw && m_nbmHideNonLotw->isChecked () ? \"si'\" : \"no\") << \")\"); nbmClusterRefresh ();",
          "<< \", solo W&P/CQ primo \" << out.waitPounceOnly << \", oggi e ieri \" << out.twoDays); nbmClusterRefresh (); }",
          "m_nbmFilterBox->setChecked (false);} nbmClusterRefresh ();",
          "escluso dalla finestra Filtri, non lo chiamo (voce 576)\"); } return true; }",
          "line.keywordRejected = !decision.continueProcessing; line.hiddenByVisibility = decision.filtered; "
            "line.hiddenByFilters = nbmFilterHides (decoded); line.onlyForPounce = m_config.filters_for_Wait_and_Pounce_only (); "
            "line.alwaysShown = nbmLateRouting (decoded).forUs || nbmFilterAlwaysShown (decoded); "
            "line.mineOnlyLeft = line.hiddenByVisibility && nbmMineOnlyLeft (decoded); return nbm::lineView (line);",
          "f.forWaitPounce = m_settings->value (\"NBM/Filter/ForWaitPounce\", false).toBool ();",
          "auto * fWp = check (tr (\"Wait and Pounce\"), \"NBM/Filter/ForWaitPounce\", false);",
          "m_settings->setValue (\"NBM/Filter/ForWaitPounce\", fWp->isChecked ());"})
      QVERIFY2 (layout.contains (QString::fromLatin1 (what)), what);
    // «avvisi sonori mai» (IC8TEM, 5/12): la pillola non poteva fare niente e non c'e' piu'
    QVERIFY (!layout.contains ("sound alerts"));
    // gli altri due modi di cambiare i filtri del cluster: «DXCC sconosciuti» e «solo nuovi»
    QVERIFY (main.contains ("connect (m_nbmHideUnknownDxcc, &QAction::toggled, this, &MainWindow::nbmClusterRefresh);"));
    QVERIFY (source ("widgets/mainwindow_nbmlisten.cpp").contains ("m_nbmFilter.onlyNew = on; nbmClusterRefresh ();"));
    // voce 616 (revisione): in Q65 con le medie una riga nascosta o «Ignora» non ha risposta automatica, da nessuna delle due strade
    // (la regola e' in test_decode_output_plan)
    QVERIFY (main.contains ("bool const noAutomaticAnswer = DecodeOutputPlan::withoutAutomaticAnswer (decodedtext, filtered || averageHidden, ignored); "
                            "if(m_bCallingCQ && !m_bAutoReply && for_us && !noAutomaticAnswer && m_specOp!=SpecOp::FOX"));
    // voce 686: nemmeno la media di una stazione esclusa; con «CQ: nessuno» risponde a chi mi manda R-10
    QVERIFY (main.contains ("bool const averageHidden = bAvgMsg && for_us && !nbmEcho && decodeFilterDecision (decodedtext, false, &classification).filtered;"));
    QVERIFY (main.contains ("QString t=decodedtext.messageWords().value(4);"));
    QVERIFY (main.contains ("auto_sequence (mine, 25, 50, noAutomaticAnswer);"));
    QVERIFY (main.contains ("auto_sequence (decodedtext, 25, 50, noAutomaticAnswer);"));
    QVERIFY (main.contains ("auto snapshot = qsoReactionSnapshot(); if (noAutomaticAnswer) snapshot.autoReply = false;"));
  }

  // voci 599 e 600: che cosa sparisce dall'elenco del cluster
  void hiddenClusterSpots ()
  {
    nbm::DecodeFilter f;
    f.enabled = true;
    bool passes {false};   // una parola di «passa sempre»
    auto const hidden = [&] (bool noCountry, bool hideUnknown, bool accepted) {
        return nbm::hidesClusterSpot (f, noCountry, hideUnknown, [=] {return accepted;}, [&] {return passes;});
      };
    QVERIFY (f.forCluster);                       // di serie la pillola «cluster» e' accesa
    QVERIFY (!hidden (false, false, true));
    QVERIFY (hidden (false, false, false));       // un continente non scelto
    QVERIFY (!hidden (true, false, true));        // K1ABC/MM: di nessun continente, resta
    QVERIFY (hidden (true, true, true));          // ... se non e' acceso «DXCC sconosciuti»
    QVERIFY (!hidden (false, true, true));
    passes = true;
    QVERIFY (!hidden (false, false, false));
    QVERIFY (!hidden (true, true, true));
    passes = false;
    f.forCluster = false;
    QVERIFY (!hidden (false, false, false));
    QVERIFY (!hidden (true, true, true));
    f.forCluster = true;
    f.enabled = false;                            // anche con Bypass, che spegne i Filtri
    QVERIFY (!hidden (false, false, false));
    QVERIFY (!hidden (true, true, true));
  }

};

QTEST_GUILESS_MAIN (TestNbmDecodeFilter)
#include "test_nbm_decode_filter.moc"
