// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmCluster.hpp"
#include "../NbmAddressCheck.hpp"
#include "NbmTelnet.hpp"

#include <QRegularExpression>
#include <QTcpSocket>
#include <QTimer>
#include <QDateTime>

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
    , connectTimer_ {new QTimer {this}}
  {
    retry_->setSingleShot (true);
    connectTimer_->setSingleShot (true);
    connect (connectTimer_, &QTimer::timeout, this, [this] {
        if (socket_->state () == QAbstractSocket::ConnectedState) return;
        LOG_INFO ("DX cluster " << current_ << ": nessuna risposta in " << settings_.connectTimeoutS << " s");
        Q_EMIT problem (tr ("no answer in %1 s").arg (settings_.connectTimeoutS));
        socket_->abort ();
        onDisconnected ();
      });
    connect (socket_, &QTcpSocket::readyRead, this, &ClusterClient::onReadyRead);
    connect (socket_, &QTcpSocket::connected, this, &ClusterClient::onConnected);
    connect (socket_, &QTcpSocket::disconnected, this, &ClusterClient::onDisconnected);
    connect (socket_, &QAbstractSocket::errorOccurred, this, [this] (QAbstractSocket::SocketError) {
        LOG_INFO ("DX cluster " << current_ << ": " << socket_->errorString ());
        Q_EMIT stateChanged (tr ("error: %1").arg (socket_->errorString ()));
        Q_EMIT problem (socket_->errorString ());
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
    secretNext_ = false;
    passwordSent_ = false;
    promptShown_ = 0;
    current_ = hostPort.trimmed ();
    QString host;
    quint16 port {0};
    address::splitHostPort (current_, 7300, &host, &port);   // voce 105: anche «[IPv6]:porta»
    if (host.isEmpty () || !port)
      {
        Q_EMIT stateChanged (tr ("no server"));
        return;
      }
    LOG_INFO ("DX cluster: collegamento a " << host << ':' << port);
    Q_EMIT stateChanged (tr ("connecting to %1").arg (current_));
    socket_->connectToHost (host, port);
    connectTimer_->start (qMax (10, settings_.connectTimeoutS) * 1000);
  }

  void ClusterClient::disconnectFromCluster ()
  {
    wanted_ = false;
    retry_->stop ();
    connectTimer_->stop ();
    if (isConnected ()) socket_->write ("bye\r\n");
    socket_->disconnectFromHost ();
    Q_EMIT stateChanged (tr ("disconnected"));
    Q_EMIT healthy ();   // IC8TEM-Claude (7/12, voce 30): scollegato a mano = nessun errore da mostrare
  }

  void ClusterClient::onConnected ()
  {
    // 1/12 (S50CLX: «logging in too quickly, banned»): i tentativi si azzerano solo dopo un collegamento
    // rimasto su almeno 2 minuti, non appena il server accetta la connessione
    connectTimer_->stop ();
    connectedMs_ = QDateTime::currentMSecsSinceEpoch ();
    LOG_INFO ("DX cluster: collegato a " << current_);
    Q_EMIT stateChanged (tr ("connected"));
  }

  void ClusterClient::onDisconnected ()
  {
    loggedIn_ = false;
    if (!wanted_) return;
    auto const now = QDateTime::currentMSecsSinceEpoch ();
    if (connectedMs_ && now - connectedMs_ > 120000) {failures_ = 0; quickDrops_ = 0;}
    else if (connectedMs_ && now - connectedMs_ < 20000) ++quickDrops_;
    connectedMs_ = 0;
    ++failures_;
    Q_EMIT stateChanged (tr ("disconnected"));
    if (settings_.autoReconnect && !retry_->isActive ())
      {
        // attesa crescente: 30 s, 1, 2, 4, 8 minuti, poi 15 minuti; mai prima della fine del blocco del server
        qint64 wait = qMin<qint64> (900, qMax<qint64> (30, settings_.minRetryS) << qMin (failures_ - 1, 5));
        if (bannedUntilMs_ > now) wait = qMax<qint64> (wait, (bannedUntilMs_ - now) / 1000 + 30);
        if (quickDrops_ >= 2)
          {
            LOG_WARN ("DX cluster " << current_ << ": il server chiude subito il collegamento (" << quickDrops_
                      << " volte). Se un altro programma usa lo stesso nominativo su questo cluster, i due si scalzano a vicenda: "
                         "usa un SSID diverso (es. " << settings_.callsign.toStdString () << "-2)");
            Q_EMIT stateChanged (tr ("closed by the server: another program may be using %1 on this cluster (use an SSID, e.g. %1-2)").arg (settings_.callsign));
            Q_EMIT problem (tr ("closed by the server: another program may be using %1 on this cluster (use an SSID, e.g. %1-2)").arg (settings_.callsign));
          }
        LOG_INFO ("DX cluster: nuovo tentativo tra " << wait << " s (tentativo " << failures_ << ")");
        retry_->start (int (wait * 1000));
      }
  }

  void ClusterClient::sendCommand (QString const& command, bool secret)
  {
    // voce 409: nel registro e nella finestra Telnet mai la password (comando «set/password ...» o riga scritta dopo
    // un «password:» del server: secret lo dice chi scrive, cioe' la finestra Telnet)
    auto const shown = telnet::shown (command, secret, tr ("(hidden)"));
    if (!isConnected () || !loggedIn_)
      {
        // non ancora collegato: il comando aspetta il login (lo spot non si perde); una riga segreta non si tiene
        // in coda: dopo un nuovo accesso arriverebbe al server come comando
        // IC8TEM-Claude (17/12, voce 460, verifica 451 R5-11): la riga segreta e' buttata, non in attesa: la finestra
        // diceva «(waiting for the connection)». Revisione: testo giusto anche a collegamento aperto ma accesso non
        // finito, e nessuna riconnessione per una riga che comunque non partirebbe
        if (secret)
          {
            LOG_INFO ("DX cluster: riga segreta non inviata, collegamento non pronto");
            Q_EMIT sent (shown + ' ' + (isConnected () ? tr ("(not sent: not logged in)") : tr ("(not sent: not connected)")), false);
            return;
          }
        pending_ << command;
        LOG_INFO ("DX cluster: comando in attesa del collegamento: " << shown);
        Q_EMIT sent (shown, true);
        if (!isConnected () && socket_->state () == QAbstractSocket::UnconnectedState)
          {
            wanted_ = true;
            failures_ = 0;
            openServer (settings_.server);
          }
        return;
      }
    if (secret) secretNext_ = false;
    LOG_INFO ("DX cluster: comando " << shown);
    Q_EMIT sent (shown, false);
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
    checkServerNotice (pending);
    if (!loggedIn_ && (pending.contains ("login:") || pending.contains ("your call") || pending.contains ("call:")))
      {
        // voce 409: il testo prima dell'accesso (benvenuto e invito) si mostra prima di buttarlo
        Q_EMIT fragment (telnet::clean (QString::fromLatin1 (buffer_.mid (promptShown_)).remove (QLatin1Char {'\r'})));
        promptShown_ = 0;
        Q_EMIT sent (settings_.callsign, false);
        socket_->write (settings_.callsign.toLatin1 () + "\r\n");
        loggedIn_ = true;
        loginTimer_.start ();
        buffer_.clear ();
        QTimer::singleShot (1500, this, [this] {
            for (auto const& c : settings_.startup) if (!c.trimmed ().isEmpty ()) sendCommand (c.trimmed ());
            auto const queued = pending_;
            pending_.clear ();
            for (auto const& c : queued) sendCommand (c);
          });
        Q_EMIT stateChanged (tr ("connected as %1").arg (settings_.callsign));
        Q_EMIT healthy ();
        return;
      }
    // voce 409 (revisione): la password salvata risponde solo al primo «password:» dopo il nominativo; dopo (set/password,
    // annunci che contengono «password:») risponde chi scrive nella finestra Telnet.
    // IC8TEM-Claude (17/12, voce 460, verifica 451 R5-12): prima bastava «password:» in un punto qualsiasi del buffer
    // (anche un annuncio o un talk su un nodo che non la chiede: la password partiva come comando e il nodo poteva
    // rimandarla in chiaro), e il buffer_.clear () buttava gli spot arrivati nello stesso pezzo. Ora risponde solo a un
    // invito vero, entro 60 s dal nominativo e dopo aver letto le righe intere: la coda senza a capo che finisce con
    // «password:» (telnet::asksPassword, come mandano DXSpider, AR-Cluster e CC Cluster) oppure una riga intera corta
    // che e' solo l'invito («Password:», «Enter your password:»), non un MOTD o un talk che la nomina
    int nl;
    while ((nl = buffer_.indexOf ('\n')) >= 0)
      {
        auto const text = QString::fromLatin1 (buffer_.left (nl)).remove ('\r').remove (QChar {7});
        buffer_.remove (0, nl + 1);
        promptShown_ = 0;
        checkServerNotice (text);
        bool const asks = telnet::asksPassword (telnet::clean (text));
        if (asks) secretNext_ = true;
        Q_EMIT line (text);
        ClusterSpot s;
        if (ClusterSpot::parse (text, s)) Q_EMIT spot (s);
        if (asks && savedPasswordPossible ())
          {
            static QRegularExpression const prompt {R"(^(?:please\s+)?(?:enter\s+)?(?:your\s+)?pass(?:word|wd)\s*[:?]$)",
                                                    QRegularExpression::CaseInsensitiveOption};
            if (prompt.match (telnet::clean (text).trimmed ()).hasMatch ()) sendSavedPassword ();
          }
      }
    if (!buffer_.isEmpty () && savedPasswordPossible ()
        && telnet::asksPassword (telnet::clean (QString::fromLatin1 (buffer_).remove ('\r'))))
      {
        Q_EMIT fragment (telnet::clean (QString::fromLatin1 (buffer_.mid (promptShown_)).remove (QLatin1Char {'\r'})));
        promptShown_ = 0;
        buffer_.clear ();
        sendSavedPassword ();
        return;
      }
    // voce 409: un invito senza a capo («IC8TEM de DB0ABC >», «Enter old password:») si mostra subito nella finestra
    // Telnet; se poi arriva l'a capo, la riga intera lo sostituisce. Un buffer senza a capo per sempre non cresce oltre 64 KB.
    if (buffer_.size () > 65536) {buffer_.clear (); promptShown_ = 0;}
    if (!buffer_.isEmpty () && buffer_.size () != promptShown_)
      {
        auto const text = telnet::clean (QString::fromLatin1 (buffer_).remove ('\r'));   // anche colori e IAC dopo l'invito
        if (telnet::looksLikePrompt (text))
          {
            if (telnet::asksPassword (text)) secretNext_ = true;
            Q_EMIT fragment (text);
            promptShown_ = buffer_.size ();
          }
      }
  }

  bool ClusterClient::savedPasswordPossible () const
  {
    // orologio monotono: l'ora del PC si corregge spesso a salti (FT8)
    return loggedIn_ && !passwordSent_ && !settings_.password.isEmpty () && loginTimer_.isValid ()
      && loginTimer_.elapsed () <= 60000;
  }

  void ClusterClient::sendSavedPassword ()
  {
    passwordSent_ = true;
    secretNext_ = false;                          // ha risposto la password salvata, non chi scrive
    Q_EMIT sent (tr ("(hidden)"), false);   // voce 409: la password mai a schermo
    socket_->write (settings_.password.toLatin1 () + "\r\n");
    Q_EMIT savedPasswordSent ();
  }

  // 1/12: avvisi del server (DXSpider/CC Cluster): blocco per accessi troppo rapidi
  void ClusterClient::checkServerNotice (QString const& text)
  {
    static QRegularExpression const re {R"((?:banned for|delayed for)\s+(\d+)\s*sec)", QRegularExpression::CaseInsensitiveOption};
    auto const m = re.match (text);
    if (!m.hasMatch () && !text.contains ("too quickly", Qt::CaseInsensitive)) return;
    int const secs = m.hasMatch () ? m.captured (1).toInt () : 300;
    auto const until = QDateTime::currentMSecsSinceEpoch () + qint64 (secs) * 1000;
    if (until > bannedUntilMs_)
      {
        bannedUntilMs_ = until;
        LOG_WARN ("DX cluster " << current_ << ": il server blocca gli accessi per " << secs << " s (troppi collegamenti ravvicinati): si riprova dopo");
        Q_EMIT stateChanged (tr ("the server blocks logins for %1 s: retrying later").arg (secs));
        Q_EMIT problem (tr ("the server blocks logins for %1 s: retrying later").arg (secs));
      }
  }
}
