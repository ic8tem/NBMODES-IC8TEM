// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 821): SDR sulla IF della radio per MAP65 e QMAP (Audio/NbmIfTap.hpp): frequenza vera, spettro
// invertito, centro che segue la manopola, che cosa si riesce ad accertare. Radio finta e I/Q sintetico: niente radio ne' SDR veri.
#include <QtTest>
#include <functional>
#include "Audio/NbmIfTap.hpp"
#include "Network/LinradCentre.hpp"
#include "widgets/NbmRadioGuard.hpp"

using namespace nbm;
using namespace nbm::iftap;

namespace
{
  double const If = 8830000.0;

  // Una portante a rfHz sentita dalla radio su radioHz, dall'uscita IF fino al flusso di MAP65: dove la si vede, in Hz veri
  double received (Tap const& t, double radioHz, double rfHz, double declared, double fs)
  {
    double const sdr = sdrCentre (t, fs);
    // la radio, non le funzioni in prova: con l'oscillatore sopra la frequenza IF scende quando quella vera sale
    double const atIf = t.inverted ? t.ifHz - (rfHz - radioHz) : t.ifHz + (rfHz - radioHz);
    std::vector<std::complex<float>> in (std::size_t (fs / 12)), out;
    for (std::size_t i = 0; i < in.size (); ++i)
      {
        double const a = 2 * M_PI * std::fmod ((atIf - sdr) * double (i) / fs, 1.0);
        in[i] = {float (std::cos (a)), float (std::sin (a))};
      }
    IqOut iq {fs, sdr, sdrOf (t, radioHz, declared)};
    if (!iq.inBand ()) return 0;
    iq.process (in.data (), int (in.size ()), out);
    upright (t, out.data (), out.size ());
    // fase da un campione all'altro, via il transitorio dei filtri
    std::complex<double> sum {0, 0};
    for (std::size_t i = 2000; i + 1 < out.size (); ++i) sum += std::complex<double> (out[i + 1]) * std::conj (std::complex<double> (out[i]));
    return declared + std::arg (sum) / (2 * M_PI) * IqOut::OutRate;
  }

  Facts good ()
  {
    Facts f;
    f.tap = {If, false};
    f.fs = 192000;
    f.open = f.centreRead = f.radioAnswers = f.txKnown = true;
    f.sdrHz = sdrCentre (f.tap, f.fs);
    return f;
  }

  bool has (Facts const& f, Item i)
  {
    auto const v = check (f);
    return std::find (v.begin (), v.end (), i) != v.end ();
  }

  // Un minuto con la radio che si sposta: NBMODES ne legge la frequenza ogni pollMs, manda l'I/Q, MAP65 riempie la memoria. A fine
  // minuto ogni pezzo rimasto dev'essere col centro dell'ultimo pacchetto. Pezzi da 20 ms, come il giro del motore
  struct Minute
  {
    int kept {0}, silent {0}, wrong {0}, late {0}, changes {0}, polls {0};
    long long rewritten {0};
    double centre {0}, radio {0};
  };
  Minute minute (std::function<double (double s)> const& radio, double fs, int pollMs = 500, bool clean = true)
  {
    struct Piece {double centre; double error; bool silent;};
    Tap const t {If, false};
    double const sdr = sdrCentre (t, fs);
    std::vector<Piece> memory;
    Follower follower;
    LinradCentre receiver;
    receiver.restart ();
    Minute m;
    double known = 0, before = 0;
    for (int ms = 0; ms < 60000; ms += 20)
      {
        if (ms % pollMs == 0)
          {
            known = radio (ms / 1000.0);
            ++m.polls;
          }
        double const c = follower.follow (t, known, sdr, fs, ms), real = radio (ms / 1000.0);
        if (before > 0 && c != before) ++m.changes;
        before = c;
        int const k = int (memory.size ());
        bool const inBand = std::abs (sdrOf (t, known, c) - sdr) + IqOut::HalfBand <= 0.5 * fs;
        if (inBand)
          {
            int const from = receiver.silenceFrom (c / 1e6, k);
            if (clean) for (int i = from; i < k; ++i, ++m.rewritten) memory[std::size_t (i)].silent = true;
          }
        memory.push_back ({c, known - real, !inBand});
        m.centre = inBand ? c : m.centre;
      }
    m.radio = radio (59.98);
    for (auto const& p : memory)
      if (p.silent) ++m.silent;
      else
        {
          ++m.kept;
          if (p.centre != m.centre) ++m.wrong;            // uscirebbe spostato di tutto il cambio
          else if (std::abs (p.error) > 1) ++m.late;      // la radio si e' mossa e il CAT non l'ha ancora detto
        }
    return m;
  }
}

class TestNbmIfTap : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void the_radio_is_at_the_centre_of_the_if ()
  {
    for (bool inverted : {false, true})
      {
        Tap const t {If, inverted};
        QCOMPARE (rfOf (t, 144.125e6, If), 144.125e6);
        QCOMPARE (rfOf (t, 144.125e6, If + 10000), inverted ? 144.115e6 : 144.135e6);
        for (double f : {If - 40000, If, If + 12345}) QCOMPARE (sdrOf (t, 144.125e6, rfOf (t, 144.125e6, f)), f);
      }
  }

  void a_carrier_comes_out_at_its_frequency_data ()
  {
    QTest::addColumn<bool> ("inverted");
    QTest::addColumn<double> ("fs");
    QTest::addColumn<double> ("radio");
    QTest::addColumn<double> ("rf");
    for (bool inverted : {false, true})
      for (double fs : {96000.0, 192000.0, 384000.0, 2.0e6})
        for (double radio : {144.125e6, 144.1257e6})          // anche col centro non a kHz interi
          for (double off : {-31000.0, 1500.0, 37250.0})
            QTest::addRow ("%s, %d kS/s, radio %.1f kHz, %+.0f Hz", inverted ? "invertito" : "diritto", int (fs / 1000), radio / 1000, off)
              << inverted << fs << radio << radio + off;
  }
  void a_carrier_comes_out_at_its_frequency ()
  {
    QFETCH (bool, inverted);
    QFETCH (double, fs);
    QFETCH (double, radio);
    QFETCH (double, rf);
    Tap const t {If, inverted};
    double const declared = Follower {}.follow (t, radio, sdrCentre (t, fs), fs, 0);
    double const seen = received (t, radio, rf, declared, fs);
    QVERIFY2 (std::abs (seen - rf) < 1.0, qPrintable (QString::number (seen - rf)));
  }

  // la radio si sposta di poco: il centro dichiarato no, e la stazione resta dov'era
  void a_small_move_keeps_the_station_in_place ()
  {
    for (bool inverted : {false, true})
      {
        Tap const t {If, inverted};
        double const fs = 192000, sdr = sdrCentre (t, fs), rf = 144.110e6;
        Follower f;
        double const first = f.follow (t, 144.125e6, sdr, fs, 0), second = f.follow (t, 144.1268e6, sdr, fs, 1000);
        QCOMPARE (second, first);
        QVERIFY (std::abs (received (t, 144.125e6, rf, first, fs) - rf) < 1.0);
        QVERIFY (std::abs (received (t, 144.1268e6, rf, second, fs) - rf) < 1.0);
      }
  }

  void the_centre_follows_the_radio ()
  {
    Tap const t {If, false};
    double const sdr = sdrCentre (t, 192000);
    Follower f;
    QCOMPARE (f.follow (t, 0, sdr, 192000, 0), 0.0);
    QCOMPARE (f.follow (t, 144.125e6, sdr, 192000, 0), 144.125e6);
    QCOMPARE (f.follow (t, 144.140e6, sdr, 192000, 500), 144.140e6);
    QCOMPARE (f.follow (t, 432.0654e6, sdr, 192000, 1000), 432.065e6);
    QCOMPARE (f.follow (t, 0, sdr, 192000, 1500), 432.065e6);              // il CAT tace: si va avanti con l'ultima
    QCOMPARE (f.follow (t, 432.100e6, sdr, 192000, 2000), 432.100e6);
    QCOMPARE (f.follow (t, 432.150e6, sdr, 192000, 2100), 432.100e6);      // troppo presto
    QCOMPARE (f.follow (t, 432.200e6, sdr, 192000, 2250), 432.200e6);      // e poi subito l'ultima
    QCOMPARE (f.follow (t, 432.300e6, sdr, 192000, 100), 432.300e6);       // orologio del PC tornato indietro
    // col quarzo storto di 10 ppm la radio, dovunque si fermi, non resta mai muta
    {
      Tap const u {73.095e6, false};
      double const c = sdrCentre (u, 192000), err = 731;
      IqOut iq {192000, c, u.ifHz};
      for (double way : {1.0, -1.0})
        {
          Follower g;
          long long ms = 0;
          for (double radio = 144.100e6; radio < 144.130e6; radio += 137)
            {
              double const centre = g.follow (u, radio, c, 192000, ms += 500, err);
              iq.setOut (sdrOf (u, radio, centre) + way * err);
              QVERIFY (iq.inBand (Follower::KeepHz + err));
            }
        }
    }
    // dovunque la radio si fermi, i 92 kHz attorno al centro dichiarato stanno in quello che l'SDR riceve
    for (double fs : {96000.0, 192000.0, 384000.0, 2.0e6})
      for (bool inverted : {false, true})
        {
          Tap const u {If, inverted};
          double const c = sdrCentre (u, fs);
          IqOut iq {fs, c, If};          // una volta sola: i filtri sono la parte lenta
          Follower g;
          long long ms = 0;
          for (double radio = 144.100e6; radio < 144.130e6; radio += 137)
            {
              double const centre = g.follow (u, radio, c, fs, ms += 500);
              QCOMPARE (std::fmod (centre, 1000.0), 0.0);
              iq.setOut (sdrOf (u, radio, centre));
              QVERIFY (iq.inBand ());
            }
        }
  }

  void turning_the_knob_data ()
  {
    QTest::addColumn<int> ("how");
    QTest::addColumn<double> ("fs");
    char const * const names[] {"ferma", "giro lento", "giro veloce", "cambio banda", "salto a meta' periodo", "avanti e indietro", "Doppler"};
    for (int how = 0; how < 7; ++how)
      for (double fs : {96000.0, 192000.0, 384000.0}) QTest::addRow ("%s, %d kS/s", names[how], int (fs / 1000)) << how << fs;
  }
  void turning_the_knob ()
  {
    QFETCH (int, how);
    QFETCH (double, fs);
    double const f0 = 144.125e6;
    std::function<double (double)> const radio = [=] (double s) {
        double const turning = qBound (0.0, s - 10, 20.0);                    // dal secondo 10 al 30
        switch (how)
          {
          case 1: return f0 + 10 * std::floor (turning * 10);                 // 100 Hz al secondo
          case 2: return f0 + 10 * std::floor (turning * 2000);               // 20 kHz al secondo
          case 3: return s < 20 ? f0 : 432.065e6;
          case 4: return s < 30 ? f0 : f0 + 25000;
          case 5: return f0 + (int (turning) % 2 ? 30000.0 : 0.0);
          case 6: return f0 + 340 - 0.01 * s * 60;
          default: return f0;
          }
      };
    auto const m = minute (radio, fs);
    QCOMPARE (m.wrong, 0);                                                    // mai una stazione alla frequenza sbagliata
    QVERIFY (std::abs (m.centre - m.radio) <= 5000);                          // a fine minuto si e' dove sta la radio
    QVERIFY (m.changes <= 60 * 4 && m.changes <= m.polls);
    QVERIFY (m.rewritten <= 3000);                                            // ogni pezzo al piu' una volta
    QVERIFY2 (m.kept >= 1450, qPrintable (QString::number (m.kept)));         // dopo l'ultimo spostamento si riceve tutto
    if (how == 0 || how == 6) QVERIFY (m.changes == 0 && m.kept == 3000);     // ferma, o solo Doppler: niente da togliere
    if (how == 1) QVERIFY (m.changes <= 1);
    if (how == 4) QVERIFY (m.late == 0 && m.kept == 1500);
    // la prova sa accorgersene: senza togliere niente, dopo un salto le stazioni di prima uscirebbero sbagliate
    if (how == 3 || how == 4) QVERIFY (minute (radio, fs, 500, false).wrong > 900);
  }

  // una radio che manda la frequenza di continuo (TCI, CI-V Transceive): niente raffiche
  void a_chatty_radio ()
  {
    auto const m = minute ([] (double s) {return 144.0e6 + 10 * std::floor (s * 2000);}, 192000, 20);
    QCOMPARE (m.wrong, 0);
    QVERIFY (m.changes > 100 && m.changes <= 240);
    QVERIFY (m.rewritten <= 3000);
  }

  void silence_only_what_is_old ()
  {
    LinradCentre c;
    c.restart ();
    QCOMPARE (c.silenceFrom (144.125, 0), 0);
    QCOMPARE (c.silenceFrom (144.125, 174), 174);
    QCOMPARE (c.silenceFrom (144.140, 348), 0);
    QCOMPARE (c.silenceFrom (144.140, 522), 522);
    QCOMPARE (c.silenceFrom (144.150, 696), 348);              // quello di prima e' gia' a silenzio
    c.restart ();
    QCOMPARE (c.silenceFrom (144.150, 0), 0);
    QCOMPARE (c.silenceFrom (144.150, 174), 174);
    c.restart ();
    QCOMPARE (c.silenceFrom (144.160, 0), 0);                  // cambiato fra un minuto e l'altro: niente da togliere
  }

  // il paracadute (voce 810) con l'SDR fermo sulla IF e la mano sulla manopola
  void the_guard_does_not_wake_up ()
  {
    for (int how = 0; how < 3; ++how)
      {
        RadioGuard g;
        qint64 now = 100000, hz = 144125000;
        g.commanded (now, hz);
        QVERIFY (!g.reading (now += 500, hz, false));
        g.sdrAsked (now, qRound64 (sdrCentre ({If, false}, 192000)));
        for (int i = 0; i < 240; ++i)
          {
            hz += how == 0 ? 50 : how == 1 ? 10000 : 0;
            if (how == 2 && i % 30 == 29) hz = hz == 144125000 ? 432065000 : 144125000;
            QVERIFY (!g.reading (now += 500, hz, false));
          }
      }
  }

  void the_sdr_never_follows_the_band ()
  {
    Tap const t {If, false};
    for (double fs : {96000.0, 192000.0, 2.0e6})
      {
        QVERIFY (reaches (t, sdrCentre (t, fs), fs));
        QVERIFY (std::abs (sdrCentre (t, fs) - If) <= fs / 4);
      }
    QCOMPARE (sdrCentre (t, 96000), If);
    QVERIFY (std::abs (sdrCentre (t, 192000) - If) > 45000);   // riga dello zero fuori dai 90 kHz
    QCOMPARE (sdrCentre ({30000, false}, 192000), 30000.0);    // mai una frequenza negativa
    QVERIFY (!reaches (t, If, 48000));
    QVERIFY (!reaches (t, 144.125e6, 2.0e6));
  }

  void radio_frequency_with_transverters ()
  {
    // la radio riceve la banda da sola; Doppler di 340 Hz gia' nella radio
    QCOMPARE (radioRf ({144.120e6, 340, 0, 0}, 144.125e6), 144.12034e6);
    // transverter nelle Impostazioni: si mostrano i 144, la radio sta sui 28
    QCOMPARE (radioRf ({144.120e6, -116e6 + 340, -116e6, 116e6}, 144.125e6), 144.12034e6);
    // scritto solo nella finestra, NBMODES sui 28
    QCOMPARE (radioRf ({28.120e6, 0, 0, 116e6}, 144.125e6), 144.120e6);
    // scritto nella finestra, ma la radio mostra gia' i 144
    QCOMPARE (radioRf ({144.120e6, 0, 0, 116e6}, 144.125e6), 144.120e6);
    // la radio e' andata in 20 o in 12 metri: li' il transverter non c'entra
    QCOMPARE (radioRf ({14.074e6, 0, 0, 116e6}, 144.125e6), 14.074e6);
    QCOMPARE (radioRf ({24.915e6, 0, 0, 116e6}, 144.125e6), 24.915e6);
    QCOMPARE (radioRf ({29.600e6, 0, 0, 116e6}, 144.125e6), 145.600e6);
    // senza transverter la banda la decide la radio, non la finestra
    QCOMPARE (radioRf ({50.190e6, 0, 0, 0}, 144.125e6), 50.190e6);
    QCOMPARE (radioRf ({0, 0, 0, 0}, 144.125e6), 0.0);
  }

  void transmitting_mutes_every_band ()
  {
    QVERIFY (txMute ({If, false}, true, false));
    QVERIFY (!txMute ({If, false}, false, true));
    // senza IF vale quello di sempre
    QVERIFY (txMute ({}, true, true));
    QVERIFY (!txMute ({}, true, false));
  }

  void without_the_if_nothing_changes ()
  {
    std::complex<float> x {1, 2};
    upright ({0, true}, &x, 1);
    QCOMPARE (x.imag (), 2.f);
    QVERIFY (!Tap {}.on ());
  }

  void what_can_be_read ()
  {
    auto f = good ();
    QVERIFY (has (f, Item::CentreOk) && has (f, Item::RadioOk) && !has (f, Item::TxUnseen));
    f.centreRead = false;                                      // DLL senza GetHWLO: mai «giusto» con la frequenza chiesta
    QVERIFY (has (f, Item::CentreUnread) && !has (f, Item::CentreOk));
    f = good ();
    f.sdrHz = If + 20000;                                      // spostata dalla sua finestra, ma la IF ci sta
    QVERIFY (has (f, Item::CentreElsewhere));
    f.sdrHz = 144.125e6;                                       // e' rimasta sulla banda
    QVERIFY (check (f).front () == Item::OutOfReach);
    f = good ();
    f.open = false;                                            // non ancora aperto: della sua frequenza non si dice niente
    QVERIFY (!has (f, Item::CentreOk) && !has (f, Item::CentreUnread) && !has (f, Item::OutOfReach));
    f.fs = 48000;
    QVERIFY (check (f).front () == Item::RateTooLow);
    f = good ();
    f.centreIsRadio = true;
    QVERIFY (check (f).front () == Item::CentreIsRadio);
    f = good ();
    f.radioAnswers = false;
    QVERIFY (check (f).front () == Item::RadioSilent);
    f.byHand = true;
    QVERIFY (check (f).front () == Item::RadioByHand);
    f.txKnown = false;
    QVERIFY (has (f, Item::TxUnseen));
    f.tap = {};
    QVERIFY (check (f).empty ());                              // chi non usa la IF non vede niente
  }
};

QTEST_GUILESS_MAIN (TestNbmIfTap)
#include "test_nbm_if_tap.moc"
