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

#include <QtGlobal>
#include <QString>
#include <QStringList>

namespace nbm
{
  namespace audiostall
  {
    static constexpr qint64 kStallMs = 5000;   // IC8TEM: «Avviso dopo 5 s»

    // IC8TEM-Claude (20/12, voce 551, IK0LYL: dopo uno stop del Mac errore sulla porta USB): un solo errore della
    // scheda di ricezione (IOError/OpenError/FatalError di CoreAudio, al risveglio o con un codec USB che sparisce)
    // azzerava il dispositivo scelto in Configuration (invalidate_audio_input_device): da li' il riavvio ogni 5 s si
    // spegneva da solo (soundcard = false), anche la riapertura dopo lo stop saltava la scheda, e la ricezione restava
    // muta fino alle Impostazioni. Sul Mac il dispositivo resta: la riapertura lo ritrova per nome (pickByName) anche
    // se macOS gli ha dato un altro identificativo. Su Windows e Linux come prima (eredita' di WSJT-X).
    inline constexpr bool invalidateInputOnError ()
    {
#ifdef Q_OS_MACOS
      return false;
#else
      return true;
#endif
    }

    // IC8TEM-Claude (22/12, voce 551, seconda revisione): dove la scheda resta scelta dopo un errore (Mac) la si cerca
    // sempre per nome, anche quella di trasmissione: dopo uno stop o un cavo staccato e riattaccato macOS le da' un altro
    // identificativo, e con quello vecchio ogni TX falliva fino alle Impostazioni. Una scheda che non c'e' non si apre
    inline constexpr bool cardsByName () {return !invalidateInputOnError ();}

    // errore della scheda di ricezione: che cosa dire e se parte il riavvio ogni 5 s
    enum class Notice
    {
      Quiet,     // tentativo della serie non riuscito, gia' detto
      LogOnly,   // solo il registro
      Banner     // riquadro rosso e serie di riavvii
    };

    // Usata dove la scheda resta scelta (cardsByName): li' la serie continua dopo ogni errore, e il riquadro tornava
    // ogni 5 s con quattro righe di registro. A Monitor spento nessuno riavvia la scheda: niente riquadro che lo
    // promette, se manca l'audio lo dice il controllo dei 5 s quando il Monitor si accende. logAttempt =
    // Reconnect::shouldLog del tentativo in corso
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
