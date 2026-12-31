// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 829, IK0NHT: «l'ascolto banda larga in ft8 hf-50 non deve poter confondere eventuale ascolto con
// transverter o ascolto utile a qmap o map65. puoi a questo punto inserire linguette diverse per vari modi e bande»): che cosa
// ascolta ogni linguetta, con quale oscillatore, e quando il ricevitore, che e' uno solo, non puo' servire anche lei.
// Solo conti e impostazioni, niente finestre: provato in tests/unit/common/test_nbm_wide_use.cpp.
#ifndef NBM_WIDE_USE_HPP
#define NBM_WIDE_USE_HPP

#include <QCoreApplication>
#include <QList>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <algorithm>
#include <cmath>
#include "widgets/NbmWideModes.hpp"

namespace nbm
{
  namespace wide
  {
    // Msk144: il posto per il motore a banda larga della voce 820, nascosta finche' non c'e'
    enum class Use {Hf, Vhf, Eme, Msk144};

    // HF e 50 MHz si ricevono senza transverter; da 60 MHz in su la frequenza vera e' RF = FI + oscillatore
    constexpr double HfTopHz = 60.0e6;

    // loHz: transverter della linguetta VHF. C'e' chi ne ha uno anche per i 50 MHz (22 MHz, da 50 a 28)
    inline Use useOf (double rfHz, double loHz = 0)
    {
      return rfHz > HfTopHz || (rfHz >= 50.0e6 && loHz > 0 && loHz < rfHz) ? Use::Vhf : Use::Hf;
    }
    inline bool listens (Use u) {return u == Use::Hf || u == Use::Vhf;}
    inline QString useKey (Use u)
    {
      return u == Use::Vhf ? QStringLiteral ("Vhf") : u == Use::Eme ? QStringLiteral ("Eme")
        : u == Use::Msk144 ? QStringLiteral ("Msk144") : QStringLiteral ("Hf");
    }
    inline Use useFromKey (QString const& k)
    {
      return k == QLatin1String ("Vhf") ? Use::Vhf : k == QLatin1String ("Eme") ? Use::Eme : Use::Hf;
    }

    // oscillatore della linguetta: in HF sempre 0, qualunque cosa sia scritta altrove
    inline double loOf (Use u, double tabLoHz) {return u == Use::Vhf ? tabLoHz : 0.0;}

    // toglie dall'elenco i canali dell'altra linguetta e li restituisce, per dirlo a chi li ha scritti
    inline QStringList takeForeign (Use u, QList<double>& dials, QList<QStringList>& modes, double loHz = 0)
    {
      QStringList out;
      for (int i = dials.size () - 1; i >= 0; --i)
        if (useOf (dials[i], loHz) != u)
          {
            out.prepend (formatMHz (dials[i]));
            dials.removeAt (i);
            if (i < modes.size ()) modes.removeAt (i);
          }
      return out;
    }

    // ---------------------------------------------------------------- impostazioni di ogni linguetta

    struct Channels
    {
      QList<double> dialsHz;
      QStringList modes;          // «14.0800=FT4», come le scriveva la finestra con un elenco solo
      QString mode;               // modo dei canali senza il loro
      double loHz {0};
    };

    inline QString useGroup (Use u) {return QStringLiteral ("NBM/Wide/") + useKey (u) + '/';}

    inline Channels load (QSettings const& s, Use u)
    {
      Channels c;
      auto const g = useGroup (u);
      for (auto const& v : s.value (g + "DialsMHz").toList ()) c.dialsHz << qRound64 (v.toDouble () * 1e4) * 100.0;
      c.modes = s.value (g + "ChannelModes").toStringList ();
      c.mode = s.value (g + "DefaultMode", "FT8").toString ();
      c.loHz = loOf (u, s.value (g + "LoMHz").toDouble () * 1e6);
      return c;
    }

    inline void save (QSettings& s, Use u, Channels const& c)
    {
      auto const g = useGroup (u);
      QVariantList mhz;
      for (double hz : c.dialsHz) mhz << hz / 1e6;
      s.setValue (g + "DialsMHz", mhz);
      s.setValue (g + "ChannelModes", c.modes);
      s.setValue (g + "DefaultMode", c.mode);
      if (u == Use::Vhf) s.setValue (g + "LoMHz", c.loHz / 1e6);
    }

    // Una volta sola: l'elenco unico di prima si divide per frequenza. Le chiavi vecchie restano, per chi torna a una versione
    // di prima. sourceLoHz: l'oscillatore di «Sorgente SDR in ricezione», che valeva per tutti i canali, passa a VHF
    inline bool migrate (QSettings& s, double sourceLoHz, QList<double> const& defaultHfMHz)
    {
      if (s.contains (useGroup (Use::Hf) + "DialsMHz")) return false;
      auto const old = s.value ("NBM/Wide/DialsMHz").toList ();
      auto const modes = s.value ("NBM/Wide/ChannelModes").toStringList ();
      auto const mode = parseModes (s.value ("NBM/Wide/DefaultMode").toString ()).join ('+');
      Channels hf, vhf;
      hf.mode = vhf.mode = mode.isEmpty () ? QStringLiteral ("FT8") : mode;
      for (auto const& v : old)
        {
          double const hz = v.toDouble () * 1e6;
          (useOf (hz, sourceLoHz) == Use::Hf ? hf : vhf).dialsHz << hz;
        }
      for (auto const& m : modes)
        (useOf (m.section ('=', 0, 0).toDouble () * 1e6, sourceLoHz) == Use::Hf ? hf : vhf).modes << m;
      bool const onlyVhf = hf.dialsHz.isEmpty () && !vhf.dialsHz.isEmpty ();
      if (hf.dialsHz.isEmpty ()) for (double mhz : defaultHfMHz) hf.dialsHz << mhz * 1e6;
      if (vhf.dialsHz.isEmpty ()) vhf.dialsHz << 144174000.0;
      vhf.loHz = sourceLoHz;
      save (s, Use::Hf, hf);
      save (s, Use::Vhf, vhf);
      s.setValue ("NBM/Wide/Tab", useKey (onlyVhf ? Use::Vhf : Use::Hf));
      return true;
    }

    // ---------------------------------------------------------------- un ricevitore solo: chi puo' usarlo

    struct Situation
    {
      Use use {Use::Hf};
      double tabLoHz {0};
      double sourceLoHz {0};             // oscillatore di «Sorgente SDR in ricezione»: dice dov'e' attaccato il ricevitore
      bool reception {false};            // l'SDR da' anche la ricezione di NBMODES o il secondo canale
      bool radioCentred {false};         // l'I/Q e' centrato sulla radio (IC-7610, diretta o con la sua ExtIO)
      bool dialCentred {false};          // e il centro si prende dalla frequenza mostrata (IC-7610 diretta): gli oscillatori non contano
      double radioHz {0};                // frequenza mostrata, quella vera; 0 = la radio non risponde
      bool map65 {false};                // MAP65 o QMAP riceve
      bool map65SameReceiver {true};
      double map65LoHz {0};
    };

    enum class Clash {None, Map65, Converter, OtherLo, Radio, NoLo};

    // L'oscillatore con cui ascolta la linguetta. In HF un transverter non conta mai; un offset sotto zero invece e' di sicuro un
    // upconverter davanti all'SDR (per esempio -125 MHz: i 14,074 arrivano a 139,074) e le frequenze HF sono vere solo con lui
    inline double listenLo (Situation const& s)
    {
      return s.use == Use::Hf ? (s.radioCentred ? 0.0 : std::min (0.0, s.sourceLoHz)) : loOf (s.use, s.tabLoHz);
    }

    // Il primo motivo per cui la linguetta non puo' ascoltare. MAP65 e QMAP vengono prima di tutto: il ricevitore e' loro
    inline Clash clash (Situation const& s)
    {
      auto const differ = [] (double a, double b) {return std::abs (a - b) > 0.5;};
      if (!listens (s.use)) return Clash::None;
      double const lo = listenLo (s);
      if (s.map65 && (!s.map65SameReceiver || (!s.dialCentred && differ (s.map65LoHz, lo)))) return Clash::Map65;
      if (s.radioCentred && s.radioHz > 0)
        {
          // la radio sotto i 60 MHz e' sulla sua antenna, sopra ha davanti il transverter: lo dice la frequenza
          if ((s.use == Use::Hf) != (useOf (s.radioHz) == Use::Hf)) return Clash::Radio;
          // con la DLL ExtIO il centro e' quello della radio: con un offset che non la porta fra 0 e 60 MHz non si sa dov'e'
          double const radio = s.radioHz - lo;
          return s.use == Use::Vhf && !s.dialCentred && !(radio > 0 && radio <= HfTopHz) ? Clash::NoLo : Clash::None;
        }
      if (s.use == Use::Hf) return differ (s.sourceLoHz, lo) ? Clash::Converter : Clash::None;
      return s.reception && differ (s.sourceLoHz, lo) ? Clash::OtherLo : Clash::None;
    }

    inline QString mhzText (double hz) {return formatMHz (hz);}

    inline QString clashText (Clash c, Situation const& s)
    {
      switch (c)
        {
        case Clash::Map65:
          return QCoreApplication::translate ("nbm::WideWatch", "The receiver is busy with MAP65 or QMAP: nothing is received here. To listen here, "
                                              "close them.");
        case Clash::Converter:
          return QCoreApplication::translate ("nbm::WideWatch", "The receiver is behind a converter (transverter offset %1 MHz): HF frequencies would be "
                                              "wrong, so nothing is received here. On the HF antenna, set the offset to 0 in "
                                              "File › SDR receive source and turn off QO-100.").arg (mhzText (s.sourceLoHz));
        case Clash::OtherLo:
          return QCoreApplication::translate ("nbm::WideWatch", "The same receiver is used for reception with a transverter offset of %1 MHz, here it is "
                                              "%2 MHz: nothing is received here. Make them equal, or stop receiving from the SDR.")
                   .arg (mhzText (s.sourceLoHz), mhzText (s.tabLoHz));
        case Clash::Radio:
          return QCoreApplication::translate ("nbm::WideWatch", "The I/Q follows the radio, which is on %1 MHz: nothing is received here. Tune the radio "
                                              "to the band of this tab; enter a transverter in Settings › Frequencies.").arg (mhzText (s.radioHz));
        case Clash::NoLo:
          return QCoreApplication::translate ("nbm::WideWatch", "The radio is behind a transverter: enter its offset here, then press Apply.");
        default:
          return {};
        }
    }
  }
}

#endif
