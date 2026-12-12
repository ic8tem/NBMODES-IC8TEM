// NBMODES-IC8TEM, sottoprofili per nominativo (12/12, IC8TEM: «crea dei sottoprofili che si caricano nella GUI per piu'
// nominativi diversi che non perdano le decodifiche fatte», «bozzetto A va bene», «tutte» le viste, «solo nominativo e
// impostazioni», «gli ultimi 4 periodi»).
//   - Un sottoprofilo e' una configurazione di WSJT-X (Profili › Clona…): ognuna ha il suo nominativo e le sue impostazioni.
//   - Vista normale: linguette sotto le fasce Modo e Banda, con il numero di righe di ogni profilo. «+» apre il menu Profili.
//   - Viste JTDX e compatta: tendina nella riga di stato.
//   - Cambiare configurazione ricostruisce la finestra principale e le due finestre delle decodifiche si svuotano: prima
//     di cambiare e alla chiusura della finestra gli ultimi 4 periodi di Attivita' di banda e Frequenza RX vanno in
//     memoria (solo nel processo, niente disco) e la finestra nuova li rimette.
//   - La barra c'e' solo se i profili sono almeno due.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "MultiSettings.hpp"
#include "Logger.hpp"
#include "widgets/NbmStrips.hpp"
#include "widgets/NbmProfileMemory.hpp"
#include "widgets/displaytext.h"
#include <QButtonGroup>
#include <QComboBox>
#include <QCursor>
#include <QHBoxLayout>
#include <QLabel>
#include <QMap>
#include <QPushButton>
#include <QScrollBar>
#include <QStatusBar>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QTimer>

namespace
{
  struct PaneMemory
  {
    QTextDocumentFragment fragment;
    int lines {0};
  };

  struct ProfMemory
  {
    PaneMemory band;
    PaneMemory rx;
  };

  QMap<QString, ProfMemory>& memory ()
  {
    static QMap<QString, ProfMemory> m;   // vive finche' vive il programma, non su disco
    return m;
  }

  PaneMemory keep (DisplayText * pane)
  {
    PaneMemory r;
    auto * doc = pane->document ();
    QStringList blocks;
    for (auto b = doc->begin (); b.isValid (); b = b.next ()) blocks << b.text ();
    r.lines = blocks.size ();
    auto const first = nbm::prof::firstKept (blocks);
    if (first >= blocks.size ()) return r;
    QTextCursor c {doc->findBlockByNumber (first)};
    c.movePosition (QTextCursor::End, QTextCursor::KeepAnchor);
    r.fragment = c.selection ();
    r.lines = blocks.size () - first;
    return r;
  }

  void restore (DisplayText * pane, PaneMemory const& m)
  {
    if (m.fragment.isEmpty ()) return;
    // all'inizio, non in fondo: le righe arrivate nei primi secondi restano dopo quelle vecchie
    QTextCursor c {pane->document ()};
    c.movePosition (QTextCursor::Start);
    c.insertFragment (m.fragment);
    pane->verticalScrollBar ()->setValue (pane->verticalScrollBar ()->maximum ());
  }
}

void MainWindow::nbmProfSave ()
{
  if (m_nbmProfName.isEmpty () || !ui->decodedTextBrowser || !ui->decodedTextBrowser2) return;
  auto& m = memory ()[m_nbmProfName];
  m.band = keep (ui->decodedTextBrowser);
  m.rx = keep (ui->decodedTextBrowser2);
}

void MainWindow::nbmProfRestore ()
{
  auto const it = memory ().constFind (m_nbmProfName);
  if (it == memory ().constEnd ()) return;
  restore (ui->decodedTextBrowser, it->band);
  restore (ui->decodedTextBrowser2, it->rx);
  LOG_INFO ("PROFILO " << m_nbmProfName.toStdString () << ": rimesse " << it->band.lines << " righe di Attivita' di banda e "
            << it->rx.lines << " di Frequenza RX (ultimi " << nbm::prof::kKeepPeriods << " periodi)");
}

void MainWindow::nbmProfSwitch (QString const& name)
{
  if (name.isEmpty () || name == m_nbmProfName) return;
  if (m_transmitting)
    {
      showStatusMessage (tr ("Stop transmitting before changing profile"));
      nbmProfRebuild ();
      return;
    }
  nbmProfSave ();
  LOG_INFO ("PROFILO: cambio da " << m_nbmProfName.toStdString () << " a " << name.toStdString ());
  m_multi_settings->select_configuration (name);
}

void MainWindow::nbmProfRefresh ()
{
  bool const several = m_multi_settings && m_multi_settings->configuration_names ().size () > 1;
  bool const small = nbmProfSmallView ();
  if (m_nbmProfRow) m_nbmProfRow->setVisible (several && !small);
  if (m_nbmProfCombo) m_nbmProfCombo->setVisible (several && small);
}

void MainWindow::nbmProfRebuild ()
{
  if (!m_multi_settings) return;
  auto const names = m_multi_settings->configuration_names ();
  auto const lines = [this] (QString const& n) {
      if (n == m_nbmProfName)
        return ui->decodedTextBrowser->document ()->blockCount ();
      auto const it = memory ().constFind (n);
      return it == memory ().constEnd () ? 0 : it->band.lines;
    };
  if (m_nbmProfRow)
    {
      auto * l = qobject_cast<QHBoxLayout *> (m_nbmProfRow->layout ());
      while (l->count ())
        {
          auto * item = l->takeAt (0);
          if (auto * w = item->widget ()) w->deleteLater ();
          delete item;
        }
      auto * lab = new QLabel {tr ("Profiles"), m_nbmProfRow};
      lab->setObjectName (QStringLiteral ("nbmStripLabel"));
      l->addWidget (lab);
      auto * group = new QButtonGroup {m_nbmProfRow};
      for (auto const& n : names)
        {
          auto * b = new QPushButton {QString {"%1  %2"}.arg (n).arg (lines (n)), m_nbmProfRow};
          b->setCheckable (true);
          b->setChecked (n == m_nbmProfName);
          b->setFocusPolicy (Qt::NoFocus);
          b->setToolTip (n == m_nbmProfName ? tr ("Current profile")
                         : tr ("Switch to this profile: its last decodes come back and the others are kept"));
          group->addButton (b);
          connect (b, &QPushButton::clicked, this, [this, n] {nbmProfSwitch (n);});
          l->addWidget (b);
        }
      auto * plus = new QPushButton {QStringLiteral ("+"), m_nbmProfRow};
      plus->setFocusPolicy (Qt::NoFocus);
      plus->setToolTip (tr ("New profile: Profiles menu, Clone…"));
      connect (plus, &QPushButton::clicked, this, [this] {ui->menuConfig->popup (QCursor::pos ());});
      l->addWidget (plus);
      l->addStretch (1);
    }
  if (m_nbmProfCombo)
    {
      QSignalBlocker b {m_nbmProfCombo.data ()};
      m_nbmProfCombo->clear ();
      for (auto const& n : names) m_nbmProfCombo->addItem (QString {"%1 (%2)"}.arg (n).arg (lines (n)), n);
      m_nbmProfCombo->setCurrentIndex (qMax (0, names.indexOf (m_nbmProfName)));
    }
  nbmProfRefresh ();
}

void MainWindow::nbmProfSetup ()
{
  if (!m_multi_settings || m_nbmProfRow || m_nbmProfCombo) return;
  m_nbmProfName = m_multi_settings->configuration_name ();
  // dopo 2,5 s: la radio e la banda si assestano prima (un cambio di banda svuota le finestre, e deve poterlo fare)
  QTimer::singleShot (2500, this, &MainWindow::nbmProfRestore);

  if (auto * bars = qobject_cast<nbm::TopBars *> (m_nbmBars.data ()))
    {
      m_nbmProfRow = new QWidget {bars};
      m_nbmProfRow->setObjectName (QStringLiteral ("nbmProfileRow"));
      m_nbmProfRow->setAttribute (Qt::WA_StyledBackground);
      auto * l = new QHBoxLayout {m_nbmProfRow};
      l->setContentsMargins (20, 5, 20, 5);
      l->setSpacing (6);
      bars->addExtraRow (m_nbmProfRow);
    }
  m_nbmProfCombo = new QComboBox {this};
  m_nbmProfCombo->setToolTip (tr ("Profile (callsign and settings); the last decodes of each profile are kept"));
  m_nbmProfCombo->setFocusPolicy (Qt::NoFocus);
  connect (m_nbmProfCombo.data (), QOverload<int>::of (&QComboBox::activated), this, [this] (int i) {
      nbmProfSwitch (m_nbmProfCombo->itemData (i).toString ());
    });
  statusBar ()->addPermanentWidget (m_nbmProfCombo);

  connect (m_multi_settings, &MultiSettings::configurationNameChanged, this, [this] {nbmProfRebuild ();});
  auto * t = new QTimer {this};   // i numeri di righe si aggiornano ogni 15 s, a barra visibile
  connect (t, &QTimer::timeout, this, [this] {
      if ((m_nbmProfRow && m_nbmProfRow->isVisible ()) || (m_nbmProfCombo && m_nbmProfCombo->isVisible ()))
        nbmProfRebuild ();
    });
  t->start (15000);
  nbmProfRebuild ();
}
