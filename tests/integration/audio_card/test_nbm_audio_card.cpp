// NBMODES-IC8TEM - NBMODES vero con una scheda audio finta (GPLv3)
// IC8TEM-Claude (22/12, voci 571, 593, 606-610 e 630): la prova avvia il programma senza finestre a video (offscreen,
// --test-mode: ha le sue impostazioni, niente radio e niente TX) con il plugin nbm_fake_audio, e mette, toglie e rompe le
// schede mentre gira.
//  - cardLostAndBack (voce 571, registro di IK0NHT del 14/12: 35 minuti senza audio dopo un errore): la scheda da' un
//    errore, sparisce e torna con un altro numero, mentre il suo se l'e' preso un'altra scheda. Intanto l'operatore guarda le
//    tendine delle Impostazioni e da' OK: la sua resta scelta (voce 593). Finche' manca, la TX non ha nessuna scheda (voce
//    608); tornata a Monitor spento, si apre appena lo si riaccende (voce 610).
//  - cardMissingAtStartup (voce 593): radio con l'audio USB spenta quando NBMODES si apre, accesa dopo.
//  - cardNumbersChange (voce 593): nessun guasto, ma si collega una cuffia USB e i numeri scalano. A Monitor riacceso, come
//    dopo ogni TX, la scheda deve restare quella scelta.
//  - settingsCancelled (voce 593): scelta un'altra scheda e poi Annulla: l'OK della volta dopo non deve salvarla.
//  - tciOneDirection (voce 593): radio TCI con l'audio solo in ricezione: la scheda di trasmissione tiene il suo canale.
//  - cardStuckThenGone (voce 610): il codec resta in elenco ma e' muto, poi si stacca il cavo e il suo numero e' di un'altra
//    scheda: riaccendendo il Monitor quella non si deve aprire.
//  - icomLanAudio (voce 606): audio dalla rete (Icom LAN): senza la scheda salvata la ricezione dalla rete continua.
//  - sdrGoesOn (voci 607 e 630): la ricezione e' dalla scheda e un ricevitore SDR serve il secondo canale. Sparita la scheda, i
//    campioni continuano ad arrivare. La banda larga e l'uscita I/Q per MAP65 e QMAP passano dallo stesso punto: quella la
//    segue test_nbm_iq_out_sdr, perche' NBMODES la accende solo se in ascolto c'e' un programma che si chiama cosi'.
//  - dualListening (voce 609): doppio ascolto SDR + radio: la scheda della radio riparte da sola come senza SDR.
//  - fromSdrToCard (voce 610): si riceve dall'SDR, intanto la scheda della radio sparisce e il suo numero va a un'altra. Tornando
//    alla radio, a Monitor spento e acceso, quell'altra non si deve aprire.
// NBM_AUDIO_PROGRAM: il programma; NBM_AUDIO_PLUGIN: il plugin; NBM_AUDIO_APP: il nome del programma (nella build di collaudo e'
// un altro)
#include <QtTest>

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QSemaphore>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>

#include <atomic>

namespace
{
  QString const kCodec = QStringLiteral ("NBM Prova USB CODEC");
  QString const kOther = QStringLiteral ("NBM Prova altra scheda");

  // una chiavetta RTL-SDR in rete (protocollo rtl_tcp). In un thread suo: la prova aspetta il programma e non fa girare gli eventi
  class Receiver final
    : public QThread
  {
  public:
    Receiver ()
    {
      start ();
      ready_.acquire ();
    }
    ~Receiver ()
    {
      quit ();
      wait ();
    }
    QVariantMap settings () const
    {
      return {{QStringLiteral ("NBM/Sdr/Backend"), QStringLiteral ("rtl_tcp")},
              {QStringLiteral ("NBM/Sdr/Device"), QStringLiteral ("127.0.0.1:%1").arg (port_)},
              {QStringLiteral ("NBM/Sdr/Rate"), double (kRate)}};
    }
    int blocks () const {return blocks_;}           // spediti e letti dal programma: 50 al secondo
    bool connected () const {return connected_;}

  private:
    static constexpr int kRate {288000};

    void run () override
    {
      QTcpServer server;
      server.listen (QHostAddress::LocalHost);
      port_ = server.serverPort ();
      QTcpSocket * client = nullptr;
      connect (&server, &QTcpServer::newConnection, &server, [&] {
          while (auto * next = server.nextPendingConnection ())
            {
              if (client) client->deleteLater ();
              client = next;
              connect (client, &QTcpSocket::readyRead, client, [client] {client->readAll ();});   // i comandi non servono
              client->write (QByteArray ("RTL0\0\0\0\5\0\0\0\35", 12));
            }
        });
      QByteArray block (kRate / 50 * 2, '\0');   // 20 ms di I/Q a 8 bit
      quint32 seed = 1;
      for (auto& byte : block)
        {
          seed = seed * 1103515245u + 12345u;
          byte = char (118 + (seed >> 16) % 20u);
        }
      QTimer timer;
      timer.setInterval (20);
      timer.setTimerType (Qt::PreciseTimer);
      connect (&timer, &QTimer::timeout, &timer, [&] {
          connected_ = client && QAbstractSocket::ConnectedState == client->state ();
          if (!connected_ || client->bytesToWrite () >= 20 * block.size ()) return;   // non legge: si aspetta
          client->write (block);
          ++blocks_;
        });
      timer.start ();
      ready_.release ();
      exec ();
    }

    QSemaphore ready_;
    int port_ {0};
    std::atomic<int> blocks_ {0};
    std::atomic<bool> connected_ {false};
  };

  class Station
  {
  public:
    // col numero del processo: due giri insieme (due cartelle di lavoro) non si cancellano i file
    explicit Station (QString const& name)
      : name_ {name + QLatin1Char ('-') + QString::number (QCoreApplication::applicationPid ())}
      , app_ {QStringLiteral ("%1 - %2 - test").arg (qEnvironmentVariable ("NBM_AUDIO_APP", QStringLiteral ("NBMODES-IC8TEM")), name_)} {}
    ~Station ()
    {
      if (QProcess::NotRunning != process_.state () && !close (20))
        {
          process_.kill ();
          process_.waitForFinished (10000);
        }
      if (qEnvironmentVariableIsSet ("NBM_AUDIO_KEEP")) return;
      for (int i = 0; i < 20 && !cleaned (); ++i) QTest::qSleep (250);   // il decoder si chiude un attimo dopo
    }

    // settings: impostazioni in piu', o al posto di quelle di serie della prova
    bool start (QStringList const& cards, QVariantMap const& settings = {})
    {
      if (!dir_.isValid ()) return false;
      QFileInfo const plugin {qEnvironmentVariable ("NBM_AUDIO_PLUGIN")};
      QDir {dir_.path ()}.mkpath (QStringLiteral ("plugins/audio"));
      if (!QFile::copy (plugin.absoluteFilePath (), dir_.filePath (QStringLiteral ("plugins/audio/") + plugin.fileName ()))) return false;

      // --test-mode: impostazioni e registri a parte, mai quelli dell'operatore
      QStandardPaths::setTestModeEnabled (true);
      QCoreApplication::setApplicationName (app_);
      cleaned ();
      QString const config = QStandardPaths::writableLocation (QStandardPaths::ConfigLocation);
      QDir {}.mkpath (config);
      ini_ = QDir {config}.absoluteFilePath (app_ + QStringLiteral (".ini"));
      {
        QSettings s {ini_, QSettings::IniFormat};
        s.setValue (QStringLiteral ("Configuration/MyCall"), QStringLiteral ("IU8TST"));
        s.setValue (QStringLiteral ("Configuration/MyGrid"), QStringLiteral ("JN70"));
        s.setValue (QStringLiteral ("Configuration/Rig"), QStringLiteral ("None"));
        s.setValue (QStringLiteral ("Configuration/MonitorOFF"), false);
        s.setValue (QStringLiteral ("Configuration/SoundInName"), kCodec);
        s.setValue (QStringLiteral ("Configuration/SoundOutName"), kCodec);
        s.setValue (QStringLiteral ("Configuration/AudioInputChannel"), QStringLiteral ("Mono"));
        s.setValue (QStringLiteral ("Configuration/AudioOutputChannel"), QStringLiteral ("Mono"));
        // niente finestre del primo avvio: impostazioni di serie, collaudo, novita', log di un altro programma
        s.setValue (QStringLiteral ("NBM/FirstRunDone"), true);
        s.setValue (QStringLiteral ("NBM/Defaults/Revision"), 1000000);
        s.setValue (QStringLiteral ("NBM/SelfTestVersion"), QStringLiteral (NBM_VERSION_STR));
        s.setValue (QStringLiteral ("NBM/OtherAdifAsked"), true);
        s.setValue (QStringLiteral ("MultiSettings/NbmNewsSeenForVersion"), QStringLiteral (NBM_VERSION_STR));
        for (auto i = settings.cbegin (); i != settings.cend (); ++i) s.setValue (i.key (), i.value ());
      }
      put (cards);
      write (QStringLiteral ("comandi"), {});

      auto environment = QProcessEnvironment::systemEnvironment ();
      environment.insert (QStringLiteral ("QT_QPA_PLATFORM"), QStringLiteral ("offscreen"));
      environment.insert (QStringLiteral ("QT_PLUGIN_PATH"), QDir::toNativeSeparators (dir_.filePath (QStringLiteral ("plugins"))));
      environment.insert (QStringLiteral ("NBM_TEST_GUI"), QStringLiteral ("1"));
      environment.insert (QStringLiteral ("NBM_TEST_NO_TX"), QStringLiteral ("1"));
      environment.insert (QStringLiteral ("NBM_FAKE_AUDIO"), dir_.filePath (QStringLiteral ("schede")));
      environment.insert (QStringLiteral ("NBM_FAKE_CMD"), dir_.filePath (QStringLiteral ("comandi")));
      environment.insert (QStringLiteral ("NBM_FAKE_LOG"), dir_.filePath (QStringLiteral ("registro")));
      environment.insert (QStringLiteral ("WSJT_QMAP_SHARED_MEMORY_KEY"), QStringLiteral ("mem_qmap-") + name_);
      process_.setProcessEnvironment (environment);
      process_.setStandardOutputFile (QProcess::nullDevice ());
      process_.setStandardErrorFile (QProcess::nullDevice ());
      QFileInfo const program {qEnvironmentVariable ("NBM_AUDIO_PROGRAM")};
      process_.setWorkingDirectory (program.absolutePath ());
      process_.start (program.absoluteFilePath (), {QStringLiteral ("--test-mode"), QStringLiteral ("--rig-name"), name_});
      return process_.waitForStarted (30000);
    }

    // le schede presenti da adesso
    void put (QStringList const& cards) {write (QStringLiteral ("schede"), cards);}
    void command (QString const& line)
    {
      commands_ << line;
      write (QStringLiteral ("comandi"), commands_);
    }

    // un comando, e si aspetta che il programma l'abbia fatto
    bool done (QString const& line, int seconds = 90)
    {
      int const from = log ().size ();
      command (line);
      return wait (QStringLiteral ("COMANDO ") + line, seconds, from);
    }

    // il registro del plugin: «ora testo»; from: da quale riga
    QStringList log (int from = 0) const
    {
      QFile file {dir_.filePath (QStringLiteral ("registro"))};
      if (!file.open (QIODevice::ReadOnly)) return {};
      QStringList lines;
      for (auto const& line : QString::fromUtf8 (file.readAll ()).split (QLatin1Char ('\n'), Qt::SkipEmptyParts))
        lines << line.section (QLatin1Char (' '), 1);
      return lines.mid (from);
    }
    int count (QString const& text, int from = 0) const {return log (from).filter (text).size ();}
    // il registro di NBMODES: quante righe con questo testo
    int said (QString const& text) const
    {
      QFile file {QDir {QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation)}.filePath (QStringLiteral ("NBMODES-verbose.log"))};
      return file.open (QIODevice::ReadOnly) ? QString::fromUtf8 (file.readAll ()).count (text) : 0;
    }
    bool waitSaid (QString const& text, int times, int seconds)
    {
      for (int i = 0; i < seconds * 4; ++i)
        {
          if (said (text) >= times) return true;
          if (process_.waitForFinished (250)) return false;
        }
      return false;
    }
    // times righe con questo testo
    bool wait (QString const& text, int seconds, int from = 0, int times = 1)
    {
      for (int i = 0; i < seconds * 4; ++i)
        {
          if (count (text, from) >= times) return true;
          if (process_.waitForFinished (250)) return false;   // chiuso o caduto
        }
      return false;
    }
    void listen (int seconds) {process_.waitForFinished (seconds * 1000);}
    // avvio finito: la finestra risponde e per 4 s nessuna scheda si apre e nessun elenco si legge
    bool ready ()
    {
      command (QStringLiteral ("pronta"));
      if (!wait (QStringLiteral ("COMANDO pronta"), 120)) return false;
      for (int i = 0; i < 30; ++i)
        {
          int const lines = log ().size ();
          listen (4);
          if (running () && log ().size () == lines) return true;
        }
      return false;
    }
    bool running () const {return QProcess::Running == process_.state ();}
    bool close (int seconds = 60)
    {
      command (QStringLiteral ("chiudi"));
      return process_.waitForFinished (seconds * 1000) && QProcess::NormalExit == process_.exitStatus () && 0 == process_.exitCode ();
    }
    QString saved (QString const& key) const
    {
      QSettings const s {ini_, QSettings::IniFormat};
      return s.value (QStringLiteral ("Configuration/") + key).toString ();
    }

  private:
    // vero = non resta niente. Si toglie solo cio' che porta il nome di questa prova: su Linux e Mac la cartella delle
    // impostazioni di prova e' comune a tutti i programmi
    bool cleaned () const
    {
      bool clean = true;
      for (auto const where : {QStandardPaths::ConfigLocation, QStandardPaths::AppLocalDataLocation, QStandardPaths::TempLocation})
        {
          QFileInfo const place {QStandardPaths::writableLocation (where)};
          QDir const parent {place.fileName () == app_ ? place.path () : place.filePath ()};
          for (auto const& entry : parent.entryInfoList ({app_ + QLatin1Char ('*')}, QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot))
            if (!(entry.isDir () ? QDir {entry.filePath ()}.removeRecursively () : QFile::remove (entry.filePath ()))) clean = false;
        }
      return clean;
    }
    void write (QString const& name, QStringList const& lines)
    {
      // sostituito in un colpo solo: il programma lo legge piu' volte al secondo e non deve mai trovarlo a meta' ne' mancante
      for (int i = 0; i < 500; ++i)
        {
          QSaveFile file {dir_.filePath (name)};
          if (file.open (QIODevice::WriteOnly) && file.write (lines.join (QLatin1Char ('\n')).toUtf8 ()) >= 0 && file.commit ()) return;
          QTest::qSleep (10);
        }
      qWarning ("file di prova non riscritto");
    }

    QString name_;
    QString app_;
    QTemporaryDir dir_;
    QString ini_;
    QStringList commands_;
    QProcess process_;
  };

  QString in (int number, QString const& name) {return QStringLiteral ("in %1 %2").arg (number).arg (name);}
  QString out (int number, QString const& name) {return QStringLiteral ("out %1 %2").arg (number).arg (name);}

  // registro di NBMODES: la scheda di trasmissione cercata per nome e data alla prossima TX
  QString const kTxFound = QStringLiteral ("Scheda audio di trasmissione: \"") + kCodec + QStringLiteral ("\" presente");
  QString const kTxMissing = QStringLiteral ("Scheda audio di trasmissione: \"") + kCodec + QStringLiteral ("\" non c'e'");
  // registro di SoundOutput: da dove uscirebbe la prossima TX
  QString const kTxNone = QStringLiteral ("the next transmission uses no sound card");
  QString const kTxCodec = QStringLiteral ("the next transmission uses \"") + kCodec + QLatin1Char ('"');
}

// il registro va a video solo se qualcosa non torna
#define CHECK(condition) \
  do {if (!(condition)) {qWarning ("%s", qPrintable (s.log ().join (QLatin1Char ('\n')))); QFAIL (#condition);}} while (false)

class TestNbmAudioCard : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase ()
  {
    QVERIFY2 (QFileInfo::exists (qEnvironmentVariable ("NBM_AUDIO_PROGRAM")), "NBM_AUDIO_PROGRAM");
    QVERIFY2 (QFileInfo::exists (qEnvironmentVariable ("NBM_AUDIO_PLUGIN")), "NBM_AUDIO_PLUGIN");
  }

  // voce 571
  void cardLostAndBack ()
  {
    Station s {QStringLiteral ("AUDIO571")};
    CHECK (s.start ({in (0, kOther), in (1, kCodec), out (0, kOther), out (1, kCodec)}));
    CHECK (s.wait (QStringLiteral ("RX AUDIO 1 ") + kCodec, 120));
    CHECK (s.ready ());
    // un errore (codec USB sparito) e nello stesso istante il suo numero e' di un'altra scheda
    int const fault = s.log ().size ();
    s.put ({in (0, kOther), in (1, kOther), out (0, kOther), out (1, kOther), QStringLiteral ("guasto 1")});
    CHECK (s.wait (QStringLiteral ("RX GUASTO 1"), 30, fault));
    CHECK (s.wait (QStringLiteral ("RIQUADRO "), 30, fault));
    s.listen (12);
    // senza la scheda: si continua a cercarla, senza aprire quella che ha preso il suo numero, in ricezione e in trasmissione
    CHECK (s.running ());
    CHECK (0 == s.count (kOther, fault));
    CHECK (s.count (QStringLiteral ("ELENCO in"), fault) >= 2);
    CHECK (s.waitSaid (kTxNone, 1, 30));   // voce 608: col numero vecchio la TX usciva dall'altra scheda
    CHECK (s.waitSaid (kTxMissing, 1, 5));
    // il riquadro non torna a ogni tentativo: «Errore nell'ingresso audio», poi «Nessun audio»
    CHECK (s.count (QStringLiteral ("RIQUADRO "), fault) <= 2);
    CHECK (0 == s.count (QStringLiteral ("FINESTRA"), fault));
    // l'operatore guarda le tendine e da' OK: la scheda scelta resta la sua, che in elenco non c'e'
    int const settings = s.log ().size ();
    s.command (QStringLiteral ("azione actionSettings"));
    s.command (QStringLiteral ("tendine"));
    CHECK (s.done (QStringLiteral ("ok")));
    CHECK (2 == s.log (settings).filter (QStringLiteral ("SCELTA ") + kCodec).size ());
    CHECK (s.wait (QStringLiteral ("FINESTRA chiusa"), 60, settings));
    s.listen (8);
    CHECK (0 == s.count (kOther, fault));
    int const back = s.log ().size (), found = s.said (kTxFound), used = s.said (kTxCodec);
    s.put ({in (0, kOther), in (1, kOther), in (2, kCodec), out (0, kOther), out (1, kOther), out (2, kCodec)});
    CHECK (s.wait (QStringLiteral ("RX AUDIO 2 ") + kCodec, 60, back));
    CHECK (s.wait (QStringLiteral ("RIQUADRO via"), 30, back));
    CHECK (s.waitSaid (kTxFound, found + 1, 30));
    CHECK (s.waitSaid (kTxCodec, used + 1, 5));
    CHECK (0 == s.count (kOther, fault));

    // sparita di nuovo, e il Monitor si spegne: i tentativi finiscono
    int const again = s.log ().size ();
    s.put ({in (0, kOther), out (0, kOther), out (2, kCodec)});
    CHECK (s.wait (QStringLiteral ("RIQUADRO "), 60, again));
    CHECK (s.done (QStringLiteral ("clic monitorButton")));
    s.listen (4);
    int const off = s.log ().size ();
    s.listen (12);
    CHECK (0 == s.count (QStringLiteral ("ELENCO in"), off));
    // voce 610: la scheda torna, e col Monitor si apre subito: senza i 5 s di «nessun audio», che spengono anche «Abilita TX»
    s.put ({in (0, kOther), in (1, kOther), in (3, kCodec), out (0, kOther), out (2, kCodec)});
    int const on = s.log ().size ();
    s.command (QStringLiteral ("clic monitorButton"));
    CHECK (s.wait (QStringLiteral ("RX AUDIO 3 ") + kCodec, 60, on));
    CHECK (s.count (QStringLiteral ("RIQUADRO "), on) == s.count (QStringLiteral ("RIQUADRO via"), on));
    CHECK (0 == s.count (kOther, fault));
    CHECK (0 == s.count (QStringLiteral ("TX APERTA")));
    CHECK (s.close ());
    QCOMPARE (s.saved (QStringLiteral ("SoundInName")), kCodec);
    QCOMPARE (s.saved (QStringLiteral ("SoundOutName")), kCodec);
  }

  // voce 593
  void cardMissingAtStartup ()
  {
    Station s {QStringLiteral ("AUDIO593")};
    CHECK (s.start ({in (0, kOther), out (0, kOther)}));
    CHECK (s.wait (QStringLiteral ("RIQUADRO "), 120));
    CHECK (s.log ().filter (QStringLiteral ("RIQUADRO ")).first ().contains (kCodec));   // il nome, non «nessuna scelta»
    // l'operatore guarda le tendine nelle Impostazioni e da' OK: la scheda scelta resta quella che manca
    s.command (QStringLiteral ("azione actionSettings"));
    s.command (QStringLiteral ("tendine"));
    s.command (QStringLiteral ("ok"));
    CHECK (s.wait (QStringLiteral ("COMANDO ok"), 90));
    CHECK (2 == s.log ().filter (QStringLiteral ("SCELTA ") + kCodec).size ());
    CHECK (s.wait (QStringLiteral ("FINESTRA chiusa"), 60));
    s.listen (15);
    CHECK (s.running ());
    CHECK (0 == s.count (QStringLiteral ("RX APERTA")));   // mai un'altra scheda
    int const on = s.log ().size (), found = s.said (kTxFound);
    s.put ({in (0, kOther), in (1, kCodec), out (0, kOther), out (1, kCodec)});   // radio accesa
    CHECK (s.wait (QStringLiteral ("RX AUDIO 1 ") + kCodec, 60, on));
    CHECK (s.wait (QStringLiteral ("RIQUADRO via"), 30, on));
    CHECK (s.waitSaid (kTxFound, found + 1, 30));

    // Impostazioni e OK senza toccare niente: le schede restano scelte e la ricezione non si riapre. La prima volta puo'
    // riaprirsi: la scheda QO-100 delle Impostazioni scrive i suoi valori di serie
    for (int round = 0; round < 2; ++round)
      {
        int const settings = s.log ().size ();
        s.command (QStringLiteral ("azione actionSettings"));
        s.command (QStringLiteral ("ok"));
        CHECK (s.wait (QStringLiteral ("COMANDO ok"), 90, settings));
        CHECK (2 == s.log (settings).filter (QRegularExpression {QStringLiteral ("^SCELTA ") + kCodec + QLatin1Char ('$')}).size ());
        CHECK (s.wait (QStringLiteral ("FINESTRA chiusa"), 60, settings));
        s.listen (8);
        CHECK (0 == s.count (QStringLiteral ("RIQUADRO"), settings));
        if (round) CHECK (0 == s.count (QStringLiteral ("RX APERTA"), settings));
      }
    CHECK (0 == s.count (kOther));
    CHECK (0 == s.count (QStringLiteral ("TX APERTA")));
    CHECK (s.close ());
    QCOMPARE (s.saved (QStringLiteral ("SoundInName")), kCodec);
    QCOMPARE (s.saved (QStringLiteral ("SoundOutName")), kCodec);
  }

  // voce 593
  void cardNumbersChange ()
  {
    Station s {QStringLiteral ("AUDIONUM")};
    CHECK (s.start ({in (0, kOther), in (1, kCodec), out (0, kOther), out (1, kCodec)}));
    CHECK (s.wait (QStringLiteral ("RX AUDIO 1 ") + kCodec, 120));
    CHECK (s.ready ());
    CHECK (s.done (QStringLiteral ("clic monitorButton")));   // spento, come durante una TX
    s.listen (3);
    // una cuffia prende il numero della scheda della radio
    int const found = s.said (kTxFound);
    int const on = s.log ().size ();
    s.put ({in (0, kOther), in (1, kOther), in (2, kCodec), out (0, kOther), out (1, kOther), out (2, kCodec)});
    s.command (QStringLiteral ("clic monitorButton"));
    CHECK (s.wait (QStringLiteral ("RX AUDIO "), 60, on));
    CHECK (0 == s.count (kOther, on));
    CHECK (1 == s.count (QStringLiteral ("RX AUDIO 2 ") + kCodec, on));
    CHECK (s.waitSaid (kTxFound, found + 1, 30));   // e la prossima TX esce dalla scheda della radio
    CHECK (0 == s.count (QStringLiteral ("RIQUADRO "), on));
    CHECK (0 == s.count (QStringLiteral ("TX APERTA")));
    CHECK (s.close ());
  }

  // voce 593
  void settingsCancelled ()
  {
    Station s {QStringLiteral ("AUDIOANNULLA")};
    CHECK (s.start ({in (0, kOther), in (1, kCodec), out (0, kOther), out (1, kCodec)}));
    CHECK (s.wait (QStringLiteral ("RX AUDIO 1 ") + kCodec, 120));
    CHECK (s.ready ());
    s.command (QStringLiteral ("azione actionSettings"));
    s.command (QStringLiteral ("scegli ") + kOther);
    CHECK (s.done (QStringLiteral ("annulla")));
    CHECK (2 == s.log ().filter (QStringLiteral ("SCELTA ") + kOther).size ());   // la scelta c'era davvero
    CHECK (s.wait (QStringLiteral ("FINESTRA chiusa"), 60));
    // un'altra volta, per altro: si da' OK senza guardare le schede
    int const again = s.log ().size ();
    s.command (QStringLiteral ("azione actionSettings"));
    CHECK (s.done (QStringLiteral ("ok")));
    CHECK (2 == s.log (again).filter (QStringLiteral ("SCELTA ") + kCodec).size ());
    CHECK (s.wait (QStringLiteral ("FINESTRA chiusa"), 60, again));
    s.listen (4);
    CHECK (0 == s.count (QStringLiteral ("RX APERTA 0")));
    CHECK (s.close ());
    QCOMPARE (s.saved (QStringLiteral ("SoundInName")), kCodec);
    QCOMPARE (s.saved (QStringLiteral ("SoundOutName")), kCodec);
  }

  // voce 593. Porta 1 di questo PC: li' non risponde nessuno, e un programma SDR vero in ascolto non si tocca. L'indirizzo
  // cambia a ogni giro: due giri insieme si contenderebbero la radio (voce 491)
  void tciOneDirection ()
  {
    Station s {QStringLiteral ("AUDIOTCI")};
    QString const nobody = QStringLiteral ("127.0.0.%1:1").arg (2 + QCoreApplication::applicationPid () % 250);
    CHECK (s.start ({in (0, kOther), out (0, kOther), out (1, kCodec)},
                    {{QStringLiteral ("Configuration/Rig"), QStringLiteral ("TCI-client1")},
                     {QStringLiteral ("Configuration/PTTMethod"), QStringLiteral ("PTT_method_CAT")},
                     {QStringLiteral ("Configuration/CATTCIPort"), nobody},
                     {QStringLiteral ("Configuration/CATTCIPort1"), nobody},
                     {QStringLiteral ("Configuration/CATTCIPort2"), nobody},
                     {QStringLiteral ("Configuration/TCIAudio"), true},
                     {QStringLiteral ("Configuration/TCIAudioTX"), false},
                     {QStringLiteral ("Configuration/SoundInName"), QStringLiteral ("TCI audio")},
                     {QStringLiteral ("Configuration/AudioInputChannel"), QStringLiteral ("TCI audio")},
                     {QStringLiteral ("Configuration/AudioOutputChannel"), QStringLiteral ("Right")}}));
    CHECK (s.ready ());
    s.command (QStringLiteral ("azione actionSettings"));
    CHECK (s.done (QStringLiteral ("ok")));
    CHECK (1 == s.count (QStringLiteral ("SCELTA TCI audio")));
    CHECK (1 == s.count (QStringLiteral ("SCELTA ") + kCodec));
    CHECK (s.wait (QStringLiteral ("FINESTRA chiusa"), 60));
    CHECK (0 == s.count (QStringLiteral ("RX APERTA")));
    CHECK (s.close ());
    QCOMPARE (s.saved (QStringLiteral ("SoundInName")), QStringLiteral ("TCI audio"));
    QCOMPARE (s.saved (QStringLiteral ("SoundOutName")), kCodec);
    QCOMPARE (s.saved (QStringLiteral ("AudioOutputChannel")), QStringLiteral ("Right"));
  }

  // voce 610
  void cardStuckThenGone ()
  {
    Station s {QStringLiteral ("AUDIOMUTA")};
    CHECK (s.start ({in (0, kOther), in (1, kCodec), out (0, kOther), out (1, kCodec)}));
    CHECK (s.wait (QStringLiteral ("RX AUDIO 1 ") + kCodec, 120));
    CHECK (s.ready ());
    int const stuck = s.log ().size ();
    s.put ({in (0, kOther), in (1, kCodec), QStringLiteral ("muta 1"), out (0, kOther), out (1, kCodec)});
    CHECK (s.wait (QStringLiteral ("RX APERTA 1 ") + kCodec, 60, stuck, 2));   // due tentativi: c'e', ma non manda niente
    // si stacca il cavo, e il numero va a un'altra scheda
    int const gone = s.log ().size ();
    s.put ({in (0, kOther), in (1, kOther), out (0, kOther), out (1, kOther)});
    CHECK (s.wait (QStringLiteral ("ELENCO in"), 30, gone, 2));
    CHECK (s.done (QStringLiteral ("clic monitorButton")));
    s.listen (3);
    CHECK (s.done (QStringLiteral ("clic monitorButton")));
    s.listen (8);
    CHECK (0 == s.count (kOther, gone));
    int const back = s.log ().size ();
    s.put ({in (0, kOther), in (1, kOther), in (2, kCodec), out (0, kOther), out (1, kOther), out (2, kCodec)});
    CHECK (s.wait (QStringLiteral ("RX AUDIO 2 ") + kCodec, 60, back));
    CHECK (0 == s.count (kOther, gone));
    CHECK (0 == s.count (QStringLiteral ("TX APERTA")));
    CHECK (s.close ());
  }

  // voce 606. All'indirizzo della radio non risponde nessuno (come nella prova sopra): l'audio non arriva mai e NBMODES ci
  // riprova ogni 5 s, come con la rete Wi-Fi ferma. I tentativi devono ripassare dalla rete
  void icomLanAudio ()
  {
    Station s {QStringLiteral ("AUDIOLAN")};
    QString const fromRadio = QStringLiteral ("Icom LAN: audio RX a 48 kHz dalla radio");
    CHECK (s.start ({in (0, kOther), in (1, kCodec), out (0, kOther), out (1, kCodec)},
                    {{QStringLiteral ("Configuration/Rig"), QStringLiteral ("Icom LAN")},
                     {QStringLiteral ("Configuration/PTTMethod"), QStringLiteral ("PTT_method_CAT")},
                     {QStringLiteral ("Configuration/CATNetworkPort"),
                      QStringLiteral ("127.0.0.%1:1").arg (2 + QCoreApplication::applicationPid () % 250)},
                     {QStringLiteral ("Configuration/IcomLanAudio"), true}}));
    CHECK (s.waitSaid (fromRadio, 1, 120));
    CHECK (s.done (QStringLiteral ("accendi monitorButton"), 120));
    // il cavo USB non serve piu' e si stacca
    s.put ({in (0, kOther), out (0, kOther)});
    s.listen (8);
    CHECK (s.waitSaid (fromRadio, s.said (fromRadio) + 2, 40));
    CHECK (0 == s.said (QStringLiteral ("Icom LAN: audio RX fermo")));
    CHECK (0 == s.count (QStringLiteral ("RX APERTA")));
    CHECK (0 == s.count (QStringLiteral ("TX APERTA")));
    CHECK (s.close ());
  }

  // voci 607 e 630
  void sdrGoesOn ()
  {
    Receiver sdr;
    auto settings = sdr.settings ();
    settings.insert (QStringLiteral ("NBM/Sdr/Ch2Enabled"), true);
    Station s {QStringLiteral ("AUDIOSDR")};
    // il programma riceve i campioni? Si guarda per 3 s, al massimo tries volte
    auto const samples = [&] (int tries) {
        for (int i = 0; i < tries; ++i)
          {
            int const before = sdr.blocks ();
            s.listen (3);
            if (sdr.connected () && sdr.blocks () > before + 40) return true;
          }
        return false;
      };
    CHECK (s.start ({in (0, kOther), in (1, kCodec), out (0, kOther), out (1, kCodec)}, settings));
    CHECK (s.wait (QStringLiteral ("RX AUDIO 1 ") + kCodec, 120));
    CHECK (s.ready ());
    CHECK (samples (20));
    int const fault = s.log ().size ();
    s.put ({in (0, kOther), out (0, kOther), QStringLiteral ("guasto 1")});   // radio spenta
    CHECK (s.wait (QStringLiteral ("RX GUASTO 1"), 30, fault));
    s.listen (15);
    CHECK (samples (1));
    int const back = s.log ().size ();
    s.put ({in (0, kOther), in (2, kCodec), out (0, kOther), out (2, kCodec)});
    CHECK (s.wait (QStringLiteral ("RX AUDIO 2 ") + kCodec, 60, back));
    s.listen (3);
    CHECK (samples (1));
    CHECK (0 == s.count (kOther));
    CHECK (0 == s.count (QStringLiteral ("TX APERTA")));
    CHECK (s.close ());
  }

  // voce 609
  void dualListening ()
  {
    Receiver sdr;
    auto settings = sdr.settings ();
    settings.insert (QStringLiteral ("NBM/Sdr/Enabled"), true);
    settings.insert (QStringLiteral ("NBM/Sdr/SameFreq"), true);
    Station s {QStringLiteral ("AUDIODOPPIO")};
    CHECK (s.start ({in (0, kOther), in (1, kCodec), out (0, kOther), out (1, kCodec)}, settings));
    CHECK (s.wait (QStringLiteral ("RX AUDIO 1 ") + kCodec, 120));
    CHECK (s.ready ());
    CHECK (sdr.connected ());
    int const fault = s.log ().size ();
    s.put ({in (0, kOther), out (0, kOther), QStringLiteral ("guasto 1")});
    CHECK (s.wait (QStringLiteral ("RX GUASTO 1"), 30, fault));
    s.listen (12);
    CHECK (sdr.connected ());
    s.put ({in (0, kOther), in (2, kCodec), out (0, kOther), out (2, kCodec)});
    CHECK (s.wait (QStringLiteral ("RX AUDIO 2 ") + kCodec, 60, fault));
    s.listen (3);
    CHECK (sdr.connected ());
    CHECK (0 == s.count (kOther));
    CHECK (0 == s.count (QStringLiteral ("TX APERTA")));
    CHECK (s.close ());
  }

  // voce 610
  void fromSdrToCard ()
  {
    Receiver sdr;
    auto settings = sdr.settings ();
    settings.insert (QStringLiteral ("NBM/Sdr/Enabled"), true);
    Station s {QStringLiteral ("AUDIORITORNO")};
    CHECK (s.start ({in (0, kOther), in (1, kCodec), out (0, kOther), out (1, kCodec)}, settings));
    CHECK (s.ready ());
    for (int i = 0; i < 20 && !sdr.connected (); ++i) s.listen (1);
    CHECK (sdr.connected ());
    CHECK (s.done (QStringLiteral ("accendi monitorButton")));
    s.put ({in (0, kOther), in (1, kOther), out (0, kOther), out (1, kOther)});
    s.listen (2);
    // doppio ascolto dal menu: la ricezione torna alla radio
    CHECK (s.done (QStringLiteral ("clic monitorButton")));
    CHECK (s.done (QStringLiteral ("azione nbmActDualSdr")));
    s.listen (3);
    CHECK (0 == s.count (kOther));
    CHECK (s.done (QStringLiteral ("clic monitorButton")));
    s.listen (8);
    CHECK (0 == s.count (kOther));
    int const back = s.log ().size ();
    s.put ({in (0, kOther), in (1, kOther), in (2, kCodec), out (0, kOther), out (1, kOther), out (2, kCodec)});
    CHECK (s.wait (QStringLiteral ("RX AUDIO 2 ") + kCodec, 60, back));
    // solo SDR e di nuovo doppio ascolto, a Monitor acceso: si riapre la scheda giusta col numero nuovo
    CHECK (s.done (QStringLiteral ("azione nbmActDualSdr")));
    s.listen (3);
    s.put ({in (0, kOther), in (2, kOther), in (3, kCodec), out (0, kOther), out (2, kOther), out (3, kCodec)});
    s.listen (2);
    int const again = s.log ().size ();
    CHECK (s.done (QStringLiteral ("azione nbmActDualSdr")));
    CHECK (s.wait (QStringLiteral ("RX AUDIO 3 ") + kCodec, 60, again));
    CHECK (0 == s.count (kOther));
    CHECK (0 == s.count (QStringLiteral ("TX APERTA")));
    CHECK (s.close ());
  }
};

QTEST_GUILESS_MAIN (TestNbmAudioCard)

#include "test_nbm_audio_card.moc"
