#include "soundin.h"

#include <cstdlib>
#include <cmath>
#include <iomanip>
#include <QAudioDeviceInfo>
#include <QAudioFormat>
#include <QAudioInput>
#include <QSysInfo>
#include <QThread>
#include <QDebug>

#include "Logger.hpp"
#include "widgets/NbmAudioStall.hpp"   // IC8TEM-Claude (22/12, voce 551)

#include "moc_soundin.cpp"

void SoundInput::updateStreamInterruption (QAudio::State state, QAudio::Error error)
{
  bool interrupted = state == QAudio::IdleState || state == QAudio::SuspendedState;
#if QT_VERSION >= QT_VERSION_CHECK (5, 10, 0)
  interrupted = interrupted || state == QAudio::InterruptedState;
#endif
  bool const newError = error != QAudio::NoError && error != m_lastStreamError;
  if (interrupted || newError)
    {
      if (!m_interruptionReported && m_sink) m_sink->inputInterrupted ();
      m_interruptionReported = true;
    }
  else if (state == QAudio::ActiveState)
    {
      m_interruptionReported = false;
    }
  // CoreAudio can retain UnderrunError after Active resumes; only a new error or interruption ends reception.
  m_lastStreamError = error;
}

bool SoundInput::checkStream ()
{
  bool result (false);
  if (m_stream)
    {
      updateStreamInterruption (m_stream->state (), m_stream->error ());
      switch (m_stream->error ())
        {
        case QAudio::OpenError:
          if (!m_destroying) clearStreamDescriptor ();
          LOG_ERROR ("Audio input: An error opening the audio input device has occurred.");
          Q_EMIT error (tr ("An error opening the audio input device has occurred."));
          break;

        case QAudio::IOError:
          if (!m_destroying) clearStreamDescriptor ();
          LOG_ERROR ("Audio input: An error occurred during read from the audio input device.");
          Q_EMIT error (tr ("An error occurred during read from the audio input device."));
          break;

        case QAudio::FatalError:
          if (!m_destroying) clearStreamDescriptor ();
          LOG_ERROR ("Audio input: Non-recoverable error, audio input device not usable at this time.");
          Q_EMIT error (tr ("Non-recoverable error, audio input device not usable at this time."));
          break;

        case QAudio::UnderrunError:
          result = true;
          break;
        case QAudio::NoError:
          result = true;
          break;
        }
    }
  return result;
}

// IC8TEM-Claude (22/12, voce 551): vedi nbm::audiostall::stopWaitsForCard. Vero = la scheda non consegna piu' niente (o non
// si puo' sapere: anello pieno) e lo stream e' gia' stato chiuso: non si puo' chiamare stop () ne' start (), sul Mac
// aspetterebbero per sempre
bool SoundInput::dropLostCard ()
{
  if (!nbm::audiostall::stopWaitsForCard () || !m_stream || QAudio::StoppedState == m_stream->state ()) return false;
  bool const full = nbm::audiostall::ringIsFull (m_stream->bytesReady (), m_stream->bufferSize ());
  if (nbm::audiostall::cardAnswers ([this] {return m_stream->processedUSecs ();},
                                    [] (int ms) {QThread::msleep (static_cast<unsigned long> (ms));}, full)) return false;
  if (full)
    LOG_INFO ("Audio input: the audio thread is late and the capture buffer is full, stream closed to be opened again");
  else
    LOG_WARN ("Audio input: the sound card has stopped answering (unplugged, or gone after a sleep), closed without waiting for it");
  m_stream.reset ();
  return true;
}

void SoundInput::publishStreamDescriptor ()
{
  if (!m_stream)
    {
      return;
    }

  auto descriptor = audioStreamDescriptorFromQAudioFormat (m_stream->format ());
  if (descriptor.isValid ())
    {
      descriptor.clock_domain =
        AudioStreamDescriptor::ClockDomain::DeviceClock;
      descriptor.timing_evidence =
        AudioStreamDescriptor::TimingEvidence::PositionCountable;
      descriptor.can_report_discontinuities = false;
      setStreamDescriptor (descriptor);
    }
  else
    {
      LOG_WARN ("Opened input audio stream has an unrecognized format");
    }
}

void SoundInput::start(QAudioDeviceInfo const& device, int framesPerBuffer, AudioDevice * sink
                       , unsigned downSampleFactor, AudioDevice::Channel channel)
{
  Q_ASSERT (sink);

  stop ();
  m_lastDevice = device;   // voce 551: vedi resume ()
  m_lastFrames = framesPerBuffer;
  m_lastDownSample = downSampleFactor;
  m_lastChannel = channel;

  if (device.isNull ())
    {
      // NBMODES: prima si tornava indietro in silenzio e la ricezione restava muta
      // il riquadro rosso della finestra principale avvisa dopo 10 s senza audio
      LOG_ERROR ("Audio input: no sound card selected, or the selected one is not there (device is null), receive audio not started");
      return;
    }

  m_sink = sink;

  QAudioFormat format (device.preferredFormat());
//  qDebug () << "Preferred audio input format:" << format;
  format.setChannelCount (AudioDevice::Mono == channel ? 1 : 2);
  format.setCodec ("audio/pcm");
  format.setSampleRate (12000 * downSampleFactor);
  format.setSampleType (QAudioFormat::SignedInt);
  format.setSampleSize (16);
  format.setByteOrder (QAudioFormat::Endian (QSysInfo::ByteOrder));
  if (!format.isValid ())
    {
      Q_EMIT error (tr ("Requested input audio format is not valid."));
      return;
    }
  else if (!device.isFormatSupported (format))
    {
//      qDebug () << "Nearest supported audio format:" << device.nearestFormat (format);
      LOG_ERROR ("Audio input: format not supported by \"" << device.deviceName ().toStdString ()
                 << "\" (" << format.sampleRate () << " Hz, " << format.channelCount () << " ch)");
      Q_EMIT error (tr ("Requested input audio format is not supported on device."));
      return;
    }
  // qDebug () << "Selected audio input format:" << format;

  LOG_INFO ("Audio input: opening \"" << device.deviceName ().toStdString () << "\" "
            << format.sampleRate () << " Hz, " << format.channelCount () << " ch, channel "
            << AudioDevice::toString (channel));
  m_stream.reset (new QAudioInput {device, format});
  if (!checkStream ())
    {
      return;
    }

  connect (m_stream.data(), &QAudioInput::stateChanged, this, &SoundInput::handleStateChanged);
  connect (m_stream.data(), &QAudioInput::notify, [this] () {checkStream ();});

  //qDebug () << "SoundIn default buffer size (bytes):" << m_stream->bufferSize () << "period size:" << m_stream->periodSize ();
  // the Windows MME version of QAudioInput uses 1/5 of the buffer
  // size for period size other platforms seem to optimize themselves
  if (framesPerBuffer > 0)
    {
      m_stream->setBufferSize (m_stream->format ().bytesForFrames (framesPerBuffer));
    }
  if (m_sink->initialize (QIODevice::WriteOnly, channel))
    {
      m_stream->start (sink);
      auto const stream_ok = checkStream ();
      if (stream_ok)
        {
          publishStreamDescriptor ();
        }
//      LOG_DEBUG ("Selected buffer size (bytes): " << m_stream->bufferSize () << " period size: " << m_stream->periodSize ());
    }
  else
    {
      Q_EMIT error (tr ("Failed to initialize audio sink device"));
    }
}

void SoundInput::suspend ()
{
  if (dropLostCard ())
    {
      stop ();   // voce 551: niente da sospendere
      // terza revisione: poteva essere viva (Mac carico, o scheda lenta a partire): la riapre resume (). Se e' sparita
      // davvero lo dice l'errore di apertura, e la serie ogni 5 s la cerca per nome
      m_reopenOnResume = true;
      return;
    }
  m_lastInputOffsetUsecs.reset ();
  if (m_stream)
    {
//      m_stream->suspend ();
      m_stream->stop();  // better stop and restart audio (fixes issues on Linux and macOS)
      checkStream ();
    }
  if (m_sink) m_sink->finishInput ();
}

void SoundInput::resume ()
{
//  qDebug() << "Resume" << fmod(0.001*QDateTime::currentMSecsSinceEpoch(),6.0);
  if (m_sink)
    {
      m_sink->reset ();
    }

  // voce 551: stream chiuso qui (start () qui sotto aspetterebbe la scheda) o in suspend (): si apre da capo
  if (dropLostCard () || m_reopenOnResume)
    {
      if (m_sink) start (m_lastDevice, m_lastFrames, m_sink, m_lastDownSample, m_lastChannel);
      else stop ();
      return;
    }
  if (m_stream)
    {
      // IC8TEM-Claude (22/12, voce 571): stream fermo per un errore, per esempio il cavo staccato. start () lo riaprirebbe, su
      // Windows per numero, che puo' essere ormai di un'altra scheda. La finestra principale ha avuto l'errore e la cerca per nome
      auto const failure = m_stream->error ();
      if (QAudio::NoError != failure && QAudio::UnderrunError != failure) return;
//      m_stream->resume ();
      m_lastInputOffsetUsecs.reset ();
      m_stream->start (m_sink);  // better stop and restart audio (fixes issues on Linux and macOS)
      if (checkStream ())
        {
          publishStreamDescriptor ();
        }
    }
}

void SoundInput::handleStateChanged (QAudio::State newState)
{
  if (m_stream) updateStreamInterruption (newState, m_stream->error ());
  switch (newState)
    {
    case QAudio::IdleState:
      Q_EMIT status (tr ("Idle"));
      break;

    case QAudio::ActiveState:
      reset (false);
      Q_EMIT status (tr ("Receiving"));
      break;

    case QAudio::SuspendedState:
      Q_EMIT status (tr ("Suspended"));
      break;

#if QT_VERSION >= QT_VERSION_CHECK (5, 10, 0)
    case QAudio::InterruptedState:
      Q_EMIT status (tr ("Interrupted"));
      break;
#endif

    case QAudio::StoppedState:
      m_lastInputOffsetUsecs.reset ();
      if (!checkStream ())
        {
          Q_EMIT status (tr ("Error"));
        }
      else
        {
          Q_EMIT status (tr ("Stopped"));
        }
      break;
    }
}

// IC8TEM-Claude (23/12, voce 731, da WSJT-X e25fc6011): di quanto e' cambiato il ritardo della scheda dall'ultima volta. Prima un
// giro sommava 24 ore finche' i due orologi non si avvicinavano: con un conteggio sbagliato (zero, o l'altro avanti di
// mezza giornata) non finiva piu' e il filo dell'audio restava fermo. Se non tornano si riparte da capo
qint64 SoundInput::updateInputTiming (qint64 elapsed, qint64 processed)
{
  if (elapsed < 0 || processed <= 0)
    {
      m_lastInputOffsetUsecs.reset ();
      return 0;
    }

  constexpr qint64 day = 86400000000LL;
  auto offset = elapsed - processed;
  // QAudioInput::elapsedUSecs () torna a zero ogni 24 ore
  if (offset < -day / 2)
    {
      offset %= day;
      if (offset < -day / 2) offset += day;
    }
  if (std::abs (offset) > day / 2)
    {
      m_lastInputOffsetUsecs.reset ();
      return 0;
    }

  auto const change = offset - m_lastInputOffsetUsecs.value_or (offset);   // la prima volta il ritardo non si sa ancora
  m_lastInputOffsetUsecs = offset;
  return change;
}

void SoundInput::reset (bool report_dropped_frames)
{
  if (!m_stream || QAudio::StoppedState == m_stream->state ()) return;

  auto const elapsed = m_stream->elapsedUSecs ();
  auto const processed = m_stream->processedUSecs ();
  auto const lost_usec = updateInputTiming (elapsed, processed);
  if (report_dropped_frames && std::abs (lost_usec) > 5 * 48000)
    {
      LOG_ERROR ("Detected excessive dropped audio source samples: "
                 << lost_usec * m_stream->format ().sampleRate () / 1000000
                 << " (" << std::setprecision (4) << lost_usec / 1.e6 << " S)");
    }
}

void SoundInput::stop()
{
  m_lastInputOffsetUsecs.reset ();
  if (!dropLostCard () && m_stream)   // voce 551
    {
      m_stream->stop ();
    }
  if (m_sink) m_sink->finishInput ();
  m_stream.reset ();
  m_reopenOnResume = false;
  m_lastStreamError = QAudio::NoError;
  m_interruptionReported = false;
  if (!m_destroying) clearStreamDescriptor ();
}

SoundInput::~SoundInput ()
{
  m_destroying = true;
  stop ();
}
