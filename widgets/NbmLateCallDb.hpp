#ifndef NBM_LATE_CALL_DB_HPP
#define NBM_LATE_CALL_DB_HPP

// IC8TEM-Claude (12/12, voce 390 A1, IC8TEM: «studia se è ancora possibile ottenere ottimizzazioni dell'uso di CPU e
// RAM, senza distruggere le prestazioni dell'intero programma»; scelto «A1 A2 B1 B5»): database dei nominativi del
// filtro anti-falsi della fase tardiva (ALLCALL7 + CALL3). Prima era un QSet<QString> di 1,32 milioni di voci anche
// col CALL3 di serie: nel registro dell'operatore la GUI passava da 280 a 413 MB (+133 MB) alla prima riga tardiva.
// Qui ogni nominativo è un hash a 64 bit in un vettore ordinato: circa 11 MB. Serve solo a dire «noto o no»; due
// nominativi diversi con lo stesso hash hanno probabilità ~n/2^64 (~7e-14 a ricerca), cioè mai in pratica.

#include <QByteArray>
#include <QString>
#include <QtGlobal>
#include <algorithm>
#include <vector>

namespace nbm { namespace late {

// FNV-1a a 64 bit sui byte con le lettere ASCII in maiuscolo, più il rimescolamento finale di splitmix64
// (FNV da solo distribuisce male le stringhe corte e simili come i nominativi)
inline quint64 callHash (char const * p, int n)
{
  quint64 h = 1469598103934665603ULL;
  for (int i = 0; i < n; ++i)
    {
      unsigned char c = static_cast<unsigned char> (p[i]);
      if (c >= 'a' && c <= 'z') c = static_cast<unsigned char> (c - 'a' + 'A');
      h ^= c;
      h *= 1099511628211ULL;
    }
  h ^= h >> 30; h *= 0xbf58476d1ce4e5b9ULL;
  h ^= h >> 27; h *= 0x94d049bb133111ebULL;
  h ^= h >> 31;
  return h;
}

inline quint64 callHash (QString const& call)
{
  auto const b = call.toLatin1 ();
  return callHash (b.constData (), b.size ());
}

class CallDb
{
public:
  // un nominativo come nel file (la parte prima della virgola), già senza spazi ai lati
  void add (char const * p, int n) {if (n >= 3) m_h.push_back (callHash (p, n)); m_sorted = false;}
  void add (QByteArray const& b) {add (b.constData (), b.size ());}
  void reserve (std::size_t n) {m_h.reserve (n);}
  // da chiamare dopo l'ultimo add: ordina, toglie i doppioni e restituisce la memoria in più
  void finish ()
  {
    std::sort (m_h.begin (), m_h.end ());
    m_h.erase (std::unique (m_h.begin (), m_h.end ()), m_h.end ());
    m_h.shrink_to_fit ();
    m_sorted = true;
  }
  bool contains (QString const& call) const
  {
    return m_sorted && std::binary_search (m_h.begin (), m_h.end (), callHash (call));
  }
  std::size_t size () const {return m_h.size ();}
  std::size_t bytes () const {return m_h.capacity () * sizeof (quint64);}

private:
  std::vector<quint64> m_h;
  bool m_sorted {true};
};

// una riga di ALLCALL7.TXT o CALL3.TXT -> nominativo (vuoto se commento o riga vuota); stessa regola di prima:
// riga senza spazi ai lati, parte prima della prima virgola
inline QByteArray callOfLine (QByteArray const& rawLine)
{
  auto const l = rawLine.trimmed ();
  if (l.isEmpty () || l.startsWith ("//")) return {};
  auto const comma = l.indexOf (',');
  return comma < 0 ? l : l.left (comma);
}

}} // namespace nbm::late

#endif
