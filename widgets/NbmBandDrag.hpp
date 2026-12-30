// IC8TEM-Claude (20/12, voce 548, IK0LYL, messaggio vocale riferito da IC8TEM: sul Mac col monitor largo, «anche a tutto
// schermo, Attività di banda resta schiacciata sul lato sinistro e il separatore non la allarga»; sul portatile Windows la
// disposizione è giusta. Schermata della sua segnalazione del 20/12 09:22 UTC: finestra di 1920 px, Attività di banda
// circa 350 px, Frequenza RX e scheda dei comandi circa 1190 px).
//
// Perché: con la banda a tutta altezza la graduatoria di nbmFitMainArrangement sceglie la scheda dei comandi PIÙ LARGA
// che entra accanto ad Attività di banda alla sua larghezza minima (righe di 47 caratteri). Il minimo di quella scheda
// diventa il minimo della colonna destra del divisore, e Qt non lascia trascinare la maniglia oltre: Attività di banda
// non può crescere, e la larghezza trascinata (NBM/Layout/BandUserShare) non supera mai quel limite. Con lo stile nativo
// del Mac pulsanti, caselle e spaziature sono più larghi: la scheda più larga occupa quasi tutto lo spazio.
//
// Correzione: quando l'operatore spinge la maniglia contro il limite (la colonna destra è al suo minimo), la larghezza
// voluta si registra un passo oltre e la disposizione si rifà: nella graduatoria vincono prima le schede che lasciano
// ad Attività di banda la larghezza voluta (una scheda più compatta, se entra). Ogni spinta contro il limite ne prova
// una più compatta. Senza trascinare non cambia niente, su nessun sistema.
//
// Funzioni pure, provate in tests/unit/common/test_nbm_band_drag.cpp.
#ifndef NBM_BAND_DRAG_HPP
#define NBM_BAND_DRAG_HPP

#include <algorithm>

#include <QByteArray>
#include <QDataStream>
#include <QList>

namespace nbm
{
  namespace banddrag
  {
    // margine entro cui la colonna destra si considera ferma al suo minimo (px)
    constexpr int kAtLimitPx = 4;
    // quota massima che si registra (millesimi del divisore): la colonna destra non sparisce mai
    constexpr int kMaxShare = 900;

    // voce 819: larghezza scelta col mouse nella disposizione classica, in millesimi (una per la vista normale, una per la MSHV)
    inline char const * classicKey (bool mshv) {return mshv ? "NBM/Layout/MshvClassicBandShare" : "NBM/Layout/ClassicBandShare";}
    // la larghezza salvata dalle versioni prima della 1.18 e' gia' stata guardata
    inline char const * classicSeenKey () {return "NBM/Layout/ClassicBandSeen";}

    // voce 819: le due misure scritte da QSplitter::saveState (segno 0xff, versione, misure), senza passare dal divisore, che le
    // adatta subito alla finestra di quel momento. Vuota se i dati non sono quelli attesi
    inline QList<int> savedSizes (QByteArray const& state)
    {
      QDataStream in {state};
      qint32 marker = 0, version = 0;
      QList<int> sizes;
      in >> marker >> version;
      if (in.status () != QDataStream::Ok || marker != 0xff || version < 0 || version > 1) return {};
      in >> sizes;
      return in.status () == QDataStream::Ok && sizes.size () == 2 && sizes[0] >= 0 && sizes[1] >= 0 ? sizes : QList<int> {};
    }

    // la maniglia è contro il limite: la colonna destra (rightSize) è al suo minimo (rightMin)
    inline bool atLimit (int rightSize, int rightMin)
    {
      return rightMin > 0 && rightSize > 0 && rightSize <= rightMin + kAtLimitPx;
    }

    // passo di una spinta contro il limite: un ventesimo del divisore, almeno 40 px
    inline int step (int total)
    {
      return std::max (40, total / 20);
    }

    // quota (millesimi del divisore) da registrare dopo un trascinamento: quella vera, oppure, contro il limite, un passo
    // oltre (fino a kMaxShare). 0 se le misure non hanno senso.
    inline int share (int bandSize, int rightSize, int rightMin)
    {
      int const total = bandSize + rightSize;
      if (bandSize <= 0 || rightSize <= 0 || total <= 0) return 0;
      int const want = atLimit (rightSize, rightMin) ? bandSize + step (total) : bandSize;
      return std::min (kMaxShare, std::max (1, int (static_cast<long long> (want) * 1000 / total)));
    }

    // larghezza di Attività di banda voluta dall'operatore, in px, data la quota registrata e la larghezza disponibile
    // per banda e colonna destra; 0 se l'operatore non ha trascinato
    inline int userBand (int share, int total)
    {
      if (share <= 0 || total <= 0) return 0;
      return int (static_cast<long long> (std::min (share, 1000)) * total / 1000);
    }

    // nella graduatoria si cerca prima una scheda che lasci all'operatore la sua larghezza solo se è più di quella che la
    // scelta di sempre già dà (bandGood: righe con pallino e paese)
    inline bool wantsMore (int userBandPx, int bandGoodPx)
    {
      return userBandPx > bandGoodPx;
    }
  }
}

#endif
