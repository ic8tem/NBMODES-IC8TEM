// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 152): invio a ritmo, stop sulle credenziali rifiutate, blocchi e timer di nuovo
// tentativo; idee di «Club Log Universal Listener» di IK2JUB (licenza MIT, Copyright (c) 2026 IK2JUB), vedi
// widgets/NbmLogUpload.hpp e widgets/NbmLogUploadPolicy.hpp.
#include <QRegularExpression>
#include "widgets/NbmLogUpload.hpp"
#include "widgets/NbmKeychain.hpp"
#include "widgets/NbmLogBatchUpload.hpp"
#include "widgets/NbmLogBook.hpp"
#include "widgets/NbmNotSent.hpp"
#include "Network/eqsl.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTextStream>
#include <QUrl>
#include <algorithm>
#include <climits>
#include "Logger.hpp"
#include "moc_NbmLogUpload.cpp"

namespace nbm
{
  namespace
  {
    using Service = LogUpload::Service;
    constexpr Service kServices[] {Service::Qrz, Service::ClubLog, Service::Eqsl};
    QString serviceName (Service s) {return LogUpload::name (s);}
    // in testa a ogni riga del file di coda e di uploads-rifiutati.adi
    QString fileTag (Service s) {return s == Service::Qrz ? QStringLiteral ("QRZ\t") : s == Service::ClubLog ? QStringLiteral ("CLUB\t") : QStringLiteral ("EQSL\t");}
    QString oneLine (QString const& text) {return text.simplified ().left (160);}
  }

  QString LogUpload::name (Service s)
  {
    return s == Service::Qrz ? QStringLiteral ("QRZ") : s == Service::ClubLog ? QStringLiteral ("Club Log") : QStringLiteral ("eQSL");
  }

  LogUpload::LogUpload (QNetworkAccessManager * nam, QString const& queueFile, QObject * parent)
    : QObject {parent}, nam_ {nam}, queueFile_ {queueFile}
  {
    QFile f {queueFile_};
    if (f.open (QIODevice::ReadOnly | QIODevice::Text))
      for (auto const& l : QString::fromUtf8 (f.readAll ()).split ('\n', Qt::SkipEmptyParts))
        {
          for (auto s : kServices) if (l.startsWith (fileTag (s))) queue (s) << l.mid (fileTag (s).size ());
        }
    clock_.start ();
    // la coda rimasta dalla volta scorsa riparte dopo 30 s, non mentre il programma si apre
    bool const testNow = QStandardPaths::isTestModeEnabled () && qEnvironmentVariableIsSet ("NBM_TEST_UPLOAD_NOW");   // nelle prove senza i 30 s di attesa
    for (auto& l : lanes_) l.state.notBeforeMs = testNow ? 0 : uploadpolicy::kStartDelayMs;
    timer_.setSingleShot (true);
    connect (&timer_, &QTimer::timeout, this, &LogUpload::pump);
  }

  void LogUpload::setEnabled (Service s, bool on)
  {
    lane (s).on = on;
    if (on)
      {
        // riacceso dall'operatore (con le credenziali appena rimesse): si riparte da uno stop
        auto& l = lane (s);
        l.state.stopped = false;
        l.stoppedForCredentials = false;
        l.state.retryAtMs = 0;
        l.state.rejectedInARow = 0;
        l.state.tooManyRejected = false;
      }
    pump ();
  }

  void LogUpload::refresh (Service s, bool on)
  {
    if (on != enabled (s)) {setEnabled (s, on); return;}
    if (on) resumeIfChanged (s);
    pump ();
  }

  // fermo per le credenziali: riparte solo se adesso ce ne sono altre
  void LogUpload::resumeIfChanged (Service s)
  {
    auto& l = lane (s);
    if (!l.state.stopped || !l.stoppedForCredentials) return;
    auto const c = credentials (s);
    if (!c.complete || !uploadpolicy::resumeOnCredentials (l.state, true, l.refusedPrint, print (c))) return;
    LOG_INFO ("INVIO LOG " << serviceName (s).toStdString () << ": credenziali cambiate, la coda riparte");
    l.state.stopped = l.state.tooManyRejected = false;
    l.state.rejectedInARow = 0;
    l.stoppedForCredentials = false;
  }

  void LogUpload::setMyCall (QString const& call)
  {
    if (call == myCall_) return;
    bool const first = myCall_.isEmpty ();
    myCall_ = call;
    if (first) return;
    for (auto s : kServices)
      {
        auto& st = lane (s).state;
        if (st.stopped && st.tooManyRejected)
          {
            LOG_INFO ("INVIO LOG " << serviceName (s).toStdString () << ": nominativo cambiato, la coda riparte");
            st.stopped = st.tooManyRejected = false;
            st.rejectedInARow = 0;
          }
      }
  }

  bool LogUpload::credentialsRefused (Service s) const
  {
    auto const& l = lane (s);
    return l.state.stopped && l.stoppedForCredentials;
  }

  LogUpload::Creds LogUpload::storedCredentials (Service s)
  {
    Creds c;
    if (QStandardPaths::isTestModeEnabled ())
      {
        // --test-mode: mai il portachiavi vero, solo credenziali finte (email|password|api|chiave QRZ)
        auto const parts = qEnvironmentVariable ("NBM_TEST_UPLOAD_CRED").split ('|');
        if (s == Service::Qrz) c.a = parts.value (3);
        else {c.a = parts.value (0); c.b = parts.value (1); c.c = parts.value (2); c.token = parts.value (4);}
      }
    else if (s == Service::Qrz) c.a = keychain::load (service (s), "api-key");
    else
      {
        c.a = keychain::load (service (s), "email");
        c.b = keychain::load (service (s), "password");
        c.c = keychain::load (service (s), "api-key");
        c.token = keychain::load (service (s), "api-token");   // lo stesso dello stato DXCC (NbmDxccOnline)
      }
    // voce 835: anche le chiavi salvate prima, con lo spazio copiato dalla pagina web
    if (s == Service::Qrz) c.a = uploadpolicy::cleanKey (c.a);
    else {c.a = c.a.trimmed (); c.c = uploadpolicy::cleanKey (c.c); c.token = uploadpolicy::cleanKey (c.token);}
    c.complete = s == Service::Qrz ? !c.a.isEmpty () : !c.token.isEmpty () || (!c.a.isEmpty () && !c.b.isEmpty () && !c.c.isEmpty ());
    return c;
  }

  // chi aveva gia' un token per lo stato DXCC puo' averlo senza il permesso di scrivere: rifiutato quello, valgono e-mail, password e
  // chiave API come prima
  LogUpload::Creds LogUpload::credentials (Service s) const
  {
    if (s == Service::Eqsl)
      {
        auto c = eqslLogin_ ? eqslLogin_ () : Creds {};
        c.complete = !c.a.isEmpty () && !c.b.isEmpty ();
        return c;
      }
    auto c = storedCredentials (s);
    if (!c.token.isEmpty () && !tokenRefused_.isEmpty () && print (c) == tokenRefused_) c.token.clear ();
    return c;
  }

  QByteArray LogUpload::print (Creds const& c)
  {
    return QCryptographicHash::hash ((c.a + '\n' + c.b + '\n' + c.c + '\n' + c.token).toUtf8 (), QCryptographicHash::Sha256);
  }

  QString LogUpload::base (Service s)
  {
    if (QStandardPaths::isTestModeEnabled ())
      {
        // --test-mode: solo un server finto locale (NBM_TEST_UPLOAD_URL, es. http://127.0.0.1:8765); senza,
        // una porta chiusa di questo PC: l'invio fallisce come senza rete, niente esce verso Club Log o QRZ
        auto base = qEnvironmentVariable ("NBM_TEST_UPLOAD_URL", QStringLiteral ("http://127.0.0.1:1"));
        QUrl const u {base};
        if (u.scheme () != QLatin1String ("http") || u.host () != QLatin1String ("127.0.0.1") || !u.userInfo ().isEmpty ()
            || !u.path ().isEmpty ())
          base = QStringLiteral ("http://127.0.0.1:1");
        return base;
      }
    return s == Service::Qrz ? QStringLiteral ("https://logbook.qrz.com")
      : s == Service::ClubLog ? QStringLiteral ("https://clublog.org") : QStringLiteral ("https://www.eqsl.cc");
  }

  QString LogUpload::url (Service s, bool batch, bool token) const
  {
    if (token) return base (s) + QStringLiteral ("/api/v1/qso");
    if (s == Service::Qrz) return base (s) + (QStandardPaths::isTestModeEnabled () ? QStringLiteral ("/qrz-api") : QStringLiteral ("/api"));
    if (s == Service::Eqsl) return base (s) + QStringLiteral ("/qslcard/importADIF.cfm");
    return base (s) + (batch ? QStringLiteral ("/putlogs.php") : QStringLiteral ("/realtime.php"));
  }

  void LogUpload::saveQueue ()
  {
    if (std::all_of (std::begin (lanes_), std::end (lanes_), [] (Lane const& l) {return l.queue.isEmpty ();})) {QFile::remove (queueFile_); return;}
    // una scrittura a meta' perderebbe le tre code insieme
    QSaveFile f {queueFile_};
    if (f.open (QIODevice::WriteOnly | QIODevice::Text))
      {
        // UTF-8 come si rilegge: il nome della posizione di eQSL puo' avere accenti
        for (auto s : kServices)
          for (int i = 0; i < queue (s).size (); ++i) f.write ((fileTag (s) + qsofix::onDisk (queue (s), lane (s).flight, i) + '\n').toUtf8 ());
        if (f.commit ()) return;
      }
    LOG_ERROR ("INVIO LOG: la coda non si scrive in " << queueFile_.toStdString ());
  }

  // QSO che il servizio non vuole (400, RESULT=FAIL): fuori dalla coda ma non persi, accanto alla coda
  bool LogUpload::saveRejected (Service s, QString const& record, QString const& reason)
  {
    // voce 941: li mostra la finestra «Non inviati», uno per QSO
    if (notsent::Store {QFileInfo {queueFile_}.absolutePath ()}.add ({{notsent::Kind (int (s)), record, oneLine (reason)}})) return true;
    LOG_ERROR ("INVIO LOG " << serviceName (s).toStdString () << ": non si scrive uploads-rifiutati.adi, il QSO resta in coda");
    return false;
  }

  void LogUpload::enqueue (Service s, QString const& record)
  {
    // eQSL: la posizione (QTH nickname) e' quella di quando il QSO e' stato fatto, non di quando parte
    // Uno rimandato da «Non inviati» ha gia' la sua
    auto const field = QStringLiteral ("APP_EQSL_QTH_NICKNAME");
    auto const nick = s == Service::Eqsl && eqslNickname_ && logbook::field (record, field).isEmpty () ? eqslNickname_ ().simplified () : QString {};
    queue (s) << (nick.isEmpty () ? record : logbook::setField (record, field, nick));
  }

  void LogUpload::resend (Service s, QStringList const& records)
  {
    if (!enabled (s)) return;
    auto already = qsofix::waiting (queue (s), lane (s).flight);
    for (auto r : records)
      {
        r = r.replace ('\n', ' ').trimmed ();
        if (r.isEmpty () || already.contains (qsofix::key (r))) continue;
        already << qsofix::key (r);
        enqueue (s, qsofix::closed (r));
      }
    saveQueue ();
    setEnabled (s, true);   // lo chiede l'operatore: si prova anche dopo uno stop
  }

  QMap<int, QSet<QString>> LogUpload::correct (qsofix::Fixes const& fixes)
  {
    QMap<int, QSet<QString>> done;
    for (auto s : kServices)
      {
        auto const keys = qsofix::replace (queue (s), lane (s).flight, fixes);
        if (!keys.isEmpty ()) done.insert (int (s), keys);
      }
    saveQueue ();   // anche la correzione di un QSO in viaggio
    return done;
  }

  // la richiesta parte coi primi «count» della coda
  void LogUpload::leave (Service s, int count)
  {
    lane (s).state.busy = true;
    lane (s).flight = {};
    lane (s).flight.count = count;
  }

  // non e' riuscita: se intanto l'operatore ha corretto quei QSO, in coda restano corretti
  bool LogUpload::landed (Service s)
  {
    if (!qsofix::land (queue (s), lane (s).flight)) return false;
    saveQueue ();
    return true;
  }

  // lo stesso QSO di nuovo, senza contare un errore
  void LogUpload::again (Service s)
  {
    landed (s);
    lane (s).state.busy = false;
    lane (s).state.lastEndMs = now ();
  }

  void LogUpload::submit (QString const& adifRecord)
  {
    auto const rec = QString {adifRecord}.replace ('\n', ' ').trimmed ();
    if (rec.isEmpty ()) return;
    for (auto s : kServices)
      {
        if (!enabled (s)) continue;
        enqueue (s, rec);
      }
    saveQueue ();
    for (auto s : kServices)
      {
        if (!enabled (s)) continue;
        auto& l = lane (s);
        uploadpolicy::newQso (l.state);
        resumeIfChanged (s);
      }
    pump ();
  }

  void LogUpload::retryQueued () {pump ();}

  void LogUpload::pump ()
  {
    qint64 wait = -1;
    // voce 796: col token un QSO alla volta (12 al minuto, il limite e' 60). Per i gruppi Club Log non descrive la risposta di ogni
    // QSO, e senza quella non si sa quale togliere dalla coda
    for (auto s : kServices)
      {
        if (!enabled (s)) continue;
        auto& l = lane (s);
        auto st = uploadpolicy::nextStep (l.state, queue (s).size (), now (), s == Service::ClubLog && !tokenInUse_);
        switch (st.action)
          {
          case uploadpolicy::Action::Idle: break;
          case uploadpolicy::Action::Wait: wait = wait < 0 ? st.waitMs : std::min (wait, st.waitMs); break;
          case uploadpolicy::Action::SendOne:
          case uploadpolicy::Action::SendBatch:
            {
              auto const c = credentials (s);
              if (!c.complete) {stop (s, true, print (c), tr ("credentials missing")); break;}
              if (s == Service::ClubLog)
                {
                  tokenInUse_ = !c.token.isEmpty ();
                  if (tokenInUse_) {sendToken (c); break;}
                }
              if (s == Service::Eqsl) sendEqsl (c);
              else if (st.action == uploadpolicy::Action::SendBatch) sendBatch (s, c, st.count);
              else sendOne (s, c);
            }
            break;
          }
      }
    // un solo timer, e solo se qualcosa aspetta: a coda vuota, fermo o con la richiesta in viaggio niente timer
    if (wait >= 0) timer_.start (int (std::min<qint64> (wait + 1, INT_MAX)));
    else timer_.stop ();
  }

  // IC8TEM-Claude (12/12, sottoprofili): il nominativo di ogni record e' il suo STATION_CALLSIGN; senza, quello di adesso
  QString LogUpload::callOf (QString const& record) const
  {
    static QRegularExpression const re {QStringLiteral ("<STATION_CALLSIGN:(\\d+)(?::[A-Za-z])?>"), QRegularExpression::CaseInsensitiveOption};
    auto const m = re.match (record);
    if (!m.hasMatch ()) return myCall_;
    auto const v = record.mid (m.capturedEnd (0), m.captured (1).toInt ()).trimmed ().toUpper ();
    return v.isEmpty () ? myCall_ : v;
  }

  void LogUpload::sendOne (Service s, Creds const& c)
  {
    auto const record = queue (s).first ();
    QList<QPair<QString, QString>> q;
    if (s == Service::Qrz)
      {
        q << qMakePair (QStringLiteral ("KEY"), c.a) << qMakePair (QStringLiteral ("ACTION"), QStringLiteral ("INSERT"))
          << qMakePair (QStringLiteral ("ADIF"), record);
      }
    else
      {
        // Club Log realtime.php: e-mail, password dell'applicazione, nominativo, record e chiave API dell'applicazione
        q << qMakePair (QStringLiteral ("email"), c.a) << qMakePair (QStringLiteral ("password"), c.b)
          << qMakePair (QStringLiteral ("callsign"), callOf (record)) << qMakePair (QStringLiteral ("adif"), record)
          << qMakePair (QStringLiteral ("api"), c.c);
      }
    QNetworkRequest req {QUrl {url (s, false)}};
    req.setHeader (QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    req.setRawHeader ("User-Agent", "NBMODES-IC8TEM");
    req.setTransferTimeout (30000);   // senza, una linea appesa lascerebbe la coda ferma per sempre
    leave (s, 1);
    auto const sent = print (c);
    auto * reply = nam_->post (req, uploadpolicy::formBody (q));
    connect (reply, &QNetworkReply::finished, this, [this, reply, s, sent] {
        reply->deleteLater ();
        auto const body = QString::fromUtf8 (reply->readAll ()).trimmed ();
        int const http = reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt ();
        auto const o = s == Service::Qrz ? uploadpolicy::qrzOutcome (http, body) : uploadpolicy::clubLogOutcome (http, body);
        finish (s, 1, o, http, http ? body : reply->errorString (), false, sent);
      });
  }

  void LogUpload::sendToken (Creds const& c)
  {
    auto const s = Service::ClubLog;
    auto record = queue (s).first ();
    auto const user = myCall_.trimmed ().isEmpty () ? callOf (record) : myCall_;
    if (user.trimmed ().isEmpty ()) {stop (s, false, {}, tr ("your callsign is missing in the Settings")); return;}
    if (!record.contains (QStringLiteral ("<EOR>"), Qt::CaseInsensitive)) record += QStringLiteral (" <EOR>");
    QNetworkRequest req {QUrl {url (s, false, true)}};
    req.setHeader (QNetworkRequest::ContentTypeHeader, "application/json");
    req.setRawHeader ("User-Agent", uploadpolicy::clubLogUserAgent (QCoreApplication::applicationVersion (), user));
    req.setRawHeader ("Accept", "application/json");
    req.setRawHeader ("Authorization", "Bearer " + c.token.toUtf8 ());
    // il token non deve seguire un rinvio verso un altro indirizzo
    req.setAttribute (QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    req.setTransferTimeout (30000);
    leave (s, 1);
    auto const sent = print (c);
    bool const other = !c.a.isEmpty () && !c.b.isEmpty () && !c.c.isEmpty ();
    QJsonObject const body {{QStringLiteral ("call"), callOf (record)}, {QStringLiteral ("adif"), record}};
    auto * reply = nam_->post (req, QJsonDocument {body}.toJson (QJsonDocument::Compact));
    connect (reply, &QNetworkReply::finished, this, [this, reply, s, sent, other] {
        reply->deleteLater ();
        auto const answer = QString::fromUtf8 (reply->readAll ()).trimmed ();
        int const http = reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt ();
        auto const text = uploadpolicy::clubLogTestToken (http, answer)
          ? tr ("this is a «Test mode» token, nothing is logged: create a normal one") : uploadpolicy::clubLogTokenText (answer);
        auto const o = uploadpolicy::clubLogTokenOutcome (http, answer);
        if (o == uploadpolicy::Outcome::CredentialsRefused && other)
          {
            tokenRefused_ = sent;
            again (s);
            LOG_WARN ("INVIO LOG Club Log: token rifiutato (HTTP " << http << ") " << oneLine (text).toStdString ()
                      << ", si usano e-mail, password e chiave API");
            Q_EMIT result (serviceName (s), false, tr ("token refused, e-mail and password are used: %1").arg (oneLine (text)));
            pump ();
            return;
          }
        finish (s, 1, o, http, http ? text : reply->errorString (), false, sent, uploadpolicy::clubLogSlowMs (reply->rawHeader ("Retry-After")));
      });
  }

  void LogUpload::sendEqsl (Creds const& c)
  {
    auto const s = Service::Eqsl;
    leave (s, 1);
    auto const sent = print (c);
    auto * reply = eqsl::post (nam_, QUrl {url (s, false)}, c.a, c.b, eqsl::adif (queue (s).first ()));
    connect (reply, &QNetworkReply::finished, this, [this, reply, s, sent, password = c.b] {
        reply->deleteLater ();
        auto const answer = QString::fromUtf8 (reply->readAll ());
        int const http = reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt ();
        auto const o = uploadpolicy::eqslOutcome (http, answer);
        auto text = http ? uploadpolicy::eqslText (answer) : reply->errorString ();
        if (password.size () > 3) text.replace (password, QStringLiteral ("***"));   // finisce nel registro e a video
        // posizione corretta nelle Impostazioni dopo che il QSO era entrato in coda: si corregge nella coda e si riprova
        if (o == uploadpolicy::Outcome::CredentialsRefused && uploadpolicy::eqslNicknameRefused (text) && !queue (s).isEmpty ())
          {
            auto const field = QStringLiteral ("APP_EQSL_QTH_NICKNAME");
            auto const refused = logbook::field (queue (s).first (), field);
            auto const nick = eqslNickname_ ? eqslNickname_ ().simplified () : QString {};
            if (nick != refused)
              {
                for (auto& r : queue (s)) if (logbook::field (r, field) == refused) r = logbook::setField (r, field, nick);
                saveQueue ();
                again (s);
                pump ();
                return;
              }
          }
        finish (s, 1, o, http, text, false, sent, uploadpolicy::clubLogSlowMs (reply->rawHeader ("Retry-After")));
      });
  }

  void LogUpload::sendBatch (Service s, Creds const& c, int count)
  {
    // un blocco solo con record dello stesso nominativo: gli altri partono al giro dopo
    auto records = queue (s).mid (0, count);
    auto const blockCall = callOf (records.value (0));
    int same = 0;
    while (same < records.size () && callOf (records[same]) == blockCall) ++same;
    records = records.mid (0, same);
    count = same;
    LOG_INFO ("INVIO LOG " << serviceName (s).toStdString () << ": blocco di " << records.size () << " QSO (putlogs.php)");
    leave (s, count);
    auto const sent = print (c);
    auto * reply = LogBatchUpload::postClubLog (nam_, QUrl {url (s, true)}, c.a, c.b, c.c, blockCall, records);
    connect (reply, &QNetworkReply::finished, this, [this, reply, s, sent, count] {
        reply->deleteLater ();
        auto const body = QString::fromUtf8 (reply->readAll ()).trimmed ();
        int const http = reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt ();
        finish (s, count, uploadpolicy::clubLogBatchOutcome (http, body), http, http ? body : reply->errorString (), true, sent);
      });
  }

  void LogUpload::finish (Service s, int count, uploadpolicy::Outcome o, int http, QString const& body, bool batch,
                          QByteArray const& sentPrint, qint64 slowMs)
  {
    using uploadpolicy::Outcome;
    auto& l = lane (s);
    auto& q = queue (s);
    auto const name = serviceName (s);
    uploadpolicy::apply (l.state, o, now (), batch, http > 0, slowMs);
    // nel registro non vanno chiavi o password: solo esito e risposta del servizio (senza i campi inviati)
    LOG_INFO ("INVIO LOG " << name.toStdString () << (batch ? " (blocco)" : "") << ": esito " << int (o) << " (HTTP " << http
              << ") " << oneLine (body).toStdString () << " - in coda " << q.size ());
    bool const corrected = o != Outcome::Sent && landed (s);
    l.flight = {};
    switch (o)
      {
      case Outcome::Sent:
        {
          // i QSO mandati sono i primi della coda: nel frattempo se ne possono essere aggiunti solo in fondo
          int const n = std::min (count, int (q.size ()));
          // voce 941: accettati, quindi fuori dall'elenco dei non inviati
          QList<notsent::Entry> sent;
          for (auto const& r : q.mid (0, n)) sent << notsent::Entry {notsent::Kind (int (s)), r, {}};
          notsent::Store {QFileInfo {queueFile_}.absolutePath ()}.remove (sent);
          q.erase (q.begin (), q.begin () + n);
          saveQueue ();
          Q_EMIT result (name, true, batch ? tr ("%1 QSOs accepted (Club Log processes them within a minute)").arg (n)
                                           : oneLine (body));
        }
        break;
      case Outcome::Rejected:
        // rifiutata la versione sbagliata, corretta mentre era in viaggio: adesso si prova quella giusta
        if (!corrected)
          {
            if (!q.isEmpty () && !saveRejected (s, q.first (), body))
              {
                Q_EMIT result (name, false, oneLine (body));   // disco pieno o file bloccato: dopo tre rifiuti la coda si ferma
                if (!l.state.tooManyRejected) break;
                stop (s, false, {}, oneLine (body));
                break;
              }
            if (!q.isEmpty ())
              {
                q.removeFirst ();
                saveQueue ();
              }
            LOG_WARN ("INVIO LOG " << name.toStdString () << ": QSO rifiutato, tolto dalla coda (uploads-rifiutati.adi)");
            Q_EMIT result (name, false, tr ("QSO refused, set aside in uploads-rifiutati.adi: %1").arg (oneLine (body)));
          }
        if (l.state.tooManyRejected)
          // eQSL: riparte quando si correggono le Impostazioni, come dice l'avviso
          stop (s, s == Service::Eqsl, s == Service::Eqsl ? sentPrint : QByteArray {}, tr ("%1 QSOs refused in a row, check callsign and settings (last answer: %2)")
                .arg (uploadpolicy::kMaxRejectedInARow).arg (oneLine (body)));
        break;
      case Outcome::SlowDown:
      case Outcome::RetryLater:
        // un solo messaggio per serie di errori, non uno ogni volta che il timer riprova
        if (l.state.attempts == 1)
          Q_EMIT result (name, false, tr ("no answer (%1), the queue retries by itself").arg (oneLine (body)));
        break;
      case Outcome::CredentialsRefused:
        // al 403 ci si ferma, mai un nuovo tentativo da solo. Se il record in testa e' di un altro nominativo (un /P senza
        // log suo in Club Log) lo si dice, cosi' l'operatore capisce e decide lui
        if (s == Service::ClubLog && !q.isEmpty ())
          stop (s, true, sentPrint, tr ("Club Log refused the QSOs of %1: check that the callsign is in your account, or the credentials (HTTP %2: %3)")
                .arg (callOf (q.first ())).arg (http).arg (oneLine (body)) + QStringLiteral (". ")
                + tr ("If you lost the token or the key, create a new token on clublog.org and enter it in «Club Log token…»"));
        else if (s == Service::Qrz)
          stop (s, true, sentPrint, tr ("QRZ refused the key (%1). Use the API key found on qrz.com in My Logbook, Settings, not the password. "
                                        "QRZ accepts uploads only with a paid XML subscription").arg (oneLine (uploadpolicy::qrzReason (body))));
        else if (s == Service::Eqsl)
          stop (s, true, sentPrint, tr ("eQSL refused the login (%1). Check user, password and QTH nickname in Settings, Advanced, eQSL.cc").arg (oneLine (body)));
        else
          stop (s, true, sentPrint, tr ("credentials refused (HTTP %1: %2)").arg (http).arg (oneLine (body)));
        break;
      case Outcome::Stop:
        if (l.state.stopped)
          stop (s, s == Service::Eqsl, s == Service::Eqsl ? sentPrint : QByteArray {}, tr ("the service asked to stop (HTTP %1: %2)").arg (http).arg (oneLine (body)));
        else
          LOG_WARN ("INVIO LOG " << name.toStdString () << ": blocco non accettato, si continua uno per uno");
        break;
      }
    pump ();
  }

  void LogUpload::stop (Service s, bool forCredentials, QByteArray const& sentPrint, QString const& detail)
  {
    auto& l = lane (s);
    l.state.stopped = true;
    l.state.busy = false;
    l.stoppedForCredentials = forCredentials;
    l.refusedPrint = sentPrint;
    LOG_WARN ("INVIO LOG " << serviceName (s).toStdString () << ": invio FERMATO, " << detail.toStdString () << " - "
              << queue (s).size () << " QSO restano in coda");
    // spento dall'operatore mentre la risposta era in viaggio: niente avviso (riaccendendo si riparte comunque)
    if (enabled (s)) Q_EMIT stopped (serviceName (s), detail);
  }
}
