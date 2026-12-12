#include "DecodedGridHistory.hpp"

#include <algorithm>
#include <iterator>
#include <vector>

#include <QElapsedTimer>

#include "Decoder/decodedtext.h"
#include "Radio.hpp"

qint64 DecodedGridHistory::clockMs()
{
  static QElapsedTimer const timer = [] {QElapsedTimer t; t.start(); return t;}();
  return timer.elapsed();
}

void DecodedGridHistory::observe(DecodedText const& message, qint64 nowMs)
{
  if (!message.isStandardMessage() || message.isLowConfidence()) return;
  auto const fields = parseDecodedMessage(message.message());
  if (fields.grid.isEmpty() || !Radio::is_callsign(fields.sender)) return;
  auto& e = grids_[fields.sender];
  // IC8TEM-Claude (12/12, voce 397 D6, IC8TEM: «Meno RAM»): una voce non aggiornata da piu' di 24 ore vale come
  // dimenticata anche se la pulizia pigra non e' ancora passata: chi si risente riparte da zero (le ricerche la vedono ancora fino alla pulizia, al massimo 10 minuti)
  if (nowMs - e.seen > maxAgeMs) e.grid = {};
  if (!e.grid.startsWith(fields.grid)) e.grid.set(fields.grid);
  e.seen = nowMs;
  if (nowMs - lastSweep_ >= sweepEveryMs || grids_.size() > maxEntries) sweep(nowMs);
}

void DecodedGridHistory::sweep(qint64 nowMs)
{
  // IC8TEM-Claude (12/12, voce 397 D6): O(n) al piu' ogni 10 minuti, oppure quando si supera il tetto; in quel caso si
  // scende al 90% del tetto, cosi' la pulizia successiva arriva solo dopo altri 5000 nominativi nuovi (costo ammortizzato)
  lastSweep_ = nowMs;
  for (auto it = grids_.begin(); it != grids_.end();)
    it = nowMs - it->seen > maxAgeMs ? grids_.erase(it) : std::next(it);
  if (grids_.size() > maxEntries)
    {
      std::vector<qint64> seen;
      seen.reserve(std::size_t(grids_.size()));
      for (auto const& e : grids_) seen.push_back(e.seen);
      auto const drop = std::size_t(grids_.size() - maxEntries * 9 / 10);
      std::nth_element(seen.begin(), seen.begin() + std::ptrdiff_t(drop - 1), seen.end());
      auto const cut = seen[drop - 1];
      std::size_t removed {};
      for (auto it = grids_.begin(); it != grids_.end();)
        if (removed < drop && it->seen <= cut) {it = grids_.erase(it); ++removed;}
        else ++it;
    }
  // erase () non restringe la tabella dei bucket di QHash: la si restringe se e' rimasta molto piu' grande del contenuto
  if (grids_.capacity() > 4 * grids_.size() + 64) grids_.squeeze();
}
