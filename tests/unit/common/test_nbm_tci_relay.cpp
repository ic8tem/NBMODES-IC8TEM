// IC8TEM-Claude (19/12, voce 525, IC8TEM: «il server tci per altre applicazioni deve avere la porta modificabile. e poi
// deve transitare sia audio sia comandi cat»): porta del server TCI, audio RX ai programmi collegati, comandi CAT.
#include <QtTest>
#include <QApplication>
#include <QWebSocket>
#include <QTcpServer>
#include <QHostAddress>
#include <QtEndian>
#include <cstring>

#include "widgets/NbmTciRelay.hpp"
#include "widgets/NbmRigServer.hpp"
#include "widgets/NbmTciServerParams.hpp"   // voce 525 seguito
#include <QTemporaryDir>
#include <QSettings>
#include <QSpinBox>
#include <QComboBox>
#include <QCheckBox>
#include "Transceiver/NbmRigShare.hpp"

using namespace nbm::tcirelay;

namespace
{
  quint32 word (QByteArray const& f, int i) {return qFromLittleEndian<quint32> (reinterpret_cast<uchar const *> (f.constData ()) + 4 * i);}
  float floatAt (QByteArray const& f, int i)
  {
    quint32 const u = qFromLittleEndian<quint32> (reinterpret_cast<uchar const *> (f.constData ()) + kHeaderSize + 4 * i);
    float v;
    std::memcpy (&v, &u, 4);
    return v;
  }
}

class TestNbmTciRelay : public QObject
{
  Q_OBJECT
private slots:
  void portChecks ()
  {
    QCOMPARE (portIssue (41001, 40001, 4532, false), PortIssue::None);
    QCOMPARE (portIssue (80, 0, 4532, false), PortIssue::OutOfRange);
    QCOMPARE (portIssue (70000, 0, 4532, false), PortIssue::OutOfRange);
    QCOMPARE (portIssue (40001, 40001, 4532, false), PortIssue::SameAsRadio);
    QCOMPARE (portIssue (40001, 0, 4532, false), PortIssue::None);   // radio non TCI: 40001 va bene
    QCOMPARE (portIssue (4532, 0, 4532, false), PortIssue::SameAsRigctld);
    QCOMPARE (portIssue (41002, 40001, 4532, true), PortIssue::Busy);
  }

  void radioPortFromRigKey ()
  {
    using nbm::rigshare::key;
    QCOMPARE (localRadioTciPort (key ("TCI-client1", true, "localhost:40001", false, {})), 40001);
    QCOMPARE (localRadioTciPort (key ("TCI-client2", true, "127.0.0.1:50001#2", false, {})), 50001);
    QCOMPARE (localRadioTciPort (key ("TCI-client1", true, "", false, {})), 40001);
    QCOMPARE (localRadioTciPort (key ("TCI-client1", true, "192.168.1.10:40001", false, {})), 0);   // altro PC
    QCOMPARE (localRadioTciPort (key ("IC-7300", false, {}, true, "COM4")), 0);
    QCOMPARE (localRadioTciPort (QString {}), 0);
  }

  void resamplerSameRateIsCopy ()
  {
    Resampler r;
    r.setRate (12000);
    qint16 const in[4] = {0, 16384, -16384, 32767};
    std::vector<float> out;
    r.feed (in, 4, out);
    QCOMPARE (out.size (), std::size_t {4});
    QCOMPARE (out[1], 0.5f);
    QCOMPARE (out[2], -0.5f);
  }

  void resamplerIsContinuousAcrossBlocks ()
  {
    std::vector<qint16> in (1000);
    for (int i = 0; i < 1000; ++i) in[i] = qint16 (10000 * std::sin (i * 0.05));
    for (quint32 rate : {24000u, 48000u})
      {
        Resampler whole, parts;
        whole.setRate (rate);
        parts.setRate (rate);
        std::vector<float> a, b;
        whole.feed (in.data (), 1000, a);
        parts.feed (in.data (), 333, b);
        parts.feed (in.data () + 333, 400, b);
        parts.feed (in.data () + 733, 267, b);
        QCOMPARE (b.size (), a.size ());
        for (std::size_t i = 0; i < a.size (); ++i) QVERIFY2 (std::fabs (a[i] - b[i]) < 1e-5f, qPrintable (QString::number (i)));
        // 1000 campioni a 12000 Hz: dal primo all'ultimo campione (999 intervalli), estremi compresi
        QCOMPARE (int (a.size ()), int (999 * rate / 12000) + 1);
      }
  }

  void frameFormats ()
  {
    float const mono[3] = {0.5f, -1.f, 2.f};   // 2.f si taglia a 1
    AudioFormat f;
    f.rate = 48000; f.type = Float32; f.channels = 2;
    auto fr = rxAudioFrame (0, f, mono, 3);
    QCOMPARE (fr.size (), int (kHeaderSize + 3 * 2 * 4));
    QCOMPARE (word (fr, 0), 0u);         // ricevitore
    QCOMPARE (word (fr, 1), 48000u);     // frequenza
    QCOMPARE (word (fr, 2), 3u);         // float32
    QCOMPARE (word (fr, 5), 6u);         // valori (3 campioni x 2 canali)
    QCOMPARE (word (fr, 6), 1u);         // RX_AUDIO
    QCOMPARE (word (fr, 7), 2u);         // canali
    QCOMPARE (floatAt (fr, 0), 0.5f);
    QCOMPARE (floatAt (fr, 1), 0.5f);
    QCOMPARE (floatAt (fr, 2), -1.f);
    QCOMPARE (floatAt (fr, 5), 1.f);
    f.type = Int16; f.channels = 1;
    fr = rxAudioFrame (0, f, mono, 3);
    QCOMPARE (fr.size (), int (kHeaderSize + 3 * 2));
    QCOMPARE (qFromLittleEndian<qint16> (reinterpret_cast<uchar const *> (fr.constData ()) + kHeaderSize), qint16 (16384));
    f.type = Int24;
    fr = rxAudioFrame (0, f, mono, 3);
    QCOMPARE (fr.size (), int (kHeaderSize + 3 * 3));
    auto const * p = reinterpret_cast<uchar const *> (fr.constData ()) + kHeaderSize + 3;   // -1 -> -8388607
    qint32 const s = qint32 (quint32 (p[0]) | quint32 (p[1]) << 8 | quint32 (p[2]) << 16 | (p[2] & 0x80 ? 0xff000000u : 0u));
    QCOMPARE (s, -8388607);
    f.type = Int32;
    fr = rxAudioFrame (0, f, mono, 3);
    QCOMPARE (fr.size (), int (kHeaderSize + 3 * 4));
    QCOMPARE (clampFrames (100000, 2), 4096u);
    QCOMPARE (clampFrames (0, 1), 1u);
  }

  void blockCursorSendsOnlyNewSamples ()
  {
    BlockCursor c;
    QCOMPARE (c.freshFrom (1, 0, 100), 0);
    QCOMPARE (c.freshFrom (1, 100, 50), 0);    // di seguito
    QCOMPARE (c.freshFrom (1, 120, 50), 30);   // 120-150 gia' mandati
    QCOMPARE (c.freshFrom (1, 0, 100), 100);   // tutto vecchio
    QCOMPARE (c.freshFrom (2, 0, 80), 0);      // periodo nuovo
    QCOMPARE (c.end, 80);
  }

  void catCommands ()
  {
    qint64 freq = 14074000;
    qint64 txf = 0;
    bool split = false, tx = false;
    QString mode {"PKTUSB"};
    nbm::RigView v;
    v.frequency = [&] {return freq;};
    v.setFrequency = [&] (qint64 hz) {if (tx) return false; freq = hz; return true;};
    v.mode = [&] {return mode;};
    v.ptt = [&] {return tx;};
    v.txFrequency = [&] {return txf;};
    v.split = [&] {return split;};
    nbm::TciServer s {v};
    QVERIFY (s.greeting ().contains ("vfo:0,1,14074000;"));
    QVERIFY (s.greeting ().contains ("split_enable:0,false;"));
    QCOMPARE (s.reply ("vfo:0,1"), QStringList {"vfo:0,1,14074000;"});
    split = true; txf = 14075000;
    QCOMPARE (s.reply ("vfo:0,1"), QStringList {"vfo:0,1,14075000;"});
    QCOMPARE (s.reply ("vfo:0,1,14080000"), QStringList {"vfo:0,1,14075000;"});   // VFO di TX: lo decide NBMODES
    QCOMPARE (freq, qint64 {14074000});
    QCOMPARE (s.reply ("split_enable:0,false"), QStringList {"split_enable:0,true;"});
    // il modo resta di NBMODES: la risposta e' il modo reale della radio
    QCOMPARE (s.reply ("modulation:0,lsb"), QStringList {"modulation:0,digu;"});
    mode = "PKTLSB";
    QCOMPARE (s.reply ("modulation:0"), QStringList {"modulation:0,digl;"});
    mode = "USB";
    QCOMPARE (s.reply ("modulation:0,cw"), QStringList {"modulation:0,usb;"});
    tx = true;
    QCOMPARE (s.reply ("vfo:0,0,7074000"), QStringList {"vfo:0,0,14074000;"});
    // il PTT resta di NBMODES (voci 508/509)
    tx = false;
    QCOMPARE (s.reply ("trx:0,true"), QStringList {"trx:0,false;"});
    QCOMPARE (s.reply ("trx:0,true,tci"), QStringList {"trx:0,false;"});
  }

  void audioCommands ()
  {
    nbm::RigView v;
    nbm::TciServer s {v};
    QCOMPARE (s.reply ("audio_samplerate:24000"), QStringList {"audio_samplerate:24000;"});
    QCOMPARE (s.reply ("audio_samplerate:44100"), QStringList {"audio_samplerate:24000;"});   // non valida
    QCOMPARE (s.reply ("audio_samplerate:8000"), QStringList {"audio_samplerate:24000;"});    // senza filtro: no
    QCOMPARE (s.reply ("audio_stream_sample_type:int16"), QStringList {"audio_stream_sample_type:int16;"});
    QCOMPARE (s.reply ("audio_stream_sample_type:pcm"), QStringList {"audio_stream_sample_type:int16;"});
    QCOMPARE (s.reply ("audio_stream_channels:1"), QStringList {"audio_stream_channels:1;"});
    QCOMPARE (s.reply ("audio_stream_channels:5"), QStringList {"audio_stream_channels:1;"});
    QCOMPARE (s.reply ("audio_stream_samples:9000"), QStringList {"audio_stream_samples:8192;"});
    QCOMPARE (s.reply ("audio_start:0"), QStringList {"audio_start:0;"});
    QCOMPARE (s.reply ("audio_start:1"), QStringList {});   // un solo ricevitore
    QCOMPARE (s.reply ("audio_stop:0"), QStringList {"audio_stop:0;"});
  }

  // un programma vero (QWebSocket) chiede l'audio a 12000 Hz, int16, mono, 100 campioni per pacchetto
  void audioReachesConnectedProgram ()
  {
    nbm::RigView v;
    qint64 freq = 7074000;
    v.frequency = [&] {return freq;};
    v.ptt = [] {return false;};
    nbm::TciServer s {v};
    QVERIFY (s.start (0));
    QVERIFY (s.port () > 0);
    QWebSocket client;
    QStringList texts;
    QList<QByteArray> frames;
    connect (&client, &QWebSocket::textMessageReceived, this, [&] (QString const& t) {texts << t;});
    connect (&client, &QWebSocket::binaryMessageReceived, this, [&] (QByteArray const& b) {frames << b;});
    client.open (QUrl {QStringLiteral ("ws://127.0.0.1:%1").arg (s.port ())});
    QTRY_VERIFY (texts.contains ("ready;"));
    QVERIFY (!s.audioWanted ());
    client.sendTextMessage ("audio_samplerate:12000;audio_stream_sample_type:int16;audio_stream_channels:1;audio_stream_samples:100;audio_start:0;");
    QTRY_VERIFY (texts.contains ("audio_start:0;"));
    QVERIFY (texts.contains ("audio_stream_samples:100;"));
    QVERIFY (s.audioWanted ());
    std::vector<qint16> block (250);
    for (int i = 0; i < 250; ++i) block[i] = qint16 (i * 100);
    s.feedRxBlock (5, 0, block.data (), 250);
    s.feedRxBlock (5, 0, block.data (), 250);   // stesso blocco di nuovo: niente
    QTRY_COMPARE (frames.size (), 2);
    QTest::qWait (100);
    QCOMPARE (frames.size (), 2);
    QCOMPARE (frames[0].size (), int (kHeaderSize + 100 * 2));
    QCOMPARE (word (frames[0], 1), 12000u);
    QCOMPARE (word (frames[0], 6), 1u);
    auto const * d = reinterpret_cast<uchar const *> (frames[1].constData ()) + kHeaderSize;
    // secondo pacchetto: campioni 100..199 uguali (12000 Hz = nessuna conversione, 16 bit scalati di 32767/32768)
    QVERIFY (std::abs (qFromLittleEndian<qint16> (d) - 10000) <= 1);
    // i 50 che restano partono col blocco dopo
    std::vector<qint16> next (50, 0);
    s.feedRxBlock (5, 250, next.data (), 50);
    QTRY_COMPARE (frames.size (), 3);
    client.sendTextMessage ("audio_stop:0;");
    QTRY_VERIFY (texts.contains ("audio_stop:0;"));
    QVERIFY (!s.audioWanted ());
    s.feedRxBlock (6, 0, block.data (), 250);
    QTest::qWait (100);
    QCOMPARE (frames.size (), 3);
    // il programma si scollega: l'audio dopo non deve andare a un socket chiuso
    client.sendTextMessage ("audio_start:0;");
    QTRY_VERIFY (s.audioWanted ());
    client.close ();
    QTRY_VERIFY (!s.audioWanted ());
    s.feedRxBlock (7, 0, block.data (), 250);
    s.stop ();
    QVERIFY (!s.running ());
  }

  // porta cambiata: il server riparte sulla nuova e una porta occupata si vede
  void restartOnAnotherPort ()
  {
    QTcpServer busy;
    QVERIFY (busy.listen (QHostAddress::LocalHost, 0));
    nbm::RigView v;
    nbm::TciServer s {v};
    QVERIFY (!s.start (busy.serverPort ()));
    QVERIFY (s.start (0));
    auto const first = s.port ();
    s.stop ();
    QVERIFY (s.start (0));
    QVERIFY (s.running ());
    Q_UNUSED (first);
    s.stop ();
  }

  // ------------------------------------------------------------------ voce 525 seguito: parametri
  // IC8TEM-Claude (19/12, voce 525 seguito, IC8TEM: «il server tci ... deve avere i parametri cambiabili»)
  void paramsRoundTripAndDefaults ()
  {
    QTemporaryDir dir;
    QSettings ini {dir.filePath ("p.ini"), QSettings::IniFormat};
    auto const d = loadParams (ini);   // .ini vuoto: come la voce 525
    QCOMPARE (d.port, kDefaultPort);
    QVERIFY (!d.lan && d.audio && d.catWrite);
    QCOMPARE (d.format.rate, 48000u);
    QCOMPARE (d.format.type, quint32 (Float32));
    QCOMPARE (d.format.channels, 2u);
    ServerParams p;
    p.port = 41234; p.lan = true; p.audio = false; p.catWrite = false;
    p.format.rate = 12000; p.format.type = Int16; p.format.channels = 1;
    saveParams (ini, p);
    QVERIFY (loadParams (ini) == p);
    QCOMPARE (ini.value ("NBM/TciServerAudioType").toString (), QStringLiteral ("int16"));
    // valori rotti a mano nell'.ini: si torna a quelli buoni
    ini.setValue ("NBM/TciServerPort", 80);
    ini.setValue ("NBM/TciServerAudioRate", 44100);
    ini.setValue ("NBM/TciServerAudioType", "pcm");
    ini.setValue ("NBM/TciServerAudioChannels", 7);
    auto const r = loadParams (ini);
    QCOMPARE (r.port, kMinPort);
    QCOMPARE (r.format.rate, 48000u);
    QCOMPARE (r.format.type, quint32 (Float32));
    QCOMPARE (r.format.channels, 2u);
  }

  void paramChangeKinds ()
  {
    ServerParams a;
    QCOMPARE (paramChange (a, a), ParamChange::None);
    auto b = a; b.audio = false;
    QCOMPARE (paramChange (a, b), ParamChange::Live);
    b = a; b.catWrite = false;
    QCOMPARE (paramChange (a, b), ParamChange::Live);
    b = a; b.port = 41002;
    QCOMPARE (paramChange (a, b), ParamChange::Restart);
    b = a; b.lan = true;
    QCOMPARE (paramChange (a, b), ParamChange::Restart);
    b = a; b.format.rate = 12000;
    QCOMPARE (paramChange (a, b), ParamChange::Restart);
  }

  void lanPeers ()
  {
    auto const ip = [] (char const * t) {return QHostAddress {QString::fromLatin1 (t)}.toIPv4Address ();};
    QVERIFY (lanPeerAllowed (ip ("127.0.0.1")));
    QVERIFY (lanPeerAllowed (ip ("192.168.1.20")));
    QVERIFY (lanPeerAllowed (ip ("10.0.0.5")));
    QVERIFY (lanPeerAllowed (ip ("172.16.0.1")));
    QVERIFY (lanPeerAllowed (ip ("172.31.255.254")));
    QVERIFY (lanPeerAllowed (ip ("169.254.3.4")));
    QVERIFY (!lanPeerAllowed (ip ("172.32.0.1")));
    QVERIFY (!lanPeerAllowed (ip ("8.8.8.8")));
    QVERIFY (!lanPeerAllowed (ip ("100.64.0.1")));
    QVERIFY (!lanPeerAllowed (ip ("192.169.0.1")));
  }

  // CAT in sola lettura e audio vietato: subito, anche per chi e' gia' collegato
  void readOnlyCatAndNoAudio ()
  {
    qint64 freq = 14074000;
    int sets = 0;
    nbm::RigView v;
    v.frequency = [&] {return freq;};
    v.setFrequency = [&] (qint64 hz) {++sets; freq = hz; return true;};
    v.ptt = [] {return false;};
    nbm::TciServer s {v};
    s.setOptions (true, false, AudioFormat {});
    QCOMPARE (s.reply ("vfo:0,0,7074000"), QStringList {"vfo:0,0,14074000;"});
    QCOMPARE (s.reply ("dds:0,7074000"), QStringList {"dds:0,14074000;"});
    QCOMPARE (sets, 0);
    s.setOptions (true, true, AudioFormat {});
    QCOMPARE (s.reply ("vfo:0,0,7074000"), QStringList {"vfo:0,0,7074000;"});
    QCOMPARE (sets, 1);
    s.setOptions (false, true, AudioFormat {});
    QCOMPARE (s.reply ("audio_start:0"), QStringList {"audio_stop:0;"});   // il caso con un programma vero: sotto
  }

  // revisione: le pagine web aperte nel browser non entrano; i programmi (senza origine o locali) si
  void webPagesStayOut ()
  {
    QVERIFY (originAllowed ({}, false));
    QVERIFY (originAllowed ("http://localhost:8080", false));
    QVERIFY (originAllowed ("http://127.0.0.1", false));
    QVERIFY (originAllowed ("http://[::1]:3000", false));
    QVERIFY (!originAllowed ("https://example.com", false));
    QVERIFY (!originAllowed ("https://example.com", true));
    QVERIFY (!originAllowed ("null", false));
    QVERIFY (!originAllowed ("http://192.168.1.5", false));
    QVERIFY (originAllowed ("http://192.168.1.5", true));
    QVERIFY (!originAllowed ("http://8.8.8.8", true));
    QVERIFY (!originAllowed ("http://127.0.0.1.evil.com", true));
    QVERIFY (!originAllowed ("http://300.1.1.1", true));
    // con un server vero: l'origine di un sito viene rifiutata, quella locale no
    nbm::RigView v;
    v.frequency = [] {return qint64 {7074000};};
    v.ptt = [] {return false;};
    nbm::TciServer srv {v};
    QVERIFY (srv.start (0));
    QUrl const url {QStringLiteral ("ws://127.0.0.1:%1").arg (srv.port ())};
    QWebSocket site {QStringLiteral ("https://example.com")};
    QStringList siteTexts;
    connect (&site, &QWebSocket::textMessageReceived, this, [&] (QString const& t) {siteTexts << t;});
    site.open (url);
    QTest::qWait (500);
    QVERIFY (!siteTexts.contains ("ready;"));
    QWebSocket local {QStringLiteral ("http://localhost")};
    QStringList localTexts;
    connect (&local, &QWebSocket::textMessageReceived, this, [&] (QString const& t) {localTexts << t;});
    local.open (url);
    QTRY_VERIFY (localTexts.contains ("ready;"));
    local.close ();
    srv.stop ();
  }

  // formato di serie nel saluto e nei pacchetti di chi non ne chiede uno; audio vietato a programma collegato
  void defaultFormatAndLiveAudioOff ()
  {
    nbm::RigView v;
    v.frequency = [] {return qint64 {7074000};};
    v.ptt = [] {return false;};
    nbm::TciServer s {v};
    AudioFormat f;
    f.rate = 12000; f.type = Int16; f.channels = 1; f.frames = 2048;
    s.setOptions (true, true, f);
    QVERIFY (s.greeting ().contains ("audio_samplerate:12000;"));
    QVERIFY (s.greeting ().contains ("audio_stream_sample_type:int16;"));
    QVERIFY (s.greeting ().contains ("audio_stream_channels:1;"));
    QVERIFY (s.start (0));
    QWebSocket client;
    QStringList texts;
    QList<QByteArray> frames;
    connect (&client, &QWebSocket::textMessageReceived, this, [&] (QString const& t) {texts << t;});
    connect (&client, &QWebSocket::binaryMessageReceived, this, [&] (QByteArray const& b) {frames << b;});
    client.open (QUrl {QStringLiteral ("ws://127.0.0.1:%1").arg (s.port ())});
    QTRY_VERIFY (texts.contains ("ready;"));
    client.sendTextMessage ("audio_stream_samples:100;audio_start:0;");
    QTRY_VERIFY (texts.contains ("audio_start:0;"));
    std::vector<qint16> block (200, 1000);
    s.feedRxBlock (1, 0, block.data (), 200);
    QTRY_COMPARE (frames.size (), 2);
    QCOMPARE (word (frames[0], 1), 12000u);                      // di serie: 12000 Hz
    QCOMPARE (word (frames[0], 2), quint32 (Int16));              // int16
    QCOMPARE (word (frames[0], 7), 1u);                           // mono
    QCOMPARE (frames[0].size (), int (kHeaderSize + 100 * 2));
    s.setOptions (false, true, f);                                // audio vietato nei parametri
    QTRY_VERIFY (texts.contains ("audio_stop:0;"));
    QVERIFY (!s.audioWanted ());
    s.feedRxBlock (2, 0, block.data (), 200);
    QTest::qWait (100);
    QCOMPARE (frames.size (), 2);
    client.close ();
    s.stop ();
  }

  // rete locale: in ascolto su 0.0.0.0, da questo PC (127.0.0.1, indirizzo permesso) si entra
  void lanListenAcceptsLocalPeers ()
  {
#ifdef Q_OS_WIN
    // in ascolto su 0.0.0.0 Windows mostra l'avviso del firewall: sul PC di casa solo a richiesta, su GitHub sempre
    if (!qEnvironmentVariableIsSet ("CI") && !qEnvironmentVariableIsSet ("NBM_TEST_LAN"))
      QSKIP ("rete locale: solo su GitHub o con NBM_TEST_LAN=1 (avviso del firewall di Windows)");
#endif
    nbm::RigView v;
    v.frequency = [] {return qint64 {7074000};};
    v.ptt = [] {return false;};
    nbm::TciServer s {v};
    QVERIFY (s.start (0, true));
    QVERIFY (s.lan ());
    QWebSocket client;
    QStringList texts;
    connect (&client, &QWebSocket::textMessageReceived, this, [&] (QString const& t) {texts << t;});
    client.open (QUrl {QStringLiteral ("ws://127.0.0.1:%1").arg (s.port ())});
    QTRY_VERIFY (texts.contains ("ready;"));
    client.close ();
    s.stop ();
    QVERIFY (s.start (0, false));
    QVERIFY (!s.lan ());
    s.stop ();
  }

  // i campi condivisi da Impostazioni e finestrina del menu: si caricano, si leggono e controllano la porta
  void editorFields ()
  {
    nbm::TciServerParamsEditor ed;
    ServerParams p;
    p.port = 41500; p.lan = true; p.audio = false; p.catWrite = false;   // lan: solo letta, nessuna prova qui
    p.format.rate = 24000; p.format.type = Int32; p.format.channels = 1;
    ed.setParams (p);
    auto const back = ed.params ();
    QVERIFY (back == p);
    QCOMPARE (back.format.frames, clampFrames (p.format.frames, 1));
    // porta della radio TCI su questo PC: no (solo questo PC: niente avviso del firewall)
    p.lan = false;
    p.port = 40001;
    ed.setParams (p);
    QVERIFY (!ed.check (40001, 4532, 41001, false, false).isEmpty ());
    QVERIFY (!ed.check (0, 40001, 41001, false, false).isEmpty ());              // quella del rigctld
    QVERIFY (ed.check (0, 4532, 40001, false, true).isEmpty ());                 // la salvata non si prova
    QTcpServer busy;
    QVERIFY (busy.listen (QHostAddress::LocalHost, 0));
    p.port = busy.serverPort ();
    ed.setParams (p);
    QVERIFY (!ed.check (0, 4532, 41001, false, false).isEmpty ());               // occupata
    QVERIFY (ed.check (0, 4532, p.port, false, true).isEmpty ());                // la tiene il nostro server
    QVERIFY (!ed.check (0, 4532, p.port, true, false).isEmpty ());               // indirizzo cambiato: si prova
    QVERIFY (nbm::TciServerParamsEditor::menuText (ServerParams {}).contains ("ws://127.0.0.1:41001"));
    ServerParams lan; lan.lan = true;
    QVERIFY (nbm::TciServerParamsEditor::menuText (lan).contains (":41001"));
    QVERIFY (!nbm::TciServerParamsEditor::menuText (lan).contains ("127.0.0.1"));
    QCOMPARE (nbm::TciServerParamsEditor::sourceName (ServerParams {}), QStringLiteral ("TCI 127.0.0.1:41001"));
  }
};

// revisione: senza schermo anche lanciata fuori da ctest (i campi dei parametri sono finestre)
int main (int argc, char * argv[])
{
  if (!qEnvironmentVariableIsSet ("QT_QPA_PLATFORM")) qputenv ("QT_QPA_PLATFORM", "offscreen");
  QApplication app {argc, argv};
  TestNbmTciRelay t;
  return QTest::qExec (&t, argc, argv);
}
#include "test_nbm_tci_relay.moc"
