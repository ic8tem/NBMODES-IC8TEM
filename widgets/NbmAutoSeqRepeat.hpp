// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 101, collaudo di Wait & Pounce): la regola «ripetizioni senza risposta» (Impostazioni ›
// Generale, NBM/AutoSeqRepeats, 4 di serie; «poi CQ», NBM/AutoSeqRepeatsCq, spento di serie) tolta da
// MainWindow::guiUpdate per provarla da sola (test_nbm_wp_collaudo). Stesso comportamento di prima, piu' un caso:
// - si contano solo TX di fila dello stesso messaggio (una TX ogni due periodi: entro 2,5 periodi dalla precedente);
// - vale solo con Abilita TX e Auto Seq accesi, in FT8/FT4/FT2, senza Accorda, Multi Answer, attivita' speciali; non per
//   Tx4 (RR73/RRR), Tx5 (testo libero), Tx6 e i messaggi che cominciano con «CQ »;
// - finite le ripetizioni: TX fermata (come il watchdog) o, con «poi CQ», ritorno al CQ;
// - NUOVO (voce 101): non vale mentre l'aggancio del tasto destro su Abilita TX (voce 90) chiama il suo DX. Li' conta il
//   watchdog (IC8TEM: «passi in trasmissione per un numero di volte pari al watchdog»): con 4 ripetizioni la chiamata si
//   fermava dopo 5 TX invece di 12 (watchdog 6 min in FT8), e con «poi CQ» cancellava il DX e passava al CQ.
// IC8TEM-Claude (22/12, voce 520, dal registro di IW2DNI, IC8TEM: «Sì, segnale»):
// - lo stop si decide PRIMA del PTT (wouldStop): l'ultima ripetizione permessa va in aria intera, quella dopo non accende
//   la radio. Prima la TX in piu' partiva e si fermava subito (PTT a vuoto e una riga Tx mai trasmessa nel registro);
// - le chiamate (Tx1, Tx2) fatte mentre il DX lavora un altro non si contano (dxBusy); il watchdog resta il tetto.
#pragma once

#include <QString>

namespace nbm
{
  namespace repeat
  {
    struct Context
    {
      int maxRepeats {4};          // NBM/AutoSeqRepeats (0 = mai)
      bool thenCq {false};         // NBM/AutoSeqRepeatsCq
      bool txEnabled {false};      // Abilita TX (m_auto)
      bool autoSeq {false};        // Auto Seq visibile, abilitato e acceso
      bool tune {false};
      bool multiAnswer {false};
      bool specialOperation {false};   // Fox/Hound, contest...
      QString mode;
      int ntx {1};                 // messaggio scelto (1..6)
      bool callArmCalling {false};  // voce 90: l'aggancio sta chiamando questo DX (conta il watchdog)
      bool dxBusy {false};         // voce 520: il DX sta lavorando un altro (solo col watchdog acceso, che resta il tetto)
    };

    enum class Outcome
    {
      NotApplicable,   // la regola non vale: il conto riparte da capo
      Counted,         // TX contata, si continua
      Stop,            // ripetizioni finite, «poi CQ» spento: TX fermata
      BackToCq,        // ripetizioni finite, «poi CQ» acceso: si torna al CQ
    };

    inline bool applies (Context const& c, QString const& message)
    {
      auto const bare = message.simplified ();
      return c.maxRepeats > 0 && c.txEnabled && c.autoSeq && !c.tune && !c.multiAnswer && !c.specialOperation
        && (c.mode == QLatin1String ("FT8") || c.mode == QLatin1String ("FT4") || c.mode == QLatin1String ("FT2"))
        && c.ntx != 4 && c.ntx != 5 && c.ntx != 6 && !bare.startsWith (QLatin1String ("CQ "))
        && !c.callArmCalling;
    }

    // stato del conto (in MainWindow: m_nbmRepeatMsg, m_nbmRepeatCount, m_nbmRepeatLastMs, m_nbmRepeatText)
    struct State
    {
      QString message;
      int count {0};
      qint64 lastMs {0};
      QString text;                // voce 520: testo della casella Tx (macro sostituite) da cui viene il messaggio: prima del
                                   // PTT il messaggio in aria non c'e' ancora
      void reset () {message.clear (); count = 0; lastMs = 0; text.clear ();}
    };

    // voce 520: solo mentre lo chiamo (Tx1, Tx2); dal Tx3 il QSO con me e' avviato e le ripetizioni si contano tutte
    inline bool callNotCounted (Context const& c) {return c.dxBusy && (c.ntx == 1 || c.ntx == 2);}

    inline bool consecutive (State const& s, qint64 nowMs, double trPeriod)
    {
      return s.lastMs > 0 && nowMs - s.lastMs < qint64 (2500.0 * trPeriod);
    }

    // voce 520: subito prima del PTT. true = le ripetizioni permesse sono gia' andate in aria tutte: la TX non parte e si
    // ferma. Con «poi CQ» e' sempre falso: la TX parte lo stesso, col CQ (onTxStart). Non tocca il conto.
    inline bool wouldStop (Context const& c, QString const& text, qint64 nowMs, double trPeriod, State const& s)
    {
      return !c.thenCq && !callNotCounted (c) && applies (c, text) && !s.text.isEmpty () && text.simplified () == s.text
        && consecutive (s, nowMs, trPeriod) && s.count >= c.maxRepeats;
    }

    // all'inizio di ogni TX (g_iptt passa a 1). Su Stop e BackToCq il conto e' gia' azzerato. Lo Stop qui resta solo come
    // rete: due testi diversi nella casella che danno lo stesso messaggio in aria sfuggono a wouldStop.
    inline Outcome onTxStart (Context const& c, QString const& message, qint64 nowMs, double trPeriod, State & s,
                              QString const& text = {})
    {
      if (!applies (c, message))
        {
          s.reset ();
          return Outcome::NotApplicable;
        }
      auto const bare = message.simplified ();
      if (bare != s.message || !consecutive (s, nowMs, trPeriod)) {s.message = bare; s.count = 0;}
      if (!callNotCounted (c)) ++s.count;
      s.lastMs = nowMs;
      s.text = text.simplified ();
      if (s.count > c.maxRepeats)
        {
          s.reset ();
          return c.thenCq ? Outcome::BackToCq : Outcome::Stop;
        }
      return Outcome::Counted;
    }
  }
}
