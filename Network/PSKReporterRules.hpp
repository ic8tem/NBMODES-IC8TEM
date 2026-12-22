#ifndef PSK_REPORTER_RULES_HPP_
#define PSK_REPORTER_RULES_HPP_

// IC8TEM-Claude (22/12, voce 522, dal registro di IW2DNI del 19/12): decisioni pure di PSK Reporter: quando riaprire il
// collegamento dopo un errore di rete, e la riga unica per invio nel registro. Prova: test_pskreporter_transport.

#include <QList>
#include <QMap>
#include <QSet>
#include <QString>
#include <QStringList>

#include "PSKReporterIPFIX.hpp"

namespace PSKReporterRules
{
  // con il DNS giu' ogni spot apriva un socket nuovo e rifaceva la ricerca del nome: ora si aspetta 30 s dopo il primo
  // errore e 60 s dopo i seguenti
  class Retry final
  {
  public:
    void failed (qint64 now_ms) {next_ = now_ms + (failures_++ ? 60000 : 30000);}
    void reset () {failures_ = 0;}
    bool due (qint64 now_ms) const {return !failures_ || now_ms >= next_;}

  private:
    int failures_ {0};
    qint64 next_ {0};
  };

  // una riga per invio al posto di una per ogni nominativo sentito (un quinto del registro di IK0NHT): modi, frequenze e
  // nominativi restano, servono quando qualcuno segnala uno spot sbagliato
  inline QString sentLine (QList<PSKReporterIPFIX::Spot> const& spots, int packets, int bytes, int repeated, int dropped)
  {
    int constexpr max_calls {100};
    struct Range {int count {0}; Radio::Frequency low {0}; Radio::Frequency high {0};};
    QMap<QString, Range> modes;
    QSet<QString> seen;
    QStringList calls;
    for (auto const& spot : spots)
      {
        auto& range = modes[spot.mode];
        if (!range.count || spot.frequency < range.low) range.low = spot.frequency;
        if (!range.count || spot.frequency > range.high) range.high = spot.frequency;
        ++range.count;
        if (seen.contains (spot.callsign)) continue;
        seen.insert (spot.callsign);
        if (calls.size () < max_calls) calls << spot.callsign;
      }
    auto line = QStringLiteral ("mandati %1 spot in %2 pacchetti, %3 byte").arg (spots.size ()).arg (packets).arg (bytes);
    for (auto it = modes.cbegin (); it != modes.cend (); ++it)
      line += QStringLiteral ("; %1: %2 da %3 a %4 Hz").arg (it.key ()).arg (it->count).arg (it->low).arg (it->high);
    if (repeated) line += QStringLiteral ("; %1 ripetuti non mandati").arg (repeated);
    if (dropped) line += QStringLiteral ("; %1 persi, coda piena").arg (dropped);
    if (!calls.isEmpty ()) line += QStringLiteral (": ") + calls.join (QLatin1Char {' '});
    if (seen.size () > calls.size ()) line += QStringLiteral (" e altri %1").arg (seen.size () - calls.size ());
    return line;
  }
}

#endif
