// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 34 seguito): scarico dello stato DXCC da Club Log, all'avvio (dopo 90 s, per non
// pesare sull'avvio dei PC vecchi) e poi ogni 6 ore, con le credenziali gia' nel portachiavi per l'invio dei QSO
// (servizio «NBMODES-IC8TEM/clublog»: email, password, api-key; facoltativo api-token per la nuova API v1).
// Risultato in nbm::clublog::current () (usato dagli avvisi ATNO / nuova banda) e in una cache su disco.
//  - con il token (cl_…): GET /api/v1/logs/<call>/dxcc-matrix, «Authorization: Bearer», User-Agent con il
//    nominativo fra parentesi come chiede Club Log;
//  - senza: GET /json_dxccchart.php con call, api, email, password (come l'invio realtime.php).
// Nel registro: esito, HTTP, numero di entita'. Mai URL, credenziali o errorString () di Qt (contiene l'URL).
// Il file e' nuovo: l'invio dei QSO (NbmLogUpload.cpp, NbmLogBatchUpload.cpp, sessione 152) non e' toccato; si
// incrociano solo nel portachiavi (stesso servizio e stessi nomi delle voci).
#ifndef NBM_CLUBLOG_DXCC_FETCH_HPP
#define NBM_CLUBLOG_DXCC_FETCH_HPP

#include <functional>

#include <QObject>
#include <QString>

#include "logbook/NbmClubLogDxcc.hpp"

class QNetworkAccessManager;
class QSettings;
class QTimer;

namespace nbm
{
  class ClubLogDxccFetch final : public QObject
  {
    Q_OBJECT
  public:
    struct Credentials
    {
      QString email, password, apiKey, token;
      bool complete () const {return !token.isEmpty () || (!email.isEmpty () && !password.isEmpty () && !apiKey.isEmpty ());}
    };
    using LogSink = std::function<void (QString const&)>;

    ClubLogDxccFetch (QNetworkAccessManager * nam, QString const& cacheFile, QObject * parent = nullptr);
    void setBaseUrl (QString const& base) {base_ = base;}
    void setCallProvider (std::function<QString ()> f) {call_ = std::move (f);}
    void setCredentialProvider (std::function<Credentials ()> f) {creds_ = std::move (f);}
    void setLogSink (LogSink sink) {log_ = std::move (sink);}
    void setStartupDelayMs (int ms) {startupDelayMs_ = ms;}
    // IC8TEM-Claude (revisione): fermo dopo 401/403 e pausa dopo gli errori salvati nel .ini (con un'impronta delle
    // credenziali, MAI le credenziali): un riavvio non rimanda una richiesta che Club Log ha gia' rifiutato
    void setStateStore (QSettings * store) {store_ = store;}
    // il mio nominativo puo' essere cambiato nelle Impostazioni: tabella e cache sono legate al nominativo
    void callMaybeChanged ();

    // acceso: carica la cache e programma lo scarico; spento: ferma il timer e svuota la tabella in memoria
    void setEnabled (bool on);
    bool enabled () const {return on_;}
    // «Scarica ora» (al massimo una volta ogni 5 minuti); false = non partito, il motivo e' in statusText ()
    bool fetchNow ();
    // credenziali cambiate: riparte anche dopo un 401/403
    void credentialsChanged ();

    QString statusText () const;
    clublog::Schedule const& schedule () const {return sched_;}
    bool busy () const {return busy_;}
    Q_SIGNAL void updated (bool ok, QString detail);

  private:
    void arm ();
    void start (bool manual);
    void loadCache ();
    bool saveCache (clublog::Chart const&);
    void log (QString const&) const;
    QString fingerprint (Credentials const&, QString const& call) const;
    void loadState ();
    void saveState ();
    QNetworkAccessManager * nam_;
    QString cacheFile_;
    QTimer * timer_;
    QString base_ {QStringLiteral ("https://clublog.org")};
    std::function<QString ()> call_;
    std::function<Credentials ()> creds_;
    LogSink log_;
    clublog::Schedule sched_;
    QSettings * store_ {nullptr};
    QString loadedCall_;         // nominativo della tabella in memoria
    QString stopFp_;             // impronta delle credenziali rifiutate (vuota = nessun fermo)
    QStringList secrets_;        // dell'ultima richiesta, per ripulire le righe del registro
    QString lastError_;
    int startupDelayMs_ {90000};
    bool on_ {false};
    bool startupPending_ {true};
    bool busy_ {false};
  };
}

#endif
