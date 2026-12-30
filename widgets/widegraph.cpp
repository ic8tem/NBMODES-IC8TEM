#include "widegraph.h"
#include <QLabel>
#include <QFile>
#include <QHBoxLayout>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QCheckBox>
#include <QGridLayout>
#include <QAction>
#include <QActionGroup>
#include <QMenu>
#include <QResizeEvent>
#include <QShowEvent>
#include <QTimer>
#include <QScopedValueRollback>
#include <functional>
#include <vector>

#include <algorithm>
#include <QApplication>
#include <QSettings>
#include <QDateTime>
#include <QKeyEvent>
#include <QTranslator>
#include <math.h>
#include "ui_widegraph.h"
#include "commons.h"
#include "Configuration.hpp"
#include "MessageBox.hpp"
#include "SettingsGroup.hpp"
#include "PerformanceTrace.hpp"
#include "widgets/NbmFlowLayout.hpp"
#include "Logger.hpp"
#include "Decoder/decodedtext.h"   // voce 737
#include "moc_widegraph.cpp"

namespace
{
  QString const user_defined_palette_id {QStringLiteral ("User Defined")};

  bool is_legacy_user_palette (QString const& name)
  {
    QDir const translations {":/Translations"};
    for (auto const& catalog : translations.entryList ({"wsjtx_*.qm"}, QDir::Files))
      {
        QTranslator translator;
        if (translator.load (catalog, translations.path ()))
          {
            auto const label = translator.translate ("WideGraph", "User Defined");
            if (!label.isEmpty () && label == name) return true;
          }
      }
    return false;
  }

  // IC8TEM-Claude (22/12, voce 657): i pezzi della testata si allargano anche senza un resizeEvent (tema, uscita dai caratteri
  // piccoli della Vista 1024). Con «Linee e ora» la riga e' quasi piena: «Finestra principale» andava a capo, fuori dalla testata
  struct HeaderWatch final : QObject
  {
    HeaderWatch (QWidget * head, std::function<void ()> const& fit) : QObject {head}, fit_ {fit} {head->installEventFilter (this);}
    bool eventFilter (QObject * o, QEvent * e) override
    {
      if (e->type () == QEvent::LayoutRequest)
        {
          auto * pieces = static_cast<QWidget *> (o)->layout ();
          if (pieces->sizeHint () != last_) {fit_ (); last_ = pieces->sizeHint ();}
        }
      return QObject::eventFilter (o, e);
    }
    std::function<void ()> fit_;
    QSize last_;
  };
}

WideGraph::WideGraph(QSettings * settings, QWidget *parent) :
  QDialog(parent),
  ui(new Ui::WideGraph),
  m_settings (settings),
  m_palettes_path {":/Palettes"},
  m_tr0 {0.0},
  m_n {0},
  m_bHaveTransmitted {false}
{
  PerformanceTrace::Phase construction {"widegraph.construct"};
  ui->setupUi(this);
  {
    // NBMODES-IC8TEM: come nel bozzetto Spettro.dc, i comandi del mouse sotto lo spettro
    auto * hint = new QLabel {tr ("Click: RX frequency&nbsp;&nbsp;&nbsp;&nbsp;<b>Right-click: TX DF</b>&nbsp;&nbsp;&nbsp;&nbsp;Ctrl+click: RX and TX&nbsp;&nbsp;&nbsp;&nbsp;"
                                  "Double-click: decode there (Deep)&nbsp;&nbsp;&nbsp;&nbsp;MSK144/MS: DF tolerance at maximum, centred at mid band"), this};
    hint->setObjectName ("nbmSpectrumHint");
    hint->setTextFormat (Qt::RichText);
    hint->setWordWrap (true);
    hint->setContentsMargins (16, 4, 16, 8);
    ui->verticalLayout->addWidget (hint);
    m_nbmHint = hint;

    // G2: testata del bozzetto Spettro (titolo, tavolozza, velocita', finestra principale)
    auto * head = new QWidget {this};
    head->setObjectName ("nbmHeader");
    head->setAttribute (Qt::WA_StyledBackground);
    auto * hl = new nbm::FlowLayout {head, 8, 2};   // voce 426: a capo, non piu' una riga sola
    // spaziature gia' strette: nbmMshvTighten (spettro dentro la finestra) non le puo' ridurre in questo layout
    hl->setContentsMargins (16, 8, 16, 8);
    head->setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Maximum);
    auto * title = new QLabel {tr ("Spectrum"), head};
    title->setObjectName ("nbmHeaderTitleSmall");
    auto * sub = new QLabel {tr ("separate window · moves to a second monitor · position saved"), head};
    sub->setObjectName ("nbmSubtitle");
    hl->addWidget (title);
    m_nbmTitle = title;
    hl->addWidget (sub);
    m_nbmSub = sub;
    m_nbmPaletteHost = hl;
    m_nbmSpeed = new QSlider {Qt::Horizontal, head};
    m_nbmSpeed->setRange (1, 10);
    m_nbmSpeed->setFixedWidth (130);
    auto * main = new QPushButton {tr ("Main window"), head};
    main->hide ();   // entra nella testata dopo tavolozza e cursori
    connect (main, &QPushButton::clicked, this, &WideGraph::nbmShowMain);
    m_nbmMainBtn = main;
    ui->verticalLayout->insertWidget (0, head);
    ui->verticalLayout->setContentsMargins (0, 0, 0, 0);
  }

  setWindowTitle (QApplication::applicationName () + " - " + tr ("Spectrum"));
  setWindowFlags (Qt::WindowCloseButtonHint | Qt::WindowMinimizeButtonHint);
  setMaximumWidth (MAX_SCREENSIZE);
  setMaximumHeight (880);

  ui->widePlot->setCursor(Qt::CrossCursor);
  ui->widePlot->setMaximumHeight(800);
  ui->widePlot->setCurrent(false);
  ui->cbControls->setCursor(Qt::ArrowCursor);
  ui->cbBars->setCursor(Qt::ArrowCursor);

  connect (ui->widePlot, &CPlotter::nbmMarkClicked, this, &WideGraph::nbmMarkClicked);
  connect(ui->widePlot, SIGNAL(freezeDecode1(int)),this,
          SLOT(wideFreezeDecode(int)));

  connect(ui->widePlot, SIGNAL(setFreq1(int,int)),this,
          SLOT(setFreq2(int,int)));

  connect (ui->widePlot, &CPlotter::jttyDecodeAgainAtSample,
           this, &WideGraph::jttyDecodeAgainAtSample);
  // IC8TEM-Claude (20/12, voce 544): da WSJT-X 0d7be09 (clic su un'etichetta -> DX Call, casella «Tx on call»)
  connect (ui->widePlot, &CPlotter::jttyCallClicked, this, [this] (QString const& call, int frequency) {
      emit jttyCallClicked (call, frequency, ui->cbCallTx->isChecked ());
    });
  connect (ui->widePlot, &CPlotter::nbmCallActivated, this, &WideGraph::nbmCallActivated);   // voce 737

  // IC8TEM-Claude (20/12, voce 544): da WSJT-X 95d42a3 (callsign labels sul Wide Graph)
  // labels expire on their own, whether or not anything new is decoded
  auto * callTimer = new QTimer {this};
  callTimer->setInterval (1000);
  connect (callTimer, &QTimer::timeout, this, &WideGraph::refreshJttyCalls);
  callTimer->start ();

  {
    //Restore user's settings
    SettingsGroup g {m_settings, "WideGraph"};
    restoreGeometry (m_settings->value ("geometry", saveGeometry ()).toByteArray ());
    ui->widePlot->setPlotZero(m_settings->value("PlotZero", 0).toInt());
    ui->widePlot->setPlotGain(m_settings->value("PlotGain", 0).toInt());
    ui->widePlot->setPlot2dGain(m_settings->value("Plot2dGain", 0).toInt());
    ui->widePlot->setPlot2dZero(m_settings->value("Plot2dZero", 0).toInt());
    ui->zeroSlider->setValue(ui->widePlot->plotZero());
    ui->gainSlider->setValue(ui->widePlot->plotGain());
    ui->gain2dSlider->setValue(ui->widePlot->plot2dGain());
    ui->zero2dSlider->setValue(ui->widePlot->plot2dZero());
    m_timestamp = 1; int itstamp=m_settings->value("Timestamp",1).toInt();
    QString ststamp=m_settings->value("Timestamp","1").toString();
    if(ststamp == "0" || ststamp == "1" || ststamp == "2") m_timestamp = itstamp;
    ui->timestampComboBox->setCurrentIndex(m_timestamp); ui->widePlot->setTimestamp(m_timestamp);
    m_bars=m_settings->value("Bars",true).toBool();
    ui->cbBars->setChecked(m_bars);
    ui->widePlot->setBars(m_bars);
    m_barsOnTop = m_settings->value ("BarsOnTop", false).toBool ();   // IC8TEM-Claude (22/12, voce 657)
    ui->widePlot->setBarsOnTop (m_barsOnTop);
    m_scaleOnTop = m_settings->value ("ScaleOnTop", false).toBool ();   // voce 811: in basso di serie
    ui->widePlot->setScaleOnTop (m_scaleOnTop);
    m_nbmDecodeCallsOn = m_settings->value ("DecodeCalls", false).toBool ();   // voce 737: spente di serie
    ui->widePlot->setNbmDecodeCalls (m_nbmDecodeCallsOn);
    m_freq=m_settings->value("Freq",true).toBool();
    ui->cbFreq->setChecked(m_freq);
    // IC8TEM-Claude (20/12, voce 544): da WSJT-X 0d7be09 (casella «Tx on call», spenta di serie)
    ui->cbCallTx->setChecked (m_settings->value ("CallClickSetsTx", false).toBool ());
    ui->widePlot->showFreq(m_freq);
    // IC8TEM-Claude (17/12, voce 463, IC8TEM: «lo voglio che si restringa anche a 3000 Hz»): di serie la casella
    // diceva 5 Bins/Pixel e la cascata ne usava 4 (piu' sotto): con la casella sbagliata il conto dei pixel per
    // 3000 Hz non tornava. Ora 4 in tutti e due
    int n = m_settings->value("BinsPerPixel",4).toInt();
    m_bFlatten=false;   // NBMODES-IC8TEM (richiesta IC8TEM 29/11): mai lo spettro appiattito
    m_bScale=m_settings->value("Scale",false).toBool();   // voce 426: spenta di serie
    m_bRef=m_settings->value("UseRef",false).toBool();
    ui->cbFlatten->setChecked(m_bFlatten);
    ui->widePlot->setFlatten(m_bFlatten,m_bRef);
    ui->cbRef->setChecked(m_bRef);
    ui->widePlot->setBreadth(m_settings->value("PlotWidth",1000).toInt());
    ui->bppSpinBox->setValue(n);
    m_nsmo=m_settings->value("SmoothYellow",1).toInt();
    ui->smoSpinBox->setValue(m_nsmo);
    m_Percent2DScreen=m_settings->value("Percent2D",30).toInt();
    m_waterfallAvg = m_settings->value("WaterfallAvg",2).toInt();
    ui->waterfallAvgSpinBox->setValue(m_waterfallAvg);
    ui->widePlot->setWaterfallAvg(m_waterfallAvg);
    ui->widePlot->setCurrent(m_settings->value("Current",false).toBool());
    ui->widePlot->setCumulative(m_settings->value("Cumulative",true).toBool());
    ui->widePlot->setLinearAvg(m_settings->value("LinearAvg",false).toBool());
    ui->widePlot->setReference(m_settings->value("Reference",false).toBool());
    ui->widePlot->setQ65_Sync(m_settings->value("Q65_Sync",false).toBool());
    ui->widePlot->setTotalPower(m_settings->value("TotalPower",false).toBool());
    if(ui->widePlot->current()) ui->spec2dComboBox->setCurrentIndex(0);
    if(ui->widePlot->cumulative()) ui->spec2dComboBox->setCurrentIndex(1);
    if(ui->widePlot->linearAvg()) ui->spec2dComboBox->setCurrentIndex(2);
    if(ui->widePlot->Reference()) ui->spec2dComboBox->setCurrentIndex(3);
    if(ui->widePlot->Q65_Sync()) ui->spec2dComboBox->setCurrentIndex(4);
    if(ui->widePlot->TotalPower()) ui->spec2dComboBox->setCurrentIndex(5);
    // IC8TEM-Claude (17/12, voce 483, IU8MHG; IC8TEM: «dobbiamo avere di base la partenza di uno spettro audio che sia
    // 0-3000hz»): alla prima apertura in assoluto (Bins/Pixel mai salvati) si sceglie la scala per 0-3000 Hz
    m_nbmAutoBpp = !m_settings->contains ("BinsPerPixel");
    int nbpp=m_settings->value("BinsPerPixel",4).toInt();
    ui->widePlot->setBinsPerPixel(nbpp);
    ui->sbPercent2dPlot->setValue(m_Percent2DScreen);
    ui->widePlot->setStartFreq(m_settings->value("StartFreq",0).toInt());
    ui->fStartSpinBox->setValue(ui->widePlot->startFreq());
    m_waterfallPalette=m_settings->value("WaterfallPalette","Blu_notte").toString();
    // NBMODES: Blu notte e' la tavolozza predefinita del bozzetto; se manca si torna a Default
    if (m_waterfallPalette == "Blu_notte" && !QFile::exists (m_palettes_path.absoluteFilePath ("Blu_notte.pal")))
      m_waterfallPalette = "Default";
    m_userPalette = WFPalette {m_settings->value("UserPalette").value<WFPalette::Colours> ()};
    m_fMinPerBand = m_settings->value ("FminPerBand").toHash ();
    ui->controls_widget->setVisible(!m_settings->value("HideControls",false).toBool());
    ui->cbControls->setChecked(!m_settings->value("HideControls",false).toBool());
  }

  for (QString const& file:
         m_palettes_path.entryList(QDir::NoDotAndDotDot |
                                   QDir::System | QDir::Hidden |
                                   QDir::AllDirs | QDir::Files,
                                   QDir::DirsFirst)) {
    QString t=file.mid(0,file.length()-4);
    ui->paletteComboBox->addItem(QString {t}.replace (QLatin1Char {'_'}, QLatin1Char {' '}), t);
  }
  ui->paletteComboBox->addItem (tr ("User Defined"), user_defined_palette_id);
  auto index = ui->paletteComboBox->findData (m_waterfallPalette);
  if (index < 0 && (m_waterfallPalette == tr ("User Defined")
                    || is_legacy_user_palette (m_waterfallPalette)))
    {
      // Legacy settings can identify the custom palette by any bundled translation.
      m_waterfallPalette = user_defined_palette_id;
      index = ui->paletteComboBox->findData (m_waterfallPalette);
    }
  if (index >= 0) ui->paletteComboBox->setCurrentIndex (index);
  readPalette ();
  if (m_nbmPaletteHost)
    {
      // tavolozza e velocita' nella testata del bozzetto; i comandi di WSJT-X restano nascosti
      // (si riaprono da Vista › Comandi dello spettro nella finestra principale)
      // ogni scritta resta col suo comando anche quando si va a capo
      auto * head = m_nbmSpeed->parentWidget ();
      auto group = [this, head] (QString const& text, QWidget * control) {
          auto * box = new QWidget {head};
          auto * row = new QHBoxLayout {box};
          row->setContentsMargins (0, 0, 0, 0);
          row->setSpacing (6);
          auto * label = new QLabel {text, box};
          row->addWidget (label);
          row->addWidget (control);
          m_nbmPaletteHost->addWidget (box);
          return label;
        };
      group (tr ("Palette"), ui->paletteComboBox);
      group (tr ("Speed"), m_nbmSpeed);
      m_nbmSpeed->setValue (11 - std::max (1, std::min (10, ui->waterfallAvgSpinBox->value ())));
      connect (m_nbmSpeed, &QSlider::valueChanged, this, [this] (int v) {ui->waterfallAvgSpinBox->setValue (11 - v);});
      connect (ui->waterfallAvgSpinBox, QOverload<int>::of (&QSpinBox::valueChanged), m_nbmSpeed, [this] (int v) {
          QSignalBlocker b {m_nbmSpeed};
          m_nbmSpeed->setValue (11 - std::max (1, std::min (10, v)));
        });
      // colorazione del waterfall sempre a portata di mano: guadagno e zero nella testata
      // voce 426: il numero accanto alla scritta, come in JTDX («Gain 12»)
      auto numbered = [] (QLabel * label, QString const& name, QSlider * slider) {
          auto show = [label, name] (int v) {label->setText (name + QLatin1Char {' '} + QString::number (v));};
          label->setMinimumWidth (label->fontMetrics ().horizontalAdvance (name + QStringLiteral (" -50")));
          show (slider->value ());
          QObject::connect (slider, &QSlider::valueChanged, label, show);
        };
      for (auto pair : {std::make_pair (tr ("Gain"), ui->gainSlider), std::make_pair (tr ("Zero"), ui->zeroSlider)})
        {
          auto * slider = pair.second;
          slider->setOrientation (Qt::Horizontal);
          slider->setFixedWidth (110);
          numbered (group (pair.first, slider), pair.first, slider);
        }
      // IC8TEM-Claude (17/12, voce 483, IC8TEM: «iu8mhg gianni non riesce a scendere di frequenza audio sotto i 500hz»):
      // Gianni aveva importato StartFreq=500 dal suo WSJT-X.ini (verboso, 16/12 19:40) e la casella «Inizio» stava
      // fra i comandi nascosti. Ora e' nella testata, sempre in vista: si scende fino a 0 Hz
      {
        ui->verticalLayout_4->removeWidget (ui->fStartSpinBox);
        auto * box = new QWidget {head};
        box->setObjectName (QStringLiteral ("nbmStartBox"));
        auto * row = new QHBoxLayout {box};
        row->setContentsMargins (0, 0, 0, 0);
        ui->fStartSpinBox->setMinimum (0);
        row->addWidget (ui->fStartSpinBox);   // la scritta «Inizio» e' gia' dentro la casella, come in WSJT-X
        m_nbmPaletteHost->addWidget (box);
      }
      // i cursori dello spettro restano nei comandi, col loro numero
      for (auto pair : {std::make_pair (ui->verticalLayout_8, std::make_pair (tr ("Gain"), ui->gain2dSlider)),
                        std::make_pair (ui->verticalLayout_9, std::make_pair (tr ("Zero"), ui->zero2dSlider))})
        {
          auto * slider = pair.second.second;
          auto * label = new QLabel;
          pair.first->insertWidget (0, label);
          slider->setMinimumWidth (60);
          slider->setMaximumWidth (130);
          numbered (label, pair.second.first, slider);
        }
      ui->cbFlatten->setChecked (false);
      ui->cbFlatten->hide ();
      // voce 426: `Scale' al posto di Flatten, dove l'ha JTDX
      m_nbmScale = new QCheckBox {tr ("Scale")};
      m_nbmScale->setToolTip (tr ("Scale spectrum by median value."));
      m_nbmScale->setChecked (m_bScale);
      connect (m_nbmScale, &QCheckBox::toggled, this, [this] (bool b) {m_bScale = b;});
      ui->horizontalLayout_3->insertWidget (0, m_nbmScale);

      // voce 426: le colonne della griglia di WSJT-X diventano blocchi che vanno a capo
      ui->adjust_palette_push_button->setMaximumWidth (QWIDGETSIZE_MAX);   // «Regola...» intera
      auto * grid = ui->controls_widget->layout ();
      QList<QLayout *> const blocks {ui->verticalLayout_2, ui->verticalLayout_3, ui->verticalLayout_4,
          ui->verticalLayout_6, ui->verticalLayout_7, ui->verticalLayout_8, ui->verticalLayout_9, ui->verticalLayout_10};
      QList<QWidget *> boxes;
      for (auto * block : blocks)
        {
          grid->removeItem (block);
          auto * box = new QWidget {ui->controls_widget};
          block->setContentsMargins (0, 0, 0, 0);
          box->setLayout (block);
          boxes << box;
        }
      ui->line->hide ();
      ui->line_2->hide ();
      delete grid;
      auto * flow = new nbm::FlowLayout {ui->controls_widget, 10, 2};
      flow->setContentsMargins (8, 2, 8, 2);
      for (auto * box : boxes) flow->addWidget (box);

      // voce 426: la casella «Comandi» sta sempre nella testata, come «Controls» di JTDX
      bool const controls = m_settings->value ("NBM/SpectrumControls", false).toBool ();
      ui->cbControls->setParent (head);
      ui->cbControls->setMaximumWidth (QWIDGETSIZE_MAX);
      ui->cbControls->setChecked (controls);
      // la scritta e' un'etichetta: prende il colore della barra scura come le altre
      group (tr ("Controls"), ui->cbControls);
      ui->cbControls->show ();
      ui->controls_widget->setVisible (controls);
      nbmBuildLook (head);   // voce 657
      m_nbmPaletteHost->addWidget (m_nbmMainBtn);
      m_nbmMainBtn->show ();
      m_nbmControlsReady = true;
      nbmFitHeader (width ());
      new HeaderWatch {head, [this] {nbmFitHeader (this->width ());}};   // voce 657
    }
}

// IC8TEM-Claude (22/12, voce 657). Felipe CE3SX: «Don't like green and red lines. Only on top please» e «Can I move hour band to
// the right side?» (si poteva gia', ma dai comandi dello spettro, che di serie sono nascosti). IC8TEM: «for letting people to
// choose to use or not vertical lines». Le stesse voci in tre posti: questo pulsante, il clic destro sulla testata e ☰ › Vista.
// Sulla cascata il clic destro resta la frequenza TX, come in WSJT-X
void WideGraph::nbmBuildLook (QWidget * head)
{
  m_nbmLook = new QMenu {head};
  m_nbmLook->setObjectName (QStringLiteral ("nbmSpectrumLookMenu"));
  auto choices = [this] (QList<QPair<QString, QString>> const& items, std::function<void (int)> const& choose) {
      auto * group = new QActionGroup {m_nbmLook};
      for (int i = 0; i < items.size (); ++i)
        {
          auto * a = m_nbmLook->addAction (items.at (i).second);
          a->setObjectName (items.at (i).first);
          a->setCheckable (true);
          group->addAction (a);
          connect (a, &QAction::triggered, this, [choose, i] {choose (i);});
        }
    };
  choices ({{QStringLiteral ("nbmActWfLinesFull"), tr ("RX and TX lines: full height")},
            {QStringLiteral ("nbmActWfLinesTop"), tr ("RX and TX lines: only at the top")},
            {QStringLiteral ("nbmActWfLinesNone"), tr ("RX and TX lines: none, no labels either")}}, [this] (int which) {
      if (which < 2) m_barsOnTop = which == 1;
      ui->widePlot->setBarsOnTop (m_barsOnTop);
      ui->cbBars->setChecked (which < 2);   // «nessuna» e' la casella «Barre» di WSJT-X spenta
      nbmLookChanged ();
      LOG_INFO ("Cascata: linee RX e TX " << (which == 0 ? "intere" : which == 1 ? "solo in alto" : "nessuna"));
    });
  // IC8TEM-Claude (30/12, voce 811). IC8AIK (Mario): «le due tacche […] stanno giù, ma si possono riportare sopra». IC8TEM: «è una
  // scelta stilistica che cambio volentieri». I segni rosso e verde stanno sulla scala, quindi sale tutta la scala
  auto * scale = m_nbmLook->addAction (tr ("Frequency scale with the RX and TX marks: at the top"));
  scale->setObjectName (QStringLiteral ("nbmActWfScaleTop"));
  scale->setCheckable (true);
  scale->setChecked (m_scaleOnTop);
  connect (scale, &QAction::toggled, this, [this] (bool on) {
      m_scaleOnTop = on;
      ui->widePlot->setScaleOnTop (on);
      nbmLookChanged ();
      LOG_INFO ("Cascata: scala delle frequenze " << (on ? "in alto" : "in basso"));
    });
  m_nbmLook->addSeparator ();
  choices ({{QStringLiteral ("nbmActWfTimeLeft"), tr ("Time: on the left")},
            {QStringLiteral ("nbmActWfTimeRight"), tr ("Time: on the right")},
            {QStringLiteral ("nbmActWfTimeNone"), tr ("Time: none")}}, [this] (int which) {
      ui->timestampComboBox->setCurrentIndex (which == 2 ? 0 : which + 1);
      LOG_INFO ("Cascata: ora " << (which == 0 ? "a sinistra" : which == 1 ? "a destra" : "nessuna"));
    });
  // IC8TEM-Claude (23/12, voce 737, IC8TEM: «Sì, spente di serie»)
  m_nbmLook->addSeparator ();
  auto * calls = m_nbmLook->addAction (tr ("Callsigns above the signals (FT8 and FT4)"));
  calls->setObjectName (QStringLiteral ("nbmActWfCalls"));
  calls->setCheckable (true);
  calls->setChecked (m_nbmDecodeCallsOn);
  connect (calls, &QAction::toggled, this, [this] (bool on) {
      m_nbmDecodeCallsOn = on;
      if (!on) m_decodeCalls.clear ();   // riaccese, ripartono dalle prossime decodifiche
      ui->widePlot->setNbmDecodeCalls (on);
      refreshJttyCalls ();
      nbmLookChanged ();
      LOG_INFO ("Cascata: nominativi FT8 e FT4 " << (on ? "accesi" : "spenti"));
    });
  m_nbmLookBtn = new QPushButton {head};
  m_nbmLookBtn->setObjectName (QStringLiteral ("nbmSpectrumLook"));
  m_nbmLookBtn->setAccessibleName (tr ("Lines and time"));
  m_nbmLookBtn->setToolTip (tr ("RX and TX lines on the waterfall, and where to write the time. Also with a right-click on this bar and in ☰ › View."));
  m_nbmLookBtn->setAutoDefault (false);
  m_nbmLookBtn->setMenu (m_nbmLook);
  m_nbmPaletteHost->addWidget (m_nbmLookBtn);
  head->setContextMenuPolicy (Qt::CustomContextMenu);
  connect (head, &QWidget::customContextMenuRequested, m_nbmLook, [this, head] (QPoint const& at) {m_nbmLook->popup (head->mapToGlobal (at));});
  nbmLookChanged ();
}

QList<QAction *> WideGraph::nbmLookActions () const
{
  return m_nbmLook ? m_nbmLook->actions () : QList<QAction *> {};
}

// i segni di spunta seguono la scelta da qualunque parte arrivi (anche da «Barre» e «Time stamp»), e si salva subito
void WideGraph::nbmLookChanged ()
{
  if (!m_nbmLook) return;   // si stanno rileggendo le impostazioni
  auto const lines = !m_bars ? "nbmActWfLinesNone" : m_barsOnTop ? "nbmActWfLinesTop" : "nbmActWfLinesFull";
  auto const time = m_timestamp == 0 ? "nbmActWfTimeNone" : m_timestamp == 2 ? "nbmActWfTimeRight" : "nbmActWfTimeLeft";
  for (auto const name : {lines, time})
    if (auto * a = m_nbmLook->findChild<QAction *> (QLatin1String {name})) a->setChecked (true);
  SettingsGroup g {m_settings, "WideGraph"};
  m_settings->setValue ("Bars", m_bars);
  m_settings->setValue ("BarsOnTop", m_barsOnTop);
  m_settings->setValue ("ScaleOnTop", m_scaleOnTop);
  m_settings->setValue ("Timestamp", m_timestamp);
  m_settings->setValue ("DecodeCalls", m_nbmDecodeCallsOn);
}

// voce 426: cursori fra 60 e 130 px secondo la larghezza; il sottotitolo c'e' solo se tutto sta in una riga
void WideGraph::nbmFitHeader (int width)
{
  if (!m_nbmControlsReady) return;
  m_nbmSpeed->setFixedWidth (qBound (60, width / 10, 130));
  ui->gainSlider->setFixedWidth (qBound (60, width / 12, 110));
  ui->zeroSlider->setFixedWidth (qBound (60, width / 12, 110));
  // il layout tiene in memoria le misure dei riquadri: dopo il cambio dei cursori si rileggono, se no conta righe in piu'
  for (int i = 0; i < m_nbmPaletteHost->count (); ++i)
    if (auto * box = m_nbmPaletteHost->itemAt (i)->widget ()) box->updateGeometry ();
  if (!m_nbmHost) m_nbmSub->hide ();
  // voce 657: «Linee e ora» per intero, o «⋯» se costerebbe una riga in piu' (compatta, spettro stretto)
  m_nbmLookBtn->setText (QStringLiteral ("⋯"));
  int const lowest = m_nbmPaletteHost->heightForWidth (width);
  m_nbmLookBtn->setText (tr ("Lines and time") + QStringLiteral (" ▾"));
  if (m_nbmPaletteHost->heightForWidth (width) > lowest) m_nbmLookBtn->setText (QStringLiteral ("⋯"));
  bool const fits = !m_nbmHost && m_nbmPaletteHost->sizeHint ().width () + m_nbmSub->sizeHint ().width () + 10 <= width;
  m_nbmSub->setVisible (fits);
  // la finestra non da' da sola l'altezza delle righe andate a capo (restavano tagliate): la si dice qui
  m_nbmPaletteHost->parentWidget ()->setMinimumHeight (m_nbmPaletteHost->heightForWidth (width));
  ui->controls_widget->setMinimumHeight (ui->controls_widget->layout ()->heightForWidth (width));
}

void WideGraph::resizeEvent (QResizeEvent * e)
{
  nbmFitHeader (e->size ().width ());
  QDialog::resizeEvent (e);
  // voce 483 (revisione): la vista compatta e la vista MSHV ridimensionano lo Spettro dopo la prima apertura
  if (m_nbmAutoBpp && isVisible ()) QTimer::singleShot (0, this, [this] {nbmAutoBinsPerPixel ();});
}

// alla prima apertura il resizeEvent arriva prima che i comandi della testata siano mostrati: il conto si rifa' qui
void WideGraph::showEvent (QShowEvent * e)
{
  QDialog::showEvent (e);
  nbmFitHeader (width ());
  if (m_nbmAutoBpp) QTimer::singleShot (0, this, [this] {nbmAutoBinsPerPixel ();});
}

// IC8TEM-Claude (17/12, voce 483, IU8MHG; IC8TEM: «di base ... uno spettro audio che sia 0-3000hz»): Bins/Pixel per vedere circa
// 0-3000 Hz con la larghezza che la cascata ha davvero (si sa solo dopo la prima apertura, e la vista compatta o MSHV
// la cambiano subito dopo: per 5 s dalla prima scelta si rifa' a ogni ridimensionamento). Poi valgono quelli salvati,
// e l'operatore li cambia nei comandi dello spettro (se li tocca prima, vale la sua scelta)
void WideGraph::nbmAutoBinsPerPixel ()
{
  if (!m_nbmAutoBpp) return;
  if (m_nbmAutoSince.isValid () && m_nbmAutoSince.elapsed () > 5000) {m_nbmAutoBpp = false; return;}
  int const w = ui->widePlot->plotWidth ();
  if (w < 200) return;   // non ancora disposta: si riprova alla prossima apertura o al prossimo ridimensionamento
  // risoluzione di FT8/FT4 e dei modi brevi (CPlotter::setNsps), non quella del modo di adesso: la chiave
  // BinsPerPixel vale per tutti i modi, e con un modo lento (Q65-300) verrebbe 12-48 e gli altri mostrerebbero 5000 Hz
  int const n = WaterfallScale::binsPerPixelForSpanHz (3000., w, 1500. / 2048.);
  if (n < 1) return;
  if (!m_nbmAutoSince.isValid ()) m_nbmAutoSince.start ();
  if (n == ui->bppSpinBox->value ()) return;
  {
    QScopedValueRollback<bool> guard {m_nbmAutoSetting, true};
    ui->bppSpinBox->setValue (n);
  }
  LOG_INFO ("Spettro alla prima apertura: " << w << " px, " << n << " Bins/Pixel, da "
            << ui->widePlot->startFreq () << " a " << int (ui->widePlot->startFreq () + ui->widePlot->fSpan ()) << " Hz");
}

WideGraph::~WideGraph ()
{
}

void WideGraph::closeEvent (QCloseEvent * e)
{
  saveSettings ();
  QDialog::closeEvent (e);
}

void WideGraph::saveSettings()                                           //saveSettings
{
  SettingsGroup g {m_settings, "WideGraph"};
  m_settings->setValue ("geometry", m_nbmHost ? m_nbmFreeGeometry : saveGeometry ());   // O9: mai la misura di dentro
  m_settings->setValue ("PlotZero", ui->widePlot->plotZero());
  m_settings->setValue ("PlotGain", ui->widePlot->plotGain());
  m_settings->setValue ("Plot2dGain", ui->widePlot->plot2dGain());
  m_settings->setValue ("Plot2dZero", ui->widePlot->plot2dZero());
  m_settings->setValue ("PlotWidth", ui->widePlot->plotWidth ());
  // voce 483 (revisione): finche' la scelta automatica (circa 0-3000 Hz) non e' avvenuta non si salva, se no al
  // prossimo avvio la chiave c'e' e la scelta non si fa piu' (Spettro mai aperto, o ancora troppo stretto)
  bool const keepBpp = !(m_nbmAutoBpp && !m_nbmAutoSince.isValid ());
  if (keepBpp) m_settings->setValue ("BinsPerPixel", ui->bppSpinBox->value ());
  m_settings->setValue ("SmoothYellow", ui->smoSpinBox->value ());
  m_settings->setValue ("Percent2D",m_Percent2DScreen);
  m_settings->setValue ("WaterfallAvg", ui->waterfallAvgSpinBox->value ());
  m_settings->setValue ("Current", ui->widePlot->current());
  m_settings->setValue ("Cumulative", ui->widePlot->cumulative());
  m_settings->setValue ("LinearAvg", ui->widePlot->linearAvg());
  m_settings->setValue ("Reference", ui->widePlot->Reference());
  m_settings->setValue ("Q65_Sync", ui->widePlot->Q65_Sync());
  m_settings->setValue ("TotalPower", ui->widePlot->TotalPower());
  if (keepBpp) m_settings->setValue ("BinsPerPixel", ui->widePlot->binsPerPixel ());
  m_settings->setValue ("StartFreq", ui->widePlot->startFreq ());
  m_settings->setValue ("WaterfallPalette", m_waterfallPalette);
  m_settings->setValue ("UserPalette", QVariant::fromValue (m_userPalette.colours ()));
  m_settings->setValue("Flatten",m_bFlatten);
  m_settings->setValue("Scale",m_bScale);
  m_settings->setValue("UseRef",m_bRef);
  m_settings->setValue ("HideControls", ui->controls_widget->isHidden ());
  m_settings->setValue ("Timestamp",m_timestamp);
  m_settings->setValue ("Bars", m_bars);
  m_settings->setValue ("BarsOnTop", m_barsOnTop);   // voce 657
  m_settings->setValue ("ScaleOnTop", m_scaleOnTop);   // voce 811
  m_settings->setValue ("Freq", m_freq);
  m_settings->setValue ("CallClickSetsTx", ui->cbCallTx->isChecked ());   // IC8TEM-Claude (20/12, voce 544): da WSJT-X 0d7be09
  m_settings->setValue ("FminPerBand", m_fMinPerBand);
}

void WideGraph::drawRed(int ia, int ib)
{
  ui->widePlot->drawRed(ia,ib,m_swide);
}

void WideGraph::dataSink2(float s[], float df3, int ihsym, int ndiskdata, float pdB)  //dataSink2
{
  static float splot[NSMAX];
  int nbpp = ui->widePlot->binsPerPixel();

  if(ui->widePlot->TotalPower()) ui->widePlot->drawTotalPower(pdB);
//Average spectra over specified number, m_waterfallAvg
  if (m_n==0) {
    for (int i=0; i<NSMAX; i++)
      splot[i]=s[i];
  } else {
    for (int i=0; i<NSMAX; i++)
      splot[i] += s[i];
  }
  m_n++;

  if (m_n>=m_waterfallAvg) {
    for (int i=0; i<NSMAX; i++)
        splot[i] /= m_n;        //Normalize the average
    m_n=0;
    int i=int(ui->widePlot->startFreq()/df3 + 0.5);
    int jz=5000.0/(nbpp*df3);
		if(jz>MAX_SCREENSIZE) jz=MAX_SCREENSIZE;
    m_jz=jz;
    for (int j=0; j<jz; j++) {
      float ss=0.0;
      float smax=0;
      for (int k=0; (k<nbpp && i<NSMAX-1); k++) {
        float sp=splot[i++];
        ss += sp;
        smax=qMax(smax,sp);
      }
//      m_swide[j]=nbpp*smax;
      m_swide[j]=nbpp*ss;
    }

// Time according to this computer
    qint64 ms = QDateTime::currentMSecsSinceEpoch() % 86400000;
    double tr = fmod(0.001*ms,m_TRperiod);
    if((ndiskdata && ihsym <= m_waterfallAvg) || (!ndiskdata && (tr<m_tr0))) {
      float flagValue=1.0e30;
      if(m_bHaveTransmitted) flagValue=2.0e30;
      for(int i=0; i<MAX_SCREENSIZE; i++) {
        m_swide[i] = flagValue;
      }
      for(int i=0; i<NSMAX; i++) {
        splot[i] = flagValue;
      }
      m_bHaveTransmitted=false;
    }
    m_tr0=tr;
    // voce 426, `Scale' di JTDX: la riga si divide per la mediana della banda fino a 5000 Hz, cosi' il rumore sta
    // sempre allo stesso colore. Solo il disegno: audio e decoder non passano di qui. Spenta: nessun conto in piu'
    int const used = std::min (jz, int ((5000.0f - ui->widePlot->startFreq ()) / (nbpp * df3)));
    if (m_bScale && used > 0 && m_swide[0] < 1.e29f)
      {
        static std::vector<float> sorted;
        sorted.assign (m_swide, m_swide + used);
        std::nth_element (sorted.begin (), sorted.begin () + used / 2, sorted.end ());
        float const median = sorted[used / 2] + 0.01f;
        if (median > 0.f) for (int j = 0; j < jz; ++j) m_swide[j] /= median;
      }
    ui->widePlot->draw(m_swide,true,false);
  }
}

void WideGraph::on_bppSpinBox_valueChanged(int n)                            //bpp
{
  if (!m_nbmAutoSetting) m_nbmAutoBpp = false;   // voce 483: l'operatore ha scelto, niente piu' scelta automatica
  ui->widePlot->setBinsPerPixel(n);
}

void WideGraph::jttyDataSink (JttySpectrumFrame const& frame)
{
  if (m_jttyLastRow.reception &&
      (m_jttyLastRow.reception != frame.row.reception ||
       m_jttyLastRow.endSample != frame.row.beginSample)) {
    jttyReceptionEnded ();
  }
  ui->widePlot->setJttySpectrum (frame.cumulative, frame.linearAverage);
  if (ui->widePlot->TotalPower ()) ui->widePlot->drawTotalPower (frame.powerDb);
  if (!m_jttySpectrumCount) m_jttyAverageRow = frame.row;
  m_jttyAverageRow.endSample = frame.row.endSample;
  m_jttyAverageRow.utcEndMs = frame.row.utcEndMs;
  m_jttyLastRow = frame.row;
  for (int i = 0; i < JttySpectrumFrame::BinCount; ++i) m_jttySpectrumSum[i] += frame.bins[i];
  if (++m_jttySpectrumCount >= std::max (1, m_waterfallAvg)) drawJttyAverage ();
}

void WideGraph::drawJttyAverage ()
{
  if (!m_jttySpectrumCount) return;
  int const nbpp = ui->widePlot->binsPerPixel ();
  int bin = int (ui->widePlot->startFreq () / JttySpectrumFrame::BinWidth + 0.5);
  m_jz = std::min (MAX_SCREENSIZE, int (5000.0f / (nbpp * JttySpectrumFrame::BinWidth)));
  std::fill (std::begin (m_swide), std::end (m_swide), 0);
  for (int pixel = 0; pixel < m_jz; ++pixel) {
    double sum = 0;
    for (int k = 0; k < nbpp; ++k, ++bin) {
      if (bin >= 0 && bin < JttySpectrumFrame::BinCount - 1) sum += m_jttySpectrumSum[bin];
    }
    m_swide[pixel] = nbpp * sum / m_jttySpectrumCount;
  }
  ui->widePlot->setJttyRow (m_jttyAverageRow);
  ui->widePlot->draw (m_swide, true, false);
  m_jttySpectrumCount = 0;
  m_jttySpectrumSum.fill (0);
}

void WideGraph::jttyReceptionEnded (bool endOfFile)
{
  drawJttyAverage ();
  if (m_jttyLastRow.reception) {
    auto gap = m_jttyLastRow;
    gap.beginSample = gap.endSample;
    gap.gap = true;
    gap.endOfFile = endOfFile;   // IC8TEM-Claude (20/12, voce 544): da WSJT-X 0c95e89 (niente «Input interrupted» a fine WAV)
    std::fill (std::begin (m_swide), std::end (m_swide), 1.0e30f);
    ui->widePlot->setJttyRow (gap);
    ui->widePlot->draw (m_swide, true, false);
  }
  m_jttyLastRow = {};
}

void WideGraph::on_waterfallAvgSpinBox_valueChanged(int n)                  //Navg
{
  if (m_mode == "JTTY") drawJttyAverage ();
  m_waterfallAvg = n;
  ui->widePlot->setWaterfallAvg(n);
}

void WideGraph::keyPressEvent(QKeyEvent *e)                                 //F11, F12
{  
  switch(e->key())
  {
  int n;
  case Qt::Key_F11:
    n=11;
    if(e->modifiers() & Qt::ControlModifier) n+=100;
    emit f11f12(n);
    break;
  case Qt::Key_F12:
    n=12;
    if(e->modifiers() & Qt::ControlModifier) n+=100;
    emit f11f12(n);
    break;
  default:
    QDialog::keyPressEvent (e);
  }
}

void WideGraph::setRxFreq(int n)                                           //setRxFreq
{
  ui->widePlot->setRxFreq(n);
  if(m_mode!="Q65") ui->widePlot->draw(m_swide,false,false);
}

int WideGraph::rxFreq()                                                   //rxFreq
{
  return ui->widePlot->rxFreq();
}

int WideGraph::nStartFreq()                                             //nStartFreq
{
  return ui->widePlot->startFreq();
}

void WideGraph::wideFreezeDecode(int n)                              //wideFreezeDecode
{
  emit freezeDecode2(n);
}

int WideGraph::Fmin()                                              //Fmin
{
  return "60m" == m_rxBand ? 0 : m_fMinPerBand.value (m_rxBand, 2500).toUInt ();
}

int WideGraph::Fmax()                                              //Fmax
{
  return std::min(5000,ui->widePlot->Fmax());
}

int WideGraph::fSpan()
{
  return ui->widePlot->fSpan ();
}

#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
void WideGraph::setFrequencyScale(int startFrequency, int binsPerPixel, int plotWidth)
{
  ui->widePlot->setFixedWidth(plotWidth);
  ui->widePlot->setStartFreq(startFrequency);
  ui->widePlot->setBinsPerPixel(binsPerPixel);
  ui->fStartSpinBox->setValue(startFrequency);
  ui->bppSpinBox->setValue(binsPerPixel);
}
#endif

void WideGraph::setPeriod(double trperiod, int nsps)                  //SetPeriod
{
  m_TRperiod=trperiod;
  m_nsps=nsps;
  ui->widePlot->setNsps(trperiod, nsps);
}

void WideGraph::setNbmMarks (QVector<CPlotter::NbmMark> const& marks)
{
  ui->widePlot->setNbmMarks (marks);
}

void WideGraph::setTxFreq(int n)                                   //setTxFreq
{
  emit setXIT2(n);
  ui->widePlot->setTxFreq(n);
}

// IC8TEM-Claude (20/12, voce 544): da WSJT-X 95d42a3 (callsign labels sul Wide Graph) e 049f021 (etichette anche
// dalle decodifiche dei file WAV, che restano fino al file successivo o alla ricezione dal vivo)
void WideGraph::jttyCallUpdate (qint64 messageId, QString const& text, float frequency,
                                bool growing, QString const& myCall, bool fromFile)
{
  if (m_mode != "JTTY") return;
  setJttyCallsFromFile (fromFile);
  if (m_jttyCalls.update (messageId, text, frequency, growing, myCall,
                          QDateTime::currentMSecsSinceEpoch ())) {
    refreshJttyCalls ();
  }
}

void WideGraph::clearJttyCalls ()
{
  m_jttyCalls.clear ();
  m_decodeCalls.clear ();   // voce 737
  ui->widePlot->setCallLabels ({});
}

// IC8TEM-Claude (23/12, voce 737): una riga FT8/FT4 mostrata in Attivita' di banda mette il nominativo sul suo segnale.
// Le righe con «?» non hanno etichetta: sono quelle che il decoder stesso non da' per certe
void WideGraph::nbmDecodeCall (DecodedText const& decode, double trPeriod, QString const& myCall, bool fromFile)
{
  if (!m_nbmDecodeCallsOn || (m_mode != "FT8" && m_mode != "FT4") || decode.isLowConfidence ()) return;
  if (fromFile != m_decodeCalls.fromFile ()) m_decodeCalls.setFromFile (fromFile);
  auto const fields = parseDecodedMessage (decode.message ());
  m_nbmDecodeCallsDial = m_nbmDialMHz;
  m_decodeCalls.updateCall (WaterfallCalls::decodedCall (fields.destination, fields.sender, fields.cq, myCall),
                            decode.string (), decode.frequencyOffset (),
                            m_mode == "FT4" ? WaterfallCalls::ft4SignalWidth : WaterfallCalls::ft8SignalWidth,
                            decode.timeInSeconds (), QDateTime::currentMSecsSinceEpoch (), WaterfallCalls::holdForPeriod (trPeriod));
  // le righe di un periodo arrivano a raffica: si ordina e si ridisegna una volta sola, non a ogni riga
  if (m_nbmDecodeCallsPending) return;
  m_nbmDecodeCallsPending = true;
  QTimer::singleShot (100, this, [this] {m_nbmDecodeCallsPending = false; refreshJttyCalls ();});
}

void WideGraph::setJttyCallsFromFile (bool fromFile)
{
  if (fromFile == m_jttyCalls.fromFile ()) return;
  m_jttyCalls.setFromFile (fromFile);
  refreshJttyCalls ();
}

void WideGraph::refreshJttyCalls ()
{
  // voce 737
  if (m_nbmDecodeCallsOn && (m_mode == "FT8" || m_mode == "FT4")) {
    ui->widePlot->setCallLabels (m_decodeCalls.labels (QDateTime::currentMSecsSinceEpoch ()));
    return;
  }
  // NBMODES: fuori da JTTY (il caso comune) niente da fare, nemmeno l'ora, a ogni scatto del timer di 1 s
  if (m_mode != "JTTY" && m_jttyCalls.isEmpty ()) {
    ui->widePlot->setCallLabels ({});
    return;
  }
  ui->widePlot->setCallLabels (m_mode == "JTTY"
                               ? m_jttyCalls.labels (QDateTime::currentMSecsSinceEpoch ())
                               : QVector<WaterfallCalls::Label> {});
}

void WideGraph::setMode(QString mode)                              //setMode
{
  // IC8TEM-Claude (20/12, voce 544): da WSJT-X 95d42a3 (via le etichette uscendo da JTTY) e 2dfa1ec («Tx on call»
  // solo in JTTY)
  if (m_mode == "JTTY" && mode != m_mode) {
    jttyReceptionEnded ();
    clearJttyCalls ();
  }
  if (mode != m_mode && !m_decodeCalls.isEmpty ()) clearJttyCalls ();   // voce 737
  m_mode=mode;
  ui->cbCallTx->setVisible(m_mode == "JTTY");    // only used by the JTTY call labels
  ui->fSplitSpinBox->setVisible(m_mode.startsWith("FST4"));
  ui->fSplitSpinBox->setEnabled(m_mode.startsWith("FST4"));
  ui->labTime->setVisible(!m_mode.startsWith("FST4"));
  ui->timestampComboBox->setVisible(!m_mode.startsWith("FST4"));
  ui->widePlot->setMode(mode);
  ui->widePlot->DrawOverlay();
  ui->widePlot->update();
}

void WideGraph::setSubMode(int n)                                  //setSubMode
{
  m_nSubMode=n;
  ui->widePlot->setSubMode(n);
  ui->widePlot->DrawOverlay();
  ui->widePlot->update();
}

void WideGraph::on_spec2dComboBox_currentIndexChanged(int index)
{
  ui->widePlot->setCurrent(false);
  ui->widePlot->setCumulative(false);
  ui->widePlot->setLinearAvg(false);
  ui->widePlot->setReference(false);
  ui->widePlot->setQ65_Sync(false);
  ui->widePlot->setTotalPower(false);
  ui->smoSpinBox->setEnabled(false);
  switch (index)
    {
    case 0:                     // Current
      ui->widePlot->setCurrent(true);
      break;
    case 1:                     // Cumulative
      ui->widePlot->setCumulative(true);
      break;
    case 2:                     // Linear Avg
      ui->widePlot->setLinearAvg(true);
      ui->smoSpinBox->setEnabled(true);
      break;
    case 3:                     // Reference
      ui->widePlot->setReference(true);
      break;
    case 4:
      ui->widePlot->setQ65_Sync(true);
      break;
    case 5:
      ui->widePlot->setTotalPower(true);
      break;
    }
  replot();
}

void WideGraph::on_fSplitSpinBox_valueChanged(int n)              //fSplit
{
  if (m_rxBand != "60m") m_fMinPerBand[m_rxBand] = n;
}

void WideGraph::setFreq2(int rxFreq, int txFreq)                  //setFreq2
{
  emit setFreq3(rxFreq,txFreq);
}

void WideGraph::setDialFreq(double d)                             //setDialFreq
{
  ui->widePlot->setDialFreq(d);
  // voce 737: sintonia cambiata, i segnali non sono piu' li'. Non per i 2 kHz scarsi dello split «Fake It» in trasmissione
  m_nbmDialMHz = d;
  if (!m_decodeCalls.isEmpty () && qAbs (d - m_nbmDecodeCallsDial) > 0.0025) clearJttyCalls ();
}

void WideGraph::setRxBand (QString const& band)
{
  // IC8TEM-Claude (20/12, voce 544): da WSJT-X 95d42a3 (le etichette di un'altra banda non valgono piu')
  if (band != m_rxBand) clearJttyCalls ();
  m_rxBand = band;
  if ("60m" == m_rxBand)
    {
      ui->fSplitSpinBox->setEnabled (false);
      ui->fSplitSpinBox->setValue (0);
    }
  else
    {
      ui->fSplitSpinBox->setValue (m_fMinPerBand.value (band, 2500).toUInt ());
      ui->fSplitSpinBox->setEnabled (m_mode.startsWith("FST4"));
    }
  ui->widePlot->setRxBand(band);
}


void WideGraph::on_fStartSpinBox_valueChanged(int n)             //fStart
{
  ui->widePlot->setStartFreq(n);
}

void WideGraph::readPalette ()                                   //readPalette
{
  try
    {
      if (user_defined_palette_id == m_waterfallPalette)
        {
          ui->widePlot->setColours (WFPalette {m_userPalette}.interpolate ());
        }
      else
        {
          ui->widePlot->setColours (WFPalette {m_palettes_path.absoluteFilePath (m_waterfallPalette + ".pal")}.interpolate());
        }
    }
  catch (std::exception const& e)
    {
      MessageBox::warning_message (this, tr ("Read Palette"), e.what ());
    }
}

void WideGraph::on_paletteComboBox_activated (int index)    //palette selector
{
  m_waterfallPalette = ui->paletteComboBox->itemData (index).toString ();
  readPalette();
  replot();
}

void WideGraph::on_cbFlatten_toggled(bool b)                          //Flatten On/Off
{
  m_bFlatten=b;
  if(m_bRef and m_bFlatten) {
    m_bRef=false;
    ui->cbRef->setChecked(false);
  }
  ui->widePlot->setFlatten(m_bFlatten,m_bRef);
}

void WideGraph::on_cbRef_toggled(bool b)
{
  m_bRef=b;
  if(m_bRef and m_bFlatten) {
    m_bFlatten=false;
    ui->cbFlatten->setChecked(false);
  }
  ui->widePlot->setFlatten(m_bFlatten,m_bRef);
}

void WideGraph::on_cbControls_toggled(bool b)
{
  ui->controls_widget->setVisible(b);
  if (!m_nbmControlsReady) return;
  m_settings->setValue ("NBM/SpectrumControls", b);
  // voce 426: la voce Vista › Comandi dello spettro della finestra principale segue la casella
  for (auto * w : QApplication::topLevelWidgets ())
    if (auto * a = w->findChild<QAction *> (QStringLiteral ("nbmActSpectrumControls"))) a->setChecked (b);
}

void WideGraph::on_timestampComboBox_currentIndexChanged(int n)
{
  m_timestamp = n;
  ui->widePlot->setTimestamp(n);
  nbmLookChanged ();   // voce 657
}

void WideGraph::on_cbBars_toggled(bool b)
{
  m_bars = b;
  ui->widePlot->setBars(m_bars);
  nbmLookChanged ();   // voce 657
}

void WideGraph::on_cbFreq_toggled(bool b)
{
  m_freq = b;
  ui->widePlot->showFreq(m_freq);
}

void WideGraph::on_adjust_palette_push_button_clicked (bool)   //Adjust Palette
{
  try
    {
      if (m_userPalette.design ())
        {
          m_waterfallPalette = user_defined_palette_id;
          ui->paletteComboBox->setCurrentIndex (ui->paletteComboBox->findData (m_waterfallPalette));
          readPalette ();
        }
    }
  catch (std::exception const& e)
    {
      MessageBox::warning_message (this, tr ("Read Palette"), e.what ());
    }
}

bool WideGraph::flatten()                                              //Flatten
{
  return m_bFlatten;
}

bool WideGraph::useRef()                                              //Flatten
{
  return m_bRef;
}

void WideGraph::setReferenceSpectrumAvailable(bool available)
{
  if(!available) {
    m_bRef=false;
    ui->cbRef->setChecked(false);
    ui->widePlot->setFlatten(m_bFlatten,m_bRef);
  }
  ui->cbRef->setEnabled(available);
}

void WideGraph::clearReferenceSpectrum(bool reference_spectrum_available)
{
  m_bRef=false;
  ui->cbRef->setChecked(false);
  ui->widePlot->setFlatten(m_bFlatten,m_bRef);
  setReferenceSpectrumAvailable(reference_spectrum_available);
  m_n=0;
}

void WideGraph::replot()
{
  if(ui->widePlot->scaleOK()) {
    ui->widePlot->replot();
    ui->widePlot->draw(m_swide,false,false);
  }
}

void WideGraph::on_gainSlider_valueChanged(int value)                 //Gain
{
  ui->widePlot->setPlotGain(value);
  replot();
}

void WideGraph::on_zeroSlider_valueChanged(int value)                 //Zero
{
  ui->widePlot->setPlotZero(value);
  replot();
}

void WideGraph::on_gain2dSlider_valueChanged(int value)               //Gain2
{
  ui->widePlot->setPlot2dGain(value);
  if(ui->widePlot->TotalPower()) return;
  if(ui->widePlot->scaleOK ()) {
    ui->widePlot->draw(m_swide,false,false);
    if(m_mode=="Q65") ui->widePlot->draw(m_swide,false,true);
  }
}

void WideGraph::on_zero2dSlider_valueChanged(int value)               //Zero2
{
  ui->widePlot->setPlot2dZero(value);
  if(ui->widePlot->TotalPower()) return;
  if(ui->widePlot->scaleOK ()) {
    ui->widePlot->draw(m_swide,false,false);
    if(m_mode=="Q65") ui->widePlot->draw(m_swide,false,true);
  }
}

void WideGraph::setSuperFox(bool b)
{
  ui->widePlot->setSuperFox(b);
}

void WideGraph::setSuperHound(bool b)
{
  ui->widePlot->setSuperHound(b);
}

void WideGraph::setNbmMsWindow (int lowHz, int highHz, QString const& caption)
{
  ui->widePlot->setNbmMsWindow (lowHz, highHz, caption);
}

// IC8TEM-Claude (22/12, voce 564): Q65, FTOL multiplo
void WideGraph::setNbmQ65Windows (QVector<int> const& callerHz, int halfHz, QString const& caption)
{
  ui->widePlot->setNbmQ65Windows (callerHz, halfHz, caption);
}

void WideGraph::setTol(int n)                                         //setTol
{
  ui->widePlot->setTol(n);
  ui->widePlot->DrawOverlay();
  ui->widePlot->update();
}

void WideGraph::setFST4_FreqRange(int fLow,int fHigh)
{
  ui->widePlot->setFST4_FreqRange(fLow,fHigh);
}

void WideGraph::setSingleDecode(bool b)
{
  ui->widePlot->setSingleDecode(b);
}

void WideGraph::on_smoSpinBox_valueChanged(int n)
{
  m_nsmo=n;
}

int WideGraph::smoothYellow()
{
  return m_nsmo;
}

void WideGraph::setWSPRtransmitted()
{
  m_bHaveTransmitted=true;
}

void WideGraph::setVHF(bool bVHF)
{
  ui->widePlot->setVHF(bVHF);
}

void WideGraph::on_sbPercent2dPlot_valueChanged(int n)
{
  m_Percent2DScreen=n;
  ui->widePlot->SetPercent2DScreen(n);
}

void WideGraph::setRedFile(QString fRed)
{
  ui->widePlot->setRedFile(fRed);
}

void WideGraph::setDiskUTC(int nutc)
{
  ui->widePlot->setDiskUTC(nutc);
}

void WideGraph::setDarkStyle(bool b)
{
  ui->widePlot->setDarkStyle(b);
}

void WideGraph::restartTotalPower()
{
  ui->widePlot->restartTotalPower();
}

// NBMODES-IC8TEM: waterfall e spettro composti dalla GPU (OpenGL) o dalla CPU
void WideGraph::setGpuRendering (bool on) { ui->widePlot->setGpuRendering (on); }
bool WideGraph::gpuRendering () const { return ui->widePlot->gpuRendering (); }

// IC8TEM-Claude (8/12, osservazione O9 di IC8TEM: «in ft8 ft4 lo stile di grafica mshv ... non implementa il waterfall
// a cascata verticale tipico di wsjtx e jtdx. questo deve essere interno alla finestra»): lo spettro entra nella
// finestra principale senza la riga dei suggerimenti, senza «finestra a parte» e senza il pulsante Finestra principale;
// uscendo torna una finestra a se', dov'era e com'era (aperta solo se lo era prima)
void WideGraph::nbmSetHost (QWidget * host, bool reopen)
{
  if (host == m_nbmHost) return;
  bool const in = host != nullptr;
  if (in && !m_nbmHost)
    {
      m_nbmFreeGeometry = saveGeometry ();
      m_nbmWasVisible = isVisible ();
    }
  m_nbmHost = host;
  hide ();
  if (in)
    {
      setParent (host, Qt::Widget);
      if (host->layout ()) host->layout ()->addWidget (this);
    }
  else
    {
      if (parentWidget () && parentWidget ()->layout ()) parentWidget ()->layout ()->removeWidget (this);
      setParent (nullptr, Qt::Window | Qt::WindowCloseButtonHint | Qt::WindowMinimizeButtonHint);
      if (!m_nbmFreeGeometry.isEmpty ()) restoreGeometry (m_nbmFreeGeometry);
    }
  // come MSHV (immagine di riferimento O9): niente titolo, la riga di tavolozza/velocita'/guadagno resta sottile
  for (auto * w : {m_nbmHint, m_nbmSub, m_nbmMainBtn, m_nbmTitle})
    if (w) w->setVisible (!in);
  if (m_nbmTitle && m_nbmTitle->parentWidget () && m_nbmTitle->parentWidget ()->layout ())
    {
      auto * hl = m_nbmTitle->parentWidget ()->layout ();
      if (in) {m_nbmHeadMargins = hl->contentsMargins (); hl->setContentsMargins (4, 0, 4, 0);}
      else hl->setContentsMargins (m_nbmHeadMargins);
    }
  nbmFitHeader (this->width ());   // voce 426: il sottotitolo torna solo se ci sta
  if (in) show ();
  else if (m_nbmWasVisible && reopen) showNormal ();
}

// IC8TEM-Claude (10/12, voce 185): accesso al disegno per la maschera delle portanti fisse (MainWindow la accende)
CPlotter * WideGraph::nbmPlotter () const {return ui->widePlot;}

void WideGraph::nbmSetControlsVisible (bool on)
{
  m_settings->setValue ("NBM/SpectrumControls", on);
  ui->controls_widget->setVisible (on);
  ui->cbControls->setChecked (on);
}
