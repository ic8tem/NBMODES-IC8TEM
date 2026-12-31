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
//    workedColor/workedStriked/workedUnderlined/workedDontShow (i BeepOn... non si portano, voce 688);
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

#include "NbmWorkedGreen.hpp"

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
            << "new" + j << "new" + j + "Band" << "new" + j + "BandMode";
        }
      k << "workedColor" << "workedStriked" << "workedUnderlined" << "workedDontShow"
        << "txtColor" << "redMarker" << "blueMarker" << "hidehintMarker"
        << "OtherStandardMessagesMarker" << "newPotential" << "ShowDX"
        << "73RR73Marker";   // voce 465: casella «RR73/73» accanto a «CQ/73 in message»
      return k;
    }

    // IC8TEM-Claude (17/12, voce 465, IC8TEM: «studia i colori di jtdx, le impostazioni, così migliori l'import»):
    // nel JTDX.ini un colore e' un QColor (@Variant 0x43, quello che scrive la 2.2.160, a volte fra virgolette
    // quando i byte contengono «;» o «,»), ma le versioni vecchie lo salvavano come testo (#rrggbb, #aarrggbb o un
    // nome). Si accettano tutti. Le righe di NBMODES sono opache: l'alfa si toglie, cosi' un #00rrggbb non
    // fa sparire una riga.
    inline QColor toColor (QVariant const& v)
    {
      QColor c;
      if (v.userType () == QMetaType::QColor) c = v.value<QColor> ();
      else if (v.userType () == QMetaType::QString || v.userType () == QMetaType::QByteArray)
        {
          auto const s = v.toString ().trimmed ();
          if (s.startsWith ('#') || (!s.isEmpty () && s.at (0).isLetter () && QColor::isValidColor (s))) c = QColor {s};
          // revisione 465: il nome «transparent» non e' un colore da riga (diventerebbe nero)
          if (!s.startsWith ('#') && c.isValid () && c.alpha () == 0) c = QColor {};
        }
      if (c.isValid ()) c.setAlpha (255);
      return c;
    }

    // raw: chiave JTDX -> valore letto (QColor o bool/stringa). Torna il pacchetto per NotifyPage::applyImport:
    //   "bg/<Highlight>", "fg/<Highlight>" -> QColor; "on|band|mode/<cat>" -> bool; "worked/on|strike|
    //   underline|hide" -> bool; "worked/color", "otherStd" -> QColor; "inverse",
    //   "markRed", "markBlue", "hideHint", "markOther", "potential" -> bool.
    // *colours = quanti colori validi, *choices = quante scelte; vuoto se nel file non c'e' niente.
    // IC8TEM-Claude (17/12, voce 465): NBMODES tiene due serie di colori (tema chiaro e scuro, 7/12) come JTDX:
    // oltre ai colori senza prefisso (serie del tema in uso, come prima) il pacchetto porta le due serie intere,
    // "light/..." e "dark/...", e la scheda Notifiche le mette ognuna al suo posto. Prima la serie dell'altro tema
    // restava quella di serie di NBMODES: chi in JTDX usava lo stile scuro e in NBMODES il tema chiaro perdeva i
    // suoi colori scuri. *otherColours = colori validi dell'altra serie.
    inline QVariantMap payload (QVariantMap const& raw, bool dark, int * colours = nullptr, int * choices = nullptr,
                                int * otherColours = nullptr)
    {
      QVariantMap out;
      int nc = 0, nb = 0, no = 0;
      auto colorIn = [&] (bool set, QString const& key, QString const& to, int * n) {
          QString const k = set ? key + "_dark" : key;
          QVariant v = raw.value (k);
          // la 2.2.160 scrive sia «ccolorCQ» (refuso vecchio) sia «colorCQ»: vale colorCQ, se manca il refuso
          if (!v.isValid () && key == QLatin1String ("colorCQ") && !set) v = raw.value (QStringLiteral ("ccolorCQ"));
          QColor c = toColor (v);
          if (!c.isValid ()) return;
          // IC8TEM-Claude (31/12, voce 878): il verde «gia' lavorato» di serie di JTDX, sul tema scuro, copre il testo dei CQ: arriva
          // gia' corretto come quello di NBMODES (voce 850). Un colore scelto in JTDX resta
          if (set && key == QLatin1String ("colorWorkedCall") && c == notifyColors::oldDarkWorkedGreen ()) c = notifyColors::darkWorkedGreen ();
          out[(set ? QStringLiteral ("dark/") : QStringLiteral ("light/")) + to] = c;
          if (set == dark) out[to] = c;
          ++*n;
        };
      auto color = [&] (QString const& key, QString const& to) {
          colorIn (dark, key, to, &nc);
          colorIn (!dark, key, to, &no);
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
        }
      flag ("workedColor", "worked/on");
      flag ("workedStriked", "worked/strike");
      flag ("workedUnderlined", "worked/underline");
      flag ("workedDontShow", "worked/hide");
      flag ("txtColor", "inverse");
      flag ("redMarker", "markRed");
      flag ("blueMarker", "markBlue");
      flag ("hidehintMarker", "hideHint");
      flag ("OtherStandardMessagesMarker", "markOther");
      flag ("newPotential", "potential");
      flag ("ShowDX", "showDx");
      flag ("73RR73Marker", "rr73");   // voce 465: = «Highlight also messages with 73 or RR73» (Highlight73)
      if (colours) *colours = nc;
      if (choices) *choices = nb;
      if (otherColours) *otherColours = no;
      return out;
    }
  }
}

#endif
