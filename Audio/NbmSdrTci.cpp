// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (S2): motore TCI I/Q (ExpertSDR/SunSDR e compatibili). Apre una propria
// connessione TCI (oltre a quella del controllo radio), chiede il flusso I/Q del ricevitore 0
// alla frequenza di campionamento scelta e segue il centro (DDS) annunciato dal server.
#include "Audio/NbmSdrInput.hpp"
#include "Transceiver/TCIStream.hpp"

#include <QUrl>
#include <QWebSocket>
#include <cstring>
#include <vector>
#include "Logger.hpp"
#include "qt_helpers.hpp"

namespace nbm
{
  namespace
  {
    class TciIqBackend final : public IqBackend
    {
    public:
      ~TciIqBackend () override {close ();}
      QString name () const override {return "tci";}
      double sampleRate () const override {return rate_;}
      double centerHz () const override {return center_;}

      bool open (QVariantMap const& config, QString * error) override
      {
        auto host = config.value ("device").toString ().trimmed ();
        if (host.isEmpty ()) host = "localhost:40001";
        if (!host.contains ("://")) host = "ws://" + host;
        QUrl const url {host};
        if (!url.isValid () || url.host ().isEmpty ())
          {
            if (error) *error = "indirizzo TCI non valido (es. localhost:40001)";
            return false;
          }
        int const r = config.value ("rate", 192000).toInt ();
        rate_ = r <= 48000 ? 48000 : r <= 96000 ? 96000 : r <= 192000 ? 192000 : 384000;
        center_ = config.value ("centerHz").toDouble ();
        ws_.reset (new QWebSocket);
        QObject::connect (ws_.data (), &QWebSocket::connected, ws_.data (), [this] {
            LOG_INFO ("TCI I/Q: connesso, chiedo il flusso a " << rate_ << " S/s");
            ws_->sendTextMessage (QString {"iq_samplerate:%1;"}.arg (int (rate_)));
            ws_->sendTextMessage ("iq_start:0;");
          });
        QObject::connect (ws_.data (), &QWebSocket::textMessageReceived, ws_.data (), [this] (QString const& text) {
            for (auto const& m : text.split (';', SkipEmptyParts))
              {
                auto const t = m.trimmed ();
                auto const lower = t.toLower ();
                if (lower.startsWith ("dds:"))
                  {
                    auto const args = t.mid (4).split (',');
                    if (args.size () >= 2 && args[0].trimmed () == "0")
                      {
                        center_ = args[1].trimmed ().toDouble ();
                        if (onCenterChanged) onCenterChanged (center_);
                      }
                  }
                else if (lower.startsWith ("iq_samplerate:"))
                  {
                    double const fs = t.mid (14).trimmed ().toDouble ();
                    if (fs > 0 && fs != rate_) LOG_WARN ("TCI I/Q: il server usa " << fs << " S/s invece di " << rate_);
                  }
              }
          });
        QObject::connect (ws_.data (), &QWebSocket::binaryMessageReceived, ws_.data (), [this] (QByteArray const& data) {
            if (data.size () < int (TciStream::HeaderSize)) return;
            TciStream::Header h;
            std::memcpy (&h, data.constData (), sizeof h);
            if (h.type != TciStream::IqStream || h.receiver != 0) return;
            auto const * p = data.constData () + TciStream::HeaderSize;
            int const bytes = data.size () - int (TciStream::HeaderSize);
            int const scalar = h.format == 0 ? 2 : h.format == 1 ? 3 : 4;
            int const pairs = std::min (int (h.length), bytes / scalar) / 2;
            buf_.resize (pairs);
            for (int i = 0; i < pairs; ++i)
              {
                float v[2];
                for (int k = 0; k < 2; ++k)
                  {
                    auto const * q = p + (2 * i + k) * scalar;
                    switch (h.format)
                      {
                      case 0: {qint16 s; std::memcpy (&s, q, 2); v[k] = s / 32768.f;} break;
                      case 1: {auto const * b = reinterpret_cast<quint8 const *> (q);
                          v[k] = (qint32 (quint32 (b[0]) << 8 | quint32 (b[1]) << 16 | quint32 (b[2]) << 24) >> 8) / 8388608.f;} break;
                      case 2: {qint32 s; std::memcpy (&s, q, 4); v[k] = s / 2147483648.f;} break;
                      default: std::memcpy (&v[k], q, 4); break;
                      }
                  }
                buf_[i] = {v[0], v[1]};
              }
            if (onSamples && pairs) onSamples (buf_.data (), pairs);
          });
        QObject::connect (ws_.data (), &QWebSocket::disconnected, ws_.data (), [] {
            LOG_WARN ("TCI I/Q: connessione chiusa dal server");
          });
        ws_->open (url);
        return true;
      }

      void close () override
      {
        if (!ws_) return;
        if (ws_->state () == QAbstractSocket::ConnectedState) ws_->sendTextMessage ("iq_stop:0;");
        ws_->close ();
        ws_.reset ();
      }

    private:
      QScopedPointer<QWebSocket> ws_;
      double rate_ {192000}, center_ {0};
      std::vector<std::complex<float>> buf_;
    };
  }
  std::unique_ptr<IqBackend> makeTciIqBackend () {return std::unique_ptr<IqBackend> {new TciIqBackend};}
}
