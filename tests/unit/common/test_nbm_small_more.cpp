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
};

QTEST_APPLESS_MAIN (TestNbmSmallMore)
#include "test_nbm_small_more.moc"
