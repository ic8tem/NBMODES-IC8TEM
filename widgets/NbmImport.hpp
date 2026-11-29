#ifndef NBM_IMPORT_HPP_
#define NBM_IMPORT_HPP_

// NBMODES-IC8TEM: importazione dei QSO da QLog (SQLite, tabella contacts), da Log4OM 2
// (SQLite) o da un file ADIF, nel log ADIF di NBMODES. I database sono aperti in sola lettura.

#include <QString>

namespace nbm
{
  struct ImportResult
  {
    int read {0};        // QSO letti dalla sorgente
    int written {0};     // QSO scritti nel log di NBMODES
    int skipped {0};     // senza nominativo o data
    QString error;       // vuoto se tutto bene
    QString source;      // descrizione della sorgente (tabella, file)
  };

  enum class ImportKind {QLog, Log4OM, Adif};

  // Percorso abituale del database di QLog (AppLocalData/hamradio/QLog/qlog.db)
  QString defaultQLogDatabase ();

  ImportResult importQsos (ImportKind kind, QString const& sourcePath, QString const& nbmLogPath);
}

#endif
