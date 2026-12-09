// IC8TEM-Claude (9/12, COMMIT-MANCANTI voce 96): mskrtd chiamato da due thread insieme.
// Nel programma hspec (tempo reale MSK144, thread principale) e nbm_msk144_pick (clic e decodifica automatica
// di fine periodo del display MS, thread a parte) chiamano lo stesso mskrtd, che ha stato 'save' (cdat, rumore,
// dupe-check). Nel log di IC8FAX del 9/12 il clic sul periodo 161630 restituiva «CQ IK8IUQ», che stava solo nel
// periodo 161700 in corso: le righe del periodo nuovo uscivano con l'ora del periodo vecchio.
// Qui un thread fa il tempo reale (hspec) su un WAV con un ping decodificabile, l'altro fa il clic su rumore puro.
//  - il clic su rumore non deve mai restituire il messaggio del tempo reale;
//  - le righe del tempo reale devono essere le stesse con e senza clic in parallelo (il clic lavora su una copia
//    dello stato: dupe-check, periodo e rumore del tempo reale non cambiano);
//  - il tempo reale non deve aspettare il clic intero (lock per finestra, non per clic).
#include <QtTest>

#include <QFile>
#include <QTemporaryDir>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstring>
#include <thread>
#include <vector>

#ifndef MSK144_SAMPLES
#define MSK144_SAMPLES ""
#endif

using charlen = std::size_t;

extern "C"
{
  void hspec_ (short * id2, int * k, int * nutc0, int * ntrpdepth, int * nrxfreq, int * ntol, bool * bmsk144,
               bool * btrain, double const * pcoeffs, int * ingain, char * mycall, char * hiscall, bool * bshmsg,
               bool * bswl, char const * datadir, float * green, float * s, int * jh, float * pxmax,
               float * dbNoGain, char * line, charlen, charlen, charlen, charlen);
  void nbm_msk144_pick_ (short * id2, int * npts, float * t0, float * t1, int * nutc, int * ntol, int * nrx,
                         int * ndepth, double const * pcoeffs, char * mycall, char * hiscall, char const * datadir,
                         char * lines, int * nlines, charlen, charlen, charlen, charlen);
}

namespace
{
  constexpr int kBlock = 3584;
  constexpr int kPeriod = 30 * 12000;

  struct Live
  {
    std::vector<short> id2 = std::vector<short> (120 * 12000, 0);
    std::vector<float> green = std::vector<float> (703, 0.f);
    std::vector<float> s = std::vector<float> (64 * 703, 0.f);
    QByteArray dir;
  };

  QStringList livePass (Live & live, std::vector<short> const& audio, double * worstMs = nullptr)
  {
    QStringList out;
    int const n = std::min<int> (audio.size (), kPeriod);
    std::copy (audio.begin (), audio.begin () + n, live.id2.begin ());
    double coeffs[5] = {0, 0, 0, 0, 0};
    for (int k = kBlock; k <= n; k += kBlock)
      {
        int kk = k, nutc0 = 120500, trp = 15 + 1000 * 3, rx = 1500, ntol = 500, ingain = 0, jh = 0;
        bool msk = true, train = false, shmsg = true, swl = false;
        float pxmax = 0.f, db = 0.f;
        char line[80];
        line[0] = 0;
        QByteArray my ("K1JT        "), his ("            ");
        auto const t = std::chrono::steady_clock::now ();
        hspec_ (live.id2.data (), &kk, &nutc0, &trp, &rx, &ntol, &msk, &train, coeffs, &ingain, my.data (), his.data (),
                &shmsg, &swl, live.dir.constData (), live.green.data (), live.s.data (), &jh, &pxmax, &db, line,
                12, 12, live.dir.size (), 80);
        double const ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now () - t).count ();
        if (worstMs && ms > *worstMs) *worstMs = ms;
        if (line[0]) out << QString::fromLatin1 (line, 62).trimmed ();
      }
    return out;
  }

  std::vector<short> noise (int n)
  {
    std::vector<short> v (n);
    quint32 x = 12345u;
    for (auto & s : v)
      {
        int sum = 0;
        for (int i = 0; i < 4; ++i)
          {
            x = x * 1664525u + 1013904223u;
            sum += int (x >> 24) - 128;
          }
        s = short (sum * 2);   // rumore circa gaussiano, rms ~300
      }
    return v;
  }

  QStringList pick (std::vector<short> & audio, float t0, float t1, int nutc, QByteArray const& dir)
  {
    int npts = audio.size (), ntol = 500, rx = 1500, depth = 3, n = 0;
    double coeffs[5] = {0, 0, 0, 0, 0};
    QByteArray my ("K1JT        "), his ("            "), lines (20 * 80, ' ');
    nbm_msk144_pick_ (audio.data (), &npts, &t0, &t1, &nutc, &ntol, &rx, &depth, coeffs, my.data (), his.data (),
                      dir.constData (), lines.data (), &n, 12, 12, dir.size (), 80);
    QStringList out;
    for (int i = 0; i < n; ++i) out << QString::fromLatin1 (lines.mid (i * 80, 62)).trimmed ();
    return out;
  }
}

class TestMskrtdThreads : public QObject
{
  Q_OBJECT

  std::vector<short> wav_;
  QTemporaryDir tmp_;
  QByteArray dir_;

private Q_SLOTS:
  void initTestCase ()
  {
    QString const path = QStringLiteral (MSK144_SAMPLES) + QStringLiteral ("/181211_120500.wav");
    QFile f {path};
    if (QStringLiteral (MSK144_SAMPLES).isEmpty () || !f.open (QIODevice::ReadOnly))
      QSKIP ("samples/MSK144/181211_120500.wav non c'e'");
    auto const b = f.readAll ();
    QVERIFY (b.size () > 44 + 12000 * 10);   // il campione e' un periodo da 15 s
    wav_.resize ((b.size () - 44) / 2);
    std::memcpy (wav_.data (), b.constData () + 44, wav_.size () * 2);
    QVERIFY (tmp_.isValid ());
    dir_ = tmp_.path ().toLocal8Bit ();
  }

  // il tempo reale da solo decodifica il ping di K1JT WA4CQG (controllo del banco)
  void liveAloneDecodesThePing ()
  {
    Live live;
    live.dir = dir_;
    auto const lines = livePass (live, wav_);
    QVERIFY2 (lines.join ('\n').contains ("K1JT WA4CQG"), qPrintable (lines.join ('\n')));
  }

  // il clic sul ping restituisce il ping con l'ora del periodo cliccato
  void pickOnThePingDecodesIt ()
  {
    std::vector<short> a (wav_.begin (), wav_.begin () + std::min<std::size_t> (wav_.size (), kPeriod));
    auto const lines = pick (a, 8.0f, 9.6f, 120500, dir_);
    QVERIFY2 (lines.join ('\n').contains ("K1JT WA4CQG"), qPrintable (lines.join ('\n')));
    QVERIFY (lines.first ().startsWith ("120500"));
  }

  // tempo reale e clic insieme: il clic su rumore non restituisce mai il ping del tempo reale, il tempo reale
  // da' le stesse righe che da solo e non resta fermo per un clic intero
  void concurrentPickNeverReturnsLiveLines ()
  {
    Live alone;
    alone.dir = dir_;
    auto const reference = livePass (alone, wav_);
    QVERIFY (!reference.isEmpty ());

    std::atomic<bool> stop {false};
    std::atomic<int> picks {0};
    QStringList leaked;
    double pickMs = 0.;
    std::thread clicker ([&] {
        auto quiet = noise (int (std::min<std::size_t> (wav_.size (), kPeriod)));
        while (!stop.load ())
          {
            auto const t = std::chrono::steady_clock::now ();
            auto const got = pick (quiet, 0.0f, 15.0f, 120430, dir_);   // clic sul periodo intero
            pickMs = std::max (pickMs, std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now () - t).count ());
            leaked << got;
            ++picks;
          }
      });

    Live live;
    live.dir = dir_;
    QStringList differences;
    double worstMs = 0.;
    for (int pass = 0; pass < 3; ++pass)
      {
        auto const lines = livePass (live, wav_, &worstMs);
        if (lines != reference) differences << QString ("passata %1: %2").arg (pass).arg (lines.join (" | "));
      }
    stop = true;
    clicker.join ();

    qInfo ("clic completi: %d, clic piu' lungo %.0f ms, blocco hspec piu' lungo %.0f ms", picks.load (), pickMs, worstMs);
    QVERIFY2 (picks.load () > 0, "il clic non ha girato");
    QVERIFY2 (leaked.isEmpty (), qPrintable ("il clic su rumore ha restituito: " + leaked.join (" | ")));
    QVERIFY2 (differences.isEmpty (), qPrintable ("righe del tempo reale diverse da quelle senza clic: "
                                                  + reference.join (" | ") + " / " + differences.join (" / ")));
    // il tempo reale aspetta al piu' una finestra del clic, non il clic intero
    if (pickMs > 300.) QVERIFY2 (worstMs < pickMs / 2, qPrintable (QString ("hspec fermo %1 ms, clic %2 ms").arg (worstMs).arg (pickMs)));
  }
};

QTEST_GUILESS_MAIN (TestMskrtdThreads)
#include "test_mskrtd_threads.moc"
