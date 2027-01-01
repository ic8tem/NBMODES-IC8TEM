// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (1/1/2027, voce 942): password di eQSL nel portachiavi. Portachiavi finto in memoria per le regole; quello vero solo
// con voci di prova («...eqsl-test»), cancellate alla fine. Invio a mano con un server finto su 127.0.0.1. Password inventate.
#include <QtTest>
#include <QNetworkAccessManager>
#include <QTemporaryDir>

#include "NbmFakeHttp.hpp"
#include "widgets/NbmEqslSecret.hpp"
#include "widgets/NbmFullProfiles.hpp"
#include "widgets/NbmIniBackup.hpp"
#include "widgets/NbmKeychain.hpp"
#include "widgets/NbmLogBatchUpload.hpp"
#include "widgets/NbmLogUpload.hpp"
#include "widgets/NbmMshvSettings.hpp"

using namespace nbm;
using namespace nbm::eqslsecret;

namespace
{
  QString const kApp {"NBMODES-IC8TEM"};
  QString const kTestService {"NBMODES-IC8TEM/eqsl-test"};
  QByteArray slurp (QString const& path) {QFile f {path}; return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {};}
  void spit (QString const& path, QByteArray const& text) {QFile f {path}; QVERIFY (f.open (QIODevice::WriteOnly)); f.write (text);}
}

class TestNbmEqslSecret : public QObject
{
  Q_OBJECT
  QHash<QString, QString> box_;
  bool works_ {true}, lies_ {false};
  int loads_ {0};
  QString plain (QString const& account) {return get (account, [this] (QString const& a) {return box_.value (a);});}
  Load load () {return [this] (QString const& a) {++loads_; return works_ ? box_.value (a) : QString {};};}
  Store store ()
  {
    return [this] (QString const& a, QString const& v) {
        if (!works_) return false;
        if (v.isEmpty ()) box_.remove (a); else box_.insert (a, lies_ ? v.left (6) : v);
        return true;
      };
  }

private Q_SLOTS:
  void initTestCase ()
  {
    QStandardPaths::setTestModeEnabled (true);
    qputenv ("NBM_TEST_UPLOAD_NOW", "1");
  }
  void init () {box_.clear (); works_ = true; lies_ = false; loads_ = 0;}
  void cleanupTestCase () {for (char const * a : {"user", "password", "prova"}) keychain::remove (kTestService, a);}

  // tre profili, uno col nome strano, due con la stessa password; copie di sicurezza con password uguali e vecchie
  void movesEveryProfile ()
  {
    QTemporaryDir dir;
    auto const ini = dir.filePath ("NBMODES [1].ini");
    QString const odd {QString::fromUtf8 ("Κ&&à 2")};
    {
      QSettings s {ini, QSettings::IniFormat};
      s.setValue ("MultiSettings/CurrentName", "Casa");
      s.setValue ("Configuration/MyCall", "N0ME");
      s.setValue ("Configuration/EQSLPasswd", "fin;ta \"1\"");
      s.setValue ("MultiSettings/" + odd + "/Configuration/EQSLPasswd", QString::fromUtf8 ("altrà"));
      s.setValue ("MultiSettings/Club/Configuration/EQSLPasswd", "fin;ta \"1\"");
      s.setValue ("MultiSettings/Vuoto/Configuration/EQSLPasswd", "");
    }
    auto const before = slurp (ini);
    QVERIFY (before.contains ("EQSLPasswd"));
    spit (ini + ".lastgood", before);
    spit (ini + ".giorno-20261230", QByteArray {before}.replace ("\r\n", "\n"));
    spit (ini + ".giorno-20261229", "[Configuration]\nEQSLPasswd=vecchia\nMyCall=N0ME\n");
    spit (dir.filePath ("altro.ini.lastgood"), before);      // di un altro .ini: non si tocca

    QSettings s {ini, QSettings::IniFormat};
    auto const r = migrate (s, kApp, load (), store ());
    QCOMPARE (r.moved, 3);
    QCOMPARE (r.kept, 0);
    QCOMPARE (r.copies, 2);
    QVERIFY (!slurp (ini).contains ("EQSLPasswd"));
    auto const mine = s.value (kAccount).toString ();
    QVERIFY (ours (mine, kApp));
    QCOMPARE (plain (mine), QString {"fin;ta \"1\""});
    QCOMPARE (s.value ("MultiSettings/Club/" + QString {kAccount}).toString (), mine);
    QCOMPARE (plain (s.value ("MultiSettings/" + odd + "/" + kAccount).toString ()), QString::fromUtf8 ("altrà"));
    QCOMPARE (box_.size (), 2);
    // le copie restano sane e rimesse al loro posto ritrovano la password
    for (char const * tail : {".lastgood", ".giorno-20261230"})
      {
        auto const text = slurp (ini + tail);
        QVERIFY (!text.contains ("fin;ta"));
        QCOMPARE (inibackup::checkBytes (text), inibackup::Health::Good);
        spit (dir.filePath ("rimessa.ini"), text);
        QSettings back {dir.filePath ("rimessa.ini"), QSettings::IniFormat};
        back.sync ();
        QCOMPARE (back.value (kAccount).toString (), mine);
        QCOMPARE (back.value ("MultiSettings/" + odd + "/" + kAccount), s.value ("MultiSettings/" + odd + "/" + kAccount));
        QCOMPARE (back.value ("Configuration/MyCall").toString (), QString {"N0ME"});
      }
    QVERIFY (slurp (ini + ".giorno-20261229").contains ("EQSLPasswd=vecchia"));
    QCOMPARE (slurp (dir.filePath ("altro.ini.lastgood")), before);

    loads_ = 0;
    auto const again = migrate (s, kApp, load (), store ());
    QCOMPARE (again.moved + again.kept + again.copies + loads_, 0);   // le volte dopo il portachiavi non si tocca
  }

  void brokenKeychainLosesNothing_data ()
  {
    QTest::addColumn<bool> ("works");
    QTest::newRow ("non va") << false;
    QTest::newRow ("rilegge altro") << true;
  }
  void brokenKeychainLosesNothing ()
  {
    QFETCH (bool, works);
    works_ = works;
    lies_ = true;
    QTemporaryDir dir;
    auto const ini = dir.filePath ("a.ini");
    spit (ini, "[Configuration]\nEQSLPasswd=finta\n[MultiSettings]\nClub\\Configuration\\EQSLPasswd=altra\n");
    spit (ini + ".lastgood", slurp (ini));
    auto const copy = slurp (ini + ".lastgood");
    QSettings s {ini, QSettings::IniFormat};
    auto const r = migrate (s, kApp, load (), store ());
    QCOMPARE (r.moved, 0);
    QCOMPARE (r.kept, 2);
    QCOMPARE (s.value (kOld).toString (), QString {"finta"});
    QCOMPARE (slurp (ini + ".lastgood"), copy);
    Secret p;                                        // e l'invio la usa da li'
    s.beginGroup ("Configuration");
    p.read (s);
    QCOMPARE (p.value (load ()), QString {"finta"});
    p.set ("nuova");
    QVERIFY (!p.write (s, kApp, load (), store ()));
    QCOMPARE (s.value ("EQSLPasswd").toString (), QString {"nuova"});
    s.endGroup ();
    works_ = true;                                   // al prossimo avvio funziona
    lies_ = false;
    QCOMPARE (migrate (s, kApp, load (), store ()).moved, 0);        // non lo stesso giorno: l'avvio aspetterebbe di nuovo
    QVERIFY (box_.isEmpty ());                                       // e la prova non riuscita non resta in giro
    QCOMPARE (migrate (s, kApp, load (), store (), QDate::currentDate ().addDays (1)).moved, 2);
    QVERIFY (!s.contains (kTried));
    QCOMPARE (plain (s.value (kAccount).toString ()), QString {"nuova"});
  }

  void settingsBox ()
  {
    QTemporaryDir dir;
    QSettings s {dir.filePath ("a.ini"), QSettings::IniFormat};
    auto const write = [&] (Secret& p) {s.beginGroup ("Configuration"); bool const ok = p.write (s, kApp, load (), store ()); s.endGroup (); return ok;};
    auto const read = [&] (Secret& p) {s.beginGroup ("Configuration"); p.read (s); s.endGroup ();};
    Secret p;
    read (p);
    QCOMPARE (p.value (load ()), QString {});
    QCOMPARE (loads_, 0);                            // mai messa: il portachiavi non si apre
    p.set ("finta");
    QVERIFY (write (p));
    auto const account = s.value (kAccount).toString ();
    QCOMPARE (plain (account), QString {"finta"});
    QVERIFY (!s.contains (kOld));

    Secret q;                                        // avvio dopo, portachiavi bloccato: la casella vuota non cancella
    read (q);
    works_ = false;
    QCOMPARE (q.value (load ()), QString {});
    q.set ({});
    QVERIFY (write (q));
    works_ = true;
    QCOMPARE (q.value (load ()), QString {});        // un invio non riprova subito
    QCOMPARE (q.value (load (), true), QString {"finta"});
    loads_ = 0;
    QCOMPARE (q.value (load ()), QString {"finta"});
    QCOMPARE (loads_, 0);

    s.setValue ("MultiSettings/Copia/" + QString {kAccount}, account);   // profilo copiato: la password nuova non tocca il suo
    q.set ("nuova");
    QVERIFY (write (q));
    QVERIFY (s.value (kAccount).toString () != account);
    QCOMPARE (plain (account), QString {"finta"});
    q.set ({});                                      // svuotata dall'operatore: via anche dal portachiavi
    write (q);
    QVERIFY (!s.contains (kAccount) && !s.contains (kOld));
    QCOMPARE (box_.size (), 1);
  }

  // profilo preso dall'istanza principale: la sua password non dipende piu' dall'altra
  void borrowedProfileGetsItsOwn ()
  {
    QTemporaryDir dir;
    QSettings s {dir.filePath ("b.ini"), QSettings::IniFormat};
    box_.insert ("eqsl/NBMODES-IC8TEM/uno", "finta");
    s.setValue (kAccount, "eqsl/NBMODES-IC8TEM/uno");
    migrate (s, kApp + " - radio2", load (), store ());
    auto const own = s.value (kAccount).toString ();
    QVERIFY (ours (own, kApp + " - radio2") && !ours (own, kApp));
    QCOMPARE (plain (own), QString {"finta"});
    QCOMPARE (plain ("eqsl/NBMODES-IC8TEM/uno"), QString {"finta"});
  }

  void oldLoginStaysWhileNeeded ()
  {
    QTemporaryDir dir;
    QSettings s {dir.filePath ("c.ini"), QSettings::IniFormat};
    s.setValue ("MultiSettings/CurrentName", "Casa");
    s.setValue ("Configuration/EQSLUser", "N0ME");
    QVERIFY (!othersNeed (s, "N0ME"));
    s.setValue ("MultiSettings/Club/Configuration/EQSLUser", "N0CLUB");
    QVERIFY (!othersNeed (s, "N0ME"));
    s.setValue ("MultiSettings/Campo/Configuration/EQSLUser", "n0me");
    QVERIFY (othersNeed (s, "N0ME"));
    s.setValue ("MultiSettings/Campo/" + QString {kAccount}, "eqsl/NBMODES-IC8TEM/uno");
    QVERIFY (!othersNeed (s, "N0ME"));
  }

  void oldManualLogin ()
  {
    Login const old {"N0ME", "finta"};
    QCOMPARE (adopt ({"", ""}, old), old);
    QCOMPARE (adopt ({"n0me", ""}, old), (Login {"n0me", "finta"}));
    QCOMPARE (adopt ({"N0ALTRO", ""}, old), (Login {"N0ALTRO", ""}));
    QCOMPARE (adopt ({"N0ME", "mia"}, old), (Login {"N0ME", "mia"}));
  }

  // il nome del posto e' di questo PC: fuori dalle copie complete
  void neverInCopies ()
  {
    QVERIFY (mshvset::isSecretKey (kAccount));
  }

  void realKeychain ()
  {
    if (!keychain::available () || !keychain::store (kTestService, "prova", QString::fromUtf8 ("finta à+1"))) QSKIP ("senza portachiavi");
    QCOMPARE (keychain::load (kTestService, "prova"), QString::fromUtf8 ("finta à+1"));
    QVERIFY (keychain::remove (kTestService, "prova"));
    QVERIFY (keychain::load (kTestService, "prova").isEmpty ());
  }

  // invio a mano: le credenziali di prima passano nel posto unico e spariscono dal loro; la volta dopo si usano quelle
  void manualUploadUsesTheSamePlace ()
  {
    if (!keychain::available () || !keychain::store (kTestService, "user", "N0ME") || !keychain::store (kTestService, "password", "finta"))
      QSKIP ("senza portachiavi");
    NbmFakeHttp server;
    server.body = "<HTML><BODY>Result: 1 out of 1 records added<BR></BODY></HTML>";
    qputenv ("NBM_TEST_UPLOAD_URL", server.url ());
    QTemporaryDir dir;
    QSettings s {dir.filePath ("a.ini"), QSettings::IniFormat};
    QNetworkAccessManager nam;
    LogBatchUpload up {&nam, &s};
    Login here;
    int saved = 0;
    up.setEqsl ([&] {return here;}, [&] (Login const& l) {here = l; ++saved; return true;});
    QSignalSpy done {&up, &LogBatchUpload::finished};
    QString const rec {"<call:5>N0AAA <mode:3>FT8 <qso_date:8>20270101 <time_on:6>101500 <band:3>20m <eor>"};
    for (int i = 1; i <= 2; ++i)
      {
        up.upload (LogBatchUpload::Target::Eqsl, {rec}, "N0ME", nullptr);
        QTRY_COMPARE_WITH_TIMEOUT (done.size (), i, 15000);
        QVERIFY (done.last ()[1].toBool ());
      }
    QCOMPARE (here, (Login {"N0ME", "finta"}));
    QCOMPARE (saved, 1);
    QCOMPARE (server.got.size (), 2);
    QVERIFY (keychain::load (kTestService, "password").isEmpty () && keychain::load (kTestService, "user").isEmpty ());
  }

  // la password non torna nel .ini per altre strade
  void onlyOneWriter ()
  {
    for (char const * name : {"Configuration.cpp", "widgets/NbmLogBatchUpload.cpp", "main.cpp"})
      QVERIFY2 (!slurp (QStringLiteral (NBM_SOURCE_DIR "/") + name).contains ("\"EQSLPasswd\""), name);
  }
};

QTEST_GUILESS_MAIN (TestNbmEqslSecret)
#include "test_nbm_eqsl_secret.moc"
