// NBMODES-IC8TEM - blocco della TX fra istanze (GPLv3)
// IC8TEM-Claude (10/12, voce 212, IC8TEM: «si procedi»): due o piu' NBMODES aperti insieme (istanze con
// --rig-name) non trasmettono mai nello stesso momento, se l'operatore lo chiede. Idea presa dal «transmit
// interlock» di WS-Hub di WA1HCO (github.com/wa1hco/WS-Hub): radio che condividono un'antenna o una banda non
// trasmettono insieme. Del progetto si e' presa solo l'idea, il codice e' scritto da zero.
//
// Come funziona: una parola di 64 bit in una memoria condivisa con nome (una per gruppo di blocco), cambiata solo
// con compare_exchange (niente semafori: se un'istanza muore a meta', non resta niente di bloccato).
//   parola = PID del proprietario (32 bit alti) | battito (32 bit bassi, decimi di secondo di un orologio
//   monotono comune a tutti i processi: GetTickCount64 su Windows).
// - 0 = libero.
// - Chi parte con la TX prova a prendere la parola; se c'e' un altro proprietario vivo e col battito fresco, la TX
//   e' impedita.
// - Mentre trasmette il proprietario rinfresca il battito (ogni 100 ms, guiUpdate); a fine TX libera la parola.
// - Mai bloccata per sempre: un proprietario il cui processo non esiste piu' si scavalca subito; uno vivo ma fermo
//   (programma bloccato) dopo kExpireTicks senza battito. Un battito «nel futuro» oltre la scadenza (parola
//   sporca) vale come scaduto.
// Solo funzioni pure: le prova test_nbm_tx_lock. La memoria condivisa e' in NbmTxLockShared.cpp.
#ifndef NBM_TX_LOCK_HPP
#define NBM_TX_LOCK_HPP

#include <QString>
#include <QtGlobal>
#include <atomic>

namespace nbm
{
  namespace txlock
  {
    using Word = quint64;

    static_assert (ATOMIC_LLONG_LOCK_FREE == 2, "serve un atomico di 64 bit senza lock per la memoria condivisa");

    // 20 s senza battito = proprietario bloccato: il gruppo torna libero (un programma che si chiude male e il cui
    // processo sparisce si scavalca subito, senza aspettare)
    constexpr quint32 kExpireTicks = 200;   // decimi di secondo

    inline Word pack (quint32 pid, quint32 tick) {return (Word (pid) << 32) | Word (tick);}
    inline quint32 ownerOf (Word w) {return quint32 (w >> 32);}
    inline quint32 beatOf (Word w) {return quint32 (w & 0xffffffffu);}

    // eta' del battito in decimi (aritmetica modulare: l'orologio a 32 bit gira dopo 13 anni). Negativa = battito
    // scritto un attimo dopo la nostra lettura dell'orologio.
    inline qint32 ageOf (Word w, quint32 now) {return qint32 (now - beatOf (w));}

    // battito fresco: ne' piu' vecchio della scadenza ne' piu' avanti di lei (parola sporca)
    inline bool fresh (Word w, quint32 now, quint32 expire = kExpireTicks)
    {
      qint32 const a = ageOf (w, now);
      return a >= -qint32 (expire) && a <= qint32 (expire);
    }

    enum class Result {Acquired, Refreshed, Busy};

    struct Outcome
    {
      Result result;
      quint32 owner;     // chi ha il gruppo (me se Acquired/Refreshed)
      qint32 ageTicks;   // eta' del suo battito (solo Busy)
      bool yielded {false};   // Busy perche' questa istanza ha ceduto il turno (owner = chi aspettava)
    };

    // prova a prendere il gruppo per la TX. 'alive (pid)' dice se il processo esiste ancora.
    // Mai attese: o si prende subito o si risponde Busy (si riprova al giro dopo di guiUpdate).
    template <typename Alive>
    Outcome acquire (std::atomic<Word>& word, quint32 me, quint32 now, Alive alive, quint32 expire = kExpireTicks)
    {
      Word cur = word.load ();
      for (int attempt = 0; attempt < 8; ++attempt)
        {
          quint32 const owner = ownerOf (cur);
          if (owner == me)
            {
              if (word.compare_exchange_strong (cur, pack (me, now))) return {Result::Refreshed, me, 0};
              continue;   // 'cur' riletto da compare_exchange
            }
          if (owner != 0 && fresh (cur, now, expire) && alive (owner))
            return {Result::Busy, owner, ageOf (cur, now)};
          // libero, scaduto o proprietario morto: lo prende solo chi trova la parola ancora uguale
          if (word.compare_exchange_strong (cur, pack (me, now))) return {Result::Acquired, me, 0};
        }
      return {Result::Busy, ownerOf (cur), ageOf (cur, now)};   // contesa continua: si riprova fra 100 ms
    }

    // battito mentre si trasmette; false = il gruppo non e' piu' nostro (preso da un altro perche' eravamo fermi
    // oltre la scadenza)
    inline bool refresh (std::atomic<Word>& word, quint32 me, quint32 now)
    {
      Word cur = word.load ();
      while (ownerOf (cur) == me)
        if (word.compare_exchange_weak (cur, pack (me, now))) return true;
      return false;
    }

    // fine della TX: libera solo se il gruppo e' ancora nostro
    inline bool release (std::atomic<Word>& word, quint32 me)
    {
      Word cur = word.load ();
      while (ownerOf (cur) == me)
        if (word.compare_exchange_weak (cur, Word {0})) return true;
      return false;
    }

    // IC8TEM-Claude (11/12, revisione voce 212): turno alternato. Due istanze sulla stessa parita' partono insieme a
    // ogni periodo e vincerebbe sempre la stessa (chi arriva prima al giro di guiUpdate): l'altra non trasmetterebbe
    // mai. Chi resta fuori si annota come «in attesa» (waiter = PID | battito); chi ha trasmesso per ultimo
    // (lastOwner), se trova il gruppo libero e un'altra istanza viva in attesa da poco, le lascia il turno.
    // Mai per sempre: si cede solo mentre l'attesa e' fresca (waitFresh, il chiamante passa 2 periodi + 5 s) e, se
    // l'altra non si fa viva subito, al massimo per kYieldGraceTicks; poi si trasmette lo stesso. Due TX insieme non
    // possono nascere da qui: cedere rende solo piu' prudenti, la parola si prende sempre e solo con compare_exchange.
    constexpr quint32 kYieldGraceTicks = 20;   // 2 s

    // 'yieldSince' e' di questa istanza (non condiviso): quando si e' cominciato a cedere in questo tentativo
    template <typename Alive>
    bool yieldTurn (Word waiter, quint32 lastOwner, quint32 me, quint32 now, quint32 waitFresh, quint32& yieldSince,
                    Alive alive)
    {
      quint32 const w = ownerOf (waiter);
      if (lastOwner != me || w == 0 || w == me || !fresh (waiter, now, waitFresh) || !alive (w))
        {
          yieldSince = 0;
          return false;
        }
      // tentativo nuovo (il precedente e' di oltre 10 s fa): si ricomincia a contare
      if (!yieldSince || quint32 (now - yieldSince) > 5 * kYieldGraceTicks) yieldSince = now ? now : 1u;   // 0 = «non si sta cedendo»
      bool const waiterTrying = ageOf (waiter, now) >= 0 && ageOf (waiter, now) <= qint32 (kYieldGraceTicks);
      return waiterTrying || quint32 (now - yieldSince) < kYieldGraceTicks;
    }

    // acquire con il turno alternato: la usa Shared::acquire, la prova test_nbm_tx_lock
    template <typename Alive>
    Outcome acquireTurn (std::atomic<Word>& word, std::atomic<Word>& waiter, std::atomic<quint32>& lastOwner, quint32 me,
                         quint32 now, quint32 waitFresh, quint32& yieldSince, Alive alive, quint32 expire = kExpireTicks)
    {
      Word const cur = word.load ();
      bool const free = ownerOf (cur) == 0 || !fresh (cur, now, expire) || !alive (ownerOf (cur));
      if (free && ownerOf (cur) != me)
        {
          Word const w = waiter.load ();
          if (yieldTurn (w, lastOwner.load (), me, now, waitFresh, yieldSince, alive))
            return {Result::Busy, ownerOf (w), ageOf (w, now), true};
        }
      else
        yieldSince = 0;
      auto const out = acquire (word, me, now, alive, expire);
      if (out.result == Result::Acquired)
        {
          yieldSince = 0;
          // eravamo noi ad aspettare: l'attesa e' finita
          Word w = waiter.load ();
          while (ownerOf (w) == me && !waiter.compare_exchange_weak (w, Word {0})) {}
        }
      else if (out.result == Result::Busy)
        waiter.store (pack (me, now));   // rimasti fuori: il prossimo turno e' nostro
      return out;
    }

    // fine della TX con il turno alternato: chi libera diventa «l'ultimo che ha trasmesso»
    inline bool releaseTurn (std::atomic<Word>& word, std::atomic<quint32>& lastOwner, quint32 me)
    {
      if (!release (word, me)) return false;
      lastOwner.store (me);
      return true;
    }

    // chi tiene il gruppo adesso (0 = nessuno o scaduto), per la finestra e per la prova a vista
    template <typename Alive>
    quint32 holder (Word w, quint32 now, Alive alive, quint32 expire = kExpireTicks)
    {
      quint32 const owner = ownerOf (w);
      return owner != 0 && fresh (w, now, expire) && alive (owner) ? owner : 0;
    }

    // gruppo scritto dall'operatore: maiuscole/minuscole e spazi ai lati non contano; vuoto = «1»
    inline QString normalizeGroup (QString const& g)
    {
      auto const s = g.simplified ().toLower ();
      return s.isEmpty () ? QStringLiteral ("1") : s;
    }

    // nome della memoria condivisa del gruppo (FNV-1a: stabile fra un avvio e l'altro e fra le istanze)
    inline QString sharedName (QString const& group)
    {
      quint32 h = 2166136261u;
      for (QChar const ch : normalizeGroup (group))
        {
          h ^= ch.unicode ();
          h *= 16777619u;
        }
      return QStringLiteral ("NBMODES-TXLOCK-v2-%1").arg (h, 8, 16, QLatin1Char {'0'});
    }
  }
}

#endif
