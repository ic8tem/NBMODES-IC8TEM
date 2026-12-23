// IC8TEM-Claude (23/12, voce 726): correzioni JTTY dalla beta 14 di WSJT-X. MainWindow non si costruisce in una prova
// piccola: la regola della sotto-banda si prova da sola, i punti in cui e' chiamata si leggono nel sorgente.
#include <QtTest>
#include <QFile>

#include "widgets/NbmWsprGuard.hpp"

class TestNbmJttyGuard final : public QObject
{
  Q_OBJECT

  static QString source (char const * name)
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/") + QLatin1String (name)};
    if (!f.open (QIODevice::ReadOnly)) return {};
    QStringList out;
    for (auto const& line : QString::fromUtf8 (f.readAll ()).remove (QLatin1Char ('\r')).split (QLatin1Char ('\n')))
      if (!line.trimmed ().startsWith (QLatin1String ("//"))) out << line;
    return out.join (QLatin1Char ('\n'));
  }

  static QString body (QString const& text, char const * signature)
  {
    int const from = text.indexOf (QLatin1String (signature));
    int const to = from < 0 ? -1 : text.indexOf (QStringLiteral ("\n}\n"), from);
    return to < 0 ? QString {} : text.mid (from, to - from);
  }

private Q_SLOTS:
  void sottoBanda ()
  {
    QVERIFY (nbm::wsprGuard30m ("JTTY", 10140200u));
    QVERIFY (nbm::wsprGuard30m ("FT8", 10139901u));
    QVERIFY (!nbm::wsprGuard30m ("JTTY", 10139900u));
    QVERIFY (!nbm::wsprGuard30m ("JTTY", 10140320u));
    QVERIFY (!nbm::wsprGuard30m ("WSPR", 10140200u));
    QVERIFY (!nbm::wsprGuard30m ("FST4W", 10140200u));
  }

  // ogni strada che accende la TX in JTTY chiede prima, e una TX gia' in corso si ferma
  void jttyChiedePrimaDiTrasmettere ()
  {
    auto const jtty = source ("widgets/mainwindow_jtty.cpp");
    for (auto f : {"void MainWindow::jtty_tx(", "void MainWindow::setJttyPttEnabled(", "void MainWindow::commitJttyLiveEntry()"})
      {
        auto const b = body (jtty, f);
        int const guard = b.indexOf ("wsprGuardBlocksTx (");
        QVERIFY2 (guard >= 0, f);
        QVERIFY2 (guard < b.indexOf ("setXIT ("), f);
      }
    auto const gui = source ("widgets/mainwindow.cpp");
    int const at = gui.indexOf ("if (wsprGuardBlocksTx (");
    QVERIFY (at >= 0);
    QVERIFY (gui.mid (at, 900).contains ("abort_jtty_tx ()"));
    // le aggiunte nostre restano: la Caccia non riaccende, il Tune si ferma
    QVERIFY (gui.mid (at, 900).contains ("m_nbmHuntTxBlocked = m_nbmMaHalt = true"));
    QVERIFY (gui.mid (at, 900).contains ("stop_tuning ()"));
  }

  // la parola scritta prima di F9 non ha un tasto dopo che faccia partire la pausa: la fa partire F9
  void parolaPrimaDiF9 ()
  {
    auto const b = body (source ("widgets/mainwindow_jtty.cpp"), "void MainWindow::setJttyPttEnabled(");
    auto const on = b.left (b.indexOf ("} else {\n"));
    int const filler = on.indexOf ("sendJttyFillerPadding ()");
    QVERIFY (filler >= 0);
    QVERIFY (on.indexOf ("m_jttyAutoAdvanceIdleTimer.start (kJttyAutoAdvanceIdleMs)", filler) > filler);
  }

  // Shift+F1 e' una macro: una scorciatoia di menu con lo stesso tasto la coprirebbe
  void shiftF1Libero ()
  {
    QVERIFY (!source ("widgets/mainwindow.ui").contains (
      QRegularExpression {"<property name=\"shortcut\">\\s*<string>Shift\\+F1</string>"}));
    QVERIFY (!source ("HelpText.cpp").contains ("Shift+F1 "));
  }

  // la colonna del tasto non si accorcia in «Shift...»
  void colonnaDelTasto ()
  {
    QVERIFY (source ("widgets/JttyMacroEditor.cpp").contains ("setSectionResizeMode (0, QHeaderView::Fixed)"));
  }
};

QTEST_GUILESS_MAIN (TestNbmJttyGuard)
#include "test_nbm_jtty_guard.moc"
