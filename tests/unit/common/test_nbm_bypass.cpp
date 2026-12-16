// IC8TEM-Claude (16/12, voce 399): Bypass non sta mai acceso insieme a «Filtri» o a CQ/73, e i pulsanti «Bypass»
// delle viste seguono la casella
#include <QCheckBox>
#include <QToolButton>
#include <QtTest/QtTest>

#include "widgets/NbmBypass.hpp"

class TestNbmBypass : public QObject
{
  Q_OBJECT

private slots:
  void bypass_switches_filters_off ()
  {
    QCheckBox bypass, filters, cq;
    nbm::bypass::exclusive (&bypass, {&filters, &cq});
    filters.setChecked (true);
    cq.setChecked (true);
    QVERIFY (filters.isChecked () && cq.isChecked ());   // fra loro restano liberi
    bypass.setChecked (true);
    QVERIFY (bypass.isChecked ());
    QVERIFY (!filters.isChecked ());
    QVERIFY (!cq.isChecked ());
    bypass.setChecked (false);
    QVERIFY (!filters.isChecked ());                     // spegnere Bypass non riaccende niente
    QVERIFY (!cq.isChecked ());
  }

  void a_filter_switches_bypass_off ()
  {
    QCheckBox bypass, filters, cq;
    nbm::bypass::exclusive (&bypass, {&filters, &cq});
    bypass.setChecked (true);
    filters.setChecked (true);
    QVERIFY (filters.isChecked () && !bypass.isChecked ());
    bypass.setChecked (true);
    cq.setChecked (true);
    QVERIFY (cq.isChecked () && !bypass.isChecked () && !filters.isChecked ());
  }

  void bypass_wins_at_start ()
  {
    QCheckBox bypass, filters, cq;
    bypass.setChecked (true);
    filters.setChecked (true);
    cq.setChecked (true);
    int off = 0;
    connect (&filters, &QCheckBox::toggled, this, [&off] (bool on) {if (!on) ++off;});   // la casella salva e registra
    nbm::bypass::exclusive (&bypass, {&filters, &cq, nullptr});
    QVERIFY (bypass.isChecked () && !filters.isChecked () && !cq.isChecked ());
    QCOMPARE (off, 1);
  }

  void buttons_follow_the_box ()
  {
    QCheckBox box, filters;
    box.setChecked (true);
    QToolButton header, other;
    nbm::bypass::mirror (&header, &box);
    nbm::bypass::mirror (&other, &box);
    nbm::bypass::exclusive (&box, {&filters});
    QVERIFY (header.isCheckable () && header.isChecked () && other.isChecked ());
    header.click ();
    QVERIFY (!box.isChecked () && !other.isChecked ());
    filters.setChecked (true);
    other.click ();
    QVERIFY (box.isChecked () && header.isChecked () && !filters.isChecked ());
    filters.setChecked (true);
    QVERIFY (!header.isChecked () && !other.isChecked () && !box.isChecked ());
  }
};

QTEST_MAIN (TestNbmBypass)
#include "test_nbm_bypass.moc"
