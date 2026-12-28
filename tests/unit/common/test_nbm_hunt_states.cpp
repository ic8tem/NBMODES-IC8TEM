// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (28/12, voce 804, IZ8ESX Davide: «se lo metto in attesa di nuovi stati o nuovi grid me li chiama lui?»):
// Caccia W&P+, stati USA e quadrati nuovi scelti ognuno per conto suo, elenchi, impostazioni vecchie e finestra.
#include <QtTest/QtTest>

#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QTemporaryDir>

#include "logbook/NbmAdifState.hpp"
#include "widgets/NbmHunt.hpp"

class TestNbmHuntStates : public QObject
{
  Q_OBJECT

private:
  // stazione in Wyoming, tutto gia' lavorato altrove; nominativo nuovo sulla banda solo se lo si chiede
  static nbm::HuntCandidate wy ()
  {
    nbm::HuntCandidate c;
    c.call = QStringLiteral ("K7ABC");
    c.snr = -10;
    c.continent = QStringLiteral ("NA");
    c.state = QStringLiteral ("WY");
    c.grid = QStringLiteral ("DN71");
    return c;
  }
  static nbm::HuntSettings none ()
  {
    nbm::HuntSettings s;
    s.newDxcc = s.newGridBand = false;
    return s;
  }
  static int score (nbm::HuntSettings const& s, nbm::HuntCandidate const& c, QString * why = nullptr)
  {
    return nbm::huntScore (s, c, why);
  }

private Q_SLOTS:
  void offByDefault ()
  {
    nbm::HuntSettings s;
    QVERIFY (!s.newState && !s.newStateBand && !s.newGrid && !s.newGridOnBand);
    QVERIFY (s.onlyStates.isEmpty () && s.onlyGrids.isEmpty ());
    s = none ();
    auto c = wy ();
    c.newState = c.newStateBand = c.newGrid = c.newGridOnBand = true;
    QCOMPARE (score (s, c), -1);
  }

  void eachBoxAlone_data ()
  {
    QTest::addColumn<int> ("which");
    for (int i = 0; i < 4; ++i) QTest::newRow (QByteArray::number (i).constData ()) << i;
  }
  void eachBoxAlone ()
  {
    QFETCH (int, which);
    bool nbm::HuntSettings::* const box[] {&nbm::HuntSettings::newState, &nbm::HuntSettings::newStateBand,
                                           &nbm::HuntSettings::newGrid, &nbm::HuntSettings::newGridOnBand};
    bool nbm::HuntCandidate::* const fact[] {&nbm::HuntCandidate::newState, &nbm::HuntCandidate::newStateBand,
                                             &nbm::HuntCandidate::newGrid, &nbm::HuntCandidate::newGridOnBand};
    auto s = none ();
    s.*box[which] = true;
    for (int i = 0; i < 4; ++i)
      {
        auto c = wy ();
        c.*fact[i] = true;
        QString why;
        int const sc = score (s, c, &why);
        QCOMPARE (sc > 0, i == which);
        QCOMPARE (why.isEmpty (), i != which);
        if (i == which && which < 2) QVERIFY (why.contains (QStringLiteral ("WY")));
        // mai un doppio sulla banda, SNR minimo e continente valgono come prima
        c.workedCallBand = true;
        QCOMPARE (score (s, c), -1);
        c.workedCallBand = false;
        c.snr = -25;
        QCOMPARE (score (s, c), -1);
        c.snr = -10;
        auto eu = s;
        eu.continents = QStringLiteral ("EU");
        QCOMPARE (score (eu, c), -1);
      }
  }

  void unknownStateNeverCalls ()
  {
    auto s = none ();
    s.newState = s.newStateBand = true;
    auto c = wy ();
    c.state.clear ();
    c.newState = c.newStateBand = true;
    QCOMPARE (score (s, c), -1);
  }

  void sureState ()
  {
    using nbm::sureUsState;
    QCOMPARE (sureUsState ("K", "WY"), QString {"WY"});
    QCOMPARE (sureUsState ("KL", "AK"), QString {"AK"});
    QCOMPARE (sureUsState ("KH6", "HI"), QString {"HI"});
    QCOMPARE (sureUsState ("K", "KS-MO"), QString {});    // quadrato a cavallo
    QCOMPARE (sureUsState ("K", "**"), QString {});
    QCOMPARE (sureUsState ("K", ""), QString {});
    QCOMPARE (sureUsState ("VE", "NY"), QString {});      // FN03: canadese in un quadrato anche americano
    QCOMPARE (sureUsState ("KP4", "FL"), QString {});
    // il campo STATE del log segue la stessa regola, come prima
    QCOMPARE (nbm::adifWithUsState ("<call:4>K7AB", "K", "WY"), QByteArray {"<call:4>K7AB <state:2>WY"});
    QCOMPARE (nbm::adifWithUsState ("<call:4>K7AB", "K", "KS-MO"), QByteArray {"<call:4>K7AB"});
  }

  // coda, chi mi chiama, DXCC, stato e quadrato, poi il resto: anche col caso peggiore di PSK Reporter, distanza e SNR
  void order ()
  {
    for (bool far : {false, true})
      {
        nbm::HuntSettings s;
        s.farthest = far;
        s.newState = s.newStateBand = s.newGrid = s.newGridOnBand = true;
        s.queue = QStringList {QStringLiteral ("Q1Q")};
        auto worst = [] (nbm::HuntCandidate c) {c.snr = -18; c.km = 0; c.trend = -1; c.heardMe = false; return c;};
        auto best = [] (nbm::HuntCandidate c) {c.snr = 30; c.km = 20000; c.trend = 1; c.heardMe = true; return c;};
        auto queue = wy (); queue.call = QStringLiteral ("Q1Q");
        auto caller = wy (); caller.callsMe = true;
        auto dxcc = wy (); dxcc.newDxcc = true;
        auto state = wy (); state.newState = true;
        auto grid = wy (); grid.newGrid = true;
        auto stateBand = wy (); stateBand.newStateBand = true;
        auto gridBand = wy (); gridBand.newGridOnBand = true;
        auto call = wy (); call.newCallBand = true;
        nbm::HuntCandidate const list[] {queue, caller, dxcc, state, grid, stateBand, gridBand, call};
        for (int i = 0; i + 1 < 8; ++i)
          QVERIFY2 (score (s, worst (list[i])) > score (s, best (list[i + 1])), QByteArray::number (i).constData ());
      }
  }

  void lists ()
  {
    // elenco da solo, senza caselle: si chiama chi sta li', anche se lo stato non e' nuovo
    auto s = none ();
    s.onlyStates = QStringList {QStringLiteral ("WY"), QStringLiteral ("ND")};
    QString why;
    QVERIFY (score (s, wy (), &why) > 0);
    QVERIFY (why.contains (QStringLiteral ("WY")));
    auto co = wy (); co.state = QStringLiteral ("CO"); co.newDxcc = co.newGridBand = co.newState = true;
    QCOMPARE (score (s, co), -1);
    // con le caselle accese l'elenco restringe: ne' DXCC ne' stati nuovi fuori elenco
    s.newDxcc = s.newGridBand = s.newState = s.farthest = true;
    QCOMPARE (score (s, co), -1);
    s = none ();
    s.onlyStates = QStringList {QStringLiteral ("WY")};
    s.newState = true;
    QCOMPARE (score (s, wy ()), -1);                 // WY gia' lavorato: non lo si cerca piu'
    auto c = wy (); c.newState = true;
    QVERIFY (score (s, c) > 0);
    // coda e chi mi chiama passano sempre
    co.callsMe = true;
    QVERIFY (score (s, co) > 49000);
    co.callsMe = false;
    s.queue = QStringList {co.call};
    QCOMPARE (score (s, co), 100000);
    // quadrati, e unione dei due elenchi
    s = none ();
    s.onlyStates = QStringList {QStringLiteral ("ND")};
    s.onlyGrids = QStringList {QStringLiteral ("JN63")};
    nbm::HuntCandidate t7;
    t7.call = QStringLiteral ("T77RN");
    t7.snr = -10;
    QCOMPARE (score (s, t7), -1);                    // quadrato non noto
    t7.grid = QStringLiteral ("JN63");
    QVERIFY (score (s, t7) > 0);
    t7.workedCallBand = true;
    QCOMPARE (score (s, t7), -1);
    QCOMPARE (score (s, wy ()), -1);
  }

  void parse ()
  {
    QStringList bad;
    QCOMPARE (nbm::parseHuntStates (QStringLiteral (" wy, ND;ak  HI wy"), &bad), (QStringList {"WY", "ND", "AK", "HI"}));
    QVERIFY (bad.isEmpty ());
    QCOMPARE (nbm::parseHuntStates (QStringLiteral ("WY, XX, JN63"), &bad), QStringList {"WY"});
    QCOMPARE (bad, (QStringList {"XX", "JN63"}));
    bad.clear ();
    QCOMPARE (nbm::parseHuntGrids (QStringLiteral ("jn63, KM71ab km71"), &bad), (QStringList {"JN63", "KM71"}));
    QVERIFY (bad.isEmpty ());
    QVERIFY (nbm::parseHuntGrids (QStringLiteral ("ZZ99 JN6 WY"), &bad).isEmpty ());
    QCOMPARE (bad.size (), 3);
    QVERIFY (nbm::parseHuntStates (QStringLiteral (" , ;")).isEmpty ());
  }

  // impostazioni di prima della 1.17.0: stessi valori e stesse scelte
  void oldSettings ()
  {
    QTemporaryDir dir;
    QSettings ini {dir.filePath (QStringLiteral ("t.ini")), QSettings::IniFormat};
    for (bool on : {true, false})
      {
        ini.setValue (QStringLiteral ("NBM/Hunt/NewGridBand"), on);
        ini.setValue (QStringLiteral ("NBM/Hunt/NewDxcc"), on);
        nbm::HuntSettings s;
        s.load (&ini);
        QCOMPARE (s.newGridBand, on);
        QVERIFY (!s.newState && !s.newStateBand && !s.newGrid && !s.newGridOnBand);
        QVERIFY (s.onlyStates.isEmpty () && s.onlyGrids.isEmpty ());
        auto g = wy (); g.newGridBand = g.newGridOnBand = g.newState = g.newStateBand = true;
        auto n = wy (); n.newCallBand = true;
        QCOMPARE (score (s, g), on ? 2000 - 10 : -1);
        QCOMPARE (score (s, n), on ? 1500 - 10 : -1);
        auto d = g; d.newDxcc = true;
        QCOMPARE (score (s, d) > score (s, g), on);
      }
  }

  void saved ()
  {
    QTemporaryDir dir;
    QSettings ini {dir.filePath (QStringLiteral ("t.ini")), QSettings::IniFormat};
    nbm::HuntSettings a;
    a.newState = a.newGridOnBand = true;
    a.onlyStates = QStringList {"WY", "ND"};
    a.onlyGrids = QStringList {"JN63"};
    a.save (&ini);
    ini.sync ();
    nbm::HuntSettings b;
    b.load (&ini);
    QVERIFY (b.newState && !b.newStateBand && !b.newGrid && b.newGridOnBand);
    QCOMPARE (b.onlyStates, a.onlyStates);
    QCOMPARE (b.onlyGrids, a.onlyGrids);
  }

  void dialog ()
  {
    nbm::HuntSettings s;
    nbm::HuntDialog d {&s, nullptr};
    auto * ever = d.findChild<QCheckBox *> (QStringLiteral ("nbmHuntStateEver"));
    auto * band = d.findChild<QCheckBox *> (QStringLiteral ("nbmHuntGridBand"));
    auto * states = d.findChild<QLineEdit *> (QStringLiteral ("nbmHuntStateOnly"));
    auto * error = d.findChild<QLabel *> (QStringLiteral ("nbmHuntListError"));
    QVERIFY (ever && band && states && error);
    ever->setChecked (true);
    band->setChecked (true);
    QVERIFY (s.newState && !s.newStateBand && !s.newGrid && s.newGridOnBand);
    d.show ();
    QSignalSpy changed {&d, &nbm::HuntDialog::changed};
    QTest::keyClicks (states, QStringLiteral ("wy nd"));
    QVERIFY (s.onlyStates.isEmpty ());                              // non a ogni tasto
    QTest::keyClick (states, Qt::Key_Return);
    QCOMPARE (s.onlyStates, (QStringList {"WY", "ND"}));
    QCOMPARE (states->text (), QString {"WY, ND"});
    QVERIFY (changed.count () >= 1);
    // tutto sbagliato: resta l'elenco di prima (vuoto vorrebbe dire «chiama chiunque») e si legge perche'
    states->selectAll ();
    QTest::keyClicks (states, QStringLiteral ("xx"));
    QTest::keyClick (states, Qt::Key_Return);
    QCOMPARE (s.onlyStates, (QStringList {"WY", "ND"}));
    QVERIFY (error->isVisible () && error->text ().contains (QStringLiteral ("XX")));
    // si passa alla finestra principale o si chiude senza Invio: vale quello che e' scritto
    states->selectAll ();
    QTest::keyClicks (states, QStringLiteral ("ak"));
    QEvent away {QEvent::WindowDeactivate};
    QCoreApplication::sendEvent (&d, &away);
    QCOMPARE (s.onlyStates, QStringList {"AK"});
    QVERIFY (!error->isVisible ());
    states->selectAll ();
    QTest::keyClick (states, Qt::Key_Delete);
    d.hide ();
    QVERIFY (s.onlyStates.isEmpty ());
  }

  // lo schermo delle prove (offscreen) e' 800x600: la finestra non lo passa, e quello che non ci sta scorre
  void fitsSmallScreen ()
  {
    nbm::HuntSettings s;
    nbm::HuntDialog d {&s, nullptr};
    d.show ();
    auto * scroll = d.findChild<QScrollArea *> (QStringLiteral ("nbmHuntScroll"));
    QVERIFY (scroll && scroll->widget ());
    auto const screen = QGuiApplication::primaryScreen ()->availableGeometry ().size ();
    qInfo () << "contenuto" << scroll->widget ()->sizeHint () << "finestra" << d.size () << "schermo" << screen;
    QVERIFY (d.width () <= screen.width () && d.height () <= screen.height ());
    // rimpicciolita a mano a meno di 1024x768 l'ultima riga si raggiunge ancora
    d.resize (600, 500);
    QCoreApplication::processEvents ();
    QCOMPARE (d.size (), QSize (600, 500));
    QVERIFY (scroll->verticalScrollBar ()->maximum () > 0);
  }
};

QTEST_MAIN (TestNbmHuntStates)
#include "test_nbm_hunt_states.moc"
