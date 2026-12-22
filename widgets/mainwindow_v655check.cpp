// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voci 655-658, CE3SX): prove senza schermo nel programma vero, solo con NBM_TEST_GUI e
// NBM_V655_CHECK=<file> (ctest test_wsjtx_tx1_*). IC8TEM: «tutto deve essere visibile in tutte le gui»: ogni parte passa in
// rassegna vista normale, Classica, compatta, Vista 1024, JTDX e MSHV, in chiaro e in scuro. NBM_V655_PART dice quale:
//   tx1      voce 658: il doppio clic salta Tx1 e la scelta resta dopo Esc, F4, un DX nuovo, Hound, Pile-up, cambio di modo e
//            nominativo composto; vale nella Multi Answer; si vede ovunque. Finisce con Tx1 saltato
//   riavvio  voce 658: al riavvio Tx1 e' ancora saltato (dopo tx1, stesse impostazioni)
// Scrive OK/ERRORE nel file ed esce con 1 se c'e' un errore. NBM_V655_GRAB=<cartella> salva anche le foto (solo di notte).

#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <functional>
#include <memory>

#include <QAbstractButton>
#include <QAction>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QTextStream>
#include <QTimer>

#include "Logger.hpp"

void MainWindow::nbmV655Check (QString const& file)
{
  struct State
  {
    QStringList lines;
    int errors {0};
  };
  auto st = std::make_shared<State> ();
  auto check = [st] (QString const& what, bool ok, QString const& detail) {
      if (!ok) ++st->errors;
      st->lines << (ok ? QStringLiteral ("OK     ") : QStringLiteral ("ERRORE ")) + what + QStringLiteral (": ") + detail;
    };
  auto act = [this] (QString const& n) {auto * a = findChild<QAction *> (n); if (a) a->trigger (); return a != nullptr;};
  auto theme = [this] (QString const& key) {
      if (auto * m = findChild<QMenu *> (QStringLiteral ("nbmMenuTheme")))
        for (auto * a : m->actions ()) if (a->data ().toString () == key && !a->isChecked ()) a->trigger ();
    };
  auto key = [this] (int k) {
      for (auto t : {QEvent::KeyPress, QEvent::KeyRelease})
        {
          QKeyEvent e {t, k, Qt::NoModifier};
          QCoreApplication::sendEvent (this, &e);
        }
    };
  auto twice = [] (QWidget * w) {   // doppio clic col mouse: clic, doppio clic, clic, come lo manda il sistema
      QPoint const c = w->rect ().center ();
      for (auto t : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease, QEvent::MouseButtonDblClick, QEvent::MouseButtonRelease})
        {
          QMouseEvent e {t, c, w->mapToGlobal (c), Qt::LeftButton, t == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier};
          QCoreApplication::sendEvent (w, &e);
        }
    };
  auto grabTo = [this] (QString const& name) {
      auto const dir = qEnvironmentVariable ("NBM_V655_GRAB");
      if (dir.isEmpty ()) return;
      QDir {}.mkpath (dir);
      grab ().save (QDir {dir}.filePath (name + QStringLiteral (".png")));
    };
  // Tx1 saltato (o usato) davvero, e si vede: pulsante e messaggio interi in finestra, «Tx1» barrato solo se saltato
  auto tx1Is = [=] (QString const& when, bool skipped) {
      auto whole = [] (QWidget * w) {return w->isVisible () && w->visibleRegion ().boundingRect ().size () == w->size ();};
      bool const off = !ui->tx1->isEnabled (), struck = ui->txb1->font ().strikeOut ();
      bool const seen = whole (ui->txb1) && whole (ui->tx1), even = ui->txb1->size () == ui->txb2->size ();
      bool const word = !skipped || !ui->tx1->text ().isEmpty () || !ui->tx1->placeholderText ().isEmpty ();
      check (when, off == skipped && struck == skipped && seen && even && word,
             QStringLiteral ("Tx1 %1, scritta %2, %3, pulsanti Tx1 %4x%5 e Tx2 %6x%7, campo «%8%9»")
               .arg (off ? QStringLiteral ("saltato") : QStringLiteral ("usato"), struck ? QStringLiteral ("barrata") : QStringLiteral ("normale"),
                     seen ? QStringLiteral ("in vista") : QStringLiteral ("NON in vista"))
               .arg (ui->txb1->width ()).arg (ui->txb1->height ()).arg (ui->txb2->width ()).arg (ui->txb2->height ())
               .arg (ui->tx1->text (), ui->tx1->text ().isEmpty () ? ui->tx1->placeholderText () : QString {}));
    };
  auto next = [=] (QString const& when, int n) {
      check (when, (n == 1 ? ui->txrb1 : ui->txrb2)->isChecked (),
             QStringLiteral ("prossimo messaggio Tx%1").arg (ui->txrb1->isChecked () ? 1 : ui->txrb2->isChecked () ? 2 : ui->txrb6->isChecked () ? 6 : 0));
    };
  auto dx = [=] (QString const& call, QString const& grid) {
      ui->dxCallEntry->setText (call);
      ui->dxGridEntry->setText (grid);
      ui->genStdMsgsPushButton->click ();
    };
  auto mode = [this] (QAction * a) {QTimer::singleShot (0, this, [a] {a->trigger ();});};   // una modale non ferma la prova

  auto steps = std::make_shared<QList<std::function<void ()>>> ();
  auto const part = qEnvironmentVariable ("NBM_V655_PART", QStringLiteral ("tx1"));
  // ogni vista, in chiaro e in scuro
  struct View {char const * name; QStringList acts; int w, h;};
  QList<View> const views {
    {"normale", {QStringLiteral ("nbmActViewNormal"), QStringLiteral ("nbmActArr_auto")}, 1600, 900},
    {"Classica", {QStringLiteral ("nbmActViewNormal"), QStringLiteral ("nbmActArr_classic")}, 1600, 900},
    {"compatta", {QStringLiteral ("nbmActArr_auto"), QStringLiteral ("nbmActViewCompact")}, 1366, 768},
    {"1024", {QStringLiteral ("nbmActView1024")}, 1024, 705},
    {"JTDX", {QStringLiteral ("nbmActViewNormal"), QStringLiteral ("nbmActViewJtdx")}, 1366, 768},
    {"MSHV", {QStringLiteral ("nbmActViewNormal"), QStringLiteral ("nbmActViewMshv")}, 1366, 768}};
  auto everyView = [=] (std::function<void (QString const& where, QString const& view)> const& look) {
      for (auto const& v : views)
        {
          auto const name = QString::fromUtf8 (v.name);
          *steps << [=] {
              for (auto const& a : v.acts) act (a);
              resize (v.w, v.h);
              theme (QStringLiteral ("Chiaro"));
            }
                 << [=] {look (name + QStringLiteral (", chiaro"), name); grabTo (part + '-' + name + QStringLiteral ("-chiaro")); theme (QStringLiteral ("Notte"));}
                 << [=] {look (name + QStringLiteral (", scuro"), name); grabTo (part + '-' + name + QStringLiteral ("-scuro"));};
        }
      *steps << [=] {act (QStringLiteral ("nbmActViewNormal")); act (QStringLiteral ("nbmActArr_auto")); resize (1600, 900); theme (QStringLiteral ("Chiaro"));};
    };

  if (part == QLatin1String ("tx1"))
    {
      *steps << [=] {
          if (isMaximized ()) showNormal ();
          nbmDropAlerts ();   // avvisi del collaudo
          resize (1600, 900);
          m_config.set_my_station (QStringLiteral ("CE3SX"), QStringLiteral ("FF46"));
          nbmProfApplyStation ();
          if (m_nbmMaAct && m_nbmMaAct->isChecked ()) m_nbmMaAct->setChecked (false);
          act (QStringLiteral ("nbmActViewNormal"));
          theme (QStringLiteral ("Chiaro"));
          mode (ui->actionFT8);
        }
             << [=] {if (!m_tx1_enabled_preference) twice (ui->txb1);}   // le impostazioni di una prova di prima
             << [=] {dx (QStringLiteral ("SP9ABC"), QStringLiteral ("JN99"));}
             << [=] {
                  tx1Is (QStringLiteral ("di serie"), false);
                  next (QStringLiteral ("di serie, DX nuovo"), 1);
                  twice (ui->txb1);
                }
             << [=] {
                  tx1Is (QStringLiteral ("doppio clic su Tx1"), true);
                  next (QStringLiteral ("doppio clic su Tx1, si passa al rapporto"), 2);
                  key (Qt::Key_Escape);
                }
             << [=] {
                  tx1Is (QStringLiteral ("dopo Esc"), true);
                  dx (QStringLiteral ("LZ1XYZ"), QStringLiteral ("KN22"));
                }
             << [=] {
                  tx1Is (QStringLiteral ("DX nuovo dopo Esc"), true);
                  next (QStringLiteral ("DX nuovo dopo Esc"), 2);
                  key (Qt::Key_F4);
                }
             << [=] {tx1Is (QStringLiteral ("Pulisci DX (F4)"), true); configureHound (true, ModeEntry::RetunePolicy::Preserve);}
             << [=] {tx1Is (QStringLiteral ("in Hound Tx1 serve"), false); configureHound (false, ModeEntry::RetunePolicy::Preserve);}
             << [=] {tx1Is (QStringLiteral ("tornato da Hound da solo"), true); configureHound (true, ModeEntry::RetunePolicy::Preserve);}
             << [=] {QMetaObject::invokeMethod (this, "on_ft8Button_clicked");}
             << [=] {tx1Is (QStringLiteral ("da Hound col pulsante FT8"), true); m_config.set_my_station (QStringLiteral ("CE3SX/QRP1"), QStringLiteral ("FF46")); nbmProfApplyStation ();}
             << [=] {tx1Is (QStringLiteral ("nominativo composto, Tx1 serve"), false); m_config.set_my_station (QStringLiteral ("CE3SX"), QStringLiteral ("FF46")); nbmProfApplyStation ();}
             << [=] {tx1Is (QStringLiteral ("di nuovo col nominativo semplice"), true); mode (ui->actionFT4);}
             << [=] {tx1Is (QStringLiteral ("in FT4"), true); mode (ui->actionQ65);}
             << [=] {
                  tx1Is (QStringLiteral ("in Q65"), true);
                  m_config.setSpecial_Q65_Pileup ();
                  mode (ui->actionQ65);
                }
             << [=] {
                  check (QStringLiteral ("Q65 Pile-up, si parte dal rapporto"), !ui->tx1->isEnabled () && !ui->txb1->isEnabled (),
                         QStringLiteral ("Tx1 %1").arg (ui->txb1->isEnabled () ? QStringLiteral ("usabile") : QStringLiteral ("spento")));
                  QMetaObject::invokeMethod (this, "on_q65Button_clicked");
                }
             << [=] {tx1Is (QStringLiteral ("finito il Pile-up"), true); mode (ui->actionFT8);}
             << [=] {
                  tx1Is (QStringLiteral ("di nuovo in FT8"), true);
                  // Multi Answer: una stazione cliccata, che non mi chiama
                  if (m_nbmMaAct) m_nbmMaAct->setChecked (true);
                  doubleClickOnCall (QStringLiteral ("120000 -10  0.2 1500 ~  CQ OK1ABC JN79"), QStringLiteral ("OK1ABC"), Qt::NoModifier, QStringLiteral ("OK1ABC"));
                  check (QStringLiteral ("Multi Answer, in coda"), m_nbmMaOn && m_nbmMaQueue.size () == 1, QStringLiteral ("%1 in coda").arg (m_nbmMaQueue.size ()));
                  nbmMaAnswerNow (0, QStringLiteral ("prova"));
                }
             << [=] {
                  check (QStringLiteral ("Multi Answer, risponde a chi si clicca"), ui->dxCallEntry->text () == QLatin1String ("OK1ABC"), ui->dxCallEntry->text ());
                  next (QStringLiteral ("Multi Answer, si parte dal rapporto"), 2);
                  if (m_nbmMaAct) m_nbmMaAct->setChecked (false);
                  key (Qt::Key_Escape);
                }
             << [=] {tx1Is (QStringLiteral ("dopo la Multi Answer"), true);};
      everyView ([=] (QString const& where, QString const& view) {
          tx1Is (where, true);
          if (view == QLatin1String ("JTDX"))
            {
              auto * box = findChild<QAbstractButton *> (QStringLiteral ("nbmJtdxSkipTx1"));
              check (where + QStringLiteral (", casella SkipTx1"), box && box->isVisible () && box->isChecked (), box && box->isChecked () ? QStringLiteral ("segnata") : QStringLiteral ("vuota"));
            }
          key (Qt::Key_Escape);
        });
      *steps << [=] {theme (QStringLiteral ("WSJT-X classico"));}
             << [=] {
                  tx1Is (QStringLiteral ("tema WSJT-X classico"), true);
                  theme (QStringLiteral ("Chiaro"));
                  auto * a = findChild<QAction *> (QStringLiteral ("nbmActSkipTx1"));
                  check (QStringLiteral ("voce del menu Automatismi"), a && a->isChecked (), a ? a->text () : QStringLiteral ("manca"));
                  if (a) a->trigger ();
                }
             << [=] {tx1Is (QStringLiteral ("rimesso dal menu"), false); dx (QStringLiteral ("SP9ABC"), QStringLiteral ("JN99"));}
             << [=] {next (QStringLiteral ("rimesso, si parte dal locatore"), 1); twice (ui->txb1);}   // finisce saltato, per «riavvio»
             << [=] {tx1Is (QStringLiteral ("saltato di nuovo"), true); key (Qt::Key_Escape);};
    }
  else if (part == QLatin1String ("riavvio"))
    {
      *steps << [=] {if (isMaximized ()) showNormal (); nbmDropAlerts (); resize (1600, 900);}
             << [=] {tx1Is (QStringLiteral ("al riavvio"), true); dx (QStringLiteral ("SP9ABC"), QStringLiteral ("JN99"));}
             << [=] {next (QStringLiteral ("al riavvio si parte dal rapporto"), 2);};
    }

  auto * t = new QTimer {this};
  t->setInterval (part == QLatin1String ("tx1") ? 700 : 900);
  connect (t, &QTimer::timeout, this, [st, steps, t, file] {
      if (!steps->isEmpty ())
        {
          auto const f = steps->takeFirst ();
          f ();
          return;
        }
      t->stop ();
      QFile out {file};
      if (out.open (QIODevice::WriteOnly | QIODevice::Text))
        {
          QTextStream ts {&out};
          ts.setCodec ("UTF-8");
          ts << st->lines.join ('\n') << '\n' << (st->lines.size () - st->errors) << " controlli giusti, " << st->errors << " errori\n";
        }
      LOG_INFO ("Voci 655-658, prova: " << st->errors << " errori");
      QCoreApplication::exit (st->errors ? 1 : 0);
    });
  t->start ();
}
