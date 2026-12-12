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
#include "NbmWaitPounce.hpp"
#include "about.h"   // IC8TEM-Claude 10/12, voce 155: foto della finestra Informazioni (NBM_GRAB_ABOUT)
#include "ui_mainwindow.h"
#include "nbm_variant.h"   // IC8TEM-Claude 4/12: NBM_COLLAUDO (niente aggiornamenti, finestra Collaudo)
#include "NbmKeywordFilters.hpp"   // IC8TEM-Claude 8/12, voce 65: filtri a parole chiave nella finestra Filtri

#include <QAction>
#include <QCheckBox>
#include <QApplication>
#include <QGroupBox>
#include <QSpinBox>
#include <QInputDialog>
#include <QLineEdit>
#include "Network/MessageClient.hpp"
#include "NbmCardNarrow.hpp"   // IC8TEM-Claude 11/12, voce 320: scheda dei comandi stretta (compattazione 4)
#include "NbmBannerFit.hpp"   // IC8TEM-Claude 9/12, voce 89: riquadro degli errori senza giro di ridisegni
#include "revision_utils.hpp"
#include "NbmMsMacrosDialog.hpp"   // IC8TEM-Claude 11/12, voce 148: macro MS come MSHV
#include "NbmIc7300CheckupDialog.hpp"   // IC8TEM-Claude 10/12, voce 102: collaudo guidato IC-7300
#include "NbmTxRowsFit.hpp"   // IC8TEM-Claude 9/12, voce 98: Tx1-Tx6 leggibili nella vista JTDX
#include "NbmTimerGate.hpp"     // IC8TEM-Claude 9/12, voce 89: timer solo con la voce accesa
#include "widgets/NbmMaLogic.hpp"   // IC8TEM-Claude 10/12, voce 200: spareggio della tratta nella Caccia
#include "NbmNotifyPage.hpp"
#include "NbmLogWindow.hpp"
#include "NbmLogBatchUpload.hpp"
#include "NbmDefaults.hpp"
#include "NbmNotifyColors.hpp"
#include "NbmBandRules.hpp"
#include "NbmPskMap.hpp"   // IC8TEM-Claude 12/12, voce 262
#include "NbmNtp.hpp"
#include "NbmGridWindow.hpp"
#include "NbmSysStats.hpp"
#include "NbmJtdx.hpp"
#include "NbmMshv.hpp"
#include "NbmHunt.hpp"
#include "NbmUpdater.hpp"
#include "MultiSettings.hpp"   // IC8TEM-Claude (6/12): m_multi_settings per la lingua del manuale
#include "NbmInstance.hpp"
#include "NbmMskDecoders.hpp"   // IC8TEM-Claude (6/12, voce 9c)   // IC8TEM-Claude (6/12, vista compatta): nome e colore dell'istanza
#include "NbmLiveTropo.hpp"
#include "Audio/NbmSdrAngel.hpp"
#include "Audio/NbmRtlTcp.hpp"                       // IC8TEM-Claude (5/12, S4 etichetta): rtltcp::sourceLabel
#include "Audio/NbmTciIq.hpp"                        // IC8TEM-Claude (11/12, voce 13): tciiq::startIqBeside
#include "logbook/NbmNotify.hpp"
#include "NbmFsk441Seq.hpp"                        // IC8TEM-Claude (8/12, voce 10): auto-sequenza FSK441
#include <QPainter>
#include <QToolTip>
#include <QScopedValueRollback>
#include <QResizeEvent>      // IC8TEM-Claude (4/12, layout banda a tutta altezza)
#include <QFontMetrics>
#include <QScrollArea>
#include <QScrollBar>
#include <QStyle>
#include <QStyleOptionFrame>   // IC8TEM-Claude (4/12, layout 1.3.12 corretto)
#include <QTextDocument>
#include <QTextDocumentFragment>   // IC8TEM-Claude (6/12, vista compatta)
#include <QColorDialog>
#include "displaytext.h"
#include <functional>
#include <algorithm>
#include <limits>
#include "DecodedMessageReaction.hpp"
#include "DecodeClassification.hpp"
#include <QThread>
#include <QComboBox>
#include <QDialog>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QPointer>
#include <QMutex>
#include <QAtomicInt>
#include <QtConcurrent/QtConcurrentRun>
#include <QPushButton>
#include <QSlider>
#include <QSplitter>
#include <QStackedWidget>
#include <QTabBar>
#include <QTabWidget>
#include <QDateTime>
#include "NbmImport.hpp"
#include "NbmSettingsImport.hpp"   // IC8TEM-Claude (4/12, import impostazioni)
#include "NbmSupportBundle.hpp"    // IC8TEM-Claude (10/12, voce 153): Aiuto › Crea pacchetto per l'assistenza
#include "NbmPota.hpp"              // IC8TEM-Claude (10/12, voce 154): spot POTA nella finestra del cluster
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
#include "logbook/logbook.h"
#include "NbmG7.hpp"
#include "MessageBox.hpp"
#include <QSet>
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QDialogButtonBox>
#include <QRadioButton>
#include <QDateTimeEdit>
#include <QPainter>
#include <QMessageBox>
#include <QMetaEnum>
#include <QTime>
#include <QTimeEdit>
#include <QIcon>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTimer>
#include <QCloseEvent>   // voce 100: finestra separata delle schede
#include <QLineEdit>
#include <QToolButton>
#include <QMouseEvent>
#include <QDoubleValidator>
#include <QShortcut>
#include <QWheelEvent>
#include <QLocale>
#include <QAbstractButton>
#include <QAbstractSpinBox>
#include <QWidgetAction>
#include <QVBoxLayout>
#include <QAbstractItemView>
#include <functional>

#include "Configuration.hpp"
#include "Network/LotWUsers.hpp"
#include "models/StationList.hpp"
#include "Radio.hpp"
#include "Network/DecodedTime.hpp"
#include "Logger.hpp"
#include "NbmRfPowerControl.hpp"   // voce 47: cursore Potenza via CAT
#include "NbmPskHeard.hpp"
#include "NbmMsPriori.hpp"   // IC8TEM-Claude (11/12, voce 178): msFamilyOf per il tipo del ping
#include "NbmLocatorVote.hpp"
#include "NbmPskValidate.hpp"
#include "NbmKstChat.hpp"
#include "../NbmAddressCheck.hpp"   // IC8TEM-Claude (9/12, voce 105)
#include "NbmKstDialog.hpp"
#include "NbmStrips.hpp"
#include "NbmTheme.hpp"
#include "Audio/RxGain.hpp"
#include "displaytext.h"
#include <QSettings>
#include <QTextStream>
#include <QProgressBar>
#include <QListWidget>
#include <QActionGroup>
#include <QPlainTextEdit>
#include "logbook/NbmLists.hpp"
#include "widegraph.h"
#include "fastgraph.h"
#include "echograph.h"
#include "astro.h"
#include "NbmRigServer.hpp"
#include "NbmCluster.hpp"
#include "NbmDxSummit.hpp"   // IC8TEM-Claude (4/12, JTDX-2): spot su dxsummit.fi
#include "NbmPingDisplay.hpp"
#include "NbmMshvEngine.hpp"
#include "NbmFsk441NRunner.hpp"   // IC8TEM-Claude (11/12, voce 210): secondo motore FSK441 «N»
#include "nbm_ms_txgen.hpp"
#include "Audio/NbmSdrInput.hpp"
#include "widgets/NbmWideWatch.hpp"
#include <QFormLayout>
#include "widgets/NbmQsyMsg.hpp"   // IC8TEM-Claude (11/12, voce 260)
#include <QDoubleSpinBox>
#include <QScrollArea>
#include <QFileDialog>
#include <QDialogButtonBox>
#include <QRadioButton>
#include "NbmResources.hpp"
#include "NbmHostDialogs.hpp"   // nbm::totalRamMB ()
#include "lib/nbm_mscleaner.hpp"
#include "NbmAircraft.hpp"
#include "NbmAircraftAsync.hpp"
#include "widgets/NbmRotator.hpp"   // #6: tasto "Punta il rotore" nel popup aircraft
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonObject>
#include <QClipboard>
#include <cmath>
#include "NbmKeychain.hpp"
#include "NbmMshvImport.hpp"
#include "NbmMshvMsCard.hpp"
#include <QTableWidget>
#include <QHeaderView>
#include <QTreeWidget>
#include <QInputDialog>
#include <QPlainTextEdit>
#include <QTcpSocket>
#include <QStyle>
#include <QDesktopServices>
#include <QProcess>
#include <QUrl>
#include "NbmWspr.hpp"
#include "models/Bands.hpp"
#include "WSPR/WSPRBandHopping.hpp"
#include "logbook/AD1CCty.hpp"
#include "models/DecodeHighlightingModel.hpp"
#include "Transceiver/NbmCatHealth.hpp"
#include "widgets/NbmManualWindow.hpp"
#include "widgets/NbmDecoderBench.hpp"
#include "widgets/NbmClockFix.hpp"
#include "widgets/NbmBandVisibility.hpp"   // IC8TEM-Claude (9/12, voce 18)
#include "widgets/NbmCompactBarFit.hpp"     // IC8TEM-Claude (10/12, voce 104)
#include "widgets/NbmFt8Activity.hpp"       // IC8TEM-Claude (10/12, voce 112)
#include "widgets/NbmFalseDecode.hpp"       // IC8TEM-Claude (11/12, voce 11)

extern bool filtered;   // IC8TEM-Claude (11/12, voce 210): stato per riga del display (mainwindow.cpp)
extern bool ignored;
extern bool m_muted;

// IC8TEM-Claude (9/12, voce 14; 10/12, voce 104): fascia in alto della vista compatta che si adatta alla larghezza
// (spazi, scritta corta, poi «nessuna radio» e livello che cedono): widgets/NbmCompactBarFit.hpp

namespace
{
  // IC8TEM-Claude (4/12, risorse): stato della misura di un chiamante (verboso, finestra, allarme). Chiave
  // (pid, creazione): un pid riusato da un processo nuovo non eredita la lettura del vecchio. Tempi su orologio
  // monotono (nbm::monoMs), non sull'ora del PC che la sincronizzazione può spostare
  struct NbmCpuState
  {
    QHash<QPair<qint64, quint64>, QPair<double, qint64>> last;   // (pid, creazione) -> (CPU s, ms monotoni)
    double lastJob {-1};      // CPU s del Job Object dei decoder alla lettura precedente
    qint64 lastMs {-1};
    double dtSeconds {-1};    // durata dell'ultimo intervallo
    double jobOneCore {-1};   // decoder del Job Object (anche finiti) nell'ultimo intervallo, % di un nucleo; -1 = non noto
  };

  // IC8TEM-Claude (4/12, risorse in percentuale): CPU di ogni processo in % di UN nucleo rispetto alla lettura
  // precedente dello stesso chiamante (-1 = prima lettura)
  QList<double> nbmCpuOneCore (NbmCpuState & st, QList<nbm::ProcessUsage> const& list)
  {
    qint64 const now = nbm::monoMs ();
    double const job = nbm::jobCpuSeconds ();
    double const dt = st.lastMs >= 0 && now > st.lastMs ? (now - st.lastMs) / 1000.0 : -1;
    QList<double> cpu;
    QHash<QPair<qint64, quint64>, QPair<double, qint64>> next;
    for (auto const& u : list)
      {
        auto const key = qMakePair (u.pid, u.created);
        double v = -1;
        auto const it = st.last.constFind (key);
        if (it != st.last.cend () && now > it->second)
          v = std::max (0., 100.0 * (u.cpuSeconds - it->first) / ((now - it->second) / 1000.0));
        // IC8TEM-Claude (4/12, risorse): processo nuovo (un decoder nato dopo la lettura precedente): tutta la sua
        // CPU dall'avvio cade nell'intervallo, invece di -1 fino alla lettura dopo (quando spesso è già finito)
        else if (it == st.last.cend () && dt > 0 && u.ageSeconds > 0)
          v = 100.0 * u.cpuSeconds / std::max (dt, u.ageSeconds);
        next[key] = {u.cpuSeconds, now};
        cpu << v;
      }
    st.jobOneCore = job >= 0 && st.lastJob >= 0 && dt > 0 ? std::max (0., 100.0 * (job - st.lastJob) / dt) : -1;
    st.dtSeconds = dt;
    st.lastJob = job;
    st.lastMs = now;
    st.last = next;   // i processi finiti escono dalla tabella
    return cpu;
  }

  // quota del PC: RAM sulla RAM fisica, CPU su tutti i nuclei; CPU non nota se manca il programma stesso
  // IC8TEM-Claude (4/12, risorse): con il Job Object la CPU dei decoder viene dal suo totale (anche quelli già
  // finiti) e i processi nel Job Object non si contano una seconda volta
  nbm::ResourceShare nbmShare (QList<nbm::ProcessUsage> const& list, QList<double> const& cpu, double totalRam,
                               double jobOneCore)
  {
    nbm::ResourceShare s;
    double ram = 0, c = std::max (0., jobOneCore);
    bool known = !cpu.isEmpty () && cpu.first () >= 0;
    for (int i = 0; i < list.size (); ++i)
      {
        ram += list[i].ramMB;
        if (jobOneCore >= 0 && list[i].inJob) continue;
        if (i < cpu.size () && cpu[i] >= 0) c += cpu[i];
      }
    s.ramPct = totalRam > 0 ? 100. * ram / totalRam : 0;
    s.cpuPct = known ? c / std::max (1, nbm::cpuCount ()) : -1;
    return s;
  }

  QString nbmPct (double v) {return v < 0 ? QStringLiteral ("?") : QString::number (v, 'f', 1);}
}

extern qint32 g_iptt;
extern bool keep_msk144_frequency;   // IC8TEM-Claude (11/12, voce 178): QSY FSK441 come la QSY MSK144 col Ctrl+doppio clic
extern bool msk144qsy;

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
      setCursor (Qt::SizeHorCursor);
      setToolTip (QObject::tr ("Receive level in MS modes: adjust Vol RX (or the radio's volume) until the noise sits at 0 dB, with the radio's AGC off"));
    }
    void set (float rel, float peakRel) {m_rel = rel; m_peak = peakRel; update ();}
    // IC8TEM-Claude (7/12, IC8TEM: «la linea di riferimento dello 0 dB deve essere mobile in msk144 e fsk441»):
    // la linea dello 0 dB si trascina col mouse (doppio clic: torna al punto di serie); la zona verde la segue
    void setZero (float z) {m_zero = qBound (-15.f, z, 25.f); update ();}
    float zero () const {return m_zero;}
    std::function<void (float)> zeroMoved;
  protected:
    QRectF barRect () const {return QRectF {14, 4, width () - 28.0, 12};}
    float dbAt (double px) const
    {
      auto const bar = barRect ();
      return float ((px - bar.left ()) / bar.width () * 50.0 - 20.0);
    }
    void mousePressEvent (QMouseEvent * e) override {if (e->button () == Qt::LeftButton) moveZero (e->pos ().x ());}
    void mouseMoveEvent (QMouseEvent * e) override {if (e->buttons () & Qt::LeftButton) moveZero (e->pos ().x ());}
    void mouseReleaseEvent (QMouseEvent * e) override
    {
      if (e->button () == Qt::LeftButton && zeroMoved) zeroMoved (m_zero);
    }
    void mouseDoubleClickEvent (QMouseEvent *) override
    {
      setZero (0.f);
      if (zeroMoved) zeroMoved (m_zero);
    }
    void moveZero (double px) {setZero (std::round (dbAt (px)));}
    void paintEvent (QPaintEvent *) override
    {
      QPainter p {this};
      p.setRenderHint (QPainter::Antialiasing);
      // IC8TEM-Claude (4/12, layout 1.3.13): 14 px ai lati, cosi' le etichette «-20» e «30» non escono dal widget
      QRectF const bar = barRect ();
      auto x = [&bar] (float db) {return bar.left () + (qBound (-20.f, db, 30.f) + 20.f) / 50.f * bar.width ();};
      float const z = m_zero;
      p.fillRect (bar, palette ().color (QPalette::Base));
      p.fillRect (QRectF {QPointF {x (-20), bar.top ()}, QPointF {x (z - 6), bar.bottom ()}}, QColor {0x9a, 0xb8, 0xd8});
      p.fillRect (QRectF {QPointF {x (z - 6), bar.top ()}, QPointF {x (z + 6), bar.bottom ()}}, QColor {0x3c, 0xc0, 0x5a});
      p.fillRect (QRectF {QPointF {x (z + 6), bar.top ()}, QPointF {x (z + 15), bar.bottom ()}}, QColor {0xe8, 0xc0, 0x30});
      p.fillRect (QRectF {QPointF {x (z + 15), bar.top ()}, QPointF {x (30), bar.bottom ()}}, QColor {0xe0, 0x40, 0x30});
      // linea di riferimento dello 0 dB (mobile)
      p.setPen (QPen {QColor {0xff, 0xff, 0xff}, 2});
      p.drawLine (QPointF {x (z), bar.top () - 3}, QPointF {x (z), bar.bottom () + 3});
      // livello attuale come cursore nero, picco come trattino
      p.setPen (QPen {Qt::black, 3});
      p.drawLine (QPointF {x (m_rel), bar.top () - 2}, QPointF {x (m_rel), bar.bottom () + 2});
      p.setPen (QPen {Qt::black, 1});
      p.drawLine (QPointF {x (m_peak), bar.top ()}, QPointF {x (m_peak), bar.bottom ()});
      p.setPen (palette ().color (QPalette::WindowText));
      auto f = font (); f.setPointSizeF (f.pointSizeF () * 0.8); p.setFont (f);
      // tacche relative alla linea dello 0 dB
      for (int db = -40; db <= 40; db += 10)
        {
          float const at = z + db;
          if (at < -20.f || at > 30.f) continue;
          p.drawLine (QPointF {x (at), bar.bottom ()}, QPointF {x (at), bar.bottom () + 3});
          p.drawText (QRectF {x (at) - 15, bar.bottom () + 2, 30, 12}, Qt::AlignCenter,
                      db == 0 ? QStringLiteral ("0 dB") : QString::number (db));
        }
    }
  private:
    float m_rel {-20.f};
    float m_peak {-20.f};
    float m_zero {0.f};
  };
}

extern "C" void nbm_msk144_pick_ (short * id2, int * npts, float * t0, float * t1, int * nutc, int * ntol, int * nrx,
                                  int * ndepth, double const * pcoeffs, char * mycall, char * hiscall, char * datadir,
                                  char * lines, int * nlines, fortran_charlen_t, fortran_charlen_t, fortran_charlen_t,
                                  fortran_charlen_t);
extern "C" void nbm_msk_set_single_ (int * n);   // lib/nbm_mskavg.f90, voce 9e

extern "C" void azdist_ (char * MyGrid, char * HisGrid, double * utch, int * nAz, int * nEl,
                         int * nDmiles, int * nDkm, int * nHotAz, int * nHotABetter,
                         fortran_charlen_t, fortran_charlen_t);

namespace
{
  // barretta di livello del bozzetto WSPR: verde fino al livello giusto, rossa oltre
  class WsprLevelBar final : public QWidget
  {
  public:
    WsprLevelBar (float const * db, QWidget * parent) : QWidget {parent}, db_ {db}
    {
      setFixedSize (72, 12);
    }
  protected:
    void paintEvent (QPaintEvent *) override
    {
      QPainter p {this};
      // IC8TEM-Claude (5/12, tema scuro): pista nel colore del tema scuro (proprieta' nbmTrack, messa da
      // nbmRefreshMockup); senza, il grigio chiaro di sempre (temi chiari e WSJT-X classico)
      auto const track = property ("nbmTrack").value<QColor> ();
      p.fillRect (rect (), track.isValid () ? track : QColor {0xe0, 0xe0, 0xe0});
      float const v = std::max (0.f, std::min (90.f, *db_));
      int const w = int (width () * v / 90.f);
      int const green = int (width () * 0.72);
      p.fillRect (0, 0, std::min (w, green), height (), QColor {0x1e, 0xc0, 0x1e});
      if (w > green) p.fillRect (green, 0, w - green, height (), QColor {0xe0, 0x20, 0x20});
    }
  private:
    float const * db_;
  };

  // IC8TEM-Claude (5/12, tema scuro): pulsante «Caccia W&P+». Sui temi chiari e su WSJT-X classico gli
  // stessi colori di prima (spento bianco con scritta blu, acceso blu pieno); sui temi scuri spento nel
  // colore delle pillole del tema, acceso nel colore d'accento: i due stati restano ben distinti.
  QString nbmHuntButtonCssBase (bool on, QString const& theme)
  {
    if (!nbm::isDarkTheme (theme))
      return on
        ? QStringLiteral ("QPushButton#nbmHuntButton {background: #1F6FD1; color: #fff; border: 1px solid #1F6FD1; border-radius: 6px; padding: 6px 14px; font-weight: 600;}")
        : QStringLiteral ("QPushButton#nbmHuntButton {background: #fff; color: #2554A0; border: 1px solid #D5DCEA; border-radius: 6px; padding: 6px 14px; font-weight: 600;}");
    auto const c = [&theme] (char const * v) {return nbm::themeColor (theme, QString::fromLatin1 (v));};
    return on
      ? QStringLiteral ("QPushButton#nbmHuntButton {background: %1; color: %2; border: 1px solid %1; border-radius: 6px; padding: 6px 14px; font-weight: 600;}")
          .arg (c ("accent"), c ("accentfore"))
      : QStringLiteral ("QPushButton#nbmHuntButton {background: %1; color: %2; border: 1px solid %3; border-radius: 6px; padding: 6px 14px; font-weight: 600;}"
                        " QPushButton#nbmHuntButton:hover {border-color: %4;}")
          .arg (c ("pill"), c ("pillfore"), c ("muted"), c ("accent"));
  }

  // IC8TEM-Claude (5/12, schermi piccoli): sotto 1600x900 il pulsante della Caccia sottile come gli altri
  // (con 6 px di imbottitura la scritta veniva tagliata a meta')
  QString nbmHuntButtonCss (bool on, QString const& theme)
  {
    auto css = nbmHuntButtonCssBase (on, theme);
    if (nbm::isSmallScreen ())
      css.replace (QStringLiteral ("padding: 6px 14px;"), QStringLiteral ("padding: 0px 8px; font-size: 8pt;"));
    return css;
  }

  // IC8TEM-Claude (5/12, tema scuro): riquadro di stato della Caccia, azzurro chiaro sui temi chiari
  QString nbmHuntStatusCss (QString const& theme)
  {
    if (!nbm::isDarkTheme (theme))
      return QStringLiteral ("QLabel {background: #EBF5FF; border: 1px solid #cfe3fb; border-radius: 6px; padding: 6px 10px; color: #1B2430;}");
    return QStringLiteral ("QLabel {background: %1; border: 1px solid %2; border-radius: 6px; padding: 6px 10px; color: %3;}")
      .arg (nbm::themeColor (theme, "accentsoft"), nbm::themeColor (theme, "pillborder"), nbm::themeColor (theme, "fore"));
  }

  // IC8TEM-Claude (5/12, tema scuro): le parole evidenziate nel riquadro della Caccia (blu #1F6FD1, rosso
  // #c0392b, anche dentro le traduzioni) sul fondo scuro avevano contrasto 3:1 o meno; nei temi scuri
  // diventano il colore d'accento del tema e un rosso chiaro (oltre 5:1). Temi chiari invariati.
  QString nbmHuntStatusText (QString text, QString const& theme)
  {
    if (!nbm::isDarkTheme (theme)) return text;
    text.replace (QStringLiteral ("#1F6FD1"), nbm::themeColor (theme, "accent"), Qt::CaseInsensitive);
    text.replace (QStringLiteral ("#c0392b"), QStringLiteral ("#FF7A6E"), Qt::CaseInsensitive);
    return text;
  }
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
  QPointer<QLabel> statusRig;
  QPointer<QLabel> statusOp;
  QPointer<QLabel> statusNet;
  QPointer<QLabel> statusDoppler;
  QPointer<QLabel> statusAudio;   // 1.0.3: spia del livello audio
  QPointer<QLabel> statusLast;    // 4/12: ultimo messaggio trasmesso, riga a se'
  QPointer<QLabel> statusRigKey;  // 4/12: etichette a sinistra delle righe che si nascondono
  QPointer<QLabel> statusLastKey;
  QPointer<QLabel> statusDopplerKey;
  float audioAvg {-1.f};
  int audioState {-1};
  QPointer<QLabel> q65Ftol;
  QPointer<QComboBox> depth;
  QPointer<QWidget> qsoCard;
  QPointer<QLabel> errorBanner;
  QPointer<QDialog> moreDlg;
  MsLevelBar * msBar {nullptr};
  QString lastMode;
  QPointer<QSlider> rxGain;
  QPointer<QLabel> rxGainValue;   // O4 (9/12): valore dB sotto l'etichetta (doppio clic, rotella), non piu' casella
  bool noAudioWarned {false};
  bool catMeterWarned {false};   // IC8TEM-Claude (5/12): avviso letture CAT mancanti, una volta per sessione
  qint64 monitorSince {0};
  QTimer * timer {nullptr};
  // ---- bozzetto WSPR (G12)
  nbm::TopBars * bars {nullptr};
  QVBoxLayout * leftLayout {nullptr};
  QVBoxLayout * asideLayout {nullptr};
  QHBoxLayout * bigRow {nullptr};
  // IC8TEM-Claude (7/12): Tune con la tendina della durata in un widget proprio (la griglia 2x3 della v4 non c'e' piu', voce 60)
  QPointer<QWidget> tuneW;                  // Tune con la tendina della durata, in un widget proprio
  QHBoxLayout * volRow {nullptr};
  QPointer<QWidget> qsoTop;
  QPointer<QScrollArea> qsoScroll;          // IC8TEM-Claude (4/12, layout 1.3.13): parte alta della scheda, scorre in verticale
  QPointer<QScrollArea> asideScroll;        // colonna Stato/Code/Decodifica, scorre in verticale
  QPointer<QSplitter> bodySplit;            // IC8TEM-Claude (5/12, colonna destra): parte principale | colonna delle schede
  QPointer<QWidget> asideWindow;            // IC8TEM-Claude (9/12, voce 100): finestra separata della colonna (al primo uso)
  bool asideDetached {false};               // la colonna sta nella finestra separata
  bool asideNarrow {false};                 // vista con la colonna destra stretta (compatta, MSHV, JTDX)
  int asideScrollMaxW {0};                  // larghezza massima della colonna nel divisore (per rimetterla)
  QPointer<QWidget> body;                   // corpo della finestra (margini compatti)
  QPointer<QListWidget> pileupList;
  QPointer<QLabel> pileupNote;
  QPointer<QWidget> listsCard;
  QPointer<QWidget> statusCard;
  QPointer<QLabel> listsTitle;
  QPointer<QListWidget> foxList;
  QPointer<QWidget> aside;
  QPointer<QLabel> lhCols;
  QList<QPointer<QWidget>> normalAside;
  QPointer<QWidget> legendNormal;
  QPointer<QWidget> legendWspr;
  QPointer<QWidget> wsprHeardCard;
  QPointer<QLabel> wsprHeardText;
  QPointer<QWidget> cycleCard;
  QPointer<QLabel> cycleClock;
  QPointer<QLabel> cycleState;
  QPointer<QLabel> cycleDecodeAt;
  QPointer<QProgressBar> cycleBar;
  QList<QPointer<QLabel>> cycleSlots;
  QPointer<QSlider> txPct;
  QPointer<QLabel> txPctValue;
  QPointer<QLabel> cycleNext;
  QPointer<QWidget> txCard;
  QPointer<QLabel> txType;
  QPointer<QLabel> txBig;
  QPointer<QLabel> txMsg;
  QPointer<QLabel> txAbs;
  QPointer<QLabel> txTrvBadge;
  QPointer<QLabel> txTrvText;
  QPointer<QWidget> hopCard;
  QPointer<QGridLayout> hopGrid;
  QPointer<QCheckBox> hopActive;
  QPointer<QLabel> hopNow;
  QPointer<QWidget> wsprLevel;
  QPointer<QLabel> wsprLevelLabel;
  QList<qint64> wsprTxSlots;   // inizio (ms UTC) delle mie trasmissioni WSPR
  bool wspr {false};
  bool wsprBuilt {false};
  float lastDb {0.f};
  // IC8TEM-Claude (4/12, layout banda a tutta altezza): Attivita' di banda a tutta altezza a sinistra,
  // a destra Frequenza RX e sotto la scheda dei comandi con Tx1-Tx6 in colonna; nelle finestre
  // strette si torna per gradi alla disposizione classica (scheda sotto i due pannelli)
  QPointer<QWidget> leftCol;               // colonna sinistra: contiene il divisore dei pannelli
  QPointer<QWidget> rightCol;              // secondo pannello del divisore: Frequenza RX + comandi
  QVBoxLayout * rightLayout {nullptr};
  QHBoxLayout * qsoTopLayout {nullptr};    // [comandi] (IC8TEM-Claude 4/12, layout 1.3.13: info e Tx stanno nella riga sopra)
  QVBoxLayout * cmdCol {nullptr};          // [comandi]
  bool txColumn {false};                   // Tx1-Tx6 in una colonna (a destra di frequenza/orologio)
  bool qsoRight {false};                   // scheda dei comandi sotto la Frequenza RX
  int tier {-1};                           // 0 banda a tutta altezza, 1 classica (nbmFitMainArrangement)
  bool fitPending {false};
  bool fitBusy {false};
  bool splitRestored {false};
  QString fitKey;                          // modo/pagina/carattere delle misure in cache
  int remeasureReal {-1};                  // voce 322: minimo vero della scheda all'ultima misura rifatta (niente giri a vuoto)
  QList<int> sizesLeft;                    // misure del divisore nelle due disposizioni
  QList<int> sizesRight;
  // IC8TEM-Claude (4/12, layout 1.3.12 corretto): scheda dei comandi compattabile e scelta manuale
  QVBoxLayout * qsoV {nullptr};            // layout verticale della scheda dei comandi
  QPointer<QWidget> infoW;                 // frequenza, orologio, periodo, radio, DX Call/Locatore
  QPointer<QWidget> infoRowW;              // riga sopra i comandi: info, Tx1-Tx6, strumento
  QHBoxLayout * infoRowLayout {nullptr};
  QPointer<QWidget> meter;                 // strumento di WSJT-X (di solito nascosto)
  QPointer<QWidget> volW;                  // Vol RX / AGC / Vol TX (contenitore di volRow)
  QHBoxLayout * volRow2 {nullptr};         // IC8TEM-Claude (4/12, layout 1.3.13): seconda riga dei volumi (Vol TX)
  QHBoxLayout * volTxGrp {nullptr};        // Vol TX: etichetta, cursore, valore
  // IC8TEM-Claude (11/12, IZ7NLJ: schermata della 1.9.0 in MSK144, vista MSHV a 1280 px; IC8TEM: «devi togliere tutti gli
  // spazi vuoti»): etichetta e valore dei volumi (Vol RX / 0 dB, AGC, Vol TX), uno sotto l'altro; nella MSHV, con i volumi
  // in colonna a destra di Tx1-Tx6, la colonna (strumento + 3 volumi su due righe) era piu' alta del blocco DX e di
  // Tx1-Tx6 e sotto di loro restavano ~60 px vuoti. Li' vanno su una riga: «Vol RX 0 dB ━━━»
  QList<QPointer<QBoxLayout>> volLabelCols;
  // IC8TEM-Claude (11/12, IZ7NLJ, seconda parte; IC8TEM: «Sì, toglilo», cioe' lo spazio vuoto a destra delle righe dei
  // comandi): nella MSHV, con i comandi sotto Tx1-Tx6, la riga 3 (BP, Menu', Watchdog TX) va in coda alla riga 2 (Sh,
  // Auto Seq, Genera messaggi standard... Ignora), che a 1256 px finiva a 815 px lasciando mezza riga vuota, e la barra
  // di livello MS lascia la cima della colonna dei volumi per la riga dei pulsanti grandi (anche li' mezza riga vuota):
  // la scheda perde una riga e la colonna dei volumi non e' piu' alta del blocco DX. nbmJoinCmdRows / nbmSetCardCompact
  QBoxLayout * cmdHome {nullptr};          // layout delle righe dei comandi (riga 1, riga 2, stato Caccia, riga 3)
  QSpacerItem * cmdJoinGap {nullptr};      // stacco fra Ignora e BP quando la riga 3 e' in coda alla riga 2
  // IC8TEM-Claude (12/12, IZ7NLJ, versione disegnata da IC8TEM: «ti correggo la versione della finestra, produci»)
  QSpacerItem * msStatusGap1 {nullptr};    // stacco prima della barra di livello nella riga «TX:» del display MS
  QSpacerItem * msStatusGap2 {nullptr};    // stacco prima di Menu'
  QSpacerItem * row1FormGap {nullptr};     // stacco fra Stop e F Tol
  QPointer<QWidget> cmdMore;               // widget delle righe dei comandi (nbmMoreBar)
  QBoxLayout * modePanelLayout {nullptr};  // Tx pari/1o e Blocca la Freq Tx accanto (o sopra) ai parametri del modo
  QBoxLayout * seqLayout {nullptr};        // Auto Seq accanto (o sopra) alla risposta al CQ
  int loggedW {-1};                        // larghezza della colonna nell'ultima riga di registro
  qint64 loggedMs {0};
  int fitCount {0};                        // passaggi senza riga di registro perche' non entra nulla (finestra non ancora misurata)
  QSpacerItem * volGap {nullptr};          // spazio fra i pulsanti grandi e i volumi sulla stessa riga
  int compact {0};                         // 0..4, vedi nbmSetCardCompact (4 = stretta, voce 320)
  int needs[5] {};                         // larghezza minima della scheda (riquadro) per compattazione
  int rowInfo {0}, rowCmd {0}, rowCmdNarrow {0}, rowBig {0}, rowVol {0}, rowVolNarrow {0};
  // IC8TEM-Claude (4/12, layout 1.3.13): la scheda si accorcia anche in altezza (nbmSetCardTall):
  //   0 bozzetto (frequenza, orologio e DX uno sotto l'altro), 1 frequenza/orologio accanto a DX,
  //   2 come 1 e Tx1-Tx6 in griglia 2x3. Misure per compattazione (larghezza) e variante (altezza).
  int tall {0};
  int needW[5][3] {};                      // larghezza minima della scheda
  int needH[5][3] {};                      // altezza preferita della scheda (tutto visibile, niente scorrimento)
  QVBoxLayout * infoV {nullptr};           // blocco frequenza/orologio/DX (una colonna)
  QHBoxLayout * infoH {nullptr};           // ... oppure due colonne affiancate
  QVBoxLayout * infoColA {nullptr};
  QVBoxLayout * infoColB {nullptr};
  QHBoxLayout * infoLabRow {nullptr};      // variante 2: istanza e radio su una riga
  QVector<QPair<QWidget *, QLayout *>> infoParts;   // pezzi del blocco, nell'ordine del bozzetto
  QPointer<QWidget> bottomW;               // pulsanti grandi e volumi (fuori dal riquadro che scorre)
  QPointer<QScrollArea> bottomScroll;      // ... in un riquadro che scorre solo di lato (NbmHScroll)
  QVBoxLayout * bottomV {nullptr};
  QVBoxLayout * upperV {nullptr};          // contenuto del riquadro che scorre
  bool overflow {false};                   // colonna piu' stretta di tutto: la scheda scorre anche di lato
  QPointer<QLabel> rhCols;                 // «per me e QSO in corso» nella testata di Frequenza RX
  qint64 noFitSinceMs {0};                 // da quando non entra nulla (le prime misure non si scrivono)
  bool logPending {false};
  int loggedH {-1};                        // altezza della colonna nell'ultima riga di registro
  std::function<void (int)> setTall;      // variante in altezza della scheda (0..2)
  std::function<void (bool)> setOverflow;  // pulsanti grandi e volumi dentro il riquadro che scorre
  QString arrangement {QStringLiteral ("auto")};   // NBM/Layout/Arrangement: auto, band, classic
  bool fallback {false};                   // scelta manuale che non entra: ripiego
  bool choiceChanged {false};
  QString loggedArrangement;
  // IC8TEM-Claude (5/12, scelta disposizione): banda a tutta altezza con il pannello piu' stretto di una
  // riga intera (nbmBandPaneMinWidth relaxed), voci del menu per dire quando la scelta non entra
  bool bandNarrow {false};
  QPointer<QAction> arrBandAct;
  QPointer<QAction> arrClassicAct;
  QString arrNote;                         // «non entra: mancano ...» mostrato nel menu (vuoto se entra)
  // IC8TEM-Claude (5/12, scelta disposizione): la barra di stato di WSJT-X e' nascosta per sempre, quindi
  // l'avviso subito dopo la scelta dal menu e' un riquadro sopra la colonna sinistra (fuori dal layout:
  // non cambia le misure) che si chiude da solo o col clic
  QPointer<QLabel> arrToast;
  // la scelta precedente era fatta a una misura vera (non il primo passaggio a ~470 px in cui non entra
  // nulla): solo allora vale il margine di 24 px per cambiare
  bool settled {false};
  int narrowPushW {-1};                    // larghezza a cui il pannello stretto ha preso lo spazio libero
  // IC8TEM-Claude (6/12, IC8TEM: «finestra minimale», bozzetto Istanze-compatte-proposta): Vista › Compatta,
  // per due NBMODES affiancati su 1920x1080. Una riga di comandi al posto di barra dei menu e pillole,
  // Attivita' di banda a tutta altezza, a destra Frequenza RX, la scheda dei comandi e Multi Answer.
  bool compactView {false};                 // NBM/Layout/Compact
  bool listsInRight {false};               // la scheda «Code e liste» sta nella colonna destra (vista compatta)
  QPointer<QAction> compactAct;
  QPointer<QWidget> compactBar;
  QPointer<QToolButton> compactMenuBtn;
  QPointer<QComboBox> compactBand;
  QPointer<QComboBox> compactMode;
  QPointer<QLabel> compactFreq;
  QPointer<QLabel> compactClock;
  QPointer<QLabel> compactPeriod;
  QPointer<QPushButton> compactFilter;      // IC8TEM-Claude (8/12): «Filtri» nella fascia della vista compatta
  QPointer<QLabel> compactAudio;
  QPointer<QLabel> compactCat;
  QPointer<QLabel> compactInst;            // nome dell'istanza nel suo colore
  QPointer<QAction> compactMenuAct;        // Ctrl+Maiusc+M, attiva solo nella vista compatta
  QPointer<QWidget> maOffCard;             // Multi Answer spento: riquadro piccolo con l'interruttore
  QList<QPair<QString, QPointer<QAction>>> compactModes;
  QStringList compactBandSig;              // elenco mostrato nella tendina delle bande (si rifa' solo se cambia)
  QStringList compactModeSig;
  QColor instColor;
  // IC8TEM-Claude (8/12, voce 67, bozzetto MSHV-approvato): disposizione MSHV a finestra singola. Stessa fascia della
  // vista compatta, sotto il display MS dentro la finestra, poi pillole dei modi e delle bande, le due finestre delle
  // decodifiche affiancate (disposizione classica) e la scheda dei comandi
  bool mshvView {false};                   // NBM/Layout/Mshv
  QPointer<QWidget> mshvTop;               // contenitore del display MS (fra la fascia e le pillole)
  bool pingWasOpen {false};                // il display MS era aperto in una finestra sua prima di entrare
  // IC8TEM-Claude (8/12, O9): misure dello spettro prima di entrare nella finestra; margini e spaziature tolti
  int wfMinH {0}, wfMaxH {QWIDGETSIZE_MAX};
  struct Tight {QPointer<QLayout> l; QMargins m; int hs {-1}, vs {-1};};
  QList<Tight> tight;
  QPointer<QAction> viewNormalAct;         // Vista › Disposizione finestra: Normale / Compatta / MSHV
  QPointer<QAction> viewCompactAct;
  QPointer<QAction> viewMshvAct;
  QList<int> mshvSplit;                    // misure del divisore delle decodifiche prima della vista MSHV (si rimettono uscendo)
  // IC8TEM-Claude (9/12, voce 95): vista MSHV nei modi MS, comandi a destra di Tx1-Tx6 (NbmMshvMsCard.hpp)
  nbm::MshvMsCard msCard;
  int msSideNeed {0};                      // larghezza minima della scheda con i comandi a destra (0 = da misurare)
  QString msSideBase;                      // chiave delle misure (modo, pagina, carattere...) per cui vale msSideNeed
  QBoxLayout * cmdRow2 {nullptr};          // riga Auto Seq, Genera messaggi standard, Log QSO...
  QBoxLayout * cmdRow3 {nullptr};          // riga CQ/73, BP, Menu', Watchdog
  // IC8TEM-Claude (11/12, voce 320, IC8TEM: «mi serve stringere!»): compattazione 4 della scheda (finestra stretta).
  // Seconda riga dei comandi (Macro, Log QSO, Cancella, Ignora... sotto Genera messaggi standard) e griglia dei
  // parametri del modo, che va su due righe (NbmCardNarrow.hpp)
  QBoxLayout * cmdRow2b {nullptr};
  QBoxLayout * cmdRow1 {nullptr};          // voce 321: riga 1 dei comandi (Tx CQ, SWL..., parametri del modo)
  QBoxLayout * cmdRow1b {nullptr};         // voce 321: seconda riga, per il gruppo Tx CQ/SWL nella compattazione 4
  QBoxLayout * cqGroup {nullptr};          // voce 321: Tx CQ nnn, Tx CQ, Rientro CQ, Rx All + DXped, SWL, Best S+P...
  QGridLayout * modeForm {nullptr};
  // La compattazione 4 vale solo nella vista normale: nella compatta, nella MSHV e nella JTDX la scheda ha le sue regole
  // (voce 60, 95, 98) e in WSPR non ci sono Tx1-Tx6. Altrove nbmSetCardCompact la riporta alla 3.
  bool cardNarrowOk () const
  {
    return !compactView && !jtdxView && !mshvView && !g19 && !wspr && !msCard.side
        && upperV && infoRowW && infoRowLayout && cmdRow2 && cmdRow2b;
  }
  // IC8TEM-Claude (10/12, voce 111, IC8TEM: «puoi spostare qualcosa dove ho messo il riquadro rosso?»): nella vista
  // normale, con i volumi in colonna a destra di Tx1-Tx6, sotto di loro restava vuoto. Ci vanno W&P, Caccia W&P+ e ⚙
  // (dalla riga 3), Locatori e DXCC (dalla colonna Decodifica, dove finiva tagliato) e Watchdog TX (dalla riga 3).
  // Gli stessi widget: si spostano soltanto e tornano al loro posto nelle altre viste (nbmPlaceSideExtra).
  QPointer<QWidget> sideExtra;             // contenitore sotto i volumi (dentro volW, nascosto fuori dalla vista normale)
  QHBoxLayout * sideRowA {nullptr};        // W&P, Caccia W&P+, ⚙
  QHBoxLayout * sideRowB {nullptr};        // Locatori e DXCC, Watchdog TX
  bool sideOn {false};
  QPointer<QWidget> wdLabel;               // «Watchdog TX» della riga 3
  QPointer<QWidget> asideGrid;             // «Locatori e DXCC…» della colonna Decodifica
  QPointer<QBoxLayout> asideGridHome;      // ... il suo layout
  // IC8TEM-Claude (8/12, bozzetto JTDX-approvato, fase 1): disposizione JTDX. I widget di sempre (frequenza, DX, Tx1-Tx6,
  // pulsanti...) vengono prestati a tre contenitori (sopra Frequenza RX, sotto Frequenza RX, colonna stretta a destra)
  // e tornano esattamente al loro posto uscendo: layout, posizione, stretch, misure, genitore
  struct Borrowed
  {
    QPointer<QWidget> w;
    QPointer<QWidget> parent;
    QPointer<QLayout> layout;
    int index {-1}, row {-1}, col {-1}, rowSpan {1}, colSpan {1}, stretch {0};
    Qt::Alignment align;
    QSize minS, maxS;
    QSizePolicy pol;
  };
  bool jtdxView {false};                   // NBM/Layout/Jtdx
  QPointer<QAction> viewJtdxAct;
  QPointer<QWidget> jtdxTop;               // comandi sopra Frequenza RX
  QPointer<QWidget> jtdxBottom;            // pulsanti, Tx1-Tx6 e livello sotto Frequenza RX
  QPointer<QWidget> jtdxSide;              // voce 162: non piu' usata (Vol TX accanto allo strumento, i pulsanti fra le coppie)
  QList<Borrowed> jtdxBorrowed;            // in ordine di prestito: si rendono al contrario
  int jtdxTabsMin {-1};                    // voce 98: minimo della scheda Tx prima della vista JTDX
  bool qsoWant {true};                     // scheda dei comandi da mostrare uscendo (vista SWL)
  QSize bandMin, bandMax;                  // misure del pannello Attivita' di banda prima della vista
  QList<int> jtdxSplit;
  QList<QPointer<QWidget>> jtdxOwn;        // fasi 2-3: comandi nuovi della vista (si cancellano uscendo)
  QList<std::function<void ()>> jtdxSyncs; // li riallinea all'impostazione che comandano
  QPointer<QTimer> jtdxSyncTimer;
  // IC8TEM-Claude (8/12, voce 60, G19, bozzetto Istanze-compatte-approvato, IC8TEM: «quale delle due e' piu'
  // compatta?» -> questa): corpo della vista compatta. La scheda dei comandi sparisce; i suoi widget vengono
  // prestati (come nella vista JTDX) alla colonna destra stretta e tornano al loro posto uscendo
  bool g19 {false};                        // colonna destra G19 applicata (compatta e non WSPR)
  QList<Borrowed> g19Borrowed;
  QPointer<QWidget> g19Side;               // DX Call/Locatore, Tx1-Tx6 su due colonne, 8 pulsanti
  QPointer<QPushButton> g19Auto;           // «Auto» = Auto Seq come pulsante
  int g19RhStretch {-1};                   // stretch di Frequenza RX prima della vista
  QSize g19RightMin, g19RightMax;
  int g19BandMin {-1};                     // minimo di Attivita' di banda prima della vista (mezzo schermo 1366: 150 px)
  QString g19LhCols;
  // voce 60c (9/12): mezzo schermo 1366x768. Larghezza della colonna nella finestra larga (316 px o di piu') e in
  // quella stretta (sotto 900 px: la piu' piccola dove Tx1-Tx6 e i pulsanti stanno interi); pulsanti su 4 o 3 colonne
  int g19FullW {316}, g19NarrowW {0};
  // IC8TEM-Claude (10/12, voce 149, IC8TEM: «vista compatta mi piacerebbe allargarla di più» -> «Colonna destra»):
  // larghezza scelta trascinando il divisore (0 = quella di serie); NBM/Layout/CompactRightW, per istanza
  int g19UserW {0}, g19UserWNarrow {0};    // finestra larga / stretta (sotto 900 px): NBM/Layout/CompactRightWNarrow
  bool g19DragHooked {false};
  QPointer<QTimer> g19SaveTimer;           // scrive le due larghezze a trascinamento finito
  QList<int> g19Split;                     // misure del divisore prima della vista compatta (si rimettono uscendo)
  bool g19SplitRight {false};              // disposizione (mk.qsoRight) di quelle misure
  QPointer<QWidget> g19Buttons;
  int g19BtnCols {4};
  // scheda Multi Answer della vista compatta
  QPointer<QWidget> maCard;
  QPointer<QWidget> maBox;                 // contenitore di maCard nella colonna G19 (NbmNoHfwBox)
  QPointer<QCheckBox> maSwitch;
  QPointer<QLabel> maState;                // «3/3 slot · coda 2 · −4,8 dB/slot»
  QPointer<QLabel> maOffText;
  QPointer<QTreeWidget> maSlots;
  QPointer<QLabel> maQueueHead;
  QPointer<QTreeWidget> maQueue;
  QPointer<QLabel> maFoot;
  // fascia in basso: periodo, Ricezione, modo · profondita', decodifiche, scheda audio
  QPointer<QWidget> compactFoot;
  QPointer<QProgressBar> footPeriod;
  QPointer<QLabel> footState;
  QPointer<QLabel> footMode;
  QPointer<QLabel> footCount;
  QPointer<QLabel> footAudio;
  QPointer<QProgressBar> compactLevel;     // barretta del livello accanto a Filtri
  QPointer<QLabel> compactLevelDb;
  QPointer<QPushButton> compactGrid;               // IC8TEM-Claude (10/12, voce 104): Locatori e DXCC nella fascia
  QPointer<QToolButton> compactWp;                 // W&P nella fascia
  QPointer<nbm::compactbar::Fitter> compactBarFit; // fascia che si adatta alla larghezza
  // titolo, icona (barra di Windows) e finestra Spettro nel colore dell'istanza
  QString savedTitle;
  QIcon savedIcon;
  QString savedGraphTitle;
  QIcon savedGraphIcon;
  bool titleSaved {false};
  // voce 118: icone di partenza (prima di ogni quadratino), per non dipingere il quadratino due volte
  QIcon baseIcon;
  QIcon baseGraphIcon;
  bool baseIconSaved {false};
};

namespace
{
  // IC8TEM-Claude (6/12, vista compatta): tendina che si riempie appena prima di aprirsi (bande e modi
  // visibili possono cambiare da Impostazioni o da «Pulsanti di modi e bande»)
  class NbmPopupCombo final : public QComboBox
  {
  public:
    using QComboBox::QComboBox;
    std::function<void ()> beforePopup;
    void showPopup () override
    {
      if (beforePopup) beforePopup ();
      QComboBox::showPopup ();
    }
  };

  QFrame * card (QWidget * parent)
  {
    auto * f = new QFrame {parent};
    f->setObjectName ("nbmCard");
    f->setAttribute (Qt::WA_StyledBackground);
    return f;
  }

  // IC8TEM-Claude (4/12, layout banda a tutta altezza): osserva i cambi di larghezza della colonna
  // sinistra e la comparsa/scomparsa del pannello Frequenza RX; non sposta nulla dentro l'evento,
  // chiama solo la funzione (che rimanda al giro successivo del ciclo degli eventi)
  class NbmArrangeWatch final : public QObject
  {
  public:
    // IC8TEM-Claude (4/12, layout 1.3.13): heightToo = anche i cambi di altezza (la scelta della
    // disposizione ora guarda anche l'altezza della colonna)
    NbmArrangeWatch (std::function<void ()> f, QObject * parent, bool heightToo = false)
      : QObject {parent}, f_ {std::move (f)}, heightToo_ {heightToo} {}
  protected:
    bool eventFilter (QObject * o, QEvent * e) override
    {
      switch (e->type ())
        {
        case QEvent::Resize:
          {
            auto const * re = static_cast<QResizeEvent *> (e);
            if (re->oldSize ().width () != re->size ().width ()
                || (heightToo_ && re->oldSize ().height () != re->size ().height ())) f_ ();
          }
          break;
        case QEvent::ShowToParent:
        case QEvent::HideToParent:
          f_ ();
          break;
        default:
          break;
        }
      return QObject::eventFilter (o, e);
    }
  private:
    std::function<void ()> f_;
    bool heightToo_;
  };

  // IC8TEM-Claude (4/12, layout 1.3.12 corretto): colonna sinistra del corpo. In 1.3.12 il suo minimo
  // era imposto con setMinimumWidth: Qt lo fa rispettare anche quando il layout del corpo ha meno
  // spazio (finestra massimizzata), cosi' la colonna si allargava SOTTO la colonna Stato/Decodifica.
  // Qui il minimo e' solo un suggerimento (minimumSizeHint): fa crescere il minimo della finestra
  // come in 1.3.11, ma se lo spazio non basta la colonna si stringe e il contenuto resta dentro.
  class NbmLeftColumn final : public QWidget
  {
  public:
    explicit NbmLeftColumn (QWidget * parent) : QWidget {parent} {}
    void setMinWidthHint (int w)
    {
      if (w == w_) return;
      w_ = w;
      updateGeometry ();
    }
    // IC8TEM-Claude (4/12, layout 1.3.12 corretto): anche la larghezza preferita e' fissata dalla
    // scelta (la disposizione meno compatta), non dalla disposizione corrente: se seguisse la
    // disposizione, cambiare disposizione cambierebbe la larghezza della colonna e la scelta
    // potrebbe saltare avanti e indietro a ogni ridimensionamento
    void setWidthHint (int w)
    {
      if (w == h_) return;
      h_ = w;
      updateGeometry ();
    }
    QSize minimumSizeHint () const override
    {
      QSize s = QWidget::minimumSizeHint ();
      if (w_ >= 0) s.setWidth (w_);
      return s;
    }
    QSize sizeHint () const override
    {
      QSize s = QWidget::sizeHint ();
      if (h_ >= 0) s.setWidth (std::max (h_, w_));
      return s;
    }
  private:
    int w_ {-1};
    int h_ {-1};
  };

  // IC8TEM-Claude (4/12, layout 1.3.13): riquadro che scorre in verticale, per la parte alta della
  // scheda dei comandi (frequenza, DX, Tx1-Tx6, comandi) e per la colonna Stato/Code/Decodifica.
  // In 1.3.13 la finestra era piu' bassa della somma dei minimi e Qt schiacciava i widget sotto la
  // loro altezza: Nominativo DX coperto da Ricerca/Aggiungi, pannelli delle decodifiche a due righe,
  // Profondita'/Filtri sovrapposti nella colonna Decodifica. Qui il contenuto ha sempre la sua altezza
  // preferita (mai meno) e, se lo spazio non basta, scorre: niente si sovrappone. Misura preferita =
  // il contenuto intero; misura minima = larghezza del contenuto (piu' la barra) e un'altezza bassa,
  // cosi' la finestra sta anche in uno schermo da 768 righe.
  class NbmVScroll final : public QScrollArea
  {
  public:
    NbmVScroll (char const * name, int minH, QWidget * parent) : QScrollArea {parent}, minH_ {minH}
    {
      setObjectName (name);
      setFrameShape (QFrame::NoFrame);
      setWidgetResizable (true);
      setHorizontalScrollBarPolicy (Qt::ScrollBarAsNeeded);   // ultimo ripiego: finestra piu' stretta del minimo
      setVerticalScrollBarPolicy (Qt::ScrollBarAsNeeded);
      setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Maximum);
      setAutoFillBackground (false);
      viewport ()->setAutoFillBackground (false);
      setStyleSheet (QStringLiteral ("QScrollArea#%1 {background: transparent; border: none;}"
                                     " QScrollArea#%1 > QWidget#qt_scrollarea_viewport {background: transparent;}").arg (name));
    }
    void setContent (QWidget * w)
    {
      setWidget (w);
      w->setAutoFillBackground (false);
      w->installEventFilter (this);
      fixSoon ();
    }
    int barWidth () const {return style ()->pixelMetric (QStyle::PM_ScrollBarExtent, nullptr, this);}
    // IC8TEM-Claude (5/12, colonna destra, dopo la revisione): rimisura il contenuto anche quando cambia
    // solo la larghezza della vista (compare o sparisce la barra verticale, la colonna si stringe): prima
    // l'altezza restava quella misurata senza barra e una riga andata a capo (Stato › Attivita', «WD:6m»)
    // finiva tagliata sotto la riga dopo. Solo per la colonna destra: la parte alta della scheda ha gia'
    // la sua misura dalla disposizione.
    void trackViewportWidth ()
    {
      viewport ()->installEventFilter (this);
      vpW_ = viewport ()->width ();
    }
    // IC8TEM-Claude (4/12, layout 1.3.13): altezza vera del contenuto, calcolata dal suo layout e non dal
    // minimo del contenuto (che fixSoon aggiorna dopo, al giro successivo): prima la misura restava quella
    // della compattazione precedente e la scheda riceveva meno del necessario (barra senza motivo)
    int contentHeight () const
    {
      auto * w = widget ();
      if (!w) return 0;
      auto * l = w->layout ();
      if (!l) return w->sizeHint ().height ();
      int h = std::max (l->totalSizeHint ().height (), l->totalMinimumSize ().height ());
      if (l->hasHeightForWidth ())
        {
          int const vw = std::max (viewport ()->width (), l->totalMinimumSize ().width ());
          if (vw > 0) h = std::max (h, l->totalHeightForWidth (vw));
        }
      return h;
    }
    int contentMinWidth () const
    {
      auto * w = widget ();
      return w ? std::max (w->minimumWidth (), w->minimumSizeHint ().width ()) : 0;
    }
    // barra orizzontale presente (colonna piu' stretta del contenuto): toglie altezza alla vista
    int hBarHeight () const {return width () > 0 && width () < contentMinWidth () ? barWidth () : 0;}
    QSize sizeHint () const override
    {
      auto * w = widget ();
      if (!w || w->isHidden ()) return {0, 0};
      int const minW = contentMinWidth ();
      int const width = std::min (std::max (w->sizeHint ().width (), minW), w->maximumWidth ());
      return {width + barWidth (), contentHeight () + hBarHeight ()};
    }
    QSize minimumSizeHint () const override
    {
      auto * w = widget ();
      if (!w || w->isHidden ()) return {0, 0};
      return {contentMinWidth () + barWidth (), std::min (contentHeight (), minH_) + hBarHeight ()};
    }
  protected:
    bool eventFilter (QObject * o, QEvent * e) override
    {
      // il contenuto ha cambiato misure (compattazione, modo, pagina, schede chiuse): nuove misure
      // per il layout che contiene questo riquadro e nuove barre di scorrimento
      if (o == widget () && (e->type () == QEvent::LayoutRequest || e->type () == QEvent::ShowToParent
                             || e->type () == QEvent::HideToParent))
        fixSoon ();
      // IC8TEM-Claude (5/12, colonna destra, dopo la revisione): vista piu' larga o piu' stretta
      if (vpW_ >= 0 && o == viewport () && e->type () == QEvent::Resize && viewport ()->width () != vpW_)
        {
          vpW_ = viewport ()->width ();
          fixSoon ();
        }
      return QScrollArea::eventFilter (o, e);
    }
  private:
    void fixSoon ()
    {
      updateGeometry ();
      if (pending_) return;
      pending_ = true;
      QTimer::singleShot (0, this, [this] {
          pending_ = false;
          auto * w = widget ();
          if (!w) return;
          // altezza minima del contenuto = la sua altezza preferita (per la larghezza attuale)
          int const h = contentHeight ();
          if (w->minimumHeight () != h) w->setMinimumHeight (h);
          updateGeometry ();
          setWidgetResizable (true);   // ricalcola misura del contenuto e barre
        });
    }
    int minH_;
    bool pending_ {false};
    int vpW_ {-1};   // larghezza della vista seguita (trackViewportWidth), -1 = non seguita
  };

  // IC8TEM-Claude (5/12, colonna destra): maniglia fra la parte principale e la colonna delle schede.
  // Una barretta di 4 px al centro dello spazio di 16 px fra le colonne, stessi colori della maniglia fra
  // i pannelli delle decodifiche (si vede sui temi chiari e scuri), blu sotto il mouse; doppio clic =
  // larghezza automatica.
  class NbmBodyHandle final : public QSplitterHandle
  {
  public:
    NbmBodyHandle (Qt::Orientation o, QSplitter * parent, std::function<void ()> onDouble)
      : QSplitterHandle {o, parent}, onDouble_ {std::move (onDouble)}
    {
      setAttribute (Qt::WA_Hover);
    }
  protected:
    void paintEvent (QPaintEvent *) override
    {
      QPainter p {this};
      p.setRenderHint (QPainter::Antialiasing);
      p.setPen (Qt::NoPen);
      p.setBrush (hot_ || pressed_ ? QColor {0x1F, 0x6F, 0xD1} : QColor {0x9A, 0xA8, 0xC0});
      qreal const bw = 4;
      p.drawRoundedRect (QRectF {(width () - bw) / 2., 0., bw, qreal (height ())}, 2., 2.);
    }
    bool event (QEvent * e) override
    {
      if (e->type () == QEvent::HoverEnter || e->type () == QEvent::HoverLeave)
        {
          hot_ = e->type () == QEvent::HoverEnter;
          update ();
        }
      return QSplitterHandle::event (e);
    }
    void mousePressEvent (QMouseEvent * e) override {swallow_ = false; pressed_ = true; update (); QSplitterHandle::mousePressEvent (e);}
    // IC8TEM-Claude (5/12, colonna destra, dopo la revisione): il rilascio che chiude il doppio clic non
    // passa a QSplitterHandle. Con opaqueResize spento la base, al rilascio, rimette la maniglia dove sta
    // il mouse (con lo scarto del primo clic): la colonna tornava alla larghezza di prima e quella
    // larghezza veniva salvata di nuovo come scelta, cosi' il doppio clic non riportava mai l'automatica.
    void mouseReleaseEvent (QMouseEvent * e) override
    {
      pressed_ = false;
      update ();
      if (swallow_ && e->button () == Qt::LeftButton)
        {
          swallow_ = false;
          return;
        }
      QSplitterHandle::mouseReleaseEvent (e);
    }
    void mouseDoubleClickEvent (QMouseEvent * e) override
    {
      if (e->button () != Qt::LeftButton) return;
      swallow_ = true;
      if (onDouble_) onDouble_ ();
    }
  private:
    std::function<void ()> onDouble_;
    bool hot_ {false};
    bool pressed_ {false};
    bool swallow_ {false};   // ignora il prossimo rilascio (fine del doppio clic)
  };

  // IC8TEM-Claude (5/12, colonna destra, richiesta IC8TEM): divisore del corpo della finestra, a sinistra
  // la parte principale (pannelli delle decodifiche e scheda dei comandi), a destra la colonna Stato / Code
  // e liste / Decodifica. Trascinando la maniglia la colonna si stringe o si allarga; la larghezza scelta
  // resta (NBM/Layout/AsideWidth, 0 = automatica). Automatica = come prima: un quarto del corpo, fra 310 e
  // 400 px di contenuto. Limiti: mai sotto il minimo del contenuto (schede
  // leggibili, tendine intere), mai oltre il massimo della colonna (640 px) ne' oltre quanto lascia alla
  // parte principale la sua disposizione piu' stretta. La disposizione (nbmFitMainArrangement) guarda la
  // larghezza che resta alla parte principale e non sposta mai questa maniglia: niente tira e molla.
  // Il trascinamento mostra solo la linea (opaqueResize false): la finestra si ridispone una volta sola,
  // al rilascio, anche sui PC vecchi.
  class NbmBodySplitter final : public QSplitter
  {
  public:
    explicit NbmBodySplitter (QWidget * parent) : QSplitter {Qt::Horizontal, parent}
    {
      setObjectName ("nbmBodySplit");
      setChildrenCollapsible (false);
      setOpaqueResize (false);
      setHandleWidth (16);
      connect (this, &QSplitter::splitterMoved, this, [this] (int, int) {
          if (count () < 2) return;
          // un clic senza trascinare (anche il primo del doppio clic) rilascia la maniglia dov'era: non e'
          // una scelta, la larghezza automatica resta automatica
          int const w = sizes ().value (1);
          if (w <= 0 || w == last_) return;
          user_ = w;
          apply ();
          if (onUser) onUser (user_, last_);
        });
    }
    std::function<void (int user, int applied)> onUser;   // l'operatore ha scelto (0 = automatica)
    QString handleTip;
    int userWidth () const {return user_;}
    int appliedWidth () const {return last_;}
    void setUserWidth (int w) {user_ = std::max (0, w); apply ();}
    // limiti della colonna destra (per il registro): minimo del contenuto e massimo
    int asideMin () const {auto * a = widget (1); return a ? std::max (a->minimumWidth (), a->minimumSizeHint ().width ()) : 0;}
    int asideMax () const {auto * a = widget (1); return a ? std::max (asideMin (), a->maximumWidth ()) : 0;}
    void apply ()
    {
      if (count () < 2) return;
      auto * left = widget (0);
      auto * aside = widget (1);
      if (!left || !aside || aside->isHidden ()) return;
      int const total = contentsRect ().width () - handleWidth ();
      if (total <= 0) return;
      int const lo = asideMin ();
      int const hi = asideMax ();
      int const leftMin = std::max (left->minimumWidth (), left->minimumSizeHint ().width ());
      int const autoW = std::max (lo, std::min (std::min (std::max (total / 4, autoMin_), autoMax_), hi));
      // IC8TEM-Claude (5/12, colonna destra, dopo la revisione): la larghezza scelta non toglie alla parte
      // principale lo spazio che le serve per stare anche in ALTEZZA (leftNeed_, da nbmFitMainArrangement):
      // prima, allargando la colonna al massimo a 1366x728 o 1511x965, la parte principale scendeva alla
      // disposizione piu' stretta (704 px), che non entra in altezza: parte alta della scheda da far
      // scorrere e pannelli delle decodifiche a ~100 px. Mai meno della larghezza automatica: quella resta
      // com'era.
      int cap = hi;
      if (leftNeed_ > 0) cap = std::min (cap, std::max (autoW, total - leftNeed_));
      cap = std::max (lo, std::min (cap, total - leftMin));   // la parte principale tiene il suo minimo
      int want = user_ > 0 ? user_ : autoW;
      want = std::max (lo, std::min (want, cap));
      auto const s = sizes ();
      if (s.value (1) != want || s.value (0) != total - want) setSizes ({total - want, want});
      last_ = want;
      cap_ = cap;
    }
    void setAutoRange (int lo, int hi) {autoMin_ = lo; autoMax_ = hi;}
    // larghezza che serve alla parte principale perche' la disposizione entri anche in altezza (0 = nessun limite)
    void setLeftNeed (int w) {leftNeed_ = std::max (0, w);}
    int leftNeed () const {return leftNeed_;}
    // massimo vero dell'ultima misura (per il registro)
    int capNow () const {return cap_ > 0 ? cap_ : asideMax ();}
  protected:
    void resizeEvent (QResizeEvent * e) override
    {
      QSplitter::resizeEvent (e);
      apply ();
    }
    QSplitterHandle * createHandle () override
    {
      auto * h = new NbmBodyHandle {orientation (), this, [this] {
          user_ = 0;
          apply ();
          if (onUser) onUser (0, last_);
        }};
      h->setToolTip (handleTip);
      return h;
    }
  private:
    int user_ {0};
    int last_ {0};
    int autoMin_ {310};
    int autoMax_ {400};
    int leftNeed_ {0};
    int cap_ {0};
  };

  // IC8TEM-Claude (9/12, voce 100, IC8TEM: «queste informazioni mi metti opzionale da menu a tendina che io possa
  // vederle in una finestra separata»): finestra propria della colonna Stato / Code e liste / Decodifica. Figlia della
  // finestra principale (stesso tema, si riduce a icona con lei). Chiusa con la X = voce del menu spenta; la
  // posizione si ricorda (NBM/Layout/AsideWindowGeometry), salvata mezzo secondo dopo l'ultimo spostamento.
  class NbmAsideWindow final : public QWidget
  {
  public:
    explicit NbmAsideWindow (QWidget * parent) : QWidget {parent, Qt::Window}
    {
      setObjectName ("nbmAsideWindow");
      setAttribute (Qt::WA_StyledBackground, true);
      setProperty ("nbmWindow", true);   // sfondo del tema (NbmTheme: QWidget[nbmWindow="true"])
      saveTimer_.setSingleShot (true);
      saveTimer_.setInterval (500);
      QObject::connect (&saveTimer_, &QTimer::timeout, this, [this] {if (onGeometry) onGeometry ();});
    }
    std::function<void ()> onClose;      // l'operatore l'ha chiusa con la X
    std::function<void ()> onGeometry;   // spostata o ridimensionata
  protected:
    void closeEvent (QCloseEvent * e) override
    {
      // solo la X dell'operatore (evento del sistema): alla chiusura del programma la scelta resta accesa
      if (e->spontaneous () && onClose) onClose ();
      QWidget::closeEvent (e);
    }
    void moveEvent (QMoveEvent * e) override {QWidget::moveEvent (e); if (isVisible ()) saveTimer_.start ();}
    void resizeEvent (QResizeEvent * e) override {QWidget::resizeEvent (e); if (isVisible ()) saveTimer_.start ();}
  private:
    QTimer saveTimer_;
  };

  // IC8TEM-Claude (4/12, layout 1.3.13): riquadro che scorre SOLO in orizzontale, per la riga dei pulsanti
  // grandi e dei volumi. In 1.3.13, se la colonna era piu' stretta della riga (finestra di ~1024 px),
  // Qt schiacciava Abilita TX / Ferma TX / Monitor / Decodifica / Tune uno sull'altro. Qui l'altezza
  // resta sempre quella intera (i pulsanti restano visibili, Ferma TX compreso) e, se manca larghezza,
  // la riga scorre di lato invece di sovrapporsi.
  class NbmHScroll final : public QScrollArea
  {
  public:
    NbmHScroll (char const * name, QWidget * parent) : QScrollArea {parent}
    {
      setObjectName (name);
      setFrameShape (QFrame::NoFrame);
      setWidgetResizable (true);
      setHorizontalScrollBarPolicy (Qt::ScrollBarAsNeeded);
      // in verticale solo come ultimo ripiego: se la finestra e' piu' bassa della somma dei minimi (schermo
      // piccolo), una barra invece di nascondere Vol TX sotto la barra orizzontale
      setVerticalScrollBarPolicy (Qt::ScrollBarAsNeeded);
      setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Fixed);
      setAutoFillBackground (false);
      viewport ()->setAutoFillBackground (false);
      setStyleSheet (QStringLiteral ("QScrollArea#%1 {background: transparent; border: none;}"
                                     " QScrollArea#%1 > QWidget#qt_scrollarea_viewport {background: transparent;}").arg (name));
    }
    void setContent (QWidget * w)
    {
      setWidget (w);
      w->setAutoFillBackground (false);
      w->installEventFilter (this);
      updateGeometry ();
    }
    // colonna piu' stretta di tutto (nbmFitMainArrangement): posto per la barra sempre riservato, cosi'
    // la barra non copre la seconda riga dei volumi mentre il layout si assesta
    void setReserveBar (bool on) {if (on != reserve_) {reserve_ = on; updateGeometry ();}}
    int hBarHeight () const
    {
      auto * w = widget ();
      return w && (reserve_ || (width () > 0 && width () < w->minimumSizeHint ().width ()))
          ? style ()->pixelMetric (QStyle::PM_ScrollBarExtent, nullptr, this) : 0;
    }
    QSize sizeHint () const override
    {
      auto * w = widget ();
      if (!w || w->isHidden ()) return {0, 0};
      QSize const s = w->sizeHint ().expandedTo (w->minimumSizeHint ());
      return {s.width (), s.height () + hBarHeight ()};
    }
    QSize minimumSizeHint () const override
    {
      auto * w = widget ();
      if (!w || w->isHidden ()) return {0, 0};
      QSize const m = w->minimumSizeHint ();
      return {m.width (), m.height () + hBarHeight ()};
    }
  protected:
    bool eventFilter (QObject * o, QEvent * e) override
    {
      if (o == widget () && (e->type () == QEvent::LayoutRequest || e->type () == QEvent::ShowToParent
                             || e->type () == QEvent::HideToParent))
        updateGeometry ();
      return QScrollArea::eventFilter (o, e);
    }
    void resizeEvent (QResizeEvent * e) override
    {
      bool const bar = hBarHeight () > 0;
      QScrollArea::resizeEvent (e);
      if (bar != bar_) {bar_ = bar; updateGeometry ();}   // la barra compare o sparisce: altezza nuova
    }
  private:
    bool bar_ {false};
    bool reserve_ {false};
  };

  // larghezza minima vera di un riquadro dopo uno spostamento di widget: i layout annidati tengono in
  // memoria le misure vecchie finche' non si ricalcolano, quindi si invalidano dal basso verso l'alto
  int nbmMeasureMinWidth (QWidget * root)
  {
    auto invalidateAll = [] (QLayout * l) {
        if (!l) return;
        for (auto * s : l->findChildren<QLayout *> ()) s->invalidate ();
        l->invalidate ();
      };
    auto const ws = root->findChildren<QWidget *> ();
    for (int i = ws.size () - 1; i >= 0; --i)
      {
        auto * w = ws[i];
        if (w->isWindow ()) continue;
        invalidateAll (w->layout ());
        w->updateGeometry ();
      }
    invalidateAll (root->layout ());
    return root->minimumSizeHint ().width ();
  }

  // larghezza minima del pannello Attivita' di banda quando sta da solo a tutta altezza: una riga
  // tipica di decodifica intera piu' barra di scorrimento e margini
  // IC8TEM-Claude (4/12, layout banda a tutta altezza): misura col carattere delle decodifiche
  // (contentFont: setContentFont non cambia il font del widget) e non scende mai sotto il minimo
  // vero del pannello (testata con titolo, statistiche e Cancella)
  // IC8TEM-Claude (5/12, scelta disposizione): relaxed = pannello piu' stretto di una riga intera, fino
  // all'inizio del messaggio (ora, dB, DT, frequenza, «CQ»: circa il 65% della riga); il resto si legge
  // con la barra orizzontale (le decodifiche non vanno a capo). Serve quando l'operatore sceglie dal menu
  // la banda a tutta altezza e la riga intera col suo carattere grande non entra. Mai sotto il minimo
  // vero del pannello (testata).
  int nbmBandPaneMinWidth (DisplayText * browser, QWidget * pane, bool relaxed = false)
  {
    QFontMetrics const fm {browser->contentFont ()};
    int const sb = browser->verticalScrollBar () ? browser->verticalScrollBar ()->sizeHint ().width ()
                                                 : browser->style ()->pixelMetric (QStyle::PM_ScrollBarExtent);
    int const line = fm.horizontalAdvance (relaxed ? QStringLiteral ("000000 -20  0.2 1500 ~  CQ")
                                                   : QStringLiteral ("000000 -20  0.2 1500 ~  CQ IK0ABC JN61  "))
        + sb + 2 * browser->frameWidth () + 2 * int (browser->document ()->documentMargin ()) + 8;
    return std::max (line, pane ? pane->minimumSizeHint ().width () : 0);
  }

  // altezza massima della pagina dei messaggi: tre righe (griglia 2x3) o sei (colonna)
  // voce 98: il calcolo e' in NbmTxRowsFit.hpp (stessi numeri), per la prova QtTest
  void nbmCapTxTabs (QTabWidget * tabs, QWidget * tx1, QWidget * txb1, bool column)
  {
    nbm::txrows::capTabs (tabs, tx1, txb1, column);
    // IC8TEM-Claude (12/12, IZ7NLJ, revisione): nella MSHV larga sotto Tx1-Tx6 c'e' anche la riga «Tx CQ, SWL, RX: periodi»
    // (QSO_controls_widget, nbmSplitCmdRow1): il massimo cresce di quella riga, se no Tx1-Tx6 si schiacciavano (foto a 1256
    // px: una riga ogni 25 px invece di 30)
    if (tabs && tabs->maximumHeight () < QWIDGETSIZE_MAX)
      if (auto * page = tabs->currentWidget ())
        if (auto * q = page->findChild<QWidget *> (QStringLiteral ("QSO_controls_widget"), Qt::FindDirectChildrenOnly))
          if (!q->isHidden ())
            tabs->setMaximumHeight (tabs->maximumHeight () + q->sizeHint ().height () + 6);
  }

  // IC8TEM-Claude (9/12, voce 98, IZ7NLJ a 1440x900 con carattere grande): larghezza di Attivita' di banda nella
  // vista JTDX. 49 caratteri (il massimo del pannello) se accanto la colonna destra sta ancora intera; se no meno,
  // fino al minimo del pannello (il resto della riga con la barra orizzontale). Prima il pannello restava di 49
  // caratteri anche quando non c'era posto: il divisore metteva la colonna destra sotto il pannello e le scritte
  // a sinistra («nominativi:», «locatori:», «paesi:») perdevano le prime lettere.
  // IC8TEM-Claude (9/12, voce 98, mezzo schermo 1366x768): le tre righe dei filtri della vista JTDX (nominativi,
  // locatori, paesi) su una riga sola quando la finestra e bassa: ~60 px per Tx1-Tx6 e Frequenza RX. Ritorna vero
  // se ha cambiato qualcosa
  bool nbmJtdxFiltersOneRow (QWidget * filt, bool one)
  {
    auto * fg = filt ? qobject_cast<QGridLayout *> (filt->layout ()) : nullptr;
    if (!fg || filt->property ("nbmOneRow").toBool () == one) return false;
    filt->setProperty ("nbmOneRow", one);
    QList<QWidget *> ws;
    for (auto * w : filt->findChildren<QWidget *> (QString {}, Qt::FindDirectChildrenOnly))
      if (w->property ("nbmFiltRC").isValid ()) ws << w;
    for (auto * w : ws) fg->removeWidget (w);
    for (int c = 0; c < 12; ++c) fg->setColumnStretch (c, 0);
    for (auto * w : ws)
      {
        int const rc = w->property ("nbmFiltRC").toInt (), r = rc / 10, c = rc % 10;
        if (one) fg->addWidget (w, 0, r * 4 + c); else fg->addWidget (w, r, c);
      }
    if (one) for (int r = 0; r < 3; ++r) fg->setColumnStretch (r * 4 + 1, 1);
    else fg->setColumnStretch (1, 1);
    fg->setHorizontalSpacing (one ? 2 : 3);
    return true;
  }

  int nbmJtdxBandWidth (QSplitter * s)
  {
    auto * band = s->widget (0);
    if (!band) return 0;
    int const full = band->maximumWidth (), low = band->minimumWidth ();
    int rightMin = 0;
    if (auto * right = s->widget (1)) rightMin = std::max (right->minimumWidth (), right->minimumSizeHint ().width ());
    int const room = s->width () - s->handleWidth () - rightMin;
    return std::max (low, std::min (full, room));
  }

  QLabel * label (QString const& text, char const * objectName, QWidget * parent)
  {
    auto * l = new QLabel {text, parent};
    if (objectName) l->setObjectName (objectName);
    return l;
  }

  // IC8TEM-Claude (9/12, voce 60): contenitore che non passa l'«altezza per larghezza» dei testi a capo che
  // contiene. Senza, la colonna destra della vista compatta dava a Multi Answer tutta la sua altezza e
  // schiacciava DX Call, Tx1-Tx6 e i pulsanti sotto il loro minimo (pulsanti sopra Tx3-Tx6).
  class NbmNoHfwBox final : public QWidget
  {
  public:
    using QWidget::QWidget;
    bool hasHeightForWidth () const override {return false;}
    int heightForWidth (int) const override {return -1;}
  };

  // IC8TEM-Claude (9/12, voce 89): il riquadro rosso degli errori (voce 60) sta in widgets/NbmBannerFit.hpp
  using NbmBannerLabel = nbm::BannerLabel;

  // IC8TEM-Claude (9/12, O4): il valore in dB scritto sotto l'etichetta del cursore, al posto della casella
  // numerica (colonna dei volumi piu' stretta). Si cambia col cursore, con la rotella sopra il valore o col
  // doppio clic, che apre un piccolo campo dove scrivere il numero (Invio conferma, Esc chiude).
  class NbmSliderValue final : public QLabel
  {
  public:
    NbmSliderValue (QSlider * s, double scale, int decimals, QString const& suffix, QWidget * parent)
      : QLabel {parent}, s_ {s}, scale_ {scale}, dec_ {decimals}, suffix_ {suffix}
    {
      setObjectName ("nbmMuted");
      setCursor (Qt::PointingHandCursor);
      QObject::connect (s, &QSlider::valueChanged, this, [this] (int) {refresh ();});
      refresh ();
    }
    void refresh ()
    {
      if (s_) setText (QLocale {}.toString (s_->value () / scale_, 'f', dec_) + suffix_);
    }
  protected:
    void wheelEvent (QWheelEvent * e) override
    {
      int const d = e->angleDelta ().y ();
      if (!s_ || !d) {e->ignore (); return;}
      s_->setValue (s_->value () + (d > 0 ? 1 : -1) * std::max (1, s_->singleStep ()));
      e->accept ();
    }
    void mouseDoubleClickEvent (QMouseEvent * e) override
    {
      e->accept ();
      if (!s_) return;
      auto * ed = new QLineEdit;
      ed->setWindowFlags (Qt::Popup);
      ed->setAttribute (Qt::WA_DeleteOnClose);
      ed->setValidator (new QDoubleValidator {s_->minimum () / scale_, s_->maximum () / scale_, dec_, ed});
      ed->setText (QLocale {}.toString (s_->value () / scale_, 'f', dec_));
      ed->selectAll ();
      ed->setFixedWidth (fontMetrics ().horizontalAdvance (QStringLiteral ("-000.0")) + 16);
      ed->move (mapToGlobal (QPoint {0, height ()}));
      QPointer<QSlider> s = s_;
      double const scale = scale_;
      QObject::connect (ed, &QLineEdit::returnPressed, ed, [ed, s, scale] {
          bool ok = false;
          double v = QLocale {}.toDouble (ed->text (), &ok);
          if (!ok) v = ed->text ().toDouble (&ok);
          if (ok && s) s->setValue (qRound (v * scale));
          ed->close ();
        });
      auto * esc = new QShortcut {QKeySequence {Qt::Key_Escape}, ed};
      QObject::connect (esc, &QShortcut::activated, ed, &QWidget::close);
      ed->show ();
      ed->setFocus ();
    }
  private:
    QPointer<QSlider> s_;
    double scale_;
    int dec_;
    QString suffix_;
  };

  // Layout (bozzetto approvato 3/12): card comprimibili. Il titolo diventa cliccabile con una
  // freccia; il clic apre/chiude il widget di contenuto. Lo stato si ricorda in NBM/Collapsed/<key>.
  class NbmCardToggle final : public QObject
  {
  public:
    NbmCardToggle (QLabel * title, QWidget * content, QSettings * s, QString const& key)
      : QObject {title}, title_ {title}, content_ {content}, s_ {s}, key_ {"NBM/Collapsed/" + key}
    {
      base_ = title_->text ();
      title_->setCursor (Qt::PointingHandCursor);
      bool const collapsed = s_ && s_->value (key_, false).toBool ();
      content_->setVisible (!collapsed);
      paint ();
      title_->installEventFilter (this);
    }
  protected:
    bool eventFilter (QObject *, QEvent * e) override
    {
      if (e->type () == QEvent::MouseButtonRelease)
        {
          content_->setVisible (!content_->isVisible ());
          if (s_) s_->setValue (key_, !content_->isVisible ());
          paint ();
          return true;
        }
      return false;
    }
  private:
    void paint () {title_->setText ((content_->isVisible () ? QStringLiteral ("▾  ") : QStringLiteral ("▸  ")) + base_);}
    QLabel * title_; QWidget * content_; QSettings * s_; QString key_, base_;
  };

  // Striscia pillole bande/modi (bozzetto B, 3/12): pallino di stato in alto a destra della pillola.
  // 0 = spento (nascosto), 1 = agganciato (verde), 2 = in cambio (ambra). Si riposiziona da solo
  // quando la pillola cambia dimensione.
  class NbmPillDot final : public QObject
  {
  public:
    explicit NbmPillDot (QWidget * pill) : QObject {pill}, pill_ {pill}
    {
      dot_ = new QLabel {pill_};
      dot_->setFixedSize (8, 8);
      dot_->setAttribute (Qt::WA_TransparentForMouseEvents);
      dot_->hide ();
      pill_->installEventFilter (this);
      place ();
    }
    void setState (int s)
    {
      if (s <= 0) {dot_->hide (); return;}
      dot_->setStyleSheet (QStringLiteral ("background:%1;border-radius:4px;")
                             .arg (s == 2 ? QStringLiteral ("#e67e22") : QStringLiteral ("#27ae60")));
      dot_->show ();
      place ();
    }
  protected:
    bool eventFilter (QObject *, QEvent * e) override
    {
      if (e->type () == QEvent::Resize || e->type () == QEvent::Show) place ();
      return false;
    }
  private:
    void place () {dot_->move (pill_->width () - dot_->width () - 4, 4); dot_->raise ();}
    QWidget * pill_; QLabel * dot_;
  };

  // rende comprimibile una card: raggruppa il contenuto gia' presente nel layout (dopo il titolo)
  // in un unico widget e installa il toggle sul titolo. Il titolo deve essere la prima voce.
  // ATTENZIONE (IC8TEM-Claude 3/12): il contenuto dopo il titolo devono essere WIDGET, non
  // sotto-layout "nudi" aggiunti con addLayout(): Qt non ri-genitora un layout gia' agganciato,
  // quindi un sotto-layout non verrebbe spostato nel pannello e la card si aprirebbe vuota.
  // Se hai una griglia/riga, avvolgila prima in un QWidget contenitore (vedi card Stato).
  void makeCardCollapsible (QVBoxLayout * cardLayout, QLabel * title, QSettings * s, QString const& key)
  {
    if (!cardLayout || !title) return;
    // la voce di primo livello che contiene il titolo (direttamente o in una riga d'intestazione)
    int headerIndex = -1;
    for (int i = 0; i < cardLayout->count (); ++i)
      {
        auto * it = cardLayout->itemAt (i);
        if (it->widget () == title || (it->layout () && it->layout ()->indexOf (title) >= 0)) {headerIndex = i; break;}
      }
    if (headerIndex < 0) return;
    auto * content = new QWidget {title->parentWidget ()};
    auto * cl = new QVBoxLayout {content};
    cl->setContentsMargins (0, 0, 0, 0);
    cl->setSpacing (cardLayout->spacing ());
    // sposta tutte le voci dopo l'intestazione dentro il widget di contenuto
    while (cardLayout->count () > headerIndex + 1)
      {
        auto * item = cardLayout->takeAt (headerIndex + 1);
        // IC8TEM-Claude (5/12, colonna destra, dopo la revisione): la vecchia voce si cancella PRIMA di
        // aggiungere il widget al nuovo layout. Qt avvisa delle nuove misure solo la prima voce creata per un
        // widget: con la vecchia ancora viva la nuova non riceveva mai gli avvisi e teneva per sempre
        // l'altezza calcolata la prima volta per quella larghezza. Misurato su Stato › Attivita' a 306 px:
        // corpo dello Stato 116 px, il contenitore ne chiedeva 101 e la seconda riga («WD:6m») restava
        // nascosta sotto «Rete».
        if (auto * w = item->widget ())
          {
            auto const al = item->alignment ();   // allineamento conservato
            delete item;
            cl->addWidget (w, 0, al);
            continue;
          }
        else if (auto * lay = item->layout ())
          {
            // IC8TEM-Claude (4/12, card Decodifica: «Filtri…» sopra la casella NB2): un sotto-layout
            // (riga Profondita', riga Filtri) non si puo' agganciare a un altro layout perche' ha gia' un
            // genitore, e qui veniva pure distrutto (item == layout): i suoi controlli restavano sciolti
            // nell'angolo della card. Ora va in un widget contenitore, che si sposta senza problemi.
            auto * holder = new QWidget {content};
            lay->setParent (nullptr);
            holder->setLayout (lay);
            lay->setContentsMargins (0, 0, 0, 0);
            cl->addWidget (holder);
            continue;   // il layout ora e' di holder: non va cancellato
          }
        else cl->addItem (item);   // spaziature: la voce passa al nuovo layout
      }
    cardLayout->addWidget (content);
    new NbmCardToggle {title, content, s, key};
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

bool nbmIsSelectedPill (QWidget const * w);   // mainwindow.cpp

// IC8TEM-Claude (11/12, IZ7NLJ, seconda parte): riga 3 dei comandi (BP, Menu', Watchdog TX...) in coda alla riga 2 (on)
// o di nuovo al suo posto sotto lo stato della Caccia (after). Si sposta il layout intero: widget, segnali e visibilita'
// restano quelli di prima. Lo stacco e' uno spaziatore (nbmMshvTighten non tocca gli spaziatori, solo le spaziature)
namespace
{
  void nbmJoinCmdRows (QBoxLayout * home, QBoxLayout * row2, QBoxLayout * row3, QWidget * after, QSpacerItem *& gap, bool on)
  {
    if (!home || !row2 || !row3) return;
    bool const joined = row2->indexOf (row3) >= 0;
    if (on == joined) return;
    // «Ignora» ha da WSJT-X la politica orizzontale Ignored (updateMainWindowControlSizes): ultimo della riga va bene,
    // ma con la riga 3 dopo di lui la riga gli dava 0 px e «BP» gli finiva sopra (misura LAYOUTDBG a 1256 px: x=730,
    // poi lo stacco a x=732). Da unite, Preferred; da separate si rimette com'era
    for (int i = 0; i < row2->count (); ++i)
      if (auto * w = row2->itemAt (i)->widget ())
        {
          QSizePolicy sp = w->sizePolicy ();
          if (on && sp.horizontalPolicy () == QSizePolicy::Ignored)
            {
              w->setProperty ("nbmJoinIgnored", true);
              sp.setHorizontalPolicy (QSizePolicy::Preferred);
              w->setSizePolicy (sp);
            }
          else if (!on && w->property ("nbmJoinIgnored").toBool ())
            {
              w->setProperty ("nbmJoinIgnored", QVariant {});
              sp.setHorizontalPolicy (QSizePolicy::Ignored);
              w->setSizePolicy (sp);
            }
        }
    if (on)
      {
        home->removeItem (row3);
        row3->setParent (nullptr);
        int at = row2->count ();
        while (at > 0 && row2->itemAt (at - 1)->spacerItem ()) --at;   // prima del riempitivo finale
        gap = new QSpacerItem {16, 0, QSizePolicy::Fixed, QSizePolicy::Minimum};
        row2->insertItem (at, gap);
        row2->insertLayout (at + 1, row3, 1);
      }
    else
      {
        row2->removeItem (row3);
        row3->setParent (nullptr);
        if (gap)
          {
            row2->removeItem (gap);
            delete gap;
            gap = nullptr;
          }
        int const i = after ? home->indexOf (after) : -1;
        home->insertLayout (i >= 0 ? i + 1 : home->count (), row3);
      }
    row2->invalidate ();
    home->invalidate ();
  }

  // toglie w dal layout del genitore (removeWidget non scende nei layout annidati)
  void nbmTakeOutOfLayout (QWidget * w)
  {
    std::function<void (QLayout *)> take = [&take, w] (QLayout * l) {
        if (!l) return;
        l->removeWidget (w);
        for (int i = 0; i < l->count (); ++i) take (l->itemAt (i)->layout ());
      };
    if (w && w->parentWidget ()) take (w->parentWidget ()->layout ());
  }

  // sposta w nel layout l alla posizione at tenendo il suo stato nascosto/visibile
  void nbmMoveInto (QWidget * w, QBoxLayout * l, int at, Qt::Alignment a = {})
  {
    if (!w || !l) return;
    bool const hidden = w->isHidden ();
    nbmTakeOutOfLayout (w);
    l->insertWidget (at, w, 0, a);
    w->setVisible (!hidden);
  }

  // IC8TEM-Claude (12/12, IZ7NLJ; IC8TEM ha ridisegnato la schermata: «ti correggo la versione della finestra, produci»):
  // nella MSHV con il display MS dentro la finestra, barra di livello MS, Menu' e Watchdog TX vanno nella riga del
  // display «MSK144 / Decodifica tutto / Tempo reale / TX:», dopo il testo TX (li' a destra c'era mezza riga vuota).
  // Fuori (on = false) tornano a casa: la barra in cima ai volumi, Menu' e Watchdog nella riga 3 dopo BP. Va chiamata
  // con on = false anche prima che il display esca dalla finestra, se no se li porterebbe dietro.
  void nbmMsStatusExtras (QWidget * status, QBoxLayout * volRow, QBoxLayout * row3, QWidget * bypass, QWidget * bar,
                          QWidget * menus, QWidget * wdl, QWidget * wd, QSpacerItem *& g1, QSpacerItem *& g2, bool on)
  {
    auto * sl = status ? qobject_cast<QBoxLayout *> (status->layout ()) : nullptr;
    if (!volRow || !row3 || !menus) return;
    bool const there = sl && sl->indexOf (menus) >= 0;
    if (on == there || (on && !sl)) return;
    auto dropGap = [sl] (QSpacerItem *& g) {
        if (!g) return;
        if (sl) sl->removeItem (g);
        delete g;
        g = nullptr;
      };
    if (on)
      {
        int at = sl->indexOf (status->findChild<QWidget *> (QStringLiteral ("nbmPingTxBox")));
        at = at < 0 ? std::max (0, sl->count () - 2) : at + 1;   // dopo il testo TX (prima del riempitivo e del livello)
        if (bar)
          {
            int const bi = volRow->indexOf (bar);
            if (bi >= 0)
              // lo spazio di 14 px che la seguiva diventa nullo (in cima alla colonna dei volumi sarebbe un vuoto)
              if (auto * sp = bi + 1 < volRow->count () ? volRow->itemAt (bi + 1)->spacerItem () : nullptr) sp->changeSize (0, 0, QSizePolicy::Fixed, QSizePolicy::Minimum);
            g1 = new QSpacerItem {14, 0, QSizePolicy::Fixed, QSizePolicy::Minimum};
            sl->insertItem (at++, g1);
            nbmMoveInto (bar, sl, at++, Qt::AlignVCenter);
          }
        g2 = new QSpacerItem {12, 0, QSizePolicy::Fixed, QSizePolicy::Minimum};
        sl->insertItem (at++, g2);
        for (QWidget * w : {menus, wdl, wd}) if (w) nbmMoveInto (w, sl, at++, Qt::AlignVCenter);
      }
    else
      {
        dropGap (g1);
        dropGap (g2);
        if (bar && volRow->indexOf (bar) < 0)
          {
            nbmMoveInto (bar, volRow, 0);
            if (auto * sp = volRow->count () > 1 ? volRow->itemAt (1)->spacerItem () : nullptr)
              sp->changeSize (14, 0, QSizePolicy::Fixed, QSizePolicy::Minimum);   // come addSpacing (14)
          }
        // riga 3: CQ/73, BP, Menu', (12 px) Watchdog TX [min], ...
        int at = row3->indexOf (bypass);
        at = at < 0 ? 0 : at + 1;
        nbmMoveInto (menus, row3, at);
        if (wdl && wd && sl && sl->indexOf (wdl) >= 0)
          {
            nbmMoveInto (wdl, row3, at + 2);   // dopo lo spazio di 12 px
            nbmMoveInto (wd, row3, at + 3);
          }
      }
    volRow->invalidate ();
    row3->invalidate ();
    if (sl) sl->invalidate ();
  }

  // IC8TEM-Claude (12/12, IZ7NLJ, versione disegnata da IC8TEM): nella MSHV la riga 1 dei comandi si divide: «Tx CQ, Tx
  // pari/1o, Blocca, SWL, RX: periodi» (il widget QSO_controls_widget) sotto Tx1-Tx6, dove a destra di Az/Ricerca/
  // Aggiungi c'era il vuoto, e «F Tol, Rx, Rapporto, T/R» (modeParameterForm) nella riga dei pulsanti grandi dopo Stop.
  // La scheda perde un'altra riga. Fuori tornano dov'erano. Si spostano i widget interi (segnali e nomi restano).
  // IC8TEM-Claude (12/12, IC8TEM: «fai entrare anche a 1024x740»): in fila dopo Stop le caselle di modeParameterForm
  // tenevano le larghezze dell'allineamento in colonna (updateMainWindowControlSizes: T/R 97 px invece di 56, Rx 104
  // invece di 70, «F Tol» 116 invece di 30): la riga dei pulsanti grandi chiedeva 1098 px (MS Shell Dlg 2 10) e a 1024
  // ce n'erano 975, cosi' restava la scheda vecchia che scorre. In fila ognuno ha la larghezza del suo testo (la misura
  // preferita della casella, Rapporto con la sua «M» in piu' come nell'allineamento); fuori torna quella di prima, a meno che
  // l'allineamento non l'abbia gia' rifatta nel frattempo (cambio di carattere o di modo: si tiene la nuova). Idempotente:
  // si richiama a ogni compattazione, perche' l'allineamento puo' tornare mentre la riga e' divisa.
  void nbmTightForm (QWidget * form, bool on)
  {
    if (!form) return;
    char const * const key = "nbmTightHome";     // larghezze di prima (x minimo, y massimo)
    char const * const appliedKey = "nbmTightW";  // larghezza messa qui: si confronta con questa, non con quella ricalcolata
    char const * const alignKey = "nbmTightAlign";
    // revisione: solo le coppie etichetta/casella della griglia (figlie dirette); non le caselle di opt_controls_stack
    // (numero di serie, F bassa/alta) ne' syncSpinBox, che l'allineamento non gestisce e che prima non avevano misura fissa
    for (auto * w : form->findChildren<QWidget *> (QString {}, Qt::FindDirectChildrenOnly))
      {
        if (w->objectName () == QLatin1String ("syncSpinBox")) continue;
        int tight;
        auto * l = qobject_cast<QLabel *> (w);
        if (l)
          {
            // allineata a destra: lo spazio in piu' (6 px) fa da stacco dalla casella del gruppo prima
            QFontMetrics const fm {l->font ()};
            tight = std::max (fm.horizontalAdvance (l->text ()), fm.boundingRect (l->text ()).width ()) + 2 * l->margin () + 6;
          }
        else if (qobject_cast<QAbstractSpinBox *> (w))
          {
            // la misura preferita: con la minima (Rx 70 px) «1500 Hz» e «30 s» perdevano l'unita' (prima foto a 1024)
            tight = std::max (w->minimumSizeHint ().width (), w->sizeHint ().width ());
            if (w->objectName () == QLatin1String ("rptSpinBox")) tight += w->fontMetrics ().horizontalAdvance (QStringLiteral ("M"));
          }
        else continue;
        QVariant const home = w->property (key);
        QVariant const applied = w->property (appliedKey);
        int const a = applied.isValid () ? applied.toInt () : -1;
        bool const minMine = a >= 0 && w->minimumWidth () == a;
        bool const maxMine = a >= 0 && w->maximumWidth () == a;
        if (on)
          {
            if (l && !l->property (alignKey).isValid ())
              {
                l->setProperty (alignKey, static_cast<int> (l->alignment ()));
                l->setAlignment (Qt::AlignRight | Qt::AlignVCenter);
              }
            if (minMine && maxMine && a == tight) continue;
            // la casa si riscrive solo con quello che ha messo qualcun altro (l'allineamento rifatto mentre la riga e' divisa:
            // alignFormColumn cambia solo il minimo delle etichette, il massimo resta quello di prima); se invece cambia
            // soltanto la misura calcolata (cambio di modo: T/R da 30 a 1800 s; o di carattere) la casa resta quella vera
            if (!(minMine && maxMine))
              {
                QPoint const was = home.isValid () ? home.toPoint () : QPoint {0, QWIDGETSIZE_MAX};
                w->setProperty (key, QPoint {minMine ? was.x () : w->minimumWidth (), maxMine ? was.y () : w->maximumWidth ()});
              }
            w->setFixedWidth (tight);
            w->setProperty (appliedKey, tight);
          }
        else
          {
            if (l && l->property (alignKey).isValid ())
              {
                l->setAlignment (static_cast<Qt::Alignment> (l->property (alignKey).toInt ()));
                l->setProperty (alignKey, QVariant {});
              }
            if (home.isValid ())
              {
                QPoint const p = home.toPoint ();
                if (maxMine) w->setMaximumWidth (std::max (p.y (), minMine ? p.x () : w->minimumWidth ()));
                if (minMine) w->setMinimumWidth (p.x ());   // un minimo rifatto dall'allineamento resta il suo
              }
            w->setProperty (key, QVariant {});
            w->setProperty (appliedKey, QVariant {});
          }
      }
    // le righe «etichetta + casella» sono layout annidati nella griglia: un widget a misura fissa invalida solo il layout
    // del suo widget padre (la griglia), e le righe tenevano in cache le misure vecchie (F Tol a 190 px con dentro 100).
    // Si scorrono gli elementi della griglia: non tutte le righe sono figlie (QObject) del widget dopo i giri della vista
    if (auto * top = form->layout ())
      {
        std::function<void (QLayout *)> inval = [&inval] (QLayout * l) {
            for (int i = 0; i < l->count (); ++i)
              if (auto * sub = l->itemAt (i)->layout ()) inval (sub);
            l->invalidate ();
          };
        inval (top);
        form->updateGeometry ();
      }
  }

  // IC8TEM-Claude (12/12, 1024x740): la riga «Tx CQ, Rientro CQ, SWL, RX: periodi» sotto Tx5/Tx6 ha uno spaziatore fisso di 20 px
  // fra SWL e la tendina dei periodi: in quella colonna, accanto a quella dei volumi, si scende a 6 (e si torna a 20 fuori)
  void nbmShrinkFixedSpacers (QLayout * l, bool on)
  {
    static QHash<QSpacerItem *, QPair<QSize, QSizePolicy>> saved;
    if (!on)
      {
        for (auto i = saved.cbegin (); i != saved.cend (); ++i)
          i.key ()->changeSize (i.value ().first.width (), i.value ().first.height (), i.value ().second.horizontalPolicy (),
                                i.value ().second.verticalPolicy ());
        saved.clear ();
        return;
      }
    if (!l) return;
    for (int i = 0; i < l->count (); ++i)
      {
        auto * it = l->itemAt (i);
        if (auto * sub = it->layout ()) nbmShrinkFixedSpacers (sub, true);
        else if (auto * s = it->spacerItem ())
          if (!saved.contains (s) && s->minimumSize ().width () > 6 && !(s->expandingDirections () & Qt::Horizontal))
            {
              saved.insert (s, {s->sizeHint (), s->sizePolicy ()});
              s->changeSize (6, s->sizeHint ().height (), QSizePolicy::Fixed, s->sizePolicy ().verticalPolicy ());
            }
      }
    l->invalidate ();
  }

  void nbmSplitCmdRow1 (QBoxLayout * moreV, QWidget * qsoCtl, QGridLayout * tabGrid, QWidget * panel, QWidget * form,
                        QBoxLayout * bigRow, QWidget * stop, QSpacerItem *& gap, bool on)
  {
    if (!moreV || !qsoCtl || !tabGrid || !panel || !form || !bigRow) return;
    auto * pl = qobject_cast<QBoxLayout *> (panel->layout ());
    if (!pl) return;
    bool const split = tabGrid->indexOf (qsoCtl) >= 0;
    if (on == split)
      {
        if (on) nbmTightForm (form, true);   // l'allineamento in colonna puo' essere tornato
        return;
      }
    if (on)
      {
        bool const hidden = qsoCtl->isHidden ();
        nbmTakeOutOfLayout (qsoCtl);
        tabGrid->addWidget (qsoCtl, 1, 0);
        qsoCtl->setVisible (!hidden);
        nbmShrinkFixedSpacers (qsoCtl->layout (), true);
        form->setProperty ("nbmHomeIdx", pl->indexOf (form));
        int at = bigRow->indexOf (stop);
        at = at < 0 ? bigRow->count () : at + 1;
        // 4 px: le etichette sono allineate a destra con 6 px davanti (nbmTightForm), lo stacco vero e' di 12 (con Arial 10
        // a 1024 ogni pixel conta: la riga chiedeva 6 px piu' della scheda)
        gap = new QSpacerItem {4, 0, QSizePolicy::Fixed, QSizePolicy::Minimum};
        bigRow->insertItem (at, gap);
        nbmMoveInto (form, bigRow, at + 1, Qt::AlignVCenter);
        // «F Tol» ha la larghezza della colonna delle etichette (Sottomodo, Deriva max: alignFormColumn) e restava
        // staccato dalla sua casella: in fila basta la sua, e lo stesso per le caselle (nbmTightForm)
        nbmTightForm (form, true);
      }
    else
      {
        if (gap)
          {
            bigRow->removeItem (gap);
            delete gap;
            gap = nullptr;
          }
        nbmTightForm (form, false);
        nbmShrinkFixedSpacers (nullptr, false);
        int const home = form->property ("nbmHomeIdx").toInt ();
        nbmMoveInto (form, pl, std::max (0, std::min (home, pl->count ())));
        bool const hidden = qsoCtl->isHidden ();
        tabGrid->removeWidget (qsoCtl);
        moreV->insertWidget (0, qsoCtl);
        qsoCtl->setVisible (!hidden);
      }
    bigRow->invalidate ();
    moreV->invalidate ();
    tabGrid->invalidate ();
  }

  // Riga 3 in coda alla riga 2 solo se ci entra nella larghezza vera delle righe dei comandi: il loro widget sta in un
  // riquadro che scorre e non si allarga per il contenuto, quindi una riga troppo lunga finirebbe sopra i pulsanti
  // (prima prova a 1256 px: «BP» sopra «Ignora»). La misura e' la stessa con la riga unita o no (niente altalena).
  bool nbmCheckCmdJoin (QWidget * more, QBoxLayout * home, QBoxLayout * row2, QBoxLayout * row3, QWidget * after,
                        QSpacerItem *& gap, bool cond, bool log = true)
  {
    if (!more || !home || !row2 || !row3) return false;
    bool const joined = row2->indexOf (row3) >= 0;
    int need = 0;
    if (joined) need = more->minimumSizeHint ().width ();
    else
      {
        QMargins const m = home->contentsMargins ();
        int const sp = std::max (0, row2->spacing ());
        need = std::max (more->minimumSizeHint ().width (),
                         m.left () + m.right () + row2->minimumSize ().width () + 2 * sp + 16 + row3->minimumSize ().width ());
      }
    bool const on = cond && more->width () > 0 && need <= more->width ();
    if (on != joined)
      {
        nbmJoinCmdRows (home, row2, row3, after, gap, on);
        if (log) LOG_INFO ("Vista MSHV: riga BP/Menu'/Watchdog " << (on ? "in coda a quella di Auto Seq" : "su una riga propria")
                  << " (servono " << need << " px, ci sono " << more->width () << " px)");
      }
    return on;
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
      // IC8TEM-Claude (4/12, layout 1.3.13): pulsante dei menu che non entrano (finestre strette). Qt lo
      // tiene largo 12 px con l'icona di sistema, che sulla barra scura non si vedeva (rettangolo vuoto):
      // al suo posto «»» chiaro (colore nel foglio di stile, NbmTheme)
      if (auto * ext = mb->findChild<QToolButton *> (QStringLiteral ("qt_menubar_ext_button")))
        {
          ext->setIcon (QIcon {});
          ext->setText (QStringLiteral ("»"));
          ext->setToolButtonStyle (Qt::ToolButtonTextOnly);
        }
    }

  // ---------------------------------------------------------------- fascia Banda
  bars->adoptBandButtons ({
      {ui->pb160, ui->pb80, ui->pb60, ui->pb40, ui->pb30, ui->pb20, ui->pb17, ui->pb15, ui->pb12, ui->pb10},
      {ui->pb8, ui->pb6, ui->pb50, ui->pb4, ui->pb2, ui->pb144, ui->pb220, ui->pb70, ui->pb432, ui->pb902,
       ui->pb23, ui->pb13, ui->pb9, ui->pb5G, ui->pbQO100, ui->pb10G, ui->pb24G}
    });

  // bande con l'unita', come nel bozzetto (160 m ... 70 cm, 23 cm, 3 cm)
  {
    QList<QPair<QPushButton *, QString>> const names {
      {ui->pb160, "160 m"}, {ui->pb80, "80 m"}, {ui->pb60, "60 m"}, {ui->pb40, "40 m"}, {ui->pb30, "30 m"},
      {ui->pb20, "20 m"}, {ui->pb17, "17 m"}, {ui->pb15, "15 m"}, {ui->pb12, "12 m"}, {ui->pb10, "10 m"},
      {ui->pb8, "8 m"}, {ui->pb6, "6 m"}, {ui->pb50, "6 m"}, {ui->pb4, "4 m"}, {ui->pb2, "2 m"}, {ui->pb144, "2 m"},
      {ui->pb220, "1,25 m"}, {ui->pb70, "70 cm"}, {ui->pb432, "70 cm"}, {ui->pb902, "33 cm"}, {ui->pb23, "23 cm"},
      {ui->pb13, "13 cm"}, {ui->pb9, "9 cm"}, {ui->pb5G, "6 cm"}, {ui->pbQO100, "QO-100"}, {ui->pb10G, "3 cm"}, {ui->pb24G, "1,25 cm"}};
    for (auto const& n : names)
      if (n.first)
        {
          // IC8TEM-Claude (9/12, voce 45): segno LRM invisibile da destra a sinistra, se no «m 160» (anche nella
          // tendina Banda della compatta, che copia questi testi)
          n.first->setText (QGuiApplication::layoutDirection () == Qt::RightToLeft ? QChar {0x200E} + n.second : n.second);
          // larghezza ricalcolata col nome nuovo (rc4d: "160 m" tagliato perche' misurato su "160m")
          nbmFitBandPill (n.first);
        }
  }
  nbmArrangeMenus ();

  // ---------------------------------------------------------------- corpo: colonna sinistra + colonna destra
  auto * body = new QWidget {ui->centralWidget};
  auto * bodyLayout = new QHBoxLayout {body};
  // IC8TEM-Claude (8/12, voce 20 «margini vuoti ai lati di Attivita' di banda»): ai lati 6 px invece di 16 (4 invece
  // di 12 con la fascia compatta); sopra e sotto come prima. Lo spazio fra le colonne resta: e' la maniglia
  bodyLayout->setContentsMargins (6, 12, 6, 12);
  bodyLayout->setSpacing (16);
  mk.body = body;
  // IC8TEM-Claude (5/12, colonna destra): parte principale e colonna delle schede in un divisore con la
  // maniglia da trascinare (lo spazio di 16 px fra le due colonne e' la maniglia)
  auto * bodySplit = new NbmBodySplitter {body};
  bodySplit->handleTip = tr ("Drag to make the Status / Queues / Decode column narrower or wider.\n"
                             "Double-click: back to the automatic width.");
  mk.bodySplit = bodySplit;
  auto * left = new NbmLeftColumn {body};   // IC8TEM-Claude (4/12, layout 1.3.12 corretto): minimo solo suggerito
  auto * leftLayout = new QVBoxLayout {left};
  mk.leftLayout = leftLayout;
  mk.bars = bars;
  leftLayout->setContentsMargins (0, 0, 0, 0);
  leftLayout->setSpacing (12);

  // riquadro rosso degli errori (scheda audio, porte COM, CAT): resta finche' non si chiude
  {
    auto * err = new NbmBannerLabel {left};
    err->setObjectName ("nbmErrorBanner");
    err->setWordWrap (true);
    err->setTextFormat (Qt::RichText);
    err->setTextInteractionFlags (Qt::TextBrowserInteraction);
    err->hide ();
    connect (err, &QLabel::linkActivated, err, &QWidget::hide);
    // IC8TEM-Claude (9/12, voce 31): al posto della finestra «Rig Control Error» il riquadro porta alle Impostazioni
    connect (err, &QLabel::linkActivated, this, [this] (QString const& link) {
        if ((link != QLatin1String ("settings") && link != QLatin1String ("catsearch")) || inSettings) return;
        if (link == QLatin1String ("catsearch")) m_config.request_cat_auto_detect ();   // ricerca automatica nella scheda Radio
        else m_config.select_tab (1);
        QTimer::singleShot (0, this, SLOT (on_actionSettings_triggered ()));
      });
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
      if (h.title == ui->lh_decodes_title_label)
        {
          // rapporto: decodifiche del periodo, consegna dopo la fine del periodo, DT medio
          m_nbmStatLabel = new QLabel {head};
          m_nbmStatLabel->setObjectName ("nbmPanelCols");
          m_nbmStatLabel->setToolTip (tr ("Decodes in the last period · when the decoder delivered them, counted from the end of the period (average) · average DT of the decoded stations"));
          hl->addSpacing (16);
          hl->addWidget (m_nbmStatLabel);
          // IC8TEM-Claude (9/12, voce 2): avviso dell'orologio dentro la testata (non una finestra che blocca):
          // «⚠ Orologio avanti 0,72 s (NTP)  [Correggi +0,72 s] [✕]»; con la correzione in uso «⏱ corretto ... [Togli]»
          // riga sua sotto la testata (nella testata stretta il testo si tagliava)
          // nel pannello stretto (finestra piccola) testo sopra e pulsanti sotto, invece di tagliare testo e pulsanti
          struct ClockBox : QFrame
          {
            using QFrame::QFrame;
            QBoxLayout * outer {nullptr};
            QLabel * text {nullptr};
            QWidget * row {nullptr};
            void relayout ()
            {
              if (!outer || !text || !row) return;
              auto const m = outer->contentsMargins ();
              int const need = m.left () + m.right () + outer->spacing () + 8
                + text->fontMetrics ().horizontalAdvance (text->text ()) + row->sizeHint ().width ();
              bool const narrow = width () < need;
              auto const dir = narrow ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight;
              if (outer->direction () != dir) outer->setDirection (dir);
              if (text->wordWrap () != narrow) text->setWordWrap (narrow);
            }
            void resizeEvent (QResizeEvent * e) override {QFrame::resizeEvent (e); relayout ();}
            bool event (QEvent * e) override
            {
              if (e->type () == QEvent::LayoutRequest) relayout ();   // testo o pulsanti cambiati
              return QFrame::event (e);
            }
          };
          auto * box = new ClockBox {head->parentWidget ()};
          box->setObjectName ("nbmClockWarn");
          box->setContextMenuPolicy (Qt::CustomContextMenu);
          box->setSizePolicy (QSizePolicy::Ignored, QSizePolicy::Preferred);   // larga quanto il pannello, mai di piu'
          auto * bl = new QBoxLayout {QBoxLayout::LeftToRight, box};
          bl->setContentsMargins (10, 3, 6, 3);
          bl->setSpacing (4);
          m_nbmClockBox = box;
          m_nbmClockText = new QLabel {box};
          m_nbmClockText->setObjectName ("nbmClockWarnText");
          bl->addWidget (m_nbmClockText);
          auto * row = new QWidget {box};
          auto * rl = new QHBoxLayout {row};
          rl->setContentsMargins (0, 0, 0, 0);
          rl->setSpacing (4);
          bl->addWidget (row, 1);
          box->outer = bl;
          box->text = m_nbmClockText;
          box->row = row;
          auto button = [row, rl] (QString const& name) {
            auto * b = new QToolButton {row};
            b->setObjectName (name);
            b->setAutoRaise (false);
            b->setCursor (Qt::PointingHandCursor);
            rl->addWidget (b);
            return b;
          };
          m_nbmClockFixBtn = button (QStringLiteral ("nbmClockFix"));
          m_nbmClockUndoBtn = button (QStringLiteral ("nbmClockUndo"));
          m_nbmClockUndoBtn->setText (tr ("Remove"));
          m_nbmClockUndoBtn->setToolTip (tr ("Go back to the PC clock as it is (correction 0 s)"));
          rl->addSpacing (8);   // la ✕ un po' staccata da Correggi: meno clic sbagliati
          m_nbmClockHideBtn = button (QStringLiteral ("nbmClockHide"));
          m_nbmClockHideBtn->setText (QStringLiteral ("✕"));
          m_nbmClockHideBtn->setToolTip (tr ("Hide this warning until the measure changes"));
          rl->addStretch (1);
          connect (m_nbmClockFixBtn, &QToolButton::clicked, this, [this] {nbmClockFixApply (m_nbmClockSuggest, QStringLiteral ("a mano"));});
          connect (m_nbmClockUndoBtn, &QToolButton::clicked, this, [this] {nbmClockFixApply (0., QStringLiteral ("tolta a mano"));});
          connect (m_nbmClockHideBtn, &QToolButton::clicked, this, [this] {
              m_nbmClockHidden = m_nbmClockSuggest;
              nbmClockFixRefresh ();
            });
          connect (box, &QWidget::customContextMenuRequested, this, [this, box] (QPoint const& pos) {
              QMenu menu {box};
              auto * autoFix = menu.addAction (tr ("Correct automatically"));
              autoFix->setCheckable (true);
              autoFix->setChecked (m_settings->value ("NBM/ClockFixAuto", false).toBool ());
              autoFix->setToolTip (tr ("Apply the proposed correction as soon as the clock is off by more than 0.5 s"));
              if (menu.exec (box->mapToGlobal (pos)) == autoFix)
                {
                  m_settings->setValue ("NBM/ClockFixAuto", autoFix->isChecked ());
                  nbmClockFixRefresh ();
                }
            });
          box->hide ();
          QTimer::singleShot (4000, this, [this] {nbmClockFixRefresh ();});   // primo controllo (poi NTP e decodifiche)
        }
      hl->addStretch (1);
      auto * cols = label (h.right, "nbmPanelCols", head);
      if (h.title == ui->lh_decodes_title_label) mk.lhCols = cols;
      else
        {
          // IC8TEM-Claude (4/12, layout 1.3.13): nei pannelli stretti «per me e QSO in corso» finiva sopra il
          // titolo «Frequenza RX · 1500 Hz» tagliato: se la testata non basta per tutti e due, si nasconde
          mk.rhCols = cols;
          auto * title = h.title;
          auto * fitHead = new NbmArrangeWatch {[head, title, cols] {
              QTimer::singleShot (0, head, [head, title, cols] {
                  auto * hl = head->layout ();
                  if (!hl) return;
                  int need = hl->contentsMargins ().left () + hl->contentsMargins ().right () + title->sizeHint ().width ()
                      + 16 + cols->sizeHint ().width () + 8;
                  if (auto * clr = head->findChild<QToolButton *> ("nbmPanelErase")) need += 8 + clr->sizeHint ().width ();
                  bool const show = head->width () >= need;
                  if (cols->isHidden () == show) cols->setVisible (show);
                });
            }, head};
          head->installEventFilter (fitHead);
        }
      // 30/11: l'elenco delle colonne a destra della testata dell'Attivita' di banda non si vuole
      if (h.title == ui->lh_decodes_title_label) cols->hide ();
      hl->addWidget (cols);
      // 1/12: pulsante Cancella nella testata di ciascun pannello (prima solo col tasto destro)
      {
        auto * clr = new QToolButton {head};
        clr->setObjectName ("nbmPanelErase");
        clr->setText (tr ("Clear"));
        clr->setCursor (Qt::PointingHandCursor);
        clr->setAutoRaise (true);
        bool const band = h.title == ui->lh_decodes_title_label;
        clr->setToolTip (band ? tr ("Clear the Band activity window (the decodes stay in ALL.TXT)")
                              : tr ("Clear the RX frequency window (the decodes stay in ALL.TXT)"));
        connect (clr, &QToolButton::clicked, this, [this, band] {
            if (band) ui->decodedTextBrowser->erase ();
            else ui->decodedTextBrowser2->erase ();
          });
        hl->addSpacing (8);
        hl->addWidget (clr);
      }
      h.layout->insertWidget (0, head);
      if (h.title == ui->lh_decodes_title_label && m_nbmClockBox) h.layout->insertWidget (1, m_nbmClockBox);   // voce 2
      h.headings->hide ();
      h.headings->setMaximumHeight (0);   // WSJT-X la rimostra al cambio modo: resta a zero
      h.layout->setSpacing (0);
    }
  ui->lh_decodes_title_label->setText (tr ("Band activity"));
  mk.rxTitle = ui->rh_decodes_title_label;
  ui->verticalLayout_6->removeWidget (ui->decodes_splitter);
  ui->decodes_splitter->setParent (left);
  // 30/11: cornice di 5 pixel attorno alla finestra, colore del tema, da prendere per ridimensionare
  setContentsMargins (5, 5, 5, 5);
  // 30/11: bordo fra i due pannelli stretto e visibile, per trascinarlo
  ui->decodes_splitter->setHandleWidth (6);
  ui->decodes_splitter->setStyleSheet (QStringLiteral (
      "QSplitter::handle:horizontal {background: #9AA8C0; margin: 0px 1px; border-radius: 2px;}"
      "QSplitter::handle:horizontal:hover {background: #1F6FD1;}"));
  leftLayout->addWidget (ui->decodes_splitter, 1);
  // IC8TEM-Claude (4/12, layout banda a tutta altezza): il secondo pannello del divisore diventa una
  // colonna [Frequenza RX] [scheda dei comandi]; l'Attivita' di banda resta il primo pannello e, quando
  // la scheda sta a destra, prende tutta l'altezza. Il divisore resta lo stesso (nome, maniglia, stile).
  mk.leftCol = left;
  {
    auto * sp = ui->decodes_splitter;
    int const at = sp->indexOf (ui->rh_decodes_widget);
    bool const rhHidden = ui->rh_decodes_widget->isHidden ();
    auto * rightCol = new QWidget {};
    rightCol->setObjectName ("nbmRightCol");
    auto * rl = new QVBoxLayout {rightCol};
    rl->setContentsMargins (0, 0, 0, 0);
    rl->setSpacing (12);
    if (at >= 0) sp->replaceWidget (at, rightCol);   // conserva le misure del pannello sostituito
    else sp->addWidget (rightCol);
    rl->addWidget (ui->rh_decodes_widget, 1);
    rl->addStretch (0);   // prende spazio solo se Frequenza RX e' nascosta: la scheda resta in alto
    ui->rh_decodes_widget->setVisible (!rhHidden);
    sp->setChildrenCollapsible (false);   // un pannello non sparisce trascinando la maniglia
    sp->setStretchFactor (0, 0);
    sp->setStretchFactor (1, 1);
    mk.rightCol = rightCol;
    mk.rightLayout = rl;
    sp->setProperty ("nbmRightCol", false);
    // ricontrolla la disposizione quando cambia la larghezza o compare/sparisce Frequenza RX
    auto * watch = new NbmArrangeWatch {[this] {nbmFitMainArrangementSoon ();}, left, true};
    left->installEventFilter (watch);
    ui->rh_decodes_widget->installEventFilter (watch);
    // IC8TEM-Claude (4/12, layout 1.3.13): il riquadro degli errori toglie altezza alla colonna
    if (mk.errorBanner) mk.errorBanner->installEventFilter (watch);
  }
  // opzioni sotto le decodifiche (minuscole, campi JTTY): restano sotto i pannelli, non sopra
  if (auto * opts = detachLayout (ui->verticalLayout_6, ui->horizontalLayout_decodeOptions))
    {
      // IC8TEM-Claude (4/12, layout 1.3.13): il riempitivo orizzontale della riga e' alto 20 px e la riga
      // (di solito vuota) prendeva 20 px fra le decodifiche e la scheda dei comandi: altezza zero
      for (int i = 0; i < opts->count (); ++i)
        if (auto * s = opts->itemAt (i)->spacerItem ())
          s->changeSize (s->sizeHint ().width (), 0, s->sizePolicy ().horizontalPolicy (), QSizePolicy::Minimum);
      leftLayout->addLayout (opts);
    }

  // ---------------------------------------------------------------- scheda QSO del bozzetto
  //   [frequenza, profilo, radio, TRV, DX Call/Locatore] | [Tx1..Tx6 in griglia 2x3] | [livello]
  //   [Abilita TX] [Ferma TX] [Monitor] [Decodifica]
  //   riga compatta con gli altri comandi di WSJT-X
  auto * qso = card (left);
  auto * qsoV = new QVBoxLayout {qso};
  qsoV->setContentsMargins (14, 12, 14, 10);
  qsoV->setSpacing (10);
  mk.qsoV = qsoV;   // IC8TEM-Claude (4/12, layout 1.3.12 corretto)
  auto * top = new QHBoxLayout;
  top->setSpacing (18);
  mk.qsoTopLayout = top;   // IC8TEM-Claude (4/12, layout banda a tutta altezza)

  auto * info = new QVBoxLayout;
  info->setSpacing (5);
  detach (ui->labDialFreq);
  ui->labDialFreq->setAlignment (Qt::AlignLeft | Qt::AlignVCenter);
  // 1/12 (G19, come JTDX): clic sinistro su una cifra la abbassa di uno, clic destro la alza
  ui->labDialFreq->installEventFilter (this);
  ui->labDialFreq->setContextMenuPolicy (Qt::PreventContextMenu);
  ui->labDialFreq->setCursor (Qt::PointingHandCursor);
  ui->labDialFreq->setToolTip (tr ("Dial frequency — turn the mouse wheel here to change it: over a digit it changes that digit, elsewhere ±1 kHz. Click on the upper half of a digit to raise it by one, on the lower half to lower it (right click raises it). Click beside the digits to type the frequency."));
  info->addWidget (ui->labDialFreq);
  // IC8TEM-Claude (5/12, B2): con una coppia crossband, sotto la frequenza (RX) la frequenza di TX
  if (!m_nbmXbandLabel)
    {
      m_nbmXbandLabel = new QLabel {qso};
      m_nbmXbandLabel->setObjectName ("nbmCrossbandLabel");
      m_nbmXbandLabel->hide ();
      info->addWidget (m_nbmXbandLabel);
    }
  // orario UTC e periodo come JTDX: barra del periodo con pari/dispari e secondi che restano;
  // verde se e' il periodo in cui trasmetto, grigia se ascolto
  {
    auto * per = new QProgressBar {qso};
    per->setObjectName ("nbmPeriodBar");
    per->setRange (0, 1000);
    per->setTextVisible (true);
    per->setMinimumHeight (22);
    {
      // larga quanto il testo piu' lungo, in grassetto (rc4d: l'orario veniva tagliato a sinistra)
      QFont f = per->font ();
      f.setBold (true);
      per->setMinimumWidth (QFontMetrics {f}.horizontalAdvance (tr ("%1 UTC · %2 · %3 s").arg ("00:00:00", tr ("2nd odd"), "30")) + 24);
    }
    per->setToolTip (tr ("UTC time and T/R period: red = transmitting, green = my transmit period, grey = receive"));
    // 1/12 (G19): orologio UTC grande e riquadro "TX 15/45" come JTDX, sopra la barra del periodo
    auto * clkRow = new QHBoxLayout;
    clkRow->setSpacing (6);
    auto * bigClock = new QLabel {qso};
    bigClock->setObjectName ("nbmBigClock");
    bigClock->setAlignment (Qt::AlignCenter);
    // IC8TEM-Claude (11/12, IK0NHT: «Il font della frequenza, dell'orario e del tx 00/30 sono inutilmente grandi»):
    // 24 -> 18 pt (come la barra compatta), TX 15/45 13 -> 11 pt: la riga in alto ruba meno altezza alle decodifiche
    bigClock->setStyleSheet (QStringLiteral ("QLabel#nbmBigClock {background: #2e300c; color: #9fdcff; border: 2px solid #6f6f1f; border-radius: 5px;"
                                             " font-family: \"Courier New\", \"Liberation Mono\", monospace; font-size: 18pt; font-weight: 700; padding: 1px 10px;}"));
    auto * txBox = new QLabel {qso};
    txBox->setObjectName ("nbmTxBox");
    txBox->setAlignment (Qt::AlignCenter);
    txBox->setToolTip (tr ("Seconds of the minute at which I transmit: click to switch between first and second period (as JTDX)"));
    // IC8TEM-Claude (7/12, IC8TEM: «che sia cliccato tx 00/30 o 15/45 per definire se vado primo o secondo, come
    // jtdx»): un clic cambia Tx pari/1o (MainWindow::eventFilter)
    txBox->setProperty ("nbmTxToggle", true);
    txBox->setCursor (Qt::PointingHandCursor);
    txBox->installEventFilter (this);
    bigClock->setToolTip (tr ("UTC time of this PC"));
    {
      QFont f {QStringLiteral ("Courier New")};
      f.setStyleHint (QFont::Monospace);
      f.setPointSize (18);   // 11/12 IK0NHT: come il foglio di stile qui sopra
      f.setBold (true);
      bigClock->setMinimumWidth (QFontMetrics {f}.horizontalAdvance (QStringLiteral ("00:00:00")) + 26);
    }
    clkRow->addWidget (bigClock);
    clkRow->addWidget (txBox);
    clkRow->addStretch (1);
    info->addLayout (clkRow);
    // IC8TEM-Claude (9/12, voce 40 U7, bozzetto MiChiama variante A): sotto «TX 00/30» le righe di chi mi chiama
    // nell'ultimo periodo decodificato (le stesse della striscia della voce 8, rosso / blu se DX del QSO); clic su una
    // riga = rispondo come col doppio clic in Attivita' di banda. Spenta di serie (Vista o tasto destro su «TX 00/30»)
    {
      auto * calls = new QLabel {qso};
      calls->setObjectName (QStringLiteral ("nbmTxCallsMe"));
      calls->setTextFormat (Qt::RichText);
      calls->setTextInteractionFlags (Qt::LinksAccessibleByMouse);
      calls->setSizePolicy (QSizePolicy::Ignored, QSizePolicy::Preferred);   // righe lunghe: tagliate, la scheda non si allarga
      calls->setCursor (Qt::PointingHandCursor);
      calls->setToolTip (tr ("Stations calling me in the last period: click a line to answer (as double click in Band Activity)"));
      calls->setStyleSheet (QStringLiteral ("QLabel#nbmTxCallsMe {border: 1px solid #e02020; border-radius: 3px; padding: 0px 3px;}"));
      calls->hide ();
      info->addWidget (calls);
      auto * act = new QAction {tr ("Stations calling me under the TX box"), this};
      act->setObjectName (QStringLiteral ("nbmActTxCallsMe"));
      act->setCheckable (true);
      act->setChecked (m_settings->value ("NBM/TxCallsMe", false).toBool ());
      act->setToolTip (tr ("Under «TX 00/30»: the lines of the stations calling me in the last period, click = answer"));
      connect (act, &QAction::toggled, this, [this] (bool on) {
          m_settings->setValue ("NBM/TxCallsMe", on);
          LOG_INFO ("Chi mi chiama sotto il riquadro TX: " << (on ? "acceso" : "spento"));
        });
      ui->menuView->addAction (act);
      txBox->setContextMenuPolicy (Qt::ActionsContextMenu);
      txBox->addAction (act);
      auto shown = std::make_shared<QList<nbm::CallsMeEntry>> ();
      connect (calls, &QLabel::linkActivated, this, [this, shown] (QString const& link) {
          bool ok {false};
          int const i = link.toInt (&ok);
          if (!ok || i < 0 || i >= shown->size ()) return;
          LOG_INFO ("Rispondo dal riquadro TX a " << shown->at (i).sender);
          ui->decodedTextBrowser->nbmAnswerCallsMe (shown->at (i), QGuiApplication::keyboardModifiers ());
        });
      auto * callsTick = new QTimer {calls};
      callsTick->setInterval (250);
      // IC8TEM-Claude (9/12, voce 89): il timer gira solo con la voce accesa (di serie e' spenta: prima girava
      // 4 volte al secondo per niente); spegnendola si aggiorna un'ultima volta, che svuota e nasconde come prima
      auto const callsUpdate = [this, calls, act, shown] {
          QList<nbm::CallsMeEntry> now;
          if (act->isChecked ())
            now = nbm::callsMeLastPeriod (ui->decodedTextBrowser->nbmCallsMe ().entries (),
                                          nbm::clockfix::nowUtc ().time ().msecsSinceStartOfDay () / 1000,
                                          m_TRperiod > 0 ? m_TRperiod : 15.0);
          if (now.isEmpty ())
            {
              shown->clear ();
              if (!calls->isHidden ()) calls->hide ();
              return;
            }
          QFont f {ui->decodedTextBrowser->contentFont ()};
          f.setBold (true);
          if (calls->font () != f) calls->setFont (f);
          QFontMetrics const fm {f};
          int const w = qMax (40, calls->contentsRect ().width () - 8);
          QString html;
          for (int i = 0; i < now.size (); ++i)
            {
              auto const& e = now.at (i);
              QString const c = e.partner ? QStringLiteral ("#2060e0") : QStringLiteral ("#e02020");
              if (i) html += QStringLiteral ("<br>");
              html += QStringLiteral ("<a href=\"%1\" style=\"color:%2; text-decoration:none; white-space:pre\">%3</a>")
                .arg (i).arg (c, fm.elidedText (nbm::callsMeShortLine (e.text), Qt::ElideRight, w).toHtmlEscaped ());
            }
          *shown = now;
          if (calls->text () != html) calls->setText (html);
          if (calls->isHidden ()) calls->show ();
        };
      nbm::runWhileChecked (act, callsTick, callsUpdate);
    }
    info->addWidget (per);
    auto * tick = new QTimer {this};
    tick->setInterval (200);
    connect (tick, &QTimer::timeout, this, [this, bigClock, txBox] {
        auto const t = nbm::clockfix::nowUtc ().toString ("hh:mm:ss");   // voce 2: ora corretta
        if (bigClock->text () != t) bigClock->setText (t);
        auto const txt = nbmTxSecsText ();
        bool const txNow = m_transmitting || g_iptt == 1 || m_tune;
        auto const css = QStringLiteral ("QLabel#nbmTxBox {background: %1; color: %2; border: 1px solid #7a8a7a; border-radius: 4px; font-size: 11pt; font-weight: 700; padding: 2px 8px;}")
            .arg (txNow ? "#d93025" : "#c8d8c0", txNow ? "white" : "#1d2a1d");
        if (txBox->text () != txt) txBox->setText (txt);
        if (txBox->styleSheet () != css) txBox->setStyleSheet (css);
      });
    connect (tick, &QTimer::timeout, this, [this, per] {
        qint64 const ms = nbm::clockfix::nowMs ();
        double const trp = m_TRperiod > 0 ? m_TRperiod : 15.0;
        qint64 const perMs = qint64 (trp * 1000);
        qint64 const idx = (ms % 86400000) / perMs;
        double const into = double (ms % perMs) / perMs;
        bool const even = idx % 2 == 0;
        bool const mine = ui->txFirstCheckBox->isChecked () == even;
        per->setValue (int (into * 1000));
        int const left = int (std::ceil ((1.0 - into) * trp));
        per->setFormat (tr ("%1 UTC · %2 · %3 s").arg (QDateTime::fromMSecsSinceEpoch (ms, Qt::UTC).toString ("hh:mm:ss"))
                        .arg (even ? tr ("1st even") : tr ("2nd odd")).arg (left));
        // rosso mentre trasmetto (come JTDX), verde nel mio periodo di TX, grigio in ascolto
        bool const txNow = m_transmitting || g_iptt == 1 || m_tune;
        // IC8TEM-Claude (5/12, tema scuro): sui temi scuri pista, bordo e scritta nei colori del tema (prima
        // pista bianca con scritta nera); il grigio dell'ascolto piu' scuro, cosi' la scritta chiara si legge.
        // Temi chiari e WSJT-X classico come prima.
        auto const theme = m_settings->value ("NBM/Theme", nbm::defaultThemeName ()).toString ();
        bool const dark = nbm::isDarkTheme (theme);
        QString const color = txNow ? "#d93025" : mine ? "#2e9e48" : dark ? "#56607a" : "#9aa0a6";
        QString const key = dark ? color + QLatin1Char ('|') + theme : color;
        if (per->property ("nbmColor").toString () != key)
          {
            per->setProperty ("nbmColor", key);
            if (dark)
              per->setStyleSheet (QString {"QProgressBar#nbmPeriodBar {background: %2; color: %3; border: 1px solid %4; border-radius: 4px; text-align: center; font-weight: 600;}"
                                           "QProgressBar#nbmPeriodBar::chunk {background: %1; border-radius: 3px;}"}
                                  .arg (color, nbm::themeColor (theme, "pill"), nbm::themeColor (theme, "fore"), nbm::themeColor (theme, "pillborder")));
            else
              per->setStyleSheet (QString {"QProgressBar#nbmPeriodBar {border: 1px solid #c6cbd2; border-radius: 4px; text-align: center; font-weight: 600;}"
                                           "QProgressBar#nbmPeriodBar::chunk {background: %1; border-radius: 3px;}"}.arg (color));
          }
      });
    tick->start ();
  }
  auto * profileLabel = label (tr ("Radio profile"), "nbmMuted", qso);
  info->addWidget (profileLabel);
  mk.profile = new QComboBox {qso};
  mk.profile->setToolTip (tr ("Saved configurations (Configuration menu): choosing one activates it"));
  mk.profile->setMinimumWidth (160);
  info->addWidget (mk.profile);
  // configurazione unica: al posto del profilo, il nome dell'istanza (-r <radio>) se c'e'
  profileLabel->hide ();
  mk.profile->hide ();
  {
    auto const app = QCoreApplication::applicationName ();
    int const dash = app.indexOf (" - ");
    if (dash > 0)
      info->addWidget (label (tr ("Instance: %1").arg (app.mid (dash + 3)), "nbmMuted", qso));
  }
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
  ui->dxCallEntry->setMinimumWidth (100);
  ui->dxGridEntry->setMinimumWidth (70);
  detach (ui->DX_controls_widget);
  // IC8TEM-Claude (12/12, voce 322, foto della voce 321 in tedesco a 1150x900 e in italiano a 1024x768): il .ui fissa un
  // minimo di 154 px, che per Qt vale al posto di quello delle scritte (176 in italiano, di piu' in tedesco). Nella
  // scheda bassa (DX accanto a frequenza/orologio) il blocco scendeva a 154-160 px: «Nominativo DX» e «Aggiungi»
  // tagliati. Senza il minimo fisso conta quello vero dei campi e dei pulsanti.
  ui->DX_controls_widget->setMinimumWidth (0);
  info->addWidget (ui->DX_controls_widget);
  // IC8TEM-Claude (4/12, layout 1.3.13): pezzi del blocco nell'ordine del bozzetto, per la variante bassa
  // della scheda (frequenza/orologio in una colonna, DX nell'altra) e per rimetterli a posto
  for (int i = 0; i < info->count (); ++i)
    if (auto * it = info->itemAt (i))
      if (it->widget () || it->layout ()) mk.infoParts.push_back ({it->widget (), it->layout ()});
  mk.infoV = info;
  info->addStretch (1);
  // IC8TEM-Claude (4/12, layout 1.3.12 corretto): il blocco sta in un widget proprio
  // IC8TEM-Claude (4/12, layout 1.3.13): bozzetto approvato: in alto a sinistra frequenza, orologio e
  // DX, subito a destra i messaggi Tx1-Tx6 (in colonna) e lo strumento; i comandi stanno sotto, su
  // tutta la larghezza della scheda. Niente piu' spazio vuoto a destra dell'orologio.
  QWidget * infoW = nullptr;
  {
    infoW = new QWidget {qso};
    infoW->setObjectName ("nbmQsoInfo");
    info->setContentsMargins (0, 0, 0, 0);
    infoW->setLayout (info);
    mk.infoW = infoW;
  }

  // messaggi Tx1-Tx6 (le altre pagine di WSJT-X, Fox/Hound, JTTY, WSPR, Echo, restano qui)
  detach (ui->controls_stack_widget);
  nbmArrangeTxGrid ();
  // IC8TEM-Claude (4/12, layout 1.3.13): parte alta della scheda (info, Tx1-Tx6, comandi) in un
  // riquadro che scorre se l'altezza non basta (NbmVScroll); pulsanti grandi e volumi restano sempre
  // visibili sotto, nella scheda
  auto * upper = new QWidget {qso};
  upper->setObjectName ("nbmQsoUpper");
  auto * upperV = new QVBoxLayout {upper};
  upperV->setContentsMargins (0, 0, 0, 0);
  upperV->setSpacing (10);
  {
    auto * infoRowW = new QWidget {upper};
    infoRowW->setObjectName ("nbmQsoInfoRow");
    auto * irl = new QHBoxLayout {infoRowW};
    irl->setContentsMargins (0, 0, 0, 0);
    irl->setSpacing (18);
    irl->addWidget (infoW, 0);
    irl->addWidget (ui->controls_stack_widget, 1, Qt::AlignTop);
    // livello di ricezione (strumento) a destra
    if (auto * meter = ui->signal_meter_widget)
      {
        detach (meter);
        meter->setMaximumHeight (150);
        irl->addWidget (meter, 0, Qt::AlignTop);
        mk.meter = meter;   // IC8TEM-Claude (4/12, layout 1.3.12 corretto)
      }
    upperV->addWidget (infoRowW, 0);
    mk.infoRowW = infoRowW;
    mk.infoRowLayout = irl;
  }
  {
    auto * topW = new QWidget {upper};
    topW->setLayout (top);
    top->setContentsMargins (0, 0, 0, 0);
    mk.qsoTop = topW;
    upperV->addWidget (topW, 0);
  }
  upperV->addStretch (1);
  mk.upperV = upperV;
  {
    auto * scroll = new NbmVScroll {"nbmQsoScroll", 140, qso};
    scroll->setContent (upper);
    mk.qsoScroll = scroll;
    qsoV->addWidget (scroll, 0);
  }

  // i quattro pulsanti grandi del bozzetto, poi i volumi RX e TX come in MSHV
  QHBoxLayout * bigRow = nullptr;   // (resta per le aggiunte WSPR in mk.bigRow)
  QHBoxLayout * volRow = nullptr;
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
        // larghezza dal testo (11 pt grassetto + margini del bozzetto), non fissa: niente sovrapposizioni
        QFont f = b->font ();
        f.setPointSizeF (nbm::isSmallScreen () ? 8 : 10);   // IC8TEM-Claude (8/12): 10 pt, piu' aderenti al testo (prima 11)
        f.setBold (true);
        b->setMinimumWidth (QFontMetrics {f}.horizontalAdvance (b->text ()) + (nbm::isSmallScreen () ? 18 : 20));
        b->setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Fixed);
        big->addWidget (b);
      }
    // Tune tra i pulsanti grandi, con la tendina della durata (come le tendine di YA-NEC)
    {
      detach (ui->tuneButton);
      ui->tuneButton->setProperty ("nbmBig", true);
      ui->tuneButton->setMinimumSize (0, 0);
      ui->tuneButton->setMaximumSize (QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
      QFont f = ui->tuneButton->font ();
      f.setPointSizeF (10);
      f.setBold (true);
      ui->tuneButton->setMinimumWidth (QFontMetrics {f}.horizontalAdvance (tr ("Tune")) + 20);  // IC8TEM-Claude (5/12, Tune tr): larghezza sulla parola tradotta
      ui->tuneButton->setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Fixed);
      ui->tuneButton->setParent (qso);
      // IC8TEM-Claude (7/12): Tune e la sua tendina in un widget, cosi' la vista compatta lo sposta nella griglia
      auto * tuneW = new QWidget {qso};
      tuneW->setObjectName ("nbmTuneBox");
      auto * tuneBox = new QHBoxLayout {tuneW};
      tuneBox->setContentsMargins (0, 0, 0, 0);
      tuneBox->setSpacing (0);
      tuneBox->addWidget (ui->tuneButton);
      big->addWidget (tuneW);
      mk.tuneW = tuneW;
      auto * arrow = new QToolButton {qso};
      arrow->setObjectName ("nbmTuneMenu");
      arrow->setText ({});   // la freccia la disegna lo stile (tendina come in YA-NEC)
      arrow->setToolTip (tr ("Tune duration"));
      arrow->setPopupMode (QToolButton::InstantPopup);
      arrow->setAutoRaise (false);
      arrow->setMinimumHeight (ui->tuneButton->sizeHint ().height ());
      auto * menu = new QMenu {arrow};
      auto * grp = new QActionGroup {menu};
      int const cur = m_settings->value ("NBM/TuneSeconds", 0).toInt ();
      for (int sec : {10, 30, 60, 0})
        {
          auto * a = menu->addAction (sec ? tr ("Tune for %1 s").arg (sec) : tr ("Tune until stopped"));
          a->setCheckable (true);
          a->setChecked (sec == cur);
          grp->addAction (a);
          connect (a, &QAction::triggered, this, [this, sec] {
              m_settings->setValue ("NBM/TuneSeconds", sec);
              LOG_INFO ("Durata del Tune: " << (sec ? QString::number (sec) + " s" : QString {"finche' non si ferma"}));
            });
        }
      menu->addSeparator ();
      auto * pwr = menu->addAction (tr ("Tune power: use the Vol TX slider"));
      pwr->setEnabled (false);
      arrow->setMenu (menu);
      tuneBox->addWidget (arrow);
      auto * t = new QTimer {this};
      t->setSingleShot (true);
      connect (t, &QTimer::timeout, this, [this] {
          if (m_tune) {LOG_INFO ("Tune fermato dopo la durata scelta"); ui->tuneButton->click ();}
        });
      connect (ui->tuneButton, &QAbstractButton::toggled, this, [this, t] (bool on) {
          int const sec = m_settings->value ("NBM/TuneSeconds", 0).toInt ();
          if (on && sec > 0) t->start (sec * 1000); else t->stop ();
        });
    }
    // Stop (registrazione/decodifica di WSJT-X) accanto a Tune, come nel bozzetto approvato del 29/11
    detach (ui->stopButton);
    ui->stopButton->setProperty ("nbmBig", true);
    ui->stopButton->setParent (qso);
    {
      QFont f = ui->stopButton->font ();
      f.setPointSizeF (10);
      f.setBold (true);
      ui->stopButton->setMinimumSize (0, 0);
      ui->stopButton->setMaximumSize (QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
      ui->stopButton->setMinimumWidth (QFontMetrics {f}.horizontalAdvance (ui->stopButton->text ()) + 20);
      ui->stopButton->setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Fixed);
    }
    big->addWidget (ui->stopButton);
    bigRow = big;
    mk.bigRow = big;
    // volumi e livello sulla stessa riga dei pulsanti (bozzetto Main-comandi approvato)
    // IC8TEM-Claude (4/12, layout 1.3.12 corretto): i volumi stanno in un widget proprio, cosi' quando
    // lo spazio e' poco (e sempre con Attivita' di banda a tutta altezza) vanno su una riga sotto
    // i pulsanti grandi invece di sommare la loro larghezza a quella dei pulsanti (nbmSetCardCompact)
    auto * volW = new QWidget {qso};
    volW->setObjectName ("nbmVolRow");
    // IC8TEM-Claude (4/12, layout 1.3.13): due righe; la seconda resta vuota finche' la scheda non
    // deve stringersi (allora ci va Vol TX, nbmSetCardCompact)
    auto * volV = new QVBoxLayout {volW};
    volV->setContentsMargins (0, 0, 0, 0);
    volV->setSpacing (6);
    volRow = new QHBoxLayout;
    volRow->setSpacing (8);
    volV->addLayout (volRow);
    mk.volRow2 = new QHBoxLayout;
    mk.volRow2->setSpacing (8);
    mk.volRow2->addSpacing (14);   // come la prima riga (dopo la barra MS): Vol TX allineato a Vol RX
    mk.volRow2->addStretch (1);
    volV->addLayout (mk.volRow2);
    {
      // voce 111: comandi spostati sotto i volumi (vista normale, volumi a destra di Tx1-Tx6)
      auto * ex = new QWidget {volW};
      ex->setObjectName (QStringLiteral ("nbmQsoSideExtra"));
      auto * exV = new QVBoxLayout {ex};
      exV->setContentsMargins (0, 4, 0, 0);
      exV->setSpacing (6);
      mk.sideRowA = new QHBoxLayout;
      mk.sideRowA->setSpacing (6);
      mk.sideRowB = new QHBoxLayout;
      mk.sideRowB->setSpacing (6);
      exV->addLayout (mk.sideRowA);
      exV->addLayout (mk.sideRowB);
      ex->hide ();
      volV->addWidget (ex);
      mk.sideExtra = ex;
    }
    mk.volRow = volRow;
    mk.volW = volW;
    mk.volGap = new QSpacerItem {16, 0, QSizePolicy::Fixed, QSizePolicy::Minimum};
    big->addItem (mk.volGap);
    big->addWidget (volW, 1);
    big->addStretch (1);
    // IC8TEM-Claude (4/12, layout 1.3.13): pulsanti grandi e volumi in un widget proprio, che resta sotto
    // il riquadro che scorre e, se la colonna e' piu' stretta di tutto, ci entra dentro (scorre anche
    // in orizzontale invece di schiacciare i pulsanti uno sull'altro)
    auto * bottomW = new QWidget {qso};
    bottomW->setObjectName ("nbmQsoBottom");
    auto * bottomV = new QVBoxLayout {bottomW};
    bottomV->setContentsMargins (0, 0, 0, 0);
    bottomV->setSpacing (10);
    bottomV->addLayout (big);
    auto * bottomScroll = new NbmHScroll {"nbmQsoBottomScroll", qso};
    bottomScroll->setContent (bottomW);
    qsoV->addWidget (bottomScroll, 0);
    mk.bottomScroll = bottomScroll;
    mk.bottomW = bottomW;
    mk.bottomV = bottomV;
  }

  // comandi di WSJT-X nella scheda del QSO, sotto i messaggi Tx (bozzetto Main-comandi approvato il 29/11):
  // 1) Tx pari/1°, Blocca la Freq Tx, Tx Hz, frecce, Rx Hz, Rapporto (piu' i parametri del modo)
  // 2) Auto Seq, risposta al CQ, Genera messaggi standard, Log QSO, Cancella, Ignorare
  // 3) CQ/73, BP, Menu'
  // a sinistra, sotto DX e Locatore: Az/km, Ricerca, Aggiungi. Niente piu' finestra «Altri comandi».
  {
    auto * more = new QWidget {qso};
    more->setObjectName ("nbmMoreBar");
    more->setAttribute (Qt::WA_StyledBackground);
    auto * moreV = new QVBoxLayout {more};
    moreV->setContentsMargins (0, 0, 0, 0);   // IC8TEM-Claude (4/12, layout 1.3.13): niente linea sopra, basta la spaziatura della scheda
    moreV->setSpacing (8);
    m_modeCheckboxRow = nullptr;

    // riga 1: i parametri del modo (pannello costruito in mainwindow.cpp) in fila
    if (auto * panel = findChild<QWidget *> ("modeParameterPanel"))
      {
        if (auto * pl = qobject_cast<QBoxLayout *> (panel->layout ()))
          {
            pl->setDirection (QBoxLayout::LeftToRight);
            pl->setSpacing (14);
            mk.modePanelLayout = pl;   // IC8TEM-Claude (4/12, layout 1.3.13): in colonna quando la scheda si stringe
            for (int i = 0; i < pl->count (); ++i)
              if (auto * sub = qobject_cast<QBoxLayout *> (pl->itemAt (i)->layout ()))
                sub->setDirection (QBoxLayout::LeftToRight);
          }
        if (auto * fp = findChild<QWidget *> ("modeParameterForm"))
          if (auto * g = qobject_cast<QGridLayout *> (fp->layout ()))
            {
              QList<QLayoutItem *> fi;
              while (g->count ()) fi << g->takeAt (0);
              int col = 0;
              for (auto * it : fi) g->addItem (it, 0, col++, 1, 1, Qt::AlignLeft | Qt::AlignVCenter);
              g->setHorizontalSpacing (12);
              g->setVerticalSpacing (6);
              mk.modeForm = g;   // voce 320: su due righe nella compattazione 4
            }
      }
    QList<QLayoutItem *> items;
    if (auto * g3 = ui->gridLayout_3)
      while (g3->count ()) items << g3->takeAt (0);
    auto * row1 = new QHBoxLayout;
    row1->setSpacing (12);
    // IC8TEM-Claude (11/12, voce 321, revisione dell'unione 1.10.0 con la voce 350 «Rientro CQ»): la riga «Tx CQ nnn /
    // Tx CQ» (horizontalLayout_11, dove la voce 350 mette «Rientro CQ») e quella SWL/Best S+P (horizontalLayout_15)
    // in un gruppo solo, che nella compattazione 4 va su una riga propria. Accese in MSK144 (setupMSK144): la riga 1
    // arrivava a circa 800 px e la scheda stretta scorreva di lato a 1024x768. In fila fra loro come prima.
    auto * cqGroup = new QHBoxLayout;
    cqGroup->setSpacing (12);
    mk.cqGroup = cqGroup;
    auto * row2 = new QHBoxLayout;
    row2->setSpacing (8);
    auto * row3 = new QHBoxLayout;
    row3->setSpacing (14);
    QLayoutItem * autoSeqItem = nullptr;
    for (auto * it : items)
      {
        auto * l = it->layout ();
        bool seq = false;
        if (l)
          {
            for (int i = 0; i < l->count (); ++i)
              if (l->itemAt (i)->layout () == ui->horizontalLayout_5) seq = true;
            if (auto * bl = qobject_cast<QBoxLayout *> (l)) bl->setDirection (QBoxLayout::LeftToRight);
            for (int i = 0; i < l->count (); ++i)
              if (auto * sub = qobject_cast<QBoxLayout *> (l->itemAt (i)->layout ())) sub->setDirection (QBoxLayout::LeftToRight);
          }
        if (seq && !autoSeqItem) autoSeqItem = it;
        else if (l && (l == ui->horizontalLayout_11 || l == ui->horizontalLayout_15))
          {
            if (row1->indexOf (cqGroup) < 0) row1->addLayout (cqGroup);
            cqGroup->addItem (it);
          }
        else row1->addItem (it);
      }
    if (row1->indexOf (cqGroup) < 0) row1->insertLayout (0, cqGroup);   // non dovrebbe succedere: resta vuoto
    row1->addStretch (1);
    auto * row1b = new QHBoxLayout;   // voce 321: vuota (e senza altezza) fuori dalla compattazione 4
    row1b->setSpacing (12);
    row1b->addStretch (1);
    if (auto * g3 = ui->gridLayout_3)
      {
        g3->addLayout (row1, 0, 0);
        g3->addLayout (row1b, 1, 0);
      }
    mk.cmdRow1 = row1;
    mk.cmdRow1b = row1b;

    if (autoSeqItem) row2->addItem (autoSeqItem);
    // IC8TEM-Claude (4/12, layout 1.3.13): Auto Seq sopra la risposta al CQ quando la scheda si stringe
    mk.seqLayout = autoSeqItem ? qobject_cast<QBoxLayout *> (autoSeqItem->layout ()) : nullptr;
    for (QWidget * w : std::initializer_list<QWidget *> {ui->genStdMsgsPushButton, ui->logQSOButton,
                                                        ui->EraseButton, ui->ignoreButton,
                                                        ui->ClrAvgButton, ui->sbEchoAvg})
      {
        detach (w);
        w->setParent (more);
        row2->addWidget (w);
        if (w == ui->genStdMsgsPushButton)
          {
            // IC8TEM-Claude (11/12, voce 148, IC8TEM: «una furbata potrebbe essere una finestra diversa dalle
            // impostazioni generali, con un bottone macro»): «Macro» accanto a «Genera messaggi std», acceso in
            // MSK144 (dove vivono i modi MS del display: FSK441, JTMS, ISCAT, JT6M, MSKMS); apre Strumenti › Macro MS
            auto * mb = new QPushButton {tr ("Macros"), more};
            mb->setObjectName (QStringLiteral ("nbmMsMacrosButton"));
            mb->setToolTip (tr ("Macros of the MS modes, as in MSHV (JTMS, FSK441, ISCAT, JT6M, MSKMS)"));
            connect (mb, &QPushButton::clicked, this, [this] {
                if (auto * a = findChild<QAction *> (QStringLiteral ("nbmActMsMacros"))) a->trigger ();
              });
            mb->setEnabled (m_mode == "MSK144");
            row2->addWidget (mb);
          }
      }
    row2->addStretch (1);
    {
      // Caccia W&P+ (bozzetto approvato 30/11): un pulsante accende/spegne tutto, ⚙ apre le opzioni
      m_nbmHunt.load (m_settings);
      nbm::installUserActivityWatch ();
      ui->txb2->installEventFilter (this);   // RR73 rapido (doppio clic su Tx2)
      m_nbmHuntBtn = new QPushButton {tr ("Hunt W&&P+"), more};
      m_nbmHuntBtn->setObjectName ("nbmHuntButton");
      m_nbmHuntBtn->setCheckable (true);
      m_nbmHuntBtn->setToolTip (tr ("Hunt W&P+ (from WSJT-Z): Pounce, priority queue, Auto Call Next, Auto CQ, Auto Answer. Off = NBMODES behaves as before"));
      auto led = [] (QColor const& c) {
          QPixmap pm {14, 14};
          pm.fill (Qt::transparent);
          QPainter p {&pm};
          p.setRenderHint (QPainter::Antialiasing);
          p.setPen (Qt::NoPen);
          p.setBrush (c);
          p.drawEllipse (QRectF {2.5, 2.5, 9, 9});
          return QIcon {pm};
        };
      auto restyle = [this, led] (bool on) {
          m_nbmHuntBtn->setIcon (led (on ? QColor {0x7C, 0xFC, 0x9A} : QColor {0xBB, 0xBB, 0xBB}));
          // IC8TEM-Claude (5/12, tema scuro): colori secondo il tema (bianco solo sui temi chiari)
          m_nbmHuntBtn->setStyleSheet (nbmHuntButtonCss (on, m_settings->value ("NBM/Theme", nbm::defaultThemeName ()).toString ()));
        };
      restyle (false);
      connect (m_nbmHuntBtn, &QPushButton::toggled, this, [this, restyle] (bool on) {
          restyle (on);
          if (on != m_nbmHuntOn) nbmHuntSet (on, on ? tr ("button") : tr ("button"));
        });
      m_nbmHuntBtn->setProperty ("nbmRow3", true);
      auto * gear = new QPushButton {QStringLiteral ("⚙"), more};
      gear->setToolTip (tr ("Hunt W&P+ options"));
      gear->setFixedWidth (gear->fontMetrics ().horizontalAdvance ("⚙") + 28);
      connect (gear, &QPushButton::clicked, this, [this] {
          if (!m_nbmHuntDlg)
            {
              m_nbmHuntDlg = new nbm::HuntDialog {&m_nbmHunt, this};
              connect (m_nbmHuntDlg.data (), &nbm::HuntDialog::changed, this, [this] {
                  m_nbmHunt.save (m_settings);
                  nbmHuntUpdate ();
                  nbmWaitPounceSync ();   // voce 133: la voce di menu «rispondi a tutti» segue la finestra
                });
            }
          m_nbmHuntDlg->show ();
          m_nbmHuntDlg->raise ();
        });
      gear->setObjectName ("nbmHuntGear");
    }

    // riga 3: CQ/73 e BP (dal riquadro della banda: la tendina della banda e «S» non servono,
    // le bande sono nella fascia in alto), Menu'
    for (QWidget * w : std::initializer_list<QWidget *> {ui->cbCQonly, ui->cbBypass})
      {
        detach (w);
        w->setParent (more);
        row3->addWidget (w);
      }
    if (auto * band = ui->band_controls_widget)
      {
        detach (band);
        band->setParent (more);
        band->hide ();
      }
    detach (ui->cbMenus);
    ui->cbMenus->setParent (more);
    row3->addWidget (ui->cbMenus);
    {
      // watchdog TX sulla finestra principale (richiesta del 30/11): minuti senza attivita' prima di
      // fermare la trasmissione, 0 = spento; e' lo stesso valore di Impostazioni › Generale
      row3->addSpacing (12);
      auto * wdl = label (tr ("Watchdog TX"), "nbmMuted", more);
      row3->addWidget (wdl);
      mk.wdLabel = wdl;   // voce 111
      auto * wd = new QSpinBox {more};
      wd->setObjectName ("nbmWatchdog");
      wd->setRange (0, 99);
      wd->setSuffix (tr (" min"));
      wd->setSpecialValueText (tr ("off"));
      wd->setValue (m_config.watchdog ());
      wd->setToolTip (tr ("TX watchdog: stops transmitting after this many minutes without operator activity (0 = off)"));
      connect (wd, QOverload<int>::of (&QSpinBox::valueChanged), this, [this] (int m) {
          m_config.set_watchdog (m);
          LOG_INFO ("Watchdog TX: " << m << " minuti");
        });
      row3->addWidget (wd);
      m_nbmWatchdogSpin = wd;
    }
    row3->addStretch (1);
    // IC8TEM-Claude (9/12, voce 99): Wait and Pounce (lo stesso del clic destro su Abilita TX) prima di Caccia W&P+
    row3->addWidget (nbmWaitPounceButton (more, QStringLiteral ("nbmNormalWp")));
    // Caccia W&P+ a destra, sotto la riga dei comandi (come nel bozzetto)
    if (m_nbmHuntBtn) row3->addWidget (m_nbmHuntBtn);
    if (auto * gear = more->findChild<QPushButton *> ("nbmHuntGear")) row3->addWidget (gear);
    // noise blanker di WSJT-X: NBMODES ha il suo NB2 nella colonna Decodifica
    if (auto * misc = detachLayout (ui->gridLayout_5, ui->verticalLayout_11)) misc->setParent (nullptr);
    detach (ui->sbNB);
    ui->sbNB->setParent (more);
    ui->sbNB->hide ();

    detach (ui->QSO_controls_widget);
    moreV->addWidget (ui->QSO_controls_widget);
    moreV->addLayout (row2);
    {
      // IC8TEM-Claude (11/12, voce 320): seconda riga dei comandi, vuota (e senza altezza) fuori dalla compattazione 4
      auto * row2b = new QHBoxLayout;
      row2b->setSpacing (8);
      row2b->addStretch (1);
      moreV->addLayout (row2b);
      mk.cmdRow2b = row2b;
    }
    m_nbmHuntStatus = new QLabel {more};
    m_nbmHuntStatus->setWordWrap (true);
    m_nbmHuntStatus->setTextFormat (Qt::RichText);
    m_nbmHuntStatus->setStyleSheet (nbmHuntStatusCss (m_settings->value ("NBM/Theme", nbm::defaultThemeName ()).toString ()));   // IC8TEM-Claude (5/12, tema scuro)
    m_nbmHuntStatus->hide ();
    moreV->addWidget (m_nbmHuntStatus);
    moreV->addLayout (row3);
    mk.cmdRow2 = row2;   // voce 95
    mk.cmdRow3 = row3;
    mk.cmdHome = moreV;   // IZ7NLJ (11/12): per rimettere la riga 3 al suo posto
    mk.cmdMore = more;
    // la larghezza vera delle righe dei comandi si sa solo quando Qt le ridimensiona: li' si ricontrolla l'unione (MSHV)
    more->installEventFilter (new NbmArrangeWatch {[this] {
        QTimer::singleShot (0, this, [this] {
            if (!m_nbmMock || !m_nbmMock->mshvView) return;
            auto& m = *m_nbmMock;
            nbmCheckCmdJoin (m.cmdMore, m.cmdHome, m.cmdRow2, m.cmdRow3, m_nbmHuntStatus, m.cmdJoinGap,
                             !m.compactView && !m.jtdxView && !m.msCard.side && !m.wspr && m.compact <= 2);
          });
      }, more});
    auto syncQso = [this] (int page) {ui->QSO_controls_widget->setVisible (page == 0);};
    connect (ui->controls_stack_widget, &QStackedWidget::currentChanged, this, syncQso);
    syncQso (ui->controls_stack_widget->currentIndex ());

    // a sinistra: Az/km con Ricerca e Aggiungi sulla stessa riga, sotto DX e Locatore
    if (auto * look = ui->lookup_control_layout)
      {
        ui->verticalLayout_110->removeWidget (ui->labAz);
        look->insertWidget (0, ui->labAz);
        look->insertStretch (1, 1);
      }
    // l'ora di WSJT-X: c'e' l'orologio in basso a destra
    detach (ui->labUTC);
    ui->labUTC->setParent (more);
    ui->labUTC->hide ();

    // IC8TEM-Claude (4/12, layout 1.3.13): i messaggi Tx1-Tx6 stanno ora a destra di frequenza e
    // orologio (riga nbmQsoInfoRow); i comandi vanno sotto, su tutta la larghezza della scheda
    {
      auto * col = new QVBoxLayout;
      col->setContentsMargins (0, 0, 0, 0);
      col->setSpacing (0);
      col->addWidget (more);
      col->addStretch (1);
      top->addLayout (col, 1);
      mk.cmdCol = col;
    }
  }
  {
    // barra di livello MS (al posto dello strumento di WSJT-X nei modi meteor scatter)
    mk.msBar = new MsLevelBar {qso};
    mk.msBar->hide ();
    // IC8TEM-Claude (7/12): 0 dB mobile, memorizzato per modo (MSK144, FSK441, ...)
    mk.msBar->zeroMoved = [this] (float z) {
        m_settings->setValue ("NBM/MsZeroRef/" + m_mode, z);
        LOG_INFO ("Barra MS: 0 dB spostato a " << z << " dB per " << m_mode.toStdString ());
      };
    volRow->addWidget (mk.msBar);
    volRow->addSpacing (14);
    // volume di ricezione (nuovo) e livello di trasmissione (cursore Pwr di WSJT-X), orizzontali
    // IC8TEM-Claude (8/12, IC8TEM: «correggi alla lettera»): etichetta, cursore e valore in un gruppo, cosi'
    // con i volumi in colonna (a destra di Tx1-Tx6, nbmSetCardCompact) ognuno resta su una riga sola
    auto * rxGrp = new QHBoxLayout;
    rxGrp->setSpacing (8);
    auto * rxLabel = label (tr ("Vol RX"), "nbmMuted", qso);
    // O4 (9/12): etichetta e valore uno sopra l'altro, a sinistra del cursore
    auto labelOver = [&mk] (QHBoxLayout * grp, QLabel * l, QLabel * v) {
        auto * col = new QVBoxLayout;
        col->setSpacing (0);
        mk.volLabelCols << QPointer<QBoxLayout> {col};   // IZ7NLJ (11/12): su una riga nella MSHV (nbmSetCardCompact)
        col->addWidget (l);
        col->addWidget (v);
        grp->addLayout (col);
      };
    volRow->addLayout (rxGrp);
    mk.rxGain = new QSlider {Qt::Horizontal, qso};
    mk.rxGain->setObjectName ("nbmRxGainSlider");   // IC8TEM-Claude (11/12, Decodium 231): livello RX automatico (mainwindow_decodium.cpp)
    mk.rxGain->setRange (-60, 20);   // O4 (9/12, IC8TEM): fino a -60 dB in tutti i modi
    mk.rxGain->setPageStep (3);
    mk.rxGain->setMinimumWidth (90);   // opzione 3 (3/12): larghezza minima usabile, lo slider non scende sotto
    mk.rxGain->setValue (m_settings->value ("NBM/RxGainDb", 0).toInt ());
    mk.rxGainValue = new NbmSliderValue {mk.rxGain, 1., 0, tr (" dB"), qso};
    mk.rxGainValue->setToolTip (tr ("Receive volume in dB: type a value or use the slider"));
    labelOver (rxGrp, rxLabel, mk.rxGainValue);
    auto applyGain = [this] (int db) {
        nbm::setRxGainDb (db);
        m_settings->setValue ("NBM/RxGainDb", db);
      };
    connect (mk.rxGain, &QSlider::valueChanged, this, applyGain);
    connect (mk.rxGain, &QSlider::sliderReleased, this, [this] {
        LOG_INFO ("Volume RX: " << m_nbmMock->rxGain->value () << " dB");
      });
    applyGain (mk.rxGain->value ());
    rxGrp->addWidget (mk.rxGain);
    QLabel * agcLabel {nullptr};
    // AGC (ripiego): attenuazione RX in software 0…−80 dB, memorizzata per banda, quando l'AGC della
    // radio non si abbassa via CAT. Slider orizzontale accanto a Vol RX; ricaricato al cambio banda.
    {
      volRow->addSpacing (10);
      auto * agcGrp = new QHBoxLayout;
      agcGrp->setSpacing (8);
      agcLabel = label (tr ("AGC"), "nbmMuted", qso);
      volRow->addLayout (agcGrp);
      auto * atten = new QSlider {Qt::Horizontal, qso};
      atten->setRange (-80, 0);
      atten->setPageStep (10);
      atten->setMinimumWidth (80);   // opzione 3 (3/12): larghezza minima usabile
      atten->setToolTip (tr ("Software RX attenuation 0…−80 dB, stored per band: use it when the radio's AGC cannot be lowered over CAT"));
      auto * attenValue = new NbmSliderValue {atten, 1., 0, tr (" dB"), qso};   // O4 (9/12)
      attenValue->setToolTip (tr ("RX attenuation in dB: type a value or use the slider"));
      m_nbmRxAtten = atten;
      m_nbmRxAttenValue = attenValue;
      auto const band = m_config.bands ()->find (m_operatingFrequency.rx ());
      atten->setProperty ("nbmBand", band);
      {
        QSignalBlocker b {atten};
        atten->setValue (m_settings->value ("NBM/RxAttenDb/" + band, 0).toInt ());
      }
      nbm::setRxAttenDb (atten->value ());
      attenValue->refresh ();
      connect (atten, &QSlider::valueChanged, this, [this] (int db) {
          nbm::setRxAttenDb (db);
          m_settings->setValue ("NBM/RxAttenDb/" + m_nbmRxAtten->property ("nbmBand").toString (), db);
        });
      connect (atten, &QSlider::sliderReleased, this, [this] {
          LOG_INFO ("AGC (attenuazione RX software): " << m_nbmRxAtten->value () << " dB");
        });
      labelOver (agcGrp, agcLabel, attenValue);
      agcGrp->addWidget (atten);
    }

    detach (ui->label);
    detach (ui->outAttenuation);
    ui->label->setText (tr ("Vol TX"));
    ui->label->setObjectName ("nbmMuted");
    ui->outAttenuation->setOrientation (Qt::Horizontal);
    ui->outAttenuation->setMinimumWidth (90);   // opzione 3 (3/12): larghezza minima usabile
    ui->outAttenuation->setMinimumHeight (0);
    // O4 (9/12): valore dB di Vol TX sotto l'etichetta (outAttenuation e' in decimi di dB)
    auto * txValue = new NbmSliderValue {ui->outAttenuation, 10., 1, tr (" dB"), qso};
    txValue->setToolTip (tr ("TX attenuation in dB: type a value or use the slider"));
    volRow->addSpacing (10);
    // IC8TEM-Claude (4/12, layout 1.3.13): Vol TX in un gruppo proprio, che nelle schede strette
    // scende sulla seconda riga dei volumi (nbmSetCardCompact)
    auto * txGrp = new QHBoxLayout;
    txGrp->setSpacing (8);
    labelOver (txGrp, ui->label, txValue);
    txGrp->addWidget (ui->outAttenuation);
    // NBMODES-IC8TEM (voce 47; casella numerica tolta da O4): cursore Potenza (potenza RF via CAT), visibile solo se la radio la offre
    txGrp->addSpacing (6);
    nbm::addRfPowerControl (txGrp, qso, &m_config);
    volRow->addLayout (txGrp);
    mk.volTxGrp = txGrp;
    // in colonna i cursori partono tutti dalla stessa linea: etichette larghe quanto la piu' lunga
    {
      int lw = 0;
      for (QLabel * l : {rxLabel, agcLabel, ui->label}) if (l) lw = std::max (lw, l->sizeHint ().width ());
      for (QLabel * l : {rxLabel, agcLabel, ui->label}) if (l) l->setMinimumWidth (lw);
    }
    volRow->addStretch (1);
    Q_UNUSED (bigRow);
  }

  // i pulsanti rapidi dei modi di WSJT-X sono ora nella fascia Modo
  detach (ui->modeButtonsWidget);
  ui->modeButtonsWidget->hide ();

  ui->verticalLayout_6->removeWidget (ui->lower_panel_widget);
  ui->lower_panel_widget->hide ();
  ui->lower_panel_widget->setProperty ("nbmWantVisible", true);
  mk.qsoCard = qso;
  // IC8TEM-Claude (4/12, layout 1.3.13): variante bassa della scheda per le finestre poco alte (Win7
  // 1366x768, schermi in scala 125-150%): frequenza, orologio e periodo in una colonna, profilo/radio e
  // Nominativo DX/Locatore/Ricerca/Aggiungi nell'altra, affiancate (h >= 1); con h = 2 anche Tx1-Tx6 in
  // griglia 2x3 (lo decide nbmSetMainArrangement). Si spostano solo widget e sotto-layout dentro lo stesso
  // widget (nbmQsoInfo): nessun widget cambia genitore, segnali e nomi restano quelli di prima.
  mk.setTall = [this] (int h) {
      if (!m_nbmMock) return;
      auto& m = *m_nbmMock;
      if (!m.infoV || m.infoParts.isEmpty ()) return;
      h = std::max (0, std::min (2, h));
      if (h != m.tall)
        {
          // toglie ogni pezzo dal layout in cui sta (restano figli dello stesso widget: niente si nasconde)
          QBoxLayout * const homes[] {m.infoV, m.infoColA, m.infoColB, m.infoLabRow};
          for (auto const& p : m.infoParts)
            for (auto * l : homes)
              {
                if (!l) continue;
                int found = -1;
                for (int i = 0; i < l->count () && found < 0; ++i)
                  if ((p.first && l->itemAt (i)->widget () == p.first) || (p.second && l->itemAt (i)->layout () == p.second))
                    found = i;
                if (found < 0) continue;
                auto * it = l->takeAt (found);
                if (p.first) delete it;   // l'elemento del layout, non il widget
                else p.second->setParent (nullptr);
                break;
              }
          bool const isTwo = m.infoH && m.infoH->parent ();
          auto put = [] (QBoxLayout * l, QPair<QWidget *, QLayout *> const& p) {
              int const at = std::max (0, l->count () - 1);   // prima del riempitivo
              if (p.first) l->insertWidget (at, p.first);
              else l->insertLayout (at, p.second);
            };
          if (h >= 1)
            {
              if (!m.infoH)
                {
                  m.infoH = new QHBoxLayout;
                  m.infoH->setSpacing (18);
                  m.infoColA = new QVBoxLayout;
                  m.infoColA->setSpacing (5);
                  m.infoColB = new QVBoxLayout;
                  m.infoColB->setSpacing (5);
                  m.infoLabRow = new QHBoxLayout;   // h = 2: istanza e radio su una riga sola
                  m.infoLabRow->setSpacing (12);
                  m.infoLabRow->addStretch (1);
                  m.infoH->addLayout (m.infoColA);
                  m.infoH->addLayout (m.infoColB);
                  m.infoColA->addStretch (1);
                  m.infoColB->addLayout (m.infoLabRow);
                  m.infoColB->addStretch (1);
                }
              if (!isTwo) m.infoV->insertLayout (0, m.infoH);
              int const last = m.infoParts.size () - 1;   // Nominativo DX/Locatore/Ricerca/Aggiungi
              // IC8TEM-Claude (5/12, B2): la colonna A finisce con la barra del periodo (frequenza, riga TX
              // crossband se c'e', orologio, barra): prima era «i primi 3 pezzi» e la riga crossband
              // spostava la barra nella colonna del DX
              int colAEnd = 2;
              for (int i = 0; i < m.infoParts.size (); ++i)
                if (m.infoParts[i].first && m.infoParts[i].first->objectName () == QLatin1String {"nbmPeriodBar"})
                  colAEnd = i;
              for (int i = 0; i < m.infoParts.size (); ++i)
                put (i <= colAEnd ?static_cast<QBoxLayout *> (m.infoColA) : (h == 2 && i < last) ? static_cast<QBoxLayout *> (m.infoLabRow)
                     : static_cast<QBoxLayout *> (m.infoColB), m.infoParts[i]);
            }
          else
            {
              if (isTwo) detachLayout (m.infoV, m.infoH);
              for (int i = 0; i < m.infoParts.size (); ++i)
                if (m.infoParts[i].first) m.infoV->insertWidget (i, m.infoParts[i].first);
                else m.infoV->insertLayout (i, m.infoParts[i].second);
            }
          m.tall = h;
        }
      // margini e spaziature un po' piu' stretti nelle varianti basse (circa 35 px in meno)
      bool const two = h >= 1;
      int const sp = two ? 6 : 10;
      QMargins const mg = two ? QMargins {10, 6, 10, 6} : QMargins {14, 12, 14, 10};
      if (m.qsoV && m.qsoV->contentsMargins () != mg) m.qsoV->setContentsMargins (mg);
      for (auto * l : {static_cast<QBoxLayout *> (m.qsoV), static_cast<QBoxLayout *> (m.upperV), static_cast<QBoxLayout *> (m.bottomV)})
        if (l && l->spacing () != sp) l->setSpacing (sp);
      if (auto * more = m.qsoCard ? m.qsoCard->findChild<QWidget *> (QStringLiteral ("nbmMoreBar")) : nullptr)
        if (auto * ml = more->layout ())
          if (ml->spacing () != (two ? 4 : 8)) ml->setSpacing (two ? 4 : 8);
      // h = 2: pulsanti grandi un po' piu' bassi (foglio di stile, proprieta' nbmLow)
      bool const low = h == 2;
      if (m.qsoCard)
        {
          bool changedLow = false;
          for (auto * b : m.qsoCard->findChildren<QAbstractButton *> ())
            if ((b->property ("nbmBig").toBool () || b->objectName () == QLatin1String ("nbmTuneMenu"))
                && b->property ("nbmLow").toBool () != low)
              {
                b->setProperty ("nbmLow", low);
                b->style ()->unpolish (b);
                b->style ()->polish (b);
                b->updateGeometry ();
                changedLow = true;
              }
          if (changedLow)
            if (auto * arrow = m.qsoCard->findChild<QToolButton *> (QStringLiteral ("nbmTuneMenu")))
              arrow->setMinimumHeight (ui->tuneButton->sizeHint ().height ());
          m.qsoCard->updateGeometry ();
        }
    };
  // colonna piu' stretta di ogni combinazione: la parte alta scorre (anche di lato) e la riga dei
  // pulsanti grandi e dei volumi scorre di lato (NbmHScroll); qui basta ricalcolare le misure
  mk.setOverflow = [this] (bool on) {
      if (!m_nbmMock) return;
      auto& m = *m_nbmMock;
      m.overflow = on;
      if (auto * hs = dynamic_cast<NbmHScroll *> (m.bottomScroll.data ())) hs->setReserveBar (on);
      for (QWidget * w : {static_cast<QWidget *> (m.qsoScroll.data ()), static_cast<QWidget *> (m.bottomScroll.data ())})
        if (w) w->updateGeometry ();
    };
  qso->setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Maximum);   // bozzetto: pulsanti subito sotto DX Call
  ui->controls_stack_widget->setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Maximum);
  {
    // la pila delle pagine (messaggi, Fox, JTTY, WSPR, Echo) prende l'altezza della sola pagina mostrata
    auto * stack = ui->controls_stack_widget;
    auto fit = [stack] (int cur) {
        for (int i = 0; i < stack->count (); ++i)
          stack->widget (i)->setSizePolicy (i == cur ? QSizePolicy {QSizePolicy::Preferred, QSizePolicy::Maximum}
                                                     : QSizePolicy {QSizePolicy::Ignored, QSizePolicy::Ignored});
        stack->adjustSize ();
      };
    connect (stack, &QStackedWidget::currentChanged, this, fit);
    fit (stack->currentIndex ());
  }
  {
    // idem per le pagine Messaggi / Coda Fox / Salti di banda
    auto * tabs = ui->tabWidget;
    auto fit = [tabs] (int cur) {
        for (int i = 0; i < tabs->count (); ++i)
          tabs->widget (i)->setSizePolicy (i == cur ? QSizePolicy {QSizePolicy::Preferred, QSizePolicy::Maximum}
                                                    : QSizePolicy {QSizePolicy::Ignored, QSizePolicy::Ignored});
      };
    connect (tabs, &QTabWidget::currentChanged, this, fit);
    fit (tabs->currentIndex ());
    tabs->setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Maximum);
    // bozzetto: la griglia Tx1-Tx6 e' alta tre righe, i pulsanti grandi stanno subito sotto
    // IC8TEM-Claude (4/12, layout banda a tutta altezza): sei righe quando Tx1-Tx6 sono in colonna;
    // le altre pagine (Coda Fox, Salti di banda) non vanno in colonna: si ricontrolla la disposizione
    auto cap = [this] (int) {
        nbmCapTxTabs (ui->tabWidget, ui->tx1, ui->txb1, m_nbmMock && m_nbmMock->txColumn);
        nbmFitMainArrangementSoon ();
      };
    connect (tabs, &QTabWidget::currentChanged, this, cap);
    cap (tabs->currentIndex ());
    connect (ui->controls_stack_widget, &QStackedWidget::currentChanged, this, [this] (int) {nbmFitMainArrangementSoon ();});
  }
  // IC8TEM-Claude (4/12, layout banda a tutta altezza): la scheda nasce qui (disposizione classica);
  // alla prima misura della finestra nbmFitMainArrangement la porta sotto la Frequenza RX se c'e' posto
  leftLayout->addWidget (qso, 0);
  bodySplit->addWidget (left);   // IC8TEM-Claude (5/12, colonna destra): prima bodyLayout->addWidget (left, 3)
  bodySplit->setStretchFactor (0, 1);   // la parte principale prende le variazioni della finestra
  bodyLayout->addWidget (bodySplit, 1);

  // ---------------------------------------------------------------- colonna destra
  auto * aside = new QWidget {body};
  mk.aside = aside;
  // IC8TEM-Claude (5/12, colonna destra): 260 come dopo un passaggio da WSPR (nbmRefreshWspr), non 310: il
  // minimo vero lo da' il contenuto (caselle di Decodifica, ~290 px), cosi' la maniglia stringe fin li'
  aside->setMinimumWidth (260);
  // IC8TEM-Claude (5/12, colonna destra): fino a 640 px se l'operatore la allarga con la maniglia
  // (in automatico resta al massimo 400 px, NbmBodySplitter)
  aside->setMaximumWidth (640);
  auto * asideLayout = new QVBoxLayout {aside};
  mk.asideLayout = asideLayout;
  asideLayout->setContentsMargins (0, 0, 0, 0);
  asideLayout->setSpacing (12);

  {
    auto * c = card (aside);
    auto * l = new QVBoxLayout {c};
    l->setContentsMargins (12, 12, 12, 12);
    l->setSpacing (8);
    auto * decodeHead = new QHBoxLayout;
    // IC8TEM-Claude (10/12, IK0NHT: «lascerei in quello di sx i filtri (e forse il menù lo puoi chiamare filtri)»,
    // «di label decodifica ce ne sono 4 ... decisamente troppi»): la scheda si chiama Filtri; NB2, recupero del drift,
    // AP storico e Profondita' erano doppioni di «Decodifica ▾» e del menu Decodifica. Restano qui in un contenitore
    // nascosto perche' sono loro a tenere l'impostazione: il menu e la tendina li comandano con findChild e toggle.
    // IC8TEM-Claude (11/12, IK0NHT: «la card decodifica che poi ha un bottone che si chiama decodifiche e' un qualcosa
    // che non funziona», IC8TEM: «propongo opzioni ascolto»): la scheda si chiama Opzioni ascolto e il bottone Decoder,
    // cosi' nessuno dei due si confonde con il pulsante grande «Decodifica» e con il menu «Decodifica». L'.ini non
    // tiene il titolo (solo NBM/Collapsed/decode): chi aggiorna non perde nulla.
    auto * decodeTitle = label (tr ("Receive options"), "nbmCardTitle", c);
    decodeHead->addWidget (decodeTitle);
    decodeHead->addStretch (1);
    l->addLayout (decodeHead);
    QCheckBox * nbBox {nullptr};
    QCheckBox * driftBox {nullptr};
    auto * dup = new QWidget {c};
    auto * dl = new QVBoxLayout {dup};
    dl->setContentsMargins (0, 0, 0, 0);
    dl->setSpacing (8);
    QCheckBox * apBox {nullptr};
    {
      // D4: noise blanker NB2 "con e senza" (FT8): un passaggio in piu' sull'audio senza impulsi
      auto * nb = new QCheckBox {tr ("Noise blanker NB2 (with and without)"), c};
      nb->setObjectName (QStringLiteral ("nbmNb2Box"));   // voce 99: anche nel menu (Decodifica)
      nb->setToolTip (tr ("FT8: after the normal decode, impulses (sparks, power lines, ignition) are blanked "
                          "in a copy of the audio and decoded again; only new messages are added."));
      nb->setChecked (m_settings->value ("NBM/NoiseBlanker", false).toBool ());
      connect (nb, &QCheckBox::toggled, this, [this] (bool on) {
          m_settings->setValue ("NBM/NoiseBlanker", on);
          LOG_INFO ("Noise blanker NB2: " << (on ? "acceso" : "spento"));
          nbmWriteDriftConfig ();
        });
      dl->addWidget (nb);
      nbBox = nb;
    }
    {
      // D2: recupero del drift (MadModem), dal 144 MHz in su, solo FT8
      // IC8TEM-Claude (5/12, D2 drift ampio): il drift massimo si sceglie accanto alla casella (NBM/DriftMax,
      // Hz/s) e arriva al decoder in nbm_drift.cfg al posto del 2 fisso; con ±2 tutto resta come prima
      auto * driftRow = new QHBoxLayout;
      driftRow->setSpacing (6);
      auto * drift = new QCheckBox {tr ("Drift recovery (from 144 MHz)"), c};
      drift->setObjectName (QStringLiteral ("nbmDriftBox"));   // voce 99: anche nel menu (Decodifica)
      auto * driftMax = new QComboBox {c};
      driftMax->setObjectName ("nbmDriftMax");
      driftMax->setSizeAdjustPolicy (QComboBox::AdjustToContents);
      for (int v : {2, 3, 4, 5, 6})
        driftMax->addItem (QStringLiteral ("±%1 Hz/s").arg (v), v);
      driftMax->setCurrentIndex (qMax (0, driftMax->findData (nbmDriftMax ())));
      driftMax->setToolTip (tr ("Largest drift searched, in Hz per second. ±2 was the old limit: a wider one "
                                "also recovers faster drifts and takes a little more time after each period."));
      auto driftTip = [this, drift] {
          drift->setToolTip (tr ("FT8, from 144 MHz up: when the DX (or, without a DX call, a signal near the RX frequency) "
                                 "is not decoded, NBMODES looks for a linear drift up to ±%1 Hz/s, corrects it and decodes again. "
                                 "Lines recovered this way end with \"d\". Method of MadModem by IZ6NNH.").arg (nbmDriftMax ()));
        };
      driftTip ();
      drift->setChecked (m_settings->value ("NBM/DriftRecovery", false).toBool ());
      driftMax->setEnabled (drift->isChecked ());
      connect (drift, &QCheckBox::toggled, this, [this, driftMax] (bool on) {
          m_settings->setValue ("NBM/DriftRecovery", on);
          LOG_INFO ("Recupero del drift FT8: " << (on ? "acceso" : "spento"));
          driftMax->setEnabled (on);
          nbmWriteDriftConfig ();
        });
      connect (driftMax, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this, driftMax, driftTip] (int) {
          int const v = driftMax->currentData ().toInt ();
          if (v == nbmDriftMax ()) return;
          m_settings->setValue ("NBM/DriftMax", v);
          LOG_INFO ("Recupero del drift FT8: drift massimo " << v << " Hz/s (in piu' o in meno)");
          driftTip ();
          nbmWriteDriftConfig ();
        });
      driftRow->addWidget (drift);
      driftRow->addWidget (driftMax);
      driftRow->addStretch (1);
      dl->addLayout (driftRow);
      driftBox = drift;
    }
    {
      // D4: AP storico = decodifica "hint" di JTDX con i nominativi gia' sentiti (ft8md)
      auto * ap = new QCheckBox {tr ("AP history"), c};
      ap->setObjectName (QStringLiteral ("nbmApHistoryBox"));   // voce 99: anche nel menu (Decodifica)
      ap->setToolTip (tr ("FT8: a priori decoding with the callsigns already heard (JTDX hint decoding)."));
      ap->setChecked (m_settings->value ("NBM/ApHistory", true).toBool ());
      m_hint = ap->isChecked ();
      connect (ap, &QCheckBox::toggled, this, [this] (bool on) {
          m_settings->setValue ("NBM/ApHistory", on);
          m_hint = on;
          LOG_INFO ("AP storico: " << (on ? "acceso" : "spento"));
        });
      dl->addWidget (ap);
      apBox = ap;
    }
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
    dl->addLayout (row);
    l->addWidget (dup);
    dup->hide ();
    {
      // G4 popup 13: casella «Filtri» sulla finestra principale + finestra dei filtri
      nbmLoadFilter ();
      auto * frow = new QHBoxLayout;
      auto * fbox = new QCheckBox {tr ("Filters on"), c};   // 10/12 IK0NHT: la scheda ora si chiama Filtri
      fbox->setObjectName (QStringLiteral ("nbmFiltersOnBox"));   // voce 99: anche nel menu (Strumenti)
      m_nbmFilterBox = fbox;   // #2: per spegnerlo dal tabellone Activity
      fbox->setToolTip (tr ("DXCC, grid and continent filters on Band activity (filtered lines stay in ALL.TXT)"));
      fbox->setChecked (m_nbmFilter.enabled);
      connect (fbox, &QCheckBox::toggled, this, [this] (bool on) {
          m_settings->setValue ("NBM/Filter/On", on);
          m_nbmFilter.enabled = on;
          LOG_INFO ("Filtri decodifiche: " << (on ? "accesi" : "spenti") << " (continenti " << (QStringList {m_nbmFilter.continents.begin (), m_nbmFilter.continents.end ()}).join (' ').toStdString () << ", solo nuovi " << (m_nbmFilter.onlyNew ? "si'" : "no") << ", solo LoTW " << (m_nbmHideNonLotw && m_nbmHideNonLotw->isChecked () ? "si'" : "no") << ")");
        });
      auto * fbtn = new QPushButton {tr ("Filters…"), c};
      fbtn->setToolTip (tr ("Hide, ignore or highlight stations by continent, worked status and lists"));
      connect (fbtn, &QPushButton::clicked, this, [this] {nbmFilterDialog ();});
      frow->addWidget (fbox, 1);
      frow->addWidget (fbtn);
      l->addLayout (frow);
      if (m_nbmHideNonLotw)
        {
          // filtro «solo stazioni LoTW» a portata di mano (era solo nel menu Vista)
          auto * lotw = new QCheckBox {tr ("Only LoTW stations"), c};
          lotw->setToolTip (m_nbmHideNonLotw->toolTip ());
          lotw->setChecked (m_nbmHideNonLotw->isChecked ());
          connect (lotw, &QCheckBox::toggled, m_nbmHideNonLotw, &QAction::setChecked);
          connect (m_nbmHideNonLotw, &QAction::toggled, lotw, [lotw] (bool on) {QSignalBlocker b {lotw}; lotw->setChecked (on);});
          l->addWidget (lotw);
        }
      {
        // «Nascondi gia' lavorati» a portata di mano (30/11): stessa voce dei Filtri (gia' lavorati sulla banda)
        auto * b4 = new QCheckBox {tr ("Hide worked before"), c};
        b4->setToolTip (tr ("Hides stations already worked on this band (same option as in the Filters window)."));
        b4->setChecked (ui->actionHideB4->isChecked ());
        connect (b4, &QCheckBox::toggled, this, [this] (bool on) {if (ui->actionHideB4->isChecked () != on) ui->actionHideB4->trigger ();});
        connect (ui->actionHideB4, &QAction::toggled, b4, [b4] (bool on) {QSignalBlocker b {b4}; b4->setChecked (on);});
        connect (ui->actionHideB4, &QAction::toggled, this, [this] (bool on) {m_settings->setValue ("NBM/HideWorked", on);});
        l->addWidget (b4);
        // 1.1.0 (2/12 08:39): «gia' lavorato» per gruppi di bande: HF 1,8-28 MHz e VHF-up da 50 MHz in su
        auto * grp = new QCheckBox {tr ("Worked = whole band group (HF / VHF-up)"), c};
        grp->setObjectName (QStringLiteral ("nbmWorkedByGroupBox"));   // la ritrovano il menu di Filtri e la finestra Filtri
        grp->setToolTip (tr ("A station worked on any HF band (1.8-28 MHz) counts as worked on all HF bands; the same for "
                             "50 MHz and up. Used by Hide/Ignore worked before and by the new-call colours. From 50 MHz up a station that is a "
                             "new DXCC or a new locator on this band is never counted as worked. 8 m (40 MHz) stays band by band."));
        bool const byGroup = m_settings->value ("NBM/WorkedByGroup", false).toBool ();
        LogBook::setCallWorkedByGroup (byGroup);
        grp->setChecked (byGroup);
        connect (grp, &QCheckBox::toggled, this, [this] (bool on) {
            LogBook::setCallWorkedByGroup (on);
            m_settings->setValue ("NBM/WorkedByGroup", on);
            LOG_INFO ("Gia' lavorati per gruppi di bande (HF / VHF-up): " << (on ? "acceso" : "spento"));
          });
        l->addWidget (grp);
      }
      {
        // finestra «Locatori e DXCC» (bozzetto Locatori approvato il 30/11)
        if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_GRID_DEMO"))
          QTimer::singleShot (18000, this, [this] {
              ui->dxCallEntry->setText ("KJ4KFJ");
              ui->dxGridEntry->setText ("EN74");
              nbmGridWindow ();
            });
        auto * gw = new QPushButton {tr ("Locators and DXCC…"), c};
        gw->setObjectName (QStringLiteral ("nbmAsideGrid"));
        gw->setToolTip (tr ("Map of the locators and DXCC entities heard and worked"));
        connect (gw, &QPushButton::clicked, this, [this] {nbmGridWindow ();});
        l->addWidget (gw, 0, Qt::AlignLeft);
        m_nbmMock->asideGrid = gw;   // voce 111
        m_nbmMock->asideGridHome = qobject_cast<QBoxLayout *> (l);
        m_nbmMock->asideGrid->setProperty ("nbmHomeAt", l->indexOf (gw));
        m_nbmWinMenu->addAction (nbmGridAction ());   // Accessori ▸ Finestre (voce 99: la stessa azione del menu ☰)
      }
      auto * act = new QAction {tr ("Filters: DXCC, grids, continents…"), this};
      act->setObjectName (QStringLiteral ("nbmActFilters"));   // IC8TEM-Claude (5/12, menu ad albero)
      connect (act, &QAction::triggered, this, [this] {nbmFilterDialog ();});
      ui->menuTools->addAction (act);
      if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_FILTER_DEMO"))
        QTimer::singleShot (5000, this, [this] {nbmFilterDialog ();});
      if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_SETTINGS_DEMO"))
        {
          QTimer::singleShot (5000, this, [this] {on_actionSettings_triggered ();});
          QTimer::singleShot (9000, this, [] {
              for (auto * w : QApplication::topLevelWidgets ())
                if (auto * t = w->findChild<QTabWidget *> ("configuration_tabs"))
                  t->setCurrentIndex (qEnvironmentVariableIntValue ("NBM_SETTINGS_DEMO"));
            });
          if (qEnvironmentVariableIsSet ("NBM_SETTINGS_GRAB"))
            QTimer::singleShot (11000, this, [] {
                for (auto * w : QApplication::topLevelWidgets ())
                  if (auto * t = w->findChild<QTabWidget *> ("configuration_tabs"))
                    if (auto * d = qobject_cast<QDialog *> (t->window ()))
                      {
                        if (qEnvironmentVariableIsSet ("NBM_SETTINGS_W"))
                          d->resize (qEnvironmentVariableIntValue ("NBM_SETTINGS_W"), qEnvironmentVariableIntValue ("NBM_SETTINGS_H"));
                        QTimer::singleShot (800, d, [d] {
                            d->grab ().save (qEnvironmentVariable ("NBM_SETTINGS_GRAB"));
                            if (qEnvironmentVariableIsSet ("NBM_SETTINGS_DEBUG"))
                              for (auto * c : d->findChildren<QWidget *> ())
                                if (c->isVisible () && c->minimumSizeHint ().width () > 500)
                                  LOG_INFO ("LARGHEZZA " << c->metaObject ()->className () << " " << c->objectName ().toStdString ()
                                            << " min " << c->minimumSizeHint ().width () << " minW " << c->minimumWidth ());
                          });
                        return;
                      }
              });
        }
    }
    {
      // G4 popup 12: opzioni di decodifica a tendina, dalla piu' leggera alla piu' pesante,
      // con il carico CPU di ognuna (bozzetto Popup approvato il 29/11)
      auto * btn = new QToolButton {c};
      // 11/12 IC8TEM: niente «▾» nel testo, la freccia la mette gia' Qt (InstantPopup): prima se ne vedevano due
      btn->setText (tr ("Decoders"));
      btn->setToolTip (tr ("Decoders in use and their CPU load; choose which ones to run"));
      btn->setPopupMode (QToolButton::InstantPopup);
      btn->setToolButtonStyle (Qt::ToolButtonTextOnly);
      auto * menu = new QMenu {btn};
      btn->setMenu (menu);
      decodeHead->addWidget (btn);
      auto addRow = [menu] (QString const& name, QString const& note, int load, bool checkable,
                            std::function<bool ()> state, std::function<void ()> toggle,
                            QString const& off = {}) {
          auto * w = new QWidget {menu};
          auto * h = new QHBoxLayout {w};
          h->setContentsMargins (10, 3, 10, 3);
          auto * box = new QLabel {w};
          box->setFixedWidth (18);
          auto * v = new QVBoxLayout;
          v->setSpacing (0);
          auto * n = new QLabel {name, w};
          n->setStyleSheet ("font-weight: 600;");
          auto * d = new QLabel {note, w};
          d->setObjectName ("nbmMuted");
          {
            QFont f = d->font ();
            f.setPointSizeF (f.pointSizeF () * 0.85);
            d->setFont (f);
          }
          v->addWidget (n);
          v->addWidget (d);
          auto * bar = new QLabel {QString (load, QChar (0x25AE)) + QString (4 - load, QChar (0x25AF)), w};
          bar->setToolTip (QObject::tr ("CPU load"));
          h->addWidget (box);
          h->addLayout (v, 1);
          h->addSpacing (16);
          h->addWidget (bar);
          auto * act = new QWidgetAction {menu};
          act->setDefaultWidget (w);
          menu->addAction (act);
          auto refresh = [box, state, checkable] {box->setText (state () ? QString {QChar (0x2713)} : (checkable ? QString {QChar (0x2610)} : QString {}));};
          refresh ();
          QObject::connect (menu, &QMenu::aboutToShow, w, refresh);
          if (!off.isEmpty ())
            {
              w->setEnabled (false);
              w->setToolTip (off);
              if (checkable) w->setStyleSheet ("QLabel {color: #9aa0a6;}");
            }
          else if (toggle)
            QObject::connect (act, &QAction::triggered, w, [toggle, refresh] {toggle (); refresh ();});
        };
      auto * head = new QLabel {tr ("Depth (only one)"), menu};
      head->setContentsMargins (10, 4, 10, 2);
      head->setObjectName ("nbmMuted");
      auto * ha = new QWidgetAction {menu};
      ha->setDefaultWidget (head);
      menu->addAction (ha);
      auto depthRow = [&addRow] (QString const& name, QString const& note, int load, QAction * a) {
          addRow (name, note, load, true, [a] {return a->isChecked ();}, [a] {if (!a->isChecked ()) a->trigger ();});
        };
      depthRow ("Fast", tr ("quick decode"), 1, ui->actionQuickDecode);
      depthRow ("Normal", {}, 1, ui->actionMediumDecode);
      depthRow ("Deep", tr ("more passes and AP"), 2, ui->actionDeepestDecode);
      menu->addSeparator ();
      auto boxRow = [&addRow] (QString const& name, QString const& note, int load, QCheckBox * b) {
          addRow (name, note, load, true, [b] {return b->isChecked ();}, [b] {b->toggle ();});
        };
      auto * rf = ui->actionReduce_false_decodes;
      addRow (tr ("False decode filter"), tr ("JTDX rules: discarded ones marked in ALL.TXT"), 1, true,
              [rf] {return rf->isChecked ();}, [rf] {rf->trigger ();});
      boxRow (tr ("AP history"), tr ("callsigns heard recently"), 2, apBox);
      QString const later {tr ("coming in the next versions")};
      // D4: il decoder SD (ft8s/ft8sd di JTDX, lo stesso che MSHV ha portato in C++) e' gia' nel decoder
      // multithread ft8var: gira da solo nel QSO col DX (messaggio atteso), come superldpc e' sempre acceso
      addRow (tr ("SD decoder (MSHV)"), tr ("FT8, in the QSO with the DX · always on"), 2, false,
              [] {return true;}, {}, tr ("always on"));
      addRow (tr ("superldpc + OSD (Decodium)"), tr ("FT8/FT4/FT2, OSD order 0–3 · always on"), 3, false,
              [] {return true;}, {}, tr ("always on"));
      boxRow (tr ("Double noise blanker"), tr ("decode with and without NB, then merge"), 3, nbBox);
      boxRow (tr ("Drift recovery (MadModem)"), {}, 3, driftBox);
      // IC8TEM-Claude (5/12, D2 drift ampio): la riga riporta il drift massimo scelto, aggiornata a ogni apertura
      if (auto * wa = qobject_cast<QWidgetAction *> (menu->actions ().value (menu->actions ().size () - 1)))
        if (auto * note = wa->defaultWidget ()->findChild<QLabel *> ("nbmMuted"))
          {
            auto noteText = [this, note] {
                note->setText (tr ("from 144 MHz up · max ±%1 Hz/s · quadratic dechirp").arg (nbmDriftMax ()));
              };
            noteText ();
            QObject::connect (menu, &QMenu::aboutToShow, note, noteText);
          }
      addRow (tr ("Multiple FTOL Q65"), tr ("narrow windows: 4 (1–8)"), 4, true, [] {return false;}, {}, later);
      // G4 popup 7: doppio ascolto SDR + radio sulla stessa frequenza (S, R, S+R)
      addRow (tr ("Dual listening SDR + radio"), tr ("doubles the load"), 4, true,
              [this] {return m_settings->value ("NBM/Sdr/SameFreq", false).toBool ();},
              [this] {
                  bool const on = !m_settings->value ("NBM/Sdr/SameFreq", false).toBool ();
                  auto const backend = m_settings->value ("NBM/Sdr/Backend", "file").toString ();
                  if (on && backend == "file" && m_settings->value ("NBM/Sdr/Device").toString ().isEmpty ())
                    {
                      QTimer::singleShot (0, this, [this] {nbmSdrDialog ();});   // prima si sceglie l'SDR
                      return;
                    }
                  m_settings->setValue ("NBM/Sdr/SameFreq", on);
                  LOG_INFO ("Menu Decodifica: doppio ascolto SDR + radio " << (on ? "acceso" : "spento"));
                  nbmApplySdrConfig (true);
                });
      menu->addSeparator ();
      auto * foot = new QLabel {tr ("✓ on · ☐ off · ▮ CPU load: lightest at the top, heaviest at the bottom"), menu};
      foot->setContentsMargins (10, 2, 10, 4);
      foot->setObjectName ("nbmMuted");
      foot->setStyleSheet ("font-size: 9pt;");
      auto * fa = new QWidgetAction {menu};
      fa->setDefaultWidget (foot);
      menu->addAction (fa);
      if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_DECODE_MENU_DEMO"))
        QTimer::singleShot (5000, btn, [btn] {btn->showMenu ();});
    }
    makeCardCollapsible (l, decodeTitle, m_settings, "decode");
    asideLayout->addWidget (c);    mk.normalAside << c;
  }
  {
    auto * c = card (aside);
    auto * l = new QVBoxLayout {c};
    l->setContentsMargins (12, 12, 12, 12);
    l->setSpacing (6);
    auto * head = new QHBoxLayout;
    // scheda «Code e liste» (1/12): Q65 Pile-up, coda degli Hound quando sei Fox, Multi Answer (rc6)
    mk.listsCard = c;
    mk.listsTitle = label (tr ("Q65 Pile-up"), "nbmCardTitle", c);
    head->addWidget (mk.listsTitle);
    head->addStretch (1);
    mk.q65Ftol = label ({}, "nbmMuted", c);
    head->addWidget (mk.q65Ftol);
    // pillola ⚙ (visibile con Multi Answer attivo): apre le opzioni Multi Answer dalla card
    m_nbmMaOptBtn = new QToolButton {c};
    m_nbmMaOptBtn->setText (QStringLiteral ("⚙"));
    m_nbmMaOptBtn->setCursor (Qt::PointingHandCursor);
    m_nbmMaOptBtn->setAutoRaise (true);
    m_nbmMaOptBtn->setToolTip (tr ("Multi Answer options"));
    m_nbmMaOptBtn->hide ();
    connect (m_nbmMaOptBtn, &QToolButton::clicked, this, [this] {
        auto * d = new nbm::MultiAnswerDialog {&m_nbmMa, this};
        d->setAttribute (Qt::WA_DeleteOnClose);
        connect (d, &nbm::MultiAnswerDialog::changed, this, [this] {m_nbmMa.save (m_settings); nbmMaRefresh ();});
        d->show ();
      });
    head->addWidget (m_nbmMaOptBtn);
    l->addLayout (head);
    auto * cols = label (tr ("#  Freq  Call    Loc   El  Age"), "nbmMuted", c);
    cols->setObjectName ("nbmPileupCols");
    cols->setFont (QFont {"Courier New", font ().pointSize ()});
    l->addWidget (cols);
    // Fox: chi chiama (coda) e chi e' in QSO, come le liste di WSJT-X in modalita' Fox
    mk.foxList = new QListWidget {c};
    {
      QFont mono {"Courier New", font ().pointSize ()};
      mono.setStyleHint (QFont::Monospace);
      mk.foxList->setFont (mono);
    }
    mk.foxList->setFrameShape (QFrame::NoFrame);
    mk.foxList->setMaximumHeight (160);
    mk.foxList->setToolTip (tr ("Fox: stations in QSO (▶) and Hounds in the queue, in order"));
    mk.foxList->hide ();
    l->addWidget (mk.foxList);
    // Multi Answer (bozzetto M4 approvato il 1/12): stato, slot in uso e coda di chi mi chiama
    m_nbmMaStatus = new QLabel {c};
    m_nbmMaStatus->setWordWrap (true);
    m_nbmMaStatus->setTextFormat (Qt::RichText);
    m_nbmMaStatus->setObjectName ("nbmMuted");
    m_nbmMaStatus->hide ();
    l->addWidget (m_nbmMaStatus);
    m_nbmMaList = new QListWidget {c};
    {
      QFont mono {"Courier New", font ().pointSize ()};
      mono.setStyleHint (QFont::Monospace);
      m_nbmMaList->setFont (mono);
    }
    m_nbmMaList->setFrameShape (QFrame::NoFrame);
    m_nbmMaList->setMaximumHeight (170);
    m_nbmMaList->setToolTip (tr ("Multi Answer: ▶ station in QSO, then the queue of who calls me (order chosen in the options). Double click: answer now · Ctrl+click: remove · right click: close slot, remove from the queue"));
    m_nbmMaList->hide ();
    // IC8TEM-Claude (4/12, IC8TEM: «col tasto destro cancellare le stazioni che non voglio piu' servire»):
    // stesso menu delle tacche del waterfall (slot: chiudi/ripeti/in coda; coda: rispondi ora/togli)
    m_nbmMaList->setContextMenuPolicy (Qt::CustomContextMenu);
    connect (m_nbmMaList, &QWidget::customContextMenuRequested, this, [this] (QPoint const& pos) {
        auto * it = m_nbmMaList->itemAt (pos);
        if (!it) return;
        m_nbmMaList->setCurrentItem (it);
        auto const key = it->data (Qt::UserRole).toString ();
        if (!key.isEmpty ()) nbmMaMarkClicked (key, true, m_nbmMaList->viewport ()->mapToGlobal (pos));
      });
    // riga della coda dalla chiave (le righe degli slot MAP sono piu' d'una)
    auto queueRow = [this] (QListWidgetItem * it) {
        auto const key = it->data (Qt::UserRole).toString ();
        if (!key.startsWith (QLatin1String ("queue:"))) return -1;
        auto const call = key.mid (6);
        for (int i = 0; i < m_nbmMaQueue.size (); ++i) if (m_nbmMaQueue[i].call == call) return i;
        return -1;
      };
    connect (m_nbmMaList, &QListWidget::itemDoubleClicked, this, [this, queueRow] (QListWidgetItem * it) {
        int const row = queueRow (it);
        if (row < 0) return;
        // 6/12 (revisione): come «rispondi subito» dalla tacca: con gli slot in cima alla coda, in seriale Tx1 se
        // cliccato e non mi chiamava (prima con gli slot la stazione spariva)
        nbmMaAnswerNow (row, QStringLiteral ("doppio clic"));
      });
    connect (m_nbmMaList, &QListWidget::itemClicked, this, [this, queueRow] (QListWidgetItem * it) {
        if (!(QGuiApplication::keyboardModifiers () & Qt::ControlModifier)) return;
        int const row = queueRow (it);
        if (row < 0) return;
        LOG_INFO ("MULTI ANSWER tolto dalla coda " << m_nbmMaQueue[row].call.toStdString ());
        m_nbmMaIgnored.insert (Radio::base_callsign (m_nbmMaQueue[row].call));   // 4/12: se richiama non rientra
        m_nbmMaQueue.removeAt (row);
        nbmMaRefresh ();
      });
    l->addWidget (m_nbmMaList);
    // D3: chiamanti del Pile-up Q65 (elenco tsil.3q di WSJT-X, come la finestra di MSHV-IC8TEM):
    // clic = rispondi con Tx3, Ctrl+clic = togli dall'elenco
    mk.pileupList = new QListWidget {c};
    mk.pileupList->setObjectName ("nbmPileupList");
    {
      QFont mono {"Courier New", font ().pointSize ()};
      mono.setStyleHint (QFont::Monospace);
      mk.pileupList->setFont (mono);
    }
    mk.pileupList->setFrameShape (QFrame::NoFrame);
    mk.pileupList->setMaximumHeight (130);
    mk.pileupList->setToolTip (tr ("Click: answer with Tx3 (R + locator) · Ctrl+click: remove from the list · # = has copied you"));
    connect (mk.pileupList, &QListWidget::itemClicked, this, [this] (QListWidgetItem * it) {
        int const row = m_nbmMock->pileupList->row (it) + 1;
        bool const ctrl = QGuiApplication::keyboardModifiers () & Qt::ControlModifier;
        callSandP2 (ctrl ? -row : row);
      });
    mk.pileupList->hide ();
    l->addWidget (mk.pileupList);
    mk.pileupNote = label (tr ("Lists: Q65 Pile-up (Decode menu), Multi Answer (Accessories › FT8/FT4) · Hound queue when you are Fox"), "nbmSoonNote", c);
    mk.pileupNote->setWordWrap (true);
    l->addWidget (mk.pileupNote);
    makeCardCollapsible (l, mk.listsTitle, m_settings, "lists");
    asideLayout->addWidget (c);    mk.normalAside << c;
  }
  {
    auto * c = card (aside);
    auto * l = new QVBoxLayout {c};
    l->setContentsMargins (12, 12, 12, 12);
    l->setSpacing (6);
    // Stato compatto, in cima alla colonna (richiesta 1/12): due colonne, carattere piu' piccolo
    mk.statusCard = c;
    l->setContentsMargins (12, 8, 12, 8);
    l->setSpacing (2);
    auto * statusTitle = label (tr ("Status"), "nbmCardTitle", c);
    l->addWidget (statusTitle);
    mk.statusCat = new QLabel {c};
    mk.statusTx = new QLabel {c};
    mk.statusRig = new QLabel {c};
    mk.statusOp = new QLabel {c};
    mk.statusNet = new QLabel {c};
    mk.statusDoppler = new QLabel {c};
    mk.statusAudio = new QLabel {c};
    mk.statusLast = new QLabel {c};
    mk.statusLast->setTextFormat (Qt::PlainText);
    mk.statusAudio->setText (QStringLiteral ("—"));   // finche' non arriva il primo livello
    mk.statusAudio->setTextFormat (Qt::RichText);
    mk.statusCat->setTextFormat (Qt::RichText);
    mk.statusAudio->setToolTip (tr ("Audio input level on the WSJT-X scale, averaged over a few seconds. "
                                    "Best on a quiet band: about 20-45 dB. Red: too low (weak signals lost) "
                                    "or too high (overload, decodes lost for everybody)."));
    mk.statusRig->setTextFormat (Qt::RichText);
    mk.statusOp->setTextFormat (Qt::RichText);
    mk.statusNet->setTextFormat (Qt::RichText);   // IC8TEM-Claude (7/12, voce 30): errori e «Riconnetti»
    connect (mk.statusNet, &QLabel::linkActivated, this, [this] (QString const& l) {
        if (l == QLatin1String ("reconnect")) nbmNetReconnect ();
      });
    // 4/12 (richiesta IC8TEM «piu' ordine»): una riga per voce, etichetta grigia a sinistra e
    // valore a destra, sempre nello stesso ordine; le righe senza dato (potenza/ROS senza CAT,
    // Doppler senza finestra Astro, ultimo TX vuoto) si nascondono invece di lasciare «—».
    auto * g = new QGridLayout;
    g->setHorizontalSpacing (10);
    g->setVerticalSpacing (2);
    QFont small = font ();
    small.setPointSizeF (small.pointSizeF () * 0.9);
    int row = 0;
    auto addRow = [&] (QString const& keyText, QLabel * value) -> QLabel * {
      auto * key = new QLabel {keyText, c};
      key->setObjectName ("nbmStatusKey");
      key->setFont (small);
      key->setStyleSheet ("color: gray");
      value->setWordWrap (true);
      value->setFont (small);
      g->addWidget (key, row, 0, Qt::AlignLeft | Qt::AlignTop);
      g->addWidget (value, row, 1, Qt::AlignTop);
      ++row;
      return key;
    };
    addRow (tr ("Radio"), mk.statusCat);
    addRow (tr ("TX"), mk.statusTx);
    mk.statusRigKey = addRow (tr ("Power"), mk.statusRig);
    addRow (tr ("Activity"), mk.statusOp);
    mk.statusLastKey = addRow (tr ("Last TX"), mk.statusLast);
    mk.statusDopplerKey = addRow (tr ("Doppler"), mk.statusDoppler);
    addRow (tr ("Network"), mk.statusNet);
    addRow (tr ("Audio"), mk.statusAudio);
    g->setColumnStretch (0, 0);
    g->setColumnStretch (1, 1);
    mk.statusRig->setVisible (false);
    mk.statusRigKey->setVisible (false);
    mk.statusLast->setVisible (false);
    mk.statusLastKey->setVisible (false);
    // IC8TEM-Claude (3/12): il corpo dello Stato va in un widget contenitore, NON in un layout
    // "nudo". makeCardCollapsible sposta nel pannello comprimibile le voci dopo il titolo, e Qt
    // non ri-genitora un sotto-layout che ha gia' un parent (addChildLayout lo rifiuta): con
    // l->addLayout(g) il contenitore restava vuoto -> clic sul titolo = cambia solo il triangolo
    // e non si apriva nulla (nessun dato Stato visibile). Con il widget contenitore il toggle
    // mostra/nasconde correttamente CAT, TX, potenza/SWR, PSK/LoTW, Doppler, audio.
    auto * statusBody = new QWidget {c};
    statusBody->setLayout (g);
    l->addWidget (statusBody);
    makeCardCollapsible (l, statusTitle, m_settings, "status");

    asideLayout->addWidget (c);    mk.normalAside << c;
  }
  // ordine della colonna (1/12): Stato in alto, poi Code e liste, poi Decodifica
  if (mk.statusCard && mk.listsCard)
    {
      asideLayout->removeWidget (mk.statusCard);
      asideLayout->removeWidget (mk.listsCard);
      asideLayout->insertWidget (0, mk.statusCard);
      asideLayout->insertWidget (1, mk.listsCard);
    }
  // ---- #1 FT8 Activity (mercoledi'): tabellone nello spazio in fondo alla colonna ----
  {
    auto * c = card (aside);
    auto * l = new QVBoxLayout {c};
    l->setContentsMargins (12, 8, 12, 8);
    l->setSpacing (4);
    auto * head = new QHBoxLayout;
    auto * ft8Title = label (tr ("FT8 Activity"), "nbmCardTitle", c);
    head->addWidget (ft8Title, 1);
    auto * reset = new QToolButton {c};
    reset->setText (tr ("Reset"));
    reset->setObjectName ("nbmPanelErase");
    reset->setAutoRaise (true);
    reset->setCursor (Qt::PointingHandCursor);
    reset->setToolTip (tr ("Clear the Activity scoreboard (QSOs and multipliers)"));
    connect (reset, &QToolButton::clicked, this, [this] {nbmActivityReset ();});
    head->addWidget (reset);
    l->addLayout (head);
    m_nbmActScore = new QLabel {c};
    {QFont bf = m_nbmActScore->font (); bf.setBold (true); m_nbmActScore->setFont (bf);}
    l->addWidget (m_nbmActScore);
    m_nbmActList = new QLabel {c};
    m_nbmActList->setWordWrap (true);
    {QFont sf = font (); sf.setPointSizeF (sf.pointSizeF () * 0.9); m_nbmActList->setFont (sf);}
    l->addWidget (m_nbmActList);
    auto * allbtn = new QPushButton {tr ("Show all stations"), c};
    allbtn->setToolTip (tr ("Turn off the LoTW-only, Filters and Hide-worked filters so every station shows and counts."));
    connect (allbtn, &QPushButton::clicked, this, [this] {nbmActivityFiltersOff ();});
    l->addWidget (allbtn);
    nbmActivityRefresh ();
    makeCardCollapsible (l, ft8Title, m_settings, "ft8activity");
    m_nbmActCard = c;                                   // #19
    // IC8TEM-Claude (10/12, voce 112): la scheda segue l'unico comando «FT8 Activity» (nbmSetFt8Activity,
    // nbmFt8ActivityAuto); parte nascosta, la accende l'avvio del comando poco piu' sotto
    m_nbmActActive = false;
    c->setVisible (false);                              // visibile solo quando l'Attivita' FT8 e' accesa
    asideLayout->addWidget (c);    mk.normalAside << c;
  }
  asideLayout->addStretch (1);
  {
    // IC8TEM-Claude (4/12, layout 1.3.13): colonna Stato/Code/Decodifica in un riquadro che scorre:
    // sugli schermi bassi (768 righe) le schede non si schiacciano piu' una sull'altra
    auto * asideScroll = new NbmVScroll {"nbmAsideScroll", 120, body};
    asideScroll->setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Preferred);
    asideScroll->setHorizontalScrollBarPolicy (Qt::ScrollBarAlwaysOff);
    asideScroll->setContent (aside);
    asideScroll->trackViewportWidth ();   // IC8TEM-Claude (5/12, colonna destra, dopo la revisione)
    asideScroll->setMaximumWidth (aside->maximumWidth () + asideScroll->barWidth ());
    mk.asideScroll = asideScroll;
    // IC8TEM-Claude (5/12, colonna destra): secondo pannello del divisore del corpo; larghezza automatica
    // come prima (400 px di contenuto al massimo), oppure quella scelta trascinando la maniglia
    bodySplit->addWidget (asideScroll);
    bodySplit->setStretchFactor (1, 0);
    bodySplit->setAutoRange (310 + asideScroll->barWidth (), 400 + asideScroll->barWidth ());
    bodySplit->setUserWidth (m_settings->value ("NBM/Layout/AsideWidth", 0).toInt ());
    if (bodySplit->userWidth () > 0)
      LOG_INFO ("Disposizione finestra: colonna Stato/Code/Decodifica scelta dall'operatore, " << bodySplit->userWidth () << " px");
    bodySplit->onUser = [this, bodySplit] (int user, int applied) {
        if (user > 0) m_settings->setValue ("NBM/Layout/AsideWidth", user);
        else m_settings->remove ("NBM/Layout/AsideWidth");
        LOG_INFO ("Disposizione finestra: colonna Stato/Code/Decodifica "
                  << (user > 0 ? "scelta trascinando la maniglia" : "di nuovo automatica (doppio clic)")
                  << ", larga " << applied << " px (minimo " << bodySplit->asideMin () << ", massimo "
                  << bodySplit->capNow () << "), parte principale " << bodySplit->sizes ().value (0) << " px");
      };
  }

  // ---------------------------------------------------------------- layout B: bande e modi a destra
  // IC8TEM-Claude (4/12, correzione): la striscia del 3/12 era un doppione ridotto (meno modi, niente
  // «Pulsanti dei modi», niente pulsanti VHF/UHF). Ora a destra si spostano le STESSE fasce Modo e
  // Banda di sopra, messe in colonna: stessi pulsanti, stesse scelte. Alternativi, mai entrambi.
  {
    // IC8TEM-Claude (4/12, «una unica colonna»): una pillola per riga; la colonna sta in un'area che
    // scorre con la rotellina se lo schermo è basso (senza barra, che ruberebbe larghezza)
    auto * pillScroll = new QScrollArea {body};
    pillScroll->setObjectName ("nbmPillScroll");
    pillScroll->setFrameShape (QFrame::NoFrame);
    pillScroll->setWidgetResizable (true);
    pillScroll->setHorizontalScrollBarPolicy (Qt::ScrollBarAlwaysOff);
    pillScroll->setVerticalScrollBarPolicy (Qt::ScrollBarAlwaysOff);
    pillScroll->setSizeAdjustPolicy (QAbstractScrollArea::AdjustToContents);
    pillScroll->setSizePolicy (QSizePolicy::Fixed, QSizePolicy::Preferred);
    pillScroll->setStyleSheet ("QScrollArea#nbmPillScroll {background: transparent; border: none;}");
    pillScroll->viewport ()->setAutoFillBackground (false);
    m_nbmPillStrip = new QWidget;
    m_nbmPillStrip->setObjectName ("nbmPillStrip");
    auto * sl = new QVBoxLayout {m_nbmPillStrip};
    sl->setContentsMargins (0, 0, 0, 0);
    sl->setSpacing (0);
    sl->addStretch (1);              // le fasce entrano in cima (indice 0), sotto resta lo spazio
    pillScroll->setWidget (m_nbmPillStrip);
    // IC8TEM-Claude (5/12, colonna destra): setWidget accende il riempimento dello sfondo col colore della
    // finestra di Qt (chiaro): sui temi scuri la colonna delle pillole restava bianca. Senza riempimento
    // si vede il fondo del tema, come sotto le fasce in alto.
    m_nbmPillStrip->setAutoFillBackground (false);
    bodyLayout->addWidget (pillScroll, 0);

    m_nbmLayoutSideAct = new QAction {tr ("Bands and modes on the right"), this};
    m_nbmLayoutSideAct->setCheckable (true);
    m_nbmLayoutSideAct->setToolTip (tr ("Choose where the band and mode pills go: along the top, or down the right side (not both)"));
    connect (m_nbmLayoutSideAct, &QAction::toggled, this, [this] (bool on) {
        m_settings->setValue ("NBM/Layout/Side", on);
        nbmApplyLayout ();
        LOG_INFO ("Layout pillole bande/modi: " << (on ? "a destra" : "in alto"));
      });
    ui->menuView->addAction (m_nbmLayoutSideAct);
    // IC8TEM-Claude (9/12, voce 100): schede della colonna in una finestra separata, spenta di serie
    m_nbmAsideWindowAct = new QAction {tr ("Status and receive options cards in a separate window"), this};
    m_nbmAsideWindowAct->setObjectName (QStringLiteral ("nbmActAsideWindow"));
    m_nbmAsideWindowAct->setCheckable (true);
    m_nbmAsideWindowAct->setToolTip (tr ("Show the Status, Queues and lists and Receive options cards in a window of their own, "
                                         "which you can move anywhere (also in the compact, MSHV and JTDX views)"));
    connect (m_nbmAsideWindowAct, &QAction::toggled, this, [this] (bool on) {
        m_settings->setValue ("NBM/Layout/AsideWindow", on);
        nbmSetAsideWindow (on);
      });
    ui->menuView->addAction (m_nbmAsideWindowAct);
    // all'avvio a finestra principale gia' mostrata (giro successivo del ciclo degli eventi)
    if (m_settings->value ("NBM/Layout/AsideWindow", false).toBool ())
      QTimer::singleShot (0, this, [this] {if (m_nbmAsideWindowAct) m_nbmAsideWindowAct->setChecked (true);});
    // IC8TEM-Claude (4/12, layout 1.3.12 corretto): Vista › Disposizione finestra: Automatica (come
    // prima, sceglie da sola), Attivita' di banda a tutta altezza, Classica. Una scelta che non entra
    // nella larghezza ripiega sulla disposizione piu' vicina che entra (e il log lo dice).
    {
      auto * arrMenu = ui->menuView->addMenu (tr ("Main window arrangement"));
      arrMenu->setObjectName (QStringLiteral ("nbmMenuArrangement"));   // IC8TEM-Claude (5/12, menu ad albero)
      arrMenu->setToolTipsVisible (true);   // IC8TEM-Claude (5/12, scelta disposizione)
      auto * grp = new QActionGroup {arrMenu};
      grp->setExclusive (true);
      QString saved = m_settings->value ("NBM/Layout/Arrangement", QStringLiteral ("auto")).toString ();
      if (saved != QLatin1String ("band") && saved != QLatin1String ("classic")) saved = QStringLiteral ("auto");
      mk.arrangement = saved;
      QList<QPair<QString, QString>> const choices {
        {QStringLiteral ("auto"), tr ("Automatic")},
        {QStringLiteral ("band"), tr ("Band activity full height")},
        {QStringLiteral ("classic"), tr ("Classic")}};
      for (auto const& ch : choices)
        {
          auto * a = arrMenu->addAction (ch.second);
          // IC8TEM-Claude (5/12, scelta disposizione): testo base conservato, la voce scelta che non
          // entra dice di quanto (nbmFitMainArrangement)
          a->setProperty ("nbmBaseText", ch.second);
          if (ch.first == QLatin1String ("band")) mk.arrBandAct = a;
          if (ch.first == QLatin1String ("classic")) mk.arrClassicAct = a;
          a->setCheckable (true);
          a->setChecked (ch.first == saved);
          grp->addAction (a);
          QString const id = ch.first;
          connect (a, &QAction::triggered, this, [this, id] {
              if (!m_nbmMock) return;
              // IC8TEM-Claude (6/12, vista compatta): nella vista compatta vale «banda»; la scelta si salva e vale
              // all'uscita dalla vista
              // IC8TEM-Claude (8/12, voce 67): idem nella disposizione MSHV (vale «classica»)
              if (m_nbmMock->compactView || m_nbmMock->mshvView || m_nbmMock->jtdxView)
                {
                  m_settings->setValue ("NBM/Layout/Arrangement", id);
                  LOG_INFO ("Disposizione finestra scelta nella vista " << (m_nbmMock->mshvView ? "MSHV" : m_nbmMock->jtdxView ? "JTDX" : "compatta")
                            << " (vale all'uscita): " << id.toStdString ());
                  return;
                }
              if (m_nbmMock->arrangement == id) return;
              m_settings->setValue ("NBM/Layout/Arrangement", id);
              m_nbmMock->arrangement = id;
              m_nbmMock->choiceChanged = true;
              LOG_INFO ("Disposizione finestra scelta dall'operatore: "
                        << (id == "band" ? "Attivita' di banda a tutta altezza" : id == "classic" ? "classica" : "automatica"));
              nbmFitMainArrangementSoon ();
            });
        }
    }
    nbmApplyLayout ();   // applica la scelta salvata (default: pillole in alto)
  }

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
    // IC8TEM-Claude (4/12, «non si capisce cosa voglia dire questo colore rosso»): i segni a fine riga
    // (scheda Notifiche › Segni) spiegati anche qui
    for (auto const& mark : {qMakePair (QStringLiteral ("#e02020"), tr ("calls you")),
                             qMakePair (QStringLiteral ("#2060e0"), tr ("your QSO partner"))})
      {
        auto * w = new QLabel {QString {"<span style='color:%1'>▮</span> %2"}.arg (mark.first, mark.second.toHtmlEscaped ()), legend};
        w->setTextFormat (Qt::RichText);
        w->setToolTip (tr ("End-of-line marker: red = the message is addressed to you, blue = it comes from the station "
                           "of the QSO in progress. Turn it off in Settings › Notifications › Markers."));
        l->addWidget (w);
      }
    l->addWidget (new QLabel {tr ("d recovered with drift"), legend});
    l->addWidget (new QLabel {tr ("S only from the SDR (dual listening)"), legend});
    l->addWidget (new QLabel {tr ("AP2 = a priori"), legend});
    l->addWidget (new QLabel {tr ("# = has copied you (Pile-up)"), legend});
    l->addWidget (new QLabel {tr ("L = late (3rd FT8 decode)"), legend});
    {
      // IC8TEM-Claude (4/12, layout 1.3.13): nelle finestre strette le voci della legenda venivano
      // schiacciate e tagliate («d recuperato c», «Seg...blema», «NBMODES-IC8TE»). Ora restano intere
      // quelle che entrano, da sinistra; le altre si nascondono e si leggono nel fumetto di «Legenda:».
      QList<QLabel *> items;
      for (int i = 1; i < l->count (); ++i)
        if (auto * lab = qobject_cast<QLabel *> (l->itemAt (i)->widget ())) items << lab;
      QStringList all;
      for (auto * lab : items) all << QString {lab->text ()}.remove (QRegularExpression {QStringLiteral ("<[^>]*>")});
      if (auto * head = qobject_cast<QLabel *> (l->itemAt (0)->widget ())) head->setToolTip (all.join (QLatin1Char (10)));   // una voce per riga
      auto fitLegend = [legend, l, items] {
          for (auto * lab : items) lab->setVisible (true);
          int used = l->contentsMargins ().left () + l->contentsMargins ().right ();
          for (int i = 0; i < l->count (); ++i)
            if (auto * w = l->itemAt (i)->widget ())
              if (!items.contains (qobject_cast<QLabel *> (w)) && !w->isHidden ()) used += w->sizeHint ().width () + l->spacing ();
          bool full = false;
          for (auto * lab : items)
            {
              int const need = lab->sizeHint ().width () + l->spacing ();
              if (!full && used + need <= legend->width ()) used += need;
              else {full = true; lab->setVisible (false);}
            }
        };
      auto * watch = new NbmArrangeWatch {[legend, fitLegend] {QTimer::singleShot (0, legend, fitLegend);}, legend};
      legend->installEventFilter (watch);
    }
    l->addStretch (1);
    // 1/12 20:09 (approvato): Segnala problema, un clic = zip con registro, ALL.TXT e schermate
    auto * report = new QToolButton {legend};
    report->setObjectName ("nbmReportButton");
    report->setText (tr ("⚑ Report a problem"));
    report->setToolTip (tr ("Creates a zip with the detailed log of the last 15 minutes, the recent ALL.TXT and a screenshot "
                            "of every open window, to send to Claude. Nothing is sent automatically."));
    report->setStyleSheet (QStringLiteral ("QToolButton#nbmReportButton {color: #ffd76a; background: transparent; border: 1px solid #6b5a20; border-radius: 4px; padding: 1px 8px;}"
                                           "QToolButton#nbmReportButton:hover {background: #3a3418;}"));
    connect (report, &QToolButton::clicked, this, [this] {nbmReportProblem ();});
    l->addWidget (report);
    l->addWidget (new QLabel {QStringLiteral ("NBMODES-IC8TEM " NBM_VERSION_STR), legend});
    // orologio UTC in basso a destra con lo scarto dal server NTP (tasto destro: scegli il server)
    auto * clock = new QLabel {legend};
    clock->setObjectName ("nbmClock");
    clock->setContextMenuPolicy (Qt::CustomContextMenu);
    clock->setToolTip (tr ("UTC time of this PC and its offset from the NTP server (right click: choose the server)"));
    l->addWidget (clock);
    auto * ntp = new nbm::NtpCheck {this};
    ntp->setServer (m_settings->value ("NBM/NtpServer", "pool.ntp.org").toString ());
    m_nbmNtp = ntp;   // voce 2: la misura serve anche all'avviso nella testata
    connect (ntp, &nbm::NtpCheck::measured, this, [this] {nbmClockFixRefresh ();});
    connect (clock, &QWidget::customContextMenuRequested, this, [this, ntp] {
        bool ok {false};
        auto const srv = QInputDialog::getText (this, tr ("NTP server"), tr ("NTP server to compare the PC clock with:"),
                                                QLineEdit::Normal, ntp->server (), &ok).trimmed ();
        if (!ok || srv.isEmpty ()) return;
        m_settings->setValue ("NBM/NtpServer", srv);
        ntp->setServer (srv);
        ntp->query ();
      });
    auto * clockTick = new QTimer {clock};
    connect (clockTick, &QTimer::timeout, clock, [this, clock, ntp] {
        // 1/12: l'ora sta nell'orologio grande della scheda QSO; qui resta solo lo scarto NTP
        QString t;
        QString css = QStringLiteral ("QLabel#nbmClock {font-weight: 700; padding: 0 4px;}");
        if (ntp->valid ())
          {
            double const off = ntp->offsetSeconds ();
            t += QStringLiteral ("NTP %1%2 s").arg (off >= 0 ? "+" : "").arg (off, 0, 'f', off > -1 && off < 1 ? 2 : 1);
            // voce 2: con la correzione in uso si mostra anche quella; il rosso guarda quanto resta fuori
            double const corr = nbm::clockfix::correctionSeconds ();
            if (corr != 0.) t += QStringLiteral (" · corr %1%2").arg (corr >= 0 ? "+" : "").arg (corr, 0, 'f', 2);
            if (qAbs (off - corr) > 0.5)
              css = QStringLiteral ("QLabel#nbmClock {font-weight: 700; padding: 0 6px; color: white; background: #c0392b; border-radius: 4px;}");
          }
        else if (!ntp->error ().isEmpty ())
          t += QStringLiteral ("NTP ?");
        if (clock->styleSheet () != css) clock->setStyleSheet (css);
        clock->setText (t);
        clock->setToolTip (ntp->valid () ? tr ("PC clock offset from %1: %2 s (positive = PC ahead). FT8 needs it within ±0.5 s.")
                                            .arg (ntp->server ()).arg (ntp->offsetSeconds (), 0, 'f', 3)
                                         : tr ("NTP server %1: %2").arg (ntp->server (), ntp->error ().isEmpty () ? tr ("waiting") : ntp->error ()));
      });
    // IC8TEM-Claude (11/12, voce 180 = T1 #19): l'etichetta mostra solo lo scarto NTP (misurato ogni 10 minuti) e la
    // correzione: un controllo al secondo basta, prima erano 4 risvegli al secondo della GUI
    clockTick->start (1000);
    ntp->start (10 * 60 * 1000);
    ui->verticalLayout_6->addWidget (legend);
    mk.legendNormal = legend;
  }
  nbmBuildWsprPanels ();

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
    {
      nbmApplyDecodeColors (m_settings->value ("NBM/Theme", nbm::defaultThemeName ()).toString ());
      // IC8TEM-Claude (7/12): impostazioni di serie; non sul tema «WSJT-X classico» (colori di WSJT-X)
      if (!nbm::themeStyleSheet (m_settings->value ("NBM/Theme", nbm::defaultThemeName ()).toString ()).isEmpty ())
        nbmApplyDefaults ();
    }

  // opzione FT8 Activity del mercoledi' (ft8activity.it) nel menu Strumenti
  {
    m_nbmFt8Activity = new QAction {tr ("FT8 Activity"), this};
    m_nbmFt8Activity->setCheckable (true);
    m_nbmFt8Activity->setToolTip (tr ("Worked before only since the start of the evening, no double slot or SMSG, CALL3.TXT check and all updates"));
    m_nbmFt8Menu->addAction (m_nbmFt8Activity);   // menù FT8/FT4 (prima in Strumenti)
    // solo «triggered» (clic dell'operatore): i cambi fatti dal programma passano da nbmSetFt8Activity o
    // nbmFt8ActivityOffForEvening, che spostano la spunta con QSignalBlocker e non fanno ripartire niente
    connect (m_nbmFt8Activity, &QAction::triggered, this, [this] (bool on) {nbmSetFt8Activity (on, true);});
    // IC8TEM-Claude (10/12, voce 112): un solo comando. La vecchia voce nascosta del tabellone (chiave
    // NBM/Activity/On, creata in nbmSetupAircraft con un suo auto-mercoledi') non c'e' piu': tabellone, scheda,
    // 1 slot del Multi Answer e gia' lavorato dalla serata seguono tutti questo comando. La chiave vecchia non si
    // legge piu' (si scrive ancora come copia per chi torna a una versione precedente).
    nbmFt8ActivityAuto (true);
  }

  // R4: ROS massimo e ALC coordinato col volume (menu Strumenti)
  {
    auto * sub = new QMenu {tr ("Stop TX above SWR"), this};
    sub->setObjectName (QStringLiteral ("nbmMenuSwr"));   // IC8TEM-Claude (5/12, menu ad albero)
    auto * grp = new QActionGroup {sub};
    auto const cur = m_settings->value ("NBM/SwrLimit", 250).toUInt ();
    for (unsigned v : {150u, 200u, 250u, 300u})
      {
        auto * a = sub->addAction (QString::number (v / 100., 'f', 1));
        a->setCheckable (true);
        a->setChecked (v == cur);
        grp->addAction (a);
        connect (a, &QAction::triggered, this, [this, v] {
            m_settings->setValue ("NBM/SwrLimit", v);
            LOG_INFO ("ROS massimo prima di fermare la TX: " << v / 100.);
          });
      }
    sub->addSeparator ();
    sub->addAction (tr ("(off on bands with a transverter; needs Settings › Radio › check SWR)"))->setEnabled (false);
    ui->menuTools->addMenu (sub);
    auto * alc = new QAction {tr ("Lower Vol TX when the radio's ALC works"), this};
    alc->setObjectName (QStringLiteral ("nbmActAlc"));   // IC8TEM-Claude (5/12, menu ad albero)
    alc->setCheckable (true);
    alc->setChecked (m_settings->value ("NBM/AlcAuto", true).toBool ());
    connect (alc, &QAction::toggled, this, [this] (bool on) {m_settings->setValue ("NBM/AlcAuto", on);});
    ui->menuTools->addAction (alc);
  }

  // IC8TEM-Claude (10/12, voce 102, solo 1.7.1): Strumenti › Collaudo guidato IC-7300 (HF); non comanda la radio
  nbm::installIc7300Checkup (ui->menuTools, this, [this] {return m_config.writeable_data_dir ().absolutePath ();},
                             program_title ());

  // IC8TEM-Claude (5/12, B2): coppie RX/TX crossband (QO-100, RS-44, 160 m Asia), spente di serie
  {
    auto * act = new QAction {tr ("Crossband RX/TX (satellites, split)..."), this};
    act->setObjectName (QStringLiteral ("nbmActCrossband"));   // IC8TEM-Claude (5/12, menu ad albero)
    act->setToolTip (tr ("Receive and transmit on different bands: QO-100, RS-44, 160 m Asia split or a custom pair."));
    connect (act, &QAction::triggered, this, &MainWindow::nbmCrossbandOpenDialog);
    ui->menuTools->addAction (act);
  }

  // IC8TEM-Claude (12/12, voce 262, IC8TEM: «Rimasti JTDX», JTDX rc4 «mappa PSK Reporter»): apre nel browser la mappa
  // di PSK Reporter con chi mi ha ascoltato negli ultimi 15 minuti sul mio modo e sulla mia banda. Voce di menu e
  // non pulsante: sugli schermi 1024x768 la plancia non ha spazio. NBMODES non apre connessioni: lo fa il browser.
  {
    auto * act = new QAction {tr ("PSK Reporter map"), this};
    act->setObjectName (QStringLiteral ("nbmActPskMap"));
    act->setToolTip (tr ("Open the PSK Reporter map in the browser: who heard my callsign in the last 15 minutes, "
                         "on the current band and mode."));
    connect (act, &QAction::triggered, this, [this] {
      auto const u = nbm::pskmap::url (m_config.my_callsign (), m_mode, m_operatingFrequency.rx ());
      if (u.isEmpty ())
        {
          nbmShowError (tr ("PSK Reporter map"), tr ("Enter your callsign in Settings first."));
          return;
        }
      LOG_INFO ("Mappa PSK Reporter (voce 262): " << u.toString ());
      QDesktopServices::openUrl (u);
    });
    ui->menuTools->addAction (act);
  }

  // IC8TEM-Claude (11/12, voce 260, IC8TEM: «poi anche 256 260 261», JTDX rc9 «QSY message creator»): compone il
  // testo libero «QSY 14080 FT4» e lo mette in Tx5; non trasmette (l'operatore sceglie lui quando mandarlo)
  {
    auto * act = new QAction {tr ("QSY message..."), this};
    act->setObjectName (QStringLiteral ("nbmActQsyMsg"));
    act->setToolTip (tr ("Compose a free text QSY message (for example QSY 14080 FT4) and put it in Tx5."));
    connect (act, &QAction::triggered, this, [this] {
      QDialog dlg {this};
      dlg.setWindowTitle (tr ("QSY message"));
      auto * form = new QFormLayout {&dlg};
      auto * freq = new QDoubleSpinBox {&dlg};
      freq->setRange (1., 99999999.);
      freq->setDecimals (1);
      freq->setSuffix (tr (" kHz"));
      freq->setValue (m_operatingFrequency.rx () ? m_operatingFrequency.rx () / 1000. : 14080.);
      auto * mode = new QComboBox {&dlg};
      mode->setEditable (true);
      mode->addItems ({QString {}, QStringLiteral ("FT8"), QStringLiteral ("FT4"), QStringLiteral ("FT2"),
                       QStringLiteral ("Q65"), QStringLiteral ("MSK"), QStringLiteral ("SSB"), QStringLiteral ("CW")});
      mode->setCurrentText (m_mode == QLatin1String ("MSK144") ? QStringLiteral ("MSK") : m_mode);
      auto * preview = new QLabel {&dlg};
      auto update = [=] {
        auto const t = nbm::qsymsg::compose (freq->value (), mode->currentText ());
        preview->setText (t.isEmpty () ? tr ("(too long)") : t);
      };
      connect (freq, QOverload<double>::of (&QDoubleSpinBox::valueChanged), &dlg, update);
      connect (mode, &QComboBox::currentTextChanged, &dlg, update);
      update ();
      form->addRow (tr ("New frequency:"), freq);
      form->addRow (tr ("Mode:"), mode);
      form->addRow (tr ("Message:"), preview);
      auto * buttons = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg};
      connect (buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
      connect (buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
      form->addRow (buttons);
      if (dlg.exec () != QDialog::Accepted) return;
      auto const text = nbm::qsymsg::compose (freq->value (), mode->currentText ());
      if (text.isEmpty () || !MainWindow::message_alphabet.exactMatch (text)) return;
      ui->tx5->setCurrentText (text);
      ui->txrb5->setChecked (true);
      LOG_INFO ("QSY (voce 260): messaggio libero «" << text << "» messo in Tx5");
    });
    ui->menuTools->addAction (act);
    QTimer::singleShot (0, this, [this] {nbmCrossbandReload (false, false); nbmQo100Setup ();});
  }

  // G2: finestra Spettro come nel bozzetto; i comandi di WSJT-X si riaprono da Vista
  if (m_wideGraph)
    {
      connect (m_wideGraph.data (), &WideGraph::nbmShowMain, this, [this] {
          showNormal ();
          raise ();
          activateWindow ();
        });
      auto * act = new QAction {tr ("Spectrum controls"), this};
      act->setObjectName (QStringLiteral ("nbmActSpectrumControls"));   // IC8TEM-Claude (5/12, menu ad albero)
      act->setCheckable (true);
      act->setChecked (m_settings->value ("NBM/SpectrumControls", false).toBool ());
      connect (act, &QAction::toggled, this, [this] (bool on) {if (m_wideGraph) m_wideGraph->nbmSetControlsVisible (on);});
      ui->menuView->addAction (act);
    }

  // R7: server rigctld per gli altri programmi (Strumenti), spento di serie
  {
    nbm::RigView view;
    view.frequency = [this] {return qint64 (m_operatingFrequency.rx ());};
    view.setFrequency = [this] (qint64 hz) {
        if (m_transmitting || m_tune) return false;
        LOG_INFO ("rigctld: frequenza richiesta da un altro programma " << hz);
        return requestNominalFrequencyChange (Frequency (hz), FrequencyRequestOrigin::User);
      };
    view.mode = [] {return QString {"PKTUSB"};};
    view.ptt = [this] {return m_transmitting || m_tune;};
    m_nbmRigctl = new nbm::RigctlServer {view, this};
    auto const port = quint16 (m_settings->value ("NBM/RigctldPort", 4532).toUInt ());
    auto * act = new QAction {tr ("rigctld server for other programs (127.0.0.1:%1)").arg (port), this};
    act->setObjectName (QStringLiteral ("nbmActRigctld"));   // IC8TEM-Claude (5/12, menu ad albero)
    act->setCheckable (true);
    act->setChecked (m_settings->value ("NBM/RigctldServer", false).toBool ());
    act->setToolTip (tr ("Loggers and other programs use Hamlib model 2 (NET rigctl) on this address: "
                         "they read and set NBMODES' frequency without opening the radio's CAT port. PTT stays with NBMODES."));
    // IC8TEM-Claude (7/12, voce 30 seconda parte): l'esito va anche nella riga Rete; all'avvio niente popup
    auto const source = QStringLiteral ("rigctld 127.0.0.1:%1").arg (port);
    connect (act, &QAction::toggled, this, [this, port, act, source] (bool on) {
        m_settings->setValue ("NBM/RigctldServer", on);
        if (!on) {m_nbmRigctl->stop (); m_nbmNetIssues.remove (source); nbmRefreshMockup (); return;}
        if (!m_nbmRigctl->start (port))
          {
            act->setChecked (false);
            nbmNetProblem (source, tr ("Port %1 is already in use (is another rigctld running?)").arg (port));
            nbmShowError (tr ("rigctld server"), tr ("Port %1 is already in use (is another rigctld running?)").arg (port));
          }
        else nbmNetOk (source);
      });
    ui->menuTools->addAction (act);
    if (act->isChecked ())
      {
        if (m_nbmRigctl->start (port)) nbmNetOk (source);
        else
          {
            // la voce si spegne (la scelta salvata resta accesa: «Riconnetti» riprova la porta)
            {QSignalBlocker b {act}; act->setChecked (false);}
            nbmNetProblem (source, tr ("Port %1 is already in use (is another rigctld running?)").arg (port));
          }
      }
  }

  // R7: server TCI per i programmi che parlano solo TCI (Strumenti), spento di serie.
  // Porta di serie 41001: 40001 (ExpertSDR) e 50001 (Thetis) sono quelle dei server TCI delle radio
  {
    nbm::RigView view;
    view.frequency = [this] {return qint64 (m_operatingFrequency.rx ());};
    view.setFrequency = [this] (qint64 hz) {
        if (m_transmitting || m_tune) return false;
        return requestNominalFrequencyChange (Frequency (hz), FrequencyRequestOrigin::User);
      };
    view.mode = [] {return QString {"PKTUSB"};};
    view.ptt = [this] {return m_transmitting || m_tune;};
    m_nbmTciServer = new nbm::TciServer {view, this};
    auto const port = quint16 (m_settings->value ("NBM/TciServerPort", 41001).toUInt ());
    auto * act = new QAction {tr ("TCI server for other programs (ws://127.0.0.1:%1)").arg (port), this};
    act->setObjectName (QStringLiteral ("nbmActTci"));   // IC8TEM-Claude (5/12, menu ad albero)
    act->setCheckable (true);
    act->setChecked (m_settings->value ("NBM/TciServer", false).toBool ());
    act->setToolTip (tr ("Programs that only speak TCI connect here: they read and set NBMODES' frequency. "
                         "Transmission stays with NBMODES."));
    auto const source = QStringLiteral ("TCI 127.0.0.1:%1").arg (port);   // IC8TEM-Claude (7/12, voce 30)
    connect (act, &QAction::toggled, this, [this, port, act, source] (bool on) {
        m_settings->setValue ("NBM/TciServer", on);
        if (!on) {m_nbmTciServer->stop (); m_nbmNetIssues.remove (source); nbmRefreshMockup (); return;}
        if (!m_nbmTciServer->start (port))
          {
            act->setChecked (false);
            nbmNetProblem (source, tr ("Port %1 is already in use").arg (port));
            nbmShowError (tr ("TCI server"), tr ("Port %1 is already in use").arg (port));
          }
        else nbmNetOk (source);
      });
    ui->menuTools->addAction (act);
    if (act->isChecked ())
      {
        if (m_nbmTciServer->start (port)) nbmNetOk (source);
        else
          {
            // la voce si spegne (la scelta salvata resta accesa: «Riconnetti» riprova la porta)
            {QSignalBlocker b {act}; act->setChecked (false);}
            nbmNetProblem (source, tr ("Port %1 is already in use").arg (port));
          }
      }
  }

  // G4 popup 5, 10, 11: DX cluster
  nbmSetupCluster ();

  // G4 popup 1, 2, 4: aircraft scatter
  nbmSetupAircraft ();

  // #8: chat KST (ON4KST)
  nbmSetupKst ();

  // #13: EME (chat N0UK esterna + finestra Luna/Dgrd)
  nbmSetupEme ();

  // aggiornamenti silenziosi con riavvio automatico (Aiuto › Aggiornamenti automatici)
#ifndef NBM_COLLAUDO
  nbmSetupUpdater ();
#else
  // IC8TEM-Claude 4/12: la build di collaudo non si aggiorna da sola (non deve diventare la versione
  // normale) e apre la finestra Collaudo con la checklist Multi Answer + MAP
  nbmSetupCollaudo ();
#endif

  // 1.1.1: 5 nuove funzioni con interfaccia (N7 chi mi sente, N8 tropo/Es, R12 rotore, L7 invio log)
  nbmSetupNewFeatures ();
  // 1/12 23:25 (IC8TEM: «scrivi anche le opzioni che cambi?»): all'avvio il registro dettagliato elenca gia'
  // tutte le opzioni; da qui ogni cambio (Impostazioni, menu, pulsanti, adattamenti automatici) finisce nel
  // registro come "OPZIONE nome: prima -> dopo", controllato ogni 10 s
  {
    auto snap = [this] {
        QHash<QString, QString> h;
        for (auto const& k : m_settings->allKeys ())
          {
            static QRegularExpression const skip {R"((geometry|Geometry|state$|State$|SplitterState|MRU|^General/|RxFreq|TxFreq|DialFreq|SerialNumber|DXcall|DXgrid|Call3Last|HostProfile|SeenSuggested|Frequencies|DecodeHighlighting|stations|Hunt/Queue|Wanted|DXpeditions|PhaseEqualization))"};
            if (skip.match (k).hasMatch ()) continue;
            auto const v = m_settings->value (k);
            h.insert (k, v.canConvert<QString> () ? v.toString () : QStringLiteral ("<%1>").arg (v.typeName ()));
          }
        return h;
      };
    auto * last = new QHash<QString, QString> {snap ()};
    auto * t = new QTimer {this};
    t->setInterval (10000);
    connect (t, &QTimer::timeout, this, [this, last, snap] {
        auto const now = snap ();
        for (auto it = now.cbegin (); it != now.cend (); ++it)
          {
            auto const old = last->value (it.key (), QStringLiteral ("(assente)"));
            // IC8TEM-Claude (10/12, voce 153, revisione): password, chiavi, utenti ed e-mail non si scrivono nel registro
            // (il registro finisce nel pacchetto per l'assistenza): si scrive solo che sono cambiati
            if (old != it.value () && nbm::support::isSecretKey (it.key ()))
              LOG_INFO ("OPZIONE " << it.key ().toStdString () << ": <removed> (cambiata)");
            else if (old != it.value ())
              LOG_INFO ("OPZIONE " << it.key ().toStdString () << ": " << old.left (120).toStdString () << " -> " << it.value ().left (120).toStdString ());
          }
        for (auto it = last->cbegin (); it != last->cend (); ++it)
          if (!now.contains (it.key ())) LOG_INFO ("OPZIONE " << it.key ().toStdString () << ": tolta");
        *last = now;
      });
    connect (this, &QObject::destroyed, t, [last] {delete last;});
    t->start ();
  }
  // rc5: collaudo automatico completo (Aiuto, oppure avvio con --collaudo-auto)
  {
    auto * act = new QAction {tr ("Complete automatic test…"), this};
    act->setObjectName (QStringLiteral ("nbmActAutoTest"));   // IC8TEM-Claude (5/12, menu ad albero)
    act->setToolTip (tr ("Runs alone, without the radio and never transmitting: decoders (also against JTDX), "
                         "LIVETROPOVHF data, updates, windows with screenshots; report and zip in C:\\nbtests."));
    connect (act, &QAction::triggered, this, [this] {
        if (QMessageBox::question (this, tr ("Complete automatic test"),
                                   tr ("The test runs alone for some minutes and never transmits. Enable Tx is switched off. Start?"))
            == QMessageBox::Yes)
          nbmAutoTestStart (false);
      });
    ui->menuHelp->addAction (act);
    auto * rep = new QAction {tr ("Report a problem…"), this};
    rep->setObjectName (QStringLiteral ("nbmActReport"));   // IC8TEM-Claude (5/12, menu ad albero)
    connect (rep, &QAction::triggered, this, [this] {nbmReportProblem ();});
    ui->menuHelp->addAction (rep);
    // IC8TEM-Claude (10/12, voce 153, IC8TEM: «ok apri sessione e compila»): pacchetto per l'assistenza, un .zip con il
    // registro verboso, la configurazione senza segreti e la descrizione del PC, da mandare a IC8TEM al posto del
    // registro mandato a mano. Prima mostra cosa contiene; non invia nulla.
    auto * bundle = new QAction {tr ("Create support package…"), this};
    bundle->setObjectName (QStringLiteral ("nbmActSupportBundle"));
    bundle->setToolTip (tr ("A .zip for IC8TEM with the verbose log, the settings without passwords and a description of the PC. "
                            "Nothing is sent."));
    connect (bundle, &QAction::triggered, this, [this] {
        m_settings->sync ();   // la configurazione com'e' adesso, non quella dell'ultimo salvataggio
        nbm::support::Inputs in;
        in.iniPath = m_settings->fileName ();
        in.dataDir = QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation);   // come WSJTXLogging
        in.homeDir = QDir::homePath ();
        in.instance = QCoreApplication::applicationName ();
        in.testMode = QStandardPaths::isTestModeEnabled ();
        LOG_INFO ("Pacchetto per l'assistenza: finestra aperta");
        nbm::support::showAndCreate (this, in, qEnvironmentVariable ("NBM_SUPPORT_BUNDLE_DIR"));
      });
    ui->menuHelp->addAction (bundle);
    // prova a vista (solo NBM_TEST_GUI): NBM_SUPPORT_GRAB=<png> fotografa la finestra e crea lo zip in NBM_SUPPORT_BUNDLE_DIR
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_SUPPORT_GRAB"))
      QTimer::singleShot (6000, bundle, &QAction::trigger);
    if (qEnvironmentVariableIsSet ("NBM_AUTOTEST"))
      QTimer::singleShot (20000, this, [this] {nbmAutoTestStart (true);});
  }
  // IC8TEM-Claude (9/12, voce 89): misura delle risorse con il decoder al lavoro. Solo --test-mode con
  // NBM_TEST_WAVSTART=<wav>: dal file dopo quello indicato decodifica la cartella (File › Decode remaining files in
  // directory, i WAV si leggono soltanto), appena l'azione e' abilitata (decoder pronto). Niente radio, niente TX.
  if (QStandardPaths::isTestModeEnabled () && qEnvironmentVariableIsSet ("NBM_TEST_WAVSTART"))
    {
      auto * poll = new QTimer {this};
      connect (poll, &QTimer::timeout, this, [this, poll] {
          if (!ui->actionDecode_remaining_files_in_directory->isEnabled ()) return;
          poll->deleteLater ();
          m_path = qEnvironmentVariable ("NBM_TEST_WAVSTART");
          LOG_INFO ("voce 89: prova con decodifica da " << m_path);
          on_actionDecode_remaining_files_in_directory_triggered ();
        });
      QTimer::singleShot (qEnvironmentVariableIntValue ("NBM_TEST_WAVDELAY_S") > 0
                          ? 1000 * qEnvironmentVariableIntValue ("NBM_TEST_WAVDELAY_S") : 15000,
                          poll, [poll] {poll->start (1000);});
    }
  // G4 popup 9: SDRangel non avviato (i passi arrivano dal thread dell'audio)
  connect (&nbm::SdrAngelStatus::instance (), &nbm::SdrAngelStatus::failed, this,
           [this] (QStringList lines, QString logPath) {nbmSdrAngelFailed (lines, logPath);}, Qt::QueuedConnection);

  // IC8TEM-Claude (6/12, IC8TEM: «il manuale ... visionabile dentro il programma ... come fa mshv, puoi aprire
  // una finestra diversa»): Aiuto › Manuale NBMODES apre una finestra separata (una sola alla volta)
  {
    auto * act = new QAction {tr ("NBMODES manual…"), this};
    act->setObjectName (QStringLiteral ("nbmActManual"));
    connect (act, &QAction::triggered, this, [this] {
        auto * win = findChild<nbm::ManualWindow *> ();
        if (!win)
          {
            auto language = m_multi_settings->common_value ("UiLanguage").toString ();
            win = new nbm::ManualWindow {language, this};
          }
        win->show ();
        win->raise ();
        win->activateWindow ();
      });
    ui->menuHelp->addAction (act);
  }

  // IC8TEM-Claude (6/12): Vista › Benchmark dei decoder FT8… (una riga a periodo: totale, passate beta8, SD, LDPC)
  {
    auto * act = new QAction {tr ("FT8 decoder benchmark…"), this};
    act->setObjectName (QStringLiteral ("nbmActDecoderBench"));
    act->setToolTip (tr ("For each FT8 period: total decodes and how many came from the three WSJT-X beta8 passes, the SD decoder and LDPC (superldpc, BP+OSD)"));
    connect (act, &QAction::triggered, this, [this] {
        nbm::decoderBench::showWindow (this, m_config.writeable_data_dir ().absolutePath ());
      });
    ui->menuView->addAction (act);
  }

  // T1: misura delle risorse (Aiuto › Risorse, righe RISORSE nel log verboso ogni 5 minuti)
  {
    auto * act = new QAction {tr ("Resources (RAM and CPU)…"), this};
    act->setObjectName (QStringLiteral ("nbmActResources"));   // IC8TEM-Claude (5/12, menu ad albero)
    connect (act, &QAction::triggered, this, [this] {nbmResourcesWindow ();});
    ui->menuHelp->addAction (act);
    nbmNetsSetup ();   // IC8TEM-Claude (11/12, voce 11): reti neurali (apprendimento locale, tetto del 5% di CPU)
    auto * t = new QTimer {this};
    t->setInterval (5 * 60 * 1000);
    connect (t, &QTimer::timeout, this, [this] {nbmLogResources ();});
    t->start ();
    QTimer::singleShot (90 * 1000, this, [this] {nbmLogResources ();});
    // IC8TEM-Claude (4/12, richiesta IC8TEM): allarme quando NBMODES e i suoi decoder arrivano al 30% della RAM
    // o della CPU del PC. Misura ogni 10 s (leggera: una fotografia dei processi), riga nel verboso a ogni
    // cambio di stato e avviso nella barra di stato; si riarma sotto il 25%
    // IC8TEM-Claude (4/12, risorse): decisione sulla media degli ultimi 60 s (6 misure) e avviso nella barra di
    // stato al massimo una volta ogni 10 minuti; i decoder per periodo entrano nel Job Object (vedi sotto)
    nbm::trackChildProcess (&p1);   // WSPR: nbmodes-wsprd a ogni periodo
    {
      struct AlarmState
      {
        NbmCpuState cpu;
        nbm::ResourceAlarm alarm;
        QElapsedTimer warned;
      };
      auto state = std::make_shared<AlarmState> ();
      auto * a = new QTimer {this};
      a->setInterval (10 * 1000);
      connect (a, &QTimer::timeout, this, [this, state] {
          auto const list = nbm::measureProcesses ();
          auto const cpu = nbmCpuOneCore (state->cpu, list);
          auto const share = nbmShare (list, cpu, nbm::totalRamMB (), state->cpu.jobOneCore);
          bool const wasRam = state->alarm.ramOn (), wasCpu = state->alarm.cpuOn ();
          auto const lines = state->alarm.update (share);
          if (lines.isEmpty ()) return;
          auto const avg = state->alarm.average ();
          for (auto const& l : lines)
            LOG_INFO (l.toStdString () << " (media 60 s: RAM " << nbmPct (avg.ramPct).toStdString () << "%, CPU "
                      << nbmPct (avg.cpuPct).toStdString () << "%; ultima misura: RAM " << nbmPct (share.ramPct).toStdString ()
                      << "%, CPU " << nbmPct (share.cpuPct).toStdString () << "%; modo " << m_mode << ")");
          if (((state->alarm.ramOn () && !wasRam) || (state->alarm.cpuOn () && !wasCpu))
              && (!state->warned.isValid () || state->warned.elapsed () >= 10 * 60 * 1000))
            {
              state->warned.start ();
              statusBar ()->showMessage (tr ("Warning: NBMODES is using %1% of the RAM and %2% of the CPU of this PC "
                                             "(alarm at %3%, see Help › Resources)")
                                         .arg (nbmPct (avg.ramPct)).arg (nbmPct (avg.cpuPct)).arg (int (nbm::ResourceAlarm::kOn)), 60000);
            }
        });
      a->start ();
    }
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_RES_DEMO"))
      QTimer::singleShot (4000, this, [this] {nbmResourcesWindow ();});
  }
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_PING_DEMO"))
    QTimer::singleShot (4000, this, [this] {
        QFile f {qEnvironmentVariable ("NBM_PING_DEMO")};
        if (!f.open (QIODevice::ReadOnly)) return;
        auto const raw = f.readAll ().mid (44);
        QVector<short> s (raw.size () / 2);
        memcpy (s.data (), raw.constData (), s.size () * 2);
        nbmShowMsDisplaySoon ();
        if (qEnvironmentVariableIsSet ("NBM_PING_MODE"))
          if (auto * b = m_nbmPing->findChild<QPushButton *> ("nbmPingMode_" + qEnvironmentVariable ("NBM_PING_MODE"))) b->click ();
        for (int k = 3584; k <= s.size (); k += 3584) m_nbmPing->feed (s.constData (), k, "094000", 30.0);
        if (qEnvironmentVariableIsSet ("NBM_PING_MODE"))
          {
            m_nbmPing->feed (s.constData (), 3584, "094030", 30.0);   // fine periodo: decodifica MSHV
            for (auto * b : m_nbmPing->findChildren<QPushButton *> ())
              if (b->isCheckable () && !b->objectName ().startsWith ("nbmPingMode")) b->setChecked (true);
            return;
          }
        if (qEnvironmentVariableIsSet ("NBM_PING_AUTO"))
          {
            m_nbmPing->setAuto (true);
            m_nbmPing->feed (s.constData (), 3584, "094030", 30.0);   // nuovo periodo: parte la rete (N1)
            m_nbmPing->findChild<QPushButton *> ()->parentWidget ();
            for (auto * b : m_nbmPing->findChildren<QPushButton *> ())
              if (b->isCheckable () && !b->objectName ().startsWith ("nbmPingMode")) b->setChecked (true);   // periodo precedente
          }
        else
          nbmPingPick (0.0, 30.0, true);      // tutte le decodifiche del periodo (linee rosse)
        QTimer::singleShot (500, this, [this] {
            if (auto * full = m_nbmPing->findChildren<QWidget *> ().value (0)) Q_UNUSED (full);
          });
      });
  // IC8TEM-Claude (9/12, voce 10, collaudo a vista senza mani): solo per le prove (NBM_TEST_GUI). NBM_FSK441_DEMO=<DX>
  // mette MSK144 col display MS in FSK441, scrive il DX e rifa' Tx1-Tx6 come farebbe l'operatore; NBM_FSK441_WAV=a.wav;b.wav
  // (12000 Hz, 30 s, nome aammgg_hhmmss) passa i periodi al display MS: MSHV li decodifica e le righe vanno in Band
  // activity e nel rapporto dai ping. Niente TX: Enable Tx resta spento
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_FSK441_DEMO"))
    QTimer::singleShot (2500, this, [this] {
        if (m_mode != "MSK144") on_actionMSK144_triggered ();
        nbmEnsurePingDisplay ();
        // voce 146: NBM_FSK441_DEMO_MODE=JT6M prova gli stessi messaggi in JT6M
        auto const demoMode = qEnvironmentVariable ("NBM_FSK441_DEMO_MODE", QStringLiteral ("FSK441"));
        if (auto * b = m_nbmPing->findChild<QPushButton *> ("nbmPingMode_" + demoMode)) b->click ();
        ui->dxCallEntry->setText (qEnvironmentVariable ("NBM_FSK441_DEMO").trimmed ().toUpper ());
        nbmFsk441GenMsgs ();
        LOG_INFO ("Prova FSK441: modo " << m_nbmPing->msMode () << ", DX " << ui->dxCallEntry->text () << ", Tx1 \""
                  << ui->tx1->text () << "\" Tx2 \"" << ui->tx2->text () << "\" Tx3 \"" << ui->tx3->text ()
                  << "\" Tx6 \"" << ui->tx6->text () << "\"");
        auto const wavs = qEnvironmentVariable ("NBM_FSK441_WAV").split (QLatin1Char (';'), Qt::SkipEmptyParts);
        QString last;
        for (auto const& name : wavs)
          {
            QFile f {name};
            if (!f.open (QIODevice::ReadOnly)) {LOG_INFO ("Prova FSK441: " << name << " non aperto"); continue;}
            auto const raw = f.readAll ().mid (44);
            QVector<short> s (raw.size () / 2);
            memcpy (s.data (), raw.constData (), s.size () * 2);
            auto const base = QFileInfo {name}.completeBaseName ();
            last = base.mid (base.indexOf ('_') + 1, 6);
            for (int k = 3584; k <= s.size (); k += 3584) m_nbmPing->feed (s.constData (), k, last, 30.0);
            LOG_INFO ("Prova FSK441: " << name << " passato al display MS (" << s.size () << " campioni, " << last << ")");
          }
        if (!last.isEmpty ())
          {
            QVector<short> zero (3584, 0);
            m_nbmPing->feed (zero.constData (), 3584, QStringLiteral ("235959"), 30.0);   // chiude l'ultimo periodo
            // voce 148: dopo la decodifica, ping misurati e Tx2 (rapporto dai ping del DX)
            QTimer::singleShot (3000, this, [this] {
                nbmFsk441GenMsgs ();
                LOG_INFO ("Prova FSK441: dopo i WAV, ping " << m_nbmFskPingMs << " ms " << m_nbmFskPingDb << " dB, Tx2 \""
                          << ui->tx2->text () << "\" Tx3 \"" << ui->tx3->text () << "\"");
              });
          }
        // NBM_FSK441_OPEN=<file.wav>: gli stessi passi di File › Apri (on_actionOpen_triggered senza la finestra di scelta)
        auto const open = qEnvironmentVariable ("NBM_FSK441_OPEN");
        if (!open.isEmpty ())
          {
            LOG_INFO ("Prova FSK441: apro " << open << " come File › Apri");
            m_path = open;
            m_diskData = true;
            on_stopButton_clicked ();
            read_wav_file (open);
          }
      });

  // P2: WAV salvati conservati 3/7/14/30 giorni (menu File), controllo all'avvio e ogni 6 ore
  {
    auto * sub = new QMenu {tr ("Keep saved WAV files"), this};
    sub->setObjectName (QStringLiteral ("nbmMenuKeepWav"));   // IC8TEM-Claude (5/12, menu ad albero)
    auto * group = new QActionGroup {sub};
    int const cur = m_settings->value ("NBM/WavKeepDays", 0).toInt ();
    for (int d : {0, 3, 7, 14, 30})
      {
        auto * a = sub->addAction (d ? tr ("%1 days").arg (d) : tr ("Forever"));
        a->setCheckable (true);
        a->setChecked (d == cur);
        group->addAction (a);
        connect (a, &QAction::triggered, this, [this, d] {
            m_settings->setValue ("NBM/WavKeepDays", d);
            LOG_INFO ("WAV salvati: conservati " << (d ? QString::number (d) + " giorni" : QString {"per sempre"}));
            nbmPruneSavedWav ();
          });
      }
    ui->menuFile->insertMenu (ui->menuFile->actions ().value (2), sub);
    auto * t = new QTimer {this};
    t->setInterval (6 * 3600 * 1000);
    connect (t, &QTimer::timeout, this, [this] {nbmPruneSavedWav ();});
    t->start ();
    QTimer::singleShot (60000, this, [this] {nbmPruneSavedWav ();});
  }

  // S1-S7: ricezione da SDR (menu File); la frequenza della radio segue nel canale I/Q
  {
    if (auto * sdr = qobject_cast<nbm::SdrAudioInput *> (m_soundInput))
      {
        connect (sdr, &nbm::SdrAudioInput::secondChannel, this, &MainWindow::nbmSecondChannel, Qt::QueuedConnection);
        connect (sdr, &nbm::SdrAudioInput::wideChannel, this, [this] (int i, QVector<short> x, qint64 ms) {
            if (m_nbmWide) m_nbmWide->addSamples (i, x, ms);
          }, Qt::QueuedConnection);
        // IC8TEM-Claude (10/12, voce 115): i canali che l'SDR non riceve si dicono nella finestra (prima: saltati in silenzio)
        connect (sdr, &nbm::SdrAudioInput::wideBand, this, [this] (QList<int> out, double lo, double hi) {
            if (m_nbmWide) m_nbmWide->setBandCheck (out, lo, hi);
          }, Qt::QueuedConnection);
        // IC8TEM-Claude (11/12, voce 13): stato del flusso I/Q e correzioni automatiche nella finestra a banda larga
        connect (sdr, &nbm::SdrAudioInput::streamHealth, this, [this] (int code, int detail) {
            if (m_nbmWide) m_nbmWide->setStreamHealth (code, detail);
          }, Qt::QueuedConnection);
      }
    auto * act = new QAction {tr ("SDR receive source…"), this};
    act->setObjectName (QStringLiteral ("nbmActSdrSource"));   // IC8TEM-Claude (5/12, menu ad albero)
    connect (act, &QAction::triggered, this, [this] {nbmSdrDialog ();});
    ui->menuFile->insertAction (ui->menuFile->actions ().value (0), act);
    nbmApplySdrConfig (false);
    auto * t = new QTimer {this};
    t->setInterval (500);
    auto txSent = std::make_shared<int> (-1);   // voce 13: ultimo stato di TX passato alla sorgente SDR
    connect (t, &QTimer::timeout, this, [this, txSent] {
        // IC8TEM-Claude (11/12, revisione voce 13): la sorgente SDR sa quando si trasmette (solo lettura di
        // m_transmitting): la correzione automatica del TCI I/Q non scambia la TX per un flusso guasto
        if (int (m_transmitting) != *txSent)
          if (auto * sdr = qobject_cast<nbm::SdrAudioInput *> (m_soundInput))
            {
              *txSent = int (m_transmitting);
              QMetaObject::invokeMethod (sdr, "setTransmitting", Qt::QueuedConnection, Q_ARG (bool, m_transmitting));
            }
        nbmSyncMsPills ();                    // D5: pillole dei modi MS allineate al modo e al display MS
        if (m_nbmGridWin && m_nbmGridWin->isVisible ())
          {
            m_nbmGridWin->setStation (ui->dxCallEntry->text (), ui->dxGridEntry->text ());
            m_nbmGridWin->setBand (m_config.bands ()->find (m_operatingFrequency.rx ()));
            nbmSyncGridColors ();
          }
        // voce 320: anche con i volumi sotto Tx1-Tx6 (scheda stretta) restano sotto i volumi: prima questo controllo
        // li rimetteva nella riga 3 ogni mezzo secondo e la riga tornava larga 685 px
        if (m_nbmMock && m_nbmMock->volW && m_nbmMock->infoRowLayout)   // voce 111
          nbmPlaceSideExtra (*m_nbmMock, m_nbmMock->infoRowLayout->indexOf (m_nbmMock->volW) >= 0
                                         || (m_nbmMock->upperV && m_nbmMock->upperV->indexOf (m_nbmMock->volW) >= 0));
        if (m_nbmWatchdogSpin && !m_nbmWatchdogSpin->hasFocus () && m_nbmWatchdogSpin->value () != m_config.watchdog ())
          {
            QSignalBlocker b {m_nbmWatchdogSpin};
            m_nbmWatchdogSpin->setValue (m_config.watchdog ());   // cambiato dalle Impostazioni
          }
        // pillole delle bande: il foglio di stile cambia col selezionato (grassetto), si rimisura
        for (auto * b : {ui->pb160, ui->pb80, ui->pb60, ui->pb40, ui->pb30, ui->pb20, ui->pb17, ui->pb15, ui->pb12,
                         ui->pb10, ui->pb8, ui->pb6, ui->pb50, ui->pb4, ui->pb2, ui->pb144, ui->pb220, ui->pb70,
                         ui->pb432, ui->pb902, ui->pb23, ui->pb13, ui->pb9, ui->pb5G, ui->pbQO100, ui->pb10G, ui->pb24G})
          if (b && b->isVisible ()) nbmFitBandPill (b);
        // IC8TEM-Claude (4/12): in colonna le pillole delle bande tornano larghe come quelle dei modi
        if (auto * tb = qobject_cast<nbm::TopBars *> (m_nbmBars.data ())) tb->refreshSideWidths ();
        // AGC-60 per banda: ricarica lo slider quando cambia la banda
        if (m_nbmRxAtten)
          {
            auto const ab = m_config.bands ()->find (m_operatingFrequency.rx ());
            if (ab != m_nbmRxAtten->property ("nbmBand").toString ())
              {
                m_nbmRxAtten->setProperty ("nbmBand", ab);
                int const db = m_settings->value ("NBM/RxAttenDb/" + ab, 0).toInt ();
                {QSignalBlocker blk {m_nbmRxAtten}; m_nbmRxAtten->setValue (db);}
                nbm::setRxAttenDb (db);
                if (auto * v = dynamic_cast<NbmSliderValue *> (m_nbmRxAttenValue.data ())) v->refresh ();
              }
          }
        nbmQo100Tick ();   // IC8TEM-Claude (9/12, QO-100)
        double const rf = double (m_operatingFrequency.rx ());
        if (rf > 0 && rf != m_nbmSdrDial)
          {
            m_nbmSdrDial = rf;
            if (auto * sdr = qobject_cast<nbm::SdrAudioInput *> (m_soundInput))
              QMetaObject::invokeMethod (sdr, "setDial", Qt::QueuedConnection, Q_ARG (double, rf));
          }
      });
    t->start ();
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_SDR_DEMO"))
      QTimer::singleShot (4000, this, [this] {nbmSdrDialog ();});
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_P7_DEMO"))
      QTimer::singleShot (4000, this, [this] {nbmDualSameFreqPopup ();});
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_MSPILL_DEMO"))
      QTimer::singleShot (4000, this, [this] {
          nbmSelectMsMode (qEnvironmentVariable ("NBM_MSPILL_DEMO"));
          QTimer::singleShot (1500, this, [this] {if (m_nbmPing) m_nbmPing->move (0, 1000); activateWindow ();});
        });
  }

  // T2: ascolto FT8/FT4 a banda larga in HF dall'SDR (menu Strumenti)
  {
    auto * act = new QAction {tr ("HF wide listening (SDR)…"), this};
    act->setObjectName (QStringLiteral ("nbmActHfWide"));   // IC8TEM-Claude (5/12, menu ad albero)
    connect (act, &QAction::triggered, this, [this] {nbmWideWatch ();});
    ui->menuTools->addAction (act);
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_WIDE_DEMO"))
      QTimer::singleShot (4000, this, [this] {nbmWideWatch ();});
  }

  // Doppia passata MSK144: WSJT-X e MSHV sullo stesso audio del periodo; ogni riga in Band activity porta (W),
  // (M) o (WM) vicino al pallino LoTW. L'unione dei due decoder recupera piu' ping.
  // IC8TEM-Claude (6/12, voce 9c, IC8TEM: «decoder automatico - tutti e due sui PC veloci, solo MSHV su quelli
  // lenti»): la voce sperimentale diventa il sottomenu «Decoder MSK144» con Automatico (di serie), WSJT-X + MSHV,
  // solo WSJT-X, solo MSHV (NBM/Msk144Decoders). Automatico: PC con 2 core o meno, o mskrtd oltre il 35% del
  // tempo, = solo MSHV; altrimenti tutti e due. La vecchia chiave NBM/Msk144Dual non conta piu'.
  // IC8TEM-Claude (8/12, voce 9): dalla voce 74 Automatico = sempre tutti e due (nbm::mskEffective); la scritta ora
  // lo dice. Voce 9e (IC8TEM: interruttore, di serie acceso): «somma delle trame dentro il ping»
  // (NBM/Msk144FrameSum). Spenta = WSJT-X e MSHV provano solo le trame singole; fra ping e fra periodi mai medie.
  {
    m_nbmMskChoice = int (nbm::mskDecodersFromKey (m_settings->value ("NBM/Msk144Decoders").toString ()));
    m_nbmMskSlow = nbm::mskSlowPc (nbm::cpuCount (), 0.0);
    auto * menu = new QMenu {tr ("MSK144 decoders"), this};
    menu->menuAction ()->setObjectName (QStringLiteral ("nbmActMskDouble"));   // stesso posto nel menu ad albero
    menu->setToolTipsVisible (true);
    auto * grp = new QActionGroup {menu};
    grp->setExclusive (true);
    QList<QPair<nbm::MskDecoders, QString>> const items {
      {nbm::MskDecoders::Auto, tr ("Automatic (WSJT-X + MSHV)")},
      {nbm::MskDecoders::Both, tr ("WSJT-X + MSHV (double decode)")},
      {nbm::MskDecoders::Wsjtx, tr ("WSJT-X only")},
      {nbm::MskDecoders::Mshv, tr ("MSHV only")}};
    for (auto const& it : items)
      {
        auto * a = menu->addAction (it.second);
        a->setCheckable (true);
        a->setChecked (int (it.first) == m_nbmMskChoice);
        grp->addAction (a);
        int const id = int (it.first);
        connect (a, &QAction::triggered, this, [this, id] {
            m_nbmMskChoice = id;
            m_settings->setValue ("NBM/Msk144Decoders", nbm::mskDecodersKey (nbm::MskDecoders (id)));
            nbmApplyMskDecoders ("scelta dell'operatore");
          });
      }
    // voce 9e: somma delle trame dentro lo stesso ping, per WSJT-X (mskrtd, msk144spd, msk40spd) e MSHV
    menu->addSeparator ();
    auto * sum = menu->addAction (tr ("Sum frames within a ping"));
    sum->setObjectName (QStringLiteral ("nbmActMskFrameSum"));
    sum->setCheckable (true);
    sum->setToolTip (tr ("On: the decoders also try the sum of 2 to 7 repeated frames of the same ping (as WSJT-X and MSHV).\n"
                         "Off: single frames only.\n"
                         "There is never an average between different pings or periods."));
    auto const applySum = [this] (bool on, char const * why) {
      int single = on ? 0 : 1;
      nbm_msk_set_single_ (&single);
      nbm::MshvEngine::setMskFrameSum (on);
      LOG_INFO ("MSK144 (" << why << "): somma delle trame dentro il ping " << (on ? "accesa" : "spenta (solo trame singole)"));
    };
    sum->setChecked (m_settings->value ("NBM/Msk144FrameSum", true).toBool ());
    applySum (sum->isChecked (), "avvio");
    connect (sum, &QAction::toggled, this, [this, applySum] (bool on) {
        m_settings->setValue ("NBM/Msk144FrameSum", on);
        applySum (on, "scelta dell'operatore");
      });
    ui->menuTools->addMenu (menu);
    nbmApplyMskDecoders ("avvio");
  }

  // IC8TEM-Claude (11/12, voce 148, IC8TEM: «per i modi MSKMS JT6M ISCAT JTMS prendi da MSHV il sistema delle macro»):
  // Strumenti › Macro MS, la finestra Macros di MSHV. Dopo OK Tx1-Tx6 si rifanno subito se il display MS e' attivo
  {
    auto * act = new QAction {tr ("MS macros (as MSHV)…"), this};
    act->setObjectName (QStringLiteral ("nbmActMsMacros"));
    connect (act, &QAction::triggered, this, [this] {
        NbmMsMacrosDialog dlg {m_settings, this};
        if (dlg.exec () != QDialog::Accepted) return;
        auto const m = nbm::fsk441::loadMacros (m_settings);
        LOG_INFO ("Macro MS: regione " << m.region + 1 << ", tipo " << m.kind << ", JTMS/FSK441/ISCAT/JT6M \""
                  << m.a.join (QStringLiteral (" | ")) << "\", MSKMS \"" << m.b.join (QStringLiteral (" | ")) << "\"");
        if (nbmFsk441Active ()) nbmFsk441GenMsgs ();
      });
    ui->menuTools->addAction (act);
    // prova a vista: NBM_TEST_GUI e NBM_MS_MACROS_GRAB=foto.png aprono la finestra e la fotografano
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_MS_MACROS_GRAB"))
      QTimer::singleShot (8000, this, [this] {
          auto * d = new NbmMsMacrosDialog {m_settings, this};
          d->setAttribute (Qt::WA_DeleteOnClose);
          d->show ();
          QTimer::singleShot (1500, d, [this, d] {
              auto const file = qEnvironmentVariable ("NBM_MS_MACROS_GRAB");
              LOG_INFO ("Macro MS: foto della finestra " << file << " " << (d->grab ().save (file) ? "fatta" : "NON fatta"));
              if (auto * b = findChild<QPushButton *> (QStringLiteral ("nbmMsMacrosButton")))
                LOG_INFO ("Macro MS: pulsante " << (b->isVisible () ? "visibile" : "nascosto") << ", " << (b->isEnabled () ? "acceso" : "spento"));
              d->close ();
            });
        });
  }

  // G4 popup 6: importazione da MSHV-IC8TEM voce per voce (menu File)
  // IC8TEM-Claude (4/12, import impostazioni): la voce del menu ora apre l'importazione unica da
  // WSJT-X / JTDX / MSHV (copie di sicurezza, anteprima, prefill delle Impostazioni);
  // nbmImportMshv resta per la prova NBM_MSHV_DEMO
  {
    auto * act = new QAction {tr ("Import settings from WSJT-X / JTDX / MSHV…"), this};
    act->setObjectName (QStringLiteral ("nbmActImportSettings"));   // IC8TEM-Claude (5/12, menu ad albero)
    connect (act, &QAction::triggered, this, [this] {
        if (nbm::SettingsImportDialog::run (this, m_config, m_settings)) ui->actionSettings->trigger ();
      });
    ui->menuFile->insertAction (ui->menuFile->actions ().value (0), act);
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_MSHV_DEMO"))
      QTimer::singleShot (5000, this, [this] {nbmImportMshv ();});
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_PREFILL_DEMO"))
      QTimer::singleShot (5000, this, [this] {
          m_config.nbm_set_prefill ({{"callsign", "IC8TEM"}, {"grid", "JN70CN"}, {"ptt", "CAT"}, {"cat_baud", "19200"}});
          ui->actionSettings->trigger ();
        });
  }

  // D3: Q65 Pile-up dal menu Decodifica (in WSJT-X: Ctrl+clic destro sul pulsante Q65)
  {
    auto * act = new QAction {tr ("Q65 Pile-up (EME DXpedition)"), this};
    act->setObjectName (QStringLiteral ("nbmActQ65Pileup"));   // IC8TEM-Claude (5/12, menu ad albero)
    connect (act, &QAction::triggered, this, [this] {
        // IC8TEM-Claude (11/12, voce 270): con Q65 bloccato prima il popup; annullato, il Pile-up non si accende
        if (!nbmExpEnsureUnlocked (QStringLiteral ("Q65"))) return;
        if (m_specOp != SpecOp::Q65_PILEUP)
          {
            m_q65PileupCopiedLastRxCall.clear ();
            m_q65PileupCopiedCallers.clear ();
          }
        m_config.setSpecial_Q65_Pileup ();
        m_specOp = m_config.special_op_id ();
        on_actionQ65_triggered ();
        LOG_INFO ("Q65 Pile-up acceso dal menu Decodifica");
        refreshPileupList ();
      });
    ui->menuDecode->addAction (act);
    // Multi Answer (M1, M2, M4) e le sue opzioni
    m_nbmMa.load (m_settings);
    m_nbmMaAct = new QAction {tr ("Multi Answer"), this};
    m_nbmMaAct->setCheckable (true);
    m_nbmMaAct->setToolTip (tr ("Answers in turn whoever calls me after my CQ, without CQ in between (MSHV protocol)"));
    connect (m_nbmMaAct, &QAction::toggled, this, [this] (bool on) {nbmMaSet (on); nbmRefreshMockup ();});
    m_nbmFt8Menu->addAction (m_nbmMaAct);   // menù FT8/FT4 (prima in Decodifica)
    auto * maOpts = new QAction {tr ("Multi Answer options…"), this};
    connect (maOpts, &QAction::triggered, this, [this] {
        auto * d = new nbm::MultiAnswerDialog {&m_nbmMa, this};
        d->setAttribute (Qt::WA_DeleteOnClose);
        connect (d, &nbm::MultiAnswerDialog::changed, this, [this] {m_nbmMa.save (m_settings); nbmMaRefresh ();});
        d->show ();
      });
    m_nbmFt8Menu->addAction (maOpts);   // menù FT8/FT4 (prima in Decodifica)
    maOpts->setObjectName (QStringLiteral ("nbmActMaOptions"));   // IC8TEM-Claude (7/12): anche nel menu ☰ della vista compatta
    connect (m_wideGraph.data (), &WideGraph::nbmMarkClicked, this, &MainWindow::nbmMaMarkClicked);
    // D9 (1/12 20:20): FT8 in tre tempi, fase tardiva sullo stesso audio nel periodo successivo
    m_nbmLateAct = new QAction {tr ("FT8/FT4 late phase (3rd decode: beta8, MSHV, Decodium)"), this};
    m_nbmLateAct->setCheckable (true);
    m_nbmLateAct->setToolTip (tr ("After the final decode, the same audio is decoded again during the next period by a "
                                  "separate decoder; new lines arrive marked L (late), only after the anti-false filter, "
                                  "and never start the auto-sequence. Skipped automatically when the PC has no spare time."));
    m_nbmLateAct->setChecked (m_settings->value ("NBM/Late/On", true).toBool ());
    connect (m_nbmLateAct, &QAction::toggled, this, [this] (bool on) {
        m_settings->setValue ("NBM/Late/On", on);
        LOG_INFO ("FASE TARDIVA " << (on ? "accesa" : "spenta") << " dal menu Decodifica");
      });
    ui->menuDecode->addAction (m_nbmLateAct);
    // IC8TEM-Claude (11/12, voce 253, IC8TEM: «da 250 a 255», JTDX 2.2.160 «Use Rig Rx bw info»)
    {
      auto * rxbw = new QAction {tr ("FT8/FT4: decode only inside the radio RX filter"), this};
      rxbw->setObjectName (QStringLiteral ("nbmActRigRxBw"));
      rxbw->setCheckable (true);
      rxbw->setToolTip (tr ("FT8/FT4 look for signals only inside the RX filter the radio reports (TCI radios: SunSDR, "
                            "ExpertSDR...): no candidates where the radio lets nothing through, less CPU on slow PCs. Off by "
                            "default: with a narrow filter the stations outside it are not decoded. Without a filter from the "
                            "radio (Hamlib CAT gives only the width, not where it sits) it decodes as before."));
      rxbw->setChecked (m_settings->value ("NBM/UseRigRxBw", false).toBool ());
      connect (rxbw, &QAction::toggled, this, [this] (bool on) {
          m_settings->setValue ("NBM/UseRigRxBw", on);
          LOG_INFO ("Decodifica solo dentro il filtro RX della radio " << (on ? "accesa" : "spenta") << " (voce 253)");
        });
      ui->menuDecode->addAction (rxbw);
    }
    // solo per le prove senza radio: NBM_LATE_SELFTEST=<wav FT8> fa girare la fase tardiva su quel periodo
    if (qEnvironmentVariableIsSet ("NBM_LATE_SELFTEST"))
      QTimer::singleShot (1500, this, [this] {
          QFile f {qEnvironmentVariable ("NBM_LATE_SELFTEST")};
          if (!f.open (QIODevice::ReadOnly)) return;
          f.seek (44);
          auto const b = f.readAll ();
          m_nbmLateBuf = QVector<short> (reinterpret_cast<short const *> (b.constData ()),
                                         reinterpret_cast<short const *> (b.constData ()) + b.size () / 2);
          m_nbmLateUtc = QFileInfo {f.fileName ()}.baseName ().right (6);
          m_nbmLateSnapMs = QDateTime::currentMSecsSinceEpoch ();
          m_nbmLateMode = m_mode;
          m_nbmLatePending = true;
          nbmLateMaybeStart ();
        });
    if (m_settings->value ("NBM/MultiAnswer/On", false).toBool ()) m_nbmMaAct->setChecked (true);
    // solo per le schermate di prova: NBM_MA_DEMO=<png> riempie slot e coda e salva il waterfall
    if (qEnvironmentVariableIsSet ("NBM_MA_DEMO"))
      QTimer::singleShot (2500, this, [this] {
          m_nbmMaOn = true;
          m_nbmMa.tries = 4;
          NbmMaSlot a; a.call = "LY1NM"; a.state = 1;
          NbmMaSlot b; b.call = "RA9FEL"; b.state = 0; b.tries = 1;
          NbmMaSlot c; c.call = "BI6LWM"; c.state = 2;
          m_nbmMaSlots = {a, b, c};
          m_nbmMaTxMsgs = {qMakePair (QString {"LY1NM IC8TEM RR73"}, 419), qMakePair (QString {"RA9FEL IC8TEM -07"}, 904),
                           qMakePair (QString {"BI6LWM IC8TEM 73"}, 1601)};
          NbmMaEntry e1; e1.call = "RV9WJP"; e1.hz = 221;
          NbmMaEntry e2; e2.call = "JH2BJL"; e2.hz = 1817;
          NbmMaEntry e3; e3.call = "VK1GWC"; e3.hz = 2310;
          m_nbmMaQueue = {e1, e2, e3};
          m_wideGraph->show ();
          nbmMaRefresh ();
          QTimer::singleShot (2500, this, [this] {m_wideGraph->grab ().save (qEnvironmentVariable ("NBM_MA_DEMO"));});
        });
    // solo per le schermate di prova (NBM_TEST_GUI + NBM_PILEUP_DEMO): Q65 Pile-up con chiamanti finti
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_TXLIMIT_DEMO"))
      QTimer::singleShot (5000, this, [this] {nbmTxLimitsOk ();});
    // IC8TEM-Claude (9/12, voce 8): solo per le schermate di prova (NBM_TEST_GUI + NBM_CALLSME_DEMO): righe finte in
    // Attivita' di banda, due mi chiamano e poi scorrono via -> striscia «chi mi chiama» in cima
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_CALLSME_DEMO"))
      QTimer::singleShot (3000, this, [this] {
          auto const me = m_config.my_callsign ().isEmpty () ? QStringLiteral ("IC8TEM") : m_config.my_callsign ();
          nbm::currentDxCall () = QStringLiteral ("DL1ABC");
          auto const show = [this, &me] (QString const& line) {
              ui->decodedTextBrowser->displayDecodedText (DecodedText {line}, me, m_mode, m_config.DXCC (), m_logBook,
                                                          m_currentBandPeriod, m_config.ppfx ());
            };
          ui->decodedTextBrowser->new_period ();
          show (QStringLiteral ("120000 -08  0.2  712 ~  ") + me + QStringLiteral (" K1ABC FN42"));
          show (QStringLiteral ("120000 -15  0.1 1405 ~  ") + me + QStringLiteral (" DL1ABC -12"));
          static char const * const others[] {"CQ EA3XYZ JN11", "CQ DX JA1AAA PM95", "F5ABC OH2BH KP20", "CQ SP9ABC KN09",
                                              "G4ABC W1AW R-05", "CQ VK3UM QF22", "I0ABC ON4XX RR73", "CQ LZ1AA KN12"};
          for (int p = 0; p < 3; ++p)
            {
              ui->decodedTextBrowser->new_period ();
              for (int i = 0; i < 8; ++i)
                show (QStringLiteral ("12%1%2 -%3  0.1 %4 ~  %5").arg (p + 1, 2, 10, QLatin1Char {'0'}).arg (15 * (i % 4), 2, 10, QLatin1Char {'0'})
                      .arg (10 + i, 2).arg (300 + 250 * i, 4).arg (QString::fromLatin1 (others[i])));
            }
        });
    // IC8TEM-Claude (10/12, voce 109, foto IU1TKT/IW1DQS): solo per le prove (NBM_TEST_GUI + NBM_BAND_DEMO): righe lunghe
    // in Attivita' di banda (nominativi composti, paesi lunghi, una a me) per vedere il taglio a destra e il pallino
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_BAND_DEMO"))
      QTimer::singleShot (3000, this, [this] {
          auto const me = m_config.my_callsign ().isEmpty () ? QStringLiteral ("IC8TEM") : m_config.my_callsign ();
          static char const * const msgs[] {"CQ W1AW FN31", "CQ DX UA0ABC PO02", "CQ NA VE3/DL1ABCD/P", "<PJ4/K1ABC> W9XYZ R-12",
                                            "CQ ZS6ABC KG33", "LU1ABC PY2XYZ/P GG66", "CQ 3D2AG RH91", "<VP2V/W9ABC> OH2BH RR73",
                                            "CQ POTA KH6/KL7ABC/P", "JA1AAA VK3UM QF22"};
          // voce 322 (IC8TEM: «simulare di leggere anche 30-40 decodifiche con carattere courier-new 10»): NBM_BAND_DEMO=N
          // periodi da 11 righe (di serie 2; con 3 sono 33 righe)
          int const periods = std::max (2, std::min (9, qEnvironmentVariableIntValue ("NBM_BAND_DEMO")));
          for (int p = 0; p < periods; ++p)
            {
              ui->decodedTextBrowser->new_period ();
              int const n = int (sizeof msgs / sizeof msgs[0]);
              for (int i = 0; i < n; ++i)
                ui->decodedTextBrowser->displayDecodedText (
                    DecodedText {QStringLiteral ("12%1%2 -%3  0.1 %4 ~  %5").arg (p + 1, 2, 10, QLatin1Char {'0'}).arg (15 * (i % 4), 2, 10, QLatin1Char {'0'})
                                 .arg (8 + i, 2).arg (300 + 230 * i, 4).arg (QString::fromLatin1 (msgs[i]))},
                    me, m_mode, m_config.DXCC (), m_logBook, m_currentBandPeriod, m_config.ppfx ());
              ui->decodedTextBrowser->displayDecodedText (DecodedText {QStringLiteral ("12%1%2 -06  0.1  610 ~  ").arg (p + 1, 2, 10, QLatin1Char {'0'}).arg (45)
                                                                       + me + QStringLiteral (" VE3/DL1ABCD/P -12")},
                                                          me, m_mode, m_config.DXCC (), m_logBook, m_currentBandPeriod, m_config.ppfx ());
            }
        });
    // IC8TEM-Claude (9/12, voce 40): solo per le prove (NBM_TEST_GUI + NBM_TXCALLSME_DEMO): due righe a me nel periodo
    // appena passato -> righe sotto «TX 00/30» (la voce viene accesa nelle impostazioni del rig-name di prova)
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_TXCALLSME_DEMO"))
      QTimer::singleShot (3500, this, [this] {
          if (auto * a = findChild<QAction *> (QStringLiteral ("nbmActTxCallsMe"))) a->setChecked (true);
          auto const me = m_config.my_callsign ().isEmpty () ? QStringLiteral ("IC8TEM") : m_config.my_callsign ();
          nbm::currentDxCall () = QStringLiteral ("DL1ABC");
          int const tr = m_TRperiod > 0 ? int (m_TRperiod) : 15;
          int const now = nbm::clockfix::nowUtc ().time ().msecsSinceStartOfDay () / 1000;
          int const t = ((now - now % tr - tr) % 86400 + 86400) % 86400;
          auto const hms = QTime {0, 0}.addSecs (t).toString (QStringLiteral ("hhmmss"));
          ui->decodedTextBrowser->new_period ();
          for (auto const& m : {QStringLiteral (" -08  0.2  712 ~  CQ EA3XYZ JN11"), QStringLiteral (" -14  0.2 1512 ~  ") + me + QStringLiteral (" SP9HWY JO90"),
                                QStringLiteral (" -11  0.1 1830 ~  F5ABC OH2BH KP20"), QStringLiteral (" -06  0.1  610 ~  ") + me + QStringLiteral (" DL1ABC -12")})
            ui->decodedTextBrowser->displayDecodedText (DecodedText {hms + m}, me, m_mode, m_config.DXCC (), m_logBook,
                                                        m_currentBandPeriod, m_config.ppfx ());
        });
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_PILEUP_DEMO"))
      QTimer::singleShot (4000, this, [this, act] {
          act->trigger ();
          nbmShowPileup ({"0412  -24  K1JT  FN20", "0413  -21  DL7APA  JO62 #", "0413  -26  JA6XED  PM53",
                          "0414  -19  OZ1LPR  JO55", "0414  -27  VK3UM  QF22"});
        });
    // IC8TEM-Claude (10/12, voce 132): solo per le prove (NBM_TEST_GUI + NBM_HSCROLL_DEMO, con NBM_CALLSME_DEMO): la
    // barra orizzontale di Attivita' di banda trascinata a destra (come in JTDX, che la ricordava), poi un periodo nuovo
    // con righe lunghe -> le righe devono ripartire da sinistra (ora e dB) e la striscia «mi chiamano» restare al suo posto
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_HSCROLL_DEMO"))
      QTimer::singleShot (4000, this, [this] {
          auto * h = ui->decodedTextBrowser->horizontalScrollBar ();
          auto const me = m_config.my_callsign ().isEmpty () ? QStringLiteral ("IC8TEM") : m_config.my_callsign ();
          ui->decodedTextBrowser->new_period ();
          ui->decodedTextBrowser->insertLineSpacer ("------ 2026-12-10 - 06:58:15 UTC - 15m - FT8 ------");
          static char const * const msgs[] {"R9WXK R2ZJJ +05", "CQ IU8PYW JN71", "R9WXK 5B4ATR KM64", "CQ POTA KH6/KL7ABC/P",
                                            "<PJ4/K1ABC> W9XYZ R-12", "CQ NA VE3/DL1ABCD/P"};
          for (int i = 0; i < 6; ++i)
            {
              h->setValue (h->maximum ());
              ScrollBarPosition (h->maximum ());   // come il trascinamento della barra
              ui->decodedTextBrowser->displayDecodedText (
                  DecodedText {QStringLiteral ("065815 -%1  0.2 %2 ~  %3").arg (5 + i, 2).arg (635 + 230 * i, 4)
                               .arg (QString::fromLatin1 (msgs[i]))},
                  me, m_mode, m_config.DXCC (), m_logBook, m_currentBandPeriod, m_config.ppfx ());
              if (m_position != 0) h->setValue (m_position);   // il ripristino di JTDX dopo le decodifiche
            }
          LOG_INFO ("voce 132: barra orizzontale " << h->value () << " su " << h->maximum ());
        });
  }

  // C7: elenchi Ricercati (W&P) e DXpedition (menu Strumenti)
  {
    nbm::wantedList ().entries = m_settings->value ("NBM/Wanted").toStringList ();
    nbmDxcalApply ();   // voce 235: DXpedition scritte a mano + quelle in corso dal calendario DXCAL (se accese)
    auto * act = new QAction {tr ("Wanted (W&P) and DXpedition lists…"), this};
    m_nbmFt8Menu->addAction (act);   // menù FT8/FT4 (prima in Strumenti)
    connect (act, &QAction::triggered, this, [this] {
        QDialog dlg {this};
        dlg.setWindowTitle (tr ("Wanted and DXpedition"));
        auto * v = new QVBoxLayout {&dlg};
        // IC8TEM-Claude (4/12, JTDX-2): ora anche i locatori di 4 caratteri
        auto * help = new QLabel {tr ("One entry per line: a callsign (K1ABC), a prefix with an asterisk (3Y*), "
                                      "a DXCC entity in quotes (\"Bouvet\") or a 4-character locator (JN70). Their decodes "
                                      "get the Wanted or DXpedition colour (Settings › Colors)."), &dlg};
        help->setWordWrap (true);
        v->addWidget (help);
        auto * h = new QHBoxLayout;
        auto * wl = new QVBoxLayout;
        wl->addWidget (new QLabel {tr ("Wanted (W&P)"), &dlg});
        auto const wantedAtOpen = nbm::wantedList ().entries;   // copia per il confronto al Salva
        auto * wanted = new QPlainTextEdit {wantedAtOpen.join ('\n'), &dlg};
        wl->addWidget (wanted);
        auto * dl = new QVBoxLayout;
        dl->addWidget (new QLabel {tr ("DXpedition"), &dlg});
        // IC8TEM-Claude (11/12, voce 235): nel riquadro solo quelle scritte a mano; quelle del calendario sotto
        auto * dxp = new QPlainTextEdit {m_settings->value ("NBM/DXpeditions").toStringList ().join ('\n'), &dlg};
        dl->addWidget (dxp);
        h->addLayout (wl);
        h->addLayout (dl);
        v->addLayout (h, 1);
        // IC8TEM-Claude (4/12, JTDX-2): come «Clear callsign/grid at logging» di JTDX, ma una sola casella
        auto * clearAtLog = new QCheckBox {tr ("Remove an entry from the Wanted list when its QSO is logged "
                                               "(callsign, country, locator; prefixes with * stay)"), &dlg};
        clearAtLog->setChecked (m_settings->value ("NBM/WantedClearAtLog", true).toBool ());
        v->addWidget (clearAtLog);
        // IC8TEM-Claude (9/12, voce 6): chiamata automatica come l'autocall di JTDX (widgets/mainwindow_nbmwanted.cpp)
        auto * autoCall = new QCheckBox {tr ("Call a Wanted station automatically when it calls CQ "
                                             "(only with Enable Tx already on and no QSO in progress)"), &dlg};
        autoCall->setObjectName (QStringLiteral ("nbmWantedAutoCall"));   // per NBM_WANTED_TEST (prova a vista)
        autoCall->setChecked (m_settings->value ("NBM/WantedAutoCall", false).toBool ());
        v->addWidget (autoCall);
        // IC8TEM-Claude (11/12, voce 235, idea da Decodium 4 di IU8LMC): DXpedition in corso oggi dal calendario
        // DXCAL (KK7DS, dati NG3K ADXO), aggiunte all'elenco senza scriverle a mano. Spento di serie: niente rete.
        auto * ng = new QGroupBox {tr ("DXpeditions active today (NG3K calendar, DXCAL)"), &dlg};
        auto * ngl = new QVBoxLayout {ng};
        auto * ngUse = new QCheckBox {tr ("Add them to the DXpedition list"), ng};
        ngUse->setChecked (m_settings->value ("NBM/Ng3kUse", false).toBool ());
        auto * ngAuto = new QCheckBox {tr ("Download the calendar once a day (about 12 KB)"), ng};
        ngAuto->setChecked (m_settings->value ("NBM/Ng3kAuto", false).toBool ());
        auto * ngRow = new QHBoxLayout;
        auto * ngNow = new QPushButton {tr ("Update now"), ng};
        auto * ngInfo = new QLabel {ng};
        ngInfo->setWordWrap (true);
        auto showActive = [this, ngInfo] {
            QFile f {m_config.writeable_data_dir ().absoluteFilePath (QStringLiteral ("dxcal.ics"))};
            QStringList calls;
            if (f.open (QIODevice::ReadOnly) && f.size () < 2000000)
              calls = nbm::dxcal::activeCalls (nbm::dxcal::parse (QString::fromUtf8 (f.readAll ())),
                                               QDateTime::currentDateTimeUtc ().date ());
            auto const last = m_settings->value ("NBM/Ng3kLast").toDateTime ();
            ngInfo->setText (!last.isValid () ? tr ("Never downloaded.")
                             : tr ("Updated %1 UTC. Active today: %2").arg (last.toString (QStringLiteral ("yyyy-MM-dd hh:mm")),
                                                                            calls.isEmpty () ? tr ("none") : calls.join (QStringLiteral (", "))));
          };
        showActive ();
        connect (ngNow, &QPushButton::clicked, &dlg, [this, ngNow, ngInfo] {
            ngNow->setEnabled (false);
            ngInfo->setText (tr ("Downloading…"));
            nbmDxcalDownload (true);
          });
        connect (this, &MainWindow::nbmDxcalUpdated, &dlg, [ngNow, showActive] (QString const&) {
            ngNow->setEnabled (true);
            showActive ();
          });
        ngRow->addWidget (ngNow);
        ngRow->addWidget (ngInfo, 1);
        ngl->addWidget (ngUse);
        ngl->addWidget (ngAuto);
        ngl->addLayout (ngRow);
        v->addWidget (ng);
        auto * bb = new QDialogButtonBox {QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dlg};
        connect (bb, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
        connect (bb, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
        v->addWidget (bb);
        dlg.resize (520, 380);
        if (dlg.exec () != QDialog::Accepted) return;
        m_settings->setValue ("NBM/WantedClearAtLog", clearAtLog->isChecked ());
        m_settings->setValue ("NBM/WantedAutoCall", autoCall->isChecked ());
        // IC8TEM-Claude (4/12, JTDX-2): un QSO loggato mentre la finestra era aperta (AutoLog, exec
        // annidato) puo' aver gia' tolto delle voci: non rimetterle con la copia vecchia del riquadro
        QStringList goneMeanwhile;
        for (auto const& e : wantedAtOpen)
          if (!nbm::wantedList ().entries.contains (e)) goneMeanwhile << e.trimmed ();
        nbm::wantedList ().entries = nbm::CallList::parse (wanted->toPlainText ());
        for (auto const& e : goneMeanwhile)
          nbm::wantedList ().entries.removeAll (e);
        m_settings->setValue ("NBM/Wanted", nbm::wantedList ().entries);
        m_settings->setValue ("NBM/DXpeditions", nbm::CallList::parse (dxp->toPlainText ()));
        m_settings->setValue ("NBM/Ng3kUse", ngUse->isChecked ());
        m_settings->setValue ("NBM/Ng3kAuto", ngAuto->isChecked ());
        nbmDxcalApply ();   // voce 235: a mano + calendario
        LOG_INFO ("Ricercati: " << nbm::wantedList ().entries.size () << " voci, DXpedition: "
                  << nbm::dxpeditionList ().entries.size () << " voci");
      });
  }

  // importazione dei QSO (File) e popup di primo avvio
  {
    auto * sub = new QMenu {tr ("Import QSOs"), this};
    sub->setObjectName (QStringLiteral ("nbmMenuImportQso"));   // IC8TEM-Claude (5/12, menu ad albero)
    connect (sub->addAction (tr ("From the QLog database…")), &QAction::triggered, this, [this] {nbmImportQsosDialog (0);});
    connect (sub->addAction (tr ("From the Log4OM 2 database…")), &QAction::triggered, this, [this] {nbmImportQsosDialog (1);});
    connect (sub->addAction (tr ("From the KLog database…")), &QAction::triggered, this, [this] {nbmImportQsosDialog (4);});
    connect (sub->addAction (tr ("From the PyQSO database…")), &QAction::triggered, this, [this] {nbmImportQsosDialog (5);});
    connect (sub->addAction (tr ("From CQRLOG…")), &QAction::triggered, this, [this] {nbmImportQsosDialog (3);});
    connect (sub->addAction (tr ("From another SQLite logbook…")), &QAction::triggered, this, [this] {nbmImportQsosDialog (6);});
    connect (sub->addAction (tr ("From an ADIF file (any logbook)…")), &QAction::triggered, this, [this] {nbmImportQsosDialog (2);});
    ui->menuFile->insertMenu (ui->menuFile->actions ().value (1), sub);
    // IC8TEM-Claude (7/12, bozzetto approvato, IC8TEM: «puoi copiare il sistema di log di mshv-ic8tem»): finestra Log
    {
      auto * logAct = new QAction {tr ("Log…"), this};
      logAct->setObjectName (QStringLiteral ("nbmActLogWindow"));
      logAct->setShortcut (QKeySequence {QStringLiteral ("Ctrl+Shift+G")});
      logAct->setToolTip (tr ("QSO log as in MSHV-IC8TEM: find, edit, add, delete, duplicates, statistics, ADIF/Cabrillo/EDI export"));
      connect (logAct, &QAction::triggered, this, [this] {
          if (m_nbmLogWindow) {m_nbmLogWindow->reload (); m_nbmLogWindow->show (); m_nbmLogWindow->raise (); m_nbmLogWindow->activateWindow (); return;}
          nbm::LogWindow::Hooks h;
          h.logChanged = [this] {m_logBook.rescan (); LOG_INFO ("Log cambiato dalla finestra Log: «gia' lavorato» riletto");};
          h.fictChanged = [this] {nbmApplyLogFilter ();};
          // IC8TEM-Claude (7/12, voce 57): invio dei QSO scelti a Club Log, QRZ, eQSL o LoTW
          h.upload = [this] (int target, QStringList records) {
              if (!m_nbmBatchUpload)
                {
                  m_nbmBatchUpload = new nbm::LogBatchUpload {&m_network_manager, m_settings, this};
                  connect (m_nbmBatchUpload.data (), &nbm::LogBatchUpload::finished, this, [this] (QString t, bool ok, QString d) {
                      showStatusMessage (tr ("Log upload %1: %2").arg (t, ok ? tr ("ok") + " — " + d : tr ("failed — %1").arg (d)));
                      QMessageBox::information (m_nbmLogWindow ? static_cast<QWidget *> (m_nbmLogWindow.data ()) : this,
                                                tr ("Log upload %1").arg (t), ok ? d : tr ("failed — %1").arg (d));
                    });
                }
              m_nbmBatchUpload->upload (nbm::LogBatchUpload::Target (qBound (0, target, 3)), records, m_config.my_callsign (),
                                        m_nbmLogWindow ? static_cast<QWidget *> (m_nbmLogWindow.data ()) : this);
            };
          h.importOther = [this] (int) {
              if (auto * m = findChild<QMenu *> (QStringLiteral ("nbmMenuImportQso"))) m->exec (QCursor::pos ());
            };
          h.myCall = [this] {return m_config.my_callsign ();};
          h.myGrid = [this] {return m_config.my_grid ();};
          m_nbmLogWindow = new nbm::LogWindow {m_config.adif_log_file_path (), m_settings, h, this};
          m_nbmLogWindow->show ();
        });
      ui->menuFile->insertAction (ui->menuFile->actions ().value (1), logAct);
      addAction (logAct);
      // IC8TEM-Claude (9/12, voce 56): prova a vista senza mani, come NBM_FILTER_GRAB: con NBM_TEST_GUI,
      // NBM_LOGWIN_GRAB=<file.png> apre la finestra Log dopo 6 s, la salva 1,5 s dopo e la chiude
      if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_LOGWIN_GRAB"))
        QTimer::singleShot (6000, this, [this, logAct] {
            logAct->trigger ();
            QTimer::singleShot (1500, this, [this] {
                if (!m_nbmLogWindow) return;
                auto const file = qEnvironmentVariable ("NBM_LOGWIN_GRAB");
                // NBM_LOGWIN_TIP: apre anche il fumetto del campo data e lo mette nella foto
                auto * when = m_nbmLogWindow->findChild<QLineEdit *> (QStringLiteral ("nbmFictWhen"));
                if (qEnvironmentVariableIsSet ("NBM_LOGWIN_TIP") && when)
                  {
                    QToolTip::showText (when->mapToGlobal (QPoint {when->width () / 2, when->height () + 4}), when->toolTip (), when);
                    QTimer::singleShot (900, this, [this, file] {
                        if (!m_nbmLogWindow) return;
                        QPixmap const win = m_nbmLogWindow->grab ();
                        QWidget * tip = nullptr;
                        for (auto * w : QApplication::topLevelWidgets ())
                          if (w->inherits ("QTipLabel") && w->isVisible ()) tip = w;
                        QRect all {m_nbmLogWindow->mapToGlobal (QPoint {0, 0}), win.size () / win.devicePixelRatio ()};
                        if (tip) all = all.united (tip->geometry ());
                        QPixmap shot {all.size ()};
                        shot.fill (Qt::white);
                        QPainter p {&shot};
                        p.drawPixmap (m_nbmLogWindow->mapToGlobal (QPoint {0, 0}) - all.topLeft (), win);
                        if (tip) p.drawPixmap (tip->geometry ().topLeft () - all.topLeft (), tip->grab ());
                        p.end ();
                        bool const ok = shot.save (file);
                        LOG_INFO ("Finestra Log: foto di prova col fumetto " << (tip ? "aperto" : "NON aperto") << (ok ? ", salvata in " : ", NON salvata in ") << file.toStdString ());
                        QToolTip::hideText ();
                        m_nbmLogWindow->close ();
                      });
                    return;
                  }
                bool const ok = m_nbmLogWindow->grab ().save (file);
                LOG_INFO ("Finestra Log: foto di prova " << (ok ? "salvata in " : "NON salvata in ") << file.toStdString ());
                m_nbmLogWindow->close ();
              });
          });
    }
    // #18: riconfigurazione guidata a step (non azzera niente)
    auto * wiz = new QAction {tr ("Guided reconfiguration…"), this};
    wiz->setObjectName (QStringLiteral ("nbmActGuidedReconfig"));   // IC8TEM-Claude (5/12, menu ad albero)
    connect (wiz, &QAction::triggered, this, [this] {nbmReinitWizard ();});
    ui->menuFile->insertAction (ui->menuFile->actions ().value (2), wiz);
    // IC8TEM-Claude (10/12, voce 147, IU5HIU: «un parametro che forza il setup»): --force-setup riapre il primo avvio
    // una volta sola: tolta dall'ambiente, non si ripresenta al cambio di configurazione (la finestra si ricrea)
    // ne' nei processi avviati dopo
    bool const nbmForceSetup = qEnvironmentVariableIsSet ("NBM_FORCE_SETUP");
    if (nbmForceSetup)
      {
        qunsetenv ("NBM_FORCE_SETUP");
        LOG_INFO ("--force-setup: finestra del primo avvio riaperta");
      }
    if (nbmForceSetup || (!m_settings->value ("NBM/FirstRunDone", false).toBool ()
        && !(QStandardPaths::isTestModeEnabled () && !qEnvironmentVariableIsSet ("NBM_TEST_GUI"))))
      QTimer::singleShot (2500, this, &MainWindow::nbmFirstRun);
  }

  // test di collaudo automatici: al primo avvio di ogni versione installata e dal menu Aiuto
  {
    auto * act = new QAction {tr ("Acceptance tests"), this};
    act->setObjectName (QStringLiteral ("nbmActAcceptance"));   // IC8TEM-Claude (5/12, menu ad albero)
    ui->menuHelp->insertAction (ui->menuHelp->actions ().value (0), act);
    connect (act, &QAction::triggered, this, [this] {nbmRunSelfTest (true);});
    if (m_settings->value ("NBM/SelfTestVersion").toString () != QStringLiteral (NBM_VERSION_STR)
        && !(QStandardPaths::isTestModeEnabled () && !qEnvironmentVariableIsSet ("NBM_TEST_GUI")))
      QTimer::singleShot (8000, this, [this] {nbmRunSelfTest (false);});
  }

  // JTDX in parallelo per i collaudi (30/11): lo apre NBMODES con una copia della configurazione
  // senza CAT ne' PTT; le sue decodifiche finiscono nel registro e vengono confrontate periodo per periodo
  {
    m_nbmJtdxAct = new QAction {tr ("JTDX in parallel (comparison)"), this};
    m_nbmJtdxAct->setCheckable (true);
    m_nbmJtdxAct->setToolTip (tr ("Opens JTDX with a copy of its settings without CAT and PTT, compares its decodes with NBMODES in the verbose log and restores everything on close"));
    ui->menuHelp->insertAction (ui->menuHelp->actions ().value (1), m_nbmJtdxAct);
    connect (m_nbmJtdxAct, &QAction::triggered, this, [this] (bool on) {nbmJtdxParallel (on, true);});
    if (m_settings->value ("NBM/JtdxParallel", false).toBool ()
        && !(QStandardPaths::isTestModeEnabled () && !qEnvironmentVariableIsSet ("NBM_TEST_GUI")))
      QTimer::singleShot (6000, this, [this] {nbmJtdxParallel (true, false);});
  }
  // IC8TEM-Claude (8/12, osservazione O9): MSHV in parallelo, gemella della voce qui sopra (copia senza CAT ne' PTT)
  {
    m_nbmMshvAct = new QAction {tr ("MSHV in parallel (comparison)"), this};
    m_nbmMshvAct->setObjectName (QStringLiteral ("nbmActMshvParallel"));
    m_nbmMshvAct->setCheckable (true);
    m_nbmMshvAct->setToolTip (tr ("Opens a copy of an MSHV installed on this PC without CAT and PTT, compares its decodes with NBMODES in the verbose log and deletes the copy on close"));
    connect (m_nbmMshvAct, &QAction::triggered, this, [this] (bool on) {nbmMshvParallel (on, true);});
    if (m_settings->value ("NBM/MshvParallel", false).toBool ()
        && !(QStandardPaths::isTestModeEnabled () && !qEnvironmentVariableIsSet ("NBM_TEST_GUI")))
      {
        QTimer::singleShot (7000, this, [this] {nbmMshvParallel (true, false);});
        // IC8TEM-Claude (9/12, voce 84): prova senza clic: NBM_MSHVPAR_STOP_S=N spegne il confronto dopo N secondi,
        // come il menu (chiude MSHV e cancella la copia)
        auto const stopS = qEnvironmentVariableIntValue ("NBM_MSHVPAR_STOP_S");
        if (stopS > 0 && qEnvironmentVariableIsSet ("NBM_TEST_GUI"))
          QTimer::singleShot (7000 + stopS * 1000, this, [this] {
              LOG_INFO ("MSHV parallelo: prova NBM_MSHVPAR_STOP_S, spengo come dal menu");
              nbmMshvParallel (false, true);
            });
      }
  }

  // barra di stato di WSJT-X tolta definitivamente: stato RX/TX, ultimo TX, avanzamento del
  // periodo, watchdog, potenza e ROS sono nel riquadro Stato (aggiornato ogni 500 ms)
  statusBar ()->hide ();
  nbmBuildCompact ();   // IC8TEM-Claude (6/12, vista compatta)
  nbmApplyInstanceMark ();   // IC8TEM-Claude (10/12, voce 118): colore dell'istanza anche fuori dalla compatta
  {
    auto * t = new QTimer {this};
    connect (t, &QTimer::timeout, this, [this] {
        nbmRefreshStatusCard ();
        nbmReconnectTick ();       // IC8TEM-Claude (9/12, voce 31): CAT e scheda audio, un tentativo ogni 5 s
        nbmRefreshCompactBar ();   // IC8TEM-Claude (6/12, vista compatta): fa nulla fuori dalla vista compatta
        static int tick = 0;
        if (++tick % 4 == 0) nbmRefreshMockup ();   // ogni 2 s: Code e liste (coda Fox), CAT, PSK Reporter
      });
    t->start (500);
  }

  if (qEnvironmentVariableIsSet ("NBM_LAYOUT_DEBUG"))
    QTimer::singleShot (qEnvironmentVariableIntValue ("NBM_LAYOUT_DEBUG") > 1000 ? qEnvironmentVariableIntValue ("NBM_LAYOUT_DEBUG") : 12000, this, [this] {
        auto dump = [] (char const * n, QWidget * w) {
            if (w) LOG_INFO ("LAYOUTDBG " << n << " h=" << w->height () << " min=" << w->minimumSizeHint ().height ()
                             << " hint=" << w->sizeHint ().height () << " max=" << w->maximumHeight ());
          };
        dump ("qso", m_nbmMock->qsoCard);
        dump ("qsoTop", m_nbmMock->qsoTop);
        dump ("stack", ui->controls_stack_widget);
        dump ("tabs", ui->tabWidget);
        dump ("splitter", ui->decodes_splitter);
        dump ("left0", ui->decodes_splitter->widget (0));
        dump ("dx", ui->DX_controls_widget);
        dump ("page0", ui->controls_stack_widget->widget (0));
        dump ("rightCol", m_nbmMock->rightCol);   // IC8TEM-Claude (4/12, layout banda a tutta altezza)
        dump ("info", m_nbmMock->infoW);   // IC8TEM-Claude (4/12, layout 1.3.13)
        dump ("infoRow", m_nbmMock->infoRowW);
        dump ("more", m_nbmMock->qsoCard ? m_nbmMock->qsoCard->findChild<QWidget *> ("nbmMoreBar") : nullptr);
        dump ("vol", m_nbmMock->volW);
        dump ("scroll", m_nbmMock->qsoScroll);
        dump ("bottomScroll", m_nbmMock->bottomScroll);   // IC8TEM-Claude (4/12, layout 1.3.13)
        dump ("bottom", m_nbmMock->bottomW);
        dump ("window", this);
        LOG_INFO ("LAYOUTDBG finestra minimumSize " << minimumSize ().height () << " layout min " << (layout () ? layout ()->minimumSize ().height () : -1)
                  << " centrale min " << centralWidget ()->minimumSizeHint ().height () << " h " << centralWidget ()->height ());
        // IC8TEM-Claude (9/12, voce 98): vista JTDX, righe Tx e larghezze del divisore
        if (m_nbmMock->jtdxView)
          {
            auto * s = ui->decodes_splitter;
            int minTx = 1 << 20;
            for (QWidget * t : std::initializer_list<QWidget *> {ui->tx1, ui->tx2, ui->tx3, ui->tx4, ui->tx5, ui->tx6}) minTx = std::min (minTx, t->height ());
            auto * filt = findChild<QWidget *> (QStringLiteral ("nbmJtdxFilters"));
            LOG_INFO ("LAYOUTDBG JTDX riga Tx piu' bassa " << minTx << " px (minimo " << ui->tx1->minimumSizeHint ().height ()
                      << "), scheda Tx h=" << ui->tabWidget->height () << " min=" << ui->tabWidget->minimumHeight () << " max="
                      << ui->tabWidget->maximumHeight () << "; banda " << (s->sizes ().value (0)) << " px (max "
                      << (s->widget (0) ? s->widget (0)->maximumWidth () : 0) << "), colonna " << s->sizes ().value (1)
                      << " px (min " << (s->widget (1) ? s->widget (1)->minimumSizeHint ().width () : 0) << "), filtri x="
                      << (filt ? filt->mapTo (s, QPoint {}).x () : -1) << " w=" << (filt ? filt->width () : -1)
                      << " min=" << (filt ? filt->minimumSizeHint ().width () : -1) << ", Frequenza RX h=" << ui->decodedTextBrowser2->height ());
          }
        // IC8TEM-Claude (10/12, voce 104): fascia in alto della vista compatta. «tagliati» elenca i pezzi visibili piu'
        // stretti del loro minimo (la frequenza in tedesco a 960 px prima della correzione): deve restare vuoto
        if (m_nbmMock->compactBar && m_nbmMock->compactBar->isVisible ())
          if (auto * bl = m_nbmMock->compactBar->layout ())
            {
              QStringList cut;
              for (int i = 0; i < bl->count (); ++i)
                if (auto * it = bl->itemAt (i))
                  if (auto * w = it->widget ())
                    if (!w->isHidden () && w->width () < it->minimumSize ().width ())   // minimo del layout: rispetta la misura fissa
                      cut << QStringLiteral ("%1(%2<%3)").arg (w->objectName ().isEmpty () ? QString::fromLatin1 (w->metaObject ()->className ()) : w->objectName ())
                                 .arg (w->width ()).arg (it->minimumSize ().width ());
              auto * fit = m_nbmMock->compactBarFit.data ();
              LOG_INFO ("LAYOUTDBG fascia larga " << m_nbmMock->compactBar->width () << " px, voluta " << bl->sizeHint ().width ()
                        << " (con tutto " << (fit ? fit->widths ().full : -1) << "), scalino " << (fit ? fit->last ().step : -1)
                        << ", nessuna radio " << (m_nbmMock->compactCat && !m_nbmMock->compactCat->isHidden () ? "si'" : "no")
                        << ", livello " << (m_nbmMock->compactLevel && !m_nbmMock->compactLevel->isHidden () ? "si'" : "no")
                        << (m_nbmMock->mshvView ? (m_nbmMock->compactAudio && !m_nbmMock->compactAudio->isHidden () ? " (MSHV dB si')" : " (MSHV dB no)") : "")
                        << ", frequenza " << (m_nbmMock->compactFreq ? m_nbmMock->compactFreq->width () : -1) << "/"
                        << (m_nbmMock->compactFreq ? m_nbmMock->compactFreq->sizeHint ().width () : -1)
                        << ", finestra " << width () << " (minimo " << minimumWidth () << "/" << minimumSizeHint ().width ()
                        << "), tagliati: " << (cut.isEmpty () ? QStringLiteral ("nessuno") : cut.join (' ')));
            }
        // IC8TEM-Claude (9/12, voce 60): colonna destra della vista compatta G19, pezzo per pezzo
        for (auto * l : {static_cast<QLayout *> (m_nbmMock->rightLayout), m_nbmMock->g19Side ? m_nbmMock->g19Side->layout () : nullptr})
          if (l)
            for (int i = 0; i < l->count (); ++i)
              if (auto * it = l->itemAt (i))
                LOG_INFO ("LAYOUTDBG G19 " << (l == m_nbmMock->rightLayout ? "colonna." : "lato.") << i << " "
                          << (it->widget () ? it->widget ()->objectName () : QString {"-"}) << " vuoto=" << it->isEmpty ()
                          << " y=" << it->geometry ().y () << " h=" << it->geometry ().height () << " min=" << it->minimumSize ().height ()
                          << " hfw=" << it->hasHeightForWidth ());
        // IC8TEM-Claude (4/12, layout 1.3.13): larghezze minime delle righe dei comandi e dei volumi,
        // elemento per elemento (solo quelli visibili), per capire chi allarga la scheda
        std::function<void (QLayout *, QString const&, int)> rows = [&rows] (QLayout * l, QString const& path, int depth) {
            if (!l || depth > 3) return;
            for (int i = 0; i < l->count (); ++i)
              {
                auto * it = l->itemAt (i);
                if (!it || it->isEmpty () || it->spacerItem ()) continue;
                QString const name = it->widget () ? it->widget ()->objectName () + "/" + it->widget ()->metaObject ()->className ()
                                                   : it->layout () ? "L:" + it->layout ()->objectName () : QString {"?"};
                LOG_INFO ("LAYOUTDBG riga " << path << "." << i << " " << name << " minW=" << it->minimumSize ().width ()
                          << " minH=" << it->minimumSize ().height ());
                if (it->layout ()) rows (it->layout (), path + "." + QString::number (i), depth + 1);
                else if (it->widget () && it->widget ()->layout () && depth < 2)
                  rows (it->widget ()->layout (), path + "." + QString::number (i), depth + 1);
              }
          };
        if (auto * more = m_nbmMock->qsoCard ? m_nbmMock->qsoCard->findChild<QWidget *> ("nbmMoreBar") : nullptr)
          rows (more->layout (), "comandi", 0);
        if (m_nbmMock->volW) rows (m_nbmMock->volW->layout (), "volumi", 0);
        if (m_nbmMock->qsoV) rows (m_nbmMock->qsoV, "scheda", 2);
        if (auto * ll = m_nbmMock->leftLayout)
          for (int i = 0; i < ll->count (); ++i)
            if (auto * it = ll->itemAt (i))
              LOG_INFO ("LAYOUTDBG sinistra." << i << (it->widget () ? " widget " + it->widget ()->objectName () : it->layout () ? QString {" layout"} : QString {" spazio"})
                        << " vuoto=" << it->isEmpty () << " y=" << it->geometry ().y () << " h=" << it->geometry ().height ()
                        << " hint=" << it->sizeHint ().height ());
        if (m_nbmMock->leftCol && m_nbmMock->qsoCard)
          LOG_INFO ("LAYOUTDBG larghezze: colonna sinistra " << m_nbmMock->leftCol->width () << ", scheda "
                    << m_nbmMock->qsoCard->width () << " (min " << m_nbmMock->needs[0] << "/" << m_nbmMock->needs[1] << "/"
                    << m_nbmMock->needs[2] << "/" << m_nbmMock->needs[3] << "/" << m_nbmMock->needs[4] << "), disposizione " << m_nbmMock->tier << " compattazione " << m_nbmMock->compact
                    << " variante " << m_nbmMock->tall << (m_nbmMock->overflow ? " (scorre anche in orizzontale)" : ""));
        // IC8TEM-Claude (11/12, voce 320): testi e pulsanti della scheda piu' stretti del loro minimo o fuori dalla parte
        // visibile (riquadro che scorre di lato); alla larghezza minima della finestra deve restare «nessuno»
        if (m_nbmMock->qsoCard && m_nbmMock->qsoCard->isVisible ())
          {
            auto const cut = nbm::card::clipped (m_nbmMock->qsoCard);
            LOG_INFO ("LAYOUTDBG scheda dei comandi larga " << m_nbmMock->qsoCard->width () << " px, finestra " << width ()
                      << " (minimo " << minimumWidth () << "/" << minimumSizeHint ().width () << "), tagliati: "
                      << (cut.isEmpty () ? QStringLiteral ("nessuno") : cut.join (' ')));
            // voce 322: per il primo tagliato con un nome, la catena dei contenitori fino alla scheda (larghezza e minimo)
            for (auto const& c : cut)
              {
                auto * w = m_nbmMock->qsoCard->findChild<QWidget *> (c.section (QLatin1Char ('('), 0, 0));
                if (!w) continue;
                QStringList chain;
                for (QWidget * a = w; a && a != m_nbmMock->qsoCard->parentWidget (); a = a->parentWidget ())
                  chain << QStringLiteral ("%1/%2 x=%3 w=%4 min=%5 hint=%6").arg (a->objectName (), QString::fromLatin1 (a->metaObject ()->className ()))
                               .arg (a->x ()).arg (a->width ()).arg (a->minimumWidth ()).arg (a->minimumSizeHint ().width ());
                LOG_INFO ("LAYOUTDBG catena di " << c << ": " << chain.join (QStringLiteral (" < ")));
                break;
              }
          }
        // IC8TEM-Claude (5/12, colonna destra): larghezza della colonna Stato/Code/Decodifica
        if (auto * bs = dynamic_cast<NbmBodySplitter *> (m_nbmMock->bodySplit.data ()))
          LOG_INFO ("LAYOUTDBG colonna destra " << bs->sizes ().value (1) << " px (scelta " << bs->userWidth () << ", minimo "
                    << bs->asideMin () << ", massimo " << bs->capNow () << "; per entrare in altezza la parte principale chiede " << bs->leftNeed () << " px; contenuto min "
                    << (m_nbmMock->aside ? m_nbmMock->aside->minimumSizeHint ().width () : 0) << "), parte principale "
                    << bs->sizes ().value (0) << " px");
        // IC8TEM-Claude (5/12, scelta disposizione): voci del menu e minimo vero del pannello Attivita' di banda
        if (auto * band = ui->decodes_splitter->widget (0))
          LOG_INFO ("LAYOUTDBG menu disposizione: «" << (m_nbmMock->arrBandAct ? m_nbmMock->arrBandAct->text () : QString {})
                    << "» / «" << (m_nbmMock->arrClassicAct ? m_nbmMock->arrClassicAct->text () : QString {})
                    << "»; pannello banda " << band->width () << " px (minimo " << band->minimumWidth () << ")");
      });
  mk.timer = new QTimer {this};
  connect (mk.timer, &QTimer::timeout, this, &MainWindow::nbmRefreshMockup);
  // IC8TEM-Claude (4/12, layout banda a tutta altezza): un cambio di modo cambia la larghezza dei
  // comandi; con le misure in cache il controllo costa solo qualche confronto
  connect (mk.timer, &QTimer::timeout, this, [this] {nbmFitMainArrangementSoon ();});
  mk.timer->start (2000);
  connect (ui->RxFreqSpinBox, QOverload<int>::of (&QSpinBox::valueChanged), this, [this] (int) {nbmRefreshMockup ();});
  nbmRefreshMockup ();
  QTimer::singleShot (0, this, [this] {nbmApplyTooltips ();});
  LOG_INFO ("Finestra principale disposta come il bozzetto Main.dc");
}

// 1/12 (G19): clic su una cifra della frequenza come in JTDX: sinistro = cifra giu', destro = cifra su
// F1: peso in Hz della cifra della frequenza sotto la coordinata x (nel sistema dell'etichetta).
// Ritorna 0 se x non cade su una cifra. Usato sia dal clic (G19) sia dalla rotella (F1).
double MainWindow::nbmFreqDigitWeightAt (int xInLabel) const
{
  auto * lab = ui->labDialFreq;
  auto const text = lab->text ();
  if (text.isEmpty ()) return 0.0;
  QFontMetrics const fm {lab->font ()};
  auto const r = lab->contentsRect ();
  int x = r.left () + lab->margin () + lab->indent ();
  if (lab->alignment () & Qt::AlignHCenter) x = r.left () + (r.width () - fm.horizontalAdvance (text)) / 2;
  else if (lab->alignment () & Qt::AlignRight) x = r.right () - fm.horizontalAdvance (text);
  int hit = -1;
  for (int i = 0; i < text.size (); ++i)
    {
      int const w = fm.horizontalAdvance (text.at (i));
      if (xInLabel >= x && xInLabel < x + w) {hit = i; break;}
      x += w;
    }
  if (hit < 0 || !text.at (hit).isDigit ()) return 0.0;
  QChar const dp = QLocale {}.decimalPoint ();
  int const dot = text.indexOf (dp);
  // peso della cifra in Hz: a sinistra del punto 10^6, 10^7...; a destra 10^5, 10^4...
  if (dot < 0 || hit < dot)
    {
      int n = 0;
      for (int i = hit + 1; i < (dot < 0 ? text.size () : dot); ++i) if (text.at (i).isDigit ()) ++n;
      return std::pow (10.0, 6 + n);
    }
  int n = 0;
  for (int i = dot + 1; i <= hit; ++i) if (text.at (i).isDigit ()) ++n;
  return std::pow (10.0, 6 - n);
}

bool MainWindow::nbmDialDigitClick (QMouseEvent * e)
{
  double const weight = nbmFreqDigitWeightAt (e->pos ().x ());
  auto const text = ui->labDialFreq->text ();
  QChar const dp = QLocale {}.decimalPoint ();
  QString digits;
  for (auto c : text) if (c.isDigit ()) digits += c; else if (c == dp) digits += '.';
  bool ok = false;
  double const mhz = digits.toDouble (&ok);
  if (!ok) return false;
  // IC8TEM-Claude (10/12, IK0NHT: «cliccando vada su ma non giù. Idealmente la cosa migliore è se fosse anche
  // direttamente editabile»): dal tablet il clic destro non c'e'. Clic fuori dalle cifre = si scrive la frequenza.
  if (weight <= 0.0)
    {
      if (e->button () != Qt::LeftButton) return false;
      // revisione: senza separatore delle migliaia (10.368,1 in italiano diventava «10.368,100000», non rileggibile)
      QString cur = QString::number (mhz, 'f', 6);
      while (cur.endsWith ('0') && !cur.endsWith (".0")) cur.chop (1);
      // a fine evento: la finestra di dialogo non parte dentro il filtro degli eventi dell'etichetta
      QTimer::singleShot (0, this, [this, cur] {
          bool okDlg = false;
          QString const s = QInputDialog::getText (this, tr ("Dial frequency"),
                                                   tr ("Frequency in MHz (e.g. 14.074 or 14,074):"),
                                                   QLineEdit::Normal, cur, &okDlg).trimmed ();
          if (!okDlg || s.isEmpty ()) return;
          QString t = s;
          t.remove (' ');
          if (!t.contains ('.')) t.replace (',', '.');   // «14,074»; con il punto la virgola resta e il numero non vale
          bool okNum = false;
          double const v = t.toDouble (&okNum);
          // revisione: «14074» (kHz scritti al posto dei MHz) mandava la radio a 14 GHz. Vale come MHz se cade in una
          // banda della lista; se no come kHz se in kHz cade in una banda; se no solo sotto 1000 MHz (fuori banda)
          auto const inBand = [this] (double hz) {
              auto const b = m_config.bands ()->find (Frequency (qRound64 (hz)));
              return !b.isEmpty () && b != Bands::oob ();
            };
          double hz = 0.0;
          if (okNum && v > 0.0)
            {
              if (inBand (v * 1e6)) hz = v * 1e6;
              else if (inBand (v * 1e3)) hz = v * 1e3;
              else if (v < 1000.0) hz = v * 1e6;
            }
          if (hz <= 0.0)
            {
              showStatusMessage (tr ("Frequency not understood: %1").arg (s));
              return;
            }
          // come la rotella (nbmWheelApply): la cifra scritta e' quella mostrata, corretta (transverter/Doppler)
          qint64 const nf = qRound64 (hz) - qint64 (m_operatingFrequency.correctedRx () - m_operatingFrequency.rx ());
          LOG_INFO ("Frequenza: scritta a mano " << s.toStdString () << " -> " << qRound64 (hz) << " Hz (nominale " << nf << ")");
          if (nf > 0) requestBandChange (Frequency (nf), FrequencyRequestOrigin::User);
        });
      return true;
    }
  // revisione: la cifra mostrata e' corretta (transverter/Doppler), la richiesta va fatta sulla nominale come la rotella
  qint64 const cur = qRound64 (mhz * 1e6) - qint64 (m_operatingFrequency.correctedRx () - m_operatingFrequency.rx ());
  // stesso motivo: meta' alta della cifra = su, meta' bassa = giu' (anche col dito); il clic destro alza come prima
  bool const up = e->button () == Qt::RightButton
    || e->pos ().y () < ui->labDialFreq->contentsRect ().center ().y ();
  qint64 const delta = qint64 (weight) * (up ? 1 : -1);
  qint64 const nf = cur + delta;
  if (nf <= 0) return true;
  LOG_INFO ("Frequenza: clic sulla cifra da " << qint64 (weight) << " Hz, " << cur << " -> " << nf);
  requestBandChange (Frequency (nf), FrequencyRequestOrigin::User);
  return true;
}

// F1: invia alla radio la frequenza impostata con la rotella, 150 ms dopo l'ultimo scatto (un solo QSY).
void MainWindow::nbmWheelApply ()
{
  if (!m_nbmWheelTarget) return;
  Frequency const dial = m_nbmWheelTarget;           // frequenza di dial mostrata (corretta dal transverter)
  m_nbmWheelTarget = 0;
  // riporta all'offset nominale come fa la rotella storica
  Frequency requested = dial;
  requested -= m_operatingFrequency.correctedRx () - m_operatingFrequency.rx ();
  LOG_INFO ("Frequenza: rotella -> " << dial << " Hz di dial (nominale " << requested << ")");
  if (requestNominalFrequencyChange (requested, FrequencyRequestOrigin::User))
    setXIT (ui->TxFreqSpinBox->value ());
}

// 1/12: filtro del log come JTDX (Impostazioni › Generale › Filtro del log)
void MainWindow::nbmApplyLogFilter ()
{
  QString const call = m_settings->value ("NBM/LogUseCurrentCall", false).toBool () ? m_config.my_callsign () : QString {};
  // IC8TEM-Claude (7/12, IC8TEM: azzeramento fittizio della finestra Log «si soprattutto» anche per il gia' lavorato):
  // vale la data piu' recente fra il filtro di Impostazioni › Generale e l'azzeramento fittizio acceso nella finestra Log.
  // 9/12 (voce 56): stessa lettura della data della finestra Log (nbm::parseLogResetUtc)
  auto const from = nbm::logResetFrom (m_settings->value ("NBM/LogFilterFrom").toString (),
                                       m_settings->value ("NBM/Log/FictOn", false).toBool (),
                                       m_settings->value ("NBM/Log/FictWhen").toString ());
  if (nbm::setWorkedFilter (call, from))
    {
      LOG_INFO ("Filtro del log: nominativo " << (call.isEmpty () ? std::string {"tutti"} : call.toStdString ())
                << ", da " << (from.isValid () ? from.toString (Qt::ISODate).toStdString () : std::string {"sempre"}));
      m_logBook.rescan ();
    }
}

// 1/12: fumetti di spiegazione sui comandi della finestra principale che non ne hanno.
// Non sovrascrive quelli esistenti; nel registro dettagliato elenca i comandi visibili ancora senza fumetto.
void MainWindow::nbmApplyTooltips ()
{
  auto tip = [] (QWidget * w, QString const& t) {if (w && w->toolTip ().isEmpty ()) w->setToolTip (t);};
  struct B {QPushButton * b; char const * band;};
  for (auto const& x : {B {ui->pb160, "160 m"}, B {ui->pb80, "80 m"}, B {ui->pb60, "60 m"}, B {ui->pb40, "40 m"},
                        B {ui->pb30, "30 m"}, B {ui->pb20, "20 m"}, B {ui->pb17, "17 m"}, B {ui->pb15, "15 m"},
                        B {ui->pb12, "12 m"}, B {ui->pb10, "10 m"}, B {ui->pb6, "6 m"}, B {ui->pb4, "4 m (70 MHz)"},
                        B {ui->pb8, "8 m (40 MHz)"}, B {ui->pb2, "2 m"}, B {ui->pb70, "70 cm"}, B {ui->pb23, "23 cm"},
                        B {ui->pb13, "13 cm"}, B {ui->pb9, "9 cm"}, B {ui->pb144, "2 m"}, B {ui->pb432, "70 cm"},
                        B {ui->pb50, "6 m"}, B {ui->pb220, "1.25 m"}, B {ui->pb902, "33 cm"}, B {ui->pb5G, "6 cm"},
                        B {ui->pb10G, "3 cm"}, B {ui->pb24G, "1.2 cm"}, B {ui->pbQO100, "QO-100"}})
    tip (x.b, tr ("Go to the %1 band on the frequency of the current mode (frequencies: File › Settings › Frequencies)").arg (QString::fromLatin1 (x.band)));
  tip (ui->tx1, tr ("Message 1: his call, my call and my locator"));
  tip (ui->tx2, tr ("Message 2: report"));
  tip (ui->tx3, tr ("Message 3: R plus report"));
  tip (ui->tx4, tr ("Message 4: RRR or RR73"));
  tip (ui->tx6, tr ("Message 6: CQ (click the text to edit it)"));
  tip (ui->sbNB, tr ("Noise blanker: percentage of the impulses to remove (0 = off)"));
  tip (ui->sbSerialNumber, tr ("Serial number sent in contests"));
  tip (ui->sbF_Low, tr ("Lowest audio frequency searched by the decoder"));
  tip (ui->sbF_High, tr ("Highest audio frequency searched by the decoder"));
  tip (ui->cbWorkDupes, tr ("Also answer stations already worked"));
  tip (ui->cbNoOwnCall, tr ("Do not show the decodes containing my call in Band activity"));
  tip (ui->cbMenus, tr ("Show or hide the menu bar"));
  tip (ui->RoundRobin, tr ("Transmission sequence among the stations (round robin)"));
  tip (ui->WSPRfreqSpinBox, tr ("WSPR transmit audio frequency"));
  for (auto * b : {ui->pbSF1, ui->pbSF2, ui->pbSF3, ui->pbSF4, ui->pbSF5, ui->pbSF6, ui->pbSF7, ui->pbSF8})
    tip (b, tr ("Superfox: choose this slot"));

  // prova senza schermo: NBM_GRAB=<file.png> salva la finestra principale dopo 6 s
  // IC8TEM-Claude (4/12, layout 1.3.13): solo per le prove; NBM_GRAB_SIZE=LxA sceglie la misura
  // (predefinita 1500x950), NBM_GRAB_MAX=1 massimizza invece di ridimensionare. Dopo il cambio si
  // aspettano 8 s (il controllo periodico della disposizione gira ogni 2 s, LAYOUTDBG a 12 s) prima
  // di salvare, cosi' l'immagine mostra la disposizione gia' assestata.
  if (qEnvironmentVariableIsSet ("NBM_GRAB"))
    QTimer::singleShot (5000, this, [this] {
        int w = 1500, h = 950;
        auto const sz = qEnvironmentVariable ("NBM_GRAB_SIZE").split (QLatin1Char ('x'));
        if (sz.size () == 2 && sz[0].toInt () > 0 && sz[1].toInt () > 0)
          {
            w = sz[0].toInt ();
            h = sz[1].toInt ();
          }
        bool const maxi = qEnvironmentVariable ("NBM_GRAB_MAX") == QLatin1String ("1");
        if (maxi)
          showMaximized ();
        else
          {
            if (isMaximized ()) showNormal ();
            resize (w, h);
          }
        LOG_INFO ("Prova NBM_GRAB: finestra " << (maxi ? QStringLiteral ("massimizzata")
                                                 : QStringLiteral ("%1x%2").arg (w).arg (h)));
        // IC8TEM-Claude (5/12, scelta disposizione): solo per le prove (NBM_TEST_GUI), NBM_GRAB_ARR=band o
        // classic sceglie la disposizione dal menu 3 s dopo il cambio di misura, come farebbe l'operatore
        // (cosi' si vede l'avviso «non entra» che compare solo subito dopo la scelta)
        if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_GRAB_ARR"))
          QTimer::singleShot (3000, this, [this] {
              if (!m_nbmMock) return;
              auto const id = qEnvironmentVariable ("NBM_GRAB_ARR");
              QAction * a = id == QLatin1String ("band") ? m_nbmMock->arrBandAct.data ()
                  : id == QLatin1String ("classic") ? m_nbmMock->arrClassicAct.data () : nullptr;
              LOG_INFO ("Prova NBM_GRAB: scelta dal menu " << id.toStdString () << (a ? "" : " (voce non trovata)"));
              if (a && !a->isChecked ()) a->trigger ();
            });
        // IC8TEM-Claude (8/12, voce 67): solo per le prove (NBM_TEST_GUI), NBM_GRAB_VIEW=mshv,normal,... sceglie le voci
        // Vista › Disposizione finestra › Vista normale/compatta/MSHV una dopo l'altra (ogni 2 s, dalla prima a 1 s), come
        // farebbe l'operatore; la foto arriva 4 s dopo l'ultima
        int grabAt = 8000;
        if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_GRAB_VIEW"))
          {
            auto const views = qEnvironmentVariable ("NBM_GRAB_VIEW").split (QLatin1Char (','), Qt::SkipEmptyParts);
            for (int i = 0; i < views.size (); ++i)
              QTimer::singleShot (1000 + 2000 * i, this, [this, id = views[i].trimmed ()] {
                  if (!m_nbmMock) return;
                  QAction * a = id == QLatin1String ("mshv") ? m_nbmMock->viewMshvAct.data ()
                      : id == QLatin1String ("compact") ? m_nbmMock->viewCompactAct.data ()
                      : id == QLatin1String ("jtdx") ? m_nbmMock->viewJtdxAct.data ()
                      : id == QLatin1String ("normal") ? m_nbmMock->viewNormalAct.data ()
                      // O9: anche il modo, per vedere lo spettro o il display MS nella disposizione MSHV
                      : id == QLatin1String ("ft8") ? ui->actionFT8
                      : id == QLatin1String ("ft4") ? ui->actionFT4
                      : id == QLatin1String ("msk144") ? ui->actionMSK144
                      // voce 80: modo Echo per la foto della correzione Own Echo col Tx Shift
                      : id == QLatin1String ("echo") ? ui->actionEcho : nullptr;
                  if (id == QLatin1String ("astro")) {ui->actionAstronomical_data->setChecked (true); return;}   // voce 80: finestra Astro
                  // voce 80: nella finestra Astro Doppler tracking, Own Echo e Tx Shift accesi, come farebbe l'operatore
                  if (id == QLatin1String ("ownecho") && m_astroWidget)
                    {
                      if (auto * c = m_astroWidget->findChild<QCheckBox *> (QStringLiteral ("cbDopplerTracking"))) c->setChecked (true);
                      m_astroWidget->selectOwnEcho ();
                      if (auto * c = m_astroWidget->findChild<QCheckBox *> (QStringLiteral ("cbEnableShift"))) c->setChecked (true);
                      LOG_INFO ("Prova NBM_GRAB: Astro con Own Echo e Tx Shift");
                      return;
                    }
                  if (id == QLatin1String ("ma") && m_nbmMaAct) {m_nbmMaAct->setChecked (true); return;}   // voce 60: Multi Answer acceso
                  // voce 100: schede della colonna in finestra separata (asidewin) o di nuovo dentro (asidein)
                  if (id == QLatin1String ("asidewin") && m_nbmAsideWindowAct) {m_nbmAsideWindowAct->setChecked (true); return;}
                  if (id == QLatin1String ("asidein") && m_nbmAsideWindowAct) {m_nbmAsideWindowAct->setChecked (false); return;}
                  // voce 106: Impostazioni › Frequenze con una riga Stazioni di prova (NBM_GRAB_STATION=banda:offset_Hz,
                  // es. 3cm:-10224000000), foto della finestra in NBM_GRAB_SETTINGS e testo dell'aiuto in <foto>.txt;
                  // poi Annulla, cosi' nella configurazione di prova non si salva niente
                  if (id == QLatin1String ("freqsettings"))
                    {
                      QTimer::singleShot (2500, qApp, [] {
                          auto * dlg = QApplication::activeModalWidget ();
                          if (!dlg) {LOG_INFO ("Prova NBM_GRAB: Impostazioni non aperte"); return;}
                          if (auto * tabs = dlg->findChild<QTabWidget *> (QStringLiteral ("configuration_tabs")))
                            if (auto * page = dlg->findChild<QWidget *> (QStringLiteral ("frequencies_tab"))) tabs->setCurrentWidget (page);
                          auto * view = dlg->findChild<QAbstractItemView *> (QStringLiteral ("stations_table_view"));
                          auto const spec = qEnvironmentVariable ("NBM_GRAB_STATION").split (QLatin1Char (':'));
                          if (view && view->model () && spec.size () == 2)
                            {
                              auto * model = view->model ();
                              int const row = model->rowCount ();
                              model->insertRow (row);
                              model->setData (model->index (row, StationList::band_column), spec[0]);
                              model->setData (model->index (row, StationList::offset_column), spec[1].toLongLong ());
                              for (int r = 0; r < model->rowCount (); ++r)
                                if (model->index (r, StationList::band_column).data ().toString () == spec[0])
                                  view->setCurrentIndex (model->index (r, StationList::offset_column));
                            }
                          QTimer::singleShot (1500, qApp, [dlg, view] {
                              auto const file = qEnvironmentVariable ("NBM_GRAB_SETTINGS");
                              bool const ok = !file.isEmpty () && dlg->grab ().save (file);
                              QStringList lines;
                              if (auto * help = dlg->findChild<QLabel *> (QStringLiteral ("transverter_offset_help_label")))
                                lines << QStringLiteral ("aiuto: ") + help->text ();
                              if (view && view->model ())
                                {
                                  lines << QStringLiteral ("fumetto intestazione Offset: ")
                                    + view->model ()->headerData (StationList::offset_column, Qt::Horizontal, Qt::ToolTipRole).toString ();
                                  auto const cur = view->currentIndex ();
                                  if (cur.isValid ())
                                    lines << QStringLiteral ("fumetto cella Offset: ")
                                      + cur.sibling (cur.row (), StationList::offset_column).data (Qt::ToolTipRole).toString ();
                                }
                              QFile out {file + QStringLiteral (".txt")};
                              if (!file.isEmpty () && out.open (QIODevice::WriteOnly | QIODevice::Text))
                                out.write (lines.join (QLatin1Char ('\n')).toUtf8 () + '\n');
                              LOG_INFO ("Prova NBM_GRAB: Impostazioni salvate in " << file << (ok ? "" : " (errore)"));
                              if (auto * d = qobject_cast<QDialog *> (dlg)) d->reject ();
                            });
                        });
                      ui->actionSettings->trigger ();
                      return;
                    }
                  LOG_INFO ("Prova NBM_GRAB: vista scelta dal menu " << id.toStdString () << (a ? "" : " (voce non trovata)"));
                  if (a) a->trigger ();
                });
            grabAt = std::max (grabAt, 1000 + 2000 * int (views.size ()) + 3000);
            grabAt += qEnvironmentVariableIntValue ("NBM_GRAB_EXTRA");   // voce 60: attesa in piu' (blocco dello stile)
          }
        // IC8TEM-Claude (8/12, voce 60): dopo il cambio di vista la finestra si rimette alla misura della prova (uscendo
        // dalla vista normale restava alta quanto il suo minimo) e lo Spettro largo uguale, alto NBM_GRAB_SPEC_H (350)
        QTimer::singleShot (std::max (0, grabAt - 2500), this, [this, w, h, maxi] {
            if (!maxi) resize (w, h);
            if (m_wideGraph && qEnvironmentVariableIsSet ("NBM_GRAB_SPECTRUM"))
              {
                int const sh = qEnvironmentVariableIsSet ("NBM_GRAB_SPEC_H") ? qEnvironmentVariableIntValue ("NBM_GRAB_SPEC_H") : 350;
                m_wideGraph->showNormal ();
                m_wideGraph->resize (w, sh);
              }
          });
        // IC8TEM-Claude (10/12, voce 149): solo per le prove, NBM_GRAB_DRAG=<px> trascina col mouse (eventi finti) la
        // maniglia fra Attivita' di banda e la colonna destra (negativo = verso sinistra), 1,5 s prima della foto
        if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_GRAB_DRAG"))
          QTimer::singleShot (std::max (0, grabAt - 1500), this, [this] {
              auto * sp = ui->decodes_splitter;
              auto * hd = sp->count () == 2 ? sp->handle (1) : nullptr;
              if (!hd) return;
              int const dx = qEnvironmentVariableIntValue ("NBM_GRAB_DRAG");
              QPoint const a {hd->width () / 2, hd->height () / 2}, b {a.x () + dx, a.y ()};
              auto send = [hd] (QEvent::Type t, QPoint p, Qt::MouseButtons bs) {
                  QMouseEvent e {t, p, hd->mapTo (hd->window (), p), hd->mapToGlobal (p), Qt::LeftButton, bs, Qt::NoModifier};
                  QCoreApplication::sendEvent (hd, &e);
                };
              auto const before = sp->sizes ();
              send (QEvent::MouseButtonPress, a, Qt::LeftButton);
              send (QEvent::MouseMove, b, Qt::LeftButton);
              send (QEvent::MouseButtonRelease, b, Qt::NoButton);
              LOG_INFO ("Prova NBM_GRAB: divisore trascinato di " << dx << " px, colonna destra " << before.value (1)
                        << " -> " << sp->sizes ().value (1) << " px");
            });
        QTimer::singleShot (grabAt, this, [this] {
            auto const file = qEnvironmentVariable ("NBM_GRAB");
            auto const ok = grab ().save (file);
            // IC8TEM-Claude (8/12, voce 60): NBM_GRAB_SPECTRUM=<file.png> salva anche la finestra Spettro
            if (m_wideGraph && qEnvironmentVariableIsSet ("NBM_GRAB_SPECTRUM") && m_wideGraph->isVisible ())
              m_wideGraph->grab ().save (qEnvironmentVariable ("NBM_GRAB_SPECTRUM"));
            // voce 118: NBM_GRAB_ICON=<file.png> salva l'icona della finestra (barra delle applicazioni) a 64, 32 e 16 px
            if (qEnvironmentVariableIsSet ("NBM_GRAB_ICON"))
              {
                QImage sheet {64 + 32 + 16 + 16, 64, QImage::Format_ARGB32};
                sheet.fill (Qt::transparent);
                {
                  QPainter p {&sheet};
                  p.drawPixmap (0, 0, windowIcon ().pixmap (64, 64));
                  p.drawPixmap (72, 16, windowIcon ().pixmap (32, 32));
                  p.drawPixmap (112, 24, windowIcon ().pixmap (16, 16));
                }
                sheet.save (qEnvironmentVariable ("NBM_GRAB_ICON"));
              }
            // voce 80: NBM_GRAB_ASTRO=<file.png> salva anche la finestra Astro (Doppler, Own Echo, Tx Shift)
            if (m_astroWidget && qEnvironmentVariableIsSet ("NBM_GRAB_ASTRO") && m_astroWidget->isVisible ())
              m_astroWidget->grab ().save (qEnvironmentVariable ("NBM_GRAB_ASTRO"));
            // IC8TEM-Claude (10/12, voce 155): NBM_GRAB_ABOUT=<file.png> salva anche la finestra Informazioni (Crediti)
            // com'e' sullo schermo e, in <file>-testo.png, tutto il testo (anche la parte da scorrere)
            if (qEnvironmentVariableIsSet ("NBM_GRAB_ABOUT"))
              {
                CAboutDlg about {this};
                about.show ();
                QCoreApplication::processEvents ();
                auto const aboutFile = qEnvironmentVariable ("NBM_GRAB_ABOUT");
                about.grab ().save (aboutFile);
                if (auto * label = about.findChild<QLabel *> (QStringLiteral ("labelTxt")))
                  label->grab ().save (QString {aboutFile}.replace (QStringLiteral (".png"), QStringLiteral ("-testo.png")));
                LOG_INFO ("Prova NBM_GRAB: finestra Informazioni " << about.width () << "x" << about.height ());
              }
            // voce 100: NBM_GRAB_ASIDE=<file.png> salva anche la finestra separata delle schede
            if (m_nbmMock && m_nbmMock->asideWindow && qEnvironmentVariableIsSet ("NBM_GRAB_ASIDE") && m_nbmMock->asideWindow->isVisible ())
              m_nbmMock->asideWindow->grab ().save (qEnvironmentVariable ("NBM_GRAB_ASIDE"));
            LOG_INFO ("Prova NBM_GRAB: finestra " << width () << "x" << height () << " salvata in " << file
                      << (ok ? "" : " (errore)"));
            // IC8TEM-Claude (11/12, voce 179 ex 135): misura del riquadro rosso nella foto (altezza vera contro
            // quella del testo alla sua larghezza, e una riga di testo) per dire senza guardare se e' troppo alto
            if (m_nbmMock && m_nbmMock->errorBanner && m_nbmMock->errorBanner->isVisible ())
              {
                auto const * err = m_nbmMock->errorBanner.data ();
                auto const * banner = dynamic_cast<nbm::BannerLabel const *> (err);
                LOG_INFO ("Prova NBM_GRAB: riquadro rosso " << err->width () << "x" << err->height ()
                          << ", testo alla sua larghezza " << (banner ? banner->naturalHeightFor (err->width ()) : -1)
                          << " px, una riga " << err->fontMetrics ().lineSpacing () << " px");
              }
          });
      });
  nbmWantedGuiTest ();   // voce 6: prova a vista (NBM_WANTED_TEST, solo --test-mode)
  // registro dettagliato: una riga all'avvio
    {
      QStringList missing;
      for (auto * w : findChildren<QWidget *> ())
        {
          if (!w->isVisibleTo (this) || !w->toolTip ().isEmpty ()) continue;
          if (!(qobject_cast<QAbstractButton *> (w) || qobject_cast<QComboBox *> (w)
                || qobject_cast<QAbstractSpinBox *> (w) || qobject_cast<QLineEdit *> (w)
                || qobject_cast<QSlider *> (w))) continue;
          if (w->parentWidget () && (qobject_cast<QComboBox *> (w->parentWidget ())
                                     || qobject_cast<QAbstractSpinBox *> (w->parentWidget ()))) continue;
          auto name = w->objectName ();
          if (auto * b = qobject_cast<QAbstractButton *> (w)) name += QStringLiteral (" \"%1\"").arg (b->text ());
          missing << name;
        }
      LOG_INFO ("Fumetti: " << missing.size () << " comandi visibili senza spiegazione: " << missing.join (QStringLiteral (", ")));
    }
}

void MainWindow::nbmRefreshMockup ()
{
  if (!m_nbmMock) return;
  auto& mk = *m_nbmMock;
  nbmRefreshWspr ();
  // cambio di modo: barra MS o strumento di WSJT-X, avviso AGC entrando nei modi MS
  if (mk.lastMode != m_mode)
    {
      bool const ms = nbmIsMsMode ();
      if (mk.msBar) mk.msBar->setVisible (ms);
      if (mk.msBar && ms) mk.msBar->setZero (m_settings->value ("NBM/MsZeroRef/" + m_mode, 0.).toFloat ());
      // G1: lo strumento verticale di WSJT-X lascia il posto alla barretta verde/rossa compatta
      ui->signal_meter_widget->setVisible (mk.jtdxView && !ms);   // vista JTDX: lo strumento di WSJT-X come in JTDX
      if (mk.wsprLevel) mk.wsprLevel->setVisible (!ms);
      if (mk.wsprLevelLabel) mk.wsprLevelLabel->setVisible (!ms);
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
        // F1 (DK5EW): riquadro attorno al QRG per far vedere dove agisce la rotella del mouse
        auto const edge = nbm::themeColor (theme, "muted");
        // 11/12 IK0NHT: «inutilmente grandi», 24 -> 18 pt come l'orologio
        auto const css = QStringLiteral ("QLabel {background: transparent; color: %1; font-family: \"Courier New\", \"Liberation Mono\", monospace; font-size: 18pt; font-weight: 700; padding: 1px 7px; border: 1px solid %2; border-radius: 6px;}"
                                         " QLabel[OOB=\"true\"] {color: #E00000; border-color: #E00000;}").arg (fore, edge.isEmpty () ? QStringLiteral ("#44506a") : edge);
        if (ui->labDialFreq->styleSheet () != css) ui->labDialFreq->setStyleSheet (css);
        auto const muted = QStringLiteral ("QLabel {background: transparent; color: %1; font-size: 10pt; font-weight: 400;}").arg (nbm::themeColor (theme, "muted"));
        if (ui->labUTC->styleSheet () != muted) ui->labUTC->setStyleSheet (muted);
      }
    // IC8TEM-Claude (5/12, tema scuro): Caccia W&P+, il suo riquadro di stato e la pista della barretta
    // «livello» seguono il tema anche quando lo si cambia dal menu (entro 2 s, col giro di questa funzione)
    if (m_nbmHuntBtn)
      {
        auto const css = nbmHuntButtonCss (m_nbmHuntBtn->isChecked (), theme);
        if (m_nbmHuntBtn->styleSheet () != css) m_nbmHuntBtn->setStyleSheet (css);
      }
    if (m_nbmHuntStatus)
      {
        auto const css = nbmHuntStatusCss (theme);
        if (m_nbmHuntStatus->styleSheet () != css)
          {
            m_nbmHuntStatus->setStyleSheet (css);
            nbmHuntUpdate ();   // IC8TEM-Claude (5/12, tema scuro): rifa' anche i colori delle parole evidenziate
          }
      }
    if (mk.wsprLevel)
      {
        QColor const track = nbm::isDarkTheme (theme) ? QColor {nbm::themeColor (theme, "pill")} : QColor {};
        if (mk.wsprLevel->property ("nbmTrack").value<QColor> () != track)
          {
            mk.wsprLevel->setProperty ("nbmTrack", track);
            mk.wsprLevel->update ();
          }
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
  auto const txOffset = m_config.stations () ? m_config.stations ()->tx_offset (dial) : 0;
  if (mk.trvBadge && mk.trvText)
    {
      bool const trv = offset != 0 || txOffset != 0;
      mk.trvBadge->setVisible (trv);
      mk.trvText->setVisible (trv);
      if (trv)
        {
          auto mhz = [] (qint64 o) {return (o > 0 ? QString {"+"} : QString {}) + QString::number (o / 1e6, 'f', 6).replace ('.', ',');};
          // R5: offset RX e TX separati per apparato (Impostazioni › Frequenze › Offset TX)
          mk.trvText->setText (tr ("RX %1 · TX %2 MHz · at the radio %3")
                               .arg (mhz (offset), mhz (txOffset))
                               .arg (Radio::pretty_frequency_MHz_string (dial - offset)));
        }
    }
  {
    bool const pileup = m_mode == "Q65" && m_config.special_op_id () == SpecOp::Q65_PILEUP;
    if (mk.q65Ftol)
      mk.q65Ftol->setText ((pileup ? tr ("multiple FTOL ±%1 Hz") : tr ("FTOL ±%1 Hz")).arg (ui->sbFtol->value ()));
    bool const fox = m_config.special_op_id () == SpecOp::FOX;
    bool const ma = m_nbmMaOn && !fox && !pileup;
    // IC8TEM-Claude (6/12, vista compatta): nella colonna destra la scheda c'e' solo quando serve; a Multi
    // Answer spento (FT8/FT4) il riquadro piccolo con l'interruttore
    if (mk.listsInRight && !mk.g19)   // voce 60: con la colonna G19 decide nbmRefreshCompactMa
      {
        bool const any = fox || pileup || ma;
        bool moved = false;
        if (mk.listsCard && mk.listsCard->isHidden () == any) {mk.listsCard->setVisible (any); moved = true;}
        bool const off = false;   // IC8TEM-Claude (7/12, bozzetto approvato): Multi Answer si accende da ☰
        if (mk.maOffCard && mk.maOffCard->isHidden () == off) {mk.maOffCard->setVisible (off); moved = true;}
        if (moved) nbmFitMainArrangementSoon ();   // la colonna destra ha cambiato altezza
      }
    if (mk.listsTitle) mk.listsTitle->setText (fox ? tr ("Fox · Hounds") : pileup ? tr ("Q65 Pile-up") : ma ? tr ("Multi Answer") : tr ("Queues and lists"));
    if (mk.q65Ftol) mk.q65Ftol->setVisible (!fox && m_mode == "Q65");
    if (auto * cols = mk.listsCard ? mk.listsCard->findChild<QLabel *> ("nbmPileupCols") : nullptr) cols->setVisible (pileup);
    if (mk.foxList)
      {
        if (fox)
          {
            QStringList rows;
            for (auto const& c : m_foxQSOinProgress) rows << QString {"▶ %1"}.arg (c);
            int n = 0;
            for (auto const& h : m_houndQueue) rows << QString {"%1 %2"}.arg (++n, 2).arg (h.simplified ());
            QStringList now;
            for (int i = 0; i < mk.foxList->count (); ++i) now << mk.foxList->item (i)->text ();
            if (now != rows) {mk.foxList->clear (); mk.foxList->addItems (rows);}
          }
        mk.foxList->setVisible (fox && mk.foxList->count ());
      }
    if (mk.pileupNote)
      {
        mk.pileupNote->setVisible (!ma && (fox ? !mk.foxList || !mk.foxList->count () : (!pileup || !mk.pileupList || !mk.pileupList->count ())));
        mk.pileupNote->setText (fox ? tr ("Fox: no Hound in the queue yet") : pileup ? tr ("Q65 Pile-up: callers appear here")
                                    : tr ("Lists: Q65 Pile-up (Decode menu), Multi Answer (Accessories › FT8/FT4) · Hound queue when you are Fox"));
      }
    if (mk.pileupList) mk.pileupList->setVisible (!fox && pileup && mk.pileupList->count ());
  }
  nbmRefreshCompactMa ();   // IC8TEM-Claude (8/12, voce 60): scheda Multi Answer della vista compatta G19
  if (mk.statusCat)
    {
      bool const online = m_config.is_transceiver_online ();
      QString text = rig.isEmpty () || rig == "None" ? tr ("no radio").toHtmlEscaped ()
        : QString {"%1 <span style='color:%2'>●</span> %3"}.arg (rig.toHtmlEscaped (), online ? "#139650" : "#d93025",
                                                                 (online ? tr ("connected") : tr ("not connected")).toHtmlEscaped ());
      // IC8TEM-Claude (9/12, voce 31): riconnessione automatica in corso
      QString tip;
      if (m_nbmCatReconnect.retrying ())
        {
          qint64 const now = QDateTime::currentMSecsSinceEpoch ();
          int const next = m_nbmCatReconnect.secondsToNext (now);
          text = QString {"%1 <span style='color:#d93025'>●</span> %2"}.arg (rig.toHtmlEscaped (),
            (next ? tr ("reconnecting: attempt %1, next in %2 s").arg (m_nbmCatReconnect.attempts ()).arg (next)
                  : tr ("reconnecting: attempt %1").arg (m_nbmCatReconnect.attempts () + 1)).toHtmlEscaped ());
          tip = tr ("CAT lost %1 s ago: %2").arg (m_nbmCatReconnect.downMs (now) / 1000).arg (m_nbmCatLastError);
        }
      if (mk.statusCat->text () != text) mk.statusCat->setText (text);
      if (mk.statusCat->toolTip () != tip) mk.statusCat->setToolTip (tip);
    }
  if (mk.statusTx)
    {
      QString text = tr ("delay %1 ms").arg (qRound (m_config.txDelay () * 1000.));
      if (m_nbmAlc) text += QString {" · ALC %1 %"}.arg (m_nbmAlc / 10);
      // IC8TEM-Claude (11/12, voce 202, IC8TEM: «prova la rotazione nell'app e fammi la foto dei pulsanti»): nel
      // layout NBMODES la barra di stato e' nascosta e la scritta «trasmissione bloccata» non si vedeva; qui, nella
      // riga TX del riquadro Stato, si vede sempre
      if (nbm::rxhop::txBlocked (m_nbmRxHopOn))
        text = QStringLiteral ("<span style='color:#d93025'>●</span> ")
          + tr ("blocked: band rotation listening (RX only)").toHtmlEscaped ();
      if (mk.statusTx->text () != text) mk.statusTx->setText (text);
    }
  if (mk.statusNet)
    {
      auto const lotw = m_config.lotw_users ().size ();
      QString text = tr ("PSK %1 · LoTW %2")
        .arg (m_config.spot_to_psk_reporter () ? tr ("on") : tr ("off"))
        .arg (lotw ? tr ("%L1 users").arg (lotw) : tr ("not loaded")).toHtmlEscaped ();
      // IC8TEM-Claude (7/12, voce 30): errori di rete qui, con l'ora, l'ultimo invio riuscito e «Riconnetti»
      for (auto it = m_nbmNetIssues.cbegin (); it != m_nbmNetIssues.cend (); ++it)
        {
          QString line = QStringLiteral ("<br><span style='color:#d93025'>●</span> %1 %2: %3")
            .arg (it.value ().when.toLocalTime ().toString ("HH:mm"), it.key ().toHtmlEscaped (), it.value ().error.toHtmlEscaped ());
          auto const ok = m_nbmNetOkAt.value (it.key ());
          if (ok.isValid ()) line += QStringLiteral (" (%1)").arg (tr ("last OK %1").arg (ok.toLocalTime ().toString ("HH:mm")).toHtmlEscaped ());
          text += line;
        }
      if (!m_nbmNetIssues.isEmpty ()) text += QStringLiteral (" &nbsp;<a href=\"reconnect\">%1</a>").arg (tr ("Reconnect").toHtmlEscaped ());
      if (mk.statusNet->text () != text) mk.statusNet->setText (text);
      mk.statusNet->setToolTip (tr ("PSK Reporter %1 · LoTW %2")
                                .arg (m_config.spot_to_psk_reporter () ? tr ("on") : tr ("off"))
                                .arg (lotw ? tr ("updated (%1 users)").arg (lotw) : tr ("not loaded")));
    }
  if (mk.statusDoppler)
    {
      // senza finestra Astro la riga Doppler non dice nulla: si nasconde
      bool const astro = !m_astroWidget.isNull ();
      mk.statusDoppler->setVisible (astro);
      if (mk.statusDopplerKey) mk.statusDopplerKey->setVisible (astro);
      if (astro) mk.statusDoppler->setText (tr ("Astro window open"));
    }

  // IC8TEM-Claude (5/12, IC8TEM: «avvisare se invece le risposte necessarie mancano!»): in trasmissione la
  // radio non risponde alle letture di potenza/ROS per kMeterFailWarn volte di fila -> riquadro rosso e log,
  // una volta per sessione. Le risposte estranee (altro programma sulla stessa porta CAT) si ignorano e basta.
  if (m_transmitting && !mk.catMeterWarned
      && nbm::cat::meterFailStreak ().load () >= nbm::cat::kMeterFailWarn)
    {
      mk.catMeterWarned = true;
      int const foreign = nbm::cat::foreignReplies ().load ();
      LOG_WARN ("CAT: la radio non risponde alle letture di potenza/ROS da " << nbm::cat::meterFailStreak ().load ()
                << " letture di fila; risposte di un altro programma ignorate finora: " << foreign);
      nbmShowError (tr ("CAT: missing replies"),
                    foreign > 0
                    ? tr ("The radio has not answered the power/SWR readings for %1 times in a row, and %2 replies meant for another program "
                          "arrived on the same CAT port (port splitter). Frequency and PTT keep working. To fix it, connect the other "
                          "programs to the NBMODES rigctld server (Tools) instead of the splitter.").arg (nbm::cat::kMeterFailWarn).arg (foreign)
                    : tr ("The radio has not answered the power/SWR readings for %1 times in a row. Check the CAT cable and the CAT "
                          "settings of the radio.").arg (nbm::cat::kMeterFailWarn));
    }

  // controllo "nessun audio": in ricezione da piu' di 10 s senza blocchi audio -> riquadro rosso e log
  {
    qint64 const now = QDateTime::currentMSecsSinceEpoch ();
    if (!m_monitoring || m_diskData || m_transmitting) {mk.monitorSince = 0; return;}
    // IC8TEM-Claude (9/12, voce 98): solo per le foto di prova (NBM_TEST_GUI), NBM_GRAB_AUDIO_OK=1 niente riquadro
    // «nessun audio» (l'operatore che ha l'audio non lo vede: senza, la finestra di prova ha 50-130 px in meno)
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_GRAB_AUDIO_OK")) {mk.monitorSince = 0; return;}
    if (!mk.monitorSince) mk.monitorSince = now;
    qint64 const last = qMax (m_nbmLastRxAudioMs, mk.monitorSince);
    auto * sdrIn = qobject_cast<nbm::SdrAudioInput *> (m_soundInput);
    // IC8TEM-Claude (12/12, IC8TEM: «iw2dni è utente sunsdr, ed usa protocollo tci: se attiva la sorgente sdr in ricezione, come fa ad accorgersi che sta realmente ricevendo la seconda fonte?»): la sorgente si
    // decide da quella che gira davvero. Con l'audio TCI la sorgente SDR non parte, e col doppio ascolto (SameFreq)
    // la ricezione principale resta la radio: prima l'avviso dava la colpa all'«SDR» anche li', e il riavvio
    // automatico della scheda audio restava spento col doppio ascolto.
    bool const sdr = sdrIn && !m_tci_audio && m_settings->value ("NBM/Sdr/Enabled", false).toBool ()
      && !m_settings->value ("NBM/Sdr/SameFreq", false).toBool ();
    // IC8TEM-Claude (9/12, voce 31): la scheda audio (non TCI ne' SDR) si riavvia da sola, subito e poi ogni 5 s.
    // Revisione del 12/12: il riavvio resta con la regola di prima (SDR acceso = niente riavvio), perche' col doppio
    // ascolto SdrAudioInput::start chiuderebbe e riaprirebbe anche l'I/Q del secondo canale a ogni tentativo.
    bool const sdrCfg = sdrIn && m_settings->value ("NBM/Sdr/Enabled", false).toBool ();
    bool const soundcard = !sdrCfg && !m_tci_audio && !m_config.audio_input_device ().isNull ();
    if (now - last > 10000)
      {
        if (soundcard) m_nbmAudioReconnect.failed (now);
        if (!mk.noAudioWarned)
          {
            mk.noAudioWarned = true;
            QString const source = sdr ? tr ("the SDR")
              : m_tci_audio ? tr ("the radio's TCI audio")
              : tr ("sound card «%1»").arg (m_config.audio_input_device ().isNull ()
                                              ? tr ("none chosen") : m_config.audio_input_device ().deviceName ());
            LOG_WARN ("Nessun audio in ricezione da " << (now - last) / 1000 << " s: sorgente "
                      << (m_tci_audio ? "TCI" : sdr ? "SDR" : "scheda audio") << ", ingresso \""
                      << m_config.audio_input_device ().deviceName ().toStdString () << "\", Vol RX "
                      << (mk.rxGain ? mk.rxGain->value () : 0) << " dB");
            QString text = tr ("No audio has arrived from %2 for %1 s. Check the input in Settings › Audio and that the radio or the virtual cable is sending audio.").arg ((now - last) / 1000).arg (source);
            if (soundcard) text += QStringLiteral ("\n") + tr ("NBMODES restarts the sound card by itself every 5 s.");
            nbmShowError (tr ("No receive audio"), text);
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

// IC8TEM-Claude (9/12, voce 31 «V5 riconnessione ogni 5 s e controllo dell'audio della scheda»): CAT e scheda
// audio ripartono da soli, un tentativo ogni 5 s, senza finestre; lo stato e' nel riquadro Stato e nel registro.
// Mai durante la trasmissione. La logica dei tempi e' in nbm::Reconnect (prova test_nbm_reconnect).
void MainWindow::nbmCatReconnectStart (QString const& reason)
{
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  m_nbmCatLastError = reason.simplified ();
  if (m_nbmCatReconnect.retrying ())
    {
      // un tentativo non e' riuscito: niente riquadro nuovo, solo il registro (i primi 5, poi uno al minuto)
      if (nbm::Reconnect::shouldLog (m_nbmCatReconnect.attempts ()))
        LOG_WARN ("CAT: tentativo di riconnessione " << m_nbmCatReconnect.attempts () << " non riuscito: "
                  << m_nbmCatLastError.toStdString ());
      return;
    }
  // il nuovo tentativo immediato l'ha gia' fatto rigFailure (m_first_error): il prossimo fra 5 s
  m_nbmCatReconnect.failed (now, nbm::Reconnect::kIntervalMs);
  LOG_WARN ("CAT: collegamento con la radio \"" << m_config.rig_name ().toStdString () << "\" perso ("
            << m_nbmCatLastError.toStdString () << "): nuovo tentativo automatico ogni 5 s, senza finestre");
  nbmShowError (tr ("Rig Control Error"), reason + QStringLiteral ("\n")
                + tr ("NBMODES reconnects by itself every 5 s; transmission stays off until you enable it again."));
  if (m_nbmMock && m_nbmMock->errorBanner)
    {
      // collegamento alle Impostazioni (scheda Radio) prima di «chiudi»
      auto t = m_nbmMock->errorBanner->text ();
      t.replace (QStringLiteral ("<a href=\"close\">"),
                 QStringLiteral ("<a href=\"settings\">%1</a> &nbsp;&nbsp;<a href=\"catsearch\">%2</a> &nbsp;&nbsp;<a href=\"close\">")
                 .arg (tr ("Settings").toHtmlEscaped (), tr ("Find CAT settings...").toHtmlEscaped ()));
      m_nbmMock->errorBanner->setText (t);
    }
}

void MainWindow::nbmCatReconnectDone ()
{
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  int const n = m_nbmCatReconnect.attempts ();
  if (!m_nbmCatReconnect.restored (now)) return;
  m_first_error = true;       // il prossimo guasto ha di nuovo il suo tentativo immediato
  LOG_INFO ("CAT: radio di nuovo collegata dopo " << n << " tentativi automatici ("
            << m_nbmCatReconnect.lastDownMs () / 1000 << " s senza CAT)");
  if (m_nbmMock && m_nbmMock->errorBanner && m_nbmMock->errorBanner->text ().contains (tr ("Rig Control Error")))
    m_nbmMock->errorBanner->hide ();
}

void MainWindow::nbmReconnectTick ()
{
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  bool const txNow = m_transmitting || g_iptt == 1 || m_tune;

  // CAT: niente radio scelta -> niente da riconnettere; con le Impostazioni aperte si aspetta (le riapplica lei)
  if (m_nbmCatReconnect.retrying ())
    {
      QString const rig = m_config.rig_name ();
      if (rig.isEmpty () || rig == QLatin1String ("None"))
        {
          LOG_INFO ("CAT: nessuna radio scelta, riconnessione automatica fermata");
          m_nbmCatReconnect.reset ();
          m_first_error = true;
        }
      else if (m_nbmCatReconnect.due (now, txNow || inSettings || m_closing))
        {
          int const n = m_nbmCatReconnect.attempt (now);
          if (nbm::Reconnect::shouldLog (n))
            LOG_INFO ("CAT: tentativo di riconnessione " << n << " con \"" << rig.toStdString () << "\" (senza CAT da "
                      << m_nbmCatReconnect.downMs (now) / 1000 << " s)");
          m_frequencyRetryRequested = m_operatingFrequency.recoveryRequired ();
          rigOpen ();
        }
    }

  // scheda audio: solo la scheda (TCI e SDR hanno i loro collegamenti), solo in ricezione
  if (m_nbmAudioReconnect.retrying ())
    {
      auto * sdrIn = qobject_cast<nbm::SdrAudioInput *> (m_soundInput);
      bool const sdr = sdrIn && m_settings->value ("NBM/Sdr/Enabled", false).toBool ();   // regola del riavvio (sopra)
      bool const soundcard = !sdr && !m_tci_audio && !m_config.audio_input_device ().isNull ();
      if (m_nbmAudioReconnect.dataAfterAttempt (m_nbmLastRxAudioMs))
        {
          int const n = m_nbmAudioReconnect.attempts ();
          m_nbmAudioReconnect.restored (now);
          LOG_INFO ("Scheda audio: audio di nuovo in arrivo dopo " << n << " riavvii automatici ("
                    << m_nbmAudioReconnect.lastDownMs () / 1000 << " s)");
          if (m_nbmMock && m_nbmMock->errorBanner
              && (m_nbmMock->errorBanner->text ().contains (tr ("No receive audio"))
                  || m_nbmMock->errorBanner->text ().contains (tr ("Error in Sound Input"))))
            m_nbmMock->errorBanner->hide ();
        }
      else if (!soundcard || !m_monitoring || m_diskData || m_closing)
        {
          // l'operatore ha fermato il Monitor o cambiato sorgente: si riparte dal controllo dei 10 s
          m_nbmAudioReconnect.reset ();
          if (m_nbmMock && m_nbmMock->statusAudio) m_nbmMock->statusAudio->setText (QStringLiteral ("—"));
        }
      else if (m_nbmAudioReconnect.due (now, txNow))
        {
          int const n = m_nbmAudioReconnect.attempt (now);
          if (nbm::Reconnect::shouldLog (n))
            LOG_WARN ("Scheda audio: riavvio automatico dell'ingresso \""
                      << m_config.audio_input_device ().deviceName ().toStdString () << "\", tentativo " << n
                      << " (riavvii in corso da " << m_nbmAudioReconnect.downMs (now) / 1000 << " s)");
          startSoundcardInputStream ();
        }
      if (m_nbmMock && m_nbmMock->statusAudio && m_nbmAudioReconnect.retrying ())
        {
          int const next = m_nbmAudioReconnect.secondsToNext (now);
          QString const t = QStringLiteral ("<b style='color:#d93025'>● %1</b>").arg (
            (next ? tr ("restarting the sound card: attempt %1, next in %2 s").arg (m_nbmAudioReconnect.attempts ()).arg (next)
                  : tr ("restarting the sound card")).toHtmlEscaped ());
          if (m_nbmMock->statusAudio->text () != t) m_nbmMock->statusAudio->setText (t);
        }
    }
}

void MainWindow::nbmSyncLowerPanel ()
{
  // change_layout () mostra o nasconde lower_panel_widget (vista SWL); i suoi controlli ora
  // stanno nella scheda del bozzetto, che quindi prende il suo posto.
  if (!m_nbmMock || !m_nbmMock->qsoCard) return;
  bool const want = ui->lower_panel_widget->isVisibleTo (this) || !ui->lower_panel_widget->isHidden ();
  m_nbmMock->qsoWant = want;
  m_nbmMock->qsoCard->setVisible (want && !m_nbmMock->jtdxView && !m_nbmMock->g19);   // vista JTDX e compatta G19: la scheda resta nascosta (i comandi sono prestati)
  ui->lower_panel_widget->hide ();
  nbmFitMainArrangementSoon ();   // IC8TEM-Claude (4/12, layout banda a tutta altezza): vista SWL
}

void MainWindow::nbmShowMsDisplaySoon ()
{
  nbmEnsurePingDisplay ();
  // IC8TEM-Claude (8/12, voce 67): nella disposizione MSHV il display e' gia' dentro la finestra principale
  if (m_nbmPing->embedded ())
    {
      LOG_INFO ("Display MS: gia' nella finestra principale (disposizione MSHV)");
      return;
    }
  LOG_INFO ("Apri display MS (bozzetto PingMS)");
  m_nbmPing->showNormal ();
  m_nbmPing->raise ();
}

void MainWindow::nbmEnsurePingDisplay ()
{
  // G3: display meteor scatter del bozzetto PingMS (ping cliccabili, finestra stretta/doppia)
  if (!m_nbmPing)
    {
      m_nbmPing = new nbm::PingDisplay {this};
      m_nbmPing->setMode (m_mode);
      connect (m_nbmPing.data (), &nbm::PingDisplay::mainWindowRequested, this, [this] {
          showNormal ();
          raise ();
          activateWindow ();
        });
      connect (m_nbmPing.data (), &nbm::PingDisplay::pick, this, [this] (double t0, double t1, bool wide) {
          nbmPingPick (t0, t1, wide);
        });
      m_nbmPing->setCleaning (m_settings->value ("NBM/MsZap", false).toBool (), m_settings->value ("NBM/MsNb", false).toBool ());
      // D5: modi MS di MSHV in ricezione dal display (FSK441, JTMS, ISCAT, JT6M)
      m_nbmMshv = new nbm::MshvEngine {this};
      // IC8TEM-Claude (10/12, voce 110): FSK441, soglia dei ping e testo parziale dei ping corti (comandi nella riga del
      // modo del display MS, visibili solo in FSK441/FSK315)
      {
        int const sdb = nbm::fsk441rx::clampThreshold (m_settings->value ("NBM/Fsk441SogliaDb", nbm::fsk441rx::kThresholdDefault).toInt ());
        bool const partial = m_settings->value ("NBM/Fsk441Parziali", true).toBool ();
        m_nbmMshv->setFskRx (sdb, partial);
        m_nbmPing->setFskRx (sdb, partial);
        // IC8TEM-Claude (10/12, voce 150): somma dei ping deboli FSK441 (★), accesa di serie; NBM/Fsk441Somma=false la spegne
        nbm::MshvEngine::setFskAccum (m_settings->value ("NBM/Fsk441Somma", true).toBool ());
        connect (m_nbmPing.data (), &nbm::PingDisplay::fskRxChanged, this, [this] (int db, bool on) {
            m_settings->setValue ("NBM/Fsk441SogliaDb", db);
            m_settings->setValue ("NBM/Fsk441Parziali", on);
            if (m_nbmMshv) m_nbmMshv->setFskRx (db, on);
          });
        // IC8TEM-Claude (11/12, voce 220): «S Limit» di JTMS, ISCAT e JT6M dalla riga del modo (salvato dal display)
        connect (m_nbmPing.data (), &nbm::PingDisplay::sLimitChanged, this, [] (QString const& mode, int db) {
            nbm::MshvEngine::setSLimit (mode, db);
          });
        nbmMsRxTxToDisplay ();   // voce MSHV 234: righe Rx/Tx sul display
        // IC8TEM-Claude (11/12, voce 178, proposta 8): sked dal pulsante «Sked» del display MS (minuti in NBM/MsSkedMin)
        connect (m_nbmPing.data (), &nbm::PingDisplay::skedChanged, this, [this] (bool on, int minutes) {
            m_settings->setValue ("NBM/MsSkedMin", minutes);
            nbmFsk441Sked (on, minutes, on ? QStringLiteral ("pulsante Sked") : QStringLiteral ("pulsante Sked spento"));
          });
        m_nbmPing->setSked (false, m_settings->value ("NBM/MsSkedMin", nbm::fsk441rx::kSkedMinDefault).toInt (), 0);
      }
      // IC8TEM-Claude (11/12, voce 210, IC8TEM: «studia e compila in una nuova sessione. magari questo motore lo chiami in
      // altro modo mettendo una lettera nelle parentesi»): secondo motore FSK441 «N» (NbmFsk441N: idee di wstools G4KLX,
      // FSK441-PLUS/sdroxide, M1GEO). Stesso audio del periodo passato a MSHV; parte a fine passata di MSHV, in un thread
      // a parte. Le righe che MSHV ha gia' dato non si ripetono; quelle nuove escono con «(N)» nella colonna delle
      // annotazioni (come «(L)»), nel display MS e nel registro verboso («FSK441-N»). Come le righe tardive non guidano
      // auto-sequenza, rapporto dai ping e PSK Reporter. Spento di serie (NBM/Fsk441MotoreN), pulsante «N» nella riga FSK441
      {
        auto * fskN = new nbm::Fsk441NRunner {m_nbmMshv};
        bool const on = m_settings->value ("NBM/Fsk441MotoreN", false).toBool ();
        fskN->setEnabled (on);
        m_nbmPing->setFskEngineN (on);
        connect (m_nbmPing.data (), &nbm::PingDisplay::fskEngineNChanged, fskN, [this, fskN] (bool v) {
            m_settings->setValue ("NBM/Fsk441MotoreN", v);
            fskN->setEnabled (v);
          });
        // l'audio del periodo arriva (periodStart) dal collegamento di periodCompleted piu' sotto, dopo il controllo dei
        // periodi esclusi (voce 97) e subito prima di decodePeriod; righe e fine di MSHV arrivano in coda, dopo
        connect (m_nbmMshv, &nbm::MshvEngine::decoded, fskN,
                 [fskN] (QString const& utc, double t, int ms, int, int, QString const& msg, bool, QString const& tag) {
            if (tag == QLatin1String ("a")) return;   // IC8TEM-Claude (11/12, revisione dell'unione 1.8.0): la riga sommata della voce 150 non e' una riga di MSHV da confrontare
            // 11/12, prova a vista: per FSK441 il «df» del segnale e' f0 (frequenza del ping), non il DF: non si usa
            fskN->mainLine (utc, t, ms, nbm::fsk441n::kUnknownDf, msg);
          });
        connect (m_nbmMshv, &nbm::MshvEngine::finished, fskN, [this, fskN] {
            // revisione: passati a MSK144 mentre N raccoglieva, la fine e' di una decodifica MSK144
            // 11/12, prova a vista: la fine di un clic sul display (decodePick) non chiude il periodo di N
            if (m_nbmMshv->picking ()) return;
            if (m_nbmMshv->mode () == "FSK441") fskN->mainFinished (!m_nbmMshv->threadBusy ()); else fskN->cancel ();
          });
        // IC8TEM-Claude (11/12, voce 210, IC8TEM: «idea interessante, manda a compilare»): scarto degli impulsi corti a
        // larga banda nei due motori FSK441 (lib/nbm_impulse_reject.hpp), pulsante «No impulsi» (NBM/Fsk441ScartoImpulsi)
        bool const noClicks = m_settings->value ("NBM/Fsk441ScartoImpulsi", true).toBool ();
        nbm::MshvEngine::setFskImpulseReject (noClicks);
        fskN->setImpulseReject (noClicks);
        m_nbmPing->setFskNoClicks (noClicks);
        connect (m_nbmPing.data (), &nbm::PingDisplay::fskNoClicksChanged, fskN, [this, fskN] (bool v) {
            m_settings->setValue ("NBM/Fsk441ScartoImpulsi", v);
            nbm::MshvEngine::setFskImpulseReject (v);
            fskN->setImpulseReject (v);
          });
        connect (fskN, &nbm::Fsk441NRunner::decoded, this,
                 [this] (QString const& utc, double t, int ms, int db, int df, QString const& msg) {
            if (!m_nbmPing || m_nbmPing->msMode () != "FSK441" || m_mode != "MSK144") return;
            nbm::PingDecode d;
            d.utc = utc;
            d.t = t;
            d.durationMs = ms;
            d.snr = db;
            d.df = df;
            d.message = msg + QStringLiteral (" (N)");
            // revisione: PC lento, risultato di un periodo gia' uscito dal display: va solo in Attivita' di banda
            if (m_nbmPing->holdsPeriod (utc)) m_nbmPing->addDecode (d);
            int const hms = utc.left (6).toInt ();
            // «(N)» sempre in colonna 62 (24 + 38): col «?» finale del testo FSK441 column_marked lo prenderebbe per una sigla
            auto const line = QString::asprintf ("%06d%4d%5.1f%5d &  ", hms, qBound (-99, db, 999), t, df)
              + msg.left (37).leftJustified (38) + QStringLiteral ("(N)");
            m_nbmFastModeLabel = QStringLiteral ("FSK441");
            m_nbmSecondChannelLine = true;   // come la fase tardiva: niente auto-sequenza, PSK Reporter, rapporto dai ping
            filtered = ignored = false;      // stato per riga del display (vedi nbmLateIngest)
            m_muted = false;
            nbmFastDecodeLine (line, 0);
            m_nbmSecondChannelLine = false;
            m_nbmFastModeLabel.clear ();
          });
      }
      // IC8TEM-Claude (6/12, voce 9c): MSHV pronto su MSK144 se lavora (WSJT-X + MSHV o solo MSHV)
      QTimer::singleShot (0, this, [this] {nbmApplyMskDecoders ("display MS");});
      connect (m_nbmPing.data (), &nbm::PingDisplay::msModeChanged, this, [this] (QString const& mode) {
          // doppia passata: su MSK144 MSHV NON viene rilasciato, decodifica in parallelo a WSJT-X
          if (mode == "MSK144" && !m_nbmMsk144Dual && !m_nbmMsk144MshvOnly) m_nbmMshv->release ();
          else m_nbmMshv->setMode (mode);
          nbmSyncMsPills ();
          LOG_INFO ("Display MS: modo di ricezione " << mode << (m_nbmMsk144Dual && mode == "MSK144" ? " (doppia passata WSJT-X+MSHV)" : ""));
          nbmFsk441TrModeChanged (mode);   // IC8TEM-Claude (10/12, voce 110): periodo T/R di FSK441
          nbmFsk441MsWindow ();   // IC8TEM-Claude (11/12, voce 178, proposta 15): finestra DF di FSK441 nel waterfall
          // IC8TEM-Claude (10/12, voce 148): i dB dei ping FSK441 e JT6M stanno su scale diverse (picco del ping /
          // sincronismo JT6M tagliato a 20): cambiando modo a meta' QSO, se il rapporto non e' ancora partito, si
          // rimisura coi ping del modo nuovo. Un rapporto gia' inviato resta quello (IARU: non cambia nel QSO)
          // (revisione: solo se la scala cambia davvero, JT6M <-> gli altri; FSK441 -> MSK144 -> FSK441 la tiene)
          static QString lastScaleMode;
          // voce 148, ISCAT e MSKMS: ognuno ha la sua scala (nbm::fsk441::scaleFor); MSK144 resta con FSK441
          bool const scaleChanged = !lastScaleMode.isEmpty ()
            && nbm::fsk441::scaleFor (lastScaleMode) != nbm::fsk441::scaleFor (mode);
          lastScaleMode = mode;
          if (scaleChanged && m_nbmFskRptSent.isEmpty () && (m_nbmFskPingMs > 0 || m_nbmFskPingDb > -99))
            {
              LOG_INFO ("Display MS: " << mode << ", ping misurati nel modo prima (" << m_nbmFskPingMs << " ms "
                        << m_nbmFskPingDb << " dB) azzerati per il rapporto");
              m_nbmFskPingMs = 0;
              m_nbmFskPingDb = -99;
            }
          // IC8TEM-Claude (8/12, voce 10): Tx1..Tx6 nel formato del modo (FSK441 IARU o MSK144 a 77 bit)
          if (m_mode == "MSK144") genStdMsgs (QString::number (ui->rptSpinBox->value ()));
        });
      connect (m_nbmPing.data (), &nbm::PingDisplay::periodCompleted, this, [this] (nbm::PingPeriod const& p) {
          // IC8TEM-Claude (11/12, voce 222): fine periodo: si giudica il periodo prima per la riga «nessuna decodifica»
          nbmMsPeriodDone (p.utc);
          // su MSK144 si alimenta MSHV solo con la doppia passata accesa (WSJT-X resta il percorso base)
          if (m_nbmPing->msMode () != "MSK144" || m_nbmMsk144Dual || m_nbmMsk144MshvOnly)
            {
              // IC8TEM-Claude (9/12, voce 97): periodo escluso dalla ricezione: MSHV non lo decodifica
              if (m_mode == "MSK144" && !nbmRxPeriodOk (p.utc.left (6).toInt (), false, "fine periodo (MSHV)")) return;
              m_nbmMshv->setApDialHz (qint64 (m_operatingFrequency.rx ()));   // 6/12: filtro a priori dai 50 MHz, per la radio
              // IC8TEM-Claude (10/12, voce 150): vincolo del QSO nella somma dei ping FSK441: col DX scritto (QSO avviato)
              // si favoriscono i caratteri dei messaggi IARU fra me e lui; senza DX nessun vincolo
              // IC8TEM-Claude (11/12, voce MSHV 231): anche in MSK144, per i messaggi brevi «Sh» del mio QSO nel decoder di MSHV
              if (m_nbmPing->msMode () == "FSK441" || m_nbmPing->msMode () == "MSK144")
                m_nbmMshv->setFskQso (m_config.my_callsign (), ui->dxCallEntry->text ().trimmed ().toUpper ());
              else
                m_nbmMshv->setFskQso ({}, {});
              // IC8TEM-Claude (11/12, voce 210): il motore N tiene l'audio dei soli periodi che MSHV decodifica davvero
              if (auto * fskN = m_nbmMshv->findChild<nbm::Fsk441NRunner *> ())
                if (fskN->enabled () && m_nbmPing->msMode () == "FSK441" && m_mode == "MSK144") fskN->periodStart (p.utc, p.samples, m_nbmMshv->runningUtc ());
              m_nbmMshv->decodePeriod (p.samples.constData (), p.samples.size (), p.utc);
            }
        });
      connect (m_nbmMshv, &nbm::MshvEngine::decoded, this,
               [this] (QString const& utc, double t, int ms, int dbIn, int df, QString const& msg, bool picked, QString const& tag) {
          // IC8TEM-Claude (5/12, MS-dB): con la doppia passata MSK144 il dB di MSHV si riporta sulla scala di
          // WSJT-X (misura offline nbm_msk144_dbcal), cosi' Band activity, display MS, PSK Reporter e i rapporti
          // inviati usano una sola scala. Doppia passata spenta o altri modi MSHV: dB invariato.
          int db = dbIn;
          if ((m_nbmMsk144Dual || m_nbmMsk144MshvOnly) && m_mode == "MSK144" && m_nbmMshv->mode () == "MSK144")
            {
              db = nbm::MshvEngine::msk144DbToWsjtx (dbIn);
              static bool logged = false;
              if (!logged)
                {
                  logged = true;
                  LOG_INFO ("Doppia passata MSK144: i dB di MSHV si riportano sulla scala di WSJT-X ("
                            << nbm::MshvEngine::msk144DbCalibrationText () << "); le righe (WM) tengono il dB di WSJT-X");
                }
            }
          nbm::PingDecode d;
          d.utc = utc;
          d.t = t;
          d.durationMs = ms;
          d.snr = db;
          d.df = df;
          d.message = msg;
          d.picked = picked;
          if (m_nbmPing) m_nbmPing->addDecode (d);
          // riga in Band activity nel formato dei modi veloci (come mskrtd: i6.6,i4,f5.1,i5,a4,a37)
          if (m_mode == "MSK144" && !msg.trimmed ().isEmpty ())
            {
              int hms = utc.left (6).toInt ();
              auto const line = QString::asprintf ("%06d%4d%5.1f%5d &  ", hms, qBound (-99, db, 999), t, df)
                + msg.trimmed ().left (37).leftJustified (37);
              m_nbmFastModeLabel = m_nbmMshv->mode ();
              m_nbmFskLastMs = ms;   // IC8TEM-Claude (8/12, voce 10): durata e forza del ping per il rapporto FSK441
              m_nbmFskLastDb = db;
              m_nbmFskLastNoSpot = !tag.isEmpty ();   // IC8TEM-Claude (11/12, voce 178, proposta 14): riga con un segno, niente spot
              // IC8TEM-Claude (10/12, voce 148): in JT6M la durata ora arriva dalla larghezza del ping di MSHV
              // (NbmMshvEngine); la riga mediata ("*") non e' un ping misurato e non entra nel rapporto
              if (tag == QLatin1String ("*") || tag == QLatin1String ("a"))   // voce 150: riga sommata, piu' ping
                {
                  m_nbmFskLastMs = 0;
                  m_nbmFskLastDb = -99;
                }
              // IC8TEM-Claude (11/12, voce 178, proposta 9): durata e tipo del ping in Band activity (righe di un ping vero
              // dei modi a caratteri, non la riga mediata/sommata)
              // IC8TEM-Claude (11/12, revisione dell'unione 1.8.0): solo nei modi dove ms e' la durata del ping (non ISCAT, dove e' altro)
              if (ms > 0 && tag.isEmpty () && (m_nbmFastModeLabel.toUpper () == "FSK441" || m_nbmFastModeLabel.toUpper () == "FSK315"
                                               || m_nbmFastModeLabel.toUpper () == "JTMS"))
                nbm::decodePingMark () = tr ("%1 ms %2").arg (ms).arg (nbm::fsk441rx::longPing (ms) ? tr ("long") : tr ("short"));
              else if (ms > 0 && tag == QLatin1String ("p"))
                nbm::decodePingMark () = tr ("%1 ms %2").arg (ms).arg (tr ("short"));
              nbmFastDecodeLine (line, 'M');   // provenienza MSHV (doppia passata MSK144)
              nbm::decodePingMark ().clear ();
              m_nbmFastModeLabel.clear ();
              m_nbmFskLastNoSpot = false;
            }
          LOG_INFO ("Display MS, " << m_nbmMshv->mode () << ": " << utc << ' ' << t << " s " << db << " dB "
                    << (db != dbIn ? QStringLiteral ("(MSHV %1) ").arg (dbIn) : QString {}) << ms << " ms " << msg
                    << (tag == QLatin1String ("p") ? " (parziale, ping corto)" : tag == QLatin1String ("*") ? " (media del periodo)"
                        : tag == QLatin1String ("a") ? " (somma dei ping deboli dello stesso DF, non guida la sequenza)" : ""));   // voce 110, 148, 150
        });
      m_nbmPing->setAuto (m_settings->value ("NBM/MsAutoNet", false).toBool ());
      connect (m_nbmPing.data (), &nbm::PingDisplay::autoChanged, this, [this] (bool on) {
          m_settings->setValue ("NBM/MsAutoNet", on);
          LOG_INFO ("Display MS: decodifica automatica con la rete neurale (N1) " << (on ? "accesa" : "spenta"));
        });
      connect (m_nbmPing.data (), &nbm::PingDisplay::cleaningChanged, this, [this] (bool zap, bool nb) {
          m_settings->setValue ("NBM/MsZap", zap);
          m_settings->setValue ("NBM/MsNb", nb);
          nbm_mscleaner_reset ();
          LOG_INFO ("Display MS: ZAP portanti " << (zap ? "acceso" : "spento") << ", NB2 " << (nb ? "acceso" : "spento"));
        });
      auto const g = m_settings->value ("NBM/PingDisplayGeometry").toByteArray ();
      if (!g.isEmpty ()) m_nbmPing->restoreGeometry (g);
      // IC8TEM-Claude (8/12, voce 67): Salva 1/2 nella cartella Save, nome come MSHV (nominativo e modo) piu' data e ora
      m_nbmPing->savePath = [this] (nbm::PingPeriod const& p) {
          QString call = m_hisCall.trimmed ().isEmpty () ? QStringLiteral ("NOCALL") : m_hisCall.trimmed ();
          call.replace ('/', '_');
          QString const mode = m_nbmPing ? m_nbmPing->msMode () : m_mode;
          return m_config.save_directory ().absoluteFilePath (
              QDateTime::currentDateTimeUtc ().toString (QStringLiteral ("yyMMdd_")) + p.utc + '_' + call + '_' + mode + QStringLiteral (".wav"));
        };
      connect (m_nbmPing.data (), &nbm::PingDisplay::saved, this, [] (QString const& path, bool ok) {
          if (path.isEmpty ()) LOG_INFO ("Display MS: niente da salvare (display vuoto)");
          else LOG_INFO ("Display MS: periodo salvato " << (ok ? "in " : "NON riuscito in ") << QDir::toNativeSeparators (path).toStdString ());
        });
      connect (m_nbmPing.data (), &nbm::PingDisplay::liveChanged, this, [] (bool on) {
          LOG_INFO ("Display MS: decodifica in tempo reale dei ping " << (on ? "accesa" : "spenta"));
        });
    }
}

void MainWindow::nbmPingPick (double t0, double t1, bool wide)
{
  // IC8TEM-Claude (11/12, voce 11, revisione): zona della N1 che non si decodifica davvero (periodo escluso, TX, pochi
  // campioni): non deve contare come «provata e vuota» nell'apprendimento della N1
  auto const refused = [this, t0, t1] {if (m_nbmPing) m_nbmPing->pickRefused (t0, t1);};
  // IC8TEM-Claude (9/12, voce 97): periodo escluso dalla ricezione (RX solo 1o/2o, TX spento): niente decodifica
  // automatica dei ping; il clic dell'operatore decodifica lo stesso
  if (m_nbmPing)
    {
      bool const manual = m_nbmPing->manualPicking ();
      if (!nbmRxPeriodOk (m_nbmPing->pickSource ().utc.left (6).toInt (), manual,
                          manual ? "clic sul display MS" : "decodifica automatica dei ping")) {refused (); return;}
    }
  if (m_nbmPing && m_nbmMshv && m_nbmPing->msMode () != "MSK144")
    {
      auto const& per = m_nbmPing->pickSource ();
      LOG_INFO ("Display MS, " << m_nbmMshv->mode () << ": clic " << (wide ? "destro " : "sinistro ") << t0 << "-" << t1 << " s");
      m_nbmMshv->decodePick (per.samples.constData (), per.samples.size (), t0, t1, wide, per.utc);
      return;
    }
  if (!m_nbmPing || (m_mode != "MSK144" && !qEnvironmentVariableIsSet ("NBM_PING_DEMO"))) {refused (); return;}
  if (m_nbmPing->livePicking () && (m_transmitting || m_diskData)) {refused (); return;}   // niente decodifica automatica in TX
  auto const& per = m_nbmPing->pickSource ();
  if (per.samples.size () < 7168) {refused (); return;}
  QVector<short> audio = per.samples;
  int npts = audio.size ();
  bool const zap = m_settings->value ("NBM/MsZap", false).toBool (), nb = m_settings->value ("NBM/MsNb", false).toBool ();
  if (zap || nb) nbm_mscleaner_process_once (per.samples.constData (), audio.data (), npts, zap, nb);
  float ft0 = float (t0), ft1 = float (t1);
  int nutc = per.utc.toInt ();
  int ntol = ui->sbFtol->value ();
  int rx = ui->RxFreqSpinBox->value ();
  int depth = 3;
  QByteArray my = (m_config.my_callsign () + "            ").left (12).toLatin1 ();
  QByteArray his = (ui->dxCallEntry->text () + "            ").left (12).toLatin1 ();
  QByteArray dir = m_config.writeable_data_dir ().absolutePath ().toLocal8Bit ();
  // IC8TEM-Claude (8/12, IC8TEM: «si è bloccato in msk144», «ci sono frequenti blocchi»): la decodifica del clic
  // (msk144 profondita' 3 sul tratto) girava nel thread principale e durava fino a 3-5 s col clic destro: nel log del
  // 8/12 la finestra restava ferma, gli stati della radio si accumulavano e una TX delle 11:23:00 e' finita alle
  // 11:23:27 invece che alle 11:23:15 (PTT tenuto 12 s in piu'). Ora gira in un thread a parte, una richiesta alla
  // volta (la routine Fortran non e' rientrante), al piu' 12 in coda; i risultati tornano nel thread principale.
  static QMutex pickMutex;
  static QAtomicInt pickQueued {0};
  if (pickQueued.loadAcquire () >= 12)
    {
      LOG_INFO ("Display MS: clic ignorato, gia' 12 decodifiche in coda");
      refused ();
      return;
    }
  pickQueued.ref ();
  bool const live = m_nbmPing->livePicking ();
  // IC8TEM-Claude (8/12, IC8TEM: «se incontra un ping lo deve decodificare all'istante con il sistema mshv e wsjtx e poi
  // stampare la decodifica»): lo stesso tratto va anche a MSHV (nel suo thread), non solo a fine periodo; la riga di
  // MSHV arriva come (M) o trasforma la (W) gia' stampata in (WM)
  if (m_nbmMshv && (m_nbmMsk144Dual || m_nbmMsk144MshvOnly) && m_nbmMshv->mode () == "MSK144")
    m_nbmMshv->decodePick (per.samples.constData (), per.samples.size (), t0, t1, wide, per.utc);
  QString const utc = per.utc;
  QVector<double> const coeffs = m_phaseEqCoefficients;
  QPointer<MainWindow> self {this};
  (void) QtConcurrent::run ([=] () mutable {
      QByteArray lines (20 * 80, ' ');
      int n = 0;
      {
        QMutexLocker lock {&pickMutex};
        nbm_msk144_pick_ (audio.data (), &npts, &ft0, &ft1, &nutc, &ntol, &rx, &depth, coeffs.constData (),
                          my.data (), his.data (), dir.data (), lines.data (), &n,
                          (fortran_charlen_t) 12, (fortran_charlen_t) 12, (fortran_charlen_t) dir.size (), (fortran_charlen_t) 80);
      }
      pickQueued.deref ();
      QMetaObject::invokeMethod (qApp, [self, lines, n, live, wide, t0, t1, utc] {
          if (!self || !self->m_nbmPing) return;
          LOG_INFO ("Display MS: clic " << (wide ? "destro (finestra doppia) " : "sinistro (finestra stretta) ") << t0 << "-" << t1
                    << " s, periodo " << utc << ": " << n << " decodifiche");
          for (int i = 0; i < n; ++i)
            {
              auto const l = QString::fromLatin1 (lines.mid (i * 80, 80));
              LOG_INFO ("Display MS, decodifica " << (live ? "automatica del ping appena finito: " : "dal clic: ") << l.trimmed ());
              self->m_nbmPing->addDecodeLine (l, !live);
              // IC8TEM-Claude (7/12, IC8TEM: «i ping che rilevi col metodo wsjt-x li voglio vedere subito», «verificare pure sul
              // periodo precedente se ci siano delle decodifiche da assegnarti»): ogni decodifica del display (automatica del
              // ping appena finito, clic sul periodo corrente o sul precedente) va subito in Attivita' di banda e
              // nell'auto-sequenza come una riga di WSJT-X (W); lo stesso ping gia' mostrato non fa una seconda riga
              self->nbmFastDecodeLine (l.trimmed (), 'W');
            }
        }, Qt::QueuedConnection);
    });
}

// IC8TEM-Claude (7/12, voce 30, IC8TEM: «nel riquadro Stato con l'ora dell'ultimo invio riuscito e un pulsante
// Riconnetti, mai un popup a ogni invio»). Ogni sorgente tiene solo l'ultimo errore; nel registro va la prima
// volta e quando l'errore cambia, non a ogni invio.
void MainWindow::nbmNetProblem (QString const& source, QString const& error)
{
  auto const prev = m_nbmNetIssues.value (source).error;
  m_nbmNetIssues[source] = NbmNetIssue {error, QDateTime::currentDateTimeUtc ()};
  if (prev != error)
    {
      LOG_WARN ("Rete: " << source.toStdString () << ": " << error.toStdString () << " (riga Rete del riquadro Stato)");
      showStatusMessage (tr ("Network: %1: %2").arg (source, error));
    }
  nbmRefreshMockup ();
}

void MainWindow::nbmNetOk (QString const& source)
{
  m_nbmNetOkAt[source] = QDateTime::currentDateTimeUtc ();
  if (m_nbmNetIssues.remove (source))
    {
      LOG_INFO ("Rete: " << source.toStdString () << " di nuovo a posto");
      nbmRefreshMockup ();
    }
}

void MainWindow::nbmNetReconnect ()
{
  LOG_INFO ("Rete: Riconnetti (" << QStringList {m_nbmNetIssues.keys ()}.join (", ").toStdString () << ")");
  m_nbmNetIssues.clear ();
  // stessa ricerca del server UDP del vecchio «Riprova»; PSK Reporter riapre la connessione al prossimo spot
  m_messageClient->set_server (m_config.udp_server_name (), m_config.udp_interface_names ());
  // IC8TEM-Claude (7/12, voce 30 seconda parte): i server rigctld e TCI accesi ma non partiti riprovano la porta;
  // il cluster si ricollega se doveva essere collegato
  if (auto * a = findChild<QAction *> (QStringLiteral ("nbmActRigctld")))
    if (m_settings->value ("NBM/RigctldServer", false).toBool () && !a->isChecked ()) a->setChecked (true);
  if (auto * a = findChild<QAction *> (QStringLiteral ("nbmActTci")))
    if (m_settings->value ("NBM/TciServer", false).toBool () && !a->isChecked ()) a->setChecked (true);
  if (m_nbmCluster && m_settings->value ("NBM/Cluster/Connected", false).toBool () && !m_nbmCluster->isConnected ())
    m_nbmCluster->connectToCluster ();
  nbmRefreshMockup ();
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

// IC8TEM-Claude (9/12, voce 100): sposta la colonna Stato / Code e liste / Decodifica (il riquadro che scorre, con
// tutte le sue schede: niente doppioni, gli stessi widget) dal divisore del corpo a una finestra propria e indietro.
// Spenta = tutto come prima. Nelle viste con la colonna stretta (compatta, MSHV, JTDX) la finestra mostra le schede
// che li' non si vedono; «Code e liste» resta dove la mette nbmApplyCompact.
void MainWindow::nbmSetAsideWindow (bool on)
{
  if (!m_nbmMock || !m_nbmMock->asideScroll) return;
  auto& mk = *m_nbmMock;
  auto * bs = dynamic_cast<NbmBodySplitter *> (mk.bodySplit.data ());
  if (!bs || on == mk.asideDetached) return;
  auto * sc = mk.asideScroll.data ();
  if (on)
    {
      if (!mk.asideWindow)
        {
          auto * w = new NbmAsideWindow {this};
          w->setWindowTitle (tr ("NBMODES - Status and decoding"));
          auto * l = new QVBoxLayout {w};
          l->setContentsMargins (8, 8, 8, 8);
          w->onClose = [this] {if (m_nbmAsideWindowAct) m_nbmAsideWindowAct->setChecked (false);};
          w->onGeometry = [this, w] {m_settings->setValue ("NBM/Layout/AsideWindowGeometry", w->saveGeometry ());};
          mk.asideWindow = w;
          if (!w->restoreGeometry (m_settings->value ("NBM/Layout/AsideWindowGeometry").toByteArray ()))
            {
              // prima volta: larga quanto la colonna, alta quanto la finestra principale, accanto a destra
              int const wid = std::max (360, sc->width () + 16);
              w->resize (wid, std::max (480, height ()));
              w->move (frameGeometry ().right () - wid - 40, frameGeometry ().top () + 60);
            }
          LOG_INFO ("Colonna Stato/Code/Decodifica: finestra separata creata (primo uso)");
        }
      mk.asideScrollMaxW = sc->maximumWidth ();
      mk.asideWindow->layout ()->addWidget (sc);   // la toglie dal divisore
      sc->setMaximumWidth (QWIDGETSIZE_MAX);
      sc->show ();
      mk.asideWindow->show ();
      mk.asideWindow->raise ();
    }
  else
    {
      if (mk.asideWindow)
        {
          m_settings->setValue ("NBM/Layout/AsideWindowGeometry", mk.asideWindow->saveGeometry ());
          mk.asideWindow->hide ();
        }
      bs->insertWidget (1, sc);
      bs->setStretchFactor (1, 0);
      if (mk.asideScrollMaxW > 0) sc->setMaximumWidth (mk.asideScrollMaxW);
      sc->setVisible (!mk.asideNarrow);
      QTimer::singleShot (0, bs, [bs] {bs->apply ();});
    }
  mk.asideDetached = on;
  LOG_INFO ("Colonna Stato/Code/Decodifica: " << (on ? "in una finestra separata" : "di nuovo nella finestra principale"));
  nbmFitMainArrangementSoon ();   // la parte principale ha cambiato larghezza
}

void MainWindow::nbmApplyLayout ()
{
  // Due layout alternativi (richiesta IC8TEM 3/12): pillole di bande e modi IN ALTO (fasce
  // Modo/Banda di TopBars, default) oppure A DESTRA (striscia verticale con TUTTE le bande).
  // Mai entrambi: niente doppione/sovrapposizione.
  // IC8TEM-Claude (8/12, voce 67): nella disposizione MSHV le pillole stanno sempre in alto, sotto il display MS
  bool const mshv = m_nbmMock && m_nbmMock->mshvView;
  bool const side = m_settings->value ("NBM/Layout/Side", false).toBool () && !mshv;
  // IC8TEM-Claude (8/12, vista JTDX): come nella compatta niente pillole (la banda e' la tendina sopra Frequenza RX)
  bool const compact = m_nbmMock && (m_nbmMock->compactView || m_nbmMock->jtdxView);
  auto * bars = qobject_cast<nbm::TopBars *> (m_nbmBars.data ());
  if (bars && m_nbmPillStrip)
    {
      // le fasce vere passano dall'alto (verticalLayout_6, posizione 0) alla colonna di destra e
      // viceversa; due pillole per riga in colonna
      auto * strip = qobject_cast<QVBoxLayout *> (m_nbmPillStrip->layout ());
      if (side && bars->parentWidget () != m_nbmPillStrip.data () && strip)
        {
          ui->verticalLayout_6->removeWidget (bars);
          bars->setParent (m_nbmPillStrip);
          strip->insertWidget (0, bars);
        }
      else if (!side && bars->parentWidget () == m_nbmPillStrip.data ())
        {
          if (strip) strip->removeWidget (bars);
          bars->setParent (ui->centralWidget);
          ui->verticalLayout_6->insertWidget (0, bars);
        }
      if (mshv && !side && m_nbmMock->mshvTop)
        {
          auto * vl = ui->verticalLayout_6;
          if (vl->indexOf (bars) != vl->indexOf (m_nbmMock->mshvTop) + 1)
            {
              vl->removeWidget (bars);
              vl->insertWidget (vl->indexOf (m_nbmMock->mshvTop) + 1, bars);
            }
        }
      bars->setSide (side);        // una pillola per riga, larghezza dalla pillola più larga
      // IC8TEM-Claude (6/12, vista compatta): niente pillole, bande e modi sono tendine nella riga dei comandi
      // IC8TEM-Claude (11/12, IZ7NLJ: schermata della 1.9.0 in MSK144, vista MSHV; IC8TEM: «devi togliere tutti gli spazi
      // vuoti»): nella MSHV le due righe di pillole Modo e Banda erano un doppione delle tendine «2 m» e «MSK144» della
      // fascia in alto (che hanno le stesse bande e gli stessi modi, anche quelli MS) e lasciavano mezza riga vuota a
      // destra: via anche li', come nella compatta. Circa 35 px in piu' all'Attivita' di banda
      bars->setVisible (!compact && !mshv);
    }
  if (m_nbmPillStrip)
    {
      m_nbmPillStrip->setVisible (side && !compact);                          // colonna a destra
      if (auto * sc = findChild<QScrollArea *> ("nbmPillScroll"))
        {
          sc->setVisible (side && !compact);
          if (side && bars) sc->setFixedWidth (bars->minimumWidth ());
        }
    }
  if (m_nbmLayoutSideAct && m_nbmLayoutSideAct->isChecked () != side)
    {
      QSignalBlocker b {m_nbmLayoutSideAct};
      m_nbmLayoutSideAct->setChecked (side);
    }
  // IC8TEM-Claude (4/12, layout banda a tutta altezza): le pillole a destra tolgono larghezza al corpo
  nbmFitMainArrangementSoon ();
}

// IC8TEM-Claude (6/12, IC8TEM: «finestra minimale», chat NBMODES-MINIMAL, bozzetto Istanze-compatte-proposta)
// Vista › Compatta: due NBMODES affiancati su uno schermo 1920x1080, ciascuno col suo spettro sotto.
//  - una sola riga di comandi: ☰ (tutti i menu della barra, Ctrl+Maiusc+M), nome dell'istanza nel suo
//    colore, tendine Banda e Modo al posto delle fasce di pillole, frequenza, ora UTC, periodo TX,
//    livello audio e stato CAT;
//  - Attivita' di banda a tutta altezza a sinistra (disposizione «banda», scelta solo per la vista: la
//    scelta salvata in NBM/Layout/Arrangement torna quando si esce);
//  - a destra Frequenza RX, la scheda dei comandi e sotto la scheda Multi Answer (o il riquadro piccolo
//    con l'interruttore quando e' spento);
//  - spariscono barra dei menu, pillole, legenda e la colonna Stato/Code/Decodifica; resta tutto
//    raggiungibile da ☰. In WSPR la colonna resta (ciclo, TX, salti di banda stanno li').
// Il colore dell'istanza (nome dato con -r, oppure NBM/Instance/Color) e' il bordo in alto della riga.
void MainWindow::nbmBuildCompact ()
{
  if (!m_nbmMock || m_nbmMock->compactBar) return;
  auto& mk = *m_nbmMock;
  QString const inst = nbm::instance::nameFromAppName (QApplication::applicationName ());
  mk.instColor = nbm::instance::color (inst, m_settings->value ("NBM/Instance/Color").toString ());

  auto * bar = new QWidget {ui->centralWidget};
  bar->setObjectName ("nbmCompactBar");
  bar->setAttribute (Qt::WA_StyledBackground);
  auto * l = new QHBoxLayout {bar};
  l->setContentsMargins (6, 3, 8, 3);
  l->setSpacing (10);

  auto * menuBtn = new QToolButton {bar};
  menuBtn->setObjectName (QStringLiteral ("nbmHamburger"));   // voce 99: per la prova NBM_WP_CHECK
  menuBtn->setText (QStringLiteral ("☰"));
  menuBtn->setPopupMode (QToolButton::InstantPopup);
  menuBtn->setAutoRaise (true);
  menuBtn->setCursor (Qt::PointingHandCursor);
  {QFont f = menuBtn->font (); f.setPointSizeF (f.pointSizeF () * 1.4); menuBtn->setFont (f);}
  menuBtn->setToolTip (tr ("All menus (Ctrl+Shift+M)"));
  auto * menu = new QMenu {menuBtn};
  // i menu della barra (anche quelli aggiunti dopo, Accessori, Aiuto...) presi al momento dell'apertura;
  // clear() non cancella le voci, che appartengono ai loro menu
  // IC8TEM-Claude (7/12, bozzetto approvato, IC8TEM: «multi answer e wait-pounce si chiama dal menù a tre
  // barrette orizzontali»): in cima a ☰ Multi Answer e Caccia W&P+ (accesi/spenti) con le loro opzioni; la
  // barra in basso della vista compatta (riquadro Multi Answer, pulsante Caccia e ⚙) non c'e' piu'
  // revisione: genitore il pulsante, non il menu (menu->clear () cancella le azioni che appartengono al menu)
  auto * huntAct = new QAction {tr ("Hunt W&&P+"), menuBtn};
  huntAct->setCheckable (true);
  connect (huntAct, &QAction::triggered, this, [this] (bool on) {if (m_nbmHuntBtn && m_nbmHuntBtn->isChecked () != on) m_nbmHuntBtn->setChecked (on);});
  auto * huntOpts = new QAction {tr ("Hunt W&&P+ options…"), menuBtn};
  connect (huntOpts, &QAction::triggered, this, [this] {
      if (auto * gear = findChild<QPushButton *> (QStringLiteral ("nbmHuntGear"))) gear->click ();
    });
  connect (menu, &QMenu::aboutToShow, this, [this, menu, huntAct, huntOpts] {
      menu->clear ();
      auto * head = menu->addSection (tr ("Operating"));
      Q_UNUSED (head);
      if (m_nbmMaAct) menu->addAction (m_nbmMaAct);
      if (auto * o = findChild<QAction *> (QStringLiteral ("nbmActMaOptions"))) menu->addAction (o);
      if (m_nbmHuntBtn)
        {
          huntAct->setChecked (m_nbmHuntBtn->isChecked ());
          huntAct->setToolTip (m_nbmHuntBtn->toolTip ());
          menu->addAction (huntAct);
          menu->addAction (huntOpts);
        }
      // IC8TEM-Claude (9/12, voce 99): Wait and Pounce (spunta = pulsanti W&P) e Locatori e DXCC, stesse azioni dei pulsanti
      // voce 101: e la scelta «CQ:» (sottomenu legato alla tendina, che in questa vista non si vede)
      auto * cqm = findChild<QMenu *> (QStringLiteral ("nbmMenuCqResponse"));
      nbm::wp::addOperating (menu, {nbmWaitPounceAction (), cqm && cqm->menuAction ()->isVisible () ? cqm->menuAction () : nullptr,
                                    nbmAnswerAllAction (), nbmGridAction ()});   // voce 133: rispondi a tutti
      menu->addSeparator ();
      if (auto * mb = menuBar ())
        for (auto * a : mb->actions ())
          if (a->isVisible ()) menu->addAction (a);
    });
  menuBtn->setMenu (menu);
  mk.compactMenuBtn = menuBtn;
  l->addWidget (menuBtn);

  if (!inst.isEmpty ())
    {
      auto * name = new QLabel {bar};
      name->setToolTip (tr ("Instance started with -r \"%1\"; its color marks this window").arg (inst));
      l->addWidget (name);
      mk.compactInst = name;
    }
  // colore dell'istanza: bordo in alto della riga e pallino accanto al nome
  auto paint = [this, bar, inst] {
      if (!m_nbmMock) return;
      QString const c = m_nbmMock->instColor.name ();
      // IC8TEM-Claude (8/12, osservazione O3 di IC8TEM: «togliere la riga blu in cima», urgente): il bordo
      // colorato solo per le istanze con nome (-r), per distinguere le finestre affiancate; l'istanza
      // senza nome non ha bordo
      bar->setStyleSheet (inst.isEmpty () ? QString {}
                          : QStringLiteral ("QWidget#nbmCompactBar {border-top: 3px solid %1;}").arg (c));
      if (m_nbmMock->compactInst)
        m_nbmMock->compactInst->setText (QStringLiteral ("<b style='color:%1'>●</b> <b>%2</b>").arg (c, inst.toHtmlEscaped ()));
    };
  paint ();

  // tendina Banda: le bande delle pillole visibili (scelte in «Pulsanti di modi e bande» e HF / VHF-UHF)
  auto * band = new NbmPopupCombo {bar};
  band->setToolTip (tr ("Choose the band"));
  band->setSizeAdjustPolicy (QComboBox::AdjustToContents);
  band->beforePopup = [this] {nbmFillCompactCombos (true);};
  connect (band, QOverload<int>::of (&QComboBox::activated), this, [this, band] (int i) {
      auto * b = qobject_cast<QPushButton *> (band->itemData (i).value<QObject *> ());
      if (b && !b->isChecked ()) b->click ();   // come il clic sulla pillola
    });
  mk.compactBand = band;
  l->addWidget (band);

  // tendina Modo: gli stessi modi delle pillole (azioni del menu Modo e modi MS di MSHV)
  mk.compactModes.clear ();
  for (auto const& m : std::initializer_list<QPair<char const *, QAction *>> {
         {"FT8", ui->actionFT8}, {"FT4", ui->actionFT4}, {"Q65", ui->actionQ65}, {"JT65", ui->actionJT65},
         {"MSK144", ui->actionMSK144}})
    mk.compactModes.append (qMakePair (QString::fromLatin1 (m.first), QPointer<QAction> {m.second}));
  for (auto const& m : {"MSKMS", "FSK441", "JTMS", "ISCAT", "JT6M"})
    if (auto * a = m_nbmMsPills.value (QString::fromLatin1 (m)))
      mk.compactModes.append (qMakePair (QString::fromLatin1 (m), QPointer<QAction> {a}));
  mk.compactModes.append (qMakePair (QStringLiteral ("WSPR"), QPointer<QAction> {ui->actionWSPR}));
  mk.compactModes.append (qMakePair (QStringLiteral ("Echo"), QPointer<QAction> {ui->actionEcho}));
  auto * mode = new NbmPopupCombo {bar};
  mode->setToolTip (tr ("Choose the mode"));
  mode->setSizeAdjustPolicy (QComboBox::AdjustToContents);
  mode->beforePopup = [this] {nbmFillCompactCombos (true);};
  connect (mode, QOverload<int>::of (&QComboBox::activated), this, [this, mode] (int i) {
      auto * a = qobject_cast<QAction *> (mode->itemData (i).value<QObject *> ());
      if (a && a->isEnabled () && !a->isChecked ()) a->trigger ();   // come il clic sulla pillola
      nbmFillCompactCombos (false);
    });
  mk.compactMode = mode;
  l->addWidget (mode);

  auto info = [bar, l] (QString const& tip) {
      auto * lab = new QLabel {bar};
      lab->setTextFormat (Qt::RichText);
      lab->setToolTip (tip);
      l->addWidget (lab);
      return lab;
    };
  // IC8TEM-Claude (7/12, IC8TEM: «nella vista compatta ti porto orologio e frequenza sopra»): frequenza e orologio
  // grandi come nella scheda dei comandi, poi il riquadro «TX 00/30» che si clicca per andare primo o secondo
  mk.compactFreq = info (tr ("Dial frequency of the radio"));
  mk.compactFreq->setTextFormat (Qt::PlainText);
  // voce 104: grandezza delle cifre in %1 (18 punti, 14 se la fascia e' stretta: NbmCompactBarFit)
  QString const freqCss = QStringLiteral ("QLabel {font-family: \"Courier New\", \"Liberation Mono\", monospace; font-size: %1pt; font-weight: 700;"
                                          " border: 1px solid #5a6478; border-radius: 5px; padding: 0px 10px;}");
  mk.compactFreq->setStyleSheet (freqCss.arg (18));
  mk.compactClock = info (tr ("UTC time"));
  mk.compactClock->setTextFormat (Qt::PlainText);
  QString const clockCss = QStringLiteral ("QLabel {background: #2e300c; color: #9fdcff; border: 2px solid #6f6f1f; border-radius: 5px;"
                                           " font-family: \"Courier New\", \"Liberation Mono\", monospace; font-size: %1pt; font-weight: 700; padding: 0px 8px;}");
  mk.compactClock->setStyleSheet (clockCss.arg (18));
  mk.compactPeriod = info (tr ("Seconds of the minute at which I transmit: click to switch between first and second period (as JTDX)"));
  mk.compactPeriod->setTextFormat (Qt::PlainText);
  mk.compactPeriod->setProperty ("nbmTxToggle", true);
  mk.compactPeriod->setCursor (Qt::PointingHandCursor);
  mk.compactPeriod->installEventFilter (this);
  l->addWidget (nbmMakeRxPeriodCombo (bar));   // IC8TEM-Claude (9/12, voce 97): RX in un solo periodo, accanto a «TX 1st/odd»
  // IC8TEM-Claude (8/12, bozzetto approvato, IC8TEM: «il bottone filtri ... affianco al bottone 00/30 15/45 nella fascia
  // in alto», «no il contrario», «accompagna con un fumetto»): clic = filtri accesi/spenti (verde = accesi, come la
  // casella «Filtri» della vista normale), tasto destro = finestra dei filtri
  {
    auto * fb = new QPushButton {tr ("Filters"), bar};
    fb->setObjectName ("nbmCompactFilter");
    fb->setCheckable (true);
    fb->setChecked (m_nbmFilter.enabled);
    fb->setCursor (Qt::PointingHandCursor);
    fb->setToolTip (tr ("Click: turn the filters on or off · Right click: LoTW only, hide worked before, band groups, only new, and the filters window"));
    fb->setStyleSheet (QStringLiteral ("QPushButton#nbmCompactFilter {font-weight: 700; padding: 4px 10px;}"
                                       "QPushButton#nbmCompactFilter:checked {background: #1f7a2e; color: #e9ffe9; border: 1px solid #2fa443;}"));
    fb->setContextMenuPolicy (Qt::CustomContextMenu);
    connect (fb, &QPushButton::clicked, this, [this] (bool on) {
        if (m_nbmFilterBox) m_nbmFilterBox->setChecked (on);   // stessa strada della casella (registro, impostazioni)
        else
          {
            m_settings->setValue ("NBM/Filter/On", on);
            m_nbmFilter.enabled = on;
            LOG_INFO ("Filtri decodifiche: " << (on ? "accesi" : "spenti") << " (continenti " << (QStringList {m_nbmFilter.continents.begin (), m_nbmFilter.continents.end ()}).join (' ').toStdString () << ", solo nuovi " << (m_nbmFilter.onlyNew ? "si'" : "no") << ", solo LoTW " << (m_nbmHideNonLotw && m_nbmHideNonLotw->isChecked () ? "si'" : "no") << ")");
          }
      });
    // IC8TEM-Claude (9/12, IC8TEM, urgenza massima: «queste altre opzioni esterne al bottone filtri le metti nel pulsante
    // "filtri" quando visualizzo la vista compatta, così io posso controllare»): col tasto destro le opzioni generali che
    // nella vista normale stanno sotto la casella Filtri, piu' «solo nuovi» (che da solo puo' nascondere quasi tutto)
    connect (fb, &QWidget::customContextMenuRequested, this, [this, fb] (QPoint const& pos) {
        QMenu menu {this};
        menu.addAction (tr ("Filters window…"), this, [this] {nbmFilterDialog ();});
        menu.addSeparator ();
        nbmAddGeneralFilterActions (&menu);
        menu.exec (fb->mapToGlobal (pos));
      });
    l->addWidget (fb);
    // IC8TEM-Claude (8/12, voce 60, IC8TEM: «il livello lo sposti affianco a filtri e riformuli compattando»):
    // barretta del livello audio (colore dello stato: verde giusto, arancio e rosso troppo basso/alto) e i dB in piccolo
    {
      auto * lv = new QProgressBar {bar};
      lv->setObjectName ("nbmCompactLevel");
      lv->setRange (0, 90);
      lv->setTextVisible (false);
      lv->setFixedSize (64, 10);
      lv->hide ();
      l->addWidget (lv, 0, Qt::AlignVCenter);
      mk.compactLevel = lv;
      auto * db = new QLabel {bar};
      db->setObjectName ("nbmMuted");
      {QFont sf = db->font (); sf.setPointSizeF (sf.pointSizeF () * 0.85); db->setFont (sf);}
      db->hide ();
      l->addWidget (db);
      mk.compactLevelDb = db;
    }
    mk.compactFilter = fb;
    // IC8TEM-Claude (9/12, voce 99): Wait and Pounce anche nella fascia (vista compatta G19 e MSHV)
    mk.compactWp = nbmWaitPounceButton (bar, QStringLiteral ("nbmCompactWp"));
    l->addWidget (mk.compactWp);
    // IC8TEM-Claude (9/12, IC8TEM: «il pulsante locatori e dxcc lo metti nella vista compatta affianco a filtri»)
    {
      auto * gw = new QPushButton {tr ("Locators and DXCC…"), bar};
      gw->setObjectName ("nbmCompactGrid");
      gw->setCursor (Qt::PointingHandCursor);
      gw->setToolTip (tr ("Locators and DXCC window: worked and confirmed grids and countries on the map"));
      gw->setStyleSheet (QStringLiteral ("QPushButton#nbmCompactGrid {padding: 4px 8px;}"));
      connect (gw, &QPushButton::clicked, this, [this] {nbmGridWindow ();});
      l->addWidget (gw);
      mk.compactGrid = gw;
    }
  }
  l->addStretch (1);
  mk.compactAudio = info (tr ("Audio level"));
  mk.compactCat = info (tr ("CAT"));
  // IC8TEM-Claude (10/12, voce 104: G19 in 750 px, in tedesco la frequenza tagliata a 960 px): se la riga non ci sta
  // cedono, in quest'ordine, gli spazi, la scritta di Locatori e DXCC, «nessuna radio» e il livello. Dalla voce 172
  // anche nella vista MSHV (prima li' cedevano solo spazi e scritta)
  if (mk.compactGrid)
    {
      nbm::compactbar::Parts parts;
      parts.grid = mk.compactGrid;
      parts.gridFull = mk.compactGrid->text ();
      parts.gridShort = tr ("DXCC…");
      parts.cat = mk.compactCat;
      parts.level = {mk.compactLevel.data (), mk.compactLevelDb.data (), mk.compactAudio.data ()};
      parts.digits = {mk.compactFreq.data (), mk.compactClock.data ()};
      parts.bigPt = 18;
      parts.smallPt = 14;
      parts.setSmall = [freqCss, clockCss, freq = mk.compactFreq, clock = mk.compactClock] (bool small) {
          QString const pt = QString::number (small ? 14 : 18);
          if (freq) freq->setStyleSheet (freqCss.arg (pt));
          if (clock) clock->setStyleSheet (clockCss.arg (pt));
        };
      parts.wp = mk.compactWp;
      parts.wpHiddenProperty = nbm::wp::viewHiddenProperty;   // voce 99: la sincronizzazione di W&P non lo rimette
      // IC8TEM-Claude (11/12, voce 172: vista MSHV in tedesco a 960 px, frequenza tagliata «144,174»): gli scalini
      // valgono anche nella MSHV, che usa questa fascia. Li' il livello e' «● NN dB» (compactAudio), nella compatta la
      // barretta con i dB: inView dice al Fitter quale dei due c'e', cosi' non conta ne' lascia segnato quello dell'altra vista
      parts.allow = [this] {return m_nbmMock && (m_nbmMock->compactView || m_nbmMock->mshvView);};
      parts.inView = [this] (QWidget const * x) {
          if (!m_nbmMock) return true;
          bool const mshv = m_nbmMock->mshvView && !m_nbmMock->compactView;
          if (x == m_nbmMock->compactAudio.data ()) return mshv;
          if (x == m_nbmMock->compactLevel.data () || x == m_nbmMock->compactLevelDb.data ()) return !mshv;
          return true;
        };
      parts.changed = [this] {QTimer::singleShot (0, this, [this] {nbmWaitPounceSync (); nbmRefreshCompactBar ();});};
      mk.compactBarFit = new nbm::compactbar::Fitter {bar, l, parts};
    }
  bar->hide ();
  ui->verticalLayout_6->insertWidget (0, bar);
  mk.compactBar = bar;

  // Multi Answer spento: al posto della scheda, un riquadro piccolo con l'interruttore e due righe
  if (mk.rightLayout)
    {
      auto * c = card (nullptr);   // il layout lo mette nella colonna destra
      auto * cl = new QVBoxLayout {c};
      cl->setContentsMargins (12, 8, 12, 8);
      cl->setSpacing (4);
      auto * head = new QHBoxLayout;
      head->addWidget (label (tr ("Multi Answer"), "nbmCardTitle", c), 1);
      if (m_nbmMaAct)
        {
          // il riquadro c'e' solo a Multi Answer spento: il pulsante accende (stessa voce del menu FT8/FT4)
          auto * t = new QPushButton {tr ("Turn on"), c};
          t->setCursor (Qt::PointingHandCursor);
          connect (t, &QPushButton::clicked, this, [this] {if (m_nbmMaAct) m_nbmMaAct->setChecked (true);});
          head->addWidget (t);
        }
      cl->addLayout (head);
      auto * why = label (tr ("Off. When on, it answers in turn whoever calls you after your CQ. Options: ☰ › Accessories › FT8/FT4."), "nbmMuted", c);
      why->setWordWrap (true);
      cl->addWidget (why);
      c->hide ();
      mk.rightLayout->addWidget (c, 0);
      mk.maOffCard = c;
    }

  // Vista › Compatta (spostata vicino a «Disposizione finestra» da nbmMenuTree)
  auto * act = new QAction {tr ("Compact view"), this};
  act->setObjectName (QStringLiteral ("nbmActCompact"));
  act->setCheckable (true);
  act->setShortcut (QKeySequence {QStringLiteral ("Ctrl+Shift+P")});   // Ctrl+L(+Maiusc) e' la ricerca del nominativo
  act->setToolTip (tr ("One command row instead of menus and pills, Band Activity full height and a narrow right column: two NBMODES side by side on one screen"));
  connect (act, &QAction::toggled, this, [this] (bool on) {
      m_settings->setValue ("NBM/Layout/Compact", on);
      LOG_INFO ("Vista compatta " << (on ? "accesa" : "spenta") << " dall'operatore");
      // IC8TEM-Claude (8/12, voce 67): una vista sola: la compatta toglie la disposizione MSHV
      if (on && m_nbmMock && m_nbmMock->mshvView)
        {
          m_settings->setValue ("NBM/Layout/Mshv", false);
          nbmApplyMshvLayout (false);
        }
      // IC8TEM-Claude (8/12, vista JTDX): idem per la disposizione JTDX (i widget prestati tornano prima)
      if (on && m_nbmMock && m_nbmMock->jtdxView)
        {
          m_settings->setValue ("NBM/Layout/Jtdx", false);
          nbmApplyJtdxLayout (false);
        }
      // IC8TEM-Claude (10/12, voce 149, revisione): misure del divisore della vista di prima, prese qui (prima del
      // carattere e della fascia della compatta, che le cambiano: 256/812 invece di 435/270 a 1130 px) e rimesse
      // uscendo, cosi' la colonna allargata nella compatta non resta larga nella vista normale. All'avvio gia' in
      // vista compatta non ci sono: uscendo decide la disposizione, come prima
      if (on && m_nbmMock && !m_nbmMock->g19)
        {
          m_nbmMock->g19Split = ui->decodes_splitter->sizes ();
          m_nbmMock->g19SplitRight = m_nbmMock->qsoRight;
          LOG_INFO ("Vista compatta: divisore delle decodifiche della vista di prima " << m_nbmMock->g19Split.value (0)
                    << "/" << m_nbmMock->g19Split.value (1));
        }
      // IC8TEM-Claude (7/12): carattere della vista compatta (MS Shell Dlg 2) acceso/spento con la vista
      applyApplicationStyle (m_config.text_font (), ui->actionUse_Dark_Style->isChecked ());
      nbmApplyCompact (on);
      // IC8TEM-Claude (8/12, voce 60, G19): la prima volta lo Spettro va subito sotto la finestra, largo uguale e alto
      // circa 350 px (bozzetto: finestra principale circa 950x640, Spettro circa 950x350); poi resta dove lo mette l'operatore
      if (on && m_wideGraph && !m_settings->value ("NBM/Layout/CompactSpectrumPlaced", false).toBool ())
        QTimer::singleShot (400, this, [this] {
            if (!m_wideGraph || !m_nbmMock || !m_nbmMock->compactView) return;
            QRect const avail = screen () ? screen ()->availableGeometry () : QRect {};
            QRect const fg = frameGeometry ();
            int const h = std::min (350, std::max (200, avail.isValid () ? avail.bottom () - fg.bottom () - 40 : 350));
            m_wideGraph->showNormal ();
            m_wideGraph->resize (width (), h);
            m_wideGraph->move (fg.left (), fg.bottom () + 1);
            m_settings->setValue ("NBM/Layout/CompactSpectrumPlaced", true);
            LOG_INFO ("Vista compatta: Spettro messo sotto la finestra (" << width () << "x" << h << ")");
          });
    });
  ui->menuView->addAction (act);
  addAction (act);   // la scorciatoia funziona anche con la barra dei menu nascosta
  mk.compactAct = act;
  // Vista › Colore dell'istanza…: ogni istanza ha le sue impostazioni (-r), quindi il colore vale solo per questa
  auto * colorAct = new QAction {tr ("Instance color…"), this};
  colorAct->setObjectName (QStringLiteral ("nbmActInstanceColor"));
  colorAct->setToolTip (tr ("Color of this instance in the compact view (top border of the command row)"));
  connect (colorAct, &QAction::triggered, this, [this, paint] {
      if (!m_nbmMock) return;
      QColor const c = QColorDialog::getColor (m_nbmMock->instColor, this, tr ("Instance color"));
      if (!c.isValid ()) return;
      m_settings->setValue ("NBM/Instance/Color", c.name ());
      m_nbmMock->instColor = c;
      paint ();
      nbmApplyInstanceMark ();   // voce 118: striscia dello Spettro e icona col colore nuovo in ogni vista
      if (m_nbmMock->compactView) nbmApplyInstanceLook (true);   // voce 60: icona e Spettro col colore nuovo
      LOG_INFO ("Colore dell'istanza scelto dall'operatore: " << c.name ().toStdString ());
    });
  ui->menuView->addAction (colorAct);
  auto * menuAct = new QAction {tr ("Open the ☰ menu"), this};
  menuAct->setShortcut (QKeySequence {QStringLiteral ("Ctrl+Shift+M")});
  connect (menuAct, &QAction::triggered, this, [this] {
      if (m_nbmMock && m_nbmMock->compactView && m_nbmMock->compactMenuBtn) m_nbmMock->compactMenuBtn->showMenu ();
    });
  menuAct->setEnabled (false);   // la accende nbmApplyCompact
  addAction (menuAct);
  mk.compactMenuAct = menuAct;

  // IC8TEM-Claude (8/12, voce 67, IC8TEM: «scelta in Vista › Disposizione finestra, accanto a normale e compatta»):
  // tre voci esclusive in fondo al sottomenu; «Vista compatta» (Ctrl+Maiusc+P) resta dov'era e va d'accordo con queste
  if (auto * arr = findChild<QMenu *> (QStringLiteral ("nbmMenuArrangement")))
    {
      arr->addSection (tr ("View"));
      auto * grp = new QActionGroup {arr};
      grp->setExclusive (true);
      auto add = [&] (QString const& text, QString const& tip, char const * name) {
          auto * a = arr->addAction (text);
          a->setObjectName (QString::fromLatin1 (name));
          a->setToolTip (tip);
          a->setCheckable (true);
          grp->addAction (a);
          return a;
        };
      mk.viewNormalAct = add (tr ("Normal view"), tr ("Menus, band and mode pills, decode windows and the command card as usual"),
                              "nbmActViewNormal");
      mk.viewCompactAct = add (tr ("Compact view"), act->toolTip (), "nbmActViewCompact");
      mk.viewMshvAct = add (tr ("MSHV view"),
                            tr ("Single window as in MSHV-IC8TEM: command row on top, meteor scatter display inside the window, "
                                "mode and band pills, the two decode windows side by side and the command card below"),
                            "nbmActViewMshv");
      // IC8TEM-Claude (8/12, bozzetto JTDX-approvato): quarta scelta, la disposizione di JTDX
      mk.viewJtdxAct = add (tr ("JTDX view"),
                            tr ("Layout as in JTDX: Band Activity on the left at full height, the commands above and below the RX "
                                "frequency window, a narrow column on the right with power, Tune, Monitor and Stop"),
                            "nbmActViewJtdx");
      auto setJtdx = [this] (bool on) {
          if (!m_nbmMock || m_nbmMock->jtdxView == on) return;
          m_settings->setValue ("NBM/Layout/Jtdx", on);
          LOG_INFO ("Disposizione JTDX " << (on ? "accesa" : "spenta") << " dall'operatore");
          nbmApplyJtdxLayout (on);
        };
      auto setMshv = [this] (bool on) {
          if (!m_nbmMock || m_nbmMock->mshvView == on) return;
          m_settings->setValue ("NBM/Layout/Mshv", on);
          LOG_INFO ("Disposizione MSHV " << (on ? "accesa" : "spenta") << " dall'operatore");
          nbmApplyMshvLayout (on);
        };
      connect (mk.viewNormalAct.data (), &QAction::triggered, this, [this, setMshv, setJtdx] {
          if (m_nbmMock && m_nbmMock->compactView && m_nbmMock->compactAct) m_nbmMock->compactAct->setChecked (false);
          setMshv (false);
          setJtdx (false);
          nbmSyncViewActions ();
        });
      connect (mk.viewCompactAct.data (), &QAction::triggered, this, [this] {
          if (m_nbmMock && m_nbmMock->compactAct) m_nbmMock->compactAct->setChecked (true);
          nbmSyncViewActions ();
        });
      connect (mk.viewMshvAct.data (), &QAction::triggered, this, [setMshv, setJtdx, this] {
          setJtdx (false);
          setMshv (true);
          nbmSyncViewActions ();
        });
      connect (mk.viewJtdxAct.data (), &QAction::triggered, this, [setJtdx, this] {
          setJtdx (true);   // esce da sola dalla compatta e dalla MSHV (nbmApplyJtdxLayout)
          nbmSyncViewActions ();
        });
      nbmSyncViewActions ();
    }

  if (m_settings->value ("NBM/Layout/Compact", false).toBool ())
    {
      LOG_INFO ("Vista compatta all'avvio (istanza " << (inst.isEmpty () ? std::string {"senza nome"} : inst.toStdString ()) << ")");
      nbmApplyCompact (true);   // spunta la voce senza passare dal suo segnale (niente «dall'operatore» nel registro)
      // di nuovo a costruzione finita: le voci con scorciatoia aggiunte ai menu dopo di qui
      QTimer::singleShot (0, this, [this] {if (m_nbmMock && m_nbmMock->compactView) nbmApplyCompact (true);});
    }
  else if (m_settings->value ("NBM/Layout/Mshv", false).toBool ())
    {
      LOG_INFO ("Disposizione MSHV all'avvio");
      nbmApplyMshvLayout (true);
      QTimer::singleShot (0, this, [this] {if (m_nbmMock && m_nbmMock->mshvView) nbmApplyCompact (false);});
    }
  else if (m_settings->value ("NBM/Layout/Jtdx", false).toBool ())
    {
      // a costruzione finita: i widget da prestare devono essere gia' tutti al loro posto
      LOG_INFO ("Disposizione JTDX all'avvio");
      QTimer::singleShot (0, this, [this] {if (m_nbmMock && !m_nbmMock->compactView && !m_nbmMock->mshvView) nbmApplyJtdxLayout (true);});
    }
}

// IC8TEM-Claude (8/12, voce 67): spunta di Normale / Compatta / MSHV nel sottomenu «Disposizione finestra»
void MainWindow::nbmSyncViewActions ()
{
  if (!m_nbmMock) return;
  auto& mk = *m_nbmMock;
  auto set = [] (QAction * a, bool on) {if (a && a->isChecked () != on) {QSignalBlocker b {a}; a->setChecked (on);}};
  set (mk.viewNormalAct, !mk.compactView && !mk.mshvView && !mk.jtdxView);
  set (mk.viewCompactAct, mk.compactView);
  set (mk.viewMshvAct, mk.mshvView && !mk.compactView);
  set (mk.viewJtdxAct, mk.jtdxView && !mk.compactView && !mk.mshvView);
}

// IC8TEM-Claude (8/12, voce 67, bozzetto docs/bozzetti/MSHV-approvato.*, IC8TEM: «si va bene, inizia a compilare»).
// Disposizione MSHV a finestra singola, come MSHV-IC8TEM ma con i colori del tema di adesso:
//  - in alto la fascia della vista compatta (☰ con tutti i menu, banda, modo, frequenza, ora UTC, TX 1st/odd, Filtri,
//    audio, CAT); la barra dei menu sparisce;
//  - sotto, dentro la finestra, il display MS (periodo corrente e precedente) con Tono/Contrasto, 2D/1D, D1/D2 a
//    destra e la riga Velocita', Inizio, Banda, Salva 1/2, livello della riga bianca, ZAP, NB2; poi la riga del modo
//    (Decodifica tutto, Tempo reale, TX, livello audio);
//  - pillole dei modi e delle bande in alto (mai nella colonna destra), Attivita' di banda e Frequenza RX affiancate
//    con la scheda dei comandi sotto (disposizione classica); frequenza, orologio e TX 00/30 della scheda non si
//    ripetono (sono nella fascia); niente colonna Stato/Code/Decodifica, Multi Answer sotto Frequenza RX come nella
//    vista compatta.
// Uscendo tutto torna com'era: il display MS torna una finestra a se' (aperta solo se lo era prima).
void MainWindow::nbmApplyMshvLayout (bool on)
{
  if (!m_nbmMock || !m_nbmMock->compactBar) return;
  auto& mk = *m_nbmMock;
  // una vista sola: entrando si esce dalla compatta (carattere e impostazione li sistema la sua voce)
  if (on && mk.compactView && mk.compactAct) mk.compactAct->setChecked (false);
  if (on && mk.jtdxView)   // IC8TEM-Claude (8/12): ... e dalla disposizione JTDX
    {
      m_settings->setValue ("NBM/Layout/Jtdx", false);
      nbmApplyJtdxLayout (false);
    }
  // IC8TEM-Claude (11/12, voce 320, dopo le foto prima/dopo): la scheda stretta (compattazione 4) esiste solo nella vista
  // normale. Prima di entrare in questa vista torna alla 3, com'era nella 1.9.0: la vista prende in prestito i widget della
  // scheda dai loro posti di sempre (nella JTDX W&P e DXCC finivano in fondo ai pulsanti e la finestra si alzava di 140 px)
  if (on && mk.compact >= 4) nbmSetCardCompact (3);
  bool const changed = mk.mshvView != on;
  mk.mshvView = on;
  // IC8TEM-Claude (12/12, IZ7NLJ, revisione): uscendo dalla MSHV le righe dei comandi, Menu', Watchdog e la barra MS
  // tornano a casa subito: verso la vista compatta o la JTDX la scheda e' nascosta e nbmSetCardCompact non gira, e
  // QSO_controls_widget restava nel tab che quelle viste prendono in prestito
  if (!on)
    {
      nbmMsStatusExtras (m_nbmPing ? m_nbmPing->findChild<QWidget *> (QStringLiteral ("nbmPingStatus")) : nullptr, mk.volRow, mk.cmdRow3,
                         ui->cbBypass, mk.msBar, ui->cbMenus, mk.wdLabel, m_nbmWatchdogSpin, mk.msStatusGap1, mk.msStatusGap2, false);
      nbmSplitCmdRow1 (mk.cmdHome, ui->QSO_controls_widget, ui->gridLayout_7, findChild<QWidget *> (QStringLiteral ("modeParameterPanel")),
                       findChild<QWidget *> (QStringLiteral ("modeParameterForm")), mk.bigRow, ui->stopButton, mk.row1FormGap, false);
      if (!mk.jtdxView && !mk.g19) nbmCapTxTabs (ui->tabWidget, ui->tx1, ui->txb1, mk.txColumn);
      nbmJoinCmdRows (mk.cmdHome, mk.cmdRow2, mk.cmdRow3, m_nbmHuntStatus, mk.cmdJoinGap, false);
    }
  if (on)
    {
      if (!mk.mshvTop)
        {
          auto * top = new QWidget {ui->centralWidget};
          top->setObjectName ("nbmMshvTop");
          auto * l = new QVBoxLayout {top};
          l->setContentsMargins (0, 0, 0, 0);   // O9: bordi a zero come MSHV
          l->setSpacing (0);
          ui->verticalLayout_6->insertWidget (ui->verticalLayout_6->indexOf (mk.compactBar) + 1, top, 0);
          mk.mshvTop = top;
        }
      if (changed && m_nbmPing && !m_nbmPing->embedded ()) mk.pingWasOpen = m_nbmPing->isVisible ();
      nbmMshvSyncContent ();   // O9: display MS nei modi MS, waterfall di WSJT-X/JTDX negli altri
      mk.mshvTop->show ();
    }
  else
    {
      nbmMshvMsSide (false);   // voce 95: i comandi tornano sotto Tx1-Tx6
      nbmMshvSyncContent ();   // tutti e due tornano finestre a se'
      if (changed && m_nbmPing && !m_nbmPing->embedded () && mk.pingWasOpen) m_nbmPing->showNormal ();
      mk.pingWasOpen = false;
      if (mk.mshvTop) mk.mshvTop->hide ();
    }
  nbmApplyCompact (mk.compactView);   // parti in comune con la vista compatta: barra dei menu, fascia, colonna destra
  // Attivita' di banda e Frequenza RX a meta' come nel bozzetto; uscendo tornano le misure dell'operatore (dopo che la
  // disposizione si e' assestata: nbmFitMainArrangementSoon gira al giro successivo del ciclo degli eventi)
  if (changed)
    {
      if (on) mk.mshvSplit = ui->decodes_splitter->sizes ();
      // voce 149 (revisione): con la vista compatta accesa le misure restano della vista (non si salvano)
      ui->decodes_splitter->setProperty ("nbmMshv", on || mk.g19);
      QTimer::singleShot (300, this, [this, on] {
          if (!m_nbmMock || m_nbmMock->mshvView != on) return;
          auto& m = *m_nbmMock;
          // compatta accesa uscendo dalla MSHV: le misure di prima si rimettono all'uscita dalla compatta
          if (!on && m.g19)
            {
              if (m.mshvSplit.size () == 2) {m.g19Split = m.mshvSplit; m.g19SplitRight = m.qsoRight;}
              m.mshvSplit.clear ();
              return;
            }
          auto * sp = ui->decodes_splitter;
          if (!on) sp->setProperty ("nbmMshvAuto", false);   // IZ7NLJ (12/12): fuori dalla MSHV il divisore e' dell'operatore
          if (on)
            {
              if (m.qsoRight) return;   // classica non entra: resta la disposizione che entra
              int const tot = std::max (sp->width () - sp->handleWidth (), 2);
              // IC8TEM-Claude (11/12, IZ7NLJ, schermata 1.9.0 MSK144 a 1280 px): a meta' l'Attivita' di banda tagliava il
              // paese («Netherlands (…») e Messaggi Tx restava quasi sempre vuoto: 65% alle decodifiche, 35% a Messaggi Tx
              // (a 1024 px Messaggi Tx resta sui 350 px, quanto una riga MSK144 tipica).
              // 12/12, IC8TEM ha ridisegnato la schermata con una freccia che porta il divisore a meta' circa (x=560 su
              // 1240): 45% all'Attivita' di banda, 55% a Messaggi Tx
              int const band = tot * 45 / 100;
              sp->setSizes ({band, tot - band});
              // e la proporzione resta quando la finestra cambia misura, finche' l'operatore non sposta lui il divisore:
              // il divisore si metteva con la finestra non ancora alla sua misura e poi tutto il calo andava a Messaggi Tx
              // (foto a 1256 px: 1063/169 px)
              sp->setProperty ("nbmMshvAuto", true);
              if (!sp->property ("nbmMshvWatch").toBool ())
                {
                  sp->setProperty ("nbmMshvWatch", true);
                  connect (sp, &QSplitter::splitterMoved, this, [sp] {sp->setProperty ("nbmMshvAuto", false);});
                  sp->installEventFilter (new NbmArrangeWatch {[this, sp] {
                      QTimer::singleShot (0, this, [this, sp] {
                          if (!m_nbmMock || !m_nbmMock->mshvView || m_nbmMock->qsoRight || !sp->property ("nbmMshvAuto").toBool ()) return;
                          auto const s = sp->sizes ();
                          if (s.size () != 2) return;
                          int const tot = s[0] + s[1];
                          int const band = tot * 45 / 100;
                          if (std::abs (s[0] - band) > 4) sp->setSizes ({band, tot - band});
                        });
                    }, sp});
                }
            }
          else if (m.mshvSplit.size () == 2 && m.mshvSplit[0] > 0 && m.mshvSplit[1] > 0)
            {
              if (m.qsoRight) m.sizesLeft = m.mshvSplit;   // valgono quando si torna alla classica
              else sp->setSizes (m.mshvSplit);
              m.mshvSplit.clear ();
            }
        });
    }
  if (changed)
    LOG_INFO ("Disposizione MSHV " << (on ? (nbmIsMsMode () ? "applicata: fascia in alto, display MS nella finestra, decodifiche affiancate"
                                                            : "applicata: fascia in alto, waterfall nella finestra, decodifiche affiancate")
                                         : "tolta: finestra normale"));
}

// IC8TEM-Claude (8/12, bozzetto docs/bozzetti/JTDX-approvato.*, IC8TEM: «Approvato»). Disposizione JTDX, FASE 1 (solo
// disposizione, con i widget che NBMODES ha gia'):
//  - barra dei menu come sempre, niente pillole, niente fascia della vista compatta, niente colonna Stato/Code;
//  - Attivita' di banda a sinistra a tutta altezza, larga 49 caratteri (pallino e paese dopo 42 caratteri in tutte
//    le viste: DisplayText::nbmMarkerColumn);
//  - al centro, sopra Frequenza RX, i comandi fitti: S, frequenza, ora UTC, TX 15/45; banda, Menu, Tx Hz, Rapporto;
//    DX Call, Locatore DX, Hound; nominativo e locatore DX, Rx Hz; Cerca, Aggiungi, AutoSeq;
//  - sotto Frequenza RX: Abilita TX/Ferma TX, Registra QSO/Cancella, Sync/SWL, Filtri, Decodifica; Genera messaggi,
//    Tx1-Tx6 con i pallini; lo strumento del livello;
//  - colonna stretta a destra: Vol TX in verticale, Accorda, Monitor, Ferma; in fondo la barra di stato di WSJT-X.
// Fasi 2 e 3 (8/12): Spot, ▲▼, DT, Ricercati (= Caccia W&P+), righe dei filtri (nominativi, locatori, paesi), AGCc,
// Pulisci DX, SkipTx1, Bypass, 1 QSO, Risp. B4, CL (riduzione dei candidati FT8), AutoTX (= AutoSeq) e Tx/Rx Split
// (= Blocca la Freq Tx) sono comandi nuovi della vista legati a impostazioni gia' esistenti. Manca la riga (pre/suf)fisso
// (NBMODES non ha quel filtro). Uscendo ogni widget prestato torna nel suo layout, alla sua posizione, con le sue misure.
void MainWindow::nbmApplyJtdxLayout (bool on)
{
  if (!m_nbmMock || !m_nbmMock->compactBar || !m_nbmMock->rightLayout || !m_nbmMock->qsoCard) return;
  auto& mk = *m_nbmMock;
  // una vista sola: entrando si esce dalla compatta e dalla MSHV
  if (on && mk.compactView && mk.compactAct) mk.compactAct->setChecked (false);
  if (on && mk.mshvView)
    {
      m_settings->setValue ("NBM/Layout/Mshv", false);
      nbmApplyMshvLayout (false);
    }
  if (mk.jtdxView == on)
    {
      nbmSyncViewActions ();
      return;
    }

  // layout (anche annidato) che contiene il widget
  std::function<QLayout * (QLayout *, QWidget *)> findIn = [&findIn] (QLayout * l, QWidget * w) -> QLayout * {
      if (!l || !w) return nullptr;
      if (l->indexOf (w) >= 0) return l;
      for (int i = 0; i < l->count (); ++i)
        if (auto * r = findIn (l->itemAt (i)->layout (), w)) return r;
      return nullptr;
    };
  auto * sp = ui->decodes_splitter;
  auto * band = sp->widget (0);
  QWidget * const rb[] {ui->txrb1, ui->txrb2, ui->txrb3, ui->txrb4, ui->txrb5, ui->txrb6};
  QWidget * const tb[] {ui->txb1, ui->txb2, ui->txb3, ui->txb4, ui->txb5, ui->txb6};
  QWidget * const tx[] {ui->tx1, ui->tx2, ui->tx3, ui->tx4, ui->tx5, ui->tx6};

  // IC8TEM-Claude (11/12, voce 320, dopo le foto prima/dopo): la scheda stretta (compattazione 4) esiste solo nella vista
  // normale. Prima di entrare in questa vista torna alla 3, com'era nella 1.9.0: la vista prende in prestito i widget della
  // scheda dai loro posti di sempre (nella JTDX W&P e DXCC finivano in fondo ai pulsanti e la finestra si alzava di 140 px)
  if (on && mk.compact >= 4) nbmSetCardCompact (3);
  if (on)
    {
      mk.jtdxView = true;
      nbmApplyCompact (false);   // parti in comune: barra dei menu, pillole via, colonna destra stretta

      auto borrow = [&] (QWidget * w) -> QWidget * {
          if (!w) return nullptr;
          NbmMockup::Borrowed b;
          b.w = w;
          b.parent = w->parentWidget ();
          b.minS = w->minimumSize ();
          b.maxS = w->maximumSize ();
          b.pol = w->sizePolicy ();
          if (auto * l = findIn (b.parent ? b.parent->layout () : nullptr, w))
            {
              b.layout = l;
              b.index = l->indexOf (w);
              if (auto * it = l->itemAt (b.index)) b.align = it->alignment ();
              if (auto * g = qobject_cast<QGridLayout *> (l)) g->getItemPosition (b.index, &b.row, &b.col, &b.rowSpan, &b.colSpan);
              else if (auto * bx = qobject_cast<QBoxLayout *> (l)) b.stretch = bx->stretch (b.index);
              l->removeWidget (w);
            }
          mk.jtdxBorrowed << b;
          return w;
        };
      auto box = [] (QWidget * parent, char const * name, bool vertical) {
          auto * w = new QWidget {parent};
          w->setObjectName (QString::fromLatin1 (name));
          if (vertical) new QVBoxLayout {w}; else new QHBoxLayout {w};
          w->layout ()->setContentsMargins (0, 0, 0, 0);
          w->layout ()->setSpacing (3);
          return w;
        };
      if (!mk.jtdxTop)
        {
          mk.jtdxTop = new QWidget {mk.rightCol};
          mk.jtdxTop->setObjectName ("nbmJtdxTop");
          auto * g = new QGridLayout {mk.jtdxTop};
          g->setContentsMargins (0, 0, 0, 0);
          g->setHorizontalSpacing (3);
          g->setVerticalSpacing (3);
          for (int c = 0; c < 5; ++c) g->setColumnStretch (c, 1);
          mk.jtdxBottom = box (mk.rightCol, "nbmJtdxBottom", false);
        }
      auto * g = static_cast<QGridLayout *> (mk.jtdxTop->layout ());
      auto put = [&] (QWidget * w, int r, int c, int cs = 1) {if (borrow (w)) g->addWidget (w, r, c, 1, cs);};
      // riga 0: S, frequenza (due colonne), ora UTC, TX 15/45
      put (ui->readFreq, 0, 0);
      put (ui->labDialFreq, 0, 1, 2);
      put (findChild<QWidget *> (QStringLiteral ("nbmBigClock")), 0, 3);
      put (findChild<QWidget *> (QStringLiteral ("nbmTxBox")), 0, 4);
      // riga 1: banda, [Spot: fase 2], Menu, Tx Hz, Rapporto
      put (ui->bandComboBox, 1, 0);
      put (ui->cbMenus, 1, 2);
      put (ui->TxFreqSpinBox, 1, 3);
      put (ui->rptSpinBox, 1, 4);
      // riga 2: DX Call, Locatore DX, [▲▼: fase 2], [CL: fase 3], Hound
      put (ui->DX_Call_Button, 2, 0);
      put (ui->label_4, 2, 1);
      put (ui->houndButton, 2, 4);
      // riga 3: nominativo DX, locatore DX, Rx Hz, [DT: fase 3], [Auto TX: fase 2]
      put (ui->dxCallEntry, 3, 0);
      put (ui->dxGridEntry, 3, 1);
      put (ui->RxFreqSpinBox, 3, 2);
      // riga 4: Cerca, Aggiungi, [Tx/Rx split, Ricercati: fase 2], AutoSeq
      put (ui->lookupButton, 4, 0);
      put (ui->addButton, 4, 1);
      put (ui->cbAutoSeq, 4, 4);

      // IC8TEM-Claude (8/12, IC8TEM: «procedi con fase 2 e 3»): i comandi del bozzetto che NBMODES aveva solo nei menu o
      // nelle Impostazioni. Sono widget nuovi della vista (uscendo si cancellano) e ognuno resta allineato a quello che
      // comanda: la stessa cosa si cambia anche dal menu o dalle Impostazioni, ogni mezzo secondo si ricontrolla
      auto own = [&mk] (QWidget * w) {mk.jtdxOwn << w; return w;};
      auto mirror = [this, &mk] (QAbstractButton * b, std::function<bool ()> get, std::function<void (bool)> set) {
          b->setCheckable (true);
          b->setChecked (get ());
          // acceso = blu, come i pulsanti del cluster (il tema non distingue un QPushButton premuto)
          if (qobject_cast<QPushButton *> (b))
            b->setStyleSheet (QStringLiteral ("QPushButton:checked {background: #1e6fd9; color: white; border-color: #1e6fd9;}"));
          connect (b, &QAbstractButton::toggled, this, [get, set] (bool v) {if (v != get ()) set (v);});
          mk.jtdxSyncs << [b = QPointer<QAbstractButton> {b}, get] {
              if (b && b->isChecked () != get ()) {QSignalBlocker k {b}; b->setChecked (get ());}
            };
          return b;
        };
      auto pushB = [&own] (QString const& text, QString const& tip, QWidget * parent) {
          auto * b = new QPushButton {text, parent};
          b->setToolTip (tip);
          b->setMinimumWidth (0);
          b->setSizePolicy (QSizePolicy::Expanding, QSizePolicy::Expanding);
          own (b);
          return b;
        };
      // riga 1: Spot = PSK Reporter (la casella delle Impostazioni, anche a radio spenta)
      {
        auto * spot = new QCheckBox {tr ("Spot"), mk.jtdxTop};
        spot->setObjectName ("nbmJtdxSpot");
        spot->setToolTip (tr ("Send the decodes to PSK Reporter (the same box as in Settings)"));
        own (spot);
        mirror (spot, [this] {return m_config.spot_to_psk_reporter_setting ();}, [this] (bool v) {
            m_config.set_spot_to_psk_reporter (v);
            if (v) pskSetLocal (nominalRxBand ());
            else m_psk_Reporter.sendReport (true);   // come chiudendo le Impostazioni: chiude la connessione
            LOG_INFO ("Vista JTDX: Spot (PSK Reporter) " << (v ? "acceso" : "spento"));
          });
        g->addWidget (spot, 1, 1);
      }
      // riga 2: ▲ = Tx come Rx, ▼ = Rx come Tx (i due pulsanti di WSJT-X accanto a Tx e Rx)
      {
        auto * w = own (new QWidget {mk.jtdxTop});
        auto * h = new QHBoxLayout {w};
        h->setContentsMargins (0, 0, 0, 0);
        h->setSpacing (3);
        auto * up = pushB (QStringLiteral ("▲"), tr ("Tx frequency = Rx frequency"), w);
        auto * dn = pushB (QStringLiteral ("▼"), tr ("Rx frequency = Tx frequency"), w);
        up->setObjectName ("nbmJtdxR2T");
        dn->setObjectName ("nbmJtdxT2R");
        h->addWidget (up);
        h->addWidget (dn);
        connect (up, &QPushButton::clicked, this, [this] {on_pbR2T_clicked ();});
        connect (dn, &QPushButton::clicked, this, [this] {on_pbT2R_clicked ();});
        g->addWidget (w, 2, 2);
      }
      // riga 3: DT = ritardo fra PTT e audio TX (Impostazioni)
      {
        auto * dt = new QDoubleSpinBox {mk.jtdxTop};
        own (dt);
        dt->setObjectName ("nbmJtdxDt");
        dt->setPrefix (tr ("DT "));
        dt->setSuffix (QStringLiteral (" s"));
        dt->setDecimals (1);
        dt->setRange (0.0, 0.5);
        dt->setSingleStep (0.1);
        dt->setToolTip (tr ("Delay between PTT and the start of the TX audio (the same value as in Settings)"));
        dt->setValue (m_config.txDelay ());
        dt->setMinimumWidth (0);
        dt->setSizePolicy (QSizePolicy::Expanding, dt->sizePolicy ().verticalPolicy ());
        connect (dt, QOverload<double>::of (&QDoubleSpinBox::valueChanged), this, [this] (double v) {
            if (qAbs (v - m_config.txDelay ()) < 0.01) return;
            m_config.set_tx_delay (v);
            LOG_INFO ("Vista JTDX: DT (ritardo TX) " << v << " s");
          });
        mk.jtdxSyncs << [this, dt = QPointer<QDoubleSpinBox> {dt}] {
            if (dt && !dt->hasFocus () && qAbs (dt->value () - m_config.txDelay ()) > 0.01)
              {
                QSignalBlocker k {dt};
                dt->setValue (m_config.txDelay ());
              }
          };
        g->addWidget (dt, 3, 3);
      }
      // riga 4: Ricercati = Caccia W&P+ (lista Ricercati, menu Strumenti)
      // IC8TEM-Claude (11/12, voce 291, IC8TEM: «mi metti un tickbox che faccia scomparire le righe del wanted», con la
      // foto della vista JTDX e il segno accanto a «Ricercati»): nella stessa cella, a destra di Ricercati, la casella
      // «Nascondi» che toglie le tre righe nominativi/locatori/paesi sopra Frequenza RX (piu' spazio alle
      // decodifiche). I filtri restano accesi: si nasconde solo la riga per scriverli
      auto * wantedCell = own (new QWidget {mk.jtdxTop});
      wantedCell->setObjectName ("nbmJtdxWantedCell");
      auto * wantedRow = new QHBoxLayout {wantedCell};
      wantedRow->setContentsMargins (0, 0, 0, 0);
      wantedRow->setSpacing (6);
      if (m_nbmHuntBtn)
        {
          auto * w = new QCheckBox {tr ("Wanted"), wantedCell};
          w->setObjectName ("nbmJtdxWanted");
          w->setToolTip (m_nbmHuntBtn->toolTip ());
          own (w);
          mirror (w, [this] {return m_nbmHuntBtn && m_nbmHuntBtn->isChecked ();},
                  [this] (bool v) {if (m_nbmHuntBtn) m_nbmHuntBtn->setChecked (v);});
          wantedRow->addWidget (w);
        }
      g->addWidget (wantedCell, 4, 3);
      // IC8TEM-Claude (9/12, IC8TEM: «CL è la percentuale di candidate list thinning ... Autotx è uguale al comando AutoSeq
      // ... TX/RX split è la copia del comando "blocca la freq tx". Per opportunità puoi scegliere anche le formulazioni
      // da JTDX che non necessitano di traduzioni»): scritte di JTDX, suggerimenti gia' tradotti dei comandi che copiano
      // riga 2: CL = riduzione dei candidati FT8 in percentuale libera (NBM/CandThin, come il menu Decodifica; Auto = 0)
      {
        auto * cl = new QSpinBox {mk.jtdxTop};
        own (cl);
        cl->setObjectName ("nbmJtdxCl");
        cl->setPrefix (QStringLiteral ("CL "));
        cl->setSuffix (QStringLiteral (" %"));
        cl->setRange (5, 100);   // 5 = Auto (il regolatore sceglie i gradini); 10-100 = valore fisso
        cl->setSingleStep (5);
        cl->setSpecialValueText (QStringLiteral ("CL Auto"));
        auto * menu = findChild<QMenu *> (QStringLiteral ("nbmMenuThinning"));
        if (menu) cl->setToolTip (menu->toolTip ());
        auto fromSetting = [this] {
            int const v = m_settings->value ("NBM/CandThin", 0).toInt ();
            return v >= 10 && v <= 100 ? v : 5;
          };
        cl->setValue (fromSetting ());
        cl->setMinimumWidth (0);
        cl->setSizePolicy (QSizePolicy::Expanding, cl->sizePolicy ().verticalPolicy ());
        connect (cl, QOverload<int>::of (&QSpinBox::valueChanged), this, [this, menu] (int v) {
            int const val = v < 10 ? 0 : v;
            if (m_settings->value ("NBM/CandThin", 0).toInt () == val) return;
            m_settings->setValue ("NBM/CandThin", val);
            cancelPendingFt8Decode ("decoder setting changed");   // come il menu: il regolatore riparte da 0
            m_nbmLoad.reset ();
            // il menu segue: la voce col valore uguale, nessuna se il valore non e' fra quelle
            if (menu)
              {
                static int const values[] {0, 100, 60, 40, 25};   // le voci del menu, nell'ordine (mainwindow.cpp)
                auto const acts = menu->actions ();
                for (int i = 0; i < acts.size (); ++i)
                  {
                    auto * a = acts[i];
                    auto * grp = a->actionGroup ();
                    if (grp) grp->setExclusive (false);
                    QSignalBlocker k {a};
                    a->setChecked (i < 5 && values[i] == val);
                    if (grp) grp->setExclusive (true);
                  }
              }
            LOG_INFO ("Vista JTDX: CL (riduzione dei candidati FT8) " << (val == 0 ? std::string {"automatico"} : std::to_string (val) + "%"));
          });
        mk.jtdxSyncs << [cl = QPointer<QSpinBox> {cl}, fromSetting] {
            if (cl && !cl->hasFocus () && cl->value () != fromSetting ()) {QSignalBlocker k {cl}; cl->setValue (fromSetting ());}
          };
        g->addWidget (cl, 2, 3);
      }
      // riga 3: AutoTX = AutoSeq; riga 4: Tx/Rx Split = Blocca la Freq Tx
      {
        auto * at = pushB (QStringLiteral ("AutoTX"), ui->cbAutoSeq->toolTip (), mk.jtdxTop);
        at->setObjectName ("nbmJtdxAutoTx");
        mirror (at, [this] {return ui->cbAutoSeq->isChecked ();}, [this] (bool v) {ui->cbAutoSeq->setChecked (v);});
        g->addWidget (at, 3, 4);
        auto * sp2 = pushB (QStringLiteral ("Tx/Rx Split"), ui->cbHoldTxFreq->toolTip (), mk.jtdxTop);
        sp2->setObjectName ("nbmJtdxTxRxSplit");
        mirror (sp2, [this] {return ui->cbHoldTxFreq->isChecked ();}, [this] (bool v) {ui->cbHoldTxFreq->setChecked (v);});
        g->addWidget (sp2, 4, 2);
      }

      // le righe dei filtri di JTDX, sopra Frequenza RX: nominativi (parole chiave «nascondi»), locatori e paesi
      // (finestra Filtri, «nascondi»). Il (pre/suf)fisso di JTDX non c'e': in NBMODES non esiste un filtro cosi'
      auto * filt = own (new QWidget {mk.rightCol});
      filt->setObjectName ("nbmJtdxFilters");
      {
        auto * fg = new QGridLayout {filt};
        fg->setContentsMargins (0, 0, 0, 0);
        fg->setHorizontalSpacing (3);
        fg->setVerticalSpacing (2);
        fg->setColumnStretch (1, 1);
        auto row = [&] (int r, QString const& label, QString const& tip, std::function<QString ()> get,
                        std::function<void (QString const&)> set, std::function<bool ()> getOn,
                        std::function<void (bool)> setOn) {
            // voce 98: riga e colonna nella proprieta nbmFiltRC (r*10+c): nbmJtdxFiltersOneRow li ridispone
            auto * lab = new QLabel {label, filt};
            lab->setProperty ("nbmFiltRC", r * 10);
            fg->addWidget (lab, r, 0);
            auto * e = new QLineEdit {get (), filt};
            e->setProperty ("nbmFiltRC", r * 10 + 1);
            e->setToolTip (tip);
            fg->addWidget (e, r, 1);
            connect (e, &QLineEdit::editingFinished, this, [e, get, set] {if (e->text () != get ()) set (e->text ());});
            auto * clr = new QPushButton {tr ("Clr"), filt};
            clr->setToolTip (tr ("Empty this list"));
            clr->setProperty ("nbmFiltRC", r * 10 + 2);
            fg->addWidget (clr, r, 2);
            connect (clr, &QPushButton::clicked, this, [e, set] {e->clear (); set (QString {});});
            mk.jtdxSyncs << [e = QPointer<QLineEdit> {e}, get] {
                if (e && !e->hasFocus () && e->text () != get ()) {QSignalBlocker k {e}; e->setText (get ());}
              };
            if (getOn)
              {
                auto * on = new QCheckBox {filt};
                on->setToolTip (tr ("List switched on"));
                on->setProperty ("nbmFiltRC", r * 10 + 3);
                fg->addWidget (on, r, 3);
                mirror (on, getOn, setOn);
              }
          };
        auto kwSet = [this] (std::function<void (nbm::KeywordFilters&)> change) {
            auto kw = m_config.keyword_filters ();
            change (kw);
            m_config.set_keyword_filters (kw);
            nbmLoadFilter ();
          };
        row (0, tr ("callsigns:"), tr ("Hide the messages with these callsigns or words (Filters › Keywords › hide)"),
             [this] {return nbm::KeywordFilters::joinBoxes (m_config.keyword_filters ().black);},
             [this, kwSet] (QString const& t) {
               kwSet ([&t] (nbm::KeywordFilters& kw) {kw.black = nbm::KeywordFilters::splitToBoxes (t);});
               LOG_INFO ("Vista JTDX: filtro nominativi [" << t << "]");
             },
             [this] {return m_config.keyword_filters ().blacklisted;},
             [kwSet] (bool v) {kwSet ([v] (nbm::KeywordFilters& kw) {kw.blacklisted = v;});});
        auto settingRow = [&] (int r, QString const& label, QString const& tip, QString const& key) {
            row (r, label, tip, [this, key] {return m_settings->value (key).toString ();},
                 [this, key] (QString const& t) {
                   m_settings->setValue (key, t);
                   nbmLoadFilter ();
                   LOG_INFO ("Vista JTDX: filtro " << key << " [" << t << "]");
                 }, {}, {});
          };
        settingRow (1, tr ("grids:"), tr ("Hide these grids, e.g. JN*, KN05 (Filters › Grids › hide; with Filters on)"),
                    QStringLiteral ("NBM/Filter/GridNo"));
        settingRow (2, tr ("countries:"), tr ("Hide these countries, e.g. Italy, OH, SP (Filters › DXCC › hide; with Filters on)"),
                    QStringLiteral ("NBM/Filter/DxccNo"));
      }
      // voce 291: casella accanto a Ricercati; la scelta resta fra un avvio e l'altro (NBM/Jtdx/HideFilterRows)
      {
        auto * hide = new QCheckBox {tr ("Hide"), wantedCell};
        own (hide);
        hide->setObjectName ("nbmJtdxHideFilters");
        hide->setToolTip (tr ("Hide the callsigns, grids and countries rows above RX Frequency to give more room to the "
                              "decodes. The filters keep working; untick to edit them again"));
        hide->setChecked (m_settings->value ("NBM/Jtdx/HideFilterRows", false).toBool ());
        connect (hide, &QCheckBox::toggled, this, [this, f = QPointer<QWidget> {filt}] (bool on) {
            m_settings->setValue ("NBM/Jtdx/HideFilterRows", on);
            if (f) f->setVisible (!on);
            LOG_INFO ("Vista JTDX: righe dei filtri " << (on ? "nascoste" : "mostrate") << " dall'operatore");
          });
        wantedRow->addWidget (hide);
        wantedRow->addStretch (1);
      }
      for (QWidget * w : std::initializer_list<QWidget *> {ui->readFreq, ui->bandComboBox, ui->TxFreqSpinBox, ui->rptSpinBox,
                                                          ui->dxCallEntry, ui->dxGridEntry, ui->RxFreqSpinBox, ui->lookupButton,
                                                          ui->addButton, ui->houndButton, ui->DX_Call_Button})
        {
          w->setMinimumWidth (0);
          w->setSizePolicy (QSizePolicy::Expanding, w->sizePolicy ().verticalPolicy ());
        }
      ui->readFreq->setSizePolicy (QSizePolicy::Fixed, QSizePolicy::Fixed);   // la «S» verde resta tonda

      // sotto Frequenza RX: pulsanti 2x5, Genera messaggi e Tx1-Tx6, livello
      auto * bl = static_cast<QBoxLayout *> (mk.jtdxBottom->layout ());
      bl->setSpacing (6);
      auto * gridW = new QWidget {mk.jtdxBottom};
      gridW->setObjectName ("nbmJtdxButtons");
      auto * bg = new QGridLayout {gridW};
      bg->setContentsMargins (0, 0, 0, 0);
      bg->setSpacing (3);
      auto putB = [&] (QWidget * w, int r, int c) {
          if (!borrow (w)) return;
          w->setMinimumWidth (0);
          w->setSizePolicy (QSizePolicy::Expanding, QSizePolicy::Expanding);
          bg->addWidget (w, r, c);
        };
      // IC8TEM-Claude (10/12 sera, voce 162, bozzetto C scelto da IC8TEM: «vista jtdx: se inserisci i bottoni di wait and
      // pounce negli spazi liberi a centro plancia, sposti gli altri bottoni di destra, sotto le coppie di bottoni e
      // rimpicciolisci lo slide del livello di trasmissione, mi sa che andiamo meglio»). Prima: sei righe con una vuota
      // fra Log QSO e AGCc (Sync | SWL, nascosti in FT8), W&P | DXCC… in fondo e una colonna stretta a destra alta
      // tutta la finestra (Vol TX, Accorda, Monitor, Bypass, 1 QSO, Risp. B4, Stop). Ora sette coppie, una per ogni riga
      // di «Genera messaggi» e Tx1-Tx6: quelle di prima senza il buco, poi Accorda | Monitor, Bypass | 1 QSO,
      // Risp. B4 | Stop. W&P | DXCC… vanno a destra di SkipTx1, Vol TX corto accanto allo strumento: la colonna sparisce
      // e il centro si allarga. Sync | SWL restano sotto, in una riga che conta solo nei modi che li mostrano.
      putB (ui->autoButton, 0, 0);
      putB (ui->stopTxButton, 0, 1);
      putB (ui->logQSOButton, 1, 0);
      putB (ui->EraseButton, 1, 1);
      putB (mk.compactFilter.data (), 2, 1);   // AGCc | Filtri
      putB (ui->DecodeButton, 3, 0);           // Decodifica | Pulisci DX
      if (m_nbmAgcc)
        {
          auto * agc = pushB (tr ("AGCc"), m_nbmAgcc->toolTip (), gridW);
          agc->setObjectName ("nbmJtdxAgcc");
          mirror (agc, [this] {return m_nbmAgcc && m_nbmAgcc->isChecked ();},
                  [this] (bool v) {if (m_nbmAgcc) m_nbmAgcc->setChecked (v);});
          bg->addWidget (agc, 2, 0);
        }
      {
        auto * clr = pushB (tr ("Clear DX"), tr ("Empty DX callsign and grid and the reports: the QSO starts over"), gridW);
        clr->setObjectName ("nbmJtdxClearDx");
        connect (clr, &QPushButton::clicked, this, [this] {
            LOG_INFO ("Vista JTDX: Pulisci DX");
            clearDX ();
          });
        bg->addWidget (clr, 3, 1);
      }
      // voce 162: Accorda | Monitor dalla colonna destra
      putB (mk.tuneW.data (), 4, 0);
      putB (ui->monitorButton, 4, 1);
      // Bypass (scavalca i filtri, la casella BP), 1 QSO (TX spento dopo il 73, Impostazioni), Risp. B4 (rispondi
      // anche ai gia' lavorati = contrario di «Ignora i gia' lavorati in banda», menu)
      {
        auto * bp = pushB (tr ("Bypass"), ui->cbBypass->toolTip (), gridW);
        bp->setObjectName ("nbmJtdxBypass");
        mirror (bp, [this] {return ui->cbBypass->isChecked ();}, [this] (bool v) {ui->cbBypass->setChecked (v);});
        bg->addWidget (bp, 5, 0);
        auto * one = pushB (tr ("1 QSO"), tr ("Switch TX off after sending 73 (the same box as in Settings)"), gridW);
        one->setObjectName ("nbmJtdxOneQso");
        mirror (one, [this] {return m_config.disable_TX_on_73 ();}, [this] (bool v) {
            m_config.set_disable_TX_on_73 (v);
            LOG_INFO ("Vista JTDX: 1 QSO (TX spento dopo il 73) " << (v ? "acceso" : "spento"));
          });
        bg->addWidget (one, 5, 1);
        auto * b4 = pushB (tr ("Ans. B4"), tr ("Answer also the stations already worked on this band (off = Ignore stations worked before on band)"), gridW);
        b4->setObjectName ("nbmJtdxAnsB4");
        mirror (b4, [this] {return !ui->actionIgnoreB4->isChecked ();}, [this] (bool v) {
            if (ui->actionIgnoreB4->isChecked () == v) ui->actionIgnoreB4->trigger ();
          });
        bg->addWidget (b4, 6, 0);
      }
      putB (ui->stopButton, 6, 1);
      putB (ui->syncSpinBox, 7, 0);
      putB (ui->cbSWL, 7, 1);
      // voce 162: niente piu' findChildren<QToolButton *> qui (revisione): avrebbe allargato anche la freccia ▾ di Accorda,
      // che sta dentro tuneW, non e' prestata e restava Expanding anche fuori dalla vista
      for (int r = 0; r < 7; ++r) bg->setRowStretch (r, 1);
      bg->setRowStretch (7, 0);   // Sync | SWL: niente spazio quando sono nascosti (FT8, FT4...)
      bl->addWidget (gridW, 0);
      auto * txCol = new QWidget {mk.jtdxBottom};
      txCol->setObjectName ("nbmJtdxTx");
      auto * tv = new QVBoxLayout {txCol};
      tv->setContentsMargins (0, 0, 0, 0);
      tv->setSpacing (3);
      auto * gen = new QHBoxLayout;
      gen->setSpacing (6);
      if (borrow (ui->genStdMsgsPushButton)) gen->addWidget (ui->genStdMsgsPushButton);
      // voce 148: il pulsante Macro accanto a «Genera messaggi std» anche nella vista JTDX
      if (borrow (findChild<QPushButton *> (QStringLiteral ("nbmMsMacrosButton"))))
        gen->addWidget (findChild<QPushButton *> (QStringLiteral ("nbmMsMacrosButton")));
      if (borrow (ui->comboBoxCQ)) gen->addWidget (ui->comboBoxCQ);
      if (borrow (ui->cbCQTx)) gen->addWidget (ui->cbCQTx);
      // IC8TEM-Claude (11/12, voce 350): «Rientro CQ» segue la casella «Tx CQ» (prestato dopo: si rende prima, stesso ordine)
      if (borrow (m_nbmCqReturnBtn.data ())) gen->addWidget (m_nbmCqReturnBtn);
      {
        // SkipTx1 = il doppio clic su Tx 1 di WSJT-X (si parte da Tx2)
        auto * skip = new QCheckBox {tr ("SkipTx1"), txCol};
        skip->setObjectName ("nbmJtdxSkipTx1");
        skip->setToolTip (tr ("Start the QSO from Tx 2, without Tx 1 (the same as a double click on Tx 1)"));
        own (skip);
        mirror (skip, [this] {return !ui->tx1->isEnabled ();}, [this] (bool v) {
            toggle_tx1_enabled_preference ();
            LOG_INFO ("Vista JTDX: SkipTx1 " << (v ? "acceso" : "spento"));
          });
        gen->addWidget (skip);
      }
      gen->addStretch (1);
      // IC8TEM-Claude (10/12, voce 162, bozzetto C): W&P | Locatori e DXCC (voce 99, stesse azioni delle altre viste e
      // del menu) nello spazio vuoto a destra di SkipTx1, prima in fondo alle coppie
      auto * wpB = nbmWaitPounceButton (txCol, QStringLiteral ("nbmJtdxWp"));
      auto * gridB = nbmGridButton (txCol, QStringLiteral ("nbmJtdxGrid"), tr ("DXCC…"));
      for (auto * b : {wpB, gridB})
        {
          b->setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Fixed);
          b->setMaximumHeight (nbm::txrows::compactRowHeight (ui->tx1));
          gen->addWidget (b);
        }
      tv->addLayout (gen);
      // finestra stretta (1024x768: gia' prima «Genera messaggi standard» era tagliato): se la riga non ha posto per
      // tutti, W&P | DXCC… scendono in una riga sotto le coppie e tornano su quando c'e' posto (12 px di margine,
      // cosi' non saltano avanti e indietro). Ogni mezzo secondo, con gli altri riallineamenti della vista
      mk.jtdxSyncs << [tc = QPointer<QWidget> {txCol}, gw = QPointer<QWidget> {gridW},
                       wp = QPointer<QToolButton> {wpB}, gr = QPointer<QToolButton> {gridB}, gen, bg] {
          if (!tc || !gw || !wp || !gr) return;
          bool const inGen = gen->indexOf (wp) >= 0;
          int need = 0, n = 0;
          for (int i = 0; i < gen->count (); ++i)
            if (auto * w = gen->itemAt (i)->widget ())
              if (!w->isHidden () && w != wp && w != gr) {need += w->sizeHint ().width (); ++n;}
          // conta solo i pulsanti visibili (W&P e' nascosto nei modi senza Wait and Pounce, nbmWaitPounceSync)
          for (auto * b : {wp.data (), gr.data ()}) if (!b->isHidden ()) {need += b->sizeHint ().width (); ++n;}
          need += gen->spacing () * std::max (0, n - 1);
          int const have = tc->width ();
          bool const wantGen = have >= need + (inGen ? 0 : 12);
          if (wantGen == inGen) return;
          for (auto * b : {wp.data (), gr.data ()})
            {
              if (wantGen)
                {
                  bg->removeWidget (b);
                  b->setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Fixed);
                  gen->addWidget (b);
                }
              else
                {
                  gen->removeWidget (b);
                  b->setSizePolicy (QSizePolicy::Expanding, QSizePolicy::Expanding);
                  bg->addWidget (b, 8, b == wp ? 0 : 1);
                }
            }
          LOG_INFO ("Vista JTDX: W&P | DXCC " << (wantGen ? "accanto a SkipTx1" : "sotto le coppie")
                    << " (riga Tx larga " << have << " px, servono " << need << ")");
        };
      if (borrow (ui->controls_stack_widget)) tv->addWidget (ui->controls_stack_widget, 1);
      bl->addWidget (txCol, 1);
      if (borrow (ui->signal_meter_widget)) bl->addWidget (ui->signal_meter_widget, 0);
      ui->signal_meter_widget->show ();   // fuori dalla vista JTDX resta nascosto (G1)
      // IC8TEM-Claude (10/12, voce 162, IC8TEM: «rimpicciolisci lo slide del livello di trasmissione»): Vol TX in
      // verticale (come Pwr di JTDX) accanto allo strumento, alto quanto le righe Tx; prima era nella colonna destra,
      // alto quasi tutta la finestra
      {
        auto * volW = new QWidget {mk.jtdxBottom};
        volW->setObjectName ("nbmJtdxVol");
        auto * vl = new QVBoxLayout {volW};
        vl->setContentsMargins (0, 0, 0, 0);
        vl->setSpacing (2);
        if (borrow (ui->label)) vl->addWidget (ui->label, 0, Qt::AlignHCenter);
        if (borrow (ui->outAttenuation))
          {
            ui->outAttenuation->setOrientation (Qt::Vertical);
            ui->outAttenuation->setMinimumSize (0, 60);
            ui->outAttenuation->setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Expanding);
            vl->addWidget (ui->outAttenuation, 1, Qt::AlignHCenter);
          }
        bl->addWidget (volW, 0);
      }
      // Tx1-Tx6 in colonna come JTDX: messaggio, pallino, Tx n (fuori dalla vista li rimette nbmPlaceTxRows)
      {
        auto * tg = ui->gridLayout_6;
        for (int i = 0; i < 6; ++i) {tg->removeWidget (rb[i]); tg->removeWidget (tb[i]); tg->removeWidget (tx[i]);}
        for (int c = 0; c < 8; ++c) tg->setColumnStretch (c, 0);
        for (int r = 0; r < 8; ++r) tg->setRowStretch (r, 0);
        for (int i = 0; i < 6; ++i)
          {
            tg->addWidget (tx[i], i, 0);
            tg->addWidget (rb[i], i, 1);
            tg->addWidget (tb[i], i, 2);
            rb[i]->show ();
          }
        tg->setColumnStretch (0, 1);
        tg->setVerticalSpacing (3);
        // IC8TEM-Claude (9/12, voce 98, IZ7NLJ): la scheda Tx aveva ancora il massimo di TRE righe lasciato dalla vista
        // compatta o dalla disposizione normale in griglia: sei righe alte pochi pixel, e Frequenza RX con tutto lo
        // spazio vuoto. Qui minimo e massimo per sei righe intere; quando l'altezza manca cede Frequenza RX
        mk.jtdxTabsMin = ui->tabWidget->minimumHeight ();
        // righe alte quanto il campo di testo (i pulsanti Tx n non di piu': uscendo tornano senza limite)
        int const rowH = nbm::txrows::compactRowHeight (ui->tx1);
        for (int i = 0; i < 6; ++i) tb[i]->setMaximumHeight (rowH);
        int const txH = nbm::txrows::fitColumn (ui->tabWidget, tg, rowH);
        LOG_INFO ("Vista JTDX: Tx1-Tx6 in colonna, riga " << rowH << " px, scheda " << txH << " px");
      }

      // IC8TEM-Claude (9/12, voce 98, IZ7NLJ 1440x900; mezzo schermo 1366x768): comandi in alto (tranne la riga della
      // frequenza), righe dei filtri e «Genera messaggi» alti quanto un campo di testo, 2 px fra le righe. La colonna
      // chiedeva ~755 px di finestra: a 1366x768 la finestra usciva dallo schermo e Tx5-Tx6 restavano sotto. Quello
      // che avanza va a Frequenza RX. (Uscendo: i widget prestati tornano con le loro misure; i nuovi si cancellano.)
      {
        int const rowH = nbm::txrows::compactRowHeight (ui->tx1);
        g->setVerticalSpacing (2);
        for (int i = 0; i < g->count (); ++i)
          {
            int r, c, rs, cs;
            g->getItemPosition (i, &r, &c, &rs, &cs);
            if (r < 1) continue;   // S, frequenza, ora e TX ss: il loro carattere grande
            if (auto * w = g->itemAt (i)->widget ())
              {
                w->setMaximumHeight (rowH);
                for (auto * b : w->findChildren<QPushButton *> (QString {}, Qt::FindDirectChildrenOnly)) b->setMaximumHeight (rowH);   // ▲▼
              }
          }
        if (auto * fg = qobject_cast<QGridLayout *> (filt->layout ()))
          {
            fg->setVerticalSpacing (2);
            for (auto * w : filt->findChildren<QWidget *> (QString {}, Qt::FindDirectChildrenOnly)) w->setMaximumHeight (rowH);
          }
        for (QWidget * w : std::initializer_list<QWidget *> {ui->genStdMsgsPushButton, ui->comboBoxCQ}) w->setMaximumHeight (rowH);
        // filtri su una riga con la finestra bassa: subito e a ogni riallineamento (dopo la vista compatta
        // nbmFitMainArrangement puo' uscire prima, finche' la colonna sinistra non e' mostrata)
        nbmJtdxFiltersOneRow (filt, height () < 800);
        mk.jtdxSyncs << [this, f = QPointer<QWidget> {filt}] {
            if (f && nbmJtdxFiltersOneRow (f, height () < 800))
              LOG_INFO ("Vista JTDX: filtri su " << (height () < 800 ? "una riga" : "tre righe") << " (finestra " << width () << "x" << height () << ")");
          };
      }

      // al loro posto: sopra e sotto Frequenza RX, colonna a destra del corpo
      int const rh = mk.rightLayout->indexOf (ui->rh_decodes_widget);
      mk.rightLayout->insertWidget (std::max (rh, 0), mk.jtdxTop, 0);
      mk.rightLayout->insertWidget (mk.rightLayout->indexOf (ui->rh_decodes_widget), filt, 0);
      mk.rightLayout->insertWidget (mk.rightLayout->indexOf (ui->rh_decodes_widget) + 1, mk.jtdxBottom, 0);
      if (!mk.jtdxSyncTimer)
        {
          mk.jtdxSyncTimer = new QTimer {this};
          connect (mk.jtdxSyncTimer, &QTimer::timeout, this, [this] {
              if (m_nbmMock) for (auto const& f : m_nbmMock->jtdxSyncs) f ();
            });
        }
      mk.jtdxSyncTimer->start (500);
      // con le righe dei filtri l'altezza puo' mancare: si stringe Frequenza RX, non i messaggi Tx1-Tx6
      // (la misura minima di controls_stack_widget torna com'era uscendo: e' fra i widget prestati)
      QTimer::singleShot (0, this, [this] {
          if (!m_nbmMock || !m_nbmMock->jtdxView) return;
          auto * st = ui->controls_stack_widget;
          st->setMinimumHeight (std::max (st->minimumHeight (), ui->gridLayout_6->sizeHint ().height ()));
        });
      mk.jtdxTop->show ();
      filt->setVisible (!m_settings->value ("NBM/Jtdx/HideFilterRows", false).toBool ());   // voce 291
      mk.jtdxBottom->show ();

      // la scheda dei comandi resta vuota di quello che serve: via (vista SWL: la ricorda nbmSyncLowerPanel)
      mk.qsoWant = !mk.qsoCard->isHidden ();
      mk.qsoCard->hide ();
      statusBar ()->show ();

      // Attivita' di banda larga 49 caratteri (piu' cornice e barra di scorrimento)
      mk.jtdxSplit = sp->sizes ();
      if (band)
        {
          mk.bandMin = band->minimumSize ();
          mk.bandMax = band->maximumSize ();
          auto * b = ui->decodedTextBrowser;
          QFontMetrics const fm {b->contentFont ()};
          int w = fm.horizontalAdvance (QString {49, QLatin1Char ('0')}) + 2 * b->frameWidth ()
              + 2 * int (b->document ()->documentMargin ()) + b->verticalScrollBar ()->sizeHint ().width () + 4;
          if (auto * l = band->layout ()) w += l->contentsMargins ().left () + l->contentsMargins ().right ();
          // voce 98: 49 caratteri sono il massimo; il minimo e' quello «stretto» del pannello (fino al «CQ»), cosi'
          // con un carattere grande la colonna destra non finisce sotto il pannello (vedi nbmJtdxBandWidth)
          band->setMinimumWidth (std::min (w, nbmBandPaneMinWidth (ui->decodedTextBrowser, band, true)));
          band->setMaximumWidth (w);
          // il divisore deve dare al pannello proprio quella larghezza (niente striscia vuota accanto)
          auto fitBand = [this] {
              if (!m_nbmMock || !m_nbmMock->jtdxView) return;
              auto * s = ui->decodes_splitter;
              int const want = nbmJtdxBandWidth (s);
              auto const sz = s->sizes ();
              if (want > 0 && sz.size () >= 2 && sz[0] != want && s->width () > want + 100)
                s->setSizes ({want, s->width () - s->handleWidth () - want});
            };
          for (int ms : {0, 300}) QTimer::singleShot (ms, this, fitBand);
          // IC8TEM-Claude (9/12, prova a 1600: striscia vuota quando la finestra si ridimensiona dopo l'avvio): il
          // riallineamento di ogni mezzo secondo rimette anche il divisore alla larghezza del pannello
          mk.jtdxSyncs << fitBand;
        }
      sp->setProperty ("nbmMshv", true);   // misure del divisore della vista: non si salvano (writeSettings)
      // voce 98: in Attivita' di banda e Frequenza RX solo righe intere (la prima in alto era tagliata a meta')
      ui->decodedTextBrowser->setNbmWholeLines (true);
      ui->decodedTextBrowser2->setNbmWholeLines (true);
      mk.fitKey.clear ();
      nbmFitMainArrangementSoon ();
      LOG_INFO ("Disposizione JTDX applicata: Attivita' di banda a sinistra (49 caratteri), comandi"
                " sopra e sotto Frequenza RX (voce 162: niente colonna a destra); " << mk.jtdxBorrowed.size () << " widget prestati");
    }
  else
    {
      // i comandi nuovi delle fasi 2-3 si cancellano (i widget prestati invece si rendono, qui sotto)
      if (mk.jtdxSyncTimer) mk.jtdxSyncTimer->stop ();
      mk.jtdxSyncs.clear ();
      for (auto const& w : mk.jtdxOwn) delete w.data ();
      mk.jtdxOwn.clear ();
      // si rende al contrario dell'ordine di prestito: le posizioni nei layout restano giuste
      int returned = 0;
      for (int i = mk.jtdxBorrowed.size () - 1; i >= 0; --i)
        {
          auto const b = mk.jtdxBorrowed[i];
          QWidget * w = b.w;
          if (!w) continue;
          bool const hidden = w->isHidden ();
          if (auto * cur = findIn (w->parentWidget () ? w->parentWidget ()->layout () : nullptr, w)) cur->removeWidget (w);
          if (auto * g = qobject_cast<QGridLayout *> (b.layout.data ()))
            g->addWidget (w, b.row, b.col, b.rowSpan, b.colSpan, b.align);
          else if (auto * bx = qobject_cast<QBoxLayout *> (b.layout.data ()))
            bx->insertWidget (std::max (0, std::min (b.index, bx->count ())), w, b.stretch, b.align);
          else if (b.layout)
            b.layout->addWidget (w);
          if (w->parentWidget () != b.parent) w->setParent (b.parent);
          w->setMinimumSize (b.minS);
          w->setMaximumSize (b.maxS);
          w->setSizePolicy (b.pol);
          if (w->isHidden () != hidden) w->setVisible (!hidden);
          ++returned;
        }
      mk.jtdxBorrowed.clear ();
      ui->outAttenuation->setOrientation (Qt::Horizontal);
      ui->signal_meter_widget->hide ();
      // contenitori vuoti: via dal layout (si riusano la prossima volta)
      for (QWidget * c : {mk.jtdxTop.data (), mk.jtdxBottom.data (), mk.jtdxSide.data ()})
        if (c)
          {
            if (auto * pl = findIn (c->parentWidget () ? c->parentWidget ()->layout () : nullptr, c)) pl->removeWidget (c);
            c->hide ();
          }
      if (mk.jtdxBottom)   // griglia dei pulsanti e colonna dei Tx: si rifanno ogni volta
        for (auto * child : mk.jtdxBottom->findChildren<QWidget *> (QString {}, Qt::FindDirectChildrenOnly)) delete child;
      mk.jtdxView = false;
      for (int i = 0; i < 6; ++i) rb[i]->hide ();   // NBMODES: niente pallini fuori dalla vista JTDX
      // voce 98: via i minimi delle sei righe; il massimo lo rimette nbmPlaceTxRows (tre o sei righe)
      if (mk.jtdxTabsMin >= 0) nbm::txrows::unfitColumn (ui->tabWidget, ui->gridLayout_6, mk.jtdxTabsMin);
      mk.jtdxTabsMin = -1;
      for (int i = 0; i < 6; ++i) tb[i]->setMaximumHeight (QWIDGETSIZE_MAX);
      ui->decodedTextBrowser->setNbmWholeLines (false);
      ui->decodedTextBrowser2->setNbmWholeLines (false);
      nbmPlaceTxRows (mk.txColumn);
      mk.qsoCard->setVisible (mk.qsoWant);
      statusBar ()->hide ();
      if (band)
        {
          band->setMinimumSize (mk.bandMin);
          band->setMaximumSize (mk.bandMax);
        }
      sp->setProperty ("nbmMshv", mk.mshvView || mk.g19);
      if (mk.jtdxSplit.size () == 2 && mk.jtdxSplit[0] > 0 && mk.jtdxSplit[1] > 0)
        {
          auto const split = mk.jtdxSplit;
          QTimer::singleShot (300, this, [this, split] {
              if (!m_nbmMock || m_nbmMock->jtdxView) return;
              ui->decodes_splitter->setSizes (split);   // la disposizione non e' cambiata: la scheda era solo nascosta
            });
        }
      mk.jtdxSplit.clear ();
      mk.fitKey.clear ();
      nbmApplyCompact (mk.compactView);
      LOG_INFO ("Disposizione JTDX tolta: " << returned << " widget tornati al loro posto");
    }
  nbmSyncViewActions ();
}

void MainWindow::nbmApplyCompact (bool on)
{
  if (!m_nbmMock || !m_nbmMock->compactBar) return;
  auto& mk = *m_nbmMock;
  // IC8TEM-Claude (11/12, voce 320, dopo le foto prima/dopo): la scheda stretta (compattazione 4) esiste solo nella vista
  // normale. Prima di entrare in questa vista torna alla 3, com'era nella 1.9.0: la vista prende in prestito i widget della
  // scheda dai loro posti di sempre (nella JTDX W&P e DXCC finivano in fondo ai pulsanti e la finestra si alzava di 140 px)
  if (on && mk.compact >= 4) nbmSetCardCompact (3);
  bool const changed = mk.compactView != on;
  mk.compactView = on;
  if (!mk.mshvView) nbmMshvTighten (ui->centralWidget, false);   // O9: prima le misure di prima, poi quelle della vista
  if ((on || !mk.mshvView) && mk.msCard.side) nbmMshvMsSide (false);   // voce 95
  if (mk.compactAct && mk.compactAct->isChecked () != on)
    {
      QSignalBlocker b {mk.compactAct.data ()};
      mk.compactAct->setChecked (on);
    }
  // IC8TEM-Claude (8/12, voce 67): fascia in alto, barra dei menu nascosta e colonna destra stretta valgono anche
  // nella disposizione MSHV (bar); griglia 2x3, Tx1-Tx6 stretti e niente pillole solo nella compatta (on)
  bool const bar = on || mk.mshvView;
  if (auto * mb = menuBar ())
    {
      if (bar)
        {
          // con la barra nascosta Qt non fa scattare le scorciatoie delle voci che stanno solo nei menu:
          // le voci con una scorciatoia si legano anche alla finestra (stessa azione, nessun doppione)
          std::function<void (QMenu *)> bind = [&] (QMenu * m) {
              for (auto * a : m->actions ())
                {
                  if (a->menu ()) bind (a->menu ());
                  else if (!a->shortcut ().isEmpty () && !actions ().contains (a)) addAction (a);
                }
            };
          for (auto * a : mb->actions ()) if (a->menu ()) bind (a->menu ());
        }
      mb->setVisible (!bar);
    }
  mk.compactBar->setVisible (bar);
  if (auto * bl = mk.compactBar->layout ()) bl->setSpacing (on ? 6 : 10);   // voce 60: mezzo schermo, riga piu' fitta
  if (mk.compactMenuAct) mk.compactMenuAct->setEnabled (bar);   // fuori dalla vista il tasto resta libero
  // IC8TEM-Claude (8/12, vista JTDX): niente legenda e colonna destra stretta anche li' (la barra dei menu resta)
  if (mk.legendNormal) mk.legendNormal->setVisible (!bar && !mk.jtdxView && !mk.wspr);
  if (mk.legendWspr) mk.legendWspr->setVisible (!bar && !mk.jtdxView && mk.wspr);

  // colonna destra stretta: senza la colonna delle schede; «Code e liste» (Multi Answer) sotto i comandi
  bool const narrow = (bar || mk.jtdxView) && !mk.wspr;
  mk.asideNarrow = narrow;
  if (mk.asideScroll) mk.asideScroll->setVisible (mk.asideDetached || !narrow);   // voce 100: in finestra sempre
  if (mk.listsCard && mk.rightLayout && mk.asideLayout && narrow != mk.listsInRight)
    {
      auto * c = mk.listsCard.data ();
      if (narrow)
        {
          mk.asideLayout->removeWidget (c);
          mk.rightLayout->addWidget (c, 0);
          c->hide ();   // nascosta davvero: la mostra nbmRefreshMockup solo se serve (niente doppione col riquadro piccolo)
        }
      else
        {
          mk.rightLayout->removeWidget (c);
          // ordine di sempre: subito sotto Stato (in cima ci sono anche le schede WSPR, nascoste fuori da WSPR)
          int const at = mk.statusCard ? mk.asideLayout->indexOf (mk.statusCard) + 1 : 0;
          mk.asideLayout->insertWidget (std::max (at, 0), c);
          c->setVisible (!mk.wspr);
        }
      mk.listsInRight = narrow;
    }
  if (!narrow && mk.maOffCard) mk.maOffCard->hide ();
  // IC8TEM-Claude (7/12, bozzetto approvato): Caccia W&P+ e ⚙ nel menu ☰, non sotto i comandi; pulsanti piu' vicini
  if (m_nbmHuntBtn) m_nbmHuntBtn->setVisible (!bar);
  // voce 99: nelle viste con la fascia il W&P sta nella fascia; quello della scheda (che va a destra) si nasconde
  nbm::wp::setViewHidden (findChild<QToolButton *> (QStringLiteral ("nbmNormalWp")), bar);
  nbmWaitPounceSync ();
  if (auto * gear = findChild<QPushButton *> (QStringLiteral ("nbmHuntGear"))) gear->setVisible (!bar);
  // IC8TEM-Claude (8/12, voce 60, G19: IC8TEM ha scelto il bozzetto Istanze-compatte, il piu' compatto): la griglia
  // 2x3 dei pulsanti e i Tx1-Tx6 stretti della v4 (voce 64) non servono piu': nella compatta la scheda dei comandi
  // sparisce e i suoi widget vanno nella colonna destra (nbmApplyCompactSide). Resta solo la parte in comune con la
  // disposizione MSHV: frequenza, orologio, «TX 00/30» e barra del periodo della scheda sono doppioni della fascia
  if (mk.bigRow) mk.bigRow->setSpacing (8);
  {
    auto * qso = mk.qsoCard.data ();
    QList<QWidget *> dup {ui->labDialFreq};
    if (qso)
      for (char const * n : {"nbmBigClock", "nbmTxBox", "nbmPeriodBar"})
        if (auto * w = qso->findChild<QWidget *> (QString::fromLatin1 (n))) dup << w;
    bool const noDup = bar && !mk.wspr && mk.infoW && mk.infoW->layout ();
    for (auto * w : dup) if (w && w->isHidden () != noDup) w->setVisible (!noDup);
  }
  nbmApplyCompactSide (on && !mk.wspr);
  nbmApplyInstanceLook (on);

  // voce 67: si ricalcola sempre (anche quando cambia solo la disposizione MSHV): compatta = banda a tutta altezza,
  // MSHV = classica (le due decodifiche affiancate, la scheda sotto), altrimenti la scelta salvata
  {
    QString want;
    if (on) want = QStringLiteral ("band");
    else if (mk.mshvView) want = QStringLiteral ("classic");
    else
      {
        want = m_settings->value ("NBM/Layout/Arrangement", QStringLiteral ("auto")).toString ();
        if (want != QLatin1String ("band") && want != QLatin1String ("classic")) want = QStringLiteral ("auto");
      }
    if (changed || mk.arrangement != want) mk.arrangement = want;
  }
  nbmSyncViewActions ();
  nbmApplyLayout ();          // pillole via (o di nuovo al loro posto); ricontrolla la disposizione
  nbmFillCompactCombos (false);
  nbmRefreshCompactBar ();
  nbmRefreshMockup ();        // scheda Multi Answer o riquadro piccolo
  // IC8TEM-Claude (8/12, O9): nella disposizione MSHV margini e spaziature a zero (anche dopo che la disposizione delle
  // decodifiche si e' assestata); fuori si rimettono come erano
  if (mk.mshvView) nbmMshvTighten (ui->centralWidget, true);
  if (mk.mshvView)
    QTimer::singleShot (400, this, [this] {if (m_nbmMock && m_nbmMock->mshvView) nbmMshvTighten (ui->centralWidget, true);});
}

// IC8TEM-Claude (8/12, osservazione O9 di IC8TEM: «tutti i bordi vari devono essere azzerati come spessori, di modo da
// recuperare spazio nella finestra, come avviene per mshv»): ogni layout sotto root perde i margini e tiene al piu' 2
// pixel fra un elemento e l'altro; le misure di prima restano in memoria e tornano con on = false (solo quelle dei layout
// sotto root: lo spettro o il display MS che escono dalla finestra si riprendono le loro)
void MainWindow::nbmMshvTighten (QWidget * root, bool on)
{
  if (!m_nbmMock || !root) return;
  auto& mk = *m_nbmMock;
  auto under = [root] (QLayout * l) {
      for (QWidget * w = l ? l->parentWidget () : nullptr; w; w = w->parentWidget ())
        if (w == root) return true;
      return false;
    };
  if (!on)
    {
      for (int i = mk.tight.size () - 1; i >= 0; --i)
        {
          auto& t = mk.tight[i];
          if (t.l && !under (t.l)) continue;
          if (t.l)
            {
              t.l->setContentsMargins (t.m);
              if (auto * g = qobject_cast<QGridLayout *> (t.l.data ())) {g->setHorizontalSpacing (t.hs); g->setVerticalSpacing (t.vs);}
              else t.l->setSpacing (t.hs);
            }
          mk.tight.removeAt (i);
        }
      return;
    }
  QList<QLayout *> all = root->findChildren<QLayout *> ();
  if (root->layout () && !all.contains (root->layout ())) all.prepend (root->layout ());
  int n = 0;
  for (auto * l : all)
    {
      bool known = false;
      for (auto const& t : mk.tight) if (t.l == l) {known = true; break;}
      if (!known)
        {
          MainWindow::NbmMockup::Tight t;
          t.l = l;
          t.m = l->contentsMargins ();
          if (auto * g = qobject_cast<QGridLayout *> (l)) {t.hs = g->horizontalSpacing (); t.vs = g->verticalSpacing ();}
          else t.hs = l->spacing ();
          mk.tight << t;
          ++n;
        }
      auto tighter = [] (int s) {return s < 0 ? 2 : std::min (s, 2);};
      // IC8TEM-Claude (11/12, IZ7NLJ: schermata della 1.9.0 in MSK144, vista MSHV a 1280 px, «● 60 dB Yaesu FT-991
      // ● collegata» tagliato a destra): la fascia in alto ha un riempitivo prima del livello e della radio, che quindi
      // stanno sempre attaccati al bordo destro; con i margini a zero l'ultima lettera usciva dalla finestra. Alla fascia
      // restano 6 px a destra (il Fitter li conta nella misura della riga: NbmCompactBarFit.hpp)
      bool const isBar = mk.compactBar && l == mk.compactBar->layout ();
      QMargins const want = isBar ? QMargins {0, 0, 6, 0} : QMargins {};
      if (l->contentsMargins () != want) l->setContentsMargins (want);
      if (auto * g = qobject_cast<QGridLayout *> (l))
        {
          g->setHorizontalSpacing (tighter (g->horizontalSpacing ()));
          g->setVerticalSpacing (tighter (g->verticalSpacing ()));
        }
      else if (l->spacing () != tighter (l->spacing ())) l->setSpacing (tighter (l->spacing ()));
    }
  if (n) LOG_INFO ("Disposizione MSHV: margini a zero e spaziature a 2 pixel in " << n << " layout nuovi (" << all.size () << " in tutto)");
}

// IC8TEM-Claude (8/12, osservazione O9 di IC8TEM: «in ft8 ft4 lo stile di grafica mshv mette lo spettrogramma del
// meteor scatter e non implementa il waterfall a cascata verticale tipico di wsjtx e jtdx. questo deve essere interno
// alla finestra»): nella disposizione MSHV il display MS sta nella finestra solo nei modi meteor scatter; negli altri
// (FT8, FT4, ...) ci sta lo spettro di WSJT-X/JTDX. Si richiama entrando/uscendo e a ogni cambio di modo.
void MainWindow::nbmMshvSyncContent ()
{
  if (!m_nbmMock) return;
  auto& mk = *m_nbmMock;
  bool const in = mk.mshvView && mk.mshvTop;
  bool const ms = nbmIsMsMode ();
  if (!in && !(m_nbmPing && m_nbmPing->embedded ()) && !(m_wideGraph && m_wideGraph->nbmEmbedded ())) return;
  // display MS
  if (in && ms)
    {
      nbmEnsurePingDisplay ();
      if (m_nbmPing && !m_nbmPing->embedded ())
        {
          m_nbmPing->hide ();
          m_nbmPing->setParent (mk.mshvTop, Qt::Widget);
          mk.mshvTop->layout ()->addWidget (m_nbmPing);
          m_nbmPing->setEmbedded (true);
          m_nbmPing->show ();
          nbmMshvTighten (m_nbmPing, true);
          nbmSetCardCompact (mk.compact);   // IC8TEM-Claude (12/12, IZ7NLJ): livello, Menu' e Watchdog nella riga «TX:»
        }
    }
  else if (m_nbmPing && m_nbmPing->embedded ())
    {
      // IC8TEM-Claude (12/12, IZ7NLJ): barra di livello, Menu' e Watchdog tornano nella scheda prima che il display esca
      nbmMsStatusExtras (m_nbmPing->findChild<QWidget *> (QStringLiteral ("nbmPingStatus")), mk.volRow, mk.cmdRow3, ui->cbBypass,
                         mk.msBar, ui->cbMenus, mk.wdLabel, m_nbmWatchdogSpin, mk.msStatusGap1, mk.msStatusGap2, false);
      nbmMshvTighten (m_nbmPing, false);
      if (mk.mshvTop) mk.mshvTop->layout ()->removeWidget (m_nbmPing);
      m_nbmPing->hide ();
      m_nbmPing->setEmbedded (false);
      m_nbmPing->setParent (this, Qt::Window);
      m_nbmPing->resize (1240, 880);
      auto const g = m_settings->value ("NBM/PingDisplayGeometry").toByteArray ();
      if (!g.isEmpty ()) m_nbmPing->restoreGeometry (g);
    }
  // spettro (waterfall)
  if (m_wideGraph)
    {
      if (in && !ms && !m_wideGraph->nbmEmbedded ())
        {
          mk.wfMinH = m_wideGraph->minimumHeight ();
          mk.wfMaxH = m_wideGraph->maximumHeight ();
          m_wideGraph->nbmSetHost (mk.mshvTop);
          // MSHV (riferimento O9): il waterfall prende circa il 40% della finestra
          int const h = std::max (260, height () * 2 / 5);
          m_wideGraph->setMinimumHeight (std::min (200, h));
          m_wideGraph->setMaximumHeight (h);
          nbmMshvTighten (m_wideGraph.data (), true);
        }
      else if (!(in && !ms) && m_wideGraph->nbmEmbedded ())
        {
          nbmMshvTighten (m_wideGraph.data (), false);
          m_wideGraph->setMinimumHeight (mk.wfMinH);
          m_wideGraph->setMaximumHeight (mk.wfMaxH);
          m_wideGraph->nbmSetHost (nullptr, !mk.mshvView);   // cambio di modo dentro la MSHV: la finestra non si riapre
        }
    }
  LOG_INFO ("Disposizione MSHV: nella finestra " << (!in ? "niente (finestre a se')" : ms ? "il display MS" : "lo spettro (waterfall)")
            << " - modo " << m_mode.toStdString ());
  nbmFitMainArrangementSoon ();   // voce 95: nei modi MS i comandi a destra di Tx1-Tx6, negli altri sotto
}

// IC8TEM-Claude (9/12, voce 95, IC8TEM: «ti devo chiedere un ridimensionamento della finestra per msk144 con stile mshv:
// troppo spazio perso»). Vista MSHV con un modo MS: i comandi (F Tol, Rx, Rapporto, T/R; Auto Seq, Log QSO, Cancella...;
// Genera messaggi, BP, Menu', Watchdog) passano a destra di Tx1-Tx6, che diventano stretti quanto un messaggio MS; il
// nome della radio (doppione della fascia) sparisce; i volumi restano accanto ai pulsanti grandi. La scheda perde le
// righe dei comandi e lo spazio va ai pannelli Attivita' di banda e Messaggi Tx. Lo decide nbmFitMainArrangement
// (solo se la finestra e' abbastanza larga); uscendo dalla vista o dal modo MS tutto torna com'era.
void MainWindow::nbmMshvMsSide (bool on)
{
  if (!m_nbmMock) return;
  auto& mk = *m_nbmMock;
  auto& c = mk.msCard;
  if (c.side == on) return;
  if (!c.row)
    {
      c.row = mk.infoRowLayout;
      c.stack = ui->controls_stack_widget;
      c.upper = mk.upperV;
      c.commands = mk.qsoTop;
      c.row2 = mk.cmdRow2;
      c.row3 = mk.cmdRow3;
      c.moveDown = ui->genStdMsgsPushButton;
      for (QWidget * w : std::initializer_list<QWidget *> {ui->tx1, ui->tx2, ui->tx3, ui->tx4, ui->tx5, ui->tx6}) c.fields << w;
      c.hide << mk.rigInfo.data ();
      for (QWidget * l : std::initializer_list<QWidget *> {m_submodeLabel, m_frequencyToleranceLabel, m_maxDriftLabel}) c.loose << l;
    }
  if (!c.row || !c.commands || !c.upper) return;
  if (mk.leftCol) mk.leftCol->setUpdatesEnabled (false);
  int const w = on ? nbm::mshvMsTxFieldWidth (ui->tx1) : 0;
  // IC8TEM-Claude (11/12, voce 320): passando dalla vista normale stretta alla MSHV, prima i volumi escono dalla parte
  // alta della scheda: setMshvMsSide ricorda il posto dei comandi in quella colonna e ce li rimette allo stesso indice
  if (on && mk.compact >= 4) nbmSetCardCompact (3);
  // IC8TEM-Claude (11/12, IZ7NLJ): i comandi a destra di Tx1-Tx6 usano la riga 3 dal suo posto: prima la si toglie dalla
  // coda della riga 2 (nbmJoinCmdRows)
  if (on) nbmJoinCmdRows (mk.cmdHome, mk.cmdRow2, mk.cmdRow3, m_nbmHuntStatus, mk.cmdJoinGap, false);
  // IC8TEM-Claude (12/12, revisione dell'unione 1.10.0): anche la riga 1 divisa (nbmSplitCmdRow1) va tolta prima: azzera il minimo
  // di Sottomodo, F Tol e Deriva max e setMshvMsSide ricorderebbe 0, perdendo l'allineamento in colonna all'uscita dalla MSHV
  if (on) nbmSplitCmdRow1 (mk.cmdHome, ui->QSO_controls_widget, ui->gridLayout_7, findChild<QWidget *> (QStringLiteral ("modeParameterPanel")),
                           findChild<QWidget *> (QStringLiteral ("modeParameterForm")), mk.bigRow, ui->stopButton, mk.row1FormGap, false);
  nbm::setMshvMsSide (c, on, w);
  nbmSetCardCompact (mk.compact);   // volumi accanto ai pulsanti grandi (la riga di Tx1-Tx6 e' piena)
  if (!on) nbmPlaceTxRows (mk.txColumn);   // minimo dei campi come prima
  if (mk.leftCol) mk.leftCol->setUpdatesEnabled (true);
  if (mk.qsoCard) mk.qsoCard->updateGeometry ();
  LOG_INFO ("Disposizione MSHV, modo " << m_mode.toStdString () << ": comandi "
            << (on ? "a destra di Tx1-Tx6, campi Tx larghi " + std::to_string (w) + " px" : std::string {"sotto Tx1-Tx6 (come prima)"}));
}

// IC8TEM-Claude (8/12, voce 60, G19, bozzetto docs/bozzetti/Istanze-compatte-approvato.*; IC8TEM: «quale delle due
// e' piu' compatta?» -> Istanze-compatte, pensata per mezzo schermo). Corpo della vista compatta:
//  - a sinistra Attivita' di banda a tutta altezza con la colonna Paese (pallino e paese dopo 45 caratteri, come JTDX);
//  - a destra una colonna stretta (circa 316 px) con, dall'alto: Frequenza RX (3 righe), DX Call e Locatore con i km,
//    Tx1-Tx6 su due colonne con il prossimo messaggio evidenziato, 8 pulsanti su due righe (Abilita TX, Ferma TX,
//    Monitor, Tune / Log QSO, Decodifica, Auto, Pulisci) e sotto, nello spazio che resta, la scheda Multi Answer;
//  - la scheda dei comandi sparisce: i suoi widget vengono prestati (come nella vista JTDX) e tornano al loro posto
//    uscendo, con layout, posizione, stretch e misure. In WSPR non si applica (la colonna delle schede resta).
void MainWindow::nbmApplyCompactSide (bool on)
{
  if (!m_nbmMock || !m_nbmMock->rightLayout || !m_nbmMock->qsoCard || !m_nbmMock->rightCol) return;
  auto& mk = *m_nbmMock;

  // scheda Multi Answer della vista (costruita una volta, nella colonna destra; visibile solo con G19)
  if (!mk.maCard)
    {
      auto * c = card (mk.rightCol);
      c->setObjectName ("nbmCard");
      auto * cl = new QVBoxLayout {c};
      cl->setContentsMargins (10, 6, 10, 6);
      cl->setSpacing (3);
      auto * head = new QHBoxLayout;
      head->setSpacing (8);
      head->addWidget (label (tr ("Multi Answer"), "nbmCardTitle", c));
      mk.maState = new QLabel {c};
      mk.maState->setStyleSheet (QStringLiteral ("QLabel {color: #1F6FD1;}"));
      mk.maState->setToolTip (tr ("Slots in use of the slots allowed · stations in the queue · power of each slot"));
      head->addWidget (mk.maState, 1);
      mk.maSwitch = new QCheckBox {c};
      mk.maSwitch->setObjectName ("nbmMaSwitch");
      mk.maSwitch->setCursor (Qt::PointingHandCursor);
      mk.maSwitch->setToolTip (tr ("Multi Answer on/off (also in ☰)"));
      mk.maSwitch->setStyleSheet (QStringLiteral (
          "QCheckBox#nbmMaSwitch::indicator {width: 30px; height: 16px; border-radius: 8px; background: #c6cbd2;"
          " image: url(none);}"
          "QCheckBox#nbmMaSwitch::indicator:checked {background: #1F6FD1;}"));
      connect (mk.maSwitch.data (), &QCheckBox::toggled, this, [this] (bool want) {
          if (!m_nbmMaAct) return;
          if (!m_nbmMaAct->isEnabled ())
            {
              if (m_nbmMock && m_nbmMock->maSwitch) {QSignalBlocker b {m_nbmMock->maSwitch.data ()}; m_nbmMock->maSwitch->setChecked (m_nbmMaOn);}
              return;
            }
          if (m_nbmMaAct->isChecked () != want) m_nbmMaAct->setChecked (want);   // stessa strada della voce del menu
        });
      head->addWidget (mk.maSwitch);
      cl->addLayout (head);
      mk.maOffText = label (tr ("Off. Turn it on here or from ☰ › Multi Answer: this card then shows the transmit slots and the queue of who calls you."),
                            "nbmMuted", c);
      mk.maOffText->setWordWrap (true);
      cl->addWidget (mk.maOffText);
      auto tree = [this, c] (QStringList const& heads) {
          auto * t = new QTreeWidget {c};
          t->setColumnCount (heads.size ());
          t->setHeaderLabels (heads);
          t->setRootIsDecorated (false);
          t->setUniformRowHeights (true);
          t->setFrameShape (QFrame::NoFrame);
          t->setSelectionMode (QAbstractItemView::SingleSelection);
          t->setHorizontalScrollBarPolicy (Qt::ScrollBarAlwaysOff);
          t->setContextMenuPolicy (Qt::CustomContextMenu);
          t->header ()->setStretchLastSection (false);
          t->header ()->setSectionResizeMode (QHeaderView::ResizeToContents);
          t->header ()->setSectionResizeMode (1, QHeaderView::Stretch);
          t->header ()->setSectionsClickable (false);
          // tasto destro: stesso menu delle tacche dello spettro (slot: chiudi, ripeti, in coda; coda: rispondi, togli)
          connect (t, &QWidget::customContextMenuRequested, this, [this, t] (QPoint const& pos) {
              auto * it = t->itemAt (pos);
              if (!it) return;
              t->setCurrentItem (it);
              auto const key = it->data (0, Qt::UserRole).toString ();
              if (!key.isEmpty ()) nbmMaMarkClicked (key, true, t->viewport ()->mapToGlobal (pos));
            });
          return t;
        };
      mk.maSlots = tree ({QStringLiteral ("#"), tr ("Callsign"), QStringLiteral ("Hz"), tr ("Step"), tr ("Tries")});
      mk.maSlots->setToolTip (tr ("Stations in QSO, one per transmit slot · right click: close, repeat, back to the queue"));
      connect (mk.maSlots.data (), &QTreeWidget::itemClicked, this, [this] (QTreeWidgetItem * it) {
          auto const key = it ? it->data (0, Qt::UserRole).toString () : QString {};
          if (!key.isEmpty ()) nbmMaMarkClicked (key, false, QCursor::pos ());   // come il clic sulla tacca: seleziona
        });
      cl->addWidget (mk.maSlots);
      mk.maQueueHead = label (tr ("QUEUE"), "nbmMuted", c);
      {QFont f = mk.maQueueHead->font (); f.setBold (true); mk.maQueueHead->setFont (f);}
      cl->addWidget (mk.maQueueHead);
      mk.maQueue = tree ({tr ("Callsign"), QStringLiteral ("dB"), QStringLiteral ("Hz"), QStringLiteral ("km"), QString {}});
      mk.maQueue->setHeaderHidden (true);
      mk.maQueue->setMinimumHeight (2 * mk.maQueue->fontMetrics ().height () + 8);   // poco spazio: la coda scorre
      mk.maQueue->header ()->setSectionResizeMode (0, QHeaderView::Stretch);
      mk.maQueue->header ()->setSectionResizeMode (1, QHeaderView::ResizeToContents);
      mk.maQueue->setToolTip (tr ("Who calls me, in the order of the options · double click: answer now · Ctrl+click: remove · right click: menu"));
      auto queueRow = [this] (QTreeWidgetItem * it) {
          if (!it) return -1;
          auto const key = it->data (0, Qt::UserRole).toString ();
          if (!key.startsWith (QLatin1String ("queue:"))) return -1;
          auto const call = key.mid (6);
          for (int i = 0; i < m_nbmMaQueue.size (); ++i) if (m_nbmMaQueue[i].call == call) return i;
          return -1;
        };
      connect (mk.maQueue.data (), &QTreeWidget::itemDoubleClicked, this, [this, queueRow] (QTreeWidgetItem * it) {
          int const row = queueRow (it);
          if (row >= 0) nbmMaAnswerNow (row, QStringLiteral ("doppio clic nella vista compatta"));
        });
      connect (mk.maQueue.data (), &QTreeWidget::itemClicked, this, [this, queueRow] (QTreeWidgetItem * it) {
          if (!(QGuiApplication::keyboardModifiers () & Qt::ControlModifier)) return;
          int const row = queueRow (it);
          if (row < 0) return;
          LOG_INFO ("MULTI ANSWER tolto dalla coda " << m_nbmMaQueue[row].call.toStdString () << " (vista compatta)");
          m_nbmMaIgnored.insert (Radio::base_callsign (m_nbmMaQueue[row].call));
          m_nbmMaQueue.removeAt (row);
          nbmMaRefresh ();
        });
      cl->addWidget (mk.maQueue, 10);
      mk.maFoot = label (tr ("double click = answer now · Ctrl+click = remove · right click: close, repeat"), "nbmMuted", c);
      mk.maFoot->setWordWrap (true);
      {QFont f = mk.maFoot->font (); f.setPointSizeF (f.pointSizeF () * 0.9); mk.maFoot->setFont (f);}
      cl->addWidget (mk.maFoot);
      cl->addStretch (1);   // spenta: interruttore e spiegazione in alto
      c->hide ();
      mk.maCard = c;
    }

  // fascia in basso (una volta): barra del periodo, Ricezione, modo · profondita', decodifiche, scheda audio
  if (!mk.compactFoot)
    {
      auto * f = new QWidget {ui->centralWidget};
      f->setObjectName ("nbmCompactFoot");
      f->setAttribute (Qt::WA_StyledBackground);
      auto * fl = new QHBoxLayout {f};
      fl->setContentsMargins (8, 2, 8, 3);
      fl->setSpacing (12);
      mk.footPeriod = new QProgressBar {f};
      mk.footPeriod->setObjectName ("nbmFootPeriod");
      mk.footPeriod->setRange (0, 1000);
      mk.footPeriod->setTextVisible (false);
      mk.footPeriod->setFixedSize (140, 8);
      mk.footPeriod->setToolTip (tr ("T/R period: red = transmitting, green = my transmit period, grey = receive"));
      fl->addWidget (mk.footPeriod);
      mk.footState = new QLabel {f};
      {QFont b = mk.footState->font (); b.setBold (true); mk.footState->setFont (b);}
      fl->addWidget (mk.footState);
      mk.footMode = label ({}, "nbmMuted", f);
      fl->addWidget (mk.footMode);
      mk.footCount = label ({}, "nbmMuted", f);
      mk.footCount->setToolTip (tr ("Decodes in the last period"));
      fl->addWidget (mk.footCount);
      fl->addStretch (1);
      mk.footAudio = label ({}, "nbmMuted", f);
      mk.footAudio->setToolTip (tr ("Sound card in use for receiving"));
      fl->addWidget (mk.footAudio);
      f->hide ();
      ui->verticalLayout_6->addWidget (f, 0);
      mk.compactFoot = f;
    }
  mk.compactFoot->setVisible (mk.compactView);

  if (mk.g19 == on)
    {
      nbmRefreshCompactMa ();
      return;
    }

  std::function<QLayout * (QLayout *, QWidget *)> findIn = [&findIn] (QLayout * l, QWidget * w) -> QLayout * {
      if (!l || !w) return nullptr;
      if (l->indexOf (w) >= 0) return l;
      for (int i = 0; i < l->count (); ++i)
        if (auto * r = findIn (l->itemAt (i)->layout (), w)) return r;
      return nullptr;
    };
  auto * sp = ui->decodes_splitter;
  QWidget * const rb[] {ui->txrb1, ui->txrb2, ui->txrb3, ui->txrb4, ui->txrb5, ui->txrb6};
  QWidget * const tb[] {ui->txb1, ui->txb2, ui->txb3, ui->txb4, ui->txb5, ui->txb6};
  QWidget * const tx[] {ui->tx1, ui->tx2, ui->tx3, ui->tx4, ui->tx5, ui->tx6};
  int const rh = mk.rightLayout->indexOf (ui->rh_decodes_widget);

  if (on && mk.compact >= 4) nbmSetCardCompact (3);   // voce 320 (vedi nbmApplyCompact)
  if (on)
    {
      mk.g19 = true;
      auto borrow = [&] (QWidget * w) -> QWidget * {
          if (!w) return nullptr;
          NbmMockup::Borrowed b;
          b.w = w;
          b.parent = w->parentWidget ();
          b.minS = w->minimumSize ();
          b.maxS = w->maximumSize ();
          b.pol = w->sizePolicy ();
          if (auto * l = findIn (b.parent ? b.parent->layout () : nullptr, w))
            {
              b.layout = l;
              b.index = l->indexOf (w);
              if (auto * it = l->itemAt (b.index)) b.align = it->alignment ();
              if (auto * g = qobject_cast<QGridLayout *> (l)) g->getItemPosition (b.index, &b.row, &b.col, &b.rowSpan, &b.colSpan);
              else if (auto * bx = qobject_cast<QBoxLayout *> (l)) b.stretch = bx->stretch (b.index);
              l->removeWidget (w);
            }
          mk.g19Borrowed << b;
          return w;
        };
      if (!mk.g19Side)
        {
          mk.g19Side = new QWidget {mk.rightCol};
          mk.g19Side->setObjectName ("nbmG19Side");
          auto * v = new QVBoxLayout {mk.g19Side};
          v->setContentsMargins (0, 0, 0, 0);
          v->setSpacing (6);
          // il prossimo messaggio (pallino di WSJT-X acceso) ha il bordo blu
          mk.g19Side->setStyleSheet (QStringLiteral ("QLineEdit[nbmNext=\"true\"], QComboBox[nbmNext=\"true\"]"
                                                     " {border: 2px solid #1F6FD1; border-radius: 4px;}"));
          mk.g19Auto = new QPushButton {tr ("Auto"), mk.g19Side};
          mk.g19Auto->setObjectName ("nbmG19Auto");
          mk.g19Auto->setCheckable (true);
          mk.g19Auto->setToolTip (ui->cbAutoSeq->toolTip ());
          mk.g19Auto->setStyleSheet (QStringLiteral ("QPushButton#nbmG19Auto:checked {background: #dff3e4; color: #0f5d2a; border: 1px solid #7cc58f;}"));
          connect (mk.g19Auto.data (), &QPushButton::toggled, this, [this] (bool v) {if (ui->cbAutoSeq->isChecked () != v) ui->cbAutoSeq->setChecked (v);});
          connect (ui->cbAutoSeq, &QCheckBox::toggled, mk.g19Auto.data (), [this] (bool v) {
              if (m_nbmMock && m_nbmMock->g19Auto && m_nbmMock->g19Auto->isChecked () != v) m_nbmMock->g19Auto->setChecked (v);
            });
          mk.g19Auto->hide ();
        }
      mk.g19Auto->setChecked (ui->cbAutoSeq->isChecked ());
      auto * v = static_cast<QVBoxLayout *> (mk.g19Side->layout ());

      // DX Call e Locatore (con Az/km sotto)
      auto * dxW = new QWidget {mk.g19Side};
      dxW->setObjectName ("nbmG19Dx");
      auto * dg = new QGridLayout {dxW};
      dg->setContentsMargins (0, 0, 0, 0);
      dg->setHorizontalSpacing (6);
      dg->setVerticalSpacing (2);
      auto putDx = [&] (QWidget * w, int r, int c, int cs = 1) {
          if (!borrow (w)) return;
          w->setMinimumWidth (0);
          dg->addWidget (w, r, c, 1, cs);
        };
      putDx (ui->DX_Call_Button, 0, 0);
      putDx (ui->label_4, 0, 1);
      putDx (ui->dxCallEntry, 1, 0);
      putDx (ui->dxGridEntry, 1, 1);
      putDx (ui->labAz, 2, 0, 2);
      dg->setColumnStretch (0, 1);
      dg->setColumnStretch (1, 1);
      v->addWidget (dxW);

      // Tx1-Tx6 su due colonne: «Tx n» e il messaggio; il pallino di WSJT-X resta nascosto e decide il bordo blu
      if (borrow (ui->controls_stack_widget))
        {
          ui->controls_stack_widget->setMinimumWidth (0);
          // tre righe di Tx sempre intere (anche con la finestra bassa)
          int const row = std::max (ui->tx1->sizeHint ().height (), ui->txb1->sizeHint ().height ());
          // (solo le righe: il minimo della scheda Tx dopo la vista normale arrivava a ~250 px e la finestra a 865)
          // voce 60c (mezzo schermo 1366x768): niente 30 px in piu' (la barra delle schede e' nascosta): erano uno
          // spazio vuoto sopra e sotto Tx1-Tx6; il massimo uguale, cosi' lo spazio che avanza va a Multi Answer
          int const txH = 3 * row + 2 * 6 + 8;
          ui->controls_stack_widget->setMinimumHeight (txH);
          ui->controls_stack_widget->setMaximumHeight (txH + 6);
          v->addWidget (ui->controls_stack_widget);
        }
      {
        auto * tg = ui->gridLayout_6;
        for (int i = 0; i < 6; ++i) {tg->removeWidget (rb[i]); tg->removeWidget (tb[i]); tg->removeWidget (tx[i]);}
        for (int c = 0; c < 8; ++c) tg->setColumnStretch (c, 0);
        for (int r = 0; r < 8; ++r) tg->setRowStretch (r, 0);
        for (int i = 0; i < 6; ++i)
          {
            tg->addWidget (tb[i], i / 2, (i % 2) * 2);
            tg->addWidget (tx[i], i / 2, (i % 2) * 2 + 1);
            tx[i]->setMinimumWidth (0);
            rb[i]->hide ();
          }
        tg->setColumnStretch (1, 1);
        tg->setColumnStretch (3, 1);
        tg->setRowStretch (3, 1);
        tg->setHorizontalSpacing (4);
        tg->setVerticalSpacing (3);
        nbmCapTxTabs (ui->tabWidget, ui->tx1, ui->txb1, false);
      }

      // 8 pulsanti su due righe
      auto * bw = new QWidget {mk.g19Side};
      bw->setObjectName ("nbmG19Buttons");
      auto * bg = new QGridLayout {bw};
      bg->setContentsMargins (0, 0, 0, 0);
      bg->setSpacing (4);
      // quattro pulsanti in ~75 px: meno margine dentro, cosi' «Monitor» e «Abilita TX» si leggono interi
      bw->setStyleSheet (QStringLiteral ("QPushButton {padding-left: 2px; padding-right: 2px;}"));
      auto putB = [&] (QWidget * w, int r, int c) {
          if (!w) return;
          if (w != mk.g19Auto.data () && !borrow (w)) return;
          w->setMinimumWidth (0);
          w->setSizePolicy (QSizePolicy::Expanding, QSizePolicy::Fixed);
          bg->addWidget (w, r, c);
        };
      putB (ui->autoButton, 0, 0);
      putB (ui->stopTxButton, 0, 1);
      putB (ui->monitorButton, 0, 2);
      putB (mk.tuneW.data (), 0, 3);
      putB (ui->logQSOButton, 1, 0);
      putB (ui->DecodeButton, 1, 1);
      putB (mk.g19Auto.data (), 1, 2);
      putB (ui->EraseButton, 1, 3);
      mk.g19Auto->show ();
      v->addWidget (bw);
      mk.g19Buttons = bw;
      mk.g19BtnCols = 4;

      // al loro posto: sotto Frequenza RX la colonna, poi Multi Answer che prende lo spazio che resta
      mk.rightLayout->insertWidget (std::max (rh, 0) + 1, mk.g19Side, 0);
      mk.g19Side->show ();
      if (!mk.maBox)
        {
          mk.maBox = new NbmNoHfwBox {mk.rightCol};
          mk.maBox->setObjectName ("nbmG19MaBox");
          auto * bl = new QVBoxLayout {mk.maBox};
          bl->setContentsMargins (0, 0, 0, 0);
        }
      if (mk.rightLayout->indexOf (mk.maCard) >= 0) mk.rightLayout->removeWidget (mk.maCard);
      if (mk.maBox->layout ()->indexOf (mk.maCard) < 0) mk.maBox->layout ()->addWidget (mk.maCard);
      mk.rightLayout->insertWidget (mk.rightLayout->indexOf (mk.g19Side) + 1, mk.maBox, 1);
      mk.maBox->setVisible (!mk.maCard->isHidden ());
      if (rh >= 0)
        {
          mk.g19RhStretch = mk.rightLayout->stretch (rh);
          mk.rightLayout->setStretch (rh, 0);   // Frequenza RX: le sue 3 righe, il resto va a Multi Answer
        }

      // la scheda dei comandi resta vuota di quello che serve: via (vista SWL: la ricorda nbmSyncLowerPanel)
      mk.qsoWant = !mk.qsoCard->isHidden ();
      mk.qsoCard->hide ();

      // colonna destra di circa 316 px (di piu' solo se il carattere e' grande)
      {
        QFontMetrics const fm {ui->tx1->font ()};
        int const w = std::max (316, 2 * (ui->txb1->sizeHint ().width () + fm.horizontalAdvance (QStringLiteral ("SP9ABC IC8TEM")) + 12) + 12);
        // voce 60c: nella finestra stretta (mezzo schermo 1366) basta leggere «SP9ABC IC8T» nei Tx; i pulsanti li misura
        // nbmFitMainArrangement
        mk.g19FullW = w;
        mk.g19NarrowW = std::max (260, 2 * (ui->txb1->sizeHint ().width () + fm.horizontalAdvance (QStringLiteral ("SP9ABC IC8T")) + 4) + 8);
        mk.g19RightMin = mk.rightCol->minimumSize ();
        mk.g19RightMax = mk.rightCol->maximumSize ();
        mk.rightCol->setMinimumWidth (w);
        // voce 149: la colonna ha un minimo (Tx1-Tx6 e pulsanti interi) ma non un massimo: IC8TEM la allarga
        // trascinando il divisore verso sinistra. La finestra che cresce o cala cambia solo Attivita' di banda
        // (fattori 1/0: fuori dalla vista erano 0/1, la colonna prendeva il di piu')
        mk.rightCol->setMaximumWidth (QWIDGETSIZE_MAX);
        sp->setStretchFactor (0, 1);
        sp->setStretchFactor (1, 0);
        // due scelte: finestra larga e finestra stretta (sotto 900 px, mezzo schermo 1366: due istanze affiancate),
        // cosi' la colonna allargata a schermo intero non lascia Attivita' di banda a 150 px a mezzo schermo
        mk.g19UserW = std::max (0, m_settings->value ("NBM/Layout/CompactRightW", 0).toInt ());
        mk.g19UserWNarrow = std::max (0, m_settings->value ("NBM/Layout/CompactRightWNarrow", 0).toInt ());
        if (!mk.g19DragHooked)
          {
            mk.g19DragHooked = true;
            // splitterMoved arriva solo dal mouse sulla maniglia (non da setSizes ne' da restoreState)
            connect (sp, &QSplitter::splitterMoved, this, [this] (int, int) {
                if (!m_nbmMock || !m_nbmMock->g19 || !m_nbmMock->rightCol) return;
                auto & m = *m_nbmMock;
                auto * s = ui->decodes_splitter;
                auto const sz = s->sizes ();
                int const now = sz.value (1);
                int & user = width () < 900 ? m.g19UserWNarrow : m.g19UserW;
                // banda gia' al minimo e colonna sotto la scelta: e' la finestra che non basta (un clic sulla maniglia
                // non deve perdere la larghezza scelta, che torna quando la finestra si riallarga)
                QWidget * const band = s->widget (0);
                int const bandMin = !band ? 0 : band->minimumWidth () > 0 ? band->minimumWidth () : band->minimumSizeHint ().width ();
                if (now < user && sz.value (0) <= bandMin) return;
                // riportata al minimo (o quasi): torna la larghezza di serie, che segue finestra e carattere
                int const v = now > m.rightCol->minimumWidth () + 4 ? now : 0;
                if (v == user) return;
                user = v;
                // nel .ini una volta sola a trascinamento finito (il divisore e' opaco: un segnale a ogni pixel)
                if (!m.g19SaveTimer)
                  {
                    m.g19SaveTimer = new QTimer {this};
                    m.g19SaveTimer->setSingleShot (true);
                    m.g19SaveTimer->setInterval (600);
                    connect (m.g19SaveTimer.data (), &QTimer::timeout, this, [this] {
                        if (!m_nbmMock) return;
                        m_settings->setValue ("NBM/Layout/CompactRightW", m_nbmMock->g19UserW);
                        m_settings->setValue ("NBM/Layout/CompactRightWNarrow", m_nbmMock->g19UserWNarrow);
                        LOG_INFO ("Vista compatta G19: colonna destra scelta dall'operatore " << m_nbmMock->g19UserW
                                  << " px (finestra stretta " << m_nbmMock->g19UserWNarrow << " px; 0 = di serie)");
                      });
                  }
                m.g19SaveTimer->start ();
              });
          }
        // testi a capo della scheda MA: altezza fissata per la larghezza vera, se no la finestra si stringe
        // sotto il dovuto e i pulsanti finiscono sopra Tx3-Tx6
        for (QLabel * l : {mk.maOffText.data (), mk.maFoot.data ()})
          if (l)
            {
              l->setMinimumHeight (l->heightForWidth (w - 24));
              // senza «altezza per larghezza»: con questa la colonna dava a Multi Answer tutta la sua altezza
              // e schiacciava DX Call, Tx1-Tx6 e i pulsanti sotto il minimo (179 px invece di 305)
              QSizePolicy sp {l->sizePolicy ()};
              sp.setHeightForWidth (false);
              l->setSizePolicy (sp);
            }
        if (mk.maSlots) mk.maSlots->setMinimumHeight (mk.maSlots->header ()->sizeHint ().height () + mk.maSlots->fontMetrics ().height () + 8);
        // voce 149: le misure del divisore le mette nbmFitMainArrangement (minimo stretto o largo, scelta
        // dell'operatore, minimo di Attivita' di banda); qui si rifanno i conti dopo che la vista si e' assestata
        for (int ms : {0, 300})
          QTimer::singleShot (ms, this, [this] {
              if (m_nbmMock && m_nbmMock->g19) nbmFitMainArrangementSoon ();
            });
      }
      // Attivita' di banda puo' stringersi (barra orizzontale per il resto): due istanze anche su 1366 px di larghezza
      if (auto * band = sp->widget (0))
        {
          mk.g19BandMin = band->minimumWidth ();
          band->setMinimumWidth (150);
        }
      sp->setProperty ("nbmMshv", true);   // misure del divisore della vista: non si salvano (writeSettings)
      LOG_INFO ("Vista compatta G19: colonna destra di " << mk.rightCol->minimumWidth () << " px, "
                << mk.g19Borrowed.size () << " widget prestati, scelta dall'operatore " << mk.g19UserW << " px");
    }
  else
    {
      int returned = 0;
      for (int i = mk.g19Borrowed.size () - 1; i >= 0; --i)
        {
          auto const b = mk.g19Borrowed[i];
          QWidget * w = b.w;
          if (!w) continue;
          bool const hidden = w->isHidden ();
          if (auto * cur = findIn (w->parentWidget () ? w->parentWidget ()->layout () : nullptr, w)) cur->removeWidget (w);
          if (auto * g = qobject_cast<QGridLayout *> (b.layout.data ()))
            g->addWidget (w, b.row, b.col, b.rowSpan, b.colSpan, b.align);
          else if (auto * bx = qobject_cast<QBoxLayout *> (b.layout.data ()))
            bx->insertWidget (std::max (0, std::min (b.index, bx->count ())), w, b.stretch, b.align);
          else if (b.layout)
            b.layout->addWidget (w);
          if (w->parentWidget () != b.parent) w->setParent (b.parent);
          w->setMinimumSize (b.minS);
          w->setMaximumSize (b.maxS);
          w->setSizePolicy (b.pol);
          if (w->isHidden () != hidden) w->setVisible (!hidden);
          ++returned;
        }
      mk.g19Borrowed.clear ();
      // «Auto» sta nella griglia dei pulsanti, che qui sotto si cancella: torna figlio della colonna (non si perde)
      if (mk.g19Auto && mk.g19Side)
        {
          if (auto * pl = findIn (mk.g19Auto->parentWidget () ? mk.g19Auto->parentWidget ()->layout () : nullptr, mk.g19Auto)) pl->removeWidget (mk.g19Auto);
          mk.g19Auto->setParent (mk.g19Side);
          mk.g19Auto->hide ();
        }
      if (mk.g19Side)
        {
          if (auto * pl = findIn (mk.rightLayout, mk.g19Side)) pl->removeWidget (mk.g19Side);
          mk.g19Side->hide ();
          // contenitori dei DX e dei pulsanti: si rifanno ogni volta (Auto resta, e' della vista)
          for (auto * child : mk.g19Side->findChildren<QWidget *> (QString {}, Qt::FindDirectChildrenOnly))
            if (child != mk.g19Auto.data ()) delete child;
        }
      if (mk.maCard) mk.maCard->hide ();
      if (mk.maBox)
        {
          mk.rightLayout->removeWidget (mk.maBox);
          mk.maBox->hide ();
        }
      int const rhNow = mk.rightLayout->indexOf (ui->rh_decodes_widget);
      if (rhNow >= 0 && mk.g19RhStretch >= 0) mk.rightLayout->setStretch (rhNow, mk.g19RhStretch);
      mk.g19RhStretch = -1;
      for (int i = 0; i < 6; ++i)
        {
          tx[i]->setProperty ("nbmNext", false);
          tx[i]->style ()->unpolish (tx[i]);
          tx[i]->style ()->polish (tx[i]);
        }
      mk.g19 = false;
      nbmPlaceTxRows (mk.txColumn);
      mk.qsoCard->setVisible (mk.qsoWant);
      mk.rightCol->setMinimumSize (mk.g19RightMin);
      mk.rightCol->setMaximumSize (mk.g19RightMax);
      sp->setStretchFactor (0, 0);   // voce 149: come li mette la costruzione del divisore
      sp->setStretchFactor (1, 1);
      // voce 149 (revisione): tornano le misure di prima (come la vista MSHV), dopo che la disposizione si e' assestata
      QTimer::singleShot (300, this, [this] {
          if (!m_nbmMock || m_nbmMock->g19) return;
          auto & m = *m_nbmMock;
          auto const st = m.g19Split;
          m.g19Split.clear ();
          if (st.size () != 2 || st[0] <= 0 || st[1] <= 0) return;
          if (m.qsoRight == m.g19SplitRight) ui->decodes_splitter->setSizes (st);
          else (m.g19SplitRight ? m.sizesRight : m.sizesLeft) = st;   // valgono quando si torna a quella disposizione
          LOG_INFO ("Vista compatta G19: divisore delle decodifiche rimesso " << st.value (0) << "/" << st.value (1)
                    << (m.qsoRight == m.g19SplitRight ? "" : " (per l'altra disposizione)") << ", ora "
                    << ui->decodes_splitter->sizes ().value (0) << "/" << ui->decodes_splitter->sizes ().value (1));
        });
      if (auto * band = sp->widget (0))
        if (mk.g19BandMin >= 0) band->setMinimumWidth (mk.g19BandMin);
      mk.g19BandMin = -1;
      sp->setProperty ("nbmMshv", mk.mshvView || mk.jtdxView);
      if (mk.rhCols && !mk.g19LhCols.isEmpty ()) mk.rhCols->setText (mk.g19LhCols);
      LOG_INFO ("Vista compatta G19 tolta: " << returned << " widget tornati al loro posto");
    }
  mk.fitKey.clear ();
  nbmRefreshCompactMa ();
  nbmFitMainArrangementSoon ();
}

// scheda Multi Answer della vista compatta (G19): interruttore e stato; slot con barretta delle prove; coda con dB, Hz,
// km ed etichette delle novita'; spenta, una riga di spiegazione. La testata di Frequenza RX dice «slot Multi Answer».
void MainWindow::nbmRefreshCompactMa ()
{
  if (!m_nbmMock || !m_nbmMock->maCard) return;
  auto& mk = *m_nbmMock;
  bool const fox = m_config.special_op_id () == SpecOp::FOX;
  bool const pileup = m_mode == "Q65" && m_config.special_op_id () == SpecOp::Q65_PILEUP;
  bool const ftx = m_mode == "FT8" || m_mode == "FT4";
  bool const show = mk.g19 && !fox && !pileup && ftx;
  if (mk.maCard->isHidden () == show)
    {
      mk.maCard->setVisible (show);
      if (mk.maBox) mk.maBox->setVisible (show);
      // senza la scheda Frequenza RX riprende l'altezza
      int const rh = mk.rightLayout ? mk.rightLayout->indexOf (ui->rh_decodes_widget) : -1;
      if (mk.g19 && rh >= 0) mk.rightLayout->setStretch (rh, show ? 0 : 1);
    }
  if (mk.g19)
    {
      // Fox e Pile-up Q65: la scheda «Code e liste» di sempre; il riquadro piccolo della 6/12 non serve piu'
      if (mk.listsCard && mk.listsInRight && mk.listsCard->isHidden () == (fox || pileup)) mk.listsCard->setVisible (fox || pileup);
      if (mk.maOffCard && !mk.maOffCard->isHidden ()) mk.maOffCard->hide ();
      if (mk.rhCols)
        {
          if (mk.g19LhCols.isEmpty ()) mk.g19LhCols = mk.rhCols->text ();   // «per me e QSO in corso», per uscire
          QString const t = m_nbmMaOn && ftx ? tr ("Multi Answer slots") : mk.g19LhCols;
          if (mk.rhCols->text () != t) mk.rhCols->setText (t);
        }
    }
  if (!show) return;

  bool const on = m_nbmMaOn;
  if (mk.maSwitch && mk.maSwitch->isChecked () != on) {QSignalBlocker b {mk.maSwitch.data ()}; mk.maSwitch->setChecked (on);}
  if (mk.maSwitch && m_nbmMaAct) mk.maSwitch->setEnabled (m_nbmMaAct->isEnabled () || on);
  if (!on && mk.maQueueHead) mk.maQueueHead->hide ();
  for (QWidget * w : std::initializer_list<QWidget *> {mk.maState, mk.maSlots, mk.maQueue})
    if (w && w->isHidden () == on) w->setVisible (on);
  // voce 60c (mezzo schermo 1366x768): nella finestra bassa il piè di pagina dei clic (due righe) lascia il posto alla
  // coda; lo stesso testo resta nel fumetto della coda
  bool const footOn = on && height () >= 800;
  if (mk.maFoot && mk.maFoot->isHidden () == footOn) mk.maFoot->setVisible (footOn);
  if (mk.maOffText && mk.maOffText->isHidden () == !on) mk.maOffText->setVisible (!on);
  if (!on) return;

  int const eff = nbmMaSlotsEffective ();
  int const used = std::max (int (m_nbmMaSlots.size ()), m_nbmMaTarget.isEmpty () ? 0 : 1);
  int const n = std::max (1, int (std::max (m_nbmMaSlots.size (), m_nbmMaTxMsgs.size ())));
  QString const db = QString::number (20.0 * std::log10 (1.0 / n), 'f', 1).replace ('-', QChar (0x2212));
  mk.maState->setText (tr ("%1/%2 slots · queue %3 · %4 dB/slot").arg (used).arg (eff).arg (m_nbmMaQueue.size ()).arg (db));

  // slot: #, nominativo, Hz, passo, prove (barretta verde alla prima, arancio dopo)
  {
    struct Row {QString call; int hz; QString step; int tries; QString key;};
    QList<Row> rows;
    int const txHz = ui->TxFreqSpinBox->value ();
    if (!m_nbmMaSlots.isEmpty ())
      {
        int k = 0;
        for (auto const& sl : m_nbmMaSlots)
          {
            ++k;
            int hz = txHz + 60 * (k - 1);
            for (auto const& t : m_nbmMaTxMsgs)
              {
                auto const tm = QString {t.first}.remove ('<').remove ('>');
                if (tm.startsWith (sl.call + ' ') || tm.contains (' ' + Radio::base_callsign (sl.call) + ' ')
                    || tm.startsWith (Radio::base_callsign (sl.call) + ' '))
                  {hz = t.second + m_operatingFrequency.audioOffset (); break;}
              }
            QString const step = sl.state == 0 ? (sl.tx1 ? QStringLiteral ("Tx1") : tr ("report"))
              : sl.state == 1 ? (sl.rcvd.isEmpty () ? QStringLiteral ("RR73") : sl.rcvd + QStringLiteral (" → RR73")) : tr ("closing");
            rows << Row {sl.call, hz, step, sl.tries, QStringLiteral ("slot:") + sl.call};
          }
      }
    else if (!m_nbmMaTarget.isEmpty ())
      rows << Row {m_nbmMaTarget, txHz, tr ("report"), m_nbmMaTries, QStringLiteral ("slot:") + m_nbmMaTarget};
    QStringList sig;
    for (auto const& r : rows) sig << QStringLiteral ("%1|%2|%3|%4").arg (r.call).arg (r.hz).arg (r.step).arg (r.tries);
    auto * t = mk.maSlots.data ();
    if (t->property ("nbmSig").toStringList () != sig)
      {
        t->setProperty ("nbmSig", sig);
        t->clear ();
        int k = 0;
        for (auto const& r : rows)
          {
            auto * it = new QTreeWidgetItem {t};
            it->setText (0, QString::number (++k));
            it->setTextAlignment (0, Qt::AlignCenter);
            it->setBackground (0, QColor {0x1F, 0x6F, 0xD1});
            it->setForeground (0, Qt::white);
            it->setText (1, r.call);
            it->setText (2, QString::number (r.hz));
            it->setText (3, r.step);
            int const max = std::max (1, m_nbmMa.tries);
            int const done = std::min (r.tries + 1, max);
            it->setText (4, QString (done, QChar (0x2501)) + QString (max - done, QChar (0x2500)) + QStringLiteral (" %1/%2").arg (r.tries + 1).arg (max));
            it->setForeground (4, r.tries > 0 ? QColor {0xd9, 0x8a, 0x00} : QColor {0x13, 0x96, 0x50});
            it->setData (0, Qt::UserRole, r.key);
          }
      }
    int const rowH = t->sizeHintForRow (0) > 0 ? t->sizeHintForRow (0) : t->fontMetrics ().height () + 4;
    int const h = t->header ()->sizeHint ().height () + std::max (1, int (rows.size ())) * rowH + 4;
    if (t->maximumHeight () != h) t->setFixedHeight (h);
  }
  // coda: nominativo, dB, Hz, km, etichetta (nuovo DXCC arancio, le altre novita' blu)
  {
    QStringList sig;
    for (auto const& e : m_nbmMaQueue) sig << QStringLiteral ("%1|%2|%3|%4|%5").arg (e.call).arg (e.snr).arg (e.hz).arg (e.km).arg (e.tag);
    auto * t = mk.maQueue.data ();
    if (t->property ("nbmSig").toStringList () != sig)
      {
        t->setProperty ("nbmSig", sig);
        t->clear ();
        for (auto const& e : m_nbmMaQueue)
          {
            auto * it = new QTreeWidgetItem {t};
            it->setText (0, e.call);
            it->setText (1, QString::number (e.snr));
            it->setText (2, QString::number (e.hz));
            it->setText (3, e.km >= 0 ? QStringLiteral ("%1 km").arg (e.km) : QString {});
            it->setText (4, e.tag);
            if (!e.tag.isEmpty ())
              {
                bool const dxcc = e.tag.contains (QLatin1String ("DXCC"), Qt::CaseInsensitive);
                it->setBackground (4, dxcc ? QColor {0xe8, 0x62, 0x2c} : QColor {0x1F, 0x6F, 0xD1});
                it->setForeground (4, Qt::white);
              }
            it->setData (0, Qt::UserRole, QStringLiteral ("queue:") + e.call);
          }
      }
    if (mk.maQueueHead->isHidden () == !m_nbmMaQueue.isEmpty ()) mk.maQueueHead->setVisible (!m_nbmMaQueue.isEmpty ());   // coda vuota: niente titolo
  }
}

// IC8TEM-Claude (10/12, voce 118): con piu' istanze (-r) ognuna si riconosce a colpo d'occhio in ogni vista, non solo
// nella compatta: striscia di 3 px nel colore dell'istanza in cima allo Spettro e icona con il quadratino colorato
// (pulsante della barra delle applicazioni, anche sullo Spettro). L'istanza senza nome non cambia aspetto.
// Si richiama all'avvio, quando l'operatore sceglie un colore e uscendo dalla compatta.
void MainWindow::nbmApplyInstanceMark ()
{
  if (!m_nbmMock) return;
  auto& mk = *m_nbmMock;
  if (!mk.baseIconSaved)
    {
      mk.baseIcon = windowIcon ();
      if (m_wideGraph) mk.baseGraphIcon = m_wideGraph->windowIcon ();
      mk.baseIconSaved = true;
    }
  QString const inst = nbm::instance::nameFromAppName (QApplication::applicationName ());
  QColor const c = nbm::instance::markColor (inst, m_settings->value ("NBM/Instance/Color").toString ());
  if (!c.isValid ()) return;   // istanza senza nome: aspetto di sempre
  mk.instColor = c;
  QIcon const base = mk.baseIcon.isNull () ? QApplication::windowIcon () : mk.baseIcon;
  QIcon const icon {QPixmap::fromImage (nbm::instance::markedIcon (base.pixmap (64, 64).toImage (), c))};
  setWindowIcon (icon);
  if (!m_wideGraph) return;
  m_wideGraph->setWindowIcon (icon);
  auto * strip = m_wideGraph->findChild<QFrame *> (QStringLiteral ("nbmInstStrip"));
  if (!strip)
    if (auto * vl = qobject_cast<QBoxLayout *> (m_wideGraph->layout ()))
      {
        strip = new QFrame {m_wideGraph.data ()};
        strip->setObjectName ("nbmInstStrip");
        strip->setFixedHeight (3);
        strip->setToolTip (tr ("Instance started with -r \"%1\"; its color marks this window").arg (inst));
        vl->insertWidget (0, strip);
      }
  if (strip)
    {
      strip->setStyleSheet (QStringLiteral ("QFrame#nbmInstStrip {background: %1; border: none;}").arg (c.name ()));
      strip->show ();
    }
  LOG_INFO ("Istanza «" << inst.toStdString () << "»: striscia e icona nel colore " << c.name ().toStdString ());
}

// colore dell'istanza (G19): titolo «NBMODES · <istanza>  banda · modo · vista compatta», icona con il quadratino
// colorato (barra delle applicazioni di Windows) e finestra Spettro «Spettro · <istanza>» con la stessa icona.
// Uscendo tornano titolo e icone di prima; per le istanze con nome restano icona e striscia (voce 118).
void MainWindow::nbmApplyInstanceLook (bool on)
{
  if (!m_nbmMock) return;
  auto& mk = *m_nbmMock;
  if (!mk.baseIconSaved)   // voce 118: icone di partenza prima di ogni quadratino
    {
      mk.baseIcon = windowIcon ();
      if (m_wideGraph) mk.baseGraphIcon = m_wideGraph->windowIcon ();
      mk.baseIconSaved = true;
    }
  QString const inst = nbm::instance::nameFromAppName (QApplication::applicationName ());
  if (on)
    {
      if (!mk.titleSaved)
        {
          mk.savedTitle = windowTitle ();
          mk.savedIcon = windowIcon ();
          if (m_wideGraph)
            {
              mk.savedGraphTitle = m_wideGraph->windowTitle ();
              mk.savedGraphIcon = m_wideGraph->windowIcon ();
            }
          mk.titleSaved = true;
        }
      if (!inst.isEmpty ()) nbmApplyInstanceMark ();   // icona e striscia, come nelle altre viste
      else
        {
          // istanza senza nome: nella compatta solo l'icona con il quadratino blu (com'era), niente striscia
          QIcon const base = mk.baseIconSaved && !mk.baseIcon.isNull () ? mk.baseIcon
                           : mk.savedIcon.isNull () ? QApplication::windowIcon () : mk.savedIcon;
          QIcon const icon {QPixmap::fromImage (nbm::instance::markedIcon (base.pixmap (64, 64).toImage (), mk.instColor))};
          setWindowIcon (icon);
          if (m_wideGraph) m_wideGraph->setWindowIcon (icon);
        }
      if (m_wideGraph)
        {
          if (!inst.isEmpty ()) m_wideGraph->setWindowTitle (tr ("Spectrum · %1").arg (inst));
          // la testata del bozzetto Spettro (sottotitolo, tavolozza, velocita') non sta in mezzo schermo: via nella compatta
          if (auto * h = m_wideGraph->findChild<QWidget *> (QStringLiteral ("nbmHeader")))
            if (!h->property ("nbmCompactHidden").toBool ())
              {
                h->setProperty ("nbmCompactHidden", true);
                h->setProperty ("nbmWasVisible", !h->isHidden ());
                h->hide ();
              }
        }
    }
  else if (mk.titleSaved)
    {
      setWindowTitle (mk.savedTitle);
      setWindowIcon (mk.savedIcon);
      if (m_wideGraph)
        {
          m_wideGraph->setWindowTitle (mk.savedGraphTitle);
          m_wideGraph->setWindowIcon (mk.savedGraphIcon);
          if (auto * h = m_wideGraph->findChild<QWidget *> (QStringLiteral ("nbmHeader")))
            if (h->property ("nbmCompactHidden").toBool ())
              {
                h->setProperty ("nbmCompactHidden", false);
                h->setVisible (h->property ("nbmWasVisible").toBool ());
              }
        }
      mk.titleSaved = false;
      nbmApplyInstanceMark ();   // voce 118: le istanze con nome tengono icona e striscia anche fuori dalla compatta
    }
}

// IC8TEM-Claude (7/12, voce 17, IC8TEM: «pillola EME nelle bande: attiva solo Q65 e JT65 e toglie l'airscatter»).
// Acceso: fra i pulsanti dei modi restano Q65 e JT65 (la scelta salvata in NBM/HiddenModes non cambia), il modo
// passa a Q65 se non era Q65 o JT65, l'aircraft scatter si spegne. Spento: tornano i pulsanti di prima e, se era
// acceso prima, l'aircraft scatter. Stato in NBM/EmeView/On e NBM/EmeView/PrevAS.
void MainWindow::nbmSetEmeView (bool on, bool byOperator)
{
  auto * bars = qobject_cast<nbm::TopBars *> (m_nbmBars.data ());
  auto * as = findChild<QAction *> (QStringLiteral ("nbmActAircraft"));
  m_settings->setValue ("NBM/EmeView/On", on);
  if (on)
    {
      if (bars)
        {
          QStringList hidden = bars->modeNames ();
          hidden.removeAll (QStringLiteral ("Q65"));
          hidden.removeAll (QStringLiteral ("JT65"));
          bars->setHiddenModes (hidden);
          bars->refreshSideWidths ();
        }
      if (byOperator) m_settings->setValue ("NBM/EmeView/PrevAS", as && as->isChecked ());
      if (as && as->isChecked ()) as->setChecked (false);   // -> NBM/AS/On falso, timer fermo
      // IC8TEM-Claude (11/12, voce 270): Q65 bloccato -> popup solo se la pillola l'ha accesa l'operatore; all'avvio
      // (byOperator falso) solo la barra di stato
      // Revisione 11/12: con Q65 bloccato e JT65 sbloccato si va su JT65 senza popup; se si resta fuori da Q65 e
      // JT65 (Annulla nel popup, o all'avvio dopo l'aggiornamento dalla 1.8.x con NBM/EmeView/On vero) la vista EME
      // si spegne: prima restava accesa con il modo in uso (FT8) nascosto e solo due pillole bloccate.
      if (m_mode != "Q65" && m_mode != "JT65")
        {
          if (nbmExpLocked (QStringLiteral ("Q65")) && !nbmExpLocked (QStringLiteral ("JT65")) && ui->actionJT65->isEnabled ())
            {
              if (!byOperator) ++m_nbmExpQuiet;
              ui->actionJT65->trigger ();
              if (!byOperator) --m_nbmExpQuiet;
            }
          else if (ui->actionQ65->isEnabled ())
            {
              if (!byOperator) ++m_nbmExpQuiet;
              ui->actionQ65->trigger ();
              if (!byOperator) --m_nbmExpQuiet;
            }
          if (m_mode != "Q65" && m_mode != "JT65" && nbmExpLocked (QStringLiteral ("Q65")))
            {
              LOG_INFO ("Pillola EME: Q65 e JT65 non ancora collaudati e bloccati, si resta in " << m_mode.toStdString ()
                        << " e la vista EME si spegne");
              statusBar ()->showMessage (tr ("EME view off: Q65 and JT65 are not yet tested on the air and are off. "
                                             "You can enable them from the Mode menu or in Settings > General."), 15000);
              // spenta dopo, fuori dal segnale toggled in corso: cosi' la pillola EME segue l'azione e
              // nbmSetEmeView (false, …) rimette le pillole dei modi e l'aircraft scatter di prima
              QTimer::singleShot (0, this, [this] {
                  if (m_nbmEmeAct && m_nbmEmeAct->isChecked () && m_mode != "Q65" && m_mode != "JT65")
                    m_nbmEmeAct->setChecked (false);
                });
            }
        }
    }
  else
    {
      if (bars)
        {
          bars->setHiddenModes (m_settings->value ("NBM/HiddenModes").toStringList ());
          bars->refreshSideWidths ();
        }
      if (as && m_settings->value ("NBM/EmeView/PrevAS", false).toBool () && !as->isChecked ()) as->setChecked (true);
    }
  LOG_INFO ("Pillola EME " << (on ? "accesa: solo Q65 e JT65, aircraft scatter spento" : "spenta: pulsanti dei modi di prima")
            << (byOperator ? "" : " (avvio)"));
  if (m_nbmMock && m_nbmMock->compactView) nbmFillCompactCombos (true);
}

// riempie le tendine Banda e Modo; force: anche se l'elenco non e' cambiato (apertura della tendina)
void MainWindow::nbmFillCompactCombos (bool force)
{
  if (!m_nbmMock || !m_nbmMock->compactBand || !m_nbmMock->compactMode) return;
  auto& mk = *m_nbmMock;
  if (!mk.compactView && !mk.mshvView && !force) return;
  // bande
  {
    QList<QPushButton *> list;
    QStringList sig;
    if (auto * bars = qobject_cast<nbm::TopBars *> (m_nbmBars.data ()))
      for (auto const& g : bars->bandGroups ())
        for (auto * b : g)
          if (b && !b->isHidden () && b->isEnabled ())   // isHidden: nascosta da sola, non perche' le fasce sono nascoste
            {
              list << b;
              sig << b->objectName ();
            }
    auto * cb = mk.compactBand.data ();
    if (force || sig != mk.compactBandSig)
      {
        QSignalBlocker blk {cb};
        cb->clear ();
        for (auto * b : list) cb->addItem (b->text (), QVariant::fromValue<QObject *> (b));
        mk.compactBandSig = sig;
      }
    // IC8TEM-Claude (8/12): la banda scelta e' il pulsante con lo stile «scelto» (non e' mai premuto): prima la
    // tendina restava vuota
    int cur = -1;
    for (int i = 0; i < list.size (); ++i) if (list[i]->isChecked () || nbmIsSelectedPill (list[i])) cur = i;
    if (cb->currentIndex () != cur) {QSignalBlocker blk {cb}; cb->setCurrentIndex (cur);}
  }
  // modi (senza quelli nascosti in «Pulsanti di modi e bande»)
  {
    QStringList const hidden = m_settings->value ("NBM/HiddenModes").toStringList ();
    bool const eme = m_settings->value ("NBM/EmeView/On", false).toBool ();   // IC8TEM-Claude (7/12): pillola EME
    QList<QAction *> list;
    QStringList sig;
    for (auto const& m : mk.compactModes)
      if (m.second && !hidden.contains (m.first) && (!eme || m.first == QLatin1String ("Q65") || m.first == QLatin1String ("JT65")))
        {
          list << m.second.data ();
          sig << m.first;
        }
    auto * cb = mk.compactMode.data ();
    if (force || sig != mk.compactModeSig)
      {
        QSignalBlocker blk {cb};
        cb->clear ();
        for (int i = 0; i < list.size (); ++i)
          {
            cb->addItem (sig[i], QVariant::fromValue<QObject *> (list[i]));
            // IC8TEM-Claude (11/12, voce 270): Q65 e JT65 non collaudati, lucchetto e fumetto anche nella tendina
            if (!list[i]->icon ().isNull ())
              {
                cb->setItemIcon (i, list[i]->icon ());
                cb->setItemData (i, list[i]->toolTip (), Qt::ToolTipRole);
              }
          }
        mk.compactModeSig = sig;
      }
    // un modo MS di MSHV acceso vale piu' di MSK144 (la radio e' in MSK144 anche allora)
    int cur = -1;
    for (int i = 0; i < list.size (); ++i)
      if (list[i]->isChecked () && (cur < 0 || sig[cur] == QLatin1String ("MSK144"))) cur = i;
    if (cur < 0) cur = sig.indexOf (m_mode);
    if (cb->currentIndex () != cur) {QSignalBlocker blk {cb}; cb->setCurrentIndex (cur);}
  }
}

// riga dei comandi: frequenza, ora, periodo, audio e CAT (ogni 500 ms, solo nella vista compatta)
// «TX 00/30», «TX 15/45», «TX pari min»...: i secondi del minuto in cui trasmetto (Tx pari/1o)
QString MainWindow::nbmTxSecsText () const
{
  double const trp = m_TRperiod > 0 ? m_TRperiod : 15.0;
  bool const first = ui->txFirstCheckBox->isChecked ();
  // IC8TEM-Claude (8/12, IC8TEM: «in msk144 e fsk441 il bottone indica 1st/odd o 2nd/even (a prescindere dalle
  // traduzioni)»): testo fisso, non tradotto
  if (m_mode.startsWith (QLatin1String ("MSK144")) || m_mode == QLatin1String ("FSK441"))
    return first ? QStringLiteral ("TX 1st/odd") : QStringLiteral ("TX 2nd/even");
  QString secs;
  if (trp >= 60.0)
    secs = first ? tr ("even min") : tr ("odd min");
  else
    {
      QStringList l;
      for (double x = first ? 0.0 : trp; x < 59.999; x += 2 * trp)
        l << (std::fmod (x, 1.0) > 0.01 ? QString::number (x, 'f', 1) : QStringLiteral ("%1").arg (int (x), 2, 10, QChar ('0')));
      secs = l.join ('/');
    }
  return QStringLiteral ("TX ") + secs;
}

void MainWindow::nbmRefreshCompactBar ()
{
  if (!m_nbmMock || (!m_nbmMock->compactView && !m_nbmMock->mshvView) || !m_nbmMock->compactBar) return;
  auto& mk = *m_nbmMock;
  auto set = [] (QLabel * lab, QString const& t) {if (lab && lab->text () != t) lab->setText (t);};
  set (mk.compactFreq, ui->labDialFreq->text ());
  set (mk.compactClock, QDateTime::currentDateTimeUtc ().toString (QStringLiteral ("hh:mm:ss")));
  set (mk.compactPeriod, nbmTxSecsText ());
  // voce 104: il LayoutRequest di un'etichetta che cambia testo va alla finestra, non alla fascia: senza questo
  // controllo la scelta restava quella fatta con le etichette ancora vuote (riga voluta 1103 px in 718 px a 750)
  if (mk.compactBarFit) mk.compactBarFit->fit ();
  if (mk.compactFilter && mk.compactFilter->isChecked () != m_nbmFilter.enabled)
    {
      QSignalBlocker b {mk.compactFilter.data ()};
      mk.compactFilter->setChecked (m_nbmFilter.enabled);   // anche quando la casella o il tabellone li cambiano
    }
  if (mk.compactPeriod)
    {
      bool const txNow = m_transmitting || g_iptt == 1 || m_tune;
      auto const css = QStringLiteral ("QLabel {background: %1; color: %2; border: 1px solid #7a8a7a; border-radius: 4px; font-size: 11pt; font-weight: 700; padding: 2px 8px;}")
          .arg (txNow ? "#d93025" : "#c8d8c0", txNow ? "white" : "#1d2a1d");
      if (mk.compactPeriod->styleSheet () != css) mk.compactPeriod->setStyleSheet (css);
    }
  // dal riquadro Stato: solo «● NN dB» (il consiglio resta nel suggerimento)
  if (mk.statusAudio)
    {
      QString t = mk.statusAudio->text ();
      int const end = t.indexOf (QStringLiteral ("</b>"));
      set (mk.compactAudio, end > 0 ? t.left (end + 4) : t);
      if (mk.compactAudio) mk.compactAudio->setToolTip (tr ("Audio level") + QStringLiteral (": ") + QTextDocumentFragment::fromHtml (t).toPlainText ());
    }
  // voce 60: nella compatta «● CAT <porta>» (sotto). IC8TEM-Claude (11/12, voce 172, revisione): nella MSHV la scritta
  // puo' cedere il posto alla frequenza: lo stato della radio resta nel suggerimento, come nella compatta
  if (mk.statusCat && !mk.compactView && mk.compactCat && mk.compactCat->text () != mk.statusCat->text ())
    {
      mk.compactCat->setText (mk.statusCat->text ());
      mk.compactCat->setToolTip (QTextDocumentFragment::fromHtml (mk.statusCat->text ()).toPlainText ());
    }
  nbmFillCompactCombos (false);
  // IC8TEM-Claude (8/12, voce 60, G19): nella vista compatta titolo con istanza, banda e modo; nome dell'istanza solo nel
  // titolo; livello a barretta accanto a Filtri; «● CAT <porta>»; prossimo Tx evidenziato; fascia in basso
  if (mk.compactView)
    {
      QString const inst = nbm::instance::nameFromAppName (QApplication::applicationName ());
      QString const band = mk.compactBand ? mk.compactBand->currentText () : QString {};
      QString const title = QStringLiteral ("NBMODES%1   %2%3 · %4").arg (inst.isEmpty () ? QString {} : QStringLiteral (" · ") + inst)
          .arg (band.isEmpty () ? QString {} : band + QStringLiteral (" · ")).arg (m_mode).arg (tr ("compact view"));
      if (windowTitle () != title) setWindowTitle (title);
      if (mk.compactInst && !mk.compactInst->isHidden ()) mk.compactInst->hide ();
      if (mk.compactAudio && !mk.compactAudio->isHidden ()) mk.compactAudio->hide ();
      if (mk.compactLevel)
        {
          static char const * const col[] = {"#d93025", "#d98a00", "#139650", "#d98a00", "#d93025"};
          int const st = std::max (0, std::min (4, mk.audioState));
          int const v = mk.audioAvg >= 0.f ? std::max (0, std::min (90, int (mk.audioAvg + 0.5f))) : 0;
          auto const css = QStringLiteral ("QProgressBar#nbmCompactLevel {border: 1px solid #9aa0a6; border-radius: 3px; background: #e8eaed;}"
                                           "QProgressBar#nbmCompactLevel::chunk {background: %1; border-radius: 2px;}").arg (col[st]);
          if (mk.compactLevel->styleSheet () != css) mk.compactLevel->setStyleSheet (css);
          if (mk.compactLevel->value () != v) mk.compactLevel->setValue (v);
          QString const tip = tr ("Audio level") + (mk.statusAudio ? QStringLiteral (": ") + QTextDocumentFragment::fromHtml (mk.statusAudio->text ()).toPlainText () : QString {});
          mk.compactLevel->setToolTip (tip);
          // voce 104: fascia stretta, il livello ha ceduto il posto (lo rimette il Fitter quando c'e' spazio)
          bool const lvYield = nbm::compactbar::Fitter::yielded (mk.compactLevel);
          if (mk.compactLevel->isHidden () != lvYield) mk.compactLevel->setVisible (!lvYield);
          if (mk.compactLevelDb)
            {
              set (mk.compactLevelDb, mk.audioAvg >= 0.f ? QStringLiteral ("%1 dB").arg (v) : QStringLiteral ("—"));
              mk.compactLevelDb->setToolTip (tip);
              bool const dbYield = nbm::compactbar::Fitter::yielded (mk.compactLevelDb);
              if (mk.compactLevelDb->isHidden () != dbYield) mk.compactLevelDb->setVisible (!dbYield);
            }
        }
      if (mk.compactCat)
        {
          QString const rig = m_config.rig_name ();
          QString port = m_settings->value (QStringLiteral ("Configuration/CATSerialPort")).toString ();
          bool const net = rig.contains (QLatin1String ("NET"), Qt::CaseInsensitive) || rig.contains (QLatin1String ("LAN"), Qt::CaseInsensitive)
              || rig.contains (QLatin1String ("FLRig"), Qt::CaseInsensitive) || rig.contains (QLatin1String ("TCI"), Qt::CaseInsensitive);
          if (net || port.isEmpty ()) port = net ? QStringLiteral ("LAN") : QString {};
          bool const none = rig.isEmpty () || rig == QLatin1String ("None");
          bool const online = m_config.is_transceiver_online ();
          set (mk.compactCat, none ? tr ("no radio").toHtmlEscaped ()
                               : QStringLiteral ("<b style='color:%1'>● CAT%2</b>").arg (online ? "#139650" : "#d93025")
                                     .arg (port.isEmpty () ? QString {} : QStringLiteral (" ") + port.toHtmlEscaped ()));
          if (mk.statusCat) mk.compactCat->setToolTip (QTextDocumentFragment::fromHtml (mk.statusCat->text ()).toPlainText ());
        }
      if (mk.g19)
        {
          QWidget * const rb[] {ui->txrb1, ui->txrb2, ui->txrb3, ui->txrb4, ui->txrb5, ui->txrb6};
          QWidget * const tx[] {ui->tx1, ui->tx2, ui->tx3, ui->tx4, ui->tx5, ui->tx6};
          for (int i = 0; i < 6; ++i)
            {
              bool const next = static_cast<QAbstractButton *> (rb[i])->isChecked ();
              if (tx[i]->property ("nbmNext").toBool () != next)
                {
                  tx[i]->setProperty ("nbmNext", next);
                  tx[i]->style ()->unpolish (tx[i]);
                  tx[i]->style ()->polish (tx[i]);
                }
            }
        }
      if (mk.compactFoot)
        {
          double const trp = m_TRperiod > 0 ? m_TRperiod : 15.0;
          qint64 const perMs = std::max<qint64> (1000, qint64 (trp * 1000));
          qint64 const now = QDateTime::currentMSecsSinceEpoch ();
          bool const txNow = m_transmitting || g_iptt == 1 || m_tune;
          bool const mine = ((now / perMs) % 2 == 0) == ui->txFirstCheckBox->isChecked ();
          if (mk.footPeriod)
            {
              mk.footPeriod->setValue (int ((now % perMs) * 1000 / perMs));
              auto const css = QStringLiteral ("QProgressBar#nbmFootPeriod {border: none; border-radius: 4px; background: #dfe3e8;}"
                                               "QProgressBar#nbmFootPeriod::chunk {background: %1; border-radius: 4px;}")
                  .arg (txNow ? "#d93025" : mine ? "#139650" : "#9aa0a6");
              if (mk.footPeriod->styleSheet () != css) mk.footPeriod->setStyleSheet (css);
            }
          set (mk.footState, txNow ? (m_tune ? tr ("Tune") : tr ("Transmitting")) : m_monitoring ? tr ("Receiving") : tr ("Monitor off"));
          QString depth = QStringLiteral ("Normal");
          if (ui->actionQuickDecode->isChecked ()) depth = QStringLiteral ("Fast");
          else if (ui->actionDeepestDecode->isChecked ()) depth = QStringLiteral ("Deep");
          set (mk.footMode, QStringLiteral ("%1 · %2").arg (m_mode, depth));
          set (mk.footCount, tr ("%1 decodes").arg (m_nbmStatN));
          set (mk.footAudio, m_config.audio_input_device ().isNull () ? QString {} : m_config.audio_input_device ().deviceName ());
        }
    }
  else if (mk.mshvView)
    {
      if (mk.compactInst && mk.compactInst->isHidden ()) mk.compactInst->show ();
      // voce 172: «● NN dB» puo' aver ceduto il posto alla frequenza (scalino 4 di NbmCompactBarFit)
      bool const audioYield = nbm::compactbar::Fitter::yielded (mk.compactAudio);
      if (mk.compactAudio && mk.compactAudio->isHidden () != audioYield) mk.compactAudio->setVisible (!audioYield);
      if (mk.compactLevel && !mk.compactLevel->isHidden ()) mk.compactLevel->hide ();
      if (mk.compactLevelDb && !mk.compactLevelDb->isHidden ()) mk.compactLevelDb->hide ();
      if (mk.statusCat) set (mk.compactCat, mk.statusCat->text ());
    }
  // IC8TEM-Claude (8/12, voce 67): riga del modo sotto il display MS: messaggio in trasmissione (o quello scelto) e
  // livello audio in ricezione a barrette (NBMODES non legge lo S-meter della radio: e' il livello della scheda audio)
  if (mk.mshvView && m_nbmPing && m_nbmPing->embedded ())
    {
      QString tx = (m_transmitting && !m_currentMessage.trimmed ().isEmpty ()) ? m_currentMessage.trimmed () : selectedTxMessage ().trimmed ();
      QString level;
      if (mk.audioAvg >= 0.f)
        {
          static char const * const col[] = {"#d93025", "#d98a00", "#139650", "#d98a00", "#d93025"};
          int const st = std::max (0, std::min (4, mk.audioState));
          int const n = std::max (0, std::min (9, int (mk.audioAvg / 10.f + 0.5f)));
          level = QStringLiteral ("<span style='color:#94a3b8'>RX</span> <b style='color:%1'>%2 dB %3</b><span style='color:#5a6478'>%4</span>")
              .arg (col[st]).arg (int (mk.audioAvg + 0.5f)).arg (QString {n, QChar (0x25AE)}).arg (QString {9 - n, QChar (0x25AF)});
        }
      QString const tip = tr ("Audio level") + (mk.statusAudio ? QStringLiteral (": ") + QTextDocumentFragment::fromHtml (mk.statusAudio->text ()).toPlainText () : QString {});
      m_nbmPing->setStatusInfo (tx, level, tip);
    }
}

// IC8TEM-Claude (4/12, layout banda a tutta altezza) -------------------------------------------------
// IC8TEM-Claude (4/12, layout 1.3.13): disposizioni del corpo della finestra, rifatte sul bozzetto
// approvato. Due famiglie:
//   0  Attivita' di banda a tutta altezza a sinistra; a destra Frequenza RX e sotto la scheda dei comandi
//   1  classica: la scheda dei comandi sotto i due pannelli delle decodifiche
// La scheda ha sempre la stessa forma (bozzetto): frequenza/orologio/DX in alto a sinistra, subito a
// destra Tx1-Tx6 in colonna, sotto i comandi su tutta la larghezza, poi pulsanti grandi e volumi.
// Per stare in colonne strette si compatta per gradi senza togliere nulla (nbmSetCardCompact):
//   0 volumi accanto ai pulsanti grandi, 1 volumi su una riga propria, 2 volumi su due righe,
//   3 anche i comandi piu' stretti (Tx pari/Blocca sopra i parametri del modo, Auto Seq sopra la
//   risposta al CQ).
// Si sceglie la prima combinazione che entra nella larghezza della colonna sinistra (banda a tutta
// altezza prima della classica, la meno compatta prima), misurando i minimi veri. Per tornare a una
// combinazione migliore servono 24 px di margine, ma solo se quella attuale entra (in 1.3.13 il
// margine valeva anche quando la scelta attuale non entrava, e a 1920 si restava sulla classica).
// Vista › Disposizione finestra puo' fissare la famiglia; se non entra si ripiega sulla piu' vicina.
// IC8TEM-Claude (5/12, scelta disposizione): la banda a tutta altezza scelta dal menu si applica ogni volta
// che e' possibile: righe intere, poi il pannello Attivita' di banda stretto fino all'inizio del messaggio
// (barra orizzontale per il resto), con qualche decina di px d'altezza tolti a Frequenza RX e alla parte
// alta della scheda. Solo se non entra nemmeno cosi' si ripiega, e la voce del menu dice di quanto.
// La parte alta della scheda sta in un riquadro che scorre (NbmVScroll): non scende mai sotto la sua altezza
// e i pannelli delle decodifiche hanno un minimo di righe vero.
void MainWindow::nbmFitMainArrangementSoon ()
{
  if (!m_nbmMock || m_nbmMock->fitPending) return;
  m_nbmMock->fitPending = true;
  QTimer::singleShot (0, this, [this] {
      if (!m_nbmMock) return;
      m_nbmMock->fitPending = false;
      nbmFitMainArrangement ();
      // IC8TEM-Claude (5/12, colonna destra): il minimo della parte principale puo' essere cambiato (modo,
      // carattere): la colonna destra torna alla larghezza scelta o automatica, se ora c'e' posto
      if (auto * bs = dynamic_cast<NbmBodySplitter *> (m_nbmMock->bodySplit.data ())) bs->apply ();
    });
}

// IC8TEM-Claude (4/12, layout 1.3.13): la scelta guarda anche l'ALTEZZA. Prima contava solo la larghezza:
// a 1366x728, 1440x860, 1600x870 la scheda riceveva meno della sua altezza e la parte alta (Nominativo
// DX, Ricerca/Aggiungi, Tx4-Tx6, Auto Seq, Genera messaggi, Log QSO...) finiva in un riquadro di 100-300 px
// da far scorrere, con i pannelli delle decodifiche fermi al minimo. Ora:
//  - ogni combinazione (disposizione, compattazione in larghezza 0..3, variante in altezza 0..2) ha la sua
//    larghezza minima e la sua altezza preferita misurate; entra se ci stanno tutte e due, con i pannelli
//    delle decodifiche ad almeno 7 righe (Attivita' di banda) e 5 (Frequenza RX);
//  - ordine: banda a tutta altezza poi classica; dentro, prima la scheda del bozzetto (variante 0) e poi
//    le varianti basse, ciascuna dalla meno compatta;
//  - se nessuna entra in altezza: quella che entra in larghezza e manca di meno in altezza. La scheda ha
//    la precedenza: i pannelli delle decodifiche cedono fino al loro minimo vero (4 e 3 righe) e solo
//    dopo la parte alta della scheda scorre (ultimo ripiego, finestra davvero troppo bassa);
//  - se nemmeno la larghezza basta: la piu' stretta; la parte alta scorre anche di lato e la riga dei
//    pulsanti grandi e dei volumi scorre di lato (NbmHScroll): niente piu' pulsanti uno sull'altro.
void MainWindow::nbmFitMainArrangement ()
{
  if (!m_nbmMock || !m_nbmMock->qsoCard || !m_nbmMock->rightCol || !m_nbmMock->leftCol
      || !m_nbmMock->rightLayout || !m_nbmMock->leftLayout) return;
  auto& mk = *m_nbmMock;
  if (mk.fitBusy) return;
  QScopedValueRollback<bool> busy {mk.fitBusy, true};
  auto * left = mk.leftCol.data ();
  auto * qso = mk.qsoCard.data ();
  QWidget * const box = qso;   // IC8TEM-Claude (4/12, layout 1.3.13): il riquadro che scorre e' dentro la scheda
  auto * sp = ui->decodes_splitter;
  auto * vscroll = dynamic_cast<NbmVScroll *> (mk.qsoScroll.data ());
  if (!left->isVisible () || left->width () < 100) return;   // finestra non ancora mostrata
  // IC8TEM-Claude (4/12, layout 1.3.12 corretto): il minimo della colonna sinistra e' solo suggerito
  auto * leftCol = dynamic_cast<NbmLeftColumn *> (left);
  if (left->minimumWidth () != 0) left->setMinimumWidth (0);   // mai un minimo imposto: vedi NbmLeftColumn
  // IC8TEM-Claude (9/12, voce 95): vista MSHV con un modo MS (MSK144, FSK441, JTMS, ISCAT...), pagina dei messaggi
  bool const msEligible = mk.mshvView && !mk.compactView && !mk.jtdxView && !mk.wspr && !mk.g19 && nbmIsMsMode ()
      && ui->controls_stack_widget->currentIndex () == 0 && ui->tabWidget->currentIndex () == 0 && !qso->isHidden ();
  if (!msEligible && mk.msCard.side) nbmMshvMsSide (false);
  // display MS un po' piu' alti quando la finestra lo e' (nbm::mshvMsPanelHeight)
  if (mk.mshvView && m_nbmPing && m_nbmPing->embedded ()) m_nbmPing->setEmbeddedPanelHeight (nbm::mshvMsPanelHeight (height ()));
  // IC8TEM-Claude (4/12, layout 1.3.13): fasce Modo/Banda compatte (senza le due righe «Vista ›») anche
  // quando e' bassa la FINESTRA, non solo lo schermo: circa 50 px in piu' per decodifiche e scheda
  bool const lowScreen = screen () && screen ()->availableGeometry ().height () < 800;
  bool const compactBars = lowScreen || height () < 820 || msEligible;   // voce 95: nella MSHV nei modi MS niente collegamenti «Vista ›»
  // IC8TEM-Claude (12/12, voce 322, IC8TEM: «per le finestre devi simulare di leggere anche 30-40 decodifiche con carattere
  // courier-new 10 e schermo 1366x768 o 1024x768»; alla domanda su cosa sacrificare: «Banda a tutta altezza»): con la
  // finestra bassa la classica lasciava ad Attivita' di banda 4-5 righe tagliate a destra (la scheda prende ~450 dei 544
  // px). In Automatica, nella vista normale, la banda a tutta altezza viene prima della classica anche quando alla scheda
  // manca altezza (la parte alta scorre, i pulsanti grandi restano visibili), purche' entri in larghezza; se non entra
  // nemmeno cosi' resta la classica. A 1366x768 con la colonna Stato a parte si leggono ~30 righe.
  bool const lowAuto = nbm::card::lowWindowBandFirst (mk.arrangement == QLatin1String ("auto"),
      !mk.mshvView && !mk.compactView && !mk.jtdxView && !mk.wspr && !mk.g19, lowScreen, height ());
  if (mk.bars && mk.bars->property ("nbmCompact").toBool () != compactBars) mk.bars->setCompact (compactBars);
  // ... e margini/spaziature del corpo piu' stretti (circa 20 px)
  // IC8TEM-Claude (5/12, colonna destra): la colonna sinistra ora sta nel divisore del corpo (mk.body)
  if (auto * bl = mk.body ? qobject_cast<QBoxLayout *> (mk.body->layout ()) : nullptr)
    {
      QMargins const bm = compactBars ? QMargins {4, 6, 4, 6} : QMargins {6, 12, 6, 12};   // voce 20 (8/12)
      if (bl->contentsMargins () != bm) bl->setContentsMargins (bm);
    }
  for (auto * l : {mk.leftLayout, mk.rightLayout})
    if (l->spacing () != (compactBars ? 8 : 12)) l->setSpacing (compactBars ? 8 : 12);
  // IC8TEM-Claude (4/12, layout 1.3.13): pannelli delle decodifiche. Minimo vero 4 righe (Attivita' di
  // banda) e 3 (Frequenza RX): con 7/5 righe obbligatorie la finestra non stava piu' in uno schermo da
  // 768 righe in scala 125%. Le 7/5 righe restano l'altezza che la scelta della disposizione cerca di
  // lasciare. Altezza preferita = il minimo (QSizePolicy::Ignored): lo spazio in piu' va comunque ai
  // pannelli, ma quando manca cedono prima loro e poi la scheda dei comandi.
  int const bandFloor = 4, rxFloor = 3, bandPref = 7, rxPref = 5;
  auto linesH = [] (DisplayText * b, int n) {
      QFontMetrics const fm {b->contentFont ()};
      return n * fm.lineSpacing () + 2 * b->frameWidth () + 2 * int (b->document ()->documentMargin ()) + 4;
    };
  for (auto * b : {ui->decodedTextBrowser, ui->decodedTextBrowser2})
    {
      if (!b) continue;
      int const h = linesH (b, b == ui->decodedTextBrowser ? bandFloor : rxFloor);
      if (b->minimumHeight () != h) b->setMinimumHeight (h);
      if (b->sizePolicy ().verticalPolicy () != QSizePolicy::Ignored)
        {
          auto pol = b->sizePolicy ();
          pol.setVerticalPolicy (QSizePolicy::Ignored);
          b->setSizePolicy (pol);
        }
      // lo spazio in piu' va all'elenco, non alla testata del pannello (Ignored non e' «Expanding»)
      if (auto * bl = qobject_cast<QBoxLayout *> (b->parentWidget () ? b->parentWidget ()->layout () : nullptr))
        {
          int const at = bl->indexOf (b);
          if (at >= 0 && bl->stretch (at) != 1) bl->setStretch (at, 1);
        }
    }
  // altezza di un pannello (testata compresa) con n righe
  auto paneH = [&linesH] (QWidget * pane, DisplayText * b, int n) {
      if (!pane || !b || pane->isHidden ()) return 0;
      return pane->minimumSizeHint ().height () - b->minimumHeight () + linesH (b, n);
    };
  if (qso->isHidden ())
    {
      // vista SWL: niente scheda, nessun vincolo di larghezza; si aggiorna solo la colonna destra
      if (leftCol) {leftCol->setMinWidthHint (-1); leftCol->setWidthHint (-1);}
      if (auto * bs = dynamic_cast<NbmBodySplitter *> (mk.bodySplit.data ())) bs->setLeftNeed (0);   // IC8TEM-Claude (5/12, colonna destra)
      nbmSetMainArrangement (mk.qsoRight, mk.txColumn);
      // IC8TEM-Claude (8/12, vista JTDX): Attivita' di banda resta larga 49 caratteri a ogni ridimensionamento
      // voce 98: finestra bassa (sotto 800 px, mezzo schermo o 1366x768): i filtri su una riga sola
      if (mk.jtdxView)
        if (nbmJtdxFiltersOneRow (findChild<QWidget *> (QStringLiteral ("nbmJtdxFilters")), height () < 800))
          LOG_INFO ("Vista JTDX: filtri su " << (height () < 800 ? "una riga" : "tre righe") << " (finestra " << width () << "x" << height () << ")");
      // voce 98: 49 caratteri solo se la colonna destra sta intera accanto (nbmJtdxBandWidth)
      if (mk.jtdxView)
        if (sp->widget (0))
          {
            int const w = nbmJtdxBandWidth (sp);
            auto const s = sp->sizes ();
            if (w > 0 && s.size () == 2 && s[0] != w)
              sp->setSizes ({w, std::max (s[0] + s[1] - w, 100)});
          }
      // IC8TEM-Claude (8/12, voce 60, G19): la colonna destra della vista compatta resta di circa 316 px
      // 9/12 (voce 60c, mezzo schermo 1366x768): sotto 900 px di finestra la colonna scende alla misura piu' piccola
      // dove Tx1-Tx6 e gli 8 pulsanti stanno interi (Attivita' di banda si prende il resto); i pulsanti vanno su
      // 3 colonne solo se su 4 non entrano nemmeno cosi' (scritte lunghe, tedesco). Sopra 900 px: 316 px o quanto
      // serve ai pulsanti su 4 colonne
      if (mk.g19 && mk.rightCol && sp->indexOf (mk.rightCol) == 1)
        {
          auto * bg = mk.g19Buttons ? qobject_cast<QGridLayout *> (mk.g19Buttons->layout ()) : nullptr;
          // larghezza della scritta intera (in grassetto, come Monitor acceso) piu' i margini; per Accorda col suo
          // pulsantino della freccia, la somma dei due. Il minimo di Qt (minimumSizeHint) era piu' piccolo della scritta
          auto textW = [] (QWidget * w) -> int {
              // anche la freccia di Accorda (QToolButton senza scritta: la sua misura)
              QList<QAbstractButton *> bs;
              if (auto * p = qobject_cast<QAbstractButton *> (w)) bs << p;
              else bs = w->findChildren<QAbstractButton *> (QString {}, Qt::FindDirectChildrenOnly);
              int s = 0, n = 0;
              for (auto * p : bs)
                {
                  if (p->isHidden ()) continue;
                  QFont f = p->font ();
                  f.setBold (true);
                  s += p->text ().isEmpty () ? p->sizeHint ().width ()
                                             : QFontMetrics {f}.horizontalAdvance (QString {p->text ()}.remove (QLatin1Char ('&'))) + 24;
                  ++n;
                }
              return n ? s + 10 * (n - 1) : w->minimumSizeHint ().width ();   // contenitore: spaziatura e margini
            };
          QList<QWidget *> btns;
          int btnHint = 0;
          if (bg)
            for (int i = 0; i < bg->count (); ++i)
              if (auto * b = bg->itemAt (i)->widget ())
                {
                  btns << b;
                  btnHint = std::max (btnHint, textW (b));
                }
          int const gap = bg ? std::max (0, bg->horizontalSpacing ()) : 4;
          // larghezza che serve con n colonne: per ogni colonna il pulsante piu' largo (minimo vero, scritta intera)
          auto needCols = [&btns, &textW, gap] (int n) {
              int s = (n - 1) * gap;
              for (int c = 0; c < n; ++c)
                {
                  int m = 0;
                  for (int i = c; i < btns.size (); i += n) m = std::max (m, textW (btns[i]));
                  s += m;
                }
              return s;
            };
          int const need4 = btns.size () == 8 ? needCols (4) : 0;
          bool const narrowWin = width () < 900;
          int want = narrowWin ? std::max (mk.g19NarrowW, std::min (need4, mk.g19FullW + 24))
                               : std::max (mk.g19FullW, need4);
          int const cols = need4 <= want ? 4 : 3;
          if (cols == 3) want = std::max (want, needCols (3));
          // voce 149: «want» e' il minimo della colonna; il massimo resta libero (divisore trascinabile)
          if (mk.rightCol->minimumWidth () != want || mk.rightCol->maximumWidth () != QWIDGETSIZE_MAX)
            {
              mk.rightCol->setMinimumWidth (want);
              mk.rightCol->setMaximumWidth (QWIDGETSIZE_MAX);
              // testi a capo della scheda MA: l'altezza fissata in nbmApplyCompactSide vale per la larghezza nuova
              for (QLabel * l : {mk.maOffText.data (), mk.maFoot.data ()})
                if (l) l->setMinimumHeight (l->heightForWidth (want - 24));
              LOG_INFO ("Vista compatta G19: colonna destra di " << want << " px (finestra " << width () << "x" << height ()
                        << ", pulsanti su " << cols << " colonne, " << btnHint << " px l'uno)");
            }
          if (bg && cols != mk.g19BtnCols && btns.size () == 8)
            {
              for (auto * b : btns) bg->removeWidget (b);
              for (int i = 0; i < btns.size (); ++i) bg->addWidget (btns[i], i / cols, i % cols);
              mk.g19BtnCols = cols;
            }
          // la griglia divide lo spazio in parti uguali: ogni colonna almeno quanto il suo pulsante piu' largo
          // (in tedesco «TX aktivieren» e «Abstimmen» erano tagliati)
          if (bg && btns.size () == 8)
            for (int c = 0; c < 4; ++c)
              {
                int m = 0;
                if (c < cols)
                  for (int i = c; i < btns.size (); i += cols) m = std::max (m, textW (btns[i]));
                if (bg->columnMinimumWidth (c) != m) bg->setColumnMinimumWidth (c, m);
              }
          // voce 149: la colonna va alla larghezza scelta dall'operatore (o al minimo), ma Attivita' di banda tiene
          // il suo minimo: nella finestra stretta la colonna cede, e torna larga quando la finestra si riallarga
          int const w = mk.rightCol->minimumWidth ();
          auto const s = sp->sizes ();
          if (w > 0 && s.size () == 2)
            {
              int const tot = s[0] + s[1];
              QWidget * const band = sp->widget (0);
              int const bandMin = !band ? 100 : band->minimumWidth () > 0 ? band->minimumWidth () : band->minimumSizeHint ().width ();
              int const user = narrowWin ? mk.g19UserWNarrow : mk.g19UserW;
              int const fit = std::max (w, std::min (std::max (w, user), tot - bandMin));
              if (s[1] != fit) sp->setSizes ({std::max (tot - fit, 100), fit});
            }
        }
      return;
    }
  int const W = left->width ();
  int const H = left->height ();
  bool const colOk = !mk.wspr && ui->controls_stack_widget->currentIndex () == 0 && ui->tabWidget->currentIndex () == 0;
  // IC8TEM-Claude (4/12, layout banda a tutta altezza): nella chiave anche periodo T/R e larghezza
  // del riquadro "TX ss" (cambia col periodo e compare al primo scatto dell'orologio)
  int txBoxW = 0;
  if (auto * txBox = qso->findChild<QLabel *> (QStringLiteral ("nbmTxBox"))) txBoxW = txBox->sizeHint ().width ();
  QString const keyBase = QStringLiteral ("%1|%2|%3|%4|%5|%6|%7|%8").arg (m_mode).arg (ui->controls_stack_widget->currentIndex ())
                          .arg (ui->tabWidget->currentIndex ()).arg (font ().toString ()).arg (int (mk.wspr)).arg (int (colOk))
                          .arg (m_TRperiod).arg (txBoxW) + QStringLiteral ("|%1%2%3").arg (int (mk.compactView)).arg (int (mk.mshvView)).arg (int (mk.jtdxView));
  // voce 95: comandi a destra di Tx1-Tx6 se la scheda ci sta in larghezza (misura di quella forma, 24 px di margine
  // per entrarci); la forma fa parte della chiave delle misure
  if (keyBase != mk.msSideBase) {mk.msSideBase = keyBase; mk.msSideNeed = 0;}
  {
    bool const side = nbm::mshvMsWantSide (msEligible, mk.msCard.side, W, mk.msSideNeed);
    if (side != mk.msCard.side) nbmMshvMsSide (side);
    // l'allineamento in colonna (updateMainWindowControlSizes) puo' essere tornato dopo un cambio di carattere
    if (mk.msCard.side)
      for (auto const& l : mk.msCard.loose) if (l && l->minimumWidth () != 0) l->setMinimumWidth (0);
  }
  QString const key = keyBase + (mk.msCard.side ? QStringLiteral ("|ms") : QStringLiteral ("|-"));
  int const huge = std::numeric_limits<int>::max () / 4;
  // IC8TEM-Claude (12/12, voce 322, revisione delle foto della voce 321): le misure valgono per modo/pagina/carattere/vista,
  // ma la scheda puo' cambiare dopo la misura senza che la chiave cambi: in MSK144 Tx CQ, Rientro CQ, SWL, T/R e le
  // scritte del DX si accendono dopo il primo giro. Nella MSHV in inglese a 1024x768 la riga dei comandi era 986 px
  // contro gli 816 misurati (T/R fuori vista); in tedesco a 1150x900 la variante bassa chiedeva circa 20 px piu' dei
  // 692 misurati (Nachschlagen/Hinzufuegen tagliati). Se il minimo che Qt da' ora alla scheda (in cache, costa poco)
  // supera quello misurato per la forma in uso, si rimisura una volta; di nuovo solo se quel minimo cambia ancora.
  bool staleNow = false;
  if (key == mk.fitKey && !mk.overflow && mk.compact >= 0 && mk.compact < 5 && mk.tall >= 0 && mk.tall < 3)
    {
      int const was = mk.needW[mk.compact][mk.tall];
      int const real = qso->minimumSizeHint ().width ();
      if (nbm::card::staleMeasure (was, real, mk.remeasureReal))
        {
          LOG_INFO ("Disposizione finestra: misure della scheda vecchie (compattazione " << mk.compact << ", variante " << mk.tall
                    << ": misurata " << was << " px, ora " << real << " px): si rimisura");
          mk.remeasureReal = real;
          mk.fitKey.clear ();
          staleNow = true;
        }
    }
  // voce 322 (revisione): una misura nuova non chiesta dalla rimisura (cambio di modo, pagina, carattere...) riparte da
  // capo: tornando in MSK144 il minimo torna uguale a quello di prima e la rimisura non scattava piu'
  if (key != mk.fitKey && !staleNow) mk.remeasureReal = -1;
  if (key != mk.fitKey)
    {
      // misura una volta per modo/pagina/carattere ogni combinazione della scheda: larghezza minima e
      // altezza preferita (tutto visibile), piu' i minimi delle righe per il registro
      mk.fitKey = key;
      int const wasCompact = mk.compact;
      int const wasTall = mk.tall;
      bool const wasColumn = mk.txColumn;
      bool const wasOverflow = mk.overflow;
      left->setUpdatesEnabled (false);
      if (wasOverflow && mk.setOverflow) mk.setOverflow (false);
      auto wmin = [] (QWidget * w) {return w && !w->isHidden () ? w->minimumSizeHint ().width () : 0;};
      auto * more = qso->findChild<QWidget *> (QStringLiteral ("nbmMoreBar"));
      for (int h = 0; h < 3; ++h)
        {
          if (mk.setTall) mk.setTall (h);
          nbmPlaceTxRows (colOk && h < 2 && !mk.msCard.side);
          for (int c = 0; c < 5; ++c)   // voce 320: anche la 4 (scheda stretta); fuori dalla vista normale vale la 3
            {
              nbmSetCardCompact (c);
              mk.needW[c][h] = nbmMeasureMinWidth (qso);   // comprende la barra del riquadro che scorre
              int hh = qso->sizeHint ().height ();
              if (vscroll) hh -= vscroll->hBarHeight ();   // senza barre orizzontali
              if (auto * hs = dynamic_cast<NbmHScroll *> (mk.bottomScroll.data ())) hh -= hs->hBarHeight ();
              mk.needH[c][h] = hh;
              if (h != 0) continue;
              mk.needs[c] = mk.needW[c][0];
              if (c == 1)
                {
                  mk.rowInfo = wmin (mk.infoRowW);
                  mk.rowCmd = wmin (more);
                  mk.rowBig = mk.bigRow ? mk.bigRow->minimumSize ().width () : 0;
                  mk.rowVol = wmin (mk.volW);
                }
              else if (c == 3)
                {
                  mk.rowCmdNarrow = wmin (more);
                  mk.rowVolNarrow = wmin (mk.volW);
                }
            }
        }
      nbmSetCardCompact (wasCompact);
      if (mk.setTall) mk.setTall (wasTall);
      nbmPlaceTxRows (wasColumn);
      if (wasOverflow && mk.setOverflow) mk.setOverflow (true);
      left->setUpdatesEnabled (true);
    }
  int const handle = sp->handleWidth ();
  int const bandMin = nbmBandPaneMinWidth (ui->decodedTextBrowser, sp->widget (0));
  int const bandNarrowMin = std::min (bandMin, nbmBandPaneMinWidth (ui->decodedTextBrowser, sp->widget (0), true));
  int const rhMin = ui->rh_decodes_widget->isHidden () ? 0 : ui->rh_decodes_widget->minimumSizeHint ().width ();
  int const classicBand = (sp->widget (0) ? sp->widget (0)->minimumSizeHint ().width () : 0) + handle + rhMin;
  if (mk.msCard.side)
    {
      int mn = huge;
      for (int c = 0; c < 5; ++c)
        for (int h = 0; h < 3; ++h) mn = std::min (mn, std::max (mk.needW[c][h], classicBand));
      mk.msSideNeed = mn;
      if (mn > W)
        {
          LOG_INFO ("Disposizione MSHV: comandi a destra di Tx1-Tx6 non entrano (servono " << mn << " px, ci sono " << W
                    << " px): restano sotto");
          nbmMshvMsSide (false);
          mk.fitKey.clear ();
          nbmFitMainArrangementSoon ();
          return;
        }
    }
  // IC8TEM-Claude (4/12, layout 1.3.13): il riquadro degli errori va a capo (2-3 righe nelle colonne
  // strette) ma il suo minimo per Qt restava una riga: la finestra non cresceva e la scheda veniva
  // schiacciata sotto il suo minimo. Minimo = l'altezza vera alla larghezza della colonna.
  if (auto * err = mk.errorBanner.data ())
    {
      // IC8TEM-Claude (5/12, scelta disposizione): alla larghezza della colonna, non a quella del riquadro
      // (resta quella di quando era nascosto, anche ~470 px all'avvio: 2 righe di troppo, ~44 px rubati)
      int const ew = std::abs (err->width () - W) <= 40 ? err->width () : W;
      // 9/12 (voce 89): altezza vera anche se il riquadro era piu' alto (heightForWidth non scende sotto il minimo)
      auto const * banner = dynamic_cast<nbm::BannerLabel const *> (err);
      int const hb = err->isHidden () ? 0 : (banner ? banner->naturalHeightFor (ew) : err->heightForWidth (ew));
      if (hb > 0 && (err->minimumHeight () != hb || err->maximumHeight () != hb)) err->setFixedHeight (hb);   // 9/12: anche il massimo (NbmBannerLabel)
    }
  // altezza: quanto resta nella colonna sinistra tolte le altre righe (riquadro degli errori, opzioni)
  int others = 0, nOthers = 0;
  for (int i = 0; i < mk.leftLayout->count (); ++i)
    if (auto * it = mk.leftLayout->itemAt (i))
      if (it->widget () != box && it->widget () != sp && !it->isEmpty ())
        {
          others += it->hasHeightForWidth () ? it->heightForWidth (W) : it->sizeHint ().height ();
          ++nOthers;
        }
  int const vsp = mk.leftLayout->spacing ();
  // banda a tutta altezza: solo il divisore; classica: divisore, spaziatura e scheda
  auto avail = [&] (int t) {return H - others - vsp * (t == 0 ? nOthers : nOthers + 1);};
  bool const rhShown = !ui->rh_decodes_widget->isHidden ();
  int const bandPane = paneH (sp->widget (0), ui->decodedTextBrowser, bandPref);
  int const rxPane = rhShown ? paneH (ui->rh_decodes_widget, ui->decodedTextBrowser2, rxPref) : 0;
  int const rsp = mk.rightLayout->spacing ();
  int rightExtra = 0;
  if (mk.listsInRight)
    for (QWidget * w : {static_cast<QWidget *> (mk.listsCard.data ()), static_cast<QWidget *> (mk.maOffCard.data ())})
      if (w && !w->isHidden ()) rightExtra += w->sizeHint ().height () + rsp;
  // IC8TEM-Claude (5/12, scelta disposizione): r = 1 banda a tutta altezza con il pannello stretto
  // (bandNarrowMin, inizio del messaggio; il resto con la barra orizzontale)
  auto needW = [&] (int t, int c, int h, int r) {
      int const q = mk.needW[c][h];
      return t == 0 ? (r ? bandNarrowMin : bandMin) + handle + std::max (q, rhMin) : std::max (q, classicBand);
    };
  auto needH = [&] (int t, int c, int h) {
      int const q = mk.needH[c][h];
      // IC8TEM-Claude (6/12, vista compatta): Multi Answer (o il riquadro piccolo) sotto i comandi nella colonna destra
      return t == 0 ? std::max (bandPane, (rhShown ? rxPane + rsp : 0) + q + rightExtra) : std::max (bandPane, rxPane) + q;
    };
  struct Cand {int t; int c; int h; int r;};
  QVector<Cand> all;
  // ordine: banda a tutta altezza con righe intere, poi con il pannello stretto, poi classica
  for (int t = 0; t < 2; ++t)
    {
      if (t == 0 && mk.wspr) continue;   // WSPR: niente Tx/QSO nella scheda, resta la disposizione classica
      for (int r = 0; r < (t == 0 && bandNarrowMin < bandMin ? 2 : 1); ++r)
        for (int h = 0; h < 3; ++h)
          {
            if (h > 0 && mk.wspr) continue;   // in WSPR il blocco frequenza/DX non c'e'
            // IC8TEM-Claude (11/12, voce 320): la compattazione 4 (scheda stretta) e' l'ultima di ogni gruppo, cosi'
            // si sceglie solo quando la 3 non entra in larghezza; fuori dalla vista normale non c'e'
            for (int c = 0; c < (mk.cardNarrowOk () ? 5 : 4); ++c) all.push_back ({t, c, h, r});
          }
    }
  // IC8TEM-Claude (11/12, voce 320, dopo la prima foto): la scheda stretta (compattazione 4) solo se nessuna delle altre
  // entra in larghezza nella famiglia scelta. Senza questo a 1630 px vinceva la banda a tutta altezza con la scheda
  // stretta e Tx1-Tx6 in griglia 2x3 (campi Tx di 90 px), al posto della disposizione di sempre. Per lasciarla, se e'
  // quella in uso, la compattazione 3 deve entrare con 24 px di margine (niente avanti e indietro).
  // Dalla revisione: il filtro vale solo per la scelta. I minimi (colonna sinistra, massimo della colonna Stato
  // trascinata) si calcolano su allFull, con la scheda stretta: prima, a finestra larga, restavano quelli della
  // compattazione 3 (858 px), e cambiavano a seconda della larghezza attuale.
  QVector<Cand> allFull = all;
  {
    auto famOk = [&] (int t) {
        return mk.arrangement == QLatin1String ("band") || lowAuto ? t == 0 : mk.arrangement == QLatin1String ("classic") ? t == 1 : true;
      };
    bool const rOk = mk.arrangement != QLatin1String ("classic");
    int const m = mk.compact == 4 ? 24 : 0;
    bool wideFits = false;
    for (auto const& a : all)
      if (a.c < 4 && famOk (a.t) && (a.r == 0 || rOk) && needW (a.t, a.c, a.h, a.r) + m <= W) wideFits = true;
    if (wideFits) all.erase (std::remove_if (all.begin (), all.end (), [] (Cand const& a) {return a.c == 4;}), all.end ());
  }
  auto nW = [&] (int i) {return needW (all[i].t, all[i].c, all[i].h, all[i].r);};
  auto nH = [&] (int i) {return needH (all[i].t, all[i].c, all[i].h);};
  auto aH = [&] (int i) {return avail (all[i].t);};
  int cur = -1;
  for (int i = 0; i < all.size (); ++i)
    if (all[i].t == mk.tier && all[i].c == mk.compact && all[i].h == mk.tall && all[i].r == int (mk.bandNarrow)) cur = i;
  bool const fresh = mk.choiceChanged;   // scelta appena fatta dal menu: niente margine
  mk.choiceChanged = false;
  bool const curFits = cur >= 0 && nW (cur) <= W && nH (cur) <= aH (cur);
  // per tornare a una combinazione migliore servono 24 px di margine (in larghezza e in altezza), ma solo
  // se quella attuale entra
  // IC8TEM-Claude (5/12, scelta disposizione): ... e solo se quella attuale era stata scelta a una misura
  // vera (mk.settled): all'avvio la prima scelta si fa a ~470 px, non entra nulla e resta la classica; col
  // margine applicato a quella, a 1511x1138 l'Automatica restava classica e a 1511x998 no
  bool const useMargin = !fresh && mk.settled;
  auto fits = [&] (int i) {
      int const margin = (useMargin && curFits && i < cur) ? 24 : 0;
      return nW (i) + margin <= W && nH (i) + margin <= aH (i);
    };
  auto inFamily = [&] (int i) {
      if (mk.arrangement == QLatin1String ("band")) return all[i].t == 0;   // voce 322: lowAuto qui no (revisione: avviso «Classica non entra» falso)
      if (mk.arrangement == QLatin1String ("classic")) return all[i].t == 1;
      return true;
    };
  bool const chosenBand = mk.arrangement == QLatin1String ("band");
  bool const chosenAuto = mk.arrangement == QLatin1String ("auto");
  bool const bandFirst = chosenBand || lowAuto;   // voce 322, vedi lowAuto
  // IC8TEM-Claude (5/12, scelta disposizione): quanto puo' mancare in altezza a una banda a tutta altezza
  // scelta dal menu: Frequenza RX cede da 5 a 3 righe e la parte alta della scheda scorre per qualche
  // decina di px (48). Oltre, la scelta non entra davvero.
  int const rxSlack = rhShown ? std::max (0, rxPane - paneH (ui->rh_decodes_widget, ui->decodedTextBrowser2, rxFloor)) : 0;
  int const heightTol = rxSlack + 48;
  // IC8TEM-Claude (5/12, scelta disposizione): in Automatica il pannello stretto (righe tagliate, barra
  // orizzontale) vale solo se ne vale davvero la pena: la banda a tutta altezza deve avere almeno il
  // doppio dell'altezza che i pannelli delle decodifiche avrebbero nella classica che entra (24 px di
  // margine per passarci, nessuno per restarci: niente avanti e indietro). Se la classica non entra
  // affatto, il pannello stretto vale sempre (purche' entri lui).
  int classicPanes = -1;
  for (int i = 0; i < all.size () && classicPanes < 0; ++i)
    if (all[i].t == 1 && nW (i) <= W && nH (i) <= aH (i)) classicPanes = aH (i) - mk.needH[all[i].c][all[i].h];
  bool const curNarrow = cur >= 0 && all[cur].r == 1;
  bool const autoNarrowOk = classicPanes < 0 || avail (0) >= 2 * classicPanes + (curNarrow ? 0 : 24);
  auto allowed = [&] (int i) {
      return all[i].r == 0 || bandFirst || (chosenAuto && autoNarrowOk);
    };
  // IC8TEM-Claude (5/12, scelta disposizione, dopo la revisione): graduatoria delle combinazioni della
  // famiglia scelta; vince la prima che entra. tol = puo' mancare fino a heightTol px di altezza.
  //  1. banda a tutta altezza con righe intere che entra tutta (nell'ordine: prima il bozzetto);
  //  2. righe intere a cui manca un po' d'altezza (la meno alta prima). Scelta dal menu: tutte. Automatica:
  //     solo quella attuale, per restarci (il riquadro rosso degli errori, ~45 px, non deve far passare
  //     tutta la finestra alla classica e poi indietro quando si chiude);
  //  3. pannello stretto che entra tutto: prima la scheda piu' compatta (compattazione 3, la banda prende
  //     tutta la larghezza che resta e si legge di piu' della riga), poi le varianti basse (1, 2) se l'altezza
  //     lo chiede, poi le compattazioni meno strette;
  //  4. pannello stretto a cui manca un po' d'altezza (come il 2);
  //  5. classica (Automatica e Classica).
  // Per passare a una voce piu' in alto di quella attuale servono 24 px di margine (anche se l'attuale e' un
  // ripiego che entra: allora tutta la famiglia scelta chiede il margine), mai per scendere.
  struct Entry {int i; bool tol; bool anyH = false;};
  QVector<Entry> order;
  auto collect = [&] (int t, int r) {
      QVector<int> v;
      for (int i = 0; i < all.size (); ++i)
        if (all[i].t == t && all[i].r == r) v.push_back (i);
      return v;
    };
  auto lowerFirst = [&] (int a, int b) {return nH (a) < nH (b);};
  if (chosenBand || chosenAuto)
    {
      auto v = collect (0, 0);
      for (int i : v) order.push_back ({i, false});
      std::stable_sort (v.begin (), v.end (), lowerFirst);
      for (int i : v)
        if (bandFirst || i == cur) order.push_back ({i, true});
      // voce 322: finestra bassa in Automatica: la banda a tutta altezza anche se alla scheda manca piu' altezza
      // (la parte alta scorre; Abilita TX, Monitor... restano sempre visibili), prima della classica. Prima le righe
      // intere (anche prima della banda stretta, revisione), e dentro la scheda piu' stretta: tutta la larghezza che
      // avanza va ad Attivita' di banda (foto 1366x768: con la scheda bassa, piu' larga, la banda restava a ~270 px)
      auto narrowestFirst = [&] (QVector<int> w) {
          std::stable_sort (w.begin (), w.end (), [&] (int a, int b) {return nW (a) != nW (b) ? nW (a) < nW (b) : nH (a) < nH (b);});
          for (int i : w) order.push_back ({i, true, true});
        };
      if (lowAuto) narrowestFirst (v);
      if (bandFirst || autoNarrowOk)
        {
          auto n = collect (0, 1);
          // voce 320: la 4 (volumi sotto Tx1-Tx6, scheda piu' alta) dopo tutte le altre, non prima della 3
          auto rank = [&] (int i) {return all[i].c == 4 ? -1 : all[i].c;};
          std::stable_sort (n.begin (), n.end (), [&] (int a, int b) {
              return rank (a) != rank (b) ? rank (a) > rank (b) : all[a].h < all[b].h;
            });
          for (int i : n) order.push_back ({i, false});
          std::stable_sort (n.begin (), n.end (), lowerFirst);
          for (int i : n)
            if (bandFirst || i == cur) order.push_back ({i, true});
          if (lowAuto) narrowestFirst (n);   // voce 322: banda stretta (31 righe tagliate) meglio della classica (4-5 righe)
        }
    }
  if (!chosenBand)
    {
      auto v = collect (1, 0);
      // IC8TEM-Claude (11/12, IZ7NLJ: schermata della 1.9.0 in MSK144, vista MSHV a 1280 px; IC8TEM: «devi togliere tutti
      // gli spazi vuoti»): nella classica vinceva la prima forma che entra nell'ordine bozzetto -> scheda bassa, cioe' la
      // scheda piu' alta (Tx1-Tx6 in colonna, volumi a destra): sotto il blocco DX e a destra dei comandi restavano
      // ~100 px vuoti e l'Attivita' di banda aveva 9 righe. Nella MSHV (sempre classica, decodifiche sopra la scheda)
      // vince la scheda piu' bassa che entra (Tx1-Tx6 in griglia 2x3, volumi accanto ai pulsanti grandi se c'e' posto):
      // l'altezza avanzata va alle decodifiche. A pari altezza resta l'ordine di prima
      if (mk.mshvView) std::stable_sort (v.begin (), v.end (), lowerFirst);
      for (int i : v) order.push_back ({i, false});
    }
  auto okE = [&] (Entry const& e, int m) {
      if (e.anyH) return nW (e.i) + m <= W;   // voce 322: finestra bassa, vedi lowAuto
      return nW (e.i) + m <= W && nH (e.i) + m <= aH (e.i) + (e.tol ? heightTol : 0);
    };
  int curRank = -1;   // voci prima di questa: 24 px di margine
  if (useMargin && cur >= 0)
    {
      for (int k = 0; k < order.size () && curRank < 0; ++k)
        if (order[k].i == cur && okE (order[k], 0)) curRank = k;
      if (curRank < 0 && curFits) curRank = order.size ();
    }
  int pick = -1, pickRank = order.size ();
  // voce 322: per la banda a tutta altezza della finestra bassa bastano 8 px di margine: all'avvio la finestra cresce
  // passando per larghezze piu' piccole, e con 24 px restava la banda stretta anche quando le righe intere entravano
  for (int k = 0; k < order.size () && pick < 0; ++k)
    if (okE (order[k], k < curRank ? (order[k].anyH ? 8 : 24) : 0)) {pick = order[k].i; pickRank = k;}
  // scelta manuale che non entra: la disposizione piu' vicina che entra (dalla lista, nell'ordine)
  for (int i = 0; i < all.size () && pick < 0; ++i)
    if (allowed (i) && fits (i)) pick = i;
  // non entra nulla in altezza: fra quelle che entrano in larghezza, quella a cui manca meno altezza
  if (pick < 0)
    for (int pass = 0; pass < 2 && pick < 0; ++pass)
      for (int i = 0; i < all.size (); ++i)
        if ((pass == 1 || inFamily (i)) && allowed (i) && nW (i) <= W
            && (pick < 0 || nH (i) - aH (i) < nH (pick) - aH (pick))) pick = i;
  // non entra niente nemmeno in larghezza: la piu' stretta (a pari larghezza la piu' bassa)
  if (pick < 0)
    for (int i = 0; i < all.size (); ++i)
      if (allowed (i) && (pick < 0 || nW (i) < nW (pick) || (nW (i) == nW (pick) && nH (i) < nH (pick)))) pick = i;
  if (pick < 0) pick = 0;
  // IC8TEM-Claude (5/12, colonna destra, dopo la revisione): larghezza piu' piccola a cui la parte principale
  // entra anche in ALTEZZA (la combinazione piu' stretta della famiglia scelta che ci sta tutta; se nessuna ci
  // sta, quella a cui manca meno altezza). La colonna Stato/Code/Decodifica, trascinata, non la supera: prima
  // il suo massimo guardava solo la disposizione piu' stretta in larghezza (704 px), e a 1366x728 la parte
  // alta della scheda finiva da far scorrere. Le altre righe della colonna (riquadro degli errori) si misurano
  // alla larghezza di ogni combinazione, non a quella attuale: la misura non dipende dalla maniglia, niente
  // tira e molla fra maniglia e disposizione.
  if (auto * bs = dynamic_cast<NbmBodySplitter *> (mk.bodySplit.data ()))
    {
      auto availAt = [&] (int i) {
          int const w = nW (i);
          int oth = 0;
          for (int k = 0; k < mk.leftLayout->count (); ++k)
            if (auto * it = mk.leftLayout->itemAt (k))
              if (it->widget () != box && it->widget () != sp && !it->isEmpty ())
                oth += it->hasHeightForWidth () ? it->heightForWidth (w) : it->sizeHint ().height ();
          return H - oth - vsp * (all[i].t == 0 ? nOthers : nOthers + 1);
        };
      auto usable = [&] (int i) {return all[i].r == 0 || chosenBand || chosenAuto;};
      std::swap (all, allFull);   // voce 320: con la scheda stretta (vedi sopra); pick e cur non si usano qui dentro
      int need = -1;
      for (int pass = 0; pass < 2 && need < 0; ++pass)
        for (int i = 0; i < all.size (); ++i)
          if ((pass == 1 || inFamily (i)) && usable (i) && nH (i) <= availAt (i) && (need < 0 || nW (i) < need)) need = nW (i);
      if (need < 0)
        {
          int best = -1, bestShort = huge;
          for (int i = 0; i < all.size (); ++i)
            if (inFamily (i) && usable (i))
              {
                int const s = nH (i) - availAt (i);
                if (best < 0 || s < bestShort || (s == bestShort && nW (i) < nW (best))) {best = i; bestShort = s;}
              }
          need = best >= 0 ? nW (best) : 0;
        }
      std::swap (all, allFull);
      bs->setLeftNeed (need);
    }
  bool const overflow = nW (pick) > W;
  // il registro dice «non entra in altezza» solo se e' vero (prima lo diceva anche quando la combinazione
  // entrava ed era stata scartata soltanto per il margine)
  bool const heightShort = !overflow && nH (pick) > aH (pick);
  bool const fallback = !inFamily (pick);
  int const tier = all[pick].t;
  int const compact = all[pick].c;
  int const tall = all[pick].h;
  bool const narrow = all[pick].r == 1;
  // IC8TEM-Claude (5/12, scelta disposizione): la scelta dal menu che non entra lo dice nella voce del
  // menu (e nel suggerimento), con quello che manca alla combinazione della famiglia piu' vicina
  QString note;
  QString tip;
  int noteW = 0, noteH = 0;
  // IC8TEM-Claude (5/12, scelta disposizione, dopo la revisione): in WSPR la banda a tutta altezza non c'e'
  // (nessun Tx/QSO nella scheda): la voce del menu lo dice invece di restare spuntata senza spiegazione
  bool const wsprNoBand = chosenBand && mk.wspr;
  if (wsprNoBand)
    {
      note = tr ("not available in WSPR");
      tip = tr ("In WSPR the command card has no Tx messages: the classic arrangement is used.");
    }
  else if (fallback || (mk.arrangement != QLatin1String ("auto") && overflow))
    {
      int best = -1, bestShort = huge;
      for (int i = 0; i < all.size (); ++i)
        if (inFamily (i))
          {
            int const tol = all[i].t == 0 ? heightTol : 0;
            int const s = std::max (0, nW (i) - W) + std::max (0, nH (i) - aH (i) - tol);
            if (best < 0 || s < bestShort) {best = i; bestShort = s;}
          }
      if (best >= 0)
        {
          noteW = std::max (0, nW (best) - W);
          noteH = std::max (0, nH (best) - aH (best) - (all[best].t == 0 ? heightTol : 0));
          if (noteW > 0 && noteH > 0) note = tr ("does not fit: %1 px of width and %2 px of height missing").arg (noteW).arg (noteH);
          else if (noteW > 0) note = tr ("does not fit: %1 px of width missing").arg (noteW);
          else if (noteH > 0) note = tr ("does not fit: %1 px of height missing").arg (noteH);
        }
      // IC8TEM-Claude (5/12, scelta disposizione, dopo la revisione): «Attivita' di banda a tutta altezza non
      // entra: mancano ...», senza ripetere «non entra» due volte
      QAction const * const chosenAct = chosenBand ? mk.arrBandAct.data () : mk.arrClassicAct.data ();
      if (!note.isEmpty () && chosenAct)
        tip = tr ("%1 %2. The closest arrangement that fits is used. Widen the window or use a smaller decode font.")
                  .arg (chosenAct->property ("nbmBaseText").toString (), note);
    }
  if (note != mk.arrNote || mk.arrangement != mk.loggedArrangement)
    {
      mk.arrNote = note;
      for (auto * a : {mk.arrBandAct.data (), mk.arrClassicAct.data ()})
        {
          if (!a) continue;
          QString const base = a->property ("nbmBaseText").toString ();
          bool const mine = a->isChecked () && !note.isEmpty ();
          a->setText (mine ? base + QStringLiteral (" — ") + note : base);
          a->setToolTip (mine ? tip : base);
        }
    }
  // IC8TEM-Claude (5/12, scelta disposizione, dopo la revisione): subito dopo la scelta dal menu un avviso
  // che si vede davvero (la barra di stato di WSJT-X e' nascosta per sempre: showMessage non arrivava a
  // nessuno). Riquadro sopra la colonna sinistra, fuori dal layout (le misure non cambiano, niente nuova
  // scelta), si chiude da solo dopo 6 s (5/12 sera: prima 15 s, copriva troppo a lungo le decodifiche) o con «chiudi»; sparisce se la scelta poi entra o cambia.
  if (fresh && !tip.isEmpty ())
    {
      if (!mk.arrToast)
        {
          auto * t = new QLabel {left};
          t->setObjectName (QStringLiteral ("nbmArrangementNotice"));
          t->setWordWrap (true);
          t->setTextFormat (Qt::RichText);
          // margini come contentsMargins (contano in heightForWidth; il padding del foglio di stile no)
          t->setStyleSheet (QStringLiteral ("QLabel#nbmArrangementNotice {background: #fff4ce; color: #3d2e00;"
                                            " border: 1px solid #c9a227; border-radius: 6px;}"));
          t->setContentsMargins (10, 8, 10, 8);
          connect (t, &QLabel::linkActivated, t, &QWidget::hide);
          mk.arrToast = t;
        }
      auto * t = mk.arrToast.data ();
      t->setText (QStringLiteral ("<b>%1</b>: %2 &nbsp;&nbsp;<a href=\"close\" style=\"color:#7a5500\">%3</a>")
                  .arg (tr ("Main window arrangement").toHtmlEscaped (), tip.toHtmlEscaped (), tr ("close")));
      // IC8TEM-Claude (5/12, avviso disposizione): sopra le testate dei pannelli, non sulle righe delle decodifiche
      int const tw = std::max (200, std::min (W - 24, 560));
      t->setFixedWidth (tw);
      t->setFixedHeight (std::max (t->heightForWidth (tw), t->sizeHint ().height ()) + 4);
      t->move (12, (sp->parentWidget () == left ? sp->y () : 0) + 2);
      t->raise ();
      t->show ();
      int const serial = t->property ("nbmSerial").toInt () + 1;
      t->setProperty ("nbmSerial", serial);
      QPointer<QLabel> guard {t};
      QTimer::singleShot (6000, t, [guard, serial] {
          if (guard && guard->property ("nbmSerial").toInt () == serial) guard->hide ();
        });
      LOG_INFO ("Disposizione finestra: avviso mostrato sopra la colonna sinistra: «" << tip.toStdString () << "»");
    }
  else if (mk.arrToast && mk.arrToast->isVisible () && (tip.isEmpty () || mk.arrangement != mk.loggedArrangement))
    mk.arrToast->hide ();
  // minimo suggerito della colonna sinistra = la disposizione piu' stretta, piu' le altre righe
  // (IC8TEM-Claude 5/12, scelta disposizione: senza il pannello stretto, che e' solo un ripiego)
  int minNeed = huge;
  for (auto const& a : allFull)   // voce 320: anche la scheda stretta, qualunque sia la larghezza attuale
    if (a.r == 0) minNeed = std::min (minNeed, needW (a.t, a.c, a.h, a.r));
  for (int i = 0; i < mk.leftLayout->count (); ++i)
    if (auto * it = mk.leftLayout->itemAt (i))
      if (it->widget () != box && it->widget () != sp) minNeed = std::max (minNeed, it->minimumSize ().width ());
  if (leftCol) leftCol->setMinWidthHint (minNeed);
  // IC8TEM-Claude (4/12, layout 1.3.12 corretto): larghezza preferita = la disposizione meno compatta,
  // uguale qualunque sia la disposizione scelta (niente salti avanti e indietro)
  int prefNeed = minNeed;
  for (int i = 0; i < all.size (); ++i)
    if (all[i].r == 0 && nW (i) < huge) prefNeed = std::max (prefNeed, nW (i));
  if (leftCol) leftCol->setWidthHint (prefNeed);
  bool const right = tier == 0;
  bool const changed = tier != mk.tier || compact != mk.compact || tall != mk.tall || fallback != mk.fallback
      || overflow != mk.overflow || mk.arrangement != mk.loggedArrangement || narrow != mk.bandNarrow;
  if (compact != mk.compact || tall != mk.tall)
    {
      left->setUpdatesEnabled (false);
      nbmSetCardCompact (compact);
      if (mk.setTall) mk.setTall (tall);
      left->setUpdatesEnabled (true);
    }
  if (overflow != mk.overflow && mk.setOverflow) mk.setOverflow (overflow);
  // IC8TEM-Claude (11/12, IZ7NLJ): nella MSHV la riga BP/Menu'/Watchdog va in coda a quella di Auto Seq solo se ci entra;
  // la larghezza vera si sa dopo il ridisegno (stessa compattazione, finestra piu' larga o piu' stretta)
  if (mk.mshvView)
    QTimer::singleShot (0, this, [this] {
        if (!m_nbmMock) return;
        auto& m = *m_nbmMock;
        nbmCheckCmdJoin (m.cmdMore, m.cmdHome, m.cmdRow2, m.cmdRow3, m_nbmHuntStatus, m.cmdJoinGap, m.mshvView && !m.compactView && !m.jtdxView && !m.msCard.side && !m.wspr && m.compact <= 2);
      });
  bool const column = colOk && tall < 2 && !mk.msCard.side;
  mk.bandNarrow = narrow;   // IC8TEM-Claude (5/12, scelta disposizione): prima di spostare la scheda (minimo della banda)
  nbmSetMainArrangement (right, column);
  // IC8TEM-Claude (4/12, layout banda a tutta altezza): il minimo del pannello segue il carattere
  // delle decodifiche anche se cambia dopo il passaggio a tutta altezza
  // IC8TEM-Claude (4/12, layout 1.3.13): anche nella classica l'Attivita' di banda non scende sotto una
  // riga di decodifica intera, quando c'e' posto per tutti e due i pannelli (prima restava a ~255 px
  // perche' lo spazio in piu' andava tutto a Frequenza RX)
  if (auto * band = sp->widget (0))
    {
      int const want = right ? (narrow ? bandNarrowMin : bandMin) : W >= bandMin + handle + rhMin ? bandMin : 0;
      if (band->minimumWidth () != want) band->setMinimumWidth (want);
    }
  if (!mk.splitRestored && !overflow)
    {
      // misure del divisore salvate con la chiave nuova (V2); la vecchia Common/SplitterState
      // descriveva Attivita' di banda | Frequenza RX e vale solo per la disposizione classica
      // IC8TEM-Claude (4/12, layout 1.3.13): si rimettono alla prima scelta vera (finestra gia' alla sua
      // misura), non al primo passaggio a 460 px in cui si sceglieva sempre la classica: le misure della
      // banda a tutta altezza si perdevano a ogni avvio. Se la disposizione salvata e' l'altra, le misure
      // restano da parte e valgono quando ci si passa.
      mk.splitRestored = true;
      auto const st = m_settings->value ("NBM/Layout/MainSplitV2").toByteArray ();
      bool const savedRight = m_settings->value ("NBM/Layout/MainSplitV2Right", false).toBool ();
      auto const nowSizes = sp->sizes ();
      if (!st.isEmpty () && sp->restoreState (st))
        {
          sp->setChildrenCollapsible (false);
          sp->setHandleWidth (6);
          if (savedRight != right)
            {
              auto const s = sp->sizes ();
              if (s.size () == 2 && s[0] > 0 && s[1] > 0) (savedRight ? mk.sizesRight : mk.sizesLeft) = s;
              sp->setSizes (nowSizes);
            }
        }
    }
  // IC8TEM-Claude (5/12, scelta disposizione, dopo la revisione): col pannello stretto l'Attivita' di banda
  // prende tutta la larghezza che la colonna destra (Frequenza RX e scheda) non usa, fino a una riga intera:
  // con le misure salvate (42% o quelle dell'operatore) restava al minimo anche con spazio libero a destra.
  // Solo quando la disposizione o la larghezza cambiano (la finestra che cresce da' il di piu' alla colonna
  // destra, fattore 1): fra un cambio e l'altro il divisore resta dove lo mette l'operatore.
  if (right && narrow && (changed || W != mk.narrowPushW) && sp->count () == 2)
    {
      mk.narrowPushW = W;
      auto s = sp->sizes ();
      QWidget * const rc = sp->widget (1);
      if (s.size () == 2 && rc)
        {
          int const tot = s[0] + s[1];
          int const rightMin = std::max (rc->minimumSizeHint ().width (), rc->minimumWidth ());
          int const target = std::max (bandNarrowMin, std::min (bandMin, tot - rightMin));
          if (s[0] < target)
            {
              s[1] = tot - target;
              s[0] = target;
              sp->setSizes (s);
            }
        }
    }
  // IC8TEM-Claude (4/12, layout 1.3.13): una riga anche quando la scelta non cambia ma la misura si'
  // (finestra ridimensionata o massimizzata), al massimo una ogni 3 s. Quando non entra nulla nemmeno in
  // larghezza la riga aspetta 3 s: all'avvio la colonna e' larga ~460 px per un attimo, prima che la
  // finestra prenda la sua misura, e quella riga ingannava chi legge il registro.
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  if (overflow) {if (!mk.noFitSinceMs) mk.noFitSinceMs = now;}
  else mk.noFitSinceMs = 0;
  bool const tooEarly = overflow && now - mk.noFitSinceMs < 3000;
  bool const recheck = !changed && mk.loggedW >= 0 && (std::abs (W - mk.loggedW) >= 40 || std::abs (H - mk.loggedH) >= 40)
      && now - mk.loggedMs >= 3000;
  bool const first = mk.loggedW < 0;
  mk.tier = tier;
  mk.fallback = fallback;
  mk.settled = !overflow;   // IC8TEM-Claude (5/12, scelta disposizione): vedi useMargin
  mk.loggedArrangement = mk.arrangement;
  bool const want = changed || recheck || first || mk.logPending;
  if (want && tooEarly)
    mk.logPending = true;
  else if (want)
    {
      mk.logPending = false;
      mk.loggedW = W;
      mk.loggedH = H;
      mk.loggedMs = now;
      static char const * const what[] {
        "Attivita' di banda a tutta altezza a sinistra, a destra Frequenza RX e sotto la scheda dei comandi",
        "classica: scheda dei comandi sotto i due pannelli"};
      static char const * const how[] {
        "volumi accanto ai pulsanti grandi", "volumi su una riga propria", "volumi su due righe",
        "volumi su due righe e comandi stretti",
        "scheda stretta: volumi sotto Tx1-Tx6, comandi e parametri su due righe"};
      static char const * const tallHow[] {
        "frequenza, orologio e DX uno sotto l'altro (bozzetto)",
        "scheda bassa: frequenza/orologio accanto a DX",
        "scheda piu' bassa: frequenza/orologio accanto a DX e Tx1-Tx6 in griglia 2x3"};
      auto num = [huge] (int v) {return v >= huge ? std::string {"-"} : std::to_string (v);};
      int const n = needW (tier, compact, tall, int (narrow));
      int const nh = needH (tier, compact, tall);
      int const ah = avail (tier);
      // la combinazione migliore scartata piu' vicina a entrare, con quello che manca
      // IC8TEM-Claude (5/12, scelta disposizione, dopo la revisione): fra quelle che vengono prima nella
      // graduatoria (non piu' nell'ordine della lista), con la tolleranza d'altezza della loro voce
      std::string better;
      int closest = -1, closestShort = huge, closestTol = 0;
      for (int k = 0; k < pickRank; ++k)
        if (order[k].i != pick)
          {
            int const i = order[k].i;
            int const tol = order[k].tol ? heightTol : 0;
            int const s = std::max (0, nW (i) - W) + std::max (0, nH (i) - aH (i) - tol);
            if (closest < 0 || s < closestShort) {closest = i; closestShort = s; closestTol = tol;}
          }
      if (closest >= 0)
        {
          auto const& cd = all[closest];
          int const sw = std::max (0, nW (closest) - W);
          int const sh = std::max (0, nH (closest) - aH (closest) - closestTol);
          better = std::string {"; scartata "} + (cd.t == 0 ? (cd.r ? "banda a tutta altezza col pannello stretto" : "banda a tutta altezza") : "classica") + " con "
              + how[cd.c] + " e " + tallHow[cd.h] + " (servono " + num (nW (closest)) + "x" + num (nH (closest)) + " px: ";
          if (sw > 0) better += "mancano " + num (sw) + " px di larghezza";
          if (sw > 0 && sh > 0) better += " e ";
          if (sh > 0) better += "mancano " + num (sh) + " px di altezza"
                                + (closestTol > 0 ? " anche con Frequenza RX a 3 righe e la scheda che scorre" : "");
          if (sw == 0 && sh == 0) better += "entra di poco, per cambiare serve un margine di 24 px";
          better += ")";
        }
      LOG_INFO ("Disposizione finestra" << (recheck ? " (ricontrollo dopo un cambio di misura)" : "") << ": "
                << what[tier] << "; scheda con Tx1-Tx6 " << (!colOk ? "(altra pagina)" : column ? "in colonna" : "in griglia 2x3")
                << " a destra di frequenza/orologio, " << how[compact] << ", " << tallHow[tall]
                << " (scelta " << (mk.arrangement == QLatin1String ("band") ? "Attivita' di banda a tutta altezza"
                                   : mk.arrangement == QLatin1String ("classic") ? "classica" : "automatica")
                << (wsprNoBand ? ", che in WSPR non c'e' (nessun Tx nella scheda): disposizione classica"
                    : fallback ? ", che non entra: ripiego sulla disposizione piu' vicina che entra" : "")
                << (narrow ? ", Attivita' di banda piu' stretta di una riga intera (fino all'inizio del messaggio, il resto con la barra orizzontale)" : "")
                << (fallback && (noteW > 0 || noteH > 0) ? " (nel menu: non entra, mancano " + num (noteW) + " px di larghezza e " + num (noteH) + " px di altezza)" : std::string {})
                << (heightShort ? ", non entra in altezza: i pannelli delle decodifiche scendono fino a 4 e 3 righe e"
                                  " poi, se non basta, la parte alta della scheda scorre" : "")
                << (overflow ? ", non entra nemmeno in larghezza: la scheda scorre anche di lato (pulsanti grandi sempre visibili)" : "")
                << "; larghezza " << W << " px, servono " << n << " px; altezza " << ah << " px, servono " << nh
                << " px" << better
                << "; scheda min " << num (mk.needW[0][0]) << "/" << num (mk.needW[1][0]) << "/" << num (mk.needW[2][0])
                << "/" << num (mk.needW[3][0]) << "/" << num (mk.needW[4][0]) << " (compattazione 0/1/2/3/4), alta " << num (mk.needH[1][0])
                << "/" << num (mk.needH[1][1]) << "/" << num (mk.needH[1][2]) << " (variante 0/1/2, compattazione 1)"
                << "; righe min: info e Tx " << mk.rowInfo
                << ", comandi " << mk.rowCmd << " (stretti " << mk.rowCmdNarrow << "), pulsanti grandi " << mk.rowBig
                << ", volumi " << mk.rowVol << " (su due righe " << mk.rowVolNarrow << ")"
                << "; banda " << bandMin << " (stretta " << bandNarrowMin << "), Frequenza RX " << rhMin << ", minimo colonna " << minNeed
                << "; pannelli " << bandPane << "/" << rxPane << " px (7/5 righe))");
    }
}

// IC8TEM-Claude (10/12, voce 111): W&P, Caccia W&P+, ⚙, Locatori e DXCC e Watchdog TX sotto i volumi, solo nella vista
// normale con i volumi a destra di Tx1-Tx6 (volsSide); altrimenti tornano dove erano: riga 3 della scheda e colonna
// Decodifica. Si spostano gli stessi widget (segnali, nomi, azioni e visibilita' restano quelli di prima).
void MainWindow::nbmPlaceSideExtra (NbmMockup& mk, bool volsSide)
{
  if (!mk.sideExtra || !mk.sideRowA || !mk.sideRowB || !mk.cmdRow3) return;
  bool const on = volsSide && !mk.compactView && !mk.mshvView && !mk.jtdxView && !mk.wspr && !mk.msCard.side;
  if (on == mk.sideOn) return;
  auto * row3 = mk.cmdRow3;
  QWidget * const wp = findChild<QToolButton *> (QStringLiteral ("nbmNormalWp"));
  QWidget * const gear = findChild<QPushButton *> (QStringLiteral ("nbmHuntGear"));
  QWidget * const hunt = m_nbmHuntBtn;
  QWidget * const grid = mk.asideGrid;
  QWidget * const wdl = mk.wdLabel;
  QWidget * const wd = m_nbmWatchdogSpin;
  // removeWidget non scende nei layout annidati: si cerca dal layout del genitore in giu'
  std::function<void (QLayout *, QWidget *)> takeOut = [&takeOut] (QLayout * l, QWidget * w) {
      if (!l || !w) return;
      l->removeWidget (w);
      for (int i = 0; i < l->count (); ++i) takeOut (l->itemAt (i)->layout (), w);
    };
  // sposta w nel layout l alla posizione at (-1 = in fondo) tenendo il suo stato nascosto/visibile
  auto move = [&] (QWidget * w, QBoxLayout * l, int at = -1) {
      if (!w || !l) return;
      bool const hidden = w->isHidden ();
      if (auto * p = w->parentWidget ()) takeOut (p->layout (), w);
      l->insertWidget (at, w);   // insertWidget gli cambia anche il genitore
      w->setVisible (!hidden);
    };
  if (on)
    {
      move (wp, mk.sideRowA);
      move (hunt, mk.sideRowA);
      move (gear, mk.sideRowA);
      mk.sideRowA->addStretch (1);
      move (grid, mk.sideRowB);
      if (wdl && wd)
        {
          mk.sideRowB->addSpacing (12);
          move (wdl, mk.sideRowB);
          move (wd, mk.sideRowB);
        }
      mk.sideRowB->addStretch (1);
    }
  else
    {
      // riempitivi delle righe sotto i volumi
      for (auto * r : {mk.sideRowA, mk.sideRowB})
        for (int i = r->count () - 1; i >= 0; --i)
          if (!r->itemAt (i)->widget ()) delete r->takeAt (i);
      // riga 3: ... Menu', (12 px) Watchdog TX [min], riempitivo, W&P, Caccia W&P+, ⚙
      // (solo se sono davvero sotto i volumi: nella MSHV possono stare nella riga «TX:» del display, nbmMsStatusExtras)
      if (wdl && wd && mk.sideRowB->indexOf (wdl) >= 0)
        {
          int at = row3->indexOf (ui->cbMenus);
          at = at < 0 ? 0 : at + 2;   // dopo lo spazio di 12 px
          move (wdl, static_cast<QBoxLayout *> (row3), at);
          move (wd, static_cast<QBoxLayout *> (row3), at + 1);
        }
      move (wp, static_cast<QBoxLayout *> (row3));
      move (hunt, static_cast<QBoxLayout *> (row3));
      move (gear, static_cast<QBoxLayout *> (row3));
      if (grid && mk.asideGridHome)
        {
          int const at = grid->property ("nbmHomeAt").toInt ();
          move (grid, mk.asideGridHome.data (), std::min (at, mk.asideGridHome->count ()));
        }
    }
  mk.sideExtra->setVisible (on);
  mk.sideOn = on;
  if (mk.infoRowLayout) mk.infoRowLayout->invalidate ();
  row3->invalidate ();
  // niente riga di registro: nbmFitMainArrangement prova i livelli uno dopo l'altro e qui si passa molte volte
}

void MainWindow::nbmSetCardCompact (int level)
{
  // IC8TEM-Claude (4/12, layout 1.3.13): scheda dei comandi piu' stretta senza togliere nulla
  //   0  volumi sulla riga dei pulsanti grandi
  //   1  volumi su una riga propria sotto i pulsanti grandi
  //   2  come 1, con Vol TX su una seconda riga
  //   3  come 2, e comandi piu' stretti: Tx pari/1o e Blocca la Freq Tx sopra i parametri del modo,
  //      Auto Seq sopra la risposta al CQ
  //   4  (voce 320, solo vista normale) come 3, e scheda stretta: i volumi (con W&P, Caccia, Locatori e Watchdog)
  //      sotto Tx1-Tx6 invece che accanto, Macro/Log QSO/Cancella/Ignora sotto Genera messaggi standard, i
  //      parametri del modo su due righe (Tx e frecce sopra, Rx e Rapporto sotto). Da 858 px a circa 600.
  // Si spostano solo i widget e i gruppi fra i layout: segnali, nomi e valori restano quelli di prima.
  if (!m_nbmMock) return;
  auto& mk = *m_nbmMock;
  // IC8TEM-Claude (4/12, layout 1.3.13): i volumi stanno nel widget dei pulsanti grandi (mk.bottomV)
  if (!mk.qsoCard || !mk.bottomV || !mk.bigRow || !mk.volW || !mk.infoRowW) return;
  level = std::max (0, std::min (mk.cardNarrowOk () ? 4 : 3, level));
  auto * vol = mk.volW.data ();
  // IC8TEM-Claude (8/12, IC8TEM: «correggi alla lettera», schermata con la riga dei volumi spostata nel riquadro
  // rosso): quando i volumi non stanno accanto ai pulsanti grandi vanno in colonna a destra di Tx1-Tx6 (riga
  // nbmQsoInfoRow, prima dello strumento), non piu' su una riga propria sotto i pulsanti. In WSPR quella riga e'
  // nascosta: li' restano sotto i pulsanti come prima.
  //   0 = accanto ai pulsanti grandi, 1 = sotto i pulsanti (solo WSPR), 2 = a destra di Tx1-Tx6
  // IC8TEM-Claude (8/12, bozzetto approvato v4): nella vista compatta sempre in colonna a destra di Tx1-Tx6
  // voce 95: con i comandi a destra di Tx1-Tx6 la riga e' piena: i volumi restano accanto ai pulsanti grandi
  //   3 = sotto la riga di Tx1-Tx6, su una riga propria nel riquadro che scorre (compattazione 4, voce 320: nella parte
  //       fissa sotto i pulsanti grandi avrebbe tolto altezza a Tx1-Tx6 negli schermi bassi)
  int const want = mk.msCard.side ? 0 : level >= 4 ? 3 : (level < 1 && !mk.compactView) ? 0 : (mk.wspr || !mk.infoRowLayout ? 1 : 2);
  int const now = mk.bigRow->indexOf (vol) >= 0 ? 0
                : (mk.infoRowLayout && mk.infoRowLayout->indexOf (vol) >= 0) ? 2
                : (mk.upperV && mk.upperV->indexOf (vol) >= 0) ? 3 : 1;
  if (want != now)
    {
      bool const hidden = vol->isHidden ();
      if (now == 0) mk.bigRow->removeWidget (vol);
      else if (now == 1) mk.bottomV->removeWidget (vol);
      else if (now == 3) mk.upperV->removeWidget (vol);
      else mk.infoRowLayout->removeWidget (vol);
      if (want == 0)
        {
          mk.bigRow->insertWidget (std::max (0, mk.bigRow->count () - 1), vol, 1);   // prima del riempitivo finale
          if (mk.volGap) mk.volGap->changeSize (16, 0, QSizePolicy::Fixed, QSizePolicy::Minimum);
        }
      else
        {
          if (mk.volGap) mk.volGap->changeSize (0, 0, QSizePolicy::Fixed, QSizePolicy::Minimum);
          if (want == 1)
            {
              int at = mk.bottomV->count ();
              for (int i = 0; i < mk.bottomV->count (); ++i)
                if (mk.bottomV->itemAt (i)->layout () == mk.bigRow) at = i + 1;
              mk.bottomV->insertWidget (at, vol, 0);
            }
          else if (want == 3)
            {
              int const at = mk.upperV->indexOf (mk.infoRowW);
              mk.upperV->insertWidget (at < 0 ? mk.upperV->count () : at + 1, vol, 0);
            }
          else
            {
              int at = mk.infoRowLayout->indexOf (ui->controls_stack_widget);
              at = at < 0 ? mk.infoRowLayout->count () : at + 1;
              mk.infoRowLayout->insertWidget (at, vol, 0, Qt::AlignTop);
            }
        }
      if (mk.volRow) mk.volRow->setDirection (want == 2 ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
      vol->setVisible (!hidden);
      mk.bigRow->invalidate ();
      if (mk.infoRowLayout) mk.infoRowLayout->invalidate ();
      if (mk.upperV) mk.upperV->invalidate ();
    }
  // vista compatta: i campi Tx1-Tx6 sono stretti, la larghezza che avanza va ai cursori dei volumi
  if (want == 2 && mk.infoRowLayout) mk.infoRowLayout->setStretchFactor (vol, mk.compactView ? 1 : 0);
  // Vol TX sulla seconda riga dei volumi
  if (mk.volRow && mk.volRow2 && mk.volTxGrp)
    {
      // voce 320: anche sotto Tx1-Tx6 (scheda stretta): in fila i quattro volumi chiedevano 594 px
      bool const split = level >= 2 && (want == 1 || want == 3);   // in colonna ogni volume ha gia' la sua riga
      bool const inRow2 = mk.volRow2->indexOf (mk.volTxGrp) >= 0;
      if (split != inRow2)
        {
          static int txAt = -1;   // posto di Vol TX nella prima riga (prima del livello WSPR e del riempitivo)
          if (split)
            {
              txAt = mk.volRow->indexOf (mk.volTxGrp);
              mk.volRow->removeItem (mk.volTxGrp);
              mk.volTxGrp->setParent (nullptr);
              mk.volRow2->insertLayout (1, mk.volTxGrp);   // dopo lo spazio iniziale
            }
          else
            {
              mk.volRow2->removeItem (mk.volTxGrp);
              mk.volTxGrp->setParent (nullptr);
              int const at = txAt >= 0 && txAt <= mk.volRow->count () ? txAt : std::max (0, mk.volRow->count () - 1);
              mk.volRow->insertLayout (at, mk.volTxGrp);
            }
          mk.volRow->invalidate ();
          mk.volRow2->invalidate ();
        }
    }
  // comandi piu' stretti: due gruppi messi in colonna invece che in fila
  // voce 95: con i comandi a destra di Tx1-Tx6 si stringono gia' dal livello 1 (i volumi non si spostano)
  auto const dir = level >= (mk.msCard.side ? 1 : 3) ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight;
  if (mk.modePanelLayout && mk.modePanelLayout->direction () != dir) mk.modePanelLayout->setDirection (dir);
  if (mk.seqLayout && mk.seqLayout->direction () != dir) mk.seqLayout->setDirection (dir);
  // IC8TEM-Claude (11/12, voce 320): scheda stretta, le due righe dei comandi piu' larghe vanno a capo. Si chiama
  // anche per gli altri livelli: rimette tutto com'era (e l'ordine dei pulsanti, se una vista li aveva prestati)
  bool const narrow = level >= 4;
  nbm::card::splitRow (mk.cmdRow2, mk.cmdRow2b, ui->genStdMsgsPushButton,
                       {mk.qsoCard->findChild<QPushButton *> (QStringLiteral ("nbmMsMacrosButton")), ui->logQSOButton, ui->EraseButton,
                        ui->ignoreButton, ui->ClrAvgButton, ui->sbEchoAvg}, narrow);
  nbm::card::regridForm (mk.modeForm, narrow, 5);
  // voce 321: Tx CQ / Rientro CQ / SWL su una riga propria (in MSK144 la riga 1 era la piu' larga della scheda)
  nbm::card::moveItem (mk.cmdRow1, mk.cmdRow1b, mk.cqGroup, 0, narrow);   // Tx, sottomodo, frecce, F Tol, deriva | Rx, Rapporto, opzioni, T/R, sync
  // IC8TEM-Claude (12/12, voce 322, IC8TEM: «correggi anche il tedesco a 1024»): in tedesco i pulsanti grandi
  // («TX aktivieren», «TX stoppen», «Dekodieren», «Abstimmen») facevano 637 px: a 1024x768 con la colonna Stato accanto
  // la scheda stretta scorreva di lato e Stop non si vedeva. Nella scheda stretta margini di 4 px invece di 8 (foglio
  // di stile, nbmTight) e 6 px fra i pulsanti: circa 60 px in meno, senza togliere nulla. Solo al passaggio da e verso
  // la scheda stretta (revisione: chiamata a ogni livello rimetteva le larghezze anche nella MSHV, che ha le sue: tagli
  // a 1024x768)
  if (ui->autoButton->property ("nbmTight").toBool () != narrow)
  {
    bool const small = nbm::isSmallScreen ();
    auto fit = [&] (QPushButton * b, QString const& text, qreal pt, int pad) {
        if (!b) return;
        QFont f = b->font ();
        f.setPointSizeF (pt);
        f.setBold (true);
        int const w = QFontMetrics {f}.horizontalAdvance (text) + pad;
        b->setProperty ("nbmTight", narrow);
        b->style ()->unpolish (b);
        b->style ()->polish (b);
        b->setMinimumWidth (w);
      };
    for (auto * b : {ui->autoButton, ui->stopTxButton, ui->monitorButton, ui->DecodeButton})
      fit (b, b->text (), small ? 8 : 10, narrow ? 12 : small ? 18 : 20);   // come alla costruzione
    fit (ui->tuneButton, tr ("Tune"), 10, narrow ? 12 : 20);
    fit (ui->stopButton, ui->stopButton->text (), 10, narrow ? 12 : 20);
    mk.bigRow->setSpacing (narrow ? 6 : 8);
  }
  // riga info + Tx1-Tx6 sempre visibile, tranne in WSPR (niente QSO)
  bool const rowShown = !mk.wspr;
  if (mk.infoRowW->isHidden () == rowShown) mk.infoRowW->setVisible (rowShown);
  // IC8TEM-Claude (11/12, IZ7NLJ): nella MSHV, volumi in colonna a destra di Tx1-Tx6 con etichetta e valore sulla stessa
  // riga (colonna piu' bassa, niente vuoto sotto il blocco DX); altrove come prima, uno sotto l'altro
  {
    // IC8TEM-Claude (12/12, IC8TEM: «fai entrare anche a 1024x740»): nella MSHV la compattazione 2 e' la versione disegnata da
    // IC8TEM con i volumi di nuovo su due righe (etichetta sopra il cursore): la colonna scende da 186 a 138 px e la scheda da
    // 1050 a circa 1000, quanto basta a 1024 (MS Shell Dlg 2 10). L'altezza non cresce: a destra di Tx1-Tx6 ci sono quattro
    // righe (tre di Tx e quella di Tx CQ). A 1256/1280 resta la 1, con i volumi su una riga come approvato
    bool const msWideLevel = mk.mshvView && !mk.compactView && !mk.jtdxView && !mk.msCard.side && !mk.wspr;
    bool const oneLine = want == 2 && mk.mshvView && !mk.compactView && !(msWideLevel && level == 2);
    auto const d = oneLine ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom;
    for (auto const& c : mk.volLabelCols)
      if (c && c->direction () != d)
        {
          c->setDirection (d);
          c->setSpacing (oneLine ? 6 : 0);
          // nella MSHV le spaziature scendono a 2 px (nbmMshvTighten): lo stacco fra «Vol RX» e «0 dB» e' il rientro
          if (auto * it = c->count () > 1 ? c->itemAt (1) : nullptr)
            if (auto * v = qobject_cast<QLabel *> (it->widget ())) v->setIndent (oneLine ? 6 : -1);
        }
    // IZ7NLJ, versione disegnata da IC8TEM (12/12): nella MSHV larga (compattazioni 0, 1 e 2: la 2 dal 12/12 per 1024) riga 1 divisa fra Tx1-Tx6 e la
    // riga dei pulsanti grandi; barra di livello, Menu' e Watchdog nella riga «TX:» del display MS (se e' nella finestra)
    {
      // (solo con la pagina 0 del tab: con Coda Fox o Salti di banda QSO_controls_widget nel tab sparirebbe)
      bool const mshvWide = mk.mshvView && !mk.compactView && !mk.jtdxView && !mk.msCard.side && !mk.wspr && level <= 2
          && ui->tabWidget->currentIndex () == 0;
      nbmSplitCmdRow1 (mk.cmdHome, ui->QSO_controls_widget, ui->gridLayout_7, findChild<QWidget *> (QStringLiteral ("modeParameterPanel")),
                       findChild<QWidget *> (QStringLiteral ("modeParameterForm")), mk.bigRow, ui->stopButton, mk.row1FormGap, mshvWide);
      // IC8TEM-Claude (12/12, revisione dell'unione 1.10.0): in JTDX e G19 il massimo del tab Tx1-Tx6 e' di fitColumn (sei righe):
      // senza questa protezione FT8 -> WSPR -> FT8 in JTDX (nbmRefreshWspr) lo riportava a tre righe (difetto della voce 98)
      if (!mk.jtdxView && !mk.g19) nbmCapTxTabs (ui->tabWidget, ui->tx1, ui->txb1, mk.txColumn);
      QWidget * const status = m_nbmPing && m_nbmPing->embedded () ? m_nbmPing->findChild<QWidget *> (QStringLiteral ("nbmPingStatus")) : nullptr;
      nbmMsStatusExtras (status, mk.volRow, mk.cmdRow3, ui->cbBypass, mk.msBar, ui->cbMenus, mk.wdLabel, m_nbmWatchdogSpin,
                         mk.msStatusGap1, mk.msStatusGap2, mshvWide && status);
    }
    // IZ7NLJ, seconda parte: nella MSHV, comandi sotto Tx1-Tx6 e scheda larga (compattazioni 0, 1 e 2), la riga 3 in coda
    // alla riga 2; dalla 2 in su (finestre piu' strette) resta sotto, come prima
    nbmCheckCmdJoin (mk.cmdMore, mk.cmdHome, mk.cmdRow2, mk.cmdRow3, m_nbmHuntStatus, mk.cmdJoinGap, mk.mshvView && !mk.compactView && !mk.jtdxView && !mk.msCard.side && !mk.wspr && level <= 2, false);
  }
  mk.compact = level;
  nbmPlaceSideExtra (mk, want == 2 || want == 3);   // voce 111; voce 320: restano sotto i volumi anche sotto Tx1-Tx6
  mk.qsoCard->updateGeometry ();
}

void MainWindow::nbmSetMainArrangement (bool right, bool column)
{
  if (!m_nbmMock || !m_nbmMock->qsoCard || !m_nbmMock->rightLayout || !m_nbmMock->leftLayout) return;
  auto& mk = *m_nbmMock;
  auto * qso = mk.qsoCard.data ();
  // IC8TEM-Claude (4/12, layout 1.3.13): si sposta il riquadro che scorre, con la scheda dentro
  QWidget * const box = qso;   // IC8TEM-Claude (4/12, layout 1.3.13): il riquadro che scorre e' dentro la scheda
  auto * sp = ui->decodes_splitter;
  bool const move = column != mk.txColumn || right != mk.qsoRight;   // solo se cambia: niente ridisegni a vuoto
  if (move && mk.leftCol) mk.leftCol->setUpdatesEnabled (false);
  if (column != mk.txColumn) nbmPlaceTxRows (column);
  if (right != mk.qsoRight)
    {
      auto const before = sp->sizes ();
      if (before.size () == 2 && before[0] > 0 && before[1] > 0) (mk.qsoRight ? mk.sizesRight : mk.sizesLeft) = before;
      bool const hidden = box->isHidden ();
      if (right)
        {
          mk.leftLayout->removeWidget (box);
          mk.rightLayout->insertWidget (1, box, 0);   // sotto Frequenza RX, sopra il riempitivo
        }
      else
        {
          mk.rightLayout->removeWidget (box);
          mk.leftLayout->addWidget (box, 0);
        }
      box->setVisible (!hidden);   // il cambio di genitore lo nasconde
      mk.qsoRight = right;
      if (auto * band = sp->widget (0))
        band->setMinimumWidth (right ? nbmBandPaneMinWidth (ui->decodedTextBrowser, band, mk.bandNarrow) : 0);
      auto const after = right ? mk.sizesRight : mk.sizesLeft;
      if (after.size () == 2 && after[0] > 0 && after[1] > 0)
        sp->setSizes (after);
      else if (right)
        {
          int const tot = std::max (sp->width () - sp->handleWidth (), 2);
          sp->setSizes ({tot * 42 / 100, tot - tot * 42 / 100});   // 42% banda, 58% Frequenza RX e comandi
        }
    }
  // colonna destra vuota (Frequenza RX nascosta in WSPR/FreqCal e scheda a sinistra): via, come prima
  if (mk.rightCol)
    {
      bool const show = !ui->rh_decodes_widget->isHidden () || (right && !qso->isHidden ());
      if (mk.rightCol->isHidden () == show) mk.rightCol->setVisible (show);
    }
  sp->setProperty ("nbmRightCol", right);   // salvata con le misure (NBM/Layout/MainSplitV2Right)
  if (move && mk.leftCol) mk.leftCol->setUpdatesEnabled (true);
}

void MainWindow::nbmPlaceTxRows (bool column)
{
  // IC8TEM-Claude (8/12, vista JTDX): Tx1-Tx6 li sistema la vista (messaggio, pallino, Tx n); uscendo si torna qui
  if (m_nbmMock && (m_nbmMock->jtdxView || m_nbmMock->g19)) return;   // voce 60: anche la colonna G19 della vista compatta
  // IC8TEM-Claude (4/12, layout banda a tutta altezza): Tx1-Tx6 in colonna (1..6) oppure nella griglia
  // 2x3 di prima; si spostano soltanto nella griglia, quindi segnali, scorciatoie Alt+N, pulsanti
  // prossimo/ora e nomi restano quelli di WSJT-X.
  // IC8TEM-Claude (4/12, layout 1.3.13): la pila delle pagine sta sempre a destra di frequenza e
  // orologio (riga nbmQsoInfoRow); qui cambia solo la forma della griglia
  auto * g = ui->gridLayout_6;
  QWidget * const rb[] {ui->txrb1, ui->txrb2, ui->txrb3, ui->txrb4, ui->txrb5, ui->txrb6};
  QWidget * const tb[] {ui->txb1, ui->txb2, ui->txb3, ui->txb4, ui->txb5, ui->txb6};
  QWidget * const tx[] {ui->tx1, ui->tx2, ui->tx3, ui->tx4, ui->tx5, ui->tx6};
  for (int i = 0; i < 6; ++i) {g->removeWidget (rb[i]); g->removeWidget (tb[i]); g->removeWidget (tx[i]);}
  for (int c = 0; c < 8; ++c) g->setColumnStretch (c, 0);
  for (int r = 0; r < 8; ++r) g->setRowStretch (r, 0);
  // in colonna il messaggio deve leggersi tutto
  // IC8TEM-Claude (4/12, layout 1.3.12 corretto): minimo = un rapporto tipico «JL2TAW IC8TEM R-15»
  // piu' la cornice del campo (prima «CQ DX IK0ABC JN61» + 24 px)
  // IC8TEM-Claude (4/12, layout 1.3.12 corretto): la cornice vera la calcola lo stile (foglio di stile:
  // padding 8+8, bordo 1+1, piu' i 2+2 px interni di QLineEdit), mai meno di 24 px
  int minTx = 90;
  if (column)
    {
      int const textW = QFontMetrics {ui->tx1->font ()}.horizontalAdvance (QStringLiteral ("JL2TAW IC8TEM R-15"));
      QStyleOptionFrame opt;
      opt.initFrom (ui->tx1);
      opt.lineWidth = ui->tx1->hasFrame () ? ui->tx1->style ()->pixelMetric (QStyle::PM_DefaultFrameWidth, &opt, ui->tx1) : 0;
      opt.midLineWidth = 0;
      QMargins const tm = ui->tx1->textMargins ();
      int const styled = ui->tx1->style ()->sizeFromContents (QStyle::CT_LineEdit, &opt,
                             QSize {textW + 4 + tm.left () + tm.right () + 1, ui->tx1->fontMetrics ().height ()}, ui->tx1).width ();
      minTx = std::max (styled, textW + 24);
    }
  for (int i = 0; i < 6; ++i)
    {
      int const row = column ? i : i / 2;
      int const col = column ? 0 : (i % 2) * 3;
      g->addWidget (rb[i], row, col);
      g->addWidget (tb[i], row, col + 1);
      g->addWidget (tx[i], row, col + 2);
      tx[i]->setMinimumWidth (minTx);   // finestre strette: i messaggi si accorciano, non si sovrappongono
      if (m_nbmMock && m_nbmMock->msCard.side) tx[i]->setFixedWidth (nbm::mshvMsTxFieldWidth (ui->tx1));   // voce 95
    }
  g->setColumnStretch (2, 1);
  if (!column) g->setColumnStretch (5, 1);
  g->setRowStretch (column ? 6 : 3, 1);   // il pulsante va nella finestra Altri comandi
  if (m_nbmMock) m_nbmMock->txColumn = column;
  nbmCapTxTabs (ui->tabWidget, ui->tx1, ui->txb1, column);
  ui->controls_stack_widget->adjustSize ();
  if (m_nbmMock && m_nbmMock->qsoCard) m_nbmMock->qsoCard->updateGeometry ();
}

void MainWindow::nbmArrangeMenus ()
{
  // Barra dei menu del bozzetto: File, Configurazione, Vista, Decodifica, Strumenti, Aiuto.
  // Salva va dentro File; Modo e Filtri dentro Decodifica (i modi sono anche nella fascia Modo).
  auto * mb = menuBar ();
  if (!mb) return;
  ui->menuFile->setTitle (tr ("&File"));
  ui->menuConfig->setTitle (tr ("&Configuration"));
  // configurazione unica (richiesta IC8TEM 29/11): niente menu delle configurazioni multiple;
  // per piu' radio si aprono piu' istanze, ciascuna con -r <radio> e le sue impostazioni
  mb->removeAction (ui->menuConfig->menuAction ());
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
      // (30/11) le voci di «Filtri» stanno nella finestra Filtri, non piu' in un menu a tendina
      ui->menuDecode->insertSeparator (decActs.first ());
    }
  else
    {
      ui->menuDecode->addMenu (ui->menuMode);
    }

  // menù «Accessories»: contenitore unico degli accessori (mappa approvata IC8TEM 3/12),
  // con sottomenù tematici FT8/FT4, EME, Aircraft scatter, Chat & Cluster, Finestre. Le voci
  // erano sparse fra Vista, Decodifica e Strumenti. Il sottomenù FT8/FT4 raccoglie gli
  // assistenti operativi del modo (FT8 Activity, Multi Answer, liste Ricercati/W&P).
  m_nbmFt8Menu = new QMenu {tr ("FT8/FT4"), this};
  m_nbmAccMenu = new QMenu {tr ("&Accessories"), this};
  mb->insertMenu (ui->menuTools->menuAction (), m_nbmAccMenu);   // tra Decodifica e Strumenti
  m_nbmAccMenu->addMenu (m_nbmFt8Menu);
  m_nbmEmeMenu      = m_nbmAccMenu->addMenu (tr ("EME"));
  m_nbmAircraftMenu = m_nbmAccMenu->addMenu (tr ("Aircraft scatter"));
  m_nbmChatMenu     = m_nbmAccMenu->addMenu (tr ("Chat && Cluster"));
  m_nbmWinMenu      = m_nbmAccMenu->addMenu (tr ("Windows"));

  // Le azioni nbm (aircraft, KST, cluster, EME, finestra Locatori, WSPR) si agganciano
  // da sole ai sottomenù nelle rispettive nbmSetup*, chiamate dopo questa funzione.
  // Qui sposto solo le voci che la .ui aveva messo nel menù «Vista».
  auto moveFromView = [this] (QAction * a, QMenu * to) {
      if (a && to) { ui->menuView->removeAction (a); to->addAction (a); }
    };
  moveFromView (ui->actionAstronomical_data, m_nbmEmeMenu);
  moveFromView (ui->actionEcho_Graph,        m_nbmEmeMenu);
  moveFromView (ui->actionActiveStations,    m_nbmWinMenu);
  moveFromView (ui->actionMessage_averaging, m_nbmWinMenu);
  moveFromView (ui->contest_log_action,      m_nbmWinMenu);
  moveFromView (ui->fox_log_action,          m_nbmWinMenu);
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
      // bozzetto: niente pallini; il messaggio successivo ha il riquadro evidenziato,
      // clic su TxN = trasmetti subito, clic destro su TxN = prossimo da trasmettere
      rb[i]->hide ();
      tb[i]->setToolTip (tr ("Click: transmit this message now · Right-click: next message to transmit"));
      tb[i]->setContextMenuPolicy (Qt::CustomContextMenu);
      auto * radio = qobject_cast<QAbstractButton *> (rb[i]);
      connect (tb[i], &QWidget::customContextMenuRequested, radio, [radio] {radio->click ();});
      auto * field = tx[i];
      auto mark = [field] (bool on) {
          field->setProperty ("nbmNext", on);
          field->style ()->unpolish (field);
          field->style ()->polish (field);
        };
      connect (radio, &QAbstractButton::toggled, field, mark);
      mark (radio->isChecked ());
      if (auto * b = qobject_cast<QAbstractButton *> (tb[i])) b->setText (QString {"Tx&%1"}.arg (i + 1));
    }
  g->setColumnMinimumWidth (3, 0);
  g->setHorizontalSpacing (6);
  g->setVerticalSpacing (6);
  ui->genStdMsgsPushButton->setText (tr ("Generate standard messages"));
  // IC8TEM-Claude (4/12, layout banda a tutta altezza): la posizione nella griglia (2x3 o colonna)
  // la decide nbmPlaceTxRows; qui solo l'impostazione una tantum (collegamenti, testi, fumetti)
  nbmPlaceTxRows (false);
  // Tab: Tx1, messaggio 1, Tx2, messaggio 2 ... Tx6, messaggio 6 (vale per griglia e colonna)
  for (int i = 0; i < 6; ++i)
    {
      QWidget::setTabOrder (tb[i], tx[i]);
      if (i < 5) QWidget::setTabOrder (tx[i], tb[i + 1]);
    }
  ui->tabWidget->tabBar ()->hide ();   // le pagine si scelgono da Altri comandi
}

// IC8TEM-Claude (7/12, IC8TEM: «studia un modo per revisionare il file ini, che poi diviene operativo quando si
// installa una versione nuova»; «anche chi aggiorna da file vecchi»). Regole in widgets/NbmDefaults.hpp.
// Una volta per revisione: copia dell'ini, voci applicate (colori delle due serie, caselle, chiavi NBM/...),
// NBM/Defaults/Applied/<chiave> per sapere poi se l'operatore le ha cambiate, elenco mostrato una volta.
void MainWindow::nbmApplyDefaults ()
{
  QFile in {QStringLiteral (":/nbm/defaults/nbmodes-defaults.ini")};
  if (!in.open (QIODevice::ReadOnly | QIODevice::Text)) return;
  auto const file = nbm::defaults::parse (QString::fromUtf8 (in.readAll ()));
  int const done = m_settings->value ("NBM/Defaults/Revision", 0).toInt ();
  if (file.revision <= done) return;
  for (auto const& e : file.errors) LOG_WARN ("Impostazioni di serie: riga non capita " << e.toStdString ());
  m_settings->sync ();
  {
    auto const ini = m_settings->fileName ();
    auto const copy = ini + QStringLiteral (".prima-di-serie-r%1").arg (file.revision);
    if (!QFile::exists (copy) && QFile::copy (ini, copy))
      LOG_INFO ("Impostazioni di serie: copia dell'ini in " << QFileInfo {copy}.fileName ().toStdString ());
  }
  auto const theme = m_settings->value ("NBM/Theme", nbm::defaultThemeName ()).toString ();
  bool const liveDark = theme == "Notte" || theme == "Nero" || theme == "Scia meteorica";
  using Items = DecodeHighlightingModel::HighlightItems;
  Items sets[2];
  sets[liveDark] = m_config.decode_highlighting ().items ();
  {
    auto const stored = m_settings->value (nbm::notifyColors::setKey (!liveDark) + "Items").value<Items> ();
    sets[!liveDark] = !stored.isEmpty () ? nbm::notifyColors::withColors (sets[liveDark], stored)
      : nbm::notifyColors::withPreset (sets[liveDark], DecodeHighlightingModel::nbm_color_preset (!liveDark));
  }
  auto const me = QMetaEnum::fromType<DecodeHighlightingModel::Highlight> ();
  QStringList changed;
  for (auto const& e : file.entries)
    {
      QVariant const want = nbm::defaults::typed (e.value);
      QString const appliedKey = QStringLiteral ("NBM/Defaults/Applied/") + e.key;
      QVariant const last = m_settings->value (appliedKey);
      auto const parts = e.key.split (QLatin1Char ('.'));
      QVariant current;
      std::function<void ()> apply;
      if (parts.size () >= 3 && parts[0] == QLatin1String ("colore"))
        {
          bool const dark = parts[1] == QLatin1String ("scuro");
          if (parts.size () == 3)
            {
              // colore.<serie>.Lavorato / AltriStandard
              bool const worked = parts[2] == QLatin1String ("Lavorato");
              QString const setKey = nbm::notifyColors::setKey (dark) + (worked ? "WorkedColor" : "OtherStdColor");
              QString const liveKey = worked ? QStringLiteral ("NBM/WorkedColor") : QStringLiteral ("NBM/Notify/OtherStdColor");
              current = m_settings->value (dark == liveDark ? liveKey : setKey);
              apply = [=] {
                  m_settings->setValue (setKey, want);
                  if (dark == liveDark) m_settings->setValue (liveKey, want);
                };
            }
          else
            {
              bool ok = false;
              int const t = me.keyToValue (parts[2].toLatin1 ().constData (), &ok);
              if (!ok) {LOG_WARN ("Impostazioni di serie: tipo sconosciuto " << e.key.toStdString ()); continue;}
              bool const bg = parts.value (3) != QLatin1String ("testo");
              for (auto const& i : sets[dark])
                if (int (i.type_) == t)
                  {
                    auto const& b = bg ? i.background_ : i.foreground_;
                    if (b.style () != Qt::NoBrush) current = b.color ();
                  }
              apply = [=, &sets] {
                  for (auto& i : sets[dark])
                    if (int (i.type_) == t) (bg ? i.background_ : i.foreground_) = QBrush {want.value<QColor> ()};
                };
            }
        }
      else if (parts.size () == 2 && parts[0] == QLatin1String ("acceso"))
        {
          bool ok = false;
          int const t = me.keyToValue (parts[1].toLatin1 ().constData (), &ok);
          if (!ok) {LOG_WARN ("Impostazioni di serie: tipo sconosciuto " << e.key.toStdString ()); continue;}
          for (auto const& i : sets[liveDark]) if (int (i.type_) == t) current = i.enabled_;
          apply = [=, &sets] {
              for (int d : {0, 1}) for (auto& i : sets[d]) if (int (i.type_) == t) i.enabled_ = want.toBool ();
            };
        }
      else
        {
          current = m_settings->value (e.key);
          apply = [=] {m_settings->setValue (e.key, want);};
        }
      if (!nbm::defaults::shouldApply (e, current, last)) continue;
      if (!current.isValid () || !nbm::defaults::same (current, want))
        changed << QStringLiteral ("%1 = %2").arg (e.key, e.value);
      apply ();
      m_settings->setValue (appliedKey, want);
    }
  sets[0] = nbm::notifyColors::noWhiteText (sets[0]);   // tema chiaro: testo nero sulle righe colorate
  m_config.nbm_set_decode_items (QVariant::fromValue (sets[liveDark]));
  m_settings->setValue (nbm::notifyColors::setKey (liveDark) + "Items", QVariant::fromValue (sets[liveDark]));
  m_settings->setValue (nbm::notifyColors::setKey (!liveDark) + "Items", QVariant::fromValue (sets[!liveDark]));
  m_settings->setValue ("NBM/Defaults/Revision", file.revision);
  nbm::NotifyPage::loadRules (m_settings);
  nbmApplyWorkedStyle ();
  LOG_INFO ("Impostazioni di serie: revisione " << file.revision << " applicata, " << changed.size () << " voci cambiate");
  for (auto const& c : changed) LOG_INFO ("  " << c.toStdString ());
  if (!changed.isEmpty ())
    QTimer::singleShot (1500, this, [this, changed, rev = file.revision] {
        QMessageBox box {QMessageBox::Information, tr ("Standard settings"),
                         tr ("Revision %1 of the standard settings has been applied: %2 items changed (colours and choices "
                             "of the Notifications tab). A copy of the previous settings file was kept next to it.")
                           .arg (rev).arg (changed.size ()), QMessageBox::Ok, this};
        box.setDetailedText (changed.join (QLatin1Char ('\n')));
        box.exec ();
      });
}

void MainWindow::nbmApplyDecodeColors (QString const& theme)
{
  // colori del bozzetto Colori.dc, una volta per tipo di tema: le modifiche fatte poi
  // dall'utente in Impostazioni › Colori restano finche' non si passa da tema chiaro a scuro
  if (nbm::themeStyleSheet (theme).isEmpty ()) return;   // "WSJT-X classico": colori di WSJT-X
  bool const dark = theme == "Notte" || theme == "Nero" || theme == "Scia meteorica";
  // v5 (1/12, IC8TEM: «colori solo per le cose da lavorare, altrimenti e' un arlecchino»): colori solo sulle
  // righe lavorabili (CQ, 73, chi mi chiama), «nuovo nominativo» spento, gia' lavorato senza sfondo (solo barrato)
  QString const want = dark ? QStringLiteral ("scuro-v6") : QStringLiteral ("chiaro-v6");
  auto const had = m_settings->value ("NBM/DecodeColors").toString ();
  if (had == want) return;
  // IC8TEM-Claude (7/12, IC8TEM: «con tema chiaro il colore del testo delle decodifiche deve essere nero e non
  // bianco»): v6 = stesso tema di prima: solo via il testo bianco sul tema chiaro, i colori scelti restano
  if (had == (dark ? QStringLiteral ("scuro-v5") : QStringLiteral ("chiaro-v5")))
    {
      if (!dark) m_config.nbm_set_decode_items (QVariant::fromValue (nbm::notifyColors::noWhiteText (m_config.decode_highlighting ().items ())));
      m_settings->setValue ("NBM/DecodeColors", want);
      LOG_INFO ("Colori v6: " << (dark ? "tema scuro, niente da cambiare" : "tema chiaro, testo delle righe colorate nero"));
      return;
    }
  // IC8TEM-Claude (7/12, due serie di colori come JTDX): passando da chiaro a scuro (o viceversa) la serie in uso
  // si salva per il suo tema e si ricarica quella salvata del tema nuovo (se c'e'), altrimenti i colori di serie
  if (had.startsWith (dark ? QLatin1String ("chiaro") : QLatin1String ("scuro")))
    {
      {
        auto leaving = m_config.decode_highlighting ().items ();
        if (!(had.endsWith ("-v6")) && dark) leaving = nbm::notifyColors::noWhiteText (leaving);   // chiaro-v5: via il bianco
        m_settings->setValue (nbm::notifyColors::setKey (!dark) + "Items", QVariant::fromValue (leaving));
      }
      m_settings->setValue (nbm::notifyColors::setKey (!dark) + "WorkedColor", m_settings->value ("NBM/WorkedColor"));
      m_settings->setValue (nbm::notifyColors::setKey (!dark) + "OtherStdColor", m_settings->value ("NBM/Notify/OtherStdColor"));
      auto const stored = m_settings->value (nbm::notifyColors::setKey (dark) + "Items").value<DecodeHighlightingModel::HighlightItems> ();
      if (!stored.isEmpty ())
        {
          m_config.nbm_set_decode_items (QVariant::fromValue (nbm::notifyColors::withColors (m_config.decode_highlighting ().items (), stored)));
          for (char const * k : {"WorkedColor", "OtherStdColor"})
            {
              auto const v = m_settings->value (nbm::notifyColors::setKey (dark) + k);
              auto const dst = QString {k} == QLatin1String ("WorkedColor") ? QStringLiteral ("NBM/WorkedColor") : QStringLiteral ("NBM/Notify/OtherStdColor");
              if (v.isValid ()) m_settings->setValue (dst, v); else m_settings->remove (dst);
            }
          m_settings->setValue ("NBM/DecodeColors", want);
          LOG_INFO ("Colori: ricaricata la serie salvata del tema " << (dark ? "scuro" : "chiaro"));
          return;
        }
    }
  if (!had.endsWith ("-v5") && !had.endsWith ("-v6"))
    {
      m_settings->setValue ("NBM/ColorEveryLine", false);
      m_settings->setValue ("NBM/WorkedBackground", false);
      m_settings->setValue ("NBM/WorkedStrike", true);
      LOG_INFO ("Colori v5: solo le righe da lavorare, nuovo nominativo spento, gia' lavorato solo barrato");
    }
  m_config.apply_nbm_decode_colors (dark);
  m_settings->setValue ("NBM/DecodeColors", want);
}

void MainWindow::nbmApplyWorkedStyle ()
{
  auto& st = nbm::workedStyle ();
  auto const theme = m_settings->value ("NBM/Theme", nbm::defaultThemeName ()).toString ();
  bool const dark = theme == "Notte" || theme == "Nero" || theme == "Scia meteorica";
  st.everyLine = m_settings->value ("NBM/ColorEveryLine", false).toBool ();
  st.background = m_settings->value ("NBM/WorkedBackground", false).toBool ();
  st.strike = m_settings->value ("NBM/WorkedStrike", true).toBool ();
  st.underline = !st.strike && m_settings->value ("NBM/WorkedUnderline", false).toBool ();
  // colore del «gia' lavorato» scelto nella scheda Notifiche; predefinito del bozzetto JTDX (30/11)
  st.color = m_settings->value ("NBM/WorkedColor").value<QColor> ();
  if (!st.color.isValid ()) st.color = dark ? QColor {0x26, 0x26, 0x26} : QColor {0xe8, 0xe8, 0xe8};
  if (ui->actionHideB4->isChecked () != m_settings->value ("NBM/HideWorked", ui->actionHideB4->isChecked ()).toBool ())
    ui->actionHideB4->trigger ();
  st.pskUnderline = m_settings->value ("NBM/PskUnderline", true).toBool ();
  st.lotwMark = m_settings->value ("NBM/LotwMark", true).toBool ();
  st.pskMark = qBound (0, m_settings->value ("NBM/PskMark", 0).toInt (), 2);
  // IC8TEM-Claude (4/12, C13): voci JTDX della scheda Notifiche (colore «altro messaggio standard»,
  // testo/sfondo invertiti, segni a fine riga, sigla AP nascosta)
  st.otherStd = m_settings->value ("NBM/Notify/OtherStdColor").value<QColor> ();
  if (!st.otherStd.isValid ()) st.otherStd = dark ? QColor {0x96, 0xac, 0xa2} : QColor {0x80, 0x80, 0x80};
  st.inverse = m_settings->value ("NBM/Notify/Inverse", false).toBool ();
  // IC8TEM-Claude (7/12, JTDX rc9: «Show DX Country Name/Prefix in message with My Call in message color»)
  st.showDx = m_settings->value ("NBM/Notify/ShowDx", false).toBool ();
  for (auto const& i : m_config.decode_highlighting ().items ())
    if (i.type_ == DecodeHighlightingModel::Highlight::MyCall && i.foreground_.style () != Qt::NoBrush) st.myCallColor = i.foreground_.color ();
  st.markMyCall = m_settings->value ("NBM/Notify/MarkMyCall", true).toBool ();
  st.markPartner = st.markMyCall && m_settings->value ("NBM/Notify/MarkQsoPartner", false).toBool ();
  st.hideHint = m_settings->value ("NBM/Notify/HideHint", false).toBool ();
  // IC8TEM-Claude (8/12, log 1.4.1: «altri false» con MarkOtherStd acceso): il segno vale anche senza «colora
  // ogni riga» (spento di serie), come in JTDX: le novita' dei rapporti finiscono nel carattere di controllo
  st.markOther = m_settings->value ("NBM/Notify/MarkOtherStd", false).toBool ();
  // N2 (30/11 sera, IC8TEM): in aria le righe segnate dubbie erano troppe e, controllate, buone:
  // la regola e' tolta. La rete resta solo nel registro (righe «N2 DUBBIA») per riaddestrarla sui dati veri.
  // IC8TEM-Claude (11/12, voce 11, IC8TEM: «Decodifica giudicata falsa (N2/N5): SEGNARLA, NON TOGLIERLA»): il modo
  // «nasconde» non c'e' piu'. Si segna (grigio con ⚠) solo quando i pesi vengono dal riaddestramento sui WAV veri
  // (tools/n2/LEGGIMI.md, n2::kTrainedOnReal); con i pesi delle simulazioni resta solo il registro (revisione)
  st.n2Mode = nbm::n2TrainedOnReal () ? 1 : 0;
  if (m_nbmPsk)
    {
      m_nbmPsk->setMyCall (m_config.my_callsign ());
      m_nbmPsk->setEnabled (st.pskUnderline && !m_config.my_callsign ().isEmpty ());
      nbmDm4xApply (st.pskUnderline);   // IC8TEM-Claude (8/12): DM4X insieme a PSKReporter
    }
  // #9: la validazione su richiesta vive sotto lo stesso permesso di lettura PSKReporter della C8
  if (m_nbmPskVal) m_nbmPskVal->setEnabled (st.pskUnderline);
  LOG_INFO ("Colori: tutte le righe " << st.everyLine << ", gia' lavorato sfondo " << st.background
            << " barrato " << st.strike << " sottolineato " << st.underline
            << ", altri messaggi " << st.otherStd.name ().toStdString () << " inverso " << st.inverse
            << " segni rosso " << st.markMyCall << " blu " << st.markPartner
            << " altri " << st.markOther << " niente sigla AP " << st.hideHint);
}

// IC8TEM-Claude (6/12, voce 9c): decoder MSK144 che lavorano davvero, dalla scelta del menu e dal PC
void MainWindow::nbmApplyMskDecoders (char const * why)
{
  auto const eff = nbm::mskEffective (nbm::MskDecoders (m_nbmMskChoice), m_nbmMskSlow);
  bool const dual = eff == nbm::MskDecoders::Both;
  bool const mshvOnly = eff == nbm::MskDecoders::Mshv;
  bool const changed = dual != m_nbmMsk144Dual || mshvOnly != m_nbmMsk144MshvOnly;
  m_nbmMsk144Dual = dual;
  m_nbmMsk144MshvOnly = mshvOnly;
  if (m_nbmPing && m_nbmMshv && m_nbmPing->msMode () == "MSK144")
    {
      if (dual || mshvOnly) m_nbmMshv->setMode ("MSK144");
      else m_nbmMshv->release ();
    }
  if (changed || QLatin1String {why} == QLatin1String {"avvio"})
    LOG_INFO ("Decoder MSK144 (" << why << "): scelta " << nbm::mskDecodersKey (nbm::MskDecoders (m_nbmMskChoice)).toStdString ()
              << ", PC " << (m_nbmMskSlow ? "lento" : "veloce") << " (" << nbm::cpuCount () << " core, mskrtd "
              << int (m_nbmMskLoad * 100 + 0.5) << "%) -> "
              << (dual ? "WSJT-X + MSHV" : mshvOnly ? "solo MSHV" : "solo WSJT-X"));
}

bool MainWindow::nbmIsMsMode () const
{
  return m_mode == "MSK144" || m_mode == "FSK441" || m_mode == "JTMS" || m_mode == "ISCAT"
    || m_mode == "JT6M" || m_mode == "MSKMS";
}

void MainWindow::nbmLevel (float db, float peakDb)
{
  // 1.0.3 (suggerimento d'ascolto 3, scelto il 1/12 23:50): spia del livello audio nel riquadro Stato,
  // media di qualche secondo; colore e consiglio cambiano solo quando cambia la fascia (anche nel registro)
  if (m_nbmMock && m_nbmMock->statusAudio)
    {
      auto& mk = *m_nbmMock;
      mk.audioAvg = mk.audioAvg < 0 ? db : 0.9f * mk.audioAvg + 0.1f * db;
      float const a = mk.audioAvg;
      int const st = (a < 10.f) ? 0 : (a < 20.f) ? 1 : (peakDb >= 85.f || a > 65.f) ? 4 : (a > 45.f) ? 3 : 2;
      if (st != mk.audioState)
        {
          static char const * const col[] = {"#d93025", "#d98a00", "#139650", "#d98a00", "#d93025"};
          QString const advice[] = {tr ("too low: raise the receiver or sound card level"),
                                    tr ("low: a little more level would help"),
                                    tr ("OK"),
                                    tr ("high: lower it a little"),
                                    tr ("too high: overload, lower the level")};
          mk.statusAudio->setText (QString {"<b style='color:%1'>● %2 dB</b> · %3"}.arg (col[st]).arg (int (a + 0.5)).arg (advice[st].toHtmlEscaped ()));
          if (mk.audioState >= 0)
            LOG_INFO ("AUDIO livello " << int (a + 0.5) << " dB (picco " << int (peakDb + 0.5) << "): " << advice[st].toStdString ());
          mk.audioState = st;
        }
      else if (int (a + 0.5) != mk.statusAudio->property ("db").toInt ())
        {
          auto t = mk.statusAudio->text ();
          t.replace (QRegularExpression {"● -?\\d+ dB"}, QStringLiteral ("● %1 dB").arg (int (a + 0.5)));
          mk.statusAudio->setText (t);
        }
      mk.statusAudio->setProperty ("db", int (a + 0.5));
    }
  if (m_nbmMock) m_nbmMock->lastDb = db;
  if (m_nbmMock && m_nbmMock->wsprLevel && m_nbmMock->wsprLevel->isVisible ()) m_nbmMock->wsprLevel->update ();
  if (!m_nbmMock || !m_nbmMock->msBar || !m_nbmMock->msBar->isVisible ()) return;
  // 0 dB della barra MS = 30 dB della scala di WSJT-X (rumore di fondo consigliato)
  m_nbmMock->msBar->set (db - 30.f, peakDb - 30.f);
}

void MainWindow::nbmTciAgcFeed (float db, float peakDb)
{
  // IC8TEM-Claude (9/12, voce 91, proposta di IZ0JNY): «Consenti a NBMODES di regolare l'AGC».
  // Solo con la radio TCI collegata e la spunta accesa; la decisione è in Audio/NbmTciAgc.hpp:
  // media del periodo, isteresi attorno a 30 dB, un passo ogni N periodi, periodi con TX scartati.
  bool const enabled = m_config.tci_auto_agc () && m_config.is_transceiver_online () && !m_diskData;
  if (m_ihsym < m_nbmTciAgcIhsym)   // m_ihsym riparte: è finito un periodo
    {
      int const step = nbm::tciagc::endPeriod (m_nbmTciAgc, nbm::tciagc::Params {}, enabled);
      if (step)
        {
          LOG_INFO ("AGC TCI (voce 91): livello medio fuori fascia, passo " << step << " dB");
          m_config.transceiver_rx_gain_step (step);
        }
    }
  m_nbmTciAgcIhsym = m_ihsym;
  if (enabled) nbm::tciagc::feed (m_nbmTciAgc, db, peakDb, m_transmitting || m_tune || g_iptt == 1);
}

QString MainWindow::nbmVerifyCall3 () const
{
  // verifica generale di CALL3.TXT con le regole di LIVETROPOVHF: righe NOMINATIVO,LOCATORE,...;
  // nominativo valido, locatore a 4 o 6 caratteri, nessun nominativo ripetuto
  QDir data {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
  QFile f {data.absoluteFilePath ("CALL3.TXT")};
  if (!f.open (QIODevice::ReadOnly | QIODevice::Text)) return tr ("CALL3.TXT not found");
  int entries = 0, badCall = 0, badGrid = 0, dupes = 0, noGrid = 0;
  QSet<QString> seen;
  QRegularExpression const grid {"^[A-R]{2}[0-9]{2}([A-X]{2})?$", QRegularExpression::CaseInsensitiveOption};
  while (!f.atEnd ())
    {
      auto const line = QString::fromLatin1 (f.readLine ()).trimmed ();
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

// IC8TEM-Claude (10/12, voce 112): ora UTC usata dall'auto-mercoledi' e dalla fine orario. In modalita' di prova
// (--test-mode) NBM_FT8ACT_NOW=<data e ora ISO UTC> la finge, per provare mercoledi' e giovedi' a qualsiasi ora.
QDateTime MainWindow::nbmFt8ActivityNow () const
{
  if (QStandardPaths::isTestModeEnabled () && qEnvironmentVariableIsSet ("NBM_FT8ACT_NOW"))
    {
      auto t = QDateTime::fromString (qEnvironmentVariable ("NBM_FT8ACT_NOW"), Qt::ISODate);
      if (t.isValid ()) {t.setTimeSpec (Qt::UTC); return t;}
    }
  return QDateTime::currentDateTimeUtc ();
}

QDate MainWindow::nbmFt8ActivityEvening () const
{
  // le foto di prova (NBM_TEST_GUI) senza data finta trattano oggi come serata, come prima della voce 112
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && !qEnvironmentVariableIsSet ("NBM_FT8ACT_NOW"))
    return nbmFt8ActivityNow ().date ();
  return nbm::ft8activity::eveningDate (nbmFt8ActivityNow (), nbmActivityDay (),
                                        QTime::fromString (m_settings->value ("NBM/Activity/StartUtc", "17:00").toString (), "HH:mm"),
                                        QTime::fromString (m_settings->value ("NBM/Activity/EndUtc", "21:00").toString (), "HH:mm"));
}

// IC8TEM-Claude (10/12, voce 112): auto-mercoledi' sull'unico comando. All'avvio e ogni minuto (timer in
// nbmSetupAircraft): se l'operatore l'ha lasciato acceso e oggi c'e' la serata, il comando si accende da solo
// (anche col programma rimasto aperto da martedi'); all'avvio di un altro giorno si spegne per oggi senza
// salvare, con un avviso. Una serata chiusa con «Stop a fine orario» non si riaccende.
void MainWindow::nbmFt8ActivityAuto (bool startup)
{
  if (!m_nbmFt8Activity) return;
  QDate const evening = nbmFt8ActivityEvening ();
  bool const savedOn = m_settings->value ("NBM/Ft8Activity", false).toBool ();
  switch (nbm::ft8activity::autoStep (savedOn, m_nbmFt8Activity->isChecked (), startup, evening, m_nbmFt8ActivityOffEvening))
    {
    case nbm::ft8activity::Step::On:
      LOG_INFO ("FT8 Activity: serata del " << evening.toString (Qt::ISODate).toStdString () << ", comando acceso da solo"
                << (startup ? " all'avvio" : ""));
      nbmSetFt8Activity (true, false);
      m_nbmFt8ActivityByAuto = true;
      if (!startup) showStatusMessage (tr ("FT8 Activity on"));
      break;
    case nbm::ft8activity::Step::OffForToday:
      {
        QDate const today = nbmFt8ActivityNow ().date ();
        nbmFt8ActivityOffForEvening (today);
        LOG_INFO ("FT8 Activity: oggi non e' il giorno dell'attivita', spenta per oggi senza salvare (torna da sola la prossima serata)");
        QTimer::singleShot (6000, this, [this, today] {
            QMessageBox::information (this, tr ("FT8 Activity is a Wednesday event"),
              tr ("Today is %1, not Wednesday, so FT8 Activity has been turned off — Multi Answer can use all its slots again. "
                  "It will switch back on automatically next Wednesday.")
                .arg (QLocale {}.dayName (today.dayOfWeek ())));
          });
      }
      break;
    case nbm::ft8activity::Step::None:
      // spento dall'operatore, gia' acceso, serata chiusa, o acceso a mano in un altro giorno: niente
      break;
    }
}

// IC8TEM-Claude (10/12, voce 112): spegne il comando per questa serata SENZA salvare (NBM/Ft8Activity resta
// accesa, cosi' la prossima serata riparte da sola). Tutto quello che il comando accende si spegne: spunta (con
// QSignalBlocker, niente «triggered» e niente nbmSetFt8Activity), gia' lavorato di nuovo dal log completo,
// tabellone e scheda, 1 slot del Multi Answer (legge la spunta).
void MainWindow::nbmFt8ActivityOffForEvening (QDate evening)
{
  m_nbmFt8ActivityOffEvening = evening;
  bool const wasOn = m_nbmFt8Activity && m_nbmFt8Activity->isChecked ();
  if (m_nbmFt8Activity && wasOn) {QSignalBlocker b {m_nbmFt8Activity}; m_nbmFt8Activity->setChecked (false);}
  m_nbmActActive = false;
  if (m_nbmActCard) m_nbmActCard->setVisible (false);
  if (wasOn)
    {
      nbm::setWorkedCutoffUtc ({});
      m_logBook.rescan ();
    }
}

void MainWindow::nbmSetFt8Activity (bool on, bool ask)
{
  // IC8TEM-Claude (10/12, voce 112): la spunta segue sempre lo stato, senza segnali (il comando e' collegato a
  // «triggered», e cosi' nemmeno un collegamento a «toggled» aggiunto dopo potrebbe farlo ripartire)
  if (m_nbmFt8Activity && m_nbmFt8Activity->isChecked () != on)
    {
      QSignalBlocker b {m_nbmFt8Activity};
      m_nbmFt8Activity->setChecked (on);
    }
  m_nbmFt8ActivityByAuto = false;   // nbmFt8ActivityAuto lo rimette a true dopo la sua accensione
  if (on)
    {
      auto cutoff = m_settings->value ("NBM/Ft8ActivityCutoff").toDateTime ();
      // IC8TEM-Claude (6/12, revisione; 10/12 voce 112): alla ripartenza automatica l'inizio salvato e' della serata
      // precedente: si porta all'inizio di questa serata dalle Opzioni (StartUtc, UTC). Prima si leggeva la chiave
      // NBM/Activity/Start, in ora locale, che dall'8/12 non scrive piu' nessuno.
      if (!ask)
        {
          auto const evening = nbmFt8ActivityEvening ();
          auto const start = QTime::fromString (m_settings->value ("NBM/Activity/StartUtc", "17:00").toString (), "HH:mm");
          auto const moved = nbm::ft8activity::autoCutoff (cutoff, evening, start);
          if (moved != cutoff)
            {
              cutoff = moved;
              m_settings->setValue ("NBM/Ft8ActivityCutoff", cutoff);
              LOG_INFO ("FT8 Activity: inizio serata portato a " << cutoff.toString (Qt::ISODate).toStdString ());
            }
        }
      if (ask || !cutoff.isValid ())
        {
          QDialog dlg {this};
          dlg.setWindowTitle (tr ("FT8 Activity"));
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
              // IC8TEM-Claude (6/12; 10/12 voce 112): annullato = spento come dal menu; la spunta la toglie
              // nbmSetFt8Activity stessa, senza segnali
              nbmSetFt8Activity (false, false);
              return;
            }
          cutoff = edit->dateTime ().toUTC ();
          m_settings->setValue ("NBM/Ft8ActivityCutoff", cutoff);
        }
      nbm::setWorkedCutoffUtc (cutoff);
      m_settings->setValue ("NBM/Ft8Activity", true);
      // IC8TEM-Claude (6/12, audit 3/12 #4: «FT8 Activity ON spegne la Caccia»): prima lo faceva solo la
      // voce doppia del tabellone, tolta con la voce 112
      if (m_nbmHuntOn) nbmHuntSet (false, tr ("FT8 Activity"));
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
          MessageBox::information_message (this, tr ("FT8 Activity"), summary.join ('\n'));
        }
    }
  else
    {
      nbm::setWorkedCutoffUtc ({});
      m_settings->setValue ("NBM/Ft8Activity", false);
      LOG_INFO ("FT8 Activity spenta: log completo di nuovo");
      m_logBook.rescan ();
    }
  // Unificazione (3/12; 10/12 voce 112): l'unico comando «FT8 Activity» guida anche il tabellone #19
  // (punteggio) e la sua scheda. NBM/Activity/On non si legge piu': resta scritta come copia per le versioni vecchie.
  m_nbmActActive = on;
  m_settings->setValue ("NBM/Activity/On", on);
  if (on) m_nbmFt8ActivityOffEvening = {};   // riacceso a mano dopo una fine orario: la serata torna sua
  if (m_nbmActCard) m_nbmActCard->setVisible (on);
  if (on) nbmActivityRefresh ();
}

void MainWindow::nbmRunSelfTest (bool interactive)
{
  // Ogni riga va nel log verboso con il prefisso COLLAUDO: e' quello che IC8TEM e i collaboratori
  // mandano per le correzioni. Niente viene modificato: solo letture e prove.
  struct Result {int ok {0}; int warn {0}; QStringList problems;};
  auto res = std::make_shared<Result> ();
  auto ok = [res] (QString const& what) {++res->ok; LOG_INFO ("COLLAUDO OK: " << what.toStdString ());};
  auto warn = [res] (QString const& what) {++res->warn; res->problems << what; LOG_WARN ("COLLAUDO AVVISO: " << what.toStdString ());};

  LOG_INFO ("PC: " << nbm::systemSpecs ().toStdString ());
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
    else warn (tr ("CALL3.TXT missing (download it with File › Lists and databases)"));
  }

  // decoder
  {
    QDir app {QCoreApplication::applicationDirPath ()};
    QString decName {NBM_DECODER_EXE};
#ifdef Q_OS_WIN
    decName += ".exe";
#endif
    auto const dec = app.absoluteFilePath (decName);
    if (QFileInfo {dec}.isExecutable ()) ok (tr ("decoder present: %1").arg (QDir::toNativeSeparators (dec)));
    else warn (tr ("decoder not found or not executable: %1").arg (QDir::toNativeSeparators (dec)));
  }

  // audio
  {
    // IC8TEM-Claude (9/12, voce 87): il nome del dispositivo passa da tr() come il resto della riga (prima
    // «ingresso audio»/«uscita audio» restavano in italiano negli avvisi in tedesco)
    auto check = [&] (QAudio::Mode mode, QAudioDeviceInfo const& dev, QString const& name) {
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
    check (QAudio::AudioInput, m_config.audio_input_device (), tr ("audio input"));
    check (QAudio::AudioOutput, m_config.audio_output_device (), tr ("audio output"));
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
  nbm::ImportKind k = nbm::ImportKind::Adif;
  switch (kind)
    {
    case 0:
      k = nbm::ImportKind::QLog;
      path = QFileDialog::getOpenFileName (this, tr ("QLog database"), nbm::defaultQLogDatabase (),
                                           tr ("SQLite database (*.db *.sqlite);;All files (*)"));
      break;
    case 1:
      k = nbm::ImportKind::Log4OM;
      path = QFileDialog::getOpenFileName (this, tr ("Log4OM 2 database"), QDir::homePath (),
                                           tr ("Log4OM database (*.SQLite *.sqlite *.db);;All files (*)"));
      break;
    case 4:
      k = nbm::ImportKind::KLog;
      path = QFileDialog::getOpenFileName (this, tr ("KLog database"), nbm::defaultKLogDatabase (),
                                           tr ("KLog database (*.dat *.db *.sqlite);;All files (*)"));
      break;
    case 5:
      k = nbm::ImportKind::PyQSO;
      path = QFileDialog::getOpenFileName (this, tr ("PyQSO database"), QDir::homePath (),
                                           tr ("SQLite database (*.db *.sqlite *.pyqso);;All files (*)"));
      break;
    case 6:
      k = nbm::ImportKind::SqliteOther;
      path = QFileDialog::getOpenFileName (this, tr ("SQLite logbook"), QDir::homePath (),
                                           tr ("SQLite database (*.db *.sqlite *.dat);;All files (*)"));
      break;
    case 3:
      {
        k = nbm::ImportKind::Cqrlog;
        // CQRLOG: database MySQL/MariaDB embedded. Vuoto = socket di default; oppure "host:porta"
        // o il percorso di un UNIX socket. Serve il driver QMYSQL e CQRLOG aperto.
        bool okIn = false;
        path = QInputDialog::getText (this, tr ("CQRLOG"),
                 tr ("CQRLOG connection — leave empty for the default socket, or enter host:port "
                     "(e.g. 127.0.0.1:3306) or a UNIX socket path. CQRLOG must be open."),
                 QLineEdit::Normal, QString {}, &okIn);
        if (!okIn) return;
        break;   // path puo' essere vuoto (socket di default)
      }
    default:
      k = nbm::ImportKind::Adif;
      path = QFileDialog::getOpenFileName (this, tr ("ADIF file"), QDir::homePath (),
                                           tr ("ADIF (*.adi *.adif);;All files (*)"));
      break;
    }
  if (path.isEmpty () && k != nbm::ImportKind::Cqrlog) return;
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
                                   .arg (r.source).arg (r.read).arg (r.written).arg (r.skipped)
                                   // IC8TEM-Claude (7/12): i QSO gia' presenti non si riscrivono (somma senza doppioni)
                                   + QStringLiteral ("\n") + tr ("already in the NBMODES log, not written again: %1").arg (r.duplicates));
}

// #18: riconfigurazione guidata a step (non azzera niente: accompagna fra Generale, Radio, Audio, Import)
void MainWindow::nbmReinitWizard ()
{
  // #18 (3/12): ordine lineare richiesto Stazione -> Audio -> Radio -> Bande, poi Avanzate (opzionale)
  // e importazione del log (opzionale). Gli indici seguono le schede: General 0, Radio 1, Audio 2,
  // Frequencies (Bande) 5, Advanced (Avanzate) 7.
  struct Step {int tab; QString title; QString text;};
  const QList<Step> steps = {
    {0, tr ("Callsign and locator"), tr ("Check your callsign and Maidenhead locator in the General tab.")},
    {2, tr ("Sound cards"), tr ("Check the input and output sound cards and the sample rate.")},
    {1, tr ("Radio and CAT"), tr ("Check the radio model, the CAT port and the PTT method.")},
    {5, tr ("Bands and frequencies"), tr ("Check the working frequencies and the bands you use.")},
    {7, tr ("Advanced (optional)"), tr ("Optional: advanced options — special operating activities, decoding and waterfall.")},
    {-1, tr ("Import your log"), tr ("Optional: import your QSOs from another logbook so \"worked before\" is right from the start. The source is only read, never changed.")},
  };
  int i = 0;
  while (i >= 0 && i < steps.size ())
    {
      auto const& s = steps[i];
      QMessageBox box {this};
      box.setIcon (QMessageBox::Information);
      box.setWindowTitle (tr ("Guided reconfiguration — step %1 of %2").arg (i + 1).arg (steps.size ()));
      box.setText (QStringLiteral ("<b>%1</b>").arg (s.title));
      box.setInformativeText (s.text);
      auto * open = box.addButton (s.tab >= 0 ? tr ("Open settings…") : tr ("Import QSOs…"), QMessageBox::ActionRole);
      auto * back = i > 0 ? box.addButton (tr ("Back"), QMessageBox::ActionRole) : nullptr;
      auto * next = box.addButton (i + 1 < steps.size () ? tr ("Next") : tr ("Finish"), QMessageBox::AcceptRole);
      box.addButton (QMessageBox::Cancel);
      box.exec ();
      auto * c = box.clickedButton ();
      if (c == open)
        {
          if (s.tab >= 0) {m_config.select_tab (s.tab); on_actionSettings_triggered ();}
          else nbmImportQsosDialog (2);   // ADIF universale; le altre sorgenti in File > Importa QSO
          // resta sullo stesso passo
        }
      else if (back && c == back) --i;
      else if (c == next) ++i;
      else break;   // Annulla o chiusura
    }
  LOG_INFO ("Riconfigurazione guidata: terminata");
}

void MainWindow::nbmSyncGridColors ()
{
  // la finestra Locatori riprende i colori «quadrato nuovo» / «DXCC nuovo» dalle regole di
  // evidenziazione delle decodifiche (GridBand/DXCCBand); se non hanno uno sfondo configurato
  // resta il default del bozzetto passato come fallback.
  if (!m_nbmGridWin) return;
  using H = DecodeHighlightingModel::Highlight;
  auto const& items = m_config.decode_highlighting ().items ();
  auto bgFor = [&items] (H type, QColor const& fallback) {
      return DecodeHighlightingModel::resolve_colors (items, {type}, fallback, QColor {Qt::black}).background_;
    };
  m_nbmGridWin->setHighlightColors (bgFor (H::GridBand, QColor {0xc8, 0xf2, 0xcf}),
                                    bgFor (H::DXCCBand, QColor {0xe9, 0xc8, 0xf5}));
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

  // IC8TEM-Claude (4/12, import impostazioni): se sul PC ci sono WSJT-X, JTDX o MSHV si offre anche
  // l'importazione dei parametri (solo copia e lettura, niente cancellato). I valori scelti finiscono
  // gia' compilati nelle Impostazioni, che si aprono con "Open settings" e si salvano solo con OK.
  auto const settingsSources = nbm::SettingsImportDialog::findSources ();
  QPushButton * bSettings {nullptr};
  if (!settingsSources.isEmpty ())
    {
      auto * found = new QLabel {tr ("Settings of other programs found on this computer: %1. You can import callsign, locator, audio, radio (CAT) and UDP from them: their files are only copied and read, nothing is deleted.")
                                 .arg (nbm::SettingsImportDialog::foundText (settingsSources)), &dlg};
      found->setWordWrap (true);
      l->addWidget (found);
      auto * bImportSettings = new QPushButton {tr ("Import settings from WSJT-X / JTDX / MSHV"), &dlg};
      l->addWidget (bImportSettings, 0, Qt::AlignLeft);
      connect (bImportSettings, &QPushButton::clicked, &dlg, [this, &dlg, &bSettings] {
          if (nbm::SettingsImportDialog::run (&dlg, m_config, m_settings, true) && bSettings)
            {
              bSettings->setDefault (true);
              bSettings->setFocus ();
            }
        });
      LOG_INFO ("Primo avvio: impostazioni di altri programmi trovate: " << nbm::SettingsImportDialog::foundText (settingsSources));
    }

  bool const noAudio = m_config.audio_input_device ().isNull () && !(m_config.is_tci () && m_config.tci_audio ())
    && !m_settings->value ("NBM/Sdr/Enabled", false).toBool ();   // con l'SDR l'audio arriva da li'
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
  // IC8TEM-Claude (9/12, voce 94): promemoria delle istanze multiple (una per radio o per impianto)
  auto * instancesText = new QLabel {tr ("More radios or more kinds of station? You can run several instances of NBMODES at the same time, "
                                         "one for each radio or setup (for example HF, VHF/UHF, QO-100 with the SDR): each one has its own "
                                         "settings, log and colour. Start each one with --rig-name=NAME, for example from a second desktop shortcut."), &dlg};
  instancesText->setWordWrap (true);
  instancesText->setTextInteractionFlags (Qt::TextSelectableByMouse);
  l->addWidget (instancesText);
  auto * buttons = new QDialogButtonBox {&dlg};
  bSettings = buttons->addButton (tr ("Open settings"), QDialogButtonBox::AcceptRole);
  buttons->addButton (tr ("Later"), QDialogButtonBox::RejectRole);
  connect (buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
  connect (buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
  l->addWidget (buttons);
  dlg.resize (560, dlg.sizeHint ().height ());
  bool const openSettings = dlg.exec () == QDialog::Accepted;
  // IC8TEM-Claude (4/12, import impostazioni): con "Later" (o chiudendo) i valori importati non
  // restano in attesa: comparirebbero senza avviso alla prossima apertura delle Impostazioni
  if (!openSettings && !m_config.nbm_prefill ().isEmpty ())
    {
      LOG_INFO ("Primo avvio: Impostazioni non aperte, valori importati non applicati e scartati ("
                << m_config.nbm_prefill ().keys ().join (", ") << "); l'importazione resta nel menu File");
      m_config.nbm_set_prefill ({});
    }
  // Modi per regolamento, attivi di default al primo avvio (richiesta IC8TEM 3/12): FT8/FT4
  // in 144 e 432 MHz, modo libero in 1296 MHz. Default scritti solo se non già impostati.
  if (!m_settings->contains ("NBM/Rules/Modes/144")) m_settings->setValue ("NBM/Rules/Modes/144", QStringLiteral ("FT8,FT4"));
  if (!m_settings->contains ("NBM/Rules/Modes/432")) m_settings->setValue ("NBM/Rules/Modes/432", QStringLiteral ("FT8,FT4"));
  if (!m_settings->contains ("NBM/Rules/Modes/1296")) m_settings->setValue ("NBM/Rules/Modes/1296", QString {});   // libero
  m_settings->setValue ("NBM/FirstRunDone", true);
  if (openSettings) QTimer::singleShot (0, ui->actionSettings, &QAction::trigger);
}

// ======================================================================================
// NBMODES-IC8TEM: bozzetto WSPR (docs/bozzetti/WSPR-approvato.png), applicato alla lettera
// ======================================================================================
void MainWindow::nbmBuildWsprPanels ()
{
  if (!m_nbmMock || !m_nbmMock->leftLayout || !m_nbmMock->asideLayout) return;
  auto& mk = *m_nbmMock;
  auto * leftW = mk.leftLayout->parentWidget ();
  auto * asideW = mk.asideLayout->parentWidget ();
  QFont mono {"Courier New"};
  mono.setStyleHint (QFont::Monospace);
  mono.setPointSize (font ().pointSize ());

  {
    auto const memPath = m_config.writeable_data_dir ().absoluteFilePath ("nbm_wspr_heard.txt");
    bool const fresh = !QFileInfo::exists (memPath);
    m_nbmWsprMem = new nbm::WsprMemory {memPath};
    if (fresh)
      {
        // primo avvio: quadrati e DXCC gia' ricevuti presi da ALL_WSPR.TXT, cosi' "nuovo" e' davvero nuovo
        int const n = m_nbmWsprMem->seed (m_config.writeable_data_dir ().absoluteFilePath ("ALL_WSPR.TXT"),
          [this] (double mhz) {return m_config.bands ()->find (Frequency (mhz * 1e6 + 0.5));},
          [this] (QString const& call) {
            return Radio::is_callsign (call)
              ? m_logBook.countries ()->lookup (call).identity (AD1CCty::EntityView::DXCC).name : QString {};
          });
        LOG_INFO ("WSPR: memoria degli spot avviata da ALL_WSPR.TXT (" << n << " spot)");
      }
  }
  m_nbmWsprHeard = new nbm::WsprHeard {&m_network_manager, this};
  connect (m_nbmWsprHeard, &nbm::WsprHeard::updated, this, &MainWindow::nbmShowWsprHeard);

  // ---- "Chi ti ha ricevuto (WSPRnet) · ultime 2 ore" sotto gli spot
  {
    auto * c = card (leftW);
    auto * l = new QVBoxLayout {c};
    l->setContentsMargins (0, 0, 0, 10);
    l->setSpacing (6);
    auto * head = new QWidget {c};
    head->setObjectName ("nbmPanelHead");
    head->setAttribute (Qt::WA_StyledBackground);
    auto * hl = new QHBoxLayout {head};
    hl->setContentsMargins (12, 7, 12, 7);
    auto * t = label (tr ("Who copied you (WSPRnet) · last 2 hours"), "nbmPanelTitle", head);
    hl->addWidget (t);
    hl->addStretch (1);
    hl->addWidget (label (tr ("UTC · Receiver · Locator · SNR · km · Az · Drift"), "nbmPanelCols", head));
    l->addWidget (head);
    mk.wsprHeardText = new QLabel {c};
    mk.wsprHeardText->setFont (mono);
    mk.wsprHeardText->setTextFormat (Qt::PlainText);
    mk.wsprHeardText->setAlignment (Qt::AlignLeft | Qt::AlignTop);
    mk.wsprHeardText->setTextInteractionFlags (Qt::TextSelectableByMouse);
    mk.wsprHeardText->setContentsMargins (12, 4, 12, 0);
    l->addWidget (mk.wsprHeardText);
    auto * note = label (tr ("read from WSPRnet (via wspr.live) after each of your transmissions (read only, can be turned off in View)"), "nbmMuted", c);
    note->setWordWrap (true);
    note->setContentsMargins (12, 0, 12, 0);
    l->addWidget (note);
    mk.wsprHeardCard = c;
    int const at = mk.leftLayout->indexOf (ui->decodes_splitter);
    mk.leftLayout->insertWidget (at + 1, c, 0);
    c->hide ();
    mk.wsprHeardText->setText (tr ("  (nothing yet: the list arrives after your first transmission)"));
  }

  // ---- colonna destra: Ciclo WSPR, Trasmissione, Salti di banda
  {
    auto * c = card (asideW);
    auto * l = new QVBoxLayout {c};
    l->setContentsMargins (12, 12, 12, 12);
    l->setSpacing (8);
    auto * head = new QHBoxLayout;
    head->addWidget (label (tr ("WSPR cycle · 2 minutes"), "nbmCardTitle", c));
    head->addStretch (1);
    mk.cycleClock = label ({}, "nbmMuted", c);
    head->addWidget (mk.cycleClock);
    l->addLayout (head);
    mk.cycleBar = new QProgressBar {c};
    mk.cycleBar->setObjectName ("nbmCycleBar");
    mk.cycleBar->setRange (0, 120);
    mk.cycleBar->setTextVisible (false);
    mk.cycleBar->setFixedHeight (6);
    l->addWidget (mk.cycleBar);
    auto * st = new QHBoxLayout;
    mk.cycleState = label ({}, "nbmMuted", c);
    mk.cycleDecodeAt = label ({}, "nbmMuted", c);
    st->addWidget (mk.cycleState);
    st->addStretch (1);
    st->addWidget (mk.cycleDecodeAt);
    l->addLayout (st);
    auto * slotRow = new QHBoxLayout;
    slotRow->setSpacing (4);
    for (int i = 0; i < 7; ++i)
      {
        auto * s = new QLabel {c};
        s->setObjectName ("nbmCycleSlot");
        s->setAlignment (Qt::AlignLeft | Qt::AlignTop);
        s->setMinimumWidth (36);
        slotRow->addWidget (s, 1);
        mk.cycleSlots << s;
      }
    l->addLayout (slotRow);
    auto * pct = new QHBoxLayout;
    pct->addWidget (new QLabel {tr ("Transmission"), c});
    mk.txPct = new QSlider {Qt::Horizontal, c};
    mk.txPct->setRange (0, 100);
    mk.txPct->setValue (ui->sbTxPercent->value ());
    mk.txPctValue = label ({}, "nbmCardTitle", c);
    mk.txPctValue->setMinimumWidth (40);
    pct->addWidget (mk.txPct, 1);
    pct->addWidget (mk.txPctValue);
    l->addLayout (pct);
    connect (mk.txPct, &QSlider::valueChanged, ui->sbTxPercent, &QSpinBox::setValue);
    connect (ui->sbTxPercent, QOverload<int>::of (&QSpinBox::valueChanged), this, [this] (int v) {
        QSignalBlocker b {m_nbmMock->txPct};
        m_nbmMock->txPct->setValue (v);
        m_nbmMock->txPctValue->setText (QString {"%1 %"}.arg (v));
      });
    mk.txPctValue->setText (QString {"%1 %"}.arg (ui->sbTxPercent->value ()));
    mk.cycleNext = label ({}, "nbmMuted", c);
    mk.cycleNext->setWordWrap (true);
    l->addWidget (mk.cycleNext);
    mk.cycleCard = c;
    mk.asideLayout->insertWidget (0, c);
    c->hide ();
  }
  {
    auto * c = card (asideW);
    auto * l = new QVBoxLayout {c};
    l->setContentsMargins (12, 12, 12, 12);
    l->setSpacing (8);
    auto * head = new QHBoxLayout;
    head->addWidget (label (tr ("Transmission"), "nbmCardTitle", c));
    head->addStretch (1);
    mk.txType = label ({}, "nbmMuted", c);
    head->addWidget (mk.txType);
    l->addLayout (head);
    mk.txBig = new QLabel {c};
    mk.txBig->setObjectName ("nbmBigFreq");
    {
      QFont big {"Courier New"};
      big.setStyleHint (QFont::Monospace);
      big.setPointSize (font ().pointSize () * 2 + 6);
      big.setBold (true);
      mk.txBig->setFont (big);
    }
    l->addWidget (mk.txBig);
    auto * form = new QGridLayout;
    form->setHorizontalSpacing (10);
    form->setVerticalSpacing (8);
    form->addWidget (new QLabel {tr ("Message"), c}, 0, 0);
    mk.txMsg = new QLabel {c};
    mk.txMsg->setObjectName ("nbmBoxed");
    mk.txMsg->setFont (mono);
    form->addWidget (mk.txMsg, 0, 1, 1, 2, Qt::AlignLeft);
    form->addWidget (new QLabel {tr ("TX frequency"), c}, 1, 0);
    detach (ui->WSPRfreqSpinBox);
    ui->WSPRfreqSpinBox->setParent (c);
    ui->WSPRfreqSpinBox->setPrefix ({});
    ui->WSPRfreqSpinBox->setSuffix (QStringLiteral (" Hz"));
    form->addWidget (ui->WSPRfreqSpinBox, 1, 1, Qt::AlignLeft);
    mk.txAbs = label ({}, "nbmMuted", c);
    form->addWidget (mk.txAbs, 1, 2, Qt::AlignLeft);
    form->addWidget (new QLabel {tr ("Power"), c}, 2, 0);
    detach (ui->TxPowerComboBox);
    ui->TxPowerComboBox->setParent (c);
    form->addWidget (ui->TxPowerComboBox, 2, 1, 1, 2, Qt::AlignLeft);
    form->setColumnStretch (2, 1);
    l->addLayout (form);
    auto * trv = new QHBoxLayout;
    trv->setSpacing (6);
    mk.txTrvBadge = label ("TRV", "nbmTrvBadge", c);
    mk.txTrvText = label ({}, "nbmMuted", c);
    trv->addWidget (mk.txTrvBadge);
    trv->addWidget (mk.txTrvText, 1);
    l->addLayout (trv);
    ui->cbUploadWSPR_Spots->setText (tr ("Upload spots to WSPRnet"));
    ui->WSPR_prefer_type_1_check_box->setText (tr ("Prefer type 1 messages"));
    ui->cbNoOwnCall->setText (tr ("Hide my own decodes"));
    for (QWidget * w : std::initializer_list<QWidget *> {ui->cbUploadWSPR_Spots, ui->WSPR_prefer_type_1_check_box, ui->cbNoOwnCall})
      {
        detach (w);
        w->setParent (c);
        l->addWidget (w);
        w->show ();
      }
    mk.txCard = c;
    mk.asideLayout->insertWidget (1, c);
    c->hide ();
  }
  {
    auto * c = card (asideW);
    auto * l = new QVBoxLayout {c};
    l->setContentsMargins (12, 12, 12, 12);
    l->setSpacing (8);
    auto * head = new QHBoxLayout;
    head->addWidget (label (tr ("Band hopping"), "nbmCardTitle", c));
    head->addStretch (1);
    head->addWidget (label (tr ("UTC times"), "nbmMuted", c));
    l->addLayout (head);
    mk.hopGrid = new QGridLayout;
    mk.hopGrid->setHorizontalSpacing (2);
    mk.hopGrid->setVerticalSpacing (2);
    l->addLayout (mk.hopGrid);
    auto * row = new QHBoxLayout;
    mk.hopActive = new QCheckBox {tr ("Band hopping active"), c};
    mk.hopActive->setChecked (ui->band_hopping_group_box->isChecked ());
    connect (mk.hopActive, &QCheckBox::toggled, ui->band_hopping_group_box, &QGroupBox::setChecked);
    connect (ui->band_hopping_group_box, &QGroupBox::toggled, mk.hopActive, [this] (bool on) {
        QSignalBlocker b {m_nbmMock->hopActive};
        m_nbmMock->hopActive->setChecked (on);
        nbmRefreshWspr ();
      });
    row->addWidget (mk.hopActive);
    row->addStretch (1);
    mk.hopNow = label ({}, "nbmMuted", c);
    row->addWidget (mk.hopNow);
    l->addLayout (row);
    mk.hopCard = c;
    mk.asideLayout->insertWidget (2, c);
    c->hide ();
  }

  // ---- riga in basso: "Trasmetti al prossimo ciclo" e barretta di livello
  if (mk.bigRow)
    {
      detach (ui->pbTxNext);
      ui->pbTxNext->setText (tr ("Transmit next cycle"));
      ui->pbTxNext->setProperty ("nbmBig", true);
      ui->pbTxNext->setMinimumSize (0, 0);
      ui->pbTxNext->setMaximumSize (QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
      ui->pbTxNext->setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Fixed);
      ui->pbTxNext->setMinimumWidth (ui->pbTxNext->fontMetrics ().horizontalAdvance (ui->pbTxNext->text ()) + 48);
      ui->pbTxNext->setParent (mk.qsoCard);
      int const at = mk.bigRow->indexOf (ui->DecodeButton);
      mk.bigRow->insertWidget (at + 1, ui->pbTxNext);
      ui->pbTxNext->hide ();
      mk.wsprLevelLabel = label (tr ("level"), "nbmMuted", mk.qsoCard);
      mk.wsprLevel = new WsprLevelBar {&mk.lastDb, mk.qsoCard};
      mk.wsprLevel->setMaximumWidth (80);
      auto * lr = mk.volRow ? mk.volRow : mk.bigRow;   // livello con i volumi, sotto i pulsanti
      lr->insertSpacing (lr->count () - 1, 10);
      auto * lvGrp = new QHBoxLayout;   // IC8TEM-Claude (8/12): una riga sola anche coi volumi in colonna
      lvGrp->setSpacing (8);
      lvGrp->addWidget (mk.wsprLevelLabel);
      lvGrp->addWidget (mk.wsprLevel);
      lr->insertLayout (lr->count () - 1, lvGrp);
      mk.wsprLevelLabel->hide ();
      mk.wsprLevel->hide ();
    }

  // ---- legenda WSPR
  {
    auto * legend = new QWidget {ui->centralWidget};
    legend->setObjectName ("nbmLegend");
    legend->setAttribute (Qt::WA_StyledBackground);
    auto * l = new QHBoxLayout {legend};
    l->setContentsMargins (20, 6, 20, 6);
    l->setSpacing (18);
    l->addWidget (new QLabel {tr ("Legend:"), legend});
    auto chip = [legend, l] (QString const& text, QColor const& color) {
        auto * w = new QLabel {QString {"<span style='color:%1'>■</span> %2"}.arg (color.name (), text.toHtmlEscaped ()), legend};
        w->setTextFormat (Qt::RichText);
        l->addWidget (w);
      };
    chip (tr ("new grid"), QColor {0x00, 0xa0, 0xa0});
    chip (tr ("new DXCC"), QColor {0xc0, 0x00, 0xc0});
    chip (tr ("distance record"), QColor {0xc0, 0x80, 0x00});
    chip (tr ("already received (struck)"), QColor {0x00, 0xd0, 0x00});
    l->addWidget (new QLabel {tr ("● LoTW user"), legend});
    l->addStretch (1);
    l->addWidget (new QLabel {QStringLiteral ("NBMODES-IC8TEM " NBM_VERSION_STR), legend});
    ui->verticalLayout_6->addWidget (legend);
    legend->hide ();
    mk.legendWspr = legend;
  }

  // "Chi ti ha ricevuto": si spegne dal menu Vista
  {
    auto * act = new QAction {tr ("WSPR: who copied you (WSPRnet)"), this};
    act->setCheckable (true);
    act->setChecked (m_settings->value ("NBM/WsprHeard", true).toBool ());
    m_nbmWinMenu->addAction (act);   // Accessori ▸ Finestre
    connect (act, &QAction::toggled, this, [this] (bool on) {
        m_settings->setValue ("NBM/WsprHeard", on);
        nbmRefreshWspr ();
      });
  }

  // orologio del ciclo: ogni secondo, solo in WSPR
  auto * tick = new QTimer {this};
  connect (tick, &QTimer::timeout, this, [this] {if (m_nbmMock && m_nbmMock->wspr) nbmRefreshWspr ();});
  tick->start (1000);
  mk.wsprBuilt = true;

  // solo per le schermate di prova (NBM_TEST_GUI + NBM_WSPR_DEMO): alcuni spot finti
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_WSPR_DEMO"))
    QTimer::singleShot (6000, this, [this] {
        QStringList const demo {
          "2304 -21 0.4 7.040091 0 DL1ABC JO62 23", "2304 -26 0.6 7.040122 -1 EA8XYZ IL18 37",
          "2304 -19 0.9 7.040183 1 OK1XYZ JN79 27", "2306 -14 0.2 7.040145 0 DL1ABC JO62 23",
          "2308 -28 1.1 7.040066 -2 VK2XYZ QF56 37", "2308 -24 0.3 7.040171 0 W1XYZ FN42 30"};
        for (auto const& d : demo)
          {
            auto const f = d.split (' ');
            auto line = QString {"%1 %2 %3 %4 %5   %6  %7  %8"}.arg (f[0], 4).arg (f[1], 4).arg (f[2], 5).arg (f[3], 11)
              .arg (f[4], 4).arg (f[5].leftJustified (12)).arg (f[6], -6).arg (f[7], 3);
            double utch = 0.0;
            int nAz, nEl, nDmiles, nDkm, nHotAz, nHotABetter;
            azdist_ (const_cast<char *> ((m_config.my_grid () + "      ").left (6).toLatin1 ().constData ()),
                     const_cast<char *> ((f[6] + "      ").left (6).toLatin1 ().constData ()), &utch,
                     &nAz, &nEl, &nDmiles, &nDkm, &nHotAz, &nHotABetter, (fortran_charlen_t)6, (fortran_charlen_t)6);
            line += QString {"%1%2"}.arg (nDkm, 7).arg (nAz, 5);
            QColor bg, fg;
            bool strike {false}, bold {false};
            line = nbmWsprSpotLine (f, line, &bg, &fg, &strike, &bold);
            ui->decodedTextBrowser->nbmNextLineStyle (strike, bold);
            ui->decodedTextBrowser->insertText (line, bg, fg);
          }
      });
}

void MainWindow::nbmRefreshWspr ()
{
  if (!m_nbmMock || !m_nbmMock->wsprBuilt) return;
  auto& mk = *m_nbmMock;
  bool const wspr = m_mode == "WSPR";
  if (wspr != mk.wspr)
    {
      if (wspr && mk.compact >= 4) nbmSetCardCompact (3);   // voce 320: in WSPR la scheda stretta non c'e' (vedi nbmApplyCompact)
      mk.wspr = wspr;
      for (auto const& w : mk.normalAside) if (w) w->setVisible (!wspr);
      for (QWidget * w : std::initializer_list<QWidget *> {mk.cycleCard, mk.txCard, mk.hopCard, ui->pbTxNext})
        if (w) w->setVisible (wspr);
      if (mk.wsprHeardCard) mk.wsprHeardCard->setVisible (wspr && m_settings->value ("NBM/WsprHeard", true).toBool ());
      if (mk.qsoTop) mk.qsoTop->setVisible (!wspr);
      if (mk.infoRowW) mk.infoRowW->setVisible (!wspr);   // IC8TEM-Claude (4/12, layout 1.3.13): info e Tx1-Tx6 sempre nella riga in alto
      nbmSetCardCompact (mk.compact);   // IC8TEM-Claude (8/12): i volumi lasciano (o riprendono) la colonna accanto a Tx1-Tx6
      if (mk.aside) mk.aside->setMinimumWidth (wspr ? 340 : 260);
      if (mk.asideScroll) mk.asideScroll->updateGeometry ();   // IC8TEM-Claude (4/12, layout 1.3.13)
      // IC8TEM-Claude (5/12, colonna destra): nuovo minimo della colonna, larghezza ricontrollata
      if (auto * bs = dynamic_cast<NbmBodySplitter *> (mk.bodySplit.data ()))
        QTimer::singleShot (0, bs, [bs] {bs->apply ();});
      if (mk.qsoScroll) mk.qsoScroll->setVisible (!wspr);   // in WSPR la parte alta della scheda (info, Tx, comandi) non c'e'
      if (mk.rxGain) mk.rxGain->setMinimumWidth (wspr ? 80 : 90);   // opzione 3: larghezza minima, non fissa; IC8TEM-Claude (4/12, layout 1.3.12 corretto): 90 come all'avvio, non 110
      ui->pbTxNext->setMinimumWidth (ui->pbTxNext->fontMetrics ().horizontalAdvance (ui->pbTxNext->text ()) + 48);
      ui->outAttenuation->setMinimumWidth (wspr ? 80 : 90);   // IC8TEM-Claude (4/12, layout 1.3.12 corretto): 90 come all'avvio, non 120
      if (mk.jtdxView) ui->outAttenuation->setMinimumWidth (0);   // voce 162: nella vista JTDX e' il cursore verticale corto accanto allo strumento
      if (mk.legendNormal) mk.legendNormal->setVisible (!wspr);
      if (mk.legendWspr) mk.legendWspr->setVisible (wspr);
      // IC8TEM-Claude (6/12, vista compatta): in WSPR la colonna delle schede torna (ciclo, TX, salti di banda)
      if (mk.compactView || mk.mshvView) nbmApplyCompact (mk.compactView);   // voce 67: anche nella disposizione MSHV
      ui->DecodeButton->setVisible (!wspr);
      if (mk.rxGainValue) mk.rxGainValue->setVisible (true);   // O4 (9/12): il valore sta sotto l'etichetta, visibile in tutti i modi
      ui->label->setText (wspr ? tr ("Pwr TX") : tr ("Vol TX"));
      // IC8TEM-Claude (4/12, layout banda a tutta altezza): il secondo pannello del divisore ora e' la
      // colonna Frequenza RX + comandi: si nasconde solo Frequenza RX, i comandi tornano sotto (classica)
      ui->rh_decodes_widget->setVisible (!wspr);
      nbmFitMainArrangementSoon ();
      if (mk.lhCols)
        mk.lhCols->setText (wspr ? tr ("UTC · dB · DT · Freq MHz · Drift · Call · Locator · dBm · km · Az")
                                 : tr ("UTC · dB · DT · Freq · Message"));
      if (mk.bars) mk.bars->setWsprLook (wspr);
      if (!wspr) ui->lh_decodes_title_label->setText (tr ("Band activity"));
      LOG_INFO ("Disposizione " << (wspr ? "WSPR" : "Main") << " del bozzetto");
    }
  if (!wspr) return;
  if (mk.wsprHeardCard) mk.wsprHeardCard->setVisible (m_settings->value ("NBM/WsprHeard", true).toBool ());

  auto const band = m_config.bands ()->find (m_operatingFrequency.rx ());
  auto const bandLabel = QString {band}.replace (QRegularExpression {"(\\d)([a-z])"}, "\\1 \\2");
  ui->lh_decodes_title_label->setText (tr ("WSPR spots · %1").arg (bandLabel.trimmed ()));
  ui->lh_decodes_title_label->show ();
  ui->label->setText (tr ("Pwr TX"));

  // ---- ciclo di 2 minuti
  auto const now = QDateTime::currentDateTimeUtc ();
  qint64 const ms = now.toMSecsSinceEpoch ();
  qint64 const cycle = 120000;
  qint64 const start = ms - ms % cycle;
  int const sec = int ((ms - start) / 1000);
  if (mk.cycleClock) mk.cycleClock->setText (now.toString ("HH:mm:ss"));
  if (mk.cycleBar) mk.cycleBar->setValue (sec);
  bool const txNow = m_transmitting;
  if (mk.cycleState) mk.cycleState->setText (txNow ? tr ("transmitting") : tr ("receiving"));
  if (mk.cycleDecodeAt) mk.cycleDecodeAt->setText (tr ("decode at 1:54"));
  auto const& txs = mk.wsprTxSlots;
  for (int i = 0; i < mk.cycleSlots.size (); ++i)
    {
      auto * s = mk.cycleSlots[i].data ();
      if (!s) continue;
      qint64 const slot = start + (i - 2) * cycle;
      bool const tx = txs.contains (slot) || (i == 2 && txNow) || (i == 3 && ui->pbTxNext->isChecked ());
      s->setText (QDateTime::fromMSecsSinceEpoch (slot, Qt::UTC).toString ("HH:mm") + "\n" + (tx ? "TX" : "RX"));
      s->setProperty ("nbmTx", tx);
      s->setProperty ("nbmNow", i == 2);
      s->style ()->unpolish (s);
      s->style ()->polish (s);
    }
  if (mk.cycleNext)
    {
      int const pct = ui->sbTxPercent->value ();
      QString next;
      if (pct > 0)
        {
          qint64 const last = txs.isEmpty () ? start : txs.last ();
          qint64 every = qint64 (std::max (1, qRound (100.0 / pct))) * cycle;
          qint64 t = last + every;
          while (t <= start) t += cycle;
          next = tr ("next TX planned %1").arg (QDateTime::fromMSecsSinceEpoch (t, Qt::UTC).toString ("HH:mm"));
        }
      else
        next = tr ("no transmission (0 %)");
      if (pct > 0 && pct < 40) next += tr (" · never two TX in a row");
      mk.cycleNext->setText (next);
    }

  // ---- trasmissione
  if (mk.txBig)
    {
      auto f = Radio::pretty_frequency_MHz_string (m_operatingFrequency.rx ());   // 7.038 600
      mk.txBig->setText (QString {f}.replace (',', '.'));
    }
  if (mk.txMsg)
    {
      auto const sdBm = QString::number (m_dBm);
      auto const msg = m_config.my_callsign () + " " + m_config.my_grid ().left (4) + " " + sdBm;
      mk.txMsg->setText (msg.trimmed ());
      bool const type2 = m_config.my_callsign ().contains ('/');
      bool const type3 = !type2 && m_config.my_grid ().size () == 6 && !ui->WSPR_prefer_type_1_check_box->isChecked ();
      if (mk.txType) mk.txType->setText (type2 ? tr ("type 2") : type3 ? tr ("types 1 and 3") : tr ("type 1"));
    }
  if (mk.txAbs)
    mk.txAbs->setText (QString {"%1 MHz"}.arg ((m_operatingFrequency.rx () + ui->WSPRfreqSpinBox->value ()) / 1e6, 0, 'f', 6));
  {
    auto const offset = m_config.stations () ? m_config.stations ()->offset (m_operatingFrequency.rx ()) : 0;
    bool const trv = offset != 0;
    if (mk.txTrvBadge) mk.txTrvBadge->setVisible (trv);
    if (mk.txTrvText)
      {
        mk.txTrvText->setVisible (trv);
        if (trv)
          mk.txTrvText->setText (tr ("in %1: at the radio %2").arg (bandLabel.trimmed ())
                                 .arg (Radio::pretty_frequency_MHz_string (m_operatingFrequency.rx () - offset)));
      }
  }

  // ---- salti di banda: bande WSPR della configurazione x notte, alba, giorno, tramonto
  if (mk.hopGrid && mk.hopGrid->count () == 0)
    {
      auto * parent = mk.hopCard.data ();
      QStringList const heads {tr ("night"), tr ("dawn"), tr ("day"), tr ("dusk")};
      int const periodOf[] = {3, 0, 1, 2};
      for (int c = 0; c < 4; ++c)
        {
          auto * h = label (heads[c], "nbmMuted", parent);
          h->setAlignment (Qt::AlignCenter);
          mk.hopGrid->addWidget (h, 0, c + 1);
        }
      // righe: le bande gia' nel giro piu' quelle del bozzetto (160, 80, 40, 30, 20 m)
      QStringList shown;
      auto const all = m_WSPR_band_hopping.wspr_bands ();
      for (auto const& b : QStringList {"160m", "80m", "60m", "40m", "30m", "20m", "17m", "15m", "12m", "10m", "6m", "4m", "2m", "70cm", "23cm"})
        if (all.contains (b) && (m_WSPR_band_hopping.band_in_rotation (b)
                                 || QStringList {"160m", "80m", "40m", "30m", "20m"}.contains (b)))
          shown << b;
      int r = 1;
      for (auto const& b : shown)
        {
          auto * name = label (QString {b}.remove ('m'), "nbmMuted", parent);
          name->setAlignment (Qt::AlignRight | Qt::AlignVCenter);
          mk.hopGrid->addWidget (name, r, 0);
          for (int c = 0; c < 4; ++c)
            {
              auto * cell = new QPushButton {parent};
              cell->setObjectName ("nbmHopCell");
              cell->setCheckable (true);
              cell->setFocusPolicy (Qt::NoFocus);
              cell->setFixedHeight (20);
              cell->setSizePolicy (QSizePolicy::Expanding, QSizePolicy::Fixed);
              int const period = periodOf[c];
              cell->setChecked (m_WSPR_band_hopping.band_in_period (period, b));
              cell->setText (cell->isChecked () ? QStringLiteral ("●") : QString {});
              cell->setToolTip (tr ("%1 in the period: %2").arg (b, heads[c]));
              connect (cell, &QPushButton::toggled, this, [this, cell, period, b] (bool on) {
                  m_WSPR_band_hopping.set_band_in_period (period, b, on);
                  cell->setText (on ? QStringLiteral ("●") : QString {});
                  if (m_nbmMock && m_nbmMock->bars) m_nbmMock->bars->setWsprLook (true);
                  nbmRefreshWspr ();
                });
              mk.hopGrid->addWidget (cell, r, c + 1);
            }
          ++r;
        }
    }
  if (mk.hopNow)
    {
      static char const * const names[] = {QT_TR_NOOP ("dawn"), QT_TR_NOOP ("day"), QT_TR_NOOP ("dusk"), QT_TR_NOOP ("night")};
      int const p = m_WSPR_band_hopping.current_period ();
      mk.hopNow->setText (tr ("now: %1").arg (p >= 0 && p < 4 ? tr (names[p]) : QString {}));
    }
  // bande nel giro dei salti: sottolineate arancio nella fascia Banda
  QList<QPair<QPushButton *, QString>> const pills {
    {ui->pb160, "160m"}, {ui->pb80, "80m"}, {ui->pb60, "60m"}, {ui->pb40, "40m"}, {ui->pb30, "30m"},
    {ui->pb20, "20m"}, {ui->pb17, "17m"}, {ui->pb15, "15m"}, {ui->pb12, "12m"}, {ui->pb10, "10m"},
    {ui->pb6, "6m"}, {ui->pb50, "6m"}, {ui->pb4, "4m"}, {ui->pb2, "2m"}, {ui->pb144, "2m"}, {ui->pb70, "70cm"}, {ui->pb432, "70cm"}};
  for (auto const& p : pills)
    {
      if (!p.first) continue;
      bool const hop = ui->band_hopping_group_box->isChecked () && m_WSPR_band_hopping.band_in_rotation (p.second);
      if (p.first->property ("nbmHop").toBool () != hop)
        {
          p.first->setProperty ("nbmHop", hop);
          p.first->style ()->unpolish (p.first);
          p.first->style ()->polish (p.first);
        }
    }
}

void MainWindow::nbmShowWsprHeard ()
{
  if (!m_nbmMock || !m_nbmMock->wsprHeardText || !m_nbmWsprHeard) return;
  auto const& reps = m_nbmWsprHeard->reports ();
  if (reps.isEmpty ())
    {
      m_nbmMock->wsprHeardText->setText (tr ("  nobody yet in the last 2 hours"));
      return;
    }
  int farthest = 0;
  auto const today = QDateTime::currentDateTimeUtc ().date ();
  for (int i = 1; i < reps.size (); ++i)
    if (reps[i].time.date () == today && reps[i].km > reps[farthest].km) farthest = i;
  QStringList lines;
  lines << QString {"%1  %2 %3 %4 %5 %6 %7"}.arg ("  UTC", -5).arg (tr ("Receiver"), -13).arg (tr ("Locator"), -9)
                 .arg ("SNR", 5).arg ("km", 7).arg ("Az", 5).arg ("Drift", 7);
  for (int i = 0; i < reps.size () && i < 12; ++i)
    {
      auto const& r = reps[i];
      auto line = QString {"%1  %2 %3 %4 %5 %6 %7"}.arg (r.time.toString ("HHmm"), 5).arg (r.receiver, -13).arg (r.grid, -9)
        .arg (r.snr, 5).arg (r.km, 7).arg (r.az, 5).arg (r.drift, 7);
      if (i == farthest) line += tr ("   farthest today");
      lines << line;
    }
  m_nbmMock->wsprHeardText->setText (lines.join ('\n'));
}

void MainWindow::nbmWsprTxStarted (QString const& message)
{
  if (!m_nbmMock) return;
  auto& mk = *m_nbmMock;
  qint64 const ms = QDateTime::currentDateTimeUtc ().toMSecsSinceEpoch ();
  qint64 const slot = ms - ms % 120000;
  if (!mk.wsprTxSlots.contains (slot)) mk.wsprTxSlots << slot;
  while (mk.wsprTxSlots.size () > 20) mk.wsprTxSlots.removeFirst ();
  // riga di separazione nello spazio degli spot: "---- 2306 (tuo TX, 37 dBm) ----"
  auto const hhmm = QDateTime::fromMSecsSinceEpoch (slot, Qt::UTC).toString ("HHmm");
  auto const sep = tr ("%1 (your TX, %2 dBm)").arg (hhmm).arg (m_dBm);
  ui->decodedTextBrowser->insertLineSpacer (QString {" %1 "}.arg (sep).rightJustified (48, '-').leftJustified (66, '-'));
  LOG_INFO ("WSPR TX: " << message.trimmed ());
  // chi mi ha ricevuto: WSPRnet riceve gli spot entro qualche minuto dalla fine della TX
  if (m_nbmWsprHeard && m_settings->value ("NBM/WsprHeard", true).toBool ())
    QTimer::singleShot (5 * 60 * 1000, this, [this] {
        if (m_nbmWsprHeard) m_nbmWsprHeard->fetch (m_config.my_callsign ());
      });
}

QString MainWindow::nbmWsprSpotLine (QStringList const& rxFields, QString const& rxLine, QColor * bg, QColor * fg,
                                     bool * strike, bool * bold)
{
  if (!m_nbmWsprMem || rxFields.size () < 7) return rxLine;
  auto call = rxFields.at (5);
  call.remove ('<').remove ('>');
  QString const grid = rxFields.size () == 8 ? rxFields.at (6) : QString {};
  Frequency const f = 1000000.0 * rxFields.at (3).toDouble () + 0.5;
  auto const band = m_config.bands ()->find (f);
  int km = 0;
  if (!grid.isEmpty ())
    {
      auto const parts = rxLine.split (' ', Qt::SkipEmptyParts);
      if (parts.size () >= 2) km = parts.at (parts.size () - 2).toInt ();
    }
  QString entity;
  if (Radio::is_callsign (call))
    entity = m_logBook.countries ()->lookup (call).identity (AD1CCty::EntityView::DXCC).name;
  auto const kind = m_nbmWsprMem->classify (band, call, grid, entity, km);
  m_nbmWsprMem->save ();
  using H = DecodeHighlightingModel::Highlight;
  auto colour = [this, bg, fg] (H type) {
      auto const r = DecodeHighlightingModel::resolve_colors (m_config.decode_highlighting ().items (), {type}, QColor {}, QColor {});
      *bg = r.background_;
      *fg = r.foreground_;
    };
  QString line = rxLine;
  switch (kind)
    {
    case nbm::WsprClass::NewGrid: colour (H::Grid); *bold = true; line += "  " + tr ("new grid"); break;
    case nbm::WsprClass::NewDxcc: colour (H::DXCC); *bold = true; line += "  " + tr ("new DXCC"); break;
    case nbm::WsprClass::Record:
      colour (H::CQZone);
      *bold = true;
      line += "  " + tr ("distance record");
      break;
    case nbm::WsprClass::Heard:
      *bg = nbm::workedStyle ().color;
      *strike = true;
      break;
    default:
      break;
    }
  if (bg->isValid ()) *fg = bg->lightness () > 110 ? QColor {Qt::black} : QColor {Qt::white};
  if (m_config.lotw_users ().user (call)) line += "  ●";
  return line;
}

// R4: ALC coordinato col volume. Con i modi digitali l'ALC della radio non deve lavorare:
// se durante la TX supera il 30 %, Vol TX scende di 0,5 dB al secondo finche' torna sotto.
void MainWindow::nbmAlc (Transceiver::TransceiverState const& s)
{
  auto const was = m_nbmAlc;
  m_nbmAlc = s.ptt () ? s.alc () : 0;
  // IC8TEM-Claude (11/12, voce 230): durante la taratura col Tune ogni lettura (anche ALC 0) va alla taratura e la
  // regolazione automatica qui sotto resta ferma (si muoverebbero in due sullo stesso Vol TX)
  if (m_nbmAlcCal.active)
    {
      if (s.ptt () && m_tune) nbmAlcCalFeed (s.alc ());
      return;
    }
  if (!s.ptt () && was) LOG_INFO ("ALC: fine TX, Vol TX " << ui->outAttenuation->value () / 10. << " dB di attenuazione");
  if (!s.ptt () || !s.alc () || !m_settings->value ("NBM/AlcAuto", true).toBool ()) return;
  auto const now = QDateTime::currentMSecsSinceEpoch ();
  if (s.alc () > 300 && now - m_nbmAlcLastStep > 1000 && ui->outAttenuation->value () < ui->outAttenuation->maximum ())
    {
      m_nbmAlcLastStep = now;
      ui->outAttenuation->setValue (std::min (ui->outAttenuation->maximum (), ui->outAttenuation->value () + 5));
      LOG_INFO ("ALC " << s.alc () / 10. << " %: Vol TX abbassato a " << ui->outAttenuation->value () / 10. << " dB di attenuazione");
    }
}

// D2: impostazioni del recupero del drift per il decoder (file nella cartella temporanea)
void MainWindow::nbmWriteDriftConfig ()
{
  QFile f {QDir {m_config.temp_dir ()}.absoluteFilePath ("nbm_drift.cfg")};
  if (!f.open (QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) return;
  bool const on = m_settings->value ("NBM/DriftRecovery", false).toBool () && m_mode == "FT8";
  bool const nb = m_settings->value ("NBM/NoiseBlanker", false).toBool () && m_mode == "FT8";
  QTextStream out {&f};
  // IC8TEM-Claude (5/12, D2 drift ampio): drift massimo scelto nella scheda Decodifica (prima 2 fisso)
  out << (on ? 1 : 0) << ' ' << nbmDriftMax () << ' ' << qint64 (m_operatingFrequency.rx ()) << ' ' << (nb ? 1 : 0) << '\n';
}

// IC8TEM-Claude (5/12, D2 drift ampio): drift massimo del recupero (Hz/s, in piu' o in meno). Il valore
// predefinito 5 viene dalle simulazioni: drift fino a ±5 Hz/s recuperati 10/10 a -18 e -20 dB,
// nessuna decodifica falsa in piu' su rumore e banda affollata, +0,09 s per periodo rispetto a ±2
// (i7-7700, caso peggiore). ±6 e' ancora sceglibile; valori fuori dall'elenco tornano nei limiti.
int MainWindow::nbmDriftMax () const
{
  return qBound (2, m_settings->value ("NBM/DriftMax", 5).toInt (), 6);
}

// D3: righe del Pile-up Q65 nella scheda del bozzetto ("NN.  freq  CALL  LOC  El  Age #")
void MainWindow::nbmShowPileup (QStringList const& rows)
{
  if (!m_nbmMock || !m_nbmMock->pileupList) return;
  auto * l = m_nbmMock->pileupList.data ();
  l->clear ();
  for (auto const& r : rows)
    {
      auto t = r;
      t.remove (QRegularExpression {"[\\r\\n\\x00]"});
      if (t.trimmed ().isEmpty ()) continue;
      auto * it = new QListWidgetItem {t.trimmed (), l};
      if (t.contains ('#')) it->setForeground (QColor {0xd9, 0x7b, 0x00});   // ti ha ricevuto
      if (t.contains (m_hisCall) && !m_hisCall.isEmpty ())
        {
          QFont f = it->font ();
          f.setBold (true);
          it->setFont (f);
        }
    }
  nbmRefreshMockup ();
}

// G4 popup 8: trasmissione fuori dai limiti di banda. Solo un avviso: decide l'operatore.
// Limiti di serie = banda ADIF; correggibili per banda (NBM/TxLimits/<banda> = "basso alto" in Hz).
bool MainWindow::nbmTxLimitsOk ()
{
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && !qEnvironmentVariableIsSet ("NBM_TXLIMIT_DEMO")) return true;
  // IC8TEM-Claude (5/12, B2): con la coppia crossband i limiti sono quelli della banda di salita
  bool const xband = nbmCrossbandEngaged ();
  qint64 const rxDial = qint64 (m_operatingFrequency.rx ());
  qint64 const nominal = xband
    ? nbm::crossband::txDial (m_nbmXband, rxDial, qint64 (m_operatingFrequency.audioOffset ())) : rxDial;
  qint64 const real = xband
    ? nbm::crossband::uplink (m_nbmXband, rxDial, ui->TxFreqSpinBox->value ())
    : nominal + ui->TxFreqSpinBox->value ();
  if (xband && (nominal <= 0 || real <= 0)) return true;   // rifiutata poi da nbmCrossbandTxOk
  auto * bands = m_config.bands ();
  auto const band = bands->find (Frequency (nominal));
  if (band.isEmpty () || band == Bands::oob ()) return true;
  qint64 lo {0}, hi {0};
  auto const custom = m_settings->value ("NBM/TxLimits/" + band).toString ().split (' ', SkipEmptyParts);
  if (custom.size () == 2)
    {
      lo = custom[0].toLongLong ();
      hi = custom[1].toLongLong ();
    }
  else
    {
      int const row = bands->find (band);
      if (row < 0) return true;
      lo = bands->data (bands->index (row, 1), Bands::SortRole).toLongLong ();
      hi = bands->data (bands->index (row, 2), Bands::SortRole).toLongLong ();
    }
  if (lo <= 0 || hi <= lo || (real >= lo && real <= hi)) return true;
  auto const mhz = [] (qint64 hz) {
      auto t = QString::number (hz / 1e6, 'f', 6);   // 144.495000 -> 144.495 000
      return t.left (t.size () - 3) + ' ' + t.right (3);
    };
  auto const offset = m_config.stations () ? qint64 (m_config.stations ()->tx_offset (Frequency (nominal))) : 0;
  QString realText = tr ("Real frequency %1").arg (mhz (real));
  if (offset) realText += tr (" (radio %1 + transverter)").arg (QString::number ((real - offset) / 1e6, 'f', 3));
  LOG_INFO ("TX fuori dai limiti di banda: " << real << " Hz, limiti " << lo << "-" << hi << " (" << band << ")");
  QDialog dlg {this};
  dlg.setWindowTitle (tr ("Transmission outside the band limits"));
  auto * v = new QVBoxLayout {&dlg};
  auto * title = new QLabel {QString {"⚠ "} + tr ("Transmission outside the band limits"), &dlg};
  title->setObjectName ("nbmCardTitle");
  v->addWidget (title);
  v->addWidget (new QLabel {realText, &dlg});
  v->addWidget (new QLabel {tr ("Limits set for %1: %2 – %3 (can be corrected with «Correct limits»)")
                            .arg (band, QString::number (lo / 1e6, 'f', 3), QString::number (hi / 1e6, 'f', 3)), &dlg});
  auto * note = new QLabel {tr ("It is only a warning: you decide."), &dlg};
  note->setObjectName ("nbmMuted");
  v->addWidget (note);
  auto * box = new QHBoxLayout;   // ordine del bozzetto: Annulla, Trasmetti comunque, Correggi limiti
  box->addStretch (1);
  auto * cancel = new QPushButton {tr ("Cancel"), &dlg};
  auto * anyway = new QPushButton {tr ("Transmit anyway"), &dlg};
  auto * fix = new QPushButton {tr ("Correct limits"), &dlg};
  box->addWidget (cancel);
  box->addWidget (anyway);
  box->addWidget (fix);
  cancel->setDefault (true);
  int choice = 0;
  connect (anyway, &QPushButton::clicked, &dlg, [&] {choice = 1; dlg.accept ();});
  connect (cancel, &QPushButton::clicked, &dlg, [&] {dlg.reject ();});
  connect (fix, &QPushButton::clicked, &dlg, [&] {choice = 2; dlg.accept ();});
  v->addLayout (box);
  if (qEnvironmentVariableIsSet ("NBM_TXLIMIT_DEMO")) QTimer::singleShot (30000, &dlg, &QDialog::reject);
  dlg.exec ();
  if (choice == 1)
    {
      LOG_INFO ("TX fuori limiti: l'operatore trasmette comunque");
      return true;
    }
  if (choice == 2)
    {
      QDialog d {this};
      d.setWindowTitle (tr ("TX limits for %1").arg (band));
      auto * g = new QGridLayout {&d};
      auto * l1 = new QLineEdit {QString::number (lo / 1e6, 'f', 6), &d};
      auto * l2 = new QLineEdit {QString::number (hi / 1e6, 'f', 6), &d};
      g->addWidget (new QLabel {tr ("Lower limit (MHz)"), &d}, 0, 0);
      g->addWidget (l1, 0, 1);
      g->addWidget (new QLabel {tr ("Upper limit (MHz)"), &d}, 1, 0);
      g->addWidget (l2, 1, 1);
      auto * bb = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &d};
      connect (bb, &QDialogButtonBox::accepted, &d, &QDialog::accept);
      connect (bb, &QDialogButtonBox::rejected, &d, &QDialog::reject);
      g->addWidget (bb, 2, 0, 1, 2);
      if (d.exec () == QDialog::Accepted)
        {
          auto const a = qint64 (l1->text ().replace (',', '.').toDouble () * 1e6 + 0.5);
          auto const b = qint64 (l2->text ().replace (',', '.').toDouble () * 1e6 + 0.5);
          if (a > 0 && b > a)
            {
              m_settings->setValue ("NBM/TxLimits/" + band, QString {"%1 %2"}.arg (a).arg (b));
              LOG_INFO ("Limiti TX per " << band << ": " << a << "-" << b);
              return real >= a && real <= b;
            }
        }
    }
  return false;
}

// G4 popup 13: filtri DXCC, quadrati e continenti (impostazioni NBM/Filter/...)
void MainWindow::nbmLoadFilter ()
{
  auto & f = m_nbmFilter;
  f.enabled = m_settings->value ("NBM/Filter/On", false).toBool ();
  f.continents.clear ();
  for (auto const& c : m_settings->value ("NBM/Filter/Continents").toStringList ()) f.continents.insert (c);
  // IC8TEM-Claude (6/12, voce 37): «nascondi il mio continente» di JTDX; il continente viene dal mio nominativo
  f.hideMyContinent = m_settings->value ("NBM/Filter/HideMyContinent", false).toBool ();
  f.myContinent.clear ();
  if (m_logBook.countries () && !m_config.my_callsign ().isEmpty ())
    f.myContinent = QString {AD1CCty::continent (m_logBook.countries ()->lookup (m_config.my_callsign ()).continent)};
  f.dxccYes = nbm::DecodeFilter::parseList (m_settings->value ("NBM/Filter/DxccYes").toString ());
  f.dxccNo = nbm::DecodeFilter::parseList (m_settings->value ("NBM/Filter/DxccNo").toString ());
  // IC8TEM-Claude (10/12, voce 145, IC8TEM: «ad esempio DL, OK, HB9»): i prefissi scritti valgono per il loro paese
  // (HB9 -> Svizzera anche se cty.dat la chiama «HB»); i nomi trovati si confrontano col paese della riga
  auto const namesOf = [this] (QStringList const& entries) {
    QStringList names;
    auto const * cty = m_logBook.countries ();
    if (!cty) return names;
    // revisione: «IT9» (Sicilia, solo WAE) darebbe tutta l'Italia, «VK9» o «KH» il paese padre di tante isole. Una voce
    // vale solo se ogni nominativo che comincia cosi' e' dello stesso paese (prova con un carattere in piu'); se no si
    // ignora (vale solo il confronto col prefisso principale, come prima) e lo si scrive nel registro
    static QString const more {"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"};
    for (auto const& e : entries)
      {
        if (!nbm::DecodeFilter::looksLikePrefix (e)) continue;
        auto const rec = cty->lookup (e);
        auto const name = rec.dxcc.name;
        if (name.isEmpty ()) continue;
        bool same = !rec.wae.WAE_only;
        for (int i = 0; same && i < more.size (); ++i) same = cty->lookup (e + more[i]).dxcc.name == name;
        if (!same)
          {
            LOG_INFO ("Filtri: voce DXCC " << e.toStdString () << " ambigua (piu' paesi), ignorata");
            continue;
          }
        LOG_INFO ("Filtri: voce DXCC " << e.toStdString () << " = " << name.toStdString ());
        if (!names.contains (name)) names << name;
      }
    return names;
  };
  f.dxccYesNames = namesOf (f.dxccYes);
  f.dxccNoNames = namesOf (f.dxccNo);
  f.gridYes = nbm::DecodeFilter::parseList (m_settings->value ("NBM/Filter/GridYes").toString ());
  f.gridNo = nbm::DecodeFilter::parseList (m_settings->value ("NBM/Filter/GridNo").toString ());
  f.onlyNew = m_settings->value ("NBM/Filter/OnlyNew", false).toBool ();
  f.forDecodes = m_settings->value ("NBM/Filter/ForDecodes", true).toBool ();
  f.forCluster = m_settings->value ("NBM/Filter/ForCluster", true).toBool ();
  f.forWaitPounce = m_settings->value ("NBM/Filter/ForWaitPounce", false).toBool ();
  f.forSounds = m_settings->value ("NBM/Filter/ForSounds", false).toBool ();
}

bool MainWindow::nbmFilterAccepts (DecodedText const& decoded)
{
  auto const msg = decoded.message ();
  // le righe per me passano sempre (voce 114: anche col mio nominativo base, es. «IC8TEM» se uso «IC8TEM/P»);
  // IC8TEM-Claude (8/12, osservazione O5): anche le righe del DX in corso passano sempre
  auto const baseOf = [] (QString const& c) {return Radio::base_callsign (c);};
  if (nbm::alwaysShown (msg, m_config.my_callsign (),
                        {Radio::base_callsign (ui->dxCallEntry->text ().trimmed ()), Radio::base_callsign (m_hisCall)},
                        +baseOf))
    return true;
  QString call, grid;
  decoded.deCallAndGrid (call, grid);
  nbm::filterSenderAndGrid (call, grid);   // «R-10», «73» non sono locatori: rapporti e 73 seguono il mittente
  if (call.isEmpty ()) return true;
  auto const looked_up = m_logBook.countries ()->lookup (call);
  bool newOnBand {true};
  // IC8TEM-Claude (10/12, voce 145): nei modi meteor scatter «solo nuovi» non toglie righe, come «nascondi gia'
  // lavorati» (8/12, DL5WP: un ping gia' lavorato si mostra sempre); DXCC, quadrati e continenti invece valgono
  if (m_nbmFilter.onlyNew && !nbmIsMsMode ())
    {
      bool callB4, countryB4, gridB4, contB4, cqB4, ituB4;
      m_logBook.match (call, m_mode, grid, looked_up, callB4, countryB4, gridB4, contB4, cqB4, ituB4, nominalRxBand ());
      newOnBand = !countryB4 || (!grid.isEmpty () && !gridB4);
    }
  auto const& id = looked_up.dxcc;
  // voce 145: nei modi meteor scatter della finestra Filtri valgono solo i paesi (DXCC si'/no); continenti, «nascondi
  // il mio continente» e quadrati restano spenti come l'8/12 (voce 74, «deve scrivere tutto nella finestra principale»)
  return m_nbmFilter.accept (grid.left (4), QString {AD1CCty::continent (looked_up.continent)},
                             id.name, id.primary_prefix, newOnBand, nbmIsMsMode ());
}

// IC8TEM-Claude (9/12, IC8TEM): opzioni generali dei filtri come voci spuntabili (menu del pulsante Filtri della vista
// compatta, riga «Generali» della finestra Filtri). Solo stazioni LoTW e Nascondi gia' lavorati sono le voci di sempre;
// Lavorato = gruppo di bande passa dalla casella del riquadro Decodifica (stesso registro e stesse impostazioni);
// withOnlyNew aggiunge «solo nuovi (banda)» dei Filtri, che la finestra ha gia' tra le sue pillole
void MainWindow::nbmAddGeneralFilterActions (QMenu * menu, bool withOnlyNew)
{
  if (m_nbmHideNonLotw)
    {
      auto * a = menu->addAction (tr ("Only LoTW stations"));
      a->setCheckable (true);
      a->setChecked (m_nbmHideNonLotw->isChecked ());
      a->setToolTip (m_nbmHideNonLotw->toolTip ());
      connect (a, &QAction::toggled, m_nbmHideNonLotw, [this] (bool on) {if (m_nbmHideNonLotw->isChecked () != on) m_nbmHideNonLotw->setChecked (on);});
    }
  {
    auto * a = menu->addAction (tr ("Hide worked before"));
    a->setCheckable (true);
    a->setChecked (ui->actionHideB4->isChecked ());
    a->setToolTip (tr ("Hides stations already worked on this band (same option as in the Filters window)."));
    connect (a, &QAction::toggled, this, [this] (bool on) {if (ui->actionHideB4->isChecked () != on) ui->actionHideB4->trigger ();});
  }
  if (auto * grp = findChild<QCheckBox *> (QStringLiteral ("nbmWorkedByGroupBox")))
    {
      auto * a = menu->addAction (grp->text ());
      a->setCheckable (true);
      a->setChecked (grp->isChecked ());
      a->setToolTip (grp->toolTip ());
      connect (a, &QAction::toggled, grp, &QCheckBox::setChecked);
    }
  if (withOnlyNew)
    {
      auto * a = menu->addAction (tr ("Only new DXCC or grids on the band"));
      a->setCheckable (true);
      a->setChecked (m_nbmFilter.onlyNew);
      a->setToolTip (tr ("With the filters on, only stations that are a new DXCC or a new grid on this band are shown: with many countries worked it can hide almost everything"));
      connect (a, &QAction::toggled, this, [this] (bool on) {
          m_settings->setValue ("NBM/Filter/OnlyNew", on);
          m_nbmFilter.onlyNew = on;
          LOG_INFO ("Filtri: solo nuovi DXCC o quadrati sulla banda " << (on ? "acceso" : "spento") << " dal pulsante Filtri");
        });
    }
}

void MainWindow::nbmFilterDialog ()
{
  // Impaginazione come YA-NEC: schede (riquadri arrotondati) con titolo, continenti come pillole
  // da accendere, campi alti, pulsante principale blu in basso a destra
  // IC8TEM-Claude (8/12, voce 65 «Finestra Filtri unica», bozzetto docs/bozzetti/Filtri-unica-approvato): la finestra
  // prende anche i filtri che erano solo nella linguetta Filtri di WSJT-X (parole chiave, definizioni dei territori,
  // tre opzioni); la linguetta non c'e' piu'. Disposizione del bozzetto: «Si applica a» | «Continenti», DXCC | Quadrati
  // affiancati, «Parole chiave» a tutta larghezza, «Stazioni lavorate e ignorate» | «Territori», Annulla / OK.
  // Le chiavi salvate restano quelle di WSJT-X (Configuration::keyword_filters / set_keyword_filters).
  QDialog dlg {this};
  dlg.setWindowTitle (tr ("Filters: DXCC, grids, continents"));
  dlg.setMinimumWidth (940);
  auto * v = new QVBoxLayout {&dlg};
  v->setSpacing (10);
  v->setContentsMargins (16, 14, 16, 14);
  auto const kw = m_config.keyword_filters ();
  {
    auto * head = new QHBoxLayout;
    auto * title = new QLabel {QString {"⛃ "} + tr ("Filters: DXCC, grids, continents"), &dlg};
    title->setObjectName ("nbmCardTitle");
    title->setStyleSheet ("font-size: 13pt;");
    head->addWidget (title);
    head->addStretch (1);
    v->addLayout (head);
  }
  // «Filtri accesi» in alto a destra (verde = accesi, come il pulsante Filtri della vista compatta)
  auto * filtersOn = new QPushButton {tr ("Filters on"), &dlg};
  filtersOn->setObjectName ("nbmFilterOnPill");
  filtersOn->setCheckable (true);
  filtersOn->setChecked (m_nbmFilter.enabled);
  filtersOn->setToolTip (tr ("DXCC, grid and continent filters on Band activity (filtered lines stay in ALL.TXT)"));
  filtersOn->setStyleSheet (QStringLiteral ("QPushButton#nbmFilterOnPill {font-weight: 600; padding: 3px 10px;}"
                                            "QPushButton#nbmFilterOnPill:checked {background: #15803d; color: #ffffff; border: 1px solid #22c55e;}"));
  static_cast<QHBoxLayout *> (v->itemAt (0)->layout ())->addWidget (filtersOn);

  auto pillButton = [] (QString const& text, QWidget * parent) {
      auto * b = new QPushButton {text, parent};
      b->setCheckable (true);
      b->setProperty ("nbmPill", true);
      // IC8TEM-Claude (10/12, voce 114, foto): accesa la pillola e' in grassetto (NbmTheme, font-weight 600) e
      // la prima lettera si tagliava («ıascondi il mio continente»): la larghezza minima si misura sul grassetto
      QFont bold {b->font ()};
      bold.setWeight (QFont::DemiBold);
      b->setMinimumWidth (QFontMetrics {bold}.horizontalAdvance (QString {text}.replace ("&&", "&")) + 30);
      return b;
    };

  // riga 1: «Si applica a» | «Continenti»
  auto * row1 = new QHBoxLayout;
  row1->setSpacing (10);
  auto * optBox = new QGroupBox {tr ("Applies to"), &dlg};
  auto * optV = new QVBoxLayout {optBox};
  optV->setSpacing (6);
  auto * og = new QHBoxLayout;
  og->setSpacing (6);
  auto check = [&] (QString const& text, QString const& key, bool def) {
      auto * b = pillButton (text, optBox);
      b->setChecked (m_settings->value (key, def).toBool ());
      og->addWidget (b);
      return b;
    };
  auto * fDec = check (tr ("decodes"), "NBM/Filter/ForDecodes", true);
  auto * fClu = check (tr ("cluster"), "NBM/Filter/ForCluster", true);
  auto * fWp = check (tr ("Wait and Pounce"), "NBM/Filter/ForWaitPounce", false);
  auto * fSnd = check (tr ("sound alerts"), "NBM/Filter/ForSounds", false);
  auto * onlyNew = check (tr ("only new (band)"), "NBM/Filter/OnlyNew", false);
  og->addStretch (1);
  optV->addLayout (og);
  // dalla linguetta di WSJT-X: «filtri solo per Wait and Pounce, CQ: il primo...» (FiltersForWaitAndPounceOnly)
  auto * og2 = new QHBoxLayout;
  auto * wpOnly = pillButton (tr ("only for W&&P and CQ: First (everything is shown)"), optBox);
  wpOnly->setChecked (kw.waitPounceOnly);
  wpOnly->setToolTip (tr ("Use the filters only to choose whom to call (Wait and Pounce, CQ: First…): Band activity still shows all the lines"));
  og2->addWidget (wpOnly);
  og2->addStretch (1);
  optV->addLayout (og2);
  // IC8TEM-Claude (9/12, IC8TEM: «inserisci pure quelle opzioni generali che non stanno nella casella filtri»): le
  // opzioni che nella vista normale stanno sotto la casella Filtri, qui con effetto immediato
  {
    auto * og3 = new QHBoxLayout;
    og3->setSpacing (6);
    og3->addWidget (new QLabel {tr ("Worked:"), optBox});
    QMenu * proxy = new QMenu {optBox};
    proxy->hide ();
    nbmAddGeneralFilterActions (proxy, false);
    // solo LoTW e lavorati prima ci sono gia' qui sotto («Nascondi: lavorati prima, non su LoTW»): qui solo quella che mancava
    auto const* grpBox = findChild<QCheckBox *> (QStringLiteral ("nbmWorkedByGroupBox"));
    for (auto * a : proxy->actions ())
      {
        if (!grpBox || a->text () != grpBox->text ()) continue;
        auto * b = pillButton (a->text (), optBox);
        b->setToolTip (a->toolTip ());
        b->setChecked (a->isChecked ());
        connect (b, &QAbstractButton::toggled, a, &QAction::setChecked);
        og3->addWidget (b);
      }
    og3->addStretch (1);
    optV->addLayout (og3);
  }
  optV->addStretch (1);
  row1->addWidget (optBox, 1);

  auto * contBox = new QGroupBox {tr ("Continents"), &dlg};
  auto * contV = new QVBoxLayout {contBox};
  contV->setSpacing (6);
  auto * contRow = new QHBoxLayout;
  contRow->setSpacing (6);
  QList<QAbstractButton *> conts;
  auto const chosen = m_settings->value ("NBM/Filter/Continents").toStringList ();
  for (auto const& c : {"EU", "AF", "AS", "NA", "SA", "OC", "AN"})
    {
      auto * b = pillButton (c, contBox);
      b->setMinimumWidth (46);
      b->setChecked (chosen.isEmpty () || chosen.contains (c));
      conts << b;
      contRow->addWidget (b);
    }
  contRow->addStretch (1);
  contV->addLayout (contRow);
  // IC8TEM-Claude (6/12, voce 37): come JTDX, il continente del mio nominativo si nasconde con una pillola
  // (resta giusto se cambio nominativo o vado portatile); le righe per me passano sempre
  auto * contRow2 = new QHBoxLayout;
  auto * hideMine = pillButton (tr ("hide my continent"), contBox);
  hideMine->setToolTip (tr ("Hide the stations of your own continent (taken from your callsign); lines for you are always shown"));
  hideMine->setChecked (m_settings->value ("NBM/Filter/HideMyContinent", false).toBool ());
  // voce 114: solo per la foto di prova (con NBM_FILTER_GRAB la finestra si chiude senza salvare)
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_FILTER_HIDEMINE_DEMO"))
    hideMine->setChecked (true);
  contRow2->addWidget (hideMine);
  contRow2->addStretch (1);
  contV->addLayout (contRow2);
  contV->addStretch (1);
  row1->addWidget (contBox, 1);
  v->addLayout (row1);

  // riga 2: DXCC | Quadrati affiancati (la finestra non cresce in altezza)
  auto * row2 = new QHBoxLayout;
  row2->setSpacing (10);
  auto pair = [&] (QString const& head, QString const& yesKey, QString const& noKey, QString const& hint) {
      auto * box = new QGroupBox {head, &dlg};
      auto * g = new QGridLayout {box};
      g->setHorizontalSpacing (10);
      g->setVerticalSpacing (8);
      g->setColumnStretch (1, 1);
      auto * y = new QLineEdit {m_settings->value (yesKey).toString (), box};
      y->setPlaceholderText (hint);
      y->setClearButtonEnabled (true);
      auto * n = new QLineEdit {m_settings->value (noKey).toString (), box};
      n->setClearButtonEnabled (true);
      g->addWidget (new QLabel {tr ("show only"), box}, 0, 0);
      g->addWidget (y, 0, 1);
      g->addWidget (new QLabel {tr ("hide"), box}, 1, 0);
      g->addWidget (n, 1, 1);
      row2->addWidget (box, 1);
      return qMakePair (y, n);
    };
  auto const dx = pair (tr ("DXCC"), "NBM/Filter/DxccYes", "NBM/Filter/DxccNo", tr ("e.g. Italy, OH, SP"));
  auto const gr = pair (tr ("Grids"), "NBM/Filter/GridYes", "NBM/Filter/GridNo", tr ("e.g. JN*, KN05, JO6*"));
  auto * dxYes = dx.first;
  auto * dxNo = dx.second;
  auto * grYes = gr.first;
  auto * grNo = gr.second;
  v->addLayout (row2);

  // riga 3: «Parole chiave» della linguetta di WSJT-X: un campo per lista al posto delle 12 caselle
  // (nascondi = Blacklist, mostra solo = Whitelist, passa sempre = Pass); la spunta accende la lista
  auto * kwBox = new QGroupBox {tr ("Keywords (callsign or words of the message)"), &dlg};
  auto * kg = new QGridLayout {kwBox};
  kg->setHorizontalSpacing (10);
  kg->setVerticalSpacing (8);
  kg->setColumnStretch (1, 1);
  auto kwRow = [&] (int r, QString const& label, bool on, QStringList const& boxes, QString const& tip) {
      auto * cb = new QCheckBox {label, kwBox};
      cb->setChecked (on);
      cb->setToolTip (tip);
      auto * e = new QLineEdit {nbm::KeywordFilters::joinBoxes (boxes), kwBox};
      e->setClearButtonEnabled (true);
      e->setPlaceholderText (tr ("words separated by commas, e.g. TEST, /QRP"));
      e->setToolTip (tip);
      // scrivere nel campo accende la lista (come spuntare la casella di WSJT-X)
      QObject::connect (e, &QLineEdit::textEdited, cb, [cb] (QString const& t) {if (!t.trimmed ().isEmpty ()) cb->setChecked (true);});
      kg->addWidget (cb, r, 0);
      kg->addWidget (e, r, 1);
      return qMakePair (cb, e);
    };
  auto const kwHide = kwRow (0, tr ("hide"), kw.blacklisted, kw.black,
                             tr ("Hide messages containing the following callsigns or keywords:"));
  auto const kwOnly = kwRow (1, tr ("show only"), kw.whitelisted, kw.white,
                             tr ("Show only messages containing the following callsigns or keywords:"));
  auto const kwPass = kwRow (2, tr ("always pass"), kw.alwaysPass, kw.pass,
                             tr ("Always pass messages with the following keywords:"));
  auto * word2 = new QCheckBox {tr ("look only at the callsign of the calling station"), kwBox};
  word2->setChecked (kw.word2);
  word2->setToolTip (tr ("Apply the filters only to the callsign of the calling station: usually the second word of the message, the third for directional calls"));
  kg->addWidget (word2, 3, 0, 1, 2);
  v->addWidget (kwBox);

  QCheckBox * twoDays {nullptr};
  QList<QLineEdit *> terrEdits;
  {
    // le voci del vecchio menu Decodifica › Filtri, in stile YA-NEC (1/12): due schede con una tabella di
    // pillole da accendere al posto delle lunghe caselle. «Nascondi per continente» non c'e' piu': lo fanno
    // le pillole dei continenti qui sopra (le vecchie voci si spengono all'Applica).
    auto pill = [] (QAction * a, QString const& text, QWidget * parent) {
        auto * b = new QPushButton {text, parent};
        b->setCheckable (true);
        b->setProperty ("nbmPill", true);
        b->setChecked (a->isChecked ());
        b->setToolTip (a->text ().remove ('&'));
        b->setMinimumWidth (qMax (40, b->sizeHint ().width () + 8));
        QObject::connect (b, &QPushButton::toggled, a, [a] (bool on) {if (a->isChecked () != on) a->trigger ();});
        return b;
      };
    auto rowLabel = [] (QString const& t, QWidget * parent) {
        auto * l = new QLabel {t, parent};
        l->setStyleSheet ("font-weight: 600;");
        return l;
      };
    auto * cards = new QHBoxLayout;
    cards->setSpacing (10);

    // scheda 1: nascondi / ignora / evidenzia × lavorati prima sulla banda, oggi, elenco ignorati
    auto * who = new QGroupBox {tr ("Worked and ignored stations"), &dlg};
    auto * wg = new QGridLayout {who};
    wg->setHorizontalSpacing (6);
    wg->setVerticalSpacing (8);
    struct Row {QString label; QList<QAction *> acts; QAction * extra; QString extraText;};
    QList<Row> const rows {
      {tr ("Hide"), {ui->actionHideB4, ui->actionHideToday, ui->actionHideIgnored}, m_nbmHideNonLotw, tr ("not on LoTW")},
      {tr ("Ignore"), {ui->actionIgnoreB4, ui->actionIgnoreToday, ui->actionIgnoreIgnored}, nullptr, {}},
      {tr ("Highlight"), {ui->actionHighlightB4, ui->actionHighlightToday, ui->actionHighlightIgnored},
       ui->actionHighlight_Whitelist_entries, tr ("whitelist")}};
    QStringList const cell {tr ("worked before"), tr ("worked today"), tr ("ignore list")};
    for (int r = 0; r < rows.size (); ++r)
      {
        wg->addWidget (rowLabel (rows[r].label, who), r + 1, 0);
        for (int c = 0; c < rows[r].acts.size (); ++c)
          if (rows[r].acts[c]) wg->addWidget (pill (rows[r].acts[c], cell[c], who), r + 1, c + 1);
        if (rows[r].extra) wg->addWidget (pill (rows[r].extra, rows[r].extraText, who), r + 1, 4);
      }
    int r = rows.size () + 1;
    {
      // IC8TEM-Claude (4/12, da JTDX): nascondi per tipo di messaggio (FT8/FT4)
      wg->addWidget (rowLabel (tr ("Hide messages"), who), r, 0);
      if (m_nbmHideFreeText) wg->addWidget (pill (m_nbmHideFreeText, tr ("free text"), who), r, 1);
      if (m_nbmHideContest) wg->addWidget (pill (m_nbmHideContest, tr ("contest"), who), r, 2);
      if (m_nbmHideTelemetry) wg->addWidget (pill (m_nbmHideTelemetry, tr ("telemetry"), who), r, 3);
      ++r;
      // voce 252 (JTDX rc9)
      if (m_nbmHideHashCall) wg->addWidget (pill (m_nbmHideHashCall, tr ("<...> calls"), who), r, 1);
      if (m_nbmHideUnknownDxcc) wg->addWidget (pill (m_nbmHideUnknownDxcc, tr ("unknown DXCC"), who), r, 2);
      if (m_nbmOnlyCqEnds) wg->addWidget (pill (m_nbmOnlyCqEnds, tr ("only CQ/RR73/73"), who), r, 3);
      ++r;
    }
    // dalla linguetta di WSJT-X: «lavorati oggi» vale anche per ieri (TwoDays)
    twoDays = new QCheckBox {tr ("worked today also counts for yesterday (UTC)"), who};
    twoDays->setChecked (kw.twoDays);
    twoDays->setToolTip (tr ("Hide, ignore and highlight «worked today» use the stations worked today and yesterday (UTC)"));
    wg->addWidget (twoDays, r, 0, 1, 5);
    wg->setRowStretch (r + 1, 1);
    wg->setColumnStretch (5, 1);
    cards->addWidget (who, 1);

    // scheda 2: territori 1-4, nascondi o evidenzia, e sotto le loro definizioni (erano nella linguetta di WSJT-X)
    auto * terr = new QGroupBox {tr ("Territories"), &dlg};
    auto * tg = new QGridLayout {terr};
    tg->setHorizontalSpacing (6);
    tg->setVerticalSpacing (8);
    for (int c = 0; c < 4; ++c)
      {
        auto * h = new QLabel {QString::number (c + 1), terr};
        h->setObjectName ("nbmMuted");
        h->setAlignment (Qt::AlignCenter);
        tg->addWidget (h, 0, c + 1);
      }
    QList<QAction *> const hideT {ui->actionHideTerritory1, ui->actionHideTerritory2, ui->actionHideTerritory3, ui->actionHideTerritory4};
    QList<QAction *> const hiT {ui->actionHighlightTerritory1, ui->actionHighlightTerritory2, ui->actionHighlightTerritory3, ui->actionHighlightTerritory4};
    tg->addWidget (rowLabel (tr ("Hide"), terr), 1, 0);
    tg->addWidget (rowLabel (tr ("Highlight"), terr), 2, 0);
    for (int c = 0; c < 4; ++c)
      {
        tg->addWidget (pill (hideT[c], QString::number (c + 1), terr), 1, c + 1);
        tg->addWidget (pill (hiT[c], QString::number (c + 1), terr), 2, c + 1);
      }
    for (int t = 0; t < nbm::KeywordFilters::territories; ++t)
      {
        auto * l = new QLabel {tr ("Territory %1").arg (t + 1), terr};
        l->setObjectName ("nbmMuted");
        auto * e = new QLineEdit {kw.territory.value (t), terr};
        e->setClearButtonEnabled (true);
        e->setToolTip (tr ("Country name (or part of it) as in the DXCC list, e.g. Italy"));
        tg->addWidget (l, 3 + t, 0);
        tg->addWidget (e, 3 + t, 1, 1, 5);
        terrEdits << e;
      }
    tg->setColumnStretch (5, 1);
    cards->addWidget (terr, 1);
    v->addLayout (cards);
  }
  auto * note = new QLabel {tr ("Grids with 4 or 6 characters, with * as wildcard. Filtered lines stay in ALL.TXT. "
                                "«Filters» box on the main window to switch them on and off."), &dlg};
  note->setWordWrap (true);
  note->setObjectName ("nbmMuted");
  v->addWidget (note);
  auto * buttons = new QHBoxLayout;
  auto * reset = new QPushButton {tr ("Reset"), &dlg};
  auto * cancel = new QPushButton {tr ("Cancel"), &dlg};
  auto * apply = new QPushButton {tr ("OK"), &dlg};
  apply->setDefault (true);
  buttons->addWidget (reset);
  buttons->addStretch (1);
  buttons->addWidget (cancel);
  buttons->addWidget (apply);
  v->addLayout (buttons);
  connect (reset, &QPushButton::clicked, &dlg, [&] {
      for (auto * b : conts) b->setChecked (true);
      for (auto * e : {dxYes, dxNo, grYes, grNo, kwHide.second, kwOnly.second, kwPass.second}) e->clear ();
      for (auto * b : {kwHide.first, kwOnly.first, kwPass.first}) b->setChecked (false);
      onlyNew->setChecked (false);
      hideMine->setChecked (false);
    });
  connect (cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
  connect (apply, &QPushButton::clicked, &dlg, &QDialog::accept);
  if (qEnvironmentVariableIsSet ("NBM_FILTER_DEMO")) QTimer::singleShot (30000, &dlg, &QDialog::reject);
  // prova a vista senza schermo (come NBM_SETTINGS_GRAB): NBM_FILTER_GRAB=<file.png> salva la finestra e la chiude
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_FILTER_GRAB"))
    QTimer::singleShot (1500, &dlg, [&dlg] {
        dlg.grab ().save (qEnvironmentVariable ("NBM_FILTER_GRAB"));
        dlg.reject ();
      });
  if (dlg.exec () != QDialog::Accepted) return;
  QStringList c;
  bool all {true};
  for (auto * b : conts)
    {
      if (b->isChecked ()) c << b->text ();
      else all = false;
    }
  m_settings->setValue ("NBM/Filter/Continents", all ? QStringList {} : c);
  m_settings->setValue ("NBM/Filter/HideMyContinent", hideMine->isChecked ());
  // «Nascondi per continente» del vecchio menu: ora lo fanno le pillole dei continenti, le vecchie voci si spengono
  for (auto * old : {ui->actionHideEU, ui->actionHideNA, ui->actionHideSA, ui->actionHideAS, ui->actionHideAF, ui->actionHideOC, ui->actionHideAN})
    if (old && old->isChecked ()) old->trigger ();
  m_settings->setValue ("NBM/Filter/DxccYes", dxYes->text ());
  m_settings->setValue ("NBM/Filter/DxccNo", dxNo->text ());
  m_settings->setValue ("NBM/Filter/GridYes", grYes->text ());
  m_settings->setValue ("NBM/Filter/GridNo", grNo->text ());
  m_settings->setValue ("NBM/Filter/OnlyNew", onlyNew->isChecked ());
  m_settings->setValue ("NBM/Filter/ForDecodes", fDec->isChecked ());
  m_settings->setValue ("NBM/Filter/ForCluster", fClu->isChecked ());
  m_settings->setValue ("NBM/Filter/ForWaitPounce", fWp->isChecked ());
  m_settings->setValue ("NBM/Filter/ForSounds", fSnd->isChecked ());
  // i filtri della vecchia linguetta, con le chiavi di WSJT-X
  auto out = kw;
  out.black = nbm::KeywordFilters::splitToBoxes (kwHide.second->text ());
  out.white = nbm::KeywordFilters::splitToBoxes (kwOnly.second->text ());
  out.pass = nbm::KeywordFilters::splitToBoxes (kwPass.second->text ());
  out.blacklisted = kwHide.first->isChecked ();
  out.whitelisted = kwOnly.first->isChecked ();
  out.alwaysPass = kwPass.first->isChecked ();
  out.word2 = word2->isChecked ();
  out.waitPounceOnly = wpOnly->isChecked ();
  out.twoDays = twoDays->isChecked ();
  for (int t = 0; t < terrEdits.size (); ++t) out.territory[t] = terrEdits[t]->text ().trimmed ();
  m_config.set_keyword_filters (out);
  nbmLoadFilter ();
  // «Filtri accesi»: stessa strada della casella «Filtri» (registro, impostazioni, pulsante della vista compatta)
  if (filtersOn->isChecked () != m_nbmFilter.enabled)
    {
      if (m_nbmFilterBox) m_nbmFilterBox->setChecked (filtersOn->isChecked ());
      else
        {
          m_settings->setValue ("NBM/Filter/On", filtersOn->isChecked ());
          m_nbmFilter.enabled = filtersOn->isChecked ();
          LOG_INFO ("Filtri decodifiche: " << (m_nbmFilter.enabled ? "accesi" : "spenti"));
        }
    }
  LOG_INFO ("Filtri aggiornati: continenti " << c.join (' ') << ", DXCC si' " << dxYes->text ()
            << ", DXCC no " << dxNo->text () << ", quadrati si' " << grYes->text () << ", quadrati no " << grNo->text ()
            << ", solo nuovi " << onlyNew->isChecked () << ", nascondi il mio continente " << hideMine->isChecked ()
            << ", parole nascondi " << out.blacklisted << " [" << kwHide.second->text () << "], mostra solo " << out.whitelisted
            << " [" << kwOnly.second->text () << "], passa sempre " << out.alwaysPass << " [" << kwPass.second->text ()
            << "], solo chi chiama " << out.word2 << ", solo W&P/CQ primo " << out.waitPounceOnly << ", oggi e ieri " << out.twoDays);
}

// ---------------------------------------------------------------- DX cluster (G4 popup 5, 10, 11)
void MainWindow::nbmApplyClusterSettings ()
{
  nbm::ClusterSettings cs;
  cs.server = m_settings->value ("NBM/Cluster/Server").toString ();
  cs.backup = m_settings->value ("NBM/Cluster/Backup").toString ();
  cs.callsign = m_settings->value ("NBM/Cluster/Call", m_config.my_callsign ()).toString ();
  if (cs.callsign.isEmpty ()) cs.callsign = m_config.my_callsign ();
  cs.password = m_nbmCluster->settings ().password;
  if (cs.password.isEmpty () && !cs.callsign.isEmpty () && nbm::keychain::available ()
      && m_settings->value ("NBM/Cluster/PasswordInKeychain", false).toBool ())
    cs.password = nbm::keychain::load ("NBMODES-IC8TEM/DX cluster", cs.callsign);   // solo dal portachiavi
  cs.startup = m_settings->value ("NBM/Cluster/Startup").toString ().split ('\n', SkipEmptyParts);
  cs.autoReconnect = m_settings->value ("NBM/Cluster/AutoReconnect", true).toBool ();
  cs.useBackup = m_settings->value ("NBM/Cluster/UseBackup", false).toBool ();
  m_nbmCluster->setSettings (cs);
}

// IC8TEM-Claude (8/12, IC8TEM: «da LIVETROPOVHF ti prendi la routine di aggiornamento dei locatori. puoi inserire anche il
// cluster dm4x come ulteriore login per le sottolineature gialle. mi raccomando allunga i tempi di timeout. da li puoi
// ricavare aggiornamenti per il call3»). DM4X (dm4x.ddns.net:8500) inoltra gli spot di PSKReporter come un DX cluster:
//   - spot col mio nominativo come DX: chi spotta mi ha ricevuto -> sottolineatura gialla subito (30 minuti);
//   - come in LIVETROPOVHF (AppState, CallDb.SetCluster): il primo locatore del commento («KN09TP<>JN70») e' quello che
//     la stazione che spotta dichiara di se': se ha 6 caratteri e CALL3.TXT dice altro, CALL3.TXT si corregge.
// Login col mio nominativo e SSID -7 (LIVETROPOVHF usa lo stesso cluster col nominativo senza SSID: i due non si scalzano);
// collegamento atteso 60 s e nuovi tentativi da 60 s in su.
void MainWindow::nbmDm4xApply (bool on)
{
  if (!m_nbmDm4x) return;
  on = on && m_settings->value ("NBM/Dm4x/On", true).toBool () && !m_config.my_callsign ().isEmpty ()
       && !qEnvironmentVariableIsSet ("NBM_TEST_GUI") && !QStandardPaths::isTestModeEnabled ();
  if (on == (m_nbmDm4x->isConnected () || m_nbmDm4x->property ("nbmWanted").toBool ())) return;
  m_nbmDm4x->setProperty ("nbmWanted", on);
  if (!on) {m_nbmDm4x->disconnectFromCluster (); return;}
  nbm::ClusterSettings cs;
  cs.server = m_settings->value ("NBM/Dm4x/Server", QStringLiteral ("dm4x.ddns.net:8500")).toString ();
  cs.callsign = m_settings->value ("NBM/Dm4x/Login", Radio::base_callsign (m_config.my_callsign ()) + QStringLiteral ("-7")).toString ();
  cs.autoReconnect = true;
  cs.connectTimeoutS = 60;
  cs.minRetryS = 60;
  m_nbmDm4x->setSettings (cs);
  m_nbmDm4x->connectToCluster ();
}

void MainWindow::nbmSetupCluster ()
{
  m_nbmDm4x = new nbm::ClusterClient {this};
  connect (m_nbmDm4x, &nbm::ClusterClient::problem, this, [this] (QString const& e) {nbmNetProblem (QStringLiteral ("DM4X"), e);});
  connect (m_nbmDm4x, &nbm::ClusterClient::healthy, this, [this] {nbmNetOk (QStringLiteral ("DM4X"));});
  connect (m_nbmDm4x, &nbm::ClusterClient::spot, this, [this] (nbm::ClusterSpot const& s) {
      static QRegularExpression const ssid {R"((-#|-[0-9]{1,2}|[-/_]SDR)$)"};
      auto base = [] (QString c) {c = c.toUpper ().trimmed (); c.remove (ssid); return c;};
      QString const spotter = base (s.spotter);
      QString const me = Radio::base_callsign (m_config.my_callsign ()).toUpper ();
      if (spotter.isEmpty () || spotter == me) return;
      // chi spotta mi ha ricevuto
      if (!me.isEmpty () && Radio::base_callsign (base (s.dx)) == me)
        {
          bool const fresh = !nbm::pskHeardMe ().contains (spotter);
          nbm::pskHeardAddLive (spotter, QDateTime::currentMSecsSinceEpoch ());
          if (fresh) LOG_INFO ("DM4X: " << spotter.toStdString () << " mi ha ricevuto (" << s.comment.toStdString () << ")");
        }
      // locatore dichiarato da chi spotta (il primo dei due nel commento)
      static QRegularExpression const loc {R"(\b([A-R]{2}[0-9]{2}(?:[A-X]{2})?)\b)", QRegularExpression::CaseInsensitiveOption};
      QStringList locs;
      auto it = loc.globalMatch (s.comment);
      while (it.hasNext ()) locs << it.next ().captured (1).toUpper ();
      if (locs.size () >= 2 && locs.first ().size () == 6 && m_nbmG7) m_nbmG7->clusterCorrection (spotter, locs.first ());
      // IC8TEM-Claude (8/12, Attivita' del mercoledi'): quarta fonte del confronto (chi spotta, poi la stazione spottata)
      if (locs.size () >= 2) {nbm::locatorVote ().note (nbm::LocatorVote::Dm4x, spotter, locs[0]); nbm::locatorVote ().note (nbm::LocatorVote::Dm4x, base (s.dx), locs[1]);}
      else if (locs.size () == 1) nbm::locatorVote ().note (nbm::LocatorVote::Dm4x, base (s.dx), locs[0]);
    });
  QTimer::singleShot (15000, this, [this] {nbmDm4xApply (nbm::workedStyle ().pskUnderline);});
  m_nbmCluster = new nbm::ClusterClient {this};
  // IC8TEM-Claude (7/12, voce 30 seconda parte, IC8TEM: «errori di rete nel riquadro Stato»): il cluster nella riga
  // Rete (prima lo stato si vedeva solo nella sua finestra); il cluster riprova da solo, «Riconnetti» toglie la riga
  connect (m_nbmCluster, &nbm::ClusterClient::problem, this, [this] (QString const& e) {
      nbmNetProblem (QStringLiteral ("DX cluster"), e);
    });
  connect (m_nbmCluster, &nbm::ClusterClient::healthy, this, [this] {nbmNetOk (QStringLiteral ("DX cluster"));});
  nbmApplyClusterSettings ();
  connect (m_nbmCluster, &nbm::ClusterClient::spot, this, [this] (nbm::ClusterSpot const& s) {
      m_nbmSpots.prepend ({s.utc, s.kHz, s.dx, s.grid, s.comment, s.spotter, s.band (), s.mode ()});
      // IC8TEM-Claude (10/12, voce 154, revisione): al massimo 500 spot del cluster, contati a parte dai POTA (ne
      // arrivano al massimo 300): prima il tetto unico toglieva i POTA a ogni spot del cluster
      int cluster = 0;
      for (int i = 0; i < m_nbmSpots.size (); ++i)
        if (m_nbmSpots[i].size () <= 8 && ++cluster > 500) m_nbmSpots.removeAt (i--);
      // tabella ricostruita al massimo ogni 1,5 s: con il pulsante HF un cluster manda anche piu' spot al secondo
      // e su un PC vecchio a 2 core il ridisegno di centinaia di righe a ogni spot fermerebbe la finestra
      if (m_nbmClusterWin)
        if (auto * t = m_nbmClusterWin->findChild<QTimer *> ("nbmClusterRefreshTimer"))
          if (!t->isActive ()) t->start ();
    });
  auto * win = new QAction {tr ("DX cluster…"), this};
  connect (win, &QAction::triggered, this, [this] {nbmClusterWindow ();});
  m_nbmChatMenu->addAction (win);   // Accessori ▸ Chat & Cluster
  auto * set = new QAction {tr ("DX cluster settings…"), this};
  connect (set, &QAction::triggered, this, [this] {nbmClusterSettings ();});
  m_nbmChatMenu->addAction (set);
  // G4 popup 5: tasto destro sulle decodifiche = spot al DX cluster
  auto hook = [this] (QMenu * menu, QString const& text) {
      if (text.trimmed ().isEmpty ()) return;
      auto * a = menu->addAction (tr ("Spot to DX cluster…"));
      connect (a, &QAction::triggered, this, [this, text] {nbmClusterSpotDialog (text);});
      // IC8TEM-Claude (4/12, JTDX-2): seconda voce per DXSummit, solo se l'operatore l'ha abilitata
      // (l'aggancio del menu e' uno solo: va aggiunta qui, non con un secondo setNbmContextHook)
      if (m_settings->value ("NBM/DxSummit/Enabled", false).toBool ())
        {
          auto * d = menu->addAction (tr ("Spot to DXSummit…"));
          connect (d, &QAction::triggered, this, [this, text] {nbmClusterSpotDialog (text, true);});
        }
    };
  ui->decodedTextBrowser->setNbmContextHook (hook);
  ui->decodedTextBrowser2->setNbmContextHook (hook);
  // IC8TEM-Claude (4/12, JTDX-2): prova della finestra DXSummit (non invia nulla in NBM_TEST_GUI)
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_DXSUMMIT_DEMO"))
    QTimer::singleShot (4000, this, [this] {nbmClusterSpotDialog ("133100 -12  0.2 1500 ~  CQ SP9ABC KN09", true);});
  if (m_settings->value ("NBM/Cluster/Connected", false).toBool ()
      && !m_settings->value ("NBM/Cluster/Server").toString ().isEmpty ()
      && !qEnvironmentVariableIsSet ("NBM_TEST_GUI"))
    m_nbmCluster->connectToCluster ();
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_CLUSTER_DEMO"))
    QTimer::singleShot (4000, this, [this] {
        auto const now = QDateTime::currentDateTimeUtc ();
        for (auto const& l : {"DX de EA8XYZ:     50313.0  EA8XYZ       IL18 FT8 CQ DX                1325Z",
                              "DX de I4XYZ:     144174.0  YO2XYZ       KN05 FT8 -08                  1327Z",
                              "DX de F6XYZ:     432065.0  G4XYZ        IO91 Q65-30A -22              1328Z",
                              "DX de DL1ABC:    144360.0  OH9ZZZ       KP36 MSK144 ping 140 ms       1330Z",
                              "DX de IK7XXX:    144174.0  SP9ABC       KN09 FT8 -12 dB               1331Z"})
          {
            nbm::ClusterSpot s;
            if (nbm::ClusterSpot::parse (l, s, now))
              m_nbmSpots.prepend ({s.utc, s.kHz, s.dx, s.grid, s.comment, s.spotter, s.band (), s.mode ()});
          }
        if (qgetenv ("NBM_CLUSTER_DEMO") == "settings") nbmClusterSettings ();
        else if (qgetenv ("NBM_CLUSTER_DEMO") == "spot") nbmClusterSpotDialog ("133100 -12  0.2 1500 ~  CQ SP9ABC KN09");
        else nbmClusterWindow ();
      });
}

void MainWindow::nbmClusterWindow ()
{
  if (m_nbmClusterWin)
    {
      m_nbmClusterWin->show ();
      m_nbmClusterWin->raise ();
      return;
    }
  auto * dlg = new QDialog {this, Qt::Window};
  m_nbmClusterWin = dlg;
  dlg->setAttribute (Qt::WA_DeleteOnClose);
  dlg->setWindowTitle (tr ("DX cluster"));
  dlg->resize (860, 420);
  auto * v = new QVBoxLayout {dlg};
  auto * head = new QHBoxLayout;
  auto * title = new QLabel {QString {"📡 "} + tr ("DX cluster (separate window)"), dlg};
  title->setObjectName ("nbmCardTitle");
  auto * state = new QLabel {dlg};
  state->setObjectName ("nbmMuted");
  auto showState = [this, state] (QString const& st = {}) {
      auto const srv = m_nbmCluster->currentServer ().isEmpty () ? m_settings->value ("NBM/Cluster/Server").toString ()
                                                                 : m_nbmCluster->currentServer ();
      state->setText (QString {"%1 · %2 · %3"}.arg (srv.section (':', 0, 0), m_nbmCluster->settings ().callsign,
                                                    st.isEmpty () ? (m_nbmCluster->isConnected () ? tr ("connected") : tr ("disconnected")) : st));
    };
  showState ();
  connect (m_nbmCluster, &nbm::ClusterClient::stateChanged, state, showState);
  head->addWidget (title);
  head->addStretch (1);
  auto * potaState = new QLabel {dlg};   // voce 154: stato della lettura POTA
  potaState->setObjectName ("nbmMuted");
  head->addWidget (potaState);
  head->addSpacing (12);
  head->addWidget (state);
  v->addLayout (head);
  auto * filters = new QHBoxLayout;
  filters->addWidget (new QLabel {tr ("Bands"), dlg});
  // voce 154: «6 m» salvato dalle versioni di prima (testo del pulsante) vale come «6m»
  auto const bandsOn = m_settings->value ("NBM/Cluster/Bands", QStringList {"6m", "4m", "2m", "70cm", "23cm"}).toStringList ().replaceInStrings (" ", "");
  auto const modesOn = m_settings->value ("NBM/Cluster/Modes", QStringList {"FT8", "MSK144", "Q65", "CW/SSB"}).toStringList ();
  // IC8TEM-Claude (10/12, voce 154): si salva il valore («6m»), non il testo del pulsante («6 m»): prima, dopo un clic
  // su una banda, il filtro confrontava «6 m» con la banda «6m» dello spot e la tabella restava vuota
  auto toggle = [this, dlg, filters] (QString const& text, bool on, QString const& key, QString const& value) {
      auto * b = new QPushButton {text, dlg};
      b->setCheckable (true);
      b->setChecked (on);
      b->setProperty ("nbmKey", key);
      b->setProperty ("nbmValue", value);
      b->setStyleSheet ("QPushButton:checked {background: #1e6fd9; color: white; border-color: #1e6fd9;}");
      connect (b, &QPushButton::toggled, this, [this, b, key] (bool) {
          QStringList list;
          for (auto * o : b->parentWidget ()->findChildren<QPushButton *> ())
            if (o->property ("nbmKey").toString () == key && o->isChecked ()) list << o->property ("nbmValue").toString ();
          m_settings->setValue (key, list);
          nbmClusterRefresh ();
        });
      filters->addWidget (b);
      return b;
    };
  // voce 154: «HF» = 160-10 m in un solo pulsante (gli spot POTA sono quasi tutti in HF); spento di serie come prima
  auto * hfButton = toggle (QStringLiteral ("HF"), bandsOn.contains ("HF"), "NBM/Cluster/Bands", QStringLiteral ("HF"));
  for (auto const& b : {"6m", "4m", "2m", "70cm", "23cm"}) toggle (QString {b}.replace ("m", " m").replace ("c m", " cm"), bandsOn.contains (b), "NBM/Cluster/Bands", QString {b});
  filters->addSpacing (16);
  filters->addWidget (new QLabel {tr ("Modes"), dlg});
  for (auto const& m : {"FT8", "MSK144", "Q65", "CW/SSB"}) toggle (m, modesOn.contains (m), "NBM/Cluster/Modes", QString {m});
  filters->addSpacing (16);
  // IC8TEM-Claude (10/12, voce 154, IC8TEM: «ok apri sessione e compila», idea da AetherSDR): fonte POTA, spenta di serie.
  // Si legge https://api.pota.app/spot/activator ogni 90 s solo con questa finestra aperta e il pulsante acceso: la
  // lettura vive con la finestra (chiusa la finestra, niente rete). Righe POTA con lo sfondo verde e «POTA» come spotter.
  auto * potaButton = new QPushButton {QStringLiteral ("POTA"), dlg};
  potaButton->setCheckable (true);
  potaButton->setChecked (m_settings->value ("NBM/Cluster/Pota", false).toBool ());
  potaButton->setToolTip (tr ("Parks on the Air activators (api.pota.app), read every 90 s while this window is open"));
  potaButton->setStyleSheet ("QPushButton:checked {background: #2e7d32; color: white; border-color: #2e7d32;}");
  filters->addWidget (potaButton);
  auto * pota = new nbm::PotaFeed {dlg};
  pota->setObjectName ("nbmPotaFeed");
  bool const potaDemo = qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_POTA_DEMO");
  if (potaDemo) pota->setDemoFile (qEnvironmentVariable ("NBM_POTA_DEMO"));   // prove a vista senza rete
  bool const potaNet = potaDemo || !qEnvironmentVariableIsSet ("NBM_TEST_GUI");
  connect (pota, &nbm::PotaFeed::spots, this, [this, potaState] (QList<nbm::pota::Spot> const& list) {
      // l'elenco POTA e' sempre completo: si tolgono i vecchi e si mettono i nuovi, poi tutto in ordine di ora
      for (int i = m_nbmSpots.size () - 1; i >= 0; --i)
        if (m_nbmSpots[i].size () > 8 && m_nbmSpots[i][8].toString () == QLatin1String {"POTA"}) m_nbmSpots.removeAt (i);
      for (auto const& p : list)
        m_nbmSpots.append (QVariantList {p.spot.utc, p.spot.kHz, p.spot.dx, p.spot.grid, p.spot.comment, p.spot.spotter,
                                         p.spot.band (), nbm::pota::modeKey (p.mode), QStringLiteral ("POTA")});
      std::stable_sort (m_nbmSpots.begin (), m_nbmSpots.end (), [] (QVariantList const& a, QVariantList const& b) {
          return a[0].toDateTime () > b[0].toDateTime ();
        });
      potaState->setText (tr ("POTA: %1 spots, %2 UTC").arg (list.size ()).arg (QDateTime::currentDateTimeUtc ().toString ("hh:mm")));
      nbmClusterRefresh ();
    });
  connect (pota, &nbm::PotaFeed::problem, this, [this, potaState] (QString const& e) {
      potaState->setText (tr ("POTA: %1").arg (e));
      nbmNetProblem (QStringLiteral ("POTA"), e);
    });
  connect (pota, &nbm::PotaFeed::healthy, this, [this] {nbmNetOk (QStringLiteral ("POTA"));});
  // finestra chiusa: niente errori POTA nel riquadro Stato (non su destroyed: alla chiusura del programma MainWindow e'
  // gia' smontata quando si distruggono le finestre figlie)
  connect (dlg, &QDialog::finished, this, [this] {nbmNetOk (QStringLiteral ("POTA"));});
  connect (potaButton, &QPushButton::toggled, this, [this, pota, potaNet, potaState, hfButton] (bool on) {
      m_settings->setValue ("NBM/Cluster/Pota", on);
      LOG_INFO ("Finestra del cluster: POTA " << (on ? "acceso" : "spento"));
      if (on && !hfButton->isChecked ()) hfButton->setChecked (true);   // altrimenti la tabella resterebbe quasi vuota
      if (!on)
        {
          for (int i = m_nbmSpots.size () - 1; i >= 0; --i)
            if (m_nbmSpots[i].size () > 8 && m_nbmSpots[i][8].toString () == QLatin1String {"POTA"}) m_nbmSpots.removeAt (i);
          potaState->clear ();
          nbmNetOk (QStringLiteral ("POTA"));
        }
      pota->setActive (on && potaNet);
      nbmClusterRefresh ();
    });
  pota->setActive (potaButton->isChecked () && potaNet);
  // voce 154: foto di prova senza rete (NBM_TEST_GUI + NBM_POTA_DEMO=<json finto> + NBM_POTA_GRAB=<png>): POTA acceso e foto
  if (potaDemo && qEnvironmentVariableIsSet ("NBM_POTA_GRAB"))
    {
      QTimer::singleShot (500, potaButton, [potaButton] {potaButton->setChecked (true);});
      QTimer::singleShot (4000, dlg, [dlg] {dlg->grab ().save (qEnvironmentVariable ("NBM_POTA_GRAB"));});
    }
  auto * onlyNew = new QCheckBox {tr ("only new grids/DXCC"), dlg};
  onlyNew->setChecked (m_settings->value ("NBM/Cluster/OnlyNew", false).toBool ());
  connect (onlyNew, &QCheckBox::toggled, this, [this] (bool on) {m_settings->setValue ("NBM/Cluster/OnlyNew", on); nbmClusterRefresh ();});
  filters->addWidget (onlyNew);
  filters->addStretch (1);
  v->addLayout (filters);
  auto * table = new QTableWidget {0, 7, dlg};
  table->setObjectName ("nbmClusterTable");
  table->setHorizontalHeaderLabels ({"UTC", "kHz", "DX", "Loc", tr ("Comment"), "Spotter", "LoTW"});
  table->horizontalHeader ()->setSectionResizeMode (4, QHeaderView::Stretch);
  table->verticalHeader ()->hide ();
  table->setSelectionBehavior (QAbstractItemView::SelectRows);
  table->setEditTriggers (QAbstractItemView::NoEditTriggers);
  table->setShowGrid (false);
  v->addWidget (table, 1);
  auto * refreshTimer = new QTimer {dlg};   // voce 154: un solo ridisegno ogni 1,5 s per gli spot in arrivo
  refreshTimer->setObjectName ("nbmClusterRefreshTimer");
  refreshTimer->setSingleShot (true);
  refreshTimer->setInterval (1500);
  connect (refreshTimer, &QTimer::timeout, this, [this] {nbmClusterRefresh ();});
  auto qsy = [this, table] (int row, bool call) {
      auto * it = table->item (row, 0);
      if (!it) return;
      auto const kHz = table->item (row, 1)->text ().toDouble ();
      auto const dx = table->item (row, 2)->text ();
      auto const grid = table->item (row, 3)->text ();
      LOG_INFO ("DX cluster: QSY " << kHz << " kHz su " << dx << (call ? " e chiamata" : ""));
      if (!m_transmitting) requestNominalFrequencyChange (Frequency (qRound64 (kHz * 1000.0)), FrequencyRequestOrigin::User);
      ui->dxCallEntry->setText (dx);
      if (!grid.isEmpty ()) ui->dxGridEntry->setText (grid);
      genStdMsgs (m_rpt);
      // IC8TEM-Claude (10/12, voce 154, revisione): spot in SSB o CW (quasi tutti i POTA, con il pulsante HF): il doppio
      // clic fa solo QSY e nominativo, mai la TX automatica in un modo digitale sopra una stazione in fonia
      if (call && it->data (Qt::UserRole).toString () == QLatin1String {"CW/SSB"})
        {
          LOG_INFO ("DX cluster: spot CW/SSB, niente TX automatica");
          return;
        }
      if (call)
        {
          ui->txrb1->setChecked (true);
          setAutoTxEnabled (true, TxControlOrigin::Local);
        }
    };
  connect (table, &QTableWidget::cellClicked, this, [qsy] (int r, int) {qsy (r, false);});
  connect (table, &QTableWidget::cellDoubleClicked, this, [qsy] (int r, int) {qsy (r, true);});
  auto * hint = new QLabel {tr ("Click = QSY and DX call · double click = QSY and call · row colours as the decodes (JTDX)")
                            + QStringLiteral (" · ") + tr ("green rows = POTA"), dlg};
  hint->setObjectName ("nbmMuted");
  v->addWidget (hint);
  auto * buttons = new QHBoxLayout;
  auto * manual = new QPushButton {tr ("Manual spot…"), dlg};
  auto * command = new QPushButton {tr ("Cluster command…"), dlg};
  auto * settings = new QPushButton {tr ("Settings"), dlg};
  auto * link = new QPushButton {m_nbmCluster->isConnected () ? tr ("Disconnect") : tr ("Connect"), dlg};
  auto * close = new QPushButton {tr ("Close"), dlg};
  buttons->addWidget (manual);
  buttons->addWidget (command);
  buttons->addWidget (settings);
  buttons->addWidget (link);
  buttons->addStretch (1);
  buttons->addWidget (close);
  v->addLayout (buttons);
  connect (m_nbmCluster, &nbm::ClusterClient::stateChanged, link, [this, link] {
      link->setText (m_nbmCluster->isConnected () ? tr ("Disconnect") : tr ("Connect"));
    });
  connect (link, &QPushButton::clicked, this, [this] {
      if (m_nbmCluster->isConnected ())
        {
          m_settings->setValue ("NBM/Cluster/Connected", false);
          m_nbmCluster->disconnectFromCluster ();
        }
      else
        {
          if (m_settings->value ("NBM/Cluster/Server").toString ().isEmpty ()) {nbmClusterSettings (); return;}
          m_settings->setValue ("NBM/Cluster/Connected", true);
          nbmApplyClusterSettings ();
          m_nbmCluster->connectToCluster ();
        }
    });
  connect (manual, &QPushButton::clicked, this, [this] {nbmClusterSpotDialog ({});});
  connect (command, &QPushButton::clicked, this, [this, dlg] {
      bool ok {false};
      auto const c = QInputDialog::getText (dlg, tr ("Cluster command"), tr ("Command (e.g. sh/dx 20):"), QLineEdit::Normal, {}, &ok);
      if (ok && !c.trimmed ().isEmpty ()) m_nbmCluster->sendCommand (c.trimmed ());
    });
  connect (settings, &QPushButton::clicked, this, [this] {nbmClusterSettings ();});
  connect (close, &QPushButton::clicked, dlg, &QDialog::close);
  nbmClusterRefresh ();
  dlg->show ();
}

void MainWindow::nbmClusterRefresh ()
{
  if (!m_nbmClusterWin) return;
  auto * table = m_nbmClusterWin->findChild<QTableWidget *> ("nbmClusterTable");
  if (!table) return;
  auto const bands = m_settings->value ("NBM/Cluster/Bands", QStringList {"6m", "4m", "2m", "70cm", "23cm"}).toStringList ().replaceInStrings (" ", "");   // voce 154
  auto const modes = m_settings->value ("NBM/Cluster/Modes", QStringList {"FT8", "MSK144", "Q65", "CW/SSB"}).toStringList ();
  bool const onlyNew = m_settings->value ("NBM/Cluster/OnlyNew", false).toBool ();
  bool const potaOn = m_settings->value ("NBM/Cluster/Pota", false).toBool ();   // voce 154
  // voce 154: righe preparate prima e messe in tabella in un colpo solo (prima insertRow una alla volta)
  struct Row {QStringList cells; QString modeKey; QString spotter; bool isPota, isNew, countryB4, gridB4, hasGrid;};
  QList<Row> rows;
  for (auto const& s : m_nbmSpots)
    {
      if (rows.size () >= 400) break;   // le piu' recenti bastano

      auto const dx = s[2].toString ();
      auto const grid = s[3].toString ();
      auto const band = s[6].toString ();
      auto const mode = s[7].toString ();
      bool const isPota = s.size () > 8 && s[8].toString () == QLatin1String {"POTA"};
      if (isPota && !potaOn) continue;
      auto modeKey = mode;
      if (mode == "FT4") modeKey = "FT8";
      if (!bands.contains (nbm::pota::isHf (band) ? QStringLiteral ("HF") : band) || !modes.contains (modeKey)) continue;
      auto const looked_up = m_logBook.countries ()->lookup (dx);
      bool callB4, countryB4, gridB4, contB4, cqB4, ituB4;
      m_logBook.match (dx, m_mode, grid, looked_up, callB4, countryB4, gridB4, contB4, cqB4, ituB4,
                       band.toLower ());
      bool const isNew = !countryB4 || (!grid.isEmpty () && !gridB4);
      if (onlyNew && !isNew) continue;
      if (m_nbmFilter.enabled && m_nbmFilter.forCluster
          && !m_nbmFilter.accept (grid.left (4), QString {AD1CCty::continent (looked_up.continent)},
                                  looked_up.dxcc.name, looked_up.dxcc.primary_prefix, isNew))
        continue;
      bool const lotw = m_config.lotw_users ().user (dx);
      rows.append ({QStringList {s[0].toDateTime ().toString ("hh:mm"), QString::number (s[1].toDouble (), 'f', 1), dx, grid,
                                 s[4].toString (), isPota ? QStringLiteral ("POTA") : s[5].toString (), lotw ? QString {"LoTW ●"} : QString {}},
                    modeKey, s[5].toString (), isPota, isNew, countryB4, gridB4, !grid.isEmpty ()});
    }
  table->setUpdatesEnabled (false);
  table->setRowCount (0);
  table->setRowCount (rows.size ());
  for (int r = 0; r < rows.size (); ++r)
    {
      auto const& row = rows[r];
      for (int c = 0; c < row.cells.size (); ++c)
        {
          auto * it = new QTableWidgetItem {row.cells[c]};
          if (c == 0) it->setData (Qt::UserRole, row.modeKey);   // voce 154: doppio clic senza TX sugli spot CW/SSB
          if (c == 2 || row.isNew)
            {
              QFont f = it->font ();
              f.setBold (true);
              it->setFont (f);
            }
          if (!row.countryB4) it->setForeground (QColor {0xd3, 0x2f, 0x2f});        // DXCC nuovo
          else if (row.hasGrid && !row.gridB4) it->setForeground (QColor {0x1e, 0x88, 0xe5});   // quadrato nuovo
          if (row.isPota)
            {
              // voce 154: verde trasparente, leggibile sia col tema chiaro sia con quello scuro
              it->setBackground (QColor {0x2e, 0x7d, 0x32, 60});
              if (c == 5) it->setToolTip (tr ("POTA spot by %1").arg (row.spotter));
            }
          table->setItem (r, c, it);
        }
    }
  table->setUpdatesEnabled (true);
  table->resizeColumnsToContents ();
  table->horizontalHeader ()->setSectionResizeMode (4, QHeaderView::Stretch);
}

// IC8TEM-Claude (9/12, voce 105): riga sotto un campo «computer:porta» di DX cluster e KST. Si controlla
// quando l'operatore ha finito; non apre finestre e non impedisce di salvare.
static QLabel * nbmAddressLabel (QDialog * dialog, QLineEdit * edit, nbm::address::Field field)
{
  auto * label = new QLabel {dialog};
  label->setObjectName ("nbmAddressError");
  label->setWordWrap (true);
  label->hide ();
  auto show = [edit, label, field] {
    auto const text = nbm::address::message (nbm::address::check (edit->text (), field).problem);
    label->setText (QStringLiteral ("⚠ ") + text);
    label->setVisible (!text.isEmpty ());
    edit->setAccessibleDescription (text);
  };
  QObject::connect (edit, &QLineEdit::editingFinished, label, show);
  QObject::connect (edit, &QLineEdit::textChanged, label, [edit, label, show] {
      if (edit->hasFocus ()) label->hide ();
      else show ();   // scritto dal programma (elenco, «Aggiungi server…»)
    });
  show ();
  return label;
}

void MainWindow::nbmClusterSettings ()
{
  QDialog dlg {this};
  dlg.setWindowTitle (tr ("DX cluster: settings"));
  auto * v = new QVBoxLayout {&dlg};
  auto * title = new QLabel {QString {"📡 "} + tr ("DX cluster: settings"), &dlg};
  title->setObjectName ("nbmCardTitle");
  v->addWidget (title);
  auto * g = new QGridLayout;
  auto * server = new QComboBox {&dlg};
  server->setEditable (true);
  auto servers = m_settings->value ("NBM/Cluster/Servers").toStringList ();
  auto const current = m_settings->value ("NBM/Cluster/Server").toString ();
  if (!current.isEmpty () && !servers.contains (current)) servers.prepend (current);
  server->addItems (servers);
  server->setCurrentText (current);
  server->lineEdit ()->setPlaceholderText (tr ("host:port, e.g. dxspider.example:7300"));
  auto * add = new QPushButton {tr ("Add server…"), &dlg};
  connect (add, &QPushButton::clicked, &dlg, [&dlg, server] {
      bool ok {false};
      auto const s = QInputDialog::getText (&dlg, tr ("Add server"), tr ("host:port"), QLineEdit::Normal, {}, &ok).trimmed ();
      if (ok && !s.isEmpty ()) {server->addItem (s); server->setCurrentText (s);}
    });
  g->addWidget (new QLabel {tr ("Server"), &dlg}, 0, 0);
  auto * srow = new QHBoxLayout;
  srow->addWidget (server, 1);
  srow->addWidget (add);
  auto * scolumn = new QVBoxLayout;   // voce 105
  scolumn->addLayout (srow);
  auto * serverError = nbmAddressLabel (&dlg, server->lineEdit (), nbm::address::Field::Cluster);
  scolumn->addWidget (serverError);
  connect (server, QOverload<int>::of (&QComboBox::activated), serverError, [server] (int) {
      Q_EMIT server->lineEdit ()->editingFinished ();
    });
  g->addLayout (scolumn, 0, 1);
  auto * call = new QLineEdit {m_settings->value ("NBM/Cluster/Call", m_config.my_callsign ()).toString (), &dlg};
  g->addWidget (new QLabel {tr ("Callsign"), &dlg}, 1, 0);
  g->addWidget (call, 1, 1);
  auto * pass = new QLineEdit {m_nbmCluster->settings ().password, &dlg};
  pass->setEchoMode (QLineEdit::Password);
  bool const keychain = nbm::keychain::available ();
  pass->setToolTip (keychain ? tr ("Saved only in the system keychain, never in the settings file.")
                             : tr ("No system keychain found: the password is used for this session only "
                                   "and is not written in the settings file."));
  auto * prow = new QHBoxLayout;
  prow->addWidget (pass, 1);
  auto * pnote = new QLabel {keychain ? tr ("in the system keychain") : tr ("this session only (not saved)"), &dlg};
  pnote->setObjectName ("nbmMuted");
  prow->addWidget (pnote);
  g->addWidget (new QLabel {tr ("Password"), &dlg}, 2, 0);
  g->addLayout (prow, 2, 1);
  auto * startup = new QPlainTextEdit {m_settings->value ("NBM/Cluster/Startup").toString (), &dlg};
  startup->setPlaceholderText ("set/ft8\nsh/dx 30");
  startup->setMaximumHeight (70);
  g->addWidget (new QLabel {tr ("Startup commands"), &dlg}, 3, 0, Qt::AlignTop);
  g->addWidget (startup, 3, 1);
  v->addLayout (g);
  auto * reconnect = new QCheckBox {tr ("automatic reconnection"), &dlg};
  reconnect->setChecked (m_settings->value ("NBM/Cluster/AutoReconnect", true).toBool ());
  v->addWidget (reconnect);
  auto * brow = new QHBoxLayout;
  auto * useBackup = new QCheckBox {tr ("backup server if the first does not answer"), &dlg};
  useBackup->setChecked (m_settings->value ("NBM/Cluster/UseBackup", false).toBool ());
  auto * backup = new QLineEdit {m_settings->value ("NBM/Cluster/Backup").toString (), &dlg};
  backup->setPlaceholderText (tr ("host:port"));
  brow->addWidget (useBackup);
  brow->addWidget (backup, 1);
  v->addLayout (brow);
  v->addWidget (nbmAddressLabel (&dlg, backup, nbm::address::Field::Cluster));   // voce 105
  // IC8TEM-Claude (4/12, JTDX-2): abilita la voce "Spot to DXSummit…" sulle decodifiche (spenta di base, come in JTDX)
  auto * dxSummit = new QCheckBox {tr ("Enable DXSummit spotting"), &dlg};
  dxSummit->setChecked (m_settings->value ("NBM/DxSummit/Enabled", false).toBool ());
  dxSummit->setToolTip (tr ("Adds \"Spot to DXSummit…\" to the right-click menu of the decodes. "
                            "A spot is sent to dxsummit.fi only after you confirm it."));
  v->addWidget (dxSummit);
  auto * result = new QLabel {&dlg};
  result->setObjectName ("nbmMuted");
  v->addWidget (result);
  auto * buttons = new QHBoxLayout;
  auto * test = new QPushButton {tr ("Test connection"), &dlg};
  auto * cancel = new QPushButton {tr ("Cancel"), &dlg};
  auto * save = new QPushButton {tr ("Save"), &dlg};
  save->setDefault (true);
  buttons->addWidget (test);
  buttons->addStretch (1);
  buttons->addWidget (cancel);
  buttons->addWidget (save);
  v->addLayout (buttons);
  connect (test, &QPushButton::clicked, &dlg, [server, result] {
      QString host;
      quint16 port {0};
      nbm::address::splitHostPort (server->currentText (), 7300, &host, &port);
      QTcpSocket probe;
      result->setText (tr ("testing…"));
      result->repaint ();
      probe.connectToHost (host, port);
      bool const ok = probe.waitForConnected (5000);
      result->setText (ok ? tr ("✓ %1 answers").arg (server->currentText ()) : tr ("✗ %1: %2").arg (server->currentText (), probe.errorString ()));
      LOG_INFO ("DX cluster, prova collegamento " << server->currentText () << ": " << (ok ? "OK" : probe.errorString ()));
      probe.abort ();
    });
  connect (cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
  connect (save, &QPushButton::clicked, &dlg, &QDialog::accept);
  if (qEnvironmentVariableIsSet ("NBM_CLUSTER_DEMO")) QTimer::singleShot (30000, &dlg, &QDialog::reject);
  // voce 105: foto di prova, come NBM_FILTER_GRAB
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_CLUSTER_GRAB"))
    QTimer::singleShot (1500, &dlg, [&dlg] {dlg.grab ().save (qEnvironmentVariable ("NBM_CLUSTER_GRAB")); dlg.reject ();});
  if (dlg.exec () != QDialog::Accepted) return;
  QStringList list;
  for (int i = 0; i < server->count (); ++i) list << server->itemText (i);
  if (!list.contains (server->currentText ().trimmed ())) list.prepend (server->currentText ().trimmed ());
  m_settings->setValue ("NBM/Cluster/Servers", list);
  m_settings->setValue ("NBM/Cluster/Server", server->currentText ().trimmed ());
  m_settings->setValue ("NBM/Cluster/Call", call->text ().trimmed ().toUpper ());
  m_settings->setValue ("NBM/Cluster/Startup", startup->toPlainText ());
  m_settings->setValue ("NBM/Cluster/AutoReconnect", reconnect->isChecked ());
  m_settings->setValue ("NBM/Cluster/UseBackup", useBackup->isChecked ());
  m_settings->setValue ("NBM/Cluster/Backup", backup->text ().trimmed ());
  m_settings->setValue ("NBM/DxSummit/Enabled", dxSummit->isChecked ());   // IC8TEM-Claude (4/12, JTDX-2)
  auto cs = m_nbmCluster->settings ();
  cs.password = pass->text ();
  m_nbmCluster->setSettings (cs);
  if (keychain)
    {
      auto const account = call->text ().trimmed ().toUpper ();
      bool stored {false};
      if (pass->text ().isEmpty ()) nbm::keychain::remove ("NBMODES-IC8TEM/DX cluster", account);
      else stored = nbm::keychain::store ("NBMODES-IC8TEM/DX cluster", account, pass->text ());
      m_settings->setValue ("NBM/Cluster/PasswordInKeychain", stored);
      LOG_INFO ("DX cluster: password " << (pass->text ().isEmpty () ? "tolta dal" : (stored ? "salvata nel" : "NON salvata nel"))
                << " portachiavi del sistema");
    }
  nbmApplyClusterSettings ();
  LOG_INFO ("DX cluster: impostazioni salvate, server " << server->currentText ());
}

namespace {QString nbmFsk441Text (QString line);}   // IC8TEM-Claude (11/12, voce 178): definita piu' sotto, accanto a nbmFsk441Decode

void MainWindow::nbmClusterSpotDialog (QString const& decodedLine, bool dxSummit)
{
  QString call, grid, snr;
  int audioHz {0};
  if (!decodedLine.trimmed ().isEmpty ())
    {
      DecodedText dt {decodedLine};
      dt.deCallAndGrid (call, grid);
      // RR73, RRR, 73 non sono locatori
      static QRegularExpression const gridRe {"^[A-R]{2}[0-9]{2}([A-X]{2})?$"};
      if (grid == "RR73" || !gridRe.match (grid).hasMatch ()) grid.clear ();
      snr = QString {"%1"}.arg (dt.snr (), 0);
      audioHz = dt.frequencyOffset ();
    }
  // IC8TEM-Claude (4/12, JTDX-2): per DXSummit la frequenza e' quella vera del segnale
  // (dial + offset audio), come in JTDX; per il cluster resta la sola dial come prima
  double kHz = m_operatingFrequency.rx () / 1000.0 + (dxSummit && audioHz > 0 ? audioHz / 1000.0 : 0.0);
  // IC8TEM-Claude (11/12, voce 178, proposta FSK441 14, IC8TEM: «spot al DX cluster»): una riga FSK441/JT6M di MSHV
  // (non quelle MSK144 di WSJT-X, segnate (W)) e' testo libero: nominativo e locatore da nbm::fsk441::spot, modo vero
  // (la radio e' in MSK144) col commento «FSK441 ping»; la finestra di conferma resta la stessa
  QString mode = m_mode;
  if (nbmFsk441Active () && decodedLine.contains ('&') && !decodedLine.contains (QStringLiteral ("(W)")))
    {
      auto const sp = nbm::fsk441::spot (nbmFsk441Text (decodedLine), m_config.my_callsign ());
      if (!sp.call.isEmpty ()) {call = sp.call; grid = sp.grid;}
      mode = m_nbmPing->msMode () + QStringLiteral (" ping");
      auto const parts = decodedLine.simplified ().split (' ');
      if (dxSummit) kHz = m_operatingFrequency.rx () / 1000.0 + (nbm::fsk441rx::kCenterHz + parts.value (3).toInt ()) / 1000.0;
    }
  nbmSpotDialog (call, grid, snr, mode, kHz, dxSummit);
}

// IC8TEM-Claude (4/12, T2): la stessa finestra di conferma per ogni spot (decodifiche della finestra
// principale e ascolto a banda larga): nulla parte senza "Send spot"
void MainWindow::nbmSpotDialog (QString const& call, QString const& grid, QString const& snr, QString const& mode,
                                double kHz, bool dxSummit)
{
  if (!m_nbmCluster) return;   // creato all'avvio (nbmSetupCluster); la finestra ne legge le impostazioni
  QString const destination = dxSummit ? tr ("Spot to DXSummit") : tr ("Spot to DX cluster");
  QDialog dlg {this};
  dlg.setWindowTitle (destination);
  auto * v = new QVBoxLayout {&dlg};
  auto * title = new QLabel {QString {"📡 "} + destination, &dlg};
  title->setObjectName ("nbmCardTitle");
  v->addWidget (title);
  auto * row = new QHBoxLayout;
  auto * f = new QLineEdit {QString::number (kHz, 'f', 1), &dlg};
  f->setMaximumWidth (110);
  auto * c = new QLineEdit {call, &dlg};
  c->setMaximumWidth (110);
  QString const base = (grid.isEmpty () ? QString {} : grid + ' ') + mode;
  auto * comment = new QLineEdit {base + (snr.isEmpty () ? QString {} : QString {" %1 dB"}.arg (snr)), &dlg};
  row->addWidget (f);
  row->addWidget (c);
  row->addWidget (comment, 1);
  v->addLayout (row);
  auto * withSnr = new QCheckBox {tr ("add the signal (%1 dB)").arg (snr.isEmpty () ? "?" : snr), &dlg};
  withSnr->setChecked (!snr.isEmpty ());
  withSnr->setEnabled (!snr.isEmpty ());
  connect (withSnr, &QCheckBox::toggled, &dlg, [comment, base, snr] (bool on) {
      comment->setText (base + (on ? QString {" %1 dB"}.arg (snr) : QString {}));
    });
  v->addWidget (withSnr);
  auto const srv = m_settings->value ("NBM/Cluster/Server").toString ();
  auto const myCall = m_config.my_callsign ().trimmed ().toUpper ();
  auto * info = new QLabel {dxSummit ? tr ("dxsummit.fi · as %1").arg (myCall.isEmpty () ? tr ("not set") : myCall)
                                     : tr ("Cluster: %1 · as %2").arg (srv.isEmpty () ? tr ("not set") : srv, m_nbmCluster->settings ().callsign), &dlg};
  info->setObjectName ("nbmMuted");
  v->addWidget (info);
  QLabel * preview {nullptr};
  if (dxSummit)
    {
      // IC8TEM-Claude (4/12, JTDX-2): DXSummit accetta un commento corto in ASCII; anteprima del testo esatto
      comment->setMaxLength (nbm::DxSummit::kMaxInfoLength);
      comment->setText (comment->text ().left (nbm::DxSummit::kMaxInfoLength));
      preview = new QLabel {&dlg};
      preview->setTextInteractionFlags (Qt::TextSelectableByMouse);
      v->addWidget (preview);
    }
  auto * buttons = new QHBoxLayout;
  buttons->addStretch (1);
  auto * send = new QPushButton {tr ("Send spot"), &dlg};
  auto * cancel = new QPushButton {tr ("Cancel"), &dlg};
  send->setDefault (true);
  if (dxSummit)
    {
      // si invia solo con il proprio nominativo e il call DX compilati
      auto const refresh = [=] {
          preview->setText (tr ("Spot text preview: %1").arg (QString {"%1 %2 %3"}.arg (c->text ().trimmed ().toUpper (),
                                                                                       f->text ().trimmed (), comment->text ().trimmed ())));
          send->setEnabled (!myCall.isEmpty () && !c->text ().trimmed ().isEmpty ());
        };
      connect (c, &QLineEdit::textChanged, &dlg, refresh);
      connect (f, &QLineEdit::textChanged, &dlg, refresh);
      connect (comment, &QLineEdit::textChanged, &dlg, refresh);
      refresh ();
      if (myCall.isEmpty ()) send->setToolTip (tr ("Set your callsign in Settings › General"));
    }
  else
    {
      // sempre attivo: se il cluster non e' collegato, si collega e manda lo spot dopo il login
      send->setEnabled (!srv.isEmpty () || qEnvironmentVariableIsSet ("NBM_CLUSTER_DEMO"));
      if (srv.isEmpty ()) send->setToolTip (tr ("Choose the cluster in Accessories › Chat & Cluster › DX cluster settings…"));
      else if (!m_nbmCluster->isConnected ()) send->setToolTip (tr ("Not connected now: it connects and sends the spot after the login"));
    }
  buttons->addWidget (send);
  buttons->addWidget (cancel);
  v->addLayout (buttons);
  connect (send, &QPushButton::clicked, &dlg, &QDialog::accept);
  connect (cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
  if (qEnvironmentVariableIsSet ("NBM_CLUSTER_DEMO") || qEnvironmentVariableIsSet ("NBM_DXSUMMIT_DEMO"))
    QTimer::singleShot (30000, &dlg, &QDialog::reject);
  if (dlg.exec () != QDialog::Accepted || c->text ().trimmed ().isEmpty ()) return;
  if (dxSummit)
    {
      // IC8TEM-Claude (4/12, JTDX-2): solo dopo la conferma dell'operatore; creato al primo uso
      if (!m_nbmDxSummit)
        {
          m_nbmDxSummit = new nbm::DxSummit {&m_network_manager, this};
          connect (m_nbmDxSummit, &nbm::DxSummit::result, this, [this] (bool ok, QString const& detail) {
              statusBar ()->showMessage (ok ? tr ("DXSummit: spot sent") : tr ("DXSummit: spot not sent (%1)").arg (detail), 8000);
            });
        }
      LOG_INFO ("DXSummit: spot " << c->text () << ' ' << f->text () << ' ' << comment->text ());
      auto const why = m_nbmDxSummit->sendDxSummitSpot (myCall, c->text (), f->text ().replace (',', '.').toDouble (),
                                                        comment->text ());
      if (!why.isEmpty ())
        {
          LOG_INFO ("DXSummit: spot non inviato: " << why);
          statusBar ()->showMessage (tr ("DXSummit: spot not sent (%1)").arg (why), 8000);
        }
      return;
    }
  LOG_INFO ("DX cluster: spot " << f->text () << ' ' << c->text () << ' ' << comment->text ());
  m_nbmCluster->sendSpot (f->text ().replace (',', '.').toDouble (), c->text ().trimmed ().toUpper (), comment->text ().trimmed ());
}

// ---------------------------------------------------------------- G4 popup 6: importazione da MSHV-IC8TEM
void MainWindow::nbmImportMshv ()
{
  // cartella di MSHV-IC8TEM: posti abituali, altrimenti la sceglie l'operatore
  QStringList guesses;
  for (auto const& base : {QDir::homePath (), QString {"C:/"}, QString {"D:/"}, QDir::homePath () + "/Desktop",
                           QCoreApplication::applicationDirPath () + "/.."})
    for (auto const& name : {"MSHV-IC8TEM", "MSHV_IC8TEM", "MSHV-IC8TEM-2", "MSHV"})
      guesses << QDir {base}.absoluteFilePath (name);
  QString folder;
  for (auto const& g : guesses) if (!nbm::MshvSettings::settingsFolder (g).isEmpty ()) {folder = g; break;}
  if (folder.isEmpty () || !qEnvironmentVariableIsSet ("NBM_TEST_GUI"))
    {
      auto const chosen = qEnvironmentVariableIsSet ("NBM_MSHV_DEMO") ? qEnvironmentVariable ("NBM_MSHV_DEMO")
        : QFileDialog::getExistingDirectory (this, tr ("MSHV-IC8TEM folder (the one with settings/ms_settings)"),
                                             folder.isEmpty () ? QDir::homePath () : folder);
      if (chosen.isEmpty ()) return;
      folder = chosen;
    }
  nbm::MshvSettings ms;
  if (!ms.load (folder))
    {
      nbmShowError (tr ("Import from MSHV-IC8TEM"), tr ("No MSHV-IC8TEM settings in %1 (settings/ms_settings not found)")
                    .arg (QDir::toNativeSeparators (folder)));
      return;
    }
  LOG_INFO ("Importazione da MSHV-IC8TEM: " << folder << ", " << ms.values.size () << " voci lette (sola lettura)");

  struct Item
  {
    Item (QString const& n, QString const& m, QString const& b) : name {n}, mshv {m}, nbm {b} {}
    QString name, mshv, nbm, status;
    bool importable {true};
    bool safe {false};
    std::function<void (QVariantMap &)> apply;
  };
  QList<Item> items;
  QRegularExpression const callRe {"^[A-Z0-9]{1,3}[0-9][A-Z0-9]{0,4}(/[A-Z0-9]{1,4})?$", QRegularExpression::CaseInsensitiveOption};
  QRegularExpression const gridRe {"^[A-R]{2}[0-9]{2}([A-X]{2})?$", QRegularExpression::CaseInsensitiveOption};
  auto const ok = [] (QString const& t) {return QString {"✓ "} + t;};
  auto const warn = [] (QString const& t) {return QString {"⚠ "} + t;};
  {
    auto const v = ms.value ("macr_my_call").toUpper ();
    Item it {tr ("Callsign"), v, m_config.my_callsign ()};
    it.safe = callRe.match (v).hasMatch ();
    it.importable = !v.isEmpty ();
    it.status = it.safe ? ok (tr ("valid callsign: importable")) : warn (tr ("callsign not valid or empty"));
    it.apply = [v] (QVariantMap & m) {m["callsign"] = v;};
    items << it;
  }
  {
    auto const v = ms.value ("macr_my_loc").toUpper ();
    Item it {tr ("Locator"), v, m_config.my_grid ()};
    it.safe = gridRe.match (v).hasMatch ();
    it.importable = !v.isEmpty ();
    it.status = it.safe ? ok (tr ("valid locator: importable")) : warn (tr ("locator not valid or empty"));
    it.apply = [v] (QVariantMap & m) {m["grid"] = v;};
    items << it;
  }
  {
    auto const v = ms.value ("default_rig_name");
    Item it {tr ("Radio"), v, m_config.rig_name ()};
    it.importable = !v.isEmpty () && !v.contains ("None", Qt::CaseInsensitive);
    it.safe = it.importable;
    it.status = it.importable ? ok (tr ("check the model in Settings › Radio before OK")) : warn (tr ("no radio in MSHV-IC8TEM"));
    it.apply = [v] (QVariantMap & m) {m["rig"] = v;};
    items << it;
  }
  {
    auto const port = ms.value ("com_port_name");
    auto const baud = ms.value ("com_port_baud");
    bool present {false};
    for (auto const& p : QSerialPortInfo::availablePorts ())
      if (p.portName ().compare (port, Qt::CaseInsensitive) == 0 || p.systemLocation () == port) present = true;
    Item it {tr ("CAT port"), QString {"%1 · %2 · %3"}.arg (ms.value ("default_rig_name"), port, baud),
             QString {"%1 · %2 · %3"}.arg (m_config.rig_name (), m_settings->value ("CATSerialPort").toString (),
                                           m_settings->value ("CATSerialRate").toString ())};
    it.importable = !port.isEmpty ();
    it.safe = present;
    it.status = present ? ok (tr ("%1 present: importable").arg (port))
                        : warn (tr ("%1 not found on this computer: import only if you connect it later").arg (port));
    it.apply = [port, baud] (QVariantMap & m) {m["cat_port"] = port; if (!baud.isEmpty ()) m["cat_baud"] = baud;};
    items << it;
  }
  {
    auto const v = ms.ptt ();
    Item it {tr ("PTT"), v, {}};
    it.importable = !v.isEmpty ();
    it.safe = it.importable;
    it.status = it.importable ? ok (tr ("PTT method: importable")) : warn (tr ("not set"));
    it.apply = [v] (QVariantMap & m) {m["ptt"] = v;};
    items << it;
  }
  auto audioItem = [&] (QString const& name, QString const& key, QAudio::Mode mode, QString const& nbmName, QString const& prefillKey) {
      auto const v = ms.value (key);
      bool present {false};
      for (auto const& d : QAudioDeviceInfo::availableDevices (mode)) if (d.deviceName () == v) present = true;
      Item it {name, v, nbmName};
      it.importable = !v.isEmpty ();
      it.safe = present;
      it.status = present ? ok (tr ("sound card present: importable")) : warn (tr ("sound card not found with this name"));
      it.apply = [v, prefillKey] (QVariantMap & m) {m[prefillKey] = v;};
      items << it;
    };
  audioItem (tr ("Sound card input"), "default_device_alsa", QAudio::AudioInput, m_config.audio_input_device ().deviceName (), "audio_in");
  audioItem (tr ("Sound card output"), "default_out_dev", QAudio::AudioOutput, m_config.audio_output_device ().deviceName (), "audio_out");
  {
    auto const v = ms.depth ();
    QString cur = ui->actionDeepestDecode->isChecked () ? "Deep" : ui->actionMediumDecode->isChecked () ? "Normal" : "Fast";
    Item it {tr ("FT8 decode depth"), v, cur};
    it.importable = !v.isEmpty ();
    it.safe = it.importable;
    it.status = it.importable ? ok (tr ("importable")) : warn (tr ("not set"));
    it.apply = [v] (QVariantMap & m) {m["nbm_depth"] = v;};
    items << it;
  }
  {
    auto const off = ms.transverterOffsets ();
    QStringList t;
    for (auto i = off.begin (); i != off.end (); ++i) t << i.key () + " " + i.value ();
    Item it {tr ("Transverter offsets"), t.isEmpty () ? tr ("none") : t.join (", "), tr ("Settings › Frequencies › Station information")};
    it.importable = false;
    it.status = t.isEmpty () ? ok (tr ("nothing to import")) : warn (tr ("to be entered by hand (with the TX offset column)"));
    items << it;
  }
  {
    auto const v = ms.value ("net_rig_srv_port");
    Item it {tr ("Network rig server port"), v, m_settings->value ("NBM/RigctldPort", 4532).toString ()};
    bool num {false};
    auto const port = v.toUInt (&num);
    it.importable = num && port > 0 && port < 65536;
    it.safe = it.importable;
    it.status = it.importable ? ok (tr ("importable (rigctld server, Tools)")) : warn (tr ("not set"));
    it.apply = [port] (QVariantMap & m) {m["nbm_rigctld_port"] = port;};
    items << it;
  }

  QVariantMap chosen;
  QStringList imported, skipped;
  QDialog dlg {this};
  dlg.setWindowTitle (tr ("Import from MSHV-IC8TEM item by item"));
  dlg.setMinimumWidth (560);
  auto * v = new QVBoxLayout {&dlg};
  auto * title = new QLabel {QString {"⇪ "} + tr ("Import from MSHV-IC8TEM item by item"), &dlg};
  title->setObjectName ("nbmCardTitle");
  v->addWidget (title);
  auto * counter = new QLabel {&dlg};
  counter->setObjectName ("nbmMuted");
  auto * name = new QLabel {&dlg};
  name->setStyleSheet ("font-weight: 600;");
  auto * grid = new QGridLayout;
  auto * mshvVal = new QLabel {&dlg};
  auto * nbmVal = new QLabel {&dlg};
  mshvVal->setTextInteractionFlags (Qt::TextSelectableByMouse);
  grid->addWidget (new QLabel {"MSHV-IC8TEM", &dlg}, 0, 0);
  grid->addWidget (mshvVal, 0, 1);
  grid->addWidget (new QLabel {"NBMODES", &dlg}, 1, 0);
  grid->addWidget (nbmVal, 1, 1);
  grid->setColumnStretch (1, 1);
  auto * status = new QLabel {&dlg};
  status->setWordWrap (true);
  v->addWidget (counter);
  v->addWidget (name);
  v->addLayout (grid);
  v->addWidget (status);
  auto * buttons = new QHBoxLayout;
  auto * importBtn = new QPushButton {tr ("Import"), &dlg};
  auto * skipBtn = new QPushButton {tr ("Skip"), &dlg};
  auto * safeBtn = new QPushButton {tr ("Import all the safe ones"), &dlg};
  buttons->addWidget (importBtn);
  buttons->addWidget (skipBtn);
  buttons->addStretch (1);
  buttons->addWidget (safeBtn);
  v->addLayout (buttons);
  int index = 0;
  std::function<void ()> show;
  show = [&] {
      if (index >= items.size ()) {dlg.accept (); return;}
      auto const& it = items[index];
      counter->setText (tr ("Item %1 of %2").arg (index + 1).arg (items.size ()));
      name->setText (it.name);
      mshvVal->setText (it.mshv.isEmpty () ? "—" : it.mshv);
      nbmVal->setText (it.nbm.isEmpty () ? "—" : it.nbm);
      status->setText (it.status);
      status->setStyleSheet (it.safe || !it.importable ? QString {} : QString {"color: #b26a00;"});
      importBtn->setEnabled (it.importable);
    };
  connect (importBtn, &QPushButton::clicked, &dlg, [&] {
      auto const& it = items[index];
      if (it.apply) it.apply (chosen);
      imported << it.name;
      ++index;
      show ();
    });
  connect (skipBtn, &QPushButton::clicked, &dlg, [&] {
      skipped << items[index].name;
      ++index;
      show ();
    });
  connect (safeBtn, &QPushButton::clicked, &dlg, [&] {
      for (; index < items.size (); ++index)
        {
          auto const& it = items[index];
          if (it.importable && it.safe && it.apply) {it.apply (chosen); imported << it.name;}
          else skipped << it.name;
        }
      dlg.accept ();
    });
  show ();
  if (qEnvironmentVariableIsSet ("NBM_MSHV_DEMO"))
    QTimer::singleShot (6000, &dlg, [&] {index = 3; show ();});
  if (qEnvironmentVariableIsSet ("NBM_MSHV_DEMO")) QTimer::singleShot (30000, &dlg, &QDialog::reject);
  if (dlg.exec () != QDialog::Accepted && imported.isEmpty ()) return;
  LOG_INFO ("Importazione da MSHV-IC8TEM: importate " << imported.join (", ") << "; saltate " << skipped.join (", "));
  // voci di NBMODES applicate subito
  if (chosen.contains ("nbm_depth"))
    {
      auto const d = chosen.take ("nbm_depth").toString ();
      auto * a = d == "Deep" ? ui->actionDeepestDecode : d == "Normal" ? ui->actionMediumDecode : ui->actionQuickDecode;
      if (!a->isChecked ()) a->trigger ();
    }
  if (chosen.contains ("nbm_rigctld_port"))
    m_settings->setValue ("NBM/RigctldPort", chosen.take ("nbm_rigctld_port").toUInt ());
  // voci delle Impostazioni: si aprono gia' compilate, l'operatore controlla e conferma con OK
  if (!chosen.isEmpty ())
    {
      m_config.nbm_set_prefill (chosen);
      MessageBox::information_message (this, tr ("Import from MSHV-IC8TEM"),
        tr ("Settings will now open with the imported values already filled in (%1). Check them and press OK to keep them, "
            "Cancel to discard them. MSHV-IC8TEM's files have not been changed.").arg (chosen.keys ().join (", ")));
      if (!qEnvironmentVariableIsSet ("NBM_TEST_GUI")) ui->actionSettings->trigger ();
    }
}

// ---------------------------------------------------------------- G4 popup 1, 2, 4: aircraft scatter


namespace
{
  struct AsState : QObject
  {
    using QObject::QObject;
    QNetworkAccessManager * net {nullptr};
    QTimer * timer {nullptr};
    QList<nbm::Aircraft> planes;
    QList<nbm::AsWindow> windows;
    QDateTime lastOk;
    QDateTime mutedUntil;
    QSet<QString> alerted;
    bool useOpenSky {false};
    bool toldFallback {false};
    QString token;
    QDateTime tokenExpiry;
    bool busy {false};
    // IC8TEM-Claude (9/12, voce 19): generazione degli aerei (cresce a ogni giro riuscito) e finestre per locatore della tabella KST
    quint64 planesGen {0};
    // IC8TEM-Claude (11/12, voce 174): la cache per locatore ora si riempie in un thread di lavoro (un lotto alla
    // volta); la tabella KST mostra subito quello che c'e' e si aggiorna quando il lotto e' pronto
    std::unique_ptr<nbm::aircraft::GridWindowsJob> kstJob;
  };
}
Q_DECLARE_METATYPE (nbm::AsWindow)

namespace
{
  // IC8TEM-Claude (11/12, voce 174): pallino aereo di una riga KST (prima dentro nbmKstRows), usato anche quando il
  // lotto del thread di lavoro e' pronto per rifare solo questo campo. Le finestre vengono dalla cache del lavoro:
  // se il locatore non e' ancora pronto non si calcola qui (bloccava la finestra), va nel lotto; intanto vale solo
  // il controllo veloce (arancio, aereo sul percorso).
  nbm::KstAir kstAirFor (AsState * as, nbm::GeoPoint const& me, nbm::GeoPoint const& dx, QString const& grid,
                         QDateTime const& now, double corridor)
  {
    QList<nbm::AsWindow> wins;
    as->kstJob->windows (me, grid, as->planes, as->planesGen, now, corridor, &wins);
    nbm::KstAir air = nbm::KstAir::None;
    for (auto const& w : wins)
      {
        if (w.start <= now && now < w.start.addSecs (w.durationS)) return nbm::KstAir::Now;
        auto const dt = now.secsTo (w.start);
        if (dt > 0 && dt <= 180) air = nbm::KstAir::Soon;
      }
    if (air != nbm::KstAir::None) return air;
    double const pathKm = nbm::aircraft::distanceKm (me, dx);
    for (auto const& a : as->planes)
      {
        nbm::GeoPoint const p {a.lat, a.lon, true};
        double const along = nbm::aircraft::alongTrackKm (me, dx, p);
        double const cross = std::fabs (nbm::aircraft::crossTrackKm (me, dx, p));
        if (along > 0 && along < pathKm && cross < corridor) return nbm::KstAir::PlanNotAlt;
      }
    return air;
  }
}

void MainWindow::nbmSetupAircraft ()
{
  auto * st = new AsState {this};
  m_nbmAs = st;
  // IC8TEM-Claude (9/12, voce 19): prefiltro di windows() acceso (stesse finestre, molto meno calcolo nel thread
  // della GUI e nelle righe KST); NBM/AS/Prefilter=false lo spegne. docs/V19-PROCESSO-ESTERNO.md
  nbm::aircraft::setPrefilter (m_settings->value ("NBM/AS/Prefilter", true).toBool ());
  LOG_INFO ("Aircraft scatter: prefiltro delle finestre " << (nbm::aircraft::prefilter () ? "acceso" : "spento"));
  st->net = new QNetworkAccessManager {st};
  // IC8TEM-Claude (11/12, voce 174, IC8TEM: il primo calcolo di Airscatter con la KST aperta blocca la finestra):
  // le finestre per i locatori della tabella KST si calcolano nel thread di lavoro; quando un lotto e' pronto si
  // rifanno solo le righe di quei locatori (se la finestra KST e' ancora aperta). Il lavoro muore con st: il
  // thread ha solo copie e si ferma al locatore dopo, il risultato non torna piu'.
  st->kstJob.reset (new nbm::aircraft::GridWindowsJob {[this, st] (QStringList const& grids, int ms) {
      LOG_INFO ("Aircraft scatter: finestre KST di " << grids.size () << " locatori calcolate nel thread di lavoro in "
                << ms << " ms" << (m_nbmKstWin ? "" : " (finestra KST chiusa)"));
      if (!m_nbmKstWin || !m_settings->value ("NBM/AS/On", false).toBool () || st->planes.isEmpty ()) return;
      auto const me = nbm::GeoPoint::fromLocator (m_config.my_grid ());
      double const corridor = m_settings->value ("NBM/AS/CorridorKm", 25.0).toDouble ();
      // revisione: se nel frattempo sono arrivati aerei nuovi (o cambiati mio locatore/corridoio) queste finestre sono
      // gia' vecchie: rifare le righe svuoterebbe la cache e toglierebbe i pallini; si aspetta il lotto del giro nuovo
      if (!st->kstJob->cache ().matches (me, st->planesGen, corridor)) return;
      // solo il pallino aereo: bande dal log, distanza e PSKReporter non cambiano (niente secondo giro sul log)
      QSet<QString> const done (grids.begin (), grids.end ());
      auto const now = QDateTime::currentDateTimeUtc ();
      QList<nbm::KstStationRow> rows;
      for (auto r : m_nbmKstWin->stations ())
        {
          if (!done.contains (nbm::aircraft::GridWindowsCache::key (r.grid))) continue;
          auto const dx = nbm::GeoPoint::fromLocator (r.grid);
          if (!me.valid || !dx.valid) continue;
          r.air = kstAirFor (st, me, dx, r.grid, now, corridor);
          rows << r;
        }
      if (!rows.isEmpty ()) m_nbmKstWin->updateStations (rows);
    }});
  st->timer = new QTimer {st};
  st->timer->setInterval (30000);
  connect (st->timer, &QTimer::timeout, this, [this] {nbmAircraftPoll ();});
  auto * act = new QAction {tr ("Aircraft scatter (ADS-B windows to the DX)"), this};
  act->setObjectName (QStringLiteral ("nbmActAircraft"));   // IC8TEM-Claude (7/12, voce 17): la pillola EME lo spegne
  act->setCheckable (true);
  act->setChecked (m_settings->value ("NBM/AS/On", false).toBool ());
  if (act->isChecked ()) QTimer::singleShot (8000, this, [this] {nbmLiveTropoOffer ();});
  act->setToolTip (tr ("From 144 MHz up, with the DX locator: aircraft positions from airplanes.live (OpenSky as backup) "
                       "and an alert when a plane crosses the common volume."));
  connect (act, &QAction::toggled, this, [this, st] (bool on) {
      m_settings->setValue ("NBM/AS/On", on);
      LOG_INFO ("Aircraft scatter: " << (on ? "acceso" : "spento"));
      if (on) {nbmLiveTropoOffer (); st->timer->start (); nbmAircraftPoll ();}
      else {st->timer->stop (); st->kstJob->cancel ();}   // voce 174: niente calcolo per una tabella che non lo usa
    });
  m_nbmAircraftMenu->addAction (act);   // Accessori ▸ Aircraft scatter
  // IC8TEM-Claude (11/12, voce 193): Q65 pronto per l'aircraft scatter (Q65-15B, Max Drift 50, F Tol 200, Tx 1000 Hz,
  // VK7MO/W3SZ p.6) dallo stesso menu
  {
    auto * q65air = new QAction {tr ("Q65 for aircraft scatter (15B, Max Drift 50)"), this};
    q65air->setObjectName (QStringLiteral ("nbmActQ65Air"));
    connect (q65air, &QAction::triggered, this, [this] {nbmApplyQ65Preset (QStringLiteral ("air"));});
    m_nbmAircraftMenu->addAction (q65air);
  }
  auto * kst = new QAction {tr ("Aircraft scatter: send the windows to the DX (KST)…"), this};
  connect (kst, &QAction::triggered, this, [this] {nbmAircraftKst ();});
  m_nbmAircraftMenu->addAction (kst);
  auto * opt = new QAction {tr ("Aircraft scatter options…"), this};   // #5/#7 maschera a linguette
  connect (opt, &QAction::triggered, this, [this] {nbmAircraftOptions ();});
  m_nbmAircraftMenu->addAction (opt);
  // IC8TEM-Claude (10/12, voce 112): qui c'era la seconda «FT8 Activity» (tabellone, chiave NBM/Activity/On) con il suo
  // auto-mercoledi': ora c'e' un solo comando (m_nbmFt8Activity, menu FT8/FT4) che guida anche il tabellone. Restano le Opzioni.
  auto * ftActivityOpt = new QAction {tr ("FT8 Activity options…"), this};
  connect (ftActivityOpt, &QAction::triggered, this, [this] {nbmActivityOptions ();});
  if (m_nbmFt8Menu) {m_nbmFt8Menu->addAction (ftActivityOpt);}
  else {ui->menuTools->addAction (ftActivityOpt);}
  // IC8TEM-Claude (8/12): la fine dell'orario si controlla anche senza decodifiche (Monitor spento);
  // 10/12 voce 112: ogni minuto anche l'auto-mercoledi' (programma rimasto aperto fino alla serata)
  {
    auto * actTimer = new QTimer {this};
    actTimer->setInterval (60 * 1000);
    connect (actTimer, &QTimer::timeout, this, [this] {nbmFt8ActivityAuto (false); nbmActivityCheckWindow ();});
    actTimer->start ();
  }
  if (act->isChecked () && !qEnvironmentVariableIsSet ("NBM_TEST_GUI")) st->timer->start ();
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_AS_DEMO"))
    QTimer::singleShot (4000, this, [this, st] {
        auto const me = nbm::GeoPoint::fromLocator ("JN70CN");
        auto const dx = nbm::GeoPoint::fromLocator ("JN54");
        double const brg = nbm::aircraft::bearingDeg (me, dx);
        auto const mid = nbm::aircraft::destination (me, brg, nbm::aircraft::distanceKm (me, dx) / 2);
        auto const p = nbm::aircraft::destination (mid, brg + 90.0, 31.0);
        nbm::Aircraft a;
        a.flight = "AZA784"; a.type = "A333"; a.lat = p.lat; a.lon = p.lon; a.altFt = 37000; a.gsKt = 450;
        a.trackDeg = std::fmod (brg + 270.0, 360.0);
        st->windows = nbm::aircraft::windows (me, dx, {a, a}, QDateTime::currentDateTimeUtc ());
        for (int i = 1; i < st->windows.size (); ++i) st->windows[i].start = st->windows[i].start.addSecs (215 * i);
        ui->dxCallEntry->setText ("I4XYZ");
        ui->dxGridEntry->setText ("JN54");
        if (qgetenv ("NBM_AS_DEMO") == "kst") nbmAircraftKst ();
        else if (qgetenv ("NBM_AS_DEMO") == "fallback")
          {
            st->lastOk = QDateTime::currentDateTimeUtc ().addSecs (-180);
            nbmAircraftPoll ();
          }
        else if (!st->windows.isEmpty ()) nbmAircraftAlert (QVariant::fromValue (st->windows.first ()));
      });
}

void MainWindow::nbmAircraftPoll ()
{
  auto * st = static_cast<AsState *> (m_nbmAs);
  if (!st || st->busy) return;
  auto const me = nbm::GeoPoint::fromLocator (m_config.my_grid ());
  auto const dx = nbm::GeoPoint::fromLocator (ui->dxGridEntry->text ());
  bool const demo = qEnvironmentVariableIsSet ("NBM_AS_DEMO");
  if (!demo && (!me.valid || !dx.valid || m_operatingFrequency.rx () < 50000000)) return;   // T1: airscatter solo da 50 MHz in su (spento in HF)
  auto const path = nbm::aircraft::distanceKm (me, dx);
  auto const mid = nbm::aircraft::destination (me, nbm::aircraft::bearingDeg (me, dx), path / 2);
  auto const now = QDateTime::currentDateTimeUtc ();
  // G4 popup 4: airplanes.live non risponde da 2 minuti -> OpenSky
  if (!st->useOpenSky && st->lastOk.isValid () && st->lastOk.secsTo (now) >= 120)
    {
      st->useOpenSky = true;
      LOG_INFO ("Aircraft scatter: airplanes.live non risponde da 2 minuti, passo a OpenSky");
      if (!st->toldFallback)
        {
          st->toldFallback = true;
          QDialog dlg {this};
          dlg.setWindowTitle (tr ("Aircraft source not available"));
          auto * v = new QVBoxLayout {&dlg};
          auto * title = new QLabel {QString {"⚠ "} + tr ("Aircraft source not available"), &dlg};
          title->setObjectName ("nbmCardTitle");
          v->addWidget (title);
          v->addWidget (new QLabel {tr ("airplanes.live has not answered for 2 minutes."), &dlg});
          auto * t = new QLabel {tr ("I continue with OpenSky anonymously (reduced limits). With OAuth2 credentials "
                                     "(client ID and secret) the limits go up."), &dlg};
          t->setWordWrap (true);
          v->addWidget (t);
          auto * row = new QHBoxLayout;
          row->addStretch (1);
          auto * okB = new QPushButton {tr ("OK"), &dlg};
          auto * cred = new QPushButton {tr ("Enter OpenSky credentials"), &dlg};
          row->addWidget (okB);
          row->addWidget (cred);
          v->addLayout (row);
          connect (okB, &QPushButton::clicked, &dlg, &QDialog::accept);
          connect (cred, &QPushButton::clicked, &dlg, [this, &dlg] {
              dlg.accept ();
              QDialog c {this};
              c.setWindowTitle (tr ("OpenSky credentials"));
              auto * g = new QGridLayout {&c};
              auto * id = new QLineEdit {nbm::keychain::load ("NBMODES-IC8TEM/OpenSky", "client_id"), &c};
              auto * secret = new QLineEdit {&c};
              secret->setEchoMode (QLineEdit::Password);
              g->addWidget (new QLabel {tr ("Client ID"), &c}, 0, 0);
              g->addWidget (id, 0, 1);
              g->addWidget (new QLabel {tr ("Client secret"), &c}, 1, 0);
              g->addWidget (secret, 1, 1);
              auto * note = new QLabel {nbm::keychain::available () ? tr ("Saved only in the system keychain.")
                                                                     : tr ("No system keychain: used for this session only."), &c};
              note->setObjectName ("nbmMuted");
              g->addWidget (note, 2, 0, 1, 2);
              auto * bb = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &c};
              connect (bb, &QDialogButtonBox::accepted, &c, &QDialog::accept);
              connect (bb, &QDialogButtonBox::rejected, &c, &QDialog::reject);
              g->addWidget (bb, 3, 0, 1, 2);
              if (c.exec () != QDialog::Accepted) return;
              nbm::keychain::store ("NBMODES-IC8TEM/OpenSky", "client_id", id->text ().trimmed ());
              nbm::keychain::store ("NBMODES-IC8TEM/OpenSky", "client_secret", secret->text ());
              qApp->setProperty ("nbmOpenSkyId", id->text ().trimmed ());
              qApp->setProperty ("nbmOpenSkySecret", secret->text ());
              LOG_INFO ("OpenSky: credenziali OAuth2 inserite (nel portachiavi del sistema)");
            });
          if (demo) QTimer::singleShot (30000, &dlg, &QDialog::reject);
          dlg.exec ();
        }
      if (demo) return;
    }
  if (demo) return;
  st->busy = true;
  auto finish = [this, st, me, dx, mid] (QList<nbm::Aircraft> const& planes, bool ok) {
      st->busy = false;
      auto const now = QDateTime::currentDateTimeUtc ();
      if (!ok)
        {
          if (!st->lastOk.isValid ()) st->lastOk = now;   // conta i 2 minuti dal primo errore
          return;
        }
      st->lastOk = now;
      st->planes = planes;
      ++st->planesGen;   // voce 19: la cache delle righe KST si rifà con gli aerei nuovi
      // G4 popup 3: quote del terreno e rifrazione dai dati di LIVETROPOVHF, se l'utente ha detto si'
      nbm::AsEnvironment env;
      QString envNote {"terra liscia, k 4/3"};
      if (m_nbmLt && m_settings->value ("NBM/AS/LtUse", false).toBool ())
        {
          QString detail;
          double const k = m_nbmLt->kFactor (mid.lat, mid.lon, now, &detail);
          if (!std::isnan (k)) env.k = k;
          auto * lt = m_nbmLt.get ();
          env.elevM = [lt] (double la, double lo) {return lt->elevationM (la, lo);};
          env.antennaM = m_settings->value ("NBM/AS/AntennaM", 10.0).toDouble ();
          envNote = QString {"terreno LIVETROPOVHF (antenna %1 m), %2"}.arg (env.antennaM)
            .arg (std::isnan (k) ? QStringLiteral ("k 4/3 (GFS assente)") : detail);
        }
      st->windows = nbm::aircraft::windows (me, dx, planes, now, 900, m_settings->value ("NBM/AS/CorridorKm", 25.0).toDouble (), &env);
      // #5/#7: maschera — scarta le finestre con angolo di arrivo troppo alto (aereo troppo alto),
      // sotto l'orizzonte, o con l'aereo oltre una quota massima (lo scatter rende al meglio a ~3 gradi)
      {
        double const maxAngle = m_settings->value ("NBM/AS/MaxArrivalDeg", 8.0).toDouble ();   // 0 = nessun limite
        double const horizonDeg = m_settings->value ("NBM/AS/HorizonMask", true).toBool ()
          ? m_settings->value ("NBM/AS/HorizonMinDeg", 0.0).toDouble () : -90.0;
        int const maxFL = m_settings->value ("NBM/AS/MaxFL", 0).toInt ();                        // 0 = nessun limite
        QList<nbm::AsWindow> keep;
        for (auto const& w : st->windows)
          {
            if (maxAngle > 0 && w.elevation > maxAngle) continue;           // #7 angolo di arrivo
            if (w.elevation < horizonDeg) continue;                         // #5 sotto l'orizzonte
            if (maxFL > 0 && w.ac.altFt / 100.0 > maxFL) continue;          // quota massima
            keep << w;
          }
        if (keep.size () != st->windows.size ())
          LOG_INFO ("Aircraft scatter: maschera, scartate " << (st->windows.size () - keep.size ())
                    << " finestre su " << st->windows.size () << " (angolo>" << maxAngle << " / sotto orizzonte / quota)");
        st->windows = keep;
      }
      LOG_INFO ("Aircraft scatter: modello " << envNote.toStdString ());
      LOG_INFO ("Aircraft scatter: " << planes.size () << " aerei, " << st->windows.size () << " finestre verso " << ui->dxGridEntry->text ());
      int const lead = m_settings->value ("NBM/AS/AlertLeadS", 60).toInt ();
      for (auto const& w : st->windows)
        {
          auto const in = now.secsTo (w.start);
          auto const key = w.ac.flight + '|' + ui->dxCallEntry->text () + '|' + w.start.toString ("hhmm");
          if (in >= 0 && in <= lead && !st->alerted.contains (key)
              && (!st->mutedUntil.isValid () || now > st->mutedUntil))
            {
              st->alerted.insert (key);
              nbmAircraftAlert (QVariant::fromValue (w));
              break;
            }
        }
    };
  QNetworkRequest req;
  req.setHeader (QNetworkRequest::UserAgentHeader, QString {"NBMODES-IC8TEM/%1"}.arg (NBM_VERSION_STR));
  if (!st->useOpenSky)
    {
      int const nm = qBound (50, int (path / 2 / 1.852 + 60), 250);
      req.setUrl (QUrl {QString {"https://api.airplanes.live/v2/point/%1/%2/%3"}.arg (mid.lat, 0, 'f', 4).arg (mid.lon, 0, 'f', 4).arg (nm)});
      auto * r = st->net->get (req);
      connect (r, &QNetworkReply::finished, this, [r, finish] {
          r->deleteLater ();
          bool const ok = r->error () == QNetworkReply::NoError;
          if (!ok) LOG_INFO ("airplanes.live: " << r->errorString ());
          finish (ok ? nbm::aircraft::parseAirplanesLive (r->readAll ()) : QList<nbm::Aircraft> {}, ok);
        });
      return;
    }
  // OpenSky: riquadro attorno al cammino
  double const lamin = qMin (me.lat, dx.lat) - 1.5, lamax = qMax (me.lat, dx.lat) + 1.5;
  double const lomin = qMin (me.lon, dx.lon) - 2.0, lomax = qMax (me.lon, dx.lon) + 2.0;
  req.setUrl (QUrl {QString {"https://opensky-network.org/api/states/all?lamin=%1&lomin=%2&lamax=%3&lomax=%4"}
                    .arg (lamin, 0, 'f', 3).arg (lomin, 0, 'f', 3).arg (lamax, 0, 'f', 3).arg (lomax, 0, 'f', 3)});
  auto get = [this, st, req, finish] () mutable {
      if (!st->token.isEmpty ()) req.setRawHeader ("Authorization", "Bearer " + st->token.toLatin1 ());
      auto * r = st->net->get (req);
      connect (r, &QNetworkReply::finished, this, [r, finish] {
          r->deleteLater ();
          bool const ok = r->error () == QNetworkReply::NoError;
          if (!ok) LOG_INFO ("OpenSky: " << r->errorString ());
          finish (ok ? nbm::aircraft::parseOpenSky (r->readAll ()) : QList<nbm::Aircraft> {}, ok);
        });
    };
  auto id = qApp->property ("nbmOpenSkyId").toString ();
  auto secret = qApp->property ("nbmOpenSkySecret").toString ();
  if (id.isEmpty ()) id = nbm::keychain::load ("NBMODES-IC8TEM/OpenSky", "client_id");
  if (secret.isEmpty () && !id.isEmpty ()) secret = nbm::keychain::load ("NBMODES-IC8TEM/OpenSky", "client_secret");
  if (id.isEmpty () || secret.isEmpty () || (st->tokenExpiry.isValid () && QDateTime::currentDateTimeUtc () < st->tokenExpiry))
    {
      get ();
      return;
    }
  // OAuth2 client credentials
  QNetworkRequest tokenReq {QUrl {"https://auth.opensky-network.org/auth/realms/opensky-network/protocol/openid-connect/token"}};
  tokenReq.setHeader (QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
  QUrlQuery body;
  body.addQueryItem ("grant_type", "client_credentials");
  body.addQueryItem ("client_id", id);
  body.addQueryItem ("client_secret", secret);
  auto * r = st->net->post (tokenReq, body.toString (QUrl::FullyEncoded).toLatin1 ());
  connect (r, &QNetworkReply::finished, this, [r, st, get] () mutable {
      r->deleteLater ();
      auto const o = QJsonDocument::fromJson (r->readAll ()).object ();
      st->token = o.value ("access_token").toString ();
      st->tokenExpiry = QDateTime::currentDateTimeUtc ().addSecs (qMax (60, o.value ("expires_in").toInt () - 60));
      LOG_INFO ("OpenSky: token OAuth2 " << (st->token.isEmpty () ? "non ottenuto, uso anonimo" : "ottenuto"));
      get ();
    });
}

void MainWindow::nbmAircraftAlert (QVariant const& v)
{
  auto * st = static_cast<AsState *> (m_nbmAs);
  auto const w = v.value<nbm::AsWindow> ();
  auto const now = QDateTime::currentDateTimeUtc ();
  auto * dlg = new QDialog {this, Qt::Tool | Qt::WindowStaysOnTopHint};
  dlg->setAttribute (Qt::WA_DeleteOnClose);
  dlg->setWindowTitle (tr ("Aircraft scatter: window coming"));
  auto * v2 = new QVBoxLayout {dlg};
  auto * title = new QLabel {QString {"✈ "} + tr ("Aircraft scatter: window coming"), dlg};
  title->setObjectName ("nbmCardTitle");
  v2->addWidget (title);
  QString const size = w.ac.sizeClass () == "large" ? tr ("large") : w.ac.sizeClass () == "small" ? tr ("small") : tr ("medium");
  // #4: accanto al livello di volo (FL) anche la quota in metri (1 FL = 100 ft; 1 ft = 0,3048 m)
  auto * big = new QLabel {tr ("In %1 s · %2 (%3, %4) · FL%5 (~%6 m)").arg (qMax (0, int (now.secsTo (w.start))))
                           .arg (w.ac.flight, w.ac.type.isEmpty () ? "?" : w.ac.type, size)
                           .arg (qRound (w.ac.altFt / 100.0), 3, 10, QChar {'0'})
                           .arg (qRound (w.ac.altFt * 0.3048)), dlg};
  QFont f = big->font ();
  f.setPointSizeF (f.pointSizeF () * 1.25);
  f.setBold (true);
  big->setFont (f);
  v2->addWidget (big);
  v2->addWidget (new QLabel {tr ("Crosses the common volume %1 – %2 (%3)").arg (m_config.my_callsign (), ui->dxCallEntry->text (),
                                                                               ui->dxGridEntry->text ()), dlg});
  v2->addWidget (new QLabel {tr ("Start %1 duration ~%2 s").arg (w.start.toUTC ().toString ("hh:mm:ss")).arg (w.durationS), dlg});
  v2->addWidget (new QLabel {tr ("Doppler %1 Hz (144) · %2 Hz (432)").arg (QString::asprintf ("%+d", int (qRound (w.doppler144))),
                                                                           QString::asprintf ("%+d", int (qRound (w.doppler432)))), dlg});
  v2->addWidget (new QLabel {tr ("Rotator %1° el %2°").arg (qRound (w.azimuth)).arg (qRound (w.elevation)), dlg});
  auto * row = new QHBoxLayout;
  auto * rotor = new QPushButton {tr ("Point the rotator"), dlg};
  rotor->setToolTip (tr ("Turn the antenna to the aircraft (azimuth and elevation)"));
  connect (rotor, &QPushButton::clicked, this, [this, w] {
      if (!m_nbmRotator) return;
      int const az = int (qRound (w.azimuth)), el = qMax (0, int (qRound (w.elevation)));
      m_nbmRotator->turnTo (az, el);
      showStatusMessage (tr ("Rotator: az %1° el %2°").arg (az).arg (el));
    });
  auto * ignore = new QPushButton {tr ("Ignore"), dlg};
  auto * mute = new QPushButton {tr ("Quiet 10 min"), dlg};
  row->addWidget (rotor);
  row->addWidget (ignore);
  row->addWidget (mute);
  v2->addLayout (row);
  connect (ignore, &QPushButton::clicked, dlg, &QDialog::close);
  connect (mute, &QPushButton::clicked, dlg, [st, dlg] {
      if (st) st->mutedUntil = QDateTime::currentDateTimeUtc ().addSecs (600);
      LOG_INFO ("Aircraft scatter: avvisi zittiti per 10 minuti");
      dlg->close ();
    });
  LOG_INFO ("Aircraft scatter: avviso " << w.ac.flight << " tra " << now.secsTo (w.start) << " s, durata " << w.durationS
            << " s, Doppler 144 " << w.doppler144 << " Hz, az " << w.azimuth);
  QTimer::singleShot (qMax (30, int (now.secsTo (w.start)) + w.durationS) * 1000, dlg, &QDialog::close);
  dlg->show ();
}

void MainWindow::nbmAircraftKst ()
{
  auto * st = static_cast<AsState *> (m_nbmAs);
  auto const now = QDateTime::currentDateTimeUtc ();
  QList<nbm::AsWindow> next;
  if (st) for (auto const& w : st->windows) if (w.start.addSecs (w.durationS) > now) next << w;
  auto const dxCall = ui->dxCallEntry->text ().trimmed ();
  if (dxCall.isEmpty () || next.isEmpty ())
    {
      MessageBox::information_message (this, tr ("Aircraft scatter"),
        tr ("No aircraft scatter window towards the DX in the next 15 minutes (DX call and locator needed, "
            "Accessories › Aircraft scatter switched on)."));
      return;
    }
  QDialog dlg {this};
  dlg.setWindowTitle (tr ("Aircraft scatter: send windows to the DX"));
  dlg.setMinimumWidth (620);
  auto * v = new QVBoxLayout {&dlg};
  auto * title = new QLabel {QString {"✈ "} + tr ("Aircraft scatter: send windows to the DX"), &dlg};
  title->setObjectName ("nbmCardTitle");
  v->addWidget (title);
  v->addWidget (new QLabel {tr ("Message for ON4KST, chat 144 MHz:"), &dlg});
  auto * text = new QLineEdit {&dlg};
  text->setReadOnly (true);
  v->addWidget (text);
  auto * freq = new QCheckBox {tr ("include the frequency and the period"), &dlg};
  freq->setChecked (true);
  v->addWidget (freq);
  auto build = [this, next, dxCall, text, freq] {
      auto m = nbm::aircraft::kstMessage (dxCall, next, m_operatingFrequency.rx () / 1e6, m_mode, m_txFirst, m_config.my_callsign ());
      if (!freq->isChecked ())
        m = QString {"/CQ %1 AS %2 de %3"}.arg (dxCall, m.section (" AS ", 1).section (' ', 0, -5), m_config.my_callsign ());
      text->setText (m);
    };
  build ();
  connect (freq, &QCheckBox::toggled, &dlg, build);
  auto * note = new QLabel {tr ("«Send» copies the message: paste it in the KST chat (Ctrl+V)."), &dlg};
  note->setObjectName ("nbmMuted");
  v->addWidget (note);
  auto * row = new QHBoxLayout;
  row->addStretch (1);
  auto * send = new QPushButton {tr ("Send"), &dlg};
  auto * edit = new QPushButton {tr ("Edit"), &dlg};
  auto * cancel = new QPushButton {tr ("Cancel"), &dlg};
  send->setDefault (true);
  row->addWidget (send);
  row->addWidget (edit);
  row->addWidget (cancel);
  v->addLayout (row);
  connect (edit, &QPushButton::clicked, &dlg, [text] {text->setReadOnly (false); text->setFocus ();});
  connect (cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
  connect (send, &QPushButton::clicked, &dlg, [&dlg, text] {
      QGuiApplication::clipboard ()->setText (text->text ());
      LOG_INFO ("Aircraft scatter: messaggio KST copiato: " << text->text ());
      dlg.accept ();
    });
  if (qEnvironmentVariableIsSet ("NBM_AS_DEMO")) QTimer::singleShot (30000, &dlg, &QDialog::reject);
  dlg.exec ();
}

// ---------------------------------------------------------------- P2: finestre per famiglia di modi
QString MainWindow::nbmModeFamily (QString const& mode)
{
  static QStringList const ms {"MSK144", "MSKMS", "FSK441", "JTMS", "ISCAT", "JT6M", "PI4"};
  static QStringList const eme {"Q65", "JT65", "JT4", "Echo"};
  static QStringList const wspr {"WSPR", "FST4W"};
  if (ms.contains (mode)) return "MS";
  if (eme.contains (mode)) return "EME";
  if (wspr.contains (mode)) return "WSPR";
  if (mode.isEmpty ()) return {};
  return "FT";
}

void MainWindow::nbmSaveFamilyWindows (QString const& family)
{
  if (family.isEmpty ()) return;
  QList<QPair<QString, QWidget *>> const windows {{"Spectrum", m_wideGraph.data ()}, {"MsDisplay", m_fastGraph.data ()},
                                                  {"Astro", static_cast<QWidget *> (m_astroWidget.data ())},
                                                  {"Echo", m_echoGraph.data ()}};
  QStringList open;
  for (auto const& w : windows)
    {
      if (!w.second) continue;
      if (w.second == m_wideGraph.data () && m_wideGraph->nbmEmbedded ()) continue;   // O9: e' dentro la finestra
      m_settings->setValue ("NBM/Windows/" + family + "/" + w.first + "Visible", w.second->isVisible ());
      if (w.second->isVisible ())
        {
          m_settings->setValue ("NBM/Windows/" + family + "/" + w.first + "Geometry", w.second->saveGeometry ());
          open << w.first;
        }
    }
  LOG_INFO ("Finestre memorizzate per la famiglia " << family << ": aperte " << open.join (", "));
}

void MainWindow::nbmRestoreFamilyWindows (QString const& family)
{
  if (family.isEmpty () || !m_settings->contains ("NBM/Windows/" + family + "/SpectrumVisible")) return;   // prima volta: come la versione
  QList<QPair<QString, QWidget *>> const windows {{"Spectrum", m_wideGraph.data ()}, {"MsDisplay", m_fastGraph.data ()},
                                                  {"Astro", static_cast<QWidget *> (m_astroWidget.data ())},
                                                  {"Echo", m_echoGraph.data ()}};
  for (auto const& w : windows)
    {
      if (!w.second) continue;
      if (w.second == m_wideGraph.data () && m_wideGraph->nbmEmbedded ()) continue;   // O9: e' dentro la finestra
      auto const key = "NBM/Windows/" + family + "/" + w.first;
      if (!m_settings->contains (key + "Visible")) continue;
      bool const visible = m_settings->value (key + "Visible").toBool ();
      if (visible)
        {
          auto const g = m_settings->value (key + "Geometry").toByteArray ();
          if (!g.isEmpty ()) w.second->restoreGeometry (g);
          if (!w.second->isVisible ()) w.second->show ();
        }
      else if (w.second->isVisible () && w.first != "Astro")
        w.second->hide ();
    }
  LOG_INFO ("Finestre ripristinate per la famiglia " << family);
}

// ---------------------------------------------------------------- P2: WAV salvati conservati per N giorni
void MainWindow::nbmPruneSavedWav ()
{
  int const days = m_settings->value ("NBM/WavKeepDays", 0).toInt ();
  if (days <= 0) return;
  auto const dir = m_config.save_directory ();
  auto const limit = QDateTime::currentDateTime ().addDays (-days);
  int removed = 0;
  qint64 bytes = 0;
  for (auto const& fi : dir.entryInfoList ({"*.wav", "*.c2"}, QDir::Files | QDir::Writable))
    if (fi.lastModified () < limit)
      {
        bytes += fi.size ();
        if (QFile::remove (fi.absoluteFilePath ())) ++removed;
      }
  if (removed) LOG_INFO ("WAV salvati: tolti " << removed << " file piu' vecchi di " << days << " giorni (" << bytes / 1048576 << " MB) da "
                         << dir.absolutePath ());
}

// ---------------------------------------------------------------- T1: misura delle risorse
void MainWindow::nbmLogResources ()
{
  static NbmCpuState st;   // IC8TEM-Claude (4/12, risorse): (pid, creazione) -> CPU, orologio monotono, Job Object
  auto const list = nbm::measureProcesses ();
  auto const cpu = nbmCpuOneCore (st, list);
  double const totalRam = nbm::totalRamMB ();
  int const cores = std::max (1, nbm::cpuCount ());
  QStringList parts;
  double ram = 0, commit = 0;
  for (int i = 0; i < list.size (); ++i)
    {
      auto const& u = list[i];
      // IC8TEM-Claude (4/12, T1 misura): anche i picchi dall'avvio, per misurare T1
      // IC8TEM-Claude (4/12, risorse in percentuale): RAM e CPU anche in % del PC
      // IC8TEM-Claude (4/12, risorse): i decoder nel Job Object sono gia' nel «di cui decoder» del totale: lo si scrive,
      // cosi' nessuno li somma una seconda volta
      bool const inJobTotal = st.jobOneCore >= 0 && u.inJob;
      parts << QString {"%1 RAM %2 MB (%3% del PC) impegnata %4 MB picco RAM %5 MB picco impegnata %6 MB CPU %7% di un nucleo (%8% del PC%10) thread %9"}
               .arg (u.name).arg (u.ramMB, 0, 'f', 0).arg (nbmPct (totalRam > 0 ? 100. * u.ramMB / totalRam : -1))
               .arg (u.commitMB, 0, 'f', 0).arg (u.peakRamMB, 0, 'f', 0).arg (u.peakCommitMB, 0, 'f', 0)
               .arg (nbmPct (cpu[i])).arg (nbmPct (cpu[i] < 0 ? -1 : cpu[i] / cores)).arg (u.threads)
               .arg (inJobTotal ? QString {", gia' compresa nei decoder del totale"} : QString {});
      ram += u.ramMB;
      commit += u.commitMB;
    }
  auto const share = nbmShare (list, cpu, totalRam, st.jobOneCore);
  // IC8TEM-Claude (4/12, risorse): con il Job Object anche la CPU di tutti i decoder dall'ultima riga RISORSE,
  // compresi quelli nati e finiti fra due righe (la fotografia li perde); «di cui»: e' gia' dentro la CPU del totale
  QString job;
  if (st.jobOneCore >= 0 && st.dtSeconds > 0)
    job = QString {", di cui decoder (tutti, anche finiti) CPU %1% del PC negli ultimi %2 min"}
            .arg (nbmPct (st.jobOneCore / cores)).arg (std::max (1, qRound (st.dtSeconds / 60.)));
  LOG_INFO ("RISORSE modo " << m_mode << ", totale RAM " << qRound (ram) << " MB su " << qRound (totalRam) << " MB del PC ("
            << nbmPct (share.ramPct).toStdString () << "%), CPU " << nbmPct (share.cpuPct).toStdString () << "% del PC"
            << job.toStdString () << ", impegnata "
            << qRound (commit) << " MB; " << parts.join ("; ") << " (" << cores << " nuclei; allarme al "
            << int (nbm::ResourceAlarm::kOn) << "% del PC)");
  nbmNetsLogCpu ();   // IC8TEM-Claude (11/12, voce 11): quota di CPU di ogni rete, per la misura sui PC vecchi
}

void MainWindow::nbmResourcesWindow ()
{
  auto * dlg = new QDialog {this, Qt::Window};
  dlg->setAttribute (Qt::WA_DeleteOnClose);
  dlg->setWindowTitle (tr ("Resources (RAM and CPU)"));
  dlg->resize (900, 320);
  auto * v = new QVBoxLayout {dlg};
  auto * title = new QLabel {tr ("Resources (RAM and CPU)"), dlg};
  title->setObjectName ("nbmCardTitle");
  v->addWidget (title);
  // IC8TEM-Claude (4/12, risorse in percentuale): colonne in % del PC e riga del totale; in rosso dal 30%
  // IC8TEM-Claude (4/12, risorse): il rosso usa la misura di 2 s, l'allarme la media di 60 s: la nota lo dice
  auto * table = new QTableWidget {0, 8, dlg};
  table->setHorizontalHeaderLabels ({tr ("Process"), tr ("RAM in use"), tr ("RAM % of PC"), tr ("Committed"),
                                     tr ("CPU now (1 core)"), tr ("CPU % of PC"), tr ("CPU total"), tr ("Threads")});
  table->verticalHeader ()->hide ();
  table->setEditTriggers (QAbstractItemView::NoEditTriggers);
  table->horizontalHeader ()->setSectionResizeMode (0, QHeaderView::Stretch);
  v->addWidget (table, 1);
  double const totalRam = nbm::totalRamMB ();
  auto * note = new QLabel {tr ("RAM % of PC = share of the %1 MB of RAM of this PC; CPU % of PC = share of all %2 cores together "
                                "(CPU now = percentage of one core in the last 2 s). From %3% the value turns red: here it is the "
                                "value of the last 2 s, so a short decoder burst is enough. The RISORSE ALLARME line in the verbose "
                                "log (and the warning in the status bar) uses instead the average of the last 60 s, so it appears "
                                "only when the load lasts. Every 5 minutes the same values go into the verbose log as "
                                "RISORSE lines, for before/after comparisons.")
                                .arg (qRound (totalRam)).arg (nbm::cpuCount ()).arg (int (nbm::ResourceAlarm::kOn)), dlg};
  note->setWordWrap (true);
  note->setObjectName ("nbmMuted");
  v->addWidget (note);
  auto * timer = new QTimer {dlg};
  auto prev = std::make_shared<NbmCpuState> ();
  auto refresh = [table, prev, totalRam] {
      auto const list = nbm::measureProcesses ();
      auto const cpu = nbmCpuOneCore (*prev, list);
      int const cores = std::max (1, nbm::cpuCount ());
      auto const share = nbmShare (list, cpu, totalRam, prev->jobOneCore);
      table->setRowCount (list.size () + 1);
      auto put = [table] (int r, QStringList const& cells, QList<double> const& pct, bool bold) {
          for (int c = 0; c < cells.size (); ++c)
            {
              auto * it = new QTableWidgetItem {cells[c]};
              double const p = c == 2 ? pct.value (0, -1) : c == 5 ? pct.value (1, -1) : -1;
              if (p >= nbm::ResourceAlarm::kOn) it->setForeground (QColor {"#ff5a5f"});
              if (bold || p >= nbm::ResourceAlarm::kOn)
                {
                  auto f = it->font ();
                  f.setBold (true);
                  it->setFont (f);
                }
              table->setItem (r, c, it);
            }
        };
      double ram = 0, commit = 0, cpuSec = 0;
      int threads = 0;
      for (int r = 0; r < list.size (); ++r)
        {
          auto const& u = list[r];
          double const ramPct = totalRam > 0 ? 100. * u.ramMB / totalRam : -1;
          double const pcPct = cpu[r] < 0 ? -1 : cpu[r] / cores;
          put (r, {u.name, QString::number (u.ramMB, 'f', 0) + " MB", ramPct < 0 ? "?" : nbmPct (ramPct) + " %",
                   QString::number (u.commitMB, 'f', 0) + " MB", cpu[r] < 0 ? QString {"…"} : nbmPct (cpu[r]) + " %",
                   pcPct < 0 ? QString {"…"} : nbmPct (pcPct) + " %", QString::number (u.cpuSeconds, 'f', 1) + " s",
                   QString::number (u.threads)}, {ramPct, pcPct}, false);
          ram += u.ramMB; commit += u.commitMB; cpuSec += u.cpuSeconds; threads += u.threads;
        }
      put (list.size (), {tr ("Total"), QString::number (ram, 'f', 0) + " MB", nbmPct (share.ramPct) + " %",
                          QString::number (commit, 'f', 0) + " MB", QString {}, share.cpuPct < 0 ? QString {"…"} : nbmPct (share.cpuPct) + " %",
                          QString::number (cpuSec, 'f', 1) + " s", QString::number (threads)}, {share.ramPct, share.cpuPct}, true);
    };
  connect (timer, &QTimer::timeout, dlg, refresh);
  refresh ();
  timer->start (2000);
  dlg->show ();
}

// D5: modo MS in trasmissione = modo scelto nel display MS (MSK144 resta il generatore originale)
int MainWindow::nbmMsTxModeId () const
{
  if (m_mode != "MSK144" || !m_nbmPing) return 0;
  int const id = nbm::MshvEngine::mshvModeId (m_nbmPing->msMode ());
  return id > 0 ? id : 0;
}

void MainWindow::nbmGenMsTxWave (char const * message, char * msgsent)
{
  int const id = nbmMsTxModeId ();
  QByteArray text = QByteArray (message, 37).trimmed ().toUpper ();
  // IC8TEM-Claude (10/12, voce 148; foto della voce 146: Tx2 JT6M «IV3KKW IC8TEM +02»): gen6m di MSHV conosce solo
  // 0-9 A-Z spazio . , / # ? $ e per un altro carattere (il «+» o il «-» di un rapporto scritto a mano) ripete il
  // codice di quello prima: in aria usciva un carattere sbagliato. Gli altri si tolgono, come nei messaggi generati
  // 10/12, voce 148, IC8TEM: «anche iscat e mskms hanno i rapporti come fsk441»: anche geniscat di ISCAT ha il suo
  // alfabeto (0-9 A-Z spazio / . ? -) e il resto va in aria come spazio (nbm::fsk441::cleanTx)
  auto const msMode = m_nbmPing->msMode ();
  if (msMode == "JT6M" || msMode.startsWith (QLatin1String ("ISCAT")) || msMode == "JTMS")   // voce 148: anche JTMS
    {
      QByteArray const ok = nbm::fsk441::cleanTx (QString::fromLatin1 (text), msMode).toLatin1 ();
      if (ok != text) LOG_INFO ("TX MS " << msMode << ": \"" << text.constData () << "\" -> \"" << ok.constData ()
                                << "\" (caratteri che il modo non trasmette tolti)");
      // revisione: un messaggio fatto solo di caratteri non validi (es. «+++») resterebbe vuoto e il generatore
      // manderebbe 30 s di spazi; si lascia com'era (come prima della voce 148) e lo si segnala
      if (ok.isEmpty () && !text.isEmpty ())
        LOG_WARN ("TX MS " << msMode << ": \"" << text.constData () << "\" senza caratteri validi, lasciato com'era");
      else text = ok;
    }
  std::vector<float> w;
  int const n = nbm_ms_txgen_48k (text.constData (), id, w);
  size_t const cap = NBM_FOXWAVE_N;
  size_t const m = std::min (size_t (n), cap);
  for (size_t i = 0; i < m; ++i) nbm_foxwave ()[i] = 0.95f * w[i];
  std::fill (nbm_foxwave () + m, nbm_foxwave () + std::min (cap, m + 48000), 0.f);
  std::fill_n (msgsent, 37, ' ');
  std::copy (text.cbegin (), text.cbegin () + std::min (37, int (text.size ())), msgsent);
  LOG_INFO ("TX MS " << m_nbmPing->msMode () << ": \"" << text.constData () << "\" " << n << " campioni a 48 kHz");
  // IC8TEM-Claude (8/12, voce 10): il tipo di messaggio a 77 bit qui non c'e'. In FSK441 il 73 e il log li decide
  // l'auto-sequenza FSK441 (nbmFsk441Apply): con un tipo vecchio rimasto da MSK144 la TX del 73 chiederebbe un
  // secondo log
  if (nbmFsk441Active ()) m_currentMessageType = -1;
}

// IC8TEM-Claude (8/12, voce 10, proposte FSK441 1-4, IC8TEM: «auto-sequenza come MSHV», «IARU classica», «rapporto
// automatico dai ping», «log quando ricevo RRR e mando 73»). La radio resta in MSK144, il display MS e' in FSK441
// IC8TEM-Claude (10/12, voce 146, IC8TEM: «commit in urgenza, jt6m rapporti come fsk441»; foto: in JT6M Tx2
// «IV3KKW IC8TEM +02», il rapporto dei modi a 77 bit): JT6M come in MSHV usa gli stessi messaggi IARU in testo libero
// di FSK441 («IV3KKW IC8TEM 26», «R26», «RRR», «73»), col rapporto automatico dai ping e la stessa auto-sequenza.
// Il periodo T/R suo (voce 110) resta solo di FSK441; nel registro il modo e' quello del display (JT6M)
// IC8TEM-Claude (11/12, voce 148, IC8TEM: «mi raccomando in JT65 mi devi permettere A B C ed i messaggi short»):
// i punti che WSJT-X lega a «Abilita funzioni VHF/UHF/Microonde» valgono anche per il JT65 con B, C o short
bool MainWindow::nbmJt65Vhf () const
{
  return m_config.enable_VHF_features () || (m_mode == "JT65" && (m_nSubMode > 0 || m_bShMsgs));
}

bool MainWindow::nbmFsk441Active () const
{
  if (m_mode != "MSK144" || !m_nbmPing) return false;
  auto const ms = m_nbmPing->msMode ();
  // IC8TEM-Claude (10/12, voce 148, IC8TEM: «anche iscat e mskms hanno i rapporti come fsk441»): messaggi liberi
  // IARU, rapporto dai ping e auto-sequenza anche in ISCAT (A e B) e MSKMS. Il periodo T/R della voce 110 resta solo
  // FSK441 (nbmFsk441Period guarda il modo da se')
  // IC8TEM-Claude (11/12, voce 148, IC8TEM: «per i modi MSKMS JT6M ISCAT JTMS prendi da MSHV il sistema delle
  // macro»): anche JTMS, con le macro e il rapporto calcolato come MSHV
  return ms == "FSK441" || ms == "JT6M" || ms.startsWith (QLatin1String ("ISCAT")) || ms == "MSKMS" || ms == "JTMS";
}

void MainWindow::nbmFsk441GenMsgs ()
{
  QString const his = ui->dxCallEntry->text ().trimmed ().toUpper ();
  QString const hisBase = nbm::fsk441::baseCall (his);
  if (hisBase != m_nbmFskRptCall)
    {
      // nuovo corrispondente: rapporto, ping e log ripartono da capo
      m_nbmFskRptCall = hisBase;
      m_nbmFskRptSent.clear ();
      m_nbmFskPingMs = 0;
      m_nbmFskPingDb = -99;
      m_nbmFskLogged.clear ();
    }
  // IC8TEM-Claude (10/12, voce 148, IC8TEM: «anche iscat e mskms hanno i rapporti come fsk441»): ogni modo del
  // display MS ha la sua scala di durata e dB (nbm::fsk441::scaleFor)
  auto const scale = nbm::fsk441::scaleFor (m_nbmPing ? m_nbmPing->msMode () : QString {});
  QString const rpt = m_nbmFskRptSent.isEmpty () ? nbm::fsk441::report (m_nbmFskPingMs, m_nbmFskPingDb, scale) : m_nbmFskRptSent;
  // IC8TEM-Claude (11/12, voce 148, IC8TEM: «per i modi MSKMS JT6M ISCAT JTMS prendi da MSHV il sistema delle
  // macro»): Tx1-Tx6 dalle macro di Strumenti › Macro MS (gruppo JTMS/FSK441/ISCAT/JT6M o MSKMS, come MSHV); di serie
  // quelle di MSHV per la Regione 1 col rapporto («K1ABC IC8TEM 26 26», «RRRR RRRR IC8TEM», «73 IC8TEM»). Col tipo
  // «RSQ e numero progressivo» il rapporto inviato e' l'RSQ delle macro. La Tx7 di MSHV (CQ con la QRG) resta nella
  // finestra delle macro: qui le righe Tx sono sei
  auto const msMode = m_nbmPing ? m_nbmPing->msMode () : QString {};
  // IC8TEM-Claude (11/12, revisione 1.9.0): macro dalla cache (rilette solo dopo saveMacros), non dall'ini a ogni volta
  auto const mac = nbm::fsk441::cachedMacros (m_settings);
  auto const f = nbm::fsk441::macroFields (mac, msMode, m_config.my_callsign (), his, m_config.my_grid (), rpt,
                                           qint64 (m_operatingFrequency.rx ()));
  auto const m = nbm::fsk441::messagesFromMacros (nbm::fsk441::macroGroupA (msMode) ? mac.a : mac.b, f);
  ui->tx1->setText (m.tx[1]);
  ui->tx2->setText (m.tx[2]);
  ui->tx3->setText (m.tx[3]);
  ui->tx4->setText (m.tx[4]);
  ui->tx5->lineEdit ()->setText (m.tx[5]);
  ui->tx6->setText (m.tx[6]);
  if (!his.isEmpty ()) m_rptSent = f.report;
  m_gen_message_is_cq = false;
}

namespace
{
  // testo FSK441 di una riga nel formato dei modi veloci ("hhmmss dB T DF &  messaggio"), senza le annotazioni
  // (paese, distanza, provenienza) che la finestra aggiunge dopo lo spazio fisso
  QString nbmFsk441Text (QString line)
  {
    int const nb = line.indexOf (QChar::Nbsp);
    if (nb >= 0) line.truncate (nb);
    int const amp = line.indexOf ('&');
    // IC8TEM-Claude (11/12, voce 178): dopo «&  » il messaggio occupa 37 colonne; quello che segue sono i segni aggiunti
    // dalla finestra senza spazio fisso («(M)», «240 ms corto» della proposta 9, « S» del secondo canale): fuori
    // (revisione) la finestra toglie il riempimento prima dei segni: si taglia anche al primo «(», che FSK441 non trasmette
    QString t = amp >= 0 ? line.mid (amp + 1).left (39) : line;
    int const par = amp >= 0 ? t.indexOf ('(') : -1;
    if (par >= 0) t.truncate (par);
    return t.trimmed ();
  }
}

bool MainWindow::nbmFsk441Decode (QString const& line)
{
  if (!nbmFsk441Active ()) return false;
  QString const msg = nbmFsk441Text (line);
  // IC8TEM-Claude (10/12, voce 150): la riga sommata dai ping deboli (★) si mostra ma non guida l'auto-sequenza ne' il
  // rapporto dai ping: e' una stima da piu' ping, col vincolo del QSO; l'operatore la puo' usare col doppio clic
  if (msg.contains (QChar {0x2605})) return true;
  QString const my = m_config.my_callsign ();
  QString const his = ui->dxCallEntry->text ().trimmed ().toUpper ();
  // voce 148: locatori e RSQ contano solo col tipo di macro scelto (Strumenti › Macro MS)
  // IC8TEM-Claude (11/12, revisione 1.9.0): a ogni riga MS decodificata: macro dalla cache, non 7 letture dell'ini
  int const exch = nbm::fsk441::exchangeFor (nbm::fsk441::cachedMacros (m_settings), m_nbmPing->msMode ());
  auto const r = nbm::fsk441::parse (msg, my, his, exch);
  if (r.hasHis && nbm::fsk441::baseCall (his) == m_nbmFskRptCall)
    {
      // rapporto automatico: il ping piu' lungo e il piu' forte del corrispondente
      m_nbmFskPingMs = std::max (m_nbmFskPingMs, m_nbmFskLastMs);
      m_nbmFskPingDb = std::max (m_nbmFskPingDb, m_nbmFskLastDb);
      if (m_nbmFskRptSent.isEmpty ()) nbmFsk441GenMsgs ();
    }
  if (!nbm::shown (ui->cbAutoSeq) || !ui->cbAutoSeq->isChecked () || !m_auto) return true;
  auto const s = nbm::fsk441::next (m_ntx, msg, my, his, exch);
  if (s.ntx || s.log || s.stopTx)
    nbmFsk441Apply (s.ntx, s.hisCall, s.reportRcvd, s.log, s.stopTx, s.why, msg);
  else if (!s.why.isEmpty ())
    LOG_INFO ("FSK441 auto-sequenza: \"" << msg << "\" non seguita: " << s.why);
  return true;
}

bool MainWindow::nbmFsk441Pick (QString const& line)
{
  if (!nbmFsk441Active ()) return false;
  QString const msg = nbmFsk441Text (line);
  auto const s = nbm::fsk441::pick (msg, m_config.my_callsign (),
                                    nbm::fsk441::exchangeFor (nbm::fsk441::cachedMacros (m_settings), m_nbmPing->msMode ()));
  if (!s.ntx) return true;   // niente nominativo da chiamare: come WSJT-X, il doppio clic non cambia niente
  m_nbmFskLastMs = 0;        // il ping della riga cliccata non e' noto: il rapporto si fa coi prossimi
  m_nbmFskLastDb = -99;
  // IC8TEM-Claude (11/12, voce 178, proposta 7, IC8TEM: «QSY dopo il CQ («CQ 370 …»)»): chi chiama «CQ 375 K1ABC» ascolta
  // le risposte a 144,375: rispondendo col doppio clic la radio va li' (QSY temporanea come il Ctrl+doppio clic di
  // MSK144: tornando al CQ, Tx6, si torna alla frequenza di prima)
  // (revisione: dopo nbmFsk441Apply, che passa da Tx6 a Tx1: on_txrb6_toggled riporterebbe subito la radio alla base)
  nbmFsk441Apply (s.ntx, s.hisCall, s.reportRcvd, false, false, s.why, msg);
  if (s.ntx == 1)
    {
      int const khz = nbm::fsk441::cqQsyKHz (msg);
      if (khz >= 0)
        nbmFsk441Qsy (nbm::fsk441::qsyDialHz (qint64 (m_operatingFrequency.rx ()), khz), true,
                      QStringLiteral ("CQ %1 di %2").arg (khz).arg (s.hisCall));
    }
  if (m_config.quick_call ()) auto_tx_mode (true);   // come il doppio clic di WSJT-X con «Double-click on call sets Tx enable»
  return true;
}

// IC8TEM-Claude (11/12, voce 178, proposta 14, IC8TEM: «spot delle decodifiche FSK441 a PSK Reporter»): col modo vero (FSK441/JT6M, non MSK144 della
// radio), solo righe di un ping intero (non parziali, mediate, sommate ★ o ricomposte ~) e solo nominativi affidabili
// (nbm::fsk441::spot). Con --test-mode PSKReporter non manda niente (voce 12)
void MainWindow::nbmFsk441Spot (DecodedText const& decodedtext)
{
  if (m_nbmFskLastNoSpot || m_diskData || !m_config.spot_to_psk_reporter () || !m_nbmPing) return;
  QString const msg = nbmFsk441Text (decodedtext.string ());
  if (msg.contains (QChar {0x2605}) || msg.contains ('~')) return;
  auto const sp = nbm::fsk441::spot (msg, m_config.my_callsign ());
  if (sp.call.isEmpty ()) return;
  // un ping ripete il messaggio e i ping del QSO arrivano a raffica: uno spot per nominativo ogni 2 minuti
  static QHash<QString, qint64> last;
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  if (now - last.value (sp.call, 0) < 120000) return;
  last.insert (sp.call, now);
  auto const parts = decodedtext.string ().simplified ().split (' ');
  int const snr = parts.value (1).toInt ();
  int const df = parts.value (3).toInt ();
  // IC8TEM-Claude (11/12, revisione dell'unione 1.8.0): in ISCAT il centro non e' kCenterHz (frequenza sbagliata): niente spot; nome del modo come nell'ADIF
  if (m_nbmPing->msMode ().startsWith (QLatin1String ("ISCAT"))) return;
  QString const mode = nbm::fsk441::adifMode (m_nbmPing->msMode ());
  // frequenza del periodo decodificato (come pskPost), non quella di adesso: dopo una QSY a fine periodo sarebbe sbagliata
  Frequency const f = currentDecodeOperatingContext ().periodFrequency + nbm::fsk441rx::kCenterHz + df;
  LOG_INFO ("PSK Reporter: spot " << mode << ' ' << sp.call << ' ' << sp.grid << ' ' << f << " Hz " << snr << " dB");
  if (!m_psk_Reporter.addRemoteStation (sp.call, sp.grid, f, mode, snr, QDateTime::currentDateTimeUtc ()))
    showStatusMessage (tr ("PSK Reporter spot queue full; oldest spot dropped"));
}

void MainWindow::nbmFsk441Apply (int ntx, QString const& hisCall, QString const& rptRcvd, bool log, bool stopTx,
                                 QString const& why, QString const& line)
{
  if (!hisCall.isEmpty () && nbm::fsk441::baseCall (hisCall) != nbm::fsk441::baseCall (ui->dxCallEntry->text ()))
    {
      ui->dxCallEntry->setText (hisCall);   // -> m_hisCall (on_dxCallEntry_textChanged)
      nbmFsk441GenMsgs ();                  // nuovo corrispondente: azzera rapporto, ping e log
      m_nbmFskPingMs = std::max (0, m_nbmFskLastMs);   // il ping che ha portato la risposta
      m_nbmFskPingDb = m_nbmFskLastDb;
    }
  if (!rptRcvd.isEmpty ()) m_rptRcvd = rptRcvd;
  // il rapporto si fissa alla prima TX che lo porta (IARU: non cambia durante il QSO)
  if ((ntx == 2 || ntx == 3) && m_nbmFskRptSent.isEmpty ())
    m_nbmFskRptSent = nbm::fsk441::report (m_nbmFskPingMs, m_nbmFskPingDb,
                                           nbm::fsk441::scaleFor (m_nbmPing ? m_nbmPing->msMode () : QString {}));   // voce 148
  nbmFsk441GenMsgs ();
  if (ntx) setTxMsg (ntx);
  LOG_INFO ("FSK441 auto-sequenza: \"" << line << "\" -> " << why << (ntx ? QStringLiteral (" (Tx%1)").arg (ntx) : QString {})
            << " · DX " << m_hisCall << " · rapporto inviato " << m_nbmFskRptSent << " ricevuto " << m_rptRcvd
            << " · ping DX " << m_nbmFskPingMs << " ms " << m_nbmFskPingDb << " dB");
  QString const hisBase = nbm::fsk441::baseCall (m_hisCall);
  if (log && !hisBase.isEmpty () && hisBase != m_nbmFskLogged)
    {
      m_nbmFskLogged = hisBase;
      if (m_config.prompt_to_log () || m_config.autoLog ())
        {
          LOG_INFO ("FSK441: QSO con " << m_hisCall << " completo, registrazione (rapporti " << m_rptSent << "/" << m_rptRcvd << ")");
          scheduleLogQso ();
        }
      else
        LOG_INFO ("FSK441: QSO con " << m_hisCall << " completo; richiesta di log e log automatico spenti nelle impostazioni");
      // IC8TEM-Claude (11/12, voce 178, proposta 17, IC8TEM: «QSO completato dopo il log», «con la conferma»): nella chat
      // KST il ringraziamento al corrispondente resta pronto nella riga di invio, parte solo col clic su Invia
      nbmFsk441KstPropose (m_hisCall, nbm::fsk441::kstTnxText (m_nbmPing ? m_nbmPing->msMode () : QStringLiteral ("FSK441")));
    }
  if (stopTx)
    {
      LOG_INFO ("FSK441: 73 ricevuto, fine delle TX automatiche");
      cease_auto_Tx_after_QSO ();
    }
}

// ---- IC8TEM-Claude (11/12, voce 178, proposta FSK441 7; docs/FSK441-proposte.md, risposte dell'8/12) ----

// QSY via CAT; temporary = come il Ctrl+doppio clic di MSK144 (tornando al CQ si torna alla frequenza base)
bool MainWindow::nbmFsk441Qsy (qint64 dialHz, bool temporary, QString const& why)
{
  if (dialHz <= 0 || Frequency (dialHz) == m_operatingFrequency.rx ()) return false;
  if (!nominalFrequencyChangeAllowed (FrequencyRequestOrigin::User))
    {
      LOG_INFO ("FSK441: QSY a " << dialHz << " Hz non fatta (cambio di frequenza non permesso ora) · " << why);
      return false;
    }
  // revisione: con keep_msk144_frequency acceso la frequenza base di MSK144 non si aggiornava e al primo cambio di Tx
  // (on_txrb6_toggled) la radio tornava a 144,360. Va acceso solo per la QSY temporanea (come il Ctrl+doppio clic)
  keep_msk144_frequency = temporary;
  bool ok = false;
  {
    QScopedValueRollback<bool> qsy {msk144qsy, temporary};
    ok = requestNominalFrequencyChange (Frequency (dialHz), FrequencyRequestOrigin::User);
    if (ok) qsy.commit ();
  }
  keep_msk144_frequency = false;
  if (ok && !temporary) m_msk144basefreq = Frequency (dialHz);   // nuova frequenza base (il CQ, Tx6, torna qui)
  LOG_INFO ("FSK441: QSY a " << dialHz << " Hz" << (temporary ? " (temporanea)" : "") << (ok ? "" : " NON riuscita") << " · " << why);
  if (ok) showStatusMessage (tr ("FSK441: QSY to %1 MHz (%2)").arg (double (dialHz) / 1e6, 0, 'f', 3).arg (why));
  return ok;
}

// proposta 7 (IC8TEM: «144,370 random di serie»): la pillola FSK441 mette la radio in MSK144, che su 2 m va a 144,360;
// entrando in FSK441 da li' si va a 144,370, tornando a MSK144 da 144,370 si torna a 144,360. Una frequenza diversa
// (scelta dall'operatore, uno sked) non si tocca. NBM/Fsk441Random=false spegne tutto
void MainWindow::nbmFsk441ModeQsy (QString const& msMode)
{
  static QString last;
  QString const prev = last;
  last = msMode;
  if (m_mode != "MSK144" || !m_settings->value ("NBM/Fsk441Random", true).toBool () || m_nbmSked.active ()) return;
  bool const toFsk = msMode == "FSK441" && prev != "FSK441";
  bool const toMsk = msMode == "MSK144" && prev == "FSK441";
  if (!toFsk && !toMsk) return;
  qint64 const hz = nbm::fsk441::randomDialHz (qint64 (m_operatingFrequency.rx ()), toFsk);
  if (hz) {nbmFsk441Qsy (hz, false, toFsk ? QStringLiteral ("FSK441 random di serie") : QStringLiteral ("ritorno a MSK144"));  return;}
  if (!toFsk) return;
  // dalla pillola FSK441 la radio e' appena passata a MSK144: la frequenza di MSK144 (144,360) puo' arrivare dal CAT
  // dopo il cambio di modo del display; si riguarda una volta dopo 1,5 s
  QTimer::singleShot (1500, this, [this] {
      if (!nbmFsk441Active () || m_nbmPing->msMode () != "FSK441" || m_nbmSked.active ()) return;
      qint64 const later = nbm::fsk441::randomDialHz (qint64 (m_operatingFrequency.rx ()), true);
      if (later) nbmFsk441Qsy (later, false, QStringLiteral ("FSK441 random di serie"));
    });
}

// S1-S7: configurazione della sorgente SDR (impostazioni NBM/Sdr/*) passata alla sorgente audio
void MainWindow::nbmApplySdrConfig (bool restart)
{
  auto * sdr = qobject_cast<nbm::SdrAudioInput *> (m_soundInput);
  if (!sdr) return;
  QVariantMap c;
  c["enabled"] = m_settings->value ("NBM/Sdr/Enabled", false).toBool ();
  c["backend"] = m_settings->value ("NBM/Sdr/Backend", "file").toString ();
  c["device"] = m_settings->value ("NBM/Sdr/Device").toString ();
  c["centerHz"] = m_settings->value ("NBM/Sdr/CenterHz", 28000000.0).toDouble ();
  c["rate"] = m_settings->value ("NBM/Sdr/Rate", 192000.0).toDouble ();
  c["loOffsetHz"] = m_settings->value ("NBM/Sdr/LoOffsetHz", 0.0).toDouble ();
  c["gainDb"] = m_settings->value ("NBM/Sdr/GainDb", 0.0).toDouble ();
  c["nbSmart"] = m_settings->value ("NBM/Sdr/NbSmart", false).toBool ();          // voce 50: NB-smart sull'I/Q
  c["nbSmartDb"] = m_settings->value ("NBM/Sdr/NbSmartDb", 14.0).toDouble ();
  c["sdrplayLna"] = m_settings->value ("NBM/Sdr/SdrplayLna", 2).toInt ();
  c["angelApi"] = m_settings->value ("NBM/Sdr/AngelApi", "127.0.0.1:8091").toString ();   // popup 9: SDRangel
  c["angelUdp"] = m_settings->value ("NBM/Sdr/AngelUdp", 9998).toInt ();
  c["sdrplayGr"] = m_settings->value ("NBM/Sdr/SdrplayGr", 40).toInt ();
  c["sdrplayAgc"] = m_settings->value ("NBM/Sdr/SdrplayAgc", false).toBool ();
  c["ch2Enabled"] = m_settings->value ("NBM/Sdr/Ch2Enabled", false).toBool ();
  c["ch2DialHz"] = m_settings->value ("NBM/Sdr/Ch2DialHz", 144370000.0).toDouble ();
  c["ch2FollowDial"] = m_settings->value ("NBM/Sdr/SameFreq", false).toBool ();
  if (m_nbmWide && m_nbmWide->isVisible ())
    {
      QVariantList wd;
      for (double hz : m_nbmWide->dialsHz ()) wd << hz;
      c["wideDials"] = wd;
    }
  if (c["ch2FollowDial"].toBool ()) {c["enabled"] = false; c["ch2Enabled"] = true;}   // popup 7: radio + SDR
  // IC8TEM-Claude (11/12, voce 13, IC8TEM: «Banda larga + TCI sullo stesso canale»): con la radio in TCI l'I/Q usa
  // lo stesso server e lo stesso ricevitore del controllo (TCI-client2 = RX2, oppure il #N dell'indirizzo), se il
  // campo «File o DLL» della sorgente TCI e' vuoto o punta allo stesso server; il controllo e' anche la sorgente di
  // riserva se l'indirizzo scritto non risponde. Prima l'I/Q chiedeva sempre il ricevitore 1.
  if (m_config.is_tci ())
    {
      auto const ctl = m_settings->value ("Configuration/CATTCIPort").toString ().trimmed ();
      c["tciControl"] = ctl.isEmpty () ? QStringLiteral ("localhost:40001") : ctl;   // come TCITransceiver::do_start
      c["tciControlRx"] = m_config.rig_name () == "TCI-client2" ? 1 : 0;
    }
  // tempi della correzione automatica, solo per le prove (NBM_TCI_IQ_FAST=1: 200 ms, 1 s, 0,5-2 s, 3 tentativi)
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_TCI_IQ_FAST"))
    {
      c["tciTickMs"] = 200;
      c["tciStallMs"] = 1000;
      c["tciRetryMinMs"] = 500;
      c["tciRetryMaxMs"] = 2000;
      c["tciMaxReconnects"] = 3;
    }
  nbmQo100SdrConfig (c);   // IC8TEM-Claude (9/12, QO-100): beacon, correzione dell'LNB, spettro per la vista larga
  QMetaObject::invokeMethod (sdr, "setConfig", Qt::QueuedConnection, Q_ARG (QVariantMap, c));
  LOG_INFO ("SDR: configurazione " << (c["enabled"].toBool () ? "accesa" : "spenta") << ", motore "
            << c["backend"].toString () << ", centro " << c["centerHz"].toDouble () << " Hz, LO transverter "
            << c["loOffsetHz"].toDouble () << " Hz");
  if (restart && m_monitoring && !m_tci_audio) startSoundcardInputStream ();
  // IC8TEM-Claude (12/12, IC8TEM: «iw2dni è utente sunsdr, ed usa protocollo tci: se attiva la sorgente sdr in ricezione, come fa ad accorgersi che sta realmente ricevendo la seconda fonte?»):
  // con l'audio di ricezione dal TCI la sorgente audio dell'SDR non parte, quindi «Ricevi dall'SDR» (o «Una fonte
  // sola» nel popup 7) non cambia niente. Prima nessun avviso: col SunSDR l'operatore credeva di ricevere dall'SDR.
  // Revisioni del 12/12: niente avviso se l'I/Q serve gia' al secondo canale o alla banda larga (li' consigliava la
  // finestra gia' aperta); compare all'avvio e ogni volta che si entra nella situazione (anche dopo l'OK delle
  // Impostazioni), e si toglie quando la causa sparisce. Si usa m_tci_audio (l'audio che gira davvero: dopo un Annulla
  // m_config.tci_audio () puo' restare quello cliccato); durante l'OK la pagina QO-100 chiama qui col valore vecchio,
  // ma subito dopo mainwindow.cpp rifa' il giro con quello nuovo e corregge. Lo stato si tiene come proprieta' della
  // finestra (non static: al cambio di profilo MainWindow si ricrea nello stesso processo).
  bool const sdrIgnored = m_tci_audio && c["enabled"].toBool () && !c["ch2Enabled"].toBool ()
    && c.value ("wideDials").toList ().isEmpty ();
  bool const banner = m_nbmMock && m_nbmMock->errorBanner;
  bool const wasIgnored = property ("nbmSdrIgnored").toBool ();
  if (banner) setProperty ("nbmSdrIgnored", sdrIgnored);
  if (sdrIgnored)
    {
      LOG_WARN ("SDR: «Ricevi dall'SDR» senza effetto: l'audio di ricezione arriva dal TCI della radio; per l'I/Q "
                "servono il doppio ascolto o l'ascolto a banda larga HF");
      if (banner && (restart || !wasIgnored))
        {
          nbmShowError (tr ("SDR receive source"),
                        tr ("The receive audio comes from the radio's TCI audio (Settings › Audio, «TCI audio RX»), so «Receive from the SDR» has no effect. "
                            "To decode the SDR I/Q choose «Enable dual listening», or open Tools › HF wide listening (SDR), "
                            "or untick «TCI audio RX»."));
        }
    }
  else if (banner && m_nbmMock->errorBanner->text ().contains (QStringLiteral ("<b>%1</b>").arg (tr ("SDR receive source").toHtmlEscaped ())))
    m_nbmMock->errorBanner->hide ();
  // popup 7: ricezione dalla radio via TCI + secondo canale dall'SDR
  // IC8TEM-Claude (11/12, voce 13): anche con la sola banda larga (prima solo col secondo canale: con l'audio TCI e la
  // finestra a banda larga aperta il flusso I/Q non partiva mai). Con l'audio dal TCI la sorgente audio dell'SDR non
  // parte, quindi «Ricevi dall'SDR» qui non conta: l'SDR serve solo per secondo canale e banda larga.
  bool const wideOn = !c.value ("wideDials").toList ().isEmpty ();
  if (nbm::tciiq::startIqBeside (m_tci_audio, c["ch2Enabled"].toBool (), wideOn))
    {
      if (c["enabled"].toBool ())
        LOG_INFO ("SDR: audio di ricezione dal TCI, l'SDR serve solo per " << (wideOn ? "la banda larga" : "il secondo canale"));
      QMetaObject::invokeMethod (sdr, "startSecondOnly", Qt::QueuedConnection);
    }
}

void MainWindow::nbmSdrDialog ()
{
  QDialog d {this};
  d.setWindowTitle (tr ("SDR receive source"));
  auto * form = new QFormLayout;
  auto * enabled = new QCheckBox {tr ("Receive from the SDR instead of the sound card (TX stays on the radio)")};
  enabled->setChecked (m_settings->value ("NBM/Sdr/Enabled", false).toBool ());
  form->addRow (enabled);
  auto * backend = new QComboBox;
  QMap<QString, QString> labels {{"file", tr ("I/Q WAV file (I left, Q right)")},
                                 {"extio", tr ("ExtIO DLL, 64-bit only (most ExtIO for HDSDR are 32-bit)")},
                                 {"ic7610", tr ("IC-7610 direct, [USB 2] I/Q port (FTDI D3XX driver from the Icom package)")},
                                 {"soundiq", tr ("I/Q from a stereo sound card (FUNcube, Softrock, FiFi-SDR; sound card name in File or DLL)")},
                                 {"sdrplay", tr ("SDRplay RSP (SDRplay API 3.x)")},
                                 {"tci", tr ("TCI I/Q (ExpertSDR, SunSDR; address in File or DLL, e.g. localhost:40001)")},
                                 {"sdrangel", tr ("SDRangel (all other SDRs; its program or start script in File or DLL, API 127.0.0.1:8091, I/Q on UDP 9998)")},
                                 // IC8TEM-Claude (5/12, S4 etichetta): nome leggibile al posto di «rtl_tcp»
                                 {"rtl_tcp", tr ("RTL-SDR via network (rtl_tcp; address in File or DLL, e.g. 192.168.1.20:1234 gain=30, empty = 127.0.0.1:1234)")}};
  for (auto const& n : nbm::iqBackendNames ()) backend->addItem (labels.value (n, n), n);
  backend->setCurrentIndex (qMax (0, backend->findData (m_settings->value ("NBM/Sdr/Backend", "file"))));
  form->addRow (tr ("Source"), backend);
  auto * device = new QLineEdit {m_settings->value ("NBM/Sdr/Device").toString ()};
  auto * browse = new QPushButton {tr ("Browse…")};
  auto * row = new QHBoxLayout;
  row->addWidget (device, 1);
  row->addWidget (browse);
  form->addRow (tr ("File or DLL"), row);
  connect (browse, &QPushButton::clicked, &d, [&] {
      auto const f = QFileDialog::getOpenFileName (&d, tr ("SDR source"), device->text (),
                                                   backend->currentData () == "file" ? tr ("WAV (*.wav)") : tr ("DLL (*.dll)"));
      if (!f.isEmpty ()) device->setText (QDir::toNativeSeparators (f));
    });
  auto * center = new QDoubleSpinBox;
  center->setDecimals (6);
  center->setRange (0.001, 6000.0);
  center->setSuffix (" MHz");
  center->setValue (m_settings->value ("NBM/Sdr/CenterHz", 28000000.0).toDouble () / 1e6);
  form->addRow (tr ("Center frequency (IF)"), center);
  auto * rate = new QComboBox;
  for (int r : {48000, 96000, 192000, 384000, 768000, 2000000, 2048000}) rate->addItem (QString::number (r), r);
  rate->setCurrentIndex (qMax (0, rate->findData (m_settings->value ("NBM/Sdr/Rate", 192000.0).toInt ())));
  form->addRow (tr ("Sample rate (S/s)"), rate);
  auto * lo = new QDoubleSpinBox;
  lo->setDecimals (6);
  lo->setRange (-6000.0, 6000.0);
  lo->setSuffix (" MHz");
  lo->setValue (m_settings->value ("NBM/Sdr/LoOffsetHz", 0.0).toDouble () / 1e6);
  form->addRow (tr ("Transverter offset (RF − IF)"), lo);
  auto * gain = new QDoubleSpinBox;
  gain->setRange (-40.0, 40.0);
  gain->setSuffix (" dB");
  gain->setValue (m_settings->value ("NBM/Sdr/GainDb", 0.0).toDouble ());
  form->addRow (tr ("Audio gain"), gain);
  // voce 50: noise blanker «smart» stile Linrad sull'I/Q a banda larga (spento di serie)
  auto * nbs = new QCheckBox {tr ("NB-smart: remove short impulse noise from the I/Q (Linrad style)")};
  nbs->setChecked (m_settings->value ("NBM/Sdr/NbSmart", false).toBool ());
  nbs->setToolTip (tr ("Removes short pulses (ignition, static crashes) that stand well above the noise floor "
                       "before the audio is derived; the hit stretch is bridged, not zeroed. Strong signals are not touched."));
  form->addRow (tr ("Noise blanker"), nbs);
  auto * lna = new QSpinBox;
  lna->setRange (0, 27);
  lna->setValue (m_settings->value ("NBM/Sdr/SdrplayLna", 2).toInt ());
  auto * gr = new QSpinBox;
  gr->setRange (20, 59);
  gr->setSuffix (" dB");
  gr->setValue (m_settings->value ("NBM/Sdr/SdrplayGr", 40).toInt ());
  auto * agc = new QCheckBox {tr ("AGC")};
  agc->setChecked (m_settings->value ("NBM/Sdr/SdrplayAgc", false).toBool ());
  auto * rsp = new QHBoxLayout;
  rsp->addWidget (new QLabel {tr ("LNA state")});
  rsp->addWidget (lna);
  rsp->addWidget (new QLabel {tr ("gain reduction")});
  rsp->addWidget (gr);
  rsp->addWidget (agc);
  rsp->addStretch ();
  form->addRow (tr ("SDRplay RSP"), rsp);
  auto * ch2 = new QCheckBox {tr ("Second channel (dual listening; also with the radio as main receiver)")};
  ch2->setChecked (m_settings->value ("NBM/Sdr/Ch2Enabled", false).toBool ());
  auto * ch2f = new QDoubleSpinBox;
  ch2f->setDecimals (6);
  ch2f->setRange (0.001, 6000.0);
  ch2f->setSuffix (" MHz");
  ch2f->setValue (m_settings->value ("NBM/Sdr/Ch2DialHz", 144370000.0).toDouble () / 1e6);
  auto * ch2m = new QComboBox;
  ch2m->addItems ({"FSK441", "MSK144", "JTMS", "FSK315", "ISCAT-A", "ISCAT-B", "JT6M"});
  ch2m->setCurrentText (m_settings->value ("NBM/Sdr/Ch2Mode", "FSK441").toString ());
  auto * c2 = new QHBoxLayout;
  c2->addWidget (ch2);
  c2->addWidget (ch2f);
  c2->addWidget (ch2m);
  c2->addStretch ();
  form->addRow (tr ("Dual listening"), c2);
  auto * note = new QLabel {tr ("SDRs listed here are controlled directly by NBMODES-IC8TEM; all other SDRs through SDRangel "
                                "(separate program, not included). The SDRplay API, the FTDI D3XX driver (Icom USB I/Q package) "
                                "and ExtIO DLLs are not included: install them from "
                                "<a href=\"https://www.sdrplay.com/api/\">sdrplay.com</a> and from the makers' sites. "
                                "Example for 144 MHz with a 28 MHz transverter: center 28.350 MHz, offset 116 MHz.")};
  note->setWordWrap (true);
  note->setOpenExternalLinks (true);
  form->addRow (note);
  auto * buttons = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel};
  connect (buttons, &QDialogButtonBox::accepted, &d, &QDialog::accept);
  connect (buttons, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  auto * v = new QVBoxLayout {&d};
  v->addLayout (form);
  v->addWidget (buttons);
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_SDR_DEMO"))
    {
      QTimer::singleShot (25000, &d, &QDialog::reject);
      // voce 50: solo per le prove, NBM_GRAB_SDR=<file.png> salva la finestra SDR dopo 3 s
      if (qEnvironmentVariableIsSet ("NBM_GRAB_SDR"))
        QTimer::singleShot (3000, &d, [&d] {
            auto const file = qEnvironmentVariable ("NBM_GRAB_SDR");
            bool const ok = d.grab ().save (file);
            LOG_INFO ("Prova NBM_GRAB_SDR: finestra SDR " << d.width () << "x" << d.height () << " salvata in " << file
                      << (ok ? "" : " (errore)"));
          });
    }
  if (d.exec () != QDialog::Accepted) return;
  m_settings->setValue ("NBM/Sdr/Enabled", enabled->isChecked ());
  m_settings->setValue ("NBM/Sdr/Backend", backend->currentData ());
  m_settings->setValue ("NBM/Sdr/Device", device->text ());
  m_settings->setValue ("NBM/Sdr/CenterHz", center->value () * 1e6);
  m_settings->setValue ("NBM/Sdr/Rate", rate->currentData ());
  m_settings->setValue ("NBM/Sdr/LoOffsetHz", lo->value () * 1e6);
  m_settings->setValue ("NBM/Sdr/GainDb", gain->value ());
  m_settings->setValue ("NBM/Sdr/NbSmart", nbs->isChecked ());
  m_settings->setValue ("NBM/Sdr/SdrplayLna", lna->value ());
  m_settings->setValue ("NBM/Sdr/SdrplayGr", gr->value ());
  m_settings->setValue ("NBM/Sdr/SdrplayAgc", agc->isChecked ());
  m_settings->setValue ("NBM/Sdr/Ch2Enabled", ch2->isChecked ());
  m_settings->setValue ("NBM/Sdr/Ch2DialHz", ch2f->value () * 1e6);
  m_settings->setValue ("NBM/Sdr/Ch2Mode", ch2m->currentText ());
  if (enabled->isChecked () && !m_config.rig_name ().isEmpty () && m_config.rig_name () != "None")
    {
      nbmDualSameFreqPopup ();   // popup 7: SDR e radio insieme sulla stessa frequenza?
      return;
    }
  m_settings->setValue ("NBM/Sdr/SameFreq", false);
  nbmApplySdrConfig (true);
}

// D5: una pillola FSK441/JTMS/ISCAT/JT6M porta la radio in MSK144 e il display MS nel modo MSHV
void MainWindow::nbmSelectMsMode (QString const& mode)
{
  LOG_INFO ("Modo MS " << mode << " dalla fascia dei modi");
  if (!ui->actionMSK144->isChecked ()) ui->actionMSK144->trigger ();
  nbmShowMsDisplaySoon ();
  QTimer::singleShot (0, this, [this, mode] {
      if (m_nbmPing)
        if (auto * b = m_nbmPing->findChild<QPushButton *> ("nbmPingMode_" + mode)) b->click ();
      nbmSyncMsPills ();
    });
}

// IC8TEM-Claude (11/12, voce 178, proposta 8, IC8TEM: «1st/2nd fissati per tutto lo sked; fine sked a tempo»)
void MainWindow::nbmFsk441Sked (bool on, int minutes, QString const& why)
{
  if (on)
    {
      m_nbmSked.start (ui->txFirstCheckBox->isChecked (), QDateTime::currentMSecsSinceEpoch (), minutes);
      if (!m_nbmSkedTimer)
        {
          m_nbmSkedTimer = new QTimer {this};
          m_nbmSkedTimer->setInterval (10000);
          connect (m_nbmSkedTimer, &QTimer::timeout, this, [this] {nbmFsk441SkedTick ();});
        }
      m_nbmSkedTimer->start ();
      LOG_INFO ("Sked " << (m_hisCall.isEmpty () ? QStringLiteral ("(DX non scritto)") : m_hisCall) << ": TX "
                << (m_nbmSked.txFirst () ? "1st" : "2nd") << " fisso, fine fra " << m_nbmSked.minutes () << " min · " << why);
    }
  else if (m_nbmSked.active ())
    {
      m_nbmSked.stop ();
      if (m_nbmSkedTimer) m_nbmSkedTimer->stop ();
      LOG_INFO ("Sked finito · " << why);
    }
  if (m_nbmPing) m_nbmPing->setSked (m_nbmSked.active (), m_nbmSked.minutes (),
                                     m_nbmSked.minutesLeft (QDateTime::currentMSecsSinceEpoch ()));
}

void MainWindow::nbmFsk441SkedTick ()
{
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  if (!m_nbmSked.active ()) {if (m_nbmSkedTimer) m_nbmSkedTimer->stop (); return;}
  // revisione: il pulsante Sked c'e' solo in FSK441; fuori (FT8, display in MSK144...) lo sked si chiude, senza toccare la TX
  if (m_mode != "MSK144" || !m_nbmPing || m_nbmPing->msMode () != "FSK441")
    {
      nbmFsk441Sked (false, 0, QStringLiteral ("uscito da FSK441 (%1 %2)").arg (m_mode, m_nbmPing ? m_nbmPing->msMode () : QString {}));
      return;
    }
  if (m_nbmSked.expired (now))
    {
      LOG_INFO ("Sked con " << (m_hisCall.isEmpty () ? QStringLiteral ("?") : m_hisCall) << ": " << m_nbmSked.minutes ()
                << " min passati, TX spenta");
      if (m_auto) auto_tx_mode (false);
      showStatusMessage (tr ("Sked ended after %1 min: Tx disabled").arg (m_nbmSked.minutes ()));
      nbmFsk441Sked (false, 0, QStringLiteral ("tempo scaduto"));
      return;
    }
  if (m_nbmPing) m_nbmPing->setSked (true, m_nbmSked.minutes (), m_nbmSked.minutesLeft (now));
}

void MainWindow::nbmSyncMsPills ()
{
  QString const ms = (m_mode == "MSK144" && m_nbmPing) ? m_nbmPing->msMode () : QString {};
  for (auto it = m_nbmMsPills.begin (); it != m_nbmMsPills.end (); ++it)
    it.value ()->setChecked (!ms.isEmpty () && ms.startsWith (it.key ()));
  // la pillola MSK144 resta accesa solo se il modo MS e' davvero MSK144
  if (m_nbmBars)
    for (auto * b : m_nbmBars->findChildren<QPushButton *> ())
      if (b->text () == "MSK144" && b->isCheckable ())
        b->setChecked (m_mode == "MSK144" && (ms.isEmpty () || ms == "MSK144"));
}

// IC8TEM-Claude (11/12, voce 178, proposta 15, IC8TEM: «tolleranza DF massima di serie»): il decoder FSK441 cerca a DF ±400 Hz attorno ai quattro toni
// (voce 110, SetDfSdb); il waterfall mostrava la finestra F Tol di MSK144 (la radio resta in MSK144: il controllo su
// m_mode == "FSK441" del plotter non scattava mai). Ora mostra quella vera del decoder
void MainWindow::nbmFsk441MsWindow ()
{
  if (!m_wideGraph) return;
  bool const fsk = m_mode == "MSK144" && m_nbmPing && m_nbmPing->msMode () == "FSK441";
  auto const w = nbm::fsk441rx::dfWindow (nbm::fsk441rx::kDfTolMax);
  if (fsk) m_wideGraph->setNbmMsWindow (w.lowHz, w.highHz, tr ("FSK441 DF ±%1 Hz").arg (nbm::fsk441rx::kDfTolMax));
  else m_wideGraph->setNbmMsWindow (0, 0, {});
}

// venerdi' 4/12: doppio ascolto. Il secondo canale dell'SDR (es. FSK441 a 144,370 mentre la radio e'
// su MSK144 a 144,360) si accumula per periodi e va al decoder di MSHV; le decodifiche entrano in
// Attivita' di banda e in ALL.TXT con il loro modo e la loro frequenza, senza comandare la TX.
void MainWindow::nbmSecondChannel (QVector<short> const& x, qint64 utcMs)
{
  bool const same = m_settings->value ("NBM/Sdr/SameFreq", false).toBool ();
  if (same && m_mode != "MSK144" && m_mode != "FT8" && m_mode != "FT4") return;   // popup 7: modi gestiti
  QString const mode = same ? m_mode : m_settings->value ("NBM/Sdr/Ch2Mode", "FSK441").toString ();
  double const trs = same ? m_TRperiod : (m_mode == "MSK144" || m_mode == "FT8" || m_mode == "FT4") && m_TRperiod >= 15 ? m_TRperiod : 30.0;
  qint64 const per = qint64 (trs * 1000);
  qint64 const idx = utcMs / per;
  if (m_nbmCh2Period >= 0 && idx != m_nbmCh2Period && m_nbmCh2Buf.size () >= 12000)
    {
      if (!m_nbmMshv2)
        {
          m_nbmMshv2 = new nbm::MshvEngine {this};
          m_nbmMshv2->setAllowMsk144 (true);
          connect (m_nbmMshv2.data (), &nbm::MshvEngine::decoded, this,
                   [this] (QString const& utc, double t, int, int db, int df, QString const& msg, bool) {
              if (msg.trimmed ().isEmpty ()) return;
              bool const same = m_settings->value ("NBM/Sdr/SameFreq", false).toBool ();
              if (same)
                {
                  // popup 7: gia' decodificata dalla radio = S+R (resta la riga della radio), altrimenti riga "S"
                  qint64 const seen = m_nbmRadioMsgs.value (msg.trimmed (), 0);
                  if (seen && QDateTime::currentMSecsSinceEpoch () - seen < 2 * 60000)
                    {
                      ++m_nbmSrBoth;
                      LOG_INFO ("Doppio ascolto SDR + radio: S+R " << msg.trimmed () << " (S+R " << m_nbmSrBoth << ", solo S " << m_nbmSrSdrOnly << ")");
                      return;
                    }
                  ++m_nbmSrSdrOnly;
                }
              auto const line = QString::asprintf ("%06d%4d%5.1f%5d &  ", utc.left (6).toInt (), qBound (-99, db, 999), t, df)
                + msg.trimmed ().left (37).leftJustified (37) + (same ? " S" : "");
              m_nbmFastModeLabel = m_nbmMshv2->mode ();
              m_nbmFastFreqOverride = same ? Frequency (0)
                : Frequency (m_settings->value ("NBM/Sdr/Ch2DialHz", 144370000.0).toDouble ());
              m_nbmSecondChannelLine = true;
              if (m_nbmPing2)
                {
                  nbm::PingDecode d;
                  d.utc = utc;
                  d.t = t;
                  d.snr = db;
                  d.df = df;
                  d.message = msg;
                  m_nbmPing2->addDecode (d);
                }
              LOG_INFO ("Doppio ascolto, " << m_nbmFastModeLabel << " " << m_nbmFastFreqOverride << " Hz: " << line);
              nbmFastDecodeLine (line);
              m_nbmSecondChannelLine = false;
              m_nbmFastFreqOverride = 0;
              m_nbmFastModeLabel.clear ();
            });
        }
      if (m_nbmMshv2->mode () != mode.toUpper ()) m_nbmMshv2->setMode (mode);
      auto const utc = QDateTime::fromMSecsSinceEpoch (m_nbmCh2Period * per, Qt::UTC).toString ("hhmmss");
      LOG_INFO ("Doppio ascolto: periodo " << utc << ", " << m_nbmCh2Buf.size () << " campioni a 12 kHz al decoder " << mode);
      // 6/12: filtro a priori dai 50 MHz in su con la frequenza del secondo canale (come le sue righe in nbmFastDecodeLine)
      m_nbmMshv2->setApDialHz (m_settings->value ("NBM/Sdr/SameFreq", false).toBool () ? qint64 (m_operatingFrequency.rx ())
                               : qint64 (m_settings->value ("NBM/Sdr/Ch2DialHz", 144370000.0).toDouble ()));
      m_nbmMshv2->decodePeriod (m_nbmCh2Buf.constData (), m_nbmCh2Buf.size (), utc);
      m_nbmCh2Buf.clear ();
    }
  else if (idx != m_nbmCh2Period)
    m_nbmCh2Buf.clear ();
  m_nbmCh2Period = idx;
  m_nbmCh2Buf += x;
  int const cap = int (trs * 12000);
  if (m_nbmCh2Buf.size () > cap) m_nbmCh2Buf.remove (0, m_nbmCh2Buf.size () - cap);
  // secondo display MS (ven 4/12: "due display MS"), con i ping cliccabili del secondo canale
  if (!m_nbmPing2 && !same && m_settings->value ("NBM/Sdr/Ch2Display", true).toBool ())
    {
      m_nbmPing2 = new nbm::PingDisplay {this};
      m_nbmPing2->setMode ("MSK144");
      m_nbmPing2->setWindowTitle (tr ("MS display, second channel: %1 MHz %2")
                                  .arg (m_settings->value ("NBM/Sdr/Ch2DialHz", 144370000.0).toDouble () / 1e6, 0, 'f', 3).arg (mode));
      if (auto * b = m_nbmPing2->findChild<QPushButton *> ("nbmPingMode_" + QString {mode}.replace ("ISCAT-A", "ISCAT").replace ("ISCAT-B", "ISCAT")))
        {
          QSignalBlocker block {m_nbmPing2.data ()};
          b->setChecked (true);
        }
      for (auto * b : m_nbmPing2->findChildren<QPushButton *> ())
        if (b->objectName ().startsWith ("nbmPingMode_")) b->setEnabled (false);   // il modo si sceglie in Sorgente SDR
      connect (m_nbmPing2.data (), &nbm::PingDisplay::pick, this, [this] (double t0, double t1, bool wide) {
          if (m_nbmMshv2 && !m_nbmCh2Buf.isEmpty ())
            m_nbmMshv2->decodePick (m_nbmCh2Buf.constData (), m_nbmCh2Buf.size (), t0, t1, wide,
                                    QDateTime::currentDateTimeUtc ().toString ("hhmmss"));
        });
      auto const g = m_settings->value ("NBM/PingDisplay2Geometry").toByteArray ();
      if (!g.isEmpty ()) m_nbmPing2->restoreGeometry (g);
      m_nbmPing2->show ();
      LOG_INFO ("Doppio ascolto: aperto il display MS del secondo canale");
    }
  if (m_nbmPing2)
    m_nbmPing2->feed (m_nbmCh2Buf.constData (), m_nbmCh2Buf.size (),
                      QDateTime::fromMSecsSinceEpoch (idx * per, Qt::UTC).toString ("hhmmss"), trs);
}

// G4 popup 7: decodifiche della radio annotate per riconoscere le S+R del secondo canale
void MainWindow::nbmNoteRadioDecode (QString const& message)
{
  if (!m_settings->value ("NBM/Sdr/SameFreq", false).toBool ()) return;
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  m_nbmRadioMsgs[message.trimmed ()] = now;
  if (m_nbmRadioMsgs.size () > 2000)
    for (auto it = m_nbmRadioMsgs.begin (); it != m_nbmRadioMsgs.end ();)
      {
        if (now - it.value () > 5 * 60000) it = m_nbmRadioMsgs.erase (it);
        else ++it;
      }
}

// G4 popup 7 del bozzetto: "Doppio ascolto disponibile"
void MainWindow::nbmDualSameFreqPopup ()
{
  QDialog d {this};
  d.setWindowTitle (tr ("Dual listening available"));
  auto * v = new QVBoxLayout {&d};
  auto * head = new QLabel {tr ("🎧 Dual listening available")};
  head->setObjectName ("nbmCardTitle");
  v->addWidget (head);
  QMap<QString, QString> names {{"sdrplay", "SDRplay RSP"}, {"extio", "ExtIO"}, {"tci", "TCI I/Q"}, {"file", tr ("I/Q file")}, {"sdrangel", "SDRangel"},
                                {"rtl_tcp", nbm::rtltcp::sourceLabel (m_settings->value ("NBM/Sdr/Device").toString ())}};   // IC8TEM-Claude (5/12, S4 etichetta)
  auto const backend = m_settings->value ("NBM/Sdr/Backend", "file").toString ();
  QString const rig = (m_config.rig_name ().isEmpty () || m_config.rig_name () == "None") ? tr ("the radio") : m_config.rig_name ();
  v->addWidget (new QLabel {tr ("The profile uses <b>%1</b> and there is also the radio <b>%2</b>.").arg (names.value (backend, backend), rig)});
  auto * q = new QLabel {tr ("Do you want to decode both sources together? The decodes are merged and show S, R or S+R.")};
  q->setWordWrap (true);
  v->addWidget (q);
  auto * cpu = new QLabel {tr ("CPU load about double (Raspberry Pi: not advised in Q65 Deep).")};
  cpu->setWordWrap (true);
  v->addWidget (cpu);
  auto * buttons = new QDialogButtonBox;
  auto * on = buttons->addButton (tr ("Enable dual listening"), QDialogButtonBox::AcceptRole);
  buttons->addButton (tr ("One source only"), QDialogButtonBox::RejectRole);
  on->setDefault (true);
  connect (buttons, &QDialogButtonBox::accepted, &d, &QDialog::accept);
  connect (buttons, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  v->addWidget (buttons);
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_P7_DEMO"))
    QTimer::singleShot (25000, &d, &QDialog::reject);
  bool const yes = d.exec () == QDialog::Accepted;
  m_settings->setValue ("NBM/Sdr/SameFreq", yes);
  LOG_INFO ("Popup 7: doppio ascolto SDR + radio " << (yes ? "attivato" : "una fonte sola"));
  nbmApplySdrConfig (true);
}

// T2: finestra dell'ascolto a banda larga in HF
void MainWindow::nbmWideWatch ()
{
  if (!m_nbmWide)
    {
      m_nbmWide = new nbm::WideWatch {this};
      QList<double> d;
      for (auto const& v : m_settings->value ("NBM/Wide/DialsMHz").toList ()) d << v.toDouble () * 1e6;
      if (d.isEmpty ()) for (double mhz : nbm::WideWatch::defaultDialsMHz ()) d << mhz * 1e6;
      m_nbmWide->setDialsHz (d);
      // IC8TEM-Claude (11/12, voce 13): alla chiusura della finestra, con l'audio dal TCI, il flusso I/Q si chiude
      // (MainWindow::eventFilter)
      m_nbmWide->setProperty ("nbmWideWatch", true);
      m_nbmWide->installEventFilter (this);
      // IC8TEM-Claude (4/12, T2): DXCC mai lavorato, oppure lavorato ma non su questa banda, nel modo della finestra
      m_nbmWide->countryOf = [this] (QString const& call, double rfHz, QString const& mode, QString * band, bool * newDxcc, bool * newBand) {
          if (band) *band = m_config.bands ()->find (Frequency (qRound64 (rfHz)));
          if (call.isEmpty () || call.startsWith ('<')) return QString {};
          auto const looked = m_logBook.countries ()->lookup (call);
          auto const view = m_config.include_WAE_entities () ? AD1CCty::EntityView::WAE : AD1CCty::EntityView::DXCC;
          auto const name = looked.identity (view).name;
          bool callB4 = false, countryB4 = false, gridB4 = false, contB4 = false, cqB4 = false, ituB4 = false;
          m_logBook.match (call, mode, QString {}, looked, callB4, countryB4, gridB4, contB4, cqB4, ituB4);
          bool const anyBand = countryB4;
          bool onBand = anyBand;
          if (anyBand && band && !band->isEmpty ())
            {
              m_logBook.match (call, mode, QString {}, looked, callB4, countryB4, gridB4, contB4, cqB4, ituB4, *band);
              onBand = countryB4;
            }
          if (newDxcc) *newDxcc = !name.isEmpty () && !anyBand;
          if (newBand) *newBand = !name.isEmpty () && anyBand && !onBand;
          return name;
        };
      m_nbmWide->dxSummitEnabled = [this] {return m_settings->value ("NBM/DxSummit/Enabled", false).toBool ();};
      m_nbmWide->setPskReporting (m_settings->value ("NBM/Wide/PskReporter", false).toBool ());
      connect (m_nbmWide.data (), &nbm::WideWatch::pskReportingChanged, this, [this] (bool on) {
          m_settings->setValue ("NBM/Wide/PskReporter", on);
          LOG_INFO ("Ascolto a banda larga: segnalazione a PSK Reporter " << (on ? "attivata" : "spenta")
                    << (on && !m_config.spot_to_psk_reporter () ? " (ma PSK Reporter e' spento nelle Impostazioni)" : ""));
        });
      connect (m_nbmWide.data (), &nbm::WideWatch::dialsChanged, this, [this] (QList<double> d, QString mode) {
          QVariantList mhz;
          for (double hz : d) mhz << hz / 1e6;
          m_settings->setValue ("NBM/Wide/DialsMHz", mhz);
          m_settings->setValue ("NBM/Wide/Mode", mode);
          LOG_INFO ("Ascolto a banda larga: " << d.size () << " frequenze in " << mode);
          nbmApplySdrConfig (true);
        });
      // T2: spot al cluster o a DXSummit solo a mano, sempre con la stessa finestra di conferma delle decodifiche
      // IC8TEM-Claude (4/12, T2): frequenza vera del segnale (dial + audio) e il modo della finestra (prima sempre FT8);
      // se il cluster non e' collegato la finestra lo dice e lo spot parte dopo il login
      connect (m_nbmWide.data (), &nbm::WideWatch::spotRequested, this,
               [this] (double rf, QString call, QString grid, QString mode, int db, bool dxSummit) {
          LOG_INFO ("Ascolto a banda larga: richiesta spot " << (dxSummit ? "DXSummit " : "cluster ") << call.toStdString ()
                    << " " << qint64 (rf) << " Hz " << mode.toStdString ());
          nbmSpotDialog (call, grid, QString::number (db), mode, rf / 1000.0, dxSummit);
        });
      // IC8TEM-Claude (4/12, T2): segnalazione a PSK Reporter delle decodifiche a banda larga, solo con la casella della
      // finestra E l'opzione di PSK Reporter accese; stesse regole di pskPost (locatore o CQ, niente auto-spot)
      connect (m_nbmWide.data (), &nbm::WideWatch::spotted, this,
               [this] (QString utc, double rf, int db, QString message, QString mode) {
          if (!m_nbmWide || !m_nbmWide->pskReporting () || !m_config.spot_to_psk_reporter ()
              || qEnvironmentVariableIsSet ("NBM_TEST_GUI")) return;
          // decodifiche incerte (a priori, '?') come isLowConfidence: non si segnalano
          static QRegularExpression const unsure {"\\?|\\sa[0-9]+$"};
          if (unsure.match (message).hasMatch ()) return;
          QString call, grid;
          nbm::WideWatch::callGridOf (message, call, grid);
          if (call.isEmpty () || Radio::base_callsign (call) == Radio::base_callsign (m_config.my_callsign ())) return;
          if (grid.isEmpty () && !message.startsWith ("CQ ")) return;
          if (rf < 1.8e6 || rf > 30e6 || m_config.bands ()->find (Frequency (qRound64 (rf))).isEmpty ()) return;
          double const period = mode == "FT4" ? 7.5 : mode == "FT2" ? 3.75 : 15.0;
          auto const when = DecodedTime::spotTime (utc.left (6), QDateTime::currentDateTimeUtc (), period);
          if (!when.isValid ()) return;
          m_psk_Reporter.addRemoteStation (call, grid, Frequency (qRound64 (rf)), mode, db, when);
          ++m_nbmWidePsk;
          // nel log verboso solo il conteggio, una riga al minuto (con il segmento intero gli spot sono tanti)
          static qint64 lastLog {0};
          qint64 const now = QDateTime::currentMSecsSinceEpoch ();
          if (now - lastLog >= 60000)
            {
              LOG_INFO ("Banda larga -> PSK Reporter: " << m_nbmWidePsk << " spot");
              m_nbmWidePsk = 0;
              lastLog = now;
            }
        });
      connect (m_nbmWide.data (), &nbm::WideWatch::tuneRequested, this, [this] (double rf, int audio, QString call) {
          LOG_INFO ("Ascolto a banda larga: QSY " << qint64 (rf) << " Hz, " << call);
          if (!m_transmitting) requestNominalFrequencyChange (Frequency (qRound64 (rf)), FrequencyRequestOrigin::User);
          if (audio > 0) ui->RxFreqSpinBox->setValue (audio);
          if (!call.isEmpty ()) ui->dxCallEntry->setText (call);
          activateWindow ();
        });
    }
  m_nbmWide->show ();
  m_nbmWide->raise ();
  if (!m_settings->value ("NBM/Sdr/Backend").isValid ())
    nbmShowError (tr ("HF wide listening"), tr ("Choose the SDR first: File › SDR receive source."));
  nbmApplySdrConfig (true);
  // IC8TEM-Claude (10/12, voce 115): prova a vista del riquadro rosso senza SDR vero, solo con NBM_TEST_GUI.
  // NBM_WIDE_BAND_DEMO = testo del campo Frequenze (letto come fa «Applica», senza salvare ne' toccare l'SDR);
  // SDR finto a 192 kS/s centrato su 14,05 MHz, stesso criterio del canalizzatore; foto della finestra in NBM_WIDE_GRAB
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_WIDE_BAND_DEMO"))
    {
      QList<double> d;
      QList<QStringList> m;
      nbm::wide::parseDials (qEnvironmentVariable ("NBM_WIDE_BAND_DEMO"), d, m);
      m_nbmWide->setDialsHz (d);
      double const fs = 192000.0, c = 14.05e6;
      m_nbmWide->setBandCheck (nbm::wide::outOfBand (d, c, fs), c - fs / 2, c + fs / 2);
      LOG_INFO ("Prova NBM_WIDE_BAND_DEMO: " << d.size () << " canali, avviso: «"
                << m_nbmWide->bandWarning ().toStdString () << "»");
      if (qEnvironmentVariableIsSet ("NBM_WIDE_GRAB"))
        QTimer::singleShot (1500, this, [this] {
            if (m_nbmWide) m_nbmWide->grab ().save (qEnvironmentVariable ("NBM_WIDE_GRAB"));
          });
    }
}

void MainWindow::nbmDecodeStatsLine (DecodedText const& d)
{
  auto const key = d.string ().left (6).trimmed ();
  if (key != m_nbmStatKey)
    {
      m_nbmStatKey = key;
      m_nbmStatN = 0;
      m_nbmStatShown = 0;
      m_nbmStatDtSum = 0.;
    }
  ++m_nbmStatN;
  m_nbmStatDtSum += d.dt ();
  {
    auto const full = d.string ();
    LOG_INFO ("RX " << m_mode.toStdString () << ": " << full.left (full.indexOf (QChar::Nbsp) < 0 ? full.size () : full.indexOf (QChar::Nbsp)).trimmed ().toStdString ());
    if (m_nbmJtdx && m_nbmJtdx->running ()) m_nbmJtdx->addNbm (key, full);
    if (m_nbmMshvCmp && m_nbmMshvCmp->running ()) m_nbmMshvCmp->addNbm (key, full);   // O9
  }
  // N8: avviso tropo/Es dalle decodifiche ricevute (solo FT8/FT4, solo le bande con soglia)
  if ((m_mode == "FT8" || m_mode == "FT4") && !m_diskData)
    {
      QString deCall, deGrid;
      d.deCallAndGrid (deCall, deGrid);
      if (!deCall.isEmpty () && deGrid.contains (Radio::decoded_grid_pattern ()))
        nbmTropoObserve (deCall, deGrid, nominalRxBand (), d.snr ());
    }
  // per il registro: quante decodifiche da ciascun sistema
  auto const t = d.string ();
  static QRegularExpression const apRe {R"(\sa(\d)\s*$)"};
  auto const ap = apRe.match (t.left (t.indexOf (QChar::Nbsp) < 0 ? t.size () : t.indexOf (QChar::Nbsp)).trimmed ());
  if (ap.hasMatch ()) m_nbmStatBy[QStringLiteral ("AP a%1").arg (ap.captured (1))]++;
  else m_nbmStatBy[QStringLiteral ("normali")]++;
  if (d.isLowConfidence ()) m_nbmStatBy[QStringLiteral ("bassa fiducia (?)")]++;
  if (t.contains (QStringLiteral (" d "))) m_nbmStatBy[QStringLiteral ("drift (d)")]++;
}

void MainWindow::nbmDecodeStatsDone ()
{
  // IC8TEM-Claude (6/12, IC8TEM: «benchmark ... data e ora del periodo, banda, modo, decodifiche totali, delle
  // tre passate di wsjtx 3.3.0 b8, da sd decoder, da ldpc»): una riga a periodo FT8 nel CSV e nel registro
  if (!m_diskData)
    nbm::decoderBench::record (m_config.temp_dir ().absolutePath (), m_config.writeable_data_dir ().absolutePath (),
                               m_mode, nominalRxBand (), double (m_operatingFrequency.rx ()) / 1.e6, m_hsymStop);
  if (!m_nbmStatLabel || m_diskData) return;
  {
    // registro dettagliato (30/11): decodifiche per sistema, CPU e RAM del programma e del decoder
    static double lastGui = -1, lastDec = -1;
    static qint64 lastMs = 0;
    nbm::ProcStat gui, dec;
    nbm::processStat (0, gui);
    QString decName {NBM_DECODER_EXE};
#ifdef Q_OS_WIN
    decName += ".exe";
#endif
    static qint64 decPid = 0;
    if (!decPid || !nbm::processStat (decPid, dec)) {decPid = nbm::childProcessNamed (decName); nbm::processStat (decPid, dec);}
    qint64 const now = QDateTime::currentMSecsSinceEpoch ();
    double const wall = lastMs ? (now - lastMs) / 1000. : 0.;
    QStringList by;
    for (auto it = m_nbmStatBy.cbegin (); it != m_nbmStatBy.cend (); ++it) by << QStringLiteral ("%1 %2").arg (it.key ()).arg (it.value ());
    LOG_INFO ("DECODIFICA " << m_mode.toStdString () << ": " << m_nbmStatN << " righe (" << by.join (", ").toStdString () << ")"
              << " · programma " << gui.ramKb / 1024 << " MB, CPU " << (lastGui >= 0 && wall > 0 ? 100. * (gui.cpuSeconds - lastGui) / wall : 0.)
              << "% · decoder " << dec.ramKb / 1024 << " MB, CPU " << (lastDec >= 0 && wall > 0 ? 100. * (dec.cpuSeconds - lastDec) / wall : 0.)
              << "% (su " << wall << " s, " << QThread::idealThreadCount () << " thread)");
    lastGui = gui.cpuSeconds;
    lastDec = dec.cpuSeconds;
    lastMs = now;
    m_nbmStatBy.clear ();
  }
  if (m_nbmJtdx && m_nbmJtdx->running ())
    {
      auto const period = m_nbmStatKey;
      QTimer::singleShot (6000, this, [this, period] {if (m_nbmJtdx) m_nbmJtdx->comparePeriod (period);});
    }
  if (m_nbmMshvCmp && m_nbmMshvCmp->running ())
    {
      auto const period = m_nbmStatKey;
      QTimer::singleShot (6000, this, [this, period] {if (m_nbmMshvCmp) m_nbmMshvCmp->comparePeriod (period);});
    }
  double const trp = m_TRperiod > 0 ? m_TRperiod : 15.;
  qint64 const perMs = qint64 (trp * 1000);
  qint64 into = nbm::clockfix::nowMs () % perMs;
  // consegna: secondi dopo la fine del periodo decodificato (negativa per le decodifiche anticipate)
  double delay = into / 1000.;
  if (delay > trp / 2) delay -= trp;
  m_nbmStatDelaySum += delay;
  ++m_nbmStatDelayN;
  if (m_nbmStatDelayN > 20) {m_nbmStatDelaySum *= 20. / m_nbmStatDelayN; m_nbmStatDelayN = 20;}
  auto const avg = m_nbmStatDelaySum / m_nbmStatDelayN;
  auto const dt = m_nbmStatN ? m_nbmStatDtSum / m_nbmStatN : 0.;
  // IC8TEM-Claude (7/12): DT medio FT8 smorzato sui periodi, per pesare i candidati come il DT center di JTDX
  if (m_mode == "FT8" && m_nbmStatN >= 3) m_nbmDtCenter = 0.7 * m_nbmDtCenter + 0.3 * dt;
  // IC8TEM-Claude (9/12, voce 2): DT medio per l'avviso dell'orologio, solo FT8/FT4 (negli altri modi il DT
  // non dice l'ora: MSK144 e i modi MS lo danno dal ping); al cambio di modo si ricomincia
  if (m_mode != m_nbmDtTrackMode) {m_nbmDtTrack.clear (); m_nbmDtTrackMode = m_mode;}
  if ((m_mode == "FT8" || m_mode == "FT4") && !m_transmitting) m_nbmDtTrack.addPeriod (dt, m_nbmStatN);
  nbmClockFixRefresh ();
  // tutte le decodifiche del periodo, comprese quelle filtrate o nascoste (richiesta del 30/11)
  QString const count = m_nbmStatShown < m_nbmStatN
    ? tr ("%1 decodes (%2 shown)").arg (m_nbmStatN).arg (m_nbmStatShown)
    : tr ("%1 decodes").arg (m_nbmStatN);
  // #3: rapporto su due righe (conteggio+DT sopra, consegne sotto) per poter stringere la finestra
  m_nbmStatLabel->setText (tr ("%1 · avg DT %4 s\ndelivered %2 s (avg %3 s)")
                           .arg (count)
                           .arg (delay >= 0 ? "+" + QString::number (delay, 'f', 1) : QString::number (delay, 'f', 1))
                           .arg (QString::number (avg, 'f', 1))
                           .arg (dt >= 0 ? "+" + QString::number (dt, 'f', 2) : QString::number (dt, 'f', 2)));
}

// IC8TEM-Claude (9/12, COMMIT-MANCANTI voce 2): avviso dell'orologio nella testata di Attivita' di banda.
// Misure: scarto NTP (barra di stato) e DT medio delle decodifiche FT8/FT4; regole in widgets/NbmClockFix.hpp.
void MainWindow::nbmClockFixRefresh ()
{
  if (!m_nbmClockBox || !m_nbmClockText) return;
  namespace cf = nbm::clockfix;
  cf::Measures m;
  if (m_nbmNtp && m_nbmNtp->valid ())
    {
      m.ntpValid = true;
      m.ntpOffset = m_nbmNtp->offsetSeconds ();
      m.ntpDelay = m_nbmNtp->delaySeconds ();
    }
  // prove a vista senza toccare l'orologio di Windows: NBM_TEST_GUI=1 NBM_TEST_CLOCK_NTP=0.72 finge lo scarto NTP
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_TEST_CLOCK_NTP"))
    {
      m.ntpValid = true;
      m.ntpOffset = qEnvironmentVariable ("NBM_TEST_CLOCK_NTP").toDouble ();
      m.ntpDelay = 0.03;
    }
  bool const dtMode = m_mode == "FT8" || m_mode == "FT4";
  m.dtReady = dtMode && m_nbmDtTrack.ready ();
  m.dtMedian = m_nbmDtTrack.median ();
  m.correction = cf::correctionSeconds ();
  auto const a = cf::advise (m);
  m_nbmClockSuggest = a.suggested;
  auto sec = [] (double s) {return (s >= 0 ? QStringLiteral ("+") : QString {}) + QString::number (s, 'f', 2);};
  bool const autoFix = m_settings->value ("NBM/ClockFixAuto", false).toBool ();
  if (a.warn && a.canFix && autoFix)
    {
      nbmClockFixApply (a.suggested, a.source == cf::Source::Ntp ? QStringLiteral ("automatica da NTP")
                                                                  : QStringLiteral ("automatica dal DT medio"));
      return;
    }
  bool const hidden = a.warn && qAbs (a.suggested - m_nbmClockHidden) < 0.2;
  QString const src = a.source == cf::Source::Ntp ? QStringLiteral ("NTP") : tr ("avg DT");
  QString tip = tr ("PC clock offset from the NTP server: %1 · average DT of the last %2 FT8/FT4 periods: %3 · correction in use: %4 s")
    .arg (m.ntpValid ? sec (m.ntpOffset) + " s" : tr ("not measured"))
    .arg (m_nbmDtTrack.periods ())
    .arg (m.dtReady ? sec (m.dtMedian) + " s" : tr ("not enough decodes"))
    .arg (sec (m.correction));
  tip += "\n" + tr ("The correction shifts only the periods of NBMODES (receive, transmit, UTC time of the decodes); "
                    "the Windows clock is not changed. Better still: keep Windows synchronized (e.g. Meinberg NTP). "
                    "Right click: correct automatically.");
  QString css;
  if (a.warn && !hidden)
    {
      m_nbmClockText->setText (a.error >= 0 ? tr ("⚠ Clock ahead %1 s (%2)").arg (QString::number (a.error, 'f', 2), src)
                                            : tr ("⚠ Clock behind %1 s (%2)").arg (QString::number (-a.error, 'f', 2), src));
      m_nbmClockFixBtn->setText (tr ("Correct %1 s").arg (sec (a.suggested)));
      m_nbmClockFixBtn->setToolTip (tr ("NBMODES uses PC time %1 s from now on").arg (sec (-a.suggested)));
      m_nbmClockFixBtn->setVisible (a.canFix);
      m_nbmClockHideBtn->setVisible (true);
      css = QStringLiteral ("QFrame#nbmClockWarn {background: #c0392b; border-radius: 4px;}"
                            "QFrame#nbmClockWarn QLabel {color: white; font-weight: 700;}"
                            "QFrame#nbmClockWarn QToolButton {color: #1d1d1d; background: #ffd76a; border: none; border-radius: 3px; padding: 0 6px; font-weight: 700;}"
                            "QFrame#nbmClockWarn QToolButton#nbmClockHide {background: transparent; color: white;}");
    }
  else if (m.correction != 0.)
    {
      m_nbmClockText->setText (tr ("⏱ corrected %1 s").arg (sec (m.correction)));
      m_nbmClockFixBtn->setVisible (false);
      m_nbmClockHideBtn->setVisible (false);
      css = QStringLiteral ("QFrame#nbmClockWarn {background: transparent; border: 1px solid #6b8a6b; border-radius: 4px;}"
                            "QFrame#nbmClockWarn QToolButton {background: transparent; border: 1px solid #6b8a6b; border-radius: 3px; padding: 0 6px;}");
    }
  else
    {
      if (m_nbmClockBox->isVisible ()) m_nbmClockBox->hide ();
      return;
    }
  m_nbmClockUndoBtn->setVisible (m.correction != 0.);
  if (m_nbmClockBox->styleSheet () != css) m_nbmClockBox->setStyleSheet (css);
  m_nbmClockBox->setToolTip (tip);
  m_nbmClockText->setToolTip (tip);
  if (!m_nbmClockBox->isVisible ()) m_nbmClockBox->show ();
}

void MainWindow::nbmClockFixApply (double seconds, QString const& why)
{
  namespace cf = nbm::clockfix;
  double const before = cf::correctionSeconds ();
  cf::setCorrectionSeconds (seconds);
  double const after = cf::correctionSeconds ();
  if (after != before)
    {
      // le decodifiche gia' viste erano misurate con l'ora di prima: DT da rifare, DT center spostato della differenza
      m_nbmDtTrack.clear ();
      m_nbmDtCenter -= after - before;
      LOG_INFO ("OROLOGIO: correzione " << before << " -> " << after << " s (" << why.toStdString () << ")"
                << (m_nbmNtp && m_nbmNtp->valid () ? QStringLiteral (", NTP %1 s").arg (m_nbmNtp->offsetSeconds (), 0, 'f', 3).toStdString () : std::string {}));
      statusBar ()->showMessage (after != 0. ? tr ("Clock correction %1 s: NBMODES now uses PC time %2 s").arg (after, 0, 'f', 2).arg (-after, 0, 'f', 2)
                                             : tr ("Clock correction removed: NBMODES uses the PC time as it is"), 5000);
    }
  m_nbmClockHidden = 1e9;
  nbmClockFixRefresh ();
}

// ---- #1 FT8 Activity: tabellone QSO x moltiplicatori (1 punto a QSO, punteggio = QSO x mult) ----
void MainWindow::nbmActivityRefresh ()
{
  if (!m_nbmActScore) return;
  int const m = m_nbmActMults.size ();
  m_nbmActScore->setText (tr ("QSO %1 · Mult %2 · Score %3").arg (m_nbmActQso).arg (m).arg (m_nbmActQso * m));
  if (m_nbmActList)
    {
      QStringList mm (m_nbmActMults.cbegin (), m_nbmActMults.cend ());
      mm.sort ();
      m_nbmActList->setText (mm.isEmpty () ? tr ("Multipliers: —") : tr ("Multipliers: %1").arg (mm.join (' ')));
    }
}

// IC8TEM-Claude (4/12, JTDX-2): QSO loggato -> via dai Ricercati il suo nominativo, la sua entità
// DXCC (stesso nome di classifyDecode) e il suo locatore. I prefissi con * e le DXpedition restano.
void MainWindow::nbmWantedQsoLogged (QString const& call, QString const& grid)
{
  if (nbm::wantedList ().entries.isEmpty () || call.trimmed ().isEmpty ()) return;
  if (!m_settings->value ("NBM/WantedClearAtLog", true).toBool ()) return;
  auto const entity = m_logBook.countries ()->lookup (call).dxcc.name;
  QStringList removed;
  if (!nbm::wantedList ().removeLogged (call, Radio::base_callsign (call), entity, grid, &removed)) return;
  m_settings->setValue ("NBM/Wanted", nbm::wantedList ().entries);
  LOG_INFO ("Ricercati: tolto " << removed.join (", ").toStdString () << " dopo il QSO con "
            << call.toStdString () << " (" << nbm::wantedList ().entries.size () << " voci rimaste)");
  statusBar ()->showMessage (tr ("Removed from the Wanted list: %1").arg (removed.join (", ")), 3000);
}

void MainWindow::nbmActivityLogged (QString const& grid)
{
  if (!m_nbmActActive) return;   // #19: conta solo quando l'Attivita' FT8 e' accesa dal menu
  ++m_nbmActQso;
  auto const g = grid.trimmed ().toUpper ();
  // moltiplicatore = quadrato a 4 (JN70, JM67...); i QSO senza locatore valido contano come QSO ma non come mult
  if (g.size () >= 4 && g[0] >= 'A' && g[0] <= 'R' && g[1] >= 'A' && g[1] <= 'R' && g[2].isDigit () && g[3].isDigit ())
    m_nbmActMults.insert (g.left (4));
  nbmActivityRefresh ();
}

void MainWindow::nbmActivityReset ()
{
  m_nbmActQso = 0;
  m_nbmActMults.clear ();
  nbmActivityRefresh ();
  LOG_INFO ("FT8 Activity: tabellone azzerato");
}

void MainWindow::nbmActivityFiltersOff ()   // #2
{
  if (m_nbmHideNonLotw && m_nbmHideNonLotw->isChecked ()) m_nbmHideNonLotw->setChecked (false);
  // IC8TEM-Claude (4/12): durante l'attivita' gli scambi di contest devono vedersi
  if (m_nbmHideContest && m_nbmHideContest->isChecked ()) m_nbmHideContest->setChecked (false);
  if (ui->actionHideB4->isChecked ()) ui->actionHideB4->trigger ();
  m_nbmFilter.enabled = false;
  m_settings->setValue ("NBM/Filter/On", false);
  if (m_nbmFilterBox) {QSignalBlocker b {m_nbmFilterBox}; m_nbmFilterBox->setChecked (false);}
  LOG_INFO ("FT8 Activity: filtri disattivati (solo LoTW, Filtri, Nascondi gia' lavorati)");
  showStatusMessage (tr ("Filters off: every station shows"));
}

// ---- Opzioni FT8 Activity (richiesta IC8TEM 3/12): orari di inizio/fine, modi per regolamento, auto-stop ----
// IC8TEM-Claude (8/12, IC8TEM: «nelle opzioni della ft8 activity inserisci la scelta del giorno e la scelta dell'orario. in un
// testo fisso consiglia sempre il mercoledì dalle 17.00 alle 21.00 utc, ma permetti anche altre scelte. ovviamente parti di
// default con il giorno mercoledì e gli orari 17.00-21.00 utc»): giorno e orario in UTC (chiavi nuove NBM/Activity/Day,
// StartUtc, EndUtc; le vecchie Start/End erano in ora locale)
int MainWindow::nbmActivityDay () const
{
  int const d = m_settings->value ("NBM/Activity/Day", 3).toInt ();
  return d >= 1 && d <= 7 ? d : 3;
}

bool MainWindow::nbmActivityWindowUtc (QDateTime * from, QDateTime * to, QDate day) const
{
  auto const start = QTime::fromString (m_settings->value ("NBM/Activity/StartUtc", "17:00").toString (), "HH:mm");
  auto const end = QTime::fromString (m_settings->value ("NBM/Activity/EndUtc", "21:00").toString (), "HH:mm");
  if (!start.isValid () || !end.isValid ()) return false;
  QDateTime const f {day, start, Qt::UTC};
  QDateTime const t {start < end ? day : day.addDays (1), end, Qt::UTC};   // fine dopo mezzanotte: il giorno dopo
  if (from) *from = f;
  if (to) *to = t;
  return true;
}

void MainWindow::nbmActivityOptions ()
{
  QDialog dlg {this};
  dlg.setWindowTitle (tr ("FT8 Activity options"));
  auto * form = new QFormLayout {&dlg};
  auto * advice = new QLabel {tr ("Recommended: Wednesday, 17:00–21:00 UTC (the FT8 Activity evening). "
                                  "Other days and times are allowed."), &dlg};
  advice->setWordWrap (true);
  {QFont f = advice->font (); f.setBold (true); advice->setFont (f);}
  form->addRow (advice);
  auto * day = new QComboBox {&dlg};
  for (int d = 1; d <= 7; ++d) day->addItem (QLocale {}.dayName (d), d);
  day->setCurrentIndex (nbmActivityDay () - 1);
  form->addRow (tr ("Day"), day);
  auto * start = new QTimeEdit {QTime::fromString (m_settings->value ("NBM/Activity/StartUtc", "17:00").toString (), "HH:mm"), &dlg};
  start->setDisplayFormat ("HH:mm");
  auto * end = new QTimeEdit {QTime::fromString (m_settings->value ("NBM/Activity/EndUtc", "21:00").toString (), "HH:mm"), &dlg};
  end->setDisplayFormat ("HH:mm");
  form->addRow (tr ("Start (UTC)"), start);
  form->addRow (tr ("End (UTC)"), end);
  auto * reset = new QPushButton {tr ("Recommended: Wednesday 17:00–21:00 UTC"), &dlg};
  connect (reset, &QPushButton::clicked, &dlg, [day, start, end] {
      day->setCurrentIndex (2);
      start->setTime (QTime {17, 0});
      end->setTime (QTime {21, 0});
    });
  form->addRow (reset);
  auto * confine = new QCheckBox {tr ("Stop FT8 Activity by itself at the end time"), &dlg};
  confine->setChecked (m_settings->value ("NBM/Activity/Confine", false).toBool ());
  form->addRow (confine);
  auto * info = new QLabel {tr ("Band rules: FT8/FT4 on 144 and 432 MHz; free mode on 1296 MHz.\n"
                                "At the end time (or when you close the program) you are asked whether you want the ADIF "
                                "extract of the log to send: you choose where to save it and it opens."), &dlg};
  info->setWordWrap (true);
  form->addRow (info);
  auto * bb = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg};
  form->addRow (bb);
  connect (bb, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
  connect (bb, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
  if (dlg.exec () != QDialog::Accepted) return;
  m_settings->setValue ("NBM/Activity/Day", day->currentData ().toInt ());
  m_settings->setValue ("NBM/Activity/StartUtc", start->time ().toString ("HH:mm"));
  m_settings->setValue ("NBM/Activity/EndUtc", end->time ().toString ("HH:mm"));
  m_settings->setValue ("NBM/Activity/Confine", confine->isChecked ());
  LOG_INFO ("FT8 Activity: giorno " << day->currentData ().toInt () << ", " << start->time ().toString ("HH:mm").toStdString ()
            << "-" << end->time ().toString ("HH:mm").toStdString () << " UTC, stop a fine orario " << confine->isChecked ());
  nbmActivityCheckWindow ();
}

// FT8 Activity a fine orario (UTC, giorno delle Opzioni), una volta per serata: chiede se si vuole l'estratto ADIF da inviare
// (dove salvarlo, poi si apre). Con «Stop a fine orario» ferma anche tabellone e comportamento (1 slot).
void MainWindow::nbmActivityCheckWindow ()
{
  bool const scoreboardOn = m_nbmActActive;
  bool const behaviourOn = m_nbmFt8Activity && m_nbmFt8Activity->isChecked ();
  if (!scoreboardOn && !behaviourOn) return;
  auto const now = nbmFt8ActivityNow ();   // voce 112: in --test-mode si puo' fingere (NBM_FT8ACT_NOW)
  QDateTime from, to;
  // la serata di oggi, o quella di ieri se finisce dopo mezzanotte
  QDate day = now.date ();
  if (!nbmActivityWindowUtc (&from, &to, day)) return;
  if (now < from)
    {
      QDateTime f2, t2;
      if (nbmActivityWindowUtc (&f2, &t2, day.addDays (-1)) && t2.date () == day && now >= f2) {day = day.addDays (-1); from = f2; to = t2;}
    }
  if (day.dayOfWeek () != nbmActivityDay () || now < to) return;
  if (now > to.addSecs (6 * 3600)) return;   // molto dopo la fine (programma aperto il giorno dopo): niente popup
  auto const key = day.toString (Qt::ISODate);
  bool const confine = m_settings->value ("NBM/Activity/Confine", false).toBool ();
  if (m_settings->value ("NBM/Activity/AskedFor").toString () == key)
    {
      // IC8TEM-Claude (10/12, voce 112): serata gia' chiusa (programma riaperto dopo la fine, l'auto-mercoledi' lo
      // aveva riacceso): con «Stop a fine orario» si spegne di nuovo, senza ripetere la domanda. Se l'ha riaccesa
      // l'operatore a mano, resta accesa.
      if (confine && behaviourOn && m_nbmFt8ActivityByAuto)
        {
          nbmFt8ActivityOffForEvening (day);
          LOG_INFO ("FT8 Activity: serata gia' chiusa, riaccesa dall'avvio e spenta di nuovo");
        }
      return;
    }
  m_settings->setValue ("NBM/Activity/AskedFor", key);
  int const mult = m_nbmActMults.size ();
  QString const summary = tr ("FT8 Activity ended (%1–%2 UTC). Session: QSO %3 · Mult %4 · Score %5.")
    .arg (from.toString ("HH:mm"), to.toString ("HH:mm")).arg (m_nbmActQso).arg (mult).arg (m_nbmActQso * mult);
  if (confine)
    {
      // IC8TEM-Claude (6/12): si spegne per questa serata SENZA salvare, cosi' la prossima riparte da sola.
      // 10/12 voce 112: tutto in nbmFt8ActivityOffForEvening (prima un setChecked(false) sparso, senza segnali,
      // e l'auto-mercoledi' lo avrebbe riacceso al minuto dopo)
      nbmFt8ActivityOffForEvening (day);
      LOG_INFO ("FT8 Activity: fine orario, attivita' fermata");
    }
  LOG_INFO ("FT8 Activity: fine orario, domanda per l'estratto ADIF");
  // IC8TEM-Claude (8/12, IC8TEM: «se invece l'utente non chiude il programma, alla scadenza del tempo emetti un popup: vuoi
  // l'estratto adif del log da inviare? così gli chiedi dove salvarlo e lo apri»)
  QTimer::singleShot (0, this, [this, summary] {
      auto const r = QMessageBox::question (this, tr ("FT8 Activity ended"),
                                            summary + "\n\n" + tr ("Do you want the ADIF extract of the log to send?"),
                                            QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
      if (r == QMessageBox::Yes) nbmActivityExportExtract ();
    });
}

// IC8TEM-Claude (7/12, voce 16; 8/12 orario UTC): i QSO del log ADIF della serata (giorno e orario UTC delle Opzioni).
// Il log vero si legge soltanto. Testo dell'estratto e numero di QSO; vuoto se non c'e' niente.
QString MainWindow::nbmActivityWriteExtract ()
{
  auto const now = QDateTime::currentDateTimeUtc ();
  QDateTime from, to;
  QDate day = now.date ();
  // l'ultima serata del giorno scelto: oggi se e' gia' cominciata, se no la settimana prima
  for (int back = 0; back < 8; ++back)
    {
      QDate const d = now.date ().addDays (-back);
      if (d.dayOfWeek () != nbmActivityDay ()) continue;
      if (!nbmActivityWindowUtc (&from, &to, d)) return {};
      if (from <= now) {day = d; break;}
    }
  if (!from.isValid () || from > now) return {};
  QFile in {m_config.adif_log_file_path ()};
  if (!in.open (QIODevice::ReadOnly | QIODevice::Text)) return {};
  int n = 0;
  auto const text = nbm::adifExtract (QString::fromUtf8 (in.readAll ()), from, to, &n);
  in.close ();
  if (!n) {LOG_INFO ("FT8 Activity: nessun QSO nel log per l'estratto della serata"); return {};}
  setProperty ("nbmExtractDay", day);
  setProperty ("nbmExtractCount", n);
  return text;
}

bool MainWindow::nbmActivityExportExtract ()
{
  auto const text = nbmActivityWriteExtract ();
  if (text.isEmpty ())
    {
      QMessageBox::information (this, tr ("FT8 Activity"), tr ("There are no QSOs of the FT8 Activity evening in the log."));
      return false;
    }
  auto const day = property ("nbmExtractDay").toDate ();
  int const n = property ("nbmExtractCount").toInt ();
  auto const dir = m_settings->value ("NBM/Activity/ExtractDir",
                                      QStandardPaths::writableLocation (QStandardPaths::DocumentsLocation)).toString ();
  auto const name = QStringLiteral ("FT8Activity_%1_%2.adi").arg (day.toString (QStringLiteral ("yyyy-MM-dd")),
                                                                  Radio::base_callsign (m_config.my_callsign ()).replace ('/', '-'));
  auto const path = QFileDialog::getSaveFileName (this, tr ("Save the ADIF extract to send (%1 QSO)").arg (n),
                                                  QDir {dir}.absoluteFilePath (name), tr ("ADIF files (*.adi *.adif)"));
  if (path.isEmpty ()) return false;
  QFile out {path};
  if (!out.open (QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
    {
      LOG_WARN ("FT8 Activity: estratto ADIF non scritto (" << out.errorString ().toStdString () << ")");
      MessageBox::warning_message (this, tr ("FT8 Activity"), tr ("Cannot write \"%1\"").arg (QDir::toNativeSeparators (path)));
      return false;
    }
  out.write (text.toUtf8 ());
  out.close ();
  m_settings->setValue ("NBM/Activity/ExtractDir", QFileInfo {path}.absolutePath ());
  LOG_INFO ("FT8 Activity: estratto ADIF di " << n << " QSO salvato (" << QFileInfo {path}.fileName ().toStdString () << ") e aperto");
  QDesktopServices::openUrl (QUrl::fromLocalFile (path));
  return true;
}

// ---- #5/#7 Opzioni Aircraft scatter: finestra a linguette (Aircraft scatter + Rotore) ----
void MainWindow::nbmAircraftOptions ()
{
  QDialog dlg {this};
  dlg.setWindowTitle (tr ("Aircraft scatter options"));
  auto * v = new QVBoxLayout {&dlg};
  auto * tabs = new QTabWidget {&dlg};
  v->addWidget (tabs);

  // --- linguetta Aircraft scatter ---
  auto * t1 = new QWidget;
  auto * f1 = new QFormLayout {t1};
  auto spin = [&] (double mn, double mx, double step, QString const& key, double def, QString const& suff) {
      auto * s = new QDoubleSpinBox {t1};
      s->setRange (mn, mx); s->setSingleStep (step); s->setDecimals (step < 1 ? 1 : 0);
      s->setValue (m_settings->value (key, def).toDouble ());
      if (!suff.isEmpty ()) s->setSuffix (" " + suff);
      return s;
    };
  auto * optimal  = spin (0, 90, 1, "NBM/AS/OptimalDeg", 3, "°");
  auto * maxAng   = spin (0, 90, 1, "NBM/AS/MaxArrivalDeg", 8, "°");
  auto * horizon  = new QCheckBox {tr ("discard below the horizon (profile, or ≤ 0° if absent)"), t1};
  horizon->setChecked (m_settings->value ("NBM/AS/HorizonMask", true).toBool ());
  auto * maxFL    = new QSpinBox {t1};
  maxFL->setRange (0, 600); maxFL->setPrefix ("FL "); maxFL->setSpecialValueText (tr ("no limit"));
  maxFL->setValue (m_settings->value ("NBM/AS/MaxFL", 0).toInt ());
  auto * corridor = spin (1, 100, 1, "NBM/AS/CorridorKm", 25, "km");
  auto * lead     = new QSpinBox {t1}; lead->setRange (10, 600); lead->setSuffix (" s");
  lead->setValue (m_settings->value ("NBM/AS/AlertLeadS", 60).toInt ());
  f1->addRow (tr ("Optimal arrival angle (best scatter)"), optimal);
  f1->addRow (tr ("Discard if arrival angle >"), maxAng);
  f1->addRow (tr ("Horizon mask"), horizon);
  f1->addRow (tr ("Maximum aircraft altitude"), maxFL);
  f1->addRow (tr ("Fresnel corridor (from the IC8TEM–DX axis)"), corridor);
  f1->addRow (tr ("Window lead time"), lead);
  tabs->addTab (t1, tr ("Aircraft scatter"));

  // --- linguetta Rotore ---
  auto * t2 = new QWidget;
  auto * f2 = new QFormLayout {t2};
  auto * rb1 = new QRadioButton {tr ("rotctld (Hamlib, TCP)"), t2};
  auto * rb2 = new QRadioButton {tr ("PstRotator (UDP)"), t2};
  bool const pst = m_settings->value ("NBM/Rotor/Proto", "pst").toString () != "rotctld";
  rb2->setChecked (pst); rb1->setChecked (!pst);
  auto * host = new QLineEdit {m_settings->value ("NBM/Rotor/Host", "127.0.0.1").toString (), t2};
  auto * port = new QSpinBox {t2}; port->setRange (1, 65535);
  port->setValue (m_settings->value ("NBM/Rotor/Port", pst ? 12040 : 4533).toInt ());
  auto * test = new QPushButton {tr ("Test (bearing to DX)"), t2};
  f2->addRow (tr ("Protocol"), rb1);
  f2->addRow (QString {}, rb2);
  f2->addRow (tr ("Host"), host);
  f2->addRow (tr ("Port"), port);
  f2->addRow (QString {}, test);
  auto * note = new QLabel {tr ("PstRotator: enable Setup → UDP control. Sent: <PST><TRACK>0</TRACK>"
                                "<AZIMUTH>az</AZIMUTH><ELEVATION>el</ELEVATION></PST>"), t2};
  note->setWordWrap (true); note->setStyleSheet ("color:#6d6d6d;font-size:11px;");
  f2->addRow (note);
  tabs->addTab (t2, tr ("Rotator"));

  connect (test, &QPushButton::clicked, this, [&] {
      if (!m_nbmRotator) return;
      m_nbmRotator->setProtocol (rb2->isChecked () ? nbm::Rotator::PstRotatorUdp : nbm::Rotator::Rotctld);
      m_nbmRotator->setServer (host->text ().trimmed (), quint16 (port->value ()));
      auto const me = nbm::GeoPoint::fromLocator (m_config.my_grid ());
      auto const dx = nbm::GeoPoint::fromLocator (ui->dxGridEntry->text ());
      int const az = (me.valid && dx.valid) ? int (qRound (nbm::aircraft::bearingDeg (me, dx))) : 0;
      m_nbmRotator->turnTo (az, 0);
      showStatusMessage (tr ("Rotator test: az %1°").arg (az));
    });

  auto * bb = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg};
  connect (bb, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
  connect (bb, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
  v->addWidget (bb);

  if (dlg.exec () != QDialog::Accepted) return;
  m_settings->setValue ("NBM/AS/OptimalDeg", optimal->value ());
  m_settings->setValue ("NBM/AS/MaxArrivalDeg", maxAng->value ());
  m_settings->setValue ("NBM/AS/HorizonMask", horizon->isChecked ());
  m_settings->setValue ("NBM/AS/MaxFL", maxFL->value ());
  m_settings->setValue ("NBM/AS/CorridorKm", corridor->value ());
  m_settings->setValue ("NBM/AS/AlertLeadS", lead->value ());
  m_settings->setValue ("NBM/Rotor/Proto", rb2->isChecked () ? "pst" : "rotctld");
  m_settings->setValue ("NBM/Rotor/Host", host->text ().trimmed ());
  m_settings->setValue ("NBM/Rotor/Port", port->value ());
  if (m_nbmRotator)
    {
      m_nbmRotator->setProtocol (rb2->isChecked () ? nbm::Rotator::PstRotatorUdp : nbm::Rotator::Rotctld);
      m_nbmRotator->setServer (host->text ().trimmed (), quint16 (port->value ()));
    }
  LOG_INFO ("Opzioni Aircraft salvate: angolo max " << maxAng->value () << ", orizzonte " << horizon->isChecked ()
            << ", FL max " << maxFL->value () << ", rotore " << (rb2->isChecked () ? "PstRotator" : "rotctld"));
}

// larghezza delle pillole delle bande: la piu' grande fra la misura del testo in grassetto e quella dello
// stile (sizeHint, col carattere e i margini veri del foglio di stile; su Windows con lo schermo al 125%
// la sola misura del carattere tagliava «160 m»)
void MainWindow::nbmFitBandPill (QPushButton * b)
{
  if (!b) return;
  b->ensurePolished ();
  QFont f = b->font ();
  f.setBold (true);
  int const byText = QFontMetrics {f}.horizontalAdvance (b->text ()) + 30;
  b->setMinimumSize (0, 0);
  b->setMaximumSize (QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
  b->setFixedWidth (qMax (byText, b->sizeHint ().width () + 8));
}

void MainWindow::nbmGridWindow ()
{
  if (!m_nbmGridWin)
    {
      m_nbmGridWin = new nbm::GridWindow {m_logBook, this};
      auto const g = m_settings->value ("NBM/GridWindowGeometry").toByteArray ();
      if (!g.isEmpty ()) m_nbmGridWin->restoreGeometry (g);
      connect (m_nbmGridWin.data (), &QDialog::finished, this, [this] {
          m_settings->setValue ("NBM/GridWindowGeometry", m_nbmGridWin->saveGeometry ());
        });
      LOG_INFO ("Finestra Locatori e DXCC aperta");
    }
  m_nbmGridWin->setStation (ui->dxCallEntry->text (), ui->dxGridEntry->text ());
  m_nbmGridWin->setBand (m_config.bands ()->find (m_operatingFrequency.rx ()));
  nbmSyncGridColors ();
  m_nbmGridWin->refresh ();
  m_nbmGridWin->show ();
  m_nbmGridWin->raise ();
}

void MainWindow::nbmJtdxParallel (bool on, bool interactive)
{
  m_settings->setValue ("NBM/JtdxParallel", on);
  if (!on)
    {
      if (m_nbmJtdx) m_nbmJtdx->stop ();
      if (m_nbmJtdxAct) m_nbmJtdxAct->setChecked (false);
      return;
    }
  if (!m_nbmJtdx)
    {
      m_nbmJtdx = new nbm::JtdxCompanion {m_settings, this};
      connect (m_nbmJtdx, &nbm::JtdxCompanion::finished, this, [this] {
          // chiuso a mano da JTDX: si spegne anche la voce, la copia si cancella
          LOG_INFO ("JTDX parallelo: JTDX chiuso dall'utente, confronto spento");
          QTimer::singleShot (0, this, [this] {nbmJtdxParallel (false, false);});
        });
    }
  auto exe = nbm::JtdxCompanion::findExecutable (m_settings);
  if (exe.isEmpty () && interactive)
    exe = QFileDialog::getOpenFileName (this, tr ("Where is jtdx.exe?"), QStringLiteral ("C:/"), tr ("JTDX (jtdx.exe jtdx)"));
  QString error;
  if (!m_nbmJtdx->start (exe, &error))
    {
      LOG_WARN ("JTDX parallelo: non avviato - " << error.toStdString ());
      if (m_nbmJtdxAct) m_nbmJtdxAct->setChecked (false);
      if (interactive) MessageBox::warning_message (this, tr ("JTDX in parallel"), tr ("JTDX could not be started: %1").arg (error));
      if (!interactive) m_settings->setValue ("NBM/JtdxParallel", true);   // al prossimo avvio si riprova
      return;
    }
  if (m_nbmJtdxAct) m_nbmJtdxAct->setChecked (true);
}

// IC8TEM-Claude (8/12, osservazione O9 di IC8TEM: «se riesci pure ad intercettare un mshv installato sul pc, puoi
// studiare il modo per farlo partire sotto la voce "Prove e confronti" -> mshv in parallelo»). MSHV non ha un nome
// d'istanza ne' l'UDP di WSJT-X: si avvia una copia dell'installazione con CAT e PTT a None (nbm::MshvCompanion) e si
// leggono le righe del suo AllTxtMonthly. Con piu' MSHV sul PC si sceglie quale (la scelta resta per la volta dopo).
void MainWindow::nbmMshvParallel (bool on, bool interactive)
{
  m_settings->setValue ("NBM/MshvParallel", on);
  if (!on)
    {
      if (m_nbmMshvCmp) m_nbmMshvCmp->stop ();
      if (m_nbmMshvAct) m_nbmMshvAct->setChecked (false);
      return;
    }
  if (!m_nbmMshvCmp)
    {
      m_nbmMshvCmp = new nbm::MshvCompanion {m_settings, this};
      connect (m_nbmMshvCmp, &nbm::MshvCompanion::finished, this, [this] {
          LOG_INFO ("MSHV parallelo: MSHV chiuso dall'utente, confronto spento");
          QTimer::singleShot (0, this, [this] {nbmMshvParallel (false, false);});
        });
    }
  auto const found = nbm::MshvCompanion::findExecutables (m_settings);
  QString exe = found.value (0);
  if (interactive)
    {
      if (found.size () > 1)
        {
          bool ok = false;
          QStringList items;
          for (auto const& f : found) items << QDir::toNativeSeparators (f);
          auto const pick = QInputDialog::getItem (this, tr ("MSHV in parallel"), tr ("Which MSHV?"), items, 0, false, &ok);
          if (!ok)
            {
              if (m_nbmMshvAct) m_nbmMshvAct->setChecked (false);
              m_settings->setValue ("NBM/MshvParallel", false);
              return;
            }
          exe = QDir::fromNativeSeparators (pick);
        }
      else if (exe.isEmpty ())
        exe = QFileDialog::getOpenFileName (this, tr ("Where is MSHV?"), QStringLiteral ("C:/"), tr ("MSHV (MSHV*.exe)"));
    }
  QString error;
  if (!m_nbmMshvCmp->start (exe, &error))
    {
      LOG_WARN ("MSHV parallelo: non avviato - " << error.toStdString ());
      if (m_nbmMshvAct) m_nbmMshvAct->setChecked (false);
      if (interactive) MessageBox::warning_message (this, tr ("MSHV in parallel"), tr ("MSHV could not be started: %1").arg (error));
      if (!interactive) m_settings->setValue ("NBM/MshvParallel", true);   // al prossimo avvio si riprova
      return;
    }
  if (m_nbmMshvAct) m_nbmMshvAct->setChecked (true);
}

// ---------------------------------------------------------------------------------------------
// Caccia W&P+ (bozzetto «Caccia-proposta» approvato il 30/11; funzioni studiate da WSJT-Z, GPLv3)

void MainWindow::nbmHuntCollect (DecodedText const& d)
{
  if (!m_nbmHuntOn) return;
  auto const period = d.string ().left (6).trimmed ();
  if (period != m_nbmHuntPeriod)
    {
      m_nbmHuntPeriod = period;
      m_nbmHuntCands.clear ();
    }
  if (d.isLowConfidence ()) return;
  auto const msg = d.message ().trimmed ();
  if (msg.startsWith (QStringLiteral ("CQ "))) {m_nbmHuntCands.push_back (d); return;}
  // 1/12: chi mi chiama (risposta al mio CQ: locatore o rapporto, non la chiusura di un QSO)
  auto const w = msg.split (' ', Qt::SkipEmptyParts);
  if ((m_nbmHunt.answerCallers || m_nbmHunt.answerAllCallers) && w.size () >= 2 && w[0] == m_config.my_callsign ()
      && !(w.size () >= 3 && (w[2] == QLatin1String ("73") || w[2] == QLatin1String ("RR73") || w[2] == QLatin1String ("RRR"))))
    {
      // 1/12 (registro del mattino: JH5HDA chiamava insieme a US1VAA e dopo il QSO era dimenticato):
      // chi mi chiama resta in memoria per 4 periodi, non solo per quello in corso
      auto const call = w[1];
      for (auto it = m_nbmHuntCallers.begin (); it != m_nbmHuntCallers.end ();)
        it = it->second.message ().split (' ', Qt::SkipEmptyParts).value (1) == call ? m_nbmHuntCallers.erase (it) : std::next (it);
      m_nbmHuntCallers.emplace_back (QDateTime::currentMSecsSinceEpoch (), d);
    }
}

void MainWindow::nbmHuntSet (bool on, QString const& why)
{
  if (on == m_nbmHuntOn) return;
  m_nbmHuntOn = on;
  if (on && m_nbmMaOn) nbmMaSet (false);   // #4 (IC8TEM 3/12): Caccia W&P+ e Multi Answer non attivi insieme
  if (m_nbmHuntBtn && m_nbmHuntBtn->isChecked () != on)
    {
      QSignalBlocker b {m_nbmHuntBtn};
      m_nbmHuntBtn->setChecked (on);
      // il pulsante bloccato non si ricolora da solo: si ricolora con il prossimo toggled
      // IC8TEM-Claude (5/12, tema scuro): colori secondo il tema (bianco solo sui temi chiari)
      m_nbmHuntBtn->setStyleSheet (nbmHuntButtonCss (on, m_settings->value ("NBM/Theme", nbm::defaultThemeName ()).toString ()));
    }
  m_nbmHuntCands.clear ();
  m_nbmHuntTarget.clear ();
  m_nbmHuntTries = 0;
  m_nbmHuntCq = 0;
  m_nbmHuntListen = 0;
  if (on) m_nbmHuntQsos = 0;
  if (on) m_nbmHuntTxBlocked = false;   // IC8TEM-Claude (4/12, revisione): accendere la Caccia autorizza la sua TX
  LOG_INFO ("CACCIA " << (on ? "accesa" : "spenta") << (why.isEmpty () ? "" : " (" + why.toStdString () + ")"));
  if (!on && m_auto && !m_transmitting) auto_tx_mode (false);
  nbmHuntUpdate ();
}

void MainWindow::nbmHuntQueueAdd (QString const& call)
{
  if (call.isEmpty () || m_nbmHunt.queue.contains (call)) return;
  m_nbmHunt.queue << call;
  m_nbmHunt.save (m_settings);
  if (m_nbmHuntDlg) m_nbmHuntDlg->refreshQueue ();
  LOG_INFO ("CACCIA coda: aggiunto " << call.toStdString () << " (" << m_nbmHunt.queue.size () << ")");
  nbmHuntUpdate ();
}

void MainWindow::nbmHuntQsoLogged ()
{
  if (!m_nbmHuntOn) return;
  {
    // 1/12 (registro del mattino: QSO 3/20 e 4/20 erano lo stesso JH2BJL, registrato due volte): un QSO si conta una volta
    auto const call = m_hisCall.isEmpty () ? m_nbmHuntTarget : m_hisCall;
    auto const now = QDateTime::currentMSecsSinceEpoch ();
    for (auto it = m_nbmHuntCallers.begin (); it != m_nbmHuntCallers.end ();)
      it = it->second.message ().split (' ', Qt::SkipEmptyParts).value (1) == call ? m_nbmHuntCallers.erase (it) : std::next (it);
    if (!call.isEmpty () && call == m_nbmHuntLastLogged && now - m_nbmHuntLastLoggedMs < 10 * 60000)
      {
        LOG_INFO ("CACCIA " << call.toStdString () << " gia' contato: QSO registrato di nuovo, non si conta due volte");
        return;
      }
    m_nbmHuntLastLogged = call;
    m_nbmHuntLastLoggedMs = now;
  }
  ++m_nbmHuntQsos;
  m_nbmHuntCq = 0;
  if (!m_nbmHuntTarget.isEmpty () && m_nbmHunt.queue.removeAll (m_nbmHuntTarget))
    {
      m_nbmHunt.save (m_settings);
      if (m_nbmHuntDlg) m_nbmHuntDlg->refreshQueue ();
    }
  m_nbmHuntTarget.clear ();
  m_nbmHuntTries = 0;
  // 1/12: l'RR73 (o il 73) appena partito resta in aria per tutto il periodo: niente CQ ne' nuove chiamate
  m_nbmHuntHoldUntil = QDateTime::currentMSecsSinceEpoch () + qint64 ((m_TRperiod > 0 ? m_TRperiod : 15.0) * 1000.0) + 500;
  if (m_nbmHunt.listenEvery > 0 && m_nbmHunt.listenCycles > 0 && m_nbmHuntQsos % m_nbmHunt.listenEvery == 0)
    m_nbmHuntListen = m_nbmHunt.listenCycles;
  LOG_INFO ("CACCIA QSO " << m_nbmHuntQsos << "/" << m_nbmHunt.qsoLimit);
  nbmHuntUpdate ();
}

void MainWindow::nbmHuntComplete ()
{
  if (!m_nbmHuntOn) return;
  if (nbm::rxhop::txBlocked (m_nbmRxHopOn)) return;   // voce 202: solo ascolto, la Caccia non sceglie e non chiama
  auto const now = QDateTime::currentMSecsSinceEpoch ();
  // IC8TEM-Claude (4/12, log IK0NHT): nel log di 3 sessioni la Caccia non ha mai scritto il motivo per cui non agiva.
  // Ogni uscita anticipata ora lascia una riga, al massimo una ogni 5 minuti per motivo (e per nominativo).
  static QHash<QString, qint64> huntLogLast;
  auto const huntLogDue = [now] (QString const& key) {
      auto it = huntLogLast.find (key);
      if (it != huntLogLast.end () && now - it.value () < 5 * 60000) return false;
      huntLogLast.insert (key, now);
      return true;
  };
  if (m_mode != "FT8" && m_mode != "FT4")
    {
      if (huntLogDue (QStringLiteral ("modo"))) LOG_INFO ("CACCIA ferma: funziona solo in FT8/FT4, modo attuale " << m_mode.toStdString ());
      return;
    }
  // sicurezza: inattivita' dell'operatore e limite dei QSO
  if (m_nbmHunt.idleStop && now - nbm::lastUserInputMs () > qint64 (m_nbmHunt.idleMinutes) * 60000)
    {
      nbmHuntSet (false, tr ("no operator activity for %1 min").arg (m_nbmHunt.idleMinutes));
      if (m_auto) auto_tx_mode (false);
      return;
    }
  if (m_nbmHuntQsos >= m_nbmHunt.qsoLimit)
    {
      nbmHuntSet (false, tr ("%1 QSOs reached").arg (m_nbmHunt.qsoLimit));
      if (m_auto) auto_tx_mode (false);
      return;
    }
  // 1/12: QSO appena chiuso, il messaggio finale sta ancora andando in aria (prima passava al CQ dopo 1 s)
  if (now < m_nbmHuntHoldUntil || (m_transmitting && (m_ntx == 4 || m_ntx == 5)))
    {
      LOG_INFO ("CACCIA attendo la fine dell'RR73/73 prima di cambiare messaggio");
      nbmHuntUpdate ();
      return;
    }
  // QSO in corso: lo porta avanti l'auto-sequenza
  // IC8TEM-Claude (4/12, log IK0NHT): prima si usciva per tutto cio' che non era CALLING; dopo un doppio clic su un CQ
  // (o una chiamata della Caccia stessa) lo stato e' REPLYING, quindi la Caccia usciva a ogni periodo e non agiva mai.
  // REPLYING = stiamo chiamando senza risposta: si tratta come CALLING. Si esce solo da REPORT in poi.
  if (m_QSOProgress != CALLING && m_QSOProgress != REPLYING)
    {
      if (huntLogDue (QStringLiteral ("qso|") + m_hisCall))
        LOG_INFO ("CACCIA in attesa: QSO in corso con " << m_hisCall.toStdString () << ", lo porta avanti l'auto-sequenza");
      nbmHuntUpdate ();
      return;
    }
  // fase di solo ascolto
  if (m_nbmHuntListen > 0)
    {
      --m_nbmHuntListen;
      if (m_auto) {QScopedValueRollback<bool> pause {m_nbmHuntTxBlocked}; auto_tx_mode (false);}   // pausa della Caccia
      LOG_INFO ("CACCIA ascolto senza TX, restano " << m_nbmHuntListen << " cicli");
      nbmHuntUpdate ();
      return;
    }
  // l'operatore sta chiamando qualcuno di sua scelta: non si interviene
  bool const callingCq = m_ntx == 6;
  // IC8TEM-Claude (4/12, log IK0NHT): la regola resta, ma ora si vede nel log; e quando la TX e' stata fermata
  // (watchdog o Halt, cioe' !m_auto) l'operatore non sta piu' chiamando: la Caccia riprende con i suoi bersagli.
  if (m_auto && !callingCq && !m_hisCall.isEmpty () && m_hisCall != m_nbmHuntTarget)
    {
      if (huntLogDue (QStringLiteral ("op|") + m_hisCall))
        LOG_INFO ("CACCIA in attesa: l'operatore sta chiamando " << m_hisCall.toStdString ());
      nbmHuntUpdate ();
      return;
    }
  // IC8TEM-Claude (4/12, revisione): la Caccia non riaccende MAI la TX fermata da Halt, watchdog o errore
  // (altrimenti il watchdog non servirebbe piu'): lascia il suo bersaglio e aspetta che l'operatore riattivi la TX.
  // m_nbmHuntTxBlocked: dall'ultima Abilita TX (o accensione della Caccia) c'e' stato un Halt, watchdog, errore,
  // cambio modo, messaggio non generabile o banda vietata. Le pause della Caccia e la fine di un QSO non bloccano.
  // Prima un Halt durante il CQ della Caccia (nominativo DX vuoto) veniva scavalcato al periodo dopo.
  if (!m_auto && (m_tx_watchdog || m_nbmHuntTxBlocked))
    {
      if (!m_nbmHuntTarget.isEmpty () && m_hisCall == m_nbmHuntTarget)
        {
          LOG_INFO ("CACCIA lascio " << m_nbmHuntTarget.toStdString () << ": TX ferma dopo " << m_nbmHuntTries << " chiamate, non la riaccendo");
          m_nbmHuntDropped.insert (m_nbmHuntTarget, now);
          m_nbmHuntTarget.clear ();
          m_nbmHuntTries = 0;
        }
      else if (huntLogDue (QStringLiteral ("ferma")))
        LOG_INFO ("CACCIA in attesa: TX ferma, la riaccende l'operatore (Abilita TX)");
      nbmHuntUpdate ();
      return;
    }
  // Pounce: si resta sul bersaglio fino a fine QSO (al massimo 8 chiamate senza risposta, 3 senza Pounce)
  // IC8TEM-Claude (4/12, revisione): una chiamata per periodo, non per passata del decoder (FT8 a 2-3 passate):
  // le passate anticipate (~12 s) e la finale (~15,5 s) cadono nello stesso «periodo spostato di mezzo».
  // Il periodo in cui si sceglie un bersaglio non conta come chiamata (vedi la scelta piu' sotto).
  static qint64 huntTryPeriod = -1;
  qint64 const periodMs = qint64 ((m_TRperiod > 0 ? m_TRperiod : 15.0) * 1000.0);
  qint64 const tryPeriod = (now + periodMs / 2) / periodMs;
  QString gaveUpOn;   // bersaglio appena lasciato per troppe chiamate senza risposta
  if (!m_nbmHuntTarget.isEmpty () && m_hisCall == m_nbmHuntTarget && !callingCq)
    {
      bool const newPeriod = tryPeriod != huntTryPeriod;
      // IC8TEM-Claude (11/12, revisione 1.9.0): il periodo in cui la TX e' rimasta in pausa perche' il DX lavorava
      // un'altra stazione (voce 251) non e' una chiamata: prima il bersaglio si lasciava dopo 1-2 TX vere
      bool const heldByDxBusy = newPeriod && nbmTxHeldByDxBusy (now);
      if (newPeriod) {huntTryPeriod = tryPeriod; if (!heldByDxBusy) ++m_nbmHuntTries;}
      if (heldByDxBusy)
        LOG_INFO ("CACCIA: " << m_nbmHuntTarget.toStdString () << " lavora un'altra stazione, TX in pausa: il periodo non conta come chiamata (voce 251)");
      int maxTries = m_nbmHunt.pounce ? 8 : 3;
      // 1/12 (registro del mattino: il watchdog fermava la TX prima del cambio di bersaglio): le chiamate a vuoto
      // finiscono un periodo prima del watchdog, cosi' la Caccia passa al prossimo invece di fermarsi
      if (m_config.watchdog () > 0)
        {
          double const trp = m_TRperiod > 0 ? m_TRperiod : 15.0;
          int const byWatchdog = qMax (1, int (m_config.watchdog () * 60.0 / (2.0 * trp)) - 1);
          maxTries = qMin (maxTries, byWatchdog);
        }
      // IC8TEM-Claude (4/12, revisione): all'ultima chiamata si lascia solo dopo la passata finale del decoder
      // (la risposta debole spesso esce solo li', ~15,5 s; prima si lasciava gia' alla passata anticipata)
      // Se la finale non arriva (decoder ancora occupato, la richiesta viene scartata) si lascia al periodo dopo.
      if (m_nbmHuntTries < maxTries || (m_nbmHuntTries == maxTries && !m_nbmDecodeFinalPass))
        {
          // IC8TEM-Claude (4/12, log IK0NHT): una riga per chiamata (quindi al massimo una per periodo)
          if (newPeriod)
            LOG_INFO ("CACCIA in attesa: chiamo " << m_nbmHuntTarget.toStdString () << ", chiamata " << m_nbmHuntTries << "/" << maxTries);
          nbmHuntUpdate ();
          return;
        }
      LOG_INFO ("CACCIA " << m_nbmHuntTarget.toStdString () << " non risponde dopo " << m_nbmHuntTries << " chiamate (non la richiamo per 10 minuti)");
      m_nbmHuntDropped.insert (m_nbmHuntTarget, now);
      gaveUpOn = m_nbmHuntTarget;
      m_nbmHuntTarget.clear ();
      m_nbmHuntTries = 0;
    }
  // scelta del prossimo
  DecodedText const * best = nullptr;
  int bestScore = -1;
  int bestPath = 0;   // voce 200: tratta del migliore, per lo spareggio
  QString bestReason;
  bool const answerCq = m_nbmHunt.autoAnswer && !(m_nbmHunt.alternate && !m_nbmHuntLastCq && m_nbmHunt.autoCq);
  if (m_logBook.countries ()) m_nbmHunt.myContinent = AD1CCty::continent (m_logBook.countries ()->lookup (m_config.my_callsign ()).continent);
  std::vector<DecodedText> cands;   // vive fino alla scelta (best punta qui)
  bool const answerCallers = m_nbmHunt.answerCallers || m_nbmHunt.answerAllCallers;   // voce 133
  if (answerCq || answerCallers)
    {
      cands = m_nbmHuntCands;
      {
        auto const now = QDateTime::currentMSecsSinceEpoch ();
        qint64 const keep = qint64 (4 * (m_TRperiod > 0 ? m_TRperiod : 15.0) * 1000.0);
        for (auto it = m_nbmHuntCallers.begin (); it != m_nbmHuntCallers.end ();)
          it = now - it->first > keep ? m_nbmHuntCallers.erase (it) : std::next (it);
        for (auto const& c : m_nbmHuntCallers)
          {
            bool dup = false;
            for (auto const& d : cands) dup = dup || d.string () == c.second.string ();
            if (!dup) cands.push_back (c.second);
          }
      }
      for (auto const& d : cands)
        {
          bool const callsMe = !d.message ().startsWith (QStringLiteral ("CQ "));
          if (callsMe ? !answerCallers : !answerCq) continue;
          // IC8TEM-Claude (11/12, revisione 1.9.0): voce 251 «CQ direzionali solo se per me» anche per la Caccia (prima
          // chiamava «CQ NA K1ABC FN42» dall'Europa); qui e non in nbmHuntCollect, una riga di registro ogni 5 minuti
          if (!callsMe && m_logBook.countries () && nbmDirectedCqNotForMe (d.message (), false))
            {
              if (huntLogDue (QStringLiteral ("dircq|") + d.message ().simplified ()))
                LOG_INFO ("CACCIA: \"" << d.message ().simplified ().toStdString () << "\" e' un CQ direzionale non per me: non lo chiamo (voce 251)");
              continue;
            }
          auto const facts = classifyDecode (d, m_mode, m_currentBandPeriod, m_logBook, &m_config.lotw_users ());
          if (facts.sender.isEmpty () || facts.sender == m_config.my_callsign ()) continue;
          // IC8TEM-Claude (4/12, revisione): un bersaglio appena lasciato non si richiama per 10 minuti
          // (prima vinceva di nuovo subito e il limite di chiamate non serviva), salvo che chiami lui me
          {
            auto const dr = m_nbmHuntDropped.constFind (facts.sender);
            if (!callsMe && dr != m_nbmHuntDropped.cend () && now - dr.value () < 10 * 60000) continue;
          }
          nbm::HuntCandidate c;
          c.call = facts.sender;
          c.snr = d.snr ();
          c.newDxcc = facts.worked && !facts.worked->entity;
          c.newGridBand = facts.workedOnBand && !facts.workedOnBand->grid && !facts.grid.isEmpty ();
          c.newCallBand = facts.workedOnBand && !facts.workedOnBand->call;
          c.workedCallBand = facts.workedOnBand && facts.workedOnBand->call;
          c.lotw = std::find (facts.highlights.begin (), facts.highlights.end (), DecodeHighlightingModel::Highlight::LotW) != facts.highlights.end ();
          c.heardMe = nbm::pskHeardMe ().contains (facts.sender);
          c.continent = facts.entity ? AD1CCty::continent (facts.entity->continent) : QString {};
          c.callsMe = callsMe;
          // IC8TEM-Claude (10/12, voce 182, idea di VU3EXH): andamento dell'SNR negli ultimi passaggi
          if (m_nbmHunt.snrTrend) c.trend = m_nbmSnrTrend.trend (facts.sender, nbmTrendPeriodNow ());
          {
            QString dc, dg;
            d.deCallAndGrid (dc, dg);
            auto const grid = facts.grid.isEmpty () ? dg : facts.grid;
            c.km = nbm::gridDistanceKm (m_config.my_grid (), grid);
            // IC8TEM-Claude (10/12, voce 200, idea di F4NJU/FT8-Autopilot): spareggio della tratta aperta adesso
            if (m_nbmHunt.pathTieBreak) c.path = nbmPathScoreNow (grid);
          }
          // IC8TEM-Claude (10/12, voce 201): conferme LoTW lette dal log (vuoto = nessuna conferma, filtro spento)
          if (m_nbmHunt.lotwUnconfirmed)
            {
              c.lotwKnown = !nbmLotwConfirmedDxcc ().isEmpty ();
              c.dxccUnconfirmed = nbmDxccUnconfirmed (facts);
            }
          QString reason;
          int const sc = nbm::huntScore (m_nbmHunt, c, &reason);
          if (sc > bestScore || (sc >= 0 && nbm::ma::pathBreaksTie (sc, c.path, bestScore, bestPath)))
            {
              bestScore = sc; bestPath = c.path; best = &d; bestReason = reason;
            }
        }
    }
  if (best && bestScore >= 0)
    {
      QString call, grid;
      best->deCallAndGrid (call, grid);
      m_nbmHuntTarget = call;
      m_nbmHuntTries = 0;
      huntTryPeriod = tryPeriod;   // IC8TEM-Claude (4/12): il periodo della scelta non e' una chiamata
      m_nbmHuntCq = 0;
      m_nbmHuntLastCq = false;
      m_nbmHuntReason = bestReason;
      LOG_INFO ("CACCIA chiamo " << call.toStdString () << " (" << bestReason.toStdString () << ", " << best->snr () << " dB"
                << (m_nbmHunt.pathTieBreak ? ", tratta " + std::to_string (bestPath) : std::string {}) << ")");
      {
        QScopedValueRollback<bool> selectionContext {m_bDoubleClicked, true};
        processSyntheticMessage (*best, DecodedMessageReaction::SelectionOrigin::AutomaticSelection);
      }
      if (!m_auto) auto_tx_mode (true);
      nbmHuntUpdate ();
      return;
    }
  if (m_nbmHunt.autoCq)
    {
      if (m_nbmHuntCq < m_nbmHunt.autoCqTimes)
        {
          ++m_nbmHuntCq;
          m_nbmHuntLastCq = true;
          m_nbmHuntTarget.clear ();
          if (!m_hisCall.isEmpty ())
            {
              ui->dxCallEntry->clear ();
              ui->dxGridEntry->clear ();
            }
          genStdMsgs (m_rpt);
          selectTx6Message ();
          if (!m_auto) auto_tx_mode (true);
          LOG_INFO ("CACCIA Auto CQ " << m_nbmHuntCq << "/" << m_nbmHunt.autoCqTimes);
        }
      else if (m_auto && callingCq)
        {
          {QScopedValueRollback<bool> pause {m_nbmHuntTxBlocked}; auto_tx_mode (false);}   // pausa della Caccia
          LOG_INFO ("CACCIA Auto CQ: " << m_nbmHunt.autoCqTimes << " CQ senza risposta, TX spenta");
        }
    }
  else m_nbmHuntLastCq = false;
  // IC8TEM-Claude (4/12, revisione): nessun nuovo bersaglio ne' CQ: non si resta a chiamare chi e' stato appena
  // lasciato (prima la Caccia si bloccava e la TX lo chiamava fino al watchdog)
  if (!gaveUpOn.isEmpty () && m_hisCall == gaveUpOn)
    {
      ui->dxCallEntry->clear ();
      ui->dxGridEntry->clear ();
      // messaggi rigenerati senza il nominativo lasciato (prima Tx1..Tx5 lo chiamavano ancora)
      genStdMsgs (m_rpt);
      selectTx6Message ();
      if (m_auto) {QScopedValueRollback<bool> pause {m_nbmHuntTxBlocked}; auto_tx_mode (false);}   // pausa della Caccia
      LOG_INFO ("CACCIA nessun altro bersaglio: TX spenta, riprende al prossimo candidato");
    }
  nbmHuntUpdate ();
}

void MainWindow::nbmHuntUpdate ()
{
  auto& st = nbm::workedStyle ();
  st.huntOn = m_nbmHuntOn;
  st.huntPsk = m_nbmHunt.pskFirst;
  st.huntQueue = m_nbmHunt.queueOn ? m_nbmHunt.queue : QStringList {};
  if (!m_nbmHuntStatus) return;
  m_nbmHuntStatus->setVisible (m_nbmHuntOn);
  if (!m_nbmHuntOn) return;
  QStringList parts;
  parts << QStringLiteral ("<b style='color:#1F6FD1'>%1</b>").arg (tr ("Hunt active"));
  if (!m_nbmHuntTarget.isEmpty ())
    {
      int const q = m_nbmHunt.queue.indexOf (m_nbmHuntTarget);
      parts << (q >= 0 ? tr ("target <b style='color:#1F6FD1'>%1</b> (queue %2 of %3)").arg (m_nbmHuntTarget).arg (q + 1).arg (m_nbmHunt.queue.size ())
                       : tr ("target <b style='color:#1F6FD1'>%1</b> (%2)").arg (m_nbmHuntTarget, m_nbmHuntReason));
    }
  QStringList crit;
  if (m_nbmHunt.newDxcc) crit << tr ("new DXCC");
  if (m_nbmHunt.newGridBand) crit << tr ("new grid/band");
  if (m_nbmHunt.farthest) crit << tr ("farthest");
  if (m_nbmHunt.answerAllCallers) crit.prepend (tr ("everyone who calls me"));   // voce 133
  else if (m_nbmHunt.answerCallers) crit.prepend (tr ("who calls me"));
  parts << tr ("next criterion: %1 on %2").arg (crit.isEmpty () ? tr ("priority queue only") : crit.join (", "), m_currentBandPeriod);
  parts << tr ("QSOs in this session %1 / %2").arg (m_nbmHuntQsos).arg (m_nbmHunt.qsoLimit);
  if (m_nbmHunt.autoCq) parts << tr ("Auto CQ %1/%2").arg (m_nbmHuntCq).arg (m_nbmHunt.autoCqTimes);
  parts << tr ("listening: %1 cycles").arg (m_nbmHuntListen);
  if (m_nbmHunt.idleStop) parts << QStringLiteral ("<span style='color:#c0392b'>%1</span>").arg (tr ("stops by itself if you press nothing for %1 minutes").arg (m_nbmHunt.idleMinutes));
  m_nbmHuntStatus->setText (nbmHuntStatusText (parts.join (QStringLiteral (" · ")),
                                               m_settings->value ("NBM/Theme", nbm::defaultThemeName ()).toString ()));   // IC8TEM-Claude (5/12, tema scuro)
}

void MainWindow::nbmRefreshStatusCard ()
{
  // IC8TEM-Claude (8/12, vista JTDX): li' la barra di stato di WSJT-X c'e', come in JTDX
  if (statusBar ()->isVisible () && !(m_nbmMock && m_nbmMock->jtdxView)) statusBar ()->hide ();
  if (!m_nbmMock) return;
  auto& mk = *m_nbmMock;
  if (mk.statusRig)
    {
      bool const on = m_config.PWR_and_SWR () && m_config.is_transceiver_online ();
      mk.statusRig->setVisible (on);
      if (mk.statusRigKey) mk.statusRigKey->setVisible (on);
      if (on)
        {
          QString pwr = m_nbmPowerW > 0 ? tr ("%1 W").arg (m_nbmPowerW) : tr ("—");
          QString ros = m_nbmSwr ? QString::number (m_nbmSwr / 100., 'f', m_nbmSwr < 1000 ? 2 : 1) : tr ("—");
          QString col = m_nbmSwr > 200 ? "#c62828" : m_nbmSwr > 150 ? "#b26a00" : QString {};
          if (!col.isEmpty ()) ros = QString {"<b style='color:%1'>%2</b>"}.arg (col, ros);
          QString const text = tr ("%1 · SWR %2").arg (pwr, ros);
          if (mk.statusRig->text () != text) mk.statusRig->setText (text);
        }
    }
  if (mk.statusOp)
    {
      QString state = tx_status_label.text ().trimmed ();
      if (m_transmitting || m_tune) state = QString {"<b style='color:#c62828'>%1</b>"}.arg (state.toHtmlEscaped ());
      else state = state.toHtmlEscaped ();
      // IC8TEM-Claude (5/12, colonna destra, dopo la revisione): niente a capo dopo i due punti (Qt spezzava
      // «WD:6m» in «WD:» e «6m»); spazi normali, cosi' il minimo della colonna non cresce
      auto whole = [] (QString s) {
          s.replace (QLatin1Char (':'), QStringLiteral (":") + QChar (0x2060));
          return s;
        };
      QStringList parts {state};
      if (progressBar.maximum () > 0)
        parts << whole (tr ("period %1/%2 s").arg (progressBar.value ()).arg (progressBar.maximum ()));
      auto const wd = watchdog_label.text ().trimmed ();
      if (!wd.isEmpty ()) parts << whole (wd.toHtmlEscaped ());
      QString const text = parts.join (" · ");
      if (mk.statusOp->text () != text) mk.statusOp->setText (text);
    }
  if (mk.statusLast)
    {
      // l'ultimo messaggio trasmesso ha una riga sua, senza il prefisso «Ultimo Tx:» (c'e' l'etichetta)
      QString last = last_tx_label.text ().trimmed ();
      QString const prefix = tr ("Last Tx: %1").arg (QString {}).trimmed ();
      if (!prefix.isEmpty () && last.startsWith (prefix)) last = last.mid (prefix.size ()).trimmed ();
      bool const show = !last.isEmpty ();
      mk.statusLast->setVisible (show);
      if (mk.statusLastKey) mk.statusLastKey->setVisible (show);
      if (show && mk.statusLast->text () != last) mk.statusLast->setText (last);
    }
}

// ------------------------------------------------------------------ aggiornamenti silenziosi
void MainWindow::nbmSetupUpdater ()
{
  if (m_nbmUpdater) return;
  m_nbmUpdater = new nbm::Updater {m_settings, NBM_VERSION_STR, this};
  m_nbmUpdater->reportPreviousUpdate ();
  {
    auto * act = new QAction {tr ("Automatic updates…"), this};
    act->setObjectName (QStringLiteral ("nbmActUpdates"));   // IC8TEM-Claude (5/12, menu ad albero)
    connect (act, &QAction::triggered, this, [this] {nbmUpdaterDialog ();});
    ui->menuHelp->addAction (act);
  }
  // il riavvio avviene solo a stazione ferma: niente TX, Abilita TX spento, nessuna finestra
  // di dialogo aperta, per almeno 2 minuti di fila (controllo ogni 20 s)
  auto * t = new QTimer {this};
  connect (t, &QTimer::timeout, this, [this] {
      if (!m_nbmUpdater || !m_nbmUpdater->ready () || !m_nbmUpdater->enabled () || m_nbmAutoTestRunning) {m_nbmUpdateIdleTicks = 0; return;}
      bool const idle = !m_transmitting && !m_auto && !m_tune && g_iptt == 0
        && !QApplication::activeModalWidget () && !m_closing;
      m_nbmUpdateIdleTicks = idle ? m_nbmUpdateIdleTicks + 1 : 0;
      if (m_nbmUpdateIdleTicks < 6) return;
      m_nbmUpdateIdleTicks = 0;
      // IC8TEM-Claude (10/12, voce 147, revisione): il riavvio dopo l'aggiornamento non riapre il primo avvio
      auto restartArgs = QCoreApplication::arguments ().mid (1);
      restartArgs.removeAll (QStringLiteral ("--force-setup"));
      if (m_nbmUpdater->applyAndRestart (restartArgs))
        {
          m_nbmExitConfirmed = true;   // niente popup di chiusura
          close ();
        }
    });
  t->start (20000);
  if (!QStandardPaths::isTestModeEnabled ()) m_nbmUpdater->start ();
}

void MainWindow::nbmUpdaterDialog ()
{
  if (!m_nbmUpdater) return;
  QDialog dlg {this};
  dlg.setWindowTitle (tr ("Automatic updates"));
  auto * l = new QVBoxLayout {&dlg};
  auto * on = new QCheckBox {tr ("Update by itself and restart (only when not transmitting and Enable Tx is off)"), &dlg};
  on->setChecked (m_nbmUpdater->enabled ());
  l->addWidget (on);
  auto * form = new QFormLayout;
  auto * chan = new QComboBox {&dlg};
#ifdef NBM_SVILUPPO
  // voce 29: la build di sviluppo vede solo il canale «sviluppo» (release -dev) e non lo cambia
  chan->addItem (tr ("Development builds only (releases tagged -dev)"), "sviluppo");
  chan->setEnabled (false);
#else
  chan->addItem (tr ("Test versions (drafts, need the token)"), "collaudo");
  chan->addItem (tr ("Public versions only"), "stabile");
#endif
  chan->setCurrentIndex (qMax (0, chan->findData (m_nbmUpdater->channel ())));
  form->addRow (tr ("Versions:"), chan);
  auto * tok = new QLineEdit {&dlg};
  tok->setEchoMode (QLineEdit::Password);
  bool const hadToken = !m_nbmUpdater->token ().isEmpty ();
  tok->setPlaceholderText (hadToken ? tr ("saved in the system keychain (write a new one to replace it)")
                                    : tr ("github_pat_…"));
  form->addRow (tr ("GitHub token:"), tok);
  l->addLayout (form);
  auto * help = new QLabel {tr ("Test versions are draft releases, visible only to the author and the collaborators. "
                                "To see them NBMODES needs a personal GitHub token: github.com › Settings › Developer settings › "
                                "Fine-grained tokens, repository NBMODES-IC8TEM only, permission Contents: Read and write "
                                "(GitHub shows drafts only to those who can write). The token stays only in the system keychain."), &dlg};
  help->setWordWrap (true);
  l->addWidget (help);
  auto * status = new QLabel {&dlg};
  status->setWordWrap (true);
  auto refresh = [this, status] {
      status->setText (tr ("Installed version: %1\n%2").arg (m_nbmUpdater->currentVersion (), m_nbmUpdater->statusText ()));
    };
  refresh ();
  connect (m_nbmUpdater, &nbm::Updater::stateChanged, status, refresh);
  l->addWidget (status);
  auto * box = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg};
  auto * check = box->addButton (tr ("Check now"), QDialogButtonBox::ActionRole);
  auto apply = [this, on, chan, tok] {
      m_nbmUpdater->setEnabled (on->isChecked ());
      m_nbmUpdater->setChannel (chan->currentData ().toString ());
      if (!tok->text ().trimmed ().isEmpty ())
        {
          if (!m_nbmUpdater->setToken (tok->text ()))
            nbmShowError (tr ("GitHub token"), tr ("The system keychain is not available: the token was not saved."));
          tok->clear ();
        }
    };
  connect (check, &QPushButton::clicked, &dlg, [this, apply] {apply (); m_nbmUpdater->checkNow (true);});
  connect (box, &QDialogButtonBox::accepted, &dlg, [&dlg, apply] {apply (); dlg.accept ();});
  connect (box, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
  l->addWidget (box);
  help->setMinimumHeight (help->heightForWidth (540));
  dlg.setMinimumWidth (580);
  dlg.adjustSize ();
  dlg.exec ();
}

// ------------------------------------------------------------------ bip della scheda Notifiche (JTDX)
void MainWindow::nbmNotifyBeep (DecodedText const& d, std::vector<DecodeHighlightingModel::Highlight> const& types)
{
  using H = DecodeHighlightingModel::Highlight;
  auto const& rules = nbm::notifyRules ();
  auto const& items = m_config.decode_highlighting ().items ();
  auto on = [&items] (H h) {
      for (auto const& i : items) if (i.type_ == h) return i.enabled_;
      return false;
    };
  auto has = [&types] (H h) {return std::find (types.begin (), types.end (), h) != types.end ();};
  QString why;
  auto const period = d.string ().left (6).trimmed ();
  if (rules.beepFirstDecode && period != m_nbmBeepPeriod) why = "prima decodifica del periodo";
  m_nbmBeepPeriod = period;
  if (why.isEmpty () && rules.beepMyCall && !m_config.my_callsign ().isEmpty ()
      && d.message ().contains (Radio::base_callsign (m_config.my_callsign ())))
    why = "il mio nominativo";
  if (why.isEmpty ())
    {
      static struct {nbm::NotifyCat cat; H base; H band; char const * name;} const cats[] = {
        {nbm::NotifyCQZone, H::CQZone, H::CQZoneBand, "CQZ"}, {nbm::NotifyITUZone, H::ITUZone, H::ITUZoneBand, "ITUZ"},
        {nbm::NotifyDXCC, H::DXCC, H::DXCCBand, "DXCC"}, {nbm::NotifyState, H::State, H::StateBand, "stato"},
        {nbm::NotifyGrid, H::Grid, H::GridBand, "quadrato"}, {nbm::NotifyPrefix, H::NewPrefix, H::PrefixBand, "prefisso"},
        {nbm::NotifyCall, H::Call, H::CallBand, "nominativo"}};
      for (auto const& c : cats)
        if (rules.beep[c.cat] && ((on (c.base) && has (c.base)) || (on (c.band) && has (c.band))))
          {
            why = QString {"nuovo %1"}.arg (c.name);
            break;
          }
    }
  if (why.isEmpty ()) return;
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  if (now - m_nbmLastBeepMs < 2000) return;   // un bip ogni 2 s al massimo
  m_nbmLastBeepMs = now;
  // IC8TEM-Claude (5/12 notte, IC8TEM: «avvisi sonori mai»): niente bip, resta solo la riga nel registro
  LOG_INFO ("BIP (senza suono, avvisi sonori mai) (" << why.toStdString () << "): " << d.message ().simplified ().toStdString ());
}

// ------------------------------------------------------------------ G4 popup 3: dati di LIVETROPOVHF
void MainWindow::nbmLiveTropoOffer ()
{
  // gia' scelto: si ricarica la cartella e basta
  auto const chosen = m_settings->value ("NBM/AS/LtDir").toString ();
  if (m_settings->value ("NBM/AS/LtAsked", false).toBool ())
    {
      if (m_settings->value ("NBM/AS/LtUse", false).toBool () && !chosen.isEmpty () && (!m_nbmLt || m_nbmLt->dir () != chosen))
        m_nbmLt.reset (new nbm::LiveTropoData {chosen});
      return;
    }
  auto dir = nbm::LiveTropoData::findDir ();
  if (dir.isEmpty ()) {LOG_INFO ("LIVETROPOVHF: cartella Dati non trovata (" << nbm::LiveTropoData::candidateDirs ().join (", ").toStdString () << ")"); return;}
  auto describe = [] (QString const& d) {
      auto const s = nbm::LiveTropoData::describe (d);
      QStringList parts;
      if (s.tiles)
        parts << tr ("COP30: %n Copernicus tile(s) (%1)", "", s.tiles).arg (s.tileNames.mid (0, 2).join (", ") + (s.tiles > 2 ? "…" : ""));
      if (s.gfsRun.isValid ())
        {
          auto const today = QDateTime::currentDateTimeUtc ().date ();
          QString const when = s.gfsRun.date () == today ? tr ("today") : s.gfsRun.date () == today.addDays (-1) ? tr ("yesterday")
            : s.gfsRun.toString ("dd/MM");
          parts << tr ("GFS: %1Z run of %2").arg (s.gfsRun.toString ("HH"), when);
        }
      return qMakePair (s, parts.join (" · "));
    };
  auto info = describe (dir);
  if (!info.first.valid ()) return;

  QDialog dlg {this};
  dlg.setWindowTitle (tr ("LIVETROPOVHF data found"));
  auto * v = new QVBoxLayout {&dlg};
  auto * head = new QHBoxLayout;
  auto * title = new QLabel {QString {"🗺 "} + tr ("LIVETROPOVHF data found"), &dlg};
  title->setObjectName ("nbmCardTitle");
  auto * tag = new QLabel {tr ("permission"), &dlg};
  tag->setObjectName ("nbmMuted");
  head->addWidget (title, 1);
  head->addWidget (tag);
  v->addLayout (head);
  auto * where = new QLabel {&dlg};
  auto * what = new QLabel {&dlg};
  what->setObjectName ("nbmMuted");
  what->setWordWrap (true);
  auto show = [where, what] (QString const& d, QString const& text) {
      where->setText (tr ("In %1 there are:").arg ("<b>" + QDir::toNativeSeparators (d).toHtmlEscaped () + "</b>"));
      what->setText (text);
    };
  show (dir, info.second);
  v->addWidget (where);
  v->addWidget (what);
  auto * ask = new QLabel {tr ("May I read them for aircraft scatter? <b>Read only</b>, nothing is changed."), &dlg};
  ask->setWordWrap (true);
  v->addWidget (ask);
  auto * row = new QHBoxLayout;
  row->addStretch (1);
  auto * yes = new QPushButton {tr ("Yes, read"), &dlg};
  auto * pick = new QPushButton {tr ("Choose folder"), &dlg};
  auto * no = new QPushButton {tr ("No, I download"), &dlg};
  no->setToolTip (tr ("Do not use LIVETROPOVHF data: aircraft scatter keeps the smooth 4/3 earth "
                      "(NBMODES' own download of terrain and GFS is coming in the next versions)."));
  yes->setDefault (true);
  row->addWidget (yes);
  row->addWidget (pick);
  row->addWidget (no);
  v->addLayout (row);
  int choice = 0;
  connect (yes, &QPushButton::clicked, &dlg, [&] {choice = 1; dlg.accept ();});
  connect (no, &QPushButton::clicked, &dlg, [&] {choice = 2; dlg.accept ();});
  connect (pick, &QPushButton::clicked, &dlg, [&] {
      auto const d = QFileDialog::getExistingDirectory (&dlg, tr ("LIVETROPOVHF Dati folder"), dir);
      if (d.isEmpty ()) return;
      auto const i = describe (d);
      if (!i.first.valid ())
        {
          what->setText (tr ("No COP30 tiles or GFS cache in this folder."));
          return;
        }
      dir = d;
      info = i;
      show (dir, info.second);
    });
  dlg.exec ();
  m_settings->setValue ("NBM/AS/LtAsked", choice != 0);
  m_settings->setValue ("NBM/AS/LtUse", choice == 1);
  if (choice == 1)
    {
      m_settings->setValue ("NBM/AS/LtDir", dir);
      m_nbmLt.reset (new nbm::LiveTropoData {dir});
      LOG_INFO ("LIVETROPOVHF: dati in sola lettura da " << dir.toStdString () << " (" << info.second.toStdString () << ")");
    }
  else
    {
      m_nbmLt.reset ();
      LOG_INFO ("LIVETROPOVHF: dati non usati (" << (choice == 2 ? "scelta dell'utente" : "finestra chiusa") << ")");
    }
}

// ------------------------------------------------------------------ G4 popup 9: SDRangel non avviato
void MainWindow::nbmSdrAngelFailed (QStringList const& lines, QString const& logPath)
{
  LOG_WARN ("SDRangel: avvio non riuscito: " << lines.join (" | ").toStdString () << " (registro " << logPath.toStdString () << ")");
  if (m_nbmAngelDlg) {m_nbmAngelDlg->close (); m_nbmAngelDlg->deleteLater ();}
  auto * dlg = new QDialog {this};
  m_nbmAngelDlg = dlg;
  dlg->setAttribute (Qt::WA_DeleteOnClose);
  dlg->setWindowTitle (tr ("SDRangel: start failed"));
  auto * v = new QVBoxLayout {dlg};
  auto * head = new QHBoxLayout;
  auto * title = new QLabel {QString {"⚙ "} + tr ("SDRangel: start failed"), dlg};
  title->setObjectName ("nbmCardTitle");
  auto * tag = new QLabel {tr ("SDR source", "popup 9 tag"), dlg};
  tag->setObjectName ("nbmMuted");
  head->addWidget (title, 1);
  head->addWidget (tag);
  v->addLayout (head);
  auto * box = new QLabel {lines.join ('\n'), dlg};
  box->setFont (QFont {"Courier New", font ().pointSize ()});
  box->setFrameShape (QFrame::StyledPanel);
  box->setMargin (8);
  box->setTextInteractionFlags (Qt::TextSelectableByMouse);
  v->addWidget (box);
  auto * reg = new QLabel {tr ("Log: %1").arg (QFileInfo {logPath}.fileName ()), dlg};
  reg->setObjectName ("nbmMuted");
  v->addWidget (reg);
  auto * row = new QHBoxLayout;
  row->addStretch (1);
  auto * again = new QPushButton {tr ("Run the script again"), dlg};
  auto * open = new QPushButton {tr ("Open log"), dlg};
  auto * closeB = new QPushButton {tr ("Close"), dlg};
  again->setDefault (true);
  row->addWidget (again);
  row->addWidget (open);
  row->addWidget (closeB);
  v->addLayout (row);
  connect (again, &QPushButton::clicked, dlg, [this, dlg] {
      LOG_INFO ("SDRangel: nuovo avvio chiesto dall'utente");
      dlg->close ();
      nbmApplySdrConfig (true);
    });
  connect (open, &QPushButton::clicked, dlg, [logPath] {QDesktopServices::openUrl (QUrl::fromLocalFile (logPath));});
  connect (closeB, &QPushButton::clicked, dlg, &QDialog::close);
  dlg->show ();
}

// ------------------------------------------------------------------ pulsanti dei modi (come i Mode Switcher Buttons di MSHV)
void MainWindow::nbmModeButtonsDialog ()
{
  auto * bars = qobject_cast<nbm::TopBars *> (m_nbmBars.data ());
  if (!bars) return;
  QDialog dlg {this};
  dlg.setWindowTitle (tr ("Mode and band buttons"));
  auto * v = new QVBoxLayout {&dlg};
  v->setContentsMargins (16, 14, 16, 14);
  auto * title = new QLabel {tr ("Mode and band buttons"), &dlg};
  title->setObjectName ("nbmCardTitle");
  v->addWidget (title);
  auto * hint = new QLabel {tr ("Lit buttons appear in the Mode and Band strips; switched off ones disappear (the mode stays in "
                                "the Mode menu, the band in the frequency list). Band buttons come in two sets, HF or VHF/UHF, "
                                "switched in View › VHF / UHF Buttons; the frequency of each band and mode is in "
                                "File › Settings › Frequencies."), &dlg};
  hint->setWordWrap (true);
  hint->setObjectName ("nbmMuted");
  v->addWidget (hint);
  auto * box = new QGroupBox {tr ("Modes"), &dlg};
  // IC8TEM-Claude (4/12, richiesta IC8TEM: «scegliere quali modi e quali bande»): pillole su una griglia
  // di 8 colonne, così la finestra resta stretta anche con le 16 bande VHF/UHF
  int const kCols = 8;
  auto * flow = new QGridLayout {box};
  flow->setSpacing (6);
  auto const hidden = m_settings->value ("NBM/HiddenModes").toStringList ();
  QList<QPushButton *> pills;
  auto makePill = [] (QString const& text, QWidget * parent, bool on) {
      auto * b = new QPushButton {text, parent};
      b->setCheckable (true);
      b->setProperty ("nbmPill", true);
      b->setChecked (on);
      b->setMinimumWidth (b->sizeHint ().width () + 8);
      return b;
    };
  for (auto const& m : bars->modeNames ())
    {
      auto * b = makePill (m, box, !hidden.contains (m));
      flow->addWidget (b, pills.size () / kCols, pills.size () % kCols);
      pills << b;
    }
  v->addWidget (box);
  // bande: una pillola per banda. WSJT-X ha due pulsanti per 6 m, 2 m e 70 cm (pb6/pb50, pb2/pb144,
  // pb70/pb432: uno nel gruppo HF, l'altro nel gruppo VHF/UHF), con lo stesso nome: spegnere «6 m»
  // nasconde tutti e due. Chiavi salvate = nomi dei pulsanti (pb160 …)
  auto const hiddenBands = m_settings->value ("NBM/HiddenBands").toStringList ();
  QList<QPushButton *> bandPills;
  QMap<QString, QStringList> keysByLabel;
  QStringList hfLabels, vhfLabels;
  auto const groups = bars->bandGroups ();
  for (int gi = 0; gi < groups.size (); ++gi)
    for (auto * src : groups[gi])
      {
        if (!src) continue;
        auto const label = src->text ();
        if (!keysByLabel.contains (label)) (gi == 0 ? hfLabels : vhfLabels) << label;
        keysByLabel[label] << src->objectName ();
      }
  for (int gi = 0; gi < 2; ++gi)
    {
      auto const& labels = gi == 0 ? hfLabels : vhfLabels;
      if (labels.isEmpty ()) continue;
      auto * bbox = new QGroupBox {gi == 0 ? tr ("Bands HF") : tr ("Bands VHF / UHF"), &dlg};
      auto * grid = new QGridLayout {bbox};
      grid->setSpacing (6);
      int n = 0;
      for (auto const& label : labels)
        {
          auto const keys = keysByLabel.value (label);
          bool on = true;
          for (auto const& k : keys) if (hiddenBands.contains (k)) on = false;
          auto * b = makePill (label, bbox, on);
          b->setProperty ("nbmBandKeys", keys);
          grid->addWidget (b, n / kCols, n % kCols);
          ++n;
          bandPills << b;
        }
      v->addWidget (bbox);
    }
  auto * row = new QHBoxLayout;
  auto * all = new QPushButton {tr ("All"), &dlg};
  auto * cancel = new QPushButton {tr ("Cancel"), &dlg};
  auto * ok = new QPushButton {tr ("Apply"), &dlg};
  ok->setDefault (true);
  row->addWidget (all);
  row->addStretch (1);
  row->addWidget (cancel);
  row->addWidget (ok);
  v->addLayout (row);
  connect (all, &QPushButton::clicked, &dlg, [&pills, &bandPills] {
      for (auto * b : pills) b->setChecked (true);
      for (auto * b : bandPills) b->setChecked (true);
    });
  connect (cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
  connect (ok, &QPushButton::clicked, &dlg, &QDialog::accept);
  if (dlg.exec () != QDialog::Accepted) return;
  QStringList off;
  for (auto * b : pills) if (!b->isChecked ()) off << b->text ();
  m_settings->setValue ("NBM/HiddenModes", off);
  // IC8TEM-Claude (7/12, revisione voce 17): con la pillola EME accesa restano solo Q65 e JT65; la scelta
  // salvata vale quando si spegne
  if (m_settings->value ("NBM/EmeView/On", false).toBool ()) nbmSetEmeView (true, false);
  else bars->setHiddenModes (off);
  LOG_INFO ("Pulsanti dei modi: nascosti " << (off.isEmpty () ? QString {"nessuno"} : off.join (", ")).toStdString ());
  QStringList offBands, offBandNames;
  for (auto * b : bandPills)
    if (!b->isChecked ())
      {
        offBands << b->property ("nbmBandKeys").toStringList ();
        offBandNames << b->text ();
      }
  m_settings->setValue ("NBM/HiddenBands", offBands);
  nbmApplyHiddenBands ();
  LOG_INFO ("Pulsanti delle bande: nascosti " << (offBandNames.isEmpty () ? QString {"nessuno"} : offBandNames.join (", ")).toStdString ());
}

// IC8TEM-Claude (9/12, voce 18 «mostra/nascondi le bande come MSHV»): applica NBM/HiddenBands (scritta dalle pillole
// qui sopra o da Impostazioni › Frequenze) alla fascia Banda; la tendina della fascia compatta e quella della
// disposizione MSHV prendono le pillole visibili, quindi si rifanno subito
void MainWindow::nbmApplyHiddenBands ()
{
  auto * bars = qobject_cast<nbm::TopBars *> (m_nbmBars.data ());
  if (!bars) return;
  auto const hidden = m_settings->value ("NBM/HiddenBands").toStringList ();
  bars->setHiddenBands (hidden);
  check_button_color ();          // rimostra quelle riaccese (gruppo HF o VHF/UHF del momento)
  bars->refreshSideWidths ();
  if (m_nbmMock && (m_nbmMock->compactView || m_nbmMock->mshvView)) nbmFillCompactCombos (true);
  auto const bands = nbm::hiddenBandsFromButtons (hidden);
  LOG_INFO ("Bande nascoste: " << (bands.isEmpty () ? QString {"nessuna"} : bands.join (", ")).toStdString ());
}

// ---------------------------------------------------------------- #8 chat KST (ON4KST)

void MainWindow::nbmSetupKst ()
{
  m_nbmKst = new nbm::KstChat {this};
  nbmKstApplySettings ();
  connect (m_nbmKst, &nbm::KstChat::message, this, [this] (nbm::KstMessage const& m) {
      if (m_nbmKstWin) m_nbmKstWin->appendMessage (m);
    });
  connect (m_nbmKst, &nbm::KstChat::users, this, [this] (QList<nbm::KstUser> const& us) {
      for (auto const& u : us)   // IC8TEM-Claude (8/12, Attivita' del mercoledi'): seconda fonte del confronto dei locatori
        if (!u.grid.isEmpty ()) nbm::locatorVote ().note (nbm::LocatorVote::Kst, u.call, u.grid);
      if (m_nbmKstWin) m_nbmKstWin->setStations (nbmKstRows (us));
    });
  connect (m_nbmKst, &nbm::KstChat::stateChanged, this, [this] (QString const& s) {
      if (m_nbmKstWin) m_nbmKstWin->setState (s, m_nbmKst->isConnected ());
    });
  // IC8TEM-Claude (8/12, bozzetto KST approvato): testo grezzo del server (solo dal menu ⋯) e utenti che entrano
  connect (m_nbmKst, &nbm::KstChat::line, this, [this] (QString const& l) {
      if (m_nbmKstWin) m_nbmKstWin->appendRaw (l);
    });
  connect (m_nbmKst, &nbm::KstChat::userSeen, this, [this] (nbm::KstUser const& u) {
      if (!u.grid.isEmpty ()) nbm::locatorVote ().note (nbm::LocatorVote::Kst, u.call, u.grid);
      if (m_nbmKstWin) m_nbmKstWin->updateStation (nbmKstRows ({u}).value (0));
    });
  m_nbmKstAct = new QAction {tr ("KST chat…"), this};
  connect (m_nbmKstAct, &QAction::triggered, this, [this] {nbmKstWindow ();});
  m_nbmChatMenu->addAction (m_nbmKstAct);   // Accessori ▸ Chat & Cluster
  auto * set = new QAction {tr ("KST chat settings…"), this};
  connect (set, &QAction::triggered, this, [this] {nbmKstSettings ();});
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_KST_GRAB"))
    QTimer::singleShot (5000, this, [this] {nbmKstSettings ();});   // voce 105
  m_nbmChatMenu->addAction (set);
}

void MainWindow::nbmKstApplySettings ()
{
  if (!m_nbmKst) return;
  nbm::KstSettings s;
  s.server = m_settings->value ("NBM/KST/Server", "www.on4kst.info:23000").toString ();
  s.callsign = m_config.my_callsign ();
  s.chatGroup = m_nbmKstRoom.isEmpty () ? nbmKstVhfRoom () : m_nbmKstRoom;
  s.usersCommand = m_settings->value ("NBM/KST/UsersCommand", "/show users").toString ();
  s.name = m_settings->value ("NBM/KST/Name").toString ();
  s.qth = m_config.my_grid ();
  if (nbm::keychain::available ())
    s.password = nbm::keychain::load ("NBMODES-KST", s.callsign);
  m_nbmKst->setSettings (s);
}

// costruisce le righe della tabella stazioni: distanza/azimuth dal mio QTH e indicatori
// (pallino aereo da aircraft scatter se acceso, quadrato verde = su PSKReporter)
QList<nbm::KstStationRow> MainWindow::nbmKstRows (QList<nbm::KstUser> const& users)
{
  QList<nbm::KstStationRow> rows;
  auto const me = nbm::GeoPoint::fromLocator (m_config.my_grid ());
  auto * as = static_cast<AsState *> (m_nbmAs);
  bool const asOn = as && m_settings->value ("NBM/AS/On", false).toBool ();
  auto const planes = asOn ? as->planes : QList<nbm::Aircraft> {};
  double const corridor = m_settings->value ("NBM/AS/CorridorKm", 25.0).toDouble ();
  auto const now = QDateTime::currentDateTimeUtc ();
  for (auto const& u : users)
    {
      nbm::KstStationRow r;
      r.call = u.call;
      r.grid = u.grid;
      r.name = u.name;
      r.away = u.away;
      // IC8TEM-Claude (8/12, bozzetto KST approvato): bande VHF/UHF gia' lavorate nel log (nel modo attuale)
      {
        static QList<QPair<char const *, char const *>> const kBands {{"6m", "6"}, {"4m", "4"}, {"2m", "2"}, {"70cm", "70"}, {"23cm", "23"}};
        auto const& lookedUp = m_logBook.countries ()->lookup (u.call);
        for (auto const& b : kBands)
          {
            bool callB4 {false}, countryB4, gridB4, contB4, cqB4, ituB4;
            m_logBook.match (u.call, m_mode, u.grid, lookedUp, callB4, countryB4, gridB4, contB4, cqB4, ituB4, QLatin1String {b.first});
            if (callB4) r.workedBands << QLatin1String {b.second};
          }
      }
      int km = 0, az = 0;
      if (nbmGridDistAz (u.grid, &km, &az)) {r.distanceKm = km; r.azimuthDeg = az;}
      auto const dx = nbm::GeoPoint::fromLocator (u.grid);
      if (!planes.isEmpty () && me.valid && dx.valid)
        {
          // voce 19: una volta per locatore e per giro di Airscatter, non per ogni elenco utenti / utente che entra;
          // voce 174: calcolo nel thread di lavoro (kstAirFor)
          r.air = kstAirFor (as, me, dx, u.grid, now, corridor);
        }
      r.psk = nbm::pskHeardMe ().contains (u.call) || nbm::pskValidated ().contains (u.call);
      rows << r;
    }
  return rows;
}

// IC8TEM-Claude (4/12): stanze della chat ON4KST come le numera il menu telnet («Your choice»), verificate su
// on4kst.info (login.php), QLog (KSTChat.cpp) e colrdx. Attenzione: il sito web usa 4 = Low Band e 5 = EME,
// il telnet (che usiamo) il contrario. La vecchia lista del programma era sbagliata (3 era «144 MHz R1», ma per il
// server e' Microwave).
namespace
{
  struct KstRoom {char const * num; char const * label;};
  KstRoom const kKstRooms[] = {
    {"1", "50/70 MHz"}, {"2", "144/432 MHz (IARU R1)"}, {"3", "Microwave"}, {"4", "EME/JT65"},
    {"5", "Low Band (160-80 m)"}, {"6", "50 MHz IARU R3"}, {"7", "50 MHz IARU R2"}, {"8", "144/432 MHz IARU R2"},
    {"9", "144/432 MHz IARU R3"}, {"10", "kHz (2200-630 m)"}, {"11", "WARC (30, 17, 12 m)"}, {"12", "28 MHz"},
    {"13", "40 MHz (8 m)"}};
}

QString MainWindow::nbmKstVhfRoom ()
{
  if (m_settings->contains ("NBM/KST/Room")) return m_settings->value ("NBM/KST/Room").toString ();
  // migrazione dalla vecchia lista (NBM/KST/Group) alla numerazione vera del server
  static QHash<QString, QString> const old2new {{"1", "1"}, {"2", "1"}, {"3", "2"}, {"4", "8"}, {"5", "9"}, {"6", "3"}, {"7", "1"}};
  auto const old = m_settings->value ("NBM/KST/Group", "3").toString ().trimmed ();
  auto const room = old2new.value (old, "2");
  m_settings->setValue ("NBM/KST/Room", room);
  LOG_INFO ("KST: stanza migrata dalla vecchia lista: " << old.toStdString () << " -> " << room.toStdString ());
  return room;
}

QString MainWindow::nbmKstRoomForBand ()
{
  auto const rx = m_operatingFrequency.rx ();
  // IC8TEM 4/12: «c'e' anche la chat on4kst 80 e 160»: su 160 e 80 m la stanza Low Band (5), sul resto
  // dell'HF la chat resta spenta (risparmio risorse, #8/T1); da 50 MHz in su la stanza scelta nelle impostazioni
  if ((rx >= 1800000 && rx <= 2000000) || (rx >= 3500000 && rx <= 4000000)) return QStringLiteral ("5");
  if (rx >= 50000000) return nbmKstVhfRoom ();
  return {};
}

void MainWindow::nbmKstWindow ()
{
  // #8 gated >=50 MHz (T1): su HF resta spenta per risparmiare risorse (4/12: tranne 160 e 80 m, stanza Low Band)
  auto const room = nbmKstRoomForBand ();
  if (room.isEmpty ())
    {
      QMessageBox::information (this, tr ("KST chat"),
        tr ("The KST chat is meant for 50 MHz and up, plus 160 and 80 m (Low Band room); on the other HF bands it stays off to save resources."));
      return;
    }
  if (m_nbmKstWin)
    {
      // cambiata banda con la chat aperta: ci si ricollega alla stanza giusta
      if (m_nbmKst && room != m_nbmKstRoom)
        {
          LOG_INFO ("KST: cambio stanza " << m_nbmKstRoom.toStdString () << " -> " << room.toStdString ());
          m_nbmKstRoom = room;
          m_nbmKst->disconnectFromChat ();
          nbmKstApplySettings ();
          m_nbmKstWin->setState (tr ("connecting…"));
          m_nbmKst->connectToChat ();
        }
      m_nbmKstWin->show ();
      m_nbmKstWin->raise ();
      return;
    }
  m_nbmKstRoom = room;
  auto * dlg = new nbm::KstDialog {this};
  m_nbmKstWin = dlg;
  dlg->setAttribute (Qt::WA_DeleteOnClose);
  // IC8TEM-Claude (11/12, voce 174): KST chiusa col calcolo delle finestre in corso: si ferma (PC vecchi, CPU libera);
  // contesto = lo stato di Airscatter, cosi' alla chiusura del programma non si chiama niente di gia' distrutto
  if (auto * as = static_cast<AsState *> (m_nbmAs))
    connect (dlg, &QObject::destroyed, as, [as] {as->kstJob->cancel ();});
  connect (dlg, &nbm::KstDialog::sendText, this, [this] (QString const& t) {if (m_nbmKst) m_nbmKst->sendChat (t);});
  connect (dlg, &nbm::KstDialog::sendCommand, this, [this] (QString const& c) {if (m_nbmKst) m_nbmKst->sendCommand (c);});
  // IC8TEM-Claude (8/12, bozzetto KST approvato): stanza a tendina, frequenza/modo/banda per «Sked?» e «QRV qui»,
  // rotore, aircraft scatter verso la stazione scelta, DX call e locatore col doppio clic
  {
    QList<QPair<QString, QString>> rooms;
    for (auto const& r : kKstRooms) rooms << qMakePair (QString {QLatin1String {r.num}}, QString {QLatin1String {r.label}});
    dlg->setRooms (rooms, room);
  }
  auto operating = [this, dlg] {
      auto band = nominalRxBand ();
      band.remove (QStringLiteral ("cm")).remove ('m');
      dlg->setOperating (QString::number (double (m_operatingFrequency.rx ()) / 1.e6, 'f', 3), m_mode, band,
                         m_config.my_callsign (), ui->dxCallEntry->text ().trimmed ());
    };
  operating ();
  connect (dlg, &nbm::KstDialog::refreshUsers, this, [this, operating] {
      operating ();
      if (m_nbmKst) m_nbmKst->requestUsers ();
    });
  connect (ui->dxCallEntry, &QLineEdit::textChanged, dlg, [operating] {operating ();});
  connect (dlg, &nbm::KstDialog::stationPicked, this, [this, operating] (QString const& call, QString const& grid) {
      if (call.isEmpty ()) return;
      ui->dxCallEntry->setText (call);
      if (!grid.isEmpty ()) ui->dxGridEntry->setText (grid);
      operating ();
    });
  connect (dlg, &nbm::KstDialog::roomChanged, this, [this, dlg] (QString const& r) {
      if (r.isEmpty () || r == m_nbmKstRoom || !m_nbmKst) return;
      LOG_INFO ("KST: stanza scelta dalla finestra " << m_nbmKstRoom.toStdString () << " -> " << r.toStdString ());
      if (r != QLatin1String {"5"}) m_settings->setValue ("NBM/KST/Room", r);
      m_nbmKstRoom = r;
      m_nbmKst->disconnectFromChat ();
      nbmKstApplySettings ();
      dlg->setState (tr ("connecting…"));
      m_nbmKst->connectToChat ();
      QTimer::singleShot (6000, this, [this] {if (m_nbmKst && m_nbmKst->isConnected ()) m_nbmKst->requestUsers ();});
    });
  connect (dlg, &nbm::KstDialog::pointRotator, this, [this] (int az) {
      if (!m_nbmRotator) {showStatusMessage (tr ("Rotator: set it in Tools › Rotator (rotctld)…")); return;}
      m_nbmRotator->turnTo (az, 0);
      showStatusMessage (tr ("Rotator: az %1°").arg (az));
    });
  connect (dlg, &nbm::KstDialog::aircraftScatter, this, [this] (QString const& call, QString const& grid) {
      ui->dxCallEntry->setText (call);
      if (!grid.isEmpty ()) ui->dxGridEntry->setText (grid);
      nbmAircraftKst ();
    });
  connect (dlg, &nbm::KstDialog::openSettings, this, [this] {nbmKstSettings ();});
  // IC8TEM-Claude (11/12, voce 178, proposta FSK441 17, IC8TEM: «sked da KST in un clic»): DX call e locatore, modo MS
  // (pillola), frequenza via CAT (solo nella banda dove sono), periodo di TX e sked (proposta 8). La TX resta com'era:
  // la abilita l'operatore
  connect (dlg, &nbm::KstDialog::skedAccepted, this,
           [this] (QString const& call, QString const& grid, qint64 dialHz, QString const& mode, int myFirst) {
      if (call.isEmpty ()) return;
      LOG_INFO ("KST: sked accettato con " << call << " " << grid << ", " << dialHz << " Hz, modo "
                << (mode.isEmpty () ? QStringLiteral ("non scritto") : mode) << ", io "
                << (myFirst < 0 ? QStringLiteral ("periodo non scritto") : myFirst ? QStringLiteral ("1st") : QStringLiteral ("2nd")));
      if (m_nbmSked.active ()) nbmFsk441Sked (false, 0, QStringLiteral ("nuovo sked da KST"));
      ui->dxCallEntry->setText (call);
      if (!grid.isEmpty ()) ui->dxGridEntry->setText (grid);
      // revisione: modo non scritto nel messaggio = resta il modo di adesso (prima si passava sempre a FSK441)
      QString const ms = mode;
      bool const msMode = ms == "FSK441" || ms == "MSK144" || ms == "JT6M" || ms == "JTMS" || ms == "ISCAT";
      if (msMode && (m_mode != "MSK144" || !m_nbmPing || m_nbmPing->msMode () != ms)) nbmSelectMsMode (ms);
      // la frequenza, il periodo e lo sked dopo il cambio di modo (la pillola rimette la frequenza di MSK144)
      QTimer::singleShot (2000, this, [this, dialHz, myFirst] {
          if (dialHz > 0)
            {
              auto const here = qint64 (m_operatingFrequency.rx ());
              if (dialHz / 1000000 == here / 1000000) nbmFsk441Qsy (dialHz, false, QStringLiteral ("sked da KST"));
              else LOG_INFO ("KST: frequenza dello sked " << dialHz << " Hz in un'altra banda: non cambiata");
            }
          if (myFirst >= 0 && ui->txFirstCheckBox->isChecked () != bool (myFirst)) ui->txFirstCheckBox->setChecked (myFirst);
          if (nbmFsk441Active ())
            {
              nbmFsk441GenMsgs ();
              setTxMsg (1);
            }
          // lo sked (pulsante nel display MS) e' di FSK441: negli altri modi solo DX, frequenza e periodo
          if (m_mode == "MSK144" && m_nbmPing && m_nbmPing->msMode () == "FSK441")
            nbmFsk441Sked (true, m_settings->value ("NBM/MsSkedMin", nbm::fsk441rx::kSkedMinDefault).toInt (),
                           QStringLiteral ("sked da KST"));
        });
    });
  nbmKstApplySettings ();
  if (m_nbmKst)
    {
      dlg->setState (tr ("connecting…"));
      m_nbmKst->connectToChat ();
      QTimer::singleShot (6000, this, [this] {if (m_nbmKst && m_nbmKst->isConnected ()) m_nbmKst->requestUsers ();});
    }
  dlg->show ();
}

// IC8TEM-Claude (11/12, voce 178, proposta 17, IC8TEM: «con conferma»): un messaggio pronto nella riga di invio della chat KST, che parte solo col clic
// dell'operatore; con la chat chiusa o non collegata non si fa niente
bool MainWindow::nbmFsk441KstPropose (QString const& to, QString const& text)
{
  if (!m_nbmKstWin || !m_nbmKst || !m_nbmKst->isConnected () || text.isEmpty ()) return false;
  if (!m_nbmKstWin->proposeText (to, text)) return false;   // l'operatore sta scrivendo: non si tocca la sua riga
  LOG_INFO ("KST: messaggio pronto (non inviato) " << (to.isEmpty () ? QStringLiteral ("a tutti") : QStringLiteral ("a ") + to)
            << ": " << text);
  return true;
}

void MainWindow::nbmKstSettings ()
{
  QDialog d {this};
  d.setWindowTitle (tr ("KST chat settings"));
  auto * form = new QFormLayout {&d};
  auto * server = new QLineEdit {m_settings->value ("NBM/KST/Server", "www.on4kst.info:23000").toString (), &d};
  auto * group = new QComboBox {&d};
  for (auto const& r : kKstRooms) group->addItem (QStringLiteral ("%1  %2").arg (QLatin1String {r.num}, QLatin1String {r.label}), QLatin1String {r.num});
  group->setCurrentIndex (qMax (0, group->findData (nbmKstVhfRoom ())));
  group->setToolTip (tr ("Room used from 50 MHz up. On 160 and 80 m the chat goes to the Low Band room by itself."));
  auto * users = new QLineEdit {m_settings->value ("NBM/KST/UsersCommand", "/show users").toString (), &d};
  auto * name = new QLineEdit {m_settings->value ("NBM/KST/Name").toString (), &d};
  auto * pass = new QLineEdit {&d};
  pass->setEchoMode (QLineEdit::Password);
  pass->setPlaceholderText (nbm::keychain::available () ? tr ("saved in the system keychain") : tr ("for this session only"));
  form->addRow (tr ("Server"), server);
  form->addRow (nbmAddressLabel (&d, server, nbm::address::Field::Kst));   // voce 105
  form->addRow (tr ("Chat group"), group);
  form->addRow (tr ("Users command"), users);
  form->addRow (tr ("Name"), name);
  form->addRow (tr ("Password"), pass);
  auto * bb = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &d};
  form->addRow (bb);
  connect (bb, &QDialogButtonBox::accepted, &d, &QDialog::accept);
  connect (bb, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_KST_GRAB"))   // voce 105: foto di prova
    QTimer::singleShot (1500, &d, [&d] {d.grab ().save (qEnvironmentVariable ("NBM_KST_GRAB")); d.reject ();});
  if (d.exec () != QDialog::Accepted) return;
  m_settings->setValue ("NBM/KST/Server", server->text ().trimmed ());
  m_settings->setValue ("NBM/KST/Room", group->currentData ().toString ());
  m_nbmKstRoom = nbmKstRoomForBand ();   // la prossima connessione usa la stanza aggiornata
  m_settings->setValue ("NBM/KST/UsersCommand", users->text ().trimmed ());
  m_settings->setValue ("NBM/KST/Name", name->text ().trimmed ());
  if (!pass->text ().isEmpty () && nbm::keychain::available ())
    nbm::keychain::store ("NBMODES-KST", m_config.my_callsign (), pass->text ());
  nbmKstApplySettings ();
}

// ---------------------------------------------------------------- #13 EME (chat N0UK + finestra Luna/Dgrd)

extern "C" {
  void astrosub(int nyear, int month, int nday, double uth, double freqMoon,
                const char * mygrid, const char * hisgrid, bool use_home_coordinates,
                double home_latitude, double home_longitude,
                double * azsun, double * elsun, double * azmoon,
                double * elmoon, double * azmoondx, double * elmoondx, int * ntsky,
                int * ndop, int * ndop00, double * ramoon, double * decmoon, double * dgrd,
                double * poloffset, double * xnr, bool extraazel, double * techo, double * width1,
                double * width2, bool bTx, const char * AzElFileName,
                const char * jpleph, int * ephemeris_result);
}

void MainWindow::nbmSetupEme ()
{
  auto * win = new QAction {tr ("EME window…"), this};
  connect (win, &QAction::triggered, this, [this] {nbmEmeWindow ();});
  m_nbmEmeMenu->addAction (win);   // Accessori ▸ EME
  auto * chat = new QAction {tr ("Open EME chat (emechat.com)"), this};
  connect (chat, &QAction::triggered, this, [this] {nbmEmeChat ();});
  m_nbmEmeMenu->addAction (chat);
  auto * temps = new QAction {tr ("EME noise temperatures…"), this};
  connect (temps, &QAction::triggered, this, [this] {nbmEmeTemps ();});
  m_nbmEmeMenu->addAction (temps);
#ifdef Q_OS_WIN
  // riparazione Edge/WebView2 da dentro il programma (richiesta IC8TEM 3/12): se la chat EME
  // dà «Impossibile trovare il file msedge», da qui si reinstalla WebView2 e si controlla Edge.
  auto * repair = new QAction {tr ("Repair Edge / WebView2…"), this};
  repair->setToolTip (tr ("If the EME chat says it cannot find msedge: reinstall the Microsoft Edge WebView2 runtime "
                          "and check the Edge browser (asks for administrator rights)."));
  connect (repair, &QAction::triggered, this, [this] {nbmRepairEdge ();});
  m_nbmEmeMenu->addAction (repair);
#endif
}

void MainWindow::nbmRepairEdge ()
{
#ifdef Q_OS_WIN
  // Script di riparazione integrato nel programma: scritto in un file temporaneo ed eseguito con
  // privilegi di amministratore (UAC). Reinstalla/ripara Edge WebView2 Runtime (installatore
  // ufficiale Microsoft, firma verificata) e controlla/installa il browser Edge della chat EME.
  static char const script[] = R"NBMPS(
$ErrorActionPreference='Stop'
try{Start-Transcript -Path (Join-Path $env:TEMP 'NBMODES-RiparaEdge.log') -Append | Out-Null}catch{}
trap{Write-Host "Errore: $_" -ForegroundColor Red; Read-Host 'Premi Invio per chiudere'; break}
Write-Host '=== NBMODES-IC8TEM - riparazione Microsoft Edge / WebView2 ===' -ForegroundColor Cyan
$guid='{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}'
$pv=$null
foreach($k in "HKLM:\SOFTWARE\WOW6432Node\Microsoft\EdgeUpdate\Clients\$guid","HKLM:\SOFTWARE\Microsoft\EdgeUpdate\Clients\$guid","HKCU:\SOFTWARE\Microsoft\EdgeUpdate\Clients\$guid"){$v=(Get-ItemProperty $k -ErrorAction SilentlyContinue).pv; if($v -and $v -ne '0.0.0.0'){$pv=$v;break}}
if($pv){Write-Host "WebView2 Runtime registrato: $pv"}else{Write-Host 'WebView2 Runtime non installato.' -ForegroundColor Yellow}
$exe=Join-Path $env:TEMP 'MicrosoftEdgeWebview2Setup.exe'
Write-Host 'Scarico e installo/riparo WebView2 (installatore ufficiale Microsoft, ~2 MB)...'
[Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12
Invoke-WebRequest 'https://go.microsoft.com/fwlink/p/?LinkId=2124703' -OutFile $exe -UseBasicParsing
$firma=Get-AuthenticodeSignature $exe
if($firma.Status -ne 'Valid' -or $firma.SignerCertificate.Subject -notmatch 'Microsoft'){throw 'Installatore non firmato Microsoft: mi fermo.'}
Start-Process $exe -ArgumentList '/silent /install' -Wait
Remove-Item $exe -Force -ErrorAction SilentlyContinue
Write-Host 'WebView2 a posto.' -ForegroundColor Green
Write-Host ''
Write-Host '=== Microsoft Edge (browser, per la chat EME) ===' -ForegroundColor Cyan
$edge=$null
foreach($b in "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe","$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe"){if(Test-Path $b){$edge=$b;break}}
if($edge){Write-Host "Microsoft Edge presente: $edge" -ForegroundColor Green}
else{
 Write-Host 'Microsoft Edge non trovato: lo installo.' -ForegroundColor Yellow
 # IC8TEM-Claude (4/12, collaudo: «Ripara Edge sta funzionando, ma non e' partito edge»): da amministratore winget
 # spesso non parte (e' installato solo per l'utente). Ora: winget se c'e', altrimenti l'installatore ufficiale
 # Microsoft di Edge (firma verificata), installazione silenziosa.
 $done=$false
 if(Get-Command winget -ErrorAction SilentlyContinue){try{winget install --id Microsoft.Edge -e --silent --accept-source-agreements --accept-package-agreements; $done=($LASTEXITCODE -eq 0)}catch{$done=$false}}
 if(-not $done){
  $es=Join-Path $env:TEMP 'MicrosoftEdgeSetup.exe'
  Write-Host 'Scarico l''installatore ufficiale di Microsoft Edge...'
  Invoke-WebRequest 'https://go.microsoft.com/fwlink/?linkid=2109047&Channel=Stable&language=it' -OutFile $es -UseBasicParsing
  $f2=Get-AuthenticodeSignature $es
  if($f2.Status -ne 'Valid' -or $f2.SignerCertificate.Subject -notmatch 'Microsoft'){throw 'Installatore di Edge non firmato Microsoft: mi fermo.'}
  Start-Process $es -ArgumentList '/silent /install' -Wait
  Remove-Item $es -Force -ErrorAction SilentlyContinue
 }
 $edge=$null
 foreach($b in "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe","$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe"){if(Test-Path $b){$edge=$b;break}}
 if($edge){Write-Host "Microsoft Edge installato: $edge" -ForegroundColor Green}else{Write-Host 'Edge non risulta installato: scaricalo da https://www.microsoft.com/it-it/edge' -ForegroundColor Red}
}
Write-Host ''
Write-Host 'Fatto. Chiudi e riapri NBMODES, poi riprova la chat EME.' -ForegroundColor Cyan
try{Stop-Transcript | Out-Null}catch{}
Read-Host 'Premi Invio per chiudere'
)NBMPS";
  QString const path = QDir::temp ().filePath ("NBMODES-RiparaWebView2.ps1");
  QFile f {path};
  if (!f.open (QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
    {
      MessageBox::information_message (this, tr ("Repair Edge / WebView2"),
                                      tr ("Could not write the repair script to the temporary folder."));
      return;
    }
  f.write (script);
  f.close ();
  // esegue lo script con privilegi di amministratore (chiede il consenso UAC)
  QString const inner = QStringLiteral (
    "Start-Process powershell -Verb RunAs -ArgumentList '-NoProfile','-ExecutionPolicy','Bypass','-File',\"%1\"")
    .arg (path);
  bool const ok = QProcess::startDetached ("powershell", {"-NoProfile", "-Command", inner});
  MessageBox::information_message (this, tr ("Repair Edge / WebView2"),
    ok ? tr ("The repair is starting in a separate window and will ask for administrator rights. "
             "When it finishes, close and reopen NBMODES, then try the EME chat again.")
       : tr ("Could not start the repair (PowerShell not available)."));
  LOG_INFO ("Riparazione Edge/WebView2 avviata da menu: " << (ok ? "ok" : "powershell non disponibile"));
#else
  MessageBox::information_message (this, tr ("Repair Edge / WebView2"),
                                  tr ("This repair is for Windows (Microsoft Edge / WebView2)."));
#endif
}

// Temperatura di rumore di sistema (tr) per banda, per affinare la Dgrd della finestra Dati
// astronomici nativa (default 80 K = WSJT-X e MSHV; il motore originale resta quello).
void MainWindow::nbmEmeTemps ()
{
  struct B {char const * key; char const * label;};
  static B const bands[] = {
    {"50", "6 m (50 MHz)"}, {"70", "4 m (70 MHz)"}, {"144", "2 m (144 MHz)"},
    {"432", "70 cm (432 MHz)"}, {"1296", "23 cm (1296 MHz)"}, {"2300", "13 cm (2,3 GHz)"},
    {"5760", "6 cm (5,76 GHz)"}, {"10000", "3 cm (10 GHz)"}};
  QDialog d {this};
  d.setWindowTitle (tr ("EME system noise temperature"));
  auto * form = new QFormLayout {&d};
  auto * info = new QLabel {tr ("System noise temperature Trx (K) per band. Default 80 K, as in WSJT-X "
                                "and MSHV; raise it on the higher bands for a more accurate Dgrd in the "
                                "Astronomical Data window."), &d};
  info->setWordWrap (true);
  form->addRow (info);
  QList<QDoubleSpinBox *> spins;
  for (auto const& b : bands)
    {
      auto * sp = new QDoubleSpinBox {&d};
      sp->setRange (10.0, 2000.0);
      sp->setDecimals (0);
      sp->setSuffix (" K");
      sp->setValue (m_settings->value (QString {"NBM/EME/Trx/%1"}.arg (b.key), 80.0).toDouble ());
      sp->setProperty ("nbmKey", b.key);
      spins << sp;
      form->addRow (tr (b.label), sp);
    }
  auto * bb = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &d};
  form->addRow (bb);
  connect (bb, &QDialogButtonBox::accepted, &d, &QDialog::accept);
  connect (bb, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  if (d.exec () != QDialog::Accepted) return;
  for (auto * sp : spins)
    m_settings->setValue (QString {"NBM/EME/Trx/%1"}.arg (sp->property ("nbmKey").toString ()), sp->value ());
  LOG_INFO ("EME: temperature di rumore per banda aggiornate");
}

// apre emechat.com (aggregatore delle chat testuali EME: ON4KST, N0UK, HB9Q...) in Edge
// esterno, con ripiego sul browser di sistema. URL modificabile in NBM/EME/ChatUrl.
void MainWindow::nbmEmeChat ()
{
  // emechat.com ha una pagina per banda: /chat/144 (ponte alla chat N0UK), /chat/432, /chat/1296,
  // /chat/2300, /chat/5760, /chat/10000. Apro quella della banda su cui sono.
  auto const rx = m_operatingFrequency.rx ();
  QString band = "144";
  if (rx >= 10000000000LL)      band = "10000";
  else if (rx >= 5000000000LL)  band = "5760";
  else if (rx >= 2000000000LL)  band = "2300";
  else if (rx >= 1000000000LL)  band = "1296";
  else if (rx >= 400000000LL)   band = "432";
  else if (rx >= 100000000LL)   band = "144";
  else if (rx >= 60000000LL)    band = "70";
  else                          band = "50";
  QString url = m_settings->value ("NBM/EME/ChatUrl", "https://emechat.com/chat/{band}").toString ();
  url.replace ("{band}", band);
  bool ok = false;
#ifdef Q_OS_WIN
  // Avvio diretto di Edge. Prima 'cmd /c start msedge' riusciva sempre (parte cmd) e lasciava a
  // Windows l'errore «Impossibile trovare il file msedge» invece di ripiegare. Ora si prova msedge
  // sul PATH, poi i percorsi noti di Edge; se manca si ripiega sul browser predefinito (vedi sotto).
  ok = QProcess::startDetached ("msedge", {url});
  if (!ok)
    for (auto const& base : {qEnvironmentVariable ("ProgramFiles(x86)"),
                             qEnvironmentVariable ("ProgramFiles"),
                             qEnvironmentVariable ("LOCALAPPDATA")})
      {
        if (base.isEmpty ()) continue;
        QString const exe = base + "\\Microsoft\\Edge\\Application\\msedge.exe";
        if (QFileInfo::exists (exe) && QProcess::startDetached (exe, {url})) {ok = true; break;}
      }
#else
  ok = QProcess::startDetached ("microsoft-edge", {url}) || QProcess::startDetached ("msedge", {url});
#endif
  if (!ok) QDesktopServices::openUrl (QUrl {url});   // nessun errore: browser di sistema
  LOG_INFO ("EME: chat emechat.com aperta (" << url << (ok ? ", Edge esterno)" : ", browser di sistema)"));
}

// az/el Luna dal mio QTH, elevazione Luna del DX e Dgrd, via il motore astronomico (astrosub)
bool MainWindow::nbmMoonData (QString const& hisgrid, double * azMoon, double * elMoon, double * elDx, double * dgrd)
{
  auto const myGrid = m_config.my_grid ();
  if (myGrid.size () < 4 || hisgrid.size () < 4) return false;
  auto const t = QDateTime::currentDateTimeUtc ();
  int const nyear = t.date ().year (), month = t.date ().month (), nday = t.date ().day ();
  double const uth = t.time ().hour () + t.time ().minute () / 60.0 + t.time ().second () / 3600.0;
  double azsun, elsun, azmoon, elmoon, azmoondx, elmoondx, ramoon, decmoon, dgrd_, poloffset, xnr, techo, width1, width2;
  int ntsky, ndop, ndop00, ephemeris_result;
  auto const jpleph = m_config.data_dir ().absoluteFilePath ("JPLEPH");
  auto myg = (myGrid + "      ").left (6).toLatin1 ();
  auto hisg = (hisgrid + "      ").left (6).toLatin1 ();
  astrosub (nyear, month, nday, uth, 144100000.0,
            myg.data (), hisg.data (), false, 0.0, 0.0,
            &azsun, &elsun, &azmoon, &elmoon, &azmoondx, &elmoondx, &ntsky,
            &ndop, &ndop00, &ramoon, &decmoon, &dgrd_, &poloffset, &xnr, false, &techo, &width1, &width2,
            false, nullptr, jpleph.toLocal8Bit ().constData (), &ephemeris_result);
  if (azMoon) *azMoon = azmoon;
  if (elMoon) *elMoon = elmoon;
  if (elDx) *elDx = elmoondx;
  if (dgrd) *dgrd = dgrd_;
  return true;
}

void MainWindow::nbmEmeWindow ()
{
  if (m_operatingFrequency.rx () < 50000000)
    {
      QMessageBox::information (this, tr ("EME"),
        tr ("EME is for 50 MHz and up."));
      return;
    }
  if (m_nbmEmeWin) {m_nbmEmeWin->show (); m_nbmEmeWin->raise (); nbmEmeRefresh (); return;}
  auto * dlg = new QDialog {this, Qt::Window};
  m_nbmEmeWin = dlg;
  dlg->setAttribute (Qt::WA_DeleteOnClose);
  dlg->setWindowTitle (tr ("EME – common Moon window"));
  dlg->resize (640, 440);
  auto * v = new QVBoxLayout {dlg};
  auto * head = new QHBoxLayout;
  auto * title = new QLabel {QString {"\U0001f319 "} + tr ("Moon window and degradation on the stations seen on the band"), dlg};
  title->setObjectName ("nbmCardTitle");
  head->addWidget (title);
  head->addStretch (1);
  v->addLayout (head);
  auto * table = new QTableWidget {0, 6, dlg};
  m_nbmEmeTable = table;
  // niente Dgrd qui (richiesta IC8TEM 3/12): la Dgrd resta alla finestra Dati astronomici nativa
  table->setHorizontalHeaderLabels ({tr ("Call"), tr ("Loc"), tr ("Az°"), tr ("El°"), tr ("DX El°"), tr ("Moon")});
  table->setEditTriggers (QAbstractItemView::NoEditTriggers);
  table->setSelectionBehavior (QAbstractItemView::SelectRows);
  table->setSortingEnabled (true);
  table->verticalHeader ()->setVisible (false);
  table->horizontalHeader ()->setSectionResizeMode (0, QHeaderView::Stretch);
  connect (table, &QTableWidget::cellDoubleClicked, this, [this, table] (int r, int) {
      auto * it = table->item (r, 0);
      if (it) ui->dxCallEntry->setText (it->text ());
    });
  v->addWidget (table, 1);
  auto * row = new QHBoxLayout;
  auto * chat = new QPushButton {tr ("Open EME chat (Edge)"), dlg};
  connect (chat, &QPushButton::clicked, this, [this] {nbmEmeChat ();});
  auto * refresh = new QPushButton {tr ("Refresh"), dlg};
  connect (refresh, &QPushButton::clicked, this, [this] {nbmEmeRefresh ();});
  row->addWidget (chat);
  row->addStretch (1);
  row->addWidget (refresh);
  v->addLayout (row);
  if (!m_nbmEmeTimer)
    {
      m_nbmEmeTimer = new QTimer {this};
      m_nbmEmeTimer->setInterval (60000);
      connect (m_nbmEmeTimer, &QTimer::timeout, this, [this] {if (m_nbmEmeWin) nbmEmeRefresh ();});
    }
  connect (dlg, &QObject::destroyed, this, [this] {if (m_nbmEmeTimer) m_nbmEmeTimer->stop ();});
  m_nbmEmeTimer->start ();
  nbmEmeRefresh ();
  dlg->show ();
}

// riempie la tabella EME dagli spot recenti (cluster) su VHF+, con il locatore
void MainWindow::nbmEmeRefresh ()
{
  if (!m_nbmEmeTable) return;
  auto * table = m_nbmEmeTable.data ();
  auto const now = QDateTime::currentDateTimeUtc ();
  QStringList seen;
  struct Row {QString call, grid; double az, el, dx; bool common;};
  QList<Row> rows;
  for (auto const& s : m_nbmSpots)   // UTC, kHz, DX, Loc, commento, spotter, banda, modo
    {
      auto const utc = s.value (0).toDateTime ();
      auto const dx = s.value (2).toString ();
      auto const grid = s.value (3).toString ();
      auto const band = s.value (6).toString ();
      if (grid.size () < 4 || dx.isEmpty ()) continue;
      if (utc.isValid () && utc.secsTo (now) > 1800) continue;        // ultimi 30 min
      if (!(band == "6m" || band == "2m" || band == "70cm" || band == "23cm")) continue;
      if (s.value (8).toString () == QLatin1String {"POTA"}) continue;   // voce 154: gli attivatori POTA non sono EME
      if (seen.contains (dx)) continue;
      seen << dx;
      double az = 0, el = 0, dxEl = 0;
      if (!nbmMoonData (grid, &az, &el, &dxEl, nullptr)) continue;
      rows << Row {dx, grid, az, el, dxEl, el > 0 && dxEl > 0};
    }
  table->setSortingEnabled (false);
  table->setRowCount (rows.size ());
  int r = 0;
  for (auto const& x : rows)
    {
      auto mk = [] (QString const& t) {auto * it = new QTableWidgetItem {t}; return it;};
      auto mkNum = [] (int n) {auto * it = new QTableWidgetItem; it->setData (Qt::DisplayRole, n); it->setTextAlignment (Qt::AlignCenter); return it;};
      table->setItem (r, 0, mk (x.call));
      table->setItem (r, 1, mk (x.grid));
      table->setItem (r, 2, mkNum (int (x.az + 0.5)));
      table->setItem (r, 3, mkNum (int (x.el + 0.5)));
      table->setItem (r, 4, mkNum (int (x.dx + 0.5)));
      auto * moon = new QTableWidgetItem {x.common ? QStringLiteral ("✓") : QString {}};
      moon->setTextAlignment (Qt::AlignCenter);
      if (x.common) {moon->setForeground (QColor {0x27, 0xae, 0x60}); moon->setToolTip (tr ("both stations see the Moon now"));}
      table->setItem (r, 5, moon);
      ++r;
    }
  table->setSortingEnabled (true);
  table->resizeColumnsToContents ();
  table->horizontalHeader ()->setSectionResizeMode (0, QHeaderView::Stretch);
}
