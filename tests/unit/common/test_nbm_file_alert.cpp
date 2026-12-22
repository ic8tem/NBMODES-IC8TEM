// IC8TEM-Claude (23/12, voce 698): guasti di file e di registrazione senza finestre che coprono Halt TX
// (widgets/NbmFileAlert.hpp) e i collegamenti nella finestra. La domanda sui certificati e' in test_nbm_ssl_question
#include <QtTest>
#include <QFile>

#include "widgets/NbmFileAlert.hpp"

class TestNbmFileAlert : public QObject
{
  Q_OBJECT

  static QString source (char const * name)
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/") + QLatin1String (name)};
    if (!f.open (QIODevice::ReadOnly)) return {};
    QStringList out;
    for (auto const& line : QString::fromUtf8 (f.readAll ()).remove (QLatin1Char ('\r')).split (QLatin1Char ('\n')))
      out << (line.trimmed ().startsWith (QLatin1String ("//")) ? QString {} : line.section (QStringLiteral ("   //"), 0, 0));
    return out.join (QLatin1Char ('\n'));
  }

  static QString body (QString const& text, char const * signature)
  {
    int const from = text.indexOf (QLatin1String (signature));
    int const to = from < 0 ? -1 : text.indexOf (QStringLiteral ("\n}\n"), from);
    return to < 0 ? QString {} : text.mid (from, to - from);
  }

private Q_SLOTS:
  void unAvvisoPerFile ()
  {
    nbm::FileAlerts a;
    int shown = 0;
    // ALL.TXT bloccato: 40 righe a periodo per 10 minuti
    for (qint64 t = 0; t < 600000; t += 375) shown += a.failed ("alltxt", "bloccato", t);
    QCOMPARE (shown, 10);
    QVERIFY (a.failed ("alltxt", "disco pieno", 600100));   // un altro motivo si dice subito
    QVERIFY (a.failed ("wav", "disco pieno", 600100));      // e un altro file anche
    QVERIFY (!a.failed ("wav", "disco pieno", 600200));
  }

  void sparisceDaSolo ()
  {
    nbm::FileAlerts a;
    QVERIFY (!a.ok ("alltxt"));
    QVERIFY (a.failed ("alltxt", "x", 0));
    QVERIFY (!a.ok ("wav"));
    QVERIFY (a.ok ("alltxt"));
    QVERIFY (!a.ok ("alltxt"));                 // una volta sola
    QVERIFY (a.failed ("alltxt", "x", 10));     // se torna si rivede
  }

  void nienteFinestre_data ()
  {
    QTest::addColumn<QString> ("signature");
    for (auto s : {"void MainWindow::writeStatusFiles", "void MainWindow::acceptQSO", "void MainWindow::WSPR_history",
                   "void MainWindow::write_transmit_entry", "void MainWindow::writeFoxQSO", "void MainWindow::write_all",
                   "void MainWindow::save_wave_file"})
      QTest::newRow (s) << QString::fromLatin1 (s);
  }

  void nienteFinestre ()
  {
    QFETCH (QString, signature);
    static QString const text = source ("widgets/mainwindow.cpp");
    auto const b = body (text, signature.toLatin1 ().constData ());
    QVERIFY (!b.isEmpty ());
    QVERIFY2 (!b.contains ("MessageBox::"), "una finestra copre Halt TX");
    QVERIFY (b.contains ("nbmFileProblem (") || b.contains ("nbmShowAlert ("));
  }

  void nienteFinestreNeiGestori ()
  {
    QString const text = source ("widgets/mainwindow.cpp");
    for (auto title : {"Error Loading LotW Users Data", "Error Writing WAV File", "Error saving c2 file"})
      for (int at = text.indexOf (QLatin1String (title)); at >= 0; at = text.indexOf (QLatin1String (title), at + 1))
        QVERIFY2 (!text.mid (at - 60, 60).contains ("_message ("), title);
    // l'avviso si toglie quando il file torna a scriversi
    for (auto file : {"wav", "c2", "status", "wspr", "fox", "alltxt"})
      QVERIFY2 (text.contains (QStringLiteral ("nbmFileOk (QStringLiteral (\"%1\"))").arg (QLatin1String (file))), file);
  }

  // il QSO va nel log ADIF e nei log esterni anche se wsjtx.log non si scrive
  void registrazione ()
  {
    auto const accept = body (source ("widgets/logqso.cpp"), "void LogQSO::accept()");
    int const file = accept.indexOf ("\"wsjtx.log\"");
    int const adif = accept.indexOf ("Q_EMIT acceptQSO (");
    QVERIFY (file > 0 && adif > file);
    auto const between = accept.mid (file, adif - file);
    QVERIFY2 (!between.contains ("MessageBox::"), "il QSO aspettava l'OK");
    QVERIFY (!between.contains ("return"));
    QVERIFY (between.contains ("nbmProblem ("));
    // dati che mancano: la finestra di registrazione si apre; il messaggio da chiudere solo se c'e' davanti l'operatore
    int const automatic = accept.indexOf ("automatic = isHidden ()");
    QVERIFY (automatic > 0 && automatic < accept.indexOf ("show ()"));
    QCOMPARE (accept.count ("MessageBox::"), 1);
    QVERIFY (source ("widgets/mainwindow.cpp").contains ("&LogQSO::nbmProblem"));
  }
};

QTEST_GUILESS_MAIN (TestNbmFileAlert)
#include "test_nbm_file_alert.moc"
