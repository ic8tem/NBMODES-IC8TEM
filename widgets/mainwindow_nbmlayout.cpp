// NBMODES-IC8TEM: finestra principale disposta come il bozzetto approvato Main.dc.
//
// I controlli sono quelli di WSJT-X (stessi oggetti, stesse funzioni, stessi segnali):
// qui vengono solo spostati nella disposizione del bozzetto.
//   barra scura: titolo e sottotitolo | menu | Apri spettro, Apri display MS
//   fascia Modo, fascia Banda
//   sinistra: Attivita' di banda | Frequenza RX, poi la scheda con frequenza, profilo radio,
//             transverter, DX Call/Locatore, messaggi Tx1-Tx6 e pulsanti
//   destra:   Decodifica, Q65 Pile-up, Stato
//   in basso: legenda
// Le funzioni del bozzetto non ancora disponibili sono grigie con "in arrivo".

#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QPointer>
#include <QPushButton>
#include <QSplitter>
#include <QStatusBar>
#include <QTimer>
#include <QVBoxLayout>
#include <QAbstractItemView>
#include <functional>

#include "Configuration.hpp"
#include "Network/LotWUsers.hpp"
#include "models/StationList.hpp"
#include "Radio.hpp"
#include "Logger.hpp"
#include "NbmStrips.hpp"
#include "NbmTheme.hpp"
#include <QSettings>

struct MainWindow::NbmMockup
{
  QPointer<QLabel> rxTitle;
  QPointer<QLabel> rigInfo;
  QPointer<QLabel> trvBadge;
  QPointer<QLabel> trvText;
  QPointer<QComboBox> profile;
  QPointer<QLabel> statusCat;
  QPointer<QLabel> statusTx;
  QPointer<QLabel> statusNet;
  QPointer<QLabel> statusDoppler;
  QPointer<QLabel> q65Ftol;
  QPointer<QComboBox> depth;
  QPointer<QWidget> qsoCard;
  QTimer * timer {nullptr};
};

namespace
{
  QFrame * card (QWidget * parent)
  {
    auto * f = new QFrame {parent};
    f->setObjectName ("nbmCard");
    f->setAttribute (Qt::WA_StyledBackground);
    return f;
  }

  QLabel * label (QString const& text, char const * objectName, QWidget * parent)
  {
    auto * l = new QLabel {text, parent};
    if (objectName) l->setObjectName (objectName);
    return l;
  }

  QCheckBox * soonCheck (QString const& text, QWidget * parent)
  {
    auto * c = new QCheckBox {text, parent};
    c->setEnabled (false);
    c->setToolTip (QObject::tr ("in arrivo nelle prossime versioni"));
    return c;
  }

  // toglie un widget o un sotto-layout dal layout che lo contiene, senza distruggerlo
  void detach (QWidget * w)
  {
    if (!w || !w->parentWidget ()) return;
    if (auto * l = w->parentWidget ()->layout ())
      {
        // il widget puo' stare in un sotto-layout: si cerca ricorsivamente
        std::function<bool (QLayout *)> take = [&] (QLayout * lay) -> bool {
          for (int i = 0; i < lay->count (); ++i)
            {
              auto * it = lay->itemAt (i);
              if (it->widget () == w) {delete lay->takeAt (i); return true;}
              if (it->layout () && take (it->layout ())) return true;
            }
          return false;
        };
        take (l);
      }
  }

  QLayout * detachLayout (QLayout * parent, QLayout * child)
  {
    if (!parent || !child) return nullptr;
    for (int i = 0; i < parent->count (); ++i)
      {
        auto * it = parent->itemAt (i);
        if (it->layout () == child) {parent->takeAt (i); child->setParent (nullptr); return child;}
        if (it->layout () && detachLayout (it->layout (), child)) return child;
      }
    return nullptr;
  }
}

void MainWindow::nbmBuildMockupLayout (nbm::TopBars * bars)
{
  m_nbmMock = new NbmMockup;
  auto& mk = *m_nbmMock;

  // ---------------------------------------------------------------- barra scura con i menu
  if (auto * mb = menuBar ())
    {
      mb->setCornerWidget (bars->headerLeft (), Qt::TopLeftCorner);
      mb->setCornerWidget (bars->headerRight (), Qt::TopRightCorner);
      bars->headerLeft ()->show ();
      bars->headerRight ()->show ();
    }

  // ---------------------------------------------------------------- fascia Banda
  bars->adoptBandButtons ({
      {ui->pb160, ui->pb80, ui->pb60, ui->pb40, ui->pb30, ui->pb20, ui->pb17, ui->pb15, ui->pb12, ui->pb10},
      {ui->pb8, ui->pb6, ui->pb50, ui->pb4, ui->pb2, ui->pb144, ui->pb220, ui->pb70, ui->pb432, ui->pb902,
       ui->pb23, ui->pb13, ui->pb9, ui->pb5G, ui->pb10G, ui->pb24G}
    });

  // ---------------------------------------------------------------- corpo: colonna sinistra + colonna destra
  auto * body = new QWidget {ui->centralWidget};
  auto * bodyLayout = new QHBoxLayout {body};
  bodyLayout->setContentsMargins (16, 12, 16, 12);
  bodyLayout->setSpacing (16);
  auto * left = new QWidget {body};
  auto * leftLayout = new QVBoxLayout {left};
  leftLayout->setContentsMargins (0, 0, 0, 0);
  leftLayout->setSpacing (12);

  // pannelli delle decodifiche: i titoli di WSJT-X diventano le testate delle sezioni del bozzetto
  for (auto * t : {ui->lh_decodes_title_label, ui->rh_decodes_title_label})
    {
      t->setMaximumWidth (QWIDGETSIZE_MAX);
      t->setAlignment (Qt::AlignLeft | Qt::AlignVCenter);
      t->setProperty ("nbmSectionHead", true);
    }
  mk.rxTitle = ui->rh_decodes_title_label;
  ui->verticalLayout_6->removeWidget (ui->decodes_splitter);
  ui->decodes_splitter->setParent (left);
  leftLayout->addWidget (ui->decodes_splitter, 1);

  // scheda inferiore: frequenza, profilo, transverter, DX | messaggi Tx | pulsanti
  auto * qso = card (left);
  auto * qsoLayout = new QHBoxLayout {qso};
  qsoLayout->setContentsMargins (12, 12, 12, 12);
  qsoLayout->setSpacing (20);

  auto * info = new QVBoxLayout;
  info->setSpacing (8);
  detach (ui->labDialFreq);
  {
    auto f = ui->labDialFreq->font ();
    f.setFamily ("Courier New");
    f.setPointSizeF (22);
    f.setBold (true);
    ui->labDialFreq->setFont (f);
    ui->labDialFreq->setAlignment (Qt::AlignLeft | Qt::AlignVCenter);
  }
  info->addWidget (ui->labDialFreq);
  info->addWidget (label (tr ("Profilo radio"), "nbmMuted", qso));
  mk.profile = new QComboBox {qso};
  mk.profile->setToolTip (tr ("Configurazioni salvate (menu Configurazioni): sceglierne una la attiva"));
  info->addWidget (mk.profile);
  mk.rigInfo = label ({}, "nbmMuted", qso);
  info->addWidget (mk.rigInfo);
  {
    auto * trv = new QHBoxLayout;
    trv->setSpacing (6);
    mk.trvBadge = label ("TRV", "nbmTrvBadge", qso);
    mk.trvText = label ({}, "nbmMuted", qso);
    mk.trvText->setWordWrap (true);
    trv->addWidget (mk.trvBadge);
    trv->addWidget (mk.trvText, 1);
    info->addLayout (trv);
  }
  detach (ui->DX_controls_widget);
  info->addWidget (ui->DX_controls_widget);
  detach (ui->labUTC);
  info->addWidget (ui->labUTC);
  if (auto * band = ui->band_controls_widget) {detach (band); info->addWidget (band);}
  info->addStretch (1);
  qsoLayout->addLayout (info);

  // messaggi Tx1-Tx6 (e tutte le altre schede di WSJT-X: Rx/Tx, rapporto, Fox/Hound, ...)
  detach (ui->controls_stack_widget);
  qsoLayout->addWidget (ui->controls_stack_widget, 1);

  // pulsanti: i quattro del bozzetto in grande, gli altri sotto
  auto * buttons = new QVBoxLayout;
  buttons->setSpacing (8);
  auto * big = new QGridLayout;
  big->setSpacing (8);
  int n = 0;
  for (auto * b : {ui->autoButton, ui->stopTxButton, ui->monitorButton, ui->DecodeButton})
    {
      detach (b);
      b->setProperty ("nbmBig", true);
      big->addWidget (b, n / 2, n % 2);
      ++n;
    }
  buttons->addLayout (big);
  auto * small = new QGridLayout;
  small->setSpacing (6);
  n = 0;
  for (QWidget * w : std::initializer_list<QWidget *> {ui->tuneButton, ui->logQSOButton, ui->stopButton,
                                                      ui->EraseButton, ui->ClrAvgButton, ui->sbEchoAvg, ui->cbMenus})
    {
      detach (w);
      small->addWidget (w, n / 3, n % 3);
      ++n;
    }
  buttons->addLayout (small);
  // ciò che resta della vecchia colonna (NB, Tx even, ...) sotto i pulsanti
  if (auto * misc = detachLayout (ui->gridLayout_5, ui->verticalLayout_11)) buttons->addLayout (misc);
  buttons->addStretch (1);
  qsoLayout->addLayout (buttons);

  // livello di uscita TX (cursore) a destra, come in WSJT-X
  detach (ui->label);
  detach (ui->outAttenuation);
  {
    auto * drive = new QVBoxLayout;
    drive->addWidget (ui->label, 0, Qt::AlignHCenter);
    drive->addWidget (ui->outAttenuation, 1, Qt::AlignHCenter);
    qsoLayout->addLayout (drive);
  }
  // i pulsanti rapidi dei modi di WSJT-X sono ora nella fascia Modo
  detach (ui->modeButtonsWidget);
  ui->modeButtonsWidget->hide ();

  ui->verticalLayout_6->removeWidget (ui->lower_panel_widget);
  ui->lower_panel_widget->hide ();
  ui->lower_panel_widget->setProperty ("nbmWantVisible", true);
  mk.qsoCard = qso;
  leftLayout->addWidget (qso, 0);
  bodyLayout->addWidget (left, 3);

  // ---------------------------------------------------------------- colonna destra
  auto * aside = new QWidget {body};
  aside->setMinimumWidth (260);
  aside->setMaximumWidth (380);
  auto * asideLayout = new QVBoxLayout {aside};
  asideLayout->setContentsMargins (0, 0, 0, 0);
  asideLayout->setSpacing (12);

  {
    auto * c = card (aside);
    auto * l = new QVBoxLayout {c};
    l->setContentsMargins (12, 12, 12, 12);
    l->setSpacing (8);
    l->addWidget (label (tr ("Decodifica"), "nbmCardTitle", c));
    l->addWidget (soonCheck (tr ("Noise blanker NB2 (con e senza)"), c));
    l->addWidget (soonCheck (tr ("Recupero drift ±2 Hz/s (da 144 MHz)"), c));
    l->addWidget (soonCheck (tr ("AP storico"), c));
    auto * row = new QHBoxLayout;
    row->addWidget (new QLabel {tr ("Profondità"), c}, 1);
    mk.depth = new QComboBox {c};
    mk.depth->addItems ({"Deep", "Normal", "Fast"});
    QList<QAction *> const acts {ui->actionDeepestDecode, ui->actionMediumDecode, ui->actionQuickDecode};
    auto syncDepth = [this, acts] {
        for (int i = 0; i < acts.size (); ++i)
          if (acts[i]->isChecked ()) {QSignalBlocker b {m_nbmMock->depth}; m_nbmMock->depth->setCurrentIndex (i);}
      };
    for (auto * a : acts) connect (a, &QAction::toggled, this, syncDepth);
    connect (mk.depth, QOverload<int>::of (&QComboBox::activated), this, [acts] (int i) {
        if (i >= 0 && i < acts.size () && !acts[i]->isChecked ()) acts[i]->trigger ();
      });
    syncDepth ();
    row->addWidget (mk.depth);
    l->addLayout (row);
    asideLayout->addWidget (c);
  }
  {
    auto * c = card (aside);
    auto * l = new QVBoxLayout {c};
    l->setContentsMargins (12, 12, 12, 12);
    l->setSpacing (6);
    auto * head = new QHBoxLayout;
    head->addWidget (label (tr ("Q65 Pile-up"), "nbmCardTitle", c));
    head->addStretch (1);
    mk.q65Ftol = label ({}, "nbmMuted", c);
    head->addWidget (mk.q65Ftol);
    l->addLayout (head);
    auto * cols = label ("#  Freq  Call    Loc   El  Età", "nbmMuted", c);
    cols->setFont (QFont {"Courier New", font ().pointSize ()});
    l->addWidget (cols);
    l->addWidget (label (tr ("in arrivo nelle prossime versioni"), "nbmSoonNote", c));
    asideLayout->addWidget (c);
  }
  {
    auto * c = card (aside);
    auto * l = new QVBoxLayout {c};
    l->setContentsMargins (12, 12, 12, 12);
    l->setSpacing (6);
    l->addWidget (label (tr ("Stato"), "nbmCardTitle", c));
    mk.statusCat = new QLabel {c};
    mk.statusTx = new QLabel {c};
    mk.statusNet = new QLabel {c};
    mk.statusDoppler = new QLabel {c};
    for (auto * w : {mk.statusCat.data (), mk.statusTx.data (), mk.statusNet.data (), mk.statusDoppler.data ()})
      {
        w->setWordWrap (true);
        l->addWidget (w);
      }
    asideLayout->addWidget (c);
  }
  asideLayout->addStretch (1);
  bodyLayout->addWidget (aside, 1);

  ui->verticalLayout_6->addWidget (body, 1);

  // ---------------------------------------------------------------- legenda
  {
    auto * legend = new QWidget {ui->centralWidget};
    legend->setObjectName ("nbmLegend");
    legend->setAttribute (Qt::WA_StyledBackground);
    auto * l = new QHBoxLayout {legend};
    l->setContentsMargins (20, 6, 20, 6);
    l->setSpacing (18);
    l->addWidget (new QLabel {tr ("Legenda:"), legend});
    l->addWidget (new QLabel {tr ("● utente LoTW"), legend});
    l->addWidget (new QLabel {tr ("d recuperato col drift"), legend});
    l->addWidget (new QLabel {tr ("AP2 = a priori"), legend});
    l->addWidget (new QLabel {tr ("# = ti ha ricevuto (Pile-up)"), legend});
    l->addStretch (1);
    l->addWidget (new QLabel {QStringLiteral ("NBMODES-IC8TEM " NBM_VERSION_STR), legend});
    ui->verticalLayout_6->addWidget (legend);
  }

  // ---------------------------------------------------------------- profili radio = configurazioni
  connect (mk.profile, QOverload<int>::of (&QComboBox::activated), this, [this] (int i) {
      auto * sub = m_nbmMock->profile->itemData (i).value<QMenu *> ();
      if (!sub || sub->menuAction ()->isChecked ()) return;   // gia' attiva
      // il sottomenu crea le sue voci all'apertura: la prima e' "Passa a" (Switch To)
      Q_EMIT sub->aboutToShow ();
      auto const acts = sub->actions ();
      if (!acts.isEmpty ())
        {
          LOG_INFO ("Profilo radio scelto dalla finestra principale: " << sub->title ());
          acts.first ()->trigger ();
        }
    });

  mk.timer = new QTimer {this};
  connect (mk.timer, &QTimer::timeout, this, &MainWindow::nbmRefreshMockup);
  mk.timer->start (2000);
  connect (ui->RxFreqSpinBox, QOverload<int>::of (&QSpinBox::valueChanged), this, [this] (int) {nbmRefreshMockup ();});
  nbmRefreshMockup ();
  LOG_INFO ("Finestra principale disposta come il bozzetto Main.dc");
}

void MainWindow::nbmRefreshMockup ()
{
  if (!m_nbmMock) return;
  auto& mk = *m_nbmMock;
  if (mk.rxTitle)
    {
      // "Rx Frequency" (e traduzioni) diventa "Frequenza RX · 1500 Hz" come nel bozzetto
      auto t = mk.rxTitle->text ();
      auto const base = t.section (QStringLiteral (" · "), 0, 0);
      if (base == tr ("Rx Frequency") || base == QStringLiteral ("Rx Frequency") || base == tr ("Frequenza RX"))
        mk.rxTitle->setText (tr ("Frequenza RX · %1 Hz").arg (ui->RxFreqSpinBox->value ()));
    }
  // frequenza e ora nei colori del tema (WSJT-X le disegna gialle su nero)
  {
    auto const theme = m_settings->value ("NBM/Theme", nbm::defaultThemeName ()).toString ();
    auto const fore = nbm::themeColor (theme, "fore");
    if (!fore.isEmpty ())
      {
        auto const css = QStringLiteral ("QLabel {background: transparent; color: %1;}").arg (fore);
        if (ui->labDialFreq->styleSheet () != css) ui->labDialFreq->setStyleSheet (css);
        auto const muted = QStringLiteral ("QLabel {background: transparent; color: %1;}").arg (nbm::themeColor (theme, "muted"));
        if (ui->labUTC->styleSheet () != muted) ui->labUTC->setStyleSheet (muted);
      }
  }

  // profili: le configurazioni del menu Configurazioni
  if (mk.profile && !mk.profile->view ()->isVisible ())
    {
      QSignalBlocker block {mk.profile};
      mk.profile->clear ();
      int current = -1;
      for (auto * a : ui->menuConfig->actions ())
        {
          auto * sub = a->menu ();
          if (!sub) continue;
          QString t = sub->title ();
          t.remove ('&');
          mk.profile->addItem (t, QVariant::fromValue (sub));
          bool const active = sub->menuAction ()->isChecked ();
          if (active) current = mk.profile->count () - 1;
        }
      if (current >= 0) mk.profile->setCurrentIndex (current);
    }

  auto const dial = m_operatingFrequency.rx ();
  QString const rig = m_config.rig_name ();
  if (mk.rigInfo) mk.rigInfo->setText (rig.isEmpty () ? tr ("nessuna radio") : rig);
  auto const offset = m_config.stations () ? m_config.stations ()->offset (dial) : 0;
  if (mk.trvBadge && mk.trvText)
    {
      bool const trv = offset != 0;
      mk.trvBadge->setVisible (trv);
      mk.trvText->setVisible (trv);
      if (trv)
        {
          auto const mhz = QString::number (offset / 1e6, 'f', 6).replace ('.', ',');
          mk.trvText->setText (tr ("RX %1 · TX %1 MHz · alla radio %2")
                               .arg ((offset > 0 ? "+" : "") + mhz)
                               .arg (Radio::pretty_frequency_MHz_string (dial - offset)));
        }
    }
  if (mk.q65Ftol) mk.q65Ftol->setText (tr ("FTOL ±%1 Hz").arg (ui->sbFtol->value ()));
  if (mk.statusCat) mk.statusCat->setText (tr ("CAT: %1").arg (rig.isEmpty () ? tr ("nessuna radio") : rig));
  if (mk.statusTx) mk.statusTx->setText (tr ("TX delay %1 ms").arg (qRound (m_config.txDelay () * 1000.)));
  if (mk.statusNet)
    mk.statusNet->setText (tr ("PSK Reporter %1 · LoTW %2 utenti")
                           .arg (m_config.spot_to_psk_reporter () ? tr ("attivo") : tr ("spento"))
                           .arg (m_config.lotw_users ().size ()));
  if (mk.statusDoppler) mk.statusDoppler->setText (tr ("Doppler: %1").arg (m_astroWidget ? tr ("finestra Astro aperta") : tr ("—")));
}

void MainWindow::nbmSyncLowerPanel ()
{
  // change_layout () mostra o nasconde lower_panel_widget (vista SWL); i suoi controlli ora
  // stanno nella scheda del bozzetto, che quindi prende il suo posto.
  if (!m_nbmMock || !m_nbmMock->qsoCard) return;
  bool const want = ui->lower_panel_widget->isVisibleTo (this) || !ui->lower_panel_widget->isHidden ();
  m_nbmMock->qsoCard->setVisible (want);
  ui->lower_panel_widget->hide ();
}

void MainWindow::nbmShowMsDisplaySoon ()
{
  // Il display meteor scatter del bozzetto PingMS.dc (ping cliccabili, finestra stretta/doppia,
  // stessa vista per MSK144, MSKMS, FSK441, JTMS, ISCAT, JT6M) arriva con i decoder MS.
  // Intanto si apre il grafico veloce di WSJT-X, che per MSK144 mostra i ping del periodo.
  LOG_INFO ("Apri display MS: grafico veloce (display PingMS in arrivo)");
  on_actionFast_Graph_triggered ();
  statusBar ()->showMessage (tr ("Display MS del bozzetto in arrivo: per ora si apre il grafico veloce"), 8000);
}
