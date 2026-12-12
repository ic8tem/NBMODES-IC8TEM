// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 13): finto server TCI (come ExpertSDR) su 127.0.0.1 per le prove del flusso I/Q senza
// radio: manda lo stato iniziale («dds», «iq_samplerate», «ready»), registra i comandi ricevuti, al comando
// «iq_start:N» manda un tono sintetico in I/Q float32 ogni 20 ms e a richiesta si ferma, cade o smette di ascoltare.
// Nessuna trasmissione: il finto server non conosce comandi di TX, li registra soltanto (la prova controlla che non
// arrivino mai).
#ifndef NBM_FAKE_TCI_HPP
#define NBM_FAKE_TCI_HPP

#include "Audio/NbmTciIq.hpp"

#include <QHostAddress>
#include <QPointer>
#include <QStringList>
#include <QTimer>
#include <QWebSocket>
#include <QWebSocketServer>
#include <cmath>
#include <complex>
#include <vector>

class FakeTciServer : public QObject
{
public:
  // rate: frequenza dei pacchetti; tone: tono a +tone Hz dal centro del ricevitore
  explicit FakeTciServer (quint32 rate = 48000, double tone = 1500.0) : rate_ {rate}, tone_ {tone}
  {
    QObject::connect (&server_, &QWebSocketServer::newConnection, this, [this] {
        while (auto * s = server_.nextPendingConnection ())
          {
            ++accepted;
            if (client_) {client_->abort (); client_->deleteLater ();}
            client_ = s;
            streaming_ = false;
            packets_ = 0;
            QObject::connect (s, &QWebSocket::textMessageReceived, this, [this] (QString const& t) {onText (t);});
            s->sendTextMessage (QStringLiteral ("protocol:ExpertSDR3,1.9;device:SunSDR2PRO;receive_only:false;"
                                                "trx_count:2;dds:0,%1;dds:1,%2;iq_samplerate:192000;ready;")
                                .arg (qint64 (dds0)).arg (qint64 (dds1)));
          }
      });
    timer_.setInterval (20);
    QObject::connect (&timer_, &QTimer::timeout, this, [this] {sendBlock ();});
    timer_.start ();
  }

  bool listen (quint16 port = 0) {return server_.listen (QHostAddress::LocalHost, port);}
  quint16 port () const {return port_ ? port_ : server_.serverPort ();}
  QString address (int rxOneBased = 0) const
  {
    return QStringLiteral ("127.0.0.1:%1").arg (port ()) + (rxOneBased > 0 ? QStringLiteral ("#%1").arg (rxOneBased) : QString {});
  }
  void closeServer () {port_ = server_.serverPort (); server_.close ();}   // smette di ascoltare (la porta resta nota)
  void dropClient () {if (client_) client_->close (); streaming_ = false;}
  void setPaused (bool p) {paused_ = p;}
  bool connectedClient () const {return client_ && client_->state () == QAbstractSocket::ConnectedState;}

  // registro e comandi
  QStringList commands;
  int accepted {0};
  int iqStarts {0};
  qint64 pairsSent {0};
  bool resumeOnStart {true};      // un iq_start nuovo fa ripartire il flusso fermato con setPaused
  int forceReceiver {-1};         // >= 0: i pacchetti dicono questo ricevitore invece di quello chiesto
  quint32 headerRate {0};         // != 0: frequenza scritta nell'intestazione (server che non accetta quella chiesta)
  quint32 firstRate {0};          // voce 380: != 0: i primi firstPackets pacchetti di ogni connessione a questa frequenza
  int firstPackets {0};           // (server che sta ancora cambiando frequenza)
  bool zeros {false};             // campioni tutti a zero
  double dds0 {14060000.0}, dds1 {7100000.0};

  bool onlyReceiveCommands () const
  {
    for (auto const& c : commands)
      if (!nbm::tciiq::isReceiveOnlyCommand (c + ';')) return false;
    return true;
  }

private:
  void onText (QString const& text)
  {
    for (auto const& m : text.split (';', Qt::SkipEmptyParts))
      {
        auto const c = m.trimmed ();
        commands << c;
        if (c.startsWith ("iq_start:"))
          {
            ++iqStarts;
            rx_ = c.mid (9).toInt ();
            if (resumeOnStart) paused_ = false;
            streaming_ = true;
          }
        else if (c.startsWith ("iq_stop:"))
          streaming_ = false;
      }
  }

  void sendBlock ()
  {
    if (!client_ || !streaming_ || paused_ || client_->state () != QAbstractSocket::ConnectedState) return;
    int const n = int (rate_ / 50);
    buf_.resize (size_t (n));
    double const step = 2.0 * 3.14159265358979323846 * tone_ / rate_;
    for (int i = 0; i < n; ++i)
      {
        buf_[size_t (i)] = zeros ? std::complex<float> {} : std::complex<float> (float (0.1 * std::cos (phase_)), float (0.1 * std::sin (phase_)));
        phase_ = std::fmod (phase_ + step, 2.0 * 3.14159265358979323846);
      }
    int const rx = forceReceiver >= 0 ? forceReceiver : rx_;
    quint32 const hdr = firstRate && packets_ < firstPackets ? firstRate : headerRate ? headerRate : rate_;
    ++packets_;
    client_->sendBinaryMessage (nbm::tciiq::makeFrame (rx, hdr, buf_.data (), n));
    pairsSent += n;
  }

  QWebSocketServer server_ {QStringLiteral ("finto TCI"), QWebSocketServer::NonSecureMode};
  QPointer<QWebSocket> client_;
  QTimer timer_;
  quint32 rate_;
  double tone_;
  double phase_ {0};
  quint16 port_ {0};
  int rx_ {0};
  bool streaming_ {false};
  bool paused_ {false};
  int packets_ {0};
  std::vector<std::complex<float>> buf_;
};

#endif
