// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (7/12, bozzetto approvato della scheda Notifiche «alla lettera» come JTDX): due serie di colori,
// una per il tema chiaro e una per lo scuro (come colorX e colorX_dark di JTDX). La serie del tema in uso sta
// nel DecodeHighlightingModel (chiave Configuration/DecodeHighlighting, come prima); tutte e due stanno anche in
// NBM/Notify/Set/<light|dark>/Items, WorkedColor, OtherStdColor. Passando da chiaro a scuro si ricarica la serie
// salvata di quel tema. Funzioni pure, provate da test_nbm_notify_colors.
#ifndef NBM_NOTIFY_COLORS_HPP
#define NBM_NOTIFY_COLORS_HPP

#include <QBrush>
#include <QColor>
#include <QMetaEnum>
#include <QSettings>
#include <QString>

#include "models/DecodeHighlightingModel.hpp"
#include "NbmDefaults.hpp"
#include "NbmWorkedGreen.hpp"

namespace nbm
{
  namespace notifyColors
  {
    using Items = DecodeHighlightingModel::HighlightItems;
    using Preset = DecodeHighlightingModel::ColorPreset;

    inline QString setKey (bool dark) {return dark ? QStringLiteral ("NBM/Notify/Set/dark/") : QStringLiteral ("NBM/Notify/Set/light/");}

    // i colori (testo e sfondo) di «from» su «base», tipo per tipo; accensioni e ordine restano quelli di «base»
    inline Items withColors (Items base, Items const& from)
    {
      for (auto& b : base)
        for (auto const& f : from)
          if (f.type_ == b.type_)
            {
              b.foreground_ = f.foreground_;
              b.background_ = f.background_;
              break;
            }
      return base;
    }

    inline Items withPreset (Items base, Preset const& preset)
    {
      for (auto& b : base)
        for (auto const& p : preset)
          if (p.type_ == b.type_)
            {
              b.foreground_ = p.foreground_;
              b.background_ = p.background_;
              break;
            }
      return base;
    }

    // tema chiaro: niente testo bianco sulle righe colorate (si usa il colore normale del testo, nero)
    inline Items noWhiteText (Items items)
    {
      for (auto& i : items)
        if (i.foreground_.style () != Qt::NoBrush && i.foreground_.color () == QColor {Qt::white}) i.foreground_ = QBrush {};
      return items;
    }

    // IC8TEM-Claude (31/12, voce 879, IC8TEM: «Colori di serie» uguali alla prima installazione): i colori che trova chi installa
    // NBMODES per la prima volta: quelli di NBMODES, con sopra il file delle impostazioni di serie (defaultsText, vedi
    // NbmDefaults.hpp), come fanno all'avvio nbmApplyDecodeColors e nbmApplyDefaults. Accensioni e ordine non cambiano.
    // worked e otherStd si toccano solo se nel file ci sono
    inline Items firstInstall (Items const& base, bool dark, QString const& defaultsText, QColor * worked, QColor * otherStd)
    {
      auto items = withPreset (withColors (base, DecodeHighlightingModel::default_items ()), DecodeHighlightingModel::nbm_color_preset (dark));
      auto const me = QMetaEnum::fromType<DecodeHighlightingModel::Highlight> ();
      for (auto const& e : defaults::parse (defaultsText).entries)
        {
          auto const parts = e.key.split (QLatin1Char ('.'));
          QColor const c {e.value};
          if (parts.size () < 3 || parts[0] != QLatin1String ("colore") || (parts[1] == QLatin1String ("scuro")) != dark || !c.isValid ()) continue;
          if (parts.size () == 3)
            {
              if (parts[2] == QLatin1String ("Lavorato")) *worked = c;
              else if (parts[2] == QLatin1String ("AltriStandard")) *otherStd = c;
              continue;
            }
          bool ok = false;
          int const type = me.keyToValue (parts[2].toLatin1 ().constData (), &ok);
          if (ok)
            for (auto& i : items)
              if (int (i.type_) == type) (parts[3] == QLatin1String ("testo") ? i.foreground_ : i.background_) = QBrush {c};
        }
      return dark ? items : noWhiteText (items);
    }

    inline QColor defaultWorked (bool dark) {return dark ? QColor {0x26, 0x26, 0x26} : QColor {0xe8, 0xe8, 0xe8};}
    // chi aggiorna, una volta sola per profilo completo: dove c'e' ancora il verde vecchio di serie va il nuovo; un colore scelto
    // dall'operatore, la serie chiara e «WSJT-X classico» non si toccano. Torna quante chiavi ha cambiato.
    // Il colore in uso e' della serie scura se lo dice NBM/DecodeColors. Il classico tiene i colori del tema di prima: li' il
    // colore in uso resta, e si rinnova quando si torna a un tema di NBMODES (leaveClassicWorkedGreen)
    inline QString workedGreenPendingKey () {return QStringLiteral ("NBM/DarkWorkedGreenPending");}
    inline int renewDarkWorkedGreen (QSettings& s, bool classic)
    {
      QString const once = QStringLiteral ("NBM/DarkWorkedGreenOnce");
      if (s.value (once, false).toBool ()) return 0;
      QStringList keys {setKey (true) + QStringLiteral ("WorkedColor"), QStringLiteral ("NBM/Defaults/Applied/colore.scuro.Lavorato")};
      if (s.value (QStringLiteral ("NBM/DecodeColors")).toString ().startsWith (QLatin1String ("scuro")))
        {
          if (classic) s.setValue (workedGreenPendingKey (), true);
          else keys << QStringLiteral ("NBM/WorkedColor");
        }
      int changed = 0;
      for (auto const& k : keys)
        if (s.contains (k) && s.value (k).value<QColor> () == oldDarkWorkedGreen ()) {s.setValue (k, darkWorkedGreen ()); ++changed;}
      s.setValue (once, true);
      return changed;
    }
    // si torna dal classico a un tema di NBMODES: prima che la serie in uso venga salvata o tenuta
    inline void leaveClassicWorkedGreen (QSettings& s)
    {
      if (!s.contains (workedGreenPendingKey ())) return;
      s.remove (workedGreenPendingKey ());
      QString const live = QStringLiteral ("NBM/WorkedColor");
      if (s.value (live).value<QColor> () == oldDarkWorkedGreen ()) s.setValue (live, darkWorkedGreen ());
    }

    inline QColor defaultOtherStd (bool dark) {return dark ? QColor {0x96, 0xac, 0xa2} : QColor {0x80, 0x80, 0x80};}
  }
}

#endif
