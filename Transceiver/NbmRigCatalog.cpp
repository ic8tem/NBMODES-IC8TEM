// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 41): elenco radio unico. Vedi NbmRigCatalog.hpp.
#include "NbmRigCatalog.hpp"

namespace nbm
{
  namespace rigs
  {
    namespace
    {
      // presi l'11/12 da «rigctl-jtdx --list» di JTDX 159-32A e 160-rc4...rc10 e dai nomi radio di
      // MSHV 2.76.7 (LZ2HV), confrontati con «rigctl --list» dell'Hamlib di NBMODES: stesso driver
      Alias const table[] = {
        // JTDX (Hamlib di JTDX)
        {"Yaesu MARK-V FT-1000MP", "Yaesu FT-1000MP MARK-V"},
        {"Yaesu MARK-V Field FT-1000MP", "Yaesu FT-1000MP MARK-V Field"},
        // «Guohe Q900/PMR-171» di JTDX NON sono alias: in JTDX stanno nel driver Yaesu, da noi nel
        // driver guohetec (protocollo diverso). Si scelgono a mano.
        {"OZ9AEC GQRX", "GQRX GQRX"},
        {"W1HKJ FLRig", "FLRig FLRig"},
        {"FLRig", "FLRig FLRig"},
        {"Thetis", "TAPR Thetis"},
        {"Ten-Tec TT-565 Orion", "Ten-Tec TT-565/566 Orion I/II"},
        {"Flex-radio 6xxx", "FlexRadio 6xxx"},
        {"Flex-radio/Apache PowerSDR", "FlexRadio/Apache PowerSDR"},
        {"FlexRadio/ANAN PowerSDR/Thetis", "FlexRadio/Apache PowerSDR"},
        {"Flex-radio SDR-1000", "FlexRadio SDR-1000"},
        {"Flex-radio SmartSDR Slice A", "FlexRadio SmartSDR Slice A"},
        {"Flex-radio SmartSDR Slice B", "FlexRadio SmartSDR Slice B"},
        {"Flex-radio SmartSDR Slice C", "FlexRadio SmartSDR Slice C"},
        {"Flex-radio SmartSDR Slice D", "FlexRadio SmartSDR Slice D"},
        {"Flex-radio SmartSDR Slice E", "FlexRadio SmartSDR Slice E"},
        {"Flex-radio SmartSDR Slice F", "FlexRadio SmartSDR Slice F"},
        {"Flex-radio SmartSDR Slice G", "FlexRadio SmartSDR Slice G"},
        {"Flex-radio SmartSDR Slice H", "FlexRadio SmartSDR Slice H"},
        {"Icom ICR-8500", "Icom IC-R8500"},
        {"Barrett 4100", "Rhode&Schwarz 4100"},
        // nomi vecchi delle radio TCI di NBMODES (gia' convertiti in Configuration::read_settings)
        {"TCI Client RX1", "TCI-client1"},
        {"TCI Client RX2", "TCI-client2"},
        // MSHV (nomi che non combaciano nemmeno togliendo spazi e trattini)
        {"Icom IC-785x", "Icom IC-7850/7851"},
        {"Kenwood TS-440", "Kenwood TS-440S"},
        {"Kenwood TM-D710", "Kenwood TM-D710(G)"},
        // «Yaesu FT-DX101» (D o MP?) e «Elecraft K3/KX3» (K3 o KX3?) non hanno un alias: a mano
        {"Ten-Tec TT-563 Omni VI Plus", "Ten-Tec Omni VI Plus"},
        {"Icom IC-7300 (Hamlib)", "Icom IC-7300"},
      };

      QString squeeze (QString const& s)
      {
        QString out;
        for (auto const c : s)
          if (c.isLetterOrNumber ()) out += c.toLower ();
        return out;
      }
    }

    Alias const * aliases (int * count)
    {
      if (count) *count = int (sizeof table / sizeof table[0]);
      return table;
    }

    Engine engineOf (QString const& key)
    {
      if (key == "None") return Engine::None;
      if (key.startsWith ("TCI-client", Qt::CaseInsensitive) || key.startsWith ("TCI Client", Qt::CaseInsensitive)) return Engine::Tci;
      if (key == "Icom LAN") return Engine::IcomLan;
      if (key.endsWith ("(native)")) return Engine::Native;
      if (key.startsWith ("OmniRig")) return Engine::OmniRig;
      if (key == "DX Lab Suite Commander") return Engine::DxLab;
      if (key == "Ham Radio Deluxe") return Engine::Hrd;
      return Engine::Hamlib;
    }

    QString resolve (QString const& name, QStringList const& keys, Match * how)
    {
      if (how) *how = Match::Exact;
      auto const n = name.trimmed ();
      if (n.isEmpty ()) return {};
      if (keys.contains (name)) return name;
      if (keys.contains (n)) return n;
      for (auto const& k : keys)
        if (0 == k.compare (n, Qt::CaseInsensitive)) return k;
      if (how) *how = Match::Alias;
      for (auto const& a : table)
        if (0 == n.compare (QLatin1String {a.from}, Qt::CaseInsensitive) && keys.contains (QLatin1String {a.to}))
          return QString::fromLatin1 (a.to);
      if (!how) return {};                      // senza «how»: niente confronto approssimato
      *how = Match::Squeezed;
      // «Yaesu FT-DX10» (MSHV) = «Yaesu FTDX-10»: solo se combacia una voce sola
      auto const s = squeeze (n);
      QString found;
      for (auto const& k : keys)
        if (squeeze (k) == s)
          {
            if (!found.isEmpty ()) return {};
            found = k;
          }
      return found;
    }
  }
}
