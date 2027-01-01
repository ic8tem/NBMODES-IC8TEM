// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM - voci 220-234 (11/12, IC8TEM: «ti indico da 220 a 225, poi da 229 a 234»): impostazioni prese da
// MSHV (studio in memoria/studio-impostazioni-mshv.md). Codice scritto da zero; da MSHV solo le idee e i limiti dei
// valori. Niente automatismi del QSO senza operatore (condizioni di K1JT sul nome FT8).
// Qui solo il collegamento con la finestra principale; le decisioni stanno in NbmMshvSettings.hpp (test_nbm_mshv_settings).
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "widgets/NbmSafeResult.hpp"   // IC8TEM-Claude (20/12, voce 551)

#include <algorithm>

#include <QAction>
#include <QActionGroup>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QMenu>
#include <QMessageBox>
#include <QSettings>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTimer>
#include <QUrl>
#include <QtConcurrent/QtConcurrentRun>
#include "Logger.hpp"
#include "logbook/logbook.h"
#include "widgets/NbmCrashReport.hpp"
#include "widgets/NbmFsk441Seq.hpp"
#include "widgets/NbmImportPending.hpp"
#include "widgets/NbmImportSpectrumStart.hpp"
#include "widgets/NbmMshvEngine.hpp"
#include "widgets/NbmMshvSettings.hpp"
#include "widgets/NbmPingDisplay.hpp"
extern qint32 g_iptt;   // widgets/mainwindow.cpp (PTT acceso)

namespace
{
  // IC8TEM-Claude (11/12, revisione 1.9.0): voce 223, copia del log fuori dal thread GUI. Una sola copia alla volta
  // (busy) e un solo rinvio in attesa se si e' in TX (retry). MainWindow e' una sola: bastano due variabili del file
  bool nbmLogCopyBusy {false};
  bool nbmLogCopyRetry {false};
  struct NbmLogCopyResult
  {
    int copied {0};
    QStringList shrunk;   // avvisi «file sceso sotto la copia di oggi», da scrivere nel registro dal thread GUI
  };

  // tutto il lavoro sul disco: solo percorsi in ingresso, niente oggetti della finestra (gira in QtConcurrent)
  NbmLogCopyResult nbmLogCopyWork (QString const& rootPath, QString const& day, QStringList const& sources)
  {
    NbmLogCopyResult r;
    QDir root {rootPath};
    if (!root.mkpath (day)) return r;
    QDir const dest {root.absoluteFilePath (day)};
    for (auto const& src : sources)
      {
        QFileInfo const fi {src};
        if (!fi.exists () || fi.size () == 0) continue;
        auto const out = dest.absoluteFilePath (fi.fileName ());
        QFileInfo const old {out};
        auto const d = nbm::mshvset::copyDecision (fi.size (), fi.lastModified ().toMSecsSinceEpoch (), old.exists (), old.size (),
                                                   old.exists () ? old.lastModified ().toMSecsSinceEpoch () : 0);
        if (d == nbm::mshvset::CopyDecision::Same) continue;
        if (d == nbm::mshvset::CopyDecision::Shrunk)
          {
            r.shrunk << QStringLiteral ("%1 e' sceso a %2 byte contro %3 della copia di oggi")
                          .arg (fi.fileName ()).arg (fi.size ()).arg (old.size ());
            continue;
          }
        auto const tmp = dest.absoluteFilePath (fi.fileName () + ".tmp");
        QFile::remove (tmp);
        // IC8TEM-Claude (11/12, revisione 1.9.0): copia a blocchi con QFile e non QFile::copy: su Windows CopyFile apre
        // l'ADIF senza lasciare scrivere gli altri, e un QSO registrato durante la copia (ora in un altro thread) non
        // entrerebbe nel log. QFile apre in condivisione; l'ora del file si rimette a mano per copyDecision
        {
          QFile in {src};
          QFile out {tmp};
          if (!in.open (QIODevice::ReadOnly) || !out.open (QIODevice::WriteOnly)) continue;
          bool ok = true;
          while (ok && !in.atEnd ())
            {
              auto const chunk = in.read (1 << 20);
              ok = !chunk.isEmpty () && out.write (chunk) == chunk.size ();
            }
          out.close ();
          if (!ok) {QFile::remove (tmp); continue;}
          QFile t {tmp};
          if (t.open (QIODevice::ReadWrite)) t.setFileTime (fi.lastModified (), QFileDevice::FileModificationTime);
        }
        QFile::remove (out);
        if (QFile::rename (tmp, out)) ++r.copied;
      }
    for (auto const& old : nbm::mshvset::copiesToDelete (root.entryList (QDir::Dirs | QDir::NoDotAndDotDot)))
      QDir {root.absoluteFilePath (old)}.removeRecursively ();
    return r;
  }
}

namespace
{
  // menu che contiene l'azione col nome dato (dopo nbmMenuTree le azioni stanno nei sottomenu)
  QMenu * menuOf (QWidget * root, char const * actionName, QAction ** found = nullptr)
  {
    for (auto * m : root->findChildren<QMenu *> ())
      for (auto * a : m->actions ())
        if (a->objectName () == QLatin1String {actionName})
          {
            if (found) *found = a;
            return m;
          }
    return nullptr;
  }

  // inserisce dopo l'azione «after» del menu (in fondo se non c'e')
  void insertAfter (QMenu * menu, QAction * after, QAction * a)
  {
    auto const list = menu->actions ();
    int const i = list.indexOf (after);
    if (i >= 0 && i + 1 < list.size ()) menu->insertAction (list.at (i + 1), a);
    else menu->addAction (a);
  }

  QAction * checkable (QObject * parent, QString const& text, QString const& tip, char const * name, bool on)
  {
    auto * a = new QAction {text, parent};
    a->setObjectName (QLatin1String {name});
    a->setCheckable (true);
    a->setChecked (on);
    a->setToolTip (tip);
    return a;
  }
}

void MainWindow::nbmMshvApplyStatics ()
{
  // voce 220: «S Limit» per famiglia; voce MSHV 231: MSK144 del decoder di MSHV
  for (auto const& mode : {QStringLiteral ("JTMS"), QStringLiteral ("ISCAT"), QStringLiteral ("JT6M")})
    {
      auto const spec = nbm::mshvset::sLimitSpec (mode);
      nbm::MshvEngine::setSLimit (mode, m_settings->value (nbm::mshvset::sLimitKey (mode), spec.def).toInt ());
    }
  nbm::MshvEngine::setMskRx (ui->cbShMsgs->isChecked (), ui->cbSWL->isChecked ());
}

void MainWindow::nbmMshvSetSetup ()
{
  nbmMshvApplyStatics ();
  // voce MSHV 231: le caselle «Sh» e «SWL» della scheda valgono anche per il MSK144 del decoder di MSHV
  connect (ui->cbShMsgs, &QCheckBox::toggled, this, [this] {nbmMshvApplyStatics ();});
  connect (ui->cbSWL, &QCheckBox::toggled, this, [this] {nbmMshvApplyStatics ();});

  QAction * mskDouble = nullptr;
  auto * decodeMenu = menuOf (this, "nbmActMskDouble", &mskDouble);
  if (!decodeMenu) decodeMenu = ui->menuDecode;

  // voce 221 (equalizzazione Rx del MSK144 di MSHV) tolta dopo la revisione: MSHV la usa solo nella decodifica in tempo
  // reale (msk_144_40_rtd), qui il decoder di MSHV gira a fine periodo (msk_144_40_decode la tiene spenta)

  // ---- voce MSHV 233: JT65, massimo di decodifiche
  {
    auto * m = new QMenu {tr ("JT65: maximum decodes per period"), decodeMenu};
    m->setObjectName (QStringLiteral ("nbmMenuJt65Max"));
    m->setToolTipsVisible (true);
    auto * g = new QActionGroup {m};
    int const cur = m_settings->value ("NBM/Jt65MaxDecodes", 0).toInt ();
    for (int n : {0, 4, 8, 16, 32})
      {
        auto * a = m->addAction (n ? QString::number (n) : tr ("All"));
        a->setCheckable (true);
        a->setChecked (n == cur || (n == 0 && !nbm::mshvset::jt65CapCode (cur)));
        a->setToolTip (tr ("JT65 stops after this many decodes in one period (as MSHV «Max decoded signals»): "
                           "on slow computers the decoder finishes in time. All = no limit"));
        g->addAction (a);
        connect (a, &QAction::triggered, this, [this, n] {
            m_settings->setValue ("NBM/Jt65MaxDecodes", n);
            LOG_INFO ("JT65: massimo di decodifiche per periodo " << n);
          });
      }
    ui->menuDecode->addAction (m->menuAction ());   // voce 410: non in «Meteor scatter», con le altre voci di Decodifica
  }

  // ---- voce 222: riga «nessuna decodifica» nei modi meteor scatter
  {
    auto * a = checkable (this, tr ("Meteor scatter: line for periods without decodes"),
                          tr ("In Band Activity a dashed line «no decodes» marks each receive period with nothing decoded "
                              "(as MSHV). Not for transmit periods or periods excluded from receive"),
                          "nbmActMsNoDecodeLine", m_settings->value ("NBM/MsNoDecodeLine", true).toBool ());
    connect (a, &QAction::toggled, this, [this] (bool on) {m_settings->setValue ("NBM/MsNoDecodeLine", on);});
    insertAfter (decodeMenu, mskDouble, a);
    // ---- voce 903: ping forte non letto riprovato negli altri modi
    auto * o = checkable (this, tr ("Meteor scatter: try strong unread pings in the other modes"),
                          tr ("Off by default. A strong ping that no decoder has read is tried again in the other meteor scatter "
                              "modes (MSK144, FSK441, JTMS, ISCAT, JT6M). Only lines with two callsigns, or CQ and one, are shown; "
                              "they never move the sequence"),
                          "nbmActMsOtherModes", m_settings->value ("NBM/MsOtherModes", false).toBool ());
    connect (o, &QAction::toggled, this, [this] (bool on) {
        m_settings->setValue ("NBM/MsOtherModes", on);
        LOG_INFO ("Meteor scatter: ping forti non letti negli altri modi " << (on ? "acceso" : "spento"));
      });
    insertAfter (decodeMenu, a, o);
  }

  // ---- File › Log: voci 223 (copia giornaliera, esporta/importa), 229 (doppioni), 230 (rapporti di crash)
  QAction * logWindow = nullptr;
  auto * logMenu = menuOf (this, "nbmActLogWindow", &logWindow);
  if (!logMenu) logMenu = ui->menuFile;
  {
    auto * a = checkable (this, tr ("Warn when calling a station already worked (band and mode)"),
                          tr ("After a double click on a decode, the status bar says if the call is already in the log on "
                              "this band and mode. Only a warning: the call goes on as usual"),
                          "nbmActDupeWarn", m_settings->value ("NBM/DupeWarn", true).toBool ());
    connect (a, &QAction::toggled, this, [this] (bool on) {m_settings->setValue ("NBM/DupeWarn", on);});
    insertAfter (logMenu, logWindow, a);
    auto * c = checkable (this, tr ("Daily copy of the log (last 14 days)"),
                          tr ("Every day, and then every hour, the ADIF log and wsjtx.log are copied to the folder "
                              "log-copies (one folder per day, the last 14 are kept)"),
                          "nbmActLogDailyCopy", m_settings->value ("NBM/LogDailyCopy", true).toBool ());
    connect (c, &QAction::toggled, this, [this] (bool on) {
        m_settings->setValue ("NBM/LogDailyCopy", on);
        if (on) nbmLogDailyCopy ();
      });
    insertAfter (logMenu, a, c);
    auto * open = new QAction {tr ("Open the log copies folder"), this};
    open->setObjectName (QStringLiteral ("nbmActLogCopies"));
    connect (open, &QAction::triggered, this, [this] {
        auto const dir = m_config.writeable_data_dir ().absoluteFilePath ("log-copies");
        QDir {}.mkpath (dir);
        QDesktopServices::openUrl (QUrl::fromLocalFile (dir));
      });
    insertAfter (logMenu, c, open);
    auto * crash = new QAction {tr ("Open the crash reports folder"), this};
    crash->setObjectName (QStringLiteral ("nbmActCrashReports"));
    connect (crash, &QAction::triggered, this, [] {
        auto const dir = QDir {QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation)}.absoluteFilePath ("CrashReports");
        QDir {}.mkpath (dir);
        QDesktopServices::openUrl (QUrl::fromLocalFile (dir));
      });
    insertAfter (logMenu, open, crash);
  }
  // IC8TEM-Claude (11/12, revisione 1.9.0): al cambio di configurazione MainWindow si ricrea: niente copia o rinvio
  // rimasti «in corso» dalla finestra vecchia, e le macro MS della configurazione nuova si rileggono
  nbmLogCopyBusy = false;
  nbmLogCopyRetry = false;
  nbm::fsk441::invalidateMacrosCache ();
  m_nbmLogCopyTimer = new QTimer {this};
  m_nbmLogCopyTimer->setInterval (3600 * 1000);
  connect (m_nbmLogCopyTimer, &QTimer::timeout, this, &MainWindow::nbmLogDailyCopy);
  m_nbmLogCopyTimer->start ();
  QTimer::singleShot (20000, this, &MainWindow::nbmLogDailyCopy);   // dopo l'avvio, a programma fermo

  // ---- voce 223: esporta/importa le impostazioni, accanto a «Importa impostazioni» (JTDX, MSHV)
  {
    QAction * imp = nullptr;
    auto * m = menuOf (this, "nbmActImportSettings", &imp);
    if (!m) m = ui->menuFile;
    auto * ex = new QAction {tr ("Export NBMODES settings to a file…"), this};
    ex->setObjectName (QStringLiteral ("nbmActExportOwnSettings"));
    ex->setToolTip (tr ("Writes all settings to an .ini file, without passwords and service keys"));
    connect (ex, &QAction::triggered, this, &MainWindow::nbmSettingsExport);
    auto * im = new QAction {tr ("Import NBMODES settings from a file…"), this};
    im->setObjectName (QStringLiteral ("nbmActImportOwnSettings"));
    im->setToolTip (tr ("Reads a file made with «Export NBMODES settings»: the values apply at the next start"));
    connect (im, &QAction::triggered, this, &MainWindow::nbmSettingsImport);
    insertAfter (m, imp, ex);
    insertAfter (m, ex, im);
  }

  // ---- voce 224: Strumenti › Potenza TX e ROS: avvisi ALC e potenza (spenti di serie)
  {
    QAction * alc = nullptr;
    auto * m = menuOf (this, "nbmActAlc", &alc);
    if (!m) m = ui->menuTools;
    auto * a = checkable (this, tr ("Warn if ALC stays over half scale"),
                          tr ("During TX, if the radio ALC stays over 50% for 3 seconds the status bar warns once per "
                              "transmission: lower Vol TX (digital modes should not use ALC). Needs power and SWR from CAT"),
                          "nbmActAlcWarn", m_settings->value ("NBM/AlcWarn", false).toBool ());
    connect (a, &QAction::toggled, this, [this] (bool on) {m_settings->setValue ("NBM/AlcWarn", on);});
    insertAfter (m, alc, a);
    auto * p = checkable (this, tr ("Warn if power drops under half"),
                          tr ("During TX, if the power read from the radio stays under half of the previous transmission "
                              "on this band for 3 seconds, the status bar warns once: check antenna, amplifier and cables"),
                          "nbmActPowerWarn", m_settings->value ("NBM/PowerWarn", false).toBool ());
    connect (p, &QAction::toggled, this, [this] (bool on) {m_settings->setValue ("NBM/PowerWarn", on);});
    insertAfter (m, a, p);
  }

  // ---- voce 225: FT8/FT4 › Invia 73 dopo RR73 (acceso di serie, come oggi)
  {
    auto * a = checkable (this, tr ("Send 73 after RR73"),
                          tr ("On (usual): after my R+report and the DX's RR73, one 73 is sent. Off (as MSHV): the QSO is "
                              "logged at the RR73 and the transmission stops without the 73. FT8, FT4, FT2 and Q65; not "
                              "with special activities or Multi Answer"),
                          "nbmActSend73AfterRr73", m_settings->value ("NBM/Send73AfterRr73", true).toBool ());
    connect (a, &QAction::toggled, this, [this] (bool on) {
        m_settings->setValue ("NBM/Send73AfterRr73", on);
        LOG_INFO ("Invia 73 dopo RR73: " << (on ? "si'" : "no"));
      });
    (m_nbmFt8Menu ? m_nbmFt8Menu : ui->menuTools)->addAction (a);
  }

  // ---- voce MSHV 234: righe Rx/Tx del display MS
  connect (ui->RxFreqSpinBox, QOverload<int>::of (&QSpinBox::valueChanged), this, [this] {nbmMsRxTxToDisplay ();});
  connect (ui->TxFreqSpinBox, QOverload<int>::of (&QSpinBox::valueChanged), this, [this] {nbmMsRxTxToDisplay ();});

  // ---- voce MSHV 230: rapporti di crash completati a questo avvio
  auto const crashes = nbm::crash::finalizedAtStart ();
  if (!crashes.isEmpty ())
    {
      // solo i nomi dei file: il percorso contiene il nome dell'utente e il registro va nel pacchetto per l'assistenza
      QStringList names;
      for (auto const& c : crashes) names << QFileInfo {c}.fileName ();
      LOG_WARN ("Rapporto di crash dell'avvio precedente in CrashReports: " << names.join (", "));
      QTimer::singleShot (3000, this, [this] {
          statusBar ()->showMessage (tr ("NBMODES closed by a crash last time: report saved (File › Log › Open the crash reports folder)"), 30000);
        });
    }
}

void MainWindow::nbmMsRxTxToDisplay ()
{
  if (m_nbmPing) m_nbmPing->setRxTxHz (ui->RxFreqSpinBox->value (), ui->TxFreqSpinBox->value ());
}

int MainWindow::nbmJt65CapBits () const
{
  return nbm::mshvset::jt65CapBits (m_settings->value ("NBM/Jt65MaxDecodes", 0).toInt ());
}

bool MainWindow::nbmSkip73AfterRr73 () const
{
  // voce 225: solo se l'operatore l'ha spento; mai con attivita' speciali, Multi Answer o Caccia (hanno la loro sequenza)
  return !m_settings->value ("NBM/Send73AfterRr73", true).toBool () && nbm::mshvset::skip73Mode (m_mode)
    && m_specOp == SpecOp::NONE && !m_nbmMaOn && !m_nbmHuntOn;
}

// ---- voce 222
void MainWindow::nbmMsNoDecodeNote (int hms, bool tx)
{
  if (hms < 0) return;
  nbm::mshvset::remember (tx ? m_nbmMsTxUtcs : m_nbmMsLineUtcs, QString::asprintf ("%06d", hms));
}

void MainWindow::nbmMsNoDecodeJudge (QString const& utc)
{
  if (utc.isEmpty () || !m_settings->value ("NBM/MsNoDecodeLine", true).toBool ()) return;
  int const hms = utc.left (6).toInt ();
  // periodo escluso dalla ricezione (RX solo 1o/2o, voce 97) o aperto dal clic dell'operatore
  bool const rxOk = nbmRxPeriodDecodes (hms, false) || m_nbmRxManualUtc.contains (hms);
  if (!nbm::mshvset::wantNoDecodeLine (utc.left (6), m_nbmMsTxUtcs, m_nbmMsLineUtcs, rxOk)) return;
  ui->decodedTextBrowser->insertLineSpacer (nbm::mshvset::noDecodeText (utc.left (6), tr ("no decodes")));
}

void MainWindow::nbmMsPeriodDone (QString const& utc)
{
  // revisione: si giudica sempre il periodo prima, alla fine di quello dopo. Le righe di MSHV (fine periodo), del motore N
  // (thread dopo MSHV), dei clic del display e le ultime di mskrtd sono arrivate; un giudizio a «finished» di MSHV dava
  // falsi «nessuna decodifica» e una riga vecchia dopo un cambio di modo. La riga esce dopo quelle del periodo seguente
  auto const cur = utc.left (6);
  if (!m_nbmMsPrevUtc.isEmpty () && m_nbmMsPrevUtc != cur) nbmMsNoDecodeJudge (m_nbmMsPrevUtc);
  m_nbmMsPrevUtc = cur;
}

// ---- voce 223
void MainWindow::nbmLogDailyCopy ()
{
  if (!m_settings->value ("NBM/LogDailyCopy", true).toBool ()) return;
  if (nbmLogCopyBusy) return;   // la copia di prima non e' ancora finita
  // IC8TEM-Claude (11/12, revisione 1.9.0): mai durante una TX o col PTT acceso: si rimanda di 10 s (non di un'ora,
  // altrimenti con la TX ogni periodo la copia saltava sempre). 10 s non e' multiplo dei periodi di 15 s: il rinvio cade
  // presto in un periodo di ricezione
  if (m_transmitting || g_iptt == 1)
    {
      if (!nbmLogCopyRetry)
        {
          nbmLogCopyRetry = true;
          QTimer::singleShot (10000, this, [this] {
              nbmLogCopyRetry = false;
              nbmLogDailyCopy ();
            });
        }
      return;
    }
  // IC8TEM-Claude (11/12, revisione 1.9.0): la copia (CopyFile dell'ADIF intero, decine di MB su PC vecchi con disco
  // meccanico) gira fuori dal thread GUI: guiUpdate e l'inizio della TX non aspettano il disco. Al thread vanno solo i
  // percorsi; il registro si scrive qui, a copia finita
  QDir const data {m_config.writeable_data_dir ()};
  auto const rootPath = data.absoluteFilePath ("log-copies");
  auto const day = nbm::mshvset::copyDirName (QDateTime::currentDateTimeUtc ().date ());
  QStringList const sources {m_config.adif_log_file_path (), data.absoluteFilePath ("wsjtx.log")};
  nbmLogCopyBusy = true;
  auto * watcher = new QFutureWatcher<NbmLogCopyResult> {this};
  connect (watcher, &QFutureWatcher<NbmLogCopyResult>::finished, this, [watcher, day] {
      nbmLogCopyBusy = false;
      auto const r = nbm::safeResult (*watcher, NbmLogCopyResult {}, "Copia giornaliera del log");   // voce 551
      for (auto const& w : r.shrunk)
        LOG_WARN ("Copia giornaliera: " << w << ": copia tenuta, controlla il log");
      if (r.copied) LOG_DEBUG ("Copia giornaliera del log in log-copies/" << day << " (" << r.copied << " file)");
      watcher->deleteLater ();
    });
  watcher->setFuture (QtConcurrent::run (nbmLogCopyWork, rootPath, day, sources));
}

void MainWindow::nbmSettingsExport ()
{
  auto const file = QFileDialog::getSaveFileName (this, tr ("Export NBMODES settings"),
                                                  QDir {QStandardPaths::writableLocation (QStandardPaths::DocumentsLocation)}
                                                    .absoluteFilePath ("NBMODES-settings.ini"),
                                                  tr ("Settings (*.ini)"));
  if (file.isEmpty ()) return;
  writeSettings ();   // revisione: molti valori della finestra si scrivono solo alla chiusura
  m_settings->sync ();
  QFile::remove (file);
  QSettings out {file, QSettings::IniFormat};
  int n = 0, skipped = 0;
  for (auto const& k : m_settings->allKeys ())
    {
      if (nbm::mshvset::isSecretKey (k)) {++skipped; continue;}
      out.setValue (k, m_settings->value (k));
      ++n;
    }
  out.sync ();
  if (out.status () != QSettings::NoError)
    {
      QMessageBox::warning (this, tr ("Export NBMODES settings"), tr ("Could not write %1").arg (QDir::toNativeSeparators (file)));
      return;
    }
  LOG_INFO ("Impostazioni esportate: " << n << " valori, " << skipped << " password/chiavi lasciate fuori");
  statusBar ()->showMessage (tr ("Settings exported: %1 values (passwords and keys left out)").arg (n), 10000);
}

void MainWindow::nbmSettingsImport ()
{
  auto const file = QFileDialog::getOpenFileName (this, tr ("Import NBMODES settings"),
                                                  QStandardPaths::writableLocation (QStandardPaths::DocumentsLocation),
                                                  tr ("Settings (*.ini)"));
  if (file.isEmpty ()) return;
  QSettings in {file, QSettings::IniFormat};
  QVariantMap values;
  for (auto const& k : in.allKeys ())
    if (!nbm::mshvset::isSecretKey (k) && !nbm::mshvset::isLocalStateKey (k) && !nbm::mshvset::isMachineKey (k))
      values[k] = in.value (k);
  if (values.isEmpty ())
    {
      QMessageBox::warning (this, tr ("Import NBMODES settings"), tr ("No settings found in %1").arg (QDir::toNativeSeparators (file)));
      return;
    }
  // IC8TEM-Claude (17/12, voce 483, IU8MHG: il 16/12 aveva importato da qui il suo WSJT-X.ini con StartFreq=500 e
  // lo spettro e la decodifica partivano da 500 Hz senza che lo sapesse): se il file porta un inizio sopra 0 si dice
  QString question = tr ("%1 values will be applied at the next start of NBMODES (passwords, window positions, "
                         "other profiles, folders, radio ports, sound cards, call and locator are not "
                         "touched). Continue?").arg (values.size ());
  int const startHz = nbm::importSpectrum::startHz (values);
  if (startHz && m_settings->value (nbm::importSpectrum::key (), 0).toInt () != startHz)
    {
      question += QStringLiteral ("\n\n") + tr ("The spectrum and the decoding will start from %1 Hz (WideGraph/StartFreq in the file): "
                                               "change it with «Start» in the Spectrum window.").arg (startHz);
      LOG_INFO ("Importazione impostazioni: il file porta l'inizio dello spettro a " << startHz << " Hz (anche la decodifica parte da li')");
    }
  if (QMessageBox::question (this, tr ("Import NBMODES settings"), question) != QMessageBox::Yes) return;
  auto const pending = nbm::importPending::path (m_config.writeable_data_dir ().absolutePath ());
  if (!nbm::importPending::add (pending, values))
    {
      QMessageBox::warning (this, tr ("Import NBMODES settings"), tr ("Could not write %1").arg (QDir::toNativeSeparators (pending)));
      return;
    }
  LOG_INFO ("Impostazioni da importare al prossimo avvio: " << values.size () << " valori da " << QFileInfo {file}.fileName ());
  QMessageBox::information (this, tr ("Import NBMODES settings"), tr ("Close and restart NBMODES to apply the settings."));
}

// ---- voce 224
void MainWindow::nbmPowerWarnFeed (Transceiver::TransceiverState const& s)
{
  bool const alcOn = m_settings->value ("NBM/AlcWarn", false).toBool ();
  bool const powOn = m_settings->value ("NBM/PowerWarn", false).toBool ();
  bool const ptt = s.online () && s.ptt () && m_transmitting && !m_tune;
  auto const band = nominalRxBand ();
  if (band != m_nbmPowerRefBand)
    {
      m_nbmPowerRefBand = band;
      m_nbmLastTxPeakMw = 0;
      m_nbmTxPeakMw = 0;
    }
  if (ptt) m_nbmTxPeakMw = std::max (m_nbmTxPeakMw, s.power ());
  else if (m_nbmTxPeakMw)
    {
      m_nbmLastTxPeakMw = m_nbmTxPeakMw;   // riferimento per la TX dopo
      m_nbmTxPeakMw = 0;
    }
  if (!alcOn && !powOn)
    {
      m_nbmPowerWarn.feed (false, 0, 0, 0, 0, 0, false);
      return;
    }
  auto const k = m_nbmPowerWarn.feed (ptt, s.alc (), s.power (), m_nbmLastTxPeakMw, QDateTime::currentMSecsSinceEpoch (),
                                      alcOn ? 50 : 0, powOn);
  if (k == nbm::mshvset::PowerWarn::Alc)
    {
      LOG_WARN ("Avviso ALC: " << s.alc () / 10 << "% per 3 s in TX");
      statusBar ()->showMessage (tr ("ALC at %1%: lower Vol TX").arg (s.alc () / 10), 15000);
    }
  else if (k == nbm::mshvset::PowerWarn::LowPower)
    {
      LOG_WARN ("Avviso potenza: " << s.power () / 1000. << " W contro " << m_nbmLastTxPeakMw / 1000. << " W della TX prima");
      nbmRefuse (tr ("Power %1 W, under half of the last transmission (%2 W): check antenna and cables")
                                   .arg (s.power () / 1000., 0, 'f', 0).arg (m_nbmLastTxPeakMw / 1000., 0, 'f', 0), 15000);
    }
}

// ---- voce 229
void MainWindow::nbmDupeWarn (QString const& dxBefore)
{
  if (!m_settings->value ("NBM/DupeWarn", true).toBool ()) return;
  auto const call = ui->dxCallEntry->text ().trimmed ().toUpper ();
  // revisione: solo se il doppio clic ha cambiato il DX (non sulla mia riga TX, non sul DX appena registrato)
  if (call.isEmpty () || call == dxBefore.trimmed ().toUpper ()) return;
  // il modo con cui il QSO va nel log (FSK441, JT6M, ISCAT nei modi MS: mainwindow_qso.cpp), non «MSK144»
  auto const mode = nbmFsk441Active () ? nbm::fsk441::adifMode (m_nbmPing->msMode ()) : m_mode;
  auto const looked_up = m_logBook.countries ()->lookup (call);
  bool callB4, countryB4, gridB4, contB4, cqB4, ituB4;
  m_logBook.match (call, mode, QString {}, looked_up, callB4, countryB4, gridB4, contB4, cqB4, ituB4, nominalRxBand ());
  if (!callB4) return;
  LOG_INFO ("Doppione: " << call << " gia' nel log su " << nominalRxBand () << " " << mode);
  statusBar ()->showMessage (tr ("%1 is already in the log on %2 %3").arg (call, nominalRxBand (), mode), 10000);
}
