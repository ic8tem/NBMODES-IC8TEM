// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 427, IC8TEM: «HO BISOGNO DI QUESTO TIPO DI MACRO, COME DA MSHV», bozzetto
// docs/bozzetti/voce-427-macro-mshv-approvato.html approvato alla lettera il 15/12): macro dei messaggi Tx1-Tx7 della
// serie MSK144, FT8, FT4, Q65, JT65 (e MSKMS), come la finestra Macros di MSHV (HvMakros, HvTxW::DecodeMacros).
// Solo logica, niente finestre: la usano MainWindow (mainwindow_txmacros.cpp) e la scheda Macro delle Impostazioni
// (NbmTxMacrosPanel); la prova tests/unit/common/test_nbm_tx_macros.cpp.
//
// Regola ferma: le macro di serie danno esattamente i messaggi di oggi. Per questo MainWindow cambia una riga Tx solo
// se il programma vi ha messo proprio il messaggio della macro di serie: tutti i casi speciali (nominativi non standard
// a due, messaggi brevi MSK144, codici EME, «TU;» del Roundup, Fox e Hound...) restano al programma.
#ifndef NBM_TX_MACROS_HPP
#define NBM_TX_MACROS_HPP

#include <QString>
#include <QStringList>

class QSettings;

namespace nbm
{
  namespace txmacro
  {
    // attivita' come SpecialOperatingActivity (0 = Standard, 1 NA VHF, 2 EU VHF, 3 Field Day, 4 RTTY Roundup,
    // 5 WW Digi, 6 Fox, 7 Hound, 8 ARRL Digi, 9 Q65 Pileup)
    enum Activity {Standard = 0, NaVhf = 1, EuVhf = 2, FieldDay = 3, Rtty = 4, WwDigi = 5, Fox = 6, Hound = 7,
                   ArrlDigi = 8, Q65Pileup = 9};

    // Fox e Hound: i messaggi li compone sempre il programma (bozzetto, «Fox e Hound restano al programma»)
    bool editable (int activity);

    // Tx1..Tx7 di serie per l'attivita' (vuota per Fox e Hound); fdExchange e ruExchange sono gli scambi di
    // Impostazioni › Avanzate, scritti nella macro come fa MSHV (hvmakros.cpp 498-510)
    QStringList defaults (int activity, QString const& fdExchange, QString const& ruExchange);

    // macro salvate (NBM/MsMacros/B per lo Standard, la chiave della voce 148 che usa anche MSKMS; NBM/MsMacros/B<n>
    // per le altre attivita'); una riga uguale a quella di serie si salva vuota e vuota vuol dire «di serie», cosi' un
    // cambio dello scambio in Avanzate arriva anche alle macro non toccate
    QStringList load (QSettings * settings, int activity, QString const& fdExchange, QString const& ruExchange);
    void save (QSettings * settings, int activity, QStringList const& macros, QString const& fdExchange,
               QString const& ruExchange);

    struct Fields
    {
      QString myCall;
      QString hisCall;
      bool bracketMy {false};    // «<IC8TEM/P>»: nominativo non standard, si manda col codice (hash)
      bool bracketHis {false};
      QString report;    // "-10"; RST "559" nel Roundup; "55" nell'EU VHF
      QString myGrid;    // come in Impostazioni (4 o 6 caratteri)
      bool grid6 {false};   // %G6 di 6 caratteri (MSHV: solo Tx2 e Tx3 dell'EU VHF in questi modi)
      QString qrg;       // "370"
      QString serial;    // "0001"
    };
    // segnaposto di MSHV: %M %T %R %G4 %G6 %QRG %N %O %H %SO %SH. Senza il suo nominativo una macro con %T, %H o %SH
    // resta vuota (come MSHV con il campo vuoto); maiuscolo, spazi semplici
    QString expand (QString const& macro, Fields const& f);

    // MainWindow: RR73 -> RRR in fondo al messaggio quando il programma manda RRR (scelta in Impostazioni, Q65 EME)
    QString applyRr73 (QString const& message, bool sendRr73);

    // controllo del messaggio di una riga (line 1..7) prima di trasmetterlo
    enum class Verdict {Ok, Empty, FreeText, TooLong, WrongRole};
    struct Check
    {
      Verdict verdict {Verdict::Ok};
      bool ok () const {return verdict == Verdict::Ok;}
    };
    // messaggi standard di FT8/FT4/MSK144/Q65 (e JT65): due nominativi con locatore, rapporto, R+rapporto, RRR, RR73,
    // 73, scambi dei contest; CQ [direzione|kHz] nominativo [locatore]. Ogni riga ha il suo ruolo, quello che Auto Seq
    // si aspetta: Tx1 locatore o niente, Tx2 rapporto o scambio, Tx3 R+rapporto o R+scambio, Tx4 RRR o RR73, Tx5 73 o
    // RR73, Tx6 e Tx7 CQ
    Check check (QString const& message, int line);
    // serie JTMS/FSK441/ISCAT/JT6M (testo libero): solo i caratteri che quei modi trasmettono
    Check checkFreeTextMs (QString const& message);
  }
}

#endif
