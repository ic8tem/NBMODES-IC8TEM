// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (19/12, voce 524, IC8TEM: «multi answer potrebbe anche non vedersi, metti tickbox e menu per farlo
// sparire e riapparire»; foto della vista compatta in FT8: la scheda sotto i comandi Tx occupa spazio anche a chi non usa
// la MA). La scheda Multi Answer si nasconde e torna da:
//  - Vista › Scheda Multi Answer (spuntabile, anche nel menu ☰ di tutte le viste);
//  - la casella «Mostra» nella testata della scheda (compatta: scheda Multi Answer; normale, MSHV e JTDX: «Code e liste»);
//  - la pillola verde «MA accesa» nella barra in alto, che c'e' solo con la Multi Answer accesa e la scheda nascosta.
// Le tre restano allineate e la scelta va nell'.ini (NBM/Layout/MaCard, di serie visibile). Nascondere la scheda non
// spegne la Multi Answer: lavora come prima, e la pillola dice che e' accesa. Le regole di quando si vede cosa sono in
// widgets/NbmMaCardShow.hpp (provate in test_nbm_ma_card_show); lo spazio lo ridistribuisce mainwindow_nbmlayout.cpp.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "Configuration.hpp"
#include "NbmMaCardShow.hpp"
#include "NbmStrips.hpp"
#include <QAction>
#include <QBoxLayout>
#include <QCheckBox>
#include <QMenu>
#include <QSignalBlocker>
#include <QToolButton>

// voce di menu (una volta, dopo quelle della Multi Answer): Vista › Scheda Multi Answer, accanto a «Chi mi chiama»
void MainWindow::nbmMaCardSetup ()
{
  if (m_nbmMaCardAct) return;
  m_nbmMaCardShown = m_settings->value (QString::fromLatin1 (nbm::macardshow::settingsKey ()), true).toBool ();
  // la casella di «Code e liste» nasce prima (nbmBuildMockupLayout costruisce la scheda prima delle voci Multi Answer)
  for (auto const& t : m_nbmMaCardTicks)
    if (t && t->isChecked () != m_nbmMaCardShown)
      {
        QSignalBlocker b {t.data ()};
        t->setChecked (m_nbmMaCardShown);
      }
  auto * act = new QAction {tr ("Multi Answer card"), this};
  act->setObjectName (QStringLiteral ("nbmActMaCard"));
  act->setCheckable (true);
  act->setChecked (m_nbmMaCardShown);
  act->setToolTip (tr ("Shows or hides the Multi Answer card in every view. Hiding it does not turn Multi Answer off: "
                       "when it is on, the green «MA on» pill appears at the top"));
  connect (act, &QAction::toggled, this, [this] (bool on) {nbmMaCardSet (on, "dal menu Vista");});
  ui->menuView->addAction (act);   // il posto nell'albero (dopo «Chi mi chiama») lo da mainwindow_nbmmenus.cpp
  m_nbmMaCardAct = act;
  if (!m_nbmMaCardShown) LOG_INFO ("Scheda Multi Answer nascosta (scelta salvata)");
}

// unica strada per cambiare la scelta: allinea menu e caselle, salva, ridispone
void MainWindow::nbmMaCardSet (bool shown, char const * from)
{
  if (m_nbmMaCardAct && m_nbmMaCardAct->isChecked () != shown)
    {
      QSignalBlocker b {m_nbmMaCardAct.data ()};
      m_nbmMaCardAct->setChecked (shown);
    }
  for (auto const& t : m_nbmMaCardTicks)
    if (t && t->isChecked () != shown)
      {
        QSignalBlocker b {t.data ()};
        t->setChecked (shown);
      }
  // voce 740: nella compatta dello schermo piccolo la scheda sta chiusa finche' non la si sceglie: la scelta si salva anche
  // se il valore e' quello di serie
  bool const first = nbmMaCardWanted () != shown;
  if (shown == m_nbmMaCardShown && !first) return;
  m_nbmMaCardShown = shown;
  m_settings->setValue (QString::fromLatin1 (nbm::macardshow::settingsKey ()), shown);
  LOG_INFO ("Scheda Multi Answer " << (shown ? "mostrata " : "nascosta ") << from << " (Multi Answer "
            << (m_nbmMaOn ? "accesa" : "spenta") << ", resta com'era)");
  nbmRefreshMockup ();            // scheda, riquadro Comandi, «Code e liste» e pillola
  nbmFitMainArrangementSoon ();   // lo spazio liberato va alle decodifiche e agli altri pannelli
}

// casella «Mostra» per la testata di una scheda (lists: «Code e liste», che mostra anche Fox e Pile-up Q65)
QCheckBox * MainWindow::nbmMaCardTick (QWidget * parent, bool lists)
{
  auto * t = new QCheckBox {tr ("Show"), parent};
  t->setObjectName (lists ? QStringLiteral ("nbmMaCardTickLists") : QStringLiteral ("nbmMaCardTick"));
  t->setProperty ("nbmLists", lists);
  t->setChecked (m_nbmMaCardShown);
  t->setFocusPolicy (Qt::NoFocus);
  t->setCursor (Qt::PointingHandCursor);
  t->setToolTip (tr ("Untick to hide the Multi Answer card: Multi Answer stays on or off as it is. "
                     "To show the card again: View › Multi Answer card, or the green «MA on» pill at the top"));
  connect (t, &QCheckBox::toggled, this, [this] (bool on) {nbmMaCardSet (on, "dalla casella della scheda");});
  m_nbmMaCardTicks << t;
  return t;
}

// pillola «MA accesa»: nelle viste normale e JTDX nell'angolo della barra dei menu, in compatta e MSHV nella riga dei
// comandi (come il pulsante Fox/Hound della voce 402). Un clic rimette la scheda
void MainWindow::nbmMaCardPlaceBadges (QWidget * header, QWidget * compactBar, QWidget * compactAfter)
{
  auto make = [this] (char const * name, QWidget * parent) {
      auto * b = new QToolButton {parent};
      b->setObjectName (QString::fromLatin1 (name));
      b->setText (tr ("MA on"));
      b->setToolButtonStyle (Qt::ToolButtonTextOnly);
      b->setFocusPolicy (Qt::NoFocus);
      b->setCursor (Qt::PointingHandCursor);
      b->setToolTip (tr ("Multi Answer is on and its card is hidden. Click to show the card again"));
      b->setAccessibleName (tr ("Multi Answer on"));
      // verde con scritta bianca: si legge sui temi chiari e scuri
      b->setStyleSheet (QStringLiteral ("QToolButton {color: #ffffff; background: #139650; border: none; border-radius: 8px;"
                                        " padding: 1px 8px; font-weight: bold;}"
                                        "QToolButton:hover {background: #0f7a41;}"));
      connect (b, &QToolButton::clicked, this, [this] {nbmMaCardSet (true, "dalla pillola MA accesa");});
      b->hide ();
      return b;
    };
  if (header && !m_nbmMaCardHeaderBtn)
    if (auto * l = qobject_cast<QBoxLayout *> (header->layout ()))
      {
        m_nbmMaCardHeaderBtn = make ("nbmMaCardHeader", header);
        auto * const tb = qobject_cast<nbm::TopBars *> (m_nbmBars.data ());
        l->insertWidget (tb ? tb->headerFirstButtonIndex () : 0, m_nbmMaCardHeaderBtn);
      }
  if (compactBar && !m_nbmMaCardBarBtn)
    if (auto * l = qobject_cast<QBoxLayout *> (compactBar->layout ()))
      {
        m_nbmMaCardBarBtn = make ("nbmMaCardCompact", compactBar);
        int const at = compactAfter ? l->indexOf (compactAfter) : -1;
        if (at >= 0) l->insertWidget (at + 1, m_nbmMaCardBarBtn);
        else l->addWidget (m_nbmMaCardBarBtn);
      }
  nbmMaCardSync ();
}

// a ogni giro di nbmRefreshMockup (ogni 2 s e a ogni cambio): pillola e casella di «Code e liste». Tocca i widget solo
// quando cambia qualcosa (PC vecchi)
void MainWindow::nbmMaCardSync ()
{
  bool const fox = m_config.special_op_id () == SpecOp::FOX;
  bool const pileup = m_mode == "Q65" && m_config.special_op_id () == SpecOp::Q65_PILEUP;
  bool const tick = nbm::macardshow::listsTick (fox, pileup);
  for (auto const& t : m_nbmMaCardTicks)
    if (t && t->property ("nbmLists").toBool () && t->isHidden () == tick) t->setVisible (tick);
  // voce 740: menu e casella dicono quello che si vede davvero (scheda chiusa di serie nella compatta dello schermo piccolo)
  bool const wanted = nbmMaCardWanted ();
  if (m_nbmMaCardAct && m_nbmMaCardAct->isChecked () != wanted)
    {
      QSignalBlocker b {m_nbmMaCardAct.data ()};
      m_nbmMaCardAct->setChecked (wanted);
    }
  for (auto const& t : m_nbmMaCardTicks)
    if (t && t->isChecked () != wanted)
      {
        QSignalBlocker b {t.data ()};
        t->setChecked (wanted);
      }
  bool const on = nbm::macardshow::badge (m_nbmMaOn, m_nbmMaCardShown, fox, pileup);
  if (m_nbmMaCardBarBtn && m_nbmMaCardBarBtn->isHidden () == on) m_nbmMaCardBarBtn->setVisible (on);
  if (m_nbmMaCardHeaderBtn && m_nbmMaCardHeaderBtn->isHidden () == on)
    {
      m_nbmMaCardHeaderBtn->setVisible (on);
      // l'angolo della barra dei menu non si ridispone da solo quando cambia il suo contenuto (voce 402): la barra blu
      // rifa' i conti (sottotitolo, profilo, tendine che entrano o no) e rimette gli angoli, come per il pulsante Fox/Hound.
      // Revisione: con la sola ridisposizione della barra dei menu, a 1024 px «☰ Menu» poteva restare stretto
      if (auto * tb = qobject_cast<nbm::TopBars *> (m_nbmBars.data ())) tb->refitHeader ();
    }
}
