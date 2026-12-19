// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 428, IZ0JNY): finestra «Stazione» (rotore e wattmetro): conti, riquadri, segnali, e
// nessun timer a finestra chiusa.
#include <QtTest>
#include <QLabel>
#include <QPushButton>
#include <QSignalSpy>
#include <QTimer>

#include "widgets/NbmStationLogic.hpp"
#include "widgets/NbmStationWindow.hpp"

using namespace nbm;

class TestNbmStationWindow final : public QObject
{
  Q_OBJECT

  static QTimer * timerOf (StationWindow& w)
  {
    auto const timers = w.findChildren<QTimer *> ();
    return timers.size () == 1 ? timers.first () : nullptr;
  }

private Q_SLOTS:
  void longPath ()
  {
    QCOMPARE (stationwin::longPath (0), 180);
    QCOMPARE (stationwin::longPath (52), 232);
    QCOMPARE (stationwin::longPath (200), 20);
    QCOMPARE (stationwin::longPath (359), 179);
    QCOMPARE (stationwin::longPath (-1), -1);
  }

  void scales ()
  {
    QCOMPARE (stationwin::fullScaleW (0), 10u);
    QCOMPARE (stationwin::fullScaleW (62), 100u);
    QCOMPARE (stationwin::fullScaleW (100), 100u);
    QCOMPARE (stationwin::fullScaleW (550), 1000u);
    QCOMPARE (stationwin::fullScaleW (9000), 5000u);
    QCOMPARE (stationwin::powerPercent (62, 100), 62);
    QCOMPARE (stationwin::powerPercent (200, 100), 100);
    QCOMPARE (stationwin::powerPercent (5, 0), 0);
    QCOMPARE (stationwin::swrPercent (0), 0);
    QCOMPARE (stationwin::swrPercent (100), 0);
    QCOMPARE (stationwin::swrPercent (200), 50);
    QCOMPARE (stationwin::swrPercent (300), 100);
    QCOMPARE (stationwin::swrPercent (900), 100);
  }

  void levelsMatchStatusBar ()
  {
    // stesse soglie dell'etichetta SWR della barra di stato: giallo sopra 1,5, rosso sopra 2,0
    QCOMPARE (stationwin::swrLevel (150), stationwin::Level::Ok);
    QCOMPARE (stationwin::swrLevel (151), stationwin::Level::Warn);
    QCOMPARE (stationwin::swrLevel (200), stationwin::Level::Warn);
    QCOMPARE (stationwin::swrLevel (201), stationwin::Level::Bad);
  }

  void texts ()
  {
    QCOMPARE (stationwin::swrText (0), QString {"—"});
    QCOMPARE (stationwin::swrText (130), QString {"1.30"});
    QCOMPARE (stationwin::swrText (1200), QString {"12.0"});
    QCOMPARE (stationwin::wattText (0), QString {"—"});
    QCOMPARE (stationwin::wattText (62400), QString {"62 W"});
  }

  // fase 1: il riquadro del rotore c'e' solo col rotore acceso
  void rotorBoxOnlyWhenOn ()
  {
    StationWindow w;
    w.setRotor (false, {});
    QVERIFY (!w.rotorShown ());
    QVERIFY (!w.findChild<QLabel *> ("nbmStationRotorOff")->isHidden ());
    w.setRotor (true, "rotctld 127.0.0.1:4533");
    QVERIFY (w.rotorShown ());
    QVERIFY (w.findChild<QLabel *> ("nbmStationRotorOff")->isHidden ());
  }

  void dxButtons ()
  {
    StationWindow w;
    w.setRotor (true, {});
    QSignalSpy turn {&w, &StationWindow::turnRequested};
    auto * toDx = w.findChild<QPushButton *> ("nbmStationToDx");
    auto * lp = w.findChild<QPushButton *> ("nbmStationLongPath");
    w.setDx ({}, 52);   // nessun DX: pulsanti spenti, niente rotazione
    QVERIFY (!toDx->isEnabled ());
    QCOMPARE (w.dxAzimuth (), -1);
    w.setDx ("IK7FPV", -1);   // DX senza locatore
    QVERIFY (!toDx->isEnabled ());
    w.setDx ("IK7FPV", 52);
    QVERIFY (toDx->isEnabled ());
    QVERIFY (toDx->text ().contains ("52"));
    QVERIFY (lp->text ().contains ("232"));
    toDx->click ();
    lp->click ();
    QCOMPARE (turn.count (), 2);
    QCOMPARE (turn.at (0).at (0).toInt (), 52);
    QCOMPARE (turn.at (1).at (0).toInt (), 232);
    QSignalSpy stop {&w, &StationWindow::stopRequested};
    w.findChild<QPushButton *> ("nbmStationRotorStop")->click ();
    QCOMPARE (stop.count (), 1);
  }

  void metersOnlyInTx ()
  {
    StationWindow w;
    auto * power = w.findChild<QLabel *> ("nbmStationPower");
    auto * swr = w.findChild<QLabel *> ("nbmStationSwr");
    w.setMeters (true, true, 62000, 130, 300);
    QCOMPARE (power->text (), QString {"62 W"});
    QCOMPARE (swr->text (), QString {"1.30"});
    w.setMeters (true, false, 62000, 130, 300);   // in RX nessun valore
    QCOMPARE (power->text (), QString {"—"});
    QCOMPARE (swr->text (), QString {"—"});
    w.setMeters (false, true, 62000, 130, 300);   // letture spente nelle Impostazioni
    QCOMPARE (power->text (), QString {"—"});
    QVERIFY (w.findChild<QLabel *> ("nbmStationMeterHint")->text ().contains ("PWR"));
  }

  // niente CPU a finestra chiusa: il timer gira solo mentre la finestra si vede
  void timerOnlyWhileShown ()
  {
    StationWindow w;
    auto * t = timerOf (w);
    QVERIFY (t);
    QVERIFY (!t->isActive ());
    QSignalSpy refresh {&w, &StationWindow::refresh};
    w.show ();
    QVERIFY (t->isActive ());
    QCOMPARE (refresh.count (), 1);   // subito all'apertura
    QSignalSpy hidden {&w, &StationWindow::hidden};
    w.close ();
    QVERIFY (!t->isActive ());
    QCOMPARE (hidden.count (), 1);
  }
};

QTEST_MAIN (TestNbmStationWindow)
#include "test_nbm_station_window.moc"
