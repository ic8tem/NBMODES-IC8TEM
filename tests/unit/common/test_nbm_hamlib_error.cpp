// IC8TEM-Claude (17/12, voce 479, IK0LYL, Yaesu FTDX-10): la frase dell'errore di Hamlib separata dal suo debug
#include <QtTest>
#include "Transceiver/NbmHamlibError.hpp"
#include "Transceiver/NbmCatWatch.hpp"

using namespace nbm::cat;

class TestNbmHamlibError : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  // il testo della foto di IK0LYL (16:22:50 ora italiana; la foto ne mostrava solo l'inizio), con la frase in fondo
  void ik0lylBannerKeepsTheRealError ()
  {
    QString const full = QStringLiteral (
      "rig_set_conf: ptt_share='1'\n"
      "rig_token_lookup called for no_xchg\n"
      "rig_confparam_lookup called for no_xchg and not found\n"
      "*1:rig.c(1762):rig_close entered\n"
      "*1:rig.c(1773):rig_close returning(-1) Invalid parameter\n"
      "\n"
      "rig_token_lookup called for client\n"
      "rig_confparam_lookup called for client\n"
      "rig_set_conf called\n"
      "rig_confparam_lookup called for client\n"
      "rig_set_conf: client='WSJTX'\n"
      "frontend_set_conf: client='WSJTX'\n"
      "serial_open: Unable to open COM5 - Access is denied\n"
      "IO error\n");
    auto const r = splitHamlibError (-6, full);   // -RIG_EIO
    QCOMPARE (r.phrase, QStringLiteral ("IO error"));
    QVERIFY (r.details.startsWith (QStringLiteral ("rig_set_conf: ptt_share='1'")));
    QVERIFY (r.details.contains (QStringLiteral ("Unable to open COM5")));
    QVERIFY (!r.details.endsWith (QStringLiteral ("IO error")));
    QVERIFY (!r.details.contains (QStringLiteral ("\n\n")));
  }

  void timeoutPhraseFromCode ()
  {
    auto const r = splitHamlibError (5, QStringLiteral ("newcat_get_cmd: timeout\nCommunication timed out"));
    QCOMPARE (r.phrase, QStringLiteral ("Communication timed out"));
    QCOMPARE (r.details, QStringLiteral ("newcat_get_cmd: timeout"));
  }

  void oldHamlibPutsThePhraseFirst ()
  {
    auto const r = splitHamlibError (-9, QStringLiteral ("Command rejected by the rig\nnewcat_set_cmd: ?;"));
    QCOMPARE (r.phrase, QStringLiteral ("Command rejected by the rig"));
    QCOMPARE (r.details, QStringLiteral ("newcat_set_cmd: ?;"));
  }

  void onlyThePhrase ()
  {
    auto const r = splitHamlibError (-1, QStringLiteral ("Invalid parameter"));
    QCOMPARE (r.phrase, QStringLiteral ("Invalid parameter"));
    QVERIFY (r.details.isEmpty ());
  }

  void unknownCodeUsesTheLastLine ()
  {
    auto const r = splitHamlibError (-77, QStringLiteral ("riga di debug\nSomething new\n"));
    QCOMPARE (r.phrase, QStringLiteral ("Something new"));
    QCOMPARE (r.details, QStringLiteral ("riga di debug"));
    QCOMPARE (splitHamlibError (-77, QString {}).phrase, QStringLiteral ("Hamlib error -77"));
  }

  void tableMatchesHamlib ()
  {
    QCOMPARE (hamlibErrorPhrase (0), QStringLiteral ("Command completed successfully"));
    QCOMPARE (hamlibErrorPhrase (-20), QStringLiteral ("Rig is not powered on"));
    QCOMPARE (hamlibErrorPhrase (22), QStringLiteral ("Access denied"));
    QVERIFY (hamlibErrorPhrase (23).isEmpty ());
  }

  // il registro di IK0LYL (17/12 15:22:50 UTC): la frase vera era «Access denied», COM4 ancora tenuta dalla copia appesa
  void ik0lylLogPortStillOpen ()
  {
    QString const full = QStringLiteral (
      "rig_set_conf: ptt_share='1'\n"
      "rig_token_lookup called for no_xchg\n"
      "rig_confparam_lookup called for no_xchg and not found\n"
      "*1:rig.c(1762):rig_close entered\n"
      "*1:rig.c(1773):rig_close returning(-1) Invalid parameter\n"
      "rig_set_conf: client='WSJTX'\n"
      "frontend_set_conf: Client claims to be WSJTX\n"
      "rig.c(1051):rig_open entered\n"
      "serial_open: serial port COM4 is already open\n"
      "rig.c(1284):rig_open returning2(-22) Access denied\n"
      "Access denied\n");
    auto const r = splitHamlibError (-22, full);   // -RIG_EACCESS
    QCOMPARE (r.phrase, QStringLiteral ("Access denied"));
    QVERIFY (r.details.contains (QStringLiteral ("COM4 is already open")));
    QVERIFY (r.details.endsWith (QStringLiteral ("returning2(-22) Access denied")));
  }

  // voce 479: il ping al thread della radio
  void catWatchQuietWithoutRadio ()
  {
    ThreadWatch w;
    QCOMPARE (w.tick (1000, false), ThreadWatch::Tick::Nothing);
    QCOMPARE (w.tick (100000, false), ThreadWatch::Tick::Nothing);
    QVERIFY (!w.stuck ());
  }

  void catWatchPingAnswered ()
  {
    ThreadWatch w;
    QCOMPARE (w.tick (5000, true), ThreadWatch::Tick::SendPing);
    QCOMPARE (w.tick (10000, true), ThreadWatch::Tick::Nothing);   // un ping alla volta
    QVERIFY (!w.pong (10020));
    QCOMPARE (w.lastDelayMs (), qint64 (5020));
    QCOMPARE (w.tick (15000, true), ThreadWatch::Tick::SendPing);
  }

  void catWatchStuckOnceThenBack ()
  {
    ThreadWatch w;
    QCOMPARE (w.tick (5000, true), ThreadWatch::Tick::SendPing);
    QCOMPARE (w.tick (5000 + ThreadWatch::kStuckMs - 1, true), ThreadWatch::Tick::Nothing);
    QCOMPARE (w.tick (5000 + ThreadWatch::kStuckMs, true), ThreadWatch::Tick::Stuck);
    QVERIFY (w.stuck ());
    QCOMPARE (w.tick (500000, true), ThreadWatch::Tick::Nothing);   // l'avviso una volta sola
    QCOMPARE (w.tick (600000, false), ThreadWatch::Tick::Nothing);  // anche a radio chiusa resta fermo
    QVERIFY (w.pong (700000));                                      // ripartito: lo si dice
    QVERIFY (!w.stuck ());
    QCOMPARE (w.tick (705000, true), ThreadWatch::Tick::SendPing);
  }

  void catWatchClockAtZero ()
  {
    ThreadWatch w;   // il primo ping all'istante 0 non deve sembrare «nessun ping in viaggio»
    QCOMPARE (w.tick (0, true), ThreadWatch::Tick::SendPing);
    QCOMPARE (w.tick (2000, true), ThreadWatch::Tick::Nothing);
    QVERIFY (w.waitingMs (2000) > 0);
  }

  void detailsKeepTheEnd ()
  {
    setLastHamlibDetails (QString (9000, QLatin1Char ('a')) + QStringLiteral ("FINE"));
    auto const d = lastHamlibDetails ();
    QCOMPARE (d.size (), 8000);
    QVERIFY (d.endsWith (QStringLiteral ("FINE")));
    setLastHamlibDetails ({});
    QVERIFY (lastHamlibDetails ().isEmpty ());
  }
};

QTEST_GUILESS_MAIN (TestNbmHamlibError);

#include "test_nbm_hamlib_error.moc"
