#ifndef NBM_SAT_STATION_HPP
#define NBM_SAT_STATION_HPP

// IC8TEM-Claude (22/12, voce 660, IC8TEM: «puoi applicare anche il doppler per il passaggio»): un satellite in orbita bassa visto
// da questa stazione: dove sta, il passaggio, su quale ora mettere i dial. Unisce NbmSatOrbit.hpp (orbita) e NbmSatDoppler.hpp
// (regole), senza finestre ne' rete. Lo prova test_nbm_sat_doppler.

#include <QVector>
#include <QtGlobal>

#include <algorithm>
#include <optional>

#include "NbmSatDoppler.hpp"
#include "NbmSatOrbit.hpp"
#include "widgets/nbm_doppler_step.hpp"

namespace nbm
{
  namespace satdop
  {
    class Station
    {
    public:
      bool set (nbm::sat::Tle const& tle, nbm::sat::Observer const& here)
      {
        clear ();
        orbit_.emplace (tle.el);
        here_ = here;
        if (!orbit_->valid ()) orbit_.reset ();
        return known ();
      }

      void clear ()
      {
        orbit_.reset ();
        pass_ = {};
        askedMs_ = 0;
      }

      bool known () const {return bool (orbit_);}

      nbm::sat::Look look (qint64 ms) const {return orbit_ ? nbm::sat::look (*orbit_, here_, ms) : nbm::sat::Look {};}

      // velocita' radiale in km/s; 0 (nessuna correzione) se non si sa
      double rr (qint64 ms) const
      {
        auto const l = look (ms);
        return l.ok ? l.rangeRateKmS : 0.0;
      }

      // Il passaggio in corso, o il prossimo entro due giorni. Il calcolo (meno di un millisecondo) si rifa' solo quando finisce,
      // se l'ora del PC torna indietro, o ogni 10 minuti finche' non ce n'e' nessuno
      nbm::sat::Pass const& pass (qint64 nowMs)
      {
        if (!orbit_) return pass_;
        bool const old = !askedMs_ || nowMs < askedMs_ - 1000 || (pass_.ok ? nowMs > pass_.losMs : nowMs - askedMs_ > 600000);
        if (old)
          {
            pass_ = nbm::sat::nextPass (*orbit_, here_, nowMs);
            askedMs_ = nowMs;
          }
        return pass_;
      }

      // i prossimi, per la finestra del satellite
      QVector<nbm::sat::Pass> passes (qint64 fromMs, int howMany) const
      {
        QVector<nbm::sat::Pass> list;
        while (orbit_ && list.size () < howMany)
          {
            auto const p = nbm::sat::nextPass (*orbit_, here_, fromMs);
            if (!p.ok) break;
            list << p;
            fromMs = p.losMs + 1000;
          }
        return list;
      }

    private:
      std::optional<nbm::sgp4::Propagator> orbit_;
      nbm::sat::Observer here_;
      nbm::sat::Pass pass_;
      qint64 askedMs_ {0};
    };

    // Per quale ora mettere i dial, guardando adesso: la meta' del segnale del periodo in corso, o del prossimo appena finisce
    // l'audio che serve. Col satellite sotto l'orizzonte vale la levata: la radio aspetta gia' al posto giusto, senza un comando
    // ogni pochi secondi per ore
    inline qint64 dialTime (qint64 nowMs, qint64 periodMs, qint64 dataMs, nbm::sat::Pass const& pass)
    {
      qint64 const start = nowMs - nowMs % periodMs;
      qint64 const t = start + (nowMs - start >= dataMs ? periodMs : 0) + periodMs * 42 / 100;
      return pass.ok && t < pass.aosMs ? pass.aosMs : t;
    }

    // Correzione del dial (Hz intera, al passo della radio) dopo questo giro: quella di prima se non e' ora di spostarlo.
    // handHz > 0: il dial lo gira l'operatore (radio «Nessuna», split libero): glielo si chiede solo ogni handHz, non ogni 7
    // secondi, e sui 100 Hz tondi; al resto pensa l'audio
    constexpr double kHandRxHz = 1000.0, kHandTxHz = 500.0;
    inline qint64 nextDial (qint64 haveHz, double wantHz, bool gap, int rigStep, bool truncates, double handHz = 0.0)
    {
      bool const hand = handHz > 0.0;
      if (!moveDial (gap, double (haveHz), wantHz, hand ? handHz : std::max (20.0, double (rigStep)), hand ? handHz : 600.0))
        return haveHz;
      auto const whole = qint64 (std::llround (wantHz));
      return hand ? nbm::doppler::roundToStep (whole, 100, false) : nbm::doppler::roundToStep (whole, rigStep, truncates);
    }
  }
}

#endif
