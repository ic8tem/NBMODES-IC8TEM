// NBMODES-IC8TEM - audio dal TCI con il collegamento TCI giu': un riquadro solo (GPLv3)
// IC8TEM-Claude (22/12, voce 521, IC8TEM: «con l'audio dal TCI e il TCI giù niente secondo riquadro "Nessun audio", solo
// "anche l'audio arriva dal TCI: torna da solo"»): il guasto e' uno solo e l'avviso «nessun audio» copriva quello vero. Qui
// ci sono la scelta (show) e la frase da aggiungere all'avviso del guasto (elenco della voce 594). Solo regole: la prova e' test_nbm_tx_defer.
#ifndef NBM_TCI_AUDIO_NOTE_HPP
#define NBM_TCI_AUDIO_NOTE_HPP

#include <QLatin1String>
#include <QString>

#include "widgets/NbmAlerts.hpp"

namespace nbm
{
  namespace tciaudio
  {
    struct Inputs
    {
      bool stalled {false};        // nessun blocco audio da piu' di 5 s (nbm::audiostall)
      bool tciAudio {false};       // l'audio di ricezione arriva dal TCI
      bool faultKnown {false};     // collegamento TCI dato per perso, o radio in riconnessione
      bool rigOnline {false};      // la radio (il TCI) risponde
      bool faultShown {false};     // il guasto della radio o del TCI e' gia' nell'elenco degli avvisi
    };

    enum class Show
    {
      Nothing,    // l'audio c'e'
      Warning,    // «nessun audio», come sempre
      Note        // solo la frase in piu' nel riquadro del guasto (se l'operatore l'ha chiuso, niente)
    };

    inline bool linkDown (Inputs const& in) {return in.tciAudio && (in.faultKnown || !in.rigOnline);}

    inline Show show (Inputs const& in)
    {
      if (!in.stalled) return Show::Nothing;
      if (!linkDown (in)) return Show::Warning;   // scheda audio, SDR, o TCI vivo con l'audio fermo
      // radio non collegata ma nessuno l'ha ancora detto: senza «nessun audio» l'operatore non saprebbe niente
      return in.faultKnown || in.faultShown ? Show::Note : Show::Warning;
    }

    // gli avvisi della voce 594 che sono il guasto della radio o del TCI
    inline bool isFault (QString const& key)
    {
      return key == QLatin1String ("cat") || key == QLatin1String ("catstuck") || key == QLatin1String ("tci");
    }

    // in elenco, anche se l'operatore l'ha chiuso
    inline bool faultListed (nbm::alerts::List const& alerts)
    {
      return alerts.has (QStringLiteral ("cat")) || alerts.has (QStringLiteral ("catstuck")) || alerts.has (QStringLiteral ("tci"));
    }

    // la frase sotto il testo del guasto; gli altri avvisi restano come sono
    inline QString withNote (QString const& key, QString const& text, QString const& note)
    {
      return note.isEmpty () || !isFault (key) ? text : text + QLatin1Char ('\n') + note;
    }
  }
}

#endif
