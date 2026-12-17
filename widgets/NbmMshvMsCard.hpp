// NBMODES-IC8TEM - scheda dei comandi compatta nella vista MSHV con i modi meteor scatter (GPLv3)
// IC8TEM-Claude (9/12, voce 95, IC8TEM: «ti devo chiedere un ridimensionamento della finestra per msk144 con stile
// mshv: troppo spazio perso»). Nella vista MSHV, con MSK144/FSK441/JTMS/ISCAT, la scheda dei comandi perdeva spazio:
// Tx1-Tx6 lunghi tutta la riga per messaggi di 20 caratteri e i comandi (F Tol, Rx, Rapporto, T/R, Auto Seq, Log
// QSO...) su righe proprie sotto, con la meta' destra vuota. Qui:
//  - i comandi passano a destra di Tx1-Tx6, nella stessa riga del riquadro DX (prima stavano sotto);
//  - Tx1-Tx6 larghi quanto un messaggio MS tipico («SM7WW/P IC8FAX R-03»);
//  - «Genera messaggi standard» scende nell'ultima riga dei comandi (la piu' corta), cosi' le righe sono pari;
//  - i doppioni della fascia in alto (nome della radio) si nascondono;
//  - le etichette allineate in colonna (F Tol, Sottomodo, Deriva) tornano larghe quanto il loro testo: nella riga
//    unica dei comandi l'allineamento non serve e lasciava un buco di circa 120 px dopo «F Tol».
// Si spostano solo widget fra layout dello stesso albero: segnali, nomi e valori restano quelli di prima. Uscendo
// ogni pezzo torna al suo posto con le sue misure. Parte pura, provata da test_nbm_mshv_ms_card.
#ifndef NBM_MSHV_MS_CARD_HPP
#define NBM_MSHV_MS_CARD_HPP

#include <QBoxLayout>
#include <QFontMetrics>
#include <QLineEdit>
#include <QList>
#include <QPointer>
#include <QStyle>
#include <QStyleOptionFrame>
#include <QWidget>

#include <algorithm>

namespace nbm
{
  // comandi a destra di Tx1-Tx6? need = larghezza minima della scheda in quella forma (0 = non ancora misurata:
  // si prova); per entrare servono 24 px di margine, per restare no (niente avanti e indietro al bordo)
  inline bool mshvMsWantSide (bool eligible, bool sideNow, int avail, int need, int margin = 24)
  {
    if (!eligible) return false;
    if (need <= 0) return true;
    return sideNow ? avail >= need : avail >= need + margin;
  }

  // IC8TEM-Claude (17/12, voce 415, IC8FAX: «vista mshv non rientra da altri modi verso msk144»): con i comandi a
  // destra la misura della scheda puo' restare sotto il minimo vero che Qt le da' dopo (registro: misurata 1492 px,
  // ora 1661 px, con 1553 px disponibili). La larghezza che serve e' la misura piu' piccola (fra le compattazioni)
  // piu' quello che manca alla forma in uso: measuredNow = misura della forma in uso, realNow = il suo minimo vero
  inline int mshvMsSideNeed (int measuredMin, int measuredNow, int realNow)
  {
    if (measuredMin <= 0) return measuredMin;
    int const missing = measuredNow > 0 && realNow > measuredNow ? realNow - measuredNow : 0;
    return measuredMin + missing;
  }

  // altezza di ciascuno dei due display MS (Periodo intero, Periodo precedente) dentro la finestra: 112 px come prima
  // fino a 900 px di finestra, poi una parte dello spazio guadagnato dalla scheda, fino a 144 px a 1080
  inline int mshvMsPanelHeight (int windowH)
  {
    if (windowH <= 900) return 112;
    if (windowH >= 1080) return 144;
    return 112 + (windowH - 900) * 32 / 180;
  }

  // larghezza di un campo Tx con un messaggio MS tipico intero, cornice dello stile compresa
  inline int mshvMsTxFieldWidth (QLineEdit const * e)
  {
    if (!e) return 160;
    QString const sample = QStringLiteral ("SM7WW IC8FAX R-03");
    int const textW = QFontMetrics {e->font ()}.horizontalAdvance (sample);
    QStyleOptionFrame opt;
    opt.initFrom (e);
    opt.lineWidth = e->hasFrame () ? e->style ()->pixelMetric (QStyle::PM_DefaultFrameWidth, &opt, e) : 0;
    opt.midLineWidth = 0;
    QMargins const tm = e->textMargins ();
    int const styled = e->style ()->sizeFromContents (QStyle::CT_LineEdit, &opt,
                           QSize {textW + 4 + tm.left () + tm.right () + 1, e->fontMetrics ().height ()}, e).width ();
    return std::max (styled, textW + 24);
  }

  struct MshvMsCard
  {
    QPointer<QBoxLayout> row;          // riga del riquadro DX e di Tx1-Tx6 (nbmQsoInfoRow)
    QPointer<QWidget> stack;           // pila delle pagine con Tx1-Tx6: i comandi vanno subito dopo
    QPointer<QBoxLayout> upper;        // colonna della parte alta della scheda (dove stanno i comandi di solito)
    QPointer<QWidget> commands;        // i comandi (F Tol, Rx, Rapporto, T/R, Auto Seq, Log QSO, BP, Menu'...)
    QPointer<QBoxLayout> row2;         // riga di Auto Seq, Genera messaggi standard, Log QSO...
    QPointer<QBoxLayout> row3;         // riga di CQ/73, BP, Menu', Watchdog
    QPointer<QWidget> moveDown;        // Genera messaggi standard
    QList<QPointer<QWidget>> fields;   // Tx1-Tx6
    QList<QPointer<QWidget>> hide;     // doppioni della fascia in alto
    QList<QPointer<QWidget>> loose;    // etichette con una larghezza minima di allineamento: minimo 0
    bool side {false};
    // misure di prima, per tornare indietro
    int upperAt {-1};
    int upperStretch {0};
    int stackStretch {1};
    int row2At {-1};
    QList<int> fieldMin;
    QList<bool> wasHidden;
    QList<int> looseMin;
  };

  inline void setMshvMsSide (MshvMsCard & c, bool on, int fieldW)
  {
    if (c.side == on || !c.row || !c.stack || !c.upper || !c.commands) return;
    QWidget * const cmd = c.commands.data ();
    bool const cmdShown = !cmd->isHidden ();
    if (on)
      {
        c.upperAt = c.upper->indexOf (cmd);
        c.upperStretch = c.upperAt >= 0 ? c.upper->stretch (c.upperAt) : 0;
        c.upper->removeWidget (cmd);
        int const at = c.row->indexOf (c.stack);
        c.stackStretch = at >= 0 ? c.row->stretch (at) : 1;
        if (at >= 0) c.row->setStretch (at, 0);
        c.row->insertWidget (at + 1, cmd, 1, Qt::AlignTop);
        if (c.row2 && c.row3 && c.moveDown && c.row2->indexOf (c.moveDown) >= 0)
          {
            c.row2At = c.row2->indexOf (c.moveDown);
            c.row2->removeWidget (c.moveDown);
            c.row3->insertWidget (0, c.moveDown);
          }
        c.fieldMin.clear ();
        for (auto const& f : c.fields)
          {
            c.fieldMin << (f ? f->minimumWidth () : 0);
            if (f) f->setFixedWidth (fieldW);
          }
        c.looseMin.clear ();
        for (auto const& l : c.loose)
          {
            c.looseMin << (l ? l->minimumWidth () : 0);
            if (l) l->setMinimumWidth (0);
          }
        c.wasHidden.clear ();
        for (auto const& h : c.hide)
          {
            c.wasHidden << (h ? h->isHidden () : true);
            if (h) h->hide ();
          }
      }
    else
      {
        c.row->removeWidget (cmd);
        int const at = c.row->indexOf (c.stack);
        if (at >= 0) c.row->setStretch (at, c.stackStretch);
        int const back = c.upperAt >= 0 && c.upperAt <= c.upper->count () ? c.upperAt : std::min (1, c.upper->count ());
        c.upper->insertWidget (back, cmd, c.upperStretch);
        if (c.row2 && c.row3 && c.moveDown && c.row3->indexOf (c.moveDown) >= 0)
          {
            c.row3->removeWidget (c.moveDown);
            c.row2->insertWidget (c.row2At >= 0 && c.row2At <= c.row2->count () ? c.row2At : 0, c.moveDown);
          }
        for (int i = 0; i < c.fields.size (); ++i)
          if (auto * f = c.fields[i].data ())
            {
              f->setMaximumWidth (QWIDGETSIZE_MAX);
              f->setMinimumWidth (i < c.fieldMin.size () ? c.fieldMin[i] : 0);
            }
        for (int i = 0; i < c.loose.size (); ++i)
          if (auto * l = c.loose[i].data ()) l->setMinimumWidth (i < c.looseMin.size () ? c.looseMin[i] : 0);
        for (int i = 0; i < c.hide.size (); ++i)
          if (auto * h = c.hide[i].data ()) h->setVisible (!(i < c.wasHidden.size () ? c.wasHidden[i] : false));
      }
    cmd->setVisible (cmdShown);   // il cambio di genitore lo nasconde
    c.side = on;
  }
}

#endif
