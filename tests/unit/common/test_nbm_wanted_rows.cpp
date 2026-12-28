// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (28/12, voce 794, IK4ICZ): righe dei Ricercati in grassetto e copiate in Frequenza RX (widgets/NbmWantedRows.hpp)
#include <QTest>

#include "widgets/NbmWantedRows.hpp"

class TestNbmWantedRows final : public QObject
{
  Q_OBJECT

  static nbm::WantedCopy good ()
  {
    nbm::WantedCopy c;
    c.enabled = c.writtenLeft = true;
    return c;
  }

private slots:
  void bold ()
  {
    QVERIFY (nbm::wantedBold (true, true, false, false));
    QVERIFY (!nbm::wantedBold (false, true, false, false));   // non e' un Ricercato
    QVERIFY (!nbm::wantedBold (true, false, false, false));   // categoria spenta nei colori
    QVERIFY (!nbm::wantedBold (true, true, true, false));     // dubbia: resta grigia e normale
    QVERIFY (!nbm::wantedBold (true, true, false, true));     // la mia trasmissione
  }

  void copyIsOffByDefault ()
  {
    QVERIFY (!nbm::WantedCopy {}.enabled);
    auto c = good ();
    c.enabled = false;
    QVERIFY (!nbm::wantedCopyRight (c, [] {return true;}));
  }

  void copyOnlyWanted ()
  {
    QVERIFY (nbm::wantedCopyRight (good (), [] {return true;}));
    QVERIFY (!nbm::wantedCopyRight (good (), [] {return false;}));
  }

  void noCopy_data ()
  {
    QTest::addColumn<int> ("which");
    QTest::newRow ("nascosta in Attivita' di banda") << 0;
    QTest::newRow ("va gia' a destra: niente doppione") << 1;
    QTest::newRow ("Frequenza RX ferma (W&P)") << 2;
    QTest::newRow ("dubbia") << 3;
    QTest::newRow ("Fox") << 4;
    QTest::newRow ("casella spenta") << 5;
  }

  void noCopy ()
  {
    QFETCH (int, which);
    auto c = good ();
    if (which == 0) c.writtenLeft = false;
    if (which == 1) c.goesRight = true;
    if (which == 2) c.rightClosed = true;
    if (which == 3) c.doubtful = true;
    if (which == 4) c.fox = true;
    if (which == 5) c.enabled = false;
    int asked {0};
    QVERIFY (!nbm::wantedCopyRight (c, [&asked] {++asked; return true;}));
    QCOMPARE (asked, 0);   // l'elenco non si guarda nemmeno
  }
};

QTEST_APPLESS_MAIN (TestNbmWantedRows)

#include "test_nbm_wanted_rows.moc"
