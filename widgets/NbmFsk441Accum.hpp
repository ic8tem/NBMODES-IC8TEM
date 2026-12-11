// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 150, IC8TEM: «ok apri una nuova sessione e compila»): FSK441, somma dei ping deboli dello
// stesso periodo e vincolo del QSO. Due idee prese da FSK441-PLUS di GW4WND (https://github.com/Nythbran23/FSK441-PLUS,
// src/fsk441rx/accumulator.rs e demod.rs), licenza MIT, Copyright (c) Nythbran23 / GW4WND. Qui sono riscritte in C++
// (nessuna riga di codice copiata), con l'allineamento di fase e le soglie rifatti per il decoder FSK441 di MSHV.
//
// 1. Somma dei ping deboli. Un periodo FSK441 puo' avere piu' ping brevi della stessa stazione (stessa frequenza,
//    DF entro +-40 Hz), ognuno troppo debole per una riga sua; portano pero' pezzi dello stesso messaggio ripetuto.
//    Per ogni ping il decoder da' la probabilita' di ciascuno dei 48 caratteri FSK441 in ogni posizione (dalle energie
//    dei 4 toni dei 3 dit del carattere, come demod.rs). Qui i pezzi si allineano sulla fase del messaggio che si
//    ripete (periodo P del messaggio e spostamento di ogni pezzo scelti per il massimo accordo) e le probabilita' si
//    sommano pesate con il quadrato della forza del ping (CCF di chk441) e con la confidenza del carattere. La riga
//    che ne esce si marca con una ★.
// 2. Vincolo del QSO. Se sono noti il mio nominativo e quello del DX, nella somma i caratteri che possono comparire nei
//    messaggi IARU del QSO («DX MIO», «MIO DX», «CQ DX», rapporti 26..59, «R26», «RRR», «73») si moltiplicano per 2,5 e
//    gli altri per 0,15 (valori di FSK441-PLUS): un segnale forte vince comunque. In FSK441-PLUS il vincolo e'
//    l'unione, posizione per posizione, dei caratteri di tutti i messaggi a tutte le fasi: a tutte le fasi ogni
//    posizione vede ogni carattere, quindi e' semplicemente l'insieme dei caratteri dei messaggi (cosi' qui).
//
// Funzioni pure, solo libreria standard (le usa DecoderMs di MSHV, nel suo thread): prova in
// tests/unit/common/test_nbm_fsk441_accum.cpp.
#ifndef NBM_FSK441_ACCUM_HPP
#define NBM_FSK441_ACCUM_HPP

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

namespace nbm
{
  namespace fsk441acc
  {
    // caratteri FSK441 di MSHV (c_FSK441_RX, config_msg_all.h): indice = 16*dit0 + 4*dit1 + dit2
    inline char const * charset48 () {return " 123456789.,?/# $ABCD FGHIJKLMNOPQRSTUVWXY 0EZ*!";}
    // gli stessi senza doppioni (lo spazio compare 4 volte): la somma lavora su questi 45
    inline char const * alphabet () {return " 123456789.,?/#$ABCDFGHIJKLMNOPQRSTUVWXY0EZ*!";}
    constexpr int kN = 45;
    using Probs = std::array<float, kN>;

    inline int alphaIndex (char c)
    {
      char const * p = std::strchr (alphabet (), std::toupper (static_cast<unsigned char> (c)));
      return c && p ? int (p - alphabet ()) : -1;
    }

    // probabilita' dei caratteri dalle energie dei 4 toni dei 3 dit (come char_probs_at di demod.rs): ogni dit si
    // normalizza, la probabilita' di un indice e' il prodotto delle tre, poi gli indici con lo stesso carattere si
    // sommano. Il primo dit non porta mai il tono 4 (e' la fase del sincronismo), quindi gli indici sono 0..47
    inline Probs charProbs (double const e0[4], double const e1[4], double const e2[4])
    {
      auto const norm = [] (double const e[4], double p[4]) {
          double const t = std::max (1e-30, e[0] + e[1] + e[2] + e[3]);
          for (int k = 0; k < 4; ++k) p[k] = std::max (0.0, e[k]) / t;
        };
      double p0[4], p1[4], p2[4];
      norm (e0, p0); norm (e1, p1); norm (e2, p2);
      Probs out {};
      double tot = 0;
      for (int c = 0; c < 48; ++c)
        {
          double const p = p0[c / 16] * p1[(c / 4) % 4] * p2[c % 4];
          int const a = alphaIndex (charset48 ()[c]);
          out[a] += float (p);
          tot += p;
        }
      if (tot > 1e-30) for (auto & v : out) v = float (v / tot);
      return out;
    }

    // un ping: le probabilita' dei suoi caratteri e le misure del decoder
    struct Fragment
    {
      std::vector<Probs> probs;
      double weight {1.0};   // forza del ping (CCF di chk441, rapporto sul fondo)
      double df {0.0};       // Hz
      double t {0.0};        // s dall'inizio del periodo
      int ms {0};            // larghezza del ping
      int db {0};            // forza in dB (picco del ping)
      double f0 {0.0};       // frequenza del ping (spec441 di MSHV, colonna 7 delle righe)
    };

    // vincolo del QSO: caratteri possibili nei messaggi che il DX puo' mandarmi
    struct Constraint
    {
      bool active {false};
      std::array<bool, kN> valid {};
      std::string my, his;
    };

    inline std::string upperTrim (std::string s)
    {
      std::string out;
      for (char c : s) if (!std::isspace (static_cast<unsigned char> (c))) out += char (std::toupper (static_cast<unsigned char> (c)));
      return out;
    }

    // attivo solo con entrambi i nominativi (almeno 3 caratteri ciascuno): senza, non si favorisce nulla
    inline Constraint makeConstraint (std::string const& myCall, std::string const& hisCall)
    {
      Constraint c;
      c.my = upperTrim (myCall);
      c.his = upperTrim (hisCall);
      if (c.my.size () < 3 || c.his.size () < 3 || c.my == c.his) return c;
      std::vector<std::string> msgs {c.his + ' ' + c.my, c.my + ' ' + c.his, "CQ " + c.his, "RRR", "73"};
      for (char d1 = '2'; d1 <= '5'; ++d1)
        for (char d2 = '6'; d2 <= '9'; ++d2)
          msgs.push_back (c.my + ' ' + c.his + ' ' + d1 + d2 + " R" + d1 + d2);
      for (auto const& m : msgs)
        for (char ch : m)
          {
            int const a = alphaIndex (ch);
            if (a >= 0) c.valid[a] = true;
          }
      c.active = true;
      return c;
    }

    // 2,5 ai caratteri possibili, 0,15 agli altri (FSK441-PLUS); la normalizzazione si fa dopo
    inline void applyConstraint (Constraint const& c, Probs & p)
    {
      if (!c.active) return;
      for (int k = 0; k < kN; ++k) p[k] *= c.valid[k] ? 2.5f : 0.15f;
    }

    struct Params
    {
      double dfTol {40.0};        // Hz: stesso gruppo (stessa stazione)
      double confMin {0.15};      // posizioni del ping con meno confidenza: silenzio, non entrano
      int minPeriod {3};          // lunghezza del messaggio che si ripete, spazio compreso («73 »)
      int maxPeriod {28};
      int maxFragments {8};       // per gruppo, i piu' forti (CPU dei PC vecchi)
      int maxChars {46};          // caratteri per ping (longx di MSHV ne da' al massimo 46)
      // confidenza media (primo meno secondo) della riga sommata. FSK441-PLUS usa 0,45; qui le probabilita'
      // vengono dalle energie dei toni di MSHV (piu' piatte): sul banco (3 ping da 200 ms a +2 dB, 30 periodi) la riga
      // giusta sta fra 0,29 e 0,43, il rumore (anche con soglie spente) non da' righe. 0,25 con i controlli sotto
      double meanConfMin {0.25};
      // ping diversi nel tempo: MSHV spezza un ping lungo in pezzi a 40 ms l'uno dall'altro, che leggono lo stesso audio
      // e si danno ragione da soli. Pezzi entro pingGap s sono un ping solo; la somma ne vuole almeno minPings
      double pingGap {0.5};
      int minPings {2};
      // posizioni del giro confermate: almeno due ping diversi vi leggono da soli (senza vincolo) lo stesso carattere della
      // riga; cosi' un pezzo di rumore che coincide su uno spazio non basta come «secondo ping» (revisione). Ne servono
      // almeno minConfirmed e almeno un terzo del giro: con ping da 100 ms (4 caratteri) i pezzi si toccano appena e un
      // giro piu' corto del vero li incolla senza contraddizioni (banco: «OH5K8TEM», «IC8TLM26» da «IC8TEM OH5K 26»)
      int minConfirmed {4};
      double maxUncovered {0.25}; // posizioni del messaggio senza nessun ping
      double maxGarbage {0.25};   // caratteri che non sono lettere, cifre, spazio o «/»
    };

    struct Result
    {
      std::string text;       // il messaggio (un giro), da mostrare con la ★
      int fragments {0};      // ping sommati
      int period {0};         // lunghezza del giro
      double meanConf {0.0};
      double df {0.0};
      double t {0.0};         // ping piu' forte
      int ms {0};             // somma delle larghezze dei ping sommati
      int db {0};             // il piu' forte
      double f0 {0.0};        // frequenza del ping piu' forte del gruppo
    };

    namespace detail
    {
      struct Pos {int j; float a; Probs const * p; int id; int ping;};   // posizione col segnale: peso e probabilita'

      inline double dot (Probs const& x, Probs const& y)
      {
        double s = 0;
        for (int k = 0; k < kN; ++k) s += double (x[k]) * y[k];
        return s;
      }

      inline std::vector<std::string> tokens (std::string const& s)
      {
        std::vector<std::string> out;
        std::string cur;
        for (char c : s)
          if (c == ' ') {if (!cur.empty ()) out.push_back (cur); cur.clear ();}
          else cur += c;
        if (!cur.empty ()) out.push_back (cur);
        return out;
      }

      inline bool looksLikeCall (std::string const& t)
      {
        if (t.size () < 3 || t.size () > 12) return false;
        bool letter = false, digit = false;
        for (char c : t)
          {
            if (std::isalpha (static_cast<unsigned char> (c))) letter = true;
            else if (std::isdigit (static_cast<unsigned char> (c))) digit = true;
            else if (c != '/') return false;
          }
        return letter && digit;
      }

      // parole intere del giro (il messaggio si ripete: si legge due volte e si tengono le parole che non toccano i bordi)
      inline std::vector<std::string> cyclicTokens (std::string const& cycle)
      {
        if (cycle.find (' ') == std::string::npos) return {cycle};
        std::size_t const sp = cycle.find (' ');
        std::string const rot = cycle.substr (sp + 1) + cycle.substr (0, sp + 1);
        return tokens (rot);
      }

      // il giro letto a partire da una parola: il mio nominativo se c'e' (il DX me lo manda per primo), poi «CQ»,
      // poi un nominativo seguito da un altro nominativo, altrimenti la prima parola dopo uno spazio
      inline std::string rotateForDisplay (std::string const& cycle, Constraint const& c)
      {
        std::size_t const n = cycle.size ();
        if (cycle.find (' ') == std::string::npos) return cycle;
        std::vector<std::size_t> starts;
        for (std::size_t i = 0; i < n; ++i)
          if (cycle[i] != ' ' && cycle[(i + n - 1) % n] == ' ') starts.push_back (i);
        if (starts.empty ()) return cycle;   // solo spazi (rumore): niente da girare
        auto const from = [&] (std::size_t i) {return cycle.substr (i) + cycle.substr (0, i);};
        auto const firstWord = [&] (std::size_t i) {return tokens (from (i)).front ();};
        for (auto i : starts) if (c.active && firstWord (i) == c.my) return from (i);
        for (auto i : starts) if (firstWord (i) == "CQ") return from (i);
        for (auto i : starts)
          {
            auto const w = tokens (from (i));
            if (w.size () >= 2 && looksLikeCall (w[0]) && looksLikeCall (w[1])) return from (i);
          }
        return from (starts.front ());
      }
    }

    // somma dei pezzi di un gruppo (stessa stazione): false se non ne esce una riga credibile
    inline bool accumulateGroup (std::vector<Fragment const *> group, Constraint const& c, Params const& prm, Result & out)
    {
      using namespace detail;
      std::sort (group.begin (), group.end (), [] (Fragment const * a, Fragment const * b) {return a->weight > b->weight;});
      if (int (group.size ()) > prm.maxFragments) group.resize (prm.maxFragments);
      if (group.size () < 2) return false;
      double const wmax = std::max (1e-9, group.front ()->weight);
      // ping diversi nel tempo (pezzi entro pingGap s = un ping solo)
      std::vector<int> pingOf (group.size (), 0);
      {
        std::vector<std::size_t> byT (group.size ());
        for (std::size_t f = 0; f < byT.size (); ++f) byT[f] = f;
        std::sort (byT.begin (), byT.end (), [&] (std::size_t a, std::size_t b) {return group[a]->t < group[b]->t;});
        int id = 0;
        for (std::size_t i = 0; i < byT.size (); ++i)
          {
            if (i > 0 && group[byT[i]]->t - group[byT[i - 1]]->t > prm.pingGap) ++id;
            pingOf[byT[i]] = id;
          }
      }
      // posizioni col segnale di ogni pezzo, peso = (forza relativa)^2 * confidenza del carattere
      std::vector<std::vector<Pos>> pos (group.size ());
      for (std::size_t f = 0; f < group.size (); ++f)
        {
          double const w = std::pow (group[f]->weight / wmax, 2);
          int const n = std::min (int (group[f]->probs.size ()), prm.maxChars);
          for (int j = 0; j < n; ++j)
            {
              auto const& p = group[f]->probs[j];
              float const conf = *std::max_element (p.begin (), p.end ());
              if (conf >= prm.confMin) pos[f].push_back ({j, float (w * conf), &p, 0, pingOf[f]});
            }
        }
      if (pos[0].empty ()) return false;
      // accordo di tutte le coppie di posizioni calcolato una volta sola (al massimo 8 x 46 posizioni): nel giro dei
      // periodi e degli spostamenti resta solo la lettura della tabella (prima 112 ms per 8 ping da 46 caratteri)
      std::vector<Pos const *> all;
      for (auto & v : pos) for (auto & q : v) {q.id = int (all.size ()); all.push_back (&q);}
      int const nAll = int (all.size ());
      std::vector<float> table (std::size_t (nAll) * nAll, 0.0f);
      for (int x = 0; x < nAll; ++x)
        for (int y = x + 1; y < nAll; ++y)
          {
            double const r = std::max (1e-6, kN * dot (*all[x]->p, *all[y]->p));
            float const v = float (double (all[x]->a) * all[y]->a * std::max (-4.0, std::min (4.0, std::log (r))));
            table[std::size_t (x) * nAll + y] = v;
            table[std::size_t (y) * nAll + x] = v;
          }
      // per ogni lunghezza del giro P: il pezzo piu' forte a fase 0, gli altri allo spostamento di massimo accordo.
      // Accordo di due caratteri = log (45 * prodotto scalare delle probabilita'): rapporto fra «stesso carattere» e
      // «due caratteri a caso», pesato con i pesi delle due posizioni. Pezzi di rumore danno circa zero, lo stesso
      // messaggio nella fase giusta da' un valore positivo, due caratteri sicuri e diversi uno negativo (prima versione
      // col prodotto scalare meno 1/45: due caratteri diversi costavano quasi niente e vinceva il giro piu' corto, con
      // tutte le posizioni sovrapposte)
      auto const agree = [&] (Pos const& x, Pos const& y) {return double (table[std::size_t (x.id) * nAll + y.id]);};
      int bestP = 0, bestUsed = 0;
      double bestScore = 0;
      std::vector<std::vector<Pos>> bestBins;
      std::vector<int> bestUsedIdx;
      int const pmax = std::max (prm.minPeriod, prm.maxPeriod);
      for (int P = prm.minPeriod; P <= pmax; ++P)
        {
          std::vector<std::vector<Pos>> bins (P);
          double score = 0;
          std::vector<int> used;
          for (std::size_t f = 0; f < group.size (); ++f)
            {
              auto const& ps = pos[f];
              if (ps.empty ()) continue;
              int off = 0;
              if (f > 0)
                {
                  double best = 0;
                  off = -1;
                  for (int o = 0; o < P; ++o)
                    {
                      double g = 0;
                      for (auto const& q : ps)
                        for (auto const& e : bins[(q.j + o) % P]) g += agree (q, e);
                      if (g > best) {best = g; off = o;}
                    }
                  if (off < 0) continue;   // non si allinea con niente: non entra
                }
              // inserimento: conta anche l'accordo del pezzo con se stesso quando e' piu' lungo del giro
              for (auto const& q : ps)
                {
                  auto& sl = bins[(q.j + off) % P];
                  for (auto const& e : sl) score += agree (q, e);
                  sl.push_back (q);
                }
              used.push_back (int (f));
            }
          // a parita' (entro il 3%) vince il giro piu' corto: un giro doppio del vero ha meno sovrapposizioni
          if (int (used.size ()) >= 2 && score > bestScore * 1.03)
            {
              bestScore = score;
              bestP = P;
              bestBins = bins;
              bestUsed = int (used.size ());
              bestUsedIdx = used;
            }
        }
      if (!bestP || bestScore <= 0) return false;
      {
        std::vector<int> ids;
        for (int f : bestUsedIdx) ids.push_back (pingOf[f]);
        std::sort (ids.begin (), ids.end ());
        if (int (std::unique (ids.begin (), ids.end ()) - ids.begin ()) < prm.minPings) return false;
      }
      int confirmed = 0;
      // lettura: vincolo del QSO, normalizzazione, carattere piu' probabile e confidenza (primo meno secondo)
      std::string cycle (bestP, '_');
      double confSum = 0;
      int covered = 0, garbage = 0;
      for (int k = 0; k < bestP; ++k)
        {
          if (bestBins[k].empty ()) continue;
          Probs p {};
          for (auto const& e : bestBins[k]) for (int m = 0; m < kN; ++m) p[m] += e.a * (*e.p)[m];
          // confidenza e caratteri «spazzatura» si misurano SENZA vincolo (revisione: col vincolo la confidenza del
          // rumore raddoppiava e i caratteri .,?#$*! sparivano, togliendo due filtri proprio quando il DX e' scritto);
          // il vincolo sceglie solo il carattere
          double tot = 0;
          for (auto v : p) tot += v;
          if (tot <= 1e-30) continue;
          int b0 = 0;
          for (int m = 1; m < kN; ++m) if (p[m] > p[b0]) b0 = m;
          double second = 0;
          for (int m = 0; m < kN; ++m) if (m != b0) second = std::max (second, double (p[m]));
          double const conf = (p[b0] - second) / tot;
          if (!std::isalnum (static_cast<unsigned char> (alphabet ()[b0])) && alphabet ()[b0] != ' ' && alphabet ()[b0] != '/') ++garbage;
          applyConstraint (c, p);
          int b = 0;
          for (int m = 1; m < kN; ++m) if (p[m] > p[b]) b = m;
          cycle[k] = alphabet ()[b];
          {
            std::vector<int> agreeing;
            for (auto const& e : bestBins[k])
              if (int (std::max_element (e.p->begin (), e.p->end ()) - e.p->begin ()) == b) agreeing.push_back (e.ping);
            std::sort (agreeing.begin (), agreeing.end ());
            if (std::unique (agreeing.begin (), agreeing.end ()) - agreeing.begin () >= 2) ++confirmed;
          }
          confSum += conf;
          ++covered;
        }
      if (!covered) return false;
      double const meanConf = confSum / covered;
      if (meanConf < prm.meanConfMin) return false;
      if (double (bestP - covered) / bestP > prm.maxUncovered) return false;
      if (double (garbage) / covered > prm.maxGarbage) return false;
      if (confirmed < prm.minConfirmed || 3 * confirmed < bestP) return false;
      std::string const text = rotateForDisplay (cycle, c);
      // ci vuole almeno una parola che abbia senso in un QSO: un nominativo, RRR, 73 o un rapporto
      bool sense = false;
      for (auto const& w : cyclicTokens (cycle))
        {
          if (w.find ('_') != std::string::npos) continue;
          if (looksLikeCall (w) || w == "RRR" || w == "73"
              || (w.size () == 2 && w[0] >= '2' && w[0] <= '5' && w[1] >= '6' && w[1] <= '9')
              || (w.size () == 3 && w[0] == 'R' && w[1] >= '2' && w[1] <= '5' && w[2] >= '6' && w[2] <= '9'))
            sense = true;
        }
      if (!sense) return false;
      std::size_t a = text.find_first_not_of (' '), z = text.find_last_not_of (' ');
      if (a == std::string::npos || z - a + 1 < 3) return false;
      out = Result {};
      out.text = text.substr (a, z - a + 1);
      out.fragments = bestUsed;
      out.period = bestP;
      out.meanConf = meanConf;
      double wsum = 0, dfsum = 0;
      out.db = -99;
      for (int f : bestUsedIdx)
        {
          double const w = group[f]->weight * group[f]->weight;
          wsum += w;
          dfsum += w * group[f]->df;
          out.ms += group[f]->ms;
          out.db = std::max (out.db, group[f]->db);
        }
      out.df = wsum > 0 ? dfsum / wsum : group.front ()->df;
      out.t = group.front ()->t;
      out.f0 = group.front ()->f0;
      return true;
    }

    // tutti i pezzi del periodo: gruppi per DF (entro dfTol dal primo del gruppo, come FSK441-PLUS), una riga per
    // gruppo con almeno due pezzi. shown = righe gia' mostrate nel periodo dai ping singoli: una riga sommata che non
    // aggiunge nessuna parola a quelle non si mostra (i ping forti si leggono gia' da soli)
    inline std::vector<Result> accumulate (std::vector<Fragment> const& frags, Constraint const& c,
                                           std::vector<std::string> const& shown, Params const& prm = Params {})
    {
      std::vector<Result> out;
      std::vector<Fragment const *> sorted;
      for (auto const& f : frags) if (!f.probs.empty ()) sorted.push_back (&f);
      std::sort (sorted.begin (), sorted.end (), [] (Fragment const * a, Fragment const * b) {return a->df < b->df;});
      std::vector<std::vector<Fragment const *>> groups;
      for (auto const * f : sorted)
        if (groups.empty () || std::fabs (f->df - groups.back ().front ()->df) > prm.dfTol) groups.push_back ({f});
        else groups.back ().push_back (f);
      for (auto const& g : groups)
        {
          Result r;
          if (!accumulateGroup (g, c, prm, r)) continue;
          bool news = false;
          for (auto const& w : detail::tokens (r.text))
            {
              if (w.size () < 2 || w.find ('_') != std::string::npos) continue;
              bool seen = false;
              for (auto const& s : shown) if (s.find (w) != std::string::npos) {seen = true; break;}
              if (!seen) {news = true; break;}
            }
          if (news) out.push_back (r);
        }
      return out;
    }
  }
}

#endif
