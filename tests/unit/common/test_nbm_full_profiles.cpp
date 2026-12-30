// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 650, chiesta da Luca IZ5MMT, Maurizio IU1MJS e Carmelo IT9RWB): profili completi (radio, audio e
// impostazioni). Qui le regole pure: elenco dei profili nel .ini, nomi, cause del rifiuto, frequenza, --config con --rig-name.
#include <QtTest>
#include <QFile>
#include <QTemporaryDir>
#include "widgets/NbmFullProfiles.hpp"

using namespace nbm::fullprof;

namespace
{
  QByteArray bytes (QString const& path)
  {
    QFile f {path};
    return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {};
  }
}

class TestNbmFullProfiles : public QObject
{
  Q_OBJECT

  QTemporaryDir dir_;
  QString ini (char const * name) {return dir_.filePath (QString {"%1-%2.ini"}.arg (QTest::currentTestFunction (), name));}

private Q_SLOTS:
  void initTestCase () {QVERIFY2 (dir_.isValid (), qPrintable (dir_.errorString ()));}

  // .ini di WSJT-X con quattro Configurazioni: si ritrovano tutte, anche una azzerata (solo il segnaposto) e una fatta solo di
  // impostazioni strane; restano fuori il gruppo comune e gli avanzi della voce 570
  void oldConfigurationsFound ()
  {
    QSettings s {ini ("a"), QSettings::IniFormat};
    s.setValue ("Configuration/MyCall", "K1ABC");
    s.setValue ("Astro/window", 1);
    s.setValue ("MultiSettings/CurrentName", "Default");
    s.setValue ("MultiSettings/UiLanguage", "it");
    s.setValue ("MultiSettings/QO-100/Configuration/Rig", "Icom IC-9700");
    s.setValue ("MultiSettings/144 && 432/Common/Mode", "Q65");
    s.setValue ("MultiSettings/Vuota/MultiSettingsPlaceHolder", QVariant {});
    s.setValue ("MultiSettings/Strana/Qualcosa/x", 1);
    s.setValue ("MultiSettings/NBM/SubProfiles/Active", 1);       // avanzo della 570
    s.setValue ("MultiSettings/Astro/window", 1);                 // idem
    s.setValue ("NbmMultiSettingsShared/SubProfiles/Ready", true);
    QCOMPARE (names (s), (QStringList {"144 && 432", "Default", "QO-100", "Strana", "Vuota"}));
    QCOMPARE (currentName (s), QString {"Default"});
    QVERIFY (s.group ().isEmpty ());
  }

  // una configurazione che si chiama come un gruppo del programma e' vera se ha dentro le impostazioni
  void profileNamedLikeAGroup ()
  {
    QStringList const program {"NBM", "Astro"};
    QVERIFY (!realProfile ("NBM", {"SubProfiles"}, false, program));
    QVERIFY (realProfile ("NBM", {"SubProfiles", "Configuration"}, false, program));
    QVERIFY (realProfile ("NBM", {}, true, program));
    QVERIFY (realProfile ("Casa", {"SubProfiles"}, false, program));
  }

  void findByName ()
  {
    QStringList const all {"Default", "QO-100", "144 && 432"};
    QCOMPARE (findName ("QO-100", all), QString {"QO-100"});
    QCOMPARE (findName (" qo-100 ", all), QString {"QO-100"});
    QCOMPARE (findName ("144 & 432", all), QString {"144 && 432"});
    QCOMPARE (findName ("144 && 432", all), QString {"144 && 432"});
    QVERIFY (findName ("QO", all).isEmpty ());
    QVERIFY (findName ("", all).isEmpty ());
    QCOMPARE (findName ("casa", {"Casa", "casa"}), QString {"casa"});   // prima il nome esatto
  }

  void badNames ()
  {
    QStringList const taken {"Default", "144 && 432"}, reserved {"CurrentName", "UiLanguage", "NBM"};
    QCOMPARE (nameProblem ("QO-100", taken, reserved), QString {});
    QCOMPARE (nameProblem ("  ", taken, reserved), QString {"name"});
    QCOMPARE (nameProblem ("a/b", taken, reserved), QString {"chars"});
    QCOMPARE (nameProblem ("a\\b", taken, reserved), QString {"chars"});
    QCOMPARE (nameProblem ("default", taken, reserved), QString {"used"});
    QCOMPARE (nameProblem (" 144 & 432", taken, reserved), QString {"used"});
    QCOMPARE (nameProblem ("currentname", taken, reserved), QString {"used"});
    QCOMPARE (nameProblem ("nbm", taken, reserved), QString {"used"});
    QCOMPARE (toStore (" 144 & 432 "), QString {"144 && 432"});
    QCOMPARE (shown ("144 && 432"), QString {"144 & 432"});
  }

  // ogni cosa in corso ferma il cambio con la sua causa
  void refusals ()
  {
    QVERIFY (Busy::No == busy (Station {}));
    QCOMPARE (QString {busyLog (Busy::No)}, QString {});
    struct {bool Station::* what; Busy why;} const rows[] {
      {&Station::transmitting, Busy::Tx}, {&Station::enableTx, Busy::EnableTx}, {&Station::tune, Busy::EnableTx},
      {&Station::tuner, Busy::Tuner}, {&Station::multiAnswer, Busy::MultiAnswer}, {&Station::hunt, Busy::Hunt},
      {&Station::callArm, Busy::CallArm}, {&Station::fox, Busy::Fox}, {&Station::qso, Busy::Qso}, {&Station::logWindow, Busy::LogWindow},
      {&Station::logQueue, Busy::LogQueue}, {&Station::importing, Busy::Importing}, {&Station::window, Busy::Window}};
    for (auto const& r : rows)
      {
        Station s;
        s.*r.what = true;
        QVERIFY2 (r.why == busy (s), busyLog (r.why));
        QVERIFY (!QString {busyLog (r.why)}.isEmpty ());
      }
    Station s;
    s.transmitting = s.tune = true;                 // col Tune acceso si dice di spegnere quello
    QVERIFY (Busy::EnableTx == busy (s));
    s.tune = false;
    s.qso = s.hunt = true;
    QVERIFY (Busy::Tx == busy (s));
  }

  void button ()
  {
    QCOMPARE (buttonText ("Casa", "Default", 1), QString {"Casa"});
    QCOMPARE (buttonText ("Un nome molto lungo", "Default", 1).size (), 14);
    QCOMPARE (buttonText ("Casa", "QO-100", 2), QStringLiteral ("Casa · QO-100"));
    QCOMPARE (buttonText ("Casa", "casa", 2), QString {"Casa"});                // uguali: una volta sola
    QVERIFY (buttonText ("Un nome molto lungo", "Un altro nome molto lungo", 3).size () <= 27);
  }

  // voce 845, DK5EW: «it says IC-9700, but the CAT settings are still set to the FTDX10»
  void radioChanges ()
  {
    QVariantMap const icom {{"Rig", "Icom IC-9700"}, {"CATSerialPort", "COM5"}, {"CATSerialRate", 115200}, {"SoundInName", "USB A"}};
    auto const with = [&icom] (char const * key, QVariant const& value) {auto m = icom; m.insert (key, value); return m;};
    QVERIFY (!radioChanged (icom, icom));
    QVERIFY (radioChanged (icom, with ("Rig", "Yaesu FTDX-10")));
    QVERIFY (radioChanged (icom, with ("CATSerialPort", "COM7")));
    QVERIFY (radioChanged (icom, with ("CATSerialRate", 38400)));
    QVERIFY (radioChanged (icom, with ("SoundInName", "USB B")));
    QVERIFY (!radioChanged (icom, with ("SoundOutName", "USB A")));      // prima vuota: la riempie il programma
    QVERIFY (!radioChanged (icom, with ("Polling", 5)));                 // la stessa radio, regolata
    QVERIFY (!radioChanged ({}, {{"Rig", "None"}}));
    QVERIFY (radioChanged ({}, icom));
    QVERIFY (!radioChanged ({{"Rig", "None"}, {"CATSerialPort", "COM5"}}, {{"Rig", "None"}, {"CATSerialPort", "COM7"}}));
  }

  void radioGoesBack ()
  {
    QSettings s {ini ("indietro"), QSettings::IniFormat};
    s.setValue ("MultiSettings/CurrentName", "Default");
    s.setValue ("Configuration/Rig", "Icom IC-9700");
    s.setValue ("Configuration/CATSerialPort", "COM5");
    s.setValue ("Configuration/MyCall", "DK5EW");
    auto before = radioOf (s);
    QCOMPARE (before.size (), radioKeys ().size ());
    before.insert (kRadioDial, 144174000ull);
    s.setValue ("MultiSettings/Default/Common/DialFreq", 14074000ull);
    auto keys = radioKeys ();
    QCOMPARE (keys.removeDuplicates (), 0);
    holdRadio (s, currentName (s), before);
    // il cambio, come lo scrive MultiSettings: il profilo lasciato ha la radio nuova
    s.setValue ("MultiSettings/CurrentName", "FTDX10");
    s.setValue ("MultiSettings/Default/Configuration/Rig", "Yaesu FTDX-10");
    s.setValue ("MultiSettings/Default/Configuration/CATSerialPort", "COM7");
    s.setValue ("MultiSettings/Default/Configuration/PTTport", "COM8");   // prima non c'era
    s.setValue ("MultiSettings/Default/Configuration/MyCall", "DK5EW/P");
    s.setValue ("Configuration/Rig", "Yaesu FTDX-10");
    QCOMPARE (returnRadio (s), QString {"Default"});
    QCOMPARE (s.value ("MultiSettings/Default/Configuration/Rig").toString (), QString {"Icom IC-9700"});
    QCOMPARE (s.value ("MultiSettings/Default/Configuration/CATSerialPort").toString (), QString {"COM5"});
    QVERIFY (!s.contains ("MultiSettings/Default/Configuration/PTTport"));
    QCOMPARE (s.value ("MultiSettings/Default/Common/DialFreq").toULongLong (), 144174000ull);
    QCOMPARE (s.value ("MultiSettings/Default/Configuration/MyCall").toString (), QString {"DK5EW/P"});   // il resto non si tocca
    QCOMPARE (s.value ("Configuration/Rig").toString (), QString {"Yaesu FTDX-10"});
    QCOMPARE (returnRadio (s), QString {});                              // una volta sola
    QVERIFY (names (s) == (QStringList {"Default", "FTDX10"}));

    // cambio non avvenuto: il profilo e' ancora quello in uso
    holdRadio (s, "FTDX10", before);
    QCOMPARE (returnRadio (s), QString {});
    QCOMPARE (s.value ("Configuration/Rig").toString (), QString {"Yaesu FTDX-10"});
    // un cambio normale non lascia niente
    holdRadio (s, "FTDX10", before);
    holdRadio (s, "FTDX10", {});
    s.setValue ("MultiSettings/CurrentName", "Default");
    QCOMPARE (returnRadio (s), QString {});
  }

  void proposedName ()
  {
    QCOMPARE (nameFrom ("IC-9700", {"Default"}), QString {"IC-9700"});
    QCOMPARE (nameFrom ("ic-9700", {"IC-9700"}), QString {"ic-9700 (2)"});
    QCOMPARE (nameFrom ("IC8TEM/P", {}), QString {"IC8TEM-P"});
    QCOMPARE (nameFrom ("a\\b", {}), QString {"a-b"});
    QCOMPARE (nameFrom ("Radio & due", {"Radio && due"}), QString {"Radio & due (2)"});
    auto const longest = nameFrom (QString {60, QLatin1Char {'x'}}, {});
    QVERIFY (longest.size () <= kMaxName - 5);
    QVERIFY (nameProblem (nameFrom ("IC8TEM/P", {"IC8TEM-P"}), {"IC8TEM-P"}, {}).isEmpty ());
  }

  void dial ()
  {
    QSettings s {ini ("a"), QSettings::IniFormat};
    s.setValue ("Configuration/Rig", "Icom IC-9700");
    s.setValue ("Configuration/CATSerialPort", "COM7");
    auto const rig = rigOf (s);
    QCOMPARE (rig.value ("Rig").toString (), QString {"Icom IC-9700"});
    QVERIFY (keepDial (rig, "FT8", rig, "FT8", 144174000ull));
    QVERIFY (!keepDial (rig, "FT8", rig, "Q65", 144174000ull));                 // altro modo
    QVERIFY (!keepDial (rig, "FreqCal", rig, "FreqCal", 10000000ull));          // riparte dal primo campione
    QVERIFY (!keepDial (rig, "FT8", rig, "FT8", QVariant {}));
    QVERIFY (!keepDial (rig, "FT8", rig, "FT8", 0));
    s.setValue ("Configuration/CATSerialPort", "COM8");
    QVERIFY (!keepDial (rig, "FT8", rigOf (s), "FT8", 144174000ull));           // stesso modello, altra radio
    s.setValue ("Configuration/Rig", "None");
    s.setValue ("Configuration/SoundInName", "USB Audio CODEC");
    auto const none = rigOf (s);
    s.setValue ("Configuration/CATSerialPort", "COM9");
    QVERIFY (keepDial (none, "FT8", rigOf (s), "FT8", 14074000ull));            // senza CAT tutti e due, stessa scheda audio
    s.setValue ("Configuration/SoundInName", "2-USB Audio CODEC");
    QVERIFY (!keepDial (none, "FT8", rigOf (s), "FT8", 14074000ull));           // altra scheda: un'altra radio
    QVERIFY (!keepDial (rig, "FT8", none, "FT8", 14074000ull));                 // da una radio col CAT a una senza
  }

  void freeNames ()
  {
    QCOMPARE (freeName ("Casa", {"Default"}), QString {"Casa"});
    QCOMPARE (freeName ("Default", {"default"}), QString {"Default (2)"});
    QCOMPARE (freeName ("Default", {"default", "DEFAULT (2)"}), QString {"Default (3)"});
  }

  // riga «=== profilo ===» nei pannelli: gli stati degli altri segni (e -1, nessun segno) non la imitano
  void profileLine ()
  {
    QVERIFY (isProfileLine (kProfileLine));
    for (int state : {-1, 0, 1, 2, 4, 32, 64, 128, 255}) QVERIFY2 (!isProfileLine (state), qPrintable (QString::number (state)));
  }

  // il programma riparte da solo (aggiornamento, radio bloccata): stessa istanza e profilo in uso, non quelli del collegamento
  void restartsWithTheProfileInUse ()
  {
    QCOMPARE (restartArguments ({}, {}, "Casa", false), QStringList {});                 // avvio di sempre: niente da aggiungere
    QCOMPARE (restartArguments ({"--force-setup"}, {}, "Casa", false), QStringList {});  // voce 147
    QCOMPARE (restartArguments ({}, {}, "Casa", true), QStringList {"--config=Casa"});
    QCOMPARE (restartArguments ({"--config=QO-100"}, {}, "Casa", false), (QStringList {"--config=QO-100", "--config=Casa"}));   // vale l'ultimo
    QCOMPARE (restartArguments ({"-c", "QO-100"}, {}, "144 && 432", false), (QStringList {"-c", "QO-100", "--config=144 && 432"}));
    QCOMPARE (restartArguments ({"-r", "SAT"}, "SAT", "Casa", false), (QStringList {"-r", "SAT"}));
    QCOMPARE (restartArguments ({"--rig-name=SAT"}, "SAT", "Casa", true), (QStringList {"--rig-name=SAT", "--config=Casa"}));
    // seconda istanza aperta dalla finestra «gia' aperto»: senza --rig-name ripartirebbe la principale
    QCOMPARE (restartArguments ({}, "IC9700", "Casa", false), QStringList {"--rig-name=IC9700"});
    QCOMPARE (restartArguments ({"--test-mode"}, "prova", "Casa", false), QStringList {"--test-mode"});
  }

  // --config=QO-100 --rig-name=SAT, prima volta: l'istanza nasce col profilo della principale; il .ini della principale non cambia
  void borrowIntoANewInstance ()
  {
    auto const main = ini ("main"), mine = ini ("sat");
    {
      QSettings s {main, QSettings::IniFormat};
      s.setValue ("Configuration/MyCall", "K1ABC");
      s.setValue ("Configuration/Rig", "Icom IC-7300");
      s.setValue ("MultiSettings/CurrentName", "Default");
      s.setValue ("MultiSettings/QO-100/Configuration/MyCall", "K1ABC/P");
      s.setValue ("MultiSettings/QO-100/Configuration/Rig", "Icom IC-9700");
      s.setValue ("MultiSettings/QO-100/NBM/SubProfiles/List/size", 0);
      s.setValue ("MultiSettings/QO-100/NBM/Held/Wavelog", "<call:5>K9XYZ <eor>");   // li manda la principale, una volta sola
      s.setValue ("MultiSettings/UiLanguage", "it");
      s.setValue ("NbmMultiSettingsShared/SubProfiles/Ready", true);
      QSettings t {mine, QSettings::IniFormat};              // MultiSettings, aprendo il file, ci ha gia' scritto il nome di serie
      t.setValue ("MultiSettings/CurrentName", "Default");
      t.setValue ("NbmMultiSettingsShared/LastFull", "Default");
    }
    auto const before = bytes (main);
    QVERIFY (!before.isEmpty ());
    QVERIFY (borrow (main, mine, "qo-100"));
    QCOMPARE (bytes (main), before);
    {
      QSettings s {mine, QSettings::IniFormat};
      QCOMPARE (names (s), QStringList {"QO-100"});
      QCOMPARE (currentName (s), QString {"QO-100"});
      QCOMPARE (s.value ("Configuration/Rig").toString (), QString {"Icom IC-9700"});
      QCOMPARE (s.value ("Configuration/MyCall").toString (), QString {"K1ABC/P"});
      QVERIFY (!s.contains ("NbmMultiSettingsShared/SubProfiles/Ready"));
      QVERIFY (!s.contains ("NBM/Held/Wavelog"));
      QCOMPARE (s.value ("MultiSettings/UiLanguage").toString (), QString {"it"});
    }
    QVERIFY (!borrow (main, mine, "QO-100"));         // c'e' gia': non si riscrive
    QVERIFY (!borrow (main, mine, "Nessuno"));        // non c'e' da nessuna parte
    QVERIFY (!borrow (main, mine, ""));
    QVERIFY (!borrow (main, main, "Nessuno"));
    QVERIFY (!borrow (ini ("manca"), mine, "Default"));
    QVERIFY (!QFile::exists (ini ("manca")));
  }

  // l'istanza ha gia' le sue impostazioni: il profilo (qui quello in uso nella principale) si aggiunge accanto
  void borrowIntoAUsedInstance ()
  {
    auto const main = ini ("main"), mine = ini ("sat");
    {
      QSettings s {main, QSettings::IniFormat};
      s.setValue ("Configuration/Rig", "Icom IC-7300");
      s.setValue ("MultiSettings/CurrentName", "HF");
      s.setValue ("MultiSettings/QO-100/Configuration/Rig", "Icom IC-9700");
      QSettings t {mine, QSettings::IniFormat};
      t.setValue ("Configuration/Rig", "Flex");
      t.setValue ("MultiSettings/CurrentName", "Default");
    }
    QVERIFY (borrow (main, mine, "HF"));
    QSettings t {mine, QSettings::IniFormat};
    QCOMPARE (names (t), (QStringList {"Default", "HF"}));
    QCOMPARE (currentName (t), QString {"Default"});
    QCOMPARE (t.value ("Configuration/Rig").toString (), QString {"Flex"});
    QCOMPARE (t.value ("MultiSettings/HF/Configuration/Rig").toString (), QString {"Icom IC-7300"});
    QVERIFY (!t.contains ("MultiSettings/HF/MultiSettings/QO-100/Configuration/Rig"));
  }

  // QSO in coda per Wavelog: con un altro indirizzo nel profilo nuovo aspettano in quello di prima e poi tornano, tutti
  void queueWaitsInItsProfile ()
  {
    auto const file = dir_.filePath ("coda.adi");
    auto const put = [&file] (QByteArray const& text) {
      QFile f {file};
      QVERIFY (f.open (QIODevice::WriteOnly));
      f.write (text);
    };
    QSettings s {ini ("a"), QSettings::IniFormat};
    holdQueue (s, "NBM/Held/Wavelog", file);                  // niente in coda: niente da mettere da parte
    QVERIFY (!s.contains ("NBM/Held/Wavelog"));
    put ("<call:5>K1ABC <eor>\r\n<call:6>K1ABC\xc3\xa8 <eor>\n");
    auto const text = bytes (file);
    holdQueue (s, "NBM/Held/Wavelog", file);
    QVERIFY (!QFile::exists (file));
    {
      QSettings again {ini ("a"), QSettings::IniFormat};
      QCOMPARE (again.value ("NBM/Held/Wavelog").toByteArray (), text);
    }
    put ("<call:5>K9XYZ <eor>\n");                            // intanto l'altro profilo ne ha messo uno suo
    releaseQueue (s, "NBM/Held/Wavelog", file);
    QCOMPARE (bytes (file), QByteArray {"<call:5>K9XYZ <eor>\n"} + text);
    QVERIFY (!s.contains ("NBM/Held/Wavelog"));
    releaseQueue (s, "NBM/Held/Wavelog", file);               // una volta sola
    QCOMPARE (bytes (file).count ("<eor>"), 3);
    s.setValue ("NBM/Held/Wavelog", text);
    releaseQueue (s, "NBM/Held/Wavelog", dir_.filePath ("non-c-e/coda.adi"));   // file che non si scrive: restano qui
    QCOMPARE (s.value ("NBM/Held/Wavelog").toByteArray (), text);
  }

  // i QSO in coda aspettano solo se nell'altro profilo cambia dove vanno
  void differentLog ()
  {
    QSettings s {ini ("a"), QSettings::IniFormat};
    s.setValue ("Configuration/CloudLog", true);
    s.setValue ("Configuration/CloudLogStationID", 1);
    s.setValue ("MultiSettings/QO-100/Configuration/CloudLog", true);
    s.setValue ("MultiSettings/QO-100/Configuration/CloudLogStationID", 1);
    QStringList const keys {"Configuration/CloudLog", "Configuration/CloudLogStationID", "Configuration/CloudLogApiUrl"};
    QVERIFY (!differ (s, "", "MultiSettings/QO-100/", keys));
    s.setValue ("MultiSettings/QO-100/Configuration/CloudLogStationID", 2);
    QVERIFY (differ (s, "", "MultiSettings/QO-100/", keys));
    QVERIFY (differ (s, "MultiSettings/QO-100/", "", keys));
    QVERIFY (!differ (s, "MultiSettings/QO-100/", "", {"Configuration/CloudLog"}));
  }

  // chiave Wavelog nel portachiavi: quella nuova di un profilo non copre quella di un altro
  void secretPlaces ()
  {
    QSettings s {ini ("a"), QSettings::IniFormat};
    s.setValue ("MultiSettings/CurrentName", "Casa");
    s.setValue ("Configuration/MyCall", "K1ABC");
    QString const key {"Configuration/CloudLogKeyAccount"};
    QCOMPARE (ownSecretAccount (s, key, "chiave"), QString {"chiave"});          // un profilo solo: il posto di sempre
    s.setValue ("MultiSettings/Club/Configuration/MyCall", "K1XYZ");
    auto const mine = ownSecretAccount (s, key, "chiave");
    QVERIFY (mine != "chiave" && mine.startsWith ("chiave/"));
    s.setValue (key, mine);
    QCOMPARE (ownSecretAccount (s, key, "chiave"), mine);                        // suo: resta quello
    s.setValue ("MultiSettings/Copia/" + key, mine);                            // copia di questo profilo
    s.setValue ("MultiSettings/Copia/Configuration/MyCall", "K1ABC");
    auto const next = ownSecretAccount (s, key, "chiave");
    QVERIFY (next != mine && next != "chiave");
  }

  // la chiave si legge e si scrive solo nel posto del suo profilo: con «wavelog-api-key» scritto a mano da qualche altra parte (una
  // voce nuova, o un'unione) un profilo mostrerebbe la chiave di un altro
  void secretAlwaysOfTheProfile ()
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/Configuration.cpp")};
    QVERIFY (f.open (QIODevice::ReadOnly));
    int found {0};
    for (auto const& line : QString::fromUtf8 (f.readAll ()).split ('\n'))
      if (line.contains ("\"wavelog-api-key\""))
        {
          ++found;
          QVERIFY2 (line.contains ("CloudLogKeyAccount"), qPrintable (line.trimmed ()));
        }
    QVERIFY (found > 0);
  }
};

QTEST_APPLESS_MAIN (TestNbmFullProfiles)
#include "test_nbm_full_profiles.moc"
