// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmDxSummit.hpp"

#include <QDateTime>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QUrl>
#include <QUrlQuery>

#include <iterator>

#include "Logger.hpp"

namespace
{
  // IC8TEM-Claude (4/12, JTDX-2): nomi dei campi del modulo. "callSign" (chi fa lo spot) e
  // "dxCallSign" compaiono nelle stringhe di JTDX accanto all'indirizzo; "frequency" (kHz) e
  // "info" NON sono verificati. Se il sito li rifiuta, si cambiano solo qui.
  constexpr char const * kFieldSpotter = "callSign";
  constexpr char const * kFieldDxCall = "dxCallSign";
  constexpr char const * kFieldFrequency = "frequency";   // NON VERIFICATO
  constexpr char const * kFieldInfo = "info";             // NON VERIFICATO
  constexpr qint64 kRepeatMs = 2 * 60 * 1000;             // stesso call e banda: non prima di 2 minuti
  constexpr int kTimeoutMs = 15000;

  bool validCall (QString const& c)
  {
    static QRegularExpression const re {"^(?=.*[A-Z])(?=.*[0-9])[A-Z0-9/]{3,15}$"};
    return re.match (c).hasMatch ();
  }

  bool asciiOnly (QString const& s)
  {
    for (auto const ch : s) if (ch.unicode () < 0x20 || ch.unicode () > 0x7e) return false;
    return true;
  }
}

namespace nbm
{
  DxSummit::DxSummit (QNetworkAccessManager * nam, QObject * parent)
    : QObject {parent}
    , nam_ {nam}
  {
  }

  QString DxSummit::sendDxSummitSpot (QString const& spotter, QString const& dxCall, double kHz, QString const& info)
  {
    auto const me = spotter.trimmed ().toUpper ();
    auto const dx = dxCall.trimmed ().toUpper ();
    auto const text = info.trimmed ();
    // controlli prima di mandare qualsiasi cosa su un sito pubblico
    if (busy_) return QStringLiteral ("another spot is being sent");
    if (!validCall (me)) return QStringLiteral ("my callsign is not valid");
    if (!validCall (dx)) return QStringLiteral ("DX callsign is not valid");
    if (!(kHz > 0.)) return QStringLiteral ("frequency is not valid");
    if (text.size () > kMaxInfoLength) return QStringLiteral ("comment longer than %1 characters").arg (kMaxInfoLength);
    if (!asciiOnly (text)) return QStringLiteral ("comment must be plain ASCII");
    auto const key = dx + '|' + QString::number (qint64 (kHz / 1000.));
    auto const now = QDateTime::currentMSecsSinceEpoch ();
    if (recent_.contains (key) && now - recent_.value (key) < kRepeatMs)
      return QStringLiteral ("%1 already spotted on this band less than 2 minutes ago").arg (dx);
    for (auto it = recent_.begin (); it != recent_.end ();)   // la tabella resta piccola
      it = (now - it.value () >= kRepeatMs) ? recent_.erase (it) : std::next (it);

    auto const freq = QString::number (kHz, 'f', 1);
    // in collaudo (NBM_TEST_GUI / NBM_DXSUMMIT_DEMO) non si tocca mai la rete: solo registro
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") || qEnvironmentVariableIsSet ("NBM_DXSUMMIT_DEMO"))
      {
        LOG_INFO ("DXSummit: prova, spot NON inviato: " << me.toStdString () << " -> " << dx.toStdString ()
                  << ' ' << freq.toStdString () << ' ' << text.toStdString ());
        recent_.insert (key, now);
        Q_EMIT result (true, QStringLiteral ("test mode, nothing sent"));
        return {};
      }
    if (!nam_) return QStringLiteral ("no network");

    QUrlQuery q;
    q.addQueryItem (kFieldSpotter, me);
    q.addQueryItem (kFieldDxCall, dx);
    q.addQueryItem (kFieldFrequency, freq);
    q.addQueryItem (kFieldInfo, text);
    QNetworkRequest req {QUrl {kDxSummitSendSpotUrl}};
    req.setHeader (QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    req.setRawHeader ("User-Agent", "NBMODES-IC8TEM");
    // IC8TEM-Claude (4/12, JTDX-2): niente rinvii automatici. Su 301/302/303 Qt ripete un POST
    // come GET senza i campi: la pagina risponde 200 e sembrerebbe "spot inviato" senza esserlo.
    // Con ManualRedirectPolicy un rinvio arriva qui come 3xx e conta come NON riuscito.
    req.setAttribute (QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    req.setTransferTimeout (kTimeoutMs);
    busy_ = true;
    recent_.insert (key, now);
    LOG_INFO ("DXSummit: invio spot " << me.toStdString () << " -> " << dx.toStdString () << ' '
              << freq.toStdString () << ' ' << text.toStdString ());
    auto * reply = nam_->post (req, q.query (QUrl::FullyEncoded).toUtf8 ());
    connect (reply, &QNetworkReply::finished, this, [this, reply, key, now] {
        reply->deleteLater ();
        busy_ = false;
        int const http = reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt ();
        bool const ok = reply->error () == QNetworkReply::NoError && http >= 200 && http < 300;
        auto detail = ok ? QStringLiteral ("HTTP %1").arg (http)
                         : (reply->error () != QNetworkReply::NoError ? reply->errorString ()
                                                                      : QStringLiteral ("HTTP %1").arg (http));
        if (!ok && http >= 300 && http < 400)
          detail += QStringLiteral (", redirected to %1, nothing posted")
            .arg (reply->attribute (QNetworkRequest::RedirectionTargetAttribute).toUrl ().toString ());
        // IC8TEM-Claude (4/12, JTDX-2): se lo spot non e' arrivato, il blocco dei 2 minuti non
        // vale: si toglie la voce (solo se e' ancora la nostra) e l'operatore puo' riprovare subito.
        if (!ok && recent_.value (key, -1) == now) recent_.remove (key);
        // nel registro solo esito e inizio della risposta del sito
        LOG_INFO ("DXSummit: risposta " << (ok ? "ok" : "non riuscito") << " (HTTP " << http << ") "
                  << detail.toStdString () << ' '
                  << QString::fromUtf8 (reply->read (160)).simplified ().toStdString ());
        Q_EMIT result (ok, detail);
      });
    return {};
  }
}
