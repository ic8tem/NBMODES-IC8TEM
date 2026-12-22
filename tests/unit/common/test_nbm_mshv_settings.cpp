// IC8TEM-Claude (11/12, voci 220-234, IC8TEM: «ti indico da 220 a 225, poi da 229 a 234»): funzioni pure delle
// impostazioni prese da MSHV (widgets/NbmMshvSettings.hpp) e completamento del rapporto di crash (NbmCrashReport).
#include <QtTest>
#include <QTemporaryDir>

#include "widgets/NbmCrashReport.hpp"
#include "widgets/NbmMshvSettings.hpp"

using namespace nbm::mshvset;

class TestNbmMshvSettings final : public QObject
{
  Q_OBJECT

private slots:
  // voce 220: limiti di MSHV (HvTxW::SetMode) per famiglia
  void sLimitRanges ()
  {
    auto const jtms = sLimitSpec ("JTMS");
    QVERIFY (jtms.valid);
    QCOMPARE (jtms.min, -3);
    QCOMPARE (jtms.max, 10);
    QCOMPARE (jtms.def, 1);
    QVERIFY (!jtms.sync);
    for (auto const& m : {"ISCAT", "ISCAT-A", "ISCAT-B"})
      {
        auto const s = sLimitSpec (m);
        QVERIFY (s.valid);
        QVERIFY (s.sync);
        QCOMPARE (s.family, QStringLiteral ("ISCAT"));
        QCOMPARE (s.min, -30);
      }
    auto const jt6m = sLimitSpec ("JT6M");
    QCOMPARE (jt6m.min, -30);
    QCOMPARE (jt6m.def, 1);   // voce 148: livello JT6M normalizzato, resta +1 e non -10 di MSHV
    QVERIFY (!sLimitSpec ("FSK441").valid);   // FSK ha la sua soglia (voce 110)
    QVERIFY (!sLimitSpec ("MSK144").valid);
    QCOMPARE (sLimitKey ("ISCAT-A"), QStringLiteral ("NBM/MsSLimit/ISCAT"));
    QVERIFY (sLimitKey ("FSK441").isEmpty ());
    QCOMPARE (clampSLimit ("JTMS", -20), -3);
    QCOMPARE (clampSLimit ("JT6M", -20), -20);
    QCOMPARE (clampSLimit ("ISCAT", 40), 10);
  }

  // voce MSHV 233: codice nei bit 16-18 di nexp_decode, letto anche da lib/jt65_decode.f90 e lib/decoder_engine.f90
  void jt65Cap ()
  {
    QCOMPARE (jt65CapBits (0), 0);
    QCOMPARE (jt65CapBits (5), 0);
    for (int n : {4, 8, 16, 32})
      {
        int const bits = jt65CapBits (n);
        QVERIFY (bits >= (1 << 16) && bits < (8 << 16));
        QCOMPARE (jt65CapFromBits (bits | 32 | 64), n);   // convive con decodifica singola e VHF
        // stessa formula del Fortran: 2**(codice+1)
        QCOMPARE (1 << (((bits >> 16) & 7) + 1), n);
      }
    QCOMPARE (jt65CapFromBits (7 << 16), 0);
  }

  // voce 222
  void noDecodeLine ()
  {
    QStringList tx, lines;
    remember (tx, "120000");
    remember (lines, "120030");
    QVERIFY (!wantNoDecodeLine ("120000", tx, lines, true));   // TX
    QVERIFY (!wantNoDecodeLine ("120030", tx, lines, true));   // con righe
    QVERIFY (wantNoDecodeLine ("120015", tx, lines, true));
    QVERIFY (!wantNoDecodeLine ("120015", tx, lines, false));  // escluso dalla ricezione
    QVERIFY (!wantNoDecodeLine ("", tx, lines, true));
    QCOMPARE (noDecodeText ("120015", "no decodes"), QStringLiteral ("------ 12:00:15  no decodes ------"));
    QStringList many;
    for (int i = 0; i < 10; ++i) remember (many, QString::asprintf ("1200%02d", i));
    QCOMPARE (many.size (), 6);
    QVERIFY (many.contains ("120009"));
    QVERIFY (!many.contains ("120000"));
    remember (many, "120009");
    QCOMPARE (many.count ("120009"), 1);
  }

  // voce 223
  void logCopies ()
  {
    QCOMPARE (copyDirName (QDate {2026, 12, 11}), QStringLiteral ("2026-12-11"));
    QStringList names;
    for (int d = 1; d <= 20; ++d) names << QDate {2026, 11, d}.toString ("yyyy-MM-dd");
    names << "appunti";
    auto const del = copiesToDelete (names, 14);
    QCOMPARE (del.size (), 6);
    QVERIFY (del.contains ("2026-11-01"));
    QVERIFY (del.contains ("2026-11-06"));
    QVERIFY (!del.contains ("2026-11-07"));
    QVERIFY (!del.contains ("appunti"));
  }

  void settingsKeys ()
  {
    for (auto const& k : {"LoTW/Password", "QRZ/passwd", "Cloudlog/ApiKey", "NBM/DmxToken", "Server/secret", "Pass"})
      QVERIFY2 (isSecretKey (k), k);
    for (auto const& k : {"NBM/PassbandHz", "Configuration/RxBandwidth", "NBM/Bypass", "MyCall"})
      QVERIFY2 (!isSecretKey (k), k);
    for (auto const& k : {"MainWindow/geometry", "MainWindow/state", "MultiSettings/Due/MyCall", "NBM/ImportDone/JTDX",
                          "NbmMultiSettingsShared/SubProfiles/List/1/Call", "NBM/SubProfiles/Active", "NBM/Held/Wavelog"})   // voce 650
      QVERIFY2 (isLocalStateKey (k), k);
    QVERIFY (!isLocalStateKey ("NBM/Jt65MaxDecodes"));
    for (auto const& k : {"Configuration/AdifLogFile", "Configuration/SaveDir", "Configuration/AzElDir", "Configuration/CATSerialPort",
                          "Configuration/PTTport", "Configuration/SoundInName", "Configuration/MyCall", "MyGrid",
                          "Configuration/CATTCIPort1"})
      QVERIFY2 (isMachineKey (k), k);
    for (auto const& k : {"NBM/Jt65MaxDecodes", "Configuration/RxBandwidth", "NBM/MsSLimit/JTMS", "Configuration/PTTMethod"})
      QVERIFY2 (!isMachineKey (k), k);
  }

  void copyDecisions ()
  {
    QCOMPARE (copyDecision (100, 5000, false, 0, 0), CopyDecision::Copy);
    QCOMPARE (copyDecision (100, 5000, true, 100, 5500), CopyDecision::Same);
    QCOMPARE (copyDecision (120, 9000, true, 100, 5000), CopyDecision::Copy);
    QCOMPARE (copyDecision (40, 9000, true, 100, 5000), CopyDecision::Shrunk);
  }

  // voce 224
  void powerWarn ()
  {
    PowerWarn w;
    QCOMPARE (w.feed (true, 600, 50000, 50000, 0, 50, true), PowerWarn::None);
    QCOMPARE (w.feed (true, 600, 50000, 50000, 2999, 50, true), PowerWarn::None);
    QCOMPARE (w.feed (true, 600, 50000, 50000, 3000, 50, true), PowerWarn::Alc);
    QCOMPARE (w.feed (true, 600, 50000, 50000, 9000, 50, true), PowerWarn::None);   // una volta per TX
    QCOMPARE (w.feed (false, 0, 0, 0, 9100, 50, true), PowerWarn::None);
    QCOMPARE (w.feed (true, 100, 20000, 50000, 10000, 50, true), PowerWarn::None);
    QCOMPARE (w.feed (true, 100, 20000, 50000, 13000, 50, true), PowerWarn::LowPower);
    PowerWarn off;
    QCOMPARE (off.feed (true, 900, 1000, 50000, 0, 0, false), PowerWarn::None);
    QCOMPARE (off.feed (true, 900, 1000, 50000, 5000, 0, false), PowerWarn::None);
    PowerWarn noRef;   // nessuna TX prima su questa banda: niente avviso di potenza
    noRef.feed (true, 0, 1000, 0, 0, 0, true);
    QCOMPARE (noRef.feed (true, 0, 1000, 0, 5000, 0, true), PowerWarn::None);
  }

  // voce 225
  void skip73Modes ()
  {
    for (auto const& m : {"FT8", "FT4", "FT2", "Q65"}) QVERIFY (skip73Mode (m));
    for (auto const& m : {"MSK144", "JT65", "FST4", "JT9"}) QVERIFY (!skip73Mode (m));
  }

  // voce MSHV 230: le ultime righe del registro si aggiungono una sola volta
  void crashFinalize ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QDir const d {dir.path ()};
    QFile log {d.absoluteFilePath ("NBMODES-verbose.log")};
    QVERIFY (log.open (QIODevice::WriteOnly));
    for (int i = 1; i <= 100; ++i) log.write (QByteArray {"riga "} + QByteArray::number (i) + "\r\n");
    log.close ();
    QFile rep {d.absoluteFilePath ("crash-20261211-101010.txt")};
    QVERIFY (rep.open (QIODevice::WriteOnly));
    rep.write ("NBMODES-IC8TEM prova - rapporto di crash\r\n");
    rep.close ();
    auto const done = nbm::crash::finalizePending (d.path (), log.fileName (), 48);
    QCOMPARE (done.size (), 1);
    QVERIFY (rep.open (QIODevice::ReadOnly));
    auto const text = QString::fromUtf8 (rep.readAll ());
    rep.close ();
    QVERIFY (text.contains (nbm::crash::verboseMarker ()));
    QVERIFY (text.contains ("riga 53\r\n"));
    QVERIFY (!text.contains ("riga 52\r\n"));
    QVERIFY (text.endsWith ("riga 100\r\n"));
    QCOMPARE (nbm::crash::finalizePending (d.path (), log.fileName (), 48).size (), 0);   // gia' completo
    QCOMPARE (nbm::crash::tailLines ("a\nb\r\nc\n\n", 2), (QStringList {"b", "c"}));
  }
};

QTEST_GUILESS_MAIN (TestNbmMshvSettings)
#include "test_nbm_mshv_settings.moc"
