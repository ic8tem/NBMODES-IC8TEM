// SPDX-License-Identifier: GPL-3.0-or-later
#include "widgets/NbmLogBatchUpload.hpp"
#include "widgets/NbmKeychain.hpp"
#include "widgets/NbmLogUpload.hpp"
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
#include <QUrlQuery>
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

  void LogBatchUpload::qrz (QStringList const& records, QWidget * dialog)
  {
    auto const key = secret (LogUpload::service (LogUpload::Service::Qrz), "api-key", tr ("QRZ Logbook API key:"), true, dialog);
    if (key.isEmpty ()) {Q_EMIT finished (name (Target::Qrz), false, tr ("API key missing")); return;}
    // un INSERT per QSO, uno dopo l'altro; alla fine il conto
    auto state = std::make_shared<std::tuple<int, int, int>> (0, 0, int (records.size ()));   // ok, doppioni/errori, totale
    for (auto r : records)
      {
        r = r.trimmed ();
        if (!r.endsWith (QStringLiteral ("<EOR>"), Qt::CaseInsensitive)) r += QStringLiteral (" <EOR>");
        QUrlQuery q;
        q.addQueryItem ("KEY", key);
        q.addQueryItem ("ACTION", "INSERT");
        q.addQueryItem ("ADIF", r);
        QNetworkRequest req {QUrl {"https://logbook.qrz.com/api"}};
        req.setHeader (QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
        req.setRawHeader ("User-Agent", "NBMODES-IC8TEM");
        auto * reply = nam_->post (req, q.query (QUrl::FullyEncoded).toUtf8 ());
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
    auto const svc = QStringLiteral ("NBMODES-IC8TEM/eqsl");
    auto const user = secret (svc, "user", tr ("eQSL user (callsign):"), false, dialog);
    auto const pass = user.isEmpty () ? QString {} : secret (svc, "password", tr ("eQSL password:"), true, dialog);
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
    QUrlQuery q;
    q.addQueryItem ("ADIFData", adif (recs, field ("EQSL_USER", user) + field ("EQSL_PSWD", pass)));
    QNetworkRequest req {QUrl {"https://www.eqsl.cc/qslcard/ImportADIF.cfm"}};
    req.setHeader (QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    req.setRawHeader ("User-Agent", "NBMODES-IC8TEM");
    auto * reply = nam_->post (req, q.query (QUrl::FullyEncoded).toUtf8 ());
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

  void LogBatchUpload::lotw (QStringList const& records, QWidget * dialog)
  {
    // TQSL: percorso e posizione di stazione scelti una volta (QSettings, non sono segreti)
    auto tqsl = settings_->value ("NBM/Upload/TqslPath").toString ();
    if (tqsl.isEmpty () || !QFileInfo::exists (tqsl))
      {
        tqsl = QStandardPaths::findExecutable ("tqsl");
#ifdef Q_OS_WIN
        for (auto const& p : {QStringLiteral ("C:/Program Files (x86)/TrustedQSL/tqsl.exe"),
                              QStringLiteral ("C:/Program Files/TrustedQSL/tqsl.exe")})
          if (tqsl.isEmpty () && QFileInfo::exists (p)) tqsl = p;
#endif
        if (tqsl.isEmpty ())
          tqsl = QFileDialog::getOpenFileName (dialog, tr ("Where is TQSL (TrustedQSL)?"), QDir::homePath ());
        if (tqsl.isEmpty ()) {Q_EMIT finished (name (Target::Lotw), false, tr ("TQSL not found")); return;}
        settings_->setValue ("NBM/Upload/TqslPath", tqsl);
      }
    auto location = settings_->value ("NBM/Upload/TqslLocation").toString ();
    if (location.isEmpty ())
      {
        bool ok = false;
        location = QInputDialog::getText (dialog, tr ("LoTW"), tr ("TQSL station location name:"), QLineEdit::Normal, QString {}, &ok).trimmed ();
        if (!ok || location.isEmpty ()) {Q_EMIT finished (name (Target::Lotw), false, tr ("station location missing")); return;}
        settings_->setValue ("NBM/Upload/TqslLocation", location);
      }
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
    proc->start (tqsl, args);
  }
}
