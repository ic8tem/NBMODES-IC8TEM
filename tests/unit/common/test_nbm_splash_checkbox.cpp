// IC8TEM-Claude (17/12, voce 489, IC8TEM: «non funziona il tickbox di eliminazione dal prossimo avvio»)
// La casella «Non mostrare più» della schermata d'avvio:
//  - un clic vero (QTest) sulla casella emette disabled () (main.cpp scrive allora Splash_v1.7=false e la chiude);
//  - una finestra modale dell'applicazione (primo avvio, messaggi con exec) blocca la schermata: prima restava in
//    primo piano, disabilitata, con la casella che non prendeva i clic; ora si nasconde;
//  - una finestra modale solo verso un'altra finestra (WindowModal) non la blocca: la schermata resta;
//  - la scritta della casella passa da tr ();
//  - regola «una volta a ogni versione» (nbm::splash in widgets/NbmSplashRule.hpp) e passaggio da Splash_v1.7.
#include <QApplication>
#include <QCheckBox>
#include <QDialog>
#include <QSignalSpy>
#include <QTest>
#include <QWidget>

#include "widgets/SplashScreen.hpp"
#include "widgets/NbmSplashRule.hpp"
#include "widgets/NbmNewsRule.hpp"

class TestNbmSplashCheckbox final
  : public QObject
{
  Q_OBJECT

private:
  static QCheckBox * box (SplashScreen& s)
  {
    return s.findChild<QCheckBox *> (QStringLiteral ("doNotShowSplashAgain"));
  }

private Q_SLOTS:
  void clickOnCheckboxEmitsDisabled ()
  {
    SplashScreen splash;
    splash.resize (400, 300);   // nel test non c'è la risorsa :/splash.png che le da la misura
    QSignalSpy spy {&splash, &SplashScreen::disabled};
    splash.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&splash));
    auto * cb = box (splash);
    QVERIFY (cb);
    QVERIFY (cb->isVisible ());
    QTest::mouseClick (cb, Qt::LeftButton, {}, QPoint {6, cb->height () / 2});
    QCOMPARE (spy.count (), 1);
    QVERIFY (cb->isChecked ());
  }

  void applicationModalHidesSplash ()
  {
    SplashScreen splash;
    splash.resize (400, 300);
    splash.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&splash));
    QDialog dlg;
    dlg.setWindowModality (Qt::ApplicationModal);
    dlg.show ();
    QTRY_VERIFY (!splash.isVisible ());
    dlg.close ();
  }

  void windowModalOfAnotherWindowLeavesSplash ()
  {
    SplashScreen splash;
    splash.resize (400, 300);
    splash.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&splash));
    QWidget main;
    main.show ();
    QDialog dlg {&main};
    dlg.setWindowModality (Qt::WindowModal);
    dlg.show ();
    QTest::qWait (100);
    QVERIFY (splash.isVisible ());
    dlg.close ();
  }

  // IC8TEM (17/12, via sessione generale): «una volta a ogni versione»
  void showRuleOncePerVersion ()
  {
    using namespace nbm::splash;
    QVERIFY (shouldShow (QString {}, "1.11.0"));          // mai spenta
    QVERIFY (!shouldShow ("1.11.0", "1.11.0"));           // spenta per questa versione
    QVERIFY (!shouldShow (" 1.11.0 ", "1.11.0"));         // spazi nel .ini
    QVERIFY (shouldShow ("1.11.0", "1.12.0"));            // versione nuova: una volta
    QVERIFY (shouldShow ("1.11.0", "1.11.1"));
    QVERIFY (shouldShow ("1.10.0", "1.11.0"));
  }

  void legacyKeyMigration ()
  {
    using namespace nbm::splash;
    // nessuna chiave: mai spenta
    QCOMPARE (migratedOffVersion (QString {}, false, false), QString {});
    // vecchio Splash_v1.7=false: spenta fino alla 1.10.0 -> la 1.11.0 la mostra una volta
    QCOMPARE (migratedOffVersion (QString {}, true, false), QStringLiteral ("1.10.0"));
    QVERIFY (shouldShow (migratedOffVersion (QString {}, true, false), "1.11.0"));
    // vecchio Splash_v1.7=true: come mai spenta
    QCOMPARE (migratedOffVersion (QString {}, true, true), QString {});
    // OffForVersion gia' scritto vince sulla chiave vecchia
    QCOMPARE (migratedOffVersion ("1.11.0", true, false), QStringLiteral ("1.11.0"));
    QCOMPARE (migratedOffVersion ("1.11.0", true, true), QStringLiteral ("1.11.0"));
    QVERIFY (!shouldShow (migratedOffVersion ("1.11.0", true, false), "1.11.0"));
    QCOMPARE (offForVersionKey (), QStringLiteral ("NbmSplashOffForVersion"));
    // revisione: con «/» la chiave diventerebbe un sottogruppo di [MultiSettings], cioe' una configurazione «finta»
    QVERIFY (!offForVersionKey ().contains (QLatin1Char {'/'}));
    QCOMPARE (legacyKey (), QStringLiteral ("Splash_v1.7"));
  }

  // IC8TEM-Claude (18/12, voce 491): Aiuto › «Show the start screen again» toglie le chiavi di keysToShowAgain ();
  // senza di loro la schermata torna al prossimo avvio
  void showAgainFromHelpMenu ()
  {
    using namespace nbm::splash;
    auto const keys = keysToShowAgain ();
    QVERIFY (keys.contains (offForVersionKey ()));
    QVERIFY (keys.contains (legacyKey ()));
    for (auto const& k : keys) QVERIFY (!k.contains (QLatin1Char {'/'}));
    // spenta per questa versione, con la chiave nuova o con quella vecchia (per la 1.10.0)
    QVERIFY (isOffNow ("1.11.0", false, false, "1.11.0"));
    QVERIFY (isOffNow (QString {}, true, false, "1.10.0"));
    // gia' accesa: mai spenta, oppure spenta per un'altra versione (al prossimo avvio si mostra comunque)
    QVERIFY (!isOffNow (QString {}, false, false, "1.11.0"));
    QVERIFY (!isOffNow ("1.10.0", false, false, "1.11.0"));
    QVERIFY (!isOffNow (QString {}, true, true, "1.11.0"));
    // dopo la voce del menu (chiavi tolte = vuote e assenti) la schermata si mostra
    QVERIFY (!isOffNow (QString {}, false, false, "1.11.0"));
    QVERIFY (shouldShow (migratedOffVersion (QString {}, false, false), "1.11.0"));
  }

  // IC8TEM-Claude (18/12, voce 491 punto 6, IC8TEM: «Sì, una volta»): novità della versione al primo avvio, poi basta
  void newsShownOncePerVersion ()
  {
    using namespace nbm::news;
    Start const normal {false, false, false};
    QCOMPARE (newsVersion (), QStringLiteral ("1.11.0"));
    QVERIFY (shouldShow (QString {}, "1.11.0", normal));                 // mai vista: si mostra
    QVERIFY (!shouldShow ("1.11.0", "1.11.0", normal));                  // gia' vista: basta
    QVERIFY (!shouldShow (" 1.11.0 ", "1.11.0", normal));
    QVERIFY (shouldShow ("1.10.0", "1.11.0", normal));                   // vista con la versione di prima
    QVERIFY (shouldShow (QString {}, "1.11.0-v491", normal));            // stessi X.Y: build di prova
    QVERIFY (shouldShow ("1.11.0", "1.11.1", normal));                   // correttiva: una volta anche lei
    QVERIFY (!shouldShow (QString {}, "1.12.0", normal));                // testi vecchi: mai spacciati per nuovi
    QVERIFY (!shouldShow (QString {}, QString {}, normal));
    QVERIFY (!shouldShow (QString {}, "1.11.0", {true, false, false}));  // --test-mode delle prove automatiche
    QVERIFY (!shouldShow (QString {}, "1.11.0", {false, true, false}));  // --force-setup
    QVERIFY (!shouldShow (QString {}, "1.11.0", {false, false, true}));  // con la finestra del primo avvio: dopo
    QCOMPARE (majorMinor ("1.11.0"), QStringLiteral ("1.11"));
    QCOMPARE (majorMinor ("x"), QString {});
    QVERIFY (!seenForVersionKey ().contains (QLatin1Char {'/'}));         // non un sottogruppo di [MultiSettings]
    auto const list = items ();
    QCOMPARE (list.size (), 10);
    for (auto const& t : list) QVERIFY (!t.trimmed ().isEmpty ());
    QVERIFY (text ().startsWith (QStringLiteral ("1. Simpler window")));
    QVERIFY (text ().contains (QStringLiteral ("\n10. Updated manual")));
    QVERIFY (!text ().contains (QLatin1Char {'<'}));                      // testo semplice, niente HTML
  }

  void checkboxTextGoesThroughTranslation ()
  {
    SplashScreen splash;
    auto * cb = box (splash);
    QVERIFY (cb);
    QCOMPARE (cb->text (), QCoreApplication::translate ("SplashScreen", "Do not show this again"));
    QCOMPARE (cb->accessibleName (), cb->text ());
  }
};

QTEST_MAIN (TestNbmSplashCheckbox);

#include "test_nbm_splash_checkbox.moc"
