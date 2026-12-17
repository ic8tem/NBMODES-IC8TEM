// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 44b S7, IC8TEM: «S7: SpyServer e KiwiSDR… questa pure mi interessa», poi «Sì, SpyServer
// qui»): client SpyServer (server di rete di Airspy per Airspy R2/Mini, Airspy HF+ e chiavette RTL-SDR, anche
// pubblici in Internet). Solo ricezione: la TX resta sempre alla radio dell'operatore (IC8TEM: «spesso parliamo di
// ricevitori. solo adalm, anan, thetis sono sdr anche in trasmissione»).
// Protocollo (versione 2.0.1700, interi little-endian): il client manda HELLO (versione + nome del programma);
// il server risponde con DEVICE_INFO (campionamento massimo, stadi di decimazione, limiti) e CLIENT_SYNC (se si
// puo' comandare il ricevitore, intervallo di sintonia del flusso I/Q). Poi il client sceglie flusso I/Q, formato,
// decimazione e frequenza e accende il flusso. Ogni messaggio ha un'intestazione di 20 byte e un corpo.
// Niente flusso FFT (la cascata la fa gia' NBMODES). Di serie 48 kS/s (decisione del 12/12: «SpyServer a 48 kS/s»):
// sopra i 96 kS/s solo in rete locale, i server in Internet non reggono il traffico.
// Il client vive nel thread di chi lo crea (quello della sorgente audio, come il TCI): niente thread propri, e i
// cambi di centro e di campionamento arrivano alla sorgente nel suo thread. Nessuna dipendenza dal Logger.
#ifndef NBM_SPY_SERVER_HPP
#define NBM_SPY_SERVER_HPP

#include <QByteArray>
#include <QString>
#include <complex>
#include <functional>
#include <vector>

class QIODevice;
class QObject;
class QTcpSocket;
class QTimer;

namespace nbm
{
  namespace spyserver
  {
    quint32 constexpr ProtocolVersion = (2u << 24) | (0u << 16) | 1700u;
    int constexpr DefaultPort = 5555;
    int constexpr HeaderSize = 20;
    quint32 constexpr MaxBodySize = 1u << 20;

    enum Command : quint32 {CmdHello = 0, CmdGetSetting = 1, CmdSetSetting = 2, CmdPing = 3};
    enum Setting : quint32
    {
      StreamingMode = 0,
      StreamingEnabled = 1,
      Gain = 2,
      IqFormat = 100,
      IqFrequency = 101,
      IqDecimation = 102,
      IqDigitalGain = 103,
    };
    enum Format : quint32 {FormatUint8 = 1, FormatInt16 = 2, FormatInt24 = 3, FormatFloat = 4};
    quint32 constexpr StreamTypeIq = 1;
    enum Message : quint32
    {
      MsgDeviceInfo = 0,
      MsgClientSync = 1,
      MsgPong = 2,
      MsgReadSetting = 3,
      MsgUint8Iq = 100,
      MsgInt16Iq = 101,
      MsgInt24Iq = 102,
      MsgFloatIq = 103,
    };

    QByteArray command (quint32 cmd, QByteArray const& body);
    QByteArray hello (QByteArray const& clientName);
    QByteArray setSetting (quint32 setting, quint32 value);

    struct Header
    {
      quint32 protocol {0};
      quint32 type {0};             // gia' senza i 16 bit alti (bandiere)
      quint32 stream {0};
      quint32 sequence {0};
      quint32 bodySize {0};
    };
    Header parseHeader (char const * p);     // HeaderSize byte
    bool compatible (quint32 protocol);      // stessa versione principale (2)

    struct DeviceInfo
    {
      quint32 type {0};             // 1 Airspy R2/Mini, 2 Airspy HF+, 3 RTL-SDR
      quint32 serial {0};
      quint32 maxRate {0};
      quint32 maxBandwidth {0};
      quint32 decimationStages {0};
      quint32 gainStages {0};
      quint32 maxGainIndex {0};
      quint32 minFrequency {0};
      quint32 maxFrequency {0};
      quint32 resolution {0};
      quint32 minDecimation {0};
      quint32 forcedFormat {0};     // diverso da 0: il server manda solo in questo formato
    };
    bool parseDeviceInfo (QByteArray const& body, DeviceInfo * out);   // almeno i primi 10 campi
    QString deviceName (quint32 type);

    struct ClientSync
    {
      bool canControl {false};
      quint32 gain {0};
      quint32 deviceCenter {0};
      quint32 iqCenter {0};
      quint32 fftCenter {0};
      quint32 minIqCenter {0};
      quint32 maxIqCenter {0};
    };
    bool parseClientSync (QByteArray const& body, ClientSync * out);

    // stadio di decimazione: il campionamento piu' basso che sia almeno «wanted» (maxRate / 2^stadio), oppure
    // il piu' alto possibile se wanted lo supera. -1 se il server non ne offre nessuno
    int pickDecimation (DeviceInfo const& info, double wanted);
    double rateFor (DeviceInfo const& info, int stage);
    // IC8TEM-Claude (17/12, voce 460, verifica 451 R1-2): il campionamento scelto dal server deve stare negli stessi
    // limiti di rate= (2 kS/s - 20 MS/s). Un server rotto od ostile che dichiara 4 GS/s farebbe costruire canali da
    // ~27 MB l'uno (fino a ~400 MB con i canali larghi) nel thread audio
    bool rateAcceptable (double fs);
    // IC8TEM-Claude (17/12, voce 460, verifica 451 R1-1): buffer di lettura di Qt di circa 250 ms di dati nel
    // formato del flusso (minimo 64 KB, massimo 8 MB). Con 1 s una raffica dopo un intoppo bloccava il thread
    // audio, che e' anche quello della TX, per 100-250 ms a 2,4 MS/s sul PC vecchio
    qint64 readBufferBytes (double fs, quint32 format);
    // centro del flusso I/Q dentro i limiti del server (0 = limite assente): senza comando quelli di CLIENT_SYNC
    // (la finestra del ricevitore fermo), col comando quelli dell'apparecchio (DEVICE_INFO), cosi' il cambio di banda
    // non si ferma al bordo della finestra attuale
    quint32 clampCenter (double hz, ClientSync const& sync, DeviceInfo const& info);

    // campioni di un messaggio I/Q -> complessi in [-1, 1]; restituisce le coppie convertite (0 se tipo ignoto)
    int toIq (quint32 type, QByteArray const& body, std::vector<std::complex<float>>& out);

    struct Options
    {
      QString host {"127.0.0.1"};
      quint16 port {DefaultPort};
      double rate {48000};          // campionamento voluto (rate=), di serie 48 kS/s
      int gain {-1};                // indice di guadagno del server, -1 = quello del server
      int digitalGain {-1};         // guadagno digitale del flusso I/Q, -1 = quello del server
      quint32 format {FormatInt16};
      bool ok {true};
      QString error;
      bool ignoredPath {false};
    };
    // campo «File o DLL»: "host:porta rate=48000 gain=10 dgain=0 fmt=int16" (sdr://, spyserver:// ammessi davanti)
    Options parseDevice (QString const& text);
    QString sourceLabel (QString const& deviceText);

    // Lettore dei messaggi: intestazione, corpo (anche spezzati fra due letture), separato dal socket per
    // provarlo con un QBuffer. Un corpo oltre MaxBodySize o una versione diversa = flusso rovinato (false)
    class MessageReader
    {
    public:
      void reset () {haveHeader_ = false; body_.clear ();}
      // chiama sink per ogni messaggio completo; false se il flusso non e' SpyServer
      bool read (QIODevice& dev, std::function<void (Header const&, QByteArray const&)> const& sink);

    private:
      bool haveHeader_ {false};
      Header header_;
      QByteArray body_;
    };
  }

  class SpyServerClient
  {
  public:
    SpyServerClient () = default;
    ~SpyServerClient ();
    SpyServerClient (SpyServerClient const&) = delete;
    SpyServerClient& operator = (SpyServerClient const&) = delete;

    std::function<void (std::complex<float> const *, int)> onSamples;
    std::function<void (double)> onRate;        // campionamento vero, noto dopo DEVICE_INFO
    std::function<void (double)> onCenter;      // il server non accetta il centro chiesto (fuori dai suoi limiti)
    std::function<void (QString const&, bool warn)> onLog;

    void start (spyserver::Options const& options, double centerHz);
    void stop ();
    void setCenterHz (double hz);
    double rate () const {return rate_;}
    double center () const {return center_;}
    bool streaming () const {return streaming_;}
    bool canControl () const {return sync_.canControl;}
    int connects () const {return connects_;}

    static int constexpr RetryMaxMs = 30000;    // server pubblici pieni: niente tentativi a raffica
    static int constexpr StallMs = 10000;
    static int constexpr ConnectTimeoutMs = 5000;

  private:
    void connectNow ();
    void scheduleReconnect ();
    void failure (QString const& line);
    void readData ();
    void onMessage (spyserver::Header const& h, QByteArray const& body);
    void configure ();
    void sendCenter ();
    void send (QByteArray const& b);
    void tick ();
    void log (QString const& line, bool warn = false) {if (onLog) onLog (line, warn);}

    spyserver::Options opt_;
    QObject * ctx_ {nullptr};
    QTcpSocket * socket_ {nullptr};
    QTimer * retry_ {nullptr};
    QTimer * watch_ {nullptr};
    spyserver::MessageReader reader_;
    spyserver::DeviceInfo info_;
    spyserver::ClientSync sync_;
    std::vector<std::complex<float>> iq_;
    double rate_ {48000};
    double wantedCenter_ {0};
    double center_ {0};
    bool running_ {false};
    bool connected_ {false};
    bool haveInfo_ {false};
    bool haveSync_ {false};
    bool configured_ {false};
    bool streaming_ {false};
    bool warnedNoControl_ {false};
    bool warnedClamp_ {false};
    int failures_ {0};
    int retryMs_ {1000};
    int connects_ {0};
    qint64 connectStarted_ {0};
    qint64 lastData_ {0};
  };
}

#endif
