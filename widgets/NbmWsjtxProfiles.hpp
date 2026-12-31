// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (31/12, voce 882, IC8TEM: «configurazioni di WSJT-X importate come profili completi, scelte da un elenco»).
// WSJT-X tiene la configurazione in uso in cima al suo .ini e le altre in [MultiSettings], «<nome>\Configuration\...»: lo stesso
// disegno dei profili completi (NbmFullProfiles.hpp). Un profilo nuovo e' una copia di quello in uso con sopra radio, audio,
// stazione, UDP, modo e frequenza della configurazione scelta. Qui solo lettura della copia e conversione, senza finestre
// (test_nbm_wsjtx_profiles)
#ifndef NBM_WSJTX_PROFILES_HPP__
#define NBM_WSJTX_PROFILES_HPP__

#include <functional>

#include <QByteArray>
#include <QFile>
#include <QList>
#include <QMetaEnum>
#include <QRegularExpression>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>

#include "Transceiver/TransceiverFactory.hpp"
#include "models/IARURegions.hpp"
#include "NbmFullProfiles.hpp"
#include "NbmSettingsImport.hpp"

namespace nbm
{
  namespace wsjtxProfiles
  {
    struct Entry
    {
      QString name;          // come nel .ini («&&»)
      bool inUse {false};    // quella che WSJT-X apre
      QVariantMap values;    // Configuration/..., Common/...
    };

    // che cosa si legge di ogni configurazione: tutto il resto (tipi che NBMODES non conosce compresi) non passa
    inline QStringList stationKeys ()
    {
      return {"MyCall", "MyGrid", "Region", "UDPServer", "UDPServerPort", "PSKReporter", "PromptToLog", "AutoLog", "ContestingOnly"};
    }
    inline QStringList commonKeys () {return {"Mode", "DialFreq"};}

    // legge la copia del .ini di WSJT-X e tiene solo quelle chiavi, in un file accanto alla copia
    inline QList<Entry> read (QString const& iniCopy, QString * error = nullptr)
    {
      QList<Entry> out;
      QFile in {iniCopy};
      if (!in.open (QIODevice::ReadOnly))
        {
          if (error) *error = in.errorString ();
          return out;
        }
      auto const configuration = fullprof::radioKeys () + stationKeys ();
      auto const wanted = [&] (QByteArray const& group, QByteArray const& key) {
          return (group == "Configuration" && configuration.contains (QLatin1String (key)))
            || (group == "Common" && commonKeys ().contains (QLatin1String (key)));
        };
      QByteArray section, configurationRows, commonRows, multiRows;
      while (!in.atEnd ())
        {
          auto const t = in.readLine ().trimmed ();
          if (t.startsWith ('[')) {section = t; continue;}
          auto const eq = t.indexOf ('=');
          if (eq <= 0 || t.startsWith (';') || t.startsWith ('#')) continue;
          auto const key = t.left (eq).trimmed ();
          if (section == "[Configuration]" && wanted ("Configuration", key)) configurationRows += t + '\n';
          else if (section == "[Common]" && wanted ("Common", key)) commonRows += t + '\n';
          else if (section == "[MultiSettings]")
            {
              auto const parts = key.split ('\\');
              if (key == fullprof::kCurrentName || (parts.size () == 3 && wanted (parts[1], parts[2]))) multiRows += t + '\n';
            }
        }
      QFile parse {iniCopy + QStringLiteral (".profili.ini")};
      QByteArray const text {"[Configuration]\n" + configurationRows + "[Common]\n" + commonRows + "[MultiSettings]\n" + multiRows};
      if (!parse.open (QIODevice::WriteOnly | QIODevice::Truncate) || parse.write (text) != text.size ())
        {
          if (error) *error = parse.errorString ();
          return out;
        }
      parse.close ();
      QSettings s {parse.fileName (), QSettings::IniFormat};
      s.setIniCodec ("UTF-8");
      auto const take = [&s] (QString const& name, bool inUse, QString const& prefix) {
          Entry e;
          e.name = name;
          e.inUse = inUse;
          for (auto const * group : {"Configuration/", "Common/"})
            {
              s.beginGroup (prefix + QLatin1String (group).left (int (qstrlen (group)) - 1));
              for (auto const& k : s.childKeys ()) e.values[QLatin1String (group) + k] = s.value (k);
              s.endGroup ();
            }
          return e;
        };
      auto current = fullprof::currentName (s);
      if (current.isEmpty ()) current = QStringLiteral ("Default");
      out << take (current, true, QString {});
      s.beginGroup (QLatin1String (fullprof::kRoot));
      auto const others = s.childGroups ();
      s.endGroup ();
      for (auto const& name : others)
        if (name != current) out << take (name, false, fullprof::groupOf (name) + '/');
      return out;
    }

    // nome del profilo: lo stesso di WSJT-X; se c'e' gia' «WSJT-X Default», poi «WSJT-X Default (2)»...
    // free = il nome (come si mostra) va bene (MultiSettings::name_problem)
    inline QString freeName (QString const& stored, std::function<bool (QString const&)> const& free)
    {
      auto const typed = fullprof::shown (stored).trimmed ();
      if (free (typed)) return fullprof::toStore (typed);
      auto const base = QStringLiteral ("WSJT-X ") + typed;
      auto name = base;
      for (int n = 2; !free (name) && n < 1000; ++n) name = QStringLiteral ("%1 (%2)").arg (base).arg (n);
      return fullprof::toStore (name);
    }

    template<typename E>
    bool enumValue (QVariant const& v, E * out)
    {
      if (!v.isValid () || v.isNull ()) return false;
      if (v.userType () == qMetaTypeId<E> ()) {*out = v.value<E> (); return true;}
      bool ok {false};
      int const n = QMetaEnum::fromType<E> ().keyToValue (v.toString ().trimmed ().toLatin1 ().constData (), &ok);
      if (ok) *out = static_cast<E> (n);
      return ok;
    }

    // Le chiavi da mettere sopra la copia. Un valore non valido (QVariant {}) toglie la chiave: niente deve restare della radio del
    // profilo copiato (Icom LAN, TCI, SDR...). rig = il nome di quella radio nell'elenco di NBMODES, vuoto se non c'e': allora il
    // profilo nasce senza CAT e senza PTT, mai con la radio di un altro
    inline QVariantMap overrides (QVariantMap const& from, QString const& rig)
    {
      QVariantMap out;
      auto const c = [] (char const * k) {return QStringLiteral ("Configuration/") + QLatin1String (k);};
      auto const text = [&] (char const * k) {return from.value (c (k)).toString ().trimmed ();};
      for (auto const& k : fullprof::radioKeys ()) out[QStringLiteral ("Configuration/") + k] = QVariant {};
      out["NBM/Sdr/Enabled"] = false;

      // stazione
      static QRegularExpression const call {"^[A-Z0-9]{1,3}[0-9][A-Z0-9]{0,4}(/[A-Z0-9]{1,4})?$", QRegularExpression::CaseInsensitiveOption};
      if (call.match (text ("MyCall")).hasMatch ()) out[c ("MyCall")] = text ("MyCall").toUpper ();
      if (importGridOk (text ("MyGrid"))) out[c ("MyGrid")] = text ("MyGrid").toUpper ();
      IARURegions::Region region {IARURegions::ALL};
      if (enumValue (from.value (c ("Region")), &region)) out[c ("Region")] = QVariant::fromValue (region);
      for (auto const * k : {"PSKReporter", "PromptToLog", "AutoLog", "ContestingOnly"})
        if (from.contains (c (k))) out[c (k)] = from.value (c (k)).toBool ();
      if (!text ("UDPServer").isEmpty ()) out[c ("UDPServer")] = text ("UDPServer");
      auto const port = from.value (c ("UDPServerPort")).toUInt ();
      if (port > 0 && port < 65536) out[c ("UDPServerPort")] = port;

      // audio: il nome si tiene anche se la scheda adesso e' staccata
      for (auto const * k : {"SoundInName", "SoundOutName", "AudioInputChannel", "AudioOutputChannel"})
        if (!text (k).isEmpty ()) out[c (k)] = text (k);

      // radio
      if (rig.isEmpty ())
        {
          out[c ("Rig")] = QStringLiteral ("None");
          out[c ("PTTMethod")] = QVariant::fromValue (TransceiverFactory::PTT_method_VOX);
        }
      else
        {
          out[c ("Rig")] = rig;
          for (auto const * k : {"CATNetworkPort", "CATTCIPort", "CATUSBPort", "CATSerialPort", "PTTport"})
            if (!text (k).isEmpty ()) out[c (k)] = text (k);
          if (from.value (c ("CATSerialRate")).toInt () > 0) out[c ("CATSerialRate")] = from.value (c ("CATSerialRate")).toInt ();
          // solo l'intervallo: i bit alti di «Polling» sono di NBMODES
          if (int const poll = from.value (c ("Polling")).toInt () & 0x7fff) out[c ("Polling")] = poll;
          for (auto const * k : {"CATForceDTR", "DTR", "CATForceRTS", "RTS"})
            if (from.contains (c (k))) out[c (k)] = from.value (c (k)).toBool ();
          TransceiverFactory::DataBits bits;
          if (enumValue (from.value (c ("CATDataBits")), &bits)) out[c ("CATDataBits")] = QVariant::fromValue (bits);
          TransceiverFactory::StopBits stop;
          if (enumValue (from.value (c ("CATStopBits")), &stop)) out[c ("CATStopBits")] = QVariant::fromValue (stop);
          TransceiverFactory::Handshake hand;
          if (enumValue (from.value (c ("CATHandshake")), &hand)) out[c ("CATHandshake")] = QVariant::fromValue (hand);
          TransceiverFactory::PTTMethod ptt;
          if (enumValue (from.value (c ("PTTMethod")), &ptt)) out[c ("PTTMethod")] = QVariant::fromValue (ptt);
          TransceiverFactory::TXAudioSource source;
          if (enumValue (from.value (c ("TXAudioSource")), &source)) out[c ("TXAudioSource")] = QVariant::fromValue (source);
          TransceiverFactory::SplitMode split;
          if (enumValue (from.value (c ("SplitMode")), &split)) out[c ("SplitMode")] = QVariant::fromValue (split);
        }

      // modo e frequenza dell'ultima volta, solo per i modi che NBMODES ha
      auto const mode = from.value ("Common/Mode").toString ();
      if (QStringList {"FT8", "FT4", "MSK144", "Q65", "JT65"}.contains (mode))
        {
          out["Common/Mode"] = mode;
          if (auto const dial = from.value ("Common/DialFreq").toULongLong ()) out["Common/DialFreq"] = dial;
        }
      return out;
    }
  }
}

#endif
