// IC8TEM-Claude (11/12, voce 310, IC8TEM: «comandi testuali», con l'elenco dei parametri di YA-ROT): testo di
// --view-cfg. Si prova: istanza mai avviata (niente creato), istanza configurata (percorsi, radio, stazione, primo
// avvio, porte), radio TCI (niente porta COM vecchia), --config diverso, sola lettura (il .ini resta identico e non
// nasce nessun file) e che ogni frase passi dalla traduzione, contesto «NbmViewCfg», con la sua riga in wsjtx_it.ts.
#include <QtTest>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>
#include <QSettings>
#include <QTemporaryDir>
#include <QTranslator>

#include "widgets/NbmViewCfg.hpp"

namespace
{
  // traduttore finto: annota le frasi chieste nel contesto NbmViewCfg e le restituisce marcate
  class Recorder : public QTranslator
  {
  public:
    QSet<QString> asked;
    bool isEmpty () const override {return false;}
    QString translate (char const * context, char const * source, char const * = nullptr, int = -1) const override
    {
      if (QByteArray {context} != "NbmViewCfg") return {};
      const_cast<Recorder *> (this)->asked.insert (QString::fromUtf8 (source));
      return QStringLiteral ("«") + QString::fromUtf8 (source) + QStringLiteral ("»");
    }
  };

  QString findLine (QStringList const& lines, QString const& start)
  {
    for (auto const& l : lines)
      if (l.startsWith (start)) return l;
    return {};
  }
}

class TestNbmViewCfg : public QObject
{
  Q_OBJECT

private:
  QTemporaryDir m_dir;

  nbm::viewcfg::Inputs inputs (QString const& name)
  {
    QDir const root {m_dir.path ()};
    nbm::viewcfg::Inputs in;
    in.label = QStringLiteral ("NBMODES-IC8TEM");
    in.version = QStringLiteral ("1.9.0");
    in.instance = name;
    in.iniPath = root.filePath (name + QStringLiteral ("/cfg/") + name + QStringLiteral (".ini"));
    in.dataDir = root.filePath (name + QStringLiteral ("/data"));
    in.tempDir = root.filePath (name + QStringLiteral ("/tmp"));
    in.programDir = root.filePath (QStringLiteral ("bin"));
    return in;
  }

  void writeIni (QString const& path, QVariantMap const& values)
  {
    QDir {}.mkpath (QFileInfo {path}.absolutePath ());
    QSettings st {path, QSettings::IniFormat};
    for (auto i = values.cbegin (); i != values.cend (); ++i) st.setValue (i.key (), i.value ());
    st.sync ();
    QCOMPARE (st.status (), QSettings::NoError);
  }

private slots:
  void initTestCase ()
  {
    QVERIFY (m_dir.isValid ());
  }

  void neverStarted ()
  {
    auto in = inputs (QStringLiteral ("nuova"));
    auto const lines = nbm::viewcfg::lines (in);
    QCOMPARE (lines.value (0), QStringLiteral ("NBMODES-IC8TEM 1.9.0"));
    QVERIFY (findLine (lines, QStringLiteral ("Settings file (.ini): ")).endsWith (QStringLiteral ("(not created yet)")));
    QVERIFY (findLine (lines, QStringLiteral ("CALL3.TXT: ")).endsWith (QStringLiteral ("(not created yet)")));
    QVERIFY (findLine (lines, QStringLiteral ("Error reports (crashes): ")).endsWith (QStringLiteral ("(not created yet)")));
    QVERIFY (findLine (lines, QStringLiteral ("Older copies of the verbose log: ")).isEmpty ());   // verbose-logs non si crea piu'
    QCOMPARE (findLine (lines, QStringLiteral ("Callsign: ")), QStringLiteral ("Callsign: not set"));
    QCOMPARE (findLine (lines, QStringLiteral ("Radio (CAT): ")), QStringLiteral ("Radio (CAT): none, no CAT control"));
    QCOMPARE (findLine (lines, QStringLiteral ("First-run setup done: ")), QStringLiteral ("First-run setup done: no"));
    QCOMPARE (findLine (lines, QStringLiteral ("Serial ports found: ")), QStringLiteral ("Serial ports found: none"));
    QCOMPARE (lines.last (), QStringLiteral ("This instance has never been started: nothing has been created."));
    // niente creato: ne' la cartella dell'istanza ne' quella dei dati
    QVERIFY (!QFileInfo::exists (QDir {m_dir.path ()}.filePath (QStringLiteral ("nuova"))));
  }

  void configured ()
  {
    auto in = inputs (QStringLiteral ("hf"));
    writeIni (in.iniPath, {
        {QStringLiteral ("MultiSettings/CurrentName"), QStringLiteral ("Contest")},
        {QStringLiteral ("Configuration/MyCall"), QStringLiteral ("IC8TEM")},
        {QStringLiteral ("Configuration/MyGrid"), QStringLiteral ("JN70")},
        {QStringLiteral ("Configuration/Rig"), QStringLiteral ("Icom IC-7300")},
        {QStringLiteral ("Configuration/CATSerialPort"), QStringLiteral ("COM3")},
        {QStringLiteral ("Configuration/CATTCIPort"), QStringLiteral ("127.0.0.1:50001")},
        {QStringLiteral ("NBM/FirstRunDone"), true}});
    QDir data {in.dataDir};
    QVERIFY (data.mkpath (QStringLiteral ("verbose-archive")));
    QVERIFY (data.mkpath (QStringLiteral ("CrashReports")));
    QVERIFY (data.mkpath (QStringLiteral ("verbose-logs")));   // rimasta da un'installazione vecchia
    {
      QFile call3 {data.filePath (QStringLiteral ("CALL3.TXT"))};
      QVERIFY (call3.open (QIODevice::WriteOnly));
      call3.write ("IC8TEM,JN70\n");
    }
    in.serialPorts = QStringList {QStringLiteral ("COM1"), QStringLiteral ("COM3")};

    QFile ini {in.iniPath};
    QVERIFY (ini.open (QIODevice::ReadOnly));
    auto const before = ini.readAll ();
    ini.close ();
    auto const beforeTime = QFileInfo {in.iniPath}.lastModified ();
    auto const beforeEntries = data.entryList (QDir::AllEntries | QDir::NoDotAndDotDot);

    auto const lines = nbm::viewcfg::lines (in);
    QCOMPARE (findLine (lines, QStringLiteral ("Instance: ")), QStringLiteral ("Instance: hf"));
    QCOMPARE (findLine (lines, QStringLiteral ("Configuration in use: ")), QStringLiteral ("Configuration in use: Contest"));
    QCOMPARE (findLine (lines, QStringLiteral ("Callsign: ")), QStringLiteral ("Callsign: IC8TEM"));
    QCOMPARE (findLine (lines, QStringLiteral ("Locator: ")), QStringLiteral ("Locator: JN70"));
    QCOMPARE (findLine (lines, QStringLiteral ("Radio (CAT): ")), QStringLiteral ("Radio (CAT): Icom IC-7300"));
    QCOMPARE (findLine (lines, QStringLiteral ("CAT serial port: ")), QStringLiteral ("CAT serial port: COM3"));
    QVERIFY (findLine (lines, QStringLiteral ("CAT network address: ")).isEmpty ());
    QVERIFY (findLine (lines, QStringLiteral ("TCI address: ")).isEmpty ());   // radio seriale: la porta TCI non conta
    QCOMPARE (findLine (lines, QStringLiteral ("First-run setup done: ")), QStringLiteral ("First-run setup done: yes"));
    QCOMPARE (findLine (lines, QStringLiteral ("Serial ports found: ")), QStringLiteral ("Serial ports found: COM1, COM3"));
    QCOMPARE (findLine (lines, QStringLiteral ("CALL3.TXT: ")),
              QStringLiteral ("CALL3.TXT: ") + QDir::toNativeSeparators (data.absoluteFilePath (QStringLiteral ("CALL3.TXT"))));
    QVERIFY (!findLine (lines, QStringLiteral ("Daily copies of the verbose log: ")).contains (QStringLiteral ("not created")));
    QVERIFY (!findLine (lines, QStringLiteral ("Error reports (crashes): ")).contains (QStringLiteral ("not created")));
    auto const olderAt = lines.indexOf (findLine (lines, QStringLiteral ("Older copies of the verbose log: ")));
    QVERIFY (olderAt > 0);
    QCOMPARE (lines.value (olderAt + 1), findLine (lines, QStringLiteral ("Error reports (crashes): ")));   // subito prima degli errori
    QVERIFY (findLine (lines, QStringLiteral ("Verbose log: ")).endsWith (QStringLiteral ("(not created yet)")));
    QVERIFY (findLine (lines, QStringLiteral ("Configuration asked with --config: ")).isEmpty ());
    QVERIFY (!lines.contains (QStringLiteral ("This instance has never been started: nothing has been created.")));

    // sola lettura: .ini identico, nessun file nuovo nei dati
    QVERIFY (ini.open (QIODevice::ReadOnly));
    QCOMPARE (ini.readAll (), before);
    QCOMPARE (QFileInfo {in.iniPath}.lastModified (), beforeTime);
    QCOMPARE (data.entryList (QDir::AllEntries | QDir::NoDotAndDotDot), beforeEntries);

    // --config diverso da quello in uso: si dice che non e' applicato; uguale: nessuna riga
    in.configAsked = QStringLiteral ("Default");
    QCOMPARE (findLine (nbm::viewcfg::lines (in), QStringLiteral ("Configuration asked with --config: ")),
              QStringLiteral ("Configuration asked with --config: Default (not applied by --view-cfg)"));
    in.configAsked = QStringLiteral ("Contest");
    QVERIFY (findLine (nbm::viewcfg::lines (in), QStringLiteral ("Configuration asked with --config: ")).isEmpty ());
  }

  void tciRadio ()
  {
    auto in = inputs (QStringLiteral ("tci"));
    writeIni (in.iniPath, {
        {QStringLiteral ("Configuration/Rig"), QStringLiteral ("TCI-client2")},
        {QStringLiteral ("Configuration/CATTCIPort"), QStringLiteral ("127.0.0.1:50001")},
        {QStringLiteral ("Configuration/CATTCIPort2"), QStringLiteral ("192.168.1.20:50002")},
        {QStringLiteral ("Configuration/CATSerialPort"), QStringLiteral ("COM9")}});   // rimasta da una radio vecchia
    auto lines = nbm::viewcfg::lines (in);
    QCOMPARE (findLine (lines, QStringLiteral ("Radio (CAT): ")), QStringLiteral ("Radio (CAT): TCI-client2"));
    QCOMPARE (findLine (lines, QStringLiteral ("TCI address: ")), QStringLiteral ("TCI address: 192.168.1.20:50002"));
    QVERIFY (findLine (lines, QStringLiteral ("CAT serial port: ")).isEmpty ());

    // TCI-client1 senza porta propria: quella comune, come Configuration::read_settings
    writeIni (in.iniPath, {{QStringLiteral ("Configuration/Rig"), QStringLiteral ("TCI-client1")}});
    lines = nbm::viewcfg::lines (in);
    QCOMPARE (findLine (lines, QStringLiteral ("TCI address: ")), QStringLiteral ("TCI address: 127.0.0.1:50001"));
  }

  void everyPhraseIsTranslated ()
  {
    Recorder rec;
    QVERIFY (QCoreApplication::installTranslator (&rec));
    auto in = inputs (QStringLiteral ("hf"));   // configurata (voce precedente)
    in.configAsked = QStringLiteral ("Altra");
    auto lines = nbm::viewcfg::lines (in);
    auto const tci = nbm::viewcfg::lines (inputs (QStringLiteral ("tci")));
    auto const fresh = nbm::viewcfg::lines (inputs (QStringLiteral ("mai")));
    QCoreApplication::removeTranslator (&rec);
    lines << tci << fresh;
    // ogni riga non vuota, salvo quelle con nome e versione, passa dalla traduzione
    for (auto const& line : lines)
      if (!line.isEmpty () && line != QStringLiteral ("NBMODES-IC8TEM 1.9.0"))
        QVERIFY2 (line.startsWith (QStringLiteral ("«")), qPrintable (line));

    // ...e ogni frase chiesta ha la sua traduzione italiana nel contesto NbmViewCfg di wsjtx_it.ts
    QFile ts {QStringLiteral (NBM_SOURCE_DIR "/translations/wsjtx_it.ts")};
    QVERIFY (ts.open (QIODevice::ReadOnly));
    auto const all = QString::fromUtf8 (ts.readAll ());
    int const at = all.indexOf (QStringLiteral ("<name>NbmViewCfg</name>"));
    QVERIFY2 (at > 0, "manca il contesto NbmViewCfg in wsjtx_it.ts");
    auto const ctx = all.mid (at, all.indexOf (QStringLiteral ("</context>"), at) - at);
    QMap<QString, QString> it;
    QRegularExpression const msg {QStringLiteral ("<source>(.*?)</source>\\s*<translation>(.*?)</translation>"),
                                  QRegularExpression::DotMatchesEverythingOption};
    for (auto m = msg.globalMatch (ctx); m.hasNext ();)
      {
        auto const one = m.next ();
        auto unescape = [] (QString s) {
            return s.replace (QStringLiteral ("&lt;"), QStringLiteral ("<")).replace (QStringLiteral ("&gt;"), QStringLiteral (">"))
                    .replace (QStringLiteral ("&quot;"), QStringLiteral ("\"")).replace (QStringLiteral ("&apos;"), QStringLiteral ("'"))
                    .replace (QStringLiteral ("&amp;"), QStringLiteral ("&"));
          };
        it.insert (unescape (one.captured (1)), unescape (one.captured (2)));
      }
    for (auto const& s : rec.asked)
      {
        QVERIFY2 (it.contains (s), qPrintable (QStringLiteral ("manca in wsjtx_it.ts: ") + s));
        QVERIFY2 (!it.value (s).trimmed ().isEmpty (), qPrintable (QStringLiteral ("traduzione vuota: ") + s));
        // i segnaposto %1 restano nella traduzione
        QCOMPARE (it.value (s).count (QStringLiteral ("%1")), s.count (QStringLiteral ("%1")));
      }
    QVERIFY (rec.asked.size () >= 20);
  }
};

QTEST_GUILESS_MAIN (TestNbmViewCfg)

#include "test_nbm_view_cfg.moc"
