// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (19/12, voce 542, IC8TEM: «puoi studiare velocizzazione delle decodifiche ed ulteriori ottimizzazioni
// di cpu gpu ram?»): i file nbm_*.cfg che la GUI lascia al decoder (MainWindow::nbmWriteDriftConfig) si riscrivevano
// tutti e quattro a ogni decodifica, nel thread della finestra, proprio quando parte il decoder. Misura sull'i7 con
// l'antivirus (scratchpad della voce 542, fio.cjs): 2,4 ms per file riscritto con lo stesso contenuto, 0,27 ms per
// guardare se c'e'; sui PC vecchi con disco meccanico molto di piu'. Il contenuto cambia di rado (impostazioni,
// frequenza, regolatore del carico): si riscrive solo quando cambia o quando il file manca.
// Il decoder legge sempre lo stesso testo di prima: i byte del file sono quelli che si scrivevano prima.
#ifndef NBM_CFG_WRITE_HPP
#define NBM_CFG_WRITE_HPP

#include <QFile>
#include <QDateTime>
#include <QFileInfo>
#include <QHash>
#include <QIODevice>
#include <QPair>
#include <QString>
#include <QTextStream>

namespace nbm
{
  namespace cfgwrite
  {
    // regola pura: si scrive se il file manca (o qualcun altro l'ha cambiato), se non e' mai stato scritto da qui o se il
    // testo e' diverso
    inline bool needsWrite (QHash<QString, QString> const& last, QString const& path, QString const& text, bool exists)
    {
      if (!exists) return true;
      auto const it = last.constFind (path);
      return it == last.constEnd () || *it != text;
    }

    // ricorda l'ultimo testo scritto per ogni percorso; nella GUI e' uno static di nbmWriteDriftConfig (thread della finestra)
    class ChangedWriter
    {
    public:
      // vero se il file contiene ora `text` (scritto adesso o gia' uguale); falso se la scrittura e' fallita
      bool write (QString const& path, QString const& text)
      {
        QFileInfo const now {path};
        // revisione: se qualcun altro ha riscritto il file (dimensione o data diverse) lo si riscrive
        bool const same = now.exists () && stamp_.value (path) == qMakePair (now.size (), now.lastModified ());
        if (!needsWrite (last_, path, text, same)) return true;
        QFile f {path};
        if (!f.open (QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
          {
            last_.remove (path);   // si riprova alla prossima decodifica
            return false;
          }
        QTextStream out {&f};
        out << text;
        out.flush ();
        f.close ();
        if (f.error () != QFileDevice::NoError)
          {
            last_.remove (path);
            return false;
          }
        last_.insert (path, text);
        QFileInfo const after {path};
        stamp_.insert (path, qMakePair (after.size (), after.lastModified ()));
        ++writes_;
        return true;
      }
      int writes () const {return writes_;}
      void forget () {last_.clear (); stamp_.clear ();}
    private:
      QHash<QString, QString> last_;
      QHash<QString, QPair<qint64, QDateTime>> stamp_;   // dimensione e data dopo la nostra scrittura
      int writes_ {0};
    };
  }
}

#endif
