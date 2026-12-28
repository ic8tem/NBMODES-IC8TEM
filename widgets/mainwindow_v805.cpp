// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (28/12, voce 805, IZ8ESX: «Lo legge solamente o ci scrive? Quando apro jtdx trovo i qso di nbmodes?»): con la
// casella «Aggiungi anche li' i miei QSO nuovi» (Impostazioni › Registro e LoTW, spenta di serie) ogni QSO fatto in NBMODES si
// aggiunge anche in fondo al log di JTDX, WSJT-X o MSHV scelto con la voce 560. Regole e scrittura in
// logbook/NbmOtherAdifAppend.hpp; qui quando farlo e cosa dire all'operatore.
// Fuori i QSO ricevuti via UDP (voce 789): possono venire proprio dal programma a cui li si scriverebbe, che li ha gia' o li
// sta scrivendo in quel momento. Il giro si chiuderebbe con dei doppioni nel suo log.
#include "mainwindow.h"
#include "Configuration.hpp"
#include "Logger.hpp"
#include "NbmSafeResult.hpp"
#include "logbook/NbmOtherAdifAppend.hpp"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QTimer>
#include <QtConcurrent/QtConcurrentRun>

#include <memory>

struct MainWindow::NbmOtherAdif
{
  QTimer retry;
  bool busy {false};
  bool again {false};    // QSO arrivato mentre si scriveva
  int failures {0};      // di fila
};

namespace
{
  QString const kAlert {QStringLiteral ("adif-append")};
}

QString MainWindow::nbmOtherAdifQueue () const
{
  return m_config.writeable_data_dir ().absoluteFilePath (QStringLiteral ("nbmodes_altro_adif.coda"));
}

// QSO appena registrato: subito nella coda (poche centinaia di byte), poi nel file, in un altro thread
void MainWindow::nbmOtherAdifQso (QByteArray const& adif, QString const& myCall)
{
  auto const target = m_config.nbm_other_adif_append (myCall);
  if (target.isEmpty ()) return;
  QString error;
  if (!nbm::otheradif::enqueue (nbmOtherAdifQueue (), {target, adif}, &error))
    {
      LOG_WARN ("ADIF dell'altro programma: coda non scritta (" << error.toStdString () << "), riga da aggiungere a mano: " << adif.toStdString ());
      return;
    }
  nbmOtherAdifFlush (target);
}

void MainWindow::nbmOtherAdifFlush (QString const& target)
{
  if (target.isEmpty ()) return;
  if (!m_nbmOtherAdif)
    {
      m_nbmOtherAdif = std::make_shared<NbmOtherAdif> ();
      m_nbmOtherAdif->retry.setSingleShot (true);
      connect (&m_nbmOtherAdif->retry, &QTimer::timeout, this, &MainWindow::nbmOtherAdifStart);
    }
  auto& o = *m_nbmOtherAdif;
  if (o.busy) {o.again = true; return;}
  o.busy = true;
  o.again = false;
  o.retry.stop ();
  nbm::otheradif::Job const job {nbmOtherAdifQueue (), target, m_config.adif_log_file_path (),
                                 m_config.writeable_data_dir ().absoluteFilePath (QStringLiteral ("log-copies/altro-programma")),
                                 QDateTime::currentDateTimeUtc ().date ()};
  auto * watcher = new QFutureWatcher<nbm::otheradif::Result> {this};
  connect (watcher, &QFutureWatcherBase::finished, this, [this, watcher, target] {
      using nbm::otheradif::Outcome;
      watcher->deleteLater ();
      nbm::otheradif::Result failed;
      failed.outcome = Outcome::Unwritable;
      auto const r = nbm::safeResult (*watcher, failed, "ADIF dell'altro programma");
      auto& o = *m_nbmOtherAdif;
      o.busy = false;
      auto const file = QDir::toNativeSeparators (target);
      if (!r.copy.isEmpty ()) LOG_INFO ("ADIF dell'altro programma: copia di oggi \"" << QDir::toNativeSeparators (r.copy).toStdString () << "\"");
      if (Outcome::Written == r.outcome || Outcome::Nothing == r.outcome || Outcome::OwnLog == r.outcome)
        {
          if (Outcome::Nothing != r.outcome)
            LOG_INFO ("ADIF dell'altro programma \"" << file.toStdString () << "\": " << r.written << " QSO aggiunti, "
                      << r.already << " c'erano gia'" << (r.error.isEmpty () ? std::string {} : " (" + r.error.toStdString () + ")"));
          o.failures = 0;
          nbmClearAlert (kAlert);
          if (o.again) nbmOtherAdifStart ();
          return;
        }
      ++o.failures;
      LOG_WARN ("ADIF dell'altro programma \"" << file.toStdString () << "\": niente scritto, " << r.left << " QSO in coda ("
                << r.error.toStdString () << ")");
      // un file occupato per un momento non merita un riquadro: si dice alla seconda volta. Il resto subito
      if (Outcome::Unwritable != r.outcome || o.failures > 1)
        nbmShowAlert (kAlert, nbm::alerts::Rank::Info, nbm::alerts::Kind::State, tr ("ADIF of another program"),
                      (Outcome::Damaged == r.outcome ? tr ("%1 does not end with a complete QSO: nothing is written there.")
                       : Outcome::CopyFailed == r.outcome ? tr ("The copy of %1 could not be made: nothing is written there.")
                       : tr ("%1 cannot be written now.")).arg (file)
                      + QLatin1Char (' ') + tr ("Your new QSOs are safe in the NBMODES log: they will be added to that file later."));
      // PC lenti e disco pieno: dopo 1, 5 e poi ogni 15 minuti. Un QSO nuovo riprova subito
      o.retry.start ((o.failures == 1 ? 1 : o.failures == 2 ? 5 : 15) * 60 * 1000);
    });
  watcher->setFuture (QtConcurrent::run ([job] {return nbm::otheradif::flush (job);}));
}

// all'avvio, a ogni OK delle Impostazioni e quando si riprova: solo se c'e' una coda e la casella e' accesa adesso
void MainWindow::nbmOtherAdifStart ()
{
  auto const target = m_config.nbm_other_adif_append (m_config.my_callsign ());
  if (target.isEmpty ())
    {
      if (m_nbmOtherAdif) m_nbmOtherAdif->retry.stop ();
      nbmClearAlert (kAlert);
      return;
    }
  if (QFileInfo::exists (nbmOtherAdifQueue ())) nbmOtherAdifFlush (target);
}

// chiusura: un ultimo tentativo senza aspettarlo qui (main.cpp aspetta i lavori in corso per un tempo massimo). Se non
// riesce, la coda resta sul disco per il prossimo avvio
void MainWindow::nbmOtherAdifClose ()
{
  if (m_nbmOtherAdif) m_nbmOtherAdif->retry.stop ();
  auto const target = m_config.nbm_other_adif_append (m_config.my_callsign ());
  if (target.isEmpty () || !QFileInfo::exists (nbmOtherAdifQueue ())) return;
  nbm::otheradif::Job const job {nbmOtherAdifQueue (), target, m_config.adif_log_file_path (),
                                 m_config.writeable_data_dir ().absoluteFilePath (QStringLiteral ("log-copies/altro-programma")),
                                 QDateTime::currentDateTimeUtc ().date ()};
  QtConcurrent::run ([job] {nbm::otheradif::flush (job);});
}
