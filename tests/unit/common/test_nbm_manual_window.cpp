// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (23/12, voce 708, IC8TEM: «il manuale ... in una finestra popup con la riga di ricerca del testo»): la
// finestra vera del manuale (widgets/NbmManualWindow.cpp), senza schermo: si apre, cerca, apre un risultato, si chiude.
#include <QElapsedTimer>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QMenuBar>
#include <QPointer>
#include <QPushButton>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextFrame>
#include <QTextTable>
#include <QTreeWidget>
#include <QtTest>

#include <cmath>

#ifdef Q_OS_WIN
#include <windows.h>
#include <psapi.h>
#endif

#include "widgets/NbmManualSearch.hpp"
#include "widgets/NbmManualWindow.hpp"
#include "widgets/NbmTheme.hpp"

namespace
{
  // memoria del solo programma, in KB (0 dove non si sa leggere)
  long memoryKb ()
  {
#ifdef Q_OS_WIN
    PROCESS_MEMORY_COUNTERS_EX m;
    if (K32GetProcessMemoryInfo (GetCurrentProcess (), reinterpret_cast<PROCESS_MEMORY_COUNTERS *> (&m), sizeof m))
      return long (m.PrivateUsage / 1024);
#endif
    return 0;
  }

  double luminance (QColor const& c)
  {
    auto f = [] (double v) {return v <= 0.03928 ? v / 12.92 : std::pow ((v + 0.055) / 1.055, 2.4);};
    return 0.2126 * f (c.redF ()) + 0.7152 * f (c.greenF ()) + 0.0722 * f (c.blueF ());
  }
  double contrast (QColor const& a, QColor const& b)
  {
    double const x = luminance (a), y = luminance (b);
    return (std::max (x, y) + 0.05) / (std::min (x, y) + 0.05);
  }

  struct Guide
  {
    QMainWindow main;
    QPointer<nbm::ManualWindow> win;
    QLineEdit * search {nullptr};
    QTextBrowser * text {nullptr};
    QListWidget * results {nullptr};
    QFrame * popup {nullptr};
    QTreeWidget * tree {nullptr};

    explicit Guide (QSize size = {1000, 720})
    {
      auto * root = main.menuBar ()->addMenu (QString::fromUtf8 ("☰ Menu"));
      auto * help = root->addMenu ("&Aiuto");
      auto * manual = help->addAction (QString::fromUtf8 ("Manuale NBMODES…\tF1"));
      root->addAction (manual);
      win = new nbm::ManualWindow {"it_IT", &main};
      win->resize (size);
      win->show ();
      search = win->findChild<QLineEdit *> ();
      text = win->findChild<QTextBrowser *> ();
      results = win->findChild<QListWidget *> ();
      popup = win->findChild<QFrame *> ("nbmManualResults");
      tree = win->findChild<QTreeWidget *> ();
    }
    ~Guide () {delete win;}

    // indice pronto: si riempie l'elenco dei capitoli
    bool ready () {return QTest::qWaitFor ([this] {return tree->topLevelItemCount () > 0;}, 30000);}

    // come l'operatore: scrive e preme Invio
    void find (QString const& what)
    {
      search->setFocus ();
      search->clear ();
      QTest::keyClicks (search, what);
      QTest::keyClick (search, Qt::Key_Return);
      QCoreApplication::processEvents ();
      QTest::qWait (20);
    }

    QStringList lit () const
    {
      QStringList out;
      for (auto const& s : text->extraSelections ()) out << s.cursor.selectedText ();
      return out;
    }

    bool visible (QTextCursor const& c) const
    {
      auto const r = text->cursorRect (c);
      return r.bottom () > 0 && r.top () < text->viewport ()->height ();
    }

    QPushButton * button (QString const& label) const
    {
      for (auto * b : win->findChildren<QPushButton *> ()) if (b->text () == label) return b;
      return nullptr;
    }
  };
}

class TestNbmManualWindow : public QObject
{
  Q_OBJECT

private slots:
  // la prima apertura, prima di tutto: tempi e memoria per i PC vecchi
  void opensAndCloses ()
  {
    long const before = memoryKb ();
    QElapsedTimer t;
    t.start ();
    auto * g = new Guide;
    QCoreApplication::processEvents ();
    auto const shown = t.elapsed ();
    QVERIFY (g->win->isVisible ());
    QVERIFY (g->search && g->text && g->results && g->popup && g->tree);
    QVERIFY (g->ready ());
    auto const indexed = t.elapsed ();
    // il testo si impagina a pezzi: fino in fondo
    g->text->verticalScrollBar ()->setValue (g->text->verticalScrollBar ()->maximum ());
    (void) g->text->document ()->size ();
    auto const laidOut = t.elapsed ();
    long const open = memoryKb ();
    QTRY_COMPARE (g->search->hasFocus () || !g->win->isActiveWindow (), true);
    // Esc chiude la finestra, e la finestra se ne va dalla memoria
    QTest::keyClick (g->win.data (), Qt::Key_Escape);
    QTRY_VERIFY (g->win.isNull ());
    delete g;
    QCoreApplication::processEvents ();
    long const closed = memoryKb ();
    // seconda apertura: l'indice c'e' gia'
    t.restart ();
    Guide again;
    QVERIFY (again.ready ());
    qInfo ("a video in %lld ms, indice pronto a %lld ms, impaginato a %lld ms, riapertura %lld ms; memoria: +%ld KB aperta, +%ld KB dopo la chiusura",
           shown, indexed, laidOut, t.elapsed (), open - before, closed - before);
  }

  // tutto quello che c'e' nell'HTML (e quindi nel PDF) arriva nella finestra: parole, titoli, immagini, collegamenti
  void everythingIsShown ()
  {
    Guide g;
    QVERIFY (g.ready ());
    for (auto const& doc : {QString {"manual_it.html"}, QString {"manual_wp-it.html"}, QString {"manual_ic7610-it.html"}})
      {
        g.text->setSource (QUrl {"qrc:/manual/" + doc});
        QFile f {":/manual/" + doc};
        QVERIFY (f.open (QIODevice::ReadOnly));
        auto const html = QString::fromUtf8 (f.readAll ());
        QSet<QString> shown;
        for (auto const& w : nbm::manualSearch::words (g.text->toPlainText ())) shown << w;
        int missing = 0;
        QSet<QString> anchors;
        for (auto b = g.text->document ()->begin (); b.isValid (); b = b.next ())
          for (auto it = b.begin (); !it.atEnd (); ++it)
            {
              auto const f2 = it.fragment ().charFormat ();
              for (auto const& a : f2.anchorNames ()) anchors << a;
              if (f2.isImageFormat ())
                QVERIFY2 (!g.text->loadResource (QTextDocument::ImageResource, g.text->source ().resolved (QUrl {f2.toImageFormat ().name ()})).isNull (),
                          qPrintable (f2.toImageFormat ().name ()));
            }
        for (auto const& s : nbm::manualSearch::parseHtml (html, 0))
          {
            QVERIFY2 (anchors.contains (s.anchor), qPrintable (s.anchor));
            for (auto const& b : s.blocks)
              for (auto const& w : nbm::manualSearch::words (b)) if (!shown.contains (w)) {++missing; qWarning () << w;}
          }
        QCOMPARE (missing, 0);
        // i collegamenti dentro il documento arrivano a un'ancora
        QRegularExpression const link {"href=\"#([^\"]+)\""};
        auto it = link.globalMatch (html);
        while (it.hasNext ())
          {
            auto const a = it.next ().captured (1);
            QVERIFY2 (anchors.contains (a), qPrintable (a));
          }
      }
  }

  void findsLikeAnOperator_data ()
  {
    QTest::addColumn<QString> ("query");
    QTest::addColumn<QString> ("lit");      // il primo testo acceso, senza accenti ne' maiuscole
    QTest::newRow ("una parola") << "orologio" << "orologio";
    QTest::newRow ("maiuscole") << "OROLOGIO" << "orologio";
    QTest::newRow ("un tasto") << "Alt+C" << "alt c";
    QTest::newRow ("una frequenza") << "14.074" << "14 074";
    QTest::newRow ("apostrofo") << "l'orologio" << "l orologio";
    QTest::newRow ("accento") << QString::fromUtf8 ("più basso") << "piu basso";
    QTest::newRow ("senza accento") << "piu basso" << "piu basso";
    QTest::newRow ("nominativo") << "IC8TEM" << "ic8tem";
    QTest::newRow ("frase del PDF") << QString::fromUtf8 ("Le scorciatoie fanno risparmiare tempo soprattutto durante un pile-up.")
                                    << "le scorciatoie fanno risparmiare tempo soprattutto durante un pile up";
  }

  void findsLikeAnOperator ()
  {
    QFETCH (QString, query);
    QFETCH (QString, lit);
    Guide g;
    QVERIFY (g.ready ());
    g.search->setFocus ();
    g.search->insert (query);   // incollata: keyClicks sa battere solo l'ASCII
    QTRY_VERIFY (!g.popup->isHidden ());
    QTRY_VERIFY (g.results->count () > 0 && (g.results->item (0)->flags () & Qt::ItemIsEnabled));
    QTest::keyClick (g.search, Qt::Key_Return);
    QVERIFY (g.popup->isHidden ());
    QTRY_VERIFY (!g.lit ().isEmpty ());
    auto const first = nbm::manualSearch::words (g.lit ().first ()).join (' ');
    QVERIFY2 (first == lit, qPrintable (g.lit ().join ('|').left (300)));
    QVERIFY (g.visible (g.text->extraSelections ().first ().cursor));
  }

  // frecce, Esc, ▲ ▼
  void keysAndArrows ()
  {
    Guide g;
    QVERIFY (g.ready ());
    g.search->setFocus ();
    QTest::keyClicks (g.search, "orologio");
    QTRY_VERIFY (g.results->count () > 2);
    int const row = g.results->currentRow ();
    QTest::keyClick (g.search, Qt::Key_Down);
    QCOMPARE (g.results->currentRow (), row + 1);
    QTest::keyClick (g.search, Qt::Key_Up);
    QCOMPARE (g.results->currentRow (), row);
    QTest::keyClick (g.win.data (), Qt::Key_Escape);   // il primo Esc chiude solo l'elenco
    QVERIFY (g.popup->isHidden ());
    QVERIFY (g.win && g.win->isVisible ());

    g.find ("orologio");   // qui l'elenco si riapre, Invio apre
    if (!g.popup->isHidden ()) QTest::keyClick (g.search, Qt::Key_Return);
    QTRY_VERIFY (g.lit ().size () > 0);
    auto * down = g.button (QString::fromUtf8 ("▼"));
    auto * up = g.button (QString::fromUtf8 ("▲"));
    QVERIFY (down && up);
    down->click ();
    QCOMPARE (g.text->textCursor ().selectedText (), g.lit ().first ());

    // un'altra ricerca, senza Invio: ▼ cerca le parole nuove, non quelle di prima, e la tendina si toglie
    g.search->clear ();
    QTest::keyClicks (g.search, "waterfall");
    QTRY_VERIFY (!g.popup->isHidden ());
    down->click ();
    QVERIFY (g.popup->isHidden ());
    auto const hit = g.text->textCursor ();
    QVERIFY (nbm::manualSearch::Index::wordMatches (hit.selectedText (), {nbm::manualSearch::stem ("waterfall"), nbm::manualSearch::stem ("cascata")}));
    QVERIFY (g.visible (hit));
    down->click ();
    QVERIFY (g.text->textCursor ().position () != hit.position ());
    up->click ();
    QCOMPARE (g.text->textCursor ().position (), hit.position ());

    // quello che non c'e' si dice
    g.search->clear ();
    QTest::keyClicks (g.search, "zzzqqq");
    down->click ();
    bool told = false;
    for (auto * l : g.win->findChildren<QLabel *> ()) told = told || (l->isVisible () && l->text ().contains ("zzzqqq"));
    QVERIFY (told);
  }

  // il manuale sta in due posti di ☰: un risultato solo, senza il nome del tasto
  void oneMenuResult ()
  {
    Guide g;
    QVERIFY (g.ready ());
    g.search->setFocus ();
    QTest::keyClicks (g.search, "manuale nbmodes");
    QTRY_VERIFY (g.results->count () > 1);
    int menus = 0;
    for (int i = 0; i < g.results->count (); ++i)
      {
        auto const title = g.results->item (i)->data (Qt::UserRole + 1).toString ();
        if (!title.startsWith (QString::fromUtf8 ("☰"))) continue;
        ++menus;
        QVERIFY2 (title.endsWith (QString::fromUtf8 ("Manuale NBMODES…")), qPrintable (title));
      }
    QCOMPARE (menus, 1);
  }

  // dal manuale al manuale del W&P e ritorno
  void theOtherManual ()
  {
    Guide g;
    QVERIFY (g.ready ());
    auto * wp = g.button ("Wait and Pounce");
    QVERIFY (wp && wp->isVisible ());
    wp->click ();
    QVERIFY (g.text->source ().toString ().endsWith ("manual_wp-it.html"));
    QVERIFY (g.tree->topLevelItemCount () > 0);
    g.text->backward ();
    QVERIFY (g.text->source ().toString ().endsWith ("manual_it.html"));
  }

  // voce 826: la scheda dell'IC-7610 ha la sua pillola
  void theIc7610Sheet ()
  {
    Guide g;
    QVERIFY (g.ready ());
    auto * sheet = g.button ("IC-7610 SDR");
    QVERIFY (sheet && sheet->isVisible ());
    sheet->click ();
    QVERIFY (g.text->source ().toString ().endsWith ("manual_ic7610-it.html"));
    QVERIFY (g.tree->topLevelItemCount () > 5);
  }

  void smallScreen ()
  {
    Guide g {{1024, 700}};
    QVERIFY (g.ready ());
    QVERIFY2 (g.win->minimumSizeHint ().width () <= 800 && g.win->minimumSizeHint ().height () <= 600,
              qPrintable (QString {"%1x%2"}.arg (g.win->minimumSizeHint ().width ()).arg (g.win->minimumSizeHint ().height ())));
    g.search->setFocus ();
    QTest::keyClicks (g.search, "radio");
    QTRY_VERIFY (g.results->count () > 3);
    QVERIFY (g.win->rect ().contains (g.popup->geometry ()));
    QVERIFY (g.popup->height () > 150);
  }

  // in ogni tema ogni parola si legge: contrasto almeno 3 fra il testo e il suo fondo
  void readableInEveryTheme_data ()
  {
    QTest::addColumn<QString> ("theme");
    for (auto const& t : nbm::themeNames ()) QTest::newRow (qPrintable (t)) << t;
  }

  void readableInEveryTheme ()
  {
    QFETCH (QString, theme);
    qApp->setStyleSheet (nbm::themeStyleSheet (theme));
    {
      Guide g {{1024, 768}};
      QVERIFY (g.ready ());
      auto const base = g.text->palette ().color (QPalette::Base);
      auto const ink = g.text->palette ().color (QPalette::Text);
      double worst = 99.;
      QString where;
      for (auto b = g.text->document ()->begin (); b.isValid (); b = b.next ())
        {
          QColor bg = base;
          QTextCursor c {b};
          if (auto * table = c.currentTable ())
            {
              auto const cell = table->cellAt (c).format ().background ();
              if (cell.style () != Qt::NoBrush) bg = cell.color ();
            }
          if (b.blockFormat ().background ().style () != Qt::NoBrush) bg = b.blockFormat ().background ().color ();
          for (auto it = b.begin (); !it.atEnd (); ++it)
            {
              auto const f = it.fragment ().charFormat ();
              auto const fore = f.foreground ().style () != Qt::NoBrush ? f.foreground ().color () : ink;
              auto const back = f.background ().style () != Qt::NoBrush ? f.background ().color () : bg;
              auto const k = contrast (fore, back);
              if (k < worst) {worst = k; where = it.fragment ().text ().left (60) + ' ' + fore.name () + " su " + back.name ();}
            }
        }
      qInfo () << theme << "contrasto piu' basso" << worst << where;
      QVERIFY2 (worst >= 3., qPrintable (where));
    }
    qApp->setStyleSheet ({});
  }
};

QTEST_MAIN (TestNbmManualWindow)
#include "test_nbm_manual_window.moc"
