// IC8TEM-Claude (9/12, voce 66): parte pura della finestra «Info nominativo», su un log FINTO e una
// risposta XML di QRZ.com FINTA (nessuna rete, nessuna credenziale)
#include <QtTest>
#include <QTemporaryDir>
#include "widgets/NbmCallInfoData.hpp"

using namespace nbm::callinfo;

class TestNbmCallInfo : public QObject
{
  Q_OBJECT
  QString const fakeLog {QStringLiteral (
    "log finto<EOH>\n"
    "<CALL:6>KJ4KFJ <QSO_DATE:8>20250310 <TIME_ON:6>120000 <BAND:3>20m <MODE:3>FT8 <EOR>\n"
    "<call:6>kj4kfj <qso_date:8>20261105 <time_on:6>183000 <band:3>40M <mode:4>MFSK <submode:3>FT4 <name:3>Bob <EOR>\n"
    "<CALL:6>KJ4KFJ <QSO_DATE:8>20260101 <TIME_ON:6>090000 <BAND:3>20m <MODE:3>FT8 <EOR>\n"
    "<CALL:5>I0ABC <QSO_DATE:8>20261202 <TIME_ON:6>180500 <BAND:2>2m <MODE:3>FT8 <EOR>\n")};
private Q_SLOTS:
  void grids ()
  {
    double lat, lon;
    QVERIFY (gridToLatLon ("JN70", lat, lon));
    QCOMPARE (lat, 40.5);
    QCOMPARE (lon, 15.);
    QVERIFY (gridToLatLon ("jn70cn", lat, lon));
    QVERIFY (qAbs (lat - (40. + 13.5 / 24.)) < 1e-9);
    QVERIFY (qAbs (lon - (14. + 5. / 24.)) < 1e-9);
    QVERIFY (!gridToLatLon ("ZZ99", lat, lon));
    QVERIFY (!gridToLatLon ("JN", lat, lon));
  }
  void distance ()
  {
    double km, az;
    distanceAzimuth (0., 0., 0., 90., km, az);   // un quarto di equatore verso Est
    QVERIFY (qAbs (km - 10007.5) < 1.);
    QVERIFY (qAbs (az - 90.) < 1e-6);
    distanceAzimuth (40., 14., 50., 14., km, az);  // verso Nord
    QVERIFY (qAbs (az) < 1e-6 || qAbs (az - 360.) < 1e-6);
    // JN70 -> EN74 (Italia -> Michigan): circa 7900 km, verso Nord-Ovest
    Facts f;
    f.grid = "EN74";
    setDistance (f, "JN70", false, 0., 0.);
    QVERIFY (f.haveDistance && f.distanceFromGrid);
    QVERIFY2 (f.km > 7300. && f.km < 8200., qPrintable (QString::number (f.km)));
    QVERIFY2 (f.azimuth > 290. && f.azimuth < 330., qPrintable (QString::number (f.azimuth)));
  }
  void distanceFromCtyCentre ()
  {
    // senza locatore: centro dell'entita' di cty.dat, longitudine positiva a OVEST (es. Giappone 36N 138E = -138)
    Facts f;
    setDistance (f, "JN70", true, 36., -138.);
    QVERIFY (f.haveDistance);
    QVERIFY (!f.distanceFromGrid);
    QVERIFY2 (f.km > 9300. && f.km < 10100., qPrintable (QString::number (f.km)));
    QVERIFY (f.azimuth > 20. && f.azimuth < 60.);
    Facts g;
    setDistance (g, "", true, 36., -138.);     // senza il mio locatore niente distanza
    QVERIFY (!g.haveDistance);
  }
  void historyFromFakeLog ()
  {
    auto const recs = nbm::logbook::parse (fakeLog).records;
    QCOMPARE (recs.size (), 4);
    auto const h = history ("kj4kfj", recs);
    QCOMPARE (h.qsos, 3);
    QCOMPARE (h.lastDate, QStringLiteral ("2026-11-05"));
    QCOMPARE (h.lastBand, QStringLiteral ("40m"));
    QCOMPARE (h.lastMode, QStringLiteral ("FT4"));
    QCOMPARE (h.bands, (QStringList {"20m", "40m"}));
    QCOMPARE (h.modes, (QStringList {"FT8", "FT4"}));
    QCOMPARE (h.name, QStringLiteral ("Bob"));
    QCOMPARE (history ("IK0XYZ", recs).qsos, 0);
    QCOMPARE (history ("", recs).qsos, 0);
  }
  // voce 89: la copia del log si libera a finestra chiusa e si rilegge identica; un log cambiato si rilegge
  void logCacheReleaseAndReload ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    auto const path = dir.filePath ("log.adi");
    {
      QFile f {path};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write (fakeLog.toUtf8 ());
    }
    LogCache cache;
    auto const first = cache.records (path);
    QCOMPARE (first, nbm::logbook::parse (fakeLog).records);
    QCOMPARE (cache.cached (), 4);
    auto const h1 = history ("kj4kfj", cache.records (path));
    cache.release ();
    QCOMPARE (cache.cached (), 0);
    QCOMPARE (cache.records (path), first);   // riaperta: stessi record
    auto const h2 = history ("kj4kfj", cache.records (path));
    QCOMPARE (h2.qsos, h1.qsos);
    QCOMPARE (h2.lastDate, h1.lastDate);
    QCOMPARE (h2.bands, h1.bands);
    QCOMPARE (h2.name, h1.name);
    {
      QFile f {path};
      QVERIFY (f.open (QIODevice::Append));
      f.write ("<CALL:6>KJ4KFJ<BAND:3>17m<MODE:3>FT8<QSO_DATE:8>20261206<TIME_ON:6>101500<EOR>\n");
    }
    QCOMPARE (cache.cached (), 4);
    QCOMPARE (cache.records (path).size (), 5);   // cambiato (dimensione): riletto
    QCOMPARE (history ("kj4kfj", cache.records (path)).qsos, h1.qsos + 1);
    QVERIFY (cache.records (QString {}).isEmpty ());
  }
  void htmlBoldsWhatIsNew ()
  {
    Facts f;
    f.call = "JA1XYZ";
    f.entity = "Japan";
    f.prefix = "JA";
    f.continent = "AS";
    f.cqZone = 25;
    f.ituZone = 45;
    f.newCall = true;
    f.newDxcc = true;
    f.newCq = false;
    auto const s = html (f);
    QVERIFY (s.contains ("<b>JA1XYZ</b>"));
    QVERIFY (s.contains ("<b>Japan (JA) (new)</b>"));
    QVERIFY (s.contains (">25<"));                 // zona CQ gia' lavorata: non in grassetto
    QVERIFY (!s.contains ("<b>25"));
    QVERIFY (!s.contains ("<b>AS"));
    Facts w;                                       // gia' lavorato, con storia dal log finto
    w.call = "KJ4KFJ";
    w.entity = "United States";
    w.hist = history ("KJ4KFJ", nbm::logbook::parse (fakeLog).records);
    auto const t = html (w);
    QVERIFY (!t.contains ("<b>"));
    QVERIFY (t.contains ("2026-11-05 40m FT4"));
    QVERIFY (html (Facts {}).contains ("No DX call"));
    Facts u;
    u.call = "XX9ZZZ";                             // non in cty.dat
    QVERIFY (html (u).contains ("not found in cty.dat"));
  }
  void newOnBand ()
  {
    // nel log su 20m, ma in uso il 2m: «nuovo su 2m», non «mai collegato»
    Facts f;
    f.call = "KJ4KFJ";
    f.entity = "United States";
    f.band = "2m";
    f.newCall = true;
    f.newDxcc = true;
    f.hist = history ("KJ4KFJ", nbm::logbook::parse (fakeLog).records);
    auto const s = html (f);
    QVERIFY (s.contains ("<b>new on 2m</b>"));
    QVERIFY (!s.contains ("never worked"));
    QVERIFY (s.contains ("<b>United States (new on 2m)</b>"));
    f.hist = {};
    QVERIFY (html (f).contains ("never worked"));
  }
  void qrzFakeXml ()
  {
    QByteArray const login {
      "<?xml version=\"1.0\" ?><QRZDatabase version=\"1.34\" xmlns=\"http://xmldata.qrz.com\">"
      "<Session><Key>2331uf894c4bd29f3923f3bacf02c532d7bd9</Key><Count>123</Count></Session></QRZDatabase>"};
    auto const l = parseQrz (login);
    QCOMPARE (l.sessionKey, QStringLiteral ("2331uf894c4bd29f3923f3bacf02c532d7bd9"));
    QVERIFY (!l.found ());
    QByteArray const answer {
      "<?xml version=\"1.0\" ?><QRZDatabase version=\"1.34\" xmlns=\"http://xmldata.qrz.com\">"
      "<Callsign><call>aa7bq</call><fname>Mario</fname><name>Rossi</name><addr1>Via Finta 1</addr1>"
      "<addr2>Citta' Finta</addr2><country>Italy</country><grid>jn70cn</grid><email>finto@example.invalid</email></Callsign>"
      "<Session><Key>abc</Key></Session></QRZDatabase>"};
    auto const q = parseQrz (answer);
    QVERIFY (q.found ());
    QCOMPARE (q.call, QStringLiteral ("AA7BQ"));
    QCOMPARE (q.name, QStringLiteral ("Mario Rossi"));
    QCOMPARE (q.grid, QStringLiteral ("JN70CN"));
    QCOMPARE (q.sessionKey, QStringLiteral ("abc"));
    auto const s = qrzHtml (q);
    QVERIFY (s.contains ("Mario Rossi"));
    QVERIFY (s.contains ("Via Finta 1, Citta&#39; Finta, Italy") || s.contains ("Via Finta 1, Citta' Finta, Italy"));
    QVERIFY (s.contains ("finto@example.invalid"));
    QByteArray const notFound {
      "<QRZDatabase><Session><Error>Not found: ZZ9ZZZ</Error><Key>abc</Key></Session></QRZDatabase>"};
    auto const n = parseQrz (notFound);
    QVERIFY (!n.found ());
    QCOMPARE (n.error, QStringLiteral ("Not found: ZZ9ZZZ"));
    QVERIFY (qrzHtml (n).contains ("Not found: ZZ9ZZZ"));
    QVERIFY (qrzHtml ({}, "not configured").contains ("not configured"));
  }
  void qrzAccessForm ()
  {
    // primo inserimento
    auto p = qrzSavePlan ("", " utentefinto ", "passfinta");
    QCOMPARE (p.user, QStringLiteral ("utentefinto"));
    QVERIFY (p.storePass);
    QVERIFY (p.removeUser.isEmpty ());
    // stesso utente, password lasciata vuota: si tiene quella salvata
    p = qrzSavePlan ("utentefinto", "UTENTEFINTO", "");
    QVERIFY (!p.storePass);
    QVERIFY (p.removeUser.isEmpty ());
    // cambio utente: si toglie la vecchia voce
    p = qrzSavePlan ("utentefinto", "altrofinto", "x");
    QVERIFY (p.storePass);
    QCOMPARE (p.removeUser, QStringLiteral ("utentefinto"));
    // utente vuoto: si toglie l'accesso
    p = qrzSavePlan ("utentefinto", "  ", "ignorata");
    QVERIFY (p.user.isEmpty ());
    QVERIFY (!p.storePass);
    QCOMPARE (p.removeUser, QStringLiteral ("utentefinto"));
    // niente prima e niente ora
    p = qrzSavePlan ("", "", "");
    QVERIFY (p.user.isEmpty () && !p.storePass && p.removeUser.isEmpty ());
  }
};

QTEST_GUILESS_MAIN (TestNbmCallInfo)
#include "test_nbm_callinfo.moc"
