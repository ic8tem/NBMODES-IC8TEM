// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (24/12, voce 740): regole delle viste sugli schermi piccoli (widgets/NbmSmallMore.hpp)
#include <QtTest>
#include "widgets/NbmSmallMore.hpp"

class TestNbmSmallMore : public QObject
{
  Q_OBJECT
private slots:
  // idea A: righe Modo e Banda
  void rows ()
  {
    using nbm::headerfit::rows::Choice;
    using nbm::smallmore::rowsShown;
    QVERIFY (!rowsShown (Choice::Automatic, 1366, true));    // schermo piccolo: tendine nella barra blu
    QVERIFY (!rowsShown (Choice::Automatic, 1024, true));
    QVERIFY (rowsShown (Choice::Automatic, 1366, false));    // schermo grande, o voce del menu spenta: come prima
    QVERIFY (!rowsShown (Choice::Automatic, 1024, false));
    QVERIFY (rowsShown (Choice::Show, 1024, true));          // la scelta a mano vince sempre
    QVERIFY (!rowsShown (Choice::Hide, 1920, false));
  }

  // idea C: scheda Multi Answer chiusa finche' non serve, e colonna destra con lo spazio che la banda non usa
  void maCard ()
  {
    using nbm::smallmore::maCardWanted;
    QVERIFY (!maCardWanted (true, false, false, true));   // mai scelta e Multi Answer spenta: chiusa
    QVERIFY (maCardWanted (true, false, true, true));     // Multi Answer accesa: si apre
    QVERIFY (maCardWanted (true, true, false, true));     // mostrata a mano: resta
    QVERIFY (!maCardWanted (false, true, true, true));    // nascosta a mano: resta nascosta
    QVERIFY (maCardWanted (true, false, false, false));   // schermo grande: come prima
  }

  void extraRows ()
  {
    using nbm::smallmore::extraRows;
    QCOMPARE (extraRows (-30, 14.), 0);
    QCOMPARE (extraRows (60, 14.), 4);
    QCOMPARE (extraRows (400, 14.), 6);
  }

  // voce 863: Ctrl e rotella, Ctrl+0
  void decodeZoom ()
  {
    using nbm::smallmore::decodeZoom;
    QCOMPARE (decodeZoom (10, 0, 1), 1);
    QCOMPARE (decodeZoom (10, 3, -1), 2);
    QCOMPARE (decodeZoom (10, 5, 0), 0);          // Ctrl+0: come nelle Impostazioni
    QCOMPARE (decodeZoom (10, -4, -1), -4);       // mai sotto 6 pt
    QCOMPARE (decodeZoom (10, 30, 1), 30);        // ne' sopra 40
    QCOMPARE (decodeZoom (4, 0, -1), 0);          // scelto cosi' nelle Impostazioni: non lo cambia
    QCOMPARE (decodeZoom (30, 25, 0, true), 10);  // salvato con un carattere piu' piccolo
  }

  // idea D: righe piu' fitte
  void tightLine ()
  {
    using nbm::smallmore::tightLine;
    QCOMPARE (tightLine (16), 14);
    QCOMPARE (tightLine (24), 21);
    QCOMPARE (tightLine (14), 14);   // gia' fitta: uguale
    QCOMPARE (tightLine (12), 12);   // mai piu' alta di prima
  }
};

QTEST_APPLESS_MAIN (TestNbmSmallMore)
#include "test_nbm_small_more.moc"
