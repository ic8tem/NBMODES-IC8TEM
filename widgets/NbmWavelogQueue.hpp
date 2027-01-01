// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 203, idea da wavelog/WaveLogGate: i QSO arrivano a Wavelog anche quando la rete o il
// server mancano per un po'): coda persistente per l'invio dei QSO a Wavelog/Cloudlog. L'invio vero resta quello di
// Network/Cloudlog.cpp (API v1 e v2, profilo di stazione, prova con «Test»); qui si aggiunge solo:
//  - un QSO alla volta, e quelli non partiti restano nel file wavelog-in-coda.adi (sopravvivono alla chiusura);
//  - nuovo tentativo dopo 2, 4, 8 ... fino a 30 minuti, e a ogni QSO nuovo;
//  - niente finestra modale a ogni errore (la Multi Answer non si ferma): barra di stato e registro verboso;
//  - la chiave API non finisce mai nei messaggi (redact).
// Quando la sessione 152 avra' unito «invio uno per uno» in NbmLogUpload.cpp, questa coda diventa
// nbm::LogUpload::Service::Wavelog (stesso file di coda, stesse regole di nuovo tentativo).
#ifndef NBM_WAVELOG_QUEUE_HPP
#define NBM_WAVELOG_QUEUE_HPP

#include <functional>
#include <QByteArray>
#include <QObject>
#include <QString>
#include <QStringList>
#include "Network/Cloudlog.hpp"
#include "widgets/NbmQsoFix.hpp"

class QTimer;
class CloudlogConfiguration;

namespace nbm
{
  namespace wavelog
  {
    enum class Outcome {Done, Drop, Retry};

    // Cosa fare del QSO in testa alla coda dopo la risposta del server.
    //  - Success: fatto;
    //  - Rejected (il server ha letto il QSO e l'ha rifiutato, es. doppione o ADIF non valido): si scarta, riprovare
    //    non cambierebbe nulla e bloccherebbe la coda;
    //  - rete giu', risposta strana, 401/403/404 (chiave o URL da correggere), 408, 429, 5xx: si riprova;
    //  - altri errori HTTP 4xx: richiesta sbagliata, si scarta;
    //  - risposta 2xx strana (es. Wavelog v2 «parsed 1, imported 0», o un avviso PHP prima del JSON): il server l'ha
    //    letta; dopo kMaxOddReplies tentativi dello stesso QSO si scarta, altrimenti fermerebbe tutti quelli dopo.
    //    oddTries = risposte strane gia' avute per questo QSO, compresa questa.
    constexpr int kMaxOddReplies = 3;
    inline Outcome outcome (Cloudlog::UploadStatus status, int http, int oddTries = 1)
    {
      switch (status)
        {
        case Cloudlog::UploadStatus::Success: return Outcome::Done;
        case Cloudlog::UploadStatus::Rejected: return Outcome::Drop;
        case Cloudlog::UploadStatus::NetworkError: return Outcome::Retry;
        case Cloudlog::UploadStatus::UnexpectedResponse:
          return http >= 200 && http < 300 && oddTries >= kMaxOddReplies ? Outcome::Drop : Outcome::Retry;
        case Cloudlog::UploadStatus::HttpError:
          if (http <= 0 || http == 401 || http == 403 || http == 404 || http == 408 || http == 429 || http >= 500)
            return Outcome::Retry;
          return Outcome::Drop;
        }
      return Outcome::Retry;
    }

    // Toglie la chiave API (e le sue prime 8 lettere, che qualche server ripete) da un testo destinato a log o schermo.
    inline QString redact (QString text, QString const& key)
    {
      auto const k = key.trimmed ();
      if (k.size () >= 4)
        {
          text.replace (k, QStringLiteral ("***"), Qt::CaseInsensitive);
          if (k.size () > 8) text.replace (k.left (8), QStringLiteral ("***"), Qt::CaseInsensitive);
        }
      return text;
    }

    // Un QSO ADIF su una riga sola (una riga per QSO nel file di coda). Gli a capo interni diventano spazi (stessa
    // lunghezza: i campi <nome:N> restano giusti); in fondo si tolgono solo gli a capo, non gli spazi, che possono
    // far parte dell'ultimo campo (es. STX_STRING «1A EMA »); all'inizio si tolgono gli spazi fuori dai campi.
    inline QString oneLine (QByteArray const& adif)
    {
      auto s = QString::fromUtf8 (adif);
      while (s.endsWith (QLatin1Char ('\n')) || s.endsWith (QLatin1Char ('\r'))) s.chop (1);
      s.replace (QLatin1Char ('\r'), QLatin1Char (' ')).replace (QLatin1Char ('\n'), QLatin1Char (' '));
      int i = 0;
      while (i < s.size () && s.at (i).isSpace ()) ++i;
      return s.mid (i);
    }

    // Attesa prima del tentativo n (0 = primo nuovo tentativo): 2, 4, 8, 16, 30, 30 ... minuti.
    inline int retryDelayMs (int n)
    {
      int minutes = 2;
      for (int i = 0; i < n && minutes < 30; ++i) minutes *= 2;
      return (minutes > 30 ? 30 : minutes) * 60 * 1000;
    }

    QStringList loadQueue (QString const& file);
    bool saveQueue (QString const& file, QStringList const& records);

    class Queue final : public QObject
    {
      Q_OBJECT

    public:
      // enabled: vero se l'invio a Wavelog e' acceso nelle Impostazioni (letto a ogni tentativo)
      Queue (Cloudlog * cloudlog, CloudlogConfiguration const * config, std::function<bool ()> enabled,
             QString const& queueFile, QObject * parent = nullptr);

      void submit (QByteArray const& adif);
      // voce 940: gli stessi QSO di nuovo, lo chiede l'operatore; quelli che aspettano gia' no
      void resend (QStringList const& records);
      void pump ();
      // voce 940: QSO corretti nel log: quelli in coda si correggono li'; torna le loro chiavi
      QSet<QString> correct (qsofix::Fixes const& fixes);
      int pending () const {return records_.size ();}

      // ok, messaggio gia' senza chiave, QSO ancora in coda
      Q_SIGNAL void status (bool ok, QString message, int pending);

    private:
      void finished (Cloudlog::UploadResult const& result);
      void scheduleRetry ();
      void save ();

      Cloudlog * cloudlog_;
      CloudlogConfiguration const * config_;
      std::function<bool ()> enabled_;
      QString file_;
      QStringList records_;
      bool busy_ {false};
      qsofix::Flight flight_;    // voce 940: il QSO in viaggio e la sua correzione arrivata intanto
      qint64 busySinceMs_ {0};   // se la risposta non arriva entro 2 minuti la coda riparte comunque
      int retries_ {0};
      int oddTries_ {0};   // risposte 2xx strane per il QSO in testa
      QTimer * timer_;
    };
  }
}

#endif
