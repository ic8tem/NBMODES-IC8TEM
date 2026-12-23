// IC8TEM-Claude (23/12, voce 742): domanda sul decoder FT8 leggero o pieno, sui PC con 2 core e 4 GB (NbmFt8Light.hpp)
#include <QtTest>
#include <QPointer>
#include "widgets/NbmFt8Light.hpp"
#include "widgets/NbmCores.hpp"

using namespace nbm::ft8light;

class TestNbmFt8Light : public QObject
{
  Q_OBJECT
private slots:
  void slowPcRule ()
  {
    QVERIFY (slowPc (2, 3900));
    QVERIFY (slowPc (1, 3200));     // 4 GB con la scheda video integrata
    QVERIFY (slowPc (2, 2048));
    QVERIFY (!slowPc (4, 3900));
    QVERIFY (!slowPc (2, 5900));    // PC da 6 GB
    QVERIFY (!slowPc (2, 8100));
    QVERIFY (!slowPc (0, 3900));    // dati non noti
    QVERIFY (!slowPc (2, 0));
  }

  void startState ()
  {
    Start s;
    s.firstRunNow = true; s.cores = 2; s.ramMB = 3900;
    QCOMPARE (stateAtStart ({}, s), pending ());
    QCOMPARE (stateAtStart (done (), s), done ());          // una volta sola
    s.hadDecoderSettings = true;                            // aggiornamento da una versione molto vecchia
    QCOMPARE (stateAtStart ({}, s), done ());
    s.hadDecoderSettings = false; s.firstRunNow = false;    // aggiornamento
    QCOMPARE (stateAtStart ({}, s), done ());
    QCOMPARE (stateAtStart (pending (), s), pending ());    // chiuso prima della domanda: la fa all'avvio dopo
    s.firstRunNow = true; s.cores = 4;
    QCOMPARE (stateAtStart ({}, s), done ());               // PC normale
    s.cores = 2; s.testModeWithoutGui = true;
    QCOMPARE (stateAtStart ({}, s), QString {});            // nelle prove automatiche non si scrive niente
  }

  void waitsAndDrops ()
  {
    Decoder d;
    QCOMPARE (int (step (pending (), false, false, d)), int (Step::Wait));   // benvenuto non ancora chiuso
    QCOMPARE (int (step (pending (), true, true, d)), int (Step::Wait));     // Impostazioni aperte
    QCOMPARE (int (step (pending (), true, false, d)), int (Step::Ask));
    QCOMPARE (int (step (done (), true, false, d)), int (Step::Drop));
    QCOMPARE (int (step ({}, true, false, d)), int (Step::Drop));
  }

  void chosenIsNotAskedAgain ()
  {
    QVERIFY (!alreadyChosen (Decoder {}));
    QVector<Decoder> all (6);
    all[0].multithread = false; all[1].cycles = 2; all[2].sensitivity = 1; all[3].threads = 2; all[4].thinning = 40; all[5].swlCycles = 1;
    for (auto const& d : all)
      {
        QVERIFY (alreadyChosen (d));
        QCOMPARE (int (step (pending (), true, false, d)), int (Step::Drop));
      }
    Decoder light; light.cycles = 1; light.sensitivity = 2;
    QCOMPARE (int (kindOf (light)), int (Kind::Light));
    QCOMPARE (int (kindOf (Decoder {})), int (Kind::Full));
    QCOMPARE (int (kindOf (all[1])), int (Kind::Other));
  }

  void boxIsNotModal ()
  {
    QWidget parent;
    auto b = makeBox (&parent, 2, 3900, Kind::Full);
    QPointer<QMessageBox> alive {b.box};
    b.box->show ();
    QVERIFY (!b.box->isModal ());
    QVERIFY (!QApplication::activeModalWidget ());
    QVERIFY (b.box->testAttribute (Qt::WA_ShowWithoutActivating));
    QVERIFY (b.box->text ().contains (QLatin1Char {'2'}));
    int light = 0, full = 0;
    connect (b.light, &QPushButton::clicked, this, [&] {++light;});
    connect (b.full, &QPushButton::clicked, this, [&] {++full;});
    QTest::keyClick (b.box, Qt::Key_Escape);                // Esc: resta tutto com'e'
    QTRY_VERIFY (!alive);
    QCOMPARE (light + full, 0);

    b = makeBox (&parent, 2, 3900, Kind::Full);
    alive = b.box;
    connect (b.light, &QPushButton::clicked, this, [&] {++light;});
    b.box->show ();
    b.light->click ();
    QTRY_VERIFY (!alive);
    QCOMPARE (light, 1);

    b = makeBox (&parent, 2, 3900, Kind::Full);
    alive = b.box;
    connect (b.light, &QPushButton::clicked, this, [&] {++light;});
    connect (b.full, &QPushButton::clicked, this, [&] {++full;});
    b.box->show ();
    b.box->close ();                                        // la X
    QTRY_VERIFY (!alive);
    QCOMPARE (light, 1);
    QCOMPARE (full, 0);
  }

  void coresOfThisPc ()
  {
    int const cores = nbm::physicalCores ();
    QVERIFY (cores >= 1);
    QVERIFY (cores <= QThread::idealThreadCount ());
    qInfo () << "core veri" << cores << "thread" << QThread::idealThreadCount ();
  }
};

QTEST_MAIN (TestNbmFt8Light)
#include "test_nbm_ft8_light.moc"
