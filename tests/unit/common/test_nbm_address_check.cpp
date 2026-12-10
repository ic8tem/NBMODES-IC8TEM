// IC8TEM-Claude (9/12, voce 105): controllo degli indirizzi di rete (NbmAddressCheck.hpp)
#include <QtTest>

#include "NbmAddressCheck.hpp"

using nbm::address::Field;
using nbm::address::Problem;

Q_DECLARE_METATYPE (nbm::address::Field)
Q_DECLARE_METATYPE (nbm::address::Problem)

class TestNbmAddressCheck final : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void ports_data ()
  {
    QTest::addColumn<QString> ("text");
    QTest::addColumn<int> ("port");   // -1 = rifiutata
    QTest::newRow ("1") << "1" << 1;
    QTest::newRow ("2237") << "2237" << 2237;
    QTest::newRow ("65535") << "65535" << 65535;
    QTest::newRow ("0") << "0" << -1;
    QTest::newRow ("65536") << "65536" << -1;
    QTest::newRow ("999999") << "999999" << -1;
    QTest::newRow ("meno") << "-1" << -1;
    QTest::newRow ("piu") << "+80" << -1;
    QTest::newRow ("lettere") << "7a00" << -1;
    QTest::newRow ("vuota") << "" << -1;
  }

  void ports ()
  {
    QFETCH (QString, text);
    QFETCH (int, port);
    quint16 got {0};
    QCOMPARE (nbm::address::parsePort (text, &got), port >= 0);
    if (port >= 0) QCOMPARE (int (got), port);
  }

  void multicast_ranges ()
  {
    for (auto a : {"224.0.0.1", "239.255.255.255", "232.1.2.3", "ff02::1", "ff15::abcd"})
      QVERIFY2 (nbm::address::isMulticast (QHostAddress {a}), a);
    for (auto a : {"223.255.255.255", "240.0.0.1", "127.0.0.1", "fe80::1", "fec0::1", "::1"})
      QVERIFY2 (!nbm::address::isMulticast (QHostAddress {a}), a);
  }

  void addresses_data ()
  {
    QTest::addColumn<Field> ("field");
    QTest::addColumn<QString> ("text");
    QTest::addColumn<Problem> ("problem");

    auto row = [] (char const * name, Field f, char const * text, Problem p) {
      QTest::newRow (name) << f << QString::fromUtf8 (text) << p;
    };
    auto const U = Field::Udp;
    row ("udp vuoto", U, "", Problem::None);
    row ("udp ipv4", U, "127.0.0.1", Problem::None);
    row ("udp ipv4 spazi", U, "  192.168.1.2 ", Problem::None);
    row ("udp ipv4 256", U, "192.168.1.256", Problem::BadIpv4);
    row ("udp ipv4 corto", U, "192.168.1", Problem::BadIpv4);
    row ("udp ipv4 punto", U, "192.168..1", Problem::BadIpv4);
    row ("udp ipv4 virgole", U, "192,168,1,1", Problem::BadHost);
    row ("udp ipv6", U, "::1", Problem::None);
    row ("udp ipv6 lungo", U, "2001:db8:0:0:0:0:0:1", Problem::None);
    row ("udp ipv6 mappato", U, "::ffff:192.168.1.2", Problem::None);
    row ("udp ipv6 rotto", U, "2001:db8::zz", Problem::BadIpv6);
    row ("udp quadre", U, "[::1]", Problem::NoBrackets);
    row ("udp con porta", U, "127.0.0.1:2237", Problem::PortHere);
    row ("udp nome", U, "localhost", Problem::None);
    row ("udp nome dns", U, "companion.example.org", Problem::None);
    row ("udp nome punto", U, "report.example.org.", Problem::None);
    row ("udp nome windows", U, "PC_stazione-2", Problem::None);
    row ("udp nome spazio", U, "il mio pc", Problem::BadHost);
    row ("udp nome trattino", U, "-pc", Problem::BadHost);
    row ("udp nome numero finale", U, "pc.12", Problem::BadHost);
    row ("udp url", U, "http://pc", Problem::BadHost);
    row ("udp multicast", U, "239.255.0.1", Problem::None);
    row ("udp multicast 224", U, "224.0.0.1", Problem::None);
    row ("udp multicast v6", U, "ff02::1", Problem::None);
    row ("udp multicast ambiguo", U, "239.128.0.1", Problem::MacAmbiguous);
    row ("udp zero", U, "0.0.0.0", Problem::Unusable);
    row ("udp broadcast", U, "255.255.255.255", Problem::Unusable);

    auto const A = Field::Adif;
    row ("adif ipv4", A, "127.0.0.1", Problem::None);
    row ("adif ipv6", A, "::1", Problem::None);
    row ("adif nome", A, "localhost", Problem::NeedsIp);
    row ("adif con porta", A, "127.0.0.1:2333", Problem::PortHere);
    row ("adif zero", A, "::", Problem::Unusable);

    auto const C = Field::Cat;
    row ("cat vuoto", C, "", Problem::None);
    row ("cat host porta", C, "localhost:4532", Problem::None);
    row ("cat solo host", C, "192.168.1.5", Problem::None);
    row ("cat solo porta", C, ":4532", Problem::None);
    row ("cat ipv6 quadre", C, "[::1]:4532", Problem::None);
    row ("cat ipv6 senza porta", C, "[fe80::1]", Problem::None);
    row ("cat ipv6 nudo", C, "::1", Problem::Brackets);
    row ("cat quadre aperte", C, "[::1:4532", Problem::Brackets);
    row ("cat quadre coda", C, "[::1]4532", Problem::Brackets);
    row ("cat quadre ipv4", C, "[127.0.0.1]:4532", Problem::BadIpv6);
    row ("cat porta 0", C, "localhost:0", Problem::BadPort);
    row ("cat porta 70000", C, "localhost:70000", Problem::BadPort);
    row ("cat porta vuota", C, "localhost:", Problem::BadPort);
    row ("cat porta lettere", C, "localhost:rig", Problem::BadPort);
    row ("cat multicast", C, "239.255.0.1:4532", Problem::MulticastHere);
    row ("cat multicast v6", C, "[ff02::1]:4532", Problem::MulticastHere);
    row ("cat ipv4 sbagliato", C, "300.1.1.1:4532", Problem::BadIpv4);

    auto const T = Field::Tci;
    row ("tci vuoto", T, "", Problem::None);
    row ("tci di serie", T, "localhost:40001", Problem::None);
    row ("tci rx2", T, "localhost:50001#2", Problem::None);
    row ("tci solo rx", T, "#2", Problem::None);
    row ("tci rx zero", T, "localhost:40001#0", Problem::BadReceiver);
    row ("tci rx lettere", T, "localhost:40001#due", Problem::BadReceiver);
    row ("tci porta", T, "localhost:400011", Problem::BadPort);

    auto const D = Field::Cluster;
    row ("cluster vuoto", D, "", Problem::None);
    row ("cluster host porta", D, "dxspider.example.net:7300", Problem::None);
    row ("cluster solo host", D, "dxspider.example.net", Problem::None);
    row ("cluster ipv6", D, "[2001:db8::1]:7300", Problem::None);
    row ("cluster solo porta", D, ":7300", Problem::NoHost);
    row ("cluster spazio", D, "dxspider example 7300", Problem::BadHost);
    row ("cluster porta", D, "dxspider.example.net:73000", Problem::BadPort);

    auto const K = Field::Kst;
    row ("kst di serie", K, "www.on4kst.info:23000", Problem::None);
    row ("kst multicast", K, "224.1.1.1:23000", Problem::MulticastHere);
    row ("kst doppi punti", K, "www.on4kst.info::23000", Problem::BadHost);
  }

  void addresses ()
  {
    QFETCH (Field, field);
    QFETCH (QString, text);
    QFETCH (Problem, problem);
    auto const r = nbm::address::check (text, field);
    QCOMPARE (int (r.problem), int (problem));
    QCOMPARE (nbm::address::message (r.problem).isEmpty (), Problem::None == problem);
  }

  void split_for_connection_data ()
  {
    QTest::addColumn<QString> ("text");
    QTest::addColumn<QString> ("host");
    QTest::addColumn<int> ("port");
    QTest::newRow ("normale") << "dxspider.example.net:8000" << "dxspider.example.net" << 8000;
    QTest::newRow ("senza porta") << " dxspider.example.net " << "dxspider.example.net" << 7300;
    QTest::newRow ("ipv6") << "[2001:db8::1]:8000" << "2001:db8::1" << 8000;
    QTest::newRow ("ipv6 senza porta") << "[::1]" << "::1" << 7300;
    QTest::newRow ("porta sbagliata") << "pc:abc" << "pc" << 0;
    QTest::newRow ("vuoto") << "" << "" << 7300;
  }

  void split_for_connection ()
  {
    QFETCH (QString, text);
    QFETCH (QString, host);
    QFETCH (int, port);
    QString h;
    quint16 p {1};
    nbm::address::splitHostPort (text, 7300, &h, &p);
    QCOMPARE (h, host);
    QCOMPARE (int (p), port);
  }

  // le parti che i programmi di rete usano per collegarsi
  void host_and_port ()
  {
    auto r = nbm::address::check (" [2001:db8::1]:7300 ", Field::Cluster);
    QCOMPARE (r.host, QString {"2001:db8::1"});
    QCOMPARE (int (r.port), 7300);
    r = nbm::address::check ("www.on4kst.info", Field::Kst);
    QCOMPARE (r.host, QString {"www.on4kst.info"});
    QCOMPARE (int (r.port), 0);
  }
};

QTEST_GUILESS_MAIN (TestNbmAddressCheck)
#include "test_nbm_address_check.moc"
