// NBMODES-IC8TEM, sottoprofili per nominativo (12/12, IC8TEM: «crea dei sottoprofili che si caricano nella GUI per piu'
// nominativi diversi che non perdano le decodifiche fatte», «bozzetto A va bene», «tutte» le viste, «solo nominativo e
// impostazioni», «la configurazione profilo di wsjtx io vorrei fosse unica sempre»).
//   - La configurazione di WSJT-X resta una sola. I sottoprofili (nome, nominativo, locatore) stanno nello stesso .ini,
//     in NBM/SubProfiles.
//   - Cambiare profilo applica nominativo e locatore come quando si salvano le Impostazioni, senza riavviare e senza
//     ricreare la finestra principale: le decodifiche restano in finestra da sole.
//   - Vista normale (voce 478, IC8TEM 17/12: «la pillola profilo la metterei nel fascione blu»): pillola col nome del profilo nella
//     barra blu in alto, subito dopo il titolo (IC8TEM 17/12), col menu dei profili; «+» accanto aggiunge un profilo (piccolo dialogo: nome, nominativo,
//     locatore); Modifica ed Elimina stanno nel menu della pillola. Se la barra blu non ha posto (finestra stretta) e nelle viste
//     JTDX e compatta: pulsante nella barra di stato (voce 440).
//   - Niente cambio durante la TX.
#include "mainwindow.h"
#include "NbmMenuTips.hpp"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "widgets/NbmStrips.hpp"
#include "widgets/NbmSubProfiles.hpp"
#include "widgets/NbmCompactBarFit.hpp"
#include "widgets/logqso.h"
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
#include <QToolButton>
#include <QTimer>

namespace
{
  using nbm::subprof::Profile;

  using nbm::subprof::loadList;
  using nbm::subprof::loadActive;
  using nbm::subprof::saveAll;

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
    grid->setMaxLength (10);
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

QString MainWindow::nbmProfBusyReason () const
{
  // una frase per ogni causa: «ferma la trasmissione» non basta a chi ha un QSO lasciato a meta' o il Log QSO aperto.
  // La coda della Multi Answer a TX spenta non conta (Abilita TX spento: niente puo' partire)
  if (m_transmitting) return tr ("Stop transmitting before changing profile");
  if (m_auto || m_tune) return tr ("Turn off Enable Tx and Tune before changing profile");
  if (m_QSOProgress != CALLING && !m_hisCall.isEmpty ())
    return tr ("A QSO is in progress: finish it or clear the DX call before changing profile");
  if (m_logDlg && m_logDlg->isVisible ()) return tr ("Close the Log QSO window before changing profile");
  if (m_openLogQso || !m_pendingLogQsos.empty ()) return tr ("Log the finished QSO before changing profile");
  return {};
}

bool MainWindow::nbmProfRefuse ()
{
  auto const why = nbmProfBusyReason ();
  if (why.isEmpty ()) return false;
  QMessageBox::warning (this, tr ("Profiles"), why);   // la barra di stato e' nascosta in quasi tutte le viste
  return true;
}

void MainWindow::nbmProfSwitch (int index)
{
  auto list = loadList (m_settings);
  if (index < 0 || index >= list.size ()) return;
  if (index == loadActive (m_settings, list.size ())) {nbmProfRebuild (); return;}
  if (nbmProfRefuse ())
    {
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
  if (index >= 0 && index == loadActive (m_settings, list.size ()) && nbmProfRefuse ()) return;   // il profilo in uso non si tocca in aria
  if (!askProfile (this, p, list, index)) return;
  int active = loadActive (m_settings, list.size ());
  if (index >= 0 && index == active && !nbmProfBusyReason ().isEmpty ())   // il dialogo e' modale: lo stato puo' essere cambiato
    {
      QMessageBox::warning (this, tr ("Profiles"), nbmProfBusyReason () + QLatin1Char ('\n') + tr ("Your changes were not saved."));
      return;
    }
  if (index < 0) list << p; else list[index] = p;
  saveAll (m_settings, list, active);
  if (index >= 0 && index == active && (p.call != m_config.my_callsign () || p.grid != m_config.my_fixed_grid ()))
    {
      m_config.set_my_station (p.call, p.grid);
      nbmProfApplyStation ();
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
  if (index == active && nbmProfRefuse ()) return;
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
  if (list[a].call == m_config.my_callsign () && list[a].grid == m_config.my_fixed_grid ()) return;
  list[a].call = m_config.my_callsign ().trimmed ().toUpper ();
  list[a].grid = m_config.my_fixed_grid ().trimmed ();
  saveAll (m_settings, list, a);
  nbmProfSwapGuards ();   // nominativo cambiato dalle Impostazioni: le guardie seguono
  nbmProfRebuild ();
}

void MainWindow::nbmProfRefresh ()
{
  int const view = nbmProfView ();
  // voce 478: nelle viste con la barra blu (normale, JTDX, fasce in colonna) la pillola del profilo sta nella barra blu se ci
  // sta (finestra larga abbastanza); se no, e nelle viste senza la barra blu (compatta, MSHV), il pulsante nella barra di stato
  // (voce 440). Mai tutti e due. Con le righe Modo e Banda nascoste la barra blu ha anche le tendine Modo e Banda, ma solo
  // nella vista normale: le altre viste non hanno le righe
  auto * bars = qobject_cast<nbm::TopBars *> (m_nbmBars.data ());
  bool const rowsHidden = !nbmModeBandRowsOn ();
  if (bars) bars->setHeaderWants (view == 0 || view == 2, rowsHidden && nbmViewHasModeBandRows ());
  bool const inHeader = bars && bars->profileInHeader ();
  // se la fascia compatta l'ha fatta cedere per mancanza di spazio, resta nascosta (nbm::compactbar::Fitter)
  if (m_nbmProfCombo) m_nbmProfCombo->setVisible (view == 1 && !nbm::compactbar::Fitter::yielded (m_nbmProfCombo));   // voce 440: con poco spazio cede, resta il pulsante in basso
  // IC8TEM-Claude (17/12, voce 440, IC8TEM 15/12: «SULLA FINESTRA COMPATTA NON APPARE IL CAMBIO PROFILI», foto di IW1DQS):
  // il «▾» nella barra in alto tagliava i pulsanti (13/12) e la tendina della fascia compatta cede per prima con poco
  // spazio, cosi' nelle viste piccole il cambio non si vedeva piu'. Ora il pulsante col nome del profilo sta nella barra di
  // stato in basso (c'e' spazio, non cresce nulla) nella vista JTDX e nella fascia in basso della compatta; in MSHV e con le
  // fasce in colonna la barra di stato e' nascosta: restano la tendina (se c'e' spazio) e ☰ › Profili
  if (m_nbmProfBtn) m_nbmProfBtn->setVisible (!inHeader);
  // voce 478 (IC8TEM 17/12: «Pulsante in basso», con «oppure trova un posto equivalente in basso»): nella vista normale (e con le
  // fasce in colonna), se la pillola non entra nella barra blu, il pulsante del profilo sta nella striscia in basso (la legenda:
  // «Legenda: ... Segnala problema ... NTP»), dove la vista normale ha gia' il suo piede. La barra di stato li' e' nascosta e
  // mostrarla avrebbe fatto comparire tutte le sue etichette. Stesso menu del pulsante della barra di stato. Mai tutti e due
  bool const bottom = m_nbmProfBtn && bars && bars->headerFitted () && !inHeader && view != 1 && !nbmJtdxViewOn ();
  for (auto * legend : findChildren<QWidget *> (QStringLiteral ("nbmLegend")))   // la legenda normale e quella WSPR
    {
      auto * lb = legend->findChild<QToolButton *> (QStringLiteral ("nbmProfLegendBtn"));
      if (!lb && bottom)
        if (auto * l = qobject_cast<QBoxLayout *> (legend->layout ()))
          {
            int at = l->count ();   // dopo lo spazio elastico: vicino a «Segnala problema» e alla versione
            for (int i = 0; i < l->count (); ++i)
              if (l->itemAt (i)->spacerItem ()) {at = i + 1; break;}
            lb = new QToolButton {legend};
            lb->setObjectName (QStringLiteral ("nbmProfLegendBtn"));
            lb->setPopupMode (QToolButton::InstantPopup);
            lb->setMenu (m_nbmProfBtn->menu ());   // il menu e' del pulsante principale, si ricostruisce sul posto
            lb->setFocusPolicy (Qt::NoFocus);
            lb->setStyleSheet (QStringLiteral ("QToolButton#nbmProfLegendBtn {color: #e8edf5; background: transparent; border: 1px solid #5a6b85;"
                                               " border-radius: 4px; padding: 1px 8px; font-weight: bold;}"
                                               "QToolButton#nbmProfLegendBtn:hover {background: #2c3a52;}"
                                               "QToolButton#nbmProfLegendBtn::menu-indicator {image: none;}"));
            l->insertWidget (at, lb);
          }
      if (lb)
        {
          lb->setText (m_nbmProfBtn->text ());
          lb->setToolTip (m_nbmProfBtn->toolTip ());
          lb->setVisible (bottom);
        }
    }
  // la fascia in basso della vista compatta (e MSHV) non e' la barra di stato: li' un secondo pulsante, stesso menu
  if (m_nbmProfBtn)
    if (auto * foot = findChild<QWidget *> (QStringLiteral ("nbmCompactFoot")))
      {
        auto * fb = foot->findChild<QToolButton *> (QStringLiteral ("nbmProfFootBtn"));
        if (!fb)
          if (auto * l = qobject_cast<QBoxLayout *> (foot->layout ()))
            {
              fb = new QToolButton {foot};
              fb->setObjectName (QStringLiteral ("nbmProfFootBtn"));
              fb->setPopupMode (QToolButton::InstantPopup);
              fb->setMenu (m_nbmProfBtn->menu ());   // il menu e' del pulsante principale, si ricostruisce sul posto
              fb->setAutoRaise (true);
              fb->setFocusPolicy (Qt::NoFocus);
              fb->setStyleSheet (m_nbmProfBtn->styleSheet ());
              l->insertWidget (qMax (0, l->count () - 1), fb);
            }
        if (fb)
          {
            fb->setText (m_nbmProfBtn->text ());
            fb->setToolTip (m_nbmProfBtn->toolTip ());
          }
      }
}

void MainWindow::nbmProfRebuild ()
{
  auto const list = loadList (m_settings);
  int const active = loadActive (m_settings, list.size ());
  if (auto const combo = m_nbmProfCombo)
    {
      QSignalBlocker b {combo.data ()};
      combo->clear ();
      // nella fascia compatta (piccola) solo il nome
      for (auto const& p : list) combo->addItem (p.name);
      combo->setCurrentIndex (active);
      combo->insertSeparator (list.size ());
      combo->addItem (tr ("New profile…"), -1);
      combo->addItem (tr ("Edit this profile…"), -2);
      if (list.size () > 1) combo->addItem (tr ("Delete this profile…"), -3);   // l'ultimo non si elimina
    }
  if (m_nbmProfBtn)   // viste senza la riga dei profili: pulsante col nome e «▾» nella barra di stato, col menu dei profili
    {
      if (active >= 0 && active < list.size ())
        {
          auto shown = list[active].name;
          if (shown.size () > 14) shown = shown.left (13) + QStringLiteral ("…");   // un nome lungo non allarga la barra
          m_nbmProfBtn->setText (shown.replace ('&', "&&") + QStringLiteral (" ▾"));
        }
      auto * menu = m_nbmProfBtn->menu ();
      menu->clear ();
      for (int i = 0; i < list.size (); ++i)
        {
          auto * a = menu->addAction (QString {list[i].call.isEmpty () ? list[i].name : QString {"%1 · %2"}.arg (list[i].name, list[i].call)}
                                      .replace ('&', "&&"));
          a->setObjectName (QStringLiteral ("nbmActProfSwitch"));   // voce 412
          a->setCheckable (true);
          a->setChecked (i == active);
          connect (a, &QAction::triggered, this, [this, i] {nbmProfSwitch (i);});
        }
      menu->addSeparator ();
      auto * create = menu->addAction (tr ("New profile…"));
      create->setObjectName (QStringLiteral ("nbmActProfNew"));   // voce 412
      connect (create, &QAction::triggered, this, [this] {nbmProfEdit (-1);});
      auto * edit = menu->addAction (tr ("Edit this profile…"));
      edit->setObjectName (QStringLiteral ("nbmActProfEdit"));
      connect (edit, &QAction::triggered, this, [this, active] {nbmProfEdit (active);});
      if (list.size () > 1)
        connect (nbm::named (menu->addAction (tr ("Delete this profile…")), "nbmActProfDelete"), &QAction::triggered, this, [this, active] {nbmProfRemove (active);});
      if (active >= 0 && active < list.size ())
        m_nbmProfBtn->setToolTip (tr ("Profile: %1").arg (list[active].call.isEmpty () ? list[active].name
                                                          : QString {"%1 · %2"}.arg (list[active].name, list[active].call)));
    }
  // voce 478: la pillola nella barra blu ha lo stesso testo, lo stesso fumetto e lo stesso menu del pulsante della barra di stato
  if (m_nbmProfBtn)
    if (auto * bars = qobject_cast<nbm::TopBars *> (m_nbmBars.data ()))
      if (auto * hb = bars->profileSlot ()->findChild<QPushButton *> (QStringLiteral ("nbmProfHeaderBtn")))
        {
          hb->setText (m_nbmProfBtn->text ());
          hb->setToolTip (m_nbmProfBtn->toolTip ());
          bars->refitHeader ();   // un nome piu' lungo o piu' corto cambia la misura
        }
  nbmProfRefresh ();
}

void MainWindow::nbmProfSetup ()
{
  if (m_nbmProfCombo) return;
  m_nbmProfGuardCall = m_config.my_callsign ().trimmed ().toUpper ();
  // primo avvio: un profilo solo, col nominativo e il locatore di adesso
  if (loadList (m_settings).isEmpty ())
    {
      auto const call = m_config.my_callsign ().trimmed ().toUpper ();
      saveAll (m_settings, {Profile {call.isEmpty () ? tr ("Profile 1") : call, call, m_config.my_fixed_grid ().trimmed ()}}, 0);
    }
  else nbmProfFollowSettings ();   // nominativo cambiato fuori dal programma: il profilo attivo lo segue

  // tendina nelle viste senza la barra blu: dentro barre che ci sono gia' (nbmProfPlaceCombos), senza etichetta
  auto makeCombo = [this] () {
      auto * c = new QComboBox {this};
      c->setToolTip (tr ("Profile (callsign and grid locator); the decodes stay"));
      c->setFocusPolicy (Qt::NoFocus);
      c->setSizeAdjustPolicy (QComboBox::AdjustToContents);
      c->setMaximumWidth (190);
      connect (c, QOverload<int>::of (&QComboBox::activated), this, [this, c] (int i) {
          auto const what = c->itemData (i).toInt ();
          auto const active = loadActive (m_settings, loadList (m_settings).size ());
          if (what == -1) nbmProfEdit (-1);
          else if (what == -2) nbmProfEdit (active);
          else if (what == -3) nbmProfRemove (active);
          else nbmProfSwitch (i);
          nbmProfRebuild ();
        });
      return c;
    };
  m_nbmProfCombo = makeCombo ();
  m_nbmProfCombo->setMaximumWidth (120);   // fascia compatta: poco spazio (voci 104 e 172)
  m_nbmProfBtn = new QToolButton {this};
  m_nbmProfBtn->setText (QStringLiteral ("▾"));
  m_nbmProfBtn->setObjectName (QStringLiteral ("nbmProfStatusBtn"));
  m_nbmProfBtn->setAutoRaise (true);
  m_nbmProfBtn->setStyleSheet (QStringLiteral ("QToolButton {padding: 0 8px; font-weight: bold;} QToolButton::menu-indicator {image: none;}"));
  statusBar ()->insertPermanentWidget (0, m_nbmProfBtn);
  m_nbmProfBtn->setPopupMode (QToolButton::InstantPopup);
  m_nbmProfBtn->setMenu (new QMenu {m_nbmProfBtn});
  m_nbmProfBtn->setFocusPolicy (Qt::NoFocus);
  m_nbmProfBtn->setSizePolicy (QSizePolicy::Fixed, QSizePolicy::Fixed);
  // voce 478 (IC8TEM 17/12: «la pillola profilo la metterei nel fascione blu»): pillola col nome del profilo e «+» nella barra
  // blu in alto, subito dopo il titolo. Stesso menu del pulsante della barra di stato: se la barra blu non ha posto, resta quello
  if (auto * bars = qobject_cast<nbm::TopBars *> (m_nbmBars.data ()))
    {
      bars->attachMenuBar (menuBar ());
      auto * slot = bars->profileSlot ();
      auto * hl = qobject_cast<QHBoxLayout *> (slot->layout ());
      auto * pill = new QPushButton {QStringLiteral ("▾"), slot};
      pill->setObjectName (QStringLiteral ("nbmProfHeaderBtn"));
      pill->setFocusPolicy (Qt::NoFocus);
      pill->setSizePolicy (QSizePolicy::Fixed, QSizePolicy::Fixed);
      pill->setMenu (m_nbmProfBtn->menu ());   // il menu e' del pulsante della barra di stato, si ricostruisce sul posto
      hl->addWidget (pill);
      auto * plus = new QPushButton {QStringLiteral ("+"), slot};
      plus->setObjectName (QStringLiteral ("nbmProfHeaderPlus"));
      plus->setFocusPolicy (Qt::NoFocus);
      plus->setSizePolicy (QSizePolicy::Fixed, QSizePolicy::Fixed);
      plus->setToolTip (tr ("New profile: name, callsign and grid locator"));
      connect (plus, &QPushButton::clicked, this, [this] {nbmProfEdit (-1);});
      hl->addWidget (plus);
      connect (bars, &nbm::TopBars::profileHeaderChanged, this, [this] {QTimer::singleShot (0, this, &MainWindow::nbmProfRefresh);});
    }
  nbmProfPlaceCombos ();
  nbmProfRebuild ();
}
