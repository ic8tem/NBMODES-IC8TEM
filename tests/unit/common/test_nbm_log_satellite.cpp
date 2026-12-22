// IC8TEM-Claude (22/12, voce 660, IV3DXW: «la scrittura della frequenza TX, RX, il modo SAT e il nome SAT nei campi [...] la devo
// mettere a mano»): la finestra Log QSO vera con un QSO su RS-44 e su QO-100. Campi gia' riempiti, ADIF completo, e dopo il QSO
// tornano le scelte dell'operatore.
// Configurazione, log ed elenco dei satelliti FINTI in una cartella temporanea (QStandardPaths in modo test), nominativi
// inventati: mai il log vero. Niente radio, niente rete, niente trasmissione.
#include <QtTest>
#include <QComboBox>
#include <QFile>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QRegularExpression>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>

#include <memory>

#include "commons.h"
#include "Configuration.hpp"
#include "MetaDataRegistry.hpp"
#include "NbmCrossband.hpp"
#include "NbmSatMode.hpp"
#include "logbook/logbook.h"
#include "widgets/itoneAndicw.h"
#include "widgets/logqso.h"

// simboli che il programma definisce in mainwindow.cpp
namespace
{
  dec_data_t test_dec_data {};
}

dec_data_t& dec_data = test_dec_data;
int volatile itone[MAX_NUM_SYMBOLS] {};
int volatile icw[NUM_CW_SYMBOLS] {};
float gran () {return 0;}

namespace
{
  constexpr int txAudio = 1500, rxAudio = 1200;

  // le frequenze del log come le calcola il programma (MainWindow::captureLogQso). pair vuoto = QSO normale
  QsoLogData qso (QString const& pair, qint64 dial, bool window = false)
  {
    nbm::crossband::Profile profile;
    for (auto const& p : nbm::crossband::builtIn ()) if (p.id == pair) profile = p;
    auto const f = nbm::crossband::logFrequencies (profile.id.isEmpty () ? nullptr : &profile, dial, txAudio, rxAudio);
    QsoLogData d;
    d.call = QStringLiteral ("K1ABC");
    d.grid = QStringLiteral ("FN42");
    d.mode = QStringLiteral ("FT4");
    d.rptSent = QStringLiteral ("-08");
    d.rptRcvd = QStringLiteral ("-12");
    d.dateTimeOn = QDateTime {QDate {2026, 12, 22}, QTime {21, 0, 0}, Qt::UTC};
    d.dateTimeOff = d.dateTimeOn.addSecs (30);
    d.myCall = QStringLiteral ("W9XYZ");
    d.myGrid = QStringLiteral ("EN37");
    d.dialFreq = Radio::Frequency (f.freq);
    d.freqRx = Radio::Frequency (f.freqRx);
    d.satName = f.satName;
    d.nbmNoDialog = !window;   // registrazione da sola, la finestra non si vede
    return d;
  }

  // campo di un record ADIF; nullo se manca
  QString field (QByteArray const& adif, char const * name)
  {
    auto const text = QString::fromLatin1 (adif);
    auto const m = QRegularExpression {QStringLiteral ("<%1:(\\d+)>").arg (QLatin1String (name)),
                                       QRegularExpression::CaseInsensitiveOption}.match (text);
    return m.hasMatch () ? text.mid (m.capturedEnd (), m.captured (1).toInt ()) : QString {};
  }
}

class TestNbmLogSatellite final : public QObject
{
  Q_OBJECT

  QTemporaryDir settings_dir_;
  QNetworkAccessManager network_;   // mai usato per connessioni: serve solo al costruttore di Configuration
  std::unique_ptr<QSettings> settings_;
  std::unique_ptr<Configuration> configuration_;
  std::unique_ptr<LogBook> logbook_;
  std::unique_ptr<LogQSO> dialog_;

  QString data_directory () const
  {
    return QStandardPaths::writableLocation (QStandardPaths::DataLocation);
  }

  // la finestra come la apre il programma, con le scelte che l'operatore ha salvato (caselle «salva» accese)
  void open (QString const& satellite = {}, QString const& mode = {}, QString const& freqRx = {})
  {
    dialog_.reset ();
    settings_->remove ("LogQSO");
    if (!satellite.isEmpty ())
      {
        settings_->beginGroup ("LogQSO");
        for (auto const * box : {"SavePropMode", "SaveSatellite", "SaveSatMode", "SaveFreqRx"}) settings_->setValue (box, true);
        settings_->setValue ("PropMode", "SAT");
        settings_->setValue ("Satellite", satellite);
        settings_->setValue ("SatMode", mode);
        settings_->setValue ("FreqRx", freqRx);
        settings_->endGroup ();
      }
    dialog_.reset (new LogQSO {QString {}, settings_.get (), configuration_.get (), logbook_.get ()});
  }

  QString choice (char const * combo) const {return dialog_->findChild<QComboBox *> (combo)->currentData ().toString ();}
  QString text (char const * edit) const {return dialog_->findChild<QLineEdit *> (edit)->text ();}
  // propagazione, satellite, modo del satellite e frequenza RX come si leggono nella finestra
  QStringList shown () const
  {
    return {choice ("comboBoxPropMode"), choice ("comboBoxSatellite"), choice ("comboBoxSatMode"), text ("freqRx")};
  }

  // registra un QSO e restituisce il suo record ADIF
  QByteArray log (QsoLogData const& data)
  {
    QSignalSpy accepted {dialog_.get (), &LogQSO::acceptQSO};
    dialog_->initLogQSO (data);
    if (!data.nbmNoDialog) dialog_->accept ();
    return 1 == accepted.count () ? accepted.first ().last ().toByteArray () : QByteArray {};
  }

  // gli stessi quattro campi nel record ADIF
  QStringList written (QByteArray const& adif) const
  {
    return {field (adif, "prop_mode"), field (adif, "sat_name"), field (adif, "sat_mode"), field (adif, "freq_rx")};
  }

private Q_SLOTS:
  void initTestCase ()
  {
    register_types ();
    QStandardPaths::setTestModeEnabled (true);
    QCoreApplication::setOrganizationName ("WSJT-X");
    QCoreApplication::setApplicationName ("test_nbm_log_satellite");
    QVERIFY (settings_dir_.isValid ());
    QVERIFY (QDir {}.mkpath (data_directory ()));
    QFile satellites {QDir {data_directory ()}.filePath ("sat.dat")};
    QVERIFY (satellites.open (QIODevice::WriteOnly | QIODevice::Text));
    satellites.write ("AO-7|AMSAT-OSCAR 7\nQO-100|Qatar-OSCAR 100\nRS-44|Radio Sputnik 44\n");
    satellites.close ();
    settings_.reset (new QSettings {settings_dir_.filePath ("settings.ini"), QSettings::IniFormat});
    configuration_.reset (new Configuration {&network_, QDir {settings_dir_.path ()}, settings_.get (), nullptr});
    logbook_.reset (new LogBook {configuration_.get ()});
  }

  void cleanupTestCase ()
  {
    dialog_.reset ();
    logbook_.reset ();
    configuration_.reset ();
    settings_.reset ();
    QDir {data_directory ()}.removeRecursively ();
  }

  // niente da scrivere a mano: salita, discesa, SAT, nome e modo del satellite
  void nothingLeftToWriteByHand_data ()
  {
    QTest::addColumn<QString> ("pair");
    QTest::addColumn<qint64> ("dial");
    QTest::addColumn<QString> ("satellite");
    QTest::addColumn<QString> ("mode");
    QTest::addColumn<QString> ("band");
    QTest::addColumn<QString> ("freq");
    QTest::addColumn<QString> ("bandRx");
    QTest::addColumn<QString> ("freqRx");
    QTest::newRow ("RS-44") << "rs44" << 435612000LL << "RS-44" << "VU" << "2m" << "145.991500" << "70cm" << "435.613200";
    QTest::newRow ("QO-100") << "qo100-ft4" << 10489544000LL << "QO-100" << "SX" << "13cm" << "2400.045500" << "3cm" << "10489.545200";
    // coppia spenta, dial sulla discesa del QO-100 (voce 300)
    QTest::newRow ("QO-100, dial only") << "" << 10489540000LL << "QO-100" << "SX" << "13cm" << "2400.041500" << "3cm" << "10489.541200";
  }

  void nothingLeftToWriteByHand ()
  {
    QFETCH (QString, pair); QFETCH (qint64, dial); QFETCH (QString, satellite); QFETCH (QString, mode);
    QFETCH (QString, band); QFETCH (QString, freq); QFETCH (QString, bandRx); QFETCH (QString, freqRx);
    QStringList const fields {"SAT", satellite, mode, freqRx};

    // con la finestra davanti: l'operatore vede i campi gia' pieni e preme OK
    open ();
    QSignalSpy accepted {dialog_.get (), &LogQSO::acceptQSO};
    dialog_->initLogQSO (qso (pair, dial, true));
    QVERIFY (dialog_->isVisible ());
    QCOMPARE (shown (), fields);
    QCOMPARE (text ("freqTx"), freq);
    dialog_->accept ();
    QCOMPARE (accepted.count (), 1);
    auto adif = accepted.first ().last ().toByteArray ();
    QCOMPARE (written (adif), fields);

    // registrazione da sola, senza finestra
    open ();
    adif = log (qso (pair, dial));
    QCOMPARE (written (adif), fields);
    QCOMPARE (field (adif, "band"), band);
    QCOMPARE (field (adif, "freq"), freq);
    QCOMPARE (field (adif, "band_rx"), bandRx);
  }

  // dopo il satellite un QSO in HF non porta con se' niente
  void theNextQsoIsClean ()
  {
    open ();
    QVERIFY (!log (qso ("rs44", 435612000LL)).isEmpty ());
    auto const adif = log (qso ({}, 14080000LL));
    QCOMPARE (field (adif, "band"), QString {"20m"});
    for (auto const * name : {"prop_mode", "sat_name", "sat_mode", "freq_rx", "band_rx"}) QVERIFY2 (field (adif, name).isNull (), name);
  }

  // le scelte salvate per un altro satellite: fuori dal QSO, e dopo di nuovo al loro posto
  void savedChoicesOfAnotherSatellite ()
  {
    QStringList const mine {"SAT", "AO-7", "B", "145.950"};
    open (mine.at (1), mine.at (2), mine.at (3));
    QCOMPARE (written (log (qso ("rs44", 435612000LL, true))), (QStringList {"SAT", "RS-44", "VU", "435.613200"}));
    QVERIFY (!dialog_->isVisible ());
    QCOMPARE (shown (), mine);
    QCOMPARE (written (log (qso ("qo100-ft4", 10489544000LL))), (QStringList {"SAT", "QO-100", "SX", "10489.545200"}));
    QCOMPARE (written (log (qso ({}, 435100000LL))), mine);   // QSO senza coppia: decidono le caselle «salva», come prima
  }

  // coppia personale fra due bande senza sigla: il modo resta vuoto, a meno che l'operatore l'abbia salvato per quel satellite
  void pairWithoutACode ()
  {
    auto data = qso ("rs44", 435612000LL);
    data.dialFreq = 5760000000ULL;
    data.satName = QStringLiteral ("RS-44");
    open ();
    QVERIFY (field (log (data), "sat_mode").isNull ());
    open ("AO-7", "B", "145.950");
    QVERIFY (field (log (data), "sat_mode").isNull ());
    open ("RS-44", "JA", "145.950");
    QCOMPARE (field (log (data), "sat_mode"), QString {"JA"});
  }

  // ogni sigla che il programma sa scegliere e' nell'elenco della finestra: se no il campo resterebbe vuoto
  void everyCodeIsInTheList ()
  {
    open ();
    auto const * list = dialog_->findChild<QComboBox *> ("comboBoxSatMode");
    int codes = 0;
    qint64 const bands[] {21200000LL, 29450000LL, 145950000LL, 435100000LL, 1269000000LL, 2400040000LL, 10489540000LL};
    for (auto up : bands)
      for (auto down : bands)
        {
          auto const code = nbm::satmode::code (up, down);
          if (code.isEmpty ()) continue;
          ++codes;
          QVERIFY2 (list->findData (code) >= 0, qPrintable (code));
        }
    QCOMPARE (codes, 11);
  }

  // un satellite che non e' nell'elenco: nome e modo ci sono lo stesso
  void satelliteOutOfTheList ()
  {
    auto data = qso ("rs44", 435612000LL);
    data.satName = QStringLiteral ("NEW-1");
    open ();
    QCOMPARE (written (log (data)), (QStringList {"SAT", "NEW-1", "VU", "435.613200"}));
  }

  // split 160 m: due frequenze ma nessun satellite
  void splitIsNotASatellite ()
  {
    open ("AO-7", "B", "145.950");
    auto const adif = log (qso ("160asia", 1908000LL));
    QCOMPARE (field (adif, "freq_rx"), QString {"1.909200"});
    for (auto const * name : {"prop_mode", "sat_name", "sat_mode"}) QVERIFY2 (field (adif, name).isNull (), name);
  }
};

QTEST_MAIN (TestNbmLogSatellite)

#include "test_nbm_log_satellite.moc"
