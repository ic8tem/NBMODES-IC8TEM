// IC8TEM-Claude (29/12, voce 817): quando avvisare con Hound o SuperHound sulla frequenza di chiamata FT8 (widgets/NbmHoundFreq.hpp)
#include <QtTest>
#include "FoxGuardBands.hpp"
#include "models/FrequencyList.hpp"
#include "widgets/NbmHoundFreq.hpp"

namespace
{
  using namespace nbm::houndfreq;
  using Action = Watch::Action;

  QVector<qint64> calling ()
  {
    QVector<qint64> out;
    for (auto const& i : FrequencyList_v2_101::default_items ())
      if (i.mode_ == Modes::FT8 && i.preferred_) out << qint64 (i.frequency_);
    return out;
  }

  // il programma visto dal timer: un passo al secondo
  struct FakeRig
  {
    Watch w;
    QVector<qint64> list {calling ()};
    State s;
    qint64 now {1000};
    int opened {0}, closed {0};
    FakeRig () {s.dialKnown = true; s.dial = 14074000; run (10);}
    void run (int seconds)
    {
      for (int i = 0; i < seconds; ++i, now += 1000)
        {
          auto const a = w.step (now, s, list);
          opened += a == Action::Open;
          closed += a == Action::Close;
        }
    }
  };
}

class TestNbmHoundFreq : public QObject
{
  Q_OBJECT

private slots:
  void the_frequencies_are_those_of_the_program ()
  {
    auto const list = calling ();
    for (qint64 f : {1840000, 3573000, 7074000, 10136000, 14074000, 18100000, 21074000, 24915000, 28074000, 50313000})
      {
        QVERIFY2 (list.contains (f), qPrintable (QString::number (f)));
        QVERIFY (FoxGuardBands::check (Radio::Frequency (f)).blocked);   // li' un Fox non trasmette
      }
    // ogni frequenza per DXpedition e' ancora in elenco, non e' di chiamata e non fa scattare l'avviso
    int pairs = 0;
    for (auto f : list)
      if (auto const d = dxpeditionFor (f))
        {
          ++pairs;
          bool found = false;
          for (auto const& i : FrequencyList_v2_101::default_items ())
            found = found || (i.mode_ == Modes::FT8 && !i.preferred_ && qint64 (i.frequency_) == d);
          QVERIFY2 (found, qPrintable (QString::number (d)));
          QCOMPARE (callingAt (d, list), qint64 (0));
        }
    QCOMPARE (pairs, 8);
    QCOMPARE (dxpeditionFor (50313000), qint64 (0));
  }

  void tolerance_is_the_one_of_the_fox ()
  {
    auto const list = calling ();
    QCOMPARE (callingAt (14074000, list), qint64 (14074000));
    QCOMPARE (callingAt (14076999, list), qint64 (14074000));
    QCOMPARE (callingAt (14071001, list), qint64 (14074000));
    QCOMPARE (callingAt (14077000, list), qint64 (0));
    QCOMPARE (callingAt (14071000, list), qint64 (0));
    QCOMPARE (callingAt (0, list), qint64 (0));
  }

  void once_for_every_entry ()
  {
    FakeRig r;
    QCOMPARE (r.opened, 0);              // FT8 normale
    r.s.hound = true;
    r.run (1);
    QCOMPARE (r.opened, 1);              // radio gia' ferma: subito
    r.run (600);
    QCOMPARE (r.opened, 1);
    QCOMPARE (r.closed, 0);
    r.s.dial = 14075000;                 // pochi hertz piu' in la' e' la stessa situazione
    r.run (30);
    QCOMPARE (r.opened, 1);
    r.s.hound = false;
    r.run (1);
    QCOMPARE (r.closed, 1);
    r.s.hound = true;
    r.run (1);
    QCOMPARE (r.opened, 2);
  }

  void the_radio_must_have_arrived ()
  {
    FakeRig r;
    r.s.dial = 14090000;
    r.s.hound = true;
    r.run (10);
    QCOMPARE (r.opened, 0);
    r.s.dial = 7074000;                  // chiesta, non confermata
    r.s.dialKnown = false;
    r.run (20);
    QCOMPARE (r.opened, 0);
    r.s.dialKnown = true;
    r.run (1);
    QCOMPARE (r.opened, 0);
    r.run (3);
    QCOMPARE (r.opened, 1);
    // il popup resta durante il cambio e si chiude quando la radio e' arrivata altrove
    r.s.dial = 7056000;
    r.s.dialKnown = false;
    r.run (5);
    QCOMPARE (r.closed, 0);
    r.s.dialKnown = true;
    r.run (3);
    QCOMPARE (r.closed, 1);
    QCOMPARE (r.opened, 1);
  }

  void the_knob_going_through_is_silent ()
  {
    FakeRig r;
    r.s.dial = 14060000;
    r.s.hound = true;
    r.run (5);
    for (; r.s.dial < 14090000; r.s.dial += 1000) r.run (1);
    r.run (5);
    QCOMPARE (r.opened, 0);
  }

  void another_band_warns_again_never_two_together ()
  {
    FakeRig r;
    r.s.hound = true;
    r.run (3);
    r.s.dial = 21074000;
    r.run (3);
    QCOMPARE (r.closed, 1);              // prima si chiude quello di 14,074
    r.run (3);
    QCOMPARE (r.opened, 2);
    QCOMPARE (r.closed, 1);
    QCOMPARE (r.w.calling (), qint64 (21074000));
  }

  void waits_for_the_end_of_the_transmission ()
  {
    FakeRig r;
    r.s.hound = r.s.busy = true;
    r.run (13);
    QCOMPARE (r.opened, 0);
    r.s.busy = false;
    r.run (1);
    QCOMPARE (r.opened, 1);
    r.s.busy = true;                     // gia' aperto: la TX non lo chiude e non lo riapre
    r.run (13);
    r.s.busy = false;
    r.run (13);
    QCOMPARE (r.opened, 1);
    QCOMPARE (r.closed, 0);
  }

  void a_fox_heard_here_is_not_a_mistake ()
  {
    FakeRig r;
    r.w.foxHere (r.s.dial, r.list);
    r.s.hound = true;
    r.run (60);
    QCOMPARE (r.opened, 0);
    r.s.dial = 7074000;                  // li' nessuno ha sentito il Fox
    r.run (5);
    QCOMPARE (r.opened, 1);
    QCOMPARE (r.closed, 0);
    // il permesso vale per quella volta: spento e riacceso a mano, avvisa
    FakeRig q;
    q.w.foxHere (q.s.dial, q.list);
    q.s.hound = true;
    q.run (5);
    q.s.hound = false;
    q.run (1);
    q.s.hound = true;
    q.run (1);
    QCOMPARE (q.opened, 1);
    // un Fox su 14,090 non toglie l'avviso su 14,074
    FakeRig t;
    t.s.dial = 14090000;
    t.run (5);
    t.w.foxHere (t.s.dial, t.list);
    t.s.hound = true;
    t.run (5);
    t.s.dial = 14074000;
    t.run (5);
    QCOMPARE (t.opened, 1);
  }

  void silenced_and_back ()
  {
    FakeRig r;
    r.s.enabled = false;
    r.s.hound = true;
    r.run (30);
    QCOMPARE (r.opened, 0);
    r.s.enabled = true;
    r.run (1);
    QCOMPARE (r.opened, 1);
    r.s.enabled = false;                 // spento col popup aperto: non lo si toglie da sotto il mouse
    r.run (30);
    QCOMPARE (r.closed, 0);
    r.s.hound = false;
    r.run (1);
    QCOMPARE (r.closed, 1);
  }

  void never_over_halt_tx ()
  {
    QSize const box {460, 230};
    for (QRect const screen : {QRect {0, 0, 1024, 768}, QRect {1920, 0, 1366, 728}})
      for (int x = 0; x + 90 <= screen.width (); x += 30)
        for (int y = 0; y + 26 <= screen.height (); y += 20)
          {
            QRect const halt {screen.left () + x, screen.top () + y, 90, 26};
            QRect const got {place (screen, screen, box, halt), box};
            QVERIFY (screen.contains (got));
            QVERIFY2 (!got.intersects (halt), qPrintable (QString {"%1,%2"}.arg (x).arg (y)));
          }
    // finestra mezza fuori dallo schermo e nessun pulsante da evitare
    QRect const screen {0, 0, 1024, 768};
    QVERIFY (screen.contains (QRect {place ({900, 700, 800, 600}, screen, box, {}), box}));
  }
};

QTEST_MAIN (TestNbmHoundFreq)
#include "test_nbm_hound_freq.moc"
