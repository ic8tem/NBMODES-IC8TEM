// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_MSKMAP_SCREEN_HPP
#define NBM_MSKMAP_SCREEN_HPP
// IC8TEM-Claude (29/12, voce 820): su portanti fisse e canali vicini a una stazione forte quasi tutto il tempo di MSKMAP se ne andava in
// bpdecode128_90, decine di volte per canale e quasi sempre per niente. Qui gli stessi conti di msk144decodeframe e bpdecode128_90
// (K9AN e K1JT, lib/), scritti per i vettori: si chiede solo se dalla trama puo' uscire una parola del codice. Se si', la trama va alle
// routine di sempre, e la decodifica la decidono loro
#include <complex>

namespace nbm
{
  namespace mskmap
  {
    bool mayDecode (std::complex<float> const * frame);        // 864 campioni a 12 kHz, dal primo del sincronismo
  }
}

#endif
