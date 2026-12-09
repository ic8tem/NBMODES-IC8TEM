// IC8TEM-Claude (9/12, voce 7): Hound automatico con la coda del Fox e ritorno all'FT8 normale.
// Le scelte le fa HoundAuto::Tracker (HoundAutoTracker.cpp, provato da test_hound_auto_tracker);
// qui solo gli agganci alla finestra: opzione nel menu, cambio di modo, etichetta della coda, prova a vista.
// Mai trasmissioni: il passaggio in Hound lascia «Abilita TX» com'e' (spento), il ritorno lo spegne.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "Configuration.hpp"

#include <QAction>
#include <QDateTime>
#include <QDir>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QSettings>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTimer>

void MainWindow::nbmHoundAutoSetup ()
{
  m_nbmHoundAutoAct = new QAction {tr ("Automatic Hound when a Fox is heard"), this};
  m_nbmHoundAutoAct->setObjectName (QStringLiteral ("nbmActHoundAuto"));
  m_nbmHoundAutoAct->setCheckable (true);
  m_nbmHoundAutoAct->setChecked (m_settings->value ("NBM/HoundAuto", true).toBool ());
  m_nbmHoundAutoAct->setToolTip (tr ("In normal FT8, when a DXpedition Fox is decoded (compound «RR73;» messages) "
                                     "switch to Hound without changing the radio frequency, show the Fox queue with "
                                     "my estimated position and go back to normal FT8 when the QSO with the Fox is "
                                     "over or the Fox is no longer heard. TX is never enabled automatically."));
  connect (m_nbmHoundAutoAct, &QAction::toggled, this, [this] (bool on) {
      m_settings->setValue ("NBM/HoundAuto", on);
      if (!on) nbmHoundAutoShowQueue (nbmHoundAutoPeriod ());
    });
  QMenu * menu {nullptr};
  for (auto * m : menuBar ()->findChildren<QMenu *> ())
    if (m->actions ().contains (ui->actionFT8)) {menu = m; break;}
  if (menu) {menu->addSeparator (); menu->addAction (m_nbmHoundAutoAct);}
  else menuBar ()->addAction (m_nbmHoundAutoAct);

  m_nbmHoundAutoLabel = new QLabel {this};
  m_nbmHoundAutoLabel->setObjectName (QStringLiteral ("nbmHoundQueueLabel"));
  m_nbmHoundAutoLabel->setToolTip (tr ("Fox queue estimated from the decodes: stations calling the Fox in the last "
                                       "minute, my place among them (from when I started calling), Fox QSO rate in "
                                       "the last 5 minutes. The Fox does not send its real queue."));
  m_nbmHoundAutoLabel->setAccessibleName (tr ("Fox queue"));
  m_nbmHoundAutoLabel->hide ();
  statusBar ()->addPermanentWidget (m_nbmHoundAutoLabel);

  m_nbmHoundAutoTimer = new QTimer {this};
  m_nbmHoundAutoTimer->setInterval (1000);
  connect (m_nbmHoundAutoTimer, &QTimer::timeout, this, [this] {nbmHoundAutoTick ();});
  m_nbmHoundAutoTimer->start ();

  if (QStandardPaths::isTestModeEnabled () && qEnvironmentVariableIsSet ("NBM_HOUND_DEMO"))
    QTimer::singleShot (4000, this, [this] {nbmHoundAutoDemo ();});
}

qint64 MainWindow::nbmHoundAutoPeriod () const
{
  if (m_nbmHoundAutoDemoPeriod >= 0) return m_nbmHoundAutoDemoPeriod;
  int const tr = m_TRperiod > 0 ? int (m_TRperiod) : 15;
  return QDateTime::currentSecsSinceEpoch () / tr;
}

HoundAuto::Context MainWindow::nbmHoundAutoContext () const
{
  HoundAuto::Context c;
  c.enabled = m_nbmHoundAutoAct && m_nbmHoundAutoAct->isChecked ();
  c.myCall = m_config.my_callsign ();
  if (c.myCall.isEmpty () && m_nbmHoundAutoDemoPeriod > 0) c.myCall = QStringLiteral ("IC8TEM");   // solo la prova a vista
  c.normalFt8 = m_mode == "FT8" && m_specOp == SpecOp::NONE;
  c.houndActive = m_mode == "FT8" && m_specOp == SpecOp::HOUND;
  c.txEnabled = m_auto;
  c.dxCall = ui->dxCallEntry->text ();
  return c;
}

void MainWindow::nbmHoundAutoObserve (DecodedText const& decoded, bool diskData)
{
  if (!m_nbmHoundAutoAct || diskData || m_mode != "FT8" || m_nbmHoundAutoDemoPeriod >= 0) return;
  auto message = decoded.message ();
  int const nbsp = message.indexOf (QChar::Nbsp);
  if (nbsp > 0) message = message.left (nbsp);
  nbmHoundAutoFeed (message, decoded.frequencyOffset (), nbmHoundAutoPeriod ());
}

void MainWindow::nbmHoundAutoFeed (QString const& message, int frequency, qint64 period)
{
  auto const action = m_nbmHoundAuto.observe ({message, frequency, period}, nbmHoundAutoContext ());
  nbmHoundAutoApply (action, period);
  nbmHoundAutoShowQueue (period);
}

void MainWindow::nbmHoundAutoTick ()
{
  if (!m_nbmHoundAutoAct) return;
  auto const period = nbmHoundAutoPeriod ();
  if (period == m_nbmHoundAutoLastTick) return;
  m_nbmHoundAutoLastTick = period;
  auto const ctx = nbmHoundAutoContext ();
  // l'operatore ha tolto l'Hound (o cambiato modo) da se': niente ritorni automatici su impostazioni ormai sue
  if (m_nbmHoundAuto.autoActive () && !ctx.houndActive && !m_nbmHoundAutoBusy)
    {
      m_nbmHoundAuto.manualExit (period);
      m_nbmHoundAutoSaved.saved = false;
      LOG_INFO ("Hound automatico: uscita a mano dall'Hound, niente ritorno automatico");
    }
  nbmHoundAutoApply (m_nbmHoundAuto.tick (period, ctx), period);
  nbmHoundAutoShowQueue (period);
}

void MainWindow::nbmHoundAutoApply (HoundAuto::Action action, qint64 period)
{
  if (HoundAuto::Action::None == action || m_nbmHoundAutoBusy) return;
  m_nbmHoundAutoBusy = true;
  if (HoundAuto::Action::SwitchToHound == action)
    {
      m_nbmHoundAutoSaved.txFreq = ui->TxFreqSpinBox->value ();
      m_nbmHoundAutoSaved.rxFreq = ui->RxFreqSpinBox->value ();
      m_nbmHoundAutoSaved.hold = ui->cbHoldTxFreq->isChecked ();
      m_nbmHoundAutoSaved.saved = true;
      ui->houndButton->setChecked (true);
      // Preserve: la radio resta dove si sente il Fox (niente salto alla frequenza di lavoro)
      configureHound (true, ModeEntry::RetunePolicy::Preserve);
      if (m_nbmHoundAuto.foxFrequency () > 0) ui->RxFreqSpinBox->setValue (m_nbmHoundAuto.foxFrequency ());
      m_nbmHoundAuto.switchedToHound (period);
      showStatusMessage (tr ("Fox %1 heard: automatic Hound mode. TX stays off: double-click the Fox to call it.")
                         .arg (m_nbmHoundAuto.foxCall ()));
      LOG_INFO ("Hound automatico: Fox " << m_nbmHoundAuto.foxCall ().toStdString () << " a "
                << m_nbmHoundAuto.foxFrequency () << " Hz, passo in Hound");
    }
  else if (HoundAuto::Action::ReturnToNormal == action)
    {
      auto const reason = m_nbmHoundAuto.lastReturnReason ();
      auto const fox = m_nbmHoundAuto.foxCall ();
      if (m_auto) auto_tx_mode (false);
      ui->houndButton->setChecked (false);
      configureHound (false, ModeEntry::RetunePolicy::Preserve);
      if (m_nbmHoundAutoSaved.saved)
        {
          ui->cbHoldTxFreq->setChecked (m_nbmHoundAutoSaved.hold);
          ui->TxFreqSpinBox->setValue (m_nbmHoundAutoSaved.txFreq);
          ui->RxFreqSpinBox->setValue (m_nbmHoundAutoSaved.rxFreq);
          m_nbmHoundAutoSaved.saved = false;
        }
      m_nbmHoundAuto.returnedToNormal ();
      showStatusMessage (HoundAuto::ReturnReason::QsoComplete == reason
                         ? tr ("QSO with Fox %1 complete: back to normal FT8.").arg (fox)
                         : tr ("Fox %1 no longer heard: back to normal FT8.").arg (fox));
      LOG_INFO ("Hound automatico: ritorno all'FT8 normale ("
                << (HoundAuto::ReturnReason::QsoComplete == reason ? "QSO finito" : "Fox muto") << ")");
    }
  m_nbmHoundAutoBusy = false;
}

void MainWindow::nbmHoundAutoShowQueue (qint64 period)
{
  if (!m_nbmHoundAutoLabel) return;
  auto const q = m_nbmHoundAuto.queue (period);
  bool const show = q.valid && m_mode == "FT8" && m_nbmHoundAutoAct && m_nbmHoundAutoAct->isChecked ()
    && (m_specOp == SpecOp::HOUND || m_specOp == SpecOp::NONE);
  if (!show)
    {
      m_nbmHoundAutoLabel->hide ();
      return;
    }
  auto text = tr ("Fox %1: %2 calling").arg (q.foxCall).arg (q.callers);
  if (q.myPosition > 0) text += tr (", me ~#%1").arg (q.myPosition);
  else text += tr (", me ~#%1 if I call now").arg (q.callers + 1);
  if (q.qsoPerMinute > 0.0) text += tr (", %1 QSO/min").arg (q.qsoPerMinute, 0, 'f', 1);
  if (q.waitMinutes >= 0) text += tr (", wait ~%1 min").arg (q.waitMinutes);
  m_nbmHoundAutoLabel->setText (text);
  m_nbmHoundAutoLabel->setAccessibleDescription (text);
  m_nbmHoundAutoLabel->show ();
}

// Prova a vista (solo --test-mode con NBM_HOUND_DEMO): decodifiche finte di un Fox con un periodo finto ogni
// 2 secondi; nessuna radio e nessuna trasmissione. NBM_HOUND_DEMO_GRAB=cartella salva le schermate dei passaggi.
void MainWindow::nbmHoundAutoDemo ()
{
  struct Step {int period; QString message; int frequency;};
  auto const me = m_config.my_callsign ().isEmpty () ? QStringLiteral ("IC8TEM") : m_config.my_callsign ();
  static QList<Step> steps;
  steps = {
    {0, "CQ IK8XYZ JN70", 1500},
    {0, "K1ABC RR73; W9XYZ <KH1/KH7Z> -08", 600},
    {1, "W9XYZ RR73; G4ABC <KH1/KH7Z> -03", 600},   // secondo periodo: Fox riconosciuto, si passa in Hound
    {2, "KH1/KH7Z JA1AA PM95", 1200},
    {2, "KH1/KH7Z DL2BB JO62", 1500},
    {2, "KH1/KH7Z F5CC JN18", 1800},
    {3, "G4ABC RR73; JA1AA <KH1/KH7Z> -10", 600},
    {3, "KH1/KH7Z W1DD FN42", 2100},
    {4, "JA1AA RR73; DL2BB <KH1/KH7Z> -11", 600},
    {5, "DL2BB RR73; " + me + " <KH1/KH7Z> -09", 600},   // il Fox mi chiama
    {6, me + " RR73; F5CC <KH1/KH7Z> -12", 600},          // RR73 per me: ritorno all'FT8 normale
  };
  auto const grabDir = qEnvironmentVariable ("NBM_HOUND_DEMO_GRAB");
  auto grab = [this, grabDir] (QString const& name) {
      if (grabDir.isEmpty ()) return;
      QDir {}.mkpath (grabDir);
      this->grab ().save (QDir {grabDir}.filePath (name));
    };
  m_nbmHoundAutoDemoPeriod = 1000;
  if (m_specOp == SpecOp::HOUND)   // il profilo di prova puo' essere rimasto in Hound: si parte dall'FT8 normale
    {
      ui->houndButton->setChecked (false);
      configureHound (false, ModeEntry::RetunePolicy::Preserve);
    }
  LOG_INFO ("Hound automatico: prova a vista con un Fox finto");
  auto * timer = new QTimer {this};
  timer->setInterval (2000);
  static int index;
  static int period;
  index = 0;
  period = 0;
  connect (timer, &QTimer::timeout, this, [this, timer, grab] {
      while (index < steps.size () && steps.at (index).period == period)
        {
          auto const& s = steps.at (index++);
          LOG_INFO ("Hound automatico (prova): " << s.message.toStdString ());
          bool const wasHound = m_specOp == SpecOp::HOUND;
          nbmHoundAutoFeed (s.message, s.frequency, m_nbmHoundAutoDemoPeriod);
          if (!wasHound && m_specOp == SpecOp::HOUND) LOG_INFO ("Hound automatico (prova): ESITO passato in Hound");
        }
      bool const wasHound = m_specOp == SpecOp::HOUND;
      if (period == 2) grab (QStringLiteral ("hound-1-passaggio.png"));
      if (period == 5) grab (QStringLiteral ("hound-2-coda.png"));
      ++period;
      ++m_nbmHoundAutoDemoPeriod;
      nbmHoundAutoTick ();
      if (wasHound && m_specOp != SpecOp::HOUND)
        {
          LOG_INFO ("Hound automatico (prova): ESITO tornato all'FT8 normale, modo " << m_mode.toStdString ());
          grab (QStringLiteral ("hound-3-ritorno.png"));
        }
      if (period > 10)
        {
          timer->stop ();
          LOG_INFO ("Hound automatico (prova): fine, modo " << m_mode.toStdString ()
                    << (m_specOp == SpecOp::NONE ? " normale" : " speciale"));
        }
    });
  timer->start ();
}
