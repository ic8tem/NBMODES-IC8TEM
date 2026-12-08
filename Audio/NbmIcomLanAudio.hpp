// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (voce 68): audio Icom LAN a 48 kHz. Con la radio "Icom LAN" e «Audio in rete»
// (nbm::icomlan::audioRouted) la ricezione arriva dal flusso 50003 e la trasmissione ci va;
// altrimenti tutto passa, come prima, a SdrAudioInput (scheda audio o SDR) e a SoundOutput.
#ifndef NBM_ICOM_LAN_AUDIO_HPP
#define NBM_ICOM_LAN_AUDIO_HPP

#include "Audio/AudioOutputSink.hpp"
#include "Audio/NbmSdrInput.hpp"

#include <QElapsedTimer>
#include <QPointer>

class AudioDevice;
class QTimer;
class SoundOutput;

namespace nbm
{
  // ricezione: sottoclasse di SdrAudioInput, cosi' la finestra principale la tratta come prima
  class IcomLanAudioInput final
    : public SdrAudioInput
  {
    Q_OBJECT

  public:
    explicit IcomLanAudioInput (QObject * parent = nullptr);

    Q_SLOT void start (QAudioDeviceInfo const&, int framesPerBuffer,
                       AudioDevice * sink, unsigned downSampleFactor,
                       AudioDevice::Channel = AudioDevice::Mono) override;
    Q_SLOT void suspend () override;
    Q_SLOT void resume () override;
    Q_SLOT void stop () override;
    Q_SLOT void reset (bool reportDroppedFrames) override;

  private:
    void pump ();

    QTimer * timer_;
    QPointer<AudioDevice> sink_;
    bool lan_ {false};
    bool suspended_ {false};
    qint64 frames_ {0};
  };

  // trasmissione: avvolge SoundOutput e, in rete, legge il modulatore in tempo reale
  class IcomLanAudioOutput final
    : public AudioOutputSink
  {
    Q_OBJECT

  public:
    explicit IcomLanAudioOutput (QObject * parent = nullptr);

    int bufferSize () const override;
    int unplayedBufferBytes () const override;

    Q_SLOT void setFormat (QAudioDeviceInfo const&, unsigned channels, int frames_buffered = 0) override;
    Q_SLOT void restart (QIODevice *, TxEvidence::TxPlaybackContext, qint64 period_offset_ms = -1) override;
    Q_SLOT void suspend () override;
    Q_SLOT void resume () override;
    Q_SLOT void reset () override;
    Q_SLOT void stop () override;
    Q_SLOT void setAttenuation (qreal) override;
    Q_SLOT void resetAttenuation () override;

  private:
    void pull ();
    void finish ();

    SoundOutput * inner_;
    QTimer * timer_;
    QPointer<QIODevice> source_;
    QElapsedTimer clock_;
    bool lan_ {false};
    bool active_ {false};
    bool suspended_ {false};
    qint64 pulled_ {0};
    qint64 pausedMs_ {0};
    qint64 pauseStart_ {0};
    int bytesPerFrame_ {2};
    int sampleOffset_ {0};
    qreal volume_ {1.};
  };
}

#endif
