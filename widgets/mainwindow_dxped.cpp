// IC8TEM-Claude (16/12, voce 402, IC8TEM: «i menu per fox-hound e super-fox + super+hound», «in tutte le GUI
// possibili»): il sottomenu «DXpedition (Fox/Hound)» e il pulsante in alto. Si passa sempre dalle funzioni di sempre
// (configureHound, setSpecial_Fox, setSpecial_None, casella SuperFox): nessuna seconda strada e nessuno stato proprio.
// Mai trasmissioni: ogni cambio spegne «Abilita TX» e non si cambia mentre si trasmette.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "Configuration.hpp"
#include "MessageBox.hpp"
#include "NbmDxped.hpp"
#include "NbmStrips.hpp"   // voce 478: dove inserire il pulsante nell angolo della barra blu

#include <QBoxLayout>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QMenu>
#include <QMenuBar>
#include <QStandardPaths>
#include <QPushButton>
#include <QTimer>
#include <functional>
#include <QToolButton>

extern qint32 g_iptt;

extern bool not_erase;   // mainwindow.cpp: la decodifica in corso non cancella le righe

namespace
{
  constexpr int fox_queue_tab_index {1};
  using Choice = nbm::dxped::Choice;
}

nbm::dxped::Choice MainWindow::nbmDxpedCurrent () const
{
  auto const op = m_config.special_op_id ();
  return nbm::dxped::choiceOf (op == SpecOp::FOX, op == SpecOp::HOUND, m_config.superFox ());
}

bool MainWindow::nbmDxpedOtherActivity () const
{
  auto const op = m_config.special_op_id ();
  return op != SpecOp::NONE && op != SpecOp::FOX && op != SpecOp::HOUND;
}

namespace
{
  // la barra blu si mostra e si nasconde da piu' strade (cambio di modo, di vista, «Menu'»): la coppia giusta si sceglie dopo
  struct BarWatch final : QObject
  {
    std::function<void ()> changed;
    BarWatch (QObject * bar, std::function<void ()> f) : QObject {bar}, changed {std::move (f)} {bar->installEventFilter (this);}
    bool eventFilter (QObject *, QEvent * e) override
    {
      if (e->type () == QEvent::ShowToParent || e->type () == QEvent::HideToParent) QTimer::singleShot (0, this, changed);
      return false;
    }
  };
}

void MainWindow::nbmDxpedSetup ()
{
  m_nbmDxpedMenu = new QMenu {tr ("DXpedition (Fox/Hound)"), this};
  m_nbmDxpedMenu->setObjectName (QStringLiteral ("nbmMenuDxped"));
  m_nbmDxpedMenu->setToolTipsVisible (true);
  nbm::dxped::fillMenu (m_nbmDxpedMenu, tr ("Off (normal FT8)")
                        , [this] (Choice c) {nbmDxpedRequest (c);}
                        , [this] {nbmDxpedSync ();});
  QStringList const tips {
    tr ("Normal FT8: no Fox and no Hound"),
    tr ("I call a DXpedition that uses Fox mode"),
    tr ("I call a DXpedition that uses the SuperFox waveform"),
    tr ("I am the DXpedition: I answer several Hounds at once"),
    tr ("I am the DXpedition and transmit the SuperFox waveform")};
  auto const acts = m_nbmDxpedMenu->actions ();
  for (int i = 0; i < acts.size () && i < tips.size (); ++i)
    acts.at (i)->setToolTip (tips.at (i) + '\n' + tr ("Only in FT8 (switches to FT8). Turns Enable Tx off."));
  m_nbmDxpedMenu->addSeparator ();
  if (m_nbmHoundAutoAct) m_nbmDxpedMenu->addAction (m_nbmHoundAutoAct);
  if (m_nbmSuperFoxAct) m_nbmDxpedMenu->addAction (m_nbmSuperFoxAct);
  connect (m_nbmDxpedMenu, &QMenu::aboutToShow, this, [this] {nbmDxpedSync ();});

  // in ☰ › Decodifica › Modo sopra «Hound automatico»; ☰ › Automatismi lo aggiunge nbmBuildMainMenu
  QMenu * menu {nullptr};
  for (auto * m : menuBar ()->findChildren<QMenu *> ())
    if (m != m_nbmDxpedMenu && m->actions ().contains (ui->actionFT8)) {menu = m; break;}
  if (menu && m_nbmHoundAutoAct) menu->insertMenu (m_nbmHoundAutoAct, m_nbmDxpedMenu);
  else if (menu) menu->addMenu (m_nbmDxpedMenu);
  else menuBar ()->addMenu (m_nbmDxpedMenu);
  nbmDxpedSync ();
}

// il pulsante in alto: nelle viste normale e JTDX nell'angolo della barra dei menu, in compatta e MSHV nella riga
// dei comandi (solo con Fox o Hound accesi). Lo stesso sottomenu di ☰
void MainWindow::nbmDxpedPlaceButtons (QWidget * header, QWidget * compactBar, QWidget * compactAfter)
{
  if (!m_nbmDxpedMenu) return;
  auto make = [this] (char const * name, QWidget * parent) {
      auto * b = new QToolButton {parent};
      b->setObjectName (QString::fromLatin1 (name));
      b->setPopupMode (QToolButton::InstantPopup);
      b->setToolButtonStyle (Qt::ToolButtonTextOnly);
      b->setFocusPolicy (Qt::NoFocus);
      b->setCursor (Qt::PointingHandCursor);
      b->setMenu (m_nbmDxpedMenu);
      b->setToolTip (tr ("Fox and Hound: what is on now; click to choose"));
      b->setAccessibleName (tr ("DXpedition (Fox/Hound)"));
      return b;
    };
  if (header)
    if (auto * l = qobject_cast<QBoxLayout *> (header->layout ()))
      {
        m_nbmDxpedHeaderBtn = make ("nbmDxpedHeader", header);
        // la larghezza (quella di «SuperHound», che se no tagliava «Apri display MS») la mette nbm::dxped::setHeaderChoice
        // voce 478: dopo la pillola del profilo e le tendine Modo e Banda (IC8TEM: «prima di Fox/Hound»)
        auto * const tb = qobject_cast<nbm::TopBars *> (m_nbmBars.data ());
        l->insertWidget (tb ? tb->headerFirstButtonIndex () : 0, m_nbmDxpedHeaderBtn);
        // voce 801: H e SH subito prima; se la barra e' piena cede il pulsante Fox/Hound, che si accorcia in «Fox»
        m_nbmDxpedHeaderPair = nbmDxpedMakePair (header, "nbmDxpedPairHeader");
        l->insertWidget (l->indexOf (m_nbmDxpedHeaderBtn), m_nbmDxpedHeaderPair);
        if (tb)
          tb->setDxpedButton (m_nbmDxpedHeaderBtn
                              , [this] (bool small) {return m_nbmDxpedHeaderBtn ? nbm::dxped::headerWidth (m_nbmDxpedHeaderBtn, small) : 0;}
                              , [this] (bool small) {
                                  m_nbmDxpedShort = small;
                                  nbm::dxped::setHeaderChoice (m_nbmDxpedHeaderBtn, nbmDxpedCurrent (), small);
                                });
      }
  if (compactBar)
    if (auto * l = qobject_cast<QBoxLayout *> (compactBar->layout ()))
      {
        m_nbmDxpedBarBtn = make ("nbmDxpedCompact", compactBar);
        int const at = compactAfter ? l->indexOf (compactAfter) : -1;
        if (at >= 0) l->insertWidget (at + 1, m_nbmDxpedBarBtn);
        else l->addWidget (m_nbmDxpedBarBtn);
        m_nbmDxpedBarBtn->hide ();
      }
  nbmDxpedSync ();
  new BarWatch {menuBar (), [this] {if (!m_closing) nbmDxpedPairsPlace ();}};
  nbmDxpedPairsPlace ();
}

// IC8TEM-Claude (28/12, voce 801, IU1TKT; IC8TEM: «il pulsante hound e super hound sempre visibile in tutte le GUI»): H si
// vedeva solo nella vista JTDX e il SuperHound si prendeva solo dal menu o col tasto destro. Il clic e' una scelta del menu
// (nbmDxpedRequest: stesse domande, mai durante la TX)
QWidget * MainWindow::nbmDxpedMakePair (QWidget * parent, char const * name)
{
  // al giro dopo: il cambio puo' rifare la vista, e con lei il pulsante che sta mandando il segnale
  auto * pair = new nbm::dxped::Pair {parent
      , [this] (Choice c) {QTimer::singleShot (0, this, [this, c] {nbmDxpedRequest (c);});}
      , [this] {QTimer::singleShot (0, this, [this] {nbmDxpedRightClick ();});}};
  pair->setObjectName (QString::fromLatin1 (name));
  QString const how = '\n' + tr ("Click: on; click again: off. Right-click: SuperFox on or off.")
    + '\n' + tr ("Only in FT8 (switches to FT8). Turns Enable Tx off.");
  pair->hound ()->setToolTip (QStringLiteral ("Hound: ") + tr ("I call a DXpedition that uses Fox mode") + how);
  pair->superHound ()->setToolTip (QStringLiteral ("SuperHound: ") + tr ("I call a DXpedition that uses the SuperFox waveform") + how);
  m_nbmDxpedPairs.removeAll (QPointer<QWidget> {});   // quelle della vista JTDX di prima
  m_nbmDxpedPairs << pair;
  nbmDxpedPairsSync ();
  return pair;
}

void MainWindow::nbmDxpedPairsSync ()
{
  if (m_nbmDxpedPairs.isEmpty ()) return;
  auto const current = nbmDxpedCurrent ();
  // grigi quando lo e' il pulsante H di sempre (TX in corso, modo bloccato: updateModeControlLock)
  bool const enabled = ui->houndButton->isEnabledTo (ui->houndButton->parentWidget ());
  bool const colour = !m_config.button_coloring_disabled ();
  for (auto const& p : m_nbmDxpedPairs)
    if (p) static_cast<nbm::dxped::Pair *> (p.data ())->setState (current, enabled, colour);
}

// La coppia della JTDX si vede con la sua griglia. Le altre due: nella barra blu (tranne che nella JTDX) e nella riga dei
// secondi, che c'e' con la fascia (compatta, 1024, MSHV) e, senza la barra dei secondi, quando la barra blu non si vede: «Menu'»
// senza spunta, o i menu del Mac fuori dalla finestra. Vale in ogni modo, anche in WSPR, dove la scheda dei comandi sparisce
void MainWindow::nbmDxpedPairsPlace ()
{
  auto * row = findChild<QWidget *> (QStringLiteral ("nbmPeriodRowTop"));
  auto * per = findChild<QWidget *> (QStringLiteral ("nbmPeriodBarTop"));
  auto * strip = findChild<QWidget *> (QStringLiteral ("nbmCompactBar"));
  bool const jtdx = nbmJtdxViewOn ();
  bool const compact = strip && !strip->isHidden ();
  bool const header = !menuBar ()->isHidden () && !menuBar ()->isNativeMenuBar ();
  if (m_nbmDxpedHeaderPair && m_nbmDxpedHeaderPair->isHidden () != jtdx)
    {
      m_nbmDxpedHeaderPair->setVisible (!jtdx);
      if (auto * tb = qobject_cast<nbm::TopBars *> (m_nbmBars.data ())) tb->refitHeader ();
    }
  if (!row || !per) return;
  if (per->isHidden () == compact) per->setVisible (compact);
  bool const want = compact || (!jtdx && !header);
  // 29/12, foto di notte: con «Menu'» spuntata la barra blu torna anche in compatta, 1024 e MSHV, con la sua coppia: una basta
  if (auto * top = row->findChild<QWidget *> (QStringLiteral ("nbmDxpedPairTop")))
    if (top->isHidden () == (jtdx || !header)) top->setVisible (jtdx || !header);
  if (row->isHidden () == want) row->setVisible (want);
}

// il tasto destro sul pulsante H (era in mousePressEvent, che lo chiama ancora per il pulsante di WSJT-X)
void MainWindow::nbmDxpedRightClick ()
{
  not_erase = true;         // prevent erasing the decodedTextBrowser
  QTimer::singleShot (250, this, [this] {not_erase = false;});
  // IC8TEM-Claude (16/12, voce 402): con Hound o Fox accesi e' un cambio di scelta come dal menu (stesse domande,
  // mai durante la TX); spenti, come prima: si cambia la casella SuperFox e si va in FT8
  auto const choice = nbmDxpedCurrent ();
  bool const sf = m_config.superFox ();
  if (nbm::dxped::isHound (choice)) nbmDxpedRequest (sf ? Choice::Hound : Choice::SuperHound);
  else if (nbm::dxped::isFox (choice)) nbmDxpedRequest (sf ? Choice::Fox : Choice::SuperFox);
  else if (!m_transmitting && !m_tune)
    {
      m_config.toggle_SF ();
      set_mode ("FT8", ModeEntry::RetunePolicy::Preserve);
    }
}

void MainWindow::nbmDxpedSync ()
{
  if (!m_nbmDxpedMenu) return;
  auto const current = nbmDxpedCurrent ();
  bool const other = nbmDxpedOtherActivity ();
  int const state = static_cast<int> (current);
  // qualunque strada abbia cambiato la scelta (menu, H, Impostazioni, Hound automatico, anche durante la TX): Abilita
  // TX si spegne, se no il periodo dopo si trasmetterebbe da Fox o da Hound senza che l'operatore l'abbia chiesto.
  // Multi Answer e Caccia W&P+ non la riaccendono da sole (come dopo Halt): la riabilita l'operatore
  if (m_nbmDxpedShown >= 0 && state != m_nbmDxpedShown)
    {
      m_nbmHuntTxBlocked = m_nbmMaHalt = true;
      if (m_auto)
        {
          LOG_INFO ("Fox/Hound cambiato: Abilita TX spento");
          auto_tx_mode (false);
        }
    }
  bool const changed = state != m_nbmDxpedShown;
  m_nbmDxpedShown = state;
  // IC8TEM-Claude (16/12, voce 445, IC8TEM: «C: MA spenta col Fox»): qualunque strada accenda il Fox o il SuperFox,
  // la Multi Answer si spegne (la coda e la TX sono del Fox); tornando all'FT8 normale o in Hound si riaccende com'era.
  // Abilita TX resta spento e la MA non la riaccende da sola (m_nbmMaHalt, come per ogni cambio Fox/Hound)
  if (nbm::dxped::isFox (current) && m_nbmMaOn)
    {
      nbmMaSet (false);
      m_nbmMaOffByFox = true;
      m_settings->setValue ("NBM/MultiAnswer/On", true);   // al riavvio col Fox resta spenta, senza il Fox torna
      m_nbmMaHalt = true;
      m_nbmDxpedMaNote = tr ("Multi Answer off while Fox is on: it comes back on with normal FT8.");
      LOG_INFO ("MULTI ANSWER spento dal Fox/SuperFox: torna con l'FT8 normale");
      showStatusMessage (m_nbmDxpedMaNote);
      nbmRefreshMockup ();
    }
  else if (!nbm::dxped::isFox (current) && m_nbmMaOffByFox)
    {
      m_nbmMaOffByFox = false;
      // Caccia W&P+ accesa nel frattempo: e' la scelta piu' recente dell'operatore, la MA resta spenta
      if (!m_nbmMaOn && !m_nbmHuntOn && m_nbmMaAct)
        {
          m_nbmMaAct->setChecked (true);   // la stessa strada del menu: nbmMaSet e le viste
          m_nbmHuntTxBlocked = m_nbmMaHalt = true;
          m_nbmDxpedMaNote = tr ("Multi Answer back on (Fox off). Enable Tx is off.");
          LOG_INFO ("MULTI ANSWER riacceso: Fox/SuperFox spento");
          showStatusMessage (m_nbmDxpedMaNote);
          nbmMaRefresh ();
        }
      else m_settings->setValue ("NBM/MultiAnswer/On", m_nbmMaOn);
    }
  nbm::dxped::setMenuChoice (m_nbmDxpedMenu, current, other);
  nbm::dxped::setHeaderChoice (m_nbmDxpedHeaderBtn, current, m_nbmDxpedShort);
  nbm::dxped::setButtonChoice (m_nbmDxpedBarBtn, current, true);
  nbmDxpedPairsSync ();   // voce 801
  if (changed)
    {
      LOG_INFO ("Fox/Hound: " << (current == Choice::Off ? std::string {"spento"}
                                                         : nbm::dxped::name (current).toStdString ()));
      QTimer::singleShot (0, this, [this] {nbmRefreshCompactBar (); nbmDxpedFitStack ();});
    }
}

// la scelta dell'operatore (menu, pulsante H, tasto destro su H)
void MainWindow::nbmDxpedRequest (nbm::dxped::Choice wanted)
{
  auto situation = [this, wanted] {
      nbm::dxped::Situation s;
      s.current = nbmDxpedCurrent ();
      s.wanted = wanted;
      s.otherActivity = nbmDxpedOtherActivity ();
      s.ft8 = m_mode == "FT8";
      s.onAir = m_transmitting || m_tune || g_iptt == 1;
      s.qsoRunning = m_auto
        || (m_QSOProgress > CALLING && m_QSOProgress < SIGNOFF && !ui->dxCallEntry->text ().isEmpty ())
        || (s.current != Choice::Off && nbm::dxped::isFox (s.current) && !m_foxQSOinProgress.isEmpty ());
      return s;
    };
  // il pulsante H si e' gia' girato col clic: se non si cambia torna a dire il vero
  auto keep = [this] {
      ui->houndButton->setChecked (m_mode == "FT8" && nbm::dxped::isHound (nbmDxpedCurrent ()));
      nbmDxpedSync ();
    };
  auto const s = situation ();
  auto const p = nbm::dxped::plan (s);
  if (p.nothing) {keep (); return;}
  QString const onAirText {tr ("Fox and Hound cannot be changed while transmitting. Stop the transmission first.")};
  if (p.refused)
    {
      keep ();
      MessageBox::information_message (this, onAirText);
      return;
    }
  if (p.ask () && !m_nbmDxpedNoAsk)
    {
      QStringList text;
      if (p.askQso)
        text << (ui->dxCallEntry->text ().isEmpty () ? tr ("Enable Tx is on or a QSO is in progress.")
                                                    : tr ("A QSO with %1 is in progress.").arg (ui->dxCallEntry->text ()));
      if (p.askFox)
        text << tr ("Fox is the DXpedition station: you answer several Hounds at once, away from the normal FT8 "
                    "frequency. Use it only if you are the DXpedition.");
      if (p.askSuperFox)
        {
          text << tr ("SuperFox is the DXpedition station with the SuperFox waveform: Hounds must use SuperHound. Use it "
                      "only if you are the DXpedition, away from the normal FT8 frequency.");
#ifdef FOX_OTP
          if (!m_config.OTPEnabled ())
            text << tr ("No verification key (OTP) is set in the settings: Hounds cannot verify your signal.");
#endif
        }
      if ((p.askFox || p.askSuperFox) && m_nbmMaOn)   // voce 445
        text << tr ("Multi Answer will be turned off while Fox is on; it comes back on with normal FT8.");
      text << tr ("Enable Tx will be turned off. Continue?");
      if (MessageBox::Yes != MessageBox::query_message (this, text.join (QStringLiteral ("\n\n"))))
        {
          keep ();
          return;
        }
      // mentre la domanda era aperta la sequenza puo' essere andata in trasmissione
      if (nbm::dxped::plan (situation ()).refused)
        {
          keep ();
          MessageBox::information_message (this, onAirText);
          return;
        }
    }
  nbmDxpedApply (wanted);
}

void MainWindow::nbmDxpedApply (nbm::dxped::Choice wanted)
{
  // voce 445 (revisione): l'avviso sulla Multi Answer lo scrive nbmDxpedSync gia' dentro set_mode/configureHound
  // (statusChanged): si azzera qui, prima, se no si perdeva
  m_nbmDxpedMaNote.clear ();
  auto const current = nbmDxpedCurrent ();
  if (m_auto) auto_tx_mode (false);
  // la scelta a mano vince sull'Hound automatico: niente ritorno da solo sulle impostazioni dell'operatore, e per un
  // po' non ripassa in Hound per lo stesso Fox (come uscendo a mano col pulsante H)
  // voce 117: spegnendo un Hound acceso da solo, la casella SuperFox torna com'era prima
  bool const restoreSuperFox = wanted == Choice::Off && m_nbmHoundAuto.autoActive () && m_nbmHoundAutoSaved.saved;
  bool const savedSuperFox = m_nbmHoundAutoSaved.superFox;
  // uscendo dall'Hound col Fox ancora in DX Call l'Hound automatico ci ripasserebbe alla decodifica dopo
  if (wanted == Choice::Off && nbm::dxped::isHound (current) && !m_nbmHoundAuto.foxCall ().isEmpty ()
      && HoundAuto::Tracker::baseCall (ui->dxCallEntry->text ())
         == HoundAuto::Tracker::baseCall (m_nbmHoundAuto.foxCall ()))
    clearDX ();
  if (m_nbmHoundAuto.autoActive () || (nbm::dxped::isHound (current) && wanted == Choice::Off))
    {
      m_nbmHoundAuto.manualExit (nbmHoundAutoPeriod ());
      m_nbmHoundAutoSaved.saved = false;
    }
  m_nbmHoundAutoBusy = true;
  // da un altro modo (es. FT4): prima si torna all'FT8 normale sulla sua frequenza, poi si accende Fox o Hound (per
  // l'Hound su bande senza frequenza propria e per il Fox la radio restava sulla frequenza FT4)
  if (wanted != Choice::Off && m_mode != "FT8") set_mode ("FT8", ModeEntry::RetunePolicy::Working);
  if (nbm::dxped::isHound (wanted))
    {
      nbmSuperFoxSetMode (wanted == Choice::SuperHound);
      ui->houndButton->setChecked (true);
      // gia' in Hound (Hound <-> SuperHound): la radio resta dov'e', come col tasto destro
      if (nbm::dxped::isHound (current) && m_mode == "FT8") set_mode ("FT8", ModeEntry::RetunePolicy::Preserve);
      else configureHound (true, ModeEntry::RetunePolicy::Working);
    }
  else if (nbm::dxped::isFox (wanted))
    {
      nbmSuperFoxSetMode (wanted == Choice::SuperFox);
      ui->houndButton->setChecked (false);
      m_config.setSpecial_Fox ();
      m_specOp = m_config.special_op_id ();
      set_mode ("FT8", ModeEntry::RetunePolicy::Preserve);
      check_button_color ();
    }
  else
    {
      // «Spento (FT8 normale)»: via Fox, Hound e contest e si torna in FT8 (sulla frequenza FT8 se si era altrove);
      // Tx1, spento da certi contest dopo un QSO, torna disponibile
      ui->houndButton->setChecked (false);
      if (restoreSuperFox) nbmSuperFoxSetMode (savedSuperFox);
      configureHound (false, m_mode == "FT8" ? ModeEntry::RetunePolicy::Preserve : ModeEntry::RetunePolicy::Working);
      nbmApplyTx1 ();   // voce 658: vale la scelta dell'operatore
    }
  m_nbmHoundAutoBusy = false;
  // usciti dal Fox: la scheda «Coda Fox» non resta davanti ai messaggi
  if (!nbm::dxped::isFox (wanted) && ui->tabWidget->currentIndex () == fox_queue_tab_index)
    ui->tabWidget->setCurrentIndex (0);
  nbmDxpedSync ();
  QString status {wanted == Choice::Off ? tr ("Fox and Hound off. Enable Tx is off.")
                                        : tr ("%1 on. Enable Tx is off.").arg (nbm::dxped::name (wanted))};
  if (!m_nbmDxpedMaNote.isEmpty ()) status += ' ' + m_nbmDxpedMaNote;   // voce 445: Multi Answer spenta o riaccesa
  showStatusMessage (status);
}

// IC8TEM-Claude (17/12, voce 460, verifica 451 R3-2, IC8TEM: «Sì, spegni il Fox»): passando dall'FT8 a un altro modo
// prima si spegneva solo lo Hound; il Fox (e il SuperFox) restava acceso in FT4, MSK144...: menu e pulsante dicevano
// «Fox» e la Multi Answer restava bloccata. Ora si spengono tutti e quattro, la coda del Fox si svuota e la barra lo
// dice. Chiamata dai setup dei modi non FT8, dopo m_mode: niente set_mode qui (nbmDxpedApply rimetterebbe l'FT8).
// La casella SuperFox delle Impostazioni resta com'e' (preferenza dell'operatore)
void MainWindow::nbmDxpedLeave (QString const& mode)
{
  // mode: il modo d'arrivo quando il setup passa da un altro (Echo usa setupJT4: la barra deve dire Echo)
  QString const to = mode.isEmpty () ? m_mode : mode;
  auto const current = nbmDxpedCurrent ();
  if (!nbm::dxped::offOutsideFt8 (current, to))
    {
      m_specOp = m_config.special_op_id ();
      return;
    }
  m_nbmDxpedMaNote.clear ();   // voce 445: l'avviso sulla Multi Answer lo scrive nbmDxpedSync
  if (m_auto) auto_tx_mode (false);
  if (nbm::dxped::isHound (current))
    {
      // revisione: Hound acceso da solo per un SuperFox: la casella SuperFox torna com'era (come in nbmDxpedApply)
      if (m_nbmHoundAuto.autoActive () && m_nbmHoundAutoSaved.saved) nbmSuperFoxSetMode (m_nbmHoundAutoSaved.superFox);
      m_nbmHoundAuto.manualExit (nbmHoundAutoPeriod ());
      m_nbmHoundAutoSaved.saved = false;
    }
  ui->houndButton->setChecked (false);
  ui->cbAutoSeq->setEnabled (true);   // revisione: il Fox in setupFT8 la mette in grigio
  m_config.setSpecial_None ();
  m_specOp = m_config.special_op_id ();
  if (nbm::dxped::isFox (current))
    {
      // la coda del Fox come FoxReset, ma senza cancellare la finestra delle decodifiche
      QFile::remove (m_config.temp_dir ().absoluteFilePath ("houndcallers.txt"));
      ui->houndQueueTextBrowser->clear ();
      ui->foxTxListTextBrowser->clear ();
      m_houndQueue.clear ();
      m_foxQSO.clear ();
      m_foxQSOinProgress.clear ();
      writeFoxQSO (" Reset: mode change");
    }
  if (ui->tabWidget->currentIndex () == fox_queue_tab_index) ui->tabWidget->setCurrentIndex (0);
  nbmDxpedSync ();
  LOG_INFO ("Fox/Hound spento uscendo dall'FT8 (" << nbm::dxped::name (current).toStdString () << " -> "
            << to.toStdString () << ")");
  QString status {tr ("%1 is only for FT8: off in %2. Enable Tx is off.").arg (nbm::dxped::name (current), to)};
  if (!m_nbmDxpedMaNote.isEmpty ()) status += ' ' + m_nbmDxpedMaNote;   // voce 445: Multi Answer riaccesa
  showStatusMessage (status);
}

// Prova a vista (solo --test-mode con NBM_TEST_GUI e NBM_DXPED_DEMO=cartella): le cinque scelte dal menu, dal pulsante
// H e dalla strada delle Impostazioni, con la verifica che menu, pulsanti e Impostazioni dicano la stessa cosa; una
// foto per scelta. Nessuna radio e nessuna trasmissione
void MainWindow::nbmDxpedDemo ()
{
  if (!QStandardPaths::isTestModeEnabled () || !qEnvironmentVariableIsSet ("NBM_TEST_GUI")) return;
  auto const dir = qEnvironmentVariable ("NBM_DXPED_DEMO");
  if (dir.isEmpty () || !m_nbmDxpedMenu) return;
  QDir {}.mkpath (dir);
  m_nbmDxpedNoAsk = true;
  // voce 445: NBM_DXPED_MA=1 accende la Multi Answer prima della prova: spenta col Fox e col SuperFox, accesa altrove
  bool const ma = qEnvironmentVariable ("NBM_DXPED_MA") == QLatin1String ("1");
  if (ma && m_nbmMaAct) m_nbmMaAct->setChecked (true);
  auto check = [this, dir, ma] (QString const& step, Choice expected) {
      auto const got = nbmDxpedCurrent ();
      QStringList checked;
      for (auto * a : m_nbmDxpedMenu->actions ())
        if (a->property ("nbmDxped").isValid () && a->isChecked ()) checked << a->property ("nbmDxped").toString ();
      bool const menuOk = checked == QStringList {QString::number (static_cast<int> (expected))};
      bool const hOk = ui->houndButton->isChecked () == nbm::dxped::isHound (expected);
      auto const wantedText = m_nbmDxpedShort ? nbm::dxped::shortName (expected)
        : expected == Choice::Off ? QStringLiteral ("Fox/Hound") : nbm::dxped::name (expected);
      bool const headerOk = !m_nbmDxpedHeaderBtn || m_nbmDxpedHeaderBtn->text () == wantedText;
      bool const barOk = !m_nbmDxpedBarBtn || m_nbmDxpedBarBtn->isHidden () == (expected == Choice::Off);
      // voce 801: H e SH dicono la stessa cosa in ogni posto
      bool pairsOk = true;
      for (auto const& p : m_nbmDxpedPairs)
        if (auto * pair = static_cast<nbm::dxped::Pair *> (p.data ()))
          pairsOk = pairsOk && pair->hound ()->isChecked () == (expected == Choice::Hound)
            && pair->superHound ()->isChecked () == (expected == Choice::SuperHound);
      // sempre in FT8, Abilita TX spento e Multi Answer e Caccia fermi fino a quando li riabilita l'operatore
      bool const ok = got == expected && menuOk && hOk && pairsOk && headerOk && barOk && !m_auto && !m_transmitting
        && m_mode == "FT8" && m_nbmMaHalt && m_nbmHuntTxBlocked;
      bool const fox = nbm::dxped::isFox (expected);
      bool const maOk = !ma || (m_nbmMaOn == !fox && m_nbmMaOffByFox == fox
                                && (!m_nbmMaAct || m_nbmMaAct->isChecked () == m_nbmMaOn));
      LOG_INFO ("Prova Fox/Hound " << step.toStdString () << ": " << (ok && maOk ? "ESITO OK" : "ESITO NON OK")
                << " multianswer=" << m_nbmMaOn << " daFox=" << m_nbmMaOffByFox
                << " impostazioni=" << static_cast<int> (got) << " menu=" << checked.join (',').toStdString ()
                << " H=" << ui->houndButton->isChecked () << " HeSH=" << pairsOk << " alto=" << headerOk << " riga=" << barOk
                << " modo=" << m_mode.toStdString () << " tx=" << m_auto
                << " finestra " << width () << "x" << height ());
      this->grab ().save (QDir {dir}.filePath (step + ".png"));
    };
  auto pick = [this] (char const * name) {
      if (auto * a = m_nbmDxpedMenu->findChild<QAction *> (QString::fromLatin1 (name))) a->trigger ();
      else
        for (auto * x : m_nbmDxpedMenu->actions ())
          if (x->objectName () == QLatin1String (name)) x->trigger ();
    };
  QList<QPair<std::function<void ()>, QPair<QString, Choice>>> steps;
  auto add = [&steps] (QString const& step, Choice expected, std::function<void ()> act) {
      steps.append (qMakePair (act, qMakePair (step, expected)));
    };
  add ("01-menu-hound", Choice::Hound, [pick] {pick ("nbmActDxpedHound");});
  add ("02-menu-superhound", Choice::SuperHound, [pick] {pick ("nbmActDxpedSuperHound");});
  add ("03-menu-fox", Choice::Fox, [pick] {pick ("nbmActDxpedFox");});
  add ("04-menu-superfox", Choice::SuperFox, [pick] {pick ("nbmActDxpedSuperFox");});
  add ("05-menu-spento", Choice::Off, [pick] {pick ("nbmActDxpedOff");});
  add ("06-pulsante-h-acceso", Choice::SuperHound, [this] {ui->houndButton->click ();});   // la casella SuperFox e' accesa
  add ("07-pulsante-h-spento", Choice::Off, [this] {ui->houndButton->click ();});
  add ("08-impostazioni-fox", Choice::SuperFox, [this] {m_config.setSpecial_Fox (); set_mode (m_mode, ModeEntry::RetunePolicy::Preserve);});
  if (ma)   // voce 445: col Fox la Multi Answer non si accende neanche a mano
    add ("08b-multianswer-rifiutata", Choice::SuperFox, [this] {if (m_nbmMaAct) m_nbmMaAct->trigger ();});
  add ("09-da-fox-a-hound", Choice::Hound, [pick] {pick ("nbmActDxpedHound");});
  add ("10-hound-da-ft4", Choice::Hound, [this, pick] {pick ("nbmActDxpedOff"); ui->actionFT4->trigger (); pick ("nbmActDxpedHound");});
  add ("11-spento-finale", Choice::Off, [pick] {pick ("nbmActDxpedOff");});
  // NBM_DXPED_LEAVE=Hound|SuperHound|Fox|SuperFox: si chiude con la scelta accesa (prova del riavvio)
  auto const leave = qEnvironmentVariable ("NBM_DXPED_LEAVE");
  for (auto c : {Choice::Hound, Choice::SuperHound, Choice::Fox, Choice::SuperFox})
    if (leave == nbm::dxped::name (c))
      add ("12-lasciato-" + leave, c, [pick, leave] {pick (("nbmActDxped" + leave).toLatin1 ().constData ());});
  LOG_INFO ("Prova Fox/Hound: all'avvio " << static_cast<int> (nbmDxpedCurrent ()) << " modo " << m_mode.toStdString ());
  this->grab ().save (QDir {dir}.filePath ("00-avvio.png"));
  // il sottomenu sta in ☰ › Automatismi e in ☰ › Decodifica › Modo; foto del menu aperto
  if (auto * automation = findChild<QMenu *> (QStringLiteral ("nbmMenuAutomation")))
    {
      Q_EMIT automation->aboutToShow ();
      int places {0};
      auto menus = menuBar ()->findChildren<QMenu *> ();
      menus << automation;
      for (auto * m : qAsConst (menus))
        if (m->actions ().contains (m_nbmDxpedMenu->menuAction ())) ++places;
      bool const inAutomation = automation->actions ().contains (m_nbmDxpedMenu->menuAction ());
      LOG_INFO ("Prova Fox/Hound menu: " << (inAutomation && places >= 2 ? "ESITO OK" : "ESITO NON OK")
                << " automatismi=" << inAutomation << " posti=" << places);
    }
  m_nbmDxpedMenu->popup (mapToGlobal (QPoint {40, 40}));
  m_nbmDxpedMenu->grab ().save (QDir {dir}.filePath ("00-menu.png"));
  m_nbmDxpedMenu->hide ();
  auto * timer = new QTimer {this};
  timer->setInterval (2000);
  auto index = std::make_shared<int> (0);
  auto done = std::make_shared<bool> (false);
  connect (timer, &QTimer::timeout, this, [timer, steps, index, done, check] {
      if (*index > 0 && !*done)   // prima la verifica e la foto del passo fatto al giro prima
        check (steps.at (*index - 1).second.first, steps.at (*index - 1).second.second);
      if (*index >= steps.size ())
        {
          *done = true;
          timer->stop ();
          LOG_INFO ("Prova Fox/Hound: fine");
          return;
        }
      steps.at ((*index)++).first ();
    });
  timer->start ();
}
