// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmCluster.hpp"
#include "../NbmAddressCheck.hpp"
#include "NbmClusterRetry.hpp"
#include "NbmTelnet.hpp"

#include <QRegularExpression>
#include <QSignalBlocker>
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

  namespace
  {
    // secondi di blocco annunciati dal server, 0 = nessun blocco
    int blockedSeconds (QString const& text)
    {
      static QRegularExpression const re {R"((?:banned for|delayed for)\s+(\d+)\s*sec)", QRegularExpression::CaseInsensitiveOption};
      auto const m = re.match (text);
      if (m.hasMatch ()) return qMax (1, m.captured (1).toInt ());
      return text.contains ("too quickly", Qt::CaseInsensitive) ? 300 : 0;
    }
  }

  ClusterClient::ClusterClient (QObject * parent)
    : QObject {parent}
    , socket_ {new QTcpSocket {this}}
    , retry_ {new QTimer {this}}
    , connectTimer_ {new QTimer {this}}
    , silence_ {new QTimer {this}}
    , mainCheck_ {new QTimer {this}}
  {
    clock_.start ();
    retry_->setSingleShot (true);
    connectTimer_->setSingleShot (true);
    connect (connectTimer_, &QTimer::timeout, this, [this] {
        if (socket_->state () == QAbstractSocket::ConnectedState) return;
        LOG_INFO ("DX cluster " << current_ << ": nessuna risposta in " << settings_.connectTimeoutS << " s");
        lastError_ = tr ("no answer in %1 s").arg (settings_.connectTimeoutS);
        {
          QSignalBlocker const quiet {socket_};
          socket_->abort ();
        }
        onDisconnected ();
      });
    silence_->setSingleShot (true);
    connect (silence_, &QTimer::timeout, this, &ClusterClient::onSilence);
    mainCheck_->setSingleShot (true);
    connect (mainCheck_, &QTimer::timeout, this, &ClusterClient::checkMain);
    connect (socket_, &QTcpSocket::readyRead, this, &ClusterClient::onReadyRead);
    connect (socket_, &QTcpSocket::connected, this, &ClusterClient::onConnected);
    connect (socket_, &QTcpSocket::disconnected, this, &ClusterClient::onDisconnected);
    connect (socket_, &QAbstractSocket::errorOccurred, this, [this] (QAbstractSocket::SocketError) {
        LOG_INFO ("DX cluster " << current_ << ": " << socket_->errorString ());
        lastError_ = socket_->errorString ();   // voce 506: la causa la dice onDisconnected, una volta sola
        if (socket_->state () == QAbstractSocket::UnconnectedState) onDisconnected ();
      });
    connect (retry_, &QTimer::timeout, this, [this] {
        if (!wanted_) return;
        if (busy ()) {retry_->start (int (settings_.minuteMs / 12)); return;}   // voce 506: mai durante la TX
        openNext (nextBackup_);
      });
  }

  void ClusterClient::setSettings (ClusterSettings const& s)
  {
    auto const before = settings_.callsign.trimmed ();
    settings_ = s;
    if ((wanted_ || !before.isEmpty ()) && before.compare (s.callsign.trimmed (), Qt::CaseInsensitive) != 0) changeCallsign ();
  }

  void ClusterClient::keepPassword (QString const& callsign, QString const& password)
  {
    auto const call = callsign.trimmed ().toUpper ();
    if (password.isEmpty ()) passwords_.remove (call);
    else passwords_.insert (call, password);
  }

  QString ClusterClient::keptPassword (QString const& callsign) const {return passwords_.value (callsign.trimmed ().toUpper ());}

  // IC8TEM-Claude (25/12, voce 792, IC8FAX: col cambio di profilo leggero il cluster restava col nominativo di prima). Il
  // collegamento vecchio si chiude subito, cosi' nessuno spot puo' piu' uscire a nome di chi c'era prima; quello nuovo parte dopo
  // 3 secondi, e ogni altro cambio li fa ripartire: piu' cambi di fila = un accesso solo (i server bloccano chi entra troppo
  // spesso). Lo spot in attesa aspetta l'accesso nuovo. Un cluster spento resta spento
  void ClusterClient::changeCallsign ()
  {
    bool const on = wanted_ && (active_ || leaving_ || retry_->isActive ());
    // un «set/password» in coda era del nominativo di prima; a cluster spento la coda e' roba lasciata li' da lui
    auto const queued = pending_;
    pending_.clear ();
    for (auto const& c : queued)
      if (on && !telnet::carriesPassword (c)) pending_ << c;
      else Q_EMIT sent (telnet::shown (c, false, tr ("(hidden)")) + ' ' + tr ("(not sent: not connected)"), false);
    sentSpots_.clear ();   // voce 838: gli spot di prima erano di un altro nominativo
    quickDrops_ = 0;   // era il nominativo di prima a scontrarsi con un altro programma
    if (!on)
      {
        Q_EMIT stateChanged (tr ("disconnected"));   // le finestre aperte mostrano il nominativo nuovo
        return;
      }
    LOG_INFO ("DX cluster: nominativo cambiato, nuovo accesso come " << settings_.callsign.toStdString ());
    if (!retry_->isActive () && !leaving_) nextBackup_ = onBackup_;   // si resta sul server che lavorava
    nextBackup_ = nextBackup_ && haveBackup ();
    connectTimer_->stop ();
    silence_->stop ();
    endMainCheck ();
    ++session_;
    active_ = loggedIn_ = served_ = false;
    leaving_ = true;
    if (isConnected ())
      {
        socket_->write ("bye\r\n");
        socket_->flush ();
        socket_->disconnectFromHost ();
      }
    else if (socket_->state () != QAbstractSocket::ClosingState)
      {
        QSignalBlocker const quiet {socket_};
        socket_->abort ();
      }
    if (settings_.callsign.trimmed ().isEmpty ()) retry_->stop ();   // nominativo tolto: si aspetta quello nuovo
    else startRetry (nextBackup_, settings_.minuteMs / 20);
    Q_EMIT stateChanged (tr ("disconnected"));
  }

  void ClusterClient::startRetry (bool backup, qint64 waitMs)
  {
    nextBackup_ = backup;
    auto const server = (backup ? settings_.backup : settings_.server).trimmed ();
    retry_->start (int (qMin<qint64> (afterBan (server, waitMs), 24 * 3600 * 1000)));
  }

  // attesa prima del prossimo tentativo: mai prima della fine del blocco annunciato da quel server
  qint64 ClusterClient::afterBan (QString const& server, qint64 waitMs) const
  {
    auto const now = QDateTime::currentMSecsSinceEpoch ();
    return bannedUntilMs_ > now && bannedServer_ == server ? qMax<qint64> (waitMs, bannedUntilMs_ - now + 30000) : waitMs;
  }

  bool ClusterClient::isConnected () const {return socket_->state () == QAbstractSocket::ConnectedState;}

  void ClusterClient::connectToCluster ()
  {
    wanted_ = true;
    mainFailures_ = backupFailures_ = quickDrops_ = 0;
    openNext (false);
  }

  void ClusterClient::reconnect ()
  {
    if (!isServing ()) {connectToCluster (); return;}
    if (!onBackup_) return;
    tellBackup ();                       // la riga Rete e' appena stata pulita: il principale tace ancora
    if (!mainProbe_) checkMain ();
  }

  void ClusterClient::tellBackup ()
  {
    Q_EMIT backupInUse (tr ("%1 is not answering: using the backup server %2").arg (settings_.server.trimmed (), current_));
  }

  bool ClusterClient::bannedNow () const
  {
    return bannedServer_ == current_ && bannedUntilMs_ > QDateTime::currentMSecsSinceEpoch ();
  }

  bool ClusterClient::haveBackup () const
  {
    QString host, mainHost;
    quint16 port {0}, mainPort {0};
    address::splitHostPort (settings_.backup.trimmed (), 7300, &host, &port);   // una riserva scritta male non ferma il principale
    address::splitHostPort (settings_.server.trimmed (), 7300, &mainHost, &mainPort);   // «dxmaps.com» e' gia' «dxmaps.com:7300»
    return settings_.useBackup && !host.isEmpty () && port
      && (port != mainPort || host.compare (mainHost, Qt::CaseInsensitive) != 0);
  }

  void ClusterClient::openNext (bool backup)
  {
    onBackup_ = backup && haveBackup ();
    if (!onBackup_) mainTried_.start ();
    auto const server = (onBackup_ ? settings_.backup : settings_.server).trimmed ();
    if (server != current_) quickDrops_ = 0;   // il consiglio dell'SSID vale per un server solo
    openServer (server);
  }

  void ClusterClient::openServer (QString const& hostPort)
  {
    retry_->stop ();
    silence_->stop ();
    connectTimer_->stop ();
    endMainCheck ();
    {
      // voce 506: chiudere il collegamento di prima per aprirne un altro non e' un tentativo fallito
      QSignalBlocker const quiet {socket_};
      socket_->abort ();
    }
    ++session_;
    active_ = everLoggedIn_ = leaving_ = false;
    served_ = blankSent_ = silentTimeout_ = false;
    bytes_ = 0;
    firstWords_.clear ();
    firstWordsDone_ = false;
    lastError_.clear ();
    lived_.invalidate ();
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
    active_ = true;
    socket_->connectToHost (host, port);
    connectTimer_->start (qMax (10, settings_.connectTimeoutS) * 1000);
  }

  void ClusterClient::disconnectFromCluster ()
  {
    wanted_ = false;
    retry_->stop ();
    connectTimer_->stop ();
    silence_->stop ();
    endMainCheck ();
    active_ = false;
    mainFailures_ = backupFailures_ = quickDrops_ = 0;
    if (isConnected ()) socket_->write ("bye\r\n");
    socket_->disconnectFromHost ();
    Q_EMIT stateChanged (tr ("disconnected"));
    Q_EMIT healthy ();   // IC8TEM-Claude (7/12, voce 30): scollegato a mano = nessun errore da mostrare
  }

  void ClusterClient::onConnected ()
  {
    // 1/12 (S50CLX: «logging in too quickly, banned»): i tentativi non si azzerano quando il server accetta la connessione
    connectTimer_->stop ();
    lived_.start ();
    silence_->start (int (clusterretry::kAnswerMin * settings_.minuteMs));   // voce 506: collegato e muto
    LOG_INFO ("DX cluster: collegato a " << current_);
    Q_EMIT stateChanged (tr ("connected"));
  }

  // IC8TEM-Claude (22/12, voce 506): un server che accetta e tace, o chiude senza aver mandato niente, e' un tentativo
  // fallito come uno che non risponde. Prima il conto ripartiva dopo 120 s di collegamento, e DM4X, che chiude da muto a
  // 135 s, restava sempre al tentativo 1. Il conto riparte solo se il server ha risposto dopo il nominativo e non ha
  // chiuso subito (chi saluta e butta fuori non va richiamato ogni minuto)
  void ClusterClient::onDisconnected ()
  {
    using clusterretry::End;
    loggedIn_ = false;
    silence_->stop ();
    connectTimer_->stop ();
    endMainCheck ();
    if (!wanted_ || !active_) return;
    active_ = false;
    qint64 const livedMs = lived_.isValid () ? lived_.elapsed () : 0;
    bool const served = served_;
    served_ = false;
    bool const quick = lived_.isValid () && clusterretry::isQuick (livedMs, settings_.minuteMs);
    auto const end = clusterretry::classify (lived_.isValid (), silentTimeout_, served, everLoggedIn_, bytes_, quick);
    if (end == End::Dropped && quick) ++quickDrops_;
    else if (end == End::Dropped) quickDrops_ = 0;
    int & failures = onBackup_ ? backupFailures_ : mainFailures_;
    bool const worked = served && !quick;
    if (worked) failures = 0;
    ++failures;
    if (!onBackup_)
      {
        mainMuteAfterCall_ = end == End::Mute && everLoggedIn_;
        if (haveBackup () && bannedNow ()) mainFailures_ = qMax (mainFailures_, clusterretry::kSwitchAfter);   // bloccato: subito la riserva
      }
    auto const said = telnet::clean (QString::fromLatin1 (firstWords_)).simplified ().left (120);
    LOG_INFO ("DX cluster " << current_ << ": fine del collegamento dopo " << livedMs / 1000 << " s, " << bytes_
              << " byte ricevuti, inizio: " << (said.isEmpty () ? QStringLiteral ("(niente)") : said).toStdString ());

    nameClash_ = quickDrops_ >= 2 && end == End::Dropped && !bannedNow ();   // voce 807
    QString why;
    switch (end)
      {
      case End::NotReached: why = lastError_.isEmpty () ? tr ("not answering") : lastError_; break;
      case End::Refused: why = tr ("the server refuses the connection: try another cluster"); break;
      case End::Mute: why = tr ("not answering (connected, but the server stays silent)"); break;
      case End::Dead: why = tr ("connection lost: no data from the server"); break;
      case End::Dropped:
        why = quickDrops_ >= 2 ? tr ("closed by the server: another program may be using %1 on this cluster (use an SSID, e.g. %2)")
                                   .arg (settings_.callsign, clusterretry::suggestSsid (settings_.callsign))
                               : tr ("closed by the server");
        break;
      }
    if (quickDrops_ >= 2 && end == End::Dropped)
      LOG_WARN ("DX cluster " << current_ << ": il server chiude subito il collegamento (" << quickDrops_
                << " volte). Se un altro programma usa lo stesso nominativo su questo cluster, i due si scalzano a vicenda: "
                   "usa un altro SSID (es. " << clusterretry::suggestSsid (settings_.callsign).toStdString () << ")");
    if (bannedNow ())
      why = tr ("the server blocks logins for %1 s: retrying later").arg ((bannedUntilMs_ - QDateTime::currentMSecsSinceEpoch ()) / 1000 + 1);
    Q_EMIT stateChanged (tr ("disconnected"));
    Q_EMIT stateChanged (tr ("error: %1").arg (why));
    Q_EMIT problem (why);

    if (settings_.autoReconnect && !retry_->isActive ())
      {
        // attese 1, 2, 4, 8 e poi 15 minuti; mai prima della fine del blocco del server
        auto const next = clusterretry::next (haveBackup (), onBackup_, worked, mainFailures_, settings_.minuteMs);
        nextBackup_ = next.backup;
        auto const server = (nextBackup_ ? settings_.backup : settings_.server).trimmed ();
        qint64 const wait = afterBan (server, next.waitMs);
        LOG_INFO ("DX cluster: nuovo tentativo su " << server.toStdString () << (nextBackup_ ? " (riserva)" : "") << " tra " << wait / 1000
                  << " s (falliti di fila: principale " << mainFailures_ << ", riserva " << backupFailures_ << ")");
        retry_->start (int (qMin<qint64> (wait, 24 * 3600 * 1000)));
      }
  }

  // il server ha risposto dopo il nominativo: collegamento buono (uno spot vale anche senza invito «login:»)
  void ClusterClient::noteAnswer (QString const& text, bool isSpot)
  {
    if (served_) return;
    if (!isSpot && (!everLoggedIn_ || !clusterretry::answers (telnet::clean (text), settings_.callsign)
                    || telnet::asksPassword (telnet::clean (text)))) return;
    served_ = true;
    silence_->start (int (clusterretry::kSilentMin * settings_.minuteMs));
    if (onBackup_)
      {
        LOG_INFO ("DX cluster: " << settings_.server.toStdString () << " non risponde, uso la riserva " << current_.toStdString ());
        tellBackup ();
        checkMainLater ();
      }
    else Q_EMIT healthy ();
  }

  // nessun byte da un pezzo. Muto dall'inizio o dopo il nominativo: il server non risponde. Se no una riga vuota: un collegamento
  // rimasto aperto solo dal lato del PC (IW2DNI 19/12: DM4X fermo 5 h 40 min dopo un calo di rete) non risponde e si chiude
  void ClusterClient::onSilence ()
  {
    if (!isConnected ()) return;
    if (served_ && !blankSent_)
      {
        blankSent_ = true;
        socket_->write ("\r\n");
        silence_->start (int (clusterretry::kAnswerMin * settings_.minuteMs));
        return;
      }
    silentTimeout_ = true;
    {
      QSignalBlocker const quiet {socket_};
      socket_->abort ();
    }
    onDisconnected ();
  }

  // dalla riserva il principale si riprova ogni 15 minuti dall'ultimo tentativo (IC8TEM: «ogni 15min controllo»)
  void ClusterClient::checkMainLater ()
  {
    qint64 const every = clusterretry::kMainCheckMin * settings_.minuteMs;
    qint64 const gone = mainTried_.isValid () ? mainTried_.elapsed () : 0;
    mainCheck_->start (int (qMax<qint64> (settings_.minuteMs / 12, every - gone)));
  }

  // un secondo socket guarda se il principale chiede il nominativo o manda spot: la riserva intanto lavora, e un
  // principale ancora muto non toglie spot. Il nominativo si manda solo se l'altra volta il principale taceva dopo averlo
  // ricevuto: allora si aspetta la sua risposta, e si torna un minuto dopo (due accessi di fila sarebbero «too quickly»)
  void ClusterClient::checkMain ()
  {
    if (!wanted_ || !onBackup_ || !isConnected ()) return;
    if (busy ()) {mainCheck_->start (int (settings_.minuteMs / 12)); return;}   // mai durante la TX
    if (mainReady_) {mainIsBack (); return;}
    auto const main = settings_.server.trimmed ();
    if (mainProbe_)   // la prova aperta prima non ha avuto risposta: si riprova fra 15 minuti
      {
        LOG_INFO ("DX cluster: il principale " << main.toStdString () << " ancora non risponde, resta la riserva");
        endMainCheck ();
        checkMainLater ();
        return;
      }
    mainTried_.start ();
    QString host;
    quint16 port {0};
    address::splitHostPort (main, 7300, &host, &port);
    if (host.isEmpty () || !port) return;
    if (bannedServer_ == main && bannedUntilMs_ > QDateTime::currentMSecsSinceEpoch ()) {checkMainLater (); return;}
    LOG_INFO ("DX cluster: dalla riserva riprovo il principale " << main.toStdString ());
    mainProbe_ = new QTcpSocket {this};
    connect (mainProbe_, &QTcpSocket::readyRead, this, &ClusterClient::onProbeRead);
    mainProbe_->connectToHost (host, port);
    mainCheck_->start (int (clusterretry::kAnswerMin * settings_.minuteMs));
  }

  void ClusterClient::onProbeRead ()
  {
    if (!mainProbe_ || mainReady_) return;
    probeText_ = (probeText_ + mainProbe_->readAll ()).right (4096);
    auto const text = telnet::clean (QString::fromLatin1 (probeText_));
    if (blockedSeconds (text)) return;   // blocco per accessi troppo rapidi: non e' tornato
    bool spot = false, answer = false;
    auto lines = text.split ('\n');
    for (int i = 0; i < lines.size (); ++i)
      {
        ClusterSpot s;
        if (i + 1 < lines.size () && ClusterSpot::parse (lines.at (i), s)) spot = true;
        if (clusterretry::answers (lines.at (i), settings_.callsign)
            && (i + 1 < lines.size () || telnet::looksLikePrompt (lines.at (i)))) answer = true;
      }
    if (probeCalled_ ? !(answer || spot) : !(spot || clusterretry::asksCallsign (text))) return;
    if (!spot && !probeCalled_ && mainMuteAfterCall_)
      {
        probeCalled_ = true;
        probeText_.clear ();
        mainProbe_->write (settings_.callsign.toLatin1 () + "\r\n");
        return;
      }
    mainReady_ = true;
    if (!probeCalled_) {mainIsBack (); return;}
    mainMuteAfterCall_ = false;
    mainProbe_->write ("bye\r\n");
    mainProbe_->disconnectFromHost ();
    mainCheck_->start (int (settings_.minuteMs));
  }

  void ClusterClient::mainIsBack ()
  {
    if (!mainReady_ || !wanted_) return;
    if (busy ()) {mainCheck_->start (int (settings_.minuteMs / 12)); return;}   // TX partita durante la prova: si passa dopo
    LOG_INFO ("DX cluster: il principale " << settings_.server.trimmed ().toStdString () << " risponde di nuovo, lascio la riserva");
    if (isConnected ()) {socket_->write ("bye\r\n"); socket_->flush ();}
    // un solo tentativo: se il principale tace ancora si torna subito alla riserva
    mainFailures_ = qMax (mainFailures_, clusterretry::kSwitchAfter - 1);
    backupFailures_ = 0;
    openNext (false);
  }

  void ClusterClient::endMainCheck ()
  {
    mainCheck_->stop ();
    mainReady_ = probeCalled_ = false;
    probeText_.clear ();
    if (!mainProbe_) return;
    mainProbe_->disconnect (this);
    mainProbe_->abort ();
    mainProbe_->deleteLater ();
    mainProbe_ = nullptr;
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
        noteSpot (command);
        LOG_INFO ("DX cluster: comando in attesa del collegamento: " << shown);
        Q_EMIT sent (shown, true);
        if (!isConnected () && socket_->state () == QAbstractSocket::UnconnectedState)
          {
            wanted_ = true;
            // voce 792 (revisione): lo spot chiesto subito dopo un cambio di nominativo aspetta l'accesso gia' in programma, e
            // nessuno spot apre un collegamento durante la TX o prima della fine del blocco del server
            if (leaving_ && (retry_->isActive () || settings_.callsign.trimmed ().isEmpty ())) return;
            bool const backup = haveBackup () && mainFailures_ >= clusterretry::kSwitchAfter;   // voce 506: il conto dei tentativi resta
            auto const server = (backup ? settings_.backup : settings_.server).trimmed ();
            if (busy () || afterBan (server, 0) > 0) startRetry (backup, settings_.minuteMs / 12);
            else openNext (backup);
          }
        return;
      }
    if (secret) secretNext_ = false;
    if (secret || telnet::carriesPassword (command)) firstWordsDone_ = true;   // voce 506: un'eco della password mai nel registro
    LOG_INFO ("DX cluster: comando " << shown);
    if (!secret) noteSpot (command);
    Q_EMIT sent (shown, false);
    socket_->write (command.toLatin1 () + "\r\n");
  }

  // voce 506: un «set/password ...» preparato per il principale non va alla riserva
  void ClusterClient::sendQueued (QString const& command)
  {
    if (onBackup_ && telnet::carriesPassword (command))
      {
        LOG_INFO ("DX cluster: comando con password non inviato alla riserva");
        Q_EMIT sent (telnet::shown (command, false, tr ("(hidden)")) + ' ' + tr ("(not sent: not connected)"), false);
        return;
      }
    sendCommand (command);
  }

  void ClusterClient::sendSpot (double kHz, QString const& call, QString const& comment)
  {
    sendCommand (QString {"DX %1 %2 %3"}.arg (QString::number (kHz, 'f', 1), call, comment.left (30)));
  }

  namespace
  {
    // banda per i doppioni; fuori dalle bande note, il MHz
    QString spotBand (double kHz)
    {
      ClusterSpot s;
      s.kHz = kHz;
      auto const band = s.band ();
      return band.isEmpty () ? QString::number (qint64 (kHz / 1000.0)) : band;
    }
  }

  // «DX 14074.0 K1ABC ...» oppure «dx K1ABC 14074.0 ...», dalla finestra dello spot o scritto nella finestra Telnet
  void ClusterClient::noteSpot (QString const& command)
  {
    auto const w = command.simplified ().split (' ');
    if (w.size () < 3 || w[0].compare (QLatin1String ("dx"), Qt::CaseInsensitive) != 0) return;
    bool first = false, second = false;
    double const a = w[1].toDouble (&first), b = w[2].toDouble (&second);
    if (first == second) return;
    sentSpots_.note (first ? w[2] : w[1], spotBand (first ? a : b));
  }

  QString ClusterClient::sendAutoSpot (double kHz, QString const& call, QString const& comment)
  {
    if (!isServing () || !loggedIn_ || leaving_) return QStringLiteral ("cluster non collegato");
    // un annuncio che finisce con «password:» non deve fermare gli spot per tutto il collegamento
    if (secretNext_ && clock_.elapsed () - secretAt_ < 2 * settings_.minuteMs) return QStringLiteral ("il cluster aspetta una password");
    if (sentSpots_.has (call, spotBand (kHz))) return QStringLiteral ("gia' segnalato su questa banda");
    sendSpot (kHz, call, comment);
    return {};
  }

  void ClusterClient::onReadyRead ()
  {
    auto const got = socket_->readAll ();
    if (leaving_) return;   // voce 792: un «login:» arrivato in chiusura non riceve il nominativo nuovo
    buffer_ += got;
    // voce 506: byte arrivati, il collegamento e' vivo
    bytes_ += got.size ();
    blankSent_ = false;
    // muto dopo il nominativo: 2 minuti; chi lavora, o manda testo senza chiedere il nominativo, ne ha 10
    silence_->start (int ((served_ || !everLoggedIn_ ? clusterretry::kSilentMin : clusterretry::kAnswerMin) * settings_.minuteMs));
    if (!firstWordsDone_ && firstWords_.size () < 240 && !passwordSent_ && !secretNext_) firstWords_ += got.left (240 - firstWords_.size ());
    // prompt senza a capo: "login:", "Please enter your call:", "password:"
    auto const pending = QString::fromLatin1 (buffer_).toLower ();
    bool const notice = checkServerNotice (pending);
    if (!loggedIn_ && clusterretry::asksCallsign (pending))
      {
        // voce 409: il testo prima dell'accesso (benvenuto e invito) si mostra prima di buttarlo
        Q_EMIT fragment (telnet::clean (QString::fromLatin1 (buffer_.mid (promptShown_)).remove (QLatin1Char {'\r'})));
        promptShown_ = 0;
        Q_EMIT sent (settings_.callsign, false);
        socket_->write (settings_.callsign.toLatin1 () + "\r\n");
        loggedIn_ = everLoggedIn_ = true;
        if (!served_) silence_->start (int (clusterretry::kAnswerMin * settings_.minuteMs));
        loginTimer_.start ();
        buffer_.clear ();
        QTimer::singleShot (1500, this, [this, session = session_] {
            if (session != session_ || !loggedIn_) return;   // voce 506: collegamento gia' finito
            for (auto const& c : settings_.startup) if (!c.trimmed ().isEmpty ()) sendQueued (c.trimmed ());
            auto const queued = pending_;
            pending_.clear ();
            for (auto const& c : queued) sendQueued (c);
          });
        Q_EMIT stateChanged (tr ("connected as %1").arg (settings_.callsign));
        return;   // voce 506: verde quando il server risponde (noteAnswer), non gia' all'invito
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
        bool const lineNotice = checkServerNotice (text);
        bool const asks = telnet::asksPassword (telnet::clean (text));
        if (asks) {secretNext_ = true; secretAt_ = clock_.elapsed ();}
        ClusterSpot s;
        bool const isSpot = ClusterSpot::parse (text, s);
        if (!lineNotice) noteAnswer (text, isSpot);
        Q_EMIT line (text);
        if (isSpot) Q_EMIT spot (s);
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
            if (telnet::asksPassword (text)) {secretNext_ = true; secretAt_ = clock_.elapsed ();}
            if (!notice) noteAnswer (text, false);
            Q_EMIT fragment (text);
            promptShown_ = buffer_.size ();
          }
      }
  }

  bool ClusterClient::savedPasswordPossible () const
  {
    // orologio monotono: l'ora del PC si corregge spesso a salti (FT8)
    return loggedIn_ && !passwordSent_ && (!onBackup_ || settings_.backupGetsPassword) && !settings_.password.isEmpty () && loginTimer_.isValid ()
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
  bool ClusterClient::checkServerNotice (QString const& text)
  {
    // voce 506: a collegamento avviato la stessa frase e' un annuncio o il commento di uno spot, non un blocco
    if (served_ && !clusterretry::isQuick (lived_.elapsed (), settings_.minuteMs)) return false;
    int const secs = blockedSeconds (text);
    if (!secs) return false;
    auto const until = QDateTime::currentMSecsSinceEpoch () + qint64 (secs) * 1000;
    if (until > bannedUntilMs_)
      {
        bannedUntilMs_ = until;
        bannedServer_ = current_;
        LOG_WARN ("DX cluster " << current_ << ": il server blocca gli accessi per " << secs << " s (troppi collegamenti ravvicinati): si riprova dopo");
        Q_EMIT stateChanged (tr ("the server blocks logins for %1 s: retrying later").arg (secs));
        Q_EMIT problem (tr ("the server blocks logins for %1 s: retrying later").arg (secs));
      }
    return true;
  }
}
