// NBMODES-IC8TEM - blocco della TX fra istanze (GPLv3)
// IC8TEM-Claude (10/12, voce 212, IC8TEM: «si procedi»): due o piu' NBMODES aperti insieme (istanze con
// --rig-name) non trasmettono mai nello stesso momento, se l'operatore lo chiede (Strumenti › Blocco della TX fra
// istanze…, spento di serie). Bloccano solo le istanze dello stesso gruppo (es. «antenna 1»). Idea dal «transmit
// interlock» di WS-Hub di WA1HCO (github.com/wa1hco/WS-Hub), codice scritto da zero. Logica in NbmTxLock.hpp,
// memoria condivisa in NbmTxLockShared.cpp. Niente rete. Con l'opzione spenta non si crea niente.
//
// Punto unico: guiUpdate chiama nbmTxLockOk () accanto a nbmCrossbandTxOk, cioe' proprio dove la TX (anche Accorda)
// sta per mettere g_iptt = 1 e alzare il PTT. Se un'altra istanza del gruppo trasmette, la TX non parte: avviso nella
// barra di stato e riga «TX BLOCCATA DA ISTANZA» nel registro verboso; si riprova al giro dopo (100 ms), quindi
// parte appena l'altra finisce, se e' ancora in tempo, altrimenti al periodo di TX seguente. Stesso controllo
// nell'avvio diretto di startTx2 (JTTY, PTT a VOX) e prima dell'accordatore interno della radio
// (startPendingRigTune). Non passa dal blocco il pulsante «Prova PTT» delle Impostazioni.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "NbmInstance.hpp"
#include "NbmTxLockShared.hpp"

#include <QAction>
#include <QCheckBox>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QSettings>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTimer>
#include <memory>
#include <QVBoxLayout>

extern qint32 g_iptt;

namespace
{
  // nome mostrato alle altre istanze: quello dato con --rig-name, altrimenti il nome del programma
  QString nbmTxLockOwnerName ()
  {
    auto const app = QCoreApplication::applicationName ();
    auto const name = nbm::instance::nameFromAppName (app);
    return name.isEmpty () ? app : name;
  }
}

nbm::txlock::Shared * MainWindow::nbmTxLockShared ()
{
  // gruppo cambiato: si passa al nuovo solo quando quello vecchio non e' piu' tenuto da noi (mai a meta' di una TX:
  // m_nbmTxLockHeld resta vero fino alla fine della coda del PTT, anche se il gruppo ci fosse stato tolto)
  if (m_nbmTxLock && m_nbmTxLock->group () != m_nbmTxLockGroup && !m_nbmTxLockHeld)
    {
      delete m_nbmTxLock;
      m_nbmTxLock = nullptr;
      m_nbmTxLockHeld = false;
    }
  if (!m_nbmTxLock)
    {
      m_nbmTxLock = new nbm::txlock::Shared {m_nbmTxLockGroup, nbmTxLockOwnerName ()};
      if (m_nbmTxLock->ok ())
        LOG_INFO ("Blocco TX fra istanze: gruppo «" << m_nbmTxLockGroup.toStdString () << "» pronto");
      else
        {
          // IC8TEM-Claude (11/12, revisione voce 212): non solo nel registro: l'operatore che conta sul blocco deve
          // sapere che qui non c'e'
          LOG_WARN ("Blocco TX fra istanze: memoria condivisa non disponibile, la TX non viene bloccata");
          statusBar ()->showMessage (tr ("Warning: the Tx lock between instances is not available on this PC: "
                                         "this instance does not check the others."), 15000);
        }
    }
  return m_nbmTxLock;
}

bool MainWindow::nbmTxLockOk ()
{
  if (!m_nbmTxLockOn) return true;
  auto * lock = nbmTxLockShared ();
  if (!lock->ok ()) return true;   // il meccanismo non c'e': mai impedire la TX per questo (annotato sopra)
  // turno alternato: l'attesa di un'altra istanza vale due periodi piu' 5 s (la prossima TX della stessa parita')
  auto const out = lock->acquire (quint32 (2 * m_TRperiod * 10 + 50));
  if (out.result != nbm::txlock::Result::Busy)
    {
      if (m_nbmTxLockLastOwner)
        LOG_INFO ("TX: il gruppo di blocco «" << m_nbmTxLockGroup.toStdString () << "» e' libero, la TX parte");
      m_nbmTxLockHeld = true;
      m_nbmTxLockIdleSinceMs = 0;
      m_nbmTxLockLastOwner = 0;
      return true;
    }
  // la stessa istanza che trasmette si annota una volta ogni 5 s (guiUpdate riprova ogni 100 ms)
  auto const now = QDateTime::currentMSecsSinceEpoch ();
  if (out.owner != m_nbmTxLockLastOwner || bool (out.yielded) != m_nbmTxLockLastYield || now - m_nbmTxLockLastWarnMs > 5000)
    {
      auto who = out.yielded ? QString {} : lock->holderName ();
      if (who.isEmpty ()) who = QStringLiteral ("PID %1").arg (out.owner);
      if (out.yielded)
        {
          LOG_WARN ("TX BLOCCATA DA ISTANZA " << who.toStdString () << ": turno ceduto (gruppo «"
                    << m_nbmTxLockGroup.toStdString () << "», l'altra istanza aspetta da " << out.ageTicks * 100
                    << " ms e questa ha trasmesso per ultima)");
          statusBar ()->showMessage (tr ("Tx waits: it is the turn of the instance %1 of the lock group “%2”, "
                                         "this one transmitted last.").arg (who, m_nbmTxLockGroup), 8000);
        }
      else
        {
          LOG_WARN ("TX BLOCCATA DA ISTANZA «" << who.toStdString () << "» (gruppo «" << m_nbmTxLockGroup.toStdString ()
                    << "», PID " << out.owner << ", ultimo battito " << out.ageTicks * 100 << " ms fa)");
          statusBar ()->showMessage (tr ("Tx blocked: the instance “%1” of the lock group “%2” is transmitting. "
                                         "Tx starts when it ends, if still in time, otherwise in the next Tx period.")
                                     .arg (who, m_nbmTxLockGroup), 8000);
        }
      m_nbmTxLockLastWarnMs = now;
    }
  m_nbmTxLockLastOwner = out.owner;
  m_nbmTxLockLastYield = out.yielded;
  return false;
}

// ogni 100 ms (guiUpdate) e a fine TX (stopTx2): battito finche' la TX (o la coda del PTT) e' in corso, poi libera.
// Il PTT si abbassa via CAT un poco dopo stopTx2 (comando alla radio nel suo thread): il gruppo resta nostro ancora
// 500 ms dopo la fine, cosi' l'altra istanza non alza il suo PTT mentre il nostro sta ancora scendendo.
// IC8TEM-Claude (11/12, revisione voce 212): e anche finche' la radio dice PTT ancora su (m_rigState, radio lenta o
// coda della CAT piena), ma al massimo 5 s: uno stato della radio rimasto «su» per sbaglio non tiene il gruppo per
// sempre. Conta come TX anche l'accordatore interno della radio (rigTuneTimer, Tune con la radio che accorda).
void MainWindow::nbmTxLockTick ()
{
  if (!m_nbmTxLock || !m_nbmTxLockHeld) return;
  bool const active = g_iptt == 1 || m_transmitting || m_tune || ptt0Timer.isActive () || rigTuneTimer.isActive ()
    || m_nbmTxLockFake;
  // orologio monotono (decimi): un salto dell'ora di Windows non allunga la coda
  quint32 const now = nbm::txlock::Shared::nowTicks () | 1u;   // mai 0 (0 = TX in corso)
  if (active) m_nbmTxLockIdleSinceMs = 0;
  else if (!m_nbmTxLockIdleSinceMs) m_nbmTxLockIdleSinceMs = now;
  constexpr quint32 kNbmTxLockTailTicks = 5;      // 500 ms
  constexpr quint32 kNbmTxLockRigPttTicks = 50;   // 5 s
  quint32 const idle = active ? 0u : quint32 (now - quint32 (m_nbmTxLockIdleSinceMs));
  if (active || idle < kNbmTxLockTailTicks || (m_rigState.ptt () && idle < kNbmTxLockRigPttTicks))
    {
      if (m_nbmTxLock->refresh ()) return;
      // il gruppo e' stato preso da un'altra istanza: succede solo se questa e' rimasta ferma oltre la scadenza
      // (20 s). Due TX insieme non devono esserci: questa si ferma.
      m_nbmTxLockHeld = false;
      LOG_WARN ("TX BLOCCATA DA ISTANZA: il gruppo «" << m_nbmTxLockGroup.toStdString ()
                << "» e' passato a un'altra istanza durante la TX (questa era ferma da oltre "
                << nbm::txlock::kExpireTicks / 10 << " s): TX fermata");
      statusBar ()->showMessage (tr ("Tx stopped: another instance of the lock group “%1” took over while this one was stuck.")
                                 .arg (m_nbmTxLockGroup), 10000);
      m_nbmTxLockIdleSinceMs = 0;
      if (!m_nbmTxLockFake && (g_iptt == 1 || m_transmitting || m_tune)) on_stopTxButton_clicked ();
      return;
    }
  m_nbmTxLock->release ();
  m_nbmTxLockHeld = false;
  m_nbmTxLockIdleSinceMs = 0;
}

void MainWindow::nbmTxLockShutdown ()
{
  m_nbmTxLockFake = false;
  delete m_nbmTxLock;   // il distruttore libera il gruppo se e' ancora nostro
  m_nbmTxLock = nullptr;
  m_nbmTxLockHeld = false;
}

void MainWindow::nbmTxLockDialog ()
{
  QDialog dlg {this};
  dlg.setWindowTitle (tr ("Lock TX between instances"));
  auto * lay = new QVBoxLayout {&dlg};
  auto * help = new QLabel {tr ("For two or more NBMODES instances (started with --rig-name) that share an antenna, an amplifier "
                                "or a band: an instance never starts transmitting while another instance of the same lock group "
                                "is transmitting. Turn it on in every instance that must take part. If an instance closes badly "
                                "the lock is released at once; if it hangs, after %1 s. Only on this PC, no network.")
                            .arg (nbm::txlock::kExpireTicks / 10)};
  help->setWordWrap (true);
  lay->addWidget (help);
  auto * on = new QCheckBox {tr ("Block TX if another instance is transmitting")};
  on->setChecked (m_nbmTxLockOn);
  lay->addWidget (on);
  auto * form = new QFormLayout;
  auto * group = new QLineEdit {m_nbmTxLockGroup};
  group->setMaxLength (40);
  group->setPlaceholderText (QStringLiteral ("antenna 1"));
  group->setToolTip (tr ("Only the instances with the same group block each other (capitals and spaces at the ends do not count)"));
  form->addRow (tr ("Lock group:"), group);
  lay->addLayout (form);
  auto * state = new QLabel;
  state->setWordWrap (true);
  lay->addWidget (state);
  auto * buttons = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel};
  lay->addWidget (buttons);
  connect (buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
  connect (buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

  // stato del gruppo scritto, ogni mezzo secondo: si osserva soltanto (l'osservatore non prende e non libera mai)
  std::unique_ptr<nbm::txlock::Shared> watch;
  auto refresh = [&] {
      auto const g = nbm::txlock::normalizeGroup (group->text ());
      if (!watch || watch->group () != g) watch.reset (new nbm::txlock::Shared {g, {}, true});
      auto const pid = watch->ok () ? watch->holderPid () : 0u;
      if (!watch->ok ())
        state->setText (tr ("Now: the lock is not available on this PC."));
      else if (!pid)
        state->setText (tr ("Now: no instance of the group “%1” is transmitting.").arg (g));
      else if (pid == nbm::txlock::Shared::myPid ())
        state->setText (tr ("Now: this instance is transmitting (group “%1”).").arg (g));
      else
        {
          auto who = watch->holderName ();
          if (who.isEmpty ()) who = QStringLiteral ("PID %1").arg (pid);
          state->setText (tr ("Now: “%1” is transmitting (group “%2”).").arg (who, g));
        }
    };
  QTimer poll;
  connect (&poll, &QTimer::timeout, &dlg, refresh);
  connect (group, &QLineEdit::textChanged, &dlg, refresh);
  poll.start (500);
  refresh ();
  if (dlg.exec () != QDialog::Accepted) return;
  m_nbmTxLockOn = on->isChecked ();
  m_nbmTxLockGroup = nbm::txlock::normalizeGroup (group->text ());
  m_settings->setValue (QStringLiteral ("NBM/TxLock/Enabled"), m_nbmTxLockOn);
  m_settings->setValue (QStringLiteral ("NBM/TxLock/Group"), m_nbmTxLockGroup);
  LOG_INFO ("OPZIONE blocco TX fra istanze: " << (m_nbmTxLockOn ? "acceso" : "spento")
            << ", gruppo «" << m_nbmTxLockGroup.toStdString () << "»");
}

void MainWindow::nbmTxLockSetup ()
{
  m_nbmTxLockOn = m_settings->value (QStringLiteral ("NBM/TxLock/Enabled"), false).toBool ();
  m_nbmTxLockGroup = nbm::txlock::normalizeGroup (m_settings->value (QStringLiteral ("NBM/TxLock/Group")).toString ());
  auto * act = new QAction {tr ("Lock TX between instances…"), this};
  act->setObjectName (QStringLiteral ("nbmActTxLock"));
  act->setToolTip (tr ("Instances of NBMODES of the same lock group never transmit at the same time"));
  connect (act, &QAction::triggered, this, [this] {nbmTxLockDialog ();});
  ui->menuTools->addAction (act);
  if (m_nbmTxLockOn)
    LOG_INFO ("Blocco TX fra istanze acceso, gruppo «" << m_nbmTxLockGroup.toStdString () << "»");

  // prove a vista, solo --test-mode, MAI con la TX: NBM_TEST_TXLOCK_HOLD=1 finge «sto trasmettendo» (prende il
  // gruppo e fa il battito, senza PTT ne' audio); NBM_TEST_TXLOCK_TRY=<s> ogni <s> secondi chiede nbmTxLockOk come
  // farebbe la TX all'avvio, senza trasmettere (se il gruppo e' libero lo rilascia subito). NBM_TEST_TXLOCK_GROUP
  // sceglie il gruppo. Le impostazioni salvate non cambiano.
  if (!QStandardPaths::isTestModeEnabled ()) return;
  bool const hold = qEnvironmentVariableIsSet ("NBM_TEST_TXLOCK_HOLD");
  int const trySec = qEnvironmentVariableIntValue ("NBM_TEST_TXLOCK_TRY");
  if (!hold && trySec <= 0) return;
  m_nbmTxLockOn = true;
  if (qEnvironmentVariableIsSet ("NBM_TEST_TXLOCK_GROUP"))
    m_nbmTxLockGroup = nbm::txlock::normalizeGroup (qEnvironmentVariable ("NBM_TEST_TXLOCK_GROUP"));
  if (hold)
    QTimer::singleShot (3000, this, [this] {
        if (!nbmTxLockOk ()) return;
        m_nbmTxLockFake = true;   // nbmTxLockTick fa il battito come durante una TX vera
        LOG_INFO ("voce 212, prova: finto «sto trasmettendo» nel gruppo «" << m_nbmTxLockGroup.toStdString ()
                  << "» (niente PTT, niente audio)");
      });
  if (trySec > 0)
    {
      auto * t = new QTimer {this};
      connect (t, &QTimer::timeout, this, [this] {
          if (m_nbmTxLockFake) return;
          if (nbmTxLockOk ())
            {
              LOG_INFO ("voce 212, prova: gruppo libero, la TX sarebbe partita (niente TX: si rilascia)");
              nbmTxLockTick ();   // niente TX in corso: il gruppo si libera dopo la coda di 500 ms (guiUpdate)
            }
        });
      t->start (trySec * 1000);
    }
}
