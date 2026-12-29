// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «voglio implementare quanti più sdr in map65 e qmap»): il protocollo 1 di openHPSDR
// («Metis»), quello di Hermes-Lite 2, ANAN/Hermes/Angelia/Orion e Red Pitaya con le applicazioni HPSDR. Qui solo i pacchetti, senza
// rete, cosi' si provano da soli (test_nbm_hpsdr); la rete sta in NbmSdrHpsdr.cpp.
//
// Dai documenti pubblici (wiki «Protocol» di Hermes-Lite 2, «Metis - How it works» e «USB_protocol» di openHPSDR). UDP porta 1024:
//   EF FE 02 + zeri              scoperta; la risposta EF FE 02 (libera) o 03 (gia' in uso), MAC, versione, tipo di scheda
//   EF FE 04 01 / 00 + zeri      avvio e arresto del flusso
//   EF FE 01 02 + numero + 2x512 comandi: ogni 512 ha 7F 7F 7F, C0 (registro e bit 0 = TRASMETTI), C1-C4, poi audio e I/Q da trasmettere
//   EF FE 01 06 + numero + 2x512 campioni ricevuti: 7F 7F 7F, C0-C4, poi gruppi di (I, Q a 24 bit) per ricevitore piu' 16 bit di microfono
//
// SOLA RICEZIONE, REGOLA ASSOLUTA. Le stesse schede sono anche trasmettitori, e lo stesso pacchetto che le tiene vive puo'
// mandarle in aria. Percio': il bit 0 di C0 (MOX) e' sempre 0, livello di pilotaggio 0, finale spento, manipolatore interno spento,
// uscite a collettore aperto spente (possono comandare un lineare), audio e I/Q da trasmettere tutti zero. I pacchetti si
// fanno solo in CommandWriter, e prima di ogni invio receiveOnly () li ricontrolla: uno che non passa non parte.
#ifndef NBM_SDR_HPSDR_HPP
#define NBM_SDR_HPSDR_HPP

#include <QByteArray>
#include <QHostAddress>
#include <QString>
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstring>

namespace nbm
{
  namespace hpsdr
  {
    quint16 constexpr Port = 1024;
    int constexpr PacketSize = 1032, FrameSize = 512, HeaderSize = 8;
    double constexpr MaxHz = 61.44e6;              // meta' dei 122,88 MHz dei convertitori
    double constexpr MaxHzLite = 38.4e6;           // Hermes-Lite 2: 76,8 MHz

    // tipi di scheda della risposta. 2: ANAN-10E e 100B; 10: ANAN-7000 e 8000
    enum BoardId {Metis = 0, Hermes = 1, Hermes2 = 2, Angelia = 4, Orion = 5, HermesLite = 6, OrionMk2 = 10};

    enum Register : unsigned char
    {
      Config = 0x00, TxFrequency = 0x01, RxFrequency = 0x02, RxFrequency2 = 0x03, Drive = 0x09, Attenuator = 0x0A, Attenuator2 = 0x0B, AdcAssign = 0x0E,
      Keyer = 0x0F
    };

    inline QByteArray discovery ()
    {
      QByteArray b (63, '\0');
      b[0] = char (0xEF);
      b[1] = char (0xFE);
      b[2] = 2;
      return b;
    }

    // scoperta del protocollo 2 (numero di sequenza zero, comando 2 al quinto byte): solo per dire che quello serve a noi e' l'1
    inline QByteArray discovery2 ()
    {
      QByteArray b (60, '\0');
      b[4] = 2;
      return b;
    }

    inline QByteArray startStop (bool run)
    {
      QByteArray b (64, '\0');
      b[0] = char (0xEF);
      b[1] = char (0xFE);
      b[2] = 4;
      b[3] = run ? 1 : 0;                         // solo I/Q, niente spettro largo; il guardiano di Hermes-Lite 2 resta acceso
      return b;
    }

    struct Board
    {
      int id {-1};
      int version {0};
      bool busy {false};
      bool redPitaya {false};
      QByteArray mac;

      bool lite () const {return id == HermesLite;}
      int adcs () const {return id == Angelia || id == Orion || id == OrionMk2 || redPitaya ? 2 : 1;}
      double maxHz () const {return lite () ? MaxHzLite : MaxHz;}
      QString name () const
      {
        if (redPitaya) return QStringLiteral ("Red Pitaya");
        switch (id)
          {
          case Metis: return QStringLiteral ("Metis");
          case Hermes: return QStringLiteral ("Hermes / ANAN-10, 100");
          case Hermes2: return QStringLiteral ("ANAN-10E, 100B");
          case Angelia: return QStringLiteral ("Angelia / ANAN-100D");
          case Orion: return QStringLiteral ("Orion / ANAN-200D");
          case HermesLite: return QStringLiteral ("Hermes-Lite 2");
          case OrionMk2: return QStringLiteral ("ANAN-7000, 8000");
          default: return QStringLiteral ("HPSDR %1").arg (id);
          }
      }
    };

    inline bool parseReply (char const * p, qint64 n, Board * out)
    {
      auto const * u = reinterpret_cast<unsigned char const *> (p);
      if (n < 11 || u[0] != 0xEF || u[1] != 0xFE || (u[2] != 2 && u[2] != 3)) return false;
      Board b;
      b.busy = u[2] == 3;
      b.mac = QByteArray (p + 3, 6);
      b.version = u[9];
      b.id = u[10];
      // Le applicazioni della Red Pitaya si presentano come una Hermes, che ha un ingresso solo: si riconosce dal nome in coda o
      // dal MAC, che ha sempre lo stesso inizio
      b.redPitaya = b.id == Hermes && ((n >= 19 && !std::memcmp (p + 11, "R_PITAYA", 8)) || b.mac.startsWith (QByteArray ("\x00\x26\x32", 3)));
      *out = b;
      return true;
    }

    inline bool isReply2 (char const * p, qint64 n)
    {
      return n >= 14 && !p[0] && !p[1] && !p[2] && !p[3] && (p[4] == 2 || p[4] == 3);
    }

    inline int rateIndex (int rate) {return rate <= 48000 ? 0 : rate <= 96000 ? 1 : rate <= 192000 ? 2 : 3;}
    // il piu' basso che basti, o il massimo
    inline int pickRate (double wanted) {return 48000 << rateIndex (int (std::ceil (std::min (wanted, 384000.0))));}

    struct Settings
    {
      Board board;
      int rate {192000};
      bool dual {false};                         // RX1 sul primo ingresso, RX2 sul secondo, stessa frequenza
      double hz {0};
      int level {0};                             // attenuatore 0-31 dB; Hermes-Lite 2: guadagno 0-60 = -12...+48 dB
    };

    // Il controllo prima dell'invio, scritto a parte da chi fa il pacchetto: vero solo se non puo' trasmettere niente
    inline bool receiveOnly (char const * packet)
    {
      auto const * u = reinterpret_cast<unsigned char const *> (packet);
      if (u[0] != 0xEF || u[1] != 0xFE || u[2] != 1 || u[3] != 2) return false;
      for (int f = 0; f < 2; ++f)
        {
          auto const * c = u + HeaderSize + f * FrameSize;
          if (c[0] != 0x7F || c[1] != 0x7F || c[2] != 0x7F) return false;
          if (c[3] & 0x81) return false;         // MOX, e il bit di richiesta
          bool ok = false;
          switch (c[3] >> 1)
            {
            case Config: ok = !(c[4] & 0xA4) && !c[5] && !c[6] && !(c[7] & 0x43); break;   // niente trasmettitore, uscite, antenne
            case TxFrequency: case RxFrequency: case RxFrequency2: ok = true; break;
            case Drive: ok = !c[4] && !(c[5] & ~0x04) && !c[6] && !c[7]; break;
            case Attenuator: ok = !(c[4] & ~0x40) && !c[5] && !c[6]; break;
            case Attenuator2: ok = !(c[4] & ~0x3F) && !c[5] && !(c[6] & 0xC0); break;
            case AdcAssign: ok = !c[5] && !c[6] && !c[7]; break;
            case Keyer: ok = !c[4] && !c[5] && !c[6] && !c[7]; break;
            default: break;                      // un registro che non si usa: non si manda
            }
          if (!ok) return false;
          for (int i = 8; i < FrameSize; ++i) if (c[i]) return false;        // audio e I/Q da trasmettere
        }
      return true;
    }

    class CommandWriter
    {
    public:
      void restart () {sequence_ = 0; turn_ = 0;}

      // Il pacchetto periodico: la configurazione, e a turno uno degli altri registri. Chi si perde un pacchetto lo riceve al
      // giro dopo
      char const * next (Settings const& s)
      {
        head ();
        frame (0, Config, s);
        Register list[8];
        int n = 0;
        for (auto r : {TxFrequency, RxFrequency}) list[n++] = r;
        if (s.dual) list[n++] = RxFrequency2;
        for (auto r : {Drive, Attenuator}) list[n++] = r;
        if (s.board.adcs () > 1) list[n++] = Attenuator2;
        if (!s.board.lite ()) list[n++] = AdcAssign;    // sulla Hermes-Lite 2 e' il guadagno in trasmissione
        list[n++] = Keyer;
        frame (1, list[turn_++ % n], s);
        return packet_.data ();
      }

      // Frequenza nuova: subito, e quella dei due ricevitori nello stesso pacchetto
      char const * tune (Settings const& s)
      {
        head ();
        frame (0, RxFrequency, s);
        frame (1, s.dual ? RxFrequency2 : TxFrequency, s);
        return packet_.data ();
      }

    private:
      void head ()
      {
        packet_.fill (0);
        packet_[0] = char (0xEF);
        packet_[1] = char (0xFE);
        packet_[2] = 1;
        packet_[3] = 2;
        word (4, sequence_++);
      }

      void word (int at, quint32 v)
      {
        for (int i = 0; i < 4; ++i) packet_[size_t (at + i)] = char (v >> (24 - 8 * i) & 0xFF);
      }

      void frame (int which, Register r, Settings const& s)
      {
        int const at = HeaderSize + which * FrameSize;
        for (int i = 0; i < 3; ++i) packet_[size_t (at + i)] = 0x7F;
        unsigned char c[5] {(unsigned char) (r << 1), 0, 0, 0, 0};           // bit 0 = MOX: mai
        bool const lite = s.board.lite ();
        switch (r)
          {
          case Config:
            c[1] = (unsigned char) rateIndex (s.rate);
            // Metis col bus Atlas: scheda Mercury, coi suoi 122,88 MHz e i suoi 10 MHz; niente Penelope, che e' il trasmettitore
            if (s.board.id == Metis) c[1] |= 0x40 | 0x10 | 0x08;
            // duplex: la frequenza di ricezione e' quella dei registri RX. Con due ricevitori il bit 7 tiene in passo i loro
            // oscillatori (ANAN a due convertitori)
            c[4] = (unsigned char) (0x04 | (s.dual ? 1 << 3 | 0x80 : 0));
            break;
          case TxFrequency:                      // solo un oscillatore: sulle ANAN sceglie il passa basso, che sta anche in ricezione
          case RxFrequency:
          case RxFrequency2:
            {
              auto const hz = quint32 (std::llround (std::min (std::max (s.hz, 0.0), MaxHz)));
              for (int i = 0; i < 4; ++i) c[1 + i] = (unsigned char) (hz >> (24 - 8 * i) & 0xFF);
            }
            break;
          case Drive:                            // pilotaggio 0, finale spento; Hermes-Lite 2: antenna sempre in ricezione
            if (lite) c[2] = 0x04;
            break;
          case Attenuator:
            if (lite) c[4] = (unsigned char) (0x40 | std::min (std::max (s.level, 0), 60));
            else
              {
                if (s.board.id != Metis) c[1] = 0x40;                        // il PTT del microfono non comanda niente (Orion)
                c[4] = level (s);
              }
            break;
          case Attenuator2:                      // insieme al manipolatore: velocita' e peso normali (zero no: ci si divide), tasto semplice
            c[1] = level (s);
            c[3] = 20;
            c[4] = 50;
            break;
          case AdcAssign:                        // due bit per ricevitore: RX1 dal primo convertitore, RX2 dal secondo
            c[1] = s.dual ? 0x04 : 0x00;
            break;
          case Keyer:                            // manipolatore interno spento, anche se un altro programma l'ha lasciato acceso
            break;
          }
        for (int i = 0; i < 5; ++i) packet_[size_t (at + 3 + i)] = char (c[i]);
      }

      static unsigned char level (Settings const& s) {return (unsigned char) (0x20 | std::min (std::max (s.level, 0), 31));}

      std::array<char, PacketSize> packet_ {};
      quint32 sequence_ {0};
      int turn_ {0};
    };

    inline bool isSamples (char const * p, qint64 n)
    {
      auto const * u = reinterpret_cast<unsigned char const *> (p);
      return n == PacketSize && u[0] == 0xEF && u[1] == 0xFE && u[2] == 1 && u[3] == 6
        && u[8] == 0x7F && u[9] == 0x7F && u[10] == 0x7F && u[520] == 0x7F && u[521] == 0x7F && u[522] == 0x7F;
    }

    inline quint32 sequenceOf (char const * p)
    {
      auto const * u = reinterpret_cast<unsigned char const *> (p);
      return quint32 (u[4]) << 24 | quint32 (u[5]) << 16 | quint32 (u[6]) << 8 | quint32 (u[7]);
    }

    // campioni di un pacchetto, per ricevitore: 126 con uno, 72 con due
    inline int samplesPerPacket (int receivers) {return 2 * ((FrameSize - 8) / (6 * receivers + 2));}

    // Il verso: queste schede danno il coniugato, le frequenze sopra il centro girano al contrario. Per averle al loro posto
    // si cambia segno a Q (Hermes-Lite: «Q in the IQ stream needs to be inverted», gruppo hermes-lite; SDRangel scambia I e Q)
    inline void toIq (char const * packet, int receivers, std::complex<float> * a, std::complex<float> * b)
    {
      float constexpr k = 1.f / 2147483648.f;
      auto const value = [] (unsigned char const * p) {return float (qint32 (quint32 (p[0]) << 24 | quint32 (p[1]) << 16 | quint32 (p[2]) << 8));};
      int const group = 6 * receivers + 2, perFrame = (FrameSize - 8) / group;
      for (int f = 0; f < 2; ++f)
        {
          auto const * p = reinterpret_cast<unsigned char const *> (packet) + HeaderSize + f * FrameSize + 8;
          for (int i = 0; i < perFrame; ++i, p += group)
            {
              *a++ = {k * value (p), -k * value (p + 3)};
              if (receivers > 1) *b++ = {k * value (p + 6), -k * value (p + 9)};
            }
        }
    }

    // campo «File o DLL»: indirizzo IP, con la porta se non e' la solita; vuoto = si cerca nella rete locale. Un percorso rimasto
    // da un'altra sorgente vale come vuoto
    struct Address
    {
      bool ok {true};
      QHostAddress host;                         // nullo: da cercare
      quint16 port {Port};
    };
    inline Address parseDevice (QString const& text)
    {
      Address a;
      auto t = text.trimmed ();
      if (t.isEmpty () || t.contains ('/') || t.contains ('\\')) return a;
      int const colon = t.lastIndexOf (':');
      if (colon >= 0)
        {
          uint const port = t.mid (colon + 1).toUInt (&a.ok);
          a.ok = a.ok && port > 0 && port < 65536;
          a.port = quint16 (port);
          t = t.left (colon);
        }
      // «10.1» per Qt e' un indirizzo: qui no
      a.ok = a.ok && t.count ('.') == 3 && a.host.setAddress (t) && a.host.protocol () == QAbstractSocket::IPv4Protocol;
      return a;
    }
  }
}

#endif
