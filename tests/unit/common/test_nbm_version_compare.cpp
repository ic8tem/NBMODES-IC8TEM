// IC8TEM-Claude (6/12, V2 in REQUISITI: «versioni in ordine anche con rc o collaudo (rc1 < rc2 < finale,
// 1.0.3 < 1.0.4 < 1.0.10)»): prova dell'ordine delle versioni usato dagli aggiornamenti silenziosi.
#include <QtTest>
#include <QCryptographicHash>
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
      ? QString {R"({"name":"NBMODES-IC8TEM-%1-windows-x64-update.nbmpkg2","url":"https://api.github.com/repos/x/y/releases/assets/%1","digest":"sha256:%1"})"}.arg (tag)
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
  // Caso vero: le release 1.9.0 e 1.10.0 hanno solo NBMODES-IC8TEM-<v>-windows-x64-update.nbmpkg (dalla voce 454
  // i pacchetti nuovi finiscono con .nbmpkg2) e
  // l'installatore windows-x86 (stessa versione) lo avrebbe preso.
  void package_arch_data ()
  {
    QTest::addColumn<QString> ("name");
    QTest::addColumn<QString> ("arch");
    QTest::addColumn<bool> ("accepted");
    QString const x64 = "NBMODES-IC8TEM-1.10.0-windows-x64-update.nbmpkg2";
    QString const x86 = "NBMODES-IC8TEM-1.11.0-windows-x86-update.nbmpkg2";
    QTest::newRow ("x64 su x64") << x64 << "x64" << true;
    QTest::newRow ("x64 su x86") << x64 << "x86" << false;
    QTest::newRow ("x86 su x86") << x86 << "x86" << true;
    QTest::newRow ("x86 su x64") << x86 << "x64" << false;
    QTest::newRow ("maiuscole") << "NBMODES-IC8TEM-1.11.0-Windows-X64-update.NBMPKG2" << "x64" << true;
    QTest::newRow ("senza architettura") << "NBMODES-IC8TEM-1.11.0.nbmpkg2" << "x64" << false;
    QTest::newRow ("x86_64 non e' x86") << "NBMODES-IC8TEM-1.11.0-windows-x86_64-update.nbmpkg2" << "x86" << false;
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

  // IC8TEM-Claude (17/12, voce 470, IC8TEM: «si procedi» sulla prova automatica della 32 bit): l'architettura che
  // l'aggiornatore cerca nel nome del pacchetto deve corrispondere a quella vera dell'eseguibile. Nella run
  // nbmodes-win32.yml questa prova gira compilata a 32 bit, sotto Wine: e' il caso della voce 454, quando la 32 bit
  // prendeva il pacchetto a 64 bit.
  void build_arch_matches_pointer_size ()
  {
#if defined (_WIN32)
    QCOMPARE (nbm::version::buildArch (), QString {sizeof (void*) == 8 ? "x64" : "x86"});
#else
    QVERIFY (nbm::version::buildArch ().isEmpty ());
#endif
  }

  void pick_by_arch ()
  {
    // release come la 1.10.0: un solo pacchetto, a 64 bit, piu' installatori e impronte
    QByteArray const rel = R"([{"tag_name":"v1.10.0","draft":false,"prerelease":false,"assets":[
      {"name":"NBMODES-IC8TEM-1.10.0-windows-x64-setup.exe","url":"setup64","digest":"sha256:a"},
      {"name":"NBMODES-IC8TEM-1.10.0-windows-x64-update.nbmpkg2","url":"pkg64","digest":"sha256:b"},
      {"name":"NBMODES-IC8TEM-1.10.0-windows-x64-update.nbmpkg2.sha256","url":"sha64","digest":"sha256:c"},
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
      {"name":"NBMODES-IC8TEM-1.11.0-windows-x86-update.nbmpkg2","url":"pkg86","digest":"sha256:e"},
      {"name":"NBMODES-IC8TEM-1.11.0-windows-x64-update.nbmpkg2","url":"pkg64","digest":"sha256:f"}]}])";
    QCOMPARE (pickRelease (both, "stabile", "1.10.0", "x86").url, QString {"pkg86"});
    QCOMPARE (pickRelease (both, "stabile", "1.10.0", "x64").url, QString {"pkg64"});
    QCOMPARE (pickRelease (both, "stabile", "1.10.0", "x64").digest, QString {"sha256:f"});
  }

  // voce 454 (IC8TEM: «Nome nuovo del pacchetto»): i .nbmpkg vecchi (1.9.0, 1.10.0) non si prendono mai
  void old_package_name ()
  {
    QVERIFY (!nbm::version::packageMatchesArch ("NBMODES-IC8TEM-1.10.0-windows-x64-update.nbmpkg", "x64"));
    QVERIFY (!nbm::version::packageMatchesArch ("NBMODES-IC8TEM-1.10.0-windows-x86-update.nbmpkg", "x86"));
    QByteArray const old = R"([{"tag_name":"v1.10.0","draft":false,"prerelease":false,"assets":[
      {"name":"NBMODES-IC8TEM-1.10.0-windows-x64-update.nbmpkg","url":"vecchio","digest":"sha256:b"}]}])";
    QCOMPARE (pickRelease (old, "stabile", "1.9.0", "x64").version, QString {});
  }

  // voce 454 (IC8TEM: «canale solo stabile»): prerelease e bozze mai, anche con il vecchio canale salvato
  void stable_channel_only ()
  {
    QCOMPARE (nbm::version::effectiveChannel (false), QString {"stabile"});
    QCOMPARE (nbm::version::effectiveChannel (true), QString {"sviluppo"});
    QByteArray const rels = R"([
      {"tag_name":"v1.11.0-rc1","draft":false,"prerelease":true,"assets":[
        {"name":"NBMODES-IC8TEM-1.11.0-rc1-windows-x64-update.nbmpkg2","url":"pre","digest":"sha256:p"}]},
      {"tag_name":"v1.12.0","draft":true,"prerelease":false,"assets":[
        {"name":"NBMODES-IC8TEM-1.12.0-windows-x64-update.nbmpkg2","url":"bozza","digest":"sha256:d"}]},
      {"tag_name":"v1.10.1","draft":false,"prerelease":false,"assets":[
        {"name":"NBMODES-IC8TEM-1.10.1-windows-x64-update.nbmpkg2","url":"ufficiale","digest":"sha256:u"}]}])";
    auto const p = pickRelease (rels, nbm::version::effectiveChannel (false), "1.10.0", "x64");
    QCOMPARE (p.version, QString {"1.10.1"});
    QCOMPARE (p.url, QString {"ufficiale"});
  }

  // voce 454: campo digest di GitHub contro lo SHA-256 calcolato
  void digest_matches ()
  {
    QByteArray const sha = QCryptographicHash::hash ("NBMPKG1\n", QCryptographicHash::Sha256).toHex ();
    QVERIFY (nbm::version::digestMatches ("sha256:" + QString::fromLatin1 (sha), sha));
    QVERIFY (nbm::version::digestMatches ("SHA256:" + QString::fromLatin1 (sha).toUpper (), sha));
    QVERIFY (!nbm::version::digestMatches ("sha256:" + QString::fromLatin1 (sha).left (63) + "0", sha));
    QVERIFY (!nbm::version::digestMatches ("sha256:" + QString::fromLatin1 (sha).left (40), sha.left (40)));   // corto
    QVERIFY (!nbm::version::digestMatches ("", sha));
    QVERIFY (!nbm::version::digestMatches ("sha256:", QByteArray {}));
    QVERIFY (!nbm::version::digestMatches ("sha512:" + QString::fromLatin1 (sha), sha));
    QVERIFY (!nbm::version::digestMatches (QString::fromLatin1 (sha), sha));   // senza «sha256:»
  }

  // voce 454 (IC8TEM: «Con conferma», «mai durante la TX», «se rifiuta, lo richiede al prossimo avvio»)
  void ask_operator ()
  {
    using nbm::version::AskState;
    using nbm::version::shouldAsk;
    AskState s;
    QVERIFY (!shouldAsk (s));             // niente di pronto
    s.staged = true;
    QVERIFY (shouldAsk (s));
    AskState t = s; t.transmitting = true;
    QVERIFY (!shouldAsk (t));             // mai durante la TX
    t = s; t.modalOpen = true;
    QVERIFY (!shouldAsk (t));             // non sopra un'altra finestra di dialogo
    t = s; t.askOpen = true;
    QVERIFY (!shouldAsk (t));             // una domanda alla volta
    t = s; t.refused = true;
    QVERIFY (!shouldAsk (t));             // rifiutata: fino al prossimo avvio
    t = s; t.confirmed = true;
    QVERIFY (!shouldAsk (t));             // gia' confermata
    t = s; t.updatesOn = false;
    QVERIFY (!shouldAsk (t));             // aggiornamenti spenti: dopo il si' non installerebbe mai
  }

  // voce 454: la versione del tag finisce in percorsi e nello script
  void safe_name ()
  {
    using nbm::version::safeName;
    QCOMPARE (safeName ("1.11.0"), QString {"1.11.0"});
    QCOMPARE (safeName ("1.11.0-rc1-dev2"), QString {"1.11.0-rc1-dev2"});
    QCOMPARE (safeName ("1.11/../../x"), QString {"1.11_____x"});
    QVERIFY (!safeName ("..").contains (".."));
    QVERIFY (!safeName ("...").contains (".."));
    QCOMPARE (safeName ("9.9&calc%PATH%"), QString {"9.9_calc_PATH_"});
    QCOMPARE (safeName (""), QString {"_"});
    QCOMPARE (nbm::version::rejectedKey ("1.11.0", "sha256:ab"), QString {"1.11.0 sha256:ab"});
  }

  // voce 454: un allegato senza digest si propone, ma il controllo dello SHA-256 lo scarta sempre
  void pick_without_digest ()
  {
    QByteArray const rel = R"([{"tag_name":"v1.11.0","draft":false,"prerelease":false,"assets":[
      {"name":"NBMODES-IC8TEM-1.11.0-windows-x64-update.nbmpkg2","url":"pkg64"}]}])";
    auto const p = pickRelease (rel, "stabile", "1.10.0", "x64");
    QCOMPARE (p.version, QString {"1.11.0"});
    QVERIFY (p.digest.isEmpty ());
    QVERIFY (!nbm::version::digestMatches (p.digest, QCryptographicHash::hash ("x", QCryptographicHash::Sha256).toHex ()));
  }

  // voce 454 seguito (verifica 451 punto 1): il segno della cartella pronta vale solo se digest, file e byte tornano
  void ready_marker ()
  {
    using nbm::version::readyMarker;
    using nbm::version::readyMatches;
    QString const d {"sha256:" + QString {64, QChar {'a'}}};
    auto const m = readyMarker (d, 312, 271000000);
    QVERIFY (readyMatches (m, d, 312, 271000000));
    QVERIFY (!readyMatches (m, d, 311, 271000000));                       // un file sparito (pulizia di %TEMP%)
    QVERIFY (!readyMatches (m, d, 312, 270999999));                       // un file accorciato
    QVERIFY (!readyMatches (m, "sha256:" + QString {64, QChar {'b'}}, 312, 271000000));   // release ricaricata
    QVERIFY (!readyMatches (m, {}, 312, 271000000));                      // senza digest mai
    QVERIFY (!readyMatches ({}, d, 312, 271000000));                      // segno mancante
    QVERIFY (!readyMatches (readyMarker (d, 0, 0), d, 0, 0));             // cartella vuota
    QVERIFY (!readyMatches (m + "x", d, 312, 271000000));                 // segno toccato
  }

  // voce 454 seguito (verifica 451 punto 1): in %TEMP% resta solo la versione scelta
  void staging_cleanup ()
  {
    using nbm::version::keepInStaging;
    QVERIFY (keepInStaging ("update.lock", "1.11.0"));
    QVERIFY (keepInStaging ("apply.log", "1.11.0"));
    QVERIFY (keepInStaging ("UPDATE.LOCK", {}));
    QVERIFY (keepInStaging ("1.11.0", "1.11.0"));
    QVERIFY (keepInStaging ("1.11.0.ready", "1.11.0"));
    QVERIFY (keepInStaging ("1.11.0.nbmpkg2", "1.11.0"));
    QVERIFY (keepInStaging ("1.11.0.nbmpkg2.part", "1.11.0"));    // scaricamento interrotto: si riprende (Range)
    QVERIFY (!keepInStaging ("1.10.1.nbmpkg2.part", "1.11.0"));
    QVERIFY (!keepInStaging ("1.11.0-4321", "1.11.0"));           // cartelle per PID della prima 454
    QVERIFY (!keepInStaging ("1.10.1", "1.11.0"));                // versione superata
    QVERIFY (!keepInStaging ("1.10.1.nbmpkg2", "1.11.0"));
    QVERIFY (!keepInStaging ("1.11.0", {}));                      // niente da preparare: niente da tenere
    QVERIFY (!keepInStaging ("apply.cmd", "1.11.0"));
    QVERIFY (!keepInStaging ("1.11.0.nbmpkg", "1.11.0"));
    // elenco senza niente di nuovo: si tengono solo le versioni piu' recenti di quella installata
    QVERIFY (keepInStaging ("1.11.0", {}, "1.10.0"));
    QVERIFY (keepInStaging ("1.11.0.ready", {}, "1.10.0"));
    QVERIFY (!keepInStaging ("1.11.0", {}, "1.11.0"));             // gia' installata
    QVERIFY (!keepInStaging ("1.10.1", {}, "1.11.0"));
    QVERIFY (!keepInStaging ("1.11.0-4321", {}, "1.10.0"));        // cartelle per PID: sempre via
    QVERIFY (!keepInStaging ("apply.cmd", {}, "1.10.0"));
    QVERIFY (!keepInStaging ("cartella", {}, "1.10.0"));
    QVERIFY (keepInStaging ("apply.log", {}, "1.10.0"));
    using nbm::version::stagingVersionOf;
    QCOMPARE (stagingVersionOf ("1.11.0.nbmpkg2.part"), QString {"1.11.0"});
    QCOMPARE (stagingVersionOf ("1.11.0-rc1-dev2.ready"), QString {"1.11.0-rc1-dev2"});
    QCOMPARE (stagingVersionOf ("1.11.0-4321"), QString {"1.11.0"});
    QVERIFY (stagingVersionOf ("apply.cmd").isEmpty ());
    QVERIFY (stagingVersionOf ("update.lock").isEmpty ());
  }

  // voce 454 seguito: la dimensione dell'allegato serve a capire se e' arrivato un altro file (pagina di un filtro web)
  void pick_size ()
  {
    QByteArray const rel = R"([{"tag_name":"v1.11.0","draft":false,"prerelease":false,"assets":[
      {"name":"NBMODES-IC8TEM-1.11.0-windows-x64-update.nbmpkg2","url":"pkg64","size":104857600,"digest":"sha256:00"}]}])";
    QCOMPARE (pickRelease (rel, "stabile", "1.10.0", "x64").size, qint64 {104857600});
  }

  // voce 454: argomenti del riavvio dentro virgolette per cmd e per il programma
  void quote_arg ()
  {
    using nbm::version::quoteArg;
    QCOMPARE (quoteArg ("--rig-name=IC-7300"), QString {"\"--rig-name=IC-7300\""});
    QCOMPARE (quoteArg ("a\"b"), QString {"\"ab\""});
    QCOMPARE (quoteArg ("C:\\log\\"), QString {"\"C:\\log\\\\\""});
    QCOMPARE (quoteArg ("C:\\x\\\\"), QString {"\"C:\\x\\\\\\\\\""});
    QCOMPARE (quoteArg ("50%"), QString {"\"50%\""});
    QCOMPARE (quoteArg (""), QString {"\"\""});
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

  // IC8TEM-Claude (22/12, voce 563, IK0NHT; IC8TEM: «Avvio e ogni 24 ore»)
  void check_due ()
  {
    using nbm::version::checkDue;
    // il caso di IK0NHT: ultimo controllo la mattina del 20/12, la 1.12.0 esce alle 11:21 UTC, NBMODES riaperto la sera
    QDateTime const morning {QDate {2026, 12, 20}, QTime {8, 0}, Qt::UTC};
    QDateTime const evening {QDate {2026, 12, 20}, QTime {18, 0}, Qt::UTC};
    QVERIFY (checkDue (true, morning, evening));                           // con la regola del 17/12 taceva
    QVERIFY (checkDue (true, evening.addSecs (-60), evening));             // all'avvio sempre
    // programma acceso (giro ogni ora): solo dopo 24 ore dall'ultimo riuscito
    QVERIFY (!checkDue (false, morning, evening));
    QVERIFY (!checkDue (false, evening.addSecs (-23 * 3600), evening));    // 23° giro: non ancora
    QVERIFY (checkDue (false, evening.addSecs (-24 * 3600 + 95), evening)); // 24° giro: data scritta 95 s dopo l'avvio
    QVERIFY (checkDue (false, evening.addSecs (-24 * 3600 + 2), evening)); // e nei giorni dopo, 2 s dopo il giro
    QVERIFY (checkDue (false, evening.addSecs (-24 * 3600), evening));
    QVERIFY (checkDue (false, evening.addDays (-30), evening));
    QVERIFY (checkDue (false, {}, evening));                               // mai riuscito, o errore (data tolta)
    QVERIFY (checkDue (false, evening.addSecs (3600), evening));           // nel futuro: orologio spostato indietro
    // stesso istante in un altro fuso (ora legale, PC in UTC+1): conta l'istante, non l'ora scritta
    QVERIFY (!checkDue (false, evening.addSecs (-3600).toOffsetFromUtc (3600), evening));
  }

  // voce 563: la release 1.12.0 vera (api.github.com, 22/12; solo i campi che si leggono) vista dalla 1.11.0
  void real_release_1120 ()
  {
    using nbm::version::pickRelease;
    auto const asset = [] (char const * name, char const * id, char const * sha, char const * size) {
      return QByteArray {"{\"name\":\"NBMODES-IC8TEM-1.12.0-"} + name + "\",\"url\":\"https://api.github.com/repos/ic8tem/NBMODES-IC8TEM/releases/assets/"
        + id + "\",\"digest\":\"sha256:" + sha + "\",\"size\":" + size + "}";
    };
    QByteArray const list = "[{\"tag_name\":\"v1.12.0\",\"draft\":false,\"prerelease\":false,\"assets\":["
      + asset ("macos-arm64.dmg", "1", "8eb7e1e80909", "86154464") + ','
      + asset ("windows-x64-setup.exe", "2", "ea10c33d0d9b", "129021530") + ','
      + asset ("windows-x64-update.nbmpkg", "3", "9805cfe739cd", "180245502") + ','
      + asset ("windows-x64-update.nbmpkg2", "910324071", "9805cfe739cd", "180245502") + ','
      + asset ("windows-x86-update.nbmpkg2", "910324599", "69059d9b6f85", "126837119")
      + "]},{\"tag_name\":\"v1.11.0\",\"draft\":false,\"prerelease\":false,\"assets\":[]}]";
    auto const x64 = pickRelease (list, "stabile", "1.11.0", "x64");
    QCOMPARE (x64.version, QStringLiteral ("1.12.0"));
    QVERIFY (x64.url.endsWith ("/910324071"));
    QCOMPARE (x64.size, Q_INT64_C (180245502));
    auto const x86 = pickRelease (list, "stabile", "1.11.0", "x86");
    QCOMPARE (x86.version, QStringLiteral ("1.12.0"));
    QVERIFY (x86.url.endsWith ("/910324599"));
    QVERIFY (pickRelease (list, "stabile", "1.12.0", "x64").version.isEmpty ());
  }

  void last_check_text ()
  {
    using namespace nbm::version;
    QDateTime const t {QDate {2026, 12, 17}, QTime {21, 30, 15}, Qt::UTC};
    QCOMPARE (lastCheckText (t), QStringLiteral ("2026-12-17T21:30:15Z"));
    QCOMPARE (lastCheckText (t.toOffsetFromUtc (3600)), QStringLiteral ("2026-12-17T21:30:15Z"));   // sempre UTC
    QCOMPARE (lastCheckFromText (lastCheckText (t)), t);
    QCOMPARE (lastCheckFromText (QStringLiteral ("2026-12-17T21:30:15")), t);   // senza «Z»: UTC
    QCOMPARE (lastCheckFromText (QStringLiteral ("2026-12-17T22:30:15+01:00")), t);
    QVERIFY (!lastCheckFromText ({}).isValid ());
    QVERIFY (!lastCheckFromText (QStringLiteral ("ieri")).isValid ());
    QVERIFY (checkDue (false, lastCheckFromText (QStringLiteral ("ieri")), t));   // data rovinata: si controlla
  }
};

QTEST_GUILESS_MAIN (TestNbmVersionCompare)
#include "test_nbm_version_compare.moc"
