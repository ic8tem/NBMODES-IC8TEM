// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_MSKMAP_ENGINE_HPP
#define NBM_MSKMAP_ENGINE_HPP
// IC8TEM-Claude (29/12, voce 820, IC8TEM: «un esecutivo a parte per msk144 che sia simile ad un map65 o al qmap, e che quindi mi
// mostri le decodifiche sulle altre frequenze fuori dalla freq di chiamata o sintonizzata al momento»): il motore di MSKMAP.
// Un flusso I/Q diviso in canali di 12 kHz, uno ogni 1000 Hz, e in ognuno la ricerca dei ping di msk144spd (lib/msk144spd.f90,
// di K9AN): stessi blocchi da 0,6 s ogni 0,3, stesse soglie, stesso ordine dei tentativi. Cambiano due cose:
//  - la correlazione col sincronismo si fa con le FFT, una trama alla volta: le medie di 2 e 3 trame sono somme di quelle gia'
//    fatte. I conti sono gli stessi, il lavoro molto meno. Il canale e' piu' largo (cerca a +-500 Hz) e un po' piu' di rumore entra
//    nel segnale al quadrato;
//  - le medie di 4, 5 e 7 trame di mskrtd si provano solo dove l'intero blocco, al quadrato, mostra i due toni.
// Un oggetto per processo e un thread alla volta: msk144decodeframe e packjt77 tengono il loro stato.
// Provato in tests/unit/mskmap/test_nbm_mskmap_engine.cpp; misure in docs/STUDIO-820-MSK144-BANDA-LARGA.md
#include <complex>
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace nbm
{
  namespace mskmap
  {
    struct Decode
    {
      double hz {0};                           // centro del segnale, scarto dal centro del flusso
      double from {0}, to {0};                 // secondi dall'inizio del flusso: il ping
      float db {0};                            // sul rumore in 2500 Hz
      int frames {1};                          // trame sommate
      std::string message;
    };

    // false = messaggio che nessuno puo' trasmettere: accanto a un nominativo ridotto a <...>, un nominativo lungo con uno spazio in mezzo
    // («<...> CUD6OXGJ CO», un ping letto male al banco). Nel dubbio e' true: non si perde niente
    bool possible (std::string const& message);

    class Engine
    {
    public:
      static int constexpr Block = 7168, Hop = 3584;   // campioni a 12 kHz
      struct Config
      {
        int ratio {8};                         // campionamento diviso 12000
        double low {-44000}, high {44000};     // centri dei segnali da cercare
        double step {1000};
        int tolerance {500};
        bool longAverages {true};
        float longThreshold {13};
      };

      explicit Engine (Config const&);
      ~Engine ();
      Engine (Engine const&) = delete;
      Engine& operator= (Engine const&) = delete;

      int blockSize () const;                  // campioni di un blocco e passo fra due blocchi, al campionamento del flusso
      int hopSize () const;
      int channels () const;
      void setLongAverages (bool);
      // un blocco che comincia a t secondi. Le decodifiche doppie dei canali vicini sono gia' unite
      std::vector<Decode> process (std::complex<float> const * samples, double t);
      // potenza dell'ultimo blocco divisa in n righe fra due frequenze
      std::vector<float> spectrum (double from, double to, int n) const;
      void restart ();                         // flusso interrotto: il rumore dei canali si rimisura

    private:
      struct Private;
      std::unique_ptr<Private> p_;
    };

    // Lo stesso ping esce da due o tre blocchi: qui diventa una riga sola. add torna l'indice della riga, e dice se e' nuova
    class PingList
    {
    public:
      struct Ping : Decode {int id {0}, blocks {1};};
      Ping const& add (Decode const&, bool * isNew);
      void restart () {last_.clear ();}        // un'altra banda; i numeri vanno avanti

    private:
      std::vector<Ping> last_;
      int next_ {0};
    };
  }
}

#endif
