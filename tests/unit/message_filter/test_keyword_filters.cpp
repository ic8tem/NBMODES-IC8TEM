// IC8TEM-Claude (8/12, voce 65 «Finestra Filtri unica»): la finestra Filtri di NBMODES legge e scrive le stesse chiavi
// della vecchia linguetta Filtri di WSJT-X; le 12 caselle per lista diventano un campo unico e tornano 12 caselle.
#include <QtTest>
#include <QSettings>
#include <QTemporaryDir>

#include "MessageFilter.hpp"
#include "widgets/NbmKeywordFilters.hpp"

using nbm::KeywordFilters;

class TestKeywordFilters : public QObject
{
  Q_OBJECT

  static QStringList allKeys ()
  {
    QStringList k;
    for (auto const& base : {"Blacklist", "Whitelist", "Pass"})
      for (int i = 1; i <= 12; ++i) k << QString {"%1%2"}.arg (base).arg (i);
    for (int i = 1; i <= 4; ++i) k << QString {"Territory%1"}.arg (i);
    k << "Blacklisted" << "Whitelisted" << "AlwaysPass" << "FiltersForWaitAndPounceOnly" << "FiltersForWord2" << "TwoDays";
    k.sort ();
    return k;
  }

private slots:
  void joinSkipsEmptyBoxes ()
  {
    QStringList boxes = KeywordFilters::pad ({}, 12);
    boxes[0] = "TEST";
    boxes[4] = "/QRP";
    boxes[11] = "IK0NHT";
    QCOMPARE (KeywordFilters::joinBoxes (boxes), QString {"TEST, /QRP, IK0NHT"});
    QCOMPARE (KeywordFilters::joinBoxes (KeywordFilters::pad ({}, 12)), QString {});
  }

  void splitGivesTwelveUppercaseBoxes ()
  {
    auto const b = KeywordFilters::splitToBoxes (" test , /qrp,,  ik0nht ");
    QCOMPARE (b.size (), 12);
    QCOMPARE (b[0], QString {"TEST"});
    QCOMPARE (b[1], QString {"/QRP"});
    QCOMPARE (b[2], QString {"IK0NHT"});
    for (int i = 3; i < 12; ++i) QVERIFY (b[i].isEmpty ());
    QCOMPARE (KeywordFilters::splitToBoxes (QString {}), KeywordFilters::pad ({}, 12));
  }

  void overflowGoesInLastBoxAndStillFilters ()
  {
    QStringList words;
    for (int i = 0; i < 14; ++i) words << QString {"K%1ABC"}.arg (i);
    auto const b = KeywordFilters::splitToBoxes (words.join (','));
    QCOMPARE (b.size (), 12);
    QCOMPARE (b[10], QString {"K10ABC"});
    QCOMPARE (b[11], QString {"K11ABC, K12ABC, K13ABC"});
    QCOMPARE (KeywordFilters::expand (b), words);
    QCOMPARE (KeywordFilters::joinBoxes (b), words.join (", "));
    // il filtro (MessageFilter::containsAny come in mainwindow) trova anche le parole oltre la dodicesima
    QVERIFY (MessageFilter::containsAny ("K13ABC", KeywordFilters::expand (b)));
    QVERIFY (!MessageFilter::containsAny ("K99XYZ", KeywordFilters::expand (b)));
  }

  void sameKeysAsTheOldTab ()
  {
    // impostazioni come le lasciava la linguetta Filtri di WSJT-X (gruppo «Configuration»)
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QString const oldIni = dir.filePath ("old.ini");
    {
      QSettings s {oldIni, QSettings::IniFormat};
      s.beginGroup ("Configuration");
      for (auto const& k : allKeys ()) s.setValue (k, QString {});
      s.setValue ("Blacklist1", "TEST");
      s.setValue ("Blacklist2", "/QRP");
      s.setValue ("Whitelist3", "SP9");
      s.setValue ("Pass1", "IK0NHT");
      s.setValue ("Pass2", "IZ7NLJ");
      s.setValue ("Territory2", "Germany");
      s.setValue ("Blacklisted", true);
      s.setValue ("Whitelisted", false);
      s.setValue ("AlwaysPass", true);
      s.setValue ("FiltersForWaitAndPounceOnly", true);
      s.setValue ("FiltersForWord2", true);
      s.setValue ("TwoDays", true);
      s.endGroup ();
    }
    KeywordFilters f;
    {
      QSettings s {oldIni, QSettings::IniFormat};
      s.beginGroup ("Configuration");
      f.load (s);
    }
    QCOMPARE (KeywordFilters::joinBoxes (f.black), QString {"TEST, /QRP"});
    QCOMPARE (KeywordFilters::joinBoxes (f.white), QString {"SP9"});
    QCOMPARE (KeywordFilters::joinBoxes (f.pass), QString {"IK0NHT, IZ7NLJ"});
    QCOMPARE (f.territory.value (1), QString {"Germany"});
    QVERIFY (f.blacklisted && !f.whitelisted && f.alwaysPass && f.waitPounceOnly && f.word2 && f.twoDays);

    // la finestra rimette i campi nelle caselle e salva: stesse chiavi e stessi valori di prima
    // (Whitelist3 «SP9» diventa Whitelist1: e' la stessa lista)
    f.black = KeywordFilters::splitToBoxes (KeywordFilters::joinBoxes (f.black));
    f.white = KeywordFilters::splitToBoxes (KeywordFilters::joinBoxes (f.white));
    f.pass = KeywordFilters::splitToBoxes (KeywordFilters::joinBoxes (f.pass));
    QString const newIni = dir.filePath ("new.ini");
    {
      QSettings s {newIni, QSettings::IniFormat};
      s.beginGroup ("Configuration");
      f.save (s);
    }
    QSettings o {oldIni, QSettings::IniFormat};
    QSettings n {newIni, QSettings::IniFormat};
    o.beginGroup ("Configuration");
    n.beginGroup ("Configuration");
    auto nk = n.childKeys ();
    nk.sort ();
    QCOMPARE (nk, allKeys ());
    for (auto const& k : allKeys ())
      {
        if (k == "Whitelist1") {QCOMPARE (n.value (k).toString (), QString {"SP9"}); continue;}
        if (k == "Whitelist3") {QVERIFY (n.value (k).toString ().isEmpty ()); continue;}
        QVERIFY2 (o.value (k).toString () == n.value (k).toString (), qPrintable (k));
      }

    // e rileggendo si ritrova tutto
    KeywordFilters again;
    again.load (n);
    QCOMPARE (again.black, f.black);
    QCOMPARE (again.white, f.white);
    QCOMPARE (again.pass, f.pass);
    QCOMPARE (again.territory, f.territory);
    QCOMPARE (again.twoDays, true);
  }

  void emptySettingsGiveEmptyFilters ()
  {
    QTemporaryDir dir;
    QSettings s {dir.filePath ("empty.ini"), QSettings::IniFormat};
    s.beginGroup ("Configuration");
    KeywordFilters f;
    f.load (s);
    QCOMPARE (f.black.size (), 12);
    QCOMPARE (f.territory.size (), 4);
    QVERIFY (KeywordFilters::joinBoxes (f.black).isEmpty ());
    QVERIFY (!f.blacklisted && !f.whitelisted && !f.alwaysPass && !f.waitPounceOnly && !f.word2 && !f.twoDays);
  }
};

QTEST_GUILESS_MAIN (TestKeywordFilters)
#include "test_keyword_filters.moc"
