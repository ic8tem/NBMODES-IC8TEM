// NBMODES-IC8TEM - log della Multi Answer: automatico e unito o diviso (GPLv3)
//
// IC8TEM-Claude (22/12, voce 553). DK5EW (1.12.0, FT8 su 144,174 MHz): «automatic logging for not confirming each single
// QSO in Multi?». Decisione di IC8TEM: «impostazione del log a richiesta dell'utente: se unito o diviso. quando diviso, a
// fine sessione mostriamo l'adif dove sia».
//  - unito (di serie): i QSO della Multi Answer vanno nel log di sempre, come prima;
//  - diviso: vanno solo in un ADIF loro, uno per sessione della Multi Answer (dall'accensione allo spegnimento), nella
//    cartella MultiAnswer accanto al log. Non vanno nel log ADIF di sempre, ne' in UDP, N1MM, Club Log, QRZ, Cloudlog o
//    eQSL: chi divide il log li vuole controllare e importare da se'. Contano lo stesso come lavorati (B4): in memoria
//    subito, e dopo un riavvio perche' il caricamento del log legge anche la cartella MultiAnswer.
// Qui solo decisioni pure e nomi, cosi' si provano senza la finestra principale (test_nbm_multianswer_sim).
#ifndef NBM_MA_LOG_FILE_HPP
#define NBM_MA_LOG_FILE_HPP

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QString>

namespace nbm
{
  namespace malog
  {
    // cartella dei file della MA divisa, accanto al log ADIF di sempre
    inline QString folder (QString const& logPath)
    {
      return QFileInfo {logPath}.absoluteDir ().absoluteFilePath (QStringLiteral ("MultiAnswer"));
    }

    // un file per sessione della MA, col momento (UTC) del primo QSO della sessione
    inline QString fileName (QDateTime const& startUtc)
    {
      return QStringLiteral ("multianswer_%1Z.adi").arg (startUtc.toUTC ().toString (QStringLiteral ("yyyyMMdd_HHmmss")));
    }

    // il QSO va nel file della MA (true) o nel log di sempre (false): solo i QSO fatti con la MA accesa e il log diviso
    inline bool toSplitFile (bool splitLog, bool maQso)
    {
      return splitLog && maQso;
    }

    // la finestra Log QSO si salta: registrazione all'RR73 (voce 5) oppure, con «Registra in automatico i QSO della Multi
    // Answer», le registrazioni della MA (fine QSO dell'auto-sequenza o slot che chiude, mai il pulsante Log QSO premuto
    // dall'operatore: chi lo preme vuole vedere la finestra)
    inline bool noDialog (bool automatic, bool noDialogAsked, bool maQso, bool fromMa, bool maAutoLog)
    {
      return (automatic && noDialogAsked) || (maQso && fromMa && maAutoLog);
    }

    // IC8TEM-Claude (22/12, voce 586, controllo incrociato delle voci unite): «QSO della Multi Answer» si decide quando si
    // prendono i dati del QSO (captureLogQso), non quando si registra. Con la voce 555 la registrazione puo' arrivare piu'
    // tardi (fine TX, QSO in sospeso dopo Halt o cambio di banda, conferma arrivata dopo): prima il segno si leggeva solo
    // in scheduleLogQso, cosi' i QSO della MA rimandati, o chiusi con la MA appena spenta, andavano nel log di sempre, nei
    // servizi in rete e con la finestra Log QSO aperta. slotLogging: registrazione di uno slot (nbmMaLogSlot)
    inline bool maQsoAtCapture (bool maOn, bool slotLogging)
    {
      return maOn || slotLogging;
    }

    // voce 586: registrazione rimandata (nbmTxSwitchLogHeld) coi dati presi allora: file e finestra come se si fosse
    // registrato in quel momento, qualunque sia adesso lo stato della MA
    struct HeldLog
    {
      bool toSplit;
      bool noDialog;
    };
    inline HeldLog heldLog (bool capturedMa, bool splitLog, bool automatic, bool noDialogAsked, bool fromMa, bool maAutoLog)
    {
      return {toSplitFile (splitLog, capturedMa), noDialog (automatic, noDialogAsked, capturedMa, fromMa, maAutoLog)};
    }
  }
}

#endif
