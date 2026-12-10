// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_JT6M_LEVEL_HPP
#define NBM_JT6M_LEVEL_HPP
// IC8TEM-Claude (10/12, voce 148, IC8TEM: «voglio prove di miglioramento del jt6m»; ALL.TXT di MSHV e di NBMODES del
// 10/12 19:16-20:09): decoder6m di MSHV (come il decode6m di WSJT6 da cui viene, «Why is it level-sensitive?») dipende
// dal livello dell'audio: la forza del sincronismo usa una riga dello spettro gia' divisa per il riferimento e una no,
// quindi a livello basso tutto il periodo sta sopra la soglia. Con l'audio di NBMODES (rumore di qualche centinaio)
// usciva una sola riga di 15 s di caratteri a caso a 55-93 dB, mentre MSHV sullo stesso segnale dava i pezzi veri
// («R26 R26 DH8BQA IZ8DSX», 5-35 dB): stasera nominativi letti in 41 periodi solo da MSHV. Banco offline
// (nbm_ms_gen + nbm_ms_ndecode, rumore 300): righe di 15 s sparite e dB come MSHV portando il rumore a circa 1e5.
// Qui il periodo si porta a un livello fisso del rumore prima di decoder6m: il rumore si misura come il 20% piu'
// basso dell'RMS a blocchi di 512 campioni (i ping e i segnali continui stanno sopra; i blocchi muti non contano).
#include <algorithm>
#include <cmath>
#include <vector>

namespace nbm
{
  namespace jt6m
  {
    double const kNoiseTarget = 1.5e5;   // RMS del rumore voluto all'ingresso di decoder6m (campioni interi)

    // RMS del rumore: percentile 20 dell'RMS dei blocchi da 512 campioni non muti (0 se troppo corto o muto)
    template<typename T>
    double noiseRms (T const * x, size_t n)
    {
      std::vector<double> r;
      for (size_t i = 0; i + 512 <= n; i += 512)
        {
          double s = 0;
          for (size_t k = i; k < i + 512; ++k) s += double (x[k]) * x[k];
          double const rms = std::sqrt (s / 512);
          if (rms >= 1) r.push_back (rms);   // blocchi muti (audio mancante a inizio periodo) esclusi
        }
      if (r.size () < 8) return 0;
      auto const k = r.begin () + long (r.size () / 5);
      std::nth_element (r.begin (), k, r.end ());
      return *k;
    }
    inline double noiseRms (std::vector<int> const& x) {return noiseRms (x.data (), x.size ());}

    // porta il rumore a kNoiseTarget; il rumore si puo' dare misurato altrove (clic sul display MS: la finestra e' quasi
    // tutta ping, si misura sul periodo intero). Torna il guadagno usato (1 se non c'e' rumore da misurare)
    inline double normalize (std::vector<int> & x, double noise = -1)
    {
      double const n = noise >= 0 ? noise : noiseRms (x);
      if (n < 1) return 1;
      double const g = kNoiseTarget / n;
      for (auto & v : x)
        {
          double const y = v * g;
          v = int (std::max (-1.0e9, std::min (1.0e9, y)));   // margine per raw-nave in DecoderMs::SetDecode
        }
      return g;
    }
  }
}
#endif
