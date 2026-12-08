// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, bozzetto KST approvato): righe vere di ON4KST (schermata di IC8TEM, 8/12) -> messaggi, utenti,
// inviti da nascondere.
#include <QtTest>
#include "widgets/NbmKstChat.hpp"

class TestNbmKstParse : public QObject
{
  Q_OBJECT
private slots:
  void messageWithName ()
  {
    nbm::KstMessage m;
    QVERIFY (nbm::parseKstMessage ("1056 IC8TEM  Costy> 105515 -3 10.6 1488 &  CQ DM5KM JO43      DL", m));
    QCOMPARE (m.from, QString {"IC8TEM"});
    QCOMPARE (m.name, QString {"Costy"});
    QVERIFY (m.to.isEmpty ());
    QVERIFY (m.text.startsWith ("105515"));
    QCOMPARE (m.utc.time ().hour (), 10);
    QCOMPARE (m.utc.time ().minute (), 56);
  }
  void directedMessage ()
  {
    nbm::KstMessage m;
    QVERIFY (nbm::parseKstMessage ("1056Z DM5KM Klaus> (IC8TEM) pse sked 50.280 now", m));
    QCOMPARE (m.from, QString {"DM5KM"});
    QCOMPARE (m.to, QString {"IC8TEM"});
    QCOMPARE (m.text, QString {"pse sked 50.280 now"});
  }
  void oldForms ()
  {
    nbm::KstMessage m;
    QVERIFY (nbm::parseKstMessage ("IK7XYZ: hello", m));
    QCOMPARE (m.from, QString {"IK7XYZ"});
    QCOMPARE (m.text, QString {"hello"});
    QVERIFY (nbm::parseKstMessage ("1421 IK7XYZ Ciao a tutti", m));
    QCOMPARE (m.from, QString {"IK7XYZ"});
  }
  void promptAndService ()
  {
    QVERIFY (nbm::isKstPrompt ("1056 IC8TEM  50/70 MHz chat>"));
    QVERIFY (!nbm::isKstPrompt ("1056 IC8TEM  Costy> 50280:"));
    nbm::KstMessage m;
    QVERIFY (!nbm::parseKstMessage ("50/70 MHz.............1", m));
    QVERIFY (!nbm::parseKstMessage ("Your choice           :", m));
  }
  void users ()
  {
    nbm::KstUser u;
    QVERIFY (nbm::parseKstUser ("(G4RGK)          IO91NO Dave", u));
    QCOMPARE (u.call, QString {"G4RGK"});
    QCOMPARE (u.grid, QString {"IO91NO"});
    QCOMPARE (u.name, QString {"Dave"});
    QVERIFY (u.away);
    QVERIFY (nbm::parseKstUser ("PA2RU            JO32LT René", u));
    QVERIFY (!u.away);
    QVERIFY (!nbm::parseKstUser ("1056 IC8TEM  Costy> JN70 test", u));
  }
};

QTEST_MAIN (TestNbmKstParse)
#include "test_nbm_kst_parse.moc"
