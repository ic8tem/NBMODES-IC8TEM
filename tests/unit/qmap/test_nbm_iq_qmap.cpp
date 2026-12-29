// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 565): dal ricevitore SDR al decoder vero di QMAP, senza radio. Un ricevitore I/Q finto
// (alla frequenza di campionamento di IC-7610, SDRplay, ExtIO e TCI) manda segnali Q65 dentro il rumore; NBMODES li porta a
// 96 kHz e li spedisce in rete nel formato di Linrad; QMAP li riceve, li decodifica e deve dare il messaggio giusto alla
// frequenza giusta, transverter compreso.
#include "tests/unit/common/NbmIqChain.hpp"
#include "Network/LinradCentre.hpp"
#include "map65/half_symbol_scheduler.h"
#include "qmap/commons.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QTemporaryDir>
#include <QtTest>

extern "C"
{
  void ftninit_ ();
  void symspec_ (int * k, int * ndiskdat, int * nb, int * nbslider, int * nfsample, float * px, float s[], int * nkhz,
                 int * ihsym, int * nzap, float * slimit, uchar lstrong[]);
  void recvpkt_ (int * nsam, quint16 * iblk, qint8 * nrx, int * k, double s1[], double s2[], int * ndb);
  void q65c_ ();
}

namespace
{
  struct Row
  {
    double frx, fsked, dt;
    int snr;
    QString mode, message;
  };

  // quello che fa la finestra di QMAP: MainWindow::decode()
  std::vector<Row> decodeMinute (int ihsym)
  {
    decodes_.ndecodes = 0;
    decodes_.ncand = 0;
    int const ifc = int (1000.0 * (datcom_.fcenter - int (datcom_.fcenter)) + 0.5);
    int const span = 90;
    datcom_.nutc = 1200;
    datcom_.nagain = 0;
    datcom_.ndepth = 1;
    datcom_.ndiskdat = 0;
    datcom_.nfa = ifc - span / 2;
    datcom_.nfb = datcom_.nfa + span;
    datcom_.nfcal = 0;
    datcom_.nfshift = datcom_.nfa + span / 2 - ifc;
    datcom_.ntol = 100;
    datcom_.mousedf = 0;
    datcom_.mousefqso = ifc;
    datcom_.fselected = float (ifc);
    datcom_.nfsample = qmap_runtime::activeRateHz ();
    datcom_.nBaseSubmode = 3;                       // Q65-60C e Q65-30B, come alla prima apertura di QMAP
    datcom_.max_drift = 0;
    datcom_.offset = 1500;
    datcom_.nhsym = ihsym;
    datcom_.ntx30a = datcom_.ntx30b = datcom_.ntx60 = 0;
    datcom_.ndop00 = datcom_.ndop58 = 0;
    datcom_.nsave = 0;
    datcom_.junk1 = 1234;
    datcom_.junk2 = 5678;
    datcom_.bAlso30 = true;
    std::memcpy (datcom_.mycall, "IC8TEM      ", 12);
    std::memcpy (datcom_.mygrid, "JN70  ", 6);
    std::memset (datcom_.hiscall, ' ', 12);
    std::memset (datcom_.hisgrid, ' ', 6);
    std::memcpy (datcom_.datetime, "261222_1200         ", 20);
    std::memcpy (&datcom2_, &datcom_, sizeof datcom_);
    q65c_ ();
    std::vector<Row> rows;
    for (int i = 0; i < decodes_.ndecodes; ++i)
      {
        QString const line = QString::fromLatin1 (decodes_.result[i]);
        QStringList const p = line.split (' ', Qt::SkipEmptyParts);   // HHMMSS frx fsked DT dB 60C messaggio
        if (p.size () < 7) continue;
        rows.push_back ({p[1].toDouble (), p[2].toDouble (), p[3].toDouble (), p[4].toInt (), p[5],
                         QStringList (p.mid (6)).join (' ')});
      }
    return rows;
  }
}

class TestNbmIqQmap : public QObject
{
  Q_OBJECT

private:
  QTemporaryDir dir_;

private Q_SLOTS:
  void initTestCase ()
  {
    QVERIFY (dir_.isValid ());
    QVERIFY (QDir::setCurrent (dir_.path ()));      // QMAP scrive all_qmap.txt e timer.out nella cartella corrente
    ftninit_ ();
    qmap_runtime::setActive (96000, 32768);
  }

  void cleanupTestCase () {QDir::setCurrent (QDir::rootPath ());}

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
    // SDRplay a 2 MS/s, diretto sui 1296 MHz, centro dove lo mette NBMODES; rumore alto e riga dello zero forte
    iqchain::Case sdrplay;
    sdrplay.rate = 2000000;
    sdrplay.outRf = 1296.125e6;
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
    // TCI a 96 kS/s, SDR fermo per i primi 27 s (propria trasmissione): deve uscire il Q65-30 della seconda meta'
    iqchain::Case tci96;
    tci96.rate = 96000;
    tci96.outRf = tci96.centerRf = 50.260e6;
    tci96.noise = 1e-6;
    tci96.sixteen = false;
    tci96.stopFrom = 1.0;
    tci96.stopTo = 27.0;
    QTest::newRow ("tci96k") << tci96;
    // voce 821, SDR sulla IF: la radio si sposta di 30 kHz a periodo iniziato
    iqchain::Case moved;
    moved.rate = 192000;
    moved.outRf = 144.125e6;
    moved.noise = 3e-4;
    moved.moveAt = 30.5;
    QTest::newRow ("movedIf") << moved;
  }

  void receives ()
  {
    QFETCH (iqchain::Case, c);
    double const outRf = nbm::LinradStream::roundCenter (c.outRf);

    // tre stazioni: Q65-60C sotto il centro, Q65-60C vicino al bordo alto, Q65-30B nella seconda meta' del minuto
    struct {char const * text; int period, submode; double rf, snr, delay; char const * mode;} const sent[] {
      {"CQ K1ABC FN42", 60, 2, outRf - 21400.0 + 1500.0, -20, 2.5, "60C"},
      {"W1AW W9XYZ -15", 60, 2, outRf + 38200.0 + 1500.0, -20, 2.5, "60C"},
      {"CQ G4ABC IO91", 30, 1, outRf + 11000.0 + 1500.0, -15, 32.5, "30B"}};

    iqchain::FakeReceiver receiver {c};
    for (auto const& s : sent) receiver.add (iqchain::q65 (s.text, s.period, s.submode, s.rf - c.lo, s.snr, s.delay));

    // voce 821: sentita nei primi 30 s, quando il centro era 30 kHz piu' giu': col centro di adesso la frequenza sarebbe falsa
    char const * const gone = "CQ DL9OLD JO40";
    if (c.moveAt > 0) receiver.add (iqchain::q65 (gone, 30, 1, outRf - 9000.0 + 1500.0 - c.lo, -12, 2.5));
    LinradCentre centre;

    iqchain::Chain chain {receiver, c, 1};
    QVERIFY (chain.open ());

    int k {0}, ihsym {0}, nkhz {0}, nzap {0}, nb {0}, nbslider {40}, ndiskdat {0}, nsam {-1}, gain {0};
    int nfsample = qmap_runtime::activeRateHz ();
    float px {0}, slimit {0};
    static float spectrum[qmap_runtime::MAX_NFFT];
    static uchar lstrong[1024];
    LinradSequence sequence;
    Map65HalfSymbolScheduler scheduler;
    std::atomic_bool busy {false};
    // come il ricevitore di rete di QMAP, SoundInThread::inputUDP(), e MainWindow::dataSink()
    chain.onPacket = [&] (LinradPacket& b, int iz, qint64 ms)
    {
      int const lost = sequence.missing (b.iblk);
      if (lost < 0) return;
      qmap_set_npairs_active (iz);
      LinradPacket silence {};
      silence.nrx = b.nrx;
      for (int n = LinradSequence::fill (lost, ms, iz, nfsample, k); n > 0 && k + iz <= qmap_runtime::activeNsmax (); --n)
        recvpkt_ (&nsam, &silence.iblk, &silence.nrx, &k, silence.d8, silence.d8, &gain);
      if (k + iz <= qmap_runtime::activeNsmax ())
        {
          if (ms < c.moveAt * 1000) b.cfreq -= 0.030;
          std::fill (datcom_.d4 + 2 * centre.silenceFrom (b.cfreq, k), datcom_.d4 + 2 * k, 0.f);
          recvpkt_ (&nsam, &b.iblk, &b.nrx, &k, b.d8, b.d8, &gain);
          datcom_.fcenter = b.cfreq;
        }
      if (!scheduler.claim_next ((k - 2048) / (nfsample * 3 / 20), busy)) return;
      symspec_ (&k, &ndiskdat, &nb, &nbslider, &nfsample, &px, spectrum, &nkhz, &ihsym, &nzap, &slimit, lstrong);
      busy = false;
    };
    QElapsedTimer clock;
    clock.start ();
    QVERIFY (chain.run ());
    QVERIFY2 (ihsym >= 390, qPrintable (QString::number (ihsym)));   // sotto, QMAP non fa partire l'ultima decodifica
    auto const madeMs = clock.restart ();
    auto const rows = decodeMinute (390);
    qInfo ("%s: catena %lld ms, decoder %lld ms, livello %.1f dB, guadagno %.0f, %d righe", QTest::currentDataTag (), madeMs,
           clock.elapsed (), double (px), chain.gain (), int (rows.size ()));
    for (auto const& r : rows)
      qInfo ("  frx %.3f fsked %.1f dt %.2f snr %d %s '%s'", r.frx, r.fsked, r.dt, r.snr, qPrintable (r.mode),
             qPrintable (r.message));

    // rumore sempre allo stesso livello, qualunque sia il ricevitore
    QVERIFY2 (std::abs (double (px) - 36) < 2.5, qPrintable (QString::number (double (px))));
    int const mhz = int (outRf / 1e6);
    for (auto const& s : sent)
      {
        if (s.period == 60 && (c.moveAt > 0 || c.stopTo - c.stopFrom > 5)) continue;          // meta' del minuto non c'e'
        bool found {false};
        for (auto const& r : rows)
          {
            if (r.message != QLatin1String (s.text)) continue;
            found = true;
            // frx e' il tono di sincronismo in kHz dentro il MHz; fsked la frequenza da impostare (audio 1500 Hz)
            QVERIFY2 (std::abs (r.frx - (s.rf - mhz * 1e6) / 1000.0) < 0.010, qPrintable (QString::number (r.frx)));
            QVERIFY2 (std::abs (r.fsked - (s.rf - 1500.0 - mhz * 1e6) / 1000.0) < 0.11, qPrintable (QString::number (r.fsked)));
            QVERIFY2 (std::abs (r.dt - 2.5) < 0.25, qPrintable (QString::number (r.dt)));
            QCOMPARE (r.mode, QString (s.mode));
          }
        QVERIFY2 (found, s.text);
      }
    for (auto const& r : rows) QVERIFY2 (r.message != QLatin1String (gone), qPrintable (QString::number (r.frx)));
    QVERIFY (rows.size () <= 3);                                             // niente decodifiche inventate
  }
};

QTEST_GUILESS_MAIN (TestNbmIqQmap)

#include "test_nbm_iq_qmap.moc"
