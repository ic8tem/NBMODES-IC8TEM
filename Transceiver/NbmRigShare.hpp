// NBMODES-IC8TEM - una radio, un solo NBMODES che la comanda (GPLv3)
// IC8TEM-Claude (17/12, voce 485, decisione di IC8TEM via sessione generale: con due NBMODES aperti sulla stessa radio
// (stessa porta CAT, o stesso host e porta TCI) il secondo «Avvisa e parte senza CAT», riceve solo l'audio, non comanda
// la radio e non trasmette; IC8TEM: «Stanotte, anche se si ritarda»). Prima i due programmi si contendevano la porta
// (CAT seriale: «Access denied / is already open» e riconnessioni senza fine, voce 479) o, col TCI, comandavano tutti e
// due lo stesso ricevitore di ExpertSDR (VFO e PTT dell'uno sotto i piedi dell'altro).
// Il blocco e' un QLockFile per radio nella cartella temporanea, come il blocco dell'istanza (main.cpp, voce 479): i
// blocchi orfani (processo morto, o PID riusato da un altro programma) li toglie QLockFile da solo.
// Funzioni pure: le prova test_nbm_rig_share.
#ifndef NBM_RIG_SHARE_HPP
#define NBM_RIG_SHARE_HPP

#include <QString>
#include <QFile>
#include <QLockFile>
#include <QThread>

namespace nbm
{
  namespace rigshare
  {
    // solo lettere, cifre e «-», minuscolo (nome di file uguale per tutte le istanze)
    inline QString clean (QString const& text)
    {
      QString out;
      for (QChar c : text.trimmed ().toLower ())
        out += (c.isLetterOrNumber () && c.unicode () < 128) ? c : QChar {'-'};
      while (out.contains (QStringLiteral ("--"))) out.replace (QStringLiteral ("--"), QStringLiteral ("-"));
      while (out.startsWith ('-')) out.remove (0, 1);
      while (out.endsWith ('-')) out.chop (1);
      return out;
    }

    // chiave della radio per il blocco fra istanze; vuota = niente da bloccare.
    //   TCI:  host (localhost per 127.0.0.1, ::1 e vuoto), porta (di serie 40001) e ricevitore (#N nell'indirizzo; senza,
    //         RX1 per TCI-client1 e RX2 per TCI-client2, come TCITransceiver::do_start). Due NBMODES su RX1 e RX2 dello
    //         stesso SDR sono un uso normale: chiavi diverse.
    //   CAT seriale: la porta (COM4 = com4 = \\.\COM4).
    //   Il resto (None, rigctld in rete, Omni-Rig, DX Lab, HRD, FLRig...) puo' servire piu' programmi: niente blocco.
    inline QString key (QString const& rigName, bool tci, QString const& tciAddress, bool serialCat, QString const& serialPort)
    {
      if (tci)
        {
          QString address = tciAddress.trimmed ();
          int receiver = rigName.endsWith (QLatin1Char ('2')) ? 2 : 1;
          int const hash = address.lastIndexOf ('#');
          if (hash >= 0)
            {
              bool ok = false;
              int const n = address.mid (hash + 1).trimmed ().toInt (&ok);
              if (ok && n >= 1) receiver = n;
              address = address.left (hash).trimmed ();
            }
          if (address.startsWith (QStringLiteral ("ws://"), Qt::CaseInsensitive)) address = address.mid (5);
          QString host = address;
          int port = 40001;
          int const colon = address.lastIndexOf (':');
          if (colon >= 0 && address.count (':') == 1)
            {
              bool ok = false;
              int const p = address.mid (colon + 1).toInt (&ok);
              if (ok && p > 0) port = p;
              host = address.left (colon);
            }
          host = host.trimmed ().toLower ();
          if (host.startsWith ('[') && host.endsWith (']')) host = host.mid (1, host.size () - 2);
          if (host.isEmpty () || host == QStringLiteral ("127.0.0.1") || host == QStringLiteral ("::1"))
            host = QStringLiteral ("localhost");
          return QStringLiteral ("tci-%1-%2-rx%3").arg (clean (host)).arg (port).arg (receiver);
        }
      if (serialCat)
        {
          QString port = serialPort.trimmed ();
          if (port.startsWith (QStringLiteral ("\\\\.\\"))) port = port.mid (4);
          port = clean (port);
          if (port.isEmpty () || port == QStringLiteral ("none")) return {};
          return QStringLiteral ("cat-") + port;
        }
      return {};
    }

    // nome del file di blocco (nella cartella temporanea, la stessa per tutte le istanze)
    inline QString lockFileName (QString const& key)
    {
      return key.isEmpty () ? QString {} : QStringLiteral ("NBMODES-radio-%1.lock").arg (key);
    }

    // per tutta la sessione: una radio trovata in mano a un altro NBMODES resta «solo ascolto» finche' l'operatore non
    // sceglie un'altra radio o porta (decisione: «parte senza CAT» per quella sessione, il .ini non cambia)
    class Session
    {
    public:
      enum class Step {Free, TryLock, Keep, ListenOnly};
      // esito di QLockFile::tryLock: presa; di un altro NBMODES vivo (gli orfani li ha gia' tolti QLockFile); errore
      // (cartella non scrivibile, file illeggibile...)
      enum class Lock {Taken, Busy, Error};

      // prima di aprire la radio con questa chiave: cosa fare
      Step before (QString const& key) const
      {
        if (key.isEmpty ()) return Step::Free;
        if (key == denied_) return Step::ListenOnly;
        if (key == held_) return Step::Keep;
        return Step::TryLock;
      }

      // esito del tentativo: true = presa; false = di un altro NBMODES (ListenOnly da qui in poi per questa chiave)
      void locked (QString const& key, bool ok)
      {
        if (ok) {held_ = key; denied_.clear ();}   // revisione: presa un'altra radio, quella negata si riprova
        else denied_ = key;
      }

      void released () {held_.clear ();}

      // dopo il tentativo: cosa fare della radio. Taken -> Keep (avvio di sempre); Busy -> ListenOnly; Error -> Free:
      // non si sa niente degli altri, l'avvio resta quello di sempre (lo scrive nel registro chi chiama) e alla
      // prossima apertura si riprova
      Step after (QString const& key, Lock result)
      {
        switch (result)
          {
          case Lock::Taken: locked (key, true); return Step::Keep;
          case Lock::Busy: locked (key, false); return Step::ListenOnly;
          case Lock::Error: break;
          }
        return Step::Free;
      }

      // la radio aperta ora e' in solo ascolto?
      bool listenOnly (QString const& key) const {return !key.isEmpty () && key == denied_;}
      QString const& held () const {return held_;}
      QString const& denied () const {return denied_;}

    private:
      QString held_;
      QString denied_;
    };

    // revisione: prende il blocco della radio. Taken: nostro. Busy: di un altro NBMODES vivo (pid e app letti).
    // Error: cartella non scrivibile o blocco presente ma illeggibile (si apre la radio come sempre).
    // Su Windows chi tiene un QLockFile lo tiene aperto senza permesso di cancellarlo: se il file si cancella era
    // orfano anche quando QLockFile non lo riconosce (PID riusato da un altro NBMODES, file vuoto o rovinato).
    // Un file appena creato da una copia che parte nello stesso istante puo' essere ancora vuoto: si rilegge dopo 200 ms.
    inline Session::Lock take (QLockFile& lock, QString const& path, qint64 * pid, QString * app)
    {
      if (lock.tryLock (0)) return Session::Lock::Taken;
      if (lock.error () != QLockFile::LockFailedError) return Session::Lock::Error;
#ifdef Q_OS_WIN
      if (QFile::remove (path) && lock.tryLock (0)) return Session::Lock::Taken;
#else
      Q_UNUSED (path);
#endif
      QString host;
      for (int i = 0; i < 2; ++i)
        {
          if (lock.getLockInfo (pid, &host, app)) return Session::Lock::Busy;
          if (!i) QThread::msleep (200);
        }
      return Session::Lock::Error;
    }

    // IC8TEM-Claude (18/12, voce 491, IC8TEM: i pezzi «per dopo la 1.11.0» si fanno ora; restavano dalla 485):
    //  - Test CAT nella copia in solo ascolto: la radio aperta e' la «None», che risponde sempre, e il pulsante
    //    diventava verde. Ora dice «Radio gia' in uso» e resta rosso (testCatGreen);
    //  - Test CAT su un'altra porta libera con le Impostazioni aperte: prima riaccendeva subito Abilita TX, Tune e CQ,
    //    anche se poi si annullava. Ora la finestra principale resta in solo ascolto, con il ritorno «in sospeso»,
    //    fino all'OK (afterOpen, okReleasesListenOnly).
    // Stato visto dalla finestra principale (rig_listen_only) dopo un'apertura della radio.
    struct Shown
    {
      bool listenOnly;   // TX, Tune e CQ fermi
      bool pendingOff;   // la radio aperta adesso e' libera, ma il solo ascolto si toglie solo con OK
    };
    //  shownListenOnly: stato visto finora; openedListenOnly: la radio aperta adesso e' la «None» del solo ascolto;
    //  settingsOpen: le Impostazioni sono aperte (Test CAT, oppure OK/Annulla non ancora finiti)
    inline Shown afterOpen (bool shownListenOnly, bool openedListenOnly, bool settingsOpen)
    {
      if (openedListenOnly) return {true, false};
      if (shownListenOnly && settingsOpen) return {true, true};
      return {false, false};
    }
    // OK nelle Impostazioni con il ritorno in sospeso: la TX torna solo se la radio confermata e' nostra (Keep) o non ha
    // porte da bloccare (Free); se e' ancora quella negata (ListenOnly) o non e' stata aperta (TryLock) si resta fermi
    inline bool okReleasesListenOnly (bool pendingOff, Session::Step committed)
    {
      return pendingOff && (committed == Session::Step::Keep || committed == Session::Step::Free);
    }
    // il pulsante Test CAT diventa verde solo se risponde una radio vera, non la «None» del solo ascolto
    inline bool testCatGreen (bool online, bool openedListenOnly) {return online && !openedListenOnly;}
  }
}

#endif
