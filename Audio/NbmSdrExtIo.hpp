// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): il motore ExtIO
// (NbmSdrExtIo.cpp) e i suoi due collegamenti alla DLL: col ponte a 32 o a 64 bit (NbmSdrExtIoBridge.cpp) o dentro
// NBMODES (stessa architettura, se il suo ponte manca). Tutti e due portano gli stessi messaggi, quelli di NbmExtIoBridge.h.
#ifndef NBM_SDR_EXTIO_HPP
#define NBM_SDR_EXTIO_HPP

#include <QByteArray>
#include <QList>
#include <QString>
#include <QtGlobal>
#include <atomic>
#include <memory>
#include <mutex>
#include <thread>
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
      QString settings;                // file delle regolazioni; vuoto = non si conservano
    };

    // IC8TEM-Claude (29/12, voce 813, IC8TEM: «Sì, preparale»): le regolazioni della DLL
    // (ExtIoGetSetting, ExtIoSetSetting) fra un'apertura e l'altra. Il file, JSON, lo scrive NBMODES e non il ponte, e solo quando
    // la DLL le ha date tutte: se si pianta a meta' resta quello buono. Ce n'e' una parte per ogni DLL, col nome del suo file.
    // Lo tiene il collegamento e non il motore: quelle finali arrivano mentre la DLL si chiude, e il motore se n'e' gia' andato.
    class SettingsKeeper
    {
    public:
      SettingsKeeper (QString const& file, QString const& dll);
      ~SettingsKeeper ();              // aspetta che il file sia scritto: chi riapre lo deve trovare
      QByteArray load ();              // i valori uno dopo l'altro, ognuno col suo zero; vuoto = niente da rimettere
      // vero = era per lui (NbmExtIoMsgSetting, NbmExtIoMsgSettings). Non aspetta il disco: chi chiama porta anche i campioni
      bool message (NbmExtIoHeader const& head, void const * data);

    private:
      void write ();                   // thread writer_
      QString const file_, dll_;
      QList<QByteArray> coming_, last_;   // quelle che stanno arrivando, e le ultime scritte o lette
      std::mutex mutex_;               // pending_ e writing_
      QList<QByteArray> pending_;
      bool writing_ {false};
      std::atomic<bool> failed_ {false};   // l'ultima scrittura non e' riuscita: si riprova anche con gli stessi valori
      std::thread writer_;
    };

    // chi riceve i messaggi della DLL (il motore): da un altro thread, mai dopo Link::mute ()
    class Listener
    {
    public:
      virtual void message (NbmExtIoHeader const& head, void const * data) = 0;
      virtual void flush () = 0;                       // fine di un gruppo di messaggi
      virtual void gone (QString const& why) = 0;      // il collegamento e' finito da solo (testo gia' tradotto)
      virtual void noBridge (QString const& why) {gone (why);}   // il programma ponte manca o non e' partito (voce 813)
    protected:
      ~Listener () = default;
    };

    class Link
    {
    public:
      virtual ~Link () = default;
      virtual void start (Params const&, Listener *) = 0;   // non aspetta niente: il saluto, o l'errore (gone), arriva dopo
      virtual void mute () = 0;                        // il motore lascia; al piu' aspetta il messaggio che sta ricevendo
      // Dopo mute (), in un thread a parte (voce 707): aspetta che la DLL si chiuda e lasci la radio, cosi' un altro motore non si
      // apre insieme a lei. Al piu' closeMs; se non aveva finito di aprirsi (opened falso) di piu'
      virtual void stop (bool opened) = 0;
      virtual void setCenter (quint32 seq, double hz) = 0;                   // non aspetta mai
      virtual void showGui (bool on) = 0;
      virtual void setControl (int kind, int index) = 0;                     // NbmExtIoAtt, NbmExtIoMgc, NbmExtIoAgc
    };

    std::unique_ptr<Link> makeDirectLink ();
    std::unique_ptr<Link> makeBridgeLink (int bits = 32);
    // Il programma ponte per le DLL a 32 o a 64 bit. In una cartella sua, non accanto a nbmodes.exe: una DLL che ne carica
    // un'altra per nome (libusb-1.0.dll) la cerca per prima dov'e' l'eseguibile, e accanto a NBMODES c'e' quella di NBMODES.
    // Per le prove: NBM_EXTIO32, NBM_EXTIO64
    QString bridgeProgram (int bits);
  }
}

#endif
