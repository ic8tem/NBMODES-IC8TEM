// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 820): il motore di MSKMAP (mskmap/engine.hpp) su segnali calcolati
#include <QtTest>
#include <cmath>
#include <set>
#include "mskmap/engine.hpp"
#include "mskmap/screen.hpp"
#include "nbm_msk_signal.hpp"

extern "C" void msk144decodeframe_ (std::complex<float> * c, float * softbits, char * message, int * ok, std::size_t);

using nbm::mskmap::Decode;
using nbm::mskmap::Engine;
using nbm::mskmap::PingList;

namespace
{
  std::vector<Decode> run (Engine& e, MskScene const& s)
  {
    std::vector<Decode> all;
    for (std::size_t b = 0; b + std::size_t (e.blockSize ()) <= s.x.size (); b += std::size_t (e.hopSize ()))
      for (auto const& d : e.process (&s.x[b], double (b) / MskScene::Fs)) all.push_back (d);
    return all;
  }
  Decode const * find (std::vector<Decode> const& all, std::string const& message)
  {
    for (auto const& d : all) if (d.message == message) return &d;
    return nullptr;
  }
}

class TestNbmMskmapEngine final : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  // il filtro in C++ non deve scartare niente che la routine di WSJT-X decodifica, dai segnali buoni a quelli al limite
  void the_screen_loses_nothing ()
  {
    char message[38] {}, sent[37], text[37];
    std::memset (message, ' ', 37);
    std::memcpy (message, "CQ I1AAA JN45", 13);
    int tone[144], check = 0, type = 1;
    genmsk_128_90_ (message, &check, sent, tone, &type, 37, 37);
    std::mt19937 rng {820};
    std::normal_distribution<float> noise (0.f, 1.f);
    int decoded = 0, passed = 0, lost = 0, total = 0;
    for (int run = 0; run < 6000; ++run, ++total)
      {
        float const amp = 0.45f + 0.1f * float (run % 10), turn = 0.37f * float (run);
        std::complex<float> c[864];
        double phase = turn;
        for (int i = 0; i < 864; ++i)
          {
            c[i] = std::polar (amp, float (phase)) + std::complex<float> {noise (rng), noise (rng)};
            phase += 2 * std::acos (-1.0) * (tone[i / 6] ? 500 : -500) / 12000;
          }
        bool const may = nbm::mskmap::mayDecode (c);
        float soft[144];
        int ok = 0;
        msk144decodeframe_ (c, soft, text, &ok, sizeof text);
        decoded += ok > 0;
        passed += may;
        lost += ok > 0 && !may;
      }
    qInfo ("decodificate %d su %d, passate dal filtro %d, perse %d", decoded, total, passed, lost);
    QVERIFY (decoded > 1500 && decoded < total - 500);
    QVERIFY2 (lost * 500 <= decoded, qPrintable (QString::number (lost)));   // solo arrotondamenti: al piu' due su mille
    QVERIFY (passed < total);
  }

  // la domanda della voce: stazioni fuori dalla frequenza di chiamata, nello stesso momento, dai bordi della banda al centro
  void stations_all_over_the_band ()
  {
    MskScene s {4};
    struct {double at, hz; char const * text;} const pings[] {
      {0.8, -43300, "CQ I1AAA JN45"}, {1.0, -20150, "CQ I2BBB JN45"}, {1.1, 480, "IC8TEM I3CCC JN55"},
      {1.2, 11020, "CQ I4DDD JN54"}, {2.2, 43400, "CQ I5EEE JN53"}};
    for (auto const& p : pings) s.add (p.at, p.hz, 8, 0.12, p.text);
    Engine e {{}};
    QCOMPARE (e.channels (), 89);
    auto const all = run (e, s);
    for (auto const& p : pings)
      {
        auto const * d = find (all, p.text);
        QVERIFY2 (d, p.text);
        QVERIFY2 (std::abs (d->hz - p.hz) < 25, qPrintable (QString::number (d->hz)));
        QVERIFY2 (d->to > p.at && d->from < p.at + 1.2, qPrintable (QString {"%1-%2"}.arg (d->from).arg (d->to)));
        QVERIFY2 (std::abs (d->db - 8) < 6, qPrintable (QString::number (d->db)));
      }
    // e niente altro: ogni riga e' uno dei messaggi trasmessi, alla sua frequenza
    for (auto const& d : all)
      QVERIFY2 (std::any_of (std::begin (pings), std::end (pings), [&d] (auto const& p) {return d.message == p.text && std::abs (d.hz - p.hz) < 40;}), d.message.c_str ());
  }

  // un segnale debole e continuo non passa la soglia dei ping corti: lo trovano le medie lunghe
  void long_averages_find_the_weak_steady_signal ()
  {
    MskScene s {5};
    s.add (0, 7300, -5.5, 0, "CQ I6FFF JN63");
    Engine::Config c;
    c.low = 5000;
    c.high = 10000;
    Engine with {c};
    auto const all = run (with, s);
    QVERIFY (find (all, "CQ I6FFF JN63"));
    c.longAverages = false;
    Engine without {c};
    QVERIFY (run (without, s).size () < all.size ());
  }

  // aprendo MSKMAP mentre una stazione forte sta gia' trasmettendo: dB giusti, e una riga sola che si allunga
  void a_strong_station_already_on ()
  {
    MskScene s {4};
    s.add (0, 6200, 15, 0, "CQ I9KKK JM68");
    Engine::Config c;
    c.low = 4000;
    c.high = 8000;
    Engine e {c};
    auto const all = run (e, s);
    QVERIFY (all.size () >= 10);
    PingList l;
    int rows = 0;
    for (auto const& d : all)
      {
        bool isNew = false;
        l.add (d, &isNew);
        rows += isNew;
        QVERIFY2 (std::abs (d.db - 15) < 3, qPrintable (QString::number (d.db)));
      }
    QCOMPARE (rows, 1);
  }

  void noise_gives_nothing ()
  {
    MskScene s {8};
    Engine e {{}};
    auto const all = run (e, s);
    QVERIFY2 (all.empty (), all.empty () ? "" : all.front ().message.c_str ());
  }

  // NBMODES manda zeri mentre trasmette: niente decodifiche, e appena finisce si riprende subito
  void silence_while_transmitting ()
  {
    MskScene s {5};
    std::fill (s.x.begin () + 1 * MskScene::Fs, s.x.begin () + 3 * MskScene::Fs, std::complex<float> {});
    s.add (3.3, -9000, 8, 0.12, "CQ I7GGG JN80");
    Engine e {{}};
    auto const all = run (e, s);
    QVERIFY (find (all, "CQ I7GGG JN80"));
    for (auto const& d : all) QCOMPARE (d.message, std::string {"CQ I7GGG JN80"});
    std::vector<std::complex<float>> const zeros (std::size_t (e.blockSize ()));
    QVERIFY (e.process (zeros.data (), 5).empty ());
  }

  void the_spectrum_shows_the_signal_where_it_is ()
  {
    MskScene s {1};
    s.add (0, 22000, 25, 0, "CQ I8HHH JN70");
    Engine e {{}};
    e.process (s.x.data (), 0);
    auto const p = e.spectrum (-44000, 44000, 880);
    QCOMPARE (p.size (), std::size_t (880));
    int const top = int (std::max_element (p.begin (), p.end ()) - p.begin ());
    QVERIFY2 (std::abs (top * 100 - 44000 - 22000) < 1200, qPrintable (QString::number (top)));
  }

  void impossible_messages ()
  {
    for (auto const * m : {"<...> CUD6OXGJ CO", "<IC8TEM> CUD6 OXGJCO RR73", "CUD6 OXGJCO <...>", "CUD6 OXGJCO <...> 73"}) QVERIFY2 (!nbm::mskmap::possible (m), m);
    for (auto const * m : {"CQ I1ABC JN45", "CQ EA8/I1ABC", "CQ DX I1ABC JN45", "<...> EA8/I1ABC", "<...> EA8/I1ABC RR73", "<IC8TEM> EA8/I1ABC 73", "<...> I1ABC RRR",
                           "<...> I1ABC JN45", "<...> I1ABC R JN45", "<...> I1ABC +05", "<...> I1ABC R-02", "I1ABC <...> JN45", "I1ABC <EA8/I2DEF> R+01",
                           "EA8/I1ABC <...> RRR", "EA8/I1ABC <...>", "<...> <...> 570007 JO22AA", "<...> I1ABC 579 WI", "<...> I1ABC 16A EMA", "<...> I1ABC R 16A EMA",
                           "K1ABC RR73; W9XYZ <KH1/KH7Z> -08", "TU; <...> K1ABC 579 WI", "TNX BOB 73 GL", "A B C D", "CQ DX <...>"})
      QVERIFY2 (nbm::mskmap::possible (m), m);
  }

  void one_row_for_one_ping ()
  {
    PingList l;
    Decode d;
    d.hz = 1000;
    d.from = 1.0;
    d.to = 1.1;
    d.db = 3;
    d.message = "CQ I1AAA JN45";
    bool isNew = false;
    int const id = l.add (d, &isNew).id;
    QVERIFY (isNew);
    d.from = 1.05;
    d.to = 1.4;
    d.db = 6;
    auto const& same = l.add (d, &isNew);
    QVERIFY (!isNew);
    QCOMPARE (same.id, id);
    QCOMPARE (same.from, 1.0);
    QCOMPARE (same.to, 1.4);
    d.hz = 6000;                               // lo stesso messaggio altrove e' un'altra riga
    QVERIFY (l.add (d, &isNew).id != id);
    QVERIFY (isNew);
    d.from = 9;
    d.to = 9.1;                                // e anche otto secondi dopo
    l.add (d, &isNew);
    QVERIFY (isNew);
  }
};

QTEST_GUILESS_MAIN (TestNbmMskmapEngine)

#include "test_nbm_mskmap_engine.moc"
