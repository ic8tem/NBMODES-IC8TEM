// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (#8): finestra della chat KST.
// IC8TEM-Claude (8/12, IC8TEM: «io vorrei applicare questo bozzetto, con l'evidenziazione arancione dei messaggi verso
// di me, ed una sintesi più stretta delle righe»): disposizione del bozzetto docs/bozzetti/KST-proposta.* (sintesi di
// KstApp, DXLog KSTChat, KST4Contest, colrdx e KST2You):
// - in alto: stanza a tendina, stato, filtro per distanza, «Tutti» / «Per me» (con i non letti) / «Solo QRV in <modo>» /
//   «Nascondi lavorati»;
// - a sinistra: messaggi in tabella (UTC, Da, A, Loc, km, Messaggio) a righe strette; per me = arancione, stazione del
//   QSO = giallo, miei = grigio corsivo; le righe di servizio del server si riducono a una riga sola sopra la tabella;
// - sotto: conversazione con la stazione scelta e i pulsanti Metti in DX call, Sked?, QRV qui, Punta il rotore,
//   Aircraft scatter, Lavorato, Salta;
// - a destra: utenti collegati con ricerca (stato, nominativo, nome, loc, km, az, aereo, PSK, bande lavorate, ultimo);
// - in basso: destinatario, riga di invio, «A tutti»; il testo grezzo del telnet si apre solo dal menu ⋯.
// La finestra NON calcola distanza, aereo, PSK e bande lavorate: li passa MainWindow con setStations()/updateStation().
#ifndef NBM_KST_DIALOG_HPP
#define NBM_KST_DIALOG_HPP

#include <QDialog>
#include <QDateTime>
#include <QPair>
#include <QHash>
#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>

class QComboBox;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QTableWidget;
class QLabel;
class QTimer;

namespace nbm
{
  struct KstMessage;

  enum class KstAir {None, Now, Soon, PlanNotAlt};   // nessuno / viola / rosso / arancio

  struct KstStationRow
  {
    QString call;
    QString grid;
    QString name;
    bool away {false};
    double distanceKm {0.0};
    double azimuthDeg {0.0};
    KstAir air {KstAir::None};
    bool psk {false};
    QStringList workedBands;   // es. {"6", "2"}: bande gia' lavorate nel log
  };

  class KstDialog final : public QDialog
  {
    Q_OBJECT
  public:
    explicit KstDialog (QWidget * parent = nullptr);
    void appendMessage (nbm::KstMessage const& m);
    void setStations (QList<nbm::KstStationRow> const& rows);
    void updateStation (nbm::KstStationRow const& row);
    // IC8TEM-Claude (11/12, voce 174): righe attuali e aggiornamento di piu' righe con un solo ridisegno (le finestre
    // di Airscatter arrivano dal thread di lavoro per un lotto di locatori)
    QList<nbm::KstStationRow> stations () const {return rows_.values ();}
    void updateStations (QList<nbm::KstStationRow> const& rows);
    void setState (QString const& state, bool connected = false);
    void setRooms (QList<QPair<QString, QString>> const& rooms, QString const& current);
    // frequenza in MHz come testo («50.280»), modo («MSK144»), banda corta («6», «2», «70»), mio nominativo, DX call
    void setOperating (QString const& freqMHz, QString const& mode, QString const& band,
                       QString const& myCall, QString const& dxCall);
    void appendRaw (QString const& line);
    // IC8TEM-Claude (11/12, voce 178, proposta FSK441 17): messaggio pronto nella riga di invio, che parte solo col clic
    // dell'operatore su Invia/Invio; false (e niente cambia) se l'operatore sta gia' scrivendo qualcosa
    bool proposeText (QString const& to, QString const& text);

    Q_SIGNAL void sendText (QString const& text);        // riga di chat
    Q_SIGNAL void sendCommand (QString const& cmd);      // comando grezzo (inizia con "/")
    Q_SIGNAL void refreshUsers ();
    Q_SIGNAL void stationPicked (QString const& call, QString const& grid);   // DX call e locatore in NBMODES
    Q_SIGNAL void roomChanged (QString const& room);
    Q_SIGNAL void pointRotator (int azimuth, QString const& grid);   // voce 403: col locatore, per HOT A/B
    Q_SIGNAL void aircraftScatter (QString const& call, QString const& grid);
    Q_SIGNAL void openSettings ();
    // voce 178, proposta 17: sked riconosciuto in un messaggio della stazione scelta, accettato col clic sul pulsante
    // (dialHz 0 = frequenza non scritta, myFirst -1 = periodo non scritto)
    Q_SIGNAL void skedAccepted (QString const& call, QString const& grid, qint64 dialHz, QString const& mode, int myFirst);

  private:
    struct Msg
    {
      QDateTime utc;
      QString from, name, to, text;
    };
    enum class Filter {All, ForMe, QrvMode};
    void onSend (bool toAll);
    bool passes (Msg const& m) const;
    void addRow (Msg const& m);
    void rebuildMessages ();
    void rebuildUsers ();
    void selectStation (QString const& call);
    void refreshConversation ();
    void setRecipient (QString const& call);
    void updateBadge ();
    KstStationRow const * station (QString const& call) const;

    QComboBox * room_;
    QLabel * dot_;
    QLabel * state_;
    QComboBox * distance_;
    QPushButton * fAll_;
    QPushButton * fMe_;
    QPushButton * fQrv_;
    QPushButton * fHideWorked_;
    QLabel * service_;
    QTableWidget * messages_;
    QLabel * convTitle_;
    QPlainTextEdit * conv_;
    QList<QPushButton *> convButtons_;
    QPushButton * skedGo_ {nullptr};   // voce 178: «Sked FSK441 144.370 · io 2nd»
    qint64 skedHz_ {0};
    QString skedMode_;
    int skedFirst_ {-1};
    void refreshSkedButton ();
    QLineEdit * search_;
    QLabel * usersTitle_;
    QTableWidget * stations_;
    QPushButton * recipient_;
    QLineEdit * input_;
    QPlainTextEdit * raw_;
    QTimer * usersTimer_;

    QList<Msg> all_;
    QStringList serviceLines_;
    QHash<QString, KstStationRow> rows_;
    QHash<QString, QDateTime> lastSeen_;
    QSet<QString> worked_;    // segnati «Lavorato» in questa sessione
    QSet<QString> skipped_;   // segnati «Salta»
    Filter filter_ {Filter::All};
    int unreadForMe_ {0};
    QString selected_;
    QString to_;
    QString freq_, mode_, band_, myCall_, dxCall_;
  };
}

#endif
