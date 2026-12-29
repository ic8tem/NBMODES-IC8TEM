// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 817, IC8TEM: «nella 1.18 inserisci un popup per avviso hound o superhound sulla freq di chiamata»):
// Hound o SuperHound acceso con la radio sulla frequenza di chiamata FT8. Quando avvisare lo decide NbmHoundFreq.hpp, una volta
// al secondo sul timer dell'Hound automatico. Il popup non e' modale e da solo non tocca TX, frequenza e Hound.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Configuration.hpp"
#include "Logger.hpp"
#include "NbmDxped.hpp"
#include "NbmPowerEvents.hpp"
#include "models/FrequencyList.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QFile>
#include <QKeyEvent>
#include <QMessageBox>
#include <QPushButton>
#include <QScreen>
#include <QSplashScreen>
#include <QTimer>

#include <functional>

extern qint32 g_iptt;          // widgets/mainwindow.cpp: PTT acceso

namespace
{
  QString mhz (qint64 hz) {return QString::number (hz / 1e6, 'f', 3);}

  // Esc col fuoco sull'avviso: in trasmissione o con Abilita TX acceso ferma la TX come nella finestra, non chiude soltanto
  struct EscHalts final : QObject
  {
    std::function<bool ()> halt;
    EscHalts (QObject * box, std::function<bool ()> f) : QObject {box}, halt {std::move (f)} {box->installEventFilter (this);}
    bool eventFilter (QObject *, QEvent * e) override
    {
      return e->type () == QEvent::KeyPress && static_cast<QKeyEvent *> (e)->key () == Qt::Key_Escape && halt ();
    }
  };
}

void MainWindow::nbmHoundFreqSetup ()
{
  // quelle di serie, non l'elenco dell'operatore: 14,074 resta la frequenza di tutti anche se lui l'ha tolta o cambiata
  for (auto const& item : FrequencyList_v2_101::default_items ())
    if (item.mode_ == Modes::FT8 && item.preferred_) m_nbmFt8Calling << qint64 (item.frequency_);

  auto const text = tr ("Warn when Hound is on the FT8 calling frequency");
  m_nbmHoundFreqAct = new QAction {text, this};
  m_nbmHoundFreqAct->setObjectName (QStringLiteral ("nbmActHoundFreqWarn"));
  m_nbmHoundFreqAct->setCheckable (true);
  m_nbmHoundFreqAct->setChecked (m_settings->value ("NBM/HoundFreqWarn", true).toBool ());
  m_nbmHoundFreqAct->setToolTip (tr ("Hound or SuperHound on with the radio on the normal FT8 calling frequency (for example 14.074 MHz): a message says so, once. It changes nothing by itself."));
  connect (m_nbmHoundFreqAct, &QAction::toggled, this, [this] (bool on) {m_settings->setValue ("NBM/HoundFreqWarn", on);});
  if (m_nbmDxpedMenu) m_nbmDxpedMenu->addAction (m_nbmHoundFreqAct);
  connect (m_nbmHoundAutoTimer, &QTimer::timeout, this, &MainWindow::nbmHoundFreqTick);
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_HOUNDFREQ_CHECK"))
    QTimer::singleShot (6000, this, [this] {nbmHoundFreqCheck (qEnvironmentVariable ("NBM_HOUNDFREQ_CHECK"));});
}

// l'Hound sta per accendersi perche' un Fox si sente qui: niente avviso per questa frequenza
void MainWindow::nbmHoundFreqFoxHere ()
{
  m_nbmHoundFreq.foxHere (qint64 (m_operatingFrequency.rx ()), m_nbmFt8Calling);
}

void MainWindow::nbmHoundFreqTick ()
{
  if (m_closing) return;
  nbm::houndfreq::State s;
  s.hound = m_mode == "FT8" && nbm::dxped::isHound (nbmDxpedCurrent ()) && !m_nbmDxpedNoAsk;
  s.dial = qint64 (m_operatingFrequency.rx ());
  // con l'Hound spento bastano queste due: il resto non si guarda
  if (s.hound)
    {
      s.enabled = m_nbmHoundFreqAct->isChecked ();
      // a Monitor spento una frequenza nuova cambia solo a video: la radio non la riceve e puo' essere altrove
      s.dialKnown = nbmRigDialTrue () && !m_operatingFrequency.snapshot ().pendingRx
        && (m_config.is_dummy_rig () || nbmMonitorForRig ());
      // Abilita TX acceso ma in ricezione non conta: aspettando quello l'avviso arriverebbe a chiamate finite
      bool const onAir = m_transmitting || m_tune || g_iptt == 1 || m_tx_when_ready || ptt1Timer.isActive () || TxAgainTimer.isActive ();
      if (m_nbmHoundFreqBox) nbmHoundFreqRefresh (onAir);
      s.busy = onAir || QApplication::activeModalWidget () || QApplication::activePopupWidget ();
    }
  else s.dialKnown = true;
  switch (m_nbmHoundFreq.step (nbm::power::uptimeMs (), s, m_nbmFt8Calling))
    {
    case nbm::houndfreq::Watch::Action::Open: nbmHoundFreqOpen (); break;
    case nbm::houndfreq::Watch::Action::Close: if (m_nbmHoundFreqBox) m_nbmHoundFreqBox->close (); break;
    case nbm::houndfreq::Watch::Action::None: break;
    }
}

// Testi e pulsanti dell'avviso aperto: da Hound si puo' passare a SuperHound, e in TX i due pulsanti sarebbero rifiutati
void MainWindow::nbmHoundFreqRefresh (bool onAir)
{
  auto * box = m_nbmHoundFreqBox.data ();
  auto const choice = nbm::dxped::name (nbmDxpedCurrent ());
  auto * off = box->findChild<QPushButton *> (QStringLiteral ("nbmHoundFreqOff"));
  if (box->property ("nbmChoice").toString () != choice)
    {
      box->setProperty ("nbmChoice", choice);
      box->setWindowTitle (tr ("%1 on the FT8 calling frequency").arg (choice));
      box->setText (tr ("%1 is on and the radio is on %2 MHz, the normal FT8 calling frequency.").arg (choice, mhz (m_nbmHoundFreq.calling ())));
      if (off) off->setText (tr ("Turn %1 off").arg (choice));
    }
  if (off) off->setEnabled (!onAir);
  if (auto * go = box->findChild<QPushButton *> (QStringLiteral ("nbmHoundFreqGo"))) go->setEnabled (!onAir);
}

void MainWindow::nbmHoundFreqOpen ()
{
  delete m_nbmHoundFreqBox.data ();   // mai due insieme
  auto const choice = nbm::dxped::name (nbmDxpedCurrent ());
  auto const calling = m_nbmHoundFreq.calling ();
  auto const other = nbm::houndfreq::dxpeditionFor (calling);
  LOG_INFO (choice.toStdString () << " acceso sulla frequenza di chiamata FT8 " << calling << " Hz (radio su "
            << m_operatingFrequency.rx () << " Hz): avviso");
  auto * box = new QMessageBox (this);
  m_nbmHoundFreqBox = box;
  box->setObjectName (QStringLiteral ("nbmHoundFreqBox"));
  box->setIcon (QMessageBox::Warning);
  box->setWindowModality (Qt::NonModal);
  box->setAttribute (Qt::WA_DeleteOnClose);
  box->setAttribute (Qt::WA_ShowWithoutActivating);   // il cursore resta dov'e': chi sta scrivendo un nominativo non lo chiude
  box->setInformativeText (tr ("DXpeditions in Fox/Hound mode usually work on other frequencies: check the one they announced."));
  auto * go = other ? box->addButton (tr ("Go to %1 MHz").arg (mhz (other)), QMessageBox::ActionRole) : nullptr;
  auto * off = box->addButton (tr ("Turn %1 off").arg (choice), QMessageBox::ActionRole);
  if (go) go->setObjectName (QStringLiteral ("nbmHoundFreqGo"));
  off->setObjectName (QStringLiteral ("nbmHoundFreqOff"));
  nbmHoundFreqRefresh (false);
  auto * ok = box->addButton (QMessageBox::Ok);
  box->setDefaultButton (ok);
  box->setEscapeButton (ok);
  auto * mute = new QCheckBox {tr ("Do not warn again"), box};
  mute->setToolTip (tr ("Back on in the DXpedition (Fox/Hound) menu or in the Settings"));
  box->setCheckBox (mute);
  connect (mute, &QCheckBox::toggled, m_nbmHoundFreqAct, [this] (bool on) {m_nbmHoundFreqAct->setChecked (!on);});
  // al giro dopo, a popup chiuso: spegnere l'Hound puo' fare la sua domanda (QSO in corso)
  connect (box, &QMessageBox::buttonClicked, this, [this, go, off, other] (QAbstractButton * b) {
      if (go && b == go) QTimer::singleShot (0, this, [this, other] {requestAlternateBandFrequency (Frequency (other));});
      else if (b == off) QTimer::singleShot (0, this, [this] {nbmDxpedRequest (nbm::dxped::Choice::Off);});
    });
  new EscHalts {box, [this] {
      if (!nbmTxOnOrStarting ()) return false;
      on_stopTxButton_clicked ();
      return true;
    }};
  box->ensurePolished ();
  box->adjustSize ();
  auto place = [this, box] {
      auto * screen = QGuiApplication::screenAt (frameGeometry ().center ());
      if (!screen) screen = QGuiApplication::primaryScreen ();
      if (!screen) return;
      auto * halt = ui->stopTxButton;
      QRect const avoid = halt->isVisible () ? QRect {halt->mapToGlobal (QPoint {}), halt->size ()} : QRect {};
      QSize const frame = box->isVisible () ? box->frameGeometry ().size ().expandedTo (box->size () + QSize {16, 40}) : box->size () + QSize {16, 40};
      box->move (nbm::houndfreq::place (frameGeometry (), screen->availableGeometry (), frame, avoid));
    };
  place ();
  box->show ();
  place ();   // la misura vera QMessageBox la decide mostrandosi
}

// Prova nel programma vero, senza schermo e con la radio finta: solo con NBM_TEST_GUI
void MainWindow::nbmHoundFreqCheck (QString const& file)
{
  // IC8TEM-Claude (29/12, voce 821): a PC carico la radio finta parte tardi; si comincia quando risponde (al massimo 40 s)
  static int waits = 0;
  if (m_operatingFrequency.rx () != 14074000 && waits++ < 80)
    {
      requestNominalFrequencyChange (14074000, FrequencyRequestOrigin::User);
      QTimer::singleShot (500, this, [this, file] {nbmHoundFreqCheck (file);});
      return;
    }
  using Choice = nbm::dxped::Choice;
  auto lines = std::make_shared<QStringList> ();
  auto errors = std::make_shared<int> (0);
  auto at = std::make_shared<int> (0);
  auto check = [lines, errors] (QString const& what, bool ok) {
      if (!ok) ++*errors;
      lines->append ((ok ? QStringLiteral ("OK     ") : QStringLiteral ("ERRORE ")) + what);
    };
  auto step = [this, at] (int ms, std::function<void ()> f) {QTimer::singleShot (*at += ms, this, f);};
  auto open = [this] {return m_nbmHoundFreqBox && m_nbmHoundFreqBox->isVisible ();};
  auto go = [this] (Frequency f) {requestNominalFrequencyChange (f, FrequencyRequestOrigin::User);};
  auto press = [this] (QString const& text) {
      if (m_nbmHoundFreqBox)
        for (auto * b : m_nbmHoundFreqBox->buttons ()) if (b->text ().remove (QLatin1Char {'&'}) == text) {b->click (); return true;}
      return false;
    };
  // profilo nuovo: il benvenuto del primo avvio e i suoi popup sono modali, e l'avviso aspetta che si chiudano
  auto * clear = new QTimer {this};
  connect (clear, &QTimer::timeout, this, [] {if (auto * w = QApplication::activeModalWidget ()) w->close ();});
  clear->start (300);
  if (m_splash) m_splash->hide ();   // finche' si vede, il primo Esc chiude lei
  int const wait {5000};
  step (0, [=] {
      m_nbmHoundFreqAct->setChecked (true);
      set_mode ("FT8", ModeEntry::RetunePolicy::Preserve);
      nbmDxpedApply (Choice::Off);
      go (14074000);
    });
  step (wait, [=] {
      check (QStringLiteral ("FT8 normale su 14,074: niente avviso"), !open () && m_operatingFrequency.rx () == 14074000);
      nbmDxpedRequest (Choice::Hound);
    });
  step (wait, [=] {
      auto * box = m_nbmHoundFreqBox.data ();
      check (QStringLiteral ("Hound su 14,074: avviso aperto, non modale, tre pulsanti"), open () && !box->isModal () && box->buttons ().size () == 3);
      check (QStringLiteral ("l'avviso non tocca frequenza, Hound e TX"),
             m_operatingFrequency.rx () == 14074000 && nbmDxpedCurrent () == Choice::Hound && !m_auto && !m_transmitting);
      check (QStringLiteral ("sta in 1024x768"), box && box->width () < 1000 && box->height () < 700);
      QRect const halt {ui->stopTxButton->mapToGlobal (QPoint {}), ui->stopTxButton->size ()};
      check (QStringLiteral ("non copre Halt TX"), box && ui->stopTxButton->isVisible () && !box->frameGeometry ().intersects (halt));
      if (box)
        {
          // IC8TEM-Claude (29/12, voce 821): con la radio finta partita tardi il pulsante manca, la prova deve dirlo e non arrestarsi
          auto * goButton = box->findChild<QPushButton *> (QStringLiteral ("nbmHoundFreqGo"));
          nbmHoundFreqRefresh (true);
          check (QStringLiteral ("in TX i pulsanti che sarebbero rifiutati sono grigi, OK no"),
                 goButton && !goButton->isEnabled ()
                 && !box->findChild<QPushButton *> (QStringLiteral ("nbmHoundFreqOff"))->isEnabled () && box->button (QMessageBox::Ok)->isEnabled ());
          nbmHoundFreqRefresh (false);
          m_auto = true;
          QKeyEvent esc {QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier};
          QApplication::sendEvent (box, &esc);
          check (QStringLiteral ("Esc sull'avviso ferma la TX"), !m_auto);
          m_auto = false;
        }
      check (QStringLiteral ("OK lo chiude"), box && press (box->button (QMessageBox::Ok)->text ().remove (QLatin1Char {'&'})));
    });
  step (wait, [=] {
      check (QStringLiteral ("una volta sola"), !m_nbmHoundFreqBox);
      nbmDxpedRequest (Choice::SuperHound);
    });
  step (wait, [=] {
      check (QStringLiteral ("da Hound a SuperHound sulla stessa frequenza: non si ripete"), !m_nbmHoundFreqBox);
      go (14090000);
    });
  step (wait, [=] {check (QStringLiteral ("su 14,090 niente avviso"), !m_nbmHoundFreqBox); go (7074000);});
  step (wait, [=] {
      check (QStringLiteral ("SuperHound arrivato su 7,074: avviso col suo nome"), open () && m_nbmHoundFreqBox->text ().contains (QStringLiteral ("SuperHound")));
      check (QStringLiteral ("pulsante per 7,056"), press (tr ("Go to %1 MHz").arg (QStringLiteral ("7.056"))));
    });
  step (wait, [=] {check (QStringLiteral ("radio su 7,056, avviso chiuso"), !m_nbmHoundFreqBox && m_operatingFrequency.rx () == 7056000); go (50313000);});
  step (wait, [=] {check (QStringLiteral ("su 50,313 due pulsanti soli"), open () && m_nbmHoundFreqBox->buttons ().size () == 2); go (50323000);});
  step (wait, [=] {check (QStringLiteral ("spostata la radio si chiude da solo"), !m_nbmHoundFreqBox); go (14074000);});
  step (wait, [=] {
      check (QStringLiteral ("rientrando su 14,074 avvisa di nuovo"), open ());
      check (QStringLiteral ("pulsante per spegnere"), press (tr ("Turn %1 off").arg (QStringLiteral ("SuperHound"))));
    });
  step (wait, [=] {
      check (QStringLiteral ("Hound spento, radio ferma"), nbmDxpedCurrent () == Choice::Off && !m_nbmHoundFreqBox && m_operatingFrequency.rx () == 14074000);
      nbmHoundFreqFoxHere ();
      configureHound (true, ModeEntry::RetunePolicy::Preserve);   // come l'Hound automatico
    });
  step (wait, [=] {check (QStringLiteral ("Hound acceso da un Fox sentito qui: niente avviso"), nbmDxpedCurrent () != Choice::Off && !m_nbmHoundFreqBox); nbmDxpedRequest (Choice::Off);});
  step (wait, [=] {nbmDxpedRequest (Choice::Hound);});
  step (wait, [=] {
      check (QStringLiteral ("riacceso a mano: avviso"), open ());
      if (m_nbmHoundFreqBox) m_nbmHoundFreqBox->checkBox ()->setChecked (true);
      check (QStringLiteral ("«Non avvisare più» vale subito"), !m_nbmHoundFreqAct->isChecked () && !m_settings->value ("NBM/HoundFreqWarn", true).toBool ());
      nbmDxpedRequest (Choice::Off);
    });
  step (wait, [=] {check (QStringLiteral ("spento l'Hound si chiude da solo"), !m_nbmHoundFreqBox); nbmDxpedRequest (Choice::Hound);});
  step (wait, [=] {
      check (QStringLiteral ("con «Non avvisare più» niente avviso"), !m_nbmHoundFreqBox);
      m_nbmHoundFreqAct->setChecked (true);
    });
  step (wait, [=] {
      check (QStringLiteral ("riacceso dal menu: avvisa"), open ());
      nbmDxpedRequest (Choice::Off);
      QFile out {file};
      if (out.open (QIODevice::WriteOnly | QIODevice::Text)) out.write ((lines->join ('\n') + '\n').toUtf8 ());
      QCoreApplication::exit (*errors ? 1 : 0);
    });
}
