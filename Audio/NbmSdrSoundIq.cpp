// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (S8): I/Q da una scheda audio stereo (I a sinistra, Q a destra): FUNcube Dongle,
// Softrock, FiFi-SDR e gli altri SDR che escono come scheda audio. Nessun driver in piu'.
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «l'assegnazione della polarizzazione»): con dualPol quattro canali, I1 Q1 I2 Q2: due
// ricevitori con lo stesso oscillatore (WSE, Softrock accoppiati) su una scheda a quattro ingressi, che li campiona insieme.
#include "Audio/NbmSdrInput.hpp"

#include <QAudioDeviceInfo>
#include <QAudioInput>
#include <QCoreApplication>
#include <QIODevice>
#include <QScopedPointer>
#include <QThread>
#include <QtEndian>
#include <vector>
#include "Logger.hpp"
#include "qt_helpers.hpp"
#include "widgets/NbmAudioStall.hpp"   // IC8TEM-Claude (22/12, voce 551)

namespace nbm
{
  // voce 813: byte di una scheda a 4 canali (16, 24 o 32 bit, little endian) -> le due coppie I/Q. Torna le coppie intere; quello
  // che avanza lo tiene chi chiama. Fuori dal namespace anonimo per provarla senza una scheda (test_nbm_sdrplay)
  int soundIqPairs (char const * data, int bytes, int bits, std::vector<std::complex<float>>& a, std::vector<std::complex<float>>& b);
  int soundIqPairs (char const * data, int bytes, int bits, std::vector<std::complex<float>>& a, std::vector<std::complex<float>>& b)
  {
    int const width = bits / 8, frames = bytes / (4 * width);
    a.resize (size_t (frames));
    b.resize (size_t (frames));
    auto const * p = reinterpret_cast<uchar const *> (data);
    auto const next = [&p, width] {
        float v;
        if (width == 2) v = qFromLittleEndian<qint16> (p) / 32768.f;
        else if (width == 3) v = qint32 (quint32 (p[0]) << 8 | quint32 (p[1]) << 16 | quint32 (p[2]) << 24) / 2147483648.f;
        else v = float (qFromLittleEndian<qint32> (p)) / 2147483648.f;
        p += width;
        return v;
      };
    for (int i = 0; i < frames; ++i)
      {
        float const i1 = next (), q1 = next (), i2 = next (), q2 = next ();
        a[size_t (i)] = {i1, q1};
        b[size_t (i)] = {i2, q2};
      }
    return frames;
  }

  namespace
  {
    class SoundIqBackend final : public IqBackend
    {
    public:
      ~SoundIqBackend () override {close ();}
      QString name () const override {return "soundiq";}
      double sampleRate () const override {return rate_;}
      double centerHz () const override {return center_;}
      int channels () const override {return dual_ ? 2 : 1;}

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
        dual_ = config.value ("dualPol").toBool ();
        f.setChannelCount (dual_ ? 4 : 2);
        f.setCodec ("audio/pcm");
        f.setSampleRate (config.value ("rate", 192000).toInt ());
        f.setSampleType (QAudioFormat::SignedInt);
        f.setSampleSize (16);
        f.setByteOrder (QAudioFormat::LittleEndian);
        // voce 813: qualche scheda a quattro ingressi da' solo 24 o 32 bit. Con Linux i 24 bit di Qt stanno in 32 e non si capisce
        // dove: li' solo 32
        for (int bits : {32, 24})
          {
            if (!dual_ || dev.isFormatSupported (f)) break;
#if !defined (Q_OS_WIN)
            if (bits == 24) break;
#endif
            f.setSampleSize (bits);
          }
        if (dual_ && !dev.isFormatSupported (f))
          {
            if (error) *error = QCoreApplication::translate ("nbm::SdrAudioInput", "two polarizations need a sound card with 4 input channels (I1 Q1 I2 Q2): \"%1\" does not accept them at %2 Hz").arg (dev.deviceName ()).arg (f.sampleRate ());
            return false;
          }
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
        bits_ = f.sampleSize ();
        tail_.clear ();
        checkLeft_ = int (2 * rate_);
        same_ = empty_ = true;
        heard_ = false;
        QObject::connect (io_, &QIODevice::readyRead, io_, [this] {
            if (dual_) {readPairs (); return;}
            auto const data = io_->readAll ();
            int const frames = data.size () / 4;
            buf_.resize (frames);
            auto const * s = reinterpret_cast<qint16 const *> (data.constData ());
            for (int i = 0; i < frames; ++i) buf_[i] = {s[2 * i] / 32768.f, s[2 * i + 1] / 32768.f};
            if (onSamples && frames) onSamples (buf_.data (), frames);
          });
        LOG_INFO ("I/Q da scheda audio: \"" << dev.deviceName () << "\" a " << rate_ << " Hz" << (dual_ ? ", quattro canali" : ""));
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
      // voce 813: un pezzo di quattro canali lasciato a meta' scambierebbe tutti quelli dopo: si tiene per il blocco che segue
      void readPairs ()
      {
        auto data = io_->readAll ();
        if (!tail_.isEmpty ()) {data.prepend (tail_); tail_.clear ();}
        int const frames = soundIqPairs (data.constData (), data.size (), bits_, buf_, bufB_);
        int const used = frames * 4 * bits_ / 8;
        if (used < data.size ()) tail_ = data.mid (used);
        if (!frames) return;
        check (frames);
        if (onPair) onPair (buf_.data (), bufB_.data (), frames);
      }

      // Windows dice di si' a quattro canali anche per una scheda stereo, e i due in piu' li fa lui: vuoti o uguali ai primi
      void check (int frames)
      {
        if (checkLeft_ <= 0) return;
        for (int i = 0; i < frames; ++i)
          {
            if (buf_[size_t (i)] != std::complex<float> {}) heard_ = true;
            if (bufB_[size_t (i)] != std::complex<float> {}) empty_ = false;
            if (bufB_[size_t (i)] != buf_[size_t (i)]) same_ = false;
          }
        checkLeft_ = same_ || empty_ ? checkLeft_ - frames : 0;
        if (checkLeft_ > 0 || !heard_ || !(same_ || empty_)) return;
        LOG_WARN ("I/Q da scheda audio: la seconda coppia di canali e' " << (empty_ ? "vuota" : "uguale alla prima"));
        if (onWarning) onWarning (QCoreApplication::translate ("nbm::SdrAudioInput", "I/Q sound card: nothing of its own on channels 3 and 4. For two polarizations it must have 4 real inputs"));
      }

      QScopedPointer<QAudioInput> in_;
      QIODevice * io_ {nullptr};
      double rate_ {0}, center_ {0};
      std::vector<std::complex<float>> buf_, bufB_;
      // voce 813, due polarizzazioni
      bool dual_ {false}, same_ {true}, empty_ {true}, heard_ {false};
      int bits_ {16}, checkLeft_ {0};
      QByteArray tail_;
    };
  }
  std::unique_ptr<IqBackend> makeSoundIqBackend () {return std::unique_ptr<IqBackend> {new SoundIqBackend};}
}
