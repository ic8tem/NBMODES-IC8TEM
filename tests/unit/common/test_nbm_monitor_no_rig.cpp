// IC8TEM-Claude (22/12, voce 572, IK0NHT): Monitor acceso anche se la radio non risponde all'avvio
#include <QtTest>
#include "widgets/NbmMonitorNoRig.hpp"

using nbm::monitornorig::Flag;
using nbm::monitornorig::Inputs;
using nbm::monitornorig::Refusal;
using nbm::monitornorig::canStart;
using nbm::monitornorig::refusal;
using nbm::monitornorig::text;

class TestNbmMonitorNoRig : public QObject
{
  Q_OBJECT
private:
  // radio vera che non ha mai risposto, in FT8, con tutto il resto fermo
  static Inputs good ()
  {
    Inputs in;
    in.realRig = true;
    in.mode = QStringLiteral ("FT8");
    return in;
  }

  // aggiunge a «in» il motivo di rifiuto «r»
  static void spoil (Inputs& in, Refusal r)
  {
    switch (r)
      {
      case Refusal::None: break;
      case Refusal::NoRig: in.realRig = false; break;
      case Refusal::WasOnline: in.everOnline = true; break;
      case Refusal::AlreadyOn: in.monitoring = true; break;
      case Refusal::OffAtStartup: in.monitorOffAtStartup = true; break;
      case Refusal::TciAudio: in.tciAudio = true; break;
      case Refusal::Mode: in.mode = QStringLiteral ("Echo"); break;
      case Refusal::Wav: in.wavBusy = true; break;
      case Refusal::Tx: in.txBusy = true; break;
      case Refusal::Closing: in.closing = true; break;
      case Refusal::Done: in.done = true; break;
      }
  }

private Q_SLOTS:
  void eachReasonAlone_data ()
  {
    QTest::addColumn<int> ("reason");
    QTest::newRow ("caso buono") << int (Refusal::None);
    QTest::newRow ("nessuna radio") << int (Refusal::NoRig);
    QTest::newRow ("gia' collegata") << int (Refusal::WasOnline);
    QTest::newRow ("gia' acceso") << int (Refusal::AlreadyOn);
    QTest::newRow ("spento all'avvio") << int (Refusal::OffAtStartup);
    QTest::newRow ("audio TCI") << int (Refusal::TciAudio);
    QTest::newRow ("modo") << int (Refusal::Mode);
    QTest::newRow ("WAV") << int (Refusal::Wav);
    QTest::newRow ("TX") << int (Refusal::Tx);
    QTest::newRow ("in chiusura") << int (Refusal::Closing);
    QTest::newRow ("gia' fatto") << int (Refusal::Done);
  }

  void eachReasonAlone ()
  {
    QFETCH (int, reason);
    auto in = good ();
    spoil (in, Refusal (reason));
    QCOMPARE (int (refusal (in)), reason);
    QCOMPARE (canStart (in), int (Refusal::None) == reason);
  }

  void modes_data ()
  {
    QTest::addColumn<QString> ("mode");
    QTest::addColumn<bool> ("allowed");
    for (auto const * m : {"FT8", "FT4", "Q65", "JT65", "MSK144", "WSPR", "FST4W", "JTTY"})
      QTest::newRow (m) << QString::fromLatin1 (m) << true;
    QTest::newRow ("Echo") << QStringLiteral ("Echo") << false;
    QTest::newRow ("FreqCal") << QStringLiteral ("FreqCal") << false;
  }

  void modes ()
  {
    QFETCH (QString, mode);
    QFETCH (bool, allowed);
    auto in = good ();
    in.mode = mode;
    QCOMPARE (canStart (in), allowed);
  }

  // con due motivi insieme vale quello che viene prima nell'elenco
  void theFirstReasonWins ()
  {
    for (int a = int (Refusal::NoRig); a <= int (Refusal::Done); ++a)
      for (int b = a + 1; b <= int (Refusal::Done); ++b)
        {
          auto in = good ();
          spoil (in, Refusal (b));
          spoil (in, Refusal (a));
          QCOMPARE (int (refusal (in)), a);
        }
  }

  void nothingKnownMeansNo ()
  {
    QCOMPARE (int (refusal (Inputs {})), int (Refusal::NoRig));
  }

  void everyReasonHasItsText ()
  {
    QSet<QByteArray> seen;
    for (int i = 0; i <= int (Refusal::Done); ++i)
      {
        QByteArray const t {text (Refusal (i))};
        QVERIFY (!t.isEmpty () && t != "?");
        QVERIFY2 (!seen.contains (t), t.constData ());
        seen << t;
      }
  }

  void aNewFlagChangesNothing ()
  {
    Flag f;
    QVERIFY (!f.active ());
    QVERIFY (!f.done ());
    QVERIFY (f.forRig (true));
    QVERIFY (!f.forRig (false));
  }

  // acceso senza radio: per la radio vale spento finche' non risponde
  void rigCommandsWaitForTheRig ()
  {
    Flag f;
    f.start ();
    QVERIFY (f.active ());
    QVERIFY (!f.forRig (true));
    QVERIFY (!f.forRig (false));
    f.rigOnline ();
    QVERIFY (!f.active ());
    QVERIFY (f.forRig (true));
    QVERIFY (!f.forRig (false));
    f.rigOnline ();                      // gli stati seguenti della radio non cambiano piu' nulla
    QVERIFY (f.forRig (true));
  }

  void onlyOncePerSession ()
  {
    Flag f;
    auto in = good ();
    QVERIFY (canStart (in));
    f.start ();
    in.done = f.done ();
    QCOMPARE (int (refusal (in)), int (Refusal::Done));
    f.rigOnline ();
    QVERIFY (f.done ());
  }

  // l'operatore spegne: niente bandierina, e il programma non riaccende da solo
  void operatorTurnsItOff ()
  {
    Flag f;
    f.start ();
    f.operatorActed (false);
    QVERIFY (!f.active ());
    QVERIFY (!f.forRig (false));
    auto in = good ();
    in.done = f.done ();
    QCOMPARE (int (refusal (in)), int (Refusal::Done));
  }

  // il clic lascia il Monitor acceso: la frequenza della radio non l'ha ancora letta nessuno, i comandi restano fermi
  void operatorKeepsItOn ()
  {
    Flag f;
    f.start ();
    f.operatorActed (true);
    QVERIFY (f.active ());
    QVERIFY (!f.forRig (true));
    f.rigOnline ();
    QVERIFY (f.forRig (true));
  }

  // clic prima dell'accensione automatica: non si accende piu' da solo, e il Monitor acceso a mano vale come prima
  void operatorComesFirst ()
  {
    for (bool on : {false, true})
      {
        Flag f;
        f.operatorActed (on);
        QVERIFY (f.done ());
        QVERIFY (!f.active ());
        QCOMPARE (f.forRig (on), on);
      }
  }

  // voce 591: Monitor alla risposta della radio. Senza clic decide «Monitor spento all'avvio», come prima
  void settingsDecideWithoutAClick ()
  {
    Flag f;
    for (bool now : {false, true}) for (bool settings : {false, true}) QCOMPARE (f.atConnection (now, settings), settings);
    f.start ();                          // acceso dal programma, non dall'operatore
    QVERIFY (f.atConnection (true, true));
    QVERIFY (f.atConnection (false, true));   // fermato dal programma (guasto del CAT): torna acceso
  }

  void operatorChoiceSurvivesTheConnection ()
  {
    Flag f;
    f.start ();
    f.operatorActed (false);             // spento a mano: non si riaccende da solo
    QVERIFY (!f.atConnection (false, true));
    QVERIFY (f.atConnection (true, true));    // riacceso intanto da Tune: non si spegne
    f.operatorActed (true);              // acceso a mano: resta acceso anche con «Monitor spento all'avvio»
    QVERIFY (f.atConnection (true, false));
    QVERIFY (f.atConnection (false, false));  // fermato dal programma
  }

  // voce 591: frequenza scelta durante un tentativo: tenuta da parte finche' la radio non risponde
  void chosenFrequencyIsKept ()
  {
    Flag f;
    QVERIFY (!f.keepsChosenFrequency (false));
    f.start ();
    QVERIFY (f.keepsChosenFrequency (false));
    QVERIFY (!f.keepsChosenFrequency (true));
    f.rigOnline ();
    QVERIFY (!f.keepsChosenFrequency (false));
  }
};

QTEST_APPLESS_MAIN (TestNbmMonitorNoRig)
#include "test_nbm_monitor_no_rig.moc"
