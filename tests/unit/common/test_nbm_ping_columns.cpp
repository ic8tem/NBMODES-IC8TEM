// IC8TEM-Claude (10/12, voce 160): le colonne di pingSegments calcolate una volta sola (lib/nbm_pingfeatures.cpp,
// widgets/NbmPingDisplay.cpp) danno gli stessi segmenti del calcolo di prima, byte per byte (memcmp dei PingSegment,
// 88 byte senza riempimento), sia ricalcolando tutto sia allungando le colonne a blocchi audio da 3584 campioni come
// il display MS. Audio: rumore con ping sintetici, audio casuale uniforme e, se NBM_PING_WAVS indica una cartella,
// i WAV a 12000 Hz che contiene (MSK144 di msk144sim o audio di banda).
#include <QtTest>
#include <QDir>
#include <QFile>
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstring>
#include <random>
#include <vector>
#include "lib/nbm_pingfeatures.hpp"

namespace vecchio
{
  using nbm::PingSegment;
  // pingSegments com'era prima della voce 160 (copia esatta)
  namespace
  {
    constexpr int kFft = 512, kHop = 120, kLo = 9, kHi = 119;   // 200-2800 Hz, 23,4 Hz per bin
    void fft (std::vector<std::complex<float>> & a)
    {
      int const n = int (a.size ());
      for (int i = 1, j = 0; i < n; ++i)
        {
          int bit = n >> 1;
          for (; j & bit; bit >>= 1) j ^= bit;
          j ^= bit;
          if (i < j) std::swap (a[i], a[j]);
        }
      for (int len = 2; len <= n; len <<= 1)
        {
          float const ang = -2.f * float (M_PI) / len;
          std::complex<float> const wl {std::cos (ang), std::sin (ang)};
          for (int i = 0; i < n; i += len)
            {
              std::complex<float> w {1.f, 0.f};
              for (int j = 0; j < len / 2; ++j)
                {
                  auto const u = a[i + j], v = a[i + j + len / 2] * w;
                  a[i + j] = u + v;
                  a[i + j + len / 2] = u - v;
                  w *= wl;
                }
            }
        }
    }
  }

  std::vector<PingSegment> oldPingSegments (short const * x, int n, double minDb)
  {
    std::vector<PingSegment> out;
    int const cols = n >= kFft ? (n - kFft) / kHop + 1 : 0;
    if (cols < 10) return out;
    std::vector<std::vector<float>> spec (cols, std::vector<float> (kHi - kLo + 1));
    std::vector<float> pw (cols);
    std::vector<std::complex<float>> buf (kFft);
    std::vector<float> win (kFft);
    for (int i = 0; i < kFft; ++i) win[i] = 0.5f - 0.5f * std::cos (2 * float (M_PI) * i / (kFft - 1));
    for (int c = 0; c < cols; ++c)
      {
        for (int i = 0; i < kFft; ++i) buf[i] = {x[c * kHop + i] * win[i], 0.f};
        fft (buf);
        double s = 0;
        for (int b = kLo; b <= kHi; ++b)
          {
            float const p = std::norm (buf[b]) + 1e-3f;
            spec[c][b - kLo] = p;
            s += p;
          }
        pw[c] = float (10 * std::log10 (s));
      }
    std::vector<float> sorted = pw;
    std::nth_element (sorted.begin (), sorted.begin () + cols / 2, sorted.end ());
    float const noise = sorted[cols / 2];
    // segmenti: sopra rumore + minDb, buchi fino a 3 colonne (30 ms) uniti
    std::vector<std::pair<int, int>> segs;
    for (int c = 0; c < cols;)
      {
        if (pw[c] < noise + minDb) {++c; continue;}
        int e = c;
        while (true)
          {
            while (e < cols && pw[e] >= noise + minDb) ++e;
            int g = e;
            while (g < cols && g < e + 4 && pw[g] < noise + minDb) ++g;
            if (g < cols && g < e + 4) e = g; else break;
          }
        segs.push_back ({c, e});
        c = e;
      }
    for (auto const& sg : segs)
      {
        int const a = sg.first, b = sg.second;   // [a, b)
        int peak = a;
        for (int c = a; c < b; ++c) if (pw[c] > pw[peak]) peak = c;
        PingSegment s;
        s.t0 = (a * kHop + kFft / 2) / 12000.0;
        s.t1 = (b * kHop + kFft / 2) / 12000.0;
        s.tPeak = (peak * kHop + kFft / 2) / 12000.0;
        s.peakDb = pw[peak] - noise;
        // banda al picco: bin entro 10 dB dal bin massimo
        auto const& col = spec[peak];
        float const mx = *std::max_element (col.begin (), col.end ());
        int nb = 0;
        double cen = 0, tot = 0;
        for (int i = 0; i < int (col.size ()); ++i)
          {
            if (col[i] > mx / 10) ++nb;
            cen += i * col[i];
            tot += col[i];
          }
        s.freqHz = (kLo + cen / tot) * 12000.0 / kFft;
        // pendenza della frequenza (Hz/s): centroide delle colonne alte, regressione lineare
        double sx = 0, sy = 0, sxx = 0, sxy = 0, m = 0, sdev = 0, mean = 0;
        int high = 0;
        for (int c = a; c < b; ++c)
          {
            double ce = 0, to = 0;
            for (int i = 0; i < int (spec[c].size ()); ++i) {ce += i * spec[c][i]; to += spec[c][i];}
            double const t = c * kHop / 12000.0, f = (kLo + ce / to) * 12000.0 / kFft;
            double const w = std::max (0.0, double (pw[c] - noise));
            sx += w * t; sy += w * f; sxx += w * t * t; sxy += w * t * f; m += w;
            mean += pw[c];
            if (pw[c] > pw[peak] - 6) ++high;
          }
        mean /= (b - a);
        for (int c = a; c < b; ++c) sdev += (pw[c] - mean) * (pw[c] - mean);
        sdev = std::sqrt (sdev / (b - a));
        double const den = m * sxx - sx * sx;
        double const slope = (b - a) > 3 && den > 1e-9 ? (m * sxy - sx * sy) / den : 0.0;
        double const dur = (b - a) * kHop / 12000.0;
        s.f[0] = float (std::log10 (dur + 0.005));
        s.f[1] = float (s.peakDb / 20.0);
        s.f[2] = float (std::log10 ((peak - a) * kHop / 12000.0 + 0.005));
        s.f[3] = float (std::log10 ((b - peak) * kHop / 12000.0 + 0.005));
        s.f[4] = float (std::log10 (nb * 12000.0 / kFft + 1) - 2);
        s.f[5] = float (std::max (-3.0, std::min (3.0, slope / 20.0)));
        s.f[6] = float (sdev / 10.0);
        s.f[7] = float (double (high) / (b - a));
        s.f[8] = float ((s.freqHz - 1500.0) / 1000.0);
        // contesto: ±1,5 s attorno al segmento (un aereo sale e scende lentamente, una meteora no)
        int const ctx = int (1.5 * 12000 / kHop);
        double cs = 0;
        int cn = 0, cup = 0;
        for (int c = std::max (0, a - ctx); c < std::min (cols, b + ctx); ++c)
          {
            if (c >= a && c < b) continue;
            cs += pw[c] - noise;
            if (pw[c] > noise + 2) ++cup;
            ++cn;
          }
        s.f[9] = float (cn ? cs / cn / 5.0 : 0.0);
        s.f[10] = float (cn ? double (cup) / cn : 0.0);
        s.f[11] = float (std::log10 (s.peakDb / (((peak - a) * kHop / 12000.0) * 1000 + 1) + 0.01));
        out.push_back (s);
      }
    return out;
  }
}

static_assert (sizeof (nbm::PingSegment) == 88, "PingSegment senza riempimento: il memcmp confronta solo i dati");

class TestNbmPingColumns : public QObject
{
  Q_OBJECT

  static bool same (std::vector<nbm::PingSegment> const& a, std::vector<nbm::PingSegment> const& b)
  {
    return a.size () == b.size () && (a.empty () || std::memcmp (a.data (), b.data (), a.size () * sizeof a[0]) == 0);
  }

  // stesso percorso del display MS: colonne allungate a ogni blocco audio, segmenti dalle colonne gia' pronte
  struct Columns
  {
    std::vector<nbm::PingColumn> col;
    void extend (short const * x, int n)
    {
      int const want = nbm::pingColumnCount (n);
      for (int k = int (col.size ()); k < want; ++k) col.push_back (nbm::pingColumn (x + k * nbm::kPingColumnHop));
    }
    std::vector<nbm::PingSegment> segments (double minDb) const
    {
      return nbm::pingSegmentsFromColumns (col.data (), int (col.size ()), minDb);
    }
  };

  // n cresce a passi di 3584 (un blocco audio di fastSink), poi il periodo intero
  static int check (std::vector<short> const& x, QString const& what, bool everyFull)
  {
    Columns cols;
    int compared = 0, withSegs = 0;
    int const total = int (x.size ());
    for (int n = 3584;; n += 3584)
      {
        int const m = std::min (n, total);
        cols.extend (x.data (), m);
        for (double minDb : {1.5, 4.0})
          {
            auto const ref = vecchio::oldPingSegments (x.data (), m, minDb);
            auto const inc = cols.segments (minDb);
            if (!same (ref, inc))
              {
                qWarning ().noquote () << what << "n" << m << "minDb" << minDb << "vecchi" << ref.size () << "nuovi (colonne)" << inc.size ();
                return -1;
              }
            if (everyFull || m == total)
              {
                auto const full = nbm::pingSegments (x.data (), m, minDb);
                if (!same (ref, full))
                  {
                    qWarning ().noquote () << what << "n" << m << "minDb" << minDb << "pingSegments diversa";
                    return -1;
                  }
              }
            ++compared;
            if (!ref.empty ()) ++withSegs;
          }
        if (m == total) break;
      }
    qInfo ().noquote () << what << ":" << compared << "confronti," << withSegs << "con segmenti";
    return withSegs;
  }

  static std::vector<short> noiseWithPings (double seconds, unsigned seed)
  {
    std::mt19937 rng {seed};
    std::normal_distribution<double> g {0.0, 300.0};
    std::uniform_real_distribution<double> u {0.0, 1.0};
    std::vector<short> x (std::size_t (seconds * 12000));
    for (auto & v : x) v = short (std::lround (g (rng)));
    // ping: salita rapida e discesa esponenziale (meteora), uno lungo che sale e scende (aereo), una portante
    for (int i = 0; i < 14; ++i)
      {
        double const t0 = u (rng) * (seconds - 2), f = 600 + u (rng) * 1800, amp = 400 + u (rng) * 6000;
        double const len = i % 5 == 0 ? 1.5 : 0.05 + u (rng) * 0.4;
        for (int k = 0; k < int (len * 12000); ++k)
          {
            std::size_t const at = std::size_t (t0 * 12000) + std::size_t (k);
            if (at >= x.size ()) break;
            double const t = k / 12000.0;
            double const env = i % 5 == 0 ? std::sin (M_PI * t / len) : std::min (1.0, t / 0.005) * std::exp (-3 * t / len);
            double const fi = f + (i % 5 == 0 ? 40 * t : 0);
            x[at] = short (std::max (-32767.0, std::min (32767.0, x[at] + amp * env * std::sin (2 * M_PI * fi * t))));
          }
      }
    for (std::size_t k = std::size_t (0.3 * x.size ()); k < std::size_t (0.4 * x.size ()); ++k)
      x[k] = short (x[k] + 900 * std::sin (2 * M_PI * 1234.5 * k / 12000.0));
    return x;
  }

private Q_SLOTS:
  void synthetic_30s ()
  {
    QVERIFY (check (noiseWithPings (30, 160), "rumore e ping, 30 s", false) > 0);
  }

  void synthetic_15s_every_step ()
  {
    QVERIFY (check (noiseWithPings (15, 7), "rumore e ping, 15 s", true) > 0);
  }

  void random_uniform ()
  {
    std::mt19937 rng {42};
    std::uniform_int_distribution<int> d {-32768, 32767};
    std::vector<short> x (30 * 12000);
    for (auto & v : x) v = short (d (rng));
    QVERIFY (check (x, "casuale uniforme, 30 s", false) >= 0);
  }

  void short_inputs ()
  {
    std::vector<short> x (512 + 120 * 8, 1000);
    QVERIFY (nbm::pingSegments (x.data (), int (x.size ()), 4.0).empty ());   // meno di 10 colonne
    QCOMPARE (nbm::pingColumnCount (511), 0);
    QCOMPARE (nbm::pingColumnCount (512), 1);
    QCOMPARE (nbm::pingColumnCount (360000), 2996);
  }

  // NBM_PING_WAVS=<cartella>: tutti i WAV 12000 Hz mono 16 bit della cartella
  void wav_folder ()
  {
    auto const dir = qEnvironmentVariable ("NBM_PING_WAVS");
    if (dir.isEmpty ()) QSKIP ("NBM_PING_WAVS non impostata");
    int files = 0;
    for (auto const& name : QDir {dir}.entryList ({"*.wav"}, QDir::Files, QDir::Name))
      {
        QFile f {QDir {dir}.filePath (name)};
        QVERIFY (f.open (QIODevice::ReadOnly));
        auto const raw = f.readAll ();
        if (raw.size () < 46) continue;
        std::vector<short> x (std::size_t ((raw.size () - 44) / 2));
        std::memcpy (x.data (), raw.constData () + 44, x.size () * 2);
        if (x.size () > 30 * 12000) x.resize (30 * 12000);
        QVERIFY (check (x, name, false) >= 0);
        ++files;
      }
    QVERIFY (files > 0);
  }
};

QTEST_GUILESS_MAIN (TestNbmPingColumns)
#include "test_nbm_ping_columns.moc"
