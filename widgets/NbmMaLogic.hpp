// NBMODES-IC8TEM - Multi Answer: decisioni pure (GPLv3)
// IC8TEM-Claude (5/12, prove simulate): le decisioni della coda e degli slot di MainWindow
// (mainwindow_multianswer.cpp) spostate qui SENZA cambiarle, per provarle con decodifiche finte
// (tests/unit/common/test_nbm_multianswer_sim.cpp). Template sui tipi NbmMaSlot / NbmMaEntry della
// finestra principale: servono solo i campi usati qui. Niente registro, niente orologio: il chiamante
// passa l'ora e scrive le righe del log verboso come prima.
#ifndef NBM_MA_LOGIC_HPP
#define NBM_MA_LOGIC_HPP

#include <QDateTime>
#include <QHash>
#include <QList>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>
#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>

#include "Radio.hpp"
#include "widgets/NbmTwoNonStd.hpp"
#include "widgets/NbmSolar.hpp"

namespace nbm
{
  namespace ma
  {
    // 10 minuti: un QSO registrato non si registra di nuovo (log 13:00-13:01 G4NSO)
    constexpr qint64 kRelogGuardMs = 600000;

    // IC8TEM-Claude (22/12, voce 668): QSO nel file del log diviso (voce 553). Si dice sempre il totale, e solo se ce ne sono di
    // nuovi: spegnendo la MA con degli RR73 in aria quelli si scrivono a fine TX, e l'avviso ripetuto diceva «1 QSO nel file»
    struct LogTally
    {
      int qsos {0};
      int told {0};
      int noticed {0};
      bool news () const {return qsos > told;}
      int tell () {return told = qsos;}
      // nbm::malog::addNotice somma: se la chiusura era gia' stata provata si aggiungono solo quelli dopo
      int notice () {int const more = qsos - noticed; noticed = told = qsos; return more;}
    };

    // IC8TEM-Claude (11/12, voce 196 = proposta Q3, IC8TEM: «Q3 mi serve per il pileup mode»): modi in cui la
    // Multi Answer serve la coda. Q65 solo in seriale (un segnale TX: gli slot simultanei restano dell'FT8) e senza
    // fase tardiva; il resto (prima chi e' a meta' QSO, N prove poi il successivo, chi e' nel log non entra) e' quello
    // dell'FT8, coi tempi presi dal periodo. Revisione: in Q65 solo col Pile-up (scelta esplicita dell'operatore):
    // la MA resta accesa nel .ini e in Q65 EME solo per ascoltare non deve mettere la TX in automatico.
    inline bool modeServed (QString const& mode, bool q65Pileup)
    {
      return mode == QLatin1String ("FT8") || mode == QLatin1String ("FT4") || (mode == QLatin1String ("Q65") && q65Pileup);
    }

    // chiave del periodo di una riga decodificata: primo campo («hhmmss», o «hhmm» nei periodi da 60 s in su,
    // dove left(6) prendeva anche l'inizio del rapporto e ogni riga sembrava un periodo nuovo)
    inline QString periodKey (QString const& line)
    {
      return line.simplified ().section (QLatin1Char (' '), 0, 0);
    }

    // rapporto «-12», «+05» o con la R davanti («R-12»)
    inline bool isReport (QString const& w)
    {
      static QRegularExpression const re {R"(^R?[+-]\d\d$)"};
      return re.match (w).hasMatch ();
    }

    // conferma che fa passare lo slot all'RR73: R+rapporto o RRR; a chi mi ha chiamato col rapporto (rFirst)
    // ho mandato R+rapporto, quindi anche il suo RR73 (o 73) chiude il QSO (20 m 075715 RN6MA)
    inline bool isRoger (QString const& w, bool rFirst, int state)
    {
      return (w.startsWith ('R') && (isReport (w) || w == QLatin1String ("RRR")))
        || (rFirst && state == 0 && (w == QLatin1String ("RR73") || w == QLatin1String ("73")));
    }

    // IC8TEM-Claude (29/12, voce 831, IW0QOX: «ci sarebbe da cambiare RR73 in 73 quando chiude il qso in multi answer», 145845
    // «IW0QOX SH6SSH RR73» e io «SH6SSH IW0QOX RR73»; IC8TEM: «siamo su tx5»): ha gia' chiuso lui (RR73 o 73, o RRR dopo il mio
    // R+rapporto)? Allora il mio ultimo messaggio e' il 73 (Tx5). A chi manda R+rapporto resta l'RR73 (Tx4): aspetta la mia conferma
    inline bool partnerClosed (QString const& w, bool rFirst)
    {
      return w == QLatin1String ("RR73") || w == QLatin1String ("73") || (rFirst && w == QLatin1String ("RRR"));
    }

    inline bool rogerHasReport (QString const& w) {return w.startsWith ('R') && isReport (w);}

    // QSO registrato negli ultimi 10 minuti (nominativo base: «/P» e simili contano come lo stesso)
    // IC8TEM-Claude (22/12, voce 624): il programma non le usa piu' (la MA legge la guardia dei 10 minuti con nominativo,
    // banda e modo, nbm::logguard); restano per il simulatore di test_nbm_multianswer_sim, che gira su una banda sola
    inline bool recentlyLogged (QHash<QString, qint64> const& logged, QString const& call, qint64 nowMs)
    {
      auto const it = logged.constFind (Radio::base_callsign (call));
      return it != logged.cend () && nowMs - it.value () < kRelogGuardMs;
    }

    // registrazione di un QSO: si tolgono le voci piu' vecchie di 10 minuti e si ricorda questa
    inline void noteLogged (QHash<QString, qint64>& logged, QString const& call, qint64 nowMs)
    {
      for (auto it = logged.begin (); it != logged.end ();)
        it = nowMs - it.value () > kRelogGuardMs ? logged.erase (it) : std::next (it);
      if (!call.isEmpty ()) logged.insert (Radio::base_callsign (call), nowMs);
    }

    // 6/12 (IC8TEM: «sta funzionando male multianswer», log 13:11-13:13 DL5EAG): la stazione mi ha gia' mandato
    // R+rapporto o RRR, cioe' il QSO con me e' a meta' e le manca solo l'RR73
    inline bool qsoInProgress (QString const& w) {return rogerHasReport (w) || w == QLatin1String ("RRR");}

    // voce 196 (revisione): parole di una riga «IO LUI ...»: a meta' QSO anche con «R» + locatore (scambio del
    // Q65 Pile-up e dei contest VHF: «IC8TEM K1ABC R FN42»)
    inline bool qsoInProgressWords (QStringList const& w)
    {
      static QRegularExpression const grid {R"(^[A-R]{2}[0-9]{2}$)"};
      if (w.size () < 3) return false;
      if (qsoInProgress (w[2])) return true;
      return w[2] == QLatin1String ("R") && w.size () >= 4 && grid.match (w[3]).hasMatch () && w[3] != QLatin1String ("RR73");
    }

    // voce 196 (revisione): la coda dimentica chi non chiama da 16 periodi (4 minuti in FT8), al massimo 30 minuti
    // (Q65-300: 16 periodi sarebbero 80 minuti)
    inline qint64 queueExpiryMs (qint64 periodMs) {return std::min<qint64> (16 * periodMs, 30 * 60 * 1000);}

    // voce 196 (revisione, voce 190): in Q65 EME dopo il log l'RRR resta in aria finche' il DX non manda il 73 (W7GJ).
    // IC8TEM-Claude (23/12, voce 677): l'attesa lunga vale solo mentre l'RRR si ripete (rrrRepeats), non dopo il 73 del DX o
    // il mio: prima restava muta per 4 periodi a QSO finito. Una prova e' un RRR piu' il periodo d'ascolto; mezzo periodo in
    // meno perche' la decodifica dell'ultimo ascolto finisce prima del periodo dopo
    inline qint64 holdAfterLogMs (qint64 periodMs, bool rrrRepeats, int tries)
    {
      return rrrRepeats ? 2 * std::max (1, tries) * periodMs - periodMs / 2 : periodMs + 500;
    }

    // voce 677: QSO gia' chiuso per la MA (closed) col mio RRR che si ripete. Prima, finita l'attesa, la MA riadottava la
    // stessa stazione e l'RRR andava avanti senza limite, con la coda ferma. timedOut = limite di WSJT-X (20 periodi)
    enum class RrrWait {None, Wait, Over};
    inline RrrWait rrrWait (bool closed, bool repeats, bool timedOut, qint64 nowMs, qint64 holdUntilMs)
    {
      if (!closed || !(repeats || timedOut)) return RrrWait::None;
      return timedOut || nowMs >= holdUntilMs ? RrrWait::Over : RrrWait::Wait;
    }

    // voce 677: periodo finito senza nessuna riga (in EME e' la norma): la chiave che avrebbero avuto le sue righe. Prima la MA
    // restava ferma al periodo di prima e il silenzio non contava come prova
    inline QString emptyPeriodKey (QDateTime const& startUtc, double trPeriod)
    {
      return startUtc.toUTC ().toString (trPeriod >= 60.0 ? QStringLiteral ("hhmm") : QStringLiteral ("hhmmss"));
    }

    // IC8TEM-Claude (19/12, voce 538, DK5EW: «dopo il QSO la Multi Answer non e' tornata al CQ, si e' fermata»; log
    // 19:27:15 «TX: messaggio "DL3DCW DK5EW 73"», 19:35:30 «LOG QSO DL3DCW ... automatico no» e «MULTI ANSWER QSO 1»,
    // 19:36:02 «coda vuota: torno al CQ»; prima, 18:40:44 col 73 di OK1DTC e nessun LOG QSO, la MA non era ripartita
    // affatto): la MA a uno slot avanzava solo con la registrazione vera (OK nella finestra Log QSO). Con «Chiedi di
    // registrare» la finestra puo' restare aperta minuti (DK5EW ha 5 schermi) o essere annullata: la MA restava ferma.
    // Ora il QSO si chiude in aria, alla richiesta di log automatica dell'auto-sequenza (73/RR73), e la MA va avanti;
    // l'OK dopo nella finestra Log QSO lo trova fra i chiusi e non tocca piu' bersaglio, coda e attesa.
    // La chiusura si lega al QSO (QsoCompletion::nbmMaClosed), non al nominativo: un secondo QSO con la stesso nominativo
    // (altra banda) o una finestra Log QSO confermata dopo molti QSO non devono confondersi (revisione avversaria 538).
    // La richiesta di log chiude il QSO per la MA solo a uno slot (gli slot simultanei registrano gia' all'RR73), solo se
    // viene dall'auto-sequenza (il pulsante Log QSO a meta' QSO non chiude niente: vale l'OK, come prima) e una volta sola
    // per QSO (il mio RR73 registrato subito, voce 5, e poi il 73 dell'altro)
    inline bool closeOnLogRequest (bool maOn, int slotsEffective, bool automatic, QString const& call, bool closedAlready)
    {
      return maOn && slotsEffective <= 1 && automatic && !closedAlready && !call.trimmed ().isEmpty ();
    }

    // IC8TEM-Claude (22/12, voce 587, controllo incrociato): Multi Answer a uno slot. Il corrispondente ha chiuso (RR73) e il
    // mio 73 deve ancora partire: per la TX che sta per iniziare, o rimandato al periodo dopo perche' l'RR73 e' arrivato
    // troppo tardi per il cambio in corsa. La MA prendeva subito il prossimo della coda: il 73 non partiva mai e il QSO, che
    // si registra alla partenza del 73, non andava nel log. Ora si aspetta il 73, al massimo 4 periodi (due mie TX) e solo
    // con Abilita TX acceso. due = il 73 e' da mandare; sinceMs = da quando si aspetta (0 = non si aspetta)
    inline bool waitForMy73 (bool due, bool txOn, qint64& sinceMs, qint64 nowMs, qint64 periodMs)
    {
      if (!due || !txOn) {sinceMs = 0; return false;}
      if (sinceMs <= 0) sinceMs = nowMs;
      return nowMs - sinceMs < 4 * periodMs;
    }

    // registrazione vera di un QSO (OK nella finestra Log QSO, o registrazione automatica)
    enum class LoggedStep
    {
      AlreadyClosed,   // la MA l'aveva gia' chiuso in aria: solo la riga nel registro
      Advance,         // QSO in corso (bersaglio o campo DX): la MA va avanti adesso, come prima della voce 538
      Other            // un altro nominativo (finestra di un QSO vecchio, nominativo corretto a mano): non tocca la MA
    };
    // alone (voce 697): registrato senza il mio 73 (voce 649), quando il QSO era gia' stato lasciato. Col DX cancellato non c'e'
    // niente da chiudere: la MA aspettava un periodo in piu' e poi riaccendeva la TX col CQ
    inline LoggedStep loggedStep (bool closedBefore, QString const& loggedCall, QString const& target, QString const& hisCall,
                                  bool alone = false)
    {
      if (closedBefore) return LoggedStep::AlreadyClosed;
      if (target.isEmpty () && hisCall.isEmpty ()) return alone ? LoggedStep::Other : LoggedStep::Advance;   // niente da confrontare
      auto const b = Radio::base_callsign (loggedCall);
      if ((!target.isEmpty () && Radio::base_callsign (target) == b) || (!hisCall.isEmpty () && Radio::base_callsign (hisCall) == b))
        return LoggedStep::Advance;
      return LoggedStep::Other;
    }

    // voce 697: dopo un QSO si torna al CQ riaccendendo la TX, che il 73 ha spento. Un QSO registrato da solo non l'ha spenta
    // lui: se e' spenta l'ha spenta l'operatore, e resta spenta
    inline bool cqAfterLog (bool serving, bool alone, bool txOn) {return serving && (!alone || txOn);}

    // gruppo nella coda: «rispondi subito» (punteggio massimo), poi chi e' a meta' QSO con me, poi tutti gli altri
    template <class Entry>
    int queueRank (Entry const& e)
    {
      return e.score == std::numeric_limits<int>::max () ? 2 : e.qso ? 1 : 0;
    }

    // IC8TEM-Claude (10/12, voce 200, idea di F4NJU/FT8-Autopilot, GPL-3, «Priorité chemin favorable», codice
    // riscritto): stima semplice (0-100) di quanto e' aperta in questo momento la tratta fra il mio locatore e il
    // suo, dalla banda, dalla distanza e da giorno, notte e linea grigia ai due capi. SFI e Kp solo se noti
    // (<0 = non noti: NBMODES oggi non li scarica e per questo non si apre nessuna rete nuova). Serve SOLO come
    // spareggio fra due stazioni con lo stesso punteggio: le precedenze («rispondi subito», a meta' QSO,
    // punteggio) restano sopra. 50 = non si sa (locatore mancante, banda VHF senza modello).
    inline int pathScore (qint64 utcMs, double freqMHz, QString const& myGrid, QString const& hisGrid,
                          int sfi = -1, int kp = -1)
    {
      double la1 {0.0}, lo1 {0.0}, la2 {0.0}, lo2 {0.0};
      if (freqMHz <= 0.0 || freqMHz >= 30.0
          || !solar::gridToLatLon (myGrid, la1, lo1) || !solar::gridToLatLon (hisGrid, la2, lo2)) return 50;
      double const r = solar::kDeg;
      double const c = std::sin (la1 * r) * std::sin (la2 * r) + std::cos (la1 * r) * std::cos (la2 * r) * std::cos ((lo2 - lo1) * r);
      double const km = std::acos (qBound (-1.0, c, 1.0)) * 6371.0;
      double const e1 = solar::sunElevationDeg (utcMs, la1, lo1);
      double const e2 = solar::sunElevationDeg (utcMs, la2, lo2);
      // luce: 0 col sole 6 gradi sotto l'orizzonte (crepuscolo civile), 1 a 6 gradi sopra
      auto light = [] (double e) {return qBound (0.0, (e + 6.0) / 12.0, 1.0);};
      double const day = light (e1) * light (e2);                    // giorno ai due capi
      double const dark = (1.0 - light (e1)) * (1.0 - light (e2));   // buio ai due capi
      bool const grey = std::abs (e1) < 6.0 || std::abs (e2) < 6.0;  // un capo sulla linea grigia
      double s;
      if (freqMHz < 2.5)            // 160 m: solo col buio, vicino un po' anche di giorno
        s = 10.0 + 75.0 * dark + (km < 800.0 ? 20.0 * (1.0 - light (e1)) : 0.0);
      else if (freqMHz < 6.0)       // 80 e 60 m: buio per la distanza, di giorno solo vicino
        s = 15.0 + 65.0 * dark + (km < 1000.0 ? 30.0 * day : 0.0);
      else if (freqMHz < 8.0)       // 40 m
        s = 30.0 + 45.0 * dark + (km < 1500.0 ? 25.0 * day : 0.0);
      else if (freqMHz < 11.0)      // 30 m: buona quasi sempre, meglio col buio sulle lunghe distanze
        s = 45.0 + (km > 3000.0 ? 25.0 * dark : 15.0 * day);
      else if (freqMHz < 16.0)      // 20 m: giorno ai due capi, di notte chiude sulle lunghe distanze
        s = 25.0 + 55.0 * day + (km < 3000.0 ? 10.0 : 0.0) - (km > 3000.0 ? 15.0 * dark : 0.0);
      else                          // 17-10 m: serve il sole a tutti e due i capi
        s = 10.0 + 75.0 * day;
      if (grey && freqMHz < 16.0) s += 10.0;   // la linea grigia aiuta le bande basse e i 20 m
      if (sfi >= 0 && freqMHz >= 16.0) s += qBound (-20.0, (sfi - 100) / 2.0, 20.0);   // 17-10 m col flusso
      if (kp >= 0)
        {
          // tempesta geomagnetica: soffrono le tratte vicine ai poli
          double const midLat = std::abs (la1 + la2) / 2.0;
          if (kp >= 5 && midLat > 50.0) s -= 25.0;
          else if (kp >= 4 && midLat > 55.0) s -= 10.0;
        }
      return int (qBound (0.0, s, 100.0) + 0.5);
    }

    // ordine fra due punteggi uguali (coda della Multi Answer e Caccia): vince la tratta piu' aperta; con lo
    // spareggio spento path vale 0 per tutti e non cambia nulla
    inline bool pathBreaksTie (int score, int path, int bestScore, int bestPath)
    {
      return score == bestScore && path > bestPath;
    }

    // ordine della coda: prima il gruppo (6/12: DL5EAG mi mandava R+16 da quattro periodi ma con l'ordine per
    // distanza passavano davanti EX8ABQ e UK8APK, cliccati, a 4500 km; il suo QSO restava senza RR73), poi
    // punteggio piu' alto, a pari punteggio la tratta piu' aperta (voce 200), poi chi chiama da piu' tempo
    // IC8TEM-Claude (10/12, voce 182): il bonus/malus dell'andamento dell'SNR (trendAdj, vedi SnrTrend) vale
    // solo DENTRO il gruppo: «rispondi subito» > a meta' QSO > punteggio restano come prima. Il gruppo
    // «rispondi subito» (punteggio massimo) non lo somma mai (niente traboccamento dell'int).
    template <class Entry>
    int rankedScore (Entry const& e)
    {
      return queueRank (e) == 2 ? e.score : e.score + e.trendAdj;
    }

    template <class Entry>
    bool better (QList<Entry> const& q, int i, int best)
    {
      if (best < 0) return true;
      int const ri = queueRank (q[i]), rb = queueRank (q[best]);
      if (ri != rb) return ri > rb;
      // IC8TEM-Claude (11/12, unione 1.8.0 delle voci 182 e 200): prima il punteggio con l'andamento dell'SNR (182),
      // a pari punteggio la tratta piu' aperta (200, mai per «rispondi subito»), poi chi chiama da piu' tempo
      int const si = rankedScore (q[i]), sb = rankedScore (q[best]);
      if (si != sb) return si > sb;
      // «rispondi subito» (rank 2): conta l'ordine in cui l'operatore li ha promossi, la tratta no (revisione)
      if (ri < 2 && q[i].path != q[best].path) return pathBreaksTie (si, q[i].path, sb, q[best].path);
      return q[i].ms < q[best].ms;
    }

    // IC8TEM-Claude (10/12, voce 201, idea di F4NJU/FT8-Autopilot, GPL-3, «DXCC non validés LoTW uniquement»,
    // codice riscritto): il DXCC del candidato non e' ancora confermato su LoTW. Le conferme sono quelle che
    // NBMODES legge gia' dal log ADIF (LOTW_QSL_RCVD=Y) o dal rapporto scaricato da LoTW (WorkedBefore), senza
    // credenziali nuove. Se il log non ha nessuna conferma (rapporto LoTW mai caricato) non si sa nulla: false.
    // confirmedUpper: nomi DXCC (cty.dat) in maiuscolo con almeno un QSO confermato
    inline bool dxccUnconfirmed (QString const& country, QSet<QString> const& confirmedUpper)
    {
      return !confirmedUpper.isEmpty () && !country.trimmed ().isEmpty ()
        && !confirmedUpper.contains (country.trimmed ().toUpper ());
    }

    // spinta nella coda della Multi Answer per un DXCC non confermato (opzione accesa): sopra tutti quelli con la
    // stessa novita' (le novita' valgono 2000-3000 piu' la distanza, al massimo 400), senza toccare i gruppi
    // «rispondi subito» e «a meta' QSO», che stanno sopra al punteggio
    constexpr int kLotwUnconfirmedBonus = 1000;

    // il migliore della coda tra quelli ammessi (-1 se nessuno)
    template <class Entry, class Pred>
    int pickBest (QList<Entry> const& q, Pred allowed)
    {
      int best = -1;
      for (int i = 0; i < q.size (); ++i)
        if (allowed (q[i]) && better (q, i, best)) best = i;
      return best;
    }

    // voce 694 (IU1DOF, 22/12): il prossimo da servire. Chi e' stato scelto dall'operatore (clicked) va prima di chi mi chiama;
    // solo un QSO gia' a meta' (R+rapporto, RRR) gli passa davanti
    template <class Entry, class Pred>
    int pickNext (QList<Entry> const& q, Pred allowed)
    {
      int const best = pickBest (q, allowed);
      if (best < 0 || q[best].qso) return best;
      int const chosen = pickBest (q, [&allowed] (Entry const& e) {return e.clicked && allowed (e);});
      return chosen >= 0 ? chosen : best;
    }

    // voci 693 e 695 (IU1DOF, 22/12, IC8TEM: «Sì, tutte e quattro»): doppio clic su una stazione con la MA a uno slot. Prima
    // finiva sempre in coda fino alla decodifica dopo: a TX ferma la TX accesa dal clic partiva col CQ, e chi non rispondeva
    // si teneva la TX fino a prove finite
    struct ClickFacts
    {
      bool ft {true};          // FT8 o FT4 (nel Q65 Pile-up solo il clic a TX ferma)
      bool txWasOff {false};   // Abilita TX era spento: lo ha acceso questo clic
      bool finishing {false};  // il mio RR73/73 e' in aria o deve ancora partire
      bool busy {false};       // un bersaglio della MA, o un QSO dell'operatore
      bool answered {false};   // quella stazione mi ha gia' risposto: QSO avviato
      bool onAir {false};      // sto trasmettendo
      bool cqOnAir {false};    // ... ed e' il CQ: il cambio lo fa la voce 555
      bool hearsMe {true};     // la stazione cliccata non trasmette nel mio stesso periodo
    };

    enum class ClickStep
    {
      Queue,         // in coda: tocca a lei quando il QSO in corso e' finito
      Now,           // la chiamo subito
      AtNextDecode   // sto trasmettendo nel suo stesso periodo: prende il posto alla prossima decodifica
    };

    inline ClickStep clickStep (ClickFacts const& f)
    {
      if (f.finishing || (f.onAir && f.cqOnAir)) return ClickStep::Queue;
      if (!f.ft) return f.txWasOff && !f.onAir ? ClickStep::Now : ClickStep::Queue;
      if (f.busy && f.answered && !f.txWasOff) return ClickStep::Queue;
      if (f.onAir && !f.hearsMe) return f.busy ? ClickStep::AtNextDecode : ClickStep::Queue;
      return ClickStep::Now;
    }

    // voce 695: chi lascia il posto torna in coda come uno che mi chiama e basta: ne' «scelto» ne' «rispondi subito», se no
    // passerebbe di nuovo davanti a chi e' stato cliccato dopo di lui
    template <class Entry>
    Entry backToQueue (Entry e)
    {
      e.clicked = false;
      if (e.score == std::numeric_limits<int>::max ()) e.score = 0;
      return e;
    }

    // voce 695, il cambio rimandato (ClickStep::AtNextDecode): solo con la TX accesa, se nel frattempo non mi ha risposto e se
    // c'e' ancora una stazione cliccata che aspetta. Se no resta tutto com'e'
    enum class Yield {Now, Later, Never};
    inline Yield yieldStep (bool answered, bool chosenWaits, bool txOn)
    {
      return answered || !chosenWaits ? Yield::Never : txOn ? Yield::Now : Yield::Later;
    }

    // voce 694, ripetizioni finite: chi va servito prima di fermare la TX, un'altra stazione cliccata o un QSO a meta'
    template <class Entry>
    bool waitsForMe (Entry const& e) {return e.clicked || e.qso;}

    // voce 695, slot simultanei tutti occupati: lo slot da liberare per chi e' stato cliccato (-1 = nessuno). Solo chi non mi
    // ha mai risposto e non e' stato scelto dall'operatore; fra questi quello chiamato piu' volte
    template <class Slot>
    int slotToYield (QList<Slot> const& slotList)
    {
      int best = -1;
      for (int i = 0; i < slotList.size (); ++i)
        {
          auto const& s = slotList[i];
          if (s.clicked || s.answered || s.state != 0) continue;
          if (best < 0 || s.tries > slotList[best].tries) best = i;
        }
      return best;
    }

    // IC8TEM-Claude (10/12, voce 182, IC8TEM: «ok apri sessione e compila»): andamento dell'SNR di ogni stazione.
    // IDEA presa dal firmware sBITX di VU3EXH (FEATURES.md di github.com/vroOoms/sbitx-vu3exh: punteggio = SNR +
    // bonus a chi sale, malus a chi cala); codice riscritto da zero. Si ricordano al massimo 4 passaggi per
    // stazione (uno per periodo, il piu' forte), solo quelli degli ultimi kTrendMaxAge periodi; l'ultimo
    // confrontato con la media dei precedenti: almeno +3 dB sale, almeno -3 dB cala (le variazioni normali
    // dell'FT8 sono di 1-2 dB). Memoria limitata: al massimo kTrendMaxCalls stazioni.
    constexpr int kTrendSamples = 4;
    constexpr qint64 kTrendMaxAge = 8;      // periodi (2 minuti in FT8): chi chiama ogni 30 s ha 4 passaggi
    constexpr int kTrendDb = 3;
    constexpr int kTrendMaxCalls = 1000;

    // indice del periodo di una riga: giorno UTC di nowMs e secondi della riga (hhmmss); una riga di poco prima
    // della mezzanotte letta dopo la mezzanotte appartiene al giorno prima
    inline qint64 periodIndex (qint64 nowMs, int lineSecOfDay, double trPeriod)
    {
      if (trPeriod <= 0.0) return 0;
      qint64 const daySec = 86400;
      qint64 const nowSec = nowMs / 1000;
      qint64 day = nowSec / daySec;
      if (lineSecOfDay > nowSec % daySec + 3600) --day;
      return qint64 ((day * daySec + lineSecOfDay) / trPeriod);
    }

    class SnrTrend
    {
    public:
      struct Sample {qint64 period; int snr;};

      void note (QString const& call, qint64 period, int snr)
      {
        if (call.isEmpty ()) return;
        // IC8TEM-Claude (11/12, voce 182, revisione): un indice molto piu' basso dell'ultimo (da FT4 a FT8: gli
        // indici FT4 sono il doppio) bloccava la pulizia e teneva i vecchi SNR FT4 come «ultimi»: si riparte da zero
        if (period < lastPrune_ - kTrendMaxAge) clear ();
        if (period > lastPrune_) {prune (period); lastPrune_ = period;}
        auto it = calls_.find (call);
        if (it == calls_.end ())
          {
            if (calls_.size () >= kTrendMaxCalls) return;   // banda piena: i nuovi aspettano la pulizia
            it = calls_.insert (call, {});
          }
        auto& v = it.value ();
        for (auto& s : v)
          if (s.period == period) {s.snr = std::max (s.snr, snr); return;}   // piu' passate dello stesso periodo
        v.append ({period, snr});
        std::sort (v.begin (), v.end (), [] (Sample const& a, Sample const& b) {return a.period < b.period;});
        while (v.size () > kTrendSamples) v.removeFirst ();
      }

      // +1 sale, -1 cala, 0 stabile o non noto (meno di 2 passaggi recenti)
      int trend (QString const& call, qint64 period) const
      {
        auto const it = calls_.constFind (call);
        if (it == calls_.cend ()) return 0;
        int n = 0, sum = 0, last = 0;
        bool haveLast = false;
        for (int i = it.value ().size () - 1; i >= 0; --i)
          {
            auto const& s = it.value ()[i];
            if (period - s.period > kTrendMaxAge) break;
            if (!haveLast) {last = s.snr; haveLast = true;}
            else {sum += s.snr; ++n;}
          }
        if (!n) return 0;
        // confronto in decimi di dB per non perdere la media
        int const delta10 = last * 10 - sum * 10 / n;
        return delta10 >= kTrendDb * 10 ? 1 : delta10 <= -kTrendDb * 10 ? -1 : 0;
      }

      void prune (qint64 period)
      {
        for (auto it = calls_.begin (); it != calls_.end ();)
          it = it.value ().isEmpty () || period - it.value ().last ().period > kTrendMaxAge ? calls_.erase (it) : std::next (it);
      }

      int size () const {return calls_.size ();}
      void clear () {calls_.clear (); lastPrune_ = 0;}

    private:
      QHash<QString, QVector<Sample>> calls_;
      qint64 lastPrune_ {0};
    };

    // bonus +3, malus -5 (come l'idea di VU3EXH: chi cala e' peggio di chi sale e' meglio), in unita' del
    // punteggio: scale 1 se il punteggio e' in dB, 10 se e' in km/50 (+30 = 1500 km, -50 = 2500 km)
    inline int trendAdjust (int trend, int scale)
    {
      return trend > 0 ? 3 * scale : trend < 0 ? -5 * scale : 0;
    }

    // chi richiama ed e' gia' in coda resta al suo posto: si aggiornano solo i dati volatili e vale il
    // messaggio nuovo (rapporti e R+rapporto dimenticati). true = era gia' in coda
    template <class Entry>
    bool queueRefresh (QList<Entry>& q, Entry const& e)
    {
      for (auto& x : q)
        if (x.call == e.call)
          {
            x.line = e.line; x.snr = e.snr; x.hz = e.hz; x.ms = e.ms; x.first = e.first;
            x.sent.clear (); x.rcvd.clear (); x.grid.clear (); x.rFirst = false;
            x.tx1 = e.tx1;   // 6/12: vale l'ultimo messaggio (se ora mi chiama, niente piu' Tx1)
            x.qso = e.qso;   // 6/12: idem per «a meta' QSO» (R+rapporto o RRR)
            x.path = e.path; // 10/12 (voce 200): la tratta cambia con l'ora, vale quella dell'ultima chiamata
            x.trendAdj = e.trendAdj;   // 10/12, voce 182
            return true;
          }
      return false;
    }

    // si serve solo chi trasmette nel periodo opposto al mio (first: 1 pari, 0 dispari, -1 non noto)
    inline bool answerable (int first, bool txFirst) {return first < 0 || (first == 1) != txFirst;}

    // slot che occupano posto: chi ha gia' avuto l'RR73 in un periodo prima e aspetta la chiusura no
    template <class Slot>
    int busySlots (QList<Slot> const& slotList, QString const& period)
    {
      return int (std::count_if (slotList.cbegin (), slotList.cend (), [&period] (Slot const& s) {
          return !(s.state == 2 && s.rr73At != period);
        }));
    }

    // IC8TEM-Claude (31/12, voce 884, IC8TEM: «prima l'RR73»): slot portati a uno (numero o sblocco) con QSO aperti negli slot.
    // Prima si passava subito alla risposta in fila e chi aveva gia' mandato R+rapporto restava senza RR73 e fuori dal log.
    // Vero = gli slot si svuotano ancora, un messaggio per volta: mai due segnali con un solo slot permesso. A frequenza
    // cambiata no: l'RR73 andrebbe dove l'altro non ascolta
    inline bool slotsDraining (int allowed, int slotsInUse, quint64 dial, quint64 slotsDial)
    {
      return allowed <= 1 && slotsInUse > 0 && dial != 0 && dial == slotsDial;
    }

    // voce 884: chi aspetta ancora il rapporto lascia lo slot e torna in coda col punto a cui era; restano gli RR73
    template <class Slot, class Entry>
    int drainReports (QList<Slot>& slotList, QList<Entry>& queue)
    {
      int moved = 0;
      for (int i = 0; i < slotList.size ();)
        {
          auto const& sl = slotList[i];
          if (sl.state != 0) {++i; continue;}
          auto e = sl.entry;
          e.sent = sl.sent;
          e.rcvd = sl.rcvd;
          e.rFirst = sl.rFirst;
          e.tx1 = sl.tx1;
          e.answered = sl.answered;
          if (e.grid.isEmpty ()) e.grid = sl.grid;
          auto const& name = sl.call;
          if (!name.isEmpty () && std::none_of (queue.cbegin (), queue.cend (), [&name] (Entry const& q) {return q.call == name;}))
            {
              e.call = name;
              queue << e;
              ++moved;
            }
          slotList.removeAt (i);
        }
      return moved;
    }

    // «rispondi subito» con gli slot: la stazione va in cima alla coda (e la pulizia dei 16 periodi non la tocca)
    template <class Entry>
    void promoteToTop (QList<Entry>& q, int row, qint64 nowMs)
    {
      auto e = q.takeAt (row);
      e.score = std::numeric_limits<int>::max ();
      e.ms = nowMs;
      q.prepend (e);
    }

    // IC8TEM-Claude (18/12, voce 499, IC8TEM: «3 solo se non ha mai risposto»): chi ho preso dalla coda e non mi ha
    // mai risposto si lascia dopo 3 chiamate; chi mi ha risposto almeno una volta (a meta' QSO) segue l'impostazione
    // «prove per slot» (4 o piu', regola del 4/12). Un'impostazione sotto 3 vale per tutti. Stesso contatore di prima
    // (m_nbmMaTries in seriale, sl.tries negli slot): cambia solo il limite.
    int constexpr kSilentTries = 3;

    inline int triesLimit (int setting, bool answered)
    {
      int const s = std::max (1, setting);
      return answered ? s : std::min (s, kSilentTries);
    }

    // conta come risposta solo cio' che arriva in un periodo dopo quello in cui l'ho preso dalla coda (since): la sua
    // chiamata di partenza, anche ridecodificata in una passata successiva o dalla fase tardiva (L), non lo e'.
    // state 0 (gli mando il rapporto): conta un rapporto, R+rapporto o RRR; il locatore e' la sua chiamata ripetuta
    // (non mi ha copiato) e un RR73/73 e' di un QSO vecchio o d'altri. tx1 (gli mando il Tx1): conta anche il locatore.
    // state 1/2 (RR73): mi ha gia' mandato R+rapporto, e' a meta' QSO.
    // Seriale: state 1 da ROGER_REPORT in poi, tx1 = REPLYING (Tx1 in aria).
    // Caso raro lasciato apposta (sessione generale 18/12): since e' l'ultimo periodo decodificato, non quello della
    // mia prima TX. Con «rispondi subito» a meta' del periodo della stazione la sua chiamata gia' in aria (se porta il
    // rapporto) arriva in un periodo dopo since e conta come risposta: 4 prove invece di 3.
    inline bool afterStart (QString const& period, QString const& since) {return period != since;}

    inline bool answeredNow (QString const& w, int state, bool tx1, QString const& period, QString const& since)
    {
      if (w.isEmpty () || !afterStart (period, since)) return false;
      if (state != 0) return true;
      if (w == QLatin1String ("RR73") || w == QLatin1String ("73")) return false;
      return tx1 || isReport (w) || w == QLatin1String ("RRR");
    }

    template <class Slot>
    bool slotAnswered (Slot const& sl) {return sl.answered || sl.state != 0;}   // state 1/2: mi ha mandato R+rapporto

    // passo di uno slot con la terza parola che la stazione mi ha mandato nel periodo (w, vuota se niente)
    enum class SlotStep
    {
      Keep,              // resta (rapporto ripetuto, RR73 da mandare o da ripetere, prove non finite)
      RogerLaterPass,    // R+rapporto trovato in una passata successiva: al prossimo periodo RR73
      Closed,            // RR73 mandato e niente R ripetuto alla passata finale: slot chiuso
      NoAnswer           // prove finite alla passata finale: slot libero
    };

    // IC8TEM-Claude (6/12, IC8TEM: «nel multi answer se io clicco ed aggiungo un call, devi partire dal messaggio
    // tx1 e non dal tx2»): uno slot partito col Tx1 (nominativo e locatore) passa al QSO normale appena la stazione
    // mi risponde: col rapporto -> R+rapporto (come chi mi chiama col rapporto); col locatore -> il rapporto;
    // con R+rapporto/RRR -> RR73 (passo normale qui sotto). Un RR73/73 (QSO d'altri o vecchio) non conta.
    // true = gestito qui (lo slot resta); false = prosegue il passo normale.
    template <class Slot>
    bool tx1Answered (Slot& sl, QString const& w)
    {
      if (!sl.tx1 || sl.state != 0 || w.isEmpty () || w == QLatin1String ("RR73") || w == QLatin1String ("73")) return false;
      sl.tx1 = false;
      sl.tries = 0;
      if (isReport (w) && !w.startsWith ('R'))
        {
          sl.rcvd = w;
          sl.rFirst = true;
          return true;
        }
      return !isRoger (w, false, 0);
    }

    template <class Slot>
    SlotStep slotStep (Slot& sl, QString const& w, bool firstRun, bool finalPass, QString const& period, int maxTries,
                       bool recentlyLoggedCall, bool chosen = false)
    {
      // voce 694: scelto dall'operatore (chosen), maxTries sono le ripetizioni delle Impostazioni, 0 = nessun limite
      auto const over = [&sl, maxTries, chosen] {
          return chosen ? maxTries > 0 && sl.tries >= maxTries : sl.tries >= triesLimit (maxTries, slotAnswered (sl));
        };
      if (answeredNow (w, sl.state, sl.tx1, period, sl.since)) sl.answered = true;   // voce 499
      if (tx1Answered (sl, w)) return SlotStep::Keep;
      bool const roger = isRoger (w, sl.rFirst, sl.state);
      bool const hasReport = rogerHasReport (w);
      if (!firstRun)
        {
          // passata successiva: l'RR73 gia' deciso in questo periodo resta; si guarda chi aspetta il rapporto
          // e chi aveva gia' avuto l'RR73 in un periodo prima (si chiude solo alla passata finale)
          if (sl.state == 2 && sl.rr73At != period)
            {
              if (roger) {sl.state = 1; sl.tries = 0; sl.bye = partnerClosed (w, sl.rFirst); return SlotStep::Keep;}   // non ha copiato l'RR73: si ripete
              return finalPass ? SlotStep::Closed : SlotStep::Keep;
            }
          if (sl.state != 0)
            {
              if (hasReport) sl.bye = false;   // voce 831: l'RR73 dubbio della passata prima era un R+rapporto
              return SlotStep::Keep;
            }
          if (roger)
            {
              if (hasReport) sl.rcvd = w.mid (1);
              sl.bye = partnerClosed (w, sl.rFirst);   // voce 831
              sl.state = 1;
              sl.tries = 0;
              sl.logged = sl.logged || recentlyLoggedCall;   // niente doppioni
              return SlotStep::RogerLaterPass;
            }
          if (isReport (w)) sl.rcvd = w;
          return over () && finalPass ? SlotStep::NoAnswer : SlotStep::Keep;
        }
      if (sl.state == 2)
        {
          if (roger) {sl.state = 1; sl.tries = 0; sl.bye = partnerClosed (w, sl.rFirst); return SlotStep::Keep;}   // non ha copiato l'RR73: si ripete (senza registrare)
          return finalPass ? SlotStep::Closed : SlotStep::Keep;   // l'R ripetuto e debole arriva spesso solo nella finale
        }
      if (sl.state == 0 && roger)
        {
          if (hasReport) sl.rcvd = w.mid (1);
          sl.bye = partnerClosed (w, sl.rFirst);   // voce 831
          sl.state = 1;
          sl.tries = 0;
          sl.logged = sl.logged || recentlyLoggedCall;   // niente doppioni
          return SlotStep::Keep;
        }
      if (sl.state == 0 && isReport (w)) sl.rcvd = w;   // ha mandato il rapporto: il prossimo resta il mio
      ++sl.tries;
      return over () && finalPass ? SlotStep::NoAnswer : SlotStep::Keep;
    }

    // riga della fase tardiva (trovata dopo l'inizio della mia TX) per una stazione in uno slot
    enum class LateStep {None, Rr73Next, RepeatRr73};

    template <class Slot>
    LateStep lateLine (Slot& sl, QString const& w2, QString const& period, bool recentlyLoggedCall)
    {
      if (answeredNow (w2, sl.state, sl.tx1, period, sl.since)) sl.answered = true;   // voce 499: anche dalla fase tardiva
      if (tx1Answered (sl, w2)) return LateStep::None;   // 6/12: risposta al Tx1, al prossimo periodo il passo giusto
      bool const roger = isRoger (w2, sl.rFirst, sl.state);
      if (roger && (sl.state == 0 || (sl.state == 2 && sl.rr73At != period)))
        {
          if (rogerHasReport (w2)) sl.rcvd = w2.mid (1);
          bool const repeat = sl.state == 2;   // non ha copiato il mio RR73: si ripete senza registrare
          sl.bye = partnerClosed (w2, sl.rFirst);   // voce 831
          sl.state = 1;
          sl.tries = 0;
          sl.logged = sl.logged || repeat || recentlyLoggedCall;
          return repeat ? LateStep::RepeatRr73 : LateStep::Rr73Next;
        }
      if (sl.state == 0 && isReport (w2) && !w2.startsWith ('R')) sl.rcvd = w2;
      return LateStep::None;
    }

    // slot nuovo dalla coda: si parte da quello che la stazione mi ha mandato in questo periodo (rx)
    enum class SlotStart
    {
      Normal,             // rapporto (o R+rapporto se mi aveva chiamato col rapporto)
      SkipClosedLogged,   // ha gia' chiuso (RR73/73) ed e' registrato: non entra in uno slot
      ClosedNotLogged,    // ha chiuso ma il QSO non e' registrato: un RR73 e lo si registra
      FromRoger           // mi ha gia' mandato R+rapporto o RRR: si parte dall'RR73
    };

    template <class Slot>
    SlotStart slotStart (Slot& sl, QString const& rx, bool recentlyLoggedCall)
    {
      if (!rx.isEmpty ()) sl.tx1 = false;   // 6/12: in questo periodo mi ha gia' chiamato: si parte da li', non dal Tx1
      bool const closed = rx == QLatin1String ("RR73") || rx == QLatin1String ("73");
      if (closed && recentlyLoggedCall) return SlotStart::SkipClosedLogged;
      if (closed)
        {
          sl.bye = true;   // voce 831
          sl.state = 1;
          sl.rFirst = false;
          return SlotStart::ClosedNotLogged;
        }
      if (rx == QLatin1String ("RRR") || (rx.startsWith ('R') && isReport (rx)))
        {
          if (rx != QLatin1String ("RRR")) sl.rcvd = rx.mid (1);
          sl.bye = partnerClosed (rx, sl.rFirst);   // voce 831
          sl.state = 1;
          sl.rFirst = false;
          sl.logged = recentlyLoggedCall;
          return SlotStart::FromRoger;
        }
      if (!sl.rFirst && isReport (rx))
        {
          sl.rcvd = rx;
          sl.rFirst = true;
        }
      return SlotStart::Normal;
    }

    // messaggi del prossimo periodo. SMSG: un RR73 e un rapporto nuovo nello stesso messaggio (come il Fox):
    // il messaggio composto porta solo un rapporto senza R, pari da -30 a +32 (5 bit, collaudo 15 m 071130).
    // Si registra quando parte l'RR73, una volta sola per slot: logSlot (slot) prima di segnare logged.
    // evenReport (slot, nuovo) prima di cambiare un rapporto dispari.
    // 6/12: uno slot col Tx1 manda «suo mio locatore» (myGrid, 4 caratteri; senza locatore solo i due nominativi)
    // e non entra nel messaggio composto SMSG (porta solo rapporti). Nominativi non standard come genStdMsgs:
    // il mio non standard -> «<suo> mio» senza locatore; il suo non standard -> «<suo> mio locatore».
    // IC8TEM-Claude (6/12, IC8TEM: «non va il multi answer con i call composti», log 10:25-10:40 OZ99X): in FT8/FT4
    // (77 bit) un nominativo non standard (composto come EA8/OZ1ABC, o come OZ99X) si manda solo fra < > (hash), con
    // le regole di genStdMsgs: rapporto «<suo> mio -09» o «suo <mio> -09», RR73 «suo <mio> RR73» o «<suo> mio RR73».
    // Prima la MA componeva «OZ99X IC8TEM -09», che non si codifica: in aria andava «OZ99X IC8TEM» senza rapporto e
    // OZ99X non poteva rispondere (slot lasciato dopo 2 prove).
    // Revisione: accanto a un nominativo fra < > il packer (pack77_parse_type12_source) rifiuta un rapporto se l'altro
    // nominativo ha /P o /R: li si toglie (il QSO resta riconoscibile dal nominativo base). L'RR73 (tipo 4) li accetta.
    inline QString noPortableSuffix (QString c)
    {
      if (c.endsWith (QLatin1String ("/P"), Qt::CaseInsensitive) || c.endsWith (QLatin1String ("/R"), Qt::CaseInsensitive)) c.chop (2);
      return c;
    }

    inline QString calls77 (QString const& his, QString const& my, bool rr73)
    {
      // IC8TEM-Claude (12/12, voce 261, JTDX rc10 / MSHV): due nominativi non standard (o un /P davanti a un /R)
      // con la regola di MSHV in NbmTwoNonStd.hpp: prima il rapporto non partiva («<suo> mio» e basta)
      auto const two = nbm::twononstd::plan (my, his);
      if (two.active) return rr73 ? two.endCalls : two.rptCalls;
      bool const hisStd = Radio::is_standard_callsign (his);
      bool const myStd = Radio::is_standard_callsign (my);
      if (hisStd && myStd) return his + QLatin1Char (' ') + my;
      if (hisStd) return rr73 ? QStringLiteral ("<%1> %2").arg (his, my) : QStringLiteral ("%1 <%2>").arg (noPortableSuffix (his), my);
      if (myStd) return rr73 ? QStringLiteral ("%1 <%2>").arg (his, my) : QStringLiteral ("<%1> %2").arg (his, noPortableSuffix (my));
      return QStringLiteral ("<%1> %2").arg (his, my);   // tutti e due non standard: nessuna forma a 77 bit porta il rapporto
    }

    // voce 831: l'ultimo messaggio dello slot: 73 a chi ha gia' chiuso, se no RR73. Stesse forme per i nominativi non standard
    template <class Slot>
    QString finalWord (Slot const& sl) {return sl.bye ? QStringLiteral ("73") : QStringLiteral ("RR73");}

    template <class Slot>
    QString finalMessage (Slot const& sl, QString const& my) {return calls77 (sl.call, my, true) + QLatin1Char (' ') + finalWord (sl);}

    // voce 831: msg e' l'ultimo messaggio (RR73 o 73) per call? Anche composto SMSG: «X RR73; Y <io> -08»
    inline bool isFinalFor (QString const& msg, QString const& call)
    {
      auto const w = msg.section (QLatin1Char (';'), 0, 0).remove ('<').remove ('>').split (' ', Qt::SkipEmptyParts);
      return w.size () >= 2 && Radio::base_callsign (w.first ()) == Radio::base_callsign (call)
        && (w.last () == QLatin1String ("RR73") || w.last () == QLatin1String ("73"));
    }

    // il messaggio composto SMSG (come il Fox) porta due nominativi standard: un non standard va da solo
    inline bool smsgCall (QString const& call) {return Radio::is_standard_callsign (Radio::base_callsign (call));}

    template <class Slot, class LogSlot, class EvenReport>
    QStringList composeTx (QList<Slot>& slotList, bool smsg, QString const& my, QString const& period,
                           LogSlot logSlot, EvenReport evenReport, QString const& myGrid = QString {}, int maxMsgs = -1)
    {
      QList<int> reportIdx, rr73Idx;
      for (int i = 0; i < slotList.size (); ++i)
        {
          auto const& sl = slotList[i];
          bool const rr73 = sl.state == 1 || (sl.state == 2 && sl.rr73At == period);   // 2: deciso in una passata prima
          if (sl.state == 2 && !rr73) continue;   // RR73 gia' in aria il periodo prima: aspetto (si chiude alla finale)
          (rr73 ? rr73Idx : reportIdx) << i;
        }
      // IC8TEM-Claude (8/12, voce 49, IC8TEM: «compila i commit 17 e 49»; prova rr73BeyondSlotsLoggedWithoutTx): con
      // piu' RR73 che messaggi in aria (maxMsgs = slot) prima quelli gia' decisi in questo periodo (gia' registrati e
      // gia' nell'onda), poi i QSO nuovi da chiudere, per ultimi gli RR73 ripetuti di QSO registrati in un periodo
      // prima. Quelli che non ci stanno non si registrano e restano da chiudere al periodo dopo: mai un QSO a log
      // senza il suo RR73 in aria.
      auto const prio = [&slotList, &period] (int i) {
          auto const& sl = slotList[i];
          if (sl.state == 2 && sl.rr73At == period) return 0;
          return sl.logged ? 2 : 1;
        };
      std::stable_sort (rr73Idx.begin (), rr73Idx.end (), [&prio] (int a, int b) {return prio (a) < prio (b);});
      QStringList msgs;
      auto baseCall = [] (QString const& c) {return Radio::base_callsign (c);};
      for (int k : rr73Idx)
        {
          if (maxMsgs >= 0 && msgs.size () >= maxMsgs) break;   // non ci sta: resta da chiudere, non si registra
          auto& sl = slotList[k];
          auto const pair = std::find_if (reportIdx.begin (), reportIdx.end (), [&slotList] (int j) {
              return !slotList[j].rFirst && !slotList[j].tx1 && smsgCall (slotList[j].call);
            });
          if (smsg && !sl.bye && smsgCall (sl.call) && pair != reportIdx.end ())   // voce 831: il composto porta solo l'RR73
            {
              auto& nx = slotList[*pair];
              reportIdx.erase (pair);
              {
                int r = qBound (-30, nx.sent.toInt (), 32);
                if (r % 2) r -= 1;
                auto const even = QStringLiteral ("%1%2").arg (r < 0 ? '-' : '+').arg (qAbs (r), 2, 10, QChar ('0'));
                if (even != nx.sent)
                  {
                    evenReport (nx, even);
                    nx.sent = even;
                  }
              }
              msgs << QStringLiteral ("%1 RR73; %2 <%3> %4").arg (baseCall (sl.call), baseCall (nx.call), my, nx.sent);
            }
          else msgs << finalMessage (sl, my);
          if (!sl.logged) {logSlot (sl); sl.logged = true;}
          sl.state = 2;
          sl.rr73At = period;
        }
      for (int k : reportIdx)
        {
          auto const& sl = slotList[k];
          if (sl.tx1)
            {
              if (!Radio::is_standard_callsign (my)) msgs << QStringLiteral ("<%1> %2").arg (sl.call, my);
              // voce 261: due standard ma uno /P e l'altro /R non stanno in un tipo 1/2: «<suo> mio» (tipo 4)
              else if (Radio::is_standard_callsign (sl.call) && nbm::twononstd::plan (my, sl.call).active)
                msgs << nbm::twononstd::plan (my, sl.call).tx1;
              else if (!Radio::is_standard_callsign (sl.call))
                msgs << QStringLiteral ("<%1> %2 %3").arg (sl.call, noPortableSuffix (my), myGrid.left (4)).trimmed ();
              else msgs << QStringLiteral ("%1 %2 %3").arg (sl.call, my, myGrid.left (4)).trimmed ();
            }
          else msgs << calls77 (sl.call, my, false) + QLatin1Char (' ') + (sl.rFirst ? QStringLiteral ("R") : QString {}) + sl.sent;
        }
      return msgs;
    }

    // IC8TEM-Claude (22/12, voce 611, revisione della 590; registro dell'8/12, FT4: la fase tardiva finisce a 6,2-7,4 s, 168
    // volte su 168 prima della fine del periodo): la riga e' del periodo ancora in corso, quindi la mia TX deve ancora
    // partire e la risposta e' quella normale, senza limite di secondi. Col PC avanti andava per caso (per l'orologio di
    // Windows era gia' il periodo dopo); con l'orologio giusto si rispondeva un giro dopo
    inline bool linePeriodOpen (qint64 nowMs, double trPeriodS, QString const& linePeriod)
    {
      qint64 const per = qint64 (trPeriodS * 1000.0 + 0.5);
      if (per <= 0 || linePeriod.size () < 6) return false;
      return linePeriod.left (6) == QDateTime::fromMSecsSinceEpoch (nowMs / per * per, Qt::UTC).toString (QStringLiteral ("hhmmss"));
    }

    // IC8TEM-Claude (6/12, IC8TEM: «se entro 3 secondi prelevi una decodifica in multianswer la puoi inserire in
    // chiamata sul periodo, se hai la coda vuota»; log 11:30:02 DK1ZB trovato dalla fase tardiva a 2,2 s e servito
    // solo un periodo dopo): una riga raccolta a periodo iniziato si serve subito (onda rifatta a TX in corso) solo se
    // e' del periodo appena prima di quello attuale (quello a cui si risponde adesso) e siamo entro limitS secondi
    inline bool answerInPeriod (qint64 nowMs, double trPeriodS, QString const& linePeriod, double limitS)
    {
      qint64 const per = qint64 (trPeriodS * 1000.0 + 0.5);
      if (per <= 0 || linePeriod.size () < 6) return false;
      qint64 const start = nowMs / per * per;
      if (nowMs - start > qint64 (limitS * 1000.0)) return false;
      return linePeriod.left (6) == QDateTime::fromMSecsSinceEpoch (start - per, Qt::UTC).toString (QStringLiteral ("hhmmss"));
    }

    // Riga tardiva «gia' superata» (va solo in coda, senza toccare lo stato del periodo della MA): non e' del periodo
    // che la MA sta elaborando (maPeriod) e o e' piu' vecchia del periodo appena finito, o la MA e' gia' passata al
    // periodo in corso (in FT8 le passate anticipate a 11,8-13,5 s lo aprono prima della fine: una riga lenta del
    // periodo prima non deve riportarlo indietro e cancellare le risposte gia' raccolte)
    inline bool lateLineStale (qint64 nowMs, double trPeriodS, QString const& linePeriod, QString const& maPeriod)
    {
      if (linePeriod == maPeriod || linePeriodOpen (nowMs, trPeriodS, linePeriod)) return false;   // voce 611
      if (!answerInPeriod (nowMs, trPeriodS, linePeriod, trPeriodS)) return true;
      qint64 const per = qint64 (trPeriodS * 1000.0 + 0.5);
      return maPeriod == QDateTime::fromMSecsSinceEpoch (nowMs / per * per, Qt::UTC).toString (QStringLiteral ("hhmmss"));
    }

    // IC8TEM-Claude (5/12, IC8TEM: «CQ sul free slot, come avviene per MSHV»): con almeno un QSO in corso e
    // meno messaggi che slot, un CQ in coda agli altri sulla frequenza dello slot libero (base + 60 Hz per slot).
    // Uno solo; senza QSO in corso niente (resta il CQ normale). Restituisce true se l'ha aggiunto.
    // Revisione: conta gli slot occupati (usedSlots), non i messaggi: con SMSG due QSO stanno in un messaggio solo.
    // IC8TEM-Claude (31/12, voce 860, IC8TEM: slot simultanei anche in FT4, coi limiti dell'FT8, spenti di serie): un segnale
    // FT8 e' largo 50 Hz, uno FT4 83: coi 60 Hz dell'FT8 due FT4 vicini si coprirebbero. A 100 Hz cinque segnali sommati si
    // leggono tutti (provato col decoder a -14 dB)
    inline int slotStepHz (QString const& mode) {return mode == QLatin1String ("FT4") ? 100 : 60;}

    template <typename PairList>
    bool addCqFreeSlot (PairList& txMsgs, bool on, int nmax, int usedSlots, QString const& cq, int base, int step = 60)
    {
      if (!on || nmax <= 1 || txMsgs.isEmpty () || usedSlots >= nmax || int (txMsgs.size ()) >= nmax
          || !cq.startsWith (QLatin1String ("CQ ")))
        return false;
      txMsgs << qMakePair (cq, base + step * int (txMsgs.size ()));
      return true;
    }

    // IC8TEM-Claude (22/12, voce 555): onda rifatta a TX in corso: chi e' gia' in aria resta sulla sua frequenza (gli RR73
    // passano davanti ai rapporti e con «base + 60 Hz per posto» gli altri messaggi si spostavano a meta' trasmissione).
    // Chi entra adesso prende il primo posto libero.
    template <typename PairList>
    void keepFrequencies (PairList& txMsgs, PairList const& wave, int base, int step = 60)
    {
      auto const who = [] (QString s) {
          auto const w = s.remove ('<').remove ('>').section (' ', 0, 0);
          return w == QLatin1String ("CQ") ? w : Radio::base_callsign (w);
        };
      QList<int> used;
      QList<int> toPlace;
      for (int i = 0; i < txMsgs.size (); ++i)
        {
          int hz = -1;
          for (auto const& m : wave)
            if (who (m.first) == who (txMsgs[i].first) && !used.contains (m.second)) {hz = m.second; break;}
          if (hz < 0) toPlace << i;
          else {txMsgs[i].second = hz; used << hz;}
        }
      for (int i : toPlace)
        {
          int hz = base;
          while (used.contains (hz)) hz += step;
          txMsgs[i].second = hz;
          used << hz;
        }
    }

    // il CQ dello slot libero non nomina nessuno: conta come QSO solo cio' che non e' un CQ
    template <typename PairList>
    int qsoMessages (PairList const& txMsgs)
    {
      return int (std::count_if (txMsgs.cbegin (), txMsgs.cend (),
                                 [] (auto const& m) {return !m.first.startsWith (QLatin1String ("CQ "));}));
    }

    // IC8TEM-Claude (18/12, voce 499, IC8TEM: «Ferma MA e Caccia»): banda cambiata dalla manopola della radio con la
    // Multi Answer o la Caccia W&P+ accese. Prima la coda restava quella della banda vecchia e la MA rispondeva, sulla
    // banda nuova, a chi l'aveva chiamata sull'altra. Ora, se il CAT legge una banda diversa da quella su cui lavorano,
    // NBMODES ferma TX, MA e Caccia e svuota la coda. Non sono un cambio di banda:
    //  - un piccolo spostamento dentro la stessa banda (la banda resta quella);
    //  - le letture della banda di TRASMISSIONE di lavoro quando e' diversa da quella di ricezione: lo split «Fake It»
    //    porta il VFO sulla frequenza TX durante la trasmissione (e a volte ci resta un attimo dopo), e col crossband
    //    (B2) o col QO-100 con due transverter (RX 10 GHz, TX 2,4 GHz) quella frequenza e' su un'altra banda. Nello
    //    split sulla stessa banda le letture della TX sono gia' sulla banda di lavoro;
    //  - le letture fuori banda o vuote (manopola che attraversa il bordo, lettura sbagliata del CAT): si aspetta;
    //  - i cambi chiesti da NBMODES (pulsanti delle bande, bande programmate, rotazione, QSY, ripristino della
    //    frequenza): la banda di lavoro diventa quella nuova (moved) e per kAfterRequestMs le letture non contano
    //    (la radio ci arriva dopo, e prima puo' ancora dire la frequenza vecchia).
    // La TX in corso non conta: con la MA che trasmette a ogni periodo FT8 (12,6 s su 15) una pausa dopo la TX non
    // lascerebbe mai spazio al controllo. Una banda nuova vale solo se dopo kConfirmMs e' ancora quella (confirm): una
    // lettura isolata non ferma niente. Se la radio torna sulla banda di lavoro prima, niente.
    class BandKnobGuard
    {
    public:
      static constexpr qint64 kAfterRequestMs = 5000;
      static constexpr qint64 kConfirmMs = 1500;
      static constexpr qint64 kGiveUpMs = 60000;   // banda incerta (fuori banda, VFO di TX) per un minuto: si lascia

      enum class Act {Nothing, Wait, Stop};

      // banda valida per decidere: «OOB» (fuori dalle bande) o vuota no
      static bool validBand (QString const& band)
      {
        return !band.isEmpty () && band.compare (QLatin1String ("OOB"), Qt::CaseInsensitive) != 0;
      }

      // ogni lettura della radio. band = banda della RX adesso; txBand = banda della TX (dial di trasmissione) adesso;
      // active = MA o Caccia accese (col CAT in linea). Wait: richiamare confirm fra kConfirmMs. Stop: fermare tutto
      Act observe (qint64 now, QString const& band, QString const& txBand, bool active)
      {
        if (!active)
          {
            // spente: la banda di lavoro segue la radio, cosi' all'accensione e' gia' quella giusta
            settle (band, txBand);
            candidate_.clear ();
            return Act::Nothing;
          }
        if (!validBand (home_)) {settle (band, txBand); candidate_.clear (); return Act::Nothing;}
        if (band == home_)
          {
            settle (band, txBand);
            candidate_.clear ();
            return Act::Nothing;
          }
        if (!validBand (band) || txArtifact (band)
            || (lastRequest_ && now - lastRequest_ >= 0 && now - lastRequest_ < kAfterRequestMs))
          return candidate_.isEmpty () ? Act::Nothing : Act::Wait;
        if (band != candidate_)
          {
            candidate_ = band;
            candidateSince_ = now;
          }
        return Act::Wait;
      }

      // kConfirmMs dopo una lettura con la banda nuova: e' ancora quella?
      Act confirm (qint64 now, QString const& band, bool active)
      {
        // spente nel frattempo, o NBMODES ha cambiato banda lui (moved toglie la candidata)
        if (!active || candidate_.isEmpty ()) {candidate_.clear (); return Act::Nothing;}
        if (band == home_) {candidate_.clear (); return Act::Nothing;}   // la radio e' tornata
        if (!validBand (band) || txArtifact (band))
          {
            if (now - candidateSince_ >= kGiveUpMs) {candidate_.clear (); return Act::Nothing;}
            return Act::Wait;   // si riguarda dopo
          }
        if (band != candidate_)
          {
            // un'altra banda ancora (manopola che gira): si riparte da quella
            candidate_ = band;
            candidateSince_ = now;
            return Act::Wait;
          }
        if (now - candidateSince_ < kConfirmMs) return Act::Wait;
        stoppedFrom_ = home_;
        home_ = band;
        homeTx_.clear ();
        candidate_.clear ();
        return Act::Stop;
      }

      // NBMODES ha chiesto una frequenza: la banda di lavoro e' quella chiesta (vuota: solo l'ora della richiesta)
      void moved (qint64 now, QString const& band = {}, QString const& txBand = {})
      {
        lastRequest_ = now ? now : 1;
        if (validBand (band)) settle (band, txBand);
        candidate_.clear ();
      }

      QString home () const {return home_;}
      QString homeTx () const {return homeTx_;}
      QString candidate () const {return candidate_;}
      QString stoppedFrom () const {return stoppedFrom_;}   // banda di lavoro prima dell'ultimo Stop

    private:
      void settle (QString const& band, QString const& txBand)
      {
        if (!validBand (band)) return;
        home_ = band;
        if (validBand (txBand)) homeTx_ = txBand;
      }

      // lettura del VFO di trasmissione (Fake It) quando la TX di lavoro e' su un'altra banda
      bool txArtifact (QString const& band) const
      {
        return validBand (homeTx_) && homeTx_ != home_ && band == homeTx_;
      }

      QString home_;
      QString homeTx_;
      QString candidate_;
      QString stoppedFrom_;
      qint64 candidateSince_ {0};
      qint64 lastRequest_ {0};
    };
  }
}

#endif
