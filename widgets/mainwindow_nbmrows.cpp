// NBMODES-IC8TEM, voce 478 (17/12, IC8TEM: «poi mettere a scelta dalle opzioni la visualizzazione di bande e modi. se si
// decida di non far comparire bande e modi, deve comunque comparire un menu a tendina per scelta di bande e modi nel
// fascione blu»; «Nascoste sotto 1100 px»):
//   - Una scelta, NBM/Layout/ModeBandRows: «auto» (di serie), «show» o «hide». Di serie le righe Modo e Banda sotto la barra
//     blu si vedono da 1100 px di finestra in su e sotto partono nascoste; se l'operatore sceglie a mano «mostra» o
//     «nascondi» vale la sua scelta a ogni larghezza (nbm::headerfit::rows, provato in test_nbm_header_fit).
//     Si cambia in Vista › «Mostra le righe Modo e Banda» (scelta a mano) e in Impostazioni › Varie (anche «automatico»).
//   - Nascoste, le due righe spariscono dalla finestra (le decodifiche prendono l'altezza) e nella barra blu in alto
//     compaiono le tendine Modo e Banda, con gli stessi modi e le stesse bande delle pillole (quelli spenti in «Pulsanti
//     dei modi e delle bande» restano spenti). Le tendine fanno il clic della pillola: il comando vero resta quello.
//   - Vale per la vista normale, in alto o a colonna (Vista › Bande e modi a destra). Le altre viste non hanno le righe:
//     JTDX, compatta e MSHV hanno le loro tendine e non cambia niente.
//   - Cosa sta nella barra blu e cosa cede con poco spazio: widgets/NbmHeaderFit.hpp.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "widgets/NbmHeaderFit.hpp"
#include "widgets/NbmStrips.hpp"
#include <QAction>
#include <QMenu>
#include <QSettings>
#include <QSignalBlocker>
#include <QTimer>

bool MainWindow::nbmModeBandRowsOn () const
{
  using namespace nbm::headerfit;
  return rows::shown (rows::choiceFrom (m_settings->value ("NBM/Layout/ModeBandRows").toString ()), width ());
}

void MainWindow::nbmModeBandRowsSetup ()
{
  auto * act = new QAction {tr ("Show the Mode and Band rows"), this};
  act->setObjectName (QStringLiteral ("nbmActModeBandRows"));   // voce 412: il fumetto sta in NbmMenuTipTexts.cpp
  act->setCheckable (true);
  act->setChecked (nbmModeBandRowsOn ());
  // un clic e' una scelta a mano: vale a ogni larghezza (per tornare ad «automatico»: Impostazioni › Varie)
  connect (act, &QAction::toggled, this, [this] (bool on) {
      using namespace nbm::headerfit;
      m_settings->setValue ("NBM/Layout/ModeBandRows", rows::textOf (on ? rows::Choice::Show : rows::Choice::Hide));
      LOG_INFO ("Righe Modo e Banda: " << (on ? "mostrate" : "nascoste, tendine nella barra blu") << " (scelta a mano da Vista)");
      nbmApplyModeBandRows ();
    });
  ui->menuView->addAction (act);
  // Impostazioni › Varie cambia la stessa chiave: si rilegge quando la scheda salva
  connect (&m_config, &Configuration::extras_changed, this, [this] {nbmApplyModeBandRows ();});
  // all'avvio a finestra costruita (giro successivo del ciclo degli eventi)
  QTimer::singleShot (0, this, &MainWindow::nbmApplyModeBandRows);
}

// Chiamata all'avvio, a ogni cambio di scelta e a ogni disposizione della finestra (la larghezza decide in «auto»):
// se non cambia niente non fa niente
void MainWindow::nbmApplyModeBandRows ()
{
  auto * bars = qobject_cast<nbm::TopBars *> (m_nbmBars.data ());
  if (!bars) return;
  bool const on = nbmModeBandRowsOn ();
  if (auto * act = findChild<QAction *> (QStringLiteral ("nbmActModeBandRows")))
    if (act->isChecked () != on)
      {
        QSignalBlocker block {act};   // la chiave e' gia' quella: niente giro
        act->setChecked (on);
      }
  if (bars->rowsShown () == on) return;
  LOG_INFO ("Righe Modo e Banda " << (on ? "mostrate" : "nascoste (tendine nella barra blu)") << ", finestra " << width () << " px");
  bars->setRowsShown (on);
  nbmApplyLayout ();   // la colonna a destra (Vista › Bande e modi a destra) sparisce o torna con le righe
  nbmProfRefresh ();   // tendine nella barra blu
  nbmFitMainArrangementSoon ();   // l'altezza liberata va alle decodifiche
}
