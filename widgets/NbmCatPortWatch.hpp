// NBMODES-IC8TEM - porta COM del CAT che sparisce e ricompare (GPLv3)
// IC8TEM-Claude (18/12, voce 499, IC8TEM: «Riconnette da solo»): cavo USB-seriale della radio staccato (o radio con la
// porta USB interna spenta). Prima: Hamlib dava un errore (o restava fermo nel driver e dopo 45 s compariva l'avviso
// della voce 479), poi i tentativi della voce 31 riaprivano a vuoto una porta che non c'era, ogni 5 s per un minuto e
// poi ogni 30 s: al ritorno del cavo si poteva aspettare fino a mezzo minuto. Ora, finche' la porta manca dall'elenco
// del sistema, NBMODES non tenta di aprirla: guarda ogni 5 s se e' tornata (e subito, su Windows, al messaggio dei
// dispositivi cambiati) e appena ricompare riapre il CAT. La TX resta spenta finche' non la riaccende l'operatore.
// Con la copia in solo ascolto (voce 485) la porta da guardare e' vuota: non si riconnette mai.
// Funzioni pure, senza Qt Widgets ne' porte vere: le prova test_nbm_cat_port.
#ifndef NBM_CAT_PORT_WATCH_HPP
#define NBM_CAT_PORT_WATCH_HPP

#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QtGlobal>

namespace nbm
{
  namespace catport
  {
    static constexpr qint64 kPollMs = 5000;         // porta mancante: un controllo ogni 5 s (IC8TEM)
    static constexpr qint64 kSettleMs = 1500;       // porta tornata: il driver USB si assesta prima di aprirla

    // nome confrontabile: «\\.\COM12» e «com12» sono la stessa porta di «COM12»; «/dev/ttyUSB0» resta com'e'
    inline QString normalized (QString port)
    {
      port = port.trimmed ();
      if (port.startsWith (QStringLiteral ("\\\\.\\"))) port = port.mid (4);
      if (port.startsWith (QLatin1Char ('/'))) return port;
      return port.toUpper ();
    }

    // porta che si puo' guardare: COMn (Windows) o un percorso /dev/... (Linux, macOS). Vuota, «USB», nomi di rete:
    // no (li' l'errore arriva da Hamlib come sempre)
    inline bool watchable (QString const& port)
    {
      QString const p = normalized (port);
      if (p.startsWith (QStringLiteral ("/dev/"))) return true;
      static QRegularExpression const com {QStringLiteral ("^COM[0-9]{1,3}$")};
      return com.match (p).hasMatch ();
    }

    // la porta e' fra quelle del sistema? available = nomi dati dal sistema (portName e systemLocation)
    inline bool listed (QStringList const& available, QString const& port)
    {
      QString const want = normalized (port);
      for (auto const& a : available)
        if (normalized (a) == want) return true;
      return false;
    }

    enum class Act {Nothing, Lost, Back};

    class Watch
    {
    public:
      // port    = porta del CAT da guardare (vuota: CAT non seriale, solo ascolto, nessuna radio)
      // present = la porta e' fra quelle del sistema adesso
      // inUse   = CAT aperto o in riconnessione: solo allora una porta che manca vuol dire «cavo staccato»
      // Lost: porta appena sparita (chiudere il CAT, spegnere la TX, niente tentativi d'apertura);
      // Back: porta tornata (riaprire il CAT).
      // Lost solo per una porta vista almeno una volta nell'elenco del sistema: certe porte virtuali (driver che non
      // si registrano fra le porte di sistema) non ci sono mai, e li' i guasti restano quelli di sempre (voce 31)
      Act check (qint64 now, QString const& port, bool present, bool inUse)
      {
        if (!watchable (port))
          {
            reset ();
            return Act::Nothing;
          }
        if (missing_ && normalized (port) != normalized (port_)) reset ();   // porta cambiata nelle Impostazioni
        lastCheck_ = now;
        if (present) seen_ = normalized (port);
        if (!present)
          {
            if (missing_ || !inUse || seen_ != normalized (port)) return Act::Nothing;
            missing_ = true;
            port_ = port;
            since_ = now;
            return Act::Lost;
          }
        if (!missing_) return Act::Nothing;
        missing_ = false;
        lastDownMs_ = now - since_;
        return Act::Back;
      }

      // porta mancante: e' ora del controllo dei 5 s?
      bool pollDue (qint64 now) const {return missing_ && now - lastCheck_ >= kPollMs;}
      bool missing () const {return missing_;}
      bool seen (QString const& port) const {return !seen_.isEmpty () && seen_ == normalized (port);}
      QString port () const {return port_;}
      qint64 downMs (qint64 now) const {return missing_ ? now - since_ : 0;}
      qint64 lastDownMs () const {return lastDownMs_;}   // durata dell'ultima assenza (dopo Back)
      // l'operatore ha tolto la radio o spento il CAT: niente piu' da aspettare
      void reset () {missing_ = false; port_.clear ();}

    private:
      bool missing_ {false};
      QString port_;
      QString seen_;   // ultima porta vista nell'elenco del sistema (resta anche dopo reset)
      qint64 since_ {0};
      qint64 lastCheck_ {0};
      qint64 lastDownMs_ {0};
    };
  }
}

#endif
