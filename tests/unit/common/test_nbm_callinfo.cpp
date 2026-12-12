// IC8TEM-Claude (9/12, voce 66): parte pura della finestra «Info nominativo», su un log FINTO e una
// risposta XML di QRZ.com FINTA (nessuna rete, nessuna credenziale)
// IC8TEM-Claude (11/12, voce 171): HamQTH e il fumetto della compatta; la ricerca in rete (QRZ.com e HamQTH) con un
// QNetworkAccessManager FINTO che risponde XML scritti qui: nessuna richiesta esce dal PC, credenziali inventate
#include <QtTest>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTemporaryDir>
#include <QUrlQuery>
#include <cstring>
#include "widgets/NbmCallInfoData.hpp"
#include "widgets/NbmCallInfoOnline.hpp"

using namespace nbm::callinfo;

namespace
{
  // risposta finta: il corpo dato, finita al giro successivo del ciclo degli eventi
  class FakeReply final : public QNetworkReply
  {
  public:
    FakeReply (QNetworkAccessManager::Operation op, QNetworkRequest const& req, QByteArray const& body, bool fail,
               QObject * parent)
      : QNetworkReply {parent}
      , data_ {body}
    {
      setRequest (req);
      setUrl (req.url ());
      setOperation (op);
      open (QIODevice::ReadOnly | QIODevice::Unbuffered);
      // come Qt 5.15 per un errore HTTP: il testo contiene l'URL intero, query compresa
      if (fail) setError (QNetworkReply::ServiceUnavailableError,
                          QStringLiteral ("Error transferring %1 - server replied: finto non disponibile").arg (req.url ().toString ()));
      QTimer::singleShot (0, this, [this] {
          setFinished (true);
          Q_EMIT readyRead ();
          Q_EMIT finished ();
        });
    }
    void abort () override {}
    bool isSequential () const override {return true;}
    qint64 bytesAvailable () const override {return data_.size () - pos_ + QIODevice::bytesAvailable ();}
  protected:
    qint64 readData (char * d, qint64 max) override
    {
      auto const n = qMin (max, qint64 (data_.size ()) - pos_);
      if (n <= 0) return -1;
      std::memcpy (d, data_.constData () + pos_, size_t (n));
      pos_ += n;
      return n;
    }
  private:
    QByteArray data_;
    qint64 pos_ {0};
  };

  // gestore di rete finto: annota ogni richiesta e risponde con la prossima risposta della coda
  class FakeNet final : public QNetworkAccessManager
  {
  public:
    QList<QUrl> urls;
    QList<QByteArray> bodies;
    QList<QByteArray> answers;
    bool fail {false};
  protected:
    QNetworkReply * createRequest (Operation op, QNetworkRequest const& req, QIODevice * out) override
    {
      urls << req.url ();
      bodies << (out ? out->readAll () : QByteArray {});
      return new FakeReply {op, req, answers.isEmpty () ? QByteArray {} : answers.takeFirst (), fail, this};
    }
  };

  // XML finti con la forma delle risposte di https://www.hamqth.com/xml.php
  QByteArray const hqLogin {
    "<?xml version=\"1.0\"?><HamQTH version=\"2.8\" xmlns=\"https://www.hamqth.com\">"
    "<session><session_id>09b0ae90050be03c452ad235a1f2915ad684393c</session_id></session></HamQTH>"};
  QByteArray const hqFound {
    "<?xml version=\"1.0\"?><HamQTH version=\"2.8\" xmlns=\"https://www.hamqth.com\"><search>"
    "<callsign>zz9fake</callsign><nick>Pippo</nick><qth>Paese Finto</qth><country>Italy</country><adif>248</adif>"
    "<itu>28</itu><cq>15</cq><grid>jn70cn</grid><adr_name>Mario Finto</adr_name><adr_street1>Via Finta 2</adr_street1>"
    "<adr_city>Citta Finta</adr_city><adr_zip>80000</adr_zip><adr_country>Italy</adr_country>"
    "<email>finto@example.invalid</email></search></HamQTH>"};
  QByteArray const hqNotFound {
    "<?xml version=\"1.0\"?><HamQTH version=\"2.8\" xmlns=\"https://www.hamqth.com\">"
    "<session><error>Callsign not found</error></session></HamQTH>"};
  QByteArray const hqExpired {
    "<?xml version=\"1.0\"?><HamQTH version=\"2.8\" xmlns=\"https://www.hamqth.com\">"
    "<session><error>Session does not exist or expired</error></session></HamQTH>"};
  QByteArray const hqBadLogin {
    "<?xml version=\"1.0\"?><HamQTH version=\"2.8\" xmlns=\"https://www.hamqth.com\">"
    "<session><error>Wrong user name or password</error></session></HamQTH>"};

  struct Got
  {
    QString call;
    Qrz data;
    QString status;
    int count {0};
  };

  void listen (OnlineClient& c, Got& g)
  {
    QObject::connect (&c, &OnlineClient::result, &c, [&g] (QString const& call, Qrz const& r, QString const& s) {
        g.call = call;
        g.data = r;
        g.status = s;
        ++g.count;
      });
  }

  QString item (QUrl const& u, QString const& key) {return QUrlQuery {u}.queryItemValue (key, QUrl::FullyDecoded);}

  // voce 397 D5: tutta la storia in una riga, per confrontare ogni campo mostrato
  QString dump (History const& h)
  {
    return QStringList {QString::number (h.qsos), h.bands.join (','), h.modes.join (','), h.lastDate, h.lastBand,
                        h.lastMode, h.name}.join ('|');
  }

  // il vecchio percorso di LogCache (fino alla voce 397): tutto il log in memoria
  QStringList oldRecords (QString const& path)
  {
    QFile f {path};
    if (!f.open (QIODevice::ReadOnly | QIODevice::Text)) return {};
    return nbm::logbook::parse (QString::fromUtf8 (f.readAll ())).records;
  }
}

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
    // voce 397 D5: solo i record del nominativo, nell'ordine del file
    auto const first = cache.recordsOf (path, "kj4kfj");
    auto const all = nbm::logbook::parse (fakeLog).records;
    QCOMPARE (first, (QStringList {all.at (0), all.at (1), all.at (2)}));
    QCOMPARE (cache.cached (), 4);
    auto const h1 = cache.history (path, "kj4kfj");
    QCOMPARE (dump (h1), dump (history ("kj4kfj", all)));
    cache.release ();
    QCOMPARE (cache.cached (), 0);
    QCOMPARE (cache.indexBytes (), qint64 (0));
    QCOMPARE (cache.recordsOf (path, "KJ4KFJ"), first);   // riaperta: stessi record
    auto const h2 = cache.history (path, "kj4kfj");
    QCOMPARE (dump (h2), dump (h1));
    {
      QFile f {path};
      QVERIFY (f.open (QIODevice::Append));
      f.write ("<CALL:6>KJ4KFJ<BAND:3>17m<MODE:3>FT8<QSO_DATE:8>20261206<TIME_ON:6>101500<EOR>\n");
    }
    QCOMPARE (cache.cached (), 4);
    QCOMPARE (cache.recordsOf (path, "KJ4KFJ").size (), 4);   // cambiato (dimensione): riletto
    QCOMPARE (cache.cached (), 5);
    QCOMPARE (cache.history (path, "kj4kfj").qsos, h1.qsos + 1);
    QCOMPARE (cache.history (path, "kj4kfj").lastBand, QStringLiteral ("17m"));
    QVERIFY (cache.recordsOf (QString {}, "KJ4KFJ").isEmpty ());
    QVERIFY (cache.recordsOf (path, "").isEmpty ());
  }

  // IC8TEM-Claude (12/12, voce 397 D5, IC8TEM: «Meno RAM»): l'indice compatto da' la stessa storia del vecchio
  // percorso (tutto il log in memoria: QFile Text + fromUtf8 + parse) su log finti con tag minuscoli, nominativi
  // con /P e prefissi, maiuscole miste, record su piu' righe (CRLF, LF, '\r' isolato dentro un valore), record
  // vuoti, senza CALL, con un «<CALL:» dentro un commento, record finale senza <EOR>, senza <EOH>, <EOR> prima
  // di <EOH>, e un log di 3.000 QSO piu' grande del blocco di lettura (64 KB)
  void logIndexSameHistoryAsFullLog ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QByteArray const mixed {
      "ADIF finto per la voce 397\r\n<ADIF_VER:5>3.1.4\r\n<eoh>\r\n"
      "<CALL:6>IK0ABC <QSO_DATE:8>20240101 <TIME_ON:6>100000 <BAND:3>20m <MODE:3>FT8 <EOR>\r\n"
      "<call:8>ik0abc/p <qso_date:8>20240202 <time_on:4>1100 <band:3>40M <mode:3>FT8 <eor>\r\n"
      "<Call:6>Ik0AbC\r\n<QSO_DATE:8>20250303\r\n<TIME_ON:6>120000\r\n<BAND:2>6m\r\n<MODE:4>MFSK<SUBMODE:3>FT4\r\n"
      "<COMMENT:12>riga1\r\nriga2\r\n<NAME:6>J\xc3\xbcrgen <EoR>\r\n"
      "<CALL:8>I/IK0ABC <QSO_DATE:8>20250404 <TIME_ON:6>130000 <BAND:3>20m <MODE:3>FT8 <EOR>\n"
      "  <CALL:7>IK0ABC  <QSO_DATE:8>20250303 <TIME_ON:6>120000 <BAND:3>17m <MODE:3>FT8 <NAME:4>Gino <EOR>"
      "<EOR><eor>\r\n"
      "<QSO_DATE:8>20250505 <BAND:3>20m <EOR>\r\n"
      "<CALL:5>K1XYZ <QSO_DATE:8>20250101 <NAME:4>A\rBCD <EOR>\r\n"
      "<COMMENT:16>vedi <CALL:3>XXX <CALL:6>DL1AAA <QSO_DATE:8>20250606 <TIME_ON:6>140000 <BAND:3>30m <MODE:3>FT8 <EOR>\r\n"
      "<CALL:6>DL1AAA <QSO_DATE:8>20250707 <TIME_ON:6>150000 <BAND:3>30m <MODE:3>FT8 <COMMENT:3>a\rb <NAME:3>Udo <EOR>\r\n"
      "<CALL:6>dl1aaa <QSO_DATE:8>20250808 <TIME_ON:6>160000 <BAND:3>20M <MODE:3>FT8 <E\r\nOR> <EOR>\r\n"
      "<CALL:6>DL1AAA <QSO_DATE:8>20250909 <BAND:3>20m <MODE:3>FT8"};
    QByteArray const noHeader {
      "intestazione senza fine <CALL:5>K1ABC <QSO_DATE:8>20240101 <BAND:3>20m <MODE:3>FT8 <EOR>\n"
      "<CALL:5>k1abc <QSO_DATE:8>20240102 <BAND:3>40m <MODE:3>FT8 <EOR>\n"};
    QByteArray const eorBeforeEoh {
      "<CALL:5>K1ABC <QSO_DATE:8>20240101 <BAND:3>20m <MODE:3>FT8 <EOR> testo <EOH>\n"
      "<CALL:5>K1ABC <QSO_DATE:8>20240102 <BAND:3>40m <MODE:3>FT8 <EOR>\n"};
    // log grande: 3.000 QSO su 7 nominativi (maiuscole miste), generatore fisso
    QByteArray big {"log grande<EOH>\r\n"};
    char const * const calls[] = {"IK0ABC", "ik0abc", "IK0ABC/P", "DL1AAA", "EA8/DL1AAA", "W1AW", "w1aw/4"};
    char const * const bands[] = {"160m", "80m", "40m", "30m", "20m", "17m", "15m", "10m", "6m"};
    quint32 seed = 397;
    auto const next = [&seed] (quint32 m) {seed = seed * 1103515245u + 12345u; return (seed >> 16) % m;};
    for (int i = 0; i < 3000; ++i)
      {
        QByteArray const c {calls[next (7)]};
        QByteArray const b {bands[next (9)]};
        auto const date = QByteArray::number (20200101 + int (next (28)) + 100 * int (next (12)) + 10000 * int (next (6)));
        auto const time = QByteArray::number (100000 + int (next (5)) * 10000);
        big += "<CALL:" + QByteArray::number (c.size ()) + '>' + c + " <QSO_DATE:8>" + date + " <TIME_ON:6>" + time
          + "\r\n<BAND:" + QByteArray::number (b.size ()) + '>' + b + " <MODE:3>FT8"
          + (next (3) == 0 ? QByteArray {" <NAME:4>Nome"} : QByteArray {}) + " <EOR>\r\n";
      }
    QVERIFY (big.size () > 3 * 64 * 1024);
    QStringList const queries {"IK0ABC", "ik0abc", " Ik0aBc ", "IK0ABC/P", "ik0abc/p", "I/IK0ABC", "IK0AB", "DL1AAA",
                               "dl1aaa", "EA8/DL1AAA", "XXX", "W1AW", "W1AW/4", "K1ABC", "K1XYZ", "NESSUNO", ""};
    int n = 0;
    for (auto const& content : {mixed, noHeader, eorBeforeEoh, big})
      {
        auto const path = dir.filePath (QStringLiteral ("log%1.adi").arg (n++));
        {
          QFile f {path};
          QVERIFY (f.open (QIODevice::WriteOnly));
          f.write (content);
        }
        auto const oldRecs = oldRecords (path);
        LogCache cache;
        for (auto const& c : queries)
          {
            auto const want = dump (history (c, oldRecs));
            QVERIFY2 (dump (cache.history (path, c)) == want, qPrintable (path + " " + c + ": " + want));
          }
        QCOMPARE (cache.cached (), oldRecs.size ());
        // il nuovo indice: 16 byte per QSO col nominativo, contro tutto il log in UTF-16
        QVERIFY (cache.indexBytes () <= qint64 (16) * oldRecs.size ());
      }
    // controlli diretti sul log misto (stessi valori del vecchio percorso, scritti a mano)
    auto const path = dir.filePath ("log0.adi");
    LogCache cache;
    auto const ik = cache.history (path, "ik0abc");
    QCOMPARE (ik.qsos, 3);                           // IK0ABC, Ik0AbC, «IK0ABC » (non /P ne' I/)
    QCOMPARE (ik.bands, (QStringList {"20m", "6m", "17m"}));
    QCOMPARE (ik.lastBand, QStringLiteral ("17m"));  // stessa data e ora: vince l'ultimo nel file
    QCOMPARE (ik.name, QStringLiteral ("Gino"));
    QCOMPARE (cache.history (path, "IK0ABC/P").qsos, 1);
    QCOMPARE (cache.history (path, "XXX").qsos, 1);  // il primo «<CALL:» del record, come field ()
    QCOMPARE (cache.history (path, "DL1AAA").qsos, 2);
    QCOMPARE (cache.history (path, "K1XYZ").name, QStringLiteral ("ABCD"));   // '\r' tolto come nel modo Text
  }

  // log riscritto con la stessa dimensione e la stessa data: le posizioni vecchie non finiscono piu' con <EOR>,
  // l'indice si rifa' da solo e la storia e' quella del log nuovo
  void logIndexRebuildsOnStaleOffsets ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    auto const path = dir.filePath ("log.adi");
    QByteArray const hdr {"log<EOH>\n"};
    QByteArray const a {"<CALL:6>KJ4KFJ <BAND:3>20m <EOR>\n"};
    QByteArray const b {"<CALL:5>I0ABC <BAND:3>40m <EOR>\n"};
    QByteArray a2 {a};
    a2.replace ("20m", "17m");
    {
      QFile f {path};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write (hdr + a + b);
    }
    LogCache cache;
    QCOMPARE (cache.history (path, "KJ4KFJ").lastBand, QStringLiteral ("20m"));
    auto const stamp = QFileInfo {path}.lastModified ();
    {
      QFile f {path};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write (hdr + b + a2);
      QVERIFY (f.flush ());
      QVERIFY (f.setFileTime (stamp, QFileDevice::FileModificationTime));
    }
    QFileInfo const fi {path};
    if (fi.lastModified () != stamp || fi.size () != hdr.size () + a.size () + b.size ())
      QSKIP ("data del file non reimpostabile al millisecondo");
    QCOMPARE (cache.history (path, "KJ4KFJ").lastBand, QStringLiteral ("17m"));
    QCOMPARE (cache.history (path, "I0ABC").lastBand, QStringLiteral ("40m"));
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
  // ---- voce 171: HamQTH con XML finti ----
  void hamqthFakeXml ()
  {
    auto const l = parseHamQth (hqLogin);
    QCOMPARE (l.sessionKey, QStringLiteral ("09b0ae90050be03c452ad235a1f2915ad684393c"));
    QVERIFY (!l.found ());
    QVERIFY (hamqthStep (true, l) == HamQthStep::Session);
    auto const f = parseHamQth (hqFound);
    QVERIFY (f.found ());
    QCOMPARE (f.call, QStringLiteral ("ZZ9FAKE"));
    QCOMPARE (f.name, QStringLiteral ("Mario Finto"));
    QCOMPARE (f.addr1, QStringLiteral ("Via Finta 2"));
    QCOMPARE (f.addr2, QStringLiteral ("80000 Citta Finta"));
    QCOMPARE (f.country, QStringLiteral ("Italy"));
    QCOMPARE (f.grid, QStringLiteral ("JN70CN"));
    QCOMPARE (f.service, QStringLiteral ("HamQTH"));
    QVERIFY (hamqthStep (false, f) == HamQthStep::Found);
    auto const s = qrzHtml (f);
    QVERIFY (s.contains ("Mario Finto"));
    QVERIFY (s.contains ("Via Finta 2, 80000 Citta Finta, Italy"));
    // senza adr_name il soprannome, senza adr_city la QTH
    auto const nick = parseHamQth ("<HamQTH><search><callsign>zz9a</callsign><nick>Pippo</nick><qth>Borgo</qth>"
                                   "<country>Italy</country></search></HamQTH>");
    QCOMPARE (nick.name, QStringLiteral ("Pippo"));
    QCOMPARE (nick.addr2, QStringLiteral ("Borgo"));
    QCOMPARE (nick.country, QStringLiteral ("Italy"));
    auto const n = parseHamQth (hqNotFound);
    QVERIFY (!n.found ());
    QCOMPARE (n.error, QStringLiteral ("Callsign not found"));
    QVERIFY (hamqthStep (false, n) == HamQthStep::NotFound);
    QVERIFY (qrzHtml (n).contains ("Callsign not found"));
    Qrz empty;
    empty.service = QStringLiteral ("HamQTH");
    QVERIFY (qrzHtml (empty).contains ("Not found on HamQTH"));
    QVERIFY (qrzHtml (Qrz {}).contains ("Not found on QRZ.com"));   // come prima della voce 171
    QVERIFY (hamqthStep (false, parseHamQth (hqExpired)) == HamQthStep::Expired);
    auto const bad = parseHamQth (hqBadLogin);
    QVERIFY (hamqthStep (true, bad) == HamQthStep::Failed);
    QVERIFY (hamqthStep (true, parseHamQth ({})) == HamQthStep::Failed);   // risposta vuota
    QVERIFY (hamqthStep (false, parseHamQth ({})) == HamQthStep::Failed);
  }

  void onlineChoiceAndUrls ()
  {
    // QRZ.com configurato: HamQTH non si interroga
    QVERIFY (onlineSource (true, true) == Online::Qrz);
    QVERIFY (onlineSource (true, false) == Online::Qrz);
    QVERIFY (onlineSource (false, true) == Online::HamQth);
    QVERIFY (onlineSource (false, false) == Online::None);
    QCOMPARE (onlineName (Online::HamQth), QStringLiteral ("HamQTH"));
    // password con «+ & = spazio %»: arriva al server identica
    QString const pw {QStringLiteral ("a+b&c=d e%f\u00e8")};
    auto const login = hamqthUrl ("utentefinto", pw, {}, "ZZ9FAKE");
    QCOMPARE (login.host (), QStringLiteral ("www.hamqth.com"));
    QCOMPARE (login.scheme (), QStringLiteral ("https"));
    QCOMPARE (item (login, "u"), QStringLiteral ("utentefinto"));
    QCOMPARE (item (login, "p"), pw);
    QVERIFY2 (login.toEncoded ().contains ("p=a%2Bb%26c%3Dd%20e%25f"), login.toEncoded ().constData ());
    QVERIFY (!QUrlQuery {login}.hasQueryItem ("callsign"));
    auto const search = hamqthUrl ("utentefinto", pw, "sessione1", "ZZ9FAKE");
    QCOMPARE (item (search, "id"), QStringLiteral ("sessione1"));
    QCOMPARE (item (search, "callsign"), QStringLiteral ("ZZ9FAKE"));
    QCOMPARE (item (search, "prg"), QStringLiteral ("NBMODES"));
    QVERIFY (!QUrlQuery {search}.hasQueryItem ("p"));   // con la sessione la password non viaggia
    // QRZ.com: stesso trattamento nel corpo della richiesta
    auto const body = qrzBody ("utentefinto", pw, {}, "ZZ9FAKE");
    QUrlQuery const bq {QString::fromLatin1 (body)};
    QCOMPARE (bq.queryItemValue ("password", QUrl::FullyDecoded), pw);
    QVERIFY (body.contains ("password=a%2Bb%26c%3Dd%20e%25f"));
    QCOMPARE (bq.queryItemValue ("agent"), QStringLiteral ("NBMODES-IC8TEM"));
    QCOMPARE (qrzBody ("u", "p", "chiave", "ZZ9FAKE"), QByteArray {"s=chiave&callsign=ZZ9FAKE"});
    // sessione HamQTH: rinnovata dopo 55 minuti (vale un'ora)
    auto const t0 = QDateTime::fromString ("2026-12-11T10:00:00Z", Qt::ISODate);
    QVERIFY (!hamqthSessionStale (t0, t0.addSecs (54 * 60)));
    QVERIFY (hamqthSessionStale (t0, t0.addSecs (55 * 60)));
    QVERIFY (hamqthSessionStale ({}, t0));
    QVERIFY (hamqthSessionStale (t0, t0.addSecs (-10)));   // orologio tornato indietro
  }

  // giro completo con la rete finta: accesso, ricerca, risultato in memoria
  void hamqthClientGood ()
  {
    FakeNet net;
    OnlineClient c;
    c.setNetwork (&net);
    Got g;
    listen (c, g);
    c.setAccess (Online::HamQth, "utentefinto", "passfinta");
    net.answers = {hqLogin, hqFound};
    c.lookup ("zz9fake");
    QTRY_COMPARE (g.count, 1);
    QCOMPARE (g.call, QStringLiteral ("ZZ9FAKE"));
    QVERIFY (g.data.found ());
    QCOMPARE (g.data.name, QStringLiteral ("Mario Finto"));
    QVERIFY (g.status.isEmpty ());
    QCOMPARE (net.urls.size (), 2);
    QCOMPARE (item (net.urls.at (0), "u"), QStringLiteral ("utentefinto"));
    QCOMPARE (item (net.urls.at (1), "id"), QStringLiteral ("09b0ae90050be03c452ad235a1f2915ad684393c"));
    QCOMPARE (item (net.urls.at (1), "callsign"), QStringLiteral ("ZZ9FAKE"));
    // di nuovo lo stesso: dalla memoria, nessuna richiesta
    c.lookup ("ZZ9FAKE");
    QCOMPARE (g.count, 2);
    QCOMPARE (net.urls.size (), 2);
    Qrz m;
    QVERIFY (c.cached ("zz9fake", &m));
    QCOMPARE (m.service, QStringLiteral ("HamQTH"));
    // un altro nominativo: la sessione c'e', solo la ricerca; non trovato resta in memoria
    net.answers = {hqNotFound};
    c.lookup ("ZZ9NONE");
    QTRY_COMPARE (g.count, 3);
    QCOMPARE (net.urls.size (), 3);
    QVERIFY (QUrlQuery {net.urls.at (2)}.hasQueryItem ("id"));
    QVERIFY (!g.data.found ());
    QCOMPARE (g.data.error, QStringLiteral ("Callsign not found"));
    QVERIFY (g.status.isEmpty ());
    QVERIFY (c.cached ("ZZ9NONE"));
    QCOMPARE (c.requests (), 3);
  }

  // sessione scaduta: nuovo accesso e di nuovo la ricerca, una volta sola
  void hamqthClientExpired ()
  {
    FakeNet net;
    OnlineClient c;
    c.setNetwork (&net);
    Got g;
    listen (c, g);
    c.setAccess (Online::HamQth, "utentefinto", "passfinta");
    net.answers = {hqLogin, hqNotFound};
    c.lookup ("ZZ9AAA");
    QTRY_COMPARE (g.count, 1);
    net.answers = {hqExpired, hqLogin, hqFound};
    c.lookup ("ZZ9FAKE");
    QTRY_COMPARE (g.count, 2);
    QVERIFY (g.data.found ());
    QVERIFY (g.status.isEmpty ());
    QCOMPARE (net.urls.size (), 5);
    QVERIFY (QUrlQuery {net.urls.at (2)}.hasQueryItem ("id"));   // ricerca: scaduta
    QVERIFY (QUrlQuery {net.urls.at (3)}.hasQueryItem ("u"));    // nuovo accesso
    QVERIFY (QUrlQuery {net.urls.at (4)}.hasQueryItem ("id"));   // ricerca
    // scade anche dopo il nuovo accesso: errore nel riquadro, niente giri senza fine
    net.answers = {hqExpired, hqLogin, hqExpired, hqLogin, hqFound};
    c.lookup ("ZZ9BBB");
    QTRY_COMPARE (g.count, 3);
    QCOMPARE (g.status, QStringLiteral ("Session does not exist or expired"));
    QCOMPARE (net.urls.size (), 8);
    QTest::qWait (50);
    QCOMPARE (net.urls.size (), 8);
    QVERIFY (!c.cached ("ZZ9BBB"));   // un errore non resta in memoria
    // sessione aperta da 56 minuti: prima un accesso nuovo, senza aspettare l'errore
    net.answers = {hqLogin, hqFound};
    c.lookup ("ZZ9CCC");
    QTRY_COMPARE (g.count, 4);
    auto const before = net.urls.size ();
    c.setSessionTime (QDateTime::currentDateTimeUtc ().addSecs (-56 * 60));
    net.answers = {hqLogin, hqFound};
    c.lookup ("ZZ9DDD");
    QTRY_COMPARE (g.count, 5);
    QCOMPARE (net.urls.size (), before + 2);
    QVERIFY (QUrlQuery {net.urls.at (before)}.hasQueryItem ("u"));
  }

  // utente o password sbagliati, rete assente: errore nel riquadro, nessun popup, nulla in memoria
  void hamqthClientErrors ()
  {
    FakeNet net;
    OnlineClient c;
    c.setNetwork (&net);
    Got g;
    listen (c, g);
    c.setAccess (Online::HamQth, "utentefinto", "Segreta+1");
    // server fuori servizio: errore di rete, non «rifiutato», e nel testo ne' password ne' utente (revisione)
    net.fail = true;
    c.lookup ("ZZ9FAKE");
    QTRY_COMPARE (g.count, 1);
    QVERIFY2 (g.status.contains ("finto non disponibile"), qPrintable (g.status));
    QVERIFY2 (g.status.contains ("https://www.hamqth.com/xml.php"), qPrintable (g.status));
    QVERIFY2 (!g.status.contains ("Segreta") && !g.status.contains ("utentefinto") && !g.status.contains ("p="),
              qPrintable (g.status));
    QVERIFY (!g.status.contains ("refused"));
    QCOMPARE (net.urls.size (), 1);
    // utente o password sbagliati: errore nel riquadro, niente in memoria
    net.fail = false;
    net.answers = {hqBadLogin};
    c.lookup ("ZZ9FAKE");
    QTRY_COMPARE (g.count, 2);
    QVERIFY (!g.data.found ());
    QVERIFY2 (g.status.contains ("Wrong user name or password"), qPrintable (g.status));
    QVERIFY (g.status.startsWith ("HamQTH access refused"));
    QCOMPARE (net.urls.size (), 2);
    QVERIFY (!c.cached ("ZZ9FAKE"));
    QVERIFY (c.session ().isEmpty ());
    // un altro nominativo con le stesse credenziali: nessun nuovo accesso (revisione: il servizio puo' bloccare)
    c.lookup ("ZZ9OTHER");
    QCOMPARE (g.count, 3);
    QCOMPARE (g.call, QStringLiteral ("ZZ9OTHER"));
    QVERIFY (g.status.startsWith ("HamQTH access refused"));
    QCOMPARE (net.urls.size (), 2);
    c.setAccess (Online::HamQth, "utentefinto", "Segreta+1");   // stesse credenziali: resta rifiutato
    c.lookup ("ZZ9OTHER");
    QCOMPARE (g.count, 4);
    QCOMPARE (net.urls.size (), 2);
    // password corretta: credenziali nuove, nuovo accesso
    c.setAccess (Online::HamQth, "utentefinto", "giusta");
    net.answers = {hqLogin, hqFound};
    c.lookup ("ZZ9FAKE");
    QTRY_COMPARE (g.count, 5);
    QVERIFY (g.data.found ());
    QCOMPARE (net.urls.size (), 4);
  }

  // QRZ.com configurato: si interroga solo QRZ.com; niente configurato: nessuna richiesta
  void qrzWinsAndNoAccessNoRequest ()
  {
    FakeNet net;
    OnlineClient c;
    c.setNetwork (&net);
    Got g;
    listen (c, g);
    c.setAccess (Online::None, {}, {});
    c.lookup ("ZZ9FAKE");
    QCOMPARE (g.count, 1);
    QCOMPARE (g.status, QStringLiteral ("not configured"));
    QCOMPARE (c.requests (), 0);
    QVERIFY (net.urls.isEmpty ());
    c.setAccess (onlineSource (true, true), "utentefinto", "passfinta");
    net.answers = {QByteArray {"<QRZDatabase><Callsign><call>zz9fake</call><fname>Mario</fname><name>Finto</name>"
                               "</Callsign><Session><Key>k1</Key></Session></QRZDatabase>"}};
    c.lookup ("ZZ9FAKE");
    QTRY_COMPARE (g.count, 2);
    QVERIFY (g.data.found ());
    QCOMPARE (g.data.service, QStringLiteral ("QRZ.com"));
    QCOMPARE (net.urls.size (), 1);
    QCOMPARE (net.urls.at (0).host (), QStringLiteral ("xmldata.qrz.com"));
    QVERIFY (QUrlQuery {QString::fromLatin1 (net.bodies.at (0))}.hasQueryItem ("username"));
    for (auto const& u : net.urls) QVERIFY (!u.host ().contains ("hamqth"));
    // chiave scaduta: QRZ.com risponde senza chiave -> nuovo accesso una volta
    net.answers = {QByteArray {"<QRZDatabase><Session><Error>Session Timeout</Error></Session></QRZDatabase>"},
                   QByteArray {"<QRZDatabase><Callsign><call>zz9b</call></Callsign><Session><Key>k2</Key></Session></QRZDatabase>"}};
    c.lookup ("ZZ9B");
    QTRY_COMPARE (g.count, 3);
    QVERIFY (g.data.found ());
    QCOMPARE (net.urls.size (), 3);
    QCOMPARE (QUrlQuery {QString::fromLatin1 (net.bodies.at (1))}.queryItemValue ("s"), QStringLiteral ("k1"));
    QVERIFY (QUrlQuery {QString::fromLatin1 (net.bodies.at (2))}.hasQueryItem ("username"));
  }

  // un nominativo nuovo mentre la richiesta e' in volo: una sola richiesta alla volta, poi il nuovo
  void oneRequestAtATime ()
  {
    FakeNet net;
    OnlineClient c;
    c.setNetwork (&net);
    Got g;
    QStringList calls;
    QObject::connect (&c, &OnlineClient::result, &c, [&calls] (QString const& call, Qrz const&, QString const&) {calls << call;});
    listen (c, g);
    c.setAccess (Online::HamQth, "utentefinto", "passfinta");
    net.answers = {hqLogin, hqFound};
    c.lookup ("ZZ9AAA");
    c.lookup ("ZZ9FAKE");          // l'accesso e' ancora in volo
    QCOMPARE (net.urls.size (), 1);
    QTRY_COMPARE (g.count, 1);
    QCOMPARE (calls, QStringList {"ZZ9FAKE"});
    QVERIFY (g.data.found ());
    QCOMPARE (net.urls.size (), 2);   // accesso + una ricerca: quella del nominativo nuovo
    QTest::qWait (50);
    QCOMPARE (net.urls.size (), 2);
  }

  // ---- voce 171: testo del fumetto della compatta (cty e log finti) ----
  void compactTipText ()
  {
    QVERIFY (tipHtml (Facts {}).isEmpty ());
    Facts f;                                       // DXCC mai lavorato, senza locatore
    f.call = "JA1XYZ";
    f.entity = "Japan";
    f.prefix = "JA";
    f.continent = "AS";
    f.cqZone = 25;
    f.ituZone = 45;
    f.band = "20m";
    f.newCall = true;
    f.newDxcc = true;
    auto const s = tipHtml (f);
    QVERIFY (s.startsWith ("<qt>"));               // Qt lo mostra come testo formattato
    QVERIFY (s.contains ("<b>JA1XYZ</b>"));
    QVERIFY (s.contains ("<b>Japan (JA) (new on 20m)</b>"));
    QVERIFY (s.contains ("font-size:11pt"));
    QVERIFY (!s.contains ("font-size:15pt"));
    QVERIFY (!s.contains ("Locator"));             // locatore assente: nessuna riga
    QVERIFY (s.contains ("never worked"));
    QVERIFY (s.contains ("More in View › Callsign info"));
    QVERIFY (html (f).contains ("font-size:15pt"));   // la finestra resta com'era
    Facts w;                                       // gia' lavorato, dal log finto
    w.call = "KJ4KFJ";
    w.grid = "EN74";
    w.entity = "United States";
    w.hist = history ("KJ4KFJ", nbm::logbook::parse (fakeLog).records);
    auto const t = tipHtml (w);
    QVERIFY (!t.contains ("<b>KJ4KFJ"));
    QVERIFY (t.contains ("EN74"));
    QVERIFY (t.contains ("2026-11-05 40m FT4"));
    QVERIFY (!t.contains ("QRZ.com"));
    // dati in linea gia' in memoria: in fondo, col nome della fonte
    auto const q = parseHamQth (hqFound);
    auto const o = tipHtml (w, q);
    QVERIFY (o.contains ("<b>HamQTH</b>"));
    QVERIFY (o.contains ("Mario Finto"));
    QVERIFY (o.indexOf ("Mario Finto") > o.indexOf ("2026-11-05"));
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
