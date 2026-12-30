#include "plotter.h"
#include <QtGui/qtguiglobal.h>
// NBMODES-IC8TEM (7/12): la Qt 5.15 dei pacchetti Linux e' compilata senza OpenGL: li' niente vista GPU
#if QT_CONFIG(opengl)
#include <QOpenGLWidget>
#endif
#include <math.h>
#include <QAction>
#include <QMenu>
#include <QPainter>
#include <QVarLengthArray>
#include <QDateTime>
#include <QElapsedTimer>
#include <cmath>
#include <QPen>
#include <QMouseEvent>
#include <QFont>          // IC8TEM-Claude (20/12, voce 544): da WSJT-X 95d42a3 (font delle etichette)
#include <QFontMetrics>
#include <QDebug>
#include "qt_helpers.hpp"
#include "commons.h"
#include "moc_plotter.cpp"
#include <algorithm>
#include <fstream>
#include <iostream>

#define MAX_SCREENSIZE 8192
namespace
{
  // Matches WideGraph's m_swide capacity and dialog width limit.
  constexpr int kWaterfallStorageWidth = 2048;

  int drawablePixel(int x, int extent)
  {
    if(extent <= 1) return 0;
    if(x < 0) return 0;
    if(x >= extent) return extent - 1;
    return x;
  }
}

extern "C" {
  void flat4_(float swide[], int* iz, int* nflatten);
  void plotsave_(float swide[], int* m_w , int* m_h1, int* irow);
}

extern dec_data_t& dec_data;

CPlotter::CPlotter(QWidget *parent) :                  //CPlotter Constructor
  QFrame {parent},
//  m_set_freq_action {new QAction {tr ("&Set Rx && Tx Offset"), this}},
  m_bScaleOK {false},
  m_bReference {false},
  m_bReference0 {false},
  m_plotZero {0},
  m_plotGain {0},
  m_plot2dGain {0},
  m_plot2dZero {0},
  m_nSubMode {0},
  m_Running {false},
  m_paintEventBusy {false},
  m_dialFreq {0.},
  m_sum {},
  m_dBStepSize {10},
  m_line {0},
  m_fSample {12000},
  m_nsps {6912},
  m_Percent2DScreen {30},      //percent of screen used for 2D display
  m_Percent2DScreen0 {0},
  m_rxFreq {1020},
  m_txFreq {0},
  m_lastMouseX {-1},
  m_lastPaintedX {-1}
//  m_tol {100}
{
  setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
  setFocusPolicy(Qt::StrongFocus);
  setAttribute(Qt::WA_PaintOnScreen,false);
  setAutoFillBackground(false);
  setAttribute(Qt::WA_OpaquePaintEvent, false);   // voce 809: lo accende nbmUpdateOpaque
  setAttribute(Qt::WA_NoSystemBackground, true);
  setMouseTracking(true);
  m_bReplot=false;
  // IC8TEM-Claude (12/12, voce 397 C9, IC8TEM: «Decodifica più leggera»): il carattere della riga di draw () si
  // costruiva a ogni riga della cascata; ora si copia (copia condivisa, nessuna allocazione) da qui
  m_nbmFont12 = QFont {"Arial"};
  m_nbmFont12.setPointSize (12);
  m_nbmFont12.setWeight (QFont::Normal);

  // contextual pop up menu
//  setContextMenuPolicy (Qt::CustomContextMenu);
//  connect (this, &QWidget::customContextMenuRequested, [this] (QPoint const& pos) {
//      QMenu menu {this};
//      menu.addAction (m_set_freq_action);
//      auto const& connection = connect (m_set_freq_action, &QAction::triggered, [this, pos] () {
//          int newFreq = FreqfromX (pos.x ()) + .5;
//          emit setFreq1 (newFreq, newFreq);
//        });
//      menu.exec (mapToGlobal (pos));
//      disconnect (connection);
//    });
}

CPlotter::~CPlotter() { }                                      // Destructor

QSize CPlotter::minimumSizeHint() const
{
  return QSize(50, 50);
}

QSize CPlotter::sizeHint() const
{
  return QSize(180, 180);
}

void CPlotter::resizeEvent(QResizeEvent* )                    //resizeEvent()
{
  if(!size().isValid()) return;
  nbmUpdateOpaque ();   // voce 809
  if (m_glView) m_glView->setGeometry (rect ());
  if( m_Size != size() or (m_bReference != m_bReference0) or
      m_Percent2DScreen != m_Percent2DScreen0) {
    m_Size = size();
    m_scale.setWidth(m_Size.width());
    m_h = m_Size.height();
    m_h2 = m_Percent2DScreen*m_h/100.0;
    if(m_h2>m_h-30) m_h2=m_h-30;
    if(m_bReference) m_h2=m_h-30;
    if(m_h2<1) m_h2=1;
    m_h1=m_h-m_h2;
//    m_line=0;
    m_DialOverlayPixmap = QPixmap(m_Size.width(), m_h);
    m_DialOverlayPixmap.fill(Qt::transparent);
    m_nbmBarRectsDirty = true;   // voce 809
    m_hoverWidthPx = -1;   // IC8TEM-Claude (11/12, voce 180 = T1 #15): si ricalcola in DrawOverlay
    m_2DPixmap = QPixmap(m_Size.width(), m_h2);
    m_2DPixmap.fill(Qt::black);
    m_WaterfallPixmap = QPixmap(kWaterfallStorageWidth, m_h1);
    m_WaterfallPixmap.fill(Qt::black);
    m_jttyRows.resize (m_h1);
    m_OverlayPixmap = QPixmap(m_Size.width(), m_h2);
    m_OverlayPixmap.fill(Qt::black);
    m_ScalePixmap = QPixmap(m_scale.width(),30);
    m_ScalePixmap.fill(Qt::white);
    m_Percent2DScreen0 = m_Percent2DScreen;
    m_bResized = true;
    m_vpixperdiv = float(m_h2)/float(VERT_DIVS);
    m_x=0;
  }
  DrawOverlay();
  if(m_bScaleOK) drawSavedWaterfall();
  if (m_glView) m_glView->update ();   // NBMODES-IC8TEM: ridisegna dopo aver rifatto i pixmap
}

void CPlotter::paintEvent(QPaintEvent *)                                // paintEvent()
{
  if (m_glView) return;   // NBMODES-IC8TEM: disegna la vista OpenGL figlia (paintTo)
  if(m_paintEventBusy) return;
  m_paintEventBusy=true;
  nbmUpdateOpaque ();   // voce 809: la finestra puo' essere passata su uno schermo con un altro ingrandimento
  QPainter painter(this);
  paintTo (painter);
  m_paintEventBusy=false;
}

// IC8TEM-Claude (28/12, voce 809): ingrandimento intero (1, o 2 sui Retina): ogni pixel dei pixmap diventa un quadrato di pixel, senza bordi a meta'
static bool nbmWholeRatio (qreal ratio) {return ratio == std::floor (ratio);}

// voce 809: se paintTo copre tutto il plotter Qt non deve prima dipingere la finestra che sta sotto. Non li copre con la GPU
// (paintEvent non disegna), oltre la larghezza della cascata in memoria e con gli ingrandimenti non interi (bordi)
void CPlotter::nbmUpdateOpaque ()
{
  setAttribute (Qt::WA_OpaquePaintEvent, !m_glView && width () <= kWaterfallStorageWidth && height () >= 60
                && nbmWholeRatio (devicePixelRatioF ()));
}

// voce 809: gruppi di colonne non trasparenti di m_DialOverlayPixmap, ognuno con la sua altezza
void CPlotter::nbmFindBarRects ()
{
  m_nbmBarRectsDirty = false;
  m_nbmBarRects.clear ();
  QImage const img = m_DialOverlayPixmap.toImage ();
  if (img.format () != QImage::Format_ARGB32_Premultiplied) {
    m_nbmBarRects << m_DialOverlayPixmap.rect ();
    return;
  }
  int const w = img.width ();
  QVector<int> top (w, -1), bottom (w, -1);
  for (int y = 0; y < img.height (); ++y) {
    auto const * row = reinterpret_cast<QRgb const *> (img.constScanLine (y));
    for (int x = 0; x < w; ++x) {
      if (!row[x]) continue;
      if (top[x] < 0) top[x] = y;
      bottom[x] = y;
    }
  }
  for (int x = 0; x < w; ++x) {
    if (top[x] < 0) continue;
    QRect const column {x, top[x], 1, bottom[x] - top[x] + 1};
    if (!m_nbmBarRects.isEmpty () && x - m_nbmBarRects.last ().right () <= 8) m_nbmBarRects.last () |= column;
    else m_nbmBarRects << column;
  }
}

// voce 809: spettro da rifare. Lo strato con la griglia si copia nel pixmap che c'e' gia': prima a ogni riga della cascata ne
// nasceva uno nuovo (circa 1 MB)
void CPlotter::nbmReset2D ()
{
  QSize const size {m_scale.width (), m_h2};
  if (m_2DPixmap.size () != size || m_OverlayPixmap.size () != size || m_2DPixmap.hasAlphaChannel ()
      || m_OverlayPixmap.hasAlphaChannel ()) {
    m_2DPixmap = m_OverlayPixmap.copy (0, 0, size.width (), size.height ());
    return;
  }
  QPainter painter {&m_2DPixmap};
  painter.setCompositionMode (QPainter::CompositionMode_Source);
  painter.drawPixmap (0, 0, m_OverlayPixmap);
}

void CPlotter::paintTo (QPainter& painter)
{
  // NBMODES-IC8TEM (bozzetto Spettro): scala delle frequenze in basso, sotto waterfall e spettro
  // IC8TEM-Claude (30/12, voce 848, IC8AIK): o in alto, a scelta, come in WSJT-X: cascata e spettro scendono di 30 px
  int const top = waterfallTop ();
  painter.drawPixmap(0,top,m_WaterfallPixmap,0,0,m_scale.width(),std::max (0, m_h1-30));
  painter.drawPixmap(0,top + std::max (0, m_h1-30),m_2DPixmap);
  painter.drawPixmap(0,m_scaleOnTop ? 0 : m_h-30,m_ScalePixmap);
  // IC8TEM-Claude (20/12, voce 544): da WSJT-X 95d42a3 (callsign labels): le etichette JTTY sopra lo spettro,
  // disegnate qui perche' paintTo serve sia la CPU sia la vista OpenGL
  if (hasCallStrip ()) drawCallStrip (painter);
  int x = XfromFreq(m_rxFreq);
  int linesAt = -1;   // voce 542: x delle linee bianche tracciate in questo disegno
  if (m_bars) {
    painter.save ();
    painter.translate (0, top);   // voce 848: lo strato comincia con la cascata
    painter.setClipRect (0, 0, m_scale.width (), std::max (0, m_h-30));
    // voce 809: lo strato di RX, TX e marcatori e' quasi tutto trasparente: si stendono solo le parti disegnate. Con la GPU o con
    // un ingrandimento non intero (i pixel si ricampionano) tutto lo strato, come prima
    if (m_glView || !nbmWholeRatio (painter.device ()->devicePixelRatioF ()))
      painter.drawPixmap(0,0,m_DialOverlayPixmap);
    else {
      if (m_nbmBarRectsDirty) nbmFindBarRects ();
      for (auto const& r : m_nbmBarRects) painter.drawPixmap (r, m_DialOverlayPixmap, r);
    }
    painter.restore ();
    if(m_lastMouseX >= 0 && m_lastMouseX != x && m_hoverWidthPx >= 0){
      // IC8TEM-Claude (11/12, voce 180 = T1 #15): le due linee bianche direttamente (stessi pixel del vecchio strato)
      painter.save ();
      painter.setPen (QPen (Qt::white));
      painter.drawLine (m_lastMouseX, 30, m_lastMouseX, m_hoverBottomPx);
      painter.drawLine (m_lastMouseX + m_hoverWidthPx, 30, m_lastMouseX + m_hoverWidthPx, m_hoverBottomPx);
      painter.restore ();
      linesAt = m_lastMouseX;
    }
  }
  m_lastPaintedX = m_lastMouseX;
  m_hoverPaintedX = linesAt;   // voce 542
  m_hoverPaintedW = m_hoverWidthPx;
  m_hoverPaintedBottom = m_hoverBottomPx;
}

// NBMODES-IC8TEM: vista OpenGL che copre il plotter. Riceve gli stessi disegni (pixmap del
// waterfall, scala, spettro, sovrapposizioni) e li compone sulla GPU con il motore OpenGL di Qt.
// Non riceve il mouse: clic e trascinamenti restano al plotter come prima.
#if QT_CONFIG(opengl)
namespace
{
  class PlotterGlView : public QOpenGLWidget
  {
  public:
    explicit PlotterGlView (CPlotter * p) : QOpenGLWidget {p}, plotter_ {p}
    {
      setAttribute (Qt::WA_TransparentForMouseEvents);
      setFocusPolicy (Qt::NoFocus);
    }
  protected:
    void paintGL () override
    {
      QPainter painter {this};
      painter.fillRect (rect (), Qt::black);
      plotter_->paintTo (painter);
    }
  private:
    CPlotter * plotter_;
  };
}
#endif

void CPlotter::setGpuRendering (bool on)
{
#if !QT_CONFIG(opengl)
  on = false;   // Qt senza OpenGL: resta il disegno sulla CPU come in WSJT-X
#endif
  if (on == bool (m_glView)) return;
  if (on)
    {
#if QT_CONFIG(opengl)
      auto * v = new PlotterGlView {this};
      v->setGeometry (rect ());
      v->show ();
      v->lower ();   // i controlli figli del plotter (es. casella in alto a sinistra) restano sopra
      m_glView = v;
#endif
    }
  else
    {
      delete m_glView;
      m_glView = nullptr;
    }
  nbmUpdateOpaque ();   // voce 809
  refresh ();
}

void CPlotter::draw(float swide[], bool bScroll, bool bRed)
{
  if (m_mode != "JTTY" && !m_TRperiod) return;
  int j,j0;
  float y,y2,ymin;
  bool const drawWaterfall = bScroll or bRed or m_bReplot;
  double fac = sqrt(m_scale.binsPerPixel()*m_waterfallAvg/15.0);
  double gain = fac*pow(10.0,0.015*m_plotGain);
  double gain2d = pow(10.0,0.02*(m_plot2dGain));

  if(m_bReference != m_bReference0) {
    m_bReference0=m_bReference;
    resizeEvent(NULL);
  }

  static QPoint LineBuf[MAX_SCREENSIZE];
  static QPoint LineBuf2[MAX_SCREENSIZE];
  static QPoint LineBuf3[MAX_SCREENSIZE];
  static QPoint LineBuf4[MAX_SCREENSIZE];
  // IC8TEM-Claude (12/12, voce 397 C9, IC8TEM: «Decodifica più leggera»): un passo della curva della potenza totale
  // (dati soltanto), uguale a prima; serve anche a cascata nascosta perche' la curva ricompaia intera. Ritorna quanti
  // punti disegnare (m_x prima dell'avanzamento, come la vecchia drawPolyline(LineBuf4,m_x)).
  auto const totalPowerStep = [this] () {
    if(m_x==m_scale.width()-1) {
      for (int i=0; i<m_scale.width()-1; i++) {
        LineBuf4[i].setY(LineBuf4[i+1].y());
      }
    }
    int yy=m_h2 - 0.1*m_vpixperdiv*(m_pdB-20.0);
    LineBuf4[m_x].setX(m_x);
    LineBuf4[m_x].setY(yy);
    if(LineBuf4[m_scale.width()-1].y()==0) LineBuf4[m_scale.width()-1].setY(yy);
    int const n = m_x;
    if(m_x < m_scale.width()-1) m_x++;
    return n;
  };

//move current data down one line (must do this before attaching a QPainter object)
  int waterfallWidth = m_WaterfallPixmap.width();
  if(waterfallWidth<1) return;
  // IC8TEM-Claude (12/12, voce 397 C9, IC8TEM: «Decodifica più leggera»): con Monitor acceso la cascata gira sempre,
  // anche a finestra chiusa o ridotta a icona; sui PC con Windows 7 e 2 core lenti il disegno (QPainter, scroll del
  // pixmap, copia dello strato nello spettro, flat4_ della curva cumulativa, polilinee) era lavoro buttato. Nascosta:
  // restano solo i dati che servono a rifare l'immagine (plotsave_, righe JTTY, maschera delle portanti con il suo
  // apprendimento, contatore m_line dell'ora UTC, curva della potenza totale) e alla ricomparsa (showEvent)
  // drawSavedWaterfall () rifa' le righe una volta sola. Le scritte UTC del tratto nascosto non si ridisegnano (come
  // gia' dopo un ridimensionamento). Visibile: nessun cambiamento. Le medie (WideGraph::dataSink2) e i decoder non
  // passano di qui: decodifiche identiche.
  if (!m_bReplot) {
    if (nbmHidden ()) {
      if (bScroll) {
        if (m_nbmSkippedRows < m_h1) ++m_nbmSkippedRows;
        m_jttyRows.prepend ({m_pendingJttyRow,
            m_pendingJttyRow.reception && m_jttyRowsSinceTimestamp >= fontMetrics ().height ()});
        if (m_jttyRows.front ().timestamp) m_jttyRowsSinceTimestamp = 0;
        ++m_jttyRowsSinceTimestamp;
        m_jttyRows.resize (m_h1);
        m_pendingJttyRow = {};
        m_j = 0;
        int irow = -1;
        plotsave_ (swide, &waterfallWidth, &m_h1, &irow);
        int izVisible = XfromFreq (5000.0);
        if (izVisible > waterfallWidth) izVisible = waterfallWidth;
        if (izVisible < 0) izVisible = 0;
        // la maschera impara solo dalle righe nuove: senza questo, alla ricomparsa sarebbe rimasta indietro
        if (m_nbmMaskOn && swide[0] < 1.e29 && izVisible > 0 && m_mode != "JTTY" && m_mode != "FreqCal"
            && m_mode != "Echo") {
          m_swideDisplay.resize (waterfallWidth);
          std::copy (swide, swide + waterfallWidth, m_swideDisplay.data ());
          float * swidePlot = m_swideDisplay.data ();
          flat4_ (swidePlot, &izVisible, &m_Flatten);
          QElapsedTimer t;
          t.start ();
          m_nbmMask.process (swidePlot, izVisible, m_scale.startHz (), m_scale.binsPerPixel () * m_scale.fftBinWidthHz (), true);
          ++m_nbmMaskLines;
          m_nbmMaskNs += t.nsecsElapsed ();
        }
      }
      if (drawWaterfall) {          // riga nuova o drawRed: stessi conti di m_line del ramo visibile
        m_line++;
        if (swide[0] > 1.0e29) m_line = 0;
        if (m_mode == "FT4" and m_line == 34) m_line = 0;
        if (m_bTotalPower and m_pdB > 1.0) totalPowerStep ();
        m_nbmNeedRebuild = true;
      }
      m_bScaleOK = true;
      return;
    }
    // di norma la ricostruzione la fa showEvent; questa e' solo una rete di sicurezza
    if (m_nbmNeedRebuild) nbmRebuildAfterHidden (false);
  }
  if(bScroll and !m_bReplot) {
    // IC8TEM-Claude (11/12, voce 180 = T1 #16, piano T1 secondo giro): lo storico e' largo 2048 px (capacita' di
    // plotsave/m_swide) ma se ne mostrano solo m_scale.width () (paintTo). Prima a ogni riga si spostava tutto
    // lo storico; ora solo la parte visibile. Le colonne oltre non si vedono mai: a ogni ridimensionamento la
    // cascata si rifa' da capo (resizeEvent: pixmap nuovo + drawSavedWaterfall). La larghezza dello storico resta
    // 2048 perche' plotsave conserva le righe a quella larghezza.
    m_WaterfallPixmap.scroll(0,1,0,0,std::min(waterfallWidth, std::max(1, m_scale.width())),m_h1);
    m_jttyRows.prepend ({m_pendingJttyRow,
        m_pendingJttyRow.reception && m_jttyRowsSinceTimestamp >= fontMetrics ().height ()});
    if (m_jttyRows.front ().timestamp) m_jttyRowsSinceTimestamp = 0;
    ++m_jttyRowsSinceTimestamp;
    m_jttyRows.resize (m_h1);
    m_pendingJttyRow = {};
  }
  QPainter painter1(&m_WaterfallPixmap);
  // IC8TEM-Claude (20/12, voce 550): nel rifacimento della cascata (m_bReplot, fuori dal Q65) draw () esce dopo la riga
  // della cascata (sotto, «m_bReplot and m_mode!="Q65"») senza disegnare niente nello spettro: prima pero' copiava lo
  // strato dello spettro (circa 1 MB) e apriva un QPainter per ognuna delle 400-500 righe rifatte a ogni
  // ridimensionamento, Gain, Zero o cambio di inizio. Ora lo fa una volta sola alla fine del rifacimento
  // (nbmReplot2DEnd): lo stato finale e' lo stesso di prima.
  bool const nbmNeed2D = !(m_bReplot && m_mode != "Q65");
  if(nbmNeed2D && (m_bFirst or bRed or !m_bQ65_Sync or m_mode!=m_mode0
     or m_bResized or m_rxFreq!=m_rxFreq0)) {
    nbmReset2D ();
    m_bFirst=false;
    m_bResized=false;
    m_rxFreq0=m_rxFreq;
  }
  QPainter painter2D;
  QFont Font = m_nbmFont12;   // voce 397 C9: Arial 12 normale (copia condivisa del carattere fatto nel costruttore)
  if(nbmNeed2D) {
    m_mode0=m_mode;
    painter2D.begin(&m_2DPixmap);
    if(!painter2D.isActive()) return;
    painter2D.setFont(Font);

    if(m_bLinearAvg) {
      painter2D.setPen(Qt::yellow);
    } else if(m_bReference) {
      painter2D.setPen(Qt::blue);
    } else {
      painter2D.setPen(Qt::green);
    }
  }
  j=0;
  j0=int(m_scale.startHz()/m_scale.fftBinWidthHz() + 0.5);
  int izVisible=XfromFreq(5000.0);
  if(izVisible>waterfallWidth) izVisible=waterfallWidth;
  if(izVisible<0) izVisible=0;
  int jz=izVisible*m_scale.binsPerPixel();

  if(bScroll and !m_bReplot) {
    m_j=0;
    int irow=-1;
    plotsave_(swide,&waterfallWidth,&m_h1,&irow);
  }

  m_swideDisplay.resize(waterfallWidth);
  std::copy(swide, swide + waterfallWidth, m_swideDisplay.data());
  float *swidePlot = m_swideDisplay.data();
  if(swidePlot[0]<1.e29 and izVisible>0) {
    flat4_(swidePlot,&izVisible,&m_Flatten);
  }
  // IC8TEM-Claude (10/12, voce 185, idea di VU3EXH dal firmware sBITX): portanti fisse al livello del rumore.
  // Solo sulla copia che si disegna (m_swideDisplay): swide, plotsave_ e l'audio dei decoder restano com'erano.
  // IC8TEM-Claude (11/12, voce 185, revisione): non in FreqCal ne' in Echo, dove la portante a frequenza audio fissa
  // (taratura, eco a 1500 Hz) e' proprio quella da guardare: il cambio di frequenza la farebbe mascherare subito
  if (m_nbmMaskOn && drawWaterfall && swidePlot[0] < 1.e29 && izVisible > 0 && m_mode != "JTTY" && m_mode != "FreqCal"
      && m_mode != "Echo") {
    bool const learn = bScroll && !m_bReplot;
    QElapsedTimer t;
    t.start ();
    m_nbmMask.process (swidePlot, izVisible, m_scale.startHz (), m_scale.binsPerPixel () * m_scale.fftBinWidthHz (), learn);
    if (learn) {++m_nbmMaskLines; m_nbmMaskNs += t.nsecsElapsed ();}
  }

  m_savgDisplay.clear();
  if(bScroll and !m_bReplot) {
    int savgBins = jz;
    int availableBins = NSMAX - j0;
    if(savgBins > availableBins) savgBins = availableBins;
    if(savgBins > 0) {
      m_savgDisplay.resize(savgBins);
      auto const * average = m_mode == "JTTY" ? m_jttyCumulative.data () : dec_data.savg;
      std::copy(average + j0, average + j0 + savgBins, m_savgDisplay.data());
      flat4_(m_savgDisplay.data(),&savgBins,&m_Flatten);
    }
  }

  ymin=1.e30;
  if(swidePlot[0]>1.e29 and swidePlot[0]< 1.5e30) painter1.setPen(Qt::green);
  if(swidePlot[0]>1.4e30) painter1.setPen(Qt::red);
  ymin = 0;
  if(drawWaterfall) {
    // NBMODES-IC8TEM: la riga si compone in un'immagine e si disegna in un colpo solo
    // (prima: un setPen + drawPoint per ogni pixel). Stessi colori, stessi marcatori.
    if (izVisible > 0) {
      if (m_rowImage.width () != izVisible) m_rowImage = QImage (izVisible, 1, QImage::Format_RGB32);
      auto * row = reinterpret_cast<QRgb *> (m_rowImage.scanLine (0));
      QRgb marker = painter1.pen ().color ().rgb ();
      for(int i=0; i<izVisible; i++) {
        y=swidePlot[i];
        if( y != y ) y=0.0;   // check for nan - a nan is not equal to itself
        y = 10.0*gain*y + m_plotZero;
        if (y<0.0) y=0.0;
        if (y>254.0) y=254.0;
        int y1 = y;
        if (swidePlot[i]<1.e29) marker = g_ColorTbl[y1].rgb ();
        row[i] = marker;
      }
      painter1.drawImage (0, m_j, m_rowImage);
    }
  }
  if(drawWaterfall) m_line++;

  if(m_bReplot and m_mode!="Q65") return;

  float y2min=1.e30;
  float y2max=-1.e30;
  for(int i=0; i<izVisible; i++) {
    y=swidePlot[i] - ymin;
    y2=0;
    if(m_bCurrent) y2 = gain2d*y + m_plot2dZero;            //Current

    if(bScroll) {
      float sum=0.0;
      int j=m_scale.binsPerPixel()*i;
      for(int k=0; k<m_scale.binsPerPixel() && j<m_savgDisplay.size(); k++) {
        sum+=m_savgDisplay[j++];
      }
      m_sum[i]=sum;
    }
    if(m_bCumulative) y2=gain2d*(m_sum[i]/m_scale.binsPerPixel() + m_plot2dZero);
    if(m_Flatten==0) y2 += 15;                      //### could do better! ###

    if(m_bLinearAvg) {                                   //Linear Avg (yellow)
      float sum=0.0;
      int j=j0+m_scale.binsPerPixel()*i;
      int n=0;
      for(int k=0; k<m_scale.binsPerPixel() and j<NSMAX; k++) {
        sum += m_mode == "JTTY" ? m_jttyLinearAverage[j++] : spectra_.syellow[j++];
        n++;
      }
      if(n>0) y2=2.0*gain2d*sum/n + m_plot2dZero;
    }

    if(m_bReference) {                                   //Reference (red)
      float df_ref=12000.0/6912.0;
      int j=FreqfromX(i)/df_ref + 0.5;
      y2=spectra_.ref[j] + m_plot2dZero;
//      if(gain2d>1.5) y2=spectra_.filter[j] + m_plot2dZero;

    }

    if(i==izVisible-1 and !m_bQ65_Sync and !m_bTotalPower) {
      painter2D.drawPolyline(LineBuf,j);
    }
    LineBuf[j].setX(i);
    LineBuf[j].setY(int(0.9*m_h2-y2*m_h2/70.0));
    if(y2<y2min) y2min=y2;
    if(y2>y2max) y2max=y2;
    j++;
  }

  if(!drawWaterfall) {
    refresh ();
    m_bScaleOK=true;
    return;
  }

  if(swidePlot[0]>1.0e29) m_line=0;
  if(m_mode=="FT4" and m_line==34) m_line=0;
  if (m_mode == "JTTY") drawJttyLabels (painter1, true);
  if(m_mode != "JTTY" && m_line == painter1.fontMetrics ().height () && m_timestamp!=0) {
    painter1.setPen(Qt::white);
    QString t;
    if(m_nUTC<0) {
      auto start = qt_truncate_date_time_to (QDateTime::currentDateTimeUtc(), m_TRperiod * 1e3)
        .toString (m_TRperiod < 60. ? "hh:mm:ss" : "hh:mm");
      t = QString {"%1    %2"}.arg (start, m_rxBand);
    } else {
      auto hr = m_nUTC / 10000;
      auto start = QTime {hr, (m_nUTC - 10000 * hr) / 100, m_nUTC % 100}
         .toString ((m_TRperiod < 60.0) or (m_mode=="JTTY") ? "hh:mm:ss" : "hh:mm");
      t = QString {"%1    %2"}.arg (start).arg (m_rxBand);
    }
    QRect const rect{5, 0, m_scale.width()-10, painter1.fontMetrics().height()};
    painter1.drawText(rect, (m_timestamp==2 ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignTop, t);
  }

  if(m_mode=="JT4" or (m_mode=="Q65" and m_nSubMode>=3)) {
    DrawOverlay();
    QPen pen3(Qt::yellow);                     //Mark freqs of JT4/Q65 single-tone msgs
    painter2D.setPen(pen3);
    Font.setWeight(QFont::Bold);
    painter2D.setFont(Font);
    int x1=XfromFreq(m_rxFreq);
    y=0.25*m_h2;
    painter2D.drawText(x1-4,y,"T");
    x1=XfromFreq(m_rxFreq+250);
    painter2D.drawText(x1-4,y,"M");
    x1=XfromFreq(m_rxFreq+500);
    painter2D.drawText(x1-4,y,"R");
    x1=XfromFreq(m_rxFreq+750);
    painter2D.drawText(x1-4,y,"73");
  }

  if(bRed and m_bQ65_Sync) {      //Plot the Q65 orange (current) and red (average) sync curves
    int k=0;
    int k2=0;
    std::ifstream f;
    f.open(m_redFile.toLatin1());
    if(f) {
      int x,y;
      float freq,xdt,smin,smax,sync_avg,sync_current;
      f >> xdt >> smin >> smax;
      if(f) {
        for(int i=0; i<99999; i++) {
          f >> freq >> sync_avg >> sync_current;
          if(!f or f.eof() or k>=MAX_SCREENSIZE or k2>=MAX_SCREENSIZE) break;
          x=XfromFreq(freq);
          // Plot the red curve only if we have averaged 2 or more Rx sequences.
          if(sync_avg > -99.0 and (smin!=0.0 or smax != 0.0)) {
            y=m_h2*(0.9 - 0.09*gain2d*gain2d*sync_avg) - m_plot2dZero - 10;
            LineBuf2[k2].setX(x);                            //Red sync curve
            LineBuf2[k2].setY(y);
            k2++;
          }
          y=m_h2*(0.9 - 0.09*gain2d*gain2d*sync_current) - m_plot2dZero;
          LineBuf3[k].setX(x);                            //Orange sync curve
          LineBuf3[k].setY(y);
          k++;
        }
      }
      f.close();
      QPen pen0(Qt::red,2);
      painter2D.setPen(pen0);
      if(smin!=0.0 or smax != 0.0) {
        painter2D.drawPolyline(LineBuf2,k2);
      }
      pen0.setColor("orange");
      painter2D.setPen(pen0);
      painter2D.drawPolyline(LineBuf3,k);
      QString t;
      t = t.asprintf("DT = %6.2f",xdt);
      painter2D.setPen(Qt::white);
      Font.setWeight(QFont::Bold);
      painter2D.setFont(Font);
      painter2D.drawText(m_scale.width()-100,m_h2/2,t);
    }
  }

  if(m_bTotalPower and m_pdB>1.0) {
    painter2D.setPen(Qt::green);
    int const nTotalPower = totalPowerStep ();   // voce 397 C9: stessi passi di prima, raccolti nella lambda
    painter2D.drawPolyline(LineBuf4,nTotalPower);
  }

  refresh ();                                    //trigger a new paintEvent
  m_bScaleOK=true;
}

void CPlotter::drawRed(int ia, int ib, float swide[])
{
  m_ia=ia;
  m_ib=ib;
  draw(swide,false,true);
}

void CPlotter::replot()
{
  resizeEvent(NULL);
}

void CPlotter::drawSavedWaterfall()
{
  if(m_bReplot) return;
  // IC8TEM-Claude (12/12, voce 397 C9, IC8TEM: «Decodifica più leggera»): nascosta (ridimensionamento, cambio di
  // guadagno o di riferimento a finestra chiusa) non serve rifare ora le righe: si rifanno una volta in showEvent
  if (nbmHidden ()) {m_nbmNeedRebuild = true; m_nbmFullRebuild = true; return;}
  int waterfallWidth = m_WaterfallPixmap.width();
  if(waterfallWidth<1) return;
  m_replotRow.resize(waterfallWidth);
  m_bReplot=true;
  for(int irow=0; irow<m_h1; irow++) {
    m_j=irow;
    plotsave_(m_replotRow.data(),&waterfallWidth,&m_h1,&irow);
    draw(m_replotRow.data(),false,false);
  }
  if (m_h1 > 0) nbmReplot2DEnd ();   // voce 550: la copia dello strato una volta sola (fuori dal Q65)
  if(m_mode=="Q65" and m_bQ65_Sync) {
    draw(m_replotRow.data(),false,true);
  }
  if (m_mode == "JTTY") {
    QPainter painter (&m_WaterfallPixmap);
    drawJttyLabels (painter, false);
  }
  refresh ();                                    //trigger a new paintEvent
  m_bReplot=false;
}

// IC8TEM-Claude (20/12, voce 550): fine di un rifacimento con m_bReplot. Prima ogni riga rifatta (fuori dal Q65) copiava
// lo strato dello spettro e consumava i segnali m_bFirst, m_bResized, m_rxFreq0 e m_mode0; alla fine restava la copia
// dello strato senza curva. Qui la stessa cosa una volta sola, con le stesse condizioni della prima riga di prima.
void CPlotter::nbmReplot2DEnd ()
{
  if (!m_bReplot || m_mode == "Q65") return;   // nel Q65 draw () lo fa ancora a ogni riga, come prima
  if (m_bFirst or !m_bQ65_Sync or m_mode != m_mode0 or m_bResized or m_rxFreq != m_rxFreq0)
    {
      nbmReset2D ();
      m_bFirst = false;
      m_bResized = false;
      m_rxFreq0 = m_rxFreq;
    }
  m_mode0 = m_mode;
}

// IC8TEM-Claude (12/12, voce 397 C9, IC8TEM: «Decodifica più leggera»): «nascosta» secondo gli eventi di Qt (hideEvent
// arriva anche quando la finestra si riduce a icona, showEvent quando torna) e confermato dallo stato del widget: se
// un evento mancasse si disegna come prima, mai una cascata ferma per errore
bool CPlotter::nbmHidden () const
{
  return m_nbmHiddenByEvent && (!isVisible () || window ()->isMinimized ());
}

void CPlotter::showEvent (QShowEvent * event)
{
  QFrame::showEvent (event);
  m_nbmHiddenByEvent = false;
  if (m_nbmNeedRebuild) nbmRebuildAfterHidden (true);
}

void CPlotter::hideEvent (QHideEvent * event)
{
  QFrame::hideEvent (event);
  m_nbmHiddenByEvent = true;
}

// Rifa' le righe saltate dall'archivio di plotsave (una volta sola). drawSavedWaterfall () conta anche le righe rifatte
// in m_line e lascia m_j sull'ultima: si rimettono com'erano, cosi' l'ora UTC e la prossima drawRed cadono dove
// sarebbero cadute senza la pausa. redraw2D: rifa' anche la curva dello spettro sotto la cascata (la ricostruzione
// la lascia vuota fuori dal Q65, come fa gia' WideGraph::replot dopo replot ()), con la riga piu' recente salvata.
void CPlotter::nbmRebuildAfterHidden (bool redraw2D)
{
  m_nbmNeedRebuild = false;
  qint32 const line = m_line;
  qint32 const j = m_j;
  int const skipped = m_nbmSkippedRows;
  int const waterfallWidth0 = m_WaterfallPixmap.width ();
  // IC8TEM-Claude (12/12, voce 397 C9, revisione): rifare TUTTA la cascata cancellava anche le ore UTC disegnate prima
  // di nasconderla (in replot draw () esce prima delle scritte). Se mancano solo righe nuove la cascata scorre di
  // quelle righe e si rifanno solo quelle: le ore gia' scritte restano. Tutta la cascata solo se era gia' da rifare
  // (ridimensionamento, guadagno...: come prima), nel Q65 (righe rosse) e in JTTY (etichette proprie)
  if (!m_nbmFullRebuild && skipped > 0 && skipped < m_h1 && m_mode != "Q65" && m_mode != "JTTY"
      && waterfallWidth0 > 0 && !m_bReplot) {
    m_nbmSkippedRows = 0;
    m_WaterfallPixmap.scroll (0, skipped, 0, 0, std::min (waterfallWidth0, std::max (1, m_scale.width ())), m_h1);
    m_replotRow.resize (waterfallWidth0);
    int width = waterfallWidth0;
    m_bReplot = true;
    for (int irow = 0; irow < skipped; ++irow) {
      m_j = irow;
      plotsave_ (m_replotRow.data (), &width, &m_h1, &irow);
      draw (m_replotRow.data (), false, false);
    }
    nbmReplot2DEnd ();   // voce 550
    m_bReplot = false;
    refresh ();
  } else {
    m_nbmSkippedRows = 0;
    m_nbmFullRebuild = false;
    drawSavedWaterfall ();
    if (m_nbmNeedRebuild) {                      // ancora nascosta: rimandata di nuovo, tutta
      m_nbmFullRebuild = true;
      m_line = line;
      m_j = j;
      return;
    }
  }
  m_line = line;
  m_j = j;
  if (redraw2D && m_mode != "Q65") {
    int waterfallWidth = m_WaterfallPixmap.width ();
    if (waterfallWidth < 1 || m_h1 < 1) return;
    m_replotRow.resize (waterfallWidth);
    int irow = 0;
    plotsave_ (m_replotRow.data (), &waterfallWidth, &m_h1, &irow);
    draw (m_replotRow.data (), false, false);
  }
}

void CPlotter::setJttySpectrum (
    std::array<float, JttySpectrumFrame::BinCount> const& cumulative,
    std::array<float, JttySpectrumFrame::BinCount> const& linearAverage)
{
  m_jttyCumulative = cumulative;
  m_jttyLinearAverage = linearAverage;
}

void CPlotter::drawJttyLabels (QPainter& painter, bool newestOnly)
{
  if (!m_timestamp) return;
  painter.setPen (Qt::white);
  int const count = newestOnly ? std::min (1, m_jttyRows.size ()) : m_jttyRows.size ();
  for (int row = 0; row < count; ++row) {
    auto const& saved = m_jttyRows[row];
    if (!saved.audio.reception || (!saved.timestamp && !saved.audio.gap)) continue;
    QString label = QDateTime::fromMSecsSinceEpoch (saved.audio.utcEndMs, Qt::UTC).toString ("hh:mm:ss");
    // IC8TEM-Claude (20/12, voce 544): da WSJT-X 0c95e89 (niente «Input interrupted» a fine WAV)
    if (saved.audio.gap && !saved.audio.endOfFile) label += "  " + tr ("Input interrupted");
    QRect const rect {5, row, m_scale.width () - 10, painter.fontMetrics ().height ()};
    painter.drawText (rect, (m_timestamp == 2 ? Qt::AlignRight : Qt::AlignLeft) | Qt::AlignTop, label);
  }
}

// IC8TEM-Claude (20/12, voce 544): da WSJT-X 95d42a3 (callsign labels), 7d57da0 (striscia sopra lo spettro),
// 49133fe (10 pt), 286560b (niente barra sopra le etichette), 2dfa1ec (fondo scuro solo sotto ogni etichetta)
// e 15de7da (un solo font per disposizione e disegno). In NBMODES la cascata parte da y = 0 (scala in basso).
// Voce 848: con la scala in alto parte sotto la scala, alta 30 px.
int CPlotter::waterfallTop () const
{
  return m_scaleOnTop ? 30 : 0;
}

int CPlotter::callStripTop () const
{
  // NBMODES: lo spettro parte da m_h1 - 30 (paintTo), sopra la scala delle frequenze in basso
  return waterfallTop () + std::max (0, m_h1 - 30 - callStripHeight);
}

void CPlotter::setCallLabels (QVector<WaterfallCalls::Label> const& labels)
{
  if (labels.size () == m_callLabels.size ()) {
    bool same = true;
    for (int i = 0; i < labels.size () && same; ++i) {
      same = labels[i].call == m_callLabels[i].call && labels[i].freq == m_callLabels[i].freq
        && labels[i].kind == m_callLabels[i].kind;
    }
    if (same) {
      m_callLabels = labels;   // voce 737: stesse scritte, ma la riga del doppio clic puo' essere quella nuova
      return;
    }
  }
  m_callLabels = labels;
  m_callStripDirty = true;
  if (labels.isEmpty ()) m_callStrip = {};
  if (hasCallStrip ()) refresh ();
}

// IC8TEM-Claude (23/12, voce 737, IC8TEM: «Sì, spente di serie»): nominativi sopra i segnali in FT8 e FT4
void CPlotter::setNbmDecodeCalls (bool on)
{
  if (on == m_nbmDecodeCalls) return;
  m_nbmDecodeCalls = on;
  m_callStripDirty = true;
  refresh ();
}

WaterfallCalls::Label CPlotter::nbmLabelAt (QPoint const& pos) const
{
  if (hasCallStrip ())
    for (auto const& p : layoutCallLabels ())
      if (callLabelBox (p.rect).contains (pos)) return p.label;
  return {};
}

// The one font of the call labels: layout (and so the click boxes) and drawing
// both use it, so the boxes always match the drawn text.
QFont CPlotter::callLabelFont ()
{
  QFont font ("Arial");
  font.setPointSize (10);       // two rows in a 32 px strip
  font.setBold (true);
  return font;
}

QVector<CPlotter::PlacedCall> CPlotter::layoutCallLabels () const
{
  if (!hasCallStrip ()) return {};              // JTTY, e FT8/FT4 se accese (voce 737)
  QFontMetrics const fm {callLabelFont ()};
  int const width = m_scale.width ();
  if (width <= 0 || !(m_scale.hzPerPixel () > 0.0)) return {};
  int const rowHeight = callStripHeight / 2;
  auto const placed = WaterfallCalls::place (
      m_callLabels,
      [this] (double f) {return m_scale.unclampedXFromFreqHz (f);},   // voce 726: fuori dallo spettro niente etichetta sul bordo
      [&fm] (QString const& call) {return double (fm.horizontalAdvance (call));},
      width);
  QVector<PlacedCall> out;
  for (auto const& p : placed) {
    auto const& label = m_callLabels[p.index];
    int const w = fm.horizontalAdvance (label.call);
    int const x = int (p.xCentre) - w / 2;
    out.append ({label, QRect (x, callStripTop () + p.row * rowHeight, w, rowHeight)});
  }
  return out;
}

QStringList CPlotter::shownCallLabels () const
{
  QStringList calls;
  for (auto const& p : layoutCallLabels ()) calls << p.label.call;
  return calls;
}

QRect CPlotter::callLabelBox (QRect const& textRect)
{
  return textRect.adjusted (-3, 0, 3, 0);       // the text plus a little room, under the 4 px gap
}

bool CPlotter::isOnCallLabel (QPoint const& pos) const
{
  if (!hasCallStrip ()) return false;
  for (auto const& p : layoutCallLabels ()) {
    if (callLabelBox (p.rect).contains (pos)) return true;
  }
  return false;
}

QRect CPlotter::callLabelRect (QString const& call) const
{
  for (auto const& p : layoutCallLabels ()) {
    if (p.label.call == call) return p.rect;
  }
  return {};
}

void CPlotter::drawCallStrip (QPainter& painter)
{
  if (m_callLabels.isEmpty () || m_scale.width () <= 0) return;
  // IC8TEM-Claude (23/12, voce 737): con la banda piena di FT8 scrivere 25 nominativi a ogni disegno costa quasi 1 ms
  qreal const ratio = painter.device () ? painter.device ()->devicePixelRatioF () : 1.;
  QSize const size = QSize (m_scale.width (), callStripHeight) * ratio;
  double const x0 = m_scale.unclampedXFromFreqHz (0.), x1 = m_scale.unclampedXFromFreqHz (5000.);
  int const top = callStripTop ();
  if (m_callStripDirty || m_callStrip.size () != size || x0 != m_callStripX0 || x1 != m_callStripX1) {
    m_callStrip = QPixmap {size};
    m_callStrip.setDevicePixelRatio (ratio);
    m_callStrip.fill (Qt::transparent);
    QPainter strip {&m_callStrip};
    strip.setFont (callLabelFont ());
    for (auto const& p : layoutCallLabels ()) {
      QColor colour {0xe0, 0xe0, 0xe0};
      switch (p.label.kind) {
      case WaterfallCalls::Kind::Me: colour = QColor (0xff, 0x70, 0x70); break;
      case WaterfallCalls::Kind::Own: colour = QColor (0xff, 0xe0, 0x60); break;
      case WaterfallCalls::Kind::Cq: colour = QColor (0x5e, 0xe0, 0x5e); break;
      case WaterfallCalls::Kind::Other: break;
      }
      // Only the label has a dark background; the waterfall shows between labels.
      auto const rect = p.rect.translated (0, -top);
      strip.fillRect (callLabelBox (rect), QColor (0x18, 0x18, 0x18, 0xe0));
      strip.setPen (colour);
      strip.drawText (rect, Qt::AlignCenter, p.label.call);
    }
    m_callStripDirty = false;
    m_callStripX0 = x0;
    m_callStripX1 = x1;
  }
  painter.drawPixmap (0, top, m_callStrip);
}

void CPlotter::DrawOverlay()                   //DrawOverlay()
{
  if(m_OverlayPixmap.isNull()) return;
  if(m_WaterfallPixmap.isNull()) return;
  auto const grid = m_scale.gridLayout();
  int x,y,x1,x2,x3,x4,x5,x6;

  QPen penOrange(QColor(255,165,0),3);
  QPen penGreen(QColor(15,153,105), 3);        //Mark Tol range or BW with dark green line
  if(m_useDarkStyle) penGreen.setBrush(Qt::green);   // lighter green for dark style
  QPen penRed(Qt::red, 3);                     //Mark Tx freq with red
  QPainter painter(&m_OverlayPixmap);
  painter.setBackground (palette ().brush (backgroundRole ()));
  int const overlayRight = drawablePixel(m_OverlayPixmap.width(), m_OverlayPixmap.width());
  int const overlayBottom = drawablePixel(m_OverlayPixmap.height(), m_OverlayPixmap.height());
  QLinearGradient gradient(0, 0, 0 ,m_h2);     //fill background with gradient
  gradient.setColorAt(1, Qt::black);
  gradient.setColorAt(0, Qt::darkBlue);
  painter.setBrush(gradient);
  painter.drawRect(0, 0, overlayRight, overlayBottom);
  painter.setBrush(Qt::SolidPattern);

  if(!m_bTotalPower) {
    for( int i=1; i<grid.overlayDivisionCount; i++) { //draw vertical grids
      x = int(i*grid.pixelsPerDivision) - grid.verticalGridOffsetPixels;
      if(x >= 0 and x<=m_scale.width()) {
        painter.setPen(QPen(Qt::white, 1,Qt::DotLine));
        x = drawablePixel(x, m_OverlayPixmap.width());
        painter.drawLine(x, 0, x , overlayBottom);
      }
    }
  }

  painter.setPen(QPen(Qt::white, 1,Qt::DotLine));
  if(m_bTotalPower) painter.setPen(QPen(Qt::white, 1,Qt::DashLine));
  for( int i=1; i<VERT_DIVS; i++) {                 //draw horizontal grids
    y = int(i*m_vpixperdiv);
    if(m_bTotalPower) {
        painter.drawLine(15, y, overlayRight, y);
    } else {
        painter.drawLine(0, y, overlayRight, y);
    }
  }

  if(m_bTotalPower) {
    painter.setPen(QPen(Qt::white));
    for( int i=1; i<VERT_DIVS; i++) {               //draw horizontal grids
      y = int(i*m_vpixperdiv);
      painter.drawText(0,y+5,QString::number(10*(VERT_DIVS-i) + 20));
    }
  }

  if(m_bTotalPower and m_h2>100) {
    painter.setPen(QPen(Qt::white, 1,Qt::DotLine));
    for( int i=1; i<5*VERT_DIVS; i++) {             //draw horizontal 2 dB grids
      if(i%5 > 0) {
        y = int(0.2*i*m_vpixperdiv);
        painter.drawLine(0, y, overlayRight, y);
      }
    }
  }

  QRect rect0;
  QPainter painter0(&m_ScalePixmap);
  painter0.setBackground (palette ().brush (backgroundRole ()));
  int const scaleRight = drawablePixel(m_scale.width(), m_ScalePixmap.width());
  int const scaleBottom = drawablePixel(m_ScalePixmap.height(), m_ScalePixmap.height());

  //create Font to use for scales
  QFont Font("Arial");
  Font.setPointSize(12);
  Font.setWeight(QFont::Normal);
  painter0.setFont(Font);
  if (m_useDarkStyle) {
      painter0.setPen(Qt::white);
  } else {
      painter0.setPen(Qt::black);
  }

  if (m_useDarkStyle) {
      m_ScalePixmap.fill(Qt::black);
  } else {
      m_ScalePixmap.fill(Qt::white);
  }
  painter0.drawRect(0, 0, scaleRight, scaleBottom);
//draw tick marks on upper scale
  for( int i=0; i<grid.scaleDivisionCount; i++) {    //major ticks
    x = (int)((grid.firstMajorDivisionOffset+i)*grid.pixelsPerDivision);
    painter0.drawLine(drawablePixel(x, m_ScalePixmap.width()), 18,
                      drawablePixel(x, m_ScalePixmap.width()), scaleBottom);
  }
  for( int i=1; i<grid.minorDivisionCount*grid.scaleDivisionCount; i++) { //minor ticks
    x = i*grid.pixelsPerDivision/grid.minorDivisionCount;
    painter0.drawLine(drawablePixel(x, m_ScalePixmap.width()), 24,
                      drawablePixel(x, m_ScalePixmap.width()), scaleBottom);
  }

  //draw frequency values
  // IC8TEM-Claude (17/12, voce 463, IC8TEM: «lo voglio che si restringa anche a 3000 Hz»): a 1024 px (0-3000 Hz con
  // 4 Bins/Pixel) la scritta «3000» usciva a meta' dal bordo: ora si sposta dentro, e non si scrive se toccherebbe
  // la precedente o se la sua tacca e' fuori dall'asse
  {
    QVector<int> widths;
    for (auto const& text : grid.labels) widths << painter0.fontMetrics ().horizontalAdvance (text);
    auto const lefts = WaterfallScale::axisLabelLefts (grid, widths, m_scale.width ());
    for (int i = 0; i < lefts.size (); ++i) {
      if (lefts[i] < 0) continue;
      rect0.setRect (lefts[i], 0, widths[i], 20);
      painter0.drawText (rect0, Qt::AlignHCenter|Qt::AlignVCenter, grid.labels[i]);
    }
  }

  float bw=9.0*12000.0/m_nsps;               //JT9
  if(m_mode=="FT4") bw=3*12000.0/576.0;      //FT4  ### (3x, or 4x???) ###
  if(m_mode=="FT8") bw=7*12000.0/1920.0;     //FT8
  if(m_mode=="JTTY") bw=3*12000.0/384.0;     //JTTY
  if(m_mode.startsWith("FST4")) {
    int h=int(pow(2.0,m_nSubMode));
    int nsps=800;
    if(m_TRperiod==30) nsps=1680;
    if(m_TRperiod==60) nsps=4000;
    if(m_TRperiod==120) nsps=8400;
    if(m_TRperiod==300) nsps=21504;
    if(m_TRperiod==900) nsps=66560;
    if(m_TRperiod==1800) nsps=134400;
    float baud=12000.0/nsps;
    bw=3.0*h*baud;
  }
  if(m_mode=="JT4") {                        //JT4
    bw=3*11025.0/2520.0;                     //Max tone spacing (3/4 of actual BW)
    if(m_nSubMode==1) bw=2*bw;
    if(m_nSubMode==2) bw=4*bw;
    if(m_nSubMode==3) bw=9*bw;
    if(m_nSubMode==4) bw=18*bw;
    if(m_nSubMode==5) bw=36*bw;
    if(m_nSubMode==6) bw=72*bw;

    painter0.setPen(penGreen);
    x1=XfromFreq(m_rxFreq-m_tol);
    x2=XfromFreq(m_rxFreq+m_tol);
    painter0.drawLine(drawablePixel(x1, m_ScalePixmap.width()), scaleBottom,
                      drawablePixel(x2, m_ScalePixmap.width()), scaleBottom);
    for(int i=0; i<4; i++) {
      x1=XfromFreq(m_rxFreq+bw*i/3.0);
      int j=24;
      if(i==0) j=18;
      painter0.drawLine(drawablePixel(x1, m_ScalePixmap.width()), j,
                        drawablePixel(x1, m_ScalePixmap.width()), scaleBottom);
    }
    painter0.setPen(penRed);
    for(int i=0; i<4; i++) {
      x1=XfromFreq(m_txFreq+bw*i/3.0);
      painter0.drawLine(drawablePixel(x1, m_ScalePixmap.width()), 12,
                        drawablePixel(x1, m_ScalePixmap.width()), 18);
    }
  }

  if(m_mode=="JT9" and m_nSubMode>0) {     //JT9
    bw=8.0*12000.0/m_nsps;
    if(m_nSubMode==1) bw=2*bw;   //B
    if(m_nSubMode==2) bw=4*bw;   //C
    if(m_nSubMode==3) bw=8*bw;   //D
    if(m_nSubMode==4) bw=16*bw;  //E
    if(m_nSubMode==5) bw=32*bw;  //F
    if(m_nSubMode==6) bw=64*bw;  //G
    if(m_nSubMode==7) bw=128*bw; //H
  }

  if(m_mode=="Q65") {                      //Q65
    int h=int(pow(2.0,m_nSubMode));
    int nsps=1800;
    if(m_TRperiod==30) nsps=3600;
    if(m_TRperiod==60) nsps=7200;
    if(m_TRperiod==120) nsps=16000;
    if(m_TRperiod==300) nsps=41472;
    float baud=12000.0/nsps;
    bw=65.0*h*baud;
  }
  if(m_mode=="JT65") {                     //JT65
    bw=65.0*11025.0/4096.0;
    if(m_nSubMode==1) bw=2*bw;   //B
    if(m_nSubMode==2) bw=4*bw;   //C
  }

  painter0.setPen(penGreen);
  if(m_mode=="WSPR") {
    x1=XfromFreq(1400);
    x2=XfromFreq(1600);
    painter0.drawLine(drawablePixel(x1, m_ScalePixmap.width()), 26,
                      drawablePixel(x2, m_ScalePixmap.width()), 26);
  }

  if(m_mode=="FST4W") {
    x1=XfromFreq(m_rxFreq-m_tol);
    x2=XfromFreq(m_rxFreq+m_tol);
    painter0.drawLine(drawablePixel(x1, m_ScalePixmap.width()), 26,
                      drawablePixel(x2, m_ScalePixmap.width()), 26);
  }

  if(m_mode=="FreqCal") {                   //FreqCal
    x1=XfromFreq(m_rxFreq-m_tol);
    x2=XfromFreq(m_rxFreq+m_tol);
    painter0.drawLine(drawablePixel(x1, m_ScalePixmap.width()), scaleBottom,
                      drawablePixel(x2, m_ScalePixmap.width()), scaleBottom);
    x1=XfromFreq(m_rxFreq);
    painter0.drawLine(drawablePixel(x1, m_ScalePixmap.width()), 24,
                      drawablePixel(x1, m_ScalePixmap.width()), scaleBottom);
  }

  int yh=5;
  int yTxTop=12;
  int yRxBottom=yTxTop + 2*yh + 4;
  if(m_mode=="JT9" or m_mode=="JT65" or m_mode=="Q65" or m_mode=="FT8"
     or m_mode=="FT4" or m_mode.startsWith("FST4") or m_mode=="JTTY") {

    if(m_mode=="FST4" and !m_bSingleDecode) {
      x1=XfromFreq(m_nfa);
      x2=XfromFreq(m_nfb);
      painter0.drawLine(drawablePixel(x1, m_ScalePixmap.width()), 25,
                        drawablePixel(x1 + 5, m_ScalePixmap.width()), scaleBottom);
      painter0.drawLine(drawablePixel(x1, m_ScalePixmap.width()), 25,
                        drawablePixel(x1 + 5, m_ScalePixmap.width()), 20);
      painter0.drawLine(drawablePixel(x2, m_ScalePixmap.width()), 25,
                        drawablePixel(x2 - 5, m_ScalePixmap.width()), scaleBottom);
      painter0.drawLine(drawablePixel(x2, m_ScalePixmap.width()), 25,
                        drawablePixel(x2 - 5, m_ScalePixmap.width()), 20);
    }

    if(m_mode=="Q65" or m_mode=="JTTY" or (m_mode=="JT65" and m_bVHF) or
            (m_mode=="FT8" and m_bSuperHound)) {
      painter0.setPen(penGreen);
      x1=XfromFreq(m_rxFreq-m_tol);
      x2=XfromFreq(m_rxFreq+m_tol);
      painter0.drawLine(drawablePixel(x1, m_ScalePixmap.width()), 26,
                        drawablePixel(x2, m_ScalePixmap.width()), 26);
      x1=XfromFreq(m_rxFreq);
      painter0.drawLine(drawablePixel(x1, m_ScalePixmap.width()), 20,
                        drawablePixel(x1, m_ScalePixmap.width()), 26);

      if(m_mode=="JT65") {
        painter0.setPen(penOrange);
        x3=XfromFreq(m_rxFreq+20.0*bw/65.0);    //RO
        painter0.drawLine(drawablePixel(x3, m_ScalePixmap.width()), 20,
                          drawablePixel(x3, m_ScalePixmap.width()), 26);
        x4=XfromFreq(m_rxFreq+30.0*bw/65.0);    //RRR
        painter0.drawLine(drawablePixel(x4, m_ScalePixmap.width()), 20,
                          drawablePixel(x4, m_ScalePixmap.width()), 26);
        x5=XfromFreq(m_rxFreq+40.0*bw/65.0);    //73
        painter0.drawLine(drawablePixel(x5, m_ScalePixmap.width()), 20,
                          drawablePixel(x5, m_ScalePixmap.width()), 26);
      }
      painter0.setPen(penGreen);
      x6=XfromFreq(m_rxFreq+bw);             //Highest tone
      if(m_mode=="FT8" and m_bSuperHound) x6=XfromFreq(m_rxFreq+1500.0);
      painter0.drawLine(drawablePixel(x6, m_ScalePixmap.width()), 20,
                        drawablePixel(x6, m_ScalePixmap.width()), 26);

    } else {
      // Draw the green goal post
      painter0.setPen(penGreen);
      x1=XfromFreq(m_rxFreq);
      x2=XfromFreq(m_rxFreq+bw);
      painter0.drawLine(drawablePixel(x1, m_ScalePixmap.width()), yRxBottom-yh,
                        drawablePixel(x1, m_ScalePixmap.width()), yRxBottom);
      painter0.drawLine(drawablePixel(x1, m_ScalePixmap.width()), yRxBottom,
                        drawablePixel(x2, m_ScalePixmap.width()), yRxBottom);
      painter0.drawLine(drawablePixel(x2, m_ScalePixmap.width()), yRxBottom-yh,
                        drawablePixel(x2, m_ScalePixmap.width()), yRxBottom);
      if(m_mode.startsWith("FST4")) {
        x1=XfromFreq(m_rxFreq-m_tol);
        x2=XfromFreq(m_rxFreq+m_tol);
        painter0.drawLine(drawablePixel(x1, m_ScalePixmap.width()), 26,
                          drawablePixel(x2, m_ScalePixmap.width()), 26);
      }
    }
  }

  m_nbmBarRectsDirty = true;   // voce 809
  QPainter overPainter(&m_DialOverlayPixmap);
  if (m_bars) {
    if (!overPainter.isActive()) overPainter.begin(this);
    overPainter.setCompositionMode(QPainter::CompositionMode_Source);
    overPainter.fillRect(0, 0, m_Size.width(), m_h, Qt::transparent);
  }
  // IC8TEM-Claude (22/12, voce 657): linee RX e TX intere, o solo un segno accanto alle etichette RX e TX (alte fino a 26 px).
  // I segni sulla scala restano. Vale anche con la GPU, che stende questo stesso strato (paintTo)
  int const barBottom = drawablePixel (m_barsOnTop ? 26 : m_h, m_h);

  if(m_mode.startsWith("FT") or m_mode.startsWith("JT") or m_mode=="Q65" or m_mode.startsWith("FST4")) {
    x1=XfromFreq(m_rxFreq);
    if(m_mode=="FT8" and m_bSuperHound) {
      x2=XfromFreq(m_rxFreq+1500);
    } else {
      x2=XfromFreq(m_rxFreq+bw);
    }
    if (m_bars) {
      overPainter.setPen(Qt::green);                   // Rx bars
      overPainter.drawLine(drawablePixel(x1, m_DialOverlayPixmap.width()), 0,
                           drawablePixel(x1, m_DialOverlayPixmap.width()), barBottom);
      overPainter.drawLine(drawablePixel(x2, m_DialOverlayPixmap.width()), 0,
                           drawablePixel(x2, m_DialOverlayPixmap.width()), barBottom);
    }
  }

  // red bars
  if(m_mode.startsWith("FT") or m_mode.startsWith("JT") or m_mode=="Q65" or m_mode.startsWith("FST4")
     or m_mode.mid(0,4)=="WSPR") {
    x1=XfromFreq(m_txFreq);
    x2=XfromFreq(m_txFreq+bw);
    if(m_mode=="FT8" and m_bSuperFox) x2=XfromFreq(m_txFreq+1500.0);
    if(m_mode=="WSPR") {
      bw=4*12000.0/8192.0;                  //WSPR
      x1=XfromFreq(m_txFreq-0.5*bw); x2=XfromFreq(m_txFreq+0.5*bw);
    }
    if (m_bars) {
      overPainter.setPen(Qt::red);                   // Tx bars
      overPainter.drawLine(drawablePixel(x1, m_DialOverlayPixmap.width()), 0,
                           drawablePixel(x1, m_DialOverlayPixmap.width()), barBottom);
      overPainter.drawLine(drawablePixel(x2, m_DialOverlayPixmap.width()), 0,
                           drawablePixel(x2, m_DialOverlayPixmap.width()), barBottom);
    }
  }

  // red goal post
  if(m_mode=="JT9" or m_mode=="JT65" or m_mode.mid(0,4)=="WSPR" or m_mode=="Q65"
     or m_mode=="FT8" or m_mode=="FT4" or m_mode.startsWith("FST4") or m_mode=="JTTY") {
    painter0.setPen(penRed);
    x1=XfromFreq(m_txFreq);
    if(m_mode=="FT8" and m_bSuperFox) {
      x2=XfromFreq(m_txFreq+1500.0);
    } else {
      x2=XfromFreq(m_txFreq+bw);
    }
    if(m_mode=="WSPR") {
      bw=4*12000.0/8192.0;                  //WSPR
      x1=XfromFreq(m_txFreq-0.5*bw);
      x2=XfromFreq(m_txFreq+0.5*bw);
    }
    // Draw the red goal post
    x1 = drawablePixel(x1, m_ScalePixmap.width());
    x2 = drawablePixel(x2, m_ScalePixmap.width());
    painter0.drawLine(x1,yTxTop,x1,yTxTop+yh);
    painter0.drawLine(x1,yTxTop,x2,yTxTop);
    painter0.drawLine(x2,yTxTop,x2,yTxTop+yh);
  }

  // NBMODES-IC8TEM (bozzetto Multi Answer 4): una tacca per slot in TX (colore = passo del QSO)
  // e una tratteggiata grigia per chi e' in coda, con l'etichetta in alto
  // IC8TEM-Claude (11/12, voce 196): anche in Q65 (le tacche le mette solo la MA del Q65 Pile-up)
  if (m_bars && overPainter.isActive () && !m_nbmMarks.isEmpty () && (m_mode == "FT8" || m_mode == "FT4" || m_mode == "Q65"))
    {
      QPainter& mp = overPainter;
      mp.save ();
      mp.setCompositionMode (QPainter::CompositionMode_SourceOver);
      mp.setRenderHint (QPainter::Antialiasing, false);
      int const bottom = drawablePixel (m_h, m_h);
      QFont f = mp.font ();
      f.setPixelSize (11);
      QFontMetrics const fm {f};
      int row = 0;
      m_nbmMarkBoxes.clear ();
      m_nbmMarkLabels.clear ();
      for (auto const& mk : m_nbmMarks)
        {
          int const xa = drawablePixel (XfromFreq (mk.hz), m_DialOverlayPixmap.width ());
          int const xb = drawablePixel (XfromFreq (mk.hz + (m_mode == "FT4" ? 83.3 : 50.0)), m_DialOverlayPixmap.width ());
          QColor edge {mk.color};
          if (mk.dashed)
            {
              mp.setPen (QPen {QColor {0xaa, 0xb4, 0xc8}, 1, Qt::DashLine});
              mp.drawLine (xa, 0, xa, bottom);
              mp.drawLine (xb, 0, xb, bottom);
            }
          else
            {
              QColor fill {edge};
              fill.setAlpha (45);
              mp.fillRect (QRect {xa, 0, qMax (2, xb - xa), bottom}, fill);
              mp.setPen (QPen {edge, 2});
              mp.drawLine (xa, 0, xa, bottom);
              mp.drawLine (xb, 0, xb, bottom);
            }
          // etichette su tre righe sfalsate, per non sovrapporsi
          mp.setFont (f);
          int const w = fm.horizontalAdvance (mk.text) + 10;
          int const y = 4 + (row++ % 3) * 18 + (mk.dashed ? 54 : 0);
          QRect box {qBound (0, xa - 3, qMax (0, m_DialOverlayPixmap.width () - w)), y, w, 16};
          QColor bg = mk.dashed ? QColor {40, 50, 70, 215} : edge;
          mp.setPen (Qt::NoPen);
          mp.setBrush (bg);
          mp.drawRoundedRect (box, 3, 3);
          mp.setPen (mk.dashed ? QColor {0xd5, 0xdc, 0xea} : QColor {Qt::white});
          mp.drawText (box, Qt::AlignCenter, mk.text);
          m_nbmMarkBoxes << QRect {xa - 2, 0, xb - xa + 4, bottom};
          m_nbmMarkLabels << box;
        }
      mp.restore ();
    }

  // NBMODES-IC8TEM (bozzetto Spettro): finestra FTOL tratteggiata attorno a RX ed
  // etichette "RX 1500" verde e "TX 1560" rossa in alto sul waterfall
  if (m_bars && overPainter.isActive ())
    {
      overPainter.setCompositionMode (QPainter::CompositionMode_SourceOver);
      int const h = m_h;
      bool const tolMode = m_mode == "Q65" || m_mode == "JT65" || m_mode == "MSK144" || m_mode == "FSK441"
        || m_mode == "JTMS" || m_mode == "ISCAT" || m_mode == "JT6M" || m_mode == "MSKMS";
      // IC8TEM-Claude (11/12, voce 178, proposta 15): in FSK441 la radio resta in MSK144 (m_mode non e' mai "FSK441"):
      // la finestra la passa MainWindow (setNbmMsWindow) ed e' quella del decoder, DF massimo attorno ai quattro toni
      bool const msWin = m_mode == "MSK144" && m_nbmMsHighHz > m_nbmMsLowHz;   // solo con la radio in MSK144
      // didascalia di una finestra, in basso: voce 463, con la cascata stretta e RX vicino al bordo destro restava tagliata
      auto const caption = [&] (int left, QString const& cap) {
          QFont f {"Arial"};
          f.setPointSize (9);
          overPainter.setFont (f);
          QRect const r = overPainter.fontMetrics ().boundingRect (cap).adjusted (-5, -2, 5, 2);
          QRect const box {WaterfallScale::keepInside (left + 2, r.width (), m_DialOverlayPixmap.width ()),
                           std::max (40, (m_h - 30) * 9 / 10) - r.height (), r.width (), r.height ()};
          overPainter.fillRect (box, QColor {10, 16, 42, 200});
          overPainter.setPen (QColor {220, 230, 255});
          overPainter.drawText (box, Qt::AlignCenter, cap);
        };
      // IC8TEM-Claude (22/12, voce 564): Q65, FTOL multiplo, colori del bozzetto Spettro. Nel Pile-up le finestre si
      // sovrappongono (in 60D un segnale e' largo 870 Hz): ogni punto si riempie una volta sola, se no dieci chiamanti
      // vicini coprirebbero la cascata. L'F Tol scelto resta segnato in verde sulla scala, come sempre
      if (m_mode == "Q65" && m_nbmQ65HalfHz > 0)
        {
          int const width = m_DialOverlayPixmap.width ();
          QRegion area;
          QVarLengthArray<int, 64> edges;
          auto const window = [&] (int hz) {
              int const xa = drawablePixel (XfromFreq (hz - m_nbmQ65HalfHz), width);
              int const xb = drawablePixel (XfromFreq (hz + bw + m_nbmQ65HalfHz), width);
              if (xb <= xa) return;   // fuori dalla cascata
              area += QRect {QPoint {xa, 0}, QPoint {xb, h}};
              edges.append (xa);
              edges.append (xb);
            };
          window (m_rxFreq);
          for (int const hz : m_nbmQ65CallerHz)
            if (qAbs (hz - m_rxFreq) > 1) window (hz);
          for (auto const& r : area) overPainter.fillRect (r, QColor {120, 170, 255, 26});
          overPainter.setPen (QPen {QColor {0x6f, 0x9b, 0xe8}, 1, Qt::DashLine});
          for (int const x : edges) overPainter.drawLine (x, 0, x, h);
          if (!area.isEmpty ()) caption (area.boundingRect ().left (), m_nbmQ65Caption);
        }
      else if (msWin || (tolMode && m_tol > 0 && m_tol < 1000))
        {
          int const xa = drawablePixel (XfromFreq (msWin ? m_nbmMsLowHz : m_rxFreq - m_tol), m_DialOverlayPixmap.width ());
          int const xb = drawablePixel (XfromFreq (msWin ? m_nbmMsHighHz : m_rxFreq + bw + m_tol), m_DialOverlayPixmap.width ());
          overPainter.fillRect (QRect {QPoint {std::min (xa, xb), 0}, QPoint {std::max (xa, xb), h}}, QColor {90, 130, 230, 40});
          overPainter.setPen (QPen {QColor {150, 180, 255}, 1, Qt::DashLine});
          overPainter.drawLine (xa, 0, xa, h);
          overPainter.drawLine (xb, 0, xb, h);
          caption (std::min (xa, xb), msWin ? m_nbmMsCaption : tr ("FTOL ±%1 Hz").arg (m_tol));
        }
      // IC8TEM-Claude (17/12, voce 463, IC8TEM: «lo voglio che si restringa anche a 3000 Hz»): con la cascata stretta
      // le etichette RX e TX uscivano dal bordo (RX vicino a 0 Hz, TX vicino alla fine della scala, o fuori scala):
      // restano dentro, e se TX finisce sopra RX scende di una riga
      QRect rxBox;
      auto label = [&] (int freq, QString const& text, QColor const& bg, QColor const& fg, int dx) {
          QFont f {"Arial"};
          f.setPointSize (9);
          overPainter.setFont (f);
          int const x = drawablePixel (XfromFreq (freq), m_DialOverlayPixmap.width ());
          QRect r = overPainter.fontMetrics ().boundingRect (text).adjusted (-5, -2, 5, 2);
          r.moveTo (WaterfallScale::keepInside (dx < 0 ? x - r.width () - 3 : x + 4, r.width (), m_DialOverlayPixmap.width ()), 8);
          if (dx > 0 && rxBox.isValid () && rxBox.intersects (r)) r.moveTop (rxBox.bottom () + 3);
          if (dx < 0) rxBox = r;
          overPainter.fillRect (r, bg);
          overPainter.setPen (fg);
          overPainter.drawText (r, Qt::AlignCenter, text);
        };
      bool const hasRx = m_mode.startsWith ("FT") || m_mode.startsWith ("JT") || m_mode == "Q65";
      if (hasRx) label (m_rxFreq, QString {"RX %1"}.arg (m_rxFreq), QColor {20, 90, 40, 220}, QColor {200, 255, 210}, -1);
      if (hasRx || m_mode == "WSPR")
        label (m_txFreq, QString {"TX %1"}.arg (m_txFreq), QColor {110, 20, 20, 220}, QColor {255, 210, 200}, +1);
    }

  // IC8TEM-Claude (11/12, voce 180 = T1 #15, piano T1 secondo giro): prima qui si ridisegnava m_HoverOverlayPixmap
  // (largo e alto come il plotter, quasi tutto trasparente: ~2,5 MB a 1600x400) con due linee bianche, e paintTo lo
  // fondeva intero a ogni movimento del mouse. Ora si tengono solo le due misure (stessi limiti di drawablePixel
  // sullo strato largo m_Size.width () e alto m_h) e paintTo traccia le linee.
  m_hoverWidthPx = -1;
  if (m_bars && m_Size.width () > 0 && m_h > 0) {
//    if(m_mode=="FT8" and m_bSuperHound) bw=1500;  // not useful for the white bars
    int fwidth=XfromFreq(m_rxFreq+bw)-XfromFreq(m_rxFreq);;
    m_hoverBottomPx = drawablePixel(m_h, m_h);
    m_hoverWidthPx = drawablePixel(fwidth, m_Size.width());
  }

  if(m_dialFreq>10.13 and m_dialFreq< 10.15 and m_mode.mid(0,4)!="WSPR" and m_mode!="FST4W") {
    float f1=1.0e6*(10.1401 - m_dialFreq);
    float f2=f1+200.0;
    x1=XfromFreq(f1);
    x2=XfromFreq(f2);
    if(x1<=m_scale.width() and x2>=0) {
      painter0.setPen(penOrange);               //Mark WSPR sub-band orange
      painter0.drawLine(drawablePixel(x1, m_ScalePixmap.width()), 9,
                        drawablePixel(x2, m_ScalePixmap.width()), 9);
    }
  }
}

int CPlotter::XfromFreq(float f)                               //XfromFreq()
{
  return m_scale.xFromFreqHz(f);
}

float CPlotter::FreqfromX(int x)                               //FreqfromX()
{
  return m_scale.freqHzFromX(x);
}

void CPlotter::SetRunningState(bool running)              //SetRunningState()
{
  m_Running = running;
}

void CPlotter::setPlotZero(int plotZero)                  //setPlotZero()
{
  m_plotZero=plotZero;
}

int CPlotter::plotZero()                                  //PlotZero()
{
  return m_plotZero;
}

void CPlotter::setPlotGain(int plotGain)                  //setPlotGain()
{
  m_plotGain=plotGain;
}

int CPlotter::plotGain()                                 //plotGain()
{
  return m_plotGain;
}

int CPlotter::plot2dGain()                                //plot2dGain
{
  return m_plot2dGain;
}

void CPlotter::setPlot2dGain(int n)                       //setPlot2dGain
{
  m_plot2dGain=n;
  refresh ();
}

int CPlotter::plot2dZero()                                //plot2dZero
{
  return m_plot2dZero;
}

void CPlotter::setPlot2dZero(int plot2dZero)              //setPlot2dZero
{
  m_plot2dZero=plot2dZero;
}

void CPlotter::setStartFreq(int f)                    //SetStartFreq()
{
  m_scale.setStartHz(f);
  resizeEvent(NULL);
  DrawOverlay();
  refresh ();
}

int CPlotter::startFreq()                              //startFreq()
{
  return m_scale.startHz();
}

int CPlotter::plotWidth(){return m_scale.width();}                //plotWidth
void CPlotter::UpdateOverlay() {DrawOverlay();}                  //UpdateOverlay
void CPlotter::setDataFromDisk(bool b) {m_dataFromDisk=b;}       //setDataFromDisk

void CPlotter::setBinsPerPixel(int n)                         //setBinsPerPixel
{
  m_scale.setBinsPerPixel(n);
  DrawOverlay();                         //Redraw scales and ticks
  refresh ();                              //trigger a new paintEvent}
}

int CPlotter::binsPerPixel()                                   //binsPerPixel
{
  return m_scale.binsPerPixel();
}

void CPlotter::setWaterfallAvg(int n)                         //setNavg
{
  m_waterfallAvg = n;
}

void CPlotter::setRxFreq (int x)                               //setRxFreq
{
  m_rxFreq = x;         // x is freq in Hz
  DrawOverlay();
  refresh ();
}

int CPlotter::rxFreq() {return m_rxFreq;}                      //rxFreq

// bozzetto Multi Answer 4: la tacca (o la sua etichetta) sotto il mouse, -1 se nessuna
int CPlotter::nbmMarkAt (int x, int y) const
{
  y -= waterfallTop ();   // voce 848: riquadri misurati dall'inizio della cascata
  if (!m_bars || (m_scaleOnTop && y < 0) || y > m_h - 30) return -1;
  for (int i = m_nbmMarkLabels.size () - 1; i >= 0; --i)
    if (m_nbmMarkLabels[i].contains (x, y)) return i;
  for (int i = 0; i < m_nbmMarkBoxes.size (); ++i)
    if (x >= m_nbmMarkBoxes[i].left () && x <= m_nbmMarkBoxes[i].right ()) return i;
  return -1;
}

void CPlotter::leaveEvent(QEvent *event)
{
    m_lastMouseX = -1;
    m_lastPaintedX = -1;
    event->ignore();
}

void CPlotter::mouseMoveEvent (QMouseEvent * event)
{
  int x=event->x();
  if(x < 0) x = 0;
  if(x>m_Size.width()) x = m_Size.width();
  if(m_freq) m_pos = event->globalPos();
  m_lastMouseX = x;
  refreshHover ();   // voce 542: prima refresh (), cioe' tutta la cascata a ogni movimento del mouse

  event->ignore();
  int const mk = nbmMarkAt (x, event->y ());
  if (mk >= 0 && mk < m_nbmMarks.size ())
    {
      QToolTip::showText (event->globalPos (), m_nbmMarks[mk].tip.isEmpty () ? m_nbmMarks[mk].text : m_nbmMarks[mk].tip, this);
      QWidget::mouseMoveEvent (event);
      return;
    }
  if(m_freq) {
    if (!m_bTotalPower){
        QToolTip::showText(event->globalPos(),QString::number(int(FreqfromX(x))),this);
    } else {
        int y=event->y();
        float pdB=10.0*(m_h-y)/m_vpixperdiv + 20.0;
        if(y<(m_h-m_h2)) {
            QToolTip::showText(event->globalPos(),QString::number(int(FreqfromX(x))),this);
        } else {
            QString t;
            t=t.asprintf("%4.1f dB",pdB);
            QToolTip::showText(event->globalPos(),t,this);
        }
    }
  }
  QWidget::mouseMoveEvent(event);
}

void CPlotter::mousePressEvent (QMouseEvent * event)
{
  m_nbmSkipRelease = false;   // voce 737: se il rilascio del doppio clic non e' arrivato (avviso a video), non mangia questo
  QFrame::mousePressEvent (event);
}

void CPlotter::mouseReleaseEvent (QMouseEvent * event)
{
  if (m_nbmSkipRelease) {m_nbmSkipRelease = false; return;}   // voce 737
  m_nbmPressedCall = m_mode == "JTTY" ? QString {} : nbmLabelAt (event->pos ()).call;
  bool rightbutton = (event->button() & Qt::RightButton);
  bool leftbutton = (event->button() & Qt::LeftButton);
  bool shift = (event->modifiers() & Qt::ShiftModifier);
  // bozzetto Multi Answer 4: clic su una tacca = seleziona lo slot, tasto destro = menu dello slot
  if (!(event->modifiers () & (Qt::ControlModifier | Qt::ShiftModifier)))
    {
      int const mk = nbmMarkAt (event->x (), event->y ());
      if (mk >= 0 && mk < m_nbmMarks.size () && !m_nbmMarks[mk].key.isEmpty ())
        {
          emit nbmMarkClicked (m_nbmMarks[mk].key, rightbutton, event->globalPos ());
          return;
        }
    }
  if (rightbutton) {
     leftbutton = true;
     shift = true;
  }
  if (leftbutton) {
    int x=event->x();
    if(x<0) x=0;
    if(x>m_Size.width()) x=m_Size.width();
    bool ctrl = (event->modifiers() & Qt::ControlModifier);
    if(!shift and m_mode=="FST4W") return;
    int newFreq = int(FreqfromX(x)+0.5);
    // IC8TEM-Claude (20/12, voce 544): da WSJT-X 95d42a3 (clic su un'etichetta = quel segnale), 0d7be09 (e il
    // nominativo va in DX Call), 2dfa1ec (riquadro di callLabelBox) e 15de7da (commento sull'ordine)
    // A click on a call label = that signal. Keep this block above the read
    // of m_txFreq below: jttyCallClicked's slot in MainWindow sets the Tx
    // frequency (Tx on call) before oldTxFreq is read, and that is the only
    // reason setFreq1 (newFreq, oldTxFreq) does not put the old Tx frequency back.
    // voce 737: in FT8 e FT4 il clic semplice resta quello di sempre, sceglie la frequenza sotto il mouse
    if (m_mode == "JTTY") {
      for (auto const& p : layoutCallLabels ()) {
        if (callLabelBox (p.rect).contains (event->pos ())) {
          newFreq = int (p.label.freq + 0.5f);
          if (!shift) emit jttyCallClicked (p.label.call, newFreq);
          break;
        }
      }
    }
    int oldTxFreq = m_txFreq;
    int oldRxFreq = m_rxFreq;
    if (ctrl and m_mode!="FST4W") {
      emit setFreq1 (newFreq, newFreq);
    } else if (shift) {
      emit setFreq1 (oldRxFreq, newFreq);
    } else {
      emit setFreq1(newFreq,oldTxFreq);
    }

    int n=1;
    if(ctrl) n+=100;
    emit freezeDecode1(n);
  }
  else {
    event->ignore ();           // let parent handle
  }
//  replot();                // ### Not needed?  ###
}

void CPlotter::mouseDoubleClickEvent (QMouseEvent * event)
{
    bool rightbutton = (event->button() & Qt::RightButton);
    bool leftbutton = (event->button() & Qt::LeftButton);
    bool ctrl = (event->modifiers() & Qt::ControlModifier);
  if (leftbutton and m_mode=="JTTY" and !ctrl) {
    // IC8TEM-Claude (20/12, voce 544): da WSJT-X 7d57da0 / 2dfa1ec (doppio clic su un'etichetta: non ridecodifica
    // la riga sotto)
    int const row = event->y() - waterfallTop();
    bool const onLabel = isOnCallLabel (event->pos ());       // a label covers that row
    if (!onLabel && row >= 0 && row < m_jttyRows.size ()) {
      auto const& audio = m_jttyRows[row].audio;
      if (audio.hasAudio ()) emit jttyDecodeAgainAtSample (audio.reception, audio.endSample);
    }
  } else if (leftbutton) {
    // IC8TEM-Claude (23/12, voce 737): su un'etichetta FT8/FT4 come il doppio clic sulla riga. Solo se il primo clic era
    // sullo stesso nominativo: fra i due clic una decodifica nuova puo' aver messo li' un'altra stazione
    auto const label = m_nbmPressedCall.isEmpty () ? WaterfallCalls::Label {} : nbmLabelAt (event->pos ());
    if (!label.line.isEmpty () && label.call == m_nbmPressedCall) {
      m_nbmSkipRelease = true;
      emit nbmCallActivated (label.line, label.call, event->modifiers ());
      return;
    }
    int n=2;
    if(ctrl) n+=100;
    emit freezeDecode1(n);
  } else if (rightbutton) {
      int x=event->x();
      if(x<0) x=0;
      if(x>m_Size.width()) x=m_Size.width();
      int newFreq = int(FreqfromX(x)+0.5);
      if (m_mode!="FST4W") emit setFreq1 (newFreq, newFreq);
      int n=1;
      if(ctrl) n+=100;
      emit freezeDecode1(n);
  } else {
      event->ignore ();           // let parent handle
  }
}

void CPlotter::setNsps(double trperiod, int nsps)                    //setNsps
{
  m_TRperiod=trperiod;
  m_nsps=nsps;
  double fftBinWidth=1500.0/2048.0;
  if(m_nsps==15360)  fftBinWidth=1500.0/2048.0;
  if(m_nsps==40960)  fftBinWidth=1500.0/6144.0;
  if(m_nsps==82944)  fftBinWidth=1500.0/12288.0;
  if(m_nsps==252000) fftBinWidth=1500.0/32768.0;
  m_scale.setFftBinWidthHz(fftBinWidth);
  DrawOverlay();                         //Redraw scales and ticks
  refresh ();                              //trigger a new paintEvent}
}

void CPlotter::setNbmMarks (QVector<NbmMark> const& marks)
{
  bool same = marks.size () == m_nbmMarks.size ();
  for (int i = 0; same && i < marks.size (); ++i)
    same = marks[i].hz == m_nbmMarks[i].hz && marks[i].text == m_nbmMarks[i].text && marks[i].color == m_nbmMarks[i].color;
  if (same) return;
  m_nbmMarks = marks;
  DrawOverlay ();
  refresh ();
}

void CPlotter::setTxFreq(int n)                                 //setTxFreq
{
  m_txFreq=n;
  DrawOverlay();
  refresh ();
}

void CPlotter::setMode(QString mode)                            //setMode
{
  // IC8TEM-Claude (20/12, voce 544): da WSJT-X 95d42a3 (le etichette JTTY compaiono o spariscono col modo)
  bool const strip = hasCallStrip ();
  m_mode=mode;
  if (strip != hasCallStrip ()) refresh ();
}

void CPlotter::setSubMode(int n)                                //setSubMode
{
  m_nSubMode=n;
}

int CPlotter::Fmax()
{
  return m_scale.maxFreqHz();
}

void CPlotter::setDialFreq(double d)
{
  // IC8TEM-Claude (10/12, voce 185): cambio di frequenza della radio = prova per la maschera delle portanti
  if (m_nbmMaskOn && m_dialFreq > 0.0 && std::abs (d - m_dialFreq) > 0.0002) m_nbmMask.noteDialChange ();
  m_dialFreq=d;
  DrawOverlay();
  refresh ();
}

void CPlotter::setRxBand(QString band)
{
  m_rxBand=band;
}

void CPlotter::setFlatten(bool b1, bool b2)
{
  m_Flatten=0;
  if(b1) m_Flatten=1;
  if(b2) m_Flatten=2;
}

void CPlotter::setSuperFox(bool b)
{
  m_bSuperFox=b;
  if(m_bSuperFox) m_bSuperHound=false;
}
void CPlotter::setSuperHound(bool b)
{
  m_bSuperHound=b;
  if(m_bSuperHound) m_bSuperFox=false;
}

void CPlotter::setTol(int n)                                 //setTol()
{
  m_tol=n;
  DrawOverlay();
}

void CPlotter::setNbmMsWindow (int lowHz, int highHz, QString const& caption)
{
  if (lowHz == m_nbmMsLowHz && highHz == m_nbmMsHighHz && caption == m_nbmMsCaption) return;
  m_nbmMsLowHz = lowHz;
  m_nbmMsHighHz = highHz;
  m_nbmMsCaption = caption;
  DrawOverlay ();
  // IC8TEM-Claude (22/12, voce 648, dalla 564): con la cascata sulla GPU update () non ridisegna la vista GL, e la finestra MS
  // restava quella di prima fino alla riga dopo (con Monitor spento, per sempre)
  refresh ();
}

void CPlotter::setNbmQ65Windows (QVector<int> const& callerHz, int halfHz, QString const& caption)
{
  if (halfHz == m_nbmQ65HalfHz && callerHz == m_nbmQ65CallerHz && caption == m_nbmQ65Caption) return;
  m_nbmQ65CallerHz = callerHz;
  m_nbmQ65HalfHz = halfHz;
  m_nbmQ65Caption = caption;
  if (m_mode != "Q65") return;   // negli altri modi non si vedono: niente ridisegno
  DrawOverlay ();
  refresh ();
}

void CPlotter::setFST4_FreqRange(int fLow,int fHigh)
{
  m_nfa=fLow;
  m_nfb=fHigh;
  DrawOverlay();
  refresh ();
}

void CPlotter::setSingleDecode(bool b)
{
  m_bSingleDecode=b;
}


void CPlotter::setColours(QVector<QColor> const& cl)
{
  g_ColorTbl = cl;
}

void CPlotter::SetPercent2DScreen(int percent)
{
  m_Percent2DScreen=percent;
  resizeEvent(NULL);
  refresh ();
}
void CPlotter::setVHF(bool bVHF)
{
  m_bVHF=bVHF;
}

void CPlotter::setRedFile(QString fRed)
{
  m_redFile=fRed;
}

void CPlotter::setDiskUTC(int nutc)
{
  m_nUTC=nutc;
}

void CPlotter::drawTotalPower(float pdB)
{
  m_pdB=pdB;
}

void CPlotter::restartTotalPower()
{
  m_x=0;
}

void CPlotter::setTimestamp(int n)
{
    m_timestamp=n;
}

void CPlotter::setBars(bool b)
{
  setMouseTracking(b || m_freq);
  m_bars=b;
  DrawOverlay();
  refresh ();
}

void CPlotter::setBarsOnTop (bool on)
{
  if (on == m_barsOnTop) return;
  m_barsOnTop = on;
  DrawOverlay ();
  refresh ();
}

void CPlotter::setScaleOnTop (bool on)
{
  if (on == m_scaleOnTop) return;
  m_scaleOnTop = on;   // cambia solo dove paintTo stende gli strati: niente da ridisegnare dentro
  refresh ();
}

void CPlotter::showFreq(bool b)
{
  setMouseTracking(b || m_bars);
  m_freq=b;
}

void CPlotter::setDarkStyle (bool b)     //set wide filter lines for Hound mode
{
  m_useDarkStyle=b;
  DrawOverlay();
  refresh ();
}

void CPlotter::refresh ()
{
  if (m_glView) m_glView->update (); else QWidget::update ();
}

// IC8TEM-Claude (19/12, voce 542, IC8TEM: «ulteriori ottimizzazioni di cpu gpu ram»): con il mouse sulla cascata ogni
// movimento (60-125 al secondo) ridisegnava tutta la cascata, lo spettro, la scala e lo strato dei segni (ARGB grande
// come il widget, fuso con la trasparenza). Con la cascata sulla CPU (sempre sotto i 6 GB di RAM) il disegno si
// limita alle strisce larghe 4 px delle linee bianche vecchie e nuove: paintTo e' lo stesso, Qt taglia tutto il
// resto, i pixel a video sono identici. Con la GPU resta il ridisegno intero (la vista OpenGL non ha regioni).
QRegion CPlotter::hoverDirtyRegion ()
{
  QRegion r;
  auto strip = [&r] (int sx, int w, int bottom) {
    r += QRect {sx - 1, 0, 4, std::max (bottom, 30) + 2};
    r += QRect {sx + w - 1, 0, 4, std::max (bottom, 30) + 2};
  };
  if (m_hoverPaintedX >= 0) strip (m_hoverPaintedX, m_hoverPaintedW, m_hoverPaintedBottom);   // ultimo disegno
  if (m_hoverShownX >= 0) strip (m_hoverShownX, m_hoverShownW, m_hoverShownBottom);           // ultima richiesta
  if (m_bars && m_lastMouseX >= 0 && m_lastMouseX != XfromFreq (m_rxFreq) && m_hoverWidthPx >= 0)
    {
      strip (m_lastMouseX, m_hoverWidthPx, m_hoverBottomPx);
    }
  return r;
}

void CPlotter::refreshHover ()
{
  if (m_glView)
    {
      m_glView->update ();
      return;
    }
  auto const r = hoverDirtyRegion ();
  // dove le linee stanno adesso: la prossima volta si cancellano anche se un grab ()/render () ha rifatto paintTo
  bool const lines = m_bars && m_lastMouseX >= 0 && m_lastMouseX != XfromFreq (m_rxFreq) && m_hoverWidthPx >= 0;
  m_hoverShownX = lines ? m_lastMouseX : -1;
  m_hoverShownW = m_hoverWidthPx;
  m_hoverShownBottom = m_hoverBottomPx;
  m_hoverLastRegion = r;
  if (!r.isEmpty ()) QWidget::update (r);
}
