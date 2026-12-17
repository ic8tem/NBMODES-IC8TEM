#ifndef NBM_TCI_LINK_HPP
#define NBM_TCI_LINK_HPP

// IC8TEM-Claude (9/12, voce 36 «V12 TCI robusto come JTDX-VU»): logica pura del collegamento TCI, senza
// socket, timer o finestre, per provarla con QtTest senza SDR:
//
//   TciMessageBuffer   ricompone i comandi TCI arrivati spezzati in piu' messaggi WebSocket
//                      («vfo:0,0,14» + «074000;»); i messaggi completi passano subito come prima.
//   TciReconnect       server TCI caduto: un tentativo ogni 5 s (stessi tempi della voce 31 per CAT e
//                      scheda audio), mai durante la trasmissione, e nel registro solo i primi 5 tentativi
//                      e poi uno al minuto.

#include <QString>
#include <QStringList>
#include <QtGlobal>

namespace nbm
{
  class TciMessageBuffer
  {
  public:
    // aggiunge un messaggio WebSocket e restituisce i comandi completi (senza «;»). Un pezzo finale senza
    // «;» resta in attesa: se il messaggio dopo comincia con un comando noto (isCommand) il pezzo era gia'
    // completo e passa per primo, altrimenti i due pezzi si uniscono. flush() lo consegna comunque (chi
    // usa il buffer lo chiama dopo una breve attesa, cosi' i server che non mettono il «;» finale vanno
    // come prima).
    template<typename IsCommand>
    QStringList feed (QString const& message, IsCommand isCommand)
    {
      QStringList out;
      QString text = message;
      if (!pending_.isEmpty ())
        {
          if (isCommand (head (text))) out << pending_;
          else text.prepend (pending_);
          pending_.clear ();
        }
      int const last = text.lastIndexOf (';');
      QString const complete = last >= 0 ? text.left (last) : QString {};
      pending_ = text.mid (last + 1);
      if (pending_.trimmed ().isEmpty ()) pending_.clear ();
      for (auto const& part : complete.split (';'))
        if (!part.trimmed ().isEmpty ()) out << part;
      return out;
    }

    QStringList flush ()
    {
      QStringList out;
      if (!pending_.isEmpty ()) out << pending_;
      pending_.clear ();
      return out;
    }

    bool hasPending () const {return !pending_.isEmpty ();}
    void clear () {pending_.clear ();}

    // nome del comando all'inizio del testo («vfo» in «vfo:0,0,14074000;»)
    static QString head (QString const& text)
    {
      int end = text.size ();
      for (QChar c : {QChar {':'}, QChar {';'}, QChar {','}})
        {
          int const i = text.indexOf (c);
          if (i >= 0 && i < end) end = i;
        }
      return text.left (end).trimmed ().toLower ();
    }

  private:
    QString pending_;
  };

  class TciReconnect
  {
  public:
    static constexpr qint64 kIntervalMs = 5000;   // come la voce 31: un tentativo ogni 5 s

    // collegamento caduto all'ora now: se la serie non e' gia' in corso parte, primo tentativo fra 5 s
    // (l'SDR che chiude e riapre il TCI ha bisogno di un attimo). transmitting: la caduta e' avvenuta in
    // trasmissione, la TX deve restare ferma finche' l'operatore non la riabilita.
    void lost (qint64 now, bool transmitting)
    {
      if (transmitting) txStopped_ = true;
      if (retrying_) return;
      retrying_ = true;
      attempts_ = 0;
      downSince_ = now;
      next_ = now + kIntervalMs;
    }

    bool due (qint64 now, bool transmitting = false) const
    {
      return retrying_ && !transmitting && now >= next_;
    }

    int attempt (qint64 now)
    {
      if (!retrying_) return 0;
      next_ = now + kIntervalMs;
      return ++attempts_;
    }

    // collegamento tornato: true se stava riprovando
    bool restored (qint64 now)
    {
      if (!retrying_) return false;
      lastDownMs_ = now - downSince_;
      retrying_ = false;
      return true;
    }

    // la caduta in TX va segnalata una volta sola (per fermare la TX nella finestra)
    bool takeTxStopped ()
    {
      bool const r = txStopped_;
      txStopped_ = false;
      return r;
    }

    void reset () {retrying_ = false; attempts_ = 0; txStopped_ = false;}

    bool retrying () const {return retrying_;}
    int attempts () const {return attempts_;}
    qint64 lastDownMs () const {return lastDownMs_;}
    int secondsToNext (qint64 now) const
    {
      if (!retrying_ || now >= next_) return 0;
      return static_cast<int> ((next_ - now + 999) / 1000);
    }

    static bool shouldLog (int attempt) {return attempt >= 1 && (attempt <= 5 || attempt % 12 == 0);}

  private:
    bool retrying_ {false};
    bool txStopped_ {false};
    int attempts_ {0};
    qint64 next_ {0};
    qint64 downSince_ {0};
    qint64 lastDownMs_ {0};
  };

  // IC8TEM-Claude (17/12, voce 485, tester IW2DNI, SunSDR con ExpertSDR3 in TCI, IC8TEM: «iw2dni con expertsdr3
  // sunsdr lamenta blocchi di funzionamento di nbmodes, legati a blocchi di funzionamento del collegamento alla
  // radio»): la riconnessione della voce 36 parte solo quando il server CHIUDE il collegamento. Se ExpertSDR resta
  // fermo con il collegamento aperto (programma appeso, SunSDR che perde la rete, PC che si riprende da un blocco)
  // non arriva nessuna chiusura: NBMODES restava «collegato» per sempre, senza audio TCI (niente decodifiche), con
  // i cambi di banda rifiutati dopo 2 s e la TX che falliva. Questa logica pura (provata da test_nbm_tci_link)
  // decide, ogni mezzo secondo, cosa fare:
  //   Ping          subito dopo il collegamento (prova: il server risponde ai ping?) e poi dopo kQuietMs senza
  //                 messaggi: un ping WebSocket (il server risponde da solo con un pong);
  //   RestartAudio  collegamento vivo ma l'audio TCI non arriva da kAudioMs: si richiede «audio_start»
  //                 (al piu' una volta ogni kAudioEveryMs);
  //   Stale         nessun segno di vita da kStaleMs: collegamento appeso, lo si chiude e partono i tentativi
  //                 ogni 5 s della voce 36. Solo se il server ha gia' dimostrato su questo collegamento di
  //                 rispondere ai ping o di mandare l'audio che ci si aspetta: un server che non risponde ai ping e
  //                 non manda audio non viene mai dato per appeso (com'era prima).
  // In trasmissione (o col collegamento non pronto) non si giudica: gli orologi ripartono alla fine.
  class TciLiveness
  {
  public:
    static constexpr qint64 kQuietMs = 5000;
    static constexpr qint64 kStaleMs = 20000;
    static constexpr qint64 kAudioMs = 10000;
    static constexpr qint64 kAudioEveryMs = 30000;
    // revisione: piu' di 3 s fra due giri (PC in standby, thread della radio fermo): non si giudica, si riparte da li'
    static constexpr qint64 kGapMs = 3000;

    enum class Action {None, Ping, RestartAudio, Stale};

    // collegamento (ri)aperto e pronto
    void connected (qint64 now)
    {
      lastHeard_ = lastAudio_ = now;
      lastPing_ = lastAudioRequest_ = -kAudioEveryMs;
      answersPing_ = audioSeen_ = staleReported_ = wasExpecting_ = false;
      // revisione: un server che manda sempre qualcosa (sensori ogni 500 ms) non resterebbe mai 5 s in silenzio,
      // quindi senza questa prova non si saprebbe mai se risponde ai ping e un suo blocco non verrebbe scoperto
      probe_ = true;
      audioRequests_ = 0;
      lastTick_ = now;
    }

    // giro saltato (comando o attesa in corso): il thread e' vivo, non e' un buco
    void skipped (qint64 now) {lastTick_ = now;}

    void heard (qint64 now) {lastHeard_ = now;}
    void pong (qint64 now) {lastHeard_ = now; answersPing_ = true;}
    void audio (qint64 now) {lastHeard_ = lastAudio_ = now; audioSeen_ = true;}

    // ready: collegato e pronto; expectAudio: l'audio RX via TCI e' scelto nelle Impostazioni e l'SDR e'
    // avviato; paused: trasmissione in corso (non si giudica)
    Action tick (qint64 now, bool ready, bool expectAudio, bool paused)
    {
      bool const gap = lastTick_ >= 0 && now - lastTick_ > kGapMs;
      lastTick_ = now;
      if (!ready || paused || gap)
        {
          lastHeard_ = lastAudio_ = now;
          return Action::None;
        }
      // l'audio manca da quando lo si aspetta (revisione: non dall'ultimo tick in cui non lo si aspettava)
      if (!expectAudio || !wasExpecting_) lastAudio_ = now;
      wasExpecting_ = expectAudio;
      qint64 const quiet = now - lastHeard_;
      // revisione: un server che non risponde ai ping (l'audio e' il suo solo traffico) e' fermo solo se non ha
      // risposto nemmeno all'ultima richiesta di audio_start, fatta da almeno 5 s
      bool const audioUnanswered = audioSeen_ && expectAudio && lastAudioRequest_ >= lastHeard_
        && now - lastAudioRequest_ >= kQuietMs;
      if (quiet >= kStaleMs && !staleReported_ && (answersPing_ || audioUnanswered))
        {
          staleReported_ = true;
          return Action::Stale;
        }
      if (probe_)
        {
          probe_ = false;   // la prova non conta come ping del silenzio
          return Action::Ping;
        }
      if (quiet >= kQuietMs && now - lastPing_ >= kQuietMs)
        {
          lastPing_ = now;
          return Action::Ping;
        }
      // revisione: senza pong si chiede l'audio anche nel silenzio (e' l'unica prova che il server e' vivo)
      if (expectAudio && (quiet < kQuietMs || !answersPing_) && now - lastAudio_ >= kAudioMs
          && now - lastAudioRequest_ >= kAudioEveryMs)
        {
          lastAudioRequest_ = now;
          ++audioRequests_;
          return Action::RestartAudio;
        }
      return Action::None;
    }

    qint64 quietMs (qint64 now) const {return now - lastHeard_;}
    qint64 audioQuietMs (qint64 now) const {return now - lastAudio_;}
    bool answersPing () const {return answersPing_;}
    bool audioSeen () const {return audioSeen_;}
    int audioRequests () const {return audioRequests_;}   // richieste di audio_start su questo collegamento

  private:
    qint64 lastHeard_ {0};
    qint64 lastAudio_ {0};
    qint64 lastPing_ {-kAudioEveryMs};
    qint64 lastAudioRequest_ {-kAudioEveryMs};
    bool answersPing_ {false};
    bool audioSeen_ {false};
    bool staleReported_ {false};
    bool wasExpecting_ {false};
    bool probe_ {false};
    int audioRequests_ {0};
    qint64 lastTick_ {-1};
  };

  // IC8TEM-Claude (17/12, voce 485, decisione di IC8TEM via sessione generale: se ExpertSDR smette di rispondere
  // NBMODES «Riconnette da solo», con un avviso nella barra, un tentativo ogni 5 s come col CAT, e non trasmette finche'
  // il collegamento non e' tornato): stato del collegamento TCI visto dalla finestra principale. La radio resta aperta
  // (i tentativi li fa TCITransceiver, voce 36): qui solo da quando e' giu', se va detto e se la TX va fermata.
  class TciLinkStatus
  {
  public:
    static constexpr qint64 kNoteEveryMs = 5000;   // l'avviso nella barra si rinnova a ogni tentativo

    // collegamento perso (stale: server fermo con il collegamento aperto, chiuso da NBMODES): true se e' una novita'
    bool down (qint64 now, bool stale)
    {
      if (down_) return false;
      down_ = true;
      stale_ = stale;
      since_ = now;
      return true;
    }

    // collegamento tornato: true se era giu' (allora si dice dopo quanto)
    bool up (qint64 now)
    {
      if (!down_) return false;
      down_ = false;
      lastDownMs_ = now - since_;
      return true;
    }

    // radio chiusa (guasto, Impostazioni, chiusura): i tentativi del TCI sono finiti, vale il resto della finestra
    void reset () {down_ = false;}

    bool isDown () const {return down_;}
    bool blocksTx () const {return down_;}   // mai TX con il collegamento TCI giu'
    bool stale () const {return stale_;}
    qint64 downMs (qint64 now) const {return down_ ? now - since_ : 0;}
    qint64 lastDownMs () const {return lastDownMs_;}

  private:
    bool down_ {false};
    bool stale_ {false};
    qint64 since_ {0};
    qint64 lastDownMs_ {0};
  };

}

#endif
