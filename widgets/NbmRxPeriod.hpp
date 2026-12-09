// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 97 (IC8TEM, 9/12: «in msk144 e fsk441 se non sto trasmettendo, devi permettere di disabilitare
// la ricezione in uno dei due periodi a scelta dell'utente: nelle aree affollate ci sono problemi di ricezione di
// segnali forti non desiderati»). Decisione pura «questo periodo si decodifica?», senza stato e senza interfaccia,
// provata da test_nbm_rx_period.
#ifndef NBM_RX_PERIOD_HPP
#define NBM_RX_PERIOD_HPP

#include <QString>
#include <cmath>

namespace nbm
{
  namespace rxperiod
  {
    // scelta dell'operatore, salvata per modo in NBM/RxPeriod/<modo> (0 = di serie)
    enum Choice {Both = 0, FirstOnly = 1, SecondOnly = 2};

    inline Choice fromInt (int v) {return v == 1 ? FirstOnly : v == 2 ? SecondOnly : Both;}

    // la scelta esiste solo in MSK144 e in FSK441 (display MS in FSK441 con la radio in MSK144)
    inline bool applies (QString const& mode)
    {
      return mode == QLatin1String ("MSK144") || mode == QLatin1String ("FSK441");
    }

    // primo periodo = indice pari dall'inizio del giorno UTC (00-30 s in MSK144 a 30 s, come «TX 1st» di WSJT-X);
    // hhmmss come nelle righe dei decoder (i6.6); trPeriod in secondi
    inline bool isFirstPeriod (int hhmmss, double trPeriod)
    {
      if (trPeriod <= 0) trPeriod = 30.0;
      int const secs = (hhmmss / 10000) * 3600 + ((hhmmss / 100) % 100) * 60 + hhmmss % 100;
      long long const idx = static_cast<long long> (std::floor (secs / trPeriod + 1e-6));
      return idx % 2 == 0;
    }

    // true = il periodo si decodifica.
    // - fuori da MSK144/FSK441, con «entrambi» o col clic manuale sul display MS (richiesta esplicita): sempre;
    // - con Abilita TX acceso la scelta non vale: il periodo di TX lo decide la sequenza e il periodo del
    //   corrispondente si riceve sempre (nel proprio periodo di TX non si riceve comunque, come prima);
    // - altrimenti solo il periodo scelto.
    inline bool shouldDecode (QString const& mode, Choice choice, bool firstPeriod, bool txEnabled, bool txFirst,
                              bool manual)
    {
      (void) txFirst;   // con TX acceso decide la sequenza: qui non serve, resta nella firma per chiarezza e per la prova
      if (!applies (mode) || manual || choice == Both || txEnabled) return true;
      return choice == FirstOnly ? firstPeriod : !firstPeriod;
    }

    // testo per il registro
    inline char const * logName (Choice c)
    {
      return c == FirstOnly ? "solo 1o periodo" : c == SecondOnly ? "solo 2o periodo" : "entrambi i periodi";
    }
  }
}

#endif
