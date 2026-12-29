// IC8TEM-Claude (9/12, voce 56): azzeramento fittizio del log valido anche per il «gia' lavorato».
// Con l'azzeramento acceso i QSO prima della data scelta non contano ne' per i colori (DXCC / quadrato nuovi sulla
// banda) ne' per il «gia' lavorato» (Nascondi/Ignora lavorati prima, gruppi di bande HF e VHF-up, Filtri «solo
// nuovi»). Si prova la stessa strada del programma: nbm::logResetFrom (date di Impostazioni › Generale e della
// finestra Log) -> nbm::setWorkedFilter -> LogBook::rescan -> LogBook::match.
// Log ADIF e cty.dat FINTI scritti dalla prova in una cartella temporanea (QStandardPaths in modo test), nominativi
// inventati: mai il log vero. Niente radio, niente rete, niente trasmissione.
#include <QtTest>
#include <QFile>
#include <QNetworkAccessManager>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>

#include <memory>

#include "commons.h"
#include "Configuration.hpp"
#include "MetaDataRegistry.hpp"
#include "logbook/logbook.h"
#include "logbook/NbmFilters.hpp"
#include "logbook/WorkedBefore.hpp"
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

namespace
{
  struct MatchResult
  {
    bool call {};
    bool country {};
    bool grid {};
    bool newOnBand () const {return !country || !grid;}   // come nbmFilterAccepts (locatore presente)
  };

  QDateTime utc (int y, int mo, int d, int h = 0, int mi = 0, int s = 0)
  {
    return QDateTime {QDate {y, mo, d}, QTime {h, mi, s}, Qt::UTC};
  }
}

class TestNbmLogResetSim final : public QObject
{
  Q_OBJECT

  QTemporaryDir settings_dir_;
  QNetworkAccessManager network_;   // mai usato per connessioni: serve solo al costruttore di Configuration
  std::unique_ptr<QSettings> settings_;
  std::unique_ptr<Configuration> configuration_;
  std::unique_ptr<LogBook> logbook_;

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

  // come MainWindow::nbmApplyLogFilter: data dalle impostazioni, filtro, rilettura del log se e' cambiato
  void apply (QString const& filterFrom, bool fictOn, QString const& fictWhen)
  {
    auto const from = nbm::logResetFrom (filterFrom, fictOn, fictWhen);
    if (nbm::setWorkedFilter ({}, from))
      {
        QSignalSpy finished {logbook_.get (), &LogBook::finished_loading};
        logbook_->rescan ();
        QVERIFY (finished.wait (10000));
      }
    QCOMPARE (nbm::workedFilterFrom (), from);
  }

  // Filtri «solo nuovi» accesi, nient'altro: passa solo un DXCC o un quadrato nuovo sulla banda
  static bool onlyNewAccepts (MatchResult const& r)
  {
    nbm::DecodeFilter f;
    f.enabled = true;
    f.onlyNew = true;
    return f.accept ("FN74", "NA", "Test", "X", r.newOnBand ());
  }

private Q_SLOTS:
  void initTestCase ()
  {
    register_types ();
    QStandardPaths::setTestModeEnabled (true);
    QCoreApplication::setOrganizationName ("WSJT-X");
    QCoreApplication::setApplicationName ("test_nbm_log_reset_sim");
    QVERIFY (settings_dir_.isValid ());
    QVERIFY (QDir {}.mkpath (data_directory ()));
    QVERIFY (write_data_file ("cty.dat", QByteArray {
      "Test USA:5:8:NA:37:-96:-5:K\nK,W;\n"
      "Test Canada:5:9:NA:45:-75:-5:VE\nVE;\n"}));
    // log finto; azzeramento della prova: 5/12/2026 12:00 UTC.
    // Prima: K1OLD 20 m, VE1OLD 20 m (unico Canada e unico FN74), W6OLD 6 m, K5BEF 20 m alle 11:59:59.
    // Dopo:  K2NEW 20 m FN31 (Stati Uniti in 20 m), W1GRP 15 m, K2AAA 2 m FN42 (Stati Uniti e FN42 in 2 m),
    //        K5AFT 20 m alle 12:00:00 in punto (conta: prima vuol dire strettamente prima)
    QVERIFY (write_data_file ("nbmodes_log.adi", QByteArray {
      "NBMODES prova voce 56<EOH>\n"
      "<CALL:5>K1OLD<GRIDSQUARE:4>FN31<BAND:3>20M<MODE:3>FT8<QSO_DATE:8>20261201<TIME_ON:6>120000<EOR>\n"
      "<CALL:6>VE1OLD<GRIDSQUARE:4>FN74<BAND:3>20M<MODE:3>FT8<QSO_DATE:8>20261201<TIME_ON:6>121500<EOR>\n"
      "<CALL:5>W6OLD<GRIDSQUARE:4>FN42<BAND:2>6M<MODE:3>FT8<QSO_DATE:8>20261202<TIME_ON:6>180000<EOR>\n"
      "<CALL:5>K5BEF<GRIDSQUARE:4>EM10<BAND:3>20M<MODE:3>FT8<QSO_DATE:8>20261205<TIME_ON:6>115959<EOR>\n"
      "<CALL:5>K2NEW<GRIDSQUARE:4>FN31<BAND:3>20M<MODE:3>FT8<QSO_DATE:8>20261206<TIME_ON:6>090000<EOR>\n"
      "<CALL:5>W1GRP<GRIDSQUARE:4>FN31<BAND:3>15M<MODE:3>FT8<QSO_DATE:8>20261206<TIME_ON:6>091500<EOR>\n"
      "<CALL:5>K2AAA<GRIDSQUARE:4>FN42<BAND:2>2M<MODE:3>FT8<QSO_DATE:8>20261206<TIME_ON:6>200000<EOR>\n"
      "<CALL:5>K5AFT<GRIDSQUARE:4>EM10<BAND:3>20M<MODE:3>FT8<QSO_DATE:8>20261205<TIME_ON:4>1200<EOR>\n"}));
    settings_.reset (new QSettings {settings_dir_.filePath ("settings.ini"), QSettings::IniFormat});
    settings_->clear ();
    nbm::setWorkedFilter ({}, {});
    nbm::setWorkedCutoffUtc ({});
    configuration_.reset (new Configuration {&network_, QDir {settings_dir_.path ()}, settings_.get (), nullptr});
    logbook_.reset (new LogBook {configuration_.get ()});
    QSignalSpy finished {logbook_.get (), &LogBook::finished_loading};
    QVERIFY (finished.count () >= 1 || finished.wait (10000));
    QVERIFY (logbook_->worked_before ().call_worked ("K1OLD", {}, "20M"));
  }

  void cleanupTestCase ()
  {
    LogBook::setCallWorkedByGroup (false);
    nbm::setWorkedFilter ({}, {});
    logbook_.reset ();
    configuration_.reset ();
    settings_.reset ();
    QDir {data_directory ()}.removeRecursively ();
  }

  void cleanup ()
  {
    LogBook::setCallWorkedByGroup (false);
  }

  // lettura della data scritta nella finestra Log o in Impostazioni › Generale
  void parseDate ()
  {
    QCOMPARE (nbm::parseLogResetUtc ("20261205"), utc (2026, 12, 5));
    QCOMPARE (nbm::parseLogResetUtc (" 20261205120000 "), utc (2026, 12, 5, 12));
    QCOMPARE (nbm::parseLogResetUtc ("2026-12-05 12:00"), utc (2026, 12, 5, 12));   // separatori: contano le cifre
    QCOMPARE (nbm::parseLogResetUtc ("2026120512"), utc (2026, 12, 5, 12));
    QCOMPARE (nbm::parseLogResetUtc ("2026120512304599"), utc (2026, 12, 5, 12, 30, 45));   // oltre 14 cifre: tagliate
    QCOMPARE (nbm::parseLogResetUtc ("20261205").timeSpec (), Qt::UTC);
    for (int h = 0; h < 4; ++h)   // voce 818: le ore che in ora locale saltano (Italia, 29 marzo; USA, 8 marzo)
      {
        QCOMPARE (nbm::parseLogResetUtc (QStringLiteral ("202603290%1").arg (h * 100 + 30, 3, 10, QChar {'0'})), utc (2026, 3, 29, h, 30));
        QCOMPARE (nbm::parseLogResetUtc (QStringLiteral ("202603080%1").arg (h * 100 + 30, 3, 10, QChar {'0'})), utc (2026, 3, 8, h, 30));
      }
    QVERIFY (!nbm::parseLogResetUtc ({}).isValid ());
    QVERIFY (!nbm::parseLogResetUtc ("2026").isValid ());
    QVERIFY (!nbm::parseLogResetUtc ("20261305").isValid ());          // mese 13
    QVERIFY (!nbm::parseLogResetUtc ("20261205250000").isValid ());    // ore 25
  }

  // data combinata: la piu' recente fra Impostazioni › Generale e l'azzeramento fittizio acceso
  void combinedDate ()
  {
    QCOMPARE (nbm::logResetFrom ({}, false, "20261205"), QDateTime {});
    QCOMPARE (nbm::logResetFrom ({}, true, "20261205"), utc (2026, 12, 5));
    QCOMPARE (nbm::logResetFrom ("20260101", true, "20261205"), utc (2026, 12, 5));
    QCOMPARE (nbm::logResetFrom ("20260101", false, "20261205"), utc (2026, 1, 1));   // spento: solo il filtro
    QCOMPARE (nbm::logResetFrom ("20261210", true, "20261205"), utc (2026, 12, 10));  // il filtro e' piu' recente
    QCOMPARE (nbm::logResetFrom ("20260101", true, "sbagliata"), utc (2026, 1, 1));   // data non valida: ignorata
    QCOMPARE (nbm::logResetFrom ("sbagliata", true, "sbagliata"), QDateTime {});
  }

  // azzeramento spento: conta tutto il log
  void resetOffCountsEverything ()
  {
    apply ({}, false, "20261205120000");
    QVERIFY (match ("K1OLD", "FN31", "20M").call);
    QVERIFY (match ("K5BEF", "EM10", "20M").call);
    QVERIFY (match ("K5AFT", "EM10", "20M").call);
    auto const ve = match ("VE1OLD", "FN74", "20M");
    QVERIFY (ve.call);
    QVERIFY (ve.country);                         // Canada gia' lavorato in 20 m: nessun colore di DXCC nuovo
    QVERIFY (ve.grid);                            // FN74 gia' lavorato in 20 m
    QVERIFY (!onlyNewAccepts (match ("VE7XYZ", "FN74", "20M")));   // Filtri «solo nuovi»: niente di nuovo
    // gruppi di bande accesi: K1OLD (20 m) conta in 40 m, W6OLD (6 m) conta in 2 m (DXCC e FN42 gia' in 2 m)
    LogBook::setCallWorkedByGroup (true);
    QVERIFY (match ("K1OLD", "FN31", "40M").call);
    QVERIFY (match ("W6OLD", "FN42", "2M").call);
    QVERIFY (match ("W1GRP", "FN31", "40M").call);
    QVERIFY (match ("K2AAA", "FN42", "6M").call);     // VHF-up: DXCC e FN42 gia' in 6 m (W6OLD), il 2 m conta
  }

  // azzeramento fittizio acceso dalla finestra Log: i QSO prima della data non contano per niente
  void resetOnIgnoresOlderQsos ()
  {
    apply ({}, true, "20261205120000");
    // «gia' lavorato» sulla stessa banda (Nascondi / Ignora lavorati prima usano questo)
    QVERIFY (!match ("K1OLD", "FN31", "20M").call);
    QVERIFY (!match ("K5BEF", "EM10", "20M").call);   // 11:59:59, un secondo prima
    QVERIFY (match ("K5AFT", "EM10", "20M").call);    // 12:00:00 in punto: conta
    QVERIFY (match ("K2NEW", "FN31", "20M").call);
    // colori: Canada e FN74 tornano nuovi in 20 m; Stati Uniti e FN31 no (K2NEW dopo la data)
    auto const ve = match ("VE1OLD", "FN74", "20M");
    QVERIFY (!ve.call);
    QVERIFY (!ve.country);
    QVERIFY (!ve.grid);
    auto const k = match ("K1OLD", "FN31", "20M");
    QVERIFY (k.country);
    QVERIFY (k.grid);
    // Filtri «solo nuovi»: il Canada torna a passare, gli Stati Uniti da FN31 no
    QVERIFY (onlyNewAccepts (match ("VE7XYZ", "FN74", "20M")));
    QVERIFY (!onlyNewAccepts (match ("K9ZZZ", "FN31", "20M")));
    // gruppi di bande: i QSO vecchi non allargano il «gia' lavorato» al gruppo, quelli nuovi si'
    LogBook::setCallWorkedByGroup (true);
    QVERIFY (!match ("K1OLD", "FN31", "40M").call);   // HF: solo 20 m, prima della data
    QVERIFY (match ("W1GRP", "FN31", "40M").call);    // HF: 15 m dopo la data
    QVERIFY (!match ("W6OLD", "FN42", "2M").call);    // VHF-up: solo 6 m, prima della data
    QVERIFY (!match ("W6OLD", "FN42", "6M").call);
    // VHF-up: K2AAA (2 m dopo la data) in 6 m resta nuovo, perche' l'unico QSO in 6 m con gli Stati Uniti (W6OLD) e'
    // prima della data: il DXCC torna nuovo in 6 m (colore) e la guardia VHF-up non lo da' per lavorato
    auto const k6 = match ("K2AAA", "FN42", "6M");
    QVERIFY (!k6.country);
    QVERIFY (!k6.call);
  }

  // un QSO fatto adesso con l'azzeramento acceso conta subito
  void newQsoWhileResetCounts ()
  {
    apply ({}, true, "20261205120000");
    QVERIFY (!match ("K1OLD", "FN31", "20M").call);
    auto const now = QDateTime::currentDateTimeUtc ();
    auto const adif = logbook_->QSOToADIF ("K1OLD", "FN31", "FT8", "-10", "-12", now, now, "20m", {}, {},
                                           "14.074", "N0CALL", "JN70", {}, {}, {}, {}, {}, {}, {}, {},
                                           SpecialOperatingActivity::NONE);
    QVERIFY (logbook_->add ("K1OLD", "FN31", "20M", "FT8", adif));
    QVERIFY (match ("K1OLD", "FN31", "20M").call);
  }

  // l'azzeramento piu' vecchio del filtro di Impostazioni › Generale non lo allarga; spegnendo tutto torna il log intero
  void olderResetDoesNotWidenFilterAndOffRestores ()
  {
    apply ("20261206", true, "20261201");             // vale il 6/12 00:00
    QVERIFY (!match ("K5AFT", "EM10", "20M").call);
    QVERIFY (match ("K2NEW", "FN31", "20M").call);
    apply ({}, false, "20261205120000");
    QVERIFY (match ("K5BEF", "EM10", "20M").call);
    QVERIFY (match ("VE1OLD", "FN74", "20M").country);
  }
};

QTEST_MAIN (TestNbmLogResetSim)

#include "test_nbm_log_reset_sim.moc"
