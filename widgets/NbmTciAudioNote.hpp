// NBMODES-IC8TEM - audio dal TCI con il collegamento TCI giu': un riquadro solo (GPLv3)
// IC8TEM-Claude (22/12, voce 521, IC8TEM: «con l'audio dal TCI e il TCI giù niente secondo riquadro "Nessun audio", solo
// "anche l'audio arriva dal TCI: torna da solo"»): il guasto e' uno solo e l'avviso «nessun audio» copriva quello vero. Qui
// ci sono la scelta (show) e l'aggiunta della frase nel riquadro del guasto. Solo regole: la prova e' test_nbm_tx_defer.
#ifndef NBM_TCI_AUDIO_NOTE_HPP
#define NBM_TCI_AUDIO_NOTE_HPP

#include <QLatin1String>
#include <QString>
#include <QStringList>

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
      bool faultShown {false};     // il riquadro rosso mostra gia' il guasto della radio o del TCI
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

    inline QString openMark () {return QStringLiteral ("<!--tciaudio-->");}
    inline QString shutMark () {return QStringLiteral ("<!--/tciaudio-->");}

    // uno dei titoli (gia' tradotti) in grassetto, come li scrive MainWindow::nbmShowError
    inline bool faultShown (QString const& html, QStringList const& titles)
    {
      for (auto const& t : titles)
        if (html.contains (QStringLiteral ("<b>%1</b>").arg (t.toHtmlEscaped ()))) return true;
      return false;
    }

    // la frase va sotto il guasto, prima dei collegamenti («Impostazioni», «chiudi»); una volta sola
    inline QString withNote (QString html, QString const& note)
    {
      if (html.contains (openMark ())) return html;
      auto const piece = openMark () + QStringLiteral ("<br>") + note.toHtmlEscaped () + QLatin1Char (' ') + shutMark ();
      int const links = html.indexOf (QLatin1String ("&nbsp;&nbsp;<a href="));
      return links < 0 ? html + piece : html.insert (links, piece);
    }

    inline QString withoutNote (QString html)
    {
      int const from = html.indexOf (openMark ());
      int const to = html.indexOf (shutMark ());
      return from < 0 || to < from ? html : html.remove (from, to + shutMark ().size () - from);
    }
  }
}

#endif
