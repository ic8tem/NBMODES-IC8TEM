// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 13, IC8TEM: «la rete OSSERVA (campioni in arrivo, stato del TCI, errori) e CORREGGE DA
// SOLA; … solo azioni di ricezione (riavvio del flusso SDR, riconnessione TCI, cambio sorgente), mai trasmissione ne'
// impostazioni TX della radio, ogni correzione scritta nel registro verboso»).
//
// Flusso I/Q via TCI (ExpertSDR/SunSDR e compatibili) per l'ascolto a banda larga e il secondo canale, anche con il
// TCI gia' aperto per il controllo della stessa radio. Prima (S2) la connessione I/Q mandava sempre «iq_start:0»
// (ricevitore 0 anche con «#2» nel controllo) e, se cadeva, scriveva solo una riga nel registro: il flusso non
// ripartiva piu'. Qui:
//  - TciIqClient: seconda connessione WebSocket, separata da quella del controllo (Transceiver/TCITransceiver.cpp);
//    manda SOLO comandi «iq_samplerate», «iq_start», «iq_stop» (sendIq rifiuta il resto: niente PTT, TX, potenza,
//    frequenza della radio); riparte da sola e rimanda iq_start a ogni riconnessione;
//  - Observer: la «rete» che osserva (campioni in arrivo, connessione, ricevitore giusto, campioni tutti a zero) e
//    sceglie la correzione con un limite di tentativi. Pura (orologio passato da fuori), provata in
//    tests/unit/common/test_nbm_tci_iq.cpp. E' una tabella di regole, non un modello addestrato: costa nulla sui PC
//    vecchi e si comporta sempre allo stesso modo (il registro dice causa e azione).
// Nessuna dipendenza dal Logger: le righe escono da onLog, cosi' la prova compila questi file da soli.
#ifndef NBM_TCI_IQ_HPP
#define NBM_TCI_IQ_HPP

#include <QByteArray>
#include <QString>
#include <QtGlobal>
#include <complex>
#include <functional>
#include <memory>
#include <vector>

class QObject;
class QTimer;
class QWebSocket;

namespace nbm
{
  namespace tciiq
  {
    // «host:porta#N» (N = 1, 2... come nel controllo TCI) -> indirizzo ws:// e ricevitore N-1 (-1 se non c'e' #N)
    struct Address
    {
      QString url;                 // ws://host:porta (porta 40001 se manca)
      QString hostPort;            // host:porta, per confrontare due indirizzi
      int receiver {-1};
      bool ok {false};
    };
    Address parseAddress (QString const& text);

    // Quale indirizzo e quale ricevitore usare per l'I/Q.
    // device = campo «File o DLL» della sorgente SDR TCI; control = indirizzo del controllo TCI (vuoto se la radio non
    // e' TCI); controlRx = ricevitore del controllo (0 per TCI-client1, 1 per TCI-client2, o il #N del suo indirizzo).
    //  - device vuoto: lo stesso server e lo stesso ricevitore del controllo (stesso canale);
    //  - device sullo stesso host:porta del controllo e senza #N: il ricevitore del controllo;
    //  - #N scritto nel device vince sempre.
    // alt = sorgente di riserva per il «cambio sorgente» (il controllo, se diverso dal primo), altrimenti non ok.
    struct Choice
    {
      Address main;
      Address alt;
      QString why;                 // per il registro
    };
    Choice choose (QString const& device, QString const& control, int controlRx);

    // solo comandi di ricezione dell'I/Q: «iq_samplerate:…;», «iq_start:N;», «iq_stop:N;»
    bool isReceiveOnlyCommand (QString const& cmd);

    // Con l'audio di ricezione dal TCI la sorgente audio dell'SDR non parte mai (niente start): l'I/Q per il secondo
    // canale o per la banda larga va avviato a parte (SdrAudioInput::startSecondOnly). Prima si guardava solo il
    // secondo canale e con la sola banda larga il flusso non partiva (difetto trovato il 5/12, voce 13).
    inline bool startIqBeside (bool tciAudio, bool ch2Enabled, bool wideOn)
    {
      return tciAudio && (ch2Enabled || wideOn);
    }

    // IC8TEM-Claude (13/12, voce 380, IC8TEM: «per trattare il discorso di tci a 96khz»): il TCI I/Q conosce solo
    // 48000, 96000, 192000 e 384000 S/s; la tendina della sorgente SDR offre anche 768000 e 2000000 (per gli altri SDR).
    // Prima l'arrotondamento era muto (768k -> 384k senza dirlo): ora la frequenza vera si dice nel registro e nella finestra.
    inline int roundRate (int wanted)
    {
      return wanted <= 48000 ? 48000 : wanted <= 96000 ? 96000 : wanted <= 192000 ? 192000 : 384000;
    }

    // Un pacchetto binario TCI: se e' I/Q del ricevitore voluto, i campioni (ampiezza piena 1.0) vanno in out.
    struct Frame
    {
      bool iq {false};             // e' un pacchetto I/Q
      int receiver {-1};
      quint32 sampleRate {0};      // dall'intestazione (0 se il server non lo scrive)
      int pairs {0};               // coppie I/Q messe in out (0 se di un altro ricevitore)
      bool allZero {true};         // tutti i campioni a zero (ricevitore spento, SDR fermo)
    };
    Frame decodeFrame (QByteArray const& data, int receiver, std::vector<std::complex<float>>& out);
    // pacchetto I/Q di prova (float32, come lo manda ExpertSDR), per il finto server delle prove
    QByteArray makeFrame (int receiver, quint32 sampleRate, std::complex<float> const * iq, int pairs);

    enum class Action {None, RestartStream, Reconnect, SwitchSource, GiveUp};
    // stato per la finestra (onHealth): i numeri restano fissi, la finestra ne fa il testo tradotto
    enum class Cause {Ok = 0, NotConnected = 1, NoIq = 2, OtherReceiver = 3, Silent = 4, GaveUp = 5};
    char const * actionName (Action a);
    char const * causeName (Cause c);

    struct Limits
    {
      int tickMs {1000};           // ogni quanto si guarda
      int stallMs {5000};          // senza I/Q per tanto: si rimanda iq_start, poi si riconnette
      int retryMinMs {2000};       // prima riconnessione
      int retryMaxMs {30000};      // attesa massima fra due tentativi
      int maxReconnects {8};       // tentativi di fila senza I/Q, poi cambio sorgente o resa
      int silentMs {10000};        // I/Q tutto a zero per tanto: un riavvio del flusso (una volta)
      int slowMs {60000};          // server vivo ma senza I/Q dopo i tentativi: iq_start ogni tanto, senza riconnettersi
    };

    // La «rete» che osserva e corregge. Orologio in ms passato da fuori (prove con orologio finto).
    class Observer
    {
    public:
      explicit Observer (Limits const& l = {}) : l_ {l} {}
      void start (qint64 now, bool hasAlternate);
      void connected (qint64 now);
      void disconnected (qint64 now);
      void samples (qint64 now, bool allZero);
      void otherReceiver (qint64 now, int rx);
      // in trasmissione l'I/Q del ricevitore puo' fermarsi o andare a zero (SunSDR): non e' un guasto, niente
      // correzioni; alla fine della TX si riparte a contare da capo
      void setTransmitting (bool on, qint64 now);
      Action decide (qint64 now);   // l'azione da fare adesso (gia' contata)
      Cause cause (qint64 now) const;
      bool isConnected () const {return connected_;}
      bool gaveUp () const {return gaveUp_;}
      bool switched () const {return switched_;}
      bool slow () const {return slow_;}                    // server vivo ma senza I/Q: solo iq_start ogni slowMs
      bool transmitting () const {return tx_;}
      int reconnects () const {return reconnects_;}         // tentativi di fila senza I/Q
      int corrections () const {return corrections_;}       // azioni fatte in tutto
      int lastOtherRx () const {return otherRx_;}
      bool dataSinceConnect () const {return connected_ && lastSample_ > 0 && lastSample_ >= connectedAt_;}
      qint64 retryDelay () const;                           // attesa prima del prossimo tentativo
      Limits const& limits () const {return l_;}

    private:
      Action count (Action a, qint64 now);
      Limits l_;
      bool hasAlt_ {false};
      bool connected_ {false};
      bool gaveUp_ {false};
      bool switched_ {false};
      bool slow_ {false};
      bool tx_ {false};
      bool everData_ {false};
      qint64 connectedAt_ {0};
      qint64 lastSample_ {0};
      qint64 lastAction_ {0};
      qint64 zeroSince_ {-1};      // -1: l'ultimo blocco aveva segnale
      bool silentRestarted_ {false};
      int restarts_ {0};           // riavvii del flusso in questo vuoto
      int reconnects_ {0};
      int corrections_ {0};
      int otherRx_ {-1};
      qint64 otherAt_ {0};
    };
  }

  // Connessione I/Q TCI: vive nel thread di chi la crea (quello della sorgente audio), niente thread propri.
  class TciIqClient
  {
  public:
    struct Options
    {
      tciiq::Address main;
      tciiq::Address alt;          // per il cambio sorgente (ok = false se non c'e')
      int rate {192000};
      tciiq::Limits limits;
    };

    TciIqClient () = default;
    ~TciIqClient ();
    TciIqClient (TciIqClient const&) = delete;
    TciIqClient& operator = (TciIqClient const&) = delete;

    std::function<void (std::complex<float> const *, int)> onSamples;
    std::function<void (double)> onCenter;      // il server annuncia il centro (dds) del ricevitore
    std::function<void (double)> onRate;        // il server manda a un'altra frequenza di campionamento
    std::function<void (QString const&, bool warn)> onLog;
    std::function<void (tciiq::Cause, int otherRx)> onHealth;   // solo quando lo stato cambia

    void start (Options const& o);
    void stop ();
    void tick ();                               // dal timer; pubblico per le prove
    void setTransmitting (bool on);             // la radio trasmette: la «rete» si ferma (vedi Observer)
    double rate () const {return rate_;}
    double center () const {return center_;}
    int receiver () const {return cur_.receiver < 0 ? 0 : cur_.receiver;}
    QString url () const {return cur_.url;}
    tciiq::Observer const& observer () const {return obs_;}
    int connects () const {return connects_;}

  private:
    void openSocket ();
    void dropSocket ();
    void sendStart ();
    bool sendIq (QString const& cmd);
    void onText (QString const& text);
    void onBinary (QByteArray const& data);
    void log (QString const& line, bool warn = false) {if (onLog) onLog (line, warn);}
    void health (qint64 now);
    static constexpr qint64 RefuseMs = 2000;    // voce 380: pacchetti a un'altra frequenza oltre questo = rifiutata

    Options opt_;
    tciiq::Address cur_;
    tciiq::Observer obs_;
    QWebSocket * ws_ {nullptr};
    QObject * ctx_ {nullptr};                   // contesto dei collegamenti al socket: cancellato, li stacca tutti
    QTimer * timer_ {nullptr};
    double rate_ {192000};                      // frequenza in uso (quella dei pacchetti, decide onRate)
    // voce 380 (revisione): frequenza da chiedere con iq_samplerate. Quella scelta a ogni connessione nuova; quella del
    // server solo se sulla stessa connessione continua a mandarne un'altra oltre RefuseMs dopo la richiesta
    int askRate_ {192000};
    qint64 askedMs_ {0};                        // ultima iq_samplerate mandata su questa connessione (0 = nessuna)
    double center_ {0};
    bool running_ {false};
    bool startSent_ {false};
    int connects_ {0};
    qint64 connectedMs_ {0};
    bool txWanted_ {false};
    int lastCause_ {-1};                        // -1: niente ancora detto alla finestra (si dice sempre il primo stato)
    int lastOtherRx_ {-1};
    QString lastError_;                         // ultimo errore del socket, per la riga del tentativo
    qint64 lastOtherLog_ {0};
    std::vector<std::complex<float>> buf_;
  };
}

#endif
