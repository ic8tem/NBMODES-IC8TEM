// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (31/12, voce 864, IC8TEM: «INIZIA 864»): i due temi ad alto contrasto. Testo sul suo fondo almeno 7:1 (WCAG AAA),
// bordi e spie almeno 4,5:1; uno scuro e uno chiaro; stesse misure dei pulsanti del tema «Chiaro»; testo delle righe leggibile
// su qualunque colore scelto dall'operatore
#include <QtTest>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QPushButton>

#include "widgets/NbmContrast.hpp"
#include "widgets/NbmTheme.hpp"

class TestNbmHighContrast final : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void cleanup () {qApp->setStyleSheet ({});}

  void ratioIsWcag ()
  {
    QVERIFY (qAbs (nbm::contrastRatio (Qt::black, Qt::white) - 21.) < 0.01);
    QVERIFY (qAbs (nbm::contrastRatio (Qt::white, Qt::white) - 1.) < 0.01);
    QVERIFY (qAbs (nbm::contrastRatio (QColor {0x76, 0x76, 0x76}, Qt::white) - 4.54) < 0.01);
  }

  void colours_data ()
  {
    QTest::addColumn<QString> ("theme");
    for (auto const& t : nbm::themeNames ()) if (nbm::isHighContrastTheme (t)) QTest::newRow (qPrintable (t)) << t;
  }
  void colours ()
  {
    QFETCH (QString, theme);
    auto const c = [&] (char const * v) {return QColor {nbm::themeColor (theme, QString::fromLatin1 (v))};};
    struct Pair {char const * fore; char const * back; double least;};
    for (auto const& p : QVector<Pair> {{"fore", "back", 7}, {"fore", "panel", 7}, {"fore", "card", 7}, {"fore", "pill", 7}, {"fore", "accentsoft", 7},
         {"fore", "warnbg", 7}, {"fore2", "head", 7}, {"fore2", "back", 7}, {"fore2", "pill", 7}, {"muted", "back", 7}, {"muted", "panel", 7},
         {"muted", "pill", 7}, {"muted", "card", 7}, {"pillfore", "pill", 7}, {"accentfore", "accent", 7}, {"barfore", "bar", 7},
         {"barmuted", "bar", 7}, {"dcstd", "panel", 7}, {"accent", "back", 7}, {"accent", "panel", 7}, {"green", "panel", 7}, {"orange", "panel", 7},
         {"barfore", "barbtn", 4.5}, {"border", "back", 7}, {"pillborder", "pill", 7}})
      {
        QVERIFY2 (c (p.fore).isValid () && c (p.back).isValid (), p.fore);
        double const r = nbm::contrastRatio (c (p.fore), c (p.back));
        QVERIFY2 (r >= p.least, qPrintable (QStringLiteral ("%1 su %2: %3").arg (p.fore, p.back).arg (r)));
      }
    // stesse variabili di «Chiaro»: nessun grigio di ripiego #808080 nel foglio di stile
    for (char const * v : {"back", "panel", "card", "head", "border", "fore", "fore2", "muted", "bar", "barborder", "barfore", "barmuted", "barbtn", "accent",
                           "accentfore", "accentsoft", "pill", "pillfore", "pillborder", "green", "orange", "warnbg", "dcstd"})
      QVERIFY2 (!nbm::themeColor (theme, QString::fromLatin1 (v)).isEmpty (), v);
    QVERIFY (nbm::themeLabel (theme) != theme || nbm::themeLabel (theme).contains (QLatin1String ("contrast")));
    QVERIFY (nbm::themeStyleSheet (theme).contains (QLatin1String ("border-style: dashed")));
  }

  void oneDarkOneLight ()
  {
    QStringList found;
    for (auto const& t : nbm::themeNames ()) if (nbm::isHighContrastTheme (t)) found << t;
    QCOMPARE (found, (QStringList {"Alto contrasto nero", "Alto contrasto bianco"}));
    QVERIFY (nbm::isDarkTheme (found[0]));
    QVERIFY (!nbm::isDarkTheme (found[1]));
    for (char const * t : {"WSJT-X classico", "Chiaro", "Nero", "Alto contrasto", ""}) QVERIFY2 (!nbm::isHighContrastTheme (t), t);
    QVERIFY (!nbm::themeStyleSheet ("Nero").contains (QLatin1String ("border-style: dashed")));
  }

  void sameButtonSize_data () {colours_data ();}
  void sameButtonSize ()
  {
    QFETCH (QString, theme);
    auto const size = [] (QString const& t, bool enabled) {
        qApp->setStyleSheet (nbm::themeStyleSheet (t));
        QWidget w;
        QPushButton b {QStringLiteral ("Prova"), &w};
        b.setEnabled (enabled);
        b.ensurePolished ();
        return b.sizeHint ();
      };
    for (bool on : {true, false}) QCOMPARE (size (theme, on), size (QStringLiteral ("Chiaro"), on));
  }

  // foto della 1.19 (1/1/2027): in ogni tema le righe alterne delle tabelle si leggono (erano bianche su bianco)
  void alternateRows ()
  {
    for (auto const& t : nbm::themeNames ())
      {
        auto const alt = nbm::themeColor (t, QStringLiteral ("alt"));
        if (nbm::themeStyleSheet (t).isEmpty ()) {QVERIFY (alt.isEmpty ()); continue;}
        QVERIFY2 (nbm::contrastRatio (QColor {nbm::themeColor (t, QStringLiteral ("fore"))}, QColor {alt}) >= 7, qPrintable (t));
        QVERIFY2 (nbm::themeStyleSheet (t).contains (QStringLiteral ("alternate-background-color: ") + alt), qPrintable (t));
      }
  }

  // le finestre a parte che non sono QDialog chiedono lo sfondo del tema
  void everyWindowHasTheThemeBackground ()
  {
    QDir const dir {QStringLiteral (NBM_SOURCE_DIR "/widgets")};
    int found = 0;
    for (auto const& name : dir.entryList ({QStringLiteral ("Nbm*.cpp")}, QDir::Files))
      {
        QFile f {dir.filePath (name)};
        QVERIFY (f.open (QIODevice::ReadOnly));
        auto const text = QString::fromUtf8 (f.readAll ());
        if (!text.contains (QLatin1String (": QWidget {parent, Qt::Window}")) && !text.contains (QLatin1String (": QWidget {parent, Qt::Tool}"))) continue;
        if (name == QLatin1String ("NbmQo100View.cpp")) continue;   // ha i suoi colori, sempre scuri
        ++found;
        QVERIFY2 (text.contains (QLatin1String ("setProperty (\"nbmWindow\", true)")) && text.contains (QLatin1String ("WA_StyledBackground")), qPrintable (name));
      }
    QVERIFY (found >= 5);
  }

  void linksFollowTheTheme ()
  {
    auto const html = QStringLiteral ("<a href=\"x\">y</a>");
    nbm::applyThemeTo ({}, QStringLiteral ("Notte"));
    QVERIFY (nbm::themeLinks (html).contains (nbm::themeColor (QStringLiteral ("Notte"), QStringLiteral ("accent"))));
    nbm::applyThemeTo ({}, QStringLiteral ("Chiaro"));
    QCOMPARE (nbm::themeLinks (html), html);
  }

  void rowTextAlwaysReadable ()
  {
    // ogni fondo, a passi di 17 per componente, con testi difficili: mai sotto 4,5
    for (int r = 0; r < 256; r += 17)
      for (int g = 0; g < 256; g += 17)
        for (int b = 0; b < 256; b += 17)
          for (QColor const& fg : {QColor {0x80, 0x80, 0x80}, QColor {0xc0, 0, 0}, QColor {r, g, b}, QColor {}})
            if (nbm::contrastRatio (nbm::readableText (fg, {r, g, b}), {r, g, b}) < 4.5)
              QFAIL (qPrintable (QColor (r, g, b).name ()));
    // un colore che gia' si legge non si tocca
    QCOMPARE (nbm::readableText (QColor {0, 0, 0xc0}, Qt::white), (QColor {0, 0, 0xc0}));
  }
};

QTEST_MAIN (TestNbmHighContrast)
#include "test_nbm_high_contrast.moc"
