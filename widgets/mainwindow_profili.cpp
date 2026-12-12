// NBMODES-IC8TEM, sottoprofili per nominativo (12/12, IC8TEM: «crea dei sottoprofili che si caricano nella GUI per piu'
// nominativi diversi che non perdano le decodifiche fatte», «bozzetto A va bene», «tutte» le viste, «solo nominativo e
// impostazioni», «la configurazione profilo di wsjtx io vorrei fosse unica sempre»).
//   - La configurazione di WSJT-X resta una sola. I sottoprofili (nome, nominativo, locatore) stanno nello stesso .ini,
//     in NBM/SubProfiles.
//   - Cambiare profilo applica nominativo e locatore come quando si salvano le Impostazioni, senza riavviare e senza
//     ricreare la finestra principale: le decodifiche restano in finestra da sole.
//   - Vista normale: linguette sotto le fasce Modo e Banda; «+» aggiunge un profilo (piccolo dialogo: nome, nominativo,
//     locatore); tasto destro su una linguetta: Modifica ed Elimina. Viste JTDX e compatta: tendina nella riga di stato.
//   - Niente cambio durante la TX.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "widgets/NbmStrips.hpp"
#include "widgets/NbmSubProfiles.hpp"
#include <QCoreApplication>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QTimer>

namespace
{
  using nbm::subprof::Profile;

  constexpr char const * kGroup = "NBM/SubProfiles";

  QList<Profile> loadList (QSettings * s)
  {
    QList<Profile> r;
    s->beginGroup (kGroup);
    int const n = s->beginReadArray ("List");
    for (int i = 0; i < n; ++i)
      {
        s->setArrayIndex (i);
        r << Profile {s->value ("Name").toString (), s->value ("Call").toString (), s->value ("Grid").toString ()};
      }
    s->endArray ();
    s->endGroup ();
    return r;
  }

  int loadActive (QSettings * s, int count)
  {
    auto const a = s->value (QString {"%1/Active"}.arg (kGroup), 0).toInt ();
    return a >= 0 && a < count ? a : 0;
  }

  void saveAll (QSettings * s, QList<Profile> const& list, int active)
  {
    s->beginGroup (kGroup);
    s->remove ("List");
    s->beginWriteArray ("List", list.size ());
    for (int i = 0; i < list.size (); ++i)
      {
        s->setArrayIndex (i);
        s->setValue ("Name", list[i].name);
        s->setValue ("Call", list[i].call);
        s->setValue ("Grid", list[i].grid);
      }
    s->endArray ();
    s->setValue ("Active", active);
    s->endGroup ();
    s->sync ();
  }

  // dialogo piccolo: nome, nominativo, locatore. false = annullato
  bool askProfile (QWidget * parent, Profile& p, QList<Profile> const& all, int ignore)
  {
    QDialog d {parent};
    d.setWindowTitle (ignore < 0 ? QCoreApplication::translate ("MainWindow", "New profile") : QCoreApplication::translate ("MainWindow", "Edit profile"));
    auto * form = new QFormLayout {&d};
    auto * name = new QLineEdit {p.name, &d};
    auto * call = new QLineEdit {p.call, &d};
    auto * grid = new QLineEdit {p.grid, &d};
    call->setMaxLength (12);
    grid->setMaxLength (6);
    form->addRow (QCoreApplication::translate ("MainWindow", "Name"), name);
    form->addRow (QCoreApplication::translate ("MainWindow", "Callsign"), call);
    form->addRow (QCoreApplication::translate ("MainWindow", "Grid locator"), grid);
    auto * err = new QLabel {&d};
    err->setStyleSheet (QStringLiteral ("color: #b00020"));
    form->addRow (err);
    auto * box = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &d};
    form->addRow (box);
    QObject::connect (box, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    QObject::connect (box, &QDialogButtonBox::accepted, &d, [&] {
        auto const q = nbm::subprof::normalized ({name->text (), call->text (), grid->text ()});
        auto const why = nbm::subprof::problem (q, all, ignore);
        if (why.isEmpty ()) {p = q; d.accept (); return;}
        err->setText (why == "name" ? QCoreApplication::translate ("MainWindow", "Enter a name.")
                      : why == "name-used" ? QCoreApplication::translate ("MainWindow", "That name is already used.")
                      : why == "call" ? QCoreApplication::translate ("MainWindow", "Enter a valid callsign.")
                      : QCoreApplication::translate ("MainWindow", "Enter a grid locator like JN35 or JN35ab."));
      });
    return d.exec () == QDialog::Accepted;
  }
}

void MainWindow::nbmProfSwitch (int index)
{
  auto list = loadList (m_settings);
  if (index < 0 || index >= list.size ()) return;
  if (index == loadActive (m_settings, list.size ())) {nbmProfRebuild (); return;}
  if (m_transmitting)
    {
      showStatusMessage (tr ("Stop transmitting before changing profile"));
      nbmProfRebuild ();
      return;
    }
  auto const& p = list[index];
  LOG_INFO ("PROFILO: cambio a " << p.name.toStdString () << " (" << p.call.toStdString () << " " << p.grid.toStdString ()
            << "), le decodifiche restano");
  m_config.set_my_station (p.call, p.grid);
  saveAll (m_settings, list, index);
  nbmProfApplyStation ();
  nbmProfRebuild ();
}

void MainWindow::nbmProfEdit (int index)
{
  auto list = loadList (m_settings);
  Profile p = index >= 0 && index < list.size () ? list[index] : Profile {};
  if (!askProfile (this, p, list, index)) return;
  int active = loadActive (m_settings, list.size ());
  if (index < 0) list << p; else list[index] = p;
  saveAll (m_settings, list, active);
  if (index >= 0 && index == active && (p.call != m_config.my_callsign () || p.grid != m_config.my_grid ()))
    {
      if (m_transmitting) showStatusMessage (tr ("Stop transmitting before changing profile"));
      else {m_config.set_my_station (p.call, p.grid); nbmProfApplyStation ();}
    }
  nbmProfRebuild ();
}

void MainWindow::nbmProfRemove (int index)
{
  auto list = loadList (m_settings);
  if (list.size () < 2 || index < 0 || index >= list.size ()) return;   // l'ultimo profilo non si elimina
  if (QMessageBox::question (this, tr ("Delete profile"), tr ("Delete profile %1?").arg (list[index].name))
      != QMessageBox::Yes) return;
  int const active = loadActive (m_settings, list.size ());
  if (m_transmitting && index == active)
    {
      showStatusMessage (tr ("Stop transmitting before changing profile"));
      return;
    }
  list.removeAt (index);
  int next = active;
  if (index == active)
    {
      next = nbm::subprof::activeAfterRemove (list.size () + 1, index);
      saveAll (m_settings, list, next);
      auto const& p = list[next];
      m_config.set_my_station (p.call, p.grid);   // il profilo che resta diventa quello in uso
      nbmProfApplyStation ();
      nbmProfRebuild ();
      return;
    }
  if (index < active) --next;
  saveAll (m_settings, list, next);
  nbmProfRebuild ();
}

// dalle Impostazioni: se cambiano nominativo o locatore, il profilo attivo li segue
void MainWindow::nbmProfFollowSettings ()
{
  auto list = loadList (m_settings);
  if (list.isEmpty ()) return;
  int const a = loadActive (m_settings, list.size ());
  if (list[a].call == m_config.my_callsign () && list[a].grid == m_config.my_grid ()) return;
  list[a].call = m_config.my_callsign ().trimmed ().toUpper ();
  list[a].grid = m_config.my_grid ().trimmed ();
  saveAll (m_settings, list, a);
  nbmProfRebuild ();
}

void MainWindow::nbmProfRefresh ()
{
  bool const small = nbmProfSmallView ();
  if (m_nbmProfRow) m_nbmProfRow->setVisible (!small);
  if (m_nbmProfSmallRow) m_nbmProfSmallRow->setVisible (small);
}

void MainWindow::nbmProfRebuild ()
{
  auto const list = loadList (m_settings);
  int const active = loadActive (m_settings, list.size ());
  if (m_nbmProfRow)
    {
      auto * l = qobject_cast<QHBoxLayout *> (m_nbmProfRow->layout ());
      while (l->count ())
        {
          auto * item = l->takeAt (0);
          if (auto * w = item->widget ()) w->deleteLater ();
          delete item;
        }
      auto * lab = new QLabel {tr ("Profiles"), m_nbmProfRow};
      lab->setObjectName (QStringLiteral ("nbmStripLabel"));
      l->addWidget (lab);
      for (int i = 0; i < list.size (); ++i)
        {
          auto * b = new QPushButton {QString {list[i].name}.replace ('&', "&&"), m_nbmProfRow};   // «&» non e' una scorciatoia
          b->setCheckable (true);
          b->setChecked (i == active);
          b->setFocusPolicy (Qt::NoFocus);
          b->setToolTip (QString {"%1 · %2"}.arg (list[i].call, list[i].grid));
          b->setContextMenuPolicy (Qt::CustomContextMenu);
          connect (b, &QPushButton::clicked, this, [this, i] {nbmProfSwitch (i);});
          connect (b, &QPushButton::customContextMenuRequested, this, [this, i, b, n = list.size ()] (QPoint const& pt) {
              QMenu m;
              auto * edit = m.addAction (tr ("Edit…"));
              auto * del = m.addAction (tr ("Delete…"));
              del->setEnabled (n > 1);
              auto * chosen = m.exec (b->mapToGlobal (pt));
              if (chosen == edit) nbmProfEdit (i);
              else if (chosen == del) nbmProfRemove (i);
            });
          l->addWidget (b);
        }
      auto * plus = new QPushButton {QStringLiteral ("+"), m_nbmProfRow};
      plus->setFocusPolicy (Qt::NoFocus);
      plus->setToolTip (tr ("New profile: name, callsign and grid locator"));
      connect (plus, &QPushButton::clicked, this, [this] {nbmProfEdit (-1);});
      l->addWidget (plus);
      l->addStretch (1);
    }
  if (m_nbmProfCombo)
    {
      QSignalBlocker b {m_nbmProfCombo.data ()};
      m_nbmProfCombo->clear ();
      for (auto const& p : list) m_nbmProfCombo->addItem (QString {"%1 · %2"}.arg (p.name, p.call));
      m_nbmProfCombo->setCurrentIndex (active);
      m_nbmProfCombo->insertSeparator (list.size ());
      m_nbmProfCombo->addItem (tr ("New profile…"), -1);
      m_nbmProfCombo->addItem (tr ("Edit this profile…"), -2);
      m_nbmProfCombo->addItem (tr ("Delete this profile…"), -3);
    }
  nbmProfRefresh ();
}

void MainWindow::nbmProfSetup ()
{
  if (m_nbmProfRow || m_nbmProfCombo) return;
  // primo avvio: un profilo solo, col nominativo e il locatore di adesso
  if (loadList (m_settings).isEmpty ())
    {
      auto const call = m_config.my_callsign ().trimmed ().toUpper ();
      saveAll (m_settings, {Profile {call.isEmpty () ? tr ("Profile 1") : call, call, m_config.my_grid ().trimmed ()}}, 0);
    }
  else nbmProfFollowSettings ();   // nominativo cambiato fuori dal programma: il profilo attivo lo segue

  if (auto * bars = qobject_cast<nbm::TopBars *> (m_nbmBars.data ()))
    {
      m_nbmProfRow = new QWidget {bars};
      m_nbmProfRow->setObjectName (QStringLiteral ("nbmProfileRow"));
      m_nbmProfRow->setAttribute (Qt::WA_StyledBackground);
      auto * l = new QHBoxLayout {m_nbmProfRow};
      l->setContentsMargins (20, 5, 20, 5);
      l->setSpacing (6);
      bars->addExtraRow (m_nbmProfRow);
    }
  // tendina nelle viste senza fasce in alto (compatta, JTDX, barre in colonna): riga sua sotto la fascia compatta;
  // la barra di stato li' e' nascosta
  m_nbmProfSmallRow = new QWidget {this};
  auto * sl = new QHBoxLayout {m_nbmProfSmallRow};
  sl->setContentsMargins (8, 2, 8, 2);
  sl->addWidget (new QLabel {tr ("Profiles"), m_nbmProfSmallRow});
  m_nbmProfCombo = new QComboBox {m_nbmProfSmallRow};
  sl->addWidget (m_nbmProfCombo);
  sl->addStretch (1);
  ui->verticalLayout_6->insertWidget (1, m_nbmProfSmallRow);
  m_nbmProfCombo->setToolTip (tr ("Profile (callsign and grid locator); the decodes stay"));
  m_nbmProfCombo->setFocusPolicy (Qt::NoFocus);
  connect (m_nbmProfCombo.data (), QOverload<int>::of (&QComboBox::activated), this, [this] (int i) {
      auto const what = m_nbmProfCombo->itemData (i).toInt ();
      auto const active = loadActive (m_settings, loadList (m_settings).size ());
      if (what == -1) nbmProfEdit (-1);
      else if (what == -2) nbmProfEdit (active);
      else if (what == -3) nbmProfRemove (active);
      else nbmProfSwitch (i);
      nbmProfRebuild ();
    });
  nbmProfRebuild ();
}
