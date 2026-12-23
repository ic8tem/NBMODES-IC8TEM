// IC8TEM-Claude (16/12, voce 455, IC8TEM: «il programma va in trasmissione su sub-banda cw e non in su vfo giusto della
// ricezione», IZ1DNQ log 19:01:30): controllo della dial TX prima del PTT (widgets/NbmTxWindow.hpp)
#include <QtTest/QtTest>

#include <QFile>

#include "OperatingFrequency.hpp"
#include "widgets/NbmTxWindow.hpp"

class TestNbmTxWindow : public QObject
{
  Q_OBJECT

private:
  static nbm::txwin::Input in (qint64 rx, qint64 tx, qint64 shift = 0)
  {
    nbm::txwin::Input i;
    i.rxDialHz = rx;
    i.txDialHz = tx;
    i.expectedShiftHz = shift;
    return i;
  }

  // il caso di IZ1DNQ: RX 14,074, TX in cache 14,020 (VFO B letto), audio TX 1971 Hz (spostamento 0)
  Q_SLOT void iz1dnqCwSubbandRefused ()
  {
    auto const v = nbm::txwin::check (in (14074000, 14020000, 0));
    QVERIFY (!v.ok);
    QCOMPARE (v.deltaHz, qint64 (-54000));
    QCOMPARE (v.limitHz, qint64 (3000));
  }

  // 19:12 UTC: ascolto sui 30 m (10,136) e TX ancora su 14,020
  Q_SLOT void otherBandRefused ()
  {
    QVERIFY (!nbm::txwin::check (in (10136000, 14020000, 0)).ok);
  }

  // Fake It normale: audio TX sotto 500 Hz -> dial TX 1,5 kHz sotto; audio 1971 Hz -> stessa dial
  Q_SLOT void normalFakeItShiftsAccepted_data ()
  {
    QTest::addColumn<qint64> ("tx");
    QTest::addColumn<qint64> ("shift");
    QTest::newRow ("audio 300 Hz") << qint64 (14072500) << qint64 (-1500);
    QTest::newRow ("audio 901 Hz") << qint64 (14073000) << qint64 (-1000);
    QTest::newRow ("audio 1971 Hz") << qint64 (14074000) << qint64 (0);
    QTest::newRow ("audio 2600 Hz") << qint64 (14075000) << qint64 (1000);
    QTest::newRow ("al limite di 3 kHz") << qint64 (14077000) << qint64 (0);
    QTest::newRow ("audio 4900 Hz") << qint64 (14077000) << qint64 (3000);   // (4900/500)*500 - 1500
  }
  Q_SLOT void normalFakeItShiftsAccepted ()
  {
    QFETCH (qint64, tx);
    QFETCH (qint64, shift);
    QVERIFY (nbm::txwin::check (in (14074000, tx, shift)).ok);
  }

  // l'audio TX a 5000 Hz chiede 3,5 kHz: la finestra segue lo spostamento che il programma stesso vuole
  Q_SLOT void windowFollowsProgramShift ()
  {
    QVERIFY (nbm::txwin::check (in (14074000, 14077500, 3500)).ok);
    QVERIFY (nbm::txwin::check (in (14074000, 14080000, 3500)).ok);    // 2,5 kHz oltre lo spostamento
    auto const v = nbm::txwin::check (in (14074000, 14081000, 3500));  // 7 kHz: oltre tutte e due le finestre
    QVERIFY (!v.ok);
    QCOMPARE (v.limitHz, qint64 (3000));
    QVERIFY (!nbm::txwin::check (in (14074000, 14070999, 0)).ok);   // 3001 Hz sotto
  }

  // revisione 16/12: una TX vecchia dal lato opposto allo spostamento non passa (prima la finestra era simmetrica)
  Q_SLOT void oppositeSideRefused ()
  {
    QVERIFY (!nbm::txwin::check (in (14074000, 14074000 - 3500, 3500)).ok);
    QVERIFY (nbm::txwin::check (in (14074000, 14074000, 3500)).ok);   // XIT non ancora mandato: TX sulla RX
  }

  // simplex (TX 0) o frequenze non note: niente da controllare
  Q_SLOT void simplexAndUnknownPass ()
  {
    QVERIFY (nbm::txwin::check (in (14074000, 0)).ok);
    QVERIFY (nbm::txwin::check (in (0, 14020000)).ok);
  }

  // TX lontana voluta: «CQ su altra frequenza» (50,313 -> 50,260) e coppia crossband
  Q_SLOT void farTxAllowedWhenWanted ()
  {
    auto i = in (50313000, 50260000);
    QVERIFY (!nbm::txwin::check (i).ok);
    i.farAllowed = true;
    QVERIFY (nbm::txwin::check (i).ok);
  }

  // Doppler (EME a 10 GHz): la differenza fra le correzioni TX e RX sposta il centro della finestra, non la allarga
  Q_SLOT void dopplerShiftsWindow ()
  {
    auto i = in (10368100000LL, 10368100000LL + 20000);
    QVERIFY (!nbm::txwin::check (i).ok);
    i.extraHz = 18000;
    QVERIFY (nbm::txwin::check (i).ok);
    i.txDialHz = 10368100000LL - 16000;   // stessa distanza dal lato opposto: fuori
    QVERIFY (!nbm::txwin::check (i).ok);
  }

  // voce 675: Echo a Monitor spento. Il Doppler voluto torna a 0, la radio resta dove l'ha messa l'ultima correzione
  Q_SLOT void echoWithMonitorOff_data ()
  {
    QTest::addColumn<bool> ("deferredTx");   // radio che mette il VFO TX solo al PTT
    QTest::newRow ("TX confermata") << false;
    QTest::newRow ("TX rimandata al PTT") << true;
  }
  Q_SLOT void echoWithMonitorOff ()
  {
    using Path = RigFrequency::Path;
    QFETCH (bool, deferredTx);
    qint64 const nominal = 1296065000;
    qint64 const doppler = 2400;
    qint64 const shift = 8000;   // Tx Shift della finestra Astro
    OperatingFrequency f;
    f.setConnectionGeneration (1);
    qint64 rxDial = 0, txDial = 0;
    RigFrequency::Request last;
    auto const rig = [&] (RigFrequency::Request const& r) {
        (r.path == Path::Rx ? rxDial : txDial) = qint64 (r.target);
        last = r;
        return true;
      };
    auto const answer = [&] (RigFrequency::Outcome o) {
        f.handleResult ({last, o, RigFrequency::Basis::Readback, last.target});
      };
    f.setDesiredCorrection (doppler, -doppler + shift);   // Monitor acceso
    QVERIFY (f.requestNominal (nominal, rig));
    answer (RigFrequency::Outcome::Established);
    QVERIFY (!f.sentCorrection (Path::Tx));   // non ancora mandata
    QVERIFY (f.requestTxPlan ({Radio::Frequency (nominal), 0}, rig));
    answer (deferredTx ? RigFrequency::Outcome::Deferred : RigFrequency::Outcome::Established);
    QCOMPARE (rxDial, nominal + doppler);
    QCOMPARE (txDial, nominal - doppler + shift);

    f.setDesiredCorrection (0, 0);            // Monitor spento: alla radio non parte niente
    auto i = in (rxDial, txDial);
    QVERIFY (!nbm::txwin::check (i).ok);      // le volute: TX rifiutata, com'era
    auto const rx = nbm::txwin::dialCorrection (false, 0, f.sentCorrection (Path::Rx));
    auto const tx = nbm::txwin::dialCorrection (false, 0, f.sentCorrection (Path::Tx));
    i.extraHz = tx - rx;
    QVERIFY (nbm::txwin::check (i).ok);
    QCOMPARE (nominal + tx, txDial);          // se si rimanda, si rimanda con lo spostamento
    i.txDialHz = nominal - 54000;             // una TX vecchia resta fuori
    QVERIFY (!nbm::txwin::check (i).ok);

    // frequenza cambiata senza mandarla alla radio: quella correzione non e' della frequenza nuova
    QVERIFY (f.requestNominal (432065000, rig, false));
    QVERIFY (!f.sentCorrection (Path::Rx) && !f.sentCorrection (Path::Tx));
    QCOMPARE (nbm::txwin::dialCorrection (false, 0, f.sentCorrection (Path::Tx)), qint64 (0));
    QCOMPARE (nbm::txwin::dialCorrection (true, 700, qint64 (300)), qint64 (700));   // Monitor acceso: quella voluta
  }

  // il controllo prima del PTT usa davvero queste
  Q_SLOT void txWindowAsksTheRadioCorrection ()
  {
    QFile file {QStringLiteral (NBM_SOURCE_DIR "/widgets/mainwindow.cpp")};
    QVERIFY (file.open (QIODevice::ReadOnly));
    auto const main = QString::fromUtf8 (file.readAll ()).simplified ();
    int const at = main.indexOf ("bool MainWindow::nbmTxWindowOk (qint64 period)");
    QVERIFY (at > 0);
    auto const body = main.mid (at, main.indexOf ("void MainWindow::setFreq4", at) - at);
    QVERIFY (body.contains ("in.extraHz = dopplerTx - dopplerRx;"));
    QCOMPARE (body.count ("m_nbmDopplerTx"), 1);   // solo dentro dialCorrection
    QCOMPARE (body.count ("m_nbmDopplerRx"), 1);
  }
};

QTEST_GUILESS_MAIN (TestNbmTxWindow)
#include "test_nbm_tx_window.moc"
