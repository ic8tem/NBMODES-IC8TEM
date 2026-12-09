// NBMODES-IC8TEM - copia della configurazione di MSHV per «MSHV in parallelo» (GPLv3)
// IC8TEM-Claude (8/12, osservazione O9 di IC8TEM: «se riesci pure ad intercettare un mshv installato sul pc, puoi
// studiare il modo per farlo partire sotto la voce "Prove e confronti" -> mshv in parallelo»). Parte pura di
// nbm::MshvCompanion, provata da test_nbm_settings_keep_keys:
//  - mshvSafeSettings: settings/ms_settings della copia, con porte CAT/PTT a None, radio None, uscita audio None e senza la riga
//    del server di rete della radio (net_rig_srv_port); ogni altra riga passa tale e quale;
//  - mshvSkippedSettingsFiles: i file di settings/ che non si copiano (rete: spot, UDP/TCP, PSKReporter; misuratore
//    di potenza/ROS collegato alla radio; LoTW): senza di loro MSHV parte con i suoi valori iniziali, tutti spenti;
//  - mshvParseAllLine: una riga di AllTxtMonthly/ALL_AAAA_MM.TXT di MSHV
//    («13|RX 7074 FT8|220900|-16|0.2|495|CQ IC8TEM JN70|0|0.7|2195») -> periodo hhmmss e messaggio.
#ifndef NBM_MSHV_CONFIG_HPP
#define NBM_MSHV_CONFIG_HPP

#include <QHash>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

namespace nbm
{
  inline QStringList mshvSafeSettings (QStringList const& lines)
  {
    static QStringList const drop {QStringLiteral ("com_port_name"), QStringLiteral ("com_port_name2"),
        QStringLiteral ("default_rig_name"), QStringLiteral ("net_rig_srv_port"), QStringLiteral ("default_out_dev")};
    QStringList out;
    bool written = false;
    auto writeOverrides = [&] {
      out << QStringLiteral ("com_port_name=None") << QStringLiteral ("com_port_name2=None")
          << QStringLiteral ("default_rig_name=None") << QStringLiteral ("default_out_dev=None");
      written = true;
    };
    for (auto const& l : lines)
      {
        auto const key = l.section ('=', 0, 0).trimmed ();
        if (!l.startsWith ('[') && l.contains ('=') && drop.contains (key)) continue;
        out << l;
        if (!written && l.trimmed () == QStringLiteral ("[ms_settings]")) writeOverrides ();
      }
    if (!written)
      {
        out.prepend (QStringLiteral ("default_out_dev=None"));
        out.prepend (QStringLiteral ("default_rig_name=None"));
        out.prepend (QStringLiteral ("com_port_name2=None"));
        out.prepend (QStringLiteral ("com_port_name=None"));
        out.prepend (QStringLiteral ("[ms_settings]"));
      }
    return out;
  }

  // IC8TEM-Claude (9/12, voce 84): controllo fatto sulla copia appena scritta, prima di avviarla. Se una riga potrebbe
  // ancora portare MSHV alla radio (porta COM, radio, server di rete) o all'uscita audio, la copia non si avvia.
  inline bool mshvSettingsAreSafe (QStringList const& lines, QString * why = nullptr)
  {
    QHash<QString, QString> v;
    int count = 0;
    for (auto const& l : lines)
      {
        if (l.startsWith ('[') || !l.contains ('=')) continue;
        auto const key = l.section ('=', 0, 0).trimmed ();
        if (v.contains (key) && (key.startsWith (QStringLiteral ("com_port_name")) || key.startsWith (QStringLiteral ("default_"))))
          ++count;                                // una chiave doppia: MSHV potrebbe leggere l'altra
        v.insert (key, l.section ('=', 1).trimmed ());
      }
    auto fail = [why] (QString const& w) {if (why) *why = w; return false;};
    if (count) return fail (QStringLiteral ("duplicate keys"));
    for (auto const& key : {QStringLiteral ("com_port_name"), QStringLiteral ("com_port_name2"), QStringLiteral ("default_rig_name"),
                            QStringLiteral ("default_out_dev")})
      if (v.value (key) != QStringLiteral ("None")) return fail (key + QStringLiteral ("=") + v.value (key));
    if (v.contains (QStringLiteral ("net_rig_srv_port"))) return fail (QStringLiteral ("net_rig_srv_port"));
    return true;
  }

  inline QStringList mshvSkippedSettingsFiles ()
  {
    return {QStringLiteral ("ms_stinfonet"), QStringLiteral ("ms_pwrswr"), QStringLiteral ("ms_lotw")};
  }

  // cartelle grandi o personali dell'installazione che la copia non porta con se'
  inline QStringList mshvSkippedDirs ()
  {
    return {QStringLiteral ("AllTxtMonthly"), QStringLiteral ("RxWavs"), QStringLiteral ("Screenshots"),
            QStringLiteral ("log"), QStringLiteral ("ExportLog")};
  }

  inline bool mshvParseAllLine (QString const& line, QString * period, QString * message)
  {
    auto const f = line.split ('|');
    if (f.size () < 7) return false;
    if (!f.value (1).trimmed ().startsWith (QStringLiteral ("RX"))) return false;   // le righe Tx non contano
    static QRegularExpression const hhmmss {QStringLiteral ("^\\d{6}$")};
    auto const p = f.value (2).trimmed ();
    if (!hhmmss.match (p).hasMatch ()) return false;
    auto const m = f.value (6).simplified ().toUpper ();
    if (m.isEmpty ()) return false;
    if (period) *period = p;
    if (message) *message = m;
    return true;
  }
}

#endif
