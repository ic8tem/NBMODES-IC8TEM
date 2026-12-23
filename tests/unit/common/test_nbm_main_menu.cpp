// IC8TEM-Claude (16/12, voce 400, IC8TEM: «tutte le viste, unico menu»): i menu della barra dentro «☰», Automatismi in
// testa, nessuna voce persa o doppia, scorciatoie dei sottomenu che scattano ancora (widgets/NbmMainMenu.hpp).

#include <memory>

#include <QtTest>
#include <QDir>
#include <QFile>
#include <QHash>
#include <QLineEdit>
#include <QMainWindow>
#include <QMap>
#include <QPushButton>
#include <QRegularExpression>
#include <QToolButton>
#include <QTranslator>
#include <QVBoxLayout>
#include <QXmlStreamReader>

#include "HelpText.hpp"
#include "widgets/NbmHaltKey.hpp"
#include "widgets/NbmMainMenu.hpp"

namespace
{
  // quante volte ogni voce (non separatore, non titolo di menu) si raggiunge partendo dalle voci date
  void count (QList<QAction *> const& actions, QHash<QAction *, int>& seen)
  {
    for (auto * a : actions)
      {
        if (a->isSeparator ()) continue;
        if (a->menu ()) count (a->menu ()->actions (), seen);
        else ++seen[a];
      }
  }

  struct Window
  {
    QMainWindow w;
    QMenu * automation {new QMenu {QStringLiteral ("Automatismi"), &w}};
    QStringList titles {"File", "Vista", "Decodifica", "Accessori", "Strumenti", "Profili", "Aiuto"};
    QList<QAction *> entries;
    QAction * nested {nullptr};
    QAction * direct {nullptr};

    Window ()
    {
      for (auto const& t : titles)
        {
          auto * m = w.menuBar ()->addMenu (t);
          entries << m->addAction (t + " 1") << m->addAction (t + " 2");
        }
      auto * file = w.menuBar ()->actions ().first ()->menu ();
      direct = entries.first ();
      direct->setShortcut (QKeySequence {"Ctrl+O"});
      auto * save = file->addMenu ("Salva");
      nested = save->addAction ("Salva tutto");
      nested->setShortcut (QKeySequence {"Ctrl+T"});
      entries << nested << automation->addAction ("Multi Answer") << automation->addAction ("Wait and Pounce");
    }

    bool activate ()
    {
      w.show ();
      w.activateWindow ();
      w.setFocus ();
      return QTest::qWaitForWindowActive (&w);
    }
  };

  // come si leggono 'wanted' nella lingua di un file .ts (contesto MainWindow); senza traduzione resta l'inglese
  QHash<QString, QString> inLanguage (QString const& path, QStringList const& wanted)
  {
    QHash<QString, QString> words;
    for (auto const& w : wanted) words[w] = w;
    if (path.isEmpty ()) return words;
    QFile file {path};
    if (!file.open (QIODevice::ReadOnly)) return {};
    QXmlStreamReader xml {&file};
    bool mainWindow = false;
    QString source;
    while (!xml.atEnd ())
      {
        if (QXmlStreamReader::StartElement != xml.readNext ()) continue;
        if (xml.name () == QLatin1String {"name"}) mainWindow = xml.readElementText () == QLatin1String {"MainWindow"};
        else if (mainWindow && xml.name () == QLatin1String {"source"}) source = xml.readElementText ();
        else if (mainWindow && xml.name () == QLatin1String {"translation"} && words.contains (source))
          {
            bool const good = !xml.attributes ().hasAttribute ("type");
            auto const text = xml.readElementText (QXmlStreamReader::IncludeChildElements);
            if (good && !text.isEmpty ()) words[source] = text;
          }
      }
    return xml.hasError () ? QHash<QString, QString> {} : words;
  }

  // il testo di un sorgente, senza i commenti: una riga commentata non conta
  QString source (char const * name)
  {
    QFile file {QStringLiteral (NBM_SOURCE_DIR "/") + QLatin1String {name}};
    if (!file.open (QIODevice::ReadOnly | QIODevice::Text)) return {};
    return QString::fromUtf8 (file.readAll ()).remove (QRegularExpression {"(?:^|(?<=[\\s;{}),]))//[^\\n]*"});
  }

  // nome -> testo inglese dei pulsanti che nella finestra vera hanno una lettera Alt+: quelli di mainwindow.ui, con i testi
  // che la disposizione NBMODES cambia (nbmBuildMockupLayout)
  QMap<QString, QString> buttonsWithALetter ()
  {
    QMap<QString, QString> all;
    QFile file {QStringLiteral (NBM_SOURCE_DIR "/widgets/mainwindow.ui")};
    if (!file.open (QIODevice::ReadOnly)) return {};
    QXmlStreamReader xml {&file};
    QStringList inside;                                   // i widget aperti, l'ultimo e' quello delle proprieta'
    while (!xml.atEnd ())
      {
        auto const token = xml.readNext ();
        if (xml.name () == QLatin1String {"widget"})
          {
            if (QXmlStreamReader::StartElement == token)
              {
                auto const kind = xml.attributes ().value ("class").toString ();
                inside << (kind.contains ("Button") || kind.contains ("CheckBox") ? xml.attributes ().value ("name").toString () : QString {});
              }
            else if (QXmlStreamReader::EndElement == token) inside.removeLast ();
          }
        else if (QXmlStreamReader::StartElement == token && xml.name () == QLatin1String {"property"}
                 && xml.attributes ().value ("name") == QLatin1String {"text"} && !inside.isEmpty () && !inside.last ().isEmpty ())
          {
            xml.readNextStartElement ();
            all[inside.last ()] = xml.readElementText ();
          }
      }
    if (xml.hasError ()) return {};
    auto const text = source ("widgets/mainwindow_nbmlayout.cpp");
    int const from = text.indexOf ("void MainWindow::nbmBuildMockupLayout (");
    auto const layout = text.mid (from, text.indexOf ("\n}\n", from) - from);
    auto it = QRegularExpression {"ui->(\\w+)->setText \\(tr \\(\"([^\"]*)\"\\)\\);"}.globalMatch (layout);
    while (it.hasNext ())
      {
        auto const m = it.next ();
        if (all.contains (m.captured (1))) all[m.captured (1)] = m.captured (2);
      }
    QMap<QString, QString> letters;
    for (auto b = all.cbegin (); b != all.cend (); ++b)
      {
        auto const key = QKeySequence::mnemonic (b.value ());
        if (!key.isEmpty () && QChar (key[0] & ~int (Qt::KeyboardModifierMask)).isLetter ()) letters[b.key ()] = b.value ();
      }
    return letters;
  }

  // voce 578: una finestra che, come quella di NBMODES, usa da se' alcune lettere Alt+ (keyPressEvent), con un campo, il
  // pulsante «&Stop» e una voce con la scorciatoia Alt+X
  struct LetterWindow final
    : QMainWindow
  {
    QString mode {"FT8"};
    QStringList keys;                       // arrivate alla finestra
    QStringList fieldKeys;                  // arrivate al campo
    QLineEdit * field {new QLineEdit {"K1ABC"}};
    QWidget * strip {new QWidget};          // la striscia dei pulsanti: in WSPR si nasconde tutta
    QList<QPushButton *> buttons;
    QPushButton * stop {nullptr};
    QMenu * root {nullptr};
    QAction * decodeAll {nullptr};

    explicit LetterWindow (QStringList const& titles, QStringList const& commands = {"&Stop"})
    {
      auto * page = new QWidget;
      auto * box = new QVBoxLayout {page};
      box->addWidget (field);
      field->installEventFilter (this);
      box->addWidget (strip);
      auto * row = new QVBoxLayout {strip};
      for (auto const& text : commands) {buttons << new QPushButton {text}; row->addWidget (buttons.last ());}
      stop = buttons.first ();
      setCentralWidget (page);
      for (auto const& title : titles) menuBar ()->addMenu (title)->addAction (title + " 1");
      decodeAll = menuBar ()->actions ().first ()->menu ()->addAction ("Decode all");
      decodeAll->setShortcut (QKeySequence {"Alt+X"});
      root = nbm::mainmenu::collapse (menuBar (), nullptr, "☰ Menu",
                                      [this] (int key) {return nbm::mainmenu::windowUses (key, mode);});
      nbm::mainmenu::bindShortcuts (this, root);
    }

    bool activate ()
    {
      show ();
      activateWindow ();
      field->setFocus ();
      return QTest::qWaitForWindowActive (this);
    }

    // titolo del menu aperto da Alt+lettera, vuoto se non si apre niente; poi lo chiude
    QString opened (Qt::Key key, QWidget * where = nullptr)
    {
      if (!where) where = field;
      where->setFocus ();
      QTest::keyClick (where, key, Qt::AltModifier);
      QCoreApplication::processEvents ();
      auto const title = root->isVisible () && root->activeAction () ? root->activeAction ()->text () : QString {};
      if (root->activeAction () && root->activeAction ()->menu ()) root->activeAction ()->menu ()->hide ();
      root->hide ();
      return title;
    }

    void keyPressEvent (QKeyEvent * e) override
    {
      if (Qt::AltModifier == e->modifiers () && Qt::Key_Alt != e->key ()) keys << QKeySequence {e->key ()}.toString ();
      QMainWindow::keyPressEvent (e);
    }

    bool eventFilter (QObject * o, QEvent * event) override
    {
      if (field == o && QEvent::KeyPress == event->type ())
        {
          auto const& e = *static_cast<QKeyEvent *> (event);
          if (Qt::AltModifier == e.modifiers () && Qt::Key_Alt != e.key ()) fieldKeys << QKeySequence {e.key ()}.toString ();
        }
      return QMainWindow::eventFilter (o, event);
    }
  };
}

class TestNbmMainMenu final
  : public QObject
{
  Q_OBJECT

private:
  Q_SLOT void oneMenuInTheBar ()
  {
    Window x;
    auto * root = nbm::mainmenu::collapse (x.w.menuBar (), x.automation, "☰ Menu");
    QCOMPARE (x.w.menuBar ()->actions ().size (), 1);
    QCOMPARE (x.w.menuBar ()->actions ().first (), root->menuAction ());
    QCOMPARE (root->objectName (), QString {"nbmMenuMain"});

    // Automatismi, una riga, poi i menu di prima nello stesso ordine
    auto const acts = root->actions ();
    QCOMPARE (acts.size (), 2 + x.titles.size ());
    QCOMPARE (acts.at (0), x.automation->menuAction ());
    QVERIFY (acts.at (1)->isSeparator ());
    for (int i = 0; i < x.titles.size (); ++i) QCOMPARE (acts.at (2 + i)->text (), x.titles.at (i));
  }

  Q_SLOT void nothingLostNothingTwice ()
  {
    Window x;
    auto * root = nbm::mainmenu::collapse (x.w.menuBar (), x.automation, "☰ Menu");
    QHash<QAction *, int> seen;
    count (root->actions (), seen);
    QCOMPARE (seen.size (), x.entries.size ());
    for (auto * a : x.entries) QCOMPARE (seen.value (a), 1);
  }

  Q_SLOT void sameMenuFromTheButton ()
  {
    Window x;
    auto * root = nbm::mainmenu::collapse (x.w.menuBar (), x.automation, "☰ Menu");
    QToolButton button;
    button.setMenu (root);
    QCOMPARE (button.menu (), root);
  }

  Q_SLOT void altLetterOfTheOldTitlesStillOpensThem ()
  {
    Window x;
    auto * view = x.w.menuBar ()->actions ().at (1);
    view->setText ("&Vista");
    auto * root = nbm::mainmenu::collapse (x.w.menuBar (), x.automation, "☰ Menu");
    QVERIFY (x.activate ());

    QTest::keyClick (&x.w, Qt::Key_V, Qt::AltModifier);
    QTRY_VERIFY (root->isVisible ());
    QCOMPARE (root->activeAction (), view);
    view->menu ()->hide ();
    root->hide ();

    // con la barra nascosta (viste compatta e MSHV) non faceva niente e non fa niente
    x.w.menuBar ()->hide ();
    QTest::keyClick (&x.w, Qt::Key_V, Qt::AltModifier);
    QTest::qWait (50);
    QVERIFY (!root->isVisible ());
  }

  // IC8TEM-Claude (22/12, voce 568, IK0NHT): gli stessi menu anche nella barra, senza toglierli da «☰»
  Q_SLOT void rowShowsTheSameMenus ()
  {
    Window x;
    auto * bar = x.w.menuBar ();
    auto * root = nbm::mainmenu::collapse (bar, x.automation, "☰ Menu");
    auto const before = root->actions ();
    nbm::mainmenu::setRow (bar, root, true);
    nbm::mainmenu::setRow (bar, root, true);   // due volte: nessun doppione
    QCOMPARE (bar->actions ().size (), 2 + x.titles.size ());
    QCOMPARE (bar->actions ().first (), root->menuAction ());   // ☰ Menu resta primo
    QCOMPARE (bar->actions ().mid (1), nbm::mainmenu::rowEntries (root));
    QCOMPARE (root->actions (), before);
    nbm::mainmenu::setRow (bar, root, false);
    QCOMPARE (bar->actions ().size (), 1);
    QCOMPARE (root->actions (), before);
    for (int i = 0; i < x.titles.size (); ++i) QCOMPARE (root->actions ().at (2 + i)->text (), x.titles.at (i));
    QCOMPARE (nbm::mainmenu::withoutLetter ("&Chat && Cluster"), QString {"Chat && Cluster"});
  }

  // Alt+lettera apre la voce nella barra; se la lettera e' di un pulsante che si vede, resta del pulsante
  Q_SLOT void rowKeepsTheLetters ()
  {
    LetterWindow w {{"&File", "&Strumenti"}};
    nbm::mainmenu::setRow (w.menuBar (), w.root, true);
    QVERIFY (w.activate ());
    QSignalSpy stop {w.stop, &QPushButton::clicked};
    for (int i = 1; i <= 3; ++i)
      {
        QTest::keyClick (w.field, Qt::Key_S, Qt::AltModifier);
        QTRY_COMPARE (stop.size (), i);   // da tastiera Qt fa scattare il clic 100 ms dopo
      }
    auto * file = nbm::mainmenu::rowEntries (w.root).at (0);
    for (int i = 0; i < 3; ++i)
      {
        w.field->setFocus ();
        QTest::keyClick (w.field, Qt::Key_F, Qt::AltModifier);
        QTRY_VERIFY (file->menu ()->isVisible ());
        QVERIFY (!w.root->isVisible ());
        QCOMPARE (w.menuBar ()->activeAction (), file);
        QTest::qWait (50);   // chiuso nell'istante in cui si apre, Qt non da' piu' le scorciatoie: nessuno e' cosi' svelto
        file->menu ()->hide ();
        w.menuBar ()->setActiveAction (nullptr);
      }
    // dentro «☰» aperto le lettere ci sono ancora; chiuso, la barra torna senza
    w.root->popup (w.mapToGlobal (QPoint {0, 0}));
    QCOMPARE (file->text (), QString {"&File"});
    w.root->hide ();
    QCOMPARE (file->text (), QString {"File"});
    nbm::mainmenu::setRow (w.menuBar (), w.root, false);
    QCOMPARE (w.opened (Qt::Key_F), QString {"&File"});   // spenta: di nuovo dentro ☰
  }

  Q_SLOT void shortcutsInSubmenusStillWork ()
  {
    Window x;
    auto * root = nbm::mainmenu::collapse (x.w.menuBar (), x.automation, "☰ Menu");
    QVERIFY (x.activate ());
    QSignalSpy direct {x.direct, &QAction::triggered};
    QSignalSpy nested {x.nested, &QAction::triggered};

    nbm::mainmenu::bindShortcuts (&x.w, root);
    nbm::mainmenu::bindShortcuts (&x.w, root);   // due volte: nessun doppione (se no Qt la dice ambigua e non scatta)
    QTest::keyClick (&x.w, Qt::Key_O, Qt::ControlModifier);
    QTest::keyClick (&x.w, Qt::Key_T, Qt::ControlModifier);
    QCOMPARE (direct.size (), 1);
    QCOMPARE (nested.size (), 1);

    // anche con la barra nascosta (viste compatta e MSHV)
    x.w.menuBar ()->hide ();
    QTest::keyClick (&x.w, Qt::Key_O, Qt::ControlModifier);
    QTest::keyClick (&x.w, Qt::Key_T, Qt::ControlModifier);
    QCOMPARE (direct.size (), 2);
    QCOMPARE (nested.size (), 2);
  }

  // voce 578: in tedesco «&Zubehör» prendeva Alt+Z (riavvio del decoder fermo), in olandese «&Bestand» Alt+B (Best S+P,
  // solo in FT4), in italiano «&Accessori» Alt+A (stazioni attive, solo in Q65)
  Q_SLOT void aCommandOfTheWindowKeepsItsLetter ()
  {
    LetterWindow x {{"&Zubehör", "&Bestand", "&Accessori", "&Kiegészítők", "&Vista"}};
    QVERIFY (x.activate ());
    QCOMPARE (x.opened (Qt::Key_Z), QString {});
    QCOMPARE (x.keys, QStringList {"Z"});
    QCOMPARE (x.opened (Qt::Key_B), QString {"&Bestand"});
    QCOMPARE (x.opened (Qt::Key_A), QString {"&Accessori"});
    QCOMPARE (x.opened (Qt::Key_K), QString {"&Kiegészítők"});
    x.mode = "FT4";
    QCOMPARE (x.opened (Qt::Key_B), QString {});
    x.mode = "Q65";
    QCOMPARE (x.opened (Qt::Key_A), QString {});
    x.mode = "JTTY";
    QCOMPARE (x.opened (Qt::Key_K), QString {});
    QCOMPARE (x.keys, (QStringList {"Z", "B", "A", "K"}));
    QCOMPARE (x.opened (Qt::Key_V), QString {"&Vista"});
    QCOMPARE (x.field->text (), QString {"K1ABC"});
  }

  Q_SLOT void aButtonOrAnEntryKeepsItsLetter ()
  {
    LetterWindow x {{"&File", "&Strumenti", "E&xtras", "&Help"}};
    QVERIFY (x.activate ());
    QSignalSpy stopped {x.stop, &QPushButton::clicked};
    QSignalSpy decoded {x.decodeAll, &QAction::triggered};
    QCOMPARE (x.opened (Qt::Key_S), QString {});
    QTRY_COMPARE (stopped.size (), 1);
    QCOMPARE (x.opened (Qt::Key_X), QString {});
    QCOMPARE (decoded.size (), 1);
    QCOMPARE (x.opened (Qt::Key_H), QString {});
    QCOMPARE (x.opened (Qt::Key_F), QString {"&File"});
  }

  // in italiano «&Accessori» e «&Aiuto»: dalla voce 400 Alt+A non apriva nessuno dei due
  Q_SLOT void betweenTwoMenusTheFirstKeepsTheLetter ()
  {
    LetterWindow x {{"&File", "&Accessori", "&Aiuto"}};
    QVERIFY (x.activate ());
    QCOMPARE (x.opened (Qt::Key_A), QString {"&Accessori"});
    QCOMPARE (x.opened (Qt::Key_A), QString {"&Accessori"});
  }

  // Alt+A in italiano accendeva il Tune: i pulsanti che vanno in aria o fermano la ricezione non hanno lettera. Chi ne da'
  // una a un pulsante la vede qui, e la prova nelle altre lingue la conosce da sola
  Q_SLOT void onlyTheseButtonsHaveALetter ()
  {
    auto const buttons = buttonsWithALetter ();
    QVERIFY (!buttons.contains ("tuneButton"));
    QCOMPARE (QStringList {buttons.keys ()}, (QStringList {"EraseButton", "logQSOButton", "lookupButton", "stopButton"}));
  }

  // il tasto arriva dov'e' il cursore: Alt+J e Alt+K di JTTY li prende il campo del testo, non la finestra. Tornati in un
  // modo che non usa la lettera, il menu si apre di nuovo
  Q_SLOT void theKeyReachesTheFieldAndTheMenuComesBack ()
  {
    LetterWindow x {{"&Accessori", "A&juda"}};
    QVERIFY (x.activate ());
    x.mode = "Q65";
    QCOMPARE (x.opened (Qt::Key_A), QString {});
    QCOMPARE (x.fieldKeys, QStringList {"A"});
    x.mode = "JTTY";
    QCOMPARE (x.opened (Qt::Key_J), QString {});
    QCOMPARE (x.fieldKeys, (QStringList {"A", "J"}));
    x.mode = "FT8";
    QCOMPARE (x.opened (Qt::Key_A), QString {"&Accessori"});
    QCOMPARE (x.opened (Qt::Key_J), QString {"A&juda"});
  }

  // in WSPR Cancella, Ricerca e Log QSO sono nascosti: in francese Alt+E («&Effacer» e «Aid&e») torna al menu
  Q_SLOT void aHiddenButtonGivesTheLetterBack ()
  {
    LetterWindow x {{"&File", "Aid&e"}, {"&Stop", "&Effacer"}};
    QVERIFY (x.activate ());
    auto * erase = x.buttons.at (1);
    QSignalSpy erased {erase, &QPushButton::clicked};
    QCOMPARE (x.opened (Qt::Key_E), QString {});
    QTRY_COMPARE (erased.size (), 1);
    x.strip->hide ();
    QCOMPARE (x.opened (Qt::Key_E), QString {"Aid&e"});
    x.strip->show ();
    QCOMPARE (x.opened (Qt::Key_E), QString {});
    QTRY_COMPARE (erased.size (), 2);
    erase->setEnabled (false);
    QCOMPARE (x.opened (Qt::Key_E), QString {"Aid&e"});
    erase->setEnabled (true);
    QCOMPARE (x.opened (Qt::Key_E), QString {});
    QTRY_COMPARE (erased.size (), 3);
  }

  // l'aiuto F3 prometteva quattro lettere che in NBMODES non ci sono: Decode, Monitor, Enable TX e Tune
  Q_SLOT void theHelpNamesOnlyRealLetters ()
  {
    auto const help = Radio::HelpText::keyboardShortcuts ();
    for (auto const * gone : {"Alt+D", "Alt+M", "Alt+N", "Alt+T"}) QVERIFY2 (!help.contains (gone), gone);
    for (auto const * kept : {"Alt+C", "Alt+E", "Alt+H", "Alt+S", "Alt+Z", "Shift+D", "Ctrl+Shift+R"}) QVERIFY2 (help.contains (kept), kept);
    QCOMPARE (help.count ("<tr>"), help.count ("</tr>"));
    // voce 708: F1 apre il nostro manuale
    QCOMPARE (help.count ("<b>F1</b></td><td>NBMODES manual (Alt: transmit Tx6)</td></tr>"), 1);
    QVERIFY (!help.contains ("Online User"));
  }

  // voce 687: con la lingua cambiano le lettere dei pulsanti, e l'aiuto deve dire quelle vere
  Q_SLOT void theHelpFollowsTheLanguage ()
  {
    class Words final : public QTranslator
    {
    public:
      QMap<QString, QString> words;
      bool isEmpty () const override {return false;}
      QString translate (char const *, char const * source, char const *, int) const override {return words.value (QString::fromUtf8 (source));}
    };
    auto const help = [] (QMap<QString, QString> const& words) {
        Words t;
        t.words = words;
        QCoreApplication::installTranslator (&t);
        auto const text = Radio::HelpText::keyboardShortcuts ();
        QCoreApplication::removeTranslator (&t);
        return text;
      };
    auto const row = [] (QString const& text, char const * letter) {
        return QRegularExpression {QStringLiteral ("<b>Alt\\+%1\\s*</b></td><td>([^<]*)</td>").arg (letter)}.match (text).captured (1);
      };
    auto const en = Radio::HelpText::keyboardShortcuts ();
    QCOMPARE (row (en, "E"), QString {"Erase"});
    QCOMPARE (row (en, "C"), QString {"Cycle CQ response mode"});
    QCOMPARE (row (en, "R"), QString {"Set Tx4 message to RR73"});
    auto const it = help ({{"&Erase", "&Cancella"}, {"&Stop", "&Stop"}, {"Log &QSO", "Log &QSO"}, {"&Lookup", "&Ricerca"}});
    QCOMPARE (row (it, "C"), QString {"Erase"});
    QCOMPARE (it.count ("<b>Alt+C"), 1);
    QCOMPARE (row (it, "E"), QString {});
    QCOMPARE (row (it, "R"), QString {});          // preme Ricerca, non mette RR73
    QCOMPARE (row (it, "S"), QString {"Stop monitoring"});
    QCOMPARE (row (it, "H"), QString {"Halt Tx"});
    QCOMPARE (it.count ("<tr>"), it.count ("</tr>"));
    // la lettera nuova di un pulsante e' quella vecchia di un altro; due pulsanti uguali non premono niente
    auto const swapped = help ({{"&Erase", "&Smazat"}, {"&Stop", "&Zastavit"}, {"Log &QSO", "Log (&Q)"}});
    QCOMPARE (row (swapped, "S"), QString {"Erase"});
    QCOMPARE (row (swapped, "Z"), QString {"Stop monitoring"});
    QCOMPARE (row (swapped, "Q"), QString {"Open \"Log QSO\" window"});
    auto const same = help ({{"&Erase", "&Zmazat"}, {"&Stop", "&Zastavit"}});
    for (auto const * none : {"Z", "S", "E"}) QCOMPARE (row (same, none), QString {});
  }

  // voce 708: F1 apre il manuale NBMODES, senza prendere il tasto a JTTY e ai tasti alternativi (niente scorciatoia vera)
  Q_SLOT void f1OpensOurManual ()
  {
    auto const window = source ("widgets/mainwindow.cpp").simplified ();
    int const from = window.indexOf ("case Qt::Key_F1:");
    QVERIFY (from >= 0);
    auto const body = window.mid (from, window.indexOf ("case Qt::Key_F2:", from) - from);
    int const alt = body.indexOf ("if(bAltF1F6)");
    int const tx6 = body.indexOf ("on_txb6_clicked()");
    int const manual = body.indexOf ("(\"nbmActManual\"))) manual->trigger ();");
    QVERIFY (alt >= 0 && tx6 > alt && manual > tx6);
    int const jtty = window.indexOf ("jtty_key_struck(e, this)");
    QVERIFY (jtty >= 0 && jtty < from);
    auto const layout = source ("widgets/mainwindow_nbmlayout.cpp").simplified ();
    QVERIFY (layout.contains ("root->addAction (manual);"));
    QVERIFY (layout.contains ("for (auto * menu : {root, ui->menuHelp}) connect (menu, &QMenu::aboutToShow, this, [this, manual]"));
    QVERIFY (!layout.contains ("manual->setShortcut"));
  }

  // le parole vere di ogni traduzione: in nessuna lingua un menu si apre al posto di un comando, e Alt+H ferma sempre la TX
  Q_SLOT void inEveryLanguageTheCommandWins_data ()
  {
    QTest::addColumn<QString> ("file");
    QTest::newRow ("en (sorgente)") << QString {};
    QDir const dir {QStringLiteral (NBM_SOURCE_DIR "/translations")};
    auto const files = dir.entryList ({"wsjtx_*.ts"}, QDir::Files);
    QVERIFY (files.size () > 30);
    for (auto const& name : files) QTest::newRow (qPrintable (name)) << dir.filePath (name);
  }

  Q_SLOT void inEveryLanguageTheCommandWins ()
  {
    QFETCH (QString, file);
    QStringList const menus {"&File", "&View", "&Decode", "&Accessories", "&Tools", "&Profiles", "&Help"};
    auto const buttons = buttonsWithALetter ();
    QStringList commands {buttons.value ("stopButton")};     // il primo prende il cursore, piu' sotto
    for (auto const& b : buttons) if (!commands.contains (b)) commands << b;
    QStringList const quiet {"Tune", "Tuning", "Enable TX", "Halt TX", "Monitor", "Decode"};
    auto const words = inLanguage (file, menus + commands + quiet);
    QCOMPARE (words.size (), menus.size () + commands.size () + quiet.size ());
    for (auto const& q : quiet) QVERIFY2 (QKeySequence::mnemonic (words[q]).isEmpty (), qPrintable (words[q]));
    QStringList titles, texts;
    for (auto const& m : menus) titles << words[m];
    for (auto const& c : commands) texts << words[c];
    // voce 620: due pulsanti con la stessa lettera non fanno niente, ne' uno ne' l'altro (tedesco «&Löschen» e «QSO &loggen»)
    QHash<QString, QString> taken;
    for (auto const& t : texts)
      {
        auto const letter = QKeySequence::mnemonic (t).toString ();
        // Alt+H ferma sempre la TX (voce 578): un pulsante con la H non la riceverebbe mai (ceco «Vy&hledat», indonesiano «&Hapus»)
        QVERIFY2 (letter != "Alt+H", qPrintable (t));
        QVERIFY2 (letter.isEmpty () || !taken.contains (letter), qPrintable (QString {"%1: «%2» e «%3»"}.arg (letter, taken.value (letter), t)));
        taken[letter] = t;
      }

    LetterWindow x {titles, texts};
    int halts = 0;
    nbm::HaltKey halt {[&halts] {++halts;}};
    QVERIFY (x.activate ());
    int pressed = 0;
    for (auto * b : x.buttons) connect (b, &QPushButton::pressed, [&pressed] {++pressed;});
    auto const letterOf = [] (QString const& text) {
      auto const key = QKeySequence::mnemonic (text);
      return key.isEmpty () ? 0 : key[0] & ~int (Qt::KeyboardModifierMask);
    };
    auto const check = [&] (int letter) {
      QString menu;
      for (auto const& t : titles) if (menu.isEmpty () && letterOf (t) == letter) menu = t;
      bool button = false;
      for (auto const& t : texts) button = button || letterOf (t) == letter;
      bool const own = nbm::mainmenu::windowUses (letter, x.mode);
      // Qt non preme di nuovo un pulsante finche' lo mostra ancora premuto (100 ms)
      for (auto * b : x.buttons) QTRY_VERIFY (!b->isDown ());
      halts = pressed = 0;
      x.keys.clear ();
      auto const opened = x.opened (Qt::Key (letter), x.stop);
      auto const what = QString {"%1 Alt+%2: menu «%3», pulsanti %4, tasti «%5», TX fermata %6"}.arg (x.mode).arg (QChar (letter))
        .arg (opened).arg (pressed).arg (x.keys.join (' ')).arg (halts);
      bool const good = Qt::Key_H == letter ? opened.isEmpty () && 1 == halts && !pressed && x.keys.isEmpty ()
        : button ? opened.isEmpty () && !halts && 1 == pressed
        : own ? opened.isEmpty () && !halts && 1 == x.keys.size ()
        : opened == menu && !halts;
      QVERIFY2 (good, qPrintable (what));
    };
    QList<int> letters {Qt::Key_C, Qt::Key_G, Qt::Key_H, Qt::Key_O, Qt::Key_R, Qt::Key_Z};
    for (auto const& t : titles + texts)     // QTest sa premere solo i tasti ASCII: le lettere arabe, greche... non sono di nessun comando
      if (letterOf (t) && letterOf (t) < 0x80 && !letters.contains (letterOf (t))) letters << letterOf (t);
    letters.removeAll (Qt::Key_X);           // Alt+X e' della voce «Decode all»
    for (int letter : letters) {check (letter); if (QTest::currentTestFailed ()) return;}
    x.mode = "Q65"; check (Qt::Key_A); if (QTest::currentTestFailed ()) return;
    x.mode = "FT4"; check (Qt::Key_B); if (QTest::currentTestFailed ()) return;
    x.mode = "JTTY"; check (Qt::Key_J); if (QTest::currentTestFailed ()) return;
    check (Qt::Key_K);
  }

  // windowUses deve conoscere tutte le lettere Alt+ di MainWindow::keyPressEvent: chi ne aggiunge una la scriva anche li'
  Q_SLOT void theLettersOfTheMainWindowAreAllKnown ()
  {
    QFile file {QStringLiteral (NBM_SOURCE_DIR "/widgets/mainwindow.cpp")};
    QVERIFY (file.open (QIODevice::ReadOnly));
    auto const source = QString::fromUtf8 (file.readAll ());
    auto const from = source.indexOf ("switch(e->key())", source.indexOf ("void MainWindow::keyPressEvent"));
    auto const to = source.indexOf ("QMainWindow::keyPressEvent (e);", from);
    QVERIFY (from > 0 && to > from);
    QStringList letters;
    for (auto const& part : source.mid (from, to - from).split ("case Qt::Key_"))
      {
        if (part.size () < 2 || ':' != part.at (1) || !part.contains ("Qt::AltModifier")) continue;
        letters << part.left (1);
        auto const mode = QRegularExpression {R"re(m_mode=="(\w+)" && e->modifiers\(\) & Qt::AltModifier)re"}.match (part).captured (1);
        int const key = part.at (0).unicode ();
        if (Qt::Key_H == key || Qt::Key_X == key) continue;   // Alt+H: NbmHaltKey.hpp; Alt+X: una voce di menu
        QVERIFY2 (nbm::mainmenu::windowUses (key, mode.isEmpty () ? QString {"FT8"} : mode), qPrintable (part.left (1)));
        QCOMPARE (nbm::mainmenu::windowUses (key, "FT8"), mode.isEmpty ());
      }
    QCOMPARE (letters.join (""), QString {"ABCGHORXZ"});
  }

  // le stesse lettere scritte a mano, con J e K che in JTTY prende MainWindow::eventFilter
  Q_SLOT void theLettersOfEachMode ()
  {
    auto const used = [] (char const * mode) {
      QString all;
      for (int key = Qt::Key_A; key <= Qt::Key_Z; ++key) if (nbm::mainmenu::windowUses (key, mode)) all += QChar (key);
      return all;
    };
    QCOMPARE (used ("FT8"), QString {"CGORZ"});
    QCOMPARE (used ("Q65"), QString {"ACGORZ"});
    QCOMPARE (used ("FT4"), QString {"BCGORZ"});
    QCOMPARE (used ("JTTY"), QString {"CGJKORZ"});
  }

  // senza l'ultimo argomento di collapse la regola non c'e' piu', e nessun'altra prova se ne accorge
  Q_SLOT void theRealWindowPassesItsLetters ()
  {
    auto const text = source ("widgets/mainwindow_nbmlayout.cpp").simplified ();
    int const from = text.indexOf ("void MainWindow::nbmBuildMainMenu ()");
    QVERIFY (from >= 0);
    auto const body = text.mid (from, text.indexOf (" void MainWindow::", from + 1) - from);
    QVERIFY (body.contains ("nbm::mainmenu::collapse (mb, automation, tr (\"☰ Menu\"), [this] (int key) { "
                            "return isActiveWindow () && nbm::mainmenu::windowUses (key, m_mode) "
                            "&& ((Qt::Key_J != key && Qt::Key_K != key) || ui->Tx_Message->hasFocus ()); });"));
  }
};

QTEST_MAIN (TestNbmMainMenu);

#include "test_nbm_main_menu.moc"
