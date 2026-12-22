#ifndef NBM_TX1_CHOICE_HPP__
#define NBM_TX1_CHOICE_HPP__
// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 658, IC8TEM per Felipe CE3SX: «al momento se lui preme esc dopo che si sia cliccato su tx1 (per
// superare e partire con tx2), in realtà ritorna l'uso di tx1. questo è il comportamento di jtdx che serve introdurre»):
// Tx1 si usa o si salta? Lo dice solo used (), per tutte le viste, i modi e la Multi Answer, come «SkipTx1» di JTDX: la
// scelta resta dopo Esc, Pulisci DX, un DX nuovo, la fine del QSO, il cambio di banda o di modo e il riavvio. Prima otto
// punti del programma accendevano Tx1 da soli, qualcuno senza guardare la scelta; e coi temi NBMODES un Tx1 saltato aveva lo
// stesso aspetto di uno acceso: il doppio clic dato «per saltarlo» lo rimetteva.

#include <QLineEdit>
#include <QString>
#include <QWidget>

#include "qt_helpers.hpp"

namespace nbm
{
  namespace tx1
  {
    struct Facts
    {
      bool wanted {true};           // scelta dell'operatore, salvata (Common/tx1State): falso = Tx1 saltato
      bool required {false};        // Hound, nominativo composto o non standard: senza Tx1 il QSO non parte
      bool contestReport {false};   // contest che partono dal rapporto (NA VHF, Field Day, RTTY, WW e ARRL Digi, Q65 Pile-up)
      bool contestLocator {false};  // EU VHF: si parte sempre dal Tx1
    };

    // Tx1 si usa adesso?
    inline bool used (Facts const& f)
    {
      if (f.contestReport) return false;
      return f.required || f.contestLocator || f.wanted;
    }

    // l'operatore puo' scegliere adesso? Se no la sua scelta non cambia, e torna a valere quando l'eccezione finisce
    inline bool canChoose (Facts const& f) {return !f.contestReport && !f.required && !f.contestLocator;}

    // Tx1 saltato si vede in ogni vista (pulsante e messaggio sono gli stessi widget dappertutto): «Tx1» barrato in ogni tema
    // (main_window_style_sheet), il messaggio col bordo tratteggiato nei temi NBMODES (NbmTheme.cpp, nbmSkipped) e, quando il
    // campo e' vuoto come dopo Esc, la parola «saltato»
    inline void show (QWidget * button, QLineEdit * message, bool skipped, QString const& word)
    {
      for (QWidget * w : {button, static_cast<QWidget *> (message)})
        {
          if (w->property ("nbmSkipped").toBool () == skipped) continue;
          // il cambio di stile rimette le misure del tema: restano quelle della vista (Vista 1024, compatta bassa)
          QSize const least = w->minimumSize (), most = w->maximumSize ();
          update_dynamic_property (w, "nbmSkipped", skipped);
          w->setMinimumSize (least);
          w->setMaximumSize (most);
        }
      message->setPlaceholderText (skipped ? word : QString {});
    }
  }
}
#endif
