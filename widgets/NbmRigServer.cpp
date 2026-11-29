// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmRigServer.hpp"

#include <QHostAddress>
#include <QTcpServer>
#include <QTcpSocket>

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
}
