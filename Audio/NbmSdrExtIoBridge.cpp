// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): collegamento a una DLL ExtIO
// in un processo a parte. Avvia il ponte nbm-extio32.exe o nbm-extio64.exe (extio32/nbm-extio32.c) con due pipe anonime, comandi e dati, e
// un evento «ci sono dati»; un thread legge i messaggi e li passa al motore (NbmSdrExtIo.cpp).
//
// Niente nomi globali: piu' NBMODES aperti non si disturbano. Se NBMODES finisce, anche di colpo, la pipe dei comandi si
// interrompe e il ponte chiude la DLL e se ne va. Se finisce il ponte (la DLL va in errore) qui si vede dal processo, non
// dalla pipe: un altro programma avviato da NBMODES nello stesso istante potrebbe averne ereditato un capo e tenerla aperta.
#include "Audio/NbmSdrExtIo.hpp"
#include "Audio/NbmSdrClosings.hpp"

#if defined (Q_OS_WIN)
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <algorithm>
#include <atomic>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include <windows.h>
#include "Logger.hpp"
#include "qt_helpers.hpp"

namespace nbm
{
  namespace
  {
    struct HandleCloser {void operator() (HANDLE h) const {CloseHandle (h);}};
    using Handle = std::unique_ptr<void, HandleCloser>;

    class BridgeLink final : public extio::Link
    {
    public:
      explicit BridgeLink (int bits) : bits_ {bits} {}
      ~BridgeLink () override {stop (true);}

      void start (extio::Params const& p, extio::Listener * listener) override
      {
        listener_ = listener;
        closeMs_ = p.closeMs;
        if (!p.settings.isEmpty ()) keeper_.reset (new extio::SettingsKeeper {p.settings, p.dll});
        wake_.reset (CreateEventW (nullptr, FALSE, FALSE, nullptr));
        // avviare un programma puo' costare mezzo secondo, con l'antivirus che lo guarda: lo fa questo thread, non la sorgente
        thread_ = std::thread {[this, p, exe = QDir::toNativeSeparators (extio::bridgeProgram (bits_)), earlier = SdrClosings::last ()] {
            SetThreadPriority (GetCurrentThread (), THREAD_PRIORITY_ABOVE_NORMAL);
            SdrClosings::wait (earlier, SdrClosings::WaitMs);
            if (leave_) return;
            if (!QFileInfo::exists (exe))
              noBridge (QCoreApplication::translate ("nbm::SdrAudioInput", "the 32-bit bridge for ExtIO DLLs is missing (%1): install NBMODES again").arg (exe));
            else if (DWORD const code = connect (p, exe))
              noBridge (QCoreApplication::translate ("nbm::SdrAudioInput", "the 32-bit bridge for ExtIO DLLs did not start: %1")
                        .arg (qt_error_string (int (code)).simplified ()));
            else run ();
          }};
      }

      void mute () override
      {
        std::lock_guard<std::mutex> lock {listen_};
        listener_ = nullptr;
      }

      void stop (bool opened) override
      {
        if (!thread_.joinable ()) return;
        int const ms = opened ? closeMs_ : closeMs_ + 2000;   // il ponte si chiude da se' entro closeMs + 1000
        QElapsedTimer t;
        t.start ();
        HANDLE process = nullptr;
        {
          std::lock_guard<std::mutex> lock {mutex_};
          close_ = true;
          process = process_.get ();
        }
        SetEvent (wake_.get ());
        // voce 813: se il ponte e' finito il thread si ferma da se', dopo aver letto quello che resta nella pipe: in fondo ci sono
        // le regolazioni della DLL
        if (!process || WaitForSingleObject (process, DWORD (ms)) != WAIT_OBJECT_0) leave_ = true;
        SetEvent (wake_.get ());
        thread_.join ();
        command_.reset ();             // se non sapeva ancora di dover chiudere, lo capisce da qui
        // anche quello che stava partendo proprio adesso: lui un secondo per chiudersi bene lo ha comunque
        qint64 const left = std::max<qint64> (process ? 0 : 1000, ms - t.elapsed ());
        if (!process_ || WaitForSingleObject (process_.get (), DWORD (left)) == WAIT_OBJECT_0) return;
        LOG_WARN ("ExtIO: la DLL non si chiude dopo " << ms << " ms, chiudo il ponte");
        TerminateProcess (process_.get (), 3);
        WaitForSingleObject (process_.get (), 500);
      }

      void setCenter (quint32 seq, double hz) override
      {
        {
          std::lock_guard<std::mutex> lock {mutex_};
          center_ = true;
          seq_ = seq;
          hz_ = hz;
        }
        SetEvent (wake_.get ());
      }

      void showGui (bool on) override
      {
        {
          std::lock_guard<std::mutex> lock {mutex_};
          show_ = on ? 1 : 0;
        }
        SetEvent (wake_.get ());
      }

      void setControl (int kind, int index) override
      {
        if (kind < 0 || kind >= NbmExtIoControlKinds) return;
        {
          std::lock_guard<std::mutex> lock {mutex_};
          index_[kind] = index;
        }
        SetEvent (wake_.get ());
      }

    private:
      // avvia il ponte e gli dice che cosa aprire; 0 = fatto, se no l'errore di Windows
      DWORD connect (extio::Params const& p, QString const& exe)
      {
        QByteArray const saved = keeper_ ? keeper_->load () : QByteArray {};
        {
          Handle commandRead, dataWrite;
          dataReady_.reset (CreateEventW (nullptr, FALSE, FALSE, nullptr));
          // le regolazioni ci stanno tutte: scriverle non aspetta mai un ponte fermo, che bloccherebbe la chiusura
          if (!wake_ || !dataReady_ || !makePipe (commandRead, command_, DWORD (64 << 10) + DWORD (saved.size ())) || !makePipe (data_, dataWrite, 1 << 20)
              || !launch (exe, {commandRead.get (), dataWrite.get (), dataReady_.get ()}))
            {
              DWORD const code = GetLastError ();
              return code ? code : DWORD (ERROR_GEN_FAILURE);
            }
        }
        if (p.showGui) AllowSetForegroundWindow (GetProcessId (process_.get ()));   // la finestra della DLL puo' venire davanti
        auto const dll = QDir::toNativeSeparators (p.dll).toStdWString ();
        NbmExtIoOpen open {};
        open.protocol = NBM_EXTIO_PROTOCOL;
        open.flags = (p.showGui ? NbmExtIoOpenShow : 0) | (p.setRate ? NbmExtIoOpenSetRate : 0)
          | (keeper_ ? NbmExtIoOpenSettings : 0);
        open.center = p.centerHz;
        open.rate = p.rate;
        open.closeMs = quint32 (closeMs_ + 1000);
        open.settingsSize = quint32 (saved.size ());
        std::vector<char> request (sizeof open + (dll.size () + 1) * sizeof (wchar_t));
        std::memcpy (request.data (), &open, sizeof open);
        std::memcpy (request.data () + sizeof open, dll.c_str (), (dll.size () + 1) * sizeof (wchar_t));
        send (NbmExtIoCmdOpen, 0, request.data (), request.size ());
        if (!saved.isEmpty ()) send (NbmExtIoCmdSettings, 0, saved.constData (), size_t (saved.size ()));
        return 0;
      }

      static bool makePipe (Handle& read, Handle& write, DWORD size)
      {
        HANDLE r = nullptr, w = nullptr;
        if (!CreatePipe (&r, &w, nullptr, size)) return false;
        read.reset (r);
        write.reset (w);
        return true;
      }

      // il ponte eredita solo i suoi tre handle, scritti sulla riga di comando; false = GetLastError
      bool launch (QString const& exe, std::vector<HANDLE> child)
      {
        auto const program = exe.toStdWString ();
        std::wstring line = L"\"" + program + L"\"";
        for (HANDLE h : child) line += L" " + std::to_wstring (reinterpret_cast<quintptr> (h));
        SIZE_T size = 0;
        InitializeProcThreadAttributeList (nullptr, 1, 0, &size);
        std::vector<char> room (size);
        STARTUPINFOEXW si {};
        si.StartupInfo.cb = sizeof si;
        si.StartupInfo.dwFlags = STARTF_FORCEOFFFEEDBACK;
        si.lpAttributeList = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST> (room.data ());
        PROCESS_INFORMATION pi {};
        if (!InitializeProcThreadAttributeList (si.lpAttributeList, 1, 0, &size)) return false;
        for (HANDLE h : child) SetHandleInformation (h, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
        bool const ok = UpdateProcThreadAttribute (si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, child.data (),
                                                   child.size () * sizeof (HANDLE), nullptr, nullptr)
          && CreateProcessW (program.c_str (), &line[0], nullptr, nullptr, TRUE,
                             CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT, nullptr, nullptr, &si.StartupInfo, &pi);
        DWORD const code = GetLastError ();
        for (HANDLE h : child) SetHandleInformation (h, HANDLE_FLAG_INHERIT, 0);
        DeleteProcThreadAttributeList (si.lpAttributeList);
        if (ok)
          {
            CloseHandle (pi.hThread);
            std::lock_guard<std::mutex> lock {mutex_};
            process_.reset (pi.hProcess);
          }
        SetLastError (code);
        return ok;
      }

      void send (int type, quint32 value, void const * data = nullptr, size_t size = 0)
      {
        std::vector<char> m (sizeof (NbmExtIoHeader) + NBM_EXTIO_PAD (size));
        NbmExtIoHeader head {};
        head.magic = NBM_EXTIO_MAGIC;
        head.type = quint8 (type);
        head.size = quint32 (size);
        head.value = value;
        std::memcpy (m.data (), &head, sizeof head);
        if (size) std::memcpy (m.data () + sizeof head, data, size);
        DWORD written = 0;
        WriteFile (command_.get (), m.data (), DWORD (m.size ()), &written, nullptr);   // se non riesce il ponte non c'e' piu'
      }

      void sendCommands ()
      {
        std::unique_lock<std::mutex> lock {mutex_};
        bool const center = center_, close = close_;
        int const show = show_;
        quint32 const seq = seq_;
        double const hz = hz_;
        center_ = false;
        show_ = -1;
        int index[NbmExtIoControlKinds];
        for (int k = 0; k < NbmExtIoControlKinds; ++k)
          {
            index[k] = index_[k];
            index_[k] = -1;
          }
        lock.unlock ();
        if (!command_) return;
        if (center) send (NbmExtIoCmdCenter, seq, &hz, sizeof hz);
        if (show > 0) AllowSetForegroundWindow (GetProcessId (process_.get ()));
        if (show >= 0) send (NbmExtIoCmdShow, quint32 (show));
        for (int k = 0; k < NbmExtIoControlKinds; ++k)
          if (index[k] >= 0)
            {
              double const at = index[k];
              send (NbmExtIoCmdControl, quint32 (k), &at, sizeof at);
            }
        if (close)
          {
            send (NbmExtIoCmdClose, 0);
            command_.reset ();
          }
      }

      void run ()
      {
        HANDLE const waits[] {dataReady_.get (), wake_.get (), process_.get ()};
        std::vector<char> buffer (1 << 20);
        size_t have = 0;
        bool finished = false;         // il processo del ponte non c'e' piu'; quello che resta nella pipe si legge lo stesso
        while (!leave_)
          {
            DWORD available = 0;
            PeekNamedPipe (data_.get (), nullptr, 0, nullptr, &available, nullptr);
            if (available)
              {
                DWORD got = 0;
                if (!ReadFile (data_.get (), buffer.data () + have,
                               DWORD (std::min<size_t> (available, buffer.size () - have)), &got, nullptr)) got = 0;
                have += got;
                if (!parse (buffer, have))
                  {
                    LOG_ERROR ("ExtIO: dati del ponte rovinati, lo chiudo");
                    TerminateProcess (process_.get (), 4);
                    WaitForSingleObject (process_.get (), 500);
                    break;
                  }
              }
            else
              {
                if (finished) break;
                tell ([] (extio::Listener& l) {l.flush ();});
                // i 100 ms sono una riserva: dati, comandi e fine del ponte svegliano subito
                finished = WaitForMultipleObjects (3, waits, FALSE, 100) == WAIT_OBJECT_0 + 2;
              }
            sendCommands ();
          }
        {
          std::lock_guard<std::mutex> lock {mutex_};
          if (close_) return;
        }
        DWORD code = 0;
        GetExitCodeProcess (process_.get (), &code);
        LOG_ERROR ("ExtIO: il ponte e' finito da solo, codice 0x" << QString::number (code, 16));
        auto const why = QCoreApplication::translate ("nbm::SdrAudioInput", "the ExtIO DLL stopped working (error 0x%1): reopen the SDR source to try again").arg (code, 0, 16);
        if (heard_) gone (why);
        else noBridge (why);           // non ha detto niente: non e' arrivato nemmeno a caricare la DLL
      }

      // al motore, finche' non ci ha lasciati (mute)
      template<typename F> void tell (F f)
      {
        std::lock_guard<std::mutex> lock {listen_};
        if (listener_) f (*listener_);
      }
      void gone (QString const& why) {tell ([&] (extio::Listener& l) {l.gone (why);});}
      void noBridge (QString const& why) {tell ([&] (extio::Listener& l) {l.noBridge (why);});}

      // passa al motore i messaggi interi e tiene il resto; false = flusso rovinato
      bool parse (std::vector<char>& buffer, size_t& have)
      {
        size_t at = 0, whole = 0;
        while (have - at >= sizeof (NbmExtIoHeader))
          {
            NbmExtIoHeader head;
            std::memcpy (&head, buffer.data () + at, sizeof head);
            if (head.magic != NBM_EXTIO_MAGIC || head.size > NBM_EXTIO_MAX_SIZE) return false;
            whole = sizeof head + NBM_EXTIO_PAD (head.size);
            if (have - at < whole) break;
            heard_ = true;
            char const * const body = buffer.data () + at + sizeof head;
            if (!keeper_ || !keeper_->message (head, body)) tell ([&] (extio::Listener& l) {l.message (head, body);});
            at += whole;
          }
        have -= at;
        if (at && have) std::memmove (buffer.data (), buffer.data () + at, have);
        if (buffer.size () < whole) buffer.resize (whole);
        return true;
      }

      std::mutex listen_;              // listener_. Mai con mutex_
      extio::Listener * listener_ {nullptr};
      int const bits_;
      int closeMs_ {2500};
      std::unique_ptr<extio::SettingsKeeper> keeper_;   // voce 813: da start () solo nel thread
      bool heard_ {false};             // solo nel thread: almeno un messaggio
      Handle wake_, process_;          // process_ nasce nel thread: gli altri lo leggono con mutex_
      Handle command_, data_, dataReady_;
      std::thread thread_;
      std::atomic<bool> leave_ {false};
      std::mutex mutex_;               // e i comandi in attesa: vale l'ultimo
      bool center_ {false}, close_ {false};
      int show_ {-1};
      int index_[NbmExtIoControlKinds] {-1, -1, -1};
      quint32 seq_ {0};
      double hz_ {0};
    };
  }

  QString extio::bridgeProgram (int bits)
  {
    auto const name = QString::number (bits);
    auto const forced = qEnvironmentVariable (("NBM_EXTIO" + name).toLatin1 ().constData ());
    return forced.isEmpty () ? QCoreApplication::applicationDirPath () + QString {"/extio%1/nbm-extio%1.exe"}.arg (name) : forced;
  }

  std::unique_ptr<extio::Link> extio::makeBridgeLink (int bits) {return std::unique_ptr<extio::Link> {new BridgeLink {bits}};}
}
#endif
