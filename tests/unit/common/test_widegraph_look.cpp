// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 657). Felipe CE3SX: «Don't like green and red lines. Only on top please» e «Can I move hour band to the
// right side?». Linee RX e TX intere, solo in alto o nessuna; ora a sinistra, a destra o nessuna. La stessa scelta nel pulsante
// «Linee e ora», col clic destro sulla testata e in ☰ › Vista (stesse azioni), salvata subito e ritrovata al riavvio. Con le linee
// solo in alto non cambia altro: scala, etichette, segni della Multi Answer, finestre FTOL del Q65 (voce 564) e dei modi MS (648)
#include <QtTest>
#include <QCheckBox>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QLayout>
#include <QLocale>
#include <QMenu>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <functional>

#include "L10nLoader.hpp"
#include "Logger.hpp"
#include "commons.h"
#include "Decoder/decodedtext.h"
#include "widgets/widegraph.h"

namespace
{
  dec_data_t decoder_data {};
}
dec_data_t& dec_data = decoder_data;
QVector<QColor> g_ColorTbl;

class TestWideGraphLook final : public QObject
{
  Q_OBJECT

  QTemporaryDir directory_;
  int files_ {0};

  QString newFile () {return directory_.filePath (QStringLiteral ("%1.ini").arg (++files_));}

  static void open (WideGraph& w, QString const& mode)
  {
    w.setMode (mode);
    w.setPeriod (mode == QLatin1String ("Q65") ? 60. : 15., 6912);
    w.setTol (100);
    w.setRxFreq (1500);
    w.setTxFreq (1200);
    w.resize (1000, 500);
    w.show ();
    QCoreApplication::processEvents ();
  }

  static QImage plot (WideGraph& w)
  {
    auto * p = w.nbmPlotter ();
    QImage img {p->size (), QImage::Format_RGB32};
    p->render (&img);
    return img;
  }

  // la riga verticale piu' lunga di un colore: intera sulla cascata, corta (fino a 26 px) in alto, pochi px sulla scala. Le
  // finestre FTOL, trasparenti, velano appena il verde e il rosso
  static int longest (QImage const& img, QColor const& colour)
  {
    int best = 0;
    for (int x = 0; x < img.width (); ++x)
      for (int y = 0, run = 0; y < img.height (); ++y)
        {
          QRgb const p = img.pixel (x, y);
          bool const same = qAbs (qRed (p) - colour.red ()) < 45 && qAbs (qGreen (p) - colour.green ()) < 45 && qBlue (p) < 60;
          run = same ? run + 1 : 0;
          best = qMax (best, run);
        }
    return best;
  }

  static QAction * choice (WideGraph& w, char const * name) {return w.findChild<QAction *> (QLatin1String {name});}
  static bool choose (WideGraph& w, char const * name)
  {
    auto * a = choice (w, name);
    if (a) a->trigger ();
    QCoreApplication::processEvents ();
    return a;
  }

private Q_SLOTS:
  void initTestCase ()
  {
    Logger::disable ();
    qRegisterMetaTypeStreamOperators<WFPalette::Colours> ("WFPalette::Colours");
    QVERIFY (directory_.isValid ());
  }

  void onlyTheBarsChange_data ()
  {
    QTest::addColumn<QString> ("mode");
    QTest::newRow ("FT8 con la Multi Answer") << "FT8";
    QTest::newRow ("Q65 con le finestre del Pile-up") << "Q65";
    QTest::newRow ("JT65") << "JT65";
  }

  void onlyTheBarsChange ()
  {
    QFETCH (QString, mode);
    QSettings settings {newFile (), QSettings::IniFormat};
    settings.setValue ("WideGraph/WaterfallPalette", "Digipan");
    WideGraph w {&settings};
    open (w, mode);
    CPlotter::NbmMark mark;
    mark.hz = 800;
    mark.text = QStringLiteral ("OK1ABC");
    mark.color = QColor {200, 120, 20};
    if (mode == QLatin1String ("FT8")) w.setNbmMarks ({mark});
    if (mode == QLatin1String ("Q65")) w.setNbmQ65Windows ({700}, 60, QStringLiteral ("FTOL"));
    auto const before = plot (w);
    QVERIFY2 (longest (before, Qt::green) > 100 && longest (before, Qt::red) > 100, "di serie le linee sono intere, come sempre");
    QVERIFY2 (choose (w, "nbmActWfLinesTop"), "manca la scelta «solo in alto»");
    auto const top = plot (w);
    for (auto const& colour : {QColor {Qt::green}, QColor {Qt::red}})
      QVERIFY2 (longest (top, colour) >= 20 && longest (top, colour) <= 30, qPrintable (QStringLiteral ("segno in alto di %1 px").arg (longest (top, colour))));
    QSet<int> columns;
    int first = before.height ();
    for (int y = 0; y < before.height (); ++y)
      for (int x = 0; x < before.width (); ++x)
        if (before.pixel (x, y) != top.pixel (x, y)) {columns << x; first = qMin (first, y);}
    QVERIFY2 (!columns.isEmpty () && columns.size () <= 4 && first > 20, qPrintable (QStringLiteral ("cambiano %1 colonne, dalla riga %2").arg (columns.size ()).arg (first)));
    QVERIFY (choose (w, "nbmActWfLinesNone"));
    QVERIFY2 (longest (plot (w), Qt::green) < 20 && longest (plot (w), Qt::red) < 20, "nessuna linea: restano i segni sulla scala");
    QVERIFY (choose (w, "nbmActWfLinesFull"));
    QCOMPARE (plot (w), before);
  }

  // IC8TEM-Claude (30/12, voce 848, IC8AIK): la scala, coi segni rosso e verde, sale sopra la cascata. I pixel sono gli stessi di prima,
  // spostati: prima la scala (30 px), poi cascata, spettro e linee. Spenta di serie, salvata subito e ritrovata al riavvio
  void scaleOnTop_data () {onlyTheBarsChange_data ();}

  void scaleOnTop ()
  {
    QFETCH (QString, mode);
    auto const file = newFile ();
    QImage top;
    CPlotter::NbmMark mark;
    mark.hz = 800;
    mark.text = QStringLiteral ("OK1ABC");
    mark.color = QColor {200, 120, 20};
    {
      QSettings settings {file, QSettings::IniFormat};
      settings.setValue ("WideGraph/WaterfallPalette", "Digipan");
      WideGraph w {&settings};
      open (w, mode);
      auto * p = w.nbmPlotter ();
      if (mode == QLatin1String ("FT8")) w.setNbmMarks ({mark});
      QVERIFY (choice (w, "nbmActWfScaleTop") && !choice (w, "nbmActWfScaleTop")->isChecked ());
      QVERIFY (w.nbmLookActions ().contains (choice (w, "nbmActWfScaleTop")));   // anche in ☰ › Vista
      QCOMPARE (p->waterfallTop (), 0);
      auto const before = plot (w);
      int const strip = p->callStripTop (), width = before.width (), rest = before.height () - 30;
      QVERIFY (choose (w, "nbmActWfScaleTop"));
      top = plot (w);
      QCOMPARE (top.copy (0, 0, width, 30), before.copy (0, rest, width, 30));      // la scala
      QCOMPARE (top.copy (0, 30, width, rest), before.copy (0, 0, width, rest));    // tutto il resto
      QCOMPARE (p->waterfallTop (), 30);
      QCOMPARE (p->callStripTop (), strip + 30);
      if (mode == QLatin1String ("FT8"))
        {
          int x = 0;                                               // la prima colonna del segno, sotto le etichette
          while (x < width && p->nbmMarkAt (x, 200) < 0) ++x;
          QVERIFY (x < width);
          QCOMPARE (p->nbmMarkAt (x, 10), -1);                     // sulla scala niente segni della Multi Answer
          QCOMPARE (p->nbmMarkAt (x, 40), 0);
          QCOMPARE (p->nbmMarkAt (x, before.height () - 2), 0);    // fino in fondo: sotto non c'e' piu' la scala
        }
      QCOMPARE (settings.value ("WideGraph/ScaleOnTop").toBool (), true);
      QVERIFY (choose (w, "nbmActWfScaleTop"));
      QCOMPARE (plot (w), before);
      QVERIFY (choose (w, "nbmActWfScaleTop"));
    }
    QSettings settings {file, QSettings::IniFormat};
    WideGraph w {&settings};
    open (w, mode);
    if (mode == QLatin1String ("FT8")) w.setNbmMarks ({mark});
    QVERIFY (choice (w, "nbmActWfScaleTop")->isChecked ());
    QCOMPARE (w.nbmPlotter ()->waterfallTop (), 30);
    QCOMPARE (plot (w), top);
  }

  // IC8TEM-Claude (23/12, voce 737, IC8TEM: «Sì, spente di serie»): nominativi sopra i segnali in FT8 e FT4
  void callsignsOffByDefaultAndSaved ()
  {
    auto const file = newFile ();
    DecodedText const line {"120000 -10  0.1 1000 ~  CQ K1ABC FN42"};
    {
      QSettings settings {file, QSettings::IniFormat};
      WideGraph w {&settings};
      open (w, QStringLiteral ("FT8"));
      QVERIFY (choice (w, "nbmActWfCalls") && !choice (w, "nbmActWfCalls")->isChecked ());
      QVERIFY (w.nbmLookActions ().contains (choice (w, "nbmActWfCalls")));   // anche in ☰ › Vista
      QVERIFY (!w.nbmDecodeCallsOn ());
      QVERIFY (choose (w, "nbmActWfCalls"));
      QCOMPARE (settings.value ("WideGraph/DecodeCalls").toBool (), true);
    }
    QSettings settings {file, QSettings::IniFormat};
    WideGraph w {&settings};
    open (w, QStringLiteral ("FT8"));
    auto const shown = [&w] {return w.nbmPlotter ()->shownCallLabels ();};
    QVERIFY (w.nbmDecodeCallsOn () && choice (w, "nbmActWfCalls")->isChecked ());
    w.setDialFreq (14.074);
    w.nbmDecodeCall (line, 15., "IC8TEM", false);
    QTRY_COMPARE (shown (), (QStringList {"K1ABC"}));
    w.setDialFreq (14.0755);                       // split «Fake It» in trasmissione: restano
    QCOMPARE (shown ().size (), 1);
    w.setDialFreq (14.090);                        // sintonia cambiata: via
    QVERIFY (shown ().isEmpty ());
    w.nbmDecodeCall (line, 15., "IC8TEM", false);
    QTRY_COMPARE (shown ().size (), 1);
    w.setMode ("FT4");                             // modo cambiato: via
    QVERIFY (shown ().isEmpty ());
    w.nbmDecodeCall (line, 7.5, "IC8TEM", false);
    QTRY_COMPARE (shown ().size (), 1);
    w.setRxBand ("40m");
    QVERIFY (shown ().isEmpty ());
    w.nbmDecodeCall (line, 7.5, "IC8TEM", false);
    QTRY_COMPARE (shown ().size (), 1);
    QVERIFY (choose (w, "nbmActWfCalls"));          // spente: via subito
    QVERIFY (shown ().isEmpty ());
  }

  void oneChoiceSavedAtOnce ()
  {
    auto const file = newFile ();
    {
      QSettings settings {file, QSettings::IniFormat};
      settings.setValue ("WideGraph/WaterfallPalette", "Digipan");
      WideGraph w {&settings};
      open (w, QStringLiteral ("FT8"));
      auto * bars = w.findChild<QCheckBox *> ("cbBars");
      auto * time = w.findChild<QComboBox *> ("timestampComboBox");
      QVERIFY (bars && time && choice (w, "nbmActWfLinesFull"));
      QVERIFY (choice (w, "nbmActWfLinesFull")->isChecked () && choice (w, "nbmActWfTimeLeft")->isChecked ());   // di serie, come prima
      QVERIFY (choose (w, "nbmActWfTimeRight"));
      QCOMPARE (time->currentIndex (), 2);
      QCOMPARE (settings.value ("WideGraph/Timestamp").toInt (), 2);   // subito, senza aspettare la chiusura
      time->setCurrentIndex (0);
      QVERIFY (choice (w, "nbmActWfTimeNone")->isChecked ());
      QVERIFY (choose (w, "nbmActWfTimeRight"));
      bars->setChecked (false);
      QVERIFY (choice (w, "nbmActWfLinesNone")->isChecked ());
      QVERIFY (choose (w, "nbmActWfLinesTop"));   // sceglierla accende anche «Barre»
      QVERIFY (bars->isChecked ());
      QCOMPARE (settings.value ("WideGraph/BarsOnTop").toBool (), true);
      QCOMPARE (settings.value ("WideGraph/Bars").toBool (), true);
    }
    QSettings settings {file, QSettings::IniFormat};
    WideGraph w {&settings};
    open (w, QStringLiteral ("FT8"));
    QVERIFY (choice (w, "nbmActWfLinesTop")->isChecked () && choice (w, "nbmActWfTimeRight")->isChecked ());
    QVERIFY (longest (plot (w), Qt::green) <= 30);
    w.saveSettings ();
    QCOMPARE (settings.value ("WideGraph/BarsOnTop").toBool (), true);
    QCOMPARE (settings.value ("WideGraph/Timestamp").toInt (), 2);
  }

  void headerAtEveryWidth_data ()
  {
    QTest::addColumn<QString> ("language");
    for (auto const& l : {"it", "de", "ru"}) QTest::newRow (l) << QString {l};
  }

  // il pulsante e' sempre intero, non copre niente e non costa mai una riga in piu' se basta la forma corta
  void headerAtEveryWidth ()
  {
    QFETCH (QString, language);
    L10nLoader loader {qApp, QLocale {"en_US"}, language};
    QSettings settings {newFile (), QSettings::IniFormat};
    settings.setValue ("WideGraph/WaterfallPalette", "Digipan");
    WideGraph w {&settings};
    open (w, QStringLiteral ("FT8"));
    auto * head = w.findChild<QWidget *> ("nbmHeader");
    auto * button = w.findChild<QPushButton *> ("nbmSpectrumLook");
    QVERIFY (head && button);
    auto const name = QCoreApplication::translate ("WideGraph", "Lines and time");
    int whole = 0, brief = 0;
    for (int width = 420; width <= 1900; width += 37)
      {
        w.resize (width, 500);
        QCoreApplication::processEvents ();
        QCoreApplication::processEvents ();
        auto const where = QStringLiteral ("%1 px: «%2»").arg (w.width ()).arg (button->text ());
        QVERIFY2 (button->visibleRegion ().boundingRect ().size () == button->size () && button->width () >= button->sizeHint ().width (), qPrintable (where + " tagliato"));
        for (auto * other : head->findChildren<QWidget *> (QString {}, Qt::FindDirectChildrenOnly))
          if (other != button && other->isVisible ()) QVERIFY2 (!other->geometry ().intersects (button->geometry ()), qPrintable (where + " sopra " + other->objectName ()));
        if (!button->text ().contains (name)) {++brief; QCOMPARE (button->accessibleName (), name); continue;}
        ++whole;
        int const rows = head->layout ()->heightForWidth (w.width ());
        button->setText (QStringLiteral ("⋯"));
        QVERIFY2 (head->layout ()->heightForWidth (w.width ()) == rows, qPrintable (where + " costa una riga in piu'"));
      }
    QVERIFY2 (whole > brief, qPrintable (QStringLiteral ("intero a %1 larghezze, breve a %2").arg (whole).arg (brief)));
  }

  // uscita dalla Vista 1024 (caratteri piccoli), cambio di tema: i pezzi si allargano e la finestra no. Nessuno resta tagliato
  void headerFollowsTheStyle ()
  {
    QSettings settings {newFile (), QSettings::IniFormat};
    settings.setValue ("WideGraph/WaterfallPalette", "Digipan");
    WideGraph w {&settings};
    open (w, QStringLiteral ("FT8"));
    auto * head = w.findChild<QWidget *> ("nbmHeader");
    QVERIFY (head);
    auto style = [&w] (char const * css) {
        w.setStyleSheet (QLatin1String {css});
        for (int i = 0; i < 4; ++i) QCoreApplication::processEvents ();
      };
    int taller = 0;
    for (int width = 600; width <= 1700; width += 100)
      {
        style ("* { font-size: 6pt; }");
        w.resize (width, 500);
        for (int i = 0; i < 4; ++i) QCoreApplication::processEvents ();
        int const small = head->height ();
        style ("* { font-size: 10pt; }");
        taller += head->layout ()->heightForWidth (head->width ()) > small + 10;
        for (auto * piece : head->findChildren<QWidget *> (QString {}, Qt::FindDirectChildrenOnly))
          if (piece->isVisible ())
            QVERIFY2 (head->rect ().contains (piece->geometry ()), qPrintable (QStringLiteral ("%1 px: «%2» a %3, testata alta %4").arg (width)
                        .arg (piece->objectName ().isEmpty () ? QString {piece->metaObject ()->className ()} : piece->objectName ()).arg (piece->y ()).arg (head->height ())));
      }
    QVERIFY2 (taller > 0, "a nessuna larghezza i caratteri piu' grandi chiedono una riga in piu'");
  }

  void rightClick ()
  {
    QSettings settings {newFile (), QSettings::IniFormat};
    settings.setValue ("WideGraph/WaterfallPalette", "Digipan");
    WideGraph w {&settings};
    open (w, QStringLiteral ("FT8"));
    auto * head = w.findChild<QWidget *> ("nbmHeader");
    auto * menu = w.findChild<QMenu *> ("nbmSpectrumLookMenu");
    QVERIFY (head && menu);
    for (auto * on : QList<QWidget *> {head, w.findChild<QPushButton *> ("nbmSpectrumLook"), w.findChild<QWidget *> ("gainSlider")})
      {
        QContextMenuEvent e {QContextMenuEvent::Mouse, on->rect ().center (), on->mapToGlobal (on->rect ().center ())};
        QCoreApplication::sendEvent (on, &e);
        QCOMPARE (QApplication::activePopupWidget (), static_cast<QWidget *> (menu));
        menu->close ();
      }
    // sulla cascata il clic destro resta la frequenza TX, come in WSJT-X
    QSignalSpy frequencies {&w, &WideGraph::setFreq3};
    QTest::mouseClick (w.nbmPlotter (), Qt::RightButton, Qt::NoModifier, QPoint {300, 100});
    QCOMPARE (frequencies.size (), 1);
    QCOMPARE (frequencies.first ().first ().toInt (), 1500);
    QVERIFY (frequencies.first ().at (1).toInt () != 1200);
    QVERIFY (!QApplication::activePopupWidget ());
  }
};

QTEST_MAIN (TestWideGraphLook)
#include "test_widegraph_look.moc"
