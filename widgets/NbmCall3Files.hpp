#ifndef NBM_CALL3_FILES_HPP_
#define NBM_CALL3_FILES_HPP_
#include <QByteArray>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSaveFile>
#include <QString>
#include <QStringList>
#include <QThread>

// IC8TEM-Claude (22/12, voce 673): CALL3.TXT e CALL3-imparati.txt non si riscrivono quando esistono ma in quel momento non
// si leggono (antivirus, un altro programma). Prima il file risultava vuoto e si riscriveva senza le righe dell'operatore.
namespace nbm
{
  namespace call3files
  {
    // false = il file c'e' ma non si legge, o si legge solo in parte: chi chiama non deve riscriverlo. Un file che manca e'
    // vuoto e va bene
    inline bool readWhole (QString const& path, QByteArray * out)
    {
      out->clear ();
      QFile f {path};
      if (!f.open (QIODevice::ReadOnly)) return !QFileInfo::exists (path);
      auto const size = f.size ();
      *out = f.readAll ();
      if (f.error () == QFileDevice::NoError && out->size () >= size) return true;
      out->clear ();
      return false;
    }

    // righe nuove (nominativo -> riga) in CALL3-imparati.txt: una per nominativo, l'ultima vince. Se il file c'e' ma non si
    // legge si riprova 'tries' volte ogni 'waitMs'; poi false e il file resta com'era. Da un thread di lavoro
    inline bool addLearned (QString const& file, QHash<QString, QString> const& batch, int tries = 5, unsigned long waitMs = 1000)
    {
      QByteArray old;
      for (int i = 1; !readWhole (file, &old); ++i)
        {
          if (i >= tries) return false;
          QThread::msleep (waitMs);
        }
      QStringList lines;
      for (auto const& l : QString::fromLatin1 (old).split ('\n'))
        {
          auto const t = l.trimmed ();
          if (t.isEmpty ()) continue;
          auto const comma = t.indexOf (',');
          if (comma > 0 && batch.contains (t.left (comma))) continue;   // sostituita da quella nuova
          lines << t;
        }
      if (lines.isEmpty () || !lines.first ().startsWith ("//"))
        lines.prepend ("// Locatori cambiati imparati in aria da NBMODES-IC8TEM (nominativo,locatore,data UTC): valgono sopra le fonti");
      for (auto it = batch.cbegin (); it != batch.cend (); ++it) lines << it.value ();
      auto const bytes = (lines.join ('\n') + '\n').toLatin1 ();
      QSaveFile sf {file};
      return sf.open (QIODevice::WriteOnly | QIODevice::Text) && sf.write (bytes) == bytes.size () && sf.commit ();
    }
  }
}
#endif
