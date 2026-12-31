// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (S5): IC-7610 diretto. L'I/Q della porta [USB 2] dell'IC-7610 ("IC-7610
// SuperSpeed-FIFO Bridge") si legge con il driver FTDI D3XX (FTD3XX.dll su Windows, libftd3xx su
// Linux/macOS: si installa con il pacchetto Icom o dal sito FTDI; dalla voce 537, 19/12, NBMODES installa la
// FTD3XXWU.dll WinUSB di FTDI accanto a nbmodes.exe e la libftd3xx.so in lib/ su Linux, vedi contrib/drivers/LEGGIMI.md).
// Protocollo come ic7610ftdi di Christoph Berg DF7CB (licenza MIT): comandi CI-V sulla pipe 0x02
// (FE FE 98 E0 ... FD, completati a multipli di 4 byte con FF), risposte sulla 0x82, I/Q a 16 bit
// I,Q sulla 0x84 a 1,92 MS/s centrato sulla frequenza della banda Main (1A 0B 01 acceso, 00 spento).
//
// open () e close () girano nel thread di WorkerBackend (voce 707); la lettura dell'I/Q in uno suo, loop ().
#include "Audio/NbmSdrInput.hpp"
#include "Audio/NbmSdrWorker.hpp"
#include "Audio/NbmD3xxFind.hpp"
#include "Audio/NbmIcomIq.hpp"

#include <QCoreApplication>
#if defined (Q_OS_WIN)
#include <windows.h>
#include <setupapi.h>
#endif
#include <QDir>
#include <QLibrary>
#include <QStringList>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <thread>
#include <vector>
#include "Logger.hpp"
#include "qt_helpers.hpp"

namespace nbm
{
  namespace
  {
    using FtHandle = void *;
    using ULONG_t = uint32_t;   // ULONG e DWORD del D3XX sono a 32 bit anche su Linux
    struct FtNode                       // FT_DEVICE_LIST_INFO_NODE
    {
      ULONG_t Flags, Type, ID;
      uint32_t LocId;
      char SerialNumber[16];
      char Description[32];
      FtHandle ftHandle;
    };
    // IC8TEM-Claude (17/12, voce 461): le funzioni del D3XX su Windows sono WINAPI (__stdcall), come nel D2XX: verificato
    // sulla FTD3XX.dll a 32 bit (ret 4/8/0xc/0x18, cioe' la funzione toglie i suoi argomenti). Con i puntatori cdecl
    // la build a 32 bit sbilanciava lo stack a ogni chiamata; a 64 bit la convenzione e' una sola e non cambia nulla.
#if defined (_WIN32)
#define NBM_D3XX_CALL __stdcall
#else
#define NBM_D3XX_CALL
#endif
    using CreateList_t = uint32_t (NBM_D3XX_CALL *) (uint32_t *);
    using GetList_t = uint32_t (NBM_D3XX_CALL *) (FtNode *, uint32_t *);
    using Create_t = uint32_t (NBM_D3XX_CALL *) (void *, uint32_t, FtHandle *);
    using Close_t = uint32_t (NBM_D3XX_CALL *) (FtHandle);
    using SetPipeTimeout_t = uint32_t (NBM_D3XX_CALL *) (FtHandle, unsigned char, uint32_t);
    using AbortPipe_t = uint32_t (NBM_D3XX_CALL *) (FtHandle, unsigned char);
    using Pipe_t = uint32_t (NBM_D3XX_CALL *) (FtHandle, unsigned char, unsigned char *, uint32_t, uint32_t *, uintptr_t);
    unsigned char constexpr CmdOut = 0x02, CmdIn = 0x82, IqIn = 0x84;
    uint32_t constexpr OpenByIndex = 0x10;
    uint32_t constexpr FlagOpened = 1, FlagHiSpeed = 2, FlagSuperSpeed = 4;   // FT_FLAGS_*

#if defined (Q_OS_WIN)
    // IC8TEM-Claude (22/12, voce 557, note di IK0NHT: «verifica prima quale driver è associato a 0c26:0029»): cosa dice
    // Windows della porta [USB 2] della radio (collegata adesso? con quale driver?). Solo lettura, SetupAPI (Windows 7).
    d3xx::UsbDriver usbDriverInWindows (QString * services)
    {
      // voce 596, solo per le prove: il driver che Windows darebbe alla radio. Voce 833: «-» = non la vede, «?» = senza driver
      if (qEnvironmentVariableIsSet ("NBM_TEST_USB_DRIVER"))
        {
          auto const fake = qEnvironmentVariable ("NBM_TEST_USB_DRIVER");
          return d3xx::usbDriverOf (fake != QLatin1String ("-"), fake == QLatin1String ("?") ? QStringList {} : QStringList {fake});
        }
      QStringList found;
      bool present = false;
      HDEVINFO const set = SetupDiGetClassDevsW (nullptr, L"USB", nullptr, DIGCF_PRESENT | DIGCF_ALLCLASSES);
      if (set == INVALID_HANDLE_VALUE) return d3xx::UsbDriver::Unknown;
      SP_DEVINFO_DATA dev {};
      dev.cbSize = sizeof dev;
      for (DWORD i = 0; SetupDiEnumDeviceInfo (set, i, &dev); ++i)
        {
          auto const text = [&] (DWORD property) {
              wchar_t buf[512] {};
              if (!SetupDiGetDeviceRegistryPropertyW (set, &dev, property, nullptr, reinterpret_cast<BYTE *> (buf), sizeof buf - 2 * sizeof (wchar_t), nullptr))
                return QString {};
              return QString::fromWCharArray (buf);
            };
          if (!text (SPDRP_HARDWAREID).contains (QStringLiteral ("VID_0C26&PID_0029"), Qt::CaseInsensitive)) continue;
          present = true;
          auto const service = text (SPDRP_SERVICE);
          if (!service.isEmpty () && !found.contains (service, Qt::CaseInsensitive)) found << service;
        }
      SetupDiDestroyDeviceInfoList (set);
      if (services) *services = found.join (QStringLiteral (", "));
      return d3xx::usbDriverOf (present, found);
    }
#endif

    class IcomD3xxBackend final : public IqBackend
    {
    public:
      ~IcomD3xxBackend () override {close ();}
      QString name () const override {return "ic7610";}
      static double constexpr Rate = 1920000.0;
      double sampleRate () const override {return Rate;}
      double centerHz () const override {return center_;}
      // l'I/Q e' centrato sulla frequenza del Main: segue la radio, non si risintonizza da qui.
      // IC8TEM-Claude (22/12, voce 557, IK0NHT): prima setCenterHz rispondeva «fatto» a chiunque: con la 7610 usata solo
      // per il secondo canale, o col QO-100, il programma spostava il centro solo sulla carta (la radio restava dov'era) e
      // decodificava un'altra frequenza. Ora il centro lo cambia solo la frequenza letta dalla radio (setRadioCenterHz, che
      // tiene WorkerBackend)
      bool setCenterHz (double) override {return false;}
      // in TX l'I/Q puo' fermarsi: il flusso non si giudica (e per 3 s dopo)
      void setTransmitting (bool on) override {tx_ = on;}
      bool keepsTrying () const override {return true;}      // voce 607: reopen (), finche' non la si chiude

      bool open (QVariantMap const& config, QString * error) override
      {
        // IC8TEM-Claude (16/12, voce 381 seguito, IC8TEM: «fai partire altre sessioni che sono ferme»): messaggi d'errore del
        // motore in inglese con la traduzione italiana (prima solo italiano anche con l'interfaccia in inglese); si vedono nel
        // riquadro «Errore della sorgente SDR» (voce 381)
        auto fail = [&] (QString const& e) {if (error) *error = e; closeHandle (); lib_.unload (); return false;};
        if (!load (config)) return fail (!failure_.isEmpty () ? failure_ : QCoreApplication::translate ("nbm::SdrAudioInput", "FTDI D3XX driver not found (FTD3XX.dll / libftd3xx): install the Icom USB I/Q package"));
        uint32_t n = 0;
        if (createList_ (&n) != 0) n = 0;
#if defined (Q_OS_WIN)
        QString services;
        auto const usb = usbDriverInWindows (&services);
        LOG_INFO (d3xx::usbDriverLine (usb, services).toStdString ());
        // IC8TEM-Claude (19/12, voce 537, IC8TEM: «incamera questi driver che faranno parte del tuo installatore»): la
        // FTD3XX.dll classica (driver FTDIBUS3 del pacchetto Icom) non vede la radio se Windows le ha dato il driver WinUSB:
        // allora si prova la FTD3XXWU.dll che NBMODES installa accanto a nbmodes.exe (stesse funzioni, driver WinUSB)
        // revisione 2: se in «File o DLL» c'e' gia' la FTD3XXWU.dll non la si scarica e ricarica uguale
        if (!usingWu_ && QFileInfo {lib_.fileName ()}.fileName ().compare (QStringLiteral ("FTD3XXWU.dll"), Qt::CaseInsensitive) == 0)
          usingWu_ = true;
        // IC8TEM-Claude (22/12, voce 557): radio ancora spenta (o cavo staccato) quando si apre l'I/Q: prima un errore e
        // basta, e accendendo la radio il CAT si ricollegava ma l'I/Q no. Si resta in attesa e si riprova ogni 5 s, come
        // dopo un distacco. Voce 596: anche con la sola FTD3XXWU.dll; quando la radio arriva si guarda il suo driver
        // (adaptDll)
        if (!n && usb == d3xx::UsbDriver::NotSeen)
          {
            LOG_WARN ("IC-7610 diretto: radio non ancora presente, riprovo ogni 5 s");
            if (onWarning) onWarning (d3xx::noDeviceMessage (usb));
            startReading (config);
            return true;
          }
        if (!n && !usingWu_)
          {
            LOG_INFO ("IC-7610 diretto: la FTD3XX.dll non vede nessun dispositivo D3XX, provo la FTD3XXWU.dll (WinUSB)");
            QString const classic = lib_.fileName ();
            lib_.unload ();
            if (loadWu ()) {if (createList_ (&n) != 0) n = 0;}
            else
              {
                // FTD3XXWU non c'e' o non si carica (Windows 7): si torna alla classica, che si era caricata poco fa
                lib_.setFileName (classic);
                if (!lib_.load () || !resolveAll ()) return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "FTDI D3XX driver not found (FTD3XX.dll / libftd3xx): install the Icom USB I/Q package"));
              }
          }
        // la FTD3XXWU.dll inclusa non vede la radio e la FTD3XX.dll classica manca o e' dell'altra larghezza: si dice
        // cosa manca (col driver del pacchetto Icom serve proprio la FTD3XX.dll)
        if (!n && usingWu_ && !failure_.isEmpty ())
          // voce 833: senza driver la prima cosa da fare e' quella, la DLL viene dopo
          return fail (usb == d3xx::UsbDriver::NoDriver ? d3xx::noDeviceMessage (usb) + QLatin1Char ('\n') + failure_ : failure_ + QLatin1Char (' ') + (usb == d3xx::UsbDriver::NotSeen
            ? d3xx::noDeviceMessage (usb)
            : QCoreApplication::translate ("nbm::SdrAudioInput", "The FTD3XXWU.dll included with NBMODES (FTDI WinUSB driver) does not see the radio either: with the driver of the Icom package FTD3XX.dll is needed.")));
        if (!n) return fail (d3xx::noDeviceMessage (usb));
#else
        // IC8TEM-Claude (19/12, voce 537, revisione 2): su Linux, senza la regola udev, un utente normale non puo' aprire
        // la porta USB 0c26:0029 e la libftd3xx non la elenca: lo si dice, altrimenti si va a controllare il cavo
        if (!n)
          return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "no D3XX device: is the IC-7610 connected to the [USB 2] port with a USB 3 cable?")
#if !defined (Q_OS_MACOS)
                       + QLatin1Char (' ')
                       + QCoreApplication::translate ("nbm::SdrAudioInput", "On Linux a normal user also needs the udev rule for USB 0c26:0029 (file 99-icom-ic7610-d3xx.rules, see the manual, «IC-7610 direct»).")
#endif
                       );
#endif
        QString why;
        if (!openRadio (&why)) return fail (why);
        startReading (config);
        return true;
      }

      void close () override
      {
        if (run_)
          {
            run_ = false;
            {
              std::lock_guard<std::mutex> l {handleMutex_};    // voce 557: il thread puo' riaprire la radio
              if (abortPipe_ && h_) for (auto pipe : {IqIn, CmdIn, CmdOut}) abortPipe_ (h_, pipe);
            }
            if (thread_.joinable ()) thread_.join ();
          }
        if (h_) command ({0x1a, 0x0b, 0x00});
        closeHandle ();
        lib_.unload ();
      }

    private:
      void startReading (QVariantMap const& config)
      {
        center_ = config.value ("centerHz").toDouble ();
        run_ = true;
        thread_ = std::thread {[this] {loop ();}};
      }

      // IC8TEM-Claude (19/12, voce 537, IK0NHT: «quando ho avviato il programma poco fa mi ha ridetto che non li trovava»):
      // prima solo «FTD3XX» (percorso di Windows) e la cartella di HDSDR, dove il pacchetto Icom mette la DLL a 32 bit che
      // NBMODES a 64 bit non carica. Ora: percorso delle Impostazioni («File o DLL»), cartella di nbmodes.exe, System32,
      // HDSDR e FTDI in Program Files (64 e 32 bit), cartelle Icom e FTDI, DriverStore del driver D3XX, e per ultimo la
      // ricerca di Windows. Ogni DLL si guarda prima di caricarla (32 o 64 bit, Audio/NbmD3xxFind.hpp); una riga di
      // registro per percorso; se nessuna va bene il messaggio dice cosa si e' trovato e cosa fare.
      bool load (QVariantMap const& config)
      {
        failure_.clear ();
        usingWu_ = adapted_ = false;
        noDriver_ = 0;
#if defined (Q_OS_WIN)
        QString const appDir = QCoreApplication::applicationDirPath ();
        QStringList roots;
        for (auto const* v : {"ProgramW6432", "ProgramFiles", "ProgramFiles(x86)"})
          {
            auto const r = qEnvironmentVariable (v);
            if (!r.isEmpty () && !roots.contains (r, Qt::CaseInsensitive)) roots << r;
          }
        QString const sysRoot = qEnvironmentVariable ("SystemRoot", QStringLiteral ("C:\\Windows"));
        QString const user = config.value ("device").toString ();
        auto const note = d3xx::userPathNote (user);
        if (!note.isEmpty ()) LOG_INFO (note.toStdString ());
        QList<d3xx::Tried> tried;
        auto const tryFiles = [&] (QStringList const& files) {
            for (auto const& f : files)
              {
                bool seen = false;
                for (auto const& t : tried) seen = seen || !t.path.compare (f, Qt::CaseInsensitive);
                if (seen) continue;
                d3xx::Tried t;
                t.path = f;
                t.machine = d3xx::peMachineOfFile (f);
                if (t.machine == d3xx::processMachine ())
                  {
                    lib_.setFileName (f);
                    t.loaded = lib_.load ();
                    if (!t.loaded) t.error = lib_.errorString ();
                    t.functions = t.loaded && resolveAll ();
                    if (t.loaded && !t.functions) lib_.unload ();
                  }
                LOG_INFO (d3xx::triedLine (t).toStdString ());
                tried << t;
                if (t.functions)
                  {
                    LOG_INFO ("IC-7610 diretto: FTD3XX.dll da " << QDir::toNativeSeparators (f).toStdString ());
                    return true;
                  }
              }
            return false;
          };
        // revisione: prima i percorsi fissi; le cartelle si cercano (Program Files, DriverStore: centinaia) solo se nessuno
        // va bene
        if (tryFiles (d3xx::candidateFiles (user, appDir, sysRoot + QStringLiteral ("/System32"), roots, {}))) return true;
        QStringList extra;
        for (auto const& r : roots)
          extra << d3xx::dirsWithDll (r, {QStringLiteral ("Icom*"), QStringLiteral ("FTDI*"), QStringLiteral ("HDSDR*")}, 3);
        // driver D3XX installato: la sua cartella nel DriverStore (escluso dal reindirizzamento WoW64: la stessa anche
        // con NBMODES a 32 bit)
        extra << d3xx::dirsWithDll (sysRoot + QStringLiteral ("/System32/DriverStore/FileRepository"),
                                    {QStringLiteral ("ftdibus3*"), QStringLiteral ("ftd3xx*")}, 3);
        if (tryFiles (d3xx::candidateFiles (user, appDir, sysRoot + QStringLiteral ("/System32"), roots, extra))) return true;
        // ultima prova: ricerca di Windows (PATH e cartelle di sistema), come prima della voce 537
        lib_.setFileName (QStringLiteral ("FTD3XX"));
        if (lib_.load ())
          {
            if (resolveAll ())
              {
                // revisione 2: con il nome corto QLibrary sa solo «FTD3XX.dll»; il percorso vero lo da' Windows
                QString where = lib_.fileName ();
                if (HMODULE m = GetModuleHandleW (L"FTD3XX.dll"))
                  {
                    wchar_t buf[MAX_PATH] {};
                    if (DWORD len = GetModuleFileNameW (m, buf, MAX_PATH)) where = QString::fromWCharArray (buf, int (len));
                  }
                LOG_INFO ("FTD3XX: ricerca di Windows -> caricata da " << QDir::toNativeSeparators (where).toStdString ());
                return true;
              }
            LOG_INFO ("FTD3XX: ricerca di Windows -> caricata ma senza le funzioni FT_* del D3XX");
            lib_.unload ();
          }
        else
          LOG_INFO ("FTD3XX: ricerca di Windows (PATH) -> non trovata o non caricabile");
        failure_ = d3xx::failureMessage (tried, appDir);
        LOG_WARN ("IC-7610 diretto: " << failure_.toStdString ());
        // voce 537 (IC8TEM: «incamera questi driver»): la FTD3XXWU.dll (WinUSB) installata con NBMODES; failure_ resta,
        // serve se nemmeno questa vede la radio
        return loadWu ();
#else
        // voce 537 (IC8TEM: «incamera questi driver»): prima quelle del sistema (una piu' nuova installata da chi usa la
        // radio vince, come su Windows la FTD3XX.dll classica), per ultima la libftd3xx.so installata con NBMODES (.deb,
        // Arch, AppImage, tar.gz: lib/ accanto a bin/)
        // voce 557: prima quella scelta in «File o DLL»; su macOS la .dylib
#if defined (Q_OS_MACOS)
        bool const mac = true;
#else
        bool const mac = false;
#endif
        for (auto const& n : d3xx::unixCandidates (config.value ("device").toString (), QCoreApplication::applicationDirPath (), mac))
          {
            lib_.setFileName (n);
            if (lib_.load ())
              {
                if (resolveAll ())
                  {
                    LOG_INFO ("IC-7610 diretto: libftd3xx da " << lib_.fileName ().toStdString ());
                    return true;
                  }
                lib_.unload ();
              }
            LOG_INFO ("IC-7610 diretto: " << n.toStdString () << " non va bene: " << lib_.errorString ().toStdString ());
          }
        failure_ = d3xx::unixMissingMessage (mac);
        return false;
#endif
      }

#if defined (Q_OS_WIN)
      // FTD3XXWU.dll (D3XX per il driver WinUSB di Windows, FTDI 1.4.0.6) installata accanto a nbmodes.exe; non va su
      // Windows 7 (le serve un'API di Windows 8.1/10): lo dice la riga del registro con l'errore di Windows
      bool loadWu ()
      {
        d3xx::Tried t;
        t.path = QDir::cleanPath (QCoreApplication::applicationDirPath () + QStringLiteral ("/FTD3XXWU.dll"));
        t.machine = d3xx::peMachineOfFile (t.path);
        if (t.machine == d3xx::processMachine ())
          {
            lib_.setFileName (t.path);
            t.loaded = lib_.load ();
            if (!t.loaded) t.error = lib_.errorString ();
            t.functions = t.loaded && resolveAll ();
            if (t.loaded && !t.functions) lib_.unload ();
          }
        LOG_INFO (d3xx::triedLine (t).toStdString ());
        usingWu_ = t.functions;
        return t.functions;
      }

      // voce 596: nel thread di lettura, a porta chiusa, quando la DLL caricata non elenca niente. Una volta sola per caso
      void adaptDll ()
      {
        if (adapted_) return;
        QString services;
        auto const usb = usbDriverInWindows (&services);
        switch (d3xx::waitStep (usb, usingWu_))
          {
          case d3xx::WaitStep::Keep:
            // radio arrivata senza driver: lo si dice al terzo tentativo (prima Windows puo' essere ancora all'opera)
            if (usb == d3xx::UsbDriver::NoDriver && ++noDriver_ == 3 && onWarning) onWarning (d3xx::noDeviceMessage (usb));
            break;
          case d3xx::WaitStep::LoadWu:
            {
              adapted_ = true;
              LOG_INFO (d3xx::usbDriverLine (usb, services).toStdString ());
              LOG_INFO ("IC-7610 diretto: la radio e' arrivata col driver WinUSB, passo alla FTD3XXWU.dll");
              std::lock_guard<std::mutex> l {handleMutex_};    // close usa abortPipe_
              QString const classic = lib_.fileName ();
              lib_.unload ();
              if (!loadWu ())
                {
                  // Windows 7: la FTD3XXWU non si carica, si torna alla classica che si era caricata poco fa
                  lib_.setFileName (classic);
                  if (!lib_.load () || !resolveAll ()) createList_ = nullptr;
                  LOG_WARN ("IC-7610 diretto: driver WinUSB ma la FTD3XXWU.dll non si carica");
                  if (onWarning) onWarning (d3xx::noDeviceMessage (usb));
                }
            }
            break;
          case d3xx::WaitStep::ClassicMissing:
            adapted_ = true;
            LOG_WARN (d3xx::usbDriverLine (usb, services).toStdString ());
            if (onWarning) onWarning (!failure_.isEmpty () ? failure_
              : QCoreApplication::translate ("nbm::SdrAudioInput", "The FTD3XXWU.dll included with NBMODES (FTDI WinUSB driver) does not see the radio either: with the driver of the Icom package FTD3XX.dll is needed."));
            break;
          }
      }
#endif

      bool resolveAll ()
      {
        auto r = [&] (char const * s) {return lib_.resolve (s);};
        createList_ = reinterpret_cast<CreateList_t> (r ("FT_CreateDeviceInfoList"));
        getList_ = reinterpret_cast<GetList_t> (r ("FT_GetDeviceInfoList"));
        create_ = reinterpret_cast<Create_t> (r ("FT_Create"));
        close_ = reinterpret_cast<Close_t> (r ("FT_Close"));
        setPipeTimeout_ = reinterpret_cast<SetPipeTimeout_t> (r ("FT_SetPipeTimeout"));
        abortPipe_ = reinterpret_cast<AbortPipe_t> (r ("FT_AbortPipe"));
        // Windows: ultimo argomento LPOVERLAPPED (nullptr); Linux/macOS: timeout in ms
        writePipe_ = reinterpret_cast<Pipe_t> (r ("FT_WritePipe"));
        readPipe_ = reinterpret_cast<Pipe_t> (r ("FT_ReadPipe"));
        return createList_ && getList_ && create_ && close_ && writePipe_ && readPipe_;
      }

      static uintptr_t timeoutArg (uint32_t ms)
      {
#if defined (Q_OS_WIN)
        Q_UNUSED (ms);
        return 0;                       // LPOVERLAPPED = NULL: chiamata bloccante con il timeout della pipe
#else
        return ms;
#endif
      }

      // apre la porta [USB 2] dell'IC-7610 e accende l'I/Q del Main (1A 0B 01). Usata all'apertura e, dopo un distacco,
      // dal thread di lettura.
      bool openRadio (QString * why)
      {
        uint32_t n = 0;
        if (!createList_ || createList_ (&n) != 0) n = 0;
        std::vector<FtNode> nodes (n);
        if (n && getList_ (nodes.data (), &n) != 0) n = 0;
        nodes.resize (std::min<size_t> (n, nodes.size ()));
        intptr_t index = -1;
        for (size_t i = 0; i < nodes.size (); ++i)
          {
            auto& d = nodes[i];
            d.Description[sizeof d.Description - 1] = 0;
            d.SerialNumber[sizeof d.SerialNumber - 1] = 0;
            LOG_INFO ("IC-7610 diretto: dispositivo D3XX " << i << " «" << d.Description << "» n. " << d.SerialNumber
                      << (d.Flags & FlagOpened ? ", gia' aperto da un programma" : "")
                      << (d.Flags & FlagSuperSpeed ? ", USB 3" : d.Flags & FlagHiSpeed ? ", solo USB 2 (serve un cavo e una porta USB 3)" : ""));
            // voce 557: solo l'IC-7610 (guida Icom, pag. 4: «IC-7610 SuperSpeed-FIFO Bridge»). Prima, senza una 7610, si
            // apriva il primo dispositivo D3XX qualunque e gli si mandavano comandi CI-V; l'IC-R8600 ha un altro
            // indirizzo CI-V e un altro formato. Un nome vuoto (dispositivo occupato) si prova lo stesso.
            if (index < 0 && QString::fromLatin1 (d.Description).contains (QLatin1String ("IC-7610"))) index = intptr_t (i);
          }
        if (index < 0)
          for (size_t i = 0; i < nodes.size () && index < 0; ++i) if (!nodes[i].Description[0]) index = intptr_t (i);
        if (index < 0)
          {
#if defined (Q_OS_WIN)
            if (nodes.empty () && run_) adaptDll ();           // solo mentre si aspetta: al prossimo tentativo
#endif
            *why = QCoreApplication::translate ("nbm::SdrAudioInput", "no D3XX device: is the IC-7610 connected to the [USB 2] port with a USB 3 cable?");
            return false;
          }
        FtHandle h = nullptr;
        if (create_ (reinterpret_cast<void *> (index), OpenByIndex, &h) != 0 || !h)
          {
            *why = QCoreApplication::translate ("nbm::SdrAudioInput", "the [USB 2] port could not be opened")
              + QStringLiteral (": ") + QCoreApplication::translate ("nbm::SdrAudioInput", "close HDSDR or any other program that uses the I/Q of the IC-7610.");
            return false;
          }
        {
          std::lock_guard<std::mutex> l {handleMutex_};
          h_ = h;
        }
        if (setPipeTimeout_) {setPipeTimeout_ (h_, CmdOut, 200); setPipeTimeout_ (h_, CmdIn, 200); setPipeTimeout_ (h_, IqIn, 1000);}
        auto const reply = command ({0x1a, 0x0b, 0x01});
        if (reply != icomiq::Reply::Ok)
          {
            *why = QCoreApplication::translate ("nbm::SdrAudioInput", "the radio did not accept switching the I/Q on (1A 0B 01)")
              + QStringLiteral (": ") + (reply == icomiq::Reply::Ng
                ? QCoreApplication::translate ("nbm::SdrAudioInput", "the radio answered NG.")
                : QCoreApplication::translate ("nbm::SdrAudioInput", "no answer; the IC-7610 needs firmware 1.20 or later."));
            closeHandle ();
            return false;
          }
        LOG_INFO ("IC-7610 diretto: I/Q del Main acceso (1A 0B 01, risposta FB), 1920000 S/s a 16 bit");
        return true;
      }

      // manda un comando CI-V sulla porta [USB 2] e aspetta la risposta della radio a questo comando (guida Icom, pag. 6:
      // un comando alla volta, il prossimo dopo la risposta)
      icomiq::Reply command (icomiq::Bytes const& cmd)
      {
        auto b = icomiq::frame (cmd);
        uint32_t count = 0;
        if (writePipe_ (h_, CmdOut, b.data (), (uint32_t) b.size (), &count, timeoutArg (200)) != 0 || count != b.size ())
          {
            if (abortPipe_) abortPipe_ (h_, CmdOut);
            return icomiq::Reply::None;
          }
        icomiq::Bytes got;
        for (int attempt = 0; attempt < 3; ++attempt)
          {
            unsigned char part[256] {};
            count = 0;
            uint32_t const res = readPipe_ (h_, CmdIn, part, sizeof part, &count, timeoutArg (200));
            got.insert (got.end (), part, part + std::min<size_t> (count, sizeof part));
            // la libftd3xx 1.1 rende «tempo scaduto» anche con la risposta arrivata: contano i byte
            if (res != 0 && abortPipe_) abortPipe_ (h_, CmdIn);
            auto const reply = icomiq::parseReply (got.data (), got.size ());
            if (reply != icomiq::Reply::None) return reply;
          }
        return icomiq::Reply::None;
      }

      // IC8TEM-Claude (22/12, voce 557, note di IK0NHT: «gestire qui riconnessione»): prima, con la radio spenta o il cavo
      // staccato, il thread continuava a leggere a vuoto senza dire niente e solo riaprendo la finestra si ripartiva.
      // Ora dopo 3 s senza I/Q (mai in TX) lo si dice, si chiude la porta e si riprova ogni 5 s.
      void loop ()
      {
        using Clock = std::chrono::steady_clock;
        std::vector<unsigned char> raw (256 * 1024);     // 34 ms
        std::vector<std::complex<float>> iq;
        icomiq::Unpacker unpack;
        if (!h_ && !reopen ()) return;                   // aperto senza radio: si aspetta che arrivi
        auto last = Clock::now ();
        // voce 557: quanti campioni arrivano davvero (la guida dice 1,92 MS/s esatti) e la pausa piu' lunga fra due letture,
        // una riga al minuto: dal registro si vede se il PC o il cavo ne perdono
        auto minute = last;
        qint64 got = 0;
        qint64 longest = 0;
        while (run_)
          {
            uint32_t count = 0;
            uint32_t const res = readPipe_ (h_, IqIn, raw.data (), (uint32_t) raw.size (), &count, timeoutArg (1000));
            if (!run_) break;
            count = std::min (count, (uint32_t) raw.size ());
            if (count)
              {
                auto const now = Clock::now ();
                longest = std::max<qint64> (longest, std::chrono::duration_cast<std::chrono::milliseconds> (now - last).count ());
                last = now;
                got += count / 4;
                double const secs = std::chrono::duration<double> (now - minute).count ();
                if (secs >= 60)
                  {
                    LOG_INFO ("IC-7610 diretto: I/Q ricevuti " << qRound (1000.0 * double (got) / (secs * sampleRate ())) / 10.0
                              << " % dell'atteso in " << qRound (secs) << " s, pausa massima fra due letture " << longest << " ms");
                    minute = now;
                    got = longest = 0;
                  }
                unpack.process (raw.data (), count, iq);
                if (onSamples && !iq.empty ()) onSamples (iq.data (), int (iq.size ()));
              }
            if (res == 0 && count) continue;
            if (res != 0)
              {
                if (abortPipe_) abortPipe_ (h_, IqIn);   // la lettura interrotta non resta in corso nella pipe
                unpack.reset ();                         // la prossima ricomincia da un gruppo I/Q intero
              }
            if (tx_) last = Clock::now ();
            if (Clock::now () - last > std::chrono::seconds (3))
              {
                LOG_WARN ("IC-7610 diretto: niente I/Q da 3 s (stato D3XX " << res << "), chiudo la porta e riprovo ogni 5 s");
                if (onWarning) onWarning (QCoreApplication::translate ("nbm::SdrAudioInput", "IC-7610: the I/Q has stopped (radio off or USB cable unplugged?). NBMODES tries again every 5 seconds."));
                closeHandle ();
                if (!reopen ()) break;
                unpack.reset ();
                last = minute = Clock::now ();
                got = longest = 0;
                continue;
              }
            if (!count) std::this_thread::sleep_for (std::chrono::milliseconds (20));
          }
      }

      // riprova finche' la radio torna; false = si sta chiudendo
      bool reopen ()
      {
        QString lastWhy;
        while (run_)
          {
            for (int i = 0; i < reopenTicks_ && run_; ++i) std::this_thread::sleep_for (std::chrono::milliseconds (100));
            if (!run_) break;
            QString why;
            if (openRadio (&why))
              {
                LOG_INFO ("IC-7610 diretto: I/Q ripreso");
                if (onWarning) onWarning (QCoreApplication::translate ("nbm::SdrAudioInput", "IC-7610: the I/Q is back."));
                return true;
              }
            if (why != lastWhy) LOG_INFO ("IC-7610 diretto: non ancora (" << why.toStdString () << ")");
            lastWhy = why;
          }
        return false;
      }

      void closeHandle ()
      {
        std::lock_guard<std::mutex> l {handleMutex_};
        if (h_ && close_) close_ (h_);
        h_ = nullptr;
      }

      QLibrary lib_;
      bool usingWu_ {false};            // voce 537: caricata la FTD3XXWU.dll inclusa (WinUSB)
      int noDriver_ {0};                // voce 596: tentativi con la radio presente ma senza driver
      bool adapted_ {false};            // voce 596: DLL gia' cambiata (o avviso gia' dato) mentre si aspettava la radio
      QString failure_;                 // voce 537: perche' nessuna FTD3XX.dll va bene (vuoto fuori da Windows)
      CreateList_t createList_ {};
      GetList_t getList_ {};
      Create_t create_ {};
      Close_t close_ {};
      SetPipeTimeout_t setPipeTimeout_ {};
      AbortPipe_t abortPipe_ {};
      Pipe_t writePipe_ {};
      Pipe_t readPipe_ {};
      FtHandle h_ {nullptr};
      std::mutex handleMutex_;          // voce 557: h_ cambia nel thread di lettura (riapertura), close lo interrompe
      double center_ {0};
      std::atomic<bool> tx_ {false};
      int const reopenTicks_ {50};      // 5 s fra un tentativo e l'altro
      std::atomic<bool> run_ {false};
      std::thread thread_;
    };
  }

#if defined (Q_OS_WIN)
  // voce 833: anche per il motore «IC-7610 (automatico)»
  d3xx::UsbDriver icomUsbDriver (QString * services) {return usbDriverInWindows (services);}
#endif

  std::unique_ptr<IqBackend> makeIcomD3xxBackend ()
  {
    return std::unique_ptr<IqBackend> {new WorkerBackend {std::unique_ptr<IqBackend> {new IcomD3xxBackend},
          [] (QVariantMap const&) {return IcomD3xxBackend::Rate;}, false}};
  }
}
