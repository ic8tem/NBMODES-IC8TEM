// IC8TEM-Claude (9/12, voce 18): bande mostrate/nascoste, una sola scelta per pillole, tendina compatta e
// Impostazioni › Frequenze
// IC8TEM-Claude (22/12, voce 656, CE3SX: «Unchecked QO-100 but still appears on screen»; IC8TEM: «qo-100 deve essere trattato
// come una banda»): la regola unica di che cosa si vede, QO-100 compresa, da ogni strada da cui si toglie
#include <QtTest>
#include <QSettings>
#include <QTemporaryDir>
#include "widgets/NbmBandVisibility.hpp"

namespace
{
  // i pulsanti sullo schermo, coi pulsanti delle bande accesi
  QStringList onScreen (QSettings const& s, bool vhf)
  {
    QStringList out;
    auto const shown = nbm::shownBandButtons (nbm::bandChoice (s), true, vhf);
    for (int i = 0; i < shown.size (); ++i)
      if (shown[i]) out << QString::fromLatin1 (nbm::bandButtons ()[i].object);
    return out;
  }

  // la casella o la pillola di una banda, premuta e confermata
  void choose (QSettings& s, QString const& band, bool on)
  {
    auto const before = nbm::bandChoice (s);
    nbm::saveBandChoice (s, before, nbm::withBand (before, band, on));
  }
}

class TestNbmBandVisibility : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void bandsInOrderWithoutDuplicates ()
  {
    auto const bands = nbm::bandButtonBands ();
    QCOMPARE (bands.size (), 25);   // IC8TEM-Claude (9/12): + QO-100; voce 660: + RS-44
    QCOMPARE (bands.first (), QStringLiteral ("160m"));
    QCOMPARE (bands.last (), QStringLiteral ("1.25cm"));
    QCOMPARE (bands.count (QStringLiteral ("6m")), 1);
    QVERIFY (bands.indexOf (QStringLiteral ("10m")) < bands.indexOf (QStringLiteral ("6m")));
  }

  void twoButtonsForSixTwoSeventy ()
  {
    QCOMPARE (nbm::buttonsOfBand (QStringLiteral ("6m")), (QStringList {"pb6", "pb50"}));
    QCOMPARE (nbm::buttonsOfBand (QStringLiteral ("2 M")), (QStringList {"pb2", "pb144"}));
    QCOMPARE (nbm::buttonsOfBand (QStringLiteral ("70cm")), (QStringList {"pb70", "pb432"}));
    QCOMPARE (nbm::buttonsOfBand (QStringLiteral ("20m")), QStringList {"pb20"});
    QVERIFY (nbm::buttonsOfBand (QStringLiteral ("2190m")).isEmpty ());
    QVERIFY (nbm::buttonsOfBand (QString {}).isEmpty ());
    QCOMPARE (nbm::bandOfButton (QStringLiteral ("pb50")), QStringLiteral ("6m"));
    QVERIFY (nbm::bandOfButton (QStringLiteral ("pbBandHopping")).isEmpty ());
  }

  void roundTrip ()
  {
    QStringList const hidden {"6m", "60m", "1.25cm"};
    auto const objects = nbm::buttonsFromHiddenBands (hidden);
    QCOMPARE (objects, (QStringList {"pb60", "pb6", "pb50", "pb24G"}));
    // tornano in ordine di frequenza
    QCOMPARE (nbm::hiddenBandsFromButtons (objects), (QStringList {"60m", "6m", "1.25cm"}));
    QVERIFY (nbm::buttonsFromHiddenBands ({}).isEmpty ());
    QVERIFY (nbm::buttonsFromHiddenBands ({"2190m", "xyz"}).isEmpty ());
  }

  void oldSettingsWithOneOfTwoButtons ()
  {
    // salvate a mano o da versioni vecchie con un solo pulsante dei due: la banda conta come nascosta
    QStringList const old {"pb144", "pb160"};
    QCOMPARE (nbm::hiddenBandsFromButtons (old), (QStringList {"160m", "2m"}));
    nbm::BandChoice c;
    c.made = true;
    c.hidden = old;
    QVERIFY (nbm::isBandHidden (c, QStringLiteral ("2m")));
    QVERIFY (!nbm::isBandHidden (c, QStringLiteral ("6m")));
    QVERIFY (!nbm::isBandHidden (c, QString {}));
    QVERIFY (!nbm::isBandHidden (c, QStringLiteral ("2190m")));
    // e rimessa giu' nasconde tutti e due
    QCOMPARE (nbm::buttonsFromHiddenBands (nbm::hiddenBandsFromButtons (old)), (QStringList {"pb160", "pb2", "pb144"}));
  }

  // la casella QO-100 delle Impostazioni prima non trovava il suo pulsante: non lo toglieva mai, e lo rimetteva a ogni OK
  void satelliteIsABandLikeTheOthers ()
  {
    QCOMPARE (nbm::buttonsOfBand (QStringLiteral ("QO-100")), QStringList {"pbQO100"});
    QCOMPARE (nbm::buttonsFromHiddenBands ({"QO-100", "20m"}), (QStringList {"pb20", "pbQO100"}));
    QCOMPARE (nbm::hiddenBandsFromButtons ({"pbQO100"}), QStringList {"QO-100"});
  }

  // voce 660, IC8TEM: «introduci una nuova banda RS-44», «tutto deve essere visibile in tutte le gui»: c'e' di serie coi pulsanti
  // HF e con quelli VHF / UHF, vicino a 70 cm, e si toglie come le altre
  void rs44IsThereFromTheStart ()
  {
    QTemporaryDir dir;
    QSettings s {dir.filePath ("a.ini"), QSettings::IniFormat};
    for (bool v : {false, true})
      {
        auto const now = onScreen (s, v);
        QCOMPARE (now.count ("pbRS44"), 1);
        QCOMPARE (now.indexOf ("pbRS44"), now.indexOf (v ? "pb432" : "pb70") + 1);
      }
    s.setValue ("NBM/Rs44/Enabled", true);   // prima o dopo il primo clic non cambia
    QVERIFY (onScreen (s, false).contains ("pbRS44"));
    choose (s, QStringLiteral ("RS-44"), false);
    QCOMPARE (s.value ("NBM/HiddenBands").toStringList (), QStringList {"pbRS44"});
    QVERIFY (!onScreen (s, false).contains ("pbRS44"));
    QVERIFY (!onScreen (s, true).contains ("pbRS44"));
    QVERIFY (onScreen (s, false).contains ("pb70"));   // 70 cm resta
    QVERIFY (s.value ("NBM/Rs44/Enabled").toBool ());   // la scelta delle bande non spegne RS-44
  }

  void tableIsWellFormed ()
  {
    auto const& all = nbm::bandButtons ();
    QStringList objects;
    for (auto const& b : all)
      {
        QVERIFY2 (!objects.contains (QLatin1String {b.object}), b.object);
        objects << QString::fromLatin1 (b.object);
        QVERIFY2 (b.sets & nbm::BothButtons, b.object);
        QVERIFY2 (*b.label && *b.adif, b.object);
        QCOMPARE (nbm::bandOfButton (QString::fromLatin1 (b.object)), QString::fromLatin1 (b.adif));
        QVERIFY2 (nbm::buttonsOfBand (QString::fromLatin1 (b.adif)).contains (QLatin1String {b.object}), b.object);
      }
    auto const groups = nbm::bandButtonGroups ();
    QCOMPARE (groups.size (), 2);
    QCOMPARE (groups[0].size () + groups[1].size (), all.size ());
    QCOMPARE (QString::fromLatin1 (all[groups[0].last ()].object), QStringLiteral ("pb10"));
    // il pulsante giallo «il piu' vicino» esiste davvero
    for (auto const * band : {"4m", "1.25m", "23cm"})
      QVERIFY2 (objects.contains (QLatin1String {nbm::nearestBandButton (QLatin1String {band})}), band);
    QVERIFY (!nbm::nearestBandButton (QStringLiteral ("QO-100")));
    QVERIFY (!nbm::nearestBandButton (QString {}));
  }

  // chi non ha mai scelto niente vede le stesse pillole di prima, meno QO-100 coi pulsanti VHF / UHF, piu' RS-44 (voce 660)
  void untouchedSettings ()
  {
    QTemporaryDir dir;
    QSettings s {dir.filePath ("a.ini"), QSettings::IniFormat};
    QStringList const hf {"pb160", "pb80", "pb60", "pb40", "pb30", "pb20", "pb17", "pb15", "pb12", "pb10", "pb8", "pb6", "pb4", "pb2", "pb70",
      "pbRS44"};
    QStringList const vhf {"pb8", "pb50", "pb4", "pb144", "pb220", "pb432", "pbRS44", "pb902", "pb23", "pb13", "pb9", "pb5G", "pb10G", "pb24G"};
    QCOMPARE (onScreen (s, false), hf);
    QCOMPARE (onScreen (s, true), vhf);
    for (bool v : {false, true})   // Vista › Pulsanti delle bande spento: niente, QO-100 compresa
      {
        s.setValue ("NBM/Qo100/Enabled", true);
        QVERIFY (!nbm::shownBandButtons (nbm::bandChoice (s), false, v).contains (true));
        s.remove ("NBM/Qo100/Enabled");
      }
  }

  // il caso di Felipe: tolta la spunta a «Usa QO-100», la pillola restava coi pulsanti VHF / UHF, e coi pulsanti HF appena
  // una qualunque altra banda era stata scelta a mano
  void satelliteOffIsNotOnScreen ()
  {
    QTemporaryDir dir;
    QSettings s {dir.filePath ("a.ini"), QSettings::IniFormat};
    for (bool chosen : {false, true})
      {
        if (chosen) choose (s, QStringLiteral ("60m"), false);
        for (bool v : {false, true})
          {
            QVERIFY (!onScreen (s, v).contains ("pbQO100"));
            s.setValue ("NBM/Qo100/Enabled", true);
            QVERIFY (onScreen (s, v).contains ("pbQO100"));
            s.setValue ("NBM/Qo100/Enabled", false);
            QVERIFY (!onScreen (s, v).contains ("pbQO100"));
            QVERIFY (nbm::unwantedBandButtons (nbm::bandChoice (s)).contains ("pbQO100"));
          }
      }
  }

  // tolta e rimessa dalle pillole o dalle caselle, come ogni altra banda, con «Usa QO-100» acceso o spento
  void everyBandGoesAndComesBack_data ()
  {
    QTest::addColumn<QString> ("band");
    QTest::addColumn<bool> ("inUse");
    for (auto const& band : nbm::bandButtonBands ()) QTest::newRow (qPrintable (band)) << band << false;
    QTest::newRow ("QO-100 in uso") << QStringLiteral ("QO-100") << true;
  }
  void everyBandGoesAndComesBack ()
  {
    QFETCH (QString, band);
    QFETCH (bool, inUse);
    QTemporaryDir dir;
    QSettings s {dir.filePath ("a.ini"), QSettings::IniFormat};
    if (inUse) s.setValue ("NBM/Qo100/Enabled", true);
    auto const mine = nbm::buttonsOfBand (band);
    auto seen = [&] (bool vhf) {
        int n = 0;
        for (auto const& b : onScreen (s, vhf)) n += mine.contains (b);
        return n;
      };
    choose (s, band, true);
    for (int turn = 0; turn < 2; ++turn)
      {
        choose (s, band, false);
        QCOMPARE (seen (false), 0);
        QCOMPARE (seen (true), 0);
        QVERIFY (nbm::isBandHidden (nbm::bandChoice (s), band));
        choose (s, band, true);
        QVERIFY (seen (false) + seen (true) >= 1);
        QVERIFY (seen (false) <= 1 && seen (true) <= 1);   // mai due pulsanti della stessa banda insieme
        QVERIFY (!nbm::isBandHidden (nbm::bandChoice (s), band));
      }
    QCOMPARE (s.value ("NBM/Qo100/Enabled").toBool (), inUse);   // la scelta delle bande non accende e non spegne «Usa QO-100»
  }

  // con una scelta fatta, fra le HF ci sono anche le bande solo VHF/UHF, ognuna una volta (dal 9/12)
  void chosenBandsShowTheHighOnesToo ()
  {
    QTemporaryDir dir;
    QSettings s {dir.filePath ("a.ini"), QSettings::IniFormat};
    choose (s, QStringLiteral ("60m"), false);
    auto const hf = onScreen (s, false);
    for (auto const * b : {"pb220", "pb902", "pb23", "pb13", "pb9", "pb5G", "pb10G", "pb24G"}) QVERIFY2 (hf.contains (b), b);
    for (auto const * b : {"pb60", "pb50", "pb144", "pb432", "pbQO100"}) QVERIFY2 (!hf.contains (b), b);
  }

  // un OK senza toccare le caselle non e' una scelta: non deve far comparire le bande VHF/UHF fra le HF
  void nothingTouchedNothingSaved ()
  {
    QTemporaryDir dir;
    QSettings s {dir.filePath ("a.ini"), QSettings::IniFormat};
    auto const c = nbm::bandChoice (s);
    QVERIFY (!nbm::saveBandChoice (s, c, c));
    QVERIFY (s.allKeys ().isEmpty ());
    auto made = c;
    made.made = true;   // «Applica» nella finestra delle pillole
    QVERIFY (nbm::saveBandChoice (s, c, made));
    QVERIFY (s.contains ("NBM/HiddenBands"));
    QVERIFY (nbm::bandChoice (s).made);
  }

  // «Usa QO-100» acceso dopo: la pillola torna anche se era stata tolta dalla casella, che la linguetta rimette
  void satelliteTurnedOnAgain ()
  {
    QTemporaryDir dir;
    QSettings s {dir.filePath ("a.ini"), QSettings::IniFormat};
    s.setValue ("NBM/Qo100/Enabled", true);
    choose (s, QStringLiteral ("QO-100"), false);
    QVERIFY (!onScreen (s, false).contains ("pbQO100"));
    s.setValue ("NBM/Qo100/Enabled", false);
    choose (s, QStringLiteral ("QO-100"), false);   // casella spenta insieme a «Usa QO-100»
    s.setValue ("NBM/Qo100/Enabled", true);
    choose (s, QStringLiteral ("QO-100"), true);    // casella accesa insieme
    QVERIFY (onScreen (s, false).contains ("pbQO100"));
    QVERIFY (onScreen (s, true).contains ("pbQO100"));
  }
};

QTEST_GUILESS_MAIN (TestNbmBandVisibility);
#include "test_nbm_band_visibility.moc"
