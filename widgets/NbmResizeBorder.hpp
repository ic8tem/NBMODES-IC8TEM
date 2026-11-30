// NBMODES-IC8TEM - bordi delle finestre piu' facili da prendere (GPLv3)
// Su Windows il bordo di ridimensionamento e' invisibile e sottile: questo filtro allarga la presa
// di 6 pixel verso l'interno, sopra il bordo colorato disegnato dal tema. Altrove non fa nulla.
#ifndef NBM_RESIZE_BORDER_HPP
#define NBM_RESIZE_BORDER_HPP

namespace nbm
{
  void installResizeBorder ();
}

#endif
