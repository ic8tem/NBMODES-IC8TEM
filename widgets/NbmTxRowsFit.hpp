// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 98): altezza della pagina dei messaggi Tx1-Tx6 (prima nbmCapTxTabs dentro
// mainwindow_nbmlayout.cpp), qui perche' la prova QtTest usi lo stesso calcolo.
//
// Perche' (IZ7NLJ, 1.6.0, 1440x900): passando dalla vista compatta G19 alla disposizione JTDX i sei messaggi
// erano righe alte pochi pixel. La compatta lascia alla scheda Tx il massimo di TRE righe (griglia 2x3); la
// vista JTDX li mette in colonna (SEI righe) ma non rifaceva il massimo: sei righe nello spazio di tre.
// Avviando direttamente in JTDX il difetto c'era lo stesso se l'ultima disposizione normale aveva Tx1-Tx6
// in griglia (txColumn falso).
#pragma once

#include <algorithm>

#include <QGridLayout>
#include <QTabWidget>
#include <QWidget>

namespace nbm
{
  namespace txrows
  {
    // altezza di una riga di messaggio: il piu' alto fra il campo Tx e il suo pulsante
    inline int rowHeight (QWidget const * tx1, QWidget const * txb1)
    {
      return std::max (tx1->sizeHint ().height (), txb1->sizeHint ().height ());
    }

    // altezza della pagina dei messaggi con n righe (6 px fra le righe e 8 di margine, come nella 1.6.0)
    inline int pageHeight (int row, int rows, int spacing = 6)
    {
      return rows * row + (rows - 1) * spacing + 8;
    }

    // massimo della scheda dei messaggi: tre righe (griglia 2x3) o sei (colonna); le altre pagine
    // (Coda Fox, Salti di banda) senza limite
    inline void capTabs (QTabWidget * tabs, QWidget const * tx1, QWidget const * txb1, bool column)
    {
      int const rows = column ? 6 : 3;
      tabs->setMaximumHeight (tabs->currentIndex () == 0 ? pageHeight (rowHeight (tx1, txb1), rows) : QWIDGETSIZE_MAX);
    }

    // vista JTDX: le sei righe una sotto l'altra, ciascuna mai piu' bassa di una riga leggibile. Minimo delle
    // righe nella griglia e minimo/massimo della scheda per sei righe: quando manca altezza cede Frequenza RX
    // (fra i 4 difetti della foto del tester c'era proprio il suo spazio vuoto). Ritorna l'altezza della pagina.
    // row = altezza di una riga: rowHeight o, nella vista JTDX, quella di un campo di testo (pulsanti Tx n limitati a
    // quella, compactRowHeight), cosi' la vista entra anche in 1366x768
    inline int fitColumn (QTabWidget * tabs, QGridLayout * grid, int row)
    {
      for (int r = 0; r < 6; ++r) grid->setRowMinimumHeight (r, row);
      int const h = pageHeight (row, 6, std::max (grid->verticalSpacing (), 0));
      tabs->setMinimumHeight (h);
      if (tabs->currentIndex () == 0) tabs->setMaximumHeight (std::max (h, pageHeight (row, 6)));
      return h;
    }

    // riga «stretta» della vista JTDX: alta quanto il campo di testo Tx (mai meno del carattere piu' 6 px)
    // IC8TEM-Claude (19/12, voce 530, IT9SVJ: «restringere ulteriormente i bottoni»): erano 8 px; con i campi e i pulsanti
    // del tema ora alti quanto il testo piu' 6-7 px (NbmTheme.cpp), 8 px rendevano ogni riga 2 px piu' alta del suo campo
    inline int compactRowHeight (QWidget const * tx1)
    {
      return std::max (tx1->sizeHint ().height (), tx1->fontMetrics ().height () + 6);
    }

    // uscendo dalla vista JTDX: niente minimi delle righe; il minimo della scheda torna quello di prima
    // (il massimo lo rimette capTabs con la disposizione della vista nuova)
    inline void unfitColumn (QTabWidget * tabs, QGridLayout * grid, int tabsMinHeight)
    {
      for (int r = 0; r < 6; ++r) grid->setRowMinimumHeight (r, 0);
      tabs->setMinimumHeight (tabsMinHeight);
    }
  }
}
