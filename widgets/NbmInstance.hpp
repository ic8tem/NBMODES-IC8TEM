// NBMODES-IC8TEM - istanze e vista compatta (GPLv3)
// IC8TEM-Claude (6/12, IC8TEM: «finestra minimale», bozzetto Istanze-compatte-proposta): nome dell'istanza
// avviata con -r (nbmodes.exe -r "IC-9700") e colore dell'istanza. Funzioni pure, senza widget: le prova
// test_nbm_instance.
#ifndef NBM_INSTANCE_HPP
#define NBM_INSTANCE_HPP

#include <QColor>
#include <QString>

namespace nbm
{
  namespace instance
  {
    // main.cpp mette «<nome programma> - <nome>» quando c'e' -r; senza -r il nome e' vuoto
    inline QString nameFromAppName (QString const& appName)
    {
      int const at = appName.indexOf (QStringLiteral (" - "));
      return at < 0 ? QString {} : appName.mid (at + 3).trimmed ();
    }

    // colore dell'istanza: quello scelto (NBM/Instance/Color, se valido), altrimenti uno di otto colori ben
    // distinti scelto dal nome (sempre lo stesso per lo stesso nome); l'istanza senza nome e' blu
    inline QColor color (QString const& name, QString const& chosen = {})
    {
      QColor const c {chosen};
      if (!chosen.isEmpty () && c.isValid ()) return c;
      static char const * const palette[] = {"#1a73e8", "#d93025", "#139650", "#e37400",
                                             "#8e24aa", "#00897b", "#c2185b", "#5d4037"};
      if (name.isEmpty ()) return QColor {palette[0]};
      // FNV-1a, non qHash: deve dare lo stesso colore a ogni avvio (qHash cambia seme da un avvio all'altro).
      // Con otto colori due nomi possono coincidere: Vista › Colore dell'istanza… sceglie a mano.
      quint32 h = 2166136261u;
      for (QChar const ch : name.toUpper ())
        {
          h ^= ch.unicode ();
          h *= 16777619u;
        }
      return QColor {palette[1 + h % 7]};
    }
  }
}

#endif
