// SPDX-License-Identifier: GPL-3.0-or-later
#include "widgets/NbmLogUpload.hpp"
#include "widgets/NbmKeychain.hpp"
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTextStream>
#include <QUrl>
#include <QUrlQuery>
#include "Logger.hpp"
#include "moc_NbmLogUpload.cpp"

namespace nbm
{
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
  }

  void LogUpload::setEnabled (Service s, bool on) {(s == Service::Qrz ? qrzOn_ : clubOn_) = on;}

  void LogUpload::saveQueue ()
  {
    QFile f {queueFile_};
    if (queueQrz_.isEmpty () && queueClub_.isEmpty ()) {f.remove (); return;}
    if (!f.open (QIODevice::WriteOnly | QIODevice::Text)) return;
    QTextStream ts {&f};
    for (auto const& r : queueQrz_) ts << "QRZ\t" << r << '\n';
    for (auto const& r : queueClub_) ts << "CLUB\t" << r << '\n';
  }

  void LogUpload::submit (QString const& adifRecord)
  {
    auto const rec = QString {adifRecord}.replace ('\n', ' ').trimmed ();
    if (rec.isEmpty ()) return;
    if (qrzOn_) queueQrz_ << rec;
    if (clubOn_) queueClub_ << rec;
    saveQueue ();
    retryQueued ();
  }

  void LogUpload::retryQueued ()
  {
    if (qrzOn_) for (auto const& r : queueQrz_) send (Service::Qrz, r);
    if (clubOn_) for (auto const& r : queueClub_) send (Service::ClubLog, r);
  }

  void LogUpload::send (Service s, QString const& record)
  {
    auto const tag = QString::number (int (s)) + '\t' + record;
    if (inflight_.contains (tag)) return;   // gia' in viaggio
    QUrlQuery q;
    QNetworkRequest req;
    QString name;
    if (s == Service::Qrz)
      {
        auto const key = keychain::load (service (s), "api-key");
        if (key.isEmpty ()) {Q_EMIT result ("QRZ", false, tr ("API key missing")); return;}
        req.setUrl (QUrl {"https://logbook.qrz.com/api"});
        q.addQueryItem ("KEY", key);
        q.addQueryItem ("ACTION", "INSERT");
        q.addQueryItem ("ADIF", record);
        name = "QRZ";
      }
    else
      {
        // Club Log realtime.php: e-mail, password dell'applicazione, nominativo, record e chiave API dell'applicazione
        auto const email = keychain::load (service (s), "email");
        auto const pass = keychain::load (service (s), "password");
        auto const api = keychain::load (service (s), "api-key");
        if (email.isEmpty () || pass.isEmpty () || api.isEmpty ()) {Q_EMIT result ("Club Log", false, tr ("credentials missing")); return;}
        req.setUrl (QUrl {"https://clublog.org/realtime.php"});
        q.addQueryItem ("email", email);
        q.addQueryItem ("password", pass);
        q.addQueryItem ("callsign", myCall_);
        q.addQueryItem ("adif", record);
        q.addQueryItem ("api", api);
        name = "Club Log";
      }
    req.setHeader (QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    req.setRawHeader ("User-Agent", "NBMODES-IC8TEM");
    inflight_.insert (tag);
    auto * reply = nam_->post (req, q.query (QUrl::FullyEncoded).toUtf8 ());
    connect (reply, &QNetworkReply::finished, this, [this, reply, s, name, record, tag] {
        reply->deleteLater ();
        inflight_.remove (tag);
        auto const body = QString::fromUtf8 (reply->readAll ()).trimmed ();
        int const http = reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt ();
        bool ok = false;
        if (s == Service::Qrz) ok = body.contains ("RESULT=OK") || body.contains ("RESULT=REPLACE")
                                   || body.contains ("duplicate", Qt::CaseInsensitive);
        else ok = http == 200 || body.contains ("Dupe", Qt::CaseInsensitive);
        // nel registro non vanno chiavi o password: solo esito e risposta del servizio (senza i campi inviati)
        LOG_INFO ("INVIO LOG " << name.toStdString () << ": " << (ok ? "ok" : "non riuscito") << " (HTTP " << http << ") "
                  << body.left (160).toStdString ());
        if (ok)
          {
            (s == Service::Qrz ? queueQrz_ : queueClub_).removeAll (record);
            saveQueue ();
          }
        Q_EMIT result (name, ok, body.left (160));
      });
  }
}
