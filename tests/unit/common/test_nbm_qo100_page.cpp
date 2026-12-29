// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 705): linguetta QO-100 delle Impostazioni (widgets/NbmQo100Page.hpp). Le sue opzioni SDR sono
// quelle della finestra «Sorgente SDR in ricezione» (NBM/Sdr/*) e il suo save () gira a ogni OK delle Impostazioni: se
// l'operatore non le tocca non cambiano, con nessuna sorgente. Nessun ricevitore si apre.
#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSettings>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>
#include <functional>
#include <memory>
#include "Audio/NbmIqSources.hpp"
#include "widgets/NbmQo100Page.hpp"

using Values = QMap<QString, QString>;

namespace
{
  Values const off {{"Enabled", "false"}, {"Decode", "FT8+FT4"}, {"Track", "true"}, {"SearchHz", "25000"}, {"NoBeacon", "keep"}};

  // NBM/Sdr/* come le lascia la finestra, comprese quelle che la linguetta non mostra. lo: come lo scrive Qt (116 MHz e'
  // «1.16e+08»), vuoto = mai salvato
  Values saved (QString const& source, QString const& lo)
  {
    Values v {{"Enabled", "true"}, {"Backend", source}, {"Device", "192.168.1.20:5555, rate=96k"}, {"CenterHz", "28000000"},
              {"Rate", "96000"}, {"GainDb", "3.5"}, {"NbSmart", "false"}, {"NbSmartDb", "16"}, {"Ppm", "1.5"}, {"TxPause", "true"},
              {"SdrplayLna", "4"}, {"SdrplayGr", "35"}, {"SdrplayAgc", "true"}, {"Ch2Enabled", "false"}, {"SameFreq", "false"}};
    if (!lo.isEmpty ()) v["LoOffsetHz"] = lo;
    return v;
  }

  // tutte, piu' ExtIO anche dove non c'e' (impostazioni copiate da Windows) e una che la pagina non conosce
  QStringList allSources ()
  {
    auto s = nbm::iqsources::names ();
    if (!s.contains ("extio")) s << "extio";
    for (auto const * n : {"ic7610", "ic7610auto"}) if (!s.contains (n)) s << n;   // voce 833: se ne propone una sola
    return s << "airspy2";
  }

  void choose (QComboBox& box, QVariant const& value)
  {
    if (box.findData (value) < 0) qFatal ("«%s» non e' nella tendina", qPrintable (value.toString ()));
    box.setCurrentIndex (box.findData (value));
  }

  // un file di impostazioni a parte e la pagina aperta
  struct Bench
  {
    QTemporaryDir dir;
    std::unique_ptr<QSettings> settings;
    std::unique_ptr<nbm::Qo100Page> page;
    Values before;

    // il file si scrive come testo: i valori arrivano alla pagina come all'avvio del programma
    explicit Bench (Values const& sdrValues, Values const& qo100Values = off)
    {
      QByteArray ini {"[NBM]\n"};
      auto const add = [&ini] (char const * group, Values const& v) {
          for (auto i = v.cbegin (); i != v.cend (); ++i) ini += group + ('\\' + i.key () + "=\"" + i.value () + "\"\n").toUtf8 ();
        };
      add ("Sdr", sdrValues);
      add ("Qo100", qo100Values);
      QFile f {dir.filePath ("NBMODES.ini")};
      if (!f.open (QIODevice::WriteOnly) || f.write (ini) != ini.size ()) qFatal ("%s", qPrintable (f.errorString ()));
      f.close ();
      settings.reset (new QSettings {f.fileName (), QSettings::IniFormat});
      before = sdr ();
      page.reset (new nbm::Qo100Page {settings.get ()});
    }

    // NBM/Sdr/* di adesso; i numeri sempre scritti allo stesso modo
    Values sdr () const
    {
      Values v;
      for (auto const& key : settings->allKeys ())
        {
          if (!key.startsWith ("NBM/Sdr/")) continue;
          auto const text = settings->value (key).toString ();
          bool number;
          double const d = text.toDouble (&number);
          v[key.mid (8)] = number ? QString::number (d, 'g', 15) : text;
        }
      return v;
    }

    // «Backend: spyserver > sdrplay, LoOffsetHz: 0 > 9750000000»; vuoto: niente e' cambiato; «-»: la chiave non c'e'
    QString changed () const
    {
      auto const now = sdr ();
      auto keys = before.keys () + now.keys ();
      keys.sort ();
      keys.removeDuplicates ();
      QStringList r;
      for (auto const& k : keys)
        {
          auto const was = before.value (k, "-"), is = now.value (k, "-");
          if (was != is) r << QStringLiteral ("%1: %2 > %3").arg (k, was, is);
        }
      return r.join (", ");
    }

    // il campo accanto alla sua etichetta, come lo trova l'operatore; n: quale, dove sono piu' d'uno
    template<typename T> T& field (char const * label, int n = 0) const
    {
      for (auto * l : page->findChildren<QLabel *> ())
        {
          if (l->text () != QLatin1String {label}) continue;
          auto * grid = qobject_cast<QGridLayout *> (l->parentWidget ()->layout ());
          int row, column, rows, columns;
          grid->getItemPosition (grid->indexOf (l), &row, &column, &rows, &columns);
          auto * item = grid->itemAtPosition (row, column + 1);
          QList<QWidget *> widgets {item->widget ()};
          if (auto * box = item->layout ())
            for (int i = 0; i < box->count (); ++i) widgets << box->itemAt (i)->widget ();
          for (auto * w : widgets)
            {
              auto * found = qobject_cast<T *> (w);
              if (found && !n--) return *found;
            }
        }
      qFatal ("campo «%s» non trovato", label);
    }
    QComboBox& source () const {return field<QComboBox> ("Engine:");}
    QComboBox& rate () const {return field<QComboBox> ("Sample rate:");}
    QDoubleSpinBox& lo () const {return field<QDoubleSpinBox> ("LNB LO:");}
    QCheckBox& receive () const {return field<QCheckBox> ("Receive from the SDR:");}
    QCheckBox& box (char const * name) const {return *page->findChild<QCheckBox *> (name);}
  };
}

class TestNbmQo100Page : public QObject
{
  Q_OBJECT

private slots:
  void initTestCase () {QLocale::setDefault (QLocale::c ());}

  void anOkChangesNothing_data ()
  {
    QTest::addColumn<QString> ("source");
    QTest::addColumn<QString> ("lo");
    for (auto const& s : allSources ())
      for (auto const * lo : {"0", "1.16e+08", ""}) QTest::newRow (qPrintable (s + ", LO " + (*lo ? lo : "mai salvato"))) << s << QString {lo};
  }

  // QO-100 spento, si apre e si salva: le opzioni dell'SDR restano quelle, nel file e a video, e il ricevitore non si riapre
  void anOkChangesNothing ()
  {
    QFETCH (QString, source);
    QFETCH (QString, lo);
    Bench b {saved (source, lo)};
    bool const reopen = b.page->save ();
    QCOMPARE (b.changed (), QString {});
    QVERIFY (!reopen);
    QCOMPARE (b.source ().currentData ().toString (), source);
  }

  // un campionamento fuori dall'elenco si vede com'e' e resta, anche con QO-100 acceso
  void anUnusualRateStays ()
  {
    struct {char const * saved; char const * text;} const rows[] {
      {"192000", "192 kS/s"}, {"250000", "250 kS/s"}, {"62500", "62.5 kS/s"}, {"1536000", "1.536 MS/s"}, {"2e+06", "2.000 MS/s"}};
    for (auto const& r : rows)
      for (auto const * on : {"false", "true"})
        {
          auto sdr = saved ("rtl_tcp", "1.16e+08");
          sdr["Rate"] = r.saved;
          auto qo100 = off;
          qo100["Enabled"] = on;
          Bench b {sdr, qo100};
          QCOMPARE (b.rate ().currentText (), QString {r.text});
          QVERIFY2 (!b.page->save (), r.saved);
          QCOMPARE (b.changed (), QString {});
        }
  }

  // le altre tendine: anche loro mettevano il primo valore al posto di uno che non conoscevano
  void theOtherListsKeepTheirValue ()
  {
    Values const unusual {{"Enabled", "false"}, {"Decode", "FT2"}, {"Track", "false"}, {"SearchHz", "62500"}, {"NoBeacon", "hold"}};
    Bench b {saved ("sdrplay", "0"), unusual};
    QVERIFY (!b.page->save ());
    for (auto i = unusual.cbegin (); i != unusual.cend (); ++i)
      QCOMPARE (i.key () + '=' + b.settings->value ("NBM/Qo100/" + i.key ()).toString (), i.key () + '=' + i.value ());
    QCOMPARE (b.field<QComboBox> ("Starting dial:").currentText (), QString {"FT2"});
    QCOMPARE (b.field<QComboBox> ("Search within:").currentText (), QStringLiteral ("± 62.5 kHz"));
    QCOMPARE (b.field<QComboBox> ("Without beacon:").currentText (), QString {"hold"});
  }

  void oneFieldChangesOnlyItself ()
  {
    struct Field {char const * key; char const * value; std::function<void (Bench&)> change;};
    QList<Field> const fields {
      {"Enabled", "false", [] (Bench& b) {b.receive ().setChecked (false);}},
      {"Backend", "rtl_tcp", [] (Bench& b) {choose (b.source (), "rtl_tcp");}},
      {"Device", "10.0.0.2:1234", [] (Bench& b) {b.field<QLineEdit> ("Device / file:").setText ("10.0.0.2:1234");}},
      {"Rate", "384000", [] (Bench& b) {choose (b.rate (), 384000);}},
      {"LoOffsetHz", "47000000000", [] (Bench& b) {b.lo ().setValue (47000);}},       // 47 GHz: come nella finestra
      {"GainDb", "-6", [] (Bench& b) {b.field<QDoubleSpinBox> ("Audio gain:").setValue (-6);}},
      {"SdrplayLna", "7", [] (Bench& b) {b.field<QSpinBox> ("SDRplay LNA / GR:").setValue (7);}},
      {"SdrplayGr", "50", [] (Bench& b) {b.field<QSpinBox> ("SDRplay LNA / GR:", 1).setValue (50);}},
      {"SdrplayAgc", "false", [] (Bench& b) {b.field<QCheckBox> ("SDRplay LNA / GR:").setChecked (false);}},
      {"NbSmart", "true", [] (Bench& b) {b.box ("nbmQo100NbSmart").setChecked (true);}}};   // la muove anche CPU LOAD
    for (auto const * lo : {"0", "1.16e+08"})
      for (auto const& f : fields)
        {
          Bench b {saved ("spyserver", lo)};
          f.change (b);
          QVERIFY2 (b.page->save (), f.key);
          QCOMPARE (b.changed (), QStringLiteral ("%1: %2 > %3").arg (f.key, b.before.value (f.key), f.value));
          QVERIFY2 (!b.page->save (), f.key);        // un altro OK non ha piu' niente da scrivere
        }
  }

  // QO-100 acceso, da prima o adesso: si scrive sempre l'oscillatore dell'LNB (0 o mai salvato: 9750 MHz) e nient'altro
  void withQo100TheOscillatorIsWritten ()
  {
    struct {char const * saved; char const * change;} const rows[] {
      {"0", "LoOffsetHz: 0 > 9750000000"}, {"", "LoOffsetHz: - > 9750000000"}, {"1.16e+08", ""}, {"9.75e+09", ""}};
    for (auto const& source : allSources ())
      for (auto const& r : rows)
        for (bool already : {true, false})
          {
            auto qo100 = off;
            if (already) qo100["Enabled"] = "true";
            Bench b {saved (source, r.saved), qo100};
            b.box ("nbmQo100Use").setChecked (true);
            b.page->save ();
            QCOMPARE (source + ' ' + b.changed (), source + ' ' + r.change);
            QVERIFY (b.settings->value ("NBM/Qo100/Enabled").toBool ());
            QVERIFY (!b.page->save ());
          }
    Bench b {saved ("kiwisdr", "0")};
    b.box ("nbmQo100Use").setChecked (true);
    b.lo ().setValue (9750.123456);
    b.page->save ();
    QCOMPARE (b.changed (), QString {"LoOffsetHz: 0 > 9750123456"});
  }

  // sorgente mai scelta (SDRplay e' solo la proposta): un OK non la sceglie; chi accende qui la ricezione usa quella che vede
  void neverChosen ()
  {
    Bench b {{}};
    QVERIFY (!b.page->save ());
    QCOMPARE (b.changed (), QString {});
    b.box ("nbmQo100NbSmart").setChecked (true);
    QVERIFY (b.page->save ());
    QCOMPARE (b.changed (), QString {"NbSmart: - > true"});
    b.receive ().setChecked (true);
    QVERIFY (b.page->save ());
    QCOMPARE (b.changed (), QString {"Backend: - > sdrplay, Enabled: - > true, NbSmart: - > true"});

    Bench q {{}, {}};
    q.box ("nbmQo100Use").setChecked (true);
    q.receive ().setChecked (true);
    QVERIFY (q.page->save ());
    QCOMPARE (q.changed (), QString {"Backend: - > sdrplay, Enabled: - > true, LoOffsetHz: - > 9750000000"});
  }

  // la pagina e' una sola, riusata a ogni apertura: conta quello che mostrava all'ultima load ()
  void openedAgain ()
  {
    Bench b {saved ("sdrplay", "9.75e+09")};
    b.settings->setValue ("NBM/Sdr/Backend", "kiwisdr");      // dalla finestra «Sorgente SDR in ricezione»
    b.settings->setValue ("NBM/Sdr/LoOffsetHz", 0.0);
    b.before = b.sdr ();
    QVERIFY (!b.page->save ());
    QCOMPARE (b.changed (), QString {});
    b.page->load ();
    QCOMPARE (b.source ().currentData ().toString (), QString {"kiwisdr"});
    choose (b.source (), "tci");
    b.lo ().setValue (10);
    b.page->load ();                                          // Annulla
    QVERIFY (!b.page->save ());
    QCOMPARE (b.changed (), QString {});
  }

  // tutte le sorgenti della finestra, con gli stessi nomi; lunghi, ma non allargano la pagina
  void theListOfTheWindow ()
  {
    Bench unknown {saved ("airspy2", "0")};
    QCOMPARE (unknown.source ().currentText (), QString {"airspy2"});
    Bench b {saved ("kiwisdr-audio", "0")};
    auto& box = b.source ();
    QStringList keys;
    for (int i = 0; i < box.count (); ++i)
      {
        keys << box.itemData (i).toString ();
        QCOMPARE (box.itemText (i), nbm::iqsources::label (keys.last ()));
      }
    QCOMPARE (keys, nbm::iqsources::names ());
    int const text = box.fontMetrics ().horizontalAdvance (box.currentText ());
    QVERIFY2 (box.minimumSizeHint ().width () < text / 2, qPrintable (QString::number (box.minimumSizeHint ().width ())));
    QVERIFY (box.view ()->minimumWidth () > box.minimumSizeHint ().width ());
    QVERIFY (box.toolTip ().contains (box.currentText ().toHtmlEscaped ()));
    bool shortName = false;
    for (auto * l : b.page->findChildren<QLabel *> ("nbmQoNodeSub")) shortName |= l->text () == QStringLiteral ("KiwiSDR audio · 96 kS/s");
    QVERIFY (shortName);
  }

  // un motore nuovo in makeIqBackend va anche nell'elenco, con un nome leggibile
  void everyEngineIsListed ()
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/Audio/NbmSdrInput.cpp")};
    QVERIFY (f.open (QIODevice::ReadOnly));
    auto body = QString::fromUtf8 (f.readAll ());
    body = body.mid (body.indexOf ("makeIqBackend (QString const& name)"));
    body = body.left (body.indexOf ("return {};"));
    QStringList engines;
    auto it = QRegularExpression {"name == \"([^\"]+)\""}.globalMatch (body);
    while (it.hasNext ()) engines << it.next ().captured (1);
    auto listed = allSources ();
    listed.removeLast ();
    engines.sort ();
    listed.sort ();
    QCOMPARE (engines, listed);
    for (auto const& n : listed)
      {
        auto const name = nbm::iqsources::shortLabel (n);
        QVERIFY2 (nbm::iqsources::label (n) != n && !name.isEmpty () && !name.contains ('('), qPrintable (n));
      }
    QCOMPARE (nbm::iqsources::shortLabel ("airspy2"), QString {"airspy2"});
  }
};

QTEST_MAIN (TestNbmQo100Page)
#include "test_nbm_qo100_page.moc"
