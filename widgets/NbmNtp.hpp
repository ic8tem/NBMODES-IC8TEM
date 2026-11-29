#ifndef NBM_NTP_HPP
#define NBM_NTP_HPP

// NBMODES-IC8TEM: controllo dell'orologio del PC con un server NTP (SNTP, RFC 4330).
// Misura soltanto lo scarto: l'orologio di Windows lo corregge il sistema (o un programma apposito).

#include <QObject>
#include <QString>

class QUdpSocket;
class QTimer;

namespace nbm
{
  class NtpCheck : public QObject
  {
    Q_OBJECT
  public:
    explicit NtpCheck (QObject * parent = nullptr);
    void setServer (QString const& s) {server_ = s; valid_ = false; error_.clear ();}
    QString server () const {return server_;}
    void start (int intervalMs);
    void query ();
    bool valid () const {return valid_;}
    double offsetSeconds () const {return offset_;}   // positivo = orologio del PC avanti
    double delaySeconds () const {return delay_;}
    QString error () const {return error_;}
    // conversione dei tempi NTP (per i collaudi)
    static double offsetFrom (double t1, double t2, double t3, double t4) {return ((t2 - t1) + (t3 - t4)) / 2.;}
  Q_SIGNALS:
    void measured (double offset, double delay);
  private:
    void readReply ();
    QUdpSocket * sock_;
    QTimer * timer_;
    QTimer * timeout_;
    QString server_ {"pool.ntp.org"};
    double sentAt_ {0.};
    bool valid_ {false};
    double offset_ {0.};
    double delay_ {0.};
    QString error_;
  };
}

#endif
