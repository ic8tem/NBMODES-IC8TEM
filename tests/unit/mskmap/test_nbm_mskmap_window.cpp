// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 820): la finestra di MSKMAP, i pacchetti Linrad e la richiesta a NBMODES (Network/NbmQsyLink.hpp).
// Senza schermo; il ricevitore e' un socket di questa stessa prova e NBMODES un QLocalServer finto
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QLocalServer>
#include <QLocalSocket>
#include <QMenu>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QUdpSocket>
#include <QUuid>
#include <QtTest>
#include <cmath>
#include "Audio/NbmIqOut.hpp"
#include "Network/LinradPolarization.hpp"
#include "Network/NbmQsyLink.hpp"
#include "mskmap/window.hpp"
#include "nbm_msk_signal.hpp"

using namespace nbm::mskmap;

namespace
{
  Line line (int id, QString const& message, double mhz, int db = 5, int ms = 80)
  {
    Line l;
    l.id = id;
    l.message = message;
    l.mhz = mhz;
    l.db = db;
    l.ms = ms;
    l.utcMs = QDateTime::currentMSecsSinceEpoch ();
    return l;
  }
  State state (double center)
  {
    State s;
    s.receiving = true;
    s.centerMHz = center;
    return s;
  }
}

class TestNbmMskmapWindow final : public QObject
{
  Q_OBJECT

  QTemporaryDir dir_;
  QString file (char const * name) {return dir_.filePath (QLatin1String (name));}
  template<typename T> static T * part (QWidget& w, char const * name)
  {
    auto * p = w.findChild<T *> (QLatin1String (name));
    if (!p) qFatal ("manca %s", name);
    return p;
  }

private Q_SLOTS:
  void initTestCase () {QLocale::setDefault (QLocale::c ());}

  void who_is_calling_data ()
  {
    QTest::addColumn<QString> ("message");
    QTest::addColumn<QString> ("call");
    QTest::addColumn<QString> ("grid");
    QTest::addColumn<bool> ("cq");
    auto const row = [] (char const * m, char const * c, char const * g, bool cq) {QTest::newRow (m) << QString {m} << QString {c} << QString {g} << cq;};
    row ("CQ I1ABC JN45", "I1ABC", "JN45", true);
    row ("CQ DX I1ABC JN45", "I1ABC", "JN45", true);
    row ("CQ 270 I1ABC JN45", "I1ABC", "JN45", true);
    row ("IC8TEM I1ABC JN45", "I1ABC", "JN45", false);
    row ("IC8TEM I1ABC +05", "I1ABC", "", false);
    row ("IC8TEM I1ABC R-02", "I1ABC", "", false);
    row ("IC8TEM I1ABC RR73", "I1ABC", "", false);
    row ("<IC8TEM> EA8/I1ABC 73", "EA8/I1ABC", "", false);
    row ("CQ EA8/I1ABC", "EA8/I1ABC", "", true);
    row ("<...> I1ABC 73", "I1ABC", "", false);
    row ("TNX 73 GL", "", "", false);
    row ("", "", "", false);
  }
  void who_is_calling ()
  {
    QFETCH (QString, message);
    auto const s = senderOf (message);
    QTEST (s.call, "call");
    QTEST (s.grid, "grid");
    QTEST (s.cq, "cq");
  }

  // i campioni messi nel pacchetto da NBMODES (Audio/NbmIqOut.hpp) tornano uguali
  void packets_of_nbmodes ()
  {
    std::vector<std::complex<float>> x (nbm::linrad::Pairs);
    for (std::size_t i = 0; i < x.size (); ++i) x[i] = std::polar (100.f, 0.1f * float (i));
    char p[nbm::linrad::Bytes];
    nbm::linrad::pack (p, 144.350, 0, 77, x.data (), 1);
    auto const u = unpack (p, sizeof p, LinradPolarization::First);
    QVERIFY (u.ok);
    QCOMPARE (u.block, std::uint16_t (77));
    QCOMPARE (u.centerMHz, 144.350);
    QCOMPARE (u.samples.size (), x.size ());
    for (std::size_t i = 0; i < x.size (); ++i) QVERIFY2 (std::abs (u.samples[i] - x[i]) < 0.01f, qPrintable (QString::number (i)));
    QVERIFY (!unpack (p, 20, LinradPolarization::First).ok);
    QVERIFY (!unpack (p, int (sizeof p) - 3, LinradPolarization::First).ok);
    p[22] = 9;
    QVERIFY (!unpack (p, sizeof p, LinradPolarization::First).ok);
  }

  void rows_stations_and_log ()
  {
    {
      Window w {file ("a.ini"), file ("a.txt"), 0, true, "nessuno"};
      w.addLine (line (1, "CQ I1ABC JN45", 144.3621), true);
      w.addLine (line (2, "IC8TEM I2DEF +05", 144.3550), true);
      w.addLine (line (1, "CQ I1ABC JN45", 144.3621, 9, 300), false);   // il ping si allunga: la riga e' sempre quella
      auto * pings = part<QTableWidget> (w, "mskPings"), * stations = part<QTableWidget> (w, "mskStations");
      QCOMPARE (pings->rowCount (), 2);
      QCOMPARE (pings->item (0, 1)->text (), QString {"144.362"});
      QCOMPARE (pings->item (0, 2)->text (), QString {"+100"});
      QCOMPARE (pings->item (0, 3)->text (), QString {"9"});
      QCOMPARE (pings->item (0, 4)->text (), QString {"300"});
      QCOMPARE (stations->rowCount (), 2);
      w.addLine (line (3, "IC8TEM I1ABC -02", 144.3597, -2), true);
      QCOMPARE (stations->rowCount (), 2);
      int const r = stations->findItems ("I1ABC", Qt::MatchExactly).at (0)->row ();
      QCOMPARE (stations->item (r, 1)->text (), QString {"JN45"});      // il locatore di prima resta
      QCOMPARE (stations->item (r, 2)->text (), QString {"144.360"});
      QCOMPARE (stations->item (r, 3)->text (), QString {"-300"});
      QCOMPARE (stations->item (r, 4)->text (), QString {"9"});
      QCOMPARE (stations->item (r, 5)->text (), QString {"2"});

      part<QCheckBox> (w, "mskOnlyCq")->setChecked (true);
      QVERIFY (!pings->isRowHidden (0));
      QVERIFY (pings->isRowHidden (1));
      w.addLine (line (4, "IC8TEM I3GHI R+01", 144.37), true);
      QVERIFY (pings->isRowHidden (3));
    }
    QFile log {file ("a.txt")};
    QVERIFY (log.open (QIODevice::ReadOnly | QIODevice::Text));
    auto const lines = QString::fromLatin1 (log.readAll ()).split ('\n', Qt::SkipEmptyParts);
    QCOMPARE (lines.size (), 4);                                          // una riga per ping, col valore finale
    QVERIFY2 (lines[0].contains ("144.362 MSK144    9   300  +100  CQ I1ABC JN45"), qPrintable (lines[0]));
  }

  // piu' di 3000 ping: se ne vanno i piu' vecchi, e quelli ancora aperti si aggiornano sulla riga giusta
  void a_long_day ()
  {
    Window w {file ("g.ini"), {}, 0, true, "nessuno"};
    auto * pings = part<QTableWidget> (w, "mskPings");
    for (int i = 0; i < 3005; ++i) w.addLine (line (i, "CQ I1ABC JN45", 144.360, i % 20), true);
    QCOMPARE (pings->rowCount (), 3000);
    w.addLine (line (3003, "CQ I1ABC JN45", 144.360, 44), false);
    QCOMPARE (pings->item (2998, 3)->text (), QString {"44"});
    for (auto * a : w.findChildren<QAction *> ()) if (a->text () == "Clear") a->trigger ();
    QCOMPARE (pings->rowCount (), 0);
    w.addLine (line (3004, "CQ I1ABC JN45", 144.360, 33), false);          // era aperto quando si e' pulito: torna una riga
    QCOMPARE (pings->rowCount (), 1);
    w.addLine (line (3004, "CQ I1ABC JN45", 144.360, 34), false);
    QCOMPARE (pings->rowCount (), 1);
    QCOMPARE (pings->item (0, 3)->text (), QString {"34"});
  }

  // un segnale senza Doppler sta in mezzo a un canale, e ogni punto del tratto e' a non piu' di 500 Hz da uno
  void channels_sit_on_the_whole_khz ()
  {
    for (double const center : {144.350, 50.270, 144.3503, 144.34951})
      for (auto const& r : {Channels {-HalfBand, HalfBand}, Channels {-10000 + Audio, 20000 + Audio}, Channels {700, 1700}})
        {
          auto const c = channelsFor (center, r.low, r.high);
          double const radio = center * 1e6 + c.low - Audio;
          QVERIFY2 (std::abs (radio - std::round (radio / 1000) * 1000) < 0.01, qPrintable (QString::number (radio, 'f', 2)));
          QVERIFY (std::abs (std::remainder (c.high - c.low, 1000)) < 0.01 || c.high == HalfBand);
          QVERIFY (c.low >= -HalfBand && c.high <= HalfBand && c.high >= c.low);
          double const last = c.low + std::floor ((c.high - c.low + 0.01) / 1000) * 1000;
          if (r.low > -HalfBand) QVERIFY (c.low - 500 <= r.low + 0.01 && last + 500 >= r.high - 0.01);
          else QVERIFY (c.low - 1000 < -HalfBand && last + 1000 > HalfBand);
        }
    auto const c = channelsFor (144.350, -HalfBand, HalfBand);
    QCOMPARE (c.low, -43500.);
    QCOMPARE (c.high, 43500.);
  }

  void range_follows_the_receiver ()
  {
    QVector<float> const flat (Decoder::Columns, 1.f);
    {
      Window w {file ("b.ini"), {}, 0, true, "nessuno"};
      auto * low = part<QDoubleSpinBox> (w, "mskLow"), * high = part<QDoubleSpinBox> (w, "mskHigh");
      QVERIFY (!low->isEnabled ());
      w.addSpectrum (flat, 144.350);
      QVERIFY (low->isEnabled ());
      QVERIFY (std::abs (low->value () - 144.3045) < 0.0011 && std::abs (high->value () - 144.3925) < 0.0011);
      low->setValue (144.340);
      high->setValue (144.370);
      w.addSpectrum (flat, 50.270);                                       // un'altra banda: tutto
      QVERIFY (std::abs (low->value () - 50.2245) < 0.0011);
    }
    Window w {file ("b.ini"), {}, 0, true, "nessuno"};
    w.addSpectrum (flat, 144.350);                                        // e tornando si ritrova il tratto scelto
    QCOMPARE (part<QDoubleSpinBox> (w, "mskLow")->value (), 144.340);
    QCOMPARE (part<QDoubleSpinBox> (w, "mskHigh")->value (), 144.370);
    part<QPushButton> (w, "mskAll")->click ();
    QVERIFY (std::abs (part<QDoubleSpinBox> (w, "mskLow")->value () - 144.3045) < 0.0011);
  }

  void the_state_is_said ()
  {
    Window w {file ("c.ini"), {}, 0, true, "nessuno"};
    auto * s = part<QLabel> (w, "mskStatus");
    auto now = state (144.350);
    now.load = 12;
    w.setState (now);
    QVERIFY (s->text ().contains ("144.350") && s->text ().contains ("12%"));
    now.slow = true;
    now.lostBlocks = 3;
    w.setState (now);
    QVERIFY (s->text ().contains ("slow") && s->text ().contains ("3 blocks"));
    now.silent = true;
    w.setState (now);
    QVERIFY (s->text ().contains ("transmitting"));
    w.setState ({});
    QVERIFY (s->text ().contains ("No signal"));
    QVERIFY (w.findChild<QMenu *> ("menuFile"));                          // dove IqSource::attach mette la fonte
  }

  void double_click_asks_nbmodes ()
  {
    // IC8TEM: centro ricevuto a 144348,7 = radio su 144347, audio a 1700, Doppler +200. E a 144348,2 l'audio e' a 1200, DF -300
    struct {double centre; qint64 radio; int df;} const heard[] {{144.3487, 144347000, 200}, {144.3482, 144347000, -300}, {144.3485, 144347000, 0},
      {144.34894, 144347000, 440}, {50.28145, 50280000, -50}, {432.3711, 432370000, -400}};
    for (auto const& h : heard)
      {
        QCOMPARE (nbm::qsylink::dialFor (h.centre - 0.0015), h.radio);
        QCOMPARE (nbm::qsylink::dfOf (h.centre - 0.0015), h.df);
      }

    auto const name = "nbm-mskmap-prova-" + QUuid::createUuid ().toString (QUuid::WithoutBraces);
    QLocalServer nbmodes;
    QVERIFY (nbmodes.listen (name));
    QByteArray got, news, answer = nbm::qsylink::line ({{"what", "qsy"}, {"ok", true}});
    connect (&nbmodes, &QLocalServer::newConnection, this, [&] {
        auto * c = nbmodes.nextPendingConnection ();
        connect (c, &QLocalSocket::readyRead, this, [&got, &news, &answer, c] {
            auto const l = c->readAll ();
            if (l.contains ("heard")) return void (news += l);
            got += l;
            c->write (answer);
            c->flush ();
          });
      });
    Window w {file ("d.ini"), {}, 0, true, name};
    w.addLine (line (1, "CQ I1ABC JN45", 144.36230), true);
    auto * text = part<QLabel> (w, "mskAnswer");
    // voce 851: ogni stazione si dice a NBMODES una volta sola, e di nuovo se cambia frequenza
    QTRY_COMPARE (news.count ('\n'), 1);
    auto const h = nbm::qsylink::parse (news);
    QVERIFY (h.heard && h.hz == 144362000 && h.df == 300 && h.call == "I1ABC" && h.grid == "JN45");
    QCOMPARE (nbm::qsylink::wanted (news), qint64 (0));                   // sentita non vuol dire spostati
    w.addLine (line (2, "IC8TEM I1ABC +05", 144.36230), true);
    w.addLine (line (3, "IC8TEM I1ABC +05", 144.37000), true);
    QTRY_COMPARE (news.count ('\n'), 2);
    QTest::qWait (200);
    QCOMPARE (news.count ('\n'), 2);
    QVERIFY (news.contains ("144370000"));
    w.addLine (line (4, "IC8TEM I1ABC +05", 144.36230), true);
    QTRY_COMPARE (news.count ('\n'), 3);
    Q_EMIT part<QTableWidget> (w, "mskStations")->cellDoubleClicked (0, 0);
    QTRY_VERIFY (text->text ().contains ("moving to 144.362"));
    QCOMPARE (nbm::qsylink::wanted (got), qint64 (144362000));
    // nella richiesta ci sono frequenza, nominativo e locatore: niente che possa far trasmettere
    QCOMPARE (QJsonDocument::fromJson (got).object ().keys (), (QStringList {"call", "cmd", "grid", "hz"}));
    QCOMPARE (nbm::qsylink::parse (got).call, QString {"I1ABC"});
    QCOMPARE (nbm::qsylink::parse (got).grid, QString {"JN45"});

    answer = nbm::qsylink::line ({{"what", "qsy"}, {"ok", false}, {"text", "Enable Tx"}});
    Q_EMIT part<QTableWidget> (w, "mskPings")->cellDoubleClicked (0, 0);
    QTRY_COMPARE (text->text (), QString {"Enable Tx"});

    nbmodes.close ();
    Window alone {file ("e.ini"), {}, 0, true, name + "-chiuso"};
    alone.tune (144.360);
    QTRY_VERIFY (part<QLabel> (alone, "mskAnswer")->text ().contains ("not open"));
  }

  void wrong_requests ()
  {
    for (auto const * bad : {"", "{}", "ciao", "{\"cmd\":\"tx\",\"hz\":144360000}", "{\"cmd\":\"qsy\"}", "{\"cmd\":\"qsy\",\"hz\":-5}", "{\"cmd\":\"qsy\",\"hz\":7074000}"})
      QVERIFY2 (!nbm::qsylink::wanted (bad), bad);
    // un nominativo o un locatore che non lo e' non arriva ai campi del QSO; una stazione sentita senza nominativo non vale
    auto const o = nbm::qsylink::parse ("{\"cmd\":\"qsy\",\"hz\":144360000,\"call\":\"CUD6 GJ\",\"grid\":\"ZZ99\"}");
    QVERIFY (o.hz == 144360000 && o.call.isEmpty () && o.grid.isEmpty ());
    QCOMPARE (nbm::qsylink::parse ("{\"cmd\":\"heard\",\"hz\":144360000}").hz, qint64 (0));
    QVERIFY (nbm::qsylink::serverName ({}, false) != nbm::qsylink::serverName ({}, true));
    QVERIFY (nbm::qsylink::serverName ({}, true) != nbm::qsylink::serverName ("due", true));
  }

  // decodifica ferma (CPU tutta presa da altri): la memoria non cresce, e quando riparte dice quanti blocchi ha saltato
  void a_stuck_decoder_does_not_fill_the_memory ()
  {
    Decoder d;
    std::vector<std::complex<float>> const second (96000, std::complex<float> {1, 0});
    for (int i = 1; i <= 120; ++i) d.push (second, 144.350, i * 1000, 0);
    QVERIFY2 (d.waiting () <= 10 && d.waiting () > 9, qPrintable (QString::number (d.waiting ())));
    qint64 skipped = 0;
    connect (&d, &Decoder::state, this, [&] (nbm::mskmap::State s) {skipped = s.lostBlocks;});
    d.start ();
    QTRY_VERIFY_WITH_TIMEOUT (skipped >= 360, 20000);                     // 110 s, un blocco ogni 0,3
    d.stop ();
  }

  // tutto insieme: pacchetti dalla rete, un pezzo perso per strada, e la stazione compare con la sua frequenza e il suo Doppler
  void from_the_network_to_the_window ()
  {
    MskScene s {4};
    s.add (1.0, 11700, 12, 0.15, "CQ I1ABC JN45");                      // centro a 144,3617: radio su 144,360 e Doppler +200
    s.add (2.0, -30000, 12, 0.15, "CQ I2DEF JN46");
    QUdpSocket out;
    QVERIFY (out.bind (QHostAddress {QHostAddress::LocalHost}, 0));
    int const port = out.localPort ();
    out.close ();
    Window w {file ("f.ini"), {}, port, true, "nessuno"};
    auto * stations = part<QTableWidget> (w, "mskStations");
    QTest::qWait (300);
    char p[nbm::linrad::Bytes];
    std::uint16_t block = 65000;                                          // il numero fa il giro
    int n = 0;
    for (std::size_t i = 0; i + nbm::linrad::Pairs <= s.x.size (); i += nbm::linrad::Pairs, ++block, ++n)
      {
        if (n > 200 && n < 206) continue;
        nbm::linrad::pack (p, 144.350, 0, block, &s.x[i], 1);
        out.writeDatagram (p, sizeof p, QHostAddress {QHostAddress::LocalHost}, quint16 (port));
        if (!(n % 40)) QTest::qWait (15);
      }
    QTRY_COMPARE_WITH_TIMEOUT (stations->rowCount (), 2, 120000);     // il filo a bassa priorita', a PC carico, aspetta gli altri
    int const r = stations->findItems ("I1ABC", Qt::MatchExactly).at (0)->row ();
    QVERIFY (std::abs (stations->item (r, 2)->data (Qt::UserRole).toDouble () - 144.3602) < 0.00003);
    QCOMPARE (stations->item (r, 2)->text (), QString {"144.360"});
    QVERIFY2 (std::abs (stations->item (r, 3)->text ().toInt () - 200) < 30, qPrintable (stations->item (r, 3)->text ()));
    QTRY_VERIFY (part<QLabel> (w, "mskStatus")->text ().contains ("5 packets lost") || part<QLabel> (w, "mskStatus")->text ().contains ("No signal"));
    QVERIFY (!w.grab ().isNull ());
  }
};

QTEST_MAIN (TestNbmMskmapWindow)

#include "test_nbm_mskmap_window.moc"
