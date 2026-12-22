// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 660, IC8TEM: «introduci una nuova banda RS-44 FT4: in uplink siamo a 145993 LSB e downlink 435612
// USB [...] puoi applicare anche il doppler per il passaggio»): prove di NbmSatDoppler.hpp, anche su passaggi interi
// dell'orbita inventata di test_nbm_sgp4 (simile a RS-44).

#include <QtTest>
#include <QDateTime>
#include <algorithm>
#include <cmath>
#include <complex>
#include <vector>

#include "NbmSatDoppler.hpp"
#include "NbmSatOrbit.hpp"
#include "NbmSatStation.hpp"

using namespace nbm::satdop;
using nbm::crossband::Kind;
using nbm::crossband::Profile;

namespace
{
  constexpr double kRx = 435612000.0, kSum = 581605000.0, kTx = kSum - kRx;   // salita 145,993
  constexpr double kPi = kTwoPi / 2.0;

  Profile rs44 ()
  {
    for (auto const& p : nbm::crossband::builtIn ()) if (p.id == QLatin1String ("rs44")) return p;
    return {};
  }

  Profile qo100 ()
  {
    for (auto const& p : nbm::crossband::builtIn ()) if (p.id == QLatin1String ("qo100-ft4")) return p;
    return {};
  }

  // satellite inventato, simile a RS-44, visto da una citta' qualsiasi (41 N, 14 E)
  struct Orbit
  {
    nbm::sat::Tle tle;
    nbm::sat::Observer here;
    nbm::sgp4::Propagator sat;

    static nbm::sat::Tle read ()
    {
      nbm::sat::Tle t;
      nbm::sat::parseTle (QStringLiteral ("1 99044U 26999A   26340.51234567  .00000031  00000-0  81234-4 0  9995\n"
                                          "2 99044  82.5125 123.4567 0217500  71.2345 291.6789 12.79912345    12\n"), 99044, &t);
      return t;
    }
    Orbit () : tle (read ()), sat {tle.el} {here.latDeg = 41.0; here.lonDeg = 14.0;}
    double rr (qint64 ms) const {return nbm::sat::look (sat, here, ms).rangeRateKmS;}

    // il passaggio piu' alto di un giorno e mezzo: li' il Doppler cambia piu' in fretta
    nbm::sat::Pass best () const
    {
      nbm::sat::Pass top;
      qint64 t = tle.epochMs;
      for (int i = 0; i < 12; ++i)
        {
          auto const p = nbm::sat::nextPass (sat, here, t);
          if (!p.ok) break;
          if (!top.ok || p.maxElDeg > top.maxElDeg) top = p;
          t = p.losMs + 60000;
        }
      return top;
    }
  };

  // ampiezza della riga a hz in un pezzo di audio (finestra di Hann)
  double line (std::vector<short> const& x, int from, int n, double hz, double rate = 12000.0)
  {
    std::complex<double> s {0.0, 0.0};
    double w = 0.0;
    for (int i = 0; i < n; ++i)
      {
        double const h = 0.5 - 0.5 * std::cos (kTwoPi * i / n);
        s += h * double (x[size_t (from + i)]) * std::polar (1.0, -kTwoPi * hz * i / rate);
        w += h;
      }
    return 2.0 * std::abs (s) / w;
  }

  // la frequenza piu' forte vicino a «about», al decimo di Hz
  double peak (std::vector<short> const& x, int from, int n, double about, double span = 20.0)
  {
    double best = about, top = 0.0;
    for (double f = about - span; f <= about + span; f += 0.1)
      {
        double const a = line (x, from, n, f);
        if (a > top) {top = a; best = f;}
      }
    return best;
  }

  std::vector<short> tone (int n, double hz, double amplitude = 8000.0)
  {
    std::vector<short> x (static_cast<size_t> (n));
    for (int i = 0; i < n; ++i) x[size_t (i)] = short (std::lrint (amplitude * std::cos (kTwoPi * hz * i / 12000.0)));
    return x;
  }
}

class TestNbmSatDoppler
  : public QObject
{
  Q_OBJECT

private:
  // satellite che si avvicina: arriva piu' alto, e da qui bisogna trasmettere piu' basso
  Q_SLOT void signs_and_sizes ()
  {
    double const down = rxCorrection (kRx, -6.0), up = txCorrection (kTx, -6.0);
    QVERIFY2 (std::abs (down - 8718.0) < 2.0, qPrintable (QString::number (down)));
    QVERIFY2 (std::abs (up + 2922.0) < 2.0, qPrintable (QString::number (up)));
    QVERIFY (rxCorrection (kRx, 6.0) < 0 && txCorrection (kTx, 6.0) > 0);
    QCOMPARE (rxCorrection (kRx, 0.0), 0.0);
    // andata e ritorno: quello che trasmetto corretto arriva al satellite sulla frequenza voluta
    for (double rr = -7.0; rr <= 7.0; rr += 0.5)
      QVERIFY (std::abs (received (transmitted (kTx, rr), rr) - kTx) < 1e-6);
  }

  // i toni FT4 arrivano dritti a destinazione: la salita in LSB e il trasponder che inverte si compensano. Ognuno dei due
  // corrispondenti corregge il suo Doppler, diverso da quello dell'altro
  Q_SLOT void ft4_tones_arrive_straight ()
  {
    double const other[] {-6.2, -1.0, 0.0, 3.3, 6.2};
    for (double rrMe : other)
      for (double rrHim : other)
        for (int k = 0; k < 4; ++k)
          {
            double const audio = 1500.0 + k * 12000.0 / 576.0;
            double const dialTx = kTx + txCorrection (kTx, rrMe), dialRx = kRx + rxCorrection (kRx, rrHim);
            auto const heard = [&] (double rf) {return received (kSum - received (rf, rrMe), rrHim) - dialRx;};
            double const lsb = heard (dialTx - audio), usb = heard (dialTx + audio);
            QVERIFY2 (std::abs (lsb - audio) < 0.2, qPrintable (QStringLiteral ("%1 invece di %2").arg (lsb).arg (audio)));
            // in USB i toni tornerebbero capovolti e sotto la portante: niente decodifiche
            QVERIFY (usb < 0 && std::abs (usb + audio) < 0.2);
          }
  }

  Q_SLOT void dial_moves_between_periods ()
  {
    QVERIFY (!inGap (0, 7500, 6108));
    QVERIFY (!inGap (6000, 7500, 6108));
    QVERIFY (inGap (6108, 7500, 6108));
    QVERIFY (inGap (7350, 7500, 6108));
    QVERIFY (!inGap (7400, 7500, 6108));      // la radio non farebbe in tempo
    QVERIFY (inGap (14500, 15000, 14460) && !inGap (14000, 15000, 14460));

    QVERIFY (!moveDial (true, 1000.0, 1010.0));     // sotto 20 Hz la radio non si tocca
    QVERIFY (moveDial (true, 1000.0, 1030.0));
    QVERIFY (!moveDial (false, 1000.0, 1030.0));    // mai a meta' periodo
    QVERIFY (moveDial (false, 0.0, 8700.0));        // satellite appena scelto: subito
    QVERIFY (moveDial (false, 0.0, -8700.0));
  }

  // un passaggio intero in FT4, un periodo dopo l'altro come fa il programma: dial nella pausa, audio spostato in continuo
  Q_SLOT void a_whole_pass_stays_still ()
  {
    Orbit const o;
    QVERIFY (o.sat.valid ());
    auto const pass = o.best ();
    QVERIFY (pass.ok && pass.maxElDeg > 45.0);
    double have = 0.0, worst = 0.0, worstDialOnly = 0.0, worstTx = 0.0, worstTxDialOnly = 0.0, widest = 0.0;
    int moves = 0, periods = 0;
    for (qint64 start = pass.aosMs / 7500 * 7500; start < pass.losMs; start += 7500, ++periods)
      {
        qint64 const mid = start + 3000;
        double const want = rxCorrection (kRx, o.rr (mid));
        if (moveDial (true, have, want)) {have = std::round (want); ++moves;}
        double const dialRx = kRx + have, dialTx = kTx + std::round (txCorrection (kTx, o.rr (mid)));
        Ramp r;
        qint64 next = 0;
        for (qint64 t = start; t <= start + 6100; t += 100)
          {
            if (t >= next)   // la finestra rifa' il conto una volta al secondo
              {
                r = ramp (dialRx, kRx + rxCorrection (kRx, o.rr (t)), kRx + rxCorrection (kRx, o.rr (t + 1000)), t);
                next = t + 1000;
              }
            double const heard = received (kRx + 1500.0, o.rr (t)) - dialRx;   // audio del ricevitore
            worstDialOnly = std::max (worstDialOnly, std::abs (heard - 1500.0));
            worst = std::max (worst, std::abs (heard + r.at (t) - 1500.0));
            widest = std::max (widest, std::abs (r.at (t)));
            double const shift = txAudioShift (true, dialTx, kTx + txCorrection (kTx, o.rr (t)));
            worstTx = std::max (worstTx, std::abs (received (dialTx - (1500.0 + shift), o.rr (t)) - (kTx - 1500.0)));
            worstTxDialOnly = std::max (worstTxDialOnly, std::abs (received (dialTx - 1500.0, o.rr (t)) - (kTx - 1500.0)));
          }
      }
    qInfo ("passaggio a %.0f gradi, %d periodi, dial spostato %d volte: scarto RX %.2f Hz (col solo dial %.0f), TX %.2f Hz (%.0f), "
           "audio spostato al massimo di %.0f Hz", pass.maxElDeg, periods, moves, worst, worstDialOnly, worstTx, worstTxDialOnly,
           widest);
    QVERIFY2 (worst < 1.0, qPrintable (QString::number (worst)));
    QVERIFY2 (worstTx < 0.5, qPrintable (QString::number (worstTx)));
    QVERIFY (worstDialOnly > 100.0 && worstTxDialOnly > 25.0);   // senza le due correzioni il segnale scivola
    QVERIFY (widest < 300.0);                                    // e l'audio resta nel filtro della radio
  }

  // per quale ora si mette il dial, e di quanto si sposta con le radio vere e con quella girata a mano
  Q_SLOT void where_the_dial_goes ()
  {
    nbm::sat::Pass none, later;
    later.ok = true;
    later.aosMs = 1000000;
    later.losMs = 2000000;
    qint64 const start = 1500000;   // inizio di un periodo FT4, a passaggio cominciato
    QCOMPARE (dialTime (start + 1000, 7500, 6108, later), start + 3150);           // dentro il periodo: il suo
    QCOMPARE (dialTime (start + 6107, 7500, 6108, later), start + 3150);
    QCOMPARE (dialTime (start + 6108, 7500, 6108, later), start + 7500 + 3150);    // nella pausa: quello dopo
    QCOMPARE (dialTime (900000, 7500, 6108, later), later.aosMs);                  // sotto l'orizzonte: la levata
    QCOMPARE (dialTime (900000, 7500, 6108, none), qint64 (900000 + 3150));

    QCOMPARE (nextDial (1000, 1012.0, true, 1, false), qint64 (1000));      // sotto 20 Hz no
    QCOMPARE (nextDial (1000, 1043.6, true, 1, false), qint64 (1044));
    QCOMPARE (nextDial (1000, 1043.6, false, 1, false), qint64 (1000));     // mai a meta' periodo...
    QCOMPARE (nextDial (0, 8712.4, false, 1, false), qint64 (8712));        // ...se non manca tanto
    QCOMPARE (nextDial (1000, 1043.6, true, 10, false), qint64 (1040));     // passo della radio, che arrotonda
    QCOMPARE (nextDial (1000, 1048.0, true, 10, true), qint64 (1040));      // o tronca
    QCOMPARE (nextDial (1000, 1080.0, true, 100, false), qint64 (1000));    // a passi di 100 Hz
    QCOMPARE (nextDial (1000, 1130.0, true, 100, false), qint64 (1100));
    QCOMPARE (nextDial (-1000, -1043.6, true, 10, false), qint64 (-1040));
    QCOMPARE (nextDial (1000, 1900.0, true, 1, false, kHandRxHz), qint64 (1000));   // a mano: ogni kHz
    QCOMPARE (nextDial (1000, 2034.0, false, 1, false, kHandRxHz), qint64 (2000));
    QCOMPARE (nextDial (1000, 1534.0, false, 1, false, kHandTxHz), qint64 (1500));
  }

  // la stazione: passaggio in corso, prossimo, e niente conti rifatti finche' non serve
  Q_SLOT void station_follows_the_passes ()
  {
    Orbit const o;
    Station s;
    QVERIFY (!s.known () && !s.look (o.tle.epochMs).ok && s.rr (o.tle.epochMs) == 0.0 && !s.pass (o.tle.epochMs).ok);
    QVERIFY (s.set (o.tle, o.here));
    auto const first = s.pass (o.tle.epochMs);
    QVERIFY (first.ok && first.losMs > o.tle.epochMs);
    QCOMPARE (s.pass (first.losMs - 1000).aosMs, first.aosMs);     // fino alla fine e' lo stesso
    auto const second = s.pass (first.losMs + 1000);
    QVERIFY (second.ok && second.aosMs > first.losMs);
    QCOMPARE (s.pass (first.aosMs - 60000).aosMs, first.aosMs);    // ora del PC tornata indietro
    auto const list = s.passes (o.tle.epochMs, 4);
    QCOMPARE (list.size (), 4);
    QCOMPARE (list[0].aosMs, first.aosMs);
    QCOMPARE (list[1].aosMs, second.aosMs);
    for (int i = 1; i < list.size (); ++i) QVERIFY (list[i].aosMs > list[i - 1].losMs);
    QCOMPARE (s.rr (first.maxMs), o.rr (first.maxMs));
    s.clear ();
    QVERIFY (!s.known () && !s.pass (first.maxMs).ok);
  }

  // tono fermo, spostato di quanto chiesto: giusta frequenza, stessa forza, niente immagine dall'altra parte
  Q_SLOT void shifter_moves_the_audio ()
  {
    for (double hz : {200.0, 500.0, 1500.0, 2900.0})
      for (double shift : {-180.0, -37.5, 60.0, 250.0})
        {
          if (hz + shift < 100.0) continue;
          auto x = tone (24000, hz);
          AudioShifter s;
          s.process (x.data (), int (x.size ()), shift, 0.0);
          double const level = line (x, 6000, 12000, hz + shift), image = line (x, 6000, 12000, hz - shift);
          QVERIFY2 (std::abs (level / 8000.0 - 1.0) < 0.03, qPrintable (QStringLiteral ("%1 Hz: %2").arg (hz).arg (level)));
          QVERIFY2 (image < 8000.0 * 0.03, qPrintable (QStringLiteral ("%1 %2 Hz: immagine %3").arg (hz).arg (shift).arg (image)));
          QVERIFY (line (x, 6000, 12000, hz) < 8000.0 * 0.02);
        }
  }

  // un segnale che scivola come durante un passaggio torna fermo, a blocchi come arrivano dalla scheda
  Q_SLOT void shifter_stops_a_drifting_signal ()
  {
    int const n = 12000 * 6;
    double const drift = -55.0;   // Hz al secondo, il peggio di un passaggio
    std::vector<short> x (static_cast<size_t> (n));
    double phase = 0.0;
    for (int i = 0; i < n; ++i)
      {
        x[size_t (i)] = short (std::lrint (6000.0 * std::cos (phase)));
        phase += kTwoPi * (1200.0 + 165.0 + drift * i / 12000.0) / 12000.0;
      }
    auto const raw = x;
    AudioShifter s;
    Ramp const r {true, -165.0, -drift, 0};
    for (int i = 0; i < n; i += 3456)
      s.process (x.data () + i, std::min (3456, n - i), r.at (i / 12), r.hzPerS);
    double const first = peak (x, 1000, 12000, 1200.0), last = peak (x, n - 13000, 12000, 1200.0);
    QVERIFY2 (std::abs (first - 1200.0) < 1.0 && std::abs (last - 1200.0) < 1.0,
              qPrintable (QStringLiteral ("%1 %2").arg (first).arg (last)));
    QVERIFY (line (x, 30000, 24000, last) > 5700.0);                 // tutto in una riga
    QVERIFY (line (raw, 30000, 24000, peak (raw, 30000, 24000, 1200.0, 60.0)) < 3000.0);   // prima si spargeva
  }

  Q_SLOT void shifter_does_not_care_about_blocks ()
  {
    auto a = tone (20000, 900.0), b = a;
    AudioShifter one, many;
    one.process (a.data (), int (a.size ()), 120.0, 0.0);
    for (size_t i = 0; i < b.size (); i += 640) many.process (b.data () + i, int (std::min<size_t> (640, b.size () - i)), 120.0, 0.0);
    int worst = 0;
    for (size_t i = 0; i < a.size (); ++i) worst = std::max (worst, std::abs (a[i] - b[i]));
    QVERIFY2 (worst <= 1, qPrintable (QString::number (worst)));
  }

  // come lo usa ReceiveAudio.hpp: spento non cambia un campione, acceso segue l'ora di ogni blocco
  Q_SLOT void received_blocks_follow_the_clock ()
  {
    RampHolder holder;
    AudioShifter s;
    auto const same = tone (3456, 1000.0);
    auto x = same;
    s.follow (holder, x, 5000);
    QVERIFY (x == same);

    int const n = 12000 * 6;
    std::vector<short> all (static_cast<size_t> (n)), out;
    double phase = 0.0;
    for (int i = 0; i < n; ++i)   // il segnale scende di 50 Hz al secondo: 1650 all'inizio, 1350 dopo 6 s
      {
        all[size_t (i)] = short (std::lrint (6000.0 * std::cos (phase)));
        phase += kTwoPi * (1650.0 - 50.0 * i / 12000.0) / 12000.0;
      }
    qint64 const start = 1700000000000LL;
    for (int i = 0; i < n; i += 3456)
      {
        qint64 const end = start + std::min (n, i + 3456) / 12;
        holder.set ({true, -150.0 + 0.05 * double (end - start), 50.0, end});   // quanto serve adesso, e in un secondo
        std::vector<short> block (all.begin () + i, all.begin () + std::min (n, i + 3456));
        s.follow (holder, block, end);
        out.insert (out.end (), block.begin (), block.end ());
      }
    double const first = peak (out, 1000, 12000, 1500.0), last = peak (out, n - 13000, 12000, 1500.0);
    QVERIFY2 (std::abs (first - 1500.0) < 1.0 && std::abs (last - 1500.0) < 1.0,
              qPrintable (QStringLiteral ("%1 %2").arg (first).arg (last)));
    holder.set ({});
    x = same;
    s.follow (holder, x, 5000);
    QVERIFY (x == same);
  }

  Q_SLOT void ramp_is_off_until_asked ()
  {
    QVERIFY (!audioRamp ().on ());
    audioRamp ().set (ramp (1000.0, 980.0, 975.0, 5000));
    QVERIFY (audioRamp ().on ());
    QCOMPARE (audioRamp ().get ().at (5000), 20.0);
    QCOMPARE (audioRamp ().get ().at (6000), 25.0);
    audioRamp ().set ({});
    QVERIFY (!audioRamp ().on ());
  }

  // l'onda in trasmissione: senza spostamento e' identica a quella di sempre, con lo spostamento ha la fase giusta
  Q_SLOT void transmitted_wave ()
  {
    int const n = 48000;
    std::vector<std::complex<float>> c (static_cast<size_t> (n));
    for (int i = 0; i < n; ++i) c[size_t (i)] = std::polar (1.0f, float (std::remainder (kTwoPi * 1500.0 * i / 48000.0, kTwoPi)));
    std::vector<float> out (static_cast<size_t> (n));
    shiftWave (c.data (), out.data (), n, 48000.0, [] (double) {return 0.0;});
    for (int i = 0; i < n; ++i) QVERIFY (std::abs (out[size_t (i)] - c[size_t (i)].imag ()) < 1e-5f);

    shiftWave (c.data (), out.data (), n, 48000.0, [] (double t) {return -40.0 + 18.0 * t;});
    float worst = 0.0f;
    for (int i = 0; i < n; ++i)
      {
        double const t = i / 48000.0;
        float const want = float (std::sin (kTwoPi * (1500.0 * t - 40.0 * t + 9.0 * t * t)));
        worst = std::max (worst, std::abs (out[size_t (i)] - want));
      }
    QVERIFY2 (worst < 0.01f, qPrintable (QString::number (worst)));
    QVERIFY (txAudioShift (true, 145993000.0, 145992950.0) == 50.0);    // LSB: piu' audio, piu' in basso
    QVERIFY (txAudioShift (false, 145993000.0, 145992950.0) == -50.0);
  }

  // mai fuori da 145,935-145,995 MHz dopo la correzione
  Q_SLOT void uplink_stays_in_the_transponder ()
  {
    auto const p = rs44 ();
    qint64 const rx = qint64 (kRx);
    auto r = audioRoom (p, rx, 83.0, 0.0, 0.0);
    QCOMPARE (r.low, -2000.0);
    QCOMPARE (r.high, 57917.0);
    QVERIFY (r.has (200.0) && r.has (2900.0));
    // fine passaggio: si trasmette fino a 2,9 kHz piu' in alto e un audio basso uscirebbe dal bordo
    r = audioRoom (p, rx, 83.0, 2900.0, 2915.0);
    QCOMPARE (r.low, 915.0);
    QVERIFY (!r.has (900.0) && r.has (950.0));
    // inizio passaggio: piu' in basso, spazio fin che si vuole
    r = audioRoom (p, rx, 83.0, -2915.0, -2900.0);
    QVERIFY (r.has (200.0) && r.has (2900.0));
    // la prova con le frequenze vere, ai due estremi del segnale
    for (double corr = -3000.0; corr <= 3000.0; corr += 100.0)
      for (qint64 dial : {435610000LL, 435612000LL, 435640000LL, 435669000LL})
        for (double audio = 100.0; audio <= 3000.0; audio += 100.0)
          {
            double const top = kSum - double (dial) - audio, bottom = top - 83.0;
            bool const inside = top <= 145995000.0 && top + corr <= 145995000.0
              && bottom >= 145935000.0 && bottom + corr >= 145935000.0;
            QCOMPARE (audioRoom (p, dial, 83.0, corr, corr).has (audio), inside);
          }
    // trasponder che non inverte
    auto const q = qo100 ();
    auto const w = audioRoom (q, 10489500000LL, 50.0, 0.0, 0.0);
    QCOMPARE (w.low, 0.0);
    QCOMPARE (w.high, 499950.0);
  }

  Q_SLOT void below_the_horizon ()
  {
    QCOMPARE (int (sky (false, 30.0)), int (Sky::Unknown));
    QCOMPARE (int (sky (true, -0.1)), int (Sky::Below));
    QCOMPARE (int (sky (true, 0.0)), int (Sky::Above));
    QVERIFY (!automaticTxAllowed (Sky::Below));
    QVERIFY (automaticTxAllowed (Sky::Above));
    QVERIFY (automaticTxAllowed (Sky::Unknown));   // senza dati decide l'operatore, che e' avvisato
  }

  Q_SLOT void elements_asked_once_a_day ()
  {
    qint64 const hour = 3600000, now = 1000 * hour;
    QVERIFY (fetchDue (now, 0, 0));
    QVERIFY (!fetchDue (now, now - 23 * hour, 0));
    QVERIFY (fetchDue (now, now - 24 * hour, 0));
    QVERIFY (!fetchDue (now, 0, now - 60000));       // senza rete: si riprova dopo 10 minuti
    QVERIFY (fetchDue (now, 0, now - 600000));
    QVERIFY (!fetchDue (now, now - hour, now - 600000));
    QVERIFY (fetchDue (now, now + 48 * hour, 0));     // ora del PC sbagliata quando erano arrivati
    QVERIFY (std::abs (ageDays (now - 36 * hour, now) - 1.5) < 1e-9);
  }
};

QTEST_GUILESS_MAIN (TestNbmSatDoppler)

#include "test_nbm_sat_doppler.moc"
