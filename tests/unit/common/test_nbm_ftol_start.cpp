// IC8TEM-Claude (9/12, voce 93, IC8TEM: «fai partire F Tol MSK144 sempre da 500»): un tester aveva Ftol_MSK144 = 50
// salvato; con Rx 1500 i decoder MSK144 cercavano solo tra 1450 e 1550 Hz e i ping di stazioni a 1300 o 1600 Hz,
// marcati dal display MS, non davano decodifiche. F Tol MSK144 riparte sempre da 500.
#include <QtTest>
#include <QFile>
#include <QRegularExpression>
#include "widgets/NbmFtolStart.hpp"

class TestNbmFtolStart : public QObject
{
  Q_OBJECT

  static QString source (QString const& name)
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/") + name};
    if (!f.open (QIODevice::ReadOnly | QIODevice::Text)) return {};
    return QString::fromUtf8 (f.readAll ());
  }

private Q_SLOTS:
  void msk144_always_starts_at_500_data ()
  {
    QTest::addColumn<int> ("saved");
    QTest::newRow ("50 salvato dal tester") << 50;
    QTest::newRow ("200") << 200;
    QTest::newRow ("500") << 500;
    QTest::newRow ("niente salvato") << nbm::kMsk144FtolMax;
  }

  void msk144_always_starts_at_500 ()
  {
    QFETCH (int, saved);
    QCOMPARE (nbm::startFtol (QStringLiteral ("MSK144"), saved), 500);
  }

  void other_modes_keep_the_saved_value ()
  {
    QCOMPARE (nbm::startFtol (QStringLiteral ("FT8"), 50), 50);
    QCOMPARE (nbm::startFtol (QStringLiteral ("Q65"), 100), 100);
  }

  // ogni punto che legge Ftol_MSK144 per impostare la casella passa da startFtol (avvio e ingresso nel modo)
  void every_msk144_restore_goes_through_startFtol_data ()
  {
    QTest::addColumn<QString> ("file");
    QTest::addColumn<int> ("expected");
    QTest::newRow ("avvio") << QStringLiteral ("widgets/mainwindow_settings.cpp") << 1;
    QTest::newRow ("ingresso in MSK144") << QStringLiteral ("widgets/mainwindow_modes.cpp") << 1;
  }

  void every_msk144_restore_goes_through_startFtol ()
  {
    QFETCH (QString, file);
    QFETCH (int, expected);
    auto const text = source (file);
    QVERIFY2 (!text.isEmpty (), qPrintable (file));
    int restores = 0, guarded = 0;
    for (auto const& line : text.split ('\n'))
      if (line.contains (QStringLiteral ("sbFtol->setValue")) && line.contains (QStringLiteral ("\"Ftol_MSK144\"")))
        {
          ++restores;
          if (line.contains (QStringLiteral ("nbm::startFtol"))) ++guarded;
        }
    QCOMPARE (restores, expected);
    QCOMPARE (guarded, restores);
  }
};

QTEST_GUILESS_MAIN (TestNbmFtolStart)
#include "test_nbm_ftol_start.moc"
