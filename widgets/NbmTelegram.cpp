// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 34 seguito): vedi NbmTelegram.hpp
#include "widgets/NbmTelegram.hpp"

#include <algorithm>

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>

#include "Logger.hpp"

#include "moc_NbmTelegram.cpp"

namespace nbm
{
  TelegramSender::TelegramSender (QNetworkAccessManager * nam, QObject * parent)
    : QObject {parent}
    , nam_ {nam}
    , timer_ {new QTimer {this}}
  {
    timer_->setSingleShot (true);
    clock_.start ();
    connect (timer_, &QTimer::timeout, this, &TelegramSender::pump);
  }

  void TelegramSender::log (QString const& line) const
  {
    // il token non deve mai arrivare al registro, neanche per sbaglio
    auto const clean = redactSecrets (line, {token_});
    if (log_) log_ (clean);
    else LOG_INFO (clean.toStdString ());
  }

  bool TelegramSender::send (QString const& text)
  {
    if (!configured ())
      {
        log (QStringLiteral ("TELEGRAM: non configurato (token o chat ID mancanti), avviso non inviato"));
        return false;
      }
    if (refused_) return false;   // gia' scritto nel registro una volta, al rifiuto
    if (queue_.size () >= 5)
      {
        log (QStringLiteral ("TELEGRAM: coda piena (5), avviso scartato"));
        return false;
      }
    queue_.push_back ({token_, chat_, text, {}});
    pump ();
    return true;
  }

  void TelegramSender::test (QString const& token, QString const& chatId, QString const& text,
                             std::function<void (bool, QString)> done)
  {
    if (!telegram::validToken (token) || !telegram::validChatId (chatId))
      {
        if (done) done (false, tr ("invalid bot token or chat ID"));
        return;
      }
    // la prova passa davanti agli avvisi in coda, ma rispetta i freni e la coda di 5 (piu' clic su «Prova» non
    // devono far scartare gli avvisi veri)
    // IC8TEM-Claude (11/12, seconda revisione): una sola prova in coda alla volta, se no cinque clic svelti
    // riempivano la coda e gli avvisi veri venivano scartati
    bool const testQueued = std::any_of (queue_.begin (), queue_.end (), [] (Item const& q) {return bool (q.done);});
    if (queue_.size () >= 5 || testQueued)
      {
        if (done) done (false, tr ("queue full, try again later"));
        return;
      }
    queue_.push_front ({token.trimmed (), chatId.trimmed (), text, std::move (done)});
    pump ();
  }

  void TelegramSender::pump ()
  {
    if (busy_ || queue_.isEmpty ()) return;
    auto const now = clock_.elapsed ();
    auto const wait = limit_.wait (now);
    if (wait > 0)
      {
        if (!timer_->isActive ()) timer_->start (int (qMin<qint64> (wait, 3600 * 1000)));
        return;
      }
    auto const item = queue_.takeFirst ();
    limit_.mark (now);
    post (item);
  }

  void TelegramSender::post (Item const& item)
  {
    if (base_.trimmed ().isEmpty ())
      {
        // --test-mode senza server finto: nessuna richiesta
        log (QStringLiteral ("TELEGRAM: nessun server (modo di prova), non inviato"));
        if (item.done) item.done (false, tr ("no server in test mode"));
        QTimer::singleShot (0, this, &TelegramSender::pump);
        return;
      }
    QNetworkRequest req {telegram::sendUrl (base_, item.token)};
    req.setHeader (QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    req.setRawHeader ("User-Agent", "NBMODES-IC8TEM");
    req.setTransferTimeout (20000);
    busy_ = true;
    auto * reply = nam_->post (req, telegram::sendBody (item.chat, item.text));
    connect (reply, &QNetworkReply::finished, this, [this, reply, item] {
        reply->deleteLater ();
        busy_ = false;
        int const http = reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt ();
        auto const body = reply->readAll ();
        auto const o = QJsonDocument::fromJson (body).object ();
        bool const ok = http == 200 && o.value ("ok").toBool ();
        // IC8TEM-Claude (revisione): token revocato / bot cancellato / chat sbagliata: basta tentativi a vuoto;
        // 429: si rispetta il retry_after di Telegram
        // IC8TEM-Claude (11/12, seconda revisione): anche 400 «chat not found» (chat ID sbagliato, l'errore piu'
        // probabile): prima riprovava a ogni avviso, 30 all'ora; e una prova riuscita con gli stessi token e chat
        // toglie il fermo (bot avviato o sbloccato in Telegram dopo un 403, senza cambiare le credenziali)
        bool const sameCreds = item.token == token_ && item.chat == chat_;
        bool const badChat = http == 400 && o.value ("description").toString ().contains ("chat not found", Qt::CaseInsensitive);
        if (ok && sameCreds) refused_ = false;
        if ((http == 401 || http == 403 || http == 404 || badChat) && sameCreds && !refused_)
          {
            refused_ = true;
            QVector<Item> keep;   // gli avvisi in coda con lo stesso token fallirebbero uguale
            for (auto const& q : queue_) if (q.token != token_ || q.done) keep << q;
            queue_ = keep;
          }
        if (http == 429)
          {
            auto const ra = o.value ("parameters").toObject ().value ("retry_after").toInt ();
            limit_.notBeforeMs = clock_.elapsed () + qBound (5, ra, 3600) * 1000LL;
          }
        QString detail;
        if (ok) detail = tr ("sent");
        else if (o.contains ("description")) detail = o.value ("description").toString ().left (160);
        else if (reply->error () != QNetworkReply::NoError) detail = tr ("network error %1").arg (int (reply->error ()));
        else detail = tr ("HTTP %1").arg (http);
        detail = redactSecrets (detail, {item.token, token_});
        // nel registro: esito, HTTP e descrizione di Telegram; MAI l'URL (contiene il token) ne' errorString () di Qt
        if (ok) log (QStringLiteral ("TELEGRAM: inviato (HTTP %1)").arg (http));
        else log (QStringLiteral ("TELEGRAM: non riuscito (HTTP %1) %2").arg (http).arg (detail));
        if (item.done) item.done (ok, detail);
        Q_EMIT finished (ok, detail);
        pump ();
      });
  }
}
