// IC8TEM-Claude (22/12, voce 591): niente TX finche' la radio non ha dato la sua frequenza (widgets/NbmNoRigTx.hpp)
#include <QtTest>
#include "widgets/NbmNoRigTx.hpp"

using namespace nbm::norigtx;

class TestNbmNoRigTx : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  // chi lavora senza radio trasmette come sempre, aperta o no
  void noneAlwaysTransmits ()
  {
    for (bool answered : {false, true})
      {
        QVERIFY (!awaitsFrequency (true, true, true, answered));
        QVERIFY (!awaitsFrequency (false, true, true, answered));
      }
  }

  void realRigWaitsForItsFrequency ()
  {
    QVERIFY (awaitsFrequency (false, false, false, false));    // chiusa o fra due tentativi
    QVERIFY (awaitsFrequency (true, false, false, false));     // in apertura
    QVERIFY (!awaitsFrequency (true, false, false, true));     // ha risposto
    QVERIFY (awaitsFrequency (false, false, false, true));     // caduta
  }

  // Impostazioni aperte: conta la radio provata adesso, non quella confermata
  void triedRigCounts ()
  {
    QVERIFY (!awaitsFrequency (true, true, false, false));     // «Nessuno» provata, vera confermata
    QVERIFY (awaitsFrequency (true, false, true, false));      // vera provata, «Nessuno» confermata
    QVERIFY (awaitsFrequency (false, true, false, false));     // «Nessuno» provata e poi chiusa
  }

  void multiAnswerLogsWhenSent ()
  {
    QVERIFY (!logWhenSent (true, false));
    QVERIFY (logWhenSent (false, false));
    QVERIFY (logWhenSent (true, true));
    QVERIFY (logWhenSent (false, true));
  }
};

QTEST_APPLESS_MAIN (TestNbmNoRigTx)
#include "test_nbm_no_rig_tx.moc"
