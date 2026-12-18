#ifndef NBM_NTP_HPP
#define NBM_NTP_HPP

// NBMODES-IC8TEM: controllo dell'orologio del PC con un server NTP (SNTP, RFC 4330).
// Misura soltanto lo scarto: l'orologio di Windows lo corregge il sistema (o un programma apposito).
// IC8TEM-Claude (17/12): se il server scelto non risponde si provano i server di riserva, uno dopo l'altro.

#include <QHostAddress>
#include <QObject>
#include <QString>
#include <QStringList>

class QUdpSocket;
class QTimer;

namespace nbm
{
  class NtpCheck : public QObject
  {
    Q_OBJECT
  public:
    explicit NtpCheck (QObject * parent = nullptr);
    // la misura di prima resta finche' non arriva quella del server nuovo (revisione 17/12: senza misura il DT
    // correggerebbe da solo per qualche secondo)
    void setServer (QString const& s) {server_ = s; error_.clear ();}
    QString server () const {return server_;}
    QString usedServer () const {return used_;}      // server che ha dato l'ultima misura (anche di riserva)
    void start (int intervalMs);
    void query ();
    bool valid () const {return valid_;}
    double offsetSeconds () const {return offset_;}   // positivo = orologio del PC avanti
    double delaySeconds () const {return delay_;}
    QString error () const {return error_;}
    // conversione dei tempi NTP (per i collaudi)
    static double offsetFrom (double t1, double t2, double t3, double t4) {return ((t2 - t1) + (t3 - t4)) / 2.;}
    // server da provare: quello scelto, poi le riserve (senza doppioni, senza vuoti)
    // IC8TEM-Claude (17/12): riserve di grandi gestori, raggiungibili anche dove pool.ntp.org e' bloccato
    static QStringList serverList (QString const& chosen)
    {
      QStringList out;
      for (auto const& s : {chosen.trimmed (), QStringLiteral ("pool.ntp.org"), QStringLiteral ("time.google.com"),
                            QStringLiteral ("time.cloudflare.com"), QStringLiteral ("time.windows.com")})
        if (!s.isEmpty () && !out.contains (s, Qt::CaseInsensitive)) out << s;
      return out;
    }
    // una misura vecchia resta buona se l'ultima ronda di server e' fallita da poco (la deriva di un PC e' lenta)
    static constexpr qint64 kKeepValidMs = 30 * 60 * 1000;
  Q_SIGNALS:
    void measured (double offset, double delay);
    void failed ();                                   // nessun server ha risposto (la misura puo' restare valida)
  private:
    void tryServer ();
    void next (QString const& why);
    void readReply ();
    QUdpSocket * sock_;
    QTimer * timer_;
    QTimer * timeout_;
    QString server_ {"pool.ntp.org"};
    QString used_;
    QStringList round_;          // server della ronda in corso
    int index_ {0};
    quint32 gen_ {0};            // ronda/tentativo in corso: le risposte e le ricerche vecchie si scartano
    bool waiting_ {false};
    QHostAddress addr_;
    double sentAt_ {0.};
    QByteArray sentTs_;          // transmit timestamp inviato: la risposta lo deve riportare (originate timestamp)
    bool valid_ {false};
    qint64 lastOkMs_ {0};
    double offset_ {0.};
    double delay_ {0.};
    QString error_;
  };
}

#endif
