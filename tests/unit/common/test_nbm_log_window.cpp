// IC8TEM-Claude (13/12): la finestra Log vera su un log finto. Dal registro di IC8TEM (05:20-05:21 UTC): doppi tolti,
// log azzerato e reimportato; la copia di sicurezza era una sola. Revisione: i QSO fatti a finestra aperta sparivano
// alla prima modifica, e dopo una scrittura non riuscita la selezione indicava altri QSO
#include <QtTest>
#include <QApplication>
#include <QLockFile>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>

#include "widgets/NbmLogWindow.hpp"
#include "widgets/NbmLogBook.hpp"

// quella vera sta in WorkedBefore.cpp, che si porta dietro mezzo programma: qui l'azzeramento fittizio non serve
namespace nbm {QDateTime parseLogResetUtc (QString const&) {return {};}}

class TestNbmLogWindow : public QObject
{
  Q_OBJECT
  QTemporaryDir dir_;
  QString path_;

  static QByteArray record (QByteArray const& call)
  {
    return "<CALL:" + QByteArray::number (call.size ()) + ">" + call + " <QSO_DATE:8>20261213 <TIME_ON:6>040000 <BAND:3>40m <MODE:3>FT8 <EOR>\n";
  }
  static QString callOf (QString const& r) {return nbm::logbook::field (r, QStringLiteral ("CALL"));}
  QStringList onDisk () const
  {
    QFile f {path_};
    if (!f.open (QIODevice::ReadOnly)) return {QStringLiteral ("illeggibile")};
    QStringList out;
    for (auto const& r : nbm::logbook::parse (QString::fromUtf8 (f.readAll ())).records) out << callOf (r);
    out.sort ();
    return out;
  }
  void append (QByteArray const& call) const
  {
    QFile f {path_};
    QVERIFY (f.open (QIODevice::WriteOnly | QIODevice::Append));
    f.write (record (call));
  }
  QStringList copies (QString const& kind) const {return QDir {dir_.path ()}.entryList ({"log.adi." + kind + "-*"}, QDir::Files);}
  // «Elimina» sulle righe coi nominativi dati; alle finestre di domanda o avviso si risponde Si' (o OK)
  void erase (nbm::LogWindow& w, QStringList const& calls, int * warnings = nullptr)
  {
    auto * t = w.findChild<QTableWidget *> ();
    t->clearSelection ();
    t->setSelectionMode (QAbstractItemView::MultiSelection);
    for (int r = 0; r < t->rowCount (); ++r) if (calls.contains (t->item (r, 3)->text ())) t->selectRow (r);
    QTimer answer;
    connect (&answer, &QTimer::timeout, &answer, [warnings] {
        if (auto * m = qobject_cast<QMessageBox *> (QApplication::activeModalWidget ()))
          {
            if (auto * yes = m->button (QMessageBox::Yes)) yes->click ();
            else {if (warnings) ++*warnings; m->button (QMessageBox::Ok)->click ();}
          }
      });
    answer.start (20);
    for (auto * b : w.findChildren<QPushButton *> ()) if (b->text () == "Delete selected") {b->click (); break;}
  }

private Q_SLOTS:
  void init ()
  {
    path_ = dir_.filePath ("log.adi");
    for (auto const& f : QDir {dir_.path ()}.entryList (QDir::Files)) QFile::remove (dir_.filePath (f));
    QFile f {path_};
    QVERIFY (f.open (QIODevice::WriteOnly));
    f.write ("prova\n<EOH>\n");
    for (int i = 10; i < 40; ++i) f.write (record ("I" + QByteArray::number (i) + "AA"));
  }

  void keepsQsosLoggedWhileOpen ()
  {
    QSettings s {dir_.filePath ("s.ini"), QSettings::IniFormat};
    nbm::LogWindow w {path_, &s, {}};
    append ("T46W");          // due QSO in aria a finestra aperta
    append ("KN0BLE");
    erase (w, {"I10AA"});
    auto const d = onDisk ();
    QCOMPARE (d.size (), 31);
    QVERIFY (d.contains ("T46W") && d.contains ("KN0BLE") && !d.contains ("I10AA"));
    append ("RL3T");          // anche dopo un salvataggio fatto dalla finestra
    erase (w, {"I11AA"});
    QCOMPARE (onDisk ().size (), 31);
    QVERIFY (onDisk ().contains ("RL3T"));
    QCOMPARE (w.findChild<QTableWidget *> ()->rowCount (), 31);
  }

  void bigDeletionsHaveTheirOwnCopies ()
  {
    QSettings s {dir_.filePath ("s.ini"), QSettings::IniFormat};
    nbm::LogWindow w {path_, &s, {}};
    QStringList many;
    for (int i = 10; i < 22; ++i) many << QString {"I%1AA"}.arg (i);
    erase (w, many);
    QCOMPARE (onDisk ().size (), 18);
    QCOMPARE (copies ("prima-di-eliminare").size (), 1);
    for (int i = 22; i < 30; ++i) erase (w, {QString {"I%1AA"}.arg (i)});
    QCOMPARE (onDisk ().size (), 10);
    QCOMPARE (copies ("prima-di-modifica").size (), 5);
    auto const big = copies ("prima-di-eliminare");
    QCOMPARE (big.size (), 1);                             // la copia buona c'e' ancora, con tutti i 30 QSO
    QFile f {dir_.filePath (big[0])};
    QVERIFY (f.open (QIODevice::ReadOnly));
    QCOMPARE (nbm::logbook::parse (QString::fromUtf8 (f.readAll ())).records.size (), 30);
  }

  void clockGoneBack ()
  {
    for (int i = 0; i < 6; ++i)
      {
        QFile f {dir_.filePath (QString {"log.adi.prima-di-modifica-2099010%1-000000-000"}.arg (i + 1))};
        QVERIFY (f.open (QIODevice::WriteOnly));
        f.write ("x");
      }
    QSettings s {dir_.filePath ("s.ini"), QSettings::IniFormat};
    nbm::LogWindow w {path_, &s, {}};
    erase (w, {"I10AA"});
    QCOMPARE (copies ("prima-di-modifica").filter ("-2099").size (), 5);
    QCOMPARE (copies ("prima-di-modifica").size (), 6);    // quella appena fatta non si toglie mai
  }

  void busyLogIsLeftAlone ()
  {
    QSettings s {dir_.filePath ("s.ini"), QSettings::IniFormat};
    nbm::LogWindow w {path_, &s, {}};
    QLockFile other {path_ + ".lock"};
    QVERIFY (other.tryLock (0));
    int warnings = 0;
    erase (w, {"I10AA"}, &warnings);
    QCOMPARE (warnings, 1);
    QCOMPARE (onDisk ().size (), 30);
    QCOMPARE (w.findChild<QTableWidget *> ()->rowCount (), 30);   // la tabella e' di nuovo quella del file
    other.unlock ();
    erase (w, {"I10AA"}, &warnings);
    QCOMPARE (warnings, 1);
    QCOMPARE (onDisk ().size (), 29);
    QVERIFY (!onDisk ().contains ("I10AA"));
  }

#ifdef Q_OS_WIN
  void failedWriteReloads ()
  {
    QSettings s {dir_.filePath ("s.ini"), QSettings::IniFormat};
    nbm::LogWindow w {path_, &s, {}};
    int warnings = 0;
    {
      QFile held {path_};                                  // aperto da un altro programma: la sostituzione non riesce
      QVERIFY (held.open (QIODevice::ReadOnly));
      erase (w, {"I10AA"}, &warnings);
      QCOMPARE (warnings, 1);
    }
    QCOMPARE (onDisk ().size (), 30);
    QCOMPARE (w.findChild<QTableWidget *> ()->rowCount (), 30);
    erase (w, {"I10AA"}, &warnings);
    QCOMPARE (warnings, 1);
    QCOMPARE (onDisk ().size (), 29);
    QVERIFY (!onDisk ().contains ("I10AA"));
  }
#endif

  // IC8TEM-Claude (16/12, voce 447 A1): misura, solo con NBM_MISURE=1 (prima e dopo, su 2 core). Log di 10.000 QSO,
  // finestra aperta, un QSO in piu' e la rilettura che fa il programma dopo il log (refreshIfIdle)
  void misura447 ()
  {
    if (!qEnvironmentVariableIsSet ("NBM_MISURE")) QSKIP ("solo con NBM_MISURE");
    {
      QFile f {path_};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write ("prova\n<EOH>\n");
      for (int i = 0; i < 10000; ++i)
        f.write (QStringLiteral ("<CALL:6>K%1 <QSO_DATE:8>2026%2%3 <TIME_ON:6>%4 <TIME_OFF:6>%4 <BAND:3>20m <MODE:3>FT8 "
                                 "<FREQ:9>14.074512 <RST_SENT:3>-10 <RST_RCVD:3>-12 <GRIDSQUARE:4>JN%5 <NAME:5>Mario "
                                 "<COMMENT:24>commento di prova lungo <EOR>\n")
                 .arg (10000 + i).arg (1 + i % 12, 2, 10, QChar ('0')).arg (1 + i % 28, 2, 10, QChar ('0'))
                 .arg (i % 240000, 6, 10, QChar ('0')).arg (10 + i % 80).toUtf8 ());
    }
    QSettings s {dir_.filePath ("s.ini"), QSettings::IniFormat};
    QElapsedTimer t;
    t.start ();
    nbm::LogWindow w {path_, &s, {}};
    w.show ();
    QTest::qWait (50);
    qInfo ("misura447 log: apertura con 10.000 QSO %lld ms", t.elapsed ());
    QList<qint64> ms;
    for (int round = 0; round < 5; ++round)
      {
        append ("IZ8M" + QByteArray::number (round));
        t.restart ();
        w.refreshIfIdle ();
        ms << t.elapsed ();
        QCoreApplication::processEvents ();
      }
    std::sort (ms.begin (), ms.end ());
    qInfo ("misura447 log: rilettura dopo un QSO, mediana %lld ms (min %lld, max %lld)", ms[2], ms.first (), ms.last ());
    QCOMPARE (w.findChild<QTableWidget *> ()->rowCount (), 10005);
  }
};

QTEST_MAIN (TestNbmLogWindow)
#include "test_nbm_log_window.moc"
