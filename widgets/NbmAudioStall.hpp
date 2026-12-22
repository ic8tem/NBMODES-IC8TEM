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

    // IC8TEM-Claude (20/12, voce 551, IK0LYL, sul Mac; 22/12, voce 571, IK0NHT, su tutti i sistemi): un solo errore della
    // scheda di ricezione (codec USB sparito o occupato da un altro programma, risveglio del computer) cancellava la scheda
    // scelta in Configuration, eredita' di WSJT-X. Da li' il riavvio ogni 5 s si spegneva da solo e la ricezione restava
    // muta fino alle Impostazioni: il 14/12 IK0NHT ha perso cosi' 140 periodi di fila. Ora la scheda resta scelta e a ogni
    // riapertura si cerca per nome (pickByName), anche quella di trasmissione: dopo uno stop o un cavo staccato e
    // riattaccato ha spesso un altro numero. Con quello vecchio il Mac non la trovava, e Windows puo' aprire al suo posto
    // un'altra scheda. Una scheda che non c'e' non si apre

    // IC8TEM-Claude (22/12, voce 551, seconda revisione): sul Mac QAudioInput::stop (), e start () su uno stream aperto,
    // chiede la fermata al thread di CoreAudio e aspetta la sua prossima chiamata senza limite di tempo (sorgente di Qt
    // 5.15.18, coreaudioinput.mm, audioThreadStop; l'uscita audio aspetta al massimo 500 ms). Una scheda USB sparita, per
    // il cavo o per uno stop del Mac, non chiama piu': la riapertura (ogni 5 s, o al risveglio) avrebbe fermato per sempre
    // il thread dell'audio, con RX e TX mute e NBMODES che non si chiude piu'. Percio' li' prima si guarda se la scheda
    // consegna ancora; se no lo stream si butta via senza stop (), che non aspetta. Su Windows e Linux non serve
    inline constexpr bool stopWaitsForCard ()
    {
#ifdef Q_OS_MACOS
      return true;
#else
      return false;
#endif
    }

    static constexpr int kCardProbeMs = 500;      // la scheda chiama ogni 10-90 ms; stesso limite dell'uscita audio di Qt
    static constexpr int kCardProbeStepMs = 5;

    // IC8TEM-Claude (22/12, voce 551, terza revisione): Qt sul Mac tiene un anello di 4 periodi (85-170 ms;
    // coreaudioinput.mm: dopo open () bufferSize () e' il periodo). Se il thread dell'audio e' in ritardo (Mac carico) si
    // riempie: la scheda chiama lo stesso ma non entra piu' niente, e il conto resta fermo. Lo svuota solo quel thread, cioe'
    // chi sta guardando: una scheda viva passava per sparita
    inline constexpr bool ringIsFull (int bytesReady, int periodBytes)
    {
      return periodBytes > 0 && bytesReady >= 4 * periodBytes;
    }

    // processed: quanto ha consegnato la scheda finora (QAudioInput::processedUSecs); sleep: attesa in ms. Vero appena il
    // conto cambia, falso se resta fermo per kCardProbeMs, o subito se l'anello e' pieno (guardare non serve). Falso non
    // vuol dire per forza sparita: chi chiude lo stream per questo lo riapre appena serve
    template <typename Processed, typename Sleep>
    bool cardAnswers (Processed processed, Sleep sleep, bool ringFull = false)
    {
      if (ringFull) return false;
      auto const before = processed ();
      for (int waited = 0; waited < kCardProbeMs; waited += kCardProbeStepMs)
        {
          sleep (kCardProbeStepMs);
          if (processed () != before) return true;
        }
      return false;
    }

    // errore della scheda di ricezione: che cosa dire e se parte il riavvio ogni 5 s
    enum class Notice
    {
      Quiet,     // tentativo della serie non riuscito, gia' detto
      LogOnly,   // solo il registro
      Banner     // riquadro rosso e serie di riavvii
    };

    // La scheda resta scelta e la serie continua dopo ogni errore: senza questa regola il riquadro tornava ogni 5 s, con
    // quattro righe di registro. A Monitor spento nessuno riavvia la scheda: niente riquadro che lo promette, se manca
    // l'audio lo dice il controllo dei 5 s quando il Monitor si accende. logAttempt = Reconnect::shouldLog del tentativo
    // in corso
    inline Notice noticeForInputError (bool monitoring, bool retrying, int attempts, bool logAttempt)
    {
      if (!monitoring) return Notice::LogOnly;
      if (retrying && attempts > 0) return logAttempt ? Notice::LogOnly : Notice::Quiet;
      return Notice::Banner;
    }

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
    static constexpr int kSoundSpan = 2;
    // revisione: con l'avviso gia' dato serve un suono piu' forte. Una scheda a 16 bit con la radio spenta ha il suo rumore
    // (0,7-0,95 unita' efficaci, 89 dB dichiarati): i blocchi passano da ±1 a ±3 e il riquadro andava e veniva da solo
    static constexpr int kLoudSpan = 6;

    inline bool hasSound (short const * samples, int count, int span = kSoundSpan)
    {
      if (!samples || count <= 0) return false;
      int low = samples[0], high = samples[0];
      for (int i = 1; i < count; ++i)
        {
          low = std::min (low, int (samples[i]));
          high = std::max (high, int (samples[i]));
          if (high - low > span) return true;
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
      // Silent: il silenzio e' diventato un avviso; Back: e' tornato un suono; Stopped: i blocchi non arrivano piu'
      enum class Event {None, Silent, Back, Stopped};

      // un giro del controllo durante l'ascolto. lastSoundMs e lastLoudMs: ultimo blocco con un suono (kSoundSpan) e con
      // un suono piu' forte (kLoudSpan), che conta ad avviso gia' dato; flowing: i blocchi arrivano
      Event check (qint64 now, qint64 lastSoundMs, qint64 lastLoudMs, bool flowing, double trPeriodS)
      {
        qint64 const step = prevMs_ > 0 ? now - prevMs_ : 0;
        prevMs_ = now;
        qint64 const heard = warned_ ? lastLoudMs : lastSoundMs;
        if (heard > soundMs_)
          {
            soundMs_ = heard;
            lastSilentMs_ = silentMs_;
            return over () ? Event::Back : Event::None;
          }
        // audio fermo del tutto: ha il suo avviso, che prende il posto di questo. Se poi i blocchi tornano ancora muti si
        // conta da capo e si avvisa di nuovo (revisione: il conto restava «gia' avvisato» e il riquadro non tornava piu')
        if (!flowing) return over () ? Event::Stopped : Event::None;
        if (step <= 0 || step > kStallMs) return Event::None;   // buco dello standby: non e' tempo ascoltato
        silentMs_ += step;
        if (warned_ || silentMs_ < silentAfterMs (trPeriodS)) return Event::None;
        warned_ = true;
        return Event::Silent;
      }

      // il riquadro degli errori e' uno solo: se un altro errore copre o porta via l'avviso, chi chiama lo rimette finche'
      // dura il silenzio. Chiuso dall'operatore invece non torna, fino al silenzio seguente
      bool wanted () const {return warned_ && !closed_;}
      void closed () {closed_ = warned_;}

      void pause () {prevMs_ = 0;}   // TX

      // Monitor spento o file WAV: si riparte da capo. true = c'era un avviso
      bool reset ()
      {
        bool const was = warned_;
        *this = Silence {};
        return was;
      }

      // la sorgente di adesso (scheda audio, TCI, SDR): il silenzio di quella di prima non vale piu'. true = c'era un avviso
      bool source (QString const& name)
      {
        if (name == source_) return false;
        bool const was = reset ();
        source_ = name;
        return was;
      }

      bool warned () const {return warned_;}
      qint64 silentMs () const {return silentMs_;}           // silenzio contato finora
      qint64 lastSilentMs () const {return lastSilentMs_;}   // quanto e' durato quello finito con l'ultimo suono

    private:
      bool over ()   // fine del silenzio; true = c'era un avviso
      {
        bool const was = warned_;
        silentMs_ = 0;
        warned_ = closed_ = false;
        return was;
      }

      qint64 prevMs_ {0};
      qint64 soundMs_ {0};
      qint64 silentMs_ {0};
      qint64 lastSilentMs_ {0};
      QString source_;
      bool warned_ {false};
      bool closed_ {false};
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

    // IC8TEM-Claude (22/12, voce 593): ogni quanto leggere l'elenco delle schede finche' quella scelta manca. Su Windows una
    // lettura costa 13-20 ms di CPU e, col PC carico, tiene ferma la finestra da 0,1 a 0,5 s (misurato il 22/12); ogni 5 s,
    // con la radio spenta tutto il giorno, si sentirebbe. Sapere quale scheda ha quale numero (cards) costa molto meno e
    // cambia quando una compare: l'elenco si legge per kSettleMs da quando manca o da quando i numeri cambiano (il driver si
    // assesta), poi solo ogni kRelistMs. cards nulla: non si sa (Mac e Linux), si legge sempre
    class MissingCard
    {
    public:
      static constexpr qint64 kSettleMs = 15000;
      static constexpr qint64 kRelistMs = 30000;

      // vero = conviene leggere l'elenco adesso
      bool lookNow (QString const& name, QString const& cards, qint64 now)
      {
        if (!missing_ || cards.isNull () || name != name_) return true;
        if (cards != cards_)
          {
            cards_ = cards;
            changedMs_ = now;
          }
        return now - changedMs_ < kSettleMs || now - listedMs_ >= kRelistMs;
      }

      // esito della lettura fatta adesso; cards: i numeri presi prima di leggere
      void listed (QString const& name, bool present, QString const& cards, qint64 now)
      {
        if (!present && (!missing_ || name != name_))
          {
            cards_ = cards;
            changedMs_ = now;
          }
        name_ = name;
        missing_ = !present;
        listedMs_ = now;
      }

    private:
      QString name_;
      bool missing_ {false};
      QString cards_;
      qint64 changedMs_ {0};
      qint64 listedMs_ {0};
    };
  }
}

#endif
