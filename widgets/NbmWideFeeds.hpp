// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (12/12, voce 393, IC8TEM: «1 2 3» sulle funzioni di JTSkimmer di VE3NEA, gruppo 2 «per altri
// programmi»): le decodifiche verso gli altri programmi della stazione. Tutto spento di serie.
//  - F17 server cluster DX (telnet, porta 7300): spot «DX de» dalle decodifiche della banda larga e della radio, per
//    N1MM+, DXLog, Log4OM, ponti verso RBN. Solo questo computer, a meno di «anche dalla rete».
//  - F16 UDP nel formato WSJT-X per le righe della banda larga, con un nome di client suo («… - WIDE») e lo Status con
//    la dial del canale: GridTracker e i log non credono che la radio abbia cambiato frequenza.
//  - F15 file ALL_WIDE_aaaammgg.TXT (uno al giorno) accanto ad ALL.TXT: con 14 canali sono decine di migliaia di righe
//    al giorno, in ALL.TXT darebbero fastidio. Si scrive a blocchi ogni 5 s, non a ogni riga.
// Costo sui PC vecchi: trascurabile (qualche riga di testo per periodo; nessun thread in piu').
#ifndef NBM_WIDE_FEEDS_HPP
#define NBM_WIDE_FEEDS_HPP

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include "widgets/NbmSpotFormat.hpp"

class QTcpServer;
class QTcpSocket;
class QTimer;
class MessageClient;

namespace nbm
{
  // server telnet minimo: chiede il nominativo, poi manda gli spot; i comandi del cliente si ignorano (risponde col
  // prompt), «bye»/«quit» chiudono. Al massimo 10 clienti; chi non legge piu' (oltre 256 KB in coda) si stacca.
  class SpotServer final : public QObject
  {
    Q_OBJECT
  public:
    explicit SpotServer (QObject * parent = nullptr);
    bool start (quint16 port, bool lan);
    void stop ();
    bool running () const;
    QString error () const {return error_;}
    int clients () const;
    void send (QString const& line);         // senza fine riga
    quint16 port () const {return port_;}
    bool lan () const {return lan_;}
  private:
    void onConnection ();
    void onRead (QTcpSocket *);
    QTcpServer * server_;
    QHash<QTcpSocket *, QString> users_;     // nominativo (vuoto = non ancora entrato)
    QHash<QTcpSocket *, QByteArray> inbuf_;
    QString error_;
    quint16 port_ {0};
    bool lan_ {false};
  };

  class WideFeeds final : public QObject
  {
    Q_OBJECT
  public:
    explicit WideFeeds (QObject * parent = nullptr);
    ~WideFeeds () override;

    struct Udp
    {
      QString id, server; quint16 port {0}; QStringList interfaces; int ttl {1};
      bool operator== (Udp const& o) const
      {
        return id == o.id && server == o.server && port == o.port && interfaces == o.interfaces && ttl == o.ttl;
      }
    };
    void setSpotServer (bool on, quint16 port, bool lan);
    void setUdp (bool on, Udp const&);
    void setAllWide (bool on, QString const& dir);
    void setStation (QString const& myCall, QString const& myGrid) {myCall_ = myCall; myGrid_ = myGrid;}
    bool spotServerOn () const;
    QString spotServerError () const;

    // una riga della banda larga (dial del canale + nota) e una della radio (frequenza vera = dial + nota)
    void wideDecode (QString const& utc, double dialHz, int audioHz, int db, QString const& message, QString const& mode);
    // unsure: riga a priori, incerta o tardiva (DecodedText::message () ha gia' tolto le marche: le sa solo chi chiama)
    void mainDecode (QString const& utc, double dialHz, int audioHz, int db, QString const& message, QString const& mode,
                     bool unsure);

  private:
    void spot (QString const& utc, double dialHz, int audioHz, int db, QString const& message, QString const& mode);
    void flushAllWide ();
    void cleanAllWide ();
    bool udpOn_ {false};
    Udp udpCfg_;
    QString cleanedDay_;
    QPointer<SpotServer> server_;
    MessageClient * udp_ {nullptr};
    double udpDial_ {-1};
    QString udpMode_;
    bool allWide_ {false};
    QString allWideDir_;
    QHash<QString, QStringList> allWideBuf_;   // righe per giorno (aaaammgg), scritte ogni 5 s
    QTimer * flush_;
    QString myCall_, myGrid_;
    spot::Recent recent_;
  };
}

#endif
