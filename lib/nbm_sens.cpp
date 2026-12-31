// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (12/12, voce 391, IC8TEM: «con nuovi parametri ldpc voglio un sistema alternativo ai due motori
// attuali»): motore «sensibile». In FT4 una terza passata OSD in un giro in piu' dopo
// quelli normali (lib/ft4_decode.f90): non toglie nessuna riga, quelle trovate cosi' escono con «?» (grigie).
// IC8TEM-Claude (31/12, voce 918, IC8TEM: «sempre automatico»): riprova solo i 4 segnali migliori non letti, costa pochissimo e resta
// sempre acceso: niente piu' scelta nel menu ne' file nbm_sens.cfg. NBM_SENS=0 lo spegne solo per le misure.
// IC8TEM-Claude (23/12, voce 757, IC8TEM: «scarta totalmente decodium in ft8 ft4»): la parte FT8 riprovava con superldpc
// di Decodium ed e' uscita con lui.
#include <cstdlib>

namespace {
int g_sens = [] {
  char const* e = std::getenv ("NBM_SENS");
  return e ? std::atoi (e) : 1;
} ();
}
extern "C" int nbm_sens_ () { return g_sens; }
