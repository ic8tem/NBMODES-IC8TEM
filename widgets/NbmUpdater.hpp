// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM: aggiornamenti silenziosi con riavvio automatico (richiesta IC8TEM 30/11 sera).
// Ogni 30 minuti chiede a GitHub le release del repository; se ce n'e' una piu' recente con il
// pacchetto di aggiornamento (.nbmpkg), lo scarica, controlla lo SHA-256 e lo prepara in una
// cartella temporanea. La finestra principale chiama applyAndRestart() solo quando non si
// trasmette: un piccolo script copia i file nella cartella di installazione e riavvia NBMODES
// con gli stessi argomenti (stessa radio). Le versioni di collaudo sono bozze: per vederle serve
// un token GitHub, tenuto solo nel portachiavi del sistema.
#ifndef NBM_UPDATER_HPP
#define NBM_UPDATER_HPP

#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>

class QNetworkAccessManager;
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

    bool enabled () const;
    void setEnabled (bool);
    QString channel () const;            // "collaudo" (anche le bozze) o "stabile"
    void setChannel (QString const&);
    QString token () const;              // dal portachiavi
    bool setToken (QString const&);      // vuoto = cancella
    QString currentVersion () const {return current_;}
    QString stagedVersion () const {return stagedVersion_;}
    QString statusText () const {return status_;}
    bool ready () const {return !stagedVersion_.isEmpty ();}

    void start ();                       // primo controllo dopo 90 s, poi ogni 30 minuti
    void checkNow (bool manual = false);
    // copia i file e riavvia; false (con il motivo in statusText) se non si puo'
    bool applyAndRestart (QStringList const& arguments);
    // da chiamare all'avvio: dice se l'ultimo aggiornamento e' riuscito
    void reportPreviousUpdate ();

    static int compareVersions (QString const& a, QString const& b);   // <0, 0, >0
    static QString suffixOf (QString const& version);                    // "-h5" o vuoto
    static bool unpack (QByteArray const& package, QString const& dir, QString * error);
    static bool installDirWritable (QString * dir = nullptr);
    static int runningInstances ();

    Q_SIGNAL void stateChanged ();
    Q_SIGNAL void updateReady (QString const& version);

  private:
    void setStatus (QString const&);
    void onReleases (QNetworkReply *);
    void onReleaseList (QByteArray const& json, bool fake);   // fake: elenco di prova, niente scaricamento
    void download (QString const& url, QString const& version, QString const& digest, int hops = 0);
    void onPackage (QNetworkReply *, QString const& version, QString const& digest);
    QString stagingRoot () const;

    QSettings * settings_;
    QString current_;
    QNetworkAccessManager * net_;
    QTimer * timer_;
    QString status_;
    QString stagedVersion_;
    QString stagedDir_;
    bool busy_ {false};
    bool manual_ {false};
  };
}

#endif
