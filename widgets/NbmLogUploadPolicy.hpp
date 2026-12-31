// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 152, IC8TEM: «prendi, cita e compila in nuova sessione»): regole per l'invio in tempo
// reale a Club Log e QRZ (widgets/NbmLogUpload.cpp). Qui solo le decisioni, senza rete ne' timer, per provarle in
// tests/unit/common/test_nbm_log_upload_policy.cpp.
//
// Idee prese da «Club Log Universal Listener» di IK2JUB (https://github.com/ik2jub/Club-Log-Universal-Listener,
// licenza MIT, Copyright (c) 2026 IK2JUB), clublog_listener.pyw, classe Uploader, riscritte in C++/Qt:
//  - credenziali rifiutate (HTTP 403 o «Login rejected»): l'invio si ferma, un solo avviso, la coda resta su disco;
//  - pausa minima di 5 s fra due invii, misurata dalla fine della risposta precedente;
//  - con 20 o piu' QSO in coda si manda a blocchi con putlogs.php, almeno 5 minuti fra due blocchi, e intanto
//    niente invii uno per uno;
//  - 400 = QSO rifiutato per sempre (tolto dalla coda e messo da parte); 500/502/503/504 o rete assente = nuovo
//    tentativo con attesa crescente (10, 20, 40, 80, 160 s, poi 300 s fisso); altri codici = stop come per il 403.
// Il codice qui e' riscritto, non copiato; la citazione di IK2JUB e della licenza MIT resta per correttezza.
#ifndef NBM_LOG_UPLOAD_POLICY_HPP
#define NBM_LOG_UPLOAD_POLICY_HPP

#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QString>
#include <QList>
#include <QPair>
#include <QUrl>
#include <QtGlobal>
#include <algorithm>

namespace nbm
{
  namespace uploadpolicy
  {
    constexpr qint64 kMinGapMs = 5 * 1000;            // fra due invii (IK2JUB: DEFAULT_INTERVAL_S = 5)
    constexpr int kBatchThreshold = 20;               // da quanti QSO in coda si passa a putlogs.php
    constexpr qint64 kBatchGapMs = 5 * 60 * 1000;     // fra due blocchi (IK2JUB: BATCH_MIN_INTERVAL_S = 300)
    // IK2JUB arriva a 5000 QSO per blocco; qui 1000: un blocco resta sotto ~400 kB anche su una linea lenta
    constexpr int kBatchMax = 1000;
    constexpr qint64 kRetryMaxMs = 5 * 60 * 1000;     // attesa piu' lunga dopo un errore di rete (5 minuti)
    // IC8TEM-Claude (10/12, voce 152): all'avvio la coda rimasta riparte dopo 30 s, non mentre il programma si apre
    // (PC vecchi: rete, portachiavi e finestre tutti insieme)
    constexpr qint64 kStartDelayMs = 30 * 1000;
    // IC8TEM-Claude (10/12, voce 152, revisione): tanti QSO rifiutati di fila vogliono dire un errore di impostazione
    // (nominativo, chiave): ci si ferma con un avviso invece di svuotare la coda in uploads-rifiutati.adi
    constexpr int kMaxRejectedInARow = 3;

    // esito di una risposta
    enum class Outcome
    {
      Sent,                 // accettato (anche «duplicato»): fuori dalla coda
      Rejected,             // il servizio non lo vuole (400, RESULT=FAIL): fuori dalla coda, messo da parte
      SlowDown,             // 429 con il token di Club Log: si riprova passato tutto il Retry-After
      CredentialsRefused,   // 403, «Login rejected», RESULT=AUTH o credenziali mancanti: stop con un avviso
      RetryLater,           // rete assente, 500/502/503/504: si riprova con attesa crescente
      Stop                  // codice inatteso: il servizio chiede di fermarsi, stop con un avviso
    };

    inline bool retryableHttp (int http) {return http == 0 || http == 500 || http == 502 || http == 503 || http == 504;}

    // realtime.php: http = 0 quando la risposta non e' arrivata (rete, tempo scaduto, SSL)
    inline Outcome clubLogOutcome (int http, QString const& body)
    {
      auto const text = body.trimmed ();
      if (http == 403 || text.startsWith (QStringLiteral ("Login rejected"), Qt::CaseInsensitive))
        return Outcome::CredentialsRefused;
      if (http == 200) return Outcome::Sent;          // OK, duplicato, modificato
      if (text.contains (QStringLiteral ("dupe"), Qt::CaseInsensitive)) return Outcome::Sent;   // gia' su Club Log
      if (http == 400) return Outcome::Rejected;
      if (retryableHttp (http)) return Outcome::RetryLater;
      return Outcome::Stop;
    }

    // IC8TEM-Claude (28/12, voce 796, IC8TEM: «crea commit e compila» sulle idee dello studio di Signal DX, K9CJS): interfaccia
    // nuova di Club Log, POST /api/v1/qso con un token (clublog.org/support/knowledgebase/rest-api): 201 = registrato, 200 = gia'
    // presente o aggiornato, 422 = non accettato col motivo in «message», 429 = troppe richieste (Retry-After di 5 minuti).
    // Un token «Test mode» risponde 201 senza numero del QSO e non registra niente: e' un token da cambiare, non un QSO mandato
    inline QJsonObject clubLogReply (QString const& body) {return QJsonDocument::fromJson (body.toUtf8 ()).object ();}
    inline bool clubLogTestToken (int http, QString const& body)
    {
      if (http != 201) return false;
      auto const o = clubLogReply (body);
      return o.contains (QStringLiteral ("qsoid")) && o.value (QStringLiteral ("qsoid")).isNull ();
    }
    inline Outcome clubLogTokenOutcome (int http, QString const& body)
    {
      if (http == 401 || http == 403 || clubLogTestToken (http, body)) return Outcome::CredentialsRefused;
      if (http == 200 || http == 201) return Outcome::Sent;
      if (http == 422 || http == 400) return Outcome::Rejected;   // come il 400 del sistema vecchio: un QSO storto non ferma la coda
      if (http == 429) return Outcome::SlowDown;
      if (retryableHttp (http)) return Outcome::RetryLater;
      return Outcome::Stop;
    }
    // «Retry-After» intero (secondi), mai meno di 5 minuti; se manca o e' una data, 5 minuti
    inline qint64 clubLogSlowMs (QByteArray const& retryAfter)
    {
      return std::max (kRetryMaxMs, std::min<qint64> (retryAfter.trimmed ().toLongLong (), 7 * 24 * 3600) * 1000);
    }
    // regola di Club Log (rest-api/for-llms): prodotto, versione e in fondo il nominativo di chi usa il programma fra parentesi;
    // senza nominativo bloccano, quindi senza non si manda
    inline QByteArray clubLogUserAgent (QString const& version, QString const& call)
    {
      return QStringLiteral ("NBMODES-IC8TEM/%1 (%2)").arg (version.isEmpty () ? QStringLiteral ("1") : version, call.trimmed ().toUpper ()).toUtf8 ();
    }
    // da mostrare: il «message» del servizio se c'e', se no la risposta com'e'
    inline QString clubLogTokenText (QString const& body)
    {
      auto const text = clubLogReply (body).value (QStringLiteral ("message")).toString ();
      return text.isEmpty () ? body : text;
    }
    // i token cominciano per «cl_»: una password incollata per sbaglio non parte verso l'indirizzo sbagliato
    inline bool clubLogTokenLooksRight (QString const& token)
    {
      if (!token.startsWith (QStringLiteral ("cl_")) || token.size () < 8) return false;
      return std::all_of (token.begin (), token.end (), [] (QChar c) {return c.unicode () > 32 && c.unicode () < 127;});
    }

    // putlogs.php: conta solo il codice HTTP (come IK2JUB); niente «Rejected» per un blocco intero
    inline Outcome clubLogBatchOutcome (int http, QString const& body)
    {
      if (http == 403 || body.trimmed ().startsWith (QStringLiteral ("Login rejected"), Qt::CaseInsensitive))
        return Outcome::CredentialsRefused;
      if (http == 200) return Outcome::Sent;
      if (retryableHttp (http)) return Outcome::RetryLater;
      return Outcome::Stop;
    }

    // IC8TEM-Claude (29/12, voce 835, IU8MHG: «su QRZ l'ho copiata, gliel'ho messa e mi dice che no»): una chiave copiata dalla
    // pagina web si porta dietro spazi e caratteri invisibili, che nella casella coperta non si vedono, e il servizio la rifiuta
    inline QString cleanKey (QString const& key)
    {
      QString out;
      for (auto const c : key) if (c.unicode () > 32 && c.unicode () < 127) out += c;
      return out;
    }

    // Corpo del modulo. Con QUrlQuery il «+» partiva com'e', e per chi lo riceve vuol dire spazio: password con un «+» sempre
    // sbagliata, e nell'ADIF il rapporto +05 arrivava « 05»
    inline QByteArray formBody (QList<QPair<QString, QString>> const& fields)
    {
      QByteArray out;
      for (auto const& f : fields)
        {
          if (!out.isEmpty ()) out += '&';
          out += QUrl::toPercentEncoding (f.first) + '=' + QUrl::toPercentEncoding (f.second);
        }
      return out;
    }

    // «RESULT=FAIL&REASON=...»: il motivo da solo, se c'e'
    inline QString qrzReason (QString const& body)
    {
      int const at = body.indexOf (QStringLiteral ("REASON="));
      return at < 0 ? body : QUrl::fromPercentEncoding (body.mid (at + 7).section ('&', 0, 0).toUtf8 ()).trimmed ();
    }

    // QRZ Logbook (risponde 200 con RESULT=...): AUTH = chiave rifiutata
    inline Outcome qrzOutcome (int http, QString const& body)
    {
      // chiave sbagliata: QRZ risponde RESULT=AUTH oppure RESULT=FAIL&REASON=invalid api key
      if (http == 403 || body.contains (QStringLiteral ("RESULT=AUTH"))
          || body.contains (QStringLiteral ("api key"), Qt::CaseInsensitive)
          || body.contains (QStringLiteral ("invalid key"), Qt::CaseInsensitive)
          // voce 835: senza l'abbonamento XML QRZ non accetta QSO. Non e' colpa del QSO: ci si ferma, non lo si toglie dalla coda
          || (!body.contains (QStringLiteral ("RESULT=OK")) && body.contains (QStringLiteral ("subscri"), Qt::CaseInsensitive)))
        return Outcome::CredentialsRefused;
      if (body.contains (QStringLiteral ("RESULT=OK")) || body.contains (QStringLiteral ("RESULT=REPLACE"))
          || body.contains (QStringLiteral ("duplicate"), Qt::CaseInsensitive))
        return Outcome::Sent;
      if (retryableHttp (http)) return Outcome::RetryLater;
      if (http == 200 && body.contains (QStringLiteral ("RESULT=FAIL"))) return Outcome::Rejected;
      if (http == 200) return Outcome::RetryLater;    // risposta senza RESULT: pagina di manutenzione o simile
      return Outcome::Stop;
    }

    // IC8TEM-Claude (1/1/2027, voce 939): eQSL risponde con una pagina: senza etichette, da «Result:», «Error:» o «Warning:» in poi
    inline QString eqslText (QString body)
    {
      static QRegularExpression const tags {QStringLiteral ("<[^>]*>")};
      static QRegularExpression const from {QStringLiteral ("\\b(Result|Error|Warning|Caution|Bad record)\\s*:"), QRegularExpression::CaseInsensitiveOption};
      body = body.replace (tags, QStringLiteral (" ")).simplified ();
      int const at = body.indexOf (from);
      return at < 0 ? body : body.mid (at);
    }

    // il nome della posizione (QTH nickname) non c'e' su eQSL
    inline bool eqslNicknameRefused (QString const& text)
    {
      return text.contains (QLatin1String ("QTH_NICKNAME"), Qt::CaseInsensitive) || text.contains (QLatin1String ("QTH Nickname"), Qt::CaseInsensitive);
    }

    // eQSL risponde quasi sempre 200 e l'esito sta nel testo (stringhe riconosciute anche da Wavelog, Eqslmethods_model.php):
    // «Result: 1 out of 1 records added», «Bad record: Duplicate», «Error: No match on eQSL_User/eQSL_Pswd», «No match on
    // APP_EQSL_QTH_NICKNAME». Utente, password e nome della posizione li corregge l'operatore: stop, il QSO resta in coda
    inline Outcome eqslOutcome (int http, QString const& body)
    {
      if (http == 401 || http == 403) return Outcome::CredentialsRefused;
      if (http == 429) return Outcome::SlowDown;
      if (retryableHttp (http)) return Outcome::RetryLater;
      if (http != 200) return Outcome::Stop;
      auto const text = eqslText (body);
      auto const has = [&text] (char const * s) {return text.contains (QLatin1String {s}, Qt::CaseInsensitive);};
      if (has ("eQSL_User") || has ("eQSL_Pswd") || eqslNicknameRefused (text)) return Outcome::CredentialsRefused;
      static QRegularExpression const added {QStringLiteral ("Result:\\s*(\\d+)\\s+out of\\s+\\d+\\s+records? added"), QRegularExpression::CaseInsensitiveOption};
      auto const m = added.match (text);
      if (m.hasMatch () && m.captured (1).toInt () > 0) return Outcome::Sent;
      if (has ("Duplicate")) return Outcome::Sent;
      if (m.hasMatch () || has ("Bad record")) return Outcome::Rejected;
      return Outcome::RetryLater;    // risposta vuota, pagina di manutenzione o simile
    }

    // attesa dopo il tentativo n. attempts fallito (1 = primo): 10, 20, 40, 80, 160 s, poi 300 s
    inline qint64 retryDelayMs (int attempts)
    {
      int const a = std::max (1, std::min (attempts, 6));
      return std::min<qint64> (kRetryMaxMs, qint64 (5000) << a);
    }

    struct State
    {
      bool busy {false};          // una richiesta in viaggio (una sola per servizio)
      bool stopped {false};       // credenziali rifiutate o stop chiesto dal servizio
      qint64 lastEndMs {-1};      // fine dell'ultima risposta (-1 = mai)
      qint64 lastBatchMs {-1};    // ultimo blocco a cui il servizio ha risposto (-1 = mai)
      qint64 retryAtMs {0};       // non prima di questo istante dopo un errore di rete
      qint64 notBeforeMs {0};     // ritardo di avvio
      qint64 slowUntilMs {0};     // 429: neanche un QSO nuovo accorcia questa attesa
      int attempts {0};           // tentativi falliti di fila (rete/5xx)
      int rejectedInARow {0};     // QSO rifiutati di fila
      bool tooManyRejected {false};   // stop per troppi rifiuti di fila (non per le credenziali)
      // un blocco putlogs.php rifiutato (400 o altro codice): si torna agli invii uno per uno per questa sessione, cosi'
      // realtime.php isola il QSO che non va invece di rimandare sempre lo stesso blocco
      bool noBatch {false};
    };

    enum class Action {Idle, Wait, SendOne, SendBatch};
    struct Step
    {
      Action action {Action::Idle};
      qint64 waitMs {0};          // per Wait
      int count {0};              // QSO da mandare (1 o il blocco)
    };

    // Cosa fare adesso. Idle = niente e nessun timer (coda vuota, stop, richiesta in viaggio: la risposta richiama).
    inline Step nextStep (State const& s, int queued, qint64 nowMs, bool batchAllowed)
    {
      if (queued <= 0 || s.stopped || s.busy) return {};
      qint64 t = std::max ({s.retryAtMs, s.notBeforeMs, s.slowUntilMs});
      if (s.lastEndMs >= 0) t = std::max (t, s.lastEndMs + kMinGapMs);
      bool const batch = batchAllowed && !s.noBatch && queued >= kBatchThreshold;
      if (batch && s.lastBatchMs >= 0) t = std::max (t, s.lastBatchMs + kBatchGapMs);   // intanto niente uno per uno
      if (nowMs < t) return {Action::Wait, t - nowMs, 0};
      if (batch) return {Action::SendBatch, 0, std::min (queued, kBatchMax)};
      return {Action::SendOne, 0, 1};
    }

    // Stato dopo una risposta. gotHttp: e' arrivata una risposta del servizio (per la pausa fra blocchi).
    inline void apply (State& s, Outcome o, qint64 nowMs, bool batch, bool gotHttp, qint64 slowMs = kRetryMaxMs)
    {
      s.busy = false;
      s.lastEndMs = nowMs;
      if (batch && gotHttp) s.lastBatchMs = nowMs;
      switch (o)
        {
        case Outcome::Sent:
          s.attempts = 0;
          s.retryAtMs = 0;
          s.rejectedInARow = 0;
          break;
        case Outcome::Rejected:
          s.attempts = 0;
          s.retryAtMs = 0;
          if (++s.rejectedInARow >= kMaxRejectedInARow) s.stopped = s.tooManyRejected = true;
          break;
        case Outcome::RetryLater:
          ++s.attempts;
          s.retryAtMs = nowMs + retryDelayMs (s.attempts);
          break;
        case Outcome::SlowDown:
          ++s.attempts;
          s.retryAtMs = s.slowUntilMs = nowMs + slowMs;
          break;
        case Outcome::CredentialsRefused:
          s.stopped = true;
          break;
        case Outcome::Stop:
          if (batch) s.noBatch = true;   // il blocco non va: avanti uno per uno, senza fermarsi
          else s.stopped = true;
          break;
        }
    }

    // Un QSO nuovo e' un buon momento per riprovare (forse la rete e' tornata): via l'attesa crescente, restano la
    // pausa di 5 s e quella fra i blocchi. Uno stop resta: riparte solo con credenziali diverse o al prossimo avvio.
    inline void newQso (State& s) {s.retryAtMs = 0;}

    // Riparte da uno stop per credenziali se adesso sono diverse da quelle rifiutate (impronte, mai le credenziali).
    inline bool resumeOnCredentials (State const& s, bool stoppedForCredentials, QByteArray const& refusedPrint,
                                     QByteArray const& currentPrint)
    {
      return s.stopped && stoppedForCredentials && currentPrint != refusedPrint;
    }
  }
}

#endif
