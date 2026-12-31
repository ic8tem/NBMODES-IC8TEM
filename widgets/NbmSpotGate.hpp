// NBMODES-IC8TEM - quando la frequenza di uno spot e' vera (GPLv3)
// IC8TEM-Claude (22/12, voce 579, registro di IK0NHT del 19/12): 169 spot mandati a PSK Reporter su 3,573 MHz, la
// frequenza ricordata dalla volta prima, mentre la radio non aveva mai risposto. «Radio attiva» e' vero gia' durante
// ogni tentativo di collegamento, e lo stato in cache diventa «in linea» con il primo comando mandato, anche se la radio
// non risponde. Qui le due regole, senza finestra ne' radio. Le prove sono in test_nbm_spot_gate.
#ifndef NBM_SPOT_GATE_HPP
#define NBM_SPOT_GATE_HPP

#include <QString>
#include <QtGlobal>

#include "Radio.hpp"

namespace nbm
{
  namespace spotgate
  {
    // Adesso si sa su che frequenza e' la radio?
    //  - active: radio aperta (o in apertura). Chiusa: mai spot, come sempre;
    //  - manual: radio «None», la frequenza la sceglie l'operatore (voce 448): vale sempre, come prima;
    //  - answered: la radio ha dato una frequenza da quando e' stata aperta;
    //  - stuck: il thread della radio e' fermo nel driver (voce 479): la banda scelta non e' arrivata alla radio.
    inline bool rigFrequencyKnown (bool active, bool manual, bool answered, bool stuck)
    {
      return active && (manual || (answered && !stuck));
    }

    // IC8TEM-Claude (22/12, voce 596): la frequenza a video e' quella vera della radio, adesso?
    //  - known: rigFrequencyKnown qui sopra; manual: radio «None»;
    //  - listenOnly: copia in solo ascolto (voce 485): risponde la radio finta aperta al posto di quella vera (145 MHz),
    //    l'audio invece e' della radio vera: mai spot;
    //  - linkDown: collegamento TCI caduto (voce 485): la radio risulta aperta e aveva risposto, ma intanto puo' cambiare;
    //  - pending: frequenza chiesta e non ancora accettata dalla radio (voce 479, recupero).
    inline bool dialTrue (bool known, bool manual, bool listenOnly, bool linkDown, bool pending)
    {
      return known && !listenOnly && !linkDown && (manual || !pending);
    }

    // IC8TEM-Claude (22/12, voce 596): ascolto a banda larga. Di solito la frequenza e' quella della sorgente SDR e non
    // c'entra col CAT; con l'I/Q diretto dell'IC-7610 invece il centro e' il Main della radio, che NBMODES sa solo dal
    // CAT: serve la frequenza vera, e da abbastanza tempo da coprire tutto il periodo decodificato
    inline bool wideDialTrue (bool centreFromCat, bool dialTrue, bool longEnough)
    {
      return !centreFromCat || (dialTrue && longEnough);
    }

    // IC8TEM-Claude (31/12, voce 872, IC8TEM: «ricezione da KiwiSDR: niente spot a PSK Reporter»): l'ha sentita l'antenna del
    // KiwiSDR, spesso in un altro continente, e lo spot la metterebbe nel mio quadrato. hears: la riceve lui adesso; sinceMs: da
    // quanto non la riceve piu' (-1 = mai): la decodifica del suo ultimo periodo puo' arrivare a radio gia' tornata
    inline bool isKiwi (QString const& backend) {return backend.startsWith (QLatin1String ("kiwisdr"));}

    inline bool heardElsewhere (QString const& backend, bool hears, qint64 sinceMs, qint64 periodMs)
    {
      return (hears && isKiwi (backend)) || (sinceMs >= 0 && sinceMs < 2 * periodMs);
    }

    // La frequenza del periodo decodificato era vera? La radio puo' rispondere a meta' periodo, e NBMODES puo' riportarla
    // subito sulla frequenza ricordata: la decodifica porta 3,573 ma l'audio veniva dai 40 m. Serve quindi sapere da
    // quanto la radio risponde, non solo se risponde adesso. Tempi in ms, da un orologio che non salta.
    class PeriodWatch
    {
    public:
      // una volta al secondo. Vero quando la frequenza diventa nota (la radio ha appena risposto)
      bool tick (bool known, bool manual, qint64 now, qint64 periodMs, Radio::Frequency period, Radio::Frequency rx)
      {
        bool const became = known && !known_;
        if (became) since_ = now;
        known_ = known;
        if (!known) periodKnown_ = false;   // persa senza chiusura (driver fermo): si riparte da capo
        manual_ = manual;
        // la frequenza ricordata era quella giusta: dopo un periodo intero con la radio che risponde vale anche lei
        // (se cambia, la conferma arriva con il cambio: capture)
        if (known_ && !periodKnown_ && period == rx && (manual_ || now - since_ >= periodMs)) periodKnown_ = true;
        return became;
      }
      void closed () {known_ = periodKnown_ = false;}

      // la frequenza presa adesso e' vera per l'audio di questo periodo? Almeno meta' periodo con la radio che risponde
      bool capture (qint64 now, qint64 periodMs) const {return known_ && (manual_ || now - since_ >= periodMs / 2);}

      void setPeriodKnown (bool on) {periodKnown_ = on;}
      bool periodKnown () const {return periodKnown_;}

    private:
      bool known_ {false};
      bool manual_ {false};
      bool periodKnown_ {false};
      qint64 since_ {0};
    };
  }
}

#endif
