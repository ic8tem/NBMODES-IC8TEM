// IC8TEM-Claude (11/12, voce 270, IC8TEM: «dato che non è mai avvenuto un collaudo in q65 jt65, questi modi restano
// spenti, e si avvisa con fumetto e popup se l'operatore li vuole abilitare»): decisioni di widgets/NbmExperimentalModes.hpp
#include <QtTest>
#include "widgets/NbmExperimentalModes.hpp"

class TestNbmExperimentalModes : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  // voce 774 (24/12, IC8TEM: «1.15 mi serve che q65 jt65 siano abilitati»): liberi come FT8, senza popup, anche da UDP,
  // all'avvio e per chi aveva salvato «falso» nelle chiavi vecchie (che non si leggono piu')
  void q65_and_jt65_always_free ()
  {
    using namespace nbm::expmodes;
    Unlocked const none;
    for (auto const* m : {"Q65", "JT65", "FT8", "FT4", "MSK144", "WSPR", "Echo", "JT9", "JT4", "FST4", ""})
      {
        QVERIFY2 (!isExperimental (m), m);
        QVERIFY2 (!isLocked (m, none), m);
        QVERIFY2 (!mustLeave (m, none), m);
        QCOMPARE (startupMode (m, none), QString {m});
        QVERIFY2 (change (m, "FT8", none, true) == Change::Allow, m);
        QVERIFY2 (change (m, "FT8", none, false) == Change::Allow, m);
        QVERIFY2 (!isLocked (m, withUnlocked (none, m, false)), m);
      }
    QCOMPARE (modes (), (QStringList {"JTTY"}));
  }

  // voce 544 (20/12): JTTY tornato come modo sperimentale, bloccato di serie
  void jtty_is_experimental ()
  {
    using namespace nbm::expmodes;
    Unlocked const none;
    QVERIFY (isExperimental ("JTTY"));
    QVERIFY (isLocked ("JTTY", none));
    // dentro [MultiSettings] e senza sottogruppi: vale per tutte le configurazioni (revisione 11/12)
    QCOMPARE (settingsKey ("JTTY"), QString {"MultiSettings/NbmModoSperimentaleJTTY"});
    auto const jtty = withUnlocked (none, "JTTY");
    QVERIFY (!isLocked ("JTTY", jtty));
    QVERIFY (isLocked ("JTTY", withUnlocked (jtty, "JTTY", false)));   // casella tolta nelle Impostazioni
    QVERIFY (isLocked ("JTTY", withUnlocked (none, "Q65")));           // un modo libero non tocca niente
    QCOMPARE (startupMode ("JTTY", none), QString {"FT8"});
    QCOMPARE (startupMode ("JTTY", jtty), QString {"JTTY"});
    QVERIFY (change ("JTTY", "FT8", none, true) == Change::Ask);
    QVERIFY (change ("JTTY", "FT8", none, false) == Change::Refuse);
    QVERIFY (change ("JTTY", "FT8", jtty, false) == Change::Allow);
    QVERIFY (change ("JTTY", "JTTY", none, true) == Change::Allow);      // modo gia' in uso: mai popup
    QVERIFY (change ("JTTY", "FT8", none, true, true) == Change::Allow); // prove automatiche
    QVERIFY (change ("FT8", "JTTY", none, true) == Change::Allow);
    QVERIFY (mustLeave ("JTTY", none));
    QVERIFY (!mustLeave ("JTTY", jtty));
    QCOMPARE (fallbackMode (), QString {"FT8"});
  }
};

QTEST_GUILESS_MAIN (TestNbmExperimentalModes)
#include "test_nbm_experimental_modes.moc"
