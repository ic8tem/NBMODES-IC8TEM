#ifndef NBM_OTHER_ADIF_APPEND_HPP_
#define NBM_OTHER_ADIF_APPEND_HPP_

// NBMODES-IC8TEM (28/12, voce 805, IZ8ESX: «Lo legge solamente o ci scrive? Quando apro jtdx trovo i qso di nbmodes?»): a scelta,
// spento di serie, ogni QSO nuovo fatto in NBMODES si aggiunge anche in fondo all'ADIF dell'altro programma (voce 560).
// Il file e' di un altro: si aggiunge soltanto in fondo, dopo una copia, e nel dubbio non si tocca.
//  - il QSO va prima in una coda su disco (una riga JSON per QSO) e si toglie solo quando e' nel file: file bloccato, disco
//    staccato, chiusura o crash non lo perdono. Nel log di NBMODES c'e' gia';
//  - flush () fa tutto il lavoro lento e gira in un thread a parte. Le regole sono provate in test_nbm_other_adif_append.

#include <QByteArray>
#include <QDate>
#include <QString>
#include <QStringList>

#include "NbmOtherAdif.hpp"

namespace nbm
{
  namespace otheradif
  {
    // Consensi: «NOMINATIVO|file». Valgono per quel nominativo e quel file insieme: cambiando file, profilo o nominativo la
    // scrittura e' spenta finche' non la si accende anche li', e il log dell'altro programma non riceve QSO di un'altra stazione
    inline QString appendKey () {return QStringLiteral ("NBM/OtherAdifAppend");}
    QStringList setAppend (QStringList const& consents, QString const& baseCall, QString const& path, bool on);
    // File in cui scrivere i QSO di baseCall; vuoto = nessuno (di serie)
    QString appendTarget (State const&, QStringList const& consents, QString const& baseCall);

    // Stesso file anche con un collegamento fisico o da un'altra lettera di disco: chiede al disco, non nel thread della finestra
    bool sameFileOnDisk (QString const& a, QString const& b);

    // ---- coda su disco
    struct Pending
    {
      QString file;        // dove deve andare
      QByteArray record;   // senza <eor>
    };
    bool enqueue (QString const& queuePath, Pending const&, QString * error = nullptr);
    QList<Pending> pending (QString const& queuePath);

    enum class Outcome
    {
      Nothing,      // niente da scrivere in questo file
      Written,      // tutto nel file (o c'era gia')
      Unwritable,   // bloccato, in sola lettura, staccato, disco pieno: si riprova
      Damaged,      // non e' un ADIF, o l'ultimo QSO e' incompleto: non si tocca
      CopyFailed,   // la copia non e' riuscita: non si scrive
      OwnLog        // e' il log di NBMODES
    };
    struct Result
    {
      Outcome outcome {Outcome::Nothing};
      int written {0};
      int already {0};     // c'erano gia'
      int left {0};        // rimasti in coda per questo file
      QString copy;        // copia fatta adesso
      QString error;       // per il registro
    };
    struct Job
    {
      QString queue;       // file della coda
      QString target;      // appendTarget () di adesso: i QSO in coda per altri file aspettano
      QString ownLog;
      QString copies;      // cartella delle copie
      QDate today;         // giorno UTC, per una copia al giorno
    };
    constexpr int kKeptCopies = 5;
    Result flush (Job const&);

    // ---- pezzi, per le prove
    // Fine del file: si puo' aggiungere? eol ed eor sono quelli gia' usati nel file; newline: manca l'a capo in fondo
    struct Tail
    {
      bool ok {false};
      bool newline {false};
      QByteArray eol;
      QByteArray eor;
    };
    Tail inspectTail (QByteArray const& lastBytes, bool wholeFile);
    // Nominativo, banda, modo, data e ora al minuto, come il «gia' lavorato» (WorkedBefore); 0 = non si puo' dire
    quint64 qsoKey (QByteArray const& record);
  }
}

#endif
