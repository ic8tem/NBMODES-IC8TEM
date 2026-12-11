// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 11): reti neurali nella finestra principale. Decisioni di IC8TEM (5/12 notte):
//  - «Le reti imparano anche IN LOCALE sul PC dell'operatore mentre lavora (rumore, radio, antenna della stazione);
//    il file appreso sta nella cartella dati e si puo' azzerare»: N1, N2 e N6 tengono quello che imparano in
//    Reti-apprese.txt (cartella dati dell'istanza, cioe' della stazione), C15 e il riconoscitore MS a priori nei loro
//    file di prima; Aiuto › «Azzera l'apprendimento delle reti» li cancella tutti e riparte dai pesi di serie;
//  - «tutte le reti insieme al massimo il 5% sui PC vecchi; oltre il limite si spengono da sole (riga nel registro
//    verboso)»: le righe «RETI CPU» del tetto comune (nbm::NetBudget) vanno nel registro, e ogni 5 minuti, insieme
//    alle righe RISORSE, la quota di ogni rete nell'ultimo minuto.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "widgets/NbmNetLearn.hpp"
#include "widgets/NbmFalseDecode.hpp"
#include "widgets/NbmMsPriori.hpp"
#include "widgets/NbmG7.hpp"
#include "widgets/NbmResources.hpp"

#include <QAction>
#include <QFile>
#include <QMessageBox>
#include <QSaveFile>
#include <QSettings>
#include <QTimer>

namespace
{
  QString retiPath (QDir const& dir) {return dir.absoluteFilePath (nbm::NetLearnFile::fileName ());}
}

void MainWindow::nbmNetsSetup ()
{
  auto& budget = nbm::netBudget ();
  budget.setCores (std::max (1, nbm::cpuCount ()));
  budget.setLogSink ([] (QString const& line) {LOG_INFO (line.toStdString ());});

  // quello che le reti hanno imparato nelle sessioni prima; un file rovinato non ferma nulla: le reti senza una riga
  // valida ripartono dai pesi di serie (e il file si riscrive pulito al primo salvataggio)
  QFile f {retiPath (m_config.writeable_data_dir ())};
  QMap<QString, QString> e;
  if (f.open (QIODevice::ReadOnly | QIODevice::Text))
    {
      // un file enorme non e' nostro: si legge solo l'inizio
      e = nbm::NetLearnFile::parse (QString::fromUtf8 (f.read (64 * 1024)));
      f.close ();
    }
  QStringList bad;
  if (e.contains ("N1") && !nbm::n1Calib ().load (e.value ("N1"))) bad << "N1";
  if (e.contains ("N2") && !nbm::n2Calib ().load (e.value ("N2"))) bad << "N2";
  if (e.contains ("N6") && !nbm::n6Neuron ().load (e.value ("N6"))) bad << "N6";
  // N6: i pesi di prima stavano in QSettings (NBM/N6/w); si portano nel file una volta sola
  QSettings old;
  if (!e.contains ("N6") && old.contains ("NBM/N6/w"))
    {
      auto const w = old.value ("NBM/N6/w").toStringList ();
      if (!nbm::n6Neuron ().load (w.join (' '))) bad << "N6 (vecchi pesi)";
      old.remove ("NBM/N6/w");
      m_nbmNetsDirty = true;
    }
  LOG_INFO ("RETI: apprendimento locale da " << QDir::toNativeSeparators (f.fileName ()).toStdString ()
            << (f.exists () ? "" : " (non c'e' ancora)") << "; N1 " << nbm::n1Calib ().outcomes () << " esiti"
            << (nbm::n1Calib ().inUse () ? " (in uso)" : "") << ", N2 " << nbm::n2Calib ().outcomes () << " esiti"
            << (nbm::n2Calib ().inUse () ? " (in uso)" : "") << ", N6 " << nbm::n6Neuron ().outcomes << " esiti; tetto CPU "
            << int (nbm::NetBudget::kLimitPct) << "% di " << std::max (1, nbm::cpuCount ()) << " nuclei"
            << (bad.isEmpty () ? std::string {} : "; righe non valide, ripartono da quelle di serie: " + bad.join (", ").toStdString ()));
  m_nbmNetsSavedState = nbmNetsState ();   // revisione: il primo giro del timer non riscrive un file uguale
  if (!bad.isEmpty ()) m_nbmNetsDirty = true;
  m_nbmNetsReady = true;

  auto * act = new QAction {tr ("Reset what the neural networks have learned…"), this};
  act->setObjectName (QStringLiteral ("nbmActNetsReset"));
  act->setToolTip (tr ("The networks (N1 meteor pings, N2 doubtful FT8/FT4 decodes, N6 wide listening channels, C15 changed "
                       "locators, MS a priori) learn from this station while you operate. This deletes what they learned "
                       "and starts again from the built-in weights"));
  connect (act, &QAction::triggered, this, [this] {
      if (QMessageBox::question (this, tr ("Neural networks"),
                                 tr ("Delete what the neural networks have learned at this station and start again from the "
                                     "built-in weights?")) == QMessageBox::Yes)
        nbmNetsReset ();
    });
  ui->menuHelp->addAction (act);

  // si salva ogni 10 minuti (se c'e' qualcosa di nuovo) e alla chiusura
  auto * t = new QTimer {this};
  t->setInterval (10 * 60 * 1000);
  connect (t, &QTimer::timeout, this, [this] {nbmNetsSave ();});
  t->start ();
}

QString MainWindow::nbmNetsState () const
{
  return QStringLiteral ("%1 %2 %3").arg (nbm::n1Calib ().save (), nbm::n2Calib ().save (), nbm::n6Neuron ().save ());
}

void MainWindow::nbmNetsSave ()
{
  // revisione: senza la lettura all'avvio (prove senza la finestra completa) non si sovrascrive il file con i pesi di serie
  if (!m_nbmNetsReady) return;
  QString const state = nbmNetsState ();
  if (!m_nbmNetsDirty && state == m_nbmNetsSavedState) return;
  QMap<QString, QString> e;
  e.insert ("N1", nbm::n1Calib ().save ());
  e.insert ("N2", nbm::n2Calib ().save ());
  e.insert ("N6", nbm::n6Neuron ().save ());
  // QSaveFile: si scrive un file a parte e lo si sostituisce solo a scrittura finita (un PC che si spegne a meta'
  // non lascia un file rovinato)
  QSaveFile f {retiPath (m_config.writeable_data_dir ())};
  if (f.open (QIODevice::WriteOnly | QIODevice::Text))
    {
      f.write (nbm::NetLearnFile::compose (e).toUtf8 ());
      if (f.commit ())
        {
          m_nbmNetsSavedState = state;
          m_nbmNetsDirty = false;
          LOG_INFO ("RETI: apprendimento salvato (N1 " << nbm::n1Calib ().save ().toStdString () << "; N2 "
                    << nbm::n2Calib ().save ().toStdString () << ", " << nbm::n2Pending () << " righe in attesa di esito; N6 "
                    << nbm::n6Neuron ().save ().toStdString () << ")");
          return;
        }
    }
  LOG_INFO ("RETI: apprendimento NON salvato in " << QDir::toNativeSeparators (f.fileName ()).toStdString ());
}

void MainWindow::nbmNetsReset ()
{
  auto const dir = m_config.writeable_data_dir ();
  nbm::n1Calib ().reset ();
  nbm::n2ResetLearning ();
  nbm::n6Neuron ().reset ();
  QFile::remove (retiPath (dir));
  m_nbmNetsSavedState = nbmNetsState ();
  m_nbmNetsDirty = false;
  m_nbmNetsReady = true;
  if (m_nbmG7) m_nbmG7->resetNeuron ();
  if (m_nbmMsPriori) m_nbmMsPriori->gate ().reset ();
  m_nbmMsPrioriSaved = 0;
  QFile::remove (dir.absoluteFilePath (QStringLiteral ("MS-priori-appreso.txt")));
  LOG_INFO ("RETI: apprendimento azzerato dall'operatore (Reti-apprese.txt, C15-rete-locatori.txt e MS-priori-appreso.txt "
            "cancellati; tutte le reti ripartono dai pesi di serie)");
}

void MainWindow::nbmNetsLogCpu ()
{
  auto& b = nbm::netBudget ();
  QStringList parts;
  for (int k = 0; k < int (nbm::Net::kCount); ++k)
    {
      auto const n = nbm::Net (k);
      parts << QStringLiteral ("%1 %2%%3").arg (nbm::netName (n)).arg (b.sharePct (n), 0, 'f', 3)
               .arg (b.allowed (n) ? QString {} : QStringLiteral (" (spenta)"));
    }
  LOG_INFO ("RETI CPU nell'ultimo minuto: " << parts.join (", ").toStdString () << "; tutte " << QString::number (b.totalPct (), 'f', 3).toStdString ()
            << "% del PC (tetto " << int (nbm::NetBudget::kLimitPct) << "%)");
}
