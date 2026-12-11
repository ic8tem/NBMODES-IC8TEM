// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM - voce 183: «CQ persi» (chi ha chiamato CQ e non e' stato lavorato)
// IC8TEM-Claude (10/12, voce 183, IC8TEM: «ok apri sessione e compila»): IDEA presa dal firmware sBITX di VU3EXH
// (pagina «Missed CQs» descritta in FEATURES.md di github.com/vroOoms/sbitx-vu3exh: nominativo, banda, ultimo
// SNR, quante volte sentito, da quanto tempo). Codice scritto da zero. Qui la memoria (pura, provata nei test):
// al massimo kMaxEntries voci, quando e' piena esce quella sentita meno di recente. La finestra (NbmMissedCqWindow)
// la riempie solo mentre e' aperta: a finestra chiusa niente lavoro (PC vecchi).
#ifndef NBM_MISSED_CQ_HPP
#define NBM_MISSED_CQ_HPP

#include <QList>
#include <QString>
#include <algorithm>

namespace nbm
{
  namespace missedcq
  {
    constexpr int kMaxEntries = 500;

    struct Entry
    {
      QString call;
      QString band;      // «20m»
      int snr {-99};     // ultimo SNR
      int count {0};     // quante volte sentito (righe CQ)
      qint64 firstMs {0};
      qint64 lastMs {0};
      QString line;      // ultima riga decodificata (per chiamarlo come un doppio clic)
      QString mode;      // modo della riga (la chiamata si fa solo nello stesso modo)
    };

    class Store
    {
    public:
      explicit Store (int cap = kMaxEntries) : cap_ {std::max (1, cap)} {}

      // un CQ sentito; worked = gia' lavorato su questa banda (non e' «perso»: si toglie se c'era)
      void note (QString const& call, QString const& band, QString const& mode, int snr, qint64 nowMs,
                 QString const& line, bool worked)
      {
        if (call.isEmpty () || band.isEmpty ()) return;
        int const i = find (call, band);
        if (worked)
          {
            if (i >= 0) list_.removeAt (i);
            return;
          }
        if (i >= 0)
          {
            auto& e = list_[i];
            e.snr = snr; e.lastMs = nowMs; e.line = line; e.mode = mode; ++e.count;
            return;
          }
        if (list_.size () >= cap_)
          {
            // piena: esce quella sentita meno di recente
            auto oldest = std::min_element (list_.begin (), list_.end (), [] (Entry const& a, Entry const& b) {
                return a.lastMs < b.lastMs;
              });
            list_.erase (oldest);
          }
        Entry e;
        e.call = call; e.band = band; e.mode = mode; e.snr = snr; e.count = 1;
        e.firstMs = e.lastMs = nowMs; e.line = line;
        list_.append (e);
      }

      // QSO registrato: non e' piu' «perso» (banda vuota = su tutte le bande)
      void worked (QString const& call, QString const& band = {})
      {
        for (int i = list_.size () - 1; i >= 0; --i)
          if (list_[i].call == call && (band.isEmpty () || list_[i].band == band)) list_.removeAt (i);
      }

      // le piu' recenti prima
      QList<Entry> sorted () const
      {
        auto l = list_;
        std::stable_sort (l.begin (), l.end (), [] (Entry const& a, Entry const& b) {return a.lastMs > b.lastMs;});
        return l;
      }

      int size () const {return list_.size ();}
      void clear () {list_.clear ();}

    private:
      int find (QString const& call, QString const& band) const
      {
        for (int i = 0; i < list_.size (); ++i)
          if (list_[i].call == call && list_[i].band == band) return i;
        return -1;
      }
      int cap_;
      QList<Entry> list_;
    };

    // «da quanto tempo»: 45 s, 3 min, 1 h 20 min
    inline QString ago (qint64 ms)
    {
      qint64 const s = std::max<qint64> (0, ms / 1000);
      if (s < 60) return QStringLiteral ("%1 s").arg (s);
      if (s < 3600) return QStringLiteral ("%1 min").arg (s / 60);
      return QStringLiteral ("%1 h %2 min").arg (s / 3600).arg ((s % 3600) / 60);
    }
  }
}

#endif
