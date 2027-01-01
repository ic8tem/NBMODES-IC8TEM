// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (1/1/2027, voce 926): vedi NbmPttGuard.hpp
#include "Transceiver/NbmPttGuard.hpp"

#include "Transceiver/NbmRigShare.hpp"

#ifdef Q_OS_WIN
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

#include "Logger.hpp"

#include <windows.h>
#endif

namespace nbm
{
  namespace pttguard
  {
    QString radioKey (QString const& rigName, bool tci, QString const& tciAddress, bool serialCat, QString const& serialPort,
                      bool network, QString const& networkAddress)
    {
      if (tci || serialCat) return rigshare::key (rigName, tci, tciAddress, serialCat, serialPort);
      if (!network) return {};
      auto address = networkAddress.trimmed ().toLower ();
      for (auto const& local : {QStringLiteral ("127.0.0.1"), QStringLiteral ("[::1]")})
        if (address.startsWith (local)) address = QStringLiteral ("localhost") + address.mid (local.size ());
      if (address.startsWith (QLatin1Char (':'))) address = QStringLiteral ("localhost") + address;
      return QStringLiteral ("net-%1-%2").arg (rigshare::clean (rigName), rigshare::clean (address));
    }

#ifdef Q_OS_WIN
    namespace
    {
      QString objectName (wchar_t const * prefix, char const * radio)
      {
        return QString::fromWCharArray (prefix) + QString::fromLatin1 (radio);
      }

      wchar_t const * wide (QString const& s) {return reinterpret_cast<wchar_t const *> (s.utf16 ());}

      bool putWide (wchar_t * to, int room, QString const& from)
      {
        if (from.size () >= room) return false;
        to[from.toWCharArray (to)] = 0;
        return true;
      }

      class WindowsKeeper final : public Keeper
      {
      public:
        WindowsKeeper (QString const& exe, QString const& log)
          : exe_ {exe.isEmpty () ? QDir {QCoreApplication::applicationDirPath ()}.absoluteFilePath (QStringLiteral ("nbm-ptt-guard.exe")) : exe}
          , log_ {log.isEmpty () ? QDir {QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation)}
                                     .absoluteFilePath (QStringLiteral ("NBMODES-ptt-guard.log")) : log}
        {
        }

        ~WindowsKeeper ()
        {
          closed (token_);
          dismiss ();
        }

        unsigned opening (char const * radio) override
        {
          closed (token_);
          // si apre un'altra radio: il piano di quella di prima non vale piu', la' puo' trasmettere un altro programma
          if (shared_ && armed () && std::strcmp (shared_->plan.radio, radio)) released ();
          in_use_ = CreateEventW (nullptr, TRUE, FALSE, wide (objectName (kInUsePrefix, radio)));
          // il guardiano di una copia appena finita sta togliendo il PTT: la porta e' sua ancora per poco
          if (auto const turn = CreateMutexW (nullptr, FALSE, wide (objectName (kActingPrefix, radio))))
            {
              auto got = WaitForSingleObject (turn, 0);
              if (WAIT_TIMEOUT == got)
                {
                  LOG_WARN ("voce 926: il guardiano del PTT sta riportando la radio in ricezione, aspetto che finisca");
                  got = WaitForSingleObject (turn, 8000);   // meno dei 10 s che la chiusura di NBMODES concede al thread della radio
                }
              if (WAIT_OBJECT_0 == got || WAIT_ABANDONED == got) ReleaseMutex (turn);
              CloseHandle (turn);
            }
          return ++token_;
        }

        void opened (bool covered) override
        {
          if (covered) ensure ();
          else if (shared_ && !shared_->armed) dismiss ();
        }

        void closed (unsigned token) override
        {
          if (token != token_) return;   // annuncio di una radio aperta dopo: resta
          if (in_use_) CloseHandle (in_use_);
          in_use_ = nullptr;
        }

        void keying (Plan const& plan) override
        {
          if (!ensure ()) return;
          InterlockedExchange (&shared_->armed, 0);   // mai un piano scritto a meta'
          shared_->plan = plan;
          InterlockedExchange (&shared_->armed, 1);
          armed () = true;
        }

        void released () override
        {
          armed () = false;
          if (shared_) InterlockedExchange (&shared_->armed, 0);
        }

      private:
        // chiusura normale, o radio che non ne ha bisogno
        void dismiss ()
        {
          armed () = false;
          if (quit_) {SetEvent (quit_); CloseHandle (quit_);}
          if (shared_) UnmapViewOfFile (shared_);
          if (map_) CloseHandle (map_);
          if (process_) CloseHandle (process_);
          quit_ = map_ = process_ = nullptr;
          shared_ = nullptr;
        }

        bool ensure ()
        {
          if (process_ && WAIT_TIMEOUT == WaitForSingleObject (process_, 0)) return true;
          if (process_)
            {
              // un antivirus che lo chiude ogni volta: dopo tre volte basta, avviarlo prima di ogni TX la ritarderebbe
              ++failures_;
              LOG_WARN ("voce 926: il guardiano del PTT si e' chiuso da solo (volta " << failures_ << " di 3)");
            }
          dismiss ();
          if (failures_ >= 3) return false;   // antivirus o file mancante: si trasmette lo stesso, come prima della voce 926
          if (start ()) return true;
          ++failures_;
          LOG_WARN ("voce 926: guardiano del PTT non avviato (" << exe_.toStdString () << ", errore " << error_
                    << "): se NBMODES cade in TX la radio va riportata in ricezione a mano");
          dismiss ();
          return false;
        }

        bool start ()
        {
          FILETIME created, ended, kernel, user, now;
          GetProcessTimes (GetCurrentProcess (), &created, &ended, &kernel, &user);
          GetSystemTimeAsFileTime (&now);
          static LONG count;
          auto const suffix = QStringLiteral ("%1-%2-%3").arg (GetCurrentProcessId ()).arg (now.dwLowDateTime, 0, 16)
            .arg (InterlockedIncrement (&count));
          auto const name = QString::fromWCharArray (kSharedPrefix) + suffix;
          map_ = CreateFileMappingW (INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof (Shared), wide (name));
          if (map_) shared_ = static_cast<Shared *> (MapViewOfFile (map_, FILE_MAP_READ | FILE_MAP_WRITE, 0, 0, sizeof (Shared)));
          quit_ = CreateEventW (nullptr, TRUE, FALSE, wide (name + QString::fromWCharArray (kQuitSuffix)));
          if (!shared_ || !quit_) {error_ = GetLastError (); return false;}
          shared_->magic = kMagic;
          shared_->version = kVersion;
          shared_->size = sizeof (Shared);
          shared_->parentPid = GetCurrentProcessId ();
          shared_->parentCreated = quint64 (created.dwHighDateTime) << 32 | created.dwLowDateTime;
          for (auto const dll : {L"libhamlib-4.dll", L"libhamlib-5.dll"})
            if (auto const module = GetModuleHandleW (dll))
              if (GetModuleFileNameW (module, shared_->hamlib, 520) >= 520) shared_->hamlib[0] = 0;
          QDir {}.mkpath (QFileInfo {log_}.absolutePath ());
          putWide (shared_->log, 520, QDir::toNativeSeparators (log_));

          auto const program = QDir::toNativeSeparators (exe_);
          auto command = (QLatin1Char ('"') + program + QStringLiteral ("\" ") + suffix).toStdWString ();
          auto const folder = QDir::toNativeSeparators (QFileInfo {exe_}.absolutePath ());
          STARTUPINFOW startup {};
          startup.cb = sizeof startup;
          startup.dwFlags = STARTF_FORCEOFFFEEDBACK;
          PROCESS_INFORMATION info {};
          // niente ereditato (bInheritHandles falso) e fuori dai job di NonInheritingProcess, che chiudono i decoder con NBMODES
          if (!CreateProcessW (wide (program), &command[0], nullptr, nullptr, FALSE, 0, nullptr, wide (folder), &startup, &info))
            {
              error_ = GetLastError ();
              return false;
            }
          // se NBMODES sparisce mentre il guardiano si sta ancora avviando, memoria, evento e processo finirebbero prima che lui li
          // apra, e non saprebbe che c'era un PTT acceso: una copia dei riferimenti dentro di lui li tiene vivi
          auto const self = GetCurrentProcess ();
          HANDLE theirs;
          if (!DuplicateHandle (self, map_, info.hProcess, &theirs, 0, FALSE, DUPLICATE_SAME_ACCESS)
              || !DuplicateHandle (self, quit_, info.hProcess, &theirs, SYNCHRONIZE, FALSE, 0)
              || !DuplicateHandle (self, self, info.hProcess, &theirs, SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, 0))
            LOG_WARN ("voce 926: riferimenti non passati al guardiano del PTT, errore " << GetLastError ());
          CloseHandle (info.hThread);
          process_ = info.hProcess;
          LOG_INFO ("voce 926: guardiano del PTT avviato, processo " << info.dwProcessId);
          return true;
        }

        QString exe_, log_;
        HANDLE in_use_ {nullptr}, map_ {nullptr}, quit_ {nullptr}, process_ {nullptr};
        Shared * shared_ {nullptr};
        int failures_ {0};
        unsigned token_ {0};
        DWORD error_ {0};
      };
    }

    std::unique_ptr<Keeper> makeKeeper (QString const& exe, QString const& log)
    {
      return std::unique_ptr<Keeper> {new WindowsKeeper {exe, log}};
    }
#else
    std::unique_ptr<Keeper> makeKeeper (QString const&, QString const&)
    {
      return {};
    }
#endif
  }
}
