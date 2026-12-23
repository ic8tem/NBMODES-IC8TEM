// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (19/12, voce 530, IT9SVJ: «restringere ulteriormente i bottoni, quando si usa il carattere ms shell dig. ma in
// generale dovresti restringere i bottoni in tutte le gui»). Nella foto del tester (vista JTDX, tema scuro, MS Shell Dlg) i
// pulsanti erano alti piu' del doppio del testo: il foglio di stile del tema dava a tutti i pulsanti e campi della finestra
// principale un minimo fisso di 22 px piu' 4+4 px di margine (32 px), qualunque fosse il carattere.
// Ricostruisce i comandi della foto (barra Profondo/NB2/ZAP, pulsanti grandi, Tx1-Tx6, pillole, tendine, campi) con il
// foglio di stile vero dei temi (nbm::themeStyleSheet) e prova, con piu' caratteri e temi chiari e scuri, che:
//  - ogni pulsante e campo e' alto quanto il testo piu' un margine piccolo (al massimo 8 px), non un minimo fisso;
//  - resta cliccabile: mai sotto 20 px (la prova gira anche a scala 125% e 150%);
//  - il margine orizzontale e' piccolo e nessun testo e' troncato;
//  - sugli schermi piccoli (foglio di stile ridotto) i pulsanti non tornano grandi.
#include <QtTest>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QFontDatabase>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenu>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QDialog>
#include <QToolButton>
#include <QVBoxLayout>

#include "widgets/NbmButtonAudit.hpp"
#include "widgets/NbmTheme.hpp"

namespace
{
  void settle ()
  {
    for (int i = 0; i < 4; ++i)
      {
        QCoreApplication::sendPostedEvents ();
        QCoreApplication::processEvents ();
      }
  }

  // i comandi della foto di IT9SVJ, con i nomi e le proprieta' che usano le viste vere
  struct Window
  {
    QMainWindow main;

    Window ()
    {
      auto * central = new QWidget {&main};
      central->setObjectName (QStringLiteral ("centralWidget"));
      auto * v = new QVBoxLayout {central};
      // barra in alto della vista JTDX: Profondo con il menu, poi i pulsanti dell'ascolto e dei filtri
      auto * top = new QWidget {central};
      top->setObjectName (QStringLiteral ("nbmJtdxTop"));
      auto * th = new QHBoxLayout {top};
      auto * depth = new QToolButton {top};
      depth->setObjectName (QStringLiteral ("nbmListenDepth"));
      depth->setText (QStringLiteral ("Profondo"));
      depth->setPopupMode (QToolButton::InstantPopup);
      depth->setMenu (new QMenu {depth});
      th->addWidget (depth);
      for (auto const* t : {"NB2", "ZAP", "AGCc", "Filtri", "Byp"}) th->addWidget (new QPushButton {QString::fromUtf8 (t), top});
      th->addStretch (1);
      v->addWidget (top);
      // pulsanti dei comandi (regola generale della finestra principale)
      auto * g = new QGridLayout;
      int i = 0;
      for (auto const* t : {"Abilita TX", "Ferma TX", "Genera messaggi standard", "Log QSO", "Cancella", "Decodifica",
                            "Pulisci DX", "Accorda", "Stop", "W&&P", "DXCC…"})
        {
          auto * b = new QPushButton {QString::fromUtf8 (t), central};
          b->setObjectName (QStringLiteral ("cmd%1").arg (i));
          g->addWidget (b, i / 4, i % 4);
          ++i;
        }
      // scheda dei comandi grande (vista normale) e pillole dei modi
      auto * big = new QPushButton {QStringLiteral ("Monitor"), central};
      big->setObjectName (QStringLiteral ("monitorBig"));
      big->setProperty ("nbmBig", true);
      g->addWidget (big, 3, 0);
      auto * pill = new QPushButton {QStringLiteral ("FT8"), central};
      pill->setObjectName (QStringLiteral ("pillFt8"));
      pill->setProperty ("nbmPill", true);
      g->addWidget (pill, 3, 1);
      auto * tune = new QToolButton {central};
      tune->setObjectName (QStringLiteral ("nbmTuneMenu"));
      tune->setText (QStringLiteral ("▾"));
      tune->setPopupMode (QToolButton::InstantPopup);
      tune->setMenu (new QMenu {tune});
      g->addWidget (tune, 3, 2);
      auto * gear = new QToolButton {central};
      gear->setObjectName (QStringLiteral ("gear"));
      gear->setText (QStringLiteral ("Macro"));
      g->addWidget (gear, 3, 3);
      v->addLayout (g);
      // riga Tx1 della colonna dei messaggi, tendina CQ, numero e casella
      auto * r = new QHBoxLayout;
      auto * tx1 = new QLineEdit {QStringLiteral ("EA5AOK IT9SVJ JM68"), central};
      tx1->setObjectName (QStringLiteral ("tx1"));
      auto * txb1 = new QPushButton {QStringLiteral ("Tx 1"), central};
      txb1->setObjectName (QStringLiteral ("txb1"));
      auto * cq = new QComboBox {central};
      cq->setObjectName (QStringLiteral ("comboBoxCQ"));
      cq->addItem (QStringLiteral ("CQ"));
      auto * hz = new QSpinBox {central};
      hz->setObjectName (QStringLiteral ("TxFreqSpinBox"));
      hz->setRange (0, 5000);
      hz->setSuffix (QStringLiteral (" Hz"));
      hz->setValue (1257);
      auto * wanted = new QCheckBox {QStringLiteral ("Ricercati"), central};
      for (QWidget * w : std::initializer_list<QWidget *> {tx1, txb1, cq, hz, wanted}) r->addWidget (w);
      v->addLayout (r);
      v->addStretch (1);
      main.setCentralWidget (central);
      main.resize (1100, 420);
    }
  };

  struct Restore
  {
    QFont font {qApp->font ()};
    QString sheet {qApp->styleSheet ()};
    ~Restore ()
    {
      qApp->setStyleSheet (sheet);
      qApp->setFont (font);
      qunsetenv ("NBM_SMALL_SCREEN");
    }
  };
}

class TestNbmButtonHeight : public QObject
{
  Q_OBJECT

private slots:
  void initTestCase ()
  {
    for (auto const* file : {"Inter-Regular.ttf", "Inter-SemiBold.ttf", "Inter-Bold.ttf"})
      QFontDatabase::addApplicationFont (QStringLiteral (NBM_FONTS_DIR "/") + file);
  }

  void heightFollowsFont_data ()
  {
    QTest::addColumn<QString> ("theme");
    QTest::addColumn<QString> ("family");
    QTest::addColumn<qreal> ("points");
    // Inter 9,75 = carattere di serie; Tahoma 8 = MS Shell Dlg 2 (alias di Windows, in offscreen non c'e'), quello di IT9SVJ
    for (auto const* theme : {"Notte", "Chiaro", "Nero"})
      {
        QTest::newRow (qPrintable (QStringLiteral ("%1 Inter 9.75").arg (theme))) << QString::fromLatin1 (theme) << QStringLiteral ("Inter") << 9.75;
        QTest::newRow (qPrintable (QStringLiteral ("%1 Tahoma 8").arg (theme))) << QString::fromLatin1 (theme) << QStringLiteral ("Tahoma") << 8.;
        QTest::newRow (qPrintable (QStringLiteral ("%1 Tahoma 10").arg (theme))) << QString::fromLatin1 (theme) << QStringLiteral ("Tahoma") << 10.;
        QTest::newRow (qPrintable (QStringLiteral ("%1 Segoe UI 9").arg (theme))) << QString::fromLatin1 (theme) << QStringLiteral ("Segoe UI") << 9.;
      }
  }

  void heightFollowsFont ()
  {
    QFETCH (QString, theme);
    QFETCH (QString, family);
    QFETCH (qreal, points);
    Restore const restore;
    qputenv ("NBM_SMALL_SCREEN", "0");
    QFont font {family};
    font.setPointSizeF (points);
    qApp->setFont (font);
    qApp->setStyleSheet (nbm::themeStyleSheet (theme));
    Window w;
    w.main.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&w.main));
    settle ();
    auto const items = nbm::buttons::collect (&w.main);
    QVERIFY (items.size () >= 20);
    for (auto const& it : items)
      {
        auto const what = QStringLiteral ("%1 «%2» %3x%4, carattere %5 px").arg (it.name, it.text).arg (it.rect.width ())
          .arg (it.rect.height ()).arg (it.fontH);
        qInfo ().noquote () << what;
        // cliccabile anche sui PC vecchi: mai sotto 20 px
        QVERIFY2 (it.rect.height () >= 20, qPrintable (what));
        // alto quanto il testo piu' un margine piccolo, non un minimo fisso (prima: 32 px con un carattere da 13 px)
        QVERIFY2 (it.rect.height () <= std::max (20, it.fontH + 8), qPrintable (what));
        QVERIFY2 (!it.narrow, qPrintable (what + QStringLiteral (": testo troncato")));
        QVERIFY2 (!it.clipped, qPrintable (what + QStringLiteral (": tagliato")));
      }
    // margine orizzontale piccolo: un pulsante con il testo chiede al piu' 16 px piu' del testo (bordo e 6+6 px di margine,
    // prima 14+14); quelli con il menu in piu' lo spazio della freccia
    for (auto * b : w.main.findChildren<QPushButton *> ())
      {
        auto const text = b->text ().replace (QStringLiteral ("&&"), QStringLiteral ("&"));
        int const extra = b->sizeHint ().width () - b->fontMetrics ().horizontalAdvance (text);
        QVERIFY2 (extra <= 18, qPrintable (QStringLiteral ("%1: %2 px oltre il testo").arg (b->text ()).arg (extra)));
      }
  }

  // le finestre di dialogo aperte dalla finestra principale (Impostazioni, messaggi) restano come prima: pulsanti con il
  // minimo di 22 px e 4 px di margine (revisione della voce 530: «QMainWindow QPushButton» vale anche per loro)
  void dialogsKeepTheirButtons ()
  {
    Restore const restore;
    qputenv ("NBM_SMALL_SCREEN", "0");
    QFont font {QStringLiteral ("Tahoma")};
    font.setPointSizeF (8.);
    qApp->setFont (font);
    qApp->setStyleSheet (nbm::themeStyleSheet (QStringLiteral ("Notte")));
    Window w;
    w.main.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&w.main));
    QDialog dialog {&w.main};
    auto * v = new QVBoxLayout {&dialog};
    auto * ok = new QPushButton {QStringLiteral ("OK"), &dialog};
    auto * edit = new QLineEdit {QStringLiteral ("14074"), &dialog};
    v->addWidget (ok);
    v->addWidget (edit);
    dialog.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&dialog));
    settle ();
    qInfo () << "dialogo: OK" << ok->height () << "campo" << edit->height ();
    QVERIFY2 (ok->height () >= 22 + 8 + 2, qPrintable (QString::number (ok->height ())));
    QVERIFY2 (edit->height () >= 22 + 4 + 2, qPrintable (QString::number (edit->height ())));
  }

  // schermo piccolo (sotto 1600x900, foglio di stile ridotto, gia' cosi' prima della voce 530): i pulsanti restano piccoli
  // e con il testo intero. Li' il carattere e' 8 pt e i margini 0: 15 px (testo 13 + bordo), come nelle versioni prima
  void smallScreenStaysSmall ()
  {
    Restore const restore;
    qputenv ("NBM_SMALL_SCREEN", "1");
    QFont font {QStringLiteral ("Tahoma")};
    font.setPointSizeF (8.);
    qApp->setFont (font);
    qApp->setStyleSheet (nbm::themeStyleSheet (QStringLiteral ("Notte")));
    Window w;
    w.main.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&w.main));
    settle ();
    for (auto const& it : nbm::buttons::collect (&w.main))
      {
        auto const what = QStringLiteral ("%1 «%2» %3x%4, carattere %5 px").arg (it.name, it.text).arg (it.rect.width ())
          .arg (it.rect.height ()).arg (it.fontH);
        qInfo ().noquote () << what;
        QVERIFY2 (it.rect.height () >= 15, qPrintable (what));
        QVERIFY2 (it.rect.height () <= std::max (20, it.fontH + 8), qPrintable (what));
        QVERIFY2 (!it.narrow, qPrintable (what + QStringLiteral (": testo troncato")));
      }
  }

  // voce 719: il messaggio della barra di stato (vista JTDX) nel colore delle scritte della barra, non in quello della finestra
  void statusBarMessageReadable ()
  {
    Restore const restore;
    for (auto const * name : {"Chiaro", "Notte"})
      {
        auto const theme = QString::fromLatin1 (name);
        qApp->setStyleSheet (nbm::themeStyleSheet (theme));
        QMainWindow w;
        w.statusBar ()->showMessage (QStringLiteral ("Prova"));
        w.show ();
        QVERIFY (QTest::qWaitForWindowExposed (&w));
        QCOMPARE (w.statusBar ()->palette ().windowText ().color (), QColor {nbm::themeColor (theme, QStringLiteral ("barfore"))});
      }
  }
};

QTEST_MAIN (TestNbmButtonHeight)
#include "test_nbm_button_height.moc"
