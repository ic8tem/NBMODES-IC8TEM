// -*- Mode: C++ -*-
#ifndef NBM_SHOWN_HPP
#define NBM_SHOWN_HPP

#include <QVariant>
#include <QWidget>

// NBMODES-IC8TEM: "visibile" in senso logico. Alcuni controlli di WSJT-X stanno nella finestra
// "Altri comandi", che puo' essere chiusa: la logica guarda se il controllo e' stato nascosto per
// il modo in uso (setVisible(false)), non se la sua finestra e' aperta.
// IC8TEM-Claude (16/12, voci 405 e 420, IK3BNO e IK5AEQ): le viste compatta e JTDX nascondono la scheda dei comandi
// per far posto alla loro disposizione, non per il modo: Auto Seq, Solo CQ, CQ su altra frequenza, F Tol, T/R...
// restavano dentro la scheda nascosta e la logica li credeva spenti (Auto Seq fermo in compatta, CQ nnn che non
// cambiava frequenza). Un contenitore con la proprieta' «nbmHiddenByView» non conta: conta solo il controllo stesso
// e gli altri contenitori. La vista SWL invece nasconde la scheda per non trasmettere: li' la proprieta' resta falsa.
namespace nbm
{
  inline bool shown (QWidget const * w)
  {
    for (auto const * p = w; p; p = p->parentWidget ())
      {
        if (p->testAttribute (Qt::WA_WState_ExplicitShowHide) && p->testAttribute (Qt::WA_WState_Hidden)
            && !p->isWindow () && (p == w || !p->property ("nbmHiddenByView").toBool ()))
          return false;
        if (p->isWindow ()) break;
      }
    return true;
  }
}

#endif
