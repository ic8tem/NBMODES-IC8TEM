// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 13): flusso I/Q TCI che riparte da solo e «rete» che osserva e corregge (vedi l'.hpp).
#include "Audio/NbmTciIq.hpp"
#include "Transceiver/TCIStream.hpp"

#include <QDateTime>
#include <QTimer>
#include <QUrl>
#include <QWebSocket>
#include <algorithm>
#include <cstring>

namespace nbm
{
  namespace tciiq
  {
    namespace
    {
      QString sameHost (QString h)
      {
        h = h.toLower ();
        return h == "localhost" ? QStringLiteral ("127.0.0.1") : h;
      }
    }

    Address parseAddress (QString const& text)
    {
      Address a;
      auto t = text.trimmed ();
      auto const hash = t.lastIndexOf ('#');
      if (hash >= 0)
        {
          bool ok = false;
          int const n = t.mid (hash + 1).trimmed ().toInt (&ok);
          if (ok && n >= 1) a.receiver = n - 1;
          t = t.left (hash).trimmed ();
        }
      if (t.isEmpty ()) return a;
      if (t.startsWith (':')) t.prepend ("localhost");          // come TCITransceiver: host vuoto = localhost
      if (!t.contains ("://")) t.prepend ("ws://");
      QUrl u {t};
      if (!u.isValid () || u.host ().isEmpty ()) return a;
      if (u.port () == -1) u.setPort (40001);
      a.hostPort = sameHost (u.host ()) + ':' + QString::number (u.port ());
      a.url = u.toString ();
      a.ok = true;
      return a;
    }

    Choice choose (QString const& device, QString const& control, int controlRx)
    {
      Choice c;
      auto ctl = parseAddress (control);
      if (ctl.ok && ctl.receiver < 0) ctl.receiver = std::max (0, controlRx);
      auto const dev = parseAddress (device);
      if (device.trimmed ().isEmpty ())
        {
          if (ctl.ok)
            {
              c.main = ctl;
              c.why = "stesso server e stesso ricevitore del controllo TCI";
            }
          else
            {
              c.main = parseAddress ("localhost:40001");
              c.main.receiver = 0;
              c.why = "indirizzo di serie localhost:40001, ricevitore 1";
            }
        }
      else if (!dev.ok)
        {
          c.main = dev;
          c.why = "indirizzo TCI non valido";
          return c;
        }
      else
        {
          c.main = dev;
          if (dev.receiver >= 0)
            c.why = "ricevitore scelto con #N";
          else if (ctl.ok && ctl.hostPort == dev.hostPort)
            {
              c.main.receiver = ctl.receiver;
              c.why = "stesso ricevitore del controllo TCI";
            }
          else
            {
              c.main.receiver = 0;
              c.why = "ricevitore 1";
            }
        }
      // riserva per il «cambio sorgente»: il server del controllo, solo se e' un altro server (stessa radio in uso);
      // un altro ricevitore dello stesso server no: cambierebbe il canale scelto dall'operatore
      if (ctl.ok && ctl.hostPort != c.main.hostPort) c.alt = ctl;
      return c;
    }

    bool isReceiveOnlyCommand (QString const& cmd)
    {
      auto const t = cmd.trimmed ().toLower ();
      if (!t.endsWith (';') || t.count (';') != 1) return false;     // un comando alla volta
      return t.startsWith ("iq_samplerate:") || t.startsWith ("iq_start:") || t.startsWith ("iq_stop:");
    }

    Frame decodeFrame (QByteArray const& data, int receiver, std::vector<std::complex<float>>& out)
    {
      Frame f;
      if (data.size () < int (TciStream::HeaderSize)) return f;
      TciStream::Header h;
      std::memcpy (&h, data.constData (), sizeof h);
      if (h.type != TciStream::IqStream) return f;
      f.iq = true;
      f.receiver = int (h.receiver);
      f.sampleRate = h.sampleRate;
      if (f.receiver != receiver) return f;
      auto const * p = data.constData () + TciStream::HeaderSize;
      int const bytes = data.size () - int (TciStream::HeaderSize);
      int const scalar = h.format == 0 ? 2 : h.format == 1 ? 3 : 4;
      int const pairs = int (std::min<qint64> (h.length, bytes / scalar) / 2);
      out.resize (size_t (std::max (0, pairs)));
      bool zero = true;
      for (int i = 0; i < pairs; ++i)
        {
          float v[2];
          for (int k = 0; k < 2; ++k)
            {
              auto const * q = p + (2 * i + k) * scalar;
              switch (h.format)
                {
                case 0: {qint16 s; std::memcpy (&s, q, 2); v[k] = s / 32768.f;} break;
                case 1: {auto const * b = reinterpret_cast<quint8 const *> (q);
                    v[k] = (qint32 (quint32 (b[0]) << 8 | quint32 (b[1]) << 16 | quint32 (b[2]) << 24) >> 8) / 8388608.f;} break;
                case 2: {qint32 s; std::memcpy (&s, q, 4); v[k] = s / 2147483648.f;} break;
                default: std::memcpy (&v[k], q, 4); break;
                }
            }
          if (zero && (v[0] != 0.f || v[1] != 0.f)) zero = false;
          out[size_t (i)] = {v[0], v[1]};
        }
      f.pairs = std::max (0, pairs);
      f.allZero = zero;
      return f;
    }

    QByteArray makeFrame (int receiver, quint32 sampleRate, std::complex<float> const * iq, int pairs)
    {
      TciStream::Header h {};
      h.receiver = quint32 (receiver);
      h.sampleRate = sampleRate;
      h.format = TciStream::Float32Format;
      h.codec = TciStream::UncompressedCodec;
      h.length = quint32 (2 * pairs);
      h.type = TciStream::IqStream;
      h.channels = TciStream::DefaultChannels;
      QByteArray out (int (TciStream::HeaderSize) + pairs * 8, '\0');
      std::memcpy (out.data (), &h, sizeof h);
      for (int i = 0; i < pairs; ++i)
        {
          float const v[2] {iq[i].real (), iq[i].imag ()};
          std::memcpy (out.data () + TciStream::HeaderSize + 8 * i, v, 8);
        }
      return out;
    }

    char const * actionName (Action a)
    {
      switch (a)
        {
        case Action::RestartStream: return "riavvio del flusso (iq_start di nuovo)";
        case Action::Reconnect: return "riconnessione TCI";
        case Action::SwitchSource: return "cambio sorgente";
        case Action::GiveUp: return "resa (tentativi finiti)";
        default: return "nessuna";
        }
    }

    char const * causeName (Cause c)
    {
      switch (c)
        {
        case Cause::NotConnected: return "TCI non collegato";
        case Cause::NoIq: return "collegato ma senza I/Q";
        case Cause::OtherReceiver: return "arriva l'I/Q di un altro ricevitore";
        case Cause::Silent: return "I/Q tutto a zero";
        case Cause::GaveUp: return "tentativi finiti";
        default: return "flusso regolare";
        }
    }

    void Observer::start (qint64 now, bool hasAlternate)
    {
      *this = Observer {l_};
      hasAlt_ = hasAlternate;
      lastAction_ = now;           // l'apertura conta come primo tentativo
    }

    void Observer::connected (qint64 now)
    {
      connected_ = true;
      connectedAt_ = now;
      restarts_ = 0;
      zeroSince_ = -1;
      silentRestarted_ = false;
    }

    void Observer::disconnected (qint64 now)
    {
      if (!connected_) return;
      connected_ = false;
      lastAction_ = now;           // il primo tentativo dopo retryMinMs dalla caduta
      if (slow_)                   // il server era vivo: dopo la sua caduta un giro di tentativi nuovo
        {
          slow_ = false;
          reconnects_ = 0;
        }
    }

    void Observer::samples (qint64 now, bool allZero)
    {
      lastSample_ = now;
      everData_ = true;
      slow_ = false;
      reconnects_ = 0;
      restarts_ = 0;
      if (allZero)
        {
          if (zeroSince_ < 0) zeroSince_ = now;
        }
      else
        {
          zeroSince_ = -1;
          silentRestarted_ = false;
        }
    }

    void Observer::setTransmitting (bool on, qint64 now)
    {
      if (on == tx_) return;
      tx_ = on;
      if (!on)
        {
          lastAction_ = std::max (lastAction_, now);
          restarts_ = 0;
          zeroSince_ = -1;
          silentRestarted_ = false;
        }
    }

    void Observer::otherReceiver (qint64 now, int rx)
    {
      otherRx_ = rx;
      otherAt_ = now;
    }

    qint64 Observer::retryDelay () const
    {
      qint64 d = l_.retryMinMs;
      for (int i = 0; i < reconnects_ && d < l_.retryMaxMs; ++i) d *= 2;
      return std::min<qint64> (d, l_.retryMaxMs);
    }

    Action Observer::count (Action a, qint64 now)
    {
      lastAction_ = now;
      ++corrections_;
      return a;
    }

    Action Observer::decide (qint64 now)
    {
      if (gaveUp_ || tx_) return Action::None;
      auto const nextAttempt = [this, now] {
          if (reconnects_ >= l_.maxReconnects)
            {
              // IC8TEM-Claude (11/12, revisione): server vivo (collegato) ma senza I/Q, per esempio SDR fermato in
              // ExpertSDR o ricevitore spento: niente resa ne' altre riconnessioni, si resta collegati e si rimanda
              // iq_start ogni slowMs, cosi' quando l'operatore riaccende il flusso torna da solo
              if (connected_ && (!hasAlt_ || switched_))
                {
                  slow_ = true;
                  return count (Action::RestartStream, now);
                }
              if (hasAlt_ && !switched_)
                {
                  switched_ = true;
                  reconnects_ = 0;
                  connected_ = false;
                  return count (Action::SwitchSource, now);
                }
              gaveUp_ = true;
              connected_ = false;
              return count (Action::GiveUp, now);
            }
          ++reconnects_;
          connected_ = false;
          restarts_ = 0;
          return count (Action::Reconnect, now);
        };
      if (!connected_)
        {
          if (now - lastAction_ < retryDelay ()) return Action::None;
          return nextAttempt ();
        }
      qint64 const ref = std::max ({connectedAt_, lastSample_, lastAction_});
      if (slow_)
        return now - ref >= l_.slowMs ? count (Action::RestartStream, now) : Action::None;
      if (now - ref >= l_.stallMs)
        {
          if (restarts_ == 0)
            {
              ++restarts_;
              return count (Action::RestartStream, now);
            }
          return nextAttempt ();
        }
      if (zeroSince_ >= 0 && !silentRestarted_ && now - zeroSince_ >= l_.silentMs)
        {
          silentRestarted_ = true;
          return count (Action::RestartStream, now);
        }
      return Action::None;
    }

    Cause Observer::cause (qint64 now) const
    {
      if (gaveUp_) return Cause::GaveUp;
      if (tx_) return Cause::Ok;                 // in TX non si giudica
      if (!connected_) return Cause::NotConnected;
      bool const flowing = lastSample_ >= connectedAt_ && lastSample_ > 0 && now - lastSample_ < l_.stallMs;
      if (flowing) return zeroSince_ >= 0 && now - zeroSince_ >= l_.silentMs ? Cause::Silent : Cause::Ok;
      if (now - std::max (connectedAt_, lastSample_) < l_.stallMs) return Cause::Ok;   // appena collegato: si aspetta
      if (otherRx_ >= 0 && now - otherAt_ < l_.stallMs) return Cause::OtherReceiver;
      return Cause::NoIq;
    }
  }

  namespace
  {
    qint64 nowMs () {return QDateTime::currentMSecsSinceEpoch ();}
  }

  TciIqClient::~TciIqClient ()
  {
    stop ();
  }

  void TciIqClient::start (Options const& o)
  {
    stop ();
    opt_ = o;
    cur_ = o.main;
    rate_ = o.rate;
    askRate_ = o.rate;
    center_ = 0;
    obs_ = tciiq::Observer {o.limits};
    obs_.start (nowMs (), o.alt.ok);
    lastCause_ = -1;
    lastOtherRx_ = -1;
    bool const tx = txWanted_;
    obs_.setTransmitting (tx, nowMs ());
    running_ = true;
    timer_ = new QTimer;
    timer_->setInterval (std::max (50, o.limits.tickMs));
    QObject::connect (timer_, &QTimer::timeout, [this] {tick ();});
    timer_->start ();
    log (QString {"TCI I/Q: apro %1, ricevitore %2, %3 S/s%4"}.arg (cur_.url).arg (receiver () + 1).arg (int (rate_))
         .arg (o.alt.ok ? QString {" (riserva: %1 ricevitore %2)"}.arg (o.alt.url).arg (o.alt.receiver + 1) : QString {}));
    openSocket ();
  }

  void TciIqClient::stop ()
  {
    running_ = false;
    if (timer_)
      {
        timer_->stop ();
        delete timer_;
        timer_ = nullptr;
      }
    if (ws_)
      {
        auto * ws = ws_;
        ws_ = nullptr;
        delete ctx_;
        ctx_ = nullptr;
        if (ws->state () == QAbstractSocket::ConnectedState)
          {
            // stessa regola del resto: solo comandi I/Q
            auto const cmd = QString {"iq_stop:%1;"}.arg (receiver ());
            if (tciiq::isReceiveOnlyCommand (cmd)) ws->sendTextMessage (cmd);
            ws->flush ();
            // IC8TEM-Claude (11/12, voce 13, test_nbm_tci_wide 2 volte su 10): il server manda I/Q finche' non legge
            // l'«iq_stop»; chiudendo subito, con pacchetti in arrivo non ancora letti, Windows chiude con un reset e
            // il server perde l'«iq_stop» (I/Q lasciato acceso sulla radio). Si chiude dopo 0,5 s e si distrugge
            // quando il server ha chiuso, al massimo dopo altri 2 s.
            QObject::connect (ws, &QWebSocket::disconnected, ws, &QObject::deleteLater);
            QTimer::singleShot (500, ws, [ws] {
                ws->close ();
                QTimer::singleShot (2000, ws, &QObject::deleteLater);
              });
          }
        else
          {
            ws->abort ();
            ws->deleteLater ();
          }
      }
  }

  void TciIqClient::dropSocket ()
  {
    if (!ws_) return;
    auto * ws = ws_;
    ws_ = nullptr;
    delete ctx_;
    ctx_ = nullptr;
    ws->abort ();
    ws->deleteLater ();
  }

  void TciIqClient::openSocket ()
  {
    dropSocket ();
    if (!running_ || !cur_.ok) return;
    ws_ = new QWebSocket;
    startSent_ = false;
    // voce 380 (revisione): connessione nuova (riconnessione, cambio sorgente): si torna a chiedere quella scelta.
    // Se il server la rifiuta ancora la si riadotta (una volta per connessione); se no un altro programma TCI che aveva
    // imposto 48000 o un server di riserva diverso ci terrebbero alla sua fino alla chiusura della finestra
    askRate_ = opt_.rate;
    askedMs_ = 0;
    lastError_.clear ();
    ctx_ = new QObject;
    auto * ws = ws_;
    QObject::connect (ws, &QWebSocket::connected, ctx_, [this] {
        ++connects_;
        connectedMs_ = nowMs ();
        obs_.connected (connectedMs_);
        log (QString {"TCI I/Q: connesso a %1 (connessione n. %2), chiedo il flusso del ricevitore %3 a %4 S/s"}
             .arg (cur_.url).arg (connects_).arg (receiver () + 1).arg (askRate_));   // voce 380: quella chiesta davvero
        // iq_start dopo «ready» (fine dello stato iniziale: alcuni server ignorano i comandi mandati prima);
        // se «ready» non arriva, dal timer poco dopo (tick)
      });
    QObject::connect (ws, &QWebSocket::textMessageReceived, ctx_, [this] (QString const& t) {onText (t);});
    QObject::connect (ws, &QWebSocket::binaryMessageReceived, ctx_, [this] (QByteArray const& d) {onBinary (d);});
    QObject::connect (ws, &QWebSocket::disconnected, ctx_, [this] {
        if (!obs_.isConnected ()) return;
        obs_.disconnected (nowMs ());
        log (QString {"TCI I/Q: connessione chiusa dal server, riprovo fra %1 s"}.arg (obs_.retryDelay () / 1000.0), true);
        health (nowMs ());
      });
    QObject::connect (ws, QOverload<QAbstractSocket::SocketError>::of (&QWebSocket::error), ctx_, [this, ws] (QAbstractSocket::SocketError) {
        lastError_ = ws->errorString ();
      });
    ws->open (QUrl {cur_.url});
  }

  bool TciIqClient::sendIq (QString const& cmd)
  {
    // IC8TEM: «mai trasmissione ne' impostazioni TX della radio»: da questa connessione escono solo comandi I/Q
    if (!tciiq::isReceiveOnlyCommand (cmd))
      {
        log ("TCI I/Q: comando rifiutato (non e' di sola ricezione): " + cmd, true);
        return false;
      }
    if (!ws_ || ws_->state () != QAbstractSocket::ConnectedState) return false;
    ws_->sendTextMessage (cmd);
    return true;
  }

  void TciIqClient::sendStart ()
  {
    // IC8TEM-Claude (13/12, voce 380, IC8TEM: «per trattare il discorso di tci a 96khz»): prima ogni riavvio del flusso
    // richiedeva sempre quella scelta (opt_.rate) anche quando il server l'aveva rifiutata e ne mandava un'altra gia'
    // adottata: il server poteva cambiare frequenza a meta' flusso e tutti i canali si rifacevano. Ora si chiede askRate_:
    // quella scelta, o quella del server se sulla stessa connessione l'ha rifiutata (onBinary). iq_samplerate si rimanda
    // comunque a ogni avvio (voluto, test_nbm_tci_iq).
    if (sendIq (QString {"iq_samplerate:%1;"}.arg (askRate_))) askedMs_ = nowMs ();
    sendIq (QString {"iq_start:%1;"}.arg (receiver ()));
    startSent_ = true;
  }

  void TciIqClient::onText (QString const& text)
  {
    for (auto const& m : text.split (';', Qt::SkipEmptyParts))
      {
        auto const t = m.trimmed ();
        auto const lower = t.toLower ();
        if (lower.startsWith ("dds:"))
          {
            auto const args = t.mid (4).split (',');
            bool ok = false;
            if (args.size () >= 2 && args[0].trimmed ().toInt (&ok) == receiver () && ok)
              {
                double const hz = args[1].trimmed ().toDouble (&ok);
                if (ok && hz > 0 && hz != center_)
                  {
                    center_ = hz;
                    if (onCenter) onCenter (center_);
                  }
              }
          }
        else if (lower.startsWith ("iq_samplerate:"))
          {
            double const fs = t.mid (14).trimmed ().toDouble ();
            if (fs > 0 && int (fs) != askRate_) log (QString {"TCI I/Q: il server annuncia %1 S/s (chiesti %2)"}.arg (fs).arg (askRate_));
          }
        else if (lower == "ready")
          {
            // fine dello stato iniziale del server: ora si chiede l'I/Q; di nuovo se il timer l'aveva gia' chiesto
            // prima di «ready» (PC lento) e non e' arrivato niente
            if (!startSent_ || !obs_.dataSinceConnect ()) sendStart ();
          }
      }
  }

  void TciIqClient::onBinary (QByteArray const& data)
  {
    auto const f = tciiq::decodeFrame (data, receiver (), buf_);
    if (!f.iq) return;
    qint64 const now = nowMs ();
    if (f.receiver != receiver ())
      {
        obs_.otherReceiver (now, f.receiver);
        return;
      }
    // correzione: il server manda a un'altra frequenza di campionamento (ha rifiutato iq_samplerate): si adotta la
    // sua, altrimenti tutti i canali sarebbero spostati e nessuna decodifica uscirebbe
    if (f.sampleRate >= 8000 && f.sampleRate <= 4000000 && double (f.sampleRate) != rate_)
      {
        log (QString {"TCI I/Q: correzione: il server manda %1 S/s invece di %2, adotto la sua"}.arg (f.sampleRate).arg (rate_), true);
        rate_ = f.sampleRate;
        if (onRate) onRate (rate_);
      }
    // voce 380 (revisione): rifiuto vero solo se dopo RefuseMs dalla richiesta i pacchetti sono ancora a un'altra
    // frequenza (i primi possono essere alla vecchia, mentre il server cambia); e si chiede solo una delle 4 del TCI
    if (askedMs_ > 0 && int (rate_) != askRate_ && now - askedMs_ >= RefuseMs && tciiq::roundRate (int (rate_)) == int (rate_))
      {
        log (QString {"TCI I/Q: il server non accetta %1 S/s: su questa connessione chiedo i suoi %2"}.arg (askRate_).arg (int (rate_)));
        askRate_ = int (rate_);
      }
    obs_.samples (now, f.allZero);
    if (lastCause_ != int (tciiq::Cause::Ok)) health (now);
    if (onSamples && f.pairs > 0) onSamples (buf_.data (), f.pairs);
  }

  void TciIqClient::health (qint64 now)
  {
    auto const c = obs_.cause (now);
    int const other = c == tciiq::Cause::OtherReceiver ? obs_.lastOtherRx () : -1;
    if (int (c) == lastCause_ && other == lastOtherRx_) return;
    // dopo un problema «regolare» solo quando i campioni arrivano davvero (non appena ricollegati: revisione 11/12)
    bool const problem = lastCause_ > int (tciiq::Cause::Ok);
    if (c == tciiq::Cause::Ok && problem && !obs_.transmitting () && !obs_.dataSinceConnect ()) return;
    if (c == tciiq::Cause::Ok && problem)
      log (QString {"TCI I/Q: flusso di nuovo regolare (%1 correzioni finora)"}.arg (obs_.corrections ()));
    lastCause_ = int (c);
    lastOtherRx_ = other;
    if (onHealth) onHealth (c, other);
  }

  void TciIqClient::setTransmitting (bool on)
  {
    if (on == txWanted_) return;
    txWanted_ = on;
    if (!running_) return;
    obs_.setTransmitting (on, nowMs ());
    log (on ? "TCI I/Q: trasmissione, controllo del flusso sospeso" : "TCI I/Q: fine trasmissione, controllo del flusso ripreso");
  }

  void TciIqClient::tick ()
  {
    if (!running_) return;
    qint64 const now = nowMs ();
    // server senza «ready»: iq_start lo stesso poco dopo la connessione
    if (obs_.isConnected () && !startSent_ && now - connectedMs_ >= std::min (1500, obs_.limits ().stallMs / 2)) sendStart ();
    auto const why = obs_.cause (now);
    // un altro ricevitore al posto del nostro: si scrive (una volta al minuto); per il resto e' un flusso vuoto come gli
    // altri (iq_start, riconnessione, poi iq_start lento), il ricevitore scelto non si cambia da soli
    if (why == tciiq::Cause::OtherReceiver && now - lastOtherLog_ > 60000)
      {
        lastOtherLog_ = now;
        log (QString {"TCI I/Q: il server manda l'I/Q del ricevitore %1, non del %2"}.arg (obs_.lastOtherRx () + 1).arg (receiver () + 1), true);
      }
    auto const a = obs_.decide (now);
    if (a != tciiq::Action::None)
      {
        auto line = QString {"TCI I/Q: correzione n. %1: %2 (causa: %3)"}.arg (obs_.corrections ())
          .arg (tciiq::actionName (a)).arg (tciiq::causeName (why));
        if (obs_.slow ()) line += QString {", server collegato ma senza I/Q: iq_start ogni %1 s senza riconnettersi"}.arg (obs_.limits ().slowMs / 1000);
        if (a == tciiq::Action::Reconnect)
          line += QString {", tentativo %1 di %2 su %3"}.arg (obs_.reconnects ()).arg (obs_.limits ().maxReconnects).arg (cur_.url);
        if (!lastError_.isEmpty () && a != tciiq::Action::RestartStream) line += ", ultimo errore: " + lastError_;
        switch (a)
          {
          case tciiq::Action::RestartStream:
            log (line, true);
            sendStart ();
            break;
          case tciiq::Action::Reconnect:
            log (line, true);
            openSocket ();
            break;
          case tciiq::Action::SwitchSource:
            log (line + QString {": da %1 ricevitore %2 a %3 ricevitore %4"}.arg (cur_.url).arg (receiver () + 1)
                 .arg (opt_.alt.url).arg (opt_.alt.receiver + 1), true);
            cur_ = opt_.alt;
            openSocket ();
            break;
          case tciiq::Action::GiveUp:
            log (line + ": il flusso I/Q resta fermo; riapri la finestra a banda larga o la sorgente SDR per riprovare", true);
            dropSocket ();
            break;
          default:
            break;
          }
      }
    health (now);
  }
}
