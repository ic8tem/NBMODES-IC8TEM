// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (12/12, voce 262, IC8TEM: «Rimasti JTDX», JTDX 2.2.160 rc4 «pulsante mappa PSK Reporter»): apre la
// mappa di PSK Reporter con chi mi ha ascoltato negli ultimi 15 minuti, sul mio modo e sulla mia banda («dove arrivo
// adesso?»). Parametri dell'indirizzo come nei collegamenti pubblici della mappa (preset, callsign, txrx=tx, mode,
// band come intervallo in Hz, timerange in secondi). Solo un indirizzo per il browser: niente rete dentro NBMODES.
#pragma once

#include <QString>
#include <QUrl>
#include <QUrlQuery>

namespace nbm
{
  namespace pskmap
  {
    struct Edge {char const* name; quint64 lo; quint64 hi;};
    // limiti ADIF delle bande (come models/Bands.cpp): la mappa vuole l'intervallo in Hz
    constexpr Edge edges[] = {
      {"2190m", 135700u, 137800u}, {"630m", 472000u, 479000u}, {"160m", 1800000u, 2000000u},
      {"80m", 3500000u, 4000000u}, {"60m", 5060000u, 5450000u}, {"40m", 7000000u, 7300000u},
      {"30m", 10100000u, 10150000u}, {"20m", 14000000u, 14350000u}, {"17m", 18068000u, 18168000u},
      {"15m", 21000000u, 21450000u}, {"12m", 24890000u, 24990000u}, {"10m", 28000000u, 29700000u},
      {"8m", 40000000u, 45000000u}, {"6m", 50000000u, 54000000u}, {"5m", 54000001u, 69900000u},
      {"4m", 70000000u, 71000000u}, {"2m", 144000000u, 148000000u}, {"1.25m", 222000000u, 225000000u},
      {"70cm", 420000000u, 450000000u}, {"23cm", 1240000000u, 1300000000u},
    };

    inline Edge const* bandOf (quint64 hz)
    {
      for (auto const& e : edges) if (hz >= e.lo && hz <= e.hi) return &e;
      return nullptr;
    }

    // call: il mio nominativo; mode: il modo di NBMODES (FT8, FT4, MSK144…); hz: frequenza della radio.
    // Fuori banda (o frequenza ignota) la mappa mostra tutte le bande; senza modo, tutti i modi.
    inline QUrl url (QString const& call, QString const& mode, quint64 hz, int seconds = 900)
    {
      if (call.trimmed ().isEmpty ()) return {};
      QUrlQuery q;
      q.addQueryItem (QStringLiteral ("preset"), QString {});
      q.addQueryItem (QStringLiteral ("callsign"), call.trimmed ().toUpper ());
      q.addQueryItem (QStringLiteral ("txrx"), QStringLiteral ("tx"));
      if (!mode.trimmed ().isEmpty ()) q.addQueryItem (QStringLiteral ("mode"), mode.trimmed ().toUpper ());
      if (auto const* b = bandOf (hz))
        q.addQueryItem (QStringLiteral ("band"), QStringLiteral ("%1-%2").arg (b->lo).arg (b->hi));
      q.addQueryItem (QStringLiteral ("timerange"), QString::number (seconds));
      QUrl u {QStringLiteral ("https://pskreporter.info/pskmap.html")};
      u.setQuery (q);
      return u;
    }
  }
}
