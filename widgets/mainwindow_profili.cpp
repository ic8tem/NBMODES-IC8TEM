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
//
// IC8TEM-Claude (22/12, voce 650, chiesta da Luca IZ5MMT, Maurizio IU1MJS e Carmelo IT9RWB (voce 437); IC8TEM: «dobbiamo invece
// tornare anche al cambio di impostazioni delle radio, come era originariamente wsjt-x. se vuoi, puoi fare due tipi di profili»):
//   - Nello stesso menu, sotto «Nominativo e locatore», il gruppo «Radio, audio e impostazioni»: i profili completi, che sono le
//     Configurazioni di WSJT-X (MultiSettings, regole in NbmFullProfiles.hpp). Un clic sul nome cambia; una finestra sola per
//     nuovo, rinomina ed elimina.
//   - Il cambio e' quello di WSJT-X: la finestra si chiude (radio, audio, decoder e server con lei) e si riapre nello stesso
//     programma con le impostazioni dell'altro profilo. Qui si aggiunge quello che non deve andare perso: le decodifiche a video e,
//     con la stessa radio e lo stesso modo, la frequenza. I QSO in sospeso li registra la chiusura (voci 585, 621 e 622).
//   - Mai in TX, col Tune, con l'accordatore, un QSO, la Multi Answer o la Caccia in corso: si dice perche' e non si fa niente.
//   - L'elenco dei leggeri e' uno solo per tutti i completi (NbmSubProfiles.hpp).
//
// IC8TEM-Claude (30/12, voce 845, DK5EW: «when I switch from Profile 2 to Profile 1, it says "IC-9700", but the CAT settings are still set
// to the FTDX10»): aveva due profili leggeri coi nomi delle radio. La radio resta fuori dai leggeri (IC8TEM: «mero cambio di call e
// locatore»), ma ora:
//   - «Trasforma in profilo per una radio…» fa del leggero in uso un profilo completo con lo stesso nome;
//   - chi ha piu' leggeri e cambia radio o audio nelle Impostazioni legge, una volta sola, che valgono per tutti (nbmProfRadioAsk);
//   - negli elenchi i completi portano il nome della loro radio e, se sono piu' d'uno, vengono per primi.
#include "mainwindow.h"
#include "NbmMenuTips.hpp"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "widgets/NbmStrips.hpp"
#include "widgets/NbmSubProfiles.hpp"
#include "widgets/NbmFullProfiles.hpp"
#include "widgets/NbmMap65Window.hpp"
#include "widgets/NbmResources.hpp"
#include "MultiSettings.hpp"
#include "logbook/WorkedBefore.hpp"
#include "logbook/NbmClubLogDxcc.hpp"
#include "widgets/NbmLogUpload.hpp"
#include "widgets/NbmLotwAuto.hpp"   // voce 797: qui si distrugge
#include "widgets/NbmWavelogQueue.hpp"
#include "widgets/NbmEqslSecret.hpp"
#include "widgets/NbmCompactBarFit.hpp"
#include "widgets/logqso.h"
#include <QCoreApplication>
#include <QAbstractItemView>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QDialog>
#include <QDialogButtonBox>
#include <QElapsedTimer>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QSettings>
#include <QStandardItemModel>
#include <QStandardPaths>
#include <QTextDocument>
#include <QToolButton>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

extern qint32 g_iptt;   // widgets/mainwindow.cpp: PTT acceso
// widgets/mainwindow.cpp: stati del programma, non della finestra (vedi nbmFullTake)
extern bool pounce;
extern bool keepTx5;
extern bool no_logging;
extern bool m_txing;
extern bool first_Fox_alert;
extern bool second_Fox_alert;
extern bool no_Fox_alert;

namespace
{
  using nbm::subprof::Profile;

  using nbm::subprof::loadList;
  using nbm::subprof::loadActive;
  using nbm::subprof::saveAll;

  // dialogo piccolo: nome, nominativo, locatore. false = annullato
  // IC8TEM-Claude (29/12, voce 825, DK5EW: «errori nella creazione profili per ic9700 e ftdx10»): da «+» e da «Nuovo profilo…» si
  // crea solo un nominativo col suo locatore. Chi ci scriveva il nome di una radio trovava le caselle vuote e gli errori «Scrivi un
  // nominativo valido», e alla fine un profilo che non cambiava niente. Ora lo si dice, e un pulsante porta al profilo con la sua
  // radio: *radio diventa vero, col nome gia' scritto in p.name. radio nullo = modifica, o niente profili completi
  bool askProfile (QWidget * parent, Profile& p, QList<Profile> const& all, int ignore, bool * radio = nullptr)
  {
    QDialog d {parent};
    d.setObjectName (QStringLiteral ("nbmLightProfDialog"));
    d.setWindowTitle (ignore < 0 ? QCoreApplication::translate ("MainWindow", "New profile") : QCoreApplication::translate ("MainWindow", "Edit profile"));
    auto * form = new QFormLayout {&d};
    auto * name = new QLineEdit {p.name, &d};
    auto * call = new QLineEdit {p.call, &d};
    auto * grid = new QLineEdit {p.grid, &d};
    call->setMaxLength (12);
    grid->setMaxLength (10);
    name->setObjectName (QStringLiteral ("nbmLightProfName"));
    name->setMinimumWidth (260);
    call->setObjectName (QStringLiteral ("nbmLightProfCall"));
    form->addRow (QCoreApplication::translate ("MainWindow", "Name"), name);
    form->addRow (QCoreApplication::translate ("MainWindow", "Callsign"), call);
    form->addRow (QCoreApplication::translate ("MainWindow", "Grid locator"), grid);
    auto const radioButton = QCoreApplication::translate ("MainWindow", "Profile for another radio…");
    if (radio)
      {
        auto * note = new QLabel {QCoreApplication::translate ("MainWindow", "This profile changes only the callsign and the grid locator: the radio and the audio stay the same."), &d};
        note->setWordWrap (true);
        form->addRow (note);
      }
    auto * err = new QLabel {&d};
    err->setWordWrap (true);
    err->setStyleSheet (QStringLiteral ("color: #b00020"));
    form->addRow (err);
    auto * box = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &d};
    form->addRow (box);
    if (radio)
      {
        auto * full = box->addButton (radioButton, QDialogButtonBox::ActionRole);
        full->setObjectName (QStringLiteral ("nbmLightProfRadio"));
        full->setAutoDefault (false);
        QObject::connect (full, &QPushButton::clicked, &d, [&] {
            p.name = name->text ().trimmed ();
            *radio = true;
            d.reject ();
          });
      }
    QObject::connect (box, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    QObject::connect (box, &QDialogButtonBox::accepted, &d, [&] {
        auto const q = nbm::subprof::normalized ({name->text (), call->text (), grid->text ()});
        auto const why = nbm::subprof::problem (q, all, ignore);
        int const same = radio && why.isEmpty () ? nbm::subprof::find (all, q.call, q.grid) : -1;
        if (same >= 0)
          {
            err->setText (QCoreApplication::translate ("MainWindow", "The profile %1 already has this callsign and this grid locator. For another radio press «%2».")
                          .arg (all[same].name, radioButton));
            d.adjustSize ();   // due righe
            return;
          }
        if (why.isEmpty ()) {p = q; d.accept (); return;}
        err->setText (why == "name" ? QCoreApplication::translate ("MainWindow", "Enter a name.")
                      : why == "name-used" ? QCoreApplication::translate ("MainWindow", "That name is already used.")
                      : why == "call" ? QCoreApplication::translate ("MainWindow", "Enter a valid callsign.")
                      : QCoreApplication::translate ("MainWindow", "Enter a grid locator like JN35 or JN35ab."));
      });
    return d.exec () == QDialog::Accepted;
  }

  // ---- voce 650 ----
  constexpr int kKeptRows = 1000;   // righe rimesse in ogni pannello dopo un cambio (il pannello ne tiene 5000, 2000 con 4 GB)
  using nbm::fullprof::kLastFull;
  QString const kFullItem {QStringLiteral ("full:")};   // voci dei completi nella tendina della vista compatta
  QString const kLightItem {QStringLiteral ("light:")};   // e dei leggeri (voce 845: non sono piu' sempre in cima)
  // l'avviso «la radio vale per tutti i profili leggeri» e' gia' uscito (voce 845)
  constexpr char const * kRadioTold = "NbmMultiSettingsShared/LightRadioTold";

  // «IC-9700 · Icom IC-9700»: il nome di un profilo completo e la sua radio (voce 845)
  QString fullText (MultiSettings const& settings, QString const& name)
  {
    auto const rig = settings.configuration_value (name, QStringLiteral ("Configuration/Rig")).toString ();
    auto const text = nbm::fullprof::shown (name);
    return rig.isEmpty () || rig == QLatin1String ("None") ? text : QStringLiteral ("%1 · %2").arg (text, rig);
  }

  // tasto destro su un pulsante dei profili: lo stesso menu del sinistro (voce 845)
  void menuOnRightClick (QWidget * widget, QMenu * menu)
  {
    widget->setContextMenuPolicy (Qt::CustomContextMenu);
    QObject::connect (widget, &QWidget::customContextMenuRequested, menu, [widget, menu] (QPoint const& at) {menu->popup (widget->mapToGlobal (at));});
  }

  // QSO ancora da mandare fuori (NbmFullProfiles.hpp, holdQueue): file nella cartella dei dati e chiave dove aspettano
  constexpr char const * kWavelogFile = "wavelog-in-coda.adi";
  constexpr char const * kWavelogHeld = "NBM/Held/Wavelog";
  constexpr char const * kUploadsFile = "uploads-in-coda.adi";
  constexpr char const * kUploadsHeld = "NBM/Held/Uploads";
  QString dataFile (char const * name)
  {
    return QDir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)}.absoluteFilePath (QLatin1String {name});
  }

  // se nell'altro profilo l'indirizzo, la chiave o il nominativo sono altri, i QSO ancora in coda finirebbero nel log sbagliato:
  // aspettano nelle impostazioni del loro. Con gli stessi continuano a partire. mine = profilo di cui sono i QSO, other = quello che
  // si apre (gruppi nel .ini, con «/» in fondo; «» = quello in cima)
  void holdQueues (QSettings& s, QString const& mine, QString const& other)
  {
    using namespace nbm::fullprof;
    if (differ (s, mine, other, {"Configuration/CloudLog", "Configuration/CloudLogApiUrl", "Configuration/CloudLogStationID"
                                 , "Configuration/CloudLogKeyAccount"}))
      holdQueue (s, mine + QLatin1String {kWavelogHeld}, dataFile (kWavelogFile));
    if (differ (s, mine, other, {"Configuration/MyCall", "NBM/Upload/Qrz", "NBM/Upload/ClubLog"
                                 , "Configuration/EQSLSend", "Configuration/EQSLUser", "Configuration/EQSLNick"}))
      holdQueue (s, mine + QLatin1String {kUploadsHeld}, dataFile (kUploadsFile));
  }

  // dalla finestra che si chiude a quella che si apre, nello stesso programma. Mai distrutto: un QTextDocument non deve
  // sopravvivere a QApplication
  struct Handover
  {
    bool valid {false};
    QVariantMap rig;
    QString mode;
    QVariant dial;
    bool dialKept {false};
    QTextDocument * band {nullptr};
    QTextDocument * rx {nullptr};
    QElapsedTimer since;
  };
  Handover& handover ()
  {
    static auto * h = new Handover;
    return *h;
  }

  // «Cambio profilo in corso»: finestra a parte, senza genitore, che resta mentre la principale si chiude e si riapre: su un PC
  // vecchio sono parecchi secondi e senza avviso sembrava un blocco. Il thread della finestra in quei secondi lavora: ogni passo si
  // disegna subito con repaint ()
  class SwitchNotice final
    : public QFrame
  {
  public:
    static SwitchNotice *& current () {static SwitchNotice * n {nullptr}; return n;}

    static void show (QWidget * over, QString const& title, QString const& text)
    {
      if (!current ()) current () = new SwitchNotice;
      auto * n = current ();
      n->title_->setText (title);
      n->bar_->setValue (0);
      n->step_->setText (text);
      n->adjustSize ();
      if (over) n->move (over->frameGeometry ().center () - n->rect ().center ());
      n->QFrame::show ();
      n->raise ();
    }

    static void step (QString const& text)
    {
      auto * n = current ();
      if (!n) return;
      n->step_->setText (text);
      n->bar_->setValue (n->bar_->value () + 1);
      n->raise ();
      n->repaint ();
    }

    static void done ()
    {
      if (auto * n = current ()) {n->hide (); n->deleteLater ();}
      current () = nullptr;
    }

  private:
    SwitchNotice ()
      : QFrame {nullptr, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint}
      , title_ {new QLabel {this}}
      , step_ {new QLabel {this}}
      , bar_ {new QProgressBar {this}}
    {
      setObjectName (QStringLiteral ("nbmProfileSwitchNotice"));
      setAttribute (Qt::WA_ShowWithoutActivating);
      setAttribute (Qt::WA_QuitOnClose, false);   // non deve tenere aperto il ciclo degli eventi della finestra che si chiude
      title_->setTextFormat (Qt::PlainText);
      step_->setTextFormat (Qt::PlainText);
      bar_->setRange (0, 4);
      bar_->setTextVisible (false);
      auto * l = new QVBoxLayout {this};
      l->setContentsMargins (22, 16, 22, 16);
      l->setSpacing (8);
      l->addWidget (title_);
      l->addWidget (step_);
      l->addWidget (bar_);
      setMinimumWidth (380);
      setStyleSheet (QStringLiteral ("QFrame#nbmProfileSwitchNotice {background: #1d2a3f; border: 2px solid #6fa8ff;}"
                                     "QLabel {color: #ffffff; background: transparent; border: none;}"
                                     "QProgressBar {background: #2c3a52; border: none; max-height: 6px;}"
                                     "QProgressBar::chunk {background: #6fa8ff;}"));
      auto f = title_->font ();
      f.setBold (true);
      f.setPointSizeF (f.pointSizeF () * 1.2);
      title_->setFont (f);
    }
    QLabel * title_;
    QLabel * step_;
    QProgressBar * bar_;
  };

  // nome di un profilo completo, nuovo o da rinominare. now = «passa subito» (solo per il nuovo). «» = annullato
  QString askFullName (QWidget * parent, MultiSettings const& settings, QString const& renaming, bool * now, QString const& proposed = {})
  {
    QDialog d {parent};
    d.setObjectName (QStringLiteral ("nbmFullProfName"));
    d.setWindowTitle (renaming.isEmpty () ? QCoreApplication::translate ("MainWindow", "New profile")
                      : QCoreApplication::translate ("MainWindow", "Rename profile"));
    auto * form = new QFormLayout {&d};
    auto * name = new QLineEdit {&d};
    name->setObjectName (QStringLiteral ("nbmFullProfNameEdit"));
    name->setMaxLength (nbm::fullprof::kMaxName);
    name->setText (renaming.isEmpty () ? proposed : nbm::fullprof::shown (renaming));
    name->setMinimumWidth (260);
    form->addRow (QCoreApplication::translate ("MainWindow", "Profile name"), name);
    QCheckBox * go {nullptr};
    if (now)
      {
        auto * note = new QLabel {QCoreApplication::translate ("MainWindow", "The new profile is a copy of the one in use."), &d};
        form->addRow (note);
        go = new QCheckBox {QCoreApplication::translate ("MainWindow", "Switch to it now, then choose its radio and audio in Settings"), &d};
        go->setObjectName (QStringLiteral ("nbmFullProfNow"));
        go->setChecked (true);
        form->addRow (go);
      }
    auto * err = new QLabel {&d};
    err->setStyleSheet (QStringLiteral ("color: #b00020"));
    form->addRow (err);
    auto * box = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &d};
    form->addRow (box);
    QObject::connect (box, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    QObject::connect (box, &QDialogButtonBox::accepted, &d, [&] {
        auto const why = settings.name_problem (name->text (), renaming);
        if (why.isEmpty ()) {d.accept (); return;}
        err->setText (why == "name" ? QCoreApplication::translate ("MainWindow", "Enter a name.")
                      : why == "used" ? QCoreApplication::translate ("MainWindow", "That name is already used.")
                      : QCoreApplication::translate ("MainWindow", "The name cannot contain / or \\."));
      });
    if (d.exec () != QDialog::Accepted) return {};
    if (now) *now = go->isChecked ();
    return nbm::fullprof::toStore (name->text ());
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
  Profile p = index >= 0 && index < list.size () ? list[index]
    : Profile {{}, m_config.my_callsign ().trimmed ().toUpper (), m_config.my_fixed_grid ().trimmed ()};   // voce 825: di solito cambia una cosa sola
  if (index >= 0 && index == loadActive (m_settings, list.size ()) && nbmProfRefuse ()) return;   // il profilo in uso non si tocca in aria
  bool radio {false};
  if (!askProfile (this, p, list, index, index < 0 && m_multi_settings ? &radio : nullptr))
    {
      if (radio) nbmFullDialog (true, p.name);
      return;
    }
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

// ---- voce 650: profili completi ----
nbm::fullprof::Busy MainWindow::nbmFullBusy (bool byProgram) const
{
  nbm::fullprof::Station s;
  s.transmitting = m_transmitting || g_iptt == 1 || ptt0Timer.isActive () || m_tx_when_ready || jttyDrainInProgress ();
  s.enableTx = m_auto;
  s.tune = m_tune || tuneButtonTimer.isActive () || m_nbmAlcCal.active;
  s.tuner = m_pendingRigTune || rigTuneTimer.isActive () || tuneATU_Timer.isActive ();
  // chi aspetta in coda a TX spenta non e' un QSO; uno slot occupato o un bersaglio chiamato si'
  s.multiAnswer = m_nbmMaOn && (!m_nbmMaSlots.isEmpty () || !m_nbmMaTarget.isEmpty ());
  s.hunt = m_nbmHuntOn;
  s.callArm = m_nbmCallArm.armed ();
  s.fox = !m_foxQSOinProgress.isEmpty ();   // il Fox non usa m_QSOProgress; anche con Abilita TX spento per una pausa
  s.qso = m_QSOProgress != CALLING && !m_hisCall.isEmpty ();
  s.logWindow = m_logDlg && m_logDlg->isVisible ();
  s.logQueue = m_openLogQso || !m_pendingLogQsos.empty ();
  s.importing = m_nbmImportWatch;
  // un altro programma puo' chiederlo con una finestra aperta (Impostazioni...): chiudere sotto di lei la finestra principale
  // farebbe cadere il programma
  s.window = byProgram && (QApplication::activeModalWidget () || QApplication::activePopupWidget ());
  return nbm::fullprof::busy (s);
}

namespace
{
  QString busyText (nbm::fullprof::Busy why)
  {
    using nbm::fullprof::Busy;
    switch (why)
      {
      case Busy::Tx: return MainWindow::tr ("Stop transmitting before changing profile");
      case Busy::EnableTx: return MainWindow::tr ("Turn off Enable Tx and Tune before changing profile");
      case Busy::Tuner: return MainWindow::tr ("The antenna tuner is working: wait until it finishes before changing profile");
      case Busy::MultiAnswer: return MainWindow::tr ("Multi Answer is working some stations: wait until it finishes, or turn it off, before changing profile");
      case Busy::Hunt: return MainWindow::tr ("Turn off Hunt W&P+ before changing profile");
      case Busy::CallArm: return MainWindow::tr ("Turn off the call lock before changing profile");
      case Busy::Fox: return MainWindow::tr ("The Fox still has QSOs in progress: finish them, or press Reset, before changing profile");
      case Busy::Qso: return MainWindow::tr ("A QSO is in progress: finish it or clear the DX call before changing profile");
      case Busy::LogWindow: return MainWindow::tr ("Close the Log QSO window before changing profile");
      case Busy::LogQueue: return MainWindow::tr ("Log the finished QSO before changing profile");
      case Busy::Importing: return MainWindow::tr ("QSOs are being imported: wait until it finishes before changing profile");
      case Busy::Window: return MainWindow::tr ("Close the open window before changing profile");
      case Busy::No: break;
      }
    return {};
  }
}

void MainWindow::nbmFullSwitch (QString const& name, bool byProgram, QVariantMap const& radioBack)
{
  using nbm::fullprof::Busy;
  using nbm::fullprof::shown;
  if (!m_multi_settings || m_closing || m_nbmSwitchByProgram || m_multi_settings->restarting ()) return;   // uno alla volta
  auto const to = nbm::fullprof::findName (name, m_multi_settings->configurations ());
  auto const from = m_multi_settings->configuration_name ();
  if (to.isEmpty ())
    {
      LOG_WARN ("PROFILO COMPLETO: " << name.toStdString () << " non c'e'" << (byProgram ? " (chiesto via UDP)" : ""));
      return;
    }
  if (to == from) return;
  auto refuse = [this, to, byProgram] (Busy why) {
      LOG_INFO ("PROFILO COMPLETO: cambio a " << shown (to).toStdString () << " rifiutato: " << nbm::fullprof::busyLog (why)
                << (byProgram ? " (chiesto via UDP)" : ""));
      // nessuna finestra da chiudere se l'operatore non c'e', ne' una sopra a un'altra gia' aperta
      if (byProgram || QApplication::activeModalWidget ()) showStatusRefusal (busyText (why));
      else QMessageBox::warning (this, tr ("Profiles"), busyText (why));
      nbmProfRebuild ();   // la tendina torna su quello in uso
    };
  if (auto const why = nbmFullBusy (byProgram); Busy::No != why) {refuse (why); return;}
  LOG_INFO ("PROFILO COMPLETO: da " << shown (from).toStdString () << " a " << shown (to).toStdString ()
            << (byProgram ? " (chiesto via UDP)" : ""));
  // voce 845: la tiene nbmFullTake, solo se il cambio avviene. Se all'ultimo momento e' stato rifiutato vale ancora per chi riprova con
  // lo stesso profilo, finche' la radio in uso e' la sua
  if (!radioBack.isEmpty ()) m_nbmRadioBack = radioBack;
  else if (!m_nbmRadioBack.isEmpty ())
    {
      QVariantMap its;
      for (auto const& k : nbm::fullprof::radioKeys ()) its.insert (k, m_multi_settings->configuration_value (to, QStringLiteral ("Configuration/") + k));
      if (to != m_nbmRadioBackTo || nbm::fullprof::radioChanged (its, nbm::fullprof::radioOf (*m_settings))) m_nbmRadioBack.clear ();
    }
  m_nbmRadioBackTo = to;
  m_nbmSwitchByProgram = true;   // la domanda di uscita non serve: l'operatore ha appena scelto il profilo
  handover ().since.start ();
  SwitchNotice::show (this, tr ("Changing profile: %1").arg (shown (to)), tr ("Closing the radio and the audio…"));
  // fuori dal menu da cui si e' scelto, e con l'avviso gia' disegnato; intanto puo' essere partita una TX: si guarda di nuovo
  QTimer::singleShot (80, this, [this, to, byProgram, refuse] {
      // chi ha chiuso NBMODES in questo istante ha davanti la domanda di uscita: vince lei
      auto const why = m_closing ? Busy::No : QApplication::activeModalWidget () ? Busy::Window : nbmFullBusy (byProgram);
      if (Busy::No == why && !m_closing) m_multi_settings->select_configuration (to);
      if (m_multi_settings->restarting ()) return;
      m_nbmSwitchByProgram = false;
      SwitchNotice::done ();
      if (Busy::No != why) refuse (why);
    });
}

// IC8TEM-Claude (30/12, voce 845, DK5EW): il profilo leggero in uso diventa un profilo completo con lo stesso nome, copia di com'e' adesso
// il programma. Registro, code di invio e password non si muovono: il log e' uno solo, le code le tiene il cambio di profilo e le
// password stanno nel portachiavi, con lo stesso posto scritto nella copia.
// radioBefore = la radio di prima delle Impostazioni (solo da nbmProfRadioAsk): torna al profilo che si lascia, e si cambia subito
// Falso = non si e' fatto niente
bool MainWindow::nbmProfToRadio (QVariantMap const& radioBefore)
{
  using namespace nbm::fullprof;
  if (!m_multi_settings) return false;
  auto list = loadList (m_settings);
  int const active = loadActive (m_settings, list.size ());
  if (active >= list.size ()) return false;
  auto const light = list[active].name;
  bool const fromSettings = !radioBefore.isEmpty ();
  bool now {true};
  auto const name = askFullName (this, *m_multi_settings, {}, fromSettings ? nullptr : &now, nameFrom (light, m_multi_settings->configurations ()));
  if (name.isEmpty ()) return false;
  // senza il cambio la radio di prima andrebbe persa: se intanto e' partito qualcosa non si fa niente
  if (fromSettings)
    if (auto const why = nbmFullBusy (false); Busy::No != why)
      {
        QMessageBox::warning (this, tr ("Profiles"), busyText (why));
        return false;
      }
  writeSettings ();   // la copia parte da com'e' il programma adesso, non dall'ultima chiusura
  if (!m_multi_settings->copy_configuration (name))
    {
      QMessageBox::warning (this, tr ("Profiles"), tr ("The settings file cannot be written: nothing was changed."));
      return false;
    }
  int const next = nbm::subprof::movedToFull (list, active);
  saveAll (m_settings, list, next);
  LOG_INFO ("PROFILO COMPLETO: nuovo " << shown (name).toStdString () << ", dal profilo di nominativo " << light.toStdString ()
            << (fromSettings ? ", la radio di prima torna a " + shown (m_multi_settings->configuration_name ()).toStdString () : std::string {}));
  nbmProfRebuild ();
  if (now) nbmFullSwitch (name, false, radioBefore);
  return true;
}

// dopo l'OK nelle Impostazioni (voce 845). before = la radio com'era quando si sono aperte
void MainWindow::nbmProfRadioNotice (QVariantMap const& before)
{
  if (!m_nbmRadioBefore.isEmpty ()) return;   // un avviso aspetta gia': la radio di prima e' la sua
  m_nbmRadioBefore = before;
  QTimer::singleShot (0, this, &MainWindow::nbmProfRadioAsk);
}

// una volta sola, e solo a chi puo' sbagliarsi: due o piu' leggeri e un solo profilo completo. Mai in TX, in QSO o sopra un'altra
// finestra: si aspetta
void MainWindow::nbmProfRadioAsk ()
{
  if (m_closing || m_nbmRadioBefore.isEmpty ()) return;
  auto const list = loadList (m_settings);
  if (!m_multi_settings || m_settings->value (kRadioTold).toBool () || list.size () < 2 || m_multi_settings->configurations ().size () > 1
      || !nbm::fullprof::radioChanged (m_nbmRadioBefore, nbm::fullprof::radioOf (*m_settings)))
    {
      m_nbmRadioBefore.clear ();
      return;
    }
  if (nbm::fullprof::Busy::No != nbmFullBusy (false) || QApplication::activeModalWidget () || QApplication::activePopupWidget ())
    {
      QTimer::singleShot (3000, this, &MainWindow::nbmProfRadioAsk);
      return;
    }
  auto const before = m_nbmRadioBefore;
  m_nbmRadioBefore.clear ();
  QStringList names;
  for (auto const& p : list) names << p.name;
  if (names.size () > 6) names = names.mid (0, 6) << QString {QChar {0x2026}};
  LOG_INFO ("PROFILO: radio o audio cambiati con " << list.size () << " profili di nominativo, avviso che valgono per tutti");
  QMessageBox box {QMessageBox::Information, tr ("Profiles"),
                   tr ("The radio and the audio you have just set apply to all these profiles: %1.").arg (names.join (QStringLiteral (", ")))
                   , QMessageBox::Yes | QMessageBox::No, this};
  box.setObjectName (QStringLiteral ("nbmProfRadioNotice"));
  box.setTextFormat (Qt::PlainText);
  box.setInformativeText (tr ("They change only the callsign and the grid locator. To give this radio its own profile press «%1»: "
                              "the other profiles go back to the radio they had before.").arg (tr ("Turn into a profile for one radio…")));
  box.button (QMessageBox::Yes)->setText (tr ("Turn into a profile for one radio…"));
  box.button (QMessageBox::No)->setText (tr ("Leave as it is"));
  box.setDefaultButton (QMessageBox::No);
  if (QMessageBox::Yes == box.exec () && !nbmProfToRadio (before))
    {
      // «Annulla» sul nome, o una TX partita intanto: si richiede, se no la radio di prima andrebbe persa senza dirlo
      m_nbmRadioBefore = before;
      QTimer::singleShot (0, this, &MainWindow::nbmProfRadioAsk);
      return;
    }
  m_settings->setValue (kRadioTold, true);
}

// una finestra sola per tutto: nuovo (copia di quello in uso), rinomina, elimina, passa a
// create_now = si apre subito «Nuovo», con questo nome (voce 825)
void MainWindow::nbmFullDialog (bool create_now, QString const& proposed)
{
  using nbm::fullprof::shown;
  if (!m_multi_settings) return;
  QDialog d {this};
  d.setObjectName (QStringLiteral ("nbmFullProfilesDialog"));
  d.setWindowTitle (tr ("Profiles: radio, audio and settings"));
  auto * note = new QLabel {tr ("Each profile has its own radio, audio and settings, and its own callsign and grid locator."), &d};
  note->setWordWrap (true);
  auto * list = new QTreeWidget {&d};
  list->setObjectName (QStringLiteral ("nbmFullProfilesList"));
  list->setRootIsDecorated (false);
  list->setAllColumnsShowFocus (true);
  list->setHeaderLabels ({tr ("Profile name"), tr ("In use"), tr ("Callsign"), tr ("Radio"), tr ("Audio input")});
  auto button = [&d] (QString const& text, char const * name) {
      auto * b = new QPushButton {text, &d};
      b->setObjectName (QLatin1String (name));
      b->setAutoDefault (false);
      return b;
    };
  auto * go = button (tr ("Switch to this profile"), "nbmFullProfSwitch");
  auto * create = button (tr ("New…"), "nbmFullProfNew");
  auto * rename = button (tr ("Rename…"), "nbmFullProfRename");
  auto * remove = button (tr ("Delete…"), "nbmFullProfDelete");
  auto * close = button (tr ("Close"), "nbmFullProfClose");
  auto * side = new QVBoxLayout;
  for (auto * b : {go, create, rename, remove}) side->addWidget (b);
  side->addStretch (1);
  side->addWidget (close);
  auto * row = new QHBoxLayout;
  row->addWidget (list, 1);
  row->addLayout (side);
  auto * all = new QVBoxLayout {&d};
  all->addWidget (note);
  all->addLayout (row, 1);

  auto const chosen = [list] {return list->currentItem () ? list->currentItem ()->data (0, Qt::UserRole).toString () : QString {};};
  auto const inUse = [this] {return m_multi_settings->configuration_name ();};
  auto const buttons = [=] {
      bool const other = !chosen ().isEmpty () && chosen () != inUse ();
      go->setEnabled (other);
      remove->setEnabled (other);   // quello in uso non si elimina
      rename->setEnabled (!chosen ().isEmpty ());
      remove->setToolTip (other ? QString {} : tr ("The profile in use cannot be deleted: switch to another one first."));
    };
  auto const fill = [=] (QString const& select) {
      list->clear ();
      for (auto const& name : m_multi_settings->configurations ())
        {
          auto const value = [&] (char const * key) {return m_multi_settings->configuration_value (name, QStringLiteral ("Configuration/") + QLatin1String (key)).toString ();};
          bool const current = name == inUse ();
          auto const rig = value ("Rig");
          auto * item = new QTreeWidgetItem {list};
          item->setText (0, shown (name));
          item->setText (1, current ? QStringLiteral ("✓") : QString {});
          item->setText (2, value ("MyCall"));
          item->setText (3, rig == QLatin1String ("None") ? QString {} : rig);
          item->setText (4, value ("SoundInName"));
          item->setData (0, Qt::UserRole, name);
          if (current)
            {
              auto f = item->font (0);
              f.setBold (true);
              item->setFont (0, f);
            }
          if (name == select) list->setCurrentItem (item);
        }
      for (int c = 0; c < 4; ++c) list->resizeColumnToContents (c);
      buttons ();
    };
  auto const failed = [&d] {
      QMessageBox::warning (&d, tr ("Profiles"), tr ("The settings file cannot be written: nothing was changed."));
    };
  connect (list, &QTreeWidget::currentItemChanged, &d, [=] {buttons ();});
  connect (close, &QPushButton::clicked, &d, &QDialog::reject);
  connect (go, &QPushButton::clicked, &d, &QDialog::accept);
  connect (list, &QTreeWidget::itemDoubleClicked, &d, [&d, go] {if (go->isEnabled ()) d.accept ();});
  QString target, first {proposed};
  connect (create, &QPushButton::clicked, &d, [&] {
      bool now {false};
      auto const name = askFullName (&d, *m_multi_settings, {}, &now, first);
      first.clear ();
      if (name.isEmpty ()) return;
      writeSettings ();   // la copia parte da com'e' il programma adesso, non dall'ultima chiusura
      if (!m_multi_settings->copy_configuration (name)) {failed (); return;}
      LOG_INFO ("PROFILO COMPLETO: nuovo " << shown (name).toStdString () << ", copia di " << shown (inUse ()).toStdString ());
      fill (name);
      if (now) {target = name; d.accept ();}
    });
  connect (rename, &QPushButton::clicked, &d, [&] {
      auto const old = chosen ();
      if (old.isEmpty ()) return;
      auto const name = askFullName (&d, *m_multi_settings, old, nullptr);
      if (name.isEmpty () || name == old) return;
      bool const current = old == inUse ();
      if (!m_multi_settings->rename_configuration (old, name)) {failed (); return;}
      if (current) m_settings->setValue (kLastFull, name);
      LOG_INFO ("PROFILO COMPLETO: " << shown (old).toStdString () << " rinominato " << shown (name).toStdString ());
      fill (name);
    });
  connect (remove, &QPushButton::clicked, &d, [&] {
      auto const name = chosen ();
      if (name.isEmpty () || name == inUse ()) return;
      auto ask = tr ("Delete the profile %1, with its radio, its audio and all its settings?\nThis cannot be undone.").arg (shown (name));
      for (auto const * key : {kWavelogHeld, kUploadsHeld})
        if (!m_multi_settings->configuration_value (name, QLatin1String {key}).toByteArray ().isEmpty ())
          {
            ask += QStringLiteral ("\n\n") + tr ("Some of its QSOs are still waiting to be sent to Wavelog, QRZ.com or Club Log: "
                                                "they will not be sent. They stay in the log.");
            break;
          }
      if (QMessageBox::question (&d, tr ("Delete profile"), ask, QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
          != QMessageBox::Yes) return;
      QStringList const secrets {QStringLiteral ("Configuration/CloudLogKeyAccount"), QLatin1String {nbm::eqslsecret::kAccount}};
      QStringList accounts;
      for (auto const& k : secrets) accounts << m_multi_settings->configuration_value (name, k).toString ();
      if (!m_multi_settings->remove_configuration (name)) {failed (); return;}
      // la sua chiave Wavelog e la password eQSL (voce 942) nel portachiavi, se erano solo sue
      for (int i = 0; i < secrets.size (); ++i)
        {
          auto const& account = accounts[i];
          bool used {account.isEmpty ()};
          if (nbm::eqslsecret::isEqsl (account)) used |= !nbm::eqslsecret::ours (account, QCoreApplication::applicationName ());
          for (auto const& other : m_multi_settings->configurations ()) used |= m_multi_settings->configuration_value (other, secrets[i]).toString () == account;
          if (!used) Configuration::forget_secret (account);
        }
      LOG_INFO ("PROFILO COMPLETO: eliminato " << shown (name).toStdString ());
      fill (inUse ());
    });
  fill (inUse ());
  d.resize (qMax (640, d.sizeHint ().width ()), qMax (300, d.sizeHint ().height ()));
  if (create_now) QTimer::singleShot (0, create, &QPushButton::click);
  bool const accepted = d.exec () == QDialog::Accepted;
  if (accepted && target.isEmpty ()) target = chosen ();
  nbmProfRebuild ();
  if (accepted && !target.isEmpty ()) nbmFullSwitch (target);
}

// in fondo a closeEvent, solo se la finestra si riapre: le impostazioni del profilo che si lascia sono gia' scritte in cima al .ini
void MainWindow::nbmFullTake ()
{
  auto& h = handover ();
  h.valid = true;
  if (!h.since.isValid ()) h.since.start ();
  h.rig = nbm::fullprof::rigOf (*m_settings);
  h.mode = m_settings->value (QStringLiteral ("Common/Mode"), QStringLiteral ("FT8")).toString ();
  h.dial = m_settings->value (QStringLiteral ("Common/DialFreq"));
  delete h.band;
  delete h.rx;
  // col Fox il riquadro di sinistra e' l'elenco degli Hound che chiamano, non le decodifiche: non passa all'altro profilo
  h.band = "FT8" == m_mode && SpecOp::FOX == m_specOp ? nullptr : ui->decodedTextBrowser->nbmTakeLines (kKeptRows);
  h.rx = ui->decodedTextBrowser2->nbmTakeLines (kKeptRows);
  nbm::fullprof::holdRadio (*m_settings, nbm::fullprof::currentName (*m_settings), m_nbmRadioBack);   // voce 845
  // gli spot in attesa sono di questo nominativo (come nel cambio dei leggeri)
  if (m_config.psk_reporter_open ()) m_psk_Reporter.sendReport (true);
  // QSO ancora in coda per Wavelog, QRZ, Club Log ed eQSL
  delete m_nbmWavelogQueue;
  delete m_nbmLogUpload;
  delete m_nbmLotwAuto;   // voce 797: ogni QSO in coda ha la sua posizione di TQSL, la coda resta com'e'
  holdQueues (*m_settings, {}, nbm::fullprof::groupOf (m_multi_settings->configuration_name ()) + '/');
  // stati che nel programma sono uno solo e che la finestra nuova troverebbe accesi: con Wait & Pounce armato avrebbe chiamato da
  // sola il primo CQ, col nominativo e la radio dell'altro profilo
  pounce = keepTx5 = no_logging = m_txing = no_Fox_alert = false;
  first_Fox_alert = second_Fox_alert = true;
  nbm::setWorkedCutoffUtc ({});         // «gia' lavorato» dall'inizio della serata: lo rimette chi ha FT8 Activity accesa
  nbm::clublog::current ().clear ();    // tabella DXCC di Club Log: la rilegge chi ce l'ha accesa
  SwitchNotice::step (tr ("Opening the profile…"));
}

void MainWindow::nbmFullOpen ()
{
  // voce 845: la chiusura ha appena scritto nel profilo lasciato la radio nuova, che e' di questo: li' torna la sua
  if (auto const back = nbm::fullprof::returnRadio (*m_settings); !back.isEmpty ())
    LOG_INFO ("PROFILO COMPLETO: a " << nbm::fullprof::shown (back).toStdString () << " torna la radio di prima");
  // aperto con --config, o ripartito da solo con un altro profilo: in coda possono esserci i QSO di quello dell'ultima volta
  auto const full = m_multi_settings ? m_multi_settings->configuration_name () : QString {};
  auto const last = m_settings->value (kLastFull).toString ();
  if (!handover ().valid && last != full && m_multi_settings && m_multi_settings->configurations ().contains (last))
    holdQueues (*m_settings, nbm::fullprof::groupOf (last) + '/', {});
  nbm::fullprof::releaseQueue (*m_settings, QLatin1String {kWavelogHeld}, dataFile (kWavelogFile));
  nbm::fullprof::releaseQueue (*m_settings, QLatin1String {kUploadsHeld}, dataFile (kUploadsFile));
  auto& h = handover ();
  if (!h.valid) return;
  h.dialKept = nbm::fullprof::keepDial (h.rig, h.mode, nbm::fullprof::rigOf (*m_settings)
                                        , m_settings->value (QStringLiteral ("Common/Mode"), QStringLiteral ("FT8")).toString (), h.dial);
  if (h.dialKept)
    {
      m_settings->setValue (QStringLiteral ("Common/DialFreq"), h.dial);
      // senza CAT la frequenza dell'avvio viene da qui (voce 448)
      m_settings->setValue (QStringLiteral ("NBM/QrgNoCat/Freq"), h.dial.toLongLong ());
      m_settings->setValue (QStringLiteral ("NBM/QrgNoCat/Mode"), h.mode);
    }
  SwitchNotice::step (tr ("Reading the settings…"));
}

void MainWindow::nbmFullPut ()
{
  using nbm::fullprof::shown;
  static bool missingTold {false};   // una volta per programma, non a ogni cambio di profilo
  if (m_multi_settings && !missingTold && !m_multi_settings->missing_configuration ().isEmpty ())
    {
      missingTold = true;
      auto const name = m_multi_settings->missing_configuration ();
      LOG_WARN ("PROFILO COMPLETO: " << name.toStdString () << " chiesto all'avvio non c'e'");
      nbmShowAlert (QStringLiteral ("profmissing"), nbm::alerts::Rank::Info, nbm::alerts::Kind::Once, tr ("Profiles"),
                    tr ("There is no profile named %1. The program opened the last one used: %2.")
                    .arg (name, shown (m_multi_settings->configuration_name ())));
    }
  auto& h = handover ();
  if (!h.valid) return;
  auto const name = shown (m_multi_settings->configuration_name ());
  SwitchNotice::step (tr ("Starting the radio and the audio…"));
  auto const line = QStringLiteral ("=== %1 ===").arg (name);
  if ("FT8" == m_mode && SpecOp::FOX == m_specOp)   // elenco degli Hound: Invio chiama la prima riga, che sarebbe una vecchia
    {
      delete h.band;
      h.band = nullptr;
    }
  int const band = ui->decodedTextBrowser->nbmPutLines (h.band, line);
  int const rx = ui->decodedTextBrowser2->nbmPutLines (h.rx, line);
  SwitchNotice::done ();
  auto const ms = h.since.elapsed ();
  auto const usage = nbm::measureProcesses ();   // per primo il programma
  LOG_INFO ("PROFILO COMPLETO: " << name.toStdString () << " pronto in " << ms << " ms, rimesse " << band
            << " righe di Attivita' di banda e " << rx << " di Frequenza RX, frequenza " << (h.dialKept ? "tenuta " : "del profilo ")
            << m_operatingFrequency.remembered () << " Hz, memoria " << (usage.isEmpty () ? 0 : qRound (usage.first ().commitMB)) << " MB");
  h.valid = h.dialKept = false;
  h.band = h.rx = nullptr;   // ora sono dei pannelli
  h.since.invalidate ();
  // MAP65 e QMAP sono programmi a parte e restano aperti: se questo profilo non gli manda l'I/Q lo si dice
  if (!m_settings->value ("NBM/Sdr/IqOut").toBool () && nbm::Map65Window::programListening (*m_settings))
    nbmShowAlert (QStringLiteral ("profmap65"), nbm::alerts::Rank::Info, nbm::alerts::Kind::Once, tr ("Profiles"),
                  tr ("MAP65 or QMAP is still open, but the profile %1 does not send it any signal.").arg (name));
}

void nbm::fullprof::hideNotice ()
{
  SwitchNotice::done ();
}

bool nbm::fullprof::dialKept ()
{
  return handover ().dialKept;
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
            menuOnRightClick (lb, lb->menu ());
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
  // voce 740: schermo piccolo senza legenda e finestra stretta: il pulsante sta nella testata di Frequenza RX
  if (auto * slot = findChild<QWidget *> (QStringLiteral ("nbmRxHeadSlot")))
    if (auto * l = qobject_cast<QHBoxLayout *> (slot->layout ()))
      {
        auto * rb = slot->findChild<QToolButton *> (QStringLiteral ("nbmProfRxBtn"));
        bool const here = bottom && !slot->isHidden ();
        if (!rb && here)
          {
            rb = new QToolButton {slot};
            rb->setObjectName (QStringLiteral ("nbmProfRxBtn"));
            rb->setPopupMode (QToolButton::InstantPopup);
            rb->setMenu (m_nbmProfBtn->menu ());
            menuOnRightClick (rb, rb->menu ());
            rb->setFocusPolicy (Qt::NoFocus);
            rb->setAutoRaise (true);
            rb->setStyleSheet (m_nbmProfBtn->styleSheet ());
            l->insertWidget (0, rb);
          }
        if (rb)
          {
            rb->setText (m_nbmProfBtn->text ());
            rb->setToolTip (m_nbmProfBtn->toolTip ());
            rb->setVisible (here);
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
              menuOnRightClick (fb, fb->menu ());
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

// le voci dei due gruppi di profili, uguali nel pulsante «▾» (e nelle sue copie) e in ☰ › Profili, che lo rifa' a ogni apertura
void MainWindow::nbmProfFillMenu (QMenu * menu)
{
  auto const list = loadList (m_settings);
  int const active = loadActive (m_settings, list.size ());
  menu->clear ();
  // titolo dei gruppi: una voce spenta in grassetto; addSection in certi temi e' solo una riga
  auto head = [menu] (QString const& text, char const * name) {
      auto * a = nbm::named (menu->addAction (text), name);
      a->setEnabled (false);
      auto f = a->font ();
      f.setBold (true);
      a->setFont (f);
    };
  auto const fulls = m_multi_settings ? m_multi_settings->configurations () : QStringList {};
  auto addFulls = [&] {
      head (tr ("Radio, audio and settings"), "nbmActProfHeadFull");
      auto const full = m_multi_settings->configuration_name ();
      for (auto const& name : fulls)
        {
          auto * a = nbm::named (menu->addAction (fullText (*m_multi_settings, name).replace ('&', "&&")), "nbmActConfigSwitch");
          a->setData (name);
          a->setCheckable (true);
          a->setChecked (name == full);
          connect (a, &QAction::triggered, this, [this, name] {
              if (name == m_multi_settings->configuration_name ()) nbmProfRebuild ();   // resta spuntato
              else nbmFullSwitch (name);
            });
        }
      menu->addSeparator ();
      connect (nbm::named (menu->addAction (tr ("New, rename, delete…")), "nbmActProfManage"), &QAction::triggered, this,
               [this] {nbmFullDialog ();});
    };
  // voce 845: chi ha un profilo per ogni radio cerca quelli
  if (fulls.size () > 1) {addFulls (); menu->addSeparator ();}
  head (tr ("%1 (same radio)").arg (tr ("Callsign and grid locator")), "nbmActProfHeadLight");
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
  if (m_multi_settings)   // voce 845
    connect (nbm::named (menu->addAction (tr ("Turn into a profile for one radio…")), "nbmActProfToRadio"), &QAction::triggered, this,
             [this] {nbmProfToRadio ();});
  if (list.size () > 1)
    connect (nbm::named (menu->addAction (tr ("Delete this profile…")), "nbmActProfDelete"), &QAction::triggered, this, [this, active] {nbmProfRemove (active);});
  if (1 == fulls.size ()) {menu->addSeparator (); addFulls ();}
}

void MainWindow::nbmProfRebuild ()
{
  auto const list = loadList (m_settings);
  int const active = loadActive (m_settings, list.size ());
  auto const full = m_multi_settings ? m_multi_settings->configuration_name () : QString {};
  auto const fulls = m_multi_settings ? m_multi_settings->configurations () : QStringList {};
  if (auto const combo = m_nbmProfCombo)
    {
      QSignalBlocker b {combo.data ()};
      combo->clear ();
      auto head = [&combo] (QString const& text) {
          combo->addItem (text, -5);
          if (auto * m = qobject_cast<QStandardItemModel *> (combo->model ()))
            if (auto * item = m->item (combo->count () - 1)) item->setEnabled (false);
        };
      // voce 650: anche qui i profili completi. Voce 845: con la loro radio, e per primi se sono piu' d'uno
      auto addFulls = [&] {
          head (tr ("Radio, audio and settings"));
          for (auto const& name : fulls)
            combo->addItem ((name == full ? QStringLiteral ("✓ ") : QString {}) + fullText (*m_multi_settings, name), QString {kFullItem + name});
          combo->addItem (tr ("New, rename, delete…"), -4);
        };
      if (fulls.size () > 1) {addFulls (); combo->insertSeparator (combo->count ());}
      head (tr ("%1 (same radio)").arg (tr ("Callsign and grid locator")));
      // nella fascia compatta (piccola) solo il nome; il nominativo davanti se il nome puo' sembrare quello di un'altra radio
      for (int i = 0; i < list.size (); ++i)
        {
          auto const label = nbm::subprof::label (list, i, fulls.size ());
          combo->addItem (label == list[i].name ? label : QStringLiteral ("%1 · %2").arg (label, list[i].name), QString {kLightItem + QString::number (i)});
        }
      combo->setCurrentIndex (combo->findData (QString {kLightItem + QString::number (active)}));
      combo->insertSeparator (combo->count ());
      combo->addItem (tr ("New profile…"), -1);
      combo->addItem (tr ("Edit this profile…"), -2);
      if (m_multi_settings) combo->addItem (tr ("Turn into a profile for one radio…"), -6);
      if (list.size () > 1) combo->addItem (tr ("Delete this profile…"), -3);   // l'ultimo non si elimina
      if (1 == fulls.size ()) {combo->insertSeparator (combo->count ()); addFulls ();}
      combo->view ()->setMinimumWidth (combo->view ()->sizeHintForColumn (0) + 24);   // la tendina e' stretta, l'elenco no
    }
  if (m_nbmProfBtn)   // viste senza la riga dei profili: pulsante col nome e «▾» nella barra di stato, col menu dei profili
    {
      if (active >= 0 && active < list.size ())
        {
          // un nome lungo non allarga la barra (voce 650: con piu' profili completi si legge anche quello)
          auto shown = nbm::fullprof::buttonText (nbm::subprof::label (list, active, fulls.size ()), nbm::fullprof::shown (full), fulls.size ());
          m_nbmProfBtn->setText (shown.replace ('&', "&&") + QStringLiteral (" ▾"));
        }
      nbmProfFillMenu (m_nbmProfBtn->menu ());
      if (active >= 0 && active < list.size ())
        {
          auto tip = tr ("Profile: %1").arg (list[active].call.isEmpty () ? list[active].name
                                             : QString {"%1 · %2"}.arg (list[active].name, list[active].call));
          if (fulls.size () > 1) tip += '\n' + tr ("Radio, audio and settings: %1").arg (fullText (*m_multi_settings, full));
          m_nbmProfBtn->setToolTip (tip);
        }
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
  // voce 650: l'elenco dei leggeri e' uno solo; la prima volta si uniscono quelli di tutti i profili completi
  auto const full = m_multi_settings ? m_multi_settings->configuration_name () : QString {};
  auto others = m_multi_settings ? m_multi_settings->configurations () : QStringList {};
  others.removeOne (full);
  bool const merged = nbm::subprof::shareLists (m_settings, others);
  bool const sameFull = !merged && m_settings->value (kLastFull).toString () == full;
  m_settings->setValue (kLastFull, full);
  auto const call = m_config.my_callsign ().trimmed ().toUpper ();
  auto const grid = m_config.my_fixed_grid ().trimmed ();
  // primo avvio: un profilo solo, col nominativo e il locatore di adesso
  if (loadList (m_settings).isEmpty ())
    {
      saveAll (m_settings, {Profile {call.isEmpty () ? tr ("Profile 1") : call, call, grid}}, 0);
    }
  else if (sameFull) nbmProfFollowSettings ();   // nominativo cambiato fuori dal programma: il profilo attivo lo segue
  else
    {
      // un altro profilo completo: valgono il suo nominativo e il suo locatore, come in WSJT-X. Il leggero in uso e' quello che
      // li ha; se non c'e' si aggiunge, senza toccare gli altri
      auto list = loadList (m_settings);
      int at = nbm::subprof::find (list, call, grid, m_settings->value (QString {"%1/Active"}.arg (nbm::subprof::kGroup), 0).toInt ());
      if (at < 0)
        {
          list << Profile {nbm::subprof::freeName (list, call.isEmpty () ? nbm::fullprof::shown (full) : call), call, grid};
          at = list.size () - 1;
        }
      saveAll (m_settings, list, at);
    }

  // tendina nelle viste senza la barra blu: dentro barre che ci sono gia' (nbmProfPlaceCombos), senza etichetta
  auto makeCombo = [this] () {
      auto * c = new QComboBox {this};
      c->setToolTip (tr ("Profile: callsign and grid locator, or radio, audio and settings; the decodes stay"));
      c->setFocusPolicy (Qt::NoFocus);
      c->setSizeAdjustPolicy (QComboBox::AdjustToContents);
      c->setMaximumWidth (190);
      connect (c, QOverload<int>::of (&QComboBox::activated), this, [this, c] (int i) {
          auto const what = c->itemData (i).toInt ();
          auto const active = loadActive (m_settings, loadList (m_settings).size ());
          auto const full = c->itemData (i).toString ();
          if (full.startsWith (kFullItem)) nbmFullSwitch (full.mid (kFullItem.size ()));   // voce 650
          else if (full.startsWith (kLightItem)) nbmProfSwitch (full.mid (kLightItem.size ()).toInt ());
          else if (what == -4) nbmFullDialog ();
          else if (what == -6) nbmProfToRadio ();
          else if (what == -1) nbmProfEdit (-1);
          else if (what == -2) nbmProfEdit (active);
          else if (what == -3) nbmProfRemove (active);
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
  config_label.hide ();   // voce 650: il nome del profilo completo sta gia' nel pulsante
  m_nbmProfBtn->setPopupMode (QToolButton::InstantPopup);
  m_nbmProfBtn->setMenu (new QMenu {m_nbmProfBtn});
  menuOnRightClick (m_nbmProfBtn, m_nbmProfBtn->menu ());
  menuOnRightClick (m_nbmProfCombo, m_nbmProfBtn->menu ());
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
      menuOnRightClick (pill, pill->menu ());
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
  nbmFullPut ();   // voce 650: decodifiche della finestra di prima
}
