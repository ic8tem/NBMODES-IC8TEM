// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voci 220-234, IC8TEM: «ti indico da 220 a 225, poi da 229 a 234»): impostazioni portate da
// MSHV (LZ2HV, MSHV-IC8TEM 2.76.7). Qui solo le regole pure, provate da test_nbm_mshv_settings; l'interfaccia sta in
// widgets/mainwindow_mshvset.cpp, nel display MS (NbmPingDisplay) e nel motore MSHV (NbmMshvEngine).
// Studio: NBMODES-build/memoria/studio-impostazioni-mshv.md
#ifndef NBM_MSHV_SETTINGS_HPP
#define NBM_MSHV_SETTINGS_HPP

#include <QDate>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <algorithm>
#include <cstdlib>

namespace nbm
{
  namespace mshvset
  {
    // ---- voce 220: «S Limit» per modo (signdb_all di MSHV), passato al decoder con SetDfSdb ----
    // Limiti e valori di serie di HvTxW::SetMode di MSHV: JTMS/FSK -3..+10 (serie +1), ISCAT «Sync» -30..+10 (serie +1),
    // JT6M -30..+10. In MSHV JT6M parte da -10, ma NBMODES porta il rumore JT6M a un livello fisso (voce 148,
    // NbmJt6mLevel.hpp) e il banco della 148 ha scelto +1 su quella scala: si tiene +1. FSK441/FSK315 hanno gia' la loro
    // «Soglia» (voce 110, NBM/Fsk441SogliaDb, -2..+6): qui non si toccano.
    struct SLimitSpec
    {
      bool valid {false};
      QString family;        // chiave delle impostazioni: JTMS, ISCAT (A e B insieme), JT6M
      bool sync {false};     // ISCAT: in MSHV si chiama «Sync»
      int min {0}, max {0}, def {1};
    };

    inline SLimitSpec sLimitSpec (QString const& mode)
    {
      auto const m = mode.toUpper ();
      if (m == QLatin1String ("JTMS")) return {true, QStringLiteral ("JTMS"), false, -3, 10, 1};
      if (m == QLatin1String ("ISCAT") || m == QLatin1String ("ISCAT-A") || m == QLatin1String ("ISCAT-B"))
        return {true, QStringLiteral ("ISCAT"), true, -30, 10, 1};
      if (m == QLatin1String ("JT6M")) return {true, QStringLiteral ("JT6M"), false, -30, 10, 1};
      return {};
    }

    inline QString sLimitKey (QString const& mode)
    {
      auto const s = sLimitSpec (mode);
      return s.valid ? QStringLiteral ("NBM/MsSLimit/") + s.family : QString {};
    }

    inline int clampSLimit (QString const& mode, int db)
    {
      auto const s = sLimitSpec (mode);
      return s.valid ? std::max (s.min, std::min (s.max, db)) : db;
    }


    // ---- voce MSHV 233: JT65, numero massimo di decodifiche (def_max65_cand di MSHV: 1, 4, 8, 16, 32) ----
    // 1 e' «Single decode» di WSJT-X (bit 32 di nexp_decode, gia' esistente). 4..32 vanno nei bit 16-18 di nexp_decode,
    // liberi in JT65 (FST4 usa 8-15, AGCc 24, prova SuperFox 25): codice 1..4 -> 4, 8, 16, 32; 0 = nessun limite.
    // Il decoder (lib/jt65_decode.f90) smette dopo nmax decodifiche, come «single_decode» dopo la prima.
    inline int jt65CapCode (int maxDecodes)
    {
      switch (maxDecodes)
        {
        case 4: return 1;
        case 8: return 2;
        case 16: return 3;
        case 32: return 4;
        default: return 0;
        }
    }
    inline int jt65CapBits (int maxDecodes) {return jt65CapCode (maxDecodes) << 16;}
    inline int jt65CapFromBits (int nexp) {int const c = (nexp >> 16) & 7; return c >= 1 && c <= 4 ? 2 << c : 0;}

    // ---- voce 222: riga tratteggiata per i periodi senza decodifiche (def_nodec_lines di MSHV-IC8TEM v27) ----
    // Si decide un periodo dopo: le righe di MSHV arrivano dopo la fine del periodo, quindi il periodo P si giudica
    // quando finisce quello successivo. Niente riga per i periodi di TX e per quelli esclusi dalla ricezione.
    inline bool wantNoDecodeLine (QString const& utc, QStringList const& txUtcs, QStringList const& lineUtcs, bool rxOk)
    {
      return !utc.isEmpty () && rxOk && !txUtcs.contains (utc) && !lineUtcs.contains (utc);
    }
    inline QString noDecodeText (QString const& utc, QString const& word)
    {
      auto const t = utc.size () >= 6 ? utc.left (2) + ':' + utc.mid (2, 2) + ':' + utc.mid (4, 2) : utc;
      return QStringLiteral ("------ %1  %2 ------").arg (t, word);
    }
    // elenco breve degli ultimi periodi (si tengono gli ultimi n)
    inline void remember (QStringList & l, QString const& utc, int n = 6)
    {
      if (utc.isEmpty () || (!l.isEmpty () && l.last () == utc)) return;
      l.removeAll (utc);
      l << utc;
      while (l.size () > n) l.removeFirst ();
    }

    // ---- voce 223: copia del log ogni giorno, si tengono le ultime 14 (MSHV-IC8TEM ic8tem.41) ----
    inline QString copyDirName (QDate const& d) {return d.toString (QStringLiteral ("yyyy-MM-dd"));}
    // cartelle da cancellare: solo quelle col nome di una data, le piu' vecchie oltre le "keep" piu' recenti
    inline QStringList copiesToDelete (QStringList names, int keep = 14)
    {
      static QRegularExpression const re {QStringLiteral ("^\\d{4}-\\d{2}-\\d{2}$")};
      QStringList dated;
      for (auto const& n : names)
        if (re.match (n).hasMatch () && QDate::fromString (n, QStringLiteral ("yyyy-MM-dd")).isValid ()) dated << n;
      std::sort (dated.begin (), dated.end ());   // aaaa-mm-gg: l'ordine alfabetico e' quello delle date
      QStringList out;
      for (int i = 0; i + keep < dated.size (); ++i) out << dated.at (i);
      return out;
    }

    // revisione: si copia solo se il file e' cambiato (stessa dimensione e stessa ora = gia' copiato: niente lavoro ogni
    // ora sui PC lenti) e mai un file sceso sotto meta' della copia di oggi (log troncato o rovinato: la copia buona resta)
    enum class CopyDecision {Copy, Same, Shrunk};
    inline CopyDecision copyDecision (qint64 srcSize, qint64 srcMtimeMs, bool dstExists, qint64 dstSize, qint64 dstMtimeMs)
    {
      if (!dstExists) return CopyDecision::Copy;
      if (srcSize == dstSize && std::abs (srcMtimeMs - dstMtimeMs) < 2000) return CopyDecision::Same;
      if (srcSize < dstSize / 2) return CopyDecision::Shrunk;
      return CopyDecision::Copy;
    }

    // ---- voce 223: Esporta/Importa impostazioni (File › Esporta le impostazioni in un file) ----
    // Le password e le chiavi dei servizi non escono mai dal PC: il file si puo' passare a un altro operatore.
    inline bool isSecretKey (QString const& key)
    {
      static QRegularExpression const re {QStringLiteral ("(passw(or)?d|(^|/)pass$|pwd|api.?key|token|otp.?seed|secret|credential|cookie|EQSLKeyAccount)"),
                                          QRegularExpression::CaseInsensitiveOption};
      return re.match (key).hasMatch ();
    }
    // chiavi che non si importano: lo stato di questa installazione (finestre, file recenti, blocchi d'istanza). Voce 650: anche
    // l'elenco dei profili leggeri, che e' uno solo per tutti: quello di un altro operatore lo cancellava
    inline bool isLocalStateKey (QString const& key)
    {
      static QRegularExpression const re {QStringLiteral ("(geometry|Geometry|/state$|State$|SplitterState|MRU|^NBM/ImportDone|^(Nbm)?MultiSettings"
                                                          "|^NBM/SubProfiles|^NBM/Held)")};
      return re.match (key).hasMatch ();
    }

    // revisione: chiavi di questo PC e di questo operatore che un file di un altro PC non deve cambiare: cartelle e file
    // (log ADIF, salvataggi), porte della radio e del PTT, schede audio, nominativo, locatore, indirizzo email
    inline bool isMachineKey (QString const& key)
    {
      static QRegularExpression const re {QStringLiteral ("((Dir|Path|File|Folder)$|SerialPort|PTTport|CATNetworkPort|CATUSBPort|"
                                                          "CATTCIPort|Sound(In|Out)Name|AudioDevice|(^|/)My(Call|Grid)$|Email)"),
                                          QRegularExpression::CaseInsensitiveOption};
      return re.match (key).hasMatch ();
    }

    // ---- voce 224: avvisi ALC e potenza (ms_pwrswr di MSHV-IC8TEM: alc_warn, po_warn) ----
    // ALC sopra il limite per almeno holdMs di TX: audio troppo alto (nei modi digitali l'ALC non deve lavorare).
    // Potenza misurata sotto meta' di quella attesa per almeno holdMs: antenna, amplificatore o cavo da controllare.
    // Un avviso per tipo per ogni TX; i valori a zero (non letti dalla radio) non contano.
    struct PowerWarn
    {
      enum Kind {None = 0, Alc = 1, LowPower = 2};
      qint64 alcSince {-1}, lowSince {-1};
      int told {0};   // avvisi gia' dati in questa TX (bit Kind)
      // ritorna l'avviso da dare adesso (al massimo uno per chiamata)
      Kind feed (bool ptt, unsigned alcPermille, unsigned powerMw, unsigned expectedMw, qint64 nowMs,
                 int alcLimitPct, bool lowPowerOn, qint64 holdMs = 3000)
      {
        if (!ptt)
          {
            alcSince = lowSince = -1;
            told = 0;
            return None;
          }
        if (alcLimitPct > 0 && alcPermille > unsigned (alcLimitPct) * 10u)
          {
            if (alcSince < 0) alcSince = nowMs;
            if (!(told & Alc) && nowMs - alcSince >= holdMs) {told |= Alc; return Alc;}
          }
        else alcSince = -1;
        if (lowPowerOn && expectedMw > 0 && powerMw > 0 && powerMw < expectedMw / 2)
          {
            if (lowSince < 0) lowSince = nowMs;
            if (!(told & LowPower) && nowMs - lowSince >= holdMs) {told |= LowPower; return LowPower;}
          }
        else lowSince = -1;
        return None;
      }
    };

    // ---- voce 225: niente 73 dopo l'RR73 del DX (def_confirm73 di MSHV spento): solo FT8, FT4, FT2, Q65 ----
    inline bool skip73Mode (QString const& mode)
    {
      return mode == QLatin1String ("FT8") || mode == QLatin1String ("FT4") || mode == QLatin1String ("FT2")
        || mode == QLatin1String ("Q65");
    }
  }
}

#endif
