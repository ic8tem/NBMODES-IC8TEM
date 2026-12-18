// NBMODES-IC8TEM - copia di sicurezza del .ini (GPLv3)
// IC8TEM-Claude (18/12, voce 499, IC8TEM: «Copia di sicurezza»): un .ini rovinato (corrente staccata mentre Windows lo
// scriveva: file vuoto o pieno di byte nulli; riga tagliata a meta') faceva ripartire NBMODES da zero, senza radio,
// audio, nominativo e configurazioni. Ora, dopo ogni salvataggio riuscito (il file c'e' ed e' sano), NBMODES tiene
// accanto la copia dell'ultimo .ini buono (<nome>.ini.lastgood, scritta in modo atomico con QSaveFile: Windows 7 va
// bene). All'avvio, se il .ini c'e' ma non si legge o e' rovinato, rimette la copia da solo, tiene quello rovinato
// (<nome>.ini.rovinato-<data>) e avvisa. Le configurazioni multiple stanno dentro lo stesso .ini, e ogni istanza con
// --rig-name ha il suo .ini: la copia vale per tutte. Un .ini che manca non si rimette: puo' essere stato tolto apposta
// per ripartire da capo.
// Leggero: una lettura del file (decine di kB) quando cambia, nessun thread. Le regole le prova test_nbm_ini_backup.
#ifndef NBM_INI_BACKUP_HPP
#define NBM_INI_BACKUP_HPP

#include <QByteArray>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QList>
#include <QSaveFile>
#include <QString>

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

    struct Restore
    {
      Health found {Health::Good};    // com'era il .ini
      bool restored {false};          // copia rimessa
      Health backup {Health::Missing};
      QString keptAs;                 // dove e' rimasto quello rovinato
    };

    // all'avvio, prima di aprire il .ini. now = data e ora per il nome del file rovinato
    inline Restore checkAtStartup (QString const& ini, QDateTime const& now = QDateTime::currentDateTime ())
    {
      Restore r;
      r.found = checkFile (ini);
      // sano, assente (tolto apposta) o solo bloccato in lettura (antivirus, OneDrive: il contenuto puo' essere buono)
      if (r.found == Health::Good || r.found == Health::Missing || r.found == Health::Unreadable) return r;
      QByteArray good;
      r.backup = checkFile (backupPath (ini), &good);
      if (r.backup != Health::Good) return r;
      // quello rovinato si tiene per capire cosa e' successo (e non si perde niente se la copia e' vecchia)
      QString const kept = ini + QStringLiteral (".rovinato-") + now.toString (QStringLiteral ("yyyyMMdd-HHmmss"));
      if (!QFile::copy (ini, kept)) return r;   // senza la copia di quello rovinato non si sovrascrive niente
      r.keptAs = kept;
      QSaveFile out {ini};
      if (!out.open (QIODevice::WriteOnly)) return r;
      if (out.write (good) != good.size ()) {out.cancelWriting (); return r;}
      r.restored = out.commit ();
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
