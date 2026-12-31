// IC8TEM-Claude (30/12, voce 841, IC8TEM: «serve pure fare la valutazione del più corretto stato usa verificando dal database
// call3 e/o dall'assegnazione dei quadrati», poi «841 la devi aggiungere»). cty.dat e state_data.bin veri dei sorgenti, log e
// CALL3 finti. Niente radio, niente rete.
#include <QtTest>
#include <QElapsedTimer>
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
#include "MetaDataRegistry.hpp"
#include "logbook/NbmAdifState.hpp"
#include "logbook/NbmUsState.hpp"
#include "logbook/logbook.h"
#include "widgets/NbmLogStates.hpp"
#include "widgets/itoneAndicw.h"

namespace
{
  dec_data_t test_dec_data {};
}

dec_data_t& dec_data = test_dec_data;
int volatile itone[MAX_NUM_SYMBOLS] {};
int volatile icw[NUM_CW_SYMBOLS] {};
float gran () {return 0;}

class TestNbmUsState final : public QObject
{
  Q_OBJECT

  using Highlight = DecodeHighlightingModel::Highlight;

  QTemporaryDir settings_dir_;
  QNetworkAccessManager network_;
  std::unique_ptr<QSettings> settings_;
  std::unique_ptr<Configuration> configuration_;
  std::unique_ptr<LogBook> logbook_;
  QHash<QString, QString> call3_;

  QString data_directory () const {return QStandardPaths::writableLocation (QStandardPaths::DataLocation);}
  QString log_file () const {return QDir {data_directory ()}.filePath ("nbmodes_log.adi");}

  DecodeClassification decode (QString const& message, QString const& band = "20m") const
  {
    return classifyDecode (DecodedText {"120000 -10  0.3 1500 ~  " + message}, "FT8", band, *logbook_);
  }

  static bool has (DecodeClassification const& c, Highlight h)
  {
    return std::find (c.highlights.begin (), c.highlights.end (), h) != c.highlights.end ();
  }

  static QByteArray record (QString const& call, QString const& grid, QString const& state = {}, QString const& band = "20m")
  {
    auto const field = [] (QString const& n, QString const& v) {return v.isEmpty () ? QString {} : QString {"<%1:%2>%3 "}.arg (n).arg (v.size ()).arg (v);};
    return (field ("call", call) + field ("gridsquare", grid) + field ("state", state) + field ("band", band) + field ("mode", "FT8")
            + field ("qso_date", "20260101") + field ("time_on", "120000")).toLatin1 ();
  }

  // log nuovo coi QSO dati, letto da capo come all'avvio
  void load (QList<QByteArray> const& records)
  {
    logbook_.reset ();
    QFile f {log_file ()};
    QVERIFY (f.open (QFile::WriteOnly));
    f.write ("prova\n<eoh>\n");
    for (auto const& r : records) f.write (r + "<eor>\n");
    f.close ();
    logbook_.reset (new LogBook {configuration_.get ()});
    QSignalSpy finished {logbook_.get (), &LogBook::finished_loading};
    QVERIFY (finished.count () >= 1 || finished.wait (10000));
  }

private Q_SLOTS:
  void initTestCase ()
  {
    register_types ();
    QStandardPaths::setTestModeEnabled (true);
    QCoreApplication::setOrganizationName ("WSJT-X");
    QCoreApplication::setApplicationName ("test_nbm_us_state");
    QVERIFY (settings_dir_.isValid ());
    QVERIFY (QDir {}.mkpath (data_directory ()));
    for (auto const * name : {"cty.dat", "state_data.bin"})
      {
        QString const to = QDir {data_directory ()}.filePath (name);
        QFile::remove (to);
        QVERIFY (QFile::copy (QStringLiteral (NBM_SOURCE_DIR "/") + name, to));
      }
    settings_.reset (new QSettings {settings_dir_.filePath ("settings.ini"), QSettings::IniFormat});
    configuration_.reset (new Configuration {&network_, QDir {settings_dir_.path ()}, settings_.get (), nullptr});
    nbm::call3LocatorLookup () = [this] (QString const& c) {return call3_.value (c);};
  }

  void init ()
  {
    call3_.clear ();
    ++nbm::call3LocatorRevision ();
    load ({});
  }

  void cleanupTestCase ()
  {
    nbm::call3LocatorLookup () = {};
    logbook_.reset ();
    configuration_.reset ();
    settings_.reset ();
    QDir {data_directory ()}.removeRecursively ();
  }

  // ogni sigla della tabella e' uno stato vero, dopo le due correzioni
  void tableNamesAreStates ()
  {
    auto const& cty = *logbook_->countries ();
    int squares {0};
    for (char a = 'A'; a <= 'R'; ++a) for (char b = 'A'; b <= 'R'; ++b) for (int n = 0; n < 100; ++n)
      {
        auto const g = QString {"%1%2%3"}.arg (a).arg (b).arg (n, 2, 10, QChar {'0'});
        auto const s = cty.findState (g);
        if (s == "**") continue;
        ++squares;
        for (auto const& one : s.split ('-')) QVERIFY2 (nbm::usStateIndex (one), qPrintable (g + ' ' + s));
      }
    QCOMPARE (squares, 696);
    QCOMPARE (cty.findState ("DM53"), QString {"AZ-NM"});
    QCOMPARE (cty.findState ("DM54"), QString {"AZ-NM"});
    QCOMPARE (cty.findState ("DM53PD"), QString {"NM"});
    QCOMPARE (cty.findState ("EN90"), QString {"OH-WV-PA"});
    QCOMPARE (cty.findState ("EN90RM"), QString {"WV"});
    QCOMPARE (nbm::usStates ().size (), 52);
  }

  void squareAndCall3 ()
  {
    QCOMPARE (decode ("CQ K7ABC DN71").state, QString {"WY"});       // quadrato in uno stato solo
    QCOMPARE (decode ("CQ W8ABC EN91").state, QString {"OH-PA"});    // incerto
    call3_ = {{"W8ABC", "EN91AR"}, {"W3ABC", "EN91VD"}, {"W2ABC", "FN20UW"}, {"W1ABC", "EN91"}, {"K7ABC", "EN91AR"}};
    QCOMPARE (decode ("CQ W8ABC EN91").state, QString {"OH"});
    QCOMPARE (decode ("CQ W3ABC EN91").state, QString {"PA"});
    QCOMPARE (decode ("CQ W2ABC EN91").state, QString {"OH-PA"});    // CALL3 in un altro quadrato: non si usa
    QCOMPARE (decode ("CQ W1ABC EN91").state, QString {"OH-PA"});    // CALL3 a 4 caratteri
    QCOMPARE (decode ("CQ K7ABC DN71").state, QString {"WY"});       // il quadrato certo vince su CALL3
  }

  // un canadese in FN03 non e' New York, e nessuno stato fuori dagli Stati Uniti
  void onlyAmericanCalls ()
  {
    for (auto const * m : {"CQ VE3ABC FN03", "CQ IC8TEM JN70", "CQ K1ABC JN70"})
      {
        auto const c = decode (m);
        QVERIFY2 (c.state.isEmpty () && !has (c, Highlight::State) && !has (c, Highlight::StateBand), m);
      }
    auto const c = decode ("CQ K2ABC FN03");
    QCOMPARE (c.state, QString {"NY"});
    QVERIFY (has (c, Highlight::State) && has (c, Highlight::StateBand));
    load ({record ("VE3ABC", "FN03"), record ("I1ABC", "JN45", "PA")});   // ne' lavorati: PA e' Palermo
    QVERIFY (has (decode ("CQ K2ABC FN03"), Highlight::State));
    QVERIFY (has (decode ("CQ W3ABC FN00"), Highlight::State));
  }

  // il campo STATE del log vale prima del locatore
  void logStateFirst ()
  {
    load ({record ("W8ABC", "EN91", "OH"), record ("K7ABC", "DN71", "co", "40m")});
    call3_ = {{"W8XYZ", "EN91AR"}, {"W3XYZ", "EN91VD"}};
    QVERIFY (!has (decode ("CQ W8XYZ EN91"), Highlight::State));
    QVERIFY (has (decode ("CQ W3XYZ EN91"), Highlight::State));
    QVERIFY (!has (decode ("CQ W9XYZ EN91"), Highlight::State));          // «OH-PA»: OH c'e' gia', nessun falso allarme
    QVERIFY (has (decode ("CQ W9XYZ EN91", "40m"), Highlight::StateBand));
    QVERIFY (has (decode ("CQ K7XYZ DN71"), Highlight::State));           // DN71 ma il log dice CO
    QVERIFY (!has (decode ("CQ K0XYZ DN70"), Highlight::State));
  }

  // senza STATE: locatore a 6 caratteri del log, poi CALL3, se no resta incerto
  void logWithoutState ()
  {
    call3_ = {{"W8XYZ", "EN91AR"}, {"W3XYZ", "EN91VD"}};
    load ({record ("W3ABC", "EN91VD")});
    QVERIFY (!has (decode ("CQ W3XYZ EN91"), Highlight::State));
    QVERIFY (has (decode ("CQ W8XYZ EN91"), Highlight::State));
    load ({record ("W8ABC", "EN91")});
    QVERIFY (has (decode ("CQ W8XYZ EN91"), Highlight::State));
    QVERIFY (!has (decode ("CQ W9XYZ EN91"), Highlight::State));          // «OH-PA» gia' lavorato com'e'
    call3_.insert ("W8ABC", "EN91AR");                                    // CALL3 riletto dopo il log
    ++nbm::call3LocatorRevision ();
    QVERIFY (!has (decode ("CQ W8XYZ EN91"), Highlight::State));
    QVERIFY (has (decode ("CQ W3XYZ EN91"), Highlight::State));
  }

  // QSO nuovo: stato scritto nel log e subito lavorato, come dopo un riavvio
  void newContact ()
  {
    call3_ = {{"W8ABC", "EN91AR"}, {"W8XYZ", "EN91AR"}};
    QVERIFY (has (decode ("CQ W8XYZ EN91"), Highlight::State));
    QVERIFY (logbook_->add ("W8ABC", "EN91", "20m", "FT8", record ("W8ABC", "EN91", "OH")));
    QVERIFY (!has (decode ("CQ W8XYZ EN91"), Highlight::State));
    QVERIFY (has (decode ("CQ W8XYZ EN91", "40m"), Highlight::StateBand));
    // la stessa voce, prima senza stato e poi con lo stato: il numero di voci non cambia
    call3_.clear ();
    ++nbm::call3LocatorRevision ();
    load ({record ("W3ABC", "EN91")});
    call3_ = {{"W3XYZ", "EN91VD"}};
    QVERIFY (has (decode ("CQ W3XYZ EN91"), Highlight::State));
    QVERIFY (logbook_->add ("W3ABC", "EN91", "20m", "FT8", record ("W3ABC", "EN91", "PA")));
    QVERIFY (!has (decode ("CQ W3XYZ EN91"), Highlight::State));
  }

  // Caccia e campo STATE del log: solo gli stati certi
  void sureOnly ()
  {
    call3_ = {{"W8ABC", "EN91AR"}};
    QCOMPARE (nbm::sureUsState ("K", decode ("CQ W8ABC EN91").state), QString {"OH"});
    QVERIFY (nbm::sureUsState ("K", decode ("CQ W9ABC EN91").state).isEmpty ());
    QVERIFY (nbm::adifWithUsState ("x", "K", nbm::usState (*logbook_->countries (), "W8ABC", "EN91")).contains ("<state:2>OH"));
    QVERIFY (!nbm::adifWithUsState ("x", "K", nbm::usState (*logbook_->countries (), "W9ABC", "EN91")).contains ("state"));
  }

  // voce 858: il comando del menu del log riempie solo i vuoti
  void fillsOnlyEmptyStates ()
  {
    call3_ = {{"W8ABC", "EN91AR"}};
    auto const& cty = *logbook_->countries ();
    auto const isUsa = [&cty] (QString const& c) {return !nbm::sureUsState (cty.lookup (c).dxcc.primary_prefix, "OH").isEmpty ();};
    auto const stateOf = [&cty] (QString const& c, QString const& g) {return nbm::sureUsState ("K", nbm::usState (cty, c, g));};
    auto const rec = [] (QString const& c, QString const& g, QString const& s = {}) {return QString::fromLatin1 (record (c, g, s)).trimmed ();};
    QStringList const log {rec ("K7ABC", "DN71"), rec ("W8ABC", "EN91"), rec ("W9ABC", "EN91"), rec ("K7ABC", "DN71", "CO"), rec ("VE3ABC", "FN03")
      , rec ("W1ABC", {}), rec ("I1ABC", "JN45", "PA"), rec ("K1ABC", "JN70"), rec ("K7ABC", "DN71") + " <DXCC:1>1 <COMMENT:6>città!", rec ("KL7AB", "BP51")};
    auto const r = nbm::logbook::fillUsStates (log, isUsa, stateOf);
    QCOMPARE (r.filled, 3);
    QCOMPARE (r.unsure, 2);     // W9ABC a cavallo, K1ABC in Italia
    QCOMPARE (r.noGrid, 1);
    QCOMPARE (r.records.size (), log.size ());
    auto const state = [&r] (int i) {return nbm::logbook::field (r.records[i], "STATE");};
    QCOMPARE (state (0), QString {"WY"});
    QCOMPARE (state (1), QString {"OH"});
    QCOMPARE (state (9), QString {"AK"});
    for (int i : {2, 3, 4, 5, 6, 7, 8}) QCOMPARE (r.records[i], log[i]);           // identici, campo per campo
    QCOMPARE (nbm::logbook::setField (r.records[0], "STATE", {}), log[0]);          // si aggiunge solo STATE
    auto const again = nbm::logbook::fillUsStates (r.records, isUsa, stateOf);
    QCOMPARE (again.filled, 0);
    QCOMPARE (again.records, r.records);
    QStringList big;
    for (int i = 0; i < 50000; ++i) big << log[i % log.size ()];
    QElapsedTimer t;
    t.start ();
    nbm::logbook::fillUsStates (big, isUsa, stateOf);
    qInfo ("stati mancanti su 50.000 QSO: %lld ms", t.elapsed ());
    QVERIFY (t.elapsed () < 10000);
  }

  // voce 867: i 50 stati per banda dal log
  void statesByBand ()
  {
    auto const rec = [] (QString const& call, QString const& band, QString const& more) {
        return QString {"<CALL:%1>%2 <BAND:%3>%4 %5"}.arg (call.size ()).arg (call).arg (band.size ()).arg (band, more);
      };
    auto const isUsa = [] (QString const& c) {return c.startsWith ('K') || c.startsWith ('W');};
    auto const stateOf = [] (QString const&, QString const& g) {return g == "DN71" ? QString {"WY"} : QString {};};
    auto const t = nbm::logbook::usStatesByBand ({
        rec ("K8AA", "20m", "<STATE:2>OH"), rec ("K8AB", "20M", "<STATE:2>OH <LOTW_QSL_RCVD:1>Y"), rec ("K8AC", "70cm", "<STATE:2>oh"),
        rec ("W3AA", "160m", "<STATE:2>DC <QSL_RCVD:1>Y"),                 // vale Maryland
        rec ("K7AA", "20m", "<GRIDSQUARE:4>DN71"),                         // dal quadrato
        rec ("K9AA", "20m", "<GRIDSQUARE:4>EN91"),                         // incerto
        rec ("IT9AA", "20m", "<STATE:2>PA"), rec ("IK2AA", "20m", "<STATE:2>MI <DXCC:3>248"), rec ("KB3AA", "20m", "<STATE:2>PA <DXCC:3>248"),
        rec ("KL7AA", "2m", "<STATE:2>AK <DXCC:1>6"), rec ("K1AA", "", "<STATE:2>CT")}, isUsa, stateOf);
    QCOMPARE (t.states.size (), 50);
    QCOMPARE (t.bands, (QStringList {"160m", "20m", "2m", "70cm"}));
    QCOMPARE (t.at ("OH", "20m"), 2);
    QCOMPARE (t.at ("OH", "70cm"), 1);
    QCOMPARE (t.at ("OH", "2m"), 0);
    QCOMPARE (t.at ("MD", "160m"), 2);
    QCOMPARE (t.at ("WY", "20m"), 1);
    QCOMPARE (t.at ("AK", "2m"), 1);
    for (auto const * s : {"PA", "MI", "CT"}) QCOMPARE (t.any (s), 0);
    QCOMPARE (t.unknown, 1);
    QCOMPARE (t.count ("20m", 1), 2);
    QCOMPARE (t.count ("20m", 2), 1);
    QCOMPARE (t.count ({}, 1), 4);
    QCOMPARE (t.count ({}, 2), 2);
  }

  // PC lenti: il costo di una riga e del rifacimento con 20.000 QSO
  void cost ()
  {
    QList<QByteArray> records;
    for (int i = 0; i < 20000; ++i)
      {
        QString const call = QString {"W%1%2%3%4"}.arg (i % 10).arg (QChar {'A' + i / 10 % 26}).arg (QChar {'A' + i / 260 % 26}).arg (QChar {'A' + i / 6760 % 26});
        records << record (call, "EN91");
        call3_.insert (call, "EN91AR");
      }
    load (records);
    QElapsedTimer t;
    t.start ();
    QVERIFY (!has (decode ("CQ W8AAA EN91"), Highlight::State));
    auto const first = t.nsecsElapsed () / 1000000.0;
    t.restart ();
    for (int i = 0; i < 1000; ++i) decode ("CQ W8AAA EN91");
    qInfo ("20.000 QSO: prima riga %.1f ms, poi %.1f us a riga", first, t.nsecsElapsed () / 1000000.0);
    QVERIFY (first < 2000);
  }
};

QTEST_MAIN (TestNbmUsState)

#include "test_nbm_us_state.moc"
