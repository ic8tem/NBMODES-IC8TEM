// IC8TEM-Claude (10/12, voce 116 = voce 35 di COMMIT-MANCANTI): WAE con IH9 (Pantelleria) sul cty.dat VERO
// distribuito col programma. IH9 e IG9 sono «African Italy» per il WAE (CQ 33, Africa) ma Italia per il DXCC;
// IT9 e' «Sicily» per il WAE. Si prova tutto il giro del programma: lettura del log, «gia' lavorato», colori
// (Highlight::DXCC / DXCCBand), nome del paese sulla riga, avviso DXCC/ATNO del desktop e finestra
// «Info nominativo», con le entita' WAE spente (di serie) e accese.
// Log ADIF FINTO scritto dalla prova in una cartella temporanea (QStandardPaths in modo test), nominativi
// inventati: mai il log vero. Niente radio, niente rete.
#include <QtTest>
#include <QFile>
#include <QHelpEvent>
#include <QLineEdit>
#include <QToolTip>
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
#include "logbook/AD1CCty.hpp"
#include "logbook/logbook.h"
#include "logbook/NbmDxccStatus.hpp"
#include "logbook/NbmNotify.hpp"
#include "logbook/WorkedBefore.hpp"
#include "widgets/NbmCallInfo.hpp"
#include "widgets/NbmCtyPrefix.hpp"
#include "widgets/NbmJtdxFullImport.hpp"
#include "widgets/NbmDxccAlert.hpp"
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

using Highlight = DecodeHighlightingModel::Highlight;
using View = AD1CCty::EntityView;

class TestNbmWaeIh9 final : public QObject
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
    return file.open (QIODevice::WriteOnly) && file.write (contents) == contents.size ();
  }

  // Configuration e LogBook nuovi con le entita' WAE accese o spente (Configuration legge le impostazioni
  // solo alla costruzione)
  bool open (bool wae)
  {
    logbook_.reset ();
    configuration_.reset ();
    settings_->setValue ("Configuration/IncludeWAEEntities", wae);
    settings_->sync ();
    configuration_.reset (new Configuration {&network_, QDir {settings_dir_.path ()}, settings_.get (), nullptr});
    if (configuration_->include_WAE_entities () != wae) return false;
    // Configuration rilegge le regole delle notifiche: avvisi del desktop accesi dopo
    nbm::notifyRules ().desktopAtno = true;
    nbm::notifyRules ().desktopNewBand = true;
    logbook_.reset (new LogBook {configuration_.get ()});
    QSignalSpy finished {logbook_.get (), &LogBook::finished_loading};
    return finished.count () >= 1 || finished.wait (20000);
  }

  DecodeClassification decode (QString const& message, QString const& band) const
  {
    return classifyDecode (DecodedText {"120000 -10  0.3 1500 ~  " + message}, "FT8", band, *logbook_);
  }

  static bool has (DecodeClassification const& c, Highlight h)
  {
    return std::find (c.highlights.begin (), c.highlights.end (), h) != c.highlights.end ();
  }

  QString alert (QString const& message, QString const& band) const
  {
    nbm::dxccAlertReset ();
    return nbm::dxccAlertFor (decode (message, band), band, *logbook_, 1000000);
  }

  nbm::callinfo::Facts info (QString const& call, QString const& band)
  {
    nbm::CallInfo dialog {*logbook_, settings_.get ()};
    dialog.setStation (call, {}, "JN70", band, "FT8");
    return dialog.facts ();
  }

private Q_SLOTS:
  void initTestCase ()
  {
    register_types ();
    QStandardPaths::setTestModeEnabled (true);
    QCoreApplication::setOrganizationName ("WSJT-X");
    QCoreApplication::setApplicationName ("test_nbm_wae_ih9");
    QVERIFY (settings_dir_.isValid ());
    QVERIFY (QDir {}.mkpath (data_directory ()));
    // il cty.dat vero, quello che va nell'installatore
    QFile cty {QFINDTESTDATA ("../../../cty.dat")};
    QVERIFY (cty.open (QIODevice::ReadOnly));
    auto const bytes = cty.readAll ();
    QVERIFY (bytes.contains ("African Italy:"));
    QVERIFY (write_data_file ("cty.dat", bytes));
    // log finto: Italia continentale in 20 m, Pantelleria in 40 m; Sicilia mai lavorata
    QVERIFY (write_data_file ("nbmodes_log.adi", QByteArray {
      "NBMODES prova voce 116<EOH>\n"
      "<CALL:6>IK0AAA<GRIDSQUARE:4>JN61<BAND:3>20M<MODE:3>FT8<QSO_DATE:8>20261201<TIME_ON:6>120000<EOR>\n"
      "<CALL:6>IH9BBB<GRIDSQUARE:4>JM56<BAND:3>40M<MODE:3>FT8<QSO_DATE:8>20261202<TIME_ON:6>200000<EOR>\n"}));
    settings_.reset (new QSettings {settings_dir_.filePath ("settings.ini"), QSettings::IniFormat});
    settings_->clear ();
    nbm::setWorkedFilter ({}, {});
    nbm::setWorkedCutoffUtc ({});
    nbm::notifyRules ().desktopAtno = true;
    nbm::notifyRules ().desktopNewBand = true;
  }

  void cleanupTestCase ()
  {
    nbm::notifyRules ().desktopAtno = false;
    nbm::notifyRules ().desktopNewBand = false;
    nbm::dxccAlertReset ();
    logbook_.reset ();
    configuration_.reset ();
    settings_.reset ();
    QDir {data_directory ()}.removeRecursively ();
  }

  // cty.dat vero: DXCC e WAE di IH9, IG9, IT9 e dei portatili
  void bundledEntities ()
  {
    QVERIFY (open (false));
    auto const& cty = *logbook_->countries ();
    struct Case {char const * call; char const * dxcc; char const * wae; char const * continent; int cq;};
    Case const cases[] {
      {"IH9ZZZ", "Italy", "African Italy", "AF", 33},
      {"IH9/IK0ZZZ", "Italy", "African Italy", "AF", 33},
      {"IK0ZZZ/IH9", "Italy", "African Italy", "AF", 33},
      {"IH9ZZZ/P", "Italy", "African Italy", "AF", 33},
      {"IG9ZZZ", "Italy", "African Italy", "AF", 33},
      {"IT9ZZZ", "Italy", "Sicily", "EU", 15},
      {"IK0ZZZ", "Italy", "Italy", "EU", 15},
      {"IS0ZZZ", "Sardinia", "Sardinia", "EU", 15},
    };
    for (auto const& c : cases)
      {
        auto const r = cty.lookup (c.call);
        QVERIFY2 (r.dxcc.name == c.dxcc, qPrintable (QString {"%1: DXCC %2"}.arg (c.call, r.dxcc.name)));
        QVERIFY2 (r.wae.name == c.wae, qPrintable (QString {"%1: WAE %2"}.arg (c.call, r.wae.name)));
        QVERIFY2 (AD1CCty::continent (r.continent) == QString {c.continent}, c.call);
        QVERIFY2 (r.CQ_zone == c.cq, c.call);
        // sulla riga si scrive il nome abbreviato di cty.dat («AF Italy» per African Italy)
        QCOMPARE (r.display_name (View::DXCC), r.dxcc.abbreviated_name);
        QCOMPARE (r.display_name (View::WAE), r.wae.abbreviated_name);
      }
    QCOMPARE (cty.lookup ("IH9ZZZ").wae.primary_prefix, QString {"IG9"});
    QCOMPARE (cty.lookup ("IH9ZZZ").dxcc.primary_prefix, QString {"I"});
    QCOMPARE (cty.lookup ("IH9ZZZ").display_name (View::WAE), QString {"AF Italy"});
    QCOMPARE (cty.lookup ("IH9ZZZ").display_name (View::DXCC), QString {"Italy"});
    QCOMPARE (cty.lookup ("IT9ZZZ").display_name (View::WAE), QString {"Sicily"});
  }

  // entita' WAE spente (di serie): IH9 conta come Italia
  void dxccView ()
  {
    QVERIFY (open (false));
    QCOMPARE (logbook_->entity_view (), View::DXCC);
    auto const& wb = logbook_->worked_before ();
    // il QSO con IH9 in 40 m vale per l'Italia
    QVERIFY (wb.country_worked ("Italy", {}, "40M", View::DXCC));
    QVERIFY (!wb.country_worked ("Italy", {}, "15M", View::DXCC));
    QCOMPARE (nbm::dxccTotals (wb), qMakePair (1, 0));
    // IH9 in 20 m e IT9 in 40 m: niente colore DXCC, niente avviso
    for (auto const& row : {qMakePair (QString {"CQ IH9ZZZ JM56"}, QString {"20m"}),
                            qMakePair (QString {"CQ IT9ZZZ JM67"}, QString {"40m"}),
                            qMakePair (QString {"CQ IH9/IK0ZZZ"}, QString {"20m"})})
      {
        auto const c = decode (row.first, row.second);
        QVERIFY (c.entity);
        QCOMPARE (c.entity->identity (logbook_->entity_view ()).name, QString {"Italy"});
        QVERIFY2 (!has (c, Highlight::DXCC) && !has (c, Highlight::DXCCBand), qPrintable (row.first));
        QVERIFY2 (alert (row.first, row.second).isEmpty (), qPrintable (row.first));
      }
    // banda mai lavorata per l'Italia: colore e avviso «nuovo sulla banda», non ATNO
    auto const c15 = decode ("CQ IH9ZZZ JM56", "15m");
    QVERIFY (!has (c15, Highlight::DXCC) && has (c15, Highlight::DXCCBand));
    auto const a15 = alert ("CQ IH9ZZZ JM56", "15m");
    QVERIFY2 (a15.startsWith ("15m IH9ZZZ"), qPrintable (a15));
    // Sardegna mai lavorata: ATNO
    auto const sv = decode ("CQ IS0ZZZ JM49", "20m");
    QVERIFY (has (sv, Highlight::DXCC));
    QVERIFY (alert ("CQ IS0ZZZ JM49", "20m").startsWith ("ATNO IS0ZZZ"));
    // Info nominativo: Italia, gia' lavorata in 20 m
    auto const f = info ("IH9ZZZ", "20m");
    QCOMPARE (f.entity, QString {"Italy"});
    QCOMPARE (f.prefix, QString {"I"});
    QVERIFY (!f.newDxcc);
    QCOMPARE (f.continent, QString {"AF"});
    QCOMPARE (f.cqZone, 33);
  }

  // entita' WAE accese: IH9 e' African Italy, IT9 Sicily; l'avviso del desktop resta DXCC
  void waeView ()
  {
    QVERIFY (open (true));
    QCOMPARE (logbook_->entity_view (), View::WAE);
    auto const& wb = logbook_->worked_before ();
    QVERIFY (wb.country_worked ("African Italy", {}, "40M", View::WAE));
    QVERIFY (!wb.country_worked ("African Italy", {}, "20M", View::WAE));
    QVERIFY (wb.country_worked ("Italy", {}, "20M", View::WAE));
    QVERIFY (!wb.country_worked ("Italy", {}, "40M", View::WAE));
    QVERIFY (!wb.country_worked ("Sicily", {}, {}, View::WAE));
    // IH9 in 20 m: African Italy nuova sulla banda (colore), ma l'Italia DXCC e' lavorata in 20 m: niente avviso
    auto const ih20 = decode ("CQ IH9ZZZ JM56", "20m");
    QCOMPARE (ih20.entity->identity (logbook_->entity_view ()).name, QString {"African Italy"});
    QCOMPARE (ih20.entity->display_name (logbook_->entity_view ()), QString {"AF Italy"});
    QVERIFY (!has (ih20, Highlight::DXCC) && has (ih20, Highlight::DXCCBand));
    QVERIFY (alert ("CQ IH9ZZZ JM56", "20m").isEmpty ());
    // IH9 in 40 m: gia' lavorata
    auto const ih40 = decode ("CQ IH9/IK0ZZZ", "40m");
    QVERIFY (!has (ih40, Highlight::DXCC) && !has (ih40, Highlight::DXCCBand));
    // IT9: Sicily mai lavorata (colore «nuovo»), ma niente ATNO: l'Italia e' lavorata
    auto const it9 = decode ("CQ IT9ZZZ JM67", "20m");
    QCOMPARE (it9.entity->identity (logbook_->entity_view ()).name, QString {"Sicily"});
    QVERIFY (has (it9, Highlight::DXCC));
    QVERIFY (alert ("CQ IT9ZZZ JM67", "20m").isEmpty ());
    // IK0 in 40 m: Italia WAE nuova sulla banda, ma l'Italia DXCC c'e' in 40 m grazie a IH9: niente avviso
    auto const ik40 = decode ("CQ IK0ZZZ JN61", "40m");
    QVERIFY (has (ik40, Highlight::DXCCBand));
    QVERIFY (alert ("CQ IK0ZZZ JN61", "40m").isEmpty ());
    // Info nominativo: stessa entita' del «nuovo». Prima della voce 116 diceva «Italy» segnato nuovo in 20 m,
    // con l'Italia gia' lavorata in 20 m
    auto const f20 = info ("IH9ZZZ", "20m");
    QCOMPARE (f20.entity, QString {"African Italy"});
    QCOMPARE (f20.prefix, QString {"IG9"});
    QVERIFY (f20.newDxcc);
    auto const f40 = info ("IH9ZZZ", "40m");
    QCOMPARE (f40.entity, QString {"African Italy"});
    QVERIFY (!f40.newDxcc);
    auto const fik = info ("IK0ZZZ", "20m");
    QCOMPARE (fik.entity, QString {"Italy"});
    QVERIFY (!fik.newDxcc);
  }

  // IC8TEM-Claude (11/12, voce 171 = 136): fumetto del Nominativo DX nella vista compatta, con il LogBook e il
  // cty.dat veri del giro e il log finto: solo quando il campo e' nella compatta, nuovo in grassetto, gia' lavorato,
  // locatore assente, calcolo rifatto solo se cambia qualcosa, log liberato, dati in linea solo se gia' in memoria
  void compactTip ()
  {
    QVERIFY (open (false));
    QLineEdit field;
    field.setToolTip ("fumetto normale del campo");
    nbm::CallInfoTip::Station st;
    st.call = "is0zzz";
    st.myGrid = "JN70";
    st.band = "20m";
    st.mode = "FT8";
    bool haveOnline = false;
    nbm::CallInfoTip tip {*logbook_, &field, [&st] {return st;},
                          [&haveOnline] (QString const& call, nbm::callinfo::Qrz * out) {
                            if (!haveOnline || call != "IS0ZZZ") return false;
                            out->call = call;
                            out->name = "Nome Finto";
                            out->service = "HamQTH";
                            return true;
                          }, nullptr};
    // vista normale, MSHV o JTDX: niente fumetto nostro e nessun calcolo
    QVERIFY (tip.text ().isEmpty ());
    QCOMPARE (tip.computed (), 0);
    QCOMPARE (tip.cachedRecords (), 0);
    QHelpEvent off {QEvent::ToolTip, QPoint {5, 5}, QPoint {5, 5}};
    QCoreApplication::sendEvent (&field, &off);
    QVERIFY (!QToolTip::text ().contains ("Sardinia"));
    st.on = true;
    // Sardegna mai lavorata: nominativo e DXCC in grassetto, senza locatore niente riga «Locator»
    auto const t = tip.text ();
    QVERIFY2 (t.contains ("<b>IS0ZZZ</b>"), qPrintable (t));
    QVERIFY2 (t.contains ("<b>Sardinia (IS) (new on 20m)</b>"), qPrintable (t));
    QVERIFY (t.contains ("font-size:11pt"));
    QVERIFY (!t.contains ("Locator"));
    QVERIFY (!t.contains ("Nome Finto"));
    QVERIFY (t.contains ("View › Callsign info"));
    QCOMPARE (tip.computed (), 1);
    QCOMPARE (tip.cachedRecords (), 2);       // log finto letto una volta
    QCOMPARE (tip.text (), t);                // niente e' cambiato: stesso testo, nessun calcolo
    QCOMPARE (tip.computed (), 1);
    // Qt chiede il fumetto: si mostra il nostro
    QHelpEvent on {QEvent::ToolTip, QPoint {5, 5}, QPoint {5, 5}};
    QVERIFY (QCoreApplication::sendEvent (&field, &on));
    QVERIFY2 (QToolTip::text ().contains ("Sardinia"), qPrintable (QToolTip::text ()));
    QToolTip::hideText ();
    // dati HamQTH gia' in memoria nella finestra: entrano nel fumetto (ricalcolato)
    haveOnline = true;
    auto const o = tip.text ();
    QVERIFY (o.contains ("<b>HamQTH</b>"));
    QVERIFY (o.contains ("Nome Finto"));
    QCOMPARE (tip.computed (), 2);
    // IH9BBB gia' lavorato in 40 m, con il locatore: niente grassetto sul nominativo, QSO nel log
    st.call = "IH9BBB";
    st.grid = "JM56";
    st.band = "40m";
    auto const w = tip.text ();
    QVERIFY2 (!w.contains ("<b>IH9BBB"), qPrintable (w));
    QVERIFY (w.contains ("JM56"));
    QVERIFY (w.contains ("2026-12-02 40m FT8"));
    QCOMPARE (tip.computed (), 3);
    // 60 s dopo l'ultimo fumetto il log si libera; il fumetto dopo lo rilegge uguale
    tip.releaseNow ();
    QCOMPARE (tip.cachedRecords (), 0);
    QCOMPARE (tip.text (), w);
    QCOMPARE (tip.cachedRecords (), 2);
    // campo vuoto: niente fumetto nostro
    st.call.clear ();
    QVERIFY (tip.text ().isEmpty ());
  }

  // Ricercati e DXpedition: entita' fra virgolette col nome DXCC o col nome WAE
  void wantedByEntity ()
  {
    QVERIFY (open (false));
    auto& wanted = nbm::wantedList ();
    auto& dxped = nbm::dxpeditionList ();
    wanted.entries = QStringList {"\"African Italy\""};
    dxped.entries = QStringList {"\"Italy\""};
    auto const ih9 = decode ("CQ IH9ZZZ JM56", "20m");
    auto const it9 = decode ("CQ IT9ZZZ JM67", "20m");
    auto const ik0 = decode ("CQ IK0ZZZ JN61", "20m");
    wanted.entries.clear ();
    dxped.entries.clear ();
    QVERIFY (has (ih9, Highlight::Wanted) && has (ih9, Highlight::DXpedition));
    QVERIFY (!has (it9, Highlight::Wanted) && has (it9, Highlight::DXpedition));
    QVERIFY (!has (ik0, Highlight::Wanted) && has (ik0, Highlight::DXpedition));
  }

  // IC8TEM-Claude (17/12, voce 465, IC8TEM: «i nomi dei paesi ricercati vanno secondo i prefissi, compreso della
  // lista wae (is0 it9)»): i paesi Wanted di JTDX (prefissi) passano dall'importazione (cty.dat vero) e i Ricercati
  // riconoscono la riga dal prefisso del nominativo, WAE compreso, con le entita' WAE spente e accese
  void wantedCountriesFromJtdxPrefixes ()
  {
    QFile file {QFINDTESTDATA ("../../../cty.dat")};
    QVERIFY (file.open (QIODevice::ReadOnly | QIODevice::Text));
    auto const table = nbm::cty::parse (QString::fromLatin1 (file.readAll ()));
    auto const entries = [&table] (char const* jtdx) {
        return nbm::jtdxFull::countryEntries (QString::fromLatin1 (jtdx), &table, true, {});
      };
    QCOMPARE (entries ("IS0"), QStringList {"\"Sardinia\""});
    QCOMPARE (entries ("IT9"), QStringList {"\"Sicily\""});
    QCOMPARE (entries ("I"), QStringList {"\"Italy\""});
    auto& wanted = nbm::wantedList ();
    for (bool const wae : {false, true})
      {
        QVERIFY (open (wae));
        auto const hit = [this] (char const* message) {
            return has (decode (QString::fromLatin1 (message), "20m"), Highlight::Wanted);
          };
        wanted.entries = entries ("IS0");
        QVERIFY (hit ("CQ IS0ZZZ JN40"));
        QVERIFY (!hit ("CQ IT9ZZZ JM67"));
        QVERIFY (!hit ("CQ I8ZZZ JN70"));
        wanted.entries = entries ("IT9");
        QVERIFY (hit ("CQ IT9ZZZ JM67"));
        QVERIFY (!hit ("CQ IS0ZZZ JN40"));
        QVERIFY (!hit ("CQ I8ZZZ JN70"));
        // «Italy» e' il paese DXCC anche della Sicilia (che e' solo WAE); la Sardegna e' un paese DXCC a se'
        wanted.entries = entries ("I");
        QVERIFY (hit ("CQ I8ZZZ JN70"));
        QVERIFY (hit ("CQ IT9ZZZ JM67"));
        QVERIFY (!hit ("CQ IS0ZZZ JN40"));
        wanted.entries.clear ();
      }
  }
};

QTEST_MAIN (TestNbmWaeIh9);

#include "test_nbm_wae_ih9.moc"
