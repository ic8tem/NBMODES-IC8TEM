// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (S7, G4 popup 9): SDRangel (F4EXB, GPLv3, programma separato) come sorgente I/Q.
// Gli SDR che NBMODES non comanda da solo si usano tramite SDRangel: NBMODES lo avvia (eseguibile o script
// scelto in «File o DLL», facoltativo), lo comanda con l'API REST (predefinita 127.0.0.1:8091) e riceve l'I/Q
// a 48 kHz da un canale «UDP Sink» (S16LE I/Q) sulla porta UDP 9998. Passi:
//   1. API raggiungibile (se no: avvio dell'eseguibile/script e attesa fino a 25 s)
//   2. dispositivo del deviceset 0: frequenza centrale e avvio
//   3. canale UDP Sink (creato se manca) verso 127.0.0.1:porta, I/Q 48 kHz
//   4. pacchetti UDP: se non arrivano per 5 s il passo fallisce
// L'esito di ogni passo va nel registro sdrangel_AAAAMMGG_hhmmss.log e, se qualcosa non va, nel popup 9.
#include "Audio/NbmSdrInput.hpp"
#include "Audio/NbmSdrAngel.hpp"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QProcess>
#include <QStandardPaths>
#include <QTimer>
#include <QUdpSocket>
#include <QUrl>
#include <vector>

namespace nbm
{
  SdrAngelStatus& SdrAngelStatus::instance ()
  {
    static SdrAngelStatus s;
    return s;
  }

  namespace
  {
    double const kRate = 48000.0;

    class SdrAngelBackend final : public IqBackend
    {
    public:
      QString name () const override {return QStringLiteral ("SDRangel");}
      double sampleRate () const override {return kRate;}
      double centerHz () const override {return center_;}

      bool setCenterHz (double hz) override
      {
        center_ = hz;
        if (deviceKey_.isEmpty ()) return false;
        patchCenter ();
        return true;
      }

      bool open (QVariantMap const& config, QString * error) override
      {
        auto api = config.value ("angelApi", "127.0.0.1:8091").toString ().trimmed ();
        if (!api.startsWith ("http")) api.prepend ("http://");
        base_ = QUrl {api};
        udpPort_ = config.value ("angelUdp", 9998).toInt ();
        launch_ = config.value ("device").toString ().trimmed ();
        center_ = config.value ("centerHz", 28000000.0).toDouble ();
        auto const dir = QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation);
        QDir {}.mkpath (dir);
        logPath_ = QDir {dir}.filePath (QString {"sdrangel_%1.log"}.arg (QDateTime::currentDateTime ().toString ("yyyyMMdd_hhmmss")));
        net_.reset (new QNetworkAccessManager);
        udp_.reset (new QUdpSocket);
        if (!udp_->bind (QHostAddress::LocalHost, quint16 (udpPort_)))
          {
            *error = QObject::tr ("SDRangel: UDP port %1 busy (%2)").arg (udpPort_).arg (udp_->errorString ());
            step (false, *error);
            finish (true);
            return false;
          }
        QObject::connect (udp_.data (), &QUdpSocket::readyRead, udp_.data (), [this] {readUdp ();});
        watchdog_.reset (new QTimer);
        watchdog_->setInterval (1000);
        QObject::connect (watchdog_.data (), &QTimer::timeout, watchdog_.data (), [this] {tick ();});
        log (QString {"NBMODES: SDRangel API %1, UDP %2, centro %3 Hz, avvio «%4»"}
               .arg (base_.toString ()).arg (udpPort_).arg (center_, 0, 'f', 0).arg (launch_.isEmpty () ? "—" : launch_));
        probe (0);
        return true;
      }

      void close () override
      {
        closing_ = true;
        if (watchdog_) watchdog_->stop ();
        if (!deviceKey_.isEmpty () && net_)
          {
            // si ferma solo il flusso del dispositivo; SDRangel resta aperto
            QNetworkRequest rq {url ("/sdrangel/deviceset/0/device/run")};
            net_->deleteResource (rq);
          }
        udp_.reset ();
        watchdog_.reset ();
        if (proc_) proc_->disconnect ();
      }

    private:
      QUrl url (QString const& path) const {QUrl u = base_; u.setPath (path); return u;}

      void log (QString const& line)
      {
        QFile f {logPath_};
        if (f.open (QIODevice::Append | QIODevice::Text))
          f.write ((QDateTime::currentDateTimeUtc ().toString ("hh:mm:ss ") + line + '\n').toUtf8 ());
      }

      void step (bool ok, QString const& text)
      {
        lines_ << QString {ok ? "✓ " : "✗ "} + text;
        log (lines_.last ());
        Q_EMIT SdrAngelStatus::instance ().progress (lines_, logPath_);
      }

      void finish (bool failed)
      {
        if (failed) Q_EMIT SdrAngelStatus::instance ().failed (lines_, logPath_);
      }

      void request (QString const& verb, QString const& path, QJsonObject const& body,
                    std::function<void (int http, QJsonDocument const&)> done)
      {
        QNetworkRequest rq {url (path)};
        rq.setHeader (QNetworkRequest::ContentTypeHeader, "application/json");
        rq.setTransferTimeout (8000);
        QByteArray const data = body.isEmpty () ? QByteArray {} : QJsonDocument {body}.toJson (QJsonDocument::Compact);
        QNetworkReply * r = verb == "GET" ? net_->get (rq)
          : verb == "POST" ? net_->post (rq, data)
          : verb == "DELETE" ? net_->deleteResource (rq)
          : net_->sendCustomRequest (rq, verb.toLatin1 (), data);
        QObject::connect (r, &QNetworkReply::finished, r, [this, r, verb, path, done] {
            r->deleteLater ();
            if (closing_) return;
            int const http = r->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt ();
            auto const doc = QJsonDocument::fromJson (r->readAll ());
            log (QString {"%1 %2 -> %3 %4"}.arg (verb, path).arg (http).arg (r->error () == QNetworkReply::NoError ? "" : r->errorString ()));
            done (r->error () == QNetworkReply::NoError ? http : 0, doc);
          });
      }

      // 1. API raggiungibile; altrimenti avvio dell'eseguibile o script e nuovi tentativi
      void probe (int attempt)
      {
        request ("GET", "/sdrangel", {}, [this, attempt] (int http, QJsonDocument const& d) {
            if (http == 200)
              {
                auto const v = d.object ().value ("version").toString ();
                step (true, QObject::tr ("SDRangel running (API %1%2)").arg (base_.port ()).arg (v.isEmpty () ? "" : ", " + v));
                device ();
                return;
              }
            if (attempt == 0 && !launch_.isEmpty () && !proc_)
              {
                proc_.reset (new QProcess);
                proc_->setStandardOutputFile (logPath_, QIODevice::Append);
                proc_->setStandardErrorFile (logPath_, QIODevice::Append);
                proc_->setWorkingDirectory (QFileInfo {launch_}.absolutePath ());
                if (launch_.endsWith (".bat", Qt::CaseInsensitive) || launch_.endsWith (".cmd", Qt::CaseInsensitive))
                  proc_->start ("cmd.exe", {"/c", QDir::toNativeSeparators (launch_)});
                else if (launch_.endsWith (".sh"))
                  proc_->start ("/bin/sh", {launch_});
                else
                  proc_->start (launch_, QStringList {});
                log (QString {"avvio di %1"}.arg (launch_));
              }
            if (attempt < 25 && (proc_ || attempt < 3))
              {
                QTimer::singleShot (1000, udp_.data (), [this, attempt] {probe (attempt + 1);});
                return;
              }
            step (false, launch_.isEmpty () ? QObject::tr ("SDRangel not answering on API %1 (start it, or set the program/script in File or DLL)").arg (base_.port ())
                                            : QObject::tr ("SDRangel not answering on API %1 after starting the script").arg (base_.port ()));
            finish (true);
          });
      }

      // 2. dispositivo del deviceset 0: frequenza centrale e avvio
      void device ()
      {
        request ("GET", "/sdrangel/deviceset/0/device/settings", {}, [this] (int http, QJsonDocument const& d) {
            auto const o = d.object ();
            hwType_ = o.value ("deviceHwType").toString ();
            for (auto it = o.begin (); it != o.end (); ++it)
              if (it.key ().endsWith ("Settings") && it.value ().isObject ()) deviceKey_ = it.key ();
            if (http != 200 || deviceKey_.isEmpty ())
              {
                step (false, QObject::tr ("no receiving device in SDRangel device set 0 (choose it in SDRangel and save the configuration)"));
                finish (true);
                return;
              }
            patchCenter ([this] (bool ok) {
                if (!ok)
                  {
                    step (false, QObject::tr ("%1: centre frequency not accepted").arg (hwType_));
                    finish (true);
                    return;
                  }
                request ("POST", "/sdrangel/deviceset/0/device/run", {}, [this] (int http, QJsonDocument const&) {
                    if (http != 200 && http != 202)
                      {
                        step (false, QObject::tr ("device %1 not started").arg (hwType_));
                        finish (true);
                        return;
                      }
                    step (true, QObject::tr ("device %1 started").arg (hwType_));
                    channel ();
                  });
              });
          });
      }

      void patchCenter (std::function<void (bool)> done = {})
      {
        QJsonObject s;
        s.insert ("centerFrequency", double (qint64 (center_)));
        QJsonObject body {{"deviceHwType", hwType_}, {"direction", 0}, {deviceKey_, s}};
        request ("PATCH", "/sdrangel/deviceset/0/device/settings", body, [done] (int http, QJsonDocument const&) {
            if (done) done (http == 200 || http == 202);
          });
      }

      // 3. canale UDP Sink (I/Q S16LE a 48 kHz) verso NBMODES
      void channel ()
      {
        request ("GET", "/sdrangel/deviceset/0", {}, [this] (int, QJsonDocument const& d) {
            int index = -1;
            for (auto const& c : d.object ().value ("channels").toArray ())
              {
                auto const o = c.toObject ();
                if (o.value ("id").toString () == "UDPSink") index = o.value ("index").toInt ();
              }
            auto configure = [this] (int idx) {
                QJsonObject s {{"inputFrequencyOffset", 0}, {"outputSampleRate", kRate}, {"rfBandwidth", kRate},
                               {"sampleFormat", 0}, {"udpAddress", "127.0.0.1"}, {"udpPort", udpPort_},
                               {"audioActive", 0}, {"channelMute", 0}, {"gain", 1.0}, {"title", "NBMODES I/Q"}};
                QJsonObject body {{"channelType", "UDPSink"}, {"direction", 0}, {"UDPSinkSettings", s}};
                request ("PATCH", QString {"/sdrangel/deviceset/0/channel/%1/settings"}.arg (idx), body,
                         [this] (int http, QJsonDocument const&) {
                    if (http != 200 && http != 202)
                      {
                        step (false, QObject::tr ("UDP Sink channel not configured"));
                        finish (true);
                        return;
                      }
                    step (true, QObject::tr ("UDP Sink channel, I/Q 48 kHz on %1 MHz").arg (center_ / 1e6, 0, 'f', 6));
                    started_ = QDateTime::currentMSecsSinceEpoch ();
                    watchdog_->start ();
                  });
              };
            if (index >= 0) {configure (index); return;}
            request ("POST", "/sdrangel/deviceset/0/channel", {{"channelType", "UDPSink"}, {"direction", 0}},
                     [this, configure] (int http, QJsonDocument const&) {
                if (http != 200 && http != 202)
                  {
                    step (false, QObject::tr ("UDP Sink channel not created (plugin missing in SDRangel?)"));
                    finish (true);
                    return;
                  }
                request ("GET", "/sdrangel/deviceset/0", {}, [configure] (int, QJsonDocument const& d) {
                    int idx = 0;
                    for (auto const& c : d.object ().value ("channels").toArray ())
                      if (c.toObject ().value ("id").toString () == "UDPSink") idx = c.toObject ().value ("index").toInt ();
                    configure (idx);
                  });
              });
          });
      }

      // 4. pacchetti UDP I/Q
      void readUdp ()
      {
        while (udp_ && udp_->hasPendingDatagrams ())
          {
            QByteArray d;
            d.resize (int (udp_->pendingDatagramSize ()));
            udp_->readDatagram (d.data (), d.size ());
            int const n = d.size () / 4;
            if (n <= 0) continue;
            buf_.resize (n);
            auto const * s = reinterpret_cast<qint16 const *> (d.constData ());
            for (int i = 0; i < n; ++i) buf_[i] = {s[2 * i] / 32768.f, s[2 * i + 1] / 32768.f};
            lastPacket_ = QDateTime::currentMSecsSinceEpoch ();
            if (!gotData_)
              {
                gotData_ = true;
                step (true, QObject::tr ("I/Q over UDP arriving (port %1)").arg (udpPort_));
              }
            if (onSamples) onSamples (buf_.data (), n);
          }
      }

      void tick ()
      {
        qint64 const now = QDateTime::currentMSecsSinceEpoch ();
        qint64 const since = gotData_ ? lastPacket_ : started_;
        if (now - since >= 5000 && !reported_)
          {
            reported_ = true;
            step (false, QObject::tr ("UDP: no packets for 5 s"));
            finish (true);
          }
        if (reported_ && gotData_ && now - lastPacket_ < 1000) reported_ = false;   // ripreso
      }

      QUrl base_;
      int udpPort_ {9998};
      QString launch_;
      QString logPath_;
      double center_ {0};
      QString hwType_;
      QString deviceKey_;
      QStringList lines_;
      QScopedPointer<QNetworkAccessManager> net_;
      QScopedPointer<QUdpSocket> udp_;
      QScopedPointer<QTimer> watchdog_;
      QScopedPointer<QProcess> proc_;
      std::vector<std::complex<float>> buf_;
      qint64 lastPacket_ {0};
      qint64 started_ {0};
      bool gotData_ {false};
      bool reported_ {false};
      bool closing_ {false};
    };
  }

  std::unique_ptr<IqBackend> makeSdrAngelBackend ()
  {
    return std::unique_ptr<IqBackend> {new SdrAngelBackend};
  }
}
