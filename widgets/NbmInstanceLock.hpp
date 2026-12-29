// NBMODES-IC8TEM - blocco dell'istanza all'avvio (GPLv3)
// IC8TEM-Claude (17/12, voce 479, tester IK0LYL Gaetano, IC8TEM: «l'ho terminato con la X praticamente sperando che si
// riprendesse al riavvio mi è uscita quella dice vuoi una seconda istanza metti qui il nome della del dell'altra radio e
// quindi praticamente si è riavviato chiedendomi come se fosse la prima volta»): la 1.9.0 con il CAT in riconnessione
// da ore, chiusa con la X, e' rimasta viva senza finestre (il thread della radio non finiva e la chiusura lo aspettava
// senza limite), con il file di blocco ancora suo. Al riavvio il programma ha visto «NBMODES e' gia' aperto» e ha
// proposto solo la seconda istanza: Gaetano l'ha accettata ed e' ripartito con un .ini nuovo, come al primo avvio.
// Qui la scelta, in funzioni pure (le prova test_nbm_instance_lock): chi tiene il blocco e cosa fare.
#ifndef NBM_INSTANCE_LOCK_HPP
#define NBM_INSTANCE_LOCK_HPP

#include <QDir>
#include <functional>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QString>
#include <QStringList>

namespace nbm
{
  namespace instance
  {
    // IC8TEM-Claude (17/12, voce 479, IK0LYL): chiamata appena prima di un'uscita forzata (Configuration::impl::~impl
    // col thread della radio fermo nel driver). main la usa per togliere il blocco dell'istanza: se Windows non riesce
    // a chiudere il processo finche' il driver tiene la porta, almeno il riavvio non lo vede «gia' aperto»
    inline std::function<void ()>& beforeForcedExit ()
    {
      static std::function<void ()> hook;
      return hook;
    }

    // voce 652, terza revisione: chiamata da closeEvent appena la chiusura e' decisa; main scrive il foglietto (noteClosing).
    // Fino alla fine di closeEvent la finestra puo' restare ferma parecchi secondi (radio, importazione, decoder): chi faceva
    // doppio clic in quel momento leggeva «non risponde», e il pulsante di serie uccideva una copia che si chiudeva bene
    inline std::function<void ()>& closingStarted ()
    {
      static std::function<void ()> hook;
      return hook;
    }

    // cio' che si sa del processo scritto nel file di blocco
    struct LockOwner
    {
      bool infoKnown = false;     // QLockFile::getLockInfo riuscito, con un PID
      bool sameHost = true;       // il blocco e' di questo computer (con una cartella in rete non si puo' guardare)
      bool alive = false;         // il processo esiste ancora
      bool sameProgram = false;   // e' lo stesso eseguibile (un PID riusato da un altro programma non conta)
      int windows = -1;           // finestre visibili del processo; -1 = non si sa (fuori da Windows)
      bool responds = false;      // almeno una finestra visibile risponde entro 2 s
      qint64 ageMs = -1;          // da quanto e' partito il processo; -1 = non si sa
      bool surelyOurs = false;    // voce 681: nome del programma letto davvero, ed e' il nostro (solo fuori da Windows)
      bool saidClosing = false;   // voce 652: l'ha scritto lui, chiudendosi (noteClosing)
    };

    // IC8TEM-Claude (22/12, voce 652): fuori da Windows non si vede se l'altra copia ha finestre, e una rimasta viva dopo la
    // chiusura sembrava «gia' aperta»: il messaggio proponeva una seconda istanza. Ora, chiudendosi, NBMODES lo scrive
    // accanto al blocco (il suo PID): chi arriva dopo sa che quella copia si sta chiudendo. Vale anche su Windows nei primi
    // 90 s (kYoungMs), e nel cambio di configurazione finche' la finestra nuova non c'e': senza, dopo 15 s una copia sana
    // passava per bloccata. Lo toglie main, a finestra mostrata e all'uscita
    inline QString closingNotePath (QString const& lockPath) {return lockPath + QStringLiteral (".chiusura");}

    inline void forgetClosing (QString const& lockPath) {QFile::remove (closingNotePath (lockPath));}

    inline bool saidClosing (QString const& lockPath, qint64 pid)
    {
      QFile f {closingNotePath (lockPath)};
      bool ok = false;
      return pid > 0 && f.open (QIODevice::ReadOnly) && f.read (32).trimmed ().toLongLong (&ok) == pid && ok;
    }

    // lo chiamano closeEvent e aboutToQuit: la seconda volta non si riscrive, se no chi aspetta puo' trovarlo vuoto
    inline bool noteClosing (QString const& lockPath, qint64 pid)
    {
      if (saidClosing (lockPath, pid)) return true;
      QFile f {closingNotePath (lockPath)};
      return f.open (QIODevice::WriteOnly | QIODevice::Truncate) && f.write (QByteArray::number (pid)) > 0;
    }

    // seconda revisione: il blocco e' di questo computer? Sul Mac sempre: la cartella temporanea e' sua, e il nome del computer
    // cambia con la rete. Una copia rimasta viva senza finestre, col nome di prima, sembrava di un altro computer e «gia'
    // aperta» (il blocco di una morta lo toglie QLockFile, che guarda l'identificativo del computer e non il nome)
#ifdef Q_OS_MACOS
    constexpr bool kTempIsLocal = true;
#else
    constexpr bool kTempIsLocal = false;
#endif
    inline bool sameComputer (QString const& lockHost, QString const& ourHost, bool tempIsLocal = kTempIsLocal)
    {
      return tempIsLocal || lockHost.isEmpty () || lockHost == ourHost;
    }

    // revisione: una copia partita da meno di 90 s puo' non avere ancora finestre (PC lento, doppio clic sull'icona):
    // non e' mai «bloccata», si fa la domanda di sempre
    constexpr qint64 kYoungMs = 90000;

    // voce 652: chi ha aspettato la chiusura della copia di prima (fino a 80 s) e' partito da un pezzo, ma comincia ad aprirsi
    // quando prende il blocco: si conta da li'. -1 = non si sa
    inline qint64 openingAgeMs (qint64 processMs, qint64 lockMs)
    {
      return lockMs >= 0 && lockMs < processMs ? lockMs : processMs;
    }

    enum class LockVerdict
    {
      Orphan,     // nessuno lo tiene davvero: si toglie e si parte con la configurazione normale, senza chiedere
      Closing,    // vivo ma senza finestre: si sta chiudendo (o e' fermo nella chiusura): si aspetta un poco
      Hung,       // vivo con finestre che non rispondono, o ancora vivo dopo l'attesa: «chiudi la copia bloccata»
      Running     // un NBMODES aperto e vivo (o non si puo' sapere): la domanda della seconda istanza
    };

    inline LockVerdict judge (LockOwner const& o)
    {
      if (!o.infoKnown || !o.sameHost) return LockVerdict::Running;   // non si puo' guardare: come prima
      if (!o.alive || !o.sameProgram) return LockVerdict::Orphan;
      // voce 652. Col foglietto una finestra che si vede ma non risponde e' un resto della chiusura: quelle secondarie (cluster,
      // log, chat) restano a video finche' ~MainWindow non le cancella
      if (o.saidClosing && (o.windows <= 0 || !o.responds)) return LockVerdict::Closing;
      if (o.ageMs >= 0 && o.ageMs < kYoungMs) return LockVerdict::Running;
      if (o.windows < 0) return LockVerdict::Running;                 // finestre non note: non si decide al posto suo
      if (o.windows == 0) return LockVerdict::Closing;
      return o.responds ? LockVerdict::Running : LockVerdict::Hung;
    }

    // IC8TEM-Claude (23/12, voce 681): «Remove Lock File». Su Windows il file di blocco di un NBMODES aperto non si cancella; su
    // Mac e Linux si', e partiva una seconda copia sulle stesse impostazioni, sullo stesso log e sulla stessa radio. Si toglie
    // solo se nessun NBMODES vivo lo tiene, o se non si puo' sapere (file rovinato, altro computer, processo di un altro utente
    // che ha preso lo stesso numero dopo un crash): li' decide l'operatore, se no resterebbe fuori. Su Windows ci pensa il sistema
    inline bool mayRemoveLock (LockOwner const& o)
    {
      return !(o.infoKnown && o.sameHost && o.alive && o.surelyOurs);
    }

    // dopo l'attesa della chiusura: se e' ancora vivo senza finestre, e' bloccato nella chiusura
    // voce 652, seconda revisione: anche al clic su «Chiudi la copia bloccata», che puo' arrivare dopo minuti. said = aveva il
    // foglietto prima. Se e' cambiato non e' bloccata: sparito, la finestra e' tornata (cambio di configurazione) ed e' aperta;
    // comparso, ha appena cominciato a chiudersi e la si aspetta
    inline LockVerdict afterWait (LockOwner const& o, bool said)
    {
      auto const v = judge (o);
      if (v != LockVerdict::Closing && v != LockVerdict::Hung) return v;
      if (said == o.saidClosing) return LockVerdict::Hung;
      return said ? LockVerdict::Running : LockVerdict::Closing;
    }

    // quanto si aspetta che una copia senza finestre finisca di chiudersi da sola (la chiusura normale aspetta la
    // radio fino a 10 s, piu' il salvataggio)
    constexpr int kClosingWaitMs = 15000;

    // voce 652, revisione: una copia che ha scritto il foglietto finisce di sicuro entro il limite di tutta la chiusura
    // (nbm::closing::kWholeMs), e di solito in pochi secondi. Dopo 15 s si proponeva di ucciderla mentre su un disco lento
    // stava ancora finendo bene. Chi non vuole aspettare ha il pulsante. Terza revisione: prima di quel limite ci sono i testi
    // JTTY da leggere e la radio da spegnere (5 s l'uno); solo un'importazione di QSO puo' durare di piu'
    constexpr int kSaidClosingWaitMs = 80000;
    inline int closingWaitMs (LockOwner const& o) {return o.saidClosing ? kSaidClosingWaitMs : kClosingWaitMs;}

    // voce 652: «gia' aperto» quando non si sa se l'altra copia ha finestre: il messaggio dice anche che cosa fare se non se
    // ne vede nessuna
    inline bool mayHaveNoWindow (LockOwner const& o)
    {
      return o.infoKnown && o.sameHost && o.alive && o.sameProgram && o.windows <= 0;
    }

    // nome del processo uguale al nostro (Windows: maiuscole e minuscole non contano; si confronta il solo nome)
    inline bool sameProgramName (QString const& ownerPath, QString const& ourPath)
    {
      auto const a = QFileInfo {ownerPath}.fileName ();
      auto const b = QFileInfo {ourPath}.fileName ();
      return !a.isEmpty () && a.compare (b, Qt::CaseInsensitive) == 0;
    }

    // chiavi che legano un .ini alla radio: una seconda istanza e' per un'altra radio, non deve aprire le stesse porte
    inline QStringList radioKeys ()
    {
      return {QStringLiteral ("Configuration/Rig"), QStringLiteral ("Configuration/CATSerialPort"),
              QStringLiteral ("Configuration/CATNetworkPort"), QStringLiteral ("Configuration/CATUSBPort"),
              QStringLiteral ("Configuration/PTTMethod"), QStringLiteral ("Configuration/PTTport"),
              // revisione: anche il pedale (stessa COM) e l'SDR (stesso apparecchio) restano della prima istanza
              QStringLiteral ("Configuration/FootswitchEnabled"), QStringLiteral ("Configuration/FootswitchPort"),
              QStringLiteral ("NBM/Sdr/Enabled"), QStringLiteral ("NBM/Sdr/IqOut"), QStringLiteral ("NBM/Sdr/Ch2Enabled"),   // voce 565
              QStringLiteral ("NBM/Sdr/SameFreq"),
              QStringLiteral ("NBM/Instance/Color")};
    }

    // IC8TEM-Claude (29/12, voce 825, DK5EW: IC-9700 e FTDX-10): perche' il nome scritto per una seconda istanza non va; «» = va bene.
    // Il nome diventa quello di una cartella e del suo .ini: con «IC9700:1» o «FTDX10?» Windows non li crea, e il programma
    // non partiva (provato il 29/12); con «/» o «,» usciva senza dire niente. inUse = istanza gia' aperta
    inline QString secondInstanceNameProblem (QString const& typed, bool inUse = false)
    {
      auto const name = typed.trimmed ();
      if (name.isEmpty ()) return QStringLiteral ("name");
      for (auto const c : name)
        if (c < QLatin1Char (' ') || QStringLiteral ("\\/,:*?\"<>|").contains (c)) return QStringLiteral ("chars");
      if (name.endsWith (QLatin1Char ('.'))) return QStringLiteral ("chars");   // Windows toglie il punto in fondo
      return inUse ? QStringLiteral ("used") : QString {};
    }

    // seconda istanza nuova: parte da una copia delle impostazioni dell'istanza principale (nominativo, locatore,
    // audio, viste, liste), senza la radio (CAT «None», PTT VOX) e senza il colore, cosi' non sembra un primo avvio
    // che ha perso tutto. Se il suo .ini esiste gia' non si tocca. Vero se ha copiato.
    inline bool prepareSecondInstanceIni (QString const& baseIni, QString const& newIni)
    {
      if (newIni.isEmpty () || baseIni == newIni || QFileInfo::exists (newIni) || !QFileInfo::exists (baseIni))
        return false;
      QDir {}.mkpath (QFileInfo {newIni}.absolutePath ());   // ogni istanza ha la sua cartella
      if (!QFile::copy (baseIni, newIni)) return false;
      QFile::setPermissions (newIni, QFile::permissions (newIni) | QFileDevice::WriteOwner);
      {
        QSettings s {newIni, QSettings::IniFormat};
        for (auto const& k : radioKeys ()) s.remove (k);
        // voce 825: i QSO della principale in attesa di Wavelog, QRZ o Club Log li manda lei: qui partivano una seconda volta
        for (auto const& k : s.allKeys ())
          if (k.startsWith (QLatin1String ("NBM/Held/")) || k.contains (QLatin1String ("/NBM/Held/"))) s.remove (k);
        s.setValue (QStringLiteral ("NBM/Instance/CopiedFrom"), QFileInfo {baseIni}.completeBaseName ());
        s.sync ();
      }
      return true;
    }
  }
}

#endif
