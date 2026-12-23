// IC8TEM-Claude (23/12, voce 699): niente TX a vuoto o inattesa (widgets/NbmTxIdle.hpp) e i collegamenti nella finestra
#include <QtTest>
#include <QFile>

#include "widgets/NbmTxIdle.hpp"

using namespace nbm::txidle;

class TestNbmTxIdle : public QObject
{
  Q_OBJECT

  // il corpo di una funzione senza i commenti, dalla firma alla graffa che chiude in prima colonna
  static QString body (char const * name, char const * signature)
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/") + QLatin1String (name)};
    if (!f.open (QIODevice::ReadOnly)) return {};
    QStringList out;
    for (auto const& line : QString::fromUtf8 (f.readAll ()).remove (QLatin1Char ('\r')).split (QLatin1Char ('\n')))
      out << line.section (QStringLiteral ("//"), 0, 0);
    QString const text = out.join (QLatin1Char ('\n'));
    int const from = text.indexOf (QLatin1String (signature));
    int const to = from < 0 ? -1 : text.indexOf (QStringLiteral ("\n}\n"), from);
    return to < 0 ? QString {} : text.mid (from, to - from);
  }

private Q_SLOTS:
  void schedaAssente ()
  {
    QVERIFY (!cardMissing (true, true, false));
    QVERIFY (cardMissing (true, true, true));
    QVERIFY (cardMissing (true, false, false));
    QVERIFY (!cardMissing (false, false, true));   // TCI, Icom LAN, prove
    QVERIFY (radioStuck (false, true));
    QVERIFY (!radioStuck (true, true));
    QVERIFY (!radioStuck (false, false));
  }

  // FT8, 12,6 s: un segno al secondo e un giro ogni 500 ms, fino alla fine e oltre
  void txBuona ()
  {
    CardWatch w;
    w.start (0);
    for (qint64 t = 500; t <= 20000; t += 500)
      {
        if (t % 1000 == 0) w.seen (t <= 12600, t * 1000, t);
        QVERIFY2 (!w.stalled (t), qPrintable (QString::number (t)));
      }
  }

  void schedaFerma ()
  {
    CardWatch w;
    w.start (0);
    int stops = 0;
    qint64 when = 0;
    for (qint64 t = 500; t <= 15000; t += 500)
      {
        if (t == 1000 || t == 2000) w.seen (true, t * 1000, t);
        if (w.stalled (t)) {++stops; when = t;}
      }
    QCOMPARE (stops, 1);
    QCOMPARE (when, qint64 (8000));   // 6 s dopo l'ultimo segno, non a fine periodo
    // si dice ancora attiva, ma il conto non cresce (Mac e Linux, dove il segno viene da un timer)
    w.start (0);
    stops = 0;
    for (qint64 t = 500; t <= 15000; t += 500)
      {
        if (t % 1000 == 0) w.seen (true, qMin<qint64> (t, 3000) * 1000, t);
        if (w.stalled (t)) {++stops; when = t;}
      }
    QCOMPARE (stops, 1);
    QCOMPARE (when, qint64 (9000));
  }

  // registro di IC8TEM del 19/12, 22:29:45: PC carico, scheda aperta dopo 5,1 s, poi un segno in ritardo di 3 s: TX buona
  void pcCarico ()
  {
    CardWatch w;
    w.start (0);
    for (qint64 t = 500; t <= 13500; t += 500)
      {
        if (t == 5500 || t == 6500 || t == 9500 || t == 10500 || t == 11500 || t == 12500) w.seen (true, t * 1000, t);
        QVERIFY2 (!w.stalled (t), qPrintable (QString::number (t)));
      }
  }

  // non si apre mai: nessun segno
  void schedaCheNonSiApre ()
  {
    CardWatch w;
    w.start (0);
    qint64 when = 0;
    for (qint64 t = 500; t <= 20000 && !when; t += 500) if (w.stalled (t)) when = t;
    QCOMPARE (when, CardWatch::kOpenMs);
  }

  // la finestra ferma 10 s: i segni sono in coda e arrivano dopo il giro
  void finestraFerma ()
  {
    CardWatch w;
    w.start (0);
    w.seen (true, 1000000, 1000);
    QVERIFY (!w.stalled (1000));
    QVERIFY (!w.stalled (11000));
    w.seen (true, 11000000, 11010);
    QVERIFY (!w.stalled (11500));
    QVERIFY (!w.stalled (14500 - 2000));
  }

  void finita ()
  {
    CardWatch w;
    for (qint64 t = 0; t <= 20000; t += 500) QVERIFY (!w.stalled (t));   // mai partita
    w.start (0);
    w.stop ();
    w.seen (true, 1, 100);
    QVERIFY (!w.running ());
    for (qint64 t = 0; t <= 20000; t += 500) QVERIFY (!w.stalled (t));
  }

  // «Stop» e i WAV: prima si spegneva solo il pulsante, e la TX partiva al suo periodo
  void stopSpegneLaTx ()
  {
    auto const stop = body ("widgets/mainwindow_slots.cpp", "void MainWindow::on_stopButton_clicked");
    QVERIFY (!stop.isEmpty ());
    int const off = stop.indexOf ("nbmTxOffForStop (");
    QVERIFY2 (off > 0 && off < stop.indexOf ("autoButton->setChecked"), "Stop spegne la TX, non solo il pulsante");
    auto const how = body ("widgets/mainwindow_slots.cpp", "void MainWindow::nbmTxOffForStop");
    QVERIFY (how.contains ("setAutoTxEnabled (false, TxControlOrigin::Local)"));
    QVERIFY (how.contains ("m_auto") && how.contains ("autoEnabled ()"));   // WSPR e FST4W hanno il loro stato
    auto const open = body ("widgets/mainwindow.cpp", "void MainWindow::on_actionOpen_triggered");
    int const before = open.indexOf ("nbmTxOffForStop (");
    QVERIFY2 (before > 0 && before < open.indexOf ("getOpenFileName"), "prima della finestra che copre Halt TX");
    auto const next = body ("widgets/mainwindow.cpp", "void MainWindow::on_actionOpen_next_in_directory_triggered");
    int const at = next.indexOf ("nbmTxOffForStop (");
    QVERIFY (at > 0 && at < next.indexOf ("read_wav_file ("));
  }

  void primaDelPtt ()
  {
    auto const gui = body ("widgets/mainwindow.cpp", "void MainWindow::guiUpdate");
    int const ptt = gui.indexOf ("g_iptt = 1;");
    QVERIFY (ptt > 0);
    auto const direct = body ("widgets/mainwindow.cpp", "bool MainWindow::startTx2");
    for (auto part : {"nbmTxCardBlocksTx ()", "nbmRadioStuckBlocksTx ()"})
      {
        int const at = gui.indexOf (part);
        QVERIFY2 (at > 0 && at < ptt, part);
        QVERIFY2 (direct.contains (part), part);
      }
    auto const card = body ("widgets/mainwindow_anomalie.cpp", "bool MainWindow::nbmTxCardBlocksTx");
    QVERIFY (card.indexOf ("nbmCheckTxCard ()") > 0);
    QVERIFY (card.indexOf ("nbmCheckTxCard ()") < card.indexOf ("cardMissing ("));
    for (auto part : {"nbmFaultTxHold ()", "requestTxStop (", "nbmShowAlert ("}) QVERIFY2 (card.contains (part), part);
    QVERIFY2 (!card.contains ("MessageBox"), "si e' dentro guiUpdate: niente finestre");
  }

  void aTxPartita ()
  {
    QVERIFY (body ("widgets/mainwindow.cpp", "void MainWindow::transmit").contains ("nbmTxCardWatchStart ("));
    QVERIFY (body ("widgets/mainwindow.cpp", "void MainWindow::recordRawTxPlayout").contains ("m_nbmTxCardWatch.seen ("));
    QVERIFY (body ("widgets/mainwindow.cpp", "void MainWindow::stopTxEvidence").contains ("m_nbmTxCardWatch.stop ()"));
    QVERIFY (body ("widgets/mainwindow_nbmlayout.cpp", "void MainWindow::nbmReconnectTick").contains ("nbmTxCardWatchTick ("));
    QVERIFY (body ("widgets/mainwindow_anomalie.cpp", "void MainWindow::nbmTxCardWatchTick").contains ("showSoundOutError ("));
  }

  void radioFerma ()
  {
    auto const stuck = body ("widgets/mainwindow_anomalie.cpp", "bool MainWindow::nbmRadioStuckStopTx");
    QVERIFY (stuck.indexOf ("nbmTxOnOrStarting ()") > 0);
    QVERIFY (stuck.indexOf ("nbmFaultTxHold ()") > 0);
    QVERIFY (stuck.indexOf ("nbmFaultTxHold ()") < stuck.indexOf ("requestTxStop ("));
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/mainwindow.cpp")};
    QVERIFY (f.open (QIODevice::ReadOnly));
    QString const text = QString::fromUtf8 (f.readAll ());
    int const from = text.indexOf ("Configuration::cat_thread_stuck_changed");
    QVERIFY (from > 0);
    auto const handler = text.mid (from, 3500);
    int const stop = handler.indexOf ("nbmRadioStuckStopTx ()");
    QVERIFY (stop > 0 && stop < handler.indexOf ("m_nbmCatPort.missing ()"));   // anche con la porta gia' sparita
  }
};

QTEST_GUILESS_MAIN (TestNbmTxIdle)
#include "test_nbm_tx_idle.moc"
