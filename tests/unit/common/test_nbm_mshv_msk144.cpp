// IC8TEM-Claude (1/1, voce 943): MSK144 col motore di MSHV vero, sulle registrazioni di samples/MSK144.
//  - il motore accetta MSK144 solo col permesso, e il display MS glielo da' (dal 6/12 al 31/12 mancava);
//  - un ping che non si legge costa secondi interi di media: il periodo che arriva intanto passa avanti e si decodifica
//    (prima aspettava 2 s e si perdeva intero);
//  - il clic dell'operatore interrotto riparte dopo il periodo, la decodifica partita da sola no;
//  - un ping nuovo ferma la media di quello prima e si legge subito; se in corso c'e' un clic dell'operatore aspetta il
//    suo turno. Prima in tutti e due i casi si perdeva dopo 2 s.
#include <QtTest>
#include <QElapsedTimer>
#include <QFile>
#include <QRegularExpression>
#include <QSignalSpy>
#include <cstring>
#include "widgets/NbmMshvEngine.hpp"

namespace
{
  QVector<short> readWav (QString const& name)
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/samples/") + name};
    if (!f.open (QIODevice::ReadOnly)) return {};
    QByteArray const b = f.readAll ();
    int const at = b.indexOf ("data");
    if (at < 0) return {};
    QVector<short> x ((b.size () - at - 8) / 2);
    std::memcpy (x.data (), b.constData () + at + 8, size_t (x.size ()) * 2);
    return x;
  }

  // righe di "decoded": utc, messaggio, clic
  int rowsOf (QSignalSpy const& spy, QString const& utc, bool picked)
  {
    int n = 0;
    for (auto const& r : spy) if (r.at (0).toString () == utc && r.at (6).toBool () == picked && !r.at (5).toString ().trimmed ().isEmpty ()) ++n;
    return n;
  }
}

class TestNbmMshvMsk144 : public QObject
{
  Q_OBJECT
  QVector<short> hard_, good_;

private Q_SLOTS:
  void initTestCase ()
  {
    hard_ = readWav ("MSK144/181211_120500.wav");
    good_ = readWav ("MSK144/181211_120800.wav");
    QVERIFY (hard_.size () >= 170000 && good_.size () >= 170000);
  }

  void permission ()
  {
    nbm::MshvEngine e;
    QVERIFY (!e.setMode ("MSK144"));
    QVERIFY (e.mode ().isEmpty ());
    e.setAllowMsk144 (true);
    QVERIFY (e.setMode ("MSK144"));
    QCOMPARE (e.mode (), QString {"MSK144"});
    // il motore del display MS: senza questa riga il programma annuncia «WSJT-X + MSHV» e lavora solo WSJT-X
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/mainwindow_nbmlayout.cpp")};
    QVERIFY (f.open (QIODevice::ReadOnly));
    QVERIFY (QString::fromUtf8 (f.readAll ()).contains (QRegularExpression {"m_nbmMshv->setAllowMsk144 \\(true\\)"}));
  }

  void periodGoesFirst_data ()
  {
    QTest::addColumn<bool> ("live");
    QTest::newRow ("partita da sola") << true;
    QTest::newRow ("clic dell'operatore") << false;
  }

  void periodGoesFirst ()
  {
    QFETCH (bool, live);
    nbm::MshvEngine e;
    e.setAllowMsk144 (true);
    QVERIFY (e.setMode ("MSK144"));
    QSignalSpy rows {&e, &nbm::MshvEngine::decoded}, ended {&e, &nbm::MshvEngine::finished};
    e.decodePick (hard_.constData (), hard_.size (), 0.0, 4.8, true, "120500", live);
    QTest::qWait (600);
    QVERIFY2 (e.threadBusy (), "il tratto scelto si e' letto subito: la prova non prova piu' niente");
    e.decodePeriod (good_.constData (), good_.size (), "120800");
    QTRY_VERIFY_WITH_TIMEOUT (ended.size () >= 1, 60000);
    QVERIFY2 (rowsOf (rows, "120800", false) > 0, "periodo perso mentre si mediava un ping");
    // dopo il periodo: il clic riparte, la decodifica partita da sola no
    QTest::qWait (300);
    QCOMPARE (e.picking (), !live);
    QCOMPARE (e.threadBusy (), !live);
    if (live) return;
    // un secondo periodo lo ferma di nuovo, e non riparte piu': su un PC lento girerebbe per sempre
    e.decodePeriod (good_.constData (), good_.size (), "120815");
    QTRY_VERIFY_WITH_TIMEOUT (rowsOf (rows, "120815", false) > 0, 60000);
    QTest::qWait (600);
    QVERIFY (!e.picking ());
    QVERIFY (!e.threadBusy ());
  }

  void secondPing_data ()
  {
    QTest::addColumn<bool> ("firstLive");
    QTest::newRow ("dopo uno partito da solo: subito") << true;
    QTest::newRow ("dopo un clic: aspetta") << false;
  }

  void secondPing ()
  {
    QFETCH (bool, firstLive);
    nbm::MshvEngine e;
    e.setAllowMsk144 (true);
    QVERIFY (e.setMode ("MSK144"));
    QSignalSpy rows {&e, &nbm::MshvEngine::decoded};
    e.decodePeriod (good_.constData (), good_.size (), "120800");
    QTRY_VERIFY_WITH_TIMEOUT (rowsOf (rows, "120800", false) > 0 && !e.threadBusy (), 60000);
    double const t = rows.first ().at (1).toDouble ();   // dove sta il ping buono
    QTest::qWait (100);
    e.decodePick (hard_.constData (), hard_.size (), 0.0, 4.8, true, "120500", firstLive);
    QTest::qWait (600);
    QVERIFY (e.threadBusy ());
    QElapsedTimer w;
    w.start ();
    e.decodePick (good_.constData (), good_.size (), qMax (0.0, t - 0.5), t + 0.9, false, "120801", true);
    QTRY_VERIFY_WITH_TIMEOUT (rowsOf (rows, "120801", true) > 0, 60000);
    qInfo ("secondo ping letto dopo %lld ms", w.elapsed ());
    if (firstLive) QVERIFY2 (w.elapsed () < 2500, "il ping nuovo ha aspettato la media di quello prima");
  }

  // lo stesso motore fa la fase tardiva FT8: ogni periodo finisce una volta sola, anche dopo altri periodi
  void ft8EndsOncePerPeriod ()
  {
    auto const x = readWav ("FT8/210703_133430.wav");
    QVERIFY (x.size () >= 170000);
    nbm::MshvEngine e;
    QVERIFY (e.setMode ("FT8"));
    QSignalSpy rows {&e, &nbm::MshvEngine::decoded}, ended {&e, &nbm::MshvEngine::finished};
    for (int i = 1; i <= 3; ++i)
      {
        QString const utc = QString::number (133400 + 15 * i);
        e.decodePeriod (x.constData (), x.size (), utc);
        QVERIFY (e.busy ());
        QTRY_VERIFY_WITH_TIMEOUT (ended.size () == i, 60000);
        QVERIFY (!e.busy ());
        QVERIFY (rowsOf (rows, utc, false) > 0);
      }
    QTest::qWait (300);
    QCOMPARE (ended.size (), 3);
  }
};

QTEST_GUILESS_MAIN (TestNbmMshvMsk144)
#include "test_nbm_mshv_msk144.moc"
