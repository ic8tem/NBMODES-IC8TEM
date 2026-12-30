// -*- Mode: C++ -*-
#ifndef WIDEGRAPH_H_
#define WIDEGRAPH_H_

#include <QDialog>
#include <QElapsedTimer>
#include <QScopedPointer>
#include <QDir>
#include <QHash>
#include <QVariant>
#include "WFPalette.hpp"
#include "JttySpectrum.hpp"
#include "widgets/plotter.h"
class DecodedText;
#include "WaterfallCalls.hpp"   // IC8TEM-Claude (20/12, voce 544): da WSJT-X 95d42a3 (callsign labels sul Wide Graph)

#define MAX_SCREENSIZE 2048

namespace Ui {
  class WideGraph;
}

class QSettings;
class QSlider;
class QCheckBox;
class QLabel;
class QMenu;
class QPushButton;
namespace nbm {class FlowLayout;}
class Configuration;

class WideGraph : public QDialog
{
  Q_OBJECT

public:
  void nbmSetControlsVisible (bool);   // G2: comandi di WSJT-X sotto lo spettro
  // IC8TEM-Claude (8/12, O9): dentro la finestra principale (disposizione MSHV, modi non MS); nullptr = finestra a se'
  void nbmSetHost (QWidget * host, bool reopen = true);
  bool nbmEmbedded () const {return m_nbmHost;}
  Q_SIGNAL void nbmShowMain ();
  void setGpuRendering (bool on);   // NBMODES-IC8TEM
  CPlotter * nbmPlotter () const;   // IC8TEM-Claude (10/12, voce 185): maschera delle portanti fisse
  QList<QAction *> nbmLookActions () const;   // IC8TEM-Claude (22/12, voce 657): «Linee e ora», anche per ☰ › Vista
  bool gpuRendering () const;

public:
  explicit WideGraph(QSettings *, QWidget *parent = 0);
  ~WideGraph ();

  void   dataSink2(float s[], float df3, int ihsym, int ndiskdata, float pdB);
  void   jttyDataSink (JttySpectrumFrame const& frame);
  // IC8TEM-Claude (20/12, voce 544): da WSJT-X 0c95e89 (endOfFile: niente «Input interrupted» a fine WAV)
  void   jttyReceptionEnded (bool endOfFile = false);
  // IC8TEM-Claude (20/12, voce 544): da WSJT-X 95d42a3 (callsign labels) e 049f021 (anche dai file WAV)
  // JTTY: a decoded message update, for the callsign labels
  void   jttyCallUpdate (qint64 messageId, QString const& text, float frequency,
                         bool growing, QString const& myCall, bool fromFile = false);
  void   clearJttyCalls ();
  // IC8TEM-Claude (23/12, voce 737): nominativi sopra i segnali in FT8 e FT4. Chi chiama guarda prima nbmDecodeCallsOn ():
  // da spente non si prepara niente
  bool   nbmDecodeCallsOn () const {return m_nbmDecodeCallsOn;}
  void   nbmDecodeCall (DecodedText const& decode, double trPeriod, QString const& myCall, bool fromFile);
  void   setJttyCallsFromFile (bool fromFile);   // live and file labels do not mix
  void   setRxFreq(int n);
  int    rxFreq();
  int    nStartFreq();
  int    Fmin();
  int    Fmax();
  int    fSpan();
#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
  void   setFrequencyScale(int startFrequency, int binsPerPixel, int plotWidth);
#endif
  void   saveSettings();
  void   setFsample(int n);
  void   setPeriod(double trperiod, int nsps);
  void   setTxFreq(int n);
  void   setNbmMarks (QVector<CPlotter::NbmMark> const& marks);
  void   setMode(QString mode);
  void   setSubMode(int n);
  bool   flatten();
  bool   useRef();
  void   setReferenceSpectrumAvailable(bool available);
  void   clearReferenceSpectrum(bool reference_spectrum_available);
  void   setTol(int n);
  void   setNbmMsWindow (int lowHz, int highHz, QString const& caption);   // IC8TEM-Claude (11/12, voce 178)
  void   setNbmQ65Windows (QVector<int> const& callerHz, int halfHz, QString const& caption);   // voce 564
  void   setSuperFox(bool b);
  void   setSuperHound(bool b);
  int    smoothYellow();
  void   setRxBand (QString const& band);
  void   setWSPRtransmitted();
  void   drawRed(int ia, int ib);
  void   setVHF(bool bVHF);
  void   setRedFile(QString fRed);
  void   setFST4_FreqRange(int fLow,int fHigh);
  void   setSingleDecode(bool b);
  void   setDiskUTC(int nutc);
  void   restartTotalPower();
  void	 setDarkStyle(bool b);

signals:
  void freezeDecode2(int n);
  void f11f12(int n);
  void setXIT2(int n);
  void nbmMarkClicked (QString const& key, bool right, QPoint const& globalPos);
  void setFreq3(int rxFreq, int txFreq);
  void jttyDecodeAgainAtSample (quint64 reception, qint64 endSample);
  // IC8TEM-Claude (20/12, voce 544): da WSJT-X 0d7be09 (clic su un'etichetta; setTx = casella «Tx on call»)
  void jttyCallClicked (QString const& call, int frequency, bool setTx);
  void nbmCallActivated (QString const& line, QString const& call, Qt::KeyboardModifiers modifiers);   // voce 737

public slots:
  void wideFreezeDecode(int n);
  void setFreq2(int rxFreq, int txFreq);
  void setDialFreq(double d);

protected:
  void keyPressEvent (QKeyEvent *e) override;
  void closeEvent (QCloseEvent *) override;
  void resizeEvent (QResizeEvent *) override;
  void showEvent (QShowEvent *) override;

private slots:
  void on_waterfallAvgSpinBox_valueChanged(int arg1);
  void on_bppSpinBox_valueChanged(int arg1);
  void on_spec2dComboBox_currentIndexChanged(int);
  void on_fSplitSpinBox_valueChanged(int n);
  void on_fStartSpinBox_valueChanged(int n);
  void on_paletteComboBox_activated(int index);
  void on_timestampComboBox_currentIndexChanged(int n);
  void on_cbFlatten_toggled(bool b);
  void on_cbRef_toggled(bool b);
  void on_cbControls_toggled(bool b);
  void on_cbBars_toggled(bool b);
  void on_cbFreq_toggled(bool b);
  void on_adjust_palette_push_button_clicked (bool);
  void on_gainSlider_valueChanged(int value);
  void on_zeroSlider_valueChanged(int value);
  void on_gain2dSlider_valueChanged(int value);
  void on_zero2dSlider_valueChanged(int value);
  void on_smoSpinBox_valueChanged(int n);  
  void on_sbPercent2dPlot_valueChanged(int n);

private:
  nbm::FlowLayout * m_nbmPaletteHost {nullptr};
  QSlider * m_nbmSpeed {nullptr};
  // IC8TEM-Claude (16/12, voce 426, IK3JLT: «non si riesce a stringerlo»): testata che va a capo e `Scale' come in JTDX
  void nbmFitHeader (int width);
  // IC8TEM-Claude (22/12, voce 657, CE3SX): «Linee e ora», linee RX e TX intere o solo in alto e ora a sinistra o a destra
  void nbmBuildLook (QWidget * head);
  void nbmLookChanged ();
  QMenu * m_nbmLook {nullptr};
  QPushButton * m_nbmLookBtn {nullptr};
  bool m_barsOnTop {false};
  bool m_scaleOnTop {false};   // IC8TEM-Claude (30/12, voce 848, IC8AIK)
  QCheckBox * m_nbmScale {nullptr};
  bool m_bScale {false};
  bool m_nbmControlsReady {false};
  QWidget * m_nbmHost {nullptr};
  QWidget * m_nbmHint {nullptr};
  QWidget * m_nbmSub {nullptr};
  QWidget * m_nbmTitle {nullptr};
  QMargins m_nbmHeadMargins;
  QWidget * m_nbmMainBtn {nullptr};
  QByteArray m_nbmFreeGeometry;
  bool m_nbmWasVisible {false};
  // IC8TEM-Claude (17/12, voce 483, IU8MHG): alla prima apertura Bins/Pixel per circa 0-3000 Hz
  bool m_nbmAutoBpp {false};
  bool m_nbmAutoSetting {false};       // la casella la cambia la scelta automatica, non l'operatore
  QElapsedTimer m_nbmAutoSince;        // dalla prima scelta automatica (5 s per i ridimensionamenti delle viste)
  void nbmAutoBinsPerPixel ();
  void readPalette ();
  void replot();
  void drawJttyAverage ();
  void refreshJttyCalls ();   // IC8TEM-Claude (20/12, voce 544): da WSJT-X 95d42a3

  QScopedPointer<Ui::WideGraph> ui;

  QSettings * m_settings;
  QDir m_palettes_path;
  WFPalette m_userPalette;
  QHash<QString, QVariant> m_fMinPerBand;

  double m_tr0;
  double m_TRperiod;

  qint32 m_waterfallAvg;
  qint32 m_nsps;
  qint32 m_fMax;
  qint32 m_nSubMode;
  qint32 m_nsmo;
  qint32 m_Percent2DScreen;
  qint32 m_jz=MAX_SCREENSIZE;
  qint32 m_n;
  qint32 m_timestamp;

  bool	 m_bars;
  bool	 m_freq;
  bool   m_bFlatten;
  bool   m_bRef;
  bool   m_bHaveTransmitted;    //Set true at end of a WSPR or FT4 transmission

  QString m_rxBand;
  QString m_mode;
  QString m_waterfallPalette;  
  float   m_swide[MAX_SCREENSIZE];
  std::array<double, JttySpectrumFrame::BinCount> m_jttySpectrumSum {};
  JttyWaterfallRow m_jttyAverageRow;
  JttyWaterfallRow m_jttyLastRow;
  int m_jttySpectrumCount = 0;
  WaterfallCalls::Board m_decodeCalls; // voce 737: FT8 e FT4
  bool m_nbmDecodeCallsOn {false};
  bool m_nbmDecodeCallsPending {false};
  double m_nbmDecodeCallsDial {0.};    // MHz, delle etichette a video
  double m_nbmDialMHz {0.};
  WaterfallCalls::Board m_jttyCalls;   // IC8TEM-Claude (20/12, voce 544): da WSJT-X 95d42a3
};

#endif // WIDEGRAPH_H
