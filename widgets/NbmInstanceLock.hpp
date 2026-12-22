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
    };

    // revisione: una copia partita da meno di 90 s puo' non avere ancora finestre (PC lento, doppio clic sull'icona):
    // non e' mai «bloccata», si fa la domanda di sempre
    constexpr qint64 kYoungMs = 90000;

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
      if (o.ageMs >= 0 && o.ageMs < kYoungMs) return LockVerdict::Running;
      if (o.windows < 0) return LockVerdict::Running;                 // finestre non note: non si decide al posto suo
      if (o.windows == 0) return LockVerdict::Closing;
      return o.responds ? LockVerdict::Running : LockVerdict::Hung;
    }

    // dopo l'attesa della chiusura: se e' ancora vivo senza finestre, e' bloccato nella chiusura
    inline LockVerdict afterWait (LockOwner const& o)
    {
      auto const v = judge (o);
      return v == LockVerdict::Closing ? LockVerdict::Hung : v;
    }

    // quanto si aspetta che una copia senza finestre finisca di chiudersi da sola (la chiusura normale aspetta la
    // radio fino a 10 s, piu' il salvataggio)
    constexpr int kClosingWaitMs = 15000;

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
        s.setValue (QStringLiteral ("NBM/Instance/CopiedFrom"), QFileInfo {baseIni}.completeBaseName ());
        s.sync ();
      }
      return true;
    }
  }
}

#endif
