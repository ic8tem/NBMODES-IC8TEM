// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 104): fascia in alto della vista compatta G19 a 750, 960 e 1366 px, in italiano e in
// tedesco (widgets/NbmCompactBarFit.hpp). Ricostruisce la riga com'e' nella vista compatta (☰, banda, modo,
// frequenza e orologio in Courier 18 grassetto, «TX 15/45», Filtri, livello, W&P, Locatori e DXCC, «nessuna radio»)
// e prova che:
//  - con i soli due scalini di prima (spazi, scritta corta) in tedesco a 960 px la riga non ci sta e Qt schiaccia
//    le etichette: e' il difetto della frequenza tagliata;
//  - con il Fitter nessun pezzo visibile e' piu' stretto del suo minimo, a 750, 960 e 1366 px, in tutte e due le
//    lingue; cedono prima «nessuna radio», poi il livello; a 1366 px non cede niente;
//  - allargando la finestra i pezzi tornano; con allow falso (disposizione MSHV) non cede niente oltre a spazi e scritta;
//  - il calcolo non dipende dallo stato di prima (due giri danno la stessa scelta).
// IC8TEM-Claude (11/12, voce 172): anche la fascia della vista MSHV (livello come «● NN dB», barretta nascosta):
//  - con i soli spazi e scritta (com'era la MSHV fino alla 1.7.2) in tedesco a 960 px la frequenza e' tagliata;
//  - con gli scalini la frequenza resta intera a 960 px in it, de, en, fr, ru; «● NN dB» cede dopo «nessuna radio»;
//  - passando fra compatta e MSHV la barretta e «● NN dB» non restano segnati come ceduti nella vista sbagliata.
// IC8TEM-Claude (11/12, IZ7NLJ: schermata della 1.9.0 in MSK144, vista MSHV a 1280 px):
//  - «Tempo reale» premuto (grassetto 600 dal tema) era piu' largo del suo pulsante: nbm::BoldToggle chiede la misura
//    del grassetto (boldToggleFitsBoldText, in Tahoma 9 dove il DemiBold pesa 11 px).
#include <QtTest>
#include <QApplication>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QToolButton>
#include <QWidget>
#include "widgets/NbmCompactBarFit.hpp"
#include "widgets/NbmBoldToggle.hpp"   // IC8TEM-Claude (11/12, IZ7NLJ)

namespace
{
  struct Lang
  {
    char const * name;
    char const * filters;
    char const * grid;
    char const * gridShort;
    char const * noRadio;
  };
  Lang const italian {"it", "Filtri", "Locatori e DXCC…", "DXCC…", "nessuna radio"};
  Lang const german {"de", "Filter", "Locatoren und DXCC…", "DXCC…", "kein Funkgerät"};
  // voce 172: le altre lingue chieste per la vista MSHV (testi di translations/wsjtx_*.ts)
  Lang const english {"en", "Filters", "Locators and DXCC…", "DXCC…", "no radio"};
  Lang const french {"fr", "Filtres", "Locators et DXCC…", "DXCC…", "aucune radio"};
  Lang const russian {"ru", "Фильтры", "Локаторы и DXCC…", "DXCC…", "нет радио"};

  struct Bar
  {
    QWidget w;
    QHBoxLayout * l {nullptr};
    QLabel * freq {nullptr};
    QLabel * clock {nullptr};
    QLabel * cat {nullptr};
    QProgressBar * level {nullptr};
    QLabel * db {nullptr};
    QLabel * audio {nullptr};
    QPushButton * grid {nullptr};
    QToolButton * wp {nullptr};
    QString const freqCss {QStringLiteral ("QLabel {font-family: \"Courier New\"; font-size: %1; font-weight: 700;"
                                           " border: 1px solid #5a6478; border-radius: 5px; padding: 0px 10px;}")};
    QString const clockCss {QStringLiteral ("QLabel {font-family: \"Courier New\"; font-size: %1; font-weight: 700;"
                                            " border: 2px solid #6f6f1f; border-radius: 5px; padding: 0px 8px;}")};
    nbm::compactbar::Fitter * fit {nullptr};
    bool allow {true};
    bool mshv {false};   // voce 172: fascia della vista MSHV
    bool view1024 {false};   // voce 562: W&P e Locatori fuori dalla fascia
    int shortenedPx {0};  // voce 390 B1: pixel tolti dal nome dell'istanza accorciato

    // withFitter falso: solo spazi e scritta corta, come prima della voce 104
    Bar (Lang const& lang, bool withFitter, bool mshvView = false)
      : mshv {mshvView}
    {
      w.setObjectName ("nbmCompactBar");
      // come nella finestra vera: il minimo lo decide la finestra, non la riga (che puo' restare piu' larga)
      w.setMinimumSize (1, 1);
      l = new QHBoxLayout {&w};
      l->setContentsMargins (6, 4, 6, 4);
      l->setSpacing (6);
      auto * menu = new QToolButton {&w};
      menu->setText (QStringLiteral ("☰"));
      menu->setPopupMode (QToolButton::InstantPopup);
      l->addWidget (menu);
      auto combo = [this] (QString const& t) {
          auto * c = new QComboBox {&w};
          c->setSizeAdjustPolicy (QComboBox::AdjustToContents);
          c->addItem (t);
          l->addWidget (c);
        };
      combo (QStringLiteral ("2 m"));
      combo (QStringLiteral ("FT8"));
      auto label = [this] (QString const& t, QString const& css) {
          auto * lab = new QLabel {t, &w};
          lab->setStyleSheet (css);
          l->addWidget (lab);
          return lab;
        };
      freq = label (QStringLiteral ("144,174 000"), freqCss.arg (QStringLiteral ("18pt")));
      freq->setObjectName ("freq");
      clock = label (QStringLiteral ("23:59:59"), clockCss.arg (QStringLiteral ("18pt")));
      clock->setObjectName ("clock");
      label (QStringLiteral ("TX 15/45"), QStringLiteral ("QLabel {font-size: 13pt; font-weight: 700; padding: 3px 10px;}"))->setObjectName ("period");
      auto * fb = new QPushButton {QString::fromUtf8 (lang.filters), &w};
      fb->setStyleSheet (QStringLiteral ("QPushButton {font-weight: 700; padding: 4px 10px;}"));
      l->addWidget (fb);
      level = new QProgressBar {&w};
      level->setFixedSize (64, 10);
      level->setTextVisible (false);
      l->addWidget (level, 0, Qt::AlignVCenter);
      db = new QLabel {QStringLiteral ("45 dB"), &w};
      l->addWidget (db);
      auto * wp = new QToolButton {&w};
      wp->setText (QStringLiteral ("W&&P"));
      wp->setStyleSheet (QStringLiteral ("QToolButton {padding: 3px 8px; font-weight: 600;}"));
      l->addWidget (wp);
      grid = new QPushButton {QString::fromUtf8 (lang.grid), &w};
      grid->setStyleSheet (QStringLiteral ("QPushButton {padding: 4px 8px;}"));
      l->addWidget (grid);
      l->addStretch (1);
      audio = new QLabel {QStringLiteral ("<b style='color:#139650'>● 45 dB</b>"), &w};   // «● NN dB» della MSHV: nascosto nella compatta
      audio->setObjectName ("audio");
      audio->setTextFormat (Qt::RichText);
      l->addWidget (audio);
      showView ();
      cat = new QLabel {QString::fromUtf8 (lang.noRadio), &w};
      cat->setObjectName ("cat");
      l->addWidget (cat);
      this->wp = wp;
      if (withFitter)
        {
          nbm::compactbar::Parts parts;
          parts.grid = grid;
          parts.gridFull = grid->text ();
          parts.gridShort = QString::fromUtf8 (lang.gridShort);
          parts.cat = cat;
          parts.level = {level, db, audio};
          parts.digits = {freq, clock};
          parts.setSmall = [this] (bool small) {
              QString const pt = small ? QStringLiteral ("14pt") : QStringLiteral ("18pt");
              freq->setStyleSheet (freqCss.arg (pt));
              clock->setStyleSheet (clockCss.arg (pt));
            };
          parts.wp = wp;
          parts.allow = [this] {return allow;};
          // come in mainwindow_nbmlayout.cpp: nella MSHV il livello e' «● NN dB», nella compatta la barretta
          parts.inView = [this] (QWidget const * x) {
              if (view1024 && (x == grid || x == this->wp)) return false;
              return mshv ? x != level && x != db : x != audio;
            };
          parts.shortened = [this] {return shortenedPx;};
          fit = new nbm::compactbar::Fitter {&w, l, parts};
        }
      else
        oldFit (lang);
    }

    // i due scalini della 1.7.0 (NbmCompactBarFit di prima), per rifare il difetto
    void oldFit (Lang const& lang)
    {
      int const width = w.width ();
      int const cur = l->sizeHint ().width ();
      int const gaps = std::max (0, l->count () - 1);
      QFontMetrics const fm {grid->font ()};
      QString const full = QString::fromUtf8 (lang.grid), shortText = QString::fromUtf8 (lang.gridShort);
      int const nowText = fm.horizontalAdvance (grid->text ());
      auto hint = [&] (int sp, QString const& t) {return cur + gaps * (sp - l->spacing ()) + fm.horizontalAdvance (t) - nowText;};
      int const sp = hint (10, full) > width ? 4 : 10;
      l->setSpacing (sp);
      grid->setText (hint (sp, full) > width ? shortText : full);
    }

    // quello che fa nbmRefreshCompactBar: nella MSHV barretta e dB nascosti e «● NN dB» visibile (se non ha ceduto),
    // nella compatta il contrario
    void showView ()
    {
      using F = nbm::compactbar::Fitter;
      level->setVisible (!mshv && !F::yielded (level));
      db->setVisible (!mshv && !F::yielded (db));
      audio->setVisible (mshv && !F::yielded (audio));
    }

    void showAt (int width)
    {
      w.resize (width, 48);
      w.show ();
      QApplication::processEvents ();
      QApplication::processEvents ();
      if (w.layout ()) w.layout ()->activate ();
      QApplication::processEvents ();
    }

    // pezzi visibili piu' stretti del loro minimo (quelli che Qt ha schiacciato)
    QStringList cut () const
    {
      QStringList r;
      for (int i = 0; i < l->count (); ++i)
        if (auto * x = l->itemAt (i)->widget ())
          if (!x->isHidden () && x->width () < l->itemAt (i)->minimumSize ().width ())
            r << QStringLiteral ("%1 %2<%3").arg (x->objectName ().isEmpty () ? QString::fromLatin1 (x->metaObject ()->className ()) : x->objectName ())
                     .arg (x->width ()).arg (l->itemAt (i)->minimumSize ().width ());
      return r;
    }
  };

  Lang const& langOf (QString const& n) {return n == QLatin1String ("de") ? german : italian;}
}

class TestNbmCompactBarFit : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  // carattere di Windows (in offscreen Qt ne sceglie uno piu' largo e le misure sarebbero false)
  void initTestCase () {QApplication::setFont (QFont {QStringLiteral ("Segoe UI"), 9});}

  // sottoprofili (12/12): la tendina dei profili e' il primo pezzo che cede (scalino 1), prima di tutto il resto
  void planExtraYieldsFirst ()
  {
    nbm::compactbar::Widths w;
    w.full = 900;
    w.gaps = 12;
    w.textSave = 80;
    w.cat = 90;
    w.extra = 120;
    auto p = nbm::compactbar::plan (900, w);
    QCOMPARE (p.step, 0);
    QVERIFY (!p.hideExtra);
    p = nbm::compactbar::plan (850, w);   // 900 - 12*6 = 828, e senza tendina 828 - 130 = 698: basta il primo scalino
    QCOMPARE (p.step, 1);
    QVERIFY (p.hideExtra);
    QVERIFY (!p.hideCat);
    w.extra = 0;   // senza tendina i numeri di sempre
    QCOMPARE (nbm::compactbar::plan (850, w).step, 1);
    QVERIFY (!nbm::compactbar::plan (850, w).hideExtra);
  }

  void planOrder ()
  {
    // riga di 900 px con 12 spazi: ogni scalino toglie la sua parte, nell'ordine
    nbm::compactbar::Widths w;
    w.full = 900;
    w.gaps = 12;
    w.textSave = 80;
    w.cat = 90;
    w.level = {64, 40};
    auto p = nbm::compactbar::plan (900, w);
    QCOMPARE (p.step, 0);
    QCOMPARE (p.spacing, 10);
    p = nbm::compactbar::plan (850, w);
    QCOMPARE (p.step, 1);          // 900 - 12*6 = 828
    QCOMPARE (p.need, 828);
    p = nbm::compactbar::plan (800, w);
    QCOMPARE (p.step, 2);          // 828 - 80 = 748
    QVERIFY (p.shortText && !p.hideCat && !p.hideLevel);
    p = nbm::compactbar::plan (700, w);
    QCOMPARE (p.step, 3);          // 748 - 94 = 654
    QVERIFY (p.hideCat && !p.hideLevel);
    p = nbm::compactbar::plan (600, w);
    QCOMPARE (p.step, 4);          // 654 - 68 - 44 = 542
    QVERIFY (p.hideCat && p.hideLevel);
    QCOMPARE (p.need, 542);
    w.grid = 60;
    w.digitsSave = 90;
    w.wp = 50;
    p = nbm::compactbar::plan (480, w);
    QCOMPARE (p.step, 5);          // 542 - 64 = 478
    QVERIFY (p.hideGrid && !p.smallDigits);
    p = nbm::compactbar::plan (400, w);
    QCOMPARE (p.step, 6);          // 478 - 90 = 388
    QVERIFY (p.smallDigits && !p.hideWp);
    p = nbm::compactbar::plan (300, w);
    QCOMPARE (p.step, 7);          // 388 - 54 = 334, e piu' di cosi' non si toglie
    QVERIFY (p.hideWp);
    QCOMPARE (p.need, 334);
    // tornare indietro chiede 12 px di margine; andare avanti no
    QCOMPARE (nbm::compactbar::planFrom (7, 395, w).step, 7);   // 388 ci starebbe, ma senza margine resta 7
    QCOMPARE (nbm::compactbar::planFrom (7, 400, w).step, 6);
    QCOMPARE (nbm::compactbar::planFrom (0, 395, w).step, 6);
    QCOMPARE (nbm::compactbar::planFrom (7, 2000, w).step, 0);
    w.grid = w.digitsSave = w.wp = 0;
    // senza «nessuna radio» ne' livello (MSHV) gli ultimi scalini non tolgono niente
    w.cat = 0;
    w.level.clear ();
    p = nbm::compactbar::plan (600, w);
    QVERIFY (!p.hideCat && !p.hideLevel);
    QCOMPARE (p.need, 748);
  }

  // IC8TEM-Claude (22/12, voce 562, IK5AEQ): vista 1024, la barretta del livello cede per ultima, i dB allo scalino 4
  void planKeepLevelBar ()
  {
    nbm::compactbar::Widths w;
    w.full = 900;
    w.gaps = 12;
    w.cat = 90;
    w.level = {64, 40};
    w.digitsSave = 90;
    w.keepLevelBar = true;
    auto p = nbm::compactbar::plan (720, w);
    QCOMPARE (p.step, 4);          // 900 - 72 - 94 - 44 = 690
    QVERIFY (p.hideLevelText && !p.hideLevel);
    QCOMPARE (p.need, 690);
    p = nbm::compactbar::plan (610, w);
    QCOMPARE (p.step, 6);          // 690 - 90 = 600
    QVERIFY (p.smallDigits && !p.hideLevel);
    p = nbm::compactbar::plan (540, w);
    QCOMPARE (p.step, 7);          // 600 - 68 = 532
    QVERIFY (p.hideLevel);
    QCOMPARE (p.need, 532);
  }

  // IC8TEM-Claude (22/12, voce 562, foto a 1024x705 in MSK144): Locatori e W&P nascosti dalla vista non fanno risparmiare
  // niente. Prima la scritta corta di Locatori si contava lo stesso, la scelta si fermava presto e la frequenza era tagliata
  void hiddenGridSavesNothing_data () {table ();}
  void hiddenGridSavesNothing ()
  {
    QFETCH (QString, lang);
    Bar b {langOf (lang), true};
    b.view1024 = true;
    b.w.setProperty (nbm::compactbar::Fitter::keepLevelBarProperty (), true);
    b.grid->hide ();
    b.wp->hide ();
    for (int width : {900, 800, 750, 700, 660})
      {
        b.showAt (width);
        auto const p = b.fit->last ();
        QVERIFY2 (b.cut ().isEmpty (), qPrintable (QStringLiteral ("%1 px, scalino %2, voluta %3: %4").arg (width).arg (p.step).arg (p.need)
                                                   .arg (b.cut ().join (QStringLiteral (", ")))));
        QCOMPARE (b.fit->widths ().textSave, 0);
        QVERIFY (b.grid->isHidden () && b.wp->isHidden ());   // il Fitter non li rimette
        QVERIFY (!b.level->isHidden () || p.step == nbm::compactbar::lastStep);
      }
  }

  void oldTwoSteps_data () {table ();}
  void oldTwoSteps ()
  {
    QFETCH (QString, lang);
    QFETCH (int, width);
    Bar b {langOf (lang), false};
    b.showAt (width);
    b.oldFit (langOf (lang));
    b.showAt (width);
    // il difetto della 1.7.0: a 750 px (e in tedesco a 960) qualche etichetta e' schiacciata sotto il minimo
    if (width <= 750 || (lang == QLatin1String ("de") && width == 960))
      QVERIFY2 (!b.cut ().isEmpty (), qPrintable (QStringLiteral ("atteso il difetto, riga voluta %1 px").arg (b.l->sizeHint ().width ())));
  }

  void fits_data () {table ();}
  void fits ()
  {
    QFETCH (QString, lang);
    QFETCH (int, width);
    Bar b {langOf (lang), true};
    b.showAt (width);
    auto const p = b.fit->last ();
    QVERIFY2 (b.cut ().isEmpty (), qPrintable (QStringLiteral ("scalino %1, voluta %2 px su %3: %4").arg (p.step).arg (p.need).arg (b.w.width ())
                                               .arg (b.cut ().join (QStringLiteral (", ")))));
    QVERIFY (b.freq->width () >= b.freq->sizeHint ().width ());
    QVERIFY (b.l->sizeHint ().width () <= b.w.width ());
    if (width >= 1366)
      {
        QCOMPARE (p.step, 0);
        QVERIFY (!b.cat->isHidden () && !b.level->isHidden ());
      }
    if (width <= 750)
      QVERIFY (b.cat->isHidden ());   // «nessuna radio» cede per primo
    QVERIFY (!b.wp->isHidden () || b.fit->small ());   // W&P per ultimo
    // l'ordine: il livello non cede mai prima di «nessuna radio»
    QVERIFY (!b.level->isHidden () || b.cat->isHidden ());
    QCOMPARE (b.level->isHidden (), b.db->isHidden ());
    QCOMPARE (nbm::compactbar::Fitter::yielded (b.cat), b.cat->isHidden ());
    // un secondo giro (stato diverso: pezzi gia' nascosti) da' la stessa scelta
    auto const w1 = b.fit->widths ();
    b.fit->fit ();
    auto const w2 = b.fit->widths ();
    if (b.fit->last ().step != p.step) qWarning ("giro 1: full %d gaps %d digits %d cat %d grid %d wp %d; giro 2: full %d digits %d grid %d need %d", w1.full, w1.gaps, w1.digitsSave, w1.cat, w1.grid, w1.wp, w2.full, w2.digitsSave, w2.grid, b.fit->last ().need);
    QCOMPARE (b.fit->last ().step, p.step);
  }

  void widenAgain ()
  {
    Bar b {german, true};
    b.showAt (750);
    QVERIFY (b.cat->isHidden ());
    b.showAt (1366);
    b.showView ();
    QCOMPARE (b.fit->last ().step, 0);
    QVERIFY (!b.cat->isHidden ());
    QVERIFY (!nbm::compactbar::Fitter::yielded (b.level));
    QCOMPARE (b.grid->text (), QString::fromUtf8 (german.grid));
    QVERIFY (!b.fit->small ());
    QVERIFY (!b.grid->isHidden () && !b.wp->isHidden ());
  }

  // IC8TEM-Claude (12/12, voce 390 B1): i pixel tolti dal nome dell'istanza accorciato (fuori dal Fitter) contano come
  // se ci fossero: gli scalini non tornano indietro per il posto liberato (prima il nome finiva «l…t» e le cifre grandi)
  void shortenedCountsAsWidth ()
  {
    Bar b {italian, true, true};
    b.showAt (1366);
    QCOMPARE (b.fit->last ().step, 0);
    int const need0 = b.fit->last ().need;
    b.shortenedPx = 3000;
    b.fit->fit ();
    QCOMPARE (b.fit->last ().step, nbm::compactbar::lastStep);
    QVERIFY (b.fit->last ().need > 1366);
    b.shortenedPx = 0;
    b.fit->fit ();
    b.fit->fit ();   // le cifre tornano grandi al giro dopo
    QVERIFY (b.fit->last ().step < nbm::compactbar::lastStep);
    QVERIFY (b.fit->last ().need <= 1366 || need0 > 1366);
  }

  // IC8TEM-Claude (12/12, IZ7NLJ: rotella e clic sulle cifre della frequenza grande della fascia): la cifra sotto il
  // mouse si trova con le metriche di font () dell'etichetta e il testo centrato (nbmFreqDigitWeightAt). Vale solo se
  // font () e' quello del foglio di stile (Courier New, 18 o 14 punti, grassetto) e il testo centrato sta nel riquadro
  void digitsFontFollowsStyleSheet ()
  {
    Bar b {italian, true, true};
    b.freq->setAlignment (Qt::AlignCenter);
    b.showAt (1366);
    for (int pt : {18, 14})
      {
        b.freq->setStyleSheet (b.freqCss.arg (QStringLiteral ("%1pt").arg (pt)));
        b.freq->ensurePolished ();
        QApplication::processEvents ();
        QFont const f = b.freq->font ();
        QCOMPARE (f.pointSize (), pt);
        QVERIFY (f.bold ());
        QVERIFY (f.family ().contains (QStringLiteral ("Courier"), Qt::CaseInsensitive) || f.fixedPitch ());
        QFontMetrics const fm {f};
        int const tw = fm.horizontalAdvance (b.freq->text ());
        auto const r = b.freq->contentsRect ();
        int const x0 = r.left () + (r.width () - tw) / 2;
        QVERIFY2 (x0 >= 0 && x0 + tw <= b.freq->width (),
                  qPrintable (QStringLiteral ("testo %1 px da %2 in %3 px").arg (tw).arg (x0).arg (b.freq->width ())));
      }
  }

  // allow falso (fascia fuori dalle viste compatta e MSHV; fino alla 1.7.2 anche nella MSHV): niente cede oltre a
  // spazi e scritta
  void notAllowedKeepsEverything ()
  {
    Bar b {german, true};
    b.allow = false;
    b.showAt (750);
    QVERIFY (!b.cat->isHidden ());
    QVERIFY (!nbm::compactbar::Fitter::yielded (b.level));
    QVERIFY (b.fit->last ().shortText);
    QVERIFY (!b.fit->small () && !b.grid->isHidden () && !b.wp->isHidden ());
  }

  // voce 172: la MSHV com'era (allow falso) in tedesco a 960 px taglia la frequenza
  void mshvOldCutsFrequency ()
  {
    Bar b {german, true, true};
    b.allow = false;
    b.showAt (960);
    // IC8TEM-Claude (11/12, 1.9.0): dopo l'unione della 1.9.0 la riga tedesca della MSHV com'era vuole 957 px e a 960
    // non si taglia piu': il difetto da riprodurre non c'e'. Il comportamento vero (la fascia cede i pezzi) lo prova mshvFits
    if (b.cut ().isEmpty () && b.l->sizeHint ().width () <= 960)
      QSKIP ("la riga tedesca della MSHV com'era sta in 960 px: difetto della voce 172 non piu' riproducibile");
    QVERIFY2 (!b.cut ().isEmpty (), qPrintable (QStringLiteral ("atteso il difetto, riga voluta %1 px").arg (b.l->sizeHint ().width ())));
  }

  void mshvFits_data ()
  {
    QTest::addColumn<QString> ("lang");
    QTest::addColumn<int> ("width");
    for (auto const* lang : {"it", "de", "en", "fr", "ru"})
      for (int width : {960, 1366})
        QTest::newRow (qPrintable (QStringLiteral ("%1-%2").arg (QLatin1String (lang)).arg (width))) << QString::fromLatin1 (lang) << width;
  }
  void mshvFits ()
  {
    QFETCH (QString, lang);
    QFETCH (int, width);
    Lang const& lg = lang == QLatin1String ("de") ? german : lang == QLatin1String ("en") ? english
        : lang == QLatin1String ("fr") ? french : lang == QLatin1String ("ru") ? russian : italian;
    Bar b {lg, true, true};
    b.showAt (width);
    b.showView ();
    b.showAt (width);
    auto const p = b.fit->last ();
    qInfo ("MSHV %s %d px: scalino %d, voluta %d px, frequenza %d/%d px", qPrintable (lang), width, p.step, p.need,
           b.freq->width (), b.freq->sizeHint ().width ());
    QVERIFY2 (b.cut ().isEmpty (), qPrintable (QStringLiteral ("scalino %1, voluta %2 px su %3: %4").arg (p.step).arg (p.need).arg (b.w.width ())
                                               .arg (b.cut ().join (QStringLiteral (", ")))));
    QVERIFY (b.freq->width () >= b.freq->sizeHint ().width ());
    QVERIFY (b.level->isHidden () && b.db->isHidden ());
    QVERIFY (!nbm::compactbar::Fitter::yielded (b.level));   // la barretta non c'e' nella MSHV: non cede e non conta
    if (width >= 1366)
      {
        QCOMPARE (p.step, 0);
        QVERIFY (!b.cat->isHidden () && !b.audio->isHidden ());
      }
    QVERIFY (!b.audio->isHidden () || b.cat->isHidden ());   // «● NN dB» non cede prima di «nessuna radio»
    QCOMPARE (nbm::compactbar::Fitter::yielded (b.audio), b.audio->isHidden ());
    b.fit->fit ();
    QCOMPARE (b.fit->last ().step, p.step);
  }

  // voce 172: compatta stretta (barretta ceduta) -> MSHV larga -> compatta: i segni non restano nella vista sbagliata
  void switchViews ()
  {
    Bar b {german, true};
    b.showAt (750);
    QVERIFY (nbm::compactbar::Fitter::yielded (b.level));
    b.mshv = true;
    b.showView ();
    b.showAt (1366);
    b.showView ();
    QCOMPARE (b.fit->last ().step, 0);
    QVERIFY (!nbm::compactbar::Fitter::yielded (b.level) && !nbm::compactbar::Fitter::yielded (b.db));
    QVERIFY (b.level->isHidden () && !b.audio->isHidden () && !b.cat->isHidden ());
    b.showAt (750);
    b.showView ();
    QVERIFY (b.audio->isHidden () && nbm::compactbar::Fitter::yielded (b.audio));
    QVERIFY (b.cut ().isEmpty ());
    b.mshv = false;
    b.showView ();
    b.showAt (1366);
    b.showView ();
    QVERIFY (!nbm::compactbar::Fitter::yielded (b.audio));
    QVERIFY (b.audio->isHidden () && !b.level->isHidden () && !b.db->isHidden ());
  }

  // voce 172 (revisione): compatta a 750 (barretta e dB ceduti) -> MSHV a 960 senza passare dal largo, e MSHV a 750
  // («● NN dB» ceduto) -> compatta a 750: stessa scelta di una fascia fresca con la stessa storia di larghezze. Senza
  // Parts::inView i segni dell'altra vista gonfiavano il conto e cedeva un pezzo in piu'
  void switchNarrow_data ()
  {
    QTest::addColumn<QString> ("lang");
    QTest::newRow ("it") << QStringLiteral ("it");
    QTest::newRow ("de") << QStringLiteral ("de");
  }
  void switchNarrow ()
  {
    QFETCH (QString, lang);
    Lang const& lg = langOf (lang);
    using F = nbm::compactbar::Fitter;
    auto settle = [] (Bar& x, int width) {x.showAt (width); x.showView (); x.showAt (width);};
    // compatta -> MSHV
    Bar fresh {lg, true, true};
    settle (fresh, 750);
    settle (fresh, 960);
    Bar b {lg, true};
    settle (b, 750);
    if (lang == QLatin1String ("de")) QVERIFY (F::yielded (b.level));   // in tedesco a 750 la barretta cede (switchViews)
    b.mshv = true;
    b.fit->fit ();      // come nbmRefreshCompactBar: il fit gira prima che la vista sistemi chi si vede
    b.showView ();
    settle (b, 960);
    qInfo ("compatta 750 -> MSHV 960 %s: scalino %d (fresca %d)", qPrintable (lang), b.fit->last ().step, fresh.fit->last ().step);
    QCOMPARE (b.fit->last ().step, fresh.fit->last ().step);
    QCOMPARE (b.audio->isHidden (), fresh.audio->isHidden ());
    QCOMPARE (b.cat->isHidden (), fresh.cat->isHidden ());
    QVERIFY (!F::yielded (b.level) && !F::yielded (b.db));
    QVERIFY (b.cut ().isEmpty ());
    // MSHV -> compatta
    Bar m {lg, true, true};
    settle (m, 750);
    qInfo ("MSHV 750 %s: «● NN dB» ceduto %d", qPrintable (lang), int (F::yielded (m.audio)));
    Bar c {lg, true};
    settle (c, 750);
    m.mshv = false;
    m.fit->fit ();
    m.showView ();
    settle (m, 750);
    qInfo ("MSHV 750 -> compatta 750 %s: scalino %d (fresca %d)", qPrintable (lang), m.fit->last ().step, c.fit->last ().step);
    QCOMPARE (m.fit->last ().step, c.fit->last ().step);
    QCOMPARE (m.level->isHidden (), c.level->isHidden ());
    QCOMPARE (m.cat->isHidden (), c.cat->isHidden ());
    QVERIFY (!F::yielded (m.audio) && m.audio->isHidden ());
  }

  // IZ7NLJ (11/12): «Tempo reale» premuto, in grassetto dallo stile, entra nel suo pulsante; spento ha la stessa misura
  void boldToggleFitsBoldText ()
  {
    QWidget host;
    // Tahoma 9 (MS Shell Dlg 2 su Windows): li' il DemiBold e' 11 px piu' largo del normale; con Segoe UI 9 solo 1 px
    host.setFont (QFont {QStringLiteral ("Tahoma"), 9});
    host.setStyleSheet (QStringLiteral ("QPushButton {padding: 3px 10px;} QPushButton:checked {font-weight: 600;}"));
    auto * l = new QHBoxLayout {&host};
    auto * plain = new QPushButton {QStringLiteral ("Tempo reale"), &host};
    auto * bold = new nbm::BoldToggle {QStringLiteral ("Tempo reale"), &host};
    for (auto * b : {plain, static_cast<QPushButton *> (bold)})
      {
        b->setCheckable (true);
        b->setChecked (true);
        l->addWidget (b);
      }
    l->addStretch (1);
    host.show ();
    QApplication::processEvents ();
    QFont f = bold->font ();
    f.setWeight (QFont::DemiBold);
    int const boldText = QFontMetrics {f}.horizontalAdvance (bold->text ());
    QVERIFY (bold->width () >= boldText + 2 * 10);   // testo in grassetto piu' il riempimento dello stile
    // il QPushButton normale resta piu' stretto del suo testo premuto (il difetto), se il carattere ha davvero il grassetto
    if (QFontMetrics {f}.horizontalAdvance (plain->text ()) > QFontMetrics {plain->font ()}.horizontalAdvance (plain->text ()) + 4)
      QVERIFY (plain->width () < boldText + 2 * 10);
    QCOMPARE (nbm::boldExtraWidth (bold->font (), QStringLiteral ("&Tempo reale")), nbm::boldExtraWidth (bold->font (), bold->text ()));   // «&» acceleratore
    QVERIFY (nbm::boldExtraWidth (bold->font (), QStringLiteral ("W&&P")) >= nbm::boldExtraWidth (bold->font (), QStringLiteral ("WP")));   // «&&» resta una «&»
    QVERIFY (bold->sizeHint ().width () >= plain->sizeHint ().width ());
    QCOMPARE (bold->minimumSizeHint ().width (), bold->sizeHint ().width ());
    int const on = bold->sizeHint ().width ();
    bold->setChecked (false);
    QApplication::processEvents ();
    QCOMPARE (bold->sizeHint ().width (), on);   // niente salti della riga accendendo e spegnendo
    QCOMPARE (nbm::boldExtraWidth (bold->font (), QString {}), 0);
  }

private:
  void table ()
  {
    QTest::addColumn<QString> ("lang");
    QTest::addColumn<int> ("width");
    for (auto const* lang : {"it", "de"})
      for (int width : {750, 960, 1366})
        QTest::newRow (qPrintable (QStringLiteral ("%1-%2").arg (QLatin1String (lang)).arg (width))) << QString::fromLatin1 (lang) << width;
  }
};

QTEST_MAIN (TestNbmCompactBarFit)
#include "test_nbm_compact_bar_fit.moc"
