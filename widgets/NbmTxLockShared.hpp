// NBMODES-IC8TEM - blocco della TX fra istanze (GPLv3)
// IC8TEM-Claude (10/12, voce 212): la memoria condivisa con nome di un gruppo di blocco. Idea dal «transmit
// interlock» di WS-Hub di WA1HCO (github.com/wa1hco/WS-Hub), codice scritto da zero. Logica in NbmTxLock.hpp.
// Windows: CreateFileMapping con nome nello spazio «Local\» (sessione dell'utente; Windows 2000 e seguenti),
// nessun semaforo. Altri sistemi: QSharedMemory (senza lock()). Niente rete. Si crea solo se l'opzione e' accesa.
#ifndef NBM_TX_LOCK_SHARED_HPP
#define NBM_TX_LOCK_SHARED_HPP

#include <QString>
#include <memory>
#include "NbmTxLock.hpp"

namespace nbm
{
  namespace txlock
  {
    class Shared
    {
    public:
      // observer = solo per guardare (finestra delle opzioni): non prende e non libera mai, anche nello stesso processo
      Shared (QString const& group, QString const& ownerName, bool observer = false);
      ~Shared ();                       // libera il gruppo se e' ancora nostro (non l'osservatore)
      Shared (Shared const&) = delete;
      Shared& operator = (Shared const&) = delete;

      bool ok () const {return block_ != nullptr;}
      QString group () const {return group_;}
      // all'avvio della TX. waitFresh = per quanto vale l'attesa di un'altra istanza per il turno alternato (decimi)
      Outcome acquire (quint32 waitFresh = kExpireTicks);
      bool refresh ();                  // durante la TX; false = gruppo perso
      bool release ();                  // a fine TX
      bool mine () const;               // il gruppo e' nostro adesso
      quint32 holderPid () const;       // chi trasmette adesso (0 = nessuno, o scaduto, o processo morto)
      qint32 holderAgeTicks () const;   // eta' del suo battito in decimi
      QString holderName () const;      // nome dell'istanza che trasmette, se l'ha scritto

      static quint32 nowTicks ();       // decimi di secondo da un orologio monotono comune ai processi
      static bool alive (quint32 pid);
      static quint32 myPid ();

    private:
      struct Block;
      void writeName ();
      QString group_;
      QString owner_;
      bool observer_ {false};
      quint32 yieldSince_ {0};          // da quando questa istanza sta cedendo il turno (NbmTxLock.hpp, yieldTurn)
      Block * block_ {nullptr};
      void * handle_ {nullptr};
    };
  }
}

#endif
