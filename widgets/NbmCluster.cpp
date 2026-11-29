// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmCluster.hpp"

#include <QRegularExpression>
#include <QTcpSocket>
#include <QTimer>

#include "Logger.hpp"
#include "qt_helpers.hpp"

namespace nbm
{
  bool ClusterSpot::parse (QString const& text, ClusterSpot & out, QDateTime const& now)
  {
    static QRegularExpression const re {
      R"(^DX de\s+([A-Z0-9/#\-]+?)[:\s-]*\s+(\d+(?:\.\d+)?)\s+([A-Z0-9/]+)\s+(.*?)\s*(\d{4})Z(?:\s+\S+)?\s*$)",
      QRegularExpression::CaseInsensitiveOption};
    auto const m = re.match (text.trimmed ());
    if (!m.hasMatch ()) return false;
    out.spotter = m.captured (1).toUpper ();
    out.kHz = m.captured (2).toDouble ();
    out.dx = m.captured (3).toUpper ();
    out.comment = m.captured (4).trimmed ();
    auto const hhmm = m.captured (5);
    QTime const t {hhmm.left (2).toInt (), hhmm.mid (2).toInt ()};
    QDateTime when {now.date (), t, Qt::UTC};
    if (when > now.addSecs (300)) when = when.addDays (-1);   // spot di ieri sera
    out.utc = when;
    static QRegularExpression const grid {R"(\b([A-R]{2}[0-9]{2}(?:[A-X]{2})?)\b)", QRegularExpression::CaseInsensitiveOption};
    auto const g = grid.match (out.comment);
    out.grid = g.hasMatch () ? g.captured (1).toUpper () : QString {};
    return out.kHz > 0 && !out.dx.isEmpty ();
  }

  QString ClusterSpot::band () const
  {
    struct B {double lo, hi; char const * name;};
    static B const bands[] = {
      {1800, 2000, "160m"}, {3500, 4000, "80m"}, {5250, 5450, "60m"}, {7000, 7300, "40m"},
      {10100, 10150, "30m"}, {14000, 14350, "20m"}, {18068, 18168, "17m"}, {21000, 21450, "15m"},
      {24890, 24990, "12m"}, {28000, 29700, "10m"}, {50000, 54000, "6m"}, {70000, 71000, "4m"},
      {144000, 148000, "2m"}, {430000, 440000, "70cm"}, {1240000, 1300000, "23cm"}};
    for (auto const& b : bands) if (kHz >= b.lo && kHz <= b.hi) return b.name;
    return {};
  }

  QString ClusterSpot::mode () const
  {
    auto const c = comment.toUpper ();
    for (auto const m : {"MSK144", "Q65", "FT8", "FT4", "JT65", "FSK441", "WSPR"})
      if (c.contains (m)) return m;
    if (c.contains ("CW") || c.contains ("SSB")) return "CW/SSB";
    // frequenze tipiche
    if (qAbs (kHz - 144174.0) < 2 || qAbs (kHz - 50313.0) < 2 || qAbs (kHz - 50323.0) < 2
        || qAbs (kHz - 432174.0) < 2 || qAbs (kHz - 70154.0) < 2) return "FT8";
    if (qAbs (kHz - 144360.0) < 5 || qAbs (kHz - 50280.0) < 5) return "MSK144";
    return "CW/SSB";
  }

  ClusterClient::ClusterClient (QObject * parent)
    : QObject {parent}
    , socket_ {new QTcpSocket {this}}
    , retry_ {new QTimer {this}}
  {
    retry_->setSingleShot (true);
    connect (socket_, &QTcpSocket::readyRead, this, &ClusterClient::onReadyRead);
    connect (socket_, &QTcpSocket::connected, this, &ClusterClient::onConnected);
    connect (socket_, &QTcpSocket::disconnected, this, &ClusterClient::onDisconnected);
    connect (socket_, &QAbstractSocket::errorOccurred, this, [this] (QAbstractSocket::SocketError) {
        LOG_INFO ("DX cluster " << current_ << ": " << socket_->errorString ());
        Q_EMIT stateChanged (tr ("error: %1").arg (socket_->errorString ()));
        if (socket_->state () == QAbstractSocket::UnconnectedState) onDisconnected ();
      });
    connect (retry_, &QTimer::timeout, this, [this] {
        if (!wanted_) return;
        // dopo due tentativi falliti prova il server di riserva, se c'e'
        bool const backup = settings_.useBackup && !settings_.backup.isEmpty () && failures_ % 4 >= 2;
        openServer (backup ? settings_.backup : settings_.server);
      });
  }

  void ClusterClient::setSettings (ClusterSettings const& s) {settings_ = s;}

  bool ClusterClient::isConnected () const {return socket_->state () == QAbstractSocket::ConnectedState;}

  void ClusterClient::connectToCluster ()
  {
    wanted_ = true;
    failures_ = 0;
    openServer (settings_.server);
  }

  void ClusterClient::openServer (QString const& hostPort)
  {
    socket_->abort ();
    buffer_.clear ();
    loggedIn_ = false;
    current_ = hostPort.trimmed ();
    auto const parts = current_.split (':');
    auto const host = parts.value (0);
    auto const port = quint16 (parts.value (1, "7300").toUInt ());
    if (host.isEmpty () || !port)
      {
        Q_EMIT stateChanged (tr ("no server"));
        return;
      }
    LOG_INFO ("DX cluster: collegamento a " << host << ':' << port);
    Q_EMIT stateChanged (tr ("connecting to %1").arg (current_));
    socket_->connectToHost (host, port);
  }

  void ClusterClient::disconnectFromCluster ()
  {
    wanted_ = false;
    retry_->stop ();
    if (isConnected ()) socket_->write ("bye\r\n");
    socket_->disconnectFromHost ();
    Q_EMIT stateChanged (tr ("disconnected"));
  }

  void ClusterClient::onConnected ()
  {
    failures_ = 0;
    LOG_INFO ("DX cluster: collegato a " << current_);
    Q_EMIT stateChanged (tr ("connected"));
  }

  void ClusterClient::onDisconnected ()
  {
    loggedIn_ = false;
    if (!wanted_) return;
    ++failures_;
    Q_EMIT stateChanged (tr ("disconnected"));
    if (settings_.autoReconnect && !retry_->isActive ())
      {
        int const wait = qMin (60, 5 * failures_);
        LOG_INFO ("DX cluster: nuovo tentativo tra " << wait << " s");
        retry_->start (wait * 1000);
      }
  }

  void ClusterClient::sendCommand (QString const& command)
  {
    if (!isConnected () || !loggedIn_)
      {
        // non ancora collegato: il comando aspetta il login (lo spot non si perde)
        pending_ << command;
        LOG_INFO ("DX cluster: comando in attesa del collegamento: " << command);
        if (!isConnected () && socket_->state () == QAbstractSocket::UnconnectedState)
          {
            wanted_ = true;
            failures_ = 0;
            openServer (settings_.server);
          }
        return;
      }
    LOG_INFO ("DX cluster: comando " << command);
    socket_->write (command.toLatin1 () + "\r\n");
  }

  void ClusterClient::sendSpot (double kHz, QString const& call, QString const& comment)
  {
    sendCommand (QString {"DX %1 %2 %3"}.arg (QString::number (kHz, 'f', 1), call, comment.left (30)));
  }

  void ClusterClient::onReadyRead ()
  {
    buffer_ += socket_->readAll ();
    // prompt senza a capo: "login:", "Please enter your call:", "password:"
    auto const pending = QString::fromLatin1 (buffer_).toLower ();
    if (!loggedIn_ && (pending.contains ("login:") || pending.contains ("your call") || pending.contains ("call:")))
      {
        socket_->write (settings_.callsign.toLatin1 () + "\r\n");
        loggedIn_ = true;
        buffer_.clear ();
        QTimer::singleShot (1500, this, [this] {
            for (auto const& c : settings_.startup) if (!c.trimmed ().isEmpty ()) sendCommand (c.trimmed ());
            auto const queued = pending_;
            pending_.clear ();
            for (auto const& c : queued) sendCommand (c);
          });
        Q_EMIT stateChanged (tr ("connected as %1").arg (settings_.callsign));
        return;
      }
    if (pending.contains ("password:") && !settings_.password.isEmpty ())
      {
        socket_->write (settings_.password.toLatin1 () + "\r\n");
        buffer_.clear ();
        return;
      }
    int nl;
    while ((nl = buffer_.indexOf ('\n')) >= 0)
      {
        auto const text = QString::fromLatin1 (buffer_.left (nl)).remove ('\r').remove (QChar {7});
        buffer_.remove (0, nl + 1);
        Q_EMIT line (text);
        ClusterSpot s;
        if (ClusterSpot::parse (text, s)) Q_EMIT spot (s);
      }
  }
}
