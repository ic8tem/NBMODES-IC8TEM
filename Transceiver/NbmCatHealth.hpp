// NBMODES-IC8TEM - stato delle risposte CAT (GPLv3)
// IC8TEM-Claude (5/12, IC8TEM: «se ci sono risposte di cat che non interessano, semplicemente ignorare.
// avvisare se invece le risposte necessarie mancano!»). Con la porta CAT condivisa da un ripartitore
// (com0com e simili) arrivano anche le risposte alle domande di un altro programma: Hamlib le scarta e
// ripete la domanda (newcat_get_cmd), qui si contano soltanto. Le letture che servono (potenza e ROS in
// trasmissione) contano le mancate di fila: la finestra principale avvisa quando mancano davvero.
// Contatori atomici: li scrive il thread della radio, li legge la finestra principale.
#ifndef NBM_CAT_HEALTH_HPP
#define NBM_CAT_HEALTH_HPP

#include <atomic>

namespace nbm
{
  namespace cat
  {
    // risposte che non erano per noi (scartate da Hamlib, la domanda viene ripetuta)
    inline std::atomic<int>& foreignReplies () {static std::atomic<int> v {0}; return v;}
    // letture di potenza/ROS fallite di fila in trasmissione (0 dopo una lettura buona; a TX spenta resta)
    inline std::atomic<int>& meterFailStreak () {static std::atomic<int> v {0}; return v;}
    // quante mancate di fila fanno scattare l'avviso
    constexpr int kMeterFailWarn = 8;
  }
}

#endif
