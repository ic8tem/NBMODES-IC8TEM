// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (S1-S7, venerdi' doppio ascolto): canalizzatore I/Q comune a tutte le sorgenti SDR.
// Da un flusso I/Q complesso a frequenza fsIn, centrato su centerHz, ricava l'audio USB a 48 kHz
// (mono, int16) di un ricevitore sintonizzato su dialHz: banda audio circa 100-4900 Hz.
// Piu' canali possono leggere lo stesso flusso (es. 144.360 MSK144 e 144.370 FSK441).
#ifndef NBM_IQCHAN_HPP
#define NBM_IQCHAN_HPP
#include <complex>
#include <memory>
#include <vector>

namespace nbm
{
  class IqChannel
  {
  public:
    static constexpr double OutRate = 48000.0;
    // IC8TEM-Claude (13/12, voce 380, IC8TEM: «per trattare il discorso di tci a 96khz»): uscita diretta a 12 kHz per
    // il secondo canale e i canali larghi (i loro decoder vogliono 12 kHz). Prima si faceva sempre 48 kHz e poi si
    // teneva 1 campione su 4 senza filtro: lo stadio 2 calcolava 4 volte i campioni che servivano e il passa-basso,
    // largo (48 coefficienti), lasciava passare la banda 6-6,3 kHz che si ripiegava sotto i 6 kHz. A 12 kHz lo stadio 2
    // fa un quarto delle uscite con un filtro lungo il doppio (96 coefficienti, transizione meta'), e col TCI (fs1 sempre
    // 24 kHz) e' una decimazione intera per 2 con una sola fase. Idea dello Slicer di JTSkimmer (VE3NEA), riscritta qui.
    static constexpr double OutRate12 = 12000.0;
    IqChannel (double fsIn, double centerHz, double dialHz, double outRate = OutRate);
    double outRate () const {return outRate_;}
    void setDial (double dialHz);              // cambia sintonia senza ricreare i filtri
    void setCenter (double centerHz);
    double dial () const {return dial_;}
    // ingresso: n campioni I/Q (ampiezza piena = 1.0); uscita: aggiunge campioni a outRate() (48 o 12 kHz)
    void process (std::complex<float> const * x, int n, std::vector<short>& out);
    void setGain (double g) {gain_ = g;}
    bool inBand () const;                      // la sintonia cade dentro la banda dell'SDR
  private:
    void retune ();
    double fsIn_, center_, dial_;
    double outRate_;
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
    // stadio 2: ricampionamento frazionario fs1 -> outRate (sinc a finestra) con passa-basso +-2450 Hz
    std::vector<std::complex<float>> buf2_;
    int half2_;                                // semiampiezza del sinc (campioni di fs1): 24 a 48 kHz, 48 a 12 kHz
    int phases_;                               // fasi frazionarie: 512, o 1 se fs1/outRate e' intero (TCI a 12 kHz)
    // tabella polifase phases_ x (2*half2_), in comune fra i canali con gli stessi parametri (voce 380: con «Riempi»
    // 15 canali larghi avevano 15 copie uguali)
    std::shared_ptr<std::vector<float> const> h2_;
    double t2_ {0.0};                          // posizione di lettura in campioni di fs1
    double step2_;
    // NCO d'uscita (+2500 Hz)
    std::complex<double> out_ {1.0, 0.0}, outStep_;
    long outCount_ {0};
  };
}
#endif
