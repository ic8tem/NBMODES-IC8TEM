// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmKstChat.hpp"
#include "../NbmAddressCheck.hpp"

#include <QRegularExpression>
#include <QTcpSocket>
#include <QTimer>

#include "Logger.hpp"
#include "qt_helpers.hpp"

namespace nbm
{
  // IC8TEM-Claude (8/12, bozzetto KST approvato): forme riconosciute, come le scrive ON4KST e come le legge QLog
  // (KSTChat.cpp, chatLineRE «HHMMZ CALL Name> testo»):
  //   "1056 IC8TEM  Costy> 105515 -3 ..."   "1056Z DM5KM Klaus> (IC8TEM) pse sked"   "IK7XYZ: hello"
  //   "1421 IK7XYZ Ciao a tutti" (vecchia forma, senza nome)
  // Il secondo gruppo deve somigliare a un nominativo (contiene una cifra).
  bool parseKstMessage (QString const& line, KstMessage & out)
  {
    static QRegularExpression const reName {
      R"(^\s*(?:(\d{3,4})Z?\s+)?([A-Z]{0,2}\d[A-Z0-9]*[A-Z](?:/[A-Z0-9]+)?)\s+([^>]{0,40}?)\s*>\s?(.*)$)",
      QRegularExpression::CaseInsensitiveOption};
    static QRegularExpression const rePlain {
      R"(^\s*(?:(\d{3,4})Z?\s+)?([A-Z]{0,2}\d[A-Z0-9]*[A-Z](?:/[A-Z0-9]+)?)\s*[:>]?\s+(.*\S)\s*$)",
      QRegularExpression::CaseInsensitiveOption};
    static QRegularExpression const reTo {R"(^\(\s*([A-Z0-9/]{3,})\s*\)\s*(.*)$)", QRegularExpression::CaseInsensitiveOption};
    QString hhmm;
    auto m = reName.match (line);
    if (m.hasMatch () && m.captured (3).count (' ') <= 3)
      {
        hhmm = m.captured (1);
        out.from = m.captured (2).toUpper ();
        out.name = m.captured (3).trimmed ();
        out.text = m.captured (4).trimmed ();
      }
    else
      {
        m = rePlain.match (line);
        if (!m.hasMatch ()) return false;
        hhmm = m.captured (1);
        out.from = m.captured (2).toUpper ();
        out.name.clear ();
        out.text = m.captured (3).trimmed ();
      }
    // scarta i falsi positivi piu' comuni delle righe di servizio
    if (out.from.size () < 3) return false;
    out.to.clear ();
    auto const t = reTo.match (out.text);
    if (t.hasMatch ()) {out.to = t.captured (1).toUpper (); out.text = t.captured (2).trimmed ();}
    if (hhmm.size () >= 3)
      {
        auto const h = hhmm.left (hhmm.size () - 2).toInt ();
        auto const mi = hhmm.right (2).toInt ();
        out.utc = QDateTime {QDateTime::currentDateTimeUtc ().date (), QTime {h, mi}, Qt::UTC};
      }
    else
      out.utc = QDateTime::currentDateTimeUtc ();
    return !out.text.isEmpty ();
  }

  bool isKstPrompt (QString const& line)
  {
    static QRegularExpression const re {R"(^\s*\d{3,4}Z?\s+\S+\s+.*\bchat>\s*$)", QRegularExpression::CaseInsensitiveOption};
    return re.match (line).hasMatch ();
  }

  // riga della tabella utenti: nominativo (fra parentesi = non presente) + locatore (4/6 caratteri) + nome/commento
  bool parseKstUser (QString const& line, KstUser & out)
  {
    static QRegularExpression const re {
      R"(^\s*(\()?([A-Z]{0,2}\d[A-Z0-9]*[A-Z](?:/[A-Z0-9]+)?)\)?\s+([A-R]{2}\d{2}(?:[A-X]{2})?)\b\s*(.*)$)",
      QRegularExpression::CaseInsensitiveOption};
    if (line.contains ('>')) return false;
    auto const m = re.match (line);
    if (!m.hasMatch ()) return false;
    out.call = m.captured (2).toUpper ();
    if (out.call.size () < 3) return false;
    out.away = !m.captured (1).isEmpty ();
    out.grid = m.captured (3).toUpper ();
    out.name = m.captured (4).trimmed ();
    return true;
  }

  KstChat::KstChat (QObject * parent)
    : QObject {parent}
    , socket_ {new QTcpSocket {this}}
    , retry_ {new QTimer {this}}
    , userFlush_ {new QTimer {this}}
  {
    retry_->setSingleShot (true);
    userFlush_->setSingleShot (true);
    connect (socket_, &QTcpSocket::readyRead, this, &KstChat::onReadyRead);
    connect (socket_, &QTcpSocket::connected, this, &KstChat::onConnected);
    connect (socket_, &QTcpSocket::disconnected, this, &KstChat::onDisconnected);
    connect (socket_, &QAbstractSocket::errorOccurred, this, [this] (QAbstractSocket::SocketError) {
        LOG_INFO ("Chat KST " << current_ << ": " << socket_->errorString ());
        Q_EMIT stateChanged (tr ("error: %1").arg (socket_->errorString ()));
        if (socket_->state () == QAbstractSocket::UnconnectedState) onDisconnected ();
      });
    connect (retry_, &QTimer::timeout, this, [this] {if (wanted_) openServer (settings_.server);});
    connect (userFlush_, &QTimer::timeout, this, &KstChat::flushUserTable);
  }

  void KstChat::setSettings (KstSettings const& s) {settings_ = s;}

  bool KstChat::isConnected () const {return socket_->state () == QAbstractSocket::ConnectedState;}

  void KstChat::connectToChat ()
  {
    wanted_ = true;
    failures_ = 0;
    openServer (settings_.server);
  }

  bool KstChat::relogin (KstSettings const& s)
  {
    pending_.clear ();
    bool const again = wanted_;
    if (again) disconnectFromChat ();
    setSettings (s);
    if (!again) return false;
    LOG_INFO ("Chat KST: nominativo cambiato, rientro come " << s.callsign);
    connectToChat ();
    return true;
  }

  void KstChat::openServer (QString const& hostPort)
  {
    ++session_;
    socket_->abort ();
    retry_->stop ();   // voce 875: chiudere il collegamento di prima faceva partire un tentativo che 30 s dopo troncava questo
    buffer_.clear ();
    loggedIn_ = false;
    joined_ = false;
    inUserTable_ = false;
    userTable_.clear ();
    current_ = hostPort.trimmed ();
    QString host;
    quint16 port {0};
    address::splitHostPort (current_, 23000, &host, &port);   // voce 105: anche «[IPv6]:porta»
    if (host.isEmpty () || !port) {Q_EMIT stateChanged (tr ("no server")); return;}
    LOG_INFO ("Chat KST: collegamento a " << host << ':' << port);
    Q_EMIT stateChanged (tr ("connecting to %1").arg (current_));
    socket_->connectToHost (host, port);
  }

  void KstChat::disconnectFromChat ()
  {
    wanted_ = false;
    retry_->stop ();
    if (isConnected ()) socket_->write ("/quit\r\n");
    socket_->disconnectFromHost ();
    Q_EMIT stateChanged (tr ("disconnected"));
  }

  void KstChat::onConnected ()
  {
    connectedMs_ = QDateTime::currentMSecsSinceEpoch ();
    LOG_INFO ("Chat KST: collegato a " << current_);
    Q_EMIT stateChanged (tr ("connected"));
  }

  void KstChat::onDisconnected ()
  {
    loggedIn_ = joined_ = false;
    if (!wanted_) return;
    auto const now = QDateTime::currentMSecsSinceEpoch ();
    if (connectedMs_ && now - connectedMs_ > 120000) failures_ = 0;
    connectedMs_ = 0;
    ++failures_;
    Q_EMIT stateChanged (tr ("disconnected"));
    if (settings_.autoReconnect && !retry_->isActive ())
      {
        qint64 const wait = qMin<qint64> (900, 30LL << qMin (failures_ - 1, 5));
        LOG_INFO ("Chat KST: nuovo tentativo tra " << wait << " s (tentativo " << failures_ << ")");
        retry_->start (int (wait * 1000));
      }
  }

  void KstChat::sendChat (QString const& text)
  {
    if (text.trimmed ().isEmpty ()) return;
    if (!isConnected () || !joined_)
      {
        pending_ << text;
        if (socket_->state () == QAbstractSocket::UnconnectedState) {wanted_ = true; failures_ = 0; openServer (settings_.server);}
        return;
      }
    socket_->write (text.toUtf8 () + "\r\n");
  }

  void KstChat::sendCommand (QString const& cmd)
  {
    if (!isConnected ()) return;
    socket_->write (cmd.toUtf8 () + "\r\n");
  }

  void KstChat::requestUsers ()
  {
    if (!isConnected () || !joined_ || settings_.usersCommand.trimmed ().isEmpty ()) return;
    inUserTable_ = true;
    userTable_.clear ();
    sendCommand (settings_.usersCommand.trimmed ());
    userFlush_->start (2500);   // chiude la tabella se non arrivano altre righe
  }

  void KstChat::flushUserTable ()
  {
    inUserTable_ = false;
    if (!userTable_.isEmpty ()) {Q_EMIT users (userTable_); userTable_.clear ();}
  }

  void KstChat::onReadyRead ()
  {
    buffer_ += socket_->readAll ();
    auto const pending = QString::fromLatin1 (buffer_).toLower ();

    // login ON4KST: prima il nominativo, poi la password
    if (!loggedIn_ && (pending.contains ("login") || pending.contains ("call") || pending.contains ("user name")))
      {
        socket_->write (settings_.callsign.toLatin1 () + "\r\n");
        loggedIn_ = true;
        buffer_.clear ();
        Q_EMIT stateChanged (tr ("logging in as %1").arg (settings_.callsign));
        // selezione del gruppo e comandi di avvio poco dopo la password (prompt non garantiti)
        QTimer::singleShot (2500, this, [this, session = session_] {
            if (!isConnected () || session != session_) return;
            if (!settings_.chatGroup.trimmed ().isEmpty ()) socket_->write (settings_.chatGroup.trimmed ().toLatin1 () + "\r\n");
            if (!settings_.name.trimmed ().isEmpty ()) socket_->write (QString {"/name %1\r\n"}.arg (settings_.name.trimmed ()).toUtf8 ());
            if (!settings_.qth.trimmed ().isEmpty ()) socket_->write (QString {"/qth %1\r\n"}.arg (settings_.qth.trimmed ()).toUtf8 ());
            for (auto const& c : settings_.startup) if (!c.trimmed ().isEmpty ()) socket_->write (c.trimmed ().toUtf8 () + "\r\n");
            joined_ = true;
            auto const queued = pending_; pending_.clear ();
            for (auto const& t : queued) sendChat (t);
            Q_EMIT stateChanged (tr ("in chat as %1").arg (settings_.callsign));
          });
        return;
      }
    if (loggedIn_ && pending.contains ("password") && !settings_.password.isEmpty ())
      {
        socket_->write (settings_.password.toLatin1 () + "\r\n");
        buffer_.clear ();
        return;
      }

    int nl;
    while ((nl = buffer_.indexOf ('\n')) >= 0)
      {
        auto const raw = QString::fromUtf8 (buffer_.left (nl)).remove ('\r').remove (QChar {7});
        buffer_.remove (0, nl + 1);
        if (raw.trimmed ().isEmpty ()) continue;
        Q_EMIT line (raw);

        // mentre arriva la tabella utenti, accumula le righe-utente e non mostrarle in chat
        if (inUserTable_)
          {
            KstUser u;
            if (parseKstUser (raw, u)) {userTable_ << u; userFlush_->start (2500); continue;}
          }

        // IC8TEM-Claude (8/12, bozzetto KST approvato): l'invito «... chat>» non si mostra; il menu delle stanze e le
        // righe prima dell'ingresso in chat restano solo nel testo del server (segnale line); una riga utente
        // fuori dalla tabella aggiorna l'elenco utenti invece di finire fra i messaggi
        if (isKstPrompt (raw)) continue;
        {
          KstUser u;
          if (parseKstUser (raw, u)) {Q_EMIT userSeen (u); continue;}
        }
        KstMessage msg;
        if (parseKstMessage (raw, msg)) Q_EMIT message (msg);
        else if (joined_) Q_EMIT message (KstMessage {QDateTime::currentDateTimeUtc (), QString {}, raw.trimmed (), {}, {}});  // riga di servizio
      }
  }
}
