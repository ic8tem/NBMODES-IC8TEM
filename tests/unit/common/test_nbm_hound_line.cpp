// IC8TEM-Claude (23/12, voce 683): che cosa vuol dire per l'Hound una riga della Fox (widgets/NbmHoundLine.hpp)

#include <QtTest>
#include <QFile>

#include "widgets/NbmHoundLine.hpp"

namespace
{
  QString line (char const * message) {return QString {"120000 -12  0.3  512 ~  "} + message;}
  nbm::HoundLine read (char const * message, bool tx3 = true)
  {
    return nbm::houndLine (line (message), "IC8TEM/P", "IC8TEM", "A33AA", tx3);
  }
}

class TestNbmHoundLine final
  : public QObject
{
  Q_OBJECT

  Q_SLOT void closingAndReports ()
  {
    QVERIFY (read ("IC8TEM A33AA RR73").closes);
    QVERIFY (read ("IC8TEM A33AA RR73                     (L)").closes);   // la marca della fase tardiva non conta
    QVERIFY (read ("IC8TEM/P <A33AA> RR73").closes);
    QVERIFY (read ("IC8TEM RR73; OH4JFN <A33AA> -18").closes);
    QVERIFY (read ("IC8TEM RR73; OH4JFN <A33AA> -18").report.isEmpty ());
    QCOMPARE (read ("OH4JFN RR73; IC8TEM <A33AA> -18").report, QString {"-18"});
    QVERIFY (!read ("OH4JFN RR73; IC8TEM <A33AA> -18").closes);
    QCOMPARE (read ("IC8TEM A33AA +05").report, QString {"+05"});
    QVERIFY (read ("IC8TEM A33AA KH40").other);
    QVERIFY (!read ("IC8TEM K1ABC -10").closes);
    QVERIFY (read ("IC8TEM K1ABC -10").report.isEmpty ());        // rapporto di un'altra stazione
    for (auto const * other : {"OH4JFN A33AA RR73", "OH4JFN RR73; UN7GBX <A33AA> -18", "CQ A33AA KH40", "IC8TEM A33AA", ""})
      QVERIFY2 (!read (other).forMe, other);
    QVERIFY (!read ("IC8TEM A33AA RR73", false).forMe);           // Tx3 vuoto: nessun QSO preparato
  }

  Q_SLOT void onlyTheChosenFoxWhenLate ()
  {
    QVERIFY (nbm::houndLateSender (line ("IC8TEM A33AA RR73"), "A33AA", "A33AA"));
    QVERIFY (!nbm::houndLateSender (line ("IC8TEM K1ABC RR73"), "A33AA", "K1ABC"));
    QVERIFY (!nbm::houndLateSender (line ("IC8TEM A33AA RR73"), "", "A33AA"));
    QVERIFY (nbm::houndLateSender (line ("IC8TEM RR73; OH4JFN <...> -18"), "A33AA", "..."));
    QVERIFY (!nbm::houndLateSender (line ("IC8TEM <...> RR73"), "A33AA", "..."));
  }

  // le due strade passano dalla stessa funzione, e una riga tardiva non accende mai la TX
  Q_SLOT void bothPathsUseIt ()
  {
    QFile f {SOURCE_DIR "/widgets/mainwindow.cpp"};
    QVERIFY (f.open (QIODevice::ReadOnly));
    auto const text = QString::fromUtf8 (f.readAll ());
    QVERIFY (text.contains ("!nbmShowOnly && !nbmHoundLine (decodedtext, decodedtext0, false)) return;"));
    QVERIFY (text.contains ("if (hound) nbmHoundLine (decodedtext, decodedtext, true);"));
    QVERIFY (text.contains ("else if (!m_auto) note ("));
  }
};

QTEST_MAIN (TestNbmHoundLine)
#include "test_nbm_hound_line.moc"
