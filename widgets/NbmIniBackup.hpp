// NBMODES-IC8TEM - copia di sicurezza del .ini (GPLv3)
// IC8TEM-Claude (18/12, voce 499, IC8TEM: «Copia di sicurezza»): un .ini rovinato (corrente staccata mentre Windows lo
// scriveva: file vuoto o pieno di byte nulli; riga tagliata a meta') faceva ripartire NBMODES da zero, senza radio,
// audio, nominativo e configurazioni. Ora, dopo ogni salvataggio riuscito (il file c'e' ed e' sano), NBMODES tiene
// accanto la copia dell'ultimo .ini buono (<nome>.ini.lastgood, scritta in modo atomico con QSaveFile: Windows 7 va
// bene). All'avvio, se il .ini c'e' ma non si legge o e' rovinato, rimette la copia da solo, tiene quello rovinato
// (<nome>.ini.rovinato-<data>) e avvisa. Le configurazioni multiple stanno dentro lo stesso .ini, e ogni istanza con
// --rig-name ha il suo .ini: la copia vale per tutte. Un .ini che manca non si rimette: puo' essere stato tolto apposta
// per ripartire da capo.
// Voce 930: se e' rovinata anche .lastgood si prova con le copie giornaliere (voce 739), dalla piu' recente.
// Leggero: una lettura del file (decine di kB) quando cambia, nessun thread. Le regole le prova test_nbm_ini_backup.
#ifndef NBM_INI_BACKUP_HPP
#define NBM_INI_BACKUP_HPP

#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QList>
#include <QSaveFile>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVector>

namespace nbm
{
  namespace inibackup
  {
    enum class Health {Good, Missing, Unreadable, Empty, NulBytes, CutMidLine, NoSections, Garbled};

    inline char const * healthText (Health h)
    {
      switch (h)
        {
        case Health::Good: return "sano";
        case Health::Missing: return "assente";
        case Health::Unreadable: return "non si apre";
        case Health::Empty: return "vuoto";
        case Health::NulBytes: return "con byte nulli (scrittura interrotta)";
        case Health::CutMidLine: return "troncato a meta' riga";
        case Health::NoSections: return "senza sezioni";
        case Health::Garbled: return "con righe senza senso";
        }
      return "?";
    }

    // ultima riga senza a capo (file ritoccato a mano con Blocco note): va bene se e' intera, cioe' una sezione o
    // «chiave=valore» con il valore chiuso: «@ByteArray(...)» con la parentesi, «"..."» con la virgoletta finale (non
    // preceduta da «\», che e' una virgoletta dentro il valore: «"@String(@Variant(\0\"...» tagliato, prova del 18/12)
    inline bool wholeLastLine (QByteArray const& line)
    {
      if (line.startsWith ('[')) return line.endsWith (']');
      int const eq = line.indexOf ('=');
      if (eq <= 0) return false;
      QByteArray const value = line.mid (eq + 1).trimmed ();
      if (value.isEmpty ()) return false;   // «RR73=» tagliato subito dopo l'uguale (prova del 18/12)
      if (value.startsWith ('"'))
        return value.size () >= 2 && value.endsWith ('"') && !value.endsWith ("\\\"");
      if (value.startsWith ('@')) return value.endsWith (')');
      return !value.endsWith ('\\');
    }

    // il contenuto di un .ini scritto da QSettings: ogni riga e' «[sezione]» o «chiave=valore» (i valori su piu' righe
    // non esistono: QSettings scrive «\n»), il file finisce con un a capo (o con una riga intera) e ha almeno una
    // sezione. Il BOM UTF-8 che Blocco note mette all'inizio si salta (QSettings lo legge bene)
    inline Health checkBytes (QByteArray data)
    {
      if (data.startsWith ("\xEF\xBB\xBF")) data.remove (0, 3);
      if (data.trimmed ().isEmpty ()) return Health::Empty;
      if (data.contains ('\0')) return Health::NulBytes;
      if (!data.endsWith ('\n') && !wholeLastLine (data.mid (data.lastIndexOf ('\n') + 1).trimmed ()))
        return Health::CutMidLine;
      bool section = false;
      for (auto const& raw : data.split ('\n'))
        {
          QByteArray const line = raw.trimmed ();
          if (line.isEmpty () || line.startsWith (';') || line.startsWith ('#')) continue;
          if (line.startsWith ('[') && line.endsWith (']')) {section = true; continue;}
          if (!line.contains ('=') || line.startsWith ('=')) return Health::Garbled;
        }
      return section ? Health::Good : Health::NoSections;
    }

    inline Health checkFile (QString const& path, QByteArray * content = nullptr)
    {
      QFile f {path};
      if (!f.exists ()) return Health::Missing;
      if (!f.open (QIODevice::ReadOnly)) return Health::Unreadable;
      QByteArray const data = f.readAll ();
      if (content) *content = data;
      return checkBytes (data);
    }

    inline QString backupPath (QString const& ini) {return ini + QStringLiteral (".lastgood");}

    // dopo un salvataggio: se il .ini e' sano (e diverso dalla copia) diventa la copia. Vero se l'ha scritta
    inline bool keep (QString const& ini, Health * health = nullptr)
    {
      QByteArray data;
      Health const h = checkFile (ini, &data);
      if (health) *health = h;
      if (h != Health::Good) return false;
      QString const bak = backupPath (ini);
      {
        QFile old {bak};
        if (old.open (QIODevice::ReadOnly) && old.readAll () == data) return false;   // gia' uguale
      }
      QSaveFile out {bak};
      if (!out.open (QIODevice::WriteOnly)) return false;
      if (out.write (data) != data.size ()) {out.cancelWriting (); return false;}
      return out.commit ();
    }

    // ---------------------------------------------------------------- copie giornaliere (voce 739)
    // IC8TEM-Claude (23/12, voce 739, IC8TEM: «Sì, ultimi 7 giorni»): .lastgood segue ogni modifica, quindi uno sbaglio
    // notato dopo qualche giorno c'e' anche li'. La prima volta che nel giorno il .ini e' sano se ne tiene una copia
    // (<nome>.ini.giorno-AAAAMMGG); restano le ultime 7. Contano i giorni in cui NBMODES e' stato usato: dopo un mese di
    // ferie le copie ci sono ancora.
    // Per tornare indietro: File › «Impostazioni dei giorni scorsi…» scrive la copia scelta in <nome>.ini.da-rimettere; la
    // mette al suo posto il prossimo avvio, prima di aprire il .ini. A programma aperto non si puo': alla chiusura le
    // impostazioni in memoria la coprirebbero. Quelle sostituite restano in <nome>.ini.prima-del-ripristino
    constexpr int kDailyCopies = 7;

    inline QString dailyPrefix (QString const& ini) {return ini + QStringLiteral (".giorno-");}
    inline QString dailyPath (QString const& ini, QDate const& day) {return dailyPrefix (ini) + day.toString (QStringLiteral ("yyyyMMdd"));}
    inline QString pendingPath (QString const& ini) {return ini + QStringLiteral (".da-rimettere");}
    inline QString beforeRestorePath (QString const& ini) {return ini + QStringLiteral (".prima-del-ripristino");}

    inline bool writeWhole (QString const& path, QByteArray const& data)
    {
      QSaveFile out {path};
      if (!out.open (QIODevice::WriteOnly)) return false;
      if (out.write (data) != data.size ()) {out.cancelWriting (); return false;}
      return out.commit ();
    }

    // giorni con una copia, dal piu' recente. Un file col nome strano non e' nostro: non si mostra e non si cancella
    inline QVector<QDate> dailyDays (QString const& ini)
    {
      QFileInfo const fi {ini};
      QString const prefix = QFileInfo {dailyPrefix (ini)}.fileName ();
      QVector<QDate> days;
      // niente filtro col nome: «[» in un --rig-name varrebbe come carattere jolly
      for (auto const& name : QDir {fi.absolutePath ()}.entryList (QDir::Files, QDir::Name | QDir::Reversed))
        {
          if (!name.startsWith (prefix)) continue;
          auto const day = QDate::fromString (name.mid (prefix.size ()), QStringLiteral ("yyyyMMdd"));
          if (day.isValid ()) days << day;
        }
      return days;
    }

    // vero se ha scritto la copia di oggi. Le piu' vecchie si tolgono solo dopo averne scritta una nuova
    inline bool keepDaily (QString const& ini, QDate const& today = QDate::currentDate ())
    {
      QString const path = dailyPath (ini, today);
      if (QFileInfo::exists (path)) return false;
      QByteArray data;
      if (checkFile (ini, &data) != Health::Good || !writeWhole (path, data)) return false;
      auto const days = dailyDays (ini);
      int kept = 0;
      for (auto const& day : days)
        {
          // orologio del PC sbagliato (batteria scarica): una data futura non deve far cancellare quelle vere
          if (day > today) continue;
          if (++kept > kDailyCopies) QFile::remove (dailyPath (ini, day));
        }
      return true;
    }

    // la copia scelta (di un giorno, o quella di prima del ripristino) si rimette al prossimo avvio
    inline bool requestRestore (QString const& ini, QString const& copy)
    {
      QByteArray data;
      return checkFile (copy, &data) == Health::Good && writeWhole (pendingPath (ini), data);
    }
    inline bool restorePending (QString const& ini) {return QFileInfo::exists (pendingPath (ini));}
    inline bool cancelRestore (QString const& ini) {return QFile::remove (pendingPath (ini));}

    // QSO in attesa di Wavelog, QRZ o Club Log (NbmFullProfiles.hpp, kHeld, in ogni profilo): valgono quelli di adesso. Quelli
    // della copia sono gia' partiti e andrebbero una seconda volta
    inline bool isHeldQso (QString const& key)
    {
      return key.startsWith (QLatin1String ("NBM/Held/")) || key.contains (QLatin1String ("/NBM/Held/"));
    }

    struct Daily
    {
      bool asked {false};      // c'era una copia da rimettere
      bool restored {false};
      Health copy {Health::Good};
    };

    // all'avvio, prima di aprire il .ini e solo se questa istanza non e' gia' aperta
    inline Daily applyRestore (QString const& ini)
    {
      Daily r;
      QString const pending = pendingPath (ini);
      if (!QFileInfo::exists (pending)) return r;
      r.asked = true;
      r.copy = checkFile (pending);
      if (r.copy == Health::Unreadable) return r;                       // bloccata adesso: si riprova al prossimo avvio
      if (r.copy != Health::Good) {QFile::remove (pending); return r;}
      QByteArray now;
      Health const mine = checkFile (ini, &now);
      if (mine == Health::Unreadable) return r;
      // senza la copia di quelle di adesso non si sovrascrive niente
      if (mine != Health::Missing && !writeWhole (beforeRestorePath (ini), now)) return r;
      {
        QSettings to {pending, QSettings::IniFormat};
        for (auto const& key : to.allKeys ()) if (isHeldQso (key)) to.remove (key);
        if (mine == Health::Good)
          {
            QSettings const from {ini, QSettings::IniFormat};
            for (auto const& key : from.allKeys ()) if (isHeldQso (key)) to.setValue (key, from.value (key));
          }
        to.sync ();
        if (QSettings::NoError != to.status ()) return r;
      }
      QByteArray good;
      r.copy = checkFile (pending, &good);
      r.restored = r.copy == Health::Good && writeWhole (ini, good);
      if (r.restored) QFile::remove (pending);
      return r;
    }

    struct Restore
    {
      Health found {Health::Good};    // com'era il .ini
      bool restored {false};          // copia rimessa
      Health backup {Health::Missing};
      QString keptAs;                 // dove e' rimasto quello rovinato
      QDate day;                      // voce 930: valida se la copia rimessa e' quella di un giorno, non .lastgood
    };

    // IC8TEM-Claude (1/1/2027, voce 930, IC8TEM: «rimettere da solo la copia giornaliera buona piu' recente e dirlo»): le
    // copie da provare, dalla piu' recente. Con l'orologio sbagliato (batteria scarica dopo un colpo di corrente, il caso
    // tipico del .ini rovinato) quelle vere sembrano del futuro: si provano lo stesso, dopo quelle fino a oggi
    inline QVector<QDate> daysToTry (QVector<QDate> const& newestFirst, QDate const& today)
    {
      QVector<QDate> past, future;
      for (auto const& day : newestFirst) (day > today ? future : past) << day;
      return past + future;
    }

    // i QSO in attesa della copia di un giorno sono gia' partiti: via (come applyRestore). Vuoto se non riesce
    inline QByteArray withoutHeldQsos (QString const& ini, QByteArray const& data)
    {
      if (!data.contains ("Held")) return data;                         // quasi sempre: la copia resta byte per byte
      QString const work = ini + QStringLiteral (".da-copia");
      QByteArray out;
      if (writeWhole (work, data))
        {
          bool saved = false;
          {
            QSettings s {work, QSettings::IniFormat};
            for (auto const& key : s.allKeys ()) if (isHeldQso (key)) s.remove (key);
            s.sync ();
            saved = QSettings::NoError == s.status ();
          }
          if (!saved || checkFile (work, &out) != Health::Good) out.clear ();
        }
      QFile::remove (work);
      return out;
    }

    // all'avvio, prima di aprire il .ini. now = data e ora per il nome del file rovinato. daily = false: niente copie dei
    // giorni (c'e' quella di prima dell'aggiornamento, piu' recente: la rimette recoverAfterUpdate)
    inline Restore checkAtStartup (QString const& ini, QDateTime const& now = QDateTime::currentDateTime (), bool daily = true)
    {
      Restore r;
      r.found = checkFile (ini);
      // sano, assente (tolto apposta) o solo bloccato in lettura (antivirus, OneDrive: il contenuto puo' essere buono)
      if (r.found == Health::Good || r.found == Health::Missing || r.found == Health::Unreadable) return r;
      QByteArray good;
      r.backup = checkFile (backupPath (ini), &good);
      QDate from;
      if (r.backup != Health::Good)
        {
          good.clear ();
          if (daily)
            for (auto const& day : daysToTry (dailyDays (ini), now.date ()))
              {
                QByteArray data;
                if (checkFile (dailyPath (ini, day), &data) != Health::Good) continue;
                good = withoutHeldQsos (ini, data);
                if (good.isEmpty ()) continue;
                from = day;
                break;
              }
          if (good.isEmpty ()) return r;
        }
      // quello rovinato si tiene per capire cosa e' successo (e non si perde niente se la copia e' vecchia)
      QString const kept = ini + QStringLiteral (".rovinato-") + now.toString (QStringLiteral ("yyyyMMdd-HHmmss"));
      if (!QFile::copy (ini, kept)) return r;   // senza la copia di quello rovinato non si sovrascrive niente
      r.keptAs = kept;
      r.restored = writeWhole (ini, good);
      if (r.restored) r.day = from;
      return r;
    }

    // al giro del timer: il .ini e' cambiato dall'ultima volta (ora o dimensione)? Si guarda soltanto il file
    class Watch
    {
    public:
      bool changed (QString const& ini)
      {
        QFileInfo const fi {ini};
        if (!fi.exists ()) return false;
        auto const stamp = qMakePair (fi.lastModified ().toMSecsSinceEpoch (), fi.size ());
        if (stamp == last_) return false;
        last_ = stamp;
        return true;
      }
      void forget () {last_ = {};}

    private:
      QPair<qint64, qint64> last_ {-1, -1};
    };
  }
}

#endif
