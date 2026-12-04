// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (4/12, prove simulate): elenchi Ricercati/DXpedition (JTDX-2) provati con decodifiche
// finte e un log finto. Niente radio, niente audio, niente rete: il cty.dat e' scritto dalla prova
// nella cartella dati di test (QStandardPaths in modo test) e il LoTW non viene mai scaricato.
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QNetworkAccessManager>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>
#include <memory>

#include "commons.h"
#include "Configuration.hpp"
#include "MetaDataRegistry.hpp"
#include "Radio.hpp"
#include "Decoder/decodedtext.h"
#include "DecodeClassification.hpp"
#include "logbook/logbook.h"
#include "logbook/NbmLists.hpp"
#include "logbook/NbmNotify.hpp"
#include "models/DecodeHighlightingModel.hpp"

namespace
{
  dec_data_t test_dec_data {};
  int constexpr tone_buffer_size {250};
}

// IC8TEM-Claude (4/12, prove simulate): globali che di solito appartengono a MainWindow (come test_displaytext)
dec_data_t& dec_data = test_dec_data;
int volatile itone[tone_buffer_size] {};
int volatile icw[tone_buffer_size] {};

float gran ()
{
  return 0.0f;
}

class TestNbmWantedSim final
  : public QObject
{
  Q_OBJECT

  using Highlight = DecodeHighlightingModel::Highlight;

  QTemporaryDir directory_;
  QNetworkAccessManager network_;
  std::unique_ptr<QSettings> settings_;
  std::unique_ptr<Configuration> configuration_;
  std::unique_ptr<LogBook> logbook_;

  // IC8TEM-Claude (4/12, prove simulate): una riga di decodifica FT8 finta, come la scrive il decoder
  static DecodedText sim (QString const& message)
  {
    return DecodedText {"060522 -10  0.3  815 ~ " + message};
  }

  static bool has (DecodeClassification const& r, Highlight h)
  {
    return std::find (r.highlights.cbegin (), r.highlights.cend (), h) != r.highlights.cend ();
  }

  DecodeClassification classify (QString const& message, QString const& band = "20m")
  {
    return classifyDecode (sim (message), "FT8", band, *logbook_);
  }

  // IC8TEM-Claude (4/12, prove simulate): come CallList::matches viene chiamato da classifyDecode,
  // ma senza logbook: mittente e locatore presi dalla riga, locatore tenuto solo se e' un locatore vero
  static bool listMatchesDecode (nbm::CallList const& list, QString const& message, QString const& entity = {})
  {
    QString call, grid;
    sim (message).deCallAndGrid (call, grid);
    if (!Radio::is_callsign (call)) return false;
    if (!grid.contains (Radio::decoded_grid_pattern ())) grid.clear ();
    return list.matches (call, entity, grid);
  }

  // IC8TEM-Claude (4/12, prove simulate): QSO messo a log in modo finto. Stessi passi di
  // MainWindow::nbmWantedQsoLogged: QSO nel log, poi via dai Ricercati nominativo, nominativo base,
  // entita' (stesso nome di classifyDecode) e locatore. Le DXpedition non si toccano.
  int simulateLoggedQso (QString const& call, QString const& grid, QStringList * removed = nullptr)
  {
    if (!logbook_->add (call, grid, "20m", "FT8", QByteArray {})) return -1;
    if (nbm::wantedList ().entries.isEmpty () || call.trimmed ().isEmpty ()) return 0;
    auto const entity = logbook_->countries ()->lookup (call).dxcc.name;
    return nbm::wantedList ().removeLogged (call, Radio::base_callsign (call), entity, grid, removed);
  }

  void removeTestFiles ()
  {
    QDir const data_dir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
    QFile::remove (data_dir.filePath ("cty.dat"));
    if (configuration_) QFile::remove (configuration_->adif_log_file_path ());
  }

private slots:
  void initTestCase ()
  {
    register_types ();
    QStandardPaths::setTestModeEnabled (true);
    QCoreApplication::setApplicationName ("test_nbm_wanted_sim");
    QVERIFY (directory_.isValid ());
    // IC8TEM-Claude (4/12, prove simulate): cty.dat ridotto alle entita' usate qui
    QDir data_dir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
    QVERIFY (QDir {}.mkpath (data_dir.path ()));
    QFile countries {data_dir.filePath ("cty.dat")};
    QVERIFY (countries.open (QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate));
    QByteArray const contents {
      "United States:5:8:NA:37.6:91.87:5:K\nK,W,N;\n"
      "Italy:15:28:EU:42.82:-12.58:-1:I\nI;\n"
      "Bouvet:38:67:AF:-54.42:-3.38:-1:3Y/b\n3Y;\n"
      "Norway:14:18:EU:61:-9:-1:LA\nLA;\n"};
    QCOMPARE (countries.write (contents), qint64 {contents.size ()});
    countries.close ();

    settings_.reset (new QSettings {directory_.filePath ("settings.ini"), QSettings::IniFormat});
    settings_->clear ();
    // IC8TEM-Claude (4/12, prove simulate): LoTW spento, cosi' Configuration non scarica il CSV (niente rete)
    auto highlights = DecodeHighlightingModel::default_items ();
    for (auto& h : highlights)
      if (h.type_ == Highlight::LotW) h.enabled_ = false;
    settings_->setValue ("Configuration/DecodeHighlighting", QVariant::fromValue (highlights));
    settings_->sync ();
    configuration_.reset (new Configuration {&network_, QDir {directory_.path ()}, settings_.get (), nullptr});
    QFile::remove (configuration_->adif_log_file_path ());   // nessun QSO rimasto da un giro precedente
    nbm::notifyRules ().perMode.fill (false);
  }

  void cleanupTestCase ()
  {
    logbook_.reset ();
    removeTestFiles ();
    configuration_.reset ();
  }

  void init ()
  {
    nbm::wantedList ().entries.clear ();
    nbm::dxpeditionList ().entries.clear ();
    nbm::knownGridLookup () = nullptr;
    if (configuration_) QFile::remove (configuration_->adif_log_file_path ());
    logbook_.reset (new LogBook {configuration_.get ()});
    QSignalSpy loaded {logbook_.get (), &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
  }

  void cleanup ()
  {
    nbm::wantedList ().entries.clear ();
    nbm::dxpeditionList ().entries.clear ();
    nbm::knownGridLookup () = nullptr;
    logbook_.reset ();
  }

  // ---- CallList da sola, con le righe decodificate ----

  void gridEntryRecognition ()
  {
    QVERIFY (nbm::CallList::isGrid ("FN42"));
    QVERIFY (nbm::CallList::isGrid ("jn70"));
    QVERIFY (nbm::CallList::isGrid ("AA00"));
    QVERIFY (nbm::CallList::isGrid ("RR99"));
    QVERIFY (!nbm::CallList::isGrid ("SS00"));      // oltre la R: non e' un campo Maidenhead
    QVERIFY (!nbm::CallList::isGrid ("K1AB"));
    QVERIFY (!nbm::CallList::isGrid ("FN4"));
    QVERIFY (!nbm::CallList::isGrid ("FN42AB"));    // le voci sono solo di 4 caratteri
    QVERIFY (!nbm::CallList::isGrid ("3Y*"));
  }

  void callListMatchesSimulatedDecodes ()
  {
    nbm::CallList l;
    l.entries = nbm::CallList::parse ("fn42");
    QVERIFY (listMatchesDecode (l, "CQ K1ABC FN42"));
    QVERIFY (listMatchesDecode (l, "IC8TEM K1ABC FN42"));          // risposta con locatore
    QVERIFY (!listMatchesDecode (l, "CQ K1ABC FN43"));
    QVERIFY (!listMatchesDecode (l, "K1ABC IC8TEM -10"));          // rapporto, non locatore
    QVERIFY (!listMatchesDecode (l, "IC8TEM K1ABC R-12"));
    QVERIFY (!listMatchesDecode (l, "IC8TEM K1ABC RR73"));
    QVERIFY (!listMatchesDecode (l, "IC8TEM K1ABC 73"));
    // il locatore lungo vale per i primi 4 caratteri
    QVERIFY (l.matches ("K1ABC", {}, "FN42ab"));
    QVERIFY (!l.matches ("K1ABC", {}, "FN4"));
    // una voce locatore non e' mai un nominativo
    QVERIFY (!l.matches ("FN42"));

    l.entries = nbm::CallList::parse ("K1ABC");
    QVERIFY (listMatchesDecode (l, "CQ K1ABC FN42"));
    QVERIFY (listMatchesDecode (l, "IC8TEM K1ABC -10"));          // K1ABC manda il rapporto a me
    QVERIFY (!listMatchesDecode (l, "K1ABC IC8TEM -10"));         // sono io a chiamare K1ABC: il mittente e' IC8TEM
    QVERIFY (!listMatchesDecode (l, "CQ K1ABCD FN42"));

    // una voce "RR73" ha la forma di un locatore, ma RR73 nella riga non e' mai preso per locatore
    l.entries = nbm::CallList::parse ("RR73");
    QVERIFY (nbm::CallList::isGrid ("RR73"));
    QVERIFY (!listMatchesDecode (l, "IC8TEM K1ABC RR73"));
  }

  // ---- classifyDecode: evidenziazione Ricercato / DXpedition ----

  void wantedHighlightFromGridEntry ()
  {
    nbm::wantedList ().entries = nbm::CallList::parse ("FN42");
    auto r = classify ("CQ K1ABC FN42");
    QCOMPARE (r.sender, QString {"K1ABC"});
    QCOMPARE (r.grid, QString {"FN42"});
    QVERIFY (has (r, Highlight::Wanted));
    QVERIFY (!has (r, Highlight::DXpedition));

    QVERIFY (!has (classify ("CQ K1XYZ FN31"), Highlight::Wanted));
    // senza locatore nella riga e senza locatore noto: nessun Ricercato
    r = classify ("IC8TEM K1ABC -10");
    QVERIFY (r.grid.isEmpty ());
    QVERIFY (!has (r, Highlight::Wanted));
    // il mittente e' IC8TEM (Italia, nessun locatore): nessun Ricercato
    QVERIFY (!has (classify ("K1ABC IC8TEM -10"), Highlight::Wanted));

    // locatore gia' sentito (CQ precedente): il colore resta anche sulle righe senza locatore
    nbm::knownGridLookup () = [] (QString const& call) {
      return call == "K1ABC" ? QString {"FN42xx"} : QString {};
    };
    r = classify ("IC8TEM K1ABC -10");
    QCOMPARE (r.grid, QString {"FN42"});
    QVERIFY (has (r, Highlight::Wanted));
    QVERIFY (has (classify ("IC8TEM K1ABC RR73"), Highlight::Wanted));
    QVERIFY (!has (classify ("IC8TEM K1XYZ -10"), Highlight::Wanted));
  }

  void wantedHighlightFromCallAndEntity ()
  {
    nbm::wantedList ().entries = nbm::CallList::parse ("K1ABC");
    QVERIFY (has (classify ("CQ K1ABC FN42"), Highlight::Wanted));
    QVERIFY (has (classify ("IC8TEM K1ABC -10"), Highlight::Wanted));
    QVERIFY (!has (classify ("K1ABC IC8TEM -10"), Highlight::Wanted));

    nbm::wantedList ().entries = nbm::CallList::parse ("\"united states\"");
    auto const r = classify ("CQ W1AW FN31");
    QVERIFY (r.entity);
    QCOMPARE (r.entity->dxcc.name, QString {"United States"});
    QVERIFY (has (r, Highlight::Wanted));
    QVERIFY (!has (classify ("CQ I8ABC JN70"), Highlight::Wanted));
  }

  void dxpeditionHighlightFromGridAndEntity ()
  {
    nbm::dxpeditionList ().entries = nbm::CallList::parse ("JN70, \"Bouvet\"");
    auto r = classify ("CQ I8ABC JN70");
    QVERIFY (has (r, Highlight::DXpedition));
    QVERIFY (!has (r, Highlight::Wanted));
    QVERIFY (has (classify ("CQ 3Y0J JD15"), Highlight::DXpedition));   // per entita'
    QVERIFY (has (classify ("IC8TEM 3Y0J -15"), Highlight::DXpedition));
    QVERIFY (!has (classify ("CQ LA1XX JP50"), Highlight::DXpedition));
    QVERIFY (!has (classify ("CQ I8ABC JN71"), Highlight::DXpedition));

    // stessa voce in entrambi gli elenchi: entrambi i colori
    nbm::wantedList ().entries = nbm::CallList::parse ("jn70");
    r = classify ("CQ I8ABC JN70");
    QVERIFY (has (r, Highlight::Wanted));
    QVERIFY (has (r, Highlight::DXpedition));
  }

  // ---- QSO a log: cosa sparisce dai Ricercati ----

  void loggedQsoRemovesCallEntityAndGrid ()
  {
    nbm::wantedList ().entries = nbm::CallList::parse (
      "K1ABC, 3Y*, \"United States\", FN42, JN70, K1*, IK0NHT");
    nbm::dxpeditionList ().entries = nbm::CallList::parse ("K1ABC, FN42");
    QVERIFY (has (classify ("CQ K1ABC FN42"), Highlight::Wanted));
    QVERIFY (has (classify ("CQ W1AW FN42"), Highlight::Wanted));

    // QSO finto: CQ K1ABC FN42 -> IC8TEM K1ABC JN70 -> K1ABC IC8TEM -10 -> ... -> RR73, poi Log QSO
    QStringList removed;
    QCOMPARE (simulateLoggedQso ("K1ABC", "FN42", &removed), 3);
    QCOMPARE (removed, (QStringList {"K1ABC", "\"United States\"", "FN42"}));
    QCOMPARE (nbm::wantedList ().entries, (QStringList {"3Y*", "JN70", "K1*", "IK0NHT"}));
    // le DXpedition non cambiano col log
    QCOMPARE (nbm::dxpeditionList ().entries, (QStringList {"K1ABC", "FN42"}));

    // K1ABC resta Ricercato solo per il prefisso K1* (che resta, come in JTDX)
    QVERIFY (has (classify ("CQ K1ABC FN42"), Highlight::Wanted));
    QVERIFY (has (classify ("CQ K1XYZ FN31"), Highlight::Wanted));
    // stessa entita' e stesso locatore, ma niente prefisso: non piu' Ricercato
    QVERIFY (!has (classify ("CQ W1AW FN42"), Highlight::Wanted));
    QVERIFY (has (classify ("CQ 3Y0J JD15"), Highlight::Wanted));
    QVERIFY (has (classify ("CQ I8ABC JN70"), Highlight::Wanted));

    // secondo QSO uguale: niente da togliere
    QCOMPARE (simulateLoggedQso ("K1ABC", "FN42"), 0);
    QCOMPARE (nbm::wantedList ().entries.size (), 4);
  }

  void loggedQsoPortableCallAndLongGrid ()
  {
    nbm::wantedList ().entries = nbm::CallList::parse ("k1abc, JN70, \"Italy\", I8*");
    QStringList removed;
    // nominativo /P: si toglie la voce del nominativo base; locatore a 6 caratteri: conta il quadrato
    QCOMPARE (simulateLoggedQso ("K1ABC/P", "JN70ab", &removed), 2);
    QCOMPARE (removed, (QStringList {"k1abc", "JN70"}));
    QCOMPARE (nbm::wantedList ().entries, (QStringList {"\"Italy\"", "I8*"}));

    // QSO senza locatore: tolta l'entita', il prefisso con * resta
    removed.clear ();
    QCOMPARE (simulateLoggedQso ("I8ABC", {}, &removed), 1);
    QCOMPARE (removed, (QStringList {"\"Italy\""}));
    QCOMPARE (nbm::wantedList ().entries, (QStringList {"I8*"}));
    QVERIFY (has (classify ("CQ I8XYZ JN70"), Highlight::Wanted));
  }

  void loggedQsoWithoutGridKeepsGridEntries ()
  {
    nbm::wantedList ().entries = nbm::CallList::parse ("FN42, LA*");
    QCOMPARE (simulateLoggedQso ("LA1XX", {}), 0);
    QCOMPARE (simulateLoggedQso ("K1ABC", "FN4"), 0);       // locatore incompleto: non toglie FN42
    QCOMPARE (nbm::wantedList ().entries, (QStringList {"FN42", "LA*"}));
    QCOMPARE (simulateLoggedQso ("W1AW", "fn42"), 1);      // maiuscole/minuscole indifferenti
    QCOMPARE (nbm::wantedList ().entries, (QStringList {"LA*"}));
  }
};

QTEST_MAIN (TestNbmWantedSim)
#include "test_nbm_wanted_sim.moc"
