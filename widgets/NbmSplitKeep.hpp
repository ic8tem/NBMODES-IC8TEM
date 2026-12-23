#ifndef NBM_SPLIT_KEEP_HPP
#define NBM_SPLIT_KEEP_HPP

// IC8TEM-Claude (23/12, voce 678): misure del divisore delle decodifiche che l'operatore ha nella vista normale, tenute da
// parte mentre e' accesa un'altra vista (compatta, MSHV, JTDX). Regole pure, prova test_nbm_split_keep:
//  - partendo gia' in un'altra vista le misure sullo schermo sono quelle provvisorie dell'avvio: non si annotano, quelle
//    vere sono ancora nelle impostazioni (MainSplitV2) e si rimettono al primo giro nella vista normale;
//  - passando da una vista a un'altra valgono quelle annotate entrando nella prima, non quelle della vista lasciata.

#include <QList>

#include <initializer_list>

namespace nbm
{
  namespace splitkeep
  {
    struct Kept
    {
      QList<int> sizes;
      bool right {false};          // disposizione a cui valgono (Attivita' di banda a tutta altezza)
      bool viaView {false};        // vista accesa quando le impostazioni non erano ancora state lette

      bool valid () const {return sizes.size () == 2 && sizes[0] > 0 && sizes[1] > 0;}
      bool set () const {return viaView || valid ();}
      void clear () {*this = Kept {};}
    };

    // restored: le misure salvate sono gia' tornate sul divisore; now: quelle sullo schermo; others: annotate dalle altre
    // viste e non ancora rimesse (si svuotano: da qui le tiene la vista nuova)
    inline Kept entering (bool restored, Kept const& now, std::initializer_list<Kept *> others)
    {
      Kept r;
      for (auto * o : others)
        if (o && o->set ())
          {
            if (!r.set ()) r = *o;
            o->clear ();
          }
      if (r.set ()) return r;
      if (restored) return now;
      r.viaView = true;
      return r;
    }
  }
}

#endif
