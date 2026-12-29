// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 152): invio a ritmo, stop sulle credenziali rifiutate, blocchi e timer di nuovo
// tentativo; idee di «Club Log Universal Listener» di IK2JUB (licenza MIT, Copyright (c) 2026 IK2JUB), vedi
// widgets/NbmLogUpload.hpp e widgets/NbmLogUploadPolicy.hpp.
#include <QRegularExpression>
#include "widgets/NbmLogUpload.hpp"
#include "widgets/NbmKeychain.hpp"
#include "widgets/NbmLogBatchUpload.hpp"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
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
    QString serviceName (LogUpload::Service s) {return s == LogUpload::Service::Qrz ? QStringLiteral ("QRZ") : QStringLiteral ("Club Log");}
    QString oneLine (QString const& text) {return text.simplified ().left (160);}
  }

  LogUpload::LogUpload (QNetworkAccessManager * nam, QString const& queueFile, QObject * parent)
    : QObject {parent}, nam_ {nam}, queueFile_ {queueFile}
  {
    QFile f {queueFile_};
    if (f.open (QIODevice::ReadOnly | QIODevice::Text))
      for (auto const& l : QString::fromUtf8 (f.readAll ()).split ('\n', Qt::SkipEmptyParts))
        {
          if (l.startsWith ("QRZ\t")) queueQrz_ << l.mid (4);
          else if (l.startsWith ("CLUB\t")) queueClub_ << l.mid (5);
        }
    clock_.start ();
    // la coda rimasta dalla volta scorsa riparte dopo 30 s, non mentre il programma si apre
    qrz_.state.notBeforeMs = club_.state.notBeforeMs = uploadpolicy::kStartDelayMs;
    if (QStandardPaths::isTestModeEnabled () && qEnvironmentVariableIsSet ("NBM_TEST_UPLOAD_NOW"))
      qrz_.state.notBeforeMs = club_.state.notBeforeMs = 0;   // nelle prove senza i 30 s di attesa
    timer_.setSingleShot (true);
    connect (&timer_, &QTimer::timeout, this, &LogUpload::pump);
  }

  void LogUpload::setEnabled (Service s, bool on)
  {
    (s == Service::Qrz ? qrzOn_ : clubOn_) = on;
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

  void LogUpload::setMyCall (QString const& call)
  {
    if (call == myCall_) return;
    bool const first = myCall_.isEmpty ();
    myCall_ = call;
    if (first) return;
    for (auto s : {Service::Qrz, Service::ClubLog})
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
    auto const& l = s == Service::Qrz ? qrz_ : club_;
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
    return s == Service::Qrz ? QStringLiteral ("https://logbook.qrz.com") : QStringLiteral ("https://clublog.org");
  }

  QString LogUpload::url (Service s, bool batch, bool token) const
  {
    if (token) return base (s) + QStringLiteral ("/api/v1/qso");
    if (s == Service::Qrz) return base (s) + (QStandardPaths::isTestModeEnabled () ? QStringLiteral ("/qrz-api") : QStringLiteral ("/api"));
    return base (s) + (batch ? QStringLiteral ("/putlogs.php") : QStringLiteral ("/realtime.php"));
  }

  void LogUpload::saveQueue ()
  {
    QFile f {queueFile_};
    if (queueQrz_.isEmpty () && queueClub_.isEmpty ()) {f.remove (); return;}
    if (!f.open (QIODevice::WriteOnly | QIODevice::Text)) return;
    QTextStream ts {&f};
    for (auto const& r : queueQrz_) ts << "QRZ\t" << r << '\n';
    for (auto const& r : queueClub_) ts << "CLUB\t" << r << '\n';
  }

  // QSO che il servizio non vuole (400, RESULT=FAIL): fuori dalla coda ma non persi, accanto alla coda
  void LogUpload::saveRejected (Service s, QString const& record, QString const& reason)
  {
    QFile f {QFileInfo {queueFile_}.absolutePath () + QStringLiteral ("/uploads-rifiutati.adi")};
    if (!f.open (QIODevice::Append | QIODevice::Text)) return;
    QTextStream ts {&f};
    ts << (s == Service::Qrz ? "QRZ\t" : "CLUB\t") << record << '\t' << oneLine (reason) << '\n';
  }

  void LogUpload::submit (QString const& adifRecord)
  {
    auto const rec = QString {adifRecord}.replace ('\n', ' ').trimmed ();
    if (rec.isEmpty ()) return;
    if (qrzOn_) queueQrz_ << rec;
    if (clubOn_) queueClub_ << rec;
    saveQueue ();
    for (auto s : {Service::Qrz, Service::ClubLog})
      {
        if (!enabled (s)) continue;
        auto& l = lane (s);
        uploadpolicy::newQso (l.state);
        // fermo per le credenziali: riparte solo se nel portachiavi adesso ce ne sono altre
        if (l.state.stopped && l.stoppedForCredentials)
          {
            auto const c = credentials (s);
            if (c.complete && uploadpolicy::resumeOnCredentials (l.state, true, l.refusedPrint, print (c)))
              {
                LOG_INFO ("INVIO LOG " << serviceName (s).toStdString () << ": credenziali cambiate, la coda riparte");
                l.state.stopped = false;
                l.stoppedForCredentials = false;
              }
          }
      }
    pump ();
  }

  void LogUpload::retryQueued () {pump ();}

  void LogUpload::pump ()
  {
    qint64 wait = -1;
    // voce 796: col token un QSO alla volta (12 al minuto, il limite e' 60). Per i gruppi Club Log non descrive la risposta di ogni
    // QSO, e senza quella non si sa quale togliere dalla coda
    for (auto s : {Service::Qrz, Service::ClubLog})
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
              if (st.action == uploadpolicy::Action::SendBatch) sendBatch (s, c, st.count);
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
    lane (s).state.busy = true;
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
    lane (s).state.busy = true;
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
            lane (s).state.busy = false;
            lane (s).state.lastEndMs = now ();
            LOG_WARN ("INVIO LOG Club Log: token rifiutato (HTTP " << http << ") " << oneLine (text).toStdString ()
                      << ", si usano e-mail, password e chiave API");
            Q_EMIT result (serviceName (s), false, tr ("token refused, e-mail and password are used: %1").arg (oneLine (text)));
            pump ();
            return;
          }
        finish (s, 1, o, http, http ? text : reply->errorString (), false, sent, uploadpolicy::clubLogSlowMs (reply->rawHeader ("Retry-After")));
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
    lane (s).state.busy = true;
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
    switch (o)
      {
      case Outcome::Sent:
        {
          // i QSO mandati sono i primi della coda: nel frattempo se ne possono essere aggiunti solo in fondo
          int const n = std::min (count, int (q.size ()));
          q.erase (q.begin (), q.begin () + n);
          saveQueue ();
          Q_EMIT result (name, true, batch ? tr ("%1 QSOs accepted (Club Log processes them within a minute)").arg (n)
                                           : oneLine (body));
        }
        break;
      case Outcome::Rejected:
        if (!q.isEmpty ())
          {
            saveRejected (s, q.takeFirst (), body);
            saveQueue ();
          }
        LOG_WARN ("INVIO LOG " << name.toStdString () << ": QSO rifiutato, tolto dalla coda (uploads-rifiutati.adi)");
        Q_EMIT result (name, false, tr ("QSO refused, set aside in uploads-rifiutati.adi: %1").arg (oneLine (body)));
        if (l.state.tooManyRejected)
          stop (s, false, {}, tr ("%1 QSOs refused in a row, check callsign and settings (last answer: %2)")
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
        else
          stop (s, true, sentPrint, tr ("credentials refused (HTTP %1: %2)").arg (http).arg (oneLine (body)));
        break;
      case Outcome::Stop:
        if (l.state.stopped)
          stop (s, false, {}, tr ("the service asked to stop (HTTP %1: %2)").arg (http).arg (oneLine (body)));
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
