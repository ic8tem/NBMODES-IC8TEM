// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (S5): IC-7610 diretto. L'I/Q della porta [USB 2] dell'IC-7610 ("IC-7610
// SuperSpeed-FIFO Bridge") si legge con il driver FTDI D3XX (FTD3XX.dll su Windows, libftd3xx su
// Linux/macOS: si installa con il pacchetto Icom o dal sito FTDI; dalla voce 537, 19/12, NBMODES installa la
// FTD3XXWU.dll WinUSB di FTDI accanto a nbmodes.exe e la libftd3xx.so in lib/ su Linux, vedi contrib/drivers/LEGGIMI.md).
// Protocollo come ic7610ftdi di Christoph Berg DF7CB (licenza MIT): comandi CI-V sulla pipe 0x02
// (FE FE 98 E0 ... FD, completati a multipli di 4 byte con FF), risposte sulla 0x82, I/Q a 16 bit
// I,Q sulla 0x84 a 1,92 MS/s centrato sulla frequenza della banda Main (1A 0B 01 acceso, 00 spento).
#include "Audio/NbmSdrInput.hpp"
#include "Audio/NbmD3xxFind.hpp"

#include <QCoreApplication>
#if defined (Q_OS_WIN)
#include <windows.h>
#endif
#include <QDir>
#include <QLibrary>
#include <QStringList>
#include <atomic>
#include <cstdint>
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

    class IcomD3xxBackend final : public IqBackend
    {
    public:
      ~IcomD3xxBackend () override {close ();}
      QString name () const override {return "ic7610";}
      double sampleRate () const override {return 1920000.0;}
      double centerHz () const override {return center_;}
      // l'I/Q e' centrato sulla frequenza del Main: segue la radio, non si risintonizza da qui
      bool setCenterHz (double hz) override {center_ = hz; return true;}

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
        // IC8TEM-Claude (19/12, voce 537, IC8TEM: «incamera questi driver che faranno parte del tuo installatore»): la
        // FTD3XX.dll classica (driver FTDIBUS3 del pacchetto Icom) non vede la radio se Windows le ha dato il driver WinUSB:
        // allora si prova la FTD3XXWU.dll che NBMODES installa accanto a nbmodes.exe (stesse funzioni, driver WinUSB)
        // revisione 2: se in «File o DLL» c'e' gia' la FTD3XXWU.dll non la si scarica e ricarica uguale
        if (!usingWu_ && QFileInfo {lib_.fileName ()}.fileName ().compare (QStringLiteral ("FTD3XXWU.dll"), Qt::CaseInsensitive) == 0)
          usingWu_ = true;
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
          return fail (failure_ + QLatin1Char (' ') + QCoreApplication::translate ("nbm::SdrAudioInput", "The FTD3XXWU.dll included with NBMODES (FTDI WinUSB driver) does not see the radio either: with the driver of the Icom package FTD3XX.dll is needed."));
#else
        // IC8TEM-Claude (19/12, voce 537, revisione 2): su Linux, senza la regola udev, un utente normale non puo' aprire
        // la porta USB 0c26:0029 e la libftd3xx non la elenca: lo si dice, altrimenti si va a controllare il cavo
        if (!n)
          return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "no D3XX device: is the IC-7610 connected to the [USB 2] port with a USB 3 cable?")
                       + QLatin1Char (' ')
                       + QCoreApplication::translate ("nbm::SdrAudioInput", "On Linux a normal user also needs the udev rule for USB 0c26:0029 (file 99-icom-ic7610-d3xx.rules, see the manual, «IC-7610 direct»)."));
#endif
        if (!n) return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "no D3XX device: is the IC-7610 connected to the [USB 2] port with a USB 3 cable?"));
        std::vector<FtNode> nodes (n);
        getList_ (nodes.data (), &n);
        long index = -1;
        for (uint32_t i = 0; i < n; ++i)
          if (QString::fromLatin1 (nodes[i].Description).contains ("IC-7610") || QString::fromLatin1 (nodes[i].Description).contains ("IC-R8600"))
            {index = long (i); break;}
        if (index < 0) index = 0;
        if (create_ (reinterpret_cast<void *> (index), OpenByIndex, &h_) != 0 || !h_) return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "the [USB 2] port could not be opened"));
        if (setPipeTimeout_) {setPipeTimeout_ (h_, CmdIn, 200); setPipeTimeout_ (h_, IqIn, 1000);}
        if (!command ({0x1a, 0x0b, 0x01})) return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "the radio did not accept switching the I/Q on (1A 0B 01)"));
        center_ = config.value ("centerHz").toDouble ();
        LOG_INFO ("IC-7610 diretto: " << nodes[size_t (index)].Description << " n. " << nodes[size_t (index)].SerialNumber << ", I/Q acceso");
        run_ = true;
        thread_ = std::thread {[this] {loop ();}};
        return true;
      }

      void close () override
      {
        if (run_)
          {
            run_ = false;
            if (abortPipe_ && h_) abortPipe_ (h_, IqIn);
            if (thread_.joinable ()) thread_.join ();
          }
        if (h_) command ({0x1a, 0x0b, 0x00});
        closeHandle ();
        lib_.unload ();
      }

    private:
      // IC8TEM-Claude (19/12, voce 537, IK0NHT: «quando ho avviato il programma poco fa mi ha ridetto che non li trovava»):
      // prima solo «FTD3XX» (percorso di Windows) e la cartella di HDSDR, dove il pacchetto Icom mette la DLL a 32 bit che
      // NBMODES a 64 bit non carica. Ora: percorso delle Impostazioni («File o DLL»), cartella di nbmodes.exe, System32,
      // HDSDR e FTDI in Program Files (64 e 32 bit), cartelle Icom e FTDI, DriverStore del driver D3XX, e per ultimo la
      // ricerca di Windows. Ogni DLL si guarda prima di caricarla (32 o 64 bit, Audio/NbmD3xxFind.hpp); una riga di
      // registro per percorso; se nessuna va bene il messaggio dice cosa si e' trovato e cosa fare.
      bool load (QVariantMap const& config)
      {
        failure_.clear ();
        usingWu_ = false;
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
        // revisione: prima i percorsi fissi; le cartelle si cercano (Program Files, DriverStore: centinaia di cartelle,
        // nel thread dell'audio) solo se nessuno va bene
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
        Q_UNUSED (config);
        // voce 537 (IC8TEM: «incamera questi driver»): prima quelle del sistema (una piu' nuova installata da chi usa la
        // radio vince, come su Windows la FTD3XX.dll classica), per ultima la libftd3xx.so installata con NBMODES (.deb,
        // Arch, AppImage, tar.gz: lib/ accanto a bin/)
        for (auto const& n : QStringList {"ftd3xx", "/usr/local/lib/libftd3xx.so", "/usr/lib/libftd3xx.so",
                                          QCoreApplication::applicationDirPath () + QStringLiteral ("/../lib/libftd3xx.so")})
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
          }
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

      bool command (std::vector<unsigned char> const& cmd)
      {
        std::vector<unsigned char> b {0xfe, 0xfe, 0x98, 0xe0};
        b.insert (b.end (), cmd.begin (), cmd.end ());
        b.push_back (0xfd);
        while (b.size () % 4) b.push_back (0xff);
        uint32_t count = 0;
        if (writePipe_ (h_, CmdOut, b.data (), (uint32_t) b.size (), &count, timeoutArg (200)) != 0 || count != b.size ())
          return false;
        unsigned char reply[256] {};
        count = 0;
        uint32_t const res = readPipe_ (h_, CmdIn, reply, sizeof reply, &count, timeoutArg (200));
        if (res != 0 && count == 0) {if (abortPipe_) abortPipe_ (h_, CmdIn); return false;}
        return count > 4 && reply[4] != 0xfa;            // FA = NG
      }

      void loop ()
      {
        std::vector<unsigned char> raw (256 * 1024);
        std::vector<std::complex<float>> iq;
        int carry = 0;                                   // byte avanzati se una lettura non e' multipla di 4
        unsigned char rest[4];
        while (run_)
          {
            uint32_t count = 0;
            uint32_t const res = readPipe_ (h_, IqIn, raw.data () + carry, (uint32_t) (raw.size () - carry), &count, timeoutArg (1000));
            if (!run_) break;
            if (res != 0 && count == 0) {std::this_thread::sleep_for (std::chrono::milliseconds (20)); continue;}
            if (carry) std::copy (rest, rest + carry, raw.begin ());
            int const total = int (count) + carry;
            int const pairs = total / 4;
            iq.resize (pairs);
            auto const * s = reinterpret_cast<int16_t const *> (raw.data ());
            for (int i = 0; i < pairs; ++i) iq[i] = {s[2 * i] / 32768.f, s[2 * i + 1] / 32768.f};
            carry = total - pairs * 4;
            std::copy (raw.begin () + pairs * 4, raw.begin () + total, rest);
            if (onSamples && pairs) onSamples (iq.data (), pairs);
          }
      }

      void closeHandle ()
      {
        if (h_ && close_) close_ (h_);
        h_ = nullptr;
      }

      QLibrary lib_;
      bool usingWu_ {false};            // voce 537: caricata la FTD3XXWU.dll inclusa (WinUSB)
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
      double center_ {0};
      std::atomic<bool> run_ {false};
      std::thread thread_;
    };
  }
  std::unique_ptr<IqBackend> makeIcomD3xxBackend () {return std::unique_ptr<IqBackend> {new IcomD3xxBackend};}
}
