// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (S1-S7): ricezione da un SDR al posto della scheda audio.
// SdrAudioInput e' la sorgente audio della finestra principale: se l'SDR e' spento passa tutto
// alla scheda audio (SoundInput); se e' acceso apre il "motore" I/Q scelto (file WAV I/Q, ExtIO,
// SDRplay, TCI I/Q...), ricava con IqChannel l'audio USB della frequenza della radio e lo scrive
// nel Detector a 48 kHz come farebbe la scheda audio. La trasmissione resta sulla radio.
#ifndef NBM_SDR_INPUT_HPP
#define NBM_SDR_INPUT_HPP

#include "Audio/AudioInputSource.hpp"
#include <QList>
#include <QMutex>
#include <QPointer>
#include <QVariantMap>
#include <QVector>
#include <QAudioDeviceInfo>
#include <complex>
#include <functional>
#include <memory>
#include <vector>
#include "NbmQo100.hpp"

class QTimer;
class SoundInput;
namespace nbm {class IqChannel; class IqOut; class SmartBlanker;}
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
    virtual void close () = 0;
    virtual double sampleRate () const = 0;
    virtual double centerHz () const = 0;                                 // centro reale del flusso
    virtual bool setCenterHz (double) {return false;}                     // se il motore puo' risintonizzare
    std::function<void (std::complex<float> const *, int)> onSamples;
    std::function<void (double)> onCenterChanged;                       // il centro cambia da solo (TCI)
    // IC8TEM-Claude (11/12, voce 13): il motore si corregge da solo (TCI). onRateChanged: il server manda a un'altra
    // frequenza di campionamento (chiamata nel thread della sorgente, prima dei campioni nuovi); onHealth: stato del
    // flusso per la finestra (codice nbm::tciiq::Cause, ricevitore estraneo o -1); stopped: tentativi finiti
    std::function<void (double)> onRateChanged;
    std::function<void (int code, int detail)> onHealth;
    virtual bool stopped () const {return false;}
    virtual void setTransmitting (bool) {}                              // in TX il motore non giudica il flusso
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
    // nbSmart (bool, voce 50: noise blanker «smart» sull'I/Q, spento di serie), nbSmartDb (soglia, 14 dB);
    // senza la chiave nbSmart vale la variabile d'ambiente NBM_SDR_NBSMART (1 = acceso, oppure la soglia in dB);
    // voce 392: ppm (correzione del quarzo dell'SDR), txPause (bool, di serie acceso: niente banda larga ne' secondo
    // canale mentre si trasmette)
    Q_SLOT void setConfig (QVariantMap config);
    Q_SLOT void setDial (double rfHz);
    Q_SLOT void setTransmitting (bool on);             // voce 13: la radio trasmette (solo per i motori che si correggono)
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
    Q_SIGNAL void wideBand (QList<int> outOfBand, double loRfHz, double hiRfHz) const;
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
    // IC8TEM-Claude (16/12, voce 44b S7): avviso del motore per l'operatore (KiwiSDR pieno, password, ritardo alto)
    Q_SIGNAL void sdrWarning (QString text) const;

  private:
    void startSdr (AudioDevice * sink, bool main);   // main: l'SDR e' la ricezione principale
    void stopSdr ();
    void pump ();
    void applyDial ();
    void applyNoiseBlanker ();                         // voce 50: accende/spegne/regola il blanker (con mutex_)
    void logNoiseBlanker (char const * when);
    double lo () const;                                // LO del transverter/LNB + correzione del beacon (QO-100)
    // IC8TEM-Claude (12/12, voce 392, F2 di JTSkimmer): correzione in ppm del quarzo dell'SDR (config ppm). Zero col
    // QO-100 (corregge gia' il beacon), con IC-7610 e TCI (I/Q della radio) e con rtl_tcp se l'indirizzo ha gia' ppm=
    double ppmEff () const;
    bool iqOnlyNeeded () const;                         // voce 394: secondo canale, banda larga o uscita I/Q
    void sendIqOut (std::vector<std::complex<float>>& iq, bool mute);
    double ifOf (double rfHz) const;                   // FI del canale per una frequenza RF, con LO e ppm
    void qo100Measure ();                              // spettro e beacon (dal timer, ogni ~250 ms)
    void rebuildForRate ();                            // voce 13: il motore ha cambiato frequenza di campionamento

    SoundInput * card_;
    QVariantMap config_;
    std::unique_ptr<IqBackend> backend_;
    QMutex mutex_;                                     // protegge channel_ e pending_
    std::unique_ptr<IqChannel> channel_;
    std::unique_ptr<SmartBlanker> nb_;                 // voce 50: noise blanker sull'I/Q (nullptr = spento)
    std::vector<std::complex<float>> nbOut_;
    std::vector<short> pending_;
    std::unique_ptr<IqChannel> channel2_;
    std::vector<short> pending2_;
    std::vector<std::unique_ptr<IqChannel>> wide_;
    std::vector<std::vector<short>> pendingWide_;
    QVariantList wideDials_;
    QList<int> wideOutSent_ {-1};                      // voce 115: ultimo elenco mandato con wideBand ({-1} = nessuno)
    double wideBandSent_ {0};
    QTimer * timer_;
    QPointer<AudioDevice> sink_;
    QAudioDeviceInfo lastDevice_;                      // ultimo start, per riavviare al cambio di configurazione
    int lastFrames_ {0};
    QPointer<AudioDevice> lastSink_;
    unsigned lastDownSample_ {4};
    AudioDevice::Channel lastChannel_ {AudioDevice::Mono};
    double dialRf_ {0};
    bool suspended_ {false};
    bool sdrMain_ {false};
    qint64 frames_ {0};
    int overflows_ {0};
    qint64 iqIn_ {0};                                  // voce 13: campioni I/Q arrivati (protetto da mutex_)
    qint64 iqArrivalMs_ {0};                           // voce 380: ora d'arrivo dell'ultimo blocco I/Q (protetto da mutex_)
    qint64 iqLogMs_ {0};
    qint64 iqLoggedMs_ {0};
    qint64 failMs_ {0};                                // voce 13: ultima apertura non riuscita (niente doppio errore)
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
    double ppmLogged_ {0};
    // IC8TEM-Claude (12/12, voce 394, F19 di JTSkimmer): uscita I/Q a 96 kHz per QMAP/MAP65 (Linrad UDP)
    std::unique_ptr<IqOut> iqOut_;                     // protetto da mutex_
    std::vector<std::complex<float>> pendingIq_;       // protetto da mutex_
    QString iqOutKey_;                                 // FI|frequenza di campionamento con cui e' fatto iqOut_
    double iqOutRf_ {0};
    double iqOutWarnAt_ {-1};                          // centro dell'SDR per cui si e' gia' avvisato (fuori banda)
    bool iqHostWarned_ {false};
    std::vector<std::complex<float>> iqRest_;          // meno di un pacchetto, per il giro dopo (thread di pump)
    QUdpSocket * iqSock_ {nullptr};
    quint16 iqBlock_ {0};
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
