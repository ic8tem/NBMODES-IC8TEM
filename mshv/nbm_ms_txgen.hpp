// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (D5): onde TX dei modi MS di MSHV. modeId come in MSHV: 1 JTMS, 2 FSK441,
// 3 FSK315, 4 ISCAT-A, 5 ISCAT-B, 6 JT6M. Ampiezza +-1. Ritorna il numero di campioni (0 = errore).
#ifndef NBM_MS_TXGEN_HPP
#define NBM_MS_TXGEN_HPP
#include <vector>
int nbm_ms_txgen (char const * message, int modeId, std::vector<float> & out44100);
int nbm_ms_txgen_48k (char const * message, int modeId, std::vector<float> & out48000);
#endif
