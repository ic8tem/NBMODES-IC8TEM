// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 122, IC8TEM: «nel nbmodes vorrei che le impostazioni di jtdx siano importabili
// totalmente»): tabella JTDX -> NBMODES di tutte le chiavi di JTDX 2.2.160 (e di JTDX contest 3.0 rc) che hanno
// un equivalente in NBMODES, con la conversione del formato quando serve.
// Studiata sul codice JTDX 159 (github jtdx-project/jtdx, base della 160) e sulle chiavi del binario 2.2.160 rc9.
// Le chiavi della stazione (nominativo, radio, CAT, PTT, audio, UDP, log) e quelle della scheda Notifications
// restano nel percorso interattivo di NbmSettingsImport.cpp / NbmJtdxNotifyImport.hpp: qui non compaiono.
// Le chiavi senza equivalente vengono solo contate ed elencate (voci 124-131: le funzioni mancanti).
// Chiavi sempre nella forma di QSettings: "Sezione/Chiave" (la "RRR\RR73" dell'ini e' "Common/RRR/RR73",
// la sezione "WSPR%20Band%20Hopping" e' "WSPR Band Hopping").
#ifndef NBM_JTDX_FULL_IMPORT_HPP
#define NBM_JTDX_FULL_IMPORT_HPP

#include <QList>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>

#include "NbmJtdxNotifyImport.hpp"
#include "NbmCtyPrefix.hpp"

namespace nbm
{
  namespace jtdxFull
  {
    enum class Conv
    {
      Same,        // stesso valore
      Invert,      // booleano rovesciato
      Plus1,       // JTDX 0..2 -> NBMODES 1..3 (FT8Sensitivity: stesse tre voci del menu)
      MsToS,       // JTDX millisecondi interi -> NBMODES secondi (TxDelayInt -> TxDelay)
      DepthLow3,   // profondita' 1..3 nei 3 bit bassi di NDepth, gli altri bit (AP, medie) restano di NBMODES
      Mode,        // solo i modi che NBMODES conosce
      SaveWav,     // 0/1/2 -> SaveNone / SaveDecoded / SaveAll
      ClearDx,     // ClearCallGrid -> clear_DXcall + clear_DXgrid
      TuneTimer,   // secondi di Tune (0 = senza limite) -> TuneWatchdog + TuneWatchdogTime
      TciAudio,    // JTDX ha una sola casella per l'audio TCI: in NBMODES vale per RX (TCIAudio) e TX (TCIAudioTX)
      FilterOn,    // voce 465: un filtro della finestra Filtri vale solo con i Filtri accesi: acceso -> anche NBM/Filter/On
      Wanted,      // voce 465: liste «Wanted» di JTDX (separate da virgole) -> voci dell'elenco Ricercati NBM/Wanted
      Alert,       // voce 465: un avviso sonoro acceso accende anche l'interruttore generale alert_Enabled
      // IC8TEM-Claude (17/12, voce 465, risposte di IC8TEM alle domande 2 e 3)
      WantedCountry, // paesi Wanted di JTDX (prefissi S0, IS0, IT9, JD1/O) -> «"Nome"» del cty.dat, WAE comprese
      Switch,        // interruttore di una lista di JTDX: lo legge la conversione della lista, qui solo «usato»
      IgnoreCalls,   // filtro nominativi di JTDX (nasconde) -> elenco ignorati + «Nascondi › elenco ignorati»
      DxccNo         // filtro paesi di JTDX (nasconde) -> Filtri › DXCC no (prefissi principali del cty.dat)
    };

    // IC8TEM-Claude (17/12, voce 465, IC8TEM: «studia i colori di jtdx, le impostazioni, così migliori l'import»):
    // voci dell'elenco Ricercati da una lista Wanted di JTDX. kind: 'C' nominativi (come sono), 'P' prefissi (con
    // l'asterisco, che in NBMODES vuol dire «comincia con»), 'G' locatori (i primi 4 caratteri, solo se validi).
    // Le voci gia' nell'elenco restano, senza doppioni. I paesi di JTDX (prefissi DXCC: S0, JD1/O) li converte
    // wantedCountries col cty.dat.
    // *dropped = voci scartate (locatori non validi, nominativi con spazi o troppo lunghi), per l'elenco di cio' che
    // non si importa (revisione 465: prima sparivano senza traccia)
    inline QStringList wantedEntries (QVariant const& v, char kind, QStringList list, QStringList * dropped = nullptr)
    {
      QStringList raw = v.userType () == QMetaType::QStringList ? v.toStringList () : v.toString ().split (',');
      for (auto e : raw)
        {
          e = e.trimmed ().toUpper ();
          e.remove ('"');
          if (e.isEmpty ()) continue;
          if (kind == 'P' && !e.endsWith ('*')) e += '*';
          if (kind == 'G')
            {
              e = e.left (4);
              if (e.size () != 4 || e[0] < 'A' || e[0] > 'R' || e[1] < 'A' || e[1] > 'R' || !e[2].isDigit () || !e[3].isDigit ())
                {
                  if (dropped) *dropped << e;
                  continue;
                }
            }
          if (kind == 'C' && (e.contains (' ') || e.size () > 13))
            {
              if (dropped) *dropped << e;
              continue;
            }
          if (!list.contains (e, Qt::CaseInsensitive)) list << e;
        }
      return list;
    }

    // IC8TEM-Claude (17/12, voce 465, IC8TEM: «i nomi dei paesi ricercati vanno secondo i prefissi, compreso della
    // lista wae (is0 it9)»): ogni prefisso diventa il nome del suo paese fra virgolette («IS0» -> «"Sardinia"»,
    // «IT9» -> «"Sicily"», non «"Italy"»), come lo confrontano i Ricercati (DecodeClassification: nome DXCC e WAE).
    // asName false: il prefisso principale del cty.dat (per Filtri › DXCC no, che divide le voci agli spazi); li' le
    // entita' solo WAE (IT9, IG9, GM/S) non servirebbero a niente, perche' i Filtri guardano il paese DXCC: si
    // scartano dicendolo (revisione 465). Le voci scartate vanno in *dropped, ognuna col suo perche'.
    inline QStringList countryEntries (QVariant const& v, cty::Table const* table, bool asName, QStringList list,
                                       QStringList * dropped = nullptr)
    {
      QStringList raw = v.userType () == QMetaType::QStringList ? v.toStringList () : v.toString ().split (',');
      for (auto e : raw)
        {
          e = e.trimmed ().toUpper ();
          e.remove ('"');
          if (e.isEmpty ()) continue;
          int const i = table ? cty::find (*table, e) : -1;
          if (i < 0)
            {
              if (dropped) *dropped << e + (table && !table->isEmpty () ? QStringLiteral (" (paese non trovato nel cty.dat)")
                                                                        : QStringLiteral (" (cty.dat non letto)"));
              continue;
            }
          auto const& ent = table->entities[i];
          if (!asName && ent.wae)
            {
              if (dropped) *dropped << e + QStringLiteral (" (%1, solo WAE: i Filtri guardano il paese DXCC)").arg (ent.name);
              continue;
            }
          auto const out = asName ? QString {'"' + ent.name + '"'} : ent.primary.toUpper ();
          if (!list.contains (out, Qt::CaseInsensitive)) list << out;
        }
      return list;
    }

    // revisione 465: chiavi di NBMODES che l'interruttore generale riaccenderebbe (servono in «current» a convert)
    inline QStringList otherFilterKeys ()
    {
      return {"NBM/Filter/Continents", "NBM/Filter/DxccYes", "NBM/Filter/DxccNo", "NBM/Filter/GridYes",
              "NBM/Filter/GridNo", "NBM/Filter/OnlyNew"};
    }
    inline QStringList otherAlertKeys ()
    {
      return {"Configuration/alert_CQ", "Configuration/alert_Continent", "Configuration/alert_ContinentOB",
              "Configuration/alert_Wanted", "Configuration/alert_QSYmessage"};
    }

    enum Group {Station, Decoder, Waterfall, Operating, Filters, Logging, Radio, GroupCount};

    struct Map
    {
      char const * jtdx;
      char const * nbm;
      Conv conv;
      Group group;
      int min {0}, max {-1};   // intervallo accettato da NBMODES (dopo la conversione); max < min = nessun controllo
    };

    inline QList<Map> const& table ()
    {
      static QList<Map> const t {
        // ---- trasmissione e stazione
        {"Configuration/TxDelayInt", "Configuration/TxDelay", Conv::MsToS, Station, 0, 500},
        {"Configuration/TxWatchdogTimer", "Configuration/TxWatchdog", Conv::Same, Station, 0, 99},
        {"Configuration/TuneTimer", "Configuration/TuneWatchdog", Conv::TuneTimer, Station, 0, 300},
        {"Configuration/IDint", "Configuration/IDint", Conv::Same, Station, 0, 99},
        {"Configuration/After73", "Configuration/After73", Conv::Same, Station},
        {"Configuration/73TxDisable", "Configuration/73TxDisable", Conv::Same, Station},
        {"Configuration/Tx2QSO", "Configuration/Tx2QSO", Conv::Same, Station},
        {"Configuration/TxQSYAllowed", "Configuration/TxQSYAllowed", Conv::Same, Station},
        {"Configuration/QuickCall", "Configuration/QuickCall", Conv::Same, Station},
        {"Configuration/Type2MsgGen", "Configuration/Type2MsgGen", Conv::Same, Station},
        {"Configuration/stations", "Configuration/stations", Conv::Same, Station},
        {"Common/TxFreq", "Common/TxFreq", Conv::Same, Station, 0, 5000},
        {"Common/RxFreq", "Common/RxFreq", Conv::Same, Station, 0, 5000},
        {"Common/WSPRfreq", "Common/WSPRfreq", Conv::Same, Station, 1400, 1600},
        {"Common/PctTx", "Common/PctTx", Conv::Same, Station, 0, 100},
        {"Common/dBm", "Common/dBm", Conv::Same, Station, 0, 60},
        {"Common/OutAttenuation", "Common/OutAttenuation", Conv::Same, Station, 0, 450},
        {"Common/LockTxFreq", "Common/HoldTxFreq", Conv::Same, Station},
        {"Common/SkipTx1", "Common/tx1State", Conv::Invert, Station},   // NBMODES: tx1State = Tx1 acceso (voce 123)
        {"Common/RRR/RR73", "Common/RR73", Conv::Same, Station},
        {"MainWindow/RRR/RR73", "Common/RR73", Conv::Same, Station},                  // 2.2.160: in MainWindow
        {"Common/73TxDisable", "Configuration/73TxDisable", Conv::Same, Station},       // 2.2.160: in Common
        {"Common/QuickCall", "Configuration/QuickCall", Conv::Same, Station},           // 2.2.160: in Common
        {"Common/AutoSequence", "Common/AutoSeq", Conv::Same, Station},
        {"MainWindow/TxFirst", "MainWindow/TxFirst", Conv::Same, Station},
        // ---- decodificatore
        // Aggressive e nTrials hanno lo stesso nome ma scale diverse (JTDX 1..5 e 1..8 per il suo JT65,
        // NBMODES 0..10 e 0..12): non sono equivalenti, restano tra le chiavi senza equivalente
        {"Configuration/Decode52", "Configuration/Decode52", Conv::Same, Decoder},
        {"Common/Mode", "Common/Mode", Conv::Mode, Decoder},
        {"Common/NDepth", "Common/NDepth", Conv::DepthLow3, Decoder, 1, 3},
        {"Common/FT8threads", "Common/FT8threads", Conv::Same, Decoder, 0, 12},
        {"Common/FT8Sensitivity", "Common/FT8Sensitivity", Conv::Plus1, Decoder, 1, 3},
        {"Common/FT8WideDXCallSearch", "Common/FT8WideDXCallSearch", Conv::Same, Decoder},
        {"Common/NFT8QSORXfreqSensitivity", "Common/NFT8QSORXfreqSensitivity", Conv::Same, Decoder, 1, 3},
        {"Common/NFT8Passes", "Common/NFT8Cycles", Conv::Same, Decoder, 1, 3},     // 2.2.160
        // IC8TEM-Claude (17/12, voce 465/461): NFT8Cycles e' la chiave di JTDX fino a 2.2.160-rc7 (e del 159 e contest
        // 3.0), NFT8Passes da rc8 in poi (stringhe dei jtdx.exe rc4..rc10 in C:/JTDX64). JTDX non cancella le chiavi
        // vecchie: con tutte e due nel file vale NFT8Passes e NFT8Cycles e' un resto (vedi convert)
        {"Common/NFT8Cycles", "Common/NFT8Cycles", Conv::Same, Decoder, 1, 3},     // 159, fino a rc7, contest 3.0
        {"Common/HideFT8Dupes", "Common/HideFT8Dupes", Conv::Same, Decoder},
        {"Common/SWLMode", "Common/SWL", Conv::Same, Decoder},
        // ---- spettro e cascata
        {"WideGraph/PlotZero", "WideGraph/PlotZero", Conv::Same, Waterfall},
        {"WideGraph/PlotGain", "WideGraph/PlotGain", Conv::Same, Waterfall},
        {"WideGraph/Plot2dGain", "WideGraph/Plot2dGain", Conv::Same, Waterfall},
        {"WideGraph/Plot2dZero", "WideGraph/Plot2dZero", Conv::Same, Waterfall},
        {"WideGraph/Percent2D", "WideGraph/Percent2D", Conv::Same, Waterfall, 0, 100},
        {"WideGraph/WaterfallAvg", "WideGraph/WaterfallAvg", Conv::Same, Waterfall, 1, 50},
        {"WideGraph/Current", "WideGraph/Current", Conv::Same, Waterfall},
        {"WideGraph/Cumulative", "WideGraph/Cumulative", Conv::Same, Waterfall},
        {"WideGraph/BinsPerPixel", "WideGraph/BinsPerPixel", Conv::Same, Waterfall, 1, 100},
        {"WideGraph/StartFreq", "WideGraph/StartFreq", Conv::Same, Waterfall, 0, 5000},
        {"WideGraph/WaterfallPalette", "WideGraph/WaterfallPalette", Conv::Same, Waterfall},
        {"WideGraph/UserPalette", "WideGraph/UserPalette", Conv::Same, Waterfall},
        {"WideGraph/Timestamp", "WideGraph/Timestamp", Conv::Same, Waterfall},
        {"WideGraph/Bars", "WideGraph/Bars", Conv::Same, Waterfall},
        {"WideGraph/Freq", "WideGraph/Freq", Conv::Same, Waterfall},
        // voce 461 (secondo giro): i comandi dello spettro di NBMODES seguono NBM/SpectrumControls (voce 426, visibili =
        // true), che all'avvio vince su WideGraph/HideControls: importato li', «Controls» di JTDX non cambiava niente
        {"WideGraph/HideControls", "NBM/SpectrumControls", Conv::Invert, Waterfall},
        // ---- finestra principale e uso
        {"Configuration/Font", "Configuration/Font", Conv::Same, Operating},
        {"Configuration/DecodedTextFont", "Configuration/DecodedTextFont", Conv::Same, Operating},
        {"Configuration/InsertBlank", "Configuration/InsertBlank", Conv::Same, Operating},
        {"Configuration/Miles", "Configuration/Miles", Conv::Same, Operating},
        {"Configuration/MonitorOFF", "Configuration/MonitorOFF", Conv::Same, Operating},
        {"Configuration/MonitorLastUsed", "Configuration/MonitorLastUsed", Conv::Same, Operating},
        {"Configuration/countryName", "Configuration/DXCCEntity", Conv::Same, Operating},
        {"Configuration/ClearCallGrid", "Configuration/clear_DXcall", Conv::ClearDx, Operating},
        {"Configuration/ClearCallGridExit", "Configuration/NBM/ClearDxOnExit", Conv::Same, Operating},
        {"Configuration/showDistance", "Configuration/showDistance", Conv::Same, Operating},          // contest 3.0
        {"Configuration/showAzimuth", "Configuration/showAzimuth", Conv::Same, Operating},            // contest 3.0
        {"Configuration/AlignDistanceAzimuth", "Configuration/AlignDistanceAzimuth", Conv::Same, Operating},
        {"Configuration/highlightDXCall", "Configuration/highlight_DXcall", Conv::Same, Operating},   // contest 3.0
        {"Configuration/highlightDXGrid", "Configuration/highlight_DXgrid", Conv::Same, Operating},   // contest 3.0
        {"Common/CallsignToClipboard", "Configuration/NBM/CallToClipboard", Conv::Same, Operating},
        {"Common/SaveWav", "Common/SaveAll", Conv::SaveWav, Operating, 0, 2},
        {"Common/RemoveAudioFiles", "Common/RemoveAudioFiles", Conv::Same, Operating},               // contest 3.0
        {"Common/BandButtons", "Common/BandButtons", Conv::Same, Operating},                         // contest 3.0
        {"Common/BandHopping", "Common/BandHopping", Conv::Same, Operating},
        {"Common/UploadSpots", "Common/UploadSpots", Conv::Same, Operating},
        {"Common/NoOwnCallWSPR", "Common/NoOwnCall", Conv::Same, Operating},
        {"MainWindow/ShowMenus", "MainWindow/ShowMenus", Conv::Same, Operating},
        // IC8TEM-Claude (17/12, voce 465): liste Wanted di JTDX -> elenco Ricercati (C7, menu Strumenti)
        {"MainWindow/WantedCallCommaList", "NBM/Wanted+", Conv::Wanted, Operating},
        {"MainWindow/WantedPrefixCommaList", "NBM/Wanted+", Conv::Wanted, Operating},
        {"MainWindow/WantedGridCommaList", "NBM/Wanted+", Conv::Wanted, Operating},
        {"MainWindow/WantedCountryCommaList", "NBM/Wanted+", Conv::WantedCountry, Operating},   // voce 465, domanda 2
        {"Common/ClearWCallAtLog", "NBM/WantedClearAtLog", Conv::Same, Operating},
        // IC8TEM-Claude (17/12, voce 465, IC8TEM: funzioni nuove «Nascondi le mie TX» e «Prefisso e stato»):
        // HideTxMessages = «Hide partially transmitted messages» di JTDX; countryPrefix accanto al nome (in JTDX al
        // posto del nome); stateName = stato USA dal locatore, gia' in NBMODES (Map Grid locator to U.S. State)
        {"Configuration/HideTxMessages", "NBM/HidePartialTx", Conv::Same, Operating},
        {"Configuration/countryPrefix", "NBM/PrefixBesideCountry", Conv::Same, Operating},
        {"Configuration/stateName", "Configuration/MapGridEntity", Conv::Same, Operating},
        // IC8TEM-Claude (17/12, voce 465): avvisi sonori della scheda Alerts di JTDX rc9 = scheda «Avvisi sonori» di
        // NBMODES (chiavi alert_* di WSJT-X, stesso significato, «OB» = sulla banda). Il prefisso nuovo (Px) non c'e'.
        {"Configuration/AlertOnMyCall", "Configuration/alert_MyCall", Conv::Alert, Operating},
        {"Configuration/AlertOnDXCall", "Configuration/alert_DXcall", Conv::Alert, Operating},
        {"Configuration/AlertOnNewDXCC", "Configuration/alert_DXCC", Conv::Alert, Operating},
        {"Configuration/AlertOnNewDXCCOB", "Configuration/alert_DXCCOB", Conv::Alert, Operating},
        {"Configuration/AlertOnNewGrid", "Configuration/alert_Grid", Conv::Alert, Operating},
        {"Configuration/AlertOnNewGridOB", "Configuration/alert_GridOB", Conv::Alert, Operating},
        {"Configuration/AlertOnNewCQZ", "Configuration/alert_CQZ", Conv::Alert, Operating},
        {"Configuration/AlertOnNewCQZOB", "Configuration/alert_CQZOB", Conv::Alert, Operating},
        {"Configuration/AlertOnNewITUZ", "Configuration/alert_ITUZ", Conv::Alert, Operating},
        {"Configuration/AlertOnNewITUZOB", "Configuration/alert_ITUZOB", Conv::Alert, Operating},
        {"WSPR Band Hopping/GrayLineDuration", "WSPR Band Hopping/GrayLineDuration", Conv::Same, Operating, 1, 120},
        // cambio banda automatico FT8/FT4: stesse chiavi e stessi tipi in NBMODES (le fasi del WSPR no: sono
        // maschere di bit legate all'elenco delle bande di ciascun programma)
        {"Common/bh_160m", "Common/bh_160m", Conv::Same, Operating}, {"Common/bh_80m", "Common/bh_80m", Conv::Same, Operating},
        {"Common/bh_60m", "Common/bh_60m", Conv::Same, Operating}, {"Common/bh_40m", "Common/bh_40m", Conv::Same, Operating},
        {"Common/bh_30m", "Common/bh_30m", Conv::Same, Operating}, {"Common/bh_20m", "Common/bh_20m", Conv::Same, Operating},
        {"Common/bh_17m", "Common/bh_17m", Conv::Same, Operating}, {"Common/bh_15m", "Common/bh_15m", Conv::Same, Operating},
        {"Common/bh_12m", "Common/bh_12m", Conv::Same, Operating}, {"Common/bh_10m", "Common/bh_10m", Conv::Same, Operating},
        {"Common/bh_6m", "Common/bh_6m", Conv::Same, Operating}, {"Common/bh_4m", "Common/bh_4m", Conv::Same, Operating},
        {"Common/bh_2m", "Common/bh_2m", Conv::Same, Operating}, {"Common/bh_70cm", "Common/bh_70cm", Conv::Same, Operating},
        {"Common/bh_80mFT4", "Common/bh_80mFT4", Conv::Same, Operating}, {"Common/bh_40mFT4", "Common/bh_40mFT4", Conv::Same, Operating},
        {"Common/bh_30mFT4", "Common/bh_30mFT4", Conv::Same, Operating}, {"Common/bh_20mFT4", "Common/bh_20mFT4", Conv::Same, Operating},
        {"Common/bh_17mFT4", "Common/bh_17mFT4", Conv::Same, Operating}, {"Common/bh_15mFT4", "Common/bh_15mFT4", Conv::Same, Operating},
        {"Common/bh_12mFT4", "Common/bh_12mFT4", Conv::Same, Operating}, {"Common/bh_10mFT4", "Common/bh_10mFT4", Conv::Same, Operating},
        {"Common/bh_QRG1", "Common/bh_QRG1", Conv::Same, Operating}, {"Common/bh_QRG2", "Common/bh_QRG2", Conv::Same, Operating},
        {"Common/bh_QRG3", "Common/bh_QRG3", Conv::Same, Operating}, {"Common/bh_QRG4", "Common/bh_QRG4", Conv::Same, Operating},
        {"Common/bh_QRG5", "Common/bh_QRG5", Conv::Same, Operating}, {"Common/bh_QRG6", "Common/bh_QRG6", Conv::Same, Operating},
        {"Common/bh_QRG7", "Common/bh_QRG7", Conv::Same, Operating}, {"Common/bh_QRG8", "Common/bh_QRG8", Conv::Same, Operating},
        {"Common/QRG1", "Common/QRG1", Conv::Same, Operating, 1, 99999999}, {"Common/QRG2", "Common/QRG2", Conv::Same, Operating, 1, 99999999},
        {"Common/QRG3", "Common/QRG3", Conv::Same, Operating, 1, 99999999}, {"Common/QRG4", "Common/QRG4", Conv::Same, Operating, 1, 99999999},
        {"Common/QRG5", "Common/QRG5", Conv::Same, Operating, 1, 99999999}, {"Common/QRG6", "Common/QRG6", Conv::Same, Operating, 1, 99999999},
        {"Common/QRG7", "Common/QRG7", Conv::Same, Operating, 1, 99999999}, {"Common/QRG8", "Common/QRG8", Conv::Same, Operating, 1, 99999999},
        // ---- filtri
        // IC8TEM-Claude (11/12, voci 251-252): impostazioni di JTDX 2.2.160 che ora hanno un equivalente
        {"Configuration/HideMsgsWith2ndCallAsHash", "NBM/HideHashCall", Conv::Same, Filters},
        {"Configuration/HideMsgsWithUnknownDXCC", "NBM/HideUnknownDxcc", Conv::Same, Filters},
        {"Configuration/ShowCQRRR73MsgsOnly", "NBM/OnlyCqEnds", Conv::Same, Filters},
        {"Configuration/SeqHaltTxReplyOther", "NBM/HoldWhenDxBusy", Conv::Same, Station},
        {"Configuration/StrictDirectionalCQ", "NBM/StrictDirectedCq", Conv::Same, Station},
        {"Configuration/TCI_Audio_buffering", "NBM/TciTxBufferMs", Conv::Same, Radio, 0, 500},   // voce 254
        {"Common/UseRigRXbwInfo", "NBM/UseRigRxBw", Conv::Same, Decoder},                       // voce 253
        // IC8TEM-Claude (17/12, voce 465): filtri di JTDX che in NBMODES c'erano gia' (menu Vista e finestra Filtri,
        // 4/12 e voce 37) ma non si importavano
        {"Configuration/HideFreeMsgs", "NBM/HideFreeText", Conv::Same, Filters},
        {"Common/HideFTContestMessages", "NBM/HideContest", Conv::Same, Filters},
        {"Common/HideTelemetryMessages", "NBM/HideTelemetry", Conv::Same, Filters},
        {"Configuration/HideMsgsWithOwnContinent", "NBM/Filter/HideMyContinent", Conv::FilterOn, Filters},
        // IC8TEM-Claude (17/12, voce 465, IC8TEM alla domanda 3: «Nascondere, come JTDX»): i filtri per nominativo e
        // per paese di JTDX nascondono le righe; in NBMODES elenco ignorati (nominativi esatti, anche /P) e DXCC no
        {"Configuration/EnableCallsignFilter", "", Conv::Switch, Filters},
        {"Configuration/CallsignFilterList", "NBM/IgnoreList+", Conv::IgnoreCalls, Filters},
        {"Configuration/EnableCountryFilter", "", Conv::Switch, Filters},
        {"Configuration/CountryFilterList", "NBM/Filter/DxccNo+", Conv::DxccNo, Filters},
        {"Configuration/hideAfrica", "Common/HideAF", Conv::Same, Filters},
        {"Configuration/hideAntarctica", "Common/HideAN", Conv::Same, Filters},
        {"Configuration/hideAsia", "Common/HideAS", Conv::Same, Filters},
        {"Configuration/hideEurope", "Common/HideEU", Conv::Same, Filters},
        {"Configuration/hideNAmerica", "Common/HideNA", Conv::Same, Filters},
        {"Configuration/hideOceania", "Common/HideOC", Conv::Same, Filters},
        {"Configuration/hideSAmerica", "Common/HideSA", Conv::Same, Filters},
        // ---- log e rete
        {"Configuration/toRTTY", "Configuration/toRTTY", Conv::Same, Logging},
        {"Configuration/dBtoComments", "Configuration/dBtoComments", Conv::Same, Logging},
        {"Configuration/distanceToComments", "Configuration/NBM/DistanceToComments", Conv::Same, Logging},
        {"Configuration/LotWDaysSinceLastUpload", "Configuration/LotWDaysSinceLastUpload", Conv::Same, Logging, 0, 9999},
        {"Configuration/EQSLUser", "Configuration/EQSLUser", Conv::Same, Logging},
        {"Configuration/EQSLNick", "Configuration/EQSLNick", Conv::Same, Logging},
        {"Configuration/EQSLSend", "Configuration/EQSLSend", Conv::Same, Logging},
        {"Configuration/AcceptUDPRequests", "Configuration/AcceptUDPRequests", Conv::Same, Logging},
        {"Configuration/udpWindowToFront", "Configuration/udpWindowToFront", Conv::Same, Logging},
        {"Configuration/udpWindowRestore", "Configuration/udpWindowRestore", Conv::Same, Logging},
        {"Configuration/WriteDecodedALLTXT", "Common/disableWritingOfAllTxt", Conv::Invert, Logging},
        {"LogQSO/SaveTxPower", "LogQSO/SaveTxPower", Conv::Same, Logging},                            // contest 3.0
        {"LogQSO/TxPower", "LogQSO/TxPower", Conv::Same, Logging},                                    // contest 3.0
        {"LogQSO/SaveComments", "LogQSO/SaveComments", Conv::Same, Logging},
        // ---- radio (oltre a modello, porte e PTT, che restano nel percorso interattivo)
        {"Configuration/CATForceDTR", "Configuration/CATForceDTR", Conv::Same, Radio},
        {"Configuration/DTR", "Configuration/DTR", Conv::Same, Radio},
        {"Configuration/CATForceRTS", "Configuration/CATForceRTS", Conv::Same, Radio},
        {"Configuration/RTS", "Configuration/RTS", Conv::Same, Radio},
        {"Configuration/TXAudioSource", "Configuration/TXAudioSource", Conv::Same, Radio},
        {"Configuration/DataMode", "Configuration/DataMode", Conv::Same, Radio},
        {"Configuration/TCIAudio", "Configuration/TCIAudio", Conv::TciAudio, Radio},   // voce 428
        {"Configuration/CheckSWR", "Configuration/CheckSWR", Conv::Same, Radio},
        // IC8TEM-Claude (18/12, voce 491, IC8TEM: i pezzi «per dopo la 1.11.0» si fanno ora): accensione all'avvio e
        // spegnimento alla chiusura via CAT (voce 413), stesse chiavi di JTDX in [Configuration]
        {"Configuration/RigPower", "Configuration/RigPower", Conv::Same, Radio},
        {"Configuration/RigPower_off", "Configuration/RigPower_off", Conv::Same, Radio},
        {"Configuration/JTDX_contest/CheckSWR", "Configuration/CheckSWR", Conv::Same, Radio},           // contest 3.0
        {"Configuration/CalibrationIntercept", "Configuration/CalibrationIntercept", Conv::Same, Radio},
        {"Configuration/CalibrationSlopePPM", "Configuration/CalibrationSlopePPM", Conv::Same, Radio},
        {"Configuration/pwrBandTxMemory", "Configuration/pwrBandTxMemory", Conv::Same, Radio},
        {"Configuration/pwrBandTuneMemory", "Configuration/pwrBandTuneMemory", Conv::Same, Radio},
        {"Common/pwrBandTxMemory", "Common/pwrBandTxMemory", Conv::Same, Radio},
        {"Common/pwrBandTuneMemory", "Common/pwrBandTuneMemory", Conv::Same, Radio},
        {"Common/DialFreq", "Common/DialFreq", Conv::Same, Radio},
      };
      return t;
    }

    // chiavi lette nel percorso interattivo (stazione, radio, notifiche): non sono "senza equivalente"
    inline QStringList interactiveKeys ()
    {
      return {"MyCall", "MyGrid", "Region", "SoundInName", "AudioInputChannel", "SoundOutName", "AudioOutputChannel",
              "Rig", "CATSerialPort", "CATNetworkPort", "CATUSBPort", "CATTCIPort", "CATSerialRate", "CATDataBits",
              "CATStopBits", "CATHandshake", "PTTMethod", "PTTport", "SplitMode", "Polling", "UDPServer", "UDPServerPort",
              "PSKReporter", "PromptToLog", "AutoQSOLogging"};
    }

    // chiavi che di proposito non si importano: posizione delle finestre, percorsi di JTDX, password,
    // valori del momento, piano delle frequenze, macro con segnaposto diversi
    inline bool neverImported (QString const& key)
    {
      static QSet<QString> const exact {
        "Configuration/EQSLPasswd", "Configuration/SaveDir", "MainWindow/MRUdir", "MainWindow/DXcall",
        "MainWindow/DXgrid", "MainWindow/CQdirection", "MainWindow/FreeText", "Common/GUItab",
        "WideGraph/PlotWidth", "Configuration/FrequenciesForModes", "Configuration/Macros", "Common/Language",
        "Configuration/UseDarkStyle", "Common/Historyminutes", "MainWindow/vertSplitter"};
      if (exact.contains (key)) return true;
      auto const name = key.section ('/', -1);
      return name.startsWith (QLatin1String ("geometry")) || name == QLatin1String ("state")
        || key.startsWith (QLatin1String ("ShowQSOs/")) || key.startsWith (QLatin1String ("QSYMessageCreator/geometry"));
    }

    struct Change
    {
      QString jtdxKey;
      QString jtdxText;     // valore in JTDX, come testo
      QVariantMap nbm;      // chiavi NBMODES -> valore nuovo (una conversione puo' toccarne piu' d'una)
      Group group;
    };

    struct Result
    {
      QList<Change> changes;
      QStringList skipped;       // "chiave: motivo" (fuori intervallo, modo sconosciuto...)
      QStringList unavailable;   // chiavi JTDX senza equivalente in NBMODES
      QStringList never;         // di proposito non importate
    };

    inline bool isTrue (QVariant const& v)
    {
      auto const s = v.toString ().trimmed ().toLower ();
      return s == QLatin1String ("true") || s == QLatin1String ("1");
    }

    inline QStringList knownModes ()
    {
      return {"FT8", "FT4", "JT65", "JT9", "WSPR", "Q65", "MSK144", "FST4", "FST4W", "JT4", "Echo"};
    }

    // jtdx: i valori delle chiavi della tabella lette dal file di JTDX ("Sezione/Chiave" -> valore di QSettings);
    // allKeys: tutte le chiavi del file (anche quelle non lette), per l'elenco di quelle senza equivalente;
    // current: i valori attuali di NBMODES per le chiavi di destinazione (per NDepth)
    // ctyTable (voce 465): il cty.dat letto, per i paesi Wanted e il filtro paesi; nullptr = quelle voci si scartano
    inline Result convert (QVariantMap const& jtdx, QStringList const& allKeys, QVariantMap const& current = {},
                           cty::Table const* ctyTable = nullptr)
    {
      Result r;
      QSet<QString> used;
      // voce 465: le tre liste Wanted finiscono nella stessa chiave «NBM/Wanted+»: solo le voci nuove, che al riavvio
      // si aggiungono all'elenco Ricercati di quel momento (importPending::apply); l'elenco di adesso evita i doppioni
      QStringList const wantedNow = current.value (QStringLiteral ("NBM/Wanted")).toStringList ();
      QStringList wanted = wantedNow;
      // revisione 465: i Filtri e gli Avvisi hanno un interruttore generale; acceso a vuoto riaccenderebbe filtri o
      // avvisi che l'operatore aveva preparato e poi spento. Si accende solo se non c'e' altro di impostato.
      auto anySet = [&current] (QStringList const& keys) {
          for (auto const& k : keys)
            {
              auto const v = current.value (k);
              if (v.userType () == QMetaType::QStringList ? !v.toStringList ().isEmpty ()
                  : (!v.toString ().trimmed ().isEmpty () && v.toString () != QLatin1String ("false")
                     && v.toString () != QLatin1String ("0")))
                return true;
            }
          return false;
        };
      bool const filterOn = isTrue (current.value (QStringLiteral ("NBM/Filter/On")));
      bool const otherFilters = anySet (otherFilterKeys ());
      bool const alertsOn = isTrue (current.value (QStringLiteral ("Configuration/alert_Enabled")));
      bool const otherAlerts = anySet (otherAlertKeys ());
      auto const& t = table ();
      for (auto const& m : t)
        {
          QString const key = QLatin1String (m.jtdx);
          if (!jtdx.contains (key)) continue;
          used.insert (key);
          if (key == QLatin1String ("Common/NFT8Cycles") && jtdx.contains (QStringLiteral ("Common/NFT8Passes")))
            {
              r.never << key;   // resto di una versione vecchia di JTDX: vale NFT8Passes (voce 461)
              continue;
            }
          auto const v = jtdx.value (key);
          Change c;
          c.jtdxKey = key;
          c.jtdxText = v.toString ();
          c.group = m.group;
          QString const to = QLatin1String (m.nbm);
          bool ok {true};
          auto inRange = [&] (int n) {return m.max < m.min || (n >= m.min && n <= m.max);};
          auto number = [&] (int * n) {*n = v.toString ().trimmed ().toInt (&ok); return ok;};
          int n {0};
          switch (m.conv)
            {
            case Conv::Same:
              if (m.max >= m.min)
                {
                  if (!number (&n) || !inRange (n)) {r.skipped << key + ": " + v.toString (); continue;}
                  c.nbm[to] = n;
                }
              else c.nbm[to] = v;
              break;
            case Conv::Invert:
              c.nbm[to] = !isTrue (v);
              break;
            case Conv::Plus1:
              if (!number (&n) || !inRange (n + 1)) {r.skipped << key + ": " + v.toString (); continue;}
              c.nbm[to] = n + 1;
              break;
            case Conv::MsToS:
              if (!number (&n) || !inRange (n)) {r.skipped << key + ": " + v.toString (); continue;}
              c.nbm[to] = n / 1000.0;
              break;
            case Conv::DepthLow3:
              {
                if (!number (&n) || !inRange (n)) {r.skipped << key + ": " + v.toString (); continue;}
                int const old = current.value (to, 3).toInt ();
                c.nbm[to] = (old & ~7) | n;
                break;
              }
            case Conv::Mode:
              {
                auto const mode = v.toString ().trimmed ();
                if (!knownModes ().contains (mode)) {r.skipped << key + ": " + mode; continue;}
                c.nbm[to] = mode;
                break;
              }
            case Conv::SaveWav:
              if (!number (&n) || !inRange (n)) {r.skipped << key + ": " + v.toString (); continue;}
              c.nbm["Common/SaveNone"] = n == 0;
              c.nbm["Common/SaveDecoded"] = n == 1;
              c.nbm["Common/SaveAll"] = n == 2;
              break;
            case Conv::ClearDx:
              c.nbm["Configuration/clear_DXcall"] = isTrue (v);
              c.nbm["Configuration/clear_DXgrid"] = isTrue (v);
              break;
            case Conv::TuneTimer:
              if (!number (&n) || !inRange (n)) {r.skipped << key + ": " + v.toString (); continue;}
              c.nbm["Configuration/TuneWatchdog"] = n > 0;
              if (n > 0) c.nbm["Configuration/TuneWatchdogTime"] = n;
              break;
            case Conv::TciAudio:
              // IC8TEM-Claude (16/12, voce 428, IZ0JNY): prima arrivava solo TCIAudio e il TCIAudioTX gia' nel .ini
              // restava com'era: audio RX da TCI ma audio TX sulla scheda audio, e in TX la radio non modulava.
              c.nbm["Configuration/TCIAudio"] = isTrue (v);
              c.nbm["Configuration/TCIAudioTX"] = isTrue (v);
              break;
            case Conv::FilterOn:
              // IC8TEM-Claude (17/12, voce 465): in JTDX la casella agisce subito; in NBMODES «nascondi il mio
              // continente» sta nella finestra Filtri e vale solo coi Filtri accesi. Spenta: i Filtri non si toccano.
              c.nbm[to] = isTrue (v);
              if (isTrue (v) && !filterOn)
                {
                  if (otherFilters) r.skipped << key + ": " + QStringLiteral ("Filtri spenti con altri filtri impostati, accendili a mano");
                  else c.nbm["NBM/Filter/On"] = true;
                }
              break;
            case Conv::Alert:
              // in JTDX ogni avviso vale da solo; in NBMODES gli avvisi suonano solo con «Avvisi accesi»
              c.nbm[to] = isTrue (v);
              if (isTrue (v) && !alertsOn)
                {
                  if (otherAlerts) r.skipped << key + ": " + QStringLiteral ("Avvisi spenti con altri avvisi impostati, accendili a mano");
                  else c.nbm["Configuration/alert_Enabled"] = true;
                }
              break;
            case Conv::Switch:
              continue;   // lo legge la lista (IgnoreCalls, DxccNo)
            case Conv::IgnoreCalls:
            case Conv::DxccNo:
              {
                bool const calls = m.conv == Conv::IgnoreCalls;
                if (v.userType () == QMetaType::QStringList) c.jtdxText = v.toStringList ().join (',');
                auto const sw = calls ? QStringLiteral ("Configuration/EnableCallsignFilter")
                                      : QStringLiteral ("Configuration/EnableCountryFilter");
                QStringList nowList = calls ? current.value (QStringLiteral ("NBM/IgnoreList")).toStringList ()
                  : current.value (QStringLiteral ("NBM/Filter/DxccNo")).toString ().split (QRegularExpression {"[,;\\s]+"}, Qt::SkipEmptyParts);
                for (auto& e : nowList) e = e.trimmed ().toUpper ();
                QStringList dropped;
                auto const next = calls ? wantedEntries (v, 'C', nowList, &dropped)
                                        : countryEntries (v, ctyTable, false, nowList, &dropped);
                if (next.size () == nowList.size () && dropped.isEmpty ()) continue;   // lista vuota o gia' tutta li'
                if (!isTrue (jtdx.value (sw)))
                  {
                    // in JTDX la lista c'e' ma il filtro e' spento: in NBMODES nasconderebbe subito, quindi non si copia
                    r.skipped << key + ": " + QStringLiteral ("filtro spento in JTDX, %1 voci non copiate")
                                                .arg (next.size () - nowList.size () + dropped.size ());
                    continue;
                  }
                for (auto const& d : dropped) r.skipped << key + ": " + d;
                if (next.size () == nowList.size ()) continue;
                c.nbm[to] = QVariant {next.mid (nowList.size ())};
                // Filtri › Nascondi › elenco ignorati. Revisione 465: se l'elenco ignorati aveva gia' dei nominativi
                // (magari solo per «Ignora» in sequenza) accenderlo li nasconderebbe tutti: lo si lascia all'operatore
                if (calls && !isTrue (current.value (QStringLiteral ("Common/HideIgnored"))))
                  {
                    if (nowList.isEmpty ()) c.nbm["Common/HideIgnored"] = true;
                    else r.skipped << key + ": " + QStringLiteral ("elenco ignorati gia' in uso (%1): accendi a mano «Nascondi › elenco ignorati»")
                                                     .arg (nowList.size ());
                  }
                else if (!calls && !filterOn)   // voce 461: mai per il filtro nominativi (Nascondi gia' acceso)
                  {
                    // come «nascondi il mio continente»: DXCC no vale solo coi Filtri accesi
                    if (otherFilters) r.skipped << key + ": " + QStringLiteral ("Filtri spenti con altri filtri impostati, accendili a mano");
                    else c.nbm["NBM/Filter/On"] = true;
                  }
                break;
              }
            case Conv::WantedCountry:
              {
                QStringList dropped;
                auto const next = countryEntries (v, ctyTable, true, wanted, &dropped);
                if (v.userType () == QMetaType::QStringList) c.jtdxText = v.toStringList ().join (',');
                for (auto const& d : dropped) r.skipped << key + ": " + d;
                if (next.size () == wanted.size ()) continue;
                wanted = next;
                c.nbm[to] = QVariant {wanted.mid (wantedNow.size ())};
                break;
              }
            case Conv::Wanted:
              {
                char const kind = key.endsWith (QLatin1String ("PrefixCommaList")) ? 'P'
                  : key.endsWith (QLatin1String ("GridCommaList")) ? 'G' : 'C';
                QStringList dropped;
                auto const next = wantedEntries (v, kind, wanted, &dropped);
                if (v.userType () == QMetaType::QStringList) c.jtdxText = v.toStringList ().join (',');
                for (auto const& d : dropped) r.skipped << key + ": " + d;
                if (next.size () == wanted.size ()) continue;   // lista vuota o gia' tutta nell'elenco
                wanted = next;
                // solo le voci nuove; l'ultima delle tre le porta tutte (le chiavi si sovrascrivono in ordine)
                c.nbm[to] = QVariant {wanted.mid (wantedNow.size ())};
                break;
              }
            }
          r.changes << c;
        }
      QSet<QString> interactive;
      for (auto const& k : interactiveKeys ()) interactive.insert ("Configuration/" + k);
      for (auto const& k : jtdxNotify::iniKeys ()) interactive.insert ("Configuration/" + k);   // scheda Notifications
      for (auto const& k : allKeys)
        {
          if (used.contains (k) || interactive.contains (k)) continue;
          if (neverImported (k)) r.never << k;
          else r.unavailable << k;
        }
      r.unavailable.sort ();
      r.never.sort ();
      return r;
    }

    // tutte le chiavi da leggere dal file di JTDX, nella forma dell'ini ("Sezione" + "Chiave\\Sotto")
    inline QStringList sourceKeys ()
    {
      QStringList k;
      for (auto const& m : table ()) k << QLatin1String (m.jtdx);
      return k;
    }
  }
}

#endif
