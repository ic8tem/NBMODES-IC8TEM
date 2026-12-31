// IC8TEM-Claude (20/12, voce 548, IK0LYL sul Mac col monitor largo: «Attività di banda resta schiacciata sul lato sinistro
// e il separatore non la allarga»): decisioni pure della maniglia spinta contro il limite (widgets/NbmBandDrag.hpp)
#include <QtTest>
#include "widgets/NbmBandDrag.hpp"

using namespace nbm::banddrag;

class TestNbmBandDrag : public QObject
{
  Q_OBJECT

private slots:
  void limit ()
  {
    QVERIFY (atLimit (1190, 1190));        // colonna destra al minimo della scheda (schermata di IK0LYL)
    QVERIFY (atLimit (1194, 1190));        // entro 4 px
    QVERIFY (!atLimit (1195, 1190));
    QVERIFY (!atLimit (800, 0));           // minimo sconosciuto: mai
    QVERIFY (!atLimit (0, 500));
  }

  void shareFree ()
  {
    // trascinata lontano dal limite: la quota vera, come prima della voce 548
    QCOMPARE (share (400, 1000, 600), 285);
    QCOMPARE (share (0, 1000, 600), 0);
    QCOMPARE (share (400, 0, 600), 0);
    // al limite ma senza spinta vera (cursore tornato a sinistra): il gestore passa minimo 0 e resta la quota vera
    QCOMPARE (share (350, 1190, 0), 350 * 1000 / 1540);
  }

  void sharePushed ()
  {
    // IK0LYL: banda 350 px, colonna destra 1190 px ferma al minimo: un passo (1540/20 = 77 px) oltre
    int const s = share (350, 1190, 1190);
    QCOMPARE (s, (350 + 77) * 1000 / 1540);
    QVERIFY (s > 350 * 1000 / 1540);
    // passo minimo 40 px su divisori piccoli
    QCOMPARE (step (500), 40);
    QCOMPARE (share (200, 300, 300), (200 + 40) * 1000 / 500);
    // mai oltre kMaxShare: la colonna destra non sparisce
    QCOMPARE (share (980, 20, 20), kMaxShare);
  }

  void userBandPx ()
  {
    QCOMPARE (userBand (0, 1540), 0);      // nessuna spinta: graduatoria di sempre
    QCOMPARE (userBand (277, 1540), 426);
    QCOMPARE (userBand (1500, 1000), 1000);
    QVERIFY (!wantsMore (0, 340));
    QVERIFY (!wantsMore (340, 340));       // la scelta di sempre gia' la da'
    QVERIFY (wantsMore (426, 340));
  }

  // voce 819: le misure salvate dal divisore si leggono dai dati, qualunque sia la finestra all'avvio
  void savedState ()
  {
    auto state = [] (qint32 marker, QList<int> const& sizes) {
        QByteArray a;
        QDataStream out {&a, QIODevice::WriteOnly};
        out << marker << qint32 (1) << sizes << false << qint32 (6) << true << qint32 (1);
        return a;
      };
    QCOMPARE (savedSizes (state (0xff, {700, 500})), (QList<int> {700, 500}));
    QVERIFY (savedSizes (state (0xff, {700})).isEmpty ());
    QVERIFY (savedSizes (state (0xfe, {700, 500})).isEmpty ());
    QVERIFY (savedSizes (state (0xff, {700, 500}).left (14)).isEmpty ());
    QVERIFY (savedSizes ({}).isEmpty ());
  }
};

QTEST_GUILESS_MAIN (TestNbmBandDrag)
#include "test_nbm_band_drag.moc"
