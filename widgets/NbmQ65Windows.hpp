// NBMODES-IC8TEM - Q65, FTOL multiplo a finestre strette: la parte della finestra principale (GPLv3)
// IC8TEM-Claude (22/12, voce 564, ex 175/195 = proposta Q4 di studi/PROPOSTE-Q65.md; IC8TEM: «q65 avevo in testa di
// creare un sistema per abbassare l'ftol al minimo e creare un ascolto multiplo di spettro audio spezzettato»): le
// finestre le cerca il decoder (lib/qra/q65/q65_windows.f90, lib/q65_decode.f90). Qui sta solo quello che serve alla
// finestra principale: tempo massimo, bit da passare al decoder, riga di riepilogo, frequenze dei chiamanti. Larghezza
// e passo stanno in una tabella sola, quella del decoder (q65_window_plan.h). Funzioni pure: test_nbm_q65_windows.
#ifndef NBM_Q65_WINDOWS_HPP
#define NBM_Q65_WINDOWS_HPP

#include <algorithm>
#include <cstdio>
#include <cstring>

#include <QString>
#include <QVector>

#include "lib/qra/q65/q65_window_plan.h"

namespace nbm
{
  namespace q65win
  {
    // chiave nel .ini; spento di serie: chi non lo accende non vede nessun cambiamento
    inline char const * settingsKey () {return "NBM/Q65MultiFtol";}

    // nexp_decode, bit liberi nel Q65: 16 = acceso, 17-23 = tempo massimo in decimi di secondo dall'inizio della
    // decodifica (0 = senza limite). Li legge lib/decoder_engine.f90. Non i bit 8-15: li' jt9 in streaming e l'FST4
    // mettono il livello del noise blanker, e le finestre si accenderebbero senza che nessuno le chieda (revisione)
    constexpr int kOnFlag = 1 << 16;
    constexpr int kTenthsShift = 17;
    constexpr int kTenthsMax = 127;

    // IC8TEM-Claude (23/12, voce 716, IC8TEM: «aggiungi la voce nel menu del Q65 per accendere la Bessel»): bit 24, nel Q65
    // la metrica di Bessel prima dei modelli con evanescenza (nel FT8 lo stesso bit e' la compensazione AGC). Accesa di serie
    // (IC8TEM il 23/12, dopo le misure: «Accendila di serie»); chi l'ha spenta dal menu la ritrova spenta
    inline char const * besselKey () {return "NBM/Q65Bessel";}
    constexpr bool kBesselDefault = true;
    constexpr int kBesselFlag = 1 << 24;
    inline int besselBit (bool q65, bool on) {return q65 && on ? kBesselFlag : 0;}

    // Fino a quando le finestre possono lavorare, in decimi di secondo dall'inizio della decodifica, compresa quella
    // normale. La decodifica parte a 13,8 s nei 15 s, 27,6 nei 30 (28,8 con «Decode after EME delay»), 56,4 nei 60,
    // 117,5 nei 120, 296,6 nei 300 (MainWindow::fixStop): se dopo tocca a me trasmettere, la risposta deve essere pronta
    // prima dell'inizio del periodo (restano 1,2 | 2,4 o 1,2 | 3,6 | 2,5 | 3,4 s), con 0,2-0,4 s per la finestra
    // principale. Solo in ascolto c'e' piu' tempo, ma si finisce molto prima della decodifica successiva. Un WAV aperto
    // a mano non ha fretta: nessun limite, stesso risultato su ogni PC.
    inline int maxTenths (int periodSeconds, bool emeDelay, bool txMayFollow, bool fromDisk = false)
    {
      if (fromDisk) return 0;
      switch (periodSeconds)
        {
        case 15: return txMayFollow ? 10 : 40;
        case 30: return txMayFollow ? (emeDelay ? 9 : 20) : 80;
        case 60: return txMayFollow ? 32 : 120;
        case 120: return txMayFollow ? 22 : 120;
        case 300: return txMayFollow ? 30 : 120;
        }
      return 10;
    }

    // IC8TEM-Claude (25/12, voce 791, IC8TEM: «Avviso e basta»): quanto manca all'inizio del periodo dopo quando parte la
    // decodifica (stessi tempi di maxTenths), 0 = periodo sconosciuto
    inline int untilNextPeriodMs (int periodSeconds, bool emeDelay)
    {
      switch (periodSeconds)
        {
        case 15: return 1200;
        case 30: return emeDelay ? 1200 : 2400;
        case 60: return 3600;
        case 120: return 2500;
        case 300: return 3400;
        }
      return 0;
    }

    // Il PC non ci sta dietro: con le finestre strette la decodifica finisce a periodo gia' iniziato in 3 degli ultimi 5
    // periodi in cui poteva toccare a me trasmettere. Avvisa una volta sola, fino a reset (). Non riduce niente: nessuna
    // decodifica persa. Se era in ritardo gia' la decodifica normale la colpa non e' delle finestre, e non conta
    class LateWatch
    {
    public:
      static constexpr int kWindow = 5;
      static constexpr int kLate = 3;
      void reset () {last_ = 0; warned_ = false;}
      // limitMs 0 = non tocca a me, o WAV aperto a mano: il periodo non conta
      bool observe (long long elapsedMs, long long windowsMs, int limitMs)
      {
        if (limitMs <= 0) return false;
        bool const late = elapsedMs > limitMs && elapsedMs - windowsMs <= limitMs;
        last_ = ((last_ << 1) | unsigned (late)) & ((1u << kWindow) - 1);
        int n = 0;
        for (int i = 0; i < kWindow; ++i) n += int ((last_ >> i) & 1u);
        if (warned_ || !late || n < kLate) return false;
        return warned_ = true;
      }
    private:
      unsigned last_ {0};
      bool warned_ {false};
    };

    // Nel periodo dopo puo' toccare a me trasmettere? Non basta guardare «Abilita TX»: a fine decodifica la TX la
    // riaccende il programma, con la Multi Answer (prossimo della coda, o CQ), l'Aggancio e le attese W&R e W&P
    // (revisione: li' la risposta partiva in ritardo, col tempo piu' lungo del solo ascolto)
    inline bool txMayFollow (bool txOn, bool multiAnswer, bool callArm, bool waitFeatures, bool dxCall)
    {
      return txOn || multiAnswer || callArm || (waitFeatures && dxCall);
    }

    inline int decodeBits (int tenths)
    {
      return kOnFlag | (std::max (0, std::min (tenths, kTenthsMax)) << kTenthsShift);
    }

    // Riga di riepilogo del decoder, prima di <DecodeFinished>: finestre provate, saltate perche' il tempo era finito,
    // tempo speso. Non e' una decodifica: va solo nel registro
    struct Summary
    {
      int done {0};
      int skipped {0};
      int ms {0};
    };

    inline bool isSummary (char const * line)
    {
      return line && !std::strncmp (line, "<Q65Windows>", 12);
    }

    // «<Q65Windows> done=N skipped=M ms=T»; falso (e out com'era) se la riga e' rotta
    inline bool parseSummary (char const * line, Summary * out)
    {
      if (!isSummary (line) || !out) return false;
      Summary s;
      int used {0};
      if (std::sscanf (line, "<Q65Windows> done=%9d skipped=%9d ms=%9d%n", &s.done, &s.skipped, &s.ms, &used) != 3) return false;
      if (s.done < 0 || s.skipped < 0 || s.ms < 0) return false;
      for (auto const * rest = line + used; *rest; ++rest)
        if (*rest != ' ' && *rest != '\r' && *rest != '\n') return false;
      *out = s;
      return true;
    }

    // Finestre dei chiamanti disegnate sulla cascata, oltre a quella di RX: con piu' di cosi' non si leggerebbe niente
    constexpr int kMaxDrawnCallers = 24;

    // Riga dell'elenco Pile-up (lib/get_q3list.f90, formato 1000: numero, punto, frequenza in 6 caratteri, nominativo...):
    // la frequenza del chiamante, 0 se la riga non e' in quel formato
    inline int callerHz (QString const& row)
    {
      if (row.size () < 9 || row.at (2) != QLatin1Char ('.')) return 0;
      bool ok {false};
      int const hz = row.mid (3, 6).trimmed ().toInt (&ok);
      return ok && hz > 0 && hz < 6000 ? hz : 0;
    }

    // Le frequenze da segnare: al massimo kMaxDrawnCallers, i chiamanti sentiti da meno tempo (colonna delle ore), come
    // fa il decoder che parte dai piu' recenti. L'elenco arriva invece in ordine di frequenza
    template <class Rows> QVector<int> recentCallers (Rows const& rows)
    {
      struct Caller {int hz; double hours;};
      QVector<Caller> found;
      for (QString const& row : rows)
        {
          int const hz = callerHz (row);
          if (!hz) continue;
          bool ok {false};
          double const hours = row.mid (28, 7).trimmed ().toDouble (&ok);
          found.append (Caller {hz, ok ? hours : 1e6});
        }
      std::stable_sort (found.begin (), found.end (), [] (Caller const& a, Caller const& b) {return a.hours < b.hours;});
      QVector<int> list;
      for (auto const& caller : found)
        {
          if (list.size () >= kMaxDrawnCallers) break;
          if (!list.contains (caller.hz)) list.append (caller.hz);
        }
      return list;
    }
  }
}

#endif
