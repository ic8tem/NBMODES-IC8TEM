#include <QtTest>

#include "Audio/soundin.h"

namespace
{
  class TestAudioSink final : public AudioDevice
  {
  public:
    void inputInterrupted () override {++interruptions;}
    int interruptions {0};

  protected:
    qint64 readData (char *, qint64) override {return -1;}
    qint64 writeData (char const *, qint64 size) override {return size;}
  };
}

class TestSoundInput : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  // voce 731: conteggi della scheda che non tornano, prima un giro senza fine
  void invalid_processed_time_breaks_the_dropped_sample_baseline ()
  {
    SoundInput input;
    constexpr qint64 rollover = (1LL << 31) * 1000000 / 48000;
    QCOMPARE (input.updateInputTiming (rollover, rollover - 10000), 0LL);
    QCOMPARE (input.updateInputTiming (rollover + 10000, 0), 0LL);
    QCOMPARE (input.updateInputTiming (rollover + 20000, 0), 0LL);
    QCOMPARE (input.updateInputTiming (rollover + 30000, rollover), 0LL);
    QCOMPARE (input.updateInputTiming (rollover * 2, 10000), 0LL);

    auto const now = rollover * 2;
    QCOMPARE (input.updateInputTiming (now, now - 500000), 0LL);
    QCOMPARE (input.updateInputTiming (now + 1000000, now + 200000), 300000LL);
    QCOMPARE (input.updateInputTiming (now + 2000000, now + 1500000), -300000LL);
    input.stop ();
    QCOMPARE (input.updateInputTiming (20000, 10000), 0LL);
  }

  void elapsed_time_wrap_preserves_the_latency_baseline ()
  {
    SoundInput input;
    constexpr qint64 day = 86400000000LL;
    QCOMPARE (input.updateInputTiming (day - 10000, day - 20000), 0LL);
    QCOMPARE (input.updateInputTiming (500000, day + 190000), 300000LL);
    QCOMPARE (input.updateInputTiming (500000, 2 * day + 490000), -300000LL);
  }

  void suspend_and_stop_discard_the_previous_latency ()
  {
    SoundInput input;
    input.updateInputTiming (1000000, 950000);
    input.suspend ();
    QCOMPARE (input.updateInputTiming (1000000, 500000), 0LL);
    input.handleStateChanged (QAudio::StoppedState);
    QCOMPARE (input.updateInputTiming (1000000, 950000), 0LL);
  }

  void sticky_underrun_does_not_interrupt_recovered_input ()
  {
    TestAudioSink sink;
    SoundInput input;
    input.m_sink = &sink;
    input.updateStreamInterruption (QAudio::ActiveState, QAudio::NoError);
    input.updateStreamInterruption (QAudio::IdleState, QAudio::UnderrunError);
    input.updateStreamInterruption (QAudio::IdleState, QAudio::UnderrunError);
    QCOMPARE (sink.interruptions, 1);

    input.updateStreamInterruption (QAudio::ActiveState, QAudio::UnderrunError);
    for (int notification = 0; notification < 5; ++notification)
      input.updateStreamInterruption (QAudio::ActiveState, QAudio::UnderrunError);
    QCOMPARE (sink.interruptions, 1);

    input.updateStreamInterruption (QAudio::IdleState, QAudio::UnderrunError);
    QCOMPARE (sink.interruptions, 2);
    input.updateStreamInterruption (QAudio::ActiveState, QAudio::UnderrunError);
    input.updateStreamInterruption (QAudio::ActiveState, QAudio::NoError);
    input.updateStreamInterruption (QAudio::ActiveState, QAudio::UnderrunError);
    QCOMPARE (sink.interruptions, 3);
  }

  void interruption_states_rearm_after_recovery ()
  {
    TestAudioSink sink;
    SoundInput input;
    input.m_sink = &sink;
    QList<QAudio::State> states {QAudio::IdleState, QAudio::SuspendedState};
#if QT_VERSION >= QT_VERSION_CHECK (5, 10, 0)
    states.append (QAudio::InterruptedState);
#endif
    int expected = 0;
    for (auto state : states)
      {
        input.updateStreamInterruption (QAudio::ActiveState, QAudio::NoError);
        input.updateStreamInterruption (state, QAudio::NoError);
        input.updateStreamInterruption (state, QAudio::NoError);
        QCOMPARE (sink.interruptions, ++expected);
      }
  }

  void hard_errors_and_stream_replacement_remain_observable ()
  {
    TestAudioSink sink;
    SoundInput input;
    input.m_sink = &sink;
    int expected = 0;
    for (auto error : {QAudio::OpenError, QAudio::IOError, QAudio::FatalError})
      {
        input.updateStreamInterruption (QAudio::StoppedState, error);
        input.updateStreamInterruption (QAudio::StoppedState, error);
        QCOMPARE (sink.interruptions, ++expected);
        input.stop ();
      }
    input.updateStreamInterruption (QAudio::StoppedState, QAudio::FatalError);
    QCOMPARE (sink.interruptions, ++expected);
  }

  // IC8TEM-Claude (22/12, voce 551, terza revisione): sul Mac suspend () puo' chiudere lo stream (scheda che non risponde, o
  // thread dell'audio in ritardo). resume () lo deve riaprire: prima non faceva niente, e la ricezione restava muta fino al
  // riavvio dei 5 s. Qui la scheda e' nulla: start () si ferma subito, ma il segno si spegne solo passando di li'
  void stream_closed_by_suspend_is_reopened_by_resume ()
  {
    TestAudioSink sink;
    QVERIFY (sink.initialize (QIODevice::WriteOnly, AudioDevice::Mono));
    SoundInput input;
    input.m_sink = &sink;
    input.m_reopenOnResume = true;
    input.resume ();
    QVERIFY (!input.m_reopenOnResume);
    QVERIFY (input.m_lastDevice.isNull ());

    input.m_reopenOnResume = true;
    input.stop ();   // Monitor spento o altra sorgente: non si riapre piu'
    QVERIFY (!input.m_reopenOnResume);
  }
};

QTEST_GUILESS_MAIN (TestSoundInput)
#include "test_sound_input.moc"
