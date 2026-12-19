// SPDX-License-Identifier: GPL-3.0-or-later
#include "widgets/NbmRotator.hpp"
#include <cstdlib>
#include "Logger.hpp"
#include "moc_NbmRotator.cpp"

namespace nbm
{
  Rotator::Rotator (QObject * parent) : QObject {parent} {}

  bool Rotator::outsideLobe (int antennaAz, int targetAz, int halfWidth)
  {
    if (antennaAz < 0 || targetAz < 0) return false;
    int d = std::abs (((targetAz - antennaAz) % 360 + 540) % 360 - 180);
    return d > halfWidth;
  }

  void Rotator::send (QByteArray const& cmd)
  {
    if (!sock_)
      {
        sock_ = new QTcpSocket {this};
        connect (sock_.data (), &QTcpSocket::readyRead, this, [this] {
            buf_ += sock_->readAll ();
            // risposta di "p": due righe, azimut ed elevazione; "RPRT n" per gli errori
            auto const lines = QString::fromLatin1 (buf_).split ('\n', Qt::SkipEmptyParts);
            for (auto const& l : lines)
              {
                if (l.startsWith ("RPRT"))
                  {
                    if (l.trimmed () != "RPRT 0") {LOG_INFO ("ROTORE: errore " << l.toStdString ()); Q_EMIT failed (l.trimmed ());}
                    continue;
                  }
                bool ok = false;
                double const v = l.trimmed ().toDouble (&ok);
                if (ok) {az_ = (int (v + 0.5) % 360 + 360) % 360; lastError_.clear (); Q_EMIT position (az_); break;}
              }
            buf_.clear ();
          });
        connect (sock_.data (), &QTcpSocket::errorOccurred, this, [this] (QAbstractSocket::SocketError) {
            auto const why = sock_ ? sock_->errorString () : QString {};
            // IC8TEM-Claude (16/12, voce 428): la finestra «Stazione» interroga ogni 2 s: nel registro solo quando
            // l'errore cambia, non a ogni tentativo
            if (why != lastError_)
              LOG_INFO ("ROTORE: rotctld " << host_.toStdString () << ":" << port_ << " non risponde: " << why.toStdString ());
            lastError_ = why;
            Q_EMIT failed (why);
          });
      }
    if (sock_->state () == QAbstractSocket::UnconnectedState) sock_->connectToHost (host_, port_);
    sock_->write (cmd);
  }

  void Rotator::sendPst (int azimuth, int elevation)
  {
    if (!udp_) udp_ = new QUdpSocket {this};
    int const a = ((azimuth % 360) + 360) % 360;
    int const e = qBound (0, elevation, 90);
    // formato di tracking di PstRotator (Setup -> UDP control), ASCII
    QByteArray const dg = QStringLiteral ("<PST><TRACK>0</TRACK><AZIMUTH>%1</AZIMUTH><ELEVATION>%2</ELEVATION></PST>")
      .arg (a).arg (e).toLatin1 ();
    auto const n = udp_->writeDatagram (dg, QHostAddress {host_}, port_);
    LOG_INFO ("ROTORE: PstRotator UDP " << host_.toStdString () << ":" << port_ << " az " << a << " el " << e
              << (n < 0 ? " (invio fallito)" : ""));
    if (n < 0) Q_EMIT failed (udp_->errorString ());
    else {az_ = a; Q_EMIT position (az_);}
  }

  void Rotator::turnTo (int azimuth, int elevation)
  {
    if (proto_ == PstRotatorUdp) {sendPst (azimuth, elevation); return;}
    int const a = ((azimuth % 360) + 360) % 360;
    int const e = qBound (0, elevation, 90);
    LOG_INFO ("ROTORE: antenna verso " << a << " gradi, el " << e);
    send (QByteArray {"P "} + QByteArray::number (a) + " " + QByteArray::number (e) + "\n");
  }

  void Rotator::poll ()
  {
    if (proto_ != Rotctld) return;
    // IC8TEM-Claude (16/12, voce 428): mentre la connessione e' in corso niente richieste accodate
    if (sock_ && sock_->state () != QAbstractSocket::UnconnectedState && sock_->state () != QAbstractSocket::ConnectedState) return;
    send ("p\n");
  }

  // IC8TEM-Claude (16/12, voce 428): pulsante Stop della finestra «Stazione»
  void Rotator::stop ()
  {
    LOG_INFO ("ROTORE: stop");
    if (proto_ == Rotctld) {send ("S\n"); return;}
    if (!udp_) udp_ = new QUdpSocket {this};
    if (udp_->writeDatagram (QByteArrayLiteral ("<PST><STOP>1</STOP></PST>"), QHostAddress {host_}, port_) < 0)
      Q_EMIT failed (udp_->errorString ());
  }
}
