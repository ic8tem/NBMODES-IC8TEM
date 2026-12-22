// IC8TEM-Claude (12/12, voce 394, IC8TEM: «1 2 3» sulle funzioni di JTSkimmer di VE3NEA, F19): prove dell'uscita I/Q a
// 96 kHz per QMAP/MAP65 (Audio/NbmIqOut.hpp): tono nella banda al posto giusto, tono fuori banda tolto, 96000 campioni
// al secondo da 2,4 MS/s e da 192 kS/s, pacchetto Linrad da 1416 byte con coniugato e segno alternato.
// IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): livello automatico,
// pacchetti in passo con l'orologio e centro del ricevitore. La catena intera con i decoder veri sta in
// test_nbm_iq_map65 e test_nbm_iq_qmap.
#include <QtTest>
#include <cstring>
#include <functional>
#include <random>
#include "Audio/NbmIqOut.hpp"
#include "Network/LinradSequence.hpp"

namespace
{
  // potenza del tono a f Hz nell'uscita a 96 kHz (DFT su un tratto, dopo il transitorio dei filtri)
  double powerAt (std::vector<std::complex<float>> const& y, double f, size_t from)
  {
    std::complex<double> acc {0, 0};
    size_t n = 0;
    for (size_t i = from; i < y.size (); ++i, ++n)
      acc += std::complex<double> (y[i]) * std::polar (1.0, -2 * M_PI * f * double (i) / 96000.0);
    return n ? std::norm (acc) / double (n * n) : 0.0;
  }

  // un secondo di tono complesso a offsetHz dal centro del flusso
  std::vector<std::complex<float>> tone (double fs, double offsetHz, int n)
  {
    std::vector<std::complex<float>> x (static_cast<size_t> (n));
    for (int i = 0; i < n; ++i) x[size_t (i)] = std::complex<float> (std::polar (0.5, 2 * M_PI * offsetHz * i / fs));
    return x;
  }

  // rumore a 96 kHz con questo valore efficace, e se serve una portante
  std::vector<std::complex<float>> noise96 (int n, double rms, double carrier = 0, unsigned seed = 1)
  {
    std::mt19937 rng {seed};
    std::normal_distribution<float> g {0.0f, float (rms / std::sqrt (2.0))};
    std::vector<std::complex<float>> x (static_cast<size_t> (n));
    for (int i = 0; i < n; ++i)
      x[size_t (i)] = std::complex<float> {g (rng), g (rng)} + std::complex<float> (std::polar (carrier, 2 * M_PI * 0.1 * i));
    return x;
  }

  // i pacchetti usciti: numero di blocco e campioni (con il guadagno, tolti coniugato e segno alternato)
  struct Sink
  {
    std::vector<std::uint16_t> blocks;
    std::vector<std::complex<float>> samples;
    bool full {false};
    bool operator () (char const * bytes, int size)
    {
      if (full) return false;
      if (size != nbm::linrad::Bytes) return true;
      std::uint16_t blk;
      std::memcpy (&blk, bytes + 20, 2);
      blocks.push_back (blk);
      for (int i = 0; i < nbm::linrad::Pairs; ++i)
        {
          float re, im;
          std::memcpy (&re, bytes + 24 + 8 * i, 4);
          std::memcpy (&im, bytes + 28 + 8 * i, 4);
          if ((i & 1) == 0) {re = -re; im = -im;}
          samples.push_back ({re, -im});
        }
      return true;
    }
    // campioni a zero consecutivi piu' lunghi
    int longestSilence () const
    {
      int run = 0, best = 0;
      for (auto const& s : samples)
        {
          run = s == std::complex<float> {0, 0} ? run + 1 : 0;
          best = std::max (best, run);
        }
      return best;
    }
  };

  std::int64_t constexpr Start {1000000LL * 60000 + 5000};   // 5 secondi dentro un minuto

  // Un ricevitore finto che scrive in ogni campione l'ora in cui l'ha preso (la fase fa un giro ogni 20 secondi), e un
  // programma che conta come MAP65 e QMAP (soundin.cpp): i campioni dall'inizio del minuto, silenzio per i blocchi che mancano
  struct Timing
  {
    static int constexpr Turn {20 * 96000};
    struct Packet
    {
      double clock;                    // secondi da Start: l'ora che il programma da' al primo campione
      double error;                    // l'ora vera meno quella
      bool signal;
    };
    std::vector<Packet> packets;
    std::int64_t minute {-1};
    int count {0};
    LinradSequence sequence;

    static std::vector<std::complex<float>> const& clock ()
    {
      static auto const table = [] {
          std::vector<std::complex<float>> t (static_cast<size_t> (Turn));
          for (int i = 0; i < Turn; ++i) t[size_t (i)] = std::complex<float> (std::polar (1e-3, 2 * M_PI * i / Turn));
          return t;
        } ();
      return table;
    }

    bool operator () (char const * bytes, int)
    {
      std::int32_t ms;
      std::uint16_t block;
      float re, im;
      std::memcpy (&ms, bytes + 8, 4);
      std::memcpy (&block, bytes + 20, 2);
      std::memcpy (&re, bytes + 24, 4);
      std::memcpy (&im, bytes + 28, 4);
      std::int64_t const now = Start / 86400000 * 86400000 + ms;
      if (now / 60000 != minute) count = 0;
      minute = now / 60000;
      int const lost = sequence.missing (block);
      if (lost < 0 || LinradSequence::early (now % 60000, 96000, count)) return true;
      count += LinradSequence::fill (lost, now % 60000, nbm::linrad::Pairs, 96000, count) * nbm::linrad::Pairs;
      double const at = double (minute * 60000 - Start) / 1000.0 + count / 96000.0;
      double const phase = std::arg (std::complex<double> {-re, im});   // il primo campione: coniugato e cambiato di segno
      packets.push_back ({at, std::remainder (phase / (2 * M_PI) * 20 - at, 20.0), re != 0 || im != 0});
      count += nbm::linrad::Pairs;
      return true;
    }

    // Blocchi lunghi length (secondi, puo' cambiare mentre va), un giro ogni 20 ms. Fra stopFrom e stopTo non arriva niente:
    // quei blocchi vanno persi, o arrivano dopo, un pezzo per giro
    static Timing run (std::function<double (double)> length, int seconds, double stopFrom = 0, double stopTo = 0, bool lost = false)
    {
      Timing program;
      nbm::LinradStream stream;
      stream.setCenter (144125000.0);
      std::vector<std::complex<float>> ready;
      std::int64_t made = 0;
      for (int ms = 0; ms < seconds * 1000; ms += 20)
        {
          double const now = ms / 1000.0;
          bool const stopped = now > stopFrom && now <= stopTo;
          size_t const block = size_t (length (now) * 96000);
          for (; made + std::int64_t (block) <= ms * 96LL; made += std::int64_t (block))
            if (!stopped || !lost)
              for (size_t i = 0; i < block; ++i) ready.push_back (clock ()[(size_t (made) + i) % size_t (Turn)]);
          size_t const n = stopped ? 0 : std::min (ready.size (), std::max<size_t> (block, 38400));
          stream.feed (ready.data (), n, Start + ms, false, std::ref (program));
          ready.erase (ready.begin (), ready.begin () + std::ptrdiff_t (n));
        }
      return program;
    }

    // secondi di segnale fra from e to, e quanto e' fuori posto al massimo
    double signal (double from, double to) const
    {
      int n = 0;
      for (auto const& p : packets) if (p.signal && p.clock >= from && p.clock < to) ++n;
      return n * nbm::linrad::Pairs / 96000.0;
    }
    double worst (double from, double to) const
    {
      double w = 0;
      for (auto const& p : packets) if (p.signal && p.clock >= from && p.clock < to && std::abs (p.error) > std::abs (w)) w = p.error;
      return w;
    }
  };
}

class TestNbmIqOut : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  // SDR a 2,4 MS/s centrato 300 kHz sotto l'uscita: un segnale 20 kHz sopra il centro dell'uscita esce a +20 kHz
  void tone_in_band ()
  {
    double const fs = 2400000, center = 100e6, out = center + 300000;
    nbm::IqOut q {fs, center, out};
    QVERIFY (q.inBand ());
    QCOMPARE (q.decimation (), 12);
    auto const x = tone (fs, 320000, int (fs));
    std::vector<std::complex<float>> y;
    for (int i = 0; i < int (fs); i += 4800) q.process (x.data () + i, 4800, y);   // a blocchi come i motori
    QVERIFY (std::abs (int (y.size ()) - 96000) < 300);
    double const want = powerAt (y, 20000, 2000), image = powerAt (y, -20000, 2000), other = powerAt (y, 7000, 2000);
    QVERIFY2 (std::abs (10 * std::log10 (want / 0.25)) < 0.5, "guadagno 1 nella banda");
    QVERIFY2 (10 * std::log10 (want / (image + 1e-30)) > 60, "niente immagine");
    QVERIFY2 (10 * std::log10 (want / (other + 1e-30)) > 60, "niente spurie");
  }

  // un segnale forte 150 kHz fuori dal centro dell'uscita non ricade dentro i +-44 kHz
  void tone_out_of_band ()
  {
    double const fs = 2400000, center = 100e6, out = center;
    nbm::IqOut q {fs, center, out};
    auto const x = tone (fs, 150000, int (fs));
    std::vector<std::complex<float>> y;
    q.process (x.data (), int (x.size ()), y);
    double total = 0;
    for (size_t i = 2000; i < y.size (); ++i) total += std::norm (std::complex<double> (y[i]));
    total /= double (y.size () - 2000);
    QVERIFY2 (10 * std::log10 (total / 0.25 + 1e-30) < -60, "fuori banda attenuato di 60 dB");
  }

  void rate_from_192k ()
  {
    nbm::IqOut q {192000, 0, 0};
    QCOMPARE (q.decimation (), 1);
    auto const x = tone (192000, 1000, 192000);
    std::vector<std::complex<float>> y;
    q.process (x.data (), int (x.size ()), y);
    QVERIFY (std::abs (int (y.size ()) - 96000) < 100);
    QVERIFY (std::abs (10 * std::log10 (powerAt (y, 1000, 1000) / 0.25)) < 0.5);
  }

  void band_limits ()
  {
    QVERIFY (!nbm::IqOut (48000, 0, 0).rateOk ());                   // scheda audio a 48 kHz: troppo stretta
    QVERIFY (nbm::IqOut (2400000, 0, 1100000).inBand ());
    QVERIFY (!nbm::IqOut (2400000, 0, 1160000).inBand ());           // i 96 kHz uscirebbero dal bordo
    nbm::IqOut q {2400000, 0, 2000000};
    QVERIFY (!q.inBand ());
    q.setCenter (1500000);                                            // l'SDR si sposta: l'uscita torna dentro
    QVERIFY (q.inBand ());
  }

  void linrad_packet ()
  {
    std::complex<float> s[nbm::linrad::Pairs];
    for (auto& v : s) v = {1.0f, 2.0f};
    char pkt[nbm::linrad::Bytes];
    nbm::linrad::pack (pkt, 144.125, 3723000, 513, s, 10.0f);
    QCOMPARE (nbm::linrad::Bytes, 1416);
    double mhz; std::int32_t ms; float rate; std::uint16_t blk; std::int8_t nrx; float re0, im0, re1, im1;
    std::memcpy (&mhz, pkt, 8);
    std::memcpy (&ms, pkt + 8, 4);
    std::memcpy (&rate, pkt + 12, 4);
    std::memcpy (&blk, pkt + 20, 2);
    std::memcpy (&nrx, pkt + 22, 1);
    std::memcpy (&re0, pkt + 24, 4);
    std::memcpy (&im0, pkt + 28, 4);
    std::memcpy (&re1, pkt + 32, 4);
    std::memcpy (&im1, pkt + 36, 4);
    QCOMPARE (mhz, 144.125);
    QCOMPARE (ms, 3723000);
    QCOMPARE (rate, 96000.0f);
    QCOMPARE (int (blk), 513);
    QCOMPARE (int (nrx), -1);                                         // un ricevitore, dati float (QMAP e MAP65)
    QCOMPARE (re0, -10.0f);                                           // campione pari: coniugato e cambiato di segno
    QCOMPARE (im0, 20.0f);
    QCOMPARE (re1, 10.0f);                                            // campione dispari: solo coniugato
    QCOMPARE (im1, -20.0f);
  }

  // voce 565: a 96 kS/s un centro non al kHz intero resta in banda (MAP65 e QMAP usano +-45 kHz)
  void band_at_96k ()
  {
    QVERIFY (nbm::IqOut (96000, 144125437, 144125000).inBand ());
    QVERIFY (!nbm::IqOut (96000, 144128000, 144125000).inBand ());
  }

  // il rumore esce sempre allo stesso livello, qualunque sia il ricevitore e anche con una portante forte
  void level_data ()
  {
    QTest::addColumn<double> ("rms");
    QTest::addColumn<double> ("carrier");
    QTest::newRow ("TCI") << 1e-6 << 0.0;
    QTest::newRow ("IC-7610") << 2e-5 << 0.0;
    QTest::newRow ("SDRplay") << 5e-3 << 0.0;
    QTest::newRow ("portante forte") << 1e-4 << 0.1;
  }
  void level ()
  {
    QFETCH (double, rms);
    QFETCH (double, carrier);
    nbm::IqLevel level;
    auto const x = noise96 (96000, rms, carrier);
    level.feed (x.data (), x.size (), 1);
    QVERIFY2 (std::abs (20 * std::log10 (level.noise () / rms)) < 0.7, qPrintable (QString::number (level.noise ())));
    QVERIFY (std::abs (20 * std::log10 (level.gain () * rms / nbm::IqLevel::Target)) < 0.7);
  }

  // dentro il minuto il guadagno sta fermo (un salto rovinerebbe la decodifica); cambia al minuto dopo, o subito se il
  // rumore si sposta di oltre 10 dB; col livello fermo non cambia mai
  void level_holds_inside_the_minute ()
  {
    auto const quiet = noise96 (96000, 1e-4), louder = noise96 (96000, 2e-4, 0, 2), much = noise96 (4 * 96000, 1e-2, 0, 3);
    nbm::IqLevel level;
    level.feed (quiet.data (), quiet.size (), 1);
    double const first = level.gain ();
    level.feed (louder.data (), louder.size (), 1);
    QCOMPARE (level.gain (), first);
    level.feed (louder.data (), louder.size (), 2);
    level.feed (louder.data (), louder.size (), 3);
    QVERIFY (level.gain () < 0.6 * first);
    double const second = level.gain ();
    level.feed (much.data (), much.size (), 3);
    QVERIFY (level.gain () < 0.05 * second);

    nbm::IqLevel held;
    held.setHold (true);
    held.feed (quiet.data (), quiet.size (), 1);
    double const fixed = held.gain ();
    held.feed (much.data (), much.size (), 2);
    held.feed (much.data (), much.size (), 3);
    QCOMPARE (held.gain (), fixed);
  }

  // sorgente regolare: tutti i campioni, blocchi in fila, niente silenzio in mezzo
  void stream_regular ()
  {
    nbm::LinradStream stream;
    stream.setCenter (144125437.0);
    QCOMPARE (stream.center (), 144125000.0);
    Sink sink;
    auto const x = noise96 (1920, 1e-3);
    for (int i = 0; i < 500; ++i) stream.feed (x.data (), x.size (), Start + 20 * i, false, std::ref (sink));
    QCOMPARE (int (sink.samples.size ()), 500 * 1920 / nbm::linrad::Pairs * nbm::linrad::Pairs);
    for (size_t i = 1; i < sink.blocks.size (); ++i) QCOMPARE (int (sink.blocks[i]), int (sink.blocks[i - 1]) + 1);
    QVERIFY (sink.longestSilence () < 5);
  }

  // il ricevitore si ferma 3 secondi e poi manda in un colpo quello che aveva in memoria: al posto del buco c'e'
  // silenzio, i campioni vecchi si scartano e a fine minuto il conto torna con l'orologio
  void stream_source_stops ()
  {
    nbm::LinradStream stream;
    stream.setCenter (144125000.0);
    Sink sink;
    auto const x = noise96 (1920, 1e-3), burst = noise96 (3 * 96000, 1e-3, 0, 4);
    std::int64_t t = Start;
    for (int i = 0; i < 100; ++i, t += 20) stream.feed (x.data (), x.size (), t, false, std::ref (sink));
    for (int i = 0; i < 150; ++i, t += 20) stream.feed (nullptr, 0, t, false, std::ref (sink));
    int const silence = sink.longestSilence ();
    QVERIFY2 (silence > 2.4 * 96000 && silence < 3.1 * 96000, qPrintable (QString::number (silence)));
    stream.feed (burst.data (), burst.size (), t, false, std::ref (sink));
    for (int i = 0; i < 100; ++i, t += 20) stream.feed (x.data (), x.size (), t, false, std::ref (sink));
    double const seconds = double (sink.samples.size ()) / 96000.0, clock = double (t - Start) / 1000.0;
    QVERIFY2 (std::abs (seconds - clock) < 0.6, qPrintable (QString {"%1 s di campioni in %2 s"}.arg (seconds).arg (clock)));
    for (size_t i = 1; i < sink.blocks.size (); ++i) QCOMPARE (int (sink.blocks[i]), int (sink.blocks[i - 1]) + 1);
  }

  // ricevitore spento da oltre 5 minuti: niente piu' pacchetti (MAP65 e QMAP lo dicono); poi si riparte
  void stream_gives_up_and_restarts ()
  {
    nbm::LinradStream stream;
    stream.setCenter (144125000.0);
    Sink sink;
    auto const x = noise96 (1920, 1e-3);
    std::int64_t t = Start;
    for (int i = 0; i < 100; ++i, t += 20) stream.feed (x.data (), x.size (), t, false, std::ref (sink));
    for (; t < Start + 330000; t += 100) stream.feed (nullptr, 0, t, false, std::ref (sink));
    QVERIFY (!stream.running ());
    size_t const before = sink.blocks.size ();
    QCOMPARE (stream.feed (nullptr, 0, t, false, std::ref (sink)), 0);
    stream.feed (x.data (), x.size (), t + 20, false, std::ref (sink));
    QVERIFY (stream.running ());
    QCOMPARE (int (sink.blocks.size () - before), 11);          // 1920 campioni: 11 pacchetti, niente arretrati
  }

  // nella propria trasmissione escono zeri, e i tempi non cambiano
  void stream_mute ()
  {
    nbm::LinradStream stream;
    stream.setCenter (144125000.0);
    Sink sink;
    auto const x = noise96 (1920, 1e-3);
    for (int i = 0; i < 300; ++i) stream.feed (x.data (), x.size (), Start + 20 * i, i >= 100 && i < 200, std::ref (sink));
    QVERIFY (std::abs (sink.longestSilence () - 192000) < 10);
    QCOMPARE (int (sink.samples.size ()), 300 * 1920 / nbm::linrad::Pairs * nbm::linrad::Pairs);
  }

  // rete bloccata: si tiene poco piu' di un secondo, il resto manca ma si vede dal numero di blocco
  void stream_network_blocked ()
  {
    nbm::LinradStream stream;
    stream.setCenter (144125000.0);
    Sink sink;
    auto const x = noise96 (1920, 1e-3);
    std::int64_t t = Start;
    for (int i = 0; i < 50; ++i, t += 20) stream.feed (x.data (), x.size (), t, false, std::ref (sink));
    size_t const at = sink.blocks.size ();
    sink.full = true;
    for (int i = 0; i < 500; ++i, t += 20) stream.feed (x.data (), x.size (), t, false, std::ref (sink));
    sink.full = false;
    stream.feed (x.data (), x.size (), t, false, std::ref (sink));
    int const jump = int (sink.blocks[at]) - int (sink.blocks[at - 1]) - 1;
    QVERIFY2 (jump > 7 * 96000 / nbm::linrad::Pairs, qPrintable (QString::number (jump)));
    // numero di blocco x 174 = campioni passati: il ricevente sa quanti ne mancano
    double const counted = double (sink.blocks.back () - sink.blocks.front () + 1) * nbm::linrad::Pairs;
    QVERIFY (std::abs (counted - 551 * 1920.0) < 2 * nbm::linrad::Pairs);
  }

  // NBMODES fermo due secondi a cavallo del minuto: quelli del minuto prima non finiscono all'inizio del nuovo
  void stream_stops_across_the_minute ()
  {
    nbm::LinradStream stream;
    stream.setCenter (144125000.0);
    Sink sink;
    auto const x = noise96 (1920, 1e-3), burst = noise96 (2 * 96000, 1e-3, 0, 5);
    std::int64_t t = Start + 52000;                              // secondo 57
    for (int i = 0; i < 100; ++i, t += 20) stream.feed (x.data (), x.size (), t, false, std::ref (sink));
    size_t const before = sink.samples.size ();
    t += 1980;                                                   // un secondo dentro il minuto nuovo, tutto in un colpo
    stream.feed (burst.data (), burst.size (), t, false, std::ref (sink));
    double const late = double (sink.samples.size () - before) / 96000.0 - double (t % 60000) / 1000.0;
    QVERIFY2 (std::abs (late) < 0.26, qPrintable (QString::number (late)));
  }

  // NBMODES fermo due secondi e mezzo con la rete libera: escono tutti i campioni
  void stream_long_stop_loses_nothing ()
  {
    nbm::LinradStream stream;
    stream.setCenter (144125000.0);
    Sink sink;
    auto const x = noise96 (1920, 1e-3), burst = noise96 (240000, 1e-3, 0, 6);
    std::int64_t t = Start;
    for (int i = 0; i < 50; ++i, t += 20) stream.feed (x.data (), x.size (), t, false, std::ref (sink));
    t += 2480;
    stream.feed (burst.data (), burst.size (), t, false, std::ref (sink));
    QCOMPARE (int (sink.samples.size ()), (50 * 1920 + 240000) / nbm::linrad::Pairs * nbm::linrad::Pairs);
    for (size_t i = 1; i < sink.blocks.size (); ++i) QCOMPARE (int (sink.blocks[i]), int (sink.blocks[i - 1]) + 1);
  }

  // Le DLL ExtIO possono mandare blocchi di 2-3 secondi (revisione: sopra il mezzo secondo se ne perdeva una gran parte, e il
  // resto finiva fuori posto): nel minuto manca solo quello che non e' ancora arrivato quando finisce
  void stream_long_blocks_data ()
  {
    QTest::addColumn<double> ("length");
    for (double s : {0.02, 0.1, 0.3, 0.5, 0.55, 0.68, 1.0, 2.1, 2.7})
      QTest::newRow (qPrintable (QString {"%1 s"}.arg (s))) << s;
  }
  void stream_long_blocks ()
  {
    QFETCH (double, length);
    auto const t = Timing::run ([=] (double) {return length;}, 180);
    for (double minute : {55.0, 115.0})                          // Start e' al secondo 5
      {
        double const signal = t.signal (minute, minute + 60), worst = t.worst (minute, minute + 60);
        QVERIFY2 (signal > 60 - length - 0.1, qPrintable (QString::number (signal)));
        QVERIFY2 (std::abs (worst) < 0.27, qPrintable (QString::number (worst)));
      }
    for (auto const& p : t.packets) QVERIFY (p.signal);
  }

  // Un buco di tre secondi al secondo 20 del minuto, coi blocchi persi o arrivati in ritardo un pezzo per volta: appena la
  // sorgente e' di nuovo in passo ogni campione e' al suo posto, e il buco non si allarga
  void stream_hole_data ()
  {
    QTest::addColumn<double> ("length");
    QTest::addColumn<bool> ("lost");
    for (double s : {0.02, 0.1, 0.4, 0.68, 2.1})
      for (bool lost : {false, true})
        QTest::newRow (qPrintable (QString {"%1 s, %2"}.arg (s).arg (lost ? "persi" : "in ritardo"))) << s << lost;
  }
  void stream_hole ()
  {
    QFETCH (double, length);
    QFETCH (bool, lost);
    auto const t = Timing::run ([=] (double) {return length;}, 118, 75, 78, lost);
    double const back = 78 + 2 * length + 0.2;
    double const signal = t.signal (55, 115), worst = t.worst (back, 115);
    QVERIFY2 (std::abs (worst) < 0.13, qPrintable (QString::number (worst)));
    QVERIFY2 (signal > 60 - 3 - 3 * length - 0.2, qPrintable (QString::number (signal)));
  }

  // il buco a cavallo del minuto, col programma fermo anche lui: il minuto nuovo parte dal suo inizio
  void stream_hole_across_the_minute ()
  {
    for (double length : {0.02, 0.1, 2.1})
      for (bool lost : {false, true})
        {
          auto const t = Timing::run ([=] (double) {return length;}, 118, 53, 58, lost);
          double const signal = t.signal (55, 115), worst = t.worst (58 + 2 * length + 0.2, 115);
          QVERIFY2 (std::abs (worst) < 0.13, qPrintable (QString {"%1 s: %2"}.arg (length).arg (worst)));
          QVERIFY2 (signal > 60 - 3 - 3 * length - 0.2, qPrintable (QString {"%1 s: %2"}.arg (length).arg (signal)));
        }
  }

  // «Buffer Size» cambiato nella finestra della DLL mentre riceve: si perde al piu' il primo blocco lungo
  void stream_blocks_grow ()
  {
    auto const t = Timing::run ([] (double now) {return now < 75 ? 0.1 : 2.1;}, 118);
    double const signal = t.signal (55, 115), worst = t.worst (80, 115);
    QVERIFY2 (std::abs (worst) < 0.13, qPrintable (QString::number (worst)));
    QVERIFY2 (signal > 60 - 2 * 2.1 - 0.2, qPrintable (QString::number (signal)));
  }

  // un ricevitore che manda un valore non valido: ai due programmi arriva zero (cancellerebbe tutto il minuto)
  void stream_without_broken_values ()
  {
    nbm::LinradStream stream;
    stream.setCenter (144125000.0);
    Sink sink;
    auto x = noise96 (9600, 1e-3);
    x[5000] = {std::numeric_limits<float>::quiet_NaN (), 0};
    x[7000] = {0, std::numeric_limits<float>::infinity ()};
    for (int i = 0; i < 20; ++i) stream.feed (x.data (), x.size (), Start + 100 * i, false, std::ref (sink));
    QVERIFY (sink.samples.size () > 180000);
    for (auto const& s : sink.samples) QVERIFY (std::isfinite (s.real ()) && std::isfinite (s.imag ()));
  }

  // il centro del ricevitore: la riga dello zero fuori dai 90 kHz se si puo', gli altri canali sempre dentro
  void receiver_centre ()
  {
    double c = 0;
    QVERIFY (nbm::iqOutCenter (144125000, 192000, {}, c));
    QCOMPARE (c, 144078000.0);
    QVERIFY (nbm::iqOutCenter (144125000, 2000000, {}, c));
    QCOMPARE (c, 143625000.0);
    QVERIFY (nbm::iqOutCenter (144125000, 96000, {}, c));
    QCOMPARE (c, 144125000.0);
    QVERIFY (!nbm::iqOutCenter (144125000, 48000, {}, c));
    // un canale a 144,360 con 384 kS/s: ci stanno tutti e due solo col centro in mezzo
    QVERIFY (nbm::iqOutCenter (144125000, 384000, {{144360050, 144364950}}, c));
    QVERIFY (c - 192000 <= 144079000.5 && c + 192000 >= 144364949.5);
    c = 7;
    QVERIFY (!nbm::iqOutCenter (144125000, 192000, {{144360050, 144364950}}, c));
    QCOMPARE (c, 7.0);
  }
};

QTEST_GUILESS_MAIN (TestNbmIqOut)
#include "test_nbm_iq_out.moc"
