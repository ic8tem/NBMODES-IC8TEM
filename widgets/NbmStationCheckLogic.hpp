// NBMODES-IC8TEM - controllo della stazione (GPLv3)
// IC8TEM-Claude (10/12, voce 211, IC8TEM: «si procedi»): «Controllo della stazione» e «Cosa è cambiato?».
// Idea presa da Shack-Doctor di KF0OZX (github.com/BlueKF0OZX/Shack-Doctor): un banco di diagnosi che legge
// soltanto (porte COM, schede audio, altri programmi radio aperti, servizio orario, invio UDP al log) e confronta
// le impostazioni di adesso con quelle di una sessione andata bene. Del progetto originale si e' presa solo
// l'idea: il codice qui e' scritto da zero in C++/Qt per NBMODES.
//
// Qui solo le decisioni, senza Windows e senza widget: dati gia' raccolti -> righe verde/giallo/rosso con un
// rimedio breve. Le prova test_nbm_station_check. La raccolta (che legge soltanto) e la finestra sono in
// widgets/NbmStationCheck.cpp.
//
// Regola ferma: nessuna password ne' chiave. Si leggono e si salvano solo le chiavi dell'elenco fingerprintKeys
// (radio, porte, audio, UDP), mai il nominativo, mai le credenziali di LoTW/QRZ/ClubLog/HamQTH/Icom LAN.
#ifndef NBM_STATION_CHECK_LOGIC_HPP
#define NBM_STATION_CHECK_LOGIC_HPP

#include <QCoreApplication>
#include <QHostAddress>
#include <QMap>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QVector>
#include <algorithm>
#include <cmath>

namespace nbm
{
  namespace station
  {
    enum class Level {Ok, Info, Warn, Bad};   // verde, grigio, giallo, rosso

    enum class Area {Radio, Audio, Programs, Clock, Udp, Changes};

    struct Item
    {
      Level level;
      Area area;
      QString text;     // cosa si e' visto
      QString remedy;   // cosa fare (vuoto se non serve)
    };

    using Fields = QMap<QString, QString>;   // chiave del .ini («Configuration/CATSerialPort») -> valore in testo

    // le sole chiavi lette dal .ini e salvate nell'impronta (ordine = ordine di visualizzazione)
    inline QStringList const& fingerprintKeys ()
    {
      static QStringList const keys {
        QStringLiteral ("MultiSettings/CurrentName"),
        QStringLiteral ("Configuration/Rig"),
        QStringLiteral ("Configuration/CATSerialPort"),
        QStringLiteral ("Configuration/CATSerialRate"),
        QStringLiteral ("Configuration/CATDataBits"),
        QStringLiteral ("Configuration/CATStopBits"),
        QStringLiteral ("Configuration/CATHandshake"),
        QStringLiteral ("Configuration/CATForceDTR"),
        QStringLiteral ("Configuration/CATForceRTS"),
        QStringLiteral ("Configuration/CATNetworkPort"),
        QStringLiteral ("Configuration/CATUSBPort"),
        QStringLiteral ("Configuration/CATTCIPort"),
        QStringLiteral ("Configuration/PTTMethod"),
        QStringLiteral ("Configuration/PTTport"),
        QStringLiteral ("Configuration/SplitMode"),
        QStringLiteral ("Configuration/TXAudioSource"),
        QStringLiteral ("Configuration/Polling"),
        QStringLiteral ("Configuration/SoundInName"),
        QStringLiteral ("Configuration/AudioInputChannel"),
        QStringLiteral ("Configuration/SoundOutName"),
        QStringLiteral ("Configuration/AudioOutputChannel"),
        QStringLiteral ("Configuration/TCIAudio"),
        QStringLiteral ("Configuration/TCIAudioTX"),
        QStringLiteral ("Configuration/UDPServer"),
        QStringLiteral ("Configuration/UDPServerPort"),
        QStringLiteral ("Configuration/UDPInterface"),
        QStringLiteral ("Configuration/UDPTTL"),
        QStringLiteral ("Configuration/AcceptUDPRequests"),
        QStringLiteral ("Configuration/N1MMServer"),
        QStringLiteral ("Configuration/N1MMServerPort"),
        QStringLiteral ("Configuration/BroadcastToN1MM")};
      return keys;
    }

    // seconda difesa: una chiave che sa di credenziale non passa mai, anche se qualcuno la mettesse nell'elenco
    inline bool secretLike (QString const& key)
    {
      auto const k = key.toLower ();
      for (auto const * s : {"pass", "pwd", "secret", "token", "apikey", "api_key", "api-key", "credential", "login"})
        if (k.contains (QLatin1String {s})) return true;
      return false;
    }

    inline bool allowed (QString const& key)
    {
      return fingerprintKeys ().contains (key) && !secretLike (key);
    }

    // tiene solo le chiavi ammesse (per l'impronta salvata e per quella letta)
    inline Fields onlyAllowed (Fields const& in)
    {
      Fields out;
      for (auto it = in.cbegin (); it != in.cend (); ++it)
        if (allowed (it.key ())) out.insert (it.key (), it.value ().trimmed ());
      return out;
    }

    // ---- «Cosa è cambiato?» ----
    struct Change
    {
      QString key;
      QString before;
      QString after;
    };

    // differenze nell'ordine di fingerprintKeys; una chiave che manca vale ""
    inline QVector<Change> compare (Fields const& saved, Fields const& now)
    {
      QVector<Change> out;
      for (auto const& k : fingerprintKeys ())
        {
          if (secretLike (k)) continue;
          auto const a = saved.value (k).trimmed ();
          auto const b = now.value (k).trimmed ();
          if (a != b) out.push_back ({k, a, b});
        }
      return out;
    }

    // nome leggibile di una chiave
    inline QString label (QString const& key)
    {
      auto const k = key.section (QLatin1Char {'/'}, -1);
      auto tr = [] (char const * s) {return QCoreApplication::translate ("NbmStationCheck", s);};
      if (k == QLatin1String {"CurrentName"}) return tr ("Configuration in use");
      if (k == QLatin1String {"Rig"}) return tr ("Radio");
      if (k == QLatin1String {"CATSerialPort"}) return tr ("CAT serial port");
      if (k == QLatin1String {"CATSerialRate"}) return tr ("CAT speed (baud)");
      if (k == QLatin1String {"CATDataBits"}) return tr ("CAT data bits");
      if (k == QLatin1String {"CATStopBits"}) return tr ("CAT stop bits");
      if (k == QLatin1String {"CATHandshake"}) return tr ("CAT handshake");
      if (k == QLatin1String {"CATForceDTR"}) return tr ("CAT force DTR");
      if (k == QLatin1String {"CATForceRTS"}) return tr ("CAT force RTS");
      if (k == QLatin1String {"CATNetworkPort"}) return tr ("CAT network address");
      if (k == QLatin1String {"CATUSBPort"}) return tr ("CAT USB device");
      if (k == QLatin1String {"CATTCIPort"}) return tr ("TCI address");
      if (k == QLatin1String {"PTTMethod"}) return tr ("PTT method");
      if (k == QLatin1String {"PTTport"}) return tr ("PTT port");
      if (k == QLatin1String {"SplitMode"}) return tr ("Split operation");
      if (k == QLatin1String {"TXAudioSource"}) return tr ("TX audio source");
      if (k == QLatin1String {"Polling"}) return tr ("CAT polling interval");
      if (k == QLatin1String {"SoundInName"}) return tr ("Audio input");
      if (k == QLatin1String {"AudioInputChannel"}) return tr ("Audio input channel");
      if (k == QLatin1String {"SoundOutName"}) return tr ("Audio output");
      if (k == QLatin1String {"AudioOutputChannel"}) return tr ("Audio output channel");
      if (k == QLatin1String {"TCIAudio"}) return tr ("TCI audio (RX)");
      if (k == QLatin1String {"TCIAudioTX"}) return tr ("TCI audio (TX)");
      if (k == QLatin1String {"UDPServer"}) return tr ("UDP server");
      if (k == QLatin1String {"UDPServerPort"}) return tr ("UDP server port");
      if (k == QLatin1String {"UDPInterface"}) return tr ("UDP interfaces (multicast)");
      if (k == QLatin1String {"UDPTTL"}) return tr ("UDP TTL (multicast)");
      if (k == QLatin1String {"AcceptUDPRequests"}) return tr ("Accept UDP requests");
      if (k == QLatin1String {"N1MMServer"}) return tr ("N1MM server");
      if (k == QLatin1String {"N1MMServerPort"}) return tr ("N1MM server port");
      if (k == QLatin1String {"BroadcastToN1MM"}) return tr ("Send to N1MM");
      return k;
    }

    // valori delle enumerazioni come li scrive Qt («PTT_method_DTR») resi brevi («DTR»)
    inline QString prettyValue (QString v)
    {
      for (auto const * p : {"PTT_method_", "TX_audio_source_", "split_mode_", "handshake_"})
        if (v.startsWith (QLatin1String {p})) return v.mid (int (qstrlen (p)));
      return v;
    }

    // gruppo dell'impronta di una configurazione nel file di riferimento. IC8TEM-Claude (11/12, revisione voce 211):
    // una per configurazione, altrimenti passando da «HF» a «QO-100» tutto risultava cambiato. Il nome va in
    // esadecimale (puo' contenere «/» e altri caratteri che QSettings tratta a parte); vuoto = configurazione di serie.
    inline QString referenceGroup (QString const& config)
    {
      auto const c = config.trimmed ();
      return c.isEmpty () ? QStringLiteral ("Reference")
                          : QStringLiteral ("Reference-") + QString::fromLatin1 (c.toUtf8 ().toHex ());
    }

    // ---- radio: di che tipo e' il collegamento CAT ----
    // Unknown: tipo non noto e indizi in conflitto (fuori dal programma, radio Hamlib con sia una COM sia un
    // indirizzo di rete nel .ini): meglio «non so» che un rosso falso
    enum class Cat {None, Serial, Network, Usb, Tci, OmniRig, Unknown};

    // portType: quello di TransceiverFactory::CAT_port_type (0 none, 1 serial, 2 network, 3 usb, 4 tci), -1 se
    // non noto. Il nome della radio decide per OmniRig e TCI (la COM la tiene OmniRig, il TCI va in rete).
    inline Cat catKind (QString const& rig, int portType, QString const& serialPort, QString const& networkPort)
    {
      auto const r = rig.trimmed ();
      if (r.isEmpty () || r.compare (QLatin1String {"None"}, Qt::CaseInsensitive) == 0) return Cat::None;
      if (r.startsWith (QLatin1String {"OmniRig"}, Qt::CaseInsensitive)) return Cat::OmniRig;
      if (r.contains (QLatin1String {"TCI"})) return Cat::Tci;
      switch (portType)
        {
        case 0: return Cat::None;
        case 1: return Cat::Serial;
        case 2: return Cat::Network;
        case 3: return Cat::Usb;
        case 4: return Cat::Tci;
        default: break;
        }
      // tipo non noto: si va per indizi. IC8TEM-Claude (11/12, revisione voce 211): anche le radio non Hamlib di
      // TransceiverFactory (Icom LAN, HRD, Commander), che nel .ini lasciano la COM della radio usata prima
      // (Configuration la conserva): senza questo, «Icom LAN» con COM3 rimasta dava rosso «COM3 non esiste».
      if (r.contains (QLatin1String {"NET rigctl"}) || r.startsWith (QLatin1String {"FLRig"}, Qt::CaseInsensitive)
          || r.startsWith (QLatin1String {"DX Lab"}) || r.startsWith (QLatin1String {"Ham Radio Deluxe"})
          || r.compare (QLatin1String {"Icom LAN"}, Qt::CaseInsensitive) == 0)
        return Cat::Network;
      bool const hasSerial = !serialPort.trimmed ().isEmpty ();
      bool const hasNetwork = !networkPort.trimmed ().isEmpty ();
      if (!hasSerial && hasNetwork) return Cat::Network;
      if (hasSerial && hasNetwork) return Cat::Unknown;
      return Cat::Serial;
    }

    // «\\.\COM12» e «com12» sono la stessa porta di «COM12»
    inline QString normPort (QString p)
    {
      p = p.trimmed ();
      if (p.startsWith (QLatin1String {"\\\\.\\"})) p = p.mid (4);
      return p.toUpper ();
    }

    inline bool portPresent (QString const& port, QStringList const& present)
    {
      auto const want = normPort (port);
      for (auto const& p : present)
        if (normPort (p) == want) return true;
      return false;
    }

    // nomi delle schede audio: su Windows 7 (WinMM) i nomi possono essere tagliati a 31 caratteri, quindi si accetta
    // anche l'inizio uguale se e' lungo almeno 20 caratteri
    inline bool audioPresent (QString const& name, QStringList const& present)
    {
      auto const want = name.trimmed ();
      for (auto const& p : present)
        {
          auto const have = p.trimmed ();
          if (have.compare (want, Qt::CaseInsensitive) == 0) return true;
          int const n = (std::min) (have.size (), want.size ());
          if (n >= 20 && have.left (n).compare (want.left (n), Qt::CaseInsensitive) == 0) return true;
        }
      return false;
    }

    // ---- altri programmi radio ----
    struct Known
    {
      char const * exe;    // nome del processo, minuscolo
      char const * name;   // nome da mostrare
    };

    inline QVector<Known> const& knownPrograms ()
    {
      static QVector<Known> const list {
        {"wsjtx.exe", "WSJT-X"}, {"jtdx.exe", "JTDX"}, {"mshv.exe", "MSHV"}, {"js8call.exe", "JS8Call"},
        {"fldigi.exe", "fldigi"}, {"flrig.exe", "flrig"}, {"rigctld.exe", "rigctld (Hamlib)"},
        {"omnirig.exe", "OmniRig"}, {"hamradiodeluxe.exe", "Ham Radio Deluxe"}, {"commander.exe", "DXLab Commander"}};
      return list;
    }

    // il programma serve proprio alla radio scelta (es. OmniRig con la radio «OmniRig Rig 1»): niente avviso
    inline bool expectedFor (QString const& exe, QString const& rig)
    {
      auto const e = exe.toLower ();
      if (e == QLatin1String {"omnirig.exe"}) return rig.startsWith (QLatin1String {"OmniRig"}, Qt::CaseInsensitive);
      if (e == QLatin1String {"flrig.exe"}) return rig.startsWith (QLatin1String {"FLRig"}, Qt::CaseInsensitive);
      if (e == QLatin1String {"rigctld.exe"}) return rig.contains (QLatin1String {"NET rigctl"});
      if (e == QLatin1String {"hamradiodeluxe.exe"}) return rig.startsWith (QLatin1String {"Ham Radio Deluxe"});
      if (e == QLatin1String {"commander.exe"}) return rig.startsWith (QLatin1String {"DX Lab"});
      return false;
    }

    // un'altra istanza di NBMODES (nome dato con -r) trovata dal suo file di blocco
    struct OtherInstance
    {
      QString name;         // es. «prova-b» o «IC9700»
      QString catPort;      // porta COM del CAT (vuota se non seriale)
      QString pttPort;      // porta COM del PTT (vuota se non DTR/RTS su una porta sua)
    };

    // ---- tutto quello che la raccolta ha visto ----
    struct Inputs
    {
      bool cfgFound {false};
      Fields cfg;                       // solo chiavi ammesse
      int catPortType {-1};             // da TransceiverFactory, -1 non noto
      bool portsKnown {false};
      QStringList ports;                // porte COM presenti
      bool audioKnown {false};
      QStringList audioIn, audioOut;    // schede audio presenti
      bool processesKnown {false};
      QStringList processes;            // nomi dei processi (minuscoli), esclusa questa istanza
      QVector<OtherInstance> others;    // altre istanze NBMODES aperte
      bool sameNameRunning {false};     // questa stessa istanza e' gia' aperta (solo con --check)
      int timeService {-1};             // servizio Ora di Windows: 1 attivo, 0 fermo, -1 non letto
      QString timeType;                 // W32Time\Parameters\Type (NTP, NT5DS, AllSync, NoSync), "" non letto
      bool ntpValid {false};            // scarto misurato da NBMODES (solo con il programma aperto)
      double ntpOffset {0.};            // secondi, positivo = PC avanti
    };

    inline QString tr (char const * s) {return QCoreApplication::translate ("NbmStationCheck", s);}

    // porte COM che questa configurazione apre davvero (CAT seriale, PTT su una porta sua)
    inline QString pttMethod (Fields const& cfg)
    {
      auto const m = cfg.value (QStringLiteral ("Configuration/PTTMethod"));
      if (m.endsWith (QLatin1String {"DTR"}, Qt::CaseInsensitive)) return QStringLiteral ("DTR");
      if (m.endsWith (QLatin1String {"RTS"}, Qt::CaseInsensitive)) return QStringLiteral ("RTS");
      if (m.endsWith (QLatin1String {"CAT"}, Qt::CaseInsensitive)) return QStringLiteral ("CAT");
      return QStringLiteral ("VOX");
    }

    inline QString catSerialPort (Fields const& cfg, Cat kind)
    {
      return kind == Cat::Serial ? normPort (cfg.value (QStringLiteral ("Configuration/CATSerialPort"))) : QString {};
    }

    // porta del PTT com'e' scritta, «NONE» (valore vecchio) = vuota
    inline QString pttPortRaw (Fields const& cfg)
    {
      auto const p = normPort (cfg.value (QStringLiteral ("Configuration/PTTport")));
      return p == QLatin1String {"NONE"} ? QString {} : p;
    }

    // porta del PTT con DTR/RTS; «CAT» o vuota = la stessa del CAT (quindi niente porta in piu' da controllare)
    inline QString pttSerialPort (Fields const& cfg)
    {
      auto const m = pttMethod (cfg);
      if (m != QLatin1String {"DTR"} && m != QLatin1String {"RTS"}) return {};
      auto const p = pttPortRaw (cfg);
      if (p.isEmpty () || p == QLatin1String {"CAT"}) return {};
      return p;
    }

    // ---- radio e porte ----
    inline void checkRadio (Inputs const& in, QVector<Item>& out)
    {
      auto const& cfg = in.cfg;
      auto const rig = cfg.value (QStringLiteral ("Configuration/Rig"));
      auto const kind = catKind (rig, in.catPortType, cfg.value (QStringLiteral ("Configuration/CATSerialPort")),
                                 cfg.value (QStringLiteral ("Configuration/CATNetworkPort")));
      auto const portList = in.ports.isEmpty () ? tr ("none") : in.ports.join (QStringLiteral (", "));
      switch (kind)
        {
        case Cat::None:
          out.push_back ({Level::Info, Area::Radio, tr ("No radio set (CAT: None): frequency and PTT are not controlled."),
                          tr ("If you want CAT control: Settings › Radio.")});
          break;
        case Cat::OmniRig:
          out.push_back ({Level::Info, Area::Radio, tr ("Radio through OmniRig (%1): the COM port is opened by OmniRig.").arg (rig),
                          tr ("Check the COM port in the OmniRig settings.")});
          break;
        case Cat::Tci:
          out.push_back ({Level::Info, Area::Radio, tr ("Radio through TCI (%1): no COM port is used.").arg (rig), {}});
          break;
        case Cat::Network:
          out.push_back ({Level::Info, Area::Radio, tr ("Radio through the network (%1, %2): no COM port is used.")
                          .arg (rig, cfg.value (QStringLiteral ("Configuration/CATNetworkPort"))), {}});
          break;
        case Cat::Usb:
          out.push_back ({Level::Info, Area::Radio, tr ("Radio through USB (%1): no COM port is used.").arg (rig), {}});
          break;
        case Cat::Unknown:
          out.push_back ({Level::Info, Area::Radio, tr ("Radio %1: the kind of connection (COM port or network) cannot be "
                                                        "told from here.").arg (rig),
                          tr ("Open the check from the program (Help menu) for the full check of the radio.")});
          break;
        case Cat::Serial:
          {
            auto const port = catSerialPort (cfg, kind);
            if (port.isEmpty ())
              out.push_back ({Level::Bad, Area::Radio, tr ("Radio %1: no COM port chosen for CAT.").arg (rig),
                              tr ("Choose the serial port in Settings › Radio.")});
            else if (!in.portsKnown)
              out.push_back ({Level::Info, Area::Radio, tr ("CAT port %1: the list of COM ports could not be read.").arg (port), {}});
            else if (portPresent (port, in.ports))
              out.push_back ({Level::Ok, Area::Radio, tr ("CAT port %1 is present (radio %2).").arg (port, rig), {}});
            else
              out.push_back ({Level::Bad, Area::Radio, tr ("CAT port %1 does not exist (ports present: %2).").arg (port, portList),
                              tr ("Reconnect the USB cable and switch the radio on, or choose the right port in Settings › Radio: "
                                  "on another USB socket Windows may give a different number.")});
            break;
          }
        }

      auto const method = pttMethod (cfg);
      auto const ptt = pttSerialPort (cfg);
      if (method == QLatin1String {"VOX"})
        out.push_back ({Level::Info, Area::Radio, tr ("PTT with VOX."), {}});
      else if (method == QLatin1String {"CAT"})
        {
          if (kind == Cat::None)
            out.push_back ({Level::Bad, Area::Radio, tr ("PTT via CAT but no radio is set."),
                            tr ("Choose the radio in Settings › Radio, or another PTT method.")});
          else
            out.push_back ({Level::Ok, Area::Radio, tr ("PTT via CAT."), {}});
        }
      else if (ptt.isEmpty () && kind == Cat::Serial)
        out.push_back ({Level::Ok, Area::Radio, tr ("PTT with %1 on the CAT port.").arg (method), {}});
      // IC8TEM-Claude (11/12, revisione voce 211): DTR/RTS «sulla porta del CAT» senza una porta seriale del CAT era
      // un verde falso. Vale solo con un programma della radio in mezzo (rigctld, HRD, Commander: PTT indiretto).
      else if (ptt.isEmpty () && kind == Cat::Network && pttPortRaw (cfg) == QLatin1String {"CAT"})
        out.push_back ({Level::Ok, Area::Radio, tr ("PTT with %1 through the radio program.").arg (method), {}});
      else if (ptt.isEmpty () && kind == Cat::Unknown)
        out.push_back ({Level::Info, Area::Radio, tr ("PTT with %1: the port cannot be told from here.").arg (method), {}});
      else if (ptt.isEmpty ())
        out.push_back ({Level::Bad, Area::Radio, tr ("PTT with %1 but there is no COM port for it.").arg (method),
                        tr ("Choose the PTT port in Settings › Radio, or another PTT method.")});
      else if (!in.portsKnown)
        out.push_back ({Level::Info, Area::Radio, tr ("PTT port %1: the list of COM ports could not be read.").arg (ptt), {}});
      else if (portPresent (ptt, in.ports))
        out.push_back ({Level::Ok, Area::Radio, tr ("PTT port %1 (%2) is present.").arg (ptt, method), {}});
      else
        out.push_back ({Level::Bad, Area::Radio, tr ("PTT port %1 (%2) does not exist (ports present: %3).").arg (ptt, method, portList),
                        tr ("Reconnect the PTT interface or choose the right port in Settings › Radio.")});
    }

    // ---- schede audio ----
    inline void checkAudioOne (Inputs const& in, bool input, QVector<Item>& out)
    {
      auto const& cfg = in.cfg;
      auto const name = cfg.value (input ? QStringLiteral ("Configuration/SoundInName") : QStringLiteral ("Configuration/SoundOutName")).trimmed ();
      bool const tci = name == QLatin1String {"TCI audio"}
        || cfg.value (input ? QStringLiteral ("Configuration/TCIAudio") : QStringLiteral ("Configuration/TCIAudioTX")) == QLatin1String {"true"};
      auto const& list = input ? in.audioIn : in.audioOut;
      auto const what = input ? tr ("Audio input") : tr ("Audio output");
      if (tci)
        out.push_back ({Level::Info, Area::Audio, tr ("%1: TCI audio (through the network).").arg (what), {}});
      else if (name.isEmpty ())
        out.push_back ({Level::Bad, Area::Audio, tr ("%1: no sound card chosen.").arg (what),
                        tr ("Choose the sound card of the radio in Settings › Audio.")});
      else if (!in.audioKnown)
        out.push_back ({Level::Info, Area::Audio, tr ("%1 «%2»: the list of sound cards could not be read.").arg (what, name), {}});
      else if (audioPresent (name, list))
        out.push_back ({Level::Ok, Area::Audio, tr ("%1 «%2» is present.").arg (what, name), {}});
      else
        out.push_back ({Level::Bad, Area::Audio, tr ("%1 «%2» is not there.").arg (what, name),
                        tr ("Reconnect the USB sound card (or switch the radio on), or choose it again in Settings › Audio. "
                            "Present: %1.").arg (list.isEmpty () ? tr ("none") : list.join (QStringLiteral ("; ")))});
    }

    // ---- altri programmi radio e altre istanze ----
    inline void checkPrograms (Inputs const& in, QVector<Item>& out)
    {
      auto const& cfg = in.cfg;
      auto const rig = cfg.value (QStringLiteral ("Configuration/Rig"));
      auto const kind = catKind (rig, in.catPortType, cfg.value (QStringLiteral ("Configuration/CATSerialPort")),
                                 cfg.value (QStringLiteral ("Configuration/CATNetworkPort")));
      QStringList mine;
      if (!catSerialPort (cfg, kind).isEmpty ()) mine << catSerialPort (cfg, kind);
      if (!pttSerialPort (cfg).isEmpty ()) mine << pttSerialPort (cfg);
      int before = out.size ();
      if (in.sameNameRunning)
        out.push_back ({Level::Info, Area::Programs, tr ("This instance is already open: the check reads its saved settings."), {}});
      for (auto const& o : in.others)
        {
          QStringList shared;
          for (auto const& p : {normPort (o.catPort), normPort (o.pttPort)})
            if (!p.isEmpty () && mine.contains (p) && !shared.contains (p)) shared << p;
          if (!shared.isEmpty ())
            out.push_back ({Level::Bad, Area::Programs,
                            tr ("The NBMODES instance «%1» is open and uses the same port %2.").arg (o.name, shared.join (QStringLiteral (", "))),
                            tr ("A COM port can be opened by one program only: give each instance its own radio and port, or close one.")});
          else
            out.push_back ({Level::Ok, Area::Programs, tr ("The NBMODES instance «%1» is open, with other ports.").arg (o.name), {}});
        }
      if (in.processesKnown)
        {
          for (auto const& k : knownPrograms ())
            if (in.processes.contains (QLatin1String {k.exe}))
              {
                if (expectedFor (QLatin1String {k.exe}, rig))
                  out.push_back ({Level::Ok, Area::Programs, tr ("%1 is open: it is the CAT link chosen for the radio.").arg (QLatin1String {k.name}), {}});
                else
                  out.push_back ({Level::Warn, Area::Programs, tr ("%1 is open: if it uses the same radio it keeps the COM port busy.").arg (QLatin1String {k.name}),
                                  tr ("Close it, or give it another radio/port (nothing is closed by this check).")});
              }
        }
      else
        out.push_back ({Level::Info, Area::Programs, tr ("The list of running programs could not be read."), {}});
      if (out.size () == before)
        out.push_back ({Level::Ok, Area::Programs, tr ("No other known radio program is open."), {}});
    }

    // ---- orologio ----
    inline void checkClock (Inputs const& in, QVector<Item>& out)
    {
      if (in.ntpValid)
        {
          double const a = std::fabs (in.ntpOffset);
          auto const txt = tr ("PC clock offset measured with NTP: %1 s.").arg (in.ntpOffset, 0, 'f', 2);
          if (a <= 0.5)
            out.push_back ({Level::Ok, Area::Clock, txt, {}});
          else
            out.push_back ({a <= 1.5 ? Level::Warn : Level::Bad, Area::Clock, txt,
                            tr ("Synchronize the clock (Windows: Date and time › Internet time) or use a time "
                                "synchronization program; FT8 wants it within half a second.")});
        }
      if (in.timeType.compare (QLatin1String {"NoSync"}, Qt::CaseInsensitive) == 0)
        out.push_back ({Level::Bad, Area::Clock, tr ("Windows time synchronization is switched off (NoSync)."),
                        tr ("Switch on Internet time in Date and time, or use a time synchronization program.")});
      if (in.timeService == 1)
        out.push_back ({Level::Ok, Area::Clock, tr ("Windows Time service is running."), {}});
      else if (in.timeService == 0)
        out.push_back ({in.ntpValid && std::fabs (in.ntpOffset) <= 0.5 ? Level::Info : Level::Warn, Area::Clock,
                        tr ("Windows Time service is stopped (on Windows 7 it starts by itself about once a week)."),
                        tr ("For FT8 better a program that synchronizes often, or set the service «Windows Time» to "
                            "automatic (services.msc).")});
      else
        out.push_back ({Level::Info, Area::Clock, tr ("The state of the Windows Time service could not be read."), {}});
      if (!in.ntpValid)
        out.push_back ({Level::Info, Area::Clock, tr ("Last synchronization: Windows 7 does not show it without administrator rights; "
                                                       "the clock offset is measured by NBMODES while it is open."), {}});
    }

    // ---- invio UDP ai programmi di log ----
    inline void checkUdp (Inputs const& in, QVector<Item>& out)
    {
      auto const& cfg = in.cfg;
      auto const server = cfg.value (QStringLiteral ("Configuration/UDPServer")).trimmed ();
      bool okPort = false;
      uint const port = cfg.value (QStringLiteral ("Configuration/UDPServerPort")).trimmed ().toUInt (&okPort);
      if (server.isEmpty () || (okPort && port == 0))
        {
          out.push_back ({Level::Info, Area::Udp, tr ("Sending to log programs by UDP is off."),
                          tr ("To use JTAlert, GridTracker or Log4OM: Settings › Reporting › UDP server (usually 127.0.0.1, port 2237).")});
          return;
        }
      if (!okPort || port > 65535)
        {
          out.push_back ({Level::Bad, Area::Udp, tr ("UDP port «%1» is not valid.").arg (cfg.value (QStringLiteral ("Configuration/UDPServerPort"))),
                          tr ("Use a number between 1024 and 65535 (usually 2237).")});
          return;
        }
      QHostAddress const addr {server};
      static QRegularExpression const hostName {QStringLiteral ("^[A-Za-z0-9]([A-Za-z0-9.-]*[A-Za-z0-9])?$")};
      if (addr.isNull () && !hostName.match (server).hasMatch ())
        {
          out.push_back ({Level::Bad, Area::Udp, tr ("UDP server «%1» is not a valid address.").arg (server),
                          tr ("Write an address like 127.0.0.1 (this PC) or 224.0.0.1 (multicast).")});
          return;
        }
      auto const where = QStringLiteral ("%1:%2").arg (server).arg (port);
      if (port < 1024)
        out.push_back ({Level::Warn, Area::Udp, tr ("UDP port %1 is a system port (below 1024).").arg (port),
                        tr ("Use the port of the log program, usually 2237.")});
      else if (addr.isLoopback () || server.compare (QLatin1String {"localhost"}, Qt::CaseInsensitive) == 0)
        out.push_back ({Level::Ok, Area::Udp, tr ("UDP to %1 (this PC).").arg (where), {}});
      else if (addr.isMulticast ())
        {
          if (cfg.value (QStringLiteral ("Configuration/UDPInterface")).trimmed ().isEmpty ())
            out.push_back ({Level::Warn, Area::Udp, tr ("UDP multicast to %1 without a network interface.").arg (where),
                            tr ("Choose the interfaces (at least loopback) in Settings › Reporting.")});
          else
            out.push_back ({Level::Ok, Area::Udp, tr ("UDP multicast to %1: more programs can listen together.").arg (where), {}});
        }
      else
        out.push_back ({Level::Info, Area::Udp, tr ("UDP to another PC (%1).").arg (where),
                        tr ("Check that the firewall of that PC lets the port in.")});
      if (cfg.value (QStringLiteral ("Configuration/BroadcastToN1MM")) == QLatin1String {"true"}
          && cfg.value (QStringLiteral ("Configuration/N1MMServerPort")).trimmed ().toUInt () == port
          && cfg.value (QStringLiteral ("Configuration/N1MMServer")).trimmed () == server)
        out.push_back ({Level::Warn, Area::Udp, tr ("N1MM and the UDP server use the same address and port %1.").arg (where),
                        tr ("Give N1MM its own port (usually 2333).")});
    }

    // ---- tutte le righe del controllo (senza «Cosa è cambiato?») ----
    inline QVector<Item> evaluate (Inputs const& in)
    {
      QVector<Item> out;
      if (!in.cfgFound)
        {
          out.push_back ({Level::Bad, Area::Radio, tr ("Settings not found: this instance has never been started."),
                          tr ("Start NBMODES once with the same --rig-name and fill in Settings.")});
          return out;
        }
      checkRadio (in, out);
      checkAudioOne (in, true, out);
      checkAudioOne (in, false, out);
      checkPrograms (in, out);
      checkClock (in, out);
      checkUdp (in, out);
      return out;
    }

    // ---- righe di «Cosa è cambiato?» ----
    inline QVector<Item> changeItems (bool haveSaved, QString const& savedWhen, QVector<Change> const& changes)
    {
      QVector<Item> out;
      if (!haveSaved)
        {
          out.push_back ({Level::Info, Area::Changes, tr ("No reference saved yet: it is saved when NBMODES is closed normally the first time."),
                          tr ("Or press «Use the current settings as reference» when everything works.")});
          return out;
        }
      if (changes.isEmpty ())
        {
          out.push_back ({Level::Ok, Area::Changes, tr ("No difference from the reference of %1.").arg (savedWhen), {}});
          return out;
        }
      for (auto const& c : changes)
        out.push_back ({Level::Warn, Area::Changes,
                        tr ("%1: was «%2», now «%3» (reference of %4).")
                        .arg (label (c.key), c.before.isEmpty () ? tr ("empty") : prettyValue (c.before),
                              c.after.isEmpty () ? tr ("empty") : prettyValue (c.after), savedWhen),
                        tr ("If the station worked before, this change is the first suspect.")});
      return out;
    }

    inline int count (QVector<Item> const& items, Level l)
    {
      int n = 0;
      for (auto const& i : items) n += i.level == l;
      return n;
    }
  }
}

#endif
