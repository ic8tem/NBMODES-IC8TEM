// NBMODES-IC8TEM - MSHV in parallelo per i confronti (GPLv3)
// IC8TEM-Claude (8/12, osservazione O9): parti pure, provate da test_nbm_settings_keep_keys.
//  - mshvSafeSettings: la copia di settings/ms_settings senza CAT ne' PTT (radio «None», porte seriali «None»)
//    e senza uscita audio (MSHV non trova il nome e non usa la scheda della radio scelta dall'utente);
//  - mshvSafeNet: la copia di settings/ms_stinfonet senza PSKReporter, cluster telnet, UDP/TCP verso altri
//    programmi, Club Log, QRZ, eQSL e password: se manca la chiave MSHV lascia la casella spenta (radionetw.cpp);
//  - mshvAllTxtLine: una riga di AllTxtMonthly/ALL_aaaa_mm.TXT («gg|RX freq MODO|ora|...|messaggio|...»).
// Ogni altra riga resta com'e' (anche le chiavi che NBMODES non conosce).
#ifndef NBM_MSHV_CONFIG_HPP
#define NBM_MSHV_CONFIG_HPP

#include <QRegularExpression>
#include <QString>
#include <QStringList>

namespace nbm
{
  inline QStringList mshvSafeSettings (QStringList const& lines)
  {
    QStringList out;
    bool ptt = false;
    for (auto const& l : lines)
      {
        auto const key = l.section ('=', 0, 0).trimmed ();
        if (key == QLatin1String ("default_rig_name")) {out << QStringLiteral ("default_rig_name=None"); continue;}
        if (key == QLatin1String ("com_port_name")) {out << QStringLiteral ("com_port_name=None"); continue;}
        if (key == QLatin1String ("com_port_name2")) {out << QStringLiteral ("com_port_name2=None"); continue;}
        if (key == QLatin1String ("default_out_dev")) {out << QStringLiteral ("default_out_dev=NBMODES - nessuna uscita"); continue;}
        if (key == QLatin1String ("default_ptt_cat_type"))
          {
            // primo campo: 0 = PTT dalla porta seriale (che ora e' «None»); il secondo e' l'intervallo di lettura
            auto const parts = l.section ('=', 1).split ('#');
            out << QStringLiteral ("default_ptt_cat_type=0#") + parts.value (1, QStringLiteral ("1000"));
            ptt = true;
            continue;
          }
        out << l;
      }
    if (!out.contains (QStringLiteral ("default_rig_name=None"))) out << QStringLiteral ("default_rig_name=None");
    if (!out.contains (QStringLiteral ("com_port_name=None"))) out << QStringLiteral ("com_port_name=None");
    if (!out.contains (QStringLiteral ("com_port_name2=None"))) out << QStringLiteral ("com_port_name2=None");
    if (!ptt) out << QStringLiteral ("default_ptt_cat_type=0#1000");
    return out;
  }

  inline QStringList mshvSafeNet (QStringList const& lines)
  {
    static QStringList const drop {
      QStringLiteral ("psk_spot_val"), QStringLiteral ("psk_udp_tcp"), QStringLiteral ("dx_spot_telnet_val"),
      QStringLiteral ("udp_broad_log_all"), QStringLiteral ("tcp_broad_log_all"), QStringLiteral ("udp2_broad_all"),
      QStringLiteral ("tcps_club_log_all"), QStringLiteral ("tcps_qrz_log_all"), QStringLiteral ("tcp_eqsl_log_all"),
      QStringLiteral ("tcp_otp_all"), QStringLiteral ("tcp_pass"), QStringLiteral ("def_wr_status")};
    QStringList out;
    for (auto const& l : lines)
      if (!drop.contains (l.section ('=', 0, 0).trimmed ())) out << l;
    return out;
  }

  // «gg|RX freq MODO|ora|snr|dt|df|messaggio|...»: periodo (hhmmss), modo e messaggio; false per le altre righe
  // (TX, QSY, intestazioni del giorno)
  inline bool mshvAllTxtLine (QString const& line, QString * period, QString * mode, QString * message)
  {
    auto const f = line.split ('|');
    if (f.size () < 4 || !f[1].startsWith (QLatin1String ("RX "))) return false;
    static QRegularExpression const timeRe {QStringLiteral (R"(^\d{6})")};
    auto const t = timeRe.match (f[2].trimmed ());
    if (!t.hasMatch ()) return false;
    QString msg;
    for (int i = 3; i < f.size () && msg.isEmpty (); ++i)
      if (f[i].trimmed ().contains (' ')) msg = f[i].simplified ().toUpper ();
    if (msg.isEmpty ()) return false;
    if (period) *period = t.captured (0);
    if (mode) *mode = f[1].section (' ', -1);
    if (message) *message = msg;
    return true;
  }
}

#endif
