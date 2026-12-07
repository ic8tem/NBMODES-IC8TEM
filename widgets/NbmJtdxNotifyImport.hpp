// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (7/12, IC8TEM: «nell'importazione delle opzioni da jtdx devi studiare pure come si importano i
// colori della linguetta notifications»). Funzioni pure, provate da test_nbm_jtdx_notify_import.
//
// Nel JTDX.ini (sezione [Configuration]) la scheda Notifications sta cosi':
//  - colori come QColor (@Variant tipo 0x43): colorX per il tema chiaro, colorX_dark per lo stile scuro
//    (JTDX usa l'uno o l'altro secondo UseDarkStyle). Qui si prende la serie che corrisponde al tema di
//    NBMODES (scuro -> _dark), perche' i colori devono leggersi sul fondo di NBMODES.
//      colorCQ            testo dei CQ                     -> primo piano di CQ
//      colorMyCall        testo col mio nominativo         -> primo piano di MyCall
//      colorTxMsg         sfondo del messaggio trasmesso   -> sfondo di Tx
//      colorStandardCall  altri messaggi standard          -> NBM/Notify/OtherStdColor
//      colorWorkedCall    gia' lavorato                    -> NBM/WorkedColor
//      colorNew<Cat>[Band] sfondo della novita' (CQZ, ITUZ, DXCC, State, Grid, Px, Call) -> sfondo della categoria
//    (alcune versioni scrivono anche «ccolorCQ», un refuso: vale colorCQ)
//  - scelte: new<Cat> (controlla ed evidenzia), new<Cat>Band (per banda), new<Cat>BandMode (per modo),
//    BeepOnNew<Cat>; workedColor/workedStriked/workedUnderlined/workedDontShow; BeepOnMyCall, BeepOnFirstMsg;
//    txtColor (testo/sfondo invertiti), redMarker, blueMarker, hidehintMarker, OtherStandardMessagesMarker,
//    newPotential («Highlight other standard messages»).
// Le chiavi JTDX_contest\... sono di un altro profilo e non si leggono.
#ifndef NBM_JTDX_NOTIFY_IMPORT_HPP
#define NBM_JTDX_NOTIFY_IMPORT_HPP

#include <QColor>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>

namespace nbm
{
  namespace jtdxNotify
  {
    // categoria NBMODES (chiave di NBM/Notify/<cat>), nome JTDX, nomi Highlight di base e per banda
    struct Cat {char const * nbm; char const * jtdx; char const * base; char const * band;};
    inline QList<Cat> cats ()
    {
      return {{"CQZ", "CQZ", "CQZone", "CQZoneBand"}, {"ITUZ", "ITUZ", "ITUZone", "ITUZoneBand"},
              {"DXCC", "DXCC", "DXCC", "DXCCBand"}, {"State", "State", "State", "StateBand"},
              {"Grid", "Grid", "Grid", "GridBand"}, {"Prefix", "Px", "NewPrefix", "PrefixBand"},
              {"Call", "Call", "Call", "CallBand"}};
    }

    // chiavi del JTDX.ini da leggere (per la copia «ripulita»)
    inline QStringList iniKeys ()
    {
      QStringList k;
      for (char const * c : {"CQ", "MyCall", "TxMsg", "StandardCall", "WorkedCall"})
        k << QStringLiteral ("color%1").arg (QLatin1String (c)) << QStringLiteral ("color%1_dark").arg (QLatin1String (c));
      k << QStringLiteral ("ccolorCQ");
      for (auto const& c : cats ())
        {
          QString const j = QLatin1String (c.jtdx);
          k << "colorNew" + j << "colorNew" + j + "_dark" << "colorNew" + j + "Band" << "colorNew" + j + "Band_dark"
            << "new" + j << "new" + j + "Band" << "new" + j + "BandMode" << "BeepOnNew" + j;
        }
      k << "workedColor" << "workedStriked" << "workedUnderlined" << "workedDontShow" << "BeepOnMyCall"
        << "BeepOnFirstMsg" << "txtColor" << "redMarker" << "blueMarker" << "hidehintMarker"
        << "OtherStandardMessagesMarker" << "newPotential" << "ShowDX";
      return k;
    }

    // raw: chiave JTDX -> valore letto (QColor o bool/stringa). Torna il pacchetto per NotifyPage::applyImport:
    //   "bg/<Highlight>", "fg/<Highlight>" -> QColor; "on|band|mode|beep/<cat>" -> bool; "worked/on|strike|
    //   underline|hide" -> bool; "worked/color", "otherStd" -> QColor; "beepMyCall", "beepFirst", "inverse",
    //   "markRed", "markBlue", "hideHint", "markOther", "potential" -> bool.
    // *colours = quanti colori validi, *choices = quante scelte; vuoto se nel file non c'e' niente.
    inline QVariantMap payload (QVariantMap const& raw, bool dark, int * colours = nullptr, int * choices = nullptr)
    {
      QVariantMap out;
      int nc = 0, nb = 0;
      auto color = [&] (QString const& key, QString const& to) {
          QString const k = dark ? key + "_dark" : key;
          QVariant v = raw.value (k);
          if (!v.isValid () && key == QLatin1String ("colorCQ") && !dark) v = raw.value (QStringLiteral ("ccolorCQ"));
          QColor const c = v.value<QColor> ();
          if (c.isValid ()) {out[to] = c; ++nc;}
        };
      auto flag = [&] (QString const& key, QString const& to) {
          if (!raw.contains (key)) return;
          auto const s = raw.value (key).toString ().trimmed ().toLower ();
          out[to] = s == QLatin1String ("true") || s == QLatin1String ("1");
          ++nb;
        };
      color ("colorCQ", "fg/CQ");
      color ("colorMyCall", "fg/MyCall");
      color ("colorTxMsg", "bg/Tx");
      color ("colorStandardCall", "otherStd");
      color ("colorWorkedCall", "worked/color");
      for (auto const& c : cats ())
        {
          QString const j = QLatin1String (c.jtdx), n = QLatin1String (c.nbm);
          color ("colorNew" + j, "bg/" + QLatin1String (c.base));
          color ("colorNew" + j + "Band", "bg/" + QLatin1String (c.band));
          flag ("new" + j, "on/" + n);
          flag ("new" + j + "Band", "band/" + n);
          flag ("new" + j + "BandMode", "mode/" + n);
          flag ("BeepOnNew" + j, "beep/" + n);
        }
      flag ("workedColor", "worked/on");
      flag ("workedStriked", "worked/strike");
      flag ("workedUnderlined", "worked/underline");
      flag ("workedDontShow", "worked/hide");
      flag ("BeepOnMyCall", "beepMyCall");
      flag ("BeepOnFirstMsg", "beepFirst");
      flag ("txtColor", "inverse");
      flag ("redMarker", "markRed");
      flag ("blueMarker", "markBlue");
      flag ("hidehintMarker", "hideHint");
      flag ("OtherStandardMessagesMarker", "markOther");
      flag ("newPotential", "potential");
      flag ("ShowDX", "showDx");
      if (colours) *colours = nc;
      if (choices) *choices = nb;
      return out;
    }
  }
}

#endif
