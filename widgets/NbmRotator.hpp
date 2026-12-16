// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM R12 (richiesta del 2/12 07:04): rotore d'antenna.
// Due protocolli: rotctld di Hamlib (TCP, porta 4533, comandi "P <az> <el>" / "p"), oppure
// PstRotator via UDP (porta tipica 12040), datagramma
//   <PST><TRACK>0</TRACK><AZIMUTH>az</AZIMUTH><ELEVATION>el</ELEVATION></PST>  (richiesta del 2/12 19:13)
#ifndef NBM_ROTATOR_HPP
#define NBM_ROTATOR_HPP

#include <QObject>
#include <QPointer>
#include <QString>
#include <QTcpSocket>
#include <QUdpSocket>

namespace nbm
{
  class Rotator final : public QObject
  {
    Q_OBJECT
  public:
    enum Protocol {Rotctld, PstRotatorUdp};
    explicit Rotator (QObject * parent = nullptr);
    void setServer (QString const& host, quint16 port) {host_ = host; port_ = port;}
    void setProtocol (Protocol p) {proto_ = p;}
    Protocol protocol () const {return proto_;}
    void turnTo (int azimuth, int elevation = 0);   // gradi; az 0-359, el 0-90
    void poll ();                       // solo rotctld: chiede la posizione; risponde con position()
    void stop ();                       // IC8TEM-Claude (16/12, voce 428): ferma il rotore (rotctld "S", PstRotator <STOP>)
    int lastAzimuth () const {return az_;}
    // true se l'azimut dato e' fuori dal lobo (antenna +/- halfWidth gradi)
    static bool outsideLobe (int antennaAz, int targetAz, int halfWidth);
    Q_SIGNAL void position (int azimuth);
    Q_SIGNAL void failed (QString why);
  private:
    void send (QByteArray const& cmd);               // rotctld
    void sendPst (int azimuth, int elevation);       // PstRotator UDP
    Protocol proto_ {Rotctld};
    QPointer<QTcpSocket> sock_;
    QPointer<QUdpSocket> udp_;
    QString host_ {"127.0.0.1"};
    quint16 port_ {4533};
    QByteArray buf_;
    int az_ {-1};
    QString lastError_;   // ultimo errore scritto nel registro (voce 428)
  };
}

#endif
