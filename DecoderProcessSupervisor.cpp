// SPDX-License-Identifier: GPL-3.0-or-later
#include "DecoderProcessSupervisor.hpp"

#include <algorithm>
#include <utility>

#include <QIODevice>

#include "widgets/NbmDecoderRestart.hpp"

#ifdef Q_OS_WIN
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

DecoderProcessSupervisor::DecoderProcessSupervisor (Transport& transport,
                                                    DecoderDiagnostics::LineSink sink,
                                                    QObject * parent)
  : QObject {parent}
  , m_transport {transport}
  , m_diagnostics {std::move (sink)}
{
  connect (&m_process, &QProcess::started, this, &DecoderProcessSupervisor::processStarted);
  connect (&m_process, &QProcess::readyReadStandardOutput,
           this, &DecoderProcessSupervisor::outputAvailable);
  connect (&m_process, &QProcess::readyReadStandardError, this, [this] {
      drainDiagnostics (false);
    });
#if QT_VERSION < QT_VERSION_CHECK (5, 6, 0)
  connect (&m_process, static_cast<void (QProcess::*) (QProcess::ProcessError)> (&QProcess::error),
           this, [this] (QProcess::ProcessError error) {processError (error);});
#else
  connect (&m_process, &QProcess::errorOccurred,
           this, [this] (QProcess::ProcessError error) {processError (error);});
#endif
  connect (&m_process, static_cast<void (QProcess::*) (int, QProcess::ExitStatus)> (&QProcess::finished),
           this, [this] (int exitCode, QProcess::ExitStatus status) {
             processFinished (exitCode, status);
           });

  m_shutdownTimer.setSingleShot (true);
  connect (&m_shutdownTimer, &QTimer::timeout, this, [this] {
      if (Phase::StopRequested != m_phase
          || QProcess::NotRunning == m_process.state ()) return;
      m_phase = Phase::Terminating;
      m_process.terminate ();
      m_terminateTimer.start (1000);
    });
  m_terminateTimer.setSingleShot (true);
  connect (&m_terminateTimer, &QTimer::timeout, this, [this] {
      if (Phase::Terminating != m_phase
          || QProcess::NotRunning == m_process.state ()) return;
      m_phase = Phase::Killing;
      m_process.kill ();
      m_killExtraWaits = 0;   // voce 487
      m_killTimer.start (2000);
    });
  m_killTimer.setSingleShot (true);
  connect (&m_killTimer, &QTimer::timeout, this, [this] {
      if (Phase::Killing != m_phase
          || QProcess::NotRunning == m_process.state ()) return;
      // IC8TEM-Claude (6/12, IC8TEM: «perche' accade questo?», log del 6/12 21:05 UTC): con l'interfaccia
      // occupata (molti ricalcoli della disposizione) il segnale di fine del processo ucciso puo' arrivare dopo
      // questo timer: «Non e' stato possibile arrestare il sottoprocesso» e chiusura del programma mentre il
      // decoder nuovo partiva gia'. Prima di arrendersi si aspetta ancora fino a 5 s la fine vera; se arriva,
      // processFinished avvia il sostituto come sempre.
      // IC8TEM-Claude (17/12, voce 487, IC8TEM: «cerca prima eventuali fonti di blocco del programma»): l'attesa era
      // waitForFinished (5000), che ferma la finestra fino a 5 s (orologio, cascata, clic). Ora si riguarda ogni
      // 500 ms fino agli stessi 5 s, con la finestra viva: la fine del processo arriva da sola a processFinished
      if (m_process.waitForFinished (0) || QProcess::NotRunning == m_process.state ()) return;
      if (Phase::Killing != m_phase) return;
      if (m_killExtraWaits < 10)
        {
          ++m_killExtraWaits;
          m_killTimer.start (500);
          return;
        }
      // IC8TEM-Claude (1/1/2027, voce 929): Failed e non piu' Killing, se no nessun altro riavvio sarebbe possibile
      // (restartInProgress). Il prossimo restart () riprova a fermarlo, o riparte subito se nel frattempo e' finito
      m_phase = Phase::Failed;
      Q_EMIT failed (failure (DecoderBackend::Failure::Kind::StopFailed));
    });
  m_startTimer.setSingleShot (true);
  connect (&m_startTimer, &QTimer::timeout, this, [this] {
      if (!starting ()) return;
      // A GUI stall can delay stdout notification past the handshake deadline.
      m_process.waitForReadyRead (0);
      if (m_process.bytesAvailable ()) Q_EMIT outputAvailable ();
      if (!starting ()) return;
      // IC8TEM-Claude (9/12, voce 89, voci 6 e 8 con la CPU al 100 %): il decoder vivo ma non ancora pronto
      // non si da' per perso dopo 5 s; si aspetta ancora fino a m_startLimitMs. Un decoder che esce o non parte
      // fallisce subito come prima (processFinished, processError).
      auto const waited = m_startClock.elapsed ();
      auto const limit = currentStartLimit ();   // voce 551
      if (QProcess::NotRunning != m_process.state () && waited + 100 < limit)
        {
          drainDiagnostics (false);
          m_diagnostics.append (QByteArrayLiteral ("NBMODES: decoder non ancora pronto dopo ")
                                + QByteArray::number (int ((waited + 500) / 1000))
                                + QByteArrayLiteral (" s (PC carico?): attesa prolungata\n"));
          m_startTimer.start (int (std::min<qint64> (kStartStepMs, limit - waited)));
          return;
        }
      ++m_startTimeouts;
      failStartup (DecoderBackend::Failure::Kind::StartTimeout);
    });
}

DecoderProcessSupervisor::~DecoderProcessSupervisor ()
{
  // The process is destroyed after the members its handlers use.
  disconnect (&m_process, nullptr, this, nullptr);
}

void DecoderProcessSupervisor::start ()
{
  launch ();
}

void DecoderProcessSupervisor::launch ()
{
  m_phase = restartInProgress () ? Phase::ReplacementStarting : Phase::InitialStarting;
  m_transport.prepareStart ();
  m_diagnostics.reset ();
  auto const command = m_transport.command ();
  m_process.setProcessEnvironment (command.environment);
#ifdef Q_OS_WIN
  // IC8TEM-Claude (18/12, voce 496, IC8TEM: «Riavvio da solo»): il figlio eredita la modalita' d'errore al momento della
  // creazione. Senza SEM_NOGPFAULTERRORBOX un crash del decoder apre la finestra «ha smesso di funzionare» di Windows
  // (anche su Windows 7) e il processo resta vivo finche' qualcuno non la chiude: la decodifica ferma e nessun riavvio.
  // Come per Decodium in mainwindow_late.cpp: solo per questo avvio
  UINT const oldErrMode = ::SetErrorMode (0);
  ::SetErrorMode (oldErrMode | SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
#endif
  m_process.start (command.program, command.arguments,
                   QIODevice::ReadWrite | QIODevice::Unbuffered);
#ifdef Q_OS_WIN
  ::SetErrorMode (oldErrMode);
#endif
  m_startClock.start ();
  m_startTimer.start (kStartStepMs);
  Q_EMIT launched ();
}

void DecoderProcessSupervisor::restart ()
{
  m_phase = Phase::StopRequested;
  Q_EMIT restartInitiated ();
  m_transport.requestStop ();

  if (QProcess::NotRunning == m_process.state ())
    {
      if (!m_transport.prepareReplacement ())
        {
          m_phase = Phase::Failed;   // voce 929: si puo' riprovare
          Q_EMIT failed (failure (DecoderBackend::Failure::Kind::StateUnavailable));
          return;
        }
      launch ();
      return;
    }
  m_shutdownTimer.start (250);
}

void DecoderProcessSupervisor::markReady ()
{
  m_startTimer.stop ();
  m_startTimeouts = 0;
  m_phase = Phase::Ready;
  Q_EMIT becameReady ();
}

int DecoderProcessSupervisor::currentStartLimit () const
{
  return nbm::decrestart::startLimitMs (m_startLimitMs, m_startTimeouts);
}

void DecoderProcessSupervisor::failStartup (DecoderBackend::Failure::Kind kind,
                                            QString const& reason, int code)
{
  if (stopped ()) return;
  m_startTimer.stop ();
  m_phase = Phase::Failed;
  m_transport.startupFailed ();
  Q_EMIT failed (failure (kind, reason, code));
}

void DecoderProcessSupervisor::prepareForClose ()
{
  m_phase = Phase::Closing;
  m_shutdownTimer.stop ();
  m_terminateTimer.stop ();
  m_killTimer.stop ();
  m_startTimer.stop ();
}

void DecoderProcessSupervisor::shutdownAtClose ()
{
  m_transport.requestStop ();
  if (m_process.state () != QProcess::NotRunning) {
    if (!m_process.waitForFinished (5000)) {
      m_process.terminate ();
      if (!m_process.waitForFinished (1000)) {
        m_process.kill ();
        m_process.waitForFinished (1000);
      }
    }
  }
  m_process.close ();
}

bool DecoderProcessSupervisor::starting () const
{
  return Phase::InitialStarting == m_phase || Phase::ReplacementStarting == m_phase;
}

bool DecoderProcessSupervisor::restartInProgress () const
{
  return Phase::StopRequested == m_phase
    || Phase::Terminating == m_phase
    || Phase::Killing == m_phase
    || Phase::ReplacementStarting == m_phase;
}

bool DecoderProcessSupervisor::stopped () const
{
  return Phase::Failed == m_phase || Phase::Closing == m_phase;
}

bool DecoderProcessSupervisor::running () const
{
  return QProcess::Running == m_process.state ();
}

QIODevice& DecoderProcessSupervisor::channel ()
{
  return m_process;
}

QIODevice const& DecoderProcessSupervisor::channel () const
{
  return m_process;
}

QString DecoderProcessSupervisor::failureDetail (QString const& reason)
{
  drainDiagnostics (true);
  auto const& diagnostic = m_diagnostics.tail ();
  return diagnostic.isEmpty () ? reason : reason + "\n\n" + QString::fromLocal8Bit (diagnostic);
}

QByteArray DecoderProcessSupervisor::diagnosticsTail ()
{
  drainDiagnostics (true);
  return m_diagnostics.tail ();
}

void DecoderProcessSupervisor::processError (QProcess::ProcessError error)
{
  if (stopped ()) return;
  // IC8TEM-Claude (18/12, voce 496 pezzo 4, revisione): un crash durante l'avvio (anche l'uscita del caricatore di
  // Windows per una DLL che manca, 0xC0000135, che Qt conta come crash) arriva prima qui (Crashed) e poi in
  // processFinished: lo riporta solo processFinished, come StartExit con il codice vero, cosi' la finestra distingue
  // la DLL mancante (popup) da un crash qualsiasi (riprove del pezzo 1). StartError resta per FailedToStart e simili
  if (starting () && QProcess::Crashed == error) return;
  if (starting ())
    {
      failStartup (DecoderBackend::Failure::Kind::StartError, m_process.errorString ());
      return;
    }
  if ((Phase::StopRequested == m_phase
       || Phase::Terminating == m_phase
       || Phase::Killing == m_phase)
      && QProcess::Crashed == error) return;
  // IC8TEM-Claude (18/12, voce 496, IC8TEM: «Riavvio da solo»): un crash del decoder gia' pronto arriva due volte, prima
  // qui (Crashed, processo ancora «Running») e subito dopo in processFinished (Exit con crashed). Prima era una
  // ProcessError (messaggio e chiusura del programma); ora lo riporta solo processFinished, cosi' la finestra lo riavvia
  // una volta sola e lo conta una volta sola
  if (Phase::Ready == m_phase && QProcess::Crashed == error) return;
  Q_EMIT failed (failure (DecoderBackend::Failure::Kind::ProcessError, m_process.errorString ()));
}

void DecoderProcessSupervisor::processFinished (int exitCode, QProcess::ExitStatus status)
{
  drainDiagnostics (true);
  if (stopped ()) return;
  if (starting ())
    {
      Q_EMIT outputAvailable ();
      failStartup (DecoderBackend::Failure::Kind::StartExit, {}, exitCode);
      return;
    }
  if (restartInProgress ())
    {
      m_shutdownTimer.stop ();
      m_terminateTimer.stop ();
      m_killTimer.stop ();
      m_startTimer.stop ();
      m_process.readAllStandardOutput ();
      if (!m_transport.prepareReplacement ())
        {
          m_phase = Phase::Failed;   // voce 929
          Q_EMIT failed (failure (DecoderBackend::Failure::Kind::StateUnavailable));
          return;
        }
      launch ();
      return;
    }
  Q_EMIT failed (failure (DecoderBackend::Failure::Kind::Exit, {}, exitCode,
                          QProcess::NormalExit != status));
}

void DecoderProcessSupervisor::drainDiagnostics (bool final)
{
  m_diagnostics.append (m_process.readAllStandardError ());
  if (final) m_diagnostics.finish ();
}

DecoderBackend::Failure DecoderProcessSupervisor::failure (DecoderBackend::Failure::Kind kind,
                                                           QString const& reason,
                                                           int code, bool crashed) const
{
  return {kind, reason, code, crashed, m_process.program (), m_process.arguments ()};
}
