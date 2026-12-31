#ifndef NBM_IMPORT_HPP_
#define NBM_IMPORT_HPP_

// NBMODES-IC8TEM (#17): importazione dei QSO da altri logbook nel log ADIF di NBMODES, in
// sola lettura. Lettura diretta dei database SQLite (QLog tabella contacts, Log4OM 2, KLog,
// PyQSO, o un SQLite generico), di CQRLOG (MySQL/MariaDB embedded, se il driver QMYSQL c'e'),
// oppure di un file ADIF esportato da qualunque logbook.

#include <QString>

#include <atomic>
#include <functional>

namespace nbm
{
  struct ImportResult
  {
    int read {0};        // QSO letti dalla sorgente
    int written {0};     // QSO scritti nel log di NBMODES
    int skipped {0};     // senza nominativo o data
    int noBand {0};      // IC8TEM-Claude (31/12, voce 881): Log4OM, senza banda e senza frequenza: non scritti
    int duplicates {0};  // IC8TEM-Claude (7/12): gia' nel log (o ripetuti nella sorgente), non riscritti
    QString error;       // vuoto se tutto bene
    bool stopped {false};  // IC8TEM-Claude (22/12, voce 517): interrotta alla chiusura, log non toccato
    QString source;      // descrizione della sorgente (tabella, file)
  };

  // SQLite diretti: QLog, Log4OM, KLog, PyQSO, SqliteOther (tabella trovata da sola).
  // Cqrlog: MySQL/MariaDB embedded. Adif: file .adi esportato da qualunque logbook.
  enum class ImportKind {QLog, Log4OM, Adif, Cqrlog, KLog, PyQSO, SqliteOther};

  // IC8TEM-Claude (7/12, IC8TEM: «quando fai l'importazione da adif, non sovrascrivi i qso daccapo: fai la somma,
  // escludendo i doppioni … guardi il listato di programmazione di mshv-ic8tem»): chiave del doppione come
  // MSHV-IC8TEM (HvLogW::FindDuplicates, «stesso orario di inizio»): nominativo + banda + modo + data e ora di
  // inizio al minuto. Banda dalla frequenza se manca; modo = SUBMODE se c'e' (FT4 e' MFSK/FT4). Vuota se
  // mancano nominativo o data. Funzione pura (test_nbm_import_dupes).
  QString qsoKey (QString const& adifRecord);

  // Percorso abituale del database di QLog (AppLocalData/hamradio/QLog/qlog.db)
  QString defaultQLogDatabase ();
  // Percorso abituale del database di KLog (GenericData/KLog/logbook.dat)
  QString defaultKLogDatabase ();

  // sourcePath: per gli SQLite e' il file; per Cqrlog e' "host:porta" o un UNIX socket
  // (vuoto = socket di default di CQRLOG). Per Adif e' il file .adi.
  // IC8TEM-Claude (22/12, voce 517): gira in un thread a parte (niente oggetti della finestra). stop: se diventa vero
  // (il programma si chiude) si smette prima di scrivere e il log resta com'era; una volta cominciata, la scrittura e'
  // una sola e si finisce. beforeWrite: solo per le prove, gira fra la lettura del log e la scrittura (un QSO registrato
  // a meta' importazione)
  ImportResult importQsos (ImportKind kind, QString const& sourcePath, QString const& nbmLogPath,
                          std::atomic_bool const * stop = nullptr, std::function<void ()> const& beforeWrite = {});
}

#endif
