// IC8TEM-Claude (22/12, voce 560, IW1DQS riferito da IC8TEM: «poter usare il precedente adif di un altro programma per ft8
// (opzionale, perché non tutti vogliono questo)»): parte pura (logbook/NbmOtherAdif.hpp) e finestra. La lettura vera e'
// provata in test_worked_before_adif (nbm_other_adif_*).
#include <QtTest>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QTemporaryDir>

#include "logbook/NbmOtherAdif.hpp"
#include "widgets/NbmOtherAdifDialog.hpp"

using namespace nbm::otheradif;

class TestNbmOtherAdif final : public QObject
{
  Q_OBJECT

  static void write (QString const& path, QByteArray const& bytes, QDateTime const& when = {})
  {
    QVERIFY (QDir {}.mkpath (QFileInfo {path}.absolutePath ()));
    QFile f {path};
    QVERIFY (f.open (QIODevice::ReadWrite | QIODevice::Truncate));
    f.write (bytes);
    f.flush ();
    if (when.isValid ()) QVERIFY (f.setFileTime (when, QFileDevice::FileModificationTime));
  }

private slots:
  void stateFollowsTheHistoryList ()
  {
    QTemporaryDir dir;
    auto const a = dir.filePath ("a.adi"), b = dir.filePath ("b.adi");
    auto s = state ({}, {});
    QVERIFY (!s.on && s.path.isEmpty () && !s.others);          // di serie: spenta
    s = state ({}, a);
    QVERIFY (!s.on);                                            // spenta, ma ricorda il file
    QCOMPARE (s.path, a);
    s = state ({b, a}, a);
    QVERIFY (s.on);
    QCOMPARE (s.others, 1);
    s = state ({b, a}, {});                                     // fonte scelta prima di questa opzione
    QVERIFY (s.on);
    QCOMPARE (s.path, b);
    s = state ({b}, a);
    QVERIFY (!s.on && s.path == a && s.others == 1);
  }

  void applyTouchesOnlyItsFile ()
  {
    QTemporaryDir dir;
    auto const a = dir.filePath ("a.adi"), b = dir.filePath ("b.adi"), c = dir.filePath ("c.adi");
    QCOMPARE (apply ({}, {}, true, a), QStringList {a});
    QCOMPARE (apply ({b, a}, a, false, a), QStringList {b});     // spenta: le altre fonti restano
    QCOMPARE (apply ({b, a}, a, true, c), (QStringList {b, c})); // cambiato file: il vecchio esce
    QCOMPARE (apply ({b, a}, a, true, b), QStringList {b});      // scelto uno gia' in lista: niente doppioni
    QCOMPARE (apply ({b, a}, a, true, a), (QStringList {b, a})); // niente cambia
    QCOMPARE (apply ({b, a}, a, true, {}), (QStringList {b, a}));
    QCOMPARE (apply ({}, a, false, a), QStringList {});
  }

  void sameFileInOtherWords ()
  {
    QTemporaryDir dir;
    auto const a = dir.filePath ("a.adi");
    write (a, "x");
    QVERIFY (sameFile (a, dir.path () + "/./a.adi"));
    QVERIFY (sameFile (a, QDir::toNativeSeparators (a)));
#ifdef Q_OS_WIN
    QVERIFY (sameFile (a, a.toUpper ()));
#endif
    QVERIFY (!sameFile (a, dir.filePath ("b.adi")));
    QVERIFY (!sameFile ({}, {}));
  }

  void candidatesNewestFirst ()
  {
    QTemporaryDir dir;
    auto const now = QDateTime::currentDateTime ();
    write (dir.filePath ("WSJT-X/wsjtx_log.adi"), "<call:5>K1ABC<eor>", now.addDays (-3));
    write (dir.filePath ("JTDX - 817/wsjtx_log.adi"), "<call:5>K1ABC<eor>", now.addDays (-1));
    write (dir.filePath ("JTDX/wsjtx_log.adi"), "");                       // vuoto: non si propone
    write (dir.filePath ("NBMODES-IC8TEM/nbmodes_log.adi"), "<call:5>K1ABC<eor>", now);
    write (dir.filePath ("mshv/MSHV_276/log/mshvlog.adi"), "<call:5>K1ABC<eor>", now.addDays (-2));
    auto const found = candidates ({dir.filePath ("mshv/MSHV_276"), dir.filePath ("mshv/none")}, dir.path ());
    QStringList labels;
    for (auto const& c : found) labels << c.label;
    QCOMPARE (labels, (QStringList {"JTDX (817)", "MSHV (MSHV_276)", "WSJT-X"}));
    QVERIFY (candidates ({}, dir.filePath ("niente")).isEmpty ());
  }

  void emptyLogIsRecognised ()
  {
    QTemporaryDir dir;
    QVERIFY (!logHasQsos (dir.filePath ("manca.adi")));
    write (dir.filePath ("testa.adi"), "ADIF Export\n<adif_ver:5>3.1.8\n<programid:6>WSJT-X\n<eoh>\n");
    QVERIFY (!logHasQsos (dir.filePath ("testa.adi")));
    write (dir.filePath ("pieno.adi"), "ADIF Export\n<eoh>\n<CALL:5>K1ABC <eor>\n");
    QVERIFY (logHasQsos (dir.filePath ("pieno.adi")));
  }

  void proposedOnlyOnceAndOnlyWithoutLog ()
  {
    QVERIFY (shouldPropose ({}));
    Ask a; a.asked = true; QVERIFY (!shouldPropose (a));
    a = {}; a.sources = true; QVERIFY (!shouldPropose (a));
    a = {}; a.logHasQsos = true; QVERIFY (!shouldPropose (a));   // chi aggiorna col log pieno non vede niente
    a = {}; a.otherWindow = true; QVERIFY (!shouldPropose (a));
    a = {}; a.testMode = true; QVERIFY (!shouldPropose (a));
  }

  void sharedReadLeavesTheFileFree ()
  {
    QTemporaryDir dir;
    auto const a = dir.filePath (QString::fromUtf8 ("log perché è.adi")), b = dir.filePath ("b.adi");
    write (a, "0123456789");
    {
      QFile f;
      QVERIFY (openSharedRead (f, a));
      QCOMPARE (f.size (), qint64 (10));
      QVERIFY (f.seek (4));
      QCOMPARE (f.read (3), QByteArray {"456"});
      QVERIFY (!f.isWritable ());
      QVERIFY (QFile::rename (a, b));      // l'altro programma puo' cambiargli nome mentre si legge
      QFile w {b};
      QVERIFY (w.open (QIODevice::WriteOnly | QIODevice::Append));
      QCOMPARE (w.write ("X"), qint64 (1));
    }
    QVERIFY (QFile::remove (b));           // chiuso davvero
    QFile none;
    QVERIFY (!openSharedRead (none, dir.filePath ("manca.adi")));
    QVERIFY (!none.errorString ().isEmpty ());
  }

  void dialogChoices_data ()
  {
    QTest::addColumn<bool> ("proposal");
    QTest::addColumn<bool> ("on");
    QTest::addColumn<QString> ("button");
    QTest::addColumn<int> ("choice");
    using C = nbm::OtherAdifDialog::Choice;
    QTest::newRow ("proposta, usa") << true << false << "nbmOtherAdifUse" << int (C::Use);
    QTest::newRow ("proposta, importa") << true << false << "nbmOtherAdifImport" << int (C::Import);
    QTest::newRow ("proposta, no") << true << false << "nbmOtherAdifOff" << int (C::Nothing);
    QTest::newRow ("proposta, chiusa") << true << false << "" << int (C::Nothing);
    QTest::newRow ("menu acceso, spegni") << false << true << "nbmOtherAdifOff" << int (C::Off);
    QTest::newRow ("menu acceso, chiusa") << false << true << "" << int (C::Nothing);
    QTest::newRow ("menu spento, chiudi") << false << false << "nbmOtherAdifOff" << int (C::Nothing);
  }

  void dialogChoices ()
  {
    QFETCH (bool, proposal);
    QFETCH (bool, on);
    QFETCH (QString, button);
    QFETCH (int, choice);
    QTemporaryDir dir;
    auto const file = dir.filePath ("wsjtx_log.adi"), own = dir.filePath ("nbmodes_log.adi");
    write (file, "<call:5>K1ABC<eor>");
    write (own, "<call:5>K1ABC<eor>");
    nbm::OtherAdifDialog::Setup s;
    s.proposal = proposal;
    s.state.on = on;
    if (on) s.state.path = file;
    s.found = {{"WSJT-X", file}, {"NBMODES", own}};   // il log di NBMODES non si offre
    s.ownLog = own;
    int calls {0}, got {-1};
    QString path;
    nbm::OtherAdifDialog dlg {s, [&] (nbm::OtherAdifDialog::Choice c, QString const& p) {++calls; got = int (c); path = p;}};
    QCOMPARE (dlg.findChild<QComboBox *> ("nbmOtherAdifFiles")->count (), 1);
    dlg.show ();
    if (button.isEmpty ()) dlg.close ();
    else dlg.findChild<QPushButton *> (button)->click ();
    QCOMPARE (calls, 1);
    QCOMPARE (got, choice);
    QCOMPARE (path, file);
    QVERIFY (!dlg.isVisible ());
  }

  // voce 805: «solo letto» non si dice del file in cui si aggiungono anche i QSO nuovi
  void dialogSaysWhenNewQsosGoThere ()
  {
    QTemporaryDir dir;
    auto const a = dir.filePath ("a.adi"), b = dir.filePath ("b.adi");
    write (a, "<call:5>K1ABC<eor>");
    write (b, "<call:5>K1ABC<eor>");
    nbm::OtherAdifDialog::Setup s;
    s.state.on = true;
    s.state.path = a;
    s.found = {{"WSJT-X", b}};
    {
      nbm::OtherAdifDialog dlg {s, {}};
      QVERIFY (dlg.findChild<QLabel *> ("nbmOtherAdifAppend")->isHidden ());     // di serie
    }
    s.append = a;
    nbm::OtherAdifDialog dlg {s, {}};
    auto * const files = dlg.findChild<QComboBox *> ("nbmOtherAdifFiles");
    auto * const label = dlg.findChild<QLabel *> ("nbmOtherAdifAppend");
    files->setCurrentIndex (files->findData (a));
    QVERIFY (!label->isHidden ());
    files->setCurrentIndex (files->findData (b));                                // un altro file: solo letto
    QVERIFY (label->isHidden ());
  }

  void dialogWithoutLogsAsksForAFile ()
  {
    nbm::OtherAdifDialog dlg {{}, {}};
    QVERIFY (!dlg.findChild<QPushButton *> ("nbmOtherAdifUse")->isEnabled ());
    QVERIFY (!dlg.findChild<QPushButton *> ("nbmOtherAdifImport")->isEnabled ());
    QVERIFY (dlg.findChild<QPushButton *> ("nbmOtherAdifBrowse")->isEnabled ());
  }
};

QTEST_MAIN (TestNbmOtherAdif)
#include "test_nbm_other_adif.moc"
