// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 569): cambio di configurazione rifiutato (popup di chiusura, «No»). Prima MultiSettings teneva
// il riavvio in sospeso: la chiusura vera dopo riapriva il programma e, dopo un «Azzera», cancellava la configurazione.
#include <QtTest>
#include <QCloseEvent>
#include <QDir>
#include <QFileInfo>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTimer>
#include <functional>
#include "MultiSettings.hpp"
#include "widgets/NbmFullProfiles.hpp"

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

  // IC8TEM-Claude (29/12, voce 825, DK5EW: profili per IC-9700 e FTDX-10): i nomi come li scrive un operatore
  void radioNames ()
  {
    using nbm::fullprof::toStore;
    QStringList const typed {"IC9700", "IC-9700", "IC 9700", "FTDX10", "FTDX-10", "FT DX 10, casa", "IC-9700 & FTDX-10", "IC9700:1", "FTDX10 [B] 100%"};
    {
      MultiSettings ms {QString {}, ini_};
      int k {0};
      for (auto const& n : typed)
        {
          QVERIFY2 (ms.name_problem (n).isEmpty (), qPrintable (n));
          ms.settings ()->setValue ("Configuration/CATSerialPort", QString {"COM%1"}.arg (200 + k++));   // ognuno la sua porta
          QVERIFY2 (ms.copy_configuration (toStore (n)), qPrintable (n));
        }
      for (auto const * used : {"ic9700", " IC-9700 ", "ftdx-10", "contest", "default"})
        QCOMPARE (ms.name_problem (used), QStringLiteral ("used"));
      for (auto const * bad : {"IC9700/FTDX10", "IC9700\\1"}) QCOMPARE (ms.name_problem (bad), QStringLiteral ("chars"));
      QCOMPARE (ms.name_problem ("  "), QStringLiteral ("name"));
      QVERIFY (ms.name_problem ("ic-9700", "IC-9700").isEmpty ());      // rinomina: solo le maiuscole
      QVERIFY (ms.rename_configuration ("IC-9700", "ic-9700"));
      QVERIFY (ms.remove_configuration ("FTDX10"));                     // e «FTDX-10» resta
      ms.settings ()->sync ();
    }
    MultiSettings ms {QString {}, ini_};                                // riaperto dal file
    auto const all = ms.configurations ();
    for (int k = 0; k < typed.size (); ++k)
      {
        auto const name = typed[k] == QLatin1String {"IC-9700"} ? QString {"ic-9700"} : toStore (typed[k]);
        QCOMPARE (all.contains (name), typed[k] != QLatin1String {"FTDX10"});
        if (!all.contains (name)) continue;
        QCOMPARE (ms.configuration_value (name, "Configuration/CATSerialPort").toString (), QString {"COM%1"}.arg (200 + k));
        QCOMPARE (ms.configuration_value (name, "Configuration/MyCall").toString (), QStringLiteral ("K1ABC"));
      }
    QCOMPARE (all.size (), typed.size () + 2);                          // meno uno, piu' Default, Contest e Terza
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

  // ---- voce 650: profili completi ----
  QStringList groups ()
  {
    QSettings s {ini_, QSettings::IniFormat};
    s.beginGroup ("MultiSettings");
    return s.childGroups ();
  }
  QVariant onDisk (QString const& key)
  {
    QSettings s {ini_, QSettings::IniFormat};
    return s.value (key);
  }

  void copyRenameRemove ()
  {
    MultiSettings ms {QString {}, ini_};
    Window w {&ms};
    QCOMPARE (ms.configurations (), (QStringList {"Contest", "Default", "Terza"}));
    QCOMPARE (ms.configuration_value ("Contest", "Configuration/MyCall").toString (), QStringLiteral ("K1ABC/P"));
    QCOMPARE (ms.configuration_value ("Default", "Configuration/MyCall").toString (), QStringLiteral ("K1ABC"));
    ms.settings ()->setValue ("NbmMultiSettingsShared/SubProfiles/Ready", true);

    // nuovo: copia di quello in uso, che resta in uso; il gruppo comune e gli altri profili non finiscono dentro
    ms.settings ()->beginGroup ("NBM");                  // il programma puo' avere un gruppo aperto
    QVERIFY (ms.copy_configuration ("QO-100"));
    QCOMPARE (ms.settings ()->group (), QStringLiteral ("NBM"));
    ms.settings ()->endGroup ();
    QCOMPARE (ms.configuration_name (), QStringLiteral ("Default"));
    QCOMPARE (onDisk ("MultiSettings/QO-100/Configuration/MyCall").toString (), QStringLiteral ("K1ABC"));
    QVERIFY (!onDisk ("MultiSettings/QO-100/NbmMultiSettingsShared/SubProfiles/Ready").isValid ());
    QVERIFY (!onDisk ("MultiSettings/QO-100/MultiSettings/Contest/Configuration/MyCall").isValid ());
    QVERIFY (!ms.copy_configuration ("qo-100"));         // nome gia' usato
    QVERIFY (!ms.copy_configuration ("a/b"));
    QCOMPARE (ms.name_problem ("contest"), QStringLiteral ("used"));
    QCOMPARE (ms.name_problem ("CurrentName"), QStringLiteral ("used"));

    // rinomina: un altro, solo le maiuscole, e quello in uso
    QVERIFY (ms.rename_configuration ("Contest", "Gara & co"));   // nome da mostrare: nel .ini lo scrive chi chiama
    QCOMPARE (onDisk ("MultiSettings/Gara & co/Configuration/MyCall").toString (), QStringLiteral ("K1ABC/P"));
    QVERIFY (!groups ().contains ("Contest"));
    QVERIFY (ms.rename_configuration ("Terza", "TERZA"));
    QCOMPARE (onDisk ("MultiSettings/TERZA/Configuration/MyCall").toString (), QStringLiteral ("K1ABC/M"));
    QVERIFY (groups ().contains ("TERZA"));
    QVERIFY (!groups ().contains ("Terza"));
    QStringList names;
    connect (&ms, &MultiSettings::configurationNameChanged, this, [&names] (QString const& n) {names << n;});
    QVERIFY (ms.rename_configuration ("Default", "Casa"));
    QCOMPARE (names, QStringList {"Casa"});
    QCOMPARE (ms.configuration_name (), QStringLiteral ("Casa"));
    QCOMPARE (onDisk ("MultiSettings/CurrentName").toString (), QStringLiteral ("Casa"));
    QCOMPARE (call (ms), QStringLiteral ("K1ABC"));
    QVERIFY (!ms.rename_configuration ("Casa", "qo-100"));
    QVERIFY (!ms.rename_configuration ("Mai vista", "Altra"));

    // elimina: mai quello in uso
    QVERIFY (!ms.remove_configuration ("Casa"));
    QVERIFY (!ms.remove_configuration ("casa"));
    QVERIFY (!ms.remove_configuration (""));
    QVERIFY (!ms.remove_configuration ("Mai vista"));
    QVERIFY (ms.remove_configuration ("TERZA"));
    QVERIFY (!groups ().contains ("TERZA"));
    QCOMPARE (ms.configurations (), (QStringList {"Casa", "Gara & co", "QO-100"}));
    QCOMPARE (call (ms), QStringLiteral ("K1ABC"));

    // i nomi nuovi si aprono
    ms.select_configuration ("QO-100");
    QVERIFY (!ms.exit ());
    QCOMPARE (ms.configuration_name (), QStringLiteral ("QO-100"));
    QCOMPARE (onDisk ("MultiSettings/Casa/Configuration/MyCall").toString (), QStringLiteral ("K1ABC"));
    QVERIFY (onDisk ("NbmMultiSettingsShared/SubProfiles/Ready").toBool ());   // il gruppo comune resta dov'e'
  }

  // durante un cambio gia' avviato la finestra si sta chiudendo: i profili non si toccano
  void nothingWhileSwitching ()
  {
    MultiSettings ms {QString {}, ini_};
    Window w {&ms};
    w.answer = Answer::Later;
    ms.select_configuration ("Contest");
    QVERIFY (!ms.copy_configuration ("Nuovo"));
    QVERIFY (!ms.rename_configuration ("Terza", "Altra"));
    QVERIFY (!ms.remove_configuration ("Terza"));
    QVERIFY (!ms.exit ());
    QCOMPARE (call (ms), QStringLiteral ("K1ABC/P"));
  }

  // dieci cambi di fila: ogni profilo ritrova tutte le sue impostazioni
  void tenSwitches ()
  {
    MultiSettings ms {QString {}, ini_};
    for (int i = 0; i < 10; ++i)
      {
        Window w {&ms};
        ms.settings ()->setValue ("Prova/Giro", i);
        ms.settings ()->setValue (QString {"Solo/%1"}.arg (ms.configuration_name ()), true);
        ms.select_configuration (i % 2 ? "Default" : "Contest");
        QVERIFY (!ms.exit ());
      }
    QCOMPARE (ms.configuration_name (), QStringLiteral ("Default"));
    QCOMPARE (call (ms), QStringLiteral ("K1ABC"));
    QCOMPARE (ms.settings ()->value ("Prova/Giro").toInt (), 8);
    QVERIFY (ms.settings ()->contains ("Solo/Default"));
    QVERIFY (!ms.settings ()->contains ("Solo/Contest"));
    QCOMPARE (onDisk ("MultiSettings/Contest/Prova/Giro").toInt (), 9);
    QCOMPARE (onDisk ("MultiSettings/Contest/Configuration/MyCall").toString (), QStringLiteral ("K1ABC/P"));
    QCOMPARE (onDisk ("MultiSettings/Terza/Configuration/MyCall").toString (), QStringLiteral ("K1ABC/M"));
  }

  // --config: anche con maiuscole diverse; un nome che non c'e' si dice e non cambia niente
  void startWithConfig ()
  {
    {
      MultiSettings ms {"contest", ini_};
      QCOMPARE (ms.configuration_name (), QStringLiteral ("Contest"));
      QCOMPARE (call (ms), QStringLiteral ("K1ABC/P"));
      QVERIFY (ms.missing_configuration ().isEmpty ());
    }
    QCOMPARE (onDisk ("MultiSettings/Default/Configuration/MyCall").toString (), QStringLiteral ("K1ABC"));
    {
      MultiSettings ms {"Nessuna", ini_};
      QCOMPARE (ms.missing_configuration (), QStringLiteral ("Nessuna"));
      QCOMPARE (ms.configuration_name (), QStringLiteral ("Contest"));
      QCOMPARE (call (ms), QStringLiteral ("K1ABC/P"));
    }
    MultiSettings ms {"Contest", ini_};                  // gia' in uso: niente da fare
    QVERIFY (ms.missing_configuration ().isEmpty ());
    QCOMPARE (call (ms), QStringLiteral ("K1ABC/P"));
  }

  // l'istanza era aperta quando il .ini e' stato letto (main.cpp): il profilo si apre dopo, su quello che l'altra ha lasciato
  void openAfterTheOtherCopy ()
  {
    MultiSettings ms {QString {}, ini_};
    {
      QSettings other {ini_, QSettings::IniFormat};      // l'altra copia, chiudendosi, salva
      other.setValue ("Configuration/MyCall", "K1ABC/QRP");
    }
    ms.open_configuration ("Terza");
    QCOMPARE (ms.configuration_name (), QStringLiteral ("Terza"));
    QCOMPARE (call (ms), QStringLiteral ("K1ABC/M"));
    QCOMPARE (onDisk ("MultiSettings/Default/Configuration/MyCall").toString (), QStringLiteral ("K1ABC/QRP"));
    QVERIFY (ms.exit ());                                // non e' un cambio in sospeso
    ms.open_configuration ("Nessuna");
    QCOMPARE (ms.missing_configuration (), QStringLiteral ("Nessuna"));
    QCOMPARE (call (ms), QStringLiteral ("K1ABC/M"));
  }

  // istanza nuova: il .ini si apre vuoto, il profilo si copia dalla principale e poi si sceglie (main.cpp): non deve svuotarsi
  void openJustBorrowed ()
  {
    auto const mine = QFileInfo {ini_}.dir ().filePath ("istanza.ini");
    QFile::remove (mine);
    MultiSettings ms {QString {}, mine};
    QVERIFY (nbm::fullprof::borrow (ini_, mine, "contest"));
    ms.open_configuration ("contest");
    QCOMPARE (ms.configuration_name (), QStringLiteral ("Contest"));
    QCOMPARE (call (ms), QStringLiteral ("K1ABC/P"));
    QCOMPARE (ms.configurations (), QStringList {"Contest"});
    QVERIFY (ms.exit ());
    QCOMPARE (call (ms), QStringLiteral ("K1ABC/P"));
  }

  // «Default» e «default» (le versioni vecchie li lasciavano creare): su Windows sono lo stesso gruppo e quello lasciato spariva
  void sameNameOtherCase ()
  {
    {
      QSettings s {ini_, QSettings::IniFormat};
      s.setValue ("MultiSettings/default/Configuration/MyCall", "K9XYZ");
    }
    MultiSettings ms {QString {}, ini_};
    {
      Window w {&ms};
      ms.select_configuration ("default");
    }
    QVERIFY (!ms.exit ());
    QCOMPARE (call (ms), QStringLiteral ("K9XYZ"));
    QCOMPARE (onDisk ("MultiSettings/Default (2)/Configuration/MyCall").toString (), QStringLiteral ("K1ABC"));
    {
      Window w {&ms};
      ms.select_configuration ("Default (2)");
    }
    QVERIFY (!ms.exit ());
    QCOMPARE (call (ms), QStringLiteral ("K1ABC"));
    QCOMPARE (onDisk ("MultiSettings/default/Configuration/MyCall").toString (), QStringLiteral ("K9XYZ"));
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
