// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (voce 68): Icom LAN, il protocollo di rete delle radio Icom con presa LAN
// (IC-7300MK2, IC-705, IC-9700, IC-7610, IC-905...): CAT (CI-V) e audio a 48 kHz nei due sensi
// su UDP, senza RS-BA1, wfview ne' cavo USB.
//
// Nucleo portato da MSHV-IC8TEM (src/HvRigControl/HvRigCat/icomlan, scritto da IC8TEM, GPL).
// Il formato dei pacchetti non e' documentato da Icom: e' quello pubblicato dai progetti liberi
// che lo hanno ricostruito, ai quali va il riconoscimento:
//   wfview (Elliott Liggett W6EL, Phil Taylor M0VSE e collaboratori), GPLv3
//   kappanhang (Norbert Varga HA2NON, nonoo), MIT
//   AetherSDR (IcomProtocol), GPLv3
//   PiRO / IC7300MK2_Lan_Splitter (Simon S53ZO e collaboratori): note sull'IC-7300MK2
//   (solo LPCM a 48 kHz, numero di sequenza interno big-endian).
// Nessun codice copiato da quei progetti: implementazione C++/Qt nuova.
//
// Tre flussi UDP: controllo (50001: login, gettone, concessione dei flussi), CI-V (50002) e
// audio (50003, LPCM 16 bit mono 48 kHz, 20 ms per pacchetto). IcomLanCore parla con la radio;
// IcomLanSession e' l'unica connessione del programma, condivisa dalla radio (CAT e PTT,
// Transceiver/IcomLanTransceiver) e dall'audio (Audio/NbmIcomLanAudio).
#ifndef NBM_ICOM_LAN_HPP
#define NBM_ICOM_LAN_HPP

#include <QByteArray>
#include <QElapsedTimer>
#include <QHostAddress>
#include <QList>
#include <QMap>
#include <QMutex>
#include <QObject>
#include <QString>
#include <QWaitCondition>

#include <atomic>
#include <deque>
#include <functional>

class QThread;
class QTimer;
class QUdpSocket;

namespace nbm
{
  namespace icomlan
  {
    int const defaultControlPort = 50001;
    int const defaultCivPort = 50002;
    int const defaultAudioPort = 50003;
    int const sampleRate = 48000;
    int const frameSamples = 960;              // 20 ms a 48 kHz
    unsigned char const controllerAddress = 0xE0;

    // tipi di pacchetto (campo a 16 bit dopo la lunghezza)
    enum PacketType : quint16
    {
      Idle = 0, Retransmit = 1, AreYouThere = 3, IAmHere = 4, Disconnect = 5, AreYouReady = 6, Ping = 7
    };

    // impostazioni di Impostazioni > Radio > Icom LAN (la password non va mai nel file .ini)
    struct Settings
    {
      QString host;
      int controlPort {defaultControlPort};
      int civPort {defaultCivPort};
      int audioPort {defaultAudioPort};
      QString user;
      QString password;
      bool audio {true};                     // audio RX e TX sul cavo di rete
    };

    // --- parti pure del protocollo (provate in tests/unit/common/test_nbm_icomlan.cpp)
    bool credentialValid (QString const&);            // 1-16 caratteri ASCII stampabili
    QByteArray passcode (QString const&);             // offuscamento Icom di utente e password (16 byte)
    QByteArray packet (int length, quint16 type, quint32 sender, quint32 receiver, quint16 seq);
    QByteArray civFrame (int to, int from, QByteArray const& body);   // FE FE to from body FD
    QByteArray bcdFrequency (quint64 hz, int bytes = 5);              // CI-V: BCD, cifre basse prima
    quint64 frequencyFromBcd (QByteArray const& data, int offset, int bytes);
    QString modelName (int civAddress);               // nome Icom dall'indirizzo CI-V (vuoto se ignoto)
    // host[:porta] scritto nel campo "Network Server"
    void splitHostPort (QString const& text, QString * host, int * port);

    // --- impostazioni condivise (Configuration le scrive, la radio e l'audio le leggono)
    void setSettings (Settings const&);
    Settings settings ();
    void setAudioRouted (bool);                       // radio "Icom LAN" scelta e audio in rete
    bool audioRouted ();

    // --- password nel portachiavi di sistema: il programma registra le funzioni di
    // widgets/NbmKeychain (Audio/NbmIcomLanAudio.cpp); senza, la password vale per la sessione.
    void setSecretStore (std::function<QString (QString const&, QString const&)> load,
                         std::function<bool (QString const&, QString const&, QString const&)> store);
    QString secretService ();                          // "NBMODES-IC8TEM/IcomLAN"
    QString secretAccount (QString const& user, QString const& host);
    QString loadPassword (QString const& user, QString const& host);
    bool storePassword (QString const& user, QString const& host, QString const& password);
  }

  // un flusso UDP verso la radio (0 controllo, 1 CI-V, 2 audio)
  struct IcomLanStream
  {
    QUdpSocket * sock {nullptr};
    quint16 remotePort {0};
    quint32 localId {0};
    quint32 remoteId {0};
    quint16 txSeq {1};
    quint16 pingSeq {0};
    bool started {false};
    bool ready {false};
    bool haveLast {false};
    quint16 lastDelivered {0};
    qint64 gapSince {-1};
    QMap<quint16, QByteArray> reorder;
    QMap<quint16, QByteArray> replay;
    QList<quint16> replayOrder;
    qint64 lastRx {0};
    qint64 lastHandshake {0};
    qint64 lastPing {0};
    qint64 lastIdle {0};
  };

  // il protocollo: vive in un solo thread (quello in cui lo si sposta), le code audio sono protette
  class IcomLanCore final
    : public QObject
  {
    Q_OBJECT

  public:
    enum State {Disconnected = 0, Connecting = 1, Connected = 2};

    explicit IcomLanCore (QObject * parent = nullptr);
    ~IcomLanCore () override;

    // audio, chiamabili da qualsiasi thread: campioni 16 bit mono a 48 kHz
    int readRxAudio (qint16 * dest, int maxSamples);
    void clearRxAudio ();
    void writeTxAudio (qint16 const * src, int samples);
    int txQueued () const;
    bool txKeyed () const {return txKeyedFlag_.load ();}
    bool connected () const {return connectedFlag_.load ();}

    Q_SLOT void start (nbm::icomlan::Settings settings);
    Q_SLOT void stop ();
    Q_SLOT void sendCiv (QByteArray civ);
    Q_SLOT void setTxKeyed (bool on);

    Q_SIGNAL void civReceived (QByteArray civ) const;
    Q_SIGNAL void status (QString text, int state) const;
    Q_SIGNAL void radioInfo (QString name, int civAddress) const;
    Q_SIGNAL void txInfo (QString text) const;

  private:
    Q_SLOT void readControl ();
    Q_SLOT void readCiv ();
    Q_SLOT void readAudio ();
    Q_SLOT void tick ();
    Q_SLOT void txTick ();
    Q_SLOT void retryStart ();

    qint64 now () const {return clock_.elapsed ();}
    void begin ();
    void closeAll (bool polite);
    void fail (QString why, bool retry = true);
    bool bindStream (int i, quint16 remotePort);
    void startStream (int i);
    void handshake (int i);
    void raw (int i, QByteArray const&);
    void tracked (int i, QByteArray);
    void readSocket (int i);
    void receive (int i, QByteArray const&);
    void deliver (int i, QByteArray const&);
    void drain (int i);
    void skipGap (int i);
    void controlPayload (QByteArray const&);
    void audioPayload (QByteArray const&);
    quint16 nextInner ();
    quint16 sendAuth (int kind);
    void renew ();
    void requestStreams ();
    void openSerial ();
    void mediaReady ();
    void sendAudioFrame (QByteArray const& pcm);
    void txReport (bool end);

    icomlan::Settings settings_;
    QHostAddress addr_;
    bool want_ {false};
    bool running_ {false};
    bool connected_ {false};
    int attempts_ {0};
    IcomLanStream st_[3];
    QTimer * tick_;
    QTimer * txTick_;
    QTimer * retry_;
    QElapsedTimer clock_;
    qint64 startedAt_ {0};

    quint16 innerSeq_ {0};
    quint16 serialSeq_ {0};
    quint16 audioSeq_ {0};
    quint16 requestId_ {0};
    QByteArray authId_;
    QByteArray radioId_;
    QByteArray radioName_;
    int radioCivAddr_ {0};
    bool authenticated_ {false};
    bool requested_ {false};
    bool granted_ {false};
    bool civSeen_ {false};
    qint64 lastAuth_ {0};
    qint64 renewDue_ {0};
    qint64 lastRenewSent_ {0};
    QMap<quint16, qint64> pendingRenew_;
    qint64 lastSerialOpen_ {0};

    // TX
    bool txKeyed_ {false};
    bool txPrimed_ {false};
    qint64 txNext_ {0};
    int txStatFrames_ {0};
    int txStatPeak_ {0};
    qint64 txStatSince_ {0};
    qint64 txStatLast_ {0};

    mutable QMutex audioMutex_;
    std::deque<qint16> rxQueue_;
    std::deque<qint16> txQueue_;
    std::atomic<bool> txKeyedFlag_ {false};
    std::atomic<bool> connectedFlag_ {false};
  };

  // l'unica connessione Icom LAN del programma: il nucleo gira in un thread suo
  class IcomLanSession final
    : public QObject
  {
    Q_OBJECT

  public:
    static IcomLanSession & instance ();
    ~IcomLanSession () override;

    // chiamabili da qualsiasi thread
    void open (icomlan::Settings const&);
    void close ();
    void sendCiv (QByteArray const&);
    void setTxKeyed (bool);
    int state () const {return state_.load ();}
    QString statusText () const;
    QString radioName () const;
    int radioCivAddress () const {return civAddress_.load ();}
    int waitSettled (int timeoutMs);                   // attende la fine di Connecting, rende lo stato
    // risposte CI-V in coda per la radio (Transceiver thread)
    void clearCiv ();
    bool waitCiv (QByteArray * frame, int timeoutMs);
    IcomLanCore * core () const {return core_;}

    Q_SIGNAL void stateChanged (int state, QString text) const;
    Q_SIGNAL void radioDetected (QString name, int civAddress) const;
    Q_SIGNAL void txInfo (QString text) const;

  private:
    IcomLanSession ();
    QThread * thread_;
    IcomLanCore * core_;
    mutable QMutex mutex_;
    QWaitCondition changed_;
    std::deque<QByteArray> civ_;
    QString status_;
    QString radioName_;
    std::atomic<int> state_ {0};
    std::atomic<int> civAddress_ {0};
  };
}

Q_DECLARE_METATYPE (nbm::icomlan::Settings)

#endif
