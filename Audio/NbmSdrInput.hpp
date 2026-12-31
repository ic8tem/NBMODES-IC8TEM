// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (S1-S7): ricezione da un SDR al posto della scheda audio.
// SdrAudioInput e' la sorgente audio della finestra principale: se l'SDR e' spento passa tutto
// alla scheda audio (SoundInput); se e' acceso apre il "motore" I/Q scelto (file WAV I/Q, ExtIO,
// SDRplay, TCI I/Q...), ricava con IqChannel l'audio USB della frequenza della radio e lo scrive
// nel Detector a 48 kHz come farebbe la scheda audio. La trasmissione resta sulla radio.
#ifndef NBM_SDR_INPUT_HPP
#define NBM_SDR_INPUT_HPP

#include "Audio/NbmIqControl.hpp"
#include "Audio/AudioInputSource.hpp"
#include <QHostAddress>
#include <QList>
#include <QMutex>
#include <QPointer>
#include <QVariantMap>
#include <QVector>
#include <QAudioDeviceInfo>
#include <atomic>
#include <complex>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
#include "NbmQo100.hpp"
#include "Audio/NbmIfTap.hpp"

class QTimer;
class SoundInput;
namespace nbm {class IqChannel; class IqDecimator; class IqOut; class LinradStream; class SmartBlanker;}
class QUdpSocket;

namespace nbm
{
  // un motore I/Q: chiama onSamples (anche da un altro thread) con blocchi complessi, ampiezza piena 1.0
  class IqBackend
  {
  public:
    virtual ~IqBackend () = default;
    virtual QString name () const = 0;
    virtual QString label () const {return name ();}                     // IC8TEM-Claude (5/12, S4 etichetta): nome leggibile (dopo open)
    virtual bool open (QVariantMap const& config, QString * error) = 0;   // avvia il flusso
    virtual void close () = 0;                                            // voce 707: non aspetta l'apparecchio (SdrClosings)
    virtual double sampleRate () const = 0;
    virtual double centerHz () const = 0;                                 // centro reale del flusso
    // IC8TEM-Claude (13/12, voce 381, IC8TEM: «come fa ad accorgersi che sta realmente ricevendo la seconda fonte?»): il
    // centro e' quello vero del flusso? Il TCI lo sa solo quando il server manda il dds; prima e' quello della finestra
    virtual bool centerKnown () const {return true;}
    // voce 821: il centro l'ha detto il ricevitore (GetHWLO delle DLL ExtIO), non e' solo quello che gli si e' chiesto
    virtual bool centerRead () const {return true;}
    virtual bool centerIsRadio () const {return false;}                   // voce 821: il centro e' la frequenza della radio
    virtual bool setCenterHz (double) {return false;}                     // se il motore puo' risintonizzare
    // voce 810: il centro muove la radio, da adesso non si chiede piu' (DLL ExtIO)
    virtual void holdCenter () {}
    std::function<void (double)> onCenterAsked;                          // voce 810: centro mandato alla DLL ExtIO
    // voce 833: dove sta la radio adesso (Hz, senza transverter), 0 = non si sa. Per chi aprendosi la porterebbe altrove
    std::function<double ()> radioCentre;
    // IC8TEM-Claude (22/12, voce 557, IK0NHT): motori col centro fisso sulla frequenza della radio (IC-7610: I/Q del
    // Main). Il centro si dice qui, dalla sintonia letta dalla radio; setCenterHz resta false per tutti gli altri scopi
    virtual void setRadioCenterHz (double) {}
    std::function<void (std::complex<float> const *, int)> onSamples;
    // IC8TEM-Claude (29/12, voce 813, IC8TEM: «l'assegnazione della polarizzazione»): con config dualPol un ricevitore a due
    // canali sullo stesso orologio chiama solo questa, coi campioni dei due canali presi negli stessi istanti. channels () = 2
    // da quando e' aperto; un ricevitore che non ne ha due rifiuta di aprirsi, con il motivo
    std::function<void (std::complex<float> const * a, std::complex<float> const * b, int n)> onPair;
    virtual int channels () const {return 1;}
    // voce 813: regolazioni (IqControl). onControls da qualsiasi thread solo dentro WorkerBackend, se no da quello della sorgente.
    // Quelle salvate arrivano in open () con config controls (mappa id -> testo dell'opzione), e le applica il motore
    std::function<void (IqControls const&)> onControls;
    virtual void setControl (QString const& /*id*/, int /*option*/) {}   // non aspetta
    std::function<void (double)> onCenterChanged;                       // il centro cambia da solo (TCI)
    // IC8TEM-Claude (11/12, voce 13): il motore si corregge da solo (TCI). onRateChanged: il server manda a un'altra
    // frequenza di campionamento (chiamata nel thread della sorgente, prima dei campioni nuovi); onHealth: stato del
    // flusso per la finestra (codice nbm::tciiq::Cause, ricevitore estraneo o -1); stopped: tentativi finiti
    std::function<void (double)> onRateChanged;
    std::function<void (int code, int detail)> onHealth;
    virtual bool stopped () const {return false;}
    // IC8TEM-Claude (22/12, voce 565): un motore che puo' metterci secondi ad aprirsi (ExtIO; voce 707: SDRplay e IC-7610) torna
    // subito da open con opening () vero, e com'e' andata lo dice onOpened, nel thread della sorgente: vuoto = aperto, e solo
    // adesso campionamento, centro ed etichetta sono quelli veri; se no il motivo, gia' tradotto, e il motore va chiuso. In quel
    // thread ci sono anche l'audio della radio e la trasmissione: aspettando una DLL si fermavano con lei
    std::function<void (QString const& error)> onOpened;
    virtual bool opening () const {return false;}
    // IC8TEM-Claude (22/12, voce 607): il motore aspetta il suo apparecchio e ci riprova da solo finche' non lo si chiude (IC-7610,
    // radio spenta): non lo si riapre insieme alla scheda, anche se l'I/Q non arriva
    virtual bool keepsTrying () const {return false;}
    virtual void setTransmitting (bool) {}                              // in TX il motore non giudica il flusso
    virtual void showWindow (bool) {}                                   // voce 565: finestra della DLL (ExtIO), mentre va
    // IC8TEM-Claude (16/12, voce 44b S7, KiwiSDR): ritardo (ms) fra l'ora vera dei campioni e il loro arrivo (sorgenti
    // in rete via Internet, 0,5-1,5 s): la sorgente lo toglie dall'ora dei campioni, cosi' il DT resta giusto.
    // onWarning: avviso per l'operatore (gia' tradotto), nella barra di stato senza popup (server pieno, password...)
    virtual qint64 latencyMs () const {return 0;}
    std::function<void (QString const&)> onWarning;
    // IC8TEM-Claude (16/12, voce 44b S7, KiwiSDR audio): il flusso e' l'audio USB gia' demodulato sulla frequenza
    // chiesta (dato come (2x, 0) centrato sulla portante): il centro va sempre sulla sintonia della radio, a ogni
    // spostamento, non solo quando il canale esce dalla banda
    virtual bool tracksDial () const {return false;}
  };

  // nomi dei motori disponibili su questa piattaforma (file sempre; extio solo Windows; ...)
  QStringList iqBackendNames ();
  std::unique_ptr<IqBackend> makeIqBackend (QString const& name);

  class SdrAudioInput           // NBMODES-IC8TEM (voce 68): non final, Icom LAN la estende
    : public AudioInputSource
  {
    Q_OBJECT
  public:
    explicit SdrAudioInput (QObject * parent = nullptr);
    ~SdrAudioInput () override;

    // config: enabled (bool), backend (QString), device (file o DLL), centerHz, rate,
    // loOffsetHz (RF - FI del transverter), gainDb,
    // voce 829: wideDials (canali a banda larga, RF) con il loro oscillatore wideLoHz; senza, loOffsetHz; wideGen (int):
    // numero dell'elenco, torna con wideBand, che esce ogni volta che cambia
    // nbSmart (bool, voce 50: noise blanker «smart» sull'I/Q, spento di serie), nbSmartDb (soglia, 14 dB);
    // senza la chiave nbSmart vale la variabile d'ambiente NBM_SDR_NBSMART (1 = acceso, oppure la soglia in dB);
    // voce 392: ppm (correzione del quarzo dell'SDR), txPause (bool, di serie acceso: niente banda larga ne' secondo
    // canale mentre si trasmette);
    // voce 565, uscita I/Q per MAP65 e QMAP: iqOut (bool), iqOutCenterHz (RF), iqOutHost (indirizzo IP), iqOutPort,
    // iqOutPort2 e iqOutPort3 (altre porte, 0 = nessuna: MAP65, QMAP e MSKMAP aperti insieme), iqOutHold (livello fermo, misure di rumore),
    // iqOutLoHz (oscillatore del transverter dell'uscita; senza, loOffsetHz), iqOutWait (dov'e' la radio non si sa: il
    // ricevitore resta aperto ma non si manda niente);
    // voce 565, DLL ExtIO: extioShowGui (finestra della DLL aperta), extioSetRate (campionamento piu' basso della DLL che basti
    // per rate; se no la DLL tiene il suo), extioOpenMs (30000) ed extioCloseMs (2500), attese massime; voce 707, SDRplay e
    // IC-7610: openMs (30000)
    // voce 813: dualPol (bool, due canali per le due polarizzazioni, solo uscita I/Q), controls (mappa id -> opzione da rimettere),
    // extioSettings (file dove tenere le regolazioni della DLL; vuoto = non si tengono)
    // voce 830: operatorRetry (bool, vale una volta): l'operatore ha confermato la sorgente, un KiwiSDR che ha rifiutato si riprova
    // IC8TEM-Claude (29/12, voce 821, IC8TEM: «dove usi una EXTIO che si collega ad un SDR che viene dichiarato come sintonizzato
    // sulla IF della radio»): iqOutIfHz (0 = l'SDR e' sull'antenna), iqOutIfInverted. Il ricevitore resta sulla IF e l'uscita segue
    // la radio (setDial, setRadioShift); senza una radio, cioe' da nbmodes --iq-source, vale iqOutCenterHz scritto a mano
    // voce 833: radioKnown (bool, la frequenza data con setDial l'ha detta la radio: senza, ic7610auto non apre la DLL ExtIO)
    Q_SLOT void setConfig (QVariantMap config);
    // l'SDR sulla IF serve solo l'uscita I/Q: ricezione principale, secondo canale e banda larga lo sposterebbero sulla banda.
    // Li spegne in una configurazione, che poi e' quella di setConfig; vero = c'era qualcosa da spegnere
    static bool onlyTheIf (QVariantMap& config);
    static bool iqOutOnTheIf (QVariantMap const& c);   // il ricevitore sta fermo sulla IF per MAP65 o QMAP (voci 821 e 829)
    Q_SLOT void setDial (double rfHz);
    Q_SLOT void holdCenter ();                         // voce 810: il centro muove la radio, non chiederlo piu'
    // voce 813: regolazioni del ricevitore aperto; elenco vuoto = non ne ha, o e' chiuso
    Q_SLOT void setControl (QString id, int option);
    Q_SIGNAL void controls (nbm::IqControls list) const;
    Q_SLOT void tellControls ();                       // ripete l'ultimo elenco, per una finestra nata dopo
    Q_SIGNAL void centerAsked (double hz) const;       // voce 810: centro mandato alla DLL ExtIO
    Q_SLOT void setRadioKnown (bool on);               // voce 833: come radioKnown di setConfig, senza riaprire niente
    Q_SLOT void setTransmitting (bool on);             // voce 13: la radio trasmette (solo per i motori che si correggono)
    // voce 565: frequenza vera della radio meno quella mostrata (transverter delle Impostazioni e correzione Doppler).
    // L'I/Q dell'IC-7610 e' centrato sulla frequenza vera: senza questo MAP65 e QMAP mostravano tutto spostato
    // stationHz (voce 821): la parte che e' il transverter delle Impostazioni
    Q_SLOT void setRadioShift (double hz, double stationHz = 0);
    Q_SLOT void startSecondOnly ();                    // popup 7 con audio TCI: solo il secondo canale dall'SDR                 // frequenza della radio (RF)
    bool sdrActive () const {return sdrMain_;}

    Q_SLOT void start (QAudioDeviceInfo const&, int framesPerBuffer,
                       AudioDevice * sink, unsigned downSampleFactor,
                       AudioDevice::Channel = AudioDevice::Mono) override;
    Q_SLOT void suspend () override;
    Q_SLOT void resume () override;
    Q_SLOT void stop () override;
    Q_SLOT void reset (bool reportDroppedFrames) override;

    Q_SIGNAL void sdrStatus (QString text) const;     // riga di stato per la finestra principale
    // secondo canale (doppio ascolto): audio USB a 12 kHz della seconda frequenza (config ch2DialHz)
    Q_SIGNAL void secondChannel (QVector<short> samples12k, qint64 utcMs) const;
    // T2 ascolto a banda larga: altri canali (config wideDials, frequenze RF) a 12 kHz
    Q_SIGNAL void wideChannel (int index, QVector<short> samples12k, qint64 utcMs) const;
    // IC8TEM-Claude (10/12, voce 115): canali a banda larga che l'SDR non riceve (indici) e banda ricevuta in RF;
    // si manda quando cambia, cosi' la finestra lo dice invece di saltarli in silenzio
    Q_SIGNAL void wideBand (QList<int> outOfBand, double loRfHz, double hiRfHz, int gen) const;
    // IC8TEM-Claude (9/12, QO-100): config qo100 (bool), qo100Track (aggancio continuo al beacon), qo100BeaconHz,
    // qo100SearchHz, qo100DriftHz (correzione di partenza), qo100Spectrum (vista larga aperta: manda lo spettro).
    // Ogni ~250 ms: spettro dell'I/Q (dB, bin 0 = freq0Rf in RF con il LO senza correzione) e misura del beacon.
    // Con l'aggancio la deriva misurata si somma al LO dell'LNB (loOffsetHz): l'ascolto resta allineato.
    Q_SIGNAL void qo100Update (QVector<float> spectrumDb, double freq0Rf, double binHz, bool found, double offsetHz,
                               double snrDb, bool locked, bool inBand, double driftApplied) const;
    Q_SLOT void resetQo100Drift ();                     // «Azzera la correzione»
    // IC8TEM-Claude (11/12, voce 13): stato del flusso I/Q (codice nbm::tciiq::Cause: 0 regolare, 1 non collegato,
    // 2 senza I/Q, 3 ricevitore estraneo in detail, 4 tutto a zero, 5 tentativi finiti), solo quando cambia
    Q_SIGNAL void streamHealth (int code, int detail) const;
    // IC8TEM-Claude (13/12, voce 381, IC8TEM: «iw2dni è utente sunsdr, ed usa protocollo tci: … come fa ad accorgersi
    // che sta realmente ricevendo la seconda fonte?»): stato del flusso I/Q ogni 2 s per la riga «SDR» del riquadro
    // Stato (motore, campionamento, centro in RF e se viene dal server, campioni al secondo, stato della correzione,
    // ms dall'apertura, SDR come ricezione principale). label vuota: SDR chiuso, la riga si nasconde
    Q_SIGNAL void sdrStats (QString label, double rateHz, double centerRfHz, bool centerKnown, qint64 iqPerSec,
                            int health, int healthDetail, qint64 upMs, bool main, bool tx) const;
    // voce 381: errore dell'SDR (motore assente, apertura non riuscita). Prima passava da error(), che e' l'errore
    // della scheda audio: «riavvia da sola la scheda audio ogni 5 s» (falso) e la scheda audio vera segnata non valida
    Q_SIGNAL void sdrError (QString message) const;
    // voce 380, punto 3: il thread dei canali secondari e' acceso (per le prove)
    bool sideRunning () const {return side_.joinable ();}
    int wideDecimation () const {return wideDecK_;}   // voce 380, punto 4: passi della decimazione comune (prove)
    // IC8TEM-Claude (16/12, voce 44b S7): avviso del motore per l'operatore (KiwiSDR pieno, password, ritardo alto)
    Q_SIGNAL void sdrWarning (QString text) const;
    // IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): stato dell'uscita I/Q
    // per la finestra MAP65 e QMAP, ogni 2 s e quando cambia. Prima un'uscita fuori banda si vedeva solo nel registro.
    // state: IqOutState; receiver, rateHz e centerRfHz: il ricevitore; outRfHz: centro mandato; noiseDb: rumore del
    // ricevitore nei 96 kHz (dB sul fondo scala, 0 = non misurato); packets: pacchetti al secondo
    enum IqOutState {IqOutOff, IqOutSending, IqOutNoSamples, IqOutRateTooLow, IqOutOutOfBand, IqOutBadAddress};
    Q_SIGNAL void iqOutStatus (int state, QString receiver, double rateHz, double centerRfHz, double outRfHz,
                               double noiseDb, int packets) const;
    // voce 821: con lo stato, che cosa si sa dell'SDR sulla IF (nbm::iftap::Item); vuoto = non e' sulla IF
    Q_SIGNAL void iqOutTap (QList<int> items) const;

  private:
    void startSdr (AudioDevice * sink, bool main);   // main: l'SDR e' la ricezione principale
    void stopSdr ();
    void openFailed (QString const& name, QString const& why);
    bool iqGoesOn () const;                            // voce 565: l'SDR che va da solo sta ricevendo, non si riapre
    void pump ();
    void applyDial ();
    void applyNoiseBlanker ();                         // voce 50: accende/spegne/regola il blanker (con mutex_)
    void logNoiseBlanker (char const * when);
    double lo () const;                                // LO del transverter/LNB + correzione del beacon (QO-100)
    // IC8TEM-Claude (12/12, voce 392, F2 di JTSkimmer): correzione in ppm del quarzo dell'SDR (config ppm). Zero col
    // QO-100 (corregge gia' il beacon), con IC-7610 e TCI (I/Q della radio) e con rtl_tcp se l'indirizzo ha gia' ppm=
    double ppmEff () const;
    bool iqOnlyNeeded () const;                         // voce 394: secondo canale, banda larga o uscita I/Q
    void sendIqOut (std::vector<std::complex<float>> const& iq, std::vector<std::complex<float>> const& iqB, bool mute);
    bool iqOutFits () const;                            // voce 565: i 96 kHz stanno nella banda dell'SDR
    void tuneForIqOut (double ifMain, double if2);      // sposta l'SDR per l'uscita I/Q, se puo' (da applyDial)
    // voce 821, SDR sulla IF
    iftap::Tap wantedTap () const;                      // quello scelto, se questo ricevitore lo permette
    double tapRadioHz () const;                         // frequenza vera al centro della IF; 0 = non si sa
    bool iqOutRuns () const;                            // l'uscita va: in banda, o col silenzio mentre la radio corre (con chanMutex_)
    QList<int> tapItems () const;
    void setIqDests ();                                 // indirizzo e porte di MAP65 e QMAP
    int iqOutState () const;
    void reportIqOut (int state);
    double ifOf (double rfHz) const;                   // FI del canale per una frequenza RF, con LO e ppm
    double startLo () const;                           // voci 806, 829 e 833
    double wideLo () const;                            // voce 829: i canali a banda larga hanno il loro oscillatore
    double wideIfOf (double rfHz) const;
    double wideCenterHz () const;                      // centro vero del ricevitore (FI) per i canali a banda larga
    double iqLo () const;                              // voce 565: lo stesso per l'uscita I/Q, che ha il suo oscillatore
    double iqIfOf (double rfHz) const;
    double iqCenterHz () const;                        // centro vero del ricevitore (FI) per l'uscita I/Q
    void qo100Measure ();                              // spettro e beacon (dal timer, ogni ~250 ms)
    void rebuildForRate ();                            // voce 13: il motore ha cambiato frequenza di campionamento
    void reportStats ();                               // voce 381: sdrStats ogni 2 s (dal timer statsTimer_)
    // IC8TEM-Claude (16/12, voce 380, punto 3): canali secondari in un thread a priorita' normale (vedi startSide)
    void startSide ();
    void stopSide ();
    void sideLoop ();
    void gotSamples (std::complex<float> const * x, std::complex<float> const * y, int n);   // y: secondo canale, o niente
    void pushSide (std::complex<float> const * x, std::complex<float> const * y, int n, qint64 arrivedMs, double fs, bool onlyIqOut);
    QString statusText () const;                       // voce 381: riga «SDR …: kS/s, centro …» del registro

    SoundInput * card_;
    QVariantMap config_;
    std::unique_ptr<IqBackend> backend_;
    QMutex mutex_;                                     // protegge channel_ e pending_
    std::unique_ptr<IqChannel> channel_;
    std::unique_ptr<SmartBlanker> nb_;                 // voce 50: noise blanker sull'I/Q (nullptr = spento)
    std::vector<std::complex<float>> nbOut_;
    std::vector<short> pending_;
    std::unique_ptr<IqChannel> channel2_;
    qint64 ch2WarnedHz_ {-1};   // IC8TEM-Claude (17/12, voce 457, R1-8): avviso del secondo canale gia' dato per questa frequenza
    std::vector<short> pending2_;
    std::vector<std::unique_ptr<IqChannel>> wide_;
    std::vector<std::vector<short>> pendingWide_;
    QVariantList wideDials_;
    QList<int> wideOutSent_ {-1};                      // voce 115: ultimo elenco mandato con wideBand ({-1} = nessuno)
    double wideBandSent_ {0};
    QTimer * timer_;
    QPointer<AudioDevice> sink_;
    int lastFrames_ {0};                               // ultimo start, per riavviare al cambio di configurazione
    QPointer<AudioDevice> lastSink_;
    unsigned lastDownSample_ {4};
    AudioDevice::Channel lastChannel_ {AudioDevice::Mono};
    double dialRf_ {0};
    bool suspended_ {false};
    bool sdrMain_ {false};
    qint64 frames_ {0};
    int overflows_ {0};
    qint64 iqIn_ {0};                                  // voce 13: campioni I/Q arrivati (protetto da mutex_)
    qint64 iqArrivalMs_ {0};                           // voce 380: ora d'arrivo dell'ultimo blocco I/Q canalizzato (protetto da outMutex_)
    // IC8TEM-Claude (16/12, voce 380, punto 3, IC8TEM: «per trattare il discorso di tci a 96khz»): secondo canale,
    // canali larghi e uscita I/Q si canalizzano in un thread loro, a priorita' normale, invece che in quello del motore
    // (col TCI m_audioThread, HighPriority, lo stesso di Modulator e uscita TX). Coda corta: se il PC non sta al passo
    // si scartano i blocchi piu' vecchi (si dice nel registro). Il canale principale resta dov'era (stessi tempi verso il
    // Detector).
    // IC8TEM-Claude (16/12, voce 380, revisione avversaria): il thread secondario non tocca mai mutex_ (quello di
    // onSamples, nel thread ad alta priorita'): i suoi canali stanno sotto chanMutex_, i campioni pronti sotto outMutex_
    // (giri brevi, li prende pump). Ordine dei lucchetti: chanMutex_, mutex_, outMutex_; mutex_ e poi sideMutex_. Il
    // thread secondario prende chanMutex_ un canale alla volta: chi cambia i canali (applyDial, anche ogni 250 ms col
    // QO-100, nel thread dell'audio TX) aspetta al massimo il lavoro di un canale su un blocco, non tutto il blocco.
    QMutex chanMutex_;                                 // protegge channel2_, wide_, iqOut_, wideDec_ (usati dal thread secondario)
    QMutex outMutex_;                                  // protegge pending2_, pendingWide_, pendingIq_, iqArrivalMs_
    double sideCenterHz_ {0};                          // centro con cui sono fatti i canali secondari (con chanMutex_)
    quint64 wideVer_ {0};                              // cambia quando si rifanno i canali larghi o il decimatore (con chanMutex_)
    struct SideBlock
    {
      std::vector<std::complex<float>> iq;
      std::vector<std::complex<float>> iqB;            // voce 813: secondo canale, vuoto se non c'e'
      qint64 ms {0};                                   // arrivo del blocco (voce 380, punto 5)
      double fs {0};
      quint64 gen {0};
      quint64 cgen {0};                                // centro dell'SDR all'arrivo (sideCenterGen_)
      size_t gap {0};                                  // campioni scartati subito prima (coda piena): diventano silenzio
      bool onlyIqOut {false};                          // voce 565: Monitor spento o radio in TX, serve solo all'uscita I/Q
    };
    std::thread side_;
    std::mutex sideMutex_;                             // protegge sideQueue_, sidePool_, sideQueued_, sideStop_
    std::condition_variable sideCv_;
    std::deque<SideBlock> sideQueue_;
    std::vector<std::vector<std::complex<float>>> sidePool_;   // buffer riusati (niente allocazioni a ogni blocco)
    size_t sideQueued_ {0};                            // campioni in coda
    bool sideStop_ {false};
    std::atomic<quint64> sideGen_ {0};                 // cambia con la frequenza di campionamento: i blocchi vecchi si scartano
    std::atomic<quint64> sideCenterGen_ {0};           // cambia col centro: i blocchi vecchi diventano silenzio
    std::atomic<qint64> sideDropped_ {0};              // campioni scartati (coda piena), per il registro
    std::atomic<qint64> sideBusyNs_ {0};               // tempo di canalizzazione dei canali secondari
    std::atomic<qint64> sideAudioNs_ {0};              // durata dell'I/Q canalizzato (per la spia «lenta»)
    qint64 sideLogMs_ {0};                             // ultima riga della spia (thread di pump)
    // IC8TEM-Claude (16/12, voce 380, punto 4): decimazione comune per 2^k prima dei canali larghi (protetta da chanMutex_)
    std::unique_ptr<IqDecimator> wideDec_;
    int wideDecK_ {0};                                 // passi in uso (0 = canali larghi a piena frequenza)
    std::vector<std::complex<float>> wideDecOut_;
    int wideDecSteps (double fs, double center) const; // quanti passi permettono i canali larghi di adesso
    void applyWideDecimation ();                       // da applyDial, con chanMutex_ e mutex_ presi
    qint64 iqLogMs_ {0};
    qint64 iqLoggedMs_ {0};
    qint64 failMs_ {0};                                // voce 13: ultima apertura non riuscita (niente doppio errore)
    quint64 openings_ {0};                             // voce 565: aperture provate
    qint64 iqSeenMs_ {0};                              // voce 565: apertura, o ultimi campioni visti da reportStats
    // voce 381: spia del flusso nel riquadro Stato
    QTimer * statsTimer_ {nullptr};
    qint64 iqTotal_ {0};                               // campioni I/Q dall'apertura (protetto da mutex_)
    qint64 statsIq_ {0};                               // iqTotal_ al giro di prima
    qint64 statsMs_ {0};
    qint64 openMs_ {0};
    int health_ {0};                                   // ultimo onHealth (nbm::tciiq::Cause) e ricevitore estraneo
    int healthDetail_ {-1};
    bool centerLogged_ {false};                        // riga del centro gia' riscritta col centro vero (dds)
    // IC8TEM-Claude (16/12, voce 44b S7): ritardo del motore tolto dall'ora dei campioni (Detector e canali a 12 kHz)
    qint64 latencyApplied_ {0};
    qint64 latencyChangedMs_ {0};
    bool wideBlocked_ {false};                         // voce 44b: KiwiSDR audio, nessun canale a banda larga
    AudioStreamDescriptor descriptor_;                 // descrittore mandato al Detector (senza il ritardo)
    bool tx_ {false};
    // IC8TEM-Claude (12/12, voce 392, F20 di JTSkimmer): pausa dei canali SDR durante la propria TX (config txPause)
    qint64 txEndMs_ {0};                               // fine dell'ultima TX
    bool txMuted_ {false};                             // pausa in corso (solo per il registro)
    double widePpm_ {0};                               // ppm con cui sono stati fatti i canali larghi
    int wideGen_ {0};
    double wideLoSet_ {0};                             // voce 829: e l'oscillatore (config wideLoHz)
    double ppmLogged_ {0};
    // IC8TEM-Claude (12/12, voce 394, F19 di JTSkimmer): uscita I/Q a 96 kHz per QMAP/MAP65 (Linrad UDP)
    std::unique_ptr<IqOut> iqOut_;                     // voce 380: si cambia con chanMutex_ e mutex_ presi
    std::vector<std::complex<float>> pendingIq_;       // protetto da outMutex_
    // voce 813: secondo canale (altra polarizzazione). Nasce, si sposta e lavora sempre insieme al primo: filtri e oscillatori
    // restano in passo, e fra i due canali la fase e' quella delle antenne
    std::unique_ptr<IqOut> iqOutB_;
    IqControls controls_;
    std::vector<std::complex<float>> pendingIqB_;      // lungo quanto pendingIq_ quando c'e' iqOutB_
    QString iqOutKey_;                                 // FI|frequenza di campionamento con cui e' fatto iqOut_
    double iqOutRf_ {0};
    double iqOutWarnAt_ {-1};                          // centro dell'SDR per cui si e' gia' avvisato (fuori banda)
    // IC8TEM-Claude (22/12, voce 565): pacchetti, livello e tempi (thread di pump); un socket per ogni programma
    std::unique_ptr<LinradStream> iqStream_;
    struct IqDest
    {
      QHostAddress host;
      quint16 port;
      QUdpSocket * socket;
    };
    std::vector<IqDest> iqDests_;
    QString iqDestKey_;
    double iqOutTuned_ {0};                            // centro chiesto all'SDR per la sola uscita I/Q
    // voce 833: ic7610auto ha provato tutto e si e' fermato; lo riprova l'operatore (retry di setConfig) o un uso diverso
    bool gaveUp_ {false};
    bool waitsCat_ {false};                            // si era fermato senza la frequenza della radio: quando arriva, una volta
    double radioShift_ {0};                            // radio meno frequenza mostrata (setRadioShift)
    double radioStation_ {0};
    iftap::Tap tap_;                                   // voce 821, in uso adesso (con chanMutex_, lo legge il thread secondario)
    double tapErrHz_ {0};                              // quanto la correzione in ppm sposta la IF (con chanMutex_)
    iftap::Follower follower_;
    QList<int> tapSent_;
    qint64 iqPackets_ {0}, iqStatusMs_ {0};            // pacchetti spediti dall'ultimo iqOutStatus, e quando
    int iqOutSent_ {0};                                // ultimo stato mandato
    // IC8TEM-Claude (9/12, QO-100)
    std::vector<std::complex<float>> qoRing_;          // ultimi campioni I/Q (protetto da mutex_)
    size_t qoPos_ {0};
    size_t qoFill_ {0};
    bool qoOn_ {false};
    double qoDrift_ {0};                               // correzione in uso (Hz, si somma al LO)
    nbm::qo100::DriftFilter qoFilter_;
    qint64 qoLastMs_ {0};
    bool qoWasOn_ {false};
  };
}

#endif
