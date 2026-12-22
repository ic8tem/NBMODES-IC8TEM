// IC8TEM-Claude (22/12, voce 580): l'orologio del PC che torna indietro di poco (un programma NTP che corregge l'ora)
// non deve buttare via l'audio del periodo in corso. Detector vero, tempo deterministico: l'ora viene dai campioni
// (descrittore con ancora di cattura) e il passo dell'orologio si fa con la correzione di nbm::clockfix, che il
// Detector sottrae a ogni blocco. Nessuna scheda audio e nessuna attesa vera.
#include <QtTest>
#include <QCoreApplication>
#include <QStringList>

#include <vector>

#include "Audio/AudioDevice.hpp"
#include "Detector/Detector.hpp"
#include "commons.h"
#include "widgets/NbmClockFix.hpp"
#include "wsjtx_config.h"

namespace
{
  dec_data_t storage {};
  constexpr qint64 kDay = 86400000;
  constexpr qint64 kMidnight = 20000 * kDay;      // una mezzanotte UTC: confine di tutti i periodi
  constexpr qint64 kNoon = kMidnight + kDay / 2;
  constexpr qint64 kLead = 1000;                  // si comincia ad ascoltare 1 s prima del confine

  struct Epoch
  {
    quint64 id {0};
    int frames {0};          // campioni a 12000 Hz ricevuti in questo periodo
    bool aligned {false};
    bool contiguous {true};  // nessun buco e nessun campione ripetuto dentro il periodo
    int first {-1};          // numero (nell'audio mandato) del primo campione
    int ms () const {return frames / 12;}
  };

  QStringList warnings;
  void collect (QtMsgType type, QMessageLogContext const&, QString const& text)
  {
    if (type == QtWarningMsg && text.contains ("OROLOGIO")) warnings << text;
  }

  struct Collect   // raccoglie le righe anche se la prova si ferma prima
  {
    Collect () {warnings.clear (); previous = qInstallMessageHandler (collect);}
    ~Collect () {qInstallMessageHandler (previous);}
    QtMessageHandler previous;
  };

  // ricevitore finto: manda audio a blocchi da blockMs; in «at» ms dal confine l'orologio fa un passo
  class Rig
  {
  public:
    explicit Rig (double period, qint64 boundary = kNoon, int blockMs = 20, unsigned down = 1)
      : detector_ {12000 * down, period, down}, blockMs_ {blockMs}, down_ {down}
    {
      nbm::clockfix::correctionMs ().store (0);
      detector_.setBlockSize (unsigned (blockMs * 12));
      ok_ = detector_.initialize (QIODevice::WriteOnly, AudioDevice::Mono);
      AudioStreamDescriptor d;
      d.sample_rate_hz = 12000 * down;
      d.sample_encoding = AudioStreamDescriptor::SampleEncoding::SignedInteger;
      d.sample_size_bits = 16;
      d.byte_order = AudioStreamDescriptor::ByteOrder::LittleEndian;
      d.channel_count = 1;
      d.channel_layout = AudioStreamDescriptor::ChannelLayout::Mono;
      d.clock_domain = AudioStreamDescriptor::ClockDomain::SystemClock;
      d.timing_evidence = AudioStreamDescriptor::TimingEvidence::CaptureTimeAnchored;
      d.capture_anchor_utc_ms = boundary - kLead;
      detector_.setStreamDescriptor (d);
      QObject::connect (&detector_, &Detector::audioBlock, &detector_, [this] (ReceiveAudio const& a) {add (a);});
    }
    ~Rig () {nbm::clockfix::correctionMs ().store (0);}

    // ascolta fino a «ms» dopo il confine (tempo vero: conta i campioni)
    void listenUntil (qint64 ms)
    {
      std::vector<short> samples (std::size_t (blockMs_ * 12 * int (down_)));
      while (sentMs_ - kLead < ms)
        {
          for (auto & s : samples) s = down_ > 1 ? short (1000) : short (sent_++ % 30000);
          qint64 const bytes = qint64 (samples.size () * sizeof (short));
          ok_ = detector_.write (reinterpret_cast<char const *> (samples.data ()), bytes) == bytes && ok_;
          sentMs_ += blockMs_;
        }
    }
    // l'orologio va avanti (ms > 0) o torna indietro (ms < 0)
    void step (qint64 ms) {nbm::clockfix::correctionMs ().fetch_sub (ms);}

    bool ok () const {return ok_;}
    Detector& detector () {return detector_;}
    std::vector<Epoch> const& epochs () const {return epochs_;}
    QString text () const
    {
      QStringList l;
      for (auto const& e : epochs_) l << QString {"%1%2"}.arg (e.ms ()).arg (e.aligned ? "a" : "");
      return l.join (' ');
    }

  private:
    void add (ReceiveAudio const& a)
    {
      if (epochs_.empty () || epochs_.back ().id != a->epoch)
        {
          Epoch e;
          e.id = a->epoch;
          e.aligned = a->periodAligned;
          e.first = a->samples.empty () ? -1 : a->samples.front ();
          epochs_.push_back (e);
          last_ = -1;
        }
      auto & e = epochs_.back ();
      if (a->start != e.frames) e.contiguous = false;
      if (down_ == 1)
        for (short s : a->samples)
          {
            if (last_ >= 0 && s != short ((last_ + 1) % 30000)) e.contiguous = false;
            last_ = s;
          }
      e.frames = a->end ();
    }

    Detector detector_;
    int blockMs_;
    unsigned down_;
    int sent_ {0};
    qint64 sentMs_ {0};
    int last_ {-1};
    bool ok_ {false};
    std::vector<Epoch> epochs_;
  };

  QList<double> const kPeriods {5., 6., 7.5, 15., 30., 60., 120.};
}

dec_data_t& dec_data = storage;

class TestNbmClockBackstep : public QObject
{
  Q_OBJECT

  // lunghezza attesa, con la tolleranza di un blocco (il periodo comincia al primo blocco dopo il confine)
  static bool about (Epoch const& e, qint64 ms, int blockMs = 20) {return qAbs (e.ms () - ms) <= blockMs;}

private Q_SLOTS:
  // passo indietro dentro il periodo: niente audio perso, il periodo finisce al confine nuovo, quello dopo e' intero
  void small_back_step_keeps_the_period_data ()
  {
    QTest::addColumn<double> ("period");
    QTest::addColumn<qint64> ("at");
    QTest::addColumn<int> ("back");
    for (double p : kPeriods)
      for (int back : {5, 30, 200, 900})
        {
          qint64 const ms = qint64 (p * 1000);
          int n = 0;
          for (qint64 at : {qint64 (1000), ms / 2, ms - 200})
            QTest::newRow (qPrintable (QString {"T/R %1 s, -%2 ms, punto %3"}.arg (p).arg (back).arg (++n))) << p << at << back;
        }
  }
  void small_back_step_keeps_the_period ()
  {
    QFETCH (double, period);
    QFETCH (qint64, at);
    QFETCH (int, back);
    qint64 const ms = qint64 (period * 1000);
    int const block = back < 20 ? 4 : 20;   // un passo piu' corto del blocco non si vede: blocchi piu' corti
    Rig rig {period, kNoon, block};
    rig.listenUntil (at);
    rig.step (-back);
    rig.listenUntil (2 * ms + back + 500);
    QVERIFY (rig.ok ());
    auto const& e = rig.epochs ();
    QVERIFY2 (e.size () == 4, qPrintable (rig.text ()));   // 1 s prima del confine, due periodi, 0,5 s del terzo
    QVERIFY2 (about (e[1], ms + back, block) && e[1].aligned && e[1].contiguous, qPrintable (rig.text ()));
    QVERIFY2 (about (e[2], ms, block) && e[2].aligned && e[2].contiguous, qPrintable (rig.text ()));
    QVERIFY (e[3].aligned);
  }

  // l'orologio torna prima del confine appena passato: il periodo riparte una volta sola, al confine giusto, ed e' intero
  void back_across_the_boundary_restarts_once_data ()
  {
    QTest::addColumn<double> ("period");
    QTest::addColumn<int> ("back");
    QTest::addColumn<qint64> ("boundary");
    for (double p : kPeriods)
      for (int back : {200, 900})
        for (bool midnight : {false, true})
          QTest::newRow (qPrintable (QString {"T/R %1 s, -%2 ms%3"}.arg (p).arg (back).arg (midnight ? ", mezzanotte" : "")))
            << p << back << (midnight ? kMidnight : kNoon);
  }
  void back_across_the_boundary_restarts_once ()
  {
    QFETCH (double, period);
    QFETCH (int, back);
    QFETCH (qint64, boundary);
    qint64 const ms = qint64 (period * 1000);
    Rig rig {period, boundary};
    rig.listenUntil (100);
    rig.step (-back);
    rig.listenUntil (2 * ms + back + 500);
    QVERIFY (rig.ok ());
    auto const& e = rig.epochs ();
    QVERIFY2 (e.size () == 5, qPrintable (rig.text ()));   // prima, pezzetto prima del confine vero, due periodi, coda
    QVERIFY2 (about (e[1], back), qPrintable (rig.text ()));
    QVERIFY2 (about (e[2], ms) && e[2].aligned && e[2].contiguous, qPrintable (rig.text ()));
    QVERIFY2 (about (e[3], ms) && e[3].aligned, qPrintable (rig.text ()));
  }

  // passo indietro subito dopo il confine, senza tornarci prima: si va avanti (non si ricomincia un periodo corto)
  void back_just_after_the_boundary_continues ()
  {
    for (double p : kPeriods)
      for (qint64 boundary : {kNoon, kMidnight})
        {
          qint64 const ms = qint64 (p * 1000);
          Rig rig {p, boundary};
          rig.listenUntil (300);
          rig.step (-200);
          rig.listenUntil (ms + 200 + 500);
          auto const& e = rig.epochs ();
          QVERIFY2 (e.size () == 3, qPrintable (rig.text ()));
          QVERIFY2 (about (e[1], ms + 200) && e[1].aligned && e[1].contiguous, qPrintable (rig.text ()));
        }
  }

  // tanti passi piccoli nello stesso periodo (programma NTP che corregge spesso)
  void repeated_small_steps_keep_the_period ()
  {
    Rig rig {15.};
    for (int i = 1; i <= 12; ++i)
      {
        rig.listenUntil (i * 1000);
        rig.step (-30);
      }
    rig.listenUntil (15000 + 12 * 30 + 500);
    auto const& e = rig.epochs ();
    QVERIFY2 (e.size () == 3, qPrintable (rig.text ()));
    QVERIFY2 (about (e[1], 15000 + 12 * 30) && e[1].contiguous, qPrintable (rig.text ()));
  }

  // cambio vero di periodo e passo avanti: come prima
  void normal_change_and_forward_step ()
  {
    for (double p : kPeriods)
      {
        qint64 const ms = qint64 (p * 1000);
        {
          Rig rig {p, kMidnight};
          rig.listenUntil (2 * ms + 500);
          auto const& e = rig.epochs ();
          QVERIFY2 (e.size () == 4, qPrintable (rig.text ()));
          QVERIFY2 (!e[0].aligned && about (e[0], kLead), qPrintable (rig.text ()));
          QVERIFY2 (e[1].ms () == ms && e[1].aligned && e[2].ms () == ms && e[2].aligned, qPrintable (rig.text ()));
        }
        {
          Rig rig {p};   // avanti di 200 ms a meta': il periodo finisce 200 ms prima
          rig.listenUntil (ms / 2);
          rig.step (200);
          rig.listenUntil (2 * ms);
          auto const& e = rig.epochs ();
          QVERIFY2 (e.size () == 4, qPrintable (rig.text ()));
          QVERIFY2 (about (e[1], ms - 200) && about (e[2], ms), qPrintable (rig.text ()));
        }
        {
          Rig rig {p};   // avanti oltre il confine
          rig.listenUntil (ms - 100);
          rig.step (200);
          rig.listenUntil (ms + 500);
          auto const& e = rig.epochs ();
          QVERIFY2 (e.size () == 3, qPrintable (rig.text ()));
          QVERIFY2 (about (e[1], ms - 100) && e[2].aligned, qPrintable (rig.text ()));
        }
      }
  }

  // l'audio si ferma e riprende nel periodo dopo, a meno di mezzo periodo dal punto di prima nel conto dentro il
  // periodo (10 s -> 3 s): l'ora non e' tornata indietro, il periodo nuovo si apre
  void audio_gap_into_the_next_period_still_changes_period ()
  {
    for (double p : kPeriods)
      {
        qint64 const ms = qint64 (p * 1000);
        Rig rig {p};
        rig.listenUntil (ms * 2 / 3);
        rig.step (ms * 8 / 15);          // da 2/3 a 1/5 del periodo dopo
        rig.listenUntil (ms);
        auto const& e = rig.epochs ();
        QVERIFY2 (e.size () == 3, qPrintable (rig.text ()));
        QVERIFY2 (about (e[1], ms * 2 / 3), qPrintable (rig.text ()));
      }
  }

  // passo indietro oltre mezzo periodo: periodo nuovo, che non e' cominciato al confine (niente recupero della voce 55)
  void large_back_step_restarts ()
  {
    for (double p : kPeriods)
      {
        qint64 const ms = qint64 (p * 1000);
        Rig rig {p};
        rig.listenUntil (ms * 4 / 5);
        rig.step (-ms * 3 / 5);          // da 4/5 a 1/5 dello stesso periodo
        rig.listenUntil (ms * 8 / 5 + 500);
        auto const& e = rig.epochs ();
        QVERIFY2 (e.size () == 4, qPrintable (rig.text ()));
        QVERIFY2 (about (e[1], ms * 4 / 5) && e[1].aligned, qPrintable (rig.text ()));
        QVERIFY2 (about (e[2], ms * 4 / 5) && !e[2].aligned, qPrintable (rig.text ()));
        QVERIFY2 (e[3].aligned, qPrintable (rig.text ()));
      }
  }

  // correzione dell'ora fatta da NBMODES (voci 2 e 476): cambia da 50 a 400 ms dopo il confine
  void own_correction_loses_nothing ()
  {
    namespace cf = nbm::clockfix;
    for (double p : kPeriods)
      {
        qint64 const ms = qint64 (p * 1000);
        QVERIFY (cf::safeMoment (400, ms, false) && !cf::safeMoment (ms / 2, ms, false));
        {
          Rig rig {p};   // piccola, resta dopo il confine: il periodo va avanti
          rig.listenUntil (400);
          cf::setCorrectionSeconds (0.1);
          rig.listenUntil (ms + 100 + 500);
          auto const& e = rig.epochs ();
          QVERIFY2 (e.size () == 3, qPrintable (rig.text ()));
          QVERIFY2 (about (e[1], ms + 100) && e[1].contiguous, qPrintable (rig.text ()));
        }
        {
          Rig rig {p};   // passo automatico piu' grande: torna prima del confine e il periodo riparte li'
          rig.listenUntil (160);
          cf::setCorrectionSeconds (cf::stepToward (0., 3.));
          rig.listenUntil (ms + 1000 + 500);
          auto const& e = rig.epochs ();
          QVERIFY2 (e.size () == 4, qPrintable (rig.text ()));
          QVERIFY2 (about (e[1], 1000) && about (e[2], ms) && e[2].aligned, qPrintable (rig.text ()));
        }
      }
  }

  // a 48000 Hz (scheda audio): il blocco a meta' non si perde
  void downsampled_audio_is_kept ()
  {
    Rig rig {15., kNoon, 20, 4};
    rig.detector ().setBlockSize (3456);   // blocco vero di FT8: 0,288 s
    rig.listenUntil (8000);
    rig.step (-30);
    rig.listenUntil (15000 + 30 + 1000);
    auto const& e = rig.epochs ();
    QVERIFY2 (e.size () == 3, qPrintable (rig.text ()));
    QVERIFY2 (e[1].frames == 52 * 3456 && e[1].contiguous, qPrintable (rig.text ()));   // 15,03 s = 52 blocchi interi
  }

  // JTTY continuo: nessun periodo, nessuna interruzione, nessuna riga
  void continuous_jtty_is_unchanged ()
  {
    Collect const lines;
    Rig rig {15.};
    rig.detector ().setReceivePolicy (ReceivePolicy::ContinuousJtty);
    JttyReceiveMailboxPtr mailbox;
    connect (&rig.detector (), &Detector::continuousAudioAvailable, this, [&] (JttyReceiveMailboxPtr m) {mailbox = m;});
    rig.listenUntil (2000);
    for (int back : {30, 900, 9000}) {rig.step (-back); rig.listenUntil (2000 + back / 10);}
    rig.listenUntil (16500);
    rig.detector ().finishInput ();
    QVERIFY (mailbox);
    JttyReceiveEvent event;
    int begins = 0, ends = 0;
    qint64 samples = 0;
    while (mailbox->take (event))
      {
        if (event.kind == JttyReceiveEvent::Kind::Begin) ++begins;
        else if (event.kind == JttyReceiveEvent::Kind::End) ++ends;
        else if (event.kind == JttyReceiveEvent::Kind::Samples)
          {
            QCOMPARE (event.firstSample, samples);
            samples += qint64 (event.samples.size ());
          }
      }
    QCOMPARE (begins, 1);
    QCOMPARE (ends, 1);
    QCOMPARE (samples, qint64 ((16500 + kLead) / 20 * 20 * 12));
    QVERIFY (rig.epochs ().empty ());
    QVERIFY (warnings.isEmpty ());
  }

  // nel registro: una riga al passo, al massimo una al minuto, e nessuna quando l'ora non torna indietro
  void one_log_line_per_minute ()
  {
    Collect const lines;
    {
      Rig rig {15.};
      rig.listenUntil (8000);
      rig.step (200);
      rig.listenUntil (31000);
      QCOMPARE (warnings.size (), 0);
      rig.step (-50);
      rig.listenUntil (32000);
      QCOMPARE (warnings.size (), 1);
      for (int i = 0; i < 5; ++i) {rig.step (-50); rig.listenUntil (33000 + i * 1000);}
    }
    QCOMPARE (warnings.size (), 1);
    QVERIFY2 (warnings.first ().contains ("almeno 30 ms"), qPrintable (warnings.first ()));   // 50 meno il blocco di 20 ms
  }

  // salto lungo che cade nello stesso punto del periodo: niente da ricominciare, e la riga non dice il contrario
  void whole_periods_back_keep_the_audio ()
  {
    Collect const lines;
    Rig rig {15.};
    rig.listenUntil (5000);
    rig.step (-60000);
    rig.listenUntil (15500);
    auto const& e = rig.epochs ();
    QVERIFY2 (e.size () == 3 && about (e[1], 15000), qPrintable (rig.text ()));
    QCOMPARE (warnings.size (), 1);
    QVERIFY2 (warnings.first ().contains ("l'audio ricevuto resta"), qPrintable (warnings.first ()));
  }

  // la strada vera della scheda audio: ora del PC all'arrivo del blocco (niente ancora di cattura), -30 ms a 8 s
  void pc_clock_of_the_sound_card_path ()
  {
    struct Card : Detector
    {
      Card () : Detector {12000, 15., 1} {}
      qint64 arrivalUtcMs () const override {return pcMs;}
      qint64 pcMs {kNoon - kLead};
    } card;
    Collect const lines;
    nbm::clockfix::correctionMs ().store (0);
    card.setBlockSize (240);
    QVERIFY (card.initialize (QIODevice::WriteOnly, AudioDevice::Mono));
    std::vector<ReceiveAudio> blocks;
    connect (&card, &Detector::audioBlock, this, [&] (ReceiveAudio const& a) {blocks.push_back (a);});
    std::vector<short> const samples (240, 1);
    int longest = 0;
    for (int i = 0; i < 850; ++i)   // 17 s
      {
        if (i == 450) card.pcMs -= 30;   // 8 s dopo il confine
        QCOMPARE (card.write (reinterpret_cast<char const *> (samples.data ()), 480), qint64 (480));
        card.pcMs += 20;
      }
    QVector<quint64> ids;
    for (auto const& b : blocks)
      {
        if (!ids.contains (b->epoch)) ids << b->epoch;
        longest = qMax (longest, b->end ());
      }
    QCOMPARE (ids.size (), 3);
    QVERIFY (qAbs (longest / 12 - 15030) <= 20);
    QCOMPARE (warnings.size (), 1);
    QVERIFY2 (warnings.first ().contains ("ora del PC tornata indietro di almeno 10 ms a 7.98 s"), qPrintable (warnings.first ()));
  }
};

QTEST_GUILESS_MAIN (TestNbmClockBackstep)

#include "test_nbm_clock_backstep.moc"
