// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (19/12, voce 529). IZ8EDJ: «nella GUI JTDX le chiamate selettive CQ NA (esempio) in ft8 non si
// abilitano ed esce popup afferente ad errore per uso del superfox. l'utente segnala che non è in modalità superfox».
// IC8TEM: «però le chiamate selettive ft8/ft4 dobbiamo portarle in tutte le gui».
// La vista JTDX prestava la tendina del Fox (ui->comboBoxCQ) anche fuori dal Fox: la scelta finiva nel blocco SuperFox
// (casella delle Impostazioni accesa di serie) e comunque non arrivava al Tx6. Ora:
//  - la tendina del Fox resta del Fox (pagina Coda Fox, come WSJT-X) e il blocco SuperFox vale solo nel Fox;
//  - il CQ selettivo ha una tendina sua, «nbmCqDirCombo», creata accanto a «Genera messaggi» e «Macro» nella riga dei
//    comandi della scheda QSO (vista normale e MSHV); la vista JTDX la prende in prestito con quei due pulsanti, la
//    compatta la mette nel riquadro Comandi accanto a «Genera messaggi»;
//  - la scelta va nel Tx6 come il CQ corretto a mano (m_CQtype, genCQMsg): «CQ NA IC8TEM JN70». Il Tx6 corretto a mano
//    («CQ POTA ...») sposta la tendina. La scelta non si salva nell'.ini (come prima m_CQtype);
//  - si vede solo in FT8 e FT4 senza Fox, gare e Hound (nbm::cqdir::shown).
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "NbmCqDirected.hpp"
#include "NbmShown.hpp"
#include "Configuration.hpp"
#include <QComboBox>
#include <QSignalBlocker>
#include <QTimer>

QComboBox * MainWindow::nbmCqDirCreate (QWidget * parent)
{
  if (m_nbmCqDirCombo) return m_nbmCqDirCombo;
  auto * cb = new QComboBox {parent};
  cb->setObjectName (QStringLiteral ("nbmCqDirCombo"));
  cb->addItems (nbm::cqdir::choices ());
  cb->setSizeAdjustPolicy (QComboBox::AdjustToContents);
  cb->setSizePolicy (QSizePolicy::Fixed, QSizePolicy::Fixed);
  cb->setMaxVisibleItems (cb->count ());
  cb->setToolTip (tr ("Directed CQ in FT8 and FT4 (CQ DX, CQ NA, CQ POTA...): it goes into Tx6"));
  cb->setAccessibleName (tr ("Directed CQ"));
  connect (cb, QOverload<int>::of (&QComboBox::activated), this, [this] (int) {nbmCqDirChosen ();});
  m_nbmCqDirCombo = cb;
  cb->hide ();          // revisione: nascosta in modo esplicito, nbmCqDirRefresh la mostra solo in FT8/FT4
  nbmCqDirRefresh ();   // voce e visibilita' (il modo puo' essere gia' scelto)
  // prova a vista (solo NBM_TEST_GUI, --test-mode): NBM_TEST_CQDIR=«CQ NA» rifa' il caso di IZ8EDJ nel programma vero.
  // Prima la tendina del Fox scelta fuori dal Fox (il popup SuperFox non deve uscire, la scelta resta), poi il CQ
  // selettivo: nel registro le righe «v529 PROVA» con il Tx6
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_TEST_CQDIR"))
    QTimer::singleShot (4000, this, [this] {
        QString const want = qEnvironmentVariable ("NBM_TEST_CQDIR");
        bool const fox = m_specOp == SpecOp::FOX;
        int const f = ui->comboBoxCQ->findText (want);
        if (f >= 0)
          {
            ui->comboBoxCQ->setCurrentIndex (f);
            on_comboBoxCQ_activated ();
            LOG_INFO ("v529 PROVA: tendina del Fox, SuperFox nelle Impostazioni " << (m_config.superFox () ? "acceso" : "spento")
                      << ", Fox " << (fox ? "si'" : "no") << ": scelto «" << want << "», resta «"
                      << ui->comboBoxCQ->currentText () << "» (blocco SuperFox "
                      << (nbm::cqdir::superFoxBlocks (fox, m_config.superFox ()) ? "si'" : "no") << ")");
            if (!fox) ui->comboBoxCQ->setCurrentIndex (0);
          }
        if (m_nbmCqDirCombo && m_nbmCqDirCombo->findText (want) >= 0)
          {
            m_nbmCqDirCombo->setCurrentIndex (m_nbmCqDirCombo->findText (want));
            nbmCqDirChosen ();
            LOG_INFO ("v529 PROVA: CQ selettivo «" << m_nbmCqDirCombo->currentText () << "» "
                      << (nbm::shown (m_nbmCqDirCombo) ? "visibile" : "NON visibile") << ", modo " << m_mode
                      << ", Tx6 «" << ui->tx6->text () << "»");
          }
      });
  return cb;
}

void MainWindow::nbmCqDirChosen ()
{
  if (!m_nbmCqDirCombo) return;
  m_CQtype = nbm::cqdir::cqType (m_nbmCqDirCombo->currentText ());
  m_nbmCqDirChosen = m_CQtype;
  genCQMsg ();
  nbmCqDirSync ();
  LOG_INFO ("CQ selettivo: " << m_CQtype << ", Tx6 «" << ui->tx6->text () << "»");
}

void MainWindow::nbmCqDirRefresh ()
{
  if (!m_nbmCqDirCombo) return;
  bool const show = nbm::cqdir::shown (m_mode, m_specOp == SpecOp::NONE);
  // revisione avversaria: «CQ POTA» scelto in FT8 restava nel Tx6 passando a JT65/JT9/JT4 (72 bit: diventa testo libero
  // tagliato a 13 caratteri, «CQ POTA IC8TE») o a Hound/Pile-up, dove la tendina non si vede e non si puo' rimettere a
  // «CQ». Dove la tendina sparisce torna il CQ normale; un CQ scritto a mano nel Tx6 resta (come prima)
  if (!show && nbm::cqdir::dropChoice (m_nbmCqDirChosen, m_CQtype))
    {
      LOG_INFO ("CQ selettivo «" << m_CQtype << "» tolto: modo " << m_mode << " senza la tendina, Tx6 col CQ normale");
      m_CQtype = QStringLiteral ("CQ");
      m_nbmCqDirChosen.clear ();
      genCQMsg ();
    }
  nbmCqDirSync ();
  if (m_nbmCqDirCombo->isHidden () == show)
    {
      m_nbmCqDirCombo->setVisible (show);
      nbmFitMainArrangementSoon ();   // revisione: la riga dei comandi cambia larghezza (Fox o gara -> FT8 normale)
    }
}

// la tendina segue il CQ del Tx6 (scelto qui o scritto a mano, anche fuori elenco come «CQ ABC»: si aggiunge in fondo,
// una voce sola alla volta)
void MainWindow::nbmCqDirSync ()
{
  auto * cb = m_nbmCqDirCombo.data ();
  if (!cb) return;
  QString const t = nbm::cqdir::cqType (m_CQtype);
  int const base = nbm::cqdir::choices ().size ();
  QSignalBlocker block {cb};
  for (int i = cb->count () - 1; i >= base; --i)
    if (cb->itemText (i) != t) cb->removeItem (i);
  int idx = cb->findText (t);
  if (idx < 0)
    {
      cb->addItem (t);
      idx = cb->count () - 1;
    }
  if (cb->currentIndex () != idx) cb->setCurrentIndex (idx);
}
