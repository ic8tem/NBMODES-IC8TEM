// NBMODES-IC8TEM - spezzoni WAV dei ping MSK144 (GPLv3)
// IC8TEM-Claude (6/12, voce 9a, IC8TEM: «solo i ping decodificati, uno spezzone corto per decodifica»): con
// «Salva le decodificate» in MSK144 non si salva piu' l'intero periodo ma un WAV breve per ogni ping decodificato.
// Funzione pura: dagli istanti delle decodifiche ai tratti di campioni da salvare (le decodifiche vicine, per
// esempio due righe dello stesso ping, finiscono in un solo spezzone). La prova test_nbm_ping_wav.
#ifndef NBM_PING_WAV_HPP
#define NBM_PING_WAV_HPP

#include <QDateTime>
#include <QString>
#include <QVector>
#include <QtGlobal>
#include <algorithm>
#include <cmath>

namespace nbm
{
  // IC8TEM-Claude (11/12, voce 182 = 139 del piano, dalla voce 93: «in tratti senza TX il WAV prende il nome del
  // periodo DOPO»): sui WAV del tester del 9/12 il nome era giusto (ICRD = fine del periodo del nome, IK8IUQ solo nei
  // file :00 come le sue decodifiche dal vivo); sbagliata era l'etichetta delle righe di fine periodo, gia' corretta
  // dalla voce 96. Resta un difetto vero: fastSink calcolava il nome con l'orologio grezzo del PC, mentre il Detector
  // fa cominciare i periodi con l'orologio corretto (voce 2, fino a ±3 s). Con T/R 5 s e PC indietro di oltre ~1,6 s il
  // salvataggio (dal 92% alla fine del periodo) cade, sull'orologio grezzo, prima di meta' periodo: nome del periodo
  // prima, e a meta' finestra il nome cambiava (nbmSavePingWavs programmava due serie di spezzoni). T/R 10-30 s: giusto.
  // Regola di WSJT-X (secondi interi), ora sull'orologio corretto: prima di meta' periodo il salvataggio e' del
  // periodo appena finito, dopo meta' di quello in corso. Solo T/R sotto i 60 s (MSK144, FSK441, modi veloci).
  inline qint64 wavPeriodStartMs (qint64 nowMs, double trPeriod)
  {
    qint64 const periodMs = qMax<qint64> (1000, qRound64 (trPeriod * 1000.0));
    qint64 into = nowMs % periodMs;
    if (into < 0) into += periodMs;
    qint64 start = nowMs - into;
    // salvataggio subito dopo la fine: periodo appena finito. Secondi interi come WSJT-X (con T/R 5 s: 0-2 s prima)
    if (double (into / 1000) < trPeriod / 2.0) start -= periodMs;
    return start;
  }

  // nome del WAV (senza cartella ne' .wav): «yyMMdd_hhmmss» dell'inizio del periodo, ora UTC
  inline QString wavPeriodName (qint64 nowMs, double trPeriod)
  {
    return QDateTime::fromMSecsSinceEpoch (wavPeriodStartMs (nowMs, trPeriod), Qt::UTC).toString ("yyMMdd_hhmmss");
  }

  struct PingSlice
  {
    int first {0};    // primo campione
    int count {0};    // numero di campioni
    double t {0.0};   // secondi dall'inizio del periodo della prima decodifica dello spezzone (per il nome)
  };

  // times: secondi dall'inizio del periodo; total: campioni disponibili; before/after: secondi tenuti prima e dopo
  // l'istante della decodifica.
  // IC8TEM-Claude (10/12, voce 148, IC8TEM: «ma possiamo correggere il salvataggio dei wave a 5sec?»): erano 0,5 + 1,5 s;
  // i 53 WAV di JT6M del 10/12 21:27-21:33 duravano 2,01 s e decoder6m di MSHV ne vuole almeno 3,9 (wsjt1_jt6m):
  // non si potevano rianalizzare. Ora 1 + 4 s, e vicino al bordo del periodo la finestra si sposta per restare di 5 s
  inline QVector<PingSlice> pingSlices (QVector<double> times, int sampleRate, int total,
                                        double before = 1.0, double after = 4.0)
  {
    QVector<PingSlice> out;
    if (sampleRate <= 0 || total <= 0) return out;
    std::sort (times.begin (), times.end ());
    for (double const t : times)
      {
        if (!std::isfinite (t) || t < 0) continue;
        int a = std::max (0, int (std::floor ((t - before) * sampleRate)));
        int b = std::min (total, int (std::ceil ((t + after) * sampleRate)));
        if (b <= a) continue;
        int const want = int (std::ceil ((before + after) * sampleRate));
        if (b - a < want)   // tagliata dal bordo: si sposta verso l'interno del periodo (voce 148)
          {
            if (b == total) a = std::max (0, b - want);
            else if (a == 0) b = std::min (total, want);
          }
        if (!out.isEmpty () && a <= out.last ().first + out.last ().count)
          {
            auto& last = out.last ();   // si sovrappone al precedente: lo allunga
            last.count = std::max (last.first + last.count, b) - last.first;
          }
        else
          out.append ({a, b - a, t});
      }
    return out;
  }
}

#endif
