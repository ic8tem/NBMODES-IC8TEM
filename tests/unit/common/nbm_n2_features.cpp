// IC8TEM-Claude (11/12, voce 11, IC8TEM: «Addestramento con REGISTRAZIONI VERE»): strumento (non una prova) che calcola
// gli ingressi della rete N2 con lo STESSO codice del programma (nbm::n2Features, cty.dat vero tramite Configuration e
// LogBook), per riaddestrarla sulle decodifiche dei WAV veri. Uso (vedi tools/n2/LEGGIMI.md):
//   NBM_N2_IN=etichette.tsv NBM_N2_OUT=ingressi.tsv nbm_n2_features
// etichette.tsv: «etichetta<TAB>riga del decoder»; ingressi.tsv: «etichetta<TAB>21 numeri». Le righe che la rete non
// giudica (per me, portatili, messaggi composti, testo libero) escono con etichetta «-». Niente radio ne' rete.
#include <QtTest>
#include <QFile>
#include <QNetworkAccessManager>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTextStream>

#include <memory>

#include "commons.h"
#include "Configuration.hpp"
#include "MetaDataRegistry.hpp"
#include "logbook/AD1CCty.hpp"
#include "logbook/logbook.h"
#include "widgets/NbmFalseDecode.hpp"
#include "widgets/itoneAndicw.h"

namespace
{
  dec_data_t test_dec_data {};
}

dec_data_t& dec_data = test_dec_data;
int volatile itone[MAX_NUM_SYMBOLS] {};
int volatile icw[NUM_CW_SYMBOLS] {};
float gran () {return 0;}

class NbmN2Features final : public QObject
{
  Q_OBJECT

  QTemporaryDir settings_dir_;
  QNetworkAccessManager network_;   // mai usato per connessioni: serve solo al costruttore di Configuration
  std::unique_ptr<QSettings> settings_;
  std::unique_ptr<Configuration> configuration_;
  std::unique_ptr<LogBook> logbook_;

  static QString data_directory () {return QStandardPaths::writableLocation (QStandardPaths::DataLocation);}

private Q_SLOTS:
  void initTestCase ()
  {
    register_types ();
    QStandardPaths::setTestModeEnabled (true);
    QCoreApplication::setOrganizationName ("WSJT-X");
    QCoreApplication::setApplicationName ("nbm_n2_features");
    QVERIFY (settings_dir_.isValid ());
    QVERIFY (QDir {}.mkpath (data_directory ()));
    QFile cty {QFINDTESTDATA ("../../../cty.dat")};
    QVERIFY (cty.open (QIODevice::ReadOnly));
    QFile out {QDir {data_directory ()}.filePath ("cty.dat")};
    QVERIFY (out.open (QIODevice::WriteOnly));
    out.write (cty.readAll ());
    out.close ();
    QFile log {QDir {data_directory ()}.filePath ("nbmodes_log.adi")};
    QVERIFY (log.open (QIODevice::WriteOnly));
    log.write ("NBMODES strumento N2<EOH>\n");
    log.close ();
    settings_.reset (new QSettings {settings_dir_.filePath ("settings.ini"), QSettings::IniFormat});
    settings_->clear ();
    configuration_.reset (new Configuration {&network_, QDir {settings_dir_.path ()}, settings_.get (), nullptr});
    logbook_.reset (new LogBook {configuration_.get ()});
    QSignalSpy finished {logbook_.get (), &LogBook::finished_loading};
    QVERIFY (finished.count () >= 1 || finished.wait (20000));
    QVERIFY (logbook_->countries ());
  }

  void cleanupTestCase ()
  {
    logbook_.reset ();
    configuration_.reset ();
    settings_.reset ();
    QDir {data_directory ()}.removeRecursively ();
  }

  void features ()
  {
    auto const in = qEnvironmentVariable ("NBM_N2_IN");
    auto const outPath = qEnvironmentVariable ("NBM_N2_OUT");
    auto const myCall = qEnvironmentVariable ("NBM_N2_MYCALL", "IC8TEM");
    if (in.isEmpty () || outPath.isEmpty ()) QSKIP ("NBM_N2_IN e NBM_N2_OUT non impostate");
    QFile fi {in}, fo {outPath};
    QVERIFY (fi.open (QIODevice::ReadOnly | QIODevice::Text));
    QVERIFY (fo.open (QIODevice::WriteOnly | QIODevice::Text));
    QTextStream ts {&fi}, os {&fo};
    ts.setCodec ("UTF-8");
    int n = 0, judged = 0;
    while (!ts.atEnd ())
      {
        auto const row = ts.readLine ();
        int const tab = row.indexOf ('\t');
        if (tab < 0) continue;
        auto const label = row.left (tab);
        auto const line = row.mid (tab + 1);
        auto const x = nbm::n2Features (line, logbook_->countries ());
        // la rete giudica la riga? (stesse regole davanti di n2TrueProbability: per me, portatili, testo libero...)
        auto const v = nbm::n2Judge (line, logbook_->countries (), myCall, {}, {}, 0);
        ++n;
        if (!v.judged || int (x.size ()) != 21) {os << "-\t" << line << '\n'; continue;}
        ++judged;
        os << label;
        for (float const f : x) os << '\t' << f;
        os << '\t' << v.pBase << '\n';
      }
    qInfo ("righe %d, giudicate dalla rete %d", n, judged);
  }

  // N5 sulle righe vere dei modi MS: NBM_N5_IN = «messaggio» per riga, NBM_N5_OUT = «0/1<TAB>messaggio» (1 = sospetta)
  void n5 ()
  {
    auto const in = qEnvironmentVariable ("NBM_N5_IN");
    auto const outPath = qEnvironmentVariable ("NBM_N5_OUT");
    auto const myCall = qEnvironmentVariable ("NBM_N2_MYCALL", "IC8TEM");
    if (in.isEmpty () || outPath.isEmpty ()) QSKIP ("NBM_N5_IN e NBM_N5_OUT non impostate");
    QFile fi {in}, fo {outPath};
    QVERIFY (fi.open (QIODevice::ReadOnly | QIODevice::Text));
    QVERIFY (fo.open (QIODevice::WriteOnly | QIODevice::Text));
    QTextStream ts {&fi}, os {&fo};
    while (!ts.atEnd ())
      {
        auto const msg = ts.readLine ();
        os << (nbm::n5MsSuspect (msg, myCall) ? 1 : 0) << '\t' << msg << '\n';
      }
  }
};

QTEST_MAIN (NbmN2Features);   // Configuration crea dei QWidget

#include "nbm_n2_features.moc"
