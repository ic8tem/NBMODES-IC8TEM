// NBMODES-IC8TEM - audio di ricezione fermo (GPLv3)
// IC8TEM-Claude (18/12, voce 495, IC8TEM: «Avviso dopo 5 s e riprova»): cavo USB staccato o driver bloccato, dalla
// sorgente di ricezione non arrivano piu' campioni. Prima (voce 31) il riquadro rosso compariva dopo 10 s e la TX
// restava com'era: con «Abilita TX» acceso il periodo dopo partiva una trasmissione alla cieca. Ora dopo 5 s riquadro,
// TX fermata ed «Abilita TX» spento (resta spento finche' l'operatore non lo riaccende); la scheda audio si riapre da
// sola ogni 5 s cercandola per nome (nbm::Reconnect della voce 31). Il TCI ha gia' i suoi tentativi (voce 485) e l'SDR
// non si riapre (chiuderebbe anche l'I/Q del doppio ascolto): per loro riquadro e TX ferma soltanto.
// Funzioni pure, senza widget: le prova test_nbm_audio_stall.
#ifndef NBM_AUDIO_STALL_HPP
#define NBM_AUDIO_STALL_HPP

#include <algorithm>

#include <QtGlobal>
#include <QString>
#include <QStringList>

namespace nbm
{
  namespace audiostall
  {
    static constexpr qint64 kStallMs = 5000;   // IC8TEM: «Avviso dopo 5 s»

    struct Decision
    {
      bool stalled {false};            // nessun campione da piu' di kStallMs
      bool warnNow {false};            // primo giro fermo: riquadro e riga nel registro (una volta sola)
      bool restartSoundcard {false};   // solo la scheda audio si riapre da sola (TCI e SDR hanno le loro regole)
    };

    // now: adesso; lastAudioMs: ultimo blocco audio arrivato, gia' portato almeno all'inizio dell'ascolto (l'orologio
    // riparte da Monitor acceso e dalla fine della TX: chi chiama non giudica durante la TX); soundcard: la sorgente
    // e' la scheda audio; warned: il riquadro e' gia' stato mostrato per questo buco. Al
    // primo giro fermo chi chiama ferma anche la TX (MainWindow::nbmAudioStalled)
    inline Decision decide (qint64 now, qint64 lastAudioMs, bool soundcard, bool warned)
    {
      Decision d;
      d.stalled = now - lastAudioMs > kStallMs;
      if (!d.stalled) return d;
      d.warnNow = !warned;
      d.restartSoundcard = soundcard;
      return d;
    }

    // revisione: piu' di kStallMs fra due controlli (PC in standby, finestra ferma): il buco non e' audio perso,
    // l'orologio dell'audio riparte da adesso. prevCheckMs: ora del controllo precedente (0 = nessuno)
    inline bool checkGap (qint64 now, qint64 prevCheckMs)
    {
      return prevCheckMs > 0 && now - prevCheckMs > kStallMs;
    }

    // IC8TEM-Claude (22/12, voce 574, dal registro di IK0NHT): i blocchi arrivano ma dentro non c'e' niente (radio spenta,
    // canale virtuale vuoto, ingresso muto, Vol RX al minimo). Per decide () l'audio «arriva»: il 14/12 circa 110 periodi
    // vuoti senza nessun avviso. Un blocco e' muto se tutti i suoi campioni stanno entro 2 unita' su 32767 (zeri, un valore
    // fisso, o il ±1 dell'arrotondamento: nel registro «picco 0»)
    inline bool hasSound (short const * samples, int count)
    {
      if (!samples || count <= 0) return false;
      int low = samples[0], high = samples[0];
      for (int i = 1; i < count; ++i)
        {
          low = std::min (low, int (samples[i]));
          high = std::max (high, int (samples[i]));
          if (high - low > 2) return true;
        }
      return false;
    }

    // Si avvisa dopo un periodo intero di silenzio, mai prima di 20 s: con due programmi sulla stessa radio la TX
    // dell'altro puo' ammutolire un periodo. Conta solo il tempo di ascolto: la TX ferma il conto senza azzerarlo
    // (chiamando CQ in FT8 si ascolta 15 s alla volta e l'avviso non arriverebbe mai), un suono lo azzera
    static constexpr qint64 kSilentMinMs = 20000;

    inline qint64 silentAfterMs (double trPeriodS)
    {
      return std::max (kSilentMinMs, qint64 (trPeriodS * 1000.) + 5000);
    }

    class Silence
    {
    public:
      enum class Event {None, Silent, Back};

      // un giro del controllo durante l'ascolto. lastSoundMs: ultimo blocco con un suono; flowing: i blocchi arrivano
      Event check (qint64 now, qint64 lastSoundMs, bool flowing, double trPeriodS)
      {
        qint64 const step = prevMs_ > 0 ? now - prevMs_ : 0;
        prevMs_ = now;
        if (lastSoundMs > soundMs_)
          {
            soundMs_ = lastSoundMs;
            lastSilentMs_ = silentMs_;
            silentMs_ = 0;
            bool const back = warned_;
            warned_ = false;
            return back ? Event::Back : Event::None;
          }
        // audio fermo del tutto (ha il suo avviso) o buco dello standby: non e' tempo ascoltato
        if (!flowing || step <= 0 || step > kStallMs) return Event::None;
        silentMs_ += step;
        if (warned_ || silentMs_ < silentAfterMs (trPeriodS)) return Event::None;
        warned_ = true;
        return Event::Silent;
      }

      void pause () {prevMs_ = 0;}   // TX

      // Monitor spento o file WAV: si riparte da capo. true = l'avviso era a video
      bool reset ()
      {
        bool const was = warned_;
        *this = Silence {};
        return was;
      }

      bool warned () const {return warned_;}
      qint64 silentMs () const {return silentMs_;}           // silenzio contato finora
      qint64 lastSilentMs () const {return lastSilentMs_;}   // quanto e' durato quello finito con l'ultimo suono

    private:
      qint64 prevMs_ {0};
      qint64 soundMs_ {0};
      qint64 silentMs_ {0};
      qint64 lastSilentMs_ {0};
      bool warned_ {false};
    };

    // la scheda da riaprire, cercata per nome: dopo un cavo USB staccato e riattaccato Windows le da' spesso un altro
    // numero, e la scheda salvata (col numero vecchio) non si apre piu' o apre un'altra scheda. exact: posizione della
    // scheda salvata nell'elenco attuale se c'e' ancora identica (-1 se no). Restituisce la posizione da usare, -1 se
    // la scheda non c'e' (staccata: si riprova fra 5 s con quella salvata).
    inline int pickByName (QStringList const& names, QString const& wanted, int exact)
    {
      if (exact >= 0 && exact < names.size () && names.at (exact) == wanted) return exact;
      if (wanted.isEmpty ()) return -1;
      int const at = names.indexOf (wanted);
      if (at >= 0) return at;
      // senza distinzione di maiuscole (alcuni driver cambiano la grafia dopo il riavvio)
      for (int i = 0; i < names.size (); ++i)
        if (names.at (i).compare (wanted, Qt::CaseInsensitive) == 0) return i;
      return -1;
    }
  }
}

#endif
