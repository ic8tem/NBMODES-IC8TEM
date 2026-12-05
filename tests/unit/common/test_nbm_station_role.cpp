// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (5/12, T4): ruolo della stazione (CQ/TEST/UP/QSO) dai messaggi FT8/FT4 e regola dei
// 10 minuti presa da VKVSkimmer, con messaggi finti (niente decoder, radio o rete).
#include "widgets/NbmStationRole.hpp"

#include <QtTest>

using namespace nbm;

Q_DECLARE_METATYPE (nbm::StationRole)

class TestNbmStationRole : public QObject
{
  Q_OBJECT

private slots:
  void roleOfMessage_data ()
  {
    QTest::addColumn<QString> ("message");
    QTest::addColumn<StationRole> ("role");
    QTest::newRow ("cq") << "CQ K1ABC FN42" << StationRole::Cq;
    QTest::newRow ("cq dx") << "CQ DX K1ABC FN42" << StationRole::Cq;
    QTest::newRow ("cq pota") << "CQ POTA K1ABC" << StationRole::Cq;
    QTest::newRow ("qrz") << "QRZ K1ABC" << StationRole::Cq;
    QTest::newRow ("de") << "DE K1ABC FN42" << StationRole::Cq;
    QTest::newRow ("cq test") << "CQ TEST K1ABC FN42" << StationRole::Test;
    QTest::newRow ("cq ww") << "CQ WW K1ABC FN42" << StationRole::Test;
    QTest::newRow ("cq ru") << "CQ RU K1ABC FN42" << StationRole::Test;
    QTest::newRow ("cq fd") << "cq fd k1abc fn42" << StationRole::Test;
    QTest::newRow ("cq 290") << "CQ 290 K1ABC FN42" << StationRole::Up;
    QTest::newRow ("cq con 2 cifre") << "CQ 29 K1ABC" << StationRole::Cq;
    QTest::newRow ("risposta") << "K1ABC W9XYZ EN52" << StationRole::Qso;
    QTest::newRow ("rapporto") << "K1ABC W9XYZ R-12" << StationRole::Qso;
    QTest::newRow ("rr73") << "K1ABC W9XYZ RR73" << StationRole::Qso;
    QTest::newRow ("fox") << "K1ABC RR73; W9XYZ <KH7Z> -08" << StationRole::None;
    QTest::newRow ("vuoto") << "  " << StationRole::None;
    QTest::newRow ("una parola") << "TNX" << StationRole::None;
  }

  void roleOfMessage ()
  {
    QFETCH (QString, message);
    QFETCH (StationRole, role);
    QCOMPARE (nbm::roleOfMessage (message), role);
  }

  void texts ()
  {
    QCOMPARE (roleText (StationRole::Cq), QString {"CQ"});
    QCOMPARE (roleText (StationRole::Test), QString {"TEST"});
    QCOMPARE (roleText (StationRole::Up), QString {"UP"});
    QCOMPARE (roleText (StationRole::Qso), QString {"QSO"});
    QVERIFY (roleText (StationRole::None).isEmpty ());
    QVERIFY (isCalling (StationRole::Up));
    QVERIFY (!isCalling (StationRole::Qso));
  }

  // chi ha chiamato CQ resta «CQ» per 10 minuti anche mentre fa i QSO; poi torna al ruolo dell'ultimo messaggio
  void callingStaysTenMinutes ()
  {
    StationRoleTracker t;
    qint64 const t0 = 1000000;
    QCOMPARE (t.heard ("K1ABC|20m", StationRole::Cq, t0), StationRole::Cq);
    QCOMPARE (t.heard ("K1ABC|20m", StationRole::Qso, t0 + 15000), StationRole::Cq);
    QCOMPARE (t.roleOf ("K1ABC|20m", t0 + 10 * 60 * 1000), StationRole::Cq);
    QCOMPARE (t.roleOf ("K1ABC|20m", t0 + 10 * 60 * 1000 + 1), StationRole::Qso);
    // un nuovo CQ (contest) riapre i 10 minuti con il ruolo piu' recente
    QCOMPARE (t.heard ("K1ABC|20m", StationRole::Test, t0 + 11 * 60 * 1000), StationRole::Test);
    // messaggio senza ruolo: resta quello di prima
    QCOMPARE (t.heard ("K1ABC|20m", StationRole::None, t0 + 11 * 60 * 1000 + 1), StationRole::Test);
  }

  // per banda: chi chiama su 20 m non e' «CQ» su 17 m
  void perBandAndAnswerOnly ()
  {
    StationRoleTracker t;
    t.heard ("K1ABC|20m", StationRole::Cq, 0);
    QCOMPARE (t.heard ("K1ABC|17m", StationRole::Qso, 1000), StationRole::Qso);
    QCOMPARE (t.heard ("W9XYZ|20m", StationRole::Qso, 2000), StationRole::Qso);
    QCOMPARE (t.roleOf ("NOBODY|20m", 2000), StationRole::None);
    QCOMPARE (t.heard ("NOBODY|20m", StationRole::None, 3000), StationRole::None);
    QCOMPARE (t.size (), 3);
  }

  // memoria limitata: oltre 2000 stazioni si tolgono quelle non sentite da piu' di 10 minuti
  void prunesOldStations ()
  {
    StationRoleTracker t;
    for (int i = 0; i < StationRoleTracker::PruneAbove; ++i) t.heard (QString {"OLD%1|20m"}.arg (i), StationRole::Qso, 0);
    QCOMPARE (t.size (), StationRoleTracker::PruneAbove);
    qint64 const later = StationRoleTracker::CallingValidMs + 1;
    t.heard ("NEW1|20m", StationRole::Cq, later);
    QCOMPARE (t.size (), 1);
    QCOMPARE (t.roleOf ("NEW1|20m", later), StationRole::Cq);
  }

  // con piu' di 2000 stazioni recenti (contest) la pulizia gira al massimo una volta al minuto
  void pruneAtMostOncePerMinute ()
  {
    StationRoleTracker t;
    for (int i = 0; i < StationRoleTracker::PruneAbove; ++i) t.heard (QString {"OLD%1|20m"}.arg (i), StationRole::Qso, 0);
    qint64 const later = StationRoleTracker::CallingValidMs + 1;
    for (int i = 0; i <= StationRoleTracker::PruneAbove; ++i) t.heard (QString {"NEW%1|20m"}.arg (i), StationRole::Qso, later);
    QCOMPARE (t.size (), StationRoleTracker::PruneAbove + 1);      // vecchie tolte alla prima, poi nessuna pulizia
    t.heard ("LATE|20m", StationRole::Cq, later + 30000);
    QCOMPARE (t.size (), StationRoleTracker::PruneAbove + 2);      // meno di un minuto: niente pulizia
  }
};

QTEST_GUILESS_MAIN (TestNbmStationRole)
#include "test_nbm_station_role.moc"
