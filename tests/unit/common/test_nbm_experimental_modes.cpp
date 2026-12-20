// IC8TEM-Claude (11/12, voce 270, IC8TEM: «dato che non è mai avvenuto un collaudo in q65 jt65, questi modi restano
// spenti, e si avvisa con fumetto e popup se l'operatore li vuole abilitare»): decisioni di widgets/NbmExperimentalModes.hpp
#include <QtTest>
#include "widgets/NbmExperimentalModes.hpp"

class TestNbmExperimentalModes : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void q65_and_jt65_locked_by_default ()
  {
    using namespace nbm::expmodes;
    Unlocked const none;
    QVERIFY (isExperimental ("Q65"));
    QVERIFY (isExperimental ("JT65"));
    QVERIFY (isLocked ("Q65", none));
    QVERIFY (isLocked ("JT65", none));
    for (auto const* m : {"FT8", "FT4", "MSK144", "WSPR", "Echo", "JT9", "JT4", "FST4", ""})
      {
        QVERIFY2 (!isExperimental (m), m);
        QVERIFY2 (!isLocked (m, none), m);
      }
    QCOMPARE (modes (), (QStringList {"Q65", "JT65", "JTTY"}));
  }

  // voce 544 (20/12): JTTY tornato come modo sperimentale, bloccato di serie, sblocco a parte
  void jtty_is_experimental ()
  {
    using namespace nbm::expmodes;
    Unlocked const none;
    QVERIFY (isExperimental ("JTTY"));
    QVERIFY (isLocked ("JTTY", none));
    QCOMPARE (settingsKey ("JTTY"), QString {"MultiSettings/NbmModoSperimentaleJTTY"});
    auto const jtty = withUnlocked (none, "JTTY");
    QVERIFY (!isLocked ("JTTY", jtty));
    QVERIFY (isLocked ("Q65", jtty) && isLocked ("JT65", jtty));
    QVERIFY (isLocked ("JTTY", withUnlocked (none, "Q65")));
    QCOMPARE (startupMode ("JTTY", none), QString {"FT8"});
    QCOMPARE (startupMode ("JTTY", jtty), QString {"JTTY"});
    QVERIFY (change ("JTTY", "FT8", none, true) == Change::Ask);
    QVERIFY (change ("JTTY", "FT8", none, false) == Change::Refuse);
    QVERIFY (change ("JTTY", "FT8", jtty, false) == Change::Allow);
    QVERIFY (mustLeave ("JTTY", none));
    QVERIFY (!mustLeave ("JTTY", jtty));
  }

  void keys_are_separate ()
  {
    using namespace nbm::expmodes;
    // dentro [MultiSettings] e senza sottogruppi: vale per tutte le configurazioni (revisione 11/12)
    QCOMPARE (settingsKey ("Q65"), QString {"MultiSettings/NbmModoSperimentaleQ65"});
    QCOMPARE (settingsKey ("JT65"), QString {"MultiSettings/NbmModoSperimentaleJT65"});
    QVERIFY (settingsKey ("Q65").startsWith ("MultiSettings/"));
    QCOMPARE (settingsKey ("Q65").count ('/'), 1);
    auto const q65 = withUnlocked ({}, "Q65");     // sblocco di Q65: JT65 resta bloccato
    QVERIFY (!isLocked ("Q65", q65));
    QVERIFY (isLocked ("JT65", q65));
    auto const jt65 = withUnlocked ({}, "JT65");
    QVERIFY (isLocked ("Q65", jt65));
    QVERIFY (!isLocked ("JT65", jt65));
    auto const relocked = withUnlocked (q65, "Q65", false);   // casella tolta nelle Impostazioni
    QVERIFY (isLocked ("Q65", relocked));
    auto const ft8 = withUnlocked ({}, "FT8");     // un modo libero non tocca niente
    QVERIFY (isLocked ("Q65", ft8) && isLocked ("JT65", ft8));
  }

  void startup_falls_back_to_ft8 ()
  {
    using namespace nbm::expmodes;
    QCOMPARE (startupMode ("Q65", {}), QString {"FT8"});
    QCOMPARE (startupMode ("JT65", {}), QString {"FT8"});
    QCOMPARE (startupMode ("Q65", withUnlocked ({}, "Q65")), QString {"Q65"});
    QCOMPARE (startupMode ("JT65", withUnlocked ({}, "Q65")), QString {"FT8"});   // sbloccato solo Q65
    QCOMPARE (startupMode ("JT65", withUnlocked ({}, "JT65")), QString {"JT65"});
    QCOMPARE (startupMode ("FT4", {}), QString {"FT4"});
    QCOMPARE (startupMode ("MSK144", {}), QString {"MSK144"});
  }

  void change_request ()
  {
    using namespace nbm::expmodes;
    Unlocked const none;
    // l'operatore clicca Q65 o JT65 bloccati: popup
    QVERIFY (change ("Q65", "FT8", none, true) == Change::Ask);
    QVERIFY (change ("JT65", "FT4", none, true) == Change::Ask);
    // un programma via UDP o un automatismo: niente popup, rifiuto con la barra di stato
    QVERIFY (change ("Q65", "FT8", none, false) == Change::Refuse);
    QVERIFY (change ("JT65", "FT8", none, false) == Change::Refuse);
    // sbloccato: si cambia, anche da UDP
    QVERIFY (change ("Q65", "FT8", withUnlocked (none, "Q65"), true) == Change::Allow);
    QVERIFY (change ("Q65", "FT8", withUnlocked (none, "Q65"), false) == Change::Allow);
    QVERIFY (change ("JT65", "FT8", withUnlocked (none, "Q65"), true) == Change::Ask);
    // modi liberi sempre
    QVERIFY (change ("FT8", "Q65", none, true) == Change::Allow);
    QVERIFY (change ("MSK144", "FT8", none, false) == Change::Allow);
    // riapplicazione del modo gia' in uso (Impostazioni, avvio): mai popup
    QVERIFY (change ("Q65", "Q65", none, true) == Change::Allow);
    // prove automatiche (NBM autotest): nessun blocco
    QVERIFY (change ("Q65", "FT8", none, true, true) == Change::Allow);
  }

  void relock_leaves_current_mode ()
  {
    using namespace nbm::expmodes;
    QVERIFY (mustLeave ("Q65", {}));
    QVERIFY (mustLeave ("JT65", withUnlocked ({}, "Q65")));
    QVERIFY (!mustLeave ("Q65", withUnlocked ({}, "Q65")));
    QVERIFY (!mustLeave ("FT8", {}));
    QCOMPARE (fallbackMode (), QString {"FT8"});
  }
};

QTEST_GUILESS_MAIN (TestNbmExperimentalModes)
#include "test_nbm_experimental_modes.moc"
