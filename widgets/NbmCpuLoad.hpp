// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 531 (19/12, IT9SVJ: «inserisci nelle impostazioni generali una linguetta o pillola che si
// chiami CPU LOAD: li riporti tutte le impostazioni di ZAP NB2 decoder sensibile etc etc etc. classifichi tutte
// queste opzioni ed esprimi un giudizio circa il carico di lavoro. magari riporti pure il carico in MB che proviene
// dal popup»).
//
// Logica pura della linguetta «CPU LOAD» (nbm::CpuLoadPage): catalogo delle opzioni che pesano su CPU e RAM, classe
// di carico, giudizio per il PC su cui gira, stima del totale e «Profilo leggero per PC vecchi». Niente widget qui,
// cosi' si prova in tests/unit/common/test_nbm_cpu_load.cpp.
//
// Unita' (come lo studio della voce 390, memoria/studio-cpu-ram-12dic.md): CPU in % MEDIA di UN core di un PC vecchio,
// che vale circa un terzo di un core dell'i7-7700 (quindi 3 x la % misurata sull'i7), costo IN PIU' rispetto
// all'opzione spenta; RAM in MB di memoria vera in piu'. Numeri «misurati» = presi dagli studi 390/462/481/487/490
// (sull'i7, riportati al core lento); gli altri sono stime ragionate sul codice (il campo measured lo dice).
#ifndef NBM_CPU_LOAD_HPP
#define NBM_CPU_LOAD_HPP

#include <QtGlobal>
#include <QByteArray>
#include <QVector>
#include <QPair>
#include <algorithm>

namespace nbm
{
  namespace cpuload
  {
    // classi di carico (soglie della voce 531)
    enum class Load {Light = 0, Medium = 1, Heavy = 2, VeryHeavy = 3};

    // leggero: < 3% di un core lento e < 20 MB; medio: 3-15% o 20-60 MB; pesante: 15-40% o 60-150 MB;
    // molto pesante: oltre il 40% o oltre 150 MB, oppure un processo in piu' che decodifica a ogni periodo
    constexpr double kMediumCpu = 3, kHeavyCpu = 15, kVeryHeavyCpu = 40;
    constexpr double kMediumRam = 20, kHeavyRam = 60, kVeryHeavyRam = 150;

    inline Load classify (double cpuPct, double ramMB, bool extraDecoder = false)
    {
      if (extraDecoder || cpuPct > kVeryHeavyCpu || ramMB > kVeryHeavyRam) return Load::VeryHeavy;
      if (cpuPct >= kHeavyCpu || ramMB >= kHeavyRam) return Load::Heavy;
      if (cpuPct >= kMediumCpu || ramMB >= kMediumRam) return Load::Medium;
      return Load::Light;
    }

    // PC vecchio = 2 core o meno, oppure 4 GB di RAM o meno (Windows ne dichiara un po' meno di 4096 MB;
    // 0 = RAM non nota: decide solo il numero dei core)
    constexpr double kWeakRamMB = 4096 + 512;
    inline bool weakPc (int cores, double totalRamMB)
    {
      return cores <= 2 || (totalRamMB > 0 && totalRamMB <= kWeakRamMB);
    }

    enum class Advice {Fine = 0, Careful = 1, NotRecommended = 2};

    // giudizio per QUESTO PC: sui PC vecchi «medio» chiede attenzione, «pesante» e «molto pesante» sono sconsigliati;
    // sui PC piu' forti solo «molto pesante» chiede attenzione
    inline Advice advise (Load load, int cores, double totalRamMB)
    {
      bool const weak = weakPc (cores, totalRamMB);
      switch (load)
        {
        case Load::Light: return Advice::Fine;
        case Load::Medium: return weak ? Advice::Careful : Advice::Fine;
        case Load::Heavy: return weak ? Advice::NotRecommended : Advice::Fine;
        case Load::VeryHeavy: return weak ? Advice::NotRecommended : Advice::Careful;
        }
      return Advice::Fine;
    }

    // un valore di un'opzione a scelta (es. profondita' della decodifica); costi rispetto al valore piu' leggero
    struct Choice
    {
      char const * label;   // QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", ...)
      double cpu;
      double ram;
      bool extraDecoder;
    };

    // un'opzione del catalogo. kind: casella (acceso/spento) o scelta fra valori
    struct Option
    {
      char const * id;        // nome stabile (aggancio dalla finestra principale o dalle Impostazioni)
      int group;              // indice in groupNames ()
      char const * name;      // QT_TRANSLATE_NOOP ("nbm::CpuLoadPage", ...)
      char const * where;     // dove si cambia oggi (testo per il fumetto)
      char const * when;      // quando pesa (sempre, a ogni periodo, solo in MSK144...)
      double cpu;             // casella: costo da accesa
      double ram;
      bool extraDecoder;      // un processo in piu' che decodifica a ogni periodo
      bool measured;          // numeri da misure vere (studi 390/462/481/487/490) o stima
      bool lightOff;          // il profilo leggero la spegne (o mette lightValue)
      QVector<Choice> choices;   // vuoto = casella
      int lightValue;         // scelta: valore del profilo leggero (casella: 0 = spenta)
      char const * note;      // nota breve sul perche' (puo' essere nullptr)
      bool ft8 = true;        // conta nella stima del totale (FT8); false = solo in altri modi (MSK144, Q65, MS...)
      char const * needs = nullptr;   // id di una casella da cui dipende (es. motori della fase tardiva): spenta = costo 0
    };

    inline bool isChoice (Option const& o) {return !o.choices.isEmpty ();}

    // costo dell'opzione col valore v (casella: 0/1; scelta: indice). Valori fuori campo = nessun costo
    inline QPair<double, double> cost (Option const& o, int v)
    {
      if (!isChoice (o)) return v ? qMakePair (o.cpu, o.ram) : qMakePair (0., 0.);
      if (v < 0 || v >= o.choices.size ()) return {0., 0.};
      return {o.choices[v].cpu, o.choices[v].ram};
    }

    // classe col valore v; per una casella spenta la classe che avrebbe accesa (la colonna dice «quanto pesa se la
    // accendi»)
    inline Load loadOf (Option const& o, int v)
    {
      if (!isChoice (o)) return classify (o.cpu, o.ram, o.extraDecoder);
      if (v < 0 || v >= o.choices.size ()) return Load::Light;
      auto const& c = o.choices[v];
      return classify (c.cpu, c.ram, c.extraDecoder);
    }

    // il programma di base (finestra principale + decoder FT8, vista normale, con i valori leggeri del catalogo), dallo
    // studio 490 (1.11.0, 2 core, FT8 con registrazioni affollate): GUI 2% e decoder 10-30% di un core i7, cioe' circa
    // 6% + 30-90% di un core lento; memoria in uso della GUI 121-125 MB, del decoder circa 40 MB. Il regolatore del
    // carico del decoder (livelli 0-6) toglie lavoro quando il PC non ce la fa: la stima e' quella a PC libero.
    // IC8TEM-Claude (19/12, voce 531, IT9SVJ, revisione): i 70% misurati erano con i valori di serie (3 cicli, sottopassaggio,
    // sfoltimento automatico) che il catalogo conta gia' a parte (20 + 10 + 15): qui resta solo il resto, 25%
    constexpr double kBaseCpu = 25;
    constexpr double kBaseRam = 165;

    struct Estimate
    {
      double cpuOneCore {0};   // % di un core lento
      double cpuOfPc {0};      // % di tutto il PC lento con quei core
      double ramMB {0};
    };

    // stima del totale in FT8 con i valori di 'values' (stesso ordine del catalogo; -1 = stato non noto, non conta).
    // Le opzioni di altri modi (ft8 = false) e quelle la cui casella madre (needs) e' spenta non contano
    inline Estimate estimate (QVector<Option> const& opts, QVector<int> const& values, int cores)
    {
      Estimate e;
      e.cpuOneCore = kBaseCpu;
      e.ramMB = kBaseRam;
      for (int i = 0; i < opts.size () && i < values.size (); ++i)
        {
          if (values[i] < 0 || !opts[i].ft8) continue;
          if (opts[i].needs)
            {
              int j = 0;
              while (j < opts.size () && qstrcmp (opts[j].id, opts[i].needs)) ++j;
              if (j < opts.size () && j < values.size () && values[j] == 0) continue;   // la casella madre e' spenta
            }
          auto const c = cost (opts[i], values[i]);
          e.cpuOneCore += c.first;
          e.ramMB += c.second;
        }
      e.cpuOfPc = e.cpuOneCore / std::max (1, cores);
      return e;
    }

    // profilo leggero: (indice, valore nuovo) delle opzioni da cambiare. Si toccano solo quelle con lightOff, il cui
    // stato e' noto e diverso dal valore leggero; le altre restano come le ha scelte l'operatore.
    // IC8TEM-Claude (19/12, voce 531, IT9SVJ, revisione): mai verso un valore piu' pesante (chi ha gia' 1 ciclo o la sensibilita'
    // minima resta li'), e le figlie di una casella spenta o che si spegne adesso (motori della fase tardiva) non si
    // toccano: non costano niente e alcune stanno solo nel file delle impostazioni
    inline QVector<QPair<int, int>> lightProfile (QVector<Option> const& opts, QVector<int> const& values)
    {
      QVector<QPair<int, int>> out;
      auto offAfter = [&] (char const * id) {
        for (int j = 0; j < opts.size () && j < values.size (); ++j)
          if (!qstrcmp (opts[j].id, id))
            return values[j] == 0 || (opts[j].lightOff && !isChoice (opts[j]));
        return false;
      };
      for (int i = 0; i < opts.size () && i < values.size (); ++i)
        {
          auto const& o = opts[i];
          if (!o.lightOff || values[i] < 0) continue;
          if (o.needs && offAfter (o.needs)) continue;
          int const want = isChoice (o) ? o.lightValue : 0;
          if (values[i] == want) continue;
          if (isChoice (o))
            {
              auto const now = cost (o, values[i]), light = cost (o, want);
              if (light.first > now.first || (light.first == now.first && light.second >= now.second)) continue;
            }
          out.append ({i, want});
        }
      return out;
    }

    // gruppi della linguetta, nell'ordine in cui si mostrano
    QVector<char const *> groupNames ();
    // il catalogo (NbmCpuLoadCatalog.cpp)
    QVector<Option> const& options ();
  }
}

#endif
