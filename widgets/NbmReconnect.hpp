#ifndef NBM_RECONNECT_HPP
#define NBM_RECONNECT_HPP

// IC8TEM-Claude (9/12, voce 31 «V5 riconnessione ogni 5 s»): logica pura (tempi, tentativi, stato) della
// riconnessione automatica del CAT e della scheda audio. Nessun timer e nessuna finestra: chi la usa passa
// l'ora (ms) e decide cosa riaprire; cosi' si prova con QtTest senza radio e senza scheda audio.
//
//   failed (now)          -> guasto visto: se non stava gia' riprovando parte la serie di tentativi
//   due (now, paused)     -> e' ora di un tentativo? (mai in pausa, per esempio durante la trasmissione)
//   attempt (now)         -> tentativo fatto: il prossimo fra kIntervalMs
//   restored (now)        -> collegamento tornato: true se stava riprovando (per scriverlo nel registro)

#include <QtGlobal>

namespace nbm
{
  class Reconnect
  {
  public:
    static constexpr qint64 kIntervalMs = 5000;   // un tentativo ogni 5 s
    // IC8TEM-Claude (12/12, log di IZ7NLJ): CAT perso per 33 minuti (18:59 -> 20:04, 369 tentativi ogni 5 s, FT-991
    // che non rispondeva): con setSlowAfter (per il CAT 60 s) dopo il primo minuto un tentativo ogni 30 s
    static constexpr qint64 kSlowIntervalMs = 30000;
    void setSlowAfter (qint64 ms) {slowAfterMs_ = qMax<qint64> (0, ms);}

    // guasto visto all'ora now; il primo tentativo dopo firstDelayMs (0 = subito). Se la serie e'
    // gia' in corso non cambia nulla: i guasti dei tentativi falliti non rimandano il prossimo.
    void failed (qint64 now, qint64 firstDelayMs = 0)
    {
      if (retrying_) return;
      retrying_ = true;
      attempts_ = 0;
      downSince_ = now;
      next_ = now + qMax<qint64> (0, firstDelayMs);
    }

    bool due (qint64 now, bool paused = false) const
    {
      return retrying_ && !paused && now >= next_;
    }

    // registra un tentativo all'ora now e restituisce il suo numero (1, 2, ...)
    int attempt (qint64 now)
    {
      if (!retrying_) return 0;
      next_ = now + (slowAfterMs_ > 0 && now - downSince_ >= slowAfterMs_ ? kSlowIntervalMs : kIntervalMs);
      prevAttempt_ = attempts_ > 0 ? lastAttempt_ : downSince_ - 60000;
      lastAttempt_ = now;
      return ++attempts_;
    }

    // collegamento tornato: true se stava riprovando (una sola volta)
    bool restored (qint64 now)
    {
      if (!retrying_) return false;
      lastDownMs_ = now - downSince_;
      retrying_ = false;
      return true;
    }

    // l'operatore ha rinunciato o ha cambiato le impostazioni: si ferma senza dire che e' tornato
    void reset () {retrying_ = false; attempts_ = 0;}

    bool retrying () const {return retrying_;}
    int attempts () const {return attempts_;}
    qint64 downMs (qint64 now) const {return retrying_ ? now - downSince_ : 0;}
    qint64 lastDownMs () const {return lastDownMs_;}   // durata dell'ultima interruzione (dopo restored)

    // il dato (per esempio un blocco audio) arrivato all'ora dataMs viene da dopo un tentativo di questa serie?
    bool dataAfterAttempt (qint64 dataMs) const {return retrying_ && attempts_ > 0 && dataMs > lastAttempt_;}

    // IC8TEM-Claude (22/12, voce 592): Impostazioni aperte mentre si riprovava, Test CAT riuscito (la serie finisce) e poi
    // Annulla, che chiude la radio di prova: nessuno la riapriva piu'. Lo stesso se la radio era aperta ed e' caduta a
    // Impostazioni aperte (li' il guasto non fa partire la serie). Vero = tocca a chi chiama riaprirla
    static bool reopenAfterCancel (bool wasOnline, bool wasRetrying, bool retrying, bool online)
    {
      return (wasOnline || wasRetrying) && !retrying && !online;
    }

    // secondi (arrotondati per eccesso) al prossimo tentativo; 0 se e' gia' ora o se non riprova
    int secondsToNext (qint64 now) const
    {
      if (!retrying_ || now >= next_) return 0;
      return static_cast<int> ((next_ - now + 999) / 1000);
    }

    // nel registro: i primi 5 tentativi, poi uno al minuto (ogni 12 tentativi da 5 s)
    static bool shouldLog (int attempt)
    {
      return attempt >= 1 && (attempt <= 5 || attempt % 12 == 0);
    }

    // IC8TEM-Claude (12/12, revisione delle unioni 1.10.0, punto 3): come shouldLog, ma a tempo: i primi 5 tentativi,
    // poi il primo di ogni minuto dall'inizio dell'interruzione. Con setSlowAfter (CAT, ogni 30 s dopo il primo minuto)
    // shouldLog, legata al numero del tentativo, scriveva una riga ogni 12 x 30 s = 6 minuti. attempt = numero
    // dell'ultimo tentativo (per un numero diverso vale shouldLog)
    bool logThis (int attempt) const
    {
      if (attempt != attempts_ || attempt < 1) return shouldLog (attempt);
      if (attempt <= 5) return true;
      return (lastAttempt_ - downSince_) / 60000 != (prevAttempt_ - downSince_) / 60000;
    }

  private:
    bool retrying_ {false};
    int attempts_ {0};
    qint64 next_ {0};
    qint64 lastAttempt_ {0};
    qint64 prevAttempt_ {0};   // il tentativo prima dell'ultimo (logThis)
    qint64 downSince_ {0};
    qint64 lastDownMs_ {0};
    qint64 slowAfterMs_ {0};   // 0 = sempre ogni 5 s (scheda audio)
  };
}

#endif
