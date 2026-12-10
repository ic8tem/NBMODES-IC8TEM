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

  // IC8TEM-Claude (10/12, voce 118): striscia di 3 px sullo Spettro e icona della barra delle applicazioni
  void mark_only_for_named_instances ()
  {
    using nbm::instance::markColor;
    QVERIFY (!markColor ({}).isValid ());                               // senza nome: nessuna striscia
    QVERIFY (!markColor ({}, "#ff8800").isValid ());                    // nemmeno con un colore scelto
    QCOMPARE (markColor ("IC-9700"), nbm::instance::color ("IC-9700")); // con nome: il colore dell'istanza
    QCOMPARE (markColor ("IC-9700"), markColor ("IC-9700"));            // stabile
    QCOMPARE (markColor ("IC-9700", "#ff8800"), QColor {"#ff8800"});    // scelta di Vista › Colore dell'istanza…
    QVERIFY (markColor ("prova-a - test") != markColor ("prova-b - test")); // i due nomi delle foto
  }

  void marked_icon_has_the_color ()
  {
    QImage base {32, 32, QImage::Format_ARGB32};
    base.fill (QColor {"#202020"});
    QColor const c {"#d93025"};
    QImage const img = nbm::instance::markedIcon (base, c);
    QCOMPARE (img.size (), QSize (64, 64));
    QCOMPARE (QColor {img.pixel (48, 48)}.name (), c.name ());          // quadratino del colore dell'istanza
    QCOMPARE (QColor {img.pixel (4, 4)}.name (), QString {"#202020"});  // il resto e' l'icona di sempre
    QCOMPARE (QColor {img.pixel (35, 48)}.name (), QString {"#ffffff"}); // bordo bianco
    QCOMPARE (qAlpha (nbm::instance::markedIcon ({}, c).pixel (2, 2)), 0); // senza icona: trasparente
  }

  void taskbar_id ()
  {
    using nbm::instance::taskbarId;
    QCOMPARE (taskbarId ({}), QString {});                              // senza nome: gruppo di sempre
    QCOMPARE (taskbarId ("IC-9700"), QString {"IC8TEM.NBMODES.IC-9700"});
    QCOMPARE (taskbarId ("ic-9700"), taskbarId ("IC-9700"));            // come il colore
    QCOMPARE (taskbarId ("K3 144 - test"), QString {"IC8TEM.NBMODES.K3_144_-_TEST"}); // niente spazi
    QCOMPARE (taskbarId (QString {300, QChar {'a'}}).size (), 128);
  }
};

QTEST_GUILESS_MAIN (TestNbmInstance)
#include "test_nbm_instance.moc"
