// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 821, IC8TEM: «dove usi una EXTIO che si collega ad un SDR che viene dichiarato come sintonizzato
// sulla IF della radio, questo lo accerti nel popup iniziale»): conti puri per MAP65 e QMAP con l'SDR collegato all'uscita IF
// della radio e non all'antenna. Senza Qt, si provano in tests/unit/common/test_nbm_if_tap.cpp.
//
// L'SDR resta fermo attorno alla IF e la banda la sceglie la radio: al centro della IF c'e' sempre la frequenza che la radio
// riceve. IC8TEM, 29/12: «evidentemente lo stesso si muoverà con la sintonia della radio: non creiamo imbarazzi, ma seguiamo senza
// fare intoppi». Percio' qui niente ferma l'I/Q e niente chiede conferme: quello che non torna e' una riga da mostrare.
// L'oscillatore del transverter (LoMHz) da solo non basta: e' un numero fisso, mentre qui la differenza fra frequenza
// vera e frequenza dell'SDR cambia ogni volta che la radio si sposta, e con lo spettro invertito cambia anche il verso.
#ifndef NBM_IF_TAP_HPP
#define NBM_IF_TAP_HPP

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <vector>
#include "Audio/NbmIqOut.hpp"

namespace nbm
{
  namespace iftap
  {
    struct Tap
    {
      double ifHz {0};                 // 0 = l'SDR non e' sulla IF: niente di questo file si usa
      bool inverted {false};           // la radio converte con l'oscillatore sopra: in IF le frequenze vanno al contrario
      bool on () const {return ifHz > 0;}
    };

    // radioHz: frequenza vera che la radio riceve, quella che cade sul centro della IF
    inline double rfOf (Tap const& t, double radioHz, double sdrHz)
    {
      return radioHz + (t.inverted ? t.ifHz - sdrHz : sdrHz - t.ifHz);
    }
    inline double sdrOf (Tap const& t, double radioHz, double rfHz)
    {
      return t.ifHz + (t.inverted ? radioHz - rfHz : rfHz - radioHz);
    }

    // Raddrizza un flusso gia' centrato (l'uscita di IqOut): il coniugato specchia lo spettro attorno al centro
    inline void upright (Tap const& t, std::complex<float> * x, std::size_t n)
    {
      if (t.on () && t.inverted) for (std::size_t i = 0; i < n; ++i) x[i] = std::conj (x[i]);
    }

    // Quello che NBMODES sa della radio
    struct Radio
    {
      double shownHz {0};              // frequenza mostrata; 0 = non si sa
      double shiftHz {0};              // dove sta davvero la radio meno quella mostrata: transverter delle Impostazioni e Doppler
      double stationHz {0};            // la parte di shiftHz che e' il transverter delle Impostazioni
      double loHz {0};                 // transverter scritto solo nella finestra di MAP65 e QMAP
    };

    // Frequenza vera al centro della IF. Col transverter nelle Impostazioni quella mostrata e' gia' vera; scritto solo nella
    // finestra, si aggiunge se la radio sta dove lavora quel transverter (28 MHz per i 144, bandHz e' la banda della finestra).
    // Altrove la radio riceve per conto suo, e vale la sua frequenza. 0 = la radio non si sa dov'e'
    inline double radioRf (Radio const& r, double bandHz)
    {
      if (!(r.shownHz > 0)) return 0;
      double const rx = r.shownHz + r.shiftHz - r.stationHz;   // con la correzione Doppler che la radio ha davvero
      return r.loHz != 0 && bandHz > 0 && std::abs (r.shownHz - (bandHz - r.loHz)) < 3.0e6 ? rx + r.loHz : rx;
    }

    // Dove mettere l'SDR, una volta sola: dipende dalla IF e dal campionamento, mai dalla banda. Se c'e' spazio sta un po' di
    // lato, con la riga dello zero fuori dai 90 kHz di MAP65 e QMAP, come per gli altri ricevitori
    inline double sdrCentre (Tap const& t, double fs)
    {
      double c = t.ifHz;
      iqOutCenter (t.ifHz, fs, {}, c);
      return c > 0 ? c : t.ifHz;
    }

    // L'SDR fermo su sdrHz da' tutti i 92 kHz attorno alla IF?
    inline bool reaches (Tap const& t, double sdrHz, double fs)
    {
      return fs >= IqOut::OutRate && std::abs (sdrHz - t.ifHz) + IqOut::HalfBand <= 0.5 * fs;
    }

    // Il centro da dire a MAP65 e QMAP, in kHz interi: segue la radio da solo. Finche' la radio sta vicina al centro di prima lo si
    // tiene, e lo scarto lo recupera l'oscillatore di IqOut: le stazioni restano al loro posto, e quelle sentite prima e dopo nello
    // stesso minuto escono tutte giuste (e la correzione Doppler, che sposta la radio di continuo, non si vede). Se va piu' lontano
    // si dice subito il centro nuovo, e chi riceve toglie quello che ha del vecchio (LinradCentre). Con la manopola che gira al
    // piu' quattro volte al secondo: intanto, se la radio e' fuori da quello che si puo' recuperare, IqOut::inBand e' falso
    class Follower
    {
    public:
      static constexpr long long EveryMs = 250;
      static constexpr double KeepHz = 500.0;   // il centro e' in kHz interi: con meno, cambierebbe di continuo

      // da chiamare a ogni novita' e a ogni giro. radioHz 0 = non si sa piu': si resta all'ultima. errHz: quanto la correzione in
      // ppm sposta la IF. Lo scarto non esce mai dalla banda di piu' di KeepHz + errHz: IqOut::inBand lo deve permettere
      double follow (Tap const& t, double radioHz, double sdrHz, double fs, long long nowMs, double errHz = 0)
      {
        if (!(radioHz > 0)) return centre_;
        double const room = 0.5 * fs - IqOut::HalfBand - std::abs (sdrHz - t.ifHz) - std::abs (errHz);
        if (centre_ > 0 && std::abs (radioHz - centre_) <= std::max (KeepHz, std::min (5000.0, room))) return centre_;
        if (centre_ > 0 && nowMs >= changedMs_ && nowMs - changedMs_ < EveryMs) return centre_;
        changedMs_ = nowMs;
        return centre_ = LinradStream::roundCenter (radioHz);
      }
      double centre () const {return centre_;}

    private:
      double centre_ {0};
      long long changedMs_ {0};
    };

    // Mentre si trasmette la IF porta il proprio segnale e i suoi disturbi su qualsiasi banda: silenzio sempre, non solo
    // quando la TX cade nei 96 kHz (otherwise = txInOutput in NbmSdrCal.hpp)
    inline bool txMute (Tap const& t, bool paused, bool otherwise) {return paused && (t.on () || otherwise);}

    // ---------------------------------------------------------------- «accertare»
    // Righe per il popup e per lo stato, dalla piu' importante. Nessuna ferma niente

    enum class Item
    {
      CentreIsRadio,                   // questa DLL comanda la radio stessa: il suo centro non e' una IF
      RateTooLow,
      OutOfReach,                      // la DLL sta su una frequenza da cui la IF scritta non si riceve
      RadioSilent,                     // la radio non risponde (CAT): vale l'ultima frequenza, o quella scritta a mano
      RadioByHand,                     // frequenza scritta a mano: se la radio si sposta NBMODES non lo sa
      CentreUnread,                    // la DLL non dice la sua frequenza: non si puo' verificare
      CentreElsewhere,                 // sta da un'altra parte, ma la IF ci sta tutta: i conti usano la sua frequenza vera
      OthersOff,                       // ricezione principale, secondo canale e banda larga dall'SDR: lo sposterebbero, si spengono
      TxUnseen,                        // NBMODES non puo' sapere quando si trasmette: niente silenzio in TX
      Narrow,                          // si vede solo quello che passa dai filtri della radio
      CentreOk,                        // letto: sta dove NBMODES l'ha messo
      RadioOk                          // letto: la radio dice la sua frequenza
    };

    // Dov'e' attaccato il cavo, e se lo spettro e' invertito, lo dice l'operatore: dalla DLL si legge solo dove sta l'SDR
    struct Facts
    {
      Tap tap;
      double fs {0};
      bool centreIsRadio {false};      // extioCenterIsRadio, o una DLL vista muovere la radio (voci 806 e 810)
      bool open {false};               // aperto: prima della sua frequenza non si dice niente
      bool centreRead {false};         // detto dalla DLL (GetHWLO), non solo quello che le si e' chiesto
      double sdrHz {0};                // vale con centreRead
      bool byHand {false};             // radio «None», o MAP65 e QMAP aperti senza NBMODES
      bool radioAnswers {false};
      bool txKnown {false};
      bool othersOff {false};
    };

    inline std::vector<Item> check (Facts const& f)
    {
      std::vector<Item> v;
      if (!f.tap.on ()) return v;
      if (f.centreIsRadio) v.push_back (Item::CentreIsRadio);
      if (f.fs < IqOut::OutRate) v.push_back (Item::RateTooLow);
      else if (f.open)
        v.push_back (!f.centreRead || !(f.sdrHz > 0) ? Item::CentreUnread
                     : !reaches (f.tap, f.sdrHz, f.fs) ? Item::OutOfReach
                     : std::abs (f.sdrHz - sdrCentre (f.tap, f.fs)) < 10.0 ? Item::CentreOk : Item::CentreElsewhere);
      v.push_back (f.byHand ? Item::RadioByHand : f.radioAnswers ? Item::RadioOk : Item::RadioSilent);
      if (f.othersOff) v.push_back (Item::OthersOff);
      if (!f.txKnown) v.push_back (Item::TxUnseen);
      v.push_back (Item::Narrow);
      std::sort (v.begin (), v.end ());
      return v;
    }
  }
}

#endif
