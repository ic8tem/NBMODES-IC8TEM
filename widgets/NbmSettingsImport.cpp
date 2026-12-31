// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (4/12, import impostazioni): importazione delle impostazioni da WSJT-X, JTDX e MSHV.
// Vedi NbmSettingsImport.hpp per le regole (sola lettura, copie di sicurezza, niente in silenzio).
#include "NbmSettingsImport.hpp"
#include "NbmJtdxNotifyImport.hpp"
#include "NbmJtdxFullImport.hpp"
#include "NbmImportPending.hpp"
#include "NbmTheme.hpp"

#include <QAudioDeviceInfo>
#include <QBrush>
#include <QColor>
#include <QComboBox>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QMetaEnum>
#include <QPushButton>
#include <QRegularExpression>
#include <QScreen>
#include <QSerialPortInfo>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QTreeWidget>
#include <QTableWidget>
#include <QVBoxLayout>

#include "Configuration.hpp"
#include "Logger.hpp"
#include "qt_helpers.hpp"
#include "NbmCtyPrefix.hpp"
#include "Transceiver/TransceiverFactory.hpp"
#include "models/IARURegions.hpp"
#include "Audio/AudioDevice.hpp"
#include "NbmMshvImport.hpp"
#include "NbmMshvFullImport.hpp"
#include "NbmImportSpectrumStart.hpp"
#include "NbmWsjtxProfiles.hpp"
#include "MultiSettings.hpp"

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace
{
  using nbm::SettingsImportSource;
  // IC8TEM-Claude (4/12, L2a): niente piu' alias «TR::tr»: lupdate non lo risolveva e metteva i testi
  // in un contesto vuoto; con nbm::SettingsImportDialog::tr scritto per intero entrano in ogni .ts

  // chiavi di [Configuration] che si leggono da WSJT-X / JTDX: tutte le altre righe non passano
  QStringList const kWsjtKeys {
    "MyCall", "MyGrid", "Region", "SoundInName", "AudioInputChannel", "SoundOutName", "AudioOutputChannel",
    "Rig", "CATSerialPort", "CATNetworkPort", "CATUSBPort", "CATTCIPort", "CATSerialRate", "CATDataBits",
    "CATStopBits", "CATHandshake", "PTTMethod", "PTTport", "SplitMode", "Polling", "UDPServer", "UDPServerPort",
    "PSKReporter", "PromptToLog", "AutoLog", "AutoQSOLogging", "ContestingOnly"};

  // ---------------------------------------------------------------- dove cercare (da YA-GT)
  QStringList defaultConfigBases ()
  {
    QStringList out;
    auto const g = QStandardPaths::writableLocation (QStandardPaths::GenericConfigLocation);   // %LOCALAPPDATA%
    if (!g.isEmpty ()) out << g;
    out << QDir::homePath () + "/.config";
    return out;
  }

  // solo dischi fissi e pronti: niente unita' di rete o rimovibili (sui PC vecchi bloccano)
  bool fixedReadyDrive (QString const& root)
  {
#ifdef Q_OS_WIN
    auto const native = QDir::toNativeSeparators (root);
    if (GetDriveTypeW (reinterpret_cast<wchar_t const *> (native.utf16 ())) != DRIVE_FIXED) return false;
#endif
    QStorageInfo const si {root};
    return si.isValid () && si.isReady ();
  }

  QStringList defaultInstallRoots ()
  {
    QStringList out;
    for (auto const v : {"ProgramFiles", "ProgramFiles(x86)", "ProgramW6432"})
      {
        auto const p = qEnvironmentVariable (v);
        if (!p.isEmpty ()) out << QDir::fromNativeSeparators (p);
      }
#ifdef Q_OS_WIN
    for (auto const& d : QDir::drives ())
      if (fixedReadyDrive (d.absoluteFilePath ())) out << d.absoluteFilePath ();
#else
    out << "/opt" << "/usr/share";
#endif
    auto const home = QDir::homePath ();
    out << home;
#ifndef Q_OS_MACOS
    // IC8TEM-Claude (22/12, voce 604, avvio sul Mac): non sul Mac. Da macOS 10.15 la prima lettura di Scrivania e di Download
    // aspetta la risposta a una domanda di sistema per cartella, e qui siamo nel thread della finestra: al primo avvio NBMODES
    // restava fermo, con la domanda magari sotto la schermata iniziale. MSHV per Mac non c'e'; la cartella si sceglie a mano
    out << home + "/Desktop" << home + "/Downloads";
#endif
    return out;
  }

  void addUnique (QList<SettingsImportSource> & out, QSet<QString> & seen, SettingsImportSource const& s)
  {
    auto const k = QDir::cleanPath (QFileInfo {s.path}.absoluteFilePath ()).toLower ();
    if (seen.contains (k)) return;
    seen.insert (k);
    out << s;
  }

  // "WSJT-X - ForEW1" (cartella o nome del file) -> "WSJT-X (ForEW1)"
  QString wsjtLabel (QString const& app, QFileInfo const& fi)
  {
    for (auto const& n : {fi.completeBaseName (), fi.dir ().dirName ()})
      {
        auto const i = n.indexOf (" - ");
        if (i > 0 && n.startsWith (app, Qt::CaseInsensitive)) return QString {"%1 (%2)"}.arg (app, n.mid (i + 3).trimmed ());
      }
    return app;
  }

  void wsjtLike (QString const& app, QStringList const& bases, QList<SettingsImportSource> & out, QSet<QString> & seen)
  {
    QStringList const pattern {app + "*.ini"};
    auto add = [&] (QDir const& d) {
        if (!d.exists ()) return;
        for (auto const& fi : d.entryInfoList (pattern, QDir::Files | QDir::Readable, QDir::Name))
          {
            if (fi.fileName ().contains ("NBMODES", Qt::CaseInsensitive)) continue;
            addUnique (out, seen, {app, wsjtLabel (app, fi), fi.absoluteFilePath (), false});
          }
      };
    for (auto const& b : bases)
      {
        QDir const base {b};
        if (!base.exists ()) continue;
        add (QDir {base.filePath (app)});
        // copie avviate con --rig-name (anche da N1MM); cartelle senza .ini vengono saltate da sole
        for (auto const& d : base.entryInfoList ({app + " - *"}, QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
          add (QDir {d.absoluteFilePath ()});
        add (base);
      }
  }

  void mshvDirs (QStringList const& roots, QList<SettingsImportSource> & out, QSet<QString> & seen)
  {
    auto check = [&] (QFileInfo const& d) {
        if (nbm::MshvSettings::settingsFolder (d.absoluteFilePath ()).isEmpty ()) return;
        addUnique (out, seen, {"MSHV", QString {"MSHV (%1)"}.arg (d.fileName ()), d.absoluteFilePath (), true});
      };
    for (auto const& r : roots)
      {
        QDir const root {r};
        if (r.isEmpty () || !root.exists ()) continue;
        for (auto const& d : root.entryInfoList ({"MSHV*"}, QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
          {
            check (d);
            for (auto const& sub : QDir {d.absoluteFilePath ()}.entryInfoList (QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
              if (sub.fileName ().compare ("settings", Qt::CaseInsensitive) != 0) check (sub);
          }
      }
  }

  // ---------------------------------------------------------------- lettura
  QString safeName (QString s)
  {
    s.replace (QRegularExpression {"[^A-Za-z0-9_.-]+"}, "_");
    return s;
  }

  // IC8TEM-Claude (4/12, import impostazioni): impronta breve del percorso completo della sorgente,
  // nel nome della copia: due file con la stessa etichetta e lo stesso nome (es. un altro WSJT-X.ini
  // scelto a mano, due cartelle MSHV_2.76 in posti diversi) non finiscono mai sulla stessa copia
  QString pathTag (QString const& path)
  {
    auto p = QDir::cleanPath (QFileInfo {path}.absoluteFilePath ());
#ifdef Q_OS_WIN
    p = p.toLower ();
#endif
    return QString::fromLatin1 (QCryptographicHash::hash (p.toUtf8 (), QCryptographicHash::Sha1).toHex ().left (8));
  }

  // copia del file sorgente: QFile::copy lo apre solo in lettura
  QString copyInto (QString const& src, QString const& dest, QString * err)
  {
    if (QFile::exists (dest)) return dest;   // gia' copiato in questa sessione
    if (!QDir {}.mkpath (QFileInfo {dest}.absolutePath ()) || !QFile::copy (src, dest))
      {
        *err = nbm::SettingsImportDialog::tr ("Could not copy %1 to %2").arg (QDir::toNativeSeparators (src), QDir::toNativeSeparators (dest));
        return {};
      }
    return dest;
  }

  struct IniScan
  {
    QString parsePath;
    bool frequencyList {false};
    int otherConfigurations {0};
  };

  IniScan filterIni (QString const& iniCopy, QStringList const& keys, QString * err)
  {
    IniScan r;
    QFile in {iniCopy};
    if (!in.open (QIODevice::ReadOnly))
      {
        if (err) *err = nbm::SettingsImportDialog::tr ("Could not read %1").arg (QDir::toNativeSeparators (iniCopy));
        return r;
      }
    QSet<QByteArray> wanted;
    for (auto const& k : keys) wanted.insert (k.toLatin1 ());
    QSet<QByteArray> others;
    QByteArray outText {"[Configuration]\n"};
    QByteArray section;
    while (!in.atEnd ())
      {
        auto const t = in.readLine ().trimmed ();
        if (t.startsWith ('['))
          {
            section = t;
            continue;
          }
        auto const eq = t.indexOf ('=');
        if (eq <= 0) continue;
        auto const key = t.left (eq).trimmed ();
        if (section == "[Configuration]")
          {
            if (wanted.contains (key)) outText += t + '\n';
            if (key == "FrequenciesForRegionModes_v2" || key == "FrequenciesForModes") r.frequencyList = true;
          }
        else if (section == "[MultiSettings]")
          {
            // "<nome>\Configuration\Chiave": altre configurazioni di WSJT-X, non lette
            auto const i = key.indexOf ("\\Configuration\\");
            if (i > 0) others.insert (key.left (i));
          }
      }
    r.otherConfigurations = others.size ();
    QFile out {iniCopy + ".parse.ini"};
    if (!out.open (QIODevice::WriteOnly | QIODevice::Truncate) || out.write (outText) != outText.size ())
      {
        if (err) *err = nbm::SettingsImportDialog::tr ("Could not write %1").arg (QDir::toNativeSeparators (out.fileName ()));
        return r;
      }
    r.parsePath = out.fileName ();
    return r;
  }

  template<typename E>
  bool enumFrom (QVariant const& v, int * out)
  {
    if (!v.isValid () || v.isNull ()) return false;
    if (v.userType () == qMetaTypeId<E> ())
      {
        *out = static_cast<int> (v.value<E> ());
        return true;
      }
    auto const me = QMetaEnum::fromType<E> ();
    auto const s = v.toString ().trimmed ();
    bool ok {false};
    int const r = me.keyToValue (s.toLatin1 ().constData (), &ok);
    if (ok)
      {
        *out = r;
        return true;
      }
    int const n = s.toInt (&ok);
    if (ok && me.valueToKey (n))
      {
        *out = n;
        return true;
      }
    return false;
  }

  QString dataBitsText (int v)
  {
    return v == TransceiverFactory::seven_data_bits ? QString {"7"} : v == TransceiverFactory::eight_data_bits ? QString {"8"} : nbm::SettingsImportDialog::tr ("default");
  }
  QString stopBitsText (int v)
  {
    return v == TransceiverFactory::one_stop_bit ? QString {"1"} : v == TransceiverFactory::two_stop_bits ? QString {"2"} : nbm::SettingsImportDialog::tr ("default");
  }
  QString handshakeText (int v)
  {
    return v == TransceiverFactory::handshake_none ? nbm::SettingsImportDialog::tr ("None") : v == TransceiverFactory::handshake_XonXoff ? QString {"XON/XOFF"}
      : v == TransceiverFactory::handshake_hardware ? nbm::SettingsImportDialog::tr ("Hardware") : nbm::SettingsImportDialog::tr ("default");
  }
  QString splitText (int v)
  {
    return v == TransceiverFactory::split_mode_rig ? nbm::SettingsImportDialog::tr ("Rig") : v == TransceiverFactory::split_mode_emulate ? nbm::SettingsImportDialog::tr ("Fake It") : nbm::SettingsImportDialog::tr ("None");
  }
  QString pttText (int v)
  {
    return QString {QMetaEnum::fromType<TransceiverFactory::PTTMethod> ().valueToKey (v)}.remove ("PTT_method_");
  }
  QString regionText (int v)
  {
    return v == IARURegions::ALL ? nbm::SettingsImportDialog::tr ("All") : nbm::SettingsImportDialog::tr ("Region %1").arg (v);
  }
  QString onOff (bool b) {return b ? nbm::SettingsImportDialog::tr ("on") : nbm::SettingsImportDialog::tr ("off");}

  bool serialPresent (QList<QSerialPortInfo> const& ports, QString const& port)
  {
    for (auto const& p : ports)
      if (p.portName ().compare (port, Qt::CaseInsensitive) == 0 || p.systemLocation () == port) return true;
    return false;
  }

  bool audioPresent (QAudio::Mode mode, QString const& name)
  {
    for (auto const& d : QAudioDeviceInfo::availableDevices (mode)) if (d.deviceName () == name) return true;
    return false;
  }

  struct Item
  {
    QString label, oldText, newText, note;
    QString prefillKey;
    QVariant prefillValue;
    QVariantMap extraPrefill;   // altre chiavi che vanno insieme a prefillKey (es. contesting_only con autolog)
    QString catPortType;        // solo per "CAT port": tipo di porta del rig della sorgente
    QString nbmKey;          // chiavi NBM/... di NBMODES, scritte direttamente
    QVariant nbmValue;
    QVariantMap pending;     // IC8TEM-Claude (10/12, voce 122): chiavi NBMODES applicate al prossimo avvio
    QString detail;          // elenco completo, nel fumetto della riga
    QString advice;          // voce 645, revisione: che cosa deve accendere l'operatore; si legge anche col gruppo gia' uguale
    bool importable {true};
    bool safe {false};
    int keys {1};            // IC8TEM-Claude (17/12, voce 465): chiavi del file di origine portate dalla riga (registro)
    bool same () const {return importable && oldText == newText;}
  };

  struct Loaded
  {
    QString program, label, file, copy, error;
    QList<Item> items;
    int sourceKeys {0};      // IC8TEM-Claude (17/12, voce 465): chiavi del file di JTDX, per la riga del registro
  };

  QString warn (QString const& t) {return QString {"⚠ "} + t;}

  // IC8TEM-Claude (17/12, voce 483, IU8MHG; sessione generale: «se il file porta StartFreq sopra 0, importalo pure, ma
  // scrivi nel riepilogo dell'import che lo spettro e la decodifica partono da quella frequenza»): la riga che porta
  // WideGraph/StartFreq sopra 0 lo dice, e il registro verboso pure (non se NBMODES parte gia' da li')
  void spectrumStartNote (Item & it, QSettings * settings)
  {
    int const hz = nbm::importSpectrum::startHz (it.pending);
    if (!hz || settings->value (nbm::importSpectrum::key (), 0).toInt () == hz) return;
    it.note = warn (nbm::SettingsImportDialog::tr ("the spectrum and the decoding will start from %1 Hz: change it with «Start» in the Spectrum window").arg (hz))
      + QStringLiteral (" · ") + it.note;
    LOG_INFO ("Importazione: " << it.label << " porta l'inizio dello spettro a " << hz << " Hz (anche la decodifica parte da li')");
  }

  QRegularExpression const& callRe ()
  {
    static QRegularExpression const re {"^[A-Z0-9]{1,3}[0-9][A-Z0-9]{0,4}(/[A-Z0-9]{1,4})?$", QRegularExpression::CaseInsensitiveOption};
    return re;
  }

  // ---------------------------------------------------------------- WSJT-X / JTDX
  Loaded loadWsjt (SettingsImportSource const& src, QString const& backupDir, Configuration & config, QSettings * settings)
  {
    Loaded L;
    L.program = src.program;
    L.label = src.label;
    L.file = src.path;
    QString err;
    L.copy = copyInto (src.path, QDir {backupDir}.absoluteFilePath (safeName (src.label) + "-" + pathTag (src.path) + "-" + QFileInfo {src.path}.fileName ()), &err);
    if (L.copy.isEmpty ())
      {
        L.error = err;
        return L;
      }
    // IC8TEM-Claude (7/12): da JTDX si leggono anche colori e scelte della scheda Notifications
    bool const jtdx = src.program == QLatin1String ("JTDX");
    QStringList keys = kWsjtKeys;
    if (jtdx) keys << nbm::jtdxNotify::iniKeys ();
    auto const scan = filterIni (L.copy, keys, &err);
    if (scan.parsePath.isEmpty ())
      {
        L.error = err;
        return L;
      }
    QVariantMap vals;
    {
      QSettings s {scan.parsePath, QSettings::IniFormat};
      s.setIniCodec ("UTF-8");   // voce 729: WSJT-X con Qt 6 scrive le accentate in UTF-8
      s.beginGroup ("Configuration");
      for (auto const& k : keys) if (s.contains (k)) vals[k] = s.value (k);
    }
    auto text = [&] (QString const& k) {return vals.value (k).toString ().trimmed ();};
    auto oldv = [&] (QString const& k, QVariant const& def = {}) {return settings->value ("Configuration/" + k, def);};
    auto add = [&] (Item const& it) {if (!it.importable || !it.newText.isEmpty ()) L.items << it;};

    {
      Item it;
      it.label = nbm::SettingsImportDialog::tr ("Callsign");
      it.newText = text ("MyCall").toUpper ();
      it.oldText = oldv ("MyCall").toString ();
      it.safe = callRe ().match (it.newText).hasMatch ();
      if (!it.safe) it.note = warn (nbm::SettingsImportDialog::tr ("not a valid callsign"));
      it.prefillKey = "callsign";
      it.prefillValue = it.newText;
      add (it);
    }
    {
      Item it;
      it.label = nbm::SettingsImportDialog::tr ("Locator");
      it.newText = text ("MyGrid").toUpper ();
      it.oldText = oldv ("MyGrid").toString ();
      it.safe = nbm::importGridOk (it.newText);
      if (!it.safe) it.note = warn (nbm::SettingsImportDialog::tr ("not a valid locator"));
      it.prefillKey = "grid";
      it.prefillValue = it.newText;
      add (it);
    }
    {
      int r {0}, o {IARURegions::ALL};
      if (enumFrom<IARURegions::Region> (vals.value ("Region"), &r))
        {
          enumFrom<IARURegions::Region> (oldv ("Region"), &o);
          Item it;
          it.label = nbm::SettingsImportDialog::tr ("IARU region");
          it.newText = regionText (r);
          it.oldText = regionText (o);
          it.safe = true;
          it.prefillKey = "region";
          it.prefillValue = r;
          add (it);
        }
    }
    auto audio = [&] (QString const& label, QString const& key, QAudio::Mode mode, QString const& pk) {
        Item it;
        it.label = label;
        it.newText = text (key);
        it.oldText = oldv (key).toString ();
        it.safe = !it.newText.isEmpty () && audioPresent (mode, it.newText);
        if (!it.safe) it.note = warn (nbm::SettingsImportDialog::tr ("no sound card with this name on this computer"));
        it.prefillKey = pk;
        it.prefillValue = it.newText;
        add (it);
      };
    auto channel = [&] (QString const& label, QString const& key, QString const& pk) {
        if (!vals.contains (key)) return;
        Item it;
        it.label = label;
        it.newText = AudioDevice::toString (AudioDevice::fromString (text (key)));
        it.oldText = AudioDevice::toString (AudioDevice::fromString (oldv (key, "Mono").toString ()));
        it.safe = true;
        it.prefillKey = pk;
        it.prefillValue = it.newText;
        add (it);
      };
    audio (nbm::SettingsImportDialog::tr ("Sound card input"), "SoundInName", QAudio::AudioInput, "audio_in");
    channel (nbm::SettingsImportDialog::tr ("Input channel"), "AudioInputChannel", "audio_in_channel");
    audio (nbm::SettingsImportDialog::tr ("Sound card output"), "SoundOutName", QAudio::AudioOutput, "audio_out");
    channel (nbm::SettingsImportDialog::tr ("Output channel"), "AudioOutputChannel", "audio_out_channel");

    // radio: il nome deve esistere nell'elenco di NBMODES (Hamlib di versioni diverse, JTDX ha il suo)
    QString portType;
    auto const rigSrc = text ("Rig");
    bool rigExact {false};    // voce 41: alias o nome simile = da controllare, non spuntato
    auto const rig = rigSrc.isEmpty () ? QString {} : config.nbm_rig_lookup (rigSrc, &portType, &rigExact);
    if (!rigSrc.isEmpty ())
      {
        Item it;
        it.label = nbm::SettingsImportDialog::tr ("Radio");
        it.newText = rigSrc;
        it.oldText = oldv ("Rig").toString ();
        if (rig.isEmpty ())
          {
            it.importable = false;
            it.note = warn (nbm::SettingsImportDialog::tr ("this model is not in the NBMODES radio list: choose it by hand in Settings › Radio"));
          }
        else
          {
            it.newText = rig;
            it.safe = rigExact;
            it.note = rigExact ? nbm::SettingsImportDialog::tr ("the radio is reconnected when you press OK in Settings: check the PTT")
              : nbm::SettingsImportDialog::tr ("same radio under another name in NBMODES: check the model, then tick it");
            it.prefillKey = "rig";
            it.prefillValue = rig;
          }
        add (it);
      }
    if (portType.isEmpty ()) portType = "serial";
    auto const ports = QSerialPortInfo::availablePorts ();
    if (portType != "none")
      {
        auto const key = portType == "network" ? "CATNetworkPort" : portType == "usb" ? "CATUSBPort"
          : portType == "tci" ? "CATTCIPort" : "CATSerialPort";
        Item it;
        it.label = nbm::SettingsImportDialog::tr ("CAT port");
        it.newText = text (key);
        it.oldText = oldv (key).toString ();
        it.safe = !rig.isEmpty ();
        if (portType == "serial" && !it.newText.isEmpty () && !serialPresent (ports, it.newText))
          {
            it.safe = false;
            it.note = warn (nbm::SettingsImportDialog::tr ("%1 not found on this computer: tick it only if you will connect it").arg (it.newText));
          }
        else if (rig.isEmpty ())
          it.note = nbm::SettingsImportDialog::tr ("goes with the radio model: check it by hand");
        it.prefillKey = "cat_port";
        it.prefillValue = it.newText;
        it.catPortType = portType;
        add (it);
      }
    if (portType == "serial")
      {
        if (vals.contains ("CATSerialRate"))
          {
            Item it;
            it.label = nbm::SettingsImportDialog::tr ("CAT baud rate");
            it.newText = QString::number (vals.value ("CATSerialRate").toInt ());
            it.oldText = QString::number (oldv ("CATSerialRate", 4800).toInt ());
            it.safe = !rig.isEmpty ();
            it.prefillKey = "cat_baud";
            it.prefillValue = it.newText;
            add (it);
          }
        auto enumItem = [&] (QString const& label, QString const& key, int def, int value, bool found, QString (*txt) (int), QString const& pk) {
            if (!found) return;
            int o {def};
            switch (pk == "data_bits" ? 0 : pk == "stop_bits" ? 1 : 2)
              {
              case 0: enumFrom<TransceiverFactory::DataBits> (oldv (key), &o); break;
              case 1: enumFrom<TransceiverFactory::StopBits> (oldv (key), &o); break;
              default: enumFrom<TransceiverFactory::Handshake> (oldv (key), &o); break;
              }
            Item it;
            it.label = label;
            it.newText = txt (value);
            it.oldText = txt (o);
            it.safe = !rig.isEmpty ();
            it.prefillKey = pk;
            it.prefillValue = value;
            add (it);
          };
        int v {0};
        bool f = enumFrom<TransceiverFactory::DataBits> (vals.value ("CATDataBits"), &v);
        enumItem (nbm::SettingsImportDialog::tr ("Data bits"), "CATDataBits", TransceiverFactory::default_data_bits, v, f, &dataBitsText, "data_bits");
        f = enumFrom<TransceiverFactory::StopBits> (vals.value ("CATStopBits"), &v);
        enumItem (nbm::SettingsImportDialog::tr ("Stop bits"), "CATStopBits", TransceiverFactory::default_stop_bits, v, f, &stopBitsText, "stop_bits");
        f = enumFrom<TransceiverFactory::Handshake> (vals.value ("CATHandshake"), &v);
        enumItem (nbm::SettingsImportDialog::tr ("Handshake"), "CATHandshake", TransceiverFactory::handshake_default, v, f, &handshakeText, "handshake");
      }
    {
      int p {0}, o {TransceiverFactory::PTT_method_VOX};
      if (enumFrom<TransceiverFactory::PTTMethod> (vals.value ("PTTMethod"), &p))
        {
          enumFrom<TransceiverFactory::PTTMethod> (oldv ("PTTMethod"), &o);
          Item it;
          it.label = nbm::SettingsImportDialog::tr ("PTT method");
          it.newText = pttText (p);
          it.oldText = pttText (o);
          it.safe = true;
          if (p == TransceiverFactory::PTT_method_DTR || p == TransceiverFactory::PTT_method_RTS)
            it.note = nbm::SettingsImportDialog::tr ("check the PTT port before transmitting");
          it.prefillKey = "ptt";
          it.prefillValue = it.newText;
          add (it);
        }
    }
    {
      Item it;
      it.label = nbm::SettingsImportDialog::tr ("PTT port");
      it.newText = text ("PTTport");
      it.oldText = oldv ("PTTport").toString ();
      bool const isSerial = it.newText.startsWith ("COM", Qt::CaseInsensitive) || it.newText.startsWith ("/dev/");
      it.safe = !isSerial || serialPresent (ports, it.newText);
      if (!it.safe) it.note = warn (nbm::SettingsImportDialog::tr ("%1 not found on this computer: tick it only if you will connect it").arg (it.newText));
      it.prefillKey = "ptt_port";
      it.prefillValue = it.newText;
      add (it);
    }
    {
      int s {0}, o {TransceiverFactory::split_mode_none};
      if (enumFrom<TransceiverFactory::SplitMode> (vals.value ("SplitMode"), &s))
        {
          enumFrom<TransceiverFactory::SplitMode> (oldv ("SplitMode"), &o);
          Item it;
          it.label = nbm::SettingsImportDialog::tr ("Split operation");
          it.newText = splitText (s);
          it.oldText = splitText (o);
          it.safe = true;
          it.prefillKey = "split_mode";
          it.prefillValue = s;
          add (it);
        }
    }
    if (vals.contains ("Polling"))
      {
        // solo l'intervallo: i bit alti (potenza/ROS, audio TCI) restano quelli di NBMODES
        int const n = vals.value ("Polling").toInt () & 0x7fff;
        Item it;
        it.label = nbm::SettingsImportDialog::tr ("CAT poll interval (s)");
        it.newText = QString::number (n);
        it.oldText = QString::number (oldv ("Polling", 0).toInt () & 0x7fff);
        it.safe = n > 0;
        it.prefillKey = "poll_interval";
        it.prefillValue = n;
        add (it);
      }
    {
      Item it;
      it.label = nbm::SettingsImportDialog::tr ("UDP server");
      it.newText = text ("UDPServer");
      it.oldText = oldv ("UDPServer", "127.0.0.1").toString ();
      it.safe = false;
      it.note = nbm::SettingsImportDialog::tr ("it may point to JTAlert or GridTracker: tick it only if NBMODES should send there too");
      it.prefillKey = "udp_server";
      it.prefillValue = it.newText;
      add (it);
    }
    if (vals.contains ("UDPServerPort"))
      {
        auto const port = vals.value ("UDPServerPort").toUInt ();
        Item it;
        it.label = nbm::SettingsImportDialog::tr ("UDP server port");
        it.newText = QString::number (port);
        it.oldText = QString::number (oldv ("UDPServerPort", 2237).toUInt ());
        it.importable = port > 0 && port < 65536;
        it.safe = it.importable;
        if (!it.importable) it.note = warn (nbm::SettingsImportDialog::tr ("not a valid port"));
        it.prefillKey = "udp_port";
        it.prefillValue = port;
        add (it);
      }
    auto boolItem = [&] (QString const& label, QString const& key, bool def, QString const& pk, QString const& oldKey = {}) {
        if (!vals.contains (key)) return;
        Item it;
        it.label = label;
        bool const b = vals.value (key).toBool ();
        it.newText = onOff (b);
        it.oldText = onOff (oldv (oldKey.isEmpty () ? key : oldKey, def).toBool ());
        it.safe = true;
        it.prefillKey = pk;
        it.prefillValue = b;
        add (it);
      };
    boolItem (nbm::SettingsImportDialog::tr ("Spot to PSK Reporter"), "PSKReporter", false, "psk_reporter");
    boolItem (nbm::SettingsImportDialog::tr ("Prompt me to log QSO"), "PromptToLog", false, "prompt_to_log");
    // IC8TEM-Claude (4/12, import impostazioni): AutoLog da solo non basta, in NBMODES (come in WSJT-X)
    // registra senza chiedere fuori dai contest solo con ContestingOnly spento: si importano insieme.
    // WSJT-X: AutoLog + ContestingOnly (default true); JTDX: AutoQSOLogging registra sempre, quindi
    // ContestingOnly = false quando e' acceso.
    if (vals.contains ("AutoLog") || vals.contains ("AutoQSOLogging"))
      {
        bool const jtdx = !vals.contains ("AutoLog");
        bool const b = vals.value (jtdx ? "AutoQSOLogging" : "AutoLog").toBool ();
        bool const contest = jtdx ? !b : vals.value ("ContestingOnly", true).toBool ();
        bool const oldB = oldv ("AutoLog", true).toBool ();
        bool const oldContest = oldv ("ContestingOnly", true).toBool ();
        auto txt = [] (bool on, bool contestOnly) {
            return !on ? onOff (false) : contestOnly ? nbm::SettingsImportDialog::tr ("on, contests only") : nbm::SettingsImportDialog::tr ("on, every QSO");
          };
        Item it;
        it.label = nbm::SettingsImportDialog::tr ("Log QSO automatically");
        it.newText = txt (b, contest);
        it.oldText = txt (oldB, oldContest);
        it.safe = true;
        it.prefillKey = "autolog";
        it.prefillValue = b;
        it.extraPrefill["contesting_only"] = contest;
        add (it);
      }

    if (scan.frequencyList)
      {
        Item it;
        it.label = nbm::SettingsImportDialog::tr ("Frequency list");
        it.newText = nbm::SettingsImportDialog::tr ("present");
        it.importable = false;
        it.note = warn (nbm::SettingsImportDialog::tr ("not imported: NBMODES keeps its own band plan"));
        L.items << it;
      }
    if (scan.otherConfigurations > 0)
      {
        Item it;
        it.label = nbm::SettingsImportDialog::tr ("Other configurations");
        it.newText = QString::number (scan.otherConfigurations);
        it.importable = false;
        it.note = src.program == QLatin1String ("WSJT-X")   // voce 882
          ? nbm::SettingsImportDialog::tr ("press «Configurations as profiles…» to choose them")
          : warn (nbm::SettingsImportDialog::tr ("not read: only the configuration in use is imported"));
        L.items << it;
      }
    // IC8TEM-Claude (7/12, IC8TEM: «devi studiare pure come si importano i colori della linguetta notifications»):
    // colori (serie chiara o _dark secondo il tema di NBMODES) e scelte della scheda Notifications di JTDX; vanno
    // nella scheda Notifiche delle Impostazioni gia' compilata, si salvano con OK
    if (jtdx)
      {
        bool const dark = nbm::isDarkTheme (settings->value ("NBM/Theme").toString ());
        int colours = 0, choices = 0, others = 0;
        auto const pack = nbm::jtdxNotify::payload (vals, dark, &colours, &choices, &others);
        if (!pack.isEmpty ())
          {
            Item it;
            it.label = nbm::SettingsImportDialog::tr ("Notifications: colours and choices");
            it.oldText = nbm::SettingsImportDialog::tr ("NBMODES ones");
            it.newText = nbm::SettingsImportDialog::tr ("%1 colours, %2 choices (%3 set)")
              .arg (colours).arg (choices).arg (dark ? nbm::SettingsImportDialog::tr ("dark") : nbm::SettingsImportDialog::tr ("light"));
            // IC8TEM-Claude (17/12, voce 465): anche la serie dell'altro tema, che NBMODES tiene per il cambio di tema
            if (others > 0)
              it.newText += " + " + nbm::SettingsImportDialog::tr ("%1 colours of the other theme").arg (others);
            it.keys = colours + others + choices;
            it.safe = true;
            it.prefillKey = "jtdx_notify";
            it.prefillValue = pack;
            add (it);
          }
      }
    // IC8TEM-Claude (10/12, voce 122, IC8TEM: «le impostazioni di jtdx siano importabili totalmente»): tutte le
    // altre chiavi di JTDX (2.2.160 e contest 3.0) che hanno un equivalente in NBMODES, a gruppi; si applicano al
    // prossimo avvio (NbmImportPending.hpp), perche' NBMODES le riscrive alla chiusura
    QStringList never;
    if (jtdx)
      {
        QStringList allKeys;
        auto const fullPath = L.copy + ".full.ini";
        QSet<QString> wanted;
        for (auto const& k : nbm::jtdxFull::sourceKeys ()) wanted.insert (k);
        if (nbm::importPending::filterRaw (L.copy, wanted, fullPath, &allKeys, &err))
          {
            L.sourceKeys = allKeys.size ();
            QVariantMap fullVals, current;
            {
              QSettings s {fullPath, QSettings::IniFormat};
              s.setIniCodec ("UTF-8");   // voce 729: WSJT-X con Qt 6 scrive le accentate in UTF-8
              for (auto const& k : s.allKeys ()) fullVals[k] = s.value (k);
            }
            current["Common/NDepth"] = settings->value ("Common/NDepth", 3);
            current["NBM/Wanted"] = settings->value ("NBM/Wanted");   // voce 465: le liste Wanted si aggiungono
            // revisione 465: i Filtri si accendono solo se non riaccendono altro di gia' impostato
            for (auto const& k : nbm::jtdxFull::otherFilterKeys () + QStringList {"NBM/Filter/On"})
              if (settings->contains (k)) current[k] = settings->value (k);
            // IC8TEM-Claude (17/12, voce 465, risposte di IC8TEM): l'elenco ignorati di adesso (niente doppioni) e il
            // cty.dat che usa il programma (quello aggiornato nella cartella dei dati, se c'e'), per i paesi di JTDX
            {
              QFile ig {config.writeable_data_dir ().absoluteFilePath ("ignore.list")};
              QStringList calls;
              if (ig.open (QIODevice::ReadOnly | QIODevice::Text))
                for (auto const& e : QString::fromUtf8 (ig.readAll ()).split (QRegularExpression {"[,;\\s]+"}, Qt::SkipEmptyParts))
                  calls << e.toUpper ();
              current[nbm::importPending::ignoreListKey ()] = calls;
              current["Common/HideIgnored"] = settings->value ("Common/HideIgnored", false);
            }
            nbm::cty::Table ctyTable;
            {
              QFile ctyFile {writable_override_or_installed_file_path (config.writeable_data_dir (), config.data_dir (), "cty.dat")};
              if (ctyFile.open (QIODevice::ReadOnly | QIODevice::Text)) ctyTable = nbm::cty::parse (QString::fromLatin1 (ctyFile.readAll ()));
              LOG_INFO ("Importazione JTDX: cty.dat " << (ctyTable.isEmpty () ? "non letto" : "letto") << ", "
                        << ctyTable.entities.size () << " paesi (per i paesi Wanted e il filtro paesi)");
            }
            auto const res = nbm::jtdxFull::convert (fullVals, allKeys, current, &ctyTable);
            never = res.never;
            QString const groupName[] {
              nbm::SettingsImportDialog::tr ("Transmission and station"), nbm::SettingsImportDialog::tr ("Decoder"),
              nbm::SettingsImportDialog::tr ("Spectrum and waterfall"), nbm::SettingsImportDialog::tr ("Main window and operating"),
              nbm::SettingsImportDialog::tr ("Message filters"), nbm::SettingsImportDialog::tr ("Log and network"),
              nbm::SettingsImportDialog::tr ("Radio: DTR/RTS, audio source, power, calibration")};
            for (int g = 0; g < nbm::jtdxFull::GroupCount; ++g)
              {
                Item it;
                QStringList lines, advice;
                int total = 0, different = 0;
                for (auto const& c : res.changes)
                  {
                    if (c.group != g) continue;
                    ++total;
                    bool changed = false;
                    for (auto i = c.nbm.constBegin (); i != c.nbm.constEnd (); ++i)
                      {
                        auto const now = settings->value (i.key ());
                        // voce 465: un elenco come testo e' sempre vuoto: le liste si confrontano come liste (solo
                        // loro: un bool o un int in memoria contro il testo dell'ini sembrerebbero diversi)
                        bool const list = now.userType () == QMetaType::QStringList
                          || i.value ().userType () == QMetaType::QStringList;
                        if (!now.isValid () || (list ? now.toStringList () != i.value ().toStringList ()
                                                     : now.toString () != i.value ().toString ()))
                          changed = true;
                        it.pending[i.key ()] = i.value ();
                      }
                    if (changed) ++different;
                    lines << QString {"%1%2 = %3"}.arg (changed ? QString {"• "} : QString {"   "}, c.jtdxKey, c.jtdxText);
                    if (!c.advice.isEmpty ())
                      {
                        lines << "      " + c.advice;
                        if (!advice.contains (c.advice)) advice << c.advice;
                      }
                  }
                if (!total) continue;
                it.keys = total;
                it.label = "JTDX: " + groupName[g];
                it.newText = nbm::SettingsImportDialog::tr ("%n setting(s)", nullptr, total);
                it.oldText = different ? nbm::SettingsImportDialog::tr ("%n different", nullptr, different) : it.newText;
                it.detail = lines.join ('\n');
                it.safe = g != nbm::jtdxFull::Radio;
                it.note = g == nbm::jtdxFull::Radio
                  ? warn (nbm::SettingsImportDialog::tr ("DTR/RTS can key the radio: check the PTT before transmitting"))
                  : nbm::SettingsImportDialog::tr ("used from the next start of NBMODES");
                if (!advice.isEmpty ())   // voce 645, revisione
                  {
                    it.advice = warn (advice.join ("; "));
                    it.note = it.advice + QStringLiteral (" · ") + it.note;
                  }
                spectrumStartNote (it, settings);   // voce 483
                L.items << it;
              }
            if (!res.skipped.isEmpty ())
              {
                Item it;
                it.label = nbm::SettingsImportDialog::tr ("JTDX values out of range for NBMODES");
                it.newText = QString::number (res.skipped.size ());
                it.importable = false;
                it.detail = res.skipped.join ('\n');
                it.note = nbm::SettingsImportDialog::tr ("not imported, NBMODES keeps its own");
                L.items << it;
              }
            if (!res.unavailable.isEmpty ())
              {
                Item it;
                it.label = nbm::SettingsImportDialog::tr ("JTDX settings not yet in NBMODES");
                it.newText = QString::number (res.unavailable.size ());
                it.importable = false;
                it.detail = res.unavailable.join ('\n');
                LOG_INFO ("Importazione impostazioni JTDX, senza equivalente: " << res.unavailable.join (", "));   // voce 688: qui l'elenco intero
                it.note = nbm::SettingsImportDialog::tr ("not imported: NBMODES has no such function yet (list in the tooltip)");
                L.items << it;
              }
            LOG_INFO ("Importazione impostazioni JTDX: " << res.changes.size () << " chiavi con equivalente, "
                      << res.skipped.size () << " fuori intervallo, " << res.unavailable.size () << " senza equivalente, "
                      << res.never.size () << " mai importate");
          }
        else
          L.error = err;
      }
    {
      Item it;
      it.label = jtdx ? nbm::SettingsImportDialog::tr ("Window positions, JTDX folders, macros, frequency list, passwords")
                      : nbm::SettingsImportDialog::tr ("Macros, colours, log uploads, passwords");
      LOG_INFO ("Importazione impostazioni JTDX, mai importate: " << never.join (", "));   // voce 688: l'elenco intero
      it.detail = never.join ('\n');   // voce 597: solo i nomi delle chiavi; ci sono anche gli avvisi sonori di JTDX
      it.importable = false;
      it.note = nbm::SettingsImportDialog::tr ("never imported");
      L.items << it;
    }
    return L;
  }

  // ---------------------------------------------------------------- MSHV
  Loaded loadMshv (SettingsImportSource const& src, QString const& backupDir, Configuration & config, QSettings * settings)
  {
    Loaded L;
    L.program = src.program;
    L.label = src.label;
    L.file = nbm::MshvSettings::settingsFolder (src.path);
    if (L.file.isEmpty ())
      {
        L.error = nbm::SettingsImportDialog::tr ("No MSHV settings in %1 (settings/ms_settings not found)").arg (QDir::toNativeSeparators (src.path));
        return L;
      }
    QString err;
    L.copy = QDir {backupDir}.absoluteFilePath ("MSHV-" + safeName (QFileInfo {src.path}.fileName ()) + "-" + pathTag (L.file));
    // IC8TEM-Claude (10/12, voce 123): si copiano e si leggono tutti i file di impostazioni di MSHV (sempre dalla copia)
    QMap<QString, QString> values;
    QStringList copies;
    for (auto const& name : nbm::mshvFull::fileNames ())
      {
        auto const from = QDir {L.file}.absoluteFilePath (name);
        if (!QFile::exists (from)) continue;
        auto const c = copyInto (from, QDir {L.copy}.absoluteFilePath (name), &err);
        if (c.isEmpty ())
          {
            L.error = err;
            return L;
          }
        copies << c;
      }
    nbm::mshvFull::readAll (copies, values);
    auto value = [&] (QString const& k) {return values.value (k).trimmed ();};
    auto oldv = [&] (QString const& k, QVariant const& def = {}) {return settings->value ("Configuration/" + k, def);};
    auto add = [&] (Item const& it) {if (!it.importable || !it.newText.isEmpty ()) L.items << it;};
    auto const ports = QSerialPortInfo::availablePorts ();

    {
      Item it;
      it.label = nbm::SettingsImportDialog::tr ("Callsign");
      it.newText = value ("macr_my_call").toUpper ();
      it.oldText = oldv ("MyCall").toString ();
      it.safe = callRe ().match (it.newText).hasMatch ();
      if (!it.safe) it.note = warn (nbm::SettingsImportDialog::tr ("not a valid callsign"));
      it.prefillKey = "callsign";
      it.prefillValue = it.newText;
      add (it);
    }
    {
      Item it;
      it.label = nbm::SettingsImportDialog::tr ("Locator");
      it.newText = value ("macr_my_loc").toUpper ();
      it.oldText = oldv ("MyGrid").toString ();
      it.safe = nbm::importGridOk (it.newText);
      if (!it.safe) it.note = warn (nbm::SettingsImportDialog::tr ("not a valid locator"));
      it.prefillKey = "grid";
      it.prefillValue = it.newText;
      add (it);
    }
    if (!value ("macr_reg").isEmpty ())
      {
        Item it;
        it.label = nbm::SettingsImportDialog::tr ("IARU region");
        it.newText = value ("macr_reg");
        it.importable = false;
        it.note = warn (nbm::SettingsImportDialog::tr ("MSHV numbers the regions its own way: set it by hand"));
        L.items << it;
      }
    auto audio = [&] (QString const& label, QString const& key, QAudio::Mode mode, QString const& oldKey, QString const& pk) {
        Item it;
        it.label = label;
        it.newText = value (key);
        it.oldText = oldv (oldKey).toString ();
        it.safe = !it.newText.isEmpty () && audioPresent (mode, it.newText);
        if (!it.safe) it.note = warn (nbm::SettingsImportDialog::tr ("no sound card with this name on this computer"));
        it.prefillKey = pk;
        it.prefillValue = it.newText;
        add (it);
      };
    audio (nbm::SettingsImportDialog::tr ("Sound card input"), "default_device_alsa", QAudio::AudioInput, "SoundInName", "audio_in");
    audio (nbm::SettingsImportDialog::tr ("Sound card output"), "default_out_dev", QAudio::AudioOutput, "SoundOutName", "audio_out");
    // IC8TEM-Claude (10/12, voce 123): default_in_channel di MSHV: 0 = sinistro, 1 = destro (main_ms.cpp)
    if (value ("default_in_channel") == "0" || value ("default_in_channel") == "1")
      {
        Item it;
        it.label = nbm::SettingsImportDialog::tr ("Input channel");
        it.newText = AudioDevice::toString (value ("default_in_channel") == "0" ? AudioDevice::Left : AudioDevice::Right);
        it.oldText = AudioDevice::toString (AudioDevice::fromString (oldv ("AudioInputChannel", "Mono").toString ()));
        it.safe = true;
        it.prefillKey = "audio_in_channel";
        it.prefillValue = it.newText;
        add (it);
      }
    QString portType;
    auto const rigSrc = value ("default_rig_name");
    auto const rig = rigSrc.isEmpty () || rigSrc.contains ("None", Qt::CaseInsensitive) ? QString {} : config.nbm_rig_lookup (rigSrc, &portType);
    if (!rigSrc.isEmpty ())
      {
        Item it;
        it.label = nbm::SettingsImportDialog::tr ("Radio");
        it.newText = rigSrc;
        it.oldText = oldv ("Rig").toString ();
        if (rig.isEmpty ())
          {
            it.importable = false;
            it.note = warn (nbm::SettingsImportDialog::tr ("MSHV has its own radio list: choose the model by hand in Settings › Radio"));
          }
        else
          {
            it.newText = rig;
            it.note = nbm::SettingsImportDialog::tr ("MSHV has its own radio list: tick it only if it is really the same model");
            it.prefillKey = "rig";
            it.prefillValue = rig;
          }
        add (it);
      }
    if (portType.isEmpty ()) portType = "serial";
    if (portType == "serial")
      {
        auto const port = value ("com_port_name");
        bool const present = !port.isEmpty () && serialPresent (ports, port);
        {
          Item it;
          it.label = nbm::SettingsImportDialog::tr ("CAT port");
          it.newText = port;
          it.oldText = oldv ("CATSerialPort").toString ();
          // IC8TEM-Claude (4/12, import impostazioni): senza il modello riconosciuto la COM finirebbe
          // nella porta della radio attuale di NBMODES: spuntata di default solo se anche quella e' seriale
          QString nbmType;
          config.nbm_rig_lookup (config.rig_name (), &nbmType);
          it.safe = present && (!rig.isEmpty () || nbmType == "serial");
          it.note = !present ? warn (nbm::SettingsImportDialog::tr ("%1 not found on this computer: tick it only if you will connect it").arg (port))
            : rig.isEmpty () && nbmType != "serial" ? warn (nbm::SettingsImportDialog::tr ("the NBMODES radio does not use a serial port: choose the radio model by hand first"))
            : nbm::SettingsImportDialog::tr ("choose the radio model by hand if it is not the right one");
          it.prefillKey = "cat_port";
          it.prefillValue = port;
          it.catPortType = "serial";
          add (it);
        }
        bool num {false};
        auto const baud = value ("com_port_baud").toInt (&num);
        if (num && baud > 0)
          {
            Item it;
            it.label = nbm::SettingsImportDialog::tr ("CAT baud rate");
            it.newText = QString::number (baud);
            it.oldText = QString::number (oldv ("CATSerialRate", 4800).toInt ());
            it.safe = present;
            it.prefillKey = "cat_baud";
            it.prefillValue = it.newText;
            add (it);
          }
      }
    // IC8TEM-Claude (10/12, voce 123): radio in rete (HRD, FLRig, DX Commander, TCI, rigctl, Flex): l'indirizzo e'
    // nella riga di net_rig_srv_port del suo tipo ("indirizzo;porta" separate da #, ordine fisso di main_ms.cpp)
    else if ((portType == "network" || portType == "tci") && !rig.isEmpty ())
      {
        auto const rows = value ("net_rig_srv_port").split ('#');
        auto const r = rig.toLower ();
        int const row = portType == "tci" ? 3 : r.contains ("ham radio deluxe") || r.contains ("hrd") ? 0
          : r.contains ("flrig") ? 1 : r.contains ("dx commander") ? 2 : r.contains ("flex") ? 6
          : r.contains ("rigctl") || r.contains ("net") ? 5 : -1;
        auto const f = row >= 0 ? rows.value (row).split (';') : QStringList {};
        if (f.size () >= 2 && !f[0].trimmed ().isEmpty () && !f[1].trimmed ().isEmpty ())
          {
            auto const key = portType == "tci" ? QString {"CATTCIPort"} : QString {"CATNetworkPort"};
            Item it;
            it.label = nbm::SettingsImportDialog::tr ("CAT port");
            it.newText = f[0].trimmed () + ":" + f[1].trimmed ();
            it.oldText = oldv (key).toString ();
            it.safe = false;
            it.note = nbm::SettingsImportDialog::tr ("MSHV has its own radio list: tick it only if it is really the same model");
            it.prefillKey = "cat_port";
            it.prefillValue = it.newText;
            it.catPortType = portType;
            add (it);
          }
      }
    {
      nbm::MshvSettings ms;
      ms.values = values;
      int o {TransceiverFactory::PTT_method_VOX};
      enumFrom<TransceiverFactory::PTTMethod> (oldv ("PTTMethod"), &o);
      Item it;
      it.label = nbm::SettingsImportDialog::tr ("PTT method");
      it.newText = ms.ptt ();
      it.oldText = pttText (o);
      it.safe = true;
      if (it.newText == "DTR" || it.newText == "RTS") it.note = nbm::SettingsImportDialog::tr ("check the PTT port before transmitting");
      it.prefillKey = "ptt";
      it.prefillValue = it.newText;
      add (it);
    }
    if (!value ("prompt_log_qso").isEmpty ())
      {
        bool const b = value ("prompt_log_qso") == "1";
        Item it;
        it.label = nbm::SettingsImportDialog::tr ("Prompt me to log QSO");
        it.newText = onOff (b);
        it.oldText = onOff (oldv ("PromptToLog", false).toBool ());
        it.safe = true;
        it.prefillKey = "prompt_to_log";
        it.prefillValue = b;
        add (it);
      }
    // IC8TEM-Claude (10/12, voce 123): direct_log_qso di MSHV («Log Automatically QSO») registra ogni QSO, non solo
    // nei contest: come per AutoQSOLogging di JTDX, ContestingOnly spento quando e' acceso
    if (value ("direct_log_qso") == "0" || value ("direct_log_qso") == "1")
      {
        bool const b = value ("direct_log_qso") == "1";
        auto txt = [] (bool on, bool contestOnly) {
            return !on ? onOff (false) : contestOnly ? nbm::SettingsImportDialog::tr ("on, contests only") : nbm::SettingsImportDialog::tr ("on, every QSO");
          };
        Item it;
        it.label = nbm::SettingsImportDialog::tr ("Log QSO automatically");
        it.newText = txt (b, !b);
        it.oldText = txt (oldv ("AutoLog", true).toBool (), oldv ("ContestingOnly", true).toBool ());
        it.safe = true;
        it.prefillKey = "autolog";
        it.prefillValue = b;
        it.extraPrefill["contesting_only"] = !b;
        add (it);
      }
    if (!value ("psk_spot_val").isEmpty ())
      {
        bool const b = value ("psk_spot_val") == "1";
        Item it;
        it.label = nbm::SettingsImportDialog::tr ("Spot to PSK Reporter");
        it.newText = onOff (b);
        it.oldText = onOff (oldv ("PSKReporter", false).toBool ());
        it.safe = false;
        it.note = nbm::SettingsImportDialog::tr ("meaning not verified: tick it only if you are sure");
        it.prefillKey = "psk_reporter";
        it.prefillValue = b;
        add (it);
      }
    {
      Item it;
      it.label = nbm::SettingsImportDialog::tr ("UDP server");
      it.newText = value ("udp_broad_server");
      it.oldText = oldv ("UDPServer", "127.0.0.1").toString ();
      it.safe = false;
      it.note = nbm::SettingsImportDialog::tr ("it may point to JTAlert or GridTracker: tick it only if NBMODES should send there too");
      it.prefillKey = "udp_server";
      it.prefillValue = it.newText;
      add (it);
    }
    {
      bool num {false};
      auto const port = value ("udp_broad_port").toUInt (&num);
      if (num)
        {
          Item it;
          it.label = nbm::SettingsImportDialog::tr ("UDP server port");
          it.newText = QString::number (port);
          it.oldText = QString::number (oldv ("UDPServerPort", 2237).toUInt ());
          it.importable = port > 0 && port < 65536;
          it.safe = it.importable;
          if (!it.importable) it.note = warn (nbm::SettingsImportDialog::tr ("not a valid port"));
          it.prefillKey = "udp_port";
          it.prefillValue = port;
          add (it);
        }
    }
    // IC8TEM-Claude (10/12, voce 123, IC8TEM: «anche MSHV completo»): tutte le altre chiavi di MSHV che hanno un
    // equivalente in NBMODES, a gruppi (NbmMshvFullImport.hpp); si applicano al prossimo avvio (NbmImportPending.hpp),
    // perche' NBMODES le tiene in memoria e le riscrive alla chiusura. Il gruppo col significato non verificato nel
    // codice di MSHV non e' mai spuntato di serie.
    {
      QVariantMap current;
      current["Common/NDepth"] = settings->value ("Common/NDepth", 3);
      auto const res = nbm::mshvFull::convert (values, current);
      QString const groupName[] {
        nbm::SettingsImportDialog::tr ("Transmission and station"), nbm::SettingsImportDialog::tr ("Decoder"),
        nbm::SettingsImportDialog::tr ("Spectrum and waterfall"), nbm::SettingsImportDialog::tr ("Main window and operating"),
        nbm::SettingsImportDialog::tr ("Log and network"), nbm::SettingsImportDialog::tr ("Meaning not verified in the MSHV code")};
      for (int g = 0; g < nbm::mshvFull::GroupCount; ++g)
        {
          Item it;
          QStringList lines;
          int total = 0, different = 0;
          for (auto const& c : res.changes)
            {
              if (c.group != g) continue;
              ++total;
              bool changed = false;
              for (auto i = c.nbm.constBegin (); i != c.nbm.constEnd (); ++i)
                {
                  auto const now = settings->value (i.key ());
                  if (!now.isValid () || now.toString () != i.value ().toString ()) changed = true;
                  it.pending[i.key ()] = i.value ();
                }
              if (changed) ++different;
              lines << QString {"%1%2 = %3"}.arg (changed ? QString {"• "} : QString {"   "}, c.mshvKey, c.mshvText);
            }
          if (!total) continue;
          it.label = "MSHV: " + groupName[g];
          it.newText = nbm::SettingsImportDialog::tr ("%n setting(s)", nullptr, total);
          it.oldText = different ? nbm::SettingsImportDialog::tr ("%n different", nullptr, different) : it.newText;
          it.detail = lines.join ('\n');
          it.safe = g != nbm::mshvFull::Uncertain;
          it.note = g == nbm::mshvFull::Uncertain
            ? warn (nbm::SettingsImportDialog::tr ("meaning not verified: tick it only if you are sure"))
            : nbm::SettingsImportDialog::tr ("used from the next start of NBMODES");
          spectrumStartNote (it, settings);   // voce 483
          L.items << it;
        }
      auto const offsets = [&] {nbm::MshvSettings ms; ms.values = values; return ms.transverterOffsets ();} ();
      if (!offsets.isEmpty ())
        {
          Item it;
          it.label = nbm::SettingsImportDialog::tr ("MSHV transverter offsets");
          it.newText = QString::number (offsets.size ());
          it.importable = false;
          QStringList lines;
          for (auto o = offsets.constBegin (); o != offsets.constEnd (); ++o) lines << o.key () + ": " + o.value () + " Hz";
          it.detail = lines.join ('\n');
          it.note = warn (nbm::SettingsImportDialog::tr ("set them by hand in Settings › Frequencies › Station information"));
          L.items << it;
        }
      if (!res.skipped.isEmpty ())
        {
          Item it;
          it.label = nbm::SettingsImportDialog::tr ("MSHV values not taken by NBMODES");
          it.newText = QString::number (res.skipped.size ());
          it.importable = false;
          it.detail = res.skipped.join ('\n');
          it.note = nbm::SettingsImportDialog::tr ("not imported, NBMODES keeps its own (MSK144 F Tol always starts from 500 Hz)");
          L.items << it;
        }
      if (!res.unavailable.isEmpty ())
        {
          Item it;
          it.label = nbm::SettingsImportDialog::tr ("MSHV settings not yet in NBMODES");
          it.newText = QString::number (res.unavailable.size ());
          it.importable = false;
          it.detail = res.unavailable.join ('\n');
          LOG_INFO ("Importazione impostazioni MSHV, senza equivalente: " << res.unavailable.join (", "));   // voce 688
          it.note = nbm::SettingsImportDialog::tr ("not imported: NBMODES has no such function yet (list in the tooltip)");
          L.items << it;
        }
      LOG_INFO ("Importazione impostazioni MSHV: " << values.size () << " chiavi, " << res.changes.size () << " con equivalente, "
                << res.skipped.size () << " non prese, " << res.unavailable.size () << " senza equivalente, "
                << res.never.size () << " mai importate");
    }
    {
      Item it;
      it.label = nbm::SettingsImportDialog::tr ("Window positions, momentary values, log passwords and keys");
      it.importable = false;
      it.note = nbm::SettingsImportDialog::tr ("never imported");
      L.items << it;
    }
    return L;
  }

  // copia di sicurezza dell'ini di NBMODES prima di qualunque cambiamento
  bool keepOwnCopy (QWidget * parent, QSettings * settings, QString const& backupDir)
  {
    settings->sync ();
    auto const own = settings->fileName ();
    auto const ownCopy = QDir {backupDir}.absoluteFilePath (QFileInfo {own}.fileName () + ".bak");
    if (QDir {}.mkpath (backupDir) && (QFile::exists (ownCopy) || QFile::copy (own, ownCopy))) return true;
    QMessageBox::warning (parent, nbm::SettingsImportDialog::tr ("Import settings from WSJT-X / JTDX / MSHV"),
                          nbm::SettingsImportDialog::tr ("Could not save a copy of the NBMODES settings to %1: nothing has been imported.")
                          .arg (QDir::toNativeSeparators (backupDir)));
    LOG_INFO ("Importazione impostazioni: copia di " << own << " non riuscita, nulla importato");
    return false;
  }

  // IC8TEM-Claude (31/12, voce 882): elenco delle configurazioni di WSJT-X, un profilo completo per ognuna di quelle scelte.
  // Non si cambia profilo: quello in uso resta com'e'
  void configurationsAsProfiles (QWidget * parent, QString const& iniCopy, QString const& backupDir, Configuration & config,
                                 QSettings * settings, MultiSettings & profiles, std::function<void ()> const& saveNow)
  {
    using nbm::SettingsImportDialog;
    using nbm::fullprof::shown;
    auto const title = SettingsImportDialog::tr ("WSJT-X configurations as full profiles");
    QString error;
    auto const entries = nbm::wsjtxProfiles::read (iniCopy, &error);
    if (entries.isEmpty ())
      {
        QMessageBox::warning (parent, title, SettingsImportDialog::tr ("Could not read %1").arg (QDir::toNativeSeparators (iniCopy)) + QStringLiteral ("\n") + error);
        return;
      }
    QDialog d {parent};
    d.setObjectName ("nbmWsjtxProfilesDialog");
    d.setWindowTitle (title);
    auto * v = new QVBoxLayout {&d};
    auto * text = new QLabel {SettingsImportDialog::tr ("Tick the configurations you want: each one becomes a full profile of NBMODES, with its own radio, audio, callsign, "
                                                        "UDP, mode and frequency. Colours, filters and everything else are copied from the profile in use, which does not change."), &d};
    text->setWordWrap (true);
    v->addWidget (text);
    auto * list = new QTreeWidget {&d};
    list->setObjectName ("nbmWsjtxProfilesList");
    list->setRootIsDecorated (false);
    list->setHeaderLabels ({SettingsImportDialog::tr ("Configuration"), SettingsImportDialog::tr ("Callsign"), SettingsImportDialog::tr ("Radio"),
                            SettingsImportDialog::tr ("Sound card input"), SettingsImportDialog::tr ("Note")});
    QStringList rigs;
    for (int i = 0; i < entries.size (); ++i)
      {
        auto const& e = entries[i];
        auto const value = [&e] (char const * k) {return e.values.value (QStringLiteral ("Configuration/") + QLatin1String (k)).toString ().trimmed ();};
        auto const wanted = value ("Rig");
        auto const rig = wanted.isEmpty () ? QString {} : config.nbm_rig_lookup (wanted);
        rigs << rig;
        auto * item = new QTreeWidgetItem {list};
        item->setFlags (Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable);
        item->setCheckState (0, Qt::Unchecked);
        item->setText (0, shown (e.name));
        item->setText (1, value ("MyCall"));
        item->setText (2, wanted);
        item->setText (3, value ("SoundInName"));
        QStringList notes;
        if (e.inUse) notes << SettingsImportDialog::tr ("in use in WSJT-X");
        if (!wanted.isEmpty () && rig.isEmpty ()) notes << warn (SettingsImportDialog::tr ("this model is not in the NBMODES radio list: choose it by hand in Settings › Radio"));
        item->setText (4, notes.join (QStringLiteral (" · ")));
        item->setToolTip (4, item->text (4));
      }
    for (int c = 0; c < 4; ++c) {list->resizeColumnToContents (c); list->setColumnWidth (c, qMin (list->columnWidth (c), 220));}
    v->addWidget (list, 1);
    auto * box = new QDialogButtonBox {&d};
    auto * go = box->addButton (SettingsImportDialog::tr ("Create the profiles"), QDialogButtonBox::AcceptRole);
    go->setObjectName ("nbmWsjtxProfilesCreate");
    go->setEnabled (false);
    box->addButton (QDialogButtonBox::Cancel);
    v->addWidget (box);
    QObject::connect (list, &QTreeWidget::itemChanged, &d, [list, go] {
        bool any {false};
        for (int i = 0; i < list->topLevelItemCount (); ++i) any |= list->topLevelItem (i)->checkState (0) == Qt::Checked;
        go->setEnabled (any);
      });
    QObject::connect (box, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    QObject::connect (box, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    auto * screen = parent ? parent->screen () : QGuiApplication::primaryScreen ();
    auto const avail = screen ? screen->availableGeometry () : QRect {0, 0, 800, 600};
    d.resize (qMin (720, avail.width () * 9 / 10), qMin (360, avail.height () * 9 / 10));
    if (d.exec () != QDialog::Accepted) return;

    if (saveNow) saveNow ();   // la copia parte da com'e' il programma adesso, non dall'ultima chiusura
    if (!keepOwnCopy (parent, settings, backupDir)) return;
    QStringList done, failed;
    for (int i = 0; i < entries.size (); ++i)
      {
        if (list->topLevelItem (i)->checkState (0) != Qt::Checked) continue;
        auto const& e = entries[i];
        auto values = nbm::wsjtxProfiles::overrides (e.values, rigs[i]);
        QString const dataMode {"Configuration/DataMode"};   // qui e non nell'intestazione: e' un tipo di Configuration
        Configuration::DataMode mode;
        if (!rigs[i].isEmpty () && nbm::wsjtxProfiles::enumValue (e.values.value (dataMode), &mode)) values[dataMode] = QVariant::fromValue (mode);
        auto const name = nbm::wsjtxProfiles::freeName (e.name, [&profiles] (QString const& n) {return profiles.name_problem (n).isEmpty ();});
        auto const line = shown (name) == shown (e.name) ? shown (name) : QString {"%1 → %2"}.arg (shown (e.name), shown (name));
        if (profiles.copy_configuration (name, values)) done << line; else failed << line;
      }
    LOG_INFO ("Importazione da WSJT-X: configurazioni diventate profili completi: " << (done.isEmpty () ? QString {"-"} : done.join ("; "))
              << (failed.isEmpty () ? QString {} : "; non riuscite: " + failed.join ("; ")));
    QString message;
    if (!done.isEmpty ())
      message = SettingsImportDialog::tr ("New profiles: %1.\n\nChoose them from the profiles menu (☰ › Profiles). The first time, check the radio and the PTT "
                                          "in Settings before transmitting.").arg (done.join (QStringLiteral ("; ")));
    if (!failed.isEmpty ())
      message += (message.isEmpty () ? QString {} : QStringLiteral ("\n\n"))
        + SettingsImportDialog::tr ("Could not be saved, nothing changed for: %1").arg (failed.join (QStringLiteral ("; ")));
    message += "\n\n" + SettingsImportDialog::tr ("Copies: %1").arg (QDir::toNativeSeparators (backupDir));
    QMessageBox::information (parent, title, message);
  }
}

namespace nbm
{
  QList<SettingsImportSource> SettingsImportDialog::findSources (QStringList const& configBases, QStringList const& installRoots)
  {
    QList<SettingsImportSource> out;
    QSet<QString> seen;
    auto const bases = configBases.isEmpty () ? defaultConfigBases () : configBases;
    wsjtLike ("WSJT-X", bases, out, seen);   // anche WSJT-X Improved
    wsjtLike ("JTDX", bases, out, seen);
    mshvDirs (installRoots.isEmpty () ? defaultInstallRoots () : installRoots, out, seen);
    return out;
  }

  QString SettingsImportDialog::foundText (QList<SettingsImportSource> const& sources)
  {
    QStringList programs;
    QMap<QString, int> count;
    for (auto const& s : sources)
      {
        if (!count.contains (s.program)) programs << s.program;
        ++count[s.program];
      }
    QStringList out;
    for (auto const& p : programs)
      out << (count[p] > 1 ? tr ("%1 (%2 configurations)").arg (p).arg (count[p]) : p);
    return out.join (", ");
  }

  QString SettingsImportDialog::writeParseCopy (QString const& iniCopy, QStringList const& keys, QString * err)
  {
    return filterIni (iniCopy, keys, err).parsePath;
  }

  bool SettingsImportDialog::run (QWidget * parent, Configuration & config, QSettings * settings, bool firstRun,
                                  MultiSettings * profiles, std::function<void ()> const& saveNow)
  {
    if (!settings) return false;
    auto sources = findSources ();
    auto const backupDir = config.writeable_data_dir ()
      .absoluteFilePath ("import-impostazioni-" + QDateTime::currentDateTime ().toString ("yyyyMMdd-HHmmss"));
    LOG_INFO ("Importazione impostazioni: trovati " << sources.size () << " file/cartelle di altri programmi");

    QDialog dlg {parent};
    dlg.setWindowTitle (tr ("Import settings from WSJT-X / JTDX / MSHV"));
    auto * v = new QVBoxLayout {&dlg};
    auto * title = new QLabel {QString {"⇪ "} + tr ("Import settings from WSJT-X / JTDX / MSHV"), &dlg};
    title->setObjectName ("nbmCardTitle");
    v->addWidget (title);
    auto * srcRow = new QHBoxLayout;
    auto * combo = new QComboBox {&dlg};
    combo->setSizeAdjustPolicy (QComboBox::AdjustToMinimumContentsLengthWithIcon);
    combo->setMinimumContentsLength (30);
    auto * bFile = new QPushButton {tr ("Other .ini file…"), &dlg};
    auto * bFolder = new QPushButton {tr ("MSHV folder…"), &dlg};
    srcRow->addWidget (combo, 1);
    srcRow->addWidget (bFile);
    srcRow->addWidget (bFolder);
    v->addLayout (srcRow);
    auto * info = new QLabel {&dlg};
    info->setObjectName ("nbmMuted");
    info->setWordWrap (true);
    info->setTextInteractionFlags (Qt::TextSelectableByMouse);
    v->addWidget (info);
    auto * table = new QTableWidget {0, 4, &dlg};
    table->setHorizontalHeaderLabels ({tr ("Parameter"), tr ("NBMODES now"), tr ("Imported"), tr ("Note")});
    table->verticalHeader ()->hide ();
    table->setSelectionMode (QAbstractItemView::NoSelection);
    table->setEditTriggers (QAbstractItemView::NoEditTriggers);
    table->setWordWrap (true);
    // voce 645, revisione: contate una volta sola, prima di mostrare la finestra, le altezze tagliavano le note lunghe al primo rigo
    table->verticalHeader ()->setSectionResizeMode (QHeaderView::ResizeToContents);
    table->horizontalHeader ()->setSectionResizeMode (QHeaderView::Interactive);
    table->horizontalHeader ()->setStretchLastSection (true);
    v->addWidget (table, 1);
    auto * bottom = new QLabel {tr ("The files of the other program are only read: a copy is kept in %1. Before anything changes, the NBMODES settings are copied there too. Nothing is deleted. Nothing is ticked unless it is safe and different; the values are only saved when you press OK in Settings.")
                                .arg (QDir::toNativeSeparators (backupDir)), &dlg};
    bottom->setObjectName ("nbmMuted");
    bottom->setWordWrap (true);
    bottom->setTextInteractionFlags (Qt::TextSelectableByMouse);
    v->addWidget (bottom);
    auto * buttons = new QDialogButtonBox {&dlg};
    auto * bImport = buttons->addButton (tr ("Import selected"), QDialogButtonBox::AcceptRole);
    auto * bProfiles = buttons->addButton (tr ("Configurations as profiles…"), QDialogButtonBox::ActionRole);   // voce 882
    bProfiles->setObjectName ("nbmImportConfigurations");
    bProfiles->setAutoDefault (false);
    bProfiles->hide ();
    buttons->addButton (QDialogButtonBox::Cancel);
    QObject::connect (buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect (buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    v->addWidget (buttons);

    Loaded current;
    auto fill = [&] {
        table->setRowCount (0);
        bool any {false};
        QColor const orange {"#d9822b"};
        auto const grey = dlg.palette ().color (QPalette::Disabled, QPalette::Text);
        for (int i = 0; i < current.items.size (); ++i)
          {
            auto const& it = current.items[i];
            table->insertRow (i);
            auto * c0 = new QTableWidgetItem {it.label};
            Qt::ItemFlags f = Qt::ItemIsEnabled;
            if (it.importable && !it.same ())
              {
                f |= Qt::ItemIsUserCheckable;
                c0->setCheckState (it.safe ? Qt::Checked : Qt::Unchecked);
                any = true;
              }
            c0->setFlags (f);
            c0->setData (Qt::UserRole, i);
            auto * c1 = new QTableWidgetItem {it.oldText};
            auto * c2 = new QTableWidgetItem {it.newText};
            auto const same = nbm::SettingsImportDialog::tr ("same value") + (it.advice.isEmpty () ? QString {} : QStringLiteral (" · ") + it.advice);
            auto * c3 = new QTableWidgetItem {it.same () ? same : it.note};
            for (auto * c : {c1, c2, c3}) c->setFlags (Qt::ItemIsEnabled);
            if (!it.detail.isEmpty ()) for (auto * c : {c0, c1, c2, c3}) c->setToolTip (nbm::shortDetail (it.detail));   // voci 122 e 688
            if (it.same ()) for (auto * c : {c0, c1, c2, c3}) c->setForeground (grey);
            if (it.same () ? !it.advice.isEmpty () : !it.importable || it.note.startsWith (QString {"⚠"})) c3->setForeground (orange);
            table->setItem (i, 0, c0);
            table->setItem (i, 1, c1);
            table->setItem (i, 2, c2);
            table->setItem (i, 3, c3);
          }
        table->resizeColumnsToContents ();
        for (int c = 0; c < 3; ++c) table->setColumnWidth (c, qMin (table->columnWidth (c), 200));
        table->resizeRowsToContents ();
        bImport->setEnabled (any);
      };
    auto load = [&] (int index) {
        current = Loaded {};
        bProfiles->hide ();
        if (index < 0 || index >= sources.size ())
          {
            info->setText (sources.isEmpty () ? tr ("No WSJT-X, JTDX or MSHV settings found on this computer: choose a file or a folder.") : QString {});
            fill ();
            return;
          }
        auto const& src = sources[index];
        current = src.mshv ? loadMshv (src, backupDir, config, settings) : loadWsjt (src, backupDir, config, settings);
        if (!current.error.isEmpty ())
          {
            info->setText (warn (current.error));
            LOG_INFO ("Importazione impostazioni: " << current.error);
          }
        else
          {
            info->setText (tr ("%1: %2\nValues are read from the file as %3 last saved it: if %3 is open now, close it first to get the latest values.")
                           .arg (current.label, QDir::toNativeSeparators (current.file), current.program));
            LOG_INFO ("Importazione impostazioni: letto " << current.file << " (sola lettura, copia in " << current.copy << ")");
          }
        bProfiles->setVisible (profiles && current.error.isEmpty () && src.program == QLatin1String ("WSJT-X"));
        fill ();
      };
    QObject::connect (bProfiles, &QPushButton::clicked, &dlg, [&] {
        configurationsAsProfiles (&dlg, current.copy, backupDir, config, settings, *profiles, saveNow);
      });
    auto addSource = [&] (SettingsImportSource const& s) {
        sources << s;
        combo->addItem (QString {"%1 — %2"}.arg (s.label, QDir::toNativeSeparators (s.path)));
        combo->setCurrentIndex (combo->count () - 1);
      };
    for (auto const& s : sources) combo->addItem (QString {"%1 — %2"}.arg (s.label, QDir::toNativeSeparators (s.path)));
    QObject::connect (combo, QOverload<int>::of (&QComboBox::currentIndexChanged), &dlg, [&] (int i) {load (i);});
    QObject::connect (bFile, &QPushButton::clicked, &dlg, [&] {
        auto const f = QFileDialog::getOpenFileName (&dlg, tr ("WSJT-X or JTDX settings file"),
                                                     QStandardPaths::writableLocation (QStandardPaths::GenericConfigLocation),
                                                     tr ("Settings (*.ini)"));
        if (f.isEmpty ()) return;
        QFileInfo const fi {f};
        if (fi.fileName ().contains ("NBMODES", Qt::CaseInsensitive))
          {
            QMessageBox::warning (&dlg, dlg.windowTitle (), tr ("This is a settings file of NBMODES itself."));
            return;
          }
        auto const app = fi.fileName ().contains ("JTDX", Qt::CaseInsensitive) ? QString {"JTDX"} : QString {"WSJT-X"};
        addSource ({app, wsjtLabel (app, fi), fi.absoluteFilePath (), false});
      });
    QObject::connect (bFolder, &QPushButton::clicked, &dlg, [&] {
        auto const d = QFileDialog::getExistingDirectory (&dlg, tr ("MSHV folder (the one with settings/ms_settings)"), QDir::homePath ());
        if (d.isEmpty ()) return;
        if (nbm::MshvSettings::settingsFolder (d).isEmpty ())
          {
            QMessageBox::warning (&dlg, dlg.windowTitle (), tr ("No MSHV settings in %1 (settings/ms_settings not found)").arg (QDir::toNativeSeparators (d)));
            return;
          }
        addSource ({"MSHV", QString {"MSHV (%1)"}.arg (QFileInfo {d}.fileName ()), QFileInfo {d}.absoluteFilePath (), true});
      });
    load (combo->currentIndex ());

    // schermi piccoli: mai piu' grande dello spazio disponibile
    auto * screen = parent ? parent->screen () : QGuiApplication::primaryScreen ();
    auto const avail = screen ? screen->availableGeometry () : QRect {0, 0, 800, 600};
    dlg.resize (qMin (760, avail.width () * 9 / 10), qMin (540, avail.height () * 9 / 10));

    if (dlg.exec () != QDialog::Accepted)
      {
        LOG_INFO ("Importazione impostazioni: annullata, nulla cambiato");
        return false;
      }
    QList<int> chosen;
    QStringList notChosen;
    for (int r = 0; r < table->rowCount (); ++r)
      {
        auto const * c0 = table->item (r, 0);
        if (!c0) continue;
        int const i = c0->data (Qt::UserRole).toInt ();
        if (!(c0->flags () & Qt::ItemIsUserCheckable)) continue;
        if (c0->checkState () == Qt::Checked) chosen << i;
        else notChosen << current.items[i].label;
      }
    if (chosen.isEmpty ())
      {
        QMessageBox::information (parent, dlg.windowTitle (), tr ("Nothing selected: nothing has been changed."));
        LOG_INFO ("Importazione impostazioni: nessuna voce scelta, nulla cambiato");
        return false;
      }

    // copia di sicurezza dell'ini di NBMODES prima di qualunque cambiamento
    if (!keepOwnCopy (parent, settings, backupDir)) return false;

    // IC8TEM-Claude (4/12, import impostazioni): i valori ancora in attesa da un'importazione
    // precedente (primo avvio, pulsante premuto due volte) restano: quelli nuovi si aggiungono sopra
    auto const pending = config.nbm_prefill ();
    QVariantMap prefill;
    QStringList proposed, savedNow, skipped, atRestart, pendingFailed;
    QVariantMap pendingAll;
    QString catPortType, catLine;
    int importedKeys = 0, pendingKeys = 0;   // voce 465: per la riga di riepilogo nel registro
    for (int i : chosen)
      {
        auto const& it = current.items[i];
        importedKeys += it.keys;
        if (!it.pending.isEmpty ()) pendingKeys += it.keys;
        auto const line = QString {"%1 %2 -> %3"}.arg (it.label, it.oldText.isEmpty () ? QString {"-"} : it.oldText, it.newText);
        if (!it.prefillKey.isEmpty ())
          {
            prefill[it.prefillKey] = it.prefillValue;
            for (auto e = it.extraPrefill.constBegin (); e != it.extraPrefill.constEnd (); ++e) prefill[e.key ()] = e.value ();
            if (it.prefillKey == "cat_port") {catPortType = it.catPortType; catLine = line;}
            proposed << line;
          }
        if (!it.nbmKey.isEmpty ())
          {
            settings->setValue (it.nbmKey, it.nbmValue);
            savedNow << line;
          }
        // IC8TEM-Claude (10/12, voce 122): gruppi di chiavi JTDX, applicati al prossimo avvio
        if (!it.pending.isEmpty ())
          {
            for (auto p = it.pending.constBegin (); p != it.pending.constEnd (); ++p) pendingAll[p.key ()] = p.value ();
            atRestart << QString {"%1 (%2)"}.arg (it.label, it.newText);
          }
      }
    if (!pendingAll.isEmpty ())
      {
        auto const pendingFile = nbm::importPending::path (config.writeable_data_dir ().absolutePath ());
        if (nbm::importPending::add (pendingFile, pendingAll))
          {
            // copia di cio' che verra' applicato, accanto alle altre copie
            nbm::importPending::add (QDir {backupDir}.absoluteFilePath (nbm::importPending::fileName ()), pendingAll);
            LOG_INFO ("Importazione impostazioni: " << pendingAll.size () << " valori in attesa del riavvio in " << pendingFile
                      << ": " << pendingAll.keys ().join (", "));
          }
        else
          {
            pendingFailed = atRestart;
            atRestart.clear ();
            LOG_INFO ("Importazione impostazioni: impossibile scrivere " << pendingFile << ", valori per il riavvio non salvati");
          }
      }
    // la porta CAT va nel campo del tipo di porta della radio che sara' in uso: se la radio non
    // arriva con questa importazione (o con una in attesa) e quella di NBMODES usa un altro tipo
    // di porta, la COM finirebbe per es. nell'indirizzo TCI: non si importa
    if (prefill.contains ("cat_port"))
      {
        auto const rig = prefill.contains ("rig") ? prefill["rig"].toString ()
          : pending.contains ("rig") ? pending["rig"].toString () : config.rig_name ();
        QString nbmType;
        config.nbm_rig_lookup (rig, &nbmType);
        if (!catPortType.isEmpty () && nbmType != catPortType)
          {
            proposed.removeOne (catLine);
            skipped << catLine;
            prefill.remove ("cat_port");
            LOG_INFO ("Importazione impostazioni: porta CAT non importata, la radio " << rig << " usa un altro tipo di porta ("
                      << nbmType << " invece di " << catPortType << ")");
          }
      }
    LOG_INFO ("Importazione impostazioni da " << current.program << " (" << current.file << "): copie in " << backupDir
              << "; proposte alle Impostazioni (valgono solo con OK): " << (proposed.isEmpty () ? QString {"-"} : proposed.join ("; "))
              << "; salvate subito: " << (savedNow.isEmpty () ? QString {"-"} : savedNow.join ("; "))
              << "; non importate: " << (skipped.isEmpty () ? QString {"-"} : skipped.join ("; "))
              << "; non scelte: " << (notChosen.isEmpty () ? QString {"-"} : notChosen.join (", ")));
    // IC8TEM-Claude (17/12, voce 465, IC8TEM: «studia i colori di jtdx, le impostazioni, così migliori l'import»):
    // una riga sola coi numeri, senza valori (mai password o chiavi nel registro: qui ci sono solo conteggi)
    if (current.sourceKeys > 0)
      {
        if (!pendingFailed.isEmpty ()) importedKeys -= pendingKeys;
        if (!skipped.isEmpty ()) importedKeys -= skipped.size ();   // porta CAT: una chiave
        importedKeys = qBound (0, importedKeys, current.sourceKeys);
        LOG_INFO ("Importazione " << current.program << ": " << current.sourceKeys << " chiavi nel file, "
                  << importedKeys << " importate, " << current.sourceKeys - importedKeys
                  << " ignorate (senza equivalente, mai importate come password e finestre, fuori intervallo o non scelte)");
      }
    if (!prefill.isEmpty ())
      {
        auto merged = pending;
        for (auto p = prefill.constBegin (); p != prefill.constEnd (); ++p) merged[p.key ()] = p.value ();
        config.nbm_set_prefill (merged);
        if (!pending.isEmpty ())
          LOG_INFO ("Importazione impostazioni: aggiunte ai valori gia' in attesa, in tutto: " << merged.keys ().join (", "));
      }

    QString msg;
    if (!prefill.isEmpty ())
      msg = firstRun ? tr ("The chosen values will be filled in Settings: press \"Open settings\", check them and press OK to keep them (Cancel or \"Later\" discards them).\nThe radio is reconnected when you press OK: check the PTT before transmitting.")
        : tr ("Settings opens now with the chosen values filled in: check them and press OK to keep them (Cancel discards them).\nThe radio is reconnected when you press OK: check the PTT before transmitting.");
    if (!skipped.isEmpty ())
      msg += (msg.isEmpty () ? QString {} : QString {"\n\n"})
        + tr ("Not imported, the NBMODES radio uses another kind of port (choose the radio model first): %1").arg (skipped.join ("; "));
    if (!savedNow.isEmpty ())
      msg += (msg.isEmpty () ? QString {} : QString {"\n\n"})
        + tr ("Saved at once, used from the next start of NBMODES: %1").arg (savedNow.join ("; "));
    // IC8TEM-Claude (10/12, voce 122)
    if (!atRestart.isEmpty ())
      msg += (msg.isEmpty () ? QString {} : QString {"\n\n"})
        + tr ("Set aside for the next start of NBMODES (close and reopen NBMODES to use them): %1").arg (atRestart.join ("; "));
    if (!pendingFailed.isEmpty ())
      msg += (msg.isEmpty () ? QString {} : QString {"\n\n"})
        + tr ("Could not be saved, nothing changed for: %1").arg (pendingFailed.join ("; "));
    if (msg.isEmpty ()) msg = tr ("Nothing has been changed.");
    msg += "\n\n" + tr ("Copies: %1").arg (QDir::toNativeSeparators (backupDir));
    QMessageBox::information (parent, dlg.windowTitle (), msg);
    return !prefill.isEmpty ();
  }
}
