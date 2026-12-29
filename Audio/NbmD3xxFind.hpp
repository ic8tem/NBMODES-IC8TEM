// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_D3XX_FIND_HPP
#define NBM_D3XX_FIND_HPP
// IC8TEM-Claude (19/12, voce 537, IK0NHT: «quando ho avviato il programma poco fa mi ha ridetto che non li trovava»):
// ricerca della FTD3XX.dll per l'IC-7610 diretto. Prima si cercava solo «FTD3XX» nel percorso di Windows e nella cartella
// di HDSDR; il pacchetto Icom «USB I/Q Package» e' fatto per HDSDR (32 bit) e mette li' una FTD3XX.dll a 32 bit, che
// NBMODES a 64 bit non puo' caricare: usciva «driver non trovato» anche col driver installato. Qui: elenco dei percorsi
// (pure, provato in tests/unit/common/test_nbm_d3xx_find.cpp), lettura del campo Machine dell'intestazione PE per sapere
// se una DLL e' a 32 o a 64 bit prima di caricarla, e i messaggi per l'operatore.
#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QList>
#include <QString>
#include <QStringList>
#include <QSysInfo>
#include <QtGlobal>
#include <functional>

namespace nbm
{
  namespace d3xx
  {
    enum class PeMachine {Missing, NotPe, X86, X64, Arm64, Other};

    // campo Machine dell'intestazione PE: «MZ», a 0x3C la posizione di «PE\0\0», subito dopo Machine (16 bit LE)
    inline PeMachine peMachine (QByteArray const& head)
    {
      auto const u8 = [&] (int i) {return quint32 (quint8 (head.at (i)));};
      if (head.size () < 0x40 || head.at (0) != 'M' || head.at (1) != 'Z') return PeMachine::NotPe;
      quint32 const pe = u8 (0x3c) | u8 (0x3d) << 8 | u8 (0x3e) << 16 | u8 (0x3f) << 24;
      if (pe < 0x40 || pe > quint32 (head.size ()) - 6) return PeMachine::NotPe;
      int const p = int (pe);
      if (head.at (p) != 'P' || head.at (p + 1) != 'E' || head.at (p + 2) != 0 || head.at (p + 3) != 0) return PeMachine::NotPe;
      switch (u8 (p + 4) | u8 (p + 5) << 8)
        {
        case 0x014c: return PeMachine::X86;
        case 0x8664: return PeMachine::X64;
        case 0xaa64: return PeMachine::Arm64;
        default: return PeMachine::Other;
        }
    }

    inline PeMachine peMachineOfFile (QString const& path)
    {
      QFile f {path};
      if (!f.exists ()) return PeMachine::Missing;
      if (!f.open (QIODevice::ReadOnly)) return PeMachine::NotPe;
      // l'intestazione PE sta quasi sempre nei primi 4 KB; il limite tiene corta la lettura anche su un file strano
      return peMachine (f.read (4096));
    }

    inline QString bitsText (PeMachine m)
    {
      switch (m)
        {
        case PeMachine::X86: return QStringLiteral ("32");
        case PeMachine::X64: return QStringLiteral ("64");
        case PeMachine::Arm64: return QStringLiteral ("ARM64");
        default: return QStringLiteral ("?");
        }
    }

    // la «larghezza» del programma che gira: x64 o x86 (non si compila per ARM)
    inline PeMachine processMachine () {return sizeof (void *) == 8 ? PeMachine::X64 : PeMachine::X86;}

    // «File o DLL» (chiave NBM/Sdr/Device, la stessa delle altre sorgenti): spazi e virgolette di «Copia come percorso»
    // di Esplora risorse tolti
    inline QString cleanUserPath (QString const& p)
    {
      auto u = p.trimmed ();
      if (u.size () >= 2 && u.startsWith (QLatin1Char ('"')) && u.endsWith (QLatin1Char ('"'))) u = u.mid (1, u.size () - 2).trimmed ();
      return u;
    }

    // revisione (voce 537): solo un file che si chiama FTD3XX*.dll. Una DLL ExtIO rimasta nel campo (la sorgente ExtIO
    // stessa consiglia di passare all'«IC-7610 diretto») non si carica e non finisce nei messaggi come FTD3XX.dll
    inline bool isFtd3xxName (QString const& path)
    {
      auto const n = QFileInfo {path}.fileName ();
      return n.startsWith (QStringLiteral ("ftd3xx"), Qt::CaseInsensitive) && n.endsWith (QStringLiteral (".dll"), Qt::CaseInsensitive);
    }

    // il campo si guarda sul disco come cartella solo se puo' esserlo: un .wav della sorgente «file», un indirizzo con
    // opzioni («host:porta gain=30») e i percorsi di rete \\server\... no (QFileInfo::isDir su un server spento si
    // ferma per secondi, e intanto la radio non si apre)
    inline bool mayBeDir (QString const& u)
    {
      return !u.isEmpty () && !u.contains (QLatin1Char ('=')) && !u.startsWith (QStringLiteral ("\\\\")) && !u.startsWith (QStringLiteral ("//"))
        && !u.endsWith (QStringLiteral (".wav"), Qt::CaseInsensitive);
    }

    // riga di registro quando «File o DLL» non e' usato (vuoto se e' vuoto o se e' usato)
    inline QString userPathNote (QString const& userPath)
    {
      auto const u = cleanUserPath (userPath);
      if (u.isEmpty ()) return {};
      if (u.endsWith (QStringLiteral (".dll"), Qt::CaseInsensitive))
        return isFtd3xxName (u) ? QString {}
          : QStringLiteral ("FTD3XX: «File o DLL» = %1 ignorato: non e' una FTD3XX.dll (resta forse da un'altra sorgente, per esempio ExtIO)")
              .arg (QDir::toNativeSeparators (u));
      if (mayBeDir (u) && QFileInfo {u}.isDir ()) return {};
      return QStringLiteral ("FTD3XX: «File o DLL» = %1 ignorato: non e' una FTD3XX.dll ne' una cartella").arg (u);
    }

    // Elenco ordinato dei file da provare, senza doppioni (Windows: maiuscole e minuscole uguali).
    //  userPath: dalle Impostazioni («File o DLL»): un file FTD3XX*.dll oppure una cartella; altro (un .wav rimasto
    //            dalla sorgente «file», una DLL ExtIO, un indirizzo) si ignora;
    //  appDir: cartella di nbmodes.exe; systemDir: cartella di sistema di Windows (System32: con NBMODES a 32 bit
    //  Windows la gira da solo su SysWOW64);
    //  programFiles: radici Program Files (64 e 32 bit); in ognuna HDSDR e la cartella del pacchetto FTDI;
    //  extraDirs: cartelle trovate cercando (Icom, FTDI, DriverStore del driver D3XX), nell'ordine dato.
    inline QStringList candidateFiles (QString const& userPath, QString const& appDir, QString const& systemDir,
                                       QStringList const& programFiles, QStringList const& extraDirs)
    {
      QStringList out;
      auto const add = [&] (QString const& p) {
          if (p.trimmed ().isEmpty ()) return;
          auto const c = QDir::cleanPath (QDir::fromNativeSeparators (p.trimmed ()));
          for (auto const& o : out) if (!o.compare (c, Qt::CaseInsensitive)) return;
          out << c;
        };
      auto const inDir = [] (QString const& d) {
          return QDir::cleanPath (QDir::fromNativeSeparators (d.trimmed ())) + QStringLiteral ("/FTD3XX.dll");
        };
      auto const user = cleanUserPath (userPath);
      if (user.endsWith (QStringLiteral (".dll"), Qt::CaseInsensitive)) {if (isFtd3xxName (user)) add (user);}
      else if (mayBeDir (user) && QFileInfo {user}.isDir ()) add (inDir (user));   // unica lettura del disco qui
      if (!appDir.trimmed ().isEmpty ()) add (inDir (appDir));
      if (!systemDir.trimmed ().isEmpty ()) add (inDir (systemDir));
      for (auto const& r : programFiles)
        if (!r.trimmed ().isEmpty ())
          {
            add (inDir (r + QStringLiteral ("/HDSDR")));
            add (inDir (r + QStringLiteral ("/FTDI/D3XX")));
          }
      for (auto const& d : extraDirs) if (!d.trimmed ().isEmpty ()) add (inDir (d));
      return out;
    }

    // cartelle sotto root (fino a depth livelli) che contengono FTD3XX.dll; nameFilters limita il primo livello
    // (es. «Icom*», «FTDI*», «ftdibus3*»): il DriverStore ha centinaia di cartelle e non si scende in tutte
    inline QStringList dirsWithDll (QString const& root, QStringList const& nameFilters, int depth,
                                    QString const& dll = QStringLiteral ("FTD3XX.dll"))
    {
      QStringList out;
      QDir const base {root};
      if (root.trimmed ().isEmpty () || !base.exists ()) return out;
      auto const first = base.entryList (nameFilters, QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
      std::function<void (QString const&, int)> walk = [&] (QString const& dir, int left) {
          if (QFileInfo::exists (dir + QLatin1Char ('/') + dll)) out << dir;
          if (left <= 0) return;
          for (auto const& s : QDir {dir}.entryList (QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
            walk (dir + QLatin1Char ('/') + s, left - 1);
        };
      for (auto const& f : first) walk (base.absoluteFilePath (f), depth - 1);
      return out;
    }

    // esito di un percorso provato, per il registro verboso e per il messaggio finale
    struct Tried
    {
      QString path;
      PeMachine machine {PeMachine::Missing};
      bool loaded {false};
      bool functions {false};
      QString error;                    // revisione: QLibrary::errorString () se non si carica
    };

    inline QString triedLine (Tried const& t)
    {
      QString e;
      if (t.machine == PeMachine::Missing) e = QStringLiteral ("non trovata");
      else if (t.machine == PeMachine::NotPe) e = QStringLiteral ("non e' una DLL leggibile");
      else
        {
          e = QStringLiteral ("%1 bit").arg (bitsText (t.machine));
          if (t.machine == PeMachine::Arm64 || t.machine == PeMachine::Other)
            e = QStringLiteral ("DLL per un altro processore (%1), non adatta a questo NBMODES: saltata").arg (t.machine == PeMachine::Arm64 ? QStringLiteral ("ARM64") : QStringLiteral ("?"));
          else if (t.machine != processMachine ()) e += QStringLiteral (", larghezza sbagliata per questo NBMODES (%1 bit): saltata").arg (bitsText (processMachine ()));
          else if (!t.loaded) e += QStringLiteral (", non caricata (%1)").arg (t.error.isEmpty () ? QStringLiteral ("manca una sua dipendenza o Windows la rifiuta") : t.error);
          else if (!t.functions) e += QStringLiteral (", caricata ma senza le funzioni FT_* del D3XX");
          else e += QStringLiteral (", caricata");
        }
      return QStringLiteral ("FTD3XX: %1 -> %2").arg (QDir::toNativeSeparators (t.path), e);
    }

    // IC8TEM-Claude (22/12, voce 557, note di IK0NHT: «verifica prima quale driver è associato a 0c26:0029»): driver che
    // Windows ha dato alla porta [USB 2] dell'IC-7610, dal nome del servizio (FTDIBUS3 = D3XX classico del pacchetto
    // Icom, WINUSB = driver WinUSB). «usbccgp» e' il contenitore di Windows per i dispositivi a piu' interfacce: non conta
    enum class UsbDriver {Unknown, NotSeen, NoDriver, D3xx, WinUsb, Other};

    inline UsbDriver usbDriverOf (bool present, QStringList const& services)
    {
      if (!present) return UsbDriver::NotSeen;
      bool winUsb = false, other = false;
      for (auto const& s : services)
        {
          if (s.startsWith (QStringLiteral ("ftdibus3"), Qt::CaseInsensitive)) return UsbDriver::D3xx;
          if (!s.compare (QStringLiteral ("winusb"), Qt::CaseInsensitive)) winUsb = true;
          else if (!s.isEmpty () && s.compare (QStringLiteral ("usbccgp"), Qt::CaseInsensitive)) other = true;
        }
      return winUsb ? UsbDriver::WinUsb : other ? UsbDriver::Other : UsbDriver::NoDriver;
    }

    // IC8TEM-Claude (22/12, voce 596, controllo incrociato con la 413): I/Q aperto con la radio ancora spenta (NBMODES la
    // accende dopo). La DLL caricata allora puo' non essere quella del driver che Windows da' alla radio appena arriva: la
    // classica non vede una radio WinUSB e la FTD3XXWU non vede una radio col driver FTDIBUS3. Mentre si aspetta:
    enum class WaitStep {Keep, LoadWu, ClassicMissing};
    inline WaitStep waitStep (UsbDriver d, bool usingWu)
    {
      if (d == UsbDriver::WinUsb && !usingWu) return WaitStep::LoadWu;
      if (d == UsbDriver::D3xx && usingWu) return WaitStep::ClassicMissing;
      return WaitStep::Keep;
    }

    // riga di registro
    inline QString usbDriverLine (UsbDriver d, QString const& services)
    {
      QString e;
      switch (d)
        {
        case UsbDriver::Unknown: e = QStringLiteral ("elenco USB di Windows non leggibile"); break;
        case UsbDriver::NotSeen: e = QStringLiteral ("Windows non la vede (radio spenta o cavo staccato?)"); break;
        case UsbDriver::NoDriver: e = QStringLiteral ("Windows la vede ma non ha un driver"); break;
        case UsbDriver::D3xx: e = QStringLiteral ("driver D3XX classico (serve la FTD3XX.dll)"); break;
        case UsbDriver::WinUsb: e = QStringLiteral ("driver WinUSB (serve la FTD3XXWU.dll)"); break;
        case UsbDriver::Other: e = QStringLiteral ("driver non riconosciuto"); break;
        }
      return QStringLiteral ("IC-7610 diretto: porta [USB 2] (USB 0c26:0029): %1%2").arg (e, services.isEmpty () ? QString {} : QStringLiteral (" [%1]").arg (services));
    }

    // il programma di Icom adatto a questo Windows, non a NBMODES: quello a 32 bit gira anche su Windows a 64
    inline QString icomSetup ()
    {
      return QSysInfo::currentCpuArchitecture () == QLatin1String ("i386") ? QStringLiteral ("setup32.exe") : QStringLiteral ("setup64.exe");
    }

    // messaggio per l'operatore quando la DLL c'e' ma non elenca nessun dispositivo
    // IC8TEM-Claude (29/12, voce 833, foto di IK0XBX): quello del driver mancante era lungo e nel riquadro usciva tagliato
    inline QString noDeviceMessage (UsbDriver d)
    {
      if (d == UsbDriver::NotSeen)
        return QCoreApplication::translate ("nbm::SdrAudioInput", "Windows does not see the IC-7610 on the [USB 2] port: turn the radio on and connect its [USB 2] port directly to a USB 3 port of the PC, without a hub.");
      if (d == UsbDriver::NoDriver)
        return QCoreApplication::translate ("nbm::SdrAudioInput", "the driver of the IC-7610 is missing: turn the radio off, unplug the [USB 2] cable, run %1 in the folder drivers\\icom-ic7610-usb-iq of NBMODES, then plug the cable in again.")
          .arg (icomSetup ());
      return QCoreApplication::translate ("nbm::SdrAudioInput", "no D3XX device: is the IC-7610 connected to the [USB 2] port with a USB 3 cable?");
    }

    // IC8TEM-Claude (22/12, voce 557): Linux e macOS. Prima «File o DLL» non si guardava, la .dylib di macOS non si trovava
    // mai col percorso intero e senza libreria si consigliava il pacchetto Icom, che e' solo per Windows.
    // userPath conta solo se e' un file libftd3xx* o una cartella (la casella e' la stessa delle altre sorgenti)
    inline QStringList unixCandidates (QString const& userPath, QString const& appDir, bool mac)
    {
      QStringList out;
      QString const file = mac ? QStringLiteral ("libftd3xx.dylib") : QStringLiteral ("libftd3xx.so");
      auto const user = cleanUserPath (userPath);
      if (QFileInfo {user}.fileName ().startsWith (QStringLiteral ("libftd3xx"), Qt::CaseInsensitive)) out << user;
      else if (mayBeDir (user) && QFileInfo {user}.isDir ()) out << QDir::cleanPath (user) + QLatin1Char ('/') + file;
      out << QStringLiteral ("ftd3xx") << QStringLiteral ("/usr/local/lib/") + file;
      if (mac) out << QStringLiteral ("/opt/homebrew/lib/") + file;
      else out << QStringLiteral ("/usr/lib/") + file << appDir + QStringLiteral ("/../lib/") + file;
      return out;
    }

    inline QString unixMissingMessage (bool mac)
    {
      return QCoreApplication::translate ("nbm::SdrAudioInput", "FTDI D3XX library not found: download it for this system from the FTDI site (D3XX Drivers page) and copy %1 into /usr/local/lib, or choose its path in File or DLL of the SDR receive source.")
        .arg (mac ? QStringLiteral ("libftd3xx.dylib") : QStringLiteral ("libftd3xx.so"));
    }

    // messaggio per l'operatore quando nessuna DLL va bene (inglese, tradotto con il contesto nbm::SdrAudioInput)
    inline QString failureMessage (QList<Tried> const& tried, QString const& appDir)
    {
      auto const own = bitsText (processMachine ());
      auto const dir = QDir::toNativeSeparators (appDir);
      for (auto const& t : tried)
        if (t.machine == processMachine () && t.loaded && !t.functions)
          return QCoreApplication::translate ("nbm::SdrAudioInput", "FTD3XX.dll in %1 does not contain the D3XX functions (old or different version): "
                     "install the current FTD3XX.dll from the FTDI site (D3XX Drivers page) in %2, or choose its path in "
                     "File or DLL of the SDR receive source.").arg (QDir::toNativeSeparators (t.path), dir);
      for (auto const& t : tried)
        if (t.machine == processMachine () && !t.loaded)
          return QCoreApplication::translate ("nbm::SdrAudioInput", "FTD3XX.dll (%1-bit) in %2 could not be loaded: copy the %1-bit FTD3XX.dll from the FTDI site "
                     "(D3XX Drivers page) into %3, or choose its path in File or DLL of the SDR receive source.")
            .arg (own, QDir::toNativeSeparators (t.path), dir);
      for (auto const& t : tried)
        if (t.machine == PeMachine::X86 || t.machine == PeMachine::X64)   // revisione: ARM64 non e' «l'altra larghezza»
          return QCoreApplication::translate ("nbm::SdrAudioInput", "Found FTD3XX.dll (%1-bit) in %2: this NBMODES is %3-bit and needs the %3-bit FTD3XX.dll "
                     "(FTDI site, D3XX Drivers page). Copy it into %4, or choose its path in File or DLL of the SDR receive source.")
            .arg (bitsText (t.machine), QDir::toNativeSeparators (t.path), own, dir);
      return QCoreApplication::translate ("nbm::SdrAudioInput", "FTDI D3XX driver not found (FTD3XX.dll). 1) Install the FTDI D3XX driver (Icom USB I/Q package or FTDI site, "
                 "D3XX Drivers page); 2) copy the %1-bit FTD3XX.dll into %2, or choose its path in File or DLL of the SDR "
                 "receive source; 3) connect the IC-7610 [USB 2] port with a USB 3 cable.").arg (own, dir);
    }
  }
}

#endif
