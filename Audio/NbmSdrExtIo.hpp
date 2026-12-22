// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): il motore ExtIO
// (NbmSdrExtIo.cpp) e i suoi due collegamenti alla DLL: dentro NBMODES (stessa architettura) o col ponte a 32 bit
// (NbmSdrExtIoBridge.cpp). Tutti e due portano gli stessi messaggi, quelli di NbmExtIoBridge.h.
#ifndef NBM_SDR_EXTIO_HPP
#define NBM_SDR_EXTIO_HPP

#include <QString>
#include <QtGlobal>
#include <memory>
#include "Audio/NbmExtIoBridge.h"

namespace nbm
{
  namespace extio
  {
    struct Params
    {
      QString dll;                     // percorso assoluto
      double centerHz {0};
      double rate {0};                 // campionamento chiesto, vale solo con setRate
      bool setRate {false};
      bool showGui {false};
      int closeMs {2500};              // quanto puo' durare la chiusura della DLL
    };

    // chi riceve i messaggi della DLL (il motore): da un altro thread, mai dopo Link::mute ()
    class Listener
    {
    public:
      virtual void message (NbmExtIoHeader const& head, void const * data) = 0;
      virtual void flush () = 0;                       // fine di un gruppo di messaggi
      virtual void gone (QString const& why) = 0;      // il collegamento e' finito da solo (testo gia' tradotto)
    protected:
      ~Listener () = default;
    };

    class Link
    {
    public:
      virtual ~Link () = default;
      virtual void start (Params const&, Listener *) = 0;   // non aspetta niente: il saluto, o l'errore (gone), arriva dopo
      virtual void mute () = 0;                        // il motore lascia; al piu' aspetta il messaggio che sta ricevendo
      // Dopo mute (), in un thread a parte (voce 707). Con wait aspetta che la DLL si chiuda e lasci la radio, al piu' closeMs e
      // mezzo secondo anche se si e' piantata. Senza (DLL che si sta ancora aprendo, o che non risponde) no: finisce da sola, e
      // chi la riapre l'aspetta nel suo thread
      virtual void stop (bool wait) = 0;
      virtual void setCenter (quint32 seq, double hz) = 0;                   // non aspetta mai
      virtual void showGui (bool on) = 0;
    };

    std::unique_ptr<Link> makeDirectLink ();
    std::unique_ptr<Link> makeBridgeLink ();
  }
}

#endif
