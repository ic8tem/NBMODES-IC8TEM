// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 310): testo di --view-cfg, vedi NbmViewCfg.hpp
#include "NbmViewCfg.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QLatin1Char>
#include <QSettings>

namespace nbm
{
  namespace viewcfg
  {
    namespace
    {
      QString tr (char const * text)
      {
        return QCoreApplication::translate ("NbmViewCfg", text);
      }

      // percorso con le barre di Windows e, se manca, la nota «non ancora creato»
      QString path (QString const& p, bool exists)
      {
        return QDir::toNativeSeparators (p) + (exists ? QString {} : QStringLiteral ("  ") + tr ("(not created yet)"));
      }

      QString path (QString const& p)
      {
        return path (p, QFileInfo::exists (p));
      }
    }

    QStringList lines (Inputs const& in)
    {
      QDir const data {in.dataDir};
      bool const iniExists = QFileInfo::exists (in.iniPath);

      // valori del .ini (configurazione in uso = radice del file, come in MultiSettings); solo lettura
      QString config {QStringLiteral ("Default")}, adif, saveDir {data.absoluteFilePath (QStringLiteral ("save"))};
      QString call, grid, rig, catSerial, catNetwork, catTci;
      bool firstRunDone = false;
      if (iniExists)
        {
          QSettings const st {in.iniPath, QSettings::IniFormat};   // nessun setValue: il file non si tocca
          config = st.value (QStringLiteral ("MultiSettings/CurrentName"), config).toString ();
          adif = st.value (QStringLiteral ("Configuration/AdifLogFile")).toString ().trimmed ();
          saveDir = st.value (QStringLiteral ("Configuration/SaveDir"), saveDir).toString ();
          call = st.value (QStringLiteral ("Configuration/MyCall")).toString ().trimmed ();
          grid = st.value (QStringLiteral ("Configuration/MyGrid")).toString ().trimmed ();
          rig = st.value (QStringLiteral ("Configuration/Rig")).toString ().trimmed ();
          catSerial = st.value (QStringLiteral ("Configuration/CATSerialPort")).toString ().trimmed ();
          catNetwork = st.value (QStringLiteral ("Configuration/CATNetworkPort")).toString ().trimmed ();
          // come Configuration::read_settings: TCI-client1 / TCI-client2 hanno la loro porta, altrimenti quella comune
          auto const tciCommon = st.value (QStringLiteral ("Configuration/CATTCIPort")).toString ();
          if (rig == QLatin1String ("TCI-client2") || rig == QLatin1String ("TCI Client RX2"))
            catTci = st.value (QStringLiteral ("Configuration/CATTCIPort2"), tciCommon).toString ().trimmed ();
          else
            catTci = st.value (QStringLiteral ("Configuration/CATTCIPort1"), tciCommon).toString ().trimmed ();
          firstRunDone = st.value (QStringLiteral ("NBM/FirstRunDone"), false).toBool ();
        }
      adif = adif.isEmpty () ? data.absoluteFilePath (QStringLiteral ("nbmodes_log.adi"))
                             : QDir::cleanPath (data.absoluteFilePath (adif));

      QStringList out {
          QStringLiteral ("%1 %2").arg (in.label, in.version),
          QString {},
          tr ("Instance: %1").arg (in.instance),
          tr ("Configuration in use: %1").arg (config)};
      if (!in.configAsked.isEmpty () && in.configAsked != config)
        out << tr ("Configuration asked with --config: %1 (not applied by --view-cfg)").arg (in.configAsked);

      // dove stanno le cose
      out << QString {}
          << tr ("Program folder: %1").arg (QDir::toNativeSeparators (in.programDir))
          << tr ("Settings file (.ini): %1").arg (path (in.iniPath, iniExists))
          << tr ("Data folder (ALL.TXT, cty.dat, database): %1").arg (path (data.absolutePath (), data.exists ()))
          << tr ("ADIF log: %1").arg (path (adif))
          << tr ("Verbose log: %1").arg (path (data.absoluteFilePath (QStringLiteral ("NBMODES-verbose.log"))))
          << tr ("Daily copies of the verbose log: %1").arg (path (data.absoluteFilePath (QStringLiteral ("verbose-archive"))))
          << tr ("Error reports (crashes): %1").arg (path (data.absoluteFilePath (QStringLiteral ("CrashReports"))))
          << tr ("CALL3.TXT: %1").arg (path (data.absoluteFilePath (QStringLiteral ("CALL3.TXT"))))
          << tr ("WAV save folder: %1").arg (path (saveDir))
          << tr ("Temporary folder (while running): %1").arg (QDir::toNativeSeparators (in.tempDir));
      // verbose-logs oggi non lo crea piu' nessuno (le copie vanno in verbose-archive): solo se c'e' da un'installazione
      // vecchia, altrimenti «non ancora creato» farebbe credere che arrivera' (revisione della voce 310)
      auto const older = data.absoluteFilePath (QStringLiteral ("verbose-logs"));
      if (QFileInfo {older}.isDir ())
        out.insert (out.indexOf (tr ("Error reports (crashes): %1").arg (path (data.absoluteFilePath (QStringLiteral ("CrashReports"))))),
                    tr ("Older copies of the verbose log: %1").arg (QDir::toNativeSeparators (older)));

      // stazione e radio (al posto del rotore di YA-ROT)
      out << QString {}
          << tr ("Callsign: %1").arg (call.isEmpty () ? tr ("not set") : call)
          << tr ("Locator: %1").arg (grid.isEmpty () ? tr ("not set") : grid);
      if (rig.isEmpty () || rig == QLatin1String ("None"))
        out << tr ("Radio (CAT): none, no CAT control");
      else
        {
          out << tr ("Radio (CAT): %1").arg (rig);
          if (rig.startsWith (QLatin1String ("TCI"), Qt::CaseInsensitive))   // come Configuration (is_tci)
            {
              if (!catTci.isEmpty ()) out << tr ("TCI address: %1").arg (catTci);
            }
          else
            {
              // la configurazione tiene tutte e due: si mostra cio' che c'e', senza indovinare quale usa la radio
              if (!catSerial.isEmpty ()) out << tr ("CAT serial port: %1").arg (catSerial);
              if (!catNetwork.isEmpty ()) out << tr ("CAT network address: %1").arg (catNetwork);
            }
        }
      out << tr ("First-run setup done: %1").arg (firstRunDone ? tr ("yes") : tr ("no"));
      out << tr ("Serial ports found: %1").arg (in.serialPorts.isEmpty () ? tr ("none")
                                                                         : in.serialPorts.join (QStringLiteral (", ")));
      if (!iniExists)
        out << QString {} << tr ("This instance has never been started: nothing has been created.");
      return out;
    }

    QString text (Inputs const& in)
    {
      return lines (in).join (QLatin1Char {'\n'});
    }
  }
}
