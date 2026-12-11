// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 34 seguito, IC8TEM: «notifica sul desktop e su Telegram (… nel portachiavi del
// sistema)»): avvisi ATNO / nuova banda inviati da un bot di Telegram scelto dall'operatore.
//  - spenti di serie; token del bot SOLO nel portachiavi (mai nel .ini, mai nel registro: il token sta nell'URL
//    della richiesta, quindi nel registro non va ne' l'URL ne' il testo d'errore di Qt, che lo contiene);
//  - freni: una richiesta alla volta, almeno 3 s fra due messaggi, al massimo 30 all'ora, coda di 5 (il resto si
//    scarta con una riga nel registro). Il freno di 10 minuti per paese e banda e' gia' in NbmDxccAlert.
#ifndef NBM_TELEGRAM_HPP
#define NBM_TELEGRAM_HPP

#include <functional>

#include <QByteArray>
#include <QDateTime>
#include <QElapsedTimer>
#include <QObject>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QVector>

#include "widgets/NbmRedact.hpp"

class QNetworkAccessManager;
class QTimer;

namespace nbm
{
  namespace telegram
  {
    inline QString service () {return QStringLiteral ("NBMODES-IC8TEM/telegram");}   // portachiavi: bot-token, chat-id

    // token di BotFather: «123456789:AA…» (cifre, due punti, 30 o piu' caratteri [A-Za-z0-9_-]); niente «/» o «?»
    // che cambierebbero l'URL della richiesta
    inline bool validToken (QString const& t)
    {
      static QRegularExpression const re {QStringLiteral ("^[0-9]{5,16}:[A-Za-z0-9_-]{30,64}$")};
      return re.match (t.trimmed ()).hasMatch ();
    }

    // chat ID: numero (anche negativo per i gruppi) oppure @nome_del_canale
    inline bool validChatId (QString const& c)
    {
      static QRegularExpression const re {QStringLiteral ("^(-?[0-9]{1,20}|@[A-Za-z0-9_]{5,32})$")};
      return re.match (c.trimmed ()).hasMatch ();
    }

    // testo del messaggio: intestazione con nominativo e ora UTC, poi l'avviso (al massimo 4096 caratteri)
    inline QString compose (QString const& alert, QString const& myCall, QDateTime const& utc)
    {
      auto head = QStringLiteral ("NBMODES");
      if (!myCall.trimmed ().isEmpty ()) head += ' ' + myCall.trimmed ().toUpper ();
      head += ' ' + utc.toUTC ().toString (QStringLiteral ("yyyy-MM-dd HH:mm")) + QStringLiteral (" UTC");
      return (head + '\n' + alert.trimmed ()).left (4096);
    }

    inline QUrl sendUrl (QString const& base, QString const& token)
    {
      auto b = base.trimmed ();
      while (b.endsWith ('/')) b.chop (1);
      return QUrl {b + QStringLiteral ("/bot") + token.trimmed () + QStringLiteral ("/sendMessage")};
    }

    inline QByteArray sendBody (QString const& chatId, QString const& text)
    {
      return formEncode ({{QStringLiteral ("chat_id"), chatId.trimmed ()}, {QStringLiteral ("text"), text},
                          {QStringLiteral ("disable_web_page_preview"), QStringLiteral ("true")}});
    }

    // freno all'ora: istanti degli invii dell'ultima ora
    struct RateLimit
    {
      int perHour {30};
      qint64 minGapMs {3000};
      QVector<qint64> sent;
      qint64 notBeforeMs {0};   // 429 di Telegram: retry_after
      // ms da aspettare (0 = si puo' inviare adesso)
      qint64 wait (qint64 nowMs)
      {
        while (!sent.isEmpty () && nowMs - sent.front () >= 3600 * 1000) sent.pop_front ();
        qint64 w = 0;
        if (!sent.isEmpty ()) w = qMax<qint64> (w, sent.back () + minGapMs - nowMs);
        if (sent.size () >= perHour) w = qMax<qint64> (w, sent.front () + 3600 * 1000 - nowMs);
        w = qMax<qint64> (w, notBeforeMs - nowMs);
        return qMax<qint64> (0, w);
      }
      void mark (qint64 nowMs) {sent << nowMs;}
    };
  }

  class TelegramSender final : public QObject
  {
    Q_OBJECT
  public:
    using LogSink = std::function<void (QString const&)>;
    TelegramSender (QNetworkAccessManager * nam, QObject * parent = nullptr);
    // credenziali nuove: riparte anche dopo un 401/404 (token revocato o bot cancellato)
    void setCredentials (QString const& token, QString const& chatId)
    {
      if (token.trimmed () != token_ || chatId.trimmed () != chat_) refused_ = false;
      token_ = token.trimmed ();
      chat_ = chatId.trimmed ();
    }
    void setBaseUrl (QString const& base) {base_ = base;}
    void setLogSink (LogSink sink) {log_ = std::move (sink);}
    bool configured () const {return telegram::validToken (token_) && telegram::validChatId (chat_);}
    bool refused () const {return refused_;}
    // in coda (false = scartato: non configurato o coda piena)
    bool send (QString const& text);
    // pulsante «Prova»: con token e chat scritti nella finestra (non ancora salvati); risultato in done
    void test (QString const& token, QString const& chatId, QString const& text, std::function<void (bool, QString)> done);
    int queued () const {return queue_.size ();}
    Q_SIGNAL void finished (bool ok, QString detail);
  private:
    struct Item {QString token, chat, text; std::function<void (bool, QString)> done;};
    void pump ();
    void post (Item const&);
    void log (QString const&) const;
    QNetworkAccessManager * nam_;
    QTimer * timer_;
    QString base_ {QStringLiteral ("https://api.telegram.org")};
    QString token_, chat_;
    QVector<Item> queue_;
    bool busy_ {false};
    bool refused_ {false};       // 401/403/404: niente altri avvisi finche' non cambiano token o chat ID
    QElapsedTimer clock_;        // tempo monotono per i freni (l'orologio del PC puo' saltare)
    telegram::RateLimit limit_;
    LogSink log_;
  };
}

#endif
