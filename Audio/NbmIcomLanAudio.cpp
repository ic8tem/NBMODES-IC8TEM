// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (voce 68): audio Icom LAN. Vedi NbmIcomLanAudio.hpp.
#include "NbmIcomLanAudio.hpp"

#include <QIODevice>
#include <QTimer>
#include <QtMath>

#include <algorithm>
#include <cstring>
#include <vector>

#include "Audio/AudioDevice.hpp"
#include "Audio/NbmIcomLan.hpp"
#include "Audio/soundout.h"
#include "Logger.hpp"
#include "widgets/NbmKeychain.hpp"

#include "moc_NbmIcomLanAudio.cpp"

namespace
{
  int const leadSamples = 4800;          // 100 ms letti in anticipo dal modulatore

  // la password Icom LAN va nel portachiavi di sistema come gli altri invii del log
  struct RegisterKeychain
  {
    RegisterKeychain ()
    {
      nbm::icomlan::setSecretStore (
        [] (QString const& service, QString const& account) {return nbm::keychain::load (service, account);},
        [] (QString const& service, QString const& account, QString const& secret) {
          return nbm::keychain::store (service, account, secret);
        });
    }
  } const registerKeychain;
}

namespace nbm
{
  // ---------------------------------------------------------------- ricezione
  IcomLanAudioInput::IcomLanAudioInput (QObject * parent)
    : SdrAudioInput {parent}
    , timer_ {new QTimer {this}}
  {
    timer_->setTimerType (Qt::PreciseTimer);
    timer_->setInterval (20);
    connect (timer_, &QTimer::timeout, this, &IcomLanAudioInput::pump);
  }

  void IcomLanAudioInput::start (QAudioDeviceInfo const& device, int framesPerBuffer,
                                 AudioDevice * sink, unsigned downSampleFactor,
                                 AudioDevice::Channel channel)
  {
    timer_->stop ();
    lan_ = icomlan::audioRouted ();
    if (!lan_)
      {
        sink_ = nullptr;
        SdrAudioInput::start (device, framesPerBuffer, sink, downSampleFactor, channel);
        return;
      }
    SdrAudioInput::stop ();                   // scheda audio e SDR fermi
    if (downSampleFactor != 4)
      {
        Q_EMIT error (tr ("Icom LAN audio needs the 48 kHz audio path (downsample factor 4)."));
        return;
      }
    if (!sink || !sink->initialize (QIODevice::WriteOnly, AudioDevice::Mono))
      {
        Q_EMIT error (tr ("Failed to initialize audio sink device"));
        return;
      }
    sink_ = sink;
    suspended_ = false;
    frames_ = 0;
    IcomLanSession::instance ().core ()->clearRxAudio ();
    AudioStreamDescriptor d;
    d.sample_rate_hz = icomlan::sampleRate;
    d.sample_encoding = AudioStreamDescriptor::SampleEncoding::SignedInteger;
    d.sample_size_bits = 16;
    d.byte_order = AudioStreamDescriptor::ByteOrder::LittleEndian;
    d.channel_count = 1;
    d.channel_layout = AudioStreamDescriptor::ChannelLayout::Mono;
    d.clock_domain = AudioStreamDescriptor::ClockDomain::SystemClock;
    d.timing_evidence = AudioStreamDescriptor::TimingEvidence::CaptureTimeAnchored;
    setStreamDescriptor (d);
    timer_->start ();
    LOG_INFO ("Icom LAN: audio RX a 48 kHz dalla radio");
    Q_EMIT status (tr ("Icom LAN audio: 48 kHz from the radio"));
  }

  void IcomLanAudioInput::pump ()
  {
    std::vector<qint16> buf (48000);
    int const n = IcomLanSession::instance ().core ()->readRxAudio (buf.data (), int (buf.size ()));
    if (n <= 0 || !sink_ || suspended_) return;
    sink_->write (reinterpret_cast<char const *> (buf.data ()), qint64 (n) * qint64 (sizeof (qint16)));
    frames_ += n;
  }

  void IcomLanAudioInput::suspend ()
  {
    if (!lan_) {SdrAudioInput::suspend (); return;}
    suspended_ = true;
    if (sink_) sink_->finishInput ();
  }

  void IcomLanAudioInput::resume ()
  {
    if (!lan_) {SdrAudioInput::resume (); return;}
    IcomLanSession::instance ().core ()->clearRxAudio ();
    if (sink_) sink_->reset ();
    suspended_ = false;
  }

  void IcomLanAudioInput::stop ()
  {
    if (!lan_) {SdrAudioInput::stop (); return;}
    timer_->stop ();
    if (sink_) sink_->finishInput ();
    sink_ = nullptr;
    lan_ = false;
    clearStreamDescriptor ();
    LOG_INFO ("Icom LAN: audio RX fermo, " << frames_ << " campioni scritti");
  }

  void IcomLanAudioInput::reset (bool reportDroppedFrames)
  {
    if (!lan_) {SdrAudioInput::reset (reportDroppedFrames); return;}
    IcomLanSession::instance ().core ()->clearRxAudio ();
  }

  // ---------------------------------------------------------------- trasmissione
  IcomLanAudioOutput::IcomLanAudioOutput (QObject * parent)
    : AudioOutputSink {parent}
    , inner_ {new SoundOutput {this}}
    , timer_ {new QTimer {this}}
  {
    timer_->setTimerType (Qt::PreciseTimer);
    timer_->setInterval (10);
    connect (timer_, &QTimer::timeout, this, &IcomLanAudioOutput::pull);
    connect (inner_, &AudioOutputSink::error, this, &AudioOutputSink::error);
    connect (inner_, &AudioOutputSink::status, this, &AudioOutputSink::status);
    connect (inner_, &AudioOutputSink::audioOutputActive, this, &AudioOutputSink::audioOutputActive);
    connect (inner_, &AudioOutputSink::audioOutputIdle, this, &AudioOutputSink::audioOutputIdle);
    connect (inner_, &AudioOutputSink::rawTxPlayoutSnapshot, this, &AudioOutputSink::rawTxPlayoutSnapshot);
  }

  int IcomLanAudioOutput::bufferSize () const
  {
    return lan_ ? leadSamples * 2 : inner_->bufferSize ();
  }

  int IcomLanAudioOutput::unplayedBufferBytes () const
  {
    return lan_ ? IcomLanSession::instance ().core ()->txQueued () * 2 : inner_->unplayedBufferBytes ();
  }

  void IcomLanAudioOutput::setFormat (QAudioDeviceInfo const& device, unsigned channels, int frames_buffered)
  {
    inner_->setFormat (device, channels, frames_buffered);
  }

  void IcomLanAudioOutput::restart (QIODevice * source, TxEvidence::TxPlaybackContext context, qint64 period_offset_ms)
  {
    if (lan_ && active_) finish ();
    lan_ = icomlan::audioRouted ();
    if (!lan_)
      {
        inner_->restart (source, context, period_offset_ms);
        return;
      }
    if (!source || !source->isReadable ())
      {
        Q_EMIT error ({context, TxEvidence::TxBackendError::Io, tr ("Icom LAN audio: no readable transmit source")});
        return;
      }
    source_ = source;
    bytesPerFrame_ = 2;
    sampleOffset_ = 0;
    if (auto const dev = dynamic_cast<AudioDevice *> (source))
      {
        bytesPerFrame_ = int (dev->bytesPerFrame ());
        if (AudioDevice::Right == dev->channel ()) sampleOffset_ = 2;
      }
    pulled_ = 0;
    pausedMs_ = 0;
    clock_.start ();
    active_ = true;
    suspended_ = false;
    Q_EMIT audioOutputActive ();
    pull ();
    timer_->start ();
  }

  void IcomLanAudioOutput::pull ()
  {
    if (!active_ || suspended_ || !source_) return;
    qint64 const due = (clock_.elapsed () - pausedMs_) * icomlan::sampleRate / 1000 + leadSamples - pulled_;
    if (due <= 0) return;
    int const frames = int (std::min<qint64> (due, icomlan::sampleRate));
    auto const pcm = source_->read (qint64 (frames) * bytesPerFrame_);
    int const got = pcm.size () / bytesPerFrame_;
    std::vector<qint16> mono (size_t (frames), 0);
    for (int i = 0; i < got; ++i)
      {
        qint16 s;
        std::memcpy (&s, pcm.constData () + i * bytesPerFrame_ + sampleOffset_, sizeof s);
        mono[size_t (i)] = qint16 (qBound (-32768, qRound (s * volume_), 32767));
      }
    pulled_ += frames;                        // tempo reale anche se il modulatore da' meno campioni
    auto * core = IcomLanSession::instance ().core ();
    if (core->connected () && core->txKeyed ()) core->writeTxAudio (mono.data (), frames);
  }

  void IcomLanAudioOutput::finish ()
  {
    timer_->stop ();
    active_ = false;
    suspended_ = false;
    source_.clear ();
    Q_EMIT audioOutputIdle ();
  }

  void IcomLanAudioOutput::suspend ()
  {
    if (!lan_) {inner_->suspend (); return;}
    if (!active_ || suspended_) return;
    suspended_ = true;
    pauseStart_ = clock_.elapsed ();
  }

  void IcomLanAudioOutput::resume ()
  {
    if (!lan_) {inner_->resume (); return;}
    if (!active_ || !suspended_) return;
    pausedMs_ += clock_.elapsed () - pauseStart_;
    suspended_ = false;
  }

  void IcomLanAudioOutput::reset ()
  {
    if (!lan_) {inner_->reset (); return;}
    if (active_) finish ();
  }

  void IcomLanAudioOutput::stop ()
  {
    if (!lan_) {inner_->stop (); return;}
    if (active_) finish ();
  }

  void IcomLanAudioOutput::setAttenuation (qreal a)
  {
    volume_ = qPow (10., -a / 20.);
    inner_->setAttenuation (a);
  }

  void IcomLanAudioOutput::resetAttenuation ()
  {
    volume_ = 1.;
    inner_->resetAttenuation ();
  }
}
