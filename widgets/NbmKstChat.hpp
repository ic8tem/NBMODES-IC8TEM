// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (#8): client della chat testuale ON4KST via telnet (www.on4kst.info:23000).
// Modellato su nbm::ClusterClient: QTcpSocket, riconoscimento dei prompt di login, invio della
// password, selezione del gruppo di chat, riconnessione automatica. La password NON si salva
// nelle impostazioni (regola: credenziali solo nel portachiavi del sistema). Solo testo: non
// invia spot alla RBN. Le righe grezze vengono comunque emesse, cosi' la chat e' sempre
// visibile anche se il formato del server cambia; il parsing di messaggi e lista stazioni e'
// tollerante e tarabile.
#ifndef NBM_KST_CHAT_HPP
#define NBM_KST_CHAT_HPP

#include <QDateTime>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

class QTcpSocket;
class QTimer;

namespace nbm
{
  struct KstSettings
  {
    QString server {"www.on4kst.info:23000"};
    QString callsign;
    QString password;          // solo per la sessione (dal portachiavi)
    QString chatGroup;         // numero del gruppo di chat da selezionare dopo il login (es. "3")
    QString name;              // facoltativo: /name
    QString qth;               // facoltativo: /qth (locatore)
    QStringList startup;       // comandi inviati dopo il login (facoltativi)
    QString usersCommand {"/show users"};   // comando per farsi dare la tabella utenti (tarabile)
    bool autoReconnect {true};
  };

  struct KstMessage
  {
    QDateTime utc;
    QString from;              // nominativo di chi scrive (vuoto = riga di servizio del server)
    QString text;
    // IC8TEM-Claude (8/12, bozzetto KST approvato): nome dopo il nominativo («1056 IC8TEM Costy> ...») e destinatario
    // quando il testo comincia con «(NOMINATIVO)» (messaggio diretto di ON4KST)
    QString name;
    QString to;
  };

  struct KstUser
  {
    QString call;
    QString grid;              // locatore, se la riga lo riporta
    QString name;              // IC8TEM-Claude (8/12): il resto della riga (nome, commento)
    bool away {false};         // nominativo fra parentesi nella tabella di ON4KST = non presente
  };

  // parser tolleranti (static, per i test)
  bool parseKstMessage (QString const& line, KstMessage & out);
  bool parseKstUser (QString const& line, KstUser & out);
  // IC8TEM-Claude (8/12): riga di invito del server («1056 IC8TEM 50/70 MHz chat>»): non va mostrata
  bool isKstPrompt (QString const& line);

  class KstChat final : public QObject
  {
    Q_OBJECT
  public:
    explicit KstChat (QObject * parent = nullptr);
    void setSettings (KstSettings const&);
    KstSettings const& settings () const {return settings_;}
    void connectToChat ();
    // IC8TEM-Claude (31/12, voce 875, IC8TEM: «Ricollega da solo»): nominativo cambiato col profilo leggero. Collegati (o in
    // attesa di riprovare) si esce e si rientra col nominativo nuovo; quello che era scritto e non ancora partito si butta,
    // uscirebbe col nominativo sbagliato. A chat chiusa si cambiano solo i dati. Vero = si sta ricollegando
    bool relogin (KstSettings const&);
    void disconnectFromChat ();
    bool isConnected () const;
    void sendChat (QString const& text);     // una riga di chat
    void sendCommand (QString const& cmd);    // un comando grezzo (es. "/show users")
    void requestUsers ();                     // chiede la tabella utenti

    Q_SIGNAL void message (nbm::KstMessage const&);
    Q_SIGNAL void users (QList<nbm::KstUser> const&);
    Q_SIGNAL void userSeen (nbm::KstUser const&);   // IC8TEM-Claude (8/12): riga utente fuori dalla tabella (entrate)
    Q_SIGNAL void line (QString const&);
    Q_SIGNAL void stateChanged (QString const& state);

  private:
    void onReadyRead ();
    void onConnected ();
    void onDisconnected ();
    void openServer (QString const& hostPort);
    void flushUserTable ();
    QTcpSocket * socket_;
    QTimer * retry_;
    KstSettings settings_;
    QString current_;
    QByteArray buffer_;
    bool loggedIn_ {false};
    bool joined_ {false};       // gruppo di chat selezionato
    bool wanted_ {false};
    int session_ {0};            // voce 875: i comandi rimandati di un collegamento non valgono per quello dopo
    int failures_ {0};
    qint64 connectedMs_ {0};
    QStringList pending_;        // righe date prima del login
    QList<KstUser> userTable_;   // utenti accumulati mentre arriva la tabella
    bool inUserTable_ {false};
    QTimer * userFlush_ {nullptr};
  };
}

#endif
