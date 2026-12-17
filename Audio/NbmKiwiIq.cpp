// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 44b S7): client KiwiSDR in modo I/Q, vedi NbmKiwiIq.hpp.
#include "Audio/NbmKiwiIq.hpp"

#include <QDateTime>
#include <QObject>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QTimer>
#include <QWebSocket>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace nbm
{
  namespace kiwi
  {
    namespace
    {
      qint64 nowMs () {return QDateTime::currentMSecsSinceEpoch ();}

      quint32 le32 (unsigned char const * u)
      {
        return quint32 (u[0]) | quint32 (u[1]) << 8 | quint32 (u[2]) << 16 | quint32 (u[3]) << 24;
      }

      double constexpr GpsEpochUnix = 315964800.0;   // 6/1/1980
      double constexpr WeekSeconds = 604800.0;
      double constexpr GpsLeapSeconds = 18.0;         // GPS - UTC dal 2017
      double constexpr MinLatency = -1.0, MaxLatency = 15.0;

      double wrapWeek (double d)
      {
        d = std::fmod (d, WeekSeconds);
        if (d > WeekSeconds / 2) d -= WeekSeconds;
        if (d < -WeekSeconds / 2) d += WeekSeconds;
        return d;
      }
    }

    Options parseDevice (QString const& text)
    {
      Options o;
      auto t = text.trimmed ();
      auto fail = [&o] (QString const& token) {
          o.ok = false;
          o.error = QObject::tr ("KiwiSDR: cannot read «%1» (example: kiwi.example.org:8073 pwd=secret ritardo=0.8)").arg (token);
          return o;
        };
      struct Scheme {char const * prefix; bool tls; bool given;};
      bool hadScheme = false;
      for (auto const& s : {Scheme {"kiwi://", false, false}, Scheme {"kiwisdr://", false, false}, Scheme {"ws://", false, true},
                            Scheme {"wss://", true, true}, Scheme {"http://", false, true}, Scheme {"https://", true, true}})
        if (t.startsWith (QLatin1String (s.prefix), Qt::CaseInsensitive))
          {
            t = t.mid (int (std::strlen (s.prefix)));
            o.tls = s.tls;
            o.schemeGiven = s.given;
            hadScheme = true;
            break;
          }
      // percorso rimasto da un'altra sorgente (file WAV, DLL): qui serve l'indirizzo del KiwiSDR
      if (!hadScheme && (t.contains ('\\') || t.startsWith ('/') || t.endsWith (".dll", Qt::CaseInsensitive)
                         || t.endsWith (".wav", Qt::CaseInsensitive) || QRegularExpression {"^[A-Za-z]:"}.match (t).hasMatch ()))
        o.ignoredPath = true;
      if (t.isEmpty () || o.ignoredPath)
        {
          o.ok = false;
          o.error = QObject::tr ("KiwiSDR: write the address of the receiver in File or DLL (example: kiwi.example.org:8073)");
          return o;
        }
      bool haveAddress = false, havePort = false;
      // niente virgola fra i separatori: ritardo=0,8
      for (auto const& token : t.split (QRegularExpression {"[\\s;&?]+"}, Qt::SkipEmptyParts))
        {
          int const eq = token.indexOf ('=');
          if (eq >= 0)
            {
              auto const key = token.left (eq).toLower ();
              auto const raw = token.mid (eq + 1);
              auto val = raw.toLower ();
              bool ok = false;
              if (key == "pwd" || key == "password" || key == "p")
                o.password = raw;
              else if (key == "ritardo" || key == "delay")
                {
                  double mult = 1000;
                  if (val.endsWith ("ms")) {mult = 1; val.chop (2);}
                  else if (val.endsWith ('s')) val.chop (1);
                  val.replace (',', '.');
                  double const v = val.toDouble (&ok) * mult;
                  if (!ok || v < 0 || v > MaxDelayMs) return fail (token);
                  o.delayMs = qint64 (std::llround (v));
                }
              else if (key == "agc")
                {
                  if (val == "1" || val == "on" || val == "yes" || val == "true") o.agc = true;
                  else if (val == "0" || val == "off" || val == "no" || val == "false") o.agc = false;
                  else return fail (token);
                }
              else if (key == "gain")
                {
                  int const g = val.toInt (&ok);
                  if (!ok || g < 0 || g > 120) return fail (token);
                  o.gain = g;
                }
              else if (key == "comp" || key == "compression")   // voce 44b: solo il modo audio comprime
                {
                  if (val == "1" || val == "on" || val == "yes" || val == "true") o.compression = true;
                  else if (val == "0" || val == "off" || val == "no" || val == "false") o.compression = false;
                  else return fail (token);
                }
              else if (key == "mode" || key == "mod")
                {
                  if (val != "iq") return fail (token);     // il modo audio e' un'altra sorgente
                }
              else if (key == "f")                          // indirizzo copiato dal browser: ?f=14074usb
                continue;
              else
                return fail (token);
              continue;
            }
          if (haveAddress) return fail (token);
          haveAddress = true;
          QString addr = token;
          int const slash = addr.indexOf ('/');           // host:8073/ o host:8073/?f=...
          if (slash >= 0) addr = addr.left (slash);
          QString host = addr, port;
          if (addr.startsWith ('['))                      // [::1]:8073
            {
              int const close = addr.indexOf (']');
              if (close < 0) return fail (token);
              host = addr.mid (1, close - 1);
              if (close + 1 < addr.size ())
                {
                  if (addr[close + 1] != ':') return fail (token);
                  port = addr.mid (close + 2);
                }
            }
          else if (addr.count (':') == 1)
            {
              int const c = addr.indexOf (':');
              host = addr.left (c);
              port = addr.mid (c + 1);
            }
          if (host.isEmpty ()) return fail (token);
          o.host = host;
          if (!port.isNull ())
            {
              bool ok = false;
              uint const p = port.toUInt (&ok);
              if (!ok || p < 1 || p > 65535) return fail (token);
              o.port = quint16 (p);
              havePort = true;
            }
        }
      if (!haveAddress) return fail (t);
      if (!havePort && o.tls && o.schemeGiven) o.port = 443;
      if (o.port == 443 && !o.schemeGiven) o.tls = true;
      return o;
    }

    QString sourceLabel (QString const& deviceText, bool audio)
    {
      auto const name = audio ? QObject::tr ("KiwiSDR audio") : QObject::tr ("KiwiSDR I/Q");
      auto const o = parseDevice (deviceText);
      if (!o.ok) return name;
      auto const host = o.host.contains (':') ? '[' + o.host + ']' : o.host;
      return QString {"%1 %2:%3"}.arg (name, host).arg (o.port);
    }

    QUrl streamUrl (Options const& o, bool tls, quint32 stamp)
    {
      QUrl u;
      u.setScheme (tls ? "wss" : "ws");
      u.setHost (o.host);
      u.setPort (o.port);
      u.setPath (QString {"/%1/SND"}.arg (stamp));
      return u;
    }

    QString tuneCommand (double centerHz, bool audio)
    {
      if (audio)
        return QString {"SET mod=usb low_cut=%1 high_cut=%2 freq=%3"}
          .arg (AudioLowCut).arg (AudioHighCut).arg (centerHz / 1000.0, 0, 'f', 3);
      return QString {"SET mod=iq low_cut=%1 high_cut=%2 freq=%3"}
        .arg (-qint64 (PassHz)).arg (qint64 (PassHz)).arg (centerHz / 1000.0, 0, 'f', 3);
    }

    QString authCommand (QString const& password)
    {
      return QString {"SET auth t=%1 p=%2"}.arg (password.isEmpty () ? "kiwi" : "prot", password);
    }

    QString agcCommand (Options const& o)
    {
      return QString {"SET agc=%1 hang=0 thresh=-100 slope=6 decay=1000 manGain=%2"}.arg (o.agc ? 1 : 0).arg (o.gain);
    }

    QList<QPair<QString, QString>> parseMsg (QByteArray const& body)
    {
      QList<QPair<QString, QString>> out;
      for (auto const& part : body.split (' '))
        {
          if (part.isEmpty ()) continue;
          int const eq = part.indexOf ('=');
          if (eq < 0) out << qMakePair (QString::fromUtf8 (part), QString {});
          else out << qMakePair (QString::fromUtf8 (part.left (eq)), QString::fromUtf8 (part.mid (eq + 1)));
        }
      return out;
    }

    Refusal refusalOf (QString const& key, QString const& value)
    {
      if (key == "too_busy") return Refusal::TooBusy;
      if (key == "badp" && value == "1") return Refusal::BadPassword;
      if (key == "down") return Refusal::Down;
      if (key == "redirect") return Refusal::Redirect;
      return Refusal::None;
    }

    QString refusalText (Refusal r, QString const& value)
    {
      switch (r)
        {
        case Refusal::TooBusy:
          return QObject::tr ("KiwiSDR: too many users, all channels are busy; new attempt in 30 s");
        case Refusal::BadPassword:
          return QObject::tr ("KiwiSDR: password refused, or no free channel without password (pwd= in File or DLL); new attempt in 30 s");
        case Refusal::Down:
          return QObject::tr ("KiwiSDR: the receiver is down or being updated; new attempt in 30 s");
        case Refusal::Redirect:
          return QObject::tr ("KiwiSDR: the receiver sends to another address (%1): write it in File or DLL").arg (value);
        case Refusal::TimeLimit:
          return QObject::tr ("KiwiSDR: time limit of the receiver reached (%1); new attempt in 30 s").arg (value);
        case Refusal::None:
          break;
        }
      return {};
    }

    bool parseSnd (QByteArray const& body, bool iq, SndFrame * f, std::vector<std::complex<float>>& out, ImaAdpcm * adpcm)
    {
      int const head = 7 + (iq ? 10 : 0);
      if (body.size () < head || body.size () > MaxSndBytes || !f) return false;   // voce 460: limite di 64 KB
      auto const * u = reinterpret_cast<unsigned char const *> (body.constData ());
      SndFrame s;
      s.flags = u[0];
      s.seq = le32 (u + 1);
      s.smeter = quint16 (u[5] << 8 | u[6]);
      // ADPCM: in I/Q non succede (chiesta compression=0); in audio (voce 44b) serve il decodificatore
      if ((s.flags & FlagCompressed) && (iq || !adpcm)) return false;
      if (!iq && (s.flags & FlagIq)) return false;      // voce 44b: frame I/Q in modo audio (altro formato)
      if (iq)
        {
          s.lastGps = u[7];
          s.gpssec = le32 (u + 9);
          s.gpsnsec = le32 (u + 13);
          s.gps = s.lastGps != 255 && (s.gpssec || s.gpsnsec) && s.gpsnsec < 1000000000u;
        }
      int const bytes = body.size () - head;
      unsigned char const * p = u + head;
      bool const le = s.flags & FlagLittleEndian;
      float constexpr k = 1.f / 32768.f;
      auto sample = [le] (unsigned char const * q) {
          return qint16 (le ? quint16 (q[0] | q[1] << 8) : quint16 (q[0] << 8 | q[1]));
        };
      if (iq)
        {
          s.pairs = bytes / 4;
          out.resize (size_t (s.pairs));
          for (int i = 0; i < s.pairs; ++i)
            out[size_t (i)] = {sample (p + 4 * i) * k, sample (p + 4 * i + 2) * k};
        }
      else if (s.flags & FlagCompressed)
        {
          // voce 44b: IMA ADPCM, 2 campioni per byte (prima il nibble basso), stato che continua dal frame prima
          s.pairs = bytes * 2;
          out.resize (size_t (s.pairs));
          for (int i = 0; i < bytes; ++i)
            {
              out[size_t (2 * i)] = {adpcm->next (p[i] & 15), 0.f};
              out[size_t (2 * i + 1)] = {adpcm->next (p[i] >> 4), 0.f};
            }
        }
      else
        {
          s.pairs = bytes / 2;                            // audio: solo I (16 bit big-endian)
          out.resize (size_t (s.pairs));
          for (int i = 0; i < s.pairs; ++i) out[size_t (i)] = {sample (p + 2 * i) * k, 0.f};
        }
      *f = s;
      return true;
    }

    bool gpsLatencyMs (qint64 arrivalUtcMs, quint32 gpssec, quint32 gpsnsec, int pairs, double rate, qint64 * latencyMs)
    {
      if (!(rate > 0) || (!gpssec && !gpsnsec)) return false;
      double const arrival = arrivalUtcMs / 1000.0;
      double const end = double (gpssec) + gpsnsec * 1e-9 + pairs / rate;   // ora del campione dopo l'ultimo
      double candidates[2];
      int n = 0;
      if (gpssec >= quint32 (WeekSeconds))
        candidates[n++] = arrival - end;                                      // secondi Unix
      else
        {
          double const lg = wrapWeek (arrival - GpsEpochUnix + GpsLeapSeconds - end);   // settimana GPS (la vera)
          candidates[n++] = lg;
          candidates[n++] = lg - GpsLeapSeconds;                              // settimana in UTC
        }
      for (int i = 0; i < n; ++i)
        if (candidates[i] >= MinLatency && candidates[i] <= MaxLatency)
          {
            if (latencyMs) *latencyMs = qint64 (std::llround (candidates[i] * 1000.0));
            return true;
          }
      return false;
    }

    void DelayEstimator::add (qint64 ms)
    {
      if (values_.size () < size_t (Keep)) values_.push_back (ms);
      else values_[pos_] = ms;
      pos_ = (pos_ + 1) % size_t (Keep);
    }

    qint64 DelayEstimator::median () const
    {
      if (values_.empty ()) return 0;
      auto v = values_;
      auto const mid = v.begin () + v.size () / 2;
      std::nth_element (v.begin (), mid, v.end ());
      return *mid;
    }
  }

  using namespace kiwi;

  KiwiIqClient::~KiwiIqClient ()
  {
    stop ();
  }

  void KiwiIqClient::start (Options const& options, double centerHz)
  {
    stop ();
    opt_ = options;
    tls_ = options.tls;
    rate_ = NominalRate;
    center_ = centerHz;
    sentCenter_ = -1;
    running_ = true;
    connected_ = attempting_ = configured_ = streaming_ = false;
    everConnected_ = tlsTried_ = gaveUp_ = false;
    latencyKnown_ = warnedDelay_ = warnedNoGps_ = warnedRange_ = false;
    latency_ = 0;
    refusal_ = Refusal::None;
    failures_ = 0;
    lost_ = 0;
    lastAttempt_ = 0;
    delays_.reset ();
    ctx_ = new QObject;
    ws_ = new QWebSocket {QString {}, QWebSocketProtocol::VersionLatest, ctx_};
    ws_->setMaxAllowedIncomingMessageSize (4 << 20);    // load_cfg e' grande, ma non oltre
    QObject::connect (ws_, &QWebSocket::connected, ctx_, [this] {
        attempting_ = false;
        connected_ = true;
        everConnected_ = true;
        ++connects_;
        configured_ = streaming_ = haveSeq_ = false;
        sentCenter_ = -1;
        framesNoGps_ = 0;
        limitInfo_.clear ();
        limitMs_ = 0;
        delays_.reset ();
        adpcm_.reset ();                            // voce 44b: il codificatore del KiwiSDR riparte da zero
        lastData_ = lastKeepalive_ = connectedAt_ = nowMs ();
        if (failures_ == 0)
          log (QString {"KiwiSDR: connesso a %1:%2%3"}.arg (opt_.host).arg (opt_.port).arg (tls_ ? " (wss)" : ""));
        sendText (authCommand (opt_.password));     // voce 44b, revisione: t=prot con la password
      });
    QObject::connect (ws_, &QWebSocket::disconnected, ctx_, [this] {
        if (connected_) closed ();
        else if (attempting_) failure (QString {"KiwiSDR: %1:%2 ha chiuso la connessione durante l'apertura"}.arg (opt_.host).arg (opt_.port));
      });
    QObject::connect (ws_, QOverload<QAbstractSocket::SocketError>::of (&QWebSocket::error), ctx_,
                      [this] (QAbstractSocket::SocketError e) {
        if (!attempting_ || !running_) return;     // connessione gia' aperta: ci pensa disconnected
        hostMissing_ = e == QAbstractSocket::HostNotFoundError;   // il nome non esiste: niente prova wss
        failure (QString {"KiwiSDR: %1:%2 non risponde (%3)"}.arg (opt_.host).arg (opt_.port).arg (ws_->errorString ()));
      });
    QObject::connect (ws_, &QWebSocket::binaryMessageReceived, ctx_, [this] (QByteArray const& m) {onBinary (m);});
    QObject::connect (ws_, &QWebSocket::textMessageReceived, ctx_, [this] (QString const& m) {onBinary (m.toUtf8 ());});
    retry_ = new QTimer {ctx_};
    retry_->setSingleShot (true);
    QObject::connect (retry_, &QTimer::timeout, ctx_, [this] {connectNow ();});
    watch_ = new QTimer {ctx_};
    watch_->setInterval (1000);
    QObject::connect (watch_, &QTimer::timeout, ctx_, [this] {tick ();});
    watch_->start ();
    if (opt_.delayMs > WarnDelayMs)
      notice (QObject::tr ("KiwiSDR: delay %1 s is too much for FT8 (above 2 s)").arg (opt_.delayMs / 1000.0, 0, 'f', 1));
    outOfRange_ = hostMissing_ = false;
    center_ = 0;
    if (setCenterHz (centerHz)) connectNow ();     // fuori gamma: si aspetta che la radio torni fra 0 e 30 MHz
  }

  void KiwiIqClient::stop ()
  {
    if (!ctx_) return;
    running_ = false;
    connected_ = attempting_ = false;
    if (ws_) ws_->abort ();
    ws_ = nullptr;
    retry_ = nullptr;
    watch_ = nullptr;
    delete ctx_;                                    // figli compresi; le chiamate in coda verso ctx_ cadono
    ctx_ = nullptr;
  }

  bool KiwiIqClient::setCenterHz (double hz)
  {
    if (!(hz > 0) || hz > MaxCenterHz)
      {
        // revisione: prima il centro diventava comunque quello chiesto e il KiwiSDR restava sulla banda vecchia: le sue
        // decodifiche uscivano con la frequenza nuova (20 m segnati come 6 m). Ora si chiude e si aspetta
        if (hz > MaxCenterHz && !warnedRange_)
          {
            warnedRange_ = true;
            notice (QObject::tr ("KiwiSDR: %1 MHz is outside the range of the receiver (0-30 MHz)").arg (hz / 1e6, 0, 'f', 3));
            log (QString {"KiwiSDR: %1 Hz fuori gamma, connessione chiusa finche' la radio non torna fra 0 e 30 MHz"}.arg (qint64 (hz)), true);
          }
        outOfRange_ = true;
        if (retry_) retry_->stop ();
        if (ws_ && (connected_ || attempting_))
          {
            attempting_ = false;
            if (connected_) ws_->close ();
            else ws_->abort ();
          }
        return false;
      }
    warnedRange_ = false;
    bool const wasOut = outOfRange_;
    outOfRange_ = false;
    center_ = hz;
    if (connected_ && configured_ && hz != sentCenter_) sendTune ();
    else if (wasOut && running_ && !connected_ && !attempting_) scheduleReconnect ();   // non prima dei 30 s
    return true;
  }

  void KiwiIqClient::connectNow ()
  {
    if (!running_ || !ws_ || gaveUp_ || outOfRange_) return;
    attempting_ = false;                            // i segnali dell'abort non contano
    connected_ = false;
    ws_->abort ();
    attempting_ = true;
    lastAttempt_ = connectStarted_ = nowMs ();
    quint32 const stamp = quint32 (QDateTime::currentSecsSinceEpoch ()) ^ (QRandomGenerator::global ()->generate () & 0xffff);
    ws_->open (streamUrl (opt_, tls_, stamp));
  }

  // tentativo non riuscito (mai aperto): alla prima apertura, se l'operatore non ha scritto ws:// o wss://, si prova
  // subito l'altro (il server puo' volere wss); poi al massimo un tentativo ogni 30 s, alternando ws e wss finche' una
  // connessione non riesce (revisione: prima ogni giro faceva ws e wss a pochi ms, due tentativi ogni 30 s)
  void KiwiIqClient::failure (QString const& line)
  {
    attempting_ = false;
    connected_ = false;
    if (!running_) return;
    bool const toggle = !opt_.schemeGiven && !everConnected_ && !hostMissing_;
    if (toggle && !tlsTried_)
      {
        tlsTried_ = true;
        tls_ = !tls_;
        log (QString {"%1, provo %2"}.arg (line, tls_ ? "wss" : "ws"));
        if (retry_) retry_->start (0);
        return;
      }
    if (toggle) tls_ = !tls_;
    ++failures_;
    if (failures_ == 1 || failures_ % 10 == 0)
      log (QString {"%1, tentativo %2, riprovo tra %3 s"}.arg (line).arg (failures_).arg (opt_.retryMs / 1000), true);
    scheduleReconnect ();
  }

  // connessione aperta e poi chiusa dal server
  void KiwiIqClient::closed ()
  {
    connected_ = false;
    configured_ = false;
    QString const reason = ws_ ? ws_->closeReason () : QString {};
    QString const extra = reason.isEmpty () ? QString {} : QString {" (%1)"}.arg (reason);
    bool timeLimit = false;
    if (outOfRange_)
      log ("KiwiSDR: connessione chiusa (radio fuori dalla gamma del ricevitore)");
    else if (gaveUp_)
      log ("KiwiSDR: connessione chiusa, nessun nuovo tentativo finche' non si cambia l'indirizzo", true);
    else if (refusal_ != Refusal::None)
      {
        ++failures_;
        if (failures_ == 1 || failures_ % 10 == 0)
          log (QString {"KiwiSDR: rifiutato dal server%1, tentativo %2, riprovo tra %3 s"}.arg (extra).arg (failures_).arg (opt_.retryMs / 1000), true);
      }
    else if (streaming_)
      {
        // revisione: «tempo scaduto» solo se la sessione e' durata quanto il limite annunciato (meno un minuto);
        // prima ogni chiusura (rete caduta, server riavviato) diventava «tempo massimo finito»
        timeLimit = limitMs_ > 0 && nowMs () - connectedAt_ >= limitMs_ - 60000;
        log (QString {"KiwiSDR: connessione chiusa dal server%1%2, riconnessione"}
             .arg (extra, timeLimit ? QString {", limite del server %1"}.arg (limitInfo_) : QString {})
             , true);
        if (timeLimit) notice (refusalText (Refusal::TimeLimit, limitInfo_));
      }
    else
      {
        ++failures_;
        if (failures_ == 1 || failures_ % 10 == 0)
          log (QString {"KiwiSDR: %1:%2 ha chiuso la connessione senza dati%3, tentativo %4, riprovo tra %5 s"}
               .arg (opt_.host).arg (opt_.port).arg (extra).arg (failures_).arg (opt_.retryMs / 1000), true);
      }
    streaming_ = false;
    // dopo il limite di tempo si aspettano i 30 s interi (una sessione lunga altrimenti riconnette subito)
    if (timeLimit && running_ && retry_ && !retry_->isActive ()) retry_->start (opt_.retryMs);
    scheduleReconnect ();
  }

  void KiwiIqClient::scheduleReconnect ()
  {
    connected_ = false;
    configured_ = false;
    if (!running_ || gaveUp_ || outOfRange_ || !retry_ || retry_->isActive ()) return;
    qint64 const wait = std::max<qint64> (0, opt_.retryMs - (nowMs () - lastAttempt_));
    retry_->start (int (wait));
  }

  void KiwiIqClient::sendText (QString const& t)
  {
    if (ws_ && ws_->state () == QAbstractSocket::ConnectedState) ws_->sendTextMessage (t);
  }

  void KiwiIqClient::onBinary (QByteArray const& m)
  {
    if (m.size () < 3) return;
    if (m.startsWith ("MSG")) onMsg (m.mid (3));
    else if (m.startsWith ("SND")) onSnd (m.mid (3), nowMs ());
  }

  void KiwiIqClient::onMsg (QByteArray const& body)
  {
    for (auto const& kv : parseMsg (body))
      {
        auto const& key = kv.first;
        auto const& value = kv.second;
        if (key == "audio_rate")
          sendText (QString {"SET AR OK in=%1 out=44100"}.arg (value.toInt ()));
        else if (key == "sample_rate")
          {
            bool ok = false;
            double const fs = value.toDouble (&ok);
            if (!ok || fs < 1000 || fs > 200000) continue;
            if (std::fabs (fs - rate_) > 1e-3)
              {
                rate_ = fs;
                if (onRate) onRate (rate_);         // prima dei campioni nuovi: i canali si rifanno
              }
            if (configured_) continue;
            sendText ("SET squelch=0 max=0");
            sendText ("SET genattn=0");
            sendText ("SET gen=0 mix=-1");
            configured_ = true;
            sendTune ();
            sendText (agcCommand (opt_));
            sendText (QString {"SET compression=%1"}.arg (opt_.audio && opt_.compression ? 1 : 0));
            sendText ("SET ident_user=NBMODES");
            if (failures_ == 0)
              log (QString {"KiwiSDR: flusso %1 %2 S/s, %3 %4 kHz, %5"}
                   .arg (opt_.audio ? QString {"audio USB"} : QString {"I/Q"}).arg (rate_, 0, 'f', 3)
                   .arg (opt_.audio ? QString {"portante"} : QString {"centro"})
                   .arg (center_ / 1000.0, 0, 'f', 3)
                   .arg (opt_.agc ? QString {"AGC acceso"} : QString {"guadagno fisso %1 dB"}.arg (opt_.gain)));
          }
        else if (key == "badp" && value != "0" && value != "1")
          log (QString {"KiwiSDR: badp=%1 dal server"}.arg (value), true);
        else if (key.contains ("timeout") || key.contains ("limit"))
          {
            // si dice solo se poi il server chiude dopo quel tempo (valore in minuti, come inactivity_timeout)
            limitInfo_ = value.isEmpty () ? key : key + '=' + value;
            bool num = false;
            double const minutes = value.toDouble (&num);
            limitMs_ = num && minutes > 0 ? qint64 (minutes * 60000.0) : 0;
          }
        else
          {
            auto const r = refusalOf (key, value);
            if (r == Refusal::None) continue;
            bool const fresh = r != refusal_;
            refusal_ = r;
            // revisione: l'indirizzo del rimando arriva codificato come in un URL
            QString const shown = r == Refusal::Redirect ? QUrl::fromPercentEncoding (value.toUtf8 ()) : value;
            if (fresh)
              {
                notice (refusalText (r, shown));
                log (QString {"KiwiSDR: %1"}.arg (refusalText (r, shown)), true);
              }
            if (r == Refusal::Redirect)
              {
                // l'indirizzo va cambiato dall'operatore: riprovare non serve, e non si segue un indirizzo mandato dal
                // server (solo indirizzi scritti dall'operatore)
                gaveUp_ = true;
                if (ws_) ws_->close ();
              }
            else if (r == Refusal::BadPassword && ws_)
              // badp=1 vuol dire anche «posti senza password tutti occupati» (kiwiclient): il server aspetta, si chiude
              // e si riprova fra 30 s come col server pieno
              ws_->close ();
          }
      }
  }

  void KiwiIqClient::onSnd (QByteArray const& body, qint64 arrivalMs)
  {
    if (!configured_ || outOfRange_) return;        // frame di prima del modo I/Q (formato diverso) o della banda vecchia
    SndFrame f;
    if (!parseSnd (body, !opt_.audio, &f, iq_, opt_.audio ? &adpcm_ : nullptr) || f.pairs <= 0) return;
    // voce 44b, modo audio: l'audio reale x diventa (2x, 0) centrato sulla portante; il canalizzatore tiene solo le
    // frequenze positive (la banda USB), quindi l'immagine negativa sparisce senza filtro e il 2 rende l'ampiezza giusta
    if (opt_.audio)
      for (int i = 0; i < f.pairs; ++i) iq_[size_t (i)] = {2.0f * iq_[size_t (i)].real (), 0.0f};
    if (haveSeq_ && f.seq != seq_ + 1)
      {
        quint32 const gap = f.seq - seq_ - 1;
        if (gap < 100000) lost_ += int (gap);
        // IC8TEM-Claude (16/12, voce 44b, revisione): in ADPCM lo stato continua da un frame all'altro: dopo un buco il
        // decodificatore resta fuori passo (continua spostata fino al taglio, guadagno sbagliato) per molto tempo. Si
        // riconnette (il KiwiSDR riparte da zero); al massimo un tentativo ogni 30 s, come sempre
        if (opt_.audio && (f.flags & FlagCompressed) && ws_)
          {
            log (QString {"KiwiSDR: %1 frame audio persi, decodifica ADPCM fuori passo: riconnessione"}.arg (gap), true);
            connected_ = configured_ = streaming_ = false;
            ws_->abort ();
            scheduleReconnect ();
            return;
          }
      }
    haveSeq_ = true;
    seq_ = f.seq;
    lastData_ = arrivalMs;
    if (!streaming_)
      {
        streaming_ = true;
        if (failures_ > 0) log (QString {"KiwiSDR: dati in arrivo dopo %1 tentativi non riusciti"}.arg (failures_));
        failures_ = 0;
        refusal_ = Refusal::None;
      }
    if (opt_.delayMs < 0 && !opt_.audio)            // voce 44b: in audio il KiwiSDR non manda l'ora GPS
      {
        qint64 l = 0;
        if (f.gps && gpsLatencyMs (arrivalMs, f.gpssec, f.gpsnsec, f.pairs, rate_, &l))
          {
            delays_.add (l);
            framesNoGps_ = 0;
          }
        else if (++framesNoGps_ == 200 && !latencyKnown_ && !warnedNoGps_)
          {
            warnedNoGps_ = true;
            notice (QObject::tr ("KiwiSDR: the receiver sends no GPS time, DT not corrected (write ritardo= in File or DLL)"));
            log ("KiwiSDR: nessuna ora GPS valida nei frame, DT non corretto (si puo' scrivere ritardo= a mano)", true);
          }
        if (delays_.count () >= 16 && (!latencyKnown_ || arrivalMs - latencyAt_ >= 10000))
          {
            qint64 const m = delays_.median ();
            if (!latencyKnown_ || std::llabs (m - latency_) >= 50)
              log (QString {"KiwiSDR: ritardo di rete %1 s (ora GPS del ricevitore)"}.arg (m / 1000.0, 0, 'f', 2));
            latency_ = m;
            latencyKnown_ = true;
            latencyAt_ = arrivalMs;
            if (m > WarnDelayMs && !warnedDelay_)
              {
                warnedDelay_ = true;
                notice (QObject::tr ("KiwiSDR: network delay %1 s is too much for FT8 (above 2 s)").arg (m / 1000.0, 0, 'f', 1));
              }
            else if (m < WarnDelayMs - 500)
              warnedDelay_ = false;
          }
      }
    if (onSamples) onSamples (iq_.data (), f.pairs);
  }

  void KiwiIqClient::sendTune ()
  {
    // center_ e' sempre in gamma (setCenterHz non accetta il resto)
    if (!configured_ || outOfRange_ || !(center_ > 0)) return;
    sendText (tuneCommand (center_, opt_.audio));
    sentCenter_ = center_;
  }

  void KiwiIqClient::tick ()
  {
    if (!running_ || !ws_) return;
    qint64 const now = nowMs ();
    if (attempting_ && now - connectStarted_ > ConnectTimeoutMs)
      {
        failure (QString {"KiwiSDR: connessione a %1:%2 scaduta dopo %3 s"}.arg (opt_.host).arg (opt_.port).arg (ConnectTimeoutMs / 1000));
        ws_->abort ();
      }
    else if (connected_ && now - lastData_ > StallMs)
      {
        connected_ = false;
        if (streaming_) log (QString {"KiwiSDR: nessun dato da %1 s, riconnessione"}.arg (StallMs / 1000), true);
        else
          {
            ++failures_;
            log (QString {"KiwiSDR: collegato ma nessun dato I/Q in %1 s"}.arg (StallMs / 1000), true);
          }
        streaming_ = false;
        ws_->abort ();
        scheduleReconnect ();
      }
    else if (connected_ && now - lastKeepalive_ >= KeepaliveMs)
      {
        lastKeepalive_ = now;
        sendText ("SET keepalive");
      }
  }
}
