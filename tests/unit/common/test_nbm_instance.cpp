// IC8TEM-Claude (6/12, IC8TEM: «finestra minimale»): nome e colore dell'istanza per la vista compatta.
#include <QtTest>
#include "widgets/NbmInstance.hpp"

class TestNbmInstance : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void name_from_app_name ()
  {
    QCOMPARE (nbm::instance::nameFromAppName ("NBMODES"), QString {});
    QCOMPARE (nbm::instance::nameFromAppName ("NBMODES - IC-9700"), QString {"IC-9700"});
    QCOMPARE (nbm::instance::nameFromAppName ("NBMODES-COLLAUDO - K3 144"), QString {"K3 144"});
    QCOMPARE (nbm::instance::nameFromAppName ("NBMODES - test"), QString {"test"});
  }

  void color_is_stable_and_distinct ()
  {
    using nbm::instance::color;
    QCOMPARE (color ({}), QColor {"#1a73e8"});                     // istanza senza nome: blu
    QCOMPARE (color ("IC-9700"), color ("ic-9700"));               // maiuscole o minuscole: stesso colore
    QCOMPARE (color ("IC-9700"), color ("IC-9700"));
    QVERIFY (color ("IC-9700") != color ({}));                     // un'istanza con nome non e' mai blu
    QVERIFY (color ("IC-9700") != color ("K3"));                   // nomi tipici: colori diversi
    QVERIFY (color ("IC-9700") != color ("IC-7300"));
    QVERIFY (color ("K3") != color ("IC-7300"));
    QCOMPARE (color ("IC-9700", "#ff8800"), QColor {"#ff8800"});   // scelta dell'operatore
    QCOMPARE (color ("IC-9700", "nonsense"), color ("IC-9700"));   // scelta non valida: si ignora
  }
};

QTEST_GUILESS_MAIN (TestNbmInstance)
#include "test_nbm_instance.moc"
