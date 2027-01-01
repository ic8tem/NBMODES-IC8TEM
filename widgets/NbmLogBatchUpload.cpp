// SPDX-License-Identifier: GPL-3.0-or-later
#include "widgets/NbmLogBatchUpload.hpp"
#include "widgets/NbmKeychain.hpp"
#include "widgets/NbmLogUpload.hpp"
#include "widgets/NbmEqslSecret.hpp"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHttpMultiPart>
#include <QInputDialog>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryFile>
#include <QUrl>
#include <memory>
#include <tuple>
#include "Logger.hpp"
#include "moc_NbmLogBatchUpload.cpp"

namespace nbm
{
  namespace
  {
    QString field (QString const& name, QString const& value)
    {
      return QStringLiteral ("<%1:%2>%3").arg (name).arg (value.toUtf8 ().size ()).arg (value);
    }
  }

  LogBatchUpload::LogBatchUpload (QNetworkAccessManager * nam, QSettings * settings, QObject * parent)
    : QObject {parent}
    , nam_ {nam}
    , settings_ {settings}
  {
  }

  QString LogBatchUpload::name (Target t)
  {
    switch (t)
      {
      case Target::ClubLog: return QStringLiteral ("Club Log");
      case Target::Qrz: return QStringLiteral ("QRZ Logbook");
      case Target::Eqsl: return QStringLiteral ("eQSL");
      case Target::Lotw: return QStringLiteral ("LoTW");
      }
    return {};
  }

  QString LogBatchUpload::adif (QStringList const& records, QString const& extraHeader)
  {
    QString out = QStringLiteral ("NBMODES-IC8TEM\n") + field ("ADIF_VER", "3.1.4") + field ("PROGRAMID", "NBMODES-IC8TEM")
      + extraHeader + QStringLiteral ("<EOH>\n");
    for (auto r : records)
      {
        r = r.trimmed ();
        if (r.isEmpty ()) continue;
        if (!r.endsWith (QStringLiteral ("<EOR>"), Qt::CaseInsensitive)) r += QStringLiteral (" <EOR>");
        out += r + '\n';
      }
    return out;
  }

  QString LogBatchUpload::secret (QString const& service, QString const& account, QString const& prompt, bool password,
                                  QWidget * dialog)
  {
    auto v = keychain::load (service, account);
    if (!v.isEmpty ()) return v;
    bool ok = false;
    v = QInputDialog::getText (dialog, tr ("Credentials (system keychain)"), prompt,
                               password ? QLineEdit::Password : QLineEdit::Normal, QString {}, &ok);
    if (!ok || v.isEmpty ()) return {};
    if (keychain::available ()) keychain::store (service, account, v);
    return v;
  }

  void LogBatchUpload::upload (Target t, QStringList const& records, QString const& myCall, QWidget * dialog)
  {
    if (records.isEmpty ()) {Q_EMIT finished (name (t), false, tr ("no QSO to send")); return;}
    LOG_INFO ("INVIO LOG a gruppo " << name (t).toStdString () << ": " << records.size () << " QSO");
    switch (t)
      {
      case Target::ClubLog: clubLog (records, myCall, dialog); break;
      case Target::Qrz: qrz (records, dialog); break;
      case Target::Eqsl: eqsl (records, dialog); break;
      case Target::Lotw: lotw (records, dialog); break;
      }
  }

  QNetworkReply * LogBatchUpload::postClubLog (QNetworkAccessManager * nam, QUrl const& url, QString const& email,
                                               QString const& password, QString const& api, QString const& myCall,
                                               QStringList const& records)
  {
    auto * multi = new QHttpMultiPart {QHttpMultiPart::FormDataType};
    auto add = [multi] (QString const& key, QByteArray const& value, QString const& file = {}) {
        QHttpPart part;
        part.setHeader (QNetworkRequest::ContentDispositionHeader,
                        file.isEmpty () ? QStringLiteral ("form-data; name=\"%1\"").arg (key)
                                        : QStringLiteral ("form-data; name=\"%1\"; filename=\"%2\"").arg (key, file));
        if (!file.isEmpty ()) part.setHeader (QNetworkRequest::ContentTypeHeader, "application/octet-stream");
        part.setBody (value);
        multi->append (part);
      };
    add ("email", email.toUtf8 ());
    add ("password", password.toUtf8 ());
    add ("callsign", myCall.toUtf8 ());
    add ("api", api.toUtf8 ());
    add ("file", adif (records).toUtf8 (), "nbmodes.adi");
    QNetworkRequest req {url};
    req.setRawHeader ("User-Agent", "NBMODES-IC8TEM");
    req.setTransferTimeout (120000);   // IC8TEM-Claude (10/12, voce 152): una linea appesa non blocca la coda
    auto * reply = nam->post (req, multi);
    multi->setParent (reply);
    return reply;
  }

  void LogBatchUpload::clubLog (QStringList const& records, QString const& myCall, QWidget * dialog)
  {
    auto const svc = LogUpload::service (LogUpload::Service::ClubLog);
    auto const stored = LogUpload::storedCredentials (LogUpload::Service::ClubLog);
    if (!stored.token.isEmpty () && tokenRefused_ != stored.token) {clubLogToken (records, myCall, stored.token); return;}
    // nelle prove mai le password vere ne' il Club Log vero
    if (QStandardPaths::isTestModeEnabled ()) {Q_EMIT finished (name (Target::ClubLog), false, tr ("credentials missing")); return;}
    auto const email = secret (svc, "email", tr ("Club Log e-mail:"), false, dialog);
    auto const pass = email.isEmpty () ? QString {} : secret (svc, "password", tr ("Club Log password:"), true, dialog);
    auto const api = pass.isEmpty () ? QString {} : secret (svc, "api-key", tr ("Club Log application API key:"), true, dialog);
    if (api.isEmpty ()) {Q_EMIT finished (name (Target::ClubLog), false, tr ("credentials missing")); return;}
    auto * reply = postClubLog (nam_, QUrl {"https://clublog.org/putlogs.php"}, email, pass, api, myCall, records);
    connect (reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater ();
        int const http = reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt ();
        auto const body = QString::fromUtf8 (reply->readAll ()).trimmed ();
        bool const ok = http == 200;
        LOG_INFO ("INVIO LOG a gruppo Club Log: HTTP " << http << " " << body.left (160).toStdString ());
        Q_EMIT finished (name (Target::ClubLog), ok, body.left (200));
      });
  }

  // IC8TEM-Claude (28/12, voce 796): lo stesso gruppo con l'interfaccia nuova: un file ADIF per il log del nominativo. Mai il campo
  // «clear», che cancellerebbe il log intero. 202 = accettato, Club Log lo elabora dopo; 409 = lo stesso file gia' mandato da poco
  void LogBatchUpload::clubLogToken (QStringList const& records, QString const& myCall, QString const& token)
  {
    auto const who = name (Target::ClubLog);
    auto const call = myCall.trimmed ().toUpper ();
    if (call.isEmpty ()) {Q_EMIT finished (who, false, tr ("callsign missing")); return;}
    if (slowSince_.isValid () && slowSince_.elapsed () < slowMs_)
      {
        Q_EMIT finished (who, false, tr ("too many uploads: wait %1 minutes and try again").arg ((slowMs_ - slowSince_.elapsed ()) / 60000 + 1));
        return;
      }
    // regola di Club Log: una richiesta rifiutata non si rimanda uguale
    auto const print = QCryptographicHash::hash ((token + '\n' + call + '\n' + records.join ('\n')).toUtf8 (), QCryptographicHash::Sha256);
    if (refused_.contains (print)) {Q_EMIT finished (who, false, refused_.value (print)); return;}
    auto * multi = new QHttpMultiPart {QHttpMultiPart::FormDataType};
    QHttpPart part;
    part.setHeader (QNetworkRequest::ContentDispositionHeader, "form-data; name=\"file\"; filename=\"nbmodes.adi\"");
    part.setHeader (QNetworkRequest::ContentTypeHeader, "application/octet-stream");
    part.setBody (adif (records).toUtf8 ());
    multi->append (part);
    // il nominativo puo' avere una barra (IC8TEM/P): nell'indirizzo va scritta %2F
    QNetworkRequest req {QUrl::fromEncoded (LogUpload::base (LogUpload::Service::ClubLog).toUtf8 () + "/api/v1/logs/" + QUrl::toPercentEncoding (call)
                                            + "/uploads")};
    req.setRawHeader ("User-Agent", uploadpolicy::clubLogUserAgent (QCoreApplication::applicationVersion (), call));
    req.setRawHeader ("Accept", "application/json");
    req.setRawHeader ("Authorization", "Bearer " + token.toUtf8 ());
    req.setAttribute (QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    req.setTransferTimeout (120000);
    auto * reply = nam_->post (req, multi);
    multi->setParent (reply);
    connect (reply, &QNetworkReply::finished, this, [this, reply, print, token] {
        reply->deleteLater ();
        int const http = reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt ();
        auto const text = uploadpolicy::clubLogTokenText (QString::fromUtf8 (reply->readAll ()).trimmed ()).left (200);
        LOG_INFO ("INVIO LOG a gruppo Club Log (token): HTTP " << http << " " << text.left (160).toStdString ());
        QString detail;
        if (http == 202) detail = tr ("file accepted, Club Log processes it within a few minutes");
        else if (http == 409) detail = tr ("the same QSOs were already sent in the last days");
        else if (http == 429)
          {
            slowMs_ = uploadpolicy::clubLogSlowMs (reply->rawHeader ("Retry-After"));
            slowSince_.start ();
            detail = tr ("too many uploads: wait %1 minutes and try again").arg ((slowMs_ + 59999) / 60000);
          }
        else detail = http ? QStringLiteral ("HTTP %1: %2").arg (http).arg (text) : reply->errorString ();
        if (http >= 400 && http < 500 && http != 429) refused_.insert (print, detail);
        // un token senza il permesso di scrivere: la prossima volta si usano e-mail, password e chiave API
        if ((http == 401 || http == 403) && !LogUpload::storedCredentials (LogUpload::Service::ClubLog).a.isEmpty ()) tokenRefused_ = token;
        Q_EMIT finished (name (Target::ClubLog), http == 202 || http == 409, detail);
      });
  }

  void LogBatchUpload::qrz (QStringList const& records, QWidget * dialog)
  {
    auto const key = uploadpolicy::cleanKey (secret (LogUpload::service (LogUpload::Service::Qrz), "api-key", tr ("QRZ Logbook API key:"), true, dialog));
    if (key.isEmpty ()) {Q_EMIT finished (name (Target::Qrz), false, tr ("API key missing")); return;}
    // un INSERT per QSO, uno dopo l'altro; alla fine il conto
    auto state = std::make_shared<std::tuple<int, int, int>> (0, 0, int (records.size ()));   // ok, doppioni/errori, totale
    for (auto r : records)
      {
        r = r.trimmed ();
        if (!r.endsWith (QStringLiteral ("<EOR>"), Qt::CaseInsensitive)) r += QStringLiteral (" <EOR>");
        QNetworkRequest req {QUrl {"https://logbook.qrz.com/api"}};
        req.setHeader (QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
        req.setRawHeader ("User-Agent", "NBMODES-IC8TEM");
        auto * reply = nam_->post (req, uploadpolicy::formBody ({{"KEY", key}, {"ACTION", "INSERT"}, {"ADIF", r}}));   // voce 835
        connect (reply, &QNetworkReply::finished, this, [this, reply, state] {
            reply->deleteLater ();
            auto const body = QString::fromUtf8 (reply->readAll ());
            bool const ok = body.contains ("RESULT=OK") || body.contains ("RESULT=REPLACE");
            if (ok) ++std::get<0> (*state); else ++std::get<1> (*state);
            if (std::get<0> (*state) + std::get<1> (*state) == std::get<2> (*state))
              {
                LOG_INFO ("INVIO LOG a gruppo QRZ: " << std::get<0> (*state) << " inseriti, " << std::get<1> (*state) << " no");
                Q_EMIT finished (name (Target::Qrz), std::get<0> (*state) > 0,
                                 tr ("%1 QSOs added, %2 refused or already present").arg (std::get<0> (*state)).arg (std::get<1> (*state)));
              }
          });
      }
  }

  void LogBatchUpload::eqsl (QStringList const& records, QWidget * dialog)
  {
    auto const stored = eqslLoad_ ? eqslLoad_ () : Login {};
    auto login = stored;
    // fino alla 1.18 l'invio a mano teneva le sue in «user» e «password»: si spostano la prima volta che servono
    auto const old = QStringLiteral ("NBMODES-IC8TEM/eqsl") + (QStandardPaths::isTestModeEnabled () ? QStringLiteral ("-test") : QString {});
    if (login.second.isEmpty ()) login = eqslsecret::adopt (login, {keychain::load (old, "user"), keychain::load (old, "password")});
    bool const adopted = login != stored;
    auto const ask = [dialog] (QString const& prompt, bool password) {
        bool ok = false;
        auto const v = QInputDialog::getText (dialog, tr ("Credentials (system keychain)"), prompt,
                                              password ? QLineEdit::Password : QLineEdit::Normal, QString {}, &ok);
        return ok ? v : QString {};
      };
    if (login.first.isEmpty ()) login.first = ask (tr ("eQSL user (callsign):"), false).trimmed ();
    if (!login.first.isEmpty () && login.second.isEmpty ()) login.second = ask (tr ("eQSL password:"), true);
    auto const& user = login.first;
    auto const& pass = login.second;
    if (!pass.isEmpty () && login != stored && eqslSave_ && eqslSave_ (login) && adopted && !eqslsecret::othersNeed (*settings_, user))
      for (char const * account : {"user", "password"}) keychain::remove (old, account);
    if (pass.isEmpty ()) {Q_EMIT finished (name (Target::Eqsl), false, tr ("credentials missing")); return;}
    // il nome della posizione (QTH nickname) serve solo a chi ne ha piu' d'una: facoltativo
    // IC8TEM-Claude (20/12, voce 526): lo stesso «QTH Nickname» di Impostazioni › Avanzate › eQSL; la vecchia chiave
    // NBM/Upload/EqslQth (mai scritta dal programma) resta solo come ripiego per chi l'ha messa a mano nel .ini
    auto nick = settings_->value ("Configuration/EQSLNick").toString ().trimmed ();
    if (nick.isEmpty ()) nick = settings_->value ("NBM/Upload/EqslQth").toString ().trimmed ();
    QStringList recs;
    for (auto r : records)
      {
        r = r.trimmed ();
        if (!nick.isEmpty () && !r.contains ("APP_EQSL_QTH_NICKNAME", Qt::CaseInsensitive))
          r.replace (QStringLiteral ("<EOR>"), field ("APP_EQSL_QTH_NICKNAME", nick) + QStringLiteral ("<EOR>"), Qt::CaseInsensitive);
        recs << r;
      }
    QNetworkRequest req {QUrl {LogUpload::base (LogUpload::Service::Eqsl) + QStringLiteral ("/qslcard/ImportADIF.cfm")}};
    req.setHeader (QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    req.setRawHeader ("User-Agent", "NBMODES-IC8TEM");
    auto * reply = nam_->post (req, uploadpolicy::formBody ({{"ADIFData", adif (recs, field ("EQSL_USER", user) + field ("EQSL_PSWD", pass))}}));
    connect (reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater ();
        int const http = reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt ();
        // la risposta e' una pagina: si tiene il testo dopo «Result:» o il primo errore
        auto body = QString::fromUtf8 (reply->readAll ());
        body.remove (QRegularExpression {"<[^>]*>"});
        body = body.simplified ();
        int const at = body.indexOf ("Result:", 0, Qt::CaseInsensitive);
        int const err = body.indexOf ("Error", 0, Qt::CaseInsensitive);
        QString const detail = at >= 0 ? body.mid (at, 160) : err >= 0 ? body.mid (err, 160) : body.left (160);
        bool const ok = http == 200 && at >= 0 && err < 0;
        LOG_INFO ("INVIO LOG a gruppo eQSL: HTTP " << http << " " << detail.toStdString ());
        Q_EMIT finished (name (Target::Eqsl), ok, detail);
      });
  }

  QString LogBatchUpload::findTqsl (QSettings * settings)
  {
    auto tqsl = settings->value ("NBM/Upload/TqslPath").toString ();
    if (!tqsl.isEmpty () && QFileInfo::exists (tqsl)) return tqsl;
    tqsl = QStandardPaths::findExecutable ("tqsl");
#ifdef Q_OS_WIN
    for (auto const& p : {QStringLiteral ("C:/Program Files (x86)/TrustedQSL/tqsl.exe"),
                          QStringLiteral ("C:/Program Files/TrustedQSL/tqsl.exe")})
      if (tqsl.isEmpty () && QFileInfo::exists (p)) tqsl = p;
#endif
    return tqsl;
  }

  // TQSL: percorso e posizione di stazione scelti una volta (QSettings, non sono segreti)
  bool LogBatchUpload::askTqsl (QSettings * settings, QWidget * dialog, bool askLocation, QString * tqsl, QString * location, QString * error)
  {
    *tqsl = findTqsl (settings);
    if (tqsl->isEmpty ()) *tqsl = QFileDialog::getOpenFileName (dialog, tr ("Where is TQSL (TrustedQSL)?"), QDir::homePath ());
    if (tqsl->isEmpty ()) {*error = tr ("TQSL not found"); return false;}
    settings->setValue ("NBM/Upload/TqslPath", *tqsl);
    *location = settings->value ("NBM/Upload/TqslLocation").toString ();
    if (askLocation || location->isEmpty ())
      {
        bool ok = false;
        *location = QInputDialog::getText (dialog, tr ("LoTW"), tr ("TQSL station location name:"), QLineEdit::Normal, *location, &ok).trimmed ();
        if (!ok || location->isEmpty ()) {*error = tr ("station location missing"); return false;}
        settings->setValue ("NBM/Upload/TqslLocation", *location);
      }
    return true;
  }

  void LogBatchUpload::lotw (QStringList const& records, QWidget * dialog)
  {
    QString tqsl, location, error;
    if (!askTqsl (settings_, dialog, false, &tqsl, &location, &error)) {Q_EMIT finished (name (Target::Lotw), false, error); return;}
    auto * file = new QTemporaryFile {QDir::temp ().absoluteFilePath ("nbmodes-lotw-XXXXXX.adi"), this};
    if (!file->open ()) {Q_EMIT finished (name (Target::Lotw), false, tr ("cannot write the temporary file")); return;}
    file->write (adif (records).toUtf8 ());
    file->flush ();
    auto * proc = new QProcess {this};
    proc->setProcessChannelMode (QProcess::MergedChannels);
    // -q silenzioso, -l posizione, -a compliant (salta i QSO gia' inviati), -u invia, -d niente finestre, -x esce
    QStringList const args {"-q", "-l", location, "-a", "compliant", "-u", "-d", "-x", file->fileName ()};
    connect (proc, QOverload<int, QProcess::ExitStatus>::of (&QProcess::finished), this,
             [this, proc, file] (int code, QProcess::ExitStatus status) {
        auto const out = QString::fromLocal8Bit (proc->readAll ()).simplified ();
        proc->deleteLater ();
        file->deleteLater ();
        // TQSL: 0 = firmato e inviato, 8 = tutti gia' inviati, 9 = alcuni gia' inviati (saltati), altri = errori
        bool const ok = status == QProcess::NormalExit && (code == 0 || code == 8 || code == 9);
        LOG_INFO ("INVIO LOG a gruppo LoTW (TQSL): codice " << code << " " << out.left (200).toStdString ());
        Q_EMIT finished (name (Target::Lotw), ok, ok ? (code == 8 ? tr ("all QSOs were already on LoTW") : code == 9 ? tr ("sent (some QSOs were already on LoTW)") : tr ("signed and sent"))
                                                     : tr ("TQSL error %1: %2").arg (code).arg (out.left (160)));
      });
    // voce 797: TQSL che non parte non manda mai «finished»: l'invio restava senza risposta
    connect (proc, &QProcess::errorOccurred, this, [this, proc, file] (QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart) return;
        auto const why = proc->errorString ();
        proc->deleteLater ();
        file->deleteLater ();
        LOG_WARN ("INVIO LOG a gruppo LoTW (TQSL): non parte, " << why.toStdString ());
        Q_EMIT finished (name (Target::Lotw), false, why);
      });
    proc->start (tqsl, args);
  }
}
