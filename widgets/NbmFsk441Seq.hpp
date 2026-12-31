// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, voce 10, proposte FSK441 1-4): auto-sequenza IARU di FSK441 come MSHV, messaggi FSK441 propri,
// rapporto automatico dai ping e momento della registrazione. Solo logica, niente finestre: la usa MainWindow e la
// prova tests/unit/common/test_nbm_fsk441_seq.cpp con righe finte.
//
// In aria resta il testo libero di FSK441 (generatore di MSHV), compatibile con MSHV e WSJT 7:
//   Tx1 "K1ABC IC8TEM"        chiamata
//   Tx2 "K1ABC IC8TEM 26"     rapporto
//   Tx3 "K1ABC IC8TEM R26"    R + rapporto
//   Tx4 "RRR"
//   Tx5 "73"
//   Tx6 "CQ IC8TEM"
// Rapporto IARU per il meteor scatter: prima cifra = durata (2 fino a 5 s, 3 fino a 20 s, 4 fino a 2 minuti, 5 oltre),
// seconda = forza (6 fino a S3, 7 S4-S5, 8 S6-S7, 9 da S8). La forza si stima dal dB del ping (scala del decoder di MSHV).
#ifndef NBM_FSK441_SEQ_HPP
#define NBM_FSK441_SEQ_HPP

#include <QString>
#include <QStringList>
#include <QtGlobal>

class QSettings;

namespace nbm
{
  namespace fsk441
  {
    struct Messages
    {
      QString tx[8];   // tx[1]..tx[7], tx[0] non usato (tx[7]: CQ con la frequenza, solo dalle macro)
    };

    // messaggi Tx1..Tx6; senza nominativo del corrispondente restano vuoti Tx1..Tx3 (Tx4, Tx5, Tx6 sempre pieni)
    Messages messages (QString const& myCall, QString const& hisCall, QString const& reportSent);

    // solo i caratteri che il generatore FSK441 di MSHV trasmette (spazio, 0-9, A-Z, . , ? / # $), maiuscolo
    QString clean (QString const& text);

    int durationDigit (int pingMs);   // 2..5
    int strengthDigit (int pingDb);   // 6..9
    // IC8TEM-Claude (10/12, voce 148): forza in JT6M e MSKMS (6..9), soglie 5/11/15 dB del rapporto di MSHV
    int strengthDigitJt6m (int pingDb);
    // MSKMS: cifra della durata di GetStandardRPT di MSHV (decodermsk144.cpp), sotto 0.5 s 2, 1 s 3, 5 s 4, poi 5
    int durationDigitMsk (int pingMs);
    // IC8TEM-Claude (10/12, voce 148, IC8TEM: «anche iscat e mskms hanno i rapporti come fsk441»): forza in ISCAT (6..9)
    int strengthDigitIscat (int db);

    // scala del rapporto del modo del display MS: FSK441/FSK315 (IARU, picco del ping), JT6M (durata IARU, forza
    // strengthDigitJt6m), MSKMS (tutto come GetStandardRPT di MSHV: durata 0.5/1/5 s, forza 5/11/15 dB), ISCAT
    // (durata IARU sul tempo analizzato, forza strengthDigitIscat)
    enum class Scale {Fsk441, Jt6m, Mskms, Iscat};
    Scale scaleFor (QString const& msMode);
    // es. "26"; senza ping misurati (ms <= 0) "26"
    QString report (int maxPingMs, int maxPingDb, Scale scale = Scale::Fsk441);

    // caratteri che il generatore del modo trasmette: JT6M come FSK441 (clean); ISCAT e JTMS 0-9 A-Z spazio / . ? -;
    // gli altri (FSK441 ha gia' i messaggi puliti, MSKMS impacchetta come JT65) invariati
    QString cleanTx (QString const& text, QString const& msMode);
    // modo per il log ADIF: ISCAT-A/B -> ISCAT, MSKMS (MSK144 v1 di MSHV) -> MSK144, gli altri invariati
    QString adifMode (QString const& msMode);

    QString baseCall (QString const& call);   // nominativo senza prefisso o suffisso «/»
    bool looksLikeCall (QString const& token);

    // quello che una riga ricevuta contiene, a parole intere (una riga FSK441 puo' ripetere il messaggio o tagliarlo)
    struct Received
    {
      bool hasMy {false};      // il mio nominativo
      bool hasHis {false};     // il nominativo del corrispondente
      QString other;           // il nominativo che segue il mio («IC8TEM K1ABC ...»)
      QString report;          // "26" (anche da "R26", senza la R)
      bool rReport {false};    // era "R26"
      bool rrr {false};        // RRR o RRRR
      bool s73 {false};        // 73
      QString grid;            // voce 148: locatore («JN70», «JN70CN»), solo se la riga e' per me o e' «RR JN70»
      bool rGrid {false};      // preceduto da «RR» o «R»
    };
    // exchange (voce 148): MacroReport / MacroGrid / MacroContest, il tipo delle macro del modo (exchangeFor);
    // locatori e RSQ a 3 cifre contano solo coi tipi MacroGrid e MacroContest
    Received parse (QString const& text, QString const& myCall, QString const& hisCall, int exchange = 0);

    struct Step
    {
      int ntx {0};             // 1..6 = messaggio da trasmettere ora; 0 = nessun cambio
      QString hisCall;         // nuovo corrispondente (vuoto = invariato)
      QString reportRcvd;      // rapporto ricevuto, se la riga ne porta uno
      bool log {false};        // registra il QSO adesso
      bool stopTx {false};     // QSO finito: niente altre TX automatiche
      QString why;             // per il verboso
    };

    // Avanzamento come MSHV: dal messaggio in trasmissione (curNtx) e dalla riga decodificata.
    //  Tx6 (CQ) / nessuno: «IC8TEM K1ABC [26|R26]» -> K1ABC diventa il corrispondente, Tx2 (o Tx3 / Tx4)
    //  Tx1 (chiamata):     «IC8TEM K1ABC 26» -> Tx3; «... R26» -> Tx4; solo i nominativi -> Tx2
    //  Tx2 (rapporto):     «R26» -> Tx4; «RRR» -> Tx5 e log; «IC8TEM K1ABC 26» -> Tx3
    //  Tx3 (R+rapporto):   «RRR» (o «73» col suo nominativo) -> Tx5 e log; «R26» -> Tx4
    //  Tx4 (RRR):          «73» -> log e fine delle TX; «RRR» -> Tx5 e log
    //  Tx5 (73):           nessun cambio
    // Una riga per me da un altro nominativo durante un QSO non cambia niente (why lo dice).
    Step next (int curNtx, QString const& text, QString const& myCall, QString const& hisCall, int exchange = 0);

    // IC8TEM-Claude (30/12, voce 899, IC8TEM: una riga (N) guida la sequenza solo se e' intera e coi due nominativi giusti):
    // la riga e' un solo messaggio per me dal DX, letto per intero e senza niente d'altro. Il ping lo ripete, quindi:
    //  - almeno una copia intera di «mio suo», «mio suo 26» (o R26, RRR, 73), «mio suo 26 26»;
    //  - il resto e' lo stesso messaggio che gira; solo la prima e l'ultima parola possono essere tagliate o sporche, mai
    //    un altro rapporto o un altro nominativo;
    //  - senza rapporto deve ricominciare («mio suo mio»), se no non si sa se il rapporto e' stato tagliato
    // «RRR» e «73» da soli non hanno i nominativi: non sono righe intere
    bool wholeForMe (QString const& text, QString const& myCall, QString const& hisCall, int exchange = 0);
    // la riga del periodo hhmmss arriva ancora in tempo: il periodo dopo (la mia TX) non e' finito. PC lento: il motore N
    // puo' finire molto dopo, e una riga vecchia non deve cambiare il messaggio
    bool freshPeriod (int hhmmss, int nowSecondOfDay, double trPeriod);

    // doppio clic su una riga: chi chiamare e con quale messaggio
    //  «IC8TEM K1ABC [26|R26]» -> come la risposta a un CQ; «CQ K1ABC», «CQ 370 K1ABC», «K1ABC G4XYZ 27» -> G4XYZ (chi trasmette), Tx1
    Step pick (QString const& text, QString const& myCall, int exchange = 0);

    // ---- IC8TEM-Claude (11/12, voce 178: proposte FSK441 5, 7, 14, 17) ----

    // proposta 5 (IC8TEM: «CW ID: sì, a fine QSO»): il messaggio trasmesso chiude il QSO (porta un «73» a parola intera,
    // non un CQ): dopo di lui va l'identificativo in CW
    bool endsQso (QString const& txText);

    // proposta 7 (IC8TEM: «144,370 random di serie; QSY dopo il CQ»): «CQ 375 K1ABC» = chi chiama ascolta le risposte a
    // 144,375 (kHz della stessa banda, come MSHV e WSJT); -1 se la riga non ha un CQ con il numero
    int cqQsyKHz (QString const& text);
    // frequenza della QSY: stessi MHz della frequenza attuale, kHz del CQ (144,360 e «CQ 375» -> 144,375)
    qint64 qsyDialHz (qint64 dialHz, int kHz);
    // frequenza random di FSK441 su 2 m (144,370) e quella di MSK144 (144,360) da cui la pillola FSK441 la sposta;
    // 0 = non si cambia (altra banda, o frequenza scelta dall'operatore, es. uno sked)
    qint64 const kRandom2mHz = 144370000;
    qint64 const kMsk1442mHz = 144360000;
    qint64 randomDialHz (qint64 dialHz, bool toFsk441);

    // proposta 14 (IC8TEM: «spot a PSK Reporter e al DX cluster»): chi trasmette la riga e il suo locatore.
    // Il testo FSK441 e' rumoroso: il nominativo vale solo se ripetuto (due volte nella riga) o se la riga e' un messaggio
    // pulito («CQ K1ABC [KN05]», «CQ 375 K1ABC», «G4XYZ K1ABC [26|R26]»); il mio nominativo non si spotta mai
    struct Spot
    {
      QString call;   // vuoto = niente spot
      QString grid;
    };
    Spot spot (QString const& text, QString const& myCall);

    // proposta 17 (IC8TEM: «sked da KST in un clic»): messaggio di sked nella chat ON4KST, es. «sked 144.370 FSK441 1st»,
    // «pse sked 370 fsk u 2nd», «QRV FSK441 144370 I go 1st». 1st/2nd e' il periodo di chi scrive, salvo «U»/«YOU»/«UR»
    // prima (allora e' il mio)
    struct KstSked
    {
      bool ok {false};
      qint64 dialHz {0};       // frequenza (0 = non scritta: resta la mia)
      QString mode;            // "FSK441", "MSK144"... (vuoto = non scritto)
      int myFirst {-1};        // 1 = io trasmetto nel primo periodo, 0 = nel secondo, -1 = non scritto
    };
    // dialHz = frequenza attuale, per completare «370» (kHz) in 144,370
    KstSked parseKstSked (QString const& text, qint64 dialHz);
    // messaggi pronti per KST (si mandano solo col clic dell'operatore)
    QString kstQrvText (QString const& mode, qint64 dialHz, bool txFirst);   // «QRV FSK441 144.370 1st»
    QString kstTnxText (QString const& mode);   // «TNX QSO FSK441 73» (diretto al corrispondente)

    // IC8TEM-Claude (11/12, voce 148, IC8TEM: «per i modi MSKMS JT6M ISCAT JTMS prendi da MSHV il sistema delle
    // macro»): le macro della finestra Macros di MSHV (HvMakros). Due gruppi di 7 come in MSHV: A per JTMS, FSK441,
    // FSK315, ISCAT-A/B, JT6M (regione IARU 1/2/3 e tipo rapporto / locatore / RSQ e numero progressivo), B per MSKMS
    // (il gruppo MSK di MSHV). Segnaposto: %M mio nominativo, %T suo, %R rapporto, %G4 %G6 mio locatore, %QRG
    // frequenza d'ascolto, %N numero progressivo, %O %H suffisso mio/suo, %SO %SH cifra + suffisso mio/suo.
    enum MacroKind {MacroReport = 0, MacroGrid = 1, MacroContest = 2};
    QStringList defaultMacrosA (int region, int kind);   // region 0..2 = Regione 1..3
    QStringList defaultMacrosB ();
    bool macroGroupA (QString const& msMode);           // false per MSKMS

    struct Macros
    {
      int region {0};
      int kind {MacroReport};
      QStringList a;   // 7 macro, gruppo JTMS/FSK441/ISCAT/JT6M
      QStringList b;   // 7 macro, MSKMS
      QString rsq {QStringLiteral ("599")};   // TX RSQ del tipo MacroContest (MSHV: «TX RSQ», di serie 599)
      int serial {1};  // %N, numero progressivo (sale a ogni QSO registrato col tipo MacroContest)
      QString qrg;     // %QRG, 3 cifre dei kHz dove si ascolta; vuoto = quelle della frequenza della radio
    };
    // NBM/MsMacros/...; senza chiavi (o con macro vuote) quelle di serie di MSHV: Regione 1, rapporto
    Macros loadMacros (QSettings * settings);
    void saveMacros (QSettings * settings, Macros const& m);
    // IC8TEM-Claude (11/12, revisione 1.9.0): loadMacros rilegge 7 chiavi dell'ini; a ogni riga MS decodificata (e a
    // ogni doppio clic) si usa questa, che le rilegge solo dopo saveMacros o invalidateMacrosCache. Solo thread GUI;
    // il riferimento vale fino alla prossima saveMacros
    Macros const& cachedMacros (QSettings * settings);
    void invalidateMacrosCache ();

    struct MacroFields
    {
      QString myCall;
      QString hisCall;
      QString report;   // "26", o RSQ "559" col tipo MacroContest
      QString myGrid;   // 4 o 6 caratteri
      QString qrg;      // "370"
      QString serial;   // "001"
      bool grid6 {true};   // %G6 di 6 caratteri (gruppo A); nel gruppo B MSHV lo taglia a 4
    };
    // i campi delle macro dal modo del display e dalle impostazioni: rapporto dai ping o RSQ, numero a 3 cifre,
    // QRG dalle impostazioni o dalle cifre dei kHz della frequenza (dialHz)
    MacroFields macroFields (Macros const& m, QString const& msMode, QString const& myCall, QString const& hisCall,
                             QString const& myGrid, QString const& pingReport, qint64 dialHz);
    QString expandMacro (QString const& macro, MacroFields const& f);
    // tipo di scambio per parse/next/pick: quello scelto per il gruppo A, sempre MacroReport per MSKMS
    int exchangeFor (Macros const& m, QString const& msMode);
    // Tx1..Tx7 dalle 7 macro; senza nominativo del corrispondente le macro con %T (e i suoi suffissi) restano vuote
    Messages messagesFromMacros (QStringList const& macros, MacroFields const& f);
  }
}

#endif
