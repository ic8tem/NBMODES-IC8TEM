// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (G4 popup 5, 10, 11): client DX cluster (DXSpider, AR-Cluster, CC Cluster via
// telnet), finestra separata degli spot e invio di uno spot dal tasto destro sulle decodifiche.
// La password del cluster non si salva nelle impostazioni (regola: credenziali solo nel
// portachiavi del sistema): si usa per la sessione.
#ifndef NBM_CLUSTER_HPP
#define NBM_CLUSTER_HPP

#include <QDateTime>
#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QStringList>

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
    // IC8TEM-Claude (8/12, IC8TEM: «mi raccomando allunga i tempi di timeout»): attesa del collegamento e attesa minima
    // prima di riprovare (DM4X: 60 s e 60 s)
    int connectTimeoutS {30};
    int minRetryS {30};
  };

  class ClusterClient final : public QObject
  {
    Q_OBJECT
  public:
    explicit ClusterClient (QObject * parent = nullptr);
    void setSettings (ClusterSettings const&);
    ClusterSettings const& settings () const {return settings_;}
    void connectToCluster ();
    void disconnectFromCluster ();
    bool isConnected () const;
    QString currentServer () const {return current_;}
    // riga di comando (es. "sh/dx 20"); secret = riga che risponde a un «password:» (voce 409: mai a schermo ne' in coda)
    void sendCommand (QString const& command, bool secret = false);
    bool expectsSecret () const {return secretNext_;}   // voce 409: il server ha appena chiesto una password
    void sendSpot (double kHz, QString const& call, QString const& comment);

    Q_SIGNAL void spot (nbm::ClusterSpot const&);
    Q_SIGNAL void line (QString const&);
    Q_SIGNAL void stateChanged (QString const& state);
    // IC8TEM-Claude (7/12, voce 30 seconda parte): per la riga Rete del riquadro Stato (senza leggere i testi tradotti)
    Q_SIGNAL void problem (QString const& error);
    Q_SIGNAL void healthy ();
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
    int failures_ {0};
    qint64 connectedMs_ {0};    // 1/12: per riconoscere i collegamenti chiusi subito dal server
    qint64 bannedUntilMs_ {0};  // 1/12: «banned for N seconds» / «login delayed for N secs» del server
    int quickDrops_ {0};        // chiusure entro 20 s dal collegamento (altro programma con lo stesso nominativo?)
    void checkServerNotice (QString const& text);
    bool secretNext_ {false};   // voce 409: il server ha chiesto una password, la prossima riga e' segreta
    int promptShown_ {0};       // voce 409: byte dell'invito gia' mostrati con fragment (non si ripetono)
    bool passwordSent_ {false}; // voce 409: password salvata gia' mandata su questo collegamento
    QElapsedTimer loginTimer_;  // voce 460: dal nominativo (la password salvata risponde solo entro 60 s)
    bool savedPasswordPossible () const;
    void sendSavedPassword ();
  };
}

#endif
