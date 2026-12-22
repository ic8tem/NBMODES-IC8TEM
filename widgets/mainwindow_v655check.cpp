// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voci 655-658, CE3SX): prove senza schermo nel programma vero, solo con NBM_TEST_GUI e
// NBM_V655_CHECK=<file> (ctest test_wsjtx_tx1_*).
// IC8TEM: «tutto deve essere visibile in tutte le gui»: ogni parte passa in rassegna vista normale, Classica, compatta, Vista
// 1024, JTDX e MSHV, in chiaro e in scuro. NBM_V655_PART dice quale (NBM_V655_SIZE=LxA: tutte le viste a questa misura):
//   tx1      voce 658: il doppio clic salta Tx1 e la scelta resta dopo Esc, F4, un DX nuovo, Hound, Pile-up, cambio di modo e
//            nominativo composto; vale nella Multi Answer; si vede ovunque. Finisce con Tx1 saltato
//   riavvio  voce 658: al riavvio Tx1 e' ancora saltato (dopo tx1, stesse impostazioni)
// Scrive OK/ERRORE nel file ed esce con 1 se c'e' un errore. NBM_V655_GRAB=<cartella> salva anche le foto (solo di notte).

#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <cstdlib>
#include <functional>
#include <memory>

#include <QAbstractButton>
#include <QAction>
#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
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
  // chi schiaccia un comando: altezza e altezza minima di lui e di chi lo contiene, fino alla finestra
  auto heights = [] (QWidget * w) {
      QStringList r;
      for (; w; w = w->isWindow () ? nullptr : w->parentWidget ())
        r << QStringLiteral ("%1 %2/%3").arg (w->objectName ().isEmpty () ? QString::fromLatin1 (w->metaObject ()->className ()) : w->objectName ())
               .arg (w->height ()).arg (std::max (w->minimumHeight (), w->minimumSizeHint ().height ()));
      return QStringLiteral (" [") + r.join (QStringLiteral (" < ")) + QLatin1Char (']');
    };
  // la finestra si dispone in piu' passate, piu' lente col PC carico: si guarda quando i comandi stanno fermi (al massimo 5 s)
  auto steady = [this] {
      auto places = [this] {
          QList<QRect> r;
          for (QWidget * w : {static_cast<QWidget *> (ui->txb1), static_cast<QWidget *> (ui->tx1), static_cast<QWidget *> (ui->dxCallEntry), static_cast<QWidget *> (ui->dxGridEntry)})
            for (; w; w = w->isWindow () ? nullptr : w->parentWidget ()) r << w->geometry ();
          return r;
        };
      auto was = places ();
      for (int i = 0, still = 0; i < 20 && still < 3; ++i)
        {
          QEventLoop loop;
          QTimer::singleShot (250, &loop, &QEventLoop::quit);
          loop.exec ();
          auto const now = places ();
          still = now == was ? still + 1 : 0;
          was = now;
        }
    };
  // Tx1 saltato (o usato) davvero, e si vede: pulsante e messaggio interi in finestra, «Tx1» barrato solo se saltato
  auto tx1Is = [=] (QString const& when, bool skipped) {
      bool const off = !ui->tx1->isEnabled (), struck = ui->txb1->font ().strikeOut ();
      bool const word = !skipped || !ui->tx1->text ().isEmpty () || !ui->tx1->placeholderText ().isEmpty ();
      bool seen = false, even = false, high = false;
      for (int i = 0; i < 2 && !(seen && even && high); ++i)
        {
          if (i) steady ();   // si stava ancora disponendo (cambio di modo)?
          auto whole = [] (QWidget * w) {return w->isVisible () && w->visibleRegion ().boundingRect ().size () == w->size ();};
          seen = whole (ui->txb1) && whole (ui->tx1);
          even = std::abs (ui->txb1->height () - ui->txb2->height ()) <= 1;   // righe divise a 1 px
          high = ui->txb1->height () >= ui->txb1->fontMetrics ().ascent () + 2;
        }
      check (when, off == skipped && struck == skipped && seen && even && word && high,
             QStringLiteral ("Tx1 %1, scritta %2, %3, pulsanti Tx1 %4x%5 e Tx2 %6x%7, campo «%8%9»")
               .arg (off ? QStringLiteral ("saltato") : QStringLiteral ("usato"), struck ? QStringLiteral ("barrata") : QStringLiteral ("normale"),
                     seen ? QStringLiteral ("in vista") : QStringLiteral ("NON in vista"))
               .arg (ui->txb1->width ()).arg (ui->txb1->height ()).arg (ui->txb2->width ()).arg (ui->txb2->height ())
               .arg (ui->tx1->text (), ui->tx1->text ().isEmpty () ? ui->tx1->placeholderText () : QString {})
             + (seen && high ? QString {} : heights (ui->txb1)));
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
  auto settle = [steps] {for (int i = 0; i < 6; ++i) *steps << [] {};};   // la vista normale si rimisura in piu' passate
  auto const part = qEnvironmentVariable ("NBM_V655_PART", QStringLiteral ("tx1"));
  auto const same = qEnvironmentVariable ("NBM_V655_SIZE").split (QLatin1Char ('x'));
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
      // prima tutte le viste col tema chiaro, poi tutte con lo scuro: il cambio di tema e' il passo piu' lento (5 s e piu')
      for (bool const dark : {false, true})
        {
          auto const colour = dark ? QStringLiteral ("scuro") : QStringLiteral ("chiaro");
          *steps << [=] {theme (dark ? QStringLiteral ("Notte") : QStringLiteral ("Chiaro"));};
          for (auto const& v : views)
            {
              auto const name = QString::fromUtf8 (v.name);
              QSize const size = same.size () == 2 ? QSize {same[0].toInt (), same[1].toInt ()} : QSize {v.w, v.h};
              *steps << [=] {nbmDropAlerts (); for (auto const& a : v.acts) act (a); resize (size);}   // «Nessun audio» del PC di prova
                     << [=] {resize (size);}   // ora la vista e' disposta e il suo minimo e' quello vero
                     << [=] {steady (); look (name + QStringLiteral (", ") + colour, name); grabTo (part + '-' + name + '-' + colour);};
            }
        }
      *steps << [=] {act (QStringLiteral ("nbmActViewNormal")); act (QStringLiteral ("nbmActArr_auto")); resize (1600, 900);};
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
          m_nbmExpQ65 = true;   // voce 270: Q65 e' bloccato di serie e il suo avviso fermerebbe la prova
          mode (ui->actionFT8);
        };
      settle ();
      *steps << [=] {if (!m_tx1_enabled_preference) twice (ui->txb1);}   // le impostazioni di una prova di prima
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
      *steps << [=] {theme (QStringLiteral ("WSJT-X classico"));};
      settle ();
      *steps << [=] {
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
      *steps << [=] {if (isMaximized ()) showNormal (); nbmDropAlerts (); resize (1600, 900);};
      settle ();
      *steps << [=] {tx1Is (QStringLiteral ("al riavvio"), true); dx (QStringLiteral ("SP9ABC"), QStringLiteral ("JN99"));}
             << [=] {next (QStringLiteral ("al riavvio si parte dal rapporto"), 2);};
    }

  auto * t = new QTimer {this};
  t->setInterval (500);
  connect (t, &QTimer::timeout, this, [st, steps, t, file] {
      if (!steps->isEmpty ())
        {
          auto const f = steps->takeFirst ();
          t->stop ();   // una finestra modale fa girare gli eventi: il passo dopo aspetta questo
          f ();
          t->start ();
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
