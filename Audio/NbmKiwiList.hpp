// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 832, IC8TEM: «come si fa? a me serve per gli sdr online»): elenco dei KiwiSDR usati e
// preferiti, regole pure senza finestra. Lo riempie solo l'operatore: niente elenco pubblico scaricato da NBMODES.
// Un ricevitore e' host:porta: riscritto con altre opzioni (password, ritardo) prende il posto di quello di prima.
#ifndef NBM_KIWI_LIST_HPP
#define NBM_KIWI_LIST_HPP

#include "Audio/NbmKiwiIq.hpp"

#include <QList>
#include <QString>
#include <QStringList>

namespace nbm
{
  namespace kiwilist
  {
    int constexpr MaxRecent = 10;                 // i preferiti non si contano e non escono mai da soli

    struct Entry
    {
      QString text;                               // come nel campo dell'indirizzo, opzioni comprese
      bool favorite;
    };

    // vuoto se l'indirizzo non si legge
    inline QString key (QString const& text)
    {
      auto const o = kiwi::parseDevice (text);
      return o.ok ? QStringLiteral ("%1:%2").arg (o.host.toLower ()).arg (o.port) : QString {};
    }

    inline int find (QList<Entry> const& list, QString const& text)
    {
      auto const k = key (text);
      if (!k.isEmpty ())
        for (int i = 0; i < list.size (); ++i) if (key (list[i].text) == k) return i;
      return -1;
    }

    // nelle impostazioni (NBM/Sdr/KiwiList) un preferito ha un asterisco davanti; le voci illeggibili si saltano
    inline QList<Entry> read (QStringList const& stored)
    {
      QList<Entry> out;
      for (auto const& s : stored)
        {
          bool const favorite = s.startsWith ('*');
          auto const text = favorite ? s.mid (1) : s;
          if (!key (text).isEmpty () && find (out, text) < 0) out << Entry {text, favorite};
        }
      return out;
    }

    inline QStringList write (QList<Entry> const& list)
    {
      QStringList out;
      for (auto const& e : list) out << (e.favorite ? QStringLiteral ("*") : QString {}) + e.text;
      return out;
    }

    // usato adesso: in testa al suo gruppo (prima i preferiti), e oltre MaxRecent esce il meno recente
    inline void put (QList<Entry>& list, QString const& text, bool favorite)
    {
      if (key (text).isEmpty ()) return;
      int const old = find (list, text);
      if (old >= 0) list.removeAt (old);
      int favorites = 0;
      while (favorites < list.size () && list[favorites].favorite) ++favorites;
      list.insert (favorite ? 0 : favorites, Entry {text, favorite});
      if (favorite) ++favorites;
      while (list.size () - favorites > MaxRecent) list.removeLast ();
    }

    inline void used (QList<Entry>& list, QString const& text)
    {
      int const old = find (list, text);
      put (list, text, old >= 0 && list[old].favorite);
    }
  }
}

#endif
