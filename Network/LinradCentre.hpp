// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 821, IC8TEM: «dove c'è la IF della radio come panadapter, evidentemente lo stesso si muoverà con la
// sintonia della radio: non creiamo imbarazzi, ma seguiamo senza fare intoppi»): il centro che cambia a meta' periodo, per
// MAP65 e QMAP. I due decoder usano per tutto il periodo il centro dell'ultimo pacchetto: quello ricevuto prima dello
// spostamento uscirebbe con la frequenza nuova, cioe' sbagliata. Lo si mette a silenzio e si va avanti senza fermarsi.
// Prova: tests/unit/common/test_nbm_if_tap.cpp
#ifndef LINRAD_CENTRE_HPP
#define LINRAD_CENTRE_HPP

class LinradCentre
{
public:
  void restart () {from_ = 0;}         // periodo nuovo: la memoria si riempie da capo

  // Prima di scrivere un pacchetto con centro mhz al posto k: il primo campione da mettere a silenzio, fino a k escluso; k =
  // niente. Ogni campione al piu' una volta: girando la manopola in continuazione non si riscrive tutto il minuto ogni volta
  int silenceFrom (double mhz, int k)
  {
    if (mhz == mhz_) return k;
    int const first = from_ < k ? from_ : k;
    bool const known = mhz_ != 0;
    mhz_ = mhz;
    from_ = k;
    return known ? first : k;
  }

private:
  double mhz_ {0};
  int from_ {0};                       // da qui in poi la memoria e' tutta col centro di adesso
};

#endif
