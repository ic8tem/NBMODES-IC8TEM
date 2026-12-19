// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM - voce 482: TX sulla stessa frequenza del DX (decisione pura, senza Qt Widgets)
// IC8TEM-Claude (17/12, voce 482, IK0NHT Pierluigi via IC8TEM: «nbmodes si rifiuta di chiamare sulla stessa frequenza
// della stazione che si chiama. Fa così anche jtdx ... Si potrebbe rimuovere?»).
//
// Da dove viene il vincolo. Non e' una voce nostra: e' la regola di WSJT-X nell'auto-sequenza (auto_sequence,
// commento originale «auto stop to avoid accidental QRM»; in NBMODES sta in DecodedMessageReaction::planAutoSequence,
// effetto ClickStopTx). Mentre chiamo il DX (Tx1, o Tx2 senza Tx1) con Abilita TX acceso, se il DX risponde a un'ALTRA
// stazione e la sua riga cade entro 50 Hz dalla mia frequenza TX (auto_sequence (…, 25, 50)), la TX si
// ferma. La riga del DX sta sulla frequenza del DX: quindi chi chiama sulla frequenza del DX viene fermato ogni volta
// che il DX lavora un altro. JTDX fa lo stesso (haltTx «not owner of the frequency», guardia di 51 Hz in FT8, 84 in FT4).
// Il perche' di WSJT-X: chi fa doppio clic senza «Blocca Freq TX» finisce sulla frequenza del DX, quindi anche la
// stazione che il DX ha scelto di solito trasmette li', nel MIO stesso periodo: continuare a chiamare li' copre il suo
// rapporto. Non e' una protezione della radio: e' buona educazione contro il QRM.
//
// La scelta (NBM/AllowTxOnDxFreq, accesa di serie come chiede IK0NHT): accesa, la regola non scatta in FT8/FT4 e la
// chiamata prosegue come se fossi su un'altra frequenza (con «Pausa mentre il DX lavora un'altra stazione» accesa,
// voce 251, al posto dello stop c'e' quella pausa). Restano le regole del modo: Fox/Hound, SuperFox e le attivita'
// speciali (contest) tengono la regola di WSJT-X; gli altri modi (Q65, JT65, JT9, JT4, FST4 con la stessa tolleranza
// di 50 Hz; MSK144 e JT9 veloce con la F Tol) la tengono com'e'. Con la Caccia W&P+ o la Multi Answer
// accese la regola resta anche in FT8/FT4: li' non e' un rifiuto, e' il modo in cui lasciano il bersaglio che lavora un
// altro e passano al prossimo (gestore di ClickStopTx in MainWindow).
#ifndef NBM_TX_ON_DX_FREQ_HPP
#define NBM_TX_ON_DX_FREQ_HPP

#include <QString>
#include <limits>

namespace nbm
{
  namespace txondx
  {
    // I modi in cui vale la scelta: quelli della richiesta di IK0NHT (FT8 e FT4).
    inline bool modeCovered (QString const& mode)
    {
      return mode == QLatin1String ("FT8") || mode == QLatin1String ("FT4");
    }

    // La scelta che arriva al piano dell'auto-sequenza: quella dell'operatore, salvo con Caccia W&P+ o Multi Answer.
    inline bool optionActive (bool setting, bool huntOn, bool multiAnswerOn)
    {
      return setting && !huntOn && !multiAnswerOn;
    }

    // true = la regola di WSJT-X «il DX risponde a un altro vicino alla mia TX: ferma la TX» NON va applicata.
    // allow: la scelta dell'operatore; specialActivity: Fox, Hound, SuperFox o un'attivita' speciale (contest);
    // stopTolerance: quella passata ad auto_sequence (infinita = regola che non guarda la frequenza: resta sempre).
    inline bool keepCallingOnDxFrequency (bool allow, QString const& mode, bool specialActivity, unsigned stopTolerance)
    {
      if (!allow || specialActivity) return false;
      if (stopTolerance == std::numeric_limits<unsigned>::max ()) return false;
      return modeCovered (mode);
    }
  }
}

#endif
