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

}

#endif
