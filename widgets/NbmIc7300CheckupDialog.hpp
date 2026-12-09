// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_IC7300_CHECKUP_DIALOG_HPP
#define NBM_IC7300_CHECKUP_DIALOG_HPP

// NBMODES-IC8TEM, voce 102 (1.7.1): finestra «Collaudo guidato IC-7300 (HF)», a passi.
// Non comanda la radio e non trasmette: mostra cosa fare, l'esito atteso e raccoglie Riuscito / Non riuscito / Salta
// con una nota; alla fine salva un rapporto di testo nella cartella dei log. Logica in NbmIc7300Checkup.hpp.

#include <functional>
#include <QString>

class QMenu;
class QWidget;

namespace nbm
{
  // Aggiunge la voce al menu Strumenti. logDir restituisce la cartella dei log (letta all'apertura).
  void installIc7300Checkup (QMenu * tools, QWidget * parent, std::function<QString ()> logDir,
                             QString const& programVersion);
}

#endif
