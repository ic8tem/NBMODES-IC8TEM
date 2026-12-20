// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (R7): server rigctld (protocollo di Hamlib NET rigctl, modello 2) per gli
// altri programmi della stazione (log, rotore, mappe): leggono e impostano la frequenza di
// NBMODES senza aprire a loro volta la porta CAT della radio. Il PTT resta di NBMODES.
#ifndef NBM_RIG_SERVER_HPP
#define NBM_RIG_SERVER_HPP

#include <QObject>
#include <QPointer>
#include <QString>
#include <functional>
#include <map>
#include <vector>

#include "NbmTciRelay.hpp"   // IC8TEM-Claude (19/12, voce 525)

class QTcpServer;
class QTcpSocket;
class QWebSocketServer;
class QWebSocket;
class QTimer;

namespace nbm
{
  struct RigView
  {
    std::function<qint64 ()> frequency;        // frequenza nominale (Hz)
    std::function<bool (qint64)> setFrequency; // false se non accettata
    std::function<QString ()> mode;            // es. "PKTUSB"
    std::function<bool ()> ptt;
    // IC8TEM-Claude (19/12, voce 525): per il server TCI (vuote = come prima): frequenza di TX (0 = uguale alla RX) e
    // split della radio
    std::function<qint64 ()> txFrequency;
    std::function<bool ()> split;
  };

  class RigctlServer final : public QObject
  {
    Q_OBJECT
  public:
    RigctlServer (RigView view, QObject * parent = nullptr);
    bool start (quint16 port);
    void stop ();
    bool running () const;
    quint16 port () const;
    // una riga di comando -> risposta (anche piu' righe); vuota per "q"
    QString reply (QString const& line);
  private:
    void onConnection ();
    RigView view_;
    QTcpServer * server_;
  };

  // R7: server TCI (protocollo ExpertSDR 1.9 su WebSocket) per i programmi che parlano solo TCI
  // (log, pannelli, mappe). Frequenza in lettura/scrittura e modo; lo stato di trasmissione e'
  // solo in lettura: un altro programma non puo' mettere NBMODES in trasmissione.
  // IC8TEM-Claude (19/12, voce 525): porta scelta in Impostazioni; passano anche l'audio RX (audio_start, formato a
  // scelta del programma) e piu' comandi CAT (modo reale della radio, VFO di TX, split). Frequenza in scrittura come
  // prima; modo, split, trx e l'audio TX dei programmi collegati restano rifiutati: il PTT resta di NBMODES con le sue
  // protezioni (voci 508/509) e il modo lo tiene NBMODES (revisione: un «modulation:0,usb» di un logger metteva il
  // controllo del modo in «ceduto», con TX fermata e frequenze rifiutate; con Modo «Nessuno» FT8 usciva in CW o AM).
  class TciServer final : public QObject
  {
    Q_OBJECT
  public:
    TciServer (RigView view, QObject * parent = nullptr);
    // voce 525 seguito: lan = anche la rete locale (0.0.0.0, solo indirizzi privati), altrimenti solo 127.0.0.1
    bool start (quint16 port, bool lan = false);
    bool lan () const {return lan_;}
    // voce 525 seguito: audio RX concesso, frequenza cambiabile da fuori, formato audio di serie (subito, senza
    // scollegare nessuno: chi aveva l'audio acceso e ora e' vietato riceve audio_stop)
    void setOptions (bool audio, bool catWrite, tcirelay::AudioFormat const& defaults);
    void stop ();
    bool running () const;
    quint16 port () const;
    // un comando TCI (senza ';') -> risposte (ognuna terminata da ';'), vuota se non serve
    QStringList reply (QString const& command);
    QStringList greeting () const;
    // voce 525: audio ricevuto da NBMODES (12000 Hz, 16 bit) per i programmi che hanno chiesto audio_start
    void feedRxAudio (qint16 const * samples, int count);
    // un blocco ReceiveAudio (periodo, primo campione, campioni): si manda solo la parte non ancora mandata
    void feedRxBlock (quint64 epoch, int start, qint16 const * samples, int count);
    bool audioWanted () const;
  private:
    struct Client
    {
      bool audio {false};
      tcirelay::AudioFormat fmt;
      tcirelay::Resampler rs;
      std::vector<float> pending;
      bool dropping {false};   // coda d'invio piena: pacchetti saltati (scritto una volta nel registro)
    };
    Client newClient () const;   // voce 525 seguito: con il formato di serie scelto
    QStringList reply (QString const& command, Client & client);
    void onConnection ();
    void poll ();
    std::map<QWebSocket *, Client> state_;   // voce 525: formato e audio di ogni programma collegato
    Client probe_;                           // per reply () senza programma (prove)
    tcirelay::BlockCursor cursor_;
    QString lastMode_;
    bool lastSplit_ {false};
    qint64 lastTxFreq_ {-1};
    bool lan_ {false};                          // voce 525 seguito
    bool audioAllowed_ {true};
    bool catWrite_ {true};
    tcirelay::AudioFormat defaults_;
    RigView view_;
    QWebSocketServer * server_;
    QTimer * timer_;
    QList<QPointer<QWebSocket>> clients_;
    qint64 lastFreq_ {-1};
    bool lastPtt_ {false};
  };
}

#endif
