// IC8TEM-Claude (16/12, voci 405 e 420): nbm::shown e la scheda dei comandi nascosta dalla vista compatta o JTDX
#include <QtTest>
#include <QCheckBox>
#include <QVBoxLayout>
#include <QWidget>

#include "widgets/NbmShown.hpp"

class TestNbmShown : public QObject
{
  Q_OBJECT
private:
  // finestra > scheda > pagina > casella, come cbAutoSeq dentro QSO_controls_widget dentro la scheda dei comandi
  struct Tree
  {
    QWidget window;
    QWidget * card;
    QWidget * page;
    QCheckBox * box;
    Tree ()
    {
      card = new QWidget {&window};
      page = new QWidget {card};
      box = new QCheckBox {page};
      new QVBoxLayout {&window};
      window.layout ()->addWidget (card);
      window.show ();
    }
  };
private Q_SLOTS:
  void visibleEverywhere ()
  {
    Tree t;
    QVERIFY (nbm::shown (t.box));
  }
  void cardHiddenByViewStillCounts ()   // vista compatta / JTDX: Auto Seq deve funzionare
  {
    Tree t;
    t.card->setProperty ("nbmHiddenByView", true);
    t.card->hide ();
    QVERIFY (nbm::shown (t.box));
  }
  void cardHiddenForSwlDoesNot ()       // vista SWL: la scheda nascosta spegne la logica
  {
    Tree t;
    t.card->setProperty ("nbmHiddenByView", false);
    t.card->hide ();
    QVERIFY (!nbm::shown (t.box));
  }
  void controlHiddenForModeDoesNot ()   // modo senza Auto Seq: conta anche dentro la vista
  {
    Tree t;
    t.card->setProperty ("nbmHiddenByView", true);
    t.card->hide ();
    t.box->hide ();
    QVERIFY (!nbm::shown (t.box));
  }
  void pageHiddenInsideViewCardDoesNot ()   // pagina del modo (Coda Fox, WSPR) nascosta dentro la scheda
  {
    Tree t;
    t.card->setProperty ("nbmHiddenByView", true);
    t.card->hide ();
    t.page->hide ();
    QVERIFY (!nbm::shown (t.box));
  }
  void flagOnControlItselfIgnored ()    // la proprieta' vale per i contenitori, non per il controllo nascosto
  {
    Tree t;
    t.box->setProperty ("nbmHiddenByView", true);
    t.box->hide ();
    QVERIFY (!nbm::shown (t.box));
  }
  void closedWindowDoesNotMatter ()     // finestra «Altri comandi» chiusa: il controllo vale ancora
  {
    Tree t;
    t.window.hide ();
    QVERIFY (nbm::shown (t.box));
  }
};

QTEST_MAIN (TestNbmShown)
#include "test_nbm_shown.moc"
