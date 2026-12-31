// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (31/12, voce 869, decisione di IC8TEM del 30/12): ultimi 10 minuti di audio, da rileggere col decoder o da
// riascoltare. Spento di serie. Si rilegge con la strada di File > Apri: TX spenta, poi si torna in ascolto da soli.
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QAction>
#include <QDesktopServices>
#include <QMenu>
#include <QSettings>
#include <QUrl>

#include "Configuration.hpp"
#include "Logger.hpp"
#include "NbmClockFix.hpp"
#include "NbmPingWav.hpp"
#include "models/Bands.hpp"

QDir MainWindow::nbmLast10Dir () const
{
  return QDir {m_config.writeable_data_dir ().absoluteFilePath (QStringLiteral ("last10"))};
}

QString MainWindow::nbmLast10Key () const
{
  return nbm::Last10::key (m_mode, m_nSubMode, m_TRperiod, m_config.bands ()->find (m_freqNominalPeriod ? m_freqNominalPeriod : m_operatingFrequency.rx ()));
}

QList<QAction *> MainWindow::nbmLast10Actions ()
{
  auto * keep = new QAction {tr ("Keep the last 10 minutes of audio"), this};
  keep->setObjectName (QStringLiteral ("nbmActLast10Keep"));
  keep->setCheckable (true);
  m_nbmLast10On = m_settings->value (QStringLiteral ("NBM/KeepLast10"), false).toBool ();
  keep->setChecked (m_nbmLast10On);
  auto * again = new QAction {tr ("Decode the last 10 minutes again"), this};
  again->setObjectName (QStringLiteral ("nbmActLast10Decode"));
  auto * folder = new QAction {tr ("Folder of the last 10 minutes…"), this};
  folder->setObjectName (QStringLiteral ("nbmActLast10Folder"));
  m_nbmLast10.prune (nbmLast10Dir ());   // resti di un avvio prima
  connect (keep, &QAction::toggled, this, [this] (bool on) {
      m_nbmLast10On = on;
      m_settings->setValue (QStringLiteral ("NBM/KeepLast10"), on);
      LOG_INFO ("Ultimi 10 minuti di audio: " << (on ? "accesi" : "spenti"));
      if (on || m_nbmLast10Active) return;
      m_nbmLast10.clear ();
      m_nbmLast10.prune (nbmLast10Dir ());
    });
  connect (again, &QAction::triggered, this, [this] {nbmLast10Decode ();});
  connect (folder, &QAction::triggered, this, [this] {
      QDesktopServices::openUrl (QUrl::fromLocalFile (nbmLast10Dir ().absolutePath ()));
    });
  auto const state = [this, again, folder] {
      again->setEnabled (!m_transmitting && !m_nbmLast10Active && ui->actionOpen->isEnabled ()
                         && !m_nbmLast10.names (nbmLast10Key ()).isEmpty ());
      folder->setEnabled (nbmLast10Dir ().exists ());
    };
  connect (ui->menuFile, &QMenu::aboutToShow, this, state);
  state ();
  return {keep, again, folder};
}

// a fine periodo, dal vivo: lo stesso audio che va al decoder
void MainWindow::nbmLast10Save (int samples, Frequency frequency)
{
  if (!m_nbmLast10On || m_diskData || !nbm::Last10::modeAllowed (m_mode)) return;
  auto const dir = nbmLast10Dir ();
  if (!dir.exists () && !QDir {}.mkpath (dir.absolutePath ())) return;
  auto const name = nbm::wavPeriodName (nbm::clockfix::nowMs (), m_TRperiod);
  m_nbmLast10.add (nbmLast10Key (), name, m_TRperiod);
  m_nbmLast10.prune (dir);
  save_wave_file (dir.absoluteFilePath (name), samples, frequency, QStringLiteral ("NoVal"));
}

void MainWindow::nbmLast10Decode ()
{
  auto const names = m_nbmLast10.names (nbmLast10Key ());
  if (names.isEmpty () || m_transmitting || m_nbmLast10Active || decoderBusy () || m_wav_load_coordinator.isLoading ()) return;
  bool const listening = m_monitoring;
  on_stopButton_clicked ();   // Monitor e «Abilita TX» spenti
  nbmTxOffForStop ("ultimi 10 minuti");
  m_nbmLast10.prune (nbmLast10Dir ());
  m_nbmLast10Active = true;
  m_nbmLast10Resume = listening;
  m_nbmLast10Idle = 0;
  m_nbmLast10Path = m_path;   // File > Apri il successivo riparte dal file dell'operatore
  m_path = nbmLast10Dir ().absoluteFilePath (names.first () + QStringLiteral (".wav"));
  m_diskData = true;
  m_loopall = names.size () > 1;
  m_bNoMoreFiles = !m_loopall;
  LOG_INFO ("Ultimi 10 minuti: rileggo " << names.size () << " periodi di " << m_mode);
  read_wav_file (m_path);
}

// da guiUpdate (100 ms): l'ultimo file e' finito, oppure l'operatore ha premuto Stop, Monitor o cambiato modo
void MainWindow::nbmLast10Tick ()
{
  if (!m_nbmLast10Active) return;
  bool const stopped = !m_diskData || m_monitoring || (!m_loopall && !m_bNoMoreFiles && !m_startAnother);
  if (!stopped)
    {
      bool const busy = !m_bNoMoreFiles || m_startAnother || decoderBusy () || m_wav_load_coordinator.isLoading ();
      m_nbmLast10Idle = busy ? 0 : m_nbmLast10Idle + 1;
      if (m_nbmLast10Idle < 20) return;   // 2 s: i modi MS decodificano in sottofondo
    }
  m_nbmLast10Active = false;
  m_loopall = m_startAnother = m_bNoMoreFiles = false;
  m_path = m_nbmLast10Path;
  if (!m_nbmLast10On)
    {
      m_nbmLast10.clear ();
      m_nbmLast10.prune (nbmLast10Dir ());
    }
  LOG_INFO ("Ultimi 10 minuti: " << (stopped ? "interrotti" : "finiti"));
  if (!stopped && m_nbmLast10Resume) monitor (true);
}
