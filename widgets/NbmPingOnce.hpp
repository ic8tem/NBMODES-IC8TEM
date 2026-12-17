#ifndef NBM_PING_ONCE_HPP
#define NBM_PING_ONCE_HPP

// IC8TEM-Claude (17/12, voce 473, IC8TEM: «sì, decodifica il ping una volta sola in MSK144»): regola pura della
// decodifica automatica del ping appena finito (display MS, PingDisplay::runLive). Il ping lo decodifica mskrtd in
// tempo reale; la decodifica automatica (msk144 a profondita' 3 sul tratto, nbmPingPick) parte solo se mskrtd non ha
// trovato niente nel tratto che si decodificherebbe. Il clic dell'operatore decodifica sempre.
// Misura della voce 462 (MSK144, registrazioni a ping densi, 2 core): 12 decodifiche automatiche in 150 s, 37% della
// CPU del processo grafico, nessuna riga nuova. Le 8 a finestra stretta hanno dato 0 righe; le 4 a finestra doppia
// hanno ritrovato la stessa riga di mskrtd (t 4,6 s contro 4,7 s). Il controllo di prima guardava solo il ping
// (±0,5 s), non il tratto doppio che poi si decodifica. Inoltre mskrtd somma le trame dentro il ping e da' la riga
// solo quando il ping e' finito (nella prova: riga a 4,7 s arrivata a 7,6 s, dopo la decisione della finestra doppia
// 0-4,13 s), e in fastSink la riga arriva al display dopo feed (cioe' dopo runLive): il tratto si giudica solo quando
// e' finito l'ultimo ping che lo tocca e mskrtd ha visto l'audio dopo.
// Prova: test_nbm_ping_once.

#include <vector>

namespace nbm
{
  namespace pingonce
  {
    enum class Choice {Decode, Skip, Wait};

    // secondi dopo la fine del ping prima di giudicarlo: mskrtd lavora a blocchi e la sua riga arriva al display
    // dopo il blocco che chiude il ping
    constexpr double kRtLagS = 0.6;
    // margine attorno al tratto: il t delle righe MSK144 cade fino a circa mezzo secondo fuori dalla finestra
    // decodificata (riga a 4,6 s con la finestra 0-4,15 s nel registro della voce 462)
    constexpr double kMarginS = 0.6;
    // fine periodo: runLive gira ogni 100 colonne (1 s) a blocchi audio di 0,3 s, quindi una chiamata ogni 1,0-1,2 s, e
    // col periodo nuovo il ping non si decide piu'. Da periodS - kEndS in poi non si aspetta: l'ultima chiamata del
    // periodo decide sempre, come prima della voce 473 (e un ping che aspetta prima ha sempre un'altra chiamata dopo)
    constexpr double kEndS = 1.3;

    // manual: clic dell'operatore (sempre Decode). t0-t1: tratto che la decodifica automatica passerebbe a msk144;
    // pingEnd: fine dell'ultimo ping che tocca il tratto (anche uno ancora in corso); now: secondi di audio del
    // periodo gia' arrivati; periodS: durata del periodo (a fine periodo non si aspetta: l'audio non va oltre); rtT: tempi (s nel periodo) delle righe di mskrtd in tempo reale
    // di questo periodo. Solo quelle: con «solo MSHV» mskrtd non gira, rtT resta vuoto e tutto va come prima
    inline Choice choose (bool manual, double t0, double t1, double pingEnd, double now, double periodS,
                          std::vector<double> const& rtT)
    {
      if (manual) return Choice::Decode;
      if (now < pingEnd + kRtLagS && now < periodS - kEndS) return Choice::Wait;
      for (double t : rtT)
        if (t > t0 - kMarginS && t < t1 + kMarginS) return Choice::Skip;
      return Choice::Decode;
    }
  }
}

#endif
