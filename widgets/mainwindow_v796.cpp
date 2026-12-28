// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (28/12, voci 796-798, IC8TEM: «crea commit e compila» sulle idee dello studio di Signal DX, K9CJS):
//  796 token di Club Log accanto a e-mail, password e chiave API (NbmLogUpload);
//  797 invio automatico a LoTW con avviso se fallisce, spento di serie (NbmLotwAuto);
//  798 copia completa in un file, per cambiare PC (NbmFullCopy).
#include "mainwindow.h"
#include "Configuration.hpp"
#include "Logger.hpp"
#include "NbmFullCopy.hpp"
#include "NbmKeychain.hpp"
#include "NbmLogBatchUpload.hpp"
#include "NbmLogUpload.hpp"
#include "NbmLotwAuto.hpp"

#include <QAction>
#include <QDate>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QInputDialog>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QTimer>
#include <QtConcurrent/QtConcurrentRun>

namespace
{
  QString dataPath () {return QStandardPaths::writableLocation (QStandardPaths::DataLocation);}

  // si puo' essere in aria: gli avvisi arrivati da soli non bloccano mai la finestra
  void notice (QWidget * parent, QMessageBox::Icon icon, QString const& title, QString const& text)
  {
    auto * box = new QMessageBox {icon, title, text, QMessageBox::Ok, parent};
    box->setAttribute (Qt::WA_DeleteOnClose);
    box->setModal (false);
    box->show ();
  }

  // in --test-mode TQSL vero non parte mai (firmerebbe e manderebbe QSO finti)
  QString tqslProgram (QSettings * s)
  {
    return QStandardPaths::isTestModeEnabled () ? qEnvironmentVariable ("NBM_TEST_TQSL") : nbm::LogBatchUpload::findTqsl (s);
  }
}

// ---- voce 796
void MainWindow::nbmClubLogToken ()
{
  if (QStandardPaths::isTestModeEnabled ()) return;   // mai il portachiavi vero nelle prove
  auto const title = tr ("Club Log token");
  if (!nbm::keychain::available ())
    {
      showStatusMessage (tr ("No system keychain: the Club Log token cannot be kept"));
      return;
    }
  auto const svc = nbm::LogUpload::service (nbm::LogUpload::Service::ClubLog);
  bool const has = !nbm::keychain::load (svc, "api-token").isEmpty ();
  QString text = tr ("Create the token on clublog.org, Settings › API, then paste it here (it starts with cl_). "
                     "It replaces e-mail, password and API key, and it is the same token used for the DXCC status.");
  text += '\n' + (has ? tr ("A token is already saved. Leave the box empty to remove it and go back to e-mail, password and API key.")
                      : tr ("Leave the box empty to use e-mail, password and API key as before."));
  for (;;)
    {
      bool ok = false;
      auto const token = QInputDialog::getText (this, title, text, QLineEdit::Password, QString {}, &ok).trimmed ();
      if (!ok) return;
      if (token.isEmpty ())
        {
          if (has)
            {
              nbm::keychain::remove (svc, "api-token");
              LOG_INFO ("Club Log: token tolto, si torna a e-mail, password e chiave API");
              showStatusMessage (tr ("Club Log token removed"));
            }
          return;
        }
      if (!nbm::uploadpolicy::clubLogTokenLooksRight (token))
        {
          QMessageBox::warning (this, title, tr ("This does not look like a Club Log token: it must start with cl_ and have no spaces."));
          continue;
        }
      bool const stored = nbm::keychain::store (svc, "api-token", token);
      LOG_INFO ("Club Log: token " << (stored ? "salvato" : "NON salvato") << " nel portachiavi");
      showStatusMessage (stored ? tr ("Club Log token saved in the system keychain") : tr ("The Club Log token could not be saved"));
      return;
    }
}

// ---- voce 797
void MainWindow::nbmLotwInstall (QMenu * menu)
{
  m_nbmLotwAuto = new nbm::LotwAuto {QDir {dataPath ()}.absoluteFilePath ("lotw-in-coda.adi"), this};
  connect (m_nbmLotwAuto.data (), &nbm::LotwAuto::result, this, [this] (bool ok, QString d) {
      if (ok) showStatusMessage (d); else showStatusWarning (d);
    });
  connect (m_nbmLotwAuto.data (), &nbm::LotwAuto::failed, this, [this] (QString d) {
      showStatusWarning (tr ("LoTW: upload failed"));
      notice (this, QMessageBox::Warning, tr ("LoTW"), tr ("The automatic upload to LoTW failed.") + "\n\n" + d);
    });
  // mai durante TX o decodifica: TQSL aspetta un momento libero
  m_nbmLotwAuto->setBusyCheck ([this] {return nbmRigBusy () || m_tx_when_ready || decoderBusy ();});
  auto * lotw = new QAction {tr ("Send the QSOs to LoTW by itself (TQSL)"), this};
  lotw->setObjectName (QStringLiteral ("nbmActUploadLotw"));
  lotw->setCheckable (true);
  lotw->setChecked (m_settings->value ("NBM/Upload/Lotw", false).toBool ());
  connect (lotw, &QAction::toggled, this, [this, lotw] (bool on) {
      if (on && !QStandardPaths::isTestModeEnabled ())
        {
          QString tqsl, location, error;
          if (!nbm::LogBatchUpload::askTqsl (m_settings, this, true, &tqsl, &location, &error))
            {
              QSignalBlocker const quiet {lotw};
              lotw->setChecked (false);
              m_settings->setValue ("NBM/Upload/Lotw", false);
              showStatusWarning (tr ("LoTW: %1").arg (error));
              nbmLotwSetup ();
              return;
            }
        }
      if (on) m_settings->setValue ("NBM/Upload/TqslCall", m_config.my_callsign ());
      m_settings->setValue ("NBM/Upload/Lotw", on);
      LOG_INFO ("OPZIONE invio automatico a LoTW: " << (on ? "acceso" : "spento"));
      nbmLotwSetup ();
    });
  menu->addAction (lotw);
  nbmLotwSetup ();
}

// la posizione di TQSL e' di un nominativo solo: con un altro (profili leggeri, /P) i QSO non si firmano con questa. Se la posizione
// cambia (Impostazioni, invio a mano) il nominativo e' quello di adesso
void MainWindow::nbmLotwSetup ()
{
  if (!m_nbmLotwAuto) return;
  auto const location = m_settings->value ("NBM/Upload/TqslLocation").toString ();
  if (m_settings->value ("NBM/Upload/TqslCallLocation").toString () != location)
    {
      m_settings->setValue ("NBM/Upload/TqslCallLocation", location);
      m_settings->setValue ("NBM/Upload/TqslCall", m_config.my_callsign ());
    }
  m_nbmLotwAuto->setup (m_settings->value ("NBM/Upload/Lotw", false).toBool (), tqslProgram (m_settings), location,
                        m_settings->value ("NBM/Upload/TqslCall").toString ());
}

void MainWindow::nbmLotwSubmit (QString const& adif, QString const& call)
{
  if (!m_nbmLotwAuto) return;
  // l'invio a mano puo' aver scelto un'altra posizione
  if (m_settings->value ("NBM/Upload/TqslCallLocation").toString () != m_settings->value ("NBM/Upload/TqslLocation").toString ()) nbmLotwSetup ();
  m_nbmLotwAuto->submit (adif, call.trimmed ().isEmpty () ? m_config.my_callsign () : call);
}

// ---- voce 798
void MainWindow::nbmFullCopyInstall ()
{
  auto * make = new QAction {tr ("Full copy in one file…"), this};
  make->setObjectName (QStringLiteral ("nbmActFullCopy"));
  connect (make, &QAction::triggered, this, &MainWindow::nbmFullCopyCreate);
  auto * back = new QAction {tr ("Put back a full copy…"), this};
  back->setObjectName (QStringLiteral ("nbmActFullCopyRestore"));
  connect (back, &QAction::triggered, this, &MainWindow::nbmFullCopyRestore);

  auto& last = nbm::fullcopy::lastResult ();
  if (!last.asked) return;
  auto const r = last;
  last = {};
  QTimer::singleShot (4000, this, [this, r] {
      if (!r.restored)
        {
          notice (this, QMessageBox::Warning, tr ("Full copy"), tr ("The full copy was not put back: %1.\n\nSettings and log are the ones of before.").arg (r.error));
          return;
        }
      QString text = tr ("Settings, log and lists of the full copy are back (%1 files).\n\nBefore transmitting check radio, ports and sound card in the "
                         "Settings: on another PC they may have other names. Passwords, keys and tokens are not in the copy: enter them again.").arg (r.files);
      if (r.qsosKept) text += "\n\n" + tr ("%1 QSOs that were only on this PC were kept in the log.").arg (r.qsosKept);
      if (!r.keptIn.isEmpty ()) text += "\n\n" + tr ("The files of before are in %1").arg (QDir::toNativeSeparators (r.keptIn));
      notice (this, QMessageBox::Information, tr ("Full copy"), text);
    });
}

void MainWindow::nbmFullCopyCreate ()
{
  auto file = QFileDialog::getSaveFileName (this, tr ("Full copy in one file"),
                                            QDir {QStandardPaths::writableLocation (QStandardPaths::DocumentsLocation)}
                                              .absoluteFilePath ("NBMODES-copy-" + QDate::currentDate ().toString ("yyyyMMdd") + ".zip"),
                                            tr ("Full copy (*.zip)"));
  if (file.isEmpty ()) return;
  if (!file.endsWith (QLatin1String (".zip"), Qt::CaseInsensitive)) file += QStringLiteral (".zip");
  writeSettings ();   // molti valori della finestra si scrivono solo alla chiusura
  m_settings->sync ();
  nbm::fullcopy::Source from;
  from.dataDir = QDir::fromNativeSeparators (dataPath ());
  from.ini = m_settings->fileName ();
  from.home = QDir::homePath ();
  // i log scelti fuori dalla cartella dei dati, di tutti i profili
  for (auto const& k : m_settings->allKeys ())
    {
      if (!k.endsWith (QLatin1String ("AdifLogFile"))) continue;
      auto const v = m_settings->value (k).toString ().trimmed ();
      if (v.isEmpty ()) continue;
      QFileInfo const log {QDir {from.dataDir}.absoluteFilePath (v)};
      bool const inside = log.absolutePath () == from.dataDir && nbm::fullcopy::isCopied (log.fileName ());
      if (!inside && log.exists () && !from.customLogs.contains (log.absoluteFilePath ())) from.customLogs << log.absoluteFilePath ();
    }
  auto * make = findChild<QAction *> (QStringLiteral ("nbmActFullCopy"));
  if (make) make->setEnabled (false);
  showStatusMessage (tr ("Writing the full copy…"));
  auto * watcher = new QFutureWatcher<QString> {this};
  connect (watcher, &QFutureWatcher<QString>::finished, this, [this, watcher, make, file, from] {
      auto const error = watcher->result ();
      watcher->deleteLater ();
      if (make) make->setEnabled (true);
      if (!error.isEmpty ())
        {
          LOG_ERROR ("Copia completa: non riuscita, " << error.toStdString ());
          notice (this, QMessageBox::Warning, tr ("Full copy"), tr ("The full copy was not made: %1.").arg (error));
          return;
        }
      LOG_INFO ("Copia completa scritta, " << QFileInfo {file}.size () << " byte");
      QString text = tr ("Full copy ready:\n%1\n\nOn the other PC install NBMODES, then File › Put back a full copy.\n\nIt holds personal data "
                         "(callsign, locator, contacts, log, settings): do not share it. Passwords, keys and tokens are not inside.").arg (QDir::toNativeSeparators (file));
      if (!nbm::fullcopy::waitingQueues (from.dataDir).isEmpty ())
        text += "\n\n" + tr ("Some QSOs are still waiting to be sent to the online logs: they stay on this PC, let it send them before you leave it.");
      notice (this, QMessageBox::Information, tr ("Full copy"), text);
    });
  watcher->setFuture (QtConcurrent::run ([file, from] {
      QString error;
      return nbm::fullcopy::create (file, from, &error) ? QString {} : error;
    }));
}

void MainWindow::nbmFullCopyRestore ()
{
  auto const title = tr ("Put back a full copy");
  auto const pending = nbm::fullcopy::pendingPath (dataPath ());
  if (QFileInfo::exists (pending)
      && QMessageBox::Yes == QMessageBox::question (this, title, tr ("A full copy is already waiting for the next start. Forget it and keep the current settings and log?")))
    {
      if (!nbm::fullcopy::forget (dataPath ()))
        QMessageBox::warning (this, title, tr ("The waiting copy cannot be removed: %1").arg (QDir::toNativeSeparators (pending)));
      return;
    }
  auto const file = QFileDialog::getOpenFileName (this, title, QStandardPaths::writableLocation (QStandardPaths::DocumentsLocation), tr ("Full copy (*.zip)"));
  if (file.isEmpty ()) return;
  showStatusMessage (tr ("Checking the full copy…"));
  auto * watcher = new QFutureWatcher<nbm::fullcopy::Contents> {this};
  connect (watcher, &QFutureWatcher<nbm::fullcopy::Contents>::finished, this, [this, watcher, file, title] {
      auto const c = watcher->result ();
      watcher->deleteLater ();
      if (!c.ok) {QMessageBox::warning (this, title, tr ("This file cannot be used: %1.").arg (c.error)); return;}
      QMessageBox ask {QMessageBox::Question, title,
                       tr ("Put back the full copy of %1 (%2 files)?\n\nSettings and lists of this PC are replaced. The QSOs that are only in the log of this PC "
                           "are kept, and the files of before go into a folder of their own.\n\nNBMODES closes now: open it again and you will find everything.")
                         .arg (locale ().toString (c.created.toLocalTime (), QLocale::ShortFormat)).arg (c.files.size ()),
                       QMessageBox::Cancel, this};
      auto * go = ask.addButton (tr ("Close NBMODES and put it back"), QMessageBox::AcceptRole);
      ask.setDefaultButton (QMessageBox::Cancel);
      ask.exec ();
      if (ask.clickedButton () != go) return;
      if (!nbm::fullcopy::request (file, dataPath ()))
        {
          QMessageBox::warning (this, title, tr ("The copy cannot be written in the data folder: nothing was changed."));
          return;
        }
      LOG_INFO ("Copia completa da rimettere al prossimo avvio");
      QTimer::singleShot (0, this, [this] {close ();});   // la strada di sempre, con le sue domande
    });
  watcher->setFuture (QtConcurrent::run ([file] {return nbm::fullcopy::read (file);}));
}
