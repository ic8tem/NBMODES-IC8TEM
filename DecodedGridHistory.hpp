#ifndef DECODED_GRID_HISTORY_HPP
#define DECODED_GRID_HISTORY_HPP

#include <QHash>
#include <QString>
#include <QtGlobal>

class DecodedText;

class DecodedGridHistory
{
public:
  // IC8TEM-Claude (12/12, voce 397 D6, IC8TEM: «Meno RAM»): la memoria nominativo -> locatore cresceva senza limite in
  // sessioni di giorni (circa 140 byte per nominativo). Ora chi non manda il locatore da piu' di 24 ore viene dimenticato
  // (pulizia pigra al piu' ogni 10 minuti, dentro observe: niente timer) e c'e' un tetto di 50000 nominativi. Per chi e'
  // stato sentito nelle ultime 24 ore lookup () da' esattamente lo stesso risultato di prima. nowMs serve solo ai test:
  // le chiamate esistenti usano l'orologio monotono (non salta se si cambia l'ora del PC).
  static constexpr qint64 maxAgeMs = 24 * 3600 * 1000LL;
  static constexpr qint64 sweepEveryMs = 10 * 60 * 1000LL;
  static constexpr int maxEntries = 50000;

  void observe(DecodedText const& message, qint64 nowMs = clockMs());

  QString lookup(QString const& call, QString const& currentGrid = {}) const
  {
    if (!currentGrid.isEmpty()) return currentGrid;
    auto const it = grids_.constFind(call);
    return it == grids_.cend() ? QString {} : it->grid.toString();
  }

  int size() const {return int(grids_.size());}

  static qint64 clockMs();

private:
  // IC8TEM-Claude (12/12, voce 397 D6): il locatore e' sempre di 4 o 6 caratteri ASCII (grid_re di
  // parseDecodedMessage), quindi 7 byte dentro il nodo invece di un QString con il suo blocco sul heap (~70 byte)
  struct Grid6
  {
    char c[6] {};
    quint8 n {};
    QString toString() const {return n ? QString::fromLatin1(c, n) : QString {};}
    bool startsWith(QString const& p) const
    {
      if (p.size() > n) return false;
      for (int i = 0; i < p.size(); ++i) if (p[i] != QLatin1Char(c[i])) return false;
      return true;
    }
    void set(QString const& g)
    {
      n = quint8(qMin(g.size(), 6));
      for (int i = 0; i < n; ++i) c[i] = g[i].toLatin1();
    }
  };
  struct Entry
  {
    Grid6 grid;
    qint64 seen {};
  };

  void sweep(qint64 nowMs);

  QHash<QString, Entry> grids_;
  qint64 lastSweep_ {};
};

#endif
