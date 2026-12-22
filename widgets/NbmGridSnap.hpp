#ifndef NBM_GRID_SNAP_HPP_
#define NBM_GRID_SNAP_HPP_

#include <QGridLayout>
#include <QList>
#include <QPointer>
#include <QWidget>

// Posti dei widget in una griglia della compatta, presi entrando nella Vista 1024 e rimessi uscendo: cosi' la compatta ritrova
// la sua forma qualunque fosse (pulsanti su 4 o su 3 colonne, DX su tre righe, Tx1-Tx6 in 2x3). Voce 528.
// IC8TEM-Claude (23/12, voce 528, seguito): si legge solo quello che la griglia ha. Prima si chiedevano sempre almeno 8 righe
// e 8 colonne: Qt 5 non controlla l'indice, leggeva memoria non sua e ogni tanto il programma cadeva partendo nella Vista
// 1024 (dalla 1.12.0). Tornando, righe e colonne aggiunte nel frattempo tornano a zero. Prova: test_nbm_grid_snap.

namespace nbm
{
  struct GridSnap
  {
    struct Item {QPointer<QWidget> w; int r, c, rs, cs; Qt::Alignment a;};
    QPointer<QGridLayout> g;
    QList<Item> items;
    QList<int> colStretch, rowStretch, colMin;
    bool valid {false};

    void take (QGridLayout * grid)
    {
      g = grid;
      items.clear ();
      colStretch.clear ();
      rowStretch.clear ();
      colMin.clear ();
      valid = grid != nullptr;
      if (!grid) return;
      for (int i = 0; i < grid->count (); ++i)
        if (auto * w = grid->itemAt (i)->widget ())
          {
            Item it;
            it.w = w;
            grid->getItemPosition (i, &it.r, &it.c, &it.rs, &it.cs);
            it.a = grid->itemAt (i)->alignment ();
            items << it;
          }
      for (int c = 0; c < grid->columnCount (); ++c) {colStretch << grid->columnStretch (c); colMin << grid->columnMinimumWidth (c);}
      for (int r = 0; r < grid->rowCount (); ++r) rowStretch << grid->rowStretch (r);
    }

    void put () const
    {
      if (!valid || !g) return;
      for (auto const& it : items) if (it.w) g->removeWidget (it.w);
      int const cols = g->columnCount (), rows = g->rowCount ();   // la vista puo' averne aggiunte
      for (int c = 0; c < cols || c < colStretch.size (); ++c)
        {
          g->setColumnStretch (c, colStretch.value (c));
          g->setColumnMinimumWidth (c, colMin.value (c));
        }
      for (int r = 0; r < rows || r < rowStretch.size (); ++r) g->setRowStretch (r, rowStretch.value (r));
      for (auto const& it : items) if (it.w) g->addWidget (it.w, it.r, it.c, it.rs, it.cs, it.a);
    }
  };
}

#endif
