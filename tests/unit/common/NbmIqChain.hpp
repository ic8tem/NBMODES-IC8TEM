// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 565, IC8TEM: «poi ho ancora sempre da inserire sdrplay, le extio, ic7610 per uso di map65 e
// qmap»): la catena dell'uscita I/Q da un capo all'altro, senza radio. Un ricevitore finto (IqBackend) genera rumore e
// segnali Q65 e JT65 alla frequenza di campionamento del ricevitore vero; IqOut li porta a 96 kHz; i pacchetti Linrad
// passano da un socket UDP vero su 127.0.0.1 e si leggono con lo stesso LinradPacket di MAP65 e QMAP. I test
// test_nbm_iq_map65 e test_nbm_iq_qmap ci attaccano i decoder veri dei due programmi.
#ifndef NBM_IQ_CHAIN_HPP
#define NBM_IQ_CHAIN_HPP

#include "Audio/NbmIqOut.hpp"
#include "Audio/NbmSdrInput.hpp"
#include "Network/LinradPacket.hpp"
#include "Network/LinradSequence.hpp"

#include <QHostAddress>
#include <QString>
#include <QUdpSocket>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

extern "C"
{
  void genq65_ (char const * msg, int const * ichk, char * msgsent, int * itone, int * i3, int * n3, int const * iflag,
                std::size_t, std::size_t);
  void gen65 (char const * msg, int const * ichk, char * msgsent, int * itone, int * itype);
}

namespace iqchain
{
  using Cplx = std::complex<float>;

  struct Signal
  {
    double hz;                    // frequenza del tono 0 (sincronismo), nella FI del ricevitore
    double spacing;               // passo dei toni, Hz
    double symbol;                // durata di un simbolo, s
    double start;                 // inizio, s dal minuto (con i 2,5 s del giro sulla Luna)
    double snrDb;                 // sul rumore in 2500 Hz
    std::vector<int> tones;
  };

  // il ricevitore, la rete e i loro guai
  struct Case
  {
    double rate {96000};               // campioni al secondo del ricevitore
    double centerRf {0};               // centro del ricevitore, in frequenza vera (transverter compreso); 0 = lo sceglie NBMODES
    double outRf {0};                  // centro chiesto per i 96 kHz
    double lo {0};                     // oscillatore del transverter
    double noise {1e-3};               // rumore del ricevitore, fondo scala = 1
    double dc {0};                     // riga dello zero
    bool sixteen {true};               // campioni interi a 16 bit (il TCI li manda float)
    double carrierHz {0}, carrier {0}; // portante forte: distanza dal centro dei 96 kHz e ampiezza
    int loseEvery {0};                 // un pacchetto perso ogni tanti
    double netFrom {-1}, netTo {-1};   // rete muta (s)
    double stopFrom {-1}, stopTo {-1}; // ricevitore fermo, come durante la propria trasmissione (s)
    double moveAt {0};                 // voce 821: prima (s) il centro dichiarato era 30 kHz piu' giu'

    double centerIf () const
    {
      double center = centerRf - lo;
      if (centerRf <= 0) nbm::iqOutCenter (nbm::LinradStream::roundCenter (outRf) - lo, rate, {}, center);
      return center;
    }
  };

  // submode: 0 = A, 1 = B, 2 = C...; period: 30 o 60 s
  inline Signal q65 (char const * text, int period, int submode, double hz, double snrDb, double delay = 2.5)
  {
    char msg[37], sent[37];
    std::memset (msg, ' ', sizeof msg);
    std::memcpy (msg, text, std::min (std::strlen (text), sizeof msg));
    int const ichk {0}, iflag {0};
    int i3 {-1}, n3 {-1};
    std::vector<int> tones (85, 0);
    genq65_ (msg, &ichk, sent, tones.data (), &i3, &n3, &iflag, sizeof msg, sizeof sent);
    double const symbol = period / 100.0;                      // 0,3 e 0,6 s
    return {hz, (1 << submode) / symbol, symbol, (period == 30 ? 0.5 : 1.0) + delay, snrDb, tones};
  }

  // submode: 1 = A, 2 = B, 4 = C
  inline Signal jt65 (char const * text, int submode, double hz, double snrDb, double delay = 2.5)
  {
    char msg[23], sent[23];
    std::memset (msg, 0, sizeof msg);
    std::strncpy (msg, text, sizeof msg - 1);
    int const ichk {0};
    int itype {0};
    std::vector<int> tones (126, 0);
    gen65 (msg, &ichk, sent, tones.data (), &itype);
    double const symbol = 4096.0 / 11025.0;
    return {hz, submode / symbol, symbol, 1.0 + delay, snrDb, tones};
  }

  // Il ricevitore finto. I campioni passano per onSamples come quelli di SDRplay, ExtIO, IC-7610 e TCI, con i difetti
  // di un ricevitore vero: interi a 16 bit e lo zero del convertitore (una riga al centro)
  class FakeReceiver final : public nbm::IqBackend
  {
  public:
    explicit FakeReceiver (Case const& c, unsigned seed = 1)
      : rate_ {c.rate}, center_ {c.centerIf ()}, noise_ {c.noise}, dc_ {c.dc}, rng_ {seed * 2654435761u + 1u}
      , sixteen_ {c.sixteen}
    {
      if (c.carrier > 0)
        carrier_ = {{nbm::LinradStream::roundCenter (c.outRf) - c.lo + c.carrierHz, 0, 60, 0, 0, {0}}, {c.carrier, 0.0}};
      gauss_.resize ((1u << 16) + Run);
      for (auto& g : gauss_)
        {
          double const r = std::sqrt (-std::log (uniform ())), a = 2 * M_PI * uniform ();   // |g|^2 medio = 1
          g = Cplx (float (r * std::cos (a)), float (r * std::sin (a)));
        }
    }
    QString name () const override {return "fake";}
    bool open (QVariantMap const&, QString *) override {pos_ = 0; return true;}
    void close () override {}
    double sampleRate () const override {return rate_;}
    double centerHz () const override {return center_;}

    void add (Signal const& s) {signals_.push_back ({s, {1.0, 0.0}});}
    double now () const {return double (pos_) / rate_;}           // secondi dall'inizio del minuto

    // un blocco verso onSamples; falso alla fine del minuto
    bool next (int n = 4096)
    {
      qint64 const total = qint64 (60 * rate_);
      if (pos_ >= total) return false;
      n = int (std::min<qint64> (n, total - pos_));
      block_.resize (std::size_t (n));
      float const a = float (noise_);
      for (int from = 0; from < n; from += Run)                  // tratti della tabella presi a caso: basta e costa poco
        {
          Cplx const * g = &gauss_[random () >> 16];
          for (int i = from; i < std::min (n, from + Run); ++i) block_[std::size_t (i)] = *g++ * a;
        }
      for (auto& s : signals_) addTo (s, noise_ * std::sqrt (std::pow (10.0, s.s.snrDb / 10) * 2500.0 / rate_));
      if (std::abs (carrier_.phase) > 0)
        {
          double const level = std::abs (carrier_.phase);
          carrier_.phase /= level;
          addTo (carrier_, level);
          carrier_.phase *= level;
        }
      float const dc = float (dc_);
      for (auto& v : block_) v += Cplx (dc, -dc);
      if (sixteen_)                                              // interi a 16 bit, come le API vere
        for (auto& v : block_) v = Cplx (std::round (v.real () * 32768.f) / 32768.f, std::round (v.imag () * 32768.f) / 32768.f);
      pos_ += n;
      if (onSamples) onSamples (block_.data (), n);
      return true;
    }

  private:
    static constexpr int Run {512};

    struct Running
    {
      Signal s;
      std::complex<double> phase;
    };

    std::uint32_t random () {rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5; return rng_;}
    double uniform () {return (random () + 1.0) / 4294967297.0;}

    void addTo (Running& r, double amp)
    {
      Signal const& s = r.s;
      qint64 const n = qint64 (block_.size ());
      double const first = s.start * rate_, len = s.symbol * rate_;
      for (qint64 i = 0; i < n;)
        {
          double const at = double (pos_ + i) - first;
          if (at < 0)
            {
              i += std::min<qint64> (n - i, qint64 (std::ceil (-at)));
              continue;
            }
          std::size_t const sym = std::size_t (at / len);
          if (sym >= s.tones.size ()) return;
          qint64 const until = std::min<qint64> (n, qint64 (std::ceil (first + double (sym + 1) * len)) - pos_);
          double const f = s.hz + s.tones[sym] * s.spacing - center_;
          double const w = 2 * M_PI * f / rate_;
          std::complex<double> const step {std::cos (w), std::sin (w)};
          for (qint64 const stop = std::max (until, i + 1); i < stop; ++i)
            {
              block_[std::size_t (i)] += Cplx (float (amp * r.phase.real ()), float (amp * r.phase.imag ()));
              r.phase *= step;
            }
          r.phase /= std::abs (r.phase);
        }
    }

    double rate_, center_, noise_, dc_;
    std::uint32_t rng_;
    bool sixteen_;
    std::vector<Cplx> gauss_, block_;
    std::vector<Running> signals_;
    Running carrier_ {{}, {0.0, 0.0}};
    qint64 pos_ {0};
  };

  // La parte di NBMODES (IqOut e LinradStream) e la rete vera su 127.0.0.1, fino al pacchetto riletto con lo stesso codice
  // di MAP65 e QMAP. L'orologio e' quello del segnale finto: un minuto passa in pochi secondi.
  class Chain
  {
  public:
    // quello che sta dopo il pacchetto: SoundInThread::inputUDP() di MAP65 o di QMAP. msOfMinute = ora del segnale finto
    std::function<void (LinradPacket&, int frames, qint64 msOfMinute)> onPacket;

    Chain (FakeReceiver& receiver, Case const& c, int minute)
      : receiver_ {receiver}
      , c_ (c)
      , out_ {c.rate, receiver.centerHz (), nbm::LinradStream::roundCenter (c.outRf) - c.lo}
      , minute_ {minute}
    {
      stream_.setCenter (c.outRf);
      receiver.onSamples = [this] (Cplx const * x, int n) {samples (x, n);};
    }
    bool open ()
    {
      if (!rx_.bind (QHostAddress {QHostAddress::LocalHost}, 0)) return false;
      rx_.setSocketOption (QUdpSocket::ReceiveBufferSizeSocketOption, LinradSequence::SocketBytes);
      return out_.inBand ();
    }
    bool run ()                                                    // un minuto intero
    {
      while (ok_ && receiver_.next (std::max (1024, int (receiver_.sampleRate () / 100)))) {}
      return ok_;
    }
    double gain () const {return stream_.gain ();}
    double noise () const {return stream_.noise ();}

  private:
    void samples (Cplx const * x, int n)
    {
      double const at = receiver_.now ();
      ready_.clear ();
      if (at < c_.stopFrom || at >= c_.stopTo) out_.process (x, n, ready_);
      qint64 const ms = qint64 (at * 1000);
      if (ms >= 60000) return;                                     // l'ultimo blocco: il minuto e' finito
      stream_.feed (ready_.data (), ready_.size (), minute_ * 60000LL + ms, false, [&] (char const * bytes, int size) {
          ++sent_;
          if (c_.loseEvery && sent_ % c_.loseEvery == 0) return true;
          if (at >= c_.netFrom && at < c_.netTo) return true;
          LinradPacket packet;
          if (tx_.writeDatagram (bytes, size, QHostAddress {QHostAddress::LocalHost}, rx_.localPort ()) != size) return ok_ = false;
          for (int i = 0; i < 200 && !rx_.hasPendingDatagrams (); ++i) rx_.waitForReadyRead (10);
          if (!rx_.hasPendingDatagrams ()) return ok_ = false;
          int const frames = packet.receive (rx_);
          if (frames <= 0) return ok_ = false;
          if (onPacket) onPacket (packet, frames, ms);
          return true;
        });
    }

    FakeReceiver& receiver_;
    Case const c_;
    nbm::IqOut out_;
    nbm::LinradStream stream_;
    std::vector<Cplx> ready_;
    QUdpSocket rx_, tx_;
    qint64 sent_ {0};
    int minute_;
    bool ok_ {true};
  };
}

Q_DECLARE_METATYPE (iqchain::Case)

#endif
