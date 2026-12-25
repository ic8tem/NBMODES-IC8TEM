// IC8TEM-Claude (25/12, voce 787, ex 192): «EME» accanto alle righe Q65 e JT65 col ritardo della Luna, nessun avviso
// sugli altri DT (solo logica, widgets/NbmEmeDt.hpp).
#include <QTest>

#include "widgets/NbmEmeDt.hpp"

#include <limits>

class TestNbmEmeDt : public QObject
{
  Q_OBJECT

private slots:
  void active_only_q65_jt65_with_eme_delay ()
  {
    using nbm::emedt::active;
    QVERIFY (active ("Q65", true, true));
    QVERIFY (active ("JT65", true, true));
    QVERIFY (!active ("Q65", true, false));      // senza ritardo EME: ionoscatter, aircraft scatter
    QVERIFY (!active ("Q65", false, true));
    QVERIFY (!active ("FT8", true, true));
    QVERIFY (!active ("JT4", true, true));
  }

  void eme_only_with_moon_delay ()
  {
    using nbm::emedt::moonDelay;
    QVERIFY (moonDelay (true, 2.5));
    QVERIFY (moonDelay (true, 1.4));         // orologio indietro di ~1 s
    QVERIFY (moonDelay (true, 3.6));
    QVERIFY (!moonDelay (true, 0.1));        // DK5EW, 25/12, QSO in tropo: niente
    QVERIFY (!moonDelay (true, 0.2));
    QVERIFY (!moonDelay (true, -0.4));
    QVERIFY (!moonDelay (true, 4.9));        // non e' il ritardo della Luna
    QVERIFY (!moonDelay (false, 2.5));       // senza «Decode after EME delay» niente
    QVERIFY (!moonDelay (true, std::numeric_limits<double>::quiet_NaN ()));
  }

  // voce 558 (DK5EW, 20/12, JT65B EME): righe vere; col 22 = messaggio
  void sync_only_lines ()
  {
    using nbm::emedt::syncOnly;
    auto const msg = [] (char const * line) {return QString {line}.mid (22);};
    QVERIFY (syncOnly ("JT65", msg ("1747 -30  4.9 1606 ##")));
    QVERIFY (syncOnly ("JT65", msg ("1739 -30  2.6 1612 #*   ")));
    QVERIFY (!syncOnly ("JT65", msg ("1734 -26  1.9 1327 #  RRR")));          // messaggi abbreviati: decodifiche vere
    QVERIFY (!syncOnly ("JT65", msg ("1742 -22  2.5 1319 ## F1TTN TM3OA JN23 OOO")));
    QVERIFY (!syncOnly ("Q65", QString {}));
    QVERIFY (!syncOnly ("FT8", QString {}));
  }
};

QTEST_GUILESS_MAIN (TestNbmEmeDt)
#include "test_nbm_eme_dt.moc"
