// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (12/12, voce 393): uscite per gli altri programmi (vedi NbmWideFeeds.hpp)
#include "widgets/NbmWideFeeds.hpp"
#include "widgets/NbmWideWatch.hpp"
#include "Network/MessageClient.hpp"
#include "revision_utils.hpp"
#include "Logger.hpp"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTextStream>
#include <QTime>
#include <QTimer>

#include "moc_NbmWideFeeds.cpp"

namespace nbm
{
  namespace
  {
    QByteArray const kPrompt = "NBMODES >\r\n";
    // revisione: «call:» come RBN, AR-Cluster e CC Cluster (l'accesso automatico dei programmi di log cerca «call:» o
    // «login:»; «callsign:» non conteneva nessuno dei due)
    QByteArray const kLogin = "Please enter your call: ";
    int constexpr kMaxClients {10};
    qint64 constexpr kMaxQueue {256 * 1024};
    int constexpr kLoginMs {60000};

    // revisione: le negoziazioni telnet (PuTTY: WILL TSPEED, NEW-ENVIRON, LINEMODE) hanno byte stampabili che finivano
    // nel nominativo; si tolgono IAC + comando + opzione e le sottonegoziazioni IAC SB ... IAC SE
    QByteArray stripTelnet (QByteArray const& in)
    {
      QByteArray out;
      out.reserve (in.size ());
      for (int i = 0; i < in.size (); ++i)
        {
          auto const c = quint8 (in[i]);
          if (c != 0xFF) {out += in[i]; continue;}
          if (i + 1 >= in.size ()) break;
          auto const cmd = quint8 (in[i + 1]);
          if (cmd == 0xFF) {++i; continue;}                    // 0xFF letterale: non e' testo
          if (cmd == 0xFA)                                      // SB ... IAC SE
            {
              int const se = in.indexOf ("\xFF\xF0", i + 2);
              i = se < 0 ? in.size () : se + 1;
              continue;
            }
          i += cmd >= 0xFB && cmd <= 0xFE ? 2 : 1;               // WILL/WONT/DO/DONT + opzione, oppure comando semplice
        }
      return out;
    }
  }

  SpotServer::SpotServer (QObject * parent)
    : QObject {parent}
    , server_ {new QTcpServer {this}}
  {
    connect (server_, &QTcpServer::newConnection, this, &SpotServer::onConnection);
  }

  bool SpotServer::start (quint16 port, bool lan)
  {
    if (server_->isListening ()) server_->close ();
    error_.clear ();
    port_ = port;
    lan_ = lan;
    bool const ok = server_->listen (lan ? QHostAddress {QHostAddress::AnyIPv4} : QHostAddress {QHostAddress::LocalHost}, port);
    if (ok) LOG_INFO ("Server cluster DX attivo su " << (lan ? "0.0.0.0" : "127.0.0.1") << ":" << port);
    else
      {
        error_ = server_->errorString ();
        LOG_WARN ("Server cluster DX non avviato sulla porta " << port << ": " << error_.toStdString ());
      }
    return ok;
  }

  void SpotServer::stop ()
  {
    for (auto * s : users_.keys ()) s->disconnectFromHost ();
    if (server_->isListening ())
      {
        server_->close ();
        LOG_INFO ("Server cluster DX fermato");
      }
  }

  bool SpotServer::running () const {return server_->isListening ();}

  int SpotServer::clients () const {return users_.size ();}

  void SpotServer::onConnection ()
  {
    while (auto * s = server_->nextPendingConnection ())
      {
        if (users_.size () >= kMaxClients)
          {
            // revisione: deleteLater subito chiudeva il socket prima che il messaggio uscisse
            connect (s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
            s->write ("Too many connections\r\n");
            s->disconnectFromHost ();
            continue;
          }
        users_.insert (s, {});
        connect (s, &QTcpSocket::readyRead, this, [this, s] {onRead (s);});
        connect (s, &QTcpSocket::disconnected, this, [this, s] {
            if (!users_.value (s).isEmpty ()) LOG_INFO ("Server cluster DX: " << users_.value (s).toStdString () << " uscito");
            users_.remove (s);
            inbuf_.remove (s);
            s->deleteLater ();
          });
        s->write ("NBMODES-IC8TEM DX cluster server\r\n" + kLogin);
        // revisione: chi non da' il nominativo entro un minuto lascia il posto (10 connessioni mute bloccavano i logger)
        QTimer::singleShot (kLoginMs, s, [this, s] {
            if (users_.contains (s) && users_.value (s).isEmpty ()) s->abort ();
          });
      }
  }

  void SpotServer::onRead (QTcpSocket * s)
  {
    // revisione: chi manda righe e non legge le risposte riempiva la coda di scrittura senza limite; abort() emette
    // disconnected subito (la voce di inbuf_ sparisce): si esce senza toccare altro
    if (s->bytesToWrite () > kMaxQueue)
      {
        LOG_WARN ("Server cluster DX: " << s->peerAddress ().toString ().toStdString () << " non legge, staccato");
        s->abort ();
        return;
      }
    auto& buf = inbuf_[s];
    buf += stripTelnet (s->readAll ());
    if (buf.size () > 4096) buf = buf.right (1024);       // niente memoria senza limiti da un cliente che non manda a capo
    int nl;
    // revisione: anche le righe chiuse dal solo CR; le righe vuote (anche quella fra CR e LF) non hanno risposta
    while ((nl = buf.indexOf ('\n')) >= 0 || (nl = buf.indexOf ('\r')) >= 0)
      {
        QString line;
        for (char ch : buf.left (nl)) if (ch >= 0x20 && ch < 0x7f) line += QLatin1Char {ch};
        buf.remove (0, nl + 1);
        line = line.trimmed ();
        if (line.isEmpty ()) continue;
        if (users_.value (s).isEmpty ())
          {
            static QRegularExpression const callRe {"^[A-Za-z0-9/\\-]{3,15}$"};
            if (!callRe.match (line).hasMatch ())
              {
                s->write (kLogin);
                continue;
              }
            users_[s] = line.toUpper ();
            LOG_INFO ("Server cluster DX: entrato " << users_[s].toStdString () << " da " << s->peerAddress ().toString ().toStdString ());
            s->write ("Hello " + users_[s].toLatin1 () + ", spots from the NBMODES-IC8TEM decoders follow\r\n");
            s->write (kPrompt);
            continue;
          }
        auto const cmd = line.toLower ();
        if (cmd == "bye" || cmd == "quit" || cmd == "q" || cmd == "exit")
          {
            s->write ("73\r\n");
            s->disconnectFromHost ();
            return;
          }
        s->write (kPrompt);                                // set/…, sh/dx …: non servono, si risponde col prompt
      }
  }

  void SpotServer::send (QString const& line)
  {
    QByteArray const out = line.toLatin1 () + "\r\n";
    // revisione: abort() emette disconnected subito e la lambda toglie il socket da users_: dentro il ciclo l'iteratore
    // diventava invalido (crash al primo spot dopo un logger bloccato). Si staccano dopo il ciclo.
    QList<QTcpSocket *> stuck;
    for (auto it = users_.cbegin (); it != users_.cend (); ++it)
      {
        if (it.value ().isEmpty ()) continue;
        if (it.key ()->bytesToWrite () > kMaxQueue)
          {
            LOG_WARN ("Server cluster DX: " << it.value ().toStdString () << " non legge, staccato");
            stuck << it.key ();
            continue;
          }
        it.key ()->write (out);
      }
    for (auto * s : stuck) s->abort ();
  }

  WideFeeds::WideFeeds (QObject * parent)
    : QObject {parent}
    , flush_ {new QTimer {this}}
  {
    flush_->setSingleShot (true);
    flush_->setInterval (5000);
    connect (flush_, &QTimer::timeout, this, &WideFeeds::flushAllWide);
  }

  WideFeeds::~WideFeeds ()
  {
    flushAllWide ();
  }

  void WideFeeds::setSpotServer (bool on, quint16 port, bool lan)
  {
    if (!on)
      {
        if (server_) {server_->stop (); delete server_.data ();}
        return;
      }
    if (!server_) server_ = new SpotServer {this};
    if (server_->running () && server_->port () == port && server_->lan () == lan) return;   // revisione: niente riavvio per altre caselle
    server_->start (port, lan);
  }

  bool WideFeeds::spotServerOn () const {return server_ && server_->running ();}
  QString WideFeeds::spotServerError () const {return server_ ? server_->error () : QString {};}

  void WideFeeds::setUdp (bool on, Udp const& u)
  {
    // revisione: il client nasce alla prima riga della banda larga (prima, con la casella accesa, GridTracker e JTAlert
    // vedevano sempre una seconda istanza vuota anche senza ascolto largo), e si rifa' solo se cambia qualcosa
    bool const want = on && !u.server.isEmpty () && u.port;
    if (want == udpOn_ && u == udpCfg_) return;
    delete udp_;            // il distruttore di MessageClient manda Close al server
    udp_ = nullptr;
    udpDial_ = -1;
    udpMode_.clear ();
    udpOn_ = want;
    udpCfg_ = u;
  }

  void WideFeeds::setAllWide (bool on, QString const& dir)
  {
    if (!on) flushAllWide ();
    allWide_ = on;
    allWideDir_ = dir;
    if (on) cleanAllWide ();
  }

  // revisione (disco dei PC vecchi: con 14 canali anche 100 MB al giorno): si tengono gli ultimi 30 giorni. Si
  // toccano solo i file ALL_WIDE_aaaammgg.TXT scritti da qui, mai ALL.TXT.
  void WideFeeds::cleanAllWide ()
  {
    auto const today = QDateTime::currentDateTimeUtc ().date ();
    auto const key = today.toString (QStringLiteral ("yyyyMMdd"));
    if (allWideDir_.isEmpty () || key == cleanedDay_) return;
    cleanedDay_ = key;
    QDir const dir {allWideDir_};
    static QRegularExpression const re {R"(^ALL_WIDE_(\d{8})\.TXT$)", QRegularExpression::CaseInsensitiveOption};
    for (auto const& name : dir.entryList ({QStringLiteral ("ALL_WIDE_*.TXT")}, QDir::Files))
      {
        auto const m = re.match (name);
        if (!m.hasMatch ()) continue;
        auto const d = QDate::fromString (m.captured (1), QStringLiteral ("yyyyMMdd"));
        if (d.isValid () && d.daysTo (today) > 30 && QFile::remove (dir.absoluteFilePath (name)))
          LOG_INFO ("ALL_WIDE: tolto " << name.toStdString () << " (piu' vecchio di 30 giorni)");
      }
  }

  void WideFeeds::wideDecode (QString const& utc, double dialHz, int audioHz, int db, QString const& message, QString const& mode)
  {
    if (allWide_)
      {
        auto const now = QDateTime::currentDateTimeUtc ();
        auto const day = spot::dateOf (utc, now.date (), now.time ().hour ());
        allWideBuf_[day.toString (QStringLiteral ("yyyyMMdd"))] << spot::allWideLine (day, utc, dialHz, mode, db, audioHz, message);
        if (!flush_->isActive ()) flush_->start ();
      }
    if (udpOn_ && !udp_)
      {
        udp_ = new MessageClient {udpCfg_.id, version (), revision (), udpCfg_.server, udpCfg_.port, udpCfg_.interfaces,
                                  udpCfg_.ttl, this};
        LOG_INFO ("Banda larga -> UDP: client " << udpCfg_.id.toStdString () << " verso " << udpCfg_.server.toStdString ()
                  << ":" << udpCfg_.port);
      }
    if (udp_)
      {
        // Status con la dial del canale prima delle sue righe (un periodo = un canale, quindi uno Status per periodo)
        if (dialHz != udpDial_ || mode != udpMode_)
          {
            udpDial_ = dialHz;
            udpMode_ = mode;
            quint32 const trp = mode == QLatin1String ("FT4") ? 7 : mode == QLatin1String ("FT2") ? 4 : 15;
            udp_->status_update (Radio::Frequency (qRound64 (dialHz)), mode, QString {}, QString {}, mode, false, false, false,
                                 quint32 (qMax (0, audioHz)), 0u, myCall_, myGrid_, QString {}, false, QString {}, false, 0, 0u,
                                 trp, QStringLiteral ("HF wide listening"), QString {});
          }
        static QRegularExpression const unsure {"\\?|\\sa[0-9]+$"};
        udp_->decode (true, QTime::fromString (utc.left (6), QStringLiteral ("hhmmss")), db, 0.0f, quint32 (qMax (0, audioHz)),
                      mode == QLatin1String ("FT4") ? QStringLiteral ("+")
                      : mode == QLatin1String ("MSK144") ? QStringLiteral ("&") : QStringLiteral ("~"), message,   // voce 394: «&» come WSJT-X
                      unsure.match (message).hasMatch (), false);
      }
    spot (utc, dialHz, audioHz, db, message, mode);
  }

  void WideFeeds::mainDecode (QString const& utc, double dialHz, int audioHz, int db, QString const& message, QString const& mode,
                              bool unsure)
  {
    if (!unsure) spot (utc, dialHz, audioHz, db, message, mode);
  }

  void WideFeeds::spot (QString const& utc, double dialHz, int audioHz, int db, QString const& message, QString const& mode)
  {
    if (!server_ || !server_->running () || server_->clients () == 0 || myCall_.isEmpty ()) return;
    static QRegularExpression const unsure {"\\?|\\sa[0-9]+$"};
    if (unsure.match (message).hasMatch ()) return;          // a priori o incerte: niente spot pubblici
    QString call, grid;
    WideWatch::callGridOf (message, call, grid);
    if (call.isEmpty () || call.compare (myCall_, Qt::CaseInsensitive) == 0) return;
    double const rf = dialHz + audioHz;
    if (!recent_.fresh (call + QLatin1Char {'|'} + spot::bandKey (rf) + QLatin1Char {'|'} + mode, QDateTime::currentMSecsSinceEpoch ()))
      return;
    bool const cq = message.startsWith (QStringLiteral ("CQ "));
    server_->send (spot::dxLine (myCall_ + QStringLiteral ("-#"), rf, call, spot::comment (mode, db, audioHz, cq, grid), utc.left (4)));
  }

  void WideFeeds::flushAllWide ()
  {
    if (allWideBuf_.isEmpty ()) return;
    cleanAllWide ();   // una volta al giorno
    for (auto it = allWideBuf_.begin (); it != allWideBuf_.end (); ++it)
      {
        QFile f {QDir {allWideDir_}.absoluteFilePath (QStringLiteral ("ALL_WIDE_%1.TXT").arg (it.key ()))};
        if (!f.open (QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
          {
            LOG_WARN ("ALL_WIDE: non posso scrivere " << f.fileName ().toStdString () << ": " << f.errorString ().toStdString ());
            continue;
          }
        QTextStream out {&f};
        for (auto const& l : it.value ()) out << l << '\n';
      }
    allWideBuf_.clear ();
  }
}
