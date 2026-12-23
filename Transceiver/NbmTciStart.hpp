#ifndef NBM_TCI_START_HPP
#define NBM_TCI_START_HPP

// IC8TEM-Claude (22/12, voce 521, registro di IW2DNI, IC8TEM: «Sì, segnale»): il server TCI che accetta il collegamento
// e lo chiude subito (porta di un altro servizio, un altro programma che la usa, limite di client) dava a ogni tentativo
// lo stesso «Connessione TCI chiusa durante l'avvio», che non dice dove guardare. Al terzo di fila sullo stesso indirizzo
// il testo lo dice. Ogni apertura crea un TCITransceiver nuovo: il conto sta fuori dall'oggetto (openings ()), usato solo
// dai thread della radio e protetto da un mutex perche' quello di prima puo' ancora chiudersi. Prova: test_nbm_tci_ptt.

#include <QMutex>
#include <QMutexLocker>
#include <QString>

namespace nbm
{
  namespace tcistart
  {
    constexpr int kClosedInARow = 3;

    class Openings
    {
    public:
      // avvio finito perche' il server ha chiuso il collegamento; true: e' almeno il terzo di fila su questo indirizzo
      bool closed (QString const& address)
      {
        QMutexLocker lock {&mutex_};
        if (address != address_)
          {
            address_ = address;
            closed_ = 0;
          }
        if (closed_ < kClosedInARow) ++closed_;
        return closed_ >= kClosedInARow;
      }

      // radio aperta, o avvio fallito per un altro motivo: la serie riparte
      void other ()
      {
        QMutexLocker lock {&mutex_};
        closed_ = 0;
      }

    private:
      QMutex mutex_;
      QString address_;
      int closed_ {0};
    };

    inline Openings& openings ()
    {
      static Openings o;
      return o;
    }
  }
}

#endif
