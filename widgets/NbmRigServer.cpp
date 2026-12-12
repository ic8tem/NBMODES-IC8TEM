// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmRigServer.hpp"

#include <QHostAddress>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QWebSocket>
#include <QWebSocketServer>

#include "Logger.hpp"
#include "qt_helpers.hpp"

namespace nbm
{
  namespace
  {
    // \dump_state, protocollo 0 (accettato da Hamlib 3.x e 4.x net rigctl)
    char const * const kDumpState =
      "0\n2\n2\n"
      "150000.000000 1500000000.000000 0x1ff -1 -1 0x10000003 0x3\n"
      "0 0 0 0 0 0 0\n"
      "150000.000000 1500000000.000000 0x1ff 5000 100000 0x10000003 0x3\n"
      "0 0 0 0 0 0 0\n"
      "0x1ff 1\n0x1ff 0\n0 0\n"
      "0x1e 2400\n0x2 500\n0x1 8000\n0x1 2400\n0x20 15000\n0x20 8000\n0x40 230000\n0 0\n"
      "9990\n9990\n10000\n0\n10\n10 20 30\n"
      "0x3effffff\n0x3effffff\n0x7fffffff\n0x7fffffff\n0x7fffffff\n0x7fffffff\n";

    QString rprt (int code) {return QString {"RPRT %1\n"}.arg (code);}
  }

  RigctlServer::RigctlServer (RigView view, QObject * parent)
    : QObject {parent}
    , view_ {std::move (view)}
    , server_ {new QTcpServer {this}}
  {
    connect (server_, &QTcpServer::newConnection, this, &RigctlServer::onConnection);
  }

  bool RigctlServer::start (quint16 port)
  {
    if (server_->isListening ()) server_->close ();
    // solo questo computer: gli altri programmi della stazione girano qui
    bool const ok = server_->listen (QHostAddress::LocalHost, port);
    if (ok) LOG_INFO ("Server rigctld attivo su 127.0.0.1:" << port);
    else LOG_WARN ("Server rigctld non avviato sulla porta " << port << ": " << server_->errorString ());
    return ok;
  }

  void RigctlServer::stop ()
  {
    if (server_->isListening ())
      {
        server_->close ();
        LOG_INFO ("Server rigctld fermato");
      }
  }

  bool RigctlServer::running () const {return server_->isListening ();}
  quint16 RigctlServer::port () const {return server_->serverPort ();}

  QString RigctlServer::reply (QString const& raw)
  {
    auto line = raw.trimmed ();
    if (line.startsWith ('+') || line.startsWith (';') || line.startsWith ('|')) line = line.mid (1).trimmed ();
    if (line.isEmpty ()) return {};
    auto const parts = line.split (' ', Qt::SkipEmptyParts);
    auto cmd = parts.value (0);
    if (cmd.startsWith ('\\')) cmd = cmd.mid (1);
    auto const arg = parts.value (1);
    if (cmd == "q" || cmd == "Q" || cmd == "quit") return {};
    if (cmd == "f" || cmd == "get_freq") return QString {"%1\n"}.arg (view_.frequency ? view_.frequency () : 0);
    if (cmd == "F" || cmd == "set_freq")
      {
        bool ok = false;
        auto const hz = qint64 (arg.toDouble (&ok) + 0.5);
        if (!ok || hz <= 0) return rprt (-1);
        return rprt (view_.setFrequency && view_.setFrequency (hz) ? 0 : -9);
      }
    if (cmd == "m" || cmd == "get_mode") return QString {"%1\n3000\n"}.arg (view_.mode ? view_.mode () : QString {"PKTUSB"});
    if (cmd == "M" || cmd == "set_mode") return rprt (0);   // il modo lo decide NBMODES
    if (cmd == "t" || cmd == "get_ptt") return QString {"%1\n"}.arg (view_.ptt && view_.ptt () ? 1 : 0);
    if (cmd == "T" || cmd == "set_ptt") return rprt (-11);  // il PTT resta di NBMODES
    if (cmd == "v" || cmd == "get_vfo") return "VFOA\n";
    if (cmd == "V" || cmd == "set_vfo") return rprt (0);
    if (cmd == "s" || cmd == "get_split_vfo") return "0\nVFOA\n";
    if (cmd == "S" || cmd == "set_split_vfo") return rprt (0);
    if (cmd == "chk_vfo") return "0\n";
    if (cmd == "dump_state") return kDumpState;
    if (cmd == "get_powerstat") return "1\n";
    if (cmd == "get_info" || cmd == "_") return "NBMODES-IC8TEM\n";
    if (cmd == "l" || cmd == "get_level") return "0\n";
    return rprt (-4);   // non implementato
  }

  void RigctlServer::onConnection ()
  {
    while (auto * s = server_->nextPendingConnection ())
      {
        LOG_INFO ("rigctld: collegato " << s->peerAddress ().toString () << ':' << s->peerPort ());
        connect (s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
        connect (s, &QTcpSocket::readyRead, this, [this, s] {
            while (s->canReadLine ())
              {
                auto const line = QString::fromLatin1 (s->readLine ());
                auto const out = reply (line);
                auto const t = line.trimmed ();
                if (out.isEmpty () && (t == "q" || t == "Q" || t == "\\quit" || t == "quit"))
                  {
                    s->disconnectFromHost ();
                    return;
                  }
                if (!out.isEmpty ()) s->write (out.toLatin1 ());
              }
          });
      }
  }

  // ---------------------------------------------------------------- TCI
  namespace
  {
    QString tciMode (QString const& rigMode)
    {
      auto const m = rigMode.toUpper ();
      if (m.contains ("LSB")) return "lsb";
      if (m == "CW") return "cw";
      if (m == "AM") return "am";
      if (m == "FM") return "nfm";
      return m.startsWith ("PKT") ? "digu" : "usb";
    }
  }

  TciServer::TciServer (RigView view, QObject * parent)
    : QObject {parent}
    , view_ {std::move (view)}
    , server_ {new QWebSocketServer {"NBMODES-IC8TEM TCI", QWebSocketServer::NonSecureMode, this}}
    , timer_ {new QTimer {this}}
  {
    connect (server_, &QWebSocketServer::newConnection, this, &TciServer::onConnection);
    connect (timer_, &QTimer::timeout, this, &TciServer::poll);
    timer_->setInterval (300);
  }

  bool TciServer::start (quint16 port)
  {
    if (server_->isListening ()) server_->close ();
    // solo in locale, come il server rigctld
    if (!server_->listen (QHostAddress::LocalHost, port))
      {
        LOG_ERROR ("TCI server: porta " << port << " non disponibile: " << server_->errorString ());
        return false;
      }
    // IC8TEM-Claude (12/12, voce 397 C10, IC8TEM: "Timer inutili"): il controllo ogni 300 ms gira solo con almeno un
    // programma collegato (prima girava sempre e tornava subito senza clienti); parte in onConnection
    if (!clients_.isEmpty ()) timer_->start ();
    LOG_INFO ("TCI server acceso su 127.0.0.1:" << port);
    return true;
  }

  void TciServer::stop ()
  {
    timer_->stop ();
    for (auto const& c : clients_) if (c) c->close ();
    clients_.clear ();
    if (server_->isListening ())
      {
        server_->close ();
        LOG_INFO ("TCI server spento");
      }
  }

  bool TciServer::running () const {return server_->isListening ();}
  quint16 TciServer::port () const {return server_->serverPort ();}

  QStringList TciServer::greeting () const
  {
    auto const f = view_.frequency ? view_.frequency () : 0;
    auto const mode = tciMode (view_.mode ? view_.mode () : QString {});
    bool const tx = view_.ptt && view_.ptt ();
    return {
      "protocol:ExpertSDR3,1.9;", "device:NBMODES-IC8TEM;", "receive_only:false;",
      "trx_count:1;", "channels_count:1;", "vfo_limits:10000,2000000000;", "if_limits:-48000,48000;",
      "modulations_list:am,lsb,usb,cw,nfm,digl,digu;",
      QString {"dds:0,%1;"}.arg (f), "if:0,0,0;", QString {"vfo:0,0,%1;"}.arg (f),
      QString {"modulation:0,%1;"}.arg (mode), QString {"trx:0,%1;"}.arg (tx ? "true" : "false"),
      "rx_enable:0,true;", "ready;"};
  }

  QStringList TciServer::reply (QString const& command)
  {
    auto const c = command.trimmed ();
    if (c.isEmpty ()) return {};
    auto const colon = c.indexOf (':');
    auto const name = (colon < 0 ? c : c.left (colon)).toLower ();
    auto const args = colon < 0 ? QStringList {} : c.mid (colon + 1).split (',');
    auto const f = view_.frequency ? view_.frequency () : 0;
    if (name == "start" || name == "stop") return {name + ';'};
    if (name == "vfo" || name == "dds")
      {
        int const valueAt = name == "vfo" ? 2 : 1;
        if (args.size () > valueAt)
          {
            bool ok {false};
            auto const hz = args.at (valueAt).trimmed ().toLongLong (&ok);
            if (!ok || hz <= 0 || (name == "vfo" && args.at (1).trimmed () != "0")
                || !view_.setFrequency || !view_.setFrequency (hz))
              {
                LOG_INFO ("TCI server: frequenza rifiutata: " << c);
              }
            else
              {
                lastFreq_ = hz;
                LOG_INFO ("TCI server: frequenza impostata da un altro programma " << hz);
              }
          }
        auto const now = view_.frequency ? view_.frequency () : f;
        if (name == "vfo")
          {
            auto const ch = args.size () > 1 ? args.at (1).trimmed () : QString {"0"};
            return {QString {"vfo:0,%1,%2;"}.arg (ch).arg (ch == "0" ? now : 0)};
          }
        return {QString {"dds:0,%1;"}.arg (now)};
      }
    if (name == "modulation") return {QString {"modulation:0,%1;"}.arg (tciMode (view_.mode ? view_.mode () : QString {}))};
    if (name == "trx")
      {
        // la trasmissione resta di NBMODES: una richiesta "trx:0,true" riceve lo stato reale
        if (args.size () > 1) LOG_INFO ("TCI server: richiesta di trasmissione ignorata: " << c);
        return {QString {"trx:0,%1;"}.arg (view_.ptt && view_.ptt () ? "true" : "false")};
      }
    if (name == "if") return {"if:0,0,0;"};
    if (name == "rx_enable") return {"rx_enable:0,true;"};
    if (name == "protocol" || name == "device" || name == "ready") return greeting ();
    return {};
  }

  void TciServer::onConnection ()
  {
    while (auto * s = server_->nextPendingConnection ())
      {
        LOG_INFO ("TCI server: collegato " << s->peerAddress ().toString () << ':' << s->peerPort ());
        clients_ << QPointer<QWebSocket> {s};
        if (!timer_->isActive ()) timer_->start ();   // voce 397 C10
        connect (s, &QWebSocket::textMessageReceived, this, [this, s] (QString const& msg) {
            for (auto const& part : msg.split (';', SkipEmptyParts))
              for (auto const& r : reply (part)) s->sendTextMessage (r);
          });
        connect (s, &QWebSocket::disconnected, this, [this, s] {
            LOG_INFO ("TCI server: scollegato");
            clients_.removeAll (QPointer<QWebSocket> {s});
            clients_.removeAll (QPointer<QWebSocket> {});   // voce 397 C10: anche i gia' distrutti
            if (clients_.isEmpty ()) timer_->stop ();
            s->deleteLater ();
          });
        for (auto const& r : greeting ()) s->sendTextMessage (r);
      }
  }

  void TciServer::poll ()
  {
    if (clients_.isEmpty ()) return;
    auto const f = view_.frequency ? view_.frequency () : 0;
    bool const tx = view_.ptt && view_.ptt ();
    QStringList out;
    if (f != lastFreq_)
      {
        lastFreq_ = f;
        out << QString {"dds:0,%1;"}.arg (f) << QString {"vfo:0,0,%1;"}.arg (f);
      }
    if (tx != lastPtt_)
      {
        lastPtt_ = tx;
        out << QString {"trx:0,%1;"}.arg (tx ? "true" : "false");
      }
    for (auto const& c : clients_)
      if (c) for (auto const& r : out) c->sendTextMessage (r);
  }
}
