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
#include <QSlider>
#include <QSplitter>
#include <QStackedWidget>
#include <QTabBar>
#include <QTabWidget>
#include <QDateTime>
#include "NbmImport.hpp"
#include <QFileDialog>
#include <memory>
#include <QFileInfo>
#include <QThread>
#include <QSysInfo>
#include <QScreen>
#include <QGuiApplication>
#include <QAudioFormat>
#include <QAudioDeviceInfo>
#include <QSerialPortInfo>
#include <QHostInfo>
#include "logbook/WorkedBefore.hpp"
#include "NbmG7.hpp"
#include "MessageBox.hpp"
#include <QSet>
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QDialogButtonBox>
#include <QDateTimeEdit>
#include <QPainter>
#include <QMessageBox>
#include <QTime>
#include <QIcon>
#include <QStandardPaths>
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
#include "NbmPskHeard.hpp"
#include "NbmStrips.hpp"
#include "NbmTheme.hpp"
#include "Audio/RxGain.hpp"
#include "displaytext.h"
#include <QSettings>

namespace
{
  // Barra di livello dei modi meteor scatter, come in MSHV: orizzontale, riferimento 0 dB al livello
  // di rumore giusto (30 dB sulla scala di WSJT-X). Zona verde -6..+6 dB, gialla oltre, rossa da +15.
  class MsLevelBar final : public QWidget
  {
  public:
    explicit MsLevelBar (QWidget * parent) : QWidget {parent}
    {
      setMinimumSize (240, 30);
      setMaximumWidth (300);
      setMaximumHeight (34);
      setToolTip (QObject::tr ("Receive level in MS modes: adjust Vol RX (or the radio's volume) until the noise sits at 0 dB, with the radio's AGC off"));
    }
    void set (float rel, float peakRel) {m_rel = rel; m_peak = peakRel; update ();}
  protected:
    void paintEvent (QPaintEvent *) override
    {
      QPainter p {this};
      p.setRenderHint (QPainter::Antialiasing);
      QRectF bar {4, 4, width () - 8.0, 12};
      auto x = [&bar] (float db) {return bar.left () + (qBound (-20.f, db, 30.f) + 20.f) / 50.f * bar.width ();};
      p.fillRect (bar, palette ().color (QPalette::Base));
      p.fillRect (QRectF {QPointF {x (-20), bar.top ()}, QPointF {x (-6), bar.bottom ()}}, QColor {0x9a, 0xb8, 0xd8});
      p.fillRect (QRectF {QPointF {x (-6), bar.top ()}, QPointF {x (6), bar.bottom ()}}, QColor {0x3c, 0xc0, 0x5a});
      p.fillRect (QRectF {QPointF {x (6), bar.top ()}, QPointF {x (15), bar.bottom ()}}, QColor {0xe8, 0xc0, 0x30});
      p.fillRect (QRectF {QPointF {x (15), bar.top ()}, QPointF {x (30), bar.bottom ()}}, QColor {0xe0, 0x40, 0x30});
      // livello attuale come cursore nero, picco come trattino
      p.setPen (QPen {Qt::black, 3});
      p.drawLine (QPointF {x (m_rel), bar.top () - 2}, QPointF {x (m_rel), bar.bottom () + 2});
      p.setPen (QPen {Qt::black, 1});
      p.drawLine (QPointF {x (m_peak), bar.top ()}, QPointF {x (m_peak), bar.bottom ()});
      p.setPen (palette ().color (QPalette::WindowText));
      auto f = font (); f.setPointSizeF (f.pointSizeF () * 0.8); p.setFont (f);
      for (int db : {-20, -10, 0, 10, 20, 30})
        {
          p.drawLine (QPointF {x (db), bar.bottom ()}, QPointF {x (db), bar.bottom () + 3});
          p.drawText (QRectF {x (db) - 15, bar.bottom () + 2, 30, 12}, Qt::AlignCenter,
                      db == 0 ? QStringLiteral ("0 dB") : QString::number (db));
        }
    }
  private:
    float m_rel {-20.f};
    float m_peak {-20.f};
  };
}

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
  QPointer<QLabel> errorBanner;
  QPointer<QDialog> moreDlg;
  MsLevelBar * msBar {nullptr};
  QString lastMode;
  QPointer<QSlider> rxGain;
  QPointer<QLabel> rxGainValue;
  bool noAudioWarned {false};
  qint64 monitorSince {0};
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
    c->setToolTip (QObject::tr ("coming in the next versions"));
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

  // bande con l'unita', come nel bozzetto (160 m ... 70 cm, 23 cm, 3 cm)
  {
    QList<QPair<QPushButton *, QString>> const names {
      {ui->pb160, "160 m"}, {ui->pb80, "80 m"}, {ui->pb60, "60 m"}, {ui->pb40, "40 m"}, {ui->pb30, "30 m"},
      {ui->pb20, "20 m"}, {ui->pb17, "17 m"}, {ui->pb15, "15 m"}, {ui->pb12, "12 m"}, {ui->pb10, "10 m"},
      {ui->pb8, "8 m"}, {ui->pb6, "6 m"}, {ui->pb50, "6 m"}, {ui->pb4, "4 m"}, {ui->pb2, "2 m"}, {ui->pb144, "2 m"},
      {ui->pb220, "1,25 m"}, {ui->pb70, "70 cm"}, {ui->pb432, "70 cm"}, {ui->pb902, "33 cm"}, {ui->pb23, "23 cm"},
      {ui->pb13, "13 cm"}, {ui->pb9, "9 cm"}, {ui->pb5G, "6 cm"}, {ui->pb10G, "3 cm"}, {ui->pb24G, "1,25 cm"}};
    for (auto const& n : names) if (n.first) n.first->setText (n.second);
  }
  nbmArrangeMenus ();

  // ---------------------------------------------------------------- corpo: colonna sinistra + colonna destra
  auto * body = new QWidget {ui->centralWidget};
  auto * bodyLayout = new QHBoxLayout {body};
  bodyLayout->setContentsMargins (16, 12, 16, 12);
  bodyLayout->setSpacing (16);
  auto * left = new QWidget {body};
  auto * leftLayout = new QVBoxLayout {left};
  leftLayout->setContentsMargins (0, 0, 0, 0);
  leftLayout->setSpacing (12);

  // riquadro rosso degli errori (scheda audio, porte COM, CAT): resta finche' non si chiude
  {
    auto * err = new QLabel {left};
    err->setObjectName ("nbmErrorBanner");
    err->setWordWrap (true);
    err->setTextFormat (Qt::RichText);
    err->setTextInteractionFlags (Qt::TextBrowserInteraction);
    err->hide ();
    connect (err, &QLabel::linkActivated, err, &QWidget::hide);
    mk.errorBanner = err;
    leftLayout->addWidget (err);
  }

  // pannelli delle decodifiche: testata "Attivita' di banda · colonne" come nel bozzetto
  struct Head {QLabel * title; QLabel * headings; QVBoxLayout * layout; QString right;};
  for (auto const& h : {Head {ui->lh_decodes_title_label, ui->lh_decodes_headings_label, ui->verticalLayout_3,
                             tr ("UTC · dB · DT · Freq · Message")},
                        Head {ui->rh_decodes_title_label, ui->rh_decodes_headings_label, ui->verticalLayout_9,
                             tr ("for me and QSO in progress")}})
    {
      auto * head = new QWidget {h.title->parentWidget ()};
      head->setObjectName ("nbmPanelHead");
      head->setAttribute (Qt::WA_StyledBackground);
      auto * hl = new QHBoxLayout {head};
      hl->setContentsMargins (12, 7, 12, 7);
      h.layout->removeWidget (h.title);
      h.title->setParent (head);
      h.title->setObjectName ("nbmPanelTitle");
      h.title->setProperty ("nbmSectionHead", false);
      h.title->setMaximumWidth (QWIDGETSIZE_MAX);
      h.title->setAlignment (Qt::AlignLeft | Qt::AlignVCenter);
      hl->addWidget (h.title);
      hl->addStretch (1);
      hl->addWidget (label (h.right, "nbmPanelCols", head));
      h.layout->insertWidget (0, head);
      h.headings->hide ();
      h.headings->setMaximumHeight (0);   // WSJT-X la rimostra al cambio modo: resta a zero
      h.layout->setSpacing (0);
    }
  ui->lh_decodes_title_label->setText (tr ("Band activity"));
  mk.rxTitle = ui->rh_decodes_title_label;
  ui->verticalLayout_6->removeWidget (ui->decodes_splitter);
  ui->decodes_splitter->setParent (left);
  ui->decodes_splitter->setHandleWidth (16);
  leftLayout->addWidget (ui->decodes_splitter, 1);
  // opzioni sotto le decodifiche (minuscole, campi JTTY): restano sotto i pannelli, non sopra
  if (auto * opts = detachLayout (ui->verticalLayout_6, ui->horizontalLayout_decodeOptions))
    leftLayout->addLayout (opts);

  // ---------------------------------------------------------------- scheda QSO del bozzetto
  //   [frequenza, profilo, radio, TRV, DX Call/Locatore] | [Tx1..Tx6 in griglia 2x3] | [livello]
  //   [Abilita TX] [Ferma TX] [Monitor] [Decodifica]
  //   riga compatta con gli altri comandi di WSJT-X
  auto * qso = card (left);
  auto * qsoV = new QVBoxLayout {qso};
  qsoV->setContentsMargins (14, 12, 14, 10);
  qsoV->setSpacing (10);
  auto * top = new QHBoxLayout;
  top->setSpacing (18);

  auto * info = new QVBoxLayout;
  info->setSpacing (5);
  detach (ui->labDialFreq);
  ui->labDialFreq->setAlignment (Qt::AlignLeft | Qt::AlignVCenter);
  info->addWidget (ui->labDialFreq);
  info->addWidget (label (tr ("Radio profile"), "nbmMuted", qso));
  mk.profile = new QComboBox {qso};
  mk.profile->setToolTip (tr ("Saved configurations (Configuration menu): choosing one activates it"));
  mk.profile->setMinimumWidth (220);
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
  // DX Call / Locatore: etichette sopra i campi, come nel bozzetto
  ui->DX_Call_Button->setProperty ("nbmFieldLabel", true);
  ui->DX_Call_Button->setFlat (true);
  ui->label_4->setText (tr ("Locator"));
  ui->label_4->setProperty ("nbmFieldLabel", true);
  ui->label_4->setAlignment (Qt::AlignLeft | Qt::AlignVCenter);
  ui->dxCallEntry->setMinimumWidth (120);
  ui->dxGridEntry->setMinimumWidth (90);
  detach (ui->DX_controls_widget);
  info->addWidget (ui->DX_controls_widget);
  info->addStretch (1);
  top->addLayout (info, 0);

  // messaggi Tx1-Tx6 (le altre pagine di WSJT-X, Fox/Hound, JTTY, WSPR, Echo, restano qui)
  detach (ui->controls_stack_widget);
  top->addWidget (ui->controls_stack_widget, 1);
  nbmArrangeTxGrid ();

  // livello di ricezione (strumento) a destra
  if (auto * meter = ui->signal_meter_widget)
    {
      detach (meter);
      meter->setMaximumHeight (150);
      top->addWidget (meter, 0, Qt::AlignTop);
    }
  qsoV->addLayout (top, 1);

  // i quattro pulsanti grandi del bozzetto, poi i volumi RX e TX come in MSHV
  QHBoxLayout * bigRow = nullptr;
  {
    auto * big = new QHBoxLayout;
    big->setSpacing (8);
    ui->autoButton->setText (tr ("Enable TX"));
    ui->stopTxButton->setText (tr ("Halt TX"));
    ui->monitorButton->setText (tr ("Monitor"));
    ui->DecodeButton->setText (tr ("Decode"));
    for (auto * b : {ui->autoButton, ui->stopTxButton, ui->monitorButton, ui->DecodeButton})
      {
        detach (b);
        b->setProperty ("nbmBig", true);
        b->setMinimumWidth (110);
        big->addWidget (b);
      }
    big->addStretch (1);
    bigRow = big;
    qsoV->addLayout (big);
  }

  // finestra "Altri comandi" (menu Vista): tutto cio' che il bozzetto Main non mostra
  {
    mk.moreDlg = new QDialog {this, Qt::Tool};
    mk.moreDlg->setWindowTitle (tr ("More controls"));
    auto * dlgLayout = new QVBoxLayout {mk.moreDlg};
    dlgLayout->setContentsMargins (10, 10, 10, 10);
    auto * more = new QWidget {mk.moreDlg};
    dlgLayout->addWidget (more);
    more->setObjectName ("nbmMoreBar");
    more->setAttribute (Qt::WA_StyledBackground);
    auto * moreV = new QVBoxLayout {more};
    moreV->setContentsMargins (0, 8, 0, 0);
    moreV->setSpacing (6);

    // parametri del modo (Tx even, Hold, Tx/Rx Hz, Report, ...): la colonna di WSJT-X diventa una riga
    m_modeCheckboxRow = nullptr;   // niente piu' cambio automatico di direzione: e' gia' una riga
    if (auto * panel = findChild<QWidget *> ("modeParameterPanel"))
      {
        if (auto * pl = qobject_cast<QBoxLayout *> (panel->layout ()))
          {
            pl->setDirection (QBoxLayout::LeftToRight);
            pl->setSpacing (14);
            for (int i = 0; i < pl->count (); ++i)
              if (auto * sub = qobject_cast<QBoxLayout *> (pl->itemAt (i)->layout ()))
                sub->setDirection (QBoxLayout::LeftToRight);
          }
        if (auto * fp = findChild<QWidget *> ("modeParameterForm"))
          if (auto * g = qobject_cast<QGridLayout *> (fp->layout ()))
            {
              QList<QLayoutItem *> items;
              while (g->count ()) items << g->takeAt (0);
              int col = 0;
              for (auto * it : items) g->addItem (it, 0, col++, 1, 1, Qt::AlignLeft | Qt::AlignVCenter);
              g->setHorizontalSpacing (12);
            }
      }
    // il resto del vecchio riquadro dei controlli (Auto Seq, CQ:, Best S+P, SWL, ...) in fila
    if (auto * g3 = ui->gridLayout_3)
      {
        QList<QLayoutItem *> items;
        while (g3->count ()) items << g3->takeAt (0);
        auto * row = new QHBoxLayout;
        row->setSpacing (14);
        for (auto * it : items)
          {
            if (auto * l = qobject_cast<QBoxLayout *> (it->layout ())) l->setDirection (QBoxLayout::LeftToRight);
            row->addItem (it);
          }
        row->addStretch (1);
        g3->addLayout (row, 0, 0);
      }
    detach (ui->QSO_controls_widget);
    moreV->addWidget (ui->QSO_controls_widget);
    // visibile solo con la pagina dei messaggi standard (non WSPR, Echo, JTTY)
    auto syncQso = [this] (int page) {ui->QSO_controls_widget->setVisible (page == 0);};
    connect (ui->controls_stack_widget, &QStackedWidget::currentChanged, this, syncQso);
    syncQso (ui->controls_stack_widget->currentIndex ());

    auto * row2 = new QHBoxLayout;
    row2->setSpacing (8);
    for (QWidget * w : std::initializer_list<QWidget *> {ui->tuneButton, ui->logQSOButton, ui->stopButton,
                                                        ui->EraseButton, ui->ClrAvgButton, ui->sbEchoAvg})
      {
        detach (w);
        row2->addWidget (w);
      }
    // CQ/73, BP, banda e lettura frequenza in orizzontale
    if (auto * band = ui->band_controls_widget)
      {
        detach (band);
        if (auto * bl = qobject_cast<QBoxLayout *> (band->layout ())) bl->setDirection (QBoxLayout::LeftToRight);
        ui->bandComboBox->setMinimumWidth (110);
        row2->addWidget (band);
      }
    // noise blanker di WSJT-X e menu
    if (auto * misc = detachLayout (ui->gridLayout_5, ui->verticalLayout_11))
      {
        if (auto * bl = qobject_cast<QBoxLayout *> (misc)) bl->setDirection (QBoxLayout::LeftToRight);
        row2->addLayout (misc);
      }
    detach (ui->cbMenus);
    row2->addWidget (ui->cbMenus);
    row2->addStretch (1);

    moreV->addLayout (row2);

    // messaggi standard, ricerca del DX, ora UTC, pagine Fox e salti di banda
    auto * row3 = new QHBoxLayout;
    row3->setSpacing (8);
    row3->addWidget (ui->genStdMsgsPushButton);
    detach (ui->labAz);
    row3->addWidget (ui->labAz);
    if (auto * look = detachLayout (ui->verticalLayout_110, ui->lookup_control_layout)) row3->addLayout (look);
    row3->addStretch (1);
    for (int i = 0; i < ui->tabWidget->count (); ++i)
      {
        auto * pb = new QPushButton {ui->tabWidget->tabText (i), more};
        pb->setCheckable (true);
        connect (pb, &QPushButton::clicked, this, [this, i] {ui->tabWidget->setCurrentIndex (i);});
        connect (ui->tabWidget, &QTabWidget::currentChanged, pb, [pb, i] (int cur) {pb->setChecked (cur == i);});
        pb->setChecked (ui->tabWidget->currentIndex () == i);
        row3->addWidget (pb);
      }
    moreV->addLayout (row3);
    detach (ui->labUTC);
    ui->labUTC->setParent (more);
    moreV->addWidget (ui->labUTC);
    moreV->addStretch (1);

    // apertura dal menu Vista, ricordata tra un avvio e l'altro
    auto * act = new QAction {tr ("More controls…"), this};
    act->setCheckable (true);
    act->setShortcut (QKeySequence {"Ctrl+Shift+A"});
    ui->menuView->insertAction (ui->menuView->actions ().value (0), act);
    connect (act, &QAction::toggled, mk.moreDlg, [this] (bool on) {
        m_nbmMock->moreDlg->setVisible (on);
        m_settings->setValue ("NBM/AltriComandi", on);
      });
    connect (mk.moreDlg, &QDialog::finished, act, [act] {act->setChecked (false);});
    if (m_settings->value ("NBM/AltriComandi", false).toBool ())
      QTimer::singleShot (500, act, [act] {act->setChecked (true);});
  }
  {
    // barra di livello MS (al posto dello strumento di WSJT-X nei modi meteor scatter)
    mk.msBar = new MsLevelBar {qso};
    mk.msBar->hide ();
    bigRow->addWidget (mk.msBar);
    bigRow->addSpacing (14);
    // volume di ricezione (nuovo) e livello di trasmissione (cursore Pwr di WSJT-X), orizzontali
    bigRow->addWidget (label (tr ("Vol RX"), "nbmMuted", qso));
    mk.rxGain = new QSlider {Qt::Horizontal, qso};
    mk.rxGain->setRange (-20, 20);
    mk.rxGain->setPageStep (3);
    mk.rxGain->setFixedWidth (110);
    mk.rxGain->setValue (m_settings->value ("NBM/RxGainDb", 0).toInt ());
    mk.rxGainValue = label ({}, "nbmMuted", qso);
    mk.rxGainValue->setMinimumWidth (44);
    auto applyGain = [this] (int db) {
        nbm::setRxGainDb (db);
        m_nbmMock->rxGainValue->setText (tr ("%1 dB").arg (db > 0 ? QString {"+%1"}.arg (db) : QString::number (db)));
        m_nbmMock->rxGain->setToolTip (tr ("Receive volume: digital gain before decoding (double-click: 0 dB)"));
        m_settings->setValue ("NBM/RxGainDb", db);
      };
    connect (mk.rxGain, &QSlider::valueChanged, this, applyGain);
    connect (mk.rxGain, &QSlider::sliderReleased, this, [this] {
        LOG_INFO ("Volume RX: " << m_nbmMock->rxGain->value () << " dB");
      });
    applyGain (mk.rxGain->value ());
    bigRow->addWidget (mk.rxGain);
    bigRow->addWidget (mk.rxGainValue);

    detach (ui->label);
    detach (ui->outAttenuation);
    ui->label->setText (tr ("Vol TX"));
    ui->label->setObjectName ("nbmMuted");
    ui->outAttenuation->setOrientation (Qt::Horizontal);
    ui->outAttenuation->setFixedWidth (120);
    ui->outAttenuation->setMinimumHeight (0);
    bigRow->addSpacing (10);
    bigRow->addWidget (ui->label);
    bigRow->addWidget (ui->outAttenuation);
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
    l->addWidget (label (tr ("Decode"), "nbmCardTitle", c));
    l->addWidget (soonCheck (tr ("Noise blanker NB2 (with and without)"), c));
    l->addWidget (soonCheck (tr ("Drift recovery ±2 Hz/s (from 144 MHz)"), c));
    l->addWidget (soonCheck (tr ("AP history"), c));
    auto * row = new QHBoxLayout;
    row->addWidget (new QLabel {tr ("Depth"), c}, 1);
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
    auto * cols = label (tr ("#  Freq  Call    Loc   El  Age"), "nbmMuted", c);
    cols->setFont (QFont {"Courier New", font ().pointSize ()});
    l->addWidget (cols);
    l->addWidget (label (tr ("coming in the next versions"), "nbmSoonNote", c));
    asideLayout->addWidget (c);
  }
  {
    auto * c = card (aside);
    auto * l = new QVBoxLayout {c};
    l->setContentsMargins (12, 12, 12, 12);
    l->setSpacing (6);
    l->addWidget (label (tr ("Status"), "nbmCardTitle", c));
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
    l->addWidget (new QLabel {tr ("Legend:"), legend});
    l->addWidget (new QLabel {tr ("● LoTW user"), legend});
    l->addWidget (new QLabel {tr ("d recovered with drift"), legend});
    l->addWidget (new QLabel {tr ("AP2 = a priori"), legend});
    l->addWidget (new QLabel {tr ("# = has copied you (Pile-up)"), legend});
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

  if (!QStandardPaths::isTestModeEnabled () || qEnvironmentVariableIsSet ("NBM_TEST_GUI"))
    nbmApplyDecodeColors (m_settings->value ("NBM/Theme", nbm::defaultThemeName ()).toString ());

  // opzione FT8 Activity del mercoledi' (ft8activity.it) nel menu Strumenti
  {
    m_nbmFt8Activity = new QAction {tr ("Wednesday FT8 Activity"), this};
    m_nbmFt8Activity->setCheckable (true);
    m_nbmFt8Activity->setToolTip (tr ("Worked before only since the start of the evening, no double slot or SMSG, CALL3.TXT check and all updates"));
    ui->menuTools->insertAction (ui->menuTools->actions ().value (0), m_nbmFt8Activity);
    ui->menuTools->insertSeparator (ui->menuTools->actions ().value (1));
    connect (m_nbmFt8Activity, &QAction::triggered, this, [this] (bool on) {nbmSetFt8Activity (on, true);});
    if (m_settings->value ("NBM/Ft8Activity", false).toBool ())
      {
        m_nbmFt8Activity->setChecked (true);
        nbmSetFt8Activity (true, false);
      }
  }

  // importazione dei QSO (File) e popup di primo avvio
  {
    auto * sub = new QMenu {tr ("Import QSOs"), this};
    connect (sub->addAction (tr ("From the QLog database…")), &QAction::triggered, this, [this] {nbmImportQsosDialog (0);});
    connect (sub->addAction (tr ("From the Log4OM 2 database…")), &QAction::triggered, this, [this] {nbmImportQsosDialog (1);});
    connect (sub->addAction (tr ("From an ADIF file…")), &QAction::triggered, this, [this] {nbmImportQsosDialog (2);});
    ui->menuFile->insertMenu (ui->menuFile->actions ().value (1), sub);
    if (!m_settings->value ("NBM/FirstRunDone", false).toBool ()
        && !(QStandardPaths::isTestModeEnabled () && !qEnvironmentVariableIsSet ("NBM_TEST_GUI")))
      QTimer::singleShot (2500, this, &MainWindow::nbmFirstRun);
  }

  // test di collaudo automatici: al primo avvio di ogni versione installata e dal menu Aiuto
  {
    auto * act = new QAction {tr ("Acceptance tests"), this};
    ui->menuHelp->insertAction (ui->menuHelp->actions ().value (0), act);
    connect (act, &QAction::triggered, this, [this] {nbmRunSelfTest (true);});
    if (m_settings->value ("NBM/SelfTestVersion").toString () != QStringLiteral (NBM_VERSION_STR)
        && !(QStandardPaths::isTestModeEnabled () && !qEnvironmentVariableIsSet ("NBM_TEST_GUI")))
      QTimer::singleShot (8000, this, [this] {nbmRunSelfTest (false);});
  }

  // barra di stato di WSJT-X: non e' nel bozzetto, si riaccende da Vista › Barra di stato
  {
    auto * act = new QAction {tr ("Status bar"), this};
    act->setCheckable (true);
    act->setChecked (m_settings->value ("NBM/StatusBar", false).toBool ());
    ui->menuView->addAction (act);
    statusBar ()->setVisible (act->isChecked ());
    connect (act, &QAction::toggled, this, [this] (bool on) {
        statusBar ()->setVisible (on);
        m_settings->setValue ("NBM/StatusBar", on);
      });
  }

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
  // cambio di modo: barra MS o strumento di WSJT-X, avviso AGC entrando nei modi MS
  if (mk.lastMode != m_mode)
    {
      bool const ms = nbmIsMsMode ();
      if (mk.msBar) mk.msBar->setVisible (ms);
      ui->signal_meter_widget->setVisible (!ms);
      bool const changedToMs = ms && !mk.lastMode.isEmpty () && !(mk.lastMode == m_mode);
      bool const lastWasMs = mk.lastMode == "MSK144" || mk.lastMode == "FSK441" || mk.lastMode == "JTMS"
        || mk.lastMode == "ISCAT" || mk.lastMode == "JT6M" || mk.lastMode == "MSKMS";
      if (changedToMs && !lastWasMs && m_settings->value ("NBM/AgcAutoCat", false).toBool ())
        {
          LOG_INFO ("Modo MS " << m_mode.toStdString () << ": AGC spento via CAT (automatico)");
          m_config.transceiver_agc_off ();
        }
      else if (changedToMs && !lastWasMs && !m_settings->value ("NBM/AgcReminderOff", false).toBool ()
          && !(QStandardPaths::isTestModeEnabled () && !qEnvironmentVariableIsSet ("NBM_TEST_GUI")))
        {
          LOG_INFO ("Modo MS " << m_mode.toStdString () << ": promemoria AGC spento");
          auto * box = new QMessageBox {QMessageBox::Information, tr ("Meteor scatter modes: AGC off"),
                                        tr ("In MS modes the radio's AGC must be off: it compresses pings and raises the noise.\n\n"
                                            "NBMODES can turn it off via CAT (Hamlib: IC-7300, IC-9700, IC-7610 and other radios that accept the AGC command), "
                                            "or turn it off on the radio (Icom: AGC → OFF, by holding AGC). "
                                            "Then adjust Vol RX until the noise sits at 0 dB on the bar."),
                                        QMessageBox::Ok, this};
          auto * cat = box->addButton (tr ("Turn AGC off via CAT (also next times)"), QMessageBox::ActionRole);
          auto * dont = new QCheckBox {tr ("Don't show again"), box};
          box->setCheckBox (dont);
          box->setAttribute (Qt::WA_DeleteOnClose);
          connect (box, &QMessageBox::buttonClicked, this, [this, cat] (QAbstractButton * b) {
              if (b != cat) return;
              m_settings->setValue ("NBM/AgcAutoCat", true);
              m_config.transceiver_agc_off ();
            });
          connect (box, &QMessageBox::finished, this, [this, dont] {
              if (dont->isChecked ()) m_settings->setValue ("NBM/AgcReminderOff", true);
            });
          box->show ();
        }
      mk.lastMode = m_mode;
    }
  if (mk.rxTitle)
    {
      // "Rx Frequency" (e traduzioni) diventa "Frequenza RX · 1500 Hz" come nel bozzetto
      auto t = mk.rxTitle->text ();
      auto const base = t.section (QStringLiteral (" · "), 0, 0);
      if (base == tr ("Rx Frequency") || base == QStringLiteral ("Rx Frequency") || base == tr ("RX frequency"))
        mk.rxTitle->setText (tr ("RX frequency · %1 Hz").arg (ui->RxFreqSpinBox->value ()));
    }
  // frequenza e ora nei colori del tema (WSJT-X le disegna gialle su nero)
  {
    auto const theme = m_settings->value ("NBM/Theme", nbm::defaultThemeName ()).toString ();
    auto const fore = nbm::themeColor (theme, "fore");
    if (!fore.isEmpty ())
      {
        auto const css = QStringLiteral ("QLabel {background: transparent; color: %1; font-family: \"Courier New\", \"Liberation Mono\", monospace; font-size: 24pt; font-weight: 700; padding: 0;}"
                                         " QLabel[OOB=\"true\"] {color: #E00000;}").arg (fore);
        if (ui->labDialFreq->styleSheet () != css) ui->labDialFreq->setStyleSheet (css);
        auto const muted = QStringLiteral ("QLabel {background: transparent; color: %1; font-size: 10pt; font-weight: 400;}").arg (nbm::themeColor (theme, "muted"));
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
  if (mk.rigInfo) mk.rigInfo->setText (rig.isEmpty () ? tr ("no radio") : rig);
  auto const offset = m_config.stations () ? m_config.stations ()->offset (dial) : 0;
  if (mk.trvBadge && mk.trvText)
    {
      bool const trv = offset != 0;
      mk.trvBadge->setVisible (trv);
      mk.trvText->setVisible (trv);
      if (trv)
        {
          auto const mhz = QString::number (offset / 1e6, 'f', 6).replace ('.', ',');
          mk.trvText->setText (tr ("RX %1 · TX %1 MHz · at the radio %2")
                               .arg ((offset > 0 ? "+" : "") + mhz)
                               .arg (Radio::pretty_frequency_MHz_string (dial - offset)));
        }
    }
  if (mk.q65Ftol) mk.q65Ftol->setText (tr ("FTOL ±%1 Hz").arg (ui->sbFtol->value ()));
  if (mk.statusCat) mk.statusCat->setText (tr ("CAT: %1").arg (rig.isEmpty () ? tr ("no radio") : rig));
  if (mk.statusTx) mk.statusTx->setText (tr ("TX delay %1 ms").arg (qRound (m_config.txDelay () * 1000.)));
  if (mk.statusNet)
    mk.statusNet->setText (tr ("PSK Reporter %1 · LoTW %2 users")
                           .arg (m_config.spot_to_psk_reporter () ? tr ("on") : tr ("off"))
                           .arg (m_config.lotw_users ().size ()));
  if (mk.statusDoppler) mk.statusDoppler->setText (tr ("Doppler: %1").arg (m_astroWidget ? tr ("Astro window open") : tr ("—")));

  // controllo "nessun audio": in ricezione da piu' di 10 s senza blocchi audio -> riquadro rosso e log
  {
    qint64 const now = QDateTime::currentMSecsSinceEpoch ();
    if (!m_monitoring || m_diskData || m_transmitting) {mk.monitorSince = 0; return;}
    if (!mk.monitorSince) mk.monitorSince = now;
    qint64 const last = qMax (m_nbmLastRxAudioMs, mk.monitorSince);
    if (now - last > 10000)
      {
        if (!mk.noAudioWarned)
          {
            mk.noAudioWarned = true;
            QString const source = m_tci_audio ? tr ("the radio's TCI audio")
              : tr ("sound card «%1»").arg (m_config.audio_input_device ().isNull ()
                                              ? tr ("none chosen") : m_config.audio_input_device ().deviceName ());
            LOG_WARN ("Nessun audio in ricezione da " << (now - last) / 1000 << " s: sorgente "
                      << (m_tci_audio ? "TCI" : "scheda audio") << ", ingresso \""
                      << m_config.audio_input_device ().deviceName ().toStdString () << "\", Vol RX "
                      << (mk.rxGain ? mk.rxGain->value () : 0) << " dB");
            nbmShowError (tr ("No receive audio"),
                          tr ("No audio has arrived from %2 for %1 s. Check the input in Settings › Audio and that the radio or the virtual cable is sending audio.").arg ((now - last) / 1000).arg (source));
          }
      }
    else if (mk.noAudioWarned)
      {
        mk.noAudioWarned = false;
        LOG_INFO ("Audio in ricezione tornato");
        if (mk.errorBanner && mk.errorBanner->text ().contains (tr ("No receive audio"))) mk.errorBanner->hide ();
      }
  }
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
  statusBar ()->showMessage (tr ("MS display from the mockup coming: for now the fast graph opens"), 8000);
}

void MainWindow::nbmShowError (QString const& title, QString const& text)
{
  LOG_ERROR ("Errore mostrato nella finestra principale: " << title.toStdString () << ": " << text.toStdString ());
  if (!m_nbmMock || !m_nbmMock->errorBanner) return;
  auto t = text;
  if (t.size () > 400) t = t.left (400) + QStringLiteral ("…");
  m_nbmMock->errorBanner->setText (QStringLiteral ("%1 %2 · %3 &nbsp;&nbsp;<a href=\"close\">%4</a>")
                                   .arg (QTime::currentTime ().toString ("HH:mm:ss"),
                                         QStringLiteral ("<b>%1</b>").arg (title.toHtmlEscaped ()),
                                         t.toHtmlEscaped ().replace ('\n', "<br>"),
                                         tr ("close")));
  m_nbmMock->errorBanner->show ();
}

void MainWindow::nbmArrangeMenus ()
{
  // Barra dei menu del bozzetto: File, Configurazione, Vista, Decodifica, Strumenti, Aiuto.
  // Salva va dentro File; Modo e Filtri dentro Decodifica (i modi sono anche nella fascia Modo).
  auto * mb = menuBar ();
  if (!mb) return;
  ui->menuFile->setTitle (tr ("&File"));
  ui->menuConfig->setTitle (tr ("&Configuration"));
  ui->menuView->setTitle (tr ("&View"));
  ui->menuDecode->setTitle (tr ("&Decode"));
  ui->menuTools->setTitle (tr ("&Tools"));
  ui->menuHelp->setTitle (tr ("&Help"));

  mb->removeAction (ui->menuSave->menuAction ());
  ui->menuSave->setTitle (tr ("Save"));
  auto const fileActs = ui->menuFile->actions ();
  QAction * before = fileActs.isEmpty () ? nullptr : fileActs.last ();   // prima di Esci
  if (before)
    {
      ui->menuFile->insertMenu (before, ui->menuSave);
      ui->menuFile->insertSeparator (before);
    }
  else
    ui->menuFile->addMenu (ui->menuSave);

  mb->removeAction (ui->menuMode->menuAction ());
  mb->removeAction (ui->menuFilters->menuAction ());
  ui->menuMode->setTitle (tr ("Mode"));
  ui->menuFilters->setTitle (tr ("Filters"));
  auto const decActs = ui->menuDecode->actions ();
  if (!decActs.isEmpty ())
    {
      ui->menuDecode->insertMenu (decActs.first (), ui->menuMode);
      ui->menuDecode->insertMenu (decActs.first (), ui->menuFilters);
      ui->menuDecode->insertSeparator (decActs.first ());
    }
  else
    {
      ui->menuDecode->addMenu (ui->menuMode);
      ui->menuDecode->addMenu (ui->menuFilters);
    }
}

void MainWindow::nbmArrangeTxGrid ()
{
  // la pagina dei messaggi passa dal riquadro dei controlli alla pagina 0 della pila
  ui->horizontalLayout_6->removeWidget (ui->tabWidget);
  ui->horizontalLayout_8->addWidget (ui->tabWidget, 1);
  ui->tabWidget->setTabPosition (QTabWidget::South);
  ui->tabWidget->setDocumentMode (true);
  QStringList const names {tr ("Messages"), tr ("Fox queue"), tr ("Band hopping")};
  for (int i = 0; i < ui->tabWidget->count () && i < names.size (); ++i)
    {
      ui->tabWidget->setTabIcon (i, QIcon {});
      ui->tabWidget->setTabText (i, names[i]);
    }

  // Tx1-Tx6 in griglia 2x3 come nel bozzetto: [prossimo] [Tx n] [messaggio]
  auto * g = ui->gridLayout_6;
  QWidget * const rb[] {ui->txrb1, ui->txrb2, ui->txrb3, ui->txrb4, ui->txrb5, ui->txrb6};
  QWidget * const tb[] {ui->txb1, ui->txb2, ui->txb3, ui->txb4, ui->txb5, ui->txb6};
  QWidget * const tx[] {ui->tx1, ui->tx2, ui->tx3, ui->tx4, ui->tx5, ui->tx6};
  for (int i = 0; i < 6; ++i) {g->removeWidget (rb[i]); g->removeWidget (tb[i]); g->removeWidget (tx[i]);}
  g->removeWidget (ui->genStdMsgsPushButton);
  g->removeWidget (ui->label_5);
  g->removeWidget (ui->label_2);
  ui->label_5->hide ();
  ui->label_2->hide ();
  for (int c = 0; c < 12; ++c) {g->setColumnStretch (c, 0); g->setColumnMinimumWidth (c, 0);}
  for (int r = 0; r < 12; ++r) {g->setRowStretch (r, 0); g->setRowMinimumHeight (r, 0);}
  for (int i = 0; i < 6; ++i)
    {
      int const row = i / 2;
      int const col = (i % 2) * 3;
      rb[i]->setToolTip (tr ("Next message to transmit"));
      tb[i]->setToolTip (tr ("Transmit this message now"));
      g->addWidget (rb[i], row, col);
      g->addWidget (tb[i], row, col + 1);
      g->addWidget (tx[i], row, col + 2);
      tx[i]->setMinimumWidth (150);
    }
  g->setColumnStretch (2, 1);
  g->setColumnStretch (5, 1);
  g->setColumnMinimumWidth (3, 0);
  g->setHorizontalSpacing (6);
  g->setVerticalSpacing (6);
  ui->genStdMsgsPushButton->setText (tr ("Generate standard messages"));
  g->setRowStretch (3, 1);   // il pulsante va nella finestra Altri comandi
  ui->tabWidget->tabBar ()->hide ();   // le pagine si scelgono da Altri comandi
}

void MainWindow::nbmApplyDecodeColors (QString const& theme)
{
  // colori del bozzetto Colori.dc, una volta per tipo di tema: le modifiche fatte poi
  // dall'utente in Impostazioni › Colori restano finche' non si passa da tema chiaro a scuro
  if (nbm::themeStyleSheet (theme).isEmpty ()) return;   // "WSJT-X classico": colori di WSJT-X
  bool const dark = theme == "Notte" || theme == "Nero" || theme == "Scia meteorica";
  QString const want = dark ? QStringLiteral ("scuro-v3") : QStringLiteral ("chiaro-v3");
  if (m_settings->value ("NBM/DecodeColors").toString () == want) return;
  m_config.apply_nbm_decode_colors (dark);
  m_settings->setValue ("NBM/DecodeColors", want);
}

void MainWindow::nbmApplyWorkedStyle ()
{
  auto& st = nbm::workedStyle ();
  auto const theme = m_settings->value ("NBM/Theme", nbm::defaultThemeName ()).toString ();
  bool const dark = theme == "Notte" || theme == "Nero" || theme == "Scia meteorica";
  st.everyLine = m_settings->value ("NBM/ColorEveryLine", true).toBool ();
  st.background = m_settings->value ("NBM/WorkedBackground", true).toBool ();
  st.strike = m_settings->value ("NBM/WorkedStrike", true).toBool ();
  st.underline = !st.strike && m_settings->value ("NBM/WorkedUnderline", false).toBool ();
  st.color = dark ? QColor {0x00, 0xbf, 0x00} : QColor {0x00, 0xff, 0x00};   // JTDX colorWorkedCall(_dark)
  st.pskUnderline = m_settings->value ("NBM/PskUnderline", true).toBool ();
  st.lotwMark = m_settings->value ("NBM/LotwMark", false).toBool ();
  if (m_nbmPsk)
    {
      m_nbmPsk->setMyCall (m_config.my_callsign ());
      m_nbmPsk->setEnabled (st.pskUnderline && !m_config.my_callsign ().isEmpty ());
    }
  LOG_INFO ("Colori: tutte le righe " << st.everyLine << ", gia' lavorato sfondo " << st.background
            << " barrato " << st.strike << " sottolineato " << st.underline);
}

bool MainWindow::nbmIsMsMode () const
{
  return m_mode == "MSK144" || m_mode == "FSK441" || m_mode == "JTMS" || m_mode == "ISCAT"
    || m_mode == "JT6M" || m_mode == "MSKMS";
}

void MainWindow::nbmLevel (float db, float peakDb)
{
  if (!m_nbmMock || !m_nbmMock->msBar || !m_nbmMock->msBar->isVisible ()) return;
  // 0 dB della barra MS = 30 dB della scala di WSJT-X (rumore di fondo consigliato)
  m_nbmMock->msBar->set (db - 30.f, peakDb - 30.f);
}

QString MainWindow::nbmVerifyCall3 () const
{
  // verifica generale di CALL3.TXT con le regole di LIVETROPOVHF: righe NOMINATIVO,LOCATORE,...;
  // nominativo valido, locatore a 4 o 6 caratteri, nessun nominativo ripetuto
  QDir data {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
  QFile f {data.absoluteFilePath ("CALL3.TXT")};
  if (!f.open (QIODevice::ReadOnly | QIODevice::Text)) return tr ("CALL3.TXT not found");
  int lines = 0, entries = 0, badCall = 0, badGrid = 0, dupes = 0, noGrid = 0;
  QSet<QString> seen;
  QRegularExpression const grid {"^[A-R]{2}[0-9]{2}([A-X]{2})?$", QRegularExpression::CaseInsensitiveOption};
  while (!f.atEnd ())
    {
      auto const line = QString::fromLatin1 (f.readLine ()).trimmed ();
      ++lines;
      if (line.isEmpty () || line.startsWith ("//")) continue;
      auto const parts = line.split (',');
      auto const call = parts.value (0).trimmed ().toUpper ();
      auto const loc = parts.value (1).trimmed ();
      ++entries;
      if (!Radio::is_callsign (call)) ++badCall;
      if (loc.isEmpty ()) ++noGrid;
      else if (!grid.match (loc).hasMatch ()) ++badGrid;
      if (seen.contains (call)) ++dupes; else seen.insert (call);
    }
  return tr ("CALL3.TXT: %1 callsigns, %2 invalid callsigns, %3 invalid locators, %4 without locator, %5 duplicates")
    .arg (entries).arg (badCall).arg (badGrid).arg (noGrid).arg (dupes);
}

void MainWindow::nbmSetFt8Activity (bool on, bool ask)
{
  if (on)
    {
      auto cutoff = m_settings->value ("NBM/Ft8ActivityCutoff").toDateTime ();
      if (ask || !cutoff.isValid ())
        {
          QDialog dlg {this};
          dlg.setWindowTitle (tr ("Wednesday FT8 Activity"));
          auto * l = new QVBoxLayout {&dlg};
          l->addWidget (new QLabel {tr ("Start of the evening (UTC): earlier QSOs do not count as worked before.\nThe log is not changed."), &dlg});
          auto * edit = new QDateTimeEdit {&dlg};
          edit->setTimeSpec (Qt::UTC);
          edit->setDisplayFormat ("dd/MM/yyyy HH:mm 'UTC'");
          auto const now = QDateTime::currentDateTimeUtc ();
          edit->setDateTime (cutoff.isValid () && cutoff.date () == now.date () ? cutoff
                             : QDateTime {now.date (), QTime {now.time ().hour (), 0}, Qt::UTC});
          l->addWidget (edit);
          auto * buttons = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg};
          connect (buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
          connect (buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
          l->addWidget (buttons);
          if (dlg.exec () != QDialog::Accepted)
            {
              m_nbmFt8Activity->setChecked (false);
              return;
            }
          cutoff = edit->dateTime ().toUTC ();
          m_settings->setValue ("NBM/Ft8ActivityCutoff", cutoff);
        }
      nbm::setWorkedCutoffUtc (cutoff);
      m_settings->setValue ("NBM/Ft8Activity", true);
      LOG_INFO ("FT8 Activity attiva: annullamento fittizio del log dalle " << cutoff.toString (Qt::ISODate).toStdString ());
      m_logBook.rescan ();
      if (ask)
        {
          // verifica di CALL3.TXT e tutti gli aggiornamenti in fila
          QString const check = nbmVerifyCall3 ();
          LOG_INFO ("FT8 Activity: " << check.toStdString ());
          QStringList summary {tr ("Worked before since %1 UTC").arg (cutoff.toString ("dd/MM HH:mm")), check};
          if (!QStandardPaths::isTestModeEnabled ())
            {
              bool const lotw = m_config.refresh_lotw_if_stale (0);
              summary << (lotw ? tr ("LoTW user list: update started") : tr ("LoTW user list: already up to date"));
              nbmUpdateCall3 (true);   // al termine mostra il proprio riepilogo (fonti, locatori, doppioni)
              summary << tr ("CALL3.TXT: update started (separate summary when it finishes)");
              if (m_nbmG7)
                {
                  m_nbmG7->setEnabled (true);
                  summary << tr ("G7VRD lookup of missing locators: on");
                }
              summary << tr ("Corrections from the cluster: come with the DX cluster window (rc4)");
            }
          summary << tr ("Double slot and SMSG: off (they come with Multi Answer, rc5)");
          for (auto const& line : summary) LOG_INFO ("FT8 Activity: " << line.toStdString ());
          MessageBox::information_message (this, tr ("Wednesday FT8 Activity"), summary.join ('\n'));
        }
    }
  else
    {
      nbm::setWorkedCutoffUtc ({});
      m_settings->setValue ("NBM/Ft8Activity", false);
      LOG_INFO ("FT8 Activity spenta: log completo di nuovo");
      m_logBook.rescan ();
    }
}

void MainWindow::nbmRunSelfTest (bool interactive)
{
  // Ogni riga va nel log verboso con il prefisso COLLAUDO: e' quello che IC8TEM e i collaboratori
  // mandano per le correzioni. Niente viene modificato: solo letture e prove.
  struct Result {int ok {0}; int warn {0}; QStringList problems;};
  auto res = std::make_shared<Result> ();
  auto ok = [res] (QString const& what) {++res->ok; LOG_INFO ("COLLAUDO OK: " << what.toStdString ());};
  auto warn = [res] (QString const& what) {++res->warn; res->problems << what; LOG_WARN ("COLLAUDO AVVISO: " << what.toStdString ());};

  LOG_INFO ("COLLAUDO inizio - NBMODES-IC8TEM " NBM_VERSION_STR " su " << QSysInfo::prettyProductName ().toStdString ()
            << " (" << QSysInfo::currentCpuArchitecture ().toStdString () << "), Qt " << qVersion ()
            << ", " << QThread::idealThreadCount () << " thread");
  for (auto * scr : QGuiApplication::screens ())
    LOG_INFO ("COLLAUDO schermo " << scr->name ().toStdString () << " " << scr->geometry ().width () << "x"
              << scr->geometry ().height () << " scala " << scr->devicePixelRatio ());

  // cartelle
  QStringList dirs;
  for (auto loc : {QStandardPaths::AppLocalDataLocation, QStandardPaths::DataLocation, QStandardPaths::TempLocation})
    {
      auto const path = QStandardPaths::writableLocation (loc);
      if (dirs.contains (path)) continue;
      dirs << path;
      QDir d {path};
      QFile probe {d.absoluteFilePath (".nbm-collaudo")};
      if (d.exists () && probe.open (QIODevice::WriteOnly)) {probe.close (); probe.remove (); ok (tr ("writable folder %1").arg (d.absolutePath ()));}
      else warn (tr ("folder not writable %1").arg (d.absolutePath ()));
    }
  {
    QDir data {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
    if (QFile::exists (data.absoluteFilePath ("CALL3.TXT"))) ok (nbmVerifyCall3 ());
    else warn (tr ("CALL3.TXT missing (download it with Tools › updates)"));
  }

  // decoder
  {
    QDir app {QCoreApplication::applicationDirPath ()};
    auto const dec = app.absoluteFilePath (QStringLiteral (NBM_DECODER_EXE)
#ifdef Q_OS_WIN
                                           ".exe"
#endif
                                           );
    if (QFileInfo {dec}.isExecutable ()) ok (tr ("decoder present: %1").arg (QDir::toNativeSeparators (dec)));
    else warn (tr ("decoder not found or not executable: %1").arg (QDir::toNativeSeparators (dec)));
  }

  // audio
  {
    auto check = [&] (QAudio::Mode mode, QAudioDeviceInfo const& dev, char const * what) {
        QString const name = QString::fromLatin1 (what);
        if (m_config.is_tci () && ((mode == QAudio::AudioInput && m_config.tci_audio ())
                                   || (mode == QAudio::AudioOutput && m_config.tci_tx_audio ())))
          {
            ok (tr ("%1: TCI audio").arg (name));
            return;
          }
        if (dev.isNull ()) {warn (tr ("%1: no sound card chosen").arg (name)); return;}
        QAudioFormat f;
        f.setChannelCount (1); f.setCodec ("audio/pcm"); f.setSampleRate (48000);
        f.setSampleSize (16); f.setSampleType (QAudioFormat::SignedInt);
        f.setByteOrder (QAudioFormat::Endian (QSysInfo::ByteOrder));
        bool present = false;
        for (auto const& d : QAudioDeviceInfo::availableDevices (mode)) present = present || d.deviceName () == dev.deviceName ();
        if (!present) warn (tr ("%1: «%2» is not connected").arg (name, dev.deviceName ()));
        else if (!dev.isFormatSupported (f)) warn (tr ("%1: «%2» does not accept 48 kHz 16 bit").arg (name, dev.deviceName ()));
        else ok (tr ("%1: «%2» 48 kHz 16 bit").arg (name, dev.deviceName ()));
      };
    check (QAudio::AudioInput, m_config.audio_input_device (), "ingresso audio");
    check (QAudio::AudioOutput, m_config.audio_output_device (), "uscita audio");
    LOG_INFO ("COLLAUDO dispositivi di ingresso: " << QAudioDeviceInfo::availableDevices (QAudio::AudioInput).size ()
              << ", di uscita: " << QAudioDeviceInfo::availableDevices (QAudio::AudioOutput).size ());
  }

  // radio e porte
  {
    QStringList ports;
    for (auto const& p : QSerialPortInfo::availablePorts ()) ports << p.portName () + " (" + p.description () + ")";
    LOG_INFO ("COLLAUDO porte seriali: " << ports.join (", ").toStdString ());
    auto const rig = m_config.rig_name ();
    if (rig.isEmpty () || rig == "None") warn (tr ("no radio chosen (CAT)"));
    else ok (tr ("radio: %1").arg (rig));
  }

  // rete: risoluzione dei nomi dei servizi usati
  auto pending = std::make_shared<int> (0);
  auto finish = [this, res, interactive] {
      QString const line = tr ("Acceptance tests: %1 OK, %2 warnings").arg (res->ok).arg (res->warn);
      LOG_INFO ("COLLAUDO fine - " << line.toStdString ());
      m_settings->setValue ("NBM/SelfTestVersion", QStringLiteral (NBM_VERSION_STR));
      if (res->warn) nbmShowError (tr ("Acceptance tests"), line + "\n" + res->problems.join ("\n"));
      if (interactive)
        MessageBox::information_message (this, tr ("Acceptance tests"),
                                         line + (res->problems.isEmpty () ? QString {} : "\n\n" + res->problems.join ("\n"))
                                         + tr ("\n\nDetails are in the verbose log (COLLAUDO lines)."));
    };
  for (auto const& host : {QStringLiteral ("lotw.arrl.org"), QStringLiteral ("report.pskreporter.info"),
                           QStringLiteral ("www.country-files.com")})
    {
      ++*pending;
      QHostInfo::lookupHost (host, this, [=] (QHostInfo const& info) {
          if (info.error () == QHostInfo::NoError) ok (tr ("network: %1 reachable").arg (host));
          else warn (tr ("network: %1 not resolved (%2)").arg (host, info.errorString ()));
          if (--*pending == 0) finish ();
        });
    }
}

void MainWindow::nbmImportQsosDialog (int kind)
{
  QString path;
  if (kind == 0)
    path = QFileDialog::getOpenFileName (this, tr ("QLog database"), nbm::defaultQLogDatabase (),
                                         tr ("SQLite database (*.db *.sqlite);;All files (*)"));
  else if (kind == 1)
    path = QFileDialog::getOpenFileName (this, tr ("Log4OM 2 database"), QDir::homePath (),
                                         tr ("Log4OM database (*.SQLite *.sqlite *.db);;All files (*)"));
  else
    path = QFileDialog::getOpenFileName (this, tr ("ADIF file"), QDir::homePath (),
                                         tr ("ADIF (*.adi *.adif);;All files (*)"));
  if (path.isEmpty ()) return;
  auto const k = kind == 0 ? nbm::ImportKind::QLog : kind == 1 ? nbm::ImportKind::Log4OM : nbm::ImportKind::Adif;
  QGuiApplication::setOverrideCursor (Qt::WaitCursor);
  auto const r = nbm::importQsos (k, path, m_config.adif_log_file_path ());
  QGuiApplication::restoreOverrideCursor ();
  if (!r.error.isEmpty ())
    {
      nbmShowError (tr ("QSO import"), r.error);
      MessageBox::warning_message (this, tr ("QSO import"), tr ("Import failed:\n%1").arg (r.error));
      return;
    }
  m_logBook.rescan ();
  MessageBox::information_message (this, tr ("QSO import"),
                                   tr ("From %1\n\nQSOs read: %2\nimported into the NBMODES log: %3\nskipped (no callsign or date): %4\n\nThe source was opened read-only.")
                                   .arg (r.source).arg (r.read).arg (r.written).arg (r.skipped));
}

void MainWindow::nbmFirstRun ()
{
  // primo avvio: il log parte vuoto; si offre l'importazione, si porta alle impostazioni,
  // si ricorda la scheda audio se manca
  LOG_INFO ("Primo avvio: popup di benvenuto");
  QDialog dlg {this};
  dlg.setWindowTitle (tr ("Welcome to NBMODES-IC8TEM"));
  auto * l = new QVBoxLayout {&dlg};
  auto * text = new QLabel {tr ("The NBMODES log starts empty. You can import QSOs from your station log (the database is only read, never changed), so \"worked before\" and the decode colours are right from the start."), &dlg};
  text->setWordWrap (true);
  l->addWidget (text);
  auto * importRow = new QHBoxLayout;
  auto * bQLog = new QPushButton {tr ("Import from QLog"), &dlg};
  auto * bL4 = new QPushButton {tr ("Import from Log4OM"), &dlg};
  auto * bAdif = new QPushButton {tr ("Import from ADIF file"), &dlg};
  for (auto * b : {bQLog, bL4, bAdif}) importRow->addWidget (b);
  l->addLayout (importRow);
  connect (bQLog, &QPushButton::clicked, this, [this] {nbmImportQsosDialog (0);});
  connect (bL4, &QPushButton::clicked, this, [this] {nbmImportQsosDialog (1);});
  connect (bAdif, &QPushButton::clicked, this, [this] {nbmImportQsosDialog (2);});

  bool const noAudio = m_config.audio_input_device ().isNull () && !(m_config.is_tci () && m_config.tci_audio ());
  if (noAudio)
    {
      auto * warn = new QLabel {tr ("⚠ No input sound card has been chosen: without audio nothing is decoded. Choose it in Settings › Audio (or use the radio's TCI audio)."), &dlg};
      warn->setWordWrap (true);
      warn->setObjectName ("nbmErrorBanner");
      l->addWidget (warn);
    }
  auto * settingsText = new QLabel {tr ("Then complete the general settings: callsign, locator, radio (CAT) and audio."), &dlg};
  settingsText->setWordWrap (true);
  l->addWidget (settingsText);
  auto * buttons = new QDialogButtonBox {&dlg};
  auto * bSettings = buttons->addButton (tr ("Open settings"), QDialogButtonBox::AcceptRole);
  buttons->addButton (tr ("Later"), QDialogButtonBox::RejectRole);
  connect (buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
  connect (buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
  l->addWidget (buttons);
  Q_UNUSED (bSettings);
  dlg.resize (560, dlg.sizeHint ().height ());
  bool const openSettings = dlg.exec () == QDialog::Accepted;
  m_settings->setValue ("NBM/FirstRunDone", true);
  if (openSettings) QTimer::singleShot (0, ui->actionSettings, &QAction::trigger);
}
