// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (31/12, voce 869): quali periodi restano degli ultimi 10 minuti
#include <QtTest>
#include <QTemporaryDir>

#include "widgets/NbmLast10.hpp"

class TestNbmLast10 final : public QObject
{
  Q_OBJECT

private slots:
  void tenMinutes ()
  {
    QCOMPARE (nbm::Last10::periods (15), 40);
    QCOMPARE (nbm::Last10::periods (7.5), 80);
    QCOMPARE (nbm::Last10::periods (60), 10);
    QCOMPARE (nbm::Last10::periods (1800), 1);
    QVERIFY (nbm::Last10::modeAllowed ("FT8"));
    QVERIFY (!nbm::Last10::modeAllowed ("WSPR"));
    QVERIFY (!nbm::Last10::modeAllowed ("JTTY"));
    nbm::Last10 l;
    auto const k = nbm::Last10::key ("FT8", 0, 15, "20m");
    for (int i = 0; i < 50; ++i) l.add (k, QString::number (100 + i), 15);
    l.add (k, "149", 15);   // lo stesso periodo due volte
    QCOMPARE (l.names (k).size (), 40);
    QCOMPARE (l.names (k).first (), QString {"110"});
    QCOMPARE (l.names (k).last (), QString {"149"});
  }

  void bandOrModeChanged ()
  {
    nbm::Last10 l;
    auto const ft8 = nbm::Last10::key ("FT8", 0, 15, "20m");
    auto const other = nbm::Last10::key ("FT8", 0, 15, "40m");
    l.add (ft8, "a", 15);
    QVERIFY (l.names (other).isEmpty ());
    l.add (other, "b", 15);
    QCOMPARE (l.names (other), QStringList {"b"});
    QVERIFY (l.names (ft8).isEmpty ());
  }

  void folderKeepsOnlyThose ()
  {
    QTemporaryDir t;
    QDir const d {t.path ()};
    for (auto const * n : {"a.wav", "b.wav", "vecchio.wav", "note.txt"})
      {
        QFile f {d.absoluteFilePath (n)};
        QVERIFY (f.open (QIODevice::WriteOnly));
      }
    nbm::Last10 l;
    l.add ("k", "a", 15);
    l.add ("k", "b", 15);
    l.prune (d);
    QCOMPARE (d.entryList (QDir::Files, QDir::Name), (QStringList {"a.wav", "b.wav", "note.txt"}));
  }
};

QTEST_GUILESS_MAIN (TestNbmLast10)
#include "test_nbm_last10.moc"
