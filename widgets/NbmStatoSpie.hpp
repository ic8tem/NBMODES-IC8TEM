// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 452, analisi del registro di IK3BNO; IC8TEM: «Sì, in fila sul layout»): regole del
// riquadro Stato, senza Qt Widgets, provate da tests/unit/common/test_nbm_stato_spie.cpp.
//  - spia AUDIO: isteresi sulle fasce (IK3BNO a 45 dB: 28 righe «alto»/«OK» in 6 minuti) e fascia «ingresso saturo»
//    quando la scheda audio taglia prima del Vol RX (la spia misura dopo il volume e diceva «OK»);
//  - conteggio delle decodifiche: nei periodi senza righe restava quello del periodo prima.
#ifndef NBM_STATO_SPIE_HPP
#define NBM_STATO_SPIE_HPP

#include <QDateTime>
#include <QString>

namespace nbm
{
  namespace spie
  {
    // fasce della spia AUDIO: 0 troppo basso, 1 basso, 2 OK, 3 alto, 4 troppo alto, 5 ingresso della scheda saturo,
    // 6 muto (IC8TEM-Claude, 22/12, voce 574, IK0NHT: con l'audio tutto a zero diceva «alza il livello»)
    enum AudioBand {TooLow = 0, Low = 1, Ok = 2, High = 3, TooHigh = 4, Clipped = 5, Silent = 6};

    struct AudioParams
    {
      float low {10.f};      // sotto: troppo basso
      float ok {20.f};       // sotto: basso
      float high {45.f};     // sopra: alto
      float tooHigh {65.f};  // sopra: troppo alto
      float peak {85.f};     // picco da qui in su: troppo alto
      float silent {1.f};    // sotto, col picco a zero: muto
      float unmute {12.f};   // da «muto» si esce col picco da qui in su (4 unita'), o con la media da silent in su
      float hyst {2.f};      // per scendere di fascia il livello deve andare 2 dB sotto il confine (45 su, 43 giu')
    };

    // fascia senza memoria, come prima della voce 452
    inline int rawAudioBand (float avg, float peakDb, AudioParams const& p = {})
    {
      if (avg < p.low) return TooLow;
      if (avg < p.ok) return Low;
      if (peakDb >= p.peak || avg > p.tooHigh) return TooHigh;
      if (avg > p.high) return High;
      return Ok;
    }

    // prev = fascia mostrata adesso (-1 all'inizio). Si sale subito; si scende solo quando il livello e' sotto il
    // confine meno l'isteresi (e, da «troppo alto», anche il picco). Con l'ingresso saturo vince sempre «saturo»;
    // quando smette si torna alla fascia del livello, senza isteresi
    inline int audioBand (float avg, float peakDb, int prev, bool inputClipped = false, AudioParams const& p = {})
    {
      if (inputClipped) return Clipped;
      // muto: nessun campione oltre ±1, da una decina di secondi. IC8TEM-Claude (22/12, voce 574, revisione): se ne esce con
      // un'isteresi, come dalle altre fasce. Il rumore proprio di una scheda a 16 bit alterna picco 0 e 6 dB: la spia
      // saltava fra «muto» e «troppo basso» fino a cento volte al minuto, ogni volta col layout della finestra da rifare
      if (avg < p.silent && (peakDb <= 0.f || (prev == Silent && peakDb < p.unmute))) return Silent;
      int const raw = rawAudioBand (avg, peakDb, p);
      if (prev < TooLow || prev > TooHigh || raw >= prev) return raw;
      float const bound[] = {p.low, p.ok, p.high, p.tooHigh};   // confine fra la fascia i e la i+1
      int band = prev;
      while (band > raw)
        {
          bool const below = avg < bound[band - 1] - p.hyst
            && (band != TooHigh || peakDb < p.peak - p.hyst);
          if (!below) break;
          --band;
        }
      return band;
    }

    // ingresso saturo «adesso»: un periodo di sola ricezione con abbastanza campioni a fondo scala (stessa soglia
    // dell'avviso della voce 231, 40 campioni) finito da non piu' di due periodi
    inline bool clippedRecently (qint64 lastClipMs, qint64 nowMs, double trPeriodSec)
    {
      if (lastClipMs < 0 || nowMs < lastClipMs) return false;
      return nowMs - lastClipMs <= qint64 (2. * trPeriodSec * 1000.) + 2000;
    }

    // conteggio delle decodifiche: chiave (hhmmss UTC, come le righe FT8/FT4) del periodo appena decodificato
    inline QString periodKey (QDateTime const& seqStart)
    {
      return seqStart.isValid () ? seqStart.toUTC ().toString (QStringLiteral ("hhmmss")) : QString {};
    }

    // true = l'ultima riga contata e' di un altro periodo: il periodo appena decodificato non ha righe
    inline bool countIsStale (QString const& statKey, QString const& periodKey)
    {
      return !periodKey.isEmpty () && statKey != periodKey;
    }
  }
}

#endif
