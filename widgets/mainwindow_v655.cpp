// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voci 655-658, chieste da Felipe CE3SX e approvate da IC8TEM: «tutto deve essere visibile in tutte
// le gui»): «Pulisci DX» (655), Tx1 saltato (658).
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QAction>
#include <QSettings>
#include <QSignalBlocker>
#include <QTimer>

#include "Configuration.hpp"
#include "Logger.hpp"
#include "widgets/NbmBoxClear.hpp"
#include "widgets/NbmTx1Choice.hpp"

// ---- voce 655: «Pulisci DX» in ogni vista ----

// Felipe CE3SX: «Clear dx ? Only with esc keyboard? Need a button for that please». C'era solo nella vista JTDX.
// IC8TEM-Claude (24/12, voce 767, IC8TEM: «in tutte le gui serve un pulsante di cancella il call dalla casella preposta», foto di
// DK5EW): stava sopra il locatore e dove il posto mancava diceva «× DX» o «×»: sembrava del locatore, e chi l'aveva davanti non
// l'ha riconosciuto. Lo stesso pulsante ora e' la «×» dentro la casella del nominativo, uguale in ogni vista. Nella JTDX resta
// anche «Pulisci DX» fra i comandi, come in JTDX
void MainWindow::nbmBuildDxClear ()
{
  auto * clear = new nbm::BoxClear {ui->dxCallEntry};
  clear->setObjectName (QStringLiteral ("nbmClearDx"));
  clear->setAccessibleName (tr ("Clear DX"));
  clear->setToolTip (tr ("Clear DX") + QStringLiteral (" (F4)\n") + tr ("Empty DX callsign and grid and the reports: the QSO starts over"));
  connect (clear, &QAbstractButton::clicked, this, [this] {nbmClearDx ("la x della casella");});
}

// stesso effetto da ogni vista, da F4 e dal clic destro su «Nominativo DX»: via nominativo, locatore (anche scritto da solo:
// clearDX lo lasciava) e rapporti. Un messaggio gia' in aria finisce, non si taglia a meta'
void MainWindow::nbmClearDx (char const * where)
{
  auto const dx = ui->dxCallEntry->text ().trimmed ();
  m_nbmDxClearedInTx = m_transmitting;
  LOG_INFO ("Pulisci DX (" << where << "): " << (dx.isEmpty () ? std::string {"nominativo gia' vuoto"} : dx.toStdString ())
            << (m_nbmDxClearedInTx ? ", il messaggio in aria finisce" : ""));
  // slot della Multi Answer al lavoro: i loro QSO non passano dal campo del DX, Abilita TX resta com'e'
  if (nbmMaReleaseDx (dx)) m_QSOProgress = CALLING;
  clearDX ();
  ui->dxGridEntry->clear ();
  // voce 767: un Tx5 tenuto dall'operatore resta, ma non se chiama la stazione appena tolta
  if (!dx.isEmpty () && nbm::box::callsStation (ui->tx5->currentText (), dx)) ui->tx5->setCurrentText (QString {});
}

// ---- voce 658: Tx1 saltato resta saltato (come «SkipTx1» di JTDX) ----

nbm::tx1::Facts MainWindow::nbmTx1Facts () const
{
  nbm::tx1::Facts f;
  f.wanted = m_tx1_enabled_preference;
  f.required = SpecOp::HOUND == m_specOp || elide_tx1_not_allowed ();
  if (m_mode == "FT8" || m_mode == "FT4" || m_mode == "MSK144" || m_mode == "Q65")
    {
      f.contestReport = SpecOp::NA_VHF == m_specOp || SpecOp::FIELD_DAY == m_specOp || SpecOp::RTTY == m_specOp
        || SpecOp::WW_DIGI == m_specOp || SpecOp::ARRL_DIGI == m_specOp || SpecOp::Q65_PILEUP == m_specOp;
      f.contestLocator = SpecOp::EU_VHF == m_specOp;
    }
  return f;
}

// unico punto che accende e spegne Tx1. Solo la voce «Chiama con il locatore (Tx1)» lo accende per un attimo (un solo QSO)
void MainWindow::nbmApplyTx1 ()
{
  m_nbmTx1Mode = m_mode;
  m_nbmTx1SpecOp = int (m_specOp);
  auto const f = nbmTx1Facts ();
  bool const on = nbm::tx1::used (f);
  if (ui->tx1->isEnabled () != on) ui->tx1->setEnabled (on);
  if (ui->txb1->isEnabled () == f.contestReport) ui->txb1->setEnabled (!f.contestReport);
  m_skipTx1 = !on;   // il decoder FT8 cerca chi mi risponde sulla mia frequenza dopo il mio primo messaggio: Tx1 o Tx2
  nbm::tx1::show (ui->txb1, ui->tx1, !on, tr ("skipped"));
  if (auto * a = findChild<QAction *> (QStringLiteral ("nbmActSkipTx1")))
    {
      QSignalBlocker k {a};
      a->setChecked (!m_tx1_enabled_preference);
    }
  nbmUpdateTx1Tip ();
}

// la scelta dell'operatore cambia solo qui: doppio clic su Tx1, «SkipTx1» della vista JTDX, ☰ › Automatismi
void MainWindow::nbmSetTx1Wanted (bool wanted, char const * where)
{
  auto const f = nbmTx1Facts ();
  if (!nbm::tx1::canChoose (f))
    {
      // eccezioni: la scelta salvata resta quella di prima e torna a valere dopo
      showStatusRefusal (f.contestReport ? tr ("Not available in this contest mode: QSOs start with the report.")
                         : f.contestLocator ? tr ("Not available in EU VHF contest mode: QSOs start with Tx1.")
                         : SpecOp::HOUND == m_specOp ? tr ("Not available in Fox/Hound mode: the double-click decides the messages.")
                         : tr ("Tx1 is required with your callsign (compound or nonstandard): it cannot be skipped."));
      nbmApplyTx1 ();
      return;
    }
  if (m_tx1_enabled_preference != wanted)
    {
      m_tx1_enabled_preference = wanted;
      m_settings->setValue ("Common/tx1State", wanted);   // subito, non solo alla chiusura
      LOG_INFO ("Tx1 " << (wanted ? "di nuovo usato" : "saltato: si parte dal rapporto (Tx2)") << ", scelto da: " << where);
    }
  nbmApplyTx1 ();
  if (!wanted)
    {
      // se il prossimo messaggio era il Tx1 si passa al Tx2, anche per chi aspetta nella Multi Answer
      if (ui->txrb1->isChecked ()) QTimer::singleShot (0, this, [this] {selectTxNextMessage (2);});
      nbmMaSkipTx1 ();
    }
  showStatusMessage (wanted ? tr ("Now: QSOs start with Tx1 (locator).") : tr ("Now: QSOs start with the report (Tx2)."));
}

void MainWindow::toggle_tx1_enabled_preference ()
{
  nbmSetTx1Wanted (!m_tx1_enabled_preference, "doppio clic su Tx1");
}

// ☰ › Automatismi: la stessa scelta raggiungibile in ogni vista
QAction * MainWindow::nbmSkipTx1Action ()
{
  if (auto * a = findChild<QAction *> (QStringLiteral ("nbmActSkipTx1"))) return a;
  auto * a = new QAction {tr ("Skip Tx1: QSOs start with the report"), this};
  a->setObjectName (QStringLiteral ("nbmActSkipTx1"));
  a->setCheckable (true);
  a->setChecked (!m_tx1_enabled_preference);
  a->setToolTip (tr ("Start the QSO from Tx 2, without Tx 1 (the same as a double click on Tx 1)"));
  connect (a, &QAction::triggered, this, [this] (bool skip) {nbmSetTx1Wanted (!skip, "menu");});
  return a;
}
