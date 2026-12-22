#ifndef NBM_OTHER_ADIF_HPP_
#define NBM_OTHER_ADIF_HPP_

// NBMODES-IC8TEM (22/12, voce 560, IW1DQS riferito da IC8TEM: «poter usare il precedente adif di un altro programma per
// ft8 (opzionale, perché non tutti vogliono questo)»): l'ADIF di WSJT-X, JTDX, MSHV o del log di stazione conta per il
// «gia' lavorato» senza essere copiato nel log di NBMODES. Il file entra nelle «Fonti dello storico» di WSJT-X
// (SupplementalHistoryFiles, sola lettura): qui c'e' la parte pura, senza finestre (test_nbm_other_adif).

#include <QList>
#include <QString>
#include <QStringList>

class QFile;

namespace nbm
{
  namespace otheradif
  {
    // ultimo file scelto: resta anche con l'opzione spenta, cosi' si riaccende senza cercarlo di nuovo
    inline QString pathKey () {return QStringLiteral ("NBM/OtherAdifPath");}
    // proposta gia' fatta (una volta sola)
    inline QString askedKey () {return QStringLiteral ("NBM/OtherAdifAsked");}

    // Stato dell'opzione, ricavato dalle fonti dello storico: la lista resta l'unica verita', cosi' la casella e la
    // finestra «Fonti dello storico» non possono dire due cose diverse.
    struct State
    {
      bool on {false};
      QString path;      // il file dell'opzione (anche spenta)
      int others {0};    // altri file nelle fonti dello storico
    };
    State state (QStringList const& historyFiles, QString const& remembered);

    // Lista delle fonti dopo aver acceso, spento o cambiato il file: tocca solo il file dell'opzione.
    QStringList apply (QStringList const& historyFiles, QString const& remembered, bool on, QString const& path);

    // Stesso file, anche scritto in un altro modo (barre, maiuscole su Windows, collegamenti)
    bool sameFile (QString const& a, QString const& b);

    struct Candidate
    {
      QString label;     // «JTDX (817)»
      QString path;
    };
    // Log ADIF di WSJT-X e JTDX nella cartella dei dati (vuota = quella del sistema) e di MSHV nelle cartelle date.
    // Il primo e' quello scritto per ultimo.
    QList<Candidate> candidates (QStringList const& mshvFolders, QString const& dataBase = {});

    // Vero se nel log c'e' almeno un QSO. Legge solo l'inizio del file.
    bool logHasQsos (QString const& path);

    struct Ask
    {
      bool asked {false};        // gia' proposto una volta
      bool sources {false};      // fonti dello storico gia' scelte
      bool logHasQsos {false};   // il log di NBMODES ha gia' dei QSO
      bool otherWindow {false};  // in questo avvio c'e' gia' il benvenuto o la finestra delle novita'
      bool testMode {false};     // --test-mode senza finestre
    };
    inline bool shouldPropose (Ask const& a)
    {
      return !a.asked && !a.sources && !a.logHasQsos && !a.otherWindow && !a.testMode;
    }

    // Apre in sola lettura senza impedire all'altro programma di scrivere, rinominare o cancellare il file
    // (su Windows QFile non concede la cancellazione).
    bool openSharedRead (QFile& file, QString const& path);
  }
}

#endif
