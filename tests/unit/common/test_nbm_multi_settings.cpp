// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 569): cambio di configurazione rifiutato (popup di chiusura, «No»). Prima MultiSettings teneva
// il riavvio in sospeso: la chiusura vera dopo riapriva il programma e, dopo un «Azzera», cancellava la configurazione.
#include <QtTest>
#include <QCloseEvent>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTimer>
#include <functional>
#include "MultiSettings.hpp"

namespace
{
  enum class Answer {Yes, No, Later};   // Later: JTTY rimanda la chiusura, close () da' false ma il riavvio resta valido

  class Window final : public QMainWindow
  {
  public:
    explicit Window (MultiSettings * ms) : ms_ {ms} {ms->create_menu_actions (this, &menu_);}
    Answer answer {Answer::Yes};
    int asked {0};
    std::function<void ()> during;   // cosa succede mentre il popup e' aperto (cambio chiesto via UDP)
    QMenu menu_;

  protected:
    void closeEvent (QCloseEvent * e) override
    {
      ++asked;
      if (during) {auto const d = during; during = nullptr; d ();}
      if (Answer::No == answer) ms_->cancelRestart ();   // come MainWindow::closeEvent
      if (Answer::Yes == answer) e->accept (); else e->ignore ();
    }

  private:
    MultiSettings * ms_;
  };

  QString call (MultiSettings& ms) {return ms.settings ()->value ("Configuration/MyCall").toString ();}

  // voce 570: apre «Rinomina» sulla configurazione target; whileOpen gira con la finestra aperta, poi si da' OK
  bool renameWith (QMenu& menu, QString const& target, QString const& name, std::function<void ()> const& whileOpen)
  {
    QMenu * sub {nullptr};
    for (auto * a : menu.actions ()) if (a->text () == target) sub = a->menu ();
    if (!sub) return false;
    Q_EMIT sub->aboutToShow ();
    QAction * rename {nullptr};
    for (auto * a : sub->actions ()) if (a->objectName () == QLatin1String {"nbmActConfigRename"}) rename = a;
    if (!rename) return false;
    bool done {false};
    QTimer::singleShot (0, &menu, [&] {
        auto * dialog = qobject_cast<QDialog *> (QApplication::activeModalWidget ());
        if (!dialog) return;
        whileOpen ();
        if (auto * edit = dialog->findChild<QLineEdit *> ()) {edit->setText (name); done = true;}
        dialog->accept ();
      });
    rename->trigger ();
    return done;
  }
}

class TestNbmMultiSettings : public QObject
{
  Q_OBJECT

  QTemporaryDir dir_;
  QString ini_;

private slots:
  void init ()
  {
    QVERIFY2 (dir_.isValid (), qPrintable (dir_.errorString ()));
    ini_ = dir_.filePath (QString {"%1.ini"}.arg (QTest::currentTestFunction ()));
    QSettings s {ini_, QSettings::IniFormat};
    s.setValue ("Configuration/MyCall", "K1ABC");
    s.setValue ("MultiSettings/CurrentName", "Default");
    s.setValue ("MultiSettings/Contest/Configuration/MyCall", "K1ABC/P");
    s.setValue ("MultiSettings/Terza/Configuration/MyCall", "K1ABC/M");
  }

  void acceptedSwitch ()
  {
    MultiSettings ms {QString {}, ini_};
    Window w {&ms};
    ms.select_configuration ("Contest");
    QVERIFY (ms.restarting ());
    QVERIFY (!ms.exit ());                               // si riapre con l'altra
    QCOMPARE (call (ms), QStringLiteral ("K1ABC/P"));
    QVERIFY (!ms.restarting ());
    QVERIFY (ms.exit ());                                // la chiusura dopo e' una chiusura
  }

  void refusedSwitch ()
  {
    MultiSettings ms {QString {}, ini_};
    Window w {&ms};
    QStringList names;
    connect (&ms, &MultiSettings::configurationNameChanged, this, [&names] (QString const& n) {names << n;});
    auto const before = ms.configuration_name ();
    w.answer = Answer::No;
    ms.select_configuration ("Contest");
    QCOMPARE (w.asked, 1);
    QVERIFY (!ms.restarting ());
    QCOMPARE (ms.configuration_name (), before);
    QCOMPARE (names, (QStringList {"Contest", before})); // il nome nella finestra torna quello di prima
    // si puo' riprovare senza riavviare
    ms.select_configuration ("Contest");
    QCOMPARE (w.asked, 2);
    QVERIFY (ms.exit ());                                // la chiusura vera chiude, non riapre
    QCOMPARE (call (ms), QStringLiteral ("K1ABC"));
    QCOMPARE (ms.settings ()->value ("MultiSettings/Contest/Configuration/MyCall").toString (), QStringLiteral ("K1ABC/P"));
  }

  void refusedReset ()
  {
    MultiSettings ms {QString {}, ini_};
    Window w {&ms};
    w.answer = Answer::No;
    auto * sub = w.menu_.actions ().first ()->menu ();
    QVERIFY (sub);
    Q_EMIT sub->aboutToShow ();                          // riempie il sottomenu della configurazione attuale
    auto * reset = [sub] () -> QAction * {
      for (auto * a : sub->actions ()) if (a->objectName () == QLatin1String {"nbmActConfigReset"}) return a;
      return nullptr;
    } ();
    QVERIFY (reset);
    bool confirmed {false};
    QTimer::singleShot (0, this, [&confirmed] {
        if (auto * box = qobject_cast<QMessageBox *> (QApplication::activeModalWidget ()))
          if (auto * yes = box->button (QMessageBox::Yes)) {confirmed = true; yes->click ();}
      });
    reset->trigger ();                                   // «Azzera»: si'; poi alla chiusura: no
    QVERIFY (confirmed);
    QCOMPARE (w.asked, 1);
    QVERIFY (ms.exit ());
    QCOMPARE (call (ms), QStringLiteral ("K1ABC"));      // prima: configurazione cancellata
  }

  // revisione: popup di uscita aperto (la X), un programma collegato chiede un cambio via UDP, poi «No»
  void switchDuringExitPrompt ()
  {
    MultiSettings ms {QString {}, ini_};
    Window w {&ms};
    w.show ();
    w.answer = Answer::No;
    w.during = [&ms] {ms.select_configuration ("Contest");};
    QVERIFY (!w.close ());
    QCOMPARE (w.asked, 1);
    QVERIFY (!ms.restarting ());
    ms.select_configuration ("Contest");                 // i cambi funzionano ancora
    QCOMPARE (w.asked, 2);
    QVERIFY (ms.exit ());
    QCOMPARE (call (ms), QStringLiteral ("K1ABC"));
  }

  // revisione: popup di un cambio aperto, via UDP ne arriva un altro, poi «No»: resta la configurazione di partenza
  void switchDuringSwitchPrompt ()
  {
    MultiSettings ms {QString {}, ini_};
    Window w {&ms};
    w.show ();
    auto const before = ms.configuration_name ();
    w.answer = Answer::No;
    w.during = [&ms] {ms.select_configuration ("Terza");};
    ms.select_configuration ("Contest");
    QCOMPARE (ms.configuration_name (), before);
    QVERIFY (ms.exit ());
    QCOMPARE (call (ms), QStringLiteral ("K1ABC"));
  }

  void postponedClose ()
  {
    MultiSettings ms {QString {}, ini_};
    Window w {&ms};
    w.answer = Answer::Later;
    ms.select_configuration ("Contest");
    QVERIFY (ms.restarting ());                          // JTTY: la finestra si chiude fra poco, il cambio resta
    QVERIFY (!ms.exit ());
    QCOMPARE (call (ms), QStringLiteral ("K1ABC/P"));
  }

  // voce 570: con «Rinomina» aperta il programma continua a girare e a salvare (timer, chiusura via UDP): tutto deve
  // finire al suo posto, non dentro [MultiSettings]
  void settingsSavedWhileRenaming ()
  {
    MultiSettings ms {QString {}, ini_};
    Window w {&ms};
    QStringList names;
    connect (&ms, &MultiSettings::configurationNameChanged, this, [&names, &ms] (QString const& n) {
        names << n;
        ms.settings ()->setValue ("Prova/Nome", n);      // anche chi ascolta il nome nuovo scrive al posto giusto
      });
    QVERIFY (renameWith (w.menu_, "Default", "Casa", [&ms] {
        ms.settings ()->setValue ("Configuration/MyCall", "K1ABC/QRP");
      }));
    QCOMPARE (call (ms), QStringLiteral ("K1ABC/QRP"));
    QVERIFY (!ms.settings ()->contains ("MultiSettings/Configuration/MyCall"));   // prima: finiva qui, configurazione finta
    QCOMPARE (names, QStringList {"Casa"});
    QCOMPARE (ms.settings ()->value ("Prova/Nome").toString (), QStringLiteral ("Casa"));
    QCOMPARE (ms.settings ()->value ("MultiSettings/CurrentName").toString (), QStringLiteral ("Casa"));
    QVERIFY (ms.settings ()->group ().isEmpty ());
    QVERIFY (ms.exit ());
  }

  void renameAnother ()
  {
    MultiSettings ms {QString {}, ini_};
    Window w {&ms};
    QVERIFY (renameWith (w.menu_, "Contest", "Gara", [] {}));
    QVERIFY (!ms.settings ()->contains ("MultiSettings/Contest/Configuration/MyCall"));
    QCOMPARE (ms.settings ()->value ("MultiSettings/Gara/Configuration/MyCall").toString (), QStringLiteral ("K1ABC/P"));
    QCOMPARE (ms.configuration_name (), QStringLiteral ("Default"));
    QCOMPARE (call (ms), QStringLiteral ("K1ABC"));
  }

  // cambio accettato (via UDP) con «Rinomina» aperta: vale il cambio, la rinomina si lascia perdere
  void switchWhileRenaming ()
  {
    MultiSettings ms {QString {}, ini_};
    Window w {&ms};
    QVERIFY (renameWith (w.menu_, "Default", "Casa", [&ms] {ms.select_configuration ("Contest");}));
    QCOMPARE (ms.configuration_name (), QStringLiteral ("Contest"));
    QVERIFY (!ms.exit ());
    QCOMPARE (call (ms), QStringLiteral ("K1ABC/P"));
    QCOMPARE (ms.settings ()->value ("MultiSettings/Default/Configuration/MyCall").toString (), QStringLiteral ("K1ABC"));
    ms.settings ()->beginGroup ("MultiSettings");
    auto const groups = ms.settings ()->childGroups ();
    ms.settings ()->endGroup ();
    QVERIFY (!groups.contains ("Casa"));                 // nessuna configurazione finta
  }

  void ordinaryNo ()
  {
    MultiSettings ms {QString {}, ini_};
    Window w {&ms};
    QVERIFY (!ms.cancelRestart ());                      // «No» a una chiusura normale: niente da annullare
    QVERIFY (ms.exit ());
    QCOMPARE (call (ms), QStringLiteral ("K1ABC"));
  }
};

QTEST_MAIN (TestNbmMultiSettings)
#include "test_nbm_multi_settings.moc"
