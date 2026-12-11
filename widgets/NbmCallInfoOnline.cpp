// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 171 = 137): ricerca QRZ.com / HamQTH dell'Info nominativo (vedi NbmCallInfoOnline.hpp)
#include "widgets/NbmCallInfoOnline.hpp"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>

#include "moc_NbmCallInfoOnline.cpp"

namespace
{
  QUrl const kQrzUrl {QStringLiteral ("https://xmldata.qrz.com/xml/current/")};
  // senza risposta in 15 s la richiesta si chiude con un errore (altrimenti la ricerca resterebbe ferma)
  int const kTimeoutMs {15000};
}

namespace nbm
{
  namespace callinfo
  {
    OnlineClient::OnlineClient (QObject * parent)
      : QObject {parent}
    {
    }

    void OnlineClient::setNetwork (QNetworkAccessManager * net)
    {
      net_ = net;
    }

    // revisione (11/12): il testo di Qt per un errore HTTP contiene l'URL intero («Error transferring
    // https://www.hamqth.com/xml.php?u=…&p=… - server replied: …»): la password o la sessione HamQTH sarebbero finite
    // nel riquadro e nel registro verboso. Si toglie la parte dopo «?» da ogni forma dell'URL
    QString OnlineClient::netError (QNetworkReply * reply)
    {
      auto s = reply->errorString ();
      auto const u = reply->url ();
      auto const bare = u.toString (QUrl::RemoveQuery);
      for (auto const& form : {u.toString (), u.toString (QUrl::FullyEncoded), u.toDisplayString ()})
        if (!form.isEmpty ()) s.replace (form, bare);
      if (!u.query ().isEmpty ()) s.replace (u.query (QUrl::FullyEncoded), QStringLiteral ("…"))
                                   .replace (u.query (QUrl::FullyDecoded), QStringLiteral ("…"));
      return s;
    }

    void OnlineClient::setAccess (Online source, QString const& user, QString const& pass)
    {
      auto const u = user.trimmed ();
      if (source == source_ && u == user_ && pass == pass_) return;
      source_ = source;
      user_ = u;
      pass_ = pass;
      // credenziali nuove: sessione e risultati vecchi non valgono piu'; una risposta in volo si scarta (gen_)
      session_.clear ();
      sessionTime_ = {};
      cache_.clear ();
      retries_ = 0;
      refused_.clear ();
      ++gen_;
    }

    bool OnlineClient::cached (QString const& call, Qrz * out) const
    {
      auto const it = cache_.constFind (call.trimmed ().toUpper ());
      if (it == cache_.constEnd ()) return false;
      if (out) *out = it.value ();
      return true;
    }

    void OnlineClient::lookup (QString const& call)
    {
      auto const c = call.trimmed ().toUpper ();
      if (c.isEmpty ()) return;
      Qrz r;
      if (cached (c, &r))
        {
          pending_.clear ();
          Q_EMIT result (c, r, {});
          return;
        }
      if (source_ == Online::None)
        {
          Q_EMIT result (c, {}, tr ("not configured"));
          return;
        }
      // revisione (11/12): utente o password rifiutati da HamQTH: non si riprova a ogni nominativo (il servizio potrebbe
      // bloccare l'indirizzo); si riprova quando cambiano le credenziali (setAccess)
      if (!refused_.isEmpty ())
        {
          Q_EMIT result (c, {}, refused_);
          return;
        }
      pending_ = c;
      retries_ = 0;
      if (!busy_) send ();   // una sola richiesta alla volta: le altre partono quando questa finisce
    }

    void OnlineClient::send ()
    {
      if (pending_.isEmpty () || source_ == Online::None || busy_) return;
      if (!net_) net_ = new QNetworkAccessManager {this};
      busy_ = true;
      ++requests_;
      auto const call = pending_;
      auto const g = gen_;
      QNetworkReply * reply = nullptr;
      bool flag = false;   // QRZ: richiesta con la chiave; HamQTH: richiesta di accesso
      if (source_ == Online::Qrz)
        {
          flag = !session_.isEmpty ();
          QNetworkRequest req {kQrzUrl};
          req.setHeader (QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
          req.setRawHeader ("User-Agent", "NBMODES-IC8TEM");
          req.setTransferTimeout (kTimeoutMs);
          reply = net_->post (req, qrzBody (user_, pass_, session_, call));
        }
      else
        {
          if (!session_.isEmpty () && hamqthSessionStale (sessionTime_, QDateTime::currentDateTimeUtc ()))
            session_.clear ();
          flag = session_.isEmpty ();
          QNetworkRequest req {hamqthUrl (user_, pass_, session_, call)};
          req.setRawHeader ("User-Agent", "NBMODES-IC8TEM");
          req.setTransferTimeout (kTimeoutMs);
          reply = net_->get (req);
        }
      auto const qrz = source_ == Online::Qrz;
      connect (reply, &QNetworkReply::finished, this, [this, reply, call, flag, g, qrz] {
          reply->deleteLater ();
          if (g != gen_)
            {
              // risposta per credenziali gia' cambiate: si scarta e si cerca con quelle nuove
              busy_ = false;
              send ();
              return;
            }
          if (qrz) onQrz (reply, call, flag);
          else onHamQth (reply, call, flag);
        });
    }

    void OnlineClient::onQrz (QNetworkReply * reply, QString const& call, bool withKey)
    {
      busy_ = false;
      auto const r = parseQrz (reply->readAll ());
      if (!r.sessionKey.isEmpty ()) session_ = r.sessionKey;
      // chiave scaduta (nessuna chiave nella risposta): nuovo accesso una volta sola
      if (withKey && r.sessionKey.isEmpty () && !r.found ()) session_.clear ();
      if (withKey && session_.isEmpty () && call == pending_ && retries_ < 1)
        {
          ++retries_;
          send ();
          return;
        }
      if (r.found () || r.error.contains (QLatin1String ("not found"), Qt::CaseInsensitive)) cache_.insert (call, r);
      QString status;
      if (!r.found () && r.error.isEmpty () && reply->error () != QNetworkReply::NoError) status = netError (reply);
      done (call, r, status);
    }

    void OnlineClient::onHamQth (QNetworkReply * reply, QString const& call, bool login)
    {
      busy_ = false;
      auto const r = parseHamQth (reply->readAll ());
      bool const netErr = reply->error () != QNetworkReply::NoError;
      switch (hamqthStep (login, r))
        {
        case HamQthStep::Session:
          session_ = r.sessionKey;
          sessionTime_ = QDateTime::currentDateTimeUtc ();
          send ();   // ora la ricerca (del nominativo ancora da cercare)
          return;
        case HamQthStep::Found:
        case HamQthStep::NotFound:
          cache_.insert (call, r);
          done (call, r, {});
          return;
        case HamQthStep::Expired:
          session_.clear ();
          if (call == pending_ && retries_ < 1)
            {
              ++retries_;
              send ();   // nuovo accesso, poi di nuovo la ricerca
              return;
            }
          done (call, r, r.error);
          return;
        case HamQthStep::Failed:
          break;
        }
      // «rifiutato» solo se HamQTH lo dice; un errore di rete resta un errore di rete
      if (login && !r.error.isEmpty ())
        {
          refused_ = tr ("HamQTH access refused: %1").arg (r.error);
          done (call, {}, refused_);
          return;
        }
      QString why = r.error;
      if (why.isEmpty ()) why = netErr ? netError (reply) : tr ("no answer");
      done (call, {}, why);
    }

    void OnlineClient::done (QString const& call, Qrz const& r, QString const& status)
    {
      if (pending_ == call) pending_.clear ();
      Q_EMIT result (call, r, status);
      // nel frattempo e' stato chiesto un altro nominativo: ora tocca a lui
      if (!pending_.isEmpty () && !busy_)
        {
          Qrz c;
          if (cached (pending_, &c))
            {
              auto const p = pending_;
              pending_.clear ();
              Q_EMIT result (p, c, {});
            }
          else send ();
        }
    }
  }
}
