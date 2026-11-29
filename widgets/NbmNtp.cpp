#include "NbmNtp.hpp"

#include <QDateTime>
#include <QHostInfo>
#include <QTimer>
#include <QUdpSocket>
#include <QtEndian>

#include "Logger.hpp"

namespace
{
  // secondi fra il 1900 (epoca NTP) e il 1970 (epoca Unix)
  constexpr double kEpoch = 2208988800.;

  double nowUnix () {return QDateTime::currentMSecsSinceEpoch () / 1000.;}

  double readTs (uchar const * p)
  {
    quint32 const s = qFromBigEndian<quint32> (p);
    quint32 const f = qFromBigEndian<quint32> (p + 4);
    return double (s) - kEpoch + double (f) / 4294967296.;
  }
}

namespace nbm
{
  NtpCheck::NtpCheck (QObject * parent)
    : QObject {parent}
    , sock_ {new QUdpSocket {this}}
    , timer_ {new QTimer {this}}
    , timeout_ {new QTimer {this}}
  {
    connect (sock_, &QUdpSocket::readyRead, this, &NtpCheck::readReply);
    connect (timer_, &QTimer::timeout, this, &NtpCheck::query);
    timeout_->setSingleShot (true);
    connect (timeout_, &QTimer::timeout, this, [this] {
        error_ = tr ("no reply");
        LOG_WARN ("NTP: nessuna risposta da " << server_.toStdString ());
      });
  }

  void NtpCheck::start (int intervalMs)
  {
    timer_->start (intervalMs);
    QTimer::singleShot (3000, this, &NtpCheck::query);
  }

  void NtpCheck::query ()
  {
    QHostInfo::lookupHost (server_, this, [this] (QHostInfo const& info) {
        if (info.error () != QHostInfo::NoError || info.addresses ().isEmpty ())
          {
            error_ = tr ("server not found");
            LOG_WARN ("NTP: server " << server_.toStdString () << " non trovato");
            return;
          }
        QHostAddress addr;
        for (auto const& a : info.addresses ())
          if (a.protocol () == QAbstractSocket::IPv4Protocol) {addr = a; break;}
        if (addr.isNull ()) addr = info.addresses ().first ();
        QByteArray pkt (48, '\0');
        pkt[0] = 0x23;   // LI 0, versione 4, modo 3 (client)
        sentAt_ = nowUnix ();
        quint64 const secs = quint64 (sentAt_ + kEpoch);
        quint32 const frac = quint32 ((sentAt_ + kEpoch - double (secs)) * 4294967296.);
        qToBigEndian<quint32> (quint32 (secs), reinterpret_cast<uchar *> (pkt.data ()) + 40);
        qToBigEndian<quint32> (frac, reinterpret_cast<uchar *> (pkt.data ()) + 44);
        sock_->writeDatagram (pkt, addr, 123);
        timeout_->start (3000);
      });
  }

  void NtpCheck::readReply ()
  {
    while (sock_->hasPendingDatagrams ())
      {
        QByteArray d (int (sock_->pendingDatagramSize ()), '\0');
        sock_->readDatagram (d.data (), d.size ());
        double const t4 = nowUnix ();
        if (d.size () < 48) continue;
        auto const* p = reinterpret_cast<uchar const *> (d.constData ());
        if ((p[0] & 0x07) != 4 || p[1] == 0) continue;   // non e' una risposta di un server sincronizzato
        timeout_->stop ();
        double const t2 = readTs (p + 32), t3 = readTs (p + 40);
        // il PC e' avanti quando l'offset del server e' negativo: lo mostro col segno del PC
        offset_ = -offsetFrom (sentAt_, t2, t3, t4);
        delay_ = (t4 - sentAt_) - (t3 - t2);
        valid_ = true;
        error_.clear ();
        LOG_INFO ("NTP " << server_.toStdString () << ": orologio del PC " << (offset_ >= 0 ? "avanti " : "indietro ")
                  << qAbs (offset_) << " s, ritardo di rete " << delay_ << " s");
        Q_EMIT measured (offset_, delay_);
      }
  }
}
