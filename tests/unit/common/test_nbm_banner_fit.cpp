// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 89): riquadro rosso degli errori (nbm::BannerLabel, widgets/NbmBannerFit.hpp).
// Prova che:
//  - la classe della 1.6.0 (copiata qui com'era) si ridisegna senza fine a riposo: heightForWidth su testo
//    ricco chiede un nuovo disegno a ogni disegno (il consumo di CPU misurato nella 1.6.0);
//  - la classe nuova si ferma dopo pochi disegni;
//  - per ogni larghezza e testo l'altezza finale e' identica a quella della 1.6.0 al primo adattamento;
//  - (voce 60) l'altezza scende anche quando il riquadro si allarga o il testo si accorcia: la 1.6.0 restava
//    alta, perche' QLabel::heightForWidth non scende sotto il minimo messo da setFixedHeight.
#include <QtTest>
#include <QApplication>
#include <QElapsedTimer>
#include <QVBoxLayout>
#include <QWidget>

#include "widgets/NbmBannerFit.hpp"

namespace
{
  // la classe della 1.6.0 (mainwindow_nbmlayout.cpp, voce 60), solo per il confronto
  class OldBannerLabel : public QLabel
  {
  public:
    using QLabel::QLabel;
    bool hasHeightForWidth () const override {return false;}
  protected:
    void paintEvent (QPaintEvent * e) override
    {
      QLabel::paintEvent (e);
      int const h = heightForWidth (width ());
      if (h > 0 && (h != minimumHeight () || h != maximumHeight ()))
        QTimer::singleShot (0, this, [this] {
            int const hh = heightForWidth (width ());
            if (hh > 0 && (hh != minimumHeight () || hh != maximumHeight ())) setFixedHeight (hh);
          });
    }
  };

  template<typename Base>
  class Counting final : public Base
  {
  public:
    using Base::Base;
    int paints {0};
  protected:
    void paintEvent (QPaintEvent * e) override {++paints; Base::paintEvent (e);}
  };

  QString const kText1 = QStringLiteral (
    "<b>Scheda audio</b>: nessun ingresso audio. Controlla Impostazioni › Audio, il cavo e il volume della "
    "registrazione di Windows; <a href=\"settings\">apri le Impostazioni</a> oppure chiudi questo riquadro.");
  QString const kText2 = QStringLiteral ("<b>CAT</b>: la radio non risponde sulla COM3. <a href=\"catsearch\">Cerca</a>");

  void spin (int ms)
  {
    QElapsedTimer t;
    t.start ();
    while (t.elapsed () < ms) QCoreApplication::processEvents (QEventLoop::AllEvents, 5);
  }

  struct Pair
  {
    QWidget col;
    Counting<OldBannerLabel> * oldB;
    Counting<nbm::BannerLabel> * newB;
    explicit Pair (int width, QString const& text = kText1)
    {
      auto * lay = new QVBoxLayout {&col};
      oldB = new Counting<OldBannerLabel> {&col};
      newB = new Counting<nbm::BannerLabel> {&col};
      for (QLabel * b : {static_cast<QLabel *> (oldB), static_cast<QLabel *> (newB)})
        {
          b->setObjectName ("nbmErrorBanner");
          b->setStyleSheet ("QLabel#nbmErrorBanner { border: 1px solid #E05050; padding: 6px 10px; font-weight: 600; }");
          b->setWordWrap (true);
          b->setTextFormat (Qt::RichText);
          b->setText (text);
          lay->addWidget (b);
        }
      lay->addStretch (1);
      col.setFixedWidth (width);
      col.resize (width, 700);
      col.show ();
    }
  };
}

class TestNbmBannerFit : public QObject
{
  Q_OBJECT
private slots:
  void oldClassRepaintsForever ()
  {
    Pair p {300};
    spin (400);   // assestamento
    int const o0 = p.oldB->paints, n0 = p.newB->paints;
    spin (600);   // riposo: nessun cambio
    int const oldIdle = p.oldB->paints - o0, newIdle = p.newB->paints - n0;
    qInfo ("a riposo in 600 ms: 1.6.0 %d disegni, nuova %d", oldIdle, newIdle);
    QVERIFY2 (oldIdle > 50, "la classe della 1.6.0 doveva ridisegnarsi di continuo");
    QVERIFY2 (newIdle <= 2, "la classe nuova doveva restare ferma");
  }

  void sameHeightAsBefore_data ()
  {
    QTest::addColumn<int> ("width");
    QTest::addColumn<QString> ("text");
    for (int w : {140, 220, 300, 470, 800})
      {
        QTest::newRow (qPrintable (QStringLiteral ("lungo %1").arg (w))) << w << kText1;
        QTest::newRow (qPrintable (QStringLiteral ("corto %1").arg (w))) << w << kText2;
      }
  }
  void sameHeightAsBefore ()
  {
    QFETCH (int, width);
    QFETCH (QString, text);
    // riferimento: la 1.6.0 creata gia' con questo testo (primo adattamento, senza minimo: altezza giusta)
    Pair ref {width, text};
    spin (250);
    // qui il testo cambia dopo l'adattamento al testo lungo (riquadro gia' visibile con un altro errore)
    Pair p {width};
    spin (150);
    p.oldB->setText (text);
    p.newB->setText (text);
    spin (250);
    QCOMPARE (p.newB->width (), ref.oldB->width ());
    QCOMPARE (p.newB->height (), ref.oldB->height ());
    QCOMPARE (p.newB->minimumHeight (), ref.oldB->minimumHeight ());
    QCOMPARE (p.newB->maximumHeight (), ref.oldB->maximumHeight ());
    if (text == kText2) QVERIFY2 (p.oldB->height () > ref.oldB->height (), "1.6.0: dal testo lungo al corto restava alta");
  }

  // voce 874: con piu' avvisi a turno il riquadro non cambia altezza; tornato uno solo, l'altezza vera
  void keepsTheTallest ()
  {
    Pair p {300};
    spin (150);
    int const tall = p.newB->height ();
    p.newB->setKeepTallest (true);
    spin (150);
    p.newB->setText (kText2);
    spin (150);
    QCOMPARE (p.newB->height (), tall);
    p.newB->setKeepTallest (false);
    spin (150);
    QVERIFY (p.newB->height () < tall);
  }

  void followsWidthAndStyleChanges ()
  {
    Pair p {400};
    spin (200);
    p.col.setFixedWidth (180);   // colonna piu' stretta: piu' righe
    spin (250);
    QCOMPARE (p.newB->height (), p.oldB->height ());
    QVERIFY (p.newB->height () == p.newB->heightForWidth (p.newB->width ()));
    for (QLabel * b : {static_cast<QLabel *> (p.oldB), static_cast<QLabel *> (p.newB)})
      b->setStyleSheet ("QLabel#nbmErrorBanner { padding: 14px 24px; font-weight: 600; }");   // tema diverso
    spin (250);
    QCOMPARE (p.newB->height (), p.oldB->height ());
    QVERIFY (p.newB->height () == p.newB->heightForWidth (p.newB->width ()));
  }

  // segnalazione della voce 60: compatta allargata (950 -> 1500 px) e ristretta di nuovo. L'altezza giusta
  // e' quella di un riquadro creato gia' a quella larghezza. La 1.6.0 restava alta come da stretto, perche'
  // QLabel::heightForWidth non scende sotto il minimo messo da setFixedHeight; la classe nuova segue la larghezza.
  void followsWideAndNarrow ()
  {
    int narrowH = 0, wideH = 0;
    {
      Pair n {470};
      spin (250);
      narrowH = n.newB->height ();
      QCOMPARE (n.oldB->height (), narrowH);
    }
    {
      Pair w {1480};
      spin (250);
      wideH = w.newB->height ();
      QCOMPARE (w.oldB->height (), wideH);
    }
    QVERIFY2 (wideH < narrowH, "largo doveva avere meno righe di stretto");
    Pair p {470};
    spin (250);
    QCOMPARE (p.newB->height (), narrowH);
    for (int round = 0; round < 2; ++round)
      {
        p.col.setFixedWidth (1480);
        spin (250);
        QCOMPARE (p.newB->height (), wideH);                       // largo: altezza giusta
        QCOMPARE (p.newB->naturalHeightFor (p.newB->width ()), wideH);
        if (round == 0) QCOMPARE (p.oldB->height (), narrowH);     // 1.6.0: restava alta (il difetto)
        p.col.setFixedWidth (470);
        spin (250);
        QCOMPARE (p.newB->height (), narrowH);                     // stretto di nuovo: altezza giusta
      }
    qInfo ("altezza a 470 px: %d, a 1480 px: %d (1.6.0 dopo l'allargamento: %d)", narrowH, wideH, p.oldB->height ());
  }
};

QTEST_MAIN (TestNbmBannerFit)
#include "test_nbm_banner_fit.moc"
