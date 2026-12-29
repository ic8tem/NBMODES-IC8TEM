// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 565): dal ricevitore SDR al decoder vero di MAP65, senza radio. Come test_nbm_iq_qmap, con
// segnali JT65 e Q65: il decoder gira nel suo thread (run_m65_) e riceve le richieste come le manda la finestra di MAP65;
// la frequenza (MHz della sintonia e DF) si legge da map65_rx.log.
#include "tests/unit/common/NbmIqChain.hpp"
#include "map65/commons.h"
#include "Network/LinradCentre.hpp"
#include "map65/half_symbol_scheduler.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <atomic>
#include <memory>
#include <thread>

extern "C"
{
  void symspec_ (int * k, int * nxpol, int * ndiskdat, int * nb, int * nbslider, int * idphi, int * iqadjust,
                 int * iqapply, float * gainx, float * gainy, float * phasex, float * phasey, float * rejectx,
                 float * rejecty, float * px, float * py, float s[], int * nkhz, int * ihsym, int * nzap, float * slimit,
                 uchar lstrong[]);
  void recvpkt_ (int * nsam, quint16 * iblk, qint8 * nrx, int * k, double s1[], double s2[], double s3[]);
  void set_runtime_params_ (int rate, int nfft, int nfftBig);
}

namespace
{
  int const Rate {96000};
  int const Nfft {32768};
  int const Pairs {2 * 56 * Rate};                 // come MainWindow di MAP65

  struct Row
  {
    double mhz;
    int df, snr;
    double dt;
    QString message;
  };

  // le righe che MAP65 manda alla sua finestra: memoria circolare con intestazione versione, scrittura, lettura, numero
  struct Channel
  {
    std::int32_t header[4] {0, 0, 0, 0};
    std::vector<char> text = std::vector<char> (1 << 20, 0);
    bool contains (char const * what) const
    {
      return std::strstr (text.data (), what) != nullptr;
    }
    void clear ()
    {
      std::fill (text.begin (), text.end (), 0);
      header[1] = header[2] = 0;
    }
  };
}

class TestNbmIqMap65 : public QObject
{
  Q_OBJECT

private:
  QTemporaryDir dir_;
  std::vector<float> dd_, ss_, savg_, sdd_[2], sss_[2], ssavg_[2];
  Channel channel_;
  std::thread decoder_;

  void prepare (int ihsym, int minute)              // MainWindow::decode() di MAP65
  {
    double const fc = getFcenter ();
    int const ifc = int (1000.0 * (fc - int (fc)) + 0.5);
    int const span = 90;
    int const nfa = ifc - span / 2;
    setNhsym (ihsym);
    setNagain (0);
    setNutc (1200 + minute);
    setIdphi (0);
    setMousedf (0);
    setMousefqso (ifc);
    setNdepth (1);
    setNdepthq65 (3);
    setNdiskdat (0);
    setNeme (0);
    setNfa (nfa);
    setNfb (nfa + span);
    setNfshift (nfa + span / 2 - ifc);
    setNfcal (0);
    setMcall3 (0);
    setNtimeout (40);
    setNtol (500);
    setNxant (0);
    setMap65RxLog (ihsym == 280 ? 5 : 1);
    setNfsample (Rate);
    setNxpol (0);
    setNmode (10 * 2 + 2);                          // Q65-60B e JT65B, come alla prima apertura di MAP65
    setNsave (0);
    setMaxDrift (0);
    setMyCall ("IC8TEM");
    setMyGrid ("JN70");
    setHisCall ("");
    setHisGrid ("");
    setDatetime ("2026-Dec-22 12:00");
    setNewdat (1);
    setJunk1 (1234);
    setJunk2 (5678);
  }

  bool waitFor (char const * what, int ms)
  {
    QElapsedTimer t;
    for (t.start (); t.elapsed () < ms; QThread::msleep (20)) if (channel_.contains (what)) return true;
    return false;
  }

  std::vector<Row> readLog () const
  {
    std::vector<Row> rows;
    QFile f {dir_.filePath ("map65_rx.log")};
    if (!f.open (QFile::ReadOnly)) return rows;
    for (auto const& raw : f.readAll ().split ('\n'))
      {
        // JT65 f8.3,i5,f5.1,2i4,i5.4,2x,a22   Q65 f8.3,i5,f5.1,2i4,i5.4,2x,a28,': ',a1,...
        QString const line = QString::fromLatin1 (raw);
        if (line.size () < 34) continue;
        bool ok {false}, okDf {false};
        Row r;
        r.mhz = line.mid (0, 8).toDouble (&ok);
        r.df = line.mid (8, 5).trimmed ().toInt (&okDf);
        if (!ok || !okDf) continue;
        r.dt = line.mid (13, 5).toDouble ();
        r.snr = line.mid (22, 4).trimmed ().toInt ();
        r.message = line.mid (33, 22).trimmed ();
        rows.push_back (r);
      }
    return rows;
  }

private Q_SLOTS:
  void initTestCase ()
  {
    QVERIFY (dir_.isValid ());
    QVERIFY (QDir::setCurrent (dir_.path ()));
    QFile call3 {dir_.filePath ("CALL3.TXT")};       // il file dei nominativi: vuoto, niente ricerca profonda
    QVERIFY (call3.open (QFile::WriteOnly));
    call3.write ("K1ABC,FN42,EME,,\n");
    call3.close ();
    QByteArray const path = dir_.path ().toLocal8Bit ();
    set_wsjtx_dir_ (path.constData (), path.size ());
    set_runtime_params_ (Rate, Nfft, 56 * Rate);
    dd_.assign (std::size_t (4) * Pairs, 0.f);
    ss_.assign (std::size_t (4) * 322 * Nfft, 0.f);
    savg_.assign (std::size_t (4) * Nfft, 0.f);
    set_dd_ptr (dd_.data (), 4, Pairs);
    set_ss_ptr (ss_.data (), 4, 322, Nfft);
    set_savg_ptr (savg_.data (), 4, Nfft);
    for (int i = 0; i < 2; ++i)
      {
        sdd_[i].assign (dd_.size (), 0.f);
        sss_[i].assign (ss_.size (), 0.f);
        ssavg_[i].assign (savg_.size (), 0.f);
        set_snap_ptr (i + 1, sdd_[i].data (), sss_[i].data (), ssavg_[i].data (), Pairs, Nfft);
      }
    set_stop_m65 (0);
    set_stdout_channel (channel_.text.data (), channel_.header, int (channel_.text.size ()), 0);
    decoder_ = std::thread {[] {int xpol {0}, code {1}; run_m65_ (&xpol, &code);}};
  }

  void cleanupTestCase ()
  {
    set_stop_m65 (1);
    if (decoder_.joinable ()) decoder_.join ();
    QDir::setCurrent (QDir::rootPath ());
  }

  void receives_data ()
  {
    QTest::addColumn<iqchain::Case> ("c");
    // IC-7610: 1,92 MS/s centrati sul Main (28,125 MHz), 144 MHz col transverter 144/28; rumore basso, senza preamplificatore
    iqchain::Case ic7610;
    ic7610.rate = 1920000;
    ic7610.lo = 116e6;
    ic7610.outRf = ic7610.centerRf = 144.125e6;
    ic7610.noise = 1e-4;
    QTest::newRow ("ic7610") << ic7610;
    // SDRplay a 2 MS/s, centro dove lo mette NBMODES; rumore alto e riga dello zero forte
    iqchain::Case sdrplay;
    sdrplay.rate = 2000000;
    sdrplay.outRf = 144.125e6;
    sdrplay.noise = 2e-2;
    sdrplay.dc = 0.1;
    QTest::newRow ("sdrplay2M") << sdrplay;
    // ExtIO a 192 kS/s: centro non a kHz interi, una portante forte appena fuori dai 96 kHz
    iqchain::Case extio;
    extio.rate = 192000;
    extio.outRf = 144.1254e6;
    extio.noise = 3e-4;
    extio.carrierHz = 60000;
    extio.carrier = 0.03;
    QTest::newRow ("extio192k") << extio;
    // TCI a 384 kS/s: campioni float quasi a zero, un pacchetto perso ogni 150 e un secondo intero perso in rete
    iqchain::Case tci384;
    tci384.rate = 384000;
    tci384.outRf = 50.260e6;
    tci384.centerRf = 50.200e6;
    tci384.noise = 3e-6;
    tci384.sixteen = false;
    tci384.loseEvery = 150;
    tci384.netFrom = 20;
    tci384.netTo = 21;
    QTest::newRow ("tci384k") << tci384;
    // TCI a 96 kS/s, SDR fermo per due secondi (il server si ricollega)
    iqchain::Case tci96;
    tci96.rate = 96000;
    tci96.outRf = tci96.centerRf = 50.260e6;
    tci96.noise = 1e-6;
    tci96.sixteen = false;
    tci96.stopFrom = 10.0;
    tci96.stopTo = 12.0;
    QTest::newRow ("tci96k") << tci96;
    // voce 821, SDR sulla IF: la radio si sposta di 30 kHz a periodo iniziato
    iqchain::Case moved;
    moved.rate = 192000;
    moved.outRf = 144.125e6;
    moved.noise = 3e-4;
    moved.moveAt = 24;
    QTest::newRow ("movedIf") << moved;
  }

  void receives ()
  {
    QFETCH (iqchain::Case, c);
    double const outRf = nbm::LinradStream::roundCenter (c.outRf);

    // frequenza del tono di sincronismo: sintonia + 1270,5 Hz (JT65 e Q65 di MAP65)
    struct {char const * text; bool jt; double rf, snr;} const sent[] {
      {"CQ K1ABC FN42", true, outRf - 21400.0 + 1270.5, -15},
      {"W1AW W9XYZ EN37", true, outRf + 30150.0 + 1270.5, -15},
      {"CQ G4ABC IO91", false, outRf + 11000.0 + 1270.5, -18},
      {"CQ F5XYZ JN18", false, outRf - 35280.0 + 1270.5, -18}};

    static int minute {0};
    ++minute;
    iqchain::FakeReceiver receiver {c};
    for (auto const& s : sent)
      receiver.add (s.jt ? iqchain::jt65 (s.text, 2, s.rf - c.lo, s.snr) : iqchain::q65 (s.text, 60, 1, s.rf - c.lo, s.snr));
    // voce 821: sentita prima che la radio si spostasse, col centro 30 kHz piu' giu': col centro di adesso la frequenza sarebbe falsa
    char const * const gone = "CQ DL9OLD JO40";
    if (c.moveAt > 0)
      {
        auto old = iqchain::q65 (gone, 60, 1, outRf - 9000.0 + 1270.5 - c.lo, -6);
        old.tones.resize (std::size_t ((c.moveAt - old.start) / old.symbol));
        receiver.add (old);
      }
    iqchain::Chain chain {receiver, c, minute};
    QVERIFY (chain.open ());

    channel_.clear ();
    auto const before = readLog ().size ();          // MAP65 tiene aperto map65_rx.log e aggiunge in fondo
    int k {0}, ihsym {0}, nkhz {0}, nzap {0}, nb {0}, nbslider {40}, ndiskdat {0}, nsam {-1}, passes {0};
    int nxpol {0}, idphi {0}, iqadjust {0}, iqapply {0};
    float gainx {1}, gainy {1}, phasex {0}, phasey {0}, rejectx {0}, rejecty {0}, px {0}, py {0}, slimit {0};
    static float spectrum[Nfft];
    static uchar lstrong[1024];
    LinradSequence sequence;
    LinradCentre centre;
    Map65HalfSymbolScheduler scheduler;
    std::atomic_bool busy {false};
    advance_live_input_generation ();
    // come il ricevitore di rete di MAP65, SoundInThread::inputUDP(), e MainWindow::dataSink()
    chain.onPacket = [&] (LinradPacket& b, int iz, qint64 ms)
    {
      int const lost = sequence.missing (b.iblk);
      if (lost < 0) return;
      LinradPacket silence {};
      silence.nrx = b.nrx;
      for (int n = LinradSequence::fill (lost, ms, iz, Rate, k); n > 0 && k + iz <= 60 * Rate; --n)
        recvpkt_ (&nsam, &silence.iblk, &silence.nrx, &k, silence.d8, silence.d8, silence.d8);
      if (k + iz <= 60 * Rate)
        {
          if (ms < c.moveAt * 1000) b.cfreq -= 0.030;
          std::fill (dd_.begin () + 4 * centre.silenceFrom (b.cfreq, k), dd_.begin () + 4 * k, 0.f);
          recvpkt_ (&nsam, &b.iblk, &b.nrx, &k, b.d8, b.d8, b.d8);
          set_fcenter (b.cfreq);
        }
      int at = k - 512;
      if (!scheduler.claim_next (int ((at - 2048) / (2048.0 * Rate / 11025.0)), busy)) return;
      symspec_ (&at, &nxpol, &ndiskdat, &nb, &nbslider, &idphi, &iqadjust, &iqapply, &gainx, &gainy, &phasex, &phasey,
                &rejectx, &rejecty, &px, &py, spectrum, &nkhz, &ihsym, &nzap, &slimit, lstrong);
      busy = false;
      for (int const pass : {1, 2})
        {
          int const row = pass == 1 ? 280 : 302;
          if (passes != pass - 1 || ihsym < row) continue;
          passes = pass;
          set_decoder_ready (0);
          snapshot_buffers (pass, at, row);
          prepare (row, minute);
          publish_decode_request ();
        }
    };
    QElapsedTimer clock;
    clock.start ();
    QVERIFY (chain.run ());
    QCOMPARE (passes, 2);
    auto const madeMs = clock.restart ();
    QVERIFY2 (waitFor ("<DecodeFinished>", 100000), "il decoder di MAP65 non ha finito");
    auto rows = readLog ();
    rows.erase (rows.begin (), rows.begin () + std::ptrdiff_t (before));
    qInfo ("%s: catena %lld ms, decoder %lld ms, livello %.1f dB, guadagno %.0f, %d righe", QTest::currentDataTag (), madeMs,
           clock.elapsed (), double (px), chain.gain (), int (rows.size ()));
    for (auto const& r : rows)
      qInfo ("  %.3f MHz DF %d dt %.1f snr %d '%s'", r.mhz, r.df, r.dt, r.snr, qPrintable (r.message));

    // rumore sempre allo stesso livello, qualunque sia il ricevitore
    QVERIFY2 (std::abs (double (px) - 33) < 2.5, qPrintable (QString::number (double (px))));
    for (auto const& r : rows) QVERIFY2 (r.message != QLatin1String (gone), qPrintable (QString::number (r.mhz, 'f', 3)));
    for (auto const& s : sent)
      {
        bool found {false};
        for (auto const& r : rows)
          {
            if (r.message != QLatin1String (s.text)) continue;
            found = true;
            double const seen = r.mhz * 1e6 + r.df + 1270.5;
            QVERIFY2 (std::abs (seen - s.rf) < 15.0, qPrintable (QString::number (seen - s.rf)));
            QVERIFY2 (std::abs (r.dt - 2.5) < 0.35, qPrintable (QString::number (r.dt)));
          }
        QVERIFY2 (found, s.text);
      }
  }
};

QTEST_GUILESS_MAIN (TestNbmIqMap65)

#include "test_nbm_iq_map65.moc"
