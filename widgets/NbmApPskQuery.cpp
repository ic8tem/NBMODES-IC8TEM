// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (5/12, filtro a priori): richiesta PSKReporter per banda (vedi NbmApPskQuery.hpp)
#include "NbmApPskQuery.hpp"

#include <QDateTime>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>

#include "Logger.hpp"
#include "qt_helpers.hpp"
#include "NbmPskHeard.hpp"

namespace nbm
{
  ApPskQuery::ApPskQuery (QNetworkAccessManager * nam, QObject * parent)
    : QObject {parent}
    , nam_ {nam}
    , timeout_ {new QTimer {this}}
  {
    timeout_->setSingleShot (true);
    timeout_->setInterval (30 * 1000);
    connect (timeout_, &QTimer::timeout, this, [this] {
        if (reply_) {st_.lastError = QStringLiteral ("tempo scaduto (30 s)"); reply_->abort ();}
      });
  }

  QString ApPskQuery::bandKey (qint64 dialHz, QString const& mode)
  {
    return mode + ' ' + QString::number (dialHz / 1000);   // al kHz: un ritocco della dial non cambia elenco
  }

  bool ApPskQuery::isPartial (bool tooBig, int reports, int coverS)
  {
    return apPskAnswerPartial (tooBig, reports, coverS);
  }

  qint64 ApPskQuery::nextAllowedMs () const
  {
    qint64 next = st_.lastQueryMs ? st_.lastQueryMs + intervalMs_ : 0;
    // IC8TEM-Claude (5/12, filtro a priori): limite condiviso con C8 (chi mi riceve), #9 (validazione) e «Chi mi
    // sente»; revisione: 5 minuti di silenzio di tutto il programma e il rallentamento comune dopo un 429/503
    if (auto const other = pskLastRequestMs ()) next = qMax (next, other + kSharedGapMs);
    next = qMax (next, pskBackoffUntilMs ());
    return next;
  }

  ApPskStatus ApPskQuery::status () const
  {
    auto s = st_;
    s.nextAllowedMs = nextAllowedMs ();
    s.busy = !reply_.isNull ();
    return s;
  }

  bool ApPskQuery::requestIfAllowed (qint64 dialHz, QString const& mode, QString const& band, qint64 nowMs)
  {
    if (!nam_ || reply_ || dialHz <= 0 || mode.isEmpty ()) return false;
    if (nowMs < nextAllowedMs ()) return false;
    QUrl url {QStringLiteral ("https://retrieve.pskreporter.info/query")};
    QUrlQuery q;
    q.addQueryItem (QStringLiteral ("frange"), QStringLiteral ("%1-%2").arg (dialHz).arg (dialHz + 5000));
    q.addQueryItem (QStringLiteral ("mode"), mode);
    q.addQueryItem (QStringLiteral ("flowStartSeconds"), QStringLiteral ("-300"));
    q.addQueryItem (QStringLiteral ("rronly"), QStringLiteral ("1"));
    q.addQueryItem (QStringLiteral ("noactive"), QStringLiteral ("1"));
    url.setQuery (q);
    QNetworkRequest req {url};
    req.setHeader (QNetworkRequest::UserAgentHeader, QStringLiteral ("NBMODES"));
    req.setAttribute (QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    parser_.reset ();
    bytes_ = 0;
    tooBig_ = false;
    pendingBand_ = band;
    st_.lastQueryMs = nowMs;
    st_.lastError.clear ();
    ++st_.queries;
    pskNoteRequest (nowMs);
    reply_ = nam_->get (req);
    LOG_INFO ("AP-filtro: richiesta a PSKReporter per " << band << " (" << dialHz << "-" << dialHz + 5000
              << " Hz, ultimi 5 minuti)");
    connect (reply_.data (), &QNetworkReply::readyRead, this, [this] {
        if (!reply_) return;
        auto const chunk = reply_->readAll ();
        bytes_ += chunk.size ();
        if (bytes_ > kMaxBytes)
          {
            tooBig_ = true;             // si tiene la parte gia' letta
            reply_->abort ();
            return;
          }
        parser_.feed (chunk);
      });
    connect (reply_.data (), &QNetworkReply::finished, this, [this] {done (false);});
    timeout_->start ();
    return true;
  }

  void ApPskQuery::done (bool)
  {
    timeout_->stop ();
    auto * r = reply_.data ();
    if (!r) return;
    reply_.clear ();
    r->deleteLater ();
    qint64 const queryMs = st_.lastQueryMs;
    int const http = r->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt ();
    if (!tooBig_ && r->error () == QNetworkReply::NoError) parser_.feed (r->readAll ());
    parser_.finish ();
    if (tooBig_ || (r->error () == QNetworkReply::NoError && parser_.ok ()))
      {
        intervalMs_ = kMinIntervalMs;
        pskNoteAnswerOk ();
        st_.lastOkMs = queryMs;
        st_.setSize = parser_.senders ().size ();
        st_.reports = parser_.reports ();
        // IC8TEM-Claude (5/12, filtro a priori, revisione): copertura misurata dall'"adesso" del server
        // (maxFlowStartSeconds) al rapporto piu' vecchio: sulle bande affollate il server da' ~1500 rapporti che
        // coprono solo 1-2 minuti, e allora chi manca non e' "non attivo"
        qint64 const top = parser_.maxFlowS () > 0 ? parser_.maxFlowS () : parser_.newestFlowS ();
        st_.coverageS = top > parser_.oldestFlowS () && parser_.oldestFlowS () > 0 ? int (top - parser_.oldestFlowS ()) : 0;
        st_.truncated = tooBig_;
        st_.partial = isPartial (tooBig_, st_.reports, st_.coverageS);
        st_.band = pendingBand_;
        LOG_INFO ("AP-filtro: PSKReporter ha risposto per " << pendingBand_ << ": " << st_.reports << " rapporti, "
                  << st_.setSize << " nominativi, " << st_.coverageS << " s coperti" << (tooBig_ ? " (risposta tagliata a 4 MB)" : "")
                  << (st_.partial ? ", elenco PARZIALE: chi manca non si considera inattivo" : ""));
        Q_EMIT answered (parser_.senders (), pendingBand_, queryMs, !st_.partial, st_.partial ? st_.coverageS : 300);
        return;
      }
    ++st_.errors;
    if (http == 429 || http == 503)
      {
        pskNoteRateLimited (QDateTime::currentMSecsSinceEpoch ());
        intervalMs_ = qMin (intervalMs_ * 2, kMaxIntervalMs);
        st_.lastError = QStringLiteral ("troppe richieste (HTTP %1), prossima fra %2 minuti").arg (http).arg (intervalMs_ / 60000);
      }
    else if (st_.lastError.isEmpty ())
      st_.lastError = r->error () != QNetworkReply::NoError ? r->errorString ().left (100)
        : QStringLiteral ("risposta non valida: ") + parser_.errorText ();
    LOG_WARN ("AP-filtro: PSKReporter non disponibile (" << st_.lastError << ")");
    Q_EMIT failed (st_.lastError, queryMs);
  }
}
