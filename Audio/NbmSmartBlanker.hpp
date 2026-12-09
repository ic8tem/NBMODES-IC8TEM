// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (voce 50): noise blanker «smart» sul flusso I/Q a banda larga dell'SDR, nello spirito
// del blanker di Linrad (SM5BSZ): si lavora prima del filtro di canale, dove un impulso e' ancora corto
// (pochi campioni) e molto piu' alto del fondo; dopo il filtro stretto sarebbe gia' «spalmato» su
// millisecondi e mescolato al segnale.
//
// Come funziona:
//  - fondo: media della potenza |x|^2 dei campioni che non sono impulsi (costante di tempo ~50 ms); comprende
//    anche i segnali forti presenti nella banda, quindi una portante forte non e' mai scambiata per un impulso;
//  - impulso: parte quando un campione supera il fondo di `thresholdDb` (14 dB di serie: con rumore gaussiano
//    succede per caso una volta ogni ~10^11 campioni) e si allarga finche' resta sopra il fondo di 6 dB, piu'
//    `guard` campioni per lato (le code del filtro d'ingresso dell'SDR);
//  - solo impulsi corti: se il tratto supera `maxPulseSec` (1 ms di serie) non e' un disturbo impulsivo ma un
//    segnale che si accende o un cambio di livello: non si tocca e il fondo si adegua;
//  - il tratto colpito non si azzera: si sostituisce con l'interpolazione lineare fra il campione buono prima e
//    quello dopo, cosi' non nascono gradini (che nel canale stretto diventano altri «clic»).
// Ritardo: i campioni escono con al massimo maxPulse + 2 guard campioni di ritardo (~1 ms); senza impulsi
// l'uscita e' identica all'ingresso, campione per campione.
#ifndef NBM_SMART_BLANKER_HPP
#define NBM_SMART_BLANKER_HPP

#include <complex>
#include <cstdint>
#include <vector>

namespace nbm
{
  class SmartBlanker
  {
  public:
    using Sample = std::complex<float>;
    static constexpr double DefaultThresholdDb = 14.0;

    explicit SmartBlanker (double sampleRate, double thresholdDb = DefaultThresholdDb,
                           double maxPulseSec = 1.0e-3, double guardSec = 10.0e-6);

    // aggiunge a out i campioni ormai decisi (con qualche campione di ritardo rispetto all'ingresso)
    void process (Sample const * x, int n, std::vector<Sample>& out);
    // a fine flusso: tutto quello che resta (un impulso non ancora chiuso resta com'e')
    void flush (std::vector<Sample>& out);
    void reset ();

    void setThresholdDb (double db);
    double thresholdDb () const {return thresholdDb_;}
    double sampleRate () const {return fs_;}
    int maxLatency () const {return maxLen_ + 2 * guard_ + 1;}    // campioni

    // statistiche dall'ultimo reset
    std::int64_t samples () const {return samples_;}
    std::int64_t blankedSamples () const {return blanked_;}
    std::int64_t pulses () const {return pulses_;}
    std::int64_t longEvents () const {return longs_;}            // tratti alti troppo lunghi, lasciati stare
    double floorPower () const {return floor_;}

  private:
    enum class State {Idle, Pulse, Long};
    void step (std::int64_t i);
    void blank (std::int64_t a, std::int64_t b);
    void release (std::int64_t limit, std::vector<Sample>& out);

    double fs_;
    double thresholdDb_;
    double hi_ {0}, lo_ {0};           // soglie in rapporto di potenza sul fondo
    int maxLen_;
    int guard_;
    double alpha_;                     // passo della media del fondo
    double floor_ {0};
    bool init_ {false};
    State state_ {State::Idle};
    std::int64_t start_ {0}, lastHot_ {0};
    std::vector<Sample> buf_;          // campioni da base_ in poi, non ancora usciti
    std::int64_t base_ {0};
    std::int64_t scan_ {0};            // primo campione non ancora esaminato
    std::int64_t samples_ {0}, blanked_ {0}, pulses_ {0}, longs_ {0};
  };
}

#endif
