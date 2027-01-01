// IC8TEM-Claude (29/12, voce 840, IC8TEM: «si potrebbe fare un controllo di congruenza della decodifica tra paese e
// locatore?», riga «IZ7NLJ DG1DBO R PB21 ? a2 Germany»). cty.dat vero dei sorgenti, log finto, righe finte e righe dei
// registri di dicembre. Niente radio, niente rete.
#include <QtTest>
#include <QFile>
#include <QNetworkAccessManager>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>

#include <algorithm>
#include <memory>

#include "commons.h"
#include "Configuration.hpp"
#include "DecodeClassification.hpp"
#include "DecodedGridHistory.hpp"
#include "MetaDataRegistry.hpp"
#include "logbook/logbook.h"
#include "widgets/NbmGridCountry.hpp"
#include "widgets/itoneAndicw.h"

// simboli che il programma definisce in mainwindow.cpp
namespace
{
  dec_data_t test_dec_data {};
}

dec_data_t& dec_data = test_dec_data;
int volatile itone[MAX_NUM_SYMBOLS] {};
int volatile icw[NUM_CW_SYMBOLS] {};
float gran () {return 0;}

class TestNbmGridCountry final : public QObject
{
  Q_OBJECT

  using Highlight = DecodeHighlightingModel::Highlight;

  QTemporaryDir settings_dir_;
  QNetworkAccessManager network_;   // mai usato per connessioni: serve solo al costruttore di Configuration
  std::unique_ptr<QSettings> settings_;
  std::unique_ptr<Configuration> configuration_;
  std::unique_ptr<LogBook> logbook_;

  QString data_directory () const {return QStandardPaths::writableLocation (QStandardPaths::DataLocation);}

  DecodeClassification decode (QString const& message, QString const& period = "120000", QString const& mode = "FT8") const
  {
    return classifyDecode (DecodedText {period + " -10  0.3 1500 ~  " + message}, mode, "20m", *logbook_);
  }

  static bool has (DecodeClassification const& c, Highlight h)
  {
    return std::find (c.highlights.begin (), c.highlights.end (), h) != c.highlights.end ();
  }

private Q_SLOTS:
  void initTestCase ()
  {
    register_types ();
    QStandardPaths::setTestModeEnabled (true);
    QCoreApplication::setOrganizationName ("WSJT-X");
    QCoreApplication::setApplicationName ("test_nbm_grid_country");
    QVERIFY (settings_dir_.isValid ());
    QVERIFY (QDir {}.mkpath (data_directory ()));
    QString const cty = QDir {data_directory ()}.filePath ("cty.dat");
    QFile::remove (cty);
    QVERIFY (QFile::copy (QStringLiteral (NBM_SOURCE_DIR "/cty.dat"), cty));
    settings_.reset (new QSettings {settings_dir_.filePath ("settings.ini"), QSettings::IniFormat});
    configuration_.reset (new Configuration {&network_, QDir {settings_dir_.path ()}, settings_.get (), nullptr});
    logbook_.reset (new LogBook {configuration_.get ()});
    QSignalSpy finished {logbook_.get (), &LogBook::finished_loading};
    QVERIFY (finished.count () >= 1 || finished.wait (10000));
  }

  void init ()
  {
    nbm::gridcountry::heard ().clear ();
    nbm::knownGridLookup () = {};
    callPrefixLookup () = [this] (QString const& c) {return logbook_->countries ()->lookup (c).dxcc.primary_prefix;};
  }

  void cleanupTestCase ()
  {
    callPrefixLookup () = {};
    logbook_.reset ();
    configuration_.reset ();
    settings_.reset ();
    QDir {data_directory ()}.removeRecursively ();
  }

  // voce 844 (IZ7NLJ: «142930 -9 0.5 2635 ~ IZ0DZX JN61   Japan»): un locatore non e' una stazione. Il paese e' quello del
  // nominativo; una riga senza nominativo non ha paese
  void locatorIsNotAStation ()
  {
    for (auto const * mode : {"FT8", "FT4"})
      {
        auto const c = decode ("IZ0DZX JN61", "142930", mode);
        QCOMPARE (c.sender, QString {"IZ0DZX"});
        QCOMPARE (c.grid, QString {"JN61"});
        QVERIFY (c.entity);
        QCOMPARE (c.entity->dxcc.name, QString {"Italy"});
        QVERIFY (!c.gridDoubt);
        QVERIFY (decode ("IZ0DZX PM95", "142930", mode).gridDoubt);   // voce 840: vale anche qui
      }
    QCOMPARE (decode ("JN1ABC PM95").entity->dxcc.name, QString {"Japan"});
    QCOMPARE (decode ("IZ0DZX JN1ABC PM95").entity->dxcc.name, QString {"Japan"});
    QCOMPARE (decode ("CQ IZ0DZX JN61").entity->dxcc.name, QString {"Italy"});
    for (auto const * m : {"CQ JN61", "TNX JN61", "IZ0DZX RR73"})
      {
        auto const c = decode (m);
        QVERIFY2 (c.sender.isEmpty () && !c.entity && c.highlights.empty (), m);
      }
    // il testo libero non insegna il locatore (memoria, CALL3 imparati, voto dei locatori) e non fa spot, come prima
    for (auto const * m : {"IZ0DZX JN61", "I/K1ABC JN61"}) QVERIFY2 (isCallLocatorText (m), m);
    for (auto const * m : {"CQ IZ0DZX JN61", "IZ7NLJ IZ0DZX JN61", "CQ JN61", "TNX JN61", "IZ0DZX RR73", "IZ0DZX JN1ABC", "", "TNX 73"})
      QVERIFY2 (!isCallLocatorText (m), m);
    DecodedGridHistory history;
    history.observe (DecodedText {"142930  -9  0.5 2635 ~  IZ0DZX JN61"});
    QVERIFY (history.lookup ("IZ0DZX").isEmpty ());
    QVERIFY (history.lookup ("JN61").isEmpty ());
  }

  // voce 873 (IC8TEM: «IZ0DZX JN61FW»): il locatore di 6 caratteri usciva come stazione giapponese. Un nominativo vero con la
  // stessa forma resta un nominativo
  void sixCharacterLocator ()
  {
    for (auto const * m : {"IZ0DZX JN61FW", "IZ0DZX JN61FW                       ?"})
      {
        auto const c = decode (m);
        QCOMPARE (c.sender, QString {"IZ0DZX"});
        QCOMPARE (c.grid, QString {"JN61"});
        QCOMPARE (c.entity->dxcc.name, QString {"Italy"});
        QVERIFY (isCallLocatorText (DecodedText {QString {"142930  -9  0.5 2635 ~  "} + m}.message ()));
      }
    QCOMPARE (decode ("JA1ABC PM95UQ").entity->dxcc.name, QString {"Japan"});
    QCOMPARE (decode ("JA1ABC PM95UQ").sender, QString {"JA1ABC"});
    // chiamate vere: verso un nominativo speciale, o con altro dopo
    for (auto const * m : {"IZ0DZX HB50VC", "<IZ0DZX> HB50VC", "HB50VC IZ0DZX"}) QVERIFY2 (!isCallLocatorText (m), m);
    QCOMPARE (decode ("IZ0DZX HB50VC").sender, QString {"HB50VC"});
    QCOMPARE (decode ("IZ0DZX JN61FW RR73").sender, QString {"JN61FW"});
    QCOMPARE (decode ("CQ JN61FW").sender, QString {"JN61FW"});
    QCOMPARE (decode ("IZ0DZX JN1ABC").entity->dxcc.name, QString {"Japan"});
    callPrefixLookup () = {};   // senza elenco dei paesi: come prima
    QCOMPARE (decode ("IZ0DZX JN61FW").sender, QString {"JN61FW"});
  }

  // la ricerca e' binaria: la tabella deve restare in ordine, con campi validi
  void tableSorted ()
  {
    using namespace nbm::gridcountry;
    auto const n = int (std::end (kRows) - std::begin (kRows));
    QVERIFY (n > 200);
    for (int i = 0; i < n; ++i)
      {
        if (i) QVERIFY2 (std::strcmp (kRows[i - 1].prefix, kRows[i].prefix) < 0, kRows[i].prefix);
        auto const len = std::strlen (kRows[i].fields);
        QVERIFY2 (len >= 2 && len % 2 == 0, kRows[i].prefix);
        for (char const * f = kRows[i].fields; *f; ++f) QVERIFY2 (*f >= 'A' && *f <= 'R', kRows[i].prefix);
      }
  }

  void plausible ()
  {
    using nbm::gridcountry::plausible;
    QVERIFY (plausible ("DL", "JO62"));
    QVERIFY (plausible ("DL", "jn58"));
    QVERIFY (!plausible ("DL", "PB21"));
    QVERIFY (plausible ("I", "JN70"));
    QVERIFY (plausible ("DL", "RR73"));      // la chiusura non e' un locatore
    QVERIFY (plausible ("DL", ""));
    QVERIFY (plausible ("", "PB21"));
    QVERIFY (plausible ("NONESISTE", "PB21"));   // paese non in tabella: nessun giudizio
    // il giro del mondo: AA e RA sono campi vicini
    QVERIFY (nbm::gridcountry::adjacent (0, 5, 17, 5));
    QVERIFY (!nbm::gridcountry::adjacent (0, 5, 16, 5));
  }

  void realLines_data ()
  {
    QTest::addColumn<QString> ("message");
    QTest::addColumn<bool> ("doubt");
    QTest::newRow ("foto di IC8TEM") << "IZ7NLJ DG1DBO R PB21" << true;
    QTest::newRow ("giapponese in Africa") << "IC8TEM JI0WLI JL08" << true;
    QTest::newRow ("indonesiano") << "IC8TEM YG8VEZ R BN19" << true;
    QTest::newRow ("tedesco") << "DU1IST DL0GYX PD23" << true;
    QTest::newRow ("CQ") << "CQ ND5FDN AH48" << true;
    QTest::newRow ("Samoa Americane") << "CQ KH8ABC AH45" << false;
    QTest::newRow ("tedesco in Giappone") << "CQ DG1DBO PM95" << true;
    QTest::newRow ("giapponese in Europa") << "CQ JI0WLI JO31" << true;
    QTest::newRow ("bosniaco vero") << "CQ E72ET JN94" << false;
    QTest::newRow ("romeno vero") << "3V8LL YO5USA KN16" << false;
    QTest::newRow ("italiano") << "CQ IC8TEM JN70" << false;
    QTest::newRow ("Sicilia, entita' WAE") << "CQ IT9AAA JM68" << false;
    QTest::newRow ("Pantelleria, entita' WAE") << "CQ IH9AAA JM56" << false;
    QTest::newRow ("KH6 che abita negli USA") << "CQ KH6ABC DM43" << false;
    QTest::newRow ("rapporto") << "IC8TEM DG1DBO R-13" << false;
    QTest::newRow ("RR73") << "IC8TEM DG1DBO RR73" << false;
    QTest::newRow ("portatile all'estero") << "CQ EA8/DL1ABC IL18" << false;
    QTest::newRow ("marittimo") << "CQ DL1ABC/MM GH11" << false;
  }

  void realLines ()
  {
    QFETCH (QString, message);
    QFETCH (bool, doubt);
    for (auto const * mode : {"FT8", "FT4"})
      {
        nbm::gridcountry::heard ().clear ();
        auto const c = decode (message, "120000", mode);
        QCOMPARE (c.gridDoubt, doubt);
        if (doubt) QVERIFY (c.grid.isEmpty ());
      }
    QVERIFY (!decode (message, "120000", "Q65").gridDoubt);   // solo FT8 e FT4
  }

  // niente «quadrato nuovo» e niente locatore di CALL3 al posto di quello dubbio; il paese resta
  void noNewGrid ()
  {
    auto const good = decode ("CQ DG1DBO JO30");
    QVERIFY (has (good, Highlight::Grid) && has (good, Highlight::GridBand));
    nbm::knownGridLookup () = [] (QString const&) {return QString {"JO31"};};
    auto const bad = decode ("IZ7NLJ DG1DBO R PB21");
    QVERIFY (bad.gridDoubt && bad.grid.isEmpty ());
    QVERIFY (!has (bad, Highlight::Grid) && !has (bad, Highlight::GridBand) && !has (bad, Highlight::State));
    QVERIFY (has (bad, Highlight::DXCC));
    QCOMPARE (bad.sender, QString {"DG1DBO"});
  }

  // un americano in Germania senza /P (KO4VDC JN68, 19/12): dubbio la prima volta, poi no
  void heardAgain ()
  {
    QVERIFY (decode ("A61DD KO4VDC JN68", "223030").gridDoubt);
    QVERIFY (decode ("A61DD KO4VDC JN68", "223030").gridDoubt);    // stessa riga riletta: non e' una conferma
    QVERIFY (!decode ("A61DD KO4VDC JN68", "223100").gridDoubt);
    QVERIFY (decode ("A61DD KO4VDC PB21", "223130").gridDoubt);    // un altro locatore si giudica da capo
  }

  // una riga a priori o incerta non conferma: la «a7» ripropone i messaggi del periodo prima
  void aidedLinesDoNotConfirm ()
  {
    QVERIFY (decode ("IZ7NLJ DG1DBO R PB21                 ? a2", "224530").gridDoubt);
    QVERIFY (decode ("IZ7NLJ DG1DBO R PB21                 a7", "224600").gridDoubt);
    QVERIFY (decode ("IZ7NLJ DG1DBO R PB21", "224630").gridDoubt);
    QVERIFY (decode ("IZ7NLJ DG1DBO R PB21                 a7", "224700").gridDoubt);
    QVERIFY (!decode ("IZ7NLJ DG1DBO R PB21", "224730").gridDoubt);
  }

  // chi risponde debole al mio CQ ha la sigla a2: dal secondo periodo si puo' servire
  void weakCallerConfirms ()
  {
    QVERIFY (decode ("IC8TEM KO4VDC JN68                   a2", "224530").gridDoubt);
    QVERIFY (!decode ("IC8TEM KO4VDC JN68                   a2", "224600").gridDoubt);
  }

  // l'ordine vero della finestra: classifica, ricorda, rigiudica (Multi Answer, Caccia, spot). La riga falsa non deve
  // assolversi da sola, nemmeno nei periodi dopo con un altro locatore falso; quella confermata si ricorda
  void doubtSurvivesHistory ()
  {
    DecodedGridHistory history;
    nbm::knownGridLookup () = [&history] (QString const& c) {return history.lookup (c);};
    auto line = [] (QString const& period, QString const& message) {return DecodedText {period + " -10  0.3 1500 ~  " + message};};
    auto observe = [&] (DecodedText const& d) {if (!decodeGridDoubt (d, "FT8", *logbook_)) history.observe (d);};
    auto const bad = line ("120000", "IC8TEM JI0WLI JL08");
    QVERIFY (classifyDecode (bad, "FT8", "20m", *logbook_).gridDoubt);
    observe (bad);
    QVERIFY (history.lookup ("JI0WLI").isEmpty ());
    QVERIFY (decodeGridDoubt (bad, "FT8", *logbook_));
    QVERIFY (classifyDecode (bad, "FT8", "20m", *logbook_).gridDoubt);
    observe (line ("120015", "IC8TEM JI0WLI JL08"));
    QCOMPARE (history.lookup ("JI0WLI"), QString {"JL08"});
    observe (line ("120030", "CQ IC8TEM JN70"));
    QCOMPARE (history.lookup ("IC8TEM"), QString {"JN70"});
  }

  // chi CALL3.TXT mette gia' in quel campo (o gia' sentito li') non e' dubbio
  void knownElsewhere ()
  {
    nbm::knownGridLookup () = [] (QString const& c) {return c == "KO4VDC" ? QString {"JN58"} : QString {};};
    QVERIFY (!decode ("A61DD KO4VDC JN68").gridDoubt);
    QVERIFY (decode ("A61DD KO4VDD JN68").gridDoubt);
  }

  // senza classificazione (spot, Multi Answer, Caccia) la risposta e' la stessa
  void sameAnswer ()
  {
    DecodedText const bad {"224530 -18  0.1 1464 ~  IZ7NLJ DG1DBO R PB21"}, good {"224530 -18  0.0 1619 ~  CQ E72ET JN94"};
    QVERIFY (decodeGridDoubt (bad, "FT8", *logbook_));
    QVERIFY (!decodeGridDoubt (good, "FT8", *logbook_));
    QVERIFY (!decodeGridDoubt (DecodedText {"224530 -18  0.1 1464 ~  IZ7NLJ DG1DBO RR73"}, "FT8", *logbook_));
    // voce 910: riga al limite («?» in colonna 37): il controllo vale anche li'
    auto unsure = [] (QString const& m) {return DecodedText {"224530 -18  0.1 1464 ~  " + m.leftJustified (36) + '?'};};
    QVERIFY (unsure ("IZ7NLJ DG1DBO PB21").isLowConfidence ());
    QVERIFY (decodeGridDoubt (unsure ("IZ7NLJ DG1DBO PB21"), "FT8", *logbook_));
    QVERIFY (!decodeGridDoubt (unsure ("IZ7NLJ DG1DBO JO51"), "FT8", *logbook_));
  }
};

QTEST_MAIN (TestNbmGridCountry)

#include "test_nbm_grid_country.moc"
