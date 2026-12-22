#ifndef NBM_SAT_DOPPLER_HPP
#define NBM_SAT_DOPPLER_HPP

// IC8TEM-Claude (22/12, voce 660, IC8TEM: «poi se trovi da internet i dati kepleriani puoi applicare anche il doppler per il
// passaggio»): Doppler di un satellite in orbita bassa (RS-44), senza radio ne' finestre. La velocita' radiale viene da
// NbmSatOrbit.hpp. Si tiene ferma la frequenza al satellite, in salita e in discesa: e' quella che si legge e che va nel log.
//
// Un dial che si sposta solo a scatti non basta: a 435 MHz lo scarto cambia fino a 55 Hz al secondo, oltre 200 Hz nei 5 s di un
// messaggio FT4. Percio':
//  - il dial della radio (o dell'SDR) si sposta nella pausa fra un periodo e l'altro, sul valore di meta' periodo;
//  - quello che cambia dentro il periodo lo toglie il programma: in ricezione spostando l'audio (AudioShifter), in trasmissione
//    disegnando l'onda gia' corretta (shiftWave). Alla radio, mentre riceve o trasmette, non arriva nessun comando.
// Le prova test_nbm_sat_doppler.

#include <QMutex>
#include <QMutexLocker>
#include <QtGlobal>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <complex>
#include <vector>

#include "NbmCrossband.hpp"

namespace nbm
{
  namespace satdop
  {
    constexpr double kLightKmS = 299792.458;
    constexpr double kTwoPi = 6.283185307179586476925;

    // ---------------------------------------------------------------- frequenze

    // rr: velocita' radiale in km/s, positiva se il satellite si allontana.
    // Quello che arriva a terra di una frequenza emessa dal satellite, e quello da trasmettere perche' lui riceva satHz
    inline double received (double satHz, double rr) {return satHz * (1.0 - rr / kLightKmS);}
    inline double transmitted (double satHz, double rr) {return satHz / (1.0 - rr / kLightKmS);}

    // correzione del dial in Hz (il dial mostrato e scritto nel log resta quello del satellite)
    inline double rxCorrection (double dialHz, double rr) {return received (dialHz, rr) - dialHz;}
    inline double txCorrection (double dialHz, double rr) {return transmitted (dialHz, rr) - dialHz;}

    // ---------------------------------------------------------------- quando spostare il dial

    // La pausa: dataMs = fine dell'audio che serve al decoder (FT4 6,05 s, FT8 14,4 s). Il margine finale lascia alla radio il
    // tempo di spostarsi prima che cominci il periodo dopo
    inline bool inGap (qint64 msInPeriod, qint64 periodMs, qint64 dataMs, qint64 guardMs = 150)
    {
      return msInPeriod >= dataMs && msInPeriod <= periodMs - guardMs;
    }

    // haveHz: correzione che il dial ha adesso, wantHz: quella di meta' del prossimo periodo. Fuori dalla pausa solo se manca
    // molto (satellite appena scelto, dati appena arrivati, dial girato): meglio perdere quel periodo che restare fuori filtro.
    // Sotto stepHz non si disturba la radio: ci pensa lo spostamento dell'audio
    inline bool moveDial (bool gap, double haveHz, double wantHz, double stepHz = 20.0, double farHz = 600.0)
    {
      double const d = std::abs (wantHz - haveHz);
      return d >= farHz || (gap && d >= stepHz);
    }

    // ---------------------------------------------------------------- ricezione: audio spostato in continuo

    // Hz da aggiungere all'audio, che cambiano nel tempo: hz quando l'ora (corretta) e' t0Ms, poi hzPerS al secondo
    struct Ramp
    {
      bool on {false};
      double hz {0.0};
      double hzPerS {0.0};
      qint64 t0Ms {0};

      double at (qint64 ms) const {return hz + hzPerS * double (ms - t0Ms) / 1000.0;}
    };

    // dialHz: dove sta davvero il ricevitore; now e next: dove dovrebbe stare adesso e fra un secondo
    inline Ramp ramp (double dialHz, double now, double next, qint64 nowMs)
    {
      return {true, dialHz - now, now - next, nowMs};
    }

    // Scritta dalla finestra una volta al secondo, letta da chi consegna l'audio ricevuto (scheda, SDR o TCI). Spenta fuori da
    // RS-44: l'audio passa intatto e non costa niente
    class RampHolder
    {
    public:
      void set (Ramp const& r)
      {
        QMutexLocker lock {&mutex_};
        ramp_ = r;
        on_.store (r.on, std::memory_order_release);
      }
      bool on () const {return on_.load (std::memory_order_acquire);}
      Ramp get () const
      {
        QMutexLocker lock {&mutex_};
        return ramp_;
      }

    private:
      mutable QMutex mutex_;
      Ramp ramp_;
      std::atomic<bool> on_ {false};
    };

    inline RampHolder& audioRamp ()
    {
      static RampHolder holder;
      return holder;
    }

    // Sposta di qualche Hz tutto l'audio insieme, come se si muovesse il dial: filtro di Hilbert e oscillatore, senza salti di
    // fase fra un blocco e l'altro. A 12 kHz: buono da 100 Hz in su, ritardo 11 ms, meno di 1 milione di prodotti al secondo
    class AudioShifter
    {
    public:
      static constexpr int kHalf = 128;
      static constexpr int kTaps = 2 * kHalf + 1;

      void reset ()
      {
        history_.assign (kTaps - 1, 0.0f);
        turn_ = {1.0, 0.0};
      }

      // hz: spostamento del primo campione, hzPerS: quanto cambia
      void process (short * data, int n, double hz, double hzPerS, double rate = 12000.0)
      {
        if (n <= 0) return;
        if (taps_.empty ()) design ();
        if (history_.empty ()) reset ();
        history_.resize (kTaps - 1 + n);
        std::copy (data, data + n, history_.begin () + (kTaps - 1));
        for (int i = 0; i < n; ++i)
          {
            if (i % kChunk == 0)
              {
                double const f = hz + hzPerS * (i + kChunk / 2) / rate;
                step_ = std::polar (1.0, kTwoPi * f / rate);
                turn_ /= std::abs (turn_);
              }
            float const * const c = history_.data () + i + kHalf;
            float q = 0.0f;
            for (int k = 0; k < kHalf / 2; ++k) q += taps_[size_t (k)] * (c[-(2 * k + 1)] - c[2 * k + 1]);
            double const y = c[0] * turn_.real () - q * turn_.imag ();
            data[i] = short (std::lrint (std::max (-32768.0, std::min (32767.0, y))));
            turn_ *= step_;
          }
        history_.erase (history_.begin (), history_.end () - (kTaps - 1));
      }

      // un blocco appena arrivato, con l'ultimo campione delle endMs. Spenta (fuori da RS-44) l'audio non si tocca
      void follow (RampHolder const& holder, std::vector<short>& samples, qint64 endMs, double rate = 12000.0)
      {
        if (!holder.on ())
          {
            if (!history_.empty ()) history_.clear ();   // la prossima volta si ricomincia da capo
            return;
          }
        auto const r = holder.get ();
        int const n = int (samples.size ());
        process (samples.data (), n, r.at (endMs - qint64 (1000.0 * n / rate)), r.hzPerS, rate);
      }

    private:
      static constexpr int kChunk = 32;

      void design ()   // Hilbert ideale 2/(pi k) sui k dispari, finestra di Hamming
      {
        taps_.resize (kHalf / 2);
        for (int j = 0; j < kHalf / 2; ++j)
          {
            int const k = 2 * j + 1;
            taps_[size_t (j)] = float (4.0 / (kTwoPi * k) * (0.54 + 0.46 * std::cos (0.5 * kTwoPi * k / (kHalf + 1))));
          }
      }

      std::vector<float> taps_, history_;
      std::complex<double> turn_ {1.0, 0.0}, step_ {1.0, 0.0};
    };

    // ---------------------------------------------------------------- trasmissione: onda gia' corretta

    // Quanti Hz di audio servono in piu' perche' in aria esca idealDialHz + audio con la radio ferma su dialHz. In LSB (salita di
    // un trasponder invertente) l'audio cresce verso il basso
    inline double txAudioShift (bool lsb, double dialHz, double idealDialHz)
    {
      return lsb ? dialHz - idealDialHz : idealDialHz - dialHz;
    }

    // analytic: il segnale complesso di gen_ft8wave e gen_ft4wave (icmplx = 1); in uscita la stessa onda della versione reale
    // (la parte immaginaria), spostata di shiftHz (t), t in secondi dall'inizio dell'onda
    template<typename F>
    void shiftWave (std::complex<float> const * analytic, float * out, int n, double rate, F const& shiftHz)
    {
      constexpr int chunk = 480;   // 10 ms a 48 kHz
      std::complex<double> turn {1.0, 0.0};
      for (int i = 0; i < n; i += chunk)
        {
          int const end = std::min (n, i + chunk);
          auto const step = std::polar (1.0, kTwoPi * shiftHz ((i + chunk / 2) / rate) / rate);
          for (int j = i; j < end; ++j)
            {
              out[j] = float (analytic[j].real () * turn.imag () + analytic[j].imag () * turn.real ());
              turn *= step;
            }
          turn /= std::abs (turn);
        }
    }

    // ---------------------------------------------------------------- salita dentro il trasponder

    // Audio TX buono, in Hz, perche' tutto il segnale (largo widthHz) resti nella salita del trasponder, sia com'e' al satellite
    // sia in aria con le correzioni low..high di questo periodo. low > high: nessun audio va bene su questo dial
    struct AudioRoom
    {
      double low {0.0};
      double high {0.0};
      bool has (double audioHz) const {return audioHz >= low && audioHz <= high;}
    };

    inline AudioRoom audioRoom (nbm::crossband::Profile const& p, qint64 rxDial, double widthHz, double corrA, double corrB)
    {
      double const least = std::min (0.0, std::min (corrA, corrB)), most = std::max (0.0, std::max (corrA, corrB));
      double const base = double (nbm::crossband::map (p, rxDial));   // dove cadrebbe un audio a 0 Hz
      if (p.kind == nbm::crossband::Kind::Inverting)
        return {base + most - double (p.txHigh), base + least - double (p.txLow) - widthHz};
      return {double (p.txLow) - base - least, double (p.txHigh) - base - most - widthHz};
    }

    // ---------------------------------------------------------------- orizzonte

    enum class Sky {Unknown, Below, Above};   // Unknown: niente dati orbitali o niente locatore

    inline Sky sky (bool known, double elevationDeg)
    {
      return !known ? Sky::Unknown : elevationDeg < 0.0 ? Sky::Below : Sky::Above;
    }

    // CQ, Multi Answer e Caccia non chiamano un satellite che non c'e'. A mano si puo', con l'avviso
    inline bool automaticTxAllowed (Sky s) {return s != Sky::Below;}

    // ---------------------------------------------------------------- dati orbitali dalla rete

    // Si chiede al massimo una volta al giorno: askedMs = ultima risposta di un sito, buona o cattiva (gli elenchi pubblici non
    // vogliono richieste ripetute); offlineMs = ultimo tentativo finito senza rete, che si puo' rifare dopo 10 minuti
    inline bool fetchDue (qint64 nowMs, qint64 askedMs, qint64 offlineMs)
    {
      constexpr qint64 day = 86400000, retry = 600000;
      auto const passed = [nowMs] (qint64 since, qint64 wait) {return since <= 0 || nowMs - since >= wait || since - nowMs > wait;};
      return passed (askedMs, day) && passed (offlineMs, retry);
    }

    inline double ageDays (qint64 epochMs, qint64 nowMs) {return double (nowMs - epochMs) / 86400000.0;}
  }
}

#endif
