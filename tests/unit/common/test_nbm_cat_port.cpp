// IC8TEM-Claude (18/12, voce 499, IC8TEM: «Riconnette da solo»): porta COM del CAT che sparisce e ricompare
#include <QtTest>
#include "widgets/NbmCatPortWatch.hpp"

using namespace nbm::catport;

class TestNbmCatPort : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void namesMatch ()
  {
    QStringList const sys {QStringLiteral ("COM1"), QStringLiteral ("\\\\.\\COM1"), QStringLiteral ("COM12"),
                           QStringLiteral ("\\\\.\\COM12")};
    QVERIFY (listed (sys, QStringLiteral ("COM12")));
    QVERIFY (listed (sys, QStringLiteral ("com12")));
    QVERIFY (listed (sys, QStringLiteral ("\\\\.\\COM12")));
    QVERIFY (!listed (sys, QStringLiteral ("COM4")));
    QVERIFY (!listed (sys, QStringLiteral ("COM120")));
    QVERIFY (listed ({QStringLiteral ("ttyUSB0"), QStringLiteral ("/dev/ttyUSB0")}, QStringLiteral ("/dev/ttyUSB0")));
  }

  void onlyRealPortsAreWatched ()
  {
    QVERIFY (watchable (QStringLiteral ("COM4")));
    QVERIFY (watchable (QStringLiteral ("\\\\.\\COM15")));
    QVERIFY (watchable (QStringLiteral ("/dev/ttyUSB0")));
    QVERIFY (!watchable (QString {}));             // CAT non seriale, TCI, solo ascolto (voce 485)
    QVERIFY (!watchable (QStringLiteral ("USB")));
    QVERIFY (!watchable (QStringLiteral ("localhost:4532")));
  }

  // cavo staccato col CAT aperto, controlli ogni 5 s, cavo riattaccato
  void cableOutAndBack ()
  {
    Watch w;
    QString const p = QStringLiteral ("COM4");
    QCOMPARE (w.check (1000, p, true, true), Act::Nothing);
    QCOMPARE (w.check (2000, p, false, true), Act::Lost);
    QVERIFY (w.missing ());
    QCOMPARE (w.check (2100, p, false, true), Act::Nothing);   // copie dello stesso messaggio di Windows
    QVERIFY (!w.pollDue (2100 + kPollMs - 1));
    QVERIFY (w.pollDue (2100 + kPollMs));
    QCOMPARE (w.check (7100, p, false, false), Act::Nothing);  // CAT chiuso nel frattempo: si aspetta ancora
    QCOMPARE (w.check (12100, p, true, false), Act::Back);
    QVERIFY (!w.missing ());
    QCOMPARE (w.lastDownMs (), qint64 (10100));
    QVERIFY (!w.pollDue (100000));
  }

  // porta che manca ma CAT gia' chiuso (radio spenta a mano, nessuna riconnessione): non e' un cavo staccato
  void missingWithoutCatIsNotLost ()
  {
    Watch w;
    QCOMPARE (w.check (0, QStringLiteral ("COM4"), true, true), Act::Nothing);
    QCOMPARE (w.check (100, QStringLiteral ("COM4"), false, false), Act::Nothing);
    QVERIFY (!w.missing ());
  }

  // porta virtuale che il sistema non elenca mai: i guasti restano quelli di sempre (riconnessione della voce 31)
  void neverListedPortIsNotLost ()
  {
    Watch w;
    QCOMPARE (w.check (0, QStringLiteral ("COM20"), false, true), Act::Nothing);
    QCOMPARE (w.check (5000, QStringLiteral ("COM20"), false, true), Act::Nothing);
    QVERIFY (!w.missing ());
    QVERIFY (!w.seen (QStringLiteral ("COM20")));
    // vista una volta (CAT aperto), poi sparita: questa si'
    QCOMPARE (w.check (6000, QStringLiteral ("com20"), true, true), Act::Nothing);
    QVERIFY (w.seen (QStringLiteral ("COM20")));
    QCOMPARE (w.check (7000, QStringLiteral ("COM20"), false, true), Act::Lost);
  }

  // solo ascolto (voce 485) o radio cambiata mentre si aspettava: niente piu' attesa
  void listenOnlyStopsWaiting ()
  {
    Watch w;
    QCOMPARE (w.check (0, QStringLiteral ("COM4"), true, true), Act::Nothing);
    QCOMPARE (w.check (10, QStringLiteral ("COM4"), false, true), Act::Lost);
    QCOMPARE (w.check (5000, QString {}, false, false), Act::Nothing);
    QVERIFY (!w.missing ());
  }

  // porta cambiata nelle Impostazioni mentre mancava: la nuova c'e', nessun «tornata» per la vecchia
  void portChangedWhileMissing ()
  {
    Watch w;
    QCOMPARE (w.check (0, QStringLiteral ("COM4"), true, true), Act::Nothing);
    QCOMPARE (w.check (10, QStringLiteral ("COM4"), false, true), Act::Lost);
    QCOMPARE (w.check (5000, QStringLiteral ("COM7"), true, true), Act::Nothing);
    QVERIFY (!w.missing ());
    QCOMPARE (w.check (6000, QStringLiteral ("COM7"), false, true), Act::Lost);
    QCOMPARE (w.port (), QStringLiteral ("COM7"));
  }
};

QTEST_GUILESS_MAIN (TestNbmCatPort);

#include "test_nbm_cat_port.moc"
