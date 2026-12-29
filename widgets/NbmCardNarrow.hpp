// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_CARD_NARROW_HPP
#define NBM_CARD_NARROW_HPP

// IC8TEM-Claude (11/12, voce 320, IC8TEM: «vedi la linea rossa? mi serve stringere!», schermata della 1.9.0 a tutto
// schermo, 1630 px, vista normale; risposta alla domanda: «(a) finestra piu' stretta»). La scheda dei comandi della
// vista normale chiedeva almeno 858 px (877 in inglese): frequenza/orologio, Tx1-Tx6 e la colonna dei volumi su una
// riga sola (811 px), e sotto la riga Auto Seq / Genera messaggi standard / Macro / Log QSO / Cancella / Ignora
// (688 px anche «stretta») e quella dei parametri Tx Hz / frecce / Rx Hz / Rapporto (circa 600 px). Con la colonna
// Stato a destra, sotto circa 1220 px di finestra la scheda scorreva di lato e i pulsanti finivano fuori vista.
// La compattazione 4 della scheda (nbmSetCardCompact) sposta i volumi sotto Tx1-Tx6 e manda a capo queste due righe;
// qui ci sono i pezzi che non dipendono da MainWindow, cosi' si provano da soli (test_nbm_card_narrow):
//  - splitRow: i pulsanti dopo «Genera messaggi standard» su una seconda riga e ritorno, sempre nello stesso ordine;
//  - regridForm: la griglia dei parametri del modo (una riga sola) su due righe e ritorno;
//  - clipped: elenco dei testi e pulsanti visibili piu' stretti del loro minimo o fuori dalla parte visibile.
// Si spostano soltanto i widget fra i layout: segnali, nomi, valori e visibilita' restano quelli di prima.

#include <QAbstractButton>
#include <QAbstractSpinBox>
#include <QBoxLayout>
#include <QComboBox>
#include <QGridLayout>
#include <QLabel>
#include <QLayoutItem>
#include <QLineEdit>
#include <QList>
#include <QRect>
#include <QStringList>
#include <QVariant>
#include <QVariantList>
#include <QWidget>

#include <algorithm>
#include <tuple>
#include <vector>

namespace nbm
{
  namespace card
  {
    // posto prima del riempitivo finale della riga (le righe dei comandi finiscono con addStretch)
    inline int beforeTrailingStretch (QBoxLayout * row)
    {
      if (!row) return 0;
      int at = row->count ();
      while (at > 0 && row->itemAt (at - 1)->spacerItem ()) --at;
      return at;
    }

    // Pulsanti della riga dei comandi (order: nell'ordine della riga) su una seconda riga (on) o di nuovo nella
    // prima, subito dopo anchor («Genera messaggi standard»). Si muovono solo i widget che stanno gia' in una delle
    // due righe: quelli prestati ad altre viste (vista compatta, JTDX) restano dove sono. L'ordine e' sempre quello
    // di order, anche se una vista ha rimesso un widget nella riga sbagliata o al posto sbagliato.
    // Ritorna vero se ha spostato qualcosa.
    inline bool splitRow (QBoxLayout * row, QBoxLayout * row2, QWidget * anchor, QList<QWidget *> const& order, bool on)
    {
      if (!row || !row2) return false;
      QList<QWidget *> mine;
      for (auto * w : order)
        if (w && (row->indexOf (w) >= 0 || row2->indexOf (w) >= 0)) mine << w;
      if (mine.isEmpty ()) return false;
      // gia' a posto? (niente invalidate a vuoto: nbmFitMainArrangement passa di qui molte volte)
      auto inPlace = [&] {
          QBoxLayout * const dst = on ? row2 : row;
          // senza anchor nella riga (prestato alla vista JTDX o alla scheda MS di lato) basta l'ordine di seguito,
          // come li rimette il ritorno qui sotto: altrimenti ogni misura li toglierebbe e rimetterebbe a vuoto
          int at = on || !anchor ? -1 : dst->indexOf (anchor);
          for (auto * w : mine)
            {
              int const i = dst->indexOf (w);
              if (i < 0 || (at >= 0 && i != at + 1)) return false;
              at = i;
            }
          return true;
        };
      if (inPlace ()) return false;
      for (auto * w : mine)
        {
          row->removeWidget (w);
          row2->removeWidget (w);
        }
      if (on)
        {
          int at = beforeTrailingStretch (row2);
          for (auto * w : mine) row2->insertWidget (at++, w);
        }
      else
        {
          int const a = anchor ? row->indexOf (anchor) : -1;
          int at = a >= 0 ? a + 1 : beforeTrailingStretch (row);
          for (auto * w : mine) row->insertWidget (at++, w);
        }
      row->invalidate ();
      row2->invalidate ();
      return true;
    }

    // IC8TEM-Claude (11/12, voce 321, revisione dell'unione 1.10.0 con la voce 350): un gruppo intero della riga (la
    // riga «Tx CQ nnn / Tx CQ / Rientro CQ» con SWL, Best S+P...) su una seconda riga (on) o di nuovo nella prima, al
    // posto home. In MSK144 quel gruppo e' acceso e la riga 1 arrivava a circa 800 px: la scheda stretta scorreva di
    // lato a 1024 px proprio nel modo di IC8TEM. In FT8 e' nascosto e non occupa nulla in nessuna delle due righe.
    // Ritorna vero se ha spostato qualcosa.
    inline bool moveItem (QBoxLayout * row, QBoxLayout * row2, QLayoutItem * item, int home, bool on)
    {
      if (!row || !row2 || !item) return false;
      int const inRow = row->indexOf (item);
      int const inRow2 = row2->indexOf (item);
      if (inRow < 0 && inRow2 < 0) return false;   // prestato altrove: resta dov'e'
      if (on ? inRow2 >= 0 : inRow >= 0) return false;
      QBoxLayout * const from = on ? row : row2;
      QBoxLayout * const to = on ? row2 : row;
      int const at = on ? beforeTrailingStretch (row2) : std::max (0, std::min (home, beforeTrailingStretch (row)));
      from->removeItem (item);
      // un layout prende come genitore la riga nuova (come volTxGrp): removeItem lo lascia senza, e senza genitore
      // nbmMeasureMinWidth (findChildren) non ne butterebbe le misure in cache (revisione)
      if (auto * l = item->layout ())
        {
          l->setParent (nullptr);
          to->insertLayout (at, l);
        }
      else to->insertItem (at, item);
      row->invalidate ();
      row2->invalidate ();
      return true;
    }

    // IC8TEM-Claude (22/12, voce 554, IW1ACL: «troppo spazio perso nella gui principale»): larghezza che serve a una voce
    // perche' si legga tutta (0 se nascosta): per i widget la misura preferita e non la minima, che per «Ignora» e' 0 (politica
    // Ignored) e per le tendine e' piu' corta del testo
    inline int itemNeed (QLayoutItem * it)
    {
      if (!it || it->isEmpty ()) return 0;
      if (auto * w = it->widget ())
        return std::min (std::max (w->minimumWidth (), std::max (w->sizeHint ().width (), w->minimumSizeHint ().width ())), w->maximumWidth ());
      if (auto * b = qobject_cast<QBoxLayout *> (it->layout ()))
        {
          bool const across = b->direction () == QBoxLayout::LeftToRight || b->direction () == QBoxLayout::RightToLeft;
          int need = 0, n = 0;
          for (int i = 0; i < b->count (); ++i)
            if (int const w = itemNeed (b->itemAt (i)))
              {
                need = across ? need + w : std::max (need, w);
                ++n;
              }
          return need + (across ? std::max (0, b->spacing ()) * std::max (0, n - 1) : 0);
        }
      return it->sizeHint ().width ();
    }

    // larghezza che serve alla griglia dei parametri del modo su una riga o su due (regridForm con lo stesso splitAt),
    // senza spostare niente: le due righe hanno le colonne in comune, le voci nascoste non contano
    inline int formNeed (QGridLayout * g, bool twoRows, int splitAt)
    {
      if (!g) return 0;
      struct Cell {int r; int c; int w;};
      std::vector<Cell> cells;
      bool two = false;
      for (int i = 0; i < g->count (); ++i)
        {
          int r = 0, c = 0, rs = 1, cs = 1;
          g->getItemPosition (i, &r, &c, &rs, &cs);
          cells.push_back ({r, c, itemNeed (g->itemAt (i))});
          two = two || r > 0;
        }
      std::sort (cells.begin (), cells.end (), [] (Cell const& a, Cell const& b) {return std::tie (a.r, a.c) < std::tie (b.r, b.c);});
      std::vector<int> rows[2];
      for (int k = 0; k < int (cells.size ()); ++k)
        if (cells[k].w > 0) rows[two ? std::min (1, cells[k].r) : k < splitAt ? 0 : 1].push_back (cells[k].w);
      if (!twoRows)
        {
          rows[0].insert (rows[0].end (), rows[1].begin (), rows[1].end ());
          rows[1].clear ();
        }
      int need = 0;
      size_t const n = std::max (rows[0].size (), rows[1].size ());
      for (size_t i = 0; i < n; ++i)
        need += std::max (i < rows[0].size () ? rows[0][i] : 0, i < rows[1].size () ? rows[1][i] : 0);
      return need + std::max (0, g->horizontalSpacing ()) * std::max (0, int (n) - 1);
    }

    // Disposizione di «Blocca la Freq Tx» e dei parametri del modo nella scheda stretta: quella con meno righe fra quelle
    // che entrano in avail. beside = le caselle accanto ai parametri invece che sopra; twoRows = parametri su due righe
    struct ModeRows {bool beside; bool twoRows;};
    inline ModeRows modeRows (int avail, int checks, int form1, int form2, int gap)
    {
      int const side = checks > 0 ? checks + gap : 0;
      if (side + form1 <= avail) return {true, false};    // una riga
      if (side + form2 <= avail) return {true, true};     // due
      if (form1 <= avail) return {false, false};          // due
      return {false, true};                               // tre
    }

    // Griglia dei parametri del modo (Tx, sottomodo, frecce/F Tol, F Tol, deriva, Rx, Rapporto, opzioni, T/R, sync):
    // NBMODES la mette su una riga sola (colonne 0..n-1). twoRows: le prime splitAt voci sulla riga 0, le altre sulla
    // riga 1 (in FT8: «Tx 1500 Hz» e le frecce sopra, «Rx 1500 Hz» e «Rapporto» sotto). L'ordine di partenza si
    // salva nella griglia alla prima chiamata, quindi andata e ritorno lo conservano. Ritorna vero se ha spostato qualcosa.
    // Su due righe le voci nascoste (in FT8 sottomodo, F Tol, deriva...) vanno in fondo alla loro riga: le colonne
    // sono comuni alle due righe, e il sottomodo nascosto in colonna 1 lasciava fra «Tx» e le frecce un buco largo
    // quanto «Rapporto» (revisione, circa 100 px). Su una riga sola ogni voce torna nella sua colonna di prima.
    inline bool regridForm (QGridLayout * g, bool twoRows, int splitAt)
    {
      if (!g || g->count () == 0) return false;
      struct Cell {int r; int c; Qt::Alignment a; QLayoutItem * it;};
      std::vector<Cell> cells;
      for (int i = 0; i < g->count (); ++i)
        {
          int r = 0, c = 0, rs = 1, cs = 1;
          g->getItemPosition (i, &r, &c, &rs, &cs);
          cells.push_back ({r, c, g->itemAt (i)->alignment (), g->itemAt (i)});
        }
      // ordine di partenza: salvato nella griglia alla prima chiamata (le voci nascoste spostate in fondo alla riga
      // non si ritroverebbero dalle posizioni); se le voci sono cambiate, dalle posizioni (riga, colonna)
      QVariantList const saved = g->property ("nbmCardOrder").toList ();
      bool useSaved = saved.size () == int (cells.size ());
      for (int k = 0; useSaved && k < int (cells.size ()); ++k)
        useSaved = std::any_of (cells.begin (), cells.end (), [&] (Cell const& x) {
            return reinterpret_cast<quintptr> (x.it) == saved[k].value<quintptr> ();
          });
      if (useSaved)
        {
          std::vector<Cell> ordered;
          for (auto const& v : saved)
            for (auto const& x : cells)
              if (reinterpret_cast<quintptr> (x.it) == v.value<quintptr> ()) ordered.push_back (x);
          cells.swap (ordered);
        }
      else
        {
          std::stable_sort (cells.begin (), cells.end (), [] (Cell const& x, Cell const& y) {
              return std::tie (x.r, x.c) < std::tie (y.r, y.c);
            });
          QVariantList ord;
          for (auto const& x : cells) ord << QVariant::fromValue (reinterpret_cast<quintptr> (x.it));
          g->setProperty ("nbmCardOrder", ord);
        }
      int const n = int (cells.size ());
      std::vector<int> row (n, 0), col (n, 0);
      if (!twoRows)
        for (int k = 0; k < n; ++k) col[k] = k;
      else
        for (int r = 0; r < 2; ++r)
          {
            int next = 0;
            for (int pass = 0; pass < 2; ++pass)   // prima le visibili, poi le nascoste
              for (int k = r ? splitAt : 0; k < (r ? n : std::min (splitAt, n)); ++k)
                if (cells[k].it->isEmpty () == (pass == 1)) {row[k] = r; col[k] = next++;}
          }
      bool already = true;
      for (int k = 0; k < n; ++k)
        if (cells[k].r != row[k] || cells[k].c != col[k]) already = false;
      if (already) return false;
      while (g->count ()) g->takeAt (0);
      for (int k = 0; k < n; ++k) g->addItem (cells[k].it, row[k], col[k], 1, 1, cells[k].a);
      g->invalidate ();
      return true;
    }

    // IC8TEM-Claude (12/12, voce 322): le misure della scheda in cache (per modo/pagina/carattere/vista) sono vecchie se
    // il minimo che Qt da' ora alla scheda supera di piu' di 4 px quello misurato per la forma in uso; si rimisura una
    // volta, e di nuovo solo se quel minimo cambia ancora (lastReal), cosi' non si gira a vuoto ogni 2 s.
    inline bool staleMeasure (int measured, int real, int lastReal)
    {
      return measured > 0 && real > measured + 4 && real != lastReal;
    }

    // IC8TEM-Claude (12/12, voce 322, IC8TEM: «Banda a tutta altezza» per gli schermi bassi): in Automatica, nella vista
    // normale, con lo schermo basso (< 800 px utili) o la finestra sotto 820 px, Attivita' di banda a tutta altezza viene
    // prima della classica. Stessa soglia delle fasce Modo/Banda compatte. Voce 323: anche nella vista MSHV (senza i comandi
    // a destra di Tx1-Tx6), che con la finestra bassa passa da classica fissa ad Automatica.
    inline bool lowWindowBandFirst (bool autoArrangement, bool normalView, bool lowScreen, int windowHeight)
    {
      return autoArrangement && normalView && (lowScreen || windowHeight < 820);
    }

    // IC8TEM-Claude (19/12, voce 523, IC8TEM: «ci sono ancora vuoti, assegna sessione per risolverli», schermata di IW2DNI a
    // 1346x975: sotto «Opzioni ascolto» circa 260 px vuoti, Frequenza RX a 3 righe). Nella vista normale con la colonna Stato
    // aperta, i volumi (con W&P, Caccia W&P+, Locatori e Watchdog TX) passano nella scheda «Volumi e TX» della colonna se li'
    // c'e' posto: la scheda dei comandi si accorcia e l'altezza va a Frequenza RX. freeH = altezza libera della colonna
    // senza la scheda dei volumi, blockH = altezza della scheda con i volumi dentro. Per entrare servono 12 px in piu'
    // (niente avanti e indietro quando la finestra cambia di poco), per restare basta che ci stia.
    inline bool volumesInAside (bool eligible, bool now, int freeH, int blockH)
    {
      if (!eligible || blockH <= 0) return false;
      return freeH >= blockH + (now ? 0 : 12);
    }

    // Testi e pulsanti visibili dentro root che sono piu' stretti del loro minimo (scritta tagliata, Qt li ha
    // schiacciati) o che escono dalla parte visibile di un riquadro che scorre (pulsante fuori vista). Per il
    // registro (LAYOUTDBG) e per la prova: alla larghezza minima della finestra deve restare vuoto.
    inline QStringList clipped (QWidget * root)
    {
      QStringList out;
      if (!root) return out;
      for (auto * w : root->findChildren<QWidget *> ())
        {
          if (!w->isVisibleTo (root)) continue;
          bool const text = qobject_cast<QAbstractButton *> (w) || qobject_cast<QLabel *> (w) || qobject_cast<QComboBox *> (w)
              || qobject_cast<QAbstractSpinBox *> (w) || qobject_cast<QLineEdit *> (w);
          if (!text) continue;
          // dentro un'altra casella (frecce di una QSpinBox, campo di una QComboBox): conta la casella
          if (auto * p = w->parentWidget ())
            if (qobject_cast<QComboBox *> (p) || qobject_cast<QAbstractSpinBox *> (p)) continue;
          // nome del widget; senza nome la scritta del pulsante o dell'etichetta (si riconosce nel registro)
          QString name = w->objectName ();
          if (name.isEmpty ())
            if (auto * b = qobject_cast<QAbstractButton *> (w)) name = b->text ();
          if (name.isEmpty ())
            if (auto * t = qobject_cast<QLabel *> (w)) name = t->text ().left (24);
          if (name.isEmpty ()) name = QString::fromLatin1 (w->metaObject ()->className ());
          auto const * lb = qobject_cast<QLabel *> (w);
          // etichette che vanno a capo o che si stringono di proposito (minimo 0), e widget con larghezza Ignored
          // (la riga «chi mi chiama» sotto la TX si taglia di proposito, revisione): niente minimo da rispettare
          // come i layout di Qt: un minimo esplicito (es. la scritta + 20 px dei pulsanti grandi) vale al posto di
          // quello suggerito dallo stile (80 px per ogni pulsante); per i pulsanti con scritta, almeno la scritta intera
          int minW = (lb && (lb->wordWrap () || lb->minimumSizeHint ().width () <= 0))
                     || w->sizePolicy ().horizontalPolicy () == QSizePolicy::Ignored ? 0
                   : w->minimumWidth () > 0 ? w->minimumWidth () : w->minimumSizeHint ().width ();
          if (auto * b = qobject_cast<QAbstractButton *> (w))
            if (!b->text ().isEmpty () && minW > 0 && !b->property ("nbmShrink").toBool ())   // voce 819: si disegna piu' piccola, intera
              minW = std::max (minW, b->fontMetrics ().horizontalAdvance (QString {b->text ()}.replace (QStringLiteral ("&&"), QStringLiteral ("\x01"))
                                                                         .remove (QLatin1Char ('&')).replace (QLatin1Char ('\x01'), QLatin1Char ('&'))) + 8
                                     + (b->icon ().isNull () ? 0 : b->iconSize ().width () + 4));
          if (w->width () < minW)
            {
              out << QStringLiteral ("%1(%2<%3)").arg (name).arg (w->width ()).arg (minW);
              continue;
            }
          // fuori dalla vista di un riquadro che scorre di lato (o dalla scheda): solo in orizzontale. In verticale la
          // parte alta della scheda scorre di proposito quando la finestra e' bassa (NbmVScroll), non e' «tagliato»
          int x0 = 0, x1 = w->width ();
          for (QWidget * a = w; a && a != root; )
            {
              QWidget * const par = a->parentWidget ();
              if (!par) break;
              x0 = std::max (0, x0 + a->x ());
              x1 = std::min (par->width (), x1 + a->x ());
              a = par;
            }
          int const seen = std::max (0, x1 - x0);
          if (seen + 1 < w->width ())
            out << QStringLiteral ("%1(vede %2 di %3)").arg (name).arg (seen).arg (w->width ());
        }
      return out;
    }
  }
}

#endif
