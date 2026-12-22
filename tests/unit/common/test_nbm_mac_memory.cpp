// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (20/12, voce 551, IK0LYL: «quando il Mac usa più memoria NBMODES cade»): memoria sul Mac
// (widgets/NbmMacMemory.hpp) e chiavi del bundle (Darwin/Info.plist.in)
#include <QtTest>
#include <QFile>

#include <cstring>
#include <memory>

#include "widgets/NbmMacMemory.hpp"
#include "widgets/NbmResources.hpp"

using namespace nbm::macmem;

class TestNbmMacMemory : public QObject
{
  Q_OBJECT

private slots:
  void steps ()
  {
    // critico: un gradino per volta fino a 3
    QCOMPARE (stepForPressure (kCritical, 0, 0), 1);
    QCOMPARE (stepForPressure (kCritical, 1, 0), 2);
    QCOMPARE (stepForPressure (kCritical, 2, 0), 3);
    QCOMPARE (stepForPressure (kCritical, 3, 0), 3);
    // avviso: solo il primo gradino (la decodifica resta com'e'); dopo un picco critico ci si torna, uno ogni 60 s
    QCOMPARE (stepForPressure (kWarning, 0, 0), 1);
    QCOMPARE (stepForPressure (kWarning, 1, 600000), 1);
    QCOMPARE (stepForPressure (kWarning, 3, 60000), 3);
    QCOMPARE (stepForPressure (kWarning, 3, 60001), 2);
    QCOMPARE (stepForPressure (kWarning, 2, 60001), 1);
    // normale: un gradino in meno dopo 60 s
    QCOMPARE (stepForPressure (kNormal, 2, 60000), 2);
    QCOMPARE (stepForPressure (kNormal, 2, 60001), 1);
    QCOMPARE (stepForPressure (kNormal, 0, 600000), 0);
    // lettura non riuscita: niente cambia
    QCOMPARE (stepForPressure (kUnknown, 2, 600000), 2);
  }

  // seconda revisione: che cosa si dice all'operatore. Con la cascata alla CPU (di serie sul Mac) il gradino 1 non cambia
  // niente: dopo un picco l'ultimo messaggio e' «tutto come prima» e non «cascata disegnata dalla CPU»
  void stepsToSay ()
  {
    QCOMPARE (stepToSay (0, false), 0);
    QCOMPARE (stepToSay (1, false), 0);
    QCOMPARE (stepToSay (2, false), 2);
    QCOMPARE (stepToSay (3, false), 3);
    for (int step = 0; step <= 3; ++step) QCOMPARE (stepToSay (step, true), step);   // cascata su GPU: ogni gradino
  }

  void realReadings ()
  {
#ifndef Q_OS_MACOS
    QCOMPARE (pressureLevel (), int (kUnknown));
    QVERIFY (footprintMB () < 0.);
#else
    int const level = pressureLevel ();
    QVERIFY2 (level == kNormal || level == kWarning || level == kCritical, qPrintable (QString::number (level)));
    double const before = footprintMB ();
    QVERIFY (before > 0.);
    QVERIFY (nbm::ownCommitMB () > 0.);   // la guardia della cascata su GPU ora riceve un valore
    std::size_t const bytes = std::size_t (128) << 20;
    std::unique_ptr<char[]> block {new char[bytes]};
    // dati non comprimibili a zero: ogni pagina scritta con un valore diverso
    for (std::size_t i = 0; i < bytes; ++i) block[i] = char ((i * 2654435761u) >> 13);
    double const after = footprintMB ();
    QVERIFY2 (after - before > 90., qPrintable (QStringLiteral ("%1 -> %2").arg (before).arg (after)));
    QVERIFY (block[bytes / 2] == char (((bytes / 2) * 2654435761u) >> 13));
#endif
  }

  void bundleKeys ()
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/Darwin/Info.plist.in")};
    QVERIFY (f.open (QIODevice::ReadOnly));
    auto const text = QString::fromUtf8 (f.readAll ()).simplified ();
    QVERIFY (text.contains (QStringLiteral ("<key>LSAppNapIsDisabled</key> <true/>")));                       // voce 543
    QVERIFY (text.contains (QStringLiteral ("<key>NSSupportsAutomaticGraphicsSwitching</key> <true/>")));   // voce 551
  }
};

QTEST_GUILESS_MAIN (TestNbmMacMemory)

#include "test_nbm_mac_memory.moc"
