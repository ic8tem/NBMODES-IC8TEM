// NBMODES-IC8TEM - Multi Answer (GPLv3)
// Protocollo Multi Answer Auto Seq di MSHV (LZ2HV, GPLv3) e sblocco degli slot di MSHV-IC8TEM.
// Bozzetto M4 «MultiAnswer-proposta» approvato il 1/12. Qui le impostazioni e la finestra delle opzioni;
// la coda, gli slot e la trasmissione stanno nella finestra principale (mainwindow_multianswer.cpp).
#ifndef NBM_MULTI_ANSWER_HPP
#define NBM_MULTI_ANSWER_HPP

#include <QDialog>
#include <QString>

class QSettings;

namespace nbm
{
  struct MultiAnswerSettings
  {
    int maxSlots {1};              // 1-5; con piu' di 1 servono lo sblocco o le bande dove LZ2HV lo consente
    bool ft4Slots {false};         // voce 860: slot simultanei anche in FT4 (stessi limiti)
    bool smsg {true};              // messaggio composto (RR73 + rapporto), come il Fox
    bool standardProtocol {true};
    int order {0};                 // 0 novita' poi il piu' lontano, 1 il piu' forte, 2 in ordine di arrivo
    int tries {4};                 // prove per slot prima di lasciarlo
    bool skipWorked {true};        // salta chi e' gia' lavorato sulla banda
    bool unlock {false};           // sblocco degli slot TX (MSHV-IC8TEM)
    bool followAnswer {true};      // W2: l'auto-sequenza segue chi risponde dopo un cambio di chiamata (come JTDX)
    bool cqFreeSlot {false};       // IC8TEM-Claude (5/12): CQ in uno slot libero mentre gli altri fanno QSO (come MSHV)
    bool pathTieBreak {true};      // IC8TEM-Claude (10/12, voce 200): a pari punteggio prima la tratta piu' aperta
    bool lotwUnconfirmed {false};  // IC8TEM-Claude (10/12, voce 201): avanti in coda i DXCC non confermati su LoTW
    bool snrTrend {true};          // IC8TEM-Claude (10/12, voce 182, idea di VU3EXH dal firmware sBITX): bonus a chi sale, malus a chi cala
    // IC8TEM-Claude (22/12, voce 553, DK5EW: «automatic logging for not confirming each single QSO in Multi?»; IC8TEM:
    // «impostazione del log a richiesta dell'utente: se unito o diviso. quando diviso, a fine sessione mostriamo l'adif dove sia»)
    bool autoLog {false};          // QSO della MA nel log senza la finestra Log QSO (anche con «Chiedi di registrare»)
    bool splitLog {false};         // false = unito (log di sempre); true = diviso: un ADIF per sessione MA (NbmMaLogFile.hpp)

    void load (QSettings *);
    void save (QSettings *) const;
  };

  class MultiAnswerDialog : public QDialog
  {
    Q_OBJECT
  public:
    MultiAnswerDialog (MultiAnswerSettings *, QWidget * parent);
  Q_SIGNALS:
    void changed ();
  private:
    MultiAnswerSettings * s_;
  };
}

#endif
