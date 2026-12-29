// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 152): regole dell'invio in tempo reale a Club Log e QRZ (widgets/NbmLogUploadPolicy.hpp),
// idee prese da «Club Log Universal Listener» di IK2JUB (licenza MIT): 403, coda lunga a blocchi, pausa, timer.
#include <QtTest>

#include "widgets/NbmLogUploadPolicy.hpp"

using namespace nbm::uploadpolicy;

class TestNbmLogUploadPolicy : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  // 403 o «Login rejected»: stop, mai un nuovo tentativo da solo
  void credentialsRefusedStops ()
  {
    QCOMPARE (clubLogOutcome (403, QStringLiteral ("Forbidden")), Outcome::CredentialsRefused);
    QCOMPARE (clubLogOutcome (400, QStringLiteral ("Login rejected: invalid password")), Outcome::CredentialsRefused);
    QCOMPARE (clubLogBatchOutcome (403, QString {}), Outcome::CredentialsRefused);
    QCOMPARE (qrzOutcome (200, QStringLiteral ("RESULT=AUTH&REASON=invalid api key")), Outcome::CredentialsRefused);
    State s;
    apply (s, Outcome::CredentialsRefused, 1000, false, true);
    QVERIFY (s.stopped);
    // con la coda piena e il tempo che passa resta fermo: nessun timer (Idle), nessun invio a ogni QSO
    QCOMPARE (nextStep (s, 5, 1000 + 3600 * 1000, true).action, Action::Idle);
    newQso (s);
    QCOMPARE (nextStep (s, 6, 1000 + 3601 * 1000, true).action, Action::Idle);
    // riparte solo con credenziali diverse
    QVERIFY (!resumeOnCredentials (s, true, "aaa", "aaa"));
    QVERIFY (resumeOnCredentials (s, true, "aaa", "bbb"));
    QVERIFY (!resumeOnCredentials (s, false, "aaa", "bbb"));   // stop per altro motivo: non con le credenziali
  }

  void otherOutcomes ()
  {
    QCOMPARE (clubLogOutcome (200, QStringLiteral ("OK")), Outcome::Sent);
    QCOMPARE (clubLogOutcome (200, QStringLiteral ("QSO Duplicate")), Outcome::Sent);
    QCOMPARE (clubLogOutcome (400, QStringLiteral ("Dupe")), Outcome::Sent);
    QCOMPARE (clubLogOutcome (400, QStringLiteral ("Rejected: invalid band")), Outcome::Rejected);
    QCOMPARE (clubLogOutcome (0, QString {}), Outcome::RetryLater);
    QCOMPARE (clubLogOutcome (503, QStringLiteral ("maintenance")), Outcome::RetryLater);
    QCOMPARE (clubLogOutcome (429, QString {}), Outcome::Stop);
    QCOMPARE (clubLogBatchOutcome (200, QStringLiteral ("Upload accepted")), Outcome::Sent);
    QCOMPARE (clubLogBatchOutcome (500, QString {}), Outcome::RetryLater);
    QCOMPARE (clubLogBatchOutcome (400, QString {}), Outcome::Stop);
    QCOMPARE (qrzOutcome (200, QStringLiteral ("RESULT=OK&LOGID=1")), Outcome::Sent);
    QCOMPARE (qrzOutcome (200, QStringLiteral ("RESULT=FAIL&REASON=Unable to add QSO: duplicate")), Outcome::Sent);
    QCOMPARE (qrzOutcome (200, QStringLiteral ("RESULT=FAIL&REASON=wrong station_callsign")), Outcome::Rejected);
    QCOMPARE (qrzOutcome (0, QString {}), Outcome::RetryLater);
    QCOMPARE (qrzOutcome (403, QString {}), Outcome::CredentialsRefused);
    // chiave sbagliata anche come FAIL (revisione): stop, non un QSO rifiutato dopo l'altro
    QCOMPARE (qrzOutcome (200, QStringLiteral ("RESULT=FAIL&REASON=invalid api key")), Outcome::CredentialsRefused);
    // voce 835
    QCOMPARE (qrzOutcome (200, QStringLiteral ("RESULT=FAIL&REASON=XML Subscription required")), Outcome::CredentialsRefused);
    QCOMPARE (qrzReason (QStringLiteral ("STATUS=FAIL&REASON=invalid api key N0AAA&EXTENDED=")), QStringLiteral ("invalid api key N0AAA"));
    QCOMPARE (qrzReason (QStringLiteral ("Forbidden")), QStringLiteral ("Forbidden"));
    QCOMPARE (cleanKey (QString {" 12AB-34CD"} + QChar {0x200b} + QChar {0xa0} + QStringLiteral ("-56EF \r\n")), QStringLiteral ("12AB-34CD-56EF"));
    QCOMPARE (formBody ({{"password", "a+b%41&c d"}, {"adif", "<RST_SENT:3>+05"}}),
              QByteArray {"password=a%2Bb%2541%26c%20d&adif=%3CRST_SENT%3A3%3E%2B05"});
  }

  // revisione: tanti rifiuti di fila = impostazione sbagliata (nominativo): stop invece di svuotare la coda
  void manyRejectedStop ()
  {
    State s;
    apply (s, Outcome::Rejected, 0, false, true);
    apply (s, Outcome::Sent, 6000, false, true);      // uno accettato in mezzo azzera il conto
    apply (s, Outcome::Rejected, 12000, false, true);
    apply (s, Outcome::Rejected, 18000, false, true);
    QVERIFY (!s.stopped);
    apply (s, Outcome::Rejected, 24000, false, true);
    QVERIFY (s.stopped);
    QVERIFY (s.tooManyRejected);
    QCOMPARE (nextStep (s, 10, 100000, true).action, Action::Idle);
  }

  // revisione: un blocco rifiutato (400) non ferma il servizio ne' si ripete: si continua uno per uno
  void refusedBatchGoesOneByOne ()
  {
    State s;
    QCOMPARE (nextStep (s, 30, 0, true).action, Action::SendBatch);
    QCOMPARE (clubLogBatchOutcome (400, QStringLiteral ("bad ADIF")), Outcome::Stop);
    apply (s, Outcome::Stop, 1000, true, true);
    QVERIFY (!s.stopped);
    QVERIFY (s.noBatch);
    QCOMPARE (nextStep (s, 30, 1000 + kMinGapMs, true).action, Action::SendOne);
    // uno singolo con un codice inatteso invece ferma
    apply (s, Outcome::Stop, 7000, false, true);
    QVERIFY (s.stopped);
  }

  // almeno 5 s fra la fine di una risposta e l'invio successivo, uno alla volta
  void pauseBetweenSends ()
  {
    State s;
    QCOMPARE (nextStep (s, 3, 0, true).action, Action::SendOne);
    s.busy = true;
    QCOMPARE (nextStep (s, 3, 100, true).action, Action::Idle);   // in viaggio: niente altro
    apply (s, Outcome::Sent, 2000, false, true);
    auto st = nextStep (s, 2, 3000, true);
    QCOMPARE (st.action, Action::Wait);
    QCOMPARE (st.waitMs, qint64 (4000));
    QCOMPARE (nextStep (s, 2, 7000, true).action, Action::SendOne);
    // QSO rifiutato: anche dopo, la pausa vale
    apply (s, Outcome::Rejected, 8000, false, true);
    QCOMPARE (nextStep (s, 1, 12999, true).action, Action::Wait);
    QCOMPARE (nextStep (s, 1, 13000, true).action, Action::SendOne);
    // coda vuota: niente timer
    QCOMPARE (nextStep (s, 0, 20000, true).action, Action::Idle);
  }

  // 20 QSO o piu' (dopo un'interruzione di internet): putlogs.php a blocchi, 5 minuti fra due blocchi
  void longQueueGoesInBatches ()
  {
    State s;
    QCOMPARE (nextStep (s, 19, 0, true).action, Action::SendOne);
    auto st = nextStep (s, 20, 0, true);
    QCOMPARE (st.action, Action::SendBatch);
    QCOMPARE (st.count, 20);
    QCOMPARE (nextStep (s, 5000, 0, true).count, kBatchMax);
    QCOMPARE (nextStep (s, 50, 0, false).action, Action::SendOne);   // QRZ: mai putlogs
    s.busy = true;
    apply (s, Outcome::Sent, 10000, true, true);
    // ancora 1500 in coda: il blocco seguente non prima di 5 minuti, e intanto niente invii uno per uno
    st = nextStep (s, 1500, 20000, true);
    QCOMPARE (st.action, Action::Wait);
    QCOMPARE (st.waitMs, kBatchGapMs - 10000);
    QCOMPARE (nextStep (s, 1500, 10000 + kBatchGapMs, true).action, Action::SendBatch);
    // scesa sotto i 20: si torna uno per uno con la sola pausa di 5 s
    QCOMPARE (nextStep (s, 3, 20000, true).action, Action::SendOne);
    // blocco senza risposta (rete): la pausa fra blocchi non parte, vale l'attesa crescente
    State r;
    apply (r, Outcome::RetryLater, 0, true, false);
    QCOMPARE (r.lastBatchMs, qint64 (-1));
    QCOMPARE (nextStep (r, 30, 10000, true).action, Action::SendBatch);
  }

  // coda che riparte da sola: dopo un errore di rete si ritenta con un timer (10 s ... 5 min), anche senza QSO nuovi
  void retryTimer ()
  {
    QCOMPARE (retryDelayMs (1), qint64 (10000));
    QCOMPARE (retryDelayMs (2), qint64 (20000));
    QCOMPARE (retryDelayMs (5), qint64 (160000));
    QCOMPARE (retryDelayMs (6), qint64 (300000));
    QCOMPARE (retryDelayMs (40), qint64 (300000));
    State s;
    qint64 now = 0;
    for (int i = 1; i <= 8; ++i)
      {
        s.busy = true;
        apply (s, Outcome::RetryLater, now, false, false);
        auto const st = nextStep (s, 4, now, true);
        QCOMPARE (st.action, Action::Wait);              // il timer parte, la coda non e' vuota
        QVERIFY (st.waitMs <= kRetryMaxMs);              // mai piu' di 5 minuti
        QCOMPARE (st.waitMs, retryDelayMs (i));
        now += st.waitMs;
        QCOMPARE (nextStep (s, 4, now, true).action, Action::SendOne);
      }
    // un QSO nuovo riprova subito (dopo i 5 s)
    s.busy = true;
    apply (s, Outcome::RetryLater, now, false, false);
    newQso (s);
    QCOMPARE (nextStep (s, 5, now + kMinGapMs, true).action, Action::SendOne);
    // riuscito: tentativi azzerati
    apply (s, Outcome::Sent, now + kMinGapMs, false, true);
    QCOMPARE (s.attempts, 0);
    // ritardo di avvio: la coda rimasta parte dopo 30 s
    State a;
    a.notBeforeMs = kStartDelayMs;
    QCOMPARE (nextStep (a, 2, 0, true).action, Action::Wait);
    QCOMPARE (nextStep (a, 2, 0, true).waitMs, kStartDelayMs);
    QCOMPARE (nextStep (a, 2, kStartDelayMs, true).action, Action::SendOne);
  }
};

QTEST_GUILESS_MAIN (TestNbmLogUploadPolicy)
#include "test_nbm_log_upload_policy.moc"
