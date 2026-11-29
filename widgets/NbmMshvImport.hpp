// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (G4 popup 6): lettura delle impostazioni di MSHV-IC8TEM (file di testo
// settings/ms_settings e settings/ms_macros, righe chiave=valore) per l'importazione voce per voce.
// Solo lettura: i file di MSHV-IC8TEM non vengono mai modificati.
#ifndef NBM_MSHV_IMPORT_HPP
#define NBM_MSHV_IMPORT_HPP

#include <QDir>
#include <QFile>
#include <QMap>
#include <QString>
#include <QTextStream>

namespace nbm
{
  struct MshvSettings
  {
    QMap<QString, QString> values;   // ms_settings + ms_macros
    QString folder;

    static QString settingsFolder (QString const& folder)
    {
      QDir d {folder};
      if (QFile::exists (d.absoluteFilePath ("settings/ms_settings"))) return d.absoluteFilePath ("settings");
      if (QFile::exists (d.absoluteFilePath ("ms_settings"))) return d.absolutePath ();
      return {};
    }

    static void readFile (QString const& path, QMap<QString, QString> & out)
    {
      QFile f {path};
      if (!f.open (QIODevice::ReadOnly | QIODevice::Text)) return;
      QTextStream in {&f};
      while (!in.atEnd ())
        {
          auto const line = in.readLine ();
          auto const eq = line.indexOf ('=');
          if (eq <= 0 || line.startsWith ('[')) continue;
          auto const key = line.left (eq).trimmed ();
          if (!out.contains (key)) out.insert (key, line.mid (eq + 1).trimmed ());
        }
    }

    bool load (QString const& folder)
    {
      auto const s = settingsFolder (folder);
      if (s.isEmpty ()) return false;
      this->folder = folder;
      values.clear ();
      readFile (QDir {s}.absoluteFilePath ("ms_settings"), values);
      readFile (QDir {s}.absoluteFilePath ("ms_macros"), values);
      return !values.isEmpty ();
    }

    QString value (QString const& key) const {return values.value (key);}

    // com_port_ptt_rts_dtr: 0 = DTR, 1 = RTS, 2 = CAT, 3 = spento (VOX)
    QString ptt () const
    {
      auto const v = value ("com_port_ptt_rts_dtr");
      if (v == "0") return "DTR";
      if (v == "1") return "RTS";
      if (v == "2") return "CAT";
      if (v == "3") return "VOX";
      return {};
    }

    // def_dec_depth: per modo, "MSK144=2#...#FT8=3#..."; 1 = Fast, 2 = Normal, 3 = Deep
    QString depth (QString const& mode = "FT8") const
    {
      QString v;
      for (auto const& part : value ("def_dec_depth").split ('#'))
        if (part.section ('=', 0, 0).trimmed ().compare (mode, Qt::CaseInsensitive) == 0) v = part.section ('=', 1).trimmed ();
      if (v == "1") return "Fast";
      if (v == "2") return "Normal";
      if (v == "3") return "Deep";
      return {};
    }

    // offset_trsv_rig_parms: "160m=0|0#...#2m=1|116000000#..." -> bande con offset diverso da 0
    QMap<QString, QString> transverterOffsets () const
    {
      QMap<QString, QString> out;
      for (auto const& part : value ("offset_trsv_rig_parms").split ('#'))
        {
          auto const eq = part.indexOf ('=');
          if (eq <= 0) continue;
          auto const f = part.mid (eq + 1).section ('|', 1);
          if (!f.isEmpty () && f != "0") out.insert (part.left (eq), f);
        }
      return out;
    }
  };
}

#endif
