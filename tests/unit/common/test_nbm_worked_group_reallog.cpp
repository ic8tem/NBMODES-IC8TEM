// IC8TEM-Claude (5/12, C16): C16 "lavorati per gruppo di bande" provato con il log VERO dell'operatore.
// Il log non sta nel repository (privacy): il percorso di una COPIA del file ADIF arriva dalla variabile
// d'ambiente NBM_C16_REAL_ADIF (e, se c'e', una copia di cty.dat da NBM_C16_REAL_CTY). Senza la variabile
// la prova si salta. Il risultato di LogBook::match si confronta con un oracolo indipendente costruito
// leggendo l'ADIF qui dentro. In uscita solo conteggi; i nominativi solo per i casi sbagliati (al piu' 15).
#include <QtTest>
#include <QApplication>
#include <QFile>
#include <QHash>
#include <QNetworkAccessManager>
#include <QRegularExpression>
#include <QSet>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>

#include <cstdio>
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

// IC8TEM-Claude (5/12, C16): simboli che il programma definisce in mainwindow.cpp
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
  // IC8TEM-Claude (5/12, C16): cattura del log verboso (Boost.Log) in memoria, solo il messaggio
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

  // IC8TEM-Claude (5/12, C16): oracolo, quello che dice l'ADIF letto a parte
  struct Oracle
  {
    QHash<QString, QSet<QString>> bands_by_call;      // nominativo (maiuscolo, com'e' nel log) -> bande
    QHash<QString, QSet<QString>> countries_by_band;  // banda -> entita' DXCC lavorate
    QHash<QString, QSet<QString>> grids_by_band;      // banda -> quadrati (4 caratteri) lavorati
    QHash<QString, QString> grid_by_call;             // un locatore del nominativo, se c'e'
    int records {0};
    int no_band {0};
    QHash<QString, int> qsos_by_band;
  };

  // ADIF semplice: <NOME:LUNGHEZZA[:TIPO]>valore ... <EOR>, intestazione fino a <EOH>. Lunghezze in byte UTF-8
  // (come le conta per prime WorkedBefore): si lavora sui byte e si decodifica solo il valore
  QList<QHash<QString, QString>> read_adif (QByteArray const& bytes)
  {
    QList<QHash<QString, QString>> out;
    int pos = bytes.toUpper ().indexOf ("<EOH>");
    pos = pos < 0 ? 0 : pos + 5;
    QHash<QString, QString> cur;
    while (true)
      {
        int const open = bytes.indexOf ('<', pos);
        if (open < 0) break;
        int const close = bytes.indexOf ('>', open);
        if (close < 0) break;
        auto const parts = bytes.mid (open + 1, close - open - 1).split (':');
        auto const name = QString::fromLatin1 (parts.value (0)).toUpper ();
        pos = close + 1;
        if (name == "EOR")
          {
            out << cur;
            cur.clear ();
            continue;
          }
        bool ok = false;
        int const n = parts.size () > 1 ? parts.at (1).toInt (&ok) : 0;
        if (!ok || n <= 0) continue;
        cur[name] = QString::fromUtf8 (bytes.mid (pos, n));
        pos += n;
      }
    return out;
  }

  // bande provate: tutto l'HF, 8 m (fuori gruppo), il VHF-up fino ai 23 cm, una banda fuori da ogni gruppo
  QStringList const test_bands {"160M", "80M", "60M", "40M", "30M", "20M", "17M", "15M", "12M", "10M",
                                "8M", "6M", "4M", "2M", "70CM", "23CM", "630M"};
}

class TestNbmWorkedGroupRealLog final : public QObject
{
  Q_OBJECT

  QTemporaryDir settings_dir_;
  QNetworkAccessManager network_;   // mai usato per connessioni: serve solo al costruttore di Configuration
  std::unique_ptr<QSettings> settings_;
  std::unique_ptr<Configuration> configuration_;
  std::unique_ptr<LogBook> logbook_;
  Oracle oracle_;
  QStringList calls_;                // nominativi distinti, in ordine
  bool initial_by_group_ {false};
  bool skip_ {false};

  QString data_directory () const
  {
    return QStandardPaths::writableLocation (QStandardPaths::DataLocation);
  }

  bool match_call (QString const& call, QString const& grid, QString const& band, bool* country = nullptr) const
  {
    bool callB4, countryB4, gridB4, continent, cq, itu;
    logbook_->match (call, {}, grid, logbook_->countries ()->lookup (call),
                     callB4, countryB4, gridB4, continent, cq, itu, band);
    if (country) *country = countryB4;
    return callB4;
  }

  QString entity (QString const& call) const
  {
    return logbook_->countries ()->lookup (call).identity (AD1CCty::EntityView::DXCC).name;
  }

  // IC8TEM-Claude (5/12, C16): la decisione attesa, scritta qui senza usare LogBook::match
  bool expected (QString const& call, QString const& grid, QString const& band, bool by_group) const
  {
    auto const b = band.trimmed ().toUpper ();
    auto const c = call.toUpper ();
    auto const& worked = oracle_.bands_by_call.value (c);
    if (b.isEmpty ()) return !worked.isEmpty ();          // banda vuota = qualsiasi banda (come WSJT-X)
    if (worked.contains (b)) return true;
    if (!by_group) return false;
    static QSet<QString> const hf {"160M", "80M", "60M", "40M", "30M", "20M", "17M", "15M", "12M", "10M"};
    static QSet<QString> const vup {"6M", "5M", "4M", "2M", "1.25M", "70CM", "33CM", "23CM", "13CM", "9CM", "6CM",
                                    "3CM", "1.25CM", "6MM", "4MM", "2.5MM", "2MM", "1MM"};
    QSet<QString> const* group = hf.contains (b) ? &hf : vup.contains (b) ? &vup : nullptr;
    if (!group) return false;
    if (group == &vup)
      {
        auto const name = entity (c);
        bool const new_dxcc = !name.isEmpty () && !oracle_.countries_by_band.value (b).contains (name);
        bool const new_grid = !grid.isEmpty () && !oracle_.grids_by_band.value (b).contains (grid.left (4).toUpper ());
        if (new_dxcc || new_grid) return false;
      }
    for (auto const& w : worked)
      if (group->contains (w)) return true;
    return false;
  }

private Q_SLOTS:
  void initTestCase ()
  {
    auto const adif = qEnvironmentVariable ("NBM_C16_REAL_ADIF");
    if (adif.isEmpty ())
      {
        skip_ = true;
        QSKIP ("NBM_C16_REAL_ADIF non impostata: prova col log vero saltata");
      }
    if (!QFile::exists (adif))
      {
        skip_ = true;   // percorso sbagliato: errore, non salto (non deve sembrare "passata")
        QFAIL ("NBM_C16_REAL_ADIF punta a un file che non c'e'");
      }
    register_types ();
    QStandardPaths::setTestModeEnabled (true);
    QCoreApplication::setOrganizationName ("WSJT-X");
    QCoreApplication::setApplicationName ("test_nbm_worked_group_reallog");
    QVERIFY (settings_dir_.isValid ());
    QDir {data_directory ()}.removeRecursively ();
    QVERIFY (QDir {}.mkpath (data_directory ()));
    QDir const data {data_directory ()};
    QVERIFY (QFile::copy (adif, data.filePath ("nbmodes_log.adi")));
    auto const cty = qEnvironmentVariable ("NBM_C16_REAL_CTY");
    if (!cty.isEmpty ()) QVERIFY (QFile::copy (cty, data.filePath ("cty.dat")));

    QFile file {adif};
    QVERIFY (file.open (QIODevice::ReadOnly));
    auto const records = read_adif (file.readAll ());
    file.close ();

    // il log verboso non serve qui (verrebbe una riga per ogni nominativo e banda): spento, tranne dove si cattura
    boost::log::core::get ()->set_logging_enabled (false);

    settings_.reset (new QSettings {settings_dir_.filePath ("settings.ini"), QSettings::IniFormat});
    settings_->clear ();
    configuration_.reset (new Configuration {&network_, QDir {settings_dir_.path ()}, settings_.get (), nullptr});
    logbook_.reset (new LogBook {configuration_.get ()});
    QSignalSpy finished {logbook_.get (), &LogBook::finished_loading};
    QVERIFY (finished.count () >= 1 || finished.wait (120000));
    initial_by_group_ = LogBook::callWorkedByGroup ();

    for (auto const& r : records)
      {
        auto const call = r.value ("CALL").toUpper ();
        if (call.trimmed ().isEmpty ()) continue;
        ++oracle_.records;
        auto const band = r.value ("BAND").toUpper ();
        if (band.isEmpty ()) ++oracle_.no_band;
        ++oracle_.qsos_by_band[band];
        oracle_.bands_by_call[call].insert (band);
        auto const name = entity (call);
        if (!name.isEmpty ()) oracle_.countries_by_band[band].insert (name);
        auto const grid = r.value ("GRIDSQUARE").left (4).toUpper ();
        if (grid.size ()) {oracle_.grids_by_band[band].insert (grid); oracle_.grid_by_call[call] = grid;}
      }
    calls_ = oracle_.bands_by_call.keys ();
    std::sort (calls_.begin (), calls_.end ());
    QStringList per_band;
    for (auto it = oracle_.qsos_by_band.cbegin (); it != oracle_.qsos_by_band.cend (); ++it)
      per_band << QString {"%1=%2"}.arg (it.key ().isEmpty () ? "(vuota)" : it.key ()).arg (it.value ());
    per_band.sort ();
    qInfo ().noquote () << "log vero:" << oracle_.records << "QSO," << calls_.size () << "nominativi distinti,"
                        << oracle_.no_band << "senza BAND; per banda:" << per_band.join (' ');
  }

  void cleanupTestCase ()
  {
    if (skip_) return;
    LogBook::setCallWorkedByGroup (initial_by_group_);
    boost::log::core::get ()->set_logging_enabled (true);
    logbook_.reset ();
    configuration_.reset ();
    settings_.reset ();
    QDir {data_directory ()}.removeRecursively ();
  }

  // IC8TEM-Claude (5/12, C16): le righe "C16 GRUPPO BANDE" nel verboso dicono una banda dove il nominativo c'e' davvero.
  // Deve restare la prima prova: le righe si scrivono una volta sola per (nominativo, banda) in tutto il processo
  void verboseLinesMatchLog ()
  {
    boost::log::core::get ()->set_logging_enabled (true);
    LogCapture capture;
    LogBook::setCallWorkedByGroup (true);
    int lines_expected = 0;
    for (int i = 0; i < calls_.size () && lines_expected < 300; i += 13)
      for (auto const& band : test_bands)
        {
          auto const& call = calls_.at (i);
          if (match_call (call, {}, band) && !oracle_.bands_by_call.value (call).contains (band)) ++lines_expected;
        }
    auto const text = capture.text ();
    boost::log::core::get ()->set_logging_enabled (false);
    static QRegularExpression const line {"C16 GRUPPO BANDE: (\\S+) lavorato su (\\S+) conta come lavorato su (\\S+) \\(gruppo (HF|VHF-up)\\)"};
    int lines = 0, wrong = 0;
    for (auto it = line.globalMatch (text); it.hasNext (); )
      {
        auto const m = it.next ();
        ++lines;
        auto const call = m.captured (1);
        auto const from = m.captured (2);
        auto const to = m.captured (3);
        bool const ok = oracle_.bands_by_call.value (call).contains (from) && !oracle_.bands_by_call.value (call).contains (to)
          && nbm::workedGroupBands (from).contains (to)
          && (m.captured (4) == "HF") == nbm::workedGroupBands (to).contains ("20M");
        if (!ok && ++wrong <= 15) qWarning ().noquote () << "RIGA SBAGLIATA:" << m.captured (0);
      }
    qInfo ().noquote () << "righe verbose:" << lines << "(attese" << lines_expected << ")," << wrong << "sbagliate";
    QVERIFY (lines > 0);
    QCOMPARE (lines, lines_expected);   // una riga per ogni (nominativo, banda) contato per gruppo
    QCOMPARE (wrong, 0);
  }

  // IC8TEM-Claude (5/12, C16): il caricamento di WorkedBefore e l'oracolo vedono gli stessi QSO
  void loaderAgreesWithOracle ()
  {
    int pairs = 0, missing = 0;
    for (auto const& call : calls_)
      for (auto const& band : oracle_.bands_by_call.value (call))
        {
          ++pairs;
          if (!logbook_->worked_before ().call_worked (call, {}, band))
            {
              if (++missing <= 15) qWarning ().noquote () << "non caricato:" << call << band;
            }
        }
    qInfo ().noquote () << "coppie (nominativo, banda) nel log:" << pairs << "- non caricate:" << missing;
    QCOMPARE (missing, 0);
  }

  // IC8TEM-Claude (5/12, C16): ogni nominativo del log su 17 bande, con e senza locatore, opzione spenta e accesa
  void everyCallEveryBand ()
  {
    QHash<QString, int> counts;
    int wrong = 0;
    for (bool on : {false, true})
      {
        LogBook::setCallWorkedByGroup (on);
        for (auto const& call : calls_)
          for (auto const& grid : {QString {}, oracle_.grid_by_call.value (call)})
            for (auto const& band : test_bands)
              {
                bool const got = match_call (call, grid, band);
                bool const want = expected (call, grid, band, on);
                ++counts["casi"];
                if (on && got && !oracle_.bands_by_call.value (call).contains (band)) ++counts["lavorato per gruppo"];
                if (on && !got && !nbm::workedGroupBands (band).isEmpty ())
                  {
                    // lavorato su un'altra banda del gruppo ma tenuto nuovo dalla guardia VHF-up
                    for (auto const& w : oracle_.bands_by_call.value (call))
                      if (nbm::workedGroupBands (band).contains (w)) {++counts["tenuto nuovo dalla guardia VHF-up"]; break;}
                  }
                if (got != want && ++wrong <= 15)
                  qWarning ().noquote () << "SBAGLIATO:" << call << grid << band << "opzione" << on << "ottenuto" << got
                                         << "atteso" << want;
              }
      }
    counts["sbagliati"] = wrong;
    for (auto it = counts.cbegin (); it != counts.cend (); ++it) qInfo ().noquote () << it.key () << it.value ();
    QCOMPARE (wrong, 0);
  }

  // IC8TEM-Claude (5/12, C16): nominativo minuscolo, banda minuscola, banda vuota: stessa decisione.
  // Banda con spazi (" 6M ") non provata: i chiamanti la prendono dalla tabella delle bande, mai con spazi,
  // e WorkedBefore::call_worked (come in WSJT-X) non li toglie: col log vero dava 7 casi diversi, tutti in 6 m
  void caseSpacesAndEmptyBand ()
  {
    LogBook::setCallWorkedByGroup (true);
    int cases = 0, wrong = 0;
    for (int i = 0; i < calls_.size (); i += 7)
      {
        auto const& call = calls_.at (i);
        auto const grid = oracle_.grid_by_call.value (call);
        for (auto const& band : test_bands)
          {
            bool const ref = match_call (call, grid, band);
            for (auto const& variant : {std::make_pair (call.toLower (), band), std::make_pair (call, band.toLower ())})
              {
                ++cases;
                if (match_call (variant.first, grid, variant.second) != ref && ++wrong <= 15)
                  qWarning ().noquote () << "SBAGLIATO (variante):" << variant.first << '[' + variant.second + ']';
              }
          }
        ++cases;
        if (match_call (call, grid, {}) != expected (call, grid, {}, true) && ++wrong <= 15)
          qWarning ().noquote () << "SBAGLIATO (banda vuota):" << call;
      }
    qInfo ().noquote () << "varianti (minuscole, banda vuota):" << cases << "casi," << wrong << "sbagliati";
    QCOMPARE (wrong, 0);
  }

  // IC8TEM-Claude (5/12, C16): portatili e prefissi. Il nominativo si confronta esatto (come banda per banda in
  // WSJT-X): IC8XXX/P e' un'altra stazione rispetto a IC8XXX. Qui si controlla che il gruppo segua la stessa regola
  void portableAndPrefixCalls ()
  {
    LogBook::setCallWorkedByGroup (true);
    int cases = 0, wrong = 0, slash_in_log = 0;
    for (int i = 0; i < calls_.size (); ++i)
      {
        auto const& call = calls_.at (i);
        bool const has_slash = call.contains ('/');
        if (has_slash) ++slash_in_log;
        if (!has_slash && i % 11) continue;
        QStringList variants {call + "/P", call + "/M", call + "/QRP", "EA8/" + call};
        if (has_slash) variants << call.section ('/', 0, 0) << call.section ('/', -1);
        for (auto const& v : variants)
          for (auto const& band : test_bands)
            {
              ++cases;
              bool const got = match_call (v, {}, band);
              bool const want = expected (v, {}, band, true);
              if (got != want && ++wrong <= 15)
                qWarning ().noquote () << "SBAGLIATO (portatile):" << v << band << "ottenuto" << got << "atteso" << want;
            }
      }
    qInfo ().noquote () << "portatili/prefissi:" << cases << "casi (" << slash_in_log << "nominativi con / nel log),"
                        << wrong << "sbagliati";
    QCOMPARE (wrong, 0);
  }

};

// IC8TEM-Claude (5/12, C16): senza NBM_C16_REAL_ADIF esce con 77, che CTest mostra come "saltata"
// (SKIP_RETURN_CODE): un QSKIP uscirebbe con 0 e la prova sembrerebbe passata
int main (int argc, char* argv[])
{
  if (qEnvironmentVariableIsEmpty ("NBM_C16_REAL_ADIF"))
    {
      fprintf (stderr, "NBM_C16_REAL_ADIF non impostata: prova col log vero saltata\n");
      return 77;
    }
  QApplication app {argc, argv};
  app.setAttribute (Qt::AA_Use96Dpi, true);
  TestNbmWorkedGroupRealLog test;
  QTEST_SET_MAIN_SOURCE_PATH
  return QTest::qExec (&test, argc, argv);
}

#include "test_nbm_worked_group_reallog.moc"
