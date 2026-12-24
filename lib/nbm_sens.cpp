// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (12/12, voce 391, IC8TEM: «con nuovi parametri ldpc voglio un sistema alternativo ai due motori
// attuali»): interruttore del motore «sensibile», spento di serie. In FT4 una terza passata OSD in un giro in piu' dopo
// quelli normali (lib/ft4_decode.f90): non toglie nessuna riga, quelle trovate cosi' escono con «?» (grigie).
// Acceso dalla GUI (nbm_sens.cfg nella cartella temporanea, riletto a ogni decodifica) o, per le prove, da NBM_SENS=1.
// IC8TEM-Claude (23/12, voce 757, IC8TEM: «scarta totalmente decodium in ft8 ft4»): la parte FT8 riprovava con superldpc
// di Decodium ed e' uscita con lui.
#include <cstdlib>

namespace {
int g_sens = [] {
  char const* e = std::getenv ("NBM_SENS");
  return e ? std::atoi (e) : 0;
} ();
}
extern "C" int nbm_sens_ () { return g_sens; }
extern "C" void nbm_sens_set_ (int const* m) { g_sens = *m; }
