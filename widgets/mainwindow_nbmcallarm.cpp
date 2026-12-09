// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 90): aggancio di un nominativo col tasto destro su «Abilita TX».
// La logica e' in widgets/NbmCallArm.* (provata da test_nbm_call_arm); qui solo i collegamenti:
//  - tasto destro su Abilita TX (lo stesso pulsante in tutte le viste: normale, compatta, MSHV, JTDX) con
//    «Nominativo DX» pieno arma l'aggancio, lo stesso gesto lo disarma; bordo arancione, scritta e fumetto;
//  - readFromStdout passa ogni riga PRIMA dei filtri dell'Attivita' di banda (nbmCallArmCollect);
//  - a fine decodifica (nbmCallArmComplete) lo scatto prepara la chiamata come col doppio clic sulla riga e accende la
//    TX; dopo i cicli del watchdog senza risposta spegne la TX e torna in attesa (resta armato);
//  - QSO loggato con lui e Halt TX lo disarmano (Halt e watchdog restano prioritari).
// Fox/Hound, Multi Answer e Caccia: lo scatto non tocca la loro TX (resta in attesa).
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "Decoder/decodedtext.h"
#include "DecodedMessageReaction.hpp"
#include "widgets/logqso.h"

#include <QApplication>
#include <QDateTime>
#include <QEvent>
#include <QFrame>
#include <QLabel>
#include <QMainWindow>
#include <QPointer>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QStatusBar>
#include <QTimer>
#include <QToolTip>

namespace
{
  // cornice arancione dell'aggancio: un figlio trasparente sopra Abilita TX (segue il pulsante in tutte le viste),
  // cosi' lo stile del pulsante (rosso acceso, giallo avviso, tema scuro) resta quello di check_button_color
  class ArmFrame final : public QFrame
  {
  public:
    explicit ArmFrame (QWidget * button) : QFrame {button}
    {
      setObjectName (QStringLiteral ("nbmCallArmFrame"));
      setAttribute (Qt::WA_TransparentForMouseEvents);
      setStyleSheet (QStringLiteral ("QFrame#nbmCallArmFrame {border: 3px solid #ff8c00; border-radius: 5px; background: transparent;}"));
      button->installEventFilter (this);
      setGeometry (button->rect ());
      hide ();
    }
  protected:
    bool eventFilter (QObject * o, QEvent * e) override
    {
      if (o == parent () && e->type () == QEvent::Resize) setGeometry (parentWidget ()->rect ());
      return false;
    }
  };

  // scritta «In attesa di <CALL>» attaccata sotto (o sopra) Abilita TX: nel layout NBM la barra di stato e' nascosta,
  // quindi l'etichetta della barra da sola non si vedrebbe; questa segue il pulsante in tutte le viste
  class ArmBadge final : public QLabel
  {
  public:
    ArmBadge (QWidget * window, QWidget * button) : QLabel {window}, m_button {button}
    {
      setObjectName (QStringLiteral ("nbmCallArmBadge"));
      setAttribute (Qt::WA_TransparentForMouseEvents);
      setStyleSheet (QStringLiteral ("QLabel#nbmCallArmBadge {color: #000000; background-color: #ffa040;"
                                     " border: 1px solid #ff8c00; border-radius: 3px; padding: 0px 4px;}"));
      button->installEventFilter (this);
      window->installEventFilter (this);
      hide ();
    }
    void place ()
    {
      auto * w = parentWidget ();
      if (!m_button || !w || text ().isEmpty () || !m_button->isVisible ()) {hide (); return;}
      // con la barra di stato visibile (vista JTDX) la scritta e' gia' li', niente doppione sopra i pulsanti
      if (auto * mw = qobject_cast<QMainWindow *> (w)) if (mw->statusBar ()->isVisible ()) {hide (); return;}
      adjustSize ();
      QPoint p = m_button->mapTo (w, QPoint {0, m_button->height () + 1});
      if (p.y () + height () > w->height ()) p = m_button->mapTo (w, QPoint {0, -height () - 1});
      p.setX (qBound (0, p.x (), qMax (0, w->width () - width ())));
      move (p);
      show ();
      raise ();
    }
  protected:
    bool eventFilter (QObject *, QEvent * e) override
    {
      switch (e->type ())
        {
        case QEvent::Move: case QEvent::Resize: case QEvent::Show: case QEvent::Hide: case QEvent::ParentChange:
          if (!text ().isEmpty ()) QTimer::singleShot (0, this, [this] {place ();});
          break;
        default: break;
        }
      return false;
    }
  private:
    QPointer<QWidget> m_button;
  };
}

static QPointer<ArmBadge> s_nbmCallArmBadge;

// solo per la prova NBM_CALLARM_DEMO: sposta in avanti l'orologio dell'aggancio per simulare lo scadere del watchdog
static qint64 s_nbmCallArmDemoShiftMs = 0;

void MainWindow::nbmCallArmSetup ()
{
  ui->autoButton->setContextMenuPolicy (Qt::CustomContextMenu);
  m_nbmCallArmFrame = new ArmFrame {ui->autoButton};
  connect (ui->autoButton, &QWidget::customContextMenuRequested, this, [this] (QPoint const&) {nbmCallArmToggle ();});
  m_nbmCallArmLabel.setAlignment (Qt::AlignHCenter);
  m_nbmCallArmLabel.setFrameStyle (QFrame::Panel | QFrame::Sunken);
  m_nbmCallArmLabel.setStyleSheet (QStringLiteral ("QLabel{color: #000000; background-color: #ffa040}"));
  m_nbmCallArmLabel.setVisible (false);
  statusBar ()->addPermanentWidget (&m_nbmCallArmLabel);
  s_nbmCallArmBadge = new ArmBadge {this, ui->autoButton};

  // solo per le prove (NBM_TEST_GUI + NBM_CALLARM_DEMO=<CALL>): a 10 s scrive il nominativo nel campo DX e arma con il
  // tasto destro; NBM_CALLARM_DEMO_PNG=<prefisso> fotografa la finestra armata, il fumetto e, a 16 s, dopo una sua
  // decodifica finta («CQ <CALL> JN70», messa nell'elenco PRIMA dei filtri), la chiamata pronta (la TX la si spegne subito)
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_CALLARM_DEMO"))
    {
      auto const call = qEnvironmentVariable ("NBM_CALLARM_DEMO").toUpper ();
      auto const png = qEnvironmentVariable ("NBM_CALLARM_DEMO_PNG");
      QTimer::singleShot (10000, this, [this, call, png] {
          ui->dxCallEntry->setText (call);
          QPoint const c = ui->autoButton->rect ().center ();
          emit ui->autoButton->customContextMenuRequested (c);   // come il tasto destro
          LOG_INFO ("Prova aggancio: armato " << (m_nbmCallArm.armed () ? "si" : "no") << " su "
                    << m_nbmCallArm.call ().toStdString () << ", pulsante visibile "
                    << (ui->autoButton->isVisible () ? "si" : "no"));
          if (png.isEmpty ()) return;
          QTimer::singleShot (1500, this, [this, png] {
              grab ().save (png + QStringLiteral ("-armato.png"));
              QToolTip::showText (ui->autoButton->mapToGlobal (QPoint {0, ui->autoButton->height ()}),
                                  ui->autoButton->toolTip (), ui->autoButton);
              QTimer::singleShot (800, this, [png] {
                  for (auto * w : QApplication::topLevelWidgets ())
                    if (w->inherits ("QTipLabel") && w->isVisible ())
                      w->grab ().save (png + QStringLiteral ("-fumetto.png"));
                });
            });
        });
      QTimer::singleShot (16000, this, [this, call, png] {
          auto const now = QDateTime::currentDateTimeUtc ().toString (QStringLiteral ("hhmmss"));
          DecodedText const d {QStringLiteral ("%1 -12  0.2 1234 ~  CQ %2 JN70").arg (now, call)};
          nbmCallArmCollect (d);
          nbmCallArmComplete ();
          LOG_INFO ("Prova aggancio: dopo la decodifica finta stato " << int (m_nbmCallArm.state ())
                    << ", DX «" << m_hisCall.toStdString () << "», Abilita TX " << (m_auto ? "si" : "no")
                    << ", Tx" << m_ntx);
          QTimer::singleShot (1500, this, [this, png] {
              if (!png.isEmpty ()) grab ().save (png + QStringLiteral ("-scattato.png"));
              if (m_auto) auto_tx_mode (false);   // prova: niente TX lunga
              nbmCallArmComplete ();               // TX spenta da fuori: di nuovo in attesa
              LOG_INFO ("Prova aggancio: TX spenta, stato " << int (m_nbmCallArm.state ())
                        << " armato " << (m_nbmCallArm.armed () ? "si" : "no"));
              if (!png.isEmpty ()) QTimer::singleShot (1000, this, [this, png] {grab ().save (png + QStringLiteral ("-attesa.png"));});
            });
        });
      // a 22 s: nuova decodifica, chiamata, poi tanti periodi senza risposta (orologio dell'aggancio spostato in avanti di
      // un ciclo TX+RX alla volta, nessuna TX vera in mezzo): allo scadere del watchdog TX spenta e di nuovo in attesa
      QTimer::singleShot (22000, this, [this, call, png] {
          auto const now = QDateTime::currentDateTimeUtc ().toString (QStringLiteral ("hhmmss"));
          nbmCallArmCollect (DecodedText {QStringLiteral ("%1 -15  0.1 1500 ~  CQ DX %2 JN70").arg (now, call)});
          nbmCallArmComplete ();
          LOG_INFO ("Prova aggancio: seconda chiamata, stato " << int (m_nbmCallArm.state ()) << ", Abilita TX " << (m_auto ? "si" : "no"));
          qint64 const cycle = qint64 (2000.0 * (m_TRperiod > 0 ? m_TRperiod : 15.0));
          int n = 0;
          while (m_nbmCallArm.state () == nbm::CallArmState::Calling && m_auto && n < 500)
            {
              s_nbmCallArmDemoShiftMs += cycle;
              ++n;
              nbmCallArmComplete ();
            }
          s_nbmCallArmDemoShiftMs = 0;
          LOG_INFO ("Prova aggancio: watchdog dopo " << n << " cicli simulati (massimo "
                    << nbm::CallArm::maxCycles (m_config.watchdog (), m_TRperiod) << "), stato " << int (m_nbmCallArm.state ())
                    << " armato " << (m_nbmCallArm.armed () ? "si" : "no") << ", Abilita TX " << (m_auto ? "si" : "no"));
          QTimer::singleShot (1200, this, [this, png] {
              if (!png.isEmpty ()) grab ().save (png + QStringLiteral ("-watchdog.png"));
              emit ui->autoButton->customContextMenuRequested (ui->autoButton->rect ().center ());   // secondo tasto destro
              LOG_INFO ("Prova aggancio: secondo tasto destro, armato " << (m_nbmCallArm.armed () ? "si" : "no"));
              if (!png.isEmpty ()) QTimer::singleShot (1000, this, [this, png] {grab ().save (png + QStringLiteral ("-disarmato.png"));});
            });
        });
    }
}

void MainWindow::nbmCallArmToggle ()
{
  auto const field = ui->dxCallEntry->text ().trimmed ();
  bool const was = m_nbmCallArm.armed ();
  auto const old = m_nbmCallArm.call ();
  bool const now = m_nbmCallArm.toggle (field);
  if (was)
    {
      LOG_INFO ("AGGANCIO: disarmato " << old.toStdString () << " (tasto destro su Abilita TX)");
      statusBar ()->showMessage (tr ("Call lock off: no longer waiting for %1").arg (old), 5000);
    }
  else if (now)
    {
      LOG_INFO ("AGGANCIO: armato su " << m_nbmCallArm.call ().toStdString () << ", TX al massimo per "
                << nbm::CallArm::maxCycles (m_config.watchdog (), m_TRperiod) << " cicli (watchdog "
                << m_config.watchdog () << " min)");
      statusBar ()->showMessage (tr ("Call lock: waiting for %1, Tx starts as soon as it is decoded").arg (m_nbmCallArm.call ()), 5000);
    }
  else
    {
      statusBar ()->showMessage (tr ("Call lock: type a callsign in the DX Call field first, then right-click Enable Tx"), 5000);
      QToolTip::showText (ui->autoButton->mapToGlobal (QPoint {0, ui->autoButton->height ()}),
                          tr ("Type a callsign in the DX Call field first"), ui->autoButton);
    }
  nbmCallArmDecorate ();
}

void MainWindow::nbmCallArmCollect (DecodedText const& d)
{
  if (!m_nbmCallArm.armed () || d.isLowConfidence ()) return;
  int const index = int (m_nbmCallArmLines.size ());
  if (m_nbmCallArm.offerDecode (d.message (), m_config.my_callsign (), index)) m_nbmCallArmLines.push_back (d);
}

void MainWindow::nbmCallArmComplete ()
{
  auto const lines = std::move (m_nbmCallArmLines);
  m_nbmCallArmLines.clear ();
  if (!m_nbmCallArm.armed ()) return;
  auto const target = m_nbmCallArm.call ();
  bool const withTarget = nbm::CallArm::sameCall (m_hisCall, target);
  bool const pastCall = m_QSOProgress != CALLING && m_QSOProgress != REPLYING;
  nbm::CallArmContext c;
  c.nowMs = QDateTime::currentMSecsSinceEpoch () + s_nbmCallArmDemoShiftMs;
  c.trPeriod = m_TRperiod > 0 ? m_TRperiod : 15.0;
  c.watchdogMinutes = m_config.watchdog ();
  c.txEnabled = m_auto;
  c.qsoAdvanced = withTarget && pastCall;
  c.logPending = m_openLogQso.has_value () || (m_logDlg && m_logDlg->isVisible ());
  c.blocked = m_specOp == SpecOp::FOX || m_specOp == SpecOp::HOUND || m_nbmMaOn || m_nbmHuntOn;
  c.busyOtherQso = !withTarget && !m_hisCall.isEmpty () && pastCall && m_auto;
  int const cand = m_nbmCallArm.candidate ();
  switch (m_nbmCallArm.onDecodeComplete (c))
    {
    case nbm::CallArmAction::None:
      if (cand >= 0 && (c.blocked || c.busyOtherQso))
        LOG_INFO ("AGGANCIO: " << target.toStdString () << " decodificato ma non chiamo ("
                  << (c.blocked ? "Fox/Hound, Multi Answer o Caccia" : "QSO in corso con un altro") << ")");
      break;
    case nbm::CallArmAction::Fire:
      {
        if (cand < 0 || cand >= int (lines.size ())) {m_nbmCallArm.fireFailed (); break;}
        auto const chosen = lines[cand];   // copia: processSyntheticMessage puo' toccare l'elenco
        LOG_INFO ("AGGANCIO: " << target.toStdString () << " decodificato («" << chosen.message ().trimmed ().toStdString ()
                  << "», anche se filtrato), chiamo per al massimo "
                  << nbm::CallArm::maxCycles (c.watchdogMinutes, c.trPeriod) << " cicli");
        // il watchdog vero che aveva fermato la TX all'attesa precedente si azzera: e' una chiamata nuova
        if (m_tx_watchdog) tx_watchdog (false);
        {
          QScopedValueRollback<bool> selectionContext {m_bDoubleClicked, true};
          processSyntheticMessage (chosen, DecodedMessageReaction::SelectionOrigin::AutomaticSelection);
        }
        if (!nbm::CallArm::sameCall (m_hisCall, target))
          {
            LOG_INFO ("AGGANCIO: la chiamata a " << target.toStdString () << " non e' partita, resto in attesa");
            m_nbmCallArm.fireFailed ();
            break;
          }
        if (!m_auto && !setAutoTxEnabled (true, TxControlOrigin::Automatic, TxEnableIntent::DecodedSelection))
          {
            LOG_INFO ("AGGANCIO: Abilita TX rifiutato (Tune o radio non pronta), resto in attesa");
            m_nbmCallArm.fireFailed ();
            break;
          }
        statusBar ()->showMessage (tr ("Call lock: %1 decoded, calling (up to %2 transmissions)")
                                   .arg (target).arg (nbm::CallArm::maxCycles (c.watchdogMinutes, c.trPeriod)), 8000);
        break;
      }
    case nbm::CallArmAction::GiveUp:
      LOG_INFO ("AGGANCIO: nessuna risposta da " << target.toStdString () << " dopo " << m_nbmCallArm.cycles ()
                << " cicli, TX spenta, torno in attesa");
      if (m_auto) auto_tx_mode (false);
      statusBar ()->showMessage (tr ("Call lock: no answer from %1, Tx off, waiting again").arg (target), 8000);
      break;
    case nbm::CallArmAction::Resume:
      LOG_INFO ("AGGANCIO: TX spenta, torno in attesa di " << target.toStdString ());
      break;
    }
  nbmCallArmDecorate ();
}

void MainWindow::nbmCallArmQsoLogged (QString const& call)
{
  auto const target = m_nbmCallArm.call ();
  if (!m_nbmCallArm.qsoLogged (call)) return;
  LOG_INFO ("AGGANCIO: QSO con " << target.toStdString () << " nel log, disarmato");
  statusBar ()->showMessage (tr ("Call lock off: QSO with %1 logged").arg (target), 5000);
  nbmCallArmDecorate ();
}

void MainWindow::nbmCallArmHalt ()
{
  auto const target = m_nbmCallArm.call ();
  if (!m_nbmCallArm.halt ()) return;
  LOG_INFO ("AGGANCIO: Halt TX, disarmato " << target.toStdString ());
  nbmCallArmDecorate ();
}

void MainWindow::nbmCallArmDecorate ()
{
  auto * b = ui->autoButton;
  QString tip = b->toolTip ();
  int const tipAt = tip.indexOf (QStringLiteral ("\n\n▶ "));
  if (tipAt >= 0) tip.truncate (tipAt);
  if (m_nbmCallArm.armed ())
    {
      if (m_nbmCallArmFrame && m_nbmCallArmFrame->isHidden ())
        {
          m_nbmCallArmFrame->setGeometry (b->rect ());
          m_nbmCallArmFrame->show ();
          m_nbmCallArmFrame->raise ();
        }
      auto const call = m_nbmCallArm.call ();
      QString const text = m_nbmCallArm.state () == nbm::CallArmState::Waiting
        ? tr ("Waiting for %1").arg (call)
        : m_nbmCallArm.state () == nbm::CallArmState::Calling
        ? tr ("Calling %1 (%2/%3)").arg (call).arg (m_nbmCallArm.cycles ())
            .arg (nbm::CallArm::maxCycles (m_config.watchdog (), m_TRperiod))
        : tr ("QSO with %1").arg (call);
      m_nbmCallArmLabel.setText (QLatin1Char (' ') + text + QLatin1Char (' '));
      m_nbmCallArmLabel.setVisible (true);
      if (s_nbmCallArmBadge) {s_nbmCallArmBadge->setText (text); s_nbmCallArmBadge->place ();}
      tip += QStringLiteral ("\n\n▶ ")
        + tr ("Call lock: %1. As soon as %2 is decoded (even if hidden by the Band Activity filters) the call is "
              "prepared as with a double-click and Tx is enabled, for at most the Tx watchdog time; with no answer "
              "Tx stops and it waits again. Logging the QSO, Halt Tx or another right-click turns it off.")
          .arg (text, call);
    }
  else
    {
      m_nbmCallArmLabel.setVisible (false);
      if (s_nbmCallArmBadge) {s_nbmCallArmBadge->clear (); s_nbmCallArmBadge->hide ();}
      if (m_nbmCallArmFrame) m_nbmCallArmFrame->hide ();
      tip += QStringLiteral ("\n\n▶ ")
        + tr ("Right-click: wait for the callsign in the DX Call field and call it as soon as it is decoded.");
    }
  if (tip != b->toolTip ()) b->setToolTip (tip);
}
