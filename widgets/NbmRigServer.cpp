// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmRigServer.hpp"

#include <QHostAddress>
#include <QPair>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QWebSocket>
#include <QWebSocketCorsAuthenticator>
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
      // IC8TEM-Claude (19/12, voce 525): modi letti dalla radio (prima il modo era sempre PKTUSB)
      if (m == "PKTLSB" || m == "DIGL") return "digl";
      if (m.contains ("LSB")) return "lsb";
      if (m == "CW" || m == "CWR") return "cw";
      if (m == "AM") return "am";
      if (m == "FM" || m == "PKTFM") return "nfm";
      return m.startsWith ("PKT") || m == "DIGU" ? "digu" : "usb";
    }

    QString tf (bool on) {return on ? QStringLiteral ("true") : QStringLiteral ("false");}
  }

  TciServer::TciServer (RigView view, QObject * parent)
    : QObject {parent}
    , view_ {std::move (view)}
    , server_ {new QWebSocketServer {"NBMODES-IC8TEM TCI", QWebSocketServer::NonSecureMode, this}}
    , timer_ {new QTimer {this}}
  {
    connect (server_, &QWebSocketServer::newConnection, this, &TciServer::onConnection);
    // IC8TEM-Claude (19/12, voce 525 seguito, revisione): le pagine web aperte nel browser non entrano (audio RX e
    // cambio di frequenza da un sito qualsiasi); i programmi TCI non mandano l'origine o mandano quella locale
    connect (server_, &QWebSocketServer::originAuthenticationRequired, this, [this] (QWebSocketCorsAuthenticator * a) {
        bool const ok = tcirelay::originAllowed (a->origin (), lan_);
        if (!ok) LOG_WARN ("TCI server: rifiutata una connessione da una pagina web (origine " << a->origin () << ')');
        a->setAllowed (ok);
      });
    connect (timer_, &QTimer::timeout, this, &TciServer::poll);
    timer_->setInterval (300);
  }

  bool TciServer::start (quint16 port, bool lan)
  {
    if (server_->isListening ()) server_->close ();
    // di serie solo in locale, come il server rigctld; IC8TEM-Claude (19/12, voce 525 seguito): a scelta anche la rete
    // locale (solo IPv4: i PC con indirizzo pubblico si rifiutano in onConnection)
    lan_ = lan;
    if (!server_->listen (lan ? QHostAddress::AnyIPv4 : QHostAddress::LocalHost, port))
      {
        LOG_ERROR ("TCI server: porta " << port << " non disponibile: " << server_->errorString ());
        return false;
      }
    if (lan) LOG_WARN ("TCI server: aperto anche alla rete locale (0.0.0.0:" << port << "), senza password");
    // IC8TEM-Claude (12/12, voce 397 C10, IC8TEM: "Timer inutili"): il controllo ogni 300 ms gira solo con almeno un
    // programma collegato (prima girava sempre e tornava subito senza clienti); parte in onConnection
    if (!clients_.isEmpty ()) timer_->start ();
    LOG_INFO ("TCI server acceso su " << (lan ? "0.0.0.0:" : "127.0.0.1:") << port
              << (audioAllowed_ ? ", audio RX concesso" : ", audio RX vietato")
              << (catWrite_ ? ", frequenza cambiabile" : ", CAT in sola lettura")
              << ", audio di serie " << defaults_.rate << " Hz " << tcirelay::sampleTypeName (defaults_.type).toStdString ()
              << ' ' << defaults_.channels << " canali");
    return true;
  }

  // IC8TEM-Claude (19/12, voce 525 seguito): parametri che valgono subito, anche per i programmi gia' collegati
  void TciServer::setOptions (bool audio, bool catWrite, tcirelay::AudioFormat const& defaults)
  {
    catWrite_ = catWrite;
    defaults_ = defaults;
    defaults_.channels = defaults.channels == 1 ? 1u : 2u;
    if (!tcirelay::validRate (defaults_.rate)) defaults_.rate = 48000;
    defaults_.frames = tcirelay::clampFrames (defaults_.frames, defaults_.channels);
    if (audio == audioAllowed_) return;
    audioAllowed_ = audio;
    if (audio) return;
    // audio vietato: chi lo riceveva si ferma e lo sa
    QList<QPointer<QWebSocket>> stopped;
    for (auto & e : state_)
      if (e.second.audio)
        {
          e.second.audio = false;
          e.second.pending.clear ();
          e.second.rs.reset ();
          stopped << QPointer<QWebSocket> {e.first};
        }
    for (auto const& s : stopped)
      if (s && s->isValid ()) s->sendTextMessage (QStringLiteral ("audio_stop:0;"));
    if (!stopped.isEmpty ()) LOG_INFO ("TCI server: audio RX vietato nei parametri, fermato a " << stopped.size () << " programmi");
  }

  TciServer::Client TciServer::newClient () const
  {
    Client c;
    c.fmt = defaults_;
    c.rs.setRate (defaults_.rate);
    return c;
  }

  void TciServer::stop ()
  {
    timer_->stop ();
    // voce 525: copia della lista, la chiusura puo' togliere il programma da clients_ mentre si scorre
    auto const clients = clients_;
    for (auto const& c : clients) if (c) c->close ();
    clients_.clear ();
    state_.clear ();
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
    auto const txf = view_.txFrequency ? view_.txFrequency () : 0;
    auto const mode = tciMode (view_.mode ? view_.mode () : QString {});
    bool const tx = view_.ptt && view_.ptt ();
    bool const split = view_.split && view_.split ();
    return {
      "protocol:ExpertSDR3,1.9;", "device:NBMODES-IC8TEM;", "receive_only:false;",
      "trx_count:1;", "channels_count:1;", "vfo_limits:10000,2000000000;", "if_limits:-48000,48000;",
      "modulations_list:am,lsb,usb,cw,nfm,digl,digu;",
      QString {"dds:0,%1;"}.arg (f), "if:0,0,0;", QString {"vfo:0,0,%1;"}.arg (f),
      QString {"vfo:0,1,%1;"}.arg (txf > 0 ? txf : f),                       // voce 525
      QString {"modulation:0,%1;"}.arg (mode), QString {"trx:0,%1;"}.arg (tf (tx)),
      QString {"split_enable:0,%1;"}.arg (tf (split)),                       // voce 525
      // voce 525 seguito: il formato audio di serie scelto nei parametri
      QString {"audio_samplerate:%1;"}.arg (defaults_.rate),
      QString {"audio_stream_sample_type:%1;"}.arg (tcirelay::sampleTypeName (defaults_.type)),
      QString {"audio_stream_channels:%1;"}.arg (defaults_.channels),
      "rx_enable:0,true;", "ready;"};
  }

  QStringList TciServer::reply (QString const& command)
  {
    return reply (command, probe_);
  }

  QStringList TciServer::reply (QString const& command, Client & client)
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
        auto const ch = name == "vfo" && args.size () > 1 ? args.at (1).trimmed () : QString {"0"};
        if (args.size () > valueAt)
          {
            bool ok {false};
            auto const hz = args.at (valueAt).trimmed ().toLongLong (&ok);
            // voce 525: la frequenza di TX (VFO 1) la calcola NBMODES dalla frequenza audio di TX: non si cambia da fuori
            // voce 525 seguito: con il CAT in sola lettura (parametri) nessun programma cambia la frequenza
            if (!catWrite_)
              {
                LOG_INFO ("TCI server: frequenza rifiutata, CAT in sola lettura nei parametri: " << c);
              }
            else if (!ok || hz <= 0 || ch != "0" || !view_.setFrequency || !view_.setFrequency (hz))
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
            if (ch == "1")   // voce 525: VFO di TX (uguale alla RX senza split)
              {
                auto const txf = view_.txFrequency ? view_.txFrequency () : 0;
                return {QString {"vfo:0,1,%1;"}.arg (txf > 0 ? txf : now)};
              }
            return {QString {"vfo:0,%1,%2;"}.arg (ch).arg (ch == "0" ? now : 0)};
          }
        return {QString {"dds:0,%1;"}.arg (now)};
      }
    if (name == "modulation")
      {
        // voce 525 (revisione): il modo resta di NBMODES (Impostazioni › Radio › Modo), come trx: la risposta e' il
        // modo reale della radio
        if (args.size () > 1) LOG_INFO ("TCI server: modo chiesto da un altro programma, lasciato a NBMODES: " << c);
        return {QString {"modulation:0,%1;"}.arg (tciMode (view_.mode ? view_.mode () : QString {}))};
      }
    if (name == "trx")
      {
        // la trasmissione resta di NBMODES: una richiesta "trx:0,true" riceve lo stato reale
        if (args.size () > 1) LOG_INFO ("TCI server: richiesta di trasmissione ignorata: " << c);
        return {QString {"trx:0,%1;"}.arg (tf (view_.ptt && view_.ptt ()))};
      }
    if (name == "split_enable")
      {
        // voce 525: lo split lo gestisce NBMODES (Impostazioni › Radio): in sola lettura, come trx
        if (args.size () > 1) LOG_INFO ("TCI server: split chiesto da un altro programma, lasciato a NBMODES: " << c);
        return {QString {"split_enable:0,%1;"}.arg (tf (view_.split && view_.split ()))};
      }
    // voce 525: audio RX verso il programma che lo chiede, nel suo formato
    if (name == "audio_samplerate")
      {
        if (!args.isEmpty ())
          {
            bool ok {false};
            auto const r = args.last ().trimmed ().toUInt (&ok);
            if (ok && tcirelay::validRate (r) && r != client.fmt.rate)
              {
                client.fmt.rate = r;
                client.rs.setRate (r);
                client.pending.clear ();
              }
          }
        return {QString {"audio_samplerate:%1;"}.arg (client.fmt.rate)};
      }
    if (name == "audio_stream_sample_type")
      {
        quint32 t;
        if (!args.isEmpty () && tcirelay::parseSampleType (args.last (), &t)) client.fmt.type = t;
        return {QString {"audio_stream_sample_type:%1;"}.arg (tcirelay::sampleTypeName (client.fmt.type))};
      }
    if (name == "audio_stream_channels")
      {
        bool ok {false};
        auto const n = args.isEmpty () ? 0u : args.last ().trimmed ().toUInt (&ok);
        if (ok && (n == 1 || n == 2))
          {
            client.fmt.channels = n;
            client.fmt.frames = tcirelay::clampFrames (client.fmt.frames, n);
          }
        return {QString {"audio_stream_channels:%1;"}.arg (client.fmt.channels)};
      }
    if (name == "audio_stream_samples")
      {
        bool ok {false};
        auto const n = args.isEmpty () ? 0u : args.last ().trimmed ().toUInt (&ok);
        if (ok && n > 0) client.fmt.frames = tcirelay::clampFrames (n, client.fmt.channels);
        return {QString {"audio_stream_samples:%1;"}.arg (client.fmt.frames)};
      }
    if (name == "audio_start" || name == "audio_stop")
      {
        // un solo ricevitore (trx_count:1): si accetta 0 o niente
        if (!args.isEmpty () && args.first ().trimmed () != "0" && !args.first ().trimmed ().isEmpty ()) return {};
        bool const on = name == "audio_start";
        // voce 525 seguito: audio RX vietato nei parametri: la risposta dice che resta fermo
        if (on && !audioAllowed_)
          {
            LOG_INFO ("TCI server: audio RX chiesto da un altro programma, vietato nei parametri");
            client.audio = false;
            return {QStringLiteral ("audio_stop:0;")};
          }
        if (on != client.audio)
          LOG_INFO ("TCI server: audio RX " << (on ? "chiesto" : "fermato") << " da un altro programma ("
                    << client.fmt.rate << " Hz, " << tcirelay::sampleTypeName (client.fmt.type).toStdString ()
                    << ", " << client.fmt.channels << " canali)");
        client.audio = on;
        client.pending.clear ();
        client.rs.reset ();
        return {name + ":0;"};
      }
    if (name == "if") return {"if:0,0,0;"};
    if (name == "rx_enable") return {"rx_enable:0,true;"};
    if (name == "protocol" || name == "device" || name == "ready") return greeting ();
    return {};
  }

  bool TciServer::audioWanted () const
  {
    for (auto const& e : state_) if (e.second.audio) return true;
    return false;
  }

  void TciServer::feedRxAudio (qint16 const * samples, int count)
  {
    if (!samples || count <= 0 || state_.empty ()) return;
    // voce 525: prima si preparano i pacchetti, poi si mandano a socket ancora vivi (un invio puo' far arrivare la
    // chiusura del programma e togliere la sua voce da state_)
    QList<QPair<QPointer<QWebSocket>, QByteArray>> out;
    for (auto & e : state_)
      {
        auto & c = e.second;
        if (!c.audio) continue;
        c.rs.feed (samples, count, c.pending);
        std::size_t const fr = tcirelay::clampFrames (c.fmt.frames, c.fmt.channels);
        std::size_t off = 0;
        while (c.pending.size () - off >= fr)
          {
            out << qMakePair (QPointer<QWebSocket> {e.first}, tcirelay::rxAudioFrame (0, c.fmt, c.pending.data () + off, quint32 (fr)));
            off += fr;
          }
        c.pending.erase (c.pending.begin (), c.pending.begin () + std::ptrdiff_t (off));
      }
    for (auto const& p : out)
      {
        if (!p.first || !p.first->isValid ()) continue;
        auto it = state_.find (p.first.data ());
        if (it == state_.end ()) continue;
        auto const queued = p.first->bytesToWrite ();
        bool const full = it->second.dropping ? queued > tcirelay::kResumeQueuedBytes : queued > tcirelay::kMaxQueuedBytes;
        if (full != it->second.dropping)
          {
            it->second.dropping = full;
            if (full) LOG_WARN ("TCI server: un programma collegato non legge l'audio (coda oltre "
                                << tcirelay::kMaxQueuedBytes / 1024 << " kB): pacchetti saltati");
            else LOG_INFO ("TCI server: il programma collegato legge di nuovo l'audio");
          }
        if (!full) p.first->sendBinaryMessage (p.second);
      }
  }

  void TciServer::feedRxBlock (quint64 epoch, int start, qint16 const * samples, int count)
  {
    if (!samples || count <= 0) return;
    int const skip = cursor_.freshFrom (epoch, start, count);
    if (skip < count && audioWanted ()) feedRxAudio (samples + skip, count - skip);
  }

  void TciServer::onConnection ()
  {
    while (auto * s = server_->nextPendingConnection ())
      {
        // IC8TEM-Claude (19/12, voce 525 seguito): sulla rete locale entrano solo gli indirizzi privati
        if (lan_)
          {
            bool v4 {false};
            auto const ip = s->peerAddress ().toIPv4Address (&v4);
            if (!v4 || !tcirelay::lanPeerAllowed (ip))
              {
                LOG_WARN ("TCI server: rifiutato " << s->peerAddress ().toString () << ", non e' della rete locale");
                s->abort ();
                s->deleteLater ();
                continue;
              }
          }
        LOG_INFO ("TCI server: collegato " << s->peerAddress ().toString () << ':' << s->peerPort ());
        clients_ << QPointer<QWebSocket> {s};
        state_[s] = newClient ();   // voce 525: formato di serie dei parametri, audio spento
        if (!timer_->isActive ()) timer_->start ();   // voce 397 C10
        connect (s, &QWebSocket::textMessageReceived, this, [this, s] (QString const& msg) {
            for (auto const& part : msg.split (';', SkipEmptyParts))
              {
                auto it = state_.find (s);
                if (it == state_.end ()) return;   // voce 525: programma gia' scollegato
                for (auto const& r : reply (part, it->second)) s->sendTextMessage (r);
              }
          });
        connect (s, &QWebSocket::disconnected, this, [this, s] {
            LOG_INFO ("TCI server: scollegato");
            clients_.removeAll (QPointer<QWebSocket> {s});
            clients_.removeAll (QPointer<QWebSocket> {});   // voce 397 C10: anche i gia' distrutti
            state_.erase (s);   // voce 525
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
        out << QString {"trx:0,%1;"}.arg (tf (tx));
      }
    // voce 525: anche modo, split e VFO di TX cambiati in NBMODES o sulla radio
    auto const mode = tciMode (view_.mode ? view_.mode () : QString {});
    if (mode != lastMode_)
      {
        if (!lastMode_.isEmpty ()) out << QString {"modulation:0,%1;"}.arg (mode);
        lastMode_ = mode;
      }
    bool const split = view_.split && view_.split ();
    if (split != lastSplit_)
      {
        lastSplit_ = split;
        out << QString {"split_enable:0,%1;"}.arg (tf (split));
      }
    auto const txf = view_.txFrequency ? view_.txFrequency () : 0;
    auto const txShown = txf > 0 ? txf : f;
    if (txShown != lastTxFreq_)
      {
        lastTxFreq_ = txShown;
        out << QString {"vfo:0,1,%1;"}.arg (txShown);
      }
    if (out.isEmpty ()) return;
    auto const clients = clients_;
    for (auto const& c : clients)
      if (c) for (auto const& r : out) c->sendTextMessage (r);
  }
}
