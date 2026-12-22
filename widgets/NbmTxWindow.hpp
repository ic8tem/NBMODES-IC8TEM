// -*- Mode: C++ -*-
#ifndef NBM_TX_WINDOW_HPP
#define NBM_TX_WINDOW_HPP

#include <QtGlobal>
#include <optional>

// IC8TEM-Claude (16/12, voce 455, IC8TEM: «il programma va in trasmissione su sub-banda cw e non in su vfo giusto della
// ricezione», IZ1DNQ log 19:01:30): ultimo controllo prima del PTT. Con lo split («Radio» o «Fake It») la dial di
// trasmissione sta vicino a quella di ricezione: dial RX + lo spostamento che il programma stesso calcola per tenere
// l'audio TX fra 1500 e 2000 Hz (al massimo qualche kHz). Una dial TX lontana (14,020 MHz ascoltando su 14,074, o
// perfino ascoltando sui 30 m) vuol dire una frequenza TX vecchia o letta dalla radio: la TX non parte.
// Funzione pura: provata in test_nbm_tx_window.
namespace nbm
{
  namespace txwin
  {
    // finestra della banda del modo digitale: dial ±3 kHz rispetto alla RX
    constexpr qint64 kWindowHz = 3000;

    struct Input
    {
      qint64 rxDialHz = 0;        // dial di ricezione che va alla radio (senza offset del transverter)
      qint64 txDialHz = 0;        // dial di trasmissione in split; 0 = simplex (la TX esce sulla dial RX)
      qint64 expectedShiftHz = 0; // spostamento TX - RX che il programma vuole (audio TX del Fake It / split Radio)
      qint64 extraHz = 0;         // differenza fra le correzioni Doppler di TX e di RX (sposta il centro della finestra)
      bool farAllowed = false;    // TX lontana voluta: «CQ su altra frequenza» (Tx CQ nnn), coppia crossband
    };

    struct Verdict
    {
      bool ok = true;
      qint64 deltaHz = 0;   // dial TX - dial RX
      qint64 limitHz = 0;   // massimo ammesso attorno al centro (kWindowHz)
    };

    // IC8TEM-Claude (23/12, voce 675): correzione Doppler che sta davvero nella dial. Col Monitor acceso e' quella voluta, che
    // alla radio arriva di continuo. A Monitor spento (Echo ripartito) quella voluta torna a 0 ma la radio tiene l'ultima
    // mandata: col Tx Shift la dial TX giusta sembrava lontana, si rimandava senza lo spostamento o la TX non partiva
    inline qint64 dialCorrection (bool monitor, qint64 wanted, std::optional<qint64> sent)
    {
      return monitor ? wanted : sent.value_or (wanted);
    }

    inline qint64 absHz (qint64 v) { return v < 0 ? -v : v; }

    inline Verdict check (Input const& in)
    {
      Verdict v;
      if (in.farAllowed || in.txDialHz <= 0 || in.rxDialHz <= 0) return v;
      v.deltaHz = in.txDialHz - in.rxDialHz;
      v.limitHz = kWindowHz;
      // finestra centrata (revisione 16/12): attorno allo spostamento voluto (audio TX + Doppler) o, se il programma
      // non l'ha ancora mandato, attorno alla RX + Doppler; non simmetrica, cosi' una TX vecchia dal lato opposto
      // allo spostamento non passa e il Doppler dell'EME (decine di kHz) non allarga la finestra dai due lati
      auto const rest = v.deltaHz - in.extraHz;
      v.ok = absHz (rest - in.expectedShiftHz) <= kWindowHz || absHz (rest) <= kWindowHz;
      return v;
    }
  }
}

#endif
