// NBMODES-IC8TEM - Monitor acceso anche se la radio non risponde all'avvio (GPLv3)
// IC8TEM-Claude (22/12, voce 572, IK0NHT): con la porta CAT sbagliata o la radio spenta il Monitor restava grigio e la
// cascata ferma per tutta la sessione, perche' si accendeva solo alla prima risposta della radio. Ora al primo guasto
// del CAT (o dopo qualche secondo di silenzio) si accende da solo, una volta per sessione. Qui ci sono la regola che
// dice se si puo' (refusal) e la bandierina «acceso senza radio» (Flag): finche' e' alzata, dove il Monitor decide se
// mandare comandi alla radio deve valere come spento (forRig), se no partirebbe una frequenza mai letta dalla radio.
// Solo regole: nessun comando, nessun timer, nessuna finestra. Si usa tutto dal thread della finestra.
// Le prove sono in test_nbm_monitor_no_rig.
#ifndef NBM_MONITOR_NO_RIG_HPP
#define NBM_MONITOR_NO_RIG_HPP

#include <QLatin1String>
#include <QString>

namespace nbm
{
  namespace monitornorig
  {
    struct Inputs
    {
      bool realRig {false};               // radio diversa da None e non in solo ascolto
      bool everOnline {false};            // la radio ha gia' risposto in questa sessione
      bool monitoring {false};
      bool monitorOffAtStartup {false};   // Impostazioni: «Monitor spento all'avvio»
      bool tciAudio {false};              // audio di ricezione dal TCI: senza radio non c'e'
      QString mode;
      bool wavBusy {false};               // file WAV in lettura o in caricamento
      bool txBusy {false};                // TX, PTT o Tune
      bool closing {false};
      bool done {false};                  // Flag::done ()
    };

    // nell'ordine in cui si guardano: se i motivi sono piu' d'uno vale il primo
    enum class Refusal {None, NoRig, WasOnline, AlreadyOn, OffAtStartup, TciAudio, Mode, Wav, Tx, Closing, Done};

    // Wav e Tx passano da soli: chi chiama non segna nulla e ci riprova al guasto successivo
    inline Refusal refusal (Inputs const& in)
    {
      if (!in.realRig) return Refusal::NoRig;
      if (in.everOnline) return Refusal::WasOnline;
      if (in.monitoring) return Refusal::AlreadyOn;
      if (in.monitorOffAtStartup) return Refusal::OffAtStartup;
      if (in.tciAudio) return Refusal::TciAudio;
      // Echo tiene il Monitor fermo per regola sua, FreqCal misura la radio: senza radio non hanno senso
      if (in.mode == QLatin1String ("Echo") || in.mode == QLatin1String ("FreqCal")) return Refusal::Mode;
      if (in.wavBusy) return Refusal::Wav;
      if (in.txBusy) return Refusal::Tx;
      if (in.closing) return Refusal::Closing;
      if (in.done) return Refusal::Done;
      return Refusal::None;
    }

    inline bool canStart (Inputs const& in)
    {
      return Refusal::None == refusal (in);
    }

    // per il registro (in italiano, come le altre righe)
    inline char const * text (Refusal r)
    {
      switch (r)
        {
        case Refusal::None: return "si puo' accendere";
        case Refusal::NoRig: return "nessuna radio configurata o solo ascolto";
        case Refusal::WasOnline: return "la radio ha gia' risposto in questa sessione";
        case Refusal::AlreadyOn: return "Monitor gia' acceso";
        case Refusal::OffAtStartup: return "nelle Impostazioni c'e' «Monitor spento all'avvio»";
        case Refusal::TciAudio: return "l'audio di ricezione arriva dal TCI";
        case Refusal::Mode: return "modo Echo o FreqCal";
        case Refusal::Wav: return "file WAV in lettura";
        case Refusal::Tx: return "trasmissione, PTT o Tune in corso";
        case Refusal::Closing: return "programma in chiusura";
        case Refusal::Done: return "gia' acceso da solo una volta, o l'operatore ha premuto Monitor o Stop";
        }
      return "?";
    }

    // «Monitor acceso senza radio». Una sola, della finestra
    class Flag
    {
    public:
      bool active () const {return active_;}
      bool done () const {return done_;}

      // accensione senza radio: da chiamare PRIMA di monitor (true), cosi' nessun comando scappa nel mezzo
      void start ()
      {
        active_ = true;
        done_ = true;
      }

      // la radio ha risposto: da qui il Monitor vale di nuovo anche per lei. Va chiamata quando lo stato della radio e'
      // gia' stato confrontato (dopo reconcile), se no la QRG ricordata non torna. done resta com'e'
      void rigOnline () {active_ = false;}

      // L'operatore ha premuto davvero Monitor o Stop (segnale clicked: il programma chiama da solo le stesse funzioni).
      // «monitoring» e' il Monitor DOPO il clic. In ogni caso l'accensione automatica non si ripete piu'.
      // Se il clic lascia il Monitor acceso la bandierina resta com'e': per esempio il Monitor riacceso a mano dopo uno
      // Stop fatto dal programma, che la lascia alzata. Il clic dice «voglio ascoltare», non «la frequenza a
      // video e' quella della radio»: quella non l'ha ancora letta nessuno, e con Fake It ne uscirebbe una dial TX
      // sbagliata al primo collegamento. Percio' i comandi restano fermi finche' la radio non risponde (rigOnline).
      // Se il clic spegne il Monitor la bandierina non serve piu': i comandi sono gia' fermi perche' e' spento.
      // Qui non si alza mai: un Monitor acceso a mano con la bandierina bassa funziona come prima della voce 572.
      void operatorActed (bool monitoring)
      {
        done_ = true;
        operator_ = true;
        wanted_ = monitoring;
        if (!monitoring) active_ = false;
      }

      // IC8TEM-Claude (22/12, voce 591): Monitor acceso o spento quando la radio si collega. Finora decideva solo «Monitor
      // spento all'avvio» delle Impostazioni: un Monitor spento a mano a radio scollegata si riaccendeva da solo, e uno
      // acceso a mano si spegneva. Se l'operatore ha scelto vale la sua scelta; un Monitor acceso adesso non si spegne
      // (l'ha acceso Tune o una TX dopo il clic), e uno fermato dal programma torna come l'operatore lo voleva
      bool atConnection (bool monitoring, bool fromSettings) const
      {
        return operator_ ? monitoring || wanted_ : fromSettings;
      }

      // IC8TEM-Claude (22/12, voce 591): frequenza scelta dall'operatore mentre un tentativo di collegamento e' in corso.
      // Il comando non parte (forRig e' falso): va tenuta da parte come fra due tentativi (voce 479), radio e TX comprese
      bool keepsChosenFrequency (bool frequencyKnown) const {return active_ && !frequencyKnown;}

      // il Monitor come lo deve vedere chi manda comandi alla radio
      bool forRig (bool monitoring) const {return monitoring && !active_;}

    private:
      bool active_ {false};
      bool done_ {false};
      bool operator_ {false};   // l'operatore ha premuto Monitor o Stop
      bool wanted_ {false};     // ... e l'ultima volta l'ha lasciato acceso
    };
  }
}

#endif
