// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM: gruppi di bande, prefisso WPX, CQ diretti, risposta PSKReporter.
#include <QtTest>

#include "logbook/BandGroups.hpp"
#include "logbook/DirectedCq.hpp"
#include "logbook/NbmLists.hpp"
#include "models/DecodeHighlightingModel.hpp"
#include "widgets/NbmPskHeard.hpp"
#include "widgets/NbmWspr.hpp"
#include "widgets/NbmRigServer.hpp"
#include "logbook/NbmFilters.hpp"
#include "widgets/NbmCluster.hpp"
#include "widgets/NbmMshvImport.hpp"
#include "widgets/NbmAircraft.hpp"
#include "widgets/NbmFalseDecode.hpp"
#include "lib/nbm_mscleaner.hpp"
#include "lib/nbm_iqchan.hpp"
#include <random>
#include <QTemporaryDir>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <random>
#include "nbm_ftdrift.hpp"
#include "models/Bands.hpp"
#include "models/StationList.hpp"

#include "widgets/itoneAndicw.h"
// Simboli normalmente di MainWindow, richiesti dal trasmettitore TCI dentro wsjt_qt (link statico su Windows)
int volatile itone[MAX_NUM_SYMBOLS] {};
float gran () {return 0;}

class TestNbmColors : public QObject
{
  Q_OBJECT
private slots:
  void n2DoubtfulDecodes ()
  {
    // N2: casi che non devono mai essere giudicati dubbi, e il testo senza senso che invece lo e'
    auto p = [] (char const * m) {return nbm::n2TrueProbability (QString {"071130 -15  0.2 1500 ~  "} + m, nullptr, "IC8TEM");};
    QCOMPARE (p ("VP2V/WE9G RR73; K1ABC <VP2V/WE9G> -10"), 1.f);
    QCOMPARE (p ("IC8TEM HA230A R-05"), 1.f);           // per me: mai
    QCOMPARE (p ("DL1ABC W1AW/7 RR73"), 1.f);           // portatile
    QCOMPARE (p ("TNX 73 GL"), 1.f);                    // testo libero normale
    QVERIFY (p ("UZQ9QTK6IFP1I") < nbm::kN2Threshold);  // testo senza senso
    QCOMPARE (int (nbm::n2Features ("071130 -15  0.2 1500 ~  CQ JA2ORW PM95", nullptr).size ()), 21);
    QCOMPARE (nbm::n2TrueProbability ("riga qualsiasi", nullptr), 1.f);
  }

  // N5 (8/12, voce 24): righe dei modi MS a testo, prese dal banco (rumore con scintille e periodi simulati)
  void n5MsSuspectRule ()
  {
    auto s = [] (char const * m) {return nbm::n5MsSuspect (m, "IC8TEM", "DL5WP");};
    // false dei decoder MSHV su rumore con scintille: segnate
    QVERIFY (s ("0# V !*0 K31 ,WX!3 ESK P K ! L8B# Y3 E"));    // FSK441
    QVERIFY (s ("VVVVVVVVVVVVVVVVVVVVVVVV"));                  // JTMS
    QVERIFY (s ("EJ9EGKVJDLG1WDHG8EUX H0AF?-F96J"));           // ISCAT-A
    QVERIFY (s ("333"));                                       // ISCAT-B
    QVERIFY (s ("IZ8EDQ"));                                    // un nominativo solo, senza CQ/RRR/rapporto
    QVERIFY (s (""));
    // vere: due nominativi, oppure uno con CQ/RRR/73/rapporto, oppure un pezzo del mio nominativo o del DX
    QVERIFY (!s ("IC8TEM DL5WP 26"));
    QVERIFY (!s ("CQ IT9BDM JM78"));
    QVERIFY (!s ("IC8TEM R27 DM5KM"));
    QVERIFY (!s ("RRR TEM"));                                  // IC8TEM: in FSK441 si usa anche cosi'
    QVERIFY (!s ("26 26 TEM"));
    QVERIFY (!s ("RRR 5WP"));                                  // pezzo del DX
    QVERIFY (!s ("RRR"));                                      // messaggi brevi da soli
    QVERIFY (!s ("73"));
    QVERIFY (!s ("R27"));
    QVERIFY (!s ("RRR DL5WP"));
    QVERIFY (!s ("X1X27 DM5KM IC8TEM R27 DM5KM IC8TEM R27 DM5KM"));   // FSK441 ripetuto con un pezzo rovinato
    QVERIFY (s ("RRR TE"));                                    // pezzo troppo corto
    // IC8TEM-Claude (11/12, voce 11): righe JT6M vere del 10/12 (registro dell'operatore)
    QVERIFY (!s ("IZ8DSX RRRR RRRR"));                         // «RRRR» vale RRR
    QVERIFY (!nbm::n5MsSuspect ("TKG13R?117ZR/UDH8BQA RRRR RRRR DH8BQU", "IC8TEM", "DH8BQA"));   // DX dentro un pezzo
    QVERIFY (!s ("4YJJIC8TEM4EA3N.XYS12XAK$8X?FM IV3KKW"));    // il mio nominativo dentro un pezzo, piu' un altro
    QVERIFY (s ("4YJJIC8TEM4EA3N.XYS12XAK$8X?FM"));            // solo il mio nominativo nel pezzo: uno, senza RRR/rapporto
    QVERIFY (s ("E0 TJ1J,KNDJYAE89?GK7HDPR26"));               // spazzatura vera resta segnata
    QVERIFY (nbm::n5MsSuspect ("RRR TEM"));                    // senza il mio nominativo «TEM» non conta
    // modi
    QVERIFY (nbm::n5MsTextMode ("FSK441"));
    QVERIFY (nbm::n5MsTextMode ("JTMS"));
    QVERIFY (nbm::n5MsTextMode ("ISCAT-A"));
    QVERIFY (nbm::n5MsTextMode ("ISCAT"));
    QVERIFY (nbm::n5MsTextMode ("JT6M"));
    QVERIFY (nbm::n5MsTextMode ("FSK315"));
    QVERIFY (!nbm::n5MsTextMode ("MSK144"));
    QVERIFY (!nbm::n5MsTextMode ("MSKMS"));
    QVERIFY (!nbm::n5MsTextMode ("FT8"));
  }

  void bandGroups ()
  {
    QCOMPARE (nbm::bandGroup ("60m"), nbm::BandGroup::HF);
    QCOMPARE (nbm::bandGroup ("10m"), nbm::BandGroup::HF);
    QCOMPARE (nbm::bandGroup ("8m"), nbm::BandGroup::VHF);
    QCOMPARE (nbm::bandGroup ("4m"), nbm::BandGroup::VHF);
    QCOMPARE (nbm::bandGroup ("2m"), nbm::BandGroup::VHF);
    QCOMPARE (nbm::bandGroup ("70cm"), nbm::BandGroup::UHF);
    QCOMPARE (nbm::bandGroup ("23cm"), nbm::BandGroup::UHF);
    QCOMPARE (nbm::bandGroup ("13cm"), nbm::BandGroup::Up);
    QCOMPARE (nbm::bandGroup ("3cm"), nbm::BandGroup::Up);
    QCOMPARE (nbm::bandGroup ("630m"), nbm::BandGroup::None);
  }

  void wpx ()
  {
    QCOMPARE (nbm::wpxPrefix ("IC8TEM"), QString {"IC8"});
    QCOMPARE (nbm::wpxPrefix ("3DA0XX"), QString {"3DA0"});
    QCOMPARE (nbm::wpxPrefix ("9A1AA"), QString {"9A1"});
    QCOMPARE (nbm::wpxPrefix ("IC8TEM/P"), QString {"IC8"});
    QCOMPARE (nbm::wpxPrefix ("F/IC8TEM"), QString {"F0"});
    QCOMPARE (nbm::wpxPrefix ("W1AW/4"), QString {"W4"});
    QCOMPARE (nbm::wpxPrefix ("<IK0ABC>"), QString {"IK0"});
    QCOMPARE (nbm::wpxPrefix (""), QString {});
  }

  void directedCq ()
  {
    QCOMPARE (nbm::directedCq ("CQ EU IC8TEM JN70"), QString {"EU"});
    QCOMPARE (nbm::directedCq ("CQ DX K1ABC FN42"), QString {"DX"});
    QCOMPARE (nbm::directedCq ("CQ POTA W1AW FN31"), QString {"POTA"});
    QCOMPARE (nbm::directedCq ("CQ IC8TEM JN70"), QString {});
    QCOMPARE (nbm::directedCq ("IC8TEM K1ABC -10"), QString {});
    using C = AD1CCty::Continent;
    QVERIFY (nbm::cqIsForMe ("EU", C::EU, C::NA));
    QVERIFY (!nbm::cqIsForMe ("NA", C::EU, C::NA));
    QVERIFY (!nbm::cqIsForMe ("DX", C::EU, C::EU));
    QVERIFY (nbm::cqIsForMe ("DX", C::EU, C::NA));
    QVERIFY (nbm::cqIsForMe ("POTA", C::EU, C::NA));
    QVERIFY (nbm::isActivityCq ("SOTA"));
    QVERIFY (nbm::isContestCq ("TEST"));
  }

  void completeItemsAddsNewRules ()
  {
    using H = DecodeHighlightingModel::Highlight;
    DecodeHighlightingModel::HighlightItems old;
    for (auto const& i : DecodeHighlightingModel::default_items ())
      if (i.type_ != H::NewPrefix && i.type_ != H::DXCCGroup && i.type_ != H::GridGroup && i.type_ != H::CallGroup)
        old << i;
    auto const full = DecodeHighlightingModel::complete_items (old);
    QCOMPARE (full.size (), DecodeHighlightingModel::default_items ().size ());
    auto index = [&full] (H t) {
      for (int i = 0; i < full.size (); ++i) if (full.at (i).type_ == t) return i;
      return -1;
    };
    QVERIFY (index (H::DXCCGroup) >= 0 && index (H::DXCCGroup) < index (H::DXCCBand));
    QVERIFY (index (H::NewPrefix) > index (H::CallBand));
    QVERIFY (index (H::CQ) > index (H::NewPrefix));
  }

  void pskReceivers ()
  {
    QByteArray const xml {
      "<receptionReports><activeReceiver callsign=\"X\"/>"
      "<receptionReport receiverCallsign=\"dl1abc\" senderCallsign=\"IC8TEM\"/>"
      "<receptionReport receiverCallsign=\"G4XYZ\" senderCallsign=\"IC8TEM\"/>"
      "<receptionReport receiverCallsign=\"G4XYZ\" senderCallsign=\"IC8TEM\"/>"
      "</receptionReports>"};
    auto const r = nbm::parsePskReceivers (xml);
    QCOMPARE (r.size (), 2);
    QVERIFY (r.contains ("DL1ABC"));
    QVERIFY (r.contains ("G4XYZ"));
  }

  void wsprMemory ()
  {
    QTemporaryDir dir;
    auto const path = dir.filePath ("mem.txt");
    {
      nbm::WsprMemory m {path};
      QCOMPARE (m.classify ("40m", "DL1ABC", "JO62", "Germany", 1300), nbm::WsprClass::NewDxcc);
      QCOMPARE (m.classify ("40m", "DL2XYZ", "JO31", "Germany", 1100), nbm::WsprClass::NewGrid);
      QCOMPARE (m.classify ("40m", "DL1ABC", "JO62", "Germany", 1300), nbm::WsprClass::Heard);
      QCOMPARE (m.classify ("40m", "W1XYZ", "JO62", "Germany", 6900), nbm::WsprClass::Record);
      QCOMPARE (m.classify ("20m", "DL1ABC", "JO62", "Germany", 1300), nbm::WsprClass::NewDxcc);
      m.save ();
    }
    nbm::WsprMemory again {path};
    QCOMPARE (again.record ("40m"), 6900);
    QCOMPARE (again.classify ("40m", "DL9ZZZ", "JO62", "Germany", 100), nbm::WsprClass::Normal);
  }

  void wsprSeedAndLive ()
  {
    QTemporaryDir dir;
    QFile all {dir.filePath ("ALL_WSPR.TXT")};
    QVERIFY (all.open (QIODevice::WriteOnly));
    all.write ("260101 2304 -21  0.40   7.0400910  DL1ABC JO62 23  0  0.12  1  1    0  0  37\n");
    all.close ();
    nbm::WsprMemory m {dir.filePath ("mem.txt")};
    QCOMPARE (m.seed (all.fileName (), [] (double) {return QString {"40m"};},
                      [] (QString const&) {return QString {"Germany"};}), 1);
    QCOMPARE (m.classify ("40m", "DL5AAA", "JO62", "Germany", 10), nbm::WsprClass::Normal);
    auto const reps = nbm::parseWsprLive ("2026-11-28 23:06:00\tK1JT\tFN20\t-25\t7280\t301\t0\n");
    QCOMPARE (reps.size (), 1);
    QCOMPARE (reps[0].receiver, QString {"K1JT"});
    QCOMPARE (reps[0].km, 7280);
    QCOMPARE (reps[0].time.time ().hour (), 23);
  }

  void wantedAndDxpeditionLists ()
  {
    nbm::CallList l;
    l.entries = nbm::CallList::parse ("K1ABC\n3Y*, \"Bouvet\" ;  k1abc");
    QCOMPARE (l.entries.size (), 3);
    QVERIFY (l.matches ("K1ABC"));
    QVERIFY (!l.matches ("WK1ABC"));
    QVERIFY (l.matches ("3Y0J"));
    QVERIFY (l.matches ("LA1XX", "Bouvet"));
    QVERIFY (!l.matches ("LA1XX", "Norway"));
    // IC8TEM-Claude (4/12, JTDX-2): voci locatore e rimozione dopo il log
    l.entries = nbm::CallList::parse ("K1ABC, 3Y*, \"Bouvet\", jn70, IK0NHT");
    QVERIFY (l.matches ("I8XXX", "Italy", "JN70xx"));
    QVERIFY (!l.matches ("I8XXX", "Italy", "JN71"));
    QVERIFY (!l.matches ("JN70"));
    QStringList removed;
    QCOMPARE (l.removeLogged ("F/K1ABC", "K1ABC", "Bouvet", "JN70AB", &removed), 3);
    QCOMPARE (removed, (QStringList {"K1ABC", "\"Bouvet\"", "jn70"}));
    QCOMPARE (l.entries, (QStringList {"3Y*", "IK0NHT"}));
    QCOMPARE (l.removeLogged ("3Y0J", "3Y0J", "Norway", {}), 0);
  }

  void rigctlProtocol ()
  {
    qint64 freq = 144174000;
    nbm::RigView v;
    v.frequency = [&freq] {return freq;};
    v.setFrequency = [&freq] (qint64 hz) {freq = hz; return true;};
    v.mode = [] {return QString {"PKTUSB"};};
    v.ptt = [] {return false;};
    nbm::RigctlServer s {v};
    QCOMPARE (s.reply ("f\n"), QString {"144174000\n"});
    QCOMPARE (s.reply ("F 144300000\n"), QString {"RPRT 0\n"});
    QCOMPARE (freq, qint64 {144300000});
    QCOMPARE (s.reply ("\\get_freq"), QString {"144300000\n"});
    QCOMPARE (s.reply ("m"), QString {"PKTUSB\n3000\n"});
    QCOMPARE (s.reply ("T 1"), QString {"RPRT -11\n"});
    QVERIFY (s.reply ("\\dump_state").startsWith ("0\n2\n"));
    QCOMPARE (s.reply ("F abc"), QString {"RPRT -1\n"});
  }

  // S1-S7: canalizzatore I/Q -> audio USB a 48 kHz (tono a dial+1000 esce a 1000 Hz, immagine sparisce)
  void iqChannel_data ()
  {
    QTest::addColumn<double> ("fs");
    for (double fs : {48000.0, 96000.0, 192000.0, 2048000.0}) QTest::newRow (qPrintable (QString::number (fs))) << fs;
  }
  void iqChannel ()
  {
    QFETCH (double, fs);
    double const dial = 144.360e6, center = fs < 60000 ? dial : 144.350e6;
    int const N = int (fs);
    std::vector<std::complex<float>> x (N);
    for (int i = 0; i < N; ++i)
      x[i] = std::complex<float> (0.3 * std::polar (1.0, 2 * M_PI * (dial + 1000 - center) * i / fs)
                                  + 0.3 * std::polar (1.0, 2 * M_PI * (dial - 1000 - center) * i / fs));
    nbm::IqChannel ch {fs, center, dial};
    QVERIFY (ch.inBand ());
    std::vector<short> out;
    for (int i = 0; i < N; i += 4096) ch.process (&x[i], std::min (4096, N - i), out);
    QVERIFY (qAbs (int (out.size ()) - 48000) < 400);
    auto tone = [&] (double f) {
        std::complex<double> acc;
        int const n0 = 4800, n = int (out.size ()) - n0;
        for (int i = 0; i < n; ++i) acc += double (out[n0 + i]) * std::polar (1.0, -2 * M_PI * f * i / 48000);
        return std::abs (acc) / n;
      };
    QVERIFY (qAbs (tone (1000) - 0.3 * 32767 / 2) < 200);       // ampiezza giusta
    QVERIFY (tone (3000) < tone (1000) * 1e-3);                 // immagine LSB sotto -60 dB
    QVERIFY (!nbm::IqChannel (fs, center, center + fs).inBand ());
  }

  // Display MS: ZAP portanti e NB2 che risparmia i ping
  void msCleaner ()
  {
    int const n = 12000 * 6;
    std::vector<short> x (n), y (n);
    std::mt19937 rng {7};
    std::normal_distribution<double> noise {0.0, 300.0};
    auto power = [] (std::vector<short> const& v, int a, int b, double f) {   // potenza a una frequenza (DFT)
        double re = 0, im = 0;
        for (int i = a; i < b; ++i) {re += v[i] * std::cos (2 * M_PI * f * i / 12000); im += v[i] * std::sin (2 * M_PI * f * i / 12000);}
        return (re * re + im * im) / double (b - a);
      };
    for (int i = 0; i < n; ++i) x[i] = short (noise (rng) + 3000 * std::sin (2 * M_PI * 1730.0 * i / 12000));
    // un "ping" di 200 ms a 1500 Hz e un impulso di 2 ms
    for (int i = 36000; i < 38400; ++i) x[i] = short (x[i] + 4000 * std::sin (2 * M_PI * 1500.0 * i / 12000));
    for (int i = 50000; i < 50024; ++i) x[i] = 30000;
    nbm_mscleaner_reset ();
    int r = 0;
    for (int i = 0; i < n; i += 3584) r = nbm_mscleaner_process (x.data () + i, y.data () + i, std::min (3584, n - i), 1, 1);
    QCOMPARE (r & 0xff, 1);                                                      // una portante trovata
    QVERIFY (power (y, 48000, 60000, 1730) < power (x, 48000, 60000, 1730) / 100);   // -20 dB almeno
    QVERIFY (power (y, 36200, 38200, 1500) > power (x, 36200, 38200, 1500) * 0.5);   // il ping resta
    for (int i = 50000; i < 50024; ++i) QCOMPARE (int (y[i]), 0);                   // l'impulso no
    // spento = copia identica
    nbm_mscleaner_reset ();
    nbm_mscleaner_process (x.data (), y.data (), 3584, 0, 0);
    QVERIFY (std::equal (x.begin (), x.begin () + 3584, y.begin ()));
  }

  // G4 popup 1, 2: aircraft scatter
  void aircraftScatter ()
  {
    auto const me = nbm::GeoPoint::fromLocator ("JN70CN");
    QVERIFY (me.valid);
    QVERIFY (qAbs (me.lat - 40.5625) < 0.01 && qAbs (me.lon - 14.2083) < 0.01);
    auto const dx = nbm::GeoPoint::fromLocator ("JN54");
    QVERIFY (!nbm::GeoPoint::fromLocator ("ZZ99").valid);
    double const path = nbm::aircraft::distanceKm (me, dx);
    QVERIFY (path > 450 && path < 550);
    // aereo a FL370, 60 km a lato del punto medio, che attraversa il cammino ad angolo retto a 450 nodi
    double const brg = nbm::aircraft::bearingDeg (me, dx);
    auto const mid = nbm::aircraft::destination (me, brg, path / 2);
    auto const start = nbm::aircraft::destination (mid, brg + 90.0, 60.0);
    nbm::Aircraft a;
    a.flight = "AZA784";
    a.type = "A333";
    a.lat = start.lat;
    a.lon = start.lon;
    a.altFt = 37000;
    a.gsKt = 450;
    a.trackDeg = std::fmod (brg + 270.0, 360.0);
    QCOMPARE (a.sizeClass (), QString {"large"});
    QDateTime const now {QDate {2026, 11, 29}, QTime {14, 20, 20}, Qt::UTC};
    auto const ws = nbm::aircraft::windows (me, dx, {a}, now, 900, 25.0);
    QCOMPARE (ws.size (), 1);
    // 60 km - 25 km di corridoio = 35 km a 833 km/h: entra dopo ~150 s, resta ~215 s
    QVERIFY (ws[0].start > now.addSecs (130) && ws[0].start < now.addSecs (170));
    QVERIFY (ws[0].durationS > 190 && ws[0].durationS < 240);
    QVERIFY (ws[0].doppler144 > 20.0 && ws[0].doppler144 < 400.0);   // si avvicina al cammino: Doppler positivo
    QVERIFY (qAbs (ws[0].doppler432 - 3 * ws[0].doppler144) < 1.0);
    QVERIFY (qAbs (ws[0].azimuth - brg) < 5.0);
    // un aereo basso (FL050) non e' visibile da entrambe le stazioni
    a.altFt = 5000;
    QVERIFY (nbm::aircraft::windows (me, dx, {a}, now).isEmpty ());
    auto const msg = nbm::aircraft::kstMessage ("I4XYZ", ws, 144.174, "FT8", true, "IC8TEM");
    QVERIFY (msg.startsWith ("/CQ I4XYZ AS 14:2"));
    QVERIFY (msg.endsWith (" 144.174 FT8 1st de IC8TEM"));
    // JSON di airplanes.live e OpenSky
    auto const al = nbm::aircraft::parseAirplanesLive (R"({"ac":[{"hex":"4b1805","flight":"AZA784  ","t":"A333","lat":41.5,"lon":13.2,"alt_baro":37000,"gs":451.2,"track":312.4},{"hex":"x","lat":41,"lon":13,"alt_baro":"ground"}]})");
    QCOMPARE (al.size (), 1);
    QCOMPARE (al[0].flight, QString {"AZA784"});
    auto const os = nbm::aircraft::parseOpenSky (R"({"time":1,"states":[["4b1805","AZA784  ","Italy",1,1,13.2,41.5,11277.6,false,232.1,312.4,0,null,11300,"1000",false,0]]})");
    QCOMPARE (os.size (), 1);
    QVERIFY (qAbs (os[0].altFt - 37000) < 1);
  }

  // G4 popup 6: lettura delle impostazioni di MSHV-IC8TEM
  void mshvSettingsRead ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QDir {dir.path ()}.mkpath ("settings");
    {
      QFile f {dir.filePath ("settings/ms_settings")};
      QVERIFY (f.open (QIODevice::WriteOnly | QIODevice::Text));
      f.write ("[ms_settings]\ncom_port_name=COM5\ncom_port_baud=19200\ncom_port_ptt_rts_dtr=2\n"
               "def_dec_depth=MSK144=2#FT8=3#Q65=1\noffset_trsv_rig_parms=6m=0|0#2m=1|116000000\n");
    }
    {
      QFile f {dir.filePath ("settings/ms_macros")};
      QVERIFY (f.open (QIODevice::WriteOnly | QIODevice::Text));
      f.write ("macr_my_call=IC8TEM\nmacr_my_loc=JN70CN\n");
    }
    nbm::MshvSettings ms;
    QVERIFY (ms.load (dir.path ()));
    QCOMPARE (ms.value ("com_port_name"), QString {"COM5"});
    QCOMPARE (ms.value ("macr_my_call"), QString {"IC8TEM"});
    QCOMPARE (ms.ptt (), QString {"CAT"});
    QCOMPARE (ms.depth (), QString {"Deep"});
    QCOMPARE (ms.depth ("Q65"), QString {"Fast"});
    QCOMPARE (ms.transverterOffsets ().value ("2m"), QString {"116000000"});
    QVERIFY (!ms.transverterOffsets ().contains ("6m"));
    QVERIFY (!nbm::MshvSettings {}.load (dir.filePath ("nothing")));
  }

  // G4 popup 10: righe del DX cluster
  void clusterSpotParse ()
  {
    QDateTime const now {QDate {2026, 11, 29}, QTime {13, 40}, Qt::UTC};
    nbm::ClusterSpot s;
    QVERIFY (nbm::ClusterSpot::parse ("DX de IK7XXX:    144174.0  SP9ABC       KN09 FT8 -12 dB               1331Z", s, now));
    QCOMPARE (s.spotter, QString {"IK7XXX"});
    QCOMPARE (s.kHz, 144174.0);
    QCOMPARE (s.dx, QString {"SP9ABC"});
    QCOMPARE (s.grid, QString {"KN09"});
    QCOMPARE (s.band (), QString {"2m"});
    QCOMPARE (s.mode (), QString {"FT8"});
    QCOMPARE (s.utc.time (), QTime (13, 31));
    QVERIFY (nbm::ClusterSpot::parse ("DX de DL1ABC-#:  144360.0  OH9ZZZ       ping 140 ms                   2350Z JO62", s, now));
    QCOMPARE (s.mode (), QString {"MSK144"});
    QCOMPARE (s.utc.date (), QDate (2026, 11, 28));   // 23:50 di ieri
    QCOMPARE (s.grid, QString {});
    QVERIFY (!nbm::ClusterSpot::parse ("Hello IC8TEM, this is DXSpider", s, now));
  }

  // G4 popup 5, 10: collegamento a un cluster finto: login, comandi all'avvio, spot ricevuto e inviato
  void clusterClientLive ()
  {
    QTcpServer server;
    QVERIFY (server.listen (QHostAddress::LocalHost));
    nbm::ClusterClient client;
    nbm::ClusterSettings cs;
    cs.server = QString {"127.0.0.1:%1"}.arg (server.serverPort ());
    cs.callsign = "IC8TEM";
    cs.startup = QStringList {"sh/dx 5"};
    client.setSettings (cs);
    QSignalSpy spots {&client, &nbm::ClusterClient::spot};
    client.connectToCluster ();
    QVERIFY (server.waitForNewConnection (3000));
    auto * peer = server.nextPendingConnection ();
    peer->write ("Welcome\r\nlogin: ");
    QTRY_VERIFY_WITH_TIMEOUT (peer->bytesAvailable () || peer->waitForReadyRead (100), 3000);
    QByteArray got = peer->readAll ();
    QCOMPARE (got.trimmed (), QByteArray {"IC8TEM"});
    peer->write ("DX de IK7XXX:    144174.0  SP9ABC       KN09 FT8 -12 dB               1331Z\r\n");
    QTRY_COMPARE_WITH_TIMEOUT (spots.count (), 1, 3000);
    QTRY_VERIFY_WITH_TIMEOUT ((peer->waitForReadyRead (100), got += peer->readAll (), got.contains ("sh/dx 5")), 4000);
    client.sendSpot (144174.0, "SP9ABC", "KN09 FT8 -12 dB");
    QTRY_VERIFY_WITH_TIMEOUT ((peer->waitForReadyRead (100), got += peer->readAll (), got.contains ("DX 144174.0 SP9ABC KN09 FT8 -12 dB")), 3000);
    client.disconnectFromCluster ();
  }

  // G4 popup 13: filtri DXCC, quadrati, continenti
  void decodeFilter ()
  {
    nbm::DecodeFilter f;
    QVERIFY (f.accept ("JO62", "EU", "Germany", "DL", false));   // spento: passa tutto
    f.enabled = true;
    f.continents = {"EU"};
    QVERIFY (f.accept ("JO62", "EU", "Germany", "DL", false));
    QVERIFY (!f.accept ("FN20", "NA", "United States", "K", false));
    f.continents.clear ();
    f.dxccNo = nbm::DecodeFilter::parseList ("Italy, OH");
    QVERIFY (!f.accept ("JN70", "EU", "Italy", "I", false));
    QVERIFY (!f.accept ("KP20", "EU", "Finland", "OH", false));
    f.dxccNo.clear ();
    f.gridYes = nbm::DecodeFilter::parseList ("JN*, KN05");
    QVERIFY (f.accept ("JN70", "EU", "Italy", "I", false));
    QVERIFY (f.accept ("KN05", "EU", "Romania", "YO", false));
    QVERIFY (!f.accept ("KN09", "EU", "Poland", "SP", false));
    QVERIFY (f.accept ({}, "EU", "Poland", "SP", false));        // senza locatore non si scarta
    f.gridYes.clear ();
    f.gridNo = QStringList {"JO6*"};
    QVERIFY (!f.accept ("JO62", "EU", "Germany", "DL", false));
    f.gridNo.clear ();
    f.onlyNew = true;
    QVERIFY (!f.accept ("JO62", "EU", "Germany", "DL", false));
    QVERIFY (f.accept ("JO62", "EU", "Germany", "DL", true));
  }

  // R7: server TCI (comandi del protocollo ExpertSDR 1.9)
  void tciServerProtocol ()
  {
    qint64 freq = 144174000;
    bool tx = false;
    nbm::RigView v;
    v.frequency = [&freq] {return freq;};
    v.setFrequency = [&freq] (qint64 hz) {freq = hz; return true;};
    v.mode = [] {return QString {"PKTUSB"};};
    v.ptt = [&tx] {return tx;};
    nbm::TciServer s {v};
    auto const g = s.greeting ();
    QVERIFY (g.first ().startsWith ("protocol:"));
    QCOMPARE (g.last (), QString {"ready;"});
    QVERIFY (g.contains ("vfo:0,0,144174000;"));
    QCOMPARE (s.reply ("vfo:0,0"), QStringList {"vfo:0,0,144174000;"});
    QCOMPARE (s.reply ("VFO:0,0,144300000"), QStringList {"vfo:0,0,144300000;"});
    QCOMPARE (freq, qint64 {144300000});
    QCOMPARE (s.reply ("dds:0,144174000"), QStringList {"dds:0,144174000;"});
    QCOMPARE (s.reply ("modulation:0"), QStringList {"modulation:0,digu;"});
    QCOMPARE (s.reply ("trx:0,true"), QStringList {"trx:0,false;"});   // la TX resta di NBMODES
    QCOMPARE (s.reply ("vfo:0,0,abc"), QStringList {"vfo:0,0,144174000;"});
    QCOMPARE (s.reply ("unknown_cmd:1"), QStringList {});
  }

  // D2: segnale tipo FT8 (Costas 3x7 + simboli a caso) con drift di 1,6 Hz/s nel rumore:
  // la ricerca deve trovare il drift e il de-chirp deve riportarlo a frequenza costante
  void ft8DriftSearchAndDechirp ()
  {
    int const n = 15 * 12000;
    std::vector<double> x (n, 0.0);
    std::mt19937 rng {7};
    std::normal_distribution<double> noise {0.0, 1.0};
    std::uniform_int_distribution<int> tone {0, 7};
    int const costas[7] = {3, 1, 4, 0, 6, 5, 2};
    double const f0 = 1500.0, drift = 1.6, start = 0.5, sps = 1920.0 / 12000.0, mid = start + 79 * sps / 2;
    double phase = 0.0;
    for (int s = 0; s < 79; ++s)
      {
        int t = tone (rng);
        if (s < 7) t = costas[s];
        else if (s >= 36 && s < 43) t = costas[s - 36];
        else if (s >= 72) t = costas[s - 72];
        for (int k = 0; k < 1920; ++k)
          {
            int const i = int (start * 12000) + s * 1920 + k;
            double const ts = i / 12000.0;
            double const f = f0 + 6.25 * t + drift * (ts - mid);
            phase += 2 * M_PI * f / 12000.0;
            x[i] += 30.0 * std::sin (phase);
          }
      }
    for (auto& v : x) v += 100.0 * noise (rng);
    auto const hyps = HvFtDrift::Search (x.data (), n, false, 1500.0, 2.0, 5000.0);
    QVERIFY (!hyps.empty ());
    QVERIFY2 (std::fabs (hyps.front ().drift - drift) <= 0.3, qPrintable (QString::number (hyps.front ().drift)));
    QVERIFY (std::fabs (hyps.front ().frequency - f0) <= 4.0);
    QVERIFY (std::fabs (hyps.front ().start - start) <= 0.1);
  }

  void transverterTxOffset ()
  {
    using Radio::FrequencyDelta;
    Bands bands;
    StationList list {&bands};
    list.add ({"2m", -116000000, "TRV 144/28"});
    Radio::Frequency const f = 144174000;
    QCOMPARE (list.offset (f), FrequencyDelta {-116000000});
    QCOMPARE (list.tx_offset (f), FrequencyDelta {-116000000});   // non impostato: come RX
    auto const idx = list.index (0, StationList::tx_offset_column);
    QVERIFY (list.setData (idx, QVariant::fromValue<qlonglong> (-115999000)));
    QCOMPARE (list.tx_offset (f), FrequencyDelta {-115999000});
    auto const saved = list.tx_offsets ();
    QCOMPARE (saved.size (), 1);
    StationList again {&bands};
    again.station_list (list.station_list ());
    again.set_tx_offsets ({});
    QCOMPARE (again.tx_offset (f), FrequencyDelta {-116000000});
    again.set_tx_offsets (saved);
    QCOMPARE (again.tx_offset (f), FrequencyDelta {-115999000});
    QVERIFY (list.setData (idx, QVariant::fromValue<qlonglong> (-116000000)));   // uguale a RX: torna "= RX"
    QVERIFY (list.tx_offsets ().isEmpty ());
  }
};

QTEST_GUILESS_MAIN (TestNbmColors)
#include "test_nbm_colors.moc"
