// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM L7 (richiesta del 2/12 07:04): invio automatico del QSO a fine collegamento a QRZ Logbook e
// Club Log (LoTW resta com'era). Credenziali solo nel portachiavi del sistema (nbm::keychain). I record che
// non partono restano in coda (file uploads-in-coda.adi accanto al log).
// IC8TEM-Claude (10/12, voce 152, IC8TEM: «prendi, cita e compila in nuova sessione»): invio piu' accorto, con tre
// idee prese da «Club Log Universal Listener» di IK2JUB (https://github.com/ik2jub/Club-Log-Universal-Listener,
// licenza MIT, Copyright (c) 2026 IK2JUB), riscritte qui (regole in widgets/NbmLogUploadPolicy.hpp):
//  1. credenziali rifiutate (403): stop, un solo avviso, la coda resta e riparte con credenziali nuove o al riavvio
//     (prima ogni QSO rimandava tutta la coda e ripeteva l'errore);
//  2. un invio alla volta con 5 s di pausa; con 20 o piu' QSO in coda Club Log riceve blocchi putlogs.php,
//     5 minuti fra due blocchi;
//  3. la coda riparte da sola con un timer (10 s ... 5 min) anche senza QSO nuovi; nessun timer a coda vuota.
// IC8TEM-Claude (28/12, voce 796): con un token di Club Log nel portachiavi si usa l'interfaccia nuova (POST /api/v1/qso), senza
// token resta tutto come prima. L'interfaccia vecchia non e' stata chiusa, ma Club Log non la da' piu' ai programmi nuovi.
// Con --test-mode niente portachiavi e niente server veri: credenziali finte e indirizzo da variabili d'ambiente.
#ifndef NBM_LOG_UPLOAD_HPP
#define NBM_LOG_UPLOAD_HPP

#include <QByteArray>
#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>

#include "widgets/NbmLogUploadPolicy.hpp"

class QNetworkAccessManager;

namespace nbm
{
  class LogUpload final : public QObject
  {
    Q_OBJECT
  public:
    enum class Service {Qrz, ClubLog};
    LogUpload (QNetworkAccessManager * nam, QString const& queueFile, QObject * parent = nullptr);
    // accendere riapre anche uno stop (l'operatore rimette le credenziali dal menu)
    void setEnabled (Service s, bool on);
    bool enabled (Service s) const {return s == Service::Qrz ? qrzOn_ : clubOn_;}
    // vero se il servizio e' fermo perche' ha rifiutato le credenziali (o mancano): il menu le richiede
    bool credentialsRefused (Service s) const;
    // un nominativo nuovo fa ripartire uno stop per troppi QSO rifiutati (spesso erano rifiutati per il nominativo)
    void setMyCall (QString const& call);
    // record ADIF di un QSO appena registrato: si mette in coda e parte appena le regole lo permettono
    void submit (QString const& adifRecord);
    void retryQueued ();
    int queued (Service s) const {return s == Service::Qrz ? queueQrz_.size () : queueClub_.size ();}
    static QString service (Service s) {return s == Service::Qrz ? "NBMODES-IC8TEM/qrz-logbook" : "NBMODES-IC8TEM/clublog";}
    Q_SIGNAL void result (QString service, bool ok, QString detail);
    // una sola volta per stop: credenziali rifiutate o servizio che chiede di fermarsi
    Q_SIGNAL void stopped (QString service, QString detail);
    // Club Log: email, password, api (o token, lo stesso dello stato DXCC: «api-token»); QRZ: chiave in a
    struct Creds {QString a, b, c, token; bool complete {false};};
    static Creds storedCredentials (Service s);   // in --test-mode solo quelle finte di NBM_TEST_UPLOAD_CRED
    static QString base (Service s);              // in --test-mode solo un server su 127.0.0.1
  private:
    struct Lane
    {
      uploadpolicy::State state;
      bool stoppedForCredentials {false};
      QByteArray refusedPrint;   // impronta (SHA-256) delle credenziali rifiutate, mai le credenziali
    };
    Lane& lane (Service s) {return s == Service::Qrz ? qrz_ : club_;}
    QStringList& queue (Service s) {return s == Service::Qrz ? queueQrz_ : queueClub_;}
    Creds credentials (Service s) const;
    static QByteArray print (Creds const& c);
    QString url (Service s, bool batch, bool token = false) const;
    qint64 now () const {return clock_.elapsed ();}
    void pump ();
    QString callOf (QString const& record) const;
    void sendOne (Service s, Creds const& c);
    void sendToken (Creds const& c);
    void sendBatch (Service s, Creds const& c, int count);
    void finish (Service s, int count, uploadpolicy::Outcome o, int http, QString const& body, bool batch,
                 QByteArray const& sentPrint, qint64 slowMs = uploadpolicy::kRetryMaxMs);
    void stop (Service s, bool forCredentials, QByteArray const& print, QString const& detail);
    void saveQueue ();
    void saveRejected (Service s, QString const& record, QString const& reason);
    QNetworkAccessManager * nam_;
    QString queueFile_;
    QStringList queueQrz_, queueClub_;
    Lane qrz_, club_;
    QString myCall_;
    bool qrzOn_ {false}, clubOn_ {false};
    bool tokenInUse_ {false};   // voce 796: letto a ogni invio
    QByteArray tokenRefused_;   // impronta di un token che non puo' mandare QSO (per esempio di sola lettura): si usa il resto
    QElapsedTimer clock_;
    QTimer timer_;   // uno solo, a scatto singolo, acceso solo con la coda non vuota
  };
}

#endif
