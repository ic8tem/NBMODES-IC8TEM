// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM R12 (richiesta del 2/12 07:04): rotore d'antenna tramite rotctld di Hamlib (TCP, porta 4533).
// Comandi del protocollo rotctld: "P <az> <el>" per muovere, "p" per leggere la posizione.
#ifndef NBM_ROTATOR_HPP
#define NBM_ROTATOR_HPP

#include <QObject>
#include <QPointer>
#include <QString>
#include <QTcpSocket>

namespace nbm
{
  class Rotator final : public QObject
  {
    Q_OBJECT
  public:
    explicit Rotator (QObject * parent = nullptr);
    void setServer (QString const& host, quint16 port) {host_ = host; port_ = port;}
    void turnTo (int azimuth);          // gradi 0-359
    void poll ();                       // chiede la posizione; risponde con position()
    int lastAzimuth () const {return az_;}
    // true se l'azimut dato e' fuori dal lobo (antenna +/- halfWidth gradi)
    static bool outsideLobe (int antennaAz, int targetAz, int halfWidth);
    Q_SIGNAL void position (int azimuth);
    Q_SIGNAL void failed (QString why);
  private:
    void send (QByteArray const& cmd);
    QPointer<QTcpSocket> sock_;
    QString host_ {"127.0.0.1"};
    quint16 port_ {4533};
    QByteArray buf_;
    int az_ {-1};
  };
}

#endif
