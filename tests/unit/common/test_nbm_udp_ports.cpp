// IC8TEM-Claude (18/12, voce 495, IC8TEM: «popup con richiesta nuove porte o ricerca altre»): porte UDP di piu' NBMODES
#include <QtTest>
#include "widgets/NbmUdpPorts.hpp"

using namespace nbm::udpports;

class TestNbmUdpPorts : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void sameHostSamePortClashes ()
  {
    Use const a {Role::Server, QStringLiteral ("127.0.0.1"), 2237};
    QVERIFY (clash (a, Use {Role::Server, QStringLiteral ("localhost"), 2237}));
    QVERIFY (clash (a, Use {Role::Server, QStringLiteral (""), 2237}));
    QVERIFY (clash (a, Use {Role::N1mm, QStringLiteral ("::1"), 2237}));   // N1MM di un'altra copia sulla stessa porta
    QVERIFY (!clash (a, Use {Role::Server, QStringLiteral ("127.0.0.1"), 2238}));
    QVERIFY (!clash (a, Use {Role::Server, QStringLiteral ("192.168.1.20"), 2237}));   // altro PC
  }

  void multicastIsNotAClash ()
  {
    Use const m {Role::Server, QStringLiteral ("224.0.0.1"), 2237};
    QVERIFY (!clash (m, m));
    QVERIFY (!clash (Use {Role::Server, QStringLiteral ("239.255.0.1"), 2237},
                     Use {Role::Server, QStringLiteral ("239.255.0.1"), 2237}));
  }

  void suggestsTheNextFreePort ()
  {
    Use const mine {Role::Server, QStringLiteral ("127.0.0.1"), 2237};
    QList<Use> const others {{Role::Server, QStringLiteral ("127.0.0.1"), 2237},
                             {Role::Server, QStringLiteral ("127.0.0.1"), 2238},
                             {Role::N1mm, QStringLiteral ("127.0.0.1"), 2333}};
    QCOMPARE (firstClash (mine, others), 0);
    QCOMPARE (suggest (mine, others), quint16 (2239));
    QCOMPARE (suggest (mine, others, {2239}), quint16 (2240));   // la 2239 e' gia' la mia porta N1MM
    Use const top {Role::Server, QStringLiteral ("127.0.0.1"), 65535};
    QCOMPARE (suggest (top, {top}), quint16 (1024));              // oltre 65535 si riparte da 1024
  }

  void fileRoundTrip ()
  {
    QList<Use> const uses {{Role::Server, QStringLiteral ("127.0.0.1"), 2237}, {Role::N1mm, QStringLiteral (""), 2333}};
    QString name;
    auto const back = parse (serialize (QStringLiteral ("NBMODES-IC8TEM - IC9700"), uses), &name);
    QCOMPARE (name, QStringLiteral ("NBMODES-IC8TEM - IC9700"));
    QCOMPARE (back.size (), 2);
    QVERIFY (back.at (0).role == Role::Server);
    QCOMPARE (back.at (0).port, quint16 (2237));
    QVERIFY (back.at (1).role == Role::N1mm);
    QCOMPARE (back.at (1).host, QStringLiteral ("127.0.0.1"));   // vuoto = questo PC
    // righe rovinate: ignorate
    QCOMPARE (parse (QStringLiteral ("server 127.0.0.1\nxyz 1 2\nserver h 0\nserver h 70000\nn1mm h 2333\n")).size (), 1);
  }

  void fileKeyPerInstance ()
  {
    QCOMPARE (fileKey (QStringLiteral ("NBMODES-IC8TEM")), QStringLiteral ("NBMODES-IC8TEM"));
    QCOMPARE (fileKey (QStringLiteral ("NBMODES-IC8TEM - IC9700")), QStringLiteral ("NBMODES-IC8TEM_-_IC9700"));
    QCOMPARE (fileKey (QStringLiteral ("NBMODES-IC8TEM - a/b:c")), QStringLiteral ("NBMODES-IC8TEM_-_a_b_c"));
    QCOMPARE (fileKey (QString {}), QStringLiteral ("nbmodes"));
  }
};

QTEST_GUILESS_MAIN (TestNbmUdpPorts)
#include "test_nbm_udp_ports.moc"
