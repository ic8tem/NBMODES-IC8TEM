#include <QtTest/QtTest>

#include "HoundTransmissionPolicy.hpp"

class TestHoundTransmissionPolicy final : public QObject
{
  Q_OBJECT

private slots:
  void planFoxReportReply_data ();
  void planFoxReportReply ();
  void planInitialCallingFrequency_data ();
  void planInitialCallingFrequency ();
  void planReplyTransmission_data ();
  void planReplyTransmission ();
  void callTime_data ();
  void callTime ();
};

void TestHoundTransmissionPolicy::planFoxReportReply_data ()
{
  QTest::addColumn<int> ("protocol");
  QTest::addColumn<bool> ("tune");
  QTest::addColumn<bool> ("autoEnabled");
  QTest::addColumn<int> ("priorReplyState");
  QTest::addColumn<bool> ("applyReply");
  QTest::addColumn<bool> ("enableAuto");
  QTest::addColumn<int> ("frequencyAction");
  QTest::addColumn<int> ("nextReplyState");

  using namespace HoundTransmissionPolicy;
  QTest::newRow ("classic") << int (Protocol::Classic) << false << false
    << int (ReplyState::None) << true << true << int (FrequencyAction::Set)
    << int (ReplyState::FirstReplyPending);
  QTest::newRow ("auto already enabled") << int (Protocol::Classic) << false << true
    << int (ReplyState::None) << true << false << int (FrequencyAction::Set)
    << int (ReplyState::FirstReplyPending);
  QTest::newRow ("SuperHound") << int (Protocol::SuperFox) << false << false
    << int (ReplyState::None) << true << true << int (FrequencyAction::Keep)
    << int (ReplyState::FirstReplyPending);
  QTest::newRow ("tune") << int (Protocol::Classic) << true << false
    << int (ReplyState::FirstReplySent) << false << false << int (FrequencyAction::Keep)
    << int (ReplyState::FirstReplySent);
}

void TestHoundTransmissionPolicy::planFoxReportReply ()
{
  QFETCH (int, protocol);
  QFETCH (bool, tune);
  QFETCH (bool, autoEnabled);
  QFETCH (int, priorReplyState);
  QFETCH (bool, applyReply);
  QFETCH (bool, enableAuto);
  QFETCH (int, frequencyAction);
  QFETCH (int, nextReplyState);

  using namespace HoundTransmissionPolicy;
  State state;
  state.replyState = static_cast<ReplyState> (priorReplyState);
  state.foxFrequency = 321;
  ReplyInput input;
  input.protocol = static_cast<Protocol> (protocol);
  input.tune = tune;
  input.autoEnabled = autoEnabled;
  input.sentReport = -17;
  input.decodedFoxFrequency = 654;
  input.trPeriod = 15.0;

  auto const plan = HoundTransmissionPolicy::planFoxReportReply (state, input);
  QCOMPARE (plan.applyReply, applyReply);
  QCOMPARE (plan.enableAuto, enableAuto);
  QCOMPARE (int (plan.frequencyDecision.action), frequencyAction);
  QCOMPARE (int (plan.nextState.replyState), nextReplyState);
  QCOMPARE (plan.nextState.foxFrequency, 654);
  if (applyReply)
    {
      QCOMPARE (int (plan.txMessage), int (TxMessage::Tx3));
      QCOMPARE (plan.report, -17);
      QCOMPARE (plan.timeoutMilliseconds, 165000);
      if (FrequencyAction::Set == plan.frequencyDecision.action)
        {
          QCOMPARE (plan.frequencyDecision.frequency, 654);
        }
    }
  else
    {
      QCOMPARE (int (plan.txMessage), int (TxMessage::None));
      QCOMPARE (plan.timeoutMilliseconds, 0);
    }
}

void TestHoundTransmissionPolicy::planInitialCallingFrequency_data ()
{
  using namespace HoundTransmissionPolicy;
  QTest::addColumn<bool> ("autoEnabled");
  QTest::addColumn<bool> ("tune");
  QTest::addColumn<int> ("selectedTxMessage");
  QTest::addColumn<int> ("currentTxFrequency");
  QTest::addColumn<int> ("frequencyAction");

  QTest::newRow ("eligible at 998 Hz") << true << false << 1 << 998
    << int (FrequencyAction::RandomizeCalling);
  QTest::newRow ("Auto off") << false << false << 1 << 998 << int (FrequencyAction::Keep);
  QTest::newRow ("Tune") << true << true << 1 << 998 << int (FrequencyAction::Keep);
  QTest::newRow ("Tx3") << true << false << 3 << 998 << int (FrequencyAction::Keep);
  QTest::newRow ("999 Hz") << true << false << 1 << 999 << int (FrequencyAction::Keep);
}

void TestHoundTransmissionPolicy::planInitialCallingFrequency ()
{
  QFETCH (bool, autoEnabled);
  QFETCH (bool, tune);
  QFETCH (int, selectedTxMessage);
  QFETCH (int, currentTxFrequency);
  QFETCH (int, frequencyAction);

  using namespace HoundTransmissionPolicy;
  ClassicTxStartInput input;
  input.autoEnabled = autoEnabled;
  input.tune = tune;
  input.selectedTxMessage = selectedTxMessage;
  input.currentTxFrequency = currentTxFrequency;
  auto const plan = planClassicTxStart (State {}, input);
  QCOMPARE (int (plan.frequencyDecision.action), frequencyAction);
}

void TestHoundTransmissionPolicy::planReplyTransmission_data ()
{
  QTest::addColumn<int> ("replyState");
  QTest::addColumn<int> ("foxFrequency");
  QTest::addColumn<int> ("selectedTxMessage");
  QTest::addColumn<bool> ("tune");
  QTest::addColumn<int> ("frequencyAction");
  QTest::addColumn<int> ("frequency");
  QTest::addColumn<int> ("nextReplyState");

  using namespace HoundTransmissionPolicy;
  QTest::newRow ("first reply") << int (ReplyState::FirstReplyPending) << 600 << 3 << false
    << int (FrequencyAction::Keep) << 0 << int (ReplyState::FirstReplySent);
  QTest::newRow ("retry at 600 Hz") << int (ReplyState::FirstReplySent) << 600 << 3 << false
    << int (FrequencyAction::Set) << 900 << int (ReplyState::FirstReplySent);
  QTest::newRow ("retry at 601 Hz") << int (ReplyState::FirstReplySent) << 601 << 3 << false
    << int (FrequencyAction::Set) << 301 << int (ReplyState::FirstReplySent);
  QTest::newRow ("non-Tx3 retry") << int (ReplyState::FirstReplySent) << 600 << 2 << false
    << int (FrequencyAction::Keep) << 0 << int (ReplyState::FirstReplySent);
  QTest::newRow ("Tune retry") << int (ReplyState::FirstReplySent) << 600 << 3 << true
    << int (FrequencyAction::Set) << 900 << int (ReplyState::FirstReplySent);
  QTest::newRow ("non-Tx3 advances pending") << int (ReplyState::FirstReplyPending) << 600 << 2 << true
    << int (FrequencyAction::Keep) << 0 << int (ReplyState::FirstReplySent);
}

void TestHoundTransmissionPolicy::planReplyTransmission ()
{
  QFETCH (int, replyState);
  QFETCH (int, foxFrequency);
  QFETCH (int, selectedTxMessage);
  QFETCH (bool, tune);
  QFETCH (int, frequencyAction);
  QFETCH (int, frequency);
  QFETCH (int, nextReplyState);

  using namespace HoundTransmissionPolicy;
  State state;
  state.replyState = static_cast<ReplyState> (replyState);
  state.foxFrequency = foxFrequency;
  ClassicTxStartInput input;
  input.autoEnabled = true;
  input.tune = tune;
  input.selectedTxMessage = selectedTxMessage;
  input.currentTxFrequency = 1500;

  auto const plan = planClassicTxStart (state, input);
  QCOMPARE (int (plan.frequencyDecision.action), frequencyAction);
  QCOMPARE (plan.frequencyDecision.frequency, frequency);
  QCOMPARE (int (plan.nextState.replyState), nextReplyState);
  QCOMPARE (plan.nextState.foxFrequency, foxFrequency);
}

void TestHoundTransmissionPolicy::callTime_data ()
{
  using namespace HoundTransmissionPolicy;
  QTest::addColumn<int> ("seconds");
  QTest::addColumn<int> ("minutes");
  QTest::addColumn<int> ("expected");

  auto row = [] (char const * name, int seconds, int minutes, CallTime expected) {
      QTest::newRow (name) << seconds << minutes << int (expected);
    };
  // di serie come prima: scritte a 180 e 240 s, stop a 300
  row ("5 min, 0 s", 0, defaultCallMinutes, CallTime::Running);
  row ("5 min, 179 s", 179, defaultCallMinutes, CallTime::Running);
  row ("5 min, 180 s", 180, defaultCallMinutes, CallTime::TwoMinutes);
  row ("5 min, 239 s", 239, defaultCallMinutes, CallTime::TwoMinutes);
  row ("5 min, 240 s", 240, defaultCallMinutes, CallTime::OneMinute);
  row ("5 min, 299 s", 299, defaultCallMinutes, CallTime::OneMinute);
  row ("5 min, 300 s", 300, defaultCallMinutes, CallTime::Over);
  row ("5 min, 4000 s", 4000, defaultCallMinutes, CallTime::Over);
  row ("10 min, 300 s", 300, 10, CallTime::Running);
  row ("10 min, 480 s", 480, 10, CallTime::TwoMinutes);
  row ("10 min, 600 s", 600, 10, CallTime::Over);
  // valori piccoli: la scritta dice i minuti che restano davvero
  row ("2 min, 0 s", 0, 2, CallTime::TwoMinutes);
  row ("2 min, 60 s", 60, 2, CallTime::OneMinute);
  row ("1 min, 0 s", 0, 1, CallTime::OneMinute);
  row ("1 min, 60 s", 60, 1, CallTime::Over);
  // .ini fuori intervallo: mai uno stop immediato, mai un limite tolto; orologio tornato indietro: nessuno stop
  row ("0 in ini", 0, 0, CallTime::OneMinute);
  row ("-5 in ini", 59, -5, CallTime::OneMinute);
  row ("999 in ini, 1799 s", 1799, 999, CallTime::OneMinute);
  row ("999 in ini, 1800 s", 1800, 999, CallTime::Over);
  row ("clock back", -100, 5, CallTime::Running);
}

void TestHoundTransmissionPolicy::callTime ()
{
  QFETCH (int, seconds);
  QFETCH (int, minutes);
  QFETCH (int, expected);
  QCOMPARE (int (HoundTransmissionPolicy::callTime (seconds, minutes)), expected);
}

QTEST_GUILESS_MAIN (TestHoundTransmissionPolicy)

#include "test_hound_transmission_policy.moc"
