// IC8TEM-Claude (9/12, voce 99, IC8TEM: «il bottone wait and pounce va inserito ovunque, così come il bottone
// locatori e dx. poi questi bottoni vanno anche inseriti nel menu a tendina»).
// Wait and Pounce di WSJT-X 3.3 si accendeva solo col clic destro su «Abilita TX». Qui diventa un'azione
// (nbmActWaitPounce) con la spunta = la variabile pounce di WSJT-X: pulsante «W&P» in ogni vista (normale,
// compatta G19, MSHV, JTDX), voce nel menu ☰ e in Accessori › FT8/FT4. Il clic fa esattamente quello che faceva il
// clic destro (nbmWaitPounceClick, chiamata anche dal clic destro). La finestra «Locatori e DXCC» ha la sua azione
// (nbmActGridWindow) con i pulsanti delle viste e la voce nel ☰.
// Prova a programma avviato: NBM_TEST_GUI + NBM_WP_CHECK=<file.txt> passa le quattro viste e scrive OK/ERRORE.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "NbmWaitPounce.hpp"
#include "Decoder/decodedtext.h"
#include "AutoRespondPeriod.hpp"
#include "NbmHunt.hpp"
#include <QActionGroup>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QSignalBlocker>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QSettings>
#include <QStatusBar>
#include <QContextMenuEvent>
#include <QDateTime>
#include <QStandardPaths>
#include <QFile>
#include <QMouseEvent>
#include <QPointer>
#include <QMenu>
#include <QTextStream>
#include <QTimer>
#include <QToolButton>
#include <QToolTip>
#include <functional>
#include <memory>

extern bool pounce;
extern qint32 g_iptt;
void nbmCallArmTestShiftMs (qint64 ms);   // mainwindow_nbmcallarm.cpp, solo prove

namespace
{
  // pulsanti W&P e voci-specchio: elenchi in memoria, cosi' il controllo ogni 400 ms non cerca nella finestra
  QList<QPointer<QToolButton>> s_wpButtons;
  QList<QPointer<QAction>> s_mirrors;
  QPointer<QAction> s_wpAction;
  char const * const stayKey = "NBM/WpStayArmed";
}

// ---- voce 859: W&P che resta armato (regola in nbm::wp::StayArmed) ----
QString MainWindow::nbmWpStayPlace () const
{
  return m_mode + QLatin1Char ('|') + nominalRxBand () + QLatin1Char ('|') + QString::number (double (m_TRperiod));
}

void MainWindow::nbmWpStayArm ()
{
  cancelAutomaticCQSelection ();
  m_autoRespondScores.reset ();
  pounce = true;
  check_button_color ();
  cancelBestSPForCQSelection ();
  cancelWaitRetry (true);
  cancelWaitRetry (false);
}

void MainWindow::nbmWpStayEnd (char const * why)
{
  if (!m_nbmWpStay.on) return;
  LOG_INFO ("W&P: non resta piu' armato (" << why << ")");
  m_nbmWpStay.end ();
}

bool MainWindow::nbmWpStaySkips (QString const& message) const
{
  return m_nbmWpStay.on && message.contains (QStringLiteral (" CQ "));
}

void MainWindow::nbmWpStayTick ()
{
  if (!m_nbmWpStay.on) return;
  using Step = nbm::wp::StayArmed::Step;
  bool const can = nbm::wp::ClickOutcome::Arm == nbm::wp::clickOutcome (pounce, autoRespondPolicy () == AutoRespondPolicy::None
                                                                        , m_auto, m_config.Wait_features_enabled (), SpecOp::FOX == m_specOp)
    && nbm::wp::respondAvailable (ui->respondComboBox, ui->actionSWL_Mode->isChecked ())
    && m_monitoring && !m_tune && !m_nbmMaOn && !m_nbmHuntOn && !nbmSwrTxBlocked () && !m_nbmFaultTxHeld;
  int const calls = m_nbmWpStay.calls;
  switch (m_nbmWpStay.tick (pounce, m_auto, m_transmitting || g_iptt == 1, can, nbmWpStayPlace ()
                            , nbm::CallArm::maxCycles (m_config.watchdog (), m_TRperiod)))
    {
    case Step::None: break;
    case Step::Rearm:
      LOG_INFO ("W&P: resta armato, aspetto un altro CQ (" << calls << " chiamate senza QSO)");
      nbmWpStayArm ();
      break;
    case Step::Ended:
      LOG_INFO ("W&P: non resta piu' armato (TX o attesa chiuse, oppure cambiati modo, banda o periodo)");
      break;
    case Step::LimitReached:
      LOG_INFO ("W&P: " << calls << " chiamate senza QSO, il tempo del watchdog: spento");
      statusBar ()->showMessage (tr ("Wait and Pounce off: %1 calls without a QSO").arg (calls), 8000);
      break;
    }
}

QAction * MainWindow::nbmWpStayAction ()
{
  if (auto * a = findChild<QAction *> (QStringLiteral ("nbmActWpStay"))) return a;
  auto * a = new QAction {tr ("Wait and Pounce stays armed after each station"), this};
  a->setObjectName (QStringLiteral ("nbmActWpStay"));
  a->setCheckable (true);
  a->setChecked (m_settings->value (stayKey, false).toBool ());
  a->setToolTip (tr ("After a QSO, or a station that does not answer or works another one, W&P waits for the next CQ. "
                     "Stations already worked on the band are skipped. It stops when the calls without a QSO fill the Tx watchdog time. Transmits."));
  connect (a, &QAction::toggled, this, [this] (bool on) {
      m_settings->setValue (stayKey, on);
      // a W&P gia' in attesa vale subito
      if (!on) nbmWpStayEnd ("casella spenta");
      else if (pounce && !m_auto) m_nbmWpStay.arm (nbmWpStayPlace ());
    });
  return a;
}

void MainWindow::nbmWaitPounceClick ()
{
  // stesso codice del clic destro su Abilita TX (WSJT-X 3.3, mousePressEvent); la decisione e' in
  // nbm::wp::clickOutcome (voce 101, provata da test_nbm_wp_collaudo)
  if (m_nbmWpStay.on)   // voce 859: il pulsante e' acceso anche mentre chiama: il clic lo spegne, la TX in corso resta
    {
      nbmWpStayEnd ("spento dal pulsante");
      cancelAutomaticCQSelection ();
      check_button_color ();
      nbmWaitPounceSync ();
      return;
    }
  auto const outcome = nbm::wp::clickOutcome (pounce, autoRespondPolicy () == AutoRespondPolicy::None, m_auto,
                                              m_config.Wait_features_enabled (), SpecOp::FOX == m_specOp);
  if (outcome == nbm::wp::ClickOutcome::NeedCqMode)
    {
      auto const message = tr ("Wait & Pounce requires a CQ response mode.\n"
                               "Change CQ: None to another option.");
      if (ui->respondComboBox->isVisible ())
        {
          ui->respondComboBox->setFocus (Qt::OtherFocusReason);
          QTimer::singleShot (100, this, [this, message] {
              QToolTip::showText (ui->respondComboBox->mapToGlobal (ui->respondComboBox->rect ().bottomLeft ()),
                                  message, ui->respondComboBox, QRect {}, 5000);
            });
        }
      else
        {
          // voce 101: nelle viste compatta, MSHV e JTDX la tendina non si vede: avviso sul pulsante W&P e nella barra,
          // con la strada del menu
          auto const where = message + QLatin1Char ('\n') + tr ("Choose it in ☰ › Automation › Answer to CQ (CQ:).");
          QPointer<QWidget> at = ui->autoButton;
          for (auto const& b : s_wpButtons)
            if (b && b->isVisible ()) {at = b.data (); break;}
          nbmRefuse (QString {where}.replace (QLatin1Char ('\n'), QLatin1Char (' ')), 8000);
          QTimer::singleShot (100, this, [at, where] {
              if (at) QToolTip::showText (at->mapToGlobal (QPoint {0, at->height ()}), where, at, QRect {}, 5000);
            });
        }
    }
  else
    {
      if (outcome == nbm::wp::ClickOutcome::TxBusy)
        {
          // voce 101: prima il clic non faceva niente, senza dire perche'
          LOG_INFO ("Wait and Pounce non acceso: Abilita TX e' acceso");
          auto const message = tr ("Wait & Pounce: turn Enable Tx off first.");
          nbmRefuse (message, 5000);
          QToolTip::showText (ui->autoButton->mapToGlobal (QPoint {0, ui->autoButton->height ()}), message,
                              ui->autoButton, QRect {}, 5000);
        }
      if (outcome == nbm::wp::ClickOutcome::Arm)
        {
          nbmWpStayArm ();
          if (m_settings->value (stayKey, false).toBool ()) m_nbmWpStay.arm (nbmWpStayPlace ());
        }
      else
        {
          cancelAutomaticCQSelection ();
          check_button_color ();
        }
      ui->autoButton->clearFocus ();
    }
  nbmWaitPounceSync ();
}

void MainWindow::nbmWaitPounceSync ()
{
  QAction * a = s_wpAction.data ();
  if (!a) return;
  bool const enabled = m_config.Wait_features_enabled () && SpecOp::FOX != m_specOp;
  QList<QToolButton *> buttons;
  s_wpButtons.removeAll (nullptr);   // quelli della vista JTDX spariscono uscendo dalla vista
  for (auto const& b : s_wpButtons) buttons << b.data ();
  nbm::wp::sync (a, buttons, pounce || m_nbmWpStay.on, nbm::wp::modeHasWaitPounce (m_mode), enabled);
  // voce 101: il sottomenu «CQ:» c'e' quando c'e' la tendina per il modo (anche se la vista nasconde la sua scheda)
  // IC8TEM-Claude (30/12, voce 834): menu e voce si cercano una volta. Ogni 400 ms si scorrevano due volte tutti gli
  // oggetti della finestra (migliaia); se spariscono, il puntatore si azzera e si cercano di nuovo
  static QPointer<QMenu> cq;
  static QPointer<QAction> all;
  if (!cq) cq = findChild<QMenu *> (QStringLiteral ("nbmMenuCqResponse"));
  if (!all) all = findChild<QAction *> (QStringLiteral ("nbmActWpAnswerAll"));
  if (cq)
    {
      bool const want = nbm::wp::selfShown (ui->respondComboBox) && nbm::wp::modeHasWaitPounce (m_mode);
      if (cq->menuAction ()->isVisible () != want) cq->menuAction ()->setVisible (want);
    }
  for (auto const& m : s_mirrors)
    if (m)
      if (auto * b = qobject_cast<QCheckBox *> (m->parent ()); b && b->isChecked () != m->isChecked ())
        {
          QSignalBlocker k {m.data ()};
          m->setChecked (b->isChecked ());
        }
  // voce 133: la spunta «rispondi a tutti» segue l'impostazione (cambiata anche dalla finestra ⚙ di Caccia W&P+)
  if (all && all->isChecked () != m_nbmHunt.answerAllCallers)
    {
      QSignalBlocker k {all.data ()};
      all->setChecked (m_nbmHunt.answerAllCallers);
    }
  auto const tip = enabled
                 ? tr ("Wait and Pounce: arm, and the station chosen by «CQ:» among those calling CQ is called "
                       "(in WSJT-X: right click on Enable Tx)")
                 : tr ("Wait and Pounce: turn on «Enable Wait features» in Settings › General to use it");
  if (a->toolTip () != tip) a->setToolTip (tip);
}

QAction * MainWindow::nbmWaitPounceAction ()
{
  if (s_wpAction) return s_wpAction.data ();
  auto * a = new QAction {tr ("Wait and Pounce"), this};
  s_wpAction = a;
  a->setObjectName (QStringLiteral ("nbmActWaitPounce"));
  a->setIconText (tr ("W&&P"));
  a->setCheckable (true);
  connect (a, &QAction::triggered, this, [this] {
      LOG_INFO ("Wait and Pounce dal pulsante/menu (voce 99): prima " << (pounce ? "acceso" : "spento"));
      nbmWaitPounceClick ();
    });
  // pounce cambia in molti punti di WSJT-X (timeout, QSO finito, testo DX scritto a mano): si rilegge ogni 400 ms
  auto * t = new QTimer {a};
  connect (t, &QTimer::timeout, this, [this] {nbmWpStayTick (); nbmWaitPounceSync ();});
  t->start (400);
  return a;
}

// IC8TEM-Claude (10/12, voce 133, IC8TEM: «se il wait and pounce fa cq, poi le risposte arrivano da stazioni gia' a log
// o su stessa banda o altre bande: serve rispondere a tutti: mi metti tickbox»). Risposta al mio CQ: l'ultima mia TX era
// un CQ (m_bCallingCQ, messo a ogni inizio TX) e la riga e' diretta a me con locatore o rapporto.
bool MainWindow::nbmAnswerAllCaller (DecodedText const& d) const
{
  if (!m_nbmHunt.answerAllCallers || !m_bCallingCQ) return false;
  return nbm::wp::exemptFromWorkedFilters (m_nbmHunt.answerAllCallers,
                                           isDirectAutoRespondCandidate (d, m_config.my_callsign ()));
}

void MainWindow::nbmAnswerAllSet (bool on)
{
  if (m_nbmHunt.answerAllCallers == on) return;
  m_nbmHunt.answerAllCallers = on;
  m_nbmHunt.save (m_settings);
  if (m_nbmHuntDlg)
    if (auto * b = m_nbmHuntDlg->findChild<QCheckBox *> (QStringLiteral ("nbmHuntAnswerAll")); b && b->isChecked () != on)
      {
        QSignalBlocker k {b};
        b->setChecked (on);
      }
  LOG_INFO ("W&P rispondi a tutti al mio CQ (anche gia' a log): " << (on ? "acceso" : "spento"));
  nbmHuntUpdate ();
  nbmWaitPounceSync ();
}

QAction * MainWindow::nbmAnswerAllAction ()
{
  if (auto * a = findChild<QAction *> (QStringLiteral ("nbmActWpAnswerAll"))) return a;
  auto * a = new QAction {tr ("When I call CQ, answer everyone (also already in the log, on this or other bands)"), this};
  a->setObjectName (QStringLiteral ("nbmActWpAnswerAll"));
  a->setCheckable (true);
  a->setChecked (m_nbmHunt.answerAllCallers);
  a->setToolTip (tr ("Replies to my CQ are answered even from stations already in the log, on this band or on other bands "
                     "(the hide/ignore worked-before filters do not drop them). Hunting the CQs of others does not change. "
                     "Same option as in the Hunt W&P+ options (⚙)."));
  connect (a, &QAction::toggled, this, [this] (bool on) {nbmAnswerAllSet (on);});
  return a;
}

QAction * MainWindow::nbmGridAction ()
{
  if (auto * a = findChild<QAction *> (QStringLiteral ("nbmActGridWindow"))) return a;
  auto * a = new QAction {tr ("Locators and DXCC…"), this};
  a->setObjectName (QStringLiteral ("nbmActGridWindow"));
  a->setToolTip (tr ("Locators and DXCC window: worked and confirmed grids and countries on the map"));
  connect (a, &QAction::triggered, this, [this] {nbmGridWindow ();});
  return a;
}

QToolButton * MainWindow::nbmWaitPounceButton (QWidget * parent, QString const& name)
{
  auto * b = nbm::wp::makeButton (nbmWaitPounceAction (), parent, name);
  s_wpButtons << b;
  // acceso = verde come la spia di Caccia W&P+; si vede anche nei temi scuri
  // IC8TEM-Claude (19/12, voce 530, IT9SVJ: «restringere i bottoni»): niente margine verticale e minimo 15 px (Qt aggiunge
  // 3 px ai QToolButton dopo il minimo): 20 px con MS Shell Dlg (erano 26-28)
  b->setStyleSheet (QStringLiteral ("QToolButton {padding: 0px 8px; min-height: 15px; font-weight: 600;}"
                                    " QToolButton:checked {background: #7CFC9A; color: #000; border: 1px solid #2E8B57;"
                                    " border-radius: 4px;}"));
  QTimer::singleShot (0, this, [this] {nbmWaitPounceSync ();});
  return b;
}

QToolButton * MainWindow::nbmGridButton (QWidget * parent, QString const& name, QString const& text)
{
  auto * b = nbm::wp::makeButton (nbmGridAction (), parent, name);
  if (!text.isEmpty ()) b->setText (text);   // testo corto (l'azione resta quella)
  b->setStyleSheet (QStringLiteral ("QToolButton {padding: 0px 8px; min-height: 15px;}"));   // voce 530, come W&P
  return b;
}

void MainWindow::nbmWaitPounceSetup ()
{
  auto * wp = nbmWaitPounceAction ();
  auto * grid = nbmGridAction ();
  // barra dei menu (vista normale e JTDX): Accessori › FT8/FT4, accanto a Multi Answer e alle liste W&P;
  // Locatori e DXCC c'e' gia' in Accessori › Finestre (stessa azione)
  if (m_nbmFt8Menu && !m_nbmFt8Menu->actions ().contains (wp)) m_nbmFt8Menu->addAction (wp);
  // voce 101 (collaudo): la tendina «CQ:» (chi chiamare fra quelli che fanno CQ: serve a W&P) sta nella scheda a destra
  // della vista normale, nascosta nelle viste compatta, MSHV e JTDX. Ora anche come sottomenu esclusivo legato alla
  // tendina, accanto a Wait and Pounce (☰ › In aria e Accessori › FT8/FT4). Visibile quando lo e' la tendina per il modo.
  if (auto * combo = ui->respondComboBox; combo && !findChild<QMenu *> (QStringLiteral ("nbmMenuCqResponse")))
    {
      auto * sub = new QMenu {tr ("Answer to CQ (CQ:)"), this};
      sub->setObjectName (QStringLiteral ("nbmMenuCqResponse"));
      sub->setToolTip (combo->toolTip ());
      auto * grp = new QActionGroup {sub};
      auto rebuild = [sub, grp, combo] {
          for (auto * a : sub->actions ()) {grp->removeAction (a); sub->removeAction (a); a->deleteLater ();}
          for (int i = 0; i < combo->count (); ++i)
            {
              auto * a = sub->addAction (combo->itemText (i));
              a->setCheckable (true);
              a->setChecked (combo->currentIndex () == i);
              a->setEnabled (combo->isEnabled ());
              a->setToolTip (combo->itemData (i, Qt::ToolTipRole).toString ());   // voce 412
              grp->addAction (a);
              QObject::connect (a, &QAction::triggered, combo, [combo, i] {if (combo->currentIndex () != i) combo->setCurrentIndex (i);});
            }
        };
      rebuild ();
      connect (sub, &QMenu::aboutToShow, combo, rebuild);   // testi e voci secondo il modo, ogni volta che si apre
      connect (combo, QOverload<int>::of (&QComboBox::currentIndexChanged), sub, [sub] (int i) {
          auto const acts = sub->actions ();
          if (i >= 0 && i < acts.size ()) {QSignalBlocker k {acts[i]}; acts[i]->setChecked (true);}
        });
      if (m_nbmFt8Menu) m_nbmFt8Menu->addMenu (sub);
    }
  if (auto * stay = nbmWpStayAction (); m_nbmFt8Menu && !m_nbmFt8Menu->actions ().contains (stay)) m_nbmFt8Menu->addAction (stay);   // voce 859
  // voce 133: «rispondi a tutti» (spunta della finestra ⚙ di Caccia W&P+) anche in Accessori › FT8/FT4 e nel ☰
  if (auto * all = nbmAnswerAllAction (); m_nbmFt8Menu && !m_nbmFt8Menu->actions ().contains (all)) m_nbmFt8Menu->addAction (all);
  if (m_nbmWinMenu && !m_nbmWinMenu->actions ().contains (grid)) m_nbmWinMenu->addAction (grid);
  // voce 99, verifica del menu: impostazioni che stavano solo nella scheda a destra della vista normale (nascosta nelle
  // viste compatta, MSHV e JTDX) diventano anche voci con spunta. La voce comanda la casella (stessa strada: impostazione,
  // registro, file del decoder), la casella aggiorna la voce. Il riordino le mette in Decodifica e Strumenti.
  auto mirror = [this] (char const * box, char const * name, QString const& text) {
      auto * b = findChild<QCheckBox *> (QLatin1String {box});
      if (!b) {LOG_INFO ("Voce 99: casella " << box << " non trovata, voce di menu non creata"); return;}
      auto * a = new QAction {text, b};   // figlia della casella: la ritrova nbmWaitPounceSync
      a->setObjectName (QLatin1String {name});
      s_mirrors << a;
      a->setCheckable (true);
      a->setChecked (b->isChecked ());
      a->setToolTip (b->toolTip ());
      connect (a, &QAction::toggled, b, [b] (bool on) {if (b->isChecked () != on) b->setChecked (on);});
      connect (b, &QCheckBox::toggled, a, [a] (bool on) {QSignalBlocker k {a}; a->setChecked (on);});
    };
  mirror ("nbmNb2Box", "nbmActNb2", tr ("NB2 with and without (FT8, FT4, Q65)"));
  mirror ("nbmDriftBox", "nbmActDriftRecovery", tr ("Drift recovery (from 144 MHz)"));
  mirror ("nbmApHistoryBox", "nbmActApHistory", tr ("AP history"));
  mirror ("nbmFiltersOnBox", "nbmActFiltersOn", tr ("Filters on"));
  mirror ("nbmWorkedByGroupBox", "nbmActWorkedByGroup", tr ("Worked = whole band group (HF / VHF-up)"));
  // drift massimo: sottomenu esclusivo legato alla tendina della scheda
  if (auto * combo = findChild<QComboBox *> (QStringLiteral ("nbmDriftMax")))
    {
      auto * sub = new QMenu {tr ("Largest drift searched"), this};
      sub->setObjectName (QStringLiteral ("nbmMenuDriftMax"));
      auto * grp = new QActionGroup {sub};
      for (int i = 0; i < combo->count (); ++i)
        {
          auto * a = sub->addAction (combo->itemText (i));
          a->setCheckable (true);
          a->setChecked (combo->currentIndex () == i);
          grp->addAction (a);
          connect (a, &QAction::triggered, combo, [combo, i] {if (combo->currentIndex () != i) combo->setCurrentIndex (i);});
        }
      connect (combo, QOverload<int>::of (&QComboBox::currentIndexChanged), sub, [sub] (int i) {
          auto const acts = sub->actions ();
          if (i >= 0 && i < acts.size ()) {QSignalBlocker k {acts[i]}; acts[i]->setChecked (true);}
        });
      connect (sub, &QMenu::aboutToShow, combo, [sub, combo] {
          for (auto * a : sub->actions ()) a->setEnabled (combo->isEnabled ());
        });
    }
  // modi MS di MSHV (MSKMS, FSK441, JTMS, ISCAT, JT6M) ed EME: prima solo pillole e tendina della fascia; ora anche in
  // Decodifica › Modo, subito dopo MSK144 (stesse azioni delle pillole)
  {
    auto const acts = ui->menuMode->actions ();
    int const at = acts.indexOf (ui->actionMSK144);
    QAction * before = at >= 0 && at + 1 < acts.size () ? acts[at + 1] : nullptr;
    for (auto const* m : {"MSKMS", "FSK441", "JTMS", "ISCAT", "JT6M"})
      if (auto * p = m_nbmMsPills.value (QString::fromLatin1 (m)); p && !acts.contains (p)) ui->menuMode->insertAction (before, p);
    if (m_nbmEmeAct && !acts.contains (m_nbmEmeAct))
      {
        int const ei = acts.indexOf (ui->actionEcho);   // subito dopo Eco
        ui->menuMode->insertAction (ei >= 0 && ei + 1 < acts.size () ? acts[ei + 1] : nullptr, m_nbmEmeAct);
      }
  }
  // durata di Accorda: la tendina accanto al pulsante (stesse voci) anche in Strumenti › Potenza TX e ROS
  if (auto * arrow = findChild<QToolButton *> (QStringLiteral ("nbmTuneMenu")); arrow && arrow->menu ())
    {
      arrow->menu ()->setTitle (tr ("Tune duration"));
      arrow->menu ()->setObjectName (QStringLiteral ("nbmMenuTuneDuration"));
    }
  nbmWaitPounceSync ();
  nbmWaitPounceTestHook ();
}

// prova a programma avviato (solo NBM_TEST_GUI): per ogni vista, almeno un pulsante W&P e uno Locatori visibili
// davvero (tutti i genitori visibili, dentro la finestra); menu ☰ con le due voci; spunta uguale su azione,
// pulsanti e menu dopo un clic; poi tutto spento come prima
void MainWindow::nbmWaitPounceTestHook ()
{
  // voce 133: prova a vista della spunta «rispondi a tutti» (solo --test-mode e NBM_TEST_GUI). A 8 s apre la finestra ⚙
  // di Caccia W&P+ (foto NBM_WP133_PNG), guarda la voce nel menu Accessori › FT8/FT4 e nel ☰ (foto del ☰ in
  // NBM_WP133_PNG-menu.png), accende e spegne dal menu e controlla finestra, impostazione e decisione su una risposta
  // finta al mio CQ. Niente TX: m_bCallingCQ si mette solo per la prova e si rimette com'era. Esito in NBM_WP133.
  if (QStandardPaths::isTestModeEnabled () && qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_WP133"))
    QTimer::singleShot (8000, this, [this] {
        QStringList out;
        int errors = 0;
        auto put = [&out, &errors] (bool ok, QString const& what) {
            out << QString {"%1 %2"}.arg (ok ? "OK    " : "ERRORE", what);
            if (!ok) ++errors;
          };
        auto const png = qEnvironmentVariable ("NBM_WP133_PNG");
        auto * all = nbmAnswerAllAction ();
        bool const was = m_nbmHunt.answerAllCallers;
        put (!was, QString {"spenta di serie (impostazione %1)"}.arg (was));
        put (m_nbmFt8Menu && m_nbmFt8Menu->actions ().contains (all), "voce in Accessori › FT8/FT4");
        QMenu * burger = nullptr;
        burger = findChild<QMenu *> (QStringLiteral ("nbmMenuAutomation"));   // voce 400: in ☰ › Automatismi
        if (burger)
          {
            Q_EMIT burger->aboutToShow ();
            put (burger->actions ().contains (all), "voce nel menu ☰ › Automatismi");
            if (!png.isEmpty ()) {burger->adjustSize (); burger->grab ().save (png + QStringLiteral ("-menu.png"));}
          }
        else put (false, "menu ☰ › Automatismi non trovato");
        if (auto * gear = findChild<QPushButton *> (QStringLiteral ("nbmHuntGear"))) gear->click ();
        QCheckBox * box = m_nbmHuntDlg ? m_nbmHuntDlg->findChild<QCheckBox *> (QStringLiteral ("nbmHuntAnswerAll")) : nullptr;
        put (box, QString {"spunta nella finestra ⚙ di Caccia W&P+: «%1»"}.arg (box ? box->text () : QString {}));
        all->trigger ();   // acceso dal menu
        put (m_nbmHunt.answerAllCallers && box && box->isChecked ()
             && m_settings->value ("NBM/Hunt/AnswerAllCallers").toBool (), "acceso dal menu: finestra e impostazione seguono");
        QApplication::processEvents ();
        if (m_nbmHuntDlg && !png.isEmpty ()) m_nbmHuntDlg->grab ().save (png);
        {
          QScopedValueRollback<bool> cq {m_bCallingCQ, true};
          auto const me = m_config.my_callsign ();
          DecodedText const reply {QStringLiteral ("120015 -12  0.2 1234 ~  %1 DL1ABC JO62").arg (me)};
          DecodedText const rr73 {QStringLiteral ("120015 -12  0.2 1234 ~  %1 DL1ABC RR73").arg (me)};
          DecodedText const other {QStringLiteral ("120015 -12  0.2 1234 ~  CQ DL1ABC JO62")};
          put (me.isEmpty () || nbmAnswerAllCaller (reply), QString {"acceso: risposta «%1 DL1ABC JO62» al mio CQ esente dai filtri gia' a log"}.arg (me));
          put (!nbmAnswerAllCaller (rr73), "acceso: RR73 non e' una risposta al CQ");
          put (!nbmAnswerAllCaller (other), "acceso: il CQ di un altro non cambia");
          {
            QScopedValueRollback<bool> nocq {m_bCallingCQ, false};
            put (!nbmAnswerAllCaller (reply), "acceso ma ultima TX non CQ: non esente");
          }
          if (box) box->setChecked (false); else nbmAnswerAllSet (false);   // spento dalla finestra
          put (!m_nbmHunt.answerAllCallers && !all->isChecked () && !nbmAnswerAllCaller (reply),
               "spento dalla finestra: voce di menu e decisione seguono (come prima)");
        }
        nbmAnswerAllSet (was);
        if (m_nbmHuntDlg) m_nbmHuntDlg->close ();
        out << QString {"esito: %1"}.arg (errors ? QString {"%1 ERRORI"}.arg (errors) : QStringLiteral ("tutto OK"));
        QFile f {qEnvironmentVariable ("NBM_WP133")};
        if (f.open (QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
          {
            QTextStream ts {&f};
            ts.setCodec ("UTF-8");
            for (auto const& l : out) ts << l << '\n';
          }
        LOG_INFO ("Prova voce 133 (rispondi a tutti) scritta: " << errors << " errori");
      });
  // voce 101 (collaudo): W&P con un WAV vero (NBM_TEST_WAVSTART, mainwindow_nbmlayout.cpp). Solo --test-mode con
  // NBM_TEST_NO_TX: a 8 s «CQ:» = Primo e W&P acceso dal pulsante; poi si guarda ogni secondo, per 120 s, se W&P ha
  // scelto un CQ del WAV (DX nella casella, Abilita TX acceso; W&P resta acceso fino a fine QSO, come in WSJT-X).
  // Esito in NBM_WP_WAV, foto NBM_WP_WAV_PNG.
  if (QStandardPaths::isTestModeEnabled () && qEnvironmentVariableIsSet ("NBM_TEST_NO_TX")
      && qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_WP_WAV"))
    QTimer::singleShot (8000, this, [this] {
        auto const file = qEnvironmentVariable ("NBM_WP_WAV");
        auto const png = qEnvironmentVariable ("NBM_WP_WAV_PNG");
        auto out = std::make_shared<QStringList> ();
        int const first = ui->respondComboBox->findData (static_cast<int> (AutoRespondPolicy::First));
        if (first >= 0) ui->respondComboBox->setCurrentIndex (first);
        ui->dxCallEntry->clear ();
        nbmWaitPounceAction ()->trigger ();
        *out << QString {"%1 W&P acceso dal pulsante con CQ: «%2», modo %3: pounce=%4"}
                .arg (pounce ? "OK    " : "ERRORE", ui->respondComboBox->currentText (), m_mode).arg (pounce);
        if (!png.isEmpty ()) grab ().save (png + QStringLiteral ("-armato.png"));
        auto * poll = new QTimer {this};
        auto ticks = std::make_shared<int> (0);
        connect (poll, &QTimer::timeout, this, [this, poll, ticks, out, file, png] {
            ++*ticks;
            bool const chose = !m_hisCall.isEmpty ();
            if (!chose && *ticks < 120) return;
            poll->stop ();
            poll->deleteLater ();
            *out << QString {"%1 dopo %2 s: DX scelto «%3», Abilita TX %4, W&P %5, Tx%6 «%7»"}
                    .arg (chose && m_auto ? "OK    " : "ERRORE").arg (*ticks).arg (m_hisCall).arg (m_auto)
                    .arg (pounce ? "ancora acceso" : "spento").arg (m_ntx).arg (ui->tx1->text ());
            if (!png.isEmpty ()) grab ().save (png + QStringLiteral ("-scelto.png"));
            if (m_auto) auto_tx_mode (false);
            if (pounce) nbmWaitPounceAction ()->trigger ();
            QFile f {file};
            if (f.open (QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
              {
                QTextStream ts {&f};
                ts.setCodec ("UTF-8");
                for (auto const& l : *out) ts << l << '\n';
              }
            LOG_INFO ("Prova voce 101 (W&P con WAV) scritta in " << file);
          });
        poll->start (1000);
      });
  if (!qEnvironmentVariableIsSet ("NBM_TEST_GUI") || !qEnvironmentVariableIsSet ("NBM_WP_CHECK")) return;
  auto const file = qEnvironmentVariable ("NBM_WP_CHECK");
  auto lines = std::make_shared<QStringList> ();
  auto errors = std::make_shared<int> (0);
  auto put = [lines, errors] (bool ok, QString const& what) {
      *lines << QString {"%1 %2"}.arg (ok ? "OK    " : "ERRORE", what);
      if (!ok) ++*errors;
    };
  auto shown = [this] (QToolButton * b) {
      if (!b || !b->isVisible ()) return false;
      QRect const r {b->mapTo (this, QPoint {}), b->size ()};
      return rect ().contains (r.center ()) && b->width () > 8 && b->height () > 8;
    };
  QStringList const views {"normal", "compact", "mshv", "jtdx"};
  auto step = std::make_shared<std::function<void (int)>> ();
  auto finish = std::make_shared<std::function<void ()>> ();
  // in catena: la vista dopo parte quando la prova della precedente e' finita (il cambio di vista blocca per secondi)
  *step = [this, views, put, shown, step, finish] (int i) {
        if (i >= views.size ()) {(*finish) (); return;}
        auto const v = views[i];
        auto * view = findChild<QAction *> (QStringLiteral ("nbmActView") + v.left (1).toUpper () + v.mid (1));
        if (view && !view->isChecked ()) view->trigger ();
        QTimer::singleShot (2500, this, [this, i, v, view, put, shown, step] {
            put (!view || view->isChecked (), QString {"vista %1 attiva"}.arg (v));
            int wpOn = 0, gridOn = 0;
            for (auto * b : nbm::wp::linkedButtons (this, nbmWaitPounceAction ())) wpOn += shown (b);
            int gridLegacy = 0;
            for (auto * b : nbm::wp::linkedButtons (this, nbmGridAction ())) gridOn += shown (b);
            // i pulsanti Locatori di prima (scheda a destra della vista normale, fascia compatta/MSHV) valgono uguale
            for (auto * b : findChildren<QAbstractButton *> ())
              if ((b->objectName () == QLatin1String ("nbmCompactGrid") || b->objectName () == QLatin1String ("nbmAsideGrid"))
                  && b->isVisible ())
                ++gridLegacy;
            put (wpOn > 0, QString {"vista %1 (%2x%3, modo %4): pulsanti W&P visibili %5"}
                 .arg (v).arg (width ()).arg (height ()).arg (m_mode).arg (wpOn));
            put (gridOn + gridLegacy > 0, QString {"vista %1: pulsanti Locatori e DXCC visibili %2 (+%3 di prima)"}
                 .arg (v).arg (gridOn).arg (gridLegacy));
            // voce 400: lo stesso ☰ in ogni vista, dal pulsante della fascia (compatta/MSHV) o dalla barra (normale/JTDX)
            auto * root = findChild<QMenu *> (QStringLiteral ("nbmMenuMain"));
            auto * ham = findChild<QToolButton *> (QStringLiteral ("nbmHamburger"));
            bool const fromButton = ham && ham->isVisible () && ham->menu () == root;
            bool const fromBar = menuBar ()->isVisible () && !menuBar ()->actions ().isEmpty ()   // voce 568: dopo ☰ anche le sue voci
                                 && root && menuBar ()->actions ().first () == root->menuAction ();
            put (root && (fromButton || fromBar), QString {"vista %1: ☰ %2"}.arg (v)
                 .arg (fromButton ? "sul pulsante della fascia" : fromBar ? "nella barra in alto" : "NON raggiungibile"));
            if (root)
              {
                Q_EMIT root->aboutToShow ();
                auto * autom = findChild<QMenu *> (QStringLiteral ("nbmMenuAutomation"));
                auto const acts = autom ? autom->actions () : QList<QAction *> {};
                put (autom && root->actions ().value (0) == autom->menuAction () && acts.contains (nbmWaitPounceAction ())
                     && acts.contains (nbmGridAction ()),
                     QString {"vista %1: ☰ › Automatismi per primo, con «Wait and Pounce» e «Locatori e DXCC…» (%2 voci)"}
                     .arg (v).arg (acts.size ()));
                auto * cqm = findChild<QMenu *> (QStringLiteral ("nbmMenuCqResponse"));
                put (cqm && acts.contains (cqm->menuAction ()) && cqm->menuAction ()->isVisible (),
                     QString {"vista %1: ☰ › Automatismi con «Risposta ai CQ (CQ:)», tendina %2"}.arg (v)
                     .arg (ui->respondComboBox->isVisible () ? "visibile" : "nascosta dalla vista"));
              }
            // tasto destro vero su Abilita TX (pressione + menu contestuale al widget sotto il cursore, che li passa ai
            // genitori come Windows): arma e disarma l'aggancio (voce 90) e non tocca Wait and Pounce
            if (ui->autoButton->isVisible ())
              {
                auto const oldDx = ui->dxCallEntry->text ();
                ui->dxCallEntry->setText (QStringLiteral ("IK0PRV"));
                bool const wp0 = pounce;
                auto rightClick = [this] {
                    QPoint const inWin = ui->autoButton->mapTo (this, ui->autoButton->rect ().center ());
                    QWidget * w = childAt (inWin);
                    if (!w) w = ui->autoButton;
                    QPoint const local = w->mapFrom (this, inWin);
                    QPoint const global = mapToGlobal (inWin);
                    QMouseEvent press {QEvent::MouseButtonPress, local, global, Qt::RightButton, Qt::RightButton, Qt::NoModifier};
                    QApplication::sendEvent (w, &press);
                    QMouseEvent release {QEvent::MouseButtonRelease, local, global, Qt::RightButton, Qt::NoButton, Qt::NoModifier};
                    QApplication::sendEvent (w, &release);
                    QContextMenuEvent menu {QContextMenuEvent::Mouse, local, global};
                    QApplication::sendEvent (w, &menu);
                    return w;
                  };
                auto * w = rightClick ();
                bool const armed = m_nbmCallArm.armed ();
                rightClick ();
                bool const disarmed = !m_nbmCallArm.armed ();
                put (armed && disarmed && pounce == wp0,
                     QString {"vista %1: tasto destro su Abilita TX (sotto il cursore: %2) arma %3 e disarma %4 l'aggancio, W&P invariato %5"}
                     .arg (v, w->objectName ().isEmpty () ? QString::fromLatin1 (w->metaObject ()->className ()) : w->objectName ())
                     .arg (armed).arg (disarmed).arg (pounce == wp0));
                // voce 101 (collaudo): il giro completo dell'aggancio in questa vista. Solo con NBM_TEST_NO_TX: Abilita TX
                // si accende davvero (strada vera), la trasmissione no (blocco in guiUpdate)
                if (QStandardPaths::isTestModeEnabled () && qEnvironmentVariableIsSet ("NBM_TEST_NO_TX"))
                  {
                    auto const shots = qEnvironmentVariable ("NBM_WP_SHOTS");
                    auto shot = [this, shots, v] (char const * what) {
                        if (!shots.isEmpty ()) grab ().save (QString {"%1/aggancio-%2-%3x%4-%5.png"}
                                                             .arg (shots, v).arg (width ()).arg (height ()).arg (QLatin1String {what}));
                      };
                    auto line = [] (QString const& msg) {
                        return DecodedText {QStringLiteral ("%1 -12  0.2 1234 ~  %2")
                                            .arg (QDateTime::currentDateTimeUtc ().toString (QStringLiteral ("hhmmss")), msg)};
                      };
                    if (m_auto) auto_tx_mode (false);
                    ui->dxCallEntry->setText (QStringLiteral ("IK0PRV"));
                    rightClick ();
                    QWidget * badge = findChild<QWidget *> (QStringLiteral ("nbmCallArmBadge"));
                    bool const signShown = (badge && badge->isVisible ()) || m_nbmCallArmLabel.isVisible ();
                    put (m_nbmCallArm.state () == nbm::CallArmState::Waiting && signShown,
                         QString {"vista %1: armato «%2», scritta «In attesa di» visibile %3"}
                         .arg (v, m_nbmCallArm.call ()).arg (signShown));
                    shot ("1-attesa");
                    // un altro nominativo: niente
                    nbmCallArmCollect (line (QStringLiteral ("CQ IZ8ZZZ JN70")));
                    nbmCallArmComplete ();
                    put (m_nbmCallArm.state () == nbm::CallArmState::Waiting && !m_auto,
                         QString {"vista %1: CQ di un altro, resta in attesa (Abilita TX %2)"}.arg (v).arg (m_auto));
                    // lui (la riga passa all'aggancio prima dei filtri, come in readFromStdout)
                    nbmCallArmCollect (line (QStringLiteral ("CQ DX IK0PRV JN61")));
                    nbmCallArmComplete ();
                    int const maxC = nbm::CallArm::maxCycles (m_config.watchdog (), m_TRperiod);
                    put (m_nbmCallArm.state () == nbm::CallArmState::Calling && m_auto && m_ntx == 1
                         && nbm::CallArm::sameCall (m_hisCall, QStringLiteral ("IK0PRV")),
                         QString {"vista %1: IK0PRV decodificato, chiama: DX «%2», Abilita TX %3, Tx%4 «%5»"}
                         .arg (v, m_hisCall).arg (m_auto).arg (m_ntx).arg (ui->tx1->text ()));
                    shot ("2-chiama");
                    // cicli del watchdog senza risposta (orologio dell'aggancio spostato in avanti di un ciclo TX+RX)
                    qint64 const cycle = qint64 (2000.0 * (m_TRperiod > 0 ? m_TRperiod : 15.0));
                    int n = 0;
                    while (m_nbmCallArm.state () == nbm::CallArmState::Calling && m_auto && n < 500)
                      {
                        nbmCallArmTestShiftMs (cycle * ++n);
                        nbmCallArmComplete ();
                      }
                    nbmCallArmTestShiftMs (0);
                    put (n == maxC && m_nbmCallArm.state () == nbm::CallArmState::Waiting && !m_auto,
                         QString {"vista %1: watchdog %2 min, modo %3: TX spenta dopo %4 cicli (attesi %5), di nuovo in attesa %6"}
                         .arg (v).arg (m_config.watchdog ()).arg (m_mode).arg (n).arg (maxC)
                         .arg (m_nbmCallArm.state () == nbm::CallArmState::Waiting));
                    shot ("3-watchdog");
                    // lo rivede: chiama di nuovo; poi Halt TX lo spegne
                    nbmCallArmCollect (line (QStringLiteral ("CQ IK0PRV JN61")));
                    nbmCallArmComplete ();
                    bool const again = m_nbmCallArm.state () == nbm::CallArmState::Calling && m_auto;
                    on_stopTxButton_clicked ();
                    if (m_auto) auto_tx_mode (false);
                    put (again && !m_nbmCallArm.armed (),
                         QString {"vista %1: richiama dopo il watchdog %2, Halt TX disarma %3"}.arg (v).arg (again).arg (!m_nbmCallArm.armed ()));
                    // riarmato, QSO nel log con lui: si spegne
                    ui->dxCallEntry->setText (QStringLiteral ("IK0PRV"));
                    rightClick ();
                    bool const rearmed = m_nbmCallArm.armed ();
                    nbmCallArmQsoLogged (QStringLiteral ("IK0PRV"));
                    put (rearmed && !m_nbmCallArm.armed (),
                         QString {"vista %1: riarmato %2, QSO nel log disarma %3"}.arg (v).arg (rearmed).arg (!m_nbmCallArm.armed ()));
                    shot ("4-spento");
                    if (m_auto) auto_tx_mode (false);
                  }
                ui->dxCallEntry->setText (oldDx);
              }
            else
              put (false, QString {"vista %1: Abilita TX non visibile"}.arg (v));
            (*step) (i + 1);
          });
      };
  QTimer::singleShot (9000, this, [step] {(*step) (0);});
  // spunte: il clic passa dalla logica vera (serve «CQ:» diversa da Nessuna e le funzioni Wait accese: se no
  // resta spento, e anche questo e' uguale ovunque)
  *finish = [this, put, lines, errors, file] {
      auto * a = nbmWaitPounceAction ();
      auto check = [this, a, put] (char const * when) {
          nbmWaitPounceSync ();
          bool same = true;
          for (auto * b : nbm::wp::linkedButtons (this, a)) same = same && b->isChecked () == pounce;
          put (a->isChecked () == pounce && same,
               QString {"spunta %1: pounce=%2 azione=%3, pulsanti uguali=%4"}.arg (when).arg (pounce).arg (a->isChecked ()).arg (same));
        };
      check ("all'inizio");
      // per armare davvero serve «CQ:» diversa da Nessuna (si sceglie la prima, poi si rimette)
      int const cq = ui->respondComboBox->currentIndex ();
      if (ui->respondComboBox->count () > 1 && cq == 0) ui->respondComboBox->setCurrentIndex (1);
      put (true, QString {"funzioni Wait %1, CQ: «%2»"}.arg (a->isEnabled () ? "accese" : "spente (il pulsante e' grigio)", ui->respondComboBox->currentText ()));
      if (a->isEnabled () && a->isVisible ()) a->trigger ();
      check ("dopo un clic");
      if (a->isEnabled () && a->isVisible ()) {a->trigger (); check ("dopo il secondo clic");}
      // voce 101 (collaudo): i casi in cui il clic non accende
      if (a->isEnabled () && a->isVisible ())
        {
          int const none = qMax (0, ui->respondComboBox->findData (static_cast<int> (AutoRespondPolicy::None)));
          ui->respondComboBox->setCurrentIndex (none);
          a->trigger ();
          put (!pounce, QString {"W&P con CQ: «%1»: resta spento %2 (avviso sulla tendina)"}.arg (ui->respondComboBox->currentText ()).arg (!pounce));
          check ("con CQ: Nessuna");
          ui->respondComboBox->setCurrentIndex (ui->respondComboBox->count () > 1 ? 1 : 0);
          if (QStandardPaths::isTestModeEnabled () && qEnvironmentVariableIsSet ("NBM_TEST_NO_TX"))
            {
              auto_tx_mode (true);
              bool const txOn = m_auto;
              a->trigger ();
              put (txOn && !pounce, QString {"W&P con Abilita TX acceso (%1): resta spento %2, avviso «%3»"}
                   .arg (txOn).arg (!pounce).arg (statusBar ()->currentMessage ()));
              check ("con Abilita TX acceso");
              auto_tx_mode (false);
            }
          a->trigger ();
          bool const on = pounce;
          on_stopTxButton_clicked ();
          put (on && !pounce, QString {"W&P acceso %1, Halt TX lo spegne %2"}.arg (on).arg (!pounce));
          check ("dopo Halt TX");
          // Caccia W&P+ (WSJT-Z) e W&P (WSJT-X) sono due cose diverse: la Caccia non tocca pounce; con la Caccia accesa
          // l'aggancio del tasto destro non scatta (la TX e' sua)
          if (m_nbmHuntBtn && QStandardPaths::isTestModeEnabled () && qEnvironmentVariableIsSet ("NBM_TEST_NO_TX"))
            {
              bool const p0 = pounce;
              m_nbmHuntBtn->setChecked (true);
              bool const huntOn = m_nbmHuntOn;
              ui->dxCallEntry->setText (QStringLiteral ("IK0PRV"));
              nbmCallArmToggle ();
              nbmCallArmCollect (DecodedText {QStringLiteral ("%1 -12  0.2 1234 ~  CQ IK0PRV JN61")
                                              .arg (QDateTime::currentDateTimeUtc ().toString (QStringLiteral ("hhmmss")))});
              nbmCallArmComplete ();
              bool const held = m_nbmCallArm.state () == nbm::CallArmState::Waiting;
              if (m_nbmCallArm.armed ()) nbmCallArmToggle ();
              m_nbmHuntBtn->setChecked (false);
              if (m_auto) auto_tx_mode (false);
              ui->dxCallEntry->clear ();
              put (huntOn && pounce == p0 && held && !m_nbmHuntOn,
                   QString {"Caccia W&P+ accesa %1, W&P invariato %2, aggancio in attesa senza scattare %3, Caccia spenta %4"}
                   .arg (huntOn).arg (pounce == p0).arg (held).arg (!m_nbmHuntOn));
            }
        }
      ui->respondComboBox->setCurrentIndex (cq);
      pounce = true;   // come il clic destro su Abilita TX
      check ("con pounce acceso da WSJT-X");
      pounce = false;
      check ("con pounce spento da WSJT-X");
      QFile f {file};
      if (f.open (QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
        {
          QTextStream out {&f};
          out.setCodec ("UTF-8");
          for (auto const& l : *lines) out << l << '\n';
          out << (*errors ? QString {"ERRORI: %1\n"}.arg (*errors) : QStringLiteral ("TUTTO OK\n"));
        }
      LOG_INFO ("Prova voce 99 (W&P e Locatori) scritta in " << file << ", errori " << *errors);
    };
}
