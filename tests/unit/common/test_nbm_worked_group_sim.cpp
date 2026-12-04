// IC8TEM-Claude (4/12, prove simulate): C16 "lavorati per gruppo di bande" (LogBook::match con l'opzione
// accesa o spenta, nbm::workedGroupBands e guardia VHF-up). Log ADIF finto e cty.dat finto in una cartella
// temporanea (QStandardPaths in modo test): niente radio, niente rete, niente trasmissione.
#include <QtTest>
#include <QFile>
#include <QNetworkAccessManager>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>

#include <memory>
#include <sstream>

#include <boost/log/core.hpp>
#include <boost/log/expressions.hpp>
#include <boost/log/trivial.hpp>
#include <boost/log/utility/setup/console.hpp>

#include "commons.h"
#include "Configuration.hpp"
#include "MetaDataRegistry.hpp"
#include "logbook/BandGroups.hpp"
#include "logbook/logbook.h"
#include "widgets/itoneAndicw.h"

// IC8TEM-Claude (4/12, prove simulate): simboli che il programma definisce in mainwindow.cpp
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
  // IC8TEM-Claude (4/12, prove simulate): cattura del log verboso (Boost.Log) in memoria, solo il messaggio
  class LogCapture
  {
  public:
    LogCapture () : sink_ {boost::log::add_console_log (output_, boost::log::keywords::format = "%Message%")}
    {
      sink_->set_filter (boost::log::trivial::severity >= boost::log::trivial::info);
    }
    ~LogCapture () {boost::log::core::get ()->remove_sink (sink_);}
    QString text () const
    {
      sink_->flush ();
      return QString::fromStdString (output_.str ());
    }

  private:
    std::ostringstream output_;
    boost::shared_ptr<boost::log::sinks::synchronous_sink<boost::log::sinks::text_ostream_backend>> sink_;
  };

  struct MatchResult
  {
    bool call {};
    bool country {};
    bool grid {};
  };
}

class TestNbmWorkedGroupSim final : public QObject
{
  Q_OBJECT

  QTemporaryDir settings_dir_;
  QNetworkAccessManager network_;   // mai usato per connessioni: serve solo al costruttore di Configuration
  std::unique_ptr<QSettings> settings_;
  std::unique_ptr<Configuration> configuration_;
  std::unique_ptr<LogBook> logbook_;
  bool initial_by_group_ {false};

  QString data_directory () const
  {
    return QStandardPaths::writableLocation (QStandardPaths::DataLocation);
  }

  bool write_data_file (QString const& name, QByteArray const& contents)
  {
    QFile file {QDir {data_directory ()}.filePath (name)};
    return file.open (QIODevice::WriteOnly | QIODevice::Text) && file.write (contents) == contents.size ();
  }

  MatchResult match (QString const& call, QString const& grid, QString const& band) const
  {
    MatchResult r;
    bool continent, cq, itu;
    logbook_->match (call, "FT8", grid, logbook_->countries ()->lookup (call),
                     r.call, r.country, r.grid, continent, cq, itu, band);
    return r;
  }

private Q_SLOTS:
  void initTestCase ()
  {
    register_types ();
    QStandardPaths::setTestModeEnabled (true);
    QCoreApplication::setOrganizationName ("WSJT-X");
    QCoreApplication::setApplicationName ("test_nbm_worked_group_sim");
    QVERIFY (settings_dir_.isValid ());
    QVERIFY (QDir {}.mkpath (data_directory ()));
    // IC8TEM-Claude (4/12, prove simulate): due entita' finte, K/W (Stati Uniti) e VE (Canada)
    QVERIFY (write_data_file ("cty.dat", QByteArray {
      "Test USA:5:8:NA:37:-96:-5:K\nK,W;\n"
      "Test Canada:5:9:NA:45:-75:-5:VE\nVE;\n"}));
    // IC8TEM-Claude (4/12, prove simulate): log finto. K1ABC solo in 20 m (HF); W1XYZ solo in 6 m (VHF-up);
    // VE1AA solo in 6 m (in 2 m il Canada non e' mai stato lavorato); K2AAA in 2 m da FN42, cosi' in 2 m
    // il DXCC "Test USA" e il quadrato FN42 sono gia' lavorati
    QVERIFY (write_data_file ("nbmodes_log.adi", QByteArray {
      "NBMODES prove simulate<EOH>\n"
      "<CALL:5>K1ABC<GRIDSQUARE:4>FN31<BAND:3>20M<MODE:3>FT8<QSO_DATE:8>20261201<TIME_ON:6>120000<EOR>\n"
      "<CALL:5>W1XYZ<GRIDSQUARE:4>FN42<BAND:2>6M<MODE:3>FT8<QSO_DATE:8>20261201<TIME_ON:6>121500<EOR>\n"
      "<CALL:5>VE1AA<GRIDSQUARE:4>FN74<BAND:2>6M<MODE:3>FT8<QSO_DATE:8>20261201<TIME_ON:6>123000<EOR>\n"
      "<CALL:5>K2AAA<GRIDSQUARE:4>FN42<BAND:2>2M<MODE:3>FT8<QSO_DATE:8>20261201<TIME_ON:6>124500<EOR>\n"
      "<CALL:5>K3SEP<GRIDSQUARE:4>FN20<BAND:3>20M<MODE:3>FT8<QSO_DATE:8>20261201<TIME_ON:6>130000<EOR>\n"}));
    settings_.reset (new QSettings {settings_dir_.filePath ("settings.ini"), QSettings::IniFormat});
    settings_->clear ();
    configuration_.reset (new Configuration {&network_, QDir {settings_dir_.path ()}, settings_.get (), nullptr});
    logbook_.reset (new LogBook {configuration_.get ()});
    QSignalSpy finished {logbook_.get (), &LogBook::finished_loading};
    QVERIFY (finished.count () >= 1 || finished.wait (10000));
    // controllo del log finto: K1ABC in 20 m c'e'
    QVERIFY (logbook_->worked_before ().call_worked ("K1ABC", {}, "20M"));
    initial_by_group_ = LogBook::callWorkedByGroup ();
  }

  void cleanupTestCase ()
  {
    LogBook::setCallWorkedByGroup (initial_by_group_);
    logbook_.reset ();
    configuration_.reset ();
    settings_.reset ();
    QDir {data_directory ()}.removeRecursively ();
  }

  void cleanup ()
  {
    LogBook::setCallWorkedByGroup (false);
  }

  // IC8TEM-Claude (4/12, prove simulate): i due gruppi di bande usati da C16
  void workedGroupBandsSplitsHfAndVhfUp ()
  {
    auto const& hf = nbm::workedGroupBands ("40m");
    QVERIFY (hf.contains ("20M"));
    QVERIFY (hf.contains ("160M"));
    QVERIFY (!hf.contains ("6M"));
    auto const& vup = nbm::workedGroupBands (" 2M ");
    QVERIFY (vup.contains ("6M"));
    QVERIFY (vup.contains ("70CM"));
    QVERIFY (vup.contains ("3CM"));
    QVERIFY (!vup.contains ("10M"));
    QVERIFY (nbm::workedGroupBands ("8M").isEmpty ());     // 40 MHz: fuori dai due gruppi
    QVERIFY (nbm::workedGroupBands ("2190M").isEmpty ());
    QVERIFY (nbm::workedGroupBands ({}).isEmpty ());
  }

  // IC8TEM-Claude (4/12, prove simulate): K1ABC lavorato in 20 m, decodificato in 40 m
  void hfGroupCountsOnlyWithOptionOn ()
  {
    LogBook::setCallWorkedByGroup (false);
    QVERIFY (match ("K1ABC", "FN31", "20M").call);   // stessa banda: lavorato comunque
    QVERIFY (!match ("K1ABC", "FN31", "40M").call);  // opzione spenta: banda per banda
    QVERIFY (!match ("K1ABC", "FN31", "160M").call);

    LogBook::setCallWorkedByGroup (true);
    QVERIFY (LogBook::callWorkedByGroup ());
    QVERIFY (match ("K1ABC", "FN31", "20M").call);
    QVERIFY (match ("K1ABC", "FN31", "40M").call);   // opzione accesa: vale tutto l'HF
    QVERIFY (match ("K1ABC", "FN31", "160M").call);
    QVERIFY (match ("K1ABC", "FN31", "10m").call);   // banda minuscola: stesso gruppo
    QVERIFY (!match ("K1ABC", "FN31", "6M").call);   // il gruppo HF non arriva ai 6 m
    QVERIFY (!match ("K1ABC", "FN31", "8M").call);   // 8 m fuori gruppo: banda per banda
    // IC8TEM-Claude (4/12, prove simulate): banda vuota = "qualsiasi banda" (WorkedBefore::call_worked,
    // come in WSJT-X): K1ABC e' lavorato in 20 m, quindi risulta lavorato a prescindere dal gruppo
    QVERIFY (match ("K1ABC", "FN31", {}).call);
    QVERIFY (!match ("K9NEW", "EM10", {}).call);     // mai lavorato: nuovo anche senza banda
    QVERIFY (!match ("K9NEW", "EM10", "40M").call);  // mai lavorato: resta nuovo

    LogBook::setCallWorkedByGroup (false);
    QVERIFY (!match ("K1ABC", "FN31", "40M").call);  // rispenta: torna banda per banda
  }

  // IC8TEM-Claude (4/12, prove simulate): gruppo VHF-up quando in 2 m DXCC e quadrato sono gia' lavorati
  void vhfUpGroupCountsWhenNothingNew ()
  {
    LogBook::setCallWorkedByGroup (false);
    QVERIFY (!match ("W1XYZ", "FN42", "2M").call);
    LogBook::setCallWorkedByGroup (true);
    auto const r = match ("W1XYZ", "FN42", "2M");
    QVERIFY (r.country);
    QVERIFY (r.grid);
    QVERIFY (r.call);                                // lavorato in 6 m: conta in 2 m
    // 70 cm: stesso gruppo, ma il DXCC non e' mai stato lavorato in 70 cm, quindi la guardia lo tiene nuovo
    QVERIFY (!match ("W1XYZ", "FN42", "70CM").call);
    QVERIFY (!match ("W1XYZ", "FN42", "20M").call);  // il gruppo VHF-up non scende in HF
  }

  // IC8TEM-Claude (4/12, prove simulate): guardia VHF-up, quadrato nuovo in 2 m: resta nuovo anche se lavorato in 6 m
  void vhfUpGuardKeepsNewGrid ()
  {
    LogBook::setCallWorkedByGroup (true);
    auto const r = match ("W1XYZ", "FN31", "2M");    // FN31 mai lavorato in 2 m
    QVERIFY (r.country);
    QVERIFY (!r.grid);
    QVERIFY (!r.call);
    // senza locatore il quadrato non conta: DXCC gia' lavorato in 2 m, quindi il gruppo vale
    QVERIFY (match ("W1XYZ", {}, "2M").call);
  }

  // IC8TEM-Claude (4/12, prove simulate): guardia VHF-up, DXCC nuovo in 2 m: resta nuovo anche se lavorato in 6 m
  void vhfUpGuardKeepsNewDxcc ()
  {
    LogBook::setCallWorkedByGroup (true);
    auto const r = match ("VE1AA", {}, "2M");        // Canada mai lavorato in 2 m
    QVERIFY (!r.country);
    QVERIFY (!r.call);
    QVERIFY (!match ("VE1AA", "FN74", "2M").call);   // anche con il locatore
    QVERIFY (match ("VE1AA", "FN74", "6M").call);    // nella sua banda resta lavorato
  }

  // IC8TEM-Claude (4/12, prove simulate): in HF la guardia non c'e': DXCC e quadrato nuovi non contano
  void hfHasNoGuard ()
  {
    LogBook::setCallWorkedByGroup (true);
    auto const r = match ("K1ABC", "JN70", "17M");   // quadrato e DXCC mai lavorati in 17 m
    QVERIFY (!r.country);
    QVERIFY (!r.grid);
    QVERIFY (r.call);
  }

  // IC8TEM-Claude (4/12, prove simulate): righe "C16 GRUPPO BANDE" nel log verboso, una sola per (nominativo, banda).
  // Gli insiemi di logbook.cpp valgono per tutto il processo: qui si usano nominativi e bande non toccati dalle
  // prove precedenti (K3SEP in 15 m e 12 m; W1XYZ in 23 cm per la riga "resta nuovo")
  void verboseLinesOncePerCallAndBand ()
  {
    LogCapture capture;
    LogBook::setCallWorkedByGroup (true);
    for (int i = 0; i < 3; ++i) QVERIFY (match ("K3SEP", "FN20", "15M").call);
    QVERIFY (match ("K3SEP", "FN20", "15m").call);   // banda minuscola: stessa chiave, nessuna riga in piu'
    QVERIFY (match ("K3SEP", "FN20", "12M").call);
    QVERIFY (match ("K3SEP", "FN20", "12M").call);

    // guardia VHF-up in 23 cm: DXCC e quadrato mai lavorati in 23 cm, W1XYZ lavorato in 6 m
    for (int i = 0; i < 3; ++i) QVERIFY (!match ("W1XYZ", "FN42", "23CM").call);
    // mai lavorato nel gruppo VHF-up, quadrato nuovo in 2 m: resta nuovo e non scrive righe
    QVERIFY (!match ("K9NEW", "EM10", "2M").call);

    auto const text = capture.text ();
    QCOMPARE (text.count ("C16 GRUPPO BANDE: K3SEP lavorato su 20M conta come lavorato su 15M (gruppo HF)"), 1);
    QCOMPARE (text.count ("C16 GRUPPO BANDE: K3SEP lavorato su 20M conta come lavorato su 12M (gruppo HF)"), 1);
    QCOMPARE (text.count ("C16 GRUPPO BANDE: W1XYZ resta nuovo su 23CM (DXCC nuovo) anche se lavorato su 6M"), 1);
    // nessuna riga per chi resta nuovo senza essere mai stato lavorato nel gruppo
    QVERIFY (!text.contains ("K9NEW"));
  }

  // IC8TEM-Claude (4/12, prove simulate): la riga "opzione accesa/spenta" solo quando lo stato cambia
  void verboseOptionLineOnlyOnChange ()
  {
    LogBook::setCallWorkedByGroup (false);
    LogCapture capture;
    LogBook::setCallWorkedByGroup (false);
    LogBook::setCallWorkedByGroup (true);
    LogBook::setCallWorkedByGroup (true);
    LogBook::setCallWorkedByGroup (false);
    auto const text = capture.text ();
    QCOMPARE (text.count ("C16 GRUPPO BANDE: opzione accesa"), 1);
    QCOMPARE (text.count ("C16 GRUPPO BANDE: opzione spenta"), 1);
    QVERIFY (!text.contains ("all'avvio"));
  }
};

QTEST_MAIN (TestNbmWorkedGroupSim)

#include "test_nbm_worked_group_sim.moc"
