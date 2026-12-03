#ifndef NBM_IMPORT_HPP_
#define NBM_IMPORT_HPP_

// NBMODES-IC8TEM (#17): importazione dei QSO da altri logbook nel log ADIF di NBMODES, in
// sola lettura. Lettura diretta dei database SQLite (QLog tabella contacts, Log4OM 2, KLog,
// PyQSO, o un SQLite generico), di CQRLOG (MySQL/MariaDB embedded, se il driver QMYSQL c'e'),
// oppure di un file ADIF esportato da qualunque logbook.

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

  // SQLite diretti: QLog, Log4OM, KLog, PyQSO, SqliteOther (tabella trovata da sola).
  // Cqrlog: MySQL/MariaDB embedded. Adif: file .adi esportato da qualunque logbook.
  enum class ImportKind {QLog, Log4OM, Adif, Cqrlog, KLog, PyQSO, SqliteOther};

  // Percorso abituale del database di QLog (AppLocalData/hamradio/QLog/qlog.db)
  QString defaultQLogDatabase ();
  // Percorso abituale del database di KLog (GenericData/KLog/logbook.dat)
  QString defaultKLogDatabase ();

  // sourcePath: per gli SQLite e' il file; per Cqrlog e' "host:porta" o un UNIX socket
  // (vuoto = socket di default di CQRLOG). Per Adif e' il file .adi.
  ImportResult importQsos (ImportKind kind, QString const& sourcePath, QString const& nbmLogPath);
}

#endif
