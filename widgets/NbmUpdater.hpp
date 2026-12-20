// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM: aggiornamenti da GitHub (richiesta IC8TEM 30/11 sera, rivisti con la voce 454 del 16/12).
// All'avvio, al massimo una volta al giorno (voce 454 seguito), chiede a GitHub, senza autenticazione, l'elenco delle release pubbliche; se ce
// n'e' una piu' recente con il pacchetto di aggiornamento della stessa architettura (.nbmpkg2), lo scarica, controlla
// lo SHA-256 e lo prepara in una cartella temporanea. Poi chiede all'operatore «Installo ora?» (mai durante la TX):
// solo dopo il si' la finestra principale chiama applyAndRestart(), a stazione ferma; un piccolo script copia i file
// nella cartella di installazione e riavvia NBMODES con gli stessi argomenti (stessa radio).
// Voce 454: niente token GitHub (quello salvato in passato si cancella), solo release ufficiali.
// Voce 454 seguito (17/12, verifica 451): il pacchetto si scarica a pezzi su file (pausa durante la TX), si verifica e
// si scompatta una volta sola in %TEMP%\NBMODES-IC8TEM-update\<versione>; agli avvii dopo basta il segno <versione>.ready.
#ifndef NBM_UPDATER_HPP
#define NBM_UPDATER_HPP

#include <QByteArray>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>

#include <atomic>
#include <functional>
#include <memory>

class QNetworkAccessManager;
class QIODevice;
class QLockFile;
class QNetworkReply;
class QSettings;
class QTimer;
class QWidget;

namespace nbm
{
  class Updater : public QObject
  {
    Q_OBJECT
  public:
    Updater (QSettings * settings, QString const& currentVersion, QObject * parent = nullptr);
    ~Updater () override;

    bool enabled () const;
    void setEnabled (bool);
    QString channel () const;            // "stabile" (build normali) o "sviluppo" (build NBM_SVILUPPO)
    void setChannel (QString const&);    // voce 454: non cambia piu' niente (canale fisso)
    QString token () const;              // voce 454: sempre vuoto, il token non si usa piu'
    bool setToken (QString const&);      // voce 454: non salva; cancella quello vecchio
    QString currentVersion () const {return current_;}
    QString stagedVersion () const {return stagedVersion_;}
    QString statusText () const {return status_;}
    // pronto da installare: pacchetto verificato E confermato dall'operatore (voce 454)
    bool ready () const {return !stagedVersion_.isEmpty () && confirmed_;}

    // voce 454 seguito (IC8TEM: «All'avvio, max 1 al giorno»): controllo 90 s dopo l'avvio solo se l'ultimo
    // controllo riuscito ha piu' di 20 ore (margine sul giorno); niente controlli periodici col programma acceso
    void start ();
    void checkNow (bool manual = false);
    // copia i file e riavvia; false (con il motivo in statusText) se non si puo'
    bool applyAndRestart (QStringList const& arguments);
    // da chiamare all'avvio: dice se l'ultimo aggiornamento e' riuscito
    void reportPreviousUpdate ();
    // voce 454 (IC8TEM: copia di riserva «Fino al primo avvio riuscito»): con la finestra principale aperta cancella
    // <installazione>\.nbm-old se l'ultimo aggiornamento e' finito bene; start () la chiama 60 s dopo l'avvio
    // installDir vuota = quella del programma (le prove passano una cartella loro)
    void dropBackupIfStartedWell (int triesLeft = 30, QString const& installDir = {});

    static int compareVersions (QString const& a, QString const& b);   // <0, 0, >0
    static QString suffixOf (QString const& version);                    // "-h5" o vuoto
    // voce 454 seguito (verifica 451 punto 5): legge il pacchetto a pezzi dal file, mai tutto in memoria;
    // ioError: errore di disco (si riprova), non pacchetto rovinato; keepGoing: aspetta durante la TX, false = uscita
    static bool unpack (QIODevice & package, QString const& dir, QString * error, bool * ioError = nullptr,
                        std::function<bool ()> const& keepGoing = {});
    static bool installDirWritable (QString * dir = nullptr);
    static int runningInstances ();

    Q_SIGNAL void stateChanged ();
    Q_SIGNAL void updateReady (QString const& version);

  private:
    void setStatus (QString const&);
    void forgetLegacyToken ();
    void onReleases (QNetworkReply *);
    void onReleaseList (QByteArray const& json, bool fake);   // fake: elenco di prova, niente scaricamento
    void download (QString const& url, QString const& version, QString const& digest, int hops = 0);
    void onDownloadData ();
    QString beginBody ();
    void onDownloadFinished (QNetworkReply *);
    void downloadFailed (QString const& why, bool keepPart = false);
    void pump ();
    void verifyAndStage (QString const& version, QString const& url, QString const& digest, bool fromCache);
    bool stageIfReady (QString const& version, QString const& digest);
    void stage (QString const& version, QString const& digest, qint64 bytes);
    void reject (QString const& version, QString const& digest, QString const& why, bool persist);
    void maybeAsk ();
    void autoCheck (bool retry);         // voce 454 seguito: controllo automatico (all'avvio o ripresa dopo un errore)
    void noteCheckOk ();                 // voce 454 seguito: data dell'ultimo controllo riuscito, in UTC
    void retryLater ();                  // dopo un errore: un tentativo fra un'ora (V2), solo se start () e' stata chiamata
    bool acquireLock ();
    void cleanStaging (QString const& keepVersion);
    QString stagingRoot () const;
    QString packagePath (QString const& version) const;
    QString stagingDir (QString const& version) const;
    QString readyPath (QString const& version) const;

    QSettings * settings_;
    QString current_;
    QNetworkAccessManager * net_;
    QTimer * timer_;                     // voce 454 seguito: solo la ripresa dopo un errore (una volta)
    bool started_ {false};
    QTimer * askTimer_;
    QTimer * pumpTimer_;                 // voce 454 seguito: legge lo scaricamento e mette in pausa durante la TX
    struct Download;
    std::unique_ptr<Download> dl_;       // scaricamento in corso, scritto a pezzi su <versione>.nbmpkg2.part
    std::unique_ptr<QLockFile> lock_;    // una sola istanza prepara l'aggiornamento alla volta
    std::shared_ptr<std::atomic<bool>> pause_ {std::make_shared<std::atomic<bool>> (false)};   // TX in corso
    std::shared_ptr<std::atomic<bool>> cancel_ {std::make_shared<std::atomic<bool>> (false)};  // programma in uscita
    bool working_ {false};               // verifica e scompattazione nel thread a parte
    QString status_;
    QString stagedVersion_;
    QString stagedDir_;
    QString stagedDigest_;
    qint64 wantSize_ {0};                // dimensione dell'allegato secondo GitHub (0 = non nota)
    QStringList rejected_;               // voce 454: pacchetti scartati in questa sessione (non si riscaricano)
    QByteArray etag_;                    // voce 454: ETag dell'ultimo elenco, per If-None-Match
    QByteArray lastList_;                // ultimo elenco ricevuto (si riusa con la risposta 304)
    QPointer<QWidget> askBox_;
    bool busy_ {false};
    bool manual_ {false};
    bool confirmed_ {false};
    bool goodStartSeen_ {false};   // voce 454: primo controllo di avvio riuscito gia' passato
    bool refused_ {false};
    bool launched_ {false};        // voce 546: script di aggiornamento gia' lanciato da questo processo
  };
}

#endif
