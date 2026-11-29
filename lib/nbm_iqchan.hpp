// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (S1-S7, venerdi' doppio ascolto): canalizzatore I/Q comune a tutte le sorgenti SDR.
// Da un flusso I/Q complesso a frequenza fsIn, centrato su centerHz, ricava l'audio USB a 48 kHz
// (mono, int16) di un ricevitore sintonizzato su dialHz: banda audio circa 100-4900 Hz.
// Piu' canali possono leggere lo stesso flusso (es. 144.360 MSK144 e 144.370 FSK441).
#ifndef NBM_IQCHAN_HPP
#define NBM_IQCHAN_HPP
#include <complex>
#include <vector>

namespace nbm
{
  class IqChannel
  {
  public:
    static constexpr double OutRate = 48000.0;
    IqChannel (double fsIn, double centerHz, double dialHz);
    void setDial (double dialHz);              // cambia sintonia senza ricreare i filtri
    void setCenter (double centerHz);
    double dial () const {return dial_;}
    // ingresso: n campioni I/Q (ampiezza piena = 1.0); uscita: aggiunge campioni a 48 kHz
    void process (std::complex<float> const * x, int n, std::vector<short>& out);
    void setGain (double g) {gain_ = g;}
    bool inBand () const;                      // la sintonia cade dentro la banda dell'SDR
  private:
    void retune ();
    double fsIn_, center_, dial_;
    double gain_ {1.0};
    // NCO d'ingresso
    std::complex<double> nco_ {1.0, 0.0}, ncoStep_;
    long ncoCount_ {0};
    // stadio 1: FIR passa-basso e decimazione intera M
    int M_ {1};
    std::vector<float> h1_;
    std::vector<std::complex<float>> d1_;      // linea di ritardo (doppia, per lettura contigua)
    int d1pos_ {0}, phase_ {0};
    double fs1_;
    // stadio 2: ricampionamento frazionario fs1 -> 48000 (sinc a finestra) con passa-basso +-2400 Hz
    std::vector<std::complex<float>> buf2_;
    std::vector<float> h2_;                    // tabella polifase dello stadio 2: Phases x (2*Half2)
    double t2_ {0.0};                          // posizione di lettura in campioni di fs1
    double step2_;
    // NCO d'uscita (+2500 Hz)
    std::complex<double> out_ {1.0, 0.0}, outStep_;
    long outCount_ {0};
  };
}
#endif
