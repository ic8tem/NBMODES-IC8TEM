// -*- Mode: C++ -*-
///////////////////////////////////////////////////////////////////////////
// Some code in this file and accompanying files is based on work by
// Moe Wheatley, AE4Y, released under the "Simplified BSD License".
// For more details see the accompanying file LICENSE_WHEATLEY.TXT
///////////////////////////////////////////////////////////////////////////

#ifndef PLOTTER_H_
#define PLOTTER_H_

#include <QFrame>
#include <QSize>
#include <QImage>
#include <QPainter>
#include <QRegion>
#include <QVector>
#include <QColor>
#include <QToolTip>

#include "WaterfallScale.hpp"
#include "JttySpectrum.hpp"
#include "WaterfallCalls.hpp"   // IC8TEM-Claude (20/12, voce 544): da WSJT-X 95d42a3 (callsign labels sul Wide Graph)
#include "widgets/NbmCarrierMask.hpp"   // IC8TEM-Claude (10/12, voce 185)

#define VERT_DIVS 7	//specify grid screen divisions

extern bool g_single_decode;

class QAction;
class QPainter;

class CPlotter : public QFrame
{
  Q_OBJECT

public:
  // NBMODES-IC8TEM: composizione sulla GPU (OpenGL) o sulla CPU come in WSJT-X
  void setGpuRendering (bool on);
  bool gpuRendering () const {return m_glView;}
  void paintTo (QPainter&);
  void refresh ();
  // IC8TEM-Claude (19/12, voce 542): al movimento del mouse ridisegna solo le strisce delle linee bianche (senza GPU)
  void refreshHover ();
  QRegion hoverDirtyRegion ();   // le strisce da ridisegnare: linee vecchie e nuove
  QRegion hoverLastRegion () const {return m_hoverLastRegion;}   // l'ultima chiesta da refreshHover (per le prove)
  explicit CPlotter(QWidget *parent = 0);
  ~CPlotter();

  QSize minimumSizeHint() const Q_DECL_OVERRIDE;
  QSize sizeHint() const Q_DECL_OVERRIDE;

  void draw(float swide[], bool bScroll, bool bRed);		//Update the waterfall
  void drawTotalPower(float pdB);
  void replot();
  void SetRunningState(bool running);
  void setPlotZero(int plotZero);
  int  plotZero();
  void setPlotGain(int plotGain);
  int  plotGain();
  int  plot2dGain();
  void setPlot2dGain(int n);
  int  plot2dZero();
  void setPlot2dZero(int plot2dZero);
  void setStartFreq(int f);
  int startFreq();
  int  plotWidth();
  void UpdateOverlay();
  void setDataFromDisk(bool b);
  void setBinsPerPixel(int n);
  int  binsPerPixel();
  void setWaterfallAvg(int n);
  void setRxFreq(int n);
  void DrawOverlay();
  int  rxFreq();
  void setFsample(int n);
  void setNsps(double trperiod, int nsps);
  void setTxFreq(int n);
  // NBMODES-IC8TEM (bozzetto Multi Answer 4, approvato 1/12 20:11): tacche degli slot e della coda sul waterfall
  struct NbmMark {int hz {0}; QString text; QColor color; bool dashed {false}; QString tip; QString key;};
  int nbmMarkAt (int x, int y) const;
  void setNbmMarks (QVector<NbmMark> const& marks);
  void setMode(QString mode);
  void setSubMode(int n);
  void SetPercent2DScreen(int percent);
  int  Fmax();
  void setDialFreq(double d);
  void setCurrent(bool b) {m_bCurrent = b;}
  bool current() const {return m_bCurrent;}
  void setCumulative(bool b) {m_bCumulative = b;}
  bool cumulative() const {return m_bCumulative;}
  void setLinearAvg(bool b) {m_bLinearAvg = b;}
  bool linearAvg() const {return m_bLinearAvg;}
  void setBreadth(qint32 w) {m_scale.setWidth(w);}
  qint32 breadth() const {return m_scale.width();}
  float fSpan() const {return m_scale.spanHz();}
  void setColours(QVector<QColor> const& cl);
  void setTimestamp(int n);
  void setBars(bool b);
  void setBarsOnTop (bool on);   // IC8TEM-Claude (22/12, voce 657, CE3SX): linee RX e TX solo in alto
  void setScaleOnTop (bool on);  // IC8TEM-Claude (30/12, voce 811, IC8AIK): scala delle frequenze, coi segni RX e TX, sopra la cascata
  void showFreq(bool b);
  void setFlatten(bool b1, bool b2);
  void setTol(int n);
  // IC8TEM-Claude (11/12, voce 178, proposta FSK441 15): finestra DF vera del decoder MSHV (FSK441: toni 882-2205 Hz
  // ±400 Hz) al posto di quella F Tol di MSK144; lowHz = highHz = 0 la toglie
  void setNbmMsWindow (int lowHz, int highHz, QString const& caption);
  // IC8TEM-Claude (22/12, voce 564, bozzetto Spettro approvato): Q65, FTOL multiplo. Finestre strette tratteggiate sulla
  // frequenza RX (il plotter la sa gia') e su quelle dei chiamanti del Pile-up, larghe ±halfHz piu' il segnale, al
  // posto di quella F Tol; halfHz = 0 le toglie. Ridisegna solo se qualcosa e' cambiato
  void setNbmQ65Windows (QVector<int> const& callerHz, int halfHz, QString const& caption);
  void setSuperFox(bool b);
  void setSuperHound(bool b);
  void setRxBand(QString band);
  void setReference(bool b) {m_bReference = b;}
  bool Reference() const {return m_bReference;}
  void setQ65_Sync(bool b) {m_bQ65_Sync = b;}
  bool Q65_Sync() const {return m_bQ65_Sync;}
  void setTotalPower(bool b) {m_bTotalPower = b;}
  bool TotalPower() const {return m_bTotalPower;}
  void drawRed(int ia, int ib, float swide[]);
  void setVHF(bool bVHF);
  void setRedFile(QString fRed);
  void setFST4_FreqRange(int fLow,int fHigh);
  void setSingleDecode(bool b);
  void setDiskUTC(int nutc);
  void restartTotalPower();
  bool scaleOK () const {return m_bScaleOK;}
  void setDarkStyle(bool b);
  void setJttyRow (JttyWaterfallRow const& row) { m_pendingJttyRow = row; }
  // IC8TEM-Claude (10/12, voce 185, idea di VU3EXH dal firmware sBITX): maschera delle portanti fisse, solo disegno
  void nbmSetCarrierMask (bool on) {m_nbmMaskOn = on;}
  bool nbmCarrierMaskOn () const {return m_nbmMaskOn;}
  nbm::CarrierMask& nbmCarrierMask () {return m_nbmMask;}
  // costo misurato: righe imparate e nanosecondi spesi (si azzera a ogni lettura)
  void nbmTakeMaskCost (qint64 * lines, qint64 * ns) {*lines = m_nbmMaskLines; *ns = m_nbmMaskNs; m_nbmMaskLines = m_nbmMaskNs = 0;}
  void setJttySpectrum (std::array<float, JttySpectrumFrame::BinCount> const& cumulative,
                        std::array<float, JttySpectrumFrame::BinCount> const& linearAverage);

  // IC8TEM-Claude (20/12, voce 544): da WSJT-X 95d42a3 (callsign labels), 7d57da0 (striscia sopra lo spettro),
  // 2dfa1ec (revisione delle etichette). In NBMODES la scala delle frequenze e' in basso (bozzetto Spettro): la
  // cascata parte da y = 0 e lo spettro da m_h1 - 30, quindi waterfallTop () e' 0 e la striscia sta sopra lo spettro.
  // Con la scala in alto (voce 811) tutto scende di 30 px, l'altezza della scala.
  // JTTY: the callsign strip above the spectrum.
  static constexpr int callStripHeight = 32;
  void setCallLabels (QVector<WaterfallCalls::Label> const& labels);
  void setNbmDecodeCalls (bool on);                   // voce 737
  QStringList shownCallLabels () const;               // placed, in priority order
  QRect callLabelRect (QString const& call) const;    // in widget coordinates
  bool isOnCallLabel (QPoint const& pos) const;       // on a label's dark box
  int  waterfallTop () const;                         // y of the first waterfall row
  // y of the top of the label rows: on the lower edge of the waterfall, just
  // above the spectrum (or above the frequency scale when the spectrum is 0 %).
  // The waterfall keeps its place; only a label's own box covers it.
  int  callStripTop () const;

signals:
  void freezeDecode1(int n);
  void setFreq1(int rxFreq, int txFreq);
  void nbmMarkClicked (QString const& key, bool right, QPoint const& globalPos);
  void jttyDecodeAgainAtSample (quint64 reception, qint64 endSample);
  // IC8TEM-Claude (20/12, voce 544): da WSJT-X 0d7be09 (clic su un'etichetta -> DX Call)
  void jttyCallClicked (QString const& call, int frequency);   // a click on a call label
  // IC8TEM-Claude (23/12, voce 737): doppio clic su un'etichetta FT8/FT4 = doppio clic su quella riga
  void nbmCallActivated (QString const& line, QString const& call, Qt::KeyboardModifiers modifiers);

protected:
  //re-implemented widget event handlers
  void paintEvent(QPaintEvent *event) override;
  void resizeEvent(QResizeEvent* event) override;
  void mouseMoveEvent(QMouseEvent * event) override;
  void mousePressEvent (QMouseEvent * event) override;   // voce 737
  void mouseReleaseEvent (QMouseEvent * event) override;
  void mouseDoubleClickEvent (QMouseEvent * event) override;
  // IC8TEM-Claude (12/12, voce 397 C9, IC8TEM: «Decodifica più leggera»): cascata nascosta o finestra ridotta a icona
  void showEvent (QShowEvent * event) override;
  void hideEvent (QHideEvent * event) override;

private:

  int XfromFreq(float f);
  float FreqfromX(int x);
  void drawSavedWaterfall();
  // IC8TEM-Claude (12/12, voce 397 C9, IC8TEM: «Decodifica più leggera»): con la cascata non visibile draw () tiene
  // solo i dati (plotsave_, maschera, contatori) e salta il disegno; alla ricomparsa la cascata si rifa' una volta
  bool nbmHidden () const;
  void nbmRebuildAfterHidden (bool redraw2D);
  void nbmReplot2DEnd ();   // voce 550: copia dello strato dello spettro una volta alla fine del rifacimento
  bool m_nbmHiddenByEvent {true};    // ultimo evento ricevuto: hideEvent (o mai mostrato) = true, showEvent = false
  bool m_nbmNeedRebuild {false};     // righe saltate (o drawSavedWaterfall rimandato) mentre era nascosta
  int m_nbmSkippedRows {0};          // righe nuove saltate da nascosta (revisione: se ne rifanno solo queste)
  bool m_nbmFullRebuild {false};     // drawSavedWaterfall rimandato (ridimensionamento, guadagno...): tutta la cascata
  QFont m_nbmFont12;                 // Arial 12 normale, costruito una volta sola invece che a ogni riga
  void drawJttyLabels (QPainter& painter, bool newestOnly);
  // IC8TEM-Claude (20/12, voce 544): da WSJT-X 95d42a3 / 2dfa1ec / 15de7da (etichette dei nominativi, JTTY)
  bool hasCallStrip () const {return m_mode == "JTTY" || (m_nbmDecodeCalls && (m_mode == "FT8" || m_mode == "FT4"));}
  bool m_nbmDecodeCalls {false};     // voce 737: nominativi anche in FT8 e FT4, spenti di serie
  QString m_nbmPressedCall;          // etichetta sotto il primo clic: il doppio clic vale solo se e' ancora quella
  bool m_nbmSkipRelease {false};     // il rilascio dopo il doppio clic su un'etichetta non sposta piu' la frequenza RX
  WaterfallCalls::Label nbmLabelAt (QPoint const& pos) const;
  struct PlacedCall {
    WaterfallCalls::Label label;
    QRect rect;                 // widget coordinates
  };
  static QFont callLabelFont ();
  QVector<PlacedCall> layoutCallLabels () const;
  static QRect callLabelBox (QRect const& textRect);
  void drawCallStrip (QPainter& painter);
  // voce 737: la striscia gia' disegnata. Si rifa' solo se cambiano le scritte o la scala, non a ogni riga della cascata
  QPixmap m_callStrip;
  bool m_callStripDirty {true};
  double m_callStripX0 {0.}, m_callStripX1 {0.};
  QVector<WaterfallCalls::Label> m_callLabels;

  QAction * m_set_freq_action;

  bool    m_bScaleOK;
  bool    m_bCurrent;
  bool    m_bCumulative;
  bool    m_bLinearAvg;
  bool    m_bReference;
  bool    m_bReference0;
  bool    m_bQ65_Sync;
  bool    m_bTotalPower=false;
  bool    m_bVHF;
  bool    m_bSingleDecode;
  bool    m_bFirst=true;
  bool    m_bResized;
  bool    m_bSuperFox=false;
  bool    m_bSuperHound=false;
  bool	  m_bars;
  bool    m_barsOnTop {false};
  bool    m_scaleOnTop {false};   // voce 811
  bool    m_freq=false;
  float   m_pdB=0.0;
  float   m_vpixperdiv;
  bool	  m_useDarkStyle=false;

  qint32  m_plotZero;
  qint32  m_plotGain;
  qint32  m_plot2dGain;
  qint32  m_plot2dZero;
  qint32  m_waterfallAvg;
  qint32  m_Flatten;
  qint32  m_nSubMode;
  qint32  m_ia;
  qint32  m_ib;
  qint32  m_nfa;
  qint32  m_nfb;
  qint32  m_nUTC;
  qint32  m_x=0;
  qint32  m_timestamp;

  QPixmap m_DialOverlayPixmap;
  // IC8TEM-Claude (28/12, voce 809): parti di m_DialOverlayPixmap dove c'e' qualcosa, cercate al primo disegno dopo un cambio
  QVector<QRect> m_nbmBarRects;
  bool m_nbmBarRectsDirty {true};
  void nbmFindBarRects ();
  void nbmUpdateOpaque ();
  void nbmReset2D ();
  // IC8TEM-Claude (11/12, voce 180 = T1 #15): al posto di m_HoverOverlayPixmap (strato trasparente grande quanto il
  // plotter con due linee bianche, fuso a ogni ridisegno col mouse sopra) bastano la distanza e il fondo delle linee
  int m_hoverWidthPx {-1};      // -1 = niente linee (barre spente o non ancora calcolate)
  int m_hoverBottomPx {0};
  // IC8TEM-Claude (19/12, voce 542): dove paintTo ha tracciato davvero le linee bianche l'ultima volta (x = -1: nessuna).
  // Non e' m_lastPaintedX, che leaveEvent azzera senza ridisegnare: le linee vecchie restano a video fino al prossimo
  // disegno e vanno cancellate lo stesso
  int m_hoverPaintedX {-1};
  int m_hoverPaintedW {0};
  int m_hoverPaintedBottom {0};
  // voce 542, revisione: dove refreshHover ha chiesto le linee l'ultima volta. Serve se un grab () o render () ridisegna
  // fuori schermo dopo leaveEvent: paintTo azzera m_hoverPaintedX ma a video le linee vecchie ci sono ancora
  int m_hoverShownX {-1};
  int m_hoverShownW {0};
  int m_hoverShownBottom {0};
  QRegion m_hoverLastRegion;
  QPixmap m_WaterfallPixmap;
  bool m_nbmMaskOn {false};          // voce 185
  nbm::CarrierMask m_nbmMask;
  qint64 m_nbmMaskLines {0};
  qint64 m_nbmMaskNs {0};
  QImage m_rowImage;            // NBMODES-IC8TEM: una riga di waterfall
  QWidget * m_glView {nullptr}; // NBMODES-IC8TEM: vista OpenGL (null = disegno CPU)
  QPixmap m_2DPixmap;
  QPixmap m_ScalePixmap;
  QPixmap m_OverlayPixmap;
  QPoint  m_pos;
  QSize   m_Size;
  QString m_Str;
  QVector<float> m_swideDisplay;
  QVector<float> m_savgDisplay;
  QVector<float> m_replotRow;
  struct JttyRowHistory {
    JttyWaterfallRow audio;
    bool timestamp = false;
  };
  QVector<JttyRowHistory> m_jttyRows;
  JttyWaterfallRow m_pendingJttyRow;
  std::array<float, JttySpectrumFrame::BinCount> m_jttyCumulative {};
  std::array<float, JttySpectrumFrame::BinCount> m_jttyLinearAverage {};
  int m_jttyRowsSinceTimestamp = 1000;
  QString m_mode;
  QString m_mode0;
  QString m_rxBand;
  QString m_redFile;

  bool    m_Running;
  bool    m_paintEventBusy;
  bool    m_dataFromDisk;
  bool    m_bReplot;

  double  m_dialFreq;
  double  m_TRperiod;

  float   m_sum[2048];

  qint32  m_dBStepSize;
  qint32  m_line;
  qint32  m_fSample;
  qint32  m_xClick;
  qint32  m_nsps;
  qint32  m_Percent2DScreen;
  qint32  m_Percent2DScreen0;
  qint32  m_h;
  qint32  m_h1;
  qint32  m_h2;
  qint32  m_rxFreq;
  qint32  m_rxFreq0=0;
  qint32  m_txFreq;
  QVector<NbmMark> m_nbmMarks;
  QVector<QRect> m_nbmMarkBoxes;   // per mark: [xa..xb] e riquadro dell'etichetta
  QVector<QRect> m_nbmMarkLabels;
  qint32  m_tol;
  int m_nbmMsLowHz {0}, m_nbmMsHighHz {0};   // voce 178
  QString m_nbmMsCaption;
  QVector<int> m_nbmQ65CallerHz;   // voce 564
  int m_nbmQ65HalfHz {0};
  QString m_nbmQ65Caption;
  qint32  m_lastMouseX;
  qint32  m_lastPaintedX;
  qint32  m_j;
  char    m_sutc[6];

  WaterfallScale m_scale;

private slots:
  void leaveEvent(QEvent *event) override;

};

extern QVector<QColor> g_ColorTbl;

#endif // PLOTTER_H
