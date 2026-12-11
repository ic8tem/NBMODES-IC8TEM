// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM - voce 185: maschera delle portanti fisse nella cascata (solo disegno)
// IC8TEM-Claude (10/12, voce 185, IC8TEM: «ok apri sessione e compila»): IDEA presa dal firmware sBITX di VU3EXH
// («BMASK self-learning birdie mask» in FEATURES.md di github.com/vroOoms/sbitx-vu3exh). Codice scritto da zero.
// Una portante fissa (birdie della radio o del PC) sta sempre alla stessa frequenza AUDIO, anche cambiando la
// frequenza della radio; un segnale vero no. La maschera impara i tratti (secchielli da 4 Hz fra 0 e 5000 Hz)
// accesi a lungo sopra il rumore e li disegna al livello del rumore; il cambio di frequenza della radio e' la prova
// decisiva (resta = portante, sparisce = segnale). Quando la portante sparisce la maschera si spegne da sola.
// Tocca SOLO la copia della riga che si disegna (CPlotter::draw, m_swideDisplay): l'audio dei decoder non passa
// di qui. Memoria fissa: 1250 secchielli (2,5 KB). Lavoro per riga: le mediane a tratti e due giri sui pixel.
// IC8TEM-Claude (11/12, voce 185, revisione): il rumore e' LOCALE (mediana a tratti di ~100 Hz, il piu' alto fra il
// tratto e i due vicini), non la mediana di tutta la riga: in NBMODES lo spettro non e' spianato e con un filtro
// della radio da 2,4-3 kHz meta' della riga sta fuori banda, piu' in basso; con la mediana di tutta la riga l'intera
// banda passante risultava «accesa» e dopo un paio di minuti veniva mascherata tutta (cascata vuota). E un pixel
// conta come «acceso» solo se e' STRETTO (a ~16 Hz da una parte e dall'altra il rumore e' tornato basso): una
// portante e' larga pochi Hz, un segnale FT8 50 Hz; cosi' una frequenza occupata a ogni periodo da stazioni diverse
// non cresce mai.
#ifndef NBM_CARRIER_MASK_HPP
#define NBM_CARRIER_MASK_HPP

#include <QString>
#include <QStringList>
#include <algorithm>
#include <cmath>
#include <vector>

namespace nbm
{
  class CarrierMask
  {
  public:
    static constexpr double kBucketHz = 4.0;
    static constexpr int kBuckets = 1250;          // 0..5000 Hz
    static constexpr int kMax = 400;               // tetto del punteggio
    static constexpr int kOn = 200;                // da qui il secchiello e' mascherato
    static constexpr int kOff = 100;               // sotto, la maschera si spegne (isteresi)
    static constexpr float kHotDb = 8.f;           // «acceso»: sopra il rumore di almeno 8 dB
    static constexpr float kWarmDb = 4.f;          // mascherato resta finche' supera il rumore di 4 dB
    static constexpr int kQsyLines = 8;            // righe guardate dopo un cambio di frequenza
    static constexpr int kQsyBonus = 80;
    static constexpr double kSegHz = 100.0;        // tratti per il rumore locale
    static constexpr double kNarrowHz = 16.0;      // a questa distanza il rumore deve essere tornato basso

    CarrierMask () : score_ (kBuckets, 0), masked_ (kBuckets, 0), hotBefore_ (kBuckets, 0), hotAfter_ (kBuckets, 0) {}

    // una riga nuova della cascata (valori in dB, gia' spianati come li disegna CPlotter), pixel i alla frequenza
    // startHz + i * hzPerPx. learn = riga nuova (impara); sempre: i pixel mascherati vanno al livello del rumore.
    // Ritorna quanti pixel ha abbassato.
    int process (float * px, int n, double startHz, double hzPerPx, bool learn)
    {
      if (n <= 0 || hzPerPx <= 0.0) return 0;
      if (px[0] > 1.e29f) return 0;                // riga di confine fra due periodi (verde/rossa): non e' spettro
      thread_local std::vector<float> fl;
      localFloor (px, n, hzPerPx, fl);
      if (learn) this->learn (px, n, startHz, hzPerPx, fl.data ());
      int lowered = 0;
      for (int i = 0; i < n; ++i)
        {
          int const b = bucketOf (startHz + i * hzPerPx);
          if (b < 0) continue;
          // anche un secchiello accanto a uno mascherato (le «gonne» della portante), se e' acceso
          bool const m = masked_[b] || (b > 0 && masked_[b - 1]) || (b + 1 < kBuckets && masked_[b + 1]);
          if (m && px[i] > fl[i]) {px[i] = fl[i]; ++lowered;}
        }
      return lowered;
    }

    // la radio ha cambiato frequenza: le prossime kQsyLines righe dicono chi e' rimasto acceso
    void noteDialChange ()
    {
      std::fill (hotAfter_.begin (), hotAfter_.end (), 0);
      for (int b = 0; b < kBuckets; ++b) hotBefore_[b] = lastHot_.empty () ? 0 : lastHot_[b];
      qsyLeft_ = kQsyLines;
    }

    bool isMasked (double hz) const {int const b = bucketOf (hz); return b >= 0 && masked_[b];}
    int score (double hz) const {int const b = bucketOf (hz); return b >= 0 ? score_[b] : 0;}
    int maskedCount () const {return int (std::count (masked_.begin (), masked_.end (), 1));}

    // salvataggio fra un avvio e l'altro: solo i secchielli da kOff in su, punteggio arrotondato a 50
    // IC8TEM-Claude (11/12, voce 185, revisione): prima ogni secchiello con punteggio > 0, a valore esatto: la stringa
    // cambiava quasi sempre e l'.ini intero veniva riscritto ogni minuto (rischio sui PC vecchi se manca la corrente)
    QString save () const
    {
      QStringList l;
      for (int b = 0; b < kBuckets; ++b)
        if (score_[b] >= kOff) l << QStringLiteral ("%1:%2").arg (b).arg (masked_[b] ? std::max (kOn, score_[b] / 50 * 50)
                                                                                    : score_[b] / 50 * 50);
      return l.join (',');
    }
    void restore (QString const& s)
    {
      std::fill (score_.begin (), score_.end (), 0);
      std::fill (masked_.begin (), masked_.end (), 0);
      for (auto const& item : s.split (',', Qt::SkipEmptyParts))
        {
          auto const p = item.split (':');
          if (p.size () != 2) continue;
          bool ok1 = false, ok2 = false;
          int const b = p[0].toInt (&ok1), v = p[1].toInt (&ok2);
          if (!ok1 || !ok2 || b < 0 || b >= kBuckets) continue;
          score_[b] = std::max (0, std::min (kMax, v));
          masked_[b] = score_[b] >= kOn;
        }
    }
    void clear () {restore ({});}

    // rumore locale di ogni pixel: mediana di tratti di ~100 Hz, il piu' alto fra il tratto e i due vicini (cosi'
    // al bordo del filtro della radio il lato dentro la banda passante non sembra «acceso»)
    static void localFloor (float const * px, int n, double hzPerPx, std::vector<float>& fl)
    {
      fl.resize (n);
      if (n <= 0) return;
      int const seg = std::max (8, int (kSegHz / hzPerPx + 0.5));
      int const nseg = (n + seg - 1) / seg;
      thread_local std::vector<float> med, tmp;
      med.resize (nseg);
      for (int s = 0; s < nseg; ++s)
        {
          int const a = s * seg, b = std::min (n, a + seg);
          tmp.assign (px + a, px + b);
          auto mid = tmp.begin () + (b - a) / 2;
          std::nth_element (tmp.begin (), mid, tmp.end ());
          med[s] = *mid;
        }
      for (int s = 0; s < nseg; ++s)
        {
          float f = med[s];
          if (s > 0) f = std::max (f, med[s - 1]);
          if (s + 1 < nseg) f = std::max (f, med[s + 1]);
          int const a = s * seg, b = std::min (n, a + seg);
          std::fill (fl.begin () + a, fl.begin () + b, f);
        }
    }

  private:
    static int bucketOf (double hz)
    {
      if (!(hz >= 0.0)) return -1;
      int const b = int (hz / kBucketHz);
      return b < kBuckets ? b : -1;
    }

    void learn (float const * px, int n, double startHz, double hzPerPx, float const * fl)
    {
      // per ogni secchiello: quanto sta sopra il rumore locale (-1e30 = secchiello non visibile) e se e' acceso
      // in modo STRETTO (a kNarrowHz da una parte e dall'altra il rumore e' tornato sotto kWarmDb)
      thread_local std::vector<float> peak;
      thread_local std::vector<char> narrow;
      peak.assign (kBuckets, -1e30f);
      narrow.assign (kBuckets, 0);
      int const k = std::max (1, int (std::ceil (kNarrowHz / hzPerPx)));
      for (int i = 0; i < n; ++i)
        {
          int const b = bucketOf (startHz + i * hzPerPx);
          if (b < 0) continue;
          float const a = px[i] - fl[i];
          if (a > peak[b]) peak[b] = a;
          if (a > kHotDb && (i - k < 0 || px[i - k] - fl[i - k] <= kWarmDb)
              && (i + k >= n || px[i + k] - fl[i + k] <= kWarmDb)) narrow[b] = 1;
        }
      lastHot_.assign (kBuckets, 0);
      ++line_;
      for (int b = 0; b < kBuckets; ++b)
        {
          if (peak[b] < -1e29f) continue;          // fuori dallo schermo: il punteggio resta com'era
          float const above = peak[b];
          bool const hot = above > kHotDb && narrow[b];
          lastHot_[b] = hot;
          int& s = score_[b];
          if (hot) {if ((line_ & 1) == 0) s = std::min (kMax, s + 2);}   // +1 a riga: ~200 righe accese per mascherare
          else if (masked_[b] && above > kWarmDb) {}                     // ancora tiepido: la maschera resta
          // spento: -8 a riga, cosi' anche un segnale acceso 13 s su 15 ogni periodo (il Fox) non arriva mai a 200;
          // mascherato e spento: -2 a riga, la maschera si spegne in 50-150 righe (da 200 o dal tetto di 400)
          else s = std::max (0, s - (masked_[b] ? 2 : 8));
          if (qsyLeft_ > 0 && hot) ++hotAfter_[b];
        }
      if (qsyLeft_ > 0 && --qsyLeft_ == 0)
        {
          // prova del cambio di frequenza: acceso prima e quasi sempre dopo = portante; spento dopo = segnale
          for (int b = 0; b < kBuckets; ++b)
            {
              if (!hotBefore_[b]) continue;
              if (hotAfter_[b] >= kQsyLines - 2) score_[b] = std::min (kMax, score_[b] + kQsyBonus);
              else score_[b] = std::max (0, score_[b] - kQsyBonus);
            }
        }
      for (int b = 0; b < kBuckets; ++b)
        {
          if (!masked_[b] && score_[b] >= kOn) masked_[b] = 1;
          else if (masked_[b] && score_[b] < kOff) masked_[b] = 0;
        }
    }

    std::vector<int> score_;
    std::vector<char> masked_;
    std::vector<char> hotBefore_;
    std::vector<int> hotAfter_;
    std::vector<char> lastHot_;
    int qsyLeft_ {0};
    unsigned line_ {0};
  };
}

#endif
