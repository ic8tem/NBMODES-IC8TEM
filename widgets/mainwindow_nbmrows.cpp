// NBMODES-IC8TEM, voce 478 (17/12, IC8TEM: «poi mettere a scelta dalle opzioni la visualizzazione di bande e modi. se si
// decida di non far comparire bande e modi, deve comunque comparire un menu a tendina per scelta di bande e modi nel
// fascione blu»; «Nascoste sotto 1100 px»):
//   - Una scelta, NBM/Layout/ModeBandRows: «auto» (di serie), «show» o «hide». Di serie le righe Modo e Banda sotto la barra
//     blu si vedono da 1100 px di finestra in su e sotto partono nascoste; se l'operatore sceglie a mano «mostra» o
//     «nascondi» vale la sua scelta a ogni larghezza (nbm::headerfit::rows, provato in test_nbm_header_fit).
//     Si cambia in Vista › «Mostra le righe Modo e Banda» (scelta a mano) e in Impostazioni › Varie (anche «automatico»).
//   - Nascoste, le due righe spariscono dalla finestra (le decodifiche prendono l'altezza) e nella barra blu in alto
//     compaiono le tendine Modo e Banda, con gli stessi modi e le stesse bande delle pillole (quelli spenti in «Pulsanti
//     dei modi e delle bande» restano spenti). Le tendine fanno il clic della pillola: il comando vero resta quello.
//   - Vale per la vista normale, in alto o a colonna (Vista › Bande e modi a destra). Le altre viste non hanno le righe:
//     JTDX, compatta e MSHV hanno le loro tendine e non cambia niente.
//   - Cosa sta nella barra blu e cosa cede con poco spazio: widgets/NbmHeaderFit.hpp.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "models/Bands.hpp"
#include "widgets/NbmHeaderFit.hpp"
#include "widgets/NbmSmallMore.hpp"
#include "widgets/NbmStrips.hpp"
#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QMouseEvent>
#include <QStandardPaths>
#include <QWheelEvent>
#include <functional>
#include <memory>
#include <QMenu>
#include <QSettings>
#include <QSignalBlocker>
#include <QTimer>

bool MainWindow::nbmModeBandRowsOn () const
{
  using namespace nbm::headerfit;
  // voce 740: sullo schermo piccolo in automatico sempre nascoste
  return nbm::smallmore::rowsShown (rows::choiceFrom (m_settings->value ("NBM/Layout/ModeBandRows").toString ()), width (), nbmSmallMore ());
}

void MainWindow::nbmModeBandRowsSetup ()
{
  auto * act = new QAction {tr ("Show the Mode and Band rows"), this};
  m_nbmRowsAct = act;
  act->setObjectName (QStringLiteral ("nbmActModeBandRows"));   // voce 412: il fumetto sta in NbmMenuTipTexts.cpp
  act->setCheckable (true);
  act->setChecked (nbmModeBandRowsOn ());
  // un clic e' una scelta a mano: vale a ogni larghezza (per tornare ad «automatico»: Impostazioni › Varie)
  connect (act, &QAction::toggled, this, [this] (bool on) {
      using namespace nbm::headerfit;
      m_settings->setValue ("NBM/Layout/ModeBandRows", rows::textOf (on ? rows::Choice::Show : rows::Choice::Hide));
      LOG_INFO ("Righe Modo e Banda: " << (on ? "mostrate" : "nascoste, tendine nella barra blu") << " (scelta a mano da Vista)");
      nbmApplyModeBandRows ();
    });
  ui->menuView->addAction (act);
  nbmSmallMoreSetup ();   // voce 740
  // IC8TEM-Claude (22/12, voce 568, IK0NHT; approvata da IC8TEM): le voci di «☰» in orizzontale. Facoltativa, spenta di serie
  auto * row = new QAction {tr ("Menu entries in a row (if there is room)"), this};
  m_nbmMenuRowAct = row;
  row->setObjectName (QStringLiteral ("nbmActMenuRow"));
  row->setCheckable (true);
  row->setChecked (m_settings->value ("NBM/Layout/MenuRow", false).toBool ());
  connect (row, &QAction::toggled, this, [this] (bool on) {
      m_settings->setValue ("NBM/Layout/MenuRow", on);
      LOG_INFO ("Voci del menu in orizzontale: " << (on ? "accese, se c'e' posto" : "spente"));
      nbmApplyMenuRow ();
    });
  ui->menuView->addAction (row);
  // Impostazioni › Varie cambia la stessa chiave: si rilegge quando la scheda salva
  connect (&m_config, &Configuration::extras_changed, this, [this] {
      nbmApplyModeBandRows ();
      nbmApplyMenuRow ();
    });
  // all'avvio a finestra costruita (giro successivo del ciclo degli eventi)
  QTimer::singleShot (0, this, [this] {nbmApplyModeBandRows ();});
  if (QStandardPaths::isTestModeEnabled () && qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_V478_DEMO"))
    QTimer::singleShot (9000, this, [this] {nbmRowsDemo ();});
}

// voce 568: a menu fatto, a ogni cambio di scelta (Vista o Impostazioni › Varie). Se le voci ci stanno lo decide TopBars
void MainWindow::nbmApplyMenuRow ()
{
  bool const on = m_settings->value ("NBM/Layout/MenuRow", false).toBool ();
  if (m_nbmMenuRowAct && m_nbmMenuRowAct->isChecked () != on)
    {
      QSignalBlocker block {m_nbmMenuRowAct.data ()};
      m_nbmMenuRowAct->setChecked (on);
    }
  auto * bars = qobject_cast<nbm::TopBars *> (m_nbmBars.data ());
  auto * root = findChild<QMenu *> (QStringLiteral ("nbmMenuMain"));
  if (bars && root) bars->setMenuRow (root, on);
}

// Chiamata all'avvio, a ogni cambio di scelta e a ogni disposizione della finestra (la larghezza decide in «auto»):
// se non cambia niente non fa niente
bool MainWindow::nbmApplyModeBandRows ()
{
  auto * bars = qobject_cast<nbm::TopBars *> (m_nbmBars.data ());
  if (!bars) return false;
  bool const on = nbmModeBandRowsOn ();
  if (m_nbmRowsAct && m_nbmRowsAct->isChecked () != on)
    {
      QSignalBlocker block {m_nbmRowsAct.data ()};   // la chiave e' gia' quella: niente giro
      m_nbmRowsAct->setChecked (on);
    }
  if (bars->rowsShown () == on) return false;
  LOG_INFO ("Righe Modo e Banda " << (on ? "mostrate" : "nascoste (tendine nella barra blu)") << ", finestra " << width () << " px");
  bars->setRowsShown (on);
  nbmApplyLayout ();   // la colonna a destra (Vista › Bande e modi a destra) sparisce o torna con le righe
  nbmProfRefresh ();   // tendine nella barra blu
  nbmFitMainArrangementSoon ();   // l'altezza liberata va alle decodifiche
  return true;
}

// IC8TEM-Claude (17/12, voce 478): prova a vista con clic VERI (eventi del mouse mandati alle tendine della barra blu e al loro
// elenco aperto), solo --test-mode con NBM_TEST_GUI e NBM_V478_DEMO=<cartella>. Nessuna radio (Rig=None), nessuna TX.
// Una foto per passo e «Prova 478 ...: ESITO OK/NON OK» nel registro
void MainWindow::nbmRowsDemo ()
{
  auto const dir = qEnvironmentVariable ("NBM_V478_DEMO");
  QDir {}.mkpath (dir);
  auto check = [this, dir] (QString const& step, bool ok, QString const& what) {
      LOG_INFO ("Prova 478 " << step << ": " << (ok ? "ESITO OK" : "ESITO NON OK") << " " << what);
      this->grab ().save (QDir {dir}.filePath (step + ".png"));
    };
  auto click = [] (QWidget * w, QPoint pos) {
      QMouseEvent press {QEvent::MouseButtonPress, pos, w->mapToGlobal (pos), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier};
      QApplication::sendEvent (w, &press);
      QMouseEvent release {QEvent::MouseButtonRelease, pos, w->mapToGlobal (pos), Qt::LeftButton, Qt::NoButton, Qt::NoModifier};
      QApplication::sendEvent (w, &release);
    };
  auto wheel = [] (QWidget * w) {
      QWheelEvent ev {QPointF {w->rect ().center ()}, QPointF {w->mapToGlobal (w->rect ().center ())}, QPoint {}, QPoint {0, -120},
                      Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false};
      QApplication::sendEvent (w, &ev);
    };
  auto steps = std::make_shared<QList<std::function<void ()>>> ();
  auto norm = [] (QString s) {return s.remove (QLatin1Char (' ')).toLower ();};
  auto target = std::make_shared<QString> ();
  // pick: sceglie con un clic vero sull'elenco aperto una voce diversa dalla corrente
  auto openAndPick = [this, click, target] (char const * name, QString const& wanted) {
      auto * c = findChild<QComboBox *> (QLatin1String {name});
      if (!c || !c->isVisible ()) return;
      click (c, c->rect ().center ());                      // apre l'elenco
      QTimer::singleShot (700, this, [c, click, wanted, target] {
          auto * view = c->view ();
          if (!view->isVisible ()) return;
          int row = -1;
          for (int i = 0; i < c->count (); ++i) if (c->itemText (i).remove (QLatin1Char (' ')).toLower () == wanted) row = i;
          if (row < 0) return;
          *target = c->itemText (row);
          click (view->viewport (), view->visualRect (view->model ()->index (row, 0)).center ());
        });
    };
  *steps
    << [this] {
         m_settings->setValue ("NBM/Layout/ModeBandRows", "hide");
         nbmApplyModeBandRows ();
       }
    << [this, check] {
         auto * m = findChild<QComboBox *> (QStringLiteral ("nbmHeaderMode"));
         auto * b = findChild<QComboBox *> (QStringLiteral ("nbmHeaderBand"));
         auto * bars = qobject_cast<nbm::TopBars *> (m_nbmBars.data ());
         check (QStringLiteral ("01-nascoste"), m && b && m->isVisible () && b->isVisible () && bars && bars->isHidden (),
                QStringLiteral ("tendine visibili=%1 righe nascoste=%2 modo=%3 banda=%4")
                .arg (m && m->isVisible ()).arg (bars && bars->isHidden ()).arg (m ? m->currentText () : QString {}).arg (b ? b->currentText () : QString {}));
       }
    << [this, openAndPick] {openAndPick ("nbmHeaderBand", QStringLiteral ("40m"));}
    << [this, check, norm] {
         auto * b = findChild<QComboBox *> (QStringLiteral ("nbmHeaderBand"));
         auto const now = norm (m_config.bands ()->find (m_operatingFrequency.rx ()));
         check (QStringLiteral ("02-banda-40m"), b && norm (b->currentText ()) == QStringLiteral ("40m") && now == QStringLiteral ("40m") && !b->view ()->isVisible (),
                QStringLiteral ("tendina=%1 banda del programma=%2 elenco chiuso=%3").arg (b ? b->currentText () : QString {}).arg (now).arg (b && !b->view ()->isVisible ()));
       }
    << [this, check, wheel] {   // rotella sulla tendina, senza e con il fuoco: non deve cambiare banda
         auto * b = findChild<QComboBox *> (QStringLiteral ("nbmHeaderBand"));
         if (!b) return;
         auto const before = m_config.bands ()->find (m_operatingFrequency.rx ());
         wheel (b);
         b->setFocus ();
         wheel (b);
         check (QStringLiteral ("03-rotella"), m_config.bands ()->find (m_operatingFrequency.rx ()) == before,
                QStringLiteral ("banda prima=%1 dopo=%2").arg (before, m_config.bands ()->find (m_operatingFrequency.rx ())));
         b->clearFocus ();
       }
    << [this, openAndPick] {openAndPick ("nbmHeaderMode", QStringLiteral ("ft4"));}
    << [this, check] {
         check (QStringLiteral ("04-modo-ft4"), m_mode == QStringLiteral ("FT4"), QStringLiteral ("modo del programma=%1").arg (m_mode));
       }
    << [this, openAndPick] {openAndPick ("nbmHeaderMode", QStringLiteral ("ft8"));}
    << [this, check] {
         check (QStringLiteral ("05-modo-ft8"), m_mode == QStringLiteral ("FT8"), QStringLiteral ("modo del programma=%1").arg (m_mode));
       }
    << [this] {
         m_settings->remove ("NBM/Layout/ModeBandRows");   // di nuovo «auto»
         nbmApplyModeBandRows ();
         LOG_INFO ("Prova 478: fine");
       };
  auto run = std::make_shared<std::function<void (int)>> ();
  *run = [this, steps, run] (int i) {
      if (i >= steps->size ()) return;
      (*steps)[i] ();
      QTimer::singleShot (1800, this, [run, i] {(*run) (i + 1);});
    };
  (*run) (0);
}
