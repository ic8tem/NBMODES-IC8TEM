// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (S8): I/Q da una scheda audio stereo (I a sinistra, Q a destra): FUNcube Dongle,
// Softrock, FiFi-SDR e gli altri SDR che escono come scheda audio. Nessun driver in piu'.
#include "Audio/NbmSdrInput.hpp"

#include <QAudioDeviceInfo>
#include <QAudioInput>
#include <QCoreApplication>
#include <QIODevice>
#include <QScopedPointer>
#include <QThread>
#include <vector>
#include "Logger.hpp"
#include "qt_helpers.hpp"
#include "widgets/NbmAudioStall.hpp"   // IC8TEM-Claude (22/12, voce 551)

namespace nbm
{
  namespace
  {
    class SoundIqBackend final : public IqBackend
    {
    public:
      ~SoundIqBackend () override {close ();}
      QString name () const override {return "soundiq";}
      double sampleRate () const override {return rate_;}
      double centerHz () const override {return center_;}

      bool open (QVariantMap const& config, QString * error) override
      {
        auto const wanted = config.value ("device").toString ();
        QAudioDeviceInfo dev;
        for (auto const& d : QAudioDeviceInfo::availableDevices (QAudio::AudioInput))
          if (d.deviceName () == wanted || (!wanted.isEmpty () && d.deviceName ().contains (wanted, Qt::CaseInsensitive))) {dev = d; break;}
        if (dev.isNull ())
          {
            // IC8TEM-Claude (13/12, voce 381): messaggi del riquadro rosso in inglese con la traduzione (prima solo italiano)
            if (error) *error = QCoreApplication::translate ("nbm::SdrAudioInput", "I/Q sound card \"%1\" not found").arg (wanted);
            return false;
          }
        QAudioFormat f;
        f.setChannelCount (2);
        f.setCodec ("audio/pcm");
        f.setSampleRate (config.value ("rate", 192000).toInt ());
        f.setSampleType (QAudioFormat::SignedInt);
        f.setSampleSize (16);
        f.setByteOrder (QAudioFormat::LittleEndian);
        if (!dev.isFormatSupported (f))
          {
            if (error) *error = QCoreApplication::translate ("nbm::SdrAudioInput", "the sound card \"%1\" does not accept 16-bit stereo at %2 Hz").arg (dev.deviceName ()).arg (f.sampleRate ());
            return false;
          }
        rate_ = f.sampleRate ();
        center_ = config.value ("centerHz").toDouble ();
        in_.reset (new QAudioInput {dev, f});
        io_ = in_->start ();
        if (!io_)
          {
            if (error) *error = QCoreApplication::translate ("nbm::SdrAudioInput", "the I/Q sound card did not start");
            in_.reset ();
            return false;
          }
        QObject::connect (io_, &QIODevice::readyRead, io_, [this] {
            auto const data = io_->readAll ();
            int const frames = data.size () / 4;
            buf_.resize (frames);
            auto const * s = reinterpret_cast<qint16 const *> (data.constData ());
            for (int i = 0; i < frames; ++i) buf_[i] = {s[2 * i] / 32768.f, s[2 * i + 1] / 32768.f};
            if (onSamples && frames) onSamples (buf_.data (), frames);
          });
        LOG_INFO ("I/Q da scheda audio: \"" << dev.deviceName () << "\" a " << rate_ << " Hz");
        return true;
      }

      void close () override
      {
        // IC8TEM-Claude (22/12, voce 551): sul Mac stop () aspetta per sempre una scheda sparita (stopWaitsForCard)
        if (in_ && (!audiostall::stopWaitsForCard () || QAudio::StoppedState == in_->state ()
                    || audiostall::cardAnswers ([this] {return in_->processedUSecs ();},
                                                [] (int ms) {QThread::msleep (static_cast<unsigned long> (ms));},
                                                audiostall::ringIsFull (in_->bytesReady (), in_->bufferSize ()))))
          in_->stop ();
        in_.reset ();
        io_ = nullptr;
      }

    private:
      QScopedPointer<QAudioInput> in_;
      QIODevice * io_ {nullptr};
      double rate_ {0}, center_ {0};
      std::vector<std::complex<float>> buf_;
    };
  }
  std::unique_ptr<IqBackend> makeSoundIqBackend () {return std::unique_ptr<IqBackend> {new SoundIqBackend};}
}
