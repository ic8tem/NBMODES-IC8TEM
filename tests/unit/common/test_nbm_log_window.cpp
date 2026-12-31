// IC8TEM-Claude (13/12): la finestra Log vera su un log finto. Dal registro di IC8TEM (05:20-05:21 UTC): doppi tolti,
// log azzerato e reimportato; la copia di sicurezza era una sola. Revisione: i QSO fatti a finestra aperta sparivano
// alla prima modifica, e dopo una scrittura non riuscita la selezione indicava altri QSO
#include <QtTest>
#include <QAction>
#include <QApplication>
#include <QHeaderView>
#include <QLineEdit>
#include <QLockFile>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>

#include "widgets/NbmLogWindow.hpp"
#include "widgets/NbmLogBook.hpp"
#include "widgets/NbmLogOrder.hpp"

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

  // voce 858: «Completa gli stati USA mancanti»: domanda, copia del log, solo i vuoti; con No non cambia niente
  void fillsMissingUsStates ()
  {
    auto const read = [this] {QFile f {path_}; return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {};};
    {
      QFile f {path_};
      QVERIFY (f.open (QIODevice::WriteOnly | QIODevice::Append));
      f.write ("<CALL:5>K7ABC <GRIDSQUARE:4>DN71 <QSO_DATE:8>20261213 <TIME_ON:6>040100 <EOR>\n"
               "<CALL:5>K7XYZ <GRIDSQUARE:4>DN71 <STATE:2>CO <QSO_DATE:8>20261213 <TIME_ON:6>040200 <EOR>\n");
    }
    QSettings s {dir_.filePath ("s.ini"), QSettings::IniFormat};
    nbm::LogWindow::Hooks h;
    int changed = 0;
    h.logChanged = [&changed] {++changed;};
    h.isUsa = [] (QString const& c) {return c.startsWith ('K');};
    h.usState = [] (QString const&, QString const& g) {return g == "DN71" ? QString {"WY"} : QString {};};
    nbm::LogWindow w {path_, &s, h};
    auto * a = w.findChild<QAction *> ("nbmActLogStates");
    QVERIFY (a);
    auto const run = [a] (QMessageBox::StandardButton b) {
        QTimer answer;
        connect (&answer, &QTimer::timeout, &answer, [b] {
            if (auto * m = qobject_cast<QMessageBox *> (QApplication::activeModalWidget ()))
              m->button (m->button (b) ? b : QMessageBox::Ok)->click ();
          });
        answer.start (20);
        a->trigger ();
      };
    auto const before = read ();
    run (QMessageBox::No);
    QCOMPARE (read (), before);
    QCOMPARE (changed, 0);
    run (QMessageBox::Yes);
    QCOMPARE (changed, 1);
    QCOMPARE (copies ("prima-di-modifica").size (), 1);
    auto const recs = nbm::logbook::parse (QString::fromUtf8 (read ())).records;
    QCOMPARE (recs.size (), 32);
    int wy = 0, co = 0;
    for (auto const& r : recs)
      {
        auto const st = nbm::logbook::field (r, "STATE");
        if (callOf (r) == "K7ABC") {QCOMPARE (st, QString {"WY"}); ++wy;}
        else if (callOf (r) == "K7XYZ") {QCOMPARE (st, QString {"CO"}); ++co;}
        else QVERIFY (st.isEmpty ());
      }
    QVERIFY (wy == 1 && co == 1);
    auto const after = read ();
    run (QMessageBox::Yes);        // niente da riempire: solo l'avviso
    QCOMPARE (read (), after);
  }

  // voce 867: la tabella dal menu della finestra Log; il file non cambia
  void usStatesTable ()
  {
    auto const read = [this] {QFile f {path_}; return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {};};
    {
      QFile f {path_};
      QVERIFY (f.open (QIODevice::WriteOnly | QIODevice::Append));
      f.write ("<CALL:5>K8ABC <BAND:3>20m <STATE:2>OH <QSO_DATE:8>20261213 <TIME_ON:6>040100 <LOTW_QSL_RCVD:1>Y <EOR>\n"
               "<CALL:5>K7XYZ <BAND:3>40m <STATE:2>CO <QSO_DATE:8>20261213 <TIME_ON:6>040200 <EOR>\n");
    }
    QSettings s {dir_.filePath ("s.ini"), QSettings::IniFormat};
    nbm::LogWindow::Hooks h;
    h.isUsa = [] (QString const& c) {return c.startsWith ('K');};
    nbm::LogWindow w {path_, &s, h};
    auto const before = read ();
    auto * a = w.findChild<QAction *> ("nbmActLogStatesTable");
    QVERIFY (a);
    QStringList got;
    QTimer look;
    connect (&look, &QTimer::timeout, &look, [&got] {
        auto * d = qobject_cast<QDialog *> (QApplication::activeModalWidget ());
        auto * t = d ? d->findChild<QTableWidget *> ("nbmStatesTable") : nullptr;
        if (!t) return;
        got.clear ();
        for (int c = 0; c < t->columnCount (); ++c) got << t->horizontalHeaderItem (c)->text () + ' ' + t->item (0, c)->text ();
        for (int r = 1; r < t->rowCount (); ++r)
          for (int c = 1; c < t->columnCount (); ++c)
            if (t->item (r, c)) got << t->verticalHeaderItem (r)->text () + ' ' + t->horizontalHeaderItem (c)->text () + ' ' + t->item (r, c)->text ();
        d->reject ();
      });
    look.start (20);
    a->trigger ();
    QCOMPARE (got, (QStringList {"All 2 / 1", "40m 1 / 0", "20m 1 / 1", "CO 40m W", "OH 20m C"}));
    QCOMPARE (read (), before);
  }

  // voce 940: la correzione arriva al programma solo se il log e' stato scritto e qualcosa e' davvero cambiato
  void correctedQsoIsReported ()
  {
    nbm::LogWindow::Hooks h;
    nbm::qsofix::Pairs got;
    int calls = 0;
    h.corrected = [&] (nbm::qsofix::Pairs const& p, bool group) {got = p; ++calls; QVERIFY (!group);};
    QSettings s {dir_.filePath ("prova.ini"), QSettings::IniFormat};
    nbm::LogWindow w {path_, &s, h};
    auto * t = w.findChild<QTableWidget *> ();
    auto edit = [t] (QString const& call, QString const& to) {
        int row = 0;
        while (row < t->rowCount () && t->item (row, 3)->text () != call) ++row;
        QVERIFY (row < t->rowCount ());
        QTimer::singleShot (50, t, [to] {
            auto * d = qobject_cast<QDialog *> (QApplication::activeModalWidget ());
            QVERIFY (d);
            d->findChildren<QLineEdit *> ().first ()->setText (to);
            d->accept ();
          });
        Q_EMIT t->cellDoubleClicked (row, 0);
      };
    edit ("I12AA", "I12AA");
    QCOMPARE (calls, 0);
    edit ("I12AA", "I12BB");
    QCOMPARE (calls, 1);
    QCOMPARE (got.size (), 1);
    QCOMPARE (callOf (got[0].first), QString {"I12AA"});
    QCOMPARE (callOf (got[0].second), QString {"I12BB"});
    QVERIFY (onDisk ().contains ("I12BB"));
    QVERIFY (!onDisk ().contains ("I12AA"));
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

  // IC8TEM-Claude (29/12, voce 837, IC8FAX: «messa in ordine del log per data e ora»)
  void orderedByDateAndTime ()
  {
    auto rec = [] (char const * call, char const * date, char const * on, char const * off) {
        return QStringLiteral ("<CALL:%1>%2 <QSO_DATE:8>%3 <TIME_ON:%4>%5 <TIME_OFF:%6>%7 <MODE:3>FT8 <EOR>\n")
          .arg (qstrlen (call)).arg (call, date).arg (qstrlen (on)).arg (on).arg (qstrlen (off)).arg (off).toUtf8 ();
      };
    QByteArray const file = "prova\n<EOH>\n" + rec ("A1A", "20261228", "140015", "140215") + rec ("B1B", "20261228", "2359", "0002")
      + rec ("C1C", "20261229", "152000", "152100") + rec ("D1D", "20261229", "184645", "184747")
      + rec ("E1E", "20261227", "230000", "230100") + rec ("F1F", "20261229", "0905", "0906") + rec ("G1G", "20261229", "184645", "184700");
    {
      QFile f {path_};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write (file);
    }
    QSettings s {dir_.filePath ("s.ini"), QSettings::IniFormat};
    nbm::LogWindow w {path_, &s, {}};
    auto * t = w.findChild<QTableWidget *> ();
    auto calls = [t] {
        QString out;
        for (int r = 0; r < t->rowCount (); ++r) out += t->item (r, 3)->text ().left (1);
        return out;
      };
    // di serie il piu' recente in alto, ore comprese; a pari ora prima l'ultimo scritto nel file
    QCOMPARE (calls (), QStringLiteral ("GDCFBAE"));
    w.show ();
    auto click = [t] (int column) {
        auto * h = t->horizontalHeader ();
        QTest::mouseClick (h->viewport (), Qt::LeftButton, {}, {h->sectionViewportPosition (column) + 8, h->height () / 2});
      };
    click (0);
    QCOMPARE (calls (), QStringLiteral ("EABFCDG"));      // Data, l'altro verso: data e ora salgono insieme
    click (1);
    auto const start = calls ();
    QVERIFY2 (start == "EABFCDG" || start == "GDCFBAE", qPrintable (start));    // Inizio: mai i giorni mescolati
    click (1);
    QCOMPARE (calls (), QString (start == "EABFCDG" ? "GDCFBAE" : "EABFCDG"));
    t->sortItems (2, Qt::DescendingOrder);
    QCOMPARE (calls (), QStringLiteral ("DGCFBAE"));      // Fine: 23:59-00:02 finisce il giorno dopo
    // la riga scelta e' sempre quella giusta e il resto del file resta nel suo ordine
    erase (w, {"C1C"});
    QFile f {path_};
    QVERIFY (f.open (QIODevice::ReadOnly));
    QString left;
    for (auto const& r : nbm::logbook::parse (QString::fromUtf8 (f.readAll ())).records) left += callOf (r).left (1);
    QCOMPARE (left, QStringLiteral ("ABDEFG"));
    // casi storti: senza data in fondo, data di fine scritta, ora a 4 cifre
    QCOMPARE (nbm::logorder::when ({}, "1200"), 0LL);
    QCOMPARE (nbm::logorder::when ("2026xx29", "1200"), 0LL);
    QCOMPARE (nbm::logorder::when ("20261229", "0905"), 20261229090500LL);
    QCOMPARE (nbm::logorder::end ("20261231", "2359", {}, "0002"), 20270101000200LL);
    QCOMPARE (nbm::logorder::end ("20261229", "1000", "20261230", "0900"), 20261230090000LL);
    QCOMPARE (nbm::logorder::end ("20261229", "1000", {}, {}), 20261229100000LL);
    QCOMPARE (nbm::logorder::end ("20261229", "140015", {}, "1400"), 20261229140000LL);   // stesso minuto, non il giorno dopo
  }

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
    auto * table = w.findChild<QTableWidget *> ();
    for (int c : {0, 3})   // voce 837: la colonna Data (numeri) accanto a Nominativo (testo, come prima)
      {
        t.restart ();
        table->sortItems (c, Qt::AscendingOrder);
        table->sortItems (c, Qt::DescendingOrder);
        qInfo ("misura837 log: due ordinamenti sulla colonna %d, %lld ms", c, t.elapsed ());
      }
    QCOMPARE (w.findChild<QTableWidget *> ()->rowCount (), 10005);
  }
};

QTEST_MAIN (TestNbmLogWindow)
#include "test_nbm_log_window.moc"
