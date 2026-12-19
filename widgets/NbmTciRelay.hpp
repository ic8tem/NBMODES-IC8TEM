// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (19/12, voce 525, IC8TEM: «il server tci per altre applicazioni deve avere la porta modificabile. e poi
// deve transitare sia audio sia comandi cat»): parte pura del server TCI per gli altri programmi (R7).
//   - porta: controllo della porta scelta in Impostazioni (fuori intervallo, uguale alla radio TCI o al server
//     rigctld, gia' occupata);
//   - audio RX: l'audio che NBMODES riceve (12000 Hz, 16 bit, dalla scheda audio o dal TCI della radio) va ai programmi
//     collegati nel formato che chiedono (audio_samplerate, audio_stream_sample_type, audio_stream_channels,
//     audio_stream_samples), in pacchetti binari RX_AUDIO del protocollo TCI 1.9.
// Senza Qt Network: si prova da sola (test_nbm_tci_relay).
#ifndef NBM_TCI_RELAY_HPP
#define NBM_TCI_RELAY_HPP

#include <QByteArray>
#include <QRegularExpression>
#include <QSettings>
#include <QString>
#include <QUrl>
#include <QtEndian>
#include <QtGlobal>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace nbm
{
  namespace tcirelay
  {
    // 40001 (ExpertSDR) e 50001 (Thetis) sono quelle dei server TCI delle radio
    constexpr int kDefaultPort = 41001;
    constexpr int kMinPort = 1024;
    constexpr int kMaxPort = 65535;

    enum class PortIssue {None, OutOfRange, SameAsRadio, SameAsRigctld, Busy};

    // radioTciPort: porta del server TCI della radio se e' su questo computer (0 = radio non TCI o su un altro PC);
    // rigctldPort: porta del server rigctld di NBMODES; busy: la porta non si apre (va provata solo se e' cambiata,
    // altrimenti e' il nostro server acceso a tenerla)
    inline PortIssue portIssue (int port, int radioTciPort, int rigctldPort, bool busy)
    {
      if (port < kMinPort || port > kMaxPort) return PortIssue::OutOfRange;
      if (radioTciPort > 0 && port == radioTciPort) return PortIssue::SameAsRadio;
      if (rigctldPort > 0 && port == rigctldPort) return PortIssue::SameAsRigctld;
      if (busy) return PortIssue::Busy;
      return PortIssue::None;
    }

    // porta della radio TCI locale dalla chiave di nbm::rigshare::key («tci-localhost-40001-rx1»); 0 se non c'e'
    inline int localRadioTciPort (QString const& rigShareKey)
    {
      static QRegularExpression const re {QStringLiteral ("^tci-localhost-(\\d+)-rx\\d+$")};
      auto const m = re.match (rigShareKey);
      return m.hasMatch () ? m.captured (1).toInt () : 0;
    }

    // ------------------------------------------------------------------ audio
    constexpr quint32 kSourceRate = 12000;    // l'audio di NBMODES dopo la decimazione (RX_SAMPLE_RATE)
    constexpr quint32 kHeaderSize = 64;       // 16 parole a 32 bit, come TciStream::Header
    constexpr quint32 kMaxScalars = 8192;     // come TciStream::MaxFloatSamples
    constexpr quint32 kRxAudioType = 1;       // TciStream::RxAudioStream
    // un programma che non legge: oltre questa coda d'invio i suoi pacchetti audio si saltano (a 48000 Hz, float32,
    // stereo sono circa 5 s), cosi' la memoria di NBMODES non cresce senza fine sui PC vecchi
    constexpr qint64 kMaxQueuedBytes = 2 * 1024 * 1024;
    constexpr qint64 kResumeQueuedBytes = 1024 * 1024;   // si riprende sotto 1 MB (revisione: niente righe a raffica)

    enum SampleType : quint32 {Int16 = 0, Int24 = 1, Int32 = 2, Float32 = 3};

    struct AudioFormat
    {
      quint32 rate {48000};
      quint32 type {Float32};
      quint32 channels {2};
      quint32 frames {2048};   // campioni per canale in un pacchetto (audio_stream_samples)
    };

    // revisione: niente 8000 Hz, senza un filtro la discesa da 12000 ripiegherebbe 4-6 kHz in 2-4 kHz
    inline bool validRate (quint32 r) {return r == 12000 || r == 24000 || r == 48000;}

    inline bool parseSampleType (QString const& s, quint32 * type)
    {
      auto const t = s.trimmed ().toLower ();
      quint32 v;
      if (t == QLatin1String ("int16")) v = Int16;
      else if (t == QLatin1String ("int24")) v = Int24;
      else if (t == QLatin1String ("int32")) v = Int32;
      else if (t == QLatin1String ("float32")) v = Float32;
      else return false;
      if (type) *type = v;
      return true;
    }

    inline QString sampleTypeName (quint32 t)
    {
      switch (t)
        {
        case Int16: return QStringLiteral ("int16");
        case Int24: return QStringLiteral ("int24");
        case Int32: return QStringLiteral ("int32");
        default: return QStringLiteral ("float32");
        }
    }

    inline quint32 bytesPerSample (quint32 t) {return t == Int16 ? 2u : t == Int24 ? 3u : 4u;}

    // campioni per canale in un pacchetto: almeno 1 e mai oltre il tetto del protocollo (8192 valori)
    inline quint32 clampFrames (quint32 frames, quint32 channels)
    {
      quint32 const ch = channels == 1 ? 1u : 2u;
      return qBound (1u, frames, kMaxScalars / ch);
    }

    // pacchetto RX_AUDIO: intestazione di 64 byte (little endian) e i campioni mono ripetuti su ogni canale
    inline QByteArray rxAudioFrame (quint32 receiver, AudioFormat const& f, float const * mono, quint32 frames)
    {
      quint32 const ch = f.channels == 1 ? 1u : 2u;
      quint32 const scalars = frames * ch;
      quint32 const bps = bytesPerSample (f.type);
      QByteArray out (int (kHeaderSize + scalars * bps), '\0');
      auto * p = reinterpret_cast<uchar *> (out.data ());
      quint32 const head[8] = {receiver, f.rate, f.type, 0u /*codec*/, 0u /*crc*/, scalars, kRxAudioType, ch};
      for (int i = 0; i < 8; ++i) qToLittleEndian<quint32> (head[i], p + 4 * i);
      uchar * d = p + kHeaderSize;
      for (quint32 i = 0; i < frames; ++i)
        {
          float const v = qBound (-1.f, mono[i], 1.f);
          for (quint32 c = 0; c < ch; ++c)
            {
              switch (f.type)
                {
                case Int16: qToLittleEndian<qint16> (qint16 (std::lround (v * 32767.f)), d); break;
                case Int24:
                  {
                    qint32 const s = qint32 (std::lround (double (v) * 8388607.));
                    d[0] = uchar (s & 0xff); d[1] = uchar ((s >> 8) & 0xff); d[2] = uchar ((s >> 16) & 0xff);
                    break;
                  }
                case Int32: qToLittleEndian<qint32> (qint32 (std::llround (double (v) * 2147483647.)), d); break;
                default:
                  {
                    quint32 u;
                    std::memcpy (&u, &v, 4);
                    qToLittleEndian<quint32> (u, d);
                  }
                }
              d += bps;
            }
        }
      return out;
    }

    // da 12000 Hz alla frequenza del programma collegato, interpolazione lineare continua fra un blocco e l'altro
    // (a 12000 i campioni passano uguali). L'audio di NBMODES arriva gia' filtrato sotto i 6 kHz dalla decimazione.
    class Resampler
    {
    public:
      void setRate (quint32 rate)
      {
        if (rate != rate_ && validRate (rate)) {rate_ = rate; reset ();}
      }
      quint32 rate () const {return rate_;}
      void reset () {have_ = false; t_ = 0.;}

      void feed (qint16 const * in, int n, std::vector<float> & out)
      {
        if (n <= 0) return;
        double const step = double (kSourceRate) / double (rate_);
        if (!have_) {have_ = true; t_ = 0.; prev_ = in[0] / 32768.f;}
        // t_ in [-1, 0): fra l'ultimo campione del blocco prima (prev_) e il primo di questo
        while (t_ <= double (n - 1) + 1e-9)
          {
            int const i = int (std::floor (t_));
            double const frac = t_ - i;
            float const a = i < 0 ? prev_ : in[i] / 32768.f;
            float const b = i + 1 < n ? in[i + 1] / 32768.f : a;
            out.push_back (float (a + frac * (b - a)));
            t_ += step;
          }
        t_ -= n;
        prev_ = in[n - 1] / 32768.f;
      }

    private:
      quint32 rate_ {48000};
      bool have_ {false};
      double t_ {0.};
      float prev_ {0.f};
    };

    // dei blocchi ReceiveAudio (periodo, inizio, campioni) si manda solo la parte non ancora mandata: con lo stesso
    // periodo un blocco che ricomincia prima della fine dell'ultimo si taglia; un periodo nuovo riparte da capo.
    // Ritorna da quale campione del blocco partire (size = niente di nuovo).
    struct BlockCursor
    {
      quint64 epoch {0};
      int end {-1};

      int freshFrom (quint64 blockEpoch, int start, int size)
      {
        if (size <= 0) return 0;
        int skip = 0;
        if (blockEpoch == epoch && end >= 0)
          {
            if (start < end) skip = std::min (size, end - start);
            end = std::max (end, start + size);
          }
        else
          {
            epoch = blockEpoch;
            end = start + size;
          }
        return skip;
      }
    };

    // ------------------------------------------------------------------ parametri
    // IC8TEM-Claude (19/12, voce 525 seguito, IC8TEM: «il server tci, utile per far passare audio e cat ad altri
    // software, che si crea nel menù, deve avere i parametri cambiabili»): i parametri del server, gli stessi in
    // Strumenti › Server per gli altri programmi › Parametri del server TCI… e in Impostazioni › Segnalazione (chiavi
    // nella radice dell'.ini, come NBM/TciServer e NBM/RigctldPort)
    struct ServerParams
    {
      int port {kDefaultPort};
      bool lan {false};        // false = solo questo PC (127.0.0.1); true = anche la rete locale (0.0.0.0)
      bool audio {true};       // l'audio RX ai programmi che lo chiedono
      bool catWrite {true};    // true = la frequenza si cambia anche da fuori; false = CAT in sola lettura
      AudioFormat format;      // formato di serie dell'audio (finche' il programma non ne chiede un altro)
    };

    inline bool operator== (ServerParams const& a, ServerParams const& b)
    {
      return a.port == b.port && a.lan == b.lan && a.audio == b.audio && a.catWrite == b.catWrite
        && a.format.rate == b.format.rate && a.format.type == b.format.type && a.format.channels == b.format.channels;
    }
    inline bool operator!= (ServerParams const& a, ServerParams const& b) {return !(a == b);}

    inline ServerParams loadParams (QSettings const& s)
    {
      ServerParams p;
      p.port = qBound (kMinPort, s.value (QStringLiteral ("NBM/TciServerPort"), kDefaultPort).toInt (), kMaxPort);
      p.lan = s.value (QStringLiteral ("NBM/TciServerLan"), false).toBool ();
      p.audio = s.value (QStringLiteral ("NBM/TciServerAudio"), true).toBool ();
      p.catWrite = s.value (QStringLiteral ("NBM/TciServerCatWrite"), true).toBool ();
      auto const rate = s.value (QStringLiteral ("NBM/TciServerAudioRate"), 48000u).toUInt ();
      p.format.rate = validRate (rate) ? rate : 48000u;
      quint32 type = Float32;
      p.format.type = parseSampleType (s.value (QStringLiteral ("NBM/TciServerAudioType"), QStringLiteral ("float32")).toString (), &type)
        ? type : quint32 (Float32);
      p.format.channels = s.value (QStringLiteral ("NBM/TciServerAudioChannels"), 2u).toUInt () == 1u ? 1u : 2u;
      p.format.frames = clampFrames (p.format.frames, p.format.channels);
      return p;
    }

    inline void saveParams (QSettings & s, ServerParams const& p)
    {
      s.setValue (QStringLiteral ("NBM/TciServerPort"), p.port);
      s.setValue (QStringLiteral ("NBM/TciServerLan"), p.lan);
      s.setValue (QStringLiteral ("NBM/TciServerAudio"), p.audio);
      s.setValue (QStringLiteral ("NBM/TciServerCatWrite"), p.catWrite);
      s.setValue (QStringLiteral ("NBM/TciServerAudioRate"), p.format.rate);
      s.setValue (QStringLiteral ("NBM/TciServerAudioType"), sampleTypeName (p.format.type));
      s.setValue (QStringLiteral ("NBM/TciServerAudioChannels"), p.format.channels);
    }

    // cosa serve quando i parametri cambiano a server acceso: porta, indirizzo o formato di serie (detto nel saluto)
    // -> il server riparte (i programmi si ricollegano e ricevono il saluto nuovo); audio si/no e CAT -> subito, senza
    // scollegare nessuno
    enum class ParamChange {None, Live, Restart};
    inline ParamChange paramChange (ServerParams const& before, ServerParams const& after)
    {
      if (before.port != after.port || before.lan != after.lan || before.format.rate != after.format.rate
          || before.format.type != after.format.type || before.format.channels != after.format.channels)
        return ParamChange::Restart;
      if (before.audio != after.audio || before.catWrite != after.catWrite) return ParamChange::Live;
      return ParamChange::None;
    }

    // con il server sulla rete locale entrano solo i PC della rete locale (10/8, 172.16/12, 192.168/16, 169.254/16)
    // e questo PC (127/8): un indirizzo pubblico (porta aperta sul router per sbaglio) resta fuori
    inline bool lanPeerAllowed (quint32 ipv4)
    {
      auto const in = [ipv4] (quint32 net, int bits) {return (ipv4 >> (32 - bits)) == (net >> (32 - bits));};
      return in (0x7f000000u, 8) || in (0x0a000000u, 8) || in (0xac100000u, 12) || in (0xc0a80000u, 16)
        || in (0xa9fe0000u, 16);
    }

    // revisione (voce 525 seguito): una pagina web aperta nel browser puo' aprire un WebSocket verso 127.0.0.1 e il
    // browser manda la sua origine (Origin). I programmi TCI veri non la mandano, o mandano quella del server. Si
    // accetta solo: nessuna origine, origine di questo PC (localhost, 127.x, ::1) e, con la rete locale, di un
    // indirizzo privato scritto in cifre. «null» (file locali, iframe chiusi) e i nomi di siti restano fuori.
    inline bool originAllowed (QString const& origin, bool lan)
    {
      auto const o = origin.trimmed ();
      if (o.isEmpty ()) return true;
      QUrl const url {o};
      auto const host = url.host ().toLower ();
      if (!url.isValid () || host.isEmpty ()) return false;
      if (host == QLatin1String ("localhost") || host == QLatin1String ("::1")) return true;
      static QRegularExpression const v4 {QStringLiteral ("^(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})\\.(\\d{1,3})$")};
      auto const m = v4.match (host);
      if (!m.hasMatch ()) return false;
      quint32 ip = 0;
      for (int i = 1; i <= 4; ++i)
        {
          int const b = m.captured (i).toInt ();
          if (b > 255) return false;
          ip = (ip << 8) | quint32 (b);
        }
      if ((ip >> 24) == 127u) return true;
      return lan && lanPeerAllowed (ip);
    }
  }
}

#endif
