// IC8TEM-Claude (19/12, voce 525, IC8TEM: «il server tci per altre applicazioni deve avere la porta modificabile. e poi
// deve transitare sia audio sia comandi cat»): porta del server TCI, audio RX ai programmi collegati, comandi CAT.
#include <QtTest>
#include <QWebSocket>
#include <QTcpServer>
#include <QHostAddress>
#include <QtEndian>
#include <cstring>

#include "widgets/NbmTciRelay.hpp"
#include "widgets/NbmRigServer.hpp"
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
};

QTEST_MAIN (TestNbmTciRelay)
#include "test_nbm_tci_relay.moc"
