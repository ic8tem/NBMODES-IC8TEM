// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 827): prova senza schermo del rimando «Opzioni LoTW…» accanto ai Filtri, vista per vista a
// 1024x768 (NBM_V827_CHECK=<file>, con NBM_TEST_GUI e NBM_TEST_NO_TX; ctest test_wsjtx_lotw_rimandi_it e _de). In ogni vista:
// clic destro su Filtri, pannello «Altro…» e finestra Filtri; il pulsante della finestra apre davvero le Impostazioni sul
// riquadro LoTW. Nella vista normale anche la testata della scheda e la voce di menu. Mai la TX.
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <functional>
#include <memory>

#include <QApplication>
#include <QCheckBox>
#include <QContextMenuEvent>
#include <QDateEdit>
#include <QDialog>
#include <QElapsedTimer>
#include <QGroupBox>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QTimer>
#include <QToolButton>

#include "NbmCheckReport.hpp"
#include "NbmListenBlock.hpp"

void MainWindow::nbmV827Check (QString const& file)
{
  struct State {QStringList out; int errors {0}; bool tx {false};};
  auto st = std::make_shared<State> ();
  auto check = [st] (QString const& what, bool ok) {
      st->out << (ok ? QStringLiteral ("ok      ") : QStringLiteral ("ERRORE  ")) + what;
      if (!ok) ++st->errors;
    };
  connect (ui->autoButton, &QPushButton::toggled, this, [st] (bool on) {st->tx = st->tx || on;});
  auto * act = findChild<QAction *> (QStringLiteral ("nbmActLotwOptions"));
  check (QStringLiteral ("voce Opzioni LoTW, una sola"), act && findChildren<QAction *> (QStringLiteral ("nbmActLotwOptions")).size () == 1);

  // si vede intero, con la scritta che ci sta, dentro la sua finestra
  auto whole = [check] (QString const& where, QAbstractButton * b) {
      if (!b) {check (where + QStringLiteral (": pulsante che manca"), false); return;}
      int const text = b->sizeHint ().width ();
      auto const part = b->visibleRegion ().boundingRect ();
      check (QStringLiteral ("%1: %2 «%3» intero (%4x%5, ne servono %6, in vista %7x%8)").arg (where, b->objectName (), b->text ()).arg (b->width ())
             .arg (b->height ()).arg (text).arg (part.width ()).arg (part.height ()),
             b->isVisible () && b->width () >= text && part.width () >= b->width () - 1 && part.height () >= b->height () - 1);
    };
  // preme il rimando e aspetta le Impostazioni (che possono attendere la fine del periodo); poi Annulla
  auto opens = [this, check] (QString const& where, std::function<void ()> press) {
      auto seen = std::make_shared<bool> (false);
      auto dialog = [] () -> QDialog * {
          for (auto * w : QApplication::topLevelWidgets ())
            if (w->objectName () == QLatin1String ("configuration_dialog") && w->isVisible ()) return qobject_cast<QDialog *> (w);
          return nullptr;
        };
      QTimer poll;
      connect (&poll, &QTimer::timeout, this, [=, &poll] {
          auto * d = dialog ();
          if (!d) return;
          poll.stop ();
          QTimer::singleShot (400, d, [=] {
              auto * box = d->findChild<QGroupBox *> (QStringLiteral ("groupBox_11"));
              auto * until = d->findChild<QCheckBox *> (QStringLiteral ("nbmLotwUntilOn"));
              auto * date = d->findChild<QDateEdit *> (QStringLiteral ("nbmLotwUntilDate"));
              auto const all = [] (QWidget * w) {return w && w->visibleRegion ().boundingRect ().size () == w->size () && w->width () >= w->minimumSizeHint ().width ();};
              check (where + QStringLiteral (": Impostazioni aperte sul riquadro LoTW, «fino al» e data interi"), box && all (until) && all (date));
              *seen = true;
              d->reject ();
            });
        });
      m_config.select_tab (0);   // le Impostazioni ricordano la linguetta: deve portarci il rimando
      poll.start (100);
      press ();
      QElapsedTimer t;
      t.start ();
      while (!*seen && t.elapsed () < 20000) QCoreApplication::processEvents (QEventLoop::AllEvents | QEventLoop::WaitForMoreEvents, 100);
      while (dialog () && t.elapsed () < 22000) QCoreApplication::processEvents (QEventLoop::AllEvents, 50);
      if (!*seen) check (where + QStringLiteral (": le Impostazioni non si sono aperte"), false);
    };

  auto view = [this, check] (char const * n) {
      return [this, check, n] {
          nbmDropAlerts (true);
          if (auto * a = findChild<QAction *> (QString::fromLatin1 (n)); a && !a->isChecked ()) a->trigger ();
          QTimer::singleShot (800, this, [this, check, n] {
              auto * a = findChild<QAction *> (QString::fromLatin1 (n));
              check (QStringLiteral ("vista %1 scelta").arg (QLatin1String {n}), a && a->isChecked ());
              resize (1024, 768);
            });
        };
    };
  auto links = [=] (QString const& where) {
      return [=] {
          nbmDropAlerts (true);
          check (QStringLiteral ("%1: finestra non allargata (%2x%3)").arg (where).arg (width ()).arg (height ()), width () <= 1024);
          // 1. clic destro su Filtri
          QToolButton * filters {nullptr};
          for (auto * b : findChildren<nbm::listen::Block *> ())
            if (b->isVisibleTo (this)) filters = b->findChild<QToolButton *> (QStringLiteral ("nbmListenFilters"));
          check (where + QStringLiteral (": pulsante Filtri in vista"), filters);
          if (filters)
            {
              bool found = false;
              QTimer::singleShot (300, this, [&found, act] {
                  if (auto * m = qobject_cast<QMenu *> (QApplication::activePopupWidget ()))
                    {
                      found = m->actions ().contains (act);
                      m->close ();
                    }
                });
              QContextMenuEvent e {QContextMenuEvent::Mouse, filters->rect ().center (), filters->mapToGlobal (filters->rect ().center ())};
              QCoreApplication::sendEvent (filters, &e);
              check (where + QStringLiteral (": rimando nel clic destro su Filtri"), found);
            }
          // 2. pannello «Altro…»
          nbmListenOpenPanel ();
          QCoreApplication::processEvents ();
          whole (where + QStringLiteral (", pannello Altro"), m_nbmListenPanel->findChild<QPushButton *> (QStringLiteral ("nbmListenLotwOptions")));
          if (auto * b = m_nbmListenPanel->findChild<QPushButton *> (QStringLiteral ("nbmListenLotwOptions")))
            {
              // il pannello supera i 1024 px anche senza il rimando (tre colonne): qui conta che il rimando non lo allarghi
              auto const needs = [this] {
                  QCoreApplication::processEvents ();
                  QCoreApplication::sendPostedEvents (nullptr, QEvent::LayoutRequest);
                  return m_nbmListenPanel->sizeHint ().width ();
                };
              int const with = needs ();
              b->hide ();
              int const without = needs ();
              b->show ();
              needs ();
              check (QStringLiteral ("%1: pannello Altro non allargato dal rimando (%2 px, senza %3)").arg (where).arg (with).arg (without), with <= without);
              if (where == QLatin1String ("Normale")) opens (where + QStringLiteral (", pannello Altro"), [b] {b->click ();});
            }
          m_nbmListenPanel->hide ();
          // 3. finestra Filtri: il pulsante apre le Impostazioni sopra di lei, e lei resta aperta
          QTimer::singleShot (400, this, [=] {
              auto * d = qobject_cast<QDialog *> (QApplication::activeModalWidget ());
              auto * b = d ? d->findChild<QPushButton *> (QStringLiteral ("nbmFilterLotwOptions")) : nullptr;
              whole (where + QStringLiteral (", finestra Filtri"), b);
              if (d) check (QStringLiteral ("%1: finestra Filtri larga %2").arg (where).arg (d->width ()), d->width () <= 1024);
              if (b) opens (where + QStringLiteral (", finestra Filtri"), [b] {b->click ();});
              if (d) check (where + QStringLiteral (": la finestra Filtri resta aperta"), d->isVisible ());
              if (d) d->reject ();
            });
          nbmFilterDialog ();
        };
    };

  auto steps = std::make_shared<QList<std::function<void ()>>> ();
  *steps << view ("nbmActViewNormal") << links (QStringLiteral ("Normale")) << [=] {
      auto * m = findChild<QMenu *> (QStringLiteral ("nbmMenuRows"));
      check (QStringLiteral ("menu Righe da mostrare: rimando"), m && m->actions ().contains (act));
      resize (1600, 900);   // a 1024 la colonna destra e' ripiegata: la scheda c'e' solo in una finestra piu' larga
    } << [=] {
      auto * card = findChild<QToolButton *> (QStringLiteral ("nbmCardLotwOptions"));
      check (QStringLiteral ("scheda Opzioni ascolto: rimando in vista"), card && card->isVisible ());
      if (!card || !card->isVisible ()) return;
      whole (QStringLiteral ("scheda Opzioni ascolto"), card);
      for (auto * l : card->parentWidget ()->findChildren<QLabel *> (QStringLiteral ("nbmCardTitle"), Qt::FindDirectChildrenOnly))
        if (l->isVisible ())
          check (QStringLiteral ("scheda: titolo «%1» intero (%2 di %3) e non coperto").arg (l->text ()).arg (l->width ()).arg (l->sizeHint ().width ()),
                 l->width () >= l->sizeHint ().width () && !l->geometry ().intersects (card->geometry ()));
      opens (QStringLiteral ("scheda Opzioni ascolto"), [card] {card->click ();});
    }
         << view ("nbmActViewCompact") << links (QStringLiteral ("Compatta"))
         << view ("nbmActView1024") << [=] {
      // voce 528: nella 1024 il blocco d'ascolto (con Filtri) si vede solo col riquadro Comandi aperto dall'operatore
      check (QStringLiteral ("1024: il riquadro Comandi si puo' aprire"), nbm1024CanOpenCommands ());
      nbm1024SetCommands (true);
    } << links (QStringLiteral ("1024"))
         << [=] {nbm1024SetCommands (false);} << view ("nbmActViewJtdx") << links (QStringLiteral ("JTDX"))
         << view ("nbmActViewMshv") << links (QStringLiteral ("MSHV"));
  auto run = std::make_shared<std::function<void (int)>> ();
  *run = [=] (int i) {
      if (i >= steps->size ())
        {
          check (QStringLiteral ("Abilita TX mai acceso"), !st->tx && !m_auto);
          nbm::writeCheckReport (file, st->out, st->errors);
          QCoreApplication::exit (st->errors ? 1 : 0);
          return;
        }
      steps->at (i) ();
      QTimer::singleShot (2000, this, [run, i] {(*run) (i + 1);});
    };
  (*run) (0);
}
