// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (17/12, voce 461): architettura delle DLL ExtIO (Audio/NbmPeMachine.hpp). La build a 32 bit deve
// accettare le DLL a 32 bit e rifiutare quelle a 64; la build a 64 bit il contrario.
#include <QtTest>
#include <QCoreApplication>
#include <QFile>
#include "Audio/NbmPeMachine.hpp"

namespace
{
  QByteArray fakePe (quint32 peOffset, quint16 machine, int size = 512)
  {
    QByteArray h (size, '\0');
    h[0] = 'M'; h[1] = 'Z';
    std::memcpy (h.data () + 0x3c, &peOffset, 4);
    if (peOffset <= quint32 (size) - 6)
      {
        std::memcpy (h.data () + peOffset, "PE\0\0", 4);
        std::memcpy (h.data () + peOffset + 4, &machine, 2);
      }
    return h;
  }
}

class TestNbmPeMachine : public QObject
{
  Q_OBJECT

private slots:
  void readsMachine ()
  {
    QCOMPARE (nbm::peMachine (fakePe (0x80, nbm::PeMachineI386)), nbm::PeMachineI386);
    QCOMPARE (nbm::peMachine (fakePe (0x80, nbm::PeMachineAmd64)), nbm::PeMachineAmd64);
    QCOMPARE (nbm::peMachine (fakePe (0x80, 0xaa64)), quint16 (0xaa64));
  }

  void lastPossibleOffset ()
  {
    QCOMPARE (nbm::peMachine (fakePe (512 - 6, nbm::PeMachineI386)), nbm::PeMachineI386);
    QCOMPARE (nbm::peMachine (fakePe (512 - 5, nbm::PeMachineI386)), quint16 (0));
  }

  void rejectsBrokenHeaders ()
  {
    QCOMPARE (nbm::peMachine (QByteArray ()), quint16 (0));
    QCOMPARE (nbm::peMachine (QByteArray (0x40, '\0')), quint16 (0));
    auto noSignature = fakePe (0x80, nbm::PeMachineI386);
    noSignature[0x80] = 'X';
    QCOMPARE (nbm::peMachine (noSignature), quint16 (0));
    // offset vicino a 2^32: con pe + 6 il controllo tornava piccolo e la lettura usciva dal buffer
    QCOMPARE (nbm::peMachine (fakePe (0xfffffffc, nbm::PeMachineI386)), quint16 (0));
    QCOMPARE (nbm::peMachine (fakePe (0xffffffff, nbm::PeMachineI386)), quint16 (0));
  }

  void thisBuildMatchesItsOwnExecutable ()
  {
#if defined (Q_OS_WIN)
    QFile self {QCoreApplication::applicationFilePath ()};
    QVERIFY (self.open (QIODevice::ReadOnly));
    QCOMPARE (nbm::peMachine (self.read (4096)), nbm::peMachineOfThisBuild ());
    QCOMPARE (nbm::peMachineOfThisBuild (), sizeof (void *) == 8 ? nbm::PeMachineAmd64 : nbm::PeMachineI386);
#else
    QCOMPARE (nbm::peMachineOfThisBuild (), quint16 (0));
#endif
  }
};

QTEST_GUILESS_MAIN (TestNbmPeMachine)

#include "test_nbm_pe_machine.moc"
