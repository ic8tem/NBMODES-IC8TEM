// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (5/12, S4): client rtl_tcp (server di rete delle chiavette RTL-SDR, rtl-sdr di osmocom).
// Protocollo: il server manda 12 byte di intestazione ("RTL0", tipo di sintonizzatore, numero di guadagni,
// interi a 32 bit big-endian) e poi I/Q interlacciati a 8 bit senza segno; il client manda comandi di 5 byte
// (1 byte di comando + parametro a 32 bit big-endian). La connessione gira in un thread proprio (niente
// blocchi nel thread dell'audio o della finestra), si riconnette da sola e tiene limitati i buffer: se il PC
// resta indietro di oltre mezzo secondo, i dati piu' vecchi si scartano (l'FT8 vuole l'orario giusto).
// Nessuna dipendenza dal Logger: le righe di registro escono da onLog, cosi' il test lo compila da solo.
#ifndef NBM_RTL_TCP_HPP
#define NBM_RTL_TCP_HPP

#include <QByteArray>
#include <QString>
#include <atomic>
#include <complex>
#include <functional>
#include <vector>

class QIODevice;
class QObject;
class QThread;
class QTcpSocket;
class QTimer;

namespace nbm
{
  namespace rtltcp
  {
    enum Command : unsigned char
    {
      SetFrequency = 0x01,
      SetSampleRate = 0x02,
      SetGainMode = 0x03,          // 0 automatico, 1 manuale
      SetGain = 0x04,              // decimi di dB
      SetFreqCorrection = 0x05,    // ppm (con segno)
      SetAgcMode = 0x08,           // AGC del demodulatore RTL2832
      SetDirectSampling = 0x09,    // 0 spento, 1 ramo I, 2 ramo Q (HF sulle chiavette V3)
    };

    int constexpr HeaderSize = 12;
    int constexpr DefaultPort = 1234;

    QByteArray command (unsigned char cmd, quint32 param);
    // intestazione "RTL0": false se mancano i 4 byte magici
    bool parseHeader (QByteArray const& h, quint32 * tuner, quint32 * gains);
    QString tunerName (quint32 type);
    // frequenze di campionamento accettate dalla RTL2832: 225001-300000 e 900001-3200000
    quint32 legalRate (double requested);
    quint32 frequencyParam (double hz);   // limitata a 0..2^32-1
    void u8ToIq (unsigned char const * p, int pairs, std::complex<float> * out);
    // byte da scartare (pari, per non spezzare le coppie I/Q) quando in coda c'e' piu' di maxMs di dati
    qint64 bytesToDrop (qint64 available, quint32 rate, int maxMs);

    struct Options
    {
      QString host {"127.0.0.1"};
      quint16 port {DefaultPort};
      int gainTenths {-1};         // -1: guadagno automatico
      int ppm {0};
      bool agc {false};
      int direct {0};
      bool ok {true};
      QString error;               // testo per l'operatore se ok e' false
      bool ignoredPath {false};    // nel campo c'era un percorso di file: si usa l'indirizzo predefinito
    };
    // campo «File o DLL»: "host:porta gain=30 ppm=-2 agc=1 direct=2" (separatori: spazio , ; & ?)
    Options parseDevice (QString const& text);
    // IC8TEM-Claude (5/12, S4 etichetta): "RTL-SDR via network (rtl_tcp) host:porta" per tendine, finestre e registro
    QString sourceLabel (QString const& deviceText);

    int constexpr MaxBacklogMs = 500;

    // Lettura del flusso: intestazione, coppie I/Q anche con un byte dispari fra una lettura e l'altra,
    // scarto dei dati piu' vecchi quando in coda c'e' piu' di MaxBacklogMs. Separata dal socket per
    // provarla con un QBuffer. Lo scarto tiene le coppie allineate: si salta un numero pari di byte e il
    // byte I in sospeso resta (un solo campione storto), altrimenti I e Q resterebbero scambiati.
    class StreamReader
    {
    public:
      void reset (quint32 rate);       // nuova connessione: si riparte dall'intestazione
      // legge (o scarta) cio' che dev ha pronto; restituisce i byte consumati, 0 se non c'era niente da fare
      qint64 read (QIODevice& dev, std::function<void (std::complex<float> const *, int)> const& sink,
                   std::function<void (QString const&)> const& log, qint64 nowMs);
      quint32 tuner () const {return tuner_;}
      qint64 dropped () const {return dropped_;}

    private:
      quint32 rate_ {240000};
      bool haveHeader_ {false};
      bool odd_ {false};
      unsigned char oddByte_ {0};
      quint32 tuner_ {0};
      qint64 dropped_ {0};
      qint64 lastDropLog_ {0};
      bool droppedOnce_ {false};
      std::vector<unsigned char> raw_;
      std::vector<std::complex<float>> iq_;
    };
  }

  class RtlTcpClient
  {
  public:
    RtlTcpClient () = default;
    ~RtlTcpClient ();
    RtlTcpClient (RtlTcpClient const&) = delete;
    RtlTcpClient& operator = (RtlTcpClient const&) = delete;

    // da impostare prima di start(); chiamate dal thread del client
    std::function<void (std::complex<float> const *, int)> onSamples;
    std::function<void (QString const&)> onLog;

    // start, stop e setCenterHz dallo stesso thread (quello dell'audio); non bloccano, salvo stop che
    // attende la fine del thread del client
    void start (rtltcp::Options const& options, quint32 rate, double centerHz);
    void stop ();
    void setCenterHz (double hz);
    bool connected () const {return connected_;}
    quint32 tunerType () const {return tuner_;}
    qint64 droppedBytes () const {return dropped_;}
    int connects () const {return connects_;}

    static int constexpr RetryMaxMs = 10000;
    static int constexpr StallMs = 10000;

  private:
    // tutto cio' che segue gira nel thread del client
    void setup ();
    void connectNow ();
    void scheduleReconnect ();
    void failure (QString const& line);         // tentativo non riuscito: conta e scrive solo ogni tanto
    void sendInitial (bool loud);
    void send (unsigned char cmd, quint32 param);
    void readData ();
    void tick ();
    void log (QString const& line) {if (onLog) onLog (line);}

    rtltcp::Options opt_;
    quint32 rate_ {240000};
    std::atomic<double> center_ {0.0};
    QThread * thread_ {nullptr};
    QObject * ctx_ {nullptr};
    QTcpSocket * socket_ {nullptr};
    QTimer * retry_ {nullptr};
    QTimer * watch_ {nullptr};
    rtltcp::StreamReader reader_;
    bool running_ {false};
    bool streaming_ {false};                    // dopo la connessione sono arrivati dati
    int failures_ {0};
    int retryMs_ {1000};
    qint64 connectStarted_ {0};
    qint64 lastData_ {0};
    std::atomic<bool> connected_ {false};
    std::atomic<quint32> tuner_ {0};
    std::atomic<qint64> dropped_ {0};
    std::atomic<int> connects_ {0};
  };
}

#endif
