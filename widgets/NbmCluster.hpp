// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (G4 popup 5, 10, 11): client DX cluster (DXSpider, AR-Cluster, CC Cluster via
// telnet), finestra separata degli spot e invio di uno spot dal tasto destro sulle decodifiche.
// La password del cluster non si salva nelle impostazioni (regola: credenziali solo nel
// portachiavi del sistema): si usa per la sessione.
#ifndef NBM_CLUSTER_HPP
#define NBM_CLUSTER_HPP

#include <QDateTime>
#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>

#include <functional>

#include "NbmAutoSpot.hpp"

class QTcpSocket;
class QTimer;

namespace nbm
{
  struct ClusterSpot
  {
    QDateTime utc;
    double kHz {0.0};
    QString dx;
    QString grid;      // dal commento, se c'e'
    QString comment;
    QString spotter;

    // "DX de IK7XXX:   144174.0  SP9ABC       KN09 FT8 -12 dB             1331Z"
    static bool parse (QString const& line, ClusterSpot & out, QDateTime const& now = QDateTime::currentDateTimeUtc ());
    QString band () const;   // "2m", "70cm"... ; vuoto se fuori dalle bande note
    QString mode () const;   // FT8, MSK144, Q65, CW/SSB dal commento e dalla frequenza
  };

  struct ClusterSettings
  {
    QString server;          // host:porta
    QString backup;          // server di riserva (host:porta), facoltativo
    QString callsign;
    QString password;        // solo per la sessione
    QStringList startup;     // comandi all'avvio
    bool autoReconnect {true};
    bool useBackup {false};
    // IC8TEM-Claude (8/12, IC8TEM: «mi raccomando allunga i tempi di timeout»): attesa del collegamento (DM4X: 60 s)
    int connectTimeoutS {30};
    bool backupGetsPassword {true};   // voce 506: falso per la riserva di serie, la password salvata e' del principale
    qint64 minuteMs {60000};   // voce 506: durata di un minuto per attese e controlli; piu' corta solo nelle prove
  };

  class ClusterClient final : public QObject
  {
    Q_OBJECT
  public:
    explicit ClusterClient (QObject * parent = nullptr);
    // voce 792: con un nominativo diverso da prima un collegamento in corso si chiude e si rifa' con quello nuovo
    void setSettings (ClusterSettings const&);
    // voce 792: la password e' del nominativo con cui e' stata salvata; per un altro nominativo qui non c'e' niente
    void keepPassword (QString const& callsign, QString const& password);
    QString keptPassword (QString const& callsign) const;
    ClusterSettings const& settings () const {return settings_;}
    void connectToCluster ();
    void disconnectFromCluster ();
    // voce 506, «Riconnetti»: se il server risponde non si tocca niente; dalla riserva si riprova subito il principale
    void reconnect ();
    bool isConnected () const;
    // voce 506: il server ha risposto dopo il nominativo (un collegamento aperto e muto non basta)
    bool isServing () const {return served_ && isConnected ();}
    // voce 506: mentre e' vero (trasmissione in corso) nessun nuovo tentativo e nessun ritorno al principale
    void setBusy (std::function<bool ()> busy) {busy_ = std::move (busy);}
    QString currentServer () const {return current_;}
    // voce 807: l'ultimo collegamento e' finito perche' un altro programma usa lo stesso nominativo: riprovare non basta
    bool nameClash () const {return nameClash_;}
    // riga di comando (es. "sh/dx 20"); secret = riga che risponde a un «password:» (voce 409: mai a schermo ne' in coda)
    void sendCommand (QString const& command, bool secret = false);
    bool expectsSecret () const {return secretNext_;}   // voce 409: il server ha appena chiesto una password
    void sendSpot (double kHz, QString const& call, QString const& comment);
    // voce 838: spot del QSO messo a log. Parte solo se il cluster e' gia' collegato e risponde: mai in coda, mai un
    // collegamento aperto apposta, mai due volte la stessa stazione sulla stessa banda. Vuoto = partito, se no il perche'
    QString sendAutoSpot (double kHz, QString const& call, QString const& comment);

    Q_SIGNAL void spot (nbm::ClusterSpot const&);
    Q_SIGNAL void line (QString const&);
    Q_SIGNAL void stateChanged (QString const& state);
    // IC8TEM-Claude (7/12, voce 30 seconda parte): per la riga Rete del riquadro Stato (senza leggere i testi tradotti)
    Q_SIGNAL void problem (QString const& error);
    Q_SIGNAL void healthy ();
    // voce 506: il principale tace e lavora la riserva (riga Rete arancione)
    Q_SIGNAL void backupInUse (QString const& text);
    // IC8TEM-Claude (16/12, voce 409): per la finestra «Telnet cluster». fragment = testo arrivato senza a capo e
    // mostrato subito (testo prima dell'accesso, inviti «login:», «password:», «>»); sent = riga inviata come va
    // mostrata (la password e' gia' sostituita da «hidden»); queued = il comando aspetta il collegamento
    Q_SIGNAL void fragment (QString const& text);
    Q_SIGNAL void sent (QString const& shown, bool queued);
    // voce 460: la password salvata e' partita da sola (la finestra Telnet torna al testo normale)
    Q_SIGNAL void savedPasswordSent ();

  private:
    void onReadyRead ();
    void onConnected ();
    void onDisconnected ();
    void openServer (QString const& hostPort);
    QTcpSocket * socket_;
    QTimer * retry_;
    QTimer * connectTimer_;
    ClusterSettings settings_;
    QString current_;
    QByteArray buffer_;
    bool loggedIn_ {false};
    QStringList pending_;   // comandi (spot) dati prima del login
    bool wanted_ {false};
    qint64 bannedUntilMs_ {0};  // 1/12: «banned for N seconds» / «login delayed for N secs» del server
    QString bannedServer_;      // voce 506: il blocco vale per il server che l'ha detto, non per la riserva
    bool nameClash_ {false};
    int quickDrops_ {0};        // chiusure entro 20 s dopo il nominativo (altro programma con lo stesso nominativo?)
    // IC8TEM-Claude (22/12, voce 506): tentativi per server, silenzio, riserva (decisioni in NbmClusterRetry.hpp)
    bool haveBackup () const;
    bool busy () const {return busy_ && busy_ ();}
    void openNext (bool backup);
    void noteAnswer (QString const& text, bool isSpot);
    bool bannedNow () const;
    qint64 afterBan (QString const& server, qint64 waitMs) const;
    void startRetry (bool backup, qint64 waitMs);
    void changeCallsign ();
    bool leaving_ {false};                // voce 792: collegamento del nominativo di prima, in chiusura
    QHash<QString, QString> passwords_;   // voce 792: per nominativo, solo in memoria
    void sendQueued (QString const& command);
    void onSilence ();
    void checkMainLater ();
    void checkMain ();
    void tellBackup ();
    void onProbeRead ();
    void mainIsBack ();
    void endMainCheck ();
    std::function<bool ()> busy_;
    QTimer * silence_;          // senza byte: riga vuota, poi chiusura
    QTimer * mainCheck_;        // dalla riserva: quando riprovare il principale
    QTcpSocket * mainProbe_ {nullptr};   // prova del principale senza lasciare la riserva: basta un byte, nessun accesso
    QElapsedTimer mainTried_;   // dall'ultimo tentativo sul principale
    QElapsedTimer lived_;       // valido dal collegamento
    bool active_ {false};       // un tentativo e' in corso: la sua fine si conta una volta sola
    bool onBackup_ {false};     // il tentativo in corso (o l'ultimo) e' sulla riserva
    bool mainMuteAfterCall_ {false};   // il principale chiede il nominativo e poi tace: l'invito da solo non basta
    bool mainReady_ {false};           // il principale ha risposto alla prova: ci si torna alla scadenza di mainCheck_
    bool probeCalled_ {false};
    QByteArray probeText_;
    bool nextBackup_ {false};   // server del prossimo tentativo
    bool everLoggedIn_ {false}; // nominativo inviato su questo collegamento
    bool served_ {false};
    bool blankSent_ {false};
    bool silentTimeout_ {false};
    int mainFailures_ {0};
    int backupFailures_ {0};
    int session_ {0};           // numero del collegamento: i comandi d'avvio di uno chiuso non vanno al successivo
    qint64 bytes_ {0};
    QByteArray firstWords_;     // inizio di quello che ha mandato il server, per il registro (mai dopo una password)
    bool firstWordsDone_ {false};
    QString lastError_;
    bool checkServerNotice (QString const& text);
    void noteSpot (QString const& command);   // voce 838: anche gli spot a mano contano per i doppioni
    autospot::Sent sentSpots_;
    QElapsedTimer clock_;
    qint64 secretAt_ {0};         // voce 838: quando il server ha chiesto la password
    bool secretNext_ {false};   // voce 409: il server ha chiesto una password, la prossima riga e' segreta
    int promptShown_ {0};       // voce 409: byte dell'invito gia' mostrati con fragment (non si ripetono)
    bool passwordSent_ {false}; // voce 409: password salvata gia' mandata su questo collegamento
    QElapsedTimer loginTimer_;  // voce 460: dal nominativo (la password salvata risponde solo entro 60 s)
    bool savedPasswordPossible () const;
    void sendSavedPassword ();
  };
}

#endif
