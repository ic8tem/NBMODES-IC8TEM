// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 829, IK0NHT: «l'ascolto banda larga in ft8 hf-50 non deve poter confondere eventuale ascolto con
// transverter o ascolto utile a qmap o map65»): regole di convivenza, divisione delle impostazioni di prima e linguette.
#include <QDoubleSpinBox>
#include <QFile>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QTabBar>
#include <QTemporaryDir>
#include <QTranslator>
#include <QXmlStreamReader>
#include <QtTest>
#include "widgets/NbmWideTabs.hpp"
#include "widgets/NbmWideUse.hpp"

using namespace nbm::wide;

namespace
{
  // le traduzioni dal .ts, senza lrelease
  struct Ts final : QTranslator
  {
    QHash<QString, QString> text;
    explicit Ts (QString const& lang)
    {
      QFile f {QStringLiteral (NBM_SOURCE_DIR "/translations/wsjtx_%1.ts").arg (lang)};
      if (!f.open (QIODevice::ReadOnly)) return;
      QXmlStreamReader x {&f};
      QString context, source;
      while (!x.atEnd ())
        {
          if (!x.readNextStartElement ()) continue;
          if (x.name () == QLatin1String ("name")) context = x.readElementText ();
          else if (x.name () == QLatin1String ("source")) source = x.readElementText ();
          else if (x.name () == QLatin1String ("translation") && context.startsWith ("nbm::Wide"))
            text[context + '|' + source] = x.readElementText (QXmlStreamReader::IncludeChildElements);
        }
    }
    QString translate (char const * c, char const * s, char const *, int) const override
    {
      return text.value (QString::fromUtf8 (c) + '|' + QString::fromUtf8 (s));
    }
    bool isEmpty () const override {return text.isEmpty ();}
  };

  Situation hf () {return {};}
  Situation vhf (double lo)
  {
    Situation s;
    s.use = Use::Vhf;
    s.tabLoHz = lo;
    return s;
  }
}

class TestNbmWideUse : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void which_tab ()
  {
    QCOMPARE (useOf (14.074e6), Use::Hf);
    QCOMPARE (useOf (50.313e6), Use::Hf);
    QCOMPARE (useOf (70.154e6), Use::Vhf);
    QCOMPARE (useOf (10489.54e6), Use::Vhf);
    // 50 MHz con un transverter da 50 a 28: in VHF, solo con quell'offset
    QCOMPARE (useOf (50.313e6, 22e6), Use::Vhf);
    QCOMPARE (useOf (50.313e6, 116e6), Use::Hf);
    QCOMPARE (useOf (28.074e6, 22e6), Use::Hf);
    QCOMPARE (loOf (Use::Hf, 116e6), 0.0);          // in HF non conta nessun transverter
    QCOMPARE (loOf (Use::Vhf, 116e6), 116e6);
    for (auto u : {Use::Hf, Use::Vhf, Use::Eme}) QCOMPARE (useFromKey (useKey (u)), u);
    QCOMPARE (useFromKey (useKey (Use::Msk144)), Use::Hf);   // finche' il suo motore non c'e'

    QList<double> d {14.074e6, 144.174e6, 50.313e6};
    QList<QStringList> m {{}, {"FT4"}, {"FT2"}};
    QCOMPARE (takeForeign (Use::Hf, d, m), QStringList {"144.174"});
    QCOMPARE (d, (QList<double> {14.074e6, 50.313e6}));
    QCOMPARE (m, (QList<QStringList> {{}, {"FT2"}}));
  }

  // due usi, un ricevitore solo
  void sharing ()
  {
    QCOMPARE (clash (hf ()), Clash::None);
    QCOMPARE (clash (vhf (116e6)), Clash::None);

    // il ricevitore sta dietro il transverter: la 28,074 che si sente e' la 144,074
    auto s = hf ();
    s.sourceLoHz = 116e6;
    QCOMPARE (clash (s), Clash::Converter);
    QVERIFY (clashText (Clash::Converter, s).contains ("116.000"));

    // upconverter davanti all'SDR: l'HF si sente solo cosi', e le frequenze sono giuste
    s.sourceLoHz = -125e6;
    QCOMPARE (clash (s), Clash::None);
    QCOMPARE (listenLo (s), -125e6);
    s.map65 = true;                               // MAP65 senza lo stesso upconverter
    QCOMPARE (clash (s), Clash::Map65);
    s.sourceLoHz = 116e6;
    QCOMPARE (listenLo (s), 0.0);

    // ricezione e linguetta VHF con due oscillatori diversi
    s = vhf (116e6);
    s.reception = true;
    QCOMPARE (clash (s), Clash::OtherLo);
    s.sourceLoHz = 116e6;
    QCOMPARE (clash (s), Clash::None);
    s.reception = false;
    s.sourceLoHz = 404e6;                         // scritto ma non usato: vale quello della linguetta
    QCOMPARE (clash (s), Clash::None);
  }

  void map65_comes_first ()
  {
    auto s = hf ();
    s.map65 = true;
    QCOMPARE (clash (s), Clash::None);            // stesso ricevitore, tutti e due senza transverter
    s.map65LoHz = 116e6;
    QCOMPARE (clash (s), Clash::Map65);
    s = vhf (116e6);
    s.map65 = true;
    s.map65LoHz = 116e6;
    QCOMPARE (clash (s), Clash::None);
    s.map65SameReceiver = false;
    QCOMPARE (clash (s), Clash::Map65);
    s.use = Use::Eme;
    QCOMPARE (clash (s), Clash::None);
  }

  // IC-7610: il centro e' la radio, e la sua frequenza dice se davanti c'e' il transverter
  void radio_centred ()
  {
    auto s = hf ();
    s.radioCentred = true;
    s.radioHz = 14.074e6;
    s.sourceLoHz = 116e6;                         // scritto per i 144: sulla 14 non c'entra
    QCOMPARE (clash (s), Clash::None);
    s.radioHz = 144.174e6;
    QCOMPARE (clash (s), Clash::Radio);
    QVERIFY (clashText (Clash::Radio, s).contains ("144.174"));
    s.radioHz = 0;                                // non risponde: resta quello che c'e' scritto
    QCOMPARE (clash (s), Clash::Converter);
    s = vhf (116e6);
    s.radioCentred = true;
    s.radioHz = 144.174e6;
    QCOMPARE (clash (s), Clash::None);
    s.radioHz = 28.074e6;
    QCOMPARE (clash (s), Clash::Radio);
    // con la ExtIO serve l'offset della linguetta: senza non si sa dove sta la radio, e aprendola la si sposterebbe
    s.radioHz = 144.174e6;
    s.tabLoHz = 0;
    QCOMPARE (clash (s), Clash::NoLo);
    s.tabLoHz = 404e6;
    QCOMPARE (clash (s), Clash::NoLo);
    // diretta: il centro e' la frequenza mostrata, l'oscillatore scritto o no non cambia niente
    s = vhf (0);
    s.radioCentred = s.dialCentred = s.map65 = true;
    s.radioHz = 144.174e6;
    s.map65LoHz = 116e6;
    QCOMPARE (clash (s), Clash::None);
  }

  void every_reason_has_its_words ()
  {
    QStringList all;
    for (auto c : {Clash::Map65, Clash::Converter, Clash::OtherLo, Clash::Radio})
      {
        auto const t = clashText (c, vhf (116e6));
        QVERIFY (t.contains ("nothing is received here") && !t.contains ("%"));
        all << t;
      }
    all << clashText (Clash::NoLo, vhf (0));
    QCOMPARE (all.removeDuplicates (), 0);
    QVERIFY (clashText (Clash::None, hf ()).isEmpty ());
  }

  void old_settings_are_split ()
  {
    QTemporaryDir dir;
    QSettings s {dir.filePath ("a.ini"), QSettings::IniFormat};
    s.setValue ("NBM/Wide/DialsMHz", QVariantList {14.074, 14.08, 144.174, 432.177});
    s.setValue ("NBM/Wide/ChannelModes", QStringList {"14.0800=FT4", "432.1770=FT2"});
    s.setValue ("NBM/Wide/DefaultMode", "FT8+FT4");
    QVERIFY (migrate (s, 116e6, {7.074}));
    auto const h = load (s, Use::Hf), v = load (s, Use::Vhf);
    QCOMPARE (h.dialsHz, (QList<double> {14.074e6, 14.08e6}));
    QCOMPARE (h.modes, QStringList {"14.0800=FT4"});
    QCOMPARE (h.loHz, 0.0);
    QCOMPARE (v.dialsHz, (QList<double> {144.174e6, 432.177e6}));
    QCOMPARE (v.modes, QStringList {"432.1770=FT2"});
    QCOMPARE (v.loHz, 116e6);
    QCOMPARE (h.mode, QString {"FT8+FT4"});
    QCOMPARE (v.mode, QString {"FT8+FT4"});
    QCOMPARE (s.value ("NBM/Wide/Tab").toString (), QString {"Hf"});
    QCOMPARE (s.value ("NBM/Wide/DialsMHz").toList ().size (), 4);   // le vecchie restano
    // una volta sola
    save (s, Use::Hf, {{21.074e6}, {}, "FT4", 0});
    QVERIFY (!migrate (s, 0, {7.074}));
    QCOMPARE (load (s, Use::Hf).dialsHz, QList<double> {21.074e6});
    QCOMPARE (load (s, Use::Vhf).loHz, 116e6);
  }

  void new_and_vhf_only_settings ()
  {
    QTemporaryDir dir;
    QSettings a {dir.filePath ("a.ini"), QSettings::IniFormat}, b {dir.filePath ("b.ini"), QSettings::IniFormat};
    QVERIFY (migrate (a, 0, {7.074, 14.074}));
    QCOMPARE (load (a, Use::Hf).dialsHz.size (), 2);
    QCOMPARE (load (a, Use::Vhf).dialsHz.size (), 1);
    QCOMPARE (load (a, Use::Hf).mode, QString {"FT8"});
    b.setValue ("NBM/Wide/DialsMHz", QVariantList {10489.54});
    QVERIFY (migrate (b, 9750e6, {7.074}));
    QCOMPARE (b.value ("NBM/Wide/Tab").toString (), QString {"Vhf"});   // si riapre dove si ascoltava
    QCOMPARE (load (b, Use::Vhf).loHz, 9750e6);
    // elenco svuotato apposta: resta vuoto
    save (b, Use::Vhf, {{}, {}, "FT8", 0});
    QVERIFY (load (b, Use::Vhf).dialsHz.isEmpty ());
  }

  void tabs ()
  {
    nbm::WideTabs t;
    auto * bar = t.findChild<QTabBar *> ("nbmWideTabs");
    auto * lo = t.findChild<QDoubleSpinBox *> ("nbmWideLo");
    auto * open = t.findChild<QPushButton *> ("nbmWideOpenMap65");
    QVERIFY (bar && lo && open);
    QSignalSpy changed {&t, &nbm::WideTabs::useChanged}, asked {&t, &nbm::WideTabs::openMap65};
    t.show ();
    QCOMPARE (bar->count (), 3);
    t.setLoHz (116e6);
    QCOMPARE (t.loHz (), 0.0);                    // aperta HF: l'oscillatore di VHF non si usa
    QVERIFY (!lo->isVisible () && !open->isVisible ());
    t.setClash ("occupato");
    QVERIFY (t.clash ().contains ("occupato"));
    bar->setCurrentIndex (int (Use::Vhf));
    QCOMPARE (changed.count (), 1);
    QCOMPARE (t.loHz (), 116e6);
    QVERIFY (lo->isVisible () && t.clash ().isEmpty ());
    bar->setCurrentIndex (int (Use::Eme));
    QVERIFY (!lo->isVisible () && open->isVisible ());
    t.setMap65Status (true, false, "SDRplay", 144.125e6);
    QVERIFY (!t.findChild<QLabel *> ("nbmWideMap65")->text ().contains ("144.125"));   // chiesto, ma non arriva niente
    t.setMap65Status (true, true, "SDRplay", 144.125e6);
    QVERIFY (t.findChild<QLabel *> ("nbmWideMap65")->text ().contains ("144.125"));
    open->click ();
    QCOMPARE (asked.count (), 1);
    auto * wait = t.findChild<QLabel *> ("nbmWideWaiting");   // voce 883: cambiata durante la TX
    QVERIFY (wait && !wait->isVisible ());
    t.setWaiting (true);
    QVERIFY (wait->isVisible () && wait->text ().contains ("transmission ends"));
    t.setWaiting (false);
    QVERIFY (!wait->isVisible ());
    t.setUse (Use::Msk144);                       // non c'e' ancora
    QCOMPARE (t.use (), Use::Eme);
    auto * page = new QLabel {"msk"};
    t.setMsk144Page (page);
    QCOMPARE (bar->count (), 4);
    QVERIFY (!page->isVisible ());
    t.setUse (Use::Msk144);
    QVERIFY (page->isVisible () && !open->isVisible ());
    QCOMPARE (changed.count (), 2);               // setUse non segnala
  }

  // 1024x768, coi testi piu' lunghi
  void fits_small_screens_data ()
  {
    QTest::addColumn<QString> ("lang");
    for (auto const * l : {"en", "it", "de", "fr", "ru", "el"}) QTest::newRow (l) << QString {l};
  }

  void fits_small_screens ()
  {
    QFETCH (QString, lang);
    Ts ts {lang};
    if (lang != "en") QVERIFY (!ts.isEmpty ());
    QCoreApplication::installTranslator (&ts);
    {
      nbm::WideTabs t;
      t.resize (900, 10);
      t.show ();
      auto * bar = t.findChild<QTabBar *> ("nbmWideTabs");
      QVERIFY2 (bar->sizeHint ().width () <= 900, qPrintable (QString::number (bar->sizeHint ().width ())));
      for (int i = 0; i < bar->count (); ++i)
        {
          bar->setCurrentIndex (i);
          t.setClash (clashText (Clash::Radio, vhf (116e6)));
          t.setWaiting (true);
          QVERIFY2 (t.minimumSizeHint ().width () <= 900, qPrintable (QString::number (t.minimumSizeHint ().width ())));
          QVERIFY2 (t.heightForWidth (900) <= 200, qPrintable (QString::number (t.heightForWidth (900))));
        }
      if (lang != "en") QVERIFY (bar->tabText (1) != "VHF and up, with transverter");
    }
    QCoreApplication::removeTranslator (&ts);
  }
};

QTEST_MAIN (TestNbmWideUse)
#include "test_nbm_wide_use.moc"
