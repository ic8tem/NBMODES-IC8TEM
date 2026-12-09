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
#include <QActionGroup>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QSignalBlocker>
#include <QContextMenuEvent>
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

namespace
{
  // pulsanti W&P e voci-specchio: elenchi in memoria, cosi' il controllo ogni 400 ms non cerca nella finestra
  QList<QPointer<QToolButton>> s_wpButtons;
  QList<QPointer<QAction>> s_mirrors;
  QPointer<QAction> s_wpAction;
}

void MainWindow::nbmWaitPounceClick ()
{
  // stesso codice del clic destro su Abilita TX (WSJT-X 3.3, mousePressEvent)
  if (!pounce && autoRespondPolicy () == AutoRespondPolicy::None)
    {
      auto const message = tr ("Wait & Pounce requires a CQ response mode.\n"
                               "Change CQ: None to another option.");
      ui->respondComboBox->setFocus (Qt::OtherFocusReason);
      QTimer::singleShot (100, this, [this, message] {
          QToolTip::showText (ui->respondComboBox->mapToGlobal (ui->respondComboBox->rect ().bottomLeft ()),
                              message, ui->respondComboBox, QRect {}, 5000);
        });
    }
  else
    {
      if (!pounce && !m_auto && m_config.Wait_features_enabled () && SpecOp::FOX != m_specOp)
        {
          cancelAutomaticCQSelection ();
          m_autoRespondScores.reset ();
          pounce = true;
          check_button_color ();
          cancelBestSPForCQSelection ();
          cancelWaitRetry (true);
          cancelWaitRetry (false);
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
  nbm::wp::sync (a, buttons, pounce, nbm::wp::modeHasWaitPounce (m_mode), enabled);
  for (auto const& m : s_mirrors)
    if (m)
      if (auto * b = qobject_cast<QCheckBox *> (m->parent ()); b && b->isChecked () != m->isChecked ())
        {
          QSignalBlocker k {m.data ()};
          m->setChecked (b->isChecked ());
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
  connect (t, &QTimer::timeout, this, [this] {nbmWaitPounceSync ();});
  t->start (400);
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
  b->setStyleSheet (QStringLiteral ("QToolButton {padding: 3px 8px; font-weight: 600;}"
                                    " QToolButton:checked {background: #7CFC9A; color: #000; border: 1px solid #2E8B57;"
                                    " border-radius: 4px;}"));
  QTimer::singleShot (0, this, [this] {nbmWaitPounceSync ();});
  return b;
}

QToolButton * MainWindow::nbmGridButton (QWidget * parent, QString const& name, QString const& text)
{
  auto * b = nbm::wp::makeButton (nbmGridAction (), parent, name);
  if (!text.isEmpty ()) b->setText (text);   // testo corto (l'azione resta quella)
  b->setStyleSheet (QStringLiteral ("QToolButton {padding: 3px 8px;}"));
  return b;
}

void MainWindow::nbmWaitPounceSetup ()
{
  auto * wp = nbmWaitPounceAction ();
  auto * grid = nbmGridAction ();
  // barra dei menu (vista normale e JTDX): Accessori › FT8/FT4, accanto a Multi Answer e alle liste W&P;
  // Locatori e DXCC c'e' gia' in Accessori › Finestre (stessa azione)
  if (m_nbmFt8Menu && !m_nbmFt8Menu->actions ().contains (wp)) m_nbmFt8Menu->addAction (wp);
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
  mirror ("nbmNb2Box", "nbmActNb2", tr ("Noise blanker NB2 (with and without)"));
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
            // menu ☰ (fascia della vista compatta/MSHV) o barra dei menu (normale/JTDX)
            if (auto * ham = findChild<QToolButton *> (QStringLiteral ("nbmHamburger")); ham && ham->isVisible () && ham->menu ())
              {
                Q_EMIT ham->menu ()->aboutToShow ();
                auto const acts = ham->menu ()->actions ();
                put (acts.contains (nbmWaitPounceAction ()) && acts.contains (nbmGridAction ()),
                     QString {"vista %1: menu ☰ con «Wait and Pounce» e «Locatori e DXCC…»"}.arg (v));
              }
            else
              put (m_nbmFt8Menu && m_nbmFt8Menu->actions ().contains (nbmWaitPounceAction ())
                   && m_nbmWinMenu && m_nbmWinMenu->actions ().contains (nbmGridAction ()),
                   QString {"vista %1: barra dei menu, Accessori › FT8/FT4 › Wait and Pounce e Accessori › Finestre › Locatori"}.arg (v));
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
