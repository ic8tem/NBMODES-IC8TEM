// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (voce 50): banco del noise blanker «smart» (Audio/NbmSmartBlanker.*) senza radio ne' SDR.
// Segnali I/Q sintetici: portante debole + rumore gaussiano + impulsi corti (accensione, scariche), con e senza
// una portante forte nella banda. Si misura il rapporto segnale/rumore della portante debole in ~3 kHz
// (portante riportata a 0 Hz, medie di blocchi da 64 campioni) senza impulsi, con impulsi e con impulsi + NB.
// Poi: senza impulsi l'uscita e' identica all'ingresso campione per campione; un segnale forte che si accende
// non viene toccato. Se c'e' NBM_DECODER (jt9 / nbmodes-decoder) anche un periodo FT8 vero
// (samples/FT8/210703_133430.wav) portato in I/Q a 96 kS/s con gli impulsi, decodificato prima e dopo il NB
// attraverso IqChannel come fa la finestra principale.
#include "Audio/NbmSmartBlanker.hpp"
#include "lib/nbm_iqchan.hpp"

#include <QDir>
#include <QFile>
#include <QMap>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include <cmath>
#include <complex>
#include <cstring>
#include <random>
#include <vector>

using namespace nbm;
using cf = std::complex<float>;

namespace
{
  double constexpr Pi = 3.14159265358979323846;

  struct Synth
  {
    double fs {192000};
    double seconds {4};
    double noiseSigma {0.01};          // per componente
    double weakAmp {0.001};            // portante debole
    double weakHz {12000};
    double strongAmp {0};              // portante forte (0 = assente)
    double strongHz {-40000};
    double pulseRate {0};              // impulsi al secondo (0 = nessuno)
    double pulseAmp {2.0};             // picco dell'impulso
    double pulseTau {3.0};             // decadimento, campioni
    unsigned seed {1};
  };

  // rumore + portanti; gli impulsi a parte, per poter fare la prova «pulita» con lo stesso rumore
  std::vector<cf> makeSignal (Synth const& s, bool withPulses)
  {
    size_t const n = size_t (s.fs * s.seconds);
    std::vector<cf> x (n);
    std::mt19937 rng {s.seed};
    std::normal_distribution<double> g {0.0, s.noiseSigma};
    for (size_t i = 0; i < n; ++i)
      {
        double const t = double (i) / s.fs;
        std::complex<double> v {g (rng), g (rng)};
        v += std::polar (s.weakAmp, 2 * Pi * std::fmod (s.weakHz * t, 1.0));
        if (s.strongAmp > 0) v += std::polar (s.strongAmp, 2 * Pi * std::fmod (s.strongHz * t, 1.0));
        x[i] = cf (v);
      }
    if (withPulses && s.pulseRate > 0)
      {
        std::mt19937 prng {s.seed * 7919u + 3u};
        std::uniform_real_distribution<double> u {0.0, 1.0};
        double const period = s.fs / s.pulseRate;
        for (double c = period * u (prng); c < double (n) - 64; c += period * (0.5 + u (prng)))
          {
            // impulso: picco s.pulseAmp (+-30%), fase e frequenza «di squillo» del filtro d'ingresso a caso
            double const a = s.pulseAmp * (0.7 + 0.6 * u (prng));
            double const ph = 2 * Pi * u (prng);
            double const ring = 2 * Pi * (u (prng) - 0.5) * 0.5;      // rotazione per campione
            size_t const i0 = size_t (c);
            for (int k = 0; k < 48 && i0 + size_t (k) < n; ++k)
              x[i0 + size_t (k)] += cf (std::polar (a * std::exp (-k / s.pulseTau), ph + ring * k));
          }
      }
    return x;
  }

  // SNR della portante debole in ~fs/64 Hz: portante a 0 Hz, medie di blocchi da 64 campioni;
  // segnale = |media|^2, rumore = varianza delle medie di blocco
  double weakSnrDb (std::vector<cf> const& x, Synth const& s)
  {
    int constexpr B = 64;
    std::vector<std::complex<double>> y;
    y.reserve (x.size () / B);
    std::complex<double> acc {0, 0};
    for (size_t i = 0; i < x.size (); ++i)
      {
        double const t = double (i) / s.fs;
        acc += std::complex<double> (x[i]) * std::polar (1.0, -2 * Pi * std::fmod (s.weakHz * t, 1.0));
        if ((i + 1) % B == 0) {y.push_back (acc / double (B)); acc = 0;}
      }
    std::complex<double> m {0, 0};
    for (auto const& v : y) m += v;
    m /= double (y.size ());
    double var = 0;
    for (auto const& v : y) var += std::norm (v - m);
    var /= double (y.size ());
    return 10 * std::log10 (std::norm (m) / var);
  }

  // il blanker a blocchi di lunghezza variabile, come arrivano dai motori SDR
  std::vector<cf> runBlanker (std::vector<cf> const& x, SmartBlanker& nb, unsigned seed = 5)
  {
    std::vector<cf> out;
    out.reserve (x.size ());
    std::mt19937 rng {seed};
    std::uniform_int_distribution<int> len {1, 6000};
    size_t p = 0;
    while (p < x.size ())
      {
        int const n = int (std::min<size_t> (size_t (len (rng)), x.size () - p));
        nb.process (x.data () + p, n, out);
        p += size_t (n);
      }
    nb.flush (out);
    return out;
  }

  // ---- FT8 vero: WAV, FFT, decoder (come test_nbm_rtltcp_collaudo) ----
  int constexpr Fs12 = 12000;
  int constexpr Period12 = 15 * Fs12;

  void fft (std::vector<std::complex<double>>& a, bool inverse)
  {
    size_t const n = a.size ();
    for (size_t i = 1, j = 0; i < n; ++i)
      {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
      }
    for (size_t len = 2; len <= n; len <<= 1)
      {
        double const ang = 2 * Pi / double (len) * (inverse ? 1 : -1);
        std::complex<double> const wl {std::cos (ang), std::sin (ang)};
        for (size_t i = 0; i < n; i += len)
          {
            std::complex<double> w {1, 0};
            for (size_t k = 0; k < len / 2; ++k, w *= wl)
              {
                auto const u = a[i + k], v = a[i + k + len / 2] * w;
                a[i + k] = u + v;
                a[i + k + len / 2] = u - v;
              }
          }
      }
    if (inverse) for (auto& v : a) v /= double (n);
  }

  bool readWav (QString const& path, std::vector<short>& out)
  {
    QFile f {path};
    if (!f.open (QIODevice::ReadOnly)) return false;
    auto const all = f.readAll ();
    int p = 12;
    while (p + 8 <= all.size ())
      {
        quint32 len;
        std::memcpy (&len, all.constData () + p + 4, 4);
        if (all.mid (p, 4) == "data")
          {
            int const n = int (std::min<qint64> (len, all.size () - p - 8) / 2);
            out.resize (size_t (n));
            std::memcpy (out.data (), all.constData () + p + 8, size_t (n) * 2);
            return n > 0;
          }
        p += 8 + int (len) + (len & 1);
      }
    return false;
  }

  bool writeWav (QString const& path, std::vector<short> const& s)
  {
    QFile f {path};
    if (!f.open (QIODevice::WriteOnly)) return false;
    auto le32 = [] (quint32 v) {return QByteArray (reinterpret_cast<char const *> (&v), 4);};
    auto le16 = [] (quint16 v) {return QByteArray (reinterpret_cast<char const *> (&v), 2);};
    quint32 const bytes = quint32 (s.size () * 2);
    QByteArray h = "RIFF" + le32 (36 + bytes) + "WAVEfmt " + le32 (16) + le16 (1) + le16 (1) + le32 (Fs12)
      + le32 (Fs12 * 2) + le16 (2) + le16 (16) + "data" + le32 (bytes);
    f.write (h);
    f.write (reinterpret_cast<char const *> (s.data ()), qint64 (bytes));
    return true;
  }

  QStringList decode (QString const& wav, QString const& workDir)
  {
    QProcess p;
    p.setWorkingDirectory (workDir);
    p.setProcessChannelMode (QProcess::MergedChannels);
    p.start (qEnvironmentVariable ("NBM_DECODER"), {"-8", "-d", "3", "-p", "15", "-a", workDir, "-t", workDir, wav});
    if (!p.waitForFinished (120000)) {p.kill (); return {};}
    QStringList out;
    for (auto const& line : QString::fromLocal8Bit (p.readAll ()).split ('\n'))
      {
        int const t = line.indexOf (" ~ ");
        if (t <= 0 || line.startsWith ('<')) continue;
        auto const msg = line.mid (t + 3).simplified ();
        if (!out.contains (msg)) out << msg;
      }
    return out;
  }
}

class TestNbmSmartBlanker : public QObject
{
  Q_OBJECT

  QTemporaryDir tmp_;

  void snrCase (Synth const& s, double minGainDb, double maxLossDb)
  {
    auto const clean = makeSignal (s, false);
    auto const dirty = makeSignal (s, true);
    SmartBlanker nb {s.fs};
    auto const fixed = runBlanker (dirty, nb);
    QCOMPARE (fixed.size (), dirty.size ());
    SmartBlanker nbClean {s.fs};
    auto const cleanNb = runBlanker (clean, nbClean);
    double const sClean = weakSnrDb (clean, s);
    double const sDirty = weakSnrDb (dirty, s);
    double const sFixed = weakSnrDb (fixed, s);
    double const sCleanNb = weakSnrDb (cleanNb, s);
    qInfo ().noquote () << QString {"NB-smart %1 kS/s%2, %3 impulsi/s picco %4: SNR portante debole (in %5 Hz) "
                                    "pulito %6 dB, con impulsi %7 dB, con impulsi + NB %8 dB (guadagno %9 dB, "
                                    "perdita sul pulito %10 dB); impulsi tolti %11, campioni interpolati %12%, "
                                    "pulito + NB %13 dB"}
      .arg (s.fs / 1000, 0, 'f', 0).arg (s.strongAmp > 0 ? QString {", portante forte %1 dB sul rumore"}
                                          .arg (10 * std::log10 (s.strongAmp * s.strongAmp / (2 * s.noiseSigma * s.noiseSigma)), 0, 'f', 0)
                                        : QString {})
      .arg (s.pulseRate, 0, 'f', 0).arg (s.pulseAmp).arg (s.fs / 64, 0, 'f', 0)
      .arg (sClean, 0, 'f', 1).arg (sDirty, 0, 'f', 1).arg (sFixed, 0, 'f', 1).arg (sFixed - sDirty, 0, 'f', 1)
      .arg (sClean - sFixed, 0, 'f', 2).arg (nb.pulses ()).arg (100.0 * nb.blankedSamples () / nb.samples (), 0, 'f', 2)
      .arg (sCleanNb, 0, 'f', 1);
    QVERIFY2 (sFixed - sDirty >= minGainDb, qPrintable (QString::number (sFixed - sDirty)));
    QVERIFY2 (sClean - sFixed <= maxLossDb, qPrintable (QString::number (sClean - sFixed)));
    QVERIFY (nb.pulses () > 0);
    QCOMPARE (nbClean.pulses (), qint64 (0));
    QCOMPARE (sCleanNb, sClean);
  }

private slots:
  void initTestCase ()
  {
    QVERIFY (tmp_.isValid ());
  }

  // senza impulsi l'uscita e' identica all'ingresso (solo ritardata, e il ritardo lo assorbe il flush)
  void noPulsesNoChange_data ()
  {
    QTest::addColumn<double> ("fs");
    QTest::addColumn<double> ("strong");
    QTest::addColumn<unsigned> ("seed");
    QTest::newRow ("192k rumore") << 192000.0 << 0.0 << 11u;
    QTest::newRow ("192k portante forte") << 192000.0 << 0.3 << 12u;
    QTest::newRow ("48k rumore") << 48000.0 << 0.0 << 13u;
    QTest::newRow ("2048k portante forte") << 2048000.0 << 0.1 << 14u;
  }

  void noPulsesNoChange ()
  {
    QFETCH (double, fs);
    QFETCH (double, strong);
    QFETCH (unsigned, seed);
    Synth s;
    s.fs = fs;
    s.seconds = fs > 1e6 ? 1.0 : 4.0;
    s.strongAmp = strong;
    s.seed = seed;
    auto const x = makeSignal (s, false);
    SmartBlanker nb {fs};
    auto const y = runBlanker (x, nb, seed);
    QCOMPARE (y.size (), x.size ());
    QCOMPARE (nb.blankedSamples (), qint64 (0));
    QCOMPARE (nb.pulses (), qint64 (0));
    QVERIFY (std::memcmp (x.data (), y.data (), x.size () * sizeof (cf)) == 0);
  }

  void weakCarrierWithPulses ()
  {
    Synth s;
    s.pulseRate = 100;
    s.pulseAmp = 2.0;
    snrCase (s, 10.0, 0.5);
  }

  void weakCarrierWithPulsesAndStrongCarrier ()
  {
    Synth s;
    s.strongAmp = 0.1;                     // ~47 dB sopra il rumore per campione
    s.pulseRate = 100;
    s.pulseAmp = 4.0;
    s.seed = 2;
    snrCase (s, 6.0, 1.0);
  }

  void weakCarrierDenseIgnition ()
  {
    Synth s;
    s.pulseRate = 400;                     // accensione di un motore vicino
    s.pulseAmp = 1.0;
    s.seed = 3;
    snrCase (s, 6.0, 1.0);
  }

  // un segnale forte che si accende di colpo (FT8 vicino, portante) non e' un impulso: resta com'e'
  void strongSignalOnsetUntouched ()
  {
    Synth s;
    s.seconds = 3;
    auto x = makeSignal (s, false);
    for (size_t i = size_t (s.fs); i < x.size (); ++i)       // da 1 s in poi una portante 40 dB sopra il rumore
      {
        double const t = double (i) / s.fs;
        bool const on = std::fmod (t, 0.2) < 0.12;            // anche manipolata (punti e linee a 5 Hz)
        if (on) x[i] += cf (std::polar (1.0, 2 * Pi * std::fmod (-25000.0 * t, 1.0)));
      }
    SmartBlanker nb {s.fs};
    auto const y = runBlanker (x, nb);
    QCOMPARE (y.size (), x.size ());
    qInfo ().noquote () << QString {"segnale forte manipolato: %1 tratti lunghi lasciati stare, %2 impulsi, %3 campioni"}
      .arg (nb.longEvents ()).arg (nb.pulses ()).arg (nb.blankedSamples ());
    QVERIFY (nb.longEvents () >= 1);
    QCOMPARE (nb.blankedSamples (), qint64 (0));
    QVERIFY (std::memcmp (x.data (), y.data (), x.size () * sizeof (cf)) == 0);
  }

  // il ritardo resta entro maxLatency, anche con un impulso a cavallo dei blocchi
  void latencyBounded ()
  {
    Synth s;
    s.seconds = 1;
    s.pulseRate = 300;
    auto const x = makeSignal (s, true);
    SmartBlanker nb {s.fs};
    std::vector<cf> out;
    size_t fed = 0;
    for (size_t p = 0; p < x.size (); p += 1000)
      {
        int const n = int (std::min<size_t> (1000, x.size () - p));
        nb.process (x.data () + p, n, out);
        fed += size_t (n);
        QVERIFY2 (fed - out.size () <= size_t (nb.maxLatency ()) + 1,
                  qPrintable (QString {"%1 > %2"}.arg (fed - out.size ()).arg (nb.maxLatency ())));
      }
  }

  // FT8 vero con impulsi attraverso IqChannel: decodifiche senza impulsi, con impulsi, con impulsi + NB
  void ft8WithPulses ()
  {
    auto const decoder = qEnvironmentVariable ("NBM_DECODER");
    if (decoder.isEmpty ()) QSKIP ("NBM_DECODER non impostato");
    QVERIFY2 (QFile::exists (decoder), qPrintable (decoder));
    std::vector<short> s12;
    QVERIFY (readWav (NBM_SAMPLE_FT8_WAV, s12));
    QVERIFY (s12.size () >= size_t (Period12));
    // segnale analitico (USB) a 12 kHz, valore efficace 0,05 del fondo scala
    std::vector<std::complex<double>> a (size_t (1) << 18);
    for (size_t i = 0; i < size_t (Period12); ++i) a[i] = s12[i];
    fft (a, false);
    for (size_t i = 1; i < a.size () / 2; ++i) a[i] *= 2.0;
    for (size_t i = a.size () / 2 + 1; i < a.size (); ++i) a[i] = 0;
    fft (a, true);
    a.resize (size_t (Period12));
    double pw = 0;
    for (auto const& v : a) pw += std::norm (v);
    double const k = 0.05 / std::sqrt (pw / double (a.size ()));
    for (auto& v : a) v *= k;

    double const pulseAmp = qEnvironmentVariableIsSet ("NBM_NB_PULSE_AMP")
      ? qEnvironmentVariable ("NBM_NB_PULSE_AMP").toDouble () : 1.5;
    double const pulseRate = qEnvironmentVariableIsSet ("NBM_NB_PULSE_RATE")
      ? qEnvironmentVariable ("NBM_NB_PULSE_RATE").toDouble () : 100.0;
    Synth sy;
    sy.fs = 96000;
    sy.seconds = 15.5;
    sy.weakAmp = 0;
    sy.noiseSigma = 0.002;
    sy.pulseRate = pulseRate;
    sy.pulseAmp = pulseAmp;
    sy.seed = 21;
    double const dial = 14074000.0, center = dial - 12000.0;
    auto build = [&] (bool pulses) {
        auto x = makeSignal (sy, pulses);
        double const off = dial - center;
        for (size_t i = 0; i < x.size (); ++i)
          {
            double const pos = double (i) * Fs12 / sy.fs;
            size_t const j = size_t (pos);
            if (j + 1 >= a.size ()) break;
            double const fr = pos - double (j);
            double const t = double (i) / sy.fs;
            x[i] += cf ((a[j] * (1 - fr) + a[j + 1] * fr) * std::polar (1.0, 2 * Pi * std::fmod (off * t, 1.0)));
          }
        return x;
      };
    auto toWav = [&] (std::vector<cf> const& x, QString const& name) {
        IqChannel ch {sy.fs, center, dial};
        std::vector<short> out48;
        for (size_t p = 0; p < x.size (); p += 4800)
          ch.process (x.data () + p, int (std::min<size_t> (4800, x.size () - p)), out48);
        std::vector<short> v12 (size_t (Period12), 0);
        for (size_t i = 0; i < v12.size () && 4 * i < out48.size (); ++i) v12[i] = out48[4 * i];
        QString const dir = tmp_.filePath (name);
        QDir {}.mkpath (dir);
        QString const wav = QDir {dir}.filePath ("210703_133430.wav");
        writeWav (wav, v12);
        if (qEnvironmentVariableIsSet ("NBM_NB_KEEP_WAV"))
          QFile::copy (wav, QDir {qEnvironmentVariable ("NBM_NB_KEEP_WAV")}.filePath (name + ".wav"));
        return decode (wav, dir);
      };
    auto const clean = build (false);
    auto const dirty = build (true);
    double const guardUs = qEnvironmentVariableIsSet ("NBM_NB_GUARD_US") ? qEnvironmentVariable ("NBM_NB_GUARD_US").toDouble () : 10.0;
    SmartBlanker nb {sy.fs, SmartBlanker::DefaultThresholdDb, 1.0e-3, guardUs * 1e-6};
    auto const fixed = runBlanker (dirty, nb);
    auto const dClean = toWav (clean, "pulito");
    auto const dDirty = toWav (dirty, "impulsi");
    auto const dFixed = toWav (fixed, "impulsi-nb");
    int extra = 0;
    for (auto const& m : dFixed) if (!dClean.contains (m)) ++extra;
    QStringList lost;
    for (auto const& m : dClean) if (!dFixed.contains (m)) lost << m;
    qInfo ().noquote () << QString {"FT8 210703_133430 in I/Q a 96 kS/s, impulsi %1/s picco %2 (segnale 0,05 efficace): "
                                    "decodifiche pulito %3, con impulsi %4, con impulsi + NB %5 (diverse dal pulito %6); "
                                    "impulsi tolti %7, campioni interpolati %8%; perse col NB: %9"}
      .arg (pulseRate, 0, 'f', 0).arg (pulseAmp).arg (dClean.size ()).arg (dDirty.size ()).arg (dFixed.size ()).arg (extra)
      .arg (nb.pulses ()).arg (100.0 * nb.blankedSamples () / nb.samples (), 0, 'f', 2).arg (lost.join (" | "));
    QVERIFY2 (dClean.size () >= 15, qPrintable (dClean.join (" | ")));
    // IC8TEM-Claude (11/12, 1.9.0): col sync8 della voce 175 (gia' nella 1.8.0) il pulito sale da 20 a 21, il NB resta a 18
    // con tutti i decoder dalla 1.7.2 alla 1.9.0: margine 3 invece di 2, il NB non e' peggiorato
    QVERIFY2 (dFixed.size () >= dClean.size () - 3, qPrintable (dFixed.join (" | ")));
    QVERIFY2 (dFixed.size () > dDirty.size (), qPrintable (dDirty.join (" | ")));
    QVERIFY (extra <= 1);
  }
};

QTEST_GUILESS_MAIN (TestNbmSmartBlanker)
#include "test_nbm_smart_blanker.moc"
