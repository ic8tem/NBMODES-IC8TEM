// IC8TEM-Claude (10/12, voce 203, idea da wavelog/WaveLogGate): coda dei QSO per Wavelog/Cloudlog.
// Nessun server vero: le risposte arrivano da un QNetworkAccessManager finto, la chiave e' inventata.
#include <QtTest>

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTemporaryDir>
#include <QTimer>

#include "Network/Cloudlog.hpp"
#include "Network/NbmWavelogKey.hpp"
#include "widgets/NbmWavelogQueue.hpp"

namespace
{
  QString const kFakeKey {QStringLiteral ("cl0123456789abcdef-finta")};

  class Conf final : public CloudlogConfiguration
  {
  public:
    QString key {kFakeKey};
    QString cloudlog_api_url () const override {return QStringLiteral ("http://wavelog.test");}
    QString cloudlog_api_key () const override {return key;}
    qint32 cloudlog_api_station_id () const override {return 3;}
  };

  struct Resp {int status; QByteArray body; QNetworkReply::NetworkError error;};

  class Reply final : public QNetworkReply
  {
    Q_OBJECT
  public:
    Reply (QNetworkRequest const& rq, Resp const& r, QObject * parent) : QNetworkReply {parent}, data_ {r.body}
    {
      setRequest (rq);
      setUrl (rq.url ());
      setOpenMode (QIODevice::ReadOnly);
      if (r.status) setAttribute (QNetworkRequest::HttpStatusCodeAttribute, r.status);
      if (r.error != QNetworkReply::NoError) setError (r.error, QStringLiteral ("errore finto ") + kFakeKey);
      QTimer::singleShot (0, this, [this] {setFinished (true); Q_EMIT readyRead (); Q_EMIT finished ();});
    }
    void abort () override {}
    qint64 bytesAvailable () const override {return data_.size () - off_ + QNetworkReply::bytesAvailable ();}
  protected:
    qint64 readData (char * b, qint64 max) override
    {
      auto const left = data_.size () - off_;
      if (left <= 0) return -1;
      auto const n = qMin (max, qint64 (left));
      memcpy (b, data_.constData () + off_, size_t (n));
      off_ += n;
      return n;
    }
  private:
    QByteArray data_;
    qint64 off_ {0};
  };

  class Nam final : public QNetworkAccessManager
  {
    Q_OBJECT
  public:
    QList<Resp> next;
    QList<QByteArray> payloads;
  protected:
    QNetworkReply * createRequest (Operation, QNetworkRequest const& rq, QIODevice * out) override
    {
      payloads << (out ? out->readAll () : QByteArray {});
      auto const r = next.isEmpty () ? Resp {0, {}, QNetworkReply::ConnectionRefusedError} : next.takeFirst ();
      return new Reply {rq, r, this};
    }
  };
}

class TestNbmWavelogQueue final : public QObject
{
  Q_OBJECT

private:
  Q_SLOT void outcomeTable ()
  {
    using nbm::wavelog::Outcome;
    using S = Cloudlog::UploadStatus;
    QCOMPARE (nbm::wavelog::outcome (S::Success, 201), Outcome::Done);
    QCOMPARE (nbm::wavelog::outcome (S::Rejected, 200), Outcome::Drop);        // doppione, ADIF non valido
    QCOMPARE (nbm::wavelog::outcome (S::NetworkError, 0), Outcome::Retry);     // rete giu'
    QCOMPARE (nbm::wavelog::outcome (S::UnexpectedResponse, 200), Outcome::Retry);
    QCOMPARE (nbm::wavelog::outcome (S::HttpError, 500), Outcome::Retry);
    QCOMPARE (nbm::wavelog::outcome (S::HttpError, 503), Outcome::Retry);
    QCOMPARE (nbm::wavelog::outcome (S::HttpError, 401), Outcome::Retry);      // chiave da correggere: il QSO resta
    QCOMPARE (nbm::wavelog::outcome (S::HttpError, 403), Outcome::Retry);
    QCOMPARE (nbm::wavelog::outcome (S::HttpError, 429), Outcome::Retry);
    QCOMPARE (nbm::wavelog::outcome (S::HttpError, 400), Outcome::Drop);
    QCOMPARE (nbm::wavelog::outcome (S::HttpError, 422), Outcome::Drop);
    // risposta 2xx strana: si riprova, alla terza volta per lo stesso QSO si scarta (non blocca la coda)
    QCOMPARE (nbm::wavelog::outcome (S::UnexpectedResponse, 201, 1), Outcome::Retry);
    QCOMPARE (nbm::wavelog::outcome (S::UnexpectedResponse, 201, 3), Outcome::Drop);
    QCOMPARE (nbm::wavelog::outcome (S::UnexpectedResponse, 0, 9), Outcome::Retry);
  }

  Q_SLOT void redactRemovesKey ()
  {
    auto const t = nbm::wavelog::redact (QStringLiteral ("Reason: key ") + kFakeKey + QStringLiteral (" invalid"), kFakeKey);
    QVERIFY (!t.contains (kFakeKey));
    QVERIFY (!t.contains (kFakeKey.left (8)));
    QVERIFY (t.contains (QStringLiteral ("***")));
    QVERIFY (!nbm::wavelog::redact (QStringLiteral ("bearer WL2_ABCDEFGHIJ"), QStringLiteral ("wl2_abcdefghij")).contains (QStringLiteral ("ABCDEFGH")));
    QCOMPARE (nbm::wavelog::redact (QStringLiteral ("nessuna chiave"), QString {}), QStringLiteral ("nessuna chiave"));
  }

  Q_SLOT void helpers ()
  {
    QCOMPARE (nbm::wavelog::oneLine ("<call:4>IK1A\r\n<band:3>20m <eor>\n"), QStringLiteral ("<call:4>IK1A  <band:3>20m <eor>"));
    // spazi in fondo all'ultimo campo conservati (STX_STRING «1A EMA »), a capo tolti
    QCOMPARE (nbm::wavelog::oneLine ("  <stx_string:7>1A EMA \r\n"), QStringLiteral ("<stx_string:7>1A EMA "));
    QCOMPARE (nbm::wavelog::retryDelayMs (0), 2 * 60000);
    QCOMPARE (nbm::wavelog::retryDelayMs (1), 4 * 60000);
    QCOMPARE (nbm::wavelog::retryDelayMs (3), 16 * 60000);
    QCOMPARE (nbm::wavelog::retryDelayMs (4), 30 * 60000);
    QCOMPARE (nbm::wavelog::retryDelayMs (50), 30 * 60000);
  }

  // La richiesta che parte: JSON con chiave, profilo di stazione e ADIF chiuso da <eor> (API v1)
  Q_SLOT void composesRequest ()
  {
    auto const p = QJsonDocument::fromJson (Cloudlog::qsoUploadPayload (kFakeKey, 3, "<call:4>IK1A <gridsquare:4>JN45")).object ();
    QCOMPARE (p.value ("key").toString (), kFakeKey);
    QCOMPARE (p.value ("station_profile_id").toString (), QStringLiteral ("3"));
    QCOMPARE (p.value ("type").toString (), QStringLiteral ("adif"));
    QCOMPARE (p.value ("string").toString (), QStringLiteral ("<call:4>IK1A <gridsquare:4>JN45<eor>"));
  }

  Q_SLOT void queueKeepsWhatFails ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    auto const file = dir.filePath ("wavelog-in-coda.adi");
    Conf conf;
    Nam nam;
    Cloudlog cl {&conf, &nam};
    cl.setUploadWarningsShown (false);
    bool on = true;
    nbm::wavelog::Queue q {&cl, &conf, [&on] {return on;}, file};
    QSignalSpy spy {&q, &nbm::wavelog::Queue::status};

    // 1) server giu': il QSO resta nel file, messaggio senza chiave
    nam.next << Resp {503, "busy", QNetworkReply::ServiceUnavailableError};
    nam.next << Resp {503, "busy", QNetworkReply::ServiceUnavailableError};   // eventuale ripiego http
    q.submit ("<call:4>IK1A <eor>");
    QVERIFY (spy.wait (2000));
    QCOMPARE (spy.last ().at (0).toBool (), false);
    QVERIFY (!spy.last ().at (1).toString ().contains (kFakeKey));
    QCOMPARE (q.pending (), 1);
    QCOMPARE (nbm::wavelog::loadQueue (file), QStringList {QStringLiteral ("<call:4>IK1A <eor>")});
    QVERIFY (nbm::wavelog::saveQueue (file + "2", {QStringLiteral ("<x:3>ab ")}));
    QCOMPARE (nbm::wavelog::loadQueue (file + "2"), QStringList {QStringLiteral ("<x:3>ab ")});

    // 2) una nuova istanza (riavvio) ritrova la coda
    {
      Cloudlog cl2 {&conf, &nam};
      nbm::wavelog::Queue q2 {&cl2, &conf, [] {return false;}, file};
      QCOMPARE (q2.pending (), 1);
      auto const n = nam.payloads.size ();
      q2.pump ();   // invio spento: non parte nulla
      QCOMPARE (nam.payloads.size (), n);
    }

    // 3) un QSO nuovo fa ripartire anche il vecchio, uno alla volta, nell'ordine
    auto const before = nam.payloads.size ();
    nam.next.clear ();
    nam.next << Resp {201, R"({"status":"created"})", QNetworkReply::NoError};
    nam.next << Resp {201, R"({"status":"created"})", QNetworkReply::NoError};
    spy.clear ();
    q.submit ("<call:4>IK2B <eor>");
    QTRY_COMPARE_WITH_TIMEOUT (q.pending (), 0, 3000);
    QCOMPARE (nam.payloads.size (), before + 2);
    QVERIFY (QJsonDocument::fromJson (nam.payloads.at (before)).object ().value ("string").toString ().contains ("IK1A"));
    QVERIFY (QJsonDocument::fromJson (nam.payloads.at (before + 1)).object ().value ("string").toString ().contains ("IK2B"));
    QVERIFY (!QFile::exists (file));   // coda vuota: file tolto

    // 4) QSO rifiutato dal server (doppione): scartato, la coda non si blocca
    nam.next << Resp {200, R"({"status":"failed","reason":"Duplicate"})", QNetworkReply::NoError};
    nam.next << Resp {201, R"({"status":"created"})", QNetworkReply::NoError};
    spy.clear ();
    q.submit ("<call:4>IK3C <eor>");
    q.submit ("<call:4>IK4D <eor>");
    QTRY_COMPARE_WITH_TIMEOUT (q.pending (), 0, 3000);
    QCOMPARE (spy.first ().at (0).toBool (), false);

    // 5) invio spento nelle Impostazioni: il QSO resta in coda e non parte
    on = false;
    auto const sent = nam.payloads.size ();
    q.submit ("<call:4>IK5E <eor>");
    QTest::qWait (100);
    QCOMPARE (nam.payloads.size (), sent);
    QCOMPARE (q.pending (), 1);
  }

  // voce 940: QSO corretto nel log mentre aspetta, e mentre e' in viaggio
  Q_SLOT void correctedWhileWaiting ()
  {
    QTemporaryDir dir;
    auto const file = dir.filePath ("wavelog-in-coda.adi");
    QString const base {"<call:4>%1 <qso_date:8>20270101 <time_on:6>101500 <band:3>20m <mode:3>FT8"};
    Conf conf;
    Nam nam;
    Cloudlog cl {&conf, &nam};
    cl.setUploadWarningsShown (false);
    bool on = false;
    nbm::wavelog::Queue q {&cl, &conf, [&on] {return on;}, file};
    q.submit ((base.arg ("IK1A") + " <eor>").toUtf8 ());
    auto const one = [&base] (char const * from, char const * to) {return nbm::qsofix::fixes ({qMakePair (base.arg (from), base.arg (to))});};
    QVERIFY (q.correct (one ("IK9Z", "IK9Y")).isEmpty ());
    QCOMPARE (q.correct (one ("IK1A", "IK1B")).size (), 1);
    QCOMPARE (nbm::wavelog::loadQueue (file), QStringList {base.arg ("IK1B").replace ("call", "CALL") + " <eor>"});
    on = true;
    nam.next << Resp {200, R"({"status":"failed","reason":"bad"})", QNetworkReply::NoError};
    nam.next << Resp {201, R"({"status":"created"})", QNetworkReply::NoError};
    q.pump ();
    QVERIFY (q.correct (one ("IK1B", "IK1C")).isEmpty ());   // gia' partito
    QTRY_COMPARE_WITH_TIMEOUT (q.pending (), 0, 3000);             // rifiutato quello vecchio, mandato quello giusto
    QCOMPARE (nam.payloads.size (), 2);
    QVERIFY (nam.payloads.at (0).contains ("IK1B"));
    QVERIFY (nam.payloads.at (1).contains ("IK1C"));
  }

  // IC8TEM-Claude (22/12, voce 604, IK0LYL su Mac): all'avvio il portachiavi si apre solo se Wavelog ha un indirizzo; se
  // manca si apre con le Impostazioni, una volta sola
  Q_SLOT void keychainAtStartOnlyWithAnAddress ()
  {
    nbm::WavelogKey never;   // mai configurato
    QVERIFY (!never.atStart (QString {}));
    QVERIFY (!never.atStart (QStringLiteral ("  ")));
    QVERIFY (never.atSettings ());    // la casella mostra la chiave salvata, se c'e'
    QVERIFY (!never.atSettings ());   // gia' letta

    nbm::WavelogKey used;
    QVERIFY (used.atStart (QStringLiteral ("https://wavelog.test")));
    QVERIFY (!used.atSettings ());

    QVERIFY (!nbm::WavelogKey {}.atSettings ());   // chiave ancora nel .ini, o nessun portachiavi: niente da leggere
  }
};

QTEST_MAIN (TestNbmWavelogQueue)
#include "test_nbm_wavelog_queue.moc"
