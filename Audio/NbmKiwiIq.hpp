// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 44b S7, IC8TEM: «S7: SpyServer e KiwiSDR… questa pure mi interessa», poi «entrambim che
// vanno nelle loro sessioni» e «ora riprendi KiwiSDR»): client KiwiSDR in modo I/Q (ricevitori HF 0-30 MHz in rete,
// anche pubblici). Solo ricezione: la TX resta sempre alla radio dell'operatore (IC8TEM: «spesso parliamo di
// ricevitori. solo adalm, anan, thetis sono sdr anche in trasmissione»). Il modo audio USB sta in Audio/NbmKiwiAudio*.
// IC8TEM-Claude (16/12, voce 44b S7, modo audio): lo stesso client serve anche il motore «kiwisdr-audio»
// (Options::audio): SET mod=usb 100-4900 Hz sulla sintonia della radio, compressione IMA ADPCM, niente ora GPS (il
// ritardo e' solo quello scritto con ritardo=), campioni reali x dati come complessi (2x, 0) centrati sulla portante.
// Protocollo (websocket, come kiwirecorder): ws://host:8073/<numero>/SND (wss:// se il server lo chiede), il client
// manda testi «SET …» (auth, AR OK, mod=iq … freq=, agc, compression, keepalive), il server manda frame binari con 3
// lettere davanti: «MSG chiave=valore …» (configurazione, rifiuti: troppi utenti, password, server giu') e «SND» (flag,
// numero di sequenza, S-meter, 10 byte d'ora GPS e campioni I/Q a 16 bit big-endian a circa 12 kS/s).
// Il ritardo di rete (via Internet 0,5-1,5 s) non si butta: si misura con l'ora GPS dei frame (oppure ritardo= scritto
// a mano) e la sorgente lo toglie dall'ora dei campioni, cosi' il DT resta giusto. Oltre 2 s si avvisa.
// Il client vive nel thread di chi lo crea (quello della sorgente audio, come SpyServer e TCI): niente thread propri.
// Nessuna dipendenza dal Logger: le righe di registro escono da onLog, cosi' il test lo compila da solo.
#ifndef NBM_KIWI_IQ_HPP
#define NBM_KIWI_IQ_HPP

#include "Audio/NbmKiwiAudio.hpp"

#include <QByteArray>
#include <QList>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <complex>
#include <functional>
#include <vector>

class QObject;
class QTimer;
class QWebSocket;

namespace nbm
{
  namespace kiwi
  {
    int constexpr DefaultPort = 8073;
    double constexpr NominalRate = 12000.0;       // il server dice quello vero (sample_rate=12001.135...)
    double constexpr PassHz = 5000.0;             // banda I/Q chiesta: -5000..+5000 Hz attorno a freq
    // IC8TEM-Claude (17/12, voce 460, verifica 451 R1-4): i frame SND veri sono di 0,5-2 KB; uno da 4 MB (server
    // rotto od ostile) faceva crescere iq_ e i buffer dei canali a 150-200 MB, tenuti fino alla chiusura
    int constexpr MaxSndBytes = 64 << 10;
    double constexpr MaxCenterHz = 32.0e6;        // i KiwiSDR ricevono fino a 30 MHz (32 sui modelli larghi)
    qint64 constexpr WarnDelayMs = 2000;          // oltre 2 s l'FT8 non decodifica piu' bene
    qint64 constexpr MaxDelayMs = 10000;          // ritardo= al massimo 10 s
    // IC8TEM-Claude (29/12, voce 830): un KiwiSDR col limite giornaliero mette l'indirizzo nella lista nera (tutto il
    // ricevitore, anche la pagina web) al quinto collegamento rifiutato. Dopo un rifiuto non si riprova da soli; dopo una
    // caduta di rete al massimo quattro volte, contando anche il primo collegamento e la prova dell'altro fra ws e wss
    int constexpr RetryMs = 30000;                // unita' delle attese: 15 s, 30 s, 60 s, 120 s
    int constexpr MaxAttempts = 4;                // sempre meno di 5
    int constexpr StableMs = 60000;               // dati per un minuto: i tentativi si ricontano da zero
    int constexpr KeepaliveMs = 1000;             // come kiwiclient
    int constexpr StallMs = 15000;
    int constexpr LastWordsMs = 100;
    int constexpr ReopenMs = 3000;                // chiuso da noi: il server deve liberare il posto prima che si torni
    int constexpr OpenGraceMs = 1000;             // un'apertura interrotta da noi entro un secondo non e' un tentativo
    int constexpr ConnectTimeoutMs = 10000;

    struct Options
    {
      QString host {"127.0.0.1"};
      quint16 port {DefaultPort};
      QString password;             // pwd= (vuota: server libero)
      bool tls {false};             // wss:// o https:// davanti, o porta 443
      bool schemeGiven {false};     // ws/wss scritto dall'operatore: niente prova dell'altro
      qint64 delayMs {-1};          // ritardo= a mano (-1: dall'ora GPS del server)
      bool agc {true};              // agc=0: guadagno fisso gain=
      int gain {50};                // guadagno manuale (0-120 dB, solo con agc=0)
      int retryMs {RetryMs};        // non letti dal campo: li cambia solo la prova
      int stableMs {StableMs};
      int reopenMs {ReopenMs};
      // IC8TEM-Claude (16/12, voce 44b, modo audio): non letto dal campo, lo mette il motore «kiwisdr-audio».
      // compression: solo in audio (comp=0 nel campo: PCM a 16 bit, quattro volte la banda di rete)
      bool audio {false};
      bool compression {true};
      bool ok {true};
      QString error;
      bool ignoredPath {false};
    };
    // campo «File o DLL»: "host:porta pwd=segreto ritardo=0,8 agc=1" (kiwi://, ws://, wss://, http://, https://
    // ammessi davanti; ritardo in secondi, anche «800ms»)
    Options parseDevice (QString const& text);
    // IC8TEM-Claude (29/12, voce 832): l'indirizzo della pagina web incollato com'e' (http://host:8073/?f=14074usbz10&…) senza
    // la parte della pagina: restano indirizzo, password e ritardo. La frequenza resta quella di NBMODES
    QString withoutPage (QString const& text);
    // "KiwiSDR I/Q host:porta" per tendine, finestre e registro (mai la password)
    // voce 44b: audio=true per il motore audio USB ("KiwiSDR audio host:porta")
    QString sourceLabel (QString const& deviceText, bool audio = false);
    QUrl streamUrl (Options const& o, bool tls, quint32 stamp);
    // SET mod=iq low_cut=-5000 high_cut=5000 freq=14074.000; audio (voce 44b): SET mod=usb low_cut=100 high_cut=4900
    // freq= sulla portante
    QString tuneCommand (double centerHz, bool audio = false);
    // IC8TEM-Claude (16/12, voce 44b, revisione): come kiwiclient, «t=prot» quando c'e' la password (canali protetti),
    // «t=kiwi» senza
    QString authCommand (QString const& password);
    QString agcCommand (Options const& o);

    // corpo di un «MSG» (senza le 3 lettere): coppie chiave=valore separate da spazi (valore vuoto se manca '=')
    QList<QPair<QString, QString>> parseMsg (QByteArray const& body);

    // voce 830. TimeLimit: inattivita'; DailyLimit: ip_limit; Excluded: collegamento aperto e chiuso senza dati, o rifiutato
    // con un altro badp; Closed (voce 832): chiuso o cacciato dal gestore mentre si riceveva; NoNetwork: finiti i tentativi (anche un indirizzo gia' nella lista nera: li' il server non risponde)
    enum class Refusal {None, TooBusy, BadPassword, Down, Redirect, TimeLimit, DailyLimit, Excluded, NoNetwork, Closed};
    Refusal refusalOf (QString const& key, QString const& value);
    QString refusalText (Refusal r, QString const& value);   // tradotto: per l'avviso all'operatore

    // cosa fare quando un collegamento finisce: why = None e' una caduta di rete, tutto il resto lo ha deciso il gestore.
    // attempts: collegamenti gia' provati dall'ultima volta che i dati sono arrivati per un minuto; unitMs = RetryMs
    struct Next
    {
      bool retry {false};
      int waitMs {0};
    };
    Next afterClose (Refusal why, int attempts, int unitMs = RetryMs);

    // i tentativi e la resa valgono per il ricevitore (host:porta), non per il client: la sorgente SDR ne crea uno nuovo a
    // ogni riavvio della scheda, cambio di modo o di finestra. Li azzera solo l'operatore, quando conferma la sorgente
    void operatorRetry ();
    // IC8TEM-Claude (29/12, voce 832, revisione): riaprire NBMODES non e' una conferma. Il limite giornaliero e l'indirizzo
    // escluso si tengono nelle impostazioni per un giorno: "host:porta|motivo|valore|ora"
    qint64 constexpr KeepStoppedMs = 24 * 3600 * 1000;
    QStringList stoppedReceivers ();
    void restoreStopped (QStringList const& stored, qint64 nowMs);
    bool isStopped (QString const& deviceText);

    enum SndFlag : quint8 {FlagIq = 0x08, FlagCompressed = 0x10, FlagLittleEndian = 0x80};
    struct SndFrame
    {
      quint8 flags {0};
      quint32 seq {0};
      quint16 smeter {0};
      bool gps {false};             // ora GPS presente e valida
      quint8 lastGps {0};           // secondi dall'ultima soluzione GPS (255: mai)
      quint32 gpssec {0};
      quint32 gpsnsec {0};
      int pairs {0};
    };
    // corpo di un «SND» (senza le 3 lettere). iq: modo I/Q (10 byte d'ora GPS prima dei campioni). false se il frame
    // e' troppo corto o compresso (in I/Q il KiwiSDR non comprime mai). Voce 44b, audio (iq false): campioni reali in
    // out[].real (), ADPCM decodificato con adpcm (senza adpcm il frame compresso e' scartato); false anche per un frame
    // I/Q arrivato in modo audio (altro formato); false anche oltre MaxSndBytes (voce 460)
    bool parseSnd (QByteArray const& body, bool iq, SndFrame * f, std::vector<std::complex<float>>& out,
                   ImaAdpcm * adpcm = nullptr);

    // ritardo (ms) fra l'arrivo del frame (orologio del PC) e l'ora del campione dopo l'ultimo. L'ora del KiwiSDR e'
    // in secondi della settimana GPS (GPS = UTC + 18 s) o, nei server che la danno cosi', in UTC o in secondi Unix:
    // si prende l'interpretazione che da' un ritardo plausibile (-1..15 s). false se nessuna lo da'
    bool gpsLatencyMs (qint64 arrivalUtcMs, quint32 gpssec, quint32 gpsnsec, int pairs, double rate, qint64 * latencyMs);

    // mediana degli ultimi ritardi misurati (i frame arrivano a gruppi: la mediana non segue i salti)
    class DelayEstimator
    {
    public:
      void reset () {values_.clear (); pos_ = 0;}
      void add (qint64 ms);
      int count () const {return int (values_.size ());}
      qint64 median () const;
      static int constexpr Keep = 64;

    private:
      std::vector<qint64> values_;
      size_t pos_ {0};
    };
  }

  class KiwiIqClient
  {
  public:
    KiwiIqClient () = default;
    ~KiwiIqClient ();
    KiwiIqClient (KiwiIqClient const&) = delete;
    KiwiIqClient& operator = (KiwiIqClient const&) = delete;

    std::function<void (std::complex<float> const *, int)> onSamples;
    std::function<void (double)> onRate;        // campionamento vero (sample_rate=), prima dei campioni
    std::function<void (QString const&, bool warn)> onLog;
    std::function<void (QString const&)> onNotice;   // avviso per l'operatore (tradotto): rifiuti, ritardo alto

    void start (kiwi::Options const& options, double centerHz);
    void stop ();
    // false se la frequenza e' fuori dalla gamma del KiwiSDR (0-30 MHz): connessione chiusa (niente posto occupato su
    // un server pubblico) e nessun tentativo finche' la radio non torna in gamma; center() resta l'ultimo centro valido
    bool setCenterHz (double hz);
    double rate () const {return rate_;}
    double center () const {return center_;}
    bool streaming () const {return streaming_;}
    int connects () const {return connects_;}
    bool tlsInUse () const {return tls_;}
    // ritardo da togliere all'ora d'arrivo (ms, orologio del PC): ritardo= a mano o misurato con l'ora GPS; 0 se non
    // noto. gpsLatencyKnown: misurato (non a mano)
    qint64 latencyMs () const {return opt_.delayMs >= 0 ? opt_.delayMs : latency_;}
    bool gpsLatencyKnown () const {return latencyKnown_;}
    kiwi::Refusal lastRefusal () const {return refusal_;}
    bool gaveUp () const {return gaveUp_;}
    // voce 830: fermo, e l'operatore ha chiesto di riprovare (operatorRetry): il motore va riaperto
    bool mayReopen () const;
    int lostFrames () const {return lost_;}

  private:
    void connectNow ();
    void retryIn (int ms);
    void retryWhenAllowed ();
    void retryOrStop (QString const& line);
    void giveUp (kiwi::Refusal why, QString const& value);
    void forgetGoodAttempt ();
    void failure (QString const& line);
    void closed ();
    void afterLastWords (QString const& reason);
    void onBinary (QByteArray const& m);
    void onMsg (QByteArray const& body);
    void onSnd (QByteArray const& body, qint64 arrivalMs);
    void sendText (QString const& t);
    void sendTune ();
    void tick ();
    void notice (QString const& text) {if (onNotice) onNotice (text);}
    void log (QString const& line, bool warn = false) {if (onLog) onLog (line, warn);}

    kiwi::Options opt_;
    QObject * ctx_ {nullptr};
    QWebSocket * ws_ {nullptr};
    QTimer * retry_ {nullptr};
    QTimer * watch_ {nullptr};
    std::vector<std::complex<float>> iq_;
    kiwi::DelayEstimator delays_;
    kiwi::ImaAdpcm adpcm_;                  // voce 44b, modo audio: stato del decodificatore (per connessione)
    double rate_ {kiwi::NominalRate};
    double center_ {0};
    double sentCenter_ {-1};
    bool tls_ {false};
    bool running_ {false};
    bool counted_ {false};                  // questo collegamento e' nel conto dei tentativi
    bool closedByUs_ {false};               // chiuso perche' la radio e' uscita dalla gamma
    bool closeFrame_ {false};               // il server ha chiuso con ordine (non e' caduta la linea)
    bool attempting_ {false};               // apertura in corso (non ancora connesso)
    bool everConnected_ {false};            // dopo una connessione riuscita ws/wss non si cambia piu'
    bool tlsTried_ {false};                 // in questo giro si e' gia' provato l'altro fra ws e wss
    bool gaveUp_ {false};                   // rifiutato o tentativi finiti: si aspetta l'operatore
    bool connected_ {false};
    bool configured_ {false};               // arrivato sample_rate=: comandi mandati
    bool streaming_ {false};
    bool latencyKnown_ {false};
    bool warnedDelay_ {false};
    bool warnedNoGps_ {false};
    bool warnedRange_ {false};
    bool outOfRange_ {false};               // la radio e' fuori gamma: fermo
    bool hostMissing_ {false};              // nome del server inesistente: niente prova dell'altro fra ws e wss
    bool haveSeq_ {false};
    kiwi::Refusal refusal_ {kiwi::Refusal::None};
    QString limitInfo_;                     // limite di tempo dichiarato dal server (per il messaggio di chiusura)
    quint32 seq_ {0};
    int lost_ {0};
    int framesNoGps_ {0};
    int failures_ {0};
    int connects_ {0};
    qint64 latency_ {0};
    qint64 latencyAt_ {0};
    qint64 lastAttempt_ {0};
    qint64 streamingSince_ {0};
    qint64 connectStarted_ {0};
    qint64 lastData_ {0};
    qint64 lastKeepalive_ {0};
    qint64 connectedAt_ {0};
    qint64 limitMs_ {0};                    // limite di tempo annunciato dal server (0: nessuno noto)
  };
}

#endif
