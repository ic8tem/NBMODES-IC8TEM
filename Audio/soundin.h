// -*- Mode: C++ -*-
#ifndef SOUNDIN_H__
#define SOUNDIN_H__

#include <optional>
#include <QString>
#include <QDateTime>
#include <QScopedPointer>
#include <QPointer>
#include <QAudioDeviceInfo>
#include <QAudioInput>

#include "Audio/AudioInputSource.hpp"

class QAudioInput;

// Gets audio data from sound sample source and passes it to a sink device
class SoundInput
  final : public AudioInputSource
{
  Q_OBJECT;

public:
  SoundInput (QObject * parent = nullptr)
    : AudioInputSource {parent}
  {
  }

  ~SoundInput () override;

  // sink must exist from the start call until the next start call or
  // stop call
  Q_SLOT void start(QAudioDeviceInfo const&, int framesPerBuffer, AudioDevice * sink, unsigned downSampleFactor, AudioDevice::Channel = AudioDevice::Mono) override;
  Q_SLOT void suspend () override;
  Q_SLOT void resume () override;
  Q_SLOT void stop () override;
  Q_SLOT void reset (bool report_dropped_frames) override;

private:
  friend class TestSoundInput;

  // used internally
  Q_SLOT void handleStateChanged (QAudio::State);

  bool checkStream ();
  qint64 updateInputTiming (qint64 elapsed, qint64 processed);   // voce 731
  bool dropLostCard ();   // IC8TEM-Claude (22/12, voce 551): scheda sparita (Mac), stream chiuso senza aspettarla
  void updateStreamInterruption (QAudio::State, QAudio::Error);
  void publishStreamDescriptor ();

  QScopedPointer<QAudioInput> m_stream;
  QPointer<AudioDevice> m_sink;
  std::optional<qint64> m_lastInputOffsetUsecs;   // voce 731
  QAudio::Error m_lastStreamError {QAudio::NoError};
  bool m_interruptionReported {false};
  bool m_destroying {false};

  // IC8TEM-Claude (22/12, voce 551, terza revisione): ultimo start (), per riaprire in resume () uno stream che suspend ()
  // ha dovuto chiudere (dropLostCard)
  QAudioDeviceInfo m_lastDevice;
  int m_lastFrames {-1};
  unsigned m_lastDownSample {4};
  AudioDevice::Channel m_lastChannel {AudioDevice::Mono};
  bool m_reopenOnResume {false};
};

#endif
