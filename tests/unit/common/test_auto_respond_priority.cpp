// Voce 4: piu' risposte al mio CQ nello stesso periodo, scelta «CQ: DXCC+Dist».
#include <QtTest>

#include <QHash>
#include <QStringList>

#include "AutoRespondPeriod.hpp"
#include "AutoRespondPolicy.hpp"
#include "AutoRespondPriority.hpp"
#include "AutoRespondScoring.hpp"
#include "Decoder/decodedtext.h"

namespace
{
  QString const myCall {"IC8TEM"};

  // Come updateRespondTarget: ogni riga del periodo, nell'ordine in cui arriva, puo' cambiare la scelta.
  QString pick (QStringList const& lines, QHash<QString, nbm::respond::Facts> const& facts,
                AutoRespondPolicy chosen, bool multiAnswerOn)
  {
    auto const policy = nbm::respond::effectivePolicy (chosen, multiAnswerOn);
    AutoRespondScores scores;
    bool firstClaimed = false;
    QString selected;
    for (auto const& payload : lines)
      {
        DecodedText const d {"0605 -10  0.3 1500 ~  " + payload};
        if (!isDirectAutoRespondCandidate (d, myCall)) continue;
        QString call, grid;
        d.deCallAndGrid (call, grid);
        if (policy == AutoRespondPolicy::First)
          {
            if (!firstClaimed) {selected = call; firstClaimed = true;}
          }
        else if (policy == AutoRespondPolicy::MaxDistance)
          {
            if (scores.considerDistance (facts.value (call).distanceKm)) selected = call;
          }
        else if (policy == AutoRespondPolicy::NewDxccThenDistance)
          {
            if (scores.considerPriority (nbm::respond::rankOf (facts.value (call)))) selected = call;
          }
      }
    return selected;
  }

  nbm::respond::Facts f (bool dxcc, bool dxccBand, bool callBand, int km)
  {
    nbm::respond::Facts r;
    r.newDxcc = dxcc;
    r.newDxccOnBand = dxccBand;
    r.newCallOnBand = callBand;
    r.distanceKm = km;
    return r;
  }
}

class TestAutoRespondPriority : public QObject
{
  Q_OBJECT

private:
  // vecchio vicino gia' lavorato, DXCC nuovo, lontano (quello del documento delle voci)
  QHash<QString, nbm::respond::Facts> m_facts {
    {"IK0AAA", f (false, false, false, 200)},    // gia' lavorato, vicino
    {"9J2BB",  f (true,  true,  true,  6500)},   // DXCC nuovo
    {"VK2CC",  f (false, false, true,  16000)},  // lontano, nominativo nuovo in banda
    {"JA1DD",  f (false, true,  true,  9800)},   // DXCC nuovo solo su questa banda
    {"W1EE",   f (false, false, true,  7000)},
  };

private slots:
  void newDxccBeatsFarther ()
  {
    QStringList const lines {"IC8TEM IK0AAA JN61", "IC8TEM VK2CC QF56", "IC8TEM 9J2BB KH35"};
    QCOMPARE (pick (lines, m_facts, AutoRespondPolicy::NewDxccThenDistance, false), QStringLiteral ("9J2BB"));
    // stessa cosa con l'ordine rovesciato: non conta chi arriva prima
    QStringList reversed {lines.rbegin (), lines.rend ()};
    QCOMPARE (pick (reversed, m_facts, AutoRespondPolicy::NewDxccThenDistance, false), QStringLiteral ("9J2BB"));
  }

  void newDxccOnBandBeatsFartherNewCall ()
  {
    QStringList const lines {"IC8TEM VK2CC QF56", "IC8TEM JA1DD PM95", "IC8TEM IK0AAA JN61"};
    QCOMPARE (pick (lines, m_facts, AutoRespondPolicy::NewDxccThenDistance, false), QStringLiteral ("JA1DD"));
  }

  void farthestWhenNothingNew ()
  {
    QStringList const lines {"IC8TEM W1EE FN42", "IC8TEM VK2CC QF56"};
    QCOMPARE (pick (lines, m_facts, AutoRespondPolicy::NewDxccThenDistance, false), QStringLiteral ("VK2CC"));
  }

  void alreadyWorkedLosesEvenIfFarther ()
  {
    QHash<QString, nbm::respond::Facts> facts {
      {"VK2CC", f (false, false, false, 16000)},   // gia' lavorato in banda, lontanissimo
      {"W1EE",  f (false, false, true,  7000)},
    };
    QStringList const lines {"IC8TEM VK2CC QF56", "IC8TEM W1EE FN42"};
    QCOMPARE (pick (lines, facts, AutoRespondPolicy::NewDxccThenDistance, false), QStringLiteral ("W1EE"));
  }

  void tieKeepsFirstArrived ()
  {
    QHash<QString, nbm::respond::Facts> facts {
      {"W1EE", f (false, false, true, 7000)},
      {"W2FF", f (false, false, true, 7000)},
    };
    QCOMPARE (pick ({"IC8TEM W1EE FN42", "IC8TEM W2FF FN42"}, facts, AutoRespondPolicy::NewDxccThenDistance, false),
              QStringLiteral ("W1EE"));
  }

  void ignoresContinuingExchangeAndOthers ()
  {
    // RR73 di un QSO gia' in corso e risposte a un altro non sono candidati
    QStringList const lines {"IC8TEM 9J2BB RR73", "IK0XYZ VK2CC QF56", "IC8TEM W1EE FN42"};
    QCOMPARE (pick (lines, m_facts, AutoRespondPolicy::NewDxccThenDistance, false), QStringLiteral ("W1EE"));
  }

  void multiAnswerOnChangesNothing ()
  {
    QStringList const lines {"IC8TEM IK0AAA JN61", "IC8TEM VK2CC QF56", "IC8TEM 9J2BB KH35"};
    // con la MA accesa la nuova scelta vale come First (la prima arrivata, come prima)
    QCOMPARE (pick (lines, m_facts, AutoRespondPolicy::NewDxccThenDistance, true), QStringLiteral ("IK0AAA"));
    // le altre scelte non cambiano, MA accesa o spenta
    for (auto p : {AutoRespondPolicy::None, AutoRespondPolicy::First, AutoRespondPolicy::MaxDistance,
                   AutoRespondPolicy::MaxSignal, AutoRespondPolicy::MinSignal})
      {
        QCOMPARE (nbm::respond::effectivePolicy (p, true), p);
        QCOMPARE (nbm::respond::effectivePolicy (p, false), p);
      }
    QCOMPARE (nbm::respond::effectivePolicy (AutoRespondPolicy::NewDxccThenDistance, false),
              AutoRespondPolicy::NewDxccThenDistance);
    QCOMPARE (pick (lines, m_facts, AutoRespondPolicy::MaxDistance, true), QStringLiteral ("VK2CC"));
    QCOMPARE (pick (lines, m_facts, AutoRespondPolicy::First, true), QStringLiteral ("IK0AAA"));
  }

  void scoresResetClearsPriority ()
  {
    AutoRespondScores scores;
    auto const big = nbm::respond::rankOf (f (true, true, true, 9000));
    auto const small = nbm::respond::rankOf (f (false, false, true, 100));
    QVERIFY (scores.considerPriority (big));
    QVERIFY (!scores.wouldImprovePriority (small));
    scores.reset ();
    QVERIFY (scores.wouldImprovePriority (small));
  }

  void policyIsScoringAndStored ()
  {
    QVERIFY (isScoringAutoRespondPolicy (AutoRespondPolicy::NewDxccThenDistance));
    QCOMPARE (static_cast<int> (AutoRespondPolicy::NewDxccThenDistance), 5);   // valore salvato in RespondCQ
  }
};

QTEST_MAIN (TestAutoRespondPriority)
#include "test_auto_respond_priority.moc"
