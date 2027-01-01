// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 123, IC8TEM: «anche MSHV completo»): tabella MSHV -> NBMODES di tutte le chiavi dei
// file di MSHV (settings/ms_settings, ms_macros, ms_stinfonet, ms_start, ms_pwrswr, ms_lotw) che hanno un
// equivalente in NBMODES, con la conversione del formato.
// Significato delle chiavi studiato su Save_Settings/Read_Settings di main_ms.cpp di MSHV (copia pubblica GPL,
// config_str_all.h e config_band_all.h per l'ordine dei modi e delle bande) e sui file di MSHV-IC8TEM.
// Le chiavi della stazione (nominativo, audio, radio, CAT, PTT, UDP, log) restano nel percorso interattivo di
// NbmSettingsImport.cpp (loadMshv): qui sono solo «interattive» e non vengono contate fra quelle senza equivalente.
// Le chiavi senza equivalente vengono elencate (voci 124-131: le funzioni mancanti).
// Chiavi di NBMODES nella forma di QSettings ("Common/NDepth", "TRPeriod_MSK144" nella sezione General).
#ifndef NBM_MSHV_FULL_IMPORT_HPP
#define NBM_MSHV_FULL_IMPORT_HPP

#include <QCoreApplication>
#include <QDate>
#include <QMap>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>

#include "NbmFtolStart.hpp"
#include "NbmMshvImport.hpp"

namespace nbm
{
  namespace mshvFull
  {
    // indice di mod_identifaer e delle liste per posizione (def_thr_lev): config_str_all.h di MSHV
    inline QStringList const& modeNames ()
    {
      static QStringList const m {"MSK144", "JTMS", "FSK441", "FSK315", "ISCAT-A", "ISCAT-B", "JT6M", "JT65A", "JT65B",
                                  "JT65C", "PI4", "FT8", "MSKMS", "FT4", "Q65A", "Q65B", "Q65C", "Q65D", "FT2"};
      return m;
    }

    // indice di default_band e ordine di default_out_lev_cor: config_band_all.h di MSHV
    inline QStringList const& bandNames ()
    {
      static QStringList const b {"135 kHz", "472 kHz", "501 kHz", "1.8 MHz", "3.5 MHz", "5 MHz", "7 MHz", "10 MHz",
                                  "14 MHz", "18 MHz", "21 MHz", "24 MHz", "27 MHz", "28 MHz", "40 MHz", "50 MHz", "60 MHz",
                                  "70 MHz", "144 MHz", "222 MHz", "432 MHz", "902 MHz", "1296 MHz", "2320 MHz", "3.4 GHz",
                                  "5.65 GHz", "10 GHz", "24 GHz", "47 GHz", "76 GHz", "120 GHz", "144 GHz", "248 GHz"};
      return b;
    }

    // "MSK144=2#JTMS=1#..." -> valore del modo (vuoto se manca)
    inline QString perMode (QString const& list, QString const& mode)
    {
      for (auto const& part : list.split ('#'))
        if (part.section ('=', 0, 0).trimmed ().compare (mode, Qt::CaseInsensitive) == 0) return part.section ('=', 1).trimmed ();
      return {};
    }

    // modo di MSHV -> modo di NBMODES (+ sottomodo); vuoto = NBMODES non ha questo modo
    struct ModeTarget
    {
      QString mode;
      QString subKey;   // chiave del sottomodo (SubMode_JT65, SubMode_Q65)
      int sub {-1};
      bool msPill {false};   // modo MS di MSHV: in NBMODES si sceglie con la pillola sopra MSK144
    };

    inline ModeTarget modeTarget (QString const& m)
    {
      if (m == "MSK144" || m == "FT8" || m == "FT4") return {m, {}, -1, false};
      if (m == "JTMS" || m == "FSK441" || m == "ISCAT-A" || m == "ISCAT-B" || m == "JT6M" || m == "MSKMS")
        return {"MSK144", {}, -1, true};
      if (m.startsWith ("JT65")) return {"JT65", "SubMode_JT65", m.at (4).unicode () - 'A', false};
      if (m.startsWith ("Q65")) return {"Q65", "SubMode_Q65", m.at (3).unicode () - 'A', false};
      return {};
    }

    enum Group {Station, Decoder, Waterfall, Operating, Logging, Uncertain, GroupCount};

    struct Change
    {
      QString mshvKey;
      QString mshvText;     // valore in MSHV, come testo
      QVariantMap nbm;      // chiavi NBMODES -> valore nuovo
      Group group;
    };

    struct Result
    {
      QList<Change> changes;
      QStringList skipped;       // "chiave: motivo" (fuori intervallo, modo che NBMODES non ha, F Tol MSK144...)
      QStringList unavailable;   // chiavi MSHV senza equivalente in NBMODES (funzioni mancanti)
      QStringList never;         // di proposito non importate
    };

    // chiavi lette nel percorso interattivo di loadMshv
    inline QStringList interactiveKeys ()
    {
      return {"macr_my_call", "macr_my_loc", "macr_reg", "default_device_alsa", "default_out_dev", "default_in_channel",
              "default_rig_name", "com_port_name", "com_port_baud", "com_port_ptt_rts_dtr", "prompt_log_qso",
              "direct_log_qso", "psk_spot_val", "udp_broad_server", "udp_broad_port", "net_rig_srv_port"};
    }

    // di proposito mai importate: posizioni e misure delle finestre, valori del momento, password e chiavi
    // dei servizi di log, indirizzi fissi di PSK Reporter, cartelle e stato interno di MSHV
    inline bool neverImported (QString const& key)
    {
      static QSet<QString> const exact {
        "default_w", "default_h", "his_call_tx", "my_qrg_tx", "tx_fi", "mon_call1", "mon_call2", "def_radec",
        "default_band", "tcp_pass", "tcps_club_log_all", "tcps_qrz_log_all", "tcp_eqsl_log_all", "udp_server",
        "udp_port", "def_df1500_Ft", "def_log_fict_reset", "flex_native_last_all", "ms_pwrswr/geom", "ms_pwrswr/visible", "def_dl_colw",
        "log_qsos_limit_gt9999_lt500001", "def_gbk_t", "st_info_all", "add_to_log_prop_all", "def_wr_status",
        "multi_answer_mod"};   // voce 933: la Multi Answer c'e', ma parte sempre spenta
      return exact.contains (key) || key.startsWith (QLatin1String ("def_desk_"));
    }

    inline bool on (QString const& s) {return s.trimmed () == QLatin1String ("1");}

    // i file di MSHV che si leggono, nell'ordine; ms_pwrswr ha nomi generici (host, port, com...): le sue chiavi
    // prendono il prefisso "ms_pwrswr/" per non confondersi con quelle degli altri file
    inline QStringList fileNames ()
    {
      return {"ms_settings", "ms_macros", "ms_stinfonet", "ms_mesages", "ms_start", "ms_lotw", "ms_pwrswr"};
    }

    inline void readAll (QStringList const& paths, QMap<QString, QString> & out)
    {
      for (auto const& p : paths)
        {
          QMap<QString, QString> one;
          MshvSettings::readFile (p, one);
          bool const prefix = p.endsWith (QLatin1String ("ms_pwrswr"));
          for (auto i = one.constBegin (); i != one.constEnd (); ++i)
            {
              auto const k = prefix ? QLatin1String ("ms_pwrswr/") + i.key () : i.key ();
              if (!out.contains (k)) out.insert (k, i.value ());
            }
        }
    }

    // values: tutte le righe chiave=valore dei file di MSHV; current: valori attuali di NBMODES (Common/NDepth)
    inline Result convert (QMap<QString, QString> const& values, QVariantMap const& current = {})
    {
      Result r;
      QSet<QString> used;
      auto has = [&] (char const * k) {return values.contains (QLatin1String (k));};
      auto val = [&] (char const * k) {return values.value (QLatin1String (k)).trimmed ();};
      auto add = [&] (char const * k, Group g, QVariantMap const& nbm, QString const& text = {}) {
          QString const key = QLatin1String (k);
          used.insert (key);
          if (nbm.isEmpty ()) return;
          r.changes << Change {key, text.isEmpty () ? values.value (key).trimmed () : text, nbm, g};
        };
      auto skip = [&] (char const * k, QString const& why) {
          used.insert (QLatin1String (k));
          r.skipped << QString {"%1: %2"}.arg (QLatin1String (k), why);
        };
      auto number = [] (QString const& s, int lo, int hi, int * n) {
          bool ok {false};
          *n = s.toInt (&ok);
          return ok && *n >= lo && *n <= hi;
        };

      // ---- modo in uso: decide quale voce delle liste per modo vale per le chiavi uniche di NBMODES
      QString mode;   // nome MSHV
      if (has ("mod_identifaer"))
        {
          int idx {-1};
          if (number (val ("mod_identifaer"), 0, modeNames ().size () - 1, &idx))
            {
              mode = modeNames ()[idx];
              auto const t = modeTarget (mode);
              // IC8TEM-Claude (22/12, voce 645): i motivi, qui e per F Tol, nella lingua del programma come quelli di JTDX
              if (t.mode.isEmpty ()) skip ("mod_identifaer", QCoreApplication::translate ("nbm::SettingsImportDialog", "%1 (NBMODES does not have this mode)").arg (mode));
              else
                {
                  QVariantMap m {{"Common/Mode", t.mode}};
                  if (!t.subKey.isEmpty ()) m[t.subKey] = t.sub;
                  add ("mod_identifaer", Decoder, m, t.msPill ? mode + " -> MSK144 (MS)" : mode);
                }
            }
          else skip ("mod_identifaer", val ("mod_identifaer"));
        }
      QString const depthMode = mode.isEmpty () ? QString {"FT8"} : mode;

      // ---- decodificatore
      if (has ("def_dec_depth"))
        {
          int n {0};
          auto const d = perMode (val ("def_dec_depth"), depthMode);
          if (number (d, 1, 3, &n))
            {
              int const old = current.value ("Common/NDepth", 3).toInt ();
              add ("def_dec_depth", Decoder, {{"Common/NDepth", (old & ~7) | n}}, depthMode + "=" + d);
            }
          else skip ("def_dec_depth", depthMode + "=" + d);
        }
      if (has ("auto_seq_all"))
        {
          auto const a = perMode (val ("auto_seq_all"), depthMode);
          if (!a.isEmpty ()) add ("auto_seq_all", Station, {{"Common/AutoSeq", on (a)}}, depthMode + "=" + a);
          else used.insert ("auto_seq_all");
        }
      if (has ("def_sh_op_all"))
        {
          QVariantMap m;
          QStringList t;
          for (auto const& p : {qMakePair (QString {"MSK144"}, QString {"ShMsgs_MSK144"}), qMakePair (QString {"Q65A"}, QString {"ShMsgs_Q65"}),
                                qMakePair (QString {"JT65A"}, QString {"ShMsgs_JT65"})})
            {
              auto const s = perMode (val ("def_sh_op_all"), p.first);
              if (s.isEmpty ()) continue;
              m[p.second] = on (s);
              t << p.first + "=" + s;
            }
          add ("def_sh_op_all", Decoder, m, t.join ('#'));
        }
      if (has ("default_period_time_all"))
        {
          QVariantMap m;
          QStringList t;
          int n {0};
          auto const msk = perMode (val ("default_period_time_all"), "MSK144");
          if (!msk.isEmpty ())
            {
              // MSHV ha un periodo solo per MSK144, NBMODES uno per 2 m, uno per 6/4 m e uno per le altre bande
              if (number (msk, 5, 30, &n))
                {
                  m["TRPeriod_MSK144"] = n;
                  m["TRPeriod_MSK144_2m"] = n;
                  m["TRPeriod_MSK144_6m"] = n;
                  t << "MSK144=" + msk;
                }
              else r.skipped << "default_period_time_all: MSK144=" + msk;
            }
          auto const q65 = perMode (val ("default_period_time_all"), "Q65A");
          if (!q65.isEmpty ())
            {
              if (number (q65, 15, 300, &n) && (n == 15 || n == 30 || n == 60 || n == 120 || n == 300))
                {
                  m["TRPeriod_Q65"] = n;
                  t << "Q65=" + q65;
                }
              else r.skipped << "default_period_time_all: Q65A=" + q65;
            }
          add ("default_period_time_all", Decoder, m, t.join ('#'));
        }
      if (has ("getdftol_all"))
        {
          // F Tol: per MSK144 NBMODES parte sempre dal massimo (500 Hz, voce 93): un valore piu' stretto non si importa
          QVariantMap m;
          QStringList t;
          auto const msk = perMode (val ("getdftol_all"), "MSK144");
          if (!msk.isEmpty () && msk.toInt () != kMsk144FtolMax)
            r.skipped << "getdftol_all: " + QCoreApplication::translate ("nbm::SettingsImportDialog", "%1 (NBMODES always starts MSK144 from %2 Hz)")
                                               .arg ("MSK144=" + msk).arg (kMsk144FtolMax);
          for (auto const& p : {qMakePair (QString {"FT8"}, QString {"Ftol_SF"}), qMakePair (QString {"JT65A"}, QString {"Ftol_JT65"}),
                                qMakePair (QString {"Q65A"}, QString {"Ftol_Q65"})})
            {
              auto const s = perMode (val ("getdftol_all"), p.first);
              if (s.isEmpty ()) continue;
              int n {0};
              if (number (s, 10, 1000, &n))
                {
                  m[p.second] = n;
                  t << p.first + "=" + s;
                }
              else r.skipped << "getdftol_all: " + p.first + "=" + s;
            }
          add ("getdftol_all", Decoder, m, t.join ('#'));
        }
      if (has ("def_ap_decode"))
        {
          QVariantMap m;
          QStringList t;
          auto const ft8 = perMode (val ("def_ap_decode"), "FT8");
          auto const jt65 = perMode (val ("def_ap_decode"), "JT65A");
          if (!ft8.isEmpty ()) {m["Common/FT8AP"] = on (ft8); t << "FT8=" + ft8;}
          if (!jt65.isEmpty ()) {m["Common/JT65AP"] = on (jt65); t << "JT65=" + jt65;}
          add ("def_ap_decode", Decoder, m, t.join ('#'));
        }
      if (has ("def_avg_decode")) used.insert ("def_avg_decode");   // vale solo per JT65 e Q65
      if (has ("def_avg_decode") && (depthMode.startsWith ("JT65") || depthMode.startsWith ("Q65")))
        {
          // media dei periodi: bit 16 di NDepth, solo se il modo in uso ne fa uso
          auto const a = perMode (val ("def_avg_decode"), depthMode);
          if (!a.isEmpty ()) add ("def_avg_decode", Decoder, {{"NDepthAvg", on (a)}}, depthMode + "=" + a);
        }
      if (has ("def_thr_lev"))
        {
          auto const f = val ("def_thr_lev").split ('#');
          int n {0};
          // posizione 11 = FT8 (vecchio formato: un numero solo)
          auto const s = f.size () > 11 ? f[11] : f.size () == 1 ? f[0] : QString {};
          if (number (s, 0, 12, &n)) add ("def_thr_lev", Decoder, {{"Common/FT8threads", n}}, "FT8=" + s);
          else skip ("def_thr_lev", "FT8=" + s);
        }
      if (has ("def_swl_op")) add ("def_swl_op", Decoder, {{"Common/SWL", on (val ("def_swl_op"))}});
      if (has ("def_auto_clr_avg_afdec"))
        add ("def_auto_clr_avg_afdec", Decoder, {{"Common/AutoClearAvg", on (val ("def_auto_clr_avg_afdec"))}, {"NDepthClearAvg", on (val ("def_auto_clr_avg_afdec"))}});
      if (has ("def_dec_aft_eme_delay")) add ("def_dec_aft_eme_delay", Decoder, {{"Configuration/Decode52", on (val ("def_dec_aft_eme_delay"))}});

      // ---- trasmissione e stazione
      if (has ("start_qso_from_tx2_or_tx1"))   // 1 = Skip Tx1 (in NBMODES: Tx1 spento)
        add ("start_qso_from_tx2_or_tx1", Station, {{"Common/tx1State", !on (val ("start_qso_from_tx2_or_tx1"))}});
      if (has ("tx_watchdog_parms"))
        {
          // "tipo#minuti#trasmissioni": 0 = spento, 1 = a tempo, 2 = a numero di trasmissioni (NBMODES: solo a tempo)
          auto const f = val ("tx_watchdog_parms").split ('#');
          int minutes {0};
          if (f.value (0) == "0") add ("tx_watchdog_parms", Station, {{"Configuration/TxWatchdog", 0}});
          else if (f.value (0) == "1" && number (f.value (1), 1, 99, &minutes))
            add ("tx_watchdog_parms", Station, {{"Configuration/TxWatchdog", minutes}});
          else
            {
              used.insert ("tx_watchdog_parms");
              r.unavailable << "tx_watchdog_parms = " + val ("tx_watchdog_parms");   // voce 645, revisione: era in inglese
            }
        }
      if (has ("vd_rx_tx_freq") || has ("static_tx_parms"))
        {
          QVariantMap m;
          int n {0};
          auto const rt = val ("vd_rx_tx_freq").split ('#');
          if (has ("vd_rx_tx_freq"))
            {
              if (number (rt.value (0), 0, 5000, &n)) m["Common/RxFreq"] = n;
              if (number (rt.value (1), 0, 5000, &n)) m["Common/TxFreq"] = n;
              if (m.isEmpty ()) skip ("vd_rx_tx_freq", val ("vd_rx_tx_freq"));
              else add ("vd_rx_tx_freq", Station, m);
            }
          if (has ("static_tx_parms"))
            {
              // "usa#Hz": frequenza Tx fissa (FT/Q65) = Tieni Tx
              auto const st = val ("static_tx_parms").split ('#');
              QVariantMap s {{"Common/HoldTxFreq", on (st.value (0))}};
              if (on (st.value (0)) && number (st.value (1), 200, 5000, &n)) s["Common/TxFreq"] = n;
              add ("static_tx_parms", Station, s);
            }
        }
      if (has ("def_2click_list_autu_on"))
        add ("def_2click_list_autu_on", Station, {{"Configuration/QuickCall", on (val ("def_2click_list_autu_on"))}});

      // ---- spettro e cascata
      if (has ("def_vdisp_start_freq"))
        {
          int n {0};
          if (number (val ("def_vdisp_start_freq"), 0, 5000, &n)) add ("def_vdisp_start_freq", Waterfall, {{"WideGraph/StartFreq", n}});
          else skip ("def_vdisp_start_freq", val ("def_vdisp_start_freq"));
        }

      // ---- finestra principale e uso
      if (has ("default_mon_startup"))
        add ("default_mon_startup", Operating, {{"Configuration/MonitorOFF", !on (val ("default_mon_startup"))}});
      if (has ("def_astro_data")) add ("def_astro_data", Operating, {{"MainWindow/AstroDisplayed", on (val ("def_astro_data"))}});
      if (has ("def_app_fonts"))
        {
          // "famiglia#punti#famiglia#punti": carattere del programma e delle liste di decodifica
          auto const f = val ("def_app_fonts").split ('#');
          QVariantMap m;
          int n {0};
          if (!f.value (0).trimmed ().isEmpty () && number (f.value (1), 6, 40, &n)) m["Configuration/Font"] = QString {"%1,%2"}.arg (f[0].trimmed ()).arg (n);
          if (!f.value (2).trimmed ().isEmpty () && number (f.value (3), 6, 40, &n)) m["Configuration/DecodedTextFont"] = QString {"%1,%2"}.arg (f[2].trimmed ()).arg (n);
          if (m.isEmpty ()) skip ("def_app_fonts", val ("def_app_fonts"));
          else add ("def_app_fonts", Operating, m);
        }

      // ---- log e rete
      if (has ("tcp_server") && !val ("tcp_server").isEmpty ())
        {
          // telnet del cluster di MSHV; il server DM4X ha in NBMODES un posto suo
          auto const host = val ("tcp_server");
          auto const port = val ("tcp_port");
          auto const addr = port.isEmpty () ? host : host + ":" + port;
          used.insert ("tcp_port");
          if (host.contains ("dm4x", Qt::CaseInsensitive))
            {
              QVariantMap m {{"NBM/Dm4x/Server", addr}};
              if (has ("dx_spot_telnet_val")) {m["NBM/Dm4x/On"] = on (val ("dx_spot_telnet_val")); used.insert ("dx_spot_telnet_val");}
              add ("tcp_server", Logging, m, addr);
            }
          else add ("tcp_server", Logging, {{"NBM/Cluster/Server", addr}}, addr);
        }
      if (has ("ms_pwrswr/swr_lim"))
        {
          bool ok {false};
          double const swr = val ("ms_pwrswr/swr_lim").toDouble (&ok);
          if (ok && swr >= 1.1 && swr <= 10.) add ("ms_pwrswr/swr_lim", Logging, {{"NBM/SwrLimit", int (swr * 100 + .5)}});
          else skip ("ms_pwrswr/swr_lim", val ("ms_pwrswr/swr_lim"));
        }
      if (has ("lotw_min_date"))
        {
          auto const d = QDate::fromString (val ("lotw_min_date"), Qt::ISODate);
          if (d.isValid ()) add ("lotw_min_date", Logging, {{"NBM/LotwSince", d}, {"NBM/LotwSinceOn", true}, {"NBM/LotwUntilOn", false}});
          else skip ("lotw_min_date", val ("lotw_min_date"));
        }
      if (has ("lotw_show_dot")) add ("lotw_show_dot", Logging, {{"NBM/LotwMark", on (val ("lotw_show_dot"))}});

      // ---- significato non verificato nel codice di MSHV: gruppo a parte, mai spuntato di serie
      if (has ("def_msk_nb_zap"))   // MSHV-IC8TEM: "nb#zap" per MSK144
        {
          auto const f = val ("def_msk_nb_zap").split ('#');
          add ("def_msk_nb_zap", Uncertain, {{"NBM/MsNb", on (f.value (0))}, {"NBM/MsZap", on (f.value (1))}});
          used.insert ("defaut_zap");
        }
      else if (has ("defaut_zap")) add ("defaut_zap", Uncertain, {{"NBM/MsZap", on (val ("defaut_zap"))}});
      // voce 933: multi_answer_mod non si importa piu', la Multi Answer parte sempre spenta
      if (has ("def_1_dec_sig_q65")) add ("def_1_dec_sig_q65", Uncertain, {{"Configuration/SingleDecode", on (val ("def_1_dec_sig_q65"))}});
      if (has ("def_dist_unit")) add ("def_dist_unit", Uncertain, {{"Configuration/Miles", on (val ("def_dist_unit"))}});
      if (has ("udp2_broad_all"))
        {
          // "indirizzo#porta#acceso": secondo invio UDP del log (N1MM Logger+)
          auto const f = val ("udp2_broad_all").split ('#');
          int n {0};
          QVariantMap m {{"Configuration/BroadcastToN1MM", on (f.value (2))}};
          if (!f.value (0).trimmed ().isEmpty ()) m["Configuration/N1MMServer"] = f[0].trimmed ();
          if (number (f.value (1), 1, 65535, &n)) m["Configuration/N1MMServerPort"] = n;
          add ("udp2_broad_all", Uncertain, m);
        }

      // le due chiavi finte NDepthAvg / NDepthClearAvg diventano bit di Common/NDepth, insieme alla profondita'
      // (tutte nel gruppo Decoder: si spuntano o si tolgono insieme)
      int ndepth = current.value ("Common/NDepth", 3).toInt ();
      for (auto const& c : r.changes)
        if (c.nbm.contains ("Common/NDepth")) ndepth = c.nbm.value ("Common/NDepth").toInt ();
      for (auto& c : r.changes)
        {
          for (auto const& fake : {qMakePair (QString {"NDepthAvg"}, 16), qMakePair (QString {"NDepthClearAvg"}, 128)})
            if (c.nbm.contains (fake.first))
              {
                ndepth = c.nbm.take (fake.first).toBool () ? (ndepth | fake.second) : (ndepth & ~fake.second);
                c.nbm["Common/NDepth"] = ndepth;
              }
        }
      for (auto& c : r.changes) if (c.nbm.contains ("Common/NDepth")) c.nbm["Common/NDepth"] = ndepth;

      QSet<QString> interactive;
      for (auto const& k : interactiveKeys ()) interactive.insert (k);
      for (auto i = values.constBegin (); i != values.constEnd (); ++i)
        {
          auto const& k = i.key ();
          if (used.contains (k) || interactive.contains (k)) continue;
          if (neverImported (k)) r.never << k;
          else r.unavailable << k;
        }
      r.unavailable.sort ();
      r.never.sort ();
      return r;
    }
  }
}

#endif
