// IC8TEM-Claude (6/12, V2 in REQUISITI: «versioni in ordine anche con rc o collaudo (rc1 < rc2 < finale,
// 1.0.3 < 1.0.4 < 1.0.10)»): prova dell'ordine delle versioni usato dagli aggiornamenti silenziosi.
#include <QtTest>
#include "widgets/NbmVersionCompare.hpp"

using nbm::version::compare;
using nbm::version::suffixOf;
using nbm::version::isDev;
using nbm::version::channelSuffix;
using nbm::version::channelAccepts;
using nbm::version::pickRelease;

namespace
{
  // IC8TEM-Claude (9/12, voce 29 provata senza release vere): risposta finta come quella dell'API GitHub
  // /repos/.../releases (stesse chiavi usate dal codice), con stabili, collaudo e -dev mescolate
  // voce 454 (16/12): nomi veri dei pacchetti, con l'architettura (come nelle release 1.9.0 e 1.10.0)
  QByteArray release (QString const& tag, bool draft, bool pre, bool withPackage = true)
  {
    QString const asset = withPackage
      ? QString {R"({"name":"NBMODES-IC8TEM-%1-windows-x64-update.nbmpkg","url":"https://api.github.com/repos/x/y/releases/assets/%1","digest":"sha256:%1"})"}.arg (tag)
      : QString {R"({"name":"NBMODES-IC8TEM-%1-windows-x64-setup.exe","url":"u","digest":"d"})"}.arg (tag);
    return QString {R"({"tag_name":"v%1","draft":%2,"prerelease":%3,"assets":[%4]})"}
      .arg (tag, draft ? "true" : "false", pre ? "true" : "false", asset).toUtf8 ();
  }

  QByteArray list (QByteArrayList const& rels) {return "[" + rels.join (',') + "]";}

  QByteArray const kList = "["
    + release ("1.5.1", false, false) + ","
    + release ("1.6.0-dev1", false, true) + ","
    + release ("1.6.0-dev3", true, false) + ","   // bozza: la -dev piu' nuova
    + release ("1.6.0-dev2", false, true) + ","
    + release ("1.6.0-rc1", true, false) + ","
    + release ("1.5.2", false, false) + ","
    + release ("1.7.0-dev", false, true, false)   // senza .nbmpkg: non si propone
    + "]";
}

class TestNbmVersionCompare : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void ordered_data ()
  {
    QTest::addColumn<QString> ("older");
    QTest::addColumn<QString> ("newer");
    QTest::newRow ("rc1<rc2") << "1.0.4-rc1" << "1.0.4-rc2";
    QTest::newRow ("rc2<finale") << "1.0.4-rc2" << "1.0.4";
    QTest::newRow ("rc9<rc10") << "1.0.4-rc9" << "1.0.4-rc10";
    QTest::newRow ("rc5d<rc5e") << "1.0.4-rc5d" << "1.0.4-rc5e";
    QTest::newRow ("rc5<rc5a") << "1.0.4-rc5" << "1.0.4-rc5a";
    QTest::newRow ("rc5z<rc5aa") << "1.0.4-rc5z" << "1.0.4-rc5aa";
    QTest::newRow ("1.0.3<1.0.4") << "1.0.3" << "1.0.4";
    QTest::newRow ("1.0.4<1.0.10") << "1.0.4" << "1.0.10";
    QTest::newRow ("1.3.9<1.3.10") << "1.3.9" << "1.3.10";
    QTest::newRow ("1.3.31<1.3.32") << "1.3.31" << "1.3.32";
    QTest::newRow ("1.2.3<1.3.0") << "1.2.3" << "1.3.0";
    QTest::newRow ("finale<rc-successiva") << "1.0.3" << "1.0.4-rc1";
    QTest::newRow ("1.3<1.3.1") << "1.3" << "1.3.1";
    QTest::newRow ("v-prefisso") << "v1.3.31" << "1.3.32";
    QTest::newRow ("rc-maiuscolo") << "1.0.4-RC1" << "1.0.4-rc2";
  }

  void ordered ()
  {
    QFETCH (QString, older);
    QFETCH (QString, newer);
    QVERIFY2 (compare (older, newer) < 0, qPrintable (older + " < " + newer));
    QVERIFY2 (compare (newer, older) > 0, qPrintable (newer + " > " + older));
    QCOMPARE (compare (older, older), 0);
  }

  void equal_versions ()
  {
    QCOMPARE (compare ("v1.3.32", "1.3.32"), 0);
    QCOMPARE (compare ("1.3.0", "1.3"), 0);
    // il suffisso non conta nell'ordine: lo filtra a parte suffixOf
    QCOMPARE (compare ("1.3.32-local", "1.3.32"), 0);
    QCOMPARE (compare ("1.0.4-rc1-h5", "1.0.4-rc1"), 0);
  }

  void suffixes ()
  {
    QCOMPARE (suffixOf ("1.0.4"), QString {});
    QCOMPARE (suffixOf ("1.0.4-rc1"), QString {});
    QCOMPARE (suffixOf ("1.0.4-rc1-h5"), QString {"-h5"});
    QCOMPARE (suffixOf ("1.3.32-local"), QString {"-local"});
    QCOMPARE (suffixOf ("v1.3.3-collaudo"), QString {"-collaudo"});
  }

  // voce 29 (V2, decisione IC8TEM 8/12: «canale sviluppo»): le build di sviluppo vedono solo le release -dev,
  // le altre build non le vedono mai; il suffisso (-local, -h5) resta separato come prima
  void dev_releases ()
  {
    QVERIFY (isDev ("1.5.1-dev"));
    QVERIFY (isDev ("v1.5.1-rc2-dev"));
    QVERIFY (isDev ("1.5.1-rc2-local-dev"));
    QVERIFY (isDev ("1.5.1-RC2-DEV"));
    QVERIFY (!isDev ("1.5.1"));
    QVERIFY (!isDev ("1.5.1-rc2"));
    QVERIFY (!isDev ("1.5.1-local"));
    QVERIFY (!isDev ("1.5.1-devel"));
    QCOMPARE (channelSuffix ("1.5.1-rc2-local-dev"), QString {"-local"});
    QCOMPARE (channelSuffix ("1.5.1-dev"), QString {});
    QCOMPARE (channelSuffix ("1.5.1-local"), QString {"-local"});
    // ordine con -dev: prima della stessa versione senza -dev, le -devN in ordine
    QVERIFY (compare ("1.5.1-rc1-dev", "1.5.1-rc2-dev") < 0);
    QVERIFY (compare ("1.5.1-rc2-dev", "1.5.1-dev") < 0);
    // 9/12: anche le -devN (prima non erano -dev e valevano quanto la finale)
    QVERIFY (isDev ("1.6.0-dev1"));
    QVERIFY (isDev ("v1.6.0-rc1-local-dev12"));
    QVERIFY (!isDev ("1.6.0-devel2"));
    QCOMPARE (channelSuffix ("1.6.0-dev1"), QString {});
    QCOMPARE (channelSuffix ("1.6.0-rc1-local-dev12"), QString {"-local"});
  }

  // 9/12 (voce 29 provata): ordine richiesto 1.5.1 < 1.6.0-dev1 < 1.6.0
  void dev_order_data ()
  {
    QTest::addColumn<QString> ("older");
    QTest::addColumn<QString> ("newer");
    QTest::newRow ("1.5.1<1.6.0-dev1") << "1.5.1" << "1.6.0-dev1";
    QTest::newRow ("1.6.0-dev1<1.6.0") << "1.6.0-dev1" << "1.6.0";
    QTest::newRow ("dev<dev1") << "1.6.0-dev" << "1.6.0-dev1";
    QTest::newRow ("dev1<dev2") << "1.6.0-dev1" << "1.6.0-dev2";
    QTest::newRow ("dev9<dev10") << "1.6.0-dev9" << "1.6.0-dev10";
    QTest::newRow ("rc1-dev<rc1") << "1.6.0-rc1-dev" << "1.6.0-rc1";
    QTest::newRow ("rc1<dev1 (dev della finale)") << "1.6.0-rc1" << "1.6.0-dev1";
    QTest::newRow ("1.6.0-dev3<1.6.1-dev1") << "1.6.0-dev3" << "1.6.1-dev1";
    QTest::newRow ("local-dev1<local-dev2") << "1.6.0-local-dev1" << "1.6.0-local-dev2";
  }

  void dev_order ()
  {
    QFETCH (QString, older);
    QFETCH (QString, newer);
    QVERIFY2 (compare (older, newer) < 0, qPrintable (older + " < " + newer));
    QVERIFY2 (compare (newer, older) > 0, qPrintable (newer + " > " + older));
  }

  // 9/12 (voce 29 provata): la scelta sull'elenco finto, per canale
  void pick_data ()
  {
    QTest::addColumn<QString> ("channel");
    QTest::addColumn<QString> ("current");
    QTest::addColumn<QString> ("expected");   // vuoto = nessuna proposta
    QTest::newRow ("stabile ignora le -dev") << "stabile" << "1.5.1" << "1.5.2";
    QTest::newRow ("collaudo ignora le -dev") << "collaudo" << "1.5.1" << "1.6.0-rc1";
    QTest::newRow ("sviluppo: la -dev piu' nuova") << "sviluppo" << "1.5.1-dev" << "1.6.0-dev3";
    QTest::newRow ("sviluppo da dev1") << "sviluppo" << "1.6.0-dev1" << "1.6.0-dev3";
    QTest::newRow ("sviluppo gia' all'ultima") << "sviluppo" << "1.6.0-dev3" << "";
    QTest::newRow ("stabile gia' all'ultima") << "stabile" << "1.5.2" << "";
    QTest::newRow ("collaudo gia' all'ultima") << "collaudo" << "1.6.0-rc1" << "";
    QTest::newRow ("stabile, suffisso diverso") << "stabile" << "1.5.0-local" << "";
  }

  void pick ()
  {
    QFETCH (QString, channel);
    QFETCH (QString, current);
    QFETCH (QString, expected);
    auto const p = pickRelease (kList, channel, current, "x64");
    QCOMPARE (p.version, expected);
    QCOMPARE (p.drafts, 2);
    if (!expected.isEmpty ())
      {
        QVERIFY (p.url.endsWith ("/" + expected));
        QCOMPARE (p.digest, "sha256:" + expected);
      }
  }

  void pick_edge_cases ()
  {
    // una versione gia' fallita si salta: si propone la precedente
    QCOMPARE (pickRelease (kList, "sviluppo", "1.5.1-dev", "x64", {"1.6.0-dev3"}).version, QString {"1.6.0-dev2"});
    // ordine dell'elenco qualsiasi
    QCOMPARE (pickRelease (list ({release ("1.6.0-dev2", false, true), release ("1.6.0-dev10", false, true),
                                  release ("1.6.0-dev9", false, true)}), "sviluppo", "1.6.0-dev1", "x64").version,
              QString {"1.6.0-dev10"});
    // risposta vuota o non valida: nessuna proposta
    QCOMPARE (pickRelease ("[]", "sviluppo", "1.6.0-dev1", "x64").version, QString {});
    QCOMPARE (pickRelease ("{\"message\":\"Not Found\"}", "stabile", "1.5.1", "x64").version, QString {});
    QCOMPARE (pickRelease ("non json", "stabile", "1.5.1", "x64").version, QString {});
  }

  // IC8TEM-Claude (16/12, voce 454): il pacchetto deve essere della stessa architettura della build.
  // Caso vero: le release 1.9.0 e 1.10.0 hanno solo NBMODES-IC8TEM-<v>-windows-x64-update.nbmpkg e
  // l'installatore windows-x86 (stessa versione) lo avrebbe preso.
  void package_arch_data ()
  {
    QTest::addColumn<QString> ("name");
    QTest::addColumn<QString> ("arch");
    QTest::addColumn<bool> ("accepted");
    QString const x64 = "NBMODES-IC8TEM-1.10.0-windows-x64-update.nbmpkg";
    QString const x86 = "NBMODES-IC8TEM-1.11.0-windows-x86-update.nbmpkg";
    QTest::newRow ("x64 su x64") << x64 << "x64" << true;
    QTest::newRow ("x64 su x86") << x64 << "x86" << false;
    QTest::newRow ("x86 su x86") << x86 << "x86" << true;
    QTest::newRow ("x86 su x64") << x86 << "x64" << false;
    QTest::newRow ("maiuscole") << "NBMODES-IC8TEM-1.11.0-Windows-X64-update.NBMPKG" << "x64" << true;
    QTest::newRow ("senza architettura") << "NBMODES-IC8TEM-1.11.0.nbmpkg" << "x64" << false;
    QTest::newRow ("x86_64 non e' x86") << "NBMODES-IC8TEM-1.11.0-windows-x86_64-update.nbmpkg" << "x86" << false;
    QTest::newRow ("impronta, non pacchetto") << x64 + ".sha256" << "x64" << false;
    QTest::newRow ("installatore, non pacchetto") << "NBMODES-IC8TEM-1.11.0-windows-x64-setup.exe" << "x64" << false;
    QTest::newRow ("architettura vuota (non Windows)") << x64 << "" << false;
  }

  void package_arch ()
  {
    QFETCH (QString, name);
    QFETCH (QString, arch);
    QFETCH (bool, accepted);
    QCOMPARE (nbm::version::packageMatchesArch (name, arch), accepted);
  }

  void pick_by_arch ()
  {
    // release come la 1.10.0: un solo pacchetto, a 64 bit, piu' installatori e impronte
    QByteArray const rel = R"([{"tag_name":"v1.10.0","draft":false,"prerelease":false,"assets":[
      {"name":"NBMODES-IC8TEM-1.10.0-windows-x64-setup.exe","url":"setup64","digest":"sha256:a"},
      {"name":"NBMODES-IC8TEM-1.10.0-windows-x64-update.nbmpkg","url":"pkg64","digest":"sha256:b"},
      {"name":"NBMODES-IC8TEM-1.10.0-windows-x64-update.nbmpkg.sha256","url":"sha64","digest":"sha256:c"},
      {"name":"NBMODES-IC8TEM-1.10.0-windows-x86-setup.exe","url":"setup86","digest":"sha256:d"}]}])";
    auto const p64 = pickRelease (rel, "stabile", "1.9.0", "x64");
    QCOMPARE (p64.version, QString {"1.10.0"});
    QCOMPARE (p64.url, QString {"pkg64"});
    QCOMPARE (p64.digest, QString {"sha256:b"});
    // la 32 bit non trova un pacchetto suo: nessuna proposta (prima prendeva quello a 64 bit)
    QCOMPARE (pickRelease (rel, "stabile", "1.9.0", "x86").version, QString {});
    QCOMPARE (pickRelease (rel, "stabile", "1.9.0", "").version, QString {});
    // con i due pacchetti ognuna prende il suo, in qualsiasi ordine
    QByteArray const both = R"([{"tag_name":"v1.11.0","draft":false,"prerelease":false,"assets":[
      {"name":"NBMODES-IC8TEM-1.11.0-windows-x86-update.nbmpkg","url":"pkg86","digest":"sha256:e"},
      {"name":"NBMODES-IC8TEM-1.11.0-windows-x64-update.nbmpkg","url":"pkg64","digest":"sha256:f"}]}])";
    QCOMPARE (pickRelease (both, "stabile", "1.10.0", "x86").url, QString {"pkg86"});
    QCOMPARE (pickRelease (both, "stabile", "1.10.0", "x64").url, QString {"pkg64"});
    QCOMPARE (pickRelease (both, "stabile", "1.10.0", "x64").digest, QString {"sha256:f"});
  }

  void channels_data ()
  {
    QTest::addColumn<QString> ("channel");
    QTest::addColumn<QString> ("current");
    QTest::addColumn<QString> ("tag");
    QTest::addColumn<bool> ("draft");
    QTest::addColumn<bool> ("pre");
    QTest::addColumn<bool> ("accepted");
    // stabile: solo pubbliche, mai -dev
    QTest::newRow ("stabile pubblica") << "stabile" << "1.5.0" << "1.5.1" << false << false << true;
    QTest::newRow ("stabile bozza") << "stabile" << "1.5.0" << "1.5.1-rc1" << true << false << false;
    QTest::newRow ("stabile pre") << "stabile" << "1.5.0" << "1.5.1-rc1" << false << true << false;
    QTest::newRow ("stabile dev") << "stabile" << "1.5.0" << "1.5.2-dev" << false << false << false;
    // collaudo: anche bozze e pre-release, mai -dev
    QTest::newRow ("collaudo bozza") << "collaudo" << "1.5.0" << "1.5.1-rc1" << true << false << true;
    QTest::newRow ("collaudo pubblica") << "collaudo" << "1.5.0" << "1.5.1" << false << false << true;
    QTest::newRow ("collaudo dev") << "collaudo" << "1.5.0" << "1.5.1-rc1-dev" << true << false << false;
    QTest::newRow ("collaudo local") << "collaudo" << "1.5.0-local" << "1.5.1-local" << true << false << true;
    QTest::newRow ("collaudo local dev") << "collaudo" << "1.5.0-local" << "1.5.1-local-dev" << true << false << false;
    QTest::newRow ("collaudo suffisso diverso") << "collaudo" << "1.5.0-local" << "1.5.1" << false << false << false;
    // sviluppo: solo -dev, bozze comprese, mai le altre
    QTest::newRow ("sviluppo dev") << "sviluppo" << "1.5.0" << "1.5.1-rc1-dev" << true << false << true;
    QTest::newRow ("sviluppo dev pubblica") << "sviluppo" << "1.5.0" << "1.5.1-dev" << false << false << true;
    QTest::newRow ("sviluppo pubblica") << "sviluppo" << "1.5.0" << "1.5.1" << false << false << false;
    QTest::newRow ("sviluppo collaudo") << "sviluppo" << "1.5.0" << "1.5.1-rc1" << true << false << false;
    QTest::newRow ("sviluppo local dev") << "sviluppo" << "1.5.0-local" << "1.5.1-rc1-local-dev" << true << false << true;
    QTest::newRow ("sviluppo local, dev senza local") << "sviluppo" << "1.5.0-local" << "1.5.1-dev" << false << false << false;
    QTest::newRow ("sviluppo da una dev") << "sviluppo" << "1.5.1-rc1-dev" << "1.5.1-rc2-dev" << true << false << true;
  }

  void channels ()
  {
    QFETCH (QString, channel);
    QFETCH (QString, current);
    QFETCH (QString, tag);
    QFETCH (bool, draft);
    QFETCH (bool, pre);
    QFETCH (bool, accepted);
    QCOMPARE (channelAccepts (channel, current, tag, draft, pre), accepted);
  }
};

QTEST_GUILESS_MAIN (TestNbmVersionCompare)
#include "test_nbm_version_compare.moc"
