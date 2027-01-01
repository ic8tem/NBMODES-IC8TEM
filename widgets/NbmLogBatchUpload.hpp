// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM - invio di un gruppo di QSO dalla finestra Log a Club Log, QRZ Logbook, eQSL e LoTW.
// IC8TEM-Claude (7/12, voce 57, IC8TEM: «Invio a Club Log, LoTW ed eQSL dalla finestra Log … ok inserisci»).
// Club Log: putlogs.php (l'interfaccia per i gruppi; realtime.php e' solo per un QSO alla volta).
// QRZ Logbook: un INSERT per QSO. eQSL: ImportADIF.cfm con EQSL_USER/EQSL_PSWD nell'intestazione.
// LoTW: TQSL da riga di comando (firma e invio con la posizione di stazione scelta).
// Credenziali solo nel portachiavi del sistema (nbm::keychain), mai nel registro.
#ifndef NBM_LOG_BATCH_UPLOAD_HPP
#define NBM_LOG_BATCH_UPLOAD_HPP

#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QPair>
#include <QString>
#include <QStringList>
#include <functional>

class QNetworkAccessManager;
class QNetworkReply;
class QUrl;
class QSettings;
class QWidget;

namespace nbm
{
  class LogBatchUpload final : public QObject
  {
    Q_OBJECT
  public:
    enum class Target {ClubLog, Qrz, Eqsl, Lotw};
    LogBatchUpload (QNetworkAccessManager * nam, QSettings * settings, QObject * parent = nullptr);
    // records: record ADIF completi (con <EOR>); dialog: finestra per chiedere le credenziali che mancano
    void upload (Target t, QStringList const& records, QString const& myCall, QWidget * dialog);
    static QString name (Target t);
    // il file ADIF da inviare (intestazione NBMODES e record); extraHeader per eQSL
    static QString adif (QStringList const& records, QString const& extraHeader = {});
    // IC8TEM-Claude (10/12, voce 152): la richiesta putlogs.php (multipart) anche per la coda dell'invio in tempo reale
    // (NbmLogUpload, a blocchi quando la coda e' lunga): url = .../putlogs.php; la risposta resta al chiamante
    static QNetworkReply * postClubLog (QNetworkAccessManager * nam, QUrl const& url, QString const& email,
                                        QString const& password, QString const& api, QString const& myCall,
                                        QStringList const& records);
    // IC8TEM-Claude (28/12, voce 797): dove sta TQSL (impostazioni, PATH, cartelle solite; vuoto se non c'e') e domanda del percorso e
    // della posizione di stazione, usate anche dall'invio automatico. askLocation: anche se c'e' gia', per confermarla
    static QString findTqsl (QSettings * settings);
    static bool askTqsl (QSettings * settings, QWidget * dialog, bool askLocation, QString * tqsl, QString * location, QString * error);
    // IC8TEM-Claude (1/1/2027, voce 942): utente e password di eQSL stanno in un posto solo, quello delle Impostazioni (NbmEqslSecret.hpp).
    // save: vero se la password e' al sicuro nel portachiavi
    using Login = QPair<QString, QString>;
    void setEqsl (std::function<Login ()> load, std::function<bool (Login const&)> save) {eqslLoad_ = load; eqslSave_ = save;}
    Q_SIGNAL void finished (QString target, bool ok, QString detail);
  private:
    QString secret (QString const& service, QString const& account, QString const& prompt, bool password, QWidget * dialog);
    void clubLogToken (QStringList const& records, QString const& myCall, QString const& token);
    void clubLog (QStringList const& records, QString const& myCall, QWidget * dialog);
    void qrz (QStringList const& records, QWidget * dialog);
    void eqsl (QStringList const& records, QWidget * dialog);
    void lotw (QStringList const& records, QWidget * dialog);
    QNetworkAccessManager * nam_;
    QSettings * settings_;
    std::function<Login ()> eqslLoad_;
    std::function<bool (Login const&)> eqslSave_;
    // voce 796: regole di Club Log per il token
    QElapsedTimer slowSince_;                // 429: si aspetta tutto il Retry-After
    qint64 slowMs_ {0};
    QHash<QByteArray, QString> refused_;     // richieste gia' rifiutate (impronta) e motivo: non si rimandano uguali
    QString tokenRefused_;
  };
}

#endif
