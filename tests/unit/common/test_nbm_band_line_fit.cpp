// IC8TEM-Claude (10/12, voce 109, foto IU1TKT/IW1DQS): righe di Attivita' di banda piu' larghe del pannello.
// 1) nbm::bandLineFit::plan (funzione pura): taglio con «…», pallino sempre dentro la vista, segni di fine riga.
// 2) DisplayText vero (stile JTDX, FT8) a 30..70 caratteri col carattere di serie e con Courier New 14 grassetto
//    (come i tester): senza la correzione il pallino della colonna 42 resta fuori vista (il difetto), con la
//    correzione ogni riga tagliata ha «…» e il pallino dentro, del suo colore; niente scorrimento orizzontale.
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFontMetrics>
#include <QImage>
#include <QNetworkAccessManager>
#include <QScrollBar>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTextBlock>
#include <QTextLayout>
#include <QAbstractTextDocumentLayout>

#include <cstdio>
#include <memory>

#include "commons.h"
#include "Configuration.hpp"
#include "Decoder/decodedtext.h"
#include "logbook/logbook.h"
#include "models/DecodeHighlightingModel.hpp"
#include "widgets/NbmBandLineFit.hpp"
#include "widgets/NbmFalseDecode.hpp"
#include "widgets/displaytext.h"

namespace
{
  dec_data_t test_dec_data {};
  int constexpr tone_buffer_size {250};
}

// oggetti di wsjt_qt che usano globali di MainWindow (come test_displaytext)
dec_data_t& dec_data = test_dec_data;
int volatile itone[tone_buffer_size] {};
int volatile icw[tone_buffer_size] {};
float gran () {return 0.0f;}

class TestNbmBandLineFit final
  : public QObject
{
  Q_OBJECT

  QTemporaryDir directory_;
  QNetworkAccessManager network_;
  std::unique_ptr<QSettings> settings_;
  std::unique_ptr<Configuration> configuration_;

  void createConfiguration ()
  {
    configuration_.reset ();
    settings_.reset (new QSettings {directory_.filePath ("settings.ini"), QSettings::IniFormat});
    settings_->clear ();
    auto highlights = DecodeHighlightingModel::default_items ();
    for (auto& h : highlights) h.enabled_ = true;   // tutte le novita' accese: pallino colorato sulle righe non CQ
    settings_->setValue ("Configuration/DecodeHighlighting", QVariant::fromValue (highlights));
    settings_->sync ();
    configuration_.reset (new Configuration {&network_, QDir {directory_.path ()}, settings_.get (), nullptr});
  }

  static QColor markerBg (QTextBlock const& block, int at)
  {
    QTextCursor c {block};
    c.setPosition (block.position () + at + 1);
    auto const f = c.charFormat ();
    return f.background ().style () != Qt::NoBrush ? f.background ().color () : QColor {};
  }

  static bool near (QColor const& a, QColor const& b)
  {
    return qAbs (a.red () - b.red ()) + qAbs (a.green () - b.green ()) + qAbs (a.blue () - b.blue ()) < 30;
  }

  struct Shown
  {
    int rows {0};          // righe col pallino
    int longRows {0};      // righe piu' larghe della vista
    int markerOut {0};     // pallino (nel testo) fuori vista
    int elided {0};        // righe tagliate con «…»
    int markerOk {0};      // pallino dentro la vista (al suo posto o riportato)
    int colourOk {0};      // pallino colorato e del colore giusto sullo schermo
    int coloured {0};      // righe col pallino colorato
  };

  Shown look (DisplayText& display)
  {
    Shown s;
    QApplication::processEvents ();
    auto const img = display.viewport ()->grab ().toImage ();
    int const vw = display.viewport ()->width ();
    int const dx = display.horizontalScrollBar ()->value ();
    for (auto b = display.document ()->begin (); b.isValid (); b = b.next ())
      {
        int const at = DisplayText::nbmMarkerAt (b);
        if (at < 0 || !b.layout () || b.layout ()->lineCount () != 1) continue;
        ++s.rows;
        auto const line = b.layout ()->lineAt (0);
        qreal const x0 = b.layout ()->position ().x () - dx;
        int const mx = qRound (x0 + line.cursorToX (at)), mw = qRound (line.cursorToX (at + 1) - line.cursorToX (at));
        if (x0 + line.cursorToX (b.text ().size ()) > vw - 2) ++s.longRows;
        if (mx + mw > vw) ++s.markerOut;
        auto const fit = display.nbmRowFit (b);
        if (fit.elided)
          {
            ++s.elided;
            if (fit.cutX < 0 || fit.cutX + fit.ellW > vw) continue;
          }
        int const px = fit.markerX >= 0 ? fit.markerX : mx;
        if (px >= 0 && px + mw <= vw) ++s.markerOk; else continue;
        auto const want = markerBg (b, at);
        if (want.isValid ())
          {
            ++s.coloured;
            int const y = qRound (b.layout ()->position ().y () - display.verticalScrollBar ()->value () + line.y () + line.height () / 2);
            if (y >= 0 && y < img.height () && near (img.pixelColor (px + mw / 2, y), want)) ++s.colourOk;
          }
      }
    return s;
  }

private Q_SLOTS:
  // --- 1) funzione pura ---
  void planFits ()
  {
    auto const p = nbm::bandLineFit::plan (300, 400, 250, 8, 10, 0, 4);
    QVERIFY (!p.elide);
    QVERIFY (!nbm::bandLineFit::plan (390, 400, 250, 8, 10, 10, 4).elide);   // testo + segni = 400: sta
  }

  void planCutsOnlyTheTail ()
  {
    // pallino a 250..258, riga fino a 500, vista 400: si taglia il paese, il pallino resta dov'e'
    auto const p = nbm::bandLineFit::plan (500, 400, 250, 8, 10, 0, 4);
    QVERIFY (p.elide);
    QCOMPARE (p.markerX, -1);
    QCOMPARE (p.cutX, 390);
    QVERIFY (p.cutX >= 258);
    QCOMPARE (p.marksX, 400);
  }

  void planBringsTheMarkerBack_data ()
  {
    QTest::addColumn<int> ("avail");
    QTest::addColumn<int> ("marksW");
    QTest::newRow ("vista 200") << 200 << 0;
    QTest::newRow ("vista 255") << 255 << 0;
    QTest::newRow ("vista 200, segni JTDX") << 200 << 24;
    QTest::newRow ("vista 262, segni JTDX") << 262 << 24;
  }

  void planBringsTheMarkerBack ()
  {
    QFETCH (int, avail);
    QFETCH (int, marksW);
    // la 1.7.0: pallino a 250 fuori da una vista di 200 (o tagliato a meta' a 255)
    auto const p = nbm::bandLineFit::plan (500, avail, 250, 8, 10, marksW, 4);
    QVERIFY (p.elide);
    QVERIFY (p.markerX >= 0);
    QCOMPARE (p.markerX, p.cutX + 10);              // «…» poi il pallino
    QVERIFY (p.markerX + 8 + marksW <= avail);      // pallino e segni dentro la vista
    QCOMPARE (p.marksX, p.markerX + 8);
    QVERIFY (p.cutX >= 4);
  }

  void planWithoutMarker ()
  {
    auto const p = nbm::bandLineFit::plan (500, 300, -1, 0, 10, 0, 4);
    QVERIFY (p.elide);
    QCOMPARE (p.markerX, -1);
    QCOMPARE (p.cutX, 290);
  }

  void planTinyView ()
  {
    // vista piu' stretta di «…» + pallino: il taglio non va mai prima dell'inizio del testo
    auto const p = nbm::bandLineFit::plan (500, 12, 250, 8, 10, 0, 4);
    QVERIFY (p.elide);
    QCOMPARE (p.cutX, 4);
  }

  // --- 2) DisplayText vero ---
  void initTestCase ()
  {
    QApplication::setFont (QFont {QStringLiteral ("Segoe UI"), 9});
    createConfiguration ();
  }

  void bandRows_data ()
  {
    QTest::addColumn<QString> ("font");
    QTest::addColumn<int> ("chars");
    QTest::addColumn<bool> ("narrow");   // vista piu' stretta del pallino (colonna 43): il difetto si vede
    for (auto const& f : {QStringLiteral ("Courier New,10"), QStringLiteral ("Courier New,14,bold")})
      for (int chars : {30, 40, 45, 49, 70})
        QTest::newRow (qPrintable (QStringLiteral ("%1 / %2 caratteri").arg (f).arg (chars))) << f << chars << (chars < 43);
  }

  void bandRows ()
  {
    QFETCH (QString, font);
    QFETCH (int, chars);
    QFETCH (bool, narrow);
    LogBook logbook {configuration_.get ()};
    QSignalSpy loaded {&logbook, &LogBook::finished_loading};
    QTRY_VERIFY (!loaded.isEmpty ());
    auto const parts = font.split (QLatin1Char (','));
    QFont f {parts.value (0), parts.value (1).toInt ()};
    f.setBold (parts.size () > 2);
    QVERIFY2 (QFontInfo {f}.family ().contains (QStringLiteral ("Courier")), qPrintable (QFontInfo {f}.family ()));

    DisplayText display;
    display.set_configuration (configuration_.get ());
    display.setContentFont (f);
    QFontMetrics const fm {f};
    display.resize (chars * fm.horizontalAdvance (QLatin1Char {'0'}) + 2 * display.frameWidth ()
                    + 2 * int (display.document ()->documentMargin ()) + display.verticalScrollBar ()->sizeHint ().width () + 4, 420);
    display.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&display));
    for (auto const* m : {"K1ABC VK2XYZ -12", "K1ABC VE3/DL1ABCD/P R-12", "<PJ4/K1ABC> W9XYZ R-12", "CQ ZS6ABC KG33",
                          "LU1ABC PY2XYZ/P GG66", "JA1AAA VK3UM QF22", "CQ NA VE3/DL1ABCD/P"})
      {
        // frequenze diverse: stesso mittente sulla stessa frequenza nello stesso periodo resterebbe una riga sola
        static int freq = 300;
        freq = freq >= 2400 ? 300 : freq + 230;
        QVERIFY (display.displayDecodedText (DecodedText {QStringLiteral ("120000 -10  0.1 %1 ~  ").arg (freq, 4) + QString::fromLatin1 (m)},
                                             "W1AAA", "FT8", true, logbook, "20m"));
      }

    // come la 1.7.0: righe che escono a destra, pallino fuori vista quando la vista e' stretta
    display.setNbmElideLines (false);
    auto const before = look (display);
    QCOMPARE (before.rows, 7);
    QCOMPARE (before.elided, 0);
    if (narrow) QCOMPARE (before.markerOut, before.rows);
    if (chars >= 49) QCOMPARE (before.markerOut, 0);

    // con la correzione
    display.setNbmElideLines (true);
    auto const after = look (display);
    QCOMPARE (after.rows, 7);
    QCOMPARE (after.elided, after.longRows);   // ogni riga che non sta e' tagliata con «…»
    QCOMPARE (after.markerOk, after.rows);     // il pallino c'e' sempre
    QVERIFY (after.coloured > 0);
    QCOMPARE (after.colourOk, after.coloured); // e del suo colore
    if (narrow) QVERIFY (after.elided == after.rows);
    qInfo ("%s: righe %d, lunghe %d, pallino fuori prima %d, tagliate %d, pallino in vista %d, colorati giusti %d/%d",
           qPrintable (font), after.rows, after.longRows, before.markerOut, after.elided, after.markerOk, after.colourOk, after.coloured);

    // niente scorrimento orizzontale: la vista non si sposta a destra
    display.horizontalScrollBar ()->setValue (60);
    QCOMPARE (display.horizontalScrollBar ()->value (), 0);
    QCOMPARE (display.horizontalScrollBarPolicy (), Qt::ScrollBarAlwaysOff);

    // pannello largo: nessuna riga tagliata
    display.resize (2000, 420);
    auto const wide = look (display);
    QCOMPARE (wide.elided, 0);
    QCOMPARE (wide.markerOk, wide.rows);
  }
};

// come test_displaytext: il rapporto va anche in un file e su stderr (la CI Windows non mostra l'uscita di QtTest)
int main (int argc, char * argv[])
{
  int rc = -1;
  {
    QApplication app {argc, argv};
    app.setAttribute (Qt::AA_Use96Dpi, true);
    TestNbmBandLineFit tc;
    QTEST_SET_MAIN_SOURCE_PATH
    rc = QTest::qExec (&tc, argc, argv);
  }
  return rc;
}

#include "test_nbm_band_line_fit.moc"
