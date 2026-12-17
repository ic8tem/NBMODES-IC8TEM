// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 44b S7): client SpyServer, vedi NbmSpyServer.hpp.
#include "Audio/NbmSpyServer.hpp"

#include <QDateTime>
#include <QIODevice>
#include <QObject>
#include <QRegularExpression>
#include <QTcpSocket>
#include <QTimer>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace nbm
{
  namespace spyserver
  {
    namespace
    {
      quint32 le32 (char const * p)
      {
        auto const * u = reinterpret_cast<unsigned char const *> (p);
        return quint32 (u[0]) | quint32 (u[1]) << 8 | quint32 (u[2]) << 16 | quint32 (u[3]) << 24;
      }

      void put32 (QByteArray& b, quint32 v)
      {
        b.append (char (v & 0xff));
        b.append (char (v >> 8 & 0xff));
        b.append (char (v >> 16 & 0xff));
        b.append (char (v >> 24 & 0xff));
      }

      qint64 nowMs () {return QDateTime::currentMSecsSinceEpoch ();}
    }

    QByteArray command (quint32 cmd, QByteArray const& body)
    {
      QByteArray b;
      b.reserve (8 + body.size ());
      put32 (b, cmd);
      put32 (b, quint32 (body.size ()));
      b += body;
      return b;
    }

    QByteArray hello (QByteArray const& clientName)
    {
      QByteArray body;
      put32 (body, ProtocolVersion);
      body += clientName;
      return command (CmdHello, body);
    }

    QByteArray setSetting (quint32 setting, quint32 value)
    {
      QByteArray body;
      put32 (body, setting);
      put32 (body, value);
      return command (CmdSetSetting, body);
    }

    Header parseHeader (char const * p)
    {
      Header h;
      h.protocol = le32 (p);
      h.type = le32 (p + 4) & 0xffff;       // i 16 bit alti sono bandiere del server
      h.stream = le32 (p + 8);
      h.sequence = le32 (p + 12);
      h.bodySize = le32 (p + 16);
      return h;
    }

    bool compatible (quint32 protocol) {return protocol >> 24 == ProtocolVersion >> 24;}

    bool parseDeviceInfo (QByteArray const& body, DeviceInfo * out)
    {
      if (body.size () < 40 || !out) return false;          // i server vecchi non hanno gli ultimi due campi
      auto const f = [&body] (int i) {return 4 * i + 4 <= body.size () ? le32 (body.constData () + 4 * i) : 0u;};
      DeviceInfo d;
      d.type = f (0);
      d.serial = f (1);
      d.maxRate = f (2);
      d.maxBandwidth = f (3);
      d.decimationStages = f (4);
      d.gainStages = f (5);
      d.maxGainIndex = f (6);
      d.minFrequency = f (7);
      d.maxFrequency = f (8);
      d.resolution = f (9);
      d.minDecimation = f (10);
      d.forcedFormat = f (11);
      *out = d;
      return true;
    }

    QString deviceName (quint32 type)
    {
      switch (type)
        {
        case 1: return "Airspy R2/Mini";
        case 2: return "Airspy HF+";
        case 3: return "RTL-SDR";
        default: return QString {"sconosciuto (%1)"}.arg (type);
        }
    }

    bool parseClientSync (QByteArray const& body, ClientSync * out)
    {
      if (body.size () < 28 || !out) return false;
      auto const f = [&body] (int i) {return le32 (body.constData () + 4 * i);};
      ClientSync s;
      s.canControl = f (0) != 0;
      s.gain = f (1);
      s.deviceCenter = f (2);
      s.iqCenter = f (3);
      s.fftCenter = f (4);
      s.minIqCenter = f (5);
      s.maxIqCenter = f (6);
      *out = s;
      return true;
    }

    double rateFor (DeviceInfo const& info, int stage)
    {
      if (stage < 0 || stage > 30) return 0;
      return double (info.maxRate) / double (1u << stage);
    }

    bool rateAcceptable (double fs)
    {
      return fs >= 2000 - 0.5 && fs <= 20e6 + 0.5;
    }

    qint64 readBufferBytes (double fs, quint32 format)
    {
      int const perPair = format == FormatUint8 ? 2 : format == FormatInt24 ? 6 : format == FormatFloat ? 8 : 4;
      double const bytes = std::max (0.0, fs) * perPair / 4;     // circa 250 ms
      return std::min<qint64> (8 << 20, std::max<qint64> (65536, qint64 (std::min (bytes, 1e9))));
    }

    int pickDecimation (DeviceInfo const& info, double wanted)
    {
      if (info.maxRate == 0) return -1;
      int const first = int (std::min<quint32> (info.minDecimation, 30));
      // DecimationStageCount = numero di stadi: si usano 0 .. count-1 (con count 0 solo il primo)
      int const last = std::max (first, int (std::min<quint32> (info.decimationStages, 31)) - 1);
      for (int s = last; s >= first; --s)
        if (rateFor (info, s) >= wanted - 0.5) return s;
      return first;                           // voluto oltre il massimo: il campionamento piu' alto
    }

    quint32 clampCenter (double hz, ClientSync const& sync, DeviceInfo const& info)
    {
      if (!(hz > 0)) return 0;
      double c = std::min (hz, 4294967295.0);
      quint32 const lo = sync.canControl ? info.minFrequency : sync.minIqCenter;
      quint32 const hi = sync.canControl ? info.maxFrequency : sync.maxIqCenter;
      if (lo > 0 && c < lo) c = lo;
      if (hi > 0 && c > hi) c = hi;
      return quint32 (std::llround (c));
    }

    int toIq (quint32 type, QByteArray const& body, std::vector<std::complex<float>>& out)
    {
      auto const * u = reinterpret_cast<unsigned char const *> (body.constData ());
      int pairs = 0;
      switch (type)
        {
        case MsgUint8Iq:
          pairs = body.size () / 2;
          break;
        case MsgInt16Iq:
          pairs = body.size () / 4;
          break;
        case MsgInt24Iq:
          pairs = body.size () / 6;
          break;
        case MsgFloatIq:
          pairs = body.size () / 8;
          break;
        default:
          return 0;
        }
      if (out.size () < size_t (pairs)) out.resize (size_t (pairs));
      switch (type)
        {
        case MsgUint8Iq:
          for (int i = 0; i < pairs; ++i)
            out[size_t (i)] = {(float (u[2 * i]) - 128.f) / 128.f, (float (u[2 * i + 1]) - 128.f) / 128.f};
          break;
        case MsgInt16Iq:
          for (int i = 0; i < pairs; ++i)
            {
              auto const s = [u] (int k) {return float (qint16 (quint16 (u[k]) | quint16 (u[k + 1]) << 8));};
              out[size_t (i)] = {s (4 * i) / 32768.f, s (4 * i + 2) / 32768.f};
            }
          break;
        case MsgInt24Iq:
          for (int i = 0; i < pairs; ++i)
            {
              auto const s = [u] (int k) {
                  qint32 v = qint32 (quint32 (u[k]) | quint32 (u[k + 1]) << 8 | quint32 (u[k + 2]) << 16);
                  if (v & 0x800000) v -= 0x1000000;
                  return float (v);
                };
              out[size_t (i)] = {s (6 * i) / 8388608.f, s (6 * i + 3) / 8388608.f};
            }
          break;
        case MsgFloatIq:
          for (int i = 0; i < pairs; ++i)
            {
              float re, im;
              std::memcpy (&re, u + 8 * i, 4);
              std::memcpy (&im, u + 8 * i + 4, 4);
              // IC8TEM-Claude (17/12, voce 460, verifica 451 R1-3): NaN/Inf da un server guasto lasciavano il
              // fondo dello SmartBlanker a NaN (blanker spento senza dirlo fino al riavvio della sorgente)
              if (!std::isfinite (re)) re = 0.f;
              if (!std::isfinite (im)) im = 0.f;
              out[size_t (i)] = {re, im};
            }
          break;
        default:
          break;
        }
      return pairs;
    }

    Options parseDevice (QString const& text)
    {
      Options o;
      auto t = text.trimmed ();
      for (auto const& prefix : {QStringLiteral ("sdr://"), QStringLiteral ("spyserver://"), QStringLiteral ("tcp://")})
        if (t.startsWith (prefix, Qt::CaseInsensitive)) t = t.mid (prefix.size ());
      if (t.endsWith ('/')) t.chop (1);
      if (t.isEmpty ()) return o;
      // percorso rimasto da un'altra sorgente (file WAV, DLL): si usa l'indirizzo predefinito
      if (t.contains ('\\') || t.contains ('/') || t.endsWith (".dll", Qt::CaseInsensitive)
          || t.endsWith (".wav", Qt::CaseInsensitive))
        {
          o.ignoredPath = true;
          return o;
        }
      auto fail = [&o] (QString const& token) {
          o.ok = false;
          o.error = QObject::tr ("SpyServer: cannot read «%1» (example: 192.168.1.20:5555 rate=48000 gain=10 fmt=int16)").arg (token);
          return o;
        };
      bool haveAddress = false;
      for (auto const& token : t.split (QRegularExpression {"[\\s,;&?]+"}, Qt::SkipEmptyParts))
        {
          int const eq = token.indexOf ('=');
          if (eq >= 0)
            {
              auto const key = token.left (eq).toLower ();
              auto val = token.mid (eq + 1).toLower ();
              bool ok = false;
              if (key == "rate")
                {
                  double mult = 1;
                  if (val.endsWith ('k')) {mult = 1e3; val.chop (1);}
                  else if (val.endsWith ('m')) {mult = 1e6; val.chop (1);}
                  double const r = val.toDouble (&ok) * mult;
                  if (!ok || r < 2000 || r > 20e6) return fail (token);
                  o.rate = r;
                }
              else if (key == "gain")
                {
                  if (val == "auto" || val == "server") {o.gain = -1; continue;}
                  int const g = val.toInt (&ok);
                  if (!ok || g < 0 || g > 100) return fail (token);
                  o.gain = g;
                }
              else if (key == "dgain")
                {
                  if (val == "auto" || val == "server") {o.digitalGain = -1; continue;}
                  int const g = val.toInt (&ok);
                  if (!ok || g < 0 || g > 100) return fail (token);
                  o.digitalGain = g;
                }
              else if (key == "fmt" || key == "format")
                {
                  if (val == "uint8" || val == "u8" || val == "8") o.format = FormatUint8;
                  else if (val == "int16" || val == "s16" || val == "16") o.format = FormatInt16;
                  else if (val == "int24" || val == "s24" || val == "24") o.format = FormatInt24;
                  else if (val == "float" || val == "f32" || val == "32") o.format = FormatFloat;
                  else return fail (token);
                }
              else
                return fail (token);
              continue;
            }
          if (haveAddress) return fail (token);
          haveAddress = true;
          QString host = token, port;
          if (token.startsWith ('['))                  // [::1]:5555
            {
              int const close = token.indexOf (']');
              if (close < 0) return fail (token);
              host = token.mid (1, close - 1);
              if (close + 1 < token.size ())
                {
                  if (token[close + 1] != ':') return fail (token);
                  port = token.mid (close + 2);
                }
            }
          else if (token.count (':') == 1)
            {
              int const c = token.indexOf (':');
              host = token.left (c);
              port = token.mid (c + 1);
            }
          if (host.isEmpty ()) return fail (token);
          o.host = host;
          if (!port.isNull ())
            {
              bool ok = false;
              uint const p = port.toUInt (&ok);
              if (!ok || p < 1 || p > 65535) return fail (token);
              o.port = quint16 (p);
            }
        }
      return o;
    }

    QString sourceLabel (QString const& deviceText)
    {
      auto const name = QObject::tr ("SpyServer (Airspy, network)");
      auto const o = parseDevice (deviceText);
      if (!o.ok) return name;
      auto const host = o.host.contains (':') ? '[' + o.host + ']' : o.host;
      return QString {"%1 %2:%3"}.arg (name, host).arg (o.port);
    }

    bool MessageReader::read (QIODevice& dev, std::function<void (Header const&, QByteArray const&)> const& sink)
    {
      for (;;)
        {
          if (!haveHeader_)
            {
              if (dev.bytesAvailable () < HeaderSize) return true;
              char h[HeaderSize];
              if (dev.read (h, HeaderSize) != HeaderSize) return false;
              header_ = parseHeader (h);
              if (!compatible (header_.protocol) || header_.bodySize > MaxBodySize) return false;
              haveHeader_ = true;
              body_.resize (0);
              body_.reserve (int (header_.bodySize));
            }
          int const missing = int (header_.bodySize) - body_.size ();
          if (missing > 0)
            {
              qint64 const avail = dev.bytesAvailable ();
              if (avail <= 0) return true;
              int const old = body_.size ();
              int const want = int (std::min<qint64> (avail, missing));
              body_.resize (old + want);
              qint64 const n = dev.read (body_.data () + old, want);
              body_.resize (old + int (std::max<qint64> (n, 0)));
              if (body_.size () < int (header_.bodySize)) return true;
            }
          haveHeader_ = false;
          if (sink) sink (header_, body_);
        }
    }
  }

  using namespace spyserver;

  SpyServerClient::~SpyServerClient ()
  {
    stop ();
  }

  void SpyServerClient::start (Options const& options, double centerHz)
  {
    stop ();
    opt_ = options;
    rate_ = options.rate;
    wantedCenter_ = center_ = centerHz;
    running_ = true;
    connected_ = haveInfo_ = configured_ = streaming_ = false;
    warnedNoControl_ = warnedClamp_ = false;
    failures_ = 0;
    retryMs_ = 1000;
    ctx_ = new QObject;
    socket_ = new QTcpSocket {ctx_};
    QObject::connect (socket_, &QTcpSocket::connected, ctx_, [this] {
        connected_ = true;
        ++connects_;
        haveInfo_ = haveSync_ = configured_ = streaming_ = false;
        sync_ = ClientSync {};
        reader_.reset ();
        lastData_ = nowMs ();
        if (failures_ == 0) log (QString {"SpyServer: connesso a %1:%2"}.arg (opt_.host).arg (opt_.port));
        send (hello ("NBMODES-IC8TEM"));
      });
    QObject::connect (socket_, &QTcpSocket::readyRead, ctx_, [this] {readData ();});
    QObject::connect (socket_, &QTcpSocket::disconnected, ctx_, [this] {
        if (!connected_) return;
        connected_ = false;
        if (streaming_) log ("SpyServer: connessione chiusa dal server, riconnessione", true);
        else failure (QString {"SpyServer: %1:%2 ha chiuso la connessione senza dati (server pieno o riservato?)"}
                      .arg (opt_.host).arg (opt_.port));
        scheduleReconnect ();
      });
    QObject::connect (socket_, &QTcpSocket::errorOccurred, ctx_, [this] (QAbstractSocket::SocketError) {
        if (connected_ || !running_) return;        // connessione gia' aperta: ci pensa disconnected
        failure (QString {"SpyServer: %1:%2 non risponde (%3)"}.arg (opt_.host).arg (opt_.port).arg (socket_->errorString ()));
        scheduleReconnect ();
      });
    retry_ = new QTimer {ctx_};
    retry_->setSingleShot (true);
    QObject::connect (retry_, &QTimer::timeout, ctx_, [this] {connectNow ();});
    watch_ = new QTimer {ctx_};
    watch_->setInterval (1000);
    QObject::connect (watch_, &QTimer::timeout, ctx_, [this] {tick ();});
    watch_->start ();
    connectNow ();
  }

  void SpyServerClient::stop ()
  {
    if (!ctx_) return;
    running_ = false;
    connected_ = false;
    if (socket_) socket_->abort ();
    socket_ = nullptr;
    retry_ = nullptr;
    watch_ = nullptr;
    delete ctx_;                                    // figli compresi; le chiamate in coda verso ctx_ cadono
    ctx_ = nullptr;
  }

  void SpyServerClient::setCenterHz (double hz)
  {
    wantedCenter_ = hz;
    if (configured_ && connected_) sendCenter ();
    else center_ = hz;
  }

  void SpyServerClient::connectNow ()
  {
    if (!running_ || !socket_) return;
    socket_->abort ();
    connectStarted_ = nowMs ();
    socket_->connectToHost (opt_.host, opt_.port);
  }

  void SpyServerClient::failure (QString const& line)
  {
    ++failures_;
    if (failures_ == 1 || failures_ % 10 == 0)
      log (QString {"%1, tentativo %2, riprovo tra %3 s"}.arg (line).arg (failures_).arg (retryMs_ / 1000), true);
  }

  void SpyServerClient::scheduleReconnect ()
  {
    connected_ = false;
    configured_ = false;
    if (!running_ || !retry_ || retry_->isActive ()) return;
    retry_->start (retryMs_);
    retryMs_ = std::min (retryMs_ * 2, RetryMaxMs);
  }

  void SpyServerClient::send (QByteArray const& b)
  {
    if (socket_ && socket_->state () == QAbstractSocket::ConnectedState) socket_->write (b);
  }

  void SpyServerClient::readData ()
  {
    if (!socket_) return;
    bool const ok = reader_.read (*socket_, [this] (Header const& h, QByteArray const& body) {onMessage (h, body);});
    if (!ok && socket_)
      {
        // intestazione senza senso: non e' un SpyServer (o versione 3 e oltre), si riprova piu' tardi
        connected_ = false;
        failure (QString {"SpyServer: %1:%2 non parla il protocollo SpyServer 2"}.arg (opt_.host).arg (opt_.port));
        socket_->abort ();
        scheduleReconnect ();
      }
  }

  void SpyServerClient::onMessage (Header const& h, QByteArray const& body)
  {
    switch (h.type)
      {
      case MsgDeviceInfo:
        if (parseDeviceInfo (body, &info_))
          {
            haveInfo_ = true;
            // revisione: un server che manda CLIENT_SYNC prima di DEVICE_INFO non resta mai senza configurazione
            if (haveSync_ && !configured_) configure ();
            if (failures_ == 0)
              log (QString {"SpyServer: %1 (serie %2), fino a %3 S/s, %4-%5 Hz"}.arg (deviceName (info_.type))
                   .arg (info_.serial, 8, 16, QChar {'0'}).arg (info_.maxRate).arg (info_.minFrequency).arg (info_.maxFrequency));
          }
        return;
      case MsgClientSync:
        {
          ClientSync s;
          if (!parseClientSync (body, &s)) return;
          bool const rangeChanged = s.minIqCenter != sync_.minIqCenter || s.maxIqCenter != sync_.maxIqCenter
            || s.canControl != sync_.canControl;
          sync_ = s;
          haveSync_ = true;
          if (!s.canControl && !warnedNoControl_)
            {
              warnedNoControl_ = true;
              log (QString {"SpyServer: il server non lascia comandare il ricevitore: si riceve solo fra %1 e %2 Hz"}
                   .arg (s.minIqCenter).arg (s.maxIqCenter), true);
            }
          if (!configured_ && haveInfo_) configure ();
          else if (configured_ && rangeChanged) sendCenter ();   // un altro client ha spostato il ricevitore
          return;
        }
      case MsgUint8Iq:
      case MsgInt16Iq:
      case MsgInt24Iq:
      case MsgFloatIq:
        {
          if (!configured_) return;
          int const n = toIq (h.type, body, iq_);
          if (n <= 0) return;
          lastData_ = nowMs ();
          if (!streaming_)
            {
              streaming_ = true;
              if (failures_ > 0) log (QString {"SpyServer: dati in arrivo dopo %1 tentativi non riusciti"}.arg (failures_));
              failures_ = 0;
              retryMs_ = 1000;
            }
          if (onSamples) onSamples (iq_.data (), n);
          return;
        }
      default:
        return;
      }
  }

  void SpyServerClient::configure ()
  {
    int const stage = pickDecimation (info_, opt_.rate);
    if (stage < 0)
      {
        connected_ = false;                         // abort () sotto non deve contare due volte
        failure ("SpyServer: il server non dichiara il campionamento");
        if (socket_) socket_->abort ();
        scheduleReconnect ();
        return;
      }
    double const fs = rateFor (info_, stage);
    if (!rateAcceptable (fs))
      {
        // IC8TEM-Claude (17/12, voce 460, verifica 451 R1-2): come per lo stadio mancante, niente canali giganti
        connected_ = false;
        failure (QString {"SpyServer: campionamento del server fuori dai limiti (%1 S/s, ammessi 2000-20000000)"}
                 .arg (fs, 0, 'f', 0));
        if (socket_) socket_->abort ();
        scheduleReconnect ();
        return;
      }
    if (std::fabs (fs - opt_.rate) > 0.5)
      log (QString {"SpyServer: %1 S/s non disponibili, uso %2 S/s"}.arg (qint64 (opt_.rate)).arg (fs, 0, 'f', fs == std::floor (fs) ? 0 : 1));
    if (fs > 3.0e6) log ("SpyServer: campionamento alto, CPU alta sui PC vecchi (meglio rate=48000)", true);
    if (fs != rate_)
      {
        rate_ = fs;
        if (onRate) onRate (rate_);                 // prima dei campioni nuovi: i canali si rifanno
      }
    quint32 const format = info_.forcedFormat ? info_.forcedFormat : opt_.format;
    // al massimo circa 250 ms di dati nel buffer di Qt, mai oltre 8 MB (revisione: 80 MB a 10 MS/s proprio sul PC
    // vecchio che non tiene il passo; voce 460: prima 1 s in float, una raffica bloccava il thread audio/TX)
    socket_->setReadBufferSize (readBufferBytes (fs, format));
    send (setSetting (StreamingMode, StreamTypeIq));
    send (setSetting (IqFormat, format));
    send (setSetting (IqDecimation, quint32 (stage)));
    if (opt_.gain >= 0)
      {
        if (sync_.canControl) send (setSetting (Gain, quint32 (std::min<int> (opt_.gain, int (info_.maxGainIndex)))));
        else log ("SpyServer: gain= ignorato, il server non lo permette", true);
      }
    if (opt_.digitalGain >= 0) send (setSetting (IqDigitalGain, quint32 (opt_.digitalGain)));
    configured_ = true;
    sendCenter ();
    send (setSetting (StreamingEnabled, 1));
    if (failures_ == 0)
      log (QString {"SpyServer: flusso I/Q %1 S/s, decimazione %2, formato %3, centro %4 Hz"}
           .arg (fs, 0, 'f', 0).arg (1u << stage)
           .arg (format == FormatUint8 ? "uint8" : format == FormatInt24 ? "int24" : format == FormatFloat ? "float" : "int16")
           .arg (qint64 (center_)));
  }

  void SpyServerClient::sendCenter ()
  {
    quint32 const c = clampCenter (wantedCenter_, sync_, info_);
    if (c == 0) return;                             // sintonia della radio non ancora nota
    if (std::fabs (double (c) - wantedCenter_) > 1 && !warnedClamp_)
      {
        warnedClamp_ = true;
        log (QString {"SpyServer: %1 Hz fuori dai limiti del server, centro a %2 Hz"}.arg (qint64 (wantedCenter_)).arg (c), true);
      }
    send (setSetting (IqFrequency, c));
    if (double (c) != center_)
      {
        center_ = c;
        // in coda: chi chiama setCenterHz (la sorgente) puo' tenere il suo mutex
        // revisione: si manda il centro di quel momento, non quello messo in coda (cambi ravvicinati)
        if (onCenter && ctx_) QMetaObject::invokeMethod (ctx_, [this] {if (onCenter) onCenter (center_);}, Qt::QueuedConnection);
      }
  }

  void SpyServerClient::tick ()
  {
    if (!running_ || !socket_) return;
    qint64 const now = nowMs ();
    auto const state = socket_->state ();
    if ((state == QAbstractSocket::HostLookupState || state == QAbstractSocket::ConnectingState)
        && now - connectStarted_ > ConnectTimeoutMs)
      {
        failure (QString {"SpyServer: connessione a %1:%2 scaduta dopo 5 s"}.arg (opt_.host).arg (opt_.port));
        socket_->abort ();
        scheduleReconnect ();
      }
    else if (connected_ && now - lastData_ > StallMs)
      {
        connected_ = false;
        if (streaming_) log ("SpyServer: nessun dato da 10 s, riconnessione", true);
        else failure ("SpyServer: collegato ma nessun dato in 10 s");
        socket_->abort ();
        scheduleReconnect ();
      }
  }
}
