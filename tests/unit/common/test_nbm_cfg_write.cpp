// IC8TEM-Claude (19/12, voce 542): i file nbm_*.cfg per il decoder si riscrivono solo se il testo cambia o il file
// manca (widgets/NbmCfgWrite.hpp), e i byte scritti sono quelli di prima (QTextStream su file in modo testo)
#include <QtTest>
#include <QTemporaryDir>

#include "widgets/NbmCfgWrite.hpp"

class TestNbmCfgWrite : public QObject
{
  Q_OBJECT

private:
  static QByteArray bytes (QString const& path)
  {
    QFile f {path};
    return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {};
  }

private slots:
  void rule ()
  {
    QHash<QString, QString> last;
    QVERIFY (nbm::cfgwrite::needsWrite (last, "a", "1\n", true));    // mai scritto da qui
    last.insert ("a", "1\n");
    QVERIFY (!nbm::cfgwrite::needsWrite (last, "a", "1\n", true));   // uguale e presente
    QVERIFY (nbm::cfgwrite::needsWrite (last, "a", "0\n", true));    // testo diverso
    QVERIFY (nbm::cfgwrite::needsWrite (last, "a", "1\n", false));   // file sparito
    QVERIFY (nbm::cfgwrite::needsWrite (last, "b", "1\n", true));    // altro percorso
  }

  void writes_only_on_change ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QString const p = dir.filePath ("nbm_sens.cfg");
    nbm::cfgwrite::ChangedWriter w;
    QVERIFY (w.write (p, "1\n"));
    QCOMPARE (w.writes (), 1);
    QVERIFY (w.write (p, "1\n"));
    QVERIFY (w.write (p, "1\n"));
    QCOMPARE (w.writes (), 1);          // stesso testo: nessuna riscrittura
    QVERIFY (w.write (p, "0\n"));
    QCOMPARE (w.writes (), 2);
    QVERIFY (QFile::remove (p));
    QVERIFY (w.write (p, "0\n"));       // file tolto da fuori: si riscrive
    QCOMPARE (w.writes (), 3);
    QVERIFY (QFile::exists (p));
  }

  // revisione: se qualcun altro riscrive il file con un testo diverso, alla decodifica dopo si rimette il nostro
  void external_overwrite_is_fixed ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QString const p = dir.filePath ("nbm_drift.cfg");
    nbm::cfgwrite::ChangedWriter w;
    QVERIFY (w.write (p, "1 5 14074000 0 -120\n"));
    QCOMPARE (w.writes (), 1);
    {
      QFile f {p};
      QVERIFY (f.open (QIODevice::WriteOnly | QIODevice::Truncate));
      f.write ("0\n");                 // dimensione diversa
    }
    QVERIFY (w.write (p, "1 5 14074000 0 -120\n"));
    QCOMPARE (w.writes (), 2);
    QVERIFY (bytes (p).startsWith ("1 5 14074000"));
  }

  // i byte sono quelli del vecchio codice: QFile in modo testo + QTextStream (a capo \r\n su Windows)
  void same_bytes_as_before ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QString const oldPath = dir.filePath ("vecchio.cfg");
    {
      QFile f {oldPath};
      QVERIFY (f.open (QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate));
      QTextStream out {&f};
      out << 1 << ' ' << 5 << ' ' << qint64 (14074000) << ' ' << 0 << ' ' << qint64 (-120) << '\n';
    }
    QString text;
    {
      QTextStream out {&text};
      out << 1 << ' ' << 5 << ' ' << qint64 (14074000) << ' ' << 0 << ' ' << qint64 (-120) << '\n';
    }
    nbm::cfgwrite::ChangedWriter w;
    QString const newPath = dir.filePath ("nuovo.cfg");
    QVERIFY (w.write (newPath, text));
    QCOMPARE (bytes (newPath), bytes (oldPath));
    QVERIFY (!bytes (newPath).isEmpty ());
  }

  void failed_write_is_retried ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QString const p = dir.filePath ("manca/nbm_rc9.cfg");   // cartella che non esiste: l'apertura fallisce
    nbm::cfgwrite::ChangedWriter w;
    QVERIFY (!w.write (p, "1\n"));
    QCOMPARE (w.writes (), 0);
    QVERIFY (QDir {dir.path ()}.mkdir ("manca"));
    QVERIFY (w.write (p, "1\n"));       // alla decodifica dopo si scrive
    QCOMPARE (w.writes (), 1);
  }
};

QTEST_GUILESS_MAIN (TestNbmCfgWrite)
#include "test_nbm_cfg_write.moc"
