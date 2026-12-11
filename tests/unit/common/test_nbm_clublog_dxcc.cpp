// IC8TEM-Claude (11/12, voce 34 seguito): stato DXCC da Club Log e avvisi su Telegram.
//  - logica pura: tabella prefisso -> numero ADIF, lettura della risposta JSON (forme diverse), unione con lo stato
//    del log locale, cache su disco, quando scaricare (6 ore, avvio, 30 minuti, errori), testo del messaggio
//    Telegram, codifica del modulo, pulizia dei segreti;
//  - rete SOLO verso un server FINTO dentro la prova (QTcpServer su 127.0.0.1): richiesta di Club Log (vecchia API e
//    API v1 con token), 403, invio Telegram, 401, coda piena. Credenziali inventate; si controlla che nessuna
//    riga del registro contenga password, chiave, e-mail o token.
#include <QtTest>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QSettings>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>

#include <functional>

#include "logbook/NbmClubLogDxcc.hpp"
#include "logbook/NbmDxccAdif.hpp"
#include "widgets/NbmClubLogDxccFetch.hpp"
#include "widgets/NbmRedact.hpp"
#include "widgets/NbmTelegram.hpp"

namespace
{
  // server HTTP finto: una risposta preparata per richiesta; ricorda richiesta (riga, intestazioni, corpo)
  class FakeServer final : public QObject
  {
  public:
    struct Reply {int status {200}; QByteArray body; QByteArray extraHeaders;};
    std::function<Reply (QByteArray const& head, QByteArray const& body)> handler;
    QList<QByteArray> heads, bodies;

    FakeServer ()
    {
      connect (&server_, &QTcpServer::newConnection, this, [this] {
          while (auto * s = server_.nextPendingConnection ())
            {
              auto buf = std::make_shared<QByteArray> ();
              connect (s, &QTcpSocket::readyRead, this, [this, s, buf] {
                  *buf += s->readAll ();
                  int const end = buf->indexOf ("\r\n\r\n");
                  if (end < 0) return;
                  auto const head = buf->left (end);
                  int len = 0;
                  for (auto const& l : head.split ('\n'))
                    if (l.toLower ().startsWith ("content-length:")) len = l.mid (15).trimmed ().toInt ();
                  if (buf->size () < end + 4 + len) return;
                  auto const body = buf->mid (end + 4, len);
                  heads << head;
                  bodies << body;
                  auto const r = handler ? handler (head, body) : Reply {};
                  QByteArray out = "HTTP/1.1 " + QByteArray::number (r.status) + " X\r\nContent-Type: application/json\r\n"
                    + r.extraHeaders + "Content-Length: " + QByteArray::number (r.body.size ())
                    + "\r\nConnection: close\r\n\r\n" + r.body;
                  s->write (out);
                  s->disconnectFromHost ();
                  buf->clear ();
                });
              connect (s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
            }
        });
      server_.listen (QHostAddress::LocalHost, 0);
    }
    QString base () const {return QStringLiteral ("http://127.0.0.1:%1").arg (server_.serverPort ());}
  private:
    QTcpServer server_;
  };

  QByteArray const kChartJson {"{\"339\": {\"20\": 1, \"40\": 2}, \"291\": {\"160\": 3, \"6\": 2, \"70\": 2}, \"1\": {\"20\": 0}}"};

  bool noSecret (QStringList const& lines, QStringList const& secrets)
  {
    for (auto const& l : lines)
      for (auto const& s : secrets)
        if (!s.isEmpty () && (l.contains (s) || l.contains (QString::fromLatin1 (QUrl::toPercentEncoding (s)))))
          {
            qWarning () << "segreto nel registro:" << l;
            return false;
          }
    return true;
  }
}

class TestNbmClubLogDxcc final : public QObject
{
  Q_OBJECT

  QNetworkAccessManager nam_;
  QTemporaryDir dir_;

private Q_SLOTS:
  void initTestCase ()
  {
    QVERIFY (dir_.isValid ());
  }

  void cleanup ()
  {
    nbm::clublog::current ().clear ();
  }

  // tabella prefisso cty.dat -> numero DXCC ADIF
  void adifTable ()
  {
    QCOMPARE (nbm::dxccAdifTableSize (), 346);
    QCOMPARE (nbm::dxccAdifFromPrefix ("I"), 248);
    QCOMPARE (nbm::dxccAdifFromPrefix ("IS"), 225);
    QCOMPARE (nbm::dxccAdifFromPrefix ("K"), 291);
    QCOMPARE (nbm::dxccAdifFromPrefix ("JA"), 339);
    QCOMPARE (nbm::dxccAdifFromPrefix ("3D2/c"), 489);   // minuscola come nel cty.dat
    QCOMPARE (nbm::dxccAdifFromPrefix ("IG9"), 248);     // solo WAE: numero del paese DXCC
    QCOMPARE (nbm::dxccAdifFromPrefix ("XX9ZZ"), 0);
  }

  void bandKeys ()
  {
    using namespace nbm::clublog;
    QCOMPARE (bandKey ("20"), QString {"20M"});
    QCOMPARE (bandKey ("6"), QString {"6M"});
    QCOMPARE (bandKey ("2m"), QString {"2M"});
    QCOMPARE (bandKey ("70"), QString {"70CM"});   // non esiste la banda dei 70 m
    QCOMPARE (bandKey ("23cm"), QString {"23CM"});
    QCOMPARE (bandKey ("sat"), QString {});
    QCOMPARE (bandKey ("2190"), QString {"2200M"});   // 136 kHz: «2200m» in WSJT-X
    QVERIFY (bandBit ("20m") >= 0);
    QCOMPARE (bands ().size (), 32);   // un bit per banda in un quint32
  }

  // risposta di Club Log in diverse forme
  void parseShapes ()
  {
    using namespace nbm::clublog;
    Chart c;
    QVERIFY (parse (kChartJson, c));
    QCOMPARE (c.entities.size (), 2);          // l'entita' 1 ha solo zeri: non lavorata
    QCOMPARE (c.workedCount (), 2);
    QCOMPARE (c.confirmedCount (), 2);
    auto const ja = c.entities.value (339);
    QVERIFY (ja.worked & (1u << bandBit ("20M")));
    QVERIFY (ja.confirmed & (1u << bandBit ("20M")));
    QVERIFY (ja.worked & (1u << bandBit ("40M")));
    QVERIFY (!(ja.confirmed & (1u << bandBit ("40M"))));
    QVERIFY (c.entities.value (291).worked & (1u << bandBit ("70CM")));
    QVERIFY (c.entities.value (291).confirmed & (1u << bandBit ("160M")));   // 3 = verificato = confermato

    Chart w;
    QVERIFY (parse ("{\"data\": {\"339\": {\"20m\": \"W\", \"15m\": \"C\"}}}", w));
    QVERIFY (w.entities.value (339).worked & (1u << bandBit ("20M")));
    QVERIFY (w.entities.value (339).confirmed & (1u << bandBit ("15M")));

    Chart a;
    QVERIFY (parse ("[{\"dxcc\": 248, \"bands\": {\"20\": 2}}, {\"dxcc\": \"291\", \"band\": \"40\", \"status\": 1}]", a));
    QVERIFY (a.entities.value (248).worked & (1u << bandBit ("20M")));
    QVERIFY (a.entities.value (291).confirmed & (1u << bandBit ("40M")));

    Chart e;
    QVERIFY (parse ("{}", e));                 // log vuoto: risposta valida
    QVERIFY (e.empty ());

    Chart keep;
    keep.entities.insert (1, {1, 0});
    QString err;
    QVERIFY (!parse ("Invalid callsign", keep, &err));
    QVERIFY (!err.isEmpty ());
    QVERIFY (!parse ("{\"error\": \"login rejected\"}", keep, &err));
    QCOMPARE (keep.entities.size (), 1);       // tabella vecchia intatta dopo una risposta sbagliata
  }

  // unione con il log locale: Club Log toglie gli ATNO falsi, non ne aggiunge
  void mergeWithLocal ()
  {
    using namespace nbm;
    clublog::Chart c;
    QVERIFY (clublog::parse (kChartJson, c));
    DxccStatus atno;
    atno.country = "Japan";
    QVERIFY (atno.atno ());
    auto const on20 = clublog::merge (atno, c, 339, "20m");
    QVERIFY (!on20.atno ());
    QVERIFY (!on20.newBand ());
    QVERIFY (on20.confirmedBand);
    QCOMPARE (dxccStatusText (on20, "20m"), QString {"Japan: confirmed on 20m (Club Log)"});
    auto const on15 = clublog::merge (atno, c, 339, "15m");
    QVERIFY (on15.newBand ());
    QCOMPARE (dxccStatusText (on15, "15m"), QString {"Japan: new on 15m (worked on 40m 20m, confirmed on Club Log)"});
    // entita' non nella tabella di Club Log, o numero sconosciuto: resta lo stato locale
    QVERIFY (clublog::merge (atno, c, 248, "20m").atno ());
    QVERIFY (clublog::merge (atno, c, 0, "20m").atno ());
    // il log locale vale sempre: lavorato in locale resta lavorato
    DxccStatus local = atno;
    local.worked = local.workedBand = true;
    local.bandsWorked << "10M";
    auto const m = clublog::merge (local, c, 339, "10m");
    QVERIFY (m.workedBand);
    QCOMPARE (m.bandsWorked, (QStringList {"40M", "20M", "10M"}));
  }

  void cacheRoundTrip ()
  {
    using namespace nbm::clublog;
    Chart c;
    QVERIFY (parse (kChartJson, c));
    c.call = "IC8TEST";
    c.fetchedMs = 1796944892873LL;
    auto const data = serialize (c);
    QVERIFY (!data.contains ("password"));
    Chart back;
    QVERIFY (deserialize (data, "ic8test", back));
    QCOMPARE (back.fetchedMs, c.fetchedMs);
    QCOMPARE (back.entities.size (), c.entities.size ());
    QCOMPARE (back.entities.value (339).confirmed, c.entities.value (339).confirmed);
    QVERIFY (!deserialize (data, "IZ0XXX", back));            // altro nominativo: cache ignorata
    QVERIFY (back.empty ());
    QVERIFY (!deserialize ("NBMODES clublog-dxcc 1\ncall IC8TEST\nfetched x\n", "IC8TEST", back));
    QVERIFY (!deserialize ("spazzatura", "IC8TEST", back));
  }

  // frequenza delle richieste: ogni 6 ore, all'avvio non prima di 30 minuti, pause dopo gli errori
  void schedule ()
  {
    using namespace nbm::clublog;
    qint64 const t0 = 1796944892873LL, min = 60 * 1000, hour = 60 * min;
    Schedule s;
    QCOMPARE (waitBeforeFetch (s, t0), 0LL);                  // mai scaricato: subito
    applyReply (s, 200, false, t0);
    s.lastAttemptMs = t0;
    QCOMPARE (waitBeforeFetch (s, t0 + min), 6 * hour - min);
    QCOMPARE (waitBeforeFetch (s, t0 + 10 * min, true), 20 * min);   // riavvio dopo 10 minuti: aspetta i 30
    QCOMPARE (waitBeforeFetch (s, t0 + 2 * hour, true), 0LL);        // riavvio dopo 2 ore: scarica
    QVERIFY (!manualAllowed (s, t0 + 4 * min));
    QVERIFY (manualAllowed (s, t0 + 5 * min));
    // 429 con Retry-After di 2 ore
    s.lastAttemptMs = t0 + 7 * hour;
    QCOMPARE (applyReply (s, 429, false, t0 + 7 * hour, 7200), Outcome::Retry);
    QCOMPARE (waitBeforeFetch (s, t0 + 7 * hour), 2 * hour);
    // rete giu': 30 minuti
    Schedule n;
    n.lastAttemptMs = t0;
    applyReply (n, 0, true, t0);
    QCOMPARE (waitBeforeFetch (n, t0), 30 * min);
    // credenziali rifiutate: fermo
    QCOMPARE (applyReply (n, 403, false, t0), Outcome::Stop);
    QCOMPARE (waitBeforeFetch (n, t0 + 100 * hour), -1LL);
    QVERIFY (!manualAllowed (n, t0 + 100 * hour));
    // errori di fila: la pausa raddoppia; 404 (nominativo non su Club Log): 24 ore
    Schedule d;
    applyReply (d, 500, false, t0);
    QCOMPARE (d.notBeforeMs - t0, 30 * min);
    applyReply (d, 500, false, t0);
    QCOMPARE (d.notBeforeMs - t0, 60 * min);
    applyReply (d, 0, true, t0);
    QCOMPARE (d.notBeforeMs - t0, 120 * min);
    applyReply (d, 404, false, t0);
    QCOMPARE (d.notBeforeMs - t0, 24 * hour);
    for (int i = 0; i < 20; ++i) applyReply (d, 500, false, t0);
    QCOMPARE (d.notBeforeMs - t0, 24 * hour);   // mai oltre le 24 ore
    applyReply (d, 200, false, t0);
    QCOMPARE (d.failures, 0);
    // orologio avanti all'ultimo scarico (PC partito con l'ora sbagliata): non resta bloccato
    Schedule c;
    c.lastAttemptMs = c.lastSuccessMs = t0 + 48 * hour;
    clampToNow (c, t0);
    QVERIFY (manualAllowed (c, t0 + 5 * min));
    QCOMPARE (waitBeforeFetch (c, t0, true), 30 * min);
  }

  // il paese lavorato su questa banda secondo Club Log esclude l'avviso senza contare nel log (CPU)
  void clubLogRulesOut ()
  {
    using namespace nbm::clublog;
    Chart c;
    QVERIFY (parse (kChartJson, c));
    QVERIFY (rulesOutAlert (c, 339, "20m", true));     // lavorato in 20 m
    QVERIFY (!rulesOutAlert (c, 339, "15m", true));    // nuovo sulla banda: si guarda il log
    QVERIFY (rulesOutAlert (c, 339, "15m", false));    // «nuovo sulla banda» spento e gia' lavorato: niente
    QVERIFY (!rulesOutAlert (c, 248, "20m", true));    // non in Club Log
    QVERIFY (!rulesOutAlert (c, 0, "20m", false));
  }

  void telegramPure ()
  {
    using namespace nbm::telegram;
    QString const token {"123456789:AAFakeTokenForTestsOnly_abcdefghijkl"};
    QVERIFY (validToken (token));
    QVERIFY (!validToken ("123:abc"));
    QVERIFY (!validToken ("123456789:AAFakeTokenForTestsOnly_abcdefghijkl/../x"));
    QVERIFY (validChatId ("123456789"));
    QVERIFY (validChatId ("-1001234567890"));
    QVERIFY (validChatId ("@nbmodes_test"));
    QVERIFY (!validChatId ("12 34"));
    auto const text = compose ("ATNO JA1ABC — Japan: never worked (ATNO)", "ic8test",
                               QDateTime {QDate {2026, 12, 11}, QTime {14, 5}, Qt::UTC});
    QCOMPARE (text, QString {"NBMODES IC8TEST 2026-12-11 14:05 UTC\nATNO JA1ABC — Japan: never worked (ATNO)"});
    QCOMPARE (compose (QString (5000, 'x'), "IC8TEST", QDateTime::currentDateTimeUtc ()).size (), 4096);
    QCOMPARE (sendUrl ("http://127.0.0.1:1/", token).toString (),
              QString {"http://127.0.0.1:1/bot123456789:AAFakeTokenForTestsOnly_abcdefghijkl/sendMessage"});
    auto const body = sendBody ("123", "a+b & c=d");
    QCOMPARE (body, QByteArray {"chat_id=123&text=a%2Bb%20%26%20c%3Dd&disable_web_page_preview=true"});

    RateLimit r;
    QCOMPARE (r.wait (0), 0LL);
    r.mark (0);
    QCOMPARE (r.wait (1000), 2000LL);
    for (int i = 1; i < 30; ++i) r.mark (i * 3000);
    QVERIFY (r.wait (100000) > 0);          // 30 messaggi nell'ultima ora: si aspetta
    QCOMPARE (r.wait (3600 * 1000 + 3000), 0LL);
  }

  void redact ()
  {
    auto const t = nbm::redactSecrets ("user=prova@example.invalid&p=pa%2Bss x prova%40example.invalid", {"prova@example.invalid", "pa+ss", "ab"});
    QVERIFY (!t.contains ("prova"));
    QVERIFY (!t.contains ("pa%2Bss"));
    QVERIFY (t.contains ("***"));
    // maiuscole/minuscole, forma dei moduli (spazio = +), segreto dentro un altro
    auto const u = nbm::redactSecrets ("PROVA@EXAMPLE.INVALID una+frase+segreta ciao123ciao", {"prova@example.invalid", "una frase segreta", "ciao", "ciao123ciao"});
    QVERIFY (!u.contains ("PROVA", Qt::CaseInsensitive));
    QVERIFY (!u.contains ("frase"));
    QVERIFY (!u.contains ("123"));
  }

  // ---- rete verso il server finto ----

  void fetchLegacy ()
  {
    FakeServer srv;
    srv.handler = [] (QByteArray const&, QByteArray const&) {return FakeServer::Reply {200, kChartJson, {}};};
    QStringList logged;
    auto const cache = dir_.filePath ("clublog-dxcc.txt");
    nbm::ClubLogDxccFetch f {&nam_, cache};
    f.setBaseUrl (srv.base ());
    f.setLogSink ([&logged] (QString const& l) {logged << l;});
    f.setCallProvider ([] {return QStringLiteral ("ic8test");});
    nbm::ClubLogDxccFetch::Credentials cred;
    cred.email = "prova@example.invalid";
    cred.password = "pa+ss&w=rd";
    cred.apiKey = "FINTA0123456789";
    f.setCredentialProvider ([cred] {return cred;});
    f.setStartupDelayMs (0);
    QSignalSpy spy {&f, &nbm::ClubLogDxccFetch::updated};
    f.setEnabled (true);                      // all'avvio, senza cache: parte (dopo il ritardo, qui 0)
    QVERIFY (spy.wait (10000));
    QCOMPARE (spy.at (0).at (0).toBool (), true);
    QCOMPARE (srv.heads.size (), 1);
    auto const head = srv.heads[0];
    QVERIFY (head.startsWith ("GET /json_dxccchart.php?"));
    QVERIFY (head.contains ("call=IC8TEST"));
    QVERIFY (head.contains ("password=pa%2Bss%26w%3Drd"));   // codificata per intero
    QVERIFY (head.contains ("mode=0"));
    QVERIFY (head.contains ("(IC8TEST)"));                   // User-Agent con il nominativo
    QCOMPARE (nbm::clublog::current ().workedCount (), 2);
    QVERIFY (QFile::exists (cache));
    QVERIFY (noSecret (logged, {cred.email, cred.password, cred.apiKey}));
    // frequenza: subito dopo, niente secondo scarico (ne' automatico ne' a mano)
    QVERIFY (!f.fetchNow ());
    QVERIFY (!spy.wait (1500));
    QCOMPARE (srv.heads.size (), 1);
    QVERIFY (nbm::clublog::waitBeforeFetch (f.schedule (), QDateTime::currentMSecsSinceEpoch ()) > 5 * 3600 * 1000);
    QFile c {cache};
    QVERIFY (c.open (QIODevice::ReadOnly));
    auto const onDisk = c.readAll ();
    QVERIFY (!onDisk.contains ("pa+ss") && !onDisk.contains ("FINTA0123"));
    // spento: tabella svuotata, gli avvisi tornano al solo log locale
    f.setEnabled (false);
    QVERIFY (nbm::clublog::current ().empty ());
    // riacceso: la cache (meno di 30 minuti) basta, nessuna richiesta all'avvio
    f.setEnabled (true);
    QCOMPARE (nbm::clublog::current ().workedCount (), 2);
    QVERIFY (!spy.wait (1500));
    QCOMPARE (srv.heads.size (), 1);
  }

  void fetchTokenApi ()
  {
    FakeServer srv;
    srv.handler = [] (QByteArray const&, QByteArray const&) {return FakeServer::Reply {200, "{\"data\": {\"248\": {\"20\": 2}}}", {}};};
    QStringList logged;
    nbm::ClubLogDxccFetch f {&nam_, dir_.filePath ("cache-token.txt")};
    f.setBaseUrl (srv.base ());
    f.setLogSink ([&logged] (QString const& l) {logged << l;});
    f.setCallProvider ([] {return QStringLiteral ("IC8TEST");});
    nbm::ClubLogDxccFetch::Credentials cred;
    cred.token = "cl_FINTO_token_0123456789";
    f.setCredentialProvider ([cred] {return cred;});
    f.setStartupDelayMs (0);
    QSignalSpy spy {&f, &nbm::ClubLogDxccFetch::updated};
    f.setEnabled (true);
    QVERIFY (spy.wait (10000));
    QVERIFY (spy.at (0).at (0).toBool ());
    QVERIFY (srv.heads[0].startsWith ("GET /api/v1/logs/IC8TEST/dxcc-matrix?date=0&mode=0"));
    QVERIFY (srv.heads[0].contains ("Authorization: Bearer cl_FINTO_token_0123456789"));
    QVERIFY (!srv.heads[0].contains ("password"));
    QCOMPARE (nbm::clublog::current ().entities.size (), 1);
    QVERIFY (noSecret (logged, {cred.token}));
  }

  // 403 con il server che ripete la richiesta nel testo: nel registro niente segreti; poi fermo
  void fetchRefused ()
  {
    FakeServer srv;
    srv.handler = [] (QByteArray const& head, QByteArray const&) {return FakeServer::Reply {403, "Login rejected: " + head.left (200), {}};};
    QStringList logged;
    nbm::ClubLogDxccFetch f {&nam_, dir_.filePath ("cache-403.txt")};
    f.setBaseUrl (srv.base ());
    f.setLogSink ([&logged] (QString const& l) {logged << l;});
    f.setCallProvider ([] {return QStringLiteral ("IC8TEST");});
    nbm::ClubLogDxccFetch::Credentials cred {"prova@example.invalid", "Segreta+123", "FINTA0123456789", {}};
    f.setCredentialProvider ([cred] {return cred;});
    f.setStartupDelayMs (0);
    QSignalSpy spy {&f, &nbm::ClubLogDxccFetch::updated};
    f.setEnabled (true);
    QVERIFY (spy.wait (10000));
    QCOMPARE (spy.at (0).at (0).toBool (), false);
    QVERIFY (f.schedule ().stopped);
    QVERIFY (nbm::clublog::current ().empty ());
    QVERIFY (noSecret (logged, {cred.email, cred.password, cred.apiKey}));
    QVERIFY (!f.statusText ().contains ("Segreta"));
    QVERIFY (!f.fetchNow ());                 // fermo fino a nuove credenziali
    QCOMPARE (srv.heads.size (), 1);
  }

  // il fermo dopo il 403 resta anche dopo un riavvio (nel .ini solo un'impronta), finche' le credenziali non cambiano
  void refusedSurvivesRestart ()
  {
    FakeServer srv;
    srv.handler = [] (QByteArray const&, QByteArray const&) {return FakeServer::Reply {403, "Login rejected", {}};};
    QSettings store {dir_.filePath ("stato.ini"), QSettings::IniFormat};
    nbm::ClubLogDxccFetch::Credentials cred {"prova@example.invalid", "Segreta+123", "FINTA0123456789", {}};
    auto make = [&] (nbm::ClubLogDxccFetch& f) {
        f.setBaseUrl (srv.base ());
        f.setLogSink ([] (QString const&) {});
        f.setCallProvider ([] {return QStringLiteral ("IC8TEST");});
        f.setCredentialProvider ([&cred] {return cred;});
        f.setStartupDelayMs (0);
        f.setStateStore (&store);
      };
    {
      nbm::ClubLogDxccFetch f {&nam_, dir_.filePath ("cache-r.txt")};
      make (f);
      QSignalSpy spy {&f, &nbm::ClubLogDxccFetch::updated};
      f.setEnabled (true);
      QVERIFY (spy.wait (10000));
      QVERIFY (f.schedule ().stopped);
    }
    store.sync ();
    QFile ini {dir_.filePath ("stato.ini")};
    QVERIFY (ini.open (QIODevice::ReadOnly));
    auto const text = ini.readAll ();
    QVERIFY (text.contains ("StopFp"));
    QVERIFY (!text.contains ("Segreta") && !text.contains ("FINTA") && !text.contains ("prova"));
    {
      nbm::ClubLogDxccFetch g {&nam_, dir_.filePath ("cache-r.txt")};
      make (g);
      g.setEnabled (true);                    // «riavvio» con le stesse credenziali: nessuna richiesta
      QVERIFY (g.schedule ().stopped);
      g.credentialsChanged ();                // OK nella finestra senza cambiare niente: resta fermo
      QVERIFY (g.schedule ().stopped);
      QTest::qWait (800);
      QCOMPARE (srv.heads.size (), 1);
      cred.password = "Nuova+456";
      g.credentialsChanged ();                // credenziali nuove: si riprova
      QVERIFY (!g.schedule ().stopped);
    }
  }

  // cambio del mio nominativo: la tabella del nominativo vecchio non vale piu'
  void callChange ()
  {
    FakeServer srv;
    srv.handler = [] (QByteArray const&, QByteArray const&) {return FakeServer::Reply {200, kChartJson, {}};};
    QString call {"IC8TEST"};
    nbm::ClubLogDxccFetch f {&nam_, dir_.filePath ("cache-call.txt")};
    f.setBaseUrl (srv.base ());
    f.setLogSink ([] (QString const&) {});
    f.setCallProvider ([&call] {return call;});
    nbm::ClubLogDxccFetch::Credentials cred;
    cred.token = "cl_FINTO_token_0123456789";
    f.setCredentialProvider ([cred] {return cred;});
    f.setStartupDelayMs (0);
    QSignalSpy spy {&f, &nbm::ClubLogDxccFetch::updated};
    f.setEnabled (true);
    QVERIFY (spy.wait (10000));
    QCOMPARE (nbm::clublog::current ().workedCount (), 2);
    f.callMaybeChanged ();                    // stesso nominativo: niente
    QCOMPARE (nbm::clublog::current ().workedCount (), 2);
    call = "IZ0XXX";
    f.callMaybeChanged ();
    QVERIFY (nbm::clublog::current ().empty ());   // la cache e' di IC8TEST
    // seconda revisione: il cambio di nominativo non fa partire una richiesta sotto i 30 minuti
    int const n = srv.heads.size ();
    QTest::qWait (800);
    QCOMPARE (srv.heads.size (), n);
  }

  // senza credenziali (o senza server in --test-mode): nessuna richiesta
  void fetchNoCredentials ()
  {
    FakeServer srv;
    QStringList logged;
    nbm::ClubLogDxccFetch f {&nam_, dir_.filePath ("cache-none.txt")};
    f.setBaseUrl (srv.base ());
    f.setLogSink ([&logged] (QString const& l) {logged << l;});
    f.setCallProvider ([] {return QStringLiteral ("IC8TEST");});
    f.setCredentialProvider ([] {return nbm::ClubLogDxccFetch::Credentials {};});
    f.setStartupDelayMs (0);
    f.setEnabled (true);
    QTest::qWait (800);
    QCOMPARE (srv.heads.size (), 0);
    QCOMPARE (logged.size (), 1);             // una riga sola
    nbm::ClubLogDxccFetch g {&nam_, dir_.filePath ("cache-none2.txt")};
    g.setBaseUrl ({});
    g.setLogSink ([] (QString const&) {});
    g.setCallProvider ([] {return QStringLiteral ("IC8TEST");});
    g.setCredentialProvider ([] {nbm::ClubLogDxccFetch::Credentials c; c.token = "cl_x_finto"; return c;});
    g.setStartupDelayMs (0);
    g.setEnabled (true);
    QTest::qWait (500);
    QVERIFY (g.statusText ().contains ("test mode"));
  }

  void telegramSend ()
  {
    QString const token {"123456789:AAFakeTokenForTestsOnly_abcdefghijkl"};
    FakeServer srv;
    srv.handler = [] (QByteArray const&, QByteArray const&) {return FakeServer::Reply {200, "{\"ok\":true,\"result\":{}}", {}};};
    QStringList logged;
    nbm::TelegramSender tg {&nam_};
    tg.setBaseUrl (srv.base ());
    tg.setLogSink ([&logged] (QString const& l) {logged << l;});
    QVERIFY (!tg.send ("niente"));            // non configurato: scartato
    tg.setCredentials (token, "424242");
    QSignalSpy spy {&tg, &nbm::TelegramSender::finished};
    QVERIFY (tg.send (nbm::telegram::compose ("ATNO JA1ABC — Japan: never worked (ATNO)", "IC8TEST",
                                              QDateTime::currentDateTimeUtc ())));
    QVERIFY (spy.wait (10000));
    QVERIFY (spy.at (0).at (0).toBool ());
    QVERIFY (srv.heads[0].startsWith ("POST /bot" + token.toLatin1 () + "/sendMessage "));
    QVERIFY (srv.bodies[0].startsWith ("chat_id=424242&text=NBMODES%20IC8TEST%20"));
    QVERIFY (srv.bodies[0].contains ("JA1ABC"));
    QVERIFY (noSecret (logged, {token}));
  }

  void telegramRefusedAndQueue ()
  {
    QString const token {"123456789:AAFakeTokenForTestsOnly_abcdefghijkl"};
    FakeServer srv;
    // il server rimanda il token nel testo d'errore: va tolto prima del registro e dello schermo
    srv.handler = [token] (QByteArray const&, QByteArray const&) {
        return FakeServer::Reply {401, "{\"ok\":false,\"error_code\":401,\"description\":\"Unauthorized " + token.toLatin1 () + "\"}", {}};
      };
    QStringList logged;
    nbm::TelegramSender tg {&nam_};
    tg.setBaseUrl (srv.base ());
    tg.setLogSink ([&logged] (QString const& l) {logged << l;});
    bool done = false, okRes = true;
    QString detail;
    tg.test (token, "424242", "prova", [&] (bool ok, QString d) {done = true; okRes = ok; detail = d;});
    QTRY_VERIFY_WITH_TIMEOUT (done, 10000);
    QVERIFY (!okRes);
    QVERIFY (detail.startsWith ("Unauthorized"));
    QVERIFY (!detail.contains (token));
    QVERIFY (noSecret (logged, {token}));
    QVERIFY (!tg.refused ());                 // la prova usava un token non ancora salvato
    // coda: una in viaggio (o in attesa del freno) + 5 in coda; le altre scartate
    tg.setCredentials (token, "424242");
    int accepted = 0;
    for (int i = 0; i < 8; ++i) accepted += tg.send (QStringLiteral ("avviso %1").arg (i)) ? 1 : 0;
    QVERIFY (accepted <= 6);
    QVERIFY (accepted >= 5);
    QVERIFY (tg.queued () <= 5);
    // il freno dei 3 s: subito dopo non parte un'altra richiesta
    int const before = srv.heads.size ();
    QTest::qWait (1000);
    QVERIFY (srv.heads.size () <= before + 1);
    // al primo 401 col token salvato: niente altri invii (coda svuotata) finche' non cambia il token
    QTRY_VERIFY_WITH_TIMEOUT (tg.refused (), 10000);
    QCOMPARE (tg.queued (), 0);
    QVERIFY (!tg.send ("ancora"));
    // seconda revisione: 403 risolto in Telegram (bot avviato): una «Prova» riuscita con gli stessi dati toglie il fermo
    tg.setCredentials (token, "424242");
    QVERIFY (tg.refused ());
    srv.handler = [] (QByteArray const&, QByteArray const&) {return FakeServer::Reply {200, "{\"ok\":true,\"result\":{}}", {}};};
    done = false;
    tg.test (token, "424242", "prova", [&] (bool ok, QString) {done = true; okRes = ok;});
    QTRY_VERIFY_WITH_TIMEOUT (done, 10000);
    QVERIFY (okRes);
    QVERIFY (!tg.refused ());
    // chat ID sbagliato: 400 «chat not found» ferma gli invii come un 403
    srv.handler = [] (QByteArray const&, QByteArray const&) {
        return FakeServer::Reply {400, "{\"ok\":false,\"error_code\":400,\"description\":\"Bad Request: chat not found\"}", {}};
      };
    QVERIFY (tg.send ("avviso"));
    QTRY_VERIFY_WITH_TIMEOUT (tg.refused (), 10000);
    // piu' clic su «Prova»: una sola prova in coda, le altre rifiutate subito
    int fails = 0;
    for (int i = 0; i < 3; ++i) tg.test (token, "424242", "prova", [&fails] (bool ok, QString) {if (!ok) ++fails;});
    QVERIFY (fails >= 2);
    QVERIFY (tg.queued () <= 1);
    tg.setCredentials ("987654321:AAAnotherFakeTokenForTests_abcdefgh", "424242");
    QVERIFY (!tg.refused ());
  }
};

QTEST_MAIN (TestNbmClubLogDxcc);

#include "test_nbm_clublog_dxcc.moc"
