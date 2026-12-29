// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «devi mantenere la compatibilità con linrad»): pacchetti a uno e a due canali. Quello a
// un canale deve restare identico, byte per byte, a prima; quello a due deve leggersi come lo legge recvpkt di MAP65.
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstring>
#include <vector>

#include <QtTest>

#include "Audio/NbmIqOut.hpp"
#include "Network/LinradPacket.hpp"
#include "Network/LinradPolarization.hpp"

using Cplx = std::complex<float>;

namespace
{
  std::vector<LinradPacket> run (nbm::LinradStream& s, std::vector<Cplx> const& a, std::vector<Cplx> const * b, std::size_t block)
  {
    std::vector<LinradPacket> out;
    std::int64_t const t0 = 1000000LL * 60000 + 5000;      // un minuto cominciato da 5 s
    std::size_t done = 0;
    for (std::int64_t t = t0; done < a.size (); t += 20)
      {
        std::size_t const n = std::min (block, a.size () - done);
        s.feed (a.data () + done, b ? b->data () + done : nullptr, n, t, false, [&] (char const * bytes, int size) {
            LinradPacket p;
            if (size != int (sizeof p)) qFatal ("pacchetto di %d byte", size);
            std::memcpy (&p, bytes, sizeof p);
            out.push_back (p);
            return true;
          });
        done += n;
      }
    return out;
  }
}

class TestNbmLinradPolarization : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void swap_exchanges_the_two_channels ()
  {
    float f[8] {1, 2, 3, 4, 5, 6, 7, 8};
    LinradPolarization::swap (f, -2, 2);
    float const wanted[8] {3, 4, 1, 2, 7, 8, 5, 6};
    QVERIFY (!std::memcmp (f, wanted, sizeof f));
    std::int16_t i[4] {1, 2, 3, 4};
    LinradPolarization::swap (i, 2, 1);
    QCOMPARE (int (i[0]), 3);
    QCOMPARE (int (i[3]), 2);
    float one[4] {1, 2, 3, 4};
    LinradPolarization::swap (one, -1, 2);     // un canale: non si tocca
    QCOMPARE (one[0], 1.f);
  }

  void one_channel_passes_as_it_is ()
  {
    float f[4] {1, 2, 3, 4};
    for (int how = LinradPolarization::First; how <= LinradPolarization::Minus45; ++how)
      {
        QCOMPARE (LinradPolarization::toOne (f, -1, 2, how), -1);
        QCOMPARE (LinradPolarization::toOne (f, 1, 2, how), 1);
        QCOMPARE (f[2], 3.f);
      }
  }

  void two_channels_to_one ()
  {
    float const source[8] {1, 2, 3, 4, 5, 6, 7, 8};
    float f[8];
    auto const go = [&] (int how) {
        std::memcpy (f, source, sizeof f);
        return LinradPolarization::toOne (f, -2, 2, how);
      };
    QCOMPARE (go (LinradPolarization::First), -1);
    QVERIFY (f[0] == 1 && f[1] == 2 && f[2] == 5 && f[3] == 6);
    go (LinradPolarization::Second);
    QVERIFY (f[0] == 3 && f[1] == 4 && f[2] == 7 && f[3] == 8);
    go (LinradPolarization::Plus45);
    QVERIFY (std::abs (f[0] - 4 * 0.70710678f) < 1e-5f && std::abs (f[3] - 14 * 0.70710678f) < 1e-5f);
    go (LinradPolarization::Minus45);
    QVERIFY (std::abs (f[0] + 2 * 0.70710678f) < 1e-5f);

    std::int16_t i[4] {30000, -30000, 30000, -30000};
    QCOMPARE (LinradPolarization::toOne (i, 2, 1, LinradPolarization::Plus45), 1);
    QCOMPARE (int (i[0]), 32767);              // si ferma al massimo, non gira
    QCOMPARE (int (i[1]), -32768);
  }

  // due canali: 87 campioni per pacchetto, numeri di blocco di fila, e ogni canale uguale a quello che darebbe da solo
  void dual_stream_matches_two_single_ones ()
  {
    std::vector<Cplx> a (96000), b (96000);
    for (std::size_t i = 0; i < a.size (); ++i)
      {
        a[i] = Cplx (std::polar (1e-3, double (i) * 0.37));   // in double: a 35000 rad il float sbaglia di 0,002
        b[i] = Cplx (std::polar (0.5e-3, double (i) * 0.37 + 1.1));
      }
    nbm::LinradStream two;
    two.setCenter (144125000);
    two.setDual (true);
    auto const p = run (two, a, &b, 1920);
    QVERIFY (p.size () > 900);
    double cross = 0;
    int sign = 0, last = -1;
    for (auto const& x : p)
      {
        QCOMPARE (int (x.nrx), -2);
        QCOMPARE (x.cfreq, 144.125);
        if (last >= 0) QCOMPARE (int (x.iblk), (last + 1) & 0xffff);
        last = x.iblk;
        float f[4 * 87];
        std::memcpy (f, x.d8, sizeof f);
        for (int i = 0; i + 1 < 87; ++i)
          {
            Cplx const xa {f[4 * i], -f[4 * i + 1]}, xb {f[4 * i + 2], -f[4 * i + 3]};
            if (std::abs (xa) < 1e-9f) continue;                      // silenzio dell'inizio
            Cplx const r = xb / xa;
            QVERIFY (std::abs (std::abs (r) - 0.5f) < 1e-3f);         // stesso guadagno per i due
            QVERIFY (std::abs (std::arg (r) - 1.1f) < 1e-3f);         // e la fase fra le antenne
            Cplx const next {f[4 * i + 4], -f[4 * i + 5]};
            cross += std::arg (-next / xa);                          // campioni alterni col segno cambiato
            ++sign;
          }
      }
    QVERIFY (std::abs (cross / sign - 0.37) < 1e-3);
  }

  // il segno alternato continua da un pacchetto all'altro (87 e' dispari)
  void dual_sign_goes_on_across_packets ()
  {
    std::vector<Cplx> a (20000, Cplx {1e-3f, 0});
    nbm::LinradStream two;
    two.setCenter (144125000);
    two.setDual (true);
    auto const p = run (two, a, &a, 1920);
    float before = 0;
    for (auto const& x : p)
      {
        float f[4 * 87];
        std::memcpy (f, x.d8, sizeof f);
        for (int i = 0; i < 87; ++i)
          {
            if (before != 0 && f[4 * i] != 0) QVERIFY (before * f[4 * i] < 0);
            before = f[4 * i];
          }
      }
    QVERIFY (before != 0);
  }

  void single_stream_is_unchanged ()
  {
    std::vector<Cplx> a (20000);
    for (std::size_t i = 0; i < a.size (); ++i) a[i] = std::polar (1e-3f, float (i) * 0.2f);
    nbm::LinradStream one;
    one.setCenter (144125000);
    auto const p = run (one, a, nullptr, 1920);
    QVERIFY (p.size () > 90);
    for (auto const& x : p) QCOMPARE (int (x.nrx), -1);
  }
};

QTEST_GUILESS_MAIN (TestNbmLinradPolarization)

#include "test_nbm_linrad_polarization.moc"
