// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (19/12, voce 531, IT9SVJ: «classifichi tutte queste opzioni ed esprimi un giudizio circa il carico di
// lavoro»): classi di carico, giudizio, stima del totale, profilo leggero (NbmCpuLoad.hpp) e aggancio delle righe
// della linguetta «CPU LOAD» ai posti originali (NbmCpuLoadPage).
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QScrollArea>
#include <QSet>
#include <QtTest>
#include <QFontDatabase>

#include "widgets/NbmCpuLoad.hpp"
#include "widgets/NbmCpuLoadPage.hpp"

using namespace nbm::cpuload;

class TestNbmCpuLoad : public QObject
{
  Q_OBJECT

private:
  // prima opzione che soddisfa la condizione (indice), -1 se non c'e'
  template<typename F> static int find (F f)
  {
    auto const& o = options ();
    for (int i = 0; i < o.size (); ++i) if (f (o[i])) return i;
    return -1;
  }

private Q_SLOTS:
  void classifyThresholds ()
  {
    QCOMPARE (classify (0, 0), Load::Light);
    QCOMPARE (classify (2.9, 19), Load::Light);
    QCOMPARE (classify (3, 0), Load::Medium);
    QCOMPARE (classify (0, 20), Load::Medium);
    QCOMPARE (classify (14.9, 59), Load::Medium);
    QCOMPARE (classify (15, 0), Load::Heavy);
    QCOMPARE (classify (0, 60), Load::Heavy);
    QCOMPARE (classify (40, 150), Load::Heavy);
    QCOMPARE (classify (40.1, 0), Load::VeryHeavy);
    QCOMPARE (classify (0, 151), Load::VeryHeavy);
    QCOMPARE (classify (1, 1, true), Load::VeryHeavy);   // un decoder in piu' a ogni periodo
  }

  void adviceForOldAndStrongPc ()
  {
    QVERIFY (weakPc (2, 16000));
    QVERIFY (weakPc (4, 4096));
    QVERIFY (weakPc (4, 3990));        // 4 GB come li dichiara Windows
    QVERIFY (!weakPc (4, 8192));
    QVERIFY (!weakPc (8, 0));          // RAM non nota: decidono i core
    QCOMPARE (advise (Load::Light, 2, 4096), Advice::Fine);
    QCOMPARE (advise (Load::Medium, 2, 4096), Advice::Careful);
    QCOMPARE (advise (Load::Heavy, 2, 4096), Advice::NotRecommended);
    QCOMPARE (advise (Load::VeryHeavy, 2, 4096), Advice::NotRecommended);
    QCOMPARE (advise (Load::Medium, 8, 32768), Advice::Fine);
    QCOMPARE (advise (Load::Heavy, 8, 32768), Advice::Fine);
    QCOMPARE (advise (Load::VeryHeavy, 8, 32768), Advice::Careful);
  }

  void catalogIsConsistent ()
  {
    auto const& o = options ();
    auto const groups = groupNames ();
    QVERIFY (o.size () >= 20);
    QSet<QString> ids;
    for (auto const& x : o)
      {
        QString const id = QLatin1String {x.id};
        QVERIFY2 (!ids.contains (id), qPrintable ("id doppio " + id));
        ids.insert (id);
        QVERIFY2 (x.group >= 0 && x.group < groups.size (), qPrintable (id));
        QVERIFY2 (x.name && *x.name && x.where && *x.where && x.when && *x.when, qPrintable (id));
        QVERIFY2 (x.cpu >= 0 && x.ram >= 0, qPrintable (id));
        if (isChoice (x))
          {
            QVERIFY2 (x.choices.size () >= 2, qPrintable (id));
            QVERIFY2 (x.lightValue >= 0 && x.lightValue < x.choices.size (), qPrintable (id));
            // il valore del profilo leggero pesa al massimo «medio»
            QVERIFY2 (loadOf (x, x.lightValue) <= Load::Medium, qPrintable (id));
          }
        // il profilo leggero non spegne cose che non pesano
        if (x.lightOff && !isChoice (x)) QVERIFY2 (loadOf (x, 1) >= Load::Medium, qPrintable (id));
      }
    // ogni gruppo ha almeno un'opzione
    for (int g = 0; g < groups.size (); ++g)
      QVERIFY2 (find ([g] (Option const& x) {return x.group == g;}) >= 0, groups[g]);
  }

  void estimateAndLightProfile ()
  {
    QVector<Option> opts;
    opts.append (Option {"a", 0, "A", "w", "w", 20, 10, false, true, true, {}, 0, nullptr});
    opts.append (Option {"b", 0, "B", "w", "w", 1, 1, false, false, false, {}, 0, nullptr});
    opts.append (Option {"c", 0, "C", "w", "w", 0, 0, false, false, true,
                         {{"x", 0, 0, false}, {"y", 30, 5, false}}, 0, nullptr});
    auto e = estimate (opts, {1, 1, 1}, 2);
    QCOMPARE (e.cpuOneCore, kBaseCpu + 20 + 1 + 30);
    QCOMPARE (e.ramMB, kBaseRam + 10 + 1 + 5);
    QCOMPARE (e.cpuOfPc, (kBaseCpu + 51) / 2);
    e = estimate (opts, {-1, 0, 0}, 2);   // stato non noto: non conta
    QCOMPARE (e.cpuOneCore, kBaseCpu);
    auto const p = lightProfile (opts, {1, 1, 1});
    QCOMPARE (p.size (), 2);
    QCOMPARE (p[0], qMakePair (0, 0));
    QCOMPARE (p[1], qMakePair (2, 0));
    QVERIFY (lightProfile (opts, {0, 1, 0}).isEmpty ());
    QVERIFY (lightProfile (opts, {-1, 1, -1}).isEmpty ());   // stato non noto: non si tocca

    // opzioni di altri modi e motori della fase tardiva a fase tardiva spenta: fuori dalla stima FT8
    QVector<Option> dep;
    dep.append (Option {"late", 0, "L", "w", "w", 30, 45, true, true, true, {}, 0, nullptr});
    dep.append (Option {"eng", 0, "E", "w", "w", 15, 40, false, true, true, {}, 0, nullptr, true, "late"});
    dep.append (Option {"msk", 0, "M", "w", "w", 50, 30, false, true, false, {}, 0, nullptr, false});
    QCOMPARE (estimate (dep, {1, 1, 1}, 2).cpuOneCore, kBaseCpu + 45);
    QCOMPARE (estimate (dep, {0, 1, 1}, 2).cpuOneCore, kBaseCpu);
    QCOMPARE (estimate (dep, {0, 1, 1}, 2).ramMB, kBaseRam);

    // IC8TEM-Claude (19/12, voce 531, IT9SVJ, revisione): le figlie della fase tardiva non si toccano (si spegne la madre, o
    // e' gia' spenta: non costano niente)
    auto const pd = lightProfile (dep, {1, 1, 1});
    QCOMPARE (pd.size (), 1);
    QCOMPARE (pd[0], qMakePair (0, 0));
    QVERIFY (lightProfile (dep, {0, 1, 1}).isEmpty ());

    // il profilo leggero non porta mai a un valore piu' pesante (1 ciclo resta 1 ciclo)
    QVector<Option> cyc;
    cyc.append (Option {"cyc", 0, "C", "w", "w", 0, 0, false, false, true,
                        {{"1", 0, 0, false}, {"2", 10, 0, false}, {"3", 20, 0, false}}, 1, nullptr});
    QVERIFY (lightProfile (cyc, {0}).isEmpty ());
    QVERIFY (lightProfile (cyc, {1}).isEmpty ());
    QCOMPARE (lightProfile (cyc, {2}).value (0), qMakePair (0, 1));
    // e nel catalogo vero nessuna scelta del profilo pesa piu' di un'altra che l'operatore potrebbe avere
    auto const& all = options ();
    for (int i = 0; i < all.size (); ++i)
      if (isChoice (all[i]))
        for (int v = 0; v < all[i].choices.size (); ++v)
          {
            QVector<int> vals (all.size (), -1);
            vals[i] = v;
            for (auto const& ch : lightProfile (all, vals))
              QVERIFY2 (cost (all[i], ch.second).first <= cost (all[i], v).first, all[i].id);
          }
  }

  // le righe seguono il posto originale: all'apertura lo stato vero, all'OK le scelte cambiate tornano li'
  void pageSyncsWithOriginalPlaces ()
  {
    int const heavy = find ([] (Option const& x) {return !isChoice (x) && x.lightOff;});
    int const keep = find ([] (Option const& x) {return !isChoice (x) && !x.lightOff;});
    int const choice = find ([] (Option const& x) {return isChoice (x);});
    QVERIFY (heavy >= 0 && keep >= 0 && choice >= 0);
    QString const hid = QLatin1String {options ()[heavy].id}, kid = QLatin1String {options ()[keep].id},
      cid = QLatin1String {options ()[choice].id};

    nbm::CpuLoadPage page;
    int heavyState = 1, choiceState = 0, liveState = 1;
    int heavySets = 0, liveSets = 0;
    page.bind (hid, {[&] {return heavyState;}, [&] (int v) {heavyState = v; ++heavySets;}, false});
    page.bind (cid, {[&] {return choiceState;}, [&] (int v) {choiceState = v;}, false});
    page.load ();
    QCOMPARE (page.value (hid), 1);
    QCOMPARE (page.value (cid), 0);
    QCOMPARE (page.value (kid), -1);   // senza aggancio: stato non noto
    QVERIFY (!page.findChild<QCheckBox *> ("nbmCpuLoad_" + kid)->isEnabled ());

    // cambiata qui: il posto originale cambia solo all'OK, e solo se e' cambiata davvero
    page.setValue (hid, 0);
    QCOMPARE (heavyState, 1);
    QVERIFY (page.save ());
    QCOMPARE (heavyState, 0);
    QCOMPARE (heavySets, 1);
    QVERIFY (!page.save ());
    QCOMPARE (heavySets, 1);

    // aggancio «live» (casella delle Impostazioni): cambia subito, e la riga segue la casella
    page.bind (kid, {[&] {return liveState;}, [&] (int v) {liveState = v; ++liveSets;}, true});
    QCOMPARE (page.value (kid), 1);
    page.setValue (kid, 0);
    QCOMPARE (liveState, 0);
    QCOMPARE (liveSets, 1);
    liveState = 1;
    page.sourceChanged (kid);
    QCOMPARE (page.value (kid), 1);
    QCOMPARE (liveSets, 1);   // seguire la casella non la riscrive

    // profilo leggero: tocca solo le opzioni pesanti agganciate e con stato diverso
    heavyState = 1;
    page.load ();
    int const n = page.applyLightProfile ();
    QVERIFY (n >= 1);
    QCOMPARE (page.value (hid), 0);
    QCOMPARE (page.value (kid), 1);   // non e' nel profilo
    QCOMPARE (heavyState, 1);         // ancora niente: si applica all'OK
    page.save ();
    QCOMPARE (heavyState, 0);
    QVERIFY (page.estimateText ().contains (QLatin1Char {'%'}));

    // IC8TEM-Claude (19/12, voce 531, IT9SVJ, revisione): posto originale non disponibile (azione spenta in questo modo) o
    // stato non noto: riga in sola lettura, fuori dal profilo leggero e niente set all'OK
    bool available = false;
    heavyState = 1;
    heavySets = 0;
    page.bind (hid, {[&] {return heavyState;}, [&] (int v) {heavyState = v; ++heavySets;}, false, [&] {return available;}});
    page.load ();
    QVERIFY (!page.findChild<QCheckBox *> ("nbmCpuLoad_" + hid)->isEnabled ());
    page.applyLightProfile ();
    QCOMPARE (page.value (hid), 1);
    page.save ();
    QCOMPARE (heavySets, 0);
    available = true;
    page.load ();
    QVERIFY (page.findChild<QCheckBox *> ("nbmCpuLoad_" + hid)->isEnabled ());
    heavyState = -1;
    page.load ();
    QVERIFY (!page.findChild<QCheckBox *> ("nbmCpuLoad_" + hid)->isEnabled ());
  }

  // la linguetta entra in una finestra delle Impostazioni a 1024x768 senza barra orizzontale
  // IC8TEM-Claude (19/12, voce 531, IT9SVJ): col carattere vero del programma (Inter 9,75 pt, come
  // test_configuration_dialog_layout): offscreen senza caratteri le scritte misurano molto di piu'
  void pageFitsSmallScreen ()
  {
    for (auto const * file : {"Inter-Regular.ttf", "Inter-SemiBold.ttf", "Inter-Bold.ttf"})
      QVERIFY (QFontDatabase::addApplicationFont (QStringLiteral (NBM_FONTS_DIR "/") + file) >= 0);
    auto const old = qApp->font ();
    QFont font {QStringLiteral ("Inter")};
    font.setPointSizeF (9.75);
    qApp->setFont (font);
    nbm::CpuLoadPage page;
    page.setPcInfo (2, 4096);
    int const w = page.minimumSizeHint ().width ();
    QString wide;   // se non entra: i controlli piu' larghi, per sapere quale scritta accorciare
    for (auto const * c : page.findChildren<QWidget *> ())
      if (c->minimumSizeHint ().width () > 300)
        wide += QStringLiteral (" %1 %2 (%3)").arg (QLatin1String {c->metaObject ()->className ()}, c->objectName ())
                  .arg (c->minimumSizeHint ().width ());
    qApp->setFont (old);
    // a 1024x768 la finestra delle Impostazioni lascia circa 970 px alla pagina (foto della voce 531 a 1024x768, in
    // italiano e in inglese, senza barra orizzontale); con Inter la pagina chiede circa 906 px
    QVERIFY2 (w <= 960, qPrintable (QString::number (w) + wide));
  }
};

QTEST_MAIN (TestNbmCpuLoad)
#include "test_nbm_cpu_load.moc"
