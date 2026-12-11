// NBMODES-IC8TEM - blocco della TX fra istanze (GPLv3)
// IC8TEM-Claude (10/12, voce 212, IC8TEM: «si procedi»): memoria condivisa di un gruppo di blocco della TX. Idea dal
// «transmit interlock» di WS-Hub di WA1HCO (github.com/wa1hco/WS-Hub), codice scritto da zero.
// Nessun semaforo e nessuna attesa: un'istanza che muore mentre tiene il gruppo non lascia niente di appeso (il suo
// PID non esiste piu' e il gruppo si scavalca subito); una bloccata scade dopo kExpireTicks.
#include "NbmTxLockShared.hpp"

#include <QCoreApplication>
#include <cstring>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <sddl.h>
#else
#include <time.h>
#include <QSharedMemory>
#include <cerrno>
#include <signal.h>
#endif

namespace nbm
{
  namespace txlock
  {
    namespace
    {
      constexpr size_t kNameChars = 64;
    }

    struct Shared::Block
    {
      std::atomic<Word> word;            // proprietario | battito (vedi NbmTxLock.hpp)
      std::atomic<Word> waiter;          // ultima istanza rimasta fuori: PID | battito (turno alternato)
      std::atomic<quint32> lastOwner;    // PID di chi ha trasmesso per ultimo
      std::atomic<quint32> namePid;      // PID di chi ha scritto 'name' (0 = in scrittura)
      quint32 version;                   // 2
      char16_t name[kNameChars];         // nome dell'istanza che trasmette, solo da mostrare
    };

    Shared::Shared (QString const& group, QString const& ownerName, bool observer)
      : group_ {normalizeGroup (group)}
      , owner_ {ownerName}
      , observer_ {observer}
    {
      auto const name = sharedName (group_);
#ifdef Q_OS_WIN
      auto const wname = (QStringLiteral ("Local\\") + name).toStdWString ();
      // IC8TEM-Claude (11/12, revisione voce 212): permessi espliciti. Senza, la mappatura creata da un'istanza
      // avviata «come amministratore» ha il DACL e l'etichetta di integrita' alta dell'amministratore e un'istanza
      // normale non la puo' aprire (ERROR_ACCESS_DENIED): il blocco non funzionerebbe proprio fra quelle due. Qui:
      // utenti autenticati e SYSTEM, etichetta di integrita' media (Windows 7 la capisce; XP ignora la parte S:).
      SECURITY_ATTRIBUTES sa {};
      PSECURITY_DESCRIPTOR sd = nullptr;
      if (ConvertStringSecurityDescriptorToSecurityDescriptorW (L"D:(A;;GA;;;AU)(A;;GA;;;SY)S:(ML;;NW;;;ME)",
                                                                SDDL_REVISION_1, &sd, nullptr))
        {
          sa.nLength = sizeof sa;
          sa.lpSecurityDescriptor = sd;
          sa.bInheritHandle = FALSE;
        }
      HANDLE h = CreateFileMappingW (INVALID_HANDLE_VALUE, sd ? &sa : nullptr, PAGE_READWRITE, 0, DWORD (sizeof (Block)),
                                     wname.c_str ());
      if (sd) LocalFree (sd);
      if (!h) return;
      // una mappatura nuova e' piena di zeri (gruppo libero); se c'era gia' si vede quella degli altri
      void * view = MapViewOfFile (h, FILE_MAP_ALL_ACCESS, 0, 0, sizeof (Block));
      if (!view)
        {
          CloseHandle (h);
          return;
        }
      handle_ = h;
      block_ = static_cast<Block *> (view);
#else
      auto * sm = new QSharedMemory {name};
      if (!sm->attach ())
        {
          if (!sm->create (int (sizeof (Block))))
            {
              if (sm->error () != QSharedMemory::AlreadyExists || !sm->attach ())
                {
                  delete sm;
                  return;
                }
            }
          else
            std::memset (sm->data (), 0, sizeof (Block));
        }
      handle_ = sm;
      block_ = static_cast<Block *> (sm->data ());
#endif
    }

    Shared::~Shared ()
    {
      if (!block_) return;
      if (!observer_) release ();
#ifdef Q_OS_WIN
      UnmapViewOfFile (block_);
      CloseHandle (static_cast<HANDLE> (handle_));
#else
      delete static_cast<QSharedMemory *> (handle_);
#endif
    }

    quint32 Shared::nowTicks ()
    {
#ifdef Q_OS_WIN
      return quint32 (GetTickCount64 () / 100u);   // Vista e seguenti: va bene su Windows 7, comune a tutti i processi
#else
      // IC8TEM-Claude (11/12, CI Linux e macOS della 1.9.0: «cannot call member function msecsSinceReference»):
      // msecsSinceReference () non e' statica. Serve un orologio monotono uguale per tutti i processi:
      // CLOCK_MONOTONIC (Linux; macOS dalla 10.12, il pacchetto Intel parte dalla 10.13).
      struct timespec ts;
      clock_gettime (CLOCK_MONOTONIC, &ts);
      return quint32 ((quint64 (ts.tv_sec) * 1000u + quint64 (ts.tv_nsec) / 1000000u) / 100u);
#endif
    }

    quint32 Shared::myPid ()
    {
      return quint32 (QCoreApplication::applicationPid ());
    }

    bool Shared::alive (quint32 pid)
    {
      if (pid == 0) return false;
      if (pid == myPid ()) return true;
#ifdef Q_OS_WIN
      HANDLE p = OpenProcess (SYNCHRONIZE, FALSE, DWORD (pid));
      // IC8TEM-Claude (11/12, revisione voce 212): «morto» solo se il PID non esiste (ERROR_INVALID_PARAMETER); ogni
      // altro errore (accesso negato, processo protetto, ...) vale vivo: nel dubbio si aspetta la scadenza di 20 s,
      // mai due TX insieme
      if (!p) return GetLastError () != ERROR_INVALID_PARAMETER;
      DWORD const r = WaitForSingleObject (p, 0);
      CloseHandle (p);
      return r == WAIT_TIMEOUT;
#else
      return ::kill (pid_t (pid), 0) == 0 || errno == EPERM;
#endif
    }

    void Shared::writeName ()
    {
      block_->namePid.store (0);
      auto const n = owner_.left (int (kNameChars) - 1);
      std::memset (block_->name, 0, sizeof block_->name);
      std::memcpy (block_->name, n.utf16 (), size_t (n.size ()) * sizeof (char16_t));
      block_->version = 1;
      block_->namePid.store (myPid ());
    }

    Outcome Shared::acquire (quint32 waitFresh)
    {
      if (!block_ || observer_) return {Result::Acquired, myPid (), 0};   // memoria non disponibile: mai bloccare la TX per questo
      // turno alternato (NbmTxLock.hpp, acquireTurn)
      auto const out = acquireTurn (block_->word, block_->waiter, block_->lastOwner, myPid (), nowTicks (), waitFresh,
                                    yieldSince_, &Shared::alive);
      if (out.result == Result::Acquired) writeName ();
      return out;
    }

    bool Shared::refresh ()
    {
      return !block_ || observer_ || txlock::refresh (block_->word, myPid (), nowTicks ());
    }

    bool Shared::release ()
    {
      return block_ && !observer_ && releaseTurn (block_->word, block_->lastOwner, myPid ());
    }

    bool Shared::mine () const
    {
      return block_ && ownerOf (block_->word.load ()) == myPid ();
    }

    quint32 Shared::holderPid () const
    {
      return block_ ? holder (block_->word.load (), nowTicks (), &Shared::alive) : 0;
    }

    qint32 Shared::holderAgeTicks () const
    {
      return block_ ? ageOf (block_->word.load (), nowTicks ()) : 0;
    }

    QString Shared::holderName () const
    {
      auto const pid = holderPid ();
      if (!pid || block_->namePid.load () != pid) return {};
      char16_t copy[kNameChars];
      std::memcpy (copy, block_->name, sizeof copy);
      copy[kNameChars - 1] = 0;
      return QString::fromUtf16 (copy);
    }
  }
}
