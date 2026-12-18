//---------------------------------------------------------- MainWindow
#include "mainwindow.h"
#include "Audio/NbmTxDumpFilter.hpp"   // voce 396
#include "NbmFsk441Seq.hpp"   // IC8TEM-Claude (11/12, voce 148): macro MS
#include "NbmBandRules.hpp"
#include "NbmRigServer.hpp"   // IC8TEM-Claude (16/12, voce 413): radio condivisa con altri programmi
#include "NbmTxLogIndex.hpp"   // IC8TEM-Claude (11/12, voce 180 = T1 #21)
#include "NbmTwoNonStd.hpp"   // IC8TEM-Claude (12/12, voce 261)
#include "NbmHostDialogs.hpp"
#include "NbmLogWindow.hpp"   // voce 405: refreshIfIdle dopo ogni QSO
#include "NbmListenOptions.hpp"   // voce 460: «Solo CQ/73» anche nella vista SWL
#include "NbmCallLists.hpp"
#include "NbmLazyAlloc.hpp"
#include "NbmCall3.hpp"
#include "NbmTestNoNet.hpp"   // voce 492: niente download in prova
#include "NbmFalseDecode.hpp"
#include "NbmMsPriori.hpp"   // IC8TEM-Claude (8/12, voce 23)
#include "NbmFsk441Seq.hpp"   // IC8TEM-Claude (11/12, voce 178): CW ID e QSY FSK441
#include "NbmG7.hpp"
#include "NbmGuiWatch.hpp"   // IC8TEM-Claude (17/12, voce 487): cane da guardia della finestra
#include "NbmMaLogic.hpp"
#include "NbmLogGuard.hpp"   // IC8TEM-Claude (9/12, voce 5 + V11): log all'RR73 e niente doppio log
#include "NbmGpu.hpp"
#include "NbmTheme.hpp"
#include "NbmStrips.hpp"
#include "NbmDecodeLoad.hpp"
#include <QThread>   // IC8TEM-Claude (11/12, voce 193): numero di core per gli avvisi Q65
#include <QPlainTextEdit>
#include <QScreen>
#include <QDialogButtonBox>
#include <QHeaderView>
#include "RoundRobinSelection.hpp"
#include "FastDecode.hpp"

#include <array>
#include <QAudio>
#include <QAudioOutput>
#include <QSound>
#include <QCoreApplication>
#include <cstring>
#include <cmath>
#include <iostream>
#include <limits>
#include <functional>
#include <algorithm>
#include <fftw3.h>
#include <QApplication>
#include <QClipboard>   // IC8TEM-Claude (4/12, da JTDX): nominativo DX negli appunti
#include <QStringListModel>
#include <QSettings>
#include <QKeyEvent>
#include <QPaintEvent>
#include <QWheelEvent>
#include <QProcessEnvironment>
#include <QSharedMemory>
#include <QFileDialog>
#include <QTextBlock>
#include <QProgressBar>
#include <QStyle>
#include <QLineEdit>
#include <QFocusEvent>
#include <QFocusFrame>
#include <QFrame>
#include <QWidget>
#include <QTabBar>
#include <QRegExpValidator>
#include <QRegExp>
#include <QRegularExpression>
#include <QDesktopServices>
#include <QNetworkAccessManager> // TCI
#include "NbmPskHeard.hpp"
#include "NbmLocatorVote.hpp"
#include "NbmPskValidate.hpp"
#include "logbook/DirectedCq.hpp"
#include <QNetworkRequest> // TCI
#include <QNetworkReply> // TCI
#include <QUrl>
#include <QStandardPaths>
#include <QDir>
#include <QDebug>
#include <QtConcurrent/QtConcurrentRun>
#include <QHostInfo>
#include <QMutexLocker>
#include <QVector>
#include <QCursor>
#include <QToolTip>
#include <QAction>
#include <QButtonGroup>
#include <QActionGroup>
#include <QSignalBlocker>
#include <QScopedValueRollback>
#include <QMetaMethod>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSplashScreen>
#include <QUdpSocket>
#include <QAbstractItemView>
#include <QInputDialog>
#include <QSound> // TCI
#include <QtMath> // TCI
#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
#include <QEventLoop>
#include <QMessageBox>
#include "Audio/FixtureSoundOutput.hpp"
#endif
#if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
#include <QRandomGenerator>
#endif

#include <memory>
#include <utility>
#include <vector>

#include "itoneAndicw.h" // TCI

#include "helper_functions.h"
#include "PerformanceTrace.hpp"
#include "revision_utils.hpp"
#include "nbm_build_info.h"   // V3: marca della build nel titolo (ufficiale/di prova/modificata + CI)
#include "Transceiver/NbmRigPassband.hpp"   // IC8TEM-Claude (11/12, voce 253)
#include "widgets/NbmAutoSeqRepeat.hpp"   // IC8TEM-Claude (10/12, voce 101): ripetizioni senza risposta
#include "widgets/NbmWaitPounce.hpp"      // voce 101: nbm::wp::selfShown per la tendina «CQ:»
#include "widgets/NbmRotator.hpp"
#include "widgets/NbmWideWatch.hpp"        // IC8TEM-Claude (16/12, voce 62 / T3): Segnalazioni DX dopo il QSO
#include "widgets/NbmLogUpload.hpp"
#include "widgets/NbmWavelogQueue.hpp"   // IC8TEM-Claude (10/12, voce 203)
#include "widgets/NbmApFilter.hpp"   // IC8TEM-Claude (5/12, filtro a priori, revisione)
#include "widgets/NbmQ65Presets.hpp"   // IC8TEM-Claude (11/12, voce 193): preimpostazioni Q65 per uso
#include "widgets/NbmEmeDt.hpp"     // IC8TEM-Claude (11/12, voce 192): DT sospetto in EME
#include "widgets/NbmQ65Eme.hpp"     // IC8TEM-Claude (10/12, voce 190, Q65 EME: RRR e Tx fino al 73)
#include "widgets/NbmDxccAlert.hpp"   // IC8TEM-Claude (9/12, voce 34)
#include "widgets/NbmDxccOnline.hpp"  // IC8TEM-Claude (11/12, voce 34 seguito): Club Log DXCC e Telegram
#include "qt_helpers.hpp"
#include "CompactButtonSize.hpp"
#include "FormColumnAlignment.hpp"
#include "Network/NetworkAccessManager.hpp"
#include "Network/DecodedTime.hpp"
#include "Audio/soundout.h"
#include "Audio/soundin.h"
#include "Audio/NbmSdrInput.hpp"
#include "Audio/NbmIcomLanAudio.hpp"
#include "Audio/AudioInputSource.hpp"
#include "Audio/RxAudioBufferPolicy.hpp"
#include "Modulator/Modulator.hpp"
#include "Detector/Detector.hpp"
#include "DecDataMutex.hpp"
#include "ShmemDecoderBackend.hpp"
#include "qmap/qmap_ipc.h"
#include "qmap/qmap_decode_record.h"
#include "qmap/qmap_click_policy.h"
#include "TxStartPolicy.hpp"
#include "WaitFeaturePolicy.hpp"
#include "ActiveStationList.hpp"
#include "widgets/SpecOpLabel.h"
#include "plotter.h"
#include "echograph.h"
#include "fastplot.h"
#include "fastgraph.h"
#include "otpgenerator.h"
#include "about.h"
#include "messageaveraging.h"
#include "activeStations.h"
#include "colorhighlighting.h"
#include "widegraph.h"
#include "NbmPingDisplay.hpp"
#include "widgets/NbmPingWav.hpp"   // IC8TEM-Claude (6/12, voce 9a)
#include "widgets/NbmMskDecoders.hpp"   // IC8TEM-Claude (6/12, voce 9c)
#include "widgets/NbmResources.hpp"
#include "lib/nbm_mscleaner.hpp"
#include "logqso.h"
#include "Decoder/decodedtext.h"
#include "Radio.hpp"
#include "models/Bands.hpp"
#include "Transceiver/TransceiverFactory.hpp"
#include "models/StationList.hpp"
#include "validators/LiveFrequencyValidator.hpp"
#include "Network/MessageClient.hpp"
#include "Network/NbmUdpId.hpp"
#include "Network/FoxVerifier.hpp"
#include "Network/wsprnet.h"
#include "signalmeter.h"
#include "HelpTextWindow.hpp"
#include "SampleDownloader.hpp"
#include "MultiSettings.hpp"
#include "validators/MaidenheadLocatorValidator.hpp"
#include "validators/CallsignValidator.hpp"
#include "validators/LiveCQCallsign.hpp"
#include "EqualizationToolsDialog.hpp"
#include "Network/LotWUsers.hpp"
#include "logbook/AD1CCty.hpp"
#include "models/FoxLog.hpp"
#include "models/CabrilloLog.hpp"
#include "FoxLogWindow.hpp"
#include "NbmDxped.hpp"   // IC8TEM-Claude (16/12, voce 402)
#include "CabrilloLogWindow.hpp"
#include "ExportCabrillo.h"
#include "EmeCabrilloDialog.hpp"
#include "SettingsGroup.hpp"
#include "Network/Cloudlog.hpp"
#include "ui_mainwindow.h"
#include "NbmMenuTips.hpp"
#include "qmap/decode_ipc.h"
#include "qmap/shared_memory_key.h"
#include "moc_mainwindow.cpp"
#include "MessageFilter.hpp"
#include "MessageFilterLogic.hpp"
#include "JttyMessages.hpp"
#include "PrefixSuffix.hpp"
#include "HelpText.hpp"
#include "HighlightingRules.hpp"
#include "Rr73Policy.hpp"
#include "Audio/WavInputLoader.hpp"
#include "Audio/WavFile.hpp"
#include "WSJTXLogging.hpp"
#include "Logger.hpp"
#include "FoxGuardBands.hpp"
#include "FoxOperatorActions.hpp"
#include "DecodedMessageReaction.hpp"
#include "DecodeOutputPlan.hpp"
#include "SuperFoxTxPlanner.h"
#include "widgets/QSYMessage.h"
#include "widgets/QSYMessageCreator.h"
#include "widgets/QSYMessageParser.h"
#include "widgets/qsymonitor.h"
#include "Network/eqsl.h"
#include "widgets/NbmWheelGuard.hpp"   // IC8TEM-Claude (16/12, voce 446): nbm::VolumeCauseScope
#include "widgets/NbmSavedFiles.hpp"   // IC8TEM-Claude (17/12, voce 458): pulizia dei file salvati
#include "widgets/NbmSpotQsy.hpp"      // IC8TEM-Claude (17/12, voce 459): spot con la TX armata
#include "widgets/NbmClockFix.hpp"
#include "widgets/NbmBandPill.hpp"   // IC8TEM-Claude (16/12, voce 453): pillola di banda -> frequenza per modo
#include "widgets/NbmTxWindow.hpp"   // IC8TEM-Claude (16/12, voce 455): dial TX vicina alla RX prima del PTT
#include "widgets/NbmJtdxLineOptions.hpp"   // IC8TEM-Claude (17/12, voce 465): TX interrotte, prefisso accanto al paese
#include "widgets/NbmDecodeBand.hpp"   // IC8TEM-Claude (17/12, voce 483 seguito): decodifica almeno fino a 4000 Hz
#include "widgets/NbmMshvEngine.hpp"   // voce 483 (seguito): stesso limite alla fase tardiva e al secondo canale SDR
#include "widgets/nbm_status_file.hpp"   // voce 134: nbmodes_status.txt per YA-ROT
#include "Audio/ShortPeriodDecodePolicy.hpp"

#define FCL fortran_charlen_t

// NBMODES-IC8TEM: stili dei pulsanti di banda e di modo, aggiornati dal tema (vedi applyApplicationStyle)
static QString g_nbmIdle {"QPushButton {background-color: #e1e1e1; border: 1px solid #adadad; border-radius: 0px; padding: 3px; outline: none;}"};
static QString g_nbmIdleDark {"QPushButton {background-color: #505F69; border: 1px solid #32414B; color: #F0F0F0; border-radius: 4px; padding: 3px; outline: none;}"};
static QString g_nbmSel {"QPushButton {background-color: #00ff00; color: #000000; border: 1px solid #32414B; border-radius: 5px; padding: 3px; outline: none;}"};
// IC8TEM-Claude (8/12): la banda e il modo scelti si vedono dallo stile del pulsante (g_nbmSel, come in WSJT-X),
// non dallo stato premuto: la tendina della banda nella barra in alto (vista compatta e MSHV) lo legge da qui
bool nbmIsSelectedPill (QWidget const * w) {return w && w->styleSheet () == g_nbmSel;}
// IC8TEM-Claude (5/12, tema scuro): stato «a riposo» del pulsante Nominativo DX (Wait & Call); grigio chiaro
// di WSJT-X sui temi chiari e su WSJT-X classico, colori del tema sui temi scuri (vedi applyApplicationStyle)
static QString g_nbmDxCallIdle {"background-color: #e1e1e1; color: #000000; border-color: #adadad;"};
static bool g_nbmDarkTheme {false};   // IC8TEM-Claude (5/12, tema scuro): tema NBMODES scuro attivo

extern "C" {
  void sfox_pack_(char* line, char* ckey, bool* more_cqs, bool* send_msg,
                  char* free_text_msg, qint8 xin[], int* pack_error,
                  FCL line_len, FCL ckey_len, FCL free_text_msg_len);
}

namespace {
  int const ReferenceSpectrumMeasureSeconds = 7;
  // Bit 7 is unused by the legacy nexp_decode contest packing.
  int constexpr q65PileupDecodeFlag = 1 << 7;

  QString decodeHeadingText(QString const& headings)
  {
    return headings.simplified();
  }

  QString decodeLineDescription(QString const& headings)
  {
    if (headings.isEmpty ()) return QString {"No column headings are shown."};
    return QString {"Columns: %1."}.arg (headings);
  }

  void set_style_sheet_if_changed(QWidget * widget, QString const& style_sheet)
  {
    if (widget->styleSheet() != style_sheet) widget->setStyleSheet(style_sheet);
  }

  void set_style_sheet_if_changed(QWidget& widget, QString const& style_sheet)
  {
    set_style_sheet_if_changed(&widget, style_sheet);
  }

  void set_button_style_state_if_changed(QWidget * widget, char const * state)
  {
    if (widget->property("wsjtxState").toString() != QLatin1String {state})
      {
        widget->setProperty("wsjtxState", state);
        widget->style()->unpolish(widget);
        widget->style()->polish(widget);
        widget->update();
      }
  }

  QRegularExpression const four_digit_regexp {"\\d\\d\\d\\d"};
  QRegularExpression const cq_or_qrz_message_regexp {"^(CQ|QRZ) "};
  QRegularExpression const leading_r_report_regexp {"^R(?!R73|RR)"};
  QRegularExpression const roger_ack_regexp {"^RR(?:R|73)$"};
  QRegularExpression const reply_cq_or_qrz_regexp {R"(^(CQ |CQDX |QRZ ))"};

  void clearFoxTxMessages()
  {
    foxcom_.nslots = 0;
    std::memset(foxcom_.i3bit, 0, sizeof foxcom_.i3bit);
    std::memset(foxcom_.cmsg, 0, sizeof foxcom_.cmsg);
  }

  struct SuperFoxTxMessage
  {
    int slot;
    QString text;
  };

  QVector<SuperFoxTxMessage> superFoxTxMessages()
  {
    int constexpr maxFoxTxMessages = 5;
    int constexpr foxTxMessageChars = 37;
    // C index 38 is Fortran cmsg(n)(39:39), the SuperFox free-text flag.
    int constexpr superFoxFreeTextFlagIndex = 38;
    // foxgen_() appends SuperFox free text as an extra slot by mutating nslots.
    int const nslots = qBound(0, foxcom_.nslots, maxFoxTxMessages);
    QVector<SuperFoxTxMessage> messages;
    messages.reserve(nslots);

    for(int i = 0; i < nslots; i++) {
      char const * const row=foxcom_.cmsg[i];
      bool const freeTextRow = foxcom_.bSendMsg && i == nslots - 1 &&
          row[superFoxFreeTextFlagIndex] == '1';
      if(freeTextRow) continue;

      QString const text = QString::fromLatin1(row, foxTxMessageChars)
          .trimmed();
      if(text.isEmpty()) continue;
      messages.push_back({i + 1, text});
    }

    return messages;
  }

  int const SuperFoxReportMin = -18;
  int const SuperFoxReportMax = 12;
  int const SuperFoxHoundCallMax = 6;

  // Must match the SFOX_PACK_* parameters in lib/superfox/sfox_pack.f90.
  enum SuperFoxPackError {
    SuperFoxPackOk = 0,
    SuperFoxPackBadToken = 1,
    SuperFoxPackBadOtp = 2,
    SuperFoxPackBadCq = 3,
    SuperFoxPackBadCall = 4,
    SuperFoxPackBadReport = 5,
    SuperFoxPackBadFreeText = 6,
  };

  QString superFoxTxReport(QString report)
  {
    bool ok {false};
    int value = report.toInt(&ok);
    if(ok) {
      report=QString::number(qBound(SuperFoxReportMin,value,
                                    SuperFoxReportMax));
    }
    if(report.mid(0,1) != "-" and report.mid(0,1) != "+") report="+" + report;
    if(report.length()==2) report=report.mid(0,1) + "0" + report.mid(1,1);
    return report;
  }

  int superFoxPackError(QString const& message)
  {
    QByteArray line = message.left(120).leftJustified(120, ' ').toLatin1();
    QByteArray ckey = QByteArray {"0000000000"};
    QByteArray freeTextMsg(26, ' ');
    std::array<qint8, 50> xin {};
    bool moreCqs {false};
    bool sendMsg {false};
    int packError {0};

    sfox_pack_(line.data(), ckey.data(), &moreCqs, &sendMsg,
               freeTextMsg.data(), xin.data(), &packError,
               (FCL)line.size(), (FCL)ckey.size(), (FCL)freeTextMsg.size());
    return packError;
  }

  bool superFoxQueueableHound(QString const& foxBaseCall,
                              QString const& houndCall,
                              QString const& report)
  {
    // SuperFox Fox replies are staged through foxgen2/sfox_assemble, which
    // transmits the Hound as a 6-character base call in a c28 slot.
    QString const houndBaseCall = Radio::base_callsign(houndCall);
    if(houndBaseCall.length() > SuperFoxHoundCallMax) return false;
    QString const message = QString {"%1 %2 %3"}.arg(foxBaseCall,
        houndBaseCall, superFoxTxReport(report));
    return superFoxPackError(message) == SuperFoxPackOk;
  }
}

extern "C" {
  //----------------------------------------------------- C and Fortran routines

  bool stdmsg_(char const * msg, fortran_charlen_t);

  void symspec_(struct dec_data *, int* k, int* nsps, int* ingain,
                bool* bLowSidelobes, int* minw, float* px, float s[], float* df3,
                int* nhsym, int* npts8, float *m_pxmax, int* npct);

  void hspec_(short int d2[], int* k, int* nutc0, int* ntrperiod, int* nrxfreq, int* ntol,
              bool* bmsk144, bool* btrain, double const pcoeffs[], int* ingain,
              char const * mycall, char const * hiscall, bool* bshmsg, bool* bswl,
              char const * ddir, float green[],
              float s[], int* jh, float *pxmax, float *rmsNoGain, char line[],
              fortran_charlen_t, fortran_charlen_t, fortran_charlen_t, fortran_charlen_t);

  void gen_echocall_(char* basecall, int itone[], fortran_charlen_t);

  void genft8_(char* msg, int* i3, int* n3, char* msgsent, char ft8msgbits[],
               int itone[], fortran_charlen_t, fortran_charlen_t);

  void genft4_(char* msg, int* ichk, char* msgsent, char ft4msgbits[], int itone[],
               fortran_charlen_t, fortran_charlen_t);

  void genfst4_(char* msg, int* ichk, char* msgsent, char fst4msgbits[],
                 int itone[], int* iwspr, fortran_charlen_t, fortran_charlen_t);

  void gen_ft8wave_(int itone[], int* nsym, int* nsps, float* bt, float* fsample, float* f0,
                    float xjunk[], float wave[], int* icmplx, int* nwave);

  void gen_ft4wave_(int itone[], int* nsym, int* nsps, float* fsample, float* f0,
                    float xjunk[], float wave[], int* icmplx, int* nwave);

  void gen_fst4wave_(int itone[], int* nsym, int* nsps, int* nwave, float* fsample,
                       int* hmod, float* f0, int* icmplx, float xjunk[], float wave[]);

  void genwave_(int itone[], int* nsym, int* nsps, int* nwave, float* fsample,
                double* toneSpacing, float* f0, int* icmplx, float xjunk[], float wave[]);

  void gen4_(char* msg, int* ichk, char* msgsent, int itone[],
               int* itext, fortran_charlen_t, fortran_charlen_t);

  void gen9_(char* msg, int* ichk, char* msgsent, int itone[],
               int* itext, fortran_charlen_t, fortran_charlen_t);

  void genmsk_128_90_(char* msg, int* ichk, char* msgsent, int itone[], int* itype,
                      fortran_charlen_t, fortran_charlen_t);

  void gen65(char* msg, int* ichk, char msgsent[], int itone[], int* itext);

  void gen_cw_wave_(char const * msg, int* ifreq, float wave[], fortran_charlen_t);

  void genq65_(char* msg, int* ichk, char* msgsent, int itone[],
              int* i3, int* n3, int* iflag, fortran_charlen_t, fortran_charlen_t);

  void genwspr_(char* msg, char* msgsent, int itone[], fortran_charlen_t, fortran_charlen_t);

  void azdist_(char* MyGrid, char* HisGrid, double* utch, int* nAz, int* nEl,
               int* nDmiles, int* nDkm, int* nHotAz, int* nHotABetter,
               fortran_charlen_t, fortran_charlen_t);

  void morse_(char* msg, int* icw, int* ncw, fortran_charlen_t);

  void wspr_downsample_(short int d2[], int* k);

  int savec2_(char const * fname, int* TR_seconds, double* dial_freq, fortran_charlen_t);

  void save_echo_params_(int* ndoptotal, int* ndop, int* nfrit, float* f1, float* fspread,
                         int* toneSpacing, volatile int itone[], short id2[], int* idir);

  void avecho_( short id2[], int* dop, int* nfrit, int* nauto, int* navg,
                int* nqual, float* f1, float* level, float* sigdb, float* snr, float* dfreq,
                float* width, bool* bDiskData, bool* bEchoCall, char const * txcall,
                char rxcall[], FCL len1, FCL len2);

  void degrade_snr_(short d2[], int* n, float* db, float* bandwidth);

  void refspectrum_(short int d2[], int* ninput, bool* bclearrefspec,
                    bool* brefspec, bool* buseref, const char* c_fname, fortran_charlen_t);

  void freqcal_(short d2[], int* k, int* nkhz,int* noffset, int* ntol,
                char line[], fortran_charlen_t);

  void calibrate_(char const * data_dir, int* iz, double* a, double* b, double* rms,
                  double* sigmaa, double* sigmab, int* irc, fortran_charlen_t);

  void foxgen_(bool* bSuperFox, char const * fname, FCL len);

  void sfox_wave_gfsk_();

  void sftx_sub_(char const * otp_key, int* pack_error, FCL len1);

  void plotsave_(float swide[], int* m_w , int* m_h1, int* irow);

  void chk_samples_(int* m_ihsym,int* k, int* m_hsymStop);

  void get_q3list_(char* fname, bool* bDiskData, int* capacity, int* nlist, char* list, FCL len1, FCL len2);

  void rm_q3list_(char* fname, char* callsign, FCL len1, FCL len2);

  void jpl_setup_(char* fname, FCL len);
}
QList<FoxVerifier *> m_verifications;
int volatile itone[MAX_NUM_SYMBOLS];   //Audio tones for all Tx symbols
int volatile itone0[MAX_NUM_SYMBOLS];  //Dummy array, data not actually used
int volatile icw[NUM_CW_SYMBOLS];      //Dits for CW ID
dec_data_t& dec_data = *nbm::lazy_zero_new<dec_data_t> ();   // NBMODES-IC8TEM: pagine a zero su richiesta

int outBufSize;
int rc;
qint32  g_iptt {0};
wchar_t buffer[256];
float fast_green[703];
float fast_green2[703];
float fast_s[44992];                                    //44992=64*703
float fast_s2[44992];
int   fast_jh {0};
int   fast_jhpeak {0};
int   fast_jh2 {0};
int narg[15];
QVector<QColor> g_ColorTbl;

using SpecOp = Configuration::SpecialOperatingActivity;

bool blocked = false;
bool m_displayBand = false;
bool wait_and_call = false;
bool no_wait_and_call = false;
bool no_a7_decodes = false;

bool keep_msk144_frequency = false;
bool msk144qsy = false;
bool keep_last_tx_label = false;
int m_Nslots0 {1};
int m_TxFreqFox {300};
bool not_erase = false;
bool first_Fox_alert = true;
bool second_Fox_alert = true;
bool no_Fox_alert = false;
bool pounce = false;
bool filtered = false;
bool ignored = false;
bool keepTx5 = false;
bool no_logging = false;
bool BlankLineInserted = false;
bool m_txing;
bool HoldTxFreqStatus;
bool m_band_changed = false;
bool m_muted = false;
bool no_decodes_to_UDP = false;
bool rigFailed = false;
bool programStart = true;
int m_msk144_tr {30};
int m_msk144_tr2 {30};
int m_msk144_tr6 {15};
QString txLog;
QString ignoreList;
QString ALLCALL7 = "";
QString m_hisCall0 = "";
QString earlyDecodes = "";  //ft8md

// IC8TEM-Claude (17/12, voce 487): avvisi modali aperti (uno alla volta, vedi write_all); azzerati in ~MainWindow
static bool nbm_all_box_open = false;
static bool nbm_tx_box_open = false;
QSharedMemory mem_qmap;                     //Memory segment to be shared (optionally) with QMAP
QMapDecodeBlock qmapcom {};
QMapSharedMemory * ipc_qmap {nullptr};
bool qmap_decoder_region_available {false};
bool qmap_click_mailbox_available {false};

namespace
{
  Radio::Frequency constexpr default_frequency {14074000};
  auto quint32_max = std::numeric_limits<quint32>::max ();
  constexpr int standard_messages_tab_index {0};
  constexpr int fox_queue_tab_index {1};
  constexpr int default_tx_audio_buffer_frames {-1}; // lets Qt decide
  // Type 5 EU VHF messages carry an 11-bit serial number.
  constexpr int eu_vhf_type5_serial_max {2047};
  constexpr int default_serial_number_max {4095};

  bool message_is_73 (int type, QStringList const& msg_parts)
  {
    return type >= 0
      && (((type < 6 || 7 == type)
           && (msg_parts.contains ("73") || msg_parts.contains ("RR73")))
          || (type == 6 && !msg_parts.filter ("73").isEmpty ()));
  }

  int ms_minute_error ()
  {
    auto const& now = QDateTime::currentDateTimeUtc ();
    auto const& time = now.time ();
    auto second = time.second ();
    return now.msecsTo (now.addSecs (second > 30 ? 60 - second : -second)) - time.msec ();
  }
}

QRegExp const MainWindow::message_alphabet {"[- @A-Za-z0-9+./?#<>;$]*"};
QRegularExpression const MainWindow::grid_regexp {Radio::decoded_grid_pattern()};
QRegularExpression const MainWindow::non_r_db_regexp {"\\A[-+]{1}[0-9]{1,2}\\z"};
constexpr int MainWindow::MaxActiveStationRows;
constexpr int MainWindow::MaxQ65PileupCallers;

//--------------------------------------------------- MainWindow constructor
MainWindow::MainWindow(QDir const& temp_directory,
                       MultiSettings * multi_settings, DecoderIpc::Session& decoderSession,
                       unsigned downSampleFactor,
                       QSplashScreen * splash, QProcessEnvironment const& env,
                       bool automated_test,
                       QString base_style_sheet,
                       std::unique_ptr<AudioInputSource> audio_input_source,
                       std::unique_ptr<AudioOutputSink> sound_output,
                       QString decoder_data_path,
#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
                       std::unique_ptr<DecoderBackend> decoder_backend,
#endif
                       QWidget *parent) :
  MultiGeometryWidget {parent},
  m_startup_trace_run {PerformanceTrace::current_run ()},
  m_env {env},
  m_network_manager {this},
  m_valid {true},
  m_splash {splash},
  m_revision {revision ()},
  m_automated_test {automated_test},
  m_multi_settings {multi_settings},
  m_configurations_button {0},
  m_settings {multi_settings->settings ()},
  m_base_style_sheet {std::move (base_style_sheet)},
  ui(new Ui::MainWindow),
  m_config {&m_network_manager, temp_directory, m_settings, &m_logBook, this},
  m_decoderDataDir {decoder_data_path.isEmpty ()
                    ? m_config.data_dir () : QDir {decoder_data_path}},
  m_logBook {&m_config},
  m_cloudlog {&m_config, &m_network_manager},
  m_WSPR_band_hopping {m_settings, &m_config, this},
  m_rigErrorMessageBox {MessageBox::Critical, tr ("Rig Control Error")
      , MessageBox::Cancel | MessageBox::Ok | MessageBox::Retry},
  m_wideGraph (new WideGraph(m_settings)),
  m_echoGraph (new EchoGraph(m_settings)),
  m_fastGraph (new FastGraph(m_settings)),
  // no parent so that it has a taskbar icon
  m_logDlg (new LogQSO (program_title (), m_settings, &m_config, &m_logBook, nullptr)),
  m_dialFreqRxWSPR {0},
  m_detector {new Detector {RX_SAMPLE_RATE, double(NTMAX), downSampleFactor}},
  m_FFTSize {6192 / 2},         // conservative value to avoid buffer overruns
  m_soundInput {audio_input_source
                ? audio_input_source.release ()
                : static_cast<AudioInputSource *> (new nbm::IcomLanAudioInput)},   // voce 68: SDR, scheda o Icom LAN
  m_modulator {new Modulator {TX_SAMPLE_RATE, NTMAX}},
  m_jttyTxQueue {new TxAudioQueue},
  m_jttyTxStream {new JttyTxStream {*m_jttyTxQueue}},
  m_soundOutput {sound_output ? sound_output.release () : new nbm::IcomLanAudioOutput},   // voce 68
  m_tx_audio_buffer_frames {0},
  m_msErase {0},
  m_secBandChanged {0},
  m_msDecStarted {0}, //ft8md
  m_operatingFrequency {default_frequency},
  m_freqNominalPeriod {0},
  m_mslastTX {0},	  //ft8md
  m_nlasttx {0},		//ft8md
  m_lapmyc {0},		  //ft8md
  m_reverse_Doppler {"1" == env.value ("WSJT_REVERSE_DOPPLER", "0")},
  m_tRemaining {0.},
  m_TRperiod {60.0},
  m_DTtol {3.0},
  m_waterfallAvg {1},
  m_ntx {1},
  m_gen_message_is_cq {false},
  m_send_RR73 {false},
  m_ncandthin {100}, 	//ft8md
  m_nFT8Cycles {3},     //ft8md
  m_nFT8RXfSens {3}   , //ft8md
  m_ft8threads {0},     //ft8md
  m_ft8Sensitivity {3}, //ft8md
  m_ft8DecoderStart {3}, //ft8md
  m_nsecBandChanged {0},//ft8md
  m_nFT4depth {3},		//ft8md
  m_sec0 {-1},
  m_RxLog {1},      //Write Date and Time to RxLog
  m_nutc0 {999999},
  m_tx {0},
  m_mslastMon {0},
  m_delay {0},
  m_inGain {0},
  m_secID {0},
  m_idleMinutes {0},
  m_nSubMode {0},
  m_nclearave {1},
  m_nWSPRdecodes {0},
  m_k0 {9999999},
  m_nPick {0},
  m_frequency_list_fcal_iter {m_config.frequencies ()->begin ()},
  m_nTx73 {0},
  m_position {0},
  m_btxok {false},
  m_diskData {false},
  m_loopall {false},
  m_txFirst {false},
  m_auto {false},
  m_restart {false},
  m_generated_message_error {false},
  m_startAnother {false},
  m_skipTx1 {false}, //ft8md
  m_filter {false}, //ft8md
  m_agcc {false}, //ft8md
  m_hint {true}, //ft8md
  m_multithreadFT8 (true), //ft8md  NBMODES-IC8TEM: decoder FT8 multithread (JTDX) di default
  m_houndMode {false},		//ft8md
  m_commonFT8b {true},		//ft8md
  m_manualDecode (false), //ft8md
  m_modeChanged {false},  //ft8md
  m_multInst {false}, //ft8md
  m_saveDecoded {false},
  m_saveAll {false},
  m_widebandDecode {false},
  m_dataAvailable {false},
  m_bDecoded {false},
  m_sentFirst73 {false},
  m_tci_mod_active {false},  // TCI
  m_tci {false},  // TCI
  m_tci_audio {false},  // TCI
  m_tci_tx_audio {false},
  m_currentMessageType {-1},
  m_lastMessageType {-1},
  m_bShMsgs {false},
  m_bSWL {false},
  m_grid6 {false},
  m_bTxTime {false},
  m_bSimplex {false},
  m_bEchoTxOK {false},
  m_bTransmittedEcho {false},
  m_bEchoTxed {false},
  m_bFast9 {false},
  m_bFastDecodeCalled {false},
  m_bDoubleClickAfterCQnnn {false},
  m_bRefSpec {false},
  m_bClearRefSpec {false},
  m_bTrain {false},
  m_bAutoReply {false},
  m_lastloggedcall {""},
  m_QSOProgress {CALLING},
  m_ihsym {0},
  m_nzap {0},
  m_px {0.0},
  m_iptt0 {0},
  m_btxok0 {false},
  m_nsendingsh {0},
  m_onAirFreq0 {0.0},
  m_first_error {true},
  tx_status_label {tr ("Receiving")},
  wsprNet {new WSPRNet {this}},
  Eqsl {new EQSL {this}},
  m_baseCall {Radio::base_callsign (m_config.my_callsign ())},
  m_appDir {QApplication::applicationDirPath ()},
  m_cqStr {""},
  m_palette {"Linrad"},
  m_mode {"FT8"},
  m_rpt {"-15"},
  m_pfx {Radio::PrefixSuffix::type1Prefixes()},
  m_sfx {Radio::PrefixSuffix::type1Suffixes()},
  m_decoderBackend {
#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
    decoder_backend ? std::move (decoder_backend) :
#endif
    std::make_unique<ShmemDecoderBackend> (decoderSession, dec_data, dec_data_mutex ())},
  m_downSampleFactor (downSampleFactor),
  m_audioThreadPriority (QThread::HighPriority),
  m_splitMode {false},
  m_monitoring {false},
  m_tx_when_ready {false},
  m_transmitting {false},
  m_tune {false},
  m_tx_watchdog {false},
  m_jttyTxRequestId {0},
  m_jttyEnqueueId {0},
  m_block_pwr_tooltip {false},
  m_PwrBandSetOK {true},
  m_toneSpacing {0.},
  // IC8TEM-Claude (11/12, IW1DQS: «flusso di dati su porta 2237 con messa a log automatica non giunge a easylog»):
  // con «Presentati come WSJT-X» il nome del client UDP e' «WSJT-X» (piu' l'eventuale « - <rig>»)
  m_messageClient {new MessageClient {nbm::udpClientId (QApplication::applicationName (), m_config.udp_id_wsjtx ()),
        version (), revision (),
        m_config.udp_server_name (), m_config.udp_server_port (),
        m_config.udp_interface_names (), m_config.udp_TTL (),
        this}},
  m_psk_Reporter {&m_config, QString {QStringLiteral ("NBMODES-IC8TEM v" NBM_VERSION_STR " ") + m_revision}.simplified()},
  m_manual {&m_network_manager},
  m_block_udp_status_updates {false},
  m_useDarkStyle {false}
{
  PerformanceTrace::milestone (m_startup_trace_run, "mainwindow.members_ready");
  PerformanceTrace::Phase ui_initialize {m_startup_trace_run, "mainwindow.ui_initialize"};
  programStart = true;
  qApp->setFont (m_config.text_font ());
  ui->setupUi(this);
  ui->pbBestSP->setStatusTip (ui->pbBestSP->accessibleDescription ());
  updateJttySendButton ();
  ui->Tx_Message->setToolTip (tr ("Ctrl+K sends now (one-shot). Alt+J starts a live session that keeps sending as you type, until Alt+K signs off. Ctrl+Shift+K clears the box. Ctrl+H inserts a chat opener. Ctrl+Up and Ctrl+Down recall earlier overs. Ctrl+= and Ctrl+- change the JTTY font size; Ctrl+0 restores it."));
  ui->Tx_Message->installEventFilter (this);
#ifdef Q_OS_MAC
  // Qt maps the Command key to ControlModifier on macOS, so the shortcut is Cmd+right-click there
  ui->q65Button->setToolTip (tr ("<html><head/><body><p>Switch to Q65 mode.<br> Cmd+right-click to switch to Q65 Pileup mode.</p></body></html>"));
#endif
  configureModeControlsLayout ();
  // A non-editable QComboBox always left-aligns its closed-box text, so fake a
  // centered "label" via a read-only editable line edit; the dropdown list's
  // own item text needs its alignment set separately (item textAlignment isn't
  // a supported .ui property for QComboBox the way it is for list/table items).
  ui->comboBoxJttyStyle->setEditable (true);
  ui->comboBoxJttyStyle->lineEdit ()->setReadOnly (true);
  ui->comboBoxJttyStyle->lineEdit ()->setAlignment (Qt::AlignCenter);
  connect (ui->Tx_Message, &QPlainTextEdit::textChanged, this,
           &MainWindow::guardJttyLiveEntryLock);
  connect (ui->Tx_Message, &QPlainTextEdit::textChanged, this,
           &MainWindow::autoAdvanceJttyLiveEntry);
  connect (ui->Tx_Message, &QPlainTextEdit::textChanged, this,
           &MainWindow::updateJttyLiveEntryFrameLabel);
  connect (ui->Tx_Message, &QPlainTextEdit::textChanged, this, [this] {
    if (!m_jttyRecalling) m_jttyTxHistory.endRecall ();
  });
  m_jttyAutoAdvanceIdleTimer.setSingleShot (true);
  connect (&m_jttyAutoAdvanceIdleTimer, &QTimer::timeout, this,
           &MainWindow::idleFlushJttyLiveEntry);
  // Acceptance leaves the span in m_jttyLiveEntryPending; only jttyTextCompleted (below) removes it.
  connect (this, &MainWindow::jttyTextCompleted, this, [this] (qint64 requestId) {
    for (int i = 0; i < m_jttyLiveEntryPending.size (); ++i) {
      if (m_jttyLiveEntryPending[i].requestId == requestId) {
        m_jttyLiveEntryFramesSent += m_jttyLiveEntryPending[i].totalFrames;
        m_jttyLiveEntryPending.remove (i);
        m_guardingJttyLiveEntryLock = true;
        applyJttyLiveEntryFormatting ();
        m_guardingJttyLiveEntryLock = false;
        updateJttyLiveEntryFrameLabel ();
        break;
      }
    }
  });
  connect (this, &MainWindow::jttyTextRejected, this,
            [this] (qint64 requestId, JttyTxRejectReason) {
    for (int i = 0; i < m_jttyLiveEntryPending.size (); ++i) {
      if (m_jttyLiveEntryPending[i].requestId != requestId) continue;
      auto const entry = m_jttyLiveEntryPending[i];
      bool const heardOnAir = m_jttyRequestsOnAir.contains (requestId);
      m_jttyLiveEntryPending.remove (i);
      // Audio already played: leave it committed, or the next over repeats it.
      if (heardOnAir) break;
      // Only the most recently committed span can be cleanly reopened for editing.
      if (entry.end == m_jttyLiveEntryCommitted) {
        m_guardingJttyLiveEntryLock = true;
        m_jttyLiveEntryCommitted = entry.start;
        applyJttyLiveEntryFormatting ();
        m_guardingJttyLiveEntryLock = false;
      }
      break;
    }
  });
  m_tx_message_button_group = new QButtonGroup {this};
  m_tx_message_button_group->addButton (ui->txrb1, 1);
  m_tx_message_button_group->addButton (ui->txrb2, 2);
  m_tx_message_button_group->addButton (ui->txrb3, 3);
  m_tx_message_button_group->addButton (ui->txrb4, 4);
  m_tx_message_button_group->addButton (ui->txrb5, 5);
  m_tx_message_button_group->addButton (ui->txrb6, 6);
  m_main_window_focus_frame = new QFocusFrame {this};
  m_main_window_focus_frame->hide ();
  m_message_selector_focus_frame = new QFrame {ui->tabWidget->tabBar ()};
  m_message_selector_focus_frame->setAttribute (Qt::WA_TransparentForMouseEvents);
  m_message_selector_focus_frame->setStyleSheet (
    "QFrame { border: 2px solid #0a84ff; border-radius: 4px; background: transparent; }");
  m_message_selector_focus_frame->setGeometry (ui->tabWidget->tabBar ()->rect ());
  m_message_selector_focus_frame->hide ();
  setUnifiedTitleAndToolBarOnMac (true);
  createStatusBar();
  updateMainWindowAccessibility();
  registerMainWindowFocusControls();
  m_event_filter_ready = true;
  add_child_to_event_filter (this);
  ui->dxGridEntry->setValidator (new MaidenheadLocatorValidator {this});
  ui->dxCallEntry->setValidator (new CallsignValidator {this});
  ui->jttyCallEntry->setValidator (new CallsignValidator {this});
  ui->jttyNextCallEntry->setValidator (new CallsignValidator {this});
  connect (ui->jttyCallEntry, &QLineEdit::textEdited, ui->dxCallEntry, &QLineEdit::setText);
  connect (ui->jttyReceivedEntry, &QLineEdit::textChanged, this, [this] (QString const& text) {
    m_xRcvd = text.simplified ().toUpper ();
  });
  connect (ui->sbSerialNumber_2, QOverload<int>::of (&QSpinBox::valueChanged),
           this, &MainWindow::updateJttySentExchange);
  ui->leEchoMessage->setValidator (new CallsignValidator {this, false});
  ui->sbTR->values ({5, 10, 15, 30, 60, 120, 300, 900, 1800});
  ui->sbTR_FST4W->values ({120, 300, 900, 1800});
  ui->decodedTextBrowser->set_configuration (&m_config, true);
  ui->decodedTextBrowser2->set_configuration (&m_config);

  //Attach or create a memory segment to be shared with QMAP.
  auto const memSize=static_cast<int>(QMapSharedMemorySize);
  mem_qmap.setKey (qmap_decode_ipc::shared_memory_key ());
  if(!mem_qmap.attach()) mem_qmap.create(memSize);
  auto const mappedSize = mem_qmap.isAttached ()
    ? static_cast<std::size_t> (mem_qmap.size ()) : 0u;
  qmap_decoder_region_available = qmapDecoderRegionAvailable (mappedSize);
  qmap_click_mailbox_available = qmapClickMailboxAvailable (mappedSize);
  ipc_qmap = qmap_decoder_region_available
    ? static_cast<QMapSharedMemory *> (mem_qmap.data ()) : nullptr;
  if (ipc_qmap && mem_qmap.lock ()) {
    clearQMapSharedMemory (ipc_qmap, mappedSize);
    mem_qmap.unlock ();
  }

  // Closedown.
  connect (ui->actionExit, &QAction::triggered, this, &QMainWindow::close);

  // parts of the rig error message box that are fixed
  m_rigErrorMessageBox.setInformativeText (tr ("Do you want to reconfigure the radio interface?"));
  m_rigErrorMessageBox.setDefaultButton (MessageBox::Ok);

  // start audio thread and hook up slots & signals for shutdown management
  // these objects need to be in the audio thread so that invoking
  // their slots is done in a thread safe way
  Q_ASSERT (!m_soundInput->parent ());
  m_soundOutput->moveToThread (&m_audioThread);
  m_modulator->moveToThread (&m_audioThread);
  m_jttyTxStream->moveToThread (&m_audioThread);
  m_soundInput->moveToThread (&m_audioThread);
  m_detector->moveToThread (&m_audioThread);
  bool ok;
  auto buffer_size = env.value ("WSJT_RX_AUDIO_BUFFER_FRAMES", "0").toInt (&ok);
  m_rx_audio_buffer_frames_override = ok ? buffer_size : 0;
  buffer_size = env.value ("WSJT_TX_AUDIO_BUFFER_FRAMES", "0").toInt (&ok);
  m_tx_audio_buffer_frames = ok && buffer_size ? buffer_size : default_tx_audio_buffer_frames;

  // hook up sound output stream slots & signals and disposal
  connect (this, &MainWindow::initializeAudioOutputStream, m_soundOutput, &AudioOutputSink::setFormat);
  connect (m_soundOutput, &AudioOutputSink::error, this, &MainWindow::showSoundOutError);
  // connect (m_soundOutput, &AudioOutputSink::status, this, &MainWindow::showStatusMessage);
  connect (this, &MainWindow::outAttenuationChanged, m_soundOutput, &AudioOutputSink::setAttenuation);
  connect (&m_audioThread, &QThread::finished, m_soundOutput, &QObject::deleteLater);

  // hook up Modulator slots and disposal
  connect (this, &MainWindow::transmitFrequency, m_modulator, &Modulator::setFrequency);
  connect (this, &MainWindow::endTransmitMessage, m_modulator, &Modulator::stop);
  connect (this, &MainWindow::tune, m_modulator, &Modulator::tune);
  connect (this, &MainWindow::sendMessage, m_modulator, &Modulator::start,
           Qt::QueuedConnection);
  connect (m_modulator, &Modulator::txSourceCommitted,
           this, &MainWindow::recordTxSourceCommit, Qt::QueuedConnection);
#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
  connect (m_modulator, &Modulator::constrainedStartDecided,
           this, [this] (qint64 sessionId, qint64 generation,
                         qint64 windowOpenMs,
                         bool accepted, qint64 actualStartMs) {
             if (sessionId != m_liveAudioTestFt8StartSessionId
                 || generation != m_liveAudioTestFt8StartGeneration)
               {
                 return;
               }
             m_liveAudioTestFt8StartSessionId = -1;
             m_liveAudioTestFt8StartGeneration = -1;
             if (!accepted)
               {
                 m_tx_when_ready = false;
                 ptt1Timer.stop ();
                 stopTx ();
               }
             Q_EMIT liveAudioTestFt8TransmitStartDecided (
               sessionId, generation, windowOpenMs, accepted, actualStartMs);
           }, Qt::QueuedConnection);
#endif
  connect (m_soundOutput, &AudioOutputSink::rawTxPlayoutSnapshot,
           this, &MainWindow::recordRawTxPlayout, Qt::QueuedConnection);
  connect (&m_audioThread, &QThread::finished, m_modulator, &QObject::deleteLater);

  // hook up the JTTY async transmit stream slots and disposal
  connect (this, &MainWindow::startJttyStream, m_jttyTxStream, &JttyTxStream::start,
           Qt::QueuedConnection);
  connect (m_jttyTxStream, &JttyTxStream::txSourceCommitted,
           this, &MainWindow::recordTxSourceCommit, Qt::QueuedConnection);
  connect (this, &MainWindow::endJttyStream, m_jttyTxStream, &JttyTxStream::stop);
  connect (this, &MainWindow::clearJttyStream, m_jttyTxStream,
           &JttyTxStream::clearQueue, Qt::QueuedConnection);
  connect (this, &MainWindow::enqueueJttyStream, m_jttyTxStream,
           &JttyTxStream::queuePcm, Qt::DirectConnection);
  connect (m_jttyTxStream, &JttyTxStream::enqueueAccepted, this,
           &MainWindow::onJttyBackendEnqueueAccepted, Qt::QueuedConnection);
  connect (m_jttyTxStream, &JttyTxStream::enqueueFailed, this,
           &MainWindow::onJttyBackendEnqueueFailed, Qt::QueuedConnection);
  connect (m_jttyTxStream, &JttyTxStream::drained, this, &MainWindow::onJttyBackendDrained);
  connect (m_jttyTxStream, &JttyTxStream::progress, this, &MainWindow::onJttyBackendProgress);
  connect (&m_audioThread, &QThread::finished, m_jttyTxStream, &QObject::deleteLater);

  // hook up the audio input stream signals, slots and disposal
  connect (this, &MainWindow::startAudioInputStream, m_soundInput, &AudioInputSource::start);
  connect (this, &MainWindow::suspendAudioInputStream, m_soundInput, &AudioInputSource::suspend);
  connect (this, &MainWindow::resumeAudioInputStream, m_soundInput, &AudioInputSource::resume);
  connect (this, &MainWindow::stopAudioInputStream, m_soundInput, &AudioInputSource::stop);
  connect (this, &MainWindow::reset_audio_input_stream, m_soundInput, &AudioInputSource::reset);
  connect (this, &MainWindow::finished, m_soundInput, &AudioInputSource::stop);
  connect (m_soundInput, &AudioInputSource::streamDescriptorChanged,
           m_detector, &Detector::setStreamDescriptor);
  connect (m_soundInput, &AudioInputSource::streamDescriptorChanged, this,
           [this] (AudioStreamDescriptor const&) {
             if (!m_startup_audio_reported)
               {
                 m_startup_audio_reported = true;
                 PerformanceTrace::milestone (m_startup_trace_run, "audio.input_ready");
               }
           });
  if (!m_automated_test)
    {
      connect(m_soundInput, &AudioInputSource::error, this, &MainWindow::showSoundInError);
    }
  connect(m_soundInput, &AudioInputSource::error, &m_config, &Configuration::invalidate_audio_input_device);
  // connect(m_soundInput, &AudioInputSource::status, this, &MainWindow::showStatusMessage);
  connect (&m_audioThread, &QThread::finished, m_soundInput, &QObject::deleteLater);

  connect (this, &MainWindow::finished, this, &MainWindow::close);

  // hook up the detector signals, slots and disposal
  connect (this, &MainWindow::FFTSize, m_detector, &Detector::setBlockSize);
  auto const live_data_sink = [this] (ReceiveAudio audio) {
    m_receiveQueue.enqueue (std::move (audio));
    // decode() may dispatch GUI events. Queue nested deliveries until the
    // current DSP invocation has finished using its consumer-owned samples.
    if (m_receivingAudio) return;
    m_receivingAudio = true;
    while (!m_receiveQueue.isEmpty ())
      {
        auto const block = m_receiveQueue.dequeue ();
#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
        if (m_automated_test) Q_EMIT liveAudioTestReceiveBlock (block);
#endif
        if (m_wav_load_coordinator.isLoading () || m_diskData)
          {
            m_receiveConsumer.invalidate ();
            continue;
          }
        auto const previousEpoch = m_receiveConsumer.epoch ();
        // IC8TEM-Claude (9/12, voce 55, come JTDX): primo blocco di un periodo nuovo. Se al periodo
        // appena finito mancano pochi blocchi (audio perso dalla scheda o dal PC), lo si decodifica
        // adesso, prima che accept() azzeri il buffer per il periodo nuovo.
        if (block && block->start == 0 && previousEpoch != 0 && block->epoch > previousEpoch)
          {
            bool fresh = false;
            {
              QMutexLocker lock {&dec_data_mutex ()};
              fresh = block->source && block->epoch == block->source->epoch;
            }
            if (fresh) nbmTryShortPeriodDecode ();
          }
        if (!m_receiveConsumer.accept (block, dec_data))
          {
            // IC8TEM-Claude (4/12, impostazioni e decodifiche): blocco del periodo che si stava
            // ricevendo, arrivato quando il Detector era gia' al periodo nuovo (interfaccia ferma
            // a cavallo del cambio periodo): il resto del periodo si perde. Una riga per periodo.
            {
              static quint64 lateEpochLogged = 0;
              static quint64 lateWarnedEpoch = 0;
              bool late = false;
              {
                QMutexLocker lock {&dec_data_mutex ()};
                late = block && block->source && block->epoch == m_receiveConsumer.epoch ()
                  && block->epoch != block->source->epoch;
              }
              // IC8TEM-Claude (4/12, impostazioni e decodifiche): conta solo se la decodifica finale di
              // quel periodo non e' partita (m_ihsym e' ancora quello dell'ultimo blocco accettato del
              // periodo scartato). I blocchi di coda dopo m_hsymStop (FT8 oltre ~14,4 s) non servono
              // alla decodifica: scartarli non perde nulla e non va segnalato. Senza dare la colpa
              // all'interfaccia: lo stesso scarto avviene dopo un cambio di modo o di periodo.
              if (late && m_ihsym < m_hsymStop && block->epoch != lateEpochLogged)
                {
                  lateEpochLogged = block->epoch;
                }
              // IC8TEM-Claude (9/12, voce 55): se mancano pochi blocchi si decodifica lo stesso (con silenzio)
              if (late && m_ihsym < m_hsymStop && block->epoch == lateEpochLogged && nbmTryShortPeriodDecode ())
                {
                  LOG_WARN (QString {"Periodo in ritardo: audio del periodo arrivato dopo il cambio di periodo, "
                                     "campioni da %1: decodificato lo stesso"}.arg (block->start));
                }
              else if (late && m_ihsym < m_hsymStop && block->epoch == lateEpochLogged
                       && m_nbmShortDecodedEpoch != block->epoch && lateWarnedEpoch != block->epoch)
                {
                  lateWarnedEpoch = block->epoch;
                  // IC8TEM-Claude (12/12, log di IZ7NLJ, IC8TEM: «tutte»): nei modi veloci (MSK144, JT9 veloce) si
                  // decodifica in tempo reale e m_ihsym resta 0: la riga diceva «passo 0 di 179, la decodifica finale non
                  // e' partita» e l'avviso «0% ricevuto» anche quando mancavano solo gli ultimi 0,4 s (09:55, campioni da
                  // 351232 di 360000). Ora si scrive la parte persa vera; a video solo da 3 s in su.
                  if (m_mode == "MSK144" || m_bFast9)
                    {
                      double const fromS = block->start / double (RX_SAMPLE_RATE);
                      double const lostS = qMax (0.0, m_TRperiod - fromS);
                      LOG_WARN (QString {"Periodo %1: audio dai %2 s in poi arrivato dopo il cambio di periodo (interfaccia "
                                         "in ritardo, oppure cambio di modo/periodo): persi gli ultimi %3 s del periodo, il "
                                         "resto era gia' decodificato in tempo reale"}
                                .arg (m_mode).arg (fromS, 0, 'f', 1).arg (lostS, 0, 'f', 1));
                      if (lostS >= 3.0)
                        QMetaObject::invokeMethod (this, [this, lostS] {
                            showStatusMessage (tr ("Audio lost: the last %1 s of the period arrived late and were not decoded. "
                                                   "Causes: PC too busy, sound card or USB").arg (lostS, 0, 'f', 1));
                          }, Qt::QueuedConnection);
                    }
                  else
                    {
                      LOG_WARN (QString {"Periodo perso: audio del periodo arrivato dopo il cambio di periodo "
                                         "(interfaccia in ritardo, oppure cambio di modo/periodo), campioni da %1, "
                                         "passo %2 di %3: la decodifica finale non e' partita"}
                                .arg (block->start).arg (m_ihsym).arg (m_hsymStop));
                      // IC8TEM-Claude (7/12, voce 55, JTDX «blocchi audio persi»): avviso anche a video, non solo nel registro
                      int const pct = m_hsymStop > 0 ? qBound (0, 100 * m_ihsym / m_hsymStop, 100) : 0;
                      QMetaObject::invokeMethod (this, [this, pct] {
                          showStatusMessage (tr ("Audio lost: the last period arrived late and was not decoded (%1% received). "
                                                 "Causes: sound card or USB, PC too busy, or a mode/period change").arg (pct));
                        }, Qt::QueuedConnection);
                    }
                }
            }
#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
            if (m_automated_test)
              {
                Q_EMIT liveAudioTestReceiveRejected (block->end ());
                Q_EMIT liveAudioTestReceiveRange (block->epoch, block->start, block->end (), false);
              }
#endif
            continue;
          }
        if (previousEpoch != m_receiveConsumer.epoch ())
          {
            m_referenceInput.reset ();
            beginDecoderInput ();
            // IC8TEM-Claude (9/12, voce 55): dati del periodo appena cominciato. Il periodo e' quello
            // del cambio di periodo piu' vicino all'inizio dei suoi campioni (12 campioni al ms).
            m_nbmEpochAligned = block->periodAligned;
            m_nbmEpochMode = m_mode;
            m_nbmEpochTRperiod = m_TRperiod;
            auto const periodMs = qMax<qint64> (1, qRound64 (m_TRperiod * 1000.0));
            auto const startMs = nbm::clockfix::nowMs () - qint64 {block->end ()} / 12;
            m_nbmEpochPeriodIndex = (startMs + periodMs / 2) / periodMs;
          }
        auto const frames = block->end ();
#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
        if (m_automated_test)
          Q_EMIT liveAudioTestReceiveRange (block->epoch, block->start, frames, true);
        if (m_automated_test && frames > 0
            && isSignalConnected (QMetaMethod::fromSignal (
                 &MainWindow::liveAudioTestReceiveCallback)))
          {
            QMutexLocker lock {&dec_data_mutex ()};
            auto const currentFrames = qint64 {block->sourceFrames ()};
            auto const sample = frames <= currentFrames
              ? dec_data.d2[frames - 1] : qint16 {0};
            Q_EMIT liveAudioTestReceiveCallback (frames, currentFrames, sample);
          }
#endif
        m_activeReceiveAudio = block;
        m_nbmLastRxAudioMs = QDateTime::currentMSecsSinceEpoch ();
        dataSink (frames);
        m_activeReceiveAudio.reset ();
      }
    m_receivingAudio = false;
  };
  connect (m_detector, &Detector::audioBlock, this,
           [this, live_data_sink] (ReceiveAudio audio) {
             if (!m_tci_audio) live_data_sink (std::move (audio));
           });
  connect (&m_audioThread, &QThread::finished, m_detector, &QObject::deleteLater);
  connect(m_detector, &Detector::continuousAudioAvailable, this,
          [this](JttyReceiveMailboxPtr mailbox) {
            consumeJttyAudio(std::move(mailbox));
          });

  // setup the waterfall
  connect(m_wideGraph.data (), SIGNAL(freezeDecode2(int)),this,SLOT(freezeDecode(int)));
  connect(m_wideGraph.data (), SIGNAL(f11f12(int)),this,SLOT(bumpFqso(int)));
  connect(m_wideGraph.data (), SIGNAL(setXIT2(int)),this,SLOT(setXIT(int)));
  connect(m_wideGraph.data(), &WideGraph::jttyDecodeAgainAtSample,
          this, &MainWindow::jttyDecodeAgainAtSample);
  installJttyWideGraphKeyFilter ();
  m_wideGraph->setReferenceSpectrumAvailable(
        QFile::exists(m_config.writeable_data_dir ().absoluteFilePath ("refspec.dat")));

  connect (m_fastGraph.data (), &FastGraph::fastPick, this, &MainWindow::fastPick);

  connect (this, &MainWindow::finished, m_wideGraph.data (), &WideGraph::close);
  connect (this, &MainWindow::finished, m_echoGraph.data (), &EchoGraph::close);
  connect (this, &MainWindow::finished, m_fastGraph.data (), &FastGraph::close);

  // setup the log QSO dialog
  connect (m_logDlg.data (), &LogQSO::acceptQSO, this, &MainWindow::acceptQSO);
  connect (this, &MainWindow::finished, m_logDlg.data (), &LogQSO::close);

  // hook up the log book
  auto update_history_status = [this] {
    m_config.set_worked_before_status (m_logBook.load_status (), m_logBook.load_errors ());
  };
  connect (&m_logBook, &LogBook::loading_started, this, update_history_status);
  update_history_status ();
  connect (&m_logBook, &LogBook::finished_loading, [this] (int record_count, QString cty_version, QString const& error) {
      // IC8TEM-Claude (10/12, voce 201): log ricaricato (anche il rapporto LoTW): i DXCC confermati si rileggono
      m_nbmLotwConfirmedValid = false;
      m_nbmLotwConfirmed.clear ();
      if (!m_startup_logbook_reported)
        {
          m_startup_logbook_reported = true;
          PerformanceTrace::milestone (
            m_startup_trace_run, "logbook.ready",
            QString {"status=%1 unique_entries=%2"}
              .arg (error.isEmpty () ? "ok" : "error").arg (record_count));
        }
      // IC8TEM-Claude (4/12, log IK0NHT): status=error senza il testo dell'errore; ora resta nel log
      if (!error.isEmpty ())
        LOG_WARN ("Registro: caricamento con errori (" << record_count << " voci, file \""
                  << m_logBook.path ().toStdString () << "\"): "
                  << error.left (2000).simplified ().toStdString ());
      m_config.set_CTY_DAT_version (cty_version);
      m_config.set_worked_before_status (m_logBook.load_status (), error);
      showStatusMessage (m_logBook.load_status ());
      showQ65QsoCount ();
      // IC8TEM-Claude (10/12, voce 145, revisione): cty.dat (ri)caricato: i prefissi scritti nei Filtri («HB9») si
      // ritraducono nel loro paese, e il mio continente si ricalcola
      nbmLoadFilter ();
    });

  // Network message handlers
  m_messageClient->enable (m_config.accept_udp_requests ());
  // IC8TEM-Claude (11/12, IW1DQS: «flusso di dati su porta 2237 con messa a log automatica non giunge a easylog»):
  // nel registro verboso nome del client e server UDP, per capire dal log del tester dove vanno i QSO
  LOG_INFO ("UDP: client " << m_messageClient->id ().toStdString () << " verso "
            << m_config.udp_server_name ().toStdString () << ":" << m_config.udp_server_port ()
            << (m_config.broadcast_to_n1mm () ? " (anche ADIF N1MM su " + m_config.n1mm_server_name ().toStdString ()
                + ":" + std::to_string (m_config.n1mm_server_port ()) + ")" : std::string {}));
  connect (m_messageClient, &MessageClient::tx_inhibit_command,
           &m_config, &Configuration::tx_inhibit_command);
  connect (m_messageClient, &MessageClient::tx_inhibit_invalid,
           &m_config, &Configuration::tx_inhibit_invalid);
  connect (m_messageClient, &MessageClient::clear_decodes, [this] (quint8 window) {
      ++window;
      if (window & 1)
        {
          ui->decodedTextBrowser->erase ();
        }
      if (window & 2)
        {
          ui->decodedTextBrowser2->erase ();
        }
    });
  connect (m_messageClient, &MessageClient::reply, this, &MainWindow::replyToCQ);
  connect (m_messageClient, &MessageClient::close, this, [this] { m_nbmExitConfirmed = true; close (); }); // chiusura via UDP: nessun popup
  connect (m_messageClient, &MessageClient::replay, this, &MainWindow::replayDecodes);
  connect (m_messageClient, &MessageClient::location, this, &MainWindow::locationChange);
  connect (m_messageClient, &MessageClient::halt_tx, [this] (bool auto_only) {
      if (auto_only) {
        if (ui->autoButton->isChecked ()) {
          ui->autoButton->click();
        }
      } else {
        ui->stopTxButton->click();
      }
    });
  connect (m_messageClient, &MessageClient::error, this, &MainWindow::networkError);
  // IC8TEM-Claude (7/12, voce 30): gli errori di PSK Reporter prima non arrivavano alla finestra principale
  connect (&m_psk_Reporter, &PSKReporter::errorOccurred, this, [this] (QString const& r) {
      nbmNetProblem (QStringLiteral ("PSK Reporter"), r);
    });
  connect (m_messageClient, &MessageClient::free_text, [this] (QString const& text, bool send) {
      if (!MainWindow::message_alphabet.exactMatch (text)) {
        qWarning () << "Ignoring UDP FreeText request with invalid message characters";
        return;
      }
      // IC8TEM-Claude (16/12, voce 450, IC8TEM: «Segnale remoto nell'UDP»): niente TX verso una stazione sentita solo
      // da un ricevitore lontano (testo vuoto = quello gia' scritto). Anche senza «send» se Tx5 e' il prossimo messaggio
      // e la TX e' accesa: al periodo dopo andrebbe in aria lo stesso (revisione 16/12, punto 3)
      bool const nbmTx5Armed = !text.isEmpty () && ui->txrb5->isChecked () && ui->autoButton->isChecked ();
      if ((send || nbmTx5Armed) && nbmDivRefuseUdpFreeText (text.isEmpty () ? ui->tx5->currentText () : text)) return;
      tx_watchdog (false);
      // send + non-empty text means set and send the free text
      // message, !send + non-empty text means set the current free
      // text message, send + empty text means send the current free
      // text message without change, !send + empty text means clear
      // the current free text message
      if (standard_messages_tab_index == ui->tabWidget->currentIndex ()) {
        if (!text.isEmpty ()) {
          ui->tx5->setCurrentText (text);
        }
        if (send) {
          ui->txb5->click ();
        } else if (text.isEmpty ()) {
          ui->tx5->setCurrentText (text);
        }
      }
      QApplication::alert (this);
    });

  connect (m_messageClient, &MessageClient::highlight_callsign, ui->decodedTextBrowser, &DisplayText::highlight_callsign);
  connect (m_messageClient, &MessageClient::switch_configuration, m_multi_settings, &MultiSettings::select_configuration);
  connect (m_messageClient, &MessageClient::configure, this, &MainWindow::remote_configure);
  connect (m_messageClient, &MessageClient::annotation_info, this, &MainWindow::annotate_callsign);

  // Hook up WSPR band hopping
  connect (ui->band_hopping_schedule_push_button, &QPushButton::clicked
           , &m_WSPR_band_hopping, &WSPRBandHopping::show_dialog);
  connect (ui->sbTxPercent, static_cast<void (QSpinBox::*) (int)> (&QSpinBox::valueChanged)
           , &m_WSPR_band_hopping, &WSPRBandHopping::set_tx_percent);

  on_EraseButton_clicked ();

  QActionGroup* modeGroup = new QActionGroup(this);
  ui->actionFST4->setActionGroup(modeGroup);
  ui->actionFST4W->setActionGroup(modeGroup);
  ui->actionFT4->setActionGroup(modeGroup);
  ui->actionFT8->setActionGroup(modeGroup);
  ui->actionJT9->setActionGroup(modeGroup);
  ui->actionJT65->setActionGroup(modeGroup);
  ui->actionJT4->setActionGroup(modeGroup);
  ui->actionWSPR->setActionGroup(modeGroup);
  ui->actionEcho->setActionGroup(modeGroup);
  ui->actionJTTY->setActionGroup(modeGroup);
  // NBMODES-IC8TEM: FST4, FST4W, JTTY, JT4 e JT9 non sono tra i modi del programma. Restano raggiungibili
  // solo dalle prove automatiche (--test-mode), che verificano il codice comune di WSJT-X.
  // (setVisible (false) disabilita anche l'azione in Qt: nelle prove automatiche restano visibili)
  if (!QStandardPaths::isTestModeEnabled ())
    for (auto * a : {ui->actionFST4, ui->actionFST4W, ui->actionJTTY, ui->actionQSG_FST4, ui->actionJT4, ui->actionJT9, ui->actionQRA64}) a->setVisible (false);
  else
    ui->actionQRA64->setVisible (false);
  ui->actionMSK144->setActionGroup(modeGroup);
  ui->actionQ65->setActionGroup(modeGroup);
  ui->actionFreqCal->setActionGroup(modeGroup);

  QActionGroup* saveGroup = new QActionGroup(this);
  ui->actionNone->setActionGroup(saveGroup);
  ui->actionSave_decoded->setActionGroup(saveGroup);
  ui->actionSave_all->setActionGroup(saveGroup);

  QActionGroup* alltxtGroup = new QActionGroup(this);
  ui->actionDon_t_split_ALL_TXT->setActionGroup(alltxtGroup);
  ui->actionSplit_ALL_TXT_yearly->setActionGroup(alltxtGroup);
  ui->actionSplit_ALL_TXT_monthly->setActionGroup(alltxtGroup);
  ui->actionDisable_writing_of_ALL_TXT->setActionGroup(alltxtGroup);

  QActionGroup* EventLoggingGroup = new QActionGroup(this);
  ui->actionDefault_event_logging->setActionGroup(EventLoggingGroup);
  ui->actionDiagnostic_mode->setActionGroup(EventLoggingGroup);
  ui->actionDisable_event_logging->setActionGroup(EventLoggingGroup);
  // IC8TEM-Claude (4/12): niente modalita' diagnostica (Desktop/logs) ne' log spento: NBMODES scrive sempre e solo
  // NBMODES-verbose.log nella cartella dei dati (WSJTXLogging non legge piu' wsjtx_log_config.ini)
  for (auto * a : {ui->actionDefault_event_logging, ui->actionDiagnostic_mode, ui->actionDisable_event_logging})
    a->setVisible (false);

  QActionGroup* DepthGroup = new QActionGroup(this);
  ui->actionQuickDecode->setActionGroup(DepthGroup);
  ui->actionMediumDecode->setActionGroup(DepthGroup);
  ui->actionDeepestDecode->setActionGroup(DepthGroup);

  QActionGroup* FT8CyclesGroup = new QActionGroup(this);
  ui->actionDecFT8cycles1->setActionGroup(FT8CyclesGroup);
  ui->actionDecFT8cycles2->setActionGroup(FT8CyclesGroup);
  ui->actionDecFT8cycles3->setActionGroup(FT8CyclesGroup);
  // IC8TEM-Claude (7/12, voce 54, JTDX «SWL cycles»): cicli FT8 a parte quando si e' solo in ascolto (TX spenta)
  if (auto * cyclesMenu = ui->menuDecoding_cycles)
    {
      cyclesMenu->addSeparator ();
      auto * swl = cyclesMenu->addMenu (tr ("When only listening (TX off)"));
      swl->setObjectName (QStringLiteral ("nbmMenuSwlCycles"));
      auto * grp = new QActionGroup {swl};
      int const cur = m_settings->value ("NBM/Ft8SwlCycles", 0).toInt ();
      for (int v : {0, 1, 2, 3})
        {
          auto * a = swl->addAction (v ? QString::number (v) : tr ("Same as above"));
          a->setCheckable (true);
          a->setChecked (cur == v);
          grp->addAction (a);
          connect (a, &QAction::triggered, this, [this, v] {
              m_settings->setValue ("NBM/Ft8SwlCycles", v);
              LOG_INFO ("OPZIONE cicli FT8 in solo ascolto: " << (v ? std::to_string (v) : std::string {"come sopra"}));
            });
        }
    }

  QActionGroup* FT8RXfreqSensitivityGroup = new QActionGroup(this);
  ui->actionRXfLow->setActionGroup(FT8RXfreqSensitivityGroup);
  ui->actionRXfMedium->setActionGroup(FT8RXfreqSensitivityGroup);
  ui->actionRXfHigh->setActionGroup(FT8RXfreqSensitivityGroup);

  QActionGroup* FT8DecoderSensitivityGroup = new QActionGroup(this);
  ui->actionFT8SensMin->setActionGroup(FT8DecoderSensitivityGroup);
  ui->actionlowFT8thresholds->setActionGroup(FT8DecoderSensitivityGroup);
  ui->actionFT8subpass->setActionGroup(FT8DecoderSensitivityGroup);

  QActionGroup* FT8DecoderStartGroup = new QActionGroup(this);
  ui->actionStartTwoStage->setActionGroup(FT8DecoderStartGroup);
  ui->actionStartThreeStage->setActionGroup(FT8DecoderStartGroup);
  ui->actionStartEarly->setActionGroup(FT8DecoderStartGroup);
  ui->actionStartNormal->setActionGroup(FT8DecoderStartGroup);
  ui->actionStartLate->setActionGroup(FT8DecoderStartGroup);

  QActionGroup* FT8threadsGroup = new QActionGroup(this);
  ui->actionMTAuto->setActionGroup(FT8threadsGroup);
  ui->actionMT1->setActionGroup(FT8threadsGroup);
  ui->actionMT2->setActionGroup(FT8threadsGroup);
  ui->actionMT3->setActionGroup(FT8threadsGroup);
  ui->actionMT4->setActionGroup(FT8threadsGroup);
  ui->actionMT5->setActionGroup(FT8threadsGroup);
  ui->actionMT6->setActionGroup(FT8threadsGroup);
  ui->actionMT7->setActionGroup(FT8threadsGroup);
  ui->actionMT8->setActionGroup(FT8threadsGroup);
  ui->actionMT9->setActionGroup(FT8threadsGroup);
  ui->actionMT10->setActionGroup(FT8threadsGroup);
  ui->actionMT11->setActionGroup(FT8threadsGroup);
  ui->actionMT12->setActionGroup(FT8threadsGroup);

  auto resetFt8Backpressure = [this] (QAction *) {
      cancelPendingFt8Decode ("decoder setting changed");
      m_nbmLoad.reset ();   // NBMODES-IC8TEM: nuove impostazioni dell'utente, si riparte da livello 0
    };
  connect (DepthGroup, &QActionGroup::triggered, this, resetFt8Backpressure);
  connect (FT8CyclesGroup, &QActionGroup::triggered, this, resetFt8Backpressure);
  connect (FT8RXfreqSensitivityGroup, &QActionGroup::triggered,
           this, resetFt8Backpressure);
  connect (FT8DecoderSensitivityGroup, &QActionGroup::triggered,
           this, resetFt8Backpressure);
  connect (FT8DecoderStartGroup, &QActionGroup::triggered,
           this, resetFt8Backpressure);
  connect (FT8threadsGroup, &QActionGroup::triggered,
           this, resetFt8Backpressure);
  connect (ui->actionUse_multithreaded_FT8_decoder, &QAction::toggled,
           this, [this] {cancelPendingFt8Decode ("FT8 decoder changed");});
  connect (ui->actionFT8WidebandDXCallSearch, &QAction::toggled,
           this, [this] {cancelPendingFt8Decode ("FT8 decoder changed");});
  connect (ui->actionHide_FT8_dupe_messages, &QAction::toggled,
           this, [this] {cancelPendingFt8Decode ("FT8 decoder changed");});
  connect (ui->actionEnable_AP_FT8, &QAction::toggled,
           this, [this] {cancelPendingFt8Decode ("FT8 decoder changed");});

  connect (ui->download_samples_action, &QAction::triggered, [this] () {
      if (!m_sampleDownloader)
        {
          m_sampleDownloader.reset (new SampleDownloader {m_settings, &m_config, &m_network_manager, this});
        }
      m_sampleDownloader->show ();
    });

  connect (ui->view_phase_response_action, &QAction::triggered, [this] () {
      if (!m_equalizationToolsDialog)
        {
          m_equalizationToolsDialog.reset (new EqualizationToolsDialog {m_settings, m_config.writeable_data_dir (), m_phaseEqCoefficients, this});
          connect (m_equalizationToolsDialog.data (), &EqualizationToolsDialog::phase_equalization_changed,
                   [this] (QVector<double> const& coeffs) {
                     m_phaseEqCoefficients = coeffs;
                   });
        }
      m_equalizationToolsDialog->show ();
    });

  connect (&m_config.lotw_users (), &LotWUsers::LotW_users_error, this, [this] (QString const& reason) {
      MessageBox::warning_message (this, tr ("Error Loading LotW Users Data"), reason);
    }, Qt::QueuedConnection);

  set_dateTimeQSO(-1);
  connect (m_tx_message_button_group, QOverload<QAbstractButton *>::of (&QButtonGroup::buttonClicked),
           this, [this] (QAbstractButton *button) {
             cancelAutomaticCQSelection ();
             set_ntx(m_tx_message_button_group->id(button));
           });
  connect (ui->decodedTextBrowser, &DisplayText::selectCallsign, this, &MainWindow::doubleClickOnCall2);
  connect (ui->decodedTextBrowser2, &DisplayText::selectCallsign, this, &MainWindow::doubleClickOnCall);
  nbmInstallCallMenu ();   // IC8TEM-Claude (5/12, Tx1 dal clic destro)
  connect (ui->dxCallEntry, &QLineEdit::textEdited, this, [this] {
    cancelAutomaticCQSelection ();
    setBestSPArmed (false);
  });
  connect (ui->houndQueueTextBrowser, &DisplayText::selectCallsign, this, &MainWindow::doubleClickOnFoxQueue);
  connect (ui->foxTxListTextBrowser, &DisplayText::selectCallsign, this, &MainWindow::doubleClickOnFoxInProgress);
  connect (ui->decodedTextBrowser, &DisplayText::erased, this, &MainWindow::band_activity_cleared);
  connect (ui->decodedTextBrowser2, &DisplayText::erased, this, &MainWindow::rx_frequency_activity_cleared);
  connect (ui->decodedTextBrowser->horizontalScrollBar(),SIGNAL(sliderMoved(int)),SLOT(ScrollBarPosition(int)));
  // IC8TEM-Claude (10/12, voce 109, foto IU1TKT/IW1DQS): in Attivita' di banda e Frequenza RX la riga piu' larga del
  // pannello si taglia con «…» e il pallino della notifica resta in vista, in tutte le viste (niente scorrimento a destra)
  ui->decodedTextBrowser->setNbmElideLines (true);
  ui->decodedTextBrowser2->setNbmElideLines (true);

  m_config.set_ui_language_preference (m_multi_settings->common_value ("UiLanguage").toString ());
  connect (&m_config, &Configuration::ui_language_preference_changed, this, [this] (QString const& language) {
      m_multi_settings->set_common_value ("UiLanguage", language);
      m_settings->sync ();
    });

  // Native menu fonts require a refresh after main window construction.
  QTimer::singleShot (0, this, SLOT (initialize_fonts ()));
  connect (&m_config, &Configuration::text_font_changed, [this] (QFont const& font) {
      set_application_font (font);
    });
  connect (&m_config, &Configuration::decoded_text_font_changed, [this] (QFont const&) {
      setDecodedTextFont (jttyDisplayFont ());
    });

  // V3: nel titolo anche la marca della build, cosi' si sa sempre quale versione gira
  setWindowTitle (branded_program_title (QString {NBM_BUILD_CI_RUN[0]
      ? QStringLiteral ("· %1 #%2").arg (QStringLiteral (NBM_BUILD_KIND), QStringLiteral (NBM_BUILD_CI_RUN))
      : QStringLiteral ("· %1 %2").arg (QStringLiteral (NBM_BUILD_KIND), QStringLiteral (NBM_BUILD_SHORT))}));

  connect(m_decoderBackend.get (), &DecoderBackend::processStarted, this, [this] {
      if (!m_startup_decoder_reported)
        {
          m_startup_decoder_reported = true;
          PerformanceTrace::milestone (m_startup_trace_run, "decoder.process_started");
        }
    });
  connect(m_decoderBackend.get (), &DecoderBackend::outputAvailable, this, &MainWindow::readFromStdout);
  connect(m_decoderBackend.get (), &DecoderBackend::launched, this, [this] {
      m_activeJt9Decode = {};
      updateDecodeControls ();
    });
  connect(m_decoderBackend.get (), &DecoderBackend::becameReady, this, [this] {
      m_decoderCompletedSinceStart = false;
      updateDecodeControls ();
      Q_EMIT decoderBackendStarted ();
      QTimer::singleShot (0, this, [this] {
          auto const pendingResult = publishPendingFt8Decode ();
          if (DecodePublishResult::Failed == pendingResult)
            requestDecoderRestart ("pending FT8 decode publication failed after restart");
        });
    });
  connect(m_decoderBackend.get (), &DecoderBackend::restartInitiated, this, [this] {
      abortJt9Transaction ();
      updateDecodeControls ();
    });
  connect(m_decoderBackend.get (), &DecoderBackend::failed, this, &MainWindow::handleDecoderFailure);
  connect(&p1, &QProcess::started, [this] () {
                                     showStatusMessage (QString {"Started: %1 \"%2\""}.arg (p1.program ()).arg (p1.arguments ().join ("\" \"")));
                                   });
  connect(&p1, &QProcess::readyReadStandardOutput, this, &MainWindow::p1ReadFromStdout);
#if QT_VERSION < QT_VERSION_CHECK (5, 6, 0)
  connect(&p1, static_cast<void (QProcess::*) (QProcess::ProcessError)> (&QProcess::error),
          [this] (QProcess::ProcessError error) {
            subProcessError (&p1, error);
          });
#else
  connect(&p1, &QProcess::errorOccurred, [this] (QProcess::ProcessError error) {
                                           subProcessError (&p1, error);
                                         });
#endif
  connect(&p1, static_cast<void (QProcess::*) (int, QProcess::ExitStatus)> (&QProcess::finished),
          [this] (int exitCode, QProcess::ExitStatus status) {
            if (subProcessFailed (&p1, exitCode, status))
              {
                m_valid = false;          // ensures exit if still
                                          // constructing
                QTimer::singleShot (0, this, SLOT (close ()));
              }
          });

#if QT_VERSION < QT_VERSION_CHECK (5, 6, 0)
  connect(&p3, static_cast<void (QProcess::*) (QProcess::ProcessError)> (&QProcess::error),
          [this] (QProcess::ProcessError error) {
#else
  connect(&p3, &QProcess::errorOccurred, [this] (QProcess::ProcessError error) {
#endif
#if !defined(Q_OS_WIN)
                                           if (QProcess::FailedToStart != error)
#else
                                           if (QProcess::Crashed != error)
#endif
                                             {
                                               subProcessError (&p3, error);
                                             }
                                         });
  connect(&p3, &QProcess::started, [this] () {
                                     showStatusMessage (QString {"Started: %1 \"%2\""}.arg (p3.program ()).arg (p3.arguments ().join ("\" \"")));
                                   });
  connect(&p3, static_cast<void (QProcess::*) (int, QProcess::ExitStatus)> (&QProcess::finished),
          [this] (int exitCode, QProcess::ExitStatus status) {
#if defined(Q_OS_WIN)
            // We forgo detecting user_hardware failures with exit
            // code 1 on Windows. This is because we use CMD.EXE to
            // run the executable. CMD.EXE returns exit code 1 when it
            // can't find the target executable.
            if (exitCode != 1)  // CMD.EXE couldn't find file to execute
#else
            // We forgo detecting user_hardware failures with exit
            // code 127 non-Windows. This is because we use /bin/sh to
            // run the executable. /bin/sh returns exit code 127 when it
            // can't find the target executable.
            if (exitCode != 127)  // /bin/sh couldn't find file to execute
#endif
              {
                subProcessFailed (&p3, exitCode, status);
              }
          });

  // hook up save WAV file exit handling
  connect (&m_saveWAVWatcher, &QFutureWatcher<QString>::finished, this, [this] {
      // extract the promise from the future
      auto const& result = m_saveWAVWatcher.future ().result ();
      if (!result.isEmpty ())   // error
        {
          // IC8TEM-Claude (17/12, voce 487): con «Salva tutto» e il disco pieno o staccato l'errore torna a ogni
          // periodo; l'avviso modale si apriva dentro il gestore e il successivo gli si apriva sopra. Uno alla volta
          static bool nbm_wav_box_open = false;
          LOG_WARN ("WAV: " << result.toStdString ());
          if (!nbm_wav_box_open)
            {
              nbm_wav_box_open = true;
              MessageBox::critical_message (this, tr("Error Writing WAV File"), result);
              nbm_wav_box_open = false;
            }
        }
    });

  // Hook up working frequencies.
  ui->bandComboBox->setModel (m_config.frequencies ());
  ui->bandComboBox->setModelColumn (FrequencyList_v2_101::frequency_mhz_column);
  auto const refresh_band_editor = [this] {updateBandEditor (true);};
  connect (m_config.frequencies (), &QAbstractItemModel::dataChanged, this, refresh_band_editor);
  connect (m_config.frequencies (), &QAbstractItemModel::modelReset, this, refresh_band_editor);
  connect (m_config.frequencies (), &QAbstractItemModel::layoutChanged, this, refresh_band_editor);

  // Enable live band combo box entry validation and action.
  auto band_validator = new LiveFrequencyValidator {ui->bandComboBox
                                                    , m_config.bands ()
                                                    , m_config.frequencies ()
                                                    , &m_operatingFrequency.rx ()
                                                    , m_config.kHz_without_k ()
                                                    , this};
  ui->bandComboBox->setValidator (band_validator);

  // Hook up signals.
  connect (band_validator, &LiveFrequencyValidator::valid, this, [this] (Frequency frequency) {
    requestBandChange (frequency, FrequencyRequestOrigin::User);
  });
  connect (band_validator, &LiveFrequencyValidator::unresolvedSubmission, this,
           [this] {updateBandEditor (true);});

  // hook up configuration signals
  connect (&m_config, &Configuration::leavingSettings, this, &MainWindow::handle_leavingSettings);
  auto * wavelog_radio_timer = new QTimer {this};
  connect (wavelog_radio_timer, &QTimer::timeout, this, [this] {
    Cloudlog::RadioState state;
    if (m_config.is_transceiver_online ())
      {
        state.txFrequency = m_operatingFrequency.tx ();
        state.rxFrequency = m_operatingFrequency.rx ();
        state.mode = m_mode;
      }
    m_cloudlog.updateRadio (state);
  });
  wavelog_radio_timer->start (1000);
  connect (&m_cloudlog, &Cloudlog::radio_status_finished, this, [this] (Cloudlog::UploadResult const& result) {
    if (result.status != Cloudlog::UploadStatus::Success)
      {
        showStatusMessage (result.message);
      }
  });
  connect (&m_config, &Configuration::transceiver_update, this, &MainWindow::handle_transceiver_update);
  connect (&m_config, &Configuration::radio_mode_control_changed,
           this, &MainWindow::handleRadioModeControl);
  m_config.set_frequency_activity_provider ([this] { return rigFrequencyActivity (); });
  // IC8TEM-Claude (10/12, voce 120): frequenza RX rifiutata dall'SDR via TCI. Configuration manda prima il
  // risultato (Failed, base Readback, con la frequenza che l'SDR ha davvero) e poi frequency_failure: qui si
  // ricorda quella frequenza per riportarci la finestra (vedi frequency_failure).
  auto const tciRefusedActual = std::make_shared<Frequency> (0);
  connect (&m_config, &Configuration::frequency_result, this,
           [this, tciRefusedActual] (RigFrequency::Result const& result) {
             m_operatingFrequency.setConnectionGeneration (m_config.frequency_generation ());
             m_operatingFrequency.handleResult (result);
             synchronizeOperatingBandState ();
             if (result.outcome == RigFrequency::Outcome::Failed
                 || result.outcome == RigFrequency::Outcome::Rejected)
               {
                 m_nbmFailedTxPath = result.request.path == RigFrequency::Path::Tx;
                 m_nbmFailedDial = m_nbmFailedTxPath ? m_operatingFrequency.tx () : m_operatingFrequency.rx ();
               }
             *tciRefusedActual = m_config.is_tci () && result.outcome == RigFrequency::Outcome::Failed
               && result.basis == RigFrequency::Basis::Readback
               && result.request.path == RigFrequency::Path::Rx ? result.applied : Frequency {0};
             if (result.outcome == RigFrequency::Outcome::Established
                 && result.request.path == RigFrequency::Path::Rx
                 && !m_operatingFrequency.recoveryRequired () && m_operatingFrequency.rx ())
               m_nbmLastGoodDial = m_operatingFrequency.rx ();
             if (result.outcome == RigFrequency::Outcome::Established)
               {
                 if (result.request.path == RigFrequency::Path::Tx)
                   setXIT (ui->TxFreqSpinBox->value ());
                 reapplyCurrentRigFrequencyCorrection ();
               }
             resumeModeRetune ();
           });
  connect (&m_config, &Configuration::frequency_observation, this,
           [this] (RigFrequency::Evidence const& report) {
             m_operatingFrequency.setConnectionGeneration (m_config.frequency_generation ());
             auto const transition = m_operatingFrequency.observe (report, operatingFrequencyContext ());
             synchronizeOperatingBandState ();
             if (transition.before.rx != transition.after.rx && transition.after.rx
                 && !transition.after.pendingRx && !transition.after.recoveryRequired)
               m_nbmLastGoodDial = transition.after.rx;
             if (transition.before.rx != transition.after.rx)
               setXIT (ui->TxFreqSpinBox->value ());
             // Until the rig's first online update (which carries its ranges) the
             // dial is still being discovered, which is not an operator change.
             if (m_config.rig_ranges_pending ())
               m_pendingModeRetune.follow (transition.after.rx);
             resumeModeRetune ();
           });
  connect (&m_config, &Configuration::frequency_failure, this,
           [this, tciRefusedActual] (QString const& reason) {
             auto const actual = std::exchange (*tciRefusedActual, Frequency {0});
             m_operatingFrequency.requireRecovery ();
             m_first_error = false;
             m_nbmFreqFailurePending = true;     // avviso non bloccante: si puo' cambiare banda subito
             ++m_nbmBandPillSeq;   // voce 453: c'e' gia' l'avviso del rifiuto, il controllo della pillola non si ripete
             m_nbmRecoverDispatch = false;
             handle_transceiver_failure (reason);
             // IC8TEM-Claude (10/12, voce 120): col TCI la frequenza vera dell'SDR e' nota (il collegamento resta
             // aperto). La finestra non resta sulla banda rifiutata col punto rosso, sorda alle letture: riparte
             // da sola dalla frequenza dell'SDR, come se l'operatore l'avesse scelta, e torna a seguire il VFO
             // dell'SDR. Prima restava su 50,313 MHz mentre l'SDR riceveva su 14,074 (decodifiche sulla banda
             // sbagliata). L'avviso resta aperto (nbmRecoverWithFrequency lo chiuderebbe).
             if (actual)
               QTimer::singleShot (0, this, [this, actual] {
                 if (!m_operatingFrequency.recoveryRequired () || m_transmitting) return;
                 QPointer<QMessageBox> const box {m_nbmRigBandBox};
                 m_nbmRigBandBox = nullptr;
                 LOG_INFO ("TCI: la finestra torna alla frequenza dell'SDR " << actual << " Hz");
                 nbmRecoverWithFrequency (actual);
                 m_nbmRigBandBox = box;
               });
           });
  connect (&m_config, &Configuration::transceiverReceiveAudio, this,
           [this, live_data_sink] (ReceiveAudio audio) {
             if (m_tci_audio) live_data_sink (std::move (audio));
           });
  connect (&m_config, &Configuration::transceiver_TCImodActive, this, &MainWindow::tci_mod_active);
  connect(&m_config, &Configuration::continuousAudioAvailable, this,
          [this](JttyReceiveMailboxPtr mailbox) {
            consumeJttyAudio(std::move(mailbox));
          });
  connect (&m_config, &Configuration::txSourceCommitted,
           this, &MainWindow::recordTxSourceCommit, Qt::QueuedConnection);
  connect (&m_config, &Configuration::rawTxPlayoutSnapshot,
           this, &MainWindow::recordRawTxPlayout, Qt::QueuedConnection);
  connect (&m_config, &Configuration::transceiver_jtty_drained, this, &MainWindow::onJttyBackendDrained);
  connect (&m_config, &Configuration::transceiver_jtty_progress, this, &MainWindow::onJttyBackendProgress);
  connect (&m_config, &Configuration::transceiver_jtty_enqueue_accepted, this, &MainWindow::onJttyBackendEnqueueAccepted);
  connect (&m_config, &Configuration::transceiver_jtty_enqueue_failed, this, &MainWindow::onJttyBackendEnqueueFailed);
  connect (&m_config, &Configuration::transceiver_closing, this, &MainWindow::handle_transceiver_closing);
  connect (&m_config, &Configuration::transceiver_failure, this, &MainWindow::handle_transceiver_failure);
  // IC8TEM-Claude (17/12, voce 479, tester IK0LYL, FTDX-10): thread della radio fermo nel driver della porta. Prima non
  // lo diceva nessuno (niente errore, niente riconnessione): la finestra sembrava non rispondere ai pulsanti delle bande
  connect (&m_config, &Configuration::cat_thread_stuck_changed, this, [this] (bool stuck, qint64 waitingMs) {
      if (m_closing) return;
      if (stuck)
        {
          QString const text = tr ("The radio does not answer: the connection has been blocked inside the driver of its "
                                   "port for %1 s, so band and frequency changes cannot reach it. Unplug the radio's USB "
                                   "cable for a few seconds (or switch the radio off and on): NBMODES reconnects by "
                                   "itself.").arg (waitingMs / 1000);
          nbmShowError (tr ("Rig Control Error"), text);
          statusBar ()->showMessage (text, 30000);
        }
      else
        {
          statusBar ()->showMessage (tr ("The radio answers again."), 8000);
          if (m_nbmOfflineBand) nbmApplyOfflineBand ("thread della radio di nuovo libero");
        }
    });
  // IC8TEM-Claude (17/12, voce 485, tester IW2DNI, SunSDR + ExpertSDR3; decisione di IC8TEM via sessione generale: se
  // ExpertSDR smette di rispondere NBMODES «Riconnette da solo», con un avviso nella barra, un tentativo ogni 5 s come
  // col CAT, e non trasmette finche' il collegamento non e' tornato). I tentativi li fa TCITransceiver (voce 36, e la
  // 485 per il server fermo con il collegamento aperto): qui l'avviso e il blocco della TX (nbmTciLinkBlocksTx).
  m_nbmTciLinkTimer.setInterval (int (nbm::TciLinkStatus::kNoteEveryMs));
  connect (&m_nbmTciLinkTimer, &QTimer::timeout, this, [this] {nbmTciLinkNote ();});
  connect (&m_config, &Configuration::transceiver_link_changed, this, [this] (bool up, bool stale) {
      if (m_closing) return;
      qint64 const now = QDateTime::currentMSecsSinceEpoch ();
      if (!up)
        {
          if (!m_nbmTciLink.down (now, stale)) return;
          LOG_WARN ("TCI: collegamento con il programma SDR " << (stale ? "fermo (nessuna risposta, chiuso da NBMODES)" : "chiuso dal server")
                    << ": nuovo tentativo ogni 5 s, TX ferma finche' non torna");
          nbmShowError (tr ("TCI connection lost"),
                        (stale ? tr ("The SDR program (ExpertSDR, Thetis...) stopped answering with the TCI connection still open.")
                               : tr ("The SDR program (ExpertSDR, Thetis...) closed the TCI connection."))
                        + QLatin1Char (' ')
                        + tr ("NBMODES reconnects by itself every 5 s; nothing is transmitted until the connection is back."));
          nbmTciLinkNote ();
          m_nbmTciLinkTimer.start ();
        }
      else if (m_nbmTciLink.up (now))
        {
          m_nbmTciLinkTimer.stop ();
          LOG_INFO ("TCI: collegamento con il programma SDR di nuovo attivo dopo " << m_nbmTciLink.lastDownMs () / 1000 << " s");
          statusBar ()->showMessage (tr ("TCI: connected again to the SDR program after %1 s.").arg (m_nbmTciLink.lastDownMs () / 1000), 10000);
        }
    });
  // IC8TEM-Claude (17/12, voce 485, decisione di IC8TEM: il secondo NBMODES sulla stessa radio «Avvisa e parte senza
  // CAT»): avviso chiaro, riga nel registro (la scrive Configuration), TX ferma (nbmListenOnlyBlocksTx)
  connect (&m_config, &Configuration::rig_listen_only_changed, this,
           [this] (bool listenOnly, QString const& rigName, QString const& where, bool tci) {
      if (m_closing) return;
      if (listenOnly)
        {
          // revisione: al primo avvio il segnale arriva prima che il riquadro degli errori esista (nbmBuildMockupLayout):
          // l'avviso si mostra appena il costruttore ha finito
          QString text = tr ("Another NBMODES is already controlling the radio «%1» (%2). This copy starts without CAT for "
                             "this session: it only receives the audio, does not control the radio and does not transmit. "
                             "Your settings are not changed: to control the radio from here, close the other NBMODES and "
                             "restart this one.").arg (rigName, where);
          if (tci)
            text += QLatin1Char (' ') + tr ("With the audio via TCI this copy receives no audio either.");
          QTimer::singleShot (0, this, [this, text] {
              if (!m_closing && m_config.rig_listen_only ()) nbmShowError (tr ("Radio already in use"), text);
            });
          statusBar ()->showMessage (nbmListenOnlyWhy (), 30000);
        }
      else
        statusBar ()->showMessage (tr ("This NBMODES controls the radio again."), 10000);
      check_button_color ();   // pulsanti della TX grigi (o rimessi) subito
    });
  connect (&m_config, &Configuration::udp_server_changed, m_messageClient, &MessageClient::set_server);
  connect (&m_config, &Configuration::udp_server_port_changed, m_messageClient, &MessageClient::set_server_port);
  connect (&m_config, &Configuration::udp_TTL_changed, m_messageClient, &MessageClient::set_TTL);
  connect (&m_config, &Configuration::accept_udp_requests_changed, m_messageClient, &MessageClient::enable);
  // IC8TEM-Claude (11/12, IW1DQS, EasyLog): l'opzione vale subito, senza riavviare
  connect (&m_config, &Configuration::udp_id_wsjtx_changed, m_messageClient, [this] (bool as_wsjtx) {
      m_messageClient->set_id (nbm::udpClientId (QApplication::applicationName (), as_wsjtx));
      LOG_INFO ("UDP: nome del client " << m_messageClient->id ().toStdString ());
      statusChanged ();   // il server vede subito frequenza, modo e DX call anche col nome nuovo
    });
  connect (&m_config, &Configuration::enumerating_audio_devices, [this] () {
                                                                   showStatusMessage (tr ("Enumerating audio devices"));
                                                                 });

  // set up configurations menu
  connect (m_multi_settings, &MultiSettings::configurationNameChanged, [this] (QString const& name) {
      if ("Default" != name) {
        config_label.setText (name);
        config_label.show ();
      }
      else {
        config_label.hide ();
      }
      if (!programStart) {    // set programStart to true for 2 seconds when changing Configurations
        programStart = true;
        QTimer::singleShot (2000, this, [=] {programStart=false;});
      }
      statusUpdate ();
#if defined(Q_OS_WIN)
      QTimer::singleShot (250, this, [=] {
        // Re-sending the application's own frequency is not an operator change:
        // a pending calibration start survives it.
        auto const pending_retune = m_pendingModeRetune;
        if (m_mode != "Echo" && requestNominalFrequencyChange (
              m_operatingFrequency.remembered (), FrequencyRequestOrigin::Automatic))
          {
            m_msk144basefreq = m_operatingFrequency.remembered ();  // This is needed for Hamradio Deluxe
            m_pendingModeRetune = pending_retune;
            m_pendingModeRetune.follow (m_operatingFrequency.snapshot ().rx);
          }
      });
#endif
    });
  m_multi_settings->create_menu_actions (this, ui->menuConfig);
  m_configurations_button = m_rigErrorMessageBox.addButton (tr ("Configurations...")
                                                            , QMessageBox::ActionRole);
  m_catSearchButton = m_rigErrorMessageBox.addButton (tr ("Find CAT settings...")
                                                      , QMessageBox::ActionRole);

  // set up message text validators
  ui->tx1->setValidator (new QRegExpValidator {MainWindow::message_alphabet, this});
  ui->tx2->setValidator (new QRegExpValidator {MainWindow::message_alphabet, this});
  ui->tx3->setValidator (new QRegExpValidator {MainWindow::message_alphabet, this});
  ui->tx4->setValidator (new QRegExpValidator {MainWindow::message_alphabet, this});
  ui->tx5->setValidator (new QRegExpValidator {MainWindow::message_alphabet, this});
  ui->tx6->setValidator (new QRegExpValidator {MainWindow::message_alphabet, this});

  // Free text macros model to widget hook up.
  ui->tx5->setModel (m_config.macros ());
  connect (ui->tx5->lineEdit(), &QLineEdit::editingFinished,
           [this] () {on_tx5_currentTextChanged (ui->tx5->lineEdit()->text());});
  connect(&m_guiTimer, &QTimer::timeout, this, &MainWindow::guiUpdate);
  m_guiTimer.start(100);   //### Don't change the 100 ms! ###

  stopWRTimer.setSingleShot(true);
  connect(&stopWRTimer, &QTimer::timeout, this, &MainWindow::stopWRTimeout);

  stopWCTimer.setSingleShot(true);
  connect(&stopWCTimer, &QTimer::timeout, this, &MainWindow::stopWCTimeout);

  m_pounceSelectionTimer.setSingleShot (true);
  connect (&m_pounceSelectionTimer, &QTimer::timeout, this, [] {pounce = false;});

  ptt0Timer.setSingleShot(true);
  connect(&ptt0Timer, &QTimer::timeout, this, &MainWindow::stopTx2);

  ptt1Timer.setSingleShot(true);
  connect(&ptt1Timer, &QTimer::timeout, this, &MainWindow::startTx2);

  m_jttyTxWatchdog.setSingleShot(true);
  connect(&m_jttyTxWatchdog, &QTimer::timeout, this, &MainWindow::handleJttyTxWatchdog);
  m_jttyEnqueueWatchdog.setSingleShot (true);
  connect (&m_jttyEnqueueWatchdog, &QTimer::timeout,
           this, &MainWindow::handleJttyEnqueueTimeout);
#ifdef WIN32
  m_mmttyHandoffWatchdog.setSingleShot (true);
  connect (&m_mmttyHandoffWatchdog, &QTimer::timeout,
           this, &MainWindow::handleMmttyHandoffTimeout);
#endif

  m_refSpecTimer.setInterval(1000);
  connect(&m_refSpecTimer, &QTimer::timeout, this, &MainWindow::updateReferenceSpectrumCountdown);

  p1Timer.setSingleShot(true);
  connect(&p1Timer, &QTimer::timeout, this, &MainWindow::startP1);

  logQSOTimer.setSingleShot(true);
  connect (&logQSOTimer, &QTimer::timeout, this, &MainWindow::processLogRequests);
  m_repeatDeadline.setSingleShot (true);
  m_repeatDeadline.setTimerType (Qt::PreciseTimer);
  connect (&m_repeatDeadline, &QTimer::timeout, this, [this] {
    endQsoRepeat (QsoRepeatEnd::Deadline);
  });
  connect (m_logDlg.data (), &QDialog::finished, this, [this] (int result) {
    if (m_openLogQso) {
      if (result != QDialog::Accepted
          && m_openLogQso->context->logState == QsoCompletion::LogState::Pending)
        m_openLogQso->context->logState = m_openLogQso->context->confirmedAt.isValid ()
          ? QsoCompletion::LogState::Declined : QsoCompletion::LogState::None;
      m_openLogQso.reset ();
    }
    logQSOTimer.start (0);
  });

  tuneButtonTimer.setSingleShot(true);
  connect(&tuneButtonTimer, &QTimer::timeout, this, &MainWindow::end_tuning);

  rigTuneTimer.setSingleShot (true);
  connect (&rigTuneTimer, &QTimer::timeout, this, [this] {
      m_pendingRigTune = false;
      m_config.transceiver_tune (false);
      ui->tuneButton->setChecked (false);
      ui->tuneButton->setText (tr ("Tune")); // IC8TEM-Claude (5/12, Tune tr): testo traducibile
    });

  tuneATU_Timer.setSingleShot(true);
  connect(&tuneATU_Timer, &QTimer::timeout, this, &MainWindow::stopTuneATU);

  // Checked before every open of the footswitch port, including reconnects:
  // on Linux a /dev/serial/by-id/... name only resolves once its adapter is
  // plugged in, so a clash can appear after the check in Settings.
  m_footswitch.setPortGuard ([this] (QString const&) {
      return m_config.footswitch_port_clash ()
        ? tr ("it is also the CAT or PTT port") : QString {};
    });
  connect (&m_footswitch, &FootswitchInput::pressed, this, &MainWindow::footswitchPressed);
  connect (&m_footswitch, &FootswitchInput::released, this, &MainWindow::footswitchReleased);
  connect (&m_footswitch, &FootswitchInput::error, this, [this] (QString const& reason) {
      statusBar ()->showMessage (reason); // stays until the next message
    });
  connect (&m_footswitch, &FootswitchInput::waitingForRelease, this, [this] {
      statusBar ()->showMessage (tr ("Footswitch is closed: release it to arm it"));
    });
  connect (&m_footswitch, &FootswitchInput::readyAfterRelease, this, [this] {
      showStatusMessage (tr ("Footswitch released: ready"));
    });
  m_footswitchLimitTimer.setSingleShot (true);
  m_footswitchLimitTimer.setInterval (footswitch_tx_limit_ms);
  connect (&m_footswitchLimitTimer, &QTimer::timeout, this, [this] {
      if (m_footswitchTune && m_tune)
        {
          stopFootswitchTx ();
          m_footswitchLimitReached = true;
          statusBar ()->showMessage (tr ("Footswitch transmission stopped after 3 minutes: "
                                         "release and press again to transmit"));
        }
    });
  connect (&m_footswitch, &FootswitchInput::restored, this, [this] (QString const& port) {
      showStatusMessage (tr ("Footswitch active again on %1").arg (port));
    });
  // Settings is about to open CAT or PTT (e.g. Test CAT) on the port the
  // running footswitch holds: let go of it first. It is started again
  // when Settings closes (applyFootswitchSettings refuses a clashing port).
  connect (&m_config, &Configuration::footswitch_port_needed, this, [this] {
      if (!(m_footswitch.isActive () || m_footswitch.isRetrying ())) return;
      stopFootswitchTx ();
      m_footswitch.stop ();
      m_footswitchPortReleased = true;
      statusBar ()->showMessage (tr ("Footswitch released: its port is needed for CAT or PTT"));
    });
  applyFootswitchSettings ();

  killFileTimer.setSingleShot(true);
  connect(&killFileTimer, &QTimer::timeout, this, &MainWindow::killWaveFile);

  uploadTimer.setSingleShot(true);
  connect(&uploadTimer, &QTimer::timeout, [this] () {uploadWSPRSpots ("FST4W" == m_mode);});

  TxAgainTimer.setSingleShot(true);
  connect(&TxAgainTimer, SIGNAL(timeout()), this, SLOT(TxAgain()));

  connect(m_wideGraph.data (), SIGNAL(setFreq3(int,int)),this,
          SLOT(setFreq4(int,int)));

  updateDecodeControls ();

  m_msg[0][0]=0;

  char const * const power[] = {"1 mW","2 mW","5 mW","10 mW","20 mW","50 mW","100 mW","200 mW","500 mW",
                  "1 W","2 W","5 W","10 W","20 W","50 W","100 W","200 W","500 W","1 kW"};
  for(auto i = 0u; i < sizeof power / sizeof power[0]; ++i)  { //Initialize dBm values
    auto dBm = int ((10. * i / 3.) + .5);
    ui->TxPowerComboBox->addItem (QString {"%1 dBm  %2"}.arg (dBm).arg (power[i]), dBm);
  }
  ui->respondComboBox->addItem(tr ("CQ: None"), static_cast<int> (AutoRespondPolicy::None));
  ui->respondComboBox->addItem(tr ("CQ: First"), static_cast<int> (AutoRespondPolicy::First));
  ui->respondComboBox->addItem(tr ("CQ: Max Dist"), static_cast<int> (AutoRespondPolicy::MaxDistance));
  ui->respondComboBox->addItem(tr ("CQ: Max dB"), static_cast<int> (AutoRespondPolicy::MaxSignal));
  ui->respondComboBox->addItem(tr ("CQ: Min dB"), static_cast<int> (AutoRespondPolicy::MinSignal));
  ui->respondComboBox->addItem(tr ("CQ: DXCC+Dist"), static_cast<int> (AutoRespondPolicy::NewDxccThenDistance));   // voce 4
  ui->respondComboBox->setItemData (ui->respondComboBox->count () - 1,
      tr ("Several replies to my CQ: first a new DXCC, then a new DXCC on this band, then a call not yet worked on this band; on a tie the farthest station. With Multi Answer on it works like First."),
      Qt::ToolTipRole);
  ui->respondComboBox->setMaxVisibleItems (ui->respondComboBox->count ());   // voce 4: tutte le voci insieme, senza scorrere
  // IC8TEM-Claude (12/12, IK0NHT su WhatsApp: «se io clicco su Wait and pounds lui mi dice auto CQ c'è CQ nessuno ...
  // non c'è l'opzione Chiama la stazione XYZ»): le voci «CQ: ...» valgono per le risposte al MIO CQ. Il fumetto della
  // tendina, dove l'operatore cerca, ora dice come chiamare una stazione precisa (aggancio, voce 90) e come restare in
  // attesa del DX dopo «Ferma la TX se il DX non e' decodificato» (casella «poi attendi il DX»)
  {
    auto tip = ui->respondComboBox->toolTip ();
    auto const extra = QStringLiteral ("<p>") + tr ("These choices are for the replies to <b>your</b> CQ. To call one station as soon as it is decoded (even unattended): write its call in <b>DX Call</b> and <b>right-click Enable Tx</b>. To keep waiting for the DX when it is not decoded: Settings › General, «then wait for the DX and call again when decoded».") + QStringLiteral ("</p>");
    int const end = tip.lastIndexOf (QLatin1String ("</body>"));
    ui->respondComboBox->setToolTip (end >= 0 ? tip.insert (end, extra) : tip + extra);
  }
  // IC8TEM-Claude (16/12, voce 453, IK3BNO): solo per le prove (NBM_TEST_GUI + NBM_BAND_CLICK=pb432,pb23,...): da 10 s,
  // ogni 25 s (il controllo della pillola finisce a 20 s), un clic sul pulsante di banda indicato; 6 s dopo ogni clic una
  // riga «Prova banda» con la frequenza
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_BAND_CLICK"))
    {
      auto const names = qEnvironmentVariable ("NBM_BAND_CLICK").split (QLatin1Char (','), Qt::SkipEmptyParts);
      for (int i = 0; i < names.size (); ++i)
        QTimer::singleShot (10000 + 25000 * i, this, [this, name = names[i].trimmed ()] {
            auto * b = findChild<QPushButton *> (name);
            LOG_INFO ("Prova banda: clic su " << name.toStdString () << (b ? "" : " (pulsante non trovato)")
                      << ", modo " << m_mode.toStdString () << ", da " << m_operatingFrequency.rx () << " Hz");
            if (b) b->click ();
            QTimer::singleShot (6000, this, [this, name] {
                LOG_INFO ("Prova banda: dopo " << name.toStdString () << " finestra su " << m_operatingFrequency.rx ()
                          << " Hz, banda " << operatingBand ().toStdString ());
              });
          });
    }
  // solo per le prove (NBM_TEST_GUI + NBM_CQ_MENU_DEMO=<png>): a 15 s sceglie «CQ: DXCC+Dist», apre il menu e lo
  // fotografa in <png>, poi mostra il fumetto della voce e lo fotografa in <png senza .png>-fumetto.png
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_CQ_MENU_DEMO"))
    QTimer::singleShot (15000, this, [this] {
        auto * c = ui->respondComboBox;
        int const i = c->findData (static_cast<int> (AutoRespondPolicy::NewDxccThenDistance));
        auto const tipText = c->itemData (i, Qt::ToolTipRole).toString ();
        c->setCurrentIndex (i);
        LOG_INFO ("Prova menu CQ: «" << c->currentText ().toStdString () << "» fumetto «" << tipText.toStdString ()
                  << "»" << (c->isVisible () ? "" : " (menu nascosto)"));
        c->showPopup ();
        QTimer::singleShot (1500, this, [this, c, tipText] {
            auto const file = qEnvironmentVariable ("NBM_CQ_MENU_DEMO");
            bool const ok = c->view ()->window ()->grab ().save (file);
            LOG_INFO ("Prova menu CQ: menu salvato in " << file.toStdString () << (ok ? "" : " (errore)"));
            c->hidePopup ();
            QToolTip::showText (c->mapToGlobal (QPoint {0, c->height ()}), tipText, c);
            QTimer::singleShot (800, this, [file] {
                QString tipFile = file;
                if (tipFile.endsWith (QLatin1String (".png"))) tipFile.chop (4);
                tipFile += QLatin1String ("-fumetto.png");
                for (auto * w : QApplication::topLevelWidgets ())
                  if (w->inherits ("QTipLabel") && w->isVisible ())
                    {
                      bool const saved = w->grab ().save (tipFile);
                      LOG_INFO ("Prova menu CQ: fumetto salvato in " << tipFile.toStdString () << (saved ? "" : " (errore)"));
                    }
              });
          });
      });

  RoundRobinSelection::initialize (*ui->RoundRobin, tr ("Random"));

  m_dateTimeRcvdRR73=QDateTime::currentDateTimeUtc();
  m_dateTimeSentTx3=QDateTime::currentDateTimeUtc();

  ui->labAz->setStyleSheet("border: 0px;");
  ui->labAz->setText("");
  auto t = "UTC   dB   DT Freq    " + tr ("Message");
  setDecodeHeadings(t, t);
  ui_initialize.finish ();
  PerformanceTrace::Phase settings_restore {m_startup_trace_run, "mainwindow.settings_restore"};
  readSettings();            //Restore user's setup parameters
  nbmUpdateTx1Tip ();        // IC8TEM-Claude (5/12, Tx1 dal clic destro): suggerimento del Tx1 con la preferenza letta
  nbmCqReturnSetup ();       // IC8TEM-Claude (11/12, voce 350): pulsante «Rientro CQ» e CQ memorizzato
  settings_restore.finish ();
  PerformanceTrace::Phase runtime_initialize {m_startup_trace_run, "mainwindow.runtime_initialize"};
  connect (ui->respondComboBox, QOverload<int>::of (&QComboBox::currentIndexChanged), this,
           [this] (int) {
             if (AutoRespondPolicy::None == autoRespondPolicy()) {
               m_autoRespondPeriodState.disarm();
             }
             check_button_color();
             cancelBestSPForCQSelection ();
           });
  m_audioThread.start (m_audioThreadPriority);

  {
    //delete any .quit file that might have been left lying around
    //since its presence will cause jt9 to exit a soon as we start it
    //and decodes will hang
    QFile quitFile {m_config.temp_dir ().absoluteFilePath (".quit")};
    while (quitFile.exists ())
      {
        if (!quitFile.remove ())
          {
            MessageBox::query_message (this, tr ("Error removing \"%1\"").arg (quitFile.fileName ())
                                       , tr ("Click OK to retry"));
          }
      }
  }

  {
    PerformanceTrace::Phase decoder_start {m_startup_trace_run, "decoder.start_request"};
    DecoderBackend::LaunchSettings launch;
    launch.programDirectory = m_appDir;
    launch.writeableDataDirectory = m_config.writeable_data_dir ().absolutePath ();
    launch.temporaryDirectory = m_config.temp_dir ().absolutePath ();
    launch.dataDirectory = m_decoderDataDir.absolutePath ();
    launch.environment = m_env;
    m_decoderBackend->start (launch);
  }

  {
    PerformanceTrace::Phase wisdom_import {m_startup_trace_run, "fft_wisdom.import"};
    auto fname {QDir::toNativeSeparators(m_config.writeable_data_dir ().absoluteFilePath ("wsjtx_wisdom.dat"))};
    fftwf_import_wisdom_from_filename (fname.toLocal8Bit ());
  }

  m_ntx = 6;
  ui->txrb6->setChecked(true);

  connect (&m_wav_load_coordinator, &WavLoadCoordinator::loadingChanged,
           this, [this] (bool) {
             updateDecodeControls ();
           });
  connect (&m_wav_load_coordinator, &WavLoadCoordinator::resultReady,
           this, &MainWindow::wav_file_loaded);

  connect (&watcher3, &QFutureWatcher<FastDecodeResult>::finished, this, [this] {
    auto const result = watcher3.result ();
    std::copy (result.arguments.begin (), result.arguments.end (), narg);
    std::memcpy (m_msg, result.messages.data (), sizeof m_msg);
    m_fastDecodePending = false;
    fast_decode_done ();
  });
  
  m_tci = m_config.is_tci();
  m_tci_audio = (m_config.tci_audio() && m_config.is_tci());
  m_tci_tx_audio = (m_config.tci_tx_audio() && m_config.is_tci());
  LOG_INFO ("Audio routing: RX " << (m_tci_audio ? "TCI" : "sound card") << ", TX " << (m_tci_tx_audio ? "TCI" : "sound card"));

  {
    PerformanceTrace::Phase audio_start {m_startup_trace_run, "audio.start_request"};
    if (!m_tci_audio) startSoundcardInputStream ();
    if (!m_tci_tx_audio) {
      if (!m_config.audio_output_device ().isNull ())
        {
          Q_EMIT initializeAudioOutputStream (m_config.audio_output_device ()
                                              , AudioDevice::Mono == m_config.audio_output_channel () ? 1 : 2
                                              , m_tx_audio_buffer_frames);
        }
      Q_EMIT transmitFrequency (ui->TxFreqSpinBox->value () - m_operatingFrequency.audioOffset ());
    }
  }
  // Connected only after the initial start so restoring the saved Full
  // Duplex state in readSettings () does not restart the stream.
  connect (ui->actionFull_Duplex_Mode, &QAction::toggled, this,
           [this] (bool) {applyRxAudioBufferSize ();});

  {
    PerformanceTrace::Phase logbook_initialize {m_startup_trace_run, "logbook.initialize_request"};
    enable_DXCC_entity (m_config.DXCC ());  // sets text window proportions and (re)inits the logbook
  }

  // this must be done before initializing the mode as some modes need
  // to turn off split on the rig e.g. WSPR
  {
    PerformanceTrace::Phase rig_start {m_startup_trace_run, "rig.start_request"};
    m_config.transceiver_online ();
  }
  bool vhf {m_config.enable_VHF_features ()};

  ui->txFirstCheckBox->setChecked(m_txFirst);
  morse_(const_cast<char *> (m_config.my_callsign ().toLatin1().constData()),
         const_cast<int *> (icw), &m_ncw, (FCL)m_config.my_callsign().length());
  PerformanceTrace::Phase mode_initialize {m_startup_trace_run, "mode.initialize"};
  on_actionWide_Waterfall_triggered();
  ui->cbShMsgs->setChecked(m_bShMsgs);
  ui->cbSWL->setChecked(m_bSWL);
  if(m_bFast9) m_bFastMode=true;
  ui->cbFast9->setChecked(m_bFast9 or m_bFastMode);

  set_mode (m_mode);
  ui->sbSubmode->setValue (vhf || m_mode == "Q65" || m_mode == "JT65" ? m_nSubMode : 0);   // voce 148: JT65 B/C senza VHF
  // IC8TEM-Claude (11/12, voce 270): lucchetti e fumetti di Q65 e JT65 quando pillole e tendine esistono gia'
  QTimer::singleShot (0, this, [this] {nbmExpRefresh (false);});

  if(m_mode=="MSK144") {
    if (m_tci_tx_audio) {
      QTimer::singleShot (5000, this, [=] {
        if (!operatingBand ().isEmpty ()) {
          Q_EMIT m_config.transceiver_trfrequency(1000.0);
        } else {
          rigFailure("TCI audio cannot be started as frequency is OOB");
        }
      });
    } else {
      Q_EMIT transmitFrequency (1000.0);
    }
  } else {
    if (m_tci_tx_audio) {
      QTimer::singleShot (5000, this, [=] {
        if (!operatingBand ().isEmpty ()) {
          Q_EMIT m_config.transceiver_trfrequency(ui->TxFreqSpinBox->value () - m_operatingFrequency.audioOffset ());
        } else {
          rigFailure("TCI audio cannot be started as frequency is OOB");
        }
      });
    } else {
      Q_EMIT transmitFrequency (ui->TxFreqSpinBox->value() - m_operatingFrequency.audioOffset ());
    }
  }

  if(m_tci_audio || m_tci_tx_audio)
  {
    QTimer::singleShot (5000, this, [=] {
      sync_tci_tx_volume (true);
      Q_EMIT m_config.transceiver_volume(m_config.volume());
    });
  }

  m_saveDecoded=ui->actionSave_decoded->isChecked();
  m_saveAll=ui->actionSave_all->isChecked();
  ui->TxPowerComboBox->setCurrentIndex(int(.3 * m_dBm + .2));
  ui->cbUploadWSPR_Spots->setChecked(m_uploadWSPRSpots);
  if((m_ndepth&7)==1) ui->actionQuickDecode->setChecked(true);
  if((m_ndepth&7)==2) ui->actionMediumDecode->setChecked(true);
  if((m_ndepth&7)==3) ui->actionDeepestDecode->setChecked(true);
  ui->actionInclude_averaging->setChecked(m_ndepth&16);
  ui->actionInclude_correlation->setChecked(m_ndepth&32);
  ui->actionEnable_AP_DXcall->setChecked(m_ndepth&64);
  ui->actionAuto_Clear_Avg->setChecked(m_ndepth&128);

  m_UTCdisk=-1;
  m_UTCdiskDateTime=QDateTime{}; // UTCDateTime of file being read from disk.
  m_fCPUmskrtd=0.0;
  m_bFastDone=false;
  m_bAltV=false;
  m_bNoMoreFiles=false;
  m_bDoubleClicked=false;
  m_bCallingCQ=false;
  m_contestModeHintShown=false;
  m_bDisplayedOnce=false;
  m_wait=0;
  m_isort=-3;
  m_max_dB=70;
  m_CQtype="CQ";
  fixStop();
  VHF_features_enabled(m_config.enable_VHF_features());
  m_wideGraph->setVHF(m_config.enable_VHF_features());

  connect( wsprNet, SIGNAL(uploadStatus(QString)), this, SLOT(uploadResponse(QString)));

  statusChanged();

  m_fastGraph->setMode(m_mode);
  m_wideGraph->setMode(m_mode);
  mode_initialize.finish ();

  connect (&minuteTimer, &QTimer::timeout, this, &MainWindow::bandHoppingTimer);
  // IC8TEM-Claude (4/12, JTDX-2): bande programmate per FT8, controllo a ogni minuto UTC
  connect (&minuteTimer, &QTimer::timeout, this, &MainWindow::nbmBandScheduleTick);
  connect (&minuteTimer, &QTimer::timeout, this, &MainWindow::on_the_minute);
  connect (&minuteTimer, &QTimer::timeout, this, &MainWindow::invalidate_frequencies_filter);

  minuteTimer.setSingleShot (true);
  minuteTimer.start (ms_minute_error () + 60 * 1000);

  connect (&splashTimer, &QTimer::timeout, this, &MainWindow::splash_done);
  splashTimer.setSingleShot (true);
  splashTimer.start (20 * 1000);

  m_bMyCallStd=stdCall(m_config.my_callsign ()); //ft8md
  m_bHisCallStd=stdCall(m_hisCall); //ft8md

  m_specOp=m_config.special_op_id();

  // Starting in FT8 Hound mode needs this initialization
  if (m_specOp==SpecOp::HOUND) {
      on_ft8Button_clicked();
      QTimer::singleShot (50, this, [=] {ui->houndButton->click();});
  }

  auto const activityLabel = specOpLabel();
  ui->labDXped->setText(activityLabel);
  ui->labDXped->setVisible(!activityLabel.isEmpty());
  updateHoundVerificationStyle ();
  ui->pbBestSP->setVisible(m_mode=="FT4");

  update_foxLogWindow_rate(); // update the rate on the window
  check_button_color();
  {
    PerformanceTrace::Phase tx_log_load {m_startup_trace_run, "tx_log.load"};
    read_txLog();
  }
  {
    PerformanceTrace::Phase ignore_list_load {m_startup_trace_run, "ignore_list.load"};
    read_ignoreList();
  }
  // IC8TEM-Claude (12/12, voce 397 D4, IC8TEM: «Meno RAM»): ALLCALL7.TXT (circa 1,5 MB di testo in memoria) non si
  // legge piu' all'avvio: serve solo a «Reduce false decodes» in FT8 a thread singolo sotto -20 dB, e lo legge
  // applyExperimentalFT8Filter la prima volta che serve davvero
  if (ui->actionRemove_after_30days->isChecked ()) {
    PerformanceTrace::Phase saved_audio_cleanup {m_startup_trace_run, "saved_audio.cleanup"};
    remove_old_files(m_config.save_directory().absolutePath(), 30); // remove saved audio files after 30 days
  }

  {
    PerformanceTrace::Phase ephemeris_initialize {m_startup_trace_run, "jpl_ephemeris.initialize"};
    QString jpleph = m_config.data_dir().absoluteFilePath("JPLEPH");
    jpl_setup_(const_cast<char *>(jpleph.toLocal8Bit().constData()),256);
  }

#ifdef WIN32
  // backup libhamlib-4.dll file, so it is still available after the next program update
  QDir dataPath = QCoreApplication::applicationDirPath();
  QFile f {dataPath.absolutePath() + "/" + "libhamlib-4_old.dll"};
  if (!f.exists()) {
      QFile::copy(dataPath.absolutePath() + "/" + "libhamlib-4.dll", dataPath.absolutePath() + "/" + "libhamlib-4_old.dll");
      QTimer::singleShot (5000, this, [=] {  //wait until hamlib has been started
        extern char* hamlib_version2;
        QString hamlib = QString(QLatin1String(hamlib_version2));
        m_settings->beginGroup("Configuration");
        m_settings->setValue ("HamlibBackedUp", hamlib);
        m_settings->endGroup();
      });
  }
#endif
  ui->sbToneSpacing->values({10, 15, 20, 25, 30});
  QTimer::singleShot (4000, this, [=] {programStart=false;});

  // NBMODES-IC8TEM: popup di adattamento al computer (solo se il computer o i monitor sono cambiati)
  // e voce di menu per rivederlo.
  {
    auto adapt = new QAction {tr ("Adapt to this computer..."), this};
    adapt->setObjectName (QStringLiteral ("nbmActAdaptComputer"));   // IC8TEM-Claude (5/12, menu ad albero)
    connect (adapt, &QAction::triggered, this, [this] { nbm::showHostAdaptation (this, m_settings, true); });
    ui->menuHelp->addSeparator ();
    ui->menuHelp->addAction (adapt);
    QTimer::singleShot (1500, this, [this] { if (m_valid && isVisible ()) nbm::showHostAdaptation (this, m_settings); });
  }

  // NBMODES-IC8TEM: elenco esclusi modificabile, filtro "non LoTW", CSV LoTW e CALL3.TXT aggiornati ogni giorno
  {
    auto menu_of = [this] (QAction * a) -> QMenu * {
      for (auto * m : findChildren<QMenu *> ()) if (m->actions ().contains (a)) return m;
      return nullptr;
    };
    auto insert_after = [] (QMenu * m, QAction * ref, QAction * a) {
      auto const acts = m->actions ();
      auto const i = acts.indexOf (ref);
      if (i >= 0 && i + 1 < acts.size ()) m->insertAction (acts[i + 1], a); else m->addAction (a);
    };
    m_nbmHideNonLotw = new QAction {tr ("Hide stations that do not use LoTW"), this};
    m_nbmHideNonLotw->setCheckable (true);
    m_nbmHideNonLotw->setToolTip (tr ("Hides callsigns that have not uploaded to LoTW within the configured number of days (Settings › Colors). Stations calling you always stay visible."));
    m_nbmHideNonLotw->setChecked (m_settings->value ("NBM/HideNonLotw", false).toBool ());
    connect (m_nbmHideNonLotw, &QAction::toggled, this, [this] (bool on) { m_settings->setValue ("NBM/HideNonLotw", on); });
    if (auto * m = menu_of (ui->actionHideIgnored)) insert_after (m, ui->actionHideIgnored, m_nbmHideNonLotw);
    {
      // IC8TEM-Claude (4/12, da JTDX): filtri per tipo di messaggio, solo FT8/FT4; i messaggi che
      // contengono il mio nominativo restano visibili, «Scavalca» (Bypass) li mostra tutti
      auto make = [this] (QString const& text, QString const& tip, QString const& key) {
          auto * a = new QAction {text, this};
          a->setCheckable (true);
          a->setToolTip (tip);
          a->setChecked (m_settings->value (key, false).toBool ());
          connect (a, &QAction::toggled, this, [this, key] (bool on) { m_settings->setValue (key, on); });
          return a;
        };
      m_nbmHideFreeText = make (tr ("Hide free-text messages"),
                                tr ("FT8/FT4: hides free-text messages (not CQ). Messages with your callsign always stay visible."),
                                "NBM/HideFreeText");
      m_nbmHideContest = make (tr ("Hide contest messages"),
                               tr ("FT8/FT4: hides CQ FD/RU/TEST and contest exchanges (RST 5x9, Field Day class). Messages with your callsign always stay visible."),
                               "NBM/HideContest");
      m_nbmHideTelemetry = make (tr ("Hide telemetry messages"),
                                 tr ("FT8: hides telemetry messages (a single hexadecimal word)."),
                                 "NBM/HideTelemetry");
      // IC8TEM-Claude (11/12, voce 252, IC8TEM: «da 250 a 255»): altri tre filtri di JTDX 2.2.160 rc9, tutti i modi
      m_nbmHideHashCall = make (tr ("Hide messages with unknown callsign <...>"),
                                tr ("Hides messages with a callsign that could not be resolved (<...>): you cannot answer them. Messages with your callsign always stay visible."),
                                "NBM/HideHashCall");
      m_nbmHideUnknownDxcc = make (tr ("Hide unknown DXCC"),
                                   tr ("Hides messages from a callsign that is in no DXCC entity of cty.dat (often a false decode). Messages with your callsign and the DX in progress always stay visible."),
                                   "NBM/HideUnknownDxcc");
      m_nbmOnlyCqEnds = make (tr ("Show only CQ, RR73 and 73"),
                              tr ("Shows only CQ/QRZ and the messages that end a QSO (RR73, 73): who is free now or in a moment. Messages with your callsign and the DX in progress always stay visible; «Bypass» shows everything."),
                              "NBM/OnlyCqEnds");
      if (auto * m = menu_of (m_nbmHideNonLotw))
        {
          insert_after (m, m_nbmHideNonLotw, m_nbmOnlyCqEnds);
          insert_after (m, m_nbmHideNonLotw, m_nbmHideUnknownDxcc);
          insert_after (m, m_nbmHideNonLotw, m_nbmHideHashCall);
          insert_after (m, m_nbmHideNonLotw, m_nbmHideTelemetry);
          insert_after (m, m_nbmHideNonLotw, m_nbmHideContest);
          insert_after (m, m_nbmHideNonLotw, m_nbmHideFreeText);
        }
      // IC8TEM-Claude (17/12, voce 465, IC8TEM: funzioni nuove «Nascondi le mie TX» e «Prefisso e stato»): due opzioni
      // delle righe che vengono da JTDX (NbmJtdxLineOptions.hpp). Il fumetto e' in NbmMenuTipTexts.cpp; il posto nel
      // menu lo da' nbmMenuTree (Decodifica › Righe da mostrare, Vista › Aspetto)
      auto * partialTx = make (tr ("Hide partially transmitted messages"), {}, "NBM/HidePartialTx");
      partialTx->setObjectName (QStringLiteral ("nbmActHidePartialTx"));
      nbm::hidePartialTx () = partialTx->isChecked ();
      connect (partialTx, &QAction::toggled, this, [] (bool on) {nbm::hidePartialTx () = on;});
      auto * prefixBeside = make (tr ("Country prefix beside the name"), {}, "NBM/PrefixBesideCountry");
      prefixBeside->setObjectName (QStringLiteral ("nbmActCountryPrefix"));
      nbm::prefixBesideCountry () = prefixBeside->isChecked ();
      connect (prefixBeside, &QAction::toggled, this, [] (bool on) {nbm::prefixBesideCountry () = on;});
    }

    auto edit = new QAction {tr ("Edit ignore list..."), this};
    edit->setObjectName (QStringLiteral ("nbmActEditIgnore"));   // IC8TEM-Claude (5/12, menu ad albero)
    connect (edit, &QAction::triggered, this, &MainWindow::nbmEditIgnoreList);
    auto call3_now = new QAction {tr ("Update CALL3.TXT now"), this};
    call3_now->setObjectName (QStringLiteral ("nbmActCall3Now"));   // IC8TEM-Claude (5/12, menu ad albero)
    connect (call3_now, &QAction::triggered, this, [this] { nbmUpdateCall3 (true); });
    m_nbmCall3Auto = new QAction {tr ("Update CALL3.TXT and LoTW every day"), this};
    m_nbmCall3Auto->setObjectName (QStringLiteral ("nbmActCall3Auto"));
    m_nbmCall3Auto->setCheckable (true);
    m_nbmCall3Auto->setChecked (m_settings->value ("NBM/DailyUpdates", true).toBool ());
    connect (m_nbmCall3Auto, &QAction::toggled, this, [this] (bool on) { m_settings->setValue ("NBM/DailyUpdates", on); });
    if (auto * m = menu_of (ui->actionErase_Ignore_List))
      {
        insert_after (m, ui->actionErase_Ignore_List, m_nbmCall3Auto);
        insert_after (m, ui->actionErase_Ignore_List, call3_now);
        insert_after (m, ui->actionErase_Ignore_List, edit);
      }

    m_nbmAdaptLoad = new QAction {tr ("Adapt the decoder to the PC's power"), this};
    m_nbmAdaptLoad->setObjectName (QStringLiteral ("nbmActAdaptLoad"));
    m_nbmAdaptLoad->setCheckable (true);
    m_nbmAdaptLoad->setToolTip (tr ("Measures how long each decode takes: if the PC cannot finish in time it lowers sensitivity, cycles or depth by itself, and raises them again when there is headroom. Your settings are not changed."));
    m_nbmAdaptLoad->setChecked (m_settings->value ("NBM/AdaptDecodeLoad", true).toBool ());
    connect (m_nbmAdaptLoad, &QAction::toggled, this, [this] (bool on) {
        m_settings->setValue ("NBM/AdaptDecodeLoad", on);
        m_nbmLoad.reset ();
        showStatusMessage (on ? tr ("Decoder adaptation to the PC on") : tr ("Decoder adaptation to the PC off: your settings apply"));
      });
    if (auto * m = menu_of (ui->actionDeepestDecode)) {m->addSeparator (); m->addAction (m_nbmAdaptLoad);}
    // IC8TEM-Claude (11/12, voce 193 = proposta Q1 di studi/PROPOSTE-Q65.md, IC8TEM: «Q1 Q2 Q5 Q7 sono d'accordo»):
    // periodo, sottomodo, F Tol, Max Drift, Tx Hz, media e ritardo EME giusti per l'uso, in un clic. La frequenza
    // della radio non si tocca.
    if (auto * m = menu_of (ui->actionDeepestDecode))
      {
        auto * sub = m->addMenu (tr ("Q65 presets by use"));
        sub->setObjectName (QStringLiteral ("nbmQ65PresetsMenu"));
        sub->setToolTipsVisible (true);
        for (auto const& p : nbm::q65preset::all ())
          {
            auto * a = sub->addAction (nbm::q65preset::tr (p.label));
            a->setObjectName (QStringLiteral ("nbmQ65Preset_") + QLatin1String (p.id));
            a->setToolTip (tr ("Q65 %1 s, submode %2, F Tol %3 Hz, Max Drift %4, Tx %5 Hz%6. The radio frequency is not changed.")
                           .arg (p.period).arg (QChar ('A' + p.submode)).arg (p.ftol).arg (p.maxDrift).arg (p.txHz)
                           .arg (p.emeDelay ? tr (", Decode after EME delay") : QString {}));
            QString const id {QLatin1String (p.id)};
            connect (a, &QAction::triggered, this, [this, id] {nbmApplyQ65Preset (id);});
          }
      }
    // IC8TEM-Claude (7/12, IC8TEM: «per ft8/ft4 mi serve», JTDX 2.2.160 rc9 «AGCc»): compensazione AGC del FT8.
    // Corregge i livelli di inizio e fine periodo abbassati dall'AGC della radio (segnali forti, fine della propria
    // trasmissione); se la differenza e' sotto 2 dB il decoder la lascia stare. Spenta di serie come in JTDX.
    m_nbmAgcc = new QAction {tr ("FT8 AGC compensation"), this};
    m_nbmAgcc->setObjectName (QStringLiteral ("nbmActAgcc"));
    m_nbmAgcc->setCheckable (true);
    m_nbmAgcc->setToolTip (tr ("As in JTDX (AGCc): evens out the start and end of the FT8 period when the radio's AGC lowered them (strong signals, end of your own transmission). Leave it off if the radio's AGC is off."));
    m_nbmAgcc->setChecked (m_settings->value ("NBM/AgcCompensation", false).toBool ());
    connect (m_nbmAgcc, &QAction::toggled, this, [this] (bool on) {
        m_settings->setValue ("NBM/AgcCompensation", on);
        LOG_INFO ("OPZIONE compensazione AGC FT8: " << (on ? "accesa" : "spenta"));
      });
    if (auto * m = menu_of (ui->actionDeepestDecode)) m->addAction (m_nbmAgcc);
    // 1.1.0: candidate list thinning di JTDX (FT8 multithread): Automatico = primi gradini del regolatore
    // (60%, 40%, 25% dei candidati prima di togliere sensibilita' e cicli), oppure un valore fisso per PC lenti
    if (auto * m = menu_of (ui->actionDeepestDecode))
      {
        auto * sub = m->addMenu (tr ("FT8 candidate thinning (slow PCs)"));
        sub->setObjectName (QStringLiteral ("nbmMenuThinning"));   // IC8TEM-Claude (5/12, menu ad albero)
        sub->setToolTip (tr ("Fewer FT8 candidates per pass, chosen by sync strength and distance from DT 0. On 40 test periods: 40% = 13% less time for 0.2% fewer decodes; 25% = 26% less time for 0.9% fewer."));
        sub->setToolTipsVisible (true);
        auto * grp = new QActionGroup {sub};
        int const cur = m_settings->value ("NBM/CandThin", 0).toInt ();
        for (auto const& v : QList<QPair<int, QString>> {{0, tr ("Automatic (only when the PC is at its limit)")},
                                                       {100, tr ("Off: all candidates")}, {60, "60%"}, {40, "40%"}, {25, "25%"}})
          {
            auto * a = sub->addAction (v.second);
            a->setCheckable (true);
            a->setChecked (cur == v.first);
            grp->addAction (a);
            int const val = v.first;
            connect (a, &QAction::triggered, this, [this, val, a] {
                m_settings->setValue ("NBM/CandThin", val);
                // IC8TEM-Claude (5/12, D11): cambiano i gradini del regolatore, si riparte da livello 0 (come gli altri menu del decoder)
                cancelPendingFt8Decode ("decoder setting changed");
                m_nbmLoad.reset ();
                LOG_INFO ("OPZIONE riduzione dei candidati FT8: " << a->text ().toStdString ());
              });
          }
      }

    {
      QDir data {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
      m_nbmG7 = new nbm::G7Locator {&m_network_manager, data.absoluteFilePath ("CALL3.TXT"), this};
      m_nbmG7->canWrite = [this] { return !(m_nbmCall3 && m_nbmCall3->busy ()); };
      // IC8TEM-Claude (18/12, voce 487, IC8TEM: «Riga nella barra di stato»): mentre l'indice di CALL3 si rilegge da
      // capo la barra di stato lo dice, solo se dopo 1 s non ha finito (con la lettura veloce della 486 ~0,4 s: di
      // solito solo sui PC lenti); si toglie solo se c'e' ancora quella riga. Segnale dal thread della finestra (486)
      auto * nbm_call3_busy = new QTimer {this};
      nbm_call3_busy->setSingleShot (true);
      connect (nbm_call3_busy, &QTimer::timeout, this, [this] {
          if (m_nbmG7 && m_nbmG7->indexBuildingNow ()) statusBar ()->showMessage (tr ("Preparing the callsign list…"));
        });
      connect (m_nbmG7, &nbm::G7Locator::indexBuilding, this, [this, nbm_call3_busy] (bool busy) {
          if (busy) {nbm_call3_busy->start (1000); return;}
          nbm_call3_busy->stop ();
          if (statusBar ()->currentMessage () == tr ("Preparing the callsign list…")) statusBar ()->clearMessage ();
        });
      if (m_nbmG7->indexBuildingNow ()) nbm_call3_busy->start (1000);   // la prima rilettura parte nel costruttore
      // 1/12: il locatore di chi non lo scrive nella riga viene dalla memoria (in aria, poi CALL3.TXT): i colori restano
      nbm::knownGridLookup () = [this] (QString const& call) {
          auto g = m_decodedGridHistory.lookup (call);
          if (g.isEmpty () && m_nbmG7) g = m_nbmG7->known (call);
          return g;
        };
      auto g7 = new QAction {tr ("Fill in missing locators from G7VRD"), this};
      g7->setObjectName (QStringLiteral ("nbmActG7vrd"));   // IC8TEM-Claude (5/12, menu ad albero)
      g7->setCheckable (true);
      g7->setToolTip (tr ("For decoded callsigns that are missing from CALL3.TXT or have only a 4-character locator, asks the public G7VRD API for the 6-character locator (at most 40 per minute, once a day per callsign) and writes it to CALL3.TXT."));
      g7->setChecked (m_settings->value ("NBM/G7VRD", true).toBool ());
      m_nbmG7->setEnabled (g7->isChecked () && !QStandardPaths::isTestModeEnabled ());
      connect (g7, &QAction::toggled, this, [this] (bool on) { m_settings->setValue ("NBM/G7VRD", on); m_nbmG7->setEnabled (on); });
      if (auto * m = menu_of (ui->actionErase_Ignore_List)) insert_after (m, m_nbmCall3Auto, g7);
    }

    // Waterfall: GPU automatico / sempre GPU / sempre CPU (menu Visualizza)
    {
      auto * sub = ui->menuView->addMenu (tr ("Waterfall and spectrum drawing"));
      sub->setObjectName (QStringLiteral ("nbmMenuWfDraw"));   // IC8TEM-Claude (5/12, menu ad albero)
      auto * grp = new QActionGroup {sub};
      QStringList const names {tr ("Automatic (GPU if suitable)"), tr ("Always with the GPU"), tr ("Always with the CPU")};
      int const cur = int (nbm::gpuWaterfallSetting (m_settings));
      for (int i = 0; i < names.size (); ++i)
        {
          auto * a = sub->addAction (names[i]);
          a->setCheckable (true);
          a->setChecked (i == cur);
          grp->addAction (a);
          connect (a, &QAction::triggered, this, [this, i] {
              m_settings->setValue ("NBM/GpuWaterfall", i);
              // IC8TEM-Claude (17/12, voce 481): «Sempre con la GPU» scelto a mano vale anche dopo lo scatto della
              // guardia della memoria (che riparte da capo e puo' scattare di nuovo) e toglie il ricordo della scheda
              if (i == int (nbm::GpuWaterfall::On)) {m_nbmGpuLeakSeen = false; m_settings->remove ("NBM/GpuLeakCard");}
              nbmApplyGpuWaterfall ();
            });
        }
    }
    QTimer::singleShot (0, this, &MainWindow::nbmApplyGpuWaterfall);

    // IC8TEM-Claude (11/12, voce 193): solo per le prove a vista (NBM_TEST_GUI + NBM_Q65PRESET_DEMO=<id>): sceglie la
    // preimpostazione dal menu e dopo 1 s scrive nel registro cosa e' rimasto (Tx Hz dopo il ripristino rinviato,
    // frequenza della radio)
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_Q65PRESET_DEMO"))
      QTimer::singleShot (4000, this, [this] {
          auto const id = qEnvironmentVariable ("NBM_Q65PRESET_DEMO");
          auto const before = m_operatingFrequency.rx ();
          LOG_INFO ("Demo preimpostazione Q65 " << id.toStdString () << ": prima modo " << m_mode.toStdString ()
                    << ", Tx " << ui->TxFreqSpinBox->value () << " Hz, frequenza " << before);
          if (auto * a = findChild<QAction *> (QStringLiteral ("nbmQ65Preset_") + id)) a->trigger ();
          QTimer::singleShot (1000, this, [this, before] {
              LOG_INFO ("Demo preimpostazione Q65 dopo: modo " << m_mode.toStdString () << " " << m_TRperiod << " s, sottomodo "
                        << ui->sbSubmode->value () << ", F Tol " << ui->sbFtol->value () << ", Max Drift "
                        << ui->sbMaxDrift->value () << ", Tx " << ui->TxFreqSpinBox->value () << " Hz, EME "
                        << (m_config.decode_at_52s () ? "si" : "no") << ", frequenza " << m_operatingFrequency.rx ()
                        << (m_operatingFrequency.rx () == before ? " (invariata)" : " (CAMBIATA)"));
            });
        });

    // IC8TEM-Claude (11/12, voce 192): solo per le prove a vista (NBM_TEST_GUI + NBM_EMEDT_DEMO): righe Q65 e JT65
    // finte, una per tipo, per vedere il «DT?» sulle decodifiche aiutate con DT lontano dai 2,5 s dell'EME
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_EMEDT_DEMO"))
      QTimer::singleShot (4000, this, [this] {
          auto const band = m_config.bands ()->find (m_operatingFrequency.rx ());
          ui->decodedTextBrowser->new_period ();
          for (auto const * l : {"1200 -24  2.6 1000 :  CQ K1JT FN20                q3",      // EME vero: niente
                                 "1200 -26  0.3 1000 :  IK0TST K1JT FN20            q3",      // aiutata, DT 0,3: DT?
                                 "1200 -23  0.2 1000 :  CQ W3SZ FN20                q0",      // senza aiuti: niente
                                 "1200 -27 -0.4  950 #  CQ DL7APA JO62              d5"})     // JT65 Deep Search: DT?
            {
              DecodedText const d {QString::fromLatin1 (l)};
              ui->decodedTextBrowser->displayDecodedText (d, m_config.my_callsign (), m_mode, m_config.DXCC (), m_logBook,
                                                          band, m_config.ppfx ());
              LOG_INFO ("Demo DT EME riga: " << ui->decodedTextBrowser->document ()->lastBlock ().text ().toStdString ());
            }
          LOG_INFO ("Demo DT EME: " << (nbm::emedt::active (m_mode, m_config.enable_VHF_features (), m_config.decode_at_52s ())
                                         ? "attivo" : "spento"));
        });

    // IC8TEM-Claude (9/12, voce 34): solo per le prove a vista (NBM_TEST_GUI + NBM_DXCC_DEMO): righe finte in
    // Attivita' di banda e notifica del desktop per i DXCC nuovi (regole accese solo in memoria, per la prova)
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_DXCC_DEMO"))
      QTimer::singleShot (4000, this, [this] {
          nbm::notifyRules ().desktopAtno = nbm::notifyRules ().desktopNewBand = true;
          // senza audio non parte nessun periodo: banda presa dalla frequenza in uso
          auto const band = m_config.bands ()->find (m_operatingFrequency.rx ());
          ui->decodedTextBrowser->new_period ();
          for (auto const * m : {"CQ 3Y0J JD15", "CQ T33T RI49", "CQ DL1ABC JO62"})
            {
              DecodedText const d {QStringLiteral ("120000 -12  0.2 1200 ~  ") + QString::fromLatin1 (m)};
              ui->decodedTextBrowser->displayDecodedText (d, m_config.my_callsign (), m_mode, m_config.DXCC (), m_logBook,
                                                          band, m_config.ppfx ());
              auto const c = classifyDecode (d, m_mode, band, m_logBook);
              LOG_INFO ("Demo DXCC: banda " << band.toStdString () << ", " << c.sender.toStdString () << ", paese "
                        << (c.entity ? c.entity->identity (AD1CCty::EntityView::DXCC).name.toStdString () : std::string {"?"})
                        << ", segni " << c.highlights.size ());
              nbm::dxccDesktopAlert (c, band, m_logBook, this);
            }
        });

    // IC8TEM-Claude (11/12, voce 34 seguito, IC8TEM: «scarico dello stato DXCC … notifica … su Telegram»): stato DXCC
    // da Club Log (ogni 6 ore e all'avvio, cache su disco) e avvisi su Telegram; entrambi spenti di serie. Oggetti
    // piccoli, senza richieste finche' l'operatore non li accende (PC vecchi). Vedi widgets/NbmDxccOnline.hpp.
    nbm::installDxccOnline (this, m_settings, [this] {return m_config.my_callsign ();});

    // Memoria libera sotto 500 MB: prima il waterfall alla CPU, poi meno thread FT8, poi pausa di G7VRD
    m_nbmRamWatch = new QTimer {this};
    connect (m_nbmRamWatch, &QTimer::timeout, this, &MainWindow::nbmRamWatchdog);
    m_nbmRamWatch->start (10000);

    // Barra, fascia dei modi e fascia delle bande dei bozzetti (Main.dc) + menu Vista › Tema
    if (!QStandardPaths::isTestModeEnabled () || qEnvironmentVariableIsSet ("NBM_TEST_GUI"))
      {
        auto * bars = new nbm::TopBars {ui->centralWidget};
        using MI = nbm::TopBars::ModeItem;
        bars->addModeGroup (QList<MI> {{"FT8", ui->actionFT8}, {"FT4", ui->actionFT4}, {"FT2", nullptr},
                                       {"Q65", ui->actionQ65}, {"JT65", ui->actionJT65}});
        // D5: FSK441, JTMS, ISCAT, JT6M = MSK144 come modo della radio + modo MS di MSHV nel display MS
        auto msPill = [this] (QString const& m) {
            auto * a = new QAction {m, this};
            a->setObjectName (QStringLiteral ("nbmActMsMode") + m);   // voce 412
            a->setCheckable (true);
            a->setToolTip (tr ("%1 with the MSHV decoder and generator (LZ2HV), in the MS display").arg (m));
            connect (a, &QAction::triggered, this, [this, m] {nbmSelectMsMode (m);});
            m_nbmMsPills[m] = a;
            return a;
          };
        bars->addModeGroup (QList<MI> {{"MSK144", ui->actionMSK144}, {"MSKMS", msPill ("MSKMS")}, {"FSK441", msPill ("FSK441")},
                                       {"JTMS", msPill ("JTMS")}, {"ISCAT", msPill ("ISCAT")}, {"JT6M", msPill ("JT6M")}});
        m_nbmBars = bars;
        bars->addModeGroup (QList<MI> {{"PI4", nullptr}, {"WSPR", ui->actionWSPR}, {"Echo", ui->actionEcho}});
        // IC8TEM-Claude (7/12, voce 17, IC8TEM: «pillola EME: attiva solo Q65 e JT65 e toglie l'airscatter»)
        {
          m_nbmEmeAct = new QAction {QStringLiteral ("EME"), this};
          m_nbmEmeAct->setObjectName (QStringLiteral ("nbmActEmeView"));
          m_nbmEmeAct->setCheckable (true);
          m_nbmEmeAct->setToolTip (tr ("EME: only the Q65 and JT65 mode buttons, aircraft scatter off; click again to go back"));
          connect (m_nbmEmeAct, &QAction::toggled, this, [this] (bool on) {nbmSetEmeView (on, !m_nbmEmeStarting);});
          bars->addToggle (QStringLiteral ("EME"), m_nbmEmeAct);
        }
        // pulsanti dei modi scelti dall'utente, come i Mode Switcher Buttons di MSHV (1/12)
        bars->addModeHint ();
        bars->setLinkColor (nbm::themeColor (m_settings->value ("NBM/Theme", nbm::defaultThemeName ()).toString (), "muted"));   // IC8TEM-Claude (5/12, colonna destra)
        bars->setHiddenModes (m_settings->value ("NBM/HiddenModes").toStringList ());
        if (m_settings->value ("NBM/EmeView/On", false).toBool ())   // IC8TEM-Claude (7/12, voce 17)
          QTimer::singleShot (0, this, [this] {
              if (!m_nbmEmeAct) return;
              m_nbmEmeStarting = true;          // all'avvio NBM/EmeView/PrevAS resta quello salvato
              m_nbmEmeAct->setChecked (true);   // -> nbmSetEmeView (true, false); la pillola si accende
              m_nbmEmeStarting = false;
            });
        bars->setHiddenBands (m_settings->value ("NBM/HiddenBands").toStringList ());   // IC8TEM-Claude (4/12)
        // IC8TEM-Claude (9/12, voce 18): bande spente in Impostazioni › Frequenze
        connect (&m_config, &Configuration::hidden_bands_changed, this, &MainWindow::nbmApplyHiddenBands);
        connect (bars, &nbm::TopBars::openModeSettings, this, [this] {nbmModeButtonsDialog ();});
        {
          auto * act = new QAction {tr ("Mode and band buttons…"), this};
          act->setObjectName (QStringLiteral ("nbmActModeBandButtons"));   // IC8TEM-Claude (5/12, menu ad albero)
          connect (act, &QAction::triggered, this, [this] {nbmModeButtonsDialog ();});
          ui->menuView->addAction (act);
          nbmModeBandRowsSetup ();   // voce 478: «Mostra le righe Modo e Banda», subito sotto
        }
        connect (bars, &nbm::TopBars::openSpectrum, this, &MainWindow::on_actionWide_Waterfall_triggered);
        connect (bars, &nbm::TopBars::openMsDisplay, this, &MainWindow::nbmShowMsDisplaySoon);
        connect (bars, &nbm::TopBars::openBandSettings, this, [this] {
            m_config.select_frequencies_tab ();
            QTimer::singleShot (0, this, SLOT (on_actionSettings_triggered ()));
          });
        connect (bars, &nbm::TopBars::openSpotMap, this, [this] {
            // mappa degli spot WSPR del mio nominativo (pagina pubblica di wspr.rocks)
            QDesktopServices::openUrl (QUrl {QString {"https://wspr.rocks/livequery/?callsign=%1"}.arg (m_config.my_callsign ())});
          });
        ui->verticalLayout_6->insertWidget (0, bars);
        nbmBuildMockupLayout (bars);
        nbmUpdateTx1Tip ();   // IC8TEM-Claude (5/12, Tx1 dal clic destro, revisione): la disposizione ha riscritto il suggerimento di txb1
        // schermi piccoli (1366x768 e simili): fascia compatta
        if (auto * scr = screen ()) bars->setCompact (scr->availableGeometry ().height () < 800);
      }
    else
      {
        // IC8TEM-Claude (17/12, voce 479b): il giro dei tentativi di riconnessione (CAT e scheda audio, voce 31) e'
        // nel timer di nbmBuildMockupLayout, che in --test-mode senza NBM_TEST_GUI non si costruisce: le prove col rig
        // finto non vedevano mai un tentativo (con rigctl di rete senza server, ne' dopo aver avviato rigctld).
        // Senza la disposizione NBM lo stesso giro ogni 500 ms (nbmReconnectTick non usa i suoi riquadri senza
        // controllare che ci siano). Fuori dal modo di prova la disposizione c'e' sempre: per gli operatori non cambia.
        auto * t = new QTimer {this};
        connect (t, &QTimer::timeout, this, [this] {nbmReconnectTick ();});
        t->start (500);
      }
    QTimer::singleShot (0, this, &MainWindow::nbmProfSetup);   // IC8TEM-Claude (12/12): sottoprofili per nominativo
    nbmBandScheduleSetup ();   // IC8TEM-Claude (4/12, JTDX-2): voci «Bande programmate FT8» (menù FT8/FT4)
    nbmRxHopSetup ();          // IC8TEM-Claude (10/12, voce 202): ascolto a rotazione delle bande, solo RX
    {
      auto * sub = ui->menuView->addMenu (tr ("Theme"));
      sub->setObjectName (QStringLiteral ("nbmMenuTheme"));   // IC8TEM-Claude (5/12, menu ad albero)
      auto * grp = new QActionGroup {sub};
      auto const cur = m_settings->value ("NBM/Theme", nbm::defaultThemeName ()).toString ();
      for (auto const& name : nbm::themeNames ())
        {
          auto * a = sub->addAction (nbm::themeLabel (name));   // IC8TEM-Claude (8/12, B3): nome tradotto, chiave in data
          a->setData (name);
          a->setCheckable (true);
          a->setChecked (name == cur);
          grp->addAction (a);
          connect (a, &QAction::triggered, this, [this, name] {
              m_settings->setValue ("NBM/Theme", name);
              {
                bool const dark = name == "Notte" || name == "Nero" || name == "Scia meteorica";
                QSignalBlocker blk {ui->actionUse_Dark_Style};
                if (name != "WSJT-X classico") ui->actionUse_Dark_Style->setChecked (dark);
              }
              applyApplicationStyle (m_config.text_font (), ui->actionUse_Dark_Style->isChecked ());
              nbmApplyDecodeColors (name);
              nbmApplyWorkedStyle ();
            });
        }
    }

    {
      // NBMODES-IC8TEM: stile delle righe "gia' lavorato" (JTDX): sfondo verde e/o barrato o sottolineato
      auto * sub = ui->menuView->addMenu (tr ("Worked before"));
      sub->setObjectName (QStringLiteral ("nbmMenuWorkedBefore"));   // IC8TEM-Claude (5/12, menu ad albero)
      auto add = [this, sub] (QString const& text, char const * key, bool def) {
          auto * a = sub->addAction (text);
          a->setObjectName (QString::fromLatin1 (key));   // voce 412: nome per il fumetto
          a->setCheckable (true);
          a->setChecked (m_settings->value (key, def).toBool ());
          a->setData (QVariantList {QString::fromLatin1 (key), def});
          connect (a, &QAction::toggled, this, [this, key] (bool on) {
              m_settings->setValue (key, on);
              nbmApplyWorkedStyle ();
            });
          return a;
        };
      // IC8TEM-Claude (4/12, C13 revisione): le stesse chiavi si cambiano anche dalla scheda Notifiche
      // (ora anche «Highlight other standard messages» = NBM/ColorEveryLine): all'apertura il menu
      // rilegge le spunte, se no restavano vecchie e il primo clic riscriveva lo stesso valore
      connect (sub, &QMenu::aboutToShow, this, [this, sub] {
          for (auto * a : sub->actions ())
            {
              auto const d = a->data ().toList ();
              if (!a->isCheckable () || d.size () != 2) continue;
              QSignalBlocker block {a};
              auto on = m_settings->value (d[0].toString (), d[1]).toBool ();
              // sottolineato vale solo senza barrato (come nbmApplyWorkedStyle e la scheda Notifiche)
              if (d[0].toString () == QLatin1String {"NBM/WorkedUnderline"})
                on = on && !m_settings->value ("NBM/WorkedStrike", true).toBool ();
              a->setChecked (on);
            }
        });
      add (tr ("Colour every line (CQ, reports, RRR, 73)"), "NBM/ColorEveryLine", false);
      sub->addSeparator ();
      add (tr ("Green background"), "NBM/WorkedBackground", false);
      auto * strike = add (tr ("Strikethrough"), "NBM/WorkedStrike", true);
      auto * under = add (tr ("Underline"), "NBM/WorkedUnderline", false);
      connect (strike, &QAction::toggled, under, [under] (bool on) {if (on) under->setChecked (false);});
      connect (under, &QAction::toggled, strike, [strike] (bool on) {if (on) strike->setChecked (false);});
      sub->addSeparator ();
      add (tr ("Yellow underline: has copied me (PSKReporter)"), "NBM/PskUnderline", true);
      {
        // come segnare «mi ha ricevuto»: linea gialla, linea gialla spessa (3x) o rombo giallo
        auto * group = new QActionGroup {sub};
        int const cur = m_settings->value ("NBM/PskMark", 0).toInt ();
        int i = 0;
        for (auto const& t : {tr ("   as a thin yellow line"), tr ("   as a thick yellow line (3x)"), tr ("   as a yellow diamond")})
          {
            auto * a = sub->addAction (t);
            a->setObjectName (QStringLiteral ("NBM/PskMark%1").arg (i));   // voce 412
            a->setCheckable (true);
            a->setChecked (i == cur);
            group->addAction (a);
            connect (a, &QAction::triggered, this, [this, i] {
                m_settings->setValue ("NBM/PskMark", i);
                nbmApplyWorkedStyle ();
              });
            ++i;
          }
      }
      add (tr ("LoTW mark at the end of the line"), "NBM/LotwMark", true);
      m_nbmPsk = new nbm::PskHeard {&m_network_manager, this};
      m_nbmPskVal = new nbm::PskValidate {&m_network_manager, this};   // #9
      nbmApFilterSetup ();   // IC8TEM-Claude (5/12, filtro a priori): voce Vista «Benchmark a priori»
      nbmApplyWorkedStyle ();
      nbmApplyLogFilter ();
    }
    nbmStationCheckSetup ();   // IC8TEM-Claude (10/12, voce 211): Aiuto › Controllo della stazione
    nbmTxLockSetup ();         // IC8TEM-Claude (10/12, voce 212): Strumenti › Blocco della TX fra istanze
    nbmRigPowerSetup ();       // IC8TEM-Claude (16/12, voce 413): Strumenti › Accensione della radio (IZ0BTV)
    nbmDecodiumSetup ();       // IC8TEM-Claude (11/12, voci 230-237): idee da Decodium 4 (ALC, storico, priorita', ...)
    nbmWaitPounceSetup ();   // IC8TEM-Claude (9/12, voce 99): W&P e Locatori nei menu (prima del riordino)
    nbmListenSetup ();         // IC8TEM-Claude (16/12, voce 410): blocco di ascolto e voci nuove dei menu (prima del riordino)
    nbmMenuTree ();   // IC8TEM-Claude (5/12, menu ad albero): dopo tutte le voci aggiunte da codice
    nbmListenFillSlots ();     // voce 410: dopo il riordino, che toglie le azioni da tutti i menu dove stanno
    nbmCallInfoSetup ();   // IC8TEM-Claude (9/12, voce 66): Vista › Info nominativo
    nbmSbitxSetup ();   // IC8TEM-Claude (10/12, voci 181-185): idee dal firmware sBITX di VU3EXH (dopo il riordino dei menu)
    nbmMshvSetSetup ();   // IC8TEM-Claude (11/12, voci 220-234): impostazioni prese da MSHV (dopo il riordino dei menu)
    nbmBuildMainMenu ();   // IC8TEM-Claude (16/12, voce 400): per ultimo, i menu della barra dentro «☰»
    nbm::applyComboTips (this);   // IC8TEM-Claude (17/12, voce 412): fumetto per le voci delle tendine

    m_nbmDaily = new QTimer {this};
    connect (m_nbmDaily, &QTimer::timeout, this, &MainWindow::nbmDailyUpdates);
    m_nbmDaily->start (60 * 60 * 1000);
    QTimer::singleShot (20000, this, &MainWindow::nbmDailyUpdates);
  }
  nbmV496Setup ();   // IC8TEM-Claude (18/12, voce 496): collegamenti all'avvio (widgets/mainwindow_v496.cpp)

// this must be the last statement of constructor
  runtime_initialize.finish ();
  if (!m_valid) throw std::runtime_error {"Fatal initialization exception"};
}

void MainWindow::handle_leavingSettings ()
{
  inSettings = false;
}

void MainWindow::initialize_fonts ()
{
  set_application_font (m_config.text_font ());
  setDecodedTextFont (jttyDisplayFont ());
}

void MainWindow::splash_done ()
{
  m_splash && m_splash->close ();
}

void MainWindow::invalidate_frequencies_filter ()
{
  // every interval, invalidate the frequency filter, so that if any
  // working frequency goes in/out of scope, we pick it up.
  m_config.frequencies ()->filter_refresh ();
  ui->bandComboBox->update ();
}

void MainWindow::on_the_minute ()
{
  if (minuteTimer.isSingleShot ())
    {
      minuteTimer.setSingleShot (false);
      minuteTimer.start (60 * 1000); // run free
    }
  else
    {
        auto const& ms_error = ms_minute_error ();
        if (qAbs (ms_error) > 1000) // keep drift within +-1s
        {
          minuteTimer.setSingleShot (true);
          minuteTimer.start (ms_error + 60 * 1000);
        }
    }

  if (m_config.watchdog () && m_mode!="WSPR" && m_mode!="FST4W") {
    if (m_idleMinutes < m_config.watchdog ()) ++m_idleMinutes;
    update_watchdog_label ();
  } else {
    tx_watchdog (false);
  }
  update_foxLogWindow_rate(); // update the rate on the window
  updateHoundVerificationStyle ();
  m_houndVerified = false;
  if(!m_transmitting && m_mode=="FT8" && (QDateTime::currentMSecsSinceEpoch()-m_mslastTX) > 120000) m_lapmyc=0;
}



//--------------------------------------------------- MainWindow destructor
MainWindow::~MainWindow()
{
  nbm_all_box_open = nbm_tx_box_open = false;   // IC8TEM-Claude (17/12, voce 487): la finestra nuova puo' riavvisare
  nbmTxLockShutdown ();   // IC8TEM-Claude (10/12, voce 212): anche se closeEvent non e' passato
  m_footswitch.disconnect (this);
  m_footswitch.stop ();
  m_config.set_frequency_activity_provider ({});
  PerformanceTrace::Phase destructor {"mainwindow.destructor_body"};
  // IC8TEM-Claude (8/12, O9): lo spettro dentro la finestra (disposizione MSHV) esce prima che i suoi genitori lo cancellino
  if (m_wideGraph && m_wideGraph->nbmEmbedded ()) m_wideGraph->nbmSetHost (nullptr, false);
  // wav12 shares FFT state that main() releases after this window is destroyed.
  {
    PerformanceTrace::Phase wav_load_wait {"wav_load.shutdown_wait"};
    m_wav_load_coordinator.waitForFinished ();
  }
  if(m_astroWidget) m_astroWidget.reset ();
  if(m_QSYMessageCreatorWidget) m_QSYMessageCreatorWidget.reset ();
  if(m_QSYMessageWidget) m_QSYMessageWidget.reset ();
  if(m_qsymonitorWidget) m_qsymonitorWidget.reset ();
  {
    PerformanceTrace::Phase wisdom_export {"fft_wisdom.export"};
    auto fname {QDir::toNativeSeparators(m_config.writeable_data_dir ().absoluteFilePath ("wsjtx_wisdom.dat"))};
    fftwf_export_wisdom_to_filename (fname.toLocal8Bit ());
  }
  {
    PerformanceTrace::Phase audio_shutdown {"audio_thread.shutdown"};
    m_audioThread.quit ();
    m_audioThread.wait ();
  }
  {
    PerformanceTrace::Phase wav_save_wait {"wav_save.shutdown_wait"};
    m_saveWAVSynchronizer.waitForFinished ();
  }
  m_saveWAVSynchronizer.clearFutures ();
  remove_child_from_event_filter (this);
  if (ipc_qmap && mem_qmap.isAttached () && mem_qmap.lock ()) {
    clearQMapSharedMemory (ipc_qmap,
                           static_cast<std::size_t> (mem_qmap.size ()));
    mem_qmap.unlock ();
  }
// Force linking of Fortran function stdmsg().
  QString t="1234567890123456789012345678901234567";
  if(stdmsg_(const_cast <char *> (t.toLatin1().constData()),(FCL)37)) return;
}

void MainWindow::configureModeControlsLayout()
{
  ui->lower_panel_widget->setSizePolicy (QSizePolicy::Preferred, QSizePolicy::Maximum);
  ui->horizontalLayout_6->setStretch (0, 0);
  ui->horizontalLayout_6->setStretch (1, 1);
  ui->tabWidget->setSizePolicy (QSizePolicy::Expanding, QSizePolicy::Expanding);

  QPushButton * compactButtons[] = {
    ui->lookupButton, ui->addButton, ui->ignoreButton,
    ui->txb1, ui->txb2, ui->txb3, ui->txb4, ui->txb5, ui->txb6
  };
  for (auto * button : compactButtons) update_dynamic_property (button, "wsjtxCompact", true);

  // A designer minimum of 32 overrides the font/style minimumSizeHint and
  // clips FT8/JT65 at larger fonts. Let the layout use the real label hints.
  for (auto * button : {ui->houndButton, ui->ft8Button, ui->ft4Button,
                        ui->msk144Button, ui->q65Button, ui->jt65Button})
    button->setMinimumWidth (0);

  ui->horizontalLayout_2->setSpacing (2);
  ui->gridLayout_5->removeWidget (ui->label);
  ui->gridLayout_5->removeWidget (ui->outAttenuation);
  auto * driveLayout = new QVBoxLayout;
  driveLayout->setContentsMargins (0, 0, 0, 0);
  driveLayout->addWidget (ui->label, 0, Qt::AlignHCenter);
  driveLayout->addWidget (ui->outAttenuation, 1);
  ui->gridLayout_5->addLayout (driveLayout, 0, 7, 3, 1);
  for (auto * widget : {static_cast<QWidget *> (ui->logQSOButton),
                        static_cast<QWidget *> (ui->stopButton),
                        static_cast<QWidget *> (ui->monitorButton),
                        static_cast<QWidget *> (ui->EraseButton),
                        static_cast<QWidget *> (ui->ClrAvgButton),
                        static_cast<QWidget *> (ui->sbEchoAvg),
                        static_cast<QWidget *> (ui->DecodeButton),
                        static_cast<QWidget *> (ui->autoButton),
                        static_cast<QWidget *> (ui->stopTxButton),
                        static_cast<QWidget *> (ui->tuneButton),
                        static_cast<QWidget *> (ui->cbMenus)})
    {
      ui->horizontalLayout_2->setAlignment (widget, Qt::AlignVCenter);
    }

  ui->gridLayout_3->removeItem (ui->verticalLayout_14);
  ui->gridLayout_3->removeItem (ui->verticalLayout_13);

  ui->verticalLayout_14->removeWidget (ui->txFirstCheckBox);
  ui->verticalLayout_14->removeWidget (ui->TxFreqSpinBox);
  ui->verticalLayout_14->removeItem (ui->horizontalLayout_4);
  ui->verticalLayout_14->removeWidget (ui->RxFreqSpinBox);
  ui->verticalLayout_14->removeWidget (ui->rptSpinBox);
  ui->verticalLayout_14->removeWidget (ui->sbTR);

  ui->verticalLayout_13->removeItem (ui->submode_gridLayout);
  ui->verticalLayout_13->removeWidget (ui->cbHoldTxFreq);
  ui->verticalLayout_13->removeWidget (ui->opt_controls_stack);
  ui->verticalLayout_13->removeWidget (ui->sbSubmode);
  ui->verticalLayout_13->removeWidget (ui->syncSpinBox);
  ui->verticalLayout_13->removeWidget (ui->sbMaxDrift);

  auto * panel = new QWidget {ui->QSO_controls_widget};
  panel->setObjectName (QStringLiteral ("modeParameterPanel"));
  panel->setSizePolicy (QSizePolicy::Minimum, QSizePolicy::Preferred);
  auto * panelLayout = new QVBoxLayout {panel};
  panelLayout->setContentsMargins (0, 0, 0, 0);

  auto * checkboxRow = m_modeCheckboxRow = new QHBoxLayout;
  checkboxRow->setContentsMargins (0, 0, 0, 0);
  checkboxRow->setSpacing (12);
  checkboxRow->addWidget (ui->txFirstCheckBox);
  checkboxRow->addWidget (ui->cbHoldTxFreq);
  checkboxRow->addWidget (nbmMakeRxPeriodCombo (ui->QSO_controls_widget));   // IC8TEM-Claude (9/12, voce 97)
  checkboxRow->addStretch (1);

  auto * formPanel = new QWidget {panel};
  formPanel->setObjectName (QStringLiteral ("modeParameterForm"));
  formPanel->setSizePolicy (QSizePolicy::Maximum, QSizePolicy::Preferred);
  auto * form = new QGridLayout {formPanel};
  form->setContentsMargins (0, 0, 0, 0);
  auto makeLabel = [panel] (QString const& text, QWidget * buddy, char const * objectName)
    {
      auto * label = new QLabel {text, panel};
      label->setObjectName (QString::fromLatin1 (objectName));
      label->setAlignment (Qt::AlignLeft | Qt::AlignVCenter);
      label->setBuddy (buddy);
      return label;
    };

  m_txFrequencyLabel = makeLabel (
    tr ("Tx  ").trimmed (), ui->TxFreqSpinBox, "txFrequencyLabel");
  m_frequencyToleranceLabel = makeLabel (
    tr ("F Tol  ").trimmed (), ui->sbFtol, "frequencyToleranceLabel");
  m_rxFrequencyLabel = makeLabel (
    tr ("Rx  ").trimmed (), ui->RxFreqSpinBox, "rxFrequencyLabel");
  m_reportLabel = makeLabel (
    tr (" Report ").trimmed (), ui->rptSpinBox, "reportLabel");
  m_trPeriodLabel = makeLabel (
    tr ("T/R  ").trimmed (), ui->sbTR, "trPeriodLabel");
  m_submodeLabel = makeLabel (
    tr ("Submode ").trimmed (), ui->sbSubmode, "submodeLabel");
  m_maxDriftLabel = makeLabel (
    tr ("Max Drift  ").trimmed (), ui->sbMaxDrift, "maxDriftLabel");

  auto makeControlRow = [] (QWidget * label, QWidget * control)
    {
      auto * row = new QHBoxLayout;
      row->setContentsMargins (0, 0, 0, 0);
      row->setSpacing (4);
      row->addWidget (label);
      row->addWidget (control);
      return row;
    };

  m_frequencyToleranceRow = new QHBoxLayout;
  m_frequencyToleranceRow->setContentsMargins (0, 0, 0, 0);
  m_frequencyToleranceRow->setSpacing (4);
  ui->horizontalLayout_4->removeWidget (ui->sbFtol);
  m_frequencyToleranceRow->addLayout (ui->horizontalLayout_4);
  m_frequencyToleranceRow->addStretch (1);

  ui->TxFreqSpinBox->setPrefix ({});
  ui->TxFreqSpinBox->setSuffix (tr (" Hz"));
  ui->RxFreqSpinBox->setPrefix ({});
  ui->RxFreqSpinBox->setSuffix (tr (" Hz"));
  ui->sbFtol->setPrefix ({});
  ui->rptSpinBox->setPrefix ({});
  ui->sbTR->setPrefix ({});
  ui->sbTR->setSuffix (tr (" s"));
  ui->sbSubmode->setPrefix ({});
  ui->sbMaxDrift->setPrefix ({});

  for (auto * spinBox : {
       static_cast<QWidget *> (ui->TxFreqSpinBox),
       static_cast<QWidget *> (ui->sbFtol),
       static_cast<QWidget *> (ui->RxFreqSpinBox),
       static_cast<QWidget *> (ui->rptSpinBox),
       static_cast<QWidget *> (ui->sbTR),
       static_cast<QWidget *> (ui->sbSubmode),
       static_cast<QWidget *> (ui->sbMaxDrift)})
    {
      spinBox->setSizePolicy (QSizePolicy::Fixed, QSizePolicy::Fixed);
    }

  form->addLayout (makeControlRow (m_txFrequencyLabel, ui->TxFreqSpinBox), 0, 0, Qt::AlignLeft);
  form->addLayout (makeControlRow (m_submodeLabel, ui->sbSubmode), 0, 1, Qt::AlignLeft);
  form->addLayout (m_frequencyToleranceRow, 1, 0, Qt::AlignLeft);
  form->addLayout (makeControlRow (m_frequencyToleranceLabel, ui->sbFtol), 1, 1, Qt::AlignLeft);
  form->addLayout (makeControlRow (m_maxDriftLabel, ui->sbMaxDrift), 2, 1, Qt::AlignLeft);
  form->addLayout (makeControlRow (m_rxFrequencyLabel, ui->RxFreqSpinBox), 2, 0, Qt::AlignLeft);
  form->addLayout (makeControlRow (m_reportLabel, ui->rptSpinBox), 3, 0, Qt::AlignLeft);
  form->addWidget (ui->opt_controls_stack, 3, 1, Qt::AlignLeft);
  form->addLayout (makeControlRow (m_trPeriodLabel, ui->sbTR), 4, 0, Qt::AlignLeft);
  form->addWidget (ui->syncSpinBox, 4, 1, Qt::AlignLeft);
  form->setAlignment (Qt::AlignLeft | Qt::AlignTop);

  panelLayout->addLayout (checkboxRow);
  panelLayout->addWidget (formPanel, 0, Qt::AlignLeft);
  panelLayout->addLayout (ui->submode_gridLayout);
  panelLayout->addStretch (1);
  ui->gridLayout_3->addWidget (panel, 0, 0, 1, 2);
  delete ui->verticalLayout_14;
  delete ui->verticalLayout_13;

  ui->gridLayout_3->removeItem (ui->horizontalLayout_5);
  ui->horizontalLayout_5->removeWidget (ui->respondComboBox);
  auto * sequencingLayout = new QVBoxLayout;
  sequencingLayout->setContentsMargins (0, 0, 0, 0);
  sequencingLayout->addLayout (ui->horizontalLayout_5);
  ui->respondComboBox->setSizeAdjustPolicy (QComboBox::AdjustToContents);
  sequencingLayout->addWidget (ui->respondComboBox, 0, Qt::AlignLeft);
  ui->gridLayout_3->addLayout (sequencingLayout, 2, 0, 1, 2);

  for (auto * button : {ui->pb15A, ui->pb15C, ui->pb30B, ui->pb60C, ui->pb60D, ui->pb60E})
    {
      button->setMinimumWidth (0);
      button->setSizePolicy (QSizePolicy::MinimumExpanding, QSizePolicy::Fixed);
    }
}

void MainWindow::updateModeControlsLayout ()
{
  if (!m_modeCheckboxRow || ui->tabWidget->currentIndex () != 0) return;
  auto const bothVisible = !ui->txFirstCheckBox->isHidden () && !ui->cbHoldTxFreq->isHidden ();
  auto const checkboxWidth = ui->txFirstCheckBox->sizeHint ().width ()
    + ui->cbHoldTxFreq->sizeHint ().width () + m_modeCheckboxRow->spacing ();
  // Preserve the message editor's preferred width before reserving a single
  // checkbox row. The remaining width includes tabs, Next/Now and native buttons.
  auto const messageChrome = qMax (0, ui->tabWidget->width () - ui->tx1->width ());
  auto const requiredWidth = checkboxWidth + ui->horizontalLayout_6->spacing ()
    + messageChrome + ui->tx1->sizeHint ().width ();
  auto const availableCheckboxWidth = m_modeCheckboxRow->parentWidget ()->contentsRect ().width ();
  auto const direction = bothVisible && (ui->QSO_controls_widget->width () < requiredWidth
                                        || availableCheckboxWidth < checkboxWidth)
    ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight;
  if (m_modeCheckboxRow->direction () != direction)
    m_modeCheckboxRow->setDirection (direction);
}

bool MainWindow::decoderBackendRunning () const
{
  return m_decoderBackend->running ();
}

// IC8TEM-Claude (6/12, voce 9a): WAV corti dei ping MSK144 decodificati. fastSink chiama al 92% del periodo;
// l'audio si copia 0,2 s prima della fine (dopo, dec_data.d2 si riempie dall'inizio col periodo nuovo) e gli
// spezzoni si scrivono 2,5 s dopo la fine, quando sono arrivate anche le righe trattenute dalla doppia passata
// WSJT-X + MSHV (1,5 s dopo l'ultima). Nome: <periodo>_<ss.s>s.wav.
void MainWindow::nbmSavePingWavs (QString const& baseName, QString const& utc, Frequency frequency, QString const& dgrd)
{
  // fastSink arriva qui a ogni blocco dopo il 92% del periodo: una volta sola per periodo
  static QString scheduled;
  if (baseName == scheduled) return;
  scheduled = baseName;
  int const total = std::min (int (m_TRperiod * 12000.0), int (sizeof (dec_data.d2) / sizeof (dec_data.d2[0])));
  if (total <= 0) return;
  int const leftMs = std::max (0, int ((total - m_k0) / 12.0) - 200);   // fino a 0,2 s prima della fine
  auto data = std::make_shared<std::vector<short>> (total);
  QString const my_callsign = m_config.my_callsign ();
  QString const my_grid = m_config.my_grid ();
  QString const mode = m_mode;
  qint32 const sub_mode = m_nSubMode;
  QString const his_call = m_hisCall;
  QString const his_grid = m_hisGrid;
  QTimer::singleShot (leftMs, this, [=] {
      int const have = std::min (total, std::max (0, m_k0));   // campioni del periodo arrivati davvero
      if (have < total / 2) return;   // il periodo nuovo e' gia' cominciato (sistema molto in ritardo): niente WAV
      {
        QMutexLocker lock {&dec_data_mutex ()};
        std::copy (dec_data.d2, dec_data.d2 + have, data->begin ());
      }
      QTimer::singleShot (2700, this, [=] {
          QVector<double> times;
          for (int i = m_nbmPingTimes.size () - 1; i >= 0; --i)
            if (m_nbmPingTimes[i].first == utc)
              {
                times << m_nbmPingTimes[i].second;
                m_nbmPingTimes.removeAt (i);
              }
          auto const slices = nbm::pingSlices (times, 12000, have);
          if (!times.isEmpty ())
            LOG_INFO ("WAV MSK144 " << utc.toStdString () << ": " << slices.size () << " spezzoni per "
                      << times.size () << " decodifiche (solo i ping)");
          for (auto const& sl : slices)
            {
              QString const name = baseName + QStringLiteral ("_%1s").arg (sl.t, 4, 'f', 1, QLatin1Char {'0'});
              auto const future = QtConcurrent::run ([=] {
                  return Radio::WavFile::save (name, data->data () + sl.first, sl.count, my_callsign, my_grid,
                                               mode, sub_mode, frequency, his_call, his_grid, dgrd);
                });
              m_saveWAVSynchronizer.addFuture (future);
              m_saveWAVWatcher.setFuture (future);
            }
        });
    });
}

void MainWindow::save_wave_file(QString const& name, int samples, Frequency frequency,
                                QString const& dgrd)
{
  int const sample_capacity = static_cast<int> (sizeof (dec_data.d2) / sizeof (dec_data.d2[0]));
  if (samples <= 0 || samples > sample_capacity) {
    MessageBox::critical_message (this, tr ("Error Writing WAV File"),
                                  tr ("%1.wav: invalid sample count %2").arg (name).arg (samples));
    return;
  }

  auto data = std::make_shared<std::vector<short> > (samples);
  {
    QMutexLocker lock {&dec_data_mutex ()};
    std::copy (dec_data.d2, dec_data.d2 + samples, data->begin ());
  }

  QString const file_name = name;
  QString const my_callsign = m_config.my_callsign ();
  QString const my_grid = m_config.my_grid ();
  QString const mode = m_mode;
  qint32 const sub_mode = m_nSubMode;
  QString const his_call = m_hisCall;
  QString const his_grid = m_hisGrid;

  auto const futures = m_saveWAVSynchronizer.futures ();
  bool all_finished = true;
  for (auto const& future : futures) {
    if (!future.isFinished ()) {
      all_finished = false;
      break;
    }
  }
  if (all_finished) {
    m_saveWAVSynchronizer.clearFutures ();
  }

  auto const future = QtConcurrent::run ([file_name, data, samples, my_callsign, my_grid,
                                          mode, sub_mode, frequency, his_call, his_grid, dgrd] {
    return Radio::WavFile::save (file_name, data->data (), samples, my_callsign, my_grid,
                                 mode, sub_mode, frequency, his_call, his_grid, dgrd);
  });
  m_saveWAVSynchronizer.addFuture (future);
  m_saveWAVWatcher.setFuture (future);
}

//-------------------------------------------------------- writeSettings()

void MainWindow::update_tx5(const QString &qsy_text)
{
  if (m_hisCall=="") {
    QMessageBox::warning(this, "WSJT-X","There must be a callsign in the\n DX Call Box to send QSY Request");
  } else {
    ui->tx6->setText(expandTxMacros(qsy_text));
    ui->txb6->click();
    stopWRTimer.stop();
    if(!m_auto) {
      ui->autoButton->click();
      startWaitRetry(true, int(1750.0*m_TRperiod), m_dateTimeSeqStart, false);
    }
  }
}

void MainWindow::reply_tx5(const QString &qsy_reply)
{
  ui->tx6->setText(qsy_reply);
  ui->txb6->click();
  stopWRTimer.stop();
  if(!m_auto) ui->autoButton->click();
  startWaitRetry(true, int(1750.0*m_TRperiod), m_dateTimeSeqStart, false);
}

void MainWindow::setQSYMessageCreatorStatus(const bool &QSYMessageCreatorValue)
{
  m_QSYMessageCreatorValue = QSYMessageCreatorValue;
}

//---------------------------------------------------------- readSettings()

void MainWindow::checkMSK144ContestType()
{
  if(SpecOp::NONE != m_specOp)
    {
      if(m_mode=="MSK144" && SpecOp::EU_VHF < m_specOp)
        {
          MessageBox::warning_message (this, tr ("Improper mode"),
          "Mode will be changed to FT8. MSK144 not available if Fox, Hound, Field Day, FT Roundup, WW Digi. or ARRL Digi contest is selected.");
          on_actionFT8_triggered();
        }
    }
}

void MainWindow::set_application_font (QFont const& font)
{
  applyApplicationStyle (font, ui->actionUse_Dark_Style->isChecked ());
  qreal pointSize = m_config.text_font().pointSizeF();
  if (m_config.PWR_and_SWR()) {
      ui->label->setMinimumWidth (2.8*pointSize + 8);
      ui->label->setAlignment(Qt::AlignCenter);
      ui->outAttenuation->setMinimumWidth (2.8*pointSize + 8);
  }
}

void MainWindow::applyApplicationStyle (QFont const& chosenFont, bool dark)
{
  // IC8TEM-Claude (7/12, IC8TEM: «metti di default nella versione compatta il carattere ms shell dlg»): nella
  // vista compatta il carattere dell'interfaccia e' NBM/Layout/CompactFont (di serie MS Shell Dlg 2 a 8 punti,
  // quello delle finestre di dialogo di Windows); fuori resta quello scelto nelle Impostazioni
  QFont font = chosenFont;
  if (m_settings && m_settings->value ("NBM/Layout/Compact", false).toBool ())
    {
      QFont compactFont;
      if (compactFont.fromString (m_settings->value ("NBM/Layout/CompactFont",
                                                     QFont {QStringLiteral ("MS Shell Dlg 2"), 8}.toString ()).toString ()))
        font = compactFont;
    }
  QString darkStyleSheet;
  if (dark)
    {
      QFile file {":qdarkstyle/style.qss"};
      if (!file.open (QFile::ReadOnly | QFile::Text))
        {
          qWarning () << "Unable to load dark stylesheet";
          return;
        }
      QTextStream stream {&file};
      darkStyleSheet = stream.readAll ();
    }

  auto const nbmTheme = (QStandardPaths::isTestModeEnabled () && !qEnvironmentVariableIsSet ("NBM_TEST_GUI")) ? QString {"WSJT-X classico"}
    : m_settings->value ("NBM/Theme", nbm::defaultThemeName ()).toString ();
  {
    auto const c = [&nbmTheme] (char const * v) {return nbm::themeColor (nbmTheme, v);};
    if (!nbm::themeStyleSheet (nbmTheme).isEmpty ())
      {
        g_nbmIdle = QString {"QPushButton {background-color: %1; color: %2; border: 1px solid %3; border-radius: 10px; padding: 3px 11px; min-height: 18px; outline: none;}"}
          .arg (c ("pill"), c ("pillfore"), c ("pillborder"));
        g_nbmIdleDark = g_nbmIdle;
        g_nbmSel = QString {"QPushButton {background-color: %1; color: %2; border: 1px solid %1; border-radius: 10px; padding: 3px 11px; min-height: 18px; outline: none; font-weight: 600;}"}
          .arg (c ("accent"), c ("accentfore"));
        // IC8TEM-Claude (5/12, schermi piccoli): pulsanti delle bande sottili come le pillole dei modi
        if (nbm::isSmallScreen ())
          for (auto * s : {&g_nbmIdle, &g_nbmSel})
            s->replace (QStringLiteral ("padding: 3px 11px; min-height: 18px;"), QStringLiteral ("padding: 0px 7px; min-height: 0px; max-height: 16px; font-size: 8pt;"));
      }
    else
      {
        g_nbmIdle = QStringLiteral ("QPushButton {background-color: #e1e1e1; border: 1px solid #adadad; border-radius: 0px; padding: 3px; outline: none;}");
        g_nbmIdleDark = QStringLiteral ("QPushButton {background-color: #505F69; border: 1px solid #32414B; color: #F0F0F0; border-radius: 4px; padding: 3px; outline: none;}");
        g_nbmSel = QStringLiteral ("QPushButton {background-color: #00ff00; color: #000000; border: 1px solid #32414B; border-radius: 5px; padding: 3px; outline: none;}");
      }
    // IC8TEM-Claude (5/12, tema scuro): Nominativo DX a riposo nei colori del tema scuro (era un riquadro
    // grigio chiaro); acceso (Wait & Call, rosso) e avviso (giallo) restano come in WSJT-X
    g_nbmDarkTheme = nbm::isDarkTheme (nbmTheme);
    g_nbmDxCallIdle = g_nbmDarkTheme
      ? QString {"background-color: %1; color: %2; border-color: %3;"}.arg (c ("pill"), c ("fore2"), c ("pillborder"))
      : QStringLiteral ("background-color: #e1e1e1; color: #000000; border-color: #adadad;");
  }
  auto const styleSheet = nbm::applyThemeTo (main_window_style_sheet (
    m_base_style_sheet, nbm::themeStyleSheet (nbmTheme).isEmpty () ? darkStyleSheet : QString {},
    dark && nbm::themeStyleSheet (nbmTheme).isEmpty (), font), nbmTheme);
  if (qApp->font () != font) qApp->setFont (font);
  ui->outAttenuation->setProperty ("wsjtxDarkStyle", dark);
  if (qApp->styleSheet () != styleSheet)
    {
      // IC8TEM-Claude (8/12, vista compatta lenta): cambiare il foglio di stile dell'applicazione (il carattere
      // della vista compatta sta li') manda il cambio di stile a ogni widget, piu' volte a quelli dentro
      // contenitori con un loro stile; le tabelle «adatta al contenuto» delle finestre nascoste (Impostazioni ›
      // Frequenze e Stazioni) si rimisuravano su tutte le righe a ogni passata: ~4 s degli ~8 di ogni cambio.
      // Durante il cambio le tabelle delle finestre nascoste restano ferme, poi tornano come prima (una misura sola)
      struct Frozen {QPointer<QHeaderView> header; QVector<QHeaderView::ResizeMode> modes;};
      QVector<Frozen> frozen;
      for (auto * header : findChildren<QHeaderView *> ())
        {
          if (header->window ()->isVisible () || !header->count ()) continue;
          QVector<QHeaderView::ResizeMode> modes;
          bool fit = false;
          for (int i = 0; i < header->count (); ++i)
            {
              modes << header->sectionResizeMode (i);
              fit = fit || modes.back () == QHeaderView::ResizeToContents;
            }
          if (!fit) continue;
          header->setSectionResizeMode (QHeaderView::Interactive);
          frozen.push_back ({header, modes});
        }
      qApp->setStyleSheet (styleSheet);
      for (auto const& f : frozen)
        if (f.header)
          for (int i = 0; i < f.modes.size () && i < f.header->count (); ++i)
            f.header->setSectionResizeMode (i, f.modes[i]);
    }
  m_useDarkStyle = dark;
  // IC8TEM-Claude (5/12, colonna destra): collegamenti delle fasce Modo/Banda col colore del tema
  if (auto * bars = qobject_cast<nbm::TopBars *> (m_nbmBars.data ())) bars->setLinkColor (nbm::themeColor (nbmTheme, "muted"));
  m_wideGraph->setDarkStyle (dark);
  ui->tabWidget->setTabShape (dark ? QTabWidget::Rounded : QTabWidget::Triangular);
  check_button_color ();
  updateMainWindowControlSizes ();
  for (auto * widget : qApp->topLevelWidgets ()) widget->updateGeometry ();
}

void MainWindow::updateMainWindowControlSizes()
{
  auto setMinimumHintWidth = [] (QWidget * widget)
    {
      widget->setMinimumWidth (0);
      widget->ensurePolished ();
      widget->setMinimumWidth (widget->minimumSizeHint ().width ());
    };
  for (auto * widget : {static_cast<QWidget *> (ui->cbCQonly),
                        static_cast<QWidget *> (ui->cbBypass),
                        static_cast<QWidget *> (ui->lookupButton),
                        static_cast<QWidget *> (ui->addButton),
                        static_cast<QWidget *> (ui->ignoreButton),
                        static_cast<QWidget *> (ui->genStdMsgsPushButton)})
    {
      setMinimumHintWidth (widget);
    }

  ui->sbFtol_2->setMinimumWidth (0);
  ui->sbFtol_2->setMaximumWidth (QWIDGETSIZE_MAX);
  ui->sbFtol_2->ensurePolished ();
  auto const toleranceText = ui->sbFtol_2->prefix ()
    + QString::number (ui->sbFtol_2->maximum ()) + ui->sbFtol_2->suffix ();
  auto const toleranceChrome = ui->sbFtol_2->style ()->pixelMetric (
    QStyle::PM_ScrollBarExtent, nullptr, ui->sbFtol_2)
    + 2 * ui->sbFtol_2->style ()->pixelMetric (
      QStyle::PM_SpinBoxFrameWidth, nullptr, ui->sbFtol_2) + 4;
  ui->sbFtol_2->setMinimumWidth (qMax (
    ui->sbFtol_2->sizeHint ().width (),
    ui->sbFtol_2->fontMetrics ().horizontalAdvance (toleranceText) + toleranceChrome));

#if defined (Q_OS_WIN) || defined (Q_OS_LINUX)
  // These short action labels are not dialog confirmation buttons. Keep their
  // native decoration, but give the message editors the otherwise reserved space.
  for (auto * button : {static_cast<QPushButton *> (ui->lookupButton),
                        static_cast<QPushButton *> (ui->addButton),
                        static_cast<QPushButton *> (ui->ignoreButton)})
    {
      button->ensurePolished ();
      // Share the callsign row without imposing the style's dialog-button size
      // hint on its parent or reserving space from the message editors.
      button->setMinimumWidth (compactButtonSize (button).width ());
      button->setMaximumWidth (QWIDGETSIZE_MAX);
      button->setSizePolicy (QSizePolicy::Ignored, button->sizePolicy ().verticalPolicy ());
      ui->lookup_control_layout->setStretchFactor (button, 1);
    }
#endif
  for (auto * button : {static_cast<QPushButton *> (ui->txb1),
                        static_cast<QPushButton *> (ui->txb2),
                        static_cast<QPushButton *> (ui->txb3),
                        static_cast<QPushButton *> (ui->txb4),
                        static_cast<QPushButton *> (ui->txb5),
                        static_cast<QPushButton *> (ui->txb6)})
    {
      button->ensurePolished ();
      button->setFixedWidth (compactButtonSize (button).width ());
    }

  for (auto * button : {ui->monitorButton, ui->autoButton})
    {
      button->setMinimumWidth (0);
      button->ensurePolished ();
      auto text = button->text ();
      text.remove (QLatin1Char ('&'));
      auto const horizontalRoom = 4 * button->fontMetrics ().horizontalAdvance (QStringLiteral ("M"));
      button->setMinimumWidth (qMax (button->minimumSizeHint ().width (),
                                    button->fontMetrics ().horizontalAdvance (text) + horizontalRoom));
    }

  auto const actionTextHeight = ui->DecodeButton->fontMetrics ().height ();
  auto const compactActionHeight = actionTextHeight + actionTextHeight / 2;
  auto const prominentActionHeight = compactActionHeight + actionTextHeight / 4;
  auto setActionHeight = [] (QWidget * button, int preferredHeight)
    {
      button->setMinimumHeight (0);
      button->setMaximumHeight (QWIDGETSIZE_MAX);
      button->ensurePolished ();
      button->setMinimumHeight (preferredHeight);
    };
  for (auto * button : {ui->logQSOButton, ui->stopButton, ui->EraseButton,
                        ui->ClrAvgButton, ui->DecodeButton, ui->stopTxButton,
                        ui->tuneButton})
    {
      setActionHeight (button, compactActionHeight);
    }
  for (auto * button : {ui->monitorButton, ui->autoButton})
    {
      setActionHeight (button, prominentActionHeight);
    }

  ui->cbHoldTxFreq->setMinimumWidth (0);
  ui->cbHoldTxFreq->setMinimumHeight (0);
  ui->cbHoldTxFreq->ensurePolished ();
  ui->cbHoldTxFreq->setMinimumWidth (
    ui->cbHoldTxFreq->minimumSizeHint ().width ());
  ui->cbHoldTxFreq->setMinimumHeight (ui->cbHoldTxFreq->minimumSizeHint ().height ());

  constexpr int formControlSpacing = 4;
  struct FormRow
  {
    QLabel * label;
    QWidget * control;
    int extraWidth;
  };
  FormRow rows[] = {
    {m_txFrequencyLabel, ui->TxFreqSpinBox, 0},
    {m_rxFrequencyLabel, ui->RxFreqSpinBox, 0},
    {m_reportLabel, ui->rptSpinBox,
     ui->rptSpinBox->fontMetrics ().horizontalAdvance (QStringLiteral ("M"))},
    {m_trPeriodLabel, ui->sbTR, 0}
  };

  int commonRowWidth = 0;
  for (auto const& row : rows)
    {
      row.label->ensurePolished ();
      row.control->setMinimumWidth (0);
      row.control->setMaximumWidth (QWIDGETSIZE_MAX);
      row.control->ensurePolished ();
      commonRowWidth = qMax (commonRowWidth,
                             row.label->sizeHint ().width () + formControlSpacing
                             + row.control->minimumSizeHint ().width () + row.extraWidth);
    }
  for (auto const& row : rows)
    {
      row.control->setFixedWidth (commonRowWidth - row.label->sizeHint ().width ()
                                  - formControlSpacing);
    }

  {
    // sbFtol's range (and so its minimumSizeHint) changes per mode -- e.g.
    // on_actionMSK144_triggered() narrows it to 500 Hz, while switch_mode()'s
    // generic path widens it back to 1000 Hz for most other modes. Measure it
    // at its widest so the column doesn't end up sized for whichever mode
    // last called HintedSpinBox::values(), then restore the active mode's
    // actual range.
    constexpr int kMaxFrequencyToleranceHz = 1000;
    auto const savedMinimum = ui->sbFtol->minimum ();
    auto const savedMaximum = ui->sbFtol->maximum ();
    ui->sbFtol->setRange (qMin (savedMinimum, 1),
                          qMax (savedMaximum, kMaxFrequencyToleranceHz));
    alignFormColumn ({m_submodeLabel, m_frequencyToleranceLabel, m_maxDriftLabel},
                     {ui->sbSubmode, ui->sbFtol, ui->sbMaxDrift});
    ui->sbFtol->setRange (savedMinimum, savedMaximum);
  }
  updateFrequencyToleranceRowAlignment ();
}

void MainWindow::updateFrequencyToleranceRowAlignment()
{
  auto const leftMargin = m_frequencyToleranceLabel->isHidden ()
    ? m_txFrequencyLabel->sizeHint ().width () + 4 : 0;
  m_frequencyToleranceRow->setContentsMargins (leftMargin, 0, 0, 0);
}

void MainWindow::setDecodedTextFont (QFont const& font)
{
  ui->decodedTextBrowser->setContentFont (font);
  ui->decodedTextBrowser2->setContentFont (font);
  ui->Tx_Message->setFont (font);
  ui->houndQueueTextBrowser->setContentFont(font);
  ui->houndQueueTextBrowser->displayHoundToBeCalled(" ");
  ui->houndQueueTextBrowser->clear();

  ui->foxTxListTextBrowser->setContentFont(font);
  ui->foxTxListTextBrowser->displayHoundToBeCalled(" ");
  ui->foxTxListTextBrowser->clear();

  auto style_sheet = "QLabel {" + font_as_stylesheet (font) + '}';
  ui->lh_decodes_headings_label->setStyleSheet (ui->lh_decodes_headings_label->styleSheet () + style_sheet);
  ui->rh_decodes_headings_label->setStyleSheet (ui->rh_decodes_headings_label->styleSheet () + style_sheet);
  if (m_msgAvgWidget) {
    m_msgAvgWidget->changeFont (font);
  }
  if (m_foxLogWindow) {
    m_foxLogWindow->set_log_view_font (font);
  }
  if (m_contestLogWindow) {
    m_contestLogWindow->set_log_view_font (font);
    m_contestLogWindow->set_nQSO(m_logBook.contest_log()->n_qso());
  }
  if(m_ActiveStationsWidget != NULL) {
    m_ActiveStationsWidget->changeFont(font);
  }
  updateGeometry ();
}

// IC8TEM-Claude (11/12, voce 193): preimpostazioni Q65 per uso (widgets/NbmQ65Presets.hpp)
void MainWindow::nbmApplyQ65Preset (QString const& id)
{
  auto const * p = nbm::q65preset::find (id);
  if (!p) return;
  // revisione: niente cambi con il modo bloccato (riga di comando) o in trasmissione (periodo e XIT del modulatore)
  if (m_modeLocked || m_transmitting)
    {
      showStatusMessage (tr ("Q65 preset not applied: mode locked or transmitting"));
      return;
    }
  // IC8TEM-Claude (11/12, unione 1.9.0, IC8TEM: «q65 jt65, questi modi restano spenti, e si avvisa con fumetto e popup»):
  // le preimpostazioni Q65 per uso (voce 193: menu Decodifica, Aircraft scatter) passano al Q65 da sole: con il Q65
  // non ancora sbloccato prima il popup della voce 270, altrimenti niente
  if (m_mode != "Q65" && !nbmExpEnsureUnlocked (QStringLiteral ("Q65"))) return;
  // IC8TEM-Claude (11/12, revisione 1.9.0): il popup di sblocco e' modale e fa girare il ciclo degli eventi, intanto
  // puo' partire la TX della sequenza (FT8 con Abilita TX e CQ): ricontrolla prima di cambiare modo, periodo e Tx Hz.
  // Lo sblocco resta salvato, l'operatore riprova a TX finita
  if (m_modeLocked || m_transmitting || g_iptt == 1)
    {
      showStatusMessage (tr ("Q65 preset not applied: mode locked or transmitting"));
      return;
    }
  auto apply = [this, p, id] {
      if (m_mode != "Q65") return;
      if (p->emeDelay != m_config.decode_at_52s ())
        {
          m_config.set_decode_at_52s (p->emeDelay);
          if (p->emeDelay && m_config.auto_astro () && !ui->actionAstronomical_data->isChecked ())
            ui->actionAstronomical_data->setChecked (true);   // come setupQ65 con il ritardo EME
        }
      ui->sbTR->setValue (p->period);
      ui->sbSubmode->setValue (p->submode);
      ui->sbFtol->setValue (p->ftol);
      ui->sbMaxDrift->setValue (p->maxDrift);
      ui->TxFreqSpinBox->setValue (p->txHz);
      if (ui->actionInclude_averaging->isVisible ()) ui->actionInclude_averaging->setChecked (p->averaging);
      if (ui->actionAuto_Clear_Avg->isVisible ()) ui->actionAuto_Clear_Avg->setChecked (p->autoClear);
      fixStop ();   // il punto di decodifica dipende dal periodo e dal ritardo EME
      LOG_INFO ("Q65 preimpostazione " << id.toStdString () << ": " << p->period << " s, sottomodo " << p->submode
                << ", F Tol " << p->ftol << ", Max Drift " << p->maxDrift << ", Tx " << p->txHz << " Hz, EME "
                << (p->emeDelay ? "si" : "no") << ", VHF " << (m_config.enable_VHF_features () ? "si" : "no"));
      // revisione: un solo messaggio (i messaggi di stato in fila si coprivano)
      auto head = tr ("Q65 preset: %1").arg (nbm::q65preset::tr (p->label));
      if (!m_config.enable_VHF_features ())
        head += tr (" · averaging needs \"Enable VHF and submode features\" in Settings > General");
      nbmQ65CheckSettings (true, head);
    };
  if (m_mode == "Q65") {apply (); return;}
  // revisione: setupQ65 rimette dopo 50 ms la Tx Hz salvata (TxFreq_old), quindi la si salva prima; e il passaggio
  // al Q65 non risintonizza la radio (Preserve), come promette il menu
  m_settings->setValue ("TxFreq_old", p->txHz);
  requestModeChange ({QStringLiteral ("Q65"), ModeEntry::RetunePolicy::Preserve}, std::move (apply));
}

// IC8TEM-Claude (11/12, voce 193): avvisi sulle impostazioni Q65 (TX oltre il filtro, aircraft scatter a microonde
// senza Max Drift, 15 s in EME, F Tol larga su un PC a 2 core). always=false: solo se diversi dall'ultima volta.
// head: testo da mettere davanti (la preimpostazione appena scelta), mostrato anche senza avvisi.
void MainWindow::nbmQ65CheckSettings (bool always, QString const& head)
{
  if (m_mode != "Q65") return;
  nbm::q65preset::State s;
  s.dialHz = double (m_operatingFrequency.rx ());
  s.period = int (m_TRperiod);
  s.submode = ui->sbSubmode->value ();
  s.txHz = ui->TxFreqSpinBox->value ();
  s.ftol = ui->sbFtol->value ();
  s.maxDrift = ui->sbMaxDrift->value ();
  s.emeDelay = m_config.decode_at_52s ();
  s.slowPc = QThread::idealThreadCount () <= 2;
  auto const text = nbm::q65preset::warnings (s).join (QStringLiteral (" · "));
  static QString last;
  if (!always && text == last) return;
  last = text;
  if (!text.isEmpty ()) LOG_INFO ("Q65 avvisi: " << text.toStdString ());
  auto const shown = head.isEmpty () ? text : text.isEmpty () ? head : head + QStringLiteral (" · ") + text;
  if (!shown.isEmpty ()) showStatusMessage (shown);
}

void MainWindow::fixStop()
{
  m_hsymStop=179;
  if(m_mode=="WSPR") {
    m_hsymStop=396;
  } else if(m_mode=="Echo") {
    m_hsymStop=9;
  } else if (m_mode=="JT4"){
    m_hsymStop=176;
    if(m_config.decode_at_52s()) m_hsymStop=179;
  } else if (m_mode=="JT9"){
    m_hsymStop=173;
    if(m_config.decode_at_52s()) m_hsymStop=179;
  } else if (m_mode=="JT65"){
    m_hsymStop=174;
    if(m_config.decode_at_52s()) m_hsymStop=179;
  } else if (m_mode=="Q65"){
    m_hsymStop=48;                                  // 13.8 s
//    if(m_TRperiod==15 && m_config.decode_at_52s()) m_hsymStop=50;  // 14.1 s for Q65-15 EME
    if(m_TRperiod==30) {
      m_hsymStop=96;                                // 27.6 s
      if(m_config.decode_at_52s()) m_hsymStop=100;  // 28.8 s
    }
    if(m_TRperiod==60) m_hsymStop=196;              // 56.4 s
    if(m_TRperiod==120) m_hsymStop=408;             // 117.5 s
    if(m_TRperiod==300) m_hsymStop=1030;            // 296.6 s
  } else if (m_mode=="FreqCal"){
    m_hsymStop=((int(m_TRperiod/0.288))/8)*8;
  } else if (m_mode=="FT8") {
    if (usesFt8MtdFinal ()) {
      if (m_ft8DecoderStart==0) m_hsymStop=49;
      else if (m_ft8DecoderStart==1) {
        m_hsymStop=50;
        m_earlyDecode2=46;
      }
      else if (m_ft8DecoderStart==2) m_hsymStop=48;
      else if (m_ft8DecoderStart==3) m_hsymStop=49;
      else if (m_ft8DecoderStart==4) m_hsymStop=50;
    } else {
      m_hsymStop=50;
      m_earlyDecode2=47;
    }
  } else if (m_mode=="FT4") {
  m_hsymStop=21;
  } else if(m_mode=="FST4" or m_mode=="FST4W") {
    int stop[] = {39,85,187,387,1003,3107,6232};
    int stop_EME[] = {48,95,197,396,1012,3107,6232};
    int i=0;
    if(m_TRperiod==30) i=1;
    if(m_TRperiod==60) i=2;
    if(m_TRperiod==120) i=3;
    if(m_TRperiod==300) i=4;
    if(m_TRperiod==900) i=5;
    if(m_TRperiod==1800) i=6;
    if(m_config.decode_at_52s()) {
      m_hsymStop=stop_EME[i];
    } else {
      m_hsymStop=stop[i];
    }
  } else if(m_mode=="JTTY") {
    m_hsymStop=620;
  }
}

//-------------------------------------------------------------- dataSink()
void MainWindow::dataSink(qint64 frames)
{
  if (m_mode == "JTTY") {
    if (m_diskData) decodeJttyDisk(int(frames));
    return;
  }
  static float s[NSMAX];
  char line[80];
  int k(frames);
  auto fname {QDir::toNativeSeparators(m_config.writeable_data_dir ().absoluteFilePath ("refspec.dat")).toLocal8Bit ()};

  if(m_diskData) {
    dec_data.params.ndiskdat=1;
  } else {
    dec_data.params.ndiskdat=0;
    m_wideGraph->setDiskUTC(-1);
  }

  m_bUseRef=m_wideGraph->useRef();
  if(!m_diskData) {
    if (m_bClearRefSpec)
      {
        int count = 0;
        refspectrum_ (dec_data.d2, &count, &m_bClearRefSpec, &m_bRefSpec,
                      &m_bUseRef, fname.constData (), (FCL) fname.size ());
      }
    m_bClearRefSpec=false;
    m_referenceInput.consume (dec_data.d2, k, m_bRefSpec ? 1 : m_bUseRef ? 2 : 0,
      [&] (short * samples, int count) {
        refspectrum_ (samples, &count, &m_bClearRefSpec, &m_bRefSpec,
                      &m_bUseRef, fname.constData (), (FCL) fname.size ());
      });
  }
  if (usesJt9Process () && "Echo" != m_mode && "FreqCal" != m_mode)
    m_decoderBackend->acceptAudio (dec_data.d2, k);

  if(m_mode=="MSK144" or m_bFast9) {
    fastSink(frames);
    if(m_bFastMode) return;
  }


// Get power, spectrum, and ihsym
  dec_data.params.nfa=m_wideGraph->nStartFreq();
  // voce 483 (seguito), IC8TEM: «Decodifica sempre fino a 4000 Hz»: almeno 4000 Hz anche con lo spettro 0-3000 Hz
  dec_data.params.nfb=nbm::decodeband::highHz (m_wideGraph->Fmax());
  if(m_mode=="FST4") {
    dec_data.params.nfa=ui->sbF_Low->value();
    dec_data.params.nfb=ui->sbF_High->value();
  }
  int nsps=m_nsps;
  if(m_bFastMode) nsps=6912;
  int nsmo=m_wideGraph->smoothYellow()-1;
  bool bLowSidelobes=m_config.lowSidelobes();
  int npct=0;
  if(m_mode.startsWith("FST4")) npct=ui->sbNB->value();
  symspec_(&dec_data,&k,&nsps,&m_inGain,&bLowSidelobes,&nsmo,&m_px,s,
           &m_df3,&m_ihsym,&m_npts8,&m_pxmax,&npct);
  if(m_mode=="WSPR" or m_mode=="FST4W") wspr_downsample_(dec_data.d2,&k);
  if(m_ihsym <=0) return;
  if(ui) ui->signal_meter_widget->setValue(m_px,m_pxmax); // Update thermometer
  if(ui) nbmLevel (m_px, m_pxmax);   // NBMODES: barra MS stile MSHV
  nbmTciAgcFeed (m_px, m_pxmax);     // voce 91: guadagno RX via TCI (solo con la spunta)
  nbmRxAutoFeed (m_px, m_pxmax);     // voce 231: Vol RX automatico e avviso di ingresso saturo
  if(m_monitoring || m_diskData) {
    m_wideGraph->dataSink2(s,m_df3,m_ihsym,m_diskData,m_px);
  }
  if(m_mode=="MSK144") return;

  fixStop();
#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
  if (m_automated_test && m_mode == "FT8" && !m_diskData)
    Q_EMIT liveAudioTestFt8SchedulingPoint (
      m_ihsym, !decoderBusy () && m_decoderBackend->available ());
#endif
  if (m_mode == "FreqCal"
      // only calculate after 1st chunk, also skip chunk where rig
      // changed frequency
      && !(m_ihsym % 8) && m_ihsym > 8 && m_ihsym <= m_hsymStop) {
    int RxFreq=ui->RxFreqSpinBox->value ();
    int nkhz=(m_operatingFrequency.rx ()+RxFreq)/1000;
    int ftol = ui->sbFtol->value ();
    freqcal_(&dec_data.d2[0], &k, &nkhz, &RxFreq, &ftol, &line[0], (FCL)80);
    QString t=QString::fromLatin1(line);
    DecodedText decodedtext {t};
    ui->decodedTextBrowser->displayDecodedText (decodedtext, m_config.my_callsign(),
          m_mode, m_config.DXCC(), m_logBook, nominalRxBand (), m_config.ppfx());
    if (ui->measure_check_box->isChecked ()) {
      // Append results text to file "fmt.all".
      QFile f {m_config.writeable_data_dir ().absoluteFilePath ("fmt.all")};
      if (f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append)) {
        QTextStream out(&f);
        out << t
#if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
            << Qt::endl
#else
            << endl
#endif
          ;
        f.close();
      } else {
        MessageBox::warning_message (this, tr ("File Open Error")
                                     , tr ("Cannot open \"%1\" for append: %2")
                                     .arg (f.fileName ()).arg (f.errorString ()));
      }
    }
    if(m_ihsym==m_hsymStop && ui->actionFrequency_calibration->isChecked()) {
      freqCalStep();
    }
    if(m_position != 0) ui->decodedTextBrowser->horizontalScrollBar()->setValue(m_position);
  }

  if(m_ihsym==3*m_hsymStop/4) {
    m_dialFreqRxWSPR=m_operatingFrequency.rx ();
  }

  if(m_mode=="FT8") {
    if(m_ihsym==40 and decoderBusy ()) {
      recoverDecoderAtBoundary ("FT8 symbol-40 boundary", false);
    }
  }

  // ft8md
  static QDateTime last {QDateTime::currentDateTimeUtc().addSecs(-300)}; // ft8md
  static bool lastdelayed {false}; // ft8md

  if (m_mode=="FT8" && m_multithreadFT8) {
    if(m_diskData) m_delay=0;

    int ihsymdelay=0;
    if(m_delay > 0) {
    float fdelta=float(m_delay)*0.345; // 1/(0.29*10)
    if(fmod(fdelta,1.0)>0.49) ihsymdelay=qCeil(fdelta)+m_ihsym;
    else ihsymdelay=qFloor(fdelta)+m_ihsym;
    }
  //cycling approximately once per 269..301 milliseconds
    if((m_delay==0 && m_ihsym == m_hsymStop)
       || (m_delay > 0 && ihsymdelay >= m_hsymStop)) {
      QDateTime now = QDateTime::currentDateTimeUtc();
  //prevent dupe decoding
      if(lastdelayed && !m_modeChanged) {
        if(last.secsTo(now)<12) {
          lastdelayed=false;
          return;
        }
        lastdelayed=false;
      }
      if(m_delay>0) lastdelayed=true;
    }
  }
  // end of ft8md
  
  bool bCallDecoder=false;
  auto ft8Stage = Ft8MtdDecodeCoordinator::Stage::None;

  if(m_multithreadFT8 && m_ft8DecoderStart==1) m_earlyDecode2 = 46; // ft8md

  if(m_ihsym==m_hsymStop) bCallDecoder=true;
  if(m_mode=="FT8" && !m_diskData && !m_nbmShortPeriodDecoding   // voce 55: con blocchi mancanti solo la finale
     && !(m_multithreadFT8 && m_ft8DecoderStart>1)) {  //ft8md Try to call MTD two times when "Very early" has been selected
    if(m_ihsym==m_earlyDecode) bCallDecoder=true;
    if(m_ihsym==m_earlyDecode2 && !(m_multithreadFT8 && m_ft8DecoderStart!=1)) bCallDecoder=true;
  }
  // Standard FT8 passes share subtraction state; only an independent MTD final can be deferred.
  if (m_mode == "FT8" && !m_diskData && bCallDecoder && usesFt8MtdFinal ())
    {
      if (m_ihsym == m_hsymStop) ft8Stage = Ft8MtdDecodeCoordinator::Stage::Final;
      else if (m_ihsym == m_earlyDecode) ft8Stage = Ft8MtdDecodeCoordinator::Stage::EarlyOne;
      else if (m_ihsym == m_earlyDecode2) ft8Stage = Ft8MtdDecodeCoordinator::Stage::EarlyTwo;
    }

  if(bCallDecoder) {
    if(m_mode=="Echo") {
      float dBerr=0.0;
      int nfrit=0;
      if(m_astroWidget) nfrit=m_astroWidget->nfRIT();
      int nauto=0;
      if(m_auto) nauto=1;
      int nqual=0;
      float f1=1500.0 + m_fDither;
      float xlevel=0.0;
      float sigdb=0.0;
      float dfreq=0.0;
      float width=m_fSpread;
      echocom_.nclearave=m_nclearave;
      int nDop=m_fAudioShift;
      // Using CFOM: la correzione RX/TX porta l'eco sul tono, salvo lo scarto
      // dovuto al passo della radio (voce 27: con passi di 100/10 Hz l'eco si perdeva)
      if(m_astroWidget && m_astroWidget->DopplerMethod()==2) nDop=m_echoAudioOffset;
      int nDopTotal=m_fDop;
      int navg=ui->sbEchoAvg->value();
      int ndf=0;
      int idir=1;
      if(!ui->rbFixedTone->isChecked() and !m_diskData) {
        if(ui->rbEchoMessage->isChecked()) ndf=ui->sbToneSpacing->value();
        save_echo_params_(&nDopTotal,&nDop,&nfrit,&f1,&width,&ndf,&itone[0],dec_data.d2,&idir);
      }
      if(m_diskData) {
        idir=-1;
        save_echo_params_(&nDopTotal,&nDop,&nfrit,&f1,&width,&ndf,&itone[0],dec_data.d2,&idir);
        if(ndf>=10 and ndf<=30) {
          ui->rbEchoMessage->setChecked(true);
        } else {
          ui->rbFixedTone->setChecked(true);
        }
      }

      bool bEchoCall=ui->rbEchoMessage->isChecked();
      auto const txcall = ui->leEchoMessage->text().toLatin1().leftJustified(6, ' ', true);
      static char crxcall[7];
      avecho_(dec_data.d2,&nDop,&nfrit,&nauto,&navg,&nqual,&f1,&xlevel,&sigdb,
          &dBerr,&dfreq,&width,&m_diskData,&bEchoCall,txcall.constData(),
          &crxcall[0],(FCL)6,(FCL)6);
      crxcall[6]=0;
      QString rxcall {QString::fromLatin1(crxcall)};

      //Don't restart Monitor after an Echo transmission
      if(m_bEchoTxed and !m_auto) {
        monitor(false);
        m_bEchoTxed=false;
      }

      if(m_monitoring or m_auto or m_diskData) {
        QString t0,t1;
        if(m_diskData) {
          t0=t0.asprintf("%06d  ",m_UTCdisk);
        } else {
          QDateTime now=QDateTime::currentDateTimeUtc();
          int ihr=now.toString("hh").toInt();
          int imin=now.toString("mm").toInt();
          int isec=now.toString("ss").toInt();
          if(m_auto) isec=isec - isec%6;
          if(!m_auto) isec=isec - isec%3;
          t0=t0.asprintf("%02d%02d%02d  ",ihr,imin,isec);
          t1=now.toString("yyMMdd_");
        }
        int n=t0.toInt();
        int nsec=((n/10000)*3600) + (((n/100)%100)*60) + (n%100);
        if(!m_echoRunning or echocom_.nsum<2) m_echoSec0=nsec;
        float hour=n/10000 + ((n/100)%100)/60.0 + (n%100)/3600.0;
        m_echoRunning=true;
        if(ndf<0 or ndf>30) ndf=0;
        QString t;
        if (!m_diskData) {
            if (m_astroWidget) {
              auto const dgrd = QByteArray::number(m_astroWidget->getDgrd(), 'f', 1);
              t = t.asprintf("%7.4f  %5.2f %7d %7.1f %5s %5d %5d %6d %6.1f %7.1f  %3d",hour,xlevel,
                     nDopTotal,width,dgrd.constData(),echocom_.nsum,nqual,qRound(dfreq),sigdb,dBerr,ndf);
              t = t0 + t + "  " + rxcall;
            } else {
              t = t.asprintf("%7.4f  %5.2f",hour,xlevel);
              t = t0 + t + "  Astronomical Data off; Level only";
            }
        } else {
            t = t.asprintf("%7.4f  %5.2f %7d %7.1f       %5d %5d %6d %6.1f %7.1f  %3d",hour,xlevel,
                   nDopTotal,width,echocom_.nsum,nqual,qRound(dfreq),sigdb,dBerr,ndf);
            t = t0 + t + "        " + rxcall;
        }

        if(!bEchoCall) t=t.left(84);
        if(ui) ui->decodedTextBrowser->insertText(t);
        t=t1 + t;
        write_all("Rx",t);
        if(m_position != 0) ui->decodedTextBrowser->horizontalScrollBar()->setValue(m_position);
      }

      if(m_echoGraph->isVisible()) m_echoGraph->plotSpec();
      if(m_saveAll and !m_diskData) {
        if(ui->rbEchoMessage->isChecked()) ndf=ui->sbToneSpacing->value();
        int idir=1;
        save_echo_params_(&m_fDop,&nDop,&nfrit,&f1,&width,&ndf,&itone[0],dec_data.d2,&idir);
        m_fSpread=width;
      }
      m_nclearave=0;
    }

    if(m_mode=="FreqCal") return;

    if(m_dialFreqRxWSPR==0) m_dialFreqRxWSPR=m_operatingFrequency.rx ();
    m_dataAvailable=true;
    dec_data.params.npts8=(m_ihsym*m_nsps)/16;
    dec_data.params.newdat=1;
    dec_data.params.nagain=0;
    dec_data.params.nagainfil=0;	
    dec_data.params.nzhsym=m_hsymStop;
    if(m_mode=="FT8" and m_ihsym==m_earlyDecode and !m_diskData && !(m_multithreadFT8 && m_ft8DecoderStart>1)) dec_data.params.nzhsym=m_earlyDecode;
    if(m_mode=="FT8" and m_ihsym==m_earlyDecode2 and !m_diskData && !(m_multithreadFT8 && m_ft8DecoderStart!=1)) dec_data.params.nzhsym=m_earlyDecode2;
    // voce 55: con blocchi mancanti la decodifica parte dopo il cambio di periodo, con l'ora del periodo finito
    QDateTime now {QDateTime::fromMSecsSinceEpoch (nbmDecodeClockMs (), Qt::UTC)};
    m_dateTime = now.toString ("yyyy-MMM-dd hh:mm");
    if(m_mode!="WSPR") {
      if (m_mode=="FT8" && m_multithreadFT8 && m_ihsym>47) last=now;  // ft8md
      bool deferLiveAudioTestFinal {false};
      qint64 liveAudioTestFinalPeriod {-1};
#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
      deferLiveAudioTestFinal = m_automated_test
        && m_liveAudioTestAwaitFt8InputCompletion
        && Ft8MtdDecodeCoordinator::Stage::Final == ft8Stage;
      if (deferLiveAudioTestFinal)
        {
          m_liveAudioTestPendingFt8FinalPeriod = currentFt8DecodePeriod ();
          if (m_liveAudioTestFt8InputComplete)
            {
              liveAudioTestFinalPeriod = m_liveAudioTestPendingFt8FinalPeriod;
              m_liveAudioTestPendingFt8FinalPeriod = -1;
              m_liveAudioTestAwaitFt8InputCompletion = false;
              m_liveAudioTestFt8InputComplete = false;
              deferLiveAudioTestFinal = false;
            }
        }
#endif
      if (!deferLiveAudioTestFinal)
        {
          if ((m_mode == "FT8" || m_mode == "FT4") && !m_diskData && m_ihsym == m_hsymStop
              && !m_nbmShortPeriodDecoding) nbmLateSnapshot (k);   // D9: audio per la fase tardiva (non c'e' con blocchi mancanti)
          decode (ft8Stage, liveAudioTestFinalPeriod); //Start decoder
        }
    }

    if(m_mode=="FT8" and !(m_diskData or (m_multithreadFT8 && m_ft8DecoderStart<2)) and (m_ihsym==m_earlyDecode or m_ihsym==m_earlyDecode2)) return;
    if (!m_diskData)
      {
        if (!(m_mode=="FT8" && m_multithreadFT8)) Q_EMIT reset_audio_input_stream (true); // reports dropped samples
      }
    if(!m_diskData and (m_saveAll or m_saveDecoded or m_mode=="WSPR")) {
      //Always save unless "Save None"; may delete later
      if(m_TRperiod < 60) {
        int n=fmod(double(now.time().second()),m_TRperiod);
        if(n<(m_TRperiod/2)) n=n+m_TRperiod;
        if(m_mode=="Echo") n+=3;
        auto const& period_start=now.addSecs(-n);
        m_fnameWE=m_config.save_directory().absoluteFilePath (period_start.toString("yyMMdd_hhmmss"));
      } else {
        auto const& period_start = now.addSecs (-(now.time ().minute () % (int(m_TRperiod) / 60)) * 60);
        m_fnameWE=m_config.save_directory ().absoluteFilePath (period_start.toString ("yyMMdd_hhmm"));
      }
      int samples=m_TRperiod*12000;
      if(m_mode=="FT4") samples=21*3456;
      double dgrd_value = 0.0;
      QString dgrd;
      if(m_astroWidget) {
        dgrd_value = m_astroWidget->getDgrd();
        dgrd = QString("%1").arg(dgrd_value, 0, 'f', 1);
      } else {
        dgrd = "NoVal";
      }
      save_wave_file (m_fnameWE, samples, m_freqNominalPeriod, dgrd);
      if (m_mode=="WSPR") {
        auto c2name {(m_fnameWE + ".c2").toLocal8Bit ()};
        int nsec=120;
        int nbfo=1500;
        double f0m1500=m_operatingFrequency.rx ()/1000000.0 + nbfo - 1500;
        int err = savec2_(c2name.constData (),&nsec,&f0m1500, (FCL)c2name.size());
        if (err!=0) MessageBox::warning_message (this, tr ("Error saving c2 file"), c2name);
      }
    }
    if(m_mode=="WSPR") {
      QStringList t2;
      QStringList depth_args;
      t2 << "-f" << QString {"%1"}.arg (m_dialFreqRxWSPR / 1e6, 0, 'f', 6);
      if((m_ndepth&7)==1) depth_args << "-qB"; //2 pass w subtract, no Block detection, no shift jittering
      if((m_ndepth&7)==2) depth_args << "-C" << "500" << "-o" << "4"; //3 pass, subtract, Block detection, OSD
      if((m_ndepth&7)==3) depth_args << "-C" << "500"  << "-o" << "4" << "-d"; //3 pass, subtract, Block detect, OSD, more candidates
      QStringList degrade;
      degrade << "-d" << QString {"%1"}.arg (m_config.degrade(), 4, 'f', 1);
      m_cmndP1.clear ();
      if(m_diskData) {
        m_cmndP1 << depth_args << "-a"
                 << QDir::toNativeSeparators (m_config.writeable_data_dir ().absolutePath()) << m_path;
      } else {
        m_cmndP1 << depth_args << "-a"
                 << QDir::toNativeSeparators (m_config.writeable_data_dir ().absolutePath())
                 << t2 << m_fnameWE + ".wav";
      }
      if (beginDecode (DecodeOwner::Wsprd))
        {
          if (ui) ui->DecodeButton->setChecked (true);
          p1Timer.start(1000);
        }
    }
    if (!m_diskData && m_beaconTxController.active ())
      {
        processBeaconActions (m_beaconTxController.receiveCompleted ());
      }
  }
}

void MainWindow::startP1()
{
  p1.start (QDir::toNativeSeparators (QDir {QApplication::applicationDirPath ()}.absoluteFilePath (NBM_WSPRD_EXE)), m_cmndP1);
}


//-------------------------------------------------------------- fastSink()
void MainWindow::fastSink(qint64 frames)
{
  int k (frames);
  bool decodeNow=false;
  filtered = false;
  ignored = false;
  m_muted = false;

  if(k < m_k0) {                                 //New sequence ?
    memcpy(fast_green2,fast_green,4*703);        //Copy fast_green[] to fast_green2[]
    memcpy(fast_s2,fast_s,4*703*64);             //Copy fast_s[] into fast_s2[]
    fast_jh2=fast_jh;
    m_bFastDecodeCalled=false;
    m_bDecoded=false;
  }
  m_k0 = k;

  QDateTime tnow=nbm::clockfix::nowUtc ();
  int ihr=tnow.toString("hh").toInt();
  int imin=tnow.toString("mm").toInt();
  int isec=tnow.toString("ss").toInt();
  isec=isec - fmod(double(isec),m_TRperiod);
  int nutc0=10000*ihr + 100*imin + isec;
  if(m_diskData) nutc0=m_UTCdisk;
  char line[80];
  bool bmsk144=((m_mode=="MSK144") and (m_monitoring or m_diskData));
  line[0]=0;

  int RxFreq=ui->RxFreqSpinBox->value ();
  int nTRpDepth=m_TRperiod + 1000*(m_ndepth & 3);
  qint64 ms0 = QDateTime::currentMSecsSinceEpoch();
//  ::memcpy(dec_data.params.mycall, (m_baseCall+"            ").toLatin1(),sizeof dec_data.params.mycall);
  ::memcpy(dec_data.params.mycall,(m_config.my_callsign () + "            ").toLatin1(),sizeof dec_data.params.mycall);
  QString hisCall {ui->dxCallEntry->text ()};
  bool bshmsg=ui->cbShMsgs->isChecked();
  bool bswl=ui->cbSWL->isChecked();
//  ::memcpy(dec_data.params.hiscall,(Radio::base_callsign (hisCall) +  "            ").toLatin1 ().constData (), sizeof dec_data.params.hiscall);
  ::memcpy(dec_data.params.hiscall,(hisCall + "            ").toLatin1 ().constData (), sizeof dec_data.params.hiscall);
  ::memcpy(dec_data.params.mygrid, (m_config.my_grid()+"      ").toLatin1(), sizeof dec_data.params.mygrid);
  auto data_dir {m_config.writeable_data_dir ().absolutePath ().toLocal8Bit ()};
  float pxmax = 0;
  float rmsNoGain = 0;
  int ftol = ui->sbFtol->value ();
  // NBMODES (display MS): ZAP portanti e NB2 che risparmia i ping, su una copia dell'audio per MSK144
  short * hspecAudio = dec_data.d2;
  if (bmsk144 && (m_settings->value ("NBM/MsZap", false).toBool () || m_settings->value ("NBM/MsNb", false).toBool ()))
    {
      static QVector<short> clean;
      static int done = 0;
      // IC8TEM-Claude (10/12, voce 160, IC8TEM: «una nuova ottimizzazione delle risorse cpu e ram»): la copia pulita era
      // grande quanto dec_data.d2 (circa 43 MB, azzerati al primo uso) ma MSK144 ne usa al massimo un periodo (30 s:
      // oltre, hspec non legge piu'). Ora 60 s: hspec legge il primo blocco di ogni chiamata senza confrontarlo con k,
      // e con blocchi audio piu' corti del suo passo (512) potrebbe arrivare fino a circa 1,8 volte k; mai meno di k,
      // perche' con un file (diskData) il pulitore scrive fino a k. Circa 41 MB di RAM in meno con ZAP o NB2 accesi.
      if (clean.size () < k) clean.resize (qMax (k, 60 * 12000));
      if (k < done) {done = 0; nbm_mscleaner_reset ();}
      if (k > done)
        {
          int const r = nbm_mscleaner_process (dec_data.d2 + done, clean.data () + done, k - done,
                                               m_settings->value ("NBM/MsZap", false).toBool (),
                                               m_settings->value ("NBM/MsNb", false).toBool ());
          static int lastCarriers = -1;
          if ((r & 0xff) != lastCarriers)
            {
              lastCarriers = r & 0xff;
              LOG_INFO ("Display MS: ZAP, portanti tolte " << lastCarriers);
            }
          done = k;
        }
      hspecAudio = clean.data ();
    }
  // IC8TEM-Claude (6/12, voce 9c): con «solo MSHV» il decoder in tempo reale di WSJT-X (mskrtd dentro hspec) non
  // gira; lo spettro si calcola lo stesso. MSHV decodifica il periodo dal display MS.
  bool bmskRt = bmsk144 && !m_nbmMsk144MshvOnly;
  // IC8TEM-Claude (11/12, voce 160, IC8TEM: «in JT6M mi serve solo JT6M. in FSK441 mi metti opzionale con tickbox sulla
  // GUI il decoder MSK144», «anche per JTMS ISCAT»): col display MS in un modo di MSHV la radio resta in MSK144 (D5) e
  // mskrtd girava a ogni blocco audio (in JT6M circa 85 dei 110 punti di CPU, misura del 10/12). Ora in JT6M mai, in
  // FSK441/FSK315, JTMS e ISCAT solo con la casella «Anche MSK144» del display MS
  if (bmsk144 && m_nbmPing)
    {
      bool const also = m_nbmPing->msk144Also ();
      static QString lastMs;
      QString const ms = m_nbmPing->msMode () + (also ? QStringLiteral (" +MSK144") : QString {});
      if (ms != lastMs)
        {
          lastMs = ms;
          LOG_INFO ("Display MS " << m_nbmPing->msMode () << ": decoder MSK144 in tempo reale " << (also ? "acceso" : "spento"));
        }
      if (!also) bmskRt = false;
    }
  // IC8TEM-Claude (9/12, voce 97): periodo escluso dalla ricezione (RX solo 1o/2o, TX spento): mskrtd non gira
  if (bmskRt && !nbmRxPeriodOk (nutc0, false, "tempo reale (mskrtd)")) bmskRt = false;
  hspec_(hspecAudio,&k,&nutc0,&nTRpDepth,&RxFreq,&ftol,&bmskRt,
      &m_bTrain,m_phaseEqCoefficients.constData(),&m_inGain,&dec_data.params.mycall[0],
      &dec_data.params.hiscall[0],&bshmsg,&bswl,
      data_dir.constData (),fast_green,fast_s,&fast_jh,&pxmax,&rmsNoGain,&line[0],(FCL)12,
      (FCL)12,(FCL)data_dir.size (),(FCL)80);
  float px = fast_green[fast_jh];
  QString t;
  t = t.asprintf(" Rx noise: %5.1f ",px);
  ui->signal_meter_widget->setValue(rmsNoGain,pxmax); // Update thermometer
  nbmLevel (rmsNoGain, pxmax);   // NBMODES: barra MS stile MSHV
  // IC8TEM-Claude (10/12, voce 160): con la finestra FastGraph chiusa si aggiorna solo lo stato (ore, colonna): niente
  // disegno su un pixmap che nessuno vede; alla riapertura showEvent la ridisegna da fast_s/fast_s2
  if (m_fastGraph->isVisible ()) m_fastGraph->plotSpec(m_diskData,m_UTCdisk);
  else m_fastGraph->trackSpec(m_diskData,m_UTCdisk);
  // NBMODES (G3): display meteor scatter del bozzetto PingMS
  if (m_nbmPing && m_mode == "MSK144")
    {
      m_nbmPing->feed (dec_data.d2, k, QString::asprintf ("%06d", nutc0), m_TRperiod);
      // IC8TEM-Claude (11/12, voce 222): periodo in TX. Solo dopo 1 s di periodo: m_transmitting si spegne 100-200 ms dopo
      // il confine e il primo blocco del periodo RX dopo risultava «in TX» (revisione)
      if ((m_transmitting || m_tune) && k > 12000) nbmMsNoDecodeNote (nutc0, true);
      // IC8TEM-Claude (17/12, voce 473): riga di mskrtd in tempo reale, la decodifica automatica del ping la rispetta
      if (line[0] != 0) m_nbmPing->addDecodeLine (QString::fromLatin1 (line), false, true);
    }


  if(bmsk144 and (line[0]!=0)) nbmFastDecodeLine (QString::fromLatin1 (line), 'W');   // provenienza WSJT-X (doppia passata)

  float fracTR=float(k)/(12000.0*m_TRperiod);
  decodeNow=false;
  if(fracTR>0.92) {
    m_dataAvailable=true;
    fast_decode_done();
    m_bFastDone=true;
  }

  if(m_diskData and m_k0 >= dec_data.params.kin - 7 * 512) decodeNow=true;
  if(!m_diskData and m_tRemaining<0.35 and !m_bFastDecodeCalled) decodeNow=true;
  if(m_mode=="MSK144") decodeNow=false;

  if(decodeNow) {
    m_dataAvailable=true;
    m_t0=0.0;
    m_t1=k/12000.0;
    m_kdone=k;
    dec_data.params.newdat=1;
    if(!decoderBusy ()) {
      m_bFastDecodeCalled=true;
      decode();
    }
  }

  if(decodeNow or m_bFastDone) {
    if(!m_diskData and (m_saveAll or m_saveDecoded)) {
      // IC8TEM-Claude (11/12, voce 182): nome dall'orologio corretto (voce 2), lo stesso del Detector e di nutc0;
      // prima era QDateTime::currentDateTimeUtc () e con T/R 5 s e PC indietro di oltre ~1,6 s il nome era del periodo prima
      m_fnameWE = m_config.save_directory ().absoluteFilePath (nbm::wavPeriodName (nbm::clockfix::nowMs (), m_TRperiod));
      // IC8TEM-Claude (6/12, voce 9a, IC8TEM: «solo i ping decodificati, uno spezzone corto per decodifica»):
      // in MSK144 con «Salva le decodificate» un WAV breve per ogni ping decodificato, non l'intero periodo.
      // «Salva tutto» e Alt+V salvano ancora il periodo intero.
      if (m_mode == "MSK144" && m_saveDecoded && !m_saveAll && !m_bAltV) {
        QString dgrd = m_astroWidget ? QString::number (m_astroWidget->getDgrd (), 'f', 1) : QStringLiteral ("NoVal");
        nbmSavePingWavs (m_fnameWE, QString::asprintf ("%06d", nutc0), m_operatingFrequency.rx (), dgrd);
      }
      else if(m_saveAll or m_bAltV or (m_bDecoded and m_saveDecoded) or (m_mode!="MSK144")) {
        m_bAltV=false;
        double dgrd_value = 0.0;
        QString dgrd;
        if(m_astroWidget) {
          dgrd_value = m_astroWidget->getDgrd();
          dgrd = QString("%1").arg(dgrd_value, 0, 'f', 1);
        } else {
          dgrd = "NoVal";
        }
        save_wave_file (m_fnameWE, int (m_TRperiod * 12000.0), m_operatingFrequency.rx (), dgrd);
      }
      if(m_mode!="MSK144") {
        killFileTimer.start (int(750.0*m_TRperiod)); //Kill 3/4 period from now
      }
    }
    m_bFastDone=false;
  }
  float tsec=0.001*(QDateTime::currentMSecsSinceEpoch() - ms0);
  m_fCPUmskrtd=0.9*m_fCPUmskrtd + 0.1*tsec;
  // IC8TEM-Claude (6/12, voce 9c): quota del tempo fra due blocchi audio usata dal decoder di WSJT-X. Con
  // Automatico, oltre il 35% (dopo almeno 20 s di misura) il PC e' lento per il resto della sessione: solo MSHV
  if (bmskRt && !m_diskData)
    {
      static qint64 lastMs = 0;
      static int samples = 0;
      qint64 const now = QDateTime::currentMSecsSinceEpoch ();
      if (lastMs > 0 && now > lastMs && now - lastMs < 2000)
        {
          m_nbmMskLoad = 0.95 * m_nbmMskLoad + 0.05 * (tsec * 1000.0 / double (now - lastMs));
          ++samples;
        }
      lastMs = now;
      if (!m_nbmMskSlow && samples > 60 && nbm::mskSlowPc (nbm::cpuCount (), m_nbmMskLoad))
        {
          m_nbmMskSlow = true;
          nbmApplyMskDecoders ("misura del PC");
        }
    }
}

// NBMODES (D5): una riga di decodifica dei modi veloci in Band activity, con filtri, evidenziazioni,
// auto-sequenza, ALL.TXT e PSKReporter. Estratto da fastSink per usarlo anche con i modi MS di MSHV.
void MainWindow::nbmDualAdd (QString const& utc, int dB, double T, int col4, QString const& msg, char src)
{
  // nuovo periodo: svuota il buffer del precedente
  if (utc != m_nbmDualUtc) {nbmDualFlush (); m_nbmDualUtc = utc;}
  m_nbmDualBuf.append ({utc, dB, T, col4, msg.trimmed (), src});
  if (!m_nbmDualTimer)
    {
      m_nbmDualTimer = new QTimer {this};
      m_nbmDualTimer->setSingleShot (true);
      connect (m_nbmDualTimer, &QTimer::timeout, this, [this] {nbmDualFlush ();});
    }
  m_nbmDualTimer->start (1500);   // flush se non arrivano altre righe del periodo
}

void MainWindow::nbmDualFlush ()
{
  if (m_nbmDualBuf.isEmpty ()) return;
  auto buf = m_nbmDualBuf;          // copia: nbmFastDecodeLine rientra
  m_nbmDualBuf.clear ();
  QString const utc = m_nbmDualUtc;
  // raggruppa per (messaggio, T entro 0.6 s); tiene il dB migliore e l'unione delle sorgenti
  std::stable_sort (buf.begin (), buf.end (), [] (NbmDualPing const& a, NbmDualPing const& b) {
      return a.msg != b.msg ? a.msg < b.msg : a.T < b.T;});
  m_nbmDualFlushing = true;
  int i = 0;
  while (i < buf.size ())
    {
      int j = i, best = i; QString src {buf[i].src};
      while (j + 1 < buf.size () && buf[j + 1].msg == buf[i].msg && std::abs (buf[j + 1].T - buf[i].T) <= 0.6)
        {
          ++j;
          if (!src.contains (buf[j].src)) src.append (buf[j].src);
          if (buf[j].dB > buf[best].dB) best = j;
        }
      char const mark = (src.contains ('W') && src.contains ('M')) ? 'B' : buf[best].src;
      // IC8TEM-Claude (5/12, MS-dB): nella riga (WM) restano dB, T e DF di WSJT-X (il migliore delle righe W
      // del ping): la scala di riferimento e' quella di WSJT-X, anche per PSK Reporter e i rapporti inviati.
      // Le righe solo MSHV arrivano qui gia' riportate sulla scala WSJT-X (nbm::MshvEngine::msk144DbToWsjtx).
      if (mark == 'B')
        {
          best = -1;
          for (int q = i; q <= j; ++q)
            if (buf[q].src == 'W' && (best < 0 || buf[q].dB > buf[best].dB)) best = q;
        }
      auto const& r = buf[best];
      int const hms = utc.left (6).toInt ();
      auto const line = QString::asprintf ("%06d%4d%5.1f%5d &  ", hms, qBound (-99, r.dB, 999), r.T, r.col4)
        + r.msg.left (37).leftJustified (37);
      nbmFastDecodeLine (line, mark);
      i = j + 1;
    }
  m_nbmDualFlushing = false;
}

void MainWindow::nbmFastDecodeLine (QString message, char source)
{
  // IC8TEM-Claude (12/12, voce 396): filtered/ignored/m_muted sono globali e si azzerano solo per le righe del decoder e
  // in fastSink (MSK144): la riga del secondo canale ereditava quelli dell'ultima riga della radio (nascosta = anche la
  // riga «S» nuova spariva, e cambiava l'invio UDP). Ora parte pulita e decidono i filtri qui sotto.
  if (m_nbmSecondChannelLine)
    {
      filtered = false;
      ignored = false;
      m_muted = false;
    }
  // IC8TEM-Claude (9/12, voce 97): righe MSK144/FSK441 di un periodo escluso dalla ricezione (RX solo 1o/2o, TX spento):
  // non arrivano ad Attivita' di banda, auto-sequenza, ALL.TXT, PSK Reporter. Restano quelle aperte dal clic
  // dell'operatore sul display MS. Il secondo canale SDR (altra radio) non c'entra.
  if (m_mode == "MSK144" && !m_nbmSecondChannelLine)
    {
      bool ok = false;
      int const hms = message.trimmed ().section (QLatin1Char (' '), 0, 0).toInt (&ok);
      if (ok && !nbmRxPeriodOk (hms, false, "righe dei decoder", true)) return;
    }
  // IC8TEM-Claude (11/12, voce 222): il periodo ha una riga. Contano anche quelle che passano come secondo canale (motore
  // N di FSK441, revisione): al massimo una riga «nessuna decodifica» in meno, mai una falsa
  if (m_mode == "MSK144")
    {
      bool ok = false;
      int const hms = message.trimmed ().section (QLatin1Char (' '), 0, 0).toInt (&ok);
      if (ok) nbmMsNoDecodeNote (hms, false);
    }
  // doppia passata MSK144: invece di mostrare subito, si bufferizza il periodo e si fondono le righe
  // W/M a tolleranza (una riga per ping, marcatore (W)/(M)/(WM)). Il flush rientra qui con
  // m_nbmDualFlushing=true per il display vero.
  // IC8TEM-Claude (7/12, IC8TEM: «i ping che rilevi col metodo wsjt-x li voglio vedere subito»): prima, con la doppia
  // passata, la riga di WSJT-X aspettava la fine del periodo (o 1,5 s di silenzio) per fondersi con MSHV. Ora (W) si
  // mostra subito; lo stesso ping riletto (decoder in tempo reale o decodifica automatica del display MS: stesso
  // messaggio e periodo, T entro 0,6 s) non fa una seconda riga. MSHV, che arriva dopo, cambia solo il segno in (WM)
  // senza ripassare da auto-sequenza, ALL.TXT e PSK Reporter; i ping solo MSHV passano ancora dal buffer (M).
  if (m_mode == "MSK144" && source && !m_nbmDualFlushing)
    {
      auto const parts = message.trimmed ().split (QRegularExpression {"\\s+"});
      int const amp = parts.indexOf ("&");
      if (parts.size () >= 6 && amp >= 4)
        {
          QString const msg = parts.mid (amp + 1).join (' ');
          double const T = parts[2].toDouble ();
          // IC8TEM-Claude (8/12, IC8TEM: «se incontra un ping lo deve decodificare all'istante con il sistema mshv e wsjtx e
          // poi stampare la decodifica»): anche la riga di MSHV si stampa subito (prima aspettava la fine del periodo nel
          // buffer della doppia passata); il secondo motore che legge lo stesso ping cambia il segno in (WM)
          auto const seenBy = [&] () -> char {
              for (auto const& w : m_nbmDualShown)
                if (w.utc == parts[0] && w.msg == msg && std::abs (w.T - T) <= 0.6) return w.src;
              return 0;
            };
          char const prev = seenBy ();
          if (prev)
            {
              if (prev != source && prev != 'B')
                {
                  bool up = ui->decodedTextBrowser->nbmUpgradeSourceMark (parts[0], msg);
                  up = ui->decodedTextBrowser2->nbmUpgradeSourceMark (parts[0], msg) || up;
                  for (auto& w : m_nbmDualShown)
                    if (w.utc == parts[0] && w.msg == msg && std::abs (w.T - T) <= 0.6) w.src = 'B';
                  LOG_INFO ("MSK144 ping letto da tutti e due i motori: " << parts[0].toStdString () << " " << msg.toStdString ()
                            << (up ? " -> (WM)" : " (riga non trovata)"));
                }
              return;
            }
          m_nbmDualShown.append ({parts[0], parts[1].toInt (), T, parts[3].toInt (), msg, source});
          while (m_nbmDualShown.size () > 200) m_nbmDualShown.removeFirst ();
          // e cade nel display normale qui sotto, col segno (W) o (M)
        }
      // riga non nel formato atteso: cade nel display normale qui sotto
    }
  // doppia passata MSK144: la provenienza marca la riga solo quando la funzione e' accesa
  // IC8TEM-Claude (8/12, IC8TEM: «non mi sta indicando con quale motore lo decodifica»): in MSK144 il segno (W)/(M)/(WM) c'e'
  // sempre, qualunque sia la scelta dei decoder
  nbm::decodeSourceMark () = (m_nbmMsk144Dual || m_mode == "MSK144") ? source : 0;
  DecodedText decodedtext {message.replace (QChar::LineFeed, "")};
  // popup 7 (voce 396): righe della radio, anche della fase tardiva; non quelle dell'SDR del doppio ascolto
  if (!m_nbmSdrCh2Line) nbmNoteRadioDecode (decodedtext.string ().left (6), decodedtext.message0 ());
  if (!m_nbmSdrCh2Line) nbmDivNoteRadio (decodedtext);   // voce 450
  if (!m_diskData) m_decodedGridHistory.observe(decodedtext);
  nbm::n5LineMode () = m_nbmFastModeLabel.isEmpty () ? m_mode : m_nbmFastModeLabel;   // N5 (voce 24): modo vero della riga

  // IC8TEM-Claude (8/12, voce 23 = #12, IC8TEM: «mostrata, segnata, no auto-seq»): riconoscitore MS a priori. La riga
  // si confronta coi nominativi candidati (DX del QSO, attivi su PSKReporter, CALL3 locale); i pezzi di testo dei modi
  // a caratteri si completano («?IC8TEM»). Una riga dubbia si mostra sempre (voce 74), in grigio con «?», ma non
  // comanda auto-sequenza, risposta automatica e Wait, e non va a PSKReporter. Il segno vale solo per questa riga
  bool nbmMsDoubt = false;
  nbm::msPrioriMark () = {};
  struct NbmMsMarkReset {~NbmMsMarkReset () {nbm::msPrioriMark () = {};}} nbmMsMarkReset;
  // IC8TEM-Claude (11/12, voce 150, revisione): la riga FSK441 sommata (★) e' una stima da piu' ping, col vincolo del
  // QSO: si mostra (display MS, Band activity) ma non entra nel riconoscitore MS a priori (che impara e salva i pesi),
  // non guida Wait, risposta automatica, auto-sequenza, rinuncia del QSO, rapporto ricevuto e PSKReporter, anche quando
  // arriva dal secondo canale SDR con la radio in un altro modo
  bool const nbmStar = message.contains (QChar {0x2605});
  if (!m_nbmLateLine && !nbmStar)
    {
      auto const v = nbmMsPrioriJudge (decodedtext, m_nbmFastModeLabel.isEmpty () ? m_mode : m_nbmFastModeLabel, source);
      if (v.judged)
        {
          nbm::msPrioriMark () = {v.mark (), v.doubtful};
          nbmMsDoubt = v.doubtful;
        }
    }

  QString text = decodedtext.string().replace("<","").replace(">","");   // for Wait features

  // Filtering for MSK144
  MessageFilterLogic::FilterContext ctx;
  ctx.entityView = m_config.include_WAE_entities () ? AD1CCty::EntityView::WAE : AD1CCty::EntityView::DXCC;
  ctx.specOp = m_specOp;
  // IC8TEM-Claude (8/12, IC8TEM: «deve scrivere tutto nella finestra principale, senza scuse o altro. se è un problema di
  // filtri presenti, li disabiliti di default»): nei modi meteor scatter ogni riga passa, come con «Bypass» acceso:
  // niente filtri di parole, territori, continenti, gia' lavorati, lavorati oggi, esclusi, solo LoTW
  bool const msAll = nbmIsMsMode ();
  ctx.bypass = ui->cbBypass->isChecked() || msAll;
  ctx.filtersForWord2 = m_config.filters_for_word2();
  ctx.filtersForWaitAndPounceOnly = m_config.filters_for_Wait_and_Pounce_only();
  ctx.alwaysPass = m_config.AlwaysPass();
  ctx.blacklisted = m_config.Blacklisted();
  ctx.whitelisted = m_config.Whitelisted();
  ctx.passKeywords = m_config.pass_keywords();
  ctx.blacklistKeywords = m_config.blacklist_keywords();
  ctx.whitelistKeywords = m_config.whitelist_keywords();
  ctx.hideTerritory1 = ui->actionHideTerritory1->isChecked();
  ctx.hideTerritory2 = ui->actionHideTerritory2->isChecked();
  ctx.hideTerritory3 = ui->actionHideTerritory3->isChecked();
  ctx.hideTerritory4 = ui->actionHideTerritory4->isChecked();
  // IC8TEM-Claude (8/12, IC8TEM: «la stazione decodificata dl5wp non viene più mostrata nella finestra principale, ma solo
  // nella finestra delle decodifiche. questo non lo voglio»): dopo il QSO delle 11:30 DL5WP era nascosto da «nascondi gia'
  // lavorati». Nei modi meteor scatter un ping decodificato si mostra sempre in Attivita' di banda (gia' lavorato o
  // lavorato oggi resta colorato come tale); valgono ancora l'elenco esclusi e i filtri DXCC/quadrati della casella Filtri
  // IC8TEM-Claude (10/12, voce 133): con «rispondi a tutti» la risposta al mio CQ non e' scartata perche' gia' a log
  bool const nbmAnswerAll = nbmAnswerAllCaller (decodedtext);
  ctx.hideB4 = ui->actionHideB4->isChecked() && !nbmIsMsMode () && !nbmAnswerAll;
  ctx.hideEU = ui->actionHideEU->isChecked();
  ctx.hideAS = ui->actionHideAS->isChecked();
  ctx.hideNA = ui->actionHideNA->isChecked();
  ctx.hideSA = ui->actionHideSA->isChecked();
  ctx.hideAF = ui->actionHideAF->isChecked();
  ctx.hideOC = ui->actionHideOC->isChecked();
  ctx.hideAN = ui->actionHideAN->isChecked();
  ctx.territory1 = m_config.Territory1();
  ctx.territory2 = m_config.Territory2();
  ctx.territory3 = m_config.Territory3();
  ctx.territory4 = m_config.Territory4();
  ctx.currentBand = nominalRxBand ();
  ctx.mode = m_mode;
  ctx.pounce = pounce;
  ctx.respondPolicy = autoRespondPolicy ();

  auto filterResult = MessageFilterLogic::evaluateMSK144(decodedtext, ctx, &m_logBook);
  if (filterResult.filtered) filtered = true;
  if (filterResult.resetPoints) m_autoRespondScores.reset();
  if (filterResult.shouldReturn) return;

  // IC8TEM-Claude (10/12, voce 145, IC8TEM: «l'esclusione dei filtri, ad esempio DL, OK, HB9 ecc., credo che non funzioni
  // in MSK: da me le stazioni passano comunque»): le righe MSK144 arrivano in Attivita' di banda da qui, non da
  // displayDecodedTextLine: i paesi della finestra Filtri (DXCC si'/no), che l'operatore accende apposta, valgono anche
  // qui. Come in FT8 la riga si toglie solo dalla vista: variabile locale, non il «filtered» globale, che nei percorsi
  // con piu' righe di fila (MSHV, display MS, secondo canale) nessuno azzera e avrebbe nascosto anche la riga dopo, pure
  // se per me (revisione); ALL.TXT, UDP e risposta automatica restano come prima. Passano sempre: righe per me e del DX
  // in corso (nbmFilterAccepts), righe dubbie del riconoscitore a priori (voce 74, in grigio), righe tardive e i modi a
  // caratteri (FSK441/JTMS/ISCAT/JT6M: un pezzo di riga per me puo' non contenere il mio nominativo intero).
  // Continenti, quadrati e «solo nuovi» nei modi MS restano spenti come l'8/12 («deve scrivere tutto nella finestra
  // principale»).
  bool const nbmMsText = nbm::msFamilyOf (m_nbmFastModeLabel.isEmpty () ? m_mode : m_nbmFastModeLabel) == nbm::MsFamily::Text;
  bool const nbmFiltriHide = !m_nbmLateLine && !nbmMsDoubt && !nbmMsText && m_nbmFilter.enabled
    && m_nbmFilter.forDecodes && !nbmFilterAccepts (decodedtext);

  // hide or ignore callsigns for MSK144
  if (ui->actionHideIgnored->isChecked() or ui->actionHideToday->isChecked() or ui->actionIgnoreIgnored->isChecked() or ui->actionIgnoreToday->isChecked()
      or (m_nbmHideNonLotw && m_nbmHideNonLotw->isChecked ())) {
      QString today = QDateTime::currentDateTimeUtc().toString ("yyyy-MM-dd");
      QString yesterday = QDateTime::currentDateTimeUtc().addDays(-1).toString ("yyyy-MM-dd");
      QString deCall;
      QString deGrid;
      decodedtext.deCallAndGrid(/*out*/deCall,deGrid);
      if (ui->actionHideIgnored->isChecked() && !(ui->cbBypass->isChecked() || msAll) && nbm_ignore_has(ignoreList, deCall)) filtered = true;
      if (m_nbmHideNonLotw && m_nbmHideNonLotw->isChecked () && !(ui->cbBypass->isChecked () || msAll)
          && !deCall.isEmpty () && !deCall.startsWith ('<')
          && !decodedtext.string ().contains (' ' + m_config.my_callsign () + ' ')
          && !nbmIsLotwUser (deCall)) filtered = true;
      if (ui->actionHideToday->isChecked() && !(ui->cbBypass->isChecked() || msAll) && !nbmIsMsMode () && !nbmAnswerAll && (
            nbm::txLogWorkedOn (txLog, today, deCall)
            or (m_config.twoDays() && nbm::txLogWorkedOn (txLog, yesterday, deCall)))) {
         filtered = true;
      }
      if (ui->actionIgnoreIgnored->isChecked() && nbm_ignore_has(ignoreList, deCall)) {
        ignored = true;
        m_muted = true;
      }
      if (ui->actionIgnoreToday->isChecked() && !nbmAnswerAll && (nbm::txLogWorkedOn (txLog, today, deCall)
          or (m_config.twoDays() && nbm::txLogWorkedOn (txLog, yesterday, deCall)))) {
        ignored = true;
        m_muted = true;
      }
  }
  if (ui->actionIgnoreB4->isChecked() && (pounce or m_auto) && !nbmAnswerAll) {
    QString deCall;
    QString deGrid;
    decodedtext.deCallAndGrid(/*out*/deCall,deGrid);
    bool callB4onBand;
    bool countryB4onBand;
    bool gridB4onBand;
    bool continentB4onBand;
    bool CQZoneB4onBand;
    bool ITUZoneB4onBand;
    auto const& looked_up = m_logBook.countries ()->lookup (deCall);
    m_logBook.match (deCall, m_mode, deGrid, looked_up, callB4onBand, countryB4onBand, gridB4onBand,
      continentB4onBand, CQZoneB4onBand, ITUZoneB4onBand, nominalRxBand ());
    if (callB4onBand && ui->actionIgnoreB4->isChecked() && !ui->cbBypass->isChecked()) {
      ignored = true;
      m_muted = true;
    }
  }

  // IC8TEM-Claude (8/12, voce 23): la riga MS dubbia non passa dalle funzioni Wait (risposta automatica)
  // IC8TEM-Claude (8/12, voce 10): in FSK441 i messaggi sono testo libero (non 77 bit): attesa e risposta, risposta
  // automatica al CQ e auto-sequenza di WSJT-X li leggerebbero male. Li guida nbmFsk441Decode piu' sotto
  bool const fsk441 = nbmFsk441Active ();
  // IC8TEM-Claude (16/12, voce 450, IC8TEM: «Solo per KiwiSDR/remoti»): una riga «solo S» del secondo canale che viene
  // da un ricevitore lontano (KiwiSDR, SpyServer, rtl_tcp/TCI/SDRangel non di casa) non fa partire risposte
  // automatiche: funzioni Wait, W&P, risposta al CQ (la Multi Answer e l'auto-sequenza non le ricevono gia'). Forse da
  // casa quella stazione non si sente. Il clic dell'operatore non passa di qui; con un SDR di casa resta tutto com'era
  bool const nbmDivBrake = m_nbmSdrCh2Line
    && nbm::diversity::blockAuto (nbmDivRemoteSecond (), nbm::diversity::Kind::SdrOnly, true);
  if (nbmDivBrake) nbmDivBrakeLog (decodedtext);
  if (!nbmDivBrake && !nbmMsDoubt && !nbmStar && !fsk441 && processWaitReplyCall(
        decodedtext, DecodedMessageReaction::WaitDecodeSource::Msk144FastDecoder)
      == DecodedMessageReaction::ReactionDisposition::IgnoreDecode) return;

  // IC8TEM-Claude (6/12, revisione): con «(L)» nella colonna delle annotazioni la riga tardiva e' un messaggio standard
  // e arriverebbe alla risposta automatica al CQ (prima la «L» attaccata la rendeva non standard): a TX gia' in aria
  // cambierebbe DX call e messaggio a meta' periodo. La riga tardiva guida solo il QSO in corso (auto_sequence piu' sotto)
  if (!m_nbmLateLine && !nbmDivBrake && !nbmMsDoubt && !nbmStar && !fsk441)
    updateRespondTarget(decodedtext, text, pounce, m_dateTimeSeqStart, m_diskData);
  // IC8TEM-Claude (4/12, PE1GIX): per la riga della fase tardiva i filtri di Attivita' di banda li ha gia'
  // applicati nbmLateIngest (gli stessi delle righe normali); quelli qui sopra sono le regole MSK144.
  // Se e' per me (o sulla mia frequenza RX) va anche nella finestra a destra, come nel percorso normale
  bool nbmLateRight = false;
  if (m_nbmLateLine)
    {
      filtered = m_nbmLateHideLeft;
      nbmLateRight = nbmLateShowRight (decodedtext);
    }
  // show distance and bearing for MSK144
  if ((!filtered or m_config.filters_for_Wait_and_Pounce_only()) && !nbmFiltriHide) {   // voce 145: Filtri, solo la vista
      QString distance;
      QString deCall;
      QString deGrid;
      decodedtext.deCallAndGrid(deCall,deGrid);
      if ((m_config.showDistance() || m_config.showAzimuth()) && deGrid.contains(MainWindow::grid_regexp)) {
          double utch=0.0;
          int nAz,nEl,nDmiles,nDkm,nHotAz,nHotABetter;
          QString my_Grid = m_config.my_grid();
          if (my_Grid.length() < 5) my_Grid = m_config.my_grid().left(4)+"mm";
          QString de_Grid= deGrid.left(4)+"mm";
          azdist_(const_cast <char *> (my_Grid.toLatin1().constData()),
                  const_cast <char *> (de_Grid.toLatin1().constData()),&utch,
                  &nAz,&nEl,&nDmiles,&nDkm,&nHotAz,&nHotABetter,(FCL)6,(FCL)6);
          if (m_config.showDistance()) {
              int nd=nDkm;
              if(m_config.miles()) nd=nDmiles;
              distance = QString::number(nd);
              if(m_config.miles()) distance += " mi";
              if(!m_config.miles()) distance += " km";
          }
          if (m_config.showAzimuth()) {
              if (distance.length()) distance += " / ";
              distance += QString::number(nAz) + "°";
          }
          // NBMODES-IC8TEM (3/12): angoli HOT A/B per il puntamento d'antenna nei modi MS.
          // Metodo AMS (J. Richardson, "Some Notes and Equations for Forward Scatter",
          // riportata da DJ5HG), come in YA-MS e MSHV: l'hot spot classico sta a
          // (D/2)*tan(delta) ai lati del punto medio, perpendicolare alla tratta; visto da
          // casa l'antenna va puntata ad azimut_diretto +/- delta, con delta dalla tabella
          // AMS (13 gradi a 1000 km, 11 a 1250, 10 a >=1500 km). A sinistra Hot A, a destra Hot B.
          // voce 403 (16/12): stessa funzione del rotore e della finestrella HOT (tabella AMS 203 intera, o la
          // distanza scritta a mano); prima qui 13 gradi fissi sotto 1000 km. Stesso locatore a 4+mm di prima.
          nbm::hot::Result hot;
          if (nbm::hot::isMsMode (m_mode) && nDkm > 0 && nbmHotFor (de_Grid, &hot)) {
              if (distance.length()) distance += " / ";
              distance += QStringLiteral ("HOT A %1° B %2°").arg (nbm::hot::azInt (hot.azA)).arg (nbm::hot::azInt (hot.azB));
          }
      }

      // mute audible alerts when callsign is on the Ignored List for MSK144
      if (m_config.alert_Enabled() && !ui->cbBypass->isChecked() && deCall!="" && nbm_ignore_has(ignoreList, deCall)) m_muted = true;

      // insert blank line for MSK144
      int ntime=6;
      if (!m_nbmLateLine && (m_config.insert_blank() or m_config.alert_Enabled()) && !BlankLineInserted && (text.left(ntime) != m_tBlankLine) && text.left(4).contains(four_digit_regexp) && !m_diskData) {
        ui->decodedTextBrowser->new_period ();
        if (m_config.insert_blank () && (!filtered or m_config.filters_for_Wait_and_Pounce_only())) {
          QString band;
          if(((QDateTime::currentMSecsSinceEpoch() / 1000 - m_secBandChanged) > 4*int(m_TRperiod)/4) or m_displayBand) {
            band = ' ' + m_config.bands ()->find (m_operatingFrequency.rx ());
          }
          // IC8TEM-Claude (9/12, voce 10): con il display MS in FSK441/JTMS/ISCAT/JT6M la radio resta in MSK144, ma
          // l'intestazione del periodo porta il modo che si sta ricevendo (come le righe di ALL.TXT)
          QString const sepMode = (m_mode == "MSK144" && m_nbmPing && m_nbmPing->msMode () != "MSK144") ? m_nbmPing->msMode () : m_mode;
          if (m_config.insert_blank ()) {
            if (ui->actionUse_Dark_Style->isChecked()) {
              if (m_config.detailed_blank()) {
                if (m_config.DXCC()) {
                  ui->decodedTextBrowser->insertText(("------ " + m_dateTimeSeqStart.toString("yyyy-MM-dd - hh:mm:ss' UTC - '") + m_currentBandPeriod + " - " + sepMode + " ------"), "#a2a2a2", "#000000");
                } else {
                  ui->decodedTextBrowser->insertText(("------ " + m_dateTimeSeqStart.toString("yyyy-MM-dd - hh:mm:ss' UTC - '") + m_currentBandPeriod + " - " + sepMode), "#a2a2a2", "#000000");
                }
              } else {
                ui->decodedTextBrowser->insertText(band.rightJustified(40, '-'), "#a2a2a2", "#000000");
              }
            } else {
              if (m_config.detailed_blank()) {
                if (m_config.DXCC()) {
                  ui->decodedTextBrowser->insertLineSpacer ("------ " + m_dateTimeSeqStart.toString("yyyy-MM-dd - hh:mm:ss' UTC - '") + m_currentBandPeriod + " - " + sepMode + " ------");
                } else {
                  ui->decodedTextBrowser->insertLineSpacer ("------ " + m_dateTimeSeqStart.toString("yyyy-MM-dd - hh:mm:ss' UTC - '") + m_currentBandPeriod + " - " + sepMode);
                }
              } else {
                ui->decodedTextBrowser->insertLineSpacer (band.rightJustified  (40, '-'));
              }
            }
          }
          BlankLineInserted = true;
          m_tBlankLine = text.left(ntime);
        }
      }

      // display decodes for the fast modes must be done before highlighting any call or grid for MSK144
      bool haveFSpread {false};
      float fSpread {0.};
      bool bDisplayPoints {false};
      m_points = 0;

      ui->decodedTextBrowser->displayDecodedText (decodedtext, m_config.my_callsign (), m_mode, m_config.DXCC (),
        m_logBook, m_currentBandPeriod, m_config.ppfx (),
        nbmCqOnlyFilters (),
        haveFSpread, fSpread, bDisplayPoints, m_points, distance, m_muted);
      nbm::decodeSourceMark () = 0;   // consumato: la provenienza marca solo la riga appena mostrata
      if(m_position != 0) ui->decodedTextBrowser->horizontalScrollBar()->setValue(m_position);

      // display "73" messages for us also in the right pane
      if (m_mode=="MSK144" && text.mid(22).contains(m_baseCall + " " + m_hisCall + " 73")) {
          ui->decodedTextBrowser2->displayDecodedText (decodedtext, m_config.my_callsign (), m_mode, m_config.DXCC (),
            m_logBook, nominalRxBand (), m_config.ppfx (), false, false, 0.0, false, -99, "", m_muted);
          applyHighlighting(decodedtext, ui->decodedTextBrowser2, false, play_Wanted, play_DXcall);
      }
  }
  if (nbmLateRight)
    {
      ui->decodedTextBrowser2->displayDecodedText (decodedtext, m_config.my_callsign (), m_mode, m_config.DXCC (),
        m_logBook, nominalRxBand (), m_config.ppfx (), false, false, 0.0, false, -99, "", m_muted);
      applyHighlighting (decodedtext, ui->decodedTextBrowser2, false, play_Wanted, play_DXcall);
    }


  // highlight orange and blue callsigns for MSK144
  if(m_config.highlight_orange() or (m_config.highlight_blue()) or ui->actionHighlight_Whitelist_entries->isChecked()) {
      QString deCall;
      QString deGrid;
      decodedtext.deCallAndGrid(/*out*/deCall,deGrid);
      QStringList tw;
      tw=text.mid(22).split(" ",SkipEmptyParts);
      if (m_config.highlight_orange() && deCall.size()>2
          && HighlightingRules::matchesCallsignPrefix(m_config.highlight_orange_callsigns(), deCall)) {
        ui->decodedTextBrowser->highlight_callsign(deCall, QColor(225,75,0), QColor(255,255,255), true);
        if (m_config.alert_Enabled() && m_config.alert_Wanted() && !m_muted) play_Wanted = true;
      }
      if (m_config.highlight_orange() && deGrid.size()>3 && m_config.highlight_orange_callsigns().contains(deGrid)) {
        ui->decodedTextBrowser->highlight_callsign(deGrid, QColor(225,75,0), QColor(255,255,255), true);
        if (m_config.alert_Enabled() && m_config.alert_Wanted() && !m_muted) play_Wanted = true;
      }
      if (m_config.highlight_blue() && deCall.size()>2
          && HighlightingRules::matchesCallsignPrefix(m_config.highlight_blue_callsigns(), deCall)) {
        ui->decodedTextBrowser->highlight_callsign(deCall, QColor(0,100,255), QColor(255,255,255), true);
        if (m_config.alert_Enabled() && m_config.alert_Wanted() && !m_muted) play_Wanted = true;
      }
      if (m_config.highlight_blue() && deGrid.size()>3 && m_config.highlight_blue_callsigns().contains(deGrid)) {
        ui->decodedTextBrowser->highlight_callsign(deGrid, QColor(0,100,255), QColor(255,255,255), true);
        if (m_config.alert_Enabled() && m_config.alert_Wanted() && !m_muted) play_Wanted = true;
      }
      // highlight directional calls
      if (tw.size () > 2) {
        if (m_config.highlight_orange() && tw[0]=="CQ"
            && HighlightingRules::matchesDirectionalCall(m_config.highlight_orange_callsigns(), tw[1])) {
          ui->decodedTextBrowser->highlight_callsign(tw[1], QColor(225,75,0), QColor(255,255,255), true);
          if (m_config.alert_Enabled() && m_config.alert_Wanted() && !m_muted && tw[1]!="") play_Wanted = true;
        }
        if (m_config.highlight_blue() && tw[0]=="CQ"
            && HighlightingRules::matchesDirectionalCall(m_config.highlight_blue_callsigns(), tw[1])) {
          ui->decodedTextBrowser->highlight_callsign(tw[1], QColor(0,100,255), QColor(255,255,255), true);
          if (m_config.alert_Enabled() && m_config.alert_Wanted() && !m_muted && tw[1]!="") play_Wanted = true;
        }
      }
      // highlight Whitelist entries
      if (ui->actionHighlight_Whitelist_entries->isChecked() && deCall.size()>2 &&
          MessageFilter::containsAny(deCall, m_config.whitelist_keywords())) {
        ui->decodedTextBrowser->highlight_callsign(deCall, QColor(170,0,127), QColor(255,255,255), true);
        if (m_config.alert_Enabled() && m_config.alert_Wanted() && !m_muted) play_Wanted = true;
      }
  }

  // highlight callsigns worked B4 on band or worked today or from the Ignore List for MSK144
  if(ui->actionHighlightB4->isChecked() or ui->actionHighlightToday->isChecked() or ui->actionHighlightIgnored->isChecked()
     or ui->actionHighlightTerritory1->isChecked() or ui->actionHighlightTerritory2->isChecked()
     or ui->actionHighlightTerritory3->isChecked() or ui->actionHighlightTerritory4->isChecked()) {
      QString today = QDateTime::currentDateTimeUtc().toString ("yyyy-MM-dd");
      QString yesterday = QDateTime::currentDateTimeUtc().addDays(-1).toString ("yyyy-MM-dd");
      QString deCall;
      QString deGrid;
      decodedtext.deCallAndGrid(/*out*/deCall,deGrid);
      bool callB4onBand;
      bool countryB4onBand;
      bool gridB4onBand;
      bool continentB4onBand;
      bool CQZoneB4onBand;
      bool ITUZoneB4onBand;
      if (ui->actionHighlightB4->isChecked()) {
          auto const& looked_up = m_logBook.countries ()->lookup (deCall);
          m_logBook.match (deCall, m_mode, deGrid, looked_up, callB4onBand, countryB4onBand, gridB4onBand,
                           continentB4onBand, CQZoneB4onBand, ITUZoneB4onBand, nominalRxBand ());
          if (callB4onBand) ui->decodedTextBrowser->highlight_callsign(deCall, QColor(195,195,195), QColor(0,0,0), true);
      }
      if (ui->actionHighlightToday->isChecked() && (
            nbm::txLogWorkedOn (txLog, today, deCall)
            or (m_config.twoDays() && nbm::txLogWorkedOn (txLog, yesterday, deCall)))) {
         ui->decodedTextBrowser->highlight_callsign(deCall, QColor(100,100,100), QColor(255,255,0), true);
      }
      if (ui->actionHighlightIgnored->isChecked() && nbm_ignore_has(ignoreList, deCall)) {
         ui->decodedTextBrowser->highlight_callsign(deCall, QColor(85,0,0), QColor(255,255,0), true);
      }
      // search for country names
      if (ui->actionHighlightTerritory1->isChecked() or ui->actionHighlightTerritory2->isChecked() or
          ui->actionHighlightTerritory3->isChecked() or ui->actionHighlightTerritory4->isChecked()) {
        auto const& looked_up = m_logBook.countries ()->lookup (deCall);
        auto const entity_view = m_config.include_WAE_entities () ? AD1CCty::EntityView::WAE : AD1CCty::EntityView::DXCC;
        auto const& countryName = looked_up.identity (entity_view).abbreviated_name;
        if (ui->actionHighlightTerritory1->isChecked() && countryName.contains(m_config.Territory1())
            && (m_config.Territory1()!="") && !ui->cbBypass->isChecked()) ui->decodedTextBrowser->highlight_callsign(deCall, QColor(115,43,245), QColor(255,255,255), true);
        if (ui->actionHighlightTerritory2->isChecked() && countryName.contains(m_config.Territory2())
            && (m_config.Territory2()!="") && !ui->cbBypass->isChecked()) ui->decodedTextBrowser->highlight_callsign(deCall, QColor(115,43,245), QColor(255,255,255), true);
        if (ui->actionHighlightTerritory3->isChecked() && countryName.contains(m_config.Territory3())
            && (m_config.Territory3()!="") && !ui->cbBypass->isChecked()) ui->decodedTextBrowser->highlight_callsign(deCall, QColor(115,43,245), QColor(255,255,255), true);
        if (ui->actionHighlightTerritory4->isChecked() && countryName.contains(m_config.Territory4())
            && (m_config.Territory4()!="") && !ui->cbBypass->isChecked()) ui->decodedTextBrowser->highlight_callsign(deCall, QColor(115,43,245), QColor(255,255,255), true);
      }
  }

  // Highlight DX Call/Grid for MSK144
  if (!pounce && (m_config.highlight_DXcall () or m_config.alert_Enabled()) && (m_hisCall!="") && ((text.contains(nbmDxCallRegex (m_hisCall)[0]))
      || (decodedtext.string().contains("<...> " + m_hisCall))))  {
    if (m_config.alert_Enabled() && m_config.alert_DXcall() && !m_muted) play_DXcall = true;
    if (m_config.highlight_DXcall()) {
      // repeated highlighting to override JTAlert
      ui->decodedTextBrowser->highlight_callsign(m_hisCall, QColor(255,0,0), QColor(255,255,255), true);
      QTimer::singleShot (500, this, [=] {ui->decodedTextBrowser->highlight_callsign(m_hisCall, QColor(255,0,0), QColor(255,255,255), true);});
      QTimer::singleShot (1000, this, [=] {ui->decodedTextBrowser->highlight_callsign(m_hisCall, QColor(255,0,0), QColor(255,255,255), true);});
      QTimer::singleShot (2500, this, [=] {ui->decodedTextBrowser->highlight_callsign(m_hisCall, QColor(255,0,0), QColor(255,255,255), true);});
    }
  }
  if (!pounce && (m_config.highlight_DXgrid () or m_config.alert_Enabled()) && (m_hisGrid!="") && (decodedtext.string().contains(m_hisGrid.left(4))))  {
    if (m_config.highlight_DXgrid()) ui->decodedTextBrowser->highlight_callsign(m_hisGrid.left(4), QColor(0,0,200), QColor(255,255,255), true);
    if (m_config.alert_Enabled() && m_config.alert_DXcall() && !m_muted) play_DXcall = true;
  }
  playDecodeAlertSound(play_Wanted, play_DXcall);
  play_Wanted = play_DXcall = false;

  m_bDecoded=true;
  // IC8TEM-Claude (6/12, voce 9b): ping del corrispondente (lui trasmette: secondo campo, o CQ/QRZ col suo
  // nominativo); serve alla rinuncia del QSO random nei modi MS
  if (nbmIsMsMode () && !m_nbmSecondChannelLine && !nbmStar)   // voce 150: non la riga sommata
    {
      auto const w = decodedtext.message ().simplified ().split (' ');
      auto const dx = Radio::base_callsign (ui->dxCallEntry->text ().trimmed ().toUpper ());
      if (!dx.isEmpty () && w.size () >= 2 && Radio::base_callsign (QString {w[1]}.remove ('<').remove ('>')) == dx)
        {
          m_nbmMsHeardCall = dx;
          m_nbmMsHeardMs = QDateTime::currentMSecsSinceEpoch ();
        }
    }
  // IC8TEM-Claude (6/12, voce 9a): istante del ping per il WAV corto (solo l'audio della radio, niente fase tardiva)
  if (m_mode == "MSK144" && !m_nbmSecondChannelLine && !m_nbmLateLine)
    {
      auto const f = decodedtext.string ().trimmed ().split (QRegularExpression {"\\s+"});
      bool ok = false;
      double const t = f.size () > 2 ? f[2].toDouble (&ok) : 0.0;
      if (ok)
        {
          m_nbmPingTimes.append (qMakePair (f[0], t));
          while (m_nbmPingTimes.size () > 300) m_nbmPingTimes.removeFirst ();
        }
    }
  // il secondo canale SDR non comanda la sequenza: la TX resta sulla radio. 1.1.0 (registro del 2/12 08:19,
  // JJ2CJB): una riga della fase tardiva che e' per me e viene dal DX del QSO in corso (es. il suo RR73
  // trovato solo nella fase tardiva) comanda la sequenza, altrimenti si continuava a mandare R-13
  bool lateForMyQso = false;
  if (m_nbmLateLine)
    {
      auto const w = decodedtext.message ().simplified ().split (' ');
      auto const dx = Radio::base_callsign (ui->dxCallEntry->text ().trimmed ().toUpper ());
      lateForMyQso = w.size () >= 2 && !dx.isEmpty ()
        && Radio::base_callsign (w.value (0)) == Radio::base_callsign (m_config.my_callsign ())
        && Radio::base_callsign (w.value (1).remove ('<').remove ('>')) == dx;
      if (lateForMyQso) LOG_INFO ("FASE TARDIVA: riga per il QSO in corso, guida la sequenza: " << decodedtext.message ().toStdString ());
      if (lateForMyQso) nbmRepeatNoteDecode (decodedtext.message ());   // risposta del DX: ripetizioni da capo
      // voci 250-251: anche le righe tardive dicono che il DX e' vivo; revisione 1.9.0: con la chiave del periodo, cosi'
      // una riga di un periodo gia' superato non riaccende «DX occupato» (vedi nbm::jtdxseq::noteBusy)
      nbmJtdxSeqNoteDecode (decodedtext.message (), decodedtext.string ().left (6));
      // IC8TEM-Claude (4/12, IC8TEM: «ok», passare alla MA quello che trova la fase tardiva). La riga del periodo che la
      // MA ha appena elaborato vale in pieno; 6/12 (IC8TEM: «le decodifiche lente puoi inserirle in coda sempre»): quella
      // di un periodo gia' superato (fonte lenta) va solo in coda, senza cambiare il periodo della MA (prima si scartava)
      // Revisione: «gia' superato» vuol dire piu' vecchio, non diverso: se la decodifica normale del periodo non ha
      // trovato niente (banda tranquilla) m_nbmMaPeriod e' rimasto indietro e la riga del periodo appena finito vale in pieno
      if (m_nbmMaOn && (m_mode == "FT8" || m_mode == "FT4"))
        {
          auto const linePeriod = decodedtext.string ().left (6).trimmed ();
          nbmMaCollect (decodedtext, nbm::ma::lateLineStale (QDateTime::currentMSecsSinceEpoch (), m_TRperiod, linePeriod, m_nbmMaPeriod));
        }
    }
  if (fsk441)
    {
      // IC8TEM-Claude (8/12, voce 10): auto-sequenza IARU di FSK441 come MSHV; il secondo canale SDR non la guida
      if (!m_nbmSecondChannelLine) nbmFsk441Decode (message);
      // IC8TEM-Claude (11/12, voce 178, proposta 14): spot a PSK Reporter col modo vero (FSK441/JT6M); solo le righe di
      // MSHV (non quelle MSK144 di WSJT-X), non dubbie, non del secondo canale SDR (come pskPost qui sotto)
      if (nbmMsText && !m_nbmSecondChannelLine && !nbmMsDoubt) nbmFsk441Spot (decodedtext);
    }
  else if ((!m_nbmSecondChannelLine || lateForMyQso) && !nbmMsDoubt && !nbmStar)   // voce 23: la riga MS dubbia non guida il QSO
    {
      // IC8TEM-Claude (8/12, voce 0): a TX in corso auto_sequence chiede di rifare l'onda col messaggio nuovo;
      // nbmTxSwitchLate decide se il cambio va in aria adesso (finche' si decodifica) o al prossimo periodo
      bool const restartBefore = m_restart;
      QString const onAir = m_currentMessage;
      nbmWeakRr73Collect (decodedtext);   // voce 237 (revisione): anche il 73 trovato dalla fase tardiva ferma gli RR73 in piu'
      auto_sequence (decodedtext, ui->sbFtol->value (), std::numeric_limits<unsigned>::max ());
      if (lateForMyQso && !restartBefore) nbmTxSwitchLate (onAir);
    }
  postDecode (true, decodedtext.string ());
//    writeAllTxt(message);
  // voce 150 (revisione): ALL.TXT e' scritto nella codepage di Windows, dove la ★ diventerebbe «?» (carattere FSK441
  // valido): la riga sommata vi si scrive con «[somma]» al posto della ★
  write_all("Rx", nbmStar ? QString {message}.replace (QChar {0x2605}, QStringLiteral ("[somma]")) : message);
  bool stdMsg = !nbmStar && decodedtext.report(m_baseCall,
                Radio::base_callsign(ui->dxCallEntry->text()),m_rptRcvd);
  if (stdMsg && !m_nbmSecondChannelLine && !nbmMsDoubt) pskPost (decodedtext);
  if(ui->actionEnable_QSY_Popups->isChecked() || m_qsymonitorWidget) showQSYMessage(message);
}


void MainWindow::showQSYMessage(QString message)
{
  QString the_line = message;
  QString qCall = QString(Radio::base_callsign(m_config.my_callsign ()));
  QString qDXCall = QString(Radio::base_callsign(ui->dxCallEntry->text()));
  if(QSYMessageParser::mightContainMessage(the_line.mid(22))) {
    if(!(the_line.contains("OKQSY") || the_line.contains("NOQSY"))) {
      QStringList bhList = the_line.split(" ",SkipEmptyParts);
      QSYMessageParser::LineResult const qsy = QSYMessageParser::decodeLine (the_line, m_config.region ());
      if (qsy.message) {
        QString const the_call = qsy.call;
        QString const finalMatch = qsy.payload;
        if(the_call == qCall && ui->actionEnable_QSY_Popups->isChecked()) {
          if(m_QSYMessageWidget) m_QSYMessageWidget->write_settings();
          m_QSYMessageWidget.reset (new QSYMessage(finalMatch, qCall, m_settings, &m_config));

          connect (this, &MainWindow::finished, m_QSYMessageWidget.data (), &QSYMessage::close);
          connect (m_QSYMessageWidget.data (), &QSYMessage::sendReply, this, &MainWindow::reply_tx5,static_cast<Qt::ConnectionType>(Qt::UniqueConnection));
          m_QSYMessageWidget->setWindowFlags(m_QSYMessageWidget->windowFlags() | Qt::WindowStaysOnTopHint);
          m_QSYMessageWidget->show();
          m_QSYMessageWidget->raise();
          m_QSYMessageWidget->activateWindow();
        }
        if(m_qsymonitorWidget && qsy.message.type == QSYMessageParser::Type::Frequency) m_qsymonitorWidget->getQSYData(QString(bhList[0]) + " " + the_call + " " + finalMatch);
        if (m_config.alert_Enabled() && m_config.alert_QSYmessage() && (the_line.contains(qCall) or the_line.contains(qDXCall))) alertQSYmessage();
      }
    }
    else if (((the_line.mid(22).contains(qDXCall + QString(".") + "OKQSY") || the_line.mid(22).contains(qDXCall +QString(".") + "NOQSY"))) && ui->actionEnable_QSY_Popups->isChecked()) {
      QString yesOrNo = " ";
      if (the_line.contains("OKQSY")) {
        yesOrNo = QString(" OKQSY");
      } else {
        yesOrNo = QString(" NOQSY");
      }
      on_stopTxButton_clicked();
      QString qNewMessage = QString("$ ") + qDXCall + yesOrNo;
      if(m_QSYMessageWidget) m_QSYMessageWidget->write_settings();
      m_QSYMessageWidget.reset (new QSYMessage(qNewMessage, qDXCall, m_settings, &m_config));

      connect (this, &MainWindow::finished, m_QSYMessageWidget.data (), &QSYMessage::close);
      m_QSYMessageWidget->show();
      m_QSYMessageWidget->raise();
      m_QSYMessageWidget->activateWindow();
      if (m_config.alert_Enabled() && m_config.alert_QSYmessage() && (the_line.contains(qCall) or the_line.contains(qDXCall))) alertQSYmessage();
    }
  }
}

// IC8TEM-Claude (12/12, sottoprofili per nominativo): stesse conseguenze del nominativo o del locatore cambiati nelle
// Impostazioni (vedi sotto), ma senza aprire la finestra e senza ricreare la MainWindow: le decodifiche restano
// IC8TEM-Claude (12/12, sottoprofili): se il nominativo e' cambiato (da un cambio di profilo o dalle Impostazioni) le guardie dei
// doppioni (log automatico e Multi Answer) si scambiano con quelle di quel nominativo, e la Multi Answer riparte da zero:
// coda e slot erano chi chiamava il nominativo vecchio. Un cambio di solo locatore non tocca niente
void MainWindow::nbmProfSwapGuards ()
{
  auto const mine = m_config.my_callsign ().trimmed ().toUpper ();
  if (mine == m_nbmProfGuardCall) return;
  m_nbmProfGuards[m_nbmProfGuardCall] = {m_nbmLogGuard, m_nbmMaLogged};
  auto const g = m_nbmProfGuards.take (mine);
  m_nbmLogGuard = g.first;
  m_nbmMaLogged = g.second;
  m_nbmProfGuardCall = mine;
  // stato della Multi Answer come in nbmMaSet: a fine QSO nbmMaComplete riaccende la TX da sola e risponderebbe col
  // nominativo nuovo a chi aveva chiamato il vecchio
  m_nbmMaQueue.clear ();
  m_nbmMaTarget.clear ();
  m_nbmMaTries = 0;
  m_nbmMaTxTo.clear ();
  m_nbmMaLeft.clear ();
  m_nbmMaIgnored.clear ();
  m_nbmMaPrevDriving = false;
  m_nbmMaSlots.clear ();
  m_nbmMaTxMsgs.clear ();
  m_nbmMaToMe.clear ();
  m_nbmMaSlotRx.clear ();
  m_nbmMaCqAfterQso = false;
  nbmMaRefresh ();
}

void MainWindow::nbmProfApplyStation ()
{
  m_baseCall = Radio::base_callsign (m_config.my_callsign ());
  ui->tx1->setEnabled (elide_tx1_not_allowed () || ui->tx1->isEnabled ());
  morse_(const_cast<char *> (m_config.my_callsign ().toLatin1().constData()),
         const_cast<int *> (icw), &m_ncw, (FCL)m_config.my_callsign().length());
  nbmCqTxSyncEnabled ();   // IC8TEM-Claude (17/12, voce 460): «Tx CQ» segue subito il nominativo del sottoprofilo
  updateJttySentExchange ();
  statusUpdate ();
  nbmApplyLogFilter ();
  on_dxGridEntry_textChanged (m_hisGrid);
  // gli spot in coda partono col nominativo di prima; la guardia dei doppioni e' per nominativo DX, e un secondo QSO con la
  // stessa stazione col nominativo nuovo deve andare nel log
  if (m_config.spot_to_psk_reporter ()) m_psk_Reporter.sendReport ();
  nbmProfSwapGuards ();
  pskSetLocal (nominalRxBand ());
  if (m_nbmPsk) m_nbmPsk->setMyCall (m_config.my_callsign ());   // PSKReporter «chi mi sente»
  // i messaggi Tx col nominativo e il locatore nuovi, anche il CQ (Tx6) a DX vuoto (e quello di FSK441)
  m_lastCallsign.clear ();
  if (ui->dxCallEntry->text ().trimmed ().isEmpty ()) genCQMsg ();
  else genStdMsgs (m_rpt);
}

void MainWindow::on_actionSettings_triggered()           // Setup Dialog (Settings dialog)
{
  // IC8TEM-Claude (17/12, voce 487): Impostazioni = lavoro lungo voluto, il cane da guardia alza la soglia a 10 minuti
  nbm::guiwatch::Pause const nbm_watch_pause;
  // IC8TEM-Claude (4/12, impostazioni e decodifiche, IC8TEM: «se apro le impostazioni sembra che il
  // programma si blocchi e non stampi le decodifiche di quel periodo»): prima che la finestra compaia
  // il thread dell'interfaccia lavora (porte seriali, valori, impaginazione di tutte le schede): su un
  // PC lento anche qualche secondo. In quel tempo i blocchi audio restano in coda; se il blocco scavalca
  // il cambio di periodo prima della decodifica finale, il Detector e' gia' passato al periodo nuovo e i
  // blocchi in coda del vecchio vengono scartati (ReceiveAudioConsumer::accept): quel periodo non si
  // decodifica piu'. Nella parte finale del periodo l'apertura aspetta l'inizio del periodo successivo
  // (decodifica finale gia' partita); a finestra aperta le decodifiche si stampano come sempre.
  // IC8TEM-Claude (4/12, impostazioni e decodifiche): il rinvio vale solo per la richiesta
  // dell'operatore (menu File > Impostazioni o F2, che passa dalla stessa azione). Chi chiama
  // direttamente (riconfigurazione guidata, che si aspetta la finestra modale gia' chiusa al
  // ritorno; prove NBM_SETTINGS_DEMO/GRAB; aperture programmate) apre subito come prima.
  static bool settings_deferred = false;
  bool const from_operator = sender () == ui->actionSettings;
  if (from_operator && settings_deferred) return;   // gia' in attesa: un secondo clic non apre due volte
  if (from_operator && m_monitoring && !m_transmitting && !m_diskData && !m_automated_test && m_TRperiod > 0.0)
    {
      auto const periodMs = qMax<qint64> (1, qRound64 (m_TRperiod * 1000.0));
      auto const intoPeriod = QDateTime::currentMSecsSinceEpoch () % periodMs;
      auto const guardMs = qMin<qint64> (4500, periodMs / 2);
      if (intoPeriod >= periodMs - guardMs)
        {
          auto const waitMs = periodMs - intoPeriod + 600;
          settings_deferred = true;
          LOG_INFO (QString {"Impostazioni: apertura rimandata di %1 ms (secondo %2 del periodo di %3 s), "
                             "prima parte la decodifica di questo periodo"}
                    .arg (waitMs).arg (intoPeriod / 1000.0, 0, 'f', 1).arg (m_TRperiod));
          showStatusMessage (tr ("Settings open in a moment: the decode of this period starts first"));
          QTimer::singleShot (int (waitMs), this, [this] {
            // se nel frattempo la finestra e' stata aperta da una chiamata diretta, non riaprirla
            settings_deferred = false;
            if (!inSettings) on_actionSettings_triggered ();
          });
          return;
        }
    }
  inSettings = true;

  m_config.read_CALL3_version();
  // things that might change that we need know about
  auto callsign = m_config.my_callsign ();
  auto my_grid = m_config.my_grid ();
  SpecOp nContest0=m_specOp;
  auto psk_on = m_config.spot_to_psk_reporter ();
  auto const superFox0 = m_config.superFox ();
  // IC8TEM-Claude (4/12, impostazioni e decodifiche): apertura e chiusura nel log, con il secondo del
  // periodo, per legare un periodo senza decodifiche a un'apertura delle Impostazioni
  QElapsedTimer settings_timer;
  settings_timer.start ();
  {
    auto const periodMs = qMax<qint64> (1, qRound64 (qMax (m_TRperiod, 0.001) * 1000.0));
    LOG_INFO (QString {"Impostazioni: aperte (secondo %1 del periodo, monitor %2, %3)"}
              .arg ((QDateTime::currentMSecsSinceEpoch () % periodMs) / 1000.0, 0, 'f', 1)
              .arg (m_monitoring ? "acceso" : "spento").arg (m_mode));
  }
  bool const settings_accepted = QDialog::Accepted == m_config.exec ();
  LOG_INFO (QString {"Impostazioni: chiuse (%1) dopo %2 ms"}
            .arg (settings_accepted ? "accettate" : "annullate").arg (settings_timer.elapsed ()));
  settings_timer.restart ();
  if (settings_accepted) {
    nbmApplyWorkedStyle ();   // scheda Notifiche: gia' lavorato (sfondo, barrato, nascondi)
    nbmApplyWorkedStyle ();   // NBMODES: nominativo per PSKReporter (sottolineato giallo)
    nbmApplyLogFilter ();     // filtro del log come JTDX (nominativo attuale, da data/ora)
    // IC8TEM-Claude (11/12, voce 210): casella «Secondo decoder FSK441 (N)» delle Impostazioni -> casella del display MS
    if (m_nbmPing) m_nbmPing->applyFskEngineN (m_settings->value ("NBM/Fsk441MotoreN", false).toBool ());
    nbmListenRefresh ();   // voce 410: le Impostazioni possono aver cambiato un'opzione di ascolto
    // IC8TEM-Claude (4/12, IC8TEM: «se vado nel menu impostazioni a vedere solo... perdo un passaggio»):
    // la decodifica in sospeso si annulla solo se cambia davvero qualcosa che la riguarda (vedi sotto)
    nbmProfFollowSettings ();   // IC8TEM-Claude (12/12): il sottoprofilo attivo segue nominativo e locatore
    updateJttySentExchange ();  // the contest exchange may have changed
    applyFootswitchSettings ();
    checkMSK144ContestType();
    if (m_config.my_callsign () != callsign) {
      m_baseCall = Radio::base_callsign (m_config.my_callsign ());
      ui->tx1->setEnabled (elide_tx1_not_allowed () || ui->tx1->isEnabled ());
      morse_(const_cast<char *> (m_config.my_callsign ().toLatin1().constData()),
             const_cast<int *> (icw), &m_ncw, (FCL)m_config.my_callsign().length());
      // IC8TEM-Claude (17/12, voce 460, richiesta della sessione generale): nominativo diventato composto (o tornato
      // semplice) nelle Impostazioni: «Tx CQ» e la sua frequenza si aggiornano subito, senza aspettare il cambio di modo
      nbmCqTxSyncEnabled ();
    }
    if (m_config.my_callsign () != callsign || m_config.my_grid () != my_grid) {
      statusUpdate ();
    }
    on_dxGridEntry_textChanged (m_hisGrid); // recalculate distances in case of units change
    enable_DXCC_entity (m_config.DXCC ());  // sets text window proportions and (re)inits the logbook

    pskSetLocal (nominalRxBand ());
    // this will close the connection to PSKReporter if it has been
    // disabled
    if (psk_on && !m_config.spot_to_psk_reporter ())
      {
        m_psk_Reporter.sendReport (true);
      }

    bool const next_tci_audio = m_config.tci_audio () && m_config.is_tci ();
    bool const next_tci_tx_audio = m_config.tci_tx_audio () && m_config.is_tci ();
    bool const transmit_sink_changed = next_tci_tx_audio != m_tci_tx_audio;
    m_tci_tx_audio = next_tci_tx_audio;
    LOG_INFO ("Audio routing: RX " << (next_tci_audio ? "TCI" : "sound card") << ", TX " << (next_tci_tx_audio ? "TCI" : "sound card"));
    bool const receive_source_changed = next_tci_audio != m_tci_audio;
    // IC8TEM-Claude (4/12): con la scheda audio l'OK fermava e riavviava SEMPRE il monitor ('|| !next_tci_audio'):
    // il riavvio azzera il buffer del periodo (Detector::reset), il periodo in corso non arrivava alla decodifica
    // finale e andava perso, e ogni OK mandava di nuovo comandi alla radio. Ora solo se il percorso RX cambia davvero.
    bool const rx_audio_restart = receive_source_changed || m_config.restart_tci ()
      || (!next_tci_audio && m_config.restart_audio_input ());
    if (rx_audio_restart
        || m_config.special_op_id () != nContest0
        || m_config.superFox () != superFox0)
      cancelPendingFt8Decode ("settings changed");
    bool was_monitoring = m_monitoring;
    if (m_monitoring && rx_audio_restart)
      on_monitorButton_clicked (false);
    if (receive_source_changed && !m_tci_audio) Q_EMIT stopAudioInputStream ();
    if (receive_source_changed && next_tci_audio)
      Q_EMIT m_config.transceiver_audio (false);
    m_tci_audio = next_tci_audio;
    if (receive_source_changed)
      {
        m_receiveConsumer.invalidate ();
        m_receiveQueue.clear ();
      }
    if (!m_tci_audio) {
      if(receive_source_changed || m_config.restart_audio_input ()) {
        startSoundcardInputStream ();
      }
    }
    if (!m_tci_tx_audio) {
      if((transmit_sink_changed || m_config.restart_audio_output ()) && !m_config.audio_output_device ().isNull ()) {
        Q_EMIT initializeAudioOutputStream (m_config.audio_output_device ()
                                            , AudioDevice::Mono == m_config.audio_output_channel () ? 1 : 2
                                            , m_tx_audio_buffer_frames);
      }
    }
    if (!was_monitoring && receive_source_changed && !m_tci_audio)
      Q_EMIT suspendAudioInputStream ();
    if (transmit_sink_changed && !m_transmitting) {
      double const tx_audio_hz = m_mode == "MSK144" ? 1000.0 : ui->TxFreqSpinBox->value () - m_operatingFrequency.audioOffset ();
      if (m_tci_tx_audio) {
        if (!operatingBand ().isEmpty ()) Q_EMIT m_config.transceiver_trfrequency (tx_audio_hz);
        sync_tci_tx_volume (true);
      } else {
        Q_EMIT transmitFrequency (tx_audio_hz);
      }
    }
    if (was_monitoring && rx_audio_restart
        && !m_monitoring && !m_transmitting && g_iptt!=1) {
      if(m_mode=="MSK144") {
        if (m_tci_tx_audio) {
          if (!operatingBand ().isEmpty ()) {
            Q_EMIT m_config.transceiver_trfrequency(1000.0);
          } else {
            rigFailure("TCI audio cannot be started as frequency is OOB");
          }
        } else {
          Q_EMIT transmitFrequency (1000.0);
        }
      } else {
        if (m_tci_tx_audio) {
          if (!operatingBand ().isEmpty ()) {
            Q_EMIT m_config.transceiver_trfrequency(ui->TxFreqSpinBox->value () - m_operatingFrequency.audioOffset ());
          } else {
            rigFailure("TCI audio cannot be started as frequency is OOB");
          }
        } else {
          Q_EMIT transmitFrequency (ui->TxFreqSpinBox->value() - m_operatingFrequency.audioOffset ());
        }
      }
      on_monitorButton_clicked (true); // reset audio streams
    }

    if (rigFailed or operatingBand ().isEmpty ()) displayDialFrequency ();   // reset frequency only when needed
    bool vhf {m_config.enable_VHF_features()};
    m_wideGraph->setVHF(vhf);
    if (!vhf && m_mode != "Q65" && m_mode != "JT65") ui->sbSubmode->setValue (0);   // voce 148: JT65 B/C senza VHF

    setup_status_bar (vhf);
    bool b = vhf && (m_mode=="JT4" or m_mode=="JT65" or
                     m_mode=="JT9" or m_mode=="MSK144" or m_mode=="Q65");
    if (b) {
      VHF_features_enabled(b);
      set_mode (m_mode);
      VHF_features_enabled(b);
    }

    m_config.transceiver_online ();
    sync_tci_tx_volume (true);
    if(!m_bFastMode) setXIT (ui->TxFreqSpinBox->value ());
    if ((m_config.single_decode () && !m_mode.startsWith ("FST4")) || m_mode=="JT4") {
      setDecodeTitles(tr ("Single-Period Decodes"), tr ("Average Decodes"));
    }

    update_watchdog_label ();
    if(!m_splitMode && ui->cbCQTx->isChecked ()) {
      // IC8TEM-Claude (16/12, voce 420): senza split la casella si spegne da sola: lo si dice nel registro verboso
      LOG_INFO ("CQ su altra frequenza spento: Split operation e' «Nessuno» (Impostazioni › Radio)");
      ui->cbCQTx->setChecked(false);
    }
    if(!m_config.enable_VHF_features()) {
      ui->actionInclude_averaging->setVisible(false);
      ui->actionInclude_correlation->setVisible (false);
      ui->actionInclude_averaging->setChecked(false);
      ui->actionInclude_correlation->setChecked(false);
      ui->actionEnable_AP_JT65->setVisible(false);
      ui->actionAuto_Clear_Avg->setVisible(false);
    }
    if(!(m_config.enable_VHF_features() && m_mode=="Q65")) {
      ui->actionDisable_clicks_on_waterfall->setVisible(false);
    }
    m_specOp=m_config.special_op_id();
    if(m_specOp!=nContest0) {
      m_q65PileupCopiedLastRxCall.clear();
      m_q65PileupCopiedCallers.clear();
      ui->tx1->setEnabled(true);
      ui->txb1->setEnabled(true);
      set_mode(m_mode, ModeEntry::RetunePolicy::Preserve);
    }
    chkFT4();
    if(SpecOp::EU_VHF==m_specOp and m_config.my_grid().size()<6) {
      MessageBox::information_message (this,
          "EU VHF Contest messages require a 6-character locator.");
    }
    if((m_specOp==SpecOp::FOX or m_specOp==SpecOp::HOUND) and
       m_mode!="FT8") {
      MessageBox::information_message (this,
          "Fox-and-Hound operation is available only in FT8 mode.\nGo back and change your selection.");
    }
    ui->labDXped->setVisible(SpecOp::NONE != m_specOp);
    set_mode(m_mode, ModeEntry::RetunePolicy::Preserve);

    // ensure a balanced layout
    qreal pointSize = m_config.text_font().pointSizeF();
    if (m_config.PWR_and_SWR()) {
      ui->label->setMinimumWidth (2.8*pointSize + 8);
      ui->label->setAlignment(Qt::AlignCenter);
      ui->outAttenuation->setMinimumWidth (2.8*pointSize + 8);
    }

    configActiveStations();
    check_button_color();
    cancelBestSPForCQSelection ();
    rigFailed = false;
    // IC8TEM-Claude (11/12, revisione voce 13): dopo l'OK la sorgente SDR rilegge indirizzo e ricevitore del TCI e,
    // con l'audio di ricezione passato al TCI, riavvia a parte l'I/Q della banda larga (stopAudioInputStream l'aveva
    // chiuso con la scheda audio). Con la scheda audio e le stesse impostazioni SDR non riavvia niente.
    nbmApplySdrConfig (false);
    // IC8TEM-Claude (11/12, voce 270): caselle «Abilita Q65/JT65 (sperimentale)» in Generale: lucchetti e fumetti
    // rifatti; se l'operatore ha rimesso il blocco sul modo in uso si torna a FT8
    nbmExpRefresh (true);

    inSettings = false;
    LOG_INFO (QString {"Impostazioni: applicate in %1 ms"}.arg (settings_timer.elapsed ()));
  } else {

    inSettings = false;
    if (m_footswitchPortReleased) applyFootswitchSettings ();  // Test CAT/PTT released its port
  }
}


void MainWindow::monitor (bool state)
{
  if (state && jttyDrainInProgress()) return;
  bool const leavingDiskData = state && m_diskData;
  if (state && !m_monitoring && m_mode == "JTTY") updateJttyReceiveContext();
  if (!state && m_mode == "JTTY") {
    auto const reason = m_jttyTxLifecycle.active () ? JttyReceiveReason::Transmission
                                     : JttyReceiveReason::MonitorStopped;
    m_detector->setInputStopReason(reason);
    m_config.transceiver_receive_stop_reason(reason);
  }
  ui->monitorButton->setChecked (state);
  if (state) {
    m_diskData = false;	// no longer reading WAV files
    if (!m_monitoring) {
      int ms=0;
      if(m_mode=="Echo") {
         float t_rxdelay=0.001*(QDateTime::currentMSecsSinceEpoch() - m_msEchoTxStart);
         if(t_rxdelay > 2.3 && t_rxdelay < 2.8 && m_tEcho > t_rxdelay) ms=int(1000*(m_tEcho-t_rxdelay));
      }
      if (m_tci_audio) {
        if (!operatingBand ().isEmpty ()) {
          if(ms>=10) {
            QTimer::singleShot (ms, this, [this] {
              if (m_monitoring && m_tci_audio)
                Q_EMIT m_config.transceiver_audio (true);
            });
          } else {
            Q_EMIT m_config.transceiver_audio(true);
          }
        } else {
          rigFailure("TCI audio cannot be started as frequency is OOB");
        }
      } else {
        if(ms>=10) {
          QTimer::singleShot (ms, this, [this] {
            if (m_monitoring && !m_tci_audio) Q_EMIT resumeAudioInputStream ();
          });
        } else {
          Q_EMIT resumeAudioInputStream ();
        }
      }
    }
  } else {
    if (m_tci_audio) {
      if (!operatingBand ().isEmpty ()) {
        Q_EMIT m_config.transceiver_audio(false);
      } else {
        rigFailure("TCI audio cannot be stopped as frequency is OOB");
      }
    } else {
      Q_EMIT suspendAudioInputStream ();
    }
  }
  m_monitoring = state;
  updateJttyPttStateLabel ();
  if (!state) cancelPendingFt8Decode ("monitoring stopped");
  if (leavingDiskData) updateDecodeControls ();
  check_button_color();
}

void MainWindow::on_actionAbout_triggered()                  //Display "About"
{
  CAboutDlg {this}.exec ();
}


void MainWindow::on_sbTxPercent_valueChanged (int n)
{
  update_dynamic_property (ui->sbTxPercent, "notx", !n);
}

// IC8TEM-Claude (5/12 notte, revisione): il DX che sto lavorando mi ha risposto (anche con lo stesso messaggio,
// perche' non ha copiato il mio): il QSO e' vivo, le ripetizioni «senza risposta» ripartono da capo. Chiamata sia
// dalle decodifiche normali sia dalla fase tardiva (le risposte deboli spesso arrivano solo da li').
void MainWindow::nbmRepeatNoteDecode (QString const& message)
{
  if (m_nbmRepeatCount <= 0) return;
  auto const dx = Radio::base_callsign (ui->dxCallEntry->text ().trimmed ().toUpper ());
  if (dx.isEmpty ()) return;
  auto const w = message.simplified ().split (' ');
  if (w.size () > 1 && Radio::base_callsign (QString {w.value (0)}.remove ('<').remove ('>')) == Radio::base_callsign (m_config.my_callsign ())
      && Radio::base_callsign (QString {w.value (1)}.remove ('<').remove ('>')) == dx)
    nbmRepeatReset ();
}

// IC8TEM-Claude (11/12, voci 250-251): ogni riga decodificata (normale o tardiva) aggiorna «DX vivo» e «DX occupato»
void MainWindow::nbmJtdxSeqNoteDecode (QString const& message, QString const& periodKey)
{
  auto const dx = Radio::base_callsign (ui->dxCallEntry->text ().trimmed ().toUpper ());
  auto const baseOf = [] (QString const& c) {return Radio::base_callsign (c);};
  qint64 const nowMs = QDateTime::currentMSecsSinceEpoch ();
  nbm::jtdxseq::noteDecode (m_nbmDxHeard, message, dx, +baseOf, nowMs);
  bool const wasBusy = !m_nbmDxBusy.dx.isEmpty ();
  bool const wasMulti = nbm::jtdxseq::multiSlot (m_nbmDxBusy, nowMs, m_TRperiod);
  nbm::jtdxseq::noteBusy (m_nbmDxBusy, message, dx, Radio::base_callsign (m_config.my_callsign ()), +baseOf, nowMs,
                          periodKey);
  // IC8TEM-Claude (11/12, revisione 1.9.0): pausa spenta di serie per la prima release ufficiale (NBM/HoldWhenDxBusy)
  bool const holdOn = m_auto && (m_ntx == 1 || m_ntx == 2) && !m_nbmMaOn
    && m_settings->value ("NBM/HoldWhenDxBusy", false).toBool ();
  if (holdOn && !wasMulti && nbm::jtdxseq::multiSlot (m_nbmDxBusy, nowMs, m_TRperiod))
    LOG_INFO ("TX: " << dx.toStdString () << " lavora a slot multipli (\"" << message.simplified ().toStdString ()
              << "\"): niente pausa per " << nbm::jtdxseq::kMultiSlotPeriods << " periodi (voce 251)");
  else if (holdOn && wasBusy && m_nbmDxBusy.dx.isEmpty ())
    LOG_INFO ("TX: " << dx.toStdString () << " ha finito con l'altra stazione o mi ha risposto: riprendo (voce 251)");
}

// IC8TEM-Claude (11/12, revisione 1.9.0): l'ultimo periodo di TX e' stato saltato dalla pausa della voce 251 (pausa
// negli ultimi due periodi e nessuna TX partita dopo): Caccia e Ricercati non lo contano come chiamata
bool MainWindow::nbmTxHeldByDxBusy (qint64 nowMs) const
{
  return m_nbmDxBusyHeldMs > 0 && m_nbmDxBusyHeldMs > m_nbmLastTxStartMs
    && nowMs - m_nbmDxBusyHeldMs < qint64 (2000.0 * (m_TRperiod > 0 ? m_TRperiod : 15.0));
}

// IC8TEM-Claude (11/12, voce 251, JTDX StrictDirectionalCQ): CQ direzionale non per me? (NBM/StrictDirectedCq, acceso)
bool MainWindow::nbmDirectedCqNotForMe (QString const& message, bool log)
{
  if (!m_settings->value ("NBM/StrictDirectedCq", true).toBool ()) return false;
  auto const w = message.simplified ().split (' ', Qt::SkipEmptyParts);
  if (w.size () < 3 || w[0] != QLatin1String ("CQ")) return false;
  auto const& cty = *m_logBook.countries ();
  auto const known = [] (AD1CCty::Continent c) {   // «UN» = non si sa: la regola non blocca
      return c == AD1CCty::Continent::UN ? QString {} : QString {AD1CCty::continent (c)};
    };
  QString const mine = known (cty.lookup (m_config.my_callsign ()).continent);
  auto const from = nbm::jtdxseq::sender (message);
  QString const his = from.isEmpty () ? QString {} : known (cty.lookup (from).continent);
  bool const skip = nbm::jtdxseq::directedCqNotForMe (message, mine, his);
  if (skip && log) LOG_INFO ("W&P: \"" << message.simplified ().toStdString () << "\" e' un CQ direzionale non per me ("
                      << mine.toStdString () << "): non rispondo (voce 251)");
  return skip;
}

void MainWindow::auto_tx_mode (bool state)
{
  if (!state) nbmRepeatReset ();   // IC8TEM-Claude (5/12 notte): le ripetizioni ripartono da capo
  if (!state) nbmWeakRr73Reset ("Abilita TX spento");   // voce 237 (revisione): Halt, stop, fine normale
  if (!state) endQsoRepeat (QsoRepeatEnd::AutoDisabled);
  setAutoTxEnabled (state, TxControlOrigin::Automatic);
}

void MainWindow::keyPressEvent (QKeyEvent * e)
{
  if(SpecOp::FOX == m_specOp) {
    switch (e->key()) {
      case Qt::Key_Return:
      case Qt::Key_Enter:
        doubleClickOnCall2(ui->decodedTextBrowser->document()->firstBlock().text(), QString {},
                           Qt::KeyboardModifier(Qt::ShiftModifier + Qt::ControlModifier + Qt::AltModifier),
                           QString {});
        return;
      case Qt::Key_Backspace:
        qDebug() << "Key Backspace";
        return;
      case Qt::Key_X:
        if(e->modifiers() & Qt::AltModifier) {
            foxTest();
            return;
          }
    }
    QMainWindow::keyPressEvent (e);
  }
  if(m_mode=="JTTY") {
    bool handled = jtty_key_struck(e, this);
    if(handled) return;
  }
  int n;
  bool bAltF1F6=m_config.alternate_bindings();
  switch(e->key())
    {
    case Qt::Key_A:
      if(m_mode=="Q65" && e->modifiers() & Qt::AltModifier) {
        m_EMECall.clear();
        qmapcom.ndecodes=0;
        displayQ65ActiveStations();
      }
    return;
  case Qt::Key_B:
    if(m_mode=="FT4" && e->modifiers() & Qt::AltModifier) {
      setBestSPArmed (!m_bestSP.armed ());
    }
  return;
    case Qt::Key_C:
    if(e->modifiers() & Qt::AltModifier) {
        cycleRespondMode();
      }
    return;
    case Qt::Key_D:
      if(m_mode != "WSPR" && e->modifiers() & Qt::ShiftModifier) {
        if(!decoderBusy ()) {
          dec_data.params.newdat=0;
          dec_data.params.nagain=0;
          decode();
          return;
        }
      }
      break;
    case Qt::Key_F1:
      if(bAltF1F6) {
        setAutoTxEnabled (true, TxControlOrigin::Local);
        on_txb6_clicked();
        return;
      } else {
        on_actionOnline_User_Guide_triggered();
        return;
      }
    case Qt::Key_F2:
      if(bAltF1F6) {
        setAutoTxEnabled (true, TxControlOrigin::Local);
        on_txb2_clicked();
        return;
      } else {
        // IC8TEM-Claude (4/12, impostazioni e decodifiche): F2 come il menu, cosi' vale lo stesso
        // rinvio a fine periodo (l'azione Impostazioni non viene mai disabilitata)
        ui->actionSettings->trigger ();
        return;
      }
    case Qt::Key_F3:
      if(bAltF1F6) {
        setAutoTxEnabled (true, TxControlOrigin::Local);
        on_txb3_clicked();
        return;
      } else {
        on_actionKeyboard_shortcuts_triggered();
        return;
      }
    case Qt::Key_F4:
      if(bAltF1F6) {
        setAutoTxEnabled (true, TxControlOrigin::Local);
        on_txb4_clicked();
        return;
      } else {
        clearDX ();
        ui->dxCallEntry->setFocus();
        return;
      }
    case Qt::Key_F5:
      if(bAltF1F6) {
        setAutoTxEnabled (true, TxControlOrigin::Local);
        on_txb5_clicked();
        return;
      } else {
        on_actionSpecial_mouse_commands_triggered();
        return;
      }
    case Qt::Key_F6:
      if(bAltF1F6) {
        cycleRespondMode();
      } else {
        if(e->modifiers() & Qt::ShiftModifier) {
          on_actionDecode_remaining_files_in_directory_triggered();
        } else {
          on_actionOpen_next_in_directory_triggered();
        }
      }
      return;
    case Qt::Key_F11:
      if((e->modifiers() & Qt::ControlModifier) and (e->modifiers() & Qt::ShiftModifier)) {
        requestBandChange (m_operatingFrequency.rx () - 1000, FrequencyRequestOrigin::User);
      } else {
        n=11;
        if(e->modifiers() & Qt::ControlModifier) n+=100;
        if(e->modifiers() & Qt::ShiftModifier) {
          int offset=60;
          if(m_mode=="FT4") offset=90;
          ui->TxFreqSpinBox->setValue(ui->TxFreqSpinBox->value()-offset);
        } else{
          bumpFqso(n);
        }
      }
      return;
    case Qt::Key_F12:
      if((e->modifiers() & Qt::ControlModifier) and (e->modifiers() & Qt::ShiftModifier)) {
        requestBandChange (m_operatingFrequency.rx () + 1000, FrequencyRequestOrigin::User);
      } else {
        n=12;
        if(e->modifiers() & Qt::ControlModifier) n+=100;
        if(e->modifiers() & Qt::ShiftModifier) {
          int offset=60;
          if(m_mode=="FT4") offset=90;
          ui->TxFreqSpinBox->setValue(ui->TxFreqSpinBox->value()+offset);
        } else {
          bumpFqso(n);
        }
      }
      return;
    case Qt::Key_Escape:
      m_nextCall="";
      on_stopTxButton_clicked();
      abortQSO();
      return;
    case Qt::Key_E:
      if((e->modifiers() & Qt::ShiftModifier) and m_specOp!=SpecOp::FOX and m_specOp!=SpecOp::HOUND) {
          ui->txFirstCheckBox->setChecked(false);
          return;
      }
      else if((e->modifiers() & Qt::ControlModifier) and m_specOp!=SpecOp::FOX and m_specOp!=SpecOp::HOUND) {
          ui->txFirstCheckBox->setChecked(true);
          return;
      }
      break;
    case Qt::Key_F:
      if(e->modifiers() & Qt::ControlModifier) {
        if(ui->tabWidget->currentIndex()==standard_messages_tab_index) {
          ui->tx5->clearEditText();
          ui->tx5->setFocus();
        }
        return;
      }
      break;
    case Qt::Key_G:
      if(e->modifiers() & Qt::AltModifier) {
        genStdMsgsForSelection (m_rpt, true);
        return;
      }
      break;
    case Qt::Key_H:
      if(e->modifiers() & Qt::AltModifier) {
        on_stopTxButton_clicked();
        return;
      }
      break;
    case Qt::Key_I:
      if(e->modifiers() & Qt::ControlModifier) {
        addCallsignToignoreList();
        return;
      }
      break;
    case Qt::Key_L:
      if(e->modifiers() & Qt::ControlModifier) {
        lookup();
        genStdMsgsForSelection(m_rpt);
        return;
      }
      break;
    case Qt::Key_O:
      if(e->modifiers() & Qt::ControlModifier) {
          on_actionOpen_triggered();
          return;
      }
      else if(e->modifiers() & Qt::AltModifier) {
        bool ok;
        auto call = QInputDialog::getText (this, tr ("Change Operator"), tr ("New operator:"),
                                           QLineEdit::Normal, m_config.opCall (), &ok);
        if (ok) {
          m_config.opCall (call);
        }
        return;
      }
      break;
  case Qt::Key_R:
    if(m_mode=="Q65" and e->modifiers() & Qt::ShiftModifier and
       e->modifiers() & Qt::ControlModifier) {
      if(m_specOp==SpecOp::Q65_PILEUP) {
        refreshPileupList();
      } else {
        displayQ65ActiveStations();
      }
      return;
    }
    if(e->modifiers() & Qt::AltModifier) {
      set_rr73_tx4 (true);
      return;
    }
    if(e->modifiers() & Qt::ControlModifier) {
      set_rr73_tx4 (false);
      return;
    }
    break;
  case Qt::Key_X:

    if(e->modifiers() & Qt::AltModifier) {
      //foxTest();
      return;
    }
    break;
  case Qt::Key_Z:
    if(e->modifiers() & Qt::AltModifier) {
      clearHungDecoderStatus("Alt+Z");
      return;
    }
    break;
  }

  QMainWindow::keyPressEvent (e);
}


void MainWindow::handleVerifyMsg(int status, QDateTime ts, QString callsign, QString code, unsigned int hz, QString const &response)
{
  (void)status;
  (void)code;
  if (response.length() > 0) {
    QString msg = FoxVerifier::formatDecodeMessage(ts, callsign, hz, response);
      if (msg.length() > 0) {
        // Hound label
        if (isHoundOperation () && msg.contains(" verified")) {
          m_houndVerified = true;
          updateHoundVerificationStyle ();
        }
        ui->decodedTextBrowser->displayDecodedText(DecodedText{msg}, m_config.my_callsign(), m_mode, m_config.DXCC(),
                                                   m_logBook, nominalRxBand (), m_config.ppfx(), false, false, 0.0, false, -99, "", true);
        write_all("Ck",msg);
      }
    }
  LOG_INFO(QString("FoxVerifier response for [%1]: - [%2]").arg(callsign).arg(response).toStdString());
}

void MainWindow::bumpFqso(int n)                                 //bumpFqso()
{
  int i;
  bool ctrl = (n>=100);
  n=n%100;
  i=ui->RxFreqSpinBox->value();
  bool bTrackTx=ui->TxFreqSpinBox->value() == i;
  if(n==11) i--;
  if(n==12) i++;
  if (ui->RxFreqSpinBox->isEnabled ()) {
    ui->RxFreqSpinBox->setValue (i);
  }
  if(ctrl and m_mode=="WSPR") {
    ui->WSPRfreqSpinBox->setValue(i);
  } else {
    if(ctrl and bTrackTx) {
      ui->TxFreqSpinBox->setValue (i);
    }
  }
}

void MainWindow::displayDialFrequency ()
{
  // IC8TEM-Claude (12/12, voce 390 A2, IC8TEM: «studia se è ancora possibile ottenere ottimizzazioni dell'uso di CPU e
  // RAM»): gira ogni secondo da guiUpdate. Foglio di stile e unpolish/polish solo quando cambiano davvero: rifatti
  // a ogni giro davano un cambio di carattere e la ridisposizione di tutta la finestra (4-9% della CPU della GUI
  // a riposo nelle misure, più la parte della ridisposizione)
  static QString const darkCombo {QStringLiteral ("QLineEdit {background-color: #31363b}")};
  if (ui->actionUse_Dark_Style->isChecked() && ui->bandComboBox->styleSheet () != darkCombo) ui->bandComboBox->setStyleSheet (darkCombo);
  auto const dial_frequency = displayedDialFrequency ();
  updateBandEditor ();

  // search working frequencies for one we are within 10kHz of (1 Mhz
  // of on VHF and up)
  bool valid {false};
  quint64 min_offset {99999999};
  for (auto const& item : *m_config.frequencies ())
    {
      // we need to do specific checks for above and below here to
      // ensure that we can use unsigned Radio::Frequency since we
      // potentially use the full 64-bit unsigned range.
      auto const& working_frequency = item.frequency_;
      auto const& offset = dial_frequency > working_frequency ?
        dial_frequency - working_frequency :
        working_frequency - dial_frequency;
      if (offset < min_offset) {
        min_offset = offset;
      }
    }
  if (min_offset < 10000u || (m_config.enable_VHF_features() && min_offset < 1000000u)) {
    valid = true;
  }

  {
    auto const oob = ui->labDialFreq->property ("OOB");
    if (!oob.isValid () || oob.toBool () != !valid) update_dynamic_property (ui->labDialFreq, "OOB", !valid);
  }
  ui->labDialFreq->setText (Radio::pretty_frequency_MHz_string (dial_frequency));
  if (m_nbmXbandOn) nbmCrossbandUpdateLabel ();   // IC8TEM-Claude (5/12, B2)
  else nbmSatBandAlias ();   // 11/12, voce 300: QO-100 anche a coppia spenta
}

void MainWindow::cancelWaitRetry(bool reply)
{
  if (reply) {
    stopWRTimer.stop();
    m_waitReplyAttempt.reset();
  } else {
    stopWCTimer.stop();
    m_waitCallAttempt.reset();
    m_waitCallTimeoutOwner = WaitCallTimeoutOwner::None;
    no_wait_and_call = false;
  }
}

void MainWindow::invalidateWaitRetries()
{
  cancelWaitRetry(true);
  cancelWaitRetry(false);
}

void MainWindow::startWaitRetry(bool reply, int milliseconds, QDateTime const& receivedPeriod,
                                bool acknowledge, WaitCallTimeoutOwner owner)
{
  cancelWaitRetry(reply);
  WaitRetryContext context {Radio::base_callsign(m_hisCall), m_mode, nominalRxBand (),
                            m_TRperiod, receivedPeriod, ++m_waitRetryGeneration, acknowledge};
  auto& timer = reply ? stopWRTimer : stopWCTimer;
  timer.disconnect(this);
  connect(&timer, &QTimer::timeout, this, [this, reply, generation = context.generation] {
    dispatchWaitRetryTimeout(reply, generation);
  });
  if (reply) {
    m_waitReplyAttempt = context;
    stopWRTimer.start(milliseconds);
  } else {
    m_waitCallAttempt = context;
    m_waitCallTimeoutOwner = owner;
    no_wait_and_call = owner == WaitCallTimeoutOwner::WaitAndCall;
    stopWCTimer.start(milliseconds);
  }
}

void MainWindow::dispatchWaitRetryTimeout(bool reply, quint64 generation)
{
  auto const& attempt = reply ? m_waitReplyAttempt : m_waitCallAttempt;
  if (!attempt || attempt->generation != generation) return;
  if (reply) stopWRTimeout();
  else stopWCTimeout();
}

void MainWindow::acknowledgeWaitReply(DecodedText const& message, QDateTime const& receivedPeriod)
{
  auto const fields = parseDecodedMessage(message.message());
  if (m_mode == "FT8" && m_specOp == SpecOp::HOUND
      && (message.mid(4, 2) == "15" || message.mid(4, 2) == "45")) return;
  if (m_mode == "MSK144" && ui->actionFull_Duplex_Mode->isChecked() && m_txing) return;
  if (!message.isStandardMessage() || message.isTX() || m_tune
      || fields.sender == "..." || fields.destination == "..."
      || Radio::base_callsign(fields.sender) != Radio::base_callsign(m_hisCall)
      || Radio::base_callsign(fields.destination) != m_baseCall) return;
  if (m_mode == "MSK144" && ui->DX_Call_Button->isChecked()) {
    if (m_waitCallTimeoutOwner == WaitCallTimeoutOwner::WaitAndCall) cancelWaitRetry(false);
    QSignalBlocker const blocker {ui->DX_Call_Button};
    ui->DX_Call_Button->setChecked(false);
    wait_and_call = false;
    no_wait_and_call = false;
    check_button_color();
  }
  auto acknowledge = [&] (bool reply, std::optional<WaitRetryContext> const& attempt) {
    if (!attempt || !attempt->acknowledgeReply || !receivedPeriod.isValid()
        || receivedPeriod < attempt->receivedPeriod
        || ((reply || m_mode != "MSK144") && receivedPeriod == attempt->receivedPeriod)) return;
    if (attempt->call != Radio::base_callsign(m_hisCall) || attempt->mode != m_mode
        || attempt->band != nominalRxBand () || attempt->period != m_TRperiod) return;
    bool const waitCall = !reply && m_waitCallTimeoutOwner == WaitCallTimeoutOwner::WaitAndCall;
    cancelWaitRetry(reply);
    if (waitCall && ui->DX_Call_Button->isChecked()) ui->DX_Call_Button->click();
  };
  acknowledge(true, m_waitReplyAttempt);
  acknowledge(false, m_waitCallAttempt);
}

void MainWindow::stopWRTimeout()
{
  auto const attempt = m_waitReplyAttempt;
  cancelWaitRetry(true);
  // IC8TEM-Claude (4/12, log 12:31 RC5F/RA1AIO): con Multi Answer acceso le prove le conta la MA; il timeout
  // delle funzioni Wait spegneva la TX dopo l'RR73 e la MA si fermava come dopo un Halt
  if (m_nbmMaOn)
    {
      LOG_INFO ("MULTI ANSWER: timeout Wait (risposta) ignorato, la TX resta accesa");
      return;
    }
  if (!attempt || attempt->call != Radio::base_callsign(m_hisCall) || attempt->mode != m_mode
      || attempt->band != nominalRxBand () || attempt->period != m_TRperiod) return;
  if (m_auto) m_nbmHuntTxBlocked = m_nbmMaHalt = true;   // IC8TEM-Claude (4/12): timeout delle funzioni Wait, la Caccia non riaccende
  auto_tx_mode(false);
}

void MainWindow::stopWCTimeout()
{
  auto const attempt = m_waitCallAttempt;
  auto const owner = m_waitCallTimeoutOwner;
  cancelWaitRetry(false);
  if (m_nbmMaOn)   // IC8TEM-Claude (4/12): come sopra, la MA ha le sue prove
    {
      LOG_INFO ("MULTI ANSWER: timeout Wait (chiamata) ignorato, la TX resta accesa");
      return;
    }
  if (!attempt || attempt->call != Radio::base_callsign(m_hisCall) || attempt->mode != m_mode
      || attempt->band != nominalRxBand () || attempt->period != m_TRperiod) return;
  if (owner == WaitCallTimeoutOwner::None) return;
  if (owner == WaitCallTimeoutOwner::WaitAndCall && ui->DX_Call_Button->isChecked())
    ui->DX_Call_Button->click();
  if (m_auto) m_nbmHuntTxBlocked = m_nbmMaHalt = true;   // IC8TEM-Claude (4/12): timeout delle funzioni Wait, la Caccia non riaccende
  auto_tx_mode(false);
}

// IC8TEM-Claude (10/12, voce 134): wsjtx_status.txt e nbmodes_status.txt (YA-ROT) nella
// cartella temporanea dell'istanza; scrittura atomica (file temporaneo e rinomina), chi legge non
// trova mai il file a meta'. Chiamata da statusChanged e a ogni cambio del locatore DX.
// Verifica 451, R5-5 (17/12): i campi HOT solo in nbmodes_status.txt, wsjtx_status.txt sempre di sei campi come WSJT-X.
void MainWindow::writeStatusFiles ()
{
  auto const lines = nbm::status_file::lines (m_operatingFrequency.rx (), m_mode, m_hisCall,
                                              ui->rptSpinBox->value (), m_mode, m_hisGrid,
                                              nbmHotStatusFields ());   // voce 403: azimut HOT;A|B;lato, solo MS e casella accesa
  auto const& text = lines.nbmodes;   // la riga completa: se non cambia, non cambia neanche quella di sei campi
  if (text == m_lastStatusFileText) return;   // niente da cambiare: non riscrive a ogni chiamata
  QString error;
  auto const wsjtxPath = m_config.temp_dir ().absoluteFilePath (nbm::status_file::wsjtxFileName ());
  if (!nbm::status_file::writeAtomic (wsjtxPath, lines.wsjtx, &error)) {
    m_lastStatusFileText.clear ();
    if (m_splash && m_splash->isVisible ()) m_splash->hide ();
    MessageBox::warning_message (this, tr ("Status File Error")
                                 , tr ("Cannot open \"%1\" for writing: %2")
                                 .arg (wsjtxPath).arg (error));
    return;
  }
  auto const nbmodesPath = m_config.temp_dir ().absoluteFilePath (nbm::status_file::nbmodesFileName ());
  if (!nbm::status_file::writeAtomic (nbmodesPath, text, &error)) {
    m_lastStatusFileText.clear ();
    LOG_WARN (QString {"File di stato: non riesco a scrivere %1: %2"}.arg (nbmodesPath).arg (error));
    return;
  }
  m_lastStatusFileText = text;
}

void MainWindow::statusChanged()
{
  if (m_modeSetupActive) return;
  auto const prior_spec_op = m_specOp;
  m_specOp=m_config.special_op_id();  // update m_specOp
  if (m_specOp != prior_spec_op) {
    m_q65PileupCopiedLastRxCall.clear();
    m_q65PileupCopiedCallers.clear();
  }
  // IC8TEM-Claude (11/12, voce 270): Q65 Pile-up scelto nelle Impostazioni con Q65 ancora bloccato: niente popup a
  // ogni aggiornamento dello stato, solo la barra di stato (il popup arriva al clic su Q65)
  if (m_specOp==SpecOp::Q65_PILEUP && m_mode != "Q65") {
    ++m_nbmExpQuiet;
    on_actionQ65_triggered();
    --m_nbmExpQuiet;
    // Revisione 11/12: Q65 rifiutato perche' bloccato (es. aggiornamento dalla 1.8.x con Q65 Pile-up salvato): si
    // spegne l'attivita' speciale come fa switch_mode. Prima restava Q65_PILEUP in FT8 (etichetta «Q65 Pileup», Tx2
    // = Tx1 con il locatore al posto del rapporto in genStdMsgs: il QSO FT8 non si chiudeva).
    if (m_mode != "Q65" && nbmExpLocked (QStringLiteral ("Q65")) && !m_automated_test && m_nbmExpBypass == 0) {
      LOG_INFO ("Q65 Pile-up nelle impostazioni ma Q65 non ancora collaudato e bloccato: attivita' speciale spenta, "
                "si resta in " << m_mode.toStdString ());
      m_config.setSpecial_None();
      m_specOp=m_config.special_op_id();
      m_q65PileupCopiedLastRxCall.clear();
      m_q65PileupCopiedCallers.clear();
      ui->tx1->setEnabled(elide_tx1_not_allowed () || m_tx1_enabled_preference);
      ui->txb1->setEnabled(true);
      ui->labDXped->setVisible(false);
    }
  }
  QTimer::singleShot (50, this, &MainWindow::refreshWaitFeatureControls);
  statusUpdate ();
  writeStatusFiles ();
  on_dxGridEntry_textChanged(m_hisGrid);
  if (m_specOp!=SpecOp::HOUND) {
    setTxButtonsEnabled(true);
    ui->houndButton->setChecked(false);
  }
  if (m_specOp==SpecOp::FOX) {
    if (m_config.superFox()) ui->comboBoxCQ->setCurrentIndex(0);    // No directional calls supported yet for SuperFox mode
  }
  if (nbmJt65Vhf () && (m_mode=="JT4" or m_mode=="Q65" or m_mode=="JT65")) {   // voce 148
    ui->actionInclude_averaging->setVisible(true);
    ui->actionAuto_Clear_Avg->setVisible(true);
  } else {
    ui->actionInclude_averaging->setVisible(false);
    ui->actionAuto_Clear_Avg->setVisible(false);
  }
  if (m_config.enable_VHF_features() && m_mode=="Q65") {
    ui->actionDisable_clicks_on_waterfall->setVisible(true);
  } else {
    ui->actionDisable_clicks_on_waterfall->setVisible(false);
  }
  if (m_mode=="JT4" or m_mode=="Q65" or m_mode=="JT65") {
    if (ui->actionInclude_averaging->isVisible() && ui->actionInclude_averaging->isChecked()) {
      setDecodeTitles(tr ("Single-Period Decodes"), tr ("Average Decodes"));
    } else {
      if (m_config.enable_VHF_features()) {
        setDecodeTitles(tr ("Band Activity"), tr ("Decodes containing My Call"));
      } else {
        setDecodeTitles(tr ("Band Activity"), tr ("Rx Frequency"));
      }
    }
  }
  if (m_mode=="Q65" && m_config.enable_VHF_features()) {
    ui->pb15A->setVisible(true);
    ui->pb15C->setVisible(true);
    ui->pb30B->setVisible(true);
    ui->pb60C->setVisible(true);
    ui->pb60D->setVisible(true);
    ui->pb60E->setVisible(true);
  } else {
    ui->pb15C->setVisible(false);
    ui->pb15A->setVisible(false);
    ui->pb30B->setVisible(false);
    ui->pb60C->setVisible(false);
    ui->pb60D->setVisible(false);
    ui->pb60E->setVisible(false);
  }
  if (SpecOp::FOX==m_specOp) {
    ui->pbFreeText->setVisible(true);
    ui->cbSendMsg->setVisible(true);
    if (ui->txb6->isEnabled ()) selectTx6Message ();
    if (m_config.superFox()) {
      ui->sbNslots->setVisible(true);
      m_operatingFrequency.requestTxPlan ({m_operatingFrequency.tx (), 0}, {}, false, false);
      if(ui->cbSendMsg->isChecked()) {
        ui->sbNslots->setValue(2);
        m_Nslots=2;
      } else {
        ui->sbNslots->setValue(5);
        m_Nslots=5;
      }
    } else {
      ui->sbNslots->setVisible(true);
      ui->sbNslots->setValue(m_Nslots0);
    }
  } else {
    ui->sbNslots->setVisible(true);
    ui->pbFreeText->setVisible(false);
    ui->cbSendMsg->setVisible(false);
    ui->sbNslots->setValue(m_Nslots0);
  }
  if (SpecOp::HOUND==m_specOp) ui->cbRxAll->setVisible(!m_config.superFox());
  if ((SpecOp::HOUND!=m_specOp && SpecOp::FOX!=m_specOp) or !m_config.superFox()) {
    m_wideGraph->setSuperFox(false);
    m_wideGraph->setSuperHound(false);
  }
  if (ui->tx1->text()=="" && !(m_mode=="FT8" && (SpecOp::HOUND==m_specOp or SpecOp::FOX==m_specOp))
      && !m_bDoubleClicked && ui->txb6->isEnabled ()) selectTx6Message ();
  if (ui->actionBand_Buttons->isChecked()) {
    ui->actionVHF_UHF_Buttons->setVisible(true);
  } else {
    ui->actionVHF_UHF_Buttons->setVisible(false);
  }
  check_button_color();
  nbmDxpedSync ();   // IC8TEM-Claude (16/12, voce 402): menu e pulsante in alto dicono che cosa e' acceso
}

bool MainWindow::eventFilter (QObject * object, QEvent * event)
{
  // IC8TEM-Claude (13/12, voce 381): display MS del secondo canale chiuso o nascosto: si salva la posizione (prima
  // NBM/PingDisplay2Geometry era letta all'apertura ma mai scritta)
  if (event->type () == QEvent::Hide && m_nbmPing2 && object == m_nbmPing2.data ())
    {
      m_settings->setValue ("NBM/PingDisplay2Geometry", m_nbmPing2->saveGeometry ());
      // IC8TEM-Claude (16/12, voce 447 A3, IC8TEM: «Sì, tutte e sei»): chiuso davvero (X della finestra o nascosto dal
      // programma; ridotto a icona e' un Hide spontaneo e li' le decodifiche dal vivo del ping continuano) libera 14 MB
      if (!event->spontaneous ()) m_nbmPing2->releasePeriods ();
    }
  // IC8TEM-Claude (11/12, voce 13): finestra a banda larga chiusa con l'audio di ricezione dal TCI: senza canali
  // larghi (ne' secondo canale) l'I/Q si chiude, prima restava aperto e canalizzato per niente (CPU dei PC vecchi).
  // Solo con l'audio TCI: con la scheda audio la nuova configurazione riavvierebbe anche la ricezione principale.
  if (event->type () == QEvent::Hide && !event->spontaneous () && m_tci_audio && object->property ("nbmWideWatch").toBool ())
    QTimer::singleShot (0, this, [this, w = QPointer<QWidget> {qobject_cast<QWidget *> (object)}] {
        if (w && !w->isVisible ()) nbmApplySdrConfig (false);
      });
  // IC8TEM-Claude (7/12, come JTDX): un clic sul riquadro «TX 00/30» / «TX 15/45» cambia Tx pari/1o
  if (event->type () == QEvent::MouseButtonRelease && object->property ("nbmTxToggle").toBool ()
      && static_cast<QMouseEvent *> (event)->button () == Qt::LeftButton)
    {
      ui->txFirstCheckBox->click ();
      LOG_INFO ("Periodo TX cambiato col clic sul riquadro: " << (ui->txFirstCheckBox->isChecked () ? "primo" : "secondo"));
      return true;
    }
  // IC8TEM-Claude (12/12, revisione di 5c18f5a00): il secondo di due clic ravvicinati arriva come MouseButtonDblClick:
  // sulle cifre conta come un altro passo (4 clic veloci = 4 kHz, non 2); fuori dalle cifre no, il dialogo e' gia' in coda
  bool const dialPress = event->type () == QEvent::MouseButtonPress
    || (event->type () == QEvent::MouseButtonDblClick && (object == ui->labDialFreq || object->property ("nbmDialFreq").toBool ())
        && nbmFreqDigitWeightAt (static_cast<QMouseEvent *> (event)->pos ().x (), object == ui->labDialFreq ? nullptr : qobject_cast<QLabel *> (object)) > 0);
  if (object == ui->labDialFreq && dialPress)
    {
      auto * me = static_cast<QMouseEvent *> (event);
      if ((me->button () == Qt::LeftButton || me->button () == Qt::RightButton) && nbmDialDigitClick (me)) return true;
    }
  // IC8TEM-Claude (12/12, IZ7NLJ): la frequenza grande della fascia (viste MSHV e compatta) come labDialFreq.
  // Prima il tipo di evento, poi la proprieta': il filtro e' su tutti i widget e property() a ogni evento costa (PC vecchi)
  if ((dialPress || event->type () == QEvent::Wheel) && object->property ("nbmDialFreq").toBool ())
    {
      if (dialPress)
        {
          auto * me = static_cast<QMouseEvent *> (event);
          if ((me->button () == Qt::LeftButton || me->button () == Qt::RightButton)
              && nbmDialDigitClick (me, qobject_cast<QLabel *> (object))) return true;
        }
      else if (event->type () == QEvent::Wheel)
        {
          wheelEvent (static_cast<QWheelEvent *> (event));
          return true;
        }
    }
  if (object == ui->txb2 && event->type () == QEvent::MouseButtonDblClick && m_nbmHuntOn && m_nbmHunt.rr73
      && !m_hisCall.isEmpty ())
    {
      // Caccia W&P+ (WSJT-Z): doppio clic su Tx2 = RR73 subito, per lo scambio senza rapporto
      // IC8TEM-Claude (11/12, voce 190, revisione): in Q65 EME RRR anche qui
      ui->tx4->setText (m_hisCall + ' ' + m_config.my_callsign () + (nbmQ65Eme () ? QStringLiteral (" RRR") : QStringLiteral (" RR73")));
      ui->txb4->click ();
      LOG_INFO ("CACCIA RR73 rapido a " << m_hisCall.toStdString ());
      return true;
    }
  if (!m_event_filter_ready)
    {
      return QObject::eventFilter (object, event);
    }

  if ((object == ui->QSO_controls_widget
       || (m_modeCheckboxRow && object == m_modeCheckboxRow->parentWidget ()))
      && (event->type () == QEvent::Resize || event->type () == QEvent::LayoutRequest))
    QTimer::singleShot (0, this, &MainWindow::updateModeControlsLayout);

  switch (event->type())
    {
    case QEvent::FocusIn:
      {
        auto const focus_reason = static_cast<QFocusEvent *> (event)->reason ();
        if (focus_reason == Qt::MouseFocusReason)
          {
            m_keyboard_focus_active = false;
          }
        else if (focus_reason == Qt::TabFocusReason
                 || focus_reason == Qt::BacktabFocusReason
                 || focus_reason == Qt::ShortcutFocusReason)
          {
            m_keyboard_focus_active = true;
          }

        auto *widget = qobject_cast<QWidget *> (object);
        auto const indicator_widgets = focusIndicatorWidgets ();
        auto const is_focus_indicator_target = std::find (indicator_widgets.cbegin (), indicator_widgets.cend (), widget)
          != indicator_widgets.cend ();
        if (is_focus_indicator_target)
          {
            if (m_keyboard_focus_active)
              {
                showMainWindowFocusIndicator (widget);
              }
            else
              {
                hideMainWindowFocusIndicators ();
              }
          }
        break;
      }

    case QEvent::FocusOut:
      if (object == ui->tabWidget->tabBar ())
        {
          m_message_selector_focus_frame->hide ();
        }
      if (m_main_window_focus_frame->widget () == object)
        {
          m_main_window_focus_frame->hide ();
          m_main_window_focus_frame->setWidget (nullptr);
        }
      break;

    case QEvent::KeyPress:
      {
        m_keyboard_focus_active = true;
        auto *widget = qobject_cast<QWidget *> (object);
        auto const indicator_widgets = focusIndicatorWidgets ();
        if (std::find (indicator_widgets.cbegin (), indicator_widgets.cend (), widget)
            != indicator_widgets.cend ())
          {
            showMainWindowFocusIndicator (widget);
          }

        auto const key_event = static_cast<QKeyEvent *> (event);
        if (jtty_key_struck (key_event, object)) return true;
        if (object == ui->Tx_Message && !key_event->isAutoRepeat ()
            && key_event->key () == Qt::Key_K
            && key_event->modifiers () == (Qt::ControlModifier | Qt::ShiftModifier))
          {
            clearJttyLiveEntry ();
            return true;
          }
        if (object == ui->Tx_Message && !key_event->isAutoRepeat ()
            && key_event->key () == Qt::Key_K
            && key_event->modifiers () == Qt::ControlModifier)
          {
            commitJttyLiveEntry ();
            return true;
          }
        // Alt+J: start/continue the live session (pairs with Alt+K to end it, Alt+H/Esc to stop immediately).
        if (object == ui->Tx_Message && !key_event->isAutoRepeat ()
            && key_event->key () == Qt::Key_J
            && key_event->modifiers () == Qt::AltModifier)
          {
            startJttyLiveStream ();
            return true;
          }
        if (object == ui->Tx_Message && !key_event->isAutoRepeat ()
            && key_event->key () == Qt::Key_K
            && key_event->modifiers () == Qt::AltModifier)
          {
            insertJttyChatSignoff ();
            return true;
          }
        if (object == ui->Tx_Message && !key_event->isAutoRepeat ()
            && key_event->key () == Qt::Key_H
            && key_event->modifiers () == Qt::ControlModifier)
          {
            insertJttyChatOpener ();
            return true;
          }
        // An undo reaching into locked text can't be fixed by guardJttyLiveEntryLock's own undo() (wrong direction), so block the shortcuts outright while anything is locked.
        if (object == ui->Tx_Message && !key_event->isAutoRepeat ()
            && m_jttyLiveEntryCommitted > 0
            && (key_event->matches (QKeySequence::Undo)
                || key_event->matches (QKeySequence::Redo)))
          {
            return true;
          }
        auto const handled = switchMainWindowTab (key_event) || switchTxNextMessage (key_event);
        tx_watchdog (false);
        if (handled) return true;
        break;
      }

    case QEvent::EnabledChange:
      {
        auto const buttons = txNextButtons ();
        if (std::find (buttons.cbegin (), buttons.cend (), qobject_cast<QRadioButton *> (object))
            != buttons.cend ())
          {
            QTimer::singleShot (0, this, &MainWindow::updateTxNextFocusPolicies);
          }
        break;
      }

    case QEvent::MouseButtonPress:
      m_keyboard_focus_active = false;
      hideMainWindowFocusIndicators ();
      // reset the Tx watchdog
      tx_watchdog (false);
      if (object == ui->txFirstCheckBox
          && static_cast<QMouseEvent *> (event)->button () == Qt::RightButton)
        {
          if (m_tx_first_mode_enabled)
            {
              // Disabling a focused widget advances focus to the next widget.
              ui->txFirstCheckBox->clearFocus ();
              m_tx_first_user_enabled = !m_tx_first_user_enabled;
              updateTxFirstEnabledState ();
            }
          return true;
        }
      break;

    case QEvent::ChildAdded:
      // ensure our child widgets get added to our event filter
      add_child_to_event_filter (static_cast<QChildEvent *> (event)->child ());
      break;

    case QEvent::ChildRemoved:
      // ensure our child widgets get d=removed from our event filter
      remove_child_from_event_filter (static_cast<QChildEvent *> (event)->child ());
      break;

    default: break;
    }
  return QObject::eventFilter(object, event);
}

void MainWindow::createStatusBar()                           //createStatusBar
{
  tx_status_label.setAlignment (Qt::AlignHCenter);
  tx_status_label.setMinimumSize (QSize  {100, 18});
  tx_status_label.setStyleSheet ("QLabel{color: #000000; background-color: #00ff00}");
  tx_status_label.setFrameStyle (QFrame::Panel | QFrame::Sunken);
  statusBar()->addWidget (&tx_status_label);
  connect (&m_config, &Configuration::tx_inhibit_status_changed,
           this, &MainWindow::handleTxInhibitStatus);

  config_label.setAlignment (Qt::AlignHCenter);
  config_label.setMinimumSize (QSize {80, 18});
  config_label.setFrameStyle (QFrame::Panel | QFrame::Sunken);
  statusBar()->addWidget (&config_label);
  config_label.hide ();         // only shown for non-default configuration

  mode_label.setAlignment (Qt::AlignHCenter);
  mode_label.setMinimumSize (QSize {80, 18});
  mode_label.setFrameStyle (QFrame::Panel | QFrame::Sunken);
  statusBar()->addWidget (&mode_label);

  ndecodes_label.setAlignment (Qt::AlignHCenter);
  ndecodes_label.setMinimumSize (QSize {30, 18});
  ndecodes_label.setFrameStyle (QFrame::Panel | QFrame::Sunken);
  statusBar()->addWidget (&ndecodes_label);

  last_tx_label.setAlignment (Qt::AlignHCenter);
  last_tx_label.setMinimumSize (QSize {150, 18});
  last_tx_label.setFrameStyle (QFrame::Panel | QFrame::Sunken);
  statusBar()->addWidget (&last_tx_label);

  band_hopping_label.setAlignment (Qt::AlignHCenter);
  band_hopping_label.setMinimumSize (QSize {80, 18});
  band_hopping_label.setFrameStyle (QFrame::Panel | QFrame::Sunken);
  statusBar ()->addWidget (&band_hopping_label);
  band_hopping_label.setVisible (m_mode == "WSPR");

  swr_label.setAlignment (Qt::AlignHCenter);
  swr_label.setMinimumSize (QSize {80, 18});
  swr_label.setFrameStyle (QFrame::Panel | QFrame::Sunken);
  statusBar ()->addPermanentWidget (&swr_label);
  swr_label.setVisible (m_config.PWR_and_SWR () && m_mode != "Echo");

  statusBar()->addPermanentWidget(&progressBar);
  progressBar.setMinimumSize (QSize {150, 18});

  statusBar ()->addPermanentWidget (&watchdog_label);
  update_watchdog_label ();
  nbmCallArmSetup ();   // voce 90: tasto destro su Abilita TX, scritta «In attesa di ...»

  statusBar ()->setAccessibleName (tr ("Application status"));
  statusBar ()->setAccessibleDescription (tr ("Current WSJT-X status messages and operating indicators."));

  tx_status_label.setAccessibleName (tr ("Transmit status"));
  config_label.setAccessibleName (tr ("Configuration"));
  mode_label.setAccessibleName (tr ("Mode"));
  ndecodes_label.setAccessibleName (tr ("Decode count"));
  last_tx_label.setAccessibleName (tr ("Last transmitted message"));
  band_hopping_label.setAccessibleName (tr ("WSPR band-hopping period"));
  swr_label.setAccessibleName (tr ("SWR status"));
  progressBar.setAccessibleName (tr ("Decode progress"));
  progressBar.setAccessibleDescription (tr ("Progress for the current decode operation."));
  watchdog_label.setAccessibleName (tr ("Transmit watchdog"));
}

void MainWindow::handleTxInhibitStatus (bool supported, bool inhibited,
                                        QString const& holder, quint32 hold_rx,
                                        quint32 release_rx, quint32 expiries,
                                        quint32 invalid)
{
  m_tx_inhibited = inhibited;

  if (!inhibited)
    {
      tx_status_label.setToolTip ({});
      tx_status_label.setAccessibleDescription ({});
    }
  else
    {
      auto const description = holder.isEmpty ()
        ? tr ("TX is inhibited by an external interlock controller.")
        : tr ("TX is inhibited by %1.").arg (holder);
      tx_status_label.setToolTip (description);
      tx_status_label.setAccessibleDescription (description);
    }

  if (inhibited) startTxAudioAfterPttDelay ();
  if (m_messageClient)
    {
      m_messageClient->inhibit_status (supported, inhibited, holder, hold_rx,
                                       release_rx, expiries, invalid);
    }
}

void MainWindow::startTxAudioAfterPttDelay ()
{
  // NBMODES: col PTT gia' alzato l'audio non aspetta la conferma del modo (IC-7300: 1,5 s di
  // ritardo nella rc4d); si ferma solo se il controllo del modo e' stato ceduto
  bool const modeOk = m_config.radio_mode_ready () || (g_iptt == 1 && !m_config.radio_mode_yielded ());
  if (!m_tx_when_ready || !g_iptt || !modeOk)
    {
      if (m_tx_when_ready && g_iptt)
        LOG_INFO ("TX: PTT confermato ma audio in attesa: radio non pronta");
      return;
    }

  auto delay_ms = static_cast<int> (1000 * m_config.txDelay ());
  if (m_mode == "FT4") delay_ms = 20;
  ptt1Timer.start (delay_ms);
  m_tx_when_ready = false;
}

void MainWindow::handleRadioModeControl (bool yielded, bool ready)
{
  LOG_INFO ("Controllo del modo della radio: " << (yielded ? "ceduto (il modo della radio non e' quello impostato)" : "gestito")
            << ", pronto " << ready);
  if (yielded)
    {
      m_jttyLiveEntryArmed = false;
      m_jttyAutoAdvanceIdleTimer.stop ();
      requestTxStop (TxEvidence::TxStopReason::Error);
    }
  else if (ready && (m_auto || m_tune || m_jttyTxLifecycle.active ()))
    {
      setXIT (ui->TxFreqSpinBox->value ());
      if (m_tune && m_tci_tx_audio) m_config.transceiver_tune (true);
      startTxAudioAfterPttDelay ();
    }
  if (ready) startPendingRigTune ();
  updateRadioModeStatus ();
}

void MainWindow::cancelRigTune ()
{
  bool const active = rigTuneTimer.isActive ();
  bool const pending = m_pendingRigTune;
  m_pendingRigTune = false;
  rigTuneTimer.stop ();
  if (active) m_config.transceiver_tune (false);
  if (active || pending)
    {
      ui->tuneButton->setChecked (false);
      ui->tuneButton->setText (tr ("Tune"));
    }
}

void MainWindow::startPendingRigTune ()
{
  if (!m_pendingRigTune || !m_config.radio_mode_ready ()) return;
  int const second = QDateTime::currentDateTimeUtc ().time ().second ();
  bool const fox_receiving = m_specOp == SpecOp::HOUND && m_config.superFox ()
    && (second < 15 || (second >= 30 && second < 45));
  if (m_closing || blocked || m_tx_inhibited || fox_receiving
      || !rigFrequencyChangeDecision (RigFrequencyChangePolicy::ChangeKind::NominalQsy).allowed)
    {
      cancelRigTune ();
      return;
    }
  // IC8TEM-Claude (11/12, revisione voce 212): l'accordatore interno della radio trasmette (portante): non parte se
  // un'altra istanza del gruppo di blocco sta trasmettendo
  if (!nbmTxLockOk ())
    {
      cancelRigTune ();
      return;
    }
  m_pendingRigTune = false;
  m_config.transceiver_tune (false);
  QScopedValueRollback<bool> blockTuneSlot {blocked, true};
  m_config.transceiver_tune (true);
  ui->tuneButton->setChecked (true);
  ui->tuneButton->setText (tr ("Tuning"));
  rigTuneTimer.start (6000);
}

void MainWindow::updateRadioModeStatus ()
{
  bool const blocked = m_config.radio_mode_yielded () || !m_config.radio_mode_ready ();
  bool const visible = blocked && !m_transmitting && !m_tx_watchdog
    && !m_generated_message_error && !m_tx_inhibited && !m_diskData;
  if (visible)
    {
      auto const details = m_config.radio_mode_yielded ()
        ? tr ("The radio mode changed or could not be applied. Enable Tx or Tune to resume "
              "digital operation at the current dial frequency.")
        : tr ("Waiting for the radio to apply the configured digital mode.");
      set_style_sheet_if_changed (tx_status_label,
        "QLabel{color: #000000; background-color: #ffff00}");
      tx_status_label.setText (m_config.radio_mode_yielded ()
        ? tr ("Radio mode not ready; Enable Tx is off") : tr ("Preparing radio mode"));
      tx_status_label.setToolTip (details);
      tx_status_label.setAccessibleDescription (details);
    }
  else if (m_radioModeStatusVisible && !m_tx_watchdog && !m_generated_message_error
           && !m_tx_inhibited)
    {
      tx_status_label.setToolTip ({});
      tx_status_label.setAccessibleDescription ({});
      if (!m_transmitting && !m_diskData)
        {
          set_style_sheet_if_changed (tx_status_label, {});
          tx_status_label.setText (m_monitoring ? tr ("Receiving") : QString {});
        }
    }
  m_radioModeStatusVisible = visible;
}

void MainWindow::show_generated_message_error ()
{
  m_generated_message_error = true;
  if (!m_tx_watchdog) update_generated_message_error ();
}

void MainWindow::clear_generated_message_error ()
{
  if (!m_generated_message_error) return;

  m_generated_message_error = false;
  tx_status_label.setToolTip (QString {});
  tx_status_label.setAccessibleDescription (QString {});
  if (!m_transmitting && !m_tx_watchdog) {
    tx_status_label.setStyleSheet ("");
    tx_status_label.setText ("");
  }
}

void MainWindow::update_generated_message_error ()
{
  auto const details = tr ("The selected transmit message cannot be encoded. "
                           "Enable Tx has been turned off. Edit the selected "
                           "message or check station settings before trying again.");
  tx_status_label.setStyleSheet (
    "QLabel{color: #000000; background-color: #ffff00}");
  tx_status_label.setText (tr ("Tx message cannot be encoded; Enable Tx is off"));
  tx_status_label.setToolTip (details);
  tx_status_label.setAccessibleDescription (details);
}

void MainWindow::setup_status_bar (bool vhf)
{
  auto submode = current_submode ();
  if ((vhf || m_mode == "Q65") && submode != QChar::Null) {
    QString t{m_mode + " " + submode};
    if(m_mode=="Q65") t=m_mode + "-" + QString::number(m_TRperiod) + submode;
    mode_label.setText (t);
  } else {
    mode_label.setText (m_mode);
  } 
  if ("JT9" == m_mode) {
    mode_label.setStyleSheet ("QLabel{color: #000000; background-color: #ff6ec7}");
  } else if ("JT4" == m_mode) {
    mode_label.setStyleSheet ("QLabel{color: #000000; background-color: #cc99ff}");
  } else if ("Echo" == m_mode) {
    mode_label.setStyleSheet ("QLabel{color: #000000; background-color: #66ffff}");
  } else if ("JT65" == m_mode) {
    mode_label.setStyleSheet ("QLabel{color: #000000; background-color: #66ff66}");
  } else if ("Q65" == m_mode) {
    mode_label.setStyleSheet ("QLabel{color: #000000; background-color: #99ff33}");
  } else if ("JTTY" == m_mode) {
    mode_label.setStyleSheet ("QLabel{color: #000000; background-color: #9999ff}");
  } else if ("MSK144" == m_mode) {
    mode_label.setStyleSheet ("QLabel{color: #000000; background-color: #ff6666}");
  } else if ("FT4" == m_mode) {
    mode_label.setStyleSheet ("QLabel{color: #000000; background-color: #ff0099}");
  } else if ("FT8" == m_mode) {
    mode_label.setStyleSheet ("QLabel{color: #000000; background-color: #ff6699}");
  } else if ("FST4" == m_mode) {
    mode_label.setStyleSheet ("QLabel{color: #000000; background-color: #99ff66}");
  } else if ("FST4W" == m_mode) {
    mode_label.setStyleSheet ("QLabel{color: #000000; background-color: #6699ff}");
  } else if ("FreqCal" == m_mode) {
    mode_label.setStyleSheet ("QLabel{color: #000000; background-color: #ff9933}");
  }
  keep_last_tx_label = true;
  last_tx_label.setText (QString {});
  if (m_mode == "WSPR") {
    mode_label.setStyleSheet ("QLabel{color: #000000; background-color: #ff66ff}");
  }
  band_hopping_label.setVisible (m_mode == "WSPR");
  updateRigMeters (m_rigState);
}


void MainWindow::paintEvent (QPaintEvent * event)
{
  MultiGeometryWidget::paintEvent (event);
  if (!m_startup_paint_reported)
    {
      m_startup_paint_reported = true;
      PerformanceTrace::finish_run (m_startup_trace_run, "ui.first_paint");
    }
}

// IC8TEM-Claude (16/12, voce 413, IZ0BTV): la radio serve anche altri programmi attraverso NBMODES
bool MainWindow::nbmRadioSharedWithOthers () const
{
  return (m_nbmRigctl && m_nbmRigctl->running ()) || (m_nbmTciServer && m_nbmTciServer->running ());
}

// IC8TEM-Claude (16/12, voce 413, IZ0BTV: «può accendere/spegnere la radio da remoto come jtdx?»; IC8TEM: «Sì,
// anche il menu»): Strumenti › Accensione della radio. Accendi riapre il CAT chiedendo l'accensione; Spegni chiede
// conferma, poi spegne con le stesse regole della chiusura (mai in TX o con la TX abilitata, mai con la radio
// condivisa, solo Hamlib e CAT nativo su seriale/USB) e chiude il CAT.
void MainWindow::nbmRigPowerSetup ()
{
  auto * menu = new QMenu {tr ("Radio power"), this};
  menu->setObjectName (QStringLiteral ("nbmMenuRigPower"));
  menu->setToolTipsVisible (true);
  auto * on = menu->addAction (tr ("Switch on the radio"));
  on->setObjectName (QStringLiteral ("nbmActRigPowerOn"));
  on->setToolTip (tr ("Reconnects the CAT and asks the radio to switch on (Hamlib, native Kenwood/Yaesu CAT, TCI). "
                      "Many radios lose the USB port when switched off: then it cannot work."));
  auto * off = menu->addAction (tr ("Switch off the radio…"));
  off->setObjectName (QStringLiteral ("nbmActRigPowerOff"));
  off->setToolTip (tr ("Switches off the radio via CAT and closes the CAT. Never during TX or with TX enabled, "
                       "never while NBMODES shares the radio. Hamlib and native CAT on a serial or USB port."));
  connect (menu, &QMenu::aboutToShow, this, [this, on, off] {
      on->setEnabled (m_config.rig_power_on_available () && !m_config.is_transceiver_online ());
      off->setEnabled (m_config.rig_power_off_available () && m_config.is_transceiver_online ());
    });
  connect (on, &QAction::triggered, this, [this] {
      if (!m_config.rig_power_on_available ())
        {
          MessageBox::information_message (this, tr ("This CAT connection cannot switch on the radio from NBMODES."));
          return;
        }
      // mai a CAT aperto (riavvierebbe il CAT in mezzo a una TX) ne' con la radio condivisa
      if (m_config.is_transceiver_online () || m_transmitting || m_tune || g_iptt == 1 || nbmRadioSharedWithOthers ())
        {
          MessageBox::information_message (this, tr ("The radio is already connected, transmitting or shared with other programs."));
          return;
        }
      if (!m_config.transceiver_power_on_now ())
        {
          showStatusMessage (tr ("The CAT could not be reopened"));
          return;
        }
      showStatusMessage (tr ("Switching on the radio: the CAT reconnects…"));
      m_frequencyRetryRequested = m_operatingFrequency.recoveryRequired ();
      rigOpen ();
    });
  connect (off, &QAction::triggered, this, [this] {
      if (MessageBox::Yes != MessageBox::query_message (this, tr ("Switch off the radio now?"),
            tr ("The CAT will be closed. To use the radio again: Tools › Radio power › Switch on the radio, "
                "or switch it on by hand and press OK in the Settings or the frequency button."),
            {}, MessageBox::Yes | MessageBox::No, MessageBox::No))
        return;
      bool const tx_busy = m_transmitting || m_tune || g_iptt == 1 || m_auto;
      auto const reason = m_config.transceiver_power_off_now (tx_busy, nbmRadioSharedWithOthers ());
      if (reason.isEmpty ())
        {
          showStatusMessage (tr ("Switch-off command sent to the radio, CAT closed"));
          // il pulsante della frequenza riapre il CAT (vedi transceiver_allow_reopen)
          update_dynamic_property (ui->readFreq, "state", "error");
          ui->readFreq->setEnabled (true);
        }
      else
        MessageBox::information_message (this, tr ("The radio was not switched off"), reason);
    });
  ui->menuTools->addMenu (menu);
}

void MainWindow::closeEvent(QCloseEvent * e)
{
  // NBMODES-IC8TEM: popup di chiusura come in YAEC e YA-NEC, solo per le chiusure chieste dall'utente.
  if (!m_closing && !m_nbmExitConfirmed && m_valid && isVisible () && nbm::interactiveSession ())
    {
      // IC8TEM-Claude (8/12, IC8TEM: «se è attiva la ft8 activity del mercoledì: nel popup di chiusura del programma chiedi
      // anche: vuoi l'estratto adif del log da inviare? così gli chiedi dove salvarlo e lo apri»)
      bool const act = m_nbmActActive || (m_nbmFt8Activity && m_nbmFt8Activity->isChecked ());
      bool wantExtract = false;
      if (!nbm::confirmExit (this, act ? tr ("Do you want the ADIF extract of the log to send (FT8 Activity)?") : QString {},
                             &wantExtract)) { e->ignore (); return; }
      m_nbmExitConfirmed = true;
      m_nbmUserExit = true;   // voce 413: solo questa uscita puo' spegnere la radio
      if (wantExtract) nbmActivityExportExtract ();
    }
  // IC8TEM-Claude (16/12, voce 413): lo stato della TX si prende prima di fermare Tune e taratura ALC: chi
  // chiude mentre trasmette o con la TX abilitata non spegne la radio
  bool const nbmTxBusyAtClose = m_transmitting || m_tune || g_iptt == 1 || m_auto;
  cancelRigTune ();
  if (jttyDrainInProgress()) { closeAfterJttyDrain(); e->ignore(); return; }
  if (m_closing) { e->accept(); return; }
  m_closing = true;
  // IC8TEM-Claude (17/12, voce 487): la chiusura confermata non e' un blocco (aspetta la radio fino a 10 s, voce 479)
  nbm::guiwatch::disarm ();
  m_decoderBackend->prepareForClose ();
  drainJttyReceive();
  auto const active_run = PerformanceTrace::current_run ();
  if (active_run == m_startup_trace_run)
    {
      auto const shutdown_run = PerformanceTrace::begin_run ("shutdown", "application_exit");
      PerformanceTrace::milestone (shutdown_run, "shutdown.requested");
    }
  PerformanceTrace::Phase close {"window.close"};
  cancelPendingFt8Decode ("application closing");
  m_closing = true;
  m_valid = false;              // suppresses subprocess errors
  nbmAlcCalAbortNow ();   // IC8TEM-Claude (11/12, revisione 1.9.0): taratura ALC in corso, Vol TX e Tune di prima
  {
    PerformanceTrace::Phase rig_shutdown {"rig.shutdown_request"};
    // voce 413 (IZ0BTV): «Spegni la radio alla chiusura» solo qui e solo per l'uscita confermata dall'utente nel
    // popup: mai per il cambio di configurazione, il riavvio dopo l'aggiornamento, il decodificatore guasto o la
    // chiusura via UDP; mai se NBMODES fa da server Rigctl o TCI per altri programmi
    bool const nbmUserExit = m_nbmUserExit && !(m_multi_settings && m_multi_settings->restarting ());
    if (nbmUserExit)
      m_config.transceiver_power_off_and_offline (nbmTxBusyAtClose, nbmRadioSharedWithOthers ());
    else
      m_config.transceiver_offline ();
  }
  {
    PerformanceTrace::Phase settings_write {"mainwindow.settings_write"};
    writeSettings ();
  }
  // IC8TEM-Claude (17/12, voce 487): le fasi della chiusura nel registro (PERF shutdown), per vedere chi la ferma
  {
    PerformanceTrace::Phase station_reference {"mainwindow.station_reference"};
    nbmStationReferenceAtClose ();   // IC8TEM-Claude (10/12, voce 211): prima chiusura regolare, impronta di riferimento
  }
  {
    PerformanceTrace::Phase nets_save {"mainwindow.nets_save"};
    nbmNetsSave ();   // IC8TEM-Claude (11/12, voce 11): quello che le reti hanno imparato
  }
  // NBMODES-IC8TEM: i locatori trovati su G7VRD entrano in CALL3.TXT anche alla chiusura
  // IC8TEM-Claude (17/12, voce 487): in sottofondo (flushAtClose): la riscrittura di CALL3.TXT teneva ferma la
  // chiusura 3,4-5,1 s nel registro di IC8TEM del 17/12 (06:44:35.98 -> 06:44:41.09)
  // IC8TEM-Claude (18/12, voce 486, revisione): anche con un salvataggio orario in corso (flushAtClose lo aspetta nel
  // suo thread): col salvataggio ogni ora saltare la chiusura perdeva fino a un'ora di locatori imparati
  // IC8TEM-Claude (18/12, voce 486, sessione generale: «se alla chiusura è in corso lo scaricamento quotidiano di CALL3,
  // flushAtClose non deve saltare»): gli scaricamenti si fermano (CALL3.TXT non e' ancora toccato); se la riscrittura e'
  // gia' partita, il thread di chiusura la aspetta (entro i 30 s di main.cpp, voce 487) e scrive il suo lotto subito dopo
  if (m_nbmG7)
    {
      PerformanceTrace::Phase g7_flush {"g7.flush_at_close"};
      QFuture<void> update;
      if (m_nbmCall3 && m_nbmCall3->busy ())
        {
          m_nbmCall3->stopDownloads ();
          update = m_nbmCall3->writeFuture ();
          LOG_INFO ("CALL3.TXT: aggiornamento quotidiano in corso alla chiusura, "
                    << (update.isRunning () ? "si aspetta la riscrittura e poi si scrivono i locatori imparati"
                                            : "scaricamenti fermati, si scrivono i locatori imparati"));
        }
      m_nbmG7->flushAtClose (update);
    }
  nbm::knownGridLookup () = {};   // la finestra si chiude: niente piu' ricerche dei locatori
  if(m_astroWidget) m_astroWidget.reset ();
  if(m_QSYMessageCreatorWidget) {
    QCloseEvent closeEvent;
    QApplication::sendEvent(m_QSYMessageCreatorWidget.data(), &closeEvent);
    m_QSYMessageCreatorWidget.reset ();
  }
  if(m_QSYMessageWidget) {
    QCloseEvent closeEvent;
    QApplication::sendEvent(m_QSYMessageWidget.data(), &closeEvent);
    m_QSYMessageWidget.reset ();
  }
  if(m_qsymonitorWidget) {
    QCloseEvent closeEvent;
    QApplication::sendEvent(m_qsymonitorWidget.data(), &closeEvent);
    m_qsymonitorWidget.reset ();
  }
  m_guiTimer.stop ();
  nbmTxLockShutdown ();   // IC8TEM-Claude (10/12, voce 212): il gruppo di blocco non resta preso
  m_prefixes.reset ();
  m_shortcuts.reset ();
  m_mouseCmnds.reset ();
  m_colorHighlighting.reset ();
  if(m_mode!="MSK144" and m_mode!="FT8" and m_mode!="JTTY") killWaveFile();
  float sw=0.0;
  int nw=400;
  int nh=100;
  int irow=-99;
  plotsave_(&sw,&nw,&nh,&irow);
  {
    PerformanceTrace::Phase decoder_shutdown {"decoder.shutdown"};
    m_decoderBackend->shutdownAtClose ();
  }
  Q_EMIT finished ();
  QMainWindow::closeEvent (e);
  close.finish ();
}



void MainWindow::on_actionRelease_Notes_triggered ()
{
  QDesktopServices::openUrl (QUrl {"https://wsjtx.github.io/wsjtx/Release_Notes.txt"});
}

void MainWindow::on_actionFT8_DXpedition_Mode_User_Guide_triggered()
{
  QDesktopServices::openUrl (QUrl {"https://wsjt.sourceforge.io/FT8_DXpedition_Mode.pdf"});
}

void MainWindow::on_actionSuperFox_User_Guide_triggered()
{
  QDesktopServices::openUrl (QUrl {"https://wsjt.sourceforge.io/SuperFox_User_Guide.pdf"});
}

void MainWindow::on_actionQSG_FST4_triggered()
{
  QDesktopServices::openUrl (QUrl {"https://wsjt.sourceforge.io/FST4_Quick_Start.pdf"});
}

void MainWindow::on_actionQSG_Q65_triggered()
{
  QDesktopServices::openUrl (QUrl {"https://wsjt.sourceforge.io/Q65_Quick_Start.pdf"});
}

void MainWindow::on_actionQSG_X250_M3_triggered()
{
  QDesktopServices::openUrl (QUrl {"https://wsjt.sourceforge.io/WSJTX_2.5.0_MAP65_3.0_Quick_Start.pdf"});
}

void MainWindow::on_actionQuick_Start_Guide_to_WSJT_X_2_7_and_QMAP_triggered()
{
  QDesktopServices::openUrl (QUrl {"https://wsjt.sourceforge.io/Quick_Start_WSJT-X_2.7_QMAP.pdf"});
}

void MainWindow::on_actionOnline_User_Guide_triggered()      //Display manual
{
  QDesktopServices::openUrl (QUrl {"https://wsjtx.github.io/wsjtx/guide-full.html"});

}



//Display local copy of manual
void MainWindow::on_actionLocal_User_Guide_triggered()
{
#if defined (CMAKE_BUILD)
  m_manual.display_html_file (m_config.doc_dir (), PROJECT_MANUAL);
#endif
}

void MainWindow::on_actionWide_Waterfall_triggered()      //Display Waterfalls
{
  m_wideGraph->showNormal();
}

void MainWindow::on_actionEcho_Graph_triggered()
{
  m_echoGraph->showNormal();
}

void MainWindow::on_actionFast_Graph_triggered()
{
  // #11: la vecchia FastGraph di WSJT-X non si apre piu'; apro il display MS ideato per NBMODES
  nbmShowMsDisplaySoon ();
}

void MainWindow::on_actionSolve_FreqCal_triggered()
{
  auto data_dir {QDir::toNativeSeparators(m_config.writeable_data_dir().absolutePath()).toLocal8Bit ()};
  int iz,irc;
  double a,b,rms,sigmaa,sigmab;
  calibrate_(data_dir.constData(), &iz, &a, &b, &rms, &sigmaa, &sigmab, &irc, (FCL)data_dir.size());
  QString t2;
  if(irc==-1) t2="Cannot open " + data_dir + "/fmt.all";
  if(irc==-2) t2="Cannot open " + data_dir + "/fcal2.out";
  if(irc==-3) t2="Insufficient data in fmt.all";
  if(irc==-4) t2 = tr ("Invalid data in fmt.all at line %1").arg (iz);
  if(irc>0 or rms>1.0) t2="Check fmt.all for possible bad data.";
  if (irc < 0 || irc > 0 || rms > 1.) {
    MessageBox::warning_message (this, "Calibration Error", t2);
  }
  else if (MessageBox::Apply == MessageBox::query_message (this
                                                           , tr ("Good Calibration Solution")
                                                           , tr ("<pre>"
                                                                 "%1%L2 ±%L3 ppm\n"
                                                                 "%4%L5 ±%L6 Hz\n\n"
                                                                 "%7%L8\n"
                                                                 "%9%L10 Hz"
                                                                 "</pre>")
                                                           .arg ("Slope: ", 12).arg (b, 0, 'f', 3).arg (sigmab, 0, 'f', 3)
                                                           .arg ("Intercept: ", 12).arg (a, 0, 'f', 2).arg (sigmaa, 0, 'f', 2)
                                                           .arg ("N: ", 12).arg (iz)
                                                           .arg ("StdDev: ", 12).arg (rms, 0, 'f', 2)
                                                           , QString {}
                                                           , MessageBox::Cancel | MessageBox::Apply)) {
    m_config.set_calibration (Configuration::CalibrationParams {a, b});
    if (MessageBox::Yes == MessageBox::query_message (this
                                                      , tr ("Delete Calibration Measurements")
                                                      , tr ("The \"fmt.all\" file will be renamed as \"fmt.bak\""))) {
      // rename fmt.all as we have consumed the resulting calibration
      // solution
      auto const& backup_file_name = m_config.writeable_data_dir ().absoluteFilePath ("fmt.bak");
      QFile::remove (backup_file_name);
      QFile::rename (m_config.writeable_data_dir ().absoluteFilePath ("fmt.all"), backup_file_name);
    }
  }
}

void MainWindow::on_actionCopyright_Notice_triggered()
{
  MessageBox::warning_message (this, copyright_notice_text ());
}

void MainWindow::on_actionTrademark_Policy_triggered()
{
  QDesktopServices::openUrl (QUrl {"https://wsjtx.github.io/wsjtx/trademark.html"});
}

// Implement the MultiGeometryWidget::change_layout() operation.
void MainWindow::change_layout (std::size_t n)
{
  switch (n)
    {
    case 1:                     // SWL view
      ui->menuBar->show ();
      ui->lower_panel_widget->hide ();
      trim_view (false);        // ensure we can switch back
      break;

    case 2:                     // hide menus view
      ui->menuBar->hide ();
      ui->lower_panel_widget->show ();
      trim_view (true);
      break;

    default:                    // normal view
      ui->menuBar->setVisible (ui->cbMenus->isChecked ());
      ui->lower_panel_widget->show ();
      trim_view (!ui->cbMenus->isChecked ());
      break;
    }
  nbmSyncLowerPanel ();   // NBMODES-IC8TEM: la scheda del bozzetto segue la vista (SWL la nasconde)
  cancelBestSPForCQSelection ();
}

void MainWindow::cycleRespondMode()
{
  ui->respondComboBox->setCurrentIndex (
    next_cyclic_index (ui->respondComboBox->currentIndex (), ui->respondComboBox->count ()));
}

QString MainWindow::selectedTxMessage() const
{
  switch (m_ntx) {
  case 1: return ui->tx1->text();
  case 2: return ui->tx2->text();
  case 3: return ui->tx3->text();
  case 4: return ui->tx4->text();
  case 5: return ui->tx5->currentText();
  case 6: return ui->tx6->text();
  default: return {};
  }
}

AutoRespondPolicy MainWindow::autoRespondPolicy() const
{
  bool ok;
  auto const value = ui->respondComboBox->currentData ().toInt (&ok);
  if (!ok) return AutoRespondPolicy::None;

  switch (static_cast<AutoRespondPolicy> (value))
    {
    case AutoRespondPolicy::None:
    case AutoRespondPolicy::First:
    case AutoRespondPolicy::MaxDistance:
    case AutoRespondPolicy::MaxSignal:
    case AutoRespondPolicy::MinSignal:
    case AutoRespondPolicy::NewDxccThenDistance:
      return static_cast<AutoRespondPolicy> (value);
    }
  return AutoRespondPolicy::None;
}

bool MainWindow::pendingCqAutoRespondIntent() const
{
  return m_auto
    && !m_diskData
    && !m_tune
    && SpecOp::FOX != m_specOp
    && SpecOp::HOUND != m_specOp
    && CALLING == m_QSOProgress
    && nbm::shown (ui->cbAutoSeq)
    && ui->cbAutoSeq->isEnabled()
    && ui->cbAutoSeq->isChecked()
    && nbm::wp::respondAvailable (ui->respondComboBox, ui->actionSWL_Mode->isChecked ())
    && AutoRespondPolicy::None != autoRespondPolicy()
    && selectedTxMessage().contains(cq_or_qrz_message_regexp);
}

void MainWindow::on_actionSWL_Mode_triggered (bool checked)
{
  select_geometry (checked ? 1 : ui->cbMenus->isChecked () ? 0 : 2);
}

// IC8TEM-Claude (17/12, voce 460, verifica 451 R3-9, IC8TEM: «Filtrare davvero»): nella vista SWL la casella «Solo CQ/73»
// sta nella scheda nascosta e nbm::shown la dava spenta, mentre il pulsante CQ/73 del blocco Ascolto restava acceso
bool MainWindow::nbmCqOnlyFilters () const
{
  // !isHidden: la casella stessa la nasconde solo il modo (anche JT9/JT65 con le funzioni VHF), la vista SWL nasconde la scheda
  return nbm::listen::cqOnlyFilters (ui->cbCQonly->isChecked (), nbm::shown (ui->cbCQonly),
                                     ui->actionSWL_Mode->isChecked () && !ui->cbCQonly->isHidden (), m_mode);
}

void MainWindow::trim_view (bool checked)
{
  auto const spacing = checked ? 1 : 6;
  std::array<QLayout *, 19> const compactLayouts {{
    ui->gridLayout_5,
    ui->horizontalLayout_2,
    ui->horizontalLayout_5,
    ui->horizontalLayout_6,
    ui->horizontalLayout_7,
    ui->horizontalLayout_8,
    ui->horizontalLayout_9,
    ui->horizontalLayout_10,
    ui->horizontalLayout_11,
    ui->horizontalLayout_12,
    ui->horizontalLayout_13,
    ui->horizontalLayout_14,
    ui->rh_decodes_widget->layout (),
    ui->verticalLayout_2,
    ui->verticalLayout_3,
    ui->verticalLayout_5,
    ui->verticalLayout_7,
    ui->verticalLayout_8,
    ui->tab->layout ()
  }};
  for (auto * layout : compactLayouts) layout->setSpacing (spacing);
  ui->horizontalLayout_5->setSpacing (qMax (spacing, 4));
  if (!checked) ui->horizontalLayout_2->setSpacing (2);

  if (checked) {
      statusBar ()->removeWidget (&auto_tx_label);
  } else {
      statusBar ()->addWidget(&auto_tx_label);
  }
  if (m_mode != "FreqCal" && m_mode != "WSPR" && m_mode != "FST4W") {
    ui->lh_decodes_title_label->setVisible(!checked);
    ui->rh_decodes_title_label->setVisible(!checked);
  }
  ui->lh_decodes_headings_label->setVisible(!checked);
  ui->rh_decodes_headings_label->setVisible(!checked);
}

void MainWindow::on_actionAstronomical_data_toggled (bool checked)
{
  if (checked)
    {
      m_astroWidget.reset (new Astro {m_settings, &m_config});

      // hook up termination signal
      connect (this, &MainWindow::finished, m_astroWidget.data (), &Astro::close);
      connect (m_astroWidget.data (), &Astro::tracking_update, [this] {
          nbmSetDesiredCorrection (0, 0);
          reapplyCurrentRigFrequencyCorrection ();
          setXIT (ui->TxFreqSpinBox->value ());
          displayDialFrequency ();
        });
      connect (m_astroWidget.data (), &Astro::skedFreq, this, &MainWindow::skedFreq);

      m_astroWidget->showNormal();
      m_astroWidget->raise ();
      m_astroWidget->activateWindow ();
      m_astroWidget->nominal_frequency (m_operatingFrequency.rx (), m_operatingFrequency.tx ());
      if (!programStart) m_astroWidget->setSkedFreq(m_skedFreq);
  } else
    {
      m_astroWidget.reset ();
    }
}

void MainWindow::skedFreq(double freqMHz)
{
  Frequency f=qRound64(1000000.0*freqMHz);
  if (requestBandChange (f, FrequencyRequestOrigin::User))
    {
      m_skedFreq=freqMHz;
    }
  else if (m_astroWidget)
    {
      m_astroWidget->setSkedFreq (m_skedFreq);
    }
}

void MainWindow::on_actionQSYMessage_Creator_triggered()
{
  if (!m_QSYMessageCreatorWidget) {
    m_QSYMessageCreatorWidget.reset (new QSYMessageCreator {m_settings, &m_config});
    // hook up termination signal
    connect (this, &MainWindow::finished, m_QSYMessageCreatorWidget.data (), &QSYMessageCreator::close);
    //connect to signal from QSYMessageCreator
    connect (m_QSYMessageCreatorWidget.data (), &QSYMessageCreator::sendMessage, this, &MainWindow::update_tx5);
    connect (m_QSYMessageCreatorWidget.data (), &QSYMessageCreator::sendQSYMessageCreatorStatus, this, &MainWindow::setQSYMessageCreatorStatus);
  }
  m_QSYMessageCreatorValue = true;
//  m_QSYMessageCreatorWidget->setWindowFlags(m_QSYMessageCreatorWidget->windowFlags() | Qt::WindowStaysOnTopHint);
  m_QSYMessageCreatorWidget->showNormal();
  m_QSYMessageCreatorWidget->raise();
  m_QSYMessageCreatorWidget->activateWindow();
  m_QSYMessageCreatorWidget->getDxBase(QString(Radio::base_callsign(ui->dxCallEntry->text())));
  ui->actionEnable_QSY_Popups->setChecked(true);
}

void MainWindow::on_actionQSY_Monitor_triggered()
{
  if (!m_qsymonitorWidget) {
    m_qsymonitorWidget.reset (new QSYMonitor {m_settings, m_config.decoded_text_font (), &m_config});
    // hook up termination signal
    connect (this, &MainWindow::finished, m_qsymonitorWidget.data (), &QSYMonitor::close);
  }
  m_qsymonitorValue = true;
  m_qsymonitorWidget->showNormal();
  m_qsymonitorWidget->raise();
  m_qsymonitorWidget->activateWindow();
}

void MainWindow::on_fox_log_action_triggered()
{
  if (!m_foxLogWindow)
    {
      m_foxLogWindow.reset (new FoxLogWindow {m_settings, &m_config, m_logBook.fox_log ()});

      // Connect signals from fox log window
      connect (this, &MainWindow::finished, m_foxLogWindow.data (), &FoxLogWindow::close);
      connect (m_foxLogWindow.data (), &FoxLogWindow::reset_log_model, [this] () {
          m_logBook.fox_log ()->reset ();
        });
    }
  m_foxLogWindow->showNormal ();
  m_foxLogWindow->raise ();
  m_foxLogWindow->activateWindow ();
}

void MainWindow::on_contest_log_action_triggered()
{
  if (!m_contestLogWindow)
    {
      m_contestLogWindow.reset (new CabrilloLogWindow {m_settings, &m_config, m_logBook.contest_log ()->model ()});

      // Connect signals from contest log window
      connect (this, &MainWindow::finished, m_contestLogWindow.data (), &CabrilloLogWindow::close);
    }
  m_contestLogWindow->showNormal ();
  m_contestLogWindow->raise ();
  m_contestLogWindow->activateWindow ();
  // connect signal from m_logBook.contest_log to m_contestLogWindow
  connect(m_logBook.contest_log(), &CabrilloLog::qso_count_changed, m_contestLogWindow.data (), &CabrilloLogWindow::set_nQSO);
  m_contestLogWindow->set_nQSO(m_logBook.contest_log()->n_qso());
}

void MainWindow::on_actionColors_triggered()
{
  if (!m_colorHighlighting)
    {
      m_colorHighlighting.reset (new ColorHighlighting {m_settings, m_config.decode_highlighting ()});
      connect (&m_config, &Configuration::decode_highlighting_changed, m_colorHighlighting.data (), &ColorHighlighting::set_items);
    }
  m_colorHighlighting->showNormal ();
  m_colorHighlighting->raise ();
  m_colorHighlighting->activateWindow ();
}

void MainWindow::on_actionMessage_averaging_triggered()
{
  if(m_msgAvgWidget == NULL) {
    m_msgAvgWidget.reset (new MessageAveraging {m_settings, m_config.decoded_text_font ()});

    // Connect signals from Message Averaging window
    connect (this, &MainWindow::finished, m_msgAvgWidget.data (), &MessageAveraging::close);
  }
  m_msgAvgWidget->showNormal();
  m_msgAvgWidget->raise();
  m_msgAvgWidget->activateWindow();
}

void MainWindow::on_actionActiveStations_triggered()
{
  if(m_ActiveStationsWidget == NULL) {
    m_ActiveStationsWidget.reset (new ActiveStations {m_settings, m_config.decoded_text_font ()});
    // Connect signals from Message Averaging window
    connect (this, &MainWindow::finished, m_ActiveStationsWidget.data (), &ActiveStations::close);
  }
  m_ActiveStationsWidget->showNormal();
  m_ActiveStationsWidget->raise();
  m_ActiveStationsWidget->activateWindow();
  configActiveStations();
  connect(m_ActiveStationsWidget.data(), SIGNAL(callSandP(int)),this,SLOT(callSandP2(int)),static_cast<Qt::ConnectionType>(Qt::UniqueConnection));
  // connect up another signal to handle clicks in the Activity window when in Fox mode
  connect(m_ActiveStationsWidget.data(), SIGNAL(queueActiveWindowHound(QString)),this,SLOT(queueActiveWindowHound2(QString)),static_cast<Qt::ConnectionType>(Qt::UniqueConnection));
  connect(m_ActiveStationsWidget.data(), SIGNAL(activeStationsDisplay()),this,SLOT(ARRL_Digi_Display()),static_cast<Qt::ConnectionType>(Qt::UniqueConnection));
  m_ActiveStationsWidget->setScore(m_score);
  showQ65QsoCount();
}

void MainWindow::on_actionOpen_triggered()                     //Open File
{
  if (decoderBusy () || m_wav_load_coordinator.isLoading ()) return;
  monitor (false);

  QString fname;
  fname=QFileDialog::getOpenFileName(this, "Open File", m_path,
                                     "WSJT Files (*.wav)");
  if(!fname.isEmpty ()) {
    m_path=fname;
    // Native dialogs on Windows can return backslash-separated paths;
    // check both so baseName strips the directory either way.
    int i1=qMax(fname.lastIndexOf("/"), fname.lastIndexOf("\\"));
    QString baseName=fname.mid(i1+1);
    tx_status_label.setStyleSheet("QLabel{color: #000000; background-color: #99ffff}");
    tx_status_label.setText(" " + baseName + " ");
    m_diskData=true;
    on_stopButton_clicked();
    read_wav_file (fname);
  }
}

void MainWindow::read_wav_file (QString const& fname)
{
  if (jttyDrainInProgress()) return;
  if (m_wav_load_coordinator.isLoading ()) return;

  m_pendingModeRetune.cancel ();

  if (m_mode=="FT8" && (m_multithreadFT8 or m_operatingFrequency.rx ()>45000000)) {
    m_nDecodes=0;                  // reset the decodes counter
    ndecodes_label.setText("");
    earlyDecodes = "";             // reset dupe check
  }
  // call diskDat() when done
  int i0=fname.lastIndexOf("_");
  int i1=fname.indexOf(".wav");
  // Native dialogs on Windows can return backslash-separated paths; check
  // both so baseName (and so m_UTCdiskDateTime below) is derived from just
  // the filename either way.
  int i3=qMax(fname.lastIndexOf("/"), fname.lastIndexOf("\\"));
  QString baseName=fname.mid(i3+1);
  int i4=baseName.indexOf(".wav");
  m_nutc0=m_UTCdisk;
  if (i1-i3 > 13) {
    m_UTCdisk=baseName.mid(7, 6).toInt();
    // i4 is already an index into baseName (not fname), so compare it
    // against a plain threshold rather than subtracting i3 (an fname-
    // relative index) from it -- that mismatch made this check fail for
    // any file whose directory path was longer than a few characters,
    // even though baseName itself was perfectly valid.
    if (i4 > 6) {
      m_UTCdiskDateTime = QDateTime::fromString("20" + baseName.mid(0, 13) + "Z", "yyyyMMdd_hhmmsst").toUTC();
    } else {
      m_UTCdiskDateTime = QDateTime{};
    }
  } else {
    m_UTCdisk=fname.mid(i0+1,i1-i0-1).toInt();
    if (i0 > 6) {
      m_UTCdiskDateTime = QDateTime::fromString("20" + fname.mid(i0 - 6, 13) + "Z", "yyyyMMdd_hhmmsst").toUTC();
    } else {
      m_UTCdiskDateTime = QDateTime{};
    }
  }

  if (m_config.insert_blank() && !(ui->actionInclude_averaging->isVisible() && ui->actionInclude_averaging->isChecked())) {   // insert blank line
    if(!fname.isEmpty ()) {
      if (ui->actionUse_Dark_Style->isChecked()) {
        ui->decodedTextBrowser->insertText(("----- " + baseName + " -----"), "#a2a2a2", "#000000");
      } else {
        ui->decodedTextBrowser->insertLineSpacer("----- " + baseName + " -----");
      }
    }
  }

  int const nsamples=m_TRperiod * RX_SAMPLE_RATE;
  int const sample_capacity=sizeof (dec_data.d2) / sizeof (dec_data.d2[0]);
  int const sample_limit=std::min (nsamples, sample_capacity);
  m_discardJttyWavLoad = false;
  m_wav_load_coordinator.start ([fname, sample_limit] {
    return std::make_shared<Radio::WavInputResult> (
        Radio::load_wav_input (fname, sample_limit));
  });
}

void MainWindow::wav_file_loaded ()
{
  if (m_discardJttyWavLoad || jttyDrainInProgress()) {
    m_discardJttyWavLoad = false;
    m_loopall = false;
    m_startAnother = false;
    m_bNoMoreFiles = false;
    m_diskData = false;
    ui->DecodeButton->setChecked(false);
    return;
  }
  if (!m_valid) return;

  auto const result=m_wav_load_coordinator.result ();
  if (!result) return;
  m_receiveConsumer.invalidate ();
  m_referenceInput.reset ();

  {
    QMutexLocker lock {&dec_data_mutex ()};
    dec_data.params.nutc=result->nutc;
    dec_data.params.yymmdd=result->yymmdd;
    if (result->valid) {
      std::copy (result->samples.cbegin (), result->samples.cend (), dec_data.d2);
      dec_data.params.kin=result->frames;
      dec_data.params.newdat=1;
    } else {
      dec_data.params.kin=0;
      dec_data.params.newdat=0;
    }
  }
  m_dataAvailable = result->valid && result->frames > 0;
  if (result->valid) {
    beginDecoderInput ();
    // Opening another file supersedes retained audio even if monitoring resumes before decoding.
    if (!decoderBusy ()) m_decoderBackend->discardRetainedAudio ();
  }
  m_fileDateTime=result->fileDateTime;
  if (m_mode == "JTTY") {
    if (result->firstSampleUtc.isValid()) m_UTCdiskDateTime = result->firstSampleUtc;
    beginJttyDisk();
  }
  diskDat ();
  if (!m_valid) return;
}

void MainWindow::update_wav_file_actions ()
{
  auto const backendReady = !usesJt9Process () || m_decoderBackend->ready ();
  bool const enabled=!decoderBusy () && backendReady
    && !m_wav_load_coordinator.isLoading ();
  ui->actionOpen->setEnabled(enabled);
  ui->actionOpen_next_in_directory->setEnabled(enabled);
  ui->actionDecode_remaining_files_in_directory->setEnabled(enabled);
  ui->monitorButton->setEnabled(!m_wav_load_coordinator.isLoading ());
}

void MainWindow::on_actionOpen_next_in_directory_triggered()   //Open Next
{
  if(decoderBusy () || m_wav_load_coordinator.isLoading ()) return;
  monitor (false);
  int i,len;
  QFileInfo fi(m_path);
  QStringList list;
  list= fi.dir().entryList().filter(".wav",Qt::CaseInsensitive);
  for (i = 0; i < list.size()-1; ++i) {
    len=list.at(i).length();
    if(list.at(i)==m_path.right(len)) {
      int n=m_path.length();
      QString fname=m_path.replace(n-len,len,list.at(i+1));
      m_path=fname;
      // Native dialogs on Windows can return backslash-separated paths;
      // check both so baseName strips the directory either way.
      int i1=qMax(fname.lastIndexOf("/"), fname.lastIndexOf("\\"));
      QString baseName=fname.mid(i1+1);
      tx_status_label.setStyleSheet("QLabel{color: #000000; background-color: #99ffff}");
      tx_status_label.setText(" " + baseName + " ");
      m_diskData=true;
      read_wav_file (fname);
      if(m_loopall and (i==list.size()-2)) {
        m_loopall=false;
        m_bNoMoreFiles=true;
      }
      return;
    }
  }
}
//Open all remaining files
void MainWindow::on_actionDecode_remaining_files_in_directory_triggered()
{
  if(decoderBusy () || m_wav_load_coordinator.isLoading ()) return;
  m_loopall=true;
  on_actionOpen_next_in_directory_triggered();
}

void MainWindow::diskDat()                                   //diskDat()
{
  m_wideGraph->setDiskUTC(dec_data.params.nutc);
  if(dec_data.params.kin>0) {
    int k;
    int kstep=m_FFTSize;
    m_diskData=true;
    float db=m_config.degrade();
    float bw=m_config.RxBandwidth();
    if(db > 0.0) degrade_snr_(dec_data.d2,&dec_data.params.kin,&db,&bw);
    if (m_mode == "JTTY") {
      for (int first = 0; first < dec_data.params.kin; first += kstep) {
        dataSink(std::min(first + kstep, dec_data.params.kin));
        qApp->processEvents(QEventLoop::ExcludeUserInputEvents);
        if (!m_valid || m_mode != "JTTY" || !m_diskData || !jttyDiskActive()) { finishJttyDisk(); return; }
      }
      finishJttyDisk();
      finishDecodeUi();
      return;
    }
    for(int n=1; n<=m_hsymStop; n++) {                      // Do the waterfall spectra
      k=n*kstep;
      if(k > dec_data.params.kin) break;
      dec_data.params.npts8=k/8;
      dataSink(k);
      qApp->processEvents();                                //Update the waterfall
      if (!m_valid) return;
    }
    // IC8TEM-Claude (9/12, voce 10): MSK144/FSK441 da file: il display MS passa il periodo a MSHV solo all'inizio del
    // periodo dopo, che da un file non arriva; senza questo la decodifica di fine periodo (FSK441, JTMS, ...) dava 0 righe
    if (m_mode == "MSK144" && m_nbmPing) m_nbmPing->finishPeriod ();
  } else {
    MessageBox::information_message(this, tr("No data read from disk. Wrong file format?"));
  }
}

//Delete ../save/*.wav
void MainWindow::on_actionDelete_all_wav_files_in_SaveDir_triggered()
{
  auto button = MessageBox::query_message (this, tr ("Confirm Delete"),
                                             tr ("Are you sure you want to delete all *.wav and *.c2 files in \"%1\"?")
                                             .arg (QDir::toNativeSeparators (m_config.save_directory ().absolutePath ())));
  if (MessageBox::Yes == button) {
    Q_FOREACH (auto const& file
               , m_config.save_directory ().entryList ({"*.wav", "*.c2"}, QDir::Files | QDir::Writable)) {
      m_config.save_directory ().remove (file);
    }
  }
}

void MainWindow::on_actionDownload_EME_Ephemeris_Chart_triggered()
{
  bool ok{false};
  qint32 nyear = QInputDialog::getInt(this,tr("EME Chart"),
       tr("Select Year"),QDate::currentDate().year(),2025,2040,1,&ok);
  if(ok) {
    QString URL="https://wsjt.sourceforge.io/EMEchart_2025.pdf";
    URL.replace("2025",QString::number(nyear));
    QDesktopServices::openUrl (QUrl {URL});
  }
}

void MainWindow::on_actionNone_triggered()                    //Save None
{
  m_saveDecoded=false;
  m_saveAll=false;
  ui->actionNone->setChecked(true);
  updateJttySavePolicy();
}

void MainWindow::on_actionSave_decoded_triggered()
{
  m_saveDecoded=true;
  m_saveAll=false;
  ui->actionSave_decoded->setChecked(true);
  updateJttySavePolicy();
}

void MainWindow::on_actionSave_all_triggered()                //Save All
{
  m_saveDecoded=false;
  m_saveAll=true;
  ui->actionSave_all->setChecked(true);
  updateJttySavePolicy();
}

void MainWindow::on_actionKeyboard_shortcuts_triggered()
{
  if (!m_shortcuts)
    {
      QFont font;
      font.setPointSize (10);
      m_shortcuts.reset (new HelpTextWindow {tr ("Keyboard Shortcuts"),
                                               Radio::HelpText::keyboardShortcuts(), font});
    }
  m_shortcuts->showNormal ();
  m_shortcuts->raise ();
}

void MainWindow::on_actionSpecial_mouse_commands_triggered()
{
  if (!m_mouseCmnds)
    {
      QFont font;
      font.setPointSize (10);
      m_mouseCmnds.reset (new HelpTextWindow {tr ("Special Mouse Commands"),
                                                Radio::HelpText::specialMouseCommands(), font});
    }
  m_mouseCmnds->showNormal ();
  m_mouseCmnds->raise ();
}


void MainWindow::freezeDecode(int n)                          //freezeDecode()
{
  if((n%100)==2) {
    if(m_mode=="FST4" and m_config.single_decode() and ui->sbFtol->value()>10) ui->sbFtol->setValue(10);
    on_DecodeButton_clicked (true);
  }
}


void MainWindow::msgAvgDecode2()
{
  on_DecodeButton_clicked (true);
}

void MainWindow::decode()                                       //decode()
{
  decode (Ft8MtdDecodeCoordinator::Stage::None);
}

void MainWindow::decode (Ft8MtdDecodeCoordinator::Stage ft8Stage,
                         qint64 ft8Period)
{
  if (ft8Period < 0) ft8Period = currentFt8DecodePeriod ();
  auto const scheduledFt8 = Ft8MtdDecodeCoordinator::Stage::None != ft8Stage;
  Ft8MtdDecodeCoordinator::Decision ft8Decision;
  if (scheduledFt8)
    {
      ft8Decision = m_ft8MtdDecodeCoordinator.request (
        ft8Stage, ft8Period, configuredFt8MtdEarlyStageCount (), decoderBusy ());
      reportFt8BackpressureDecision (ft8Decision, ft8Period);
      if (Ft8MtdDecodeCoordinator::Action::SkipEarly == ft8Decision.action)
        {
          ui->DecodeButton->setChecked (false);
          return;
        }
    }

  auto const deferFt8Final = scheduledFt8
    && (Ft8MtdDecodeCoordinator::Action::DeferFinal == ft8Decision.action
        || Ft8MtdDecodeCoordinator::Action::ReplaceFinal == ft8Decision.action);
  if(decoderBusy () && !deferFt8Final) {
    recoverDecoderAtBoundary ("decode cycle boundary", false);
    if (decoderBusy ()) {
      logDecoderBusyRequest("decode request");
      return;                        //Don't start decoder if it's already busy.
    }
  }
  if (usesJt9Process () && !m_decoderBackend->available ()
      && Ft8MtdDecodeCoordinator::Stage::Final != ft8Stage)
    {
      ui->DecodeButton->setChecked (false);
      showStatusMessage (tr ("Decoder is starting; decode request skipped."));
      return;
    }
  if (!m_dataAvailable || m_TRperiod == 0.0)
    {
      ui->DecodeButton->setChecked (false);
      return;
    }
  auto const retained = m_decoderBackend->retainedAudio ();
  if (usesJt9Process () && m_diskData && !retained.fromCurrentInput)
    {
      dec_data.params.newdat = true;
      dec_data.params.nagain = false;
    }
  if (m_mode == "FST4W" && !m_diskData && !dec_data.params.newdat)
    {
      ui->DecodeButton->setChecked (false);
      showStatusMessage (tr ("FST4W manual decoding is available only for WAV files."));
      return;
    }
  int const retainedMode = m_mode == "Q65" ? 66 : m_mode == "FST4" ? 240
    : m_mode == "FST4W" ? 241 : 0;
  if (retainedMode && !dec_data.params.newdat
      && !(retained.available && retained.mode == retainedMode
           && retained.period == int (m_TRperiod)))
    {
      ui->DecodeButton->setChecked (false);
      showStatusMessage (tr ("No completed %1 reception is available to decode again.").arg (m_mode));
      return;
    }
  if (usesJt9Process () && !dec_data.params.newdat && !retained.available)
    {
      dec_data.params.newdat = true;
      dec_data.params.nagain = false;
    }
  m_fetched=0;
  QDateTime now = QDateTime::currentDateTimeUtc ();
  if( m_dateTimeLastTX.isValid () ) {
    qint64 isecs_since_tx = m_dateTimeLastTX.secsTo(now);
    dec_data.params.lapcqonly= (isecs_since_tx > 300); 
  } else { 
    m_dateTimeLastTX = now.addSecs(-900);
    dec_data.params.lapcqonly=true;
  }
  if(m_diskData) {
    dec_data.params.lapcqonly=false;
  } else {
    dec_data.params.yymmdd=-1;
  }
  ui->DecodeButton->setChecked (true);
  if(!dec_data.params.nagain && m_diskData && m_TRperiod >= 60. && m_mode != "Q65"
      && m_mode != "FST4" && m_mode != "FST4W") {
    dec_data.params.nutc=dec_data.params.nutc/100;
  }
  if(dec_data.params.nagain==0 && dec_data.params.newdat==1 && (!m_diskData)) {
    if(m_mode=="Q65" and m_specOp==SpecOp::Q65_PILEUP) {
      m_q65PileupCopiedLastRxCall.clear();  // starting a decode pass over fresh audio
    }
    m_dateTimeSeqStart = qt_truncate_date_time_to (QDateTime::fromMSecsSinceEpoch (nbmDecodeClockMs (), Qt::UTC),
                                                   m_TRperiod * 1.e3);   // voce 55: ora del periodo decodificato (orologio corretto, voce 2)
    auto t = m_dateTimeSeqStart.time ();
    dec_data.params.nutc = t.hour () * 100 + t.minute ();
    if (m_TRperiod < 60. || m_mode == "Q65" || m_mode == "FST4" || m_mode == "FST4W")
      {
        dec_data.params.nutc = dec_data.params.nutc * 100 + t.second ();
      }
  }

  if(m_nPick==1 and !m_diskData) {
    QDateTime t=nbm::clockfix::nowUtc ();
    int ihr=t.toString("hh").toInt();
    int imin=t.toString("mm").toInt();
    int isec=t.toString("ss").toInt();
    isec=isec - fmod(double(isec),m_TRperiod);
    dec_data.params.nutc=10000*ihr + 100*imin + isec;
  }
  if(m_nPick==2) dec_data.params.nutc=m_nutc0;
  dec_data.params.nQSOProgress = static_cast<int> (m_QSOProgress);
  dec_data.params.nfqso=m_wideGraph->rxFreq();
  dec_data.params.nftx = ui->TxFreqSpinBox->value ();
  qint32 depth {m_ndepth};
  // IC8TEM-Claude (11/12, voce 191): il livello misurato in un altro modo non vale qui, si riparte da 0
  if (m_nbmLoad.follow_mode (m_mode + '/' + QString::number (m_TRperiod)))
    LOG_INFO ("NBM decode load: nuovo modo " << m_mode.toStdString () << " " << m_TRperiod << " s, livello 0");
  // NBMODES-IC8TEM: profondità ridotta se il PC non ce la fa (FT4, FT8 a un solo thread e, dalla voce 191, Q65)
  if (nbmAdaptActive () && nbm::adapt_by_depth (m_mode, nbmUsesFt8Mtd ()))
    depth = (depth & ~7) | nbm::depth_at (depth & 7, m_nbmLoad.level ());
  if (!ui->actionInclude_averaging->isVisible ()) depth &= ~16;
  if (!ui->actionInclude_correlation->isVisible ()) depth &= ~32;
  if (!ui->actionEnable_AP_DXcall->isVisible ()) depth &= ~64;
  if (!ui->actionAuto_Clear_Avg->isVisible()) depth &= ~128;
  dec_data.params.ndepth=depth;
  dec_data.params.n2pass=1;
  if(m_config.twoPass()) dec_data.params.n2pass=2;
  dec_data.params.nranera=m_config.ntrials();
  dec_data.params.naggressive=m_config.aggressive();
  dec_data.params.nrobust=0;
  dec_data.params.ndiskdat=0;
  if(m_diskData) dec_data.params.ndiskdat=1;
  dec_data.params.nfa=m_wideGraph->nStartFreq();
  dec_data.params.nfSplit=m_wideGraph->Fmin();  // Not used any more?
  if(dec_data.params.nfSplit==8) dec_data.params.nfSplit=1;

  // voce 483 (seguito), IC8TEM: «Decodifica sempre fino a 4000 Hz»: almeno 4000 Hz anche con lo spettro 0-3000 Hz
  dec_data.params.nfb=nbm::decodeband::highHz (m_wideGraph->Fmax());
  // e lo stesso limite per il decoder di MSHV del secondo canale SDR (di serie si ferma a 3200 Hz)
  if (m_nbmMshv2) m_nbmMshv2->setDecodeHighHz (dec_data.params.nfb);
  if(m_mode=="FT8" and SpecOp::HOUND==m_specOp and !ui->cbRxAll->isChecked() and
     !m_config.superFox()) dec_data.params.nfb=1000;
  if(m_mode=="FT8" and SpecOp::FOX == m_specOp ) dec_data.params.nfqso=200;
  dec_data.params.b_even_seq=(dec_data.params.nutc%10)==0;
  dec_data.params.b_superfox=(m_config.superFox() and (SpecOp::FOX == m_specOp or SpecOp::HOUND == m_specOp));
  if(dec_data.params.b_superfox and dec_data.params.b_even_seq and m_ihsym<50) return;

  dec_data.params.ntol=ui->sbFtol->value ();
  if(m_mode=="FST4") {
    dec_data.params.ntol=ui->sbFtol->value();
    if(m_config.single_decode()) {
      dec_data.params.nfa=m_wideGraph->rxFreq() - ui->sbFtol->value();
      dec_data.params.nfb=m_wideGraph->rxFreq() + ui->sbFtol->value();
    } else {
      dec_data.params.nfa=ui->sbF_Low->value();
      dec_data.params.nfb=ui->sbF_High->value();
    }
  }
  if(m_mode=="FST4W") dec_data.params.ntol=ui->sbFST4W_FTol->value();
  if(dec_data.params.nutc < m_nutc0) m_RxLog = 1;       //Date and Time to file "ALL.TXT".
  if(dec_data.params.newdat==1 and !m_diskData) m_nutc0=dec_data.params.nutc;
  dec_data.params.ntxmode=9;
  dec_data.params.nmode=9;
  if(m_mode=="JT65") dec_data.params.nmode=65;
  if(m_mode=="JT65") dec_data.params.ljt65apon = ui->actionEnable_AP_JT65->isVisible () &&
      ui->actionEnable_AP_JT65->isChecked ();
  if(m_mode=="Q65") dec_data.params.nmode=66;
  if(m_mode=="Q65") dec_data.params.ntxmode=66;
  if(m_mode=="JT4") {
    dec_data.params.nmode=4;
    dec_data.params.ntxmode=4;
  }
  if(m_mode=="FT8") dec_data.params.nmode=8;
  if(m_mode=="FT8") dec_data.params.lft8apon = ui->actionEnable_AP_FT8->isVisible () &&
      ui->actionEnable_AP_FT8->isChecked ();
  if(m_mode=="FT8") dec_data.params.napwid=50;
  if(m_mode=="FT4") {
    dec_data.params.nmode=5;
  }
  if(m_mode=="FST4") dec_data.params.nmode=240;
  if(m_mode=="FST4W") dec_data.params.nmode=241;
  dec_data.params.ntxmode=dec_data.params.nmode;   // Is this used any more?
  // The JT9 decoder reads its own spectra; bit 0x100 of ndepth asks it to
  // window them as symspec does for the "Low sidelobes" setting.
  dec_data.params.ndepth &= ~0x100;
  if(dec_data.params.nmode==9 && m_config.lowSidelobes()) dec_data.params.ndepth |= 0x100;
  dec_data.params.ntrperiod=m_TRperiod;
  dec_data.params.nsubmode=m_nSubMode;
  dec_data.params.minw=0;
  dec_data.params.nclearave=m_nclearave;
  if (m_mode == "JT65" && m_jt65ClearAveragesPending) dec_data.params.nclearave=1;
  if (m_mode == "Q65") {
    dec_data.params.nclearave = m_q65ClearAveragesPending ? 1 : 0;
  }
  if(dec_data.params.nclearave!=0 && m_mode != "Q65") {
    QFile f(m_config.temp_dir ().absoluteFilePath ("avemsg.txt"));
    f.remove();
  }
  dec_data.params.dttol=m_DTtol;
  dec_data.params.emedelay=0.0;
  if(m_config.decode_at_52s()) dec_data.params.emedelay=2.5;
  dec_data.params.minSync=nbm::shown (ui->syncSpinBox) ? m_minSync : 0;
  nbmWriteDriftConfig ();   // NBMODES (D2): drift acceso/spento e frequenza per il decoder
  dec_data.params.nexp_decode=int(m_specOp);
  if(dec_data.params.nexp_decode==5) dec_data.params.nexp_decode=1;  //NA VHF, WW Digi, ARRL Digi contests
  if(dec_data.params.nexp_decode==8) dec_data.params.nexp_decode=1;  //and Q65 Pileup all use 4-character
  if(dec_data.params.nexp_decode==9) dec_data.params.nexp_decode=1;  //grid exchange
  if(m_mode=="Q65" && m_specOp==SpecOp::Q65_PILEUP) {
    dec_data.params.nexp_decode |= q65PileupDecodeFlag;
  }
  if(m_config.single_decode()) dec_data.params.nexp_decode += 32;
  if(nbmJt65Vhf ()) dec_data.params.nexp_decode += 64;   // voce 148: JT65 B, C o short = decodifica VHF
  if(m_mode.startsWith("FST4")) dec_data.params.nexp_decode += 256*(ui->sbNB->value()+3);
  // IC8TEM-Claude (7/12): compensazione AGC del FT8 (bit 24, letto in ft8_engine_kernel)
  if(m_mode=="FT8" && m_nbmAgcc && m_nbmAgcc->isChecked()) dec_data.params.nexp_decode |= (1 << 24);
  // IC8TEM-Claude (10/12, voce 117): prova SuperFox in FT8 normale (bit 25, lib/nbm_sfprobe.f90), solo nell'ultima
  // decodifica del periodo: con l'FT8 MTD il periodo finisce a nzhsym 48, 49 o 50 (Inizio decodifica), non sempre a 50
  if(nbmSuperFoxProbeWanted () && dec_data.params.nzhsym == m_hsymStop) dec_data.params.nexp_decode |= (1 << 25);
  // IC8TEM-Claude (11/12, voce MSHV 233): JT65, massimo di decodifiche per periodo (bit 16-18; Decodifica › JT65)
  if(m_mode == "JT65") dec_data.params.nexp_decode |= nbmJt65CapBits ();
  dec_data.params.max_drift=ui->sbMaxDrift->value();
  QString hisGrid;
  hisGrid=ui->dxGridEntry->text ();
  QString hisCall;
  hisCall=ui->dxCallEntry->text ();
    
  if(m_mode=="FT8" && m_multithreadFT8)
  {
    //FT8 block of parameters for multithreaded FT8 decoder
    dec_data.params.nstophint = 0;  // stophint should be false to avoid truncating decode process
    dec_data.params.nQSOProgress = static_cast<int> (m_QSOProgress);
    dec_data.params.nftx = ui->TxFreqSpinBox->value ();
    if(m_operatingFrequency.rx () < 30000000) dec_data.params.napwid=5; // FT8AP decoding bandwidth for 'mycall hiscall ???' and RRR,RR73,73 messages
    else if(m_operatingFrequency.rx () < 100000000) dec_data.params.napwid=15;
    else dec_data.params.napwid=50;
    dec_data.params.nmt = m_ft8threads ? m_ft8threads : nbm::autoFt8Threads ();   // NBMODES-IC8TEM: Auto secondo la RAM
    if (m_nbmLowRam >= 2) dec_data.params.nmt = 1;   // RAM libera scarsa: un solo thread
    dec_data.params.ncandthin=m_ncandthin;
    // IC8TEM-Claude (7/12, JTDX «DT center»): nella riduzione dei candidati pesa la distanza dal DT medio delle
    // decodifiche (in JTDX lo si scrive a mano; qui segue da solo il DT medio dei periodi FT8), non piu' da DT 0
    dec_data.params.ndtcenter=qBound (-200, qRound (100. * m_nbmDtCenter), 250);
    // IC8TEM-Claude (7/12, voce 54, JTDX «SWL cycles»): con la TX spenta (solo ascolto) valgono i cicli scelti per
    // l'ascolto, se impostati; il regolatore del carico del PC li limita come gli altri
    int const swlCycles = m_settings->value ("NBM/Ft8SwlCycles", 0).toInt ();
    int const userCycles = (!m_auto && !m_transmitting && swlCycles >= 1 && swlCycles <= 3) ? swlCycles : m_nFT8Cycles;
    if (m_ihsym==m_earlyDecode or m_ihsym==m_earlyDecode2) {
      dec_data.params.nft8cycles=2;
    } else {
      dec_data.params.nft8cycles=userCycles;
    }
    // NBMODES-IC8TEM: cicli e sensibilità effettivi secondo il carico del PC
    // IC8TEM-Claude (5/12, D11): con la riduzione dei candidati fissata il regolatore salta i suoi gradini dei candidati
    int const fixedThin = m_settings->value ("NBM/CandThin", 0).toInt ();   // 0 = automatico
    auto const nbmWork = nbmAdaptActive () ? nbm::ft8_work_at (userCycles, m_ft8Sensitivity, m_nbmLoad.level (),
                                                               nbm::ft8_thin_steps (fixedThin))
                                           : nbm::Ft8Work {userCycles, m_ft8Sensitivity};
    dec_data.params.nft8cycles = std::min<int> (dec_data.params.nft8cycles, nbmWork.cycles);
    // 1.1.0: candidate list thinning (JTDX): Automatico = gradini del regolatore; oppure valore fisso scelto
    dec_data.params.ncandthin = nbm::ft8_thin_steps (fixedThin) ? nbmWork.candthin : fixedThin;
    if(m_houndMode) { dec_data.params.nft8rxfsens=1; } else { dec_data.params.nft8rxfsens=m_nFT8RXfSens; }
    dec_data.params.nft4depth=m_nFT4depth;
    if(nbmWork.sensitivity==1) dec_data.params.lft8lowth=false;
    else  dec_data.params.lft8lowth=true;
    if(nbmWork.sensitivity==3) dec_data.params.lft8subpass=true;
    else dec_data.params.lft8subpass=false;
    dec_data.params.ltxing=(m_auto && (QDateTime::currentMSecsSinceEpoch()-m_mslastTX) < 26000) ? 1 : 0;  // ft8mdwas ( m_enableTx and jtdxTime etc.
    dec_data.params.lhideft8dupes=ui->actionHide_FT8_dupe_messages->isChecked() ? 1 : 0; //ft8md ui->actionHide_FT8_dupe_messages->isChecked() ? 1 : 0;
    dec_data.params.lhound=m_houndMode ? 1 : 0;
    dec_data.params.lcommonft8b=m_commonFT8b;    
    m_bMyCallStd=stdCall(m_config.my_callsign ()); //ft8md
    m_bHisCallStd=stdCall(m_hisCall); //ft8md
    dec_data.params.lmycallstd=m_bMyCallStd;
    dec_data.params.lhiscallstd=m_bHisCallStd;
    dec_data.params.lapmyc=m_lapmyc;
    dec_data.params.lmodechanged=false; // m_modeChanged ? 1 : 0; m_modeChanged=false;
    dec_data.params.lbandchanged=m_band_changed ? 1 : 0; // m_band_changed=false;
    dec_data.params.lmultinst=m_multInst ? 1 : 0;
    dec_data.params.lskiptx1=m_skipTx1 ? 1 : 0;
    dec_data.params.nlasttx=m_nlasttx;
    //ft8md dec_data.params.lforcesync=ui->syncButton->isChecked() && m_mode=="FT8";
    dec_data.params.ndecoderstart=m_ft8DecoderStart;
    dec_data.params.nsecbandchanged=m_nsecBandChanged; m_nsecBandChanged=0;
    dec_data.params.nhint=m_hint ? 1 : 0;
    dec_data.params.ndelay=m_delay;
    dec_data.params.nfqso=m_wideGraph->rxFreq();
    dec_data.params.ndepth=m_ndepth;
    dec_data.params.nranera=m_config.ntrials();
    dec_data.params.lmultift8=m_multithreadFT8; //ft8md
    dec_data.params.ntrials10=0; //ft8md was =m_config.ntrials10();
    dec_data.params.ntrialsrxf10=0; //ft8md was m_config.ntrialsrxf10();
    dec_data.params.nprepass=4; //ft8md was m_config.npreampass();
    dec_data.params.naggressive=1; //ft8md was m_config.aggressive();
    dec_data.params.nharmonicsdepth=0;  //ft8md was m_config.harmonicsdepth();
    dec_data.params.ntopfreq65=3000; //ft8md was m_config.ntopfreq65();
    dec_data.params.nsdecatt=1; //ft8md was m_config.nsingdecatt();
    dec_data.params.fmaskact=true; //ft8md was m_config.fmaskact();
    if (m_ihsym==m_earlyDecode or m_ihsym==m_earlyDecode2 or (m_specOp==SpecOp::HOUND && m_config.superFox())) {
      dec_data.params.lmultift8 = false; // use the standard FT8 decoder for early decoding step
      if (m_ihsym==m_earlyDecode2) dec_data.params.ndepth=2;
    }
//    qDebug() << "dec_data.params.lmultift8 is" << dec_data.params.lmultift8; //ft8md
    dec_data.params.ndiskdat=0;
    if(m_diskData) dec_data.params.ndiskdat=1;
    dec_data.params.nfa=m_wideGraph->nStartFreq();
    dec_data.params.nfSplit=m_wideGraph->Fmin();
    if(m_specOp==SpecOp::HOUND && !m_config.superFox() && !ui->cbRxAll->isChecked()) {
      dec_data.params.nfb=1000;
    } else {
      dec_data.params.nfb=nbm::decodeband::highHz (m_wideGraph->Fmax());   // voce 483 (seguito): almeno 4000 Hz
    }
    dec_data.params.ntol=50; // this value is not being used
    dec_data.params.ntrperiod=int(m_TRperiod);
    dec_data.params.lwidedxcsearch=m_FT8WideDxCallSearch ? 1 : 0;
  }
  // IC8TEM-Claude (11/12, voce 253, JTDX «Use Rig Rx bw info»): FT8/FT4 solo dentro il filtro RX letto dal CAT
  // voce 483 seguito (revisione): dopo il blocco del FT8 multithread, che riscriveva nfa/nfb e rendeva inutile il taglio
  if ((m_mode == "FT8" || m_mode == "FT4") && SpecOp::NONE == m_specOp && !m_diskData
      && m_settings->value ("NBM/UseRigRxBw", false).toBool ())
    {
      int nfa = dec_data.params.nfa;
      int nfb = dec_data.params.nfb;
      int const low = nbm::rigpassband::lowHz;
      int const high = nbm::rigpassband::highHz;
      nbm::rigpassband::clamp (nfa, nfb, low, high);
      if (nfa != dec_data.params.nfa || nfb != dec_data.params.nfb)
        {
          static int lastLow {-1}, lastHigh {-1};
          if (low != lastLow || high != lastHigh)
            LOG_INFO ("Decodifica dentro il filtro RX della radio " << low << "-" << high << " Hz: " << nfa << "-" << nfb
                      << " Hz invece di " << dec_data.params.nfa << "-" << dec_data.params.nfb << " (voce 253)");
          lastLow = low;
          lastHigh = high;
          dec_data.params.nfa = nfa;
          dec_data.params.nfb = nfb;
        }
    }
  // voce 484 / 483 seguito (revisione): banda davvero data al decoder, per la fase tardiva (dataSink riscrive
  // dec_data.params.nfa/nfb a ogni blocco audio, prima che la fase tardiva la legga)
  m_nbmDecodeNfa = dec_data.params.nfa;
  m_nbmDecodeNfb = dec_data.params.nfb;
  auto const dateTime = m_dateTime.toLatin1().leftJustified (sizeof dec_data.params.datetime, ' ', true);
  ::memcpy(dec_data.params.datetime, dateTime.constData (), sizeof dec_data.params.datetime);
  ::memcpy(dec_data.params.mycall, (m_config.my_callsign()+"            ").toLatin1(),12);
  
  ::memcpy(dec_data.params.mybcall, (Radio::base_callsign(m_config.my_callsign())+"            ").toLatin1(),12);
  ::memcpy(dec_data.params.hiscall,(hisCall+"            ").toLatin1(),12);
  if(hisCall.length()<3) { 
    hisCall.clear();
    ::memcpy(dec_data.params.hisbcall,(hisCall+"            ").toLatin1(),12); 
  } else {
    ::memcpy(dec_data.params.hisbcall,(Radio::base_callsign(hisCall)+"            ").toLatin1(),12);
  }
  ::memcpy(dec_data.params.hisgrid,(hisGrid+"      ").toLatin1(),6);    
  ::memcpy(dec_data.params.mygrid, (m_config.my_grid()+"      ").toLatin1(),6);
  
  if(!hisCall.isEmpty() && !m_auto && hisCall != m_lastloggedcall) dec_data.params.lenabledxcsearch=true;  //ft8md was && !m_enableTx
  else dec_data.params.lenabledxcsearch=false;

  if(m_mode=="MSK144" or m_bFast9) {
    float t0=m_t0;
    float t1=m_t1;
    m_fastDecodePending = true;
    qApp->processEvents();                                //Update the waterfall
    if(m_nPick > 0) {
      t0=m_t0Pick;
      t1=m_t1Pick;
    }
    narg[0]=dec_data.params.nutc;
    if(m_kdone>int(12000.0*m_TRperiod)) {
      m_kdone=int(12000.0*m_TRperiod);
    }
    narg[1]=m_kdone;
    narg[2]=m_nSubMode;
    narg[3]=dec_data.params.newdat;
    narg[4]=dec_data.params.minSync;
    narg[5]=m_nPick;
    narg[6]=1000.0*t0;
    narg[7]=1000.0*t1;
    narg[8]=2;                                //Max decode lines per decode attempt
    if(dec_data.params.minSync<0) narg[8]=50;
    if(m_mode=="JT9") narg[9]=102;            //Fast JT9
    if(m_mode=="MSK144") narg[9]=104;         //MSK144
    narg[10]=ui->RxFreqSpinBox->value();
    narg[11]=ui->sbFtol->value ();
    narg[12]=0;
    narg[13]=-1;
    narg[14]=m_config.aggressive();
    watcher3.setFuture (startFastDecode (dec_data.d2, &narg[0], m_TRperiod,
        dec_data.params.mycall, dec_data.params.hiscall));
  } else {
    decoder_params_t decoderParams;
    {
      QMutexLocker lock {&dec_data_mutex ()};
      decoderParams = dec_data.params;
    }
    m_decoderBackend->applySettings (decoderParams);
    if (deferFt8Final)
      {
        auto pending = capturePendingFt8MtdDecode (ft8Period);
        auto const action = m_ft8MtdDecodeCoordinator.deferFinal (std::move (pending));
        qWarning () << (Ft8MtdDecodeCoordinator::Action::ReplaceFinal == action
                         ? "Replacing pending FT8 final decode"
                         : "Deferring FT8 final decode")
                    << "period:" << ft8Period
                    << "backoffPeriods:" << m_ft8MtdDecodeCoordinator.skippedPeriods ();
        ui->DecodeButton->setChecked (false);
        updateDecodeControls ();
        return;
      }

    auto const publishResult = publishDecodeRequest (
      decoderParams.newdat, ft8Stage, ft8Period);
    if (DecodePublishResult::Published == publishResult && m_mode == "JT65")
      m_jt65ClearAveragesPending = false;
    if (DecodePublishResult::Published == publishResult && m_mode == "Q65") {
      m_q65ClearAveragesPending = false;
    }
    if (DecodePublishResult::Published == publishResult && scheduledFt8)
      {
        if (m_ft8MtdDecodeCoordinator.published (ft8Stage, ft8Period))
          {
            reportFt8BackpressureRecovery (ft8Period);
          }
        emitFt8DecoderInvocation (decoderParams);
      }
    if (DecodePublishResult::Published != publishResult)
      {
        ui->DecodeButton->setChecked (false);
        if (DecodePublishResult::Unavailable == publishResult
            && Ft8MtdDecodeCoordinator::Stage::Final == ft8Stage)
          {
            auto pending = capturePendingFt8MtdDecode (ft8Period);
            m_ft8MtdDecodeCoordinator.deferFinal (std::move (pending));
            qWarning () << "Deferring FT8 final decode while decoder starts"
                        << "period:" << ft8Period;
            updateDecodeControls ();
          }
        if (DecodePublishResult::Failed == publishResult)
          {
            m_ft8MtdDecodeCoordinator.publicationFailed (ft8Stage, ft8Period);
            requestDecoderRestart ("decode publication failed");
          }
      }
    }
  if((m_mode=="FT4" or (m_mode=="FT8" and m_ihsym==41) or m_diskData) and
     m_ActiveStationsWidget != NULL) {
    if(m_mode!="Q65") m_ActiveStationsWidget->erase();  //TEMP
  }
}

#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
bool MainWindow::liveAudioTestStallDecoder ()
{
  if (!m_automated_test || !m_decoderBackend->available ()) return false;
  handleDecoderFailure ({DecoderBackend::Failure::Kind::Unresponsive, {}, 0, false, {}, {}});
  return true;
}

bool MainWindow::startWavDecodeTest (QString const& path)
{
  auto const fixtureMode = ((m_mode == QStringLiteral ("JT4")
                            || m_mode == QStringLiteral ("JT9")
                            || m_mode == QStringLiteral ("JT65")
                            || m_mode == QStringLiteral ("Q65")) && m_TRperiod == 60.0)
    || (m_mode == QStringLiteral ("FST4") && m_TRperiod == 15.0)
    || (m_mode == QStringLiteral ("FST4W") && m_TRperiod == 120.0);
  if (!m_automated_test || !m_config.is_dummy_rig ()
      || !fixtureMode || m_nSubMode != 0 || m_bFast9 || m_bFastMode
      || decoderBusy () || !decoderBackendRunning ()
      || !ui->actionOpen->isEnabled () || m_wav_load_coordinator.isLoading ())
    return false;
  monitor (false);
  m_path = path;
  m_diskData = true;
  on_stopButton_clicked ();
  read_wav_file (path);
  return true;
}

bool MainWindow::configureLiveAudioTestDecodeRange ()
{
  // FT8's 1500/2048 Hz bins make 956 pixels at 4 bins/pixel span 200-3000 Hz.
  m_wideGraph->setFrequencyScale (liveAudioTestDecodeLowFrequency (), 4, 956);
  return m_wideGraph->nStartFreq () == liveAudioTestDecodeLowFrequency ()
    && m_wideGraph->Fmax () == liveAudioTestDecodeHighFrequency ();
}

bool MainWindow::prepareLiveAudioTestFt8InputCompletion ()
{
  if (!m_automated_test || m_mode != QStringLiteral ("FT8")) return false;
  m_liveAudioTestPendingFt8FinalPeriod = -1;
  m_liveAudioTestAwaitFt8InputCompletion = true;
  m_liveAudioTestFt8InputComplete = false;
  return true;
}

bool MainWindow::configureLiveAudioTestHandoff ()
{
  if (!m_automated_test || m_mode != "FT8") return false;
  m_multithreadFT8 = true;
  m_ft8DecoderStart = 3;
  m_delay = 0;
  fixStop ();
  return m_hsymStop == 49;
}

QString MainWindow::completeLiveAudioTestFt8Input (qint64 frames)
{
  auto const expectedInputFrames =
    static_cast<qint64> (DecoderIpc::Ft8SampleCount)
    * static_cast<qint64> (m_downSampleFactor);
  if (!m_automated_test || !m_liveAudioTestAwaitFt8InputCompletion
      || frames != expectedInputFrames)
    {
      return tr ("FT8 input completion was rejected: automated=%1 awaiting=%2 frames=%3.")
        .arg (m_automated_test)
        .arg (m_liveAudioTestAwaitFt8InputCompletion)
        .arg (frames);
    }

  if (!QMetaObject::invokeMethod (
        m_detector, "flushBufferedFrames", Qt::BlockingQueuedConnection,
        Q_ARG (qint64, DecoderIpc::Ft8SampleCount)))
    {
      return tr ("Unable to flush the final FT8 audio block.");
    }

  // The flush transfers its final owned block through the ordinary queued
  // handoff. Complete that delivery before this test-only completeness check.
  QCoreApplication::sendPostedEvents (this, QEvent::MetaCall);

  {
    QMutexLocker lock {&dec_data_mutex ()};
    if (dec_data.params.kin != DecoderIpc::Ft8SampleCount)
      {
        return tr ("FT8 input completed with %1 of %2 samples in the decode buffer.")
          .arg (dec_data.params.kin)
          .arg (DecoderIpc::Ft8SampleCount);
      }
  }

  m_liveAudioTestFt8InputComplete = true;
  if (m_liveAudioTestPendingFt8FinalPeriod >= 0)
    {
      auto const period = m_liveAudioTestPendingFt8FinalPeriod;
      m_liveAudioTestPendingFt8FinalPeriod = -1;
      m_liveAudioTestAwaitFt8InputCompletion = false;
      m_liveAudioTestFt8InputComplete = false;
      decode (Ft8MtdDecodeCoordinator::Stage::Final, period);
    }
  return {};
}

QString MainWindow::checkLiveAudioTestOutputFaults ()
{
  if (!m_automated_test || !qobject_cast<FixtureSoundOutput *> (m_soundOutput)
      || m_transmitting || m_tune || m_auto || m_tx_when_ready
      || ptt0Timer.isActive () || ptt1Timer.isActive ())
    return tr ("Output fault checks require an idle synthetic output.");

  bool const guiTimerActive = m_guiTimer.isActive ();
  m_guiTimer.stop ();
  auto const savedBeacon = m_beaconTxController;
  QObject scope;
  connect (&scope, &QObject::destroyed, this, [this, guiTimerActive, savedBeacon] {
    m_beaconTxController = savedBeacon;
    m_tx_when_ready = false;
    m_transmitting = false;
    m_tune = false;
    m_auto = false;
    g_iptt = 0;
    ptt1Timer.stop ();
    ptt0Timer.stop ();
    tuneATU_Timer.stop ();
    tuneButtonTimer.stop ();
    m_txEvidenceSession = {};
    m_pendingTxStopReason = TxEvidence::TxStopReason::NormalEnd;
    ui->autoButton->setChecked (false);
    ui->tuneButton->setChecked (false);
    if (guiTimerActive) m_guiTimer.start (100);
  });
  int stopRequests {0};
  int pttReleaseCallbacks {0};
  connect (this, &MainWindow::endTransmitMessage, &scope,
           [&stopRequests] {++stopRequests;});
  connect (&ptt0Timer, &QTimer::timeout, &scope,
           [&pttReleaseCallbacks] {++pttReleaseCallbacks;});

  auto deliver = [this] (TxEvidence::TxOutputError const& fault,
                         bool expectDialog, bool expectStopped) -> QString {
    QEventLoop loop;
    QTimer dialogPoll;
    QTimer deadline;
    deadline.setSingleShot (true);
    QString failure;
    bool delivered {false};
    bool sawDialog {false};
    auto checkDialog = [&] {
      auto * box = qobject_cast<QMessageBox *> (QApplication::activeModalWidget ());
      if (!box || box->informativeText () != fault.message) return;
      sawDialog = true;
      if (!expectDialog)
        failure = tr ("A stale output fault opened a dialog.");
      else if (expectStopped
               && (m_transmitting || m_tune || m_auto || m_tx_when_ready
                   || ptt1Timer.isActive () || tuneATU_Timer.isActive ()
                   || m_txEvidenceSession.isValid () || g_iptt != 0))
        failure = tr ("Output fault cleanup did not precede its dialog.");
      else if (!expectStopped && !m_transmitting)
        failure = tr ("A timed output underrun stopped transmission.");
      box->accept ();
      loop.quit ();
    };
    connect (&dialogPoll, &QTimer::timeout, &loop, checkDialog);
    connect (&deadline, &QTimer::timeout, &loop, [&] {
      failure = tr ("Timed out while delivering an output fault.");
      checkDialog ();
      if (QApplication::activeModalWidget ()) QCoreApplication::exit (1);
      loop.quit ();
    });
    connect (m_soundOutput, &AudioOutputSink::error, &loop,
             [&] (TxEvidence::TxOutputError const& received) {
      if (received.message != fault.message) return;
      delivered = true;
      if (!expectDialog) loop.quit ();
    }, Qt::QueuedConnection);
    auto * output = m_soundOutput;
    QMetaObject::invokeMethod (output, [output, fault] {
      Q_EMIT output->error (fault);
    }, Qt::QueuedConnection);
    dialogPoll.start (5);
    deadline.start (2000);
    loop.exec ();
    if (failure.isEmpty () && (!delivered || sawDialog != expectDialog))
      failure = tr ("Output fault notification did not follow its expected route.");
    return failure;
  };

  for (auto const& scenario : {QStringLiteral ("pending"), QStringLiteral ("timed"),
                               QStringLiteral ("tune")})
    {
      beginTxEvidenceSession ();
      beginTxEvidenceGeneration ();
      TxEvidence::TxPlaybackContext const context {
        m_txEvidenceSourceSession, m_txEvidenceGeneration};
      m_transmitting = scenario != "pending";
      m_tx_when_ready = scenario == "pending";
      m_tune = scenario == "tune";
      m_auto = !m_tune;
      ui->autoButton->setChecked (m_auto);
      ui->tuneButton->setChecked (m_tune);
      g_iptt = 1;
      if (m_tx_when_ready) ptt1Timer.start (10000);
      if (m_tune) tuneATU_Timer.start (10000);
      auto const stopsBefore = stopRequests;
      auto const releasesBefore = pttReleaseCallbacks;
      TxEvidence::TxOutputError const fault {
        context, TxEvidence::TxBackendError::Fatal,
        QStringLiteral ("Synthetic output fault preflight: ") + scenario};
      auto error = deliver (fault, true, true);
      if (!error.isEmpty ()) return error;
      if (stopRequests != stopsBefore + 1)
        return tr ("A terminal output fault did not request exactly one source stop.");
      error = deliver (fault, false, true);
      if (!error.isEmpty ()) return error;
      if (ptt0Timer.isActive ())
        {
          QEventLoop wait;
          connect (&ptt0Timer, &QTimer::timeout, &wait, &QEventLoop::quit);
          QTimer::singleShot (2000, &wait, &QEventLoop::quit);
          wait.exec ();
        }
      if (stopRequests != stopsBefore + 1 || pttReleaseCallbacks != releasesBefore + 1
          || ptt0Timer.isActive ())
        return tr ("A duplicate output fault repeated or prevented PTT release.");
    }

  beginTxEvidenceSession ();
  beginTxEvidenceGeneration ();
  m_transmitting = true;
  g_iptt = 1;
  TxEvidence::TxPlaybackContext const current {
    m_txEvidenceSourceSession, m_txEvidenceGeneration};
  auto const stopsBefore = stopRequests;
  TxEvidence::TxOutputError fault {current, TxEvidence::TxBackendError::Fatal,
                                  QStringLiteral ("Synthetic stale output fault preflight")};
  fault.context.generation = TxEvidence::TxGeneration {current.generation.value () - 1};
  auto error = deliver (fault, false, false);
  if (!error.isEmpty ()) return error;
  if (!m_transmitting || stopRequests != stopsBefore)
    return tr ("A stale output fault affected the current transmission.");
  fault = {current, TxEvidence::TxBackendError::Underrun,
           QStringLiteral ("Synthetic timed underrun preflight")};
  error = deliver (fault, true, false);
  if (!error.isEmpty ()) return error;
  if (!m_transmitting || stopRequests != stopsBefore)
    return tr ("A timed underrun requested source cancellation.");
  fault = {current, TxEvidence::TxBackendError::Open,
           QStringLiteral ("Synthetic startup output fault preflight")};
  error = deliver (fault, true, true);
  if (!error.isEmpty ()) return error;

  // A delayed source commit may outlive its session while a beacon plan awaits
  // source acceptance; it must remain diagnostic evidence only.
  m_beaconTxController.enterMode (1000);
  m_beaconTxController.setAutoEnabled (true);
  m_beaconTxController.observeUtc (100);
  for (auto const& action : m_beaconTxController.receiveCompleted ())
    if (action.kind == BeaconTx::ActionKind::RequestScheduleProposal)
      {
        BeaconTx::ScheduleProposal proposal;
        proposal.disposition = BeaconTx::Disposition::Transmit;
        m_beaconTxController.proposalDelivered (action.planId, proposal);
      }
  m_beaconTxController.observeUtc (1100);
  m_beaconTxController.txStartRequested ();
  m_beaconTxController.txStartResult (m_beaconTxController.txPlanId (), true);
  if (m_beaconTxController.txLifecycle () != BeaconTx::TxLifecycle::StartRequested)
    return tr ("Unable to stage a pending beacon source commit.");
  TxEvidence::TxStartSnapshot snapshot;
  snapshot.session_id = current.session_id;
  snapshot.generation = current.generation;
  snapshot.mode = QStringLiteral ("WSPR");
  snapshot.sample_rate_hz = TX_SAMPLE_RATE;
  recordTxSourceCommit (snapshot);
  if (m_beaconTxController.txLifecycle () != BeaconTx::TxLifecycle::StartRequested)
    return tr ("A stopped source commit marked a beacon transmission as started.");
  m_beaconTxController = savedBeacon;

  QEventLoop drained;
  QPointer<QEventLoop> drainGuard {&drained};
  QMetaObject::invokeMethod (m_soundOutput, [drainGuard] {
    if (drainGuard) QMetaObject::invokeMethod (drainGuard, "quit", Qt::QueuedConnection);
  }, Qt::QueuedConnection);
  QTimer deadline;
  deadline.setSingleShot (true);
  connect (&deadline, &QTimer::timeout, &drained, &QEventLoop::quit);
  deadline.start (2000);
  drained.exec ();
  if (!deadline.isActive ()) return tr ("Timed out draining synthetic output stop requests.");
  if (ptt0Timer.isActive ())
    {
      QEventLoop wait;
      connect (&ptt0Timer, &QTimer::timeout, &wait, &QEventLoop::quit);
      QTimer::singleShot (2000, &wait, &QEventLoop::quit);
      wait.exec ();
      if (ptt0Timer.isActive ()) return tr ("Timed out releasing synthetic PTT.");
    }
  return {};
}

MainWindow::LiveAudioTestFt8TransmitRequest
MainWindow::startLiveAudioTestFt8Transmit (qint64 targetPeriodStartMs)
{
  if (!m_automated_test || m_mode != QStringLiteral ("FT8"))
    {
      std::cerr << "FT8 TX loopback trigger rejected: automated="
                << m_automated_test << " mode=" << m_mode.toStdString ()
                << std::endl;
      return {};
    }

  if (!m_transmitting)
    {
      g_iptt = 1;
      m_iptt0 = 0;
      guiUpdate ();
    }
  if (!m_transmitting)
    {
      std::cerr << "FT8 TX loopback could not arm transmission: g_iptt="
                << g_iptt << " m_iptt0=" << m_iptt0
                << " message=" << m_currentMessage.toStdString ()
                << " generated_error=" << m_generated_message_error
                << std::endl;
      return {};
    }

  // The fixture has no rig backend, so release the generated waveform at the
  // same seam normally reached after the rig acknowledges PTT.
  m_liveAudioTestFt8StartWindowOpenMs = targetPeriodStartMs;
  m_liveAudioTestFt8StartWindowCloseMs = targetPeriodStartMs + 499;
  m_liveAudioTestFt8StartSessionId = -1;
  m_liveAudioTestFt8StartGeneration = -1;
  m_tx_when_ready = false;
  ptt1Timer.stop ();
  auto const dispatched = startTx2 ();
  m_liveAudioTestFt8StartWindowOpenMs = -1;
  m_liveAudioTestFt8StartWindowCloseMs = -1;
  if (!dispatched)
    {
      return {};
    }
  return {m_liveAudioTestFt8StartSessionId,
          m_liveAudioTestFt8StartGeneration};
}

QString MainWindow::liveAudioTestFt8BackpressureDiagnostics () const
{
  return QString {"degraded=%1 pending_final=%2 backoff_periods=%3 "
                  "next_probe_period=%4 owner=%5 "}
    .arg (m_ft8MtdDecodeCoordinator.degraded ())
    .arg (m_ft8MtdDecodeCoordinator.hasPending ())
    .arg (m_ft8MtdDecodeCoordinator.skippedPeriods ())
    .arg (m_ft8MtdDecodeCoordinator.nextProbePeriod ())
    .arg (static_cast<int> (m_decodeOwner))
    + m_decoderBackend->diagnostics ()
    + QString {" decoder_elapsed_ms=%1 decoder_idle_ms=%2"}
    .arg (decoderDiagnosticElapsedMs ())
    .arg (decoderDiagnosticIdleMs ());
}
#endif

void::MainWindow::fast_decode_done()
{
  if (m_fastDecodePending) return;
  float t,tmax=-99.0;
  dec_data.params.nagain=false;
  dec_data.params.ndiskdat=false;
  for(int i=0; i<100 && m_msg[i][0]; i++) {
    QString message=QString::fromLatin1(m_msg[i], 80);
    m_msg[i][0]=0;
    if(message.length()>80) message=message.left (80);
    if(narg[13]/8==narg[12]) message=message.trimmed().replace("<...>",m_calls);

//Left (Band activity) window
    DecodedText decodedtext {message.replace (QChar::LineFeed, "")};
    if (!m_diskData) m_decodedGridHistory.observe(decodedtext);
    if(!m_bFastDone) {
      ui->decodedTextBrowser->displayDecodedText (decodedtext, m_config.my_callsign (), m_mode, m_config.DXCC (),
         m_logBook, m_currentBandPeriod, m_config.ppfx (), false, false, 0.0, false, -99, "", m_muted);
      if(m_position != 0) ui->decodedTextBrowser->horizontalScrollBar()->setValue(m_position);
    }

    t=message.mid(10,5).toFloat();
    if(t>tmax) {
      tmax=t;
      m_bDecoded=true;
    }
    postDecode (true, decodedtext.string ());
    write_all("Rx",message);

    if(m_mode=="JT9" or m_mode=="MSK144") {
// find and extract any report for myCall
      bool stdMsg = decodedtext.report(m_baseCall,
                    Radio::base_callsign(ui->dxCallEntry->text()), m_rptRcvd);

// extract details and send to PSKreporter
      if (stdMsg) pskPost (decodedtext);
    }
    if (tmax >= 0.0) auto_sequence (decodedtext, ui->sbFtol->value (), ui->sbFtol->value ());
  }
  m_startAnother=m_loopall;
  m_nPick=0;
  ui->DecodeButton->setChecked (false);
  m_bFastDone=false;
}

void MainWindow::failDecoderStartup (QString const& reason)
{
  m_valid = false;
  updateDecodeControls ();
  auto const detail = m_decoderBackend->failureDetail (reason);
  qCritical () << "Decoder startup failed:" << detail;
  Q_EMIT decoderBackendFailed (detail);
  QTimer::singleShot (0, this, SLOT (close ()));
  if (!m_automated_test)
    MessageBox::critical_message (this, tr ("Decoder Error"), detail);
}

void MainWindow::handleDecoderFailure (DecoderBackend::Failure const& failure)
{
  m_bestSP.failRequest ();
  using Kind = DecoderBackend::Failure::Kind;
  // IC8TEM-Claude (18/12, voce 496, revisione): il decoder rilanciato dopo un'uscita da solo che non parte si riprova
  // (5, 15, 60 s) invece di chiudere il programma (widgets/mainwindow_v496.cpp)
  // voce 496 pezzo 4 (IC8TEM: «Spiego cosa fare»): decoder o sua DLL mancante (antivirus): popup, niente riprove
  if (nbmDecoderFileMissing (failure)) return;
  if (nbmDecoderReplacementFailed (failure)) return;
  switch (failure.kind)
    {
    case Kind::StartError:
      if (m_closing || !m_valid) return;
      failDecoderStartup (failure.reason);
      return;
    case Kind::StartExit:
      if (m_closing || !m_valid) return;
      failDecoderStartup (tr ("The decoder exited before completing its startup handshake (code %1).")
                            .arg (failure.code));
      return;
    case Kind::StartTimeout:
      failDecoderStartup (tr ("The decoder did not complete its startup handshake within thirty seconds."));
      return;
    case Kind::HandshakeInvalid:
      failDecoderStartup (tr ("The decoder reported an incompatible or unexpected startup handshake (version %1).")
                            .arg (failure.code));
      return;
    case Kind::HandshakeRefused:
      failDecoderStartup (tr ("The decoder rejected the shared-memory contract: %1.")
                            .arg (failure.reason));
      return;
    case Kind::HandshakeMalformed:
      failDecoderStartup (tr ("The decoder reported a malformed or out-of-order startup handshake."));
      return;
    case Kind::ProcessError:
      if (m_closing || !m_valid) return;
      Q_EMIT decoderBackendFailed (m_decoderBackend->failureDetail (failure.reason));
      subProcessError (failure.program, failure.arguments,
                       m_decoderBackend->failureDetail (failure.reason));
      return;
    case Kind::Exit:
      {
        if (m_closing || !m_valid) return;
        // IC8TEM-Claude (18/12, voce 496, IC8TEM: «Riavvio da solo»): il decoder uscito dopo l'avvio si riavvia,
        // niente piu' messaggio e chiusura del programma (widgets/mainwindow_v496.cpp). Il codice sotto resta per le
        // prove automatiche, che vogliono vedere l'errore
        if (!m_automated_test)
          {
            nbmDecoderExited (failure);
            return;
          }
        auto const failed = subProcessFailed (
          failure.program, failure.arguments, failure.code,
          failure.crashed ? QProcess::CrashExit : QProcess::NormalExit,
          m_decoderBackend->diagnosticsTail ());
        if (!failed && m_valid)
          {
            MessageBox::critical_message (this, tr ("Decoder Error"),
                                          tr ("The decoder subprocess exited unexpectedly."));
          }
        if (m_valid)
          {
            Q_EMIT decoderBackendFailed (
              tr ("jt9 exited unexpectedly with code %1.").arg (failure.code));
            m_valid = false;          // ensures exit if still
                                      // constructing
            QTimer::singleShot (0, this, SLOT (close ()));
          }
      }
      return;
    case Kind::StopFailed:
      MessageBox::critical_message (this, tr ("Decoder Error"),
                                    tr ("The decoder subprocess could not be stopped."));
      m_valid = false;
      QTimer::singleShot (0, this, SLOT (close ()));
      return;
    case Kind::StateUnavailable:
      m_valid = false;
      QTimer::singleShot (0, this, SLOT (close ()));
      return;
    case Kind::Unresponsive:
      requestDecoderRestart ("decoder hard timeout");
      return;
    }
}

DecodeOperatingContext MainWindow::currentDecodeOperatingContext () const
{
  // WAV input is independent of the live period retained across a dial change.
  auto const periodFrequency = !m_diskData && m_freqNominalPeriod ? m_freqNominalPeriod
                                                                 : m_operatingFrequency.rx ();
  auto const periodBand = m_diskData || m_currentBandPeriod.isEmpty ()
    ? m_config.bands ()->find (periodFrequency) : m_currentBandPeriod;
  DecodeOperatingContext context;
  context.mode = m_mode;
  context.specOp = m_specOp;
  context.periodFrequency = periodFrequency;
  context.band = periodBand;
  context.sequenceStart = m_dateTimeSeqStart;
  context.trPeriod = m_TRperiod;
  context.submode = m_nSubMode;
  context.diskData = m_diskData;
  context.multithreadFt8 = m_multithreadFT8;
  context.ft8DecoderStart = m_ft8DecoderStart;
  context.ft8ThreadCount = m_ft8threads;
  context.decodeDepth = m_ndepth;
  context.ft8Cycles = m_nFT8Cycles;
  context.ft8Sensitivity = m_ft8Sensitivity;
  context.ft8RxFrequencySensitivity = m_nFT8RXfSens;
  context.decodeLowFrequency = m_wideGraph->nStartFreq ();
  context.decodeHighFrequency = nbm::decodeband::highHz (m_wideGraph->Fmax ());   // voce 483 (seguito), come nfb
  context.ft8WideDxCallSearch = m_FT8WideDxCallSearch;
  context.hideFt8DuplicateMessages = ui->actionHide_FT8_dupe_messages->isChecked ();
  context.ft8ApEnabled = ui->actionEnable_AP_FT8->isChecked ();
  context.superFox = m_config.superFox ();
  context.myCall = m_config.my_callsign ();
  return context;
}

bool MainWindow::activeDecodeOperatingContextMatchesCurrent () const
{
  return decodeOperatingContextMatchesCurrent (m_activeJt9Decode.context);
}

bool MainWindow::decodeOperatingContextMatchesCurrent (
    DecodeOperatingContext const& context) const
{
  auto current = currentDecodeOperatingContext ();
  current.periodFrequency = m_operatingFrequency.rx ();
  current.band = m_config.bands ()->find (m_operatingFrequency.rx ());
  return context.hasSameDecodeIdentity (current);
}

bool MainWindow::pendingFt8DecodeOperatingContextMatchesCurrent (
    DecodeOperatingContext const& context) const
{
  auto current = currentDecodeOperatingContext ();
  current.periodFrequency = m_operatingFrequency.rx ();
  current.band = m_config.bands ()->find (m_operatingFrequency.rx ());
  return context.hasSameFt8PendingIdentity (current);
}

qint64 MainWindow::currentFt8DecodePeriod () const
{
  auto const periodMs = qMax<qint64> (1, qRound64 (m_TRperiod * 1000.0));
  return nbmDecodeClockMs () / periodMs;
}

// IC8TEM-Claude (9/12, voce 55): orologio della decodifica. Di solito l'ora attuale; durante la
// decodifica di un periodo a cui mancavano blocchi (partita dopo il cambio di periodo) e' riportato
// a 50 ms prima della fine di quel periodo, cosi' le decodifiche ne portano l'ora giusta.
qint64 MainWindow::nbmDecodeClockMs () const
{
  return nbm::clockfix::nowMs () - m_nbmDecodeClockShiftMs;   // voce 2: orologio corretto
}

// IC8TEM-Claude (9/12, voce 55, come JTDX «decodifica comunque con 46 blocchi su 52»): chiamata quando
// il periodo in ricezione e' finito (primo blocco del periodo nuovo, oppure audio arrivato dopo il
// cambio di periodo) senza arrivare al passo della decodifica. Se mancano pochi blocchi li riempie
// di silenzio, li fa passare da dataSink() e cosi' parte la decodifica finale. Vero se e' partita.
bool MainWindow::nbmTryShortPeriodDecode ()
{
  if (m_diskData || !m_monitoring || m_transmitting || m_nbmShortPeriodDecoding) return false;
  if (m_mode != "FT8" && m_mode != "FT4") return false;
  if (m_wav_load_coordinator.isLoading ()) return false;
  auto const epoch = m_receiveConsumer.epoch ();
  if (!epoch || epoch == m_nbmShortDecodedEpoch || !m_nbmEpochAligned) return false;
  if (m_nbmEpochMode != m_mode || m_nbmEpochTRperiod != m_TRperiod) return false;
  auto const periodMs = qMax<qint64> (1, qRound64 (m_TRperiod * 1000.0));
  auto const nowMs = nbm::clockfix::nowMs ();   // voce 2: orologio corretto
  if (nowMs / periodMs != m_nbmEpochPeriodIndex + 1) return false;   // solo il periodo appena finito
  int const step = int (m_FFTSize);
  int const blocks = ShortPeriodDecodePolicy::periodBlocks (int (periodMs), step);
  int const received = m_ihsym;
  if (!ShortPeriodDecodePolicy::decodeAnyway (received, m_hsymStop, blocks)) return false;
  int k = dec_data.params.kin;
  if (k <= 0 || k + (m_hsymStop - received) * step > NTMAX * RX_SAMPLE_RATE) return false;

  m_nbmShortDecodedEpoch = epoch;
  LOG_INFO (QString {"Decodifica con %1/%2 blocchi audio (%3 mancanti riempiti di silenzio, decodifica al blocco %4), %5"}
            .arg (received).arg (blocks).arg (blocks - received).arg (m_hsymStop).arg (m_mode));
  m_nbmDecodeClockShiftMs = nowMs - ((m_nbmEpochPeriodIndex + 1) * periodMs - 50);
  m_nbmShortPeriodDecoding = true;
  for (int guard = 0; m_ihsym < m_hsymStop && guard < 64; ++guard)
    {
      int const next = k + step;
      std::fill (dec_data.d2 + k, dec_data.d2 + next, short {0});
      k = next;
      dec_data.params.kin = k;
      dataSink (k);
    }
  m_nbmShortPeriodDecoding = false;
  m_nbmDecodeClockShiftMs = 0;
  showStatusMessage (tr ("Audio lost: period decoded anyway with %1 of %2 audio blocks "
                         "(missing blocks filled with silence)").arg (received).arg (blocks));
  return true;
}

void MainWindow::beginDecoderInput ()
{
  m_decoderBackend->beginInput ();
}

bool MainWindow::usesFt8MtdFinal () const
{
  auto const standardFinalRequired =
    SpecOp::HOUND == m_specOp && m_config.superFox ();
  return m_mode == "FT8"
    && Ft8MtdDecodeScheduler::supportsBackpressure (
      m_multithreadFT8, standardFinalRequired);
}

int MainWindow::configuredFt8MtdEarlyStageCount () const
{
  Q_ASSERT (usesFt8MtdFinal ());
  if (0 == m_ft8DecoderStart) return 1;
  if (1 == m_ft8DecoderStart) return 2;
  return 0;
}

std::unique_ptr<Ft8MtdDecodeCoordinator::PendingMtdDecode>
MainWindow::capturePendingFt8MtdDecode (qint64 period)
{
  auto pending = std::make_unique<Ft8MtdDecodeCoordinator::PendingMtdDecode> ();
  pending->period = period;
  pending->request = m_decoderBackend->capture ();
  pending->context = currentDecodeOperatingContext ();
#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
  if (m_automated_test)
    {
      auto const captured = ShmemDecoderBackend::describe (*pending->request);
      if (captured.samples)
        Q_EMIT liveAudioTestFt8RequestCaptured (
          captured.params, captured.metadata, captured.samples, pending->period);
    }
#endif
  return pending;
}

void MainWindow::reportFt8BackpressureDecision (
    Ft8MtdDecodeCoordinator::Decision const& decision, qint64 period)
{
  if (decision.enteredDegraded)
    {
      showStatusMessage (tr (
        "FT8 decoding is running behind; early passes are temporarily reduced."));
      qWarning () << "FT8 decoder entered bounded backpressure"
                  << "period:" << period
                  << "backoffPeriods:" << decision.skippedPeriods;
    }
  else if (Ft8MtdDecodeCoordinator::Action::SkipEarly == decision.action)
    {
      qInfo () << "Skipping FT8 early decode during backpressure"
               << "period:" << period
               << "backoffPeriods:" << decision.skippedPeriods
               << "nextProbePeriod:" << m_ft8MtdDecodeCoordinator.nextProbePeriod ();
    }
}

void MainWindow::reportFt8BackpressureRecovery (qint64 period)
{
  showStatusMessage (tr ("FT8 decoding caught up; configured early passes restored."));
  qInfo () << "FT8 decoder recovered from bounded backpressure"
           << "period:" << period;
}

void MainWindow::emitFt8DecoderInvocation (decoder_params_t const& params) const
{
#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
  if (m_automated_test)
    {
      Q_EMIT ft8DecoderInvocation (
        params.lmultift8, params.nmt, params.ndepth & 7,
        params.nft8cycles, params.lft8subpass, params.ndecoderstart,
        params.nzhsym, params.kin, params.nfa, params.nfb);
    }
#else
  Q_UNUSED (params);
#endif
}

MainWindow::DecodePublishResult MainWindow::publishDecodeRequest (
    bool copySamples, Ft8MtdDecodeCoordinator::Stage ft8Stage, qint64 ft8Period)
{
  if (!m_decoderBackend->available () || decoderBusy ())
    {
      return DecodePublishResult::Unavailable;
    }
  if (!copySamples && !m_decoderBackend->retainedAudio ().available)
    {
      return DecodePublishResult::Failed;
    }

  if (!m_freqNominalPeriod)
    {
      m_freqNominalPeriod = m_operatingFrequency.rx ();
      m_currentBandPeriod = m_config.bands ()->find (m_operatingFrequency.rx ());
    }

  if (!beginDecode (DecodeOwner::Jt9))
    {
      return DecodePublishResult::Failed;
    }
  m_activeJt9Decode = {};
  m_activeJt9Decode.context = currentDecodeOperatingContext ();
  m_activeJt9Decode.ft8Stage = ft8Stage;
  m_activeJt9Decode.ft8Period = ft8Period;
  // IC8TEM-Claude (4/12, revisione): il tipo di passata si legge adesso, non a fine decodifica (dec_data.params
  // nel frattempo puo' essere gia' stato riscritto dal tick successivo)
  m_activeJt9Decode.nbmEarlyPass = Ft8MtdDecodeCoordinator::Stage::None != ft8Stage
    ? Ft8MtdDecodeCoordinator::Stage::Final != ft8Stage
    : (m_mode == "FT8" && !m_diskData
       && (dec_data.params.nzhsym == m_earlyDecode || dec_data.params.nzhsym == m_earlyDecode2));
  if (!m_decoderBackend->submit (copySamples ? DecoderBackend::Audio::Current
                                             : DecoderBackend::Audio::Retained))
    {
      logDecoderAbnormalClear ("decode publication failed");
      m_activeJt9Decode = {};
      endDecode (DecodeOwner::Jt9, DecodeEndState::Aborted);
      return DecodePublishResult::Failed;
    }
  m_bestSP.beginRequest ({m_decodeCycleGeneration,
                          static_cast<quint64> (m_decoderBackend->activeRequest ()),
                          m_activeJt9Decode.context});

#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
  if (m_automated_test && Ft8MtdDecodeCoordinator::Stage::None != ft8Stage)
    if (auto const * shmem = dynamic_cast<ShmemDecoderBackend const *> (m_decoderBackend.get ()))
      {
        auto const published = shmem->lastSubmission ();
        Q_EMIT liveAudioTestFt8RequestPublished (
          published.params, published.metadata, published.samples, ft8Period);
      }
#endif
  return DecodePublishResult::Published;
}

MainWindow::DecodePublishResult MainWindow::publishPendingFt8Decode ()
{
  using DrainResult = Ft8MtdDecodeCoordinator::DrainResult;
  using PendingPublishResult = Ft8MtdDecodeCoordinator::PendingPublishResult;

  auto const outcome = m_ft8MtdDecodeCoordinator.drainPending (
    [this] (Ft8MtdDecodeCoordinator::PendingMtdDecode const& pending) {
      return m_monitoring
        && pendingFt8DecodeOperatingContextMatchesCurrent (pending.context);
    },
    [this] (Ft8MtdDecodeCoordinator::PendingMtdDecode const& pending) {
      if (!m_decoderBackend->available ())
        {
          return PendingPublishResult::Unavailable;
        }
      if (!beginDecode (DecodeOwner::Jt9, &pending.request->settings (),
                        &pending.context))
        {
          return PendingPublishResult::Unavailable;
        }
      m_activeJt9Decode = {};
      m_activeJt9Decode.context = pending.context;
      m_activeJt9Decode.ft8Stage = Ft8MtdDecodeCoordinator::Stage::Final;
      m_activeJt9Decode.ft8Period = pending.period;

      if (!m_decoderBackend->submit (*pending.request))
        {
          logDecoderAbnormalClear ("pending FT8 decode publication failed");
          m_activeJt9Decode = {};
          endDecode (DecodeOwner::Jt9, DecodeEndState::Aborted);
          return PendingPublishResult::Failed;
        }

#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
      if (m_automated_test)
        {
          auto const published = ShmemDecoderBackend::describe (*pending.request);
          if (published.samples)
            Q_EMIT liveAudioTestFt8RequestPublished (
              published.params, published.metadata, published.samples, pending.period);
        }
#endif
      emitFt8DecoderInvocation (pending.request->settings ());
      qInfo () << "Published pending FT8 final decode"
               << "period:" << pending.period
               << "request:" << m_decoderBackend->activeRequest ();
      return PendingPublishResult::Published;
    });

  if (DrainResult::Obsolete == outcome.result)
    {
      qInfo () << "Canceling obsolete pending FT8 final decode"
               << "period:" << outcome.period;
      updateDecodeControls ();
    }
  if (outcome.recovered) reportFt8BackpressureRecovery (outcome.period);
  if (DrainResult::Published == outcome.result)
    {
      return DecodePublishResult::Published;
    }
  if (DrainResult::Failed == outcome.result) return DecodePublishResult::Failed;
  return DecodePublishResult::Unavailable;
}

void MainWindow::cancelPendingFt8Decode (QString const& reason)
{
  if (m_ft8MtdDecodeCoordinator.hasPending () || m_ft8MtdDecodeCoordinator.degraded ())
    {
      qInfo () << "Resetting FT8 decode backpressure" << "reason:" << reason;
    }
  m_ft8MtdDecodeCoordinator.cancel ();
  updateDecodeControls ();
}

void MainWindow::requestDecoderRestart (QString const& reason)
{
  if (m_closing || m_decoderBackend->restartInProgress ()) return;
  if (DecodeOwner::Wsprd == m_decodeOwner) return;

  logDecoderAbnormalClear (reason);
  m_decoderBackend->restart ();
}

bool MainWindow::usesJt9Process () const
{
  return "WSPR" != m_mode && "JTTY" != m_mode
    && "MSK144" != m_mode && !m_bFast9;
}

bool MainWindow::beginDecode (
    DecodeOwner owner, decoder_params_t const * diagnosticParams,
    DecodeOperatingContext const * diagnosticContext)
{
  if (DecodeOwner::None == owner || DecodeOwner::None != m_decodeOwner) return false;
  m_decodeOwner = owner;
  Q_EMIT decodeCycleStarted (++m_decodeCycleGeneration);
  if (DecodeOwner::Jt9 == owner)
    {
      beginDecoderDiagnostic (diagnosticParams, diagnosticContext);
    }
  updateDecodeControls ();
  return true;
}

void MainWindow::endDecode (DecodeOwner owner, DecodeEndState state)
{
  if (owner != m_decodeOwner)
    {
      qWarning () << "Ignoring decode completion from a non-owning decoder";
      return;
    }
  if (DecodeOwner::Jt9 == owner)
    {
      finishDecoderDiagnostic ();
    }
  m_decodeOwner = DecodeOwner::None;
  if (DecodeEndState::Completed == state)
    {
      nbmDecodeStatsDone ();
      nbmClockDtDone ();   // voce 476
      Q_EMIT decodeCycleCompleted (m_decodeCycleGeneration);
    }
  else
    {
      Q_EMIT decodeCycleAborted (m_decodeCycleGeneration);
    }
  updateDecodeControls ();
}

void MainWindow::updateDecodeControls ()
{
  auto const backendReady = !usesJt9Process () || m_decoderBackend->ready ();
  auto const enabled = !decoderBusy () && backendReady
    && !m_wav_load_coordinator.isLoading ();
  ui->DecodeButton->setEnabled (enabled && "WSPR" != m_mode
                                && ("FST4W" != m_mode || m_diskData) && "Echo" != m_mode);
  update_wav_file_actions ();
  statusUpdate ();
}

void MainWindow::abortJt9Transaction ()
{
  m_bestSP.failRequest ();
  m_ft8MtdDecodeCoordinator.publicationFailed (
    m_activeJt9Decode.ft8Stage, m_activeJt9Decode.ft8Period);
  m_activeJt9Decode = {};
  m_decoderBackend->abandonDecode ();
  dec_data.params.nagain = false;
  dec_data.params.ndiskdat = false;
  m_nclearave = 0;
  m_RxLog = 0;
  m_nDecodes = 0;
  m_bDecoded = false;
  m_manualDecode = false;
  m_startAnother = false;
  m_loopall = false;
  m_bNoMoreFiles = false;
  ui->DecodeButton->setChecked (false);
  ndecodes_label.setText ("Q65" == m_mode ? "0  0" : "0");
  if (DecodeOwner::Jt9 == m_decodeOwner)
    {
      endDecode (DecodeOwner::Jt9, DecodeEndState::Aborted);
    }
  else updateDecodeControls ();
}

qint64 MainWindow::decoderDiagnosticElapsedMs() const
{
  if(!m_decoderDiagActive || !m_decoderDiagElapsedTimer.isValid()) return -1;
  return m_decoderDiagElapsedTimer.elapsed();
}

qint64 MainWindow::decoderDiagnosticIdleMs() const
{
  if(!m_decoderDiagActive || !m_decoderDiagProgressTimer.isValid()) return -1;
  return m_decoderDiagProgressTimer.elapsed();
}

qint64 MainWindow::decoderRequestDeadlineMs() const
{
  auto const automaticLiveDecode = m_decoderCompletedSinceStart
    && !m_decoderDiagStartNdiskdat
    && m_decoderDiagStartNewdat
    && !m_decoderDiagStartNagain;
  if (automaticLiveDecode && "FT4" == m_decoderDiagStartMode) return 6000;
  if (automaticLiveDecode && "FT8" == m_decoderDiagStartMode) return 10000;

  auto const minimum = m_decoderCompletedSinceStart ? 60000 : 300000;
  return std::max<qint64> (
      minimum, static_cast<qint64> (4.0 * m_decoderDiagStartTRperiod * 1000.0));
}

bool MainWindow::decoderRequestDeadlineExpired() const
{
  auto const idle = decoderDiagnosticIdleMs ();
  return idle >= 0 && idle >= decoderRequestDeadlineMs ();
}

void MainWindow::beginDecoderDiagnostic(
    decoder_params_t const * params, DecodeOperatingContext const * context)
{
  auto const& diagnosticParams = params ? *params : dec_data.params;
  m_decoderDiagActive=true;
  m_decoderDiagActiveSequence=++m_decoderDiagSequence;
  m_decoderDiagElapsedTimer.start();
  m_decoderDiagProgressTimer.start();
  m_decoderDiagStartMode=context ? context->mode : m_mode;
  m_decoderDiagStartTRperiod=context ? context->trPeriod : m_TRperiod;
  m_decoderDiagStartIhsym=params ? diagnosticParams.nzhsym : m_ihsym;
  m_decoderDiagStartHsymStop=params ? diagnosticParams.nzhsym : m_hsymStop;
  m_decoderDiagStartNzhsym=diagnosticParams.nzhsym;
  m_decoderDiagStartNewdat=diagnosticParams.newdat;
  m_decoderDiagStartNagain=diagnosticParams.nagain;
  m_decoderDiagStartNdiskdat=diagnosticParams.ndiskdat;
  m_decoderDiagProgressCount=0;
  m_decoderDiagBusyRequestLogged=false;
  m_decoderDiagOverrunLogged=false;
  m_decoderDiagHardHangLogged=false;
  m_decoderDiagAbnormalClear=false;
}

void MainWindow::markDecoderProgress()
{
  if(m_decoderDiagActive) m_decoderDiagProgressTimer.restart();
}

void MainWindow::logDecoderBusyRequest(QString const& reason)
{
  if(!m_decoderDiagActive || m_decoderDiagBusyRequestLogged) return;

  qWarning() << "Decoder busy; decode request skipped"
             << "reason:" << reason
             << "seq:" << m_decoderDiagActiveSequence
             << "mode:" << m_decoderDiagStartMode
             << "elapsedMs:" << decoderDiagnosticElapsedMs()
             << "currentMode:" << m_mode
             << "currentIhsym:" << m_ihsym
             << "startIhsym:" << m_decoderDiagStartIhsym
             << "hsymStop:" << m_decoderDiagStartHsymStop
             << "nzhsym:" << m_decoderDiagStartNzhsym;
  m_decoderDiagBusyRequestLogged=true;
}

void MainWindow::logDecoderProgress()
{
  if(DecodeOwner::Jt9 != m_decodeOwner || !m_decoderDiagActive) return;

  qint32 progress {0};
  if (m_decoderBackend->activeProgress (progress)
      && progress != m_decoderDiagProgressCount)
    {
      m_decoderDiagProgressCount = progress;
      markDecoderProgress ();
    }

  auto const elapsedMs = decoderDiagnosticElapsedMs();
  if(elapsedMs < 0) return;

  auto const overrunMs = static_cast<qint64>(1.25 * m_decoderDiagStartTRperiod * 1000.0);
  if(!m_decoderDiagOverrunLogged && overrunMs > 0 && elapsedMs >= overrunMs) {
    qWarning() << "Decoder overrun"
               << "seq:" << m_decoderDiagActiveSequence
               << "mode:" << m_decoderDiagStartMode
               << "elapsedMs:" << elapsedMs
               << "thresholdMs:" << overrunMs
               << "TRperiod:" << m_decoderDiagStartTRperiod
               << "currentIhsym:" << m_ihsym
               << "startIhsym:" << m_decoderDiagStartIhsym
               << "hsymStop:" << m_decoderDiagStartHsymStop
               << "nzhsym:" << m_decoderDiagStartNzhsym;
    m_decoderDiagOverrunLogged=true;
  }

  auto const hardHangMs = decoderRequestDeadlineMs ();
  auto const idleMs = decoderDiagnosticIdleMs ();
  if(!m_decoderDiagHardHangLogged && idleMs >= hardHangMs) {
    qWarning() << "Decoder hard-hang candidate"
               << "seq:" << m_decoderDiagActiveSequence
               << "mode:" << m_decoderDiagStartMode
               << "elapsedMs:" << elapsedMs
               << "idleMs:" << idleMs
               << "thresholdMs:" << hardHangMs
               << "TRperiod:" << m_decoderDiagStartTRperiod
               << "currentMode:" << m_mode
               << "currentIhsym:" << m_ihsym
               << "startIhsym:" << m_decoderDiagStartIhsym
               << "hsymStop:" << m_decoderDiagStartHsymStop
               << "nzhsym:" << m_decoderDiagStartNzhsym;
    if (m_decoderBackend->hasPendingOutput ())
      {
        readFromStdout ();
        if (DecodeOwner::Jt9 != m_decodeOwner || !m_decoderDiagActive) return;
        if (!decoderRequestDeadlineExpired ()) return;
      }
    m_decoderDiagHardHangLogged=true;
    requestDecoderRestart ("decoder hard timeout");
  }
}

void MainWindow::logDecoderAbnormalClear(QString const& reason)
{
  if(!m_decoderDiagActive) return;

  qWarning() << "Clearing decoder busy status"
             << "reason:" << reason
             << "seq:" << m_decoderDiagActiveSequence
             << "mode:" << m_decoderDiagStartMode
             << "elapsedMs:" << decoderDiagnosticElapsedMs()
             << "overrunLogged:" << m_decoderDiagOverrunLogged
             << "hardHangLogged:" << m_decoderDiagHardHangLogged
             << "currentMode:" << m_mode
             << "currentIhsym:" << m_ihsym
             << "startIhsym:" << m_decoderDiagStartIhsym
             << "hsymStop:" << m_decoderDiagStartHsymStop
             << "nzhsym:" << m_decoderDiagStartNzhsym;
  m_decoderDiagAbnormalClear=true;
}

void MainWindow::finishDecoderDiagnostic()
{
  if(!m_decoderDiagActive) return;

  auto const now = QDateTime::currentDateTimeUtc();
  auto const elapsedMs = decoderDiagnosticElapsedMs();
  // NBMODES-IC8TEM: solo le decodifiche finali dal vivo misurano il carico
  if (!m_decoderDiagAbnormalClear && m_decoderDiagStartNewdat && !m_decoderDiagStartNdiskdat
      && !m_decoderDiagStartNagain && m_decoderDiagStartIhsym == m_decoderDiagStartHsymStop)
    nbmObserveDecodeTime (m_decoderDiagStartMode, elapsedMs, m_decoderDiagStartTRperiod);
  auto const lastSample = m_decoderDiagLastSampleUtc.value(m_decoderDiagStartMode);
  auto const delayed = m_decoderDiagBusyRequestLogged || m_decoderDiagOverrunLogged || m_decoderDiagHardHangLogged;
  if(!m_decoderDiagAbnormalClear && delayed) {
    qWarning() << "Delayed decoder completed"
               << "seq:" << m_decoderDiagActiveSequence
               << "mode:" << m_decoderDiagStartMode
               << "elapsedMs:" << elapsedMs
               << "decodes:" << m_nDecodes
               << "decoded:" << m_bDecoded
               << "busyRequestLogged:" << m_decoderDiagBusyRequestLogged
               << "overrunLogged:" << m_decoderDiagOverrunLogged
               << "hardHangLogged:" << m_decoderDiagHardHangLogged
               << "TRperiod:" << m_decoderDiagStartTRperiod
               << "currentMode:" << m_mode
               << "currentIhsym:" << m_ihsym
               << "startIhsym:" << m_decoderDiagStartIhsym
               << "hsymStop:" << m_decoderDiagStartHsymStop
               << "nzhsym:" << m_decoderDiagStartNzhsym;
  } else if(!m_decoderDiagAbnormalClear &&
            (!lastSample.isValid() || lastSample.msecsTo(now) >= 5 * 60 * 1000)) {
    qInfo() << "Decoder completion sample"
            << "seq:" << m_decoderDiagActiveSequence
            << "mode:" << m_decoderDiagStartMode
            << "elapsedMs:" << elapsedMs
            << "decodes:" << m_nDecodes
            << "decoded:" << m_bDecoded
            << "TRperiod:" << m_decoderDiagStartTRperiod
            << "currentMode:" << m_mode
            << "currentIhsym:" << m_ihsym
            << "startIhsym:" << m_decoderDiagStartIhsym
            << "hsymStop:" << m_decoderDiagStartHsymStop
            << "nzhsym:" << m_decoderDiagStartNzhsym
            << "newdat:" << m_decoderDiagStartNewdat
            << "nagain:" << m_decoderDiagStartNagain
            << "ndiskdat:" << m_decoderDiagStartNdiskdat;
    m_decoderDiagLastSampleUtc[m_decoderDiagStartMode]=now;
  }

  m_decoderDiagActive=false;
  m_decoderDiagBusyRequestLogged=false;
  m_decoderDiagOverrunLogged=false;
  m_decoderDiagHardHangLogged=false;
  m_decoderDiagAbnormalClear=false;
}

void MainWindow::clearHungDecoderStatus(QString const& reason)
{
  if(DecodeOwner::Jt9 != m_decodeOwner) return;
  recoverDecoderAtBoundary (reason, true);
}

void MainWindow::recoverDecoderAtBoundary (QString const& reason, bool manual)
{
  if (DecodeOwner::Jt9 != m_decodeOwner) return;
  if (!manual && !decoderRequestDeadlineExpired ())
    {
      logDecoderBusyRequest (reason);
      return;
    }
  if (m_decoderBackend->hasPendingOutput ())
    {
      readFromStdout ();
      if (DecodeOwner::Jt9 != m_decodeOwner) return;
    }
  requestDecoderRestart (reason);
}

void MainWindow::finishDecodeUi ()
{
  if (m_mode == "JTTY") {
    ui->DecodeButton->setChecked(false);
    if (m_diskData) m_startAnother = m_loopall;
    update_wav_file_actions();
    return;
  }
  if(m_mode=="Q65") m_wideGraph->drawRed(0,0);
  nbmSuperFoxProbeRead ();   // voce 117: righe SuperFox della prova in FT8 normale
  if ("FST4W" == m_mode)
    {
      if (m_uploadWSPRSpots
          && m_config.is_transceiver_online ()) { // need working rig control
#if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
        uploadTimer.start(QRandomGenerator::global ()->bounded (0, 20000)); // Upload delay
#else
        uploadTimer.start(20000 * qrand()/((double)RAND_MAX + 1.0)); // Upload delay
#endif
      }
    }
  auto tnow = QDateTime::currentDateTimeUtc ();
  double tdone = fmod(double(tnow.time().second()),m_TRperiod);
  int mswait;
  if( tdone < 0.5*m_TRperiod ) {
    mswait = 1000.0 * ( 0.6 * m_TRperiod - tdone );
  } else {
    mswait = 1000.0 * ( 1.6 * m_TRperiod - tdone );
  }
  m_bDecoded=m_nDecodes>0;
  if(!m_diskData and !m_saveAll) {
    if(m_saveDecoded and (m_nDecodes==0)) {
      killFileTimer.start(mswait); //Kill at 3/4 period
    }
  }

  dec_data.params.nagain=0;
  dec_data.params.ndiskdat=0;
  m_nclearave=0;
  ui->DecodeButton->setChecked (false);
  m_RxLog=0;
  if(SpecOp::FOX == m_specOp) {
    houndCallers();
    if(ui->cbWorkDupes->isChecked()) QTimer::singleShot (5000, this, [=] {band_activity_cleared();});
  }
  m_startAnother=m_loopall;
  if(m_bNoMoreFiles) {
    MessageBox::information_message(this, tr("No more files to open."));
    m_bNoMoreFiles=false;
  }

  if((m_mode=="FT4" or m_mode=="FT8")
     and m_latestDecodeTime>=0 and m_ActiveStationsWidget!=NULL) {
    if(!m_diskData and (m_nDecodes==0)) {
      m_latestDecodeTime = (QDateTime::currentMSecsSinceEpoch()/1000) % 86400;
      m_latestDecodeTime =  int(m_latestDecodeTime/m_TRperiod);
      m_latestDecodeTime =  int(m_latestDecodeTime*m_TRperiod);
    }
    ARRL_Digi_Display();  // Update the ARRL_DIGI display
  }

  if(m_mode!="FT8" or dec_data.params.nzhsym==50 or (m_mode=="FT8" and m_multithreadFT8 and (m_hsymStop==dec_data.params.nzhsym))) m_nDecodes=0; //ft8md

  if(m_mode=="Q65" and (m_specOp==SpecOp::NA_VHF or m_specOp==SpecOp::ARRL_DIGI
                        or m_specOp==SpecOp::WW_DIGI or m_specOp==SpecOp::Q65_PILEUP)
                        and (m_ActiveStationsWidget!=NULL or m_specOp==SpecOp::Q65_PILEUP)) {
    refreshPileupList();
  }
}

void MainWindow::refreshPileupList()
{
  // Update the ActiveStations display for Q65 pileup situation...
      int nlist=0;
      int capacity=MaxQ65PileupCallers;
      char list[MaxQ65PileupCallers * Q65_CALLER_ROW_WIDTH];
      char line[Q65_CALLER_ROW_WIDTH];
      list[0]=0;
      auto fname {QDir::toNativeSeparators(m_config.writeable_data_dir().absoluteFilePath("tsil.3q"))};
      get_q3list_(const_cast<char *> (fname.toLatin1().constData()), &m_diskData, &capacity, &nlist,
                  &list[0], (FCL)fname.length(), (FCL)Q65_CALLER_ROW_WIDTH);
      QString t="";
      QString t0="";
      std::fill(m_callers.begin(), m_callers.end(), QString {});
      for(int i=0; i<qMin(nlist, MaxQ65PileupCallers); i++) {
        memcpy(line,&list[Q65_CALLER_ROW_WIDTH*i],sizeof line);

        // Callsign is at offset 11 (6 chars); the final byte is the otherwise-unused terminating char(0), repurposed here for '#'.
        QString const call = QString::fromLatin1(line + 11, 6).trimmed ();
        if (m_q65PileupCopiedCallers.contains (call)) {
          line[Q65_CALLER_ROW_WIDTH - 1] = '#';
        }

        t0=QString::fromLatin1(line, sizeof line)+"\n";
        m_callers[i]=t0;
        t+=t0;
      }
      nbmShowPileup (t.split ('\n'));   // NBMODES (D3): anche nella scheda Q65 Pile-up
      if (!m_ActiveStationsWidget) return;
      m_ActiveStationsWidget->setClickOK(false);
      m_ActiveStationsWidget->displayRecentStations(ActiveStations::DisplayMode::Q65Pileup,t);
      m_ActiveStationsWidget->setClickOK(true);
}



void MainWindow::queueActiveWindowHound2(QString line) {
  // Active Window shows what's going on outside of current F/H display rules (calling below 1000Hz e.g.)
  // TODO should we allow calling a station that's calling another station, not us?
  if (m_mode == "FT8" and m_specOp == SpecOp::FOX) {
    // process the line to get the callsign
    QStringList w = line.split(' ', SkipEmptyParts);
    // make sure our call is the first in the list, or the station is CQing (not a directed CQ)
    if  ( (w.size() > 7) &&
          (w[5] == m_config.my_callsign() || w[5] == "<"+m_config.my_callsign()+">" || w[5]=="CQ") &&
          ( w[7].contains(MainWindow::grid_regexp) || w[7].contains(MainWindow::non_r_db_regexp) )){
      QString caller = w[6];
      QString grid = "";
      QString db = w[1];
      int db_i = w[1].toInt();
      db = (db_i >=0 ? "+":"") + QStringLiteral("%1").arg(db_i, (db_i >=0 ? 2:3), 10, QLatin1Char('0')); // +00, -01 etc.
      // houndcall rpt grid
      if (w[7].contains(MainWindow::grid_regexp)) grid = w[7];
      if (w[7].contains(MainWindow::non_r_db_regexp)) {
        LOG_INFO(QString("ActiveStations Window click: %1 called with signal report %2").arg(caller).arg(w[7]));
      }
      if (caller.length() > 2) {
        // make sure it's not already in the queue
        for ( QString hs : m_houndQueue) {
          if (hs.startsWith(caller)) {
            //LOG_INFO(QString("ActiveStations Window click: %1 already in queue. Skipping").arg(hs));
            return;
          }
        }
        // make sure caller is not in fox queue either
        if(m_foxQSOinProgress.contains(caller)) {
          //LOG_INFO(QString("ActiveStations Window click: %1 already in progress. Skipping").arg(caller));
          return;
        }

        QString caller_rpt = (caller+"            ").mid(0,12)+db;
        if (m_houndQueue.count() < MAX_HOUNDS_IN_QUEUE) {
          // add it to the queue
          m_houndQueue.enqueue(caller_rpt + " " + grid);
          refreshHoundQueueDisplay();
          // TODO: remove from active stations window too?
        }
        removeHoundFromCallingList(caller);
      }
    } else {
      LOG_INFO(QString("ActiveStations Window click: skipping %1").arg(line));
    }
  }
}

void MainWindow::callSandP2(int n)
{
  setBestSPArmed (false);
  QScopedValueRollback<bool> selectionContext {m_bDoubleClicked};
  m_specOp=m_config.special_op_id();
  bool bCtrl = (n<0);
  n=qAbs(n)-1;
  if(n<0) return;
  QStringList w;
  if(m_mode=="Q65" and m_specOp==SpecOp::Q65_PILEUP) {
    if(n>=MaxQ65PileupCallers) return;
    // This code is for 6m EME DXpedition operator
    w=m_callers[n].split(' ', SkipEmptyParts);
    if(w.size() < 4) return;
    m_deCall=w[2];
    if(bCtrl) {
      // Remove this call from q3list.
      auto const fname = QDir::toNativeSeparators(m_config.writeable_data_dir().absoluteFilePath("tsil.3q")).toLatin1();
      rm_q3list_(const_cast<char *>(fname.constData()),
                  const_cast<char *> (m_deCall.toLatin1().constData()), fname.size(), m_deCall.size());
      refreshPileupList();
      return;
    }
    cancelAutomaticCQSelection ();
    m_deGrid=w[3];
    m_bDoubleClicked=true;
    m_txFirst=true;
    setDXInfo(m_deCall, m_deGrid);
    ui->txFirstCheckBox->setChecked(m_txFirst);
    genStdMsgs("-22");
    setTxMsg(3);
    if (!ui->autoButton->isChecked()) ui->autoButton->click(); // Enable Tx
    if(m_transmitting) m_restart=true;
    return;
  }
  if(n>=int(m_ready2call.size())) return;
  if(m_mode!="Q65" and m_ready2call[n]=="") return;
  w=m_ready2call[n].split(' ', SkipEmptyParts);

  bool frequency_changed = false;
  if(m_mode=="Q65") {
    if(w.size() < 7) return;
    if(!bCtrl) {                          //Do not reset m_operatingFrequency.rx () if CTRL was down
      double kHz=w[1].toDouble();
      int nMHz=m_operatingFrequency.rx ()/1000000;
      frequency_changed = requestNominalFrequencyChange (
        (nMHz*1000 + kHz)* 1000, FrequencyRequestOrigin::User);
    }
    applyQ65StationSelection ({w[4], w[5], w[3], w[2], w[6]=="0"});
  } else {
    if(w.size() < 6) return;
    cancelAutomaticCQSelection ();
    m_deCall=w[0];
    m_deGrid=w[1];
    ui->RxFreqSpinBox->setValue(w[4].toInt());
    m_txFirst = (w[5]=="0");
    if(w[3].left(2)=="30") {
      ui->sbTR->setValue(30);
    } else {
      ui->sbTR->setValue(60);
    }
    if(w[3].right(1)=="A") ui->sbSubmode->setValue(0);
    if(w[3].right(1)=="B") ui->sbSubmode->setValue(1);
    if(w[3].right(1)=="C") ui->sbSubmode->setValue(2);
    if(w[3].right(1)=="D") ui->sbSubmode->setValue(3);
    if(w[3].right(1)=="E") ui->sbSubmode->setValue(4);
    if(w[3].right(1)=="F") ui->sbSubmode->setValue(5);
    m_bDoubleClicked=true;
    setDXInfo(m_deCall, m_deGrid);
    genStdMsgs(w[3]);
    setTxMsg(1);
    ui->txFirstCheckBox->setChecked(m_txFirst);
  }
  static qint64 ms0=0;
  qint64 ms=QDateTime::currentMSecsSinceEpoch();
  if(SpecOp::NONE==m_specOp) {
    if(ui->autoButton->isChecked()) {
      if((ms-ms0)>500) ui->autoButton->click(); // Disable Tx on single click
    } else if((ms-ms0)<=500) {
      ui->autoButton->click(); // Enable Tx again, on double click
    }
    if(m_mode=="Q65" && m_ActiveStationsWidget!=NULL) {
      if (frequency_changed || (bCtrl && reapplyCurrentRigFrequencyCorrection ()))
        {
          setXIT (ui->TxFreqSpinBox->value ());
        }
    }
  } else {
    if(ui->autoButton->isChecked()) {
      if((ms-ms0)<=500) ui->autoButton->click(); // Disable Tx on double click
    } else if((ms-ms0)>500) {
      ui->autoButton->click(); // Enable Tx on single click
    }
  }
  ms0=ms;
  if(m_transmitting) m_restart=true;
}

void MainWindow::applyQ65StationSelection (Q65StationSelection const& selection)
{
  QScopedValueRollback<bool> selectionContext {m_bDoubleClicked};
  cancelAutomaticCQSelection ();
  m_deCall=selection.call;
  m_deGrid=selection.grid;
  m_txFirst=selection.txFirst;
  ui->sbTR->setValue (selection.submode.startsWith ("30") ? 30 : 60);
  auto const submode = QString {"ABCDEF"}.indexOf (selection.submode.right (1));
  if (submode >= 0) ui->sbSubmode->setValue (submode);

  m_bDoubleClicked=true;
  setDXInfo(m_deCall, m_deGrid);
  ui->rptSpinBox->setValue(selection.report.toInt());
  genStdMsgs(selection.report);
  setTxMsg(1);
  ui->txFirstCheckBox->setChecked(m_txFirst);
}

void MainWindow::qmapCallSandP(QMapDecodeRecord const& record, bool doubleClick)
{
  if (m_mode!="Q65" || SpecOp::NONE!=m_specOp
      || !LiveCQ::isValidCallsign (record.callsign)) return;

  auto const clickPolicy = qmapClickPolicy (
    doubleClick, false, ui->autoButton->isChecked (), m_transmitting);
  if (clickPolicy.disarmBeforeQsy) {
    ui->autoButton->click();
  }

  int nMHz=m_operatingFrequency.rx ()/1000000;
  Frequency const frequency = (nMHz*1000 + record.scheduledFrequencyKHz)*1000;
  bool const frequency_changed = requestNominalFrequencyChange (
    frequency, FrequencyRequestOrigin::User);
  auto const completedClickPolicy = qmapClickPolicy (
    doubleClick, frequency_changed, ui->autoButton->isChecked (), m_transmitting);
  QString submode=record.submode;
  int odd=0;
  if(submode.left(2)=="30" and (record.secondsSinceMidnight%60)==0) odd=1;
  if(submode.left(2)=="60" and (record.secondsSinceMidnight%120)==0) odd=1;
  auto grid = record.grid;
  if(grid.isEmpty ()) grid = m_EMECall.value (record.callsign).grid4;
  applyQ65StationSelection ({record.callsign, grid, submode,
                             QString::number (record.snr), odd==0});

  if (frequency_changed) setXIT(ui->TxFreqSpinBox->value());

  if(completedClickPolicy.enableAutoTx) {
    if(!ui->autoButton->isChecked()) ui->autoButton->click();
  } else if(completedClickPolicy.disableAutoTx && ui->autoButton->isChecked()) {
    // Never carry an active transmission over to a newly selected station.
    ui->autoButton->click();
  }
  if(completedClickPolicy.restartTransmission) m_restart=true;
}

void MainWindow::activeWorked(QString call, QString band)
{
  auto& activeCall = m_activeCall[call];
  QByteArray ba=activeCall.bands.toLatin1().leftJustified(7, '.');
  if(band=="160m") ba[0]='a';
  if(band=="80m")  ba[1]='b';
  if(band=="40m")  ba[2]='c';
  if(band=="20m")  ba[3]='d';
  if(band=="15m")  ba[4]='e';
  if(band=="10m")  ba[5]='f';
  if(band=="6m")   ba[6]='g';
  activeCall.bands=QString::fromLatin1(ba);
}

bool MainWindow::handleDecoderOutput (DecoderBackend::Output const& output,
                                      bool& decodeCompleted)
{
  using Kind = DecoderBackend::Output::Kind;
  if (Kind::Rejected == output.kind)
    {
      if (DecodeOwner::Jt9 == m_decodeOwner && output.current)
        {
          m_bestSP.failRequest ();
          qCritical () << "Decoder request rejected"
                       << "request:" << output.request << output.text.trimmed ();
        }
      return true;
    }
  if (Kind::Record == output.kind)
    {
      if (DecodeOwner::Jt9 != m_decodeOwner || !output.current)
        {
          return true;
        }
      markDecoderProgress ();
      if (!m_activeJt9Decode.obsolete
          && !activeDecodeOperatingContextMatchesCurrent ())
        {
          m_activeJt9Decode.obsolete = true;
          setBestSPArmed (false);
          qInfo () << "Discarding obsolete decoder output"
                   << "request:" << output.request;
        }
      return m_activeJt9Decode.obsolete;
    }

  if (Kind::Unframed == output.kind || Kind::MalformedBoundary == output.kind)
    {
      qWarning () << "Ignoring malformed or unframed decoder output:"
                  << output.text.trimmed ();
      if (Kind::MalformedBoundary == output.kind)
        {
          if (m_decoderBackend->ready ()
              && DecodeOwner::Jt9 == m_decodeOwner)
            {
              requestDecoderRestart ("malformed decoder output frame");
            }
        }
      else
        {
          markDecoderProgress ();
        }
      return true;
    }

  if (Kind::CycleStarted == output.kind)
    {
      auto const authoritative = m_decoderBackend->ready ()
        && DecodeOwner::Jt9 == m_decodeOwner
        && output.current;
      if (!authoritative)
        {
          qWarning () << "Quarantining stale decoder output"
                      << "request:" << output.request
                      << "activeRequest:" << m_decoderBackend->activeRequest ();
          if (m_decoderBackend->ready ()
              && DecodeOwner::Jt9 == m_decodeOwner)
            {
              requestDecoderRestart ("decoder output generation mismatch");
            }
        }
      else
        {
          markDecoderProgress ();
        }
      return true;
    }

  auto const authoritative = DecodeOwner::Jt9 == m_decodeOwner
    && output.current;
  if (!authoritative)
    {
      qWarning () << "Ignoring stale decoder completion"
                  << "request:" << output.request;
      return true;
    }

  if (!m_activeJt9Decode.obsolete
      && !activeDecodeOperatingContextMatchesCurrent ())
    {
      m_activeJt9Decode.obsolete = true;
      setBestSPArmed (false);
      qInfo () << "Discarding obsolete decoder completion"
               << "request:" << output.request;
    }

  if (Kind::CycleLost == output.kind)
    {
      requestDecoderRestart ("matching decoder completion could not be consumed");
      return true;
    }

  if (!m_activeJt9Decode.obsolete)
    {
      m_bDecoded = output.counts.decoded > 0;
      auto const& context = m_activeJt9Decode.context;
      if(context.mode=="Q65") {
        auto const n0 = output.counts.average / 1000;
        auto const n1 = output.counts.average % 1000;
        ndecodes_label.setText(QString {"%1  %2"}.arg (n0).arg (n1));
      } else if(m_nDecodes==0 && !(context.multithreadFt8 && context.diskData)) {
        ndecodes_label.setText("0");
      }
    }
  decodeCompleted = true;
  return true;
}

void MainWindow::readFromStdout()                             //readFromStdout
{
  bool decodeCompleted {false};
  quint64 completedRequest {0};
  auto const decodeContext = m_activeJt9Decode.context;
  bool bDisplayPoints = false;
  QString all_decodes;
  if(m_ActiveStationsWidget!=NULL) {
    bDisplayPoints=(decodeContext.mode=="FT4" or decodeContext.mode=="FT8") and
      (decodeContext.specOp==SpecOp::ARRL_DIGI or m_ActiveStationsWidget->isVisible());
  }
  extern bool no_a7_decodes;
  extern QString earlyDecodes;
  DecodeOutputPlan::PreparationContext preparationContext;
  preparationContext.mode = decodeContext.mode;
  preparationContext.specOp = decodeContext.specOp;
  preparationContext.myCall = decodeContext.myCall;
  preparationContext.qsyEnabled = ui->actionEnable_QSY_Popups->isChecked() || m_qsymonitorWidget;
  preparationContext.activeStationsAvailable = m_ActiveStationsWidget != nullptr;
  preparationContext.activeStationsWantedOnly = m_ActiveStationsWidget && m_ActiveStationsWidget->wantedOnly();
  preparationContext.displayPoints = bDisplayPoints;
  preparationContext.noOwnCall = ui->cbNoOwnCall->isChecked ();
  preparationContext.diskData = decodeContext.diskData;
  preparationContext.noA7Decodes = no_a7_decodes;
  preparationContext.multithreadFt8 = decodeContext.multithreadFt8;
  preparationContext.ft8DecoderStart = decodeContext.ft8DecoderStart;
  preparationContext.nominalFrequency = decodeContext.periodFrequency;
  preparationContext.reduceFalseDecodes = ui->actionReduce_false_decodes->isChecked();
  m_decoderBackend->deliverOutput (
    [this, &all_decodes, &preparationContext, &decodeCompleted, &completedRequest,
     &decodeContext, bDisplayPoints]
    (DecoderBackend::Output const& output) {
    if (handleDecoderOutput (output, decodeCompleted))
      {
        if (decodeCompleted && output.current
            && output.kind == DecoderBackend::Output::Kind::CycleFinished)
          completedRequest = static_cast<quint64> (output.request);
        return;
      }
    filtered = false;
    ignored = false;
    m_muted = false;
    auto const raw_line = output.text;
    // D9: ogni riga del decoder (anche quelle che i filtri poi nascondono) vale come "gia' vista" per la fase
    // tardiva, che altrimenti la ripresenterebbe come nuova (registro del 1/12 sera: 657 "nuove" in 72 periodi)
    // IC8TEM-Claude (5/12, filtro a priori, revisione): una riga a priori si segna solo se non viene trattenuta
    // (sotto): una trattenuta deve restare "nuova" per la fase tardiva, che cosi' puo' confermarla ridecodificandola
    QString lateNote;
    if (decodeContext.mode == "FT8" || decodeContext.mode == "FT4")
      {
        auto const t = QString::fromUtf8 (raw_line);
        int const p = t.indexOf (decodeContext.mode == "FT4" ? QStringLiteral (" + ") : QStringLiteral (" ~ "));
        if (p > 0) lateNote = t.mid (p + 3);
      }
    bool const lateNoteAfterAp = !lateNote.isEmpty () && m_nbmApf && !decodeContext.diskData
      && !nbm::apTagOf (lateNote).isEmpty ();
    if (!lateNote.isEmpty () && !lateNoteAfterAp) nbmLateNoteDecode (lateNote);
#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
    Q_EMIT decoderOutputLine (raw_line);
#endif
    // earlyDecodes grows as lines are displayed within this batch
    preparationContext.earlyDecodes = earlyDecodes;
    auto const prepared = DecodeOutputPlan::prepareLine (raw_line, preparationContext);
    // IC8TEM-Claude (5/12, filtro a priori): decodifica a priori non ancora confermata (PSKReporter o ripetizione):
    // solo ALL.TXT; niente Attivita' di banda, Frequenza Rx, auto-sequenza, Auto CQ, Multi Answer, liste e spot.
    // Revisione: prima delle azioni sulla riga grezza, cosi' non arriva nemmeno a Stazioni attive (Fox) ne' al popup QSY
    // IC8TEM-Claude (12/12, voce 397 C5, IC8TEM: «Decodifica più leggera»): DecodedText (regex e pack77 in Fortran)
    // si costruiva qui e di nuovo poco sotto (decodedtext0) con lo stesso testo; ora una volta sola e si riusa
    std::optional<DecodedText> decodedOriginalText;
    if (prepared.disposition == DecodeOutputPlan::LineDisposition::Decode)
      decodedOriginalText.emplace (prepared.decodedOriginal);
    if (prepared.disposition == DecodeOutputPlan::LineDisposition::Decode
        && nbmApFilterHold (QString::fromUtf8 (raw_line), *decodedOriginalText, decodeContext, false))
      {
        for (auto const& action : prepared.actions)
          if (action.kind == DecodeOutputPlan::ActionKind::WriteAll) write_all ("Rx", action.text, &decodeContext);
        return;
      }
    if (lateNoteAfterAp) nbmLateNoteDecode (lateNote);

    bool updateArrlActivity = false;
    // Apply raw-line actions before terminal dispositions; accepted-line
    // persistence actions run only after Ignore and Finish are handled.
    for (auto const& action : prepared.actions) {
      if (action.kind == DecodeOutputPlan::ActionKind::ShowQsyMessage) {
        showQSYMessage (action.text);
      } else if (action.kind == DecodeOutputPlan::ActionKind::AccumulateFoxActivity) {
        all_decodes.append (action.text);
      } else if (action.kind == DecodeOutputPlan::ActionKind::UpdateArrlActivity) {
        updateArrlActivity = true;
      }
    }
    if (prepared.disposition != DecodeOutputPlan::LineDisposition::Decode) return;

    auto line_read = prepared.normalizedLine;
    bool haveFSpread = prepared.haveFrequencySpread;
    bool block_right_display {false};
    float fSpread = prepared.frequencySpread;
    QString const message0 = prepared.decodedOriginal;
    DecodedText& decodedtext0 = *decodedOriginalText;
    DecodedText const& decodedtext {prepared.logicMessage};
    auto const classification = classifyDecode (decodedtext, decodeContext.mode, decodeContext.band,
                                                 m_logBook, &m_config.lotw_users ());
    m_bestSP.observe ({m_decodeCycleGeneration, static_cast<quint64> (output.request), decodeContext},
                       decodedtext0);
    if (!decodeContext.diskData) nbmNotifyBeep (decodedtext0, classification.highlights);
    // IC8TEM-Claude (9/12, voce 34): notifica del desktop per DXCC ATNO / nuovo sulla banda (spenta di serie)
    if (!decodeContext.diskData) nbm::dxccDesktopAlert (classification, decodeContext.band, m_logBook, this);
    bool const deferCQSelection = m_bestSP.armed () && decodeContext.mode == "FT4"
      && decodedtext0.isStandardMessage () && parseDecodedMessage (decodedtext0.message ()).cq;
    if (!decodeContext.diskData) m_decodedGridHistory.observe(decodedtext0);
    Q_EMIT decodedMessageProcessed (decodedtext.message ().simplified ());
    // IC8TEM-Claude (12/12, voce 396, registri di IW2DNI): il doppio ascolto confronta le righe dell'SDR con quelle
    // della radio PRIMA dei filtri: le righe nascoste (gia' lavorati, continenti, Filtri) prima non si annotavano e
    // la copia dell'SDR risultava «solo S» (362 su 368 il 12/12). Con le parentesi dei nominativi in hash e il periodo.
    nbmNoteRadioDecode (decodedtext.string ().left (6), decodedtext.message0 ());
    nbmDivNoteRadio (decodedtext);   // voce 450: contatori S+R / solo S / solo R, col dB della radio

    if (m_mode=="Q65" && m_specOp==SpecOp::Q65_PILEUP) {
      auto const fields = parseDecodedMessage (decodedtext.message ());

      // Keep the Active Stations '#' indication current: a later decode from the same caller without '#' removes it.
      if (!fields.sender.isEmpty ()) {
        if (raw_line.trimmed ().endsWith ('#')) {
          m_q65PileupCopiedCallers.insert (fields.sender);
        } else {
          m_q65PileupCopiedCallers.remove (fields.sender);
        }
      }

      auto const dx_base_call = Radio::base_callsign (ui->dxCallEntry->text ());
      if (!dx_base_call.isEmpty () && fields.sender == dx_base_call) {
        m_q65PileupCopiedLastRxCall = dx_base_call;
      }
    }

    {
    bool const bAvgMsg = prepared.averaged;

    for (auto const& action : prepared.actions) {
      if (action.kind == DecodeOutputPlan::ActionKind::IncrementDecodeCount) {
        m_nDecodes += 1;
        if(decodeContext.mode!="Q65") ndecodes_label.setText(QString::number(m_nDecodes));
      } else if (action.kind == DecodeOutputPlan::ActionKind::WriteAll) {
        write_all("Rx", action.text, &decodeContext);
      } else if (action.kind == DecodeOutputPlan::ActionKind::UploadWsprSpot) {
        uploadWSPRSpots (true, action.text);
      }
    }

      applyExperimentalFT8Filter(decodedtext, filtered);

      processFoxSignals(decodedtext);
      nbmHoundAutoObserve (decodedtext0, decodeContext.diskData);   // voce 7: Hound automatico
      if (!decodeContext.diskData && !deferCQSelection
          && !(m_mode == "FT8" && m_specOp == SpecOp::FOX)
          && processWaitReplyCall(decodedtext0, DecodedMessageReaction::WaitDecodeSource::SlowDecoder,
                                  &block_right_display)
             == DecodedMessageReaction::ReactionDisposition::IgnoreDecode) return;

//Left (Band activity) window
      if(!bAvgMsg) {
        if(m_mode=="FT8" and SpecOp::FOX == m_specOp) {
          if(!m_bDisplayedOnce) {
            // This hack sets the font.  Surely there's a better way!
            DecodedText dt{"."};
            ui->decodedTextBrowser->displayDecodedText (dt, m_config.my_callsign (), m_mode, m_config.DXCC (),
                m_logBook, nominalRxBand (), m_config.ppfx ());
            m_bDisplayedOnce=true;
          }
        } else {

#ifdef FOX_OTP
          // remove verifications that are done
          QMutableListIterator < FoxVerifier * > it(m_verifications);
          while (it.hasNext()) {
            if (it.next()->finished()) {
              it.remove();
            }
          }
#endif
          DecodedText decodedtext1=decodedtext0;
          if (updateArrlActivity) {
            ARRL_Digi_Update(decodedtext1);
          }

          processSFoxVerification(decodedtext0, filtered);

        QString text = decodedtext.string().replace("<", "").replace(">", "");


        nbmCallArmCollect (decodedtext);    // voce 90: aggancio del nominativo, PRIMA dei filtri
        nbmDecodeStatsLine (decodedtext);   // NBMODES (30/11): nel conto anche le righe filtrate o nascoste
        nbmClockDtLine (decodedtext);   // IC8TEM-Claude (17/12, voce 476): DT delle righe affidabili per l'orologio
        nbmTxGapNote (decodedtext);   // IC8TEM-Claude (10/12, voce 181): frequenze occupate, anche dalle righe nascoste
        if (!applyFiltering(decodedtext, filtered, &classification)) return;
        nbmSnrTrendNote (decodedtext);   // IC8TEM-Claude (10/12, voce 182): andamento dell'SNR (solo con MA o Caccia accese)
        if (!filtered) nbmHuntCollect (decodedtext);   // Caccia W&P+: i CQ del periodo
        if (!filtered) nbmMissedCqNote (decodedtext);   // voce 183, solo a finestra aperta (controllo dentro)
        if (!filtered) nbmWantedCollect (decodedtext);   // voce 6: CQ dei Ricercati
        nbmMaCollect (decodedtext);                     // Multi Answer e W2: chi mi chiama
        nbmWeakRr73Collect (decodedtext);               // voce 237: il debole ha chiuso -> niente RR73 in piu'


        // insert blank line, but only if not filtered and no decodes
        int ntime=6;
        if (decodeContext.trPeriod>=60) ntime=4;
        if ((m_config.insert_blank () or m_config.alert_Enabled()) && (line_read.left(ntime) != m_tBlankLine) && message0.left(4).contains(four_digit_regexp) && !decodeContext.diskData) {
          ui->decodedTextBrowser->new_period ();
          if (m_specOp == SpecOp::FOX and m_ActiveStationsWidget != NULL && m_config.insert_blank ()) { // clear the ActiveStations window
            m_ActiveStationsWidget->clearStations();
            m_ActiveStationsWidget->displayRecentStations(ActiveStations::DisplayMode::Fox, "");
          }
          if (SpecOp::FOX != m_specOp && (!filtered or m_config.filters_for_Wait_and_Pounce_only()) && m_config.insert_blank ()) {
            QString band;
            if(((QDateTime::currentMSecsSinceEpoch() / 1000 - m_secBandChanged) > 4*int(m_TRperiod)/4) or m_displayBand) {
              band = ' ' + decodeContext.band;
            }
            if (m_config.insert_blank ()) {
              if (ui->actionUse_Dark_Style->isChecked()) {
                if (m_config.detailed_blank()) {
                  if (m_config.DXCC()) {
                    ui->decodedTextBrowser->insertText(("------ " + decodeContext.sequenceStart.toString("yyyy-MM-dd - hh:mm:ss' UTC - '") + decodeContext.band + " - " + decodeContext.mode + " ------"), "#a2a2a2", "#000000");
                  } else {
                    ui->decodedTextBrowser->insertText(("------ " + decodeContext.sequenceStart.toString("yyyy-MM-dd - hh:mm:ss' UTC - '") + decodeContext.band + " - " + decodeContext.mode), "#a2a2a2", "#000000");
                  }
                } else {
                  ui->decodedTextBrowser->insertText(band.rightJustified(40, '-'), "#a2a2a2", "#000000");
                }
              } else {
                if (m_config.detailed_blank()) {
                  if (m_config.DXCC()) {
                    ui->decodedTextBrowser->insertLineSpacer ("------ " + decodeContext.sequenceStart.toString("yyyy-MM-dd - hh:mm:ss' UTC - '") + decodeContext.band + " - " + decodeContext.mode + " ------");
                  } else {
                    ui->decodedTextBrowser->insertLineSpacer ("------ " + decodeContext.sequenceStart.toString("yyyy-MM-dd - hh:mm:ss' UTC - '") + decodeContext.band + " - " + decodeContext.mode);
                  }
                } else {
                  ui->decodedTextBrowser->insertLineSpacer (band.rightJustified  (40, '-'));
                }
              }
            }
            m_tBlankLine = line_read.left(ntime);
          }
        }

        // SuperHound label
        processSuperHoundVerification(decodedtext0);

        // show distance and bearing
        if (DecodeOutputPlan::shouldDisplayLeft(bAvgMsg, decodeContext.mode,
                                                decodeContext.specOp, filtered,
                                                m_config.filters_for_Wait_and_Pounce_only())) {
          QString distance = calculateDistanceAndBearing(decodedtext);
          displayDecodedTextLine(decodedtext1, line_read, distance, haveFSpread, fSpread, bDisplayPoints, classification);
          if(m_position != 0) ui->decodedTextBrowser->horizontalScrollBar()->setValue(m_position);
        }
        if (m_mode=="FT8" && ((m_multithreadFT8 && m_ft8DecoderStart<2) or m_operatingFrequency.rx ()>45000000)) earlyDecodes.append(line_read); //ft8md

        applyHighlighting(decodedtext, ui->decodedTextBrowser, true, play_Wanted, play_DXcall, &classification);

        if((m_mode=="FT4" or m_mode=="FT8") and bDisplayPoints and decodedtext1.isStandardMessage()) {
         if (classification.workedOnBand && classification.workedOnBand->call)
           activeWorked(classification.sender,decodeContext.band);
        }

        if (!deferCQSelection)
          {
            // voce 89: la classificazione di sopra vale anche per «CQ: DXCC+Dist» se riga, modo e banda coincidono
            bool const same = decodeContext.mode == m_mode && decodeContext.band == nominalRxBand ()
              && decodedtext0.string () == decodedtext.string ();
            // IC8TEM-Claude (11/12, revisione del manuale W&P, voce 340): le righe «Ignora» della finestra Filtri
            // (lavorate prima sulla banda = contrario di Risp. B4, lavorate oggi, ignorati) valgono anche qui, come in
            // MSK144: prima «ignored» restava falso e il W&P chiamava i gia' lavorati. Regola in nbm::wp::ignoredForAutoAnswer.
            // revisione: solo per le righe che la risposta automatica puo' scegliere (CQ o dirette a me) e con W&P
            // armato o TX accesa, cosi' sui PC lenti niente ricerche in wsjtx.log per ogni riga del periodo
            if ((ui->actionIgnoreB4->isChecked () || ui->actionIgnoreToday->isChecked () || ui->actionIgnoreIgnored->isChecked ())
                && (pounce || m_auto)
                && (text.contains (" CQ ") || isDirectAutoRespondCandidate (decodedtext0, m_config.my_callsign ())))
              {
                QString deCall, deGrid;
                decodedtext0.deCallAndGrid (/*out*/deCall, deGrid);
                nbm::wp::IgnoreFacts ig;
                ig.ignoreIgnored = ui->actionIgnoreIgnored->isChecked ();
                ig.inIgnoreList = ig.ignoreIgnored && !deCall.isEmpty () && nbm_ignore_has (ignoreList, deCall);
                ig.ignoreToday = ui->actionIgnoreToday->isChecked ();
                if (ig.ignoreToday && !deCall.isEmpty ())
                  {
                    // IC8TEM-Claude (12/12, voce 390 C3, IC8TEM: «C1 C2 C3 C4 D1 D3»): qui era rimasta la regex nuova
                    // su tutto wsjtx.log per ogni riga CQ o diretta a me; stessa risposta dall'indice della voce 180
                    auto const workedOn = [&] (QDate const& date) {
                      return nbm::txLogWorkedOn (txLog, date.toString ("yyyy-MM-dd"), deCall);
                    };
                    auto const today = QDateTime::currentDateTimeUtc ().date ();
                    ig.workedToday = workedOn (today) || (m_config.twoDays () && workedOn (today.addDays (-1)));
                  }
                ig.ignoreB4 = ui->actionIgnoreB4->isChecked ();
                ig.workedOnBand = same && classification.workedOnBand && classification.workedOnBand->call;
                if (ig.ignoreB4 && !same && !deCall.isEmpty ())
                  {
                    auto const facts = classifyDecode (decodedtext0, m_mode, nominalRxBand (), m_logBook);
                    ig.workedOnBand = facts.workedOnBand && facts.workedOnBand->call;
                  }
                ig.armedOrTx = pounce || m_auto;
                ig.answerAll = nbmAnswerAllCaller (decodedtext0);
                ig.bypass = ui->cbBypass->isChecked ();
                ignored = nbm::wp::ignoredForAutoAnswer (ig);
              }
            updateRespondTarget(decodedtext0, text, pounce, decodeContext.sequenceStart,
                                decodeContext.diskData, same ? &classification : nullptr);
          }


        playDecodeAlertSound(play_Wanted, play_DXcall);
        play_Wanted = play_DXcall = false;

        }
      }

// IC8TEM-Claude (7/12, IC8TEM: «la stazione che io copio va seguita se si sposta, e va scritta a destra pure se
// si sposta, perche' ti sposti con lei»): se il DX (Nominativo DX) trasmette lontano dalla frequenza RX, la
// frequenza RX lo segue prima di decidere la finestra di destra: la sua riga va a destra e i periodi dopo si
// ascolta li'. La frequenza TX non cambia (la decide l'operatore, Blocca la Freq Tx compreso).
      if (!m_hisCall.isEmpty () && SpecOp::FOX != m_specOp && SpecOp::HOUND != m_specOp
          && (m_mode == "FT8" || m_mode == "FT4" || m_mode == "Q65" || m_mode == "FST4")
          && m_settings->value ("NBM/FollowDx", true).toBool ())
        {
          QString deCall, deGrid;
          decodedtext0.deCallAndGrid (deCall, deGrid);
          int const f = decodedtext0.frequencyOffset ();
          int const tolerance = m_mode == "Q65" ? ui->sbFtol->value () : 10;
          int const rx = ui->RxFreqSpinBox->value ();
          if (!deCall.isEmpty () && Radio::base_callsign (deCall) == Radio::base_callsign (m_hisCall)
              && f > 0 && qAbs (f - rx) > tolerance)
            {
              LOG_INFO ("Segue il DX " << m_hisCall.toStdString () << ": RX da " << rx << " a " << f << " Hz (" << decodedtext0.message ().trimmed ().toStdString () << ")");
              ui->RxFreqSpinBox->setValue (f);
            }
        }

//Right (Rx Frequency) window
      DecodeOutputPlan::RoutingContext routingContext;
      routingContext.mode = decodeContext.mode;
      routingContext.specOp = decodeContext.specOp;
      routingContext.myCall = decodeContext.myCall;
      routingContext.baseCall = Radio::base_callsign (decodeContext.myCall);
      routingContext.hisCall = m_hisCall;
      routingContext.rxFrequency = ui->RxFreqSpinBox->value();
      routingContext.wideGraphRxFrequency = m_wideGraph->rxFreq();
      routingContext.q65Tolerance = ui->sbFtol->value();
      routingContext.enableVhfFeatures = m_config.enable_VHF_features();
      routingContext.includeAveragingVisible = ui->actionInclude_averaging->isVisible();
      routingContext.includeAveraging = ui->actionInclude_averaging->isChecked();
      routingContext.blockRightDisplay = block_right_display;
      auto const routingDecision =
        DecodeOutputPlan::decideRouting(decodedtext0, decodedtext, bAvgMsg, routingContext);
      bool const bDisplayRight = routingDecision.displayRight;
      bool const for_us = routingDecision.forUs;
      nbmRepeatNoteDecode (decodedtext.message ());   // il DX mi ha risposto: le ripetizioni ripartono da capo
      nbmJtdxSeqNoteDecode (decodedtext.message (), decodedtext.string ().left (6));  // voci 250-251: il DX e' vivo? sta lavorando un altro?

      // Reply also to averaged messages that are only displayed in the right window
      if(m_bCallingCQ && !m_bAutoReply && for_us && m_specOp!=SpecOp::FOX && m_specOp!=SpecOp::HOUND
          && ui->actionInclude_averaging->isVisible() && ui->actionInclude_averaging->isChecked()) {
        bool bProcessMsgNormally=autoRespondPolicy () != AutoRespondPolicy::None or
                                   (m_ActiveStationsWidget!=NULL and !m_ActiveStationsWidget->isVisible());
        if (decodedtext.messageWords().length() >= 3) {
          QString t=decodedtext.messageWords()[2];
          if(t.contains("R+") or t.contains("R-") or t=="R" or t=="RRR" or t=="RR73") bProcessMsgNormally=true;
        } else {
          bProcessMsgNormally=true;
        }
        if(bProcessMsgNormally) {
          QScopedValueRollback<bool> selectionContext {m_bDoubleClicked};
          m_bDoubleClicked=true;
          m_bAutoReply = true;
          processSyntheticMessage(decodedtext, DecodedMessageReaction::SelectionOrigin::AutomaticSelection);
        }
      }

      // Give the Fox a warning when there is probably another Fox on the frequency
      if (routingDecision.competingFoxReport) {
        if (first_Fox_alert) {
          first_Fox_alert = false;
          QTimer::singleShot (120000, this, [=] {first_Fox_alert = true;});
        } else if (second_Fox_alert) {
          second_Fox_alert = false;
          QTimer::singleShot (300000, this, [=] {second_Fox_alert = true;});
        } else if (!no_Fox_alert) {
          MessageBox::warning_message (this,
            "Looks like another fox is working on this frequency.\n\n"
            "Stop transmitting, exit Fox mode for a few minutes,\n"
            "and check the incoming FT8 messages.");
          no_Fox_alert = true;
          QTimer::singleShot (3600000, this, [=] {
            no_Fox_alert = false;
            first_Fox_alert = true;
            second_Fox_alert = true;
          });
        }
      }
      if ((m_mode == "JT65" || m_mode == "JT4") && m_auto
          && nbmJt65Vhf () && ui->cbShMsgs->isChecked()   // voce 148: anche JT65 senza funzioni VHF
          && ui->cbAutoSeq->isChecked()) {
        auto shortMessageSnapshot = qsoReactionSnapshot();
        shortMessageSnapshot.rxFrequency = m_wideGraph->rxFreq();
        applyQsoReactionPlan(
          DecodedMessageReaction::planAutoSequence(
            decodedtext, shortMessageSnapshot,
            DecodedMessageReaction::AutoSequencePhase::LegacyShortMessage, 15, 15),
          decodedtext);
      }

      if (bDisplayRight) {
        // This msg is within 10 hertz of our tuned frequency, or a JT4 or JT65 avg, or contains MyCall

        if(!pounce && (!m_bestSP.armed () or m_mode!="FT4")) {
          // insert blank line when band was changed
          if (m_config.insert_blank () && SpecOp::FOX!=m_specOp && m_band_changed && (m_currentBandPeriod == nominalRxBand ())) {
            if (ui->actionUse_Dark_Style->isChecked()) {
              ui->decodedTextBrowser2->insertText(("------------------- " + m_currentBandPeriod + " -----------------"), "#a2a2a2", "#000000");
            } else {
              ui->decodedTextBrowser2->insertLineSpacer ("------------------- " + m_currentBandPeriod + " -----------------");
            }
            m_band_changed = false;
          }
          if (m_config.alert_Enabled() && ui->actionInclude_averaging->isVisible() && ui->actionInclude_averaging->isChecked()) ui->decodedTextBrowser->new_period (); // ensure alerts are played
          ui->decodedTextBrowser2->displayDecodedText (decodedtext0, m_config.my_callsign (), m_mode, m_config.DXCC (),
            m_logBook, nominalRxBand (), m_config.ppfx (), false, false, 0.0, bDisplayPoints, m_points, "", m_muted, &classification);
          applyHighlighting(decodedtext, ui->decodedTextBrowser2, false, play_Wanted, play_DXcall, &classification);
        }
        m_QSOText = decodedtext.string ().trimmed ();
      }

      postDecode (true, decodedtext.string ());

      if(m_mode=="FT8" and SpecOp::HOUND==m_specOp) {
        if(decodedtext.string().contains(";")) {
          QString text = decodedtext.string().remove("<").remove(">");   // needed for MSHV multistream messages
          QStringList w=text.mid(24).split(" ",SkipEmptyParts);
          if(w.size() >= 5) {
            if(w.at(0)==m_config.my_callsign() or w.at(0)==Radio::base_callsign(m_config.my_callsign())) {
              ui->stopTxButton->click ();
              scheduleLogQso();
            }
            if((w.at(2)==m_config.my_callsign() or w.at(2)==Radio::base_callsign(m_config.my_callsign()))
               and ui->tx3->text().length()>0) {
              m_rptRcvd=w.at(4);
              m_rptSent=decodedtext.string().mid(7,3);
              hound_reply (decodedtext.string().mid(16,4).toInt());
            }
          }
        } else {
          QString text = decodedtext.string().remove("<").remove(">");   // needed for MSHV multistream messages
          QStringList w=text.mid(24).split(" ",SkipEmptyParts);
          if(decodedtext.string().contains("/")) w.append(" +00");  //Add a dummy report
          if(w.size()>=3) {
            QString foxCall=w.at(1);
            if((w.at(0)==m_config.my_callsign() or w.at(0)==Radio::base_callsign(m_config.my_callsign())) and
               ui->tx3->text().length()>0) {
              if(w.at(2)=="RR73") {
                ui->stopTxButton->click ();
                scheduleLogQso();
              } else {
                if(w.at(1)==Radio::base_callsign(ui->dxCallEntry->text()) and
                   (w.at(2).mid(0,1)=="+" or w.at(2).mid(0,1)=="-")) {
                  m_rptRcvd=w.at(2);
                  m_rptSent=decodedtext.string().mid(7,3);
                  hound_reply (decodedtext.string().mid(16,4).toInt());
                } else {
                  if (SpecOp::HOUND==m_specOp && (text.mid(4,2).contains("15") or text.mid(4,2).contains("45"))) return;
                  auto const fields = parseDecodedMessage(decodedtext.message());
                  if (text.contains(" " + m_config.my_callsign() + " " + m_hisCall)
                      && fields.exchange != "73" && fields.exchange != "RR73")
                    processSyntheticMessage(decodedtext0);
                }
              }
            }
          }
        }
      }

//### I think this is where we are preventing Hounds from spotting Fox ###
      if(m_mode!="FT8" or (SpecOp::HOUND != m_specOp) or (SpecOp::HOUND == m_specOp and m_config.superFox())) {
        if (!deferCQSelection && (m_mode=="FT8" or m_mode=="FT4" or m_mode=="Q65"
           or m_mode=="JT4" or m_mode=="JT65" or m_mode=="JT9" or m_mode=="FST4")) {
          // NBMODES (30/11): messaggio composto della DXpedition fuori dal modo Hound
          // («A RR73; B <FOX> -10»): ad A arriva RR73, a B il rapporto. Lo riscrivo come messaggio
          // normale per la sequenza automatica (prima serviva abilitare il 73 a mano)
          static QRegularExpression const compound {R"(^(.*?)(\S+) RR73; (\S+) <([^>]+)>\s*([+-]\d+)?\s*$)"};
          auto const my = Radio::base_callsign (m_config.my_callsign ());
          auto const cm = compound.match (decodedtext.string ().left (decodedtext.string ().indexOf (QChar::Nbsp)).trimmed ());
          if (m_mode == "FT8" && SpecOp::HOUND != m_specOp && cm.hasMatch () && !my.isEmpty ()
              && (Radio::base_callsign (cm.captured (2)) == my || Radio::base_callsign (cm.captured (3)) == my))
            {
              bool const first = Radio::base_callsign (cm.captured (2)) == my;
              auto const text = cm.captured (1) + (first ? cm.captured (2) : cm.captured (3)) + ' ' + cm.captured (4)
                + ' ' + (first ? QStringLiteral ("RR73") : cm.captured (5));
              LOG_INFO ("DXpedition: messaggio composto letto come «" << text.mid (cm.captured (1).size ()).toStdString () << "»");
              auto_sequence (DecodedText {text}, 25, 50);
            }
          else
            auto_sequence (decodedtext, 25, 50);
        }

// find and extract any report for myCall, but save in m_rptRcvd only if it's from DXcall
        QString rpt;
        bool stdMsg = decodedtext.report(m_baseCall,
            Radio::base_callsign(ui->dxCallEntry->text()), rpt);
        QString deCall;
        QString grid;
        decodedtext.deCallAndGrid(/*out*/deCall,grid);
        {
          auto t = Radio::base_callsign (ui->dxCallEntry->text ());
          auto const& dx_call = decodedtext.call ();
          if (rpt.size ()       // report in message
              && (m_baseCall == Radio::base_callsign (dx_call) // for us
                  || "DE" == dx_call)                          // probably for us
              && (t == deCall   // DX station base call is QSO partner
                  || ui->dxCallEntry->text () == deCall // DX station full call is QSO partner
                  || !t.size ()))                       // not in QSO
            {
              m_rptRcvd = rpt;
            }
        }
// extract details and send to PSKreporter
        bool const okToPost =
          QDateTime::currentMSecsSinceEpoch()/1000-m_secBandChanged > int(4*m_TRperiod)/5;
        if (DecodeOutputPlan::shouldPostPsk(decodeContext.mode, decodeContext.specOp,
                                            decodeContext.superFox,
                                            stdMsg, okToPost)) {
          if(m_mode=="FST4W") {
            line_read=line_read.left(22) + " CQ " + line_read.trimmed().mid(22);
            auto p = line_read.lastIndexOf (' ');
            DecodedText FST4W_post {QString::fromUtf8 (line_read.left (p).constData ())};
            pskPost(FST4W_post, decodeContext);
          } else {
            pskPost(decodedtext, decodeContext);
          }
        }
        if((m_mode=="JT4" or m_mode=="JT65" or m_mode=="Q65")
           and m_msgAvgWidget and m_msgAvgWidget->isVisible()) {
          QFile f(m_config.temp_dir ().absoluteFilePath ("avemsg.txt"));
          if(f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream s(&f);
            QString t=s.readAll();
            if (t != NULL) m_msgAvgWidget->displayAvg(t);
            else qDebug() << "tmp==NULL at s.readAll";
          }
        }
      }
    }
  });
  auto const batchActions = DecodeOutputPlan::finishBatchActions(
    decodeContext.mode, decodeContext.specOp,
    m_ActiveStationsWidget != nullptr, all_decodes);
  for (auto const& action : batchActions) {
    if (action.kind == DecodeOutputPlan::ActionKind::FlushFoxActivity) {
      m_ActiveStationsWidget->addLine(action.text);
    }
  }
  if (decodeCompleted && DecodeOwner::Jt9 == m_decodeOwner)
    {
      if (m_activeJt9Decode.obsolete)
        {
          abortJt9Transaction ();
        }
      else
        {
          m_ft8MtdDecodeCoordinator.completed (
            m_activeJt9Decode.ft8Stage, m_activeJt9Decode.ft8Period);
          m_decoderCompletedSinceStart = true;
          completeBestSP (completedRequest);
          // IC8TEM-Claude (4/12, revisione): in FT8 le passate anticipate non sono l'ultima del periodo; MA e Caccia
          // lasciano un bersaglio solo all'ultima (una risposta debole arriva spesso solo nella finale)
          m_nbmDecodeFinalPass = !m_activeJt9Decode.nbmEarlyPass;
          if (!nbmMaComplete ()) nbmHuntComplete ();   // Multi Answer e W2 prima della Caccia
          nbmWantedComplete ();   // voce 6: chiamata automatica dei Ricercati (mai con Caccia/MA)
          if (decodeContext.mode == "FT8" || decodeContext.mode == "FT4") nbmLateMaybeStart ();   // D9: fase tardiva dopo la finale
          nbmActivityCheckWindow ();   // FT8 Activity: stop automatico a fine orario (se confinata)
          nbmCallArmComplete ();       // voce 90: scatto dell aggancio, cicli del watchdog
          nbmRxHopComplete ();         // voce 202: ascolto a rotazione, cambio di banda dopo la passata finale
          // IC8TEM-Claude (16/12, voce 452, revisione): il periodo di questa decodifica, per il conteggio delle righe in
          // nbmDecodeStatsDone. m_dateTimeSeqStart non basta: con il decoder in arretrato (finale FT8 rimandata) e' gia'
          // passato al periodo dopo e azzererebbe un conteggio vero
          m_nbmStatDecodedPeriod = m_activeJt9Decode.context.sequenceStart;
          m_activeJt9Decode = {};
          finishDecodeUi ();
          endDecode (DecodeOwner::Jt9);
        }
      auto const pendingResult = publishPendingFt8Decode ();
      if (DecodePublishResult::Failed == pendingResult)
        {
          requestDecoderRestart ("pending FT8 decode publication failed");
        }
    }
}

//
// start_tolerance - only respond to "DE ..." and free text 73
//                   messages within +/- this value
//
// stop_tolerance - kill Tx if running station is seen to reply to
//                  another caller and we are going to transmit within
//                  +/- this value of the reply to another caller
//
void MainWindow::auto_sequence(DecodedText const& message, unsigned start_tolerance,
                               unsigned stop_tolerance)
{
  auto const snapshot = qsoReactionSnapshot();
  // NBMODES-IC8TEM (30/11): ogni messaggio indirizzato a me finisce nel registro con l'esito
  // dell'auto-sequenza, cosi' una risposta non seguita si vede nel verbose
  auto const words = message.messageWords ();
  bool const forMe = words.size () > 1 && Radio::base_callsign (words.value (1)) == Radio::base_callsign (m_config.my_callsign ());
  QString const hisBefore = m_hisCall;
  int const ntxBefore = m_ntx;
  auto const plan = DecodedMessageReaction::planAutoSequence(
      message, snapshot, DecodedMessageReaction::AutoSequencePhase::StandardDecode,
      start_tolerance, stop_tolerance);
  // IC8TEM-Claude (17/12, voce 482): la regola di WSJT-X avrebbe fermato la TX (il DX risponde a un altro entro
  // 50 Hz dalla mia TX); con «Permetti la TX sulla stessa frequenza del DX» la chiamata prosegue: lo si scrive
  if (plan.txOnDxFrequencyKept)
    LOG_INFO ("TX: il DX risponde a un altro vicino alla mia frequenza TX (" << ui->TxFreqSpinBox->value ()
              << " Hz), la TX prosegue (voce 482, Permetti la TX sulla stessa frequenza del DX): \""
              << message.string ().left (message.string ().indexOf (QChar::Nbsp) < 0 ? message.string ().size ()
                                                                                       : message.string ().indexOf (QChar::Nbsp)).trimmed ().toStdString ()
              << "\"");
  applyQsoReactionPlan(plan, message);
  if (forMe)
    {
      QString deCall, deGrid;
      message.deCallAndGrid (deCall, deGrid);
      bool const followed = m_ntx != ntxBefore || m_hisCall != hisBefore;
      LOG_INFO ("PER ME: \"" << message.string ().left (message.string ().indexOf (QChar::Nbsp) < 0 ? message.string ().size () : message.string ().indexOf (QChar::Nbsp)).trimmed ().toStdString ()
                << "\" da " << deCall.toStdString () << " · DX attuale " << hisBefore.toStdString ()
                << " · Tx" << ntxBefore << " -> Tx" << m_ntx << " · auto-seq " << (ui->cbAutoSeq->isChecked () ? "si" : "no")
                << " · Tx abilitata " << (m_auto ? "si" : "no") << " · freq " << message.frequencyOffset ()
                << " (Rx " << ui->RxFreqSpinBox->value () << ", Tx " << ui->TxFreqSpinBox->value () << ", toll. " << start_tolerance << ")"
                << (followed ? " · SEGUITA" : " · NON SEGUITA"));
      if (!followed && Radio::base_callsign (deCall) != Radio::base_callsign (hisBefore))
        LOG_INFO ("PER ME NON SEGUITA: " << deCall.toStdString () << " risponde mentre il DX e' " << hisBefore.toStdString ()
                  << " (serve il doppio clic sulla riga)");
    }
}
void MainWindow::pskPost (DecodedText const& decodedtext)
{
  // IC8TEM-Claude (11/12, voce 178, proposta 14): le righe dei modi MS a caratteri di MSHV (FSK441, JT6M, JTMS, ISCAT)
  // passavano di qui col modo della radio, «MSK144»: lo spot FSK441 lo fa nbmFsk441Spot col modo giusto
  if (nbm::msFamilyOf (m_nbmFastModeLabel) == nbm::MsFamily::Text) return;
  pskPost (decodedtext, currentDecodeOperatingContext ());
}

void MainWindow::pskPost (DecodedText const& decodedtext,
                          DecodeOperatingContext const& context)
{
  auto const baseCall = Radio::base_callsign (context.myCall);
  if (context.diskData || !m_config.spot_to_psk_reporter() || decodedtext.isLowConfidence ()
      || (decodedtext.string().contains(baseCall) && decodedtext.string().contains(m_config.my_grid().left(4)))) return; // prevent self-spotting when running multiple instances
  auto const qSpotTime = DecodedTime::spotTime(
    decodedtext.string().section(' ', 0, 0),
    QDateTime::currentDateTimeUtc(), context.trPeriod);
  if (!qSpotTime.isValid()) return;
  QString msgmode=context.mode;
  QString deCall;
  QString grid;
  decodedtext.deCallAndGrid(/*out*/deCall,grid);
  int audioFrequency = decodedtext.frequencyOffset();
  if(context.mode=="FT8" or context.mode=="MSK144" or context.mode=="FT4") {
    audioFrequency=decodedtext.string().mid(16,4).toInt();
  }
  int snr = decodedtext.snr();
  Frequency frequency = context.periodFrequency + audioFrequency;
  if(grid.contains (MainWindow::grid_regexp)  || decodedtext.string().contains(" CQ ")) {
//    qDebug() << "To PSKreporter:" << deCall << grid << frequency << msgmode << snr;
    if (!m_psk_Reporter.addRemoteStation (deCall, grid, frequency, msgmode, snr, qSpotTime))
      {
        showStatusMessage (tr ("PSK Reporter spot queue full; oldest spot dropped"));
      }
  }
}

void MainWindow::killWaveFile ()
{
  Radio::WavFile::killWaveFile (m_fnameWE, m_saveAll, m_saveDecoded, m_bDecoded, m_mode);
}


void MainWindow::band_activity_cleared ()
{
  m_messageClient->decodes_cleared ();
  QFile f(m_config.temp_dir ().absoluteFilePath ("decoded.txt"));
  if(f.exists()) f.remove();
}

void MainWindow::rx_frequency_activity_cleared ()
{
  m_QSOText.clear();
  set_dateTimeQSO(-1);          // G4WJS: why do we do this?
}

//------------------------------------------------------------- //guiUpdate()
// IC8TEM-Claude (4/12, IC8TEM: «si va bene»): in FT8/FT4 una TX che partirebbe oltre 1/6 del periodo
// (2,5 s in FT8, 1,25 s in FT4) perde l'inizio del messaggio. Dati ALL.TXT di dicembre: risposte nel
// 25-47% dei casi partendo entro 1 s, 21% a 3 s, 11-17% a 4-5 s. Si aspetta il prossimo periodo di TX.
// Solo per l'avvio: il cambio di messaggio a TX in corso (m_restart) resta com'era, perche' la MA a piu'
// slot e il cambio di frequenza in split (XIT) contano sul ricalcolo immediato dell'onda (revisione).
// IC8TEM-Claude (6/12, IC8TEM: «una partenza tardiva entro meta' periodo ha senso»): limite alzato verso meta'
// periodo, ma non oltre il punto in cui il messaggio si decodifica ancora (revisione): il Modulator salta i simboli
// gia' passati e il codice LDPC(174,91) regge al massimo 83 bit persi. FT8 (79 simboli da 0,16 s, inizio a 0,5 s):
// a 4,5 s mancano 7 simboli Costas e 18 di dati (54 bit), oltre i 6 s piu' di 83 = mai decodificabile. FT4
// (105 simboli da 48 ms, inizio a 0,3 s): a 1,8 s mancano 4 Costas e ~27 di dati (54 bit). Prima 2,5 s e 1,25 s.
double MainWindow::nbmTxLateLimitS () const
{
  double const decodable = m_mode == "FT4" ? 1.8 : 4.5;
  return std::min (decodable, (m_TRperiod > 0 ? m_TRperiod : 15.0) / 2.0);
}

bool MainWindow::nbmTxTooLate (double fTR) const
{
  return (m_mode == "FT8" || m_mode == "FT4") && !m_tune && SpecOp::FOX != m_specOp
    && fTR * m_TRperiod > nbmTxLateLimitS ();
}

// IC8TEM-Claude (11/12, voce 180 = T1 #19, piano T1 secondo giro): nel blocco «una volta al secondo» di guiUpdate la
// barra del periodo, lo stato TX e il watchdog ricevevano setStyleSheet a ogni secondo anche con lo stesso stile.
// Qt non controlla se lo stile e' uguale: rifa' ogni volta il calcolo dello stile del widget e lo ridisegna.
// Ora lo stile si cambia solo quando cambia davvero (come gia' fanno l'orologio e il riquadro TX).
static void nbmSetStyleSheet (QWidget & w, QString const& css)
{
  if (w.styleSheet () != css) w.setStyleSheet (css);
}

void MainWindow::guiUpdate()
{
  if (jttyDrainInProgress()) return;
  nbmTxLockTick ();   // IC8TEM-Claude (10/12, voce 212): battito del blocco TX fra istanze (niente se spento)
  static char message[38];
  static char msgsent[38];
  double txDuration;

  if(m_TRperiod==0) m_TRperiod=60.0;
  txDuration=tx_duration(m_mode,m_TRperiod,m_nsps,m_bFast9);
  if(m_mode=="FT8" and m_specOp==SpecOp::FOX and m_config.superFox()) txDuration=1.0+151*1024.0/12000.0;
  // qDebug () << "DEBUG SF " << m_mode << m_TRperiod << m_nsps << (SpecOp::FOX==m_specOp) << m_config.superFox() << txDuration;
  double tx1=0.0;
  double tx2=txDuration;
  if(m_mode=="FT8" or m_mode=="FT4") icw[0]=0;              //No CW ID in FT4 or FT8 mode
  if((icw[0]>0) and (!m_bFast9)) tx2 += icw[0]*2560.0/48000.0;  //Full length including CW ID
  if(tx2>m_TRperiod) tx2=m_TRperiod;
  if(!m_txFirst and m_mode!="WSPR" and m_mode!="FST4W") {
    tx1 += m_TRperiod;
    tx2 += m_TRperiod;
  }

  // IC8TEM-Claude (9/12, voce 2): la TX segue l'ora corretta (orologio del PC - correzione)
  auto const nowUtc = nbm::clockfix::nowUtc ();
  qint64 ms = nowUtc.toMSecsSinceEpoch() % 86400000;
  int nsec=ms/1000;
  double tsec=0.001*ms;
  double t2p=fmod(tsec,2*m_TRperiod);
  m_s6=fmod(tsec,6.0);
  int nseq = fmod(double(nsec),m_TRperiod);
  m_tRemaining=m_TRperiod - fmod(tsec,m_TRperiod);

  if(m_mode=="Echo") {
    tx1=0.0;
    tx2=txDuration;
    if(m_auto and m_s6>4.0) m_bEchoTxOK=true;
    if(m_transmitting) m_bEchoTxed=true;
  }

  if(m_mode=="WSPR" or m_mode=="FST4W") {
    processBeaconActions (m_beaconTxController.observeUtc (nowUtc.toMSecsSinceEpoch ()));

  } else {
    // For all modes other than WSPR and FST4W
    m_bTxTime = (t2p >= tx1) and (t2p < tx2);
    if(m_mode=="Echo") {
        m_bTxTime = (t2p >= tx1) and (t2p < (tx2+m_config.txDelay())) and m_bEchoTxOK;
    }
    if(m_mode=="FT8" and ui->tx5->currentText().contains("/B ")) {
      //FT8 beacon transmission from Tx5 only at top of a UTC minute
      double t4p=fmod(tsec,4*m_TRperiod);
      if(t4p >= 30.0) m_bTxTime=false;
    }
  }
  if(m_tune) m_bTxTime=true;                 //"Tune" takes precedence
  // IC8TEM-Claude (11/12, voce 251, IC8TEM: «da 250 a 255», JTDX rc4 «Halt/Resume TX»): mentre chiamo il DX (Tx1/Tx2)
  // e lui sta lavorando un'altra stazione, questo periodo non trasmetto; Abilita TX resta acceso e riprendo quando lui
  // chiude (RR73/73/CQ) o dopo 4 periodi senza sentirlo con l'altro. Revisione 1.9.0: spento di serie per la prima
  // release ufficiale (NBM/HoldWhenDxBusy); non nel periodo in cui la TX e' gia' partita (l'ha finita, non e' una pausa).
  qint64 const nbmHoldNowMs = QDateTime::currentMSecsSinceEpoch ();
  if (!m_tune && g_iptt == 0 && m_bTxTime && m_auto
      && nbmHoldNowMs - m_nbmLastTxStartMs > qint64 (1000.0 * m_TRperiod))
    {
      qint64 const nowMs = nbmHoldNowMs;
      bool const autoSeqOn = nbm::shown (ui->cbAutoSeq) && ui->cbAutoSeq->isEnabled () && ui->cbAutoSeq->isChecked ();
      if (nbm::jtdxseq::holdTx (m_nbmDxBusy, m_settings->value ("NBM/HoldWhenDxBusy", false).toBool (),
                                Radio::base_callsign (ui->dxCallEntry->text ().trimmed ().toUpper ()), m_ntx, m_auto,
                                autoSeqOn, m_nbmMaOn, SpecOp::NONE != m_specOp, m_mode, nowMs, m_TRperiod))
        {
          m_bTxTime = false;
          m_nbmDxBusyHeldMs = nowMs;
          // revisione 1.9.0: una volta per periodo saltato, il timer del W&P Pounce (stopWCTimer) si allunga di un
          // giro di TX (due periodi), cosi' il periodo in pausa non gli toglie una chiamata vera
          qint64 const heldPeriod = nowMs / qMax (qint64 {1}, qint64 (1000.0 * m_TRperiod));
          if (heldPeriod != m_nbmDxBusyHeldPeriod)
            {
              m_nbmDxBusyHeldPeriod = heldPeriod;
              if (stopWCTimer.isActive () && m_waitCallTimeoutOwner == WaitCallTimeoutOwner::Pounce)
                {
                  stopWCTimer.start (stopWCTimer.remainingTime () + int (2000.0 * m_TRperiod));
                  LOG_INFO ("W&P: periodo in pausa (voce 251), il tempo di attesa si allunga di "
                            << int (2.0 * m_TRperiod) << " s");
                }
            }
          if (nowMs - m_nbmDxBusyLoggedMs > qint64 (1000.0 * m_TRperiod))
            {
              m_nbmDxBusyLoggedMs = nowMs;
              LOG_INFO ("TX: pausa, " << m_nbmDxBusy.dx.toStdString () << " sta lavorando "
                        << m_nbmDxBusy.other.toStdString () << " (voce 251, riprendo quando chiude)");
            }
        }
    }

  bool const nominalTransmitPeriod = m_txFirst ? t2p < m_TRperiod : t2p >= m_TRperiod;
  auto const periodStart = qt_truncate_date_time_to(nowUtc, qRound(m_TRperiod * 1000.0));
  if (m_autoRespondPeriodState.observePeriod(periodStart, !nominalTransmitPeriod,
                                             pendingCqAutoRespondIntent(), autoRespondPolicy())) {
    m_autoRespondScores.reset();
  }

  if(m_transmitting or m_auto or m_tune) {
    m_dateTimeLastTX = QDateTime::currentDateTimeUtc ();

// Check for "txboth" (FT4 testing purposes only)
    QFile f(m_appDir + "/txboth");
    if(f.exists() and fmod(tsec,m_TRperiod) < (0.5 + 105.0*576.0/12000.0)) m_bTxTime=true;

// Don't transmit another mode in the 30 m WSPR sub-band
    Frequency onAirFreq = m_operatingFrequency.rx () + ui->TxFreqSpinBox->value();
    if ((onAirFreq > 10139900 and onAirFreq < 10140320) and m_mode!="WSPR" and m_mode!="FST4W") {
      m_bTxTime=false;
      if (m_auto) {auto_tx_mode (false); m_nbmHuntTxBlocked = m_nbmMaHalt = true;}   // IC8TEM-Claude (4/12): la Caccia non riaccende
      if(onAirFreq!=m_onAirFreq0) {
        m_onAirFreq0=onAirFreq;
        auto const& message = tr ("Please choose another Tx frequency."
                                  " WSJT-X will not knowingly transmit another"
                                  " mode in the WSPR sub-band on 30m.");
        QTimer::singleShot (0, this, [=] { // don't block guiUpdate
            MessageBox::warning_message (this, tr ("WSPR Guard Band"), message);
          });
      }
    }

    if(m_mode=="FT8" and SpecOp::FOX==m_specOp) {
      auto const guard = FoxGuardBands::check (m_operatingFrequency.rx ());
      if (guard.blocked) {
        m_bTxTime=false;
        if (m_auto) {auto_tx_mode (false); m_nbmHuntTxBlocked = m_nbmMaHalt = true;}   // IC8TEM-Claude (4/12): la Caccia non riaccende
        if (m_tune) stop_tuning();

        QString message;
        if (guard.kind == FoxGuardBands::GuardKind::StandardFT8) {
          message = tr ("Please choose another dial frequency.\n"
                        "Must be 3Khz away from %1.\n"
                        "WSJT-X will not operate in Fox mode\n"
                        "overlapping the standard FT8 sub-bands.").arg (guard.guard_frequency);
        } else {
          message = tr ("Please choose another dial frequency.\n"
                        "WSJT-X will not operate in Fox mode\n"
                        "overlapping the WSPR sub-bands.");
        }

        QTimer::singleShot (0, this, [=] {               // don't block guiUpdate
          MessageBox::warning_message (this, tr ("Fox Mode warning"), message);
        });
      }
    }

    if (m_config.watchdog() && m_mode!="WSPR" && m_mode!="FST4W"
        && m_idleMinutes >= m_config.watchdog ()) {
      tx_watchdog (true);       // disable transmit
    }

    double fTR=float((ms%int(1000.0*m_TRperiod)))/int(1000.0*m_TRperiod);

    QString txMsg;
    if(m_ntx == 1) txMsg=ui->tx1->text();
    if(m_ntx == 2) txMsg=ui->tx2->text();
    if(m_ntx == 3) txMsg=ui->tx3->text();
    if(m_ntx == 4) txMsg=ui->tx4->text();
    if(m_ntx == 5) txMsg=ui->tx5->currentText();
    if(m_ntx == 6) txMsg=ui->tx6->text();
    int msgLength=txMsg.trimmed().length();
    if(should_stop_for_missing_tx_payload (m_mode, msgLength, m_tune))
      {
        LOG_WARN ("TX fermata: il messaggio Tx" << m_ntx << " e' vuoto");
        on_stopTxButton_clicked();
      }

    bool const nbmLateStart = g_iptt == 0 && m_bTxTime && nbmTxTooLate (fTR);
    if (nbmLateStart && m_config.radio_mode_ready () && can_start_transmit (m_mode, m_bTxTime, fTR, msgLength, m_tune))
      {
        qint64 const period = ms / qint64 (1000.0 * m_TRperiod);
        if (period != m_nbmLateTxPeriod)
          {
            m_nbmLateTxPeriod = period;
            LOG_INFO ("TX non avviata: " << QString::number (fTR * m_TRperiod, 'f', 1).toStdString ()
                      << " s dall'inizio del periodo (limite " << QString::number (nbmTxLateLimitS (), 'f', 2).toStdString ()
                      << " s): parte al prossimo periodo di TX");
            statusBar ()->showMessage (tr ("Tx not started: %1 s into the period would cut the start of the message; it starts in the next Tx period")
                                       .arg (fTR * m_TRperiod, 0, 'f', 1), 8000);
          }
      }
    // IC8TEM-Claude (10/12, voce 101): prove a vista dell'aggancio e di W&P (solo --test-mode con NBM_TEST_NO_TX):
    // Abilita TX si accende come sempre, la trasmissione non parte mai (niente PTT, niente audio verso la radio)
    static bool const nbmTestNoTx = QStandardPaths::isTestModeEnabled () && qEnvironmentVariableIsSet ("NBM_TEST_NO_TX");
    // IC8TEM-Claude (10/12, voce 202): con l'ascolto a rotazione (solo RX) la TX non parte mai, qualunque cosa
    // abbia acceso Abilita TX o Tune (ultimo controllo, oltre a quelli dei pulsanti)
    if(g_iptt==0 && !nbmTestNoTx && !nbmLateStart && !nbm::rxhop::txBlocked (m_nbmRxHopOn) && m_config.radio_mode_ready ()
       && can_start_transmit (m_mode, m_bTxTime, fTR, msgLength, m_tune)
       && nbmCrossbandTxOk (true)   // IC8TEM-Claude (5/12, B2): crossband, mai TX sulla frequenza sbagliata
       && nbmTxLockOk ()            // IC8TEM-Claude (10/12, voce 212): mai insieme a un'altra istanza del gruppo
       && nbmTxWindowOk (ms / qint64 (1000.0 * m_TRperiod))   // voce 455 (IZ1DNQ): mai una dial TX lontana dalla RX
       && !nbmOfflineBandBlocksTx ()                          // voce 479: mai TX con la banda non ancora sulla radio
       && !nbmTciLinkBlocksTx ()                              // voce 485: mai TX con il collegamento TCI giu'
       && !nbmListenOnlyBlocksTx ()) {                        // voce 485: mai TX con la radio di un altro NBMODES
      setBestSPArmed (false);
      //### Allow late starts
      icw[0]=m_ncw;
      g_iptt = 1;
      if (m_beaconTxController.txLifecycle () == BeaconTx::TxLifecycle::Decided)
        {
          processBeaconActions (m_beaconTxController.txStartRequested ());
        }
      reapplyCurrentRigFrequencyCorrection ();
      if(m_mode=="FT8") {
        if (SpecOp::FOX == m_specOp) {
          if(m_config.superFox()) {
            ui->TxFreqSpinBox->setValue(750);            //SuperFox transmits at 750 Hz
          } else {
            if (ui->TxFreqSpinBox->value() > 900) {
              ui->TxFreqSpinBox->setValue(500);
            }
          }
        }
        else if (SpecOp::HOUND == m_specOp && !m_config.superFox()) {
          HoundTransmissionPolicy::ClassicTxStartInput input;
          input.autoEnabled = m_auto;
          input.tune = m_tune;
          input.selectedTxMessage = m_ntx;
          input.currentTxFrequency = ui->TxFreqSpinBox->value();
          auto const plan = HoundTransmissionPolicy::planClassicTxStart (
            m_houndTransmissionState, input);
          if (HoundTransmissionPolicy::FrequencyAction::RandomizeCalling
              == plan.frequencyDecision.action) {
              // Hound randomized range: 1000-3000 Hz
#if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
              ui->TxFreqSpinBox->setValue (QRandomGenerator::global ()->bounded (1000, 2999));
#else
              ui->TxFreqSpinBox->setValue ((qrand () % 2000) + 1000);
#endif
          } else if (HoundTransmissionPolicy::FrequencyAction::Set
                     == plan.frequencyDecision.action) {
            ui->TxFreqSpinBox->setValue (plan.frequencyDecision.frequency);
          }
          m_houndTransmissionState = plan.nextState;
        }
      }
      

// If HoldTxFreq is not checked, randomize Fox's Tx Freq
// NB: Maybe this should be done no more than once every 5 minutes or so ?
      if(m_mode=="FT8" and SpecOp::FOX==m_specOp and !ui->cbHoldTxFreq->isChecked() && !m_config.superFox()) {
#if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
        ui->TxFreqSpinBox->setValue (QRandomGenerator::global ()->bounded (300, 599));
#else
        ui->TxFreqSpinBox->setValue(300.0 + 300.0*double(qrand())/RAND_MAX);
#endif
      }

      setXIT (ui->TxFreqSpinBox->value ());
    }
    if(!m_bTxTime and !m_tune and (m_mode != "JTTY")) m_btxok=false;       //Time to stop transmitting
  }

  if ((m_mode=="WSPR" or m_mode=="FST4W")
      && m_beaconTxController.transmitWindow () && nseq > tx2)
    {
      processBeaconActions (m_beaconTxController.transmitWindowEnded ());
      m_btxok=false;
    }


  // Calculate Tx tones when needed
  if((g_iptt==1 && m_iptt0==0) || m_restart) {
//----------------------------------------------------------------------
    QByteArray ba;
    QByteArray ba0;

    if(m_mode=="WSPR") {
      ba=WSPR_message().toLatin1();
      nbmWsprTxStarted (QString::fromLatin1 (ba));
    } else {
        if(SpecOp::HOUND == m_specOp and m_ntx!=3) {   //Hound transmits only Tx1 or Tx3
        m_ntx=1;
        ui->txrb1->setChecked(true);
      }

      QString txText;
      if(m_ntx == 1) txText=ui->tx1->text();
      if(m_ntx == 2) txText=ui->tx2->text();
      if(m_ntx == 3) txText=ui->tx3->text();
      if(m_ntx == 4) txText=ui->tx4->text();
      if(m_ntx == 5) txText=ui->tx5->currentText();
      if(m_ntx == 6) txText=ui->tx6->text();
      ba=expandTxMacros(nbmTxMacroGuard (m_ntx, txText)).toLocal8Bit();   // voce 427: fuori formato non confermato
    }

    ba2msg(ba,message);
    int ichk=0;
    int msgsent_length=37;
    std::fill_n(msgsent, sizeof msgsent, ' ');
    msgsent[37]=0;
    auto const previous_message = m_currentMessage;
    auto const previous_message_type = m_currentMessageType;
    m_currentMessageType = 0;
    if(m_tune or m_mode=="Echo") {
      itone[0]=0;
      auto const generated_label = m_tune ? QByteArrayLiteral("TUNE") : QByteArrayLiteral("ECHO");
      std::copy(generated_label.cbegin(), generated_label.cend(), msgsent);
      if(ui->rbEchoMessage->isChecked() or ui->rbEchoCW->isChecked()) {
        QString echoMsg=(ui->leEchoMessage->text()+"      ").left(6);
        gen_echocall_(const_cast <char *> (echoMsg.toLatin1().constData()),const_cast<int *>(itone),(FCL)6);
      }
    } else {
      if(m_mode=="JT4") gen4_(message, &ichk , msgsent, const_cast<int *> (itone),
                                &m_currentMessageType, (FCL)22, (FCL)22);
      if(m_mode=="JT9") gen9_(message, &ichk, msgsent, const_cast<int *> (itone),
                                &m_currentMessageType, (FCL)22, (FCL)22);
      if(m_mode=="JT65") gen65(message, &ichk, msgsent, const_cast<int *> (itone),
                                  &m_currentMessageType);
      if(m_mode=="WSPR") genwspr_(message, msgsent, const_cast<int *> (itone),
                                    (FCL)22, (FCL)22);
      if(m_mode=="JT4" or m_mode=="JT9" or m_mode=="JT65" or m_mode=="WSPR") msgsent_length=22;
      if(m_mode=="MSK144" or m_mode=="FT8" or m_mode=="FT4"
         or m_mode=="FST4" or m_mode=="FST4W" || "Q65" == m_mode) {
        if(m_mode=="MSK144" && nbmMsTxModeId () > 0) {
          // D5: TX in un modo MS di MSHV (FSK441, JTMS, ISCAT, JT6M) scelto nel display MS
          nbmGenMsTxWave (message, msgsent);
          const_cast<int *> (itone)[0] = 0;   // <100: il Modulator usa nbm_foxwave ()
        } else if(m_mode=="MSK144") {
          genmsk_128_90_(message, &ichk, msgsent, const_cast<int *> (itone),
                         &m_currentMessageType, (FCL)37, (FCL)37);
          if(m_restart && !should_block_generated_transmit (
               QString::fromLatin1 (msgsent), m_tune)) {
            int nsym=144;
            if(itone[40]==-40) nsym=40;
            m_modulator->set_nsym(nsym);
          }
        }

        if(m_mode=="FT8") {
          if(SpecOp::FOX!=m_specOp && nbmMaMultiWave (msgsent, const_cast<int *> (itone))) {
            // Multi Answer, slot simultanei: onda gia' pronta in nbm_foxwave () (come il Fox)
          } else if(SpecOp::FOX==m_specOp and ui->tabWidget->currentIndex()==fox_queue_tab_index) {
            if (!foxTxSequencer()) return;
          } else {
            int i3=0;
            int n3=0;
            char ft8msgbits[77];
            genft8_(message, &i3, &n3, msgsent, const_cast<char *> (ft8msgbits),
                    const_cast<int *> (itone), (FCL)37, (FCL)37);
            if (!should_block_generated_transmit (QString::fromLatin1 (msgsent), m_tune)) {
              int nsym=79;
              int nsps=4*1920;
              float fsample=48000.0;
              float bt=2.0;
              float f0=ui->TxFreqSpinBox->value() - m_operatingFrequency.audioOffset ();
              int icmplx=0;
              int nwave=nsym*nsps;
              gen_ft8wave_(const_cast<int *>(itone),&nsym,&nsps,&bt,&fsample,&f0,nbm_foxwave (),
                           nbm_foxwave (),&icmplx,&nwave);
              if(SpecOp::FOX == m_specOp) {
                //Fox must generate the full Tx waveform, not just an itone[] array.
                QString fm = QString::fromStdString(message).trimmed();
                clearFoxTxMessages();
                foxGenWaveform(0,fm);
                foxcom_.nslots=1;
                foxcom_.nfreq=ui->TxFreqSpinBox->value();
                if(m_config.split_mode()) foxcom_.nfreq = foxcom_.nfreq - m_operatingFrequency.audioOffset ();  //Fox Tx freq
                QString foxCall=m_config.my_callsign() + "         ";
                ::memcpy(foxcom_.mycall, foxCall.toLatin1(), sizeof foxcom_.mycall); //Copy Fox callsign into foxcom_
                bool bSuperFox=m_config.superFox();
                auto fname {QDir::toNativeSeparators(m_config.writeable_data_dir().absoluteFilePath("sfox_1.dat")).toLocal8Bit()};
                foxcom_.bMoreCQs=ui->cbMoreCQs->isChecked();
                foxcom_.bSendMsg=ui->cbSendMsg->isChecked();
                memcpy(foxcom_.textMsg, m_freeTextMsg.leftJustified(26,' ').toLatin1(),26);
                foxgen_(&bSuperFox, fname.constData(), (FCL)fname.size());
                if(bSuperFox) {
                  if(sfox_tx()) {
                    displayFoxTxMsgs();
                    writeFoxTxMsgs();
                  }
                }
              }
            }
          }
        }
        if(m_mode=="FT4") {
          int ichk=0;
          char ft4msgbits[77];
          genft4_(message, &ichk, msgsent, const_cast<char *> (ft4msgbits),
                  const_cast<int *>(itone), (FCL)37, (FCL)37);
          if (!should_block_generated_transmit (QString::fromLatin1 (msgsent), m_tune)) {
            int nsym=103;
            int nsps=4*576;
            float fsample=48000.0;
            float f0=ui->TxFreqSpinBox->value() - m_operatingFrequency.audioOffset ();
            int nwave=(nsym+2)*nsps;
            int icmplx=0;
            gen_ft4wave_(const_cast<int *>(itone),&nsym,&nsps,&fsample,&f0,nbm_foxwave (),
                         nbm_foxwave (),&icmplx,&nwave);
          }
        }
        if(m_mode=="FST4" or m_mode=="FST4W") {
          int ichk=0;
          int iwspr=0;
          char fst4msgbits[101];
          QString wmsg;
          if(m_mode=="FST4W") {
            iwspr = 1;
            wmsg=WSPR_message();
            ba=wmsg.toLatin1();
            ba2msg(ba,message);
          }
          genfst4_(message,&ichk,msgsent,const_cast<char *> (fst4msgbits),
                   const_cast<int *>(itone), &iwspr, (FCL)37, (FCL)37);
          if (!should_block_generated_transmit (QString::fromLatin1 (msgsent), m_tune)) {
            int hmod=1;
            if(m_config.x2ToneSpacing()) hmod=2;
            if(m_config.x4ToneSpacing()) hmod=4;
            int nsps=720;
            if(m_TRperiod==30) nsps=1680;
            if(m_TRperiod==60) nsps=3888;
            if(m_TRperiod==120) nsps=8200;
            if(m_TRperiod==300) nsps=21504;
            if(m_TRperiod==900) nsps=66560;
            if(m_TRperiod==1800) nsps=134400;
            nsps=4*nsps;                           //48000 Hz sampling
            int nsym=160;
            float fsample=48000.0;
            float dfreq=hmod*fsample/nsps;
            float f0=ui->TxFreqSpinBox->value() - m_operatingFrequency.audioOffset () + 1.5*dfreq;
            if(m_mode=="FST4W") f0=ui->WSPRfreqSpinBox->value() - m_operatingFrequency.audioOffset () + 1.5*dfreq;
            int nwave=(nsym+2)*nsps;
            int icmplx=0;
            if (nwave > int (NBM_FOXWAVE_N))   // T1: FST4 lunghi tolti (D6)
              {
                LOG_WARN ("TX FST4: periodo troppo lungo per NBMODES (" << m_TRperiod << " s), trasmissione rifiutata");
                return;
              }
            gen_fst4wave_(const_cast<int *>(itone),&nsym,&nsps,&nwave,
                          &fsample,&hmod,&f0,&icmplx,nbm_foxwave (),nbm_foxwave ());
          }
        }
        if(m_mode=="Q65") {
          int i3=-1;
          int n3=-1;
          int iflag=0;
          if(m_specOp==SpecOp::Q65_PILEUP && !m_q65PileupCopiedLastRxCall.isEmpty () &&
             m_q65PileupCopiedLastRxCall == Radio::base_callsign (ui->dxCallEntry->text ())) {
            iflag=1;
          }
          m_q65PileupCopiedLastRxCall.clear();  // single-consume: don't let a stale match ride a later Tx
          genq65_(message, &ichk,msgsent, const_cast<int *>(itone), &i3, &n3, &iflag, (FCL)37, (FCL)37);
          if (!should_block_generated_transmit (QString::fromLatin1 (msgsent), m_tune)) {
            int nsps=1800;
            if(m_TRperiod==30) nsps=3600;
            if(m_TRperiod==60) nsps=7200;
            if(m_TRperiod==120) nsps=16000;
            if(m_TRperiod==300) nsps=41472;
            int nsps4=4*nsps;                           //48000 Hz sampling
            int nsym=85;
            float fsample=48000.0;
            int nwave=(nsym+2)*nsps4;
            int icmplx=0;
            float f0=ui->TxFreqSpinBox->value()-m_operatingFrequency.audioOffset ();
            double toneSpacing=fsample/nsps4;
            genwave_(const_cast<int *>(itone),&nsym,&nsps4,&nwave,
                     &fsample,&toneSpacing,&f0,&icmplx,nbm_foxwave (),nbm_foxwave ());
          }
        }
      }
      msgsent[msgsent_length]=0;
    }

    QString const generated_message = QString::fromLatin1(msgsent);
    if (should_block_generated_transmit (generated_message, m_tune)) {
      m_currentMessageType = previous_message_type;
      m_tx_when_ready = false;
      ptt1Timer.stop ();
      m_btxok = false;
      m_bTxTime = false;
      m_restart = false;
      if (m_beaconTxController.txLifecycle () == BeaconTx::TxLifecycle::StartRequested)
        {
          auto const failedPlanId = m_beaconTxController.txPlanId ();
          processBeaconActions (m_beaconTxController.txStartResult (
            failedPlanId, false));
          processBeaconActions (m_beaconTxController.txStopped (failedPlanId));
        }
      show_generated_message_error ();
      m_nbmHuntTxBlocked = m_nbmMaHalt = true;   // IC8TEM-Claude (4/12, revisione): niente giro TX accesa/bloccata con la Caccia
      if (m_auto) auto_tx_mode (false);
      if (m_transmitting) {
        stopTx ();
      } else {
        g_iptt = 0;
      }
      statusUpdate ();
      return;
    }

    clear_generated_message_error ();
    if (m_lastMessageSent != previous_message
        || m_lastMessageType != previous_message_type)
      {
        m_lastMessageSent = previous_message;
        m_lastMessageType = previous_message_type;
      }
    m_currentMessage = generated_message;
    if (m_currentMessage != previous_message) statusUpdate ();

    if(m_QSOProgress==REPORT || m_QSOProgress==ROGER_REPORT) m_bSentReport=true;
    if(m_bSentReport and (m_QSOProgress<REPORT or m_QSOProgress>ROGER_REPORT)) m_bSentReport=false;
    if(SpecOp::EU_VHF==m_specOp) {
      if(m_ntx==2) m_xSent=ui->tx2->text().right(13);
      if(m_ntx==3) m_xSent=ui->tx3->text().right(13);
    }
    if(SpecOp::FIELD_DAY==m_specOp or SpecOp::RTTY==m_specOp) {
      if(m_ntx==2 or m_ntx==3) {
        QStringList t=ui->tx2->text().split(' ', SkipEmptyParts);
        int n=t.size();
        if (n > 3) m_xSent=t.at(n-2) + " " + t.at(n-1);
      }
    }
    if (g_iptt == 1 && m_iptt0 == 0 && m_config.radio_mode_ready ()) {
      if (m_mode != "JTTY")
        {
          beginTxEvidenceSession ();
        }
      m_config.transceiver_ptt (true);
      m_tx_when_ready = true;
      if (m_tx_inhibited) startTxAudioAfterPttDelay ();
    }

    m_bCallingCQ = 6 == m_ntx
      || m_currentMessage.contains (cq_or_qrz_message_regexp);
    m_maxPoints=-1;

    if (m_tune) {
      m_currentMessage = "TUNE";
      m_currentMessageType = -1;
    }
    bool const superFoxFoxTx = m_mode=="FT8" && m_config.superFox() && m_specOp==SpecOp::FOX;
    if(m_restart && SpecOp::FOX!=m_specOp && nbmMaEchoTx ()) {}   // MA a piu' slot: una riga per slot (4/12)
    else if(m_restart) {
      if(!superFoxFoxTx && m_mode!="JTTY") write_all("Tx",m_currentMessage);
      if (m_config.TX_messages () and m_mode!="Echo" and !superFoxFoxTx) {
        ui->decodedTextBrowser2->displayTransmittedText(m_currentMessage.trimmed(),m_mode,
                     ui->TxFreqSpinBox->value(),m_bFastMode,m_TRperiod,m_config.superFox());
        }
    }

    auto t2 = QDateTime::currentDateTimeUtc ().toString ("hhmm");
    icw[0] = 0;
    auto msg_parts = m_currentMessage.split (' ', SkipEmptyParts);
    if (msg_parts.size () > 2) {
      // clean up short code forms
      msg_parts[0].remove (QChar {'<'});
      msg_parts[0].remove (QChar {'>'});
      msg_parts[1].remove (QChar {'<'});
      msg_parts[1].remove (QChar {'>'});
    }
    auto is_73 = message_is_73 (m_currentMessageType, msg_parts);
    m_sentFirst73 = is_73
      && !message_is_73 (m_lastMessageType, m_lastMessageSent.split (' ', SkipEmptyParts));
    auto const previousCompletion = m_qsoCompletion;
    bool const repeatRr73 = updateRepeatTransmission (msg_parts);
    bool const firstRepeat = repeatRr73 && previousCompletion != m_qsoCompletion;
    // IC8TEM-Claude (miglioria 3/12): in Multi Answer a slot simultanei (MAP) la sequenza, il log e il
    // ritorno al CQ li gestisce nbmMaMultiStep (vedi sotto, «disable TX on 73»)
    bool const nbmMaDriving = m_nbmMaOn && nbmMaSlotsEffective () > 1 && !m_nbmMaTxMsgs.isEmpty ();
    // IC8TEM-Claude (9/12, voce 5): quando parte il mio RR73 il QSO va nel log subito, senza la finestra di
    // conferma e anche con «Chiedi di registrare»/«Registra in automatico» spenti (come il Fox); il 73
    // dell'altro che arriva dopo non lo registra una seconda volta (guardia V11 in scheduleLogQso)
    nbm::logguard::EndOfQso endState;
    endState.endMessage = firstRepeat || m_sentFirst73 || (is_73 && CALLING == m_QSOProgress);
    endState.rr73 = nbm::logguard::carriesRr73 (msg_parts);
    endState.tune = m_tune;
    endState.calling = CALLING == m_QSOProgress;
    endState.maDriving = nbmMaDriving;
    endState.ownLogPath = SpecOp::FOX == m_specOp || SpecOp::HOUND == m_specOp
      || (m_mode == "FT4" && SpecOp::NA_VHF == m_specOp && m_config.NCCC_Sprint ());
    endState.loggingEnabled = m_config.prompt_to_log () || m_config.autoLog ();
    endState.hasDxCall = !m_hisCall.isEmpty ();
    auto const endLog = nbm::logguard::endLog (endState);
    if (endLog != nbm::logguard::EndLog::NotEnd) {
      m_qsoStop=t2;
      if(m_config.id_after_73 ()) {
        icw[0] = m_ncw;
      }
      // IC8TEM-Claude (4/12, collaudo): con la MA a slot il QSO e' gia' registrato da nbmMaLogSlot quando
      // parte l'RR73; qui si registrava una seconda volta (CT7AUJ e R7OV doppi nel registro) e la TX si spegneva
      if (endLog == nbm::logguard::EndLog::MaHandles) {}
      else if (endLog == nbm::logguard::EndLog::AutoAtRr73)
        {
        if (nbmRepeatTx () && (m_mode=="MSK144" or m_mode=="Q65") && m_ntx != 4) cease_auto_Tx_after_QSO ();
        LOG_INFO ("Parte il mio RR73 a " << m_hisCall.toStdString () << ": QSO nel log senza finestra di conferma");
        scheduleLogQso (true, true);
        }
      else if (endLog == nbm::logguard::EndLog::Upstream)
        {
        if (nbmRepeatTx () && (m_mode=="MSK144" or m_mode=="Q65") && m_ntx != 4) cease_auto_Tx_after_QSO ();
        if (m_mode=="FT4" && SpecOp::NA_VHF==m_specOp && m_config.NCCC_Sprint()) {}
        // IC8TEM-Claude (8/12, voce 0, IC8TEM: «A fine periodo di TX»): RR73/73 messo in aria a periodo iniziato
        // dalla fase tardiva: si registra quando la TX finisce (stopTx), un Halt prima della fine lo annulla
        else if (m_restart && m_nbmTxSwitchInAir) {
          m_nbmTxSwitchLogPending = true;
          LOG_INFO ("CAMBIO TX IN ARIA: «" << m_currentMessage.simplified ().toStdString ()
                    << "» in aria, il QSO si registra a fine periodo di TX");
        }
        else scheduleLogQso();
        }
      else
        {
          if (!repeatRr73) cease_auto_Tx_after_QSO ();
        }
    }

    bool b=("FT8"==m_mode or "FT4"==m_mode or "Q65"==m_mode or "JT65"==m_mode or "JT9"==m_mode) and nbm::shown (ui->cbAutoSeq)
        && ui->cbAutoSeq->isEnabled () && ui->cbAutoSeq->isChecked ();
    // IC8TEM-Claude (miglioria 3/12): in Multi Answer a slot simultanei (MAP) NON applicare
    // il "disable TX on 73" ne' il reset a CQ. La MA trasmette RR73 (e l'SMSG "<a> RR73; <b> <me> rpt")
    // a OGNI periodo ed e' nbmMaMultiStep a gestire la sequenza e il ritorno al CQ a coda vuota.
    // Senza questo guardiano, dopo ogni RR73 il programma faceva auto_tx_mode(false)+Tx6 e la TX si
    // spegneva ("si e' fermato e non va avanti" / "di nuovo non e' partito"); inoltre l'SMSG compound,
    // che inizia con RR73, veniva costruito ma non emesso. Il percorso seriale (slot effettivi <=1) e
    // l'FT8 normale restano invariati: nbmMaTxMsgs e' pieno solo quando guida la MA simultanea.
    // IC8TEM-Claude (11/12, voce 237, idea da Decodium 4 di IU8LMC): corrispondente debole (rapporto mandato <= soglia
    // della scheda «Varie»): dopo il primo RR73 la TX resta accesa e l'RR73 si ripete 1-3 volte, cosi' un RR73 perso
    // non lascia il QSO a meta'. Il log resta al primo RR73 (m_sentFirst73 e' falso sulle ripetizioni).
    bool const nbmWeakRr73Msg = msg_parts.contains (QStringLiteral ("RR73")) || msg_parts.contains (QStringLiteral ("RRR"));
    bool nbmWeakHold = false;
    if (nbmMaDriving) {}
    else if (is_73) nbmWeakHold = nbmWeakRr73Hold (m_sentFirst73, nbmWeakRr73Msg, g_iptt == 1 && m_iptt0 == 0);
    else nbmWeakRr73Reset ("messaggio cambiato");
    if(is_73 and (m_config.disable_TX_on_73() or b) and !nbmMaDriving and !nbmWeakHold) {
      m_nextCall="";  //### Temporary: disable use of "TU;" messages;
      if(m_nextCall!="") {
        useNextCall();
      } else {
        // IC8TEM-Claude (11/12, voce 190, revisione): «Disabilita Tx dopo l'invio 73» dell'operatore vale anche in EME
        if(nbm::q65eme::repeatAfter73 (nbmQ65Eme (), m_config.repeat_Tx (), m_config.disable_TX_on_73 ())
           && (m_mode=="MSK144" or m_mode=="Q65")) {
           if (!repeatRr73) startWaitRetry(true, int(20000.0*m_TRperiod), m_dateTimeSeqStart, false);  // send RR73 up to 10 times
        } else {
          {
            // IC8TEM-Claude (4/12, revisione): fine normale del QSO, non e' uno stop che blocca la Caccia
            QScopedValueRollback<bool> qsoEnd {m_nbmHuntTxBlocked};
            auto_tx_mode (false);
          }
          if(b) {
            m_ntx=6;
            ui->txrb6->setChecked(true);
            m_QSOProgress = CALLING;
          }
        }
      }
    }

    // IC8TEM-Claude (11/12, voce 178, proposta FSK441 5, IC8TEM: «CW ID: sì, a fine QSO»): in FSK441/JT6M il messaggio e'
    // testo libero (tipo -1): message_is_73 qui sopra non lo riconosce mai e il «CW ID dopo il 73» di WSJT-X non partiva.
    // Il 73 FSK441 porta l'identificativo in CW: di serie (NBM/Fsk441CwId) o con la casella di WSJT-X. Il Modulator, nei
    // modi veloci, lo suona negli ultimi 5 s del periodo al posto della coda dell'onda MSHV (come MSK144)
    // IC8TEM-Claude (11/12, revisione dell'unione 1.8.0): dopo la voce 148 nbmFsk441Active () vale anche per ISCAT e MSKMS; il CW ID e' stato chiesto solo per FSK441/JT6M
    if (nbmFsk441Active () && (m_nbmPing->msMode () == "FSK441" || m_nbmPing->msMode () == "JT6M")
        && !m_tune && m_ncw > 0 && nbm::fsk441::endsQso (m_currentMessage)
        && (m_config.id_after_73 () || m_settings->value ("NBM/Fsk441CwId", true).toBool ()))
      {
        icw[0] = m_ncw;
        LOG_INFO ("TX " << m_nbmPing->msMode () << ": \"" << m_currentMessage.trimmed () << "\" con l'identificativo in CW negli ultimi 5 s del periodo");
      }

    if(m_config.id_interval () >0) {
      int nmin=(m_sec0-m_secID)/60;
      if(m_sec0<m_secID) nmin=m_config.id_interval();
      if(nmin >= m_config.id_interval()) {
        icw[0]=m_ncw;
        m_secID=m_sec0;
      }
    }

    if ((m_currentMessageType < 6 || 7 == m_currentMessageType)
        && msg_parts.length() >= 3
        && (msg_parts[1] == m_config.my_callsign () ||
            msg_parts[1] == m_baseCall))
    {
      int i1;
      bool ok;
      i1 = msg_parts[2].toInt(&ok);
      if(ok and i1>=-50 and i1<50)
      {
        m_rptSent = msg_parts[2];
        m_qsoStart = t2;
      } else {
        if (msg_parts[2].mid (0, 1) == "R")
        {
          i1 = msg_parts[2].mid (1).toInt (&ok);
          if (ok and i1 >= -50 and i1 < 50)
          {
            m_rptSent = msg_parts[2].mid (1);
            m_qsoStart = t2;
          }
        }
      }
    }
    m_restart=false;
    m_nbmTxSwitchInAir = false;   // voce 0: vale solo per il ricalcolo appena fatto
//----------------------------------------------------------------------
  } else {
    if (!m_auto && m_sentFirst73) {
      m_sentFirst73 = false;
    }
  }

  if (g_iptt == 1 && m_iptt0 == 0) {
    m_nbmLastTxStartMs = QDateTime::currentMSecsSinceEpoch ();   // IC8TEM-Claude (11/12, revisione 1.9.0): TX partita davvero
    auto const& current_message = QString::fromLatin1 (msgsent);
    // IC8TEM-Claude (5/12 notte, IC8TEM: «ripetizioni regolabili, 4 di serie»): l'auto-sequenza FT8/FT4/FT2 che
    // ripete lo stesso messaggio senza risposta per N volte torna al CQ (NBM/AutoSeqRepeats, 0 = mai). Solo con
    // Auto Seq acceso; non con Multi Answer (ha le sue prove), attivita' speciali (Fox/Hound, contest), CQ (Tx6),
    // RR73/RRR (Tx4: il QSO e' gia' fatto da parte mia) e testo libero (Tx5). Il watchdog resta com'e'.
    // Si contano solo ripetizioni di fila (una TX ogni due periodi): una pausa, Halt, Enable TX spento
    // o un nuovo doppio clic ripartono da 1, e cosi' ogni risposta del DX a me (decodifica, sopra).
    bool nbmBackToCq = false;
    bool nbmRepeatStop = false;   // O10: TX fermata dopo le ripetizioni (questa TX parte e si registra, poi si ferma)
    {
      // IC8TEM-Claude (10/12, voce 101): la regola e' in widgets/NbmAutoSeqRepeat.hpp (provata da test_nbm_wp_collaudo);
      // non vale mentre l'aggancio della voce 90 chiama il suo DX (li' conta il watchdog)
      auto const bare = current_message.simplified ();
      int const maxRep = m_settings->value ("NBM/AutoSeqRepeats", 4).toInt ();
      nbm::repeat::Context rc;
      rc.maxRepeats = maxRep;
      rc.thenCq = m_settings->value ("NBM/AutoSeqRepeatsCq", false).toBool ();
      rc.txEnabled = m_auto;
      rc.autoSeq = nbm::shown (ui->cbAutoSeq) && ui->cbAutoSeq->isEnabled () && ui->cbAutoSeq->isChecked ();
      rc.tune = m_tune;
      rc.multiAnswer = m_nbmMaOn;
      rc.specialOperation = SpecOp::NONE != m_specOp;
      rc.mode = m_mode;
      rc.ntx = m_ntx;
      rc.callArmCalling = m_nbmCallArm.state () == nbm::CallArmState::Calling
        && nbm::CallArm::sameCall (m_hisCall, m_nbmCallArm.call ());
      nbm::repeat::State rs {m_nbmRepeatMsg, m_nbmRepeatCount, m_nbmRepeatLastMs};
      auto const outcome = nbm::repeat::onTxStart (rc, current_message, QDateTime::currentMSecsSinceEpoch (), m_TRperiod, rs);
      m_nbmRepeatMsg = rs.message;
      m_nbmRepeatCount = rs.count;
      m_nbmRepeatLastMs = rs.lastMs;
      if (rc.callArmCalling && maxRep > 0 && m_auto)
        LOG_INFO ("TX: \"" << bare.toStdString () << "\" dell'aggancio a " << m_nbmCallArm.call ().toStdString ()
                  << ": ripetizioni senza risposta non contate, vale il watchdog");
      // IC8TEM-Claude (9/12, osservazione O10): con «poi CQ» spento (di serie) finite le ripetizioni si ferma la TX
      // (come il watchdog: Enable TX spento, il DX resta), senza passare al CQ
      if (outcome == nbm::repeat::Outcome::Stop)
        {
          LOG_INFO ("TX: \"" << bare.toStdString () << "\" ripetuto " << maxRep << " volte senza risposta: TX fermata (\"poi CQ\" spento)");
          QTimer::singleShot (0, this, [this] {
              requestTxStop (TxEvidence::TxStopReason::Watchdog);
              if (m_auto) auto_tx_mode (false);
            });
          nbmRepeatStop = true;
        }
      else if (outcome == nbm::repeat::Outcome::BackToCq)
        {
          LOG_INFO ("TX: \"" << bare.toStdString () << "\" ripetuto " << maxRep << " volte senza risposta: torno al CQ");
          ui->dxCallEntry->clear ();
          ui->dxGridEntry->clear ();
          genStdMsgs (m_rpt);
          selectTx6Message ();
          m_restart = true;   // la TX appena partita riparte subito col CQ (registrato dal passaggio di m_restart)
          nbmBackToCq = true;
        }
    }
    // IC8TEM-Claude (11/12, voce 250, IC8TEM: «da 250 a 255», JTDX rc4 «Disable Tx if station not decoded N periods in
    // row»): se il DX non e' stato decodificato in N periodi di ricezione di fila (nessuna riga che parte da lui) la TX si
    // ferma come col watchdog. Spento di serie (NBM/DxNotDecodedPeriods = 0). Regola in widgets/NbmJtdxSeq.hpp.
    if (!nbmBackToCq && !nbmRepeatStop)
      {
        nbm::jtdxseq::HeardContext hc;
        hc.maxPeriods = m_settings->value ("NBM/DxNotDecodedPeriods", 0).toInt ();
        hc.txEnabled = m_auto;
        hc.autoSeq = nbm::shown (ui->cbAutoSeq) && ui->cbAutoSeq->isEnabled () && ui->cbAutoSeq->isChecked ();
        hc.tune = m_tune;
        hc.multiAnswer = m_nbmMaOn;
        hc.specialOperation = SpecOp::NONE != m_specOp;
        hc.callArmCalling = m_nbmCallArm.state () == nbm::CallArmState::Calling
          && nbm::CallArm::sameCall (m_hisCall, m_nbmCallArm.call ());
        hc.mode = m_mode;
        hc.ntx = m_ntx;
        hc.dx = Radio::base_callsign (ui->dxCallEntry->text ().trimmed ().toUpper ());
        if (nbm::jtdxseq::onTxStartHeard (hc, current_message, QDateTime::currentMSecsSinceEpoch (), m_TRperiod, m_nbmDxHeard))
          {
            // IC8TEM-Claude (11/12, IK0NHT via IC8TEM: «se io ti chiamo per x volte senza averti decodificato nbmode si
            // dovrebbe mettere in waiting anziche' necessariamente fermarsi»): con «poi attendi il DX»
            // (NBM/DxNotDecodedWait) dopo lo stop si arma l'aggancio della voce 90 sul DX, che lo richiama da solo
            // appena torna a farsi decodificare. Decisione in nbm::jtdxseq::notHeardAction (test_nbm_call_arm).
            auto const dxField = ui->dxCallEntry->text ().trimmed ().toUpper ();
            // revisione 11/12: con Caccia, Multi Answer o Fox/Hound l'aggancio non scatterebbe mai: solo stop
            bool const armBlocked = m_specOp == SpecOp::FOX || m_specOp == SpecOp::HOUND || m_nbmMaOn || m_nbmHuntOn;
            auto const action = nbm::jtdxseq::notHeardAction (m_settings->value ("NBM/DxNotDecodedWait", false).toBool (),
                                                              armBlocked, m_nbmCallArm.armed (),
                                                              nbm::CallArm::sameCall (dxField, m_nbmCallArm.call ()));
            bool const wait = action == nbm::jtdxseq::NotHeardAction::Wait;
            bool const keep = action == nbm::jtdxseq::NotHeardAction::KeepArm;
            LOG_INFO ("TX: " << hc.dx.toStdString () << " non decodificato per " << hc.maxPeriods
                      << " periodi di fila: TX fermata (voce 250, DX non decodificato)");
            QTimer::singleShot (0, this, [this, wait, keep, dxField] {
                requestTxStop (TxEvidence::TxStopReason::Watchdog);
                if (m_auto) auto_tx_mode (false);
                if (!wait && !keep) return;
                // revisione di rel1100: aggancio gia' armato su di lui (a mano o dalla voce 250): resta com'e', senza
                // riarmo (niente limiti della voce 250 su un aggancio dell'operatore, conto dei richiami intatto)
                if (m_nbmCallArm.armed () && nbm::CallArm::sameCall (dxField, m_nbmCallArm.call ()))
                  {
                    LOG_INFO ("AGGANCIO: gia' armato su " << m_nbmCallArm.call ().toStdString ()
                              << (m_nbmCallArmAuto ? " (dalla voce 250)" : " (dall'operatore)") << ", resta com'e'");
                    nbmCallArmDecorate ();
                    return;
                  }
                if (keep) return;   // nel frattempo disarmato (Halt, tasto destro): niente attesa nuova
                if (m_nbmCallArm.arm (dxField))
                  {
                    m_nbmCallArmAuto = true;
                    LOG_INFO ("AGGANCIO: armato su " << m_nbmCallArm.call ().toStdString ()
                              << " dopo la voce 250 (\"poi attendi il DX\"), quando ricompare TX al massimo per "
                              << nbm::CallArm::maxCycles (m_config.watchdog (), m_TRperiod) << " cicli, al massimo "
                              << nbm::jtdxseq::autoWaitMaxCalls << " richiami");
                    statusBar ()->showMessage (tr ("%1 not decoded: Tx off, waiting for %1 (Tx starts again as soon as it is decoded)")
                                               .arg (m_nbmCallArm.call ()), 8000);
                  }
                else
                  LOG_INFO ("AGGANCIO: \"" << dxField.toStdString () << "\" non e' un nominativo, niente attesa (solo stop)");
                nbmCallArmDecorate ();
              });
            nbmRepeatStop = true;
          }
      }
    // IC8TEM-Claude (6/12, voce 9b, IC8TEM: «si rinuncia dopo un tempo regolabile senza ping del corrispondente,
    // 10 minuti di serie»): QSO random nei modi MS (MSK144, FSK441, JTMS, ISCAT, JT6M, MSKMS). Se dalla prima TX
    // verso il DX, o dal suo ultimo ping, passano N minuti (NBM/MsGiveUpMin, 0 = mai) senza che lo si senta, si
    // torna al CQ come per le ripetizioni FT8. Solo con Auto acceso e mentre si chiama lui (non col CQ, Tx6).
    if (!nbmBackToCq && !nbmRepeatStop)
      {
        auto const bare = current_message.simplified ();
        auto const dx = Radio::base_callsign (ui->dxCallEntry->text ().trimmed ().toUpper ());
        int const giveUpMin = m_settings->value ("NBM/MsGiveUpMin", 10).toInt ();
        qint64 const nowMs = QDateTime::currentMSecsSinceEpoch ();
        bool const applies = giveUpMin > 0 && m_auto && !m_tune && nbmIsMsMode () && !dx.isEmpty () && m_ntx != 6
          && !bare.startsWith (QLatin1String ("CQ ")) && SpecOp::NONE == m_specOp
          && !m_nbmSked.active ();   // IC8TEM-Claude (11/12, voce 178, proposta 8): lo sked finisce a tempo, non per rinuncia
        if (!applies) m_nbmMsQsoCall.clear ();
        else
          {
            if (dx != m_nbmMsQsoCall) {m_nbmMsQsoCall = dx; m_nbmMsQsoStartMs = nowMs;}
            qint64 since = m_nbmMsQsoStartMs;
            if (m_nbmMsHeardCall == dx && m_nbmMsHeardMs > since) since = m_nbmMsHeardMs;
            if (nowMs - since >= qint64 (giveUpMin) * 60000)
              {
                LOG_INFO ("MS: nessun ping di " << dx.toStdString () << " da " << (nowMs - since) / 60000
                          << " min (limite " << giveUpMin << "): rinuncio al QSO e torno al CQ");
                m_nbmMsQsoCall.clear ();
                ui->dxCallEntry->clear ();
                ui->dxGridEntry->clear ();
                genStdMsgs (m_rpt);
                selectTx6Message ();
                m_restart = true;
                nbmBackToCq = true;
              }
          }
      }
    // IC8TEM-Claude (7/12, voce 16, IC8TEM: «applicare davvero i modi per banda (warn/restrizione)»): durante
    // la FT8 Activity, su 144/432 un modo fuori regolamento (NBM/Rules/Modes/<banda>) da' un avviso, una volta per
    // banda e modo nella sessione. Solo avviso: la TX non viene fermata (decisione in REQUISITI, 7/12).
    if (!m_tune && ((m_nbmFt8Activity && m_nbmFt8Activity->isChecked ()) || m_nbmActActive))
      {
        auto const band = nbm::ruleBandKey (m_operatingFrequency.rx () / 1.e6);
        if (!band.isEmpty ())
          {
            // default come in nbmFirstRun: chi ha installato prima del 3/12 non ha la chiave
            auto const rule = m_settings->value ("NBM/Rules/Modes/" + band,
                                                 band == QLatin1String ("1296") ? QString {} : QStringLiteral ("FT8,FT4")).toString ();
            auto const key = band + '/' + m_mode;
            if (!nbm::ruleAllows (rule, m_mode) && !m_nbmRuleWarned.contains (key))
              {
                m_nbmRuleWarned.insert (key);
                LOG_WARN ("FT8 Activity: " << m_mode.toStdString () << " in " << band.toStdString ()
                          << " MHz non e' fra i modi del regolamento (" << rule.toStdString () << "): solo avviso, TX non fermata");
                showStatusMessage (tr ("FT8 Activity: %1 is not an allowed mode on %2 MHz (rules: %3)")
                                   .arg (m_mode, band, rule));
              }
          }
      }
    // IC8TEM-Claude (11/12, voce 178, proposta 17, IC8TEM: «QRV FSK441 144.370 1st all'avvio del CQ», «con la conferma»):
    // al primo CQ FSK441 su una frequenza/periodo il messaggio QRV per la chat KST resta pronto nella riga di invio
    if (!m_tune && !nbmBackToCq && m_ntx == 6 && nbmFsk441Active () && !m_nbmKstWin.isNull ())
      {
        auto const qrv = nbm::fsk441::kstQrvText (m_nbmPing->msMode (), qint64 (m_operatingFrequency.rx ()), m_txFirst);
        if (qrv != m_nbmKstQrvKey && nbmFsk441KstPropose ({}, qrv)) m_nbmKstQrvKey = qrv;
      }
    // NBMODES: il testo trasmesso resta nel log verboso, con il contatore del watchdog
    if (!nbmBackToCq) nbmMaTxStarted ();   // W2: chi ho chiamato e quando
    if (!nbmBackToCq) nbmCqReturnMemorize (current_message);   // voce 350: dove si chiama CQ, per «Rientro CQ»
    LOG_INFO ("TX: messaggio \"" << current_message.trimmed ().toStdString () << "\" a " << ui->TxFreqSpinBox->value ()
              << " Hz, watchdog " << m_idleMinutes << "/" << m_config.watchdog () << " min"
              << (current_message != m_msgSent0 ? " (messaggio nuovo: watchdog azzerato)" : "")
              << (nbmBackToCq ? " (sostituito subito dal CQ, non registrato)" : ""));
    if(m_config.watchdog () && m_mode!="WSPR" && m_mode!="FST4W"
       && current_message != m_msgSent0) {
      tx_watchdog (false);  // in case we are auto sequencing
      m_msgSent0 = current_message;
    }

    if (m_mode != "FST4W" && m_mode != "WSPR" && m_mode!="Echo")
      {
        bool const superFoxFoxTx = m_mode=="FT8" && m_config.superFox() && m_specOp==SpecOp::FOX;
        bool const maEcho = SpecOp::FOX!=m_specOp && nbmMaEchoTx ();   // MA a piu' slot: una riga per slot (4/12)
        if(!nbmBackToCq && !maEcho && !m_tune && !superFoxFoxTx && m_mode!="JTTY") {
          write_all("Tx",m_currentMessage);
        }
          if (!nbmBackToCq && !maEcho && m_config.TX_messages () && !m_tune && SpecOp::FOX!=m_specOp && m_mode != "JTTY") {
              ui->decodedTextBrowser2->displayTransmittedText(current_message.trimmed(),
              m_mode,ui->TxFreqSpinBox->value(),m_bFastMode,m_TRperiod,m_config.superFox());
          }
      }

    switch (m_ntx)
    {
      case 1: m_QSOProgress = REPLYING; break;
      case 2: m_QSOProgress = REPORT; break;
      case 3: m_QSOProgress = ROGER_REPORT; break;
      case 4: m_QSOProgress = ROGERS; break;
      case 5: m_QSOProgress = SIGNOFF; break;
      case 6: m_QSOProgress = CALLING; break;
      default: break;             // determined elsewhere
    }
    m_transmitting = true;
    nbmSdrTxNotify ();   // IC8TEM-Claude (12/12, voce 392, revisione della sera punto 9): pausa SDR subito, non al giro del timer
    transmitDisplay (true);
    statusUpdate ();
  }

  if((!m_btxok && m_btxok0 && g_iptt==1)) {
    stopTx();
    if ("1" == m_env.value ("WSJT_TX_BOTH", "0")) {
      m_txFirst = !m_txFirst;
      ui->txFirstCheckBox->setChecked (m_txFirst);
    }
  }

  if(m_startAnother && !m_wav_load_coordinator.isLoading ()) {
    if(m_mode=="MSK144") {
      m_wait++;
    }
    if(m_mode!="MSK144" or m_wait>=4) {
      m_wait=0;
      m_startAnother=false;
      on_actionOpen_next_in_directory_triggered();
    }
  }

  if(m_mode=="FT8" or m_mode=="MSK144" or m_mode=="FT4" or m_mode=="Q65") {
    if(ui->txrb1->isEnabled() and
       (SpecOp::NA_VHF==m_specOp or
        SpecOp::FIELD_DAY==m_specOp or
        SpecOp::RTTY==m_specOp or
        SpecOp::WW_DIGI==m_specOp or
        SpecOp::ARRL_DIGI==m_specOp or
        SpecOp::Q65_PILEUP==m_specOp)) {
      //We're in a contest-like mode other than EU_VHF: start QSO with Tx2.
      ui->tx1->setEnabled(false);
      ui->txb1->setEnabled(false);
    }
    if(!ui->tx1->isEnabled() and SpecOp::EU_VHF==m_specOp) {
      //We're in EU_VHF mode: start QSO with Tx1.
      ui->tx1->setEnabled(true);
      ui->txb1->setEnabled(true);
    }
  }
  if(m_mode=="Echo" and !m_monitoring and !m_auto and !m_diskData) m_echoRunning=false;

  if(m_mode=="Q65") {
    bool qmap_hasDecodes=false;
    bool qmap_batchComplete=false;
    int qmap_requestedKHz=0;
    if (qmap_decoder_region_available && ipc_qmap && mem_qmap.lock ()) {
      int n=0;
      if(decoderBusy ()) n=1;
      ipc_qmap->decodes.nWDecoderBusy=n;
      n=0;
      if(m_transmitting) n=m_TRperiod;
      ipc_qmap->decodes.nWTransmitting=n;
      if(ipc_qmap->decodes.ndecodes > 0) {
        memcpy(&qmapcom, &ipc_qmap->decodes, sizeof(qmapcom));  //Fetch the new decode(s)
        qmap_hasDecodes=true;
      }
      qmap_batchComplete=acknowledgeQMapDecodeBatch(ipc_qmap->decodes);
      if(ipc_qmap->decodes.kHzRequested>0) {
        qmap_requestedKHz=ipc_qmap->decodes.kHzRequested;
        ipc_qmap->decodes.kHzRequested=0;
      }
      mem_qmap.unlock();
    }
    if(qmap_hasDecodes) readWidebandDecodes();
    if(qmap_batchComplete) m_fetched=0;
    if(qmap_requestedKHz>0) {
      requestNominalFrequencyChange (
        (m_operatingFrequency.rx ()/1000000)*1000000 + 1000*qmap_requestedKHz,
        FrequencyRequestOrigin::Automatic);
    }
  } else {
    // IC8TEM-Claude (17/12, voce 487, IC8TEM: «cerca prima eventuali fonti di blocco del programma»): qui si prendeva il
    // semaforo di sistema «mem_qmap» 10 volte al secondo anche senza QMAP. La chiave e' la stessa per QMAP e per tutte le
    // istanze di NBMODES (seconda istanza per un'altra radio) e QSharedMemory::lock non ha limite di tempo: se un altro
    // processo muore mentre lo tiene (chiusura forzata, voce 479) il semaforo di Windows non torna libero e la finestra
    // resta ferma qui per sempre. Ora si guarda prima, senza lock, se QMAP ha chiesto qualcosa (un int, letto ogni
    // 100 ms: una lettura vecchia si corregge al giro dopo) e si prende il lock solo allora.
    if (qmap_decoder_region_available && ipc_qmap
        && *static_cast<volatile int *> (&ipc_qmap->decodes.kHzRequested) != 0 && mem_qmap.lock ()) {
      ipc_qmap->decodes.kHzRequested=0;
      mem_qmap.unlock ();
    }
  }

  {
    QByteArray qmap_decodeRow;
    QMapClickAction qmap_clickAction=QMapClickAction::None;
    bool qmap_hasClickRequest=false;
    // IC8TEM-Claude (17/12, voce 487): lock solo se QMAP ha lasciato un clic (vedi sopra)
    if (qmap_click_mailbox_available && ipc_qmap
        && *static_cast<volatile QMapClickAction *> (&ipc_qmap->click.action) != QMapClickAction::None
        && mem_qmap.lock ()) {
      if (ipc_qmap->click.action != QMapClickAction::None) {
        qmap_decodeRow = QByteArray {ipc_qmap->click.selectedDecode,
                                    static_cast<int> (QMapDecodeRowSize)};
        qmap_clickAction = ipc_qmap->click.action;
        ipc_qmap->click.action = QMapClickAction::None;
        qmap_hasClickRequest = true;
      }
      mem_qmap.unlock ();
    }
    // UI and rig updates must not hold the shared-memory lock used by QMAP's decoder.
    if (qmap_clickAction == QMapClickAction::Disarm) {
      if(m_mode=="Q65" && SpecOp::NONE==m_specOp && ui->autoButton->isChecked()) {
        ui->autoButton->click();
      }
    } else if (qmap_hasClickRequest) {
      auto const record = parseQMapDecodeRecord (qmap_decodeRow);
      if (record) qmapCallSandP (*record,
        qmap_clickAction == QMapClickAction::SelectAndEnableTx);
    }
  }

//Once per second (onesec)
  if(nsec != m_sec0) {
    if (m_mode == "Q65" && m_specOp == SpecOp::NONE
        && nsec / 30 != m_sec0 / 30 && !m_EMECall.isEmpty()
        && qmapcom.nQDecoderDone != 2) {
      refreshQmapActiveStations(nowUtc);
    }
    logDecoderProgress();
    //    qDebug()   << "AAA" << nsec % 60;
    // reset earlyDecodes for 2-stage or 3-stage decoding, or if QRG > 45 MHz
    if (m_mode=="FT8" && !m_diskData && ((m_multithreadFT8 && m_ft8DecoderStart<2) or m_operatingFrequency.rx ()>45000000)) {
      QDateTime now = QDateTime::currentDateTimeUtc();
      int s = now.time().toString("ss").toInt();
      if (m_ft8DecoderStart<2 or m_operatingFrequency.rx ()>45000000) {
        if ((s == 7 || s == 22 ||s == 37 || s == 52) && decoderBusy ()) {
          recoverDecoderAtBoundary ("FT8 early-decode boundary", false);
        }
        if (s == 10 || s == 25 ||s == 40 || s == 55) earlyDecodes = "";
      }
    }

    // reset blank line for MSK144
    if (m_mode=="MSK144") {
      QDateTime now = QDateTime::currentDateTimeUtc();
      int s = now.time().toString("ss").toInt();
      if ((m_TRperiod==5 && (s==0 || s==5 || s==10 || s==15 || s==20 || s==25 || s==30 || s==35 || s==40 || s==45 || s==50 || s==55))
          or (m_TRperiod==10 && (s==0 || s==10 || s==20 || s==30 || s==40 || s==50))
          or (m_TRperiod==15 && (s==0 || s==15 || s==30 || s==45))
          or (m_TRperiod==30 && (s==0 || s==30))) {
        BlankLineInserted = false;
        m_dateTimeSeqStart = qt_truncate_date_time_to (QDateTime::currentDateTimeUtc (), m_TRperiod * 1.e3);
      }
    }

    if (m_tune && !m_footswitchTune && m_config.tune_watchdog() && !(m_mode=="WSPR" || m_mode=="FST4W")) {
        QString remtime;
        remtime = QString::asprintf("%.0f s",tuneATU_Timer.remainingTime()/1000.0);
        ui->tuneButton->setText(remtime);  // display Tune watchdog countdog
    }

    // prevent tuning on top of a SuperFox message
    if (SpecOp::HOUND==m_specOp && m_config.superFox() && m_tune) {
      QDateTime now = QDateTime::currentDateTimeUtc();
      int s = now.time().toString("ss").toInt();
      if ((s >= 0 && s < 15) || (s >= 30 && s < 45)) ui->tuneButton->click ();
    }

    if(m_mode=="FST4") chk_FST4_freq_range();
    if( SpecOp::HOUND == m_specOp ) {
      qint32 tHound=QDateTime::currentMSecsSinceEpoch()/1000 - m_tAutoOn;
      //To keep calling Fox, Hound must reactivate Enable Tx at least once every 2 minutes
      if(m_ntx==1 and m_auto) {
        if(tHound >= 180 and tHound < 240 and !normalWatchdogWarningActive ()) {
          watchdog_label.setText (" HWD:2m ");
        }
        if(tHound >= 240 and tHound < 300) {
          nbmSetStyleSheet (watchdog_label, "QLabel{color: #000000; background-color: #ffff00}");
          watchdog_label.setText (" HWD:1m ");
        }
        if(tHound >= 300) {
          auto_tx_mode(false);
          statusUpdate ();
          nbmSetStyleSheet (watchdog_label, "QLabel{color: #ffffff; background-color: #ff0000}");
          watchdog_label.setText (" HWD:0m ");
        }
      }
    }

    progressBar.setVisible(m_mode != "JTTY");
    // turn the progressbar red during transmission
    if(m_config.progressBar_red()) {
      if(m_transmitting) {
        if (m_useDarkStyle) {
          nbmSetStyleSheet (progressBar, QString("QProgressBar {color: #ffffff; text-align: center;} QProgressBar::chunk {background-color: #ff0000;}"));
          progressBar.setFormat ("%v/%m");
          } else {
#ifdef WIN32
            if(m_TRperiod > 99) {
              nbmSetStyleSheet (progressBar, QString("QProgressBar {color: #000000; text-align: right; margin-right: 4em;} QProgressBar::chunk {background-color: #ff0000;}"));
              progressBar.setFormat ("%v/%m ");
            } else {
              nbmSetStyleSheet (progressBar, QString("QProgressBar {color: #000000; text-align: right; margin-right: 3em;} QProgressBar::chunk {background-color: #ff0000;}"));
              progressBar.setFormat ("%v/%m  ");
            }
#else
            nbmSetStyleSheet (progressBar, QString("QProgressBar {color: #000000; text-align: center;} QProgressBar::chunk {background-color: #ff4141;}"));
            progressBar.setFormat ("%v/%m");
#endif
          }
      } else {
#ifdef __APPLE__
        if (m_useDarkStyle) {
          nbmSetStyleSheet (progressBar, QString("QProgressBar {color: #ffffff; text-align: center;} QProgressBar::chunk {background-color: #1464A0;}"));   // for macOS
        } else {
          nbmSetStyleSheet (progressBar, QString("QProgressBar {color: #000000; text-align: center;} QProgressBar::chunk {background-color: #96C9F6;}"));   // for macOS
        }
#else
        nbmSetStyleSheet (progressBar, "");
#endif
        progressBar.setFormat ("%v/%m");
      }
    } else {
#ifdef __APPLE__
      if (m_useDarkStyle) {
        nbmSetStyleSheet (progressBar, QString("QProgressBar {color: #ffffff; text-align: center;} QProgressBar::chunk {background-color: #1464A0;}"));   // for macOS
      } else {
        nbmSetStyleSheet (progressBar, QString("QProgressBar {color: #000000; text-align: center;} QProgressBar::chunk {background-color: #96C9F6;}"));   // for macOS
      }
#else
      nbmSetStyleSheet (progressBar, "");
#endif
      progressBar.setFormat ("%v/%m");
    }
    if(m_mode=="Echo") {
      progressBar.setMaximum(3);
      int n=0;
      if(m_transmitting or m_monitoring) n=int(m_s6)%3;
      progressBar.setValue(n);
    }
    if(m_mode!="Echo" && m_mode!="JTTY") {
      if(m_monitoring or m_transmitting) {
        progressBar.setMaximum(m_TRperiod);
        int isec=int(fmod(tsec,m_TRperiod));
        if(m_TRperiod-int(m_TRperiod)>0.0) {
          QString progBarLabel;
          progBarLabel = progBarLabel.asprintf("%d/%3.1f",isec,m_TRperiod);
          progressBar.setFormat (progBarLabel);
        }
        progressBar.setValue(isec);
      } else {
        progressBar.setValue(0);
      }
    }

    astroUpdate ();

    if(m_transmitting) {
      char s[42];
      if(SpecOp::FOX==m_specOp and ui->tabWidget->currentIndex()==fox_queue_tab_index) {
        snprintf(s,sizeof(s),"Tx:  %d Slots",foxcom_.nslots);
      } else {
        snprintf(s,sizeof(s),"Tx: %s",msgsent);
      }
      m_nsendingsh=0;
      if(s[4]==64) m_nsendingsh=1;
      if(m_nsendingsh==1 or m_currentMessageType==7) {
        nbmSetStyleSheet (tx_status_label, "QLabel{color: #000000; background-color: #66ffff}");
      } else if(m_nsendingsh==-1 or m_currentMessageType==6) {
        nbmSetStyleSheet (tx_status_label, "QLabel{color: #000000; background-color: #ffccff}");
      } else {
        nbmSetStyleSheet (tx_status_label, "QLabel{color: #000000; background-color: #ffff33}");
      }
      if(m_tune) {
        tx_status_label.setText("Tx: TUNE");
      } else {
        if(m_mode=="Echo") {
          tx_status_label.setText("Tx: ECHO");
        } else {
          s[40]=0;
          QString t{QString::fromLatin1(s)};
          if(SpecOp::FOX==m_specOp and ui->tabWidget->currentIndex()==fox_queue_tab_index and foxcom_.nslots==1) {
              t=m_fm1.trimmed();
          }
          if(m_mode=="FT4" or m_mode == "JTTY") t="Tx: "+ m_currentMessage;
          if (m_mode == "JTTY") {
            tx_status_label.setToolTip (t);
            tx_status_label.setAccessibleDescription (t);
            t = tx_status_label.fontMetrics ().elidedText (
              t, Qt::ElideRight, qMax (100, statusBar ()->width () / 4));
          }
          tx_status_label.setText(t.trimmed());
        }
      }
    } else if(m_generated_message_error && !m_tx_watchdog) {
      update_generated_message_error ();
    } else if(m_monitoring) {
      if (!m_tx_watchdog && m_config.radio_mode_ready ()) {
        nbmSetStyleSheet (tx_status_label, "QLabel{color: #000000; background-color: #00ff00}");
        auto t = tr ("Receiving");
        // switching tx_status_label text and color when filters are enabled
        if (((SpecOp::NONE==m_specOp or SpecOp::HOUND==m_specOp) && !m_config.filters_for_Wait_and_Pounce_only() &&
             (m_config.Blacklisted () or m_config.Whitelisted ())) or nbmCqOnlyFilters ()
              or ui->actionHideToday->isChecked() or ui->actionHideIgnored->isChecked()
              or ui->actionHideTerritory1->isChecked() or ui->actionHideTerritory2->isChecked()
              or ui->actionHideTerritory3->isChecked() or ui->actionHideTerritory4->isChecked()
              or ui->actionHideB4->isChecked() or ui->actionHideEU->isChecked() or ui->actionHideAS->isChecked()
              or ui->actionHideNA->isChecked() or ui->actionHideSA->isChecked() or ui->actionHideAF->isChecked()
              or ui->actionHideOC->isChecked() or ui->actionHideAN->isChecked()) {
          tx_status_label.setMinimumSize (QSize  {120, 18});
          if (ui->cbBypass->isChecked()) {
            if (ui->cbCQonly->isChecked()) {
              nbmSetStyleSheet (tx_status_label, "QLabel{color: #000000; background-color: #00ffff}");
              t = tr (" Receiving, Filters On ");
            } else {
              nbmSetStyleSheet (tx_status_label, "QLabel{color: #000000; background-color: #00ff00}");
              t = tr (" Receiving, Filters bypassed ");
            }
          } else {
            nbmSetStyleSheet (tx_status_label, "QLabel{color: #000000; background-color: #00ffff}");
            t = tr (" Receiving, Filters On ");
          }
        } else {
          tx_status_label.setMinimumSize (QSize  {100, 18});
          nbmSetStyleSheet (tx_status_label, "QLabel{color: #000000; background-color: #00ff00}");
        }
        if(m_mode=="MSK144") {
          int npct=int(100.0*m_fCPUmskrtd/0.298667);
          if(npct>90) nbmSetStyleSheet (tx_status_label, "QLabel{color: #000000; background-color: #ff0000}");
          t += QString {"   %1%"}.arg (npct, 2);
        }
        tx_status_label.setText (t);
      }
      transmitDisplay(false);
    } else if (!m_diskData && !m_tx_watchdog && m_config.radio_mode_ready ()) {
      nbmSetStyleSheet (tx_status_label, "");
      tx_status_label.setText(m_mode == "JTTY" ? tr("Stopped") : QString{});
    }
    if (m_tx_inhibited && !m_tx_watchdog && !m_generated_message_error) {
      nbmSetStyleSheet (tx_status_label, 
        "QLabel{color: #ffffff; background-color: #cc0000; font-weight: bold}");
      tx_status_label.setText (tr ("TX inhibited"));
    }
    updateRadioModeStatus ();

    QDateTime t = QDateTime::currentDateTimeUtc();
    QString utc = t.date().toString("yyyy MMM dd") + "\n " +
      t.time().toString() + " ";
//    QString utc = t.time().toString();      // UR for AL version use this and disable the 2 lines above
    ui->labUTC->setText(utc);
    if (m_bestSP.timeout (t)) setBestSPArmed (false, tr ("Best S+P timed out."));
    if(!m_monitoring and !m_diskData) ui->signal_meter_widget->setValue(0,0);
    m_sec0=nsec;
    displayDialFrequency ();
    nbmCqReturnUpdate ();   // IC8TEM-Claude (11/12, voce 350): pulsante «Rientro CQ» acceso/spento, fumetto
  }
  m_iptt0=g_iptt;
  m_btxok0=m_btxok;

  if(m_tci_audio) {
      Q_EMIT m_config.transceiver_volume(m_config.volume());
  }

  QString const cqOnlyText = m_config.highlight_73() ? QStringLiteral ("CQ/73") : QStringLiteral ("CQ only");
  if (ui->cbCQonly->text () != cqOnlyText)
    {
      ui->cbCQonly->setText (cqOnlyText);
      updateMainWindowControlSizes ();
    }
  if (m_config.highlight_73()) {
      ui->cbCQonly->setToolTip("CQ or 73 messages only.");
  } else {
      ui->cbCQonly->setToolTip("CQ messages only.");
  }
  check_button_color();
}               //End of guiUpdate

void MainWindow::useNextCall()
{
  ui->dxCallEntry->setText(m_nextCall);
  m_nextCall="";
  if(m_nextGrid.contains(MainWindow::grid_regexp)) {
    ui->dxGridEntry->setText(m_nextGrid);
    m_ntx=2;
    ui->txrb2->setChecked(true);
  } else {
    m_ntx=3;
    ui->txrb3->setChecked(true);
  }
  genStdMsgs(m_nextRpt);
}

bool MainWindow::startTx2()
{
  if (m_nbmAutoTestRunning)
    {
      LOG_WARN ("TX: bloccata durante il collaudo automatico");
      return false;
    }
  // IC8TEM-Claude (10/12, voce 202, revisione): anche l'avvio diretto (JTTY da MMTTY/N1MM, PTT a VOX) non passa
  // durante l'ascolto a rotazione delle bande
  if (nbm::rxhop::txBlocked (m_nbmRxHopOn))
    {
      LOG_WARN ("TX: bloccata, ascolto a rotazione delle bande acceso");
      return false;
    }
  // IC8TEM-Claude (17/12, voce 485): anche l'avvio diretto (JTTY, PTT a VOX) con la radio di un altro NBMODES
  if (nbmListenOnlyBlocksTx ()) return false;
  // IC8TEM-Claude (5/12, B2): avvio diretto senza guiUpdate (JTTY da MMTTY/N1MM, PTT a VOX):
  // anche qui niente TX con la coppia crossband se la radio non e' sul dial TX calcolato
  if (g_iptt == 0 && m_nbmXbandOn && !nbmCrossbandTxOk (true)) return false;
  // IC8TEM-Claude (11/12, revisione voce 212): stesso avvio diretto (JTTY, PTT a VOX): anche il blocco della TX fra
  // istanze, che altrimenti si controlla solo in guiUpdate
  if (g_iptt == 0 && !nbmTxLockOk ()) return false;
  if (!m_config.radio_mode_ready () && (g_iptt != 1 || m_config.radio_mode_yielded ()))
    {
      LOG_WARN ("TX: audio non avviato, la radio non e' pronta (controllo del modo in corso o ceduto)");
      return false;
    }
  LOG_INFO ("TX: avvio dell'audio, modo " << m_mode.toStdString ());
  if (jttyDrainInProgress()) return false;
  bool const jtty = m_jttyTxLifecycle.active () && !m_tune;
  if (m_mode == "JTTY" && !m_tune
      && (!jtty || jttyTxCommittedSamples () <= 0)) {
    return false;
  }
  bool modulator_active;
  bool const tci_active = jtty
      ? m_jttyTxLifecycle.backend () == JttyTxLifecycle::Backend::Tci
      : m_tci_tx_audio;
  if (tci_active) modulator_active=m_tci_mod_active;
  else modulator_active=m_modulator->isActive ();
  if (!modulator_active) { // TODO - not thread safe
    double fSpread=0.0;
    double snr=99.0;
    QString t=ui->tx5->currentText();
    if(t.mid(0,1)=="#") fSpread=t.mid(1,5).toDouble();
    if (tci_active) Q_EMIT m_config.transceiver_spread(fSpread);
    else m_modulator->setSpread(fSpread); // TODO - not thread safe
    t=ui->tx6->text();
    if(t.mid(0,1)=="#") snr=t.mid(1,5).toDouble();
    if(snr>0.0 or snr < -50.0) snr=99.0;
    if((m_ntx==6 or m_ntx==7) and m_config.force_call_1st() and
       autoRespondPolicy () == AutoRespondPolicy::None) {
      ui->cbAutoSeq->setChecked(true);
      ui->respondComboBox->setCurrentIndex (
        ui->respondComboBox->findData (static_cast<int> (AutoRespondPolicy::First)));
    }
    auto const beaconPlanId = m_beaconTxController.txPlanId ();
    auto const beaconMessage = !m_tune
      && m_beaconTxController.txLifecycle () == BeaconTx::TxLifecycle::StartRequested;
    transmit (snr);
    if (beaconMessage)
      {
        processBeaconActions (m_beaconTxController.txStartResult (beaconPlanId, true));
      }
    ui->signal_meter_widget->setValue(0,0);
    if(m_mode=="Echo" and !m_tune) m_bTransmittedEcho=true;

    if((m_mode=="WSPR" or m_mode=="FST4W") and !m_tune) {
      if (m_config.TX_messages ()) {
        t = " Transmitting " + m_mode + " ----------------------- " +
          m_config.bands ()->find (m_operatingFrequency.rx ());
        t=beacon_start_time (m_TRperiod / 2) + ' ' + t.rightJustified (66, '-');
        ui->decodedTextBrowser->insertText(t);
      }
      write_all("Tx",m_currentMessage);
      if(m_position != 0) ui->decodedTextBrowser->horizontalScrollBar()->setValue(m_position);
    }
    return true;
  }
  if (m_beaconTxController.txLifecycle () == BeaconTx::TxLifecycle::StartRequested)
    {
      processBeaconActions (m_beaconTxController.txStartResult (
        m_beaconTxController.txPlanId (), false));
      if (m_transmitting) stopTx ();
    }
  return false;
}

void MainWindow::beginTxEvidenceSession ()
{
  m_txEvidenceSession = TxEvidence::TxPlaybackDiagnostics::allocateSessionId ();
  m_pendingTxStopReason = TxEvidence::TxStopReason::NormalEnd;
}

void MainWindow::beginTxEvidenceGeneration (qint64 committedEndSample, bool targetKnown)
{
  if (!m_txEvidenceSession.isValid ())
    {
      beginTxEvidenceSession ();
    }
  if (m_txEvidenceSourceSession == m_txEvidenceSession &&
      m_txEvidenceGeneration.isValid ())
    {
      m_txPlaybackDiagnostics.stop (m_txEvidenceSourceSession,
                                    m_txEvidenceGeneration,
                                    TxEvidence::TxStopReason::NormalEnd, 0);
    }
  m_txEvidenceSourceSession = m_txEvidenceSession;
  m_txEvidenceGeneration = TxEvidence::TxPlaybackDiagnostics::allocateGeneration ();
  TxEvidence::TxStartSnapshot snapshot;
  snapshot.session_id = m_txEvidenceSourceSession;
  snapshot.generation = m_txEvidenceGeneration;
  snapshot.mode = m_mode;
  snapshot.sample_rate_hz = TX_SAMPLE_RATE;
  snapshot.committed_end_sample = committedEndSample;
  snapshot.target_known = targetKnown;
  snapshot.diagnostic = QStringLiteral ("awaiting backend source commit");
  m_txPlaybackDiagnostics.commitStart (snapshot);
  auto const sessionId = m_txEvidenceSourceSession;
  auto const generation = m_txEvidenceGeneration;
  auto const mode = m_mode;
  auto const tuning = m_tune;
  QTimer::singleShot (0, this, [this, sessionId, generation, mode, tuning] {
    LOG_INFO (QString ("TX playout evidence begin session=%1 generation=%2 mode=%3 tuning=%4\n%5")
              .arg (sessionId.value ()).arg (generation.value ()).arg (mode)
              .arg (tuning)
              .arg (nbm::txDumpForSession (m_txPlaybackDiagnostics.diagnosticDump (), sessionId.value ())));   // voce 396
  });
}

void MainWindow::recordTxSourceCommit (TxEvidence::TxStartSnapshot const& snapshot)
{
  if (!snapshot.session_id.isValid () || !snapshot.generation.isValid ()) return;
  if (!m_txPlaybackDiagnostics.commitStart (snapshot))
    {
      m_txPlaybackDiagnostics.commitTarget (snapshot.session_id, snapshot.generation,
                                             snapshot.committed_end_sample,
                                             snapshot.target_known,
                                             snapshot.diagnostic);
    }
  if ((snapshot.mode == "WSPR" || snapshot.mode == "FST4W")
      && snapshot.session_id == m_txEvidenceSession
      && snapshot.session_id == m_txEvidenceSourceSession
      && snapshot.generation == m_txEvidenceGeneration)
    {
      processBeaconActions (m_beaconTxController.messageStarted (
        m_beaconTxController.txPlanId ()));
    }
  LOG_INFO (QString ("TX playout evidence source commit session=%1 generation=%2\n%3")
            .arg (snapshot.session_id.value ()).arg (snapshot.generation.value ())
            .arg (nbm::txDumpForSession (m_txPlaybackDiagnostics.diagnosticDump (), snapshot.session_id.value ())));   // voce 396
}

void MainWindow::recordRawTxPlayout (TxEvidence::TxRawPlayoutSnapshot const& snapshot)
{
  m_txPlaybackDiagnostics.observe (snapshot);
}

void MainWindow::noteTxStopReason (TxEvidence::TxStopReason reason)
{
  // NBMODES: chi ferma la TX resta nel log verboso (IC-7300: PTT che cade dopo 2 s senza audio, 29/11)
  // IC8TEM-Claude (12/12, log di IZ7NLJ, IC8TEM: «tutte»): ogni tentativo CAT fallito passa di qui (motivo 3, errore) e
  // il registro aveva 101 righe «TX: motivo di arresto 3 ... g_iptt 0 trasmissione false auto false tune false» senza
  // nessuna TX da fermare (18:59-20:04). Ora la riga solo se c'era qualcosa da fermare.
  bool const active = g_iptt == 1 || m_transmitting || m_auto || m_tune;
  if (reason != TxEvidence::TxStopReason::NormalEnd && active)
    // IC8TEM-Claude (4/12, log IK0NHT): aggiunto il motivo 5 (arresto automatico anti-QRM)
    LOG_WARN ("TX: motivo di arresto " << int (reason) << " (1 operatore, 2 watchdog, 3 errore, 4 cambio modo, "
              << "5 DX in QSO con un altro sulla mia frequenza TX), "
              << "g_iptt " << g_iptt << " trasmissione " << m_transmitting << " auto " << m_auto << " tune " << m_tune);
  if (m_pendingTxStopReason == TxEvidence::TxStopReason::NormalEnd &&
      reason != TxEvidence::TxStopReason::NormalEnd)
    {
      m_pendingTxStopReason = reason;
    }
}

void MainWindow::noteTxModeChange (QString const& mode)
{
  if (mode != m_mode) endQsoRepeat (QsoRepeatEnd::Superseded);
  if (m_mode == "JTTY" && mode != m_mode) {
    bool const resume = m_monitoring;
    // Drain the old stream before a timed mode can reuse reference-filter history.
    drainJttyReceive();
    if (resume) QTimer::singleShot(0, this, [this, mode] {
      if (!m_closing && m_mode == mode) monitor(true);
    });
  }
  if (mode != m_mode)
    {
      cancelPendingFt8Decode ("mode changed");
      setBestSPArmed (false);
    }
  if (mode != m_mode && m_beaconTxController.active ())
    {
      processBeaconActions (m_beaconTxController.exitMode ());
    }
  if (mode != m_mode && (m_transmitting || g_iptt == 1
                         || m_jttyTxLifecycle.active ()
                         || !m_jttyTransmitQueue.empty ()))
    {
      noteTxStopReason (TxEvidence::TxStopReason::ModeChange);
      if (m_jttyTxLifecycle.active () || !m_jttyTransmitQueue.empty ()) stopTx ();
    }
}

void MainWindow::updateModeControlLock ()
{
  bool enabled = !m_modeLocked && !m_transmitting
    && !m_jttyTxLifecycle.active () && m_jttyTransmitQueue.empty ();
#ifdef WIN32
  enabled = enabled && !m_mmttyHandoff.active ();
#endif
  ui->menuMode->setEnabled (enabled);
  for (auto * button : {ui->houndButton, ui->ft8Button, ui->ft4Button,
                        ui->msk144Button, ui->q65Button, ui->jt65Button,
                        ui->echoButton})
    {
      button->setEnabled (enabled);
    }
}

int MainWindow::txStopTailMs (bool tciAudio) const
{
  return TxEvidence::TxPlaybackDiagnostics::decisionFor (
    m_pendingTxStopReason, tciAudio || m_jttyTxLifecycle.active ()).tail_ms;
}

void MainWindow::stopTxEvidence (int tailMs)
{
  if (!m_txEvidenceSession.isValid ()) return;
  if (!m_txEvidenceGeneration.isValid () ||
      m_txEvidenceSourceSession != m_txEvidenceSession)
    {
      beginTxEvidenceGeneration ();
    }
  m_txPlaybackDiagnostics.stop (m_txEvidenceSession, m_txEvidenceGeneration,
                                m_pendingTxStopReason, tailMs);
  auto const sessionId = m_txEvidenceSession;
  auto const generation = m_txEvidenceGeneration;
  QTimer::singleShot (tailMs + 1, this, [this, sessionId, generation] {
    LOG_INFO (QString ("TX playout evidence stop session=%1 generation=%2\n%3")
              .arg (sessionId.value ()).arg (generation.value ())
              .arg (nbm::txDumpForSession (m_txPlaybackDiagnostics.diagnosticDump (), sessionId.value ())));   // voce 396
  });
  m_txEvidenceSession = TxEvidence::TxSessionId::invalid ();
}

void MainWindow::captureJttyTxEvidenceTotals (qint64 servedSamples,
                                               qint64 totalSamples,
                                               QString const& diagnostic)
{
  if (!m_txEvidenceSourceSession.isValid () || !m_txEvidenceGeneration.isValid ()) return;
  if (servedSamples >= 0)
    {
      m_txPlaybackDiagnostics.observeSourceProgress (m_txEvidenceSourceSession,
                                                      m_txEvidenceGeneration,
                                                      servedSamples, totalSamples,
                                                      diagnostic);
    }
  m_txPlaybackDiagnostics.commitTarget (m_txEvidenceSourceSession,
                                         m_txEvidenceGeneration,
                                         totalSamples > 0 ? totalSamples - 1 : -1,
                                         totalSamples > 0,
                                         servedSamples < 0 ? diagnostic : QString ());
}

void MainWindow::stopTx()
{
  nbmTxSwitchTxEnded (false);   // IC8TEM-Claude (8/12, voce 0): QSO chiusi da un cambio in aria, a fine periodo
  auto const jttyStop = m_jttyTxLifecycle.beginStop ();
  bool const jttyTx = bool (jttyStop);
#ifdef WIN32
  bool const abnormalJttyStop = jttyTx
    && m_pendingTxStopReason != TxEvidence::TxStopReason::NormalEnd;
#endif
  bool const tciAudio = jttyTx
      ? jttyStop->backend == JttyTxLifecycle::Backend::Tci : m_tci_tx_audio;
  int const stopTxDelayMs = txStopTailMs (tciAudio);
  if (jttyTx) {
    m_delayedJttyStopContext = *jttyStop;
    interruptJttyTx();
  } else if (!m_jttyTransmitQueue.empty ()) {
    auto const cancelled = m_jttyTransmitQueue.cancel ();
    for (auto requestId : cancelled) {
      Q_EMIT jttyTextRejected (requestId, JttyTxRejectReason::Aborted);
    }
    m_jttyQueueNotice = tr ("JTTY transmission cancelled; some text may already have transmitted.");
    updateJttySendButton ();
    if (!m_transmitting && g_iptt != 1) return;
  }
  if (tciAudio) Q_EMIT m_config.transceiver_modulator_stop();
  else Q_EMIT endTransmitMessage ();
  if (jttyTx && !tciAudio) {
    Q_EMIT endJttyStream ();
  }
  if (jttyTx) {
    m_jttyTxWatchdog.stop ();
    m_jttyEnqueueWatchdog.stop ();
    m_jttyTxLifecycle.markBackendStopRouted (*jttyStop);
    m_jttyTxLifecycle.reset ();
    m_pendingJttyMessages.clear ();
  }
  m_btxok = false;
  m_transmitting = false;
  nbmSdrTxNotify ();   // IC8TEM-Claude (12/12, voce 392, revisione della sera punto 9): fine vera della TX alla sorgente SDR
  g_iptt=0;
  updateModeControlLock ();
  if (!m_tx_watchdog && !m_generated_message_error) {
    tx_status_label.setStyleSheet("");
    tx_status_label.setText("");
    if (!m_tx_inhibited && m_mode == "JTTY") {
      tx_status_label.setToolTip ({});
      tx_status_label.setAccessibleDescription ({});
    }
  }
  if (tciAudio) {
    ptt0Timer.start(stopTxDelayMs);
  } else {
    ptt0Timer.start(stopTxDelayMs);
    monitor (true);
    statusUpdate ();
  }
  stopTxEvidence (stopTxDelayMs);
#ifdef WIN32
  if (abnormalJttyStop && !m_preserveMmttyOutputDuringStop) {
    finalizeMmttyExternalAbort ();
  }
#endif
}

void MainWindow::stopTx2()
{
  // Preserve the originating plan IDs for delayed PTT-off completion; the live
  // mode may no longer be the mode that started Tx or Tune.
  auto const beaconTxPlanId = m_beaconTxController.txPlanId ();
  auto const beaconTunePlanId = m_beaconTxController.tunePlanId ();
  bool const delayedJtty = m_delayedJttyStopContext.backend
    != JttyTxLifecycle::Backend::None;
  bool const tciAudio = delayedJtty
    ? m_delayedJttyStopContext.backend == JttyTxLifecycle::Backend::Tci
    : m_tci_tx_audio;
  if (tciAudio) {
      Q_EMIT m_config.transceiver_ptt (false);      //Lower PTT
      monitor (true);
      statusUpdate ();
  } else {
    m_config.transceiver_ptt (false); //Lower PTT
  }
  if (m_mode == "JT9" && m_bFast9
      && nbm::shown (ui->cbAutoSeq) && ui->cbAutoSeq->isEnabled () && ui->cbAutoSeq->isChecked ()
      && m_ntx == 5 && m_nTx73 >= 5) {
    on_stopTxButton_clicked ();
    m_nTx73 = 0;
  }
  nbmTxLockTick ();   // IC8TEM-Claude (10/12, voce 212): PTT abbassato, il gruppo di blocco si libera
  processBeaconActions (m_beaconTxController.txStopped (beaconTxPlanId));
  if (m_beaconTxController.tuneKind () != BeaconTx::TuneKind::None)
    {
      processBeaconActions (m_beaconTxController.tuneCompleted (beaconTunePlanId));
    }
  keep_last_tx_label = true;
  QString const lastTx = tr ("Last Tx: %1").arg (m_currentMessage.trimmed());
  last_tx_label.setToolTip (lastTx);
  last_tx_label.setAccessibleDescription (lastTx);
  last_tx_label.setText (m_mode == "JTTY"
    ? last_tx_label.fontMetrics ().elidedText (
        lastTx, Qt::ElideRight, qMax (150, statusBar ()->width () / 4))
    : lastTx);
#ifdef WIN32
  resumeMmttyHandoff ();
#endif
  m_delayedJttyStopContext = {};
  if (m_mode == "JTTY") feedJttyTransmitQueue ();
  if (m_rx_audio_buffer_restart_pending) applyRxAudioBufferSize ();
}

int MainWindow::rxAudioBufferFrames () const
{
  return RxAudioBufferPolicy::select (m_rx_audio_buffer_frames_override,
                                      ui->actionFull_Duplex_Mode->isChecked ());
}

void MainWindow::startSoundcardInputStream ()
{
  m_rx_audio_buffer_frames_active = rxAudioBufferFrames ();
  m_rx_audio_buffer_restart_pending = false;
  Q_EMIT startAudioInputStream (m_config.audio_input_device ()
                                , m_rx_audio_buffer_frames_active
                                , m_detector, m_downSampleFactor
                                , m_config.audio_input_channel ());
}

// Full Duplex was toggled: reopen the soundcard capture stream if the
// buffer size it needs has changed. Never while transmitting -- the
// restart is deferred to stopTx2 () -- so a Duplex transmission is not
// interrupted.
void MainWindow::applyRxAudioBufferSize ()
{
  if (m_tci_audio || m_closing) return;
  if (rxAudioBufferFrames () == m_rx_audio_buffer_frames_active)
    {
      m_rx_audio_buffer_restart_pending = false;
      return;
    }
  if (m_transmitting || g_iptt == 1)
    {
      m_rx_audio_buffer_restart_pending = true;
      return;
    }
  startSoundcardInputStream ();
  if (!m_monitoring) Q_EMIT suspendAudioInputStream ();
}

QString MainWindow::expandTxMacros(QString const& message) const
{
  auto const parts = message.split (' ', SkipEmptyParts);
  if (parts.isEmpty () ||
      (parts.front ().compare ("$DX", Qt::CaseInsensitive) != 0 &&
       parts.front ().compare ("$DXCALL", Qt::CaseInsensitive) != 0)) {
    return message;
  }

  auto const dxBase = Radio::base_callsign (m_hisCall);
  if (dxBase.isEmpty ()) {
    return message;
  }

  auto const macroIndex = message.indexOf (parts.front ());
  auto const rest = message.mid (macroIndex + parts.front ().size ()).trimmed ();
  return rest.isEmpty () ? dxBase : dxBase + " " + rest;
}

void MainWindow::ba2msg(QByteArray ba, char message[])             //ba2msg()
{
  int iz=ba.length();
  for(int i=0; i<37; i++) {
    if(i<iz) {
      if(int(ba[i])>=97 and int(ba[i])<=122) ba[i]=int(ba[i])-32;
      message[i]=ba[i];
    } else {
      message[i]=32;
    }
  }
  message[37]=0;
}

void MainWindow::on_txFirstCheckBox_stateChanged(int nstate)        //TxFirst
{
  // IC8TEM-Claude (11/12, voce 178, proposta 8, IC8TEM: «1st/2nd fissati per tutto lo sked»): durante lo sked il periodo di
  // TX resta quello dell'inizio, chiunque lo cambi (doppio clic su una riga, risposta automatica, clic per sbaglio)
  if (m_nbmSked.active () && m_mode == "MSK144" && (nstate == 2) != m_nbmSked.lockTxFirst (nstate == 2))
    {
      LOG_INFO ("Sked: periodo di TX lasciato a " << (m_nbmSked.txFirst () ? "1st" : "2nd") << " (cambio rifiutato)");
      showStatusMessage (tr ("Sked: the Tx period stays %1 until the sked ends (Sked button in the MS display)")
                         .arg (m_nbmSked.txFirst () ? QStringLiteral ("1st") : QStringLiteral ("2nd")));
      ui->txFirstCheckBox->setChecked (m_nbmSked.txFirst ());
      return;
    }
  m_txFirst = (nstate==2);
}

void MainWindow::set_dateTimeQSO(int m_ntx)
{
    // m_ntx = -1 resets to default time
    // Our QSO start time can be fairly well determined from Tx 2 and Tx 3 -- the grid reports
    // If we CQ'd and sending sigrpt then 2 minutes ago n=2
    // If we're on msg 3 then 3 minutes ago n=3 -- might have sat on msg1 for a while
    // If we've already set our time on just return.
    // This should mean that Tx2 or Tx3 has been repeated so don't update the start time
    // We reset it in several places
    if (m_ntx == -1) { // we use a default date to detect change
      m_dateTimeQSOOn = QDateTime {};
    }
    else if (m_dateTimeQSOOn.isValid ()) {
        return;
    }
    else { // we also take of m_TRperiod/2 to allow for late clicks
      auto now = QDateTime::currentDateTimeUtc();
      m_dateTimeQSOOn = now.addSecs (-(m_ntx - 2) * int(m_TRperiod) -
                                     int(fmod(double(now.time().second()),m_TRperiod)));
      m_nbmQsoMyCall = m_config.my_callsign (); m_nbmQsoMyGrid = m_config.my_grid ();   // sottoprofili
    }
}

void MainWindow::set_ntx(int n)                                   //set_ntx()
{
  if (n != m_ntx) clear_generated_message_error ();
  m_ntx=n;
}

void MainWindow::selectTxNextMessage(int n)
{
  auto *button = txNextButtons().at(n - 1);
  if (!button->isEnabled()) return;
  button->setChecked(true);
  set_ntx(n);
}

void MainWindow::on_txrb1_toggled (bool status)
{
  if (status) {
    if (ui->tx1->isEnabled ()) {
      clear_generated_message_error ();
      m_ntx = 1;
      set_dateTimeQSO (-1); // we reset here as tx2/tx3 is used for start times
    }
    else {
      QTimer::singleShot (0, this, [this] {selectTxNextMessage(2);});
    }
  }
}

bool MainWindow::elide_tx1_not_allowed () const
{
  auto const& my_callsign = m_config.my_callsign ();
  return
    (m_mode=="FT8" && SpecOp::HOUND == m_specOp)
    || ((m_mode.startsWith ("FT") || "MSK144" == m_mode || "Q65" == m_mode || "FST4" == m_mode)
        && Radio::is_77bit_nonstandard_callsign (my_callsign))
    || (my_callsign != m_baseCall && !shortList (my_callsign));
}

void MainWindow::toggle_tx1_enabled_preference ()
{
  ui->tx1->setEnabled (elide_tx1_not_allowed () || !ui->tx1->isEnabled ());
  m_tx1_enabled_preference = ui->tx1->isEnabled ();
  nbmUpdateTx1Tip ();   // IC8TEM-Claude (5/12, Tx1 dal clic destro)
}

// IC8TEM-Claude (5/12, Tx1 dal clic destro): il suggerimento del tasto e della scelta Tx1 spiega il doppio
// clic (QSO col Tx1 o direttamente col rapporto) e dice com'e' impostato adesso. ui->tx1 resta com'e'
// (lo riempie nbmApplyTooltips), qui si toccano solo txb1 e txrb1.
void MainWindow::nbmUpdateTx1Tip ()
{
  QString const how = tr ("Double-click: start QSOs with Tx1 (his call, my call and my locator) or directly "
                          "with the report (Tx2). Tx1 cannot be skipped with compound or nonstandard callsigns.");
  QString const once = tr ("Right-click a decode to choose Tx1 or the report for that QSO only.");
  QString const now = m_tx1_enabled_preference ? tr ("Now: QSOs start with Tx1 (locator).")
                                               : tr ("Now: QSOs start with the report (Tx2).");
  auto const apply = [&] (QWidget * w, QString const& first) {
      w->setToolTip (QStringLiteral ("<html><head/><body><p>%1</p><p>%2</p><p>%3</p><p><b>%4</b></p></body></html>")
                     .arg (first.toHtmlEscaped (), how.toHtmlEscaped (), once.toHtmlEscaped (), now.toHtmlEscaped ()));
      w->setAccessibleDescription (first + '\n' + how + '\n' + once + '\n' + now);
    };
  // IC8TEM-Claude (5/12, revisione): con la disposizione NBMODES (nbmArrangeTxGrid: clic destro = prossimo
  // messaggio) la prima riga resta quella degli altri tasti Tx, altrimenti quella originale di WSJT-X
  bool const nbmGrid = ui->txb1->contextMenuPolicy () == Qt::CustomContextMenu;
  apply (ui->txb1, nbmGrid ? tr ("Click: transmit this message now · Right-click: next message to transmit")
                           : tr ("Switch to this Tx message NOW"));
  apply (ui->txrb1, tr ("Send this message in next Tx interval"));
}

// IC8TEM-Claude (5/12, Tx1 dal clic destro): nel menu del tasto destro sulle decodifiche (Attivita' di banda e
// Frequenza RX) due voci per chiamare la stazione col Tx1 (DX MIOCALL LOCATORE) o direttamente col rapporto,
// solo per questo QSO: la preferenza salvata (doppio clic sul Tx1) non cambia. Compaiono solo sulle righe a cui
// il doppio clic risponderebbe aprendo un QSO; non sulle righe indirizzate a me (vanno comunque a Tx3/Tx4).
void MainWindow::nbmInstallCallMenu ()
{
  auto const make_hook = [this] (bool leftPane) {
      return [this, leftPane] (QMenu * menu, QString const& text) {
          if (m_mode == "JTTY" || m_mode == "FST4W" || m_mode.startsWith ("WSPR") || m_mode == "Echo") return;
          QString nl = text;
          nl.remove (QChar (0x25CF)).remove (QChar (0x25C6)).remove (QChar (0x26A0)).remove (QChar (0x25B6)).remove (QStringLiteral ("📶"));
          nl = nl.trimmed ();
          if (nl.isEmpty ()) return;
          DecodedText const d {nl.left (61).remove ("TU; ")};
          if (d.isTX ()) return;
          QString call, grid;
          d.deCallAndGrid (call, grid);
          if (call.isEmpty ()) return;
          auto const my_base = Radio::base_callsign (m_config.my_callsign ());
          if (Radio::base_callsign (call) == my_base) return;            // la mia riga
          if (Radio::base_callsign (d.call ()) == my_base) return;       // chiama me: Tx3/Tx4 comunque
          auto * a1 = menu->addAction (tr ("Call with locator (Tx1)"));
          auto * a2 = menu->addAction (tr ("Call with report (Tx2)"));
          QString why1, why2;
          bool const ftLike = m_mode == "FT8" || m_mode == "MSK144" || m_mode == "FT4" || m_mode == "Q65";
          if (SpecOp::FOX == m_specOp || SpecOp::HOUND == m_specOp)
            why1 = why2 = tr ("Not available in Fox/Hound mode: the double-click decides the messages.");
          else if (m_nbmMaOn && nbm::ma::modeServed (m_mode, SpecOp::Q65_PILEUP == m_specOp))   // voce 196: anche Q65 Pile-up
            why1 = why2 = tr ("Multi Answer is on: the double-click queues the station.");
          else
            {
              if (ftLike && (SpecOp::NA_VHF == m_specOp || SpecOp::FIELD_DAY == m_specOp || SpecOp::RTTY == m_specOp
                             || SpecOp::WW_DIGI == m_specOp || SpecOp::ARRL_DIGI == m_specOp || SpecOp::Q65_PILEUP == m_specOp))
                why1 = tr ("Not available in this contest mode: QSOs start with the report.");
              if (elide_tx1_not_allowed ())
                why2 = tr ("Tx1 is required with your callsign (compound or nonstandard): it cannot be skipped.");
              else if (ftLike && SpecOp::EU_VHF == m_specOp)
                why2 = tr ("Not available in EU VHF contest mode: QSOs start with Tx1.");
            }
          auto const setup = [this, leftPane, nl] (QAction * a, QString const& why, int tx) {
              if (!why.isEmpty ())
                {
                  a->setEnabled (false);
                  a->setToolTip (why);
                  a->setStatusTip (why);
                  return;
                }
              connect (a, &QAction::triggered, this, [this, leftPane, nl, tx] {nbmCallWithFirstTx (nl, leftPane, tx);});
            };
          setup (a1, why1, 1);
          setup (a2, why2, 2);
          menu->setToolTipsVisible (true);
        };
    };
  ui->decodedTextBrowser->setNbmCallMenuHook (make_hook (true));
  ui->decodedTextBrowser2->setNbmCallMenuHook (make_hook (false));
}

// IC8TEM-Claude (5/12, Tx1 dal clic destro): come un doppio clic semplice su quella riga (stessa strada, stesse
// regole di Abilita Tx / Auto Seq), ma il primo messaggio e' imposto per questo QSO. La forzatura vale solo
// dentro questa chiamata e si azzera anche su ogni uscita anticipata (coda MA, Fox, Hound, MSK144...).
void MainWindow::nbmCallWithFirstTx (QString const& line, bool leftPane, int tx)
{
  if (tx != 1 && tx != 2) return;
  QScopedValueRollback<int> force {m_nbmFirstTxForce, tx};
  if (leftPane)
    doubleClickOnCall2 (line, QString {}, Qt::NoModifier, QString {});
  else
    doubleClickOnCall (line, QString {}, Qt::NoModifier, QString {});
}

void MainWindow::on_txrb1_doubleClicked ()
{
  toggle_tx1_enabled_preference ();
  if (!ui->tx1->isEnabled ()) {
    // leave time for clicks to complete before setting txrb2
    QTimer::singleShot (500, this, [this] {selectTxNextMessage(2);});
  }
}

void MainWindow::on_txrb2_toggled (bool status)
{
  // Tx 2 means we already have CQ'd so good reference
  if (status) {
    clear_generated_message_error ();
    m_ntx=2;
    set_dateTimeQSO (m_ntx);
  }
}

void MainWindow::on_txrb3_toggled(bool status)
{
  // Tx 3 means we should have already have done Tx 1 so good reference
  if (status) {
    clear_generated_message_error ();
    m_ntx=3;
    set_dateTimeQSO(m_ntx);
  }
}

void MainWindow::on_txrb4_toggled (bool status)
{
  if (status) {
    clear_generated_message_error ();
    m_ntx=4;
  }
}

void MainWindow::on_txrb4_doubleClicked ()
{
  set_rr73_tx4 (nbm::q65eme::rr73Toggled (nbmQ65Eme (), m_send_RR73, send_rr73_for_tx4 ()));   // voce 190
}

void MainWindow::on_txrb5_toggled (bool status)
{
  if (status) {
    clear_generated_message_error ();
    m_ntx = 5;
  }
}

void MainWindow::on_txrb5_doubleClicked ()
{
  genStdMsgsForSelection (m_rpt, true);
}

void MainWindow::on_txrb6_toggled(bool status)
{
  if (status) {
    clear_generated_message_error ();
    m_ntx=6;
    if (ui->txrb6->text().contains (cq_or_qrz_message_regexp)) set_dateTimeQSO(-1);
  }
  if(m_mode=="MSK144" && !programStart && !m_band_changed && !keep_msk144_frequency
      && hasMsk144BaseFrequency ()) {
    QScopedValueRollback<bool> qsy {msk144qsy, false};
    if (requestNominalFrequencyChange (m_msk144basefreq, FrequencyRequestOrigin::User))
      {
        qsy.commit ();
      }
  }
}


void MainWindow::on_txb1_doubleClicked()
{
  toggle_tx1_enabled_preference ();
}




void MainWindow::on_txb4_doubleClicked()
{
  set_rr73_tx4 (nbm::q65eme::rr73Toggled (nbmQ65Eme (), m_send_RR73, send_rr73_for_tx4 ()));   // voce 190
}


void MainWindow::on_txb5_doubleClicked()
{
  genStdMsgsForSelection (m_rpt, true);
}


void MainWindow::doubleClickOnCall2(QString const& line, QString const& word,
                                    Qt::KeyboardModifiers modifiers,
                                    QString const& clicked_token)
{
  Q_UNUSED (word);
  nbmRepeatReset ();   // IC8TEM-Claude (5/12 notte): nuovo doppio clic, le ripetizioni ripartono da capo
  auto const dxBefore = ui->dxCallEntry->text ();   // IC8TEM-Claude (11/12, voce 229): avviso solo se il DX cambia
  handleDecodeSelection(line, modifiers,
                        DecodedMessageReaction::SelectionOrigin::ManualLeftPane,
                        clicked_token);
  nbmDupeWarn (dxBefore);
}

void MainWindow::doubleClickOnCall(QString const& line, QString const& word,
                                   Qt::KeyboardModifiers modifiers,
                                   QString const& clicked_token)
{
  Q_UNUSED (word);
  nbmRepeatReset ();
  auto const dxBefore = ui->dxCallEntry->text ();   // IC8TEM-Claude (11/12, voce 229): avviso solo se il DX cambia
  handleDecodeSelection(line, modifiers,
                        DecodedMessageReaction::SelectionOrigin::ManualRightPane,
                        clicked_token);
  nbmDupeWarn (dxBefore);
}

void MainWindow::handleDecodeSelection(
  QString const& line, Qt::KeyboardModifiers modifiers,
  DecodedMessageReaction::SelectionOrigin selection_origin, QString const& clicked_token)
{
  // voce 117: una riga «SuperFox» non e' un messaggio FT8 da chiamare: propone il passaggio in Hound SuperFox
  if (nbmSuperFoxLineClicked (line)) return;
  // IC8TEM-Claude (4/12, da JTDX): «Double-click copies DX call to clipboard» (CallsignToClipboard).
  // Solo per il doppio clic dell'operatore sui pannelli: le scelte automatiche (Multi Answer, Caccia,
  // auto-sequenza) non arrivano qui come scelta manuale e non copiano mai. Si copia il nominativo
  // cliccato; con requireDx solo se e' davvero diventato il DX (revisione: un doppio clic rifiutato,
  // es. testo libero o la mia riga TX, copiava il DX vecchio). Anche il doppio clic che mette in coda
  // (Multi Answer, Ctrl+doppio clic della Caccia) copia il nominativo cliccato.
  auto const nbmCallToClipboard = [this, selection_origin] (QString const& clicked, bool requireDx) {
      if (!m_config.call_to_clipboard ()) return;
      if (selection_origin != DecodedMessageReaction::SelectionOrigin::ManualLeftPane
          && selection_origin != DecodedMessageReaction::SelectionOrigin::ManualRightPane) return;
      auto const call = clicked.trimmed ();
      if (call.isEmpty ()) return;
      if (requireDx && Radio::base_callsign (ui->dxCallEntry->text ().trimmed ()) != Radio::base_callsign (call)) return;
      QGuiApplication::clipboard ()->setText (call);
    };
  // Shift+double-click adds to the received exchange and Ctrl+double-click
  // sets the next call; the QSO in progress is unchanged.
  if (m_mode == "JTTY" && (modifiers & Qt::ShiftModifier)) {
    appendJttyReceivedExchange (Jtty::trimJttyChatPunctuation (clicked_token));
    return;
  }
  if (m_mode == "JTTY" && (modifiers & Qt::ControlModifier)) {
    ui->jttyNextCallEntry->setText (Jtty::trimJttyChatPunctuation (clicked_token).toUpper ());
    return;
  }
  // Caccia W&P+: Ctrl + doppio clic aggiunge il nominativo alla coda di priorita'
  if (m_nbmHuntOn && modifiers == Qt::ControlModifier && (m_mode == "FT8" || m_mode == "FT4"))
    {
      QString nl = line;
      nl.remove (QChar (0x25CF)).remove (QChar (0x25C6)).remove (QChar (0x26A0)).remove (QChar (0x25B6));
      DecodedText const d {nl.trimmed ().left (61)};
      QString call, grid;
      d.deCallAndGrid (call, grid);
      if (!call.isEmpty ()) {nbmHuntQueueAdd (call); nbmCallToClipboard (call, false); return;}
    }
  // IC8TEM-Claude (3/12): Multi Answer come MSHV MAP - il doppio clic semplice su un segnale lo
  // mette in coda (lo serve il MAP in uno slot) invece di avviare un QSO singolo. Con modificatori
  // (Shift/Ctrl/Alt) resta il comportamento normale, per non togliere gli usi speciali.
  // IC8TEM-Claude (11/12, voce 196): anche in Q65 (Pile-up) il doppio clic mette in coda, come in FT8
  if (m_nbmMaOn && modifiers == Qt::NoModifier && nbm::ma::modeServed (m_mode, SpecOp::Q65_PILEUP == m_specOp))
    {
      QString nl = line;
      nl.remove (QChar (0x25CF)).remove (QChar (0x25C6)).remove (QChar (0x26A0)).remove (QChar (0x25B6)).remove (QStringLiteral ("📶"));
      DecodedText const d {nl.trimmed ().left (61).remove ("TU; ")};
      {
        // IC8TEM-Claude (4/12, revisione): scelto dall'operatore, non e' piu' tra i lasciati di MA
        QString ec, eg;
        d.deCallAndGrid (ec, eg);
        if (!ec.isEmpty ()) m_nbmMaLeft.remove (Radio::base_callsign (ec));
        if (nbmMaEnqueueClicked (d)) {nbmCallToClipboard (ec, false); return;}
      }
    }
  setBestSPArmed (false);
  m_bMyCallStd=stdCall(m_config.my_callsign()); //ft8md
  m_bHisCallStd=stdCall(m_hisCall); //ft8md
  set_dateTimeQSO(-1); // reset our QSO start time
  if(m_mode=="FST4W") {
    MessageBox::information_message (this,
        "Double-click not available for FST4W mode");
    return;
  }
  if(m_mode=="JTTY") {
    m_deCall = Jtty::trimJttyChatPunctuation (clicked_token);
    ui->dxCallEntry->setText(m_deCall);  // clears m_jttyHisCallSnr via on_dxCallEntry_textChanged
    // Capture the SNR of the decode actually selected, not whichever decoded last.
    m_jttyHisCallSnr = jttySnrForSelectedWord(
      m_deCall, selection_origin == DecodedMessageReaction::SelectionOrigin::ManualLeftPane);
    nbmCallToClipboard (ui->dxCallEntry->text (), false);   // IC8TEM-Claude (4/12, da JTDX)
    return;
  }
  // NBMODES-IC8TEM: segni grafici aggiunti alla riga (pallino LoTW, rombo) non fanno parte del messaggio
  QString nbmLine = line;
  nbmLine.remove (QChar (0x25CF)).remove (QChar (0x25C6)).remove (QChar (0x26A0)).remove (QChar (0x25B6)).remove (QStringLiteral ("📶"));
  DecodedText message {nbmLine.trimmed().left(61).remove("TU; ")};
  if(SpecOp::HOUND==m_specOp && (message.string().mid(4,2).contains("15") or message.string().mid(4,2).contains("45"))) {
    statusBar()->showMessage(tr("Hound: select a Fox at :00 or :30."), 5000);
    return;
  }
//  if(message.string().contains(";") && message.string().contains("<")) {
//    QVector<qint32> Freq = {1840000,3573000,7074000,10136000,14074000,18100000,21074000,24915000,28074000,50313000,70154000,3575000,7047500,10140000,14080000,18104000,21140000,24919000,28180000,50318000};
//    for(int i=0; i<Freq.length()-1; i++) {
//        int kHzdiff=m_operatingFrequency.rx () - Freq[i];
//        if(qAbs(kHzdiff) < 3000 ) {
//        m_bTxTime=false;
//        if (m_auto) auto_tx_mode (false);
//        if (m_tune) stop_tuning();
//        auto const& msg2 = tr("Double-clicking on combined messages\n"
//                              "not allowed on the standard sub-bands.");
//        QTimer::singleShot (0, [=] {               // don't block guiUpdate
//          MessageBox::warning_message (this, tr ("Potential hash collision"), msg2);
//        });
//        return;
//        }
//    }
//  }
  if(SpecOp::FOX==m_specOp
     && selection_origin == DecodedMessageReaction::SelectionOrigin::ManualLeftPane) {
    if(m_houndQueue.count()<10 and m_nSortedHounds>0) {
      auto const hound_line = modifiers==(Qt::ShiftModifier + Qt::ControlModifier + Qt::AltModifier)
        ? ui->decodedTextBrowser->document()->firstBlock().text()
        : line;
      selectHound(hound_line, modifiers==(Qt::AltModifier));  // alt double-click gets put at top of queue
    }
    return;
  }
  QString hiscall;
  QString hisgrid;
  message.deCallAndGrid(/*out*/hiscall,hisgrid);
  // IC8TEM-Claude (4/12, revisione): l'operatore sceglie di persona una stazione lasciata da Multi Answer:
  // il QSO e' suo, MA non deve trattarlo come il QSO abbandonato
  if (!hiscall.isEmpty () && selection_origin != DecodedMessageReaction::SelectionOrigin::AutomaticSelection
      && selection_origin != DecodedMessageReaction::SelectionOrigin::Synthetic
      && m_nbmMaLeft.remove (Radio::base_callsign (hiscall)))
    LOG_INFO ("MULTI ANSWER " << hiscall.toStdString () << " scelto dall'operatore: non e' piu' tra i lasciati");
  LOG_INFO ("DOPPIO CLIC: \"" << nbmLine.trimmed ().left (80).toStdString () << "\" -> nominativo \""
            << hiscall.toStdString () << "\" locatore \"" << (hisgrid.contains (Radio::decoded_grid_pattern ()) ? hisgrid.toStdString () : std::string {"-"}) << "\"" << (hiscall.isEmpty () ? " · NON RICONOSCIUTO" : ""));
  if (is77BitMode () && modifiers!=Qt::AltModifier
      && Radio::is_77bit_nonstandard_callsign (m_config.my_callsign ())
      && Radio::is_77bit_nonstandard_callsign (hiscall)) {
    auto const& msg = tr ("A QSO between two stations with nonstandard callsigns won't work.\n\n"
                          "Auto Seq would get stuck in an endless loop.");
    MessageBox::information_message (this, msg);
    return;
  }
  int nmod = fmod(double(message.timeInSeconds()),2.0*m_TRperiod);
  // Questo blocco dello slot vale solo per MSK144 (dove il riquadro «Tx 1°» puo' essere congelato):
  // per FT8/FT4 il doppio clic non va mai bloccato in silenzio, altrimenti certe righe (es. le righe
  // «L» della fase tardiva nello slot opposto) sembrano «non cliccabili» (registro del 2/12, HS8PRF).
  if(m_mode=="MSK144" && nbm::shown (ui->txFirstCheckBox) && !ui->txFirstCheckBox->isEnabled() && (
        (nmod!=0 && !ui->txFirstCheckBox->isChecked()) or
        (nmod==0 && ui->txFirstCheckBox->isChecked()))) {
      auto const& msg = tr("This station transmits in the same time slot as you do.\n\n"
                           "You must not start a QSO if both stations Tx even/1st\n"
                           "or Tx odd/2nd, while the Tx even/1st checkbox is disabled.\n\n"
                           "Click the MSK144 mode button to re-enable the Tx even/1st\n"
                           "checkbox, or choose another station.");
      MessageBox::warning_message (this, msg);
      return;    // don't allow a QSO when both stations Tx 1st or Tx 2nd, and the Tx 1st checkbox is frozen
  } else {
    m_muted = true;  // Don't play alert sounds again
    QScopedValueRollback<bool> selectionContext {m_bDoubleClicked};
    m_bDoubleClicked = true;
    m_hisCall0 = m_hisCall;
    // IC8TEM-Claude (5/12, Tx1 dal clic destro): «Chiama con il locatore (Tx1)» con la preferenza spenta:
    // il campo Tx1 va abilitato mentre si applica la reazione, altrimenti on_txrb1_toggled rimbalza a Tx2.
    // Subito dopo torna com'era (preferenza salvata invariata); il Tx1 scelto viene trasmesso lo stesso.
    bool const nbmForced = m_nbmFirstTxForce
      && (selection_origin == DecodedMessageReaction::SelectionOrigin::ManualLeftPane
          || selection_origin == DecodedMessageReaction::SelectionOrigin::ManualRightPane);
    bool nbmRestoreTx1 = false;
    if (nbmForced)
      {
        LOG_INFO ("CHIAMATA DAL MENU: " << hiscall.toStdString () << " con "
                  << (m_nbmFirstTxForce == 1 ? "Tx1 (locatore)" : "Tx2 (rapporto)")
                  << " solo per questo QSO, preferenza Tx1 invariata ("
                  << (m_tx1_enabled_preference ? "attiva" : "spenta") << ")");
        if (m_nbmFirstTxForce == 1 && !ui->tx1->isEnabled ())
          {
            ui->tx1->setEnabled (true);
            nbmRestoreTx1 = true;
          }
      }
    // IC8TEM-Claude (5/12, Tx1 dal clic destro, revisione): «Chiama col rapporto (Tx2)» vale per tutto il QSO,
    // non solo per la prima reazione: le decodifiche successive dell'auto-sequenza di questo DX si comportano
    // come in un QSO partito col rapporto (preferenza Tx1 spenta), compreso lo stop quando il DX risponde a
    // un altro. Ogni altra scelta manuale (doppio clic semplice, menu Tx1) azzera la forzatura.
    if (selection_origin == DecodedMessageReaction::SelectionOrigin::ManualLeftPane
        || selection_origin == DecodedMessageReaction::SelectionOrigin::ManualRightPane)
      m_nbmQsoReportFirstCall = (nbmForced && m_nbmFirstTxForce == 2) ? Radio::base_callsign (hiscall) : QString {};
    bool const nbmAutoBefore = m_auto;
    m_nbmLastPlanDx = m_nbmLastPlanAuto = false;
    processMessage (message, modifiers, selection_origin);
    // IC8TEM-Claude (11/12, IK0NHT: «Per avviare la chiamata deve prendere abilita tx (il doppio click non va)», 10/12
    // HC1MD/2 su 10 m, senza registro): nelle prove a programma avviato il doppio clic su ogni riga con <HC1MD/2> abilita
    // la TX. Quando non succede il registro e la barra di stato dicono perche', cosi' il prossimo caso in aria si capisce.
    if (!nbmAutoBefore && !m_auto && m_nbmLastPlanDx && !hiscall.isEmpty () && modifiers != Qt::AltModifier
        && (selection_origin == DecodedMessageReaction::SelectionOrigin::ManualLeftPane
            || selection_origin == DecodedMessageReaction::SelectionOrigin::ManualRightPane)
        && (m_mode == "FT8" || m_mode == "FT4") && ui->dxCallEntry->text ().trimmed () == hiscall)
      {
        QString why;
        if (!m_nbmLastPlanAuto) why = m_config.quick_call () ? tr ("not requested for this message")
                                  : tr ("the option «Double-click on call sets Tx enable» is off (Settings › General)");
        else if (m_tune || ui->tuneButton->isChecked ()) why = tr ("Tune is on");
        else if (!m_config.radio_mode_ready ()) why = tr ("the rig mode is not ready yet");
        else why = tr ("refused (band limits or rig)");
        LOG_WARN ("DOPPIO CLIC su " << hiscall.toStdString () << ": Abilita TX non attivata, " << why.toStdString ());
        showStatusMessage (tr ("Double click on %1: Enable TX not switched on, %2").arg (hiscall, why));
      }
    if (nbmRestoreTx1) ui->tx1->setEnabled (elide_tx1_not_allowed () || m_tx1_enabled_preference);
    nbmCallToClipboard (hiscall, true);   // IC8TEM-Claude (4/12, da JTDX): il DX appena scelto va negli appunti
    // R12 (1.1.1): se il rotore e' acceso, gira l'antenna verso il DX appena scelto
    if (m_nbmRotator && m_settings->value ("NBM/Rotor/On", false).toBool () && !m_hisGrid.isEmpty ())
      {
        int az = 0;
        if (nbmGridDistAz (m_hisGrid, nullptr, &az))
          {
            // voce 403: nei modi MS, con la casella accesa, HOT A o B invece del diretto; il lobo si confronta
            // con l'azimut davvero inviato
            QString note;
            int const sent = nbmRotorTarget (az, m_hisGrid, &note);
            m_nbmRotator->turnTo (sent);
            if (nbm::Rotator::outsideLobe (m_nbmRotorAz, sent, m_settings->value ("NBM/Rotor/Lobe", 25).toInt ()))
              showStatusMessage (note.isEmpty ()
                                 ? tr ("%1 is outside the antenna lobe (antenna %2°, DX %3°)").arg (m_hisCall).arg (m_nbmRotorAz).arg (az)
                                 : note + QStringLiteral (" · ") + tr ("outside the antenna lobe (antenna %1°)").arg (m_nbmRotorAz));
            else if (!note.isEmpty ()) showStatusMessage (note);
            if (!note.isEmpty ()) on_dxGridEntry_textChanged (m_hisGrid);   // etichetta Az con la lettera appena inviata
          }
      }
    // pressing ALT while double-clicking on a call only adds the callsign to DX Call Box
    if(SpecOp::FOX!=m_specOp && modifiers==Qt::AltModifier) {
        m_bDoubleClicked = false;
        if (m_auto) {auto_tx_mode (false); m_nbmHuntTxBlocked = m_nbmMaHalt = true;}   // IC8TEM-Claude (4/12): Alt = scelta dell'operatore senza TX
    }
    // MSK144 QSY: set RF freq so next received MSK144 signal is at 1500 Hz
    if(m_mode=="MSK144" && hasMsk144BaseFrequency () && message.frequencyOffset() > 0
       && (modifiers==Qt::ControlModifier or modifiers==(Qt::ControlModifier+Qt::AltModifier))) {
      Frequency dial_frequency = m_msk144basefreq + (message.frequencyOffset() - 1500);
      if (nominalFrequencyChangeAllowed (FrequencyRequestOrigin::User))
        {
          keep_msk144_frequency = true;
          monitor (true);
          QScopedValueRollback<bool> qsy {msk144qsy, true};
          if (requestNominalFrequencyChange (dial_frequency, FrequencyRequestOrigin::User))
            {
              ui->labDialFreq->setText (Radio::pretty_frequency_MHz_string (dial_frequency));
              qsy.commit ();
            }
          keep_msk144_frequency = false;
        }
      if(modifiers==Qt::AltModifier or modifiers==(Qt::ControlModifier+Qt::AltModifier)) {
        m_bDoubleClicked = false;
        if (m_auto) {auto_tx_mode (false); m_nbmHuntTxBlocked = m_nbmMaHalt = true;}   // IC8TEM-Claude (4/12): Alt = scelta dell'operatore senza TX
      }
    }
    m_muted = false;
  }
}

DecodedMessageReaction::QsoReactionSnapshot MainWindow::qsoReactionSnapshot(
  Qt::KeyboardModifiers modifiers) const
{
  return qsoReactionSnapshot(modifiers, DecodedMessageReaction::SelectionOrigin::None);
}

DecodedMessageReaction::QsoReactionSnapshot MainWindow::qsoReactionSnapshot(
  Qt::KeyboardModifiers modifiers,
  DecodedMessageReaction::SelectionOrigin selection_origin) const
{
  DecodedMessageReaction::QsoReactionSnapshot snapshot;
  snapshot.mode = m_mode;
  snapshot.specOp = m_specOp;
  snapshot.myCall = m_config.my_callsign();
  snapshot.baseCall = m_baseCall;
  snapshot.dxCall = ui->dxCallEntry->text();
  snapshot.hisCall = m_hisCall;
  snapshot.hisGrid = m_hisGrid;
  snapshot.respondPolicy = autoRespondPolicy ();
  snapshot.trPeriod = m_TRperiod;
  snapshot.nominalFrequency = m_operatingFrequency.rx ();
  snapshot.rxFrequency = ui->RxFreqSpinBox->value();
  snapshot.txFrequency = ui->TxFreqSpinBox->value();
  snapshot.qsoProgress = m_QSOProgress;
  snapshot.selectedTxMessage = m_ntx;
  snapshot.currentMessageType = m_currentMessageType;
  snapshot.sentReport = m_bSentReport;
  snapshot.shortMessages = m_bShMsgs;
  snapshot.sendRr73 = send_rr73_for_tx4 ();
  snapshot.skip73AfterRr73 = nbmSkip73AfterRr73 ();   // IC8TEM-Claude (11/12, voce 225)
  snapshot.transmitting = m_transmitting;
  snapshot.tuning = m_tune;
  snapshot.transmittingSignoff = m_transmitting
    && message_is_73(m_currentMessageType, m_currentMessage.split(' ', SkipEmptyParts));
  snapshot.doubleClicked = m_bDoubleClicked
    && selection_origin != DecodedMessageReaction::SelectionOrigin::None
    && selection_origin != DecodedMessageReaction::SelectionOrigin::Synthetic;
  snapshot.doubleClickAfterCqFrequency = m_bDoubleClickAfterCQnnn;
  snapshot.selectionOrigin = selection_origin;
  snapshot.modifiers.shift = modifiers.testFlag(Qt::ShiftModifier);
  snapshot.modifiers.ctrl = modifiers.testFlag(Qt::ControlModifier);
  snapshot.modifiers.alt = modifiers.testFlag(Qt::AltModifier);
  snapshot.fastMode = m_bFastMode;
  snapshot.transceiverOnline = m_config.is_transceiver_online();
  snapshot.nominalQsyAllowed = rigFrequencyChangeDecision (
    RigFrequencyChangePolicy::ChangeKind::NominalQsy).allowed;
  snapshot.enableVhfFeatures = m_config.enable_VHF_features();
  snapshot.holdTxFrequency = ui->cbHoldTxFreq->isChecked();
  // IC8TEM-Claude (17/12, voce 482, IK0NHT: «si potrebbe rimuovere?»): «Permetti la TX sulla stessa frequenza del DX»,
  // accesa di serie; con Caccia W&P+ o Multi Answer resta la regola di WSJT-X (li' serve a lasciare il DX occupato)
  snapshot.allowTxOnDxFrequency = nbm::txondx::optionActive (m_settings->value ("NBM/AllowTxOnDxFreq", true).toBool (),
                                                             m_nbmHuntOn, m_nbmMaOn);
  snapshot.rxFrequencyEnabled = ui->RxFreqSpinBox->isEnabled();
  // IC8TEM-Claude (5/12, Tx1 dal clic destro): scelta dal menu del tasto destro = primo messaggio imposto,
  // solo per la scelta manuale in corso (le scelte automatiche, sintetiche e UDP restano come prima)
  snapshot.tx1Enabled = (m_nbmFirstTxForce
                         && (selection_origin == DecodedMessageReaction::SelectionOrigin::ManualLeftPane
                             || selection_origin == DecodedMessageReaction::SelectionOrigin::ManualRightPane))
    ? m_nbmFirstTxForce == 1
    // IC8TEM-Claude (5/12, Tx1 dal clic destro, revisione): QSO aperto con «Chiama col rapporto (Tx2)»:
    // per lo stesso DX l'auto-sequenza continua come un QSO partito col rapporto
    : (!m_nbmQsoReportFirstCall.isEmpty () && Radio::base_callsign (m_hisCall) == m_nbmQsoReportFirstCall)
    ? false : ui->tx1->isEnabled();
  snapshot.autoEnabled = m_auto;
  snapshot.autoButtonChecked = ui->autoButton->isChecked();
  snapshot.autoReply = m_bAutoReply;
  snapshot.callingCq = m_bCallingCQ;
  snapshot.sentFirst73 = m_sentFirst73;
  snapshot.autoSequenceChecked = ui->cbAutoSeq->isChecked();
  snapshot.autoSequenceEnabled = nbm::shown (ui->cbAutoSeq)
    && ui->cbAutoSeq->isEnabled() && ui->cbAutoSeq->isChecked();
  snapshot.quickCall = m_config.quick_call();
  snapshot.repeatTx = nbmRepeatTx ();
  if (m_qsoCompletion) {
    snapshot.completion.phase = m_qsoCompletion->phase;
    snapshot.completion.call = m_qsoCompletion->call;
    snapshot.completion.confirmed = m_qsoCompletion->confirmedAt.isValid ();
    if ((m_qsoCompletion->waiting () && !repeatIsCurrent (m_qsoCompletion))
        || (m_qsoCompletion->phase == QsoCompletion::Phase::TimedOut
            && !repeatContextIsCurrent (m_qsoCompletion)))
      snapshot.completion.phase = QsoCompletionPhase::Cancelled;
    if (m_qsoCompletion->matches (m_hisCall, m_mode, nominalRxBand (), m_TRperiod))
      snapshot.completion.logRequested = m_qsoCompletion->logState != QsoCompletion::LogState::None;
  }
  snapshot.loggingEnabled = m_config.prompt_to_log() || m_config.autoLog();
  snapshot.contestHintShown = m_contestModeHintShown;
  snapshot.ncccSprint = m_config.NCCC_Sprint();
  snapshot.tx73Count = m_nTx73;
  snapshot.waitFeaturesEnabled = m_config.Wait_features_enabled();
  snapshot.waitAndCall = wait_and_call;
  snapshot.noWaitAndCall = no_wait_and_call;
  snapshot.waitAndCallControlChecked = ui->DX_Call_Button->isChecked();
  snapshot.fullDuplexEnabled = ui->actionFull_Duplex_Mode->isChecked();
  snapshot.txing = m_txing;
  return snapshot;
}

bool MainWindow::applyQsoReactionPlan(DecodedMessageReaction::QsoReactionPlan const& plan,
                                      DecodedText const& message, bool * block_right_display)
{
  bool accepted = true;
  bool contestHintQueued = false;
  DecodedMessageReaction::ContestHint contestHint {};
  for (auto const& effect : plan.effects) {
    if (effect.kind == DecodedMessageReaction::QsoReactionEffect::Kind::QueueContestHint) {
      if (!contestHintQueued) {
        contestHint = effect.contestHint;
        contestHintQueued = true;
      }
      continue;
    }
    if (!applyQsoReactionEffect(effect, message, block_right_display)) accepted = false;
  }
  if (contestHintQueued) {
    QTimer::singleShot(0, this, [this, contestHint] {showContestHint(contestHint);});
    m_contestModeHintShown = true;
  }
  return accepted;
}

bool MainWindow::applyWaitReactionPlan(DecodedMessageReaction::QsoReactionPlan const& plan,
                                       DecodedText const& message, bool * block_right_display)
{
  using Kind = DecodedMessageReaction::QsoReactionEffect::Kind;
  bool activated = false;
  for (auto const& effect : plan.effects) {
    if (effect.kind == Kind::ProcessAutomaticSelectionNow) {
      if (!tryAutomaticSelection(message, block_right_display)) return false;
      activated = true;
    } else if (effect.kind == Kind::SetAutoEnabled && effect.boolValue) {
      if (!activated) return false;
    } else if (!applyQsoReactionEffect(effect, message, block_right_display)) {
      return false;
    }
  }
  return true;
}

bool MainWindow::applyQsoReactionEffect(DecodedMessageReaction::QsoReactionEffect const& effect,
                                        DecodedText const& message, bool * block_right_display)
{
  using Effect = DecodedMessageReaction::QsoReactionEffect;
  switch (effect.kind) {
  case Effect::Kind::DisarmAutoRespondSelection:
    cancelAutomaticCQSelection ();
    break;
  case Effect::Kind::SetRxFrequency:
    ui->RxFreqSpinBox->setValue(effect.intValue);
    break;
  case Effect::Kind::SetTxFrequency:
    ui->TxFreqSpinBox->setValue(effect.intValue);
    break;
  case Effect::Kind::ApplyFastCqQsy:
    RigFrequencyChangePolicy::commitIfAccepted (
      [this, &effect] {
        return requestNominalFrequencyChange (
          effect.frequency,
          effect.userInitiated ? FrequencyRequestOrigin::User : FrequencyRequestOrigin::Automatic);
      },
      [this, &effect] {
        ui->decodedTextBrowser2->displayQSY (effect.text);
        if (effect.boolValue) m_msk144basefreq = effect.frequency;
      });
    break;
  case Effect::Kind::RejectNominalQsy:
    nominalFrequencyChangeAllowed (FrequencyRequestOrigin::User);
    break;
  case Effect::Kind::SetTxFirst:
    m_txFirst = effect.boolValue;
    ui->txFirstCheckBox->setChecked(m_txFirst);
    break;
  case Effect::Kind::SetTxMessage:
    setTxMsg(effect.intValue);
    break;
  case Effect::Kind::SetTxMessageIndex:
    m_ntx = effect.intValue;
    break;
  case Effect::Kind::CheckTxMessage:
    txNextButtons().at(effect.intValue - 1)->setChecked(true);
    break;
  case Effect::Kind::ClickTxMessage:
    selectTxNextMessage(effect.intValue);
    break;
  case Effect::Kind::SetQsoProgress:
    m_QSOProgress = effect.progress;
    break;
  case Effect::Kind::SetDxCall:
    ui->dxCallEntry->setText(effect.text);
    break;
  case Effect::Kind::ClearDxGrid:
    ui->dxGridEntry->clear();
    break;
  case Effect::Kind::SetDxGrid:
    if (ui->dxGridEntry->text().mid(0, 4) != effect.text) ui->dxGridEntry->setText(effect.text);
    break;
  case Effect::Kind::SetReport:
    ui->rptSpinBox->setValue(effect.intValue);
    break;
  case Effect::Kind::SetReceivedExchange:
    m_xRcvd = effect.text;
    break;
  case Effect::Kind::SetCallingCq:
    m_bCallingCQ = effect.boolValue;
    break;
  case Effect::Kind::SetMaxPoints:
    m_maxPoints = effect.intValue;
    break;
  case Effect::Kind::SetRestart:
    m_restart = effect.boolValue;
    break;
  case Effect::Kind::SetDoubleClicked:
    m_bDoubleClicked = effect.boolValue;
    break;
  case Effect::Kind::SetDoubleClickAfterCqFrequency:
    m_bDoubleClickAfterCQnnn = effect.boolValue;
    break;
  case Effect::Kind::SetTuMessage:
    m_bTUmsg = effect.boolValue;
    break;
  case Effect::Kind::SetNextCall:
    m_nextCall = effect.text;
    break;
  case Effect::Kind::SetNoLogging:
    no_logging = effect.boolValue;
    break;
  case Effect::Kind::SetNoWaitAndCall:
    no_wait_and_call = effect.boolValue;
    break;
  case Effect::Kind::SetBlockRightDisplay:
    if (block_right_display) *block_right_display = effect.boolValue;
    break;
  case Effect::Kind::SetAutoEnabled:
    return setAutoTxEnabled (effect.boolValue, effect.userInitiated
      ? TxControlOrigin::Local : TxControlOrigin::Automatic);
  case Effect::Kind::RefreshQsoPaneIfChanged:
    refreshQsoPane(message);
    break;
  case Effect::Kind::LookupDecodedGrid: {
    auto const currentGrid = ui->dxGridEntry->text();
    auto const grid = m_decodedGridHistory.lookup(ui->dxCallEntry->text(), currentGrid);
    if (grid != currentGrid) ui->dxGridEntry->setText(grid);
    break;
  }
  case Effect::Kind::Lookup:
    lookup();
    break;
  case Effect::Kind::CaptureHisGrid:
    m_hisGrid = ui->dxGridEntry->text();
    break;
  case Effect::Kind::ExtractReceivedReport:
    message.report(m_baseCall, Radio::base_callsign(ui->dxCallEntry->text()), m_rptRcvd);
    break;
  case Effect::Kind::GenerateStandardMessages:
    genStdMsgs(QString::number(ui->rptSpinBox->value()));
    break;
  case Effect::Kind::RecordRr73Received:
    m_dateTimeRcvdRR73 = QDateTime::currentDateTimeUtc();
    break;
  case Effect::Kind::ForceRr73ForPartner:
    m_nbmRr73Partner = Radio::base_callsign (m_hisCall);
    if (send_rr73_for_tx4 ())
      {
        LOG_INFO ("Auto-sequenza: " << m_hisCall.toStdString () << " ha mandato R + locatore, Tx4 = RR73");
        genStdMsgs (QString::number (ui->rptSpinBox->value ()));
      }
    break;
  case Effect::Kind::RecordFinalConfirmation:
    recordFinalConfirmation ();
    break;
  case Effect::Kind::RequestLogQso:
    scheduleLogQso();
    break;
  case Effect::Kind::RequestLogQsoUnlessSuppressed:
    if (!no_logging) scheduleLogQso();
    break;
  case Effect::Kind::ScheduleRepeatFinish: {
    auto context = m_qsoCompletion;
    if (repeatIsCurrent (context) && context->waiting ()) {
      context->phase = QsoCompletion::Phase::FinalReplyPending;
      QTimer::singleShot (effect.intValue, this, [this, context] {endQsoRepeat (QsoRepeatEnd::FinalReply, context);});
    }
    break;
  }
  case Effect::Kind::FinishRepeat:
    endQsoRepeat (QsoRepeatEnd::FinalReply);
    break;
  case Effect::Kind::CeaseAutoTx:
    cease_auto_Tx_after_QSO();
    break;
  case Effect::Kind::StopTx:
    on_stopTxButton_clicked();
    break;
  case Effect::Kind::ClickStopTx:
    // IC8TEM-Claude (4/12, log IK0NHT): era ui->stopTxButton->click(), registrato come
    // motivo 1 "operatore" e chiuso come OperatorStop; ora e' un arresto automatico (motivo 5).
    LOG_INFO ("TX: arresto automatico, il DX e' in QSO con un altro sulla mia frequenza TX ("
              << ui->TxFreqSpinBox->value () << " Hz): \""
              << message.string ().trimmed ().toStdString () << "\"");
    {
      // IC8TEM-Claude (4/12, revisione): con la Caccia, il bersaglio in QSO con un altro non e' uno stop
      // dell'operatore: si lascia il bersaglio e la Caccia prosegue con il prossimo (non si blocca)
      bool const huntTarget = m_nbmHuntOn && !m_nbmHuntTarget.isEmpty () && m_hisCall == m_nbmHuntTarget;
      // lo stesso per il bersaglio di Multi Answer (a slot singolo): lo lascia e torna al CQ / alla coda
      auto const dxBase = Radio::base_callsign (ui->dxCallEntry->text ().trimmed ());
      bool const mapRun = m_nbmMaOn && nbmMaSlotsEffective () > 1;   // MAP: e' uno degli slot, il MAP prosegue
      bool const maTarget = m_nbmMaOn && !mapRun && !m_nbmMaTarget.isEmpty () && !dxBase.isEmpty ()
        && dxBase == Radio::base_callsign (m_nbmMaTarget);
      QScopedValueRollback<bool> keep {m_nbmHuntTxBlocked};
      requestTxStop (TxEvidence::TxStopReason::DxQsoOnTxFrequency);
      if (huntTarget)
        {
          LOG_INFO ("CACCIA " << m_nbmHuntTarget.toStdString () << " e' in QSO con un altro: lo lascio, passo al prossimo");
          m_nbmHuntDropped.insert (m_nbmHuntTarget, QDateTime::currentMSecsSinceEpoch ());
          m_nbmHuntTarget.clear ();
          m_nbmHuntTries = 0;
        }
      else if (maTarget)
        {
          LOG_INFO ("MULTI ANSWER " << m_nbmMaTarget.toStdString () << " e' in QSO con un altro: lo lascio, torno al CQ / alla coda");
          m_nbmMaLeft.insert (dxBase, QDateTime::currentMSecsSinceEpoch ());
          m_nbmMaTarget.clear ();
          m_nbmMaTries = 0;
          m_nbmMaTxTo.clear ();
          ui->dxCallEntry->clear ();
          ui->dxGridEntry->clear ();
          genStdMsgs (m_rpt);
          selectTx6Message ();
          auto_tx_mode (true);   // il CQ riparte davvero (prima la corsa si fermava in silenzio a coda vuota)
        }
      else if (mapRun)
        LOG_INFO ("MULTI ANSWER (MAP): un DX e' in QSO con un altro sulla mia frequenza TX, il MAP prosegue al periodo dopo");
      else keep.commit ();   // senza Caccia/MA (o QSO dell'operatore) lo stop resta un blocco
    }
    break;
  case Effect::Kind::LogStopped:
    LOG_INFO("STOPPED!");
    break;
  case Effect::Kind::StartTxAgainTimer:
    TxAgainTimer.start(effect.intValue);
    break;
  case Effect::Kind::ResetWatchdog:
    tx_watchdog(false);
    break;
  case Effect::Kind::StopWaitCallTimer:
    cancelWaitRetry(false);
    break;
  case Effect::Kind::DisableWaitAndCallControl:
    if (ui->DX_Call_Button->isChecked()) ui->DX_Call_Button->click();
    break;
  case Effect::Kind::StartWaitReplyTimer:
    startWaitRetry(true, effect.intValue, m_mode == "MSK144" ? m_dateTimeSeqStart : m_activeJt9Decode.context.sequenceStart);
    break;
  case Effect::Kind::StartWaitCallTimer:
    startWaitRetry(false, effect.intValue, m_mode == "MSK144" ? m_dateTimeSeqStart : m_activeJt9Decode.context.sequenceStart);
    break;
  case Effect::Kind::ScheduleStopTx:
    QTimer::singleShot(effect.intValue, this, [this] {on_stopTxButton_clicked();});
    break;
  case Effect::Kind::ScheduleNcccAutoReset:
    QTimer::singleShot(effect.intValue, this, [this] {
      auto_tx_mode(false);
      if (m_auto) ui->autoButton->click();
    });
    break;
  case Effect::Kind::ScheduleNoLoggingReset:
    QTimer::singleShot(effect.intValue, this, [=] {no_logging = false;});
    break;
  case Effect::Kind::ScheduleAutoFlagOff:
    QTimer::singleShot(effect.intValue, this, [this] {endQsoRepeat (QsoRepeatEnd::AutoDisabled); m_auto = false;});
    break;
  case Effect::Kind::QueueContestHint:
    break;
  case Effect::Kind::ProcessSyntheticMessageNow:
    processSyntheticMessage(message);
    break;
  case Effect::Kind::ProcessAutomaticSelectionNow: {
    QScopedValueRollback<bool> selectionContext {m_bDoubleClicked, true};
    auto snapshot = qsoReactionSnapshot(Qt::NoModifier, DecodedMessageReaction::SelectionOrigin::AutomaticSelection);
    snapshot.quickCall = false;
    auto const selection = DecodedMessageReaction::planProcessMessage(message, snapshot);
    if (selection.disposition != DecodedMessageReaction::ReactionDisposition::Reacted) return false;
    return applyQsoReactionPlan(selection, message, block_right_display);
  }
  }
  return true;
}

void MainWindow::showContestHint(DecodedMessageReaction::ContestHint hint)
{
  if (hint == DecodedMessageReaction::ContestHint::EuVhf) {
    MessageBox::information_message(this, tr(
      "Should you switch to EU VHF Contest mode?\n\n"
      "To do so, check 'Special operating activity' and\n"
      "'EU VHF Contest' on the Settings | Advanced tab."));
  } else if (hint == DecodedMessageReaction::ContestHint::FieldDay) {
    MessageBox::information_message(this, tr("Should you switch to ARRL Field Day mode?"));
  } else {
    MessageBox::information_message(this, tr("Should you switch to RTTY contest mode?"));
  }
}

void MainWindow::refreshQsoPane(DecodedText const& message)
{
  QString const previous = m_QSOText.trimmed();
  QString const current = message.clean_string().trimmed();
  if (previous == current || message.isTX()) return;

  if (m_mode == "MSK144" && m_config.insert_blank() && m_band_changed
      && m_currentBandPeriod == nominalRxBand () && !BlankLineInserted) {
    if (ui->actionUse_Dark_Style->isChecked()) {
      ui->decodedTextBrowser2->insertText(
        "------------------- " + m_currentBandPeriod + " -----------------", "#a2a2a2", "#000000");
    } else {
      ui->decodedTextBrowser2->insertLineSpacer(
        "------------------- " + m_currentBandPeriod + " -----------------");
    }
    BlankLineInserted = true;
    m_band_changed = false;
  }
  if (!current.contains(m_baseCall) || m_mode == "MSK144") {
    ui->decodedTextBrowser2->displayDecodedText(
      message, m_config.my_callsign(), m_mode, m_config.DXCC(), m_logBook, nominalRxBand (),
      m_config.ppfx(), false, false, 0.0, false, -99, "", m_muted);
  }
  m_QSOText = current;
}

void MainWindow::processMessage(DecodedText const& message, Qt::KeyboardModifiers modifiers,
                                DecodedMessageReaction::SelectionOrigin selection_origin)
{
  // NBMODES (C11): avviso se il CQ diretto non e' per il mio continente (si risponde lo stesso)
  {
    auto const w = nbm::directedCq (message.clean_string ());
    if (!w.isEmpty () && !m_config.my_callsign ().isEmpty ())
      {
        QString call, grid;
        message.deCallAndGrid (call, grid);
        auto const* cty = m_logBook.countries ();
        auto const mine = cty->lookup (m_config.my_callsign ()).continent;
        auto const theirs = Radio::is_callsign (call) ? cty->lookup (call).continent : AD1CCty::Continent::UN;
        if (!nbm::cqIsForMe (w, mine, theirs))
          nbmShowError (tr ("CQ %1").arg (w), tr ("%1 is calling CQ %2: the call is not for your continent").arg (call, w));
      }
  }
  // IC8TEM-Claude (8/12, voce 10): doppio clic su una riga FSK441 (testo libero): chi chiamare e con quale messaggio
  if (nbmFsk441Active () && nbmFsk441Pick (message.string ())) return;
  auto const snapshot = qsoReactionSnapshot(modifiers, selection_origin);
  auto const plan = DecodedMessageReaction::planProcessMessage(message, snapshot);
  // voce 156 (revisione): l'avviso del doppio clic vale solo se il piano ha preso il DX (non per un 73 finale,
  // un testo libero, una riga che non chiede risposta) e dice se Abilita TX era chiesto
  m_nbmLastPlanDx = m_nbmLastPlanAuto = false;
  for (auto const& e : plan.effects)
    {
      if (e.kind == DecodedMessageReaction::QsoReactionEffect::Kind::SetDxCall) m_nbmLastPlanDx = true;
      if (e.kind == DecodedMessageReaction::QsoReactionEffect::Kind::SetAutoEnabled && e.boolValue) m_nbmLastPlanAuto = true;
    }
  applyQsoReactionPlan(plan, message);
}

void MainWindow::processSyntheticMessage(DecodedText const& message)
{
  processSyntheticMessage(message, DecodedMessageReaction::SelectionOrigin::Synthetic);
}

void MainWindow::processSyntheticMessage(DecodedText const& message,
                                         DecodedMessageReaction::SelectionOrigin origin)
{
  auto const snapshot = qsoReactionSnapshot(Qt::NoModifier, origin);
  applyQsoReactionPlan(DecodedMessageReaction::planProcessMessage(message, snapshot), message);
}
void MainWindow::setTxMsg(int n)
{
  m_ntx=n;
  if(n==1) ui->txrb1->setChecked(true);
  if(n==2) ui->txrb2->setChecked(true);
  if(n==3) ui->txrb3->setChecked(true);
  if(n==4) ui->txrb4->setChecked(true);
  if(n==5) ui->txrb5->setChecked(true);
  if(n==6) ui->txrb6->setChecked(true);
}

void MainWindow::genCQMsg ()
{
  if (nbmFsk441Active ()) {   // IC8TEM-Claude (8/12, voce 10): «CQ IC8TEM» di FSK441
    nbmFsk441GenMsgs ();
    return;
  }
  auto const& my_callsign = m_config.my_callsign ();
  auto is_compound = my_callsign != m_baseCall;
  auto is_type_two = !is77BitMode () && is_compound && stdCall (m_baseCall) && !shortList (my_callsign);
  if(my_callsign.size () && m_config.my_grid().size ()) {
    auto const& grid = m_config.my_grid ();
    if (nbmCqTxActive ()) {
      if(stdCall (my_callsign)
         || is_type_two) {
        msgtype (QString {"CQ %1 %2 %3"}
               .arg (m_operatingFrequency.rx () / 1000 - m_operatingFrequency.rx () / 1000000 * 1000, 3, 10, QChar {'0'})
               .arg (my_callsign)
               .arg (grid.left (4)),
               ui->tx6);
      } else {
        msgtype (QString {"CQ %1 %2"}
               .arg (m_operatingFrequency.rx () / 1000 - m_operatingFrequency.rx () / 1000000 * 1000, 3, 10, QChar {'0'})
               .arg (my_callsign),
               ui->tx6);
      }
    } else {
      if (stdCall (my_callsign)
          || is_type_two) {
        msgtype (QString {"%1 %2 %3"}.arg(m_CQtype).arg(my_callsign)
                 .arg(grid.left(4)),ui->tx6);
      } else {
        msgtype (QString {"%1 %2"}.arg(m_CQtype).arg(my_callsign),ui->tx6);
      }
    }
    if ((m_mode=="JT4" or m_mode=="Q65") and  ui->cbShMsgs->isChecked()) {
      if (ui->cbTx6->isChecked ()) {
        msgtype ("@1250  (SEND MSGS)", ui->tx6);
      } else {
        msgtype ("@1000  (TUNE)", ui->tx6);
      }
    }

    QString t=ui->tx6->text();
    QStringList tlist=t.split(" ");
    if((m_mode=="FT4" or m_mode=="FT8" or m_mode=="MSK144" || "Q65" == m_mode) and
       SpecOp::NONE != m_specOp and SpecOp::HOUND != m_specOp and SpecOp::Q65_PILEUP != m_specOp and
       ( tlist.at(1)==my_callsign or
         tlist.at(2)==my_callsign ) and
       stdCall(my_callsign)) {
       if(m_config.Individual_Contest_Name() && SpecOp::FOX != m_specOp)  {
            m_cqStr = m_config.Contest_Name();
       } else {
       if(SpecOp::NA_VHF == m_specOp)    m_cqStr="TEST";
       if(SpecOp::EU_VHF == m_specOp)    m_cqStr="TEST";
       if(SpecOp::FIELD_DAY == m_specOp) m_cqStr="FD";
       if(SpecOp::RTTY == m_specOp)      m_cqStr="RU";
       if(SpecOp::WW_DIGI == m_specOp)   m_cqStr="WW";
       if(SpecOp::ARRL_DIGI == m_specOp) m_cqStr="TEST";
       }
      if( tlist.at(1)==my_callsign ) {
         t="CQ " + m_cqStr + " " + tlist.at(1) + " " + tlist.at(2);
      } else {
         t="CQ " + m_cqStr + " " + tlist.at(2) + " " + tlist.at(3);
      }
      ui->tx6->setText(t);
    }
  } else {
    ui->tx6->clear ();
  }
  nbmApplyCqMacros ();   // IC8TEM-Claude (16/12, voce 427): la macro del CQ dell'operatore
}

void MainWindow::abortQSO()
{
  bool b=m_auto;
  clearDX();
  if(b) auto_tx_mode(false);
  ui->txrb6->setChecked(true);
}

bool MainWindow::stdCall(QString const& w)
{
  return Radio::is_standard_callsign(w);
}

bool MainWindow::is77BitMode () const
{
  return "FT8" == m_mode || "FT4" == m_mode || "MSK144" == m_mode
    || "FST4" == m_mode || "Q65" == m_mode;
}

bool MainWindow::rr73_tx4_allowed () const
{
  return Rr73Policy::tx4AllowsRr73 (m_mode, m_bShMsgs);
}

bool MainWindow::send_rr73_for_tx4 () const
{
  // IC8TEM-Claude (10/12, voce 190, guida W7GJ p.2: «NEVER use RR73 on EME»): in Q65 EME sempre RRR, anche con
  // RR73 scelto o col partner che chiude con «R <locatore>» (voce 81)
  return nbm::q65eme::sendRr73 (nbmQ65Eme (), rr73_tx4_allowed () && ("FT4" == m_mode || m_send_RR73
                                  || (!m_nbmRr73Partner.isEmpty () && Radio::base_callsign (m_hisCall) == m_nbmRr73Partner)));
}

bool MainWindow::nbmQ65Eme () const
{
  return nbm::q65eme::active (m_mode, m_config.enable_VHF_features (), m_config.decode_at_52s ());
}

// IC8TEM-Claude (10/12, voce 190, guida W7GJ p.2): in EME l'RRR si ripete finche' arriva il 73 dell'altro;
// senza «Tx fino alla ricezione di 73» il QSO si chiudeva dopo il primo RRR. Il valore salvato in Impostazioni non cambia.
bool MainWindow::nbmRepeatTx () const
{
  return nbm::q65eme::repeatTx (nbmQ65Eme (), m_config.repeat_Tx ());
}

void MainWindow::set_rr73_tx4 (bool enabled)
{
  if (enabled && !rr73_tx4_allowed ()) {
    auto mode = m_bShMsgs ? tr ("%1 shorthand-message mode").arg (m_mode) : m_mode;
    MessageBox::information_message (this, tr (
        "RR73 is not available in %1. Tx4 uses RRR in this mode.").arg (mode));
    return;
  }

  // IC8TEM-Claude (10/12, voce 190): in Q65 EME la scelta resta salvata ma Tx4 manda sempre RRR (guida W7GJ p.2)
  if (enabled && nbmQ65Eme ())
    showStatusMessage (tr ("Q65 EME (Decode after EME delay): Tx4 stays RRR, RR73 is not used on EME"));
  if (enabled != m_send_RR73) endQsoRepeat (QsoRepeatEnd::ActivityChanged);
  m_send_RR73 = enabled;
  if ("FT4" == m_mode) m_send_RR73 = true;
  genStdMsgs (m_rpt);
}

// IC8TEM-Claude (10/12, voce 132): JTDX ricordava dove si era trascinata la barra orizzontale di Attivita' di banda e
// la rimetteva li' dopo ogni decodifica (m_position, sette punti). Bastava trascinarla una volta per avere tutte le
// righe nuove senza ora e dB. Ora non la ricorda piu': m_position resta 0 e le righe ripartono da sinistra.
void MainWindow::ScrollBarPosition(int) {
  m_position = 0;
}

void MainWindow::genStdMsgsForSelection(QString const& rpt, bool unconditional)
{
  if (!m_hisCall.isEmpty()) cancelAutomaticCQSelection ();
  genStdMsgs(rpt, unconditional);
}

void MainWindow::genStdMsgs(QString rpt, bool unconditional)
{
  // IC8TEM-Claude (8/12, voce 10, proposta FSK441 2): in FSK441 Tx1..Tx6 sono i messaggi IARU in testo libero
  // («K1ABC IC8TEM 26», «R26», «RRR», «73», «CQ IC8TEM») col rapporto automatico dai ping
  if (nbmFsk441Active ()) {
    nbmFsk441GenMsgs ();
    return;
  }
  genCQMsg ();
  auto const& hisCall=ui->dxCallEntry->text();
  if(!hisCall.size ()) {
    ui->labAz->clear ();
    ui->tx1->clear ();
    ui->tx2->clear ();
    ui->tx3->clear ();
    ui->tx4->clear ();
    if(unconditional && !keepTx5) ui->tx5->lineEdit ()->clear ();   //Test if it needs sending again
    m_gen_message_is_cq = false;
    return;
  }
  // IC8TEM-Claude (16/12, voce 427): uscendo (anche dal ritorno dei modi a 77 bit) le macro Tx1-Tx5 dell'operatore,
  // solo dove il programma ha messo il messaggio della macro di serie (mainwindow_txmacros.cpp)
  struct NbmMacrosAtEnd {MainWindow * w; QString const& r; ~NbmMacrosAtEnd () {w->nbmApplyTxMacros (r);}} const nbmMacrosAtEnd {this, rpt};
  m_hisCall0 = hisCall;
  auto const& my_callsign = m_config.my_callsign ();
  auto is_compound = my_callsign != m_baseCall;
  auto is_type_one = !is77BitMode () && is_compound && shortList (my_callsign);
  auto const& my_grid = m_config.my_grid ().left (4);
  auto const& hisBase = Radio::base_callsign (hisCall);
  auto eme_short_codes = nbmJt65Vhf () && ui->cbShMsgs->isChecked ()   // voce 148
      && m_mode == "JT65";

  bool bMyCall=stdCall(my_callsign);
  bool bHisCall=stdCall(hisCall);
  // IC8TEM-Claude (12/12, voce 261, IC8TEM: «fai la voce 261», JTDX 2.2.160 rc10 / MSHV 2.76): con tutti e due i
  // nominativi non standard (YW18FIFA con LZ2020HV, IC8TEM/P con IK0NHT/QRP, un /P con un /R) le righe sotto davano
  // «<suo> mio locatore» e «<suo> mio -10», che non si codificano: il QSO non poteva andare oltre il Tx1. Ora
  // Tx1..Tx5 seguono la regola di MSHV (NbmTwoNonStd.hpp), solo fuori dai contest e senza i messaggi brevi MSK144.
  auto const twoNonStd = nbm::twononstd::plan (my_callsign, hisCall);
  bool const useTwoNonStd = is77BitMode () && twoNonStd.active && SpecOp::NONE == m_specOp
      && !(m_mode == "MSK144" && m_bShMsgs);

  QString t0=hisBase + " " + m_baseCall + " ";
  QString t0s=hisCall + " " + my_callsign + " ";
  QString t0a,t0b;

  if (is77BitMode () && bHisCall && bMyCall) t0=hisCall + " " + my_callsign + " ";
  t0a="<"+hisCall + "> " + my_callsign + " ";
  t0b=hisCall + " <" + my_callsign + "> ";

  QString t00=t0;
  QString t {t0 + my_grid};
  if(!bMyCall) t=t0a;
  msgtype(t, ui->tx1);
  if (eme_short_codes) {
    t=t+" OOO";
    if(!bHisCall) t=hisCall + " " + m_baseCall + " OOO";
    if(!bMyCall) t=hisBase + " " + my_callsign + " OOO";
    msgtype(t, ui->tx2);
    msgtype("RO", ui->tx3);
    msgtype("RRR", ui->tx4);
    msgtype("73", ui->tx5->lineEdit());
  } else {
    int n=rpt.toInt();
    rpt = rpt.asprintf("%+2.2d",n);

    if (is77BitMode ()) {
      QString t2,t3;
      QString sent=rpt;
      QString rs,rst;
      int nn=(n+36)/6;
      if(nn<2) nn=2;
      if(nn>9) nn=9;
      rst = rst.asprintf("5%1d9 ",nn);
      rs=rst.mid(0,2);
      t=t0;
      if(!bMyCall) {
        t=t0b;
        msgtype(t0a, ui->tx1);
      }
      if(!bHisCall) {
        t=t0a;
        msgtype(t0a + my_grid, ui->tx1);
      }
      if (useTwoNonStd) {   // voce 261
        t=twoNonStd.rptCalls + " ";
        msgtype(twoNonStd.tx1, ui->tx1);
      }
      if(SpecOp::NA_VHF==m_specOp) sent=my_grid;
      if(SpecOp::WW_DIGI==m_specOp) sent=my_grid;
      if(SpecOp::ARRL_DIGI==m_specOp) sent=my_grid;
      if(SpecOp::Q65_PILEUP==m_specOp) sent=my_grid;
      if(SpecOp::FIELD_DAY==m_specOp) sent=m_config.Field_Day_Exchange();
      if(SpecOp::RTTY==m_specOp) {
        sent=rst + m_config.RTTY_Exchange();
        QString t1=m_config.RTTY_Exchange();
        if(t1=="DX" or t1=="#") {
          t1 = t1.asprintf("%4.4d",ui->sbSerialNumber->value());
          sent=rst + t1;
        }
        if(t1.contains(four_digit_regexp)) {
          t1 = m_config.RTTY_Exchange();
        }
      }
      if(SpecOp::EU_VHF==m_specOp) {
        QString a;
        t="<" + t0s.split(" ").at(0) + "> <" + t0s.split(" ").at(1) + "> ";
        a = a.asprintf("%4.4d ",ui->sbSerialNumber->value());
        sent=rs + a + m_config.my_grid();
      }
      msgtype(t + sent, ui->tx2);
      if(sent==rpt) msgtype(t + "R" + sent, ui->tx3);
      if(sent!=rpt) msgtype(t + "R " + sent, ui->tx3);
      if(m_mode=="FT4" and SpecOp::RTTY==m_specOp) {
        QDateTime now=QDateTime::currentDateTimeUtc();
        int sinceTx3 = m_dateTimeSentTx3.secsTo(now);
        int sinceRR73 = m_dateTimeRcvdRR73.secsTo(now);
        if(m_bDoubleClicked and (sinceTx3 < 15) and (sinceRR73 < 3)) {
          t="TU; " + ui->tx3->text();
          ui->tx3->setText(t);
        }
      }
    }

    if(m_mode=="MSK144" and m_bShMsgs) {
      int i=t0s.length()-1;
      t0="<" + t0s.mid(0,i) + "> ";
      if(SpecOp::NA_VHF != m_specOp) {
        if(n<=-2) n=-3;
        if(n>=-1 and n<=1) n=0;
        if(n>=2 and n<=4) n=3;
        if(n>=5 and n<=7) n=6;
        if(n>=8 and n<=11) n=10;
        if(n>=12 and n<=14) n=13;
        if(n>=15) n=16;
        rpt = rpt.asprintf("%+2.2d",n);
      }
    }

    if (!is77BitMode ()) {
      t=(is_type_one ? t0 : t00) + rpt;
      msgtype(t, ui->tx2);
      t=t0 + "R" + rpt;
      msgtype(t, ui->tx3);
    }

    if(m_mode=="MSK144" and m_bShMsgs) {
      if(m_specOp==SpecOp::NONE) {
        t=t0 + "R" + rpt;
        msgtype(t, ui->tx3);
      }
    }

    auto send_rr73 = send_rr73_for_tx4 ();
    t=t0 + (send_rr73 ? "RR73" : "RRR");
    if((m_mode=="MSK144" and !m_bShMsgs) or m_mode=="FT8" or m_mode=="FT4" || m_mode == "FST4" || m_mode == "Q65") {
      if(!bHisCall and bMyCall) t=hisCall + " <" + my_callsign + "> " + (send_rr73 ? "RR73" : "RRR");
      if(bHisCall and !bMyCall) t="<" + hisCall + "> " + my_callsign + " " + (send_rr73 ? "RR73" : "RRR");
      if (useTwoNonStd) t=twoNonStd.endCalls + " " + (send_rr73 ? "RR73" : "RRR");   // voce 261
    }
    if ((m_mode=="JT4" || m_mode=="Q65") && m_bShMsgs) t="@1500  (RRR)";
    msgtype(t, ui->tx4);

    t=t0 + "73";
    if((m_mode=="MSK144" and !m_bShMsgs) or m_mode=="FT8" or m_mode=="FT4" || m_mode == "FST4" || m_mode == "Q65") {
      if(!bHisCall and bMyCall) t=hisCall + " <" + my_callsign + "> 73";
      if(bHisCall and !bMyCall) t="<" + hisCall + "> " + my_callsign + " 73";
      if (useTwoNonStd) t=twoNonStd.endCalls + " 73";   // voce 261
    }
    if (m_mode=="JT4" || m_mode=="Q65") {
      if (m_bShMsgs) t="@1750  (73)";
      if (!keepTx5) msgtype(t, ui->tx5->lineEdit());
    } else if ("MSK144" == m_mode && m_bShMsgs) {
      if (!keepTx5) msgtype(t, ui->tx5->lineEdit());
    } else if(unconditional || hisBase != m_lastCallsign || !m_lastCallsign.size ()) {
      // only update tx5 when forced or  callsign changes
      if (!keepTx5) msgtype(t, ui->tx5->lineEdit());
      m_lastCallsign = hisBase;
    }
  }

  if (is77BitMode ()) return;

  if (is_compound) {
    if (is_type_one) {
      t=hisBase + " " + my_callsign;
      msgtype(t, ui->tx1);
    } else {
      t = "DE " + my_callsign + " ";
      switch (m_config.type_2_msg_gen ())
        {
        case Configuration::type_2_msg_1_full:
          msgtype(t + my_grid, ui->tx1);
          if (!eme_short_codes) {
            if(is77BitMode () && SpecOp::NA_VHF == m_specOp) {
              msgtype(t + "R " + my_grid, ui->tx3); // #### Unreachable code
            } else {
              msgtype(t + "R" + rpt, ui->tx3);
            }
            if ((m_mode != "JT4" && m_mode != "Q65") || !m_bShMsgs) {
              if (!keepTx5) msgtype(t + "73", ui->tx5->lineEdit ());
            }
          }
          break;

        case Configuration::type_2_msg_3_full:
          if (is77BitMode () && SpecOp::NA_VHF == m_specOp) {
            msgtype(t + "R " + my_grid, ui->tx3);
            msgtype(t + "RRR", ui->tx4);
          } else {
            msgtype(t00 + my_grid, ui->tx1);
            msgtype(t + "R" + rpt, ui->tx3);
          }
          if (!eme_short_codes && ((m_mode != "JT4" && m_mode != "Q65") || !m_bShMsgs)) {
            if (!keepTx5) msgtype(t + "73", ui->tx5->lineEdit ());
          }
          break;

        case Configuration::type_2_msg_5_only:
          msgtype(t00 + my_grid, ui->tx1);
          if (!eme_short_codes) {
            if (is77BitMode () && SpecOp::NA_VHF == m_specOp) {
              msgtype(t + "R " + my_grid, ui->tx3); // #### Unreachable code
              msgtype(t + "RRR", ui->tx4);
            } else {
              msgtype(t0 + "R" + rpt, ui->tx3);
            }
          }
          // don't use short codes here as in a sked with a type 2
          // prefix we would never send out prefix/suffix
          if (!keepTx5) msgtype(t + "73", ui->tx5->lineEdit ());
          break;
        }
    }
    if (hisCall != hisBase
        && m_config.type_2_msg_gen () != Configuration::type_2_msg_5_only
        && !eme_short_codes) {
      // cfm we have his full call copied as we could not do this earlier
      t = hisCall + " 73";
      if (!keepTx5) msgtype(t, ui->tx5->lineEdit ());
    }
  } else {
    if (hisCall != hisBase and SpecOp::HOUND != m_specOp) {
      if (shortList(hisCall)) {
        // cfm we know his full call with a type 1 tx1 message
        t = hisCall + " " + my_callsign;
        msgtype(t, ui->tx1);
      }
      else if (!eme_short_codes
               && ("MSK144" != m_mode || !m_bShMsgs)) {
        t=hisCall + " 73";
        if (!keepTx5) msgtype(t, ui->tx5->lineEdit ());
      }
    }
  }
  m_rpt=rpt;
  if(SpecOp::HOUND == m_specOp and is_compound) ui->tx1->setText("DE " + my_callsign);
}

void MainWindow::TxAgain()
{
  auto_tx_mode(true);
}

void MainWindow::clearDX ()
{
  m_nbmQsoReportFirstCall.clear ();   // IC8TEM-Claude (5/12, Tx1 dal clic destro): fine della forzatura per QSO
  endQsoRepeat (QsoRepeatEnd::Superseded);
  set_dateTimeQSO (-1);
  if (m_QSOProgress != CALLING) {
    auto_tx_mode (false);
  }
  ui->dxCallEntry->clear ();
  if (m_config.clear_DXgrid () or (SpecOp::HOUND == m_specOp && m_config.superFox())) ui->dxGridEntry->clear ();
  if (!keepTx5) ui->tx5->setCurrentText("");   // clear tx5
  if (nbm::wp::respondAvailable (ui->respondComboBox, ui->actionSWL_Mode->isChecked ())) {
    m_autoRespondScores.reset();
  }
  m_lastCallsign.clear ();
  m_rptSent.clear ();
  m_rptRcvd.clear ();
  m_qsoStart.clear ();
  m_qsoStop.clear ();
  m_inQSOwith.clear();
  genStdMsgs (QString {});
  if (m_mode=="FT8" and SpecOp::HOUND == m_specOp) {
    m_ntx=1;
    ui->txrb1->setChecked(true);
    m_hisCall = "";
    m_hisCall0 = "";
  } else {
    m_ntx=6;
    ui->txrb6->setChecked(true);
  }
  m_QSOProgress = CALLING;
}

void MainWindow::lookup()
{
  QString hisCall {ui->dxCallEntry->text()};
  QString hisgrid0 {ui->dxGridEntry->text()};
  if (!hisCall.size ()) return;
  // IC8TEM-Claude (16/12, voce 419, IC8TEM: «la ricerca quadrati in msk144 con vista mshv non funziona», «ancora qua non
  // va»): la lettura di WSJT-X si fermava a 999.999 righe; il CALL3.TXT di IC8TEM ne ha 1.270.993 in ordine alfabetico e
  // i nominativi dopo OM6KDD (ON, PA, S5, SP, UR, VE, W, YO, YU...) non si trovavano mai, in ogni vista e modo. Ora il
  // locatore viene dall'indice di CALL3.TXT che il programma ha gia' in memoria (nessuna lettura del file a ogni clic,
  // nessuna memoria in piu'); se l'indice non e' ancora pronto o il file e' appena cambiato, si legge il file fino in
  // fondo. Stesse regole di prima: senza file non si tocca niente; nominativo assente = si cancella solo un locatore non
  // valido; uno di 4 caratteri si completa solo con lo stesso quadrato
  auto const path = m_config.writeable_data_dir ().absoluteFilePath ("CALL3.TXT");
  if (!QFile::exists (path)) return;
  QString hisgrid;
  if (!(m_nbmG7 && m_nbmG7->call3Grid (hisCall, &hisgrid))) nbm::Call3Index::scan (path, hisCall, &hisgrid);
  if (hisgrid.isEmpty ()) {
    if(!hisgrid0.contains(MainWindow::grid_regexp)) {
      ui->dxGridEntry->clear();
    }
    return;
  }
  if (hisgrid != hisgrid0
      && (hisgrid0.isEmpty()
          || (hisgrid0.size() == 4 && hisgrid.left(4) == hisgrid0))) {
    ui->dxGridEntry->setText(hisgrid);
  }
}




void MainWindow::msgtype(QString t, QLineEdit* tx)               //msgtype()
{
// Set background colors of the Tx message boxes, depending on message type
  char message[38];
  char msgsent[38];
  QByteArray s=t.toUpper().toLocal8Bit();
  ba2msg(s,message);
  int ichk=1,itype=0;
  gen65(message, &ichk,msgsent, const_cast<int*>(itone0), &itype);
  msgsent[22]=0;
  bool text=false;
  bool shortMsg=false;
  if(itype==6) text=true;

//### Check this stuff ###
  if(itype==7 and nbmJt65Vhf () and m_mode=="JT65") shortMsg=true;   // voce 148
  if(m_mode=="MSK144" and t.mid(0,1)=="<") text=false;
  if((m_mode=="MSK144" or m_mode=="FT8" or m_mode=="FT4" || "Q65" == m_mode) and
     SpecOp::NA_VHF==m_specOp) {
    int i0=t.trimmed().length()-7;
    if(t.mid(i0,3)==" R ") text=false;
  }
  text=false;
//### ... to here ...


  QPalette p(tx->palette());
  if(text) {
    p.setColor(QPalette::Base,"#ffccff");       //pink
  } else {
    if(shortMsg) {
      p.setColor(QPalette::Base,"#66ffff");     //light blue
    } else {
      p.setColor(QPalette::Base,Qt::transparent);
      if ("MSK144" == m_mode && t.count ('<') == 1) {
        p.setColor(QPalette::Base,"#00ffff");   //another light blue
      }
    }
  }
  tx->setPalette(p);

  auto pos  = tx->cursorPosition ();
  tx->setText(t.toUpper());
  tx->setCursorPosition (pos);
}

void MainWindow::on_tx1_editingFinished()                       //tx1 edited
{
  if (m_ntx==1) clear_generated_message_error ();
  if (SpecOp::HOUND==m_specOp && m_config.superFox() && !m_bDoubleClicked) {
    clearDX();
    return;
  }
  QString t=ui->tx1->text();
  msgtype(t, ui->tx1);
}

void MainWindow::on_tx2_editingFinished()                       //tx2 edited
{
  QString t=ui->tx2->text();
  msgtype(t, ui->tx2);
  if (m_ntx==2) clear_generated_message_error ();
}

void MainWindow::on_tx3_editingFinished()                       //tx3 edited
{
  if (m_ntx==3) clear_generated_message_error ();
  if (SpecOp::HOUND==m_specOp && m_config.superFox() && !m_bDoubleClicked) {
    clearDX();
    return;
  }
  QString t=ui->tx3->text();
  msgtype(t, ui->tx3);
}

void MainWindow::on_tx4_editingFinished()                       //tx4 edited
{
  QString t=ui->tx4->text();
  msgtype(t, ui->tx4);
  if (m_ntx==4) clear_generated_message_error ();
}

void MainWindow::on_tx5_currentTextChanged (QString const& text) //tx5 edited
{
  msgtype(text, ui->tx5->lineEdit ());
  if (m_ntx==5) clear_generated_message_error ();
}

void MainWindow::on_tx6_editingFinished()                       //tx6 edited
{
  QString t=ui->tx6->text().toUpper();
  if(t.indexOf(" ")>0) {
    QString t1=t.split(" ").at(1);
    QRegExp AZ4("^[A-Z]{1,4}$");
    QRegExp NN3("^[0-9]{1,3}$");
    m_CQtype="CQ";
    if(t1.size()<=4 and t1.contains(AZ4)) m_CQtype="CQ " + t1;
    if(t1.size()<=3 and t1.contains(NN3)) m_CQtype="CQ " + t1;
  }
  msgtype(t, ui->tx6);
  if (m_ntx==6) clear_generated_message_error ();
}

void MainWindow::on_RoundRobin_currentTextChanged(QString)
{
  ui->sbTxPercent->setEnabled (
    configuredRoundRobinPolicy ().kind == BeaconTx::RoundRobinPolicy::Kind::Random);
  m_beaconTxController.setRoundRobinPolicy (beaconRoundRobinPolicy ());
}


void MainWindow::wheelEvent(QWheelEvent *event)         // mouse wheel events
{
  // F1 (come MSHV-IC8TEM, richiesta DK5EW): la rotella sulla frequenza funziona appena il mouse e'
  // sopra la QRG, senza clic prima. Sopra una cifra cambia quella cifra (coerente con i clic G19),
  // altrove +/-1 kHz. Niente in trasmissione. I 120 per scatto si sommano (rotelle hi-res e touchpad
  // mandano frazioni). La frequenza nuova si vede subito; va alla radio 150 ms dopo l'ultimo scatto,
  // una sola volta e per il solo valore (il Doppler la tratta come una frequenza scritta).
  // IC8TEM-Claude (12/12, IZ7NLJ): anche sulla frequenza grande della fascia (viste MSHV e compatta)
  QLabel * const dialLab = nbmDialLabelUnderMouse ();
  if (dialLab && !m_rigState.ptt ()) {
    int const dy = event->angleDelta ().y () ? event->angleDelta ().y () : event->angleDelta ().x ();
    if (dy == 0) { QMainWindow::wheelEvent (event); return; }
    m_nbmWheelAccum += dy;
    int const steps = m_nbmWheelAccum / 120;              // un notch = 120
    if (steps == 0) { event->accept (); return; }         // sotto un notch: accumula e aspetta
    m_nbmWheelAccum -= steps * 120;
    Frequency const base = m_nbmWheelTarget ? m_nbmWheelTarget : m_operatingFrequency.correctedRx ();
    double weight = 1000.0;                               // altrove: 1 kHz a scatto
    double const w = nbmFreqDigitWeightAt (dialLab->mapFromGlobal (event->globalPosition ().toPoint ()).x (), dialLab);
    if (w > 0.0) weight = w;                              // sopra una cifra: quella cifra
    qint64 nf = qint64 (base) + qint64 (weight) * steps;
    if (nf < 1) nf = 1;
    m_nbmWheelTarget = Frequency (nf);
    ui->labDialFreq->setText (Radio::pretty_frequency_MHz_string (m_nbmWheelTarget));   // subito a video
    if (dialLab != ui->labDialFreq) dialLab->setText (ui->labDialFreq->text ());
    if (!m_nbmWheelTimer) {
      m_nbmWheelTimer = new QTimer (this);
      m_nbmWheelTimer->setSingleShot (true);
      connect (m_nbmWheelTimer, &QTimer::timeout, this, [this] {nbmWheelApply ();});
    }
    m_nbmWheelTimer->start (150);
    event->accept ();
    return;
  }
  QMainWindow::wheelEvent (event);
}

void MainWindow::mousePressEvent(QMouseEvent *event)    // mouse press events
{
  if(ui->labDialFreq->hasFocus()) {                         // kHz + or -
    if (event->button() & Qt::RightButton) {
      requestBandChange (m_operatingFrequency.rx () + 1000, FrequencyRequestOrigin::User);
    } else if (event->button() & Qt::LeftButton) {
      requestBandChange (m_operatingFrequency.rx () - 1000, FrequencyRequestOrigin::User);
    }
    ui->labDialFreq->clearFocus();
  }
  if(ui->tuneButton->hasFocus() && (event->button() & Qt::RightButton)) {      // Tune button
    if (rigTuneTimer.isActive () || m_pendingRigTune) cancelRigTune ();
    else if (!m_closing && !blocked && !m_tx_inhibited
             && rigFrequencyChangeDecision (RigFrequencyChangePolicy::ChangeKind::NominalQsy).allowed)
      {
        if (m_auto) auto_tx_mode (false);
        if (m_config.prepare_radio_mode ())
          {
            m_pendingRigTune = true;
            startPendingRigTune ();
          }
      }
    ui->tuneButton->clearFocus();
  }
  if(ui->DX_Call_Button->hasFocus() && (event->button() & Qt::RightButton)) {  // DX_Call_Button
    clearDX();                                   // clear dxCallEntry
    ui->dxGridEntry->clear ();                   // clear dxGridEntry
    if (!keepTx5) ui->tx5->setCurrentText("");   // clear tx5
    if (nbm::wp::respondAvailable (ui->respondComboBox, ui->actionSWL_Mode->isChecked ())) {
      m_autoRespondScores.reset();
    }
    ui->DX_Call_Button->clearFocus();
  }
  if(m_config.alternate_erase_button() && ui->EraseButton->hasFocus() && (event->button() & Qt::RightButton)) {
     ui->decodedTextBrowser2->erase ();
     ui->EraseButton->clearFocus();
  }
  if(ui->q65Button->hasFocus() && (event->button() & Qt::RightButton)
     && (event->modifiers() & Qt::ControlModifier)
     && nbmExpEnsureUnlocked ("Q65")) {                                       // Ctrl+right-click: switch to Q65_Pileup mode
      // IC8TEM-Claude (11/12, voce 270): con Q65 bloccato prima il popup, il Pile-up si accende solo dopo lo sblocco
      if (m_specOp != SpecOp::Q65_PILEUP) {
        m_q65PileupCopiedLastRxCall.clear();
        m_q65PileupCopiedCallers.clear();
      }
      m_config.setSpecial_Q65_Pileup();
      m_specOp=m_config.special_op_id();
      on_actionQ65_triggered();
      ui->q65Button->clearFocus();
  }
  if(QStandardPaths::isTestModeEnabled () && ui->jt65Button->hasFocus() && (event->button() & Qt::RightButton)) {      // switch to JT9 mode (NBMODES: JT9 tolto, solo prove)
      on_actionJT9_triggered();
      ui->jt65Button->clearFocus();
  }
  if(ui->houndButton->hasFocus() && (event->button() & Qt::RightButton)) {     // toggle SuperFox mode

      not_erase = true;         // prevent erasing the decodedTextBrowser
      QTimer::singleShot (250, this, [=] {

        not_erase = false;
      });
      ui->houndButton->clearFocus();
      // IC8TEM-Claude (16/12, voce 402): con Hound o Fox accesi e' un cambio di scelta come dal menu (stesse domande,
      // mai durante la TX); spenti, come prima: si cambia la casella SuperFox e si va in FT8
      auto const choice = nbmDxpedCurrent ();
      bool const sf = m_config.superFox ();
      if (nbm::dxped::isHound (choice))
        nbmDxpedRequest (sf ? nbm::dxped::Choice::Hound : nbm::dxped::Choice::SuperHound);
      else if (nbm::dxped::isFox (choice))
        nbmDxpedRequest (sf ? nbm::dxped::Choice::Fox : nbm::dxped::Choice::SuperFox);
      else if (!m_transmitting && !m_tune) {
        m_config.toggle_SF();
        set_mode("FT8", ModeEntry::RetunePolicy::Preserve);
      }
  }
  // Search callsign on qrz.com, qrzcq.com or hamqth.com
  if(ui->lookupButton->hasFocus() && (event->button() & Qt::RightButton)) {   // search callsign on QRZ.com
    QString hisCall=ui->dxCallEntry->text();
    if (hisCall !="") QDesktopServices::openUrl (QUrl {"https://www.qrz.com/db/" + hisCall});
    ui->lookupButton->clearFocus();
  }
  if(ui->addButton->hasFocus() && (event->button() & Qt::RightButton)) {      // search callsign on hamqth.com
    QString hisCall=ui->dxCallEntry->text();
    if (hisCall !="") QDesktopServices::openUrl (QUrl {"https://www.hamqth.com/" + hisCall});
    ui->addButton->clearFocus();
  }
  if(ui->ignoreButton->hasFocus() && (event->button() & Qt::RightButton)) {   // search callsign on qrzcq.com
    QString hisCall=ui->dxCallEntry->text();
    if (hisCall !="") QDesktopServices::openUrl (QUrl {"https://www.qrzcq.com/call/" + hisCall});
    ui->ignoreButton->clearFocus();
  }
  // Wait & Pounce: in WSJT-X era il tasto destro su Abilita TX. In NBMODES il tasto destro su Abilita TX e' solo l'aggancio
  // del nominativo (voce 90, «aspettare il DX»); W&P ha il suo pulsante e la sua voce di menu (voce 99, mainwindow_waitpounce.cpp)
  if(ui->DecodeButton->hasFocus() && (event->button() & Qt::RightButton)) {   // Decode button
    clearHungDecoderStatus("Decode button right-click");
    ui->DecodeButton->clearFocus();
  }
  if(ui->ft8Button->hasFocus() && (event->button() & Qt::RightButton)) {     // Switch contest mode on/off

      not_erase = true;  // prevent erasing the decodedTextBrowser
      QTimer::singleShot (350, this, [=] {not_erase = false;});
      m_specOp=m_config.special_op_id();
      if (!m_config.bSpecialOp()) {
        m_config.setSpecial_On();
        if (m_specOp==SpecOp::HOUND) {
        configureHound (true, ModeEntry::RetunePolicy::Preserve);
        }
      } else {
        m_config.setSpecial_None();
        if(ui->txrb1->isChecked()) on_txb2_clicked();
        if (m_specOp==SpecOp::HOUND) {
        ui->houndButton->setChecked(false);
        m_config.setSpecial_None();
        }
        m_specOp=m_config.special_op_id();
        ui->tx1->setEnabled(elide_tx1_not_allowed () || m_tx1_enabled_preference);
        ui->txb1->setEnabled(true);
      }
      m_specOp=m_config.special_op_id();
      SpecOp nContest0=m_specOp;
      if(m_specOp!=nContest0) {
        ui->tx1->setEnabled(true);
        ui->txb1->setEnabled(true);
        set_mode(m_mode, ModeEntry::RetunePolicy::Preserve);
      }
      displayDialFrequency ();
      update_watchdog_label ();
      checkMSK144ContestType();
      chkFT4();
      if(SpecOp::EU_VHF==m_specOp and m_config.my_grid().size()<6) {
        MessageBox::information_message (this,
          "EU VHF Contest messages require a 6-character locator.");
      }
      if((m_specOp==SpecOp::FOX or m_specOp==SpecOp::HOUND) and
          m_mode!="FT8") {
        MessageBox::information_message (this,
          "Fox-and-Hound operation is available only in FT8 mode.\nGo back and change your selection.");
      }
      ui->labDXped->setVisible(SpecOp::NONE != m_specOp);
      if (!isSuperHoundOperation ()) m_houndVerified = false;
      updateHoundVerificationStyle ();
      set_mode(m_mode, ModeEntry::RetunePolicy::Preserve);
      configActiveStations();
      check_button_color();
      ui->ft8Button->clearFocus();
      statusChanged();
  }
  // freeze the Tx5 text
  if(ui->txb5->hasFocus() && (event->button() & Qt::RightButton)) {
      if (!keepTx5) {
        keepTx5 = true;
        ui->tx5->setStyleSheet("color: #000000; background-color: #ffff00");
      } else {
        keepTx5 = false;
        ui->tx5->setStyleSheet("");
      }
      ui->txb5->clearFocus();
  }
  // Toggle FT8 DXp frequencies
  if(ui->pb80->hasFocus() && (event->button() & Qt::RightButton) && (m_mode=="FT8" || m_mode=="FT4")) {
    requestAlternateBandFrequency (3567000);
    ui->pb80->clearFocus();
  }
  if(ui->pb40->hasFocus() && (event->button() & Qt::RightButton) && (m_mode=="FT8" || m_mode=="FT4")) {
    requestAlternateBandFrequency (7056000);
    ui->pb40->clearFocus();
  }
  if(ui->pb30->hasFocus() && (event->button() & Qt::RightButton) && (m_mode=="FT8" || m_mode=="FT4")) {
    requestAlternateBandFrequency (10131000);
    ui->pb30->clearFocus();
  }
  if(ui->pb20->hasFocus() && (event->button() & Qt::RightButton) && (m_mode=="FT8" || m_mode=="FT4")) {
    requestAlternateBandFrequency (14090000);
    ui->pb20->clearFocus();
  }
  if(ui->pb17->hasFocus() && (event->button() & Qt::RightButton) && (m_mode=="FT8" || m_mode=="FT4")) {
    requestAlternateBandFrequency (18095000);
    ui->pb17->clearFocus();
  }
  if(ui->pb15->hasFocus() && (event->button() & Qt::RightButton) && (m_mode=="FT8" || m_mode=="FT4")) {
    requestAlternateBandFrequency (21091000);
    ui->pb15->clearFocus();
  }
  if(ui->pb12->hasFocus() && (event->button() & Qt::RightButton) && (m_mode=="FT8" || m_mode=="FT4")) {
    requestAlternateBandFrequency (24911000);
    ui->pb12->clearFocus();
  }
  if(ui->pb10->hasFocus() && (event->button() & Qt::RightButton) && (m_mode=="FT8" || m_mode=="FT4")) {
    requestAlternateBandFrequency (28091000);
    ui->pb10->clearFocus();
  }
  if(ui->pb6->hasFocus() && (event->button() & Qt::RightButton) && m_mode=="FT8") {
    requestAlternateBandFrequency (50323000);
    ui->pb6->clearFocus();
  }
  if(ui->pb2->hasFocus() && (event->button() & Qt::RightButton)) {
    int f;
    if (m_config.region()==2) {
      f = 222174000;
    } else {
      f = 70154000;
      if (m_mode=="MSK144"
          && nominalFrequencyChangeAllowed (FrequencyRequestOrigin::User)) {
        ui->sbTR->setValue (m_msk144_tr6);
        programStart = true;
        QTimer::singleShot (250, this, [=] {programStart = false;});
      }
    }
    if (nominalFrequencyChangeAllowed (FrequencyRequestOrigin::User)) {
      auto const row = m_config.frequencies ()->best_working_frequency (f);
      if (row >= 0) {
        ui->bandComboBox->setCurrentIndex (row);
        on_bandComboBox_activated (row);
      } else {
        requestAlternateBandFrequency (f);
      }
    }
    ui->pb2->clearFocus();
  }
  if(ui->pb70->hasFocus() && (event->button() & Qt::RightButton)) {
    if (nominalFrequencyChangeAllowed (FrequencyRequestOrigin::User)) {
      auto const row = m_config.frequencies ()->best_working_frequency (1296174000);
      if (row >= 0) {
        ui->bandComboBox->setCurrentIndex (row);
        on_bandComboBox_activated (row);
      } else {
        requestAlternateBandFrequency (1296174000);
      }
    }
    ui->pb70->clearFocus();
  }
  if (ui->pbBandHopping->hasFocus() && event->button() & Qt::RightButton) {  // Band Hopping button
    if(ui->pbBandHopping->isChecked()) {
      bandHopping(true);  // Force band hopping to switch to the next selected frequency
    } else {
      // Testing the default audio device
#ifdef WIN32
      QAudioOutput info(QAudioDeviceInfo::defaultOutputDevice());
      QString audioPath = m_config.voice_directory ().absolutePath ();
      QAudioFormat format;
      format.setCodec("audio/pcm");
      format.setSampleRate (48000);
      format.setChannelCount (1);
      format.setSampleSize (16);
      format.setSampleType(QAudioFormat::SignedInt);
      QAudioOutput* audio;
      audio = new QAudioOutput(format, this);
      QFile *effect = new QFile(this);
      effect->setFileName(QString("%1/%2").arg(audioPath, "Testing_long.wav"));
      effect->open(QIODevice::ReadOnly);
      audio->start(effect);
#else
      QSound::play (m_config.voice_directory ().absoluteFilePath ("Testing_long.wav"));  // for Linux and macOS
#endif
    }
    ui->pbBandHopping->clearFocus();
  }
}

void MainWindow::on_dxCallEntry_textChanged (QString const& call)
{
  if (m_qsoCompletion && call != m_qsoCompletion->call) endQsoRepeat (QsoRepeatEnd::Superseded);
  m_q65PileupCopiedLastRxCall.clear();
  if (SpecOp::HOUND==m_specOp && m_config.superFox() && !(m_bDoubleClicked or (m_hisCall0 != ""
       && (call.left(6).contains(m_hisCall0) or call.right(6).contains(m_hisCall0))))
       && !ui->DX_Call_Button->isChecked()) {  // allow Wait & Call
    clearDX();
    return;
  }
  set_dateTimeQSO (-1);  // reset the QSO start time when DXCall changes
  nbm::currentDxCall () = call.trimmed ().toUpper ();   // NBMODES (C2)
  m_hisCall = call;
  if (ui->jttyCallEntry->text () != call) ui->jttyCallEntry->setText (call);
  if (m_mode=="JTTY") {
    m_jttyHisCallSnr = -10;  // stale SNR belonged to the previous DX call
    m_jttyEnterStep = Jtty::EnterStep::Idle;
    ui->jttyReceivedEntry->clear ();
    updateJttySentExchange ();
  }
  if(m_QSYMessageCreatorWidget) m_QSYMessageCreatorWidget->getDxBase(QString(Radio::base_callsign(call)));
  if (!blocked) ui->dxGridEntry->clear();  // conditional because not always useful with highlightDXCall/DXGrid feature
  if (ui->DX_Call_Button->isChecked() && !(m_mode=="FT8" && SpecOp::HOUND==m_specOp)) ui->DX_Call_Button->click ();
  statusChanged();
  statusUpdate ();
  check_button_color();
}

void MainWindow::on_dxCallEntry_editingFinished()
{
  auto const& dxBase = Radio::base_callsign (m_hisCall);
  if(m_QSYMessageCreatorWidget) m_QSYMessageCreatorWidget->getDxBase(QString(dxBase));
}

void MainWindow::on_dxCallEntry_returnPressed ()
{
  on_lookupButton_clicked();
}

void MainWindow::on_dxGridEntry_textChanged (QString const& grid)
{
  if (ui->dxGridEntry->hasAcceptableInput ()) {
    if (grid != m_hisGrid) {
      m_hisGrid = grid;
      statusUpdate ();
      writeStatusFiles ();   // voce 134: YA-ROT gira il rotore appena c'e' il locatore
    }
    qint64 nsec = (QDateTime::currentMSecsSinceEpoch()/1000) % 86400;
    double utch=nsec/3600.0;
    int nAz,nEl,nDmiles,nDkm,nHotAz,nHotABetter;
    azdist_(const_cast <char *> ((m_config.my_grid () + "      ").left (6).toLatin1().constData()),
            const_cast <char *> ((m_hisGrid + "      ").left (6).toLatin1().constData()),&utch,
            &nAz,&nEl,&nDmiles,&nDkm,&nHotAz,&nHotABetter,(FCL)6,(FCL)6);
    QString t;
    int nd=nDkm;
    if(m_config.miles()) nd=nDmiles;
    nbm::hot::Result hot;
    if (nbm::hot::isMsMode (m_mode) && nbmHotForDx (&hot)) {   // IC8TEM 17/12: lettera fissata all'inizio dello sked
      // voce 403: A a sinistra e B a destra (come YA-MS e la riga di decodifica), lato migliore all'inizio dello sked,
      // oppure quello scelto nella finestrella HOT; prima c'erano le lettere di azdist.f90 e solo in MSK144
      t = t.asprintf ("Az: %d   %c: %d   El: %d   %d", nAz, nbm::hot::letter (hot.chosen).toLatin1 (),
                      nbm::hot::azInt (hot.chosenAz), qRound (hot.elDeg), nd);
    } else {
      t = t.asprintf("Az: %d        %d",nAz,nd);
    }
    if(m_config.miles()) t += " mi";
    if(!m_config.miles()) t += " km";
    ui->labAz->setText (t);
  } else {
    if (m_hisGrid.size ()) {
      m_hisGrid.clear ();
      ui->labAz->clear ();
      statusUpdate ();
      writeStatusFiles ();   // voce 134
    }
  }
}


void MainWindow::cease_auto_Tx_after_QSO ()
{
  if (SpecOp::FOX != m_specOp
      && nbm::shown (ui->cbAutoSeq) && ui->cbAutoSeq->isEnabled () && ui->cbAutoSeq->isChecked ())
    {
      // ensure that auto Tx is disabled even if disable Tx
      // on 73 is not checked, unless in Fox mode where it is allowed
      // to be a robot.
      // IC8TEM-Claude (4/12, revisione): fine normale del QSO, non e' uno stop che blocca la Caccia
      QScopedValueRollback<bool> qsoEnd {m_nbmHuntTxBlocked};
      auto_tx_mode (false);
    }
}


void MainWindow::acceptQSO (QDateTime const& QSO_date_off, QString const& call, QString const& grid
                            , Frequency dial_freq, QString const& mode
                            , QString const& rpt_sent, QString const& rpt_received
                            , QString const& tx_power, QString const& comments
                            , QString const& name, QDateTime const& QSO_date_on, QString const& operator_call
                            , QString const& my_call, QString const& my_grid
                            , QString const& exchange_sent, QString const& exchange_rcvd
                            , QString const& propmode, QString const& satellite
                            , QString const& satmode
                            , QString const& freqRx, QByteArray const& ADIF)
{
  // IC8TEM-Claude (4/12, log IK0NHT): il log verboso non diceva mai se un QSO era stato registrato.
  // "automatico" = finestra di log mai mostrata (AutoLog), "no" = l'operatore ha premuto OK.
  LOG_INFO ("LOG QSO " << call.toStdString () << " " << grid.toStdString ()
            << " banda " << m_config.bands ()->find (dial_freq).toStdString ()
            << " frequenza " << QString::number (dial_freq / 1.e6, 'f', 6).toStdString () << " MHz"
            << " modo " << mode.toStdString ()
            << " rapporto inviato " << rpt_sent.toStdString () << " ricevuto " << rpt_received.toStdString ()
            << " automatico " << (m_logDlg->isHidden () ? "si" : "no"));
  // IC8TEM-Claude (11/12, voce 148, revisione): macro MS col tipo «RSQ e numero progressivo»: il numero %N sale
  // qui, a QSO registrato davvero (come AddToLog di MSHV), non alla richiesta di log che l'operatore puo' annullare
  if (nbmFsk441Active () && nbm::fsk441::macroGroupA (m_nbmPing->msMode ()))
    {
      auto mac = nbm::fsk441::loadMacros (m_settings);
      if (mac.kind == nbm::fsk441::MacroContest)
        {
          mac.serial = mac.serial >= 999 ? 1 : mac.serial + 1;
          nbm::fsk441::saveMacros (m_settings, mac);
          LOG_INFO ("Macro MS: QSO registrato, prossimo numero progressivo " << mac.serial);
          QTimer::singleShot (0, this, [this] {if (nbmFsk441Active ()) nbmFsk441GenMsgs ();});
        }
    }
  nbmHuntQsoLogged ();   // Caccia W&P+: conto dei QSO, fase di ascolto
  nbmMaQsoLogged (call); // Multi Answer: il prossimo della coda dopo l'RR73
  nbmCallArmQsoLogged (call);   // voce 90: QSO loggato, aggancio spento
  nbmMissedCqLogged (call, m_config.bands ()->find (dial_freq));   // IC8TEM-Claude (10/12, voce 183): non piu' «perso»
  auto const request = m_openLogQso;
  if (request) request->context->logState = QsoCompletion::LogState::Accepted;
  // IC8TEM-Claude (9/12, V11): ogni QSO nel log (a mano o in automatico) blocca per 10 minuti le registrazioni
  // automatiche dello stesso nominativo, banda e modo (vedi scheduleLogQso)
  nbm::logguard::noteLogged (m_nbmLogGuard, call, m_config.bands ()->find (dial_freq),
                             request ? request->data.mode : mode, QDateTime::currentMSecsSinceEpoch ());
  QString date = QSO_date_on.toString("yyyyMMdd");
  m_lastloggedcall=call; //ft8md
  // IC8TEM-Claude (18/12, voce 496, IC8TEM: «File di riserva e riprova»): con il log bloccato da un altro programma il
  // QSO va nel file di riserva accanto al log (avviso leggero nella barra) e nel log appena si libera
  // (widgets/mainwindow_v496.cpp); il messaggio di prima solo se non si scrive neanche la riserva. Un QSO in riserva
  // e' al sicuro: esce dai Ricercati come uno nel log (revisione)
  auto const nbmAdif = nbmAdifLog (call, grid, m_config.bands()->find(dial_freq), mode, ADIF);
  if (nbmAdif == 2)
    {
      // IC8TEM-Claude (4/12, log IK0NHT): traccia nel log verboso anche l'errore di scrittura
      LOG_WARN ("LOG QSO " << call.toStdString () << ": impossibile scrivere nel registro \""
                << m_logBook.path ().toStdString () << "\"");
      MessageBox::warning_message (this, tr ("Log file error"),
                                   tr ("Cannot write to \"%1\"").arg (m_logBook.path ()));
    }
  else
    {
      // IC8TEM-Claude (4/12, JTDX-2): toglie dai Ricercati nominativo/entità/locatore appena loggati,
      // solo se il QSO è davvero nel log (se la scrittura fallisce resta anche il promemoria)
      nbmWantedQsoLogged (call, grid);
      // IC8TEM-Claude (16/12, voce 452, IC8TEM: «Messaggio nella barra»): col Log automatico il pulsante Log QSO
      // registra senza finestra e senza segni, e IK3BNO l'ha premuto sette volte (D2UY 8 volte nel log). Ora ogni
      // registrazione riuscita, automatica o a mano, lo dice nella barra di stato
      // voce 496: col QSO in riserva resta l'avviso rosso di nbmAdifLog
      if (nbmAdif == 0)
        showStatusMessage (tr ("QSO with %1 logged (%2 %3)").arg (call, m_config.bands ()->find (dial_freq), mode));
      // voce 405: la finestra Log aperta mostra subito il QSO
      // IC8TEM-Claude (16/12, voce 447 A1, IC8TEM: «Sì, tutte e sei»): 4 s dopo e non subito. Il log arriva dopo RR73/73,
      // a fine periodo e vicino all'inizio della TX e delle passate tardive, che partono da timer del thread grafico: con
      // un log grande la rilettura lo teneva occupato proprio li'
      if (m_nbmLogWindow) QTimer::singleShot (4000, m_nbmLogWindow.data (), [w = m_nbmLogWindow] {if (w) w->refreshIfIdle ();});
      // IC8TEM-Claude (16/12, voce 62 / T3): la scheda Segnalazioni DX della banda larga ricontrolla i suoi DX, chi col
      // QSO non e' piu' nuovo (DXCC, banda, modo) esce subito invece di restarci 15 minuti
      if (m_nbmWide) m_nbmWide->reclassifyDx ();
    }

  // #1 FT8 Activity: ogni QSO loggato in FT8/FT4 entra nel tabellone (QSO e moltiplicatori)
  if (mode.startsWith ("FT", Qt::CaseInsensitive)) nbmActivityLogged (grid);

  m_messageClient->qso_logged (QSO_date_off, call, grid, dial_freq, mode, rpt_sent, rpt_received
                               , tx_power, comments, name, QSO_date_on, operator_call, my_call, my_grid
                               , exchange_sent, exchange_rcvd, propmode, satellite, satmode, freqRx);
  m_messageClient->logged_ADIF (ADIF);

  // L7 (1.1.1): invio del QSO a QRZ Logbook e Club Log, se acceso (credenziali nel portachiavi)
  // IC8TEM-Claude (10/12, voce 152, revisione): il nominativo per Club Log si legge a ogni QSO (prima solo all'avvio:
  // dopo un cambio nelle Impostazioni Club Log rifiutava ogni QSO col nominativo vecchio)
  // IC8TEM-Claude (12/12, sottoprofili): il nominativo del QSO registrato; i QSO gia' in coda hanno il loro STATION_CALLSIGN
  // nel record e partono con quello (NbmLogUpload)
  if (m_nbmLogUpload) m_nbmLogUpload->setMyCall (my_call.trimmed ().isEmpty () ? m_config.my_callsign () : my_call);
  if (m_nbmLogUpload) m_nbmLogUpload->submit (QString::fromUtf8 (ADIF));

  // Log to N1MM Logger
  if (m_config.broadcast_to_n1mm () && m_config.valid_n1mm_info ())
    {
      QUdpSocket sock;
      if (-1 == sock.writeDatagram (ADIF + " <eor>"
                                    , QHostAddress {m_config.n1mm_server_name ()}
                                    , m_config.n1mm_server_port ()))
        {
          // IC8TEM-Claude (7/12, voce 30): niente popup a ogni QSO, riga Rete del riquadro Stato
          nbmNetProblem (QStringLiteral ("N1MM"), sock.errorString ());
        }
      else nbmNetOk (QStringLiteral ("N1MM"));
    }

  // Log to Cloudlog API if enabled
  // IC8TEM-Claude (10/12, voce 203, idea da wavelog/WaveLogGate): il QSO passa dalla coda persistente
  // (NbmWavelogQueue): se la rete o il server mancano resta nel file e riparte dopo, senza finestre modali
  if (m_config.cloudlog_enabled())
  {
    if (m_nbmWavelogQueue) m_nbmWavelogQueue->submit (ADIF);
    else m_cloudlog.logQso(ADIF);
  }

  // Log to eqsl.cc
  if (m_config.send_to_eqsl()) Eqsl->upload(m_config.eqsl_username(),m_config.eqsl_passwd(),m_config.eqsl_nickname(),call,mode,QSO_date_on,rpt_sent,m_config.bands ()->find (dial_freq),comments);

  if (request && request->context->defersClear ()
      && !(request->context->phase == QsoCompletion::Phase::TimedOut
           ? repeatContextIsCurrent (request->context) : repeatIsCurrent (request->context)))
    endQsoRepeat (QsoRepeatEnd::ActivityChanged, request->context);
  bool const ownsContact = request && ownsQsoContact (*request);
  if (ownsContact) {
    blocked=true;
    request->context->clearDxPending = m_config.clear_DXcall ();
    request->context->clearGridPending = m_config.clear_DXgrid ();
    applyPendingQsoClear (request->context);
    QTimer::singleShot (50, this, [] {blocked = false;});
    m_dateTimeQSOOn = QDateTime {};
  }
  auto const loggedActivity = request ? request->data.specOp : m_specOp;
  auto const operatingMode = request ? request->data.mode : m_mode;
  bool const sameActivity = loggedActivity == m_specOp && operatingMode == m_mode;
  if (sameActivity && loggedActivity != SpecOp::NONE
      && loggedActivity != SpecOp::FOX && loggedActivity != SpecOp::HOUND) {
    ui->sbSerialNumber->setValue(ui->sbSerialNumber->value() + 1);
  }

  if(m_ActiveStationsWidget!=NULL && sameActivity) {
    if(operatingMode=="Q65") {
      if(m_specOp==SpecOp::Q65_PILEUP) {
        auto const fname = QDir::toNativeSeparators(m_config.writeable_data_dir().absoluteFilePath("tsil.3q")).toLatin1();
        rm_q3list_(const_cast<char *>(fname.constData()),
                    const_cast<char *> (call.toLatin1().constData()), fname.size(), call.size());
        refreshPileupList();
      }
      showQ65QsoCount();
    } else if (loggedActivity==SpecOp::ARRL_DIGI) {
      QString band=m_config.bands()->find(dial_freq);
      activeWorked(call,band);
      int points=m_activeCall[call].points;
      m_score += points;
      ARRL_logged al;
      al.time=QDateTime::currentDateTimeUtc();
      al.band=band;
      al.points=points;
      m_arrl_log.append(al);
      updateRate();
    }
  }

  if (ownsContact) {
    m_xSent.clear ();
    m_xRcvd.clear ();
    if (m_config.set_RXtoTX ()) on_pbT2R_clicked();
  }
}

void MainWindow::updateRate()
{
  int iz=m_arrl_log.size();
  int rate=0;
  int nbc=0;
  double hrDiff;

  for(int i=iz-1; i>=0; i--) {
    hrDiff = m_arrl_log[i].time.msecsTo(QDateTime::currentDateTimeUtc())/3600000.0;
    if(hrDiff > 1.0) break;
    rate += m_arrl_log[i].points;
    if(i<iz-1 and m_arrl_log[i].band != m_arrl_log[i+1].band) nbc += 1;
  }
  m_ActiveStationsWidget->setRate(rate);
  m_ActiveStationsWidget->setScore(m_score);
  m_ActiveStationsWidget->setBandChanges(nbc);
}

void MainWindow::applyModeUiState(ModeUiState state)
{
  QTimer::singleShot (0, this, &MainWindow::nbmListenRefresh);   // voce 410: cosa ha effetto nel modo nuovo
  auto visible = [state] (ModeUiControl control) {
    return std::find(state.begin(), state.end(), control) != state.end();
  };
  auto setLabeledControlVisible = [&visible] (ModeUiControl control, QWidget * widget, QLabel * label) {
    auto const show = visible(control);
    widget->setVisible(show);
    label->setVisible(show);
  };

  // IC8TEM-Claude (8/12, IC8TEM: «tx pari non ne ho più bisogno in qualsiasi versione, perché rendi abilitato a questo
  // servizio il bottone tx 00/30 15/45»): la casella resta (stato, impostazioni, segnali) ma non si vede mai; il periodo
  // si cambia col clic sul riquadro «TX ...» (eventFilter, proprieta' nbmTxToggle)
  ui->txFirstCheckBox->setVisible(false);
  Q_UNUSED (visible (ModeUiControl::TxFirst));
  setLabeledControlVisible(ModeUiControl::TxFrequency, ui->TxFreqSpinBox, m_txFrequencyLabel);
  setLabeledControlVisible(ModeUiControl::RxFrequency, ui->RxFreqSpinBox, m_rxFrequencyLabel);
  setLabeledControlVisible(ModeUiControl::FrequencyTolerance, ui->sbFtol, m_frequencyToleranceLabel);
  updateFrequencyToleranceRowAlignment ();
  setLabeledControlVisible(ModeUiControl::Report, ui->rptSpinBox, m_reportLabel);
  setTrPeriodVisible(visible(ModeUiControl::TrPeriod));

  auto const showCqTxFrequency = visible(ModeUiControl::CqTxFrequency);
  ui->sbCQTxFreq->setVisible(showCqTxFrequency);
  ui->cbCQTx->setVisible(showCqTxFrequency);
  // IC8TEM-Claude (11/12, voce 350, revisione): «Rientro CQ» solo dove c'e' «Tx CQ» (MSK144 e VHF): in FT8/FT4 la riga
  // resta vuota e la finestra non si allarga
  if (m_nbmCqReturnBtn) m_nbmCqReturnBtn->setVisible(showCqTxFrequency);
  nbmCqTxSyncEnabled();   // voce 405: come prima (modo, nominativo composto) e in grigio nei modi MS di MSHV

  ui->cbShMsgs->setVisible(visible(ModeUiControl::ShortMessages));
  ui->cbFast9->setVisible(visible(ModeUiControl::Fast9));
  ui->cbAutoSeq->setVisible(visible(ModeUiControl::AutoSequence));
  ui->cbTx6->setVisible(visible(ModeUiControl::Tx6));
  ui->pbR2T->setVisible(visible(ModeUiControl::CopyRxToTx));
  ui->pbT2R->setVisible(visible(ModeUiControl::CopyTxToRx));
  nbmTxGapUpdateButton ();   // IC8TEM-Claude (10/12, voce 181): pulsante «TX nel buco libero» solo in FT8/FT4
  ui->cbHoldTxFreq->setVisible(visible(ModeUiControl::HoldTxFrequency));
  setLabeledControlVisible(ModeUiControl::Submode, ui->sbSubmode, m_submodeLabel);
  ui->syncSpinBox->setVisible(visible(ModeUiControl::Sync));
  ui->WSPR_controls_widget->setVisible(visible(ModeUiControl::WsprControls));
  ui->ClrAvgButton->setVisible(visible(ModeUiControl::ClearAverage));

  auto const decodeDepthEnabled = visible(ModeUiControl::DecodeDepth);
  ui->actionQuickDecode->setEnabled(decodeDepthEnabled);
  ui->actionMediumDecode->setEnabled(decodeDepthEnabled);
  ui->actionDeepestDecode->setEnabled(decodeDepthEnabled);
  ui->actionInclude_averaging->setVisible(visible(ModeUiControl::IncludeAveraging));
  ui->actionInclude_correlation->setVisible(visible(ModeUiControl::IncludeCorrelation));
  if (!visible(ModeUiControl::EchoGraph) && m_echoGraph->isVisible()) m_echoGraph->hide();
  ui->cbSWL->setVisible(visible(ModeUiControl::Swl));

  auto const showFt8Ap = visible(ModeUiControl::ApFt8);
  ui->actionEnable_AP_FT8->setVisible(showFt8Ap);
  ui->actionHide_AP_info->setVisible(showFt8Ap);
  ui->actionEnable_AP_JT65->setVisible(visible(ModeUiControl::ApJt65));
  ui->actionEnable_AP_DXcall->setVisible(visible(ModeUiControl::ApDxCall));
  ui->respondComboBox->setVisible(visible(ModeUiControl::Respond));
  ui->measure_check_box->setVisible(visible(ModeUiControl::Measure));
  ui->freqcal_range_check_box->setVisible(visible(ModeUiControl::FreqCalRange));
  ui->labDXped->setVisible(visible(ModeUiControl::DxpedLabel));
  ui->cbRxAll->setVisible(visible(ModeUiControl::RxAll));
  ui->cbCQonly->setVisible(visible(ModeUiControl::CqOnly));
  // IC8TEM-Claude (11/12, voce 148): pulsante Macro acceso solo in MSK144 (i modi MS del display di MSHV)
  if (auto * mb = findChild<QPushButton *> (QStringLiteral ("nbmMsMacrosButton"))) mb->setEnabled (m_mode == "MSK144");
  ui->sbTR_FST4W->setVisible(visible(ModeUiControl::Fst4wTrPeriod));

  auto const showLowFrequency = visible(ModeUiControl::LowFrequency);
  auto const showHighFrequency = visible(ModeUiControl::HighFrequency);
  ui->opt_controls_stack->setCurrentIndex(showLowFrequency ? 1 : 0);
  ui->sbF_Low->setVisible(showLowFrequency);
  ui->sbF_High->setVisible(showHighFrequency);
  ui->actionAuto_Clear_Avg->setVisible(visible(ModeUiControl::AutoClearAverage));
  setLabeledControlVisible(ModeUiControl::MaxDrift, ui->sbMaxDrift, m_maxDriftLabel);
  if (visible(ModeUiControl::FoxQueueTab)) ui->tabWidget->setCurrentIndex(fox_queue_tab_index);

  ui->pbBestSP->setVisible(m_mode=="FT4");
  bool b=false;
  if(m_mode=="FT4" or m_mode=="FT8" || "Q65" == m_mode) {
  b=SpecOp::EU_VHF==m_specOp or
    ( SpecOp::RTTY==m_specOp and
      (m_config.RTTY_Exchange()=="DX" or m_config.RTTY_Exchange()=="#") );
  }
  if(m_mode=="MSK144") b=SpecOp::EU_VHF==m_specOp;
  ui->sbEchoAvg->setVisible(m_mode=="Echo");
  ui->sbSerialNumber->setMaximum(SpecOp::EU_VHF==m_specOp ? eu_vhf_type5_serial_max : default_serial_number_max);
  ui->sbSerialNumber->setVisible(b);
  ui->opt_controls_stack->setVisible (b || showLowFrequency || showHighFrequency);
  m_lastCallsign.clear ();     // ensures Tx5 is updated for new modes
  b=m_mode.startsWith("FST4");
  ui->sbNB->setVisible(b);
  genStdMsgs (m_rpt, true);
  configActiveStations();
  updateDecodeAccessibility();
}

QString MainWindow::specOpLabel() const
{
  if (m_mode == "MSK144" && m_specOp != SpecOp::EU_VHF
      && !(m_specOp == SpecOp::NA_VHF && !m_config.NCCC_Sprint ())) return {};
  return SpecOpLabel::label (m_specOp, m_config.NCCC_Sprint (), m_config.superFox ());
}

void MainWindow::initializeFFT(int nsps)
{
  m_nsps = nsps;
  m_FFTSize = m_nsps / 2;
  if (m_tci_audio) Q_EMIT m_config.transceiver_blocksize(m_FFTSize);
  else Q_EMIT FFTSize(m_FFTSize);
}

void MainWindow::initializeFFT(int nsps, int fftSize)
{
  m_nsps = nsps;
  m_FFTSize = fftSize;
  if (m_tci_audio) Q_EMIT m_config.transceiver_blocksize(m_FFTSize);
  else Q_EMIT FFTSize(m_FFTSize);
}

void MainWindow::setTxButtonsEnabled(bool enabled)
{
  ui->txrb2->setEnabled(enabled);
  ui->txrb4->setEnabled(enabled);
  ui->txrb5->setEnabled(enabled);
  ui->txrb6->setEnabled(enabled);
  ui->txb2->setEnabled(enabled);
  ui->txb4->setEnabled(enabled);
  ui->txb5->setEnabled(enabled);
  ui->txb6->setEnabled(enabled);
}

void MainWindow::setDXInfo(QString const& call, QString const& grid)
{
  ui->dxCallEntry->setText(call);
  ui->dxGridEntry->setText(grid);
}

void MainWindow::updateMainWindowAccessibility()
{
  auto const tooltipDescription = [] (QWidget *widget)
    {
      if (widget && widget->accessibleDescription ().isEmpty ()) widget->setAccessibleDescription (widget->toolTip ());
    };

  ui->dxCallEntry->setAccessibleName (tr ("DX call"));
  ui->dxCallEntry->setAccessibleDescription (tr ("Callsign of station to be worked."));
  ui->dxGridEntry->setAccessibleName (tr ("DX grid"));
  ui->dxGridEntry->setAccessibleDescription (tr ("Locator of station to be worked."));
  ui->DX_Call_Button->setAccessibleName (tr ("Wait and Call"));
  ui->DX_Call_Button->setAccessibleDescription (ui->DX_Call_Button->toolTip ());
  ui->lookupButton->setAccessibleName (tr ("Lookup DX call"));
  ui->addButton->setAccessibleName (tr ("Add DX call"));
  ui->ignoreButton->setAccessibleName (tr ("Ignore DX call"));

  ui->respondComboBox->setAccessibleName (tr ("CQ response mode"));
  ui->respondComboBox->setAccessibleDescription (tr ("Selects a station automatically from replies to your pending CQ after Enable Tx is armed in the current receive period, or from CQ messages for Wait & Pounce."));
  ui->TxFreqSpinBox->setAccessibleName (tr ("Transmit audio frequency"));
  ui->RxFreqSpinBox->setAccessibleName (tr ("Receive audio frequency"));
  ui->sbFtol->setAccessibleName (tr ("Frequency tolerance"));
  ui->rptSpinBox->setAccessibleName (tr ("Signal report"));
  ui->sbTR->setAccessibleName (tr ("Transmit and receive period"));
  ui->sbSubmode->setAccessibleName (tr ("Submode"));
  ui->sbMaxDrift->setAccessibleName (tr ("Maximum drift"));
  ui->bandComboBox->setAccessibleName (tr ("Operating band"));
  if (ui->bandComboBox->lineEdit ()) ui->bandComboBox->lineEdit ()->setAccessibleName (tr ("Operating band text"));
  ui->outAttenuation->setAccessibleName (tr ("Transmit power attenuation"));
  ui->outAttenuation->setAccessibleDescription (tr ("Adjust transmit drive attenuation."));
  ui->cbMenus->setAccessibleName (tr ("Menus"));
  ui->cbMenus->setAccessibleDescription (tr ("Show or hide the menu bar."));
  ui->readFreq->setAccessibleName (tr ("Rig control status"));
  ui->labDialFreq->setAccessibleName (tr ("USB dial frequency"));
  ui->houndButton->setAccessibleName (tr ("Hound mode"));
  ui->houndButton->setAccessibleDescription (tr ("Toggle FT8 hound mode. Right-click to toggle SuperFox mode."));

  auto const message_selector_name = tr ("Message panel selector");
  auto const message_selector_description = tr ("Switches between standard messages, Fox queue, and band hopping pages. Press 1, 2, or 3 while focused to select a page.");
  ui->tabWidget->setAccessibleName (message_selector_name);
  ui->tabWidget->setAccessibleDescription (message_selector_description);
  if (ui->tabWidget->tabBar ())
    {
      auto *tab_bar = ui->tabWidget->tabBar ();
      tab_bar->setAccessibleName (message_selector_name);
      tab_bar->setAccessibleDescription (message_selector_description);
      tab_bar->setFocusPolicy (Qt::StrongFocus);
    }
  ui->tabWidget->setTabToolTip (0, tr ("Standard messages"));
  ui->tabWidget->setTabToolTip (1, tr ("Fox queue"));
  ui->tabWidget->setTabToolTip (2, tr ("Band hopping"));
  ui->tabWidget->widget (0)->setAccessibleName (tr ("Standard messages page"));
  ui->tabWidget->widget (1)->setAccessibleName (tr ("Fox queue page"));
  ui->tabWidget->widget (2)->setAccessibleName (tr ("Band hopping page"));
  ui->houndQueueTextBrowser->setAccessibleName (tr ("Hound queue"));
  ui->houndQueueTextBrowser->setAccessibleDescription (tr ("Queued Hound callers available for Fox transmissions."));
  ui->foxTxListTextBrowser->setAccessibleName (tr ("Fox transmissions in progress"));
  ui->foxTxListTextBrowser->setAccessibleDescription (tr ("Hound callers currently in progress for Fox transmissions."));
  ui->comboBoxHoundSort->setAccessibleName (tr ("Hound queue sort order"));
  ui->sbNlist->setAccessibleName (tr ("Hound queue list size"));
  ui->sbNslots->setAccessibleName (tr ("Fox transmission slots"));
  ui->comboBoxCQ->setAccessibleName (tr ("Fox CQ message"));
  ui->pbFoxReset->setAccessibleName (tr ("Reset Fox queues"));
  ui->pbFreeText->setAccessibleName (tr ("Fox free text"));
  ui->cbSendMsg->setAccessibleName (tr ("Send Fox free text"));
  ui->pbBandHopping->setAccessibleName (tr ("Band hopping"));
  ui->cbQRG1->setAccessibleName (tr ("Enable FT8 QRG 1"));
  ui->cbQRG2->setAccessibleName (tr ("Enable FT8 QRG 2"));
  ui->cbQRG3->setAccessibleName (tr ("Enable FT8 QRG 3"));
  ui->cbQRG4->setAccessibleName (tr ("Enable FT8 QRG 4"));
  ui->cbQRG5->setAccessibleName (tr ("Enable FT8 QRG 5"));
  ui->cbQRG6->setAccessibleName (tr ("Enable FT8 QRG 6"));
  ui->cbQRG7->setAccessibleName (tr ("Enable FT8 QRG 7"));
  ui->cbQRG8->setAccessibleName (tr ("Enable FT8 QRG 8"));
  ui->sbQRG1->setAccessibleName (tr ("FT8 QRG 1 frequency"));
  ui->sbQRG2->setAccessibleName (tr ("FT8 QRG 2 frequency"));
  ui->sbQRG3->setAccessibleName (tr ("FT8 QRG 3 frequency"));
  ui->sbQRG4->setAccessibleName (tr ("FT8 QRG 4 frequency"));
  ui->sbQRG5->setAccessibleName (tr ("FT8 QRG 5 frequency"));
  ui->sbQRG6->setAccessibleName (tr ("FT8 QRG 6 frequency"));
  ui->sbQRG7->setAccessibleName (tr ("FT8 QRG 7 frequency"));
  ui->sbQRG8->setAccessibleName (tr ("FT8 QRG 8 frequency"));

  ui->tx1->setAccessibleName (tr ("Tx1 message"));
  ui->tx2->setAccessibleName (tr ("Tx2 message"));
  ui->tx3->setAccessibleName (tr ("Tx3 message"));
  ui->tx4->setAccessibleName (tr ("Tx4 message"));
  ui->tx5->setAccessibleName (tr ("Tx5 message macro"));
  ui->tx6->setAccessibleName (tr ("Tx6 message"));
  if (ui->tx5->lineEdit ()) ui->tx5->lineEdit ()->setAccessibleName (tr ("Tx5 message macro text"));

  ui->txrb1->setAccessibleName (tr ("Select Tx1 for next transmission"));
  ui->txrb2->setAccessibleName (tr ("Select Tx2 for next transmission"));
  ui->txrb3->setAccessibleName (tr ("Select Tx3 for next transmission"));
  ui->txrb4->setAccessibleName (tr ("Select Tx4 for next transmission"));
  ui->txrb5->setAccessibleName (tr ("Select Tx5 for next transmission"));
  ui->txrb6->setAccessibleName (tr ("Select Tx6 for next transmission"));
  ui->txb1->setAccessibleName (tr ("Transmit Tx1 now"));
  ui->txb2->setAccessibleName (tr ("Transmit Tx2 now"));
  ui->txb3->setAccessibleName (tr ("Transmit Tx3 now"));
  ui->txb4->setAccessibleName (tr ("Transmit Tx4 now"));
  ui->txb5->setAccessibleName (tr ("Transmit Tx5 now"));
  ui->txb6->setAccessibleName (tr ("Transmit Tx6 now"));

  std::array<QWidget *, 26> const tooltip_widgets {{
    ui->tx1, ui->tx2, ui->tx3, ui->tx4, ui->tx5, ui->tx6,
    ui->txrb1, ui->txrb2, ui->txrb3, ui->txrb4, ui->txrb5, ui->txrb6,
    ui->txb1, ui->txb2, ui->txb3, ui->txb4, ui->txb5, ui->txb6,
    ui->comboBoxHoundSort, ui->sbNlist, ui->sbNslots, ui->comboBoxCQ,
    ui->pbFoxReset, ui->pbFreeText, ui->cbSendMsg, ui->pbBandHopping
  }};
  for (auto *widget : tooltip_widgets)
    {
      tooltipDescription (widget);
    }

}

void MainWindow::registerMainWindowFocusControls()
{
  ui->tabWidget->setFocusProxy (ui->tabWidget->tabBar ());
  QList<QWidget *> const tab_controls {
    ui->decodedTextBrowser, ui->decodedTextBrowser2, ui->cbCQonly, ui->cbBypass,
    ui->logQSOButton, ui->stopButton, ui->monitorButton, ui->EraseButton,
    ui->ClrAvgButton, ui->DecodeButton, ui->autoButton, ui->stopTxButton,
    ui->tuneButton, ui->cbMenus, ui->sbNB, ui->bandComboBox,
    ui->pb160, ui->pb80, ui->pb60, ui->pb40, ui->pb30, ui->pb20,
    ui->pb17, ui->pb15, ui->pb12, ui->pb10, ui->pb8, ui->pb6,
    ui->pb4, ui->pb2, ui->pb70, ui->pb50, ui->pb144, ui->pb220,
    ui->pb432, ui->pb902, ui->pb23, ui->pb13, ui->pb9, ui->pb5G,
    ui->pbQO100, ui->pb10G, ui->pb24G, ui->labDialFreq, ui->readFreq,
    ui->houndButton, ui->ft8Button, ui->ft4Button, ui->msk144Button,
    ui->q65Button, ui->jt65Button, ui->dxCallEntry, ui->dxGridEntry,
    ui->DX_Call_Button, ui->lookupButton, ui->addButton, ui->ignoreButton,
    ui->txFirstCheckBox, ui->cbHoldTxFreq, ui->TxFreqSpinBox, ui->sbSubmode,
    ui->pbR2T, ui->sbFtol, ui->pbT2R, ui->sbMaxDrift,
    ui->RxFreqSpinBox, ui->rptSpinBox, ui->sbSerialNumber,
    ui->sbF_Low, ui->sbF_High, ui->sbTR, ui->syncSpinBox,
    ui->sbCQTxFreq, ui->cbCQTx, ui->cbRxAll,
    ui->cbShMsgs, ui->cbFast9, ui->cbAutoSeq, ui->respondComboBox,
    ui->cbTx6, ui->cbSWL, ui->pbBestSP, ui->measure_check_box,
    ui->freqcal_range_check_box,
    ui->tabWidget->tabBar (),
    ui->genStdMsgsPushButton,
    ui->txb1, ui->txb2, ui->txb3, ui->txb4, ui->txb5, ui->txb6,
    ui->tx1, ui->tx2, ui->tx3, ui->tx4, ui->tx5, ui->tx6,
    ui->houndQueueTextBrowser, ui->foxTxListTextBrowser, ui->comboBoxHoundSort,
    ui->sbNlist, ui->sbNslots, ui->comboBoxCQ, ui->cbWorkDupes, ui->cbMoreCQs,
    ui->pbFoxReset, ui->pbFreeText, ui->cbSendMsg,
    ui->cb160m, ui->cb80m, ui->cb40m, ui->cb30m, ui->cb20m, ui->cb17m,
    ui->cb15m, ui->cb12m, ui->cb10m, ui->cb6m, ui->cb4m, ui->cb2m, ui->cb70cm,
    ui->cb80mFT4, ui->cb40mFT4, ui->cb30mFT4, ui->cb20mFT4, ui->cb17mFT4,
    ui->cb15mFT4, ui->cb12mFT4, ui->cb10mFT4, ui->cb2mMSK,
    ui->cbQRG1, ui->sbQRG1, ui->cbQRG2, ui->sbQRG2, ui->cbQRG3, ui->sbQRG3,
    ui->cbQRG4, ui->sbQRG4, ui->cbQRG5, ui->sbQRG5, ui->cbQRG6, ui->sbQRG6,
    ui->cbQRG7, ui->sbQRG7, ui->cbQRG8, ui->sbQRG8, ui->pbBandHopping,
    ui->WSPRfreqSpinBox, ui->sbFST4W_RxFreq, ui->sbFST4W_FTol,
    ui->RoundRobin, ui->sbTxPercent, ui->sbTR_FST4W,
    ui->band_hopping_group_box, ui->band_hopping_schedule_push_button,
    ui->cbUploadWSPR_Spots, ui->WSPR_prefer_type_1_check_box, ui->cbNoOwnCall,
    ui->pbTxNext, ui->TxPowerComboBox, ui->outAttenuation
  };

  for (auto *widget : tab_controls)
    {
      if (!widget) continue;
      widget->setFocusPolicy (Qt::StrongFocus);
    }

  for (auto *widget : focusIndicatorWidgets ())
    {
      widget->installEventFilter (this);
    }

  // A disabled widget never gets its mouse-press event propagated to any
  // ancestor's mousePressEvent() -- Qt swallows it at the widget itself, so
  // this can only be caught by a filter installed directly on the checkbox.
  ui->txFirstCheckBox->installEventFilter (this);

  for (auto *button : txNextButtons ())
    {
      connect (button, &QRadioButton::toggled, this, [this] (bool checked) {
        if (checked) updateTxNextFocusPolicies ();
      });
    }
  updateTxNextFocusPolicies ();
}

bool MainWindow::switchMainWindowTab(QKeyEvent const *key_event)
{
  auto *focus_widget = QApplication::focusWidget ();
  if (focus_widget != ui->tabWidget && focus_widget != ui->tabWidget->tabBar ())
    {
      return false;
    }

  auto const modifiers = key_event->modifiers ()
    & (Qt::ShiftModifier | Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier);
  if (modifiers != Qt::NoModifier) return false;

  int next_index = ui->tabWidget->currentIndex ();
  switch (key_event->key ())
    {
    case Qt::Key_1: next_index = 0; break;
    case Qt::Key_2: next_index = 1; break;
    case Qt::Key_3: next_index = 2; break;
    case Qt::Key_Left:
    case Qt::Key_Up:
      next_index = (next_index + ui->tabWidget->count () - 1) % ui->tabWidget->count ();
      break;
    case Qt::Key_Right:
    case Qt::Key_Down:
      next_index = (next_index + 1) % ui->tabWidget->count ();
      break;
    default:
      return false;
    }

  ui->tabWidget->setCurrentIndex (next_index);
  auto *tab_bar = ui->tabWidget->tabBar ();
  QTimer::singleShot (0, tab_bar, [tab_bar] {
    tab_bar->setFocus (Qt::OtherFocusReason);
  });
  return true;
}

std::array<QRadioButton *, 6> MainWindow::txNextButtons() const
{
  return {{qobject_cast<QRadioButton *> (m_tx_message_button_group->button (1)),
           qobject_cast<QRadioButton *> (m_tx_message_button_group->button (2)),
           qobject_cast<QRadioButton *> (m_tx_message_button_group->button (3)),
           qobject_cast<QRadioButton *> (m_tx_message_button_group->button (4)),
           qobject_cast<QRadioButton *> (m_tx_message_button_group->button (5)),
           qobject_cast<QRadioButton *> (m_tx_message_button_group->button (6))}};
}

std::array<QWidget *, 13> MainWindow::focusIndicatorWidgets() const
{
  auto const buttons = txNextButtons ();
  return {{ui->tabWidget->tabBar (),
           buttons[0], buttons[1], buttons[2], buttons[3], buttons[4], buttons[5],
           ui->txb1, ui->txb2, ui->txb3, ui->txb4, ui->txb5, ui->txb6}};
}

void MainWindow::showMainWindowFocusIndicator(QWidget *widget)
{
  if (widget == ui->tabWidget->tabBar ())
    {
      m_message_selector_focus_frame->setGeometry (widget->rect ());
      m_message_selector_focus_frame->raise ();
      m_message_selector_focus_frame->show ();
      return;
    }

  m_main_window_focus_frame->setWidget (widget);
  m_main_window_focus_frame->raise ();
  m_main_window_focus_frame->show ();
}

void MainWindow::hideMainWindowFocusIndicators()
{
  m_message_selector_focus_frame->hide ();
  m_main_window_focus_frame->hide ();
  m_main_window_focus_frame->setWidget (nullptr);
}

void MainWindow::updateTxNextFocusPolicies()
{
  auto const buttons = txNextButtons ();
  QRadioButton *tab_button = nullptr;
  for (auto *button : buttons)
    {
      if (button->isChecked () && button->isEnabled () && !button->isHidden ())
        {
          tab_button = button;
          break;
        }
    }
  if (!tab_button)
    {
      for (auto *button : buttons)
        {
          if (button->isEnabled () && !button->isHidden ())
            {
              tab_button = button;
              break;
            }
        }
    }

  for (auto *button : buttons)
    {
      button->setFocusPolicy (button == tab_button ? Qt::StrongFocus : Qt::ClickFocus);
    }
}

void MainWindow::updateTxFirstEnabledState()
{
  ui->txFirstCheckBox->setEnabled (m_tx_first_user_enabled && m_tx_first_mode_enabled);
}

void MainWindow::setTxFirstModeEnabled(bool enabled)
{
  m_tx_first_mode_enabled = enabled;
  updateTxFirstEnabledState ();
}

bool MainWindow::switchTxNextMessage(QKeyEvent const *key_event)
{
  auto const buttons = txNextButtons ();
  auto *focus_button = qobject_cast<QRadioButton *> (QApplication::focusWidget ());
  auto const current = std::find (buttons.cbegin (), buttons.cend (), focus_button);
  if (current == buttons.cend ()) return false;
  auto const current_index = static_cast<int> (std::distance (buttons.cbegin (), current));

  auto const modifiers = key_event->modifiers ()
    & (Qt::ShiftModifier | Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier);
  if (modifiers != Qt::NoModifier) return false;

  int direction = 0;
  switch (key_event->key ())
    {
    case Qt::Key_Left:
    case Qt::Key_Up: direction = -1; break;
    case Qt::Key_Right:
    case Qt::Key_Down: direction = 1; break;
    default: return false;
    }

  auto const button_count = static_cast<int> (buttons.size ());
  for (int offset = 1; offset < button_count; ++offset)
    {
      auto const next_index = (current_index + direction * offset + button_count) % button_count;
      auto *button = buttons[next_index];
      if (button->isEnabledTo (this) && button->isVisibleTo (this))
        {
          button->click ();
          button->setFocus (direction < 0 ? Qt::BacktabFocusReason : Qt::TabFocusReason);
          return true;
        }
    }
  return false;
}

void MainWindow::updateDecodeAccessibility()
{
  auto const updatePane = [] (QLabel *titleLabel, QLabel *headingsLabel, DisplayText *pane)
    {
      auto const title = titleLabel->text();
      auto const headings = decodeHeadingText(headingsLabel->text());

      titleLabel->setAccessibleName(QString {"%1 decode pane title"}.arg (title));
      titleLabel->setAccessibleDescription(QString {"Title for the %1 decoded messages pane."}.arg (title));

      headingsLabel->setAccessibleName(QString {"%1 decoded messages headings"}.arg (title));
      headingsLabel->setAccessibleDescription(decodeLineDescription(headings));

      pane->setAccessibleName(QString {"%1 decoded messages"}.arg (title));
      pane->setAccessibleDescription(QString {"Decoded messages in the %1 pane. %2"}
                                     .arg (title)
                                     .arg (decodeLineDescription(headings)));
    };

  updatePane (ui->lh_decodes_title_label, ui->lh_decodes_headings_label, ui->decodedTextBrowser);
  updatePane (ui->rh_decodes_title_label, ui->rh_decodes_headings_label, ui->decodedTextBrowser2);
}

void MainWindow::setDecodeTitles(QString const& lh, QString const& rh)
{
  ui->lh_decodes_title_label->setText(lh);
  ui->rh_decodes_title_label->setText(rh);
}

void MainWindow::setDecodeHeadings(QString const& lh, QString const& rh)
{
  ui->lh_decodes_headings_label->setText(lh);
  ui->rh_decodes_headings_label->setText(rh);
}

void MainWindow::switch_mode (Mode mode)
{
  clear_generated_message_error ();
  if (m_mode != "Q65" || mode != Modes::Q65) {
    m_q65PileupCopiedLastRxCall.clear();
    m_q65PileupCopiedCallers.clear();
  }
  updateJttyReceivePolicy(m_mode == "JTTY");
  if (m_mode != "Q65" && m_specOp==SpecOp::Q65_PILEUP) {
      m_config.setSpecial_None();
      m_specOp=m_config.special_op_id();
      ui->tx1->setEnabled(elide_tx1_not_allowed () || m_tx1_enabled_preference);
      ui->txb1->setEnabled(true);
   }
  m_fastGraph->setMode(m_mode);
  m_config.frequencies ()->filter (m_config.region (), mode, true); // filter on current time
  ui->rptSpinBox->setSingleStep(1);
  ui->rptSpinBox->setMinimum(-50);
  ui->rptSpinBox->setMaximum(49);
  ui->sbFtol->values ({1, 2, 5, 10, 20, 50, 100, 150, 200, 250, 300, 350, 400, 450, 500, 600, 700, 800, 900, 1000});
  ui->sbFST4W_FTol->values({1, 2, 5, 10, 20, 50, 100});
  if(m_mode=="MSK144") {
    ui->RxFreqSpinBox->setMinimum(1400);
    ui->RxFreqSpinBox->setMaximum(1600);
    ui->RxFreqSpinBox->setSingleStep(25);
  } else {
    ui->RxFreqSpinBox->setMinimum(200);     // UR 200->100
    ui->RxFreqSpinBox->setMaximum(5000);
    ui->RxFreqSpinBox->setSingleStep(1);
  }
  bool b=m_mode=="FreqCal";
  ui->tabWidget->setVisible(!b);
  if(b) {
    ui->DX_controls_widget->setVisible(false);
    ui->rh_decodes_widget->setVisible (false);     // UR disable for AL + widescreen versions
    ui->lh_decodes_title_label->setVisible(false);
  }
  QTimer::singleShot (500, this, [=] {
    if (!(m_mode=="Echo" or ((m_mode=="Q65" or m_mode=="JT65") && m_config.decode_at_52s()))
        && ui->actionAstronomical_data->isChecked () && m_config.auto_astro()) ui->actionAstronomical_data->setChecked (false);
  });
  updateDecodeControls ();
}

void MainWindow::WSPR_config(bool b)
{
  // Hound mode skips switch_mode() to preserve the operating frequency.
  bool const jtty = m_mode == "JTTY";
  progressBar.setVisible(!jtty);
  ui->cbLowerCase->setVisible(jtty);
  updateJttyQsoFieldsVisibility();
  if (jtty) updateJttySentExchange();
  if (ui->Tx_Message->font () != jttyDisplayFont ()) setDecodedTextFont (jttyDisplayFont ());
  ui->autoButton->setEnabled(!jtty);
  ui->autoButton->setVisible(!jtty);
  ui->rh_decodes_widget->setVisible(!b);     // UR disable for AL + widescreen version
  ui->controls_stack_widget->setCurrentIndex (b && m_mode != "Echo" ? 2 : 0);
  if(m_mode=="Echo") ui->controls_stack_widget->setCurrentIndex(3);
  if(m_mode=="JTTY") ui->controls_stack_widget->setCurrentIndex(1);
  ui->QSO_controls_widget->setVisible (!b);
  ui->DX_controls_widget->setVisible (!b or (m_mode=="Echo"));
  ui->lh_decodes_title_label->setVisible(!b and ui->cbMenus->isChecked());
  ui->logQSOButton->setVisible(!b);
  updateDecodeControls ();
  bool bFST4W=(m_mode=="FST4W");
  ui->sbTxPercent->setEnabled(!bFST4W
                              or configuredRoundRobinPolicy ().kind == BeaconTx::RoundRobinPolicy::Kind::Random);
  ui->band_hopping_group_box->setVisible(true);
  ui->RoundRobin->setVisible(bFST4W);
  ui->sbFST4W_RxFreq->setVisible(bFST4W);
  ui->sbFST4W_FTol->setVisible(bFST4W);
  ui->RoundRobin->lineEdit()->setAlignment(Qt::AlignCenter);
  if(b and m_mode!="Echo" and m_mode!="FST4W") {
    QString t="UTC    dB   DT     Freq     Drift  Call          Grid    dBm    ";
    if(m_config.miles()) t += " mi";
    if(!m_config.miles()) t += " km";
    ui->lh_decodes_headings_label->setText(t);
    if (m_config.is_transceiver_online ()) {
      m_config.transceiver_tx_frequency (
        0, RigFrequencyChangePolicy::ChangeKind::TxPathCorrection); // turn off split
    }
    m_bSimplex = true;
  } else
    {
      m_bSimplex = false;
    }
  enable_DXCC_entity (m_config.DXCC ());  // sets text window proportions and (re)inits the logbook
}

void MainWindow::fast_config(bool b)
{
  m_bFastMode=b;
  ui->TxFreqSpinBox->setEnabled(!b);
  setTrPeriodVisible(b);
  if(b and (m_bFast9 or m_mode=="MSK144")) {
    m_wideGraph->hide();
    nbmShowMsDisplaySoon ();   // #11: display MS al posto della FastGraph
  } else {
    m_wideGraph->showNormal();
    m_fastGraph->hide();
  }
}

void MainWindow::setTrPeriodVisible(bool visible)
{
  ui->sbTR->setVisible(visible);
  m_trPeriodLabel->setVisible(visible);
}

void MainWindow::on_TxFreqSpinBox_valueChanged(int n)
{
  ui->TxFreqSpinBox_2->setValue(n);
  if (m_config.superFox() && m_specOp==SpecOp::FOX && n!=750) {
    ui->TxFreqSpinBox->setValue(750);
    m_wideGraph->setTxFreq(750);
    return;
  }
  m_config.transceiver_tune (false);  // reset rig tuning
  m_wideGraph->setTxFreq(n);
//  if (ui->cbHoldTxFreq->isChecked ()) ui->RxFreqSpinBox->setValue(n);
  if(m_mode!="MSK144") {
    setXIT (n);
  }

  if(m_mode=="Q65") {
    if(((m_nSubMode==5 && m_TRperiod==120.0) || (m_nSubMode==4 && m_TRperiod==60.0) || (m_nSubMode==3 && m_TRperiod==30.0) ||
       (m_nSubMode==2 && m_TRperiod==15.0)) && abs(ui->TxFreqSpinBox->value() - 700) > 15) {
      ui->TxFreqSpinBox->setStyleSheet("QSpinBox{background-color:red; color:white}");
    } else {
      ui->TxFreqSpinBox->setStyleSheet("");
    }
  }
  if (m_mode != "MSK144" && m_mode != "FST4W" && m_mode != "WSPR" && m_mode != "Echo" && m_mode != "FreqCal"
      && m_specOp!=SpecOp::FOX) {
      QTimer::singleShot (200, this, [=] {m_settings->setValue("TxFreq_old",ui->TxFreqSpinBox->value());});
  }
  if(m_specOp==SpecOp::FOX && !m_config.superFox()) QTimer::singleShot (50, this, [=] {m_TxFreqFox=n;});

  statusUpdate ();
}

void MainWindow::on_RxFreqSpinBox_valueChanged(int n)
{
  ui->RxFreqSpinBox_2->setValue(n);
  if (m_config.superFox() && m_specOp==SpecOp::HOUND) {
    if (ui->RxFreqSpinBox->value() < 200) {
      ui->RxFreqSpinBox->setValue(200);
      return;
    }
    if (ui->RxFreqSpinBox->value() > 1400) {
      ui->RxFreqSpinBox->setValue(1400);
      return;
    }
  }
  m_wideGraph->setRxFreq(n);
  if (m_mode == "FreqCal" && !m_modeSetupActive) {
    if (m_frequency_list_fcal_iter != m_config.frequencies ()->end ())
      {
        auto const dial = OperatingBand::calibrationDial (m_frequency_list_fcal_iter->frequency_, n);
        bool const out_of_range = !dial || m_config.rig_cannot_tune (*dial);
        if (dial && out_of_range)
          statusBar ()->showMessage (
            tr ("Rx %1 Hz would put the dial at %2 MHz, outside the radio's range; Rx was not changed (check Ignore range to allow it).")
            .arg (n).arg (*dial / 1.e6, 0, 'f', 6), 10000);
        if (out_of_range
            || !requestNominalFrequencyChange (*dial, FrequencyRequestOrigin::User))
          {
            auto const reference = m_frequency_list_fcal_iter->frequency_;
            auto const dial_now = m_operatingFrequency.rx ();
            if (dial_now && reference > dial_now)
              {
                auto const accepted_rx_frequency = static_cast<int> (reference - dial_now);
                QSignalBlocker const rx_blocker {ui->RxFreqSpinBox};
                QSignalBlocker const rx_copy_blocker {ui->RxFreqSpinBox_2};
                ui->RxFreqSpinBox->setValue (accepted_rx_frequency);
                ui->RxFreqSpinBox_2->setValue (accepted_rx_frequency);
                m_wideGraph->setRxFreq (accepted_rx_frequency);
              }
          }
      }
  }
  if (m_mode != "MSK144" && m_mode != "FST4W" && m_mode != "WSPR" && m_mode != "Echo" && m_mode != "FreqCal"
      && !(SpecOp::HOUND == m_specOp && m_config.superFox())) {
      QTimer::singleShot (200, this, [=] {m_settings->setValue("RxFreq_old",ui->RxFreqSpinBox->value());});
  }
  statusUpdate ();
}

void MainWindow::on_sbF_Low_valueChanged(int n)
{
  m_wideGraph->setFST4_FreqRange(n,ui->sbF_High->value());
  chk_FST4_freq_range();
}

void MainWindow::on_sbF_High_valueChanged(int n)
{
  m_wideGraph->setFST4_FreqRange(ui->sbF_Low->value(),n);
  chk_FST4_freq_range();
}

void MainWindow::chk_FST4_freq_range()
{
  if(!m_bOK_to_chk) return;
  if(ui->sbF_Low->value() < m_wideGraph->nStartFreq()) ui->sbF_Low->setValue(m_wideGraph->nStartFreq());
  if(ui->sbF_High->value() > m_wideGraph->Fmax()) {
    int n=m_wideGraph->Fmax()/100;
    ui->sbF_High->setValue(100*n);
  }
  int maxDiff=2000;
  if(m_TRperiod==120) maxDiff=1000;
  if(m_TRperiod==300) maxDiff=400;
  if(m_TRperiod>=900) maxDiff=200;
  int diff=ui->sbF_High->value() - ui->sbF_Low->value();

  if(diff<100 or diff>maxDiff) {
    ui->sbF_Low->setStyleSheet("QSpinBox { color: white; background-color: red; }");
    ui->sbF_High->setStyleSheet("QSpinBox { color: white; background-color: red; }");
  } else {
    ui->sbF_Low->setStyleSheet("");
    ui->sbF_High->setStyleSheet("");
  }
}

//ft8md
void MainWindow::on_actionDecFT8cycles1_triggered() { m_nFT8Cycles=1; ui->actionDecFT8cycles1->setChecked(true); }
void MainWindow::on_actionDecFT8cycles2_triggered() { m_nFT8Cycles=2; ui->actionDecFT8cycles2->setChecked(true); }
void MainWindow::on_actionDecFT8cycles3_triggered() { m_nFT8Cycles=3; ui->actionDecFT8cycles3->setChecked(true); }

void MainWindow::on_actionRXfLow_triggered() { m_nFT8RXfSens=1; ui->actionRXfLow->setChecked(true); }
void MainWindow::on_actionRXfMedium_triggered() { m_nFT8RXfSens=2; ui->actionRXfMedium->setChecked(true); }
void MainWindow::on_actionRXfHigh_triggered() { m_nFT8RXfSens=3; ui->actionRXfHigh->setChecked(true); }

void MainWindow::on_actionMTAuto_triggered() { m_ft8threads=0; }
void MainWindow::on_actionMT1_triggered() { m_ft8threads=1; }
void MainWindow::on_actionMT2_triggered() { m_ft8threads=2; }
void MainWindow::on_actionMT3_triggered() { m_ft8threads=3; }
void MainWindow::on_actionMT4_triggered() { m_ft8threads=4; }
void MainWindow::on_actionMT5_triggered() { m_ft8threads=5; }
void MainWindow::on_actionMT6_triggered() { m_ft8threads=6; }
void MainWindow::on_actionMT7_triggered() { m_ft8threads=7; }
void MainWindow::on_actionMT8_triggered() { m_ft8threads=8; }
void MainWindow::on_actionMT9_triggered() { m_ft8threads=9; }
void MainWindow::on_actionMT10_triggered() { m_ft8threads=10; }
void MainWindow::on_actionMT11_triggered() { m_ft8threads=11; }
void MainWindow::on_actionMT12_triggered() { m_ft8threads=12; }

void MainWindow::on_actionFT8SensMin_toggled(bool checked) { if(checked) m_ft8Sensitivity=1; }
void MainWindow::on_actionlowFT8thresholds_toggled(bool checked) { if(checked) m_ft8Sensitivity=2; }
void MainWindow::on_actionFT8subpass_toggled(bool checked) { if(checked) m_ft8Sensitivity=3; }
void MainWindow::on_actionStartTwoStage_toggled(bool checked) { if(checked) m_ft8DecoderStart=0; }
void MainWindow::on_actionStartThreeStage_toggled(bool checked) { if(checked) m_ft8DecoderStart=1; }
void MainWindow::on_actionStartEarly_toggled(bool checked) { if(checked) m_ft8DecoderStart=2; }
void MainWindow::on_actionStartNormal_toggled(bool checked) { if(checked) m_ft8DecoderStart=3; }
void MainWindow::on_actionStartLate_toggled(bool checked) { if(checked) m_ft8DecoderStart=4; }
void MainWindow::on_actionFT8WidebandDXCallSearch_toggled(bool checked) { m_FT8WideDxCallSearch=checked; }
void MainWindow::on_actionUse_multithreaded_FT8_decoder_triggered(bool checked)
{
  m_multithreadFT8 = checked;
  dec_data.params.lmultift8 = m_multithreadFT8;
//  qDebug() << "m_multithreadFT8 is" << m_multithreadFT8;
//  qDebug() << "dec_data.params.lmultift8 is" << dec_data.params.lmultift8;
  if (checked && !(m_specOp==SpecOp::HOUND && m_config.superFox())) {
    if (m_ft8DecoderStart==0) m_hsymStop=49;
    else if (m_ft8DecoderStart==1) {
      m_hsymStop=50;
      m_earlyDecode2=46;
    }
    else if (m_ft8DecoderStart==2) m_hsymStop=48;
    else if (m_ft8DecoderStart==3) m_hsymStop=49;
    else if (m_ft8DecoderStart==4) m_hsymStop=50;
  } else {
    m_hsymStop=50;
    m_earlyDecode2=47;
  }
}
//ft8md

void MainWindow::on_actionQuickDecode_toggled (bool checked)
{
  m_ndepth ^= (-checked ^ m_ndepth) & 0x00000001;
}

void MainWindow::on_actionMediumDecode_toggled (bool checked)
{
  m_ndepth ^= (-checked ^ m_ndepth) & 0x00000002;
}

void MainWindow::on_actionDeepestDecode_toggled (bool checked)
{
  m_ndepth ^= (-checked ^ m_ndepth) & 0x00000003;
}

void MainWindow::on_actionInclude_averaging_toggled (bool checked)
{
  m_ndepth ^= (-checked ^ m_ndepth) & 0x00000010;
  statusChanged();
}

void MainWindow::on_actionInclude_correlation_toggled (bool checked)
{
  m_ndepth ^= (-checked ^ m_ndepth) & 0x00000020;
}

void MainWindow::on_actionEnable_AP_DXcall_toggled (bool checked)
{
  m_ndepth ^= (-checked ^ m_ndepth) & 0x00000040;
}

void MainWindow::on_actionAuto_Clear_Avg_toggled (bool checked)
{
  m_ndepth ^= (-checked ^ m_ndepth) & 0x00000080;
}

void MainWindow::on_actionErase_ALL_TXT_triggered()          //Erase ALL.TXT
{
  int ret = MessageBox::query_message (this, tr ("Confirm Erase"),
                                         tr ("Are you sure you want to erase file ALL.TXT?"));
  if(ret==MessageBox::Yes) {
    // NBMODES (P2): con ALL.TXT diviso per mese o anno si cancella il file in uso
    auto const now = QDateTime::currentDateTimeUtc ();
    QString name {"ALL.TXT"};
    if (ui->actionSplit_ALL_TXT_yearly->isChecked ()) name = now.toString ("yyyy") + "-ALL.TXT";
    if (ui->actionSplit_ALL_TXT_monthly->isChecked ()) name = now.toString ("yyyy-MM") + "-ALL.TXT";
    m_allTxtFile.close ();   // IC8TEM-Claude (12/12, voce 390 C1): ALL.TXT puo' essere ancora aperto da write_all
    QFile f {m_config.writeable_data_dir ().absoluteFilePath (name)};
    f.remove();
    m_RxLog=1;
  }
}

void MainWindow::on_actionErase_list_of_Q65_callers_triggered()
{
  int ret = MessageBox::query_message (this, tr ("Confirm Erase"),
          tr ("Are you sure you want to erase the list of Q65 callers?"));
  if(ret==MessageBox::Yes) {
    QFile f {m_config.writeable_data_dir ().absoluteFilePath ("tsil.3q")};
    f.remove();
  }
}

void MainWindow::on_reset_cabrillo_log_action_triggered ()
{
  if (MessageBox::Yes == MessageBox::query_message (this, tr ("Confirm Reset"),
                                                    tr ("Are you sure you want to erase your contest log?"),
                                                    tr ("Doing this will remove all QSO records for the current contest. "
                                                        "They will be kept in the ADIF log file but will not be available "
                                                        "for export in your Cabrillo log.")))
    {
      if(m_config.RTTY_Exchange()!="SCC") ui->sbSerialNumber->setValue(1);
      m_logBook.contest_log ()->reset ();
      m_activeCall.clear();                      //Erase the QMap of active calls
      m_EMECall.clear();                         //ditto for EME calls
      m_score=0;
      if (m_ActiveStationsWidget) {
        m_ActiveStationsWidget->setScore(0);
        showQ65QsoCount();             // from the ADIF log, which keeps its records
      }
    }
}

void MainWindow::on_actionExport_Cabrillo_log_triggered()
{
  if (QDialog::Accepted == ExportCabrillo {m_settings, &m_config, m_logBook.contest_log ()}.exec())
    {
      MessageBox::information_message (this, tr ("Cabrillo Log saved"));
    }
}

// A Cabrillo log for the ARRL EME contest from the ADIF log, on the
// dialog's own contest days. Active Stations' "on days" are only the first
// suggestion; after that the two are kept apart, so log work never changes
// what is used while operating.
void MainWindow::on_actionExport_EME_Cabrillo_log_triggered()
{
  QSet<QDate> days;
  if (m_ActiveStationsWidget)
    {
      days = m_ActiveStationsWidget->chosenDays ();
    }
  else
    {
      SettingsGroup group {m_settings, "ActiveStations"};
      for (auto const& text : m_settings->value ("WantedDayList").toStringList ())
        {
          auto const day = QDate::fromString (text, Qt::ISODate);
          if (day.isValid ()) days.insert (day);
        }
    }
  auto const adif = m_config.adif_log_file_path ();
  EmeCabrilloDialog dialog {m_settings, adif, m_config.my_callsign (), m_config.my_grid (), days,
                            QFileInfo {adif}.absolutePath (), this};
  dialog.exec ();
}


void MainWindow::on_actionErase_wsjtx_log_adi_triggered()
{
  int ret = MessageBox::query_message (this, tr ("Confirm Erase"),
                                       tr ("Are you sure you want to erase file %1?\n\n"
                                           "If other WSJT-X instances share this log, they lose these contacts too.")
                                       .arg (QDir::toNativeSeparators (m_config.adif_log_file_path ())));
  if(ret==MessageBox::Yes) {
    if (!m_logBook.erase_log ()) {
      MessageBox::warning_message (this, tr ("Erase Failed"),
                                   tr ("The log file could not be erased. It may be in use by another program or another WSJT-X instance."));
    }
  }
}

void MainWindow::on_actionErase_WSPR_hashtable_triggered()
{
  int ret = MessageBox::query_message(this, tr ("Confirm Erase"),
            tr ("Are you sure you want to erase the WSPR hashtable?"));
  if(ret==MessageBox::Yes) {
    QFile f {m_config.writeable_data_dir().absoluteFilePath("hashtable.txt")};
    f.remove();
  }
}


void MainWindow::on_actionOpen_log_directory_triggered ()
{
  QDesktopServices::openUrl (QUrl::fromLocalFile (m_config.writeable_data_dir ().absolutePath ()));
}

void MainWindow::on_actionOpen_ADIF_log_folder_triggered ()
{
  QDesktopServices::openUrl (QUrl::fromLocalFile (QFileInfo {m_config.adif_log_file_path ()}.absolutePath ()));
}

void MainWindow::on_bandComboBox_currentIndexChanged (int)
{
  updateBandEditor (true);
}

void MainWindow::on_bandComboBox_editTextChanged (QString const& text)
{
  if (text.size () && m_config.bands ()->oob () != text)
    {
      ui->bandComboBox->lineEdit ()->setStyleSheet ({});
    }
  else
    {
      ui->bandComboBox->lineEdit ()->setStyleSheet ("QLineEdit {color: yellow; background-color : red;}");
    }
}

void MainWindow::on_bandComboBox_activated (int index)
{
  auto const& frequencies = m_config.frequencies ();
  auto const& source_index = frequencies->mapToSource (frequencies->index (index, FrequencyList_v2_101::frequency_column));
  Frequency frequency {m_operatingFrequency.rx ()};
  if (source_index.isValid ())
    {
      frequency = listSelectionDial (frequencies->frequency_list ()[source_index.row ()].frequency_);
    }
  requestBandChange (frequency, FrequencyRequestOrigin::User);
//  m_specOp=m_config.special_op_id();
//  if (m_specOp==SpecOp::HOUND) auto_tx_mode(false);  // only required if RETURN intiates TXing
}

bool MainWindow::requestBandChange (Frequency frequency, FrequencyRequestOrigin origin)
{
  if (!nominalFrequencyChangeAllowed (origin))
    {
      restoreOperatingBandSelection ();
      return false;
    }
  if (!tryRequestNominalFrequencyChange (frequency, origin, true))
    {
      restoreOperatingBandSelection ();
      return false;
    }

  m_pendingModeRetune.cancel ();
  synchronizeOperatingBandState (FrequencyChangeIntent::BandSelection);
  updateBandEditor (true);
  return true;
}

bool MainWindow::workingFrequencyAt (int row, Frequency& frequency) const
{
  if (row < 0) return false;

  auto const& frequencies = m_config.frequencies ();
  auto const source_index = frequencies->mapToSource (
    frequencies->index (row, FrequencyList_v2_101::frequency_column));
  if (!source_index.isValid ()) return false;

  frequency = frequencies->frequency_list ()[source_index.row ()].frequency_;
  return true;
}

bool MainWindow::requestBandButtonFrequency (Frequency lookup_frequency,
                                             Frequency fallback_frequency,
                                             double msk144_tr_period)
{
  // IC8TEM-Claude (16/12, voce 453, IC8TEM: «COMMIT IK3BNO - NON CHIAMA LA BANDA 1296», foto di IK3BNO con IC-9700 su
  // 432,174 dopo il clic su «23 cm»): ogni clic su una pillola di banda lascia una riga BANDA nel registro (cosa e' stato
  // chiesto, da dove viene la frequenza, se la richiesta e' partita) e dopo 5 s si controlla che la radio ci sia
  // andata (nbmBandPillCheck). La frequenza la sceglie nbm::bandpill::choose: come prima la riga preferita (o la piu'
  // vicina) dell'elenco per il modo in uso; se manca, la frequenza di serie del modo (23 cm: FT4 1296,170, FT8 1296,174)
  // invece della fissa del pulsante (1296,065, EME) uguale per tutti i modi.
  QString const wantedBand = m_config.bands ()->find (lookup_frequency);
  QString const oldBand = m_config.bands ()->find (m_operatingFrequency.rx ());
  if (!nominalFrequencyChangeAllowed (FrequencyRequestOrigin::User))
    {
      LOG_INFO ("BANDA: clic su " << wantedBand.toStdString () << " in " << m_mode.toStdString ()
                << " non eseguito: TX o Tune in corso");
      return false;
    }

  if (m_mode == "MSK144")
    {
      ui->sbTR->setValue (msk144_tr_period);
      programStart = true;
      QTimer::singleShot (250, [=] {programStart = false;});
    }

  auto const frequencies = m_config.frequencies ();
  QList<nbm::bandpill::Entry> rows;
  rows.reserve (frequencies->rowCount ());
  for (int r = 0; r < frequencies->rowCount (); ++r)
    {
      auto const& item = frequencies->frequency_list ()[frequencies->mapToSource (frequencies->index (r, 0)).row ()];
      rows << nbm::bandpill::Entry {item.frequency_, item.preferred_};
    }
  auto const target = nbm::bandpill::choose (lookup_frequency, fallback_frequency, m_mode, rows,
                                             [this] (quint64 f) {return m_config.bands ()->find (f);});
  char const * const source = target.source == nbm::bandpill::Source::List ? "dall'elenco delle frequenze"
    : target.source == nbm::bandpill::Source::ModeDefault ? "frequenza di serie del modo (manca nell'elenco)"
    : "frequenza fissa del pulsante (nessuna per questo modo nell'elenco)";
  LOG_INFO ("BANDA: clic su " << wantedBand.toStdString () << " in " << m_mode.toStdString () << ", da "
            << m_operatingFrequency.rx () << " Hz: chiesti " << target.hz << " Hz, " << source
            << (m_rigState.online () ? "" : " (radio non collegata)"));
  if (target.source == nbm::bandpill::Source::None)
    {
      LOG_WARN ("BANDA: nessuna frequenza per " << wantedBand.toStdString () << " in " << m_mode.toStdString ());
      statusBar ()->showMessage (tr ("No frequency for the %1 band in %2: add one in File › Settings › Frequencies.")
                                 .arg (wantedBand, m_mode), 15000);
      return false;
    }

  if (target.source == nbm::bandpill::Source::List)
    {
      ui->bandComboBox->setCurrentIndex (target.row);
      if (!requestBandChange (listSelectionDial (target.hz), FrequencyRequestOrigin::User))
        {
          LOG_WARN ("BANDA: la richiesta di " << target.hz << " Hz non e' partita (vedi le righe sopra)");
          return false;
        }
    }
  else
    {

      if (!requestNominalFrequencyChange (target.hz, FrequencyRequestOrigin::User))
        {
          LOG_WARN ("BANDA: la richiesta di " << target.hz << " Hz non e' partita (vedi le righe sopra)");
          restoreOperatingBandSelection ();
          return false;
        }
      setXIT (ui->TxFreqSpinBox->value ());
    }
  // revisione: contatore preso dopo la richiesta; ogni richiesta di frequenza successiva (tendina, clic destro, cambio
  // di banda automatico, «Torna a»), ogni rifiuto della radio e ogni altro clic lo fanno crescere e annullano il controllo.
  // Col TCI no: l'SDR ha il suo avviso e la sua strada di ritorno (frequency_failure)
  if (!wantedBand.isEmpty () && wantedBand != oldBand && !m_config.is_tci ())
    {
      Frequency const wanted = target.hz;
      // a Monitor spento la frequenza fuori elenco non parte verso la radio finche' non si ascolta
      bool const sent = target.source == nbm::bandpill::Source::List || m_monitoring || m_transmitting;
      auto const seq = m_nbmBandPillSeq;
      QTimer::singleShot (5000, this, [this, seq, wantedBand, oldBand, wanted, sent] {
          nbmBandPillCheck (seq, wantedBand, oldBand, wanted, sent, 1);
        });
    }
  return true;
}

bool MainWindow::requestAlternateBandFrequency (Frequency frequency)
{
  if (!nominalFrequencyChangeAllowed (FrequencyRequestOrigin::User)) return false;

  if (!requestNominalFrequencyChange (frequency, FrequencyRequestOrigin::User))
    {

      restoreOperatingBandSelection ();
      return false;
    }
  setXIT (ui->TxFreqSpinBox->value ());
  return true;
}

void MainWindow::restoreOperatingBandSelection ()
{
  QSignalBlocker const blocker {ui->bandComboBox};
  updateBandEditor (true);
  displayDialFrequency ();
}

void MainWindow::enable_DXCC_entity (bool on)
{
  if (on and m_mode!="WSPR" and m_mode!="FST4W" and m_mode!="Echo") {
    //m_logBook.init();                        // re-read the log and cty.dat files
//    ui->gridLayout->setColumnStretch(0,55);  // adjust proportions of text displays
//    ui->gridLayout->setColumnStretch(1,45);
  } else {
//    ui->gridLayout->setColumnStretch(0,0);
//    ui->gridLayout->setColumnStretch(1,0);
  }
  updateGeometry ();
}

void MainWindow::on_rptSpinBox_valueChanged(int n)
{
  int step=ui->rptSpinBox->singleStep();
  if(n%step !=0) {
    n++;
    ui->rptSpinBox->setValue(n);
  }
  m_rpt=QString::number(n);
  int ntx0=m_ntx;
  genStdMsgs(m_rpt);
  m_ntx=ntx0;
  if(m_ntx==1) ui->txrb1->setChecked(true);
  if(m_ntx==2) ui->txrb2->setChecked(true);
  if(m_ntx==3) ui->txrb3->setChecked(true);
  if(m_ntx==4) ui->txrb4->setChecked(true);
  if(m_ntx==5) ui->txrb5->setChecked(true);
  if(m_ntx==6) ui->txrb6->setChecked(true);
  statusChanged();
}



void MainWindow::end_tuning ()
{
  // Footswitch TX never switched to the Tune power, so must not record
  // or restore it. Captured here because the stop below clears flags.
  auto const footswitch_tune = m_footswitchPowerBypass;
  m_footswitchPowerBypass = false;
  tuneATU_Timer.stop ();        // stop tune watchdog when stopping Tune manually
  if (m_mode == "WSPR" || m_mode == "FST4W")
    {
      if (m_tune) stop_tuning ();
      reset_transmit_controls_after_stop ();
    }
  else
    {
      on_stopTxButton_clicked ();
    }
  // we're turning off so remember our Tune pwr setting and reset to Tx pwr
  if (!footswitch_tune && (m_config.pwrBandTuneMemory() || m_config.pwrBandTxMemory())) {
    auto const curBand = operatingBandName ();
    m_pwrBandTuneMemory[curBand] = ui->outAttenuation->value(); // remember our Tune pwr
    m_PwrBandSetOK = false;
    nbm::VolumeCauseScope const why {"memoria potenza (fine Tune)"};   // IC8TEM-Claude (16/12, voce 446): causa nel registro
    ui->outAttenuation->setValue(m_pwrBandTxMemory[curBand].toInt()); // set to Tx pwr
    m_PwrBandSetOK = true;
  }
}

void MainWindow::stop_tuning ()
{
  m_footswitchTune = false;
  tuneATU_Timer.stop ();        // stop tune watchdog when stopping Tune manually
  on_tuneButton_clicked(false);
  ui->tuneButton->setChecked (false);
  m_bTxTime=false;
  m_tune=false;
}

void MainWindow::applyFootswitchSettings ()
{
  stopFootswitchTx ();           // drop any footswitch TX first
  m_footswitch.stop ();
  m_footswitchPortReleased = false;
  if (!m_config.footswitch_enabled ()) return;
  auto const port = m_config.footswitch_port ();
  if (port.isEmpty ())
    {
      statusBar ()->showMessage (tr ("Footswitch: no port selected"));
      return;
    }
  if (m_config.footswitch_port_clash ())
    {
      // Opening it would assert DTR on the CAT or PTT port.
      statusBar ()->showMessage (tr ("Footswitch not started: %1 is also the CAT or PTT port").arg (port));
      return;
    }
  if (m_footswitch.start (port, static_cast<FootswitchInput::Pin> (m_config.footswitch_pin ())))
    {
      showStatusMessage (tr ("Footswitch active on %1").arg (port));
    }
}

void MainWindow::footswitchPressed ()
{
  if (!m_footswitch.isPressed ()) return; // released before a retry fired
  // A previous Tune may still be ending (Tune-off delay, PTT release
  // delay); wait for it to finish so quick re-presses between overs work.
  bool const ending = tuneButtonTimer.isActive () || ptt0Timer.isActive ();
  if (ending && !m_auto && m_footswitchRetries < 40)
    {
      ++m_footswitchRetries;
      QTimer::singleShot (50, this, &MainWindow::footswitchPressed);
      return;
    }
  m_footswitchRetries = 0;
  // Act only when idle; never interrupt a digital transmission or a
  // Tune started from the button.
  if (m_tune || m_auto || m_transmitting || m_tx_when_ready || g_iptt == 1)
    {
      if (!m_tune) showStatusMessage (tr ("Footswitch ignored while WSJT-X is transmitting"));
      return;
    }
  m_footswitchTune = true;
  ui->tuneButton->setChecked (true);
  on_tuneButton_clicked (true); // same path as clicking Tune
  if (m_tune)
    {
      m_footswitchPowerBypass = true;
      ui->tuneButton->setText (tr ("Foot TX"));
      m_footswitchLimitTimer.start ();
    }
  else
    {
      m_footswitchTune = false; // Tune was refused (e.g. Tx blocked)
      ui->tuneButton->setChecked (false);
    }
}

void MainWindow::footswitchReleased ()
{
  stopFootswitchTx ();
  if (m_footswitchLimitReached)
    {
      m_footswitchLimitReached = false;
      showStatusMessage (tr ("Footswitch released: ready"));
    }
}

void MainWindow::stopFootswitchTx ()
{
  m_footswitchLimitTimer.stop ();
  // Decide from our own state, not the button: a rig tune can uncheck the
  // button while footswitch TX is still running.
  if (!(m_footswitchTune && m_tune)) return;
  // Must not be lost: logging a QSO sets 'blocked' for 50 ms, which makes
  // on_tuneButton_clicked() return early, and the 3-minute limit timer is
  // already stopped. Stopping TX overrides it.
  QScopedValueRollback<bool> unblock {blocked, false};
  ui->tuneButton->setChecked (false);
  on_tuneButton_clicked (false); // same path as clicking Tune off
  // A quick tap can press and release between two guiUpdate () ticks, so
  // PTT has not been asserted yet. Tune-off leaves m_tune set for its
  // 250 ms delay, and the next tick would then key the transmitter with
  // the pedal already up, so end it now instead.
  if (0 == g_iptt && tuneButtonTimer.isActive ())
    {
      tuneButtonTimer.stop ();
      end_tuning ();
    }
}

void MainWindow::stopTuneATU()
{
  noteTxStopReason (TxEvidence::TxStopReason::Watchdog);
  m_nbmHuntTxBlocked = m_nbmMaHalt = true;    // IC8TEM-Claude (4/12, revisione): dopo un Tune Caccia e MA non riaccendono da sole
  tuneATU_Timer.stop ();        // stop tune watchdog when stopping Tune manually
  on_tuneButton_clicked(false);
  m_bTxTime=false;
  ui->tuneButton->setText(tr ("Tune")); // IC8TEM-Claude (5/12, Tune tr): testo traducibile
}


void MainWindow::rigOpen ()
{
  update_dynamic_property (ui->readFreq, "state", "warning");
  ui->readFreq->setText ("");
  ui->readFreq->setEnabled (true);
  m_config.transceiver_online ();
  m_operatingFrequency.setConnectionGeneration (m_config.frequency_generation ());
  if (m_frequencyRetryRequested)
    {
      m_operatingFrequency.retry (m_config.frequency_generation ());
      m_frequencyRetryRequested = false;
      reapplyCurrentRigFrequencyCorrection ();
    }
  m_config.sync_transceiver (true, true);
}





void MainWindow::setXIT(int n, Frequency base)
{
  if (m_modeSetupActive) return;
  if (m_config.radio_mode_yielded ()) return;
  auto const kind = RigFrequencyChangePolicy::ChangeKind::TxPathCorrection;
  if (!rigFrequencyChangeDecision (kind).allowed) return;
  m_operatingFrequency.setConnectionGeneration (
    m_config.frequency_generation (), m_config.is_transceiver_online ());
  // If "CQ nnn ..." feature is active, set the proper Tx frequency
  if(m_config.split_mode () && nbmCqTxActive () && !nbmCrossbandEngaged ())   // IC8TEM-Claude (5/12, B2): non con la coppia crossband
    {
      if (6 == m_ntx || (7 == m_ntx && m_gen_message_is_cq))
        {
          // All conditions are met, use calling frequency
          base = m_operatingFrequency.rx () / 1000000 * 1000000 + 1000 * ui->sbCQTxFreq->value () + m_operatingFrequency.audioOffset ();
        }
  }
  // IC8TEM-Claude (16/12, voce 420, IK5AEQ: «la funzione tx cq non funziona», «la chiamata split non cambia frequenza»):
  // casella «CQ su altra frequenza» spuntata ma il CQ resta sulla frequenza di sempre: una riga nel registro verboso
  // col motivo, solo quando il motivo cambia (setXIT arriva spesso)
  {
    static QString lastWhy;
    QString why;
    if (ui->cbCQTx->isChecked () && (6 == m_ntx || (7 == m_ntx && m_gen_message_is_cq)))
      {
        if (!m_config.split_mode ()) why = QStringLiteral ("Split operation e' «Nessuno» (Impostazioni › Radio)");
        else if (nbmFsk441Active ())   // voce 416
          why = QStringLiteral ("modo MS di MSHV (FSK441, JTMS, ISCAT, JT6M, MSKMS): il CQ con la QRG e' la macro Tx7, la radio non si sposta");
        else if (!nbmCqTxActive ()) why = QStringLiteral ("casella non attiva per il modo o disattivata");
        else if (nbmCrossbandEngaged ()) why = QStringLiteral ("coppia crossband accesa");
      }
    if (why != lastWhy)
      {
        lastWhy = why;
        if (!why.isEmpty ())
          LOG_INFO ("CQ su altra frequenza: spuntato ma il CQ resta sulla frequenza RX, motivo: " << why.toStdString ());
      }
  }
  if (!base) base = m_operatingFrequency.rx ();
  FrequencyDelta requested_xit = 0;
  Frequency requested_tx_nominal = base;
  bool update_tx_nominal = false;
  if (!(m_bSimplex || (SpecOp::FOX==m_specOp && m_config.superFox()))) {
    // m_bSimplex is false, so we can use split mode if requested
    if (m_config.split_mode () && (!m_config.enable_VHF_features () ||
        m_mode=="FT4" || m_mode == "FT8" || m_mode=="FST4" || m_mode=="JTTY")) {
      // Don't use XIT for VHF & up
      requested_xit=(n/500)*500 - 1500;
    }

    if ((m_monitoring || m_transmitting)
        && m_config.is_transceiver_online ()
        && m_config.split_mode ())
      {
        // All conditions are met, reset the transceiver Tx dial
        // frequency
        requested_tx_nominal = base + requested_xit;
        update_tx_nominal = true;
        // IC8TEM-Claude (5/12, B2): coppia crossband attiva: il dial TX passa per f()
        // (QO-100 -8089,5 MHz, 160 m Asia -68 kHz, RS-44 somma - x). L'offset del transverter
        // e' poi quello della banda di salita (Configuration::request_frequency, R5).
        // 11/12, voce 300 (IT9FTP): in split libero la coppia non sposta la TX (la radio e' regolata a mano);
        // se lo split e' acceso comunque, il dial TX segue la RX come senza coppia (mai un dial TX vecchio
        // che con Fake It porterebbe la radio altrove al PTT) e la TX e' rifiutata (txRefusal: split libero
        // vuole Split operation «None»)
        if (nbmCrossbandEngaged () && !m_nbmXbandFree)
          {
            auto const tx = nbm::crossband::txDial (m_nbmXband, qint64 (base), requested_xit);
            if (tx > 0) requested_tx_nominal = Frequency (tx);
            else update_tx_nominal = false;   // TX poi rifiutata da nbmCrossbandTxOk
          }
      }
  }
  if (SpecOp::FOX==m_specOp && m_config.superFox()
      && (m_monitoring || m_transmitting)
      && m_config.is_transceiver_online ())
      {
        // the transceiver Tx dial frequency must be consistent with
        // zero audio offset for SuperFox
        requested_tx_nominal = base;
        update_tx_nominal = true;
      }

  auto const before = m_operatingFrequency.snapshot ();
  if (!m_operatingFrequency.requestTxPlan ({requested_tx_nominal, requested_xit},
        [this] (RigFrequency::Request const& request) {
          return m_config.request_frequency (request, RigFrequencyChangePolicy::ChangeKind::TxPathCorrection);
        }, update_tx_nominal, update_tx_nominal)) return;
  auto const after = m_operatingFrequency.snapshot ();
  if (before.rx != after.rx || before.tx != after.tx
      || before.correctedRx != after.correctedRx || before.correctedTx != after.correctedTx)
    synchronizeOperatingBandState (FrequencyChangeIntent::NominalRequest);

  //Now set the audio Tx freq
  if (m_tci_tx_audio) Q_EMIT m_config.transceiver_trfrequency(ui->TxFreqSpinBox->value () - m_operatingFrequency.audioOffset ());
  else Q_EMIT transmitFrequency (ui->TxFreqSpinBox->value () - m_operatingFrequency.audioOffset ());
  if (m_nbmXbandOn) nbmCrossbandUpdateLabel ();   // IC8TEM-Claude (5/12, B2): TX mostrata sotto la frequenza
  else nbmSatBandAlias ();   // 11/12, voce 300
}

// IC8TEM-Claude (16/12, voce 455, IC8TEM: «il programma va in trasmissione su sub-banda cw e non in su vfo giusto della
// ricezione», IZ1DNQ log 19:01:30 «TX: messaggio "MI0PLC IZ1DNQ JN35" a 1971 Hz» con dial TX 14020000 e RX 14074000,
// HRD 6.10 e «Fake It»): ultimo controllo prima del PTT, sulle dial che il comando manda davvero alla radio. Se la dial TX
// e' fuori dalla finestra del modo digitale (RX ±3 kHz, o lo spostamento che il programma stesso vuole se e' piu'
// grande) la TX non parte: una riga nel registro e un messaggio nella barra di stato, una volta per periodo; la
// frequenza TX giusta (quella del programma) si rimanda alla radio e, se la cache si corregge subito, la TX parte.
// Non vale per la TX lontana voluta: «CQ su altra frequenza» (anche la risposta che parte dalla dial del CQ, setXIT
// la riporta giusta a TX avviata) e la coppia crossband (ha il suo controllo).
bool MainWindow::nbmTxWindowOk (qint64 period)
{
  if (!m_config.split_mode () || !m_config.is_transceiver_online ()) return true;
  Frequency rxDial = 0;
  Frequency txDial = 0;
  m_config.outgoing_dials (&rxDial, &txDial);
  nbm::txwin::Input in;
  in.rxDialHz = qint64 (rxDial);
  in.txDialHz = qint64 (txDial);
  // lo spostamento che setXIT ha chiesto (audio TX), non la TX nota alla finestra: quella puo' venire da una lettura
  in.expectedShiftHz = m_operatingFrequency.audioOffset ();
  in.extraHz = m_nbmDopplerTx - m_nbmDopplerRx;
  in.farAllowed = nbmCrossbandEngaged ();
  if (!in.farAllowed && nbmCqTxActive ())
    {
      // revisione 16/12: con «CQ su altra frequenza» dopo il CQ la risposta (Tx1/Tx2) parte ancora dalla dial del CQ,
      // che setXIT riporta sulla RX solo a TX avviata: quella dial e' voluta, non va rifiutata
      auto const calling = qint64 (m_operatingFrequency.rx () / 1000000 * 1000000) + 1000 * ui->sbCQTxFreq->value ()
        + in.expectedShiftHz + m_nbmDopplerTx;
      in.farAllowed = (6 == m_ntx || (7 == m_ntx && m_gen_message_is_cq))
        || nbm::txwin::absHz (in.txDialHz - calling) <= nbm::txwin::kWindowHz;
    }
  auto const verdict = nbm::txwin::check (in);
  if (verdict.ok) return true;
  // la dial TX che setXIT calcola: dial RX + spostamento dell'audio TX + Doppler TX (come OperatingFrequency::dispatch)
  auto const wantedHz = qint64 (m_operatingFrequency.rx ()) + in.expectedShiftHz + m_nbmDopplerTx;
  Frequency const wanted = m_operatingFrequency.rx () && wantedHz > 0 ? Frequency (wantedHz) : Frequency {0};
  bool const newPeriod = period != m_nbmTxWindowPeriod;
  bool sent = false;
  // revisione 16/12: un solo rinvio per periodo, e non sopra una richiesta TX del programma ancora in volo (la
  // sostituirebbe e quella non avrebbe mai risposta)
  if (newPeriod && wanted && !m_operatingFrequency.snapshot ().pendingTx)
    sent = m_config.transceiver_tx_frequency (wanted, RigFrequencyChangePolicy::ChangeKind::TxPathCorrection);
  if (sent)
    {
      // il rinvio di solito arriva subito alla cache: se ora la dial TX e' giusta, la TX parte adesso
      m_config.outgoing_dials (&rxDial, &txDial);
      in.rxDialHz = qint64 (rxDial);
      in.txDialHz = qint64 (txDial);
      if (nbm::txwin::check (in).ok)
        {
          LOG_INFO ("TX: dial TX corretta prima del PTT, da " << verdict.deltaHz << " Hz dalla RX a " << txDial
                    << " Hz (RX " << rxDial << " Hz, Tx" << m_ntx << ", audio TX " << ui->TxFreqSpinBox->value () << " Hz)");
          return true;
        }
    }
  if (newPeriod)
    {
      m_nbmTxWindowPeriod = period;
      LOG_WARN ("TX non avviata: dial TX " << txDial << " Hz lontana " << verdict.deltaHz << " Hz dalla dial RX " << rxDial
                << " Hz (limite +/-" << verdict.limitHz << " Hz attorno allo spostamento " << in.expectedShiftHz
                << " Hz, Tx" << m_ntx << ", audio TX " << ui->TxFreqSpinBox->value () << " Hz); frequenza TX del programma "
                << wanted << " Hz " << (sent ? "rimandata alla radio" : "non rimandata (richiesta in volo o cambio non ammesso)"));
      auto const msg = sent
        ? tr ("Tx not started: the Tx dial %1 MHz is %2 kHz away from the Rx dial %3 MHz (limit %4 kHz). "
              "The Tx frequency has been sent again; check Split Operation (Settings › Radio) and VFO B on the rig")
        : tr ("Tx not started: the Tx dial %1 MHz is %2 kHz away from the Rx dial %3 MHz (limit %4 kHz). "
              "Check Split Operation (Settings › Radio) and VFO B on the rig");
      showStatusMessage (msg.arg (Radio::pretty_frequency_MHz_string (txDial))
                         .arg (verdict.deltaHz / 1000.0, 0, 'f', 1)
                         .arg (Radio::pretty_frequency_MHz_string (rxDial))
                         .arg (verdict.limitHz / 1000.0, 0, 'f', 1));
    }
  return false;
}

void MainWindow::setFreq4(int rxFreq, int txFreq)
{
  if (m_mode=="Q65" && ui->actionDisable_clicks_on_waterfall->isVisible() && ui->actionDisable_clicks_on_waterfall->isChecked()
      && !(Qt::AltModifier & QApplication::keyboardModifiers ())) return;
  if (m_mode == Modes::name(Modes::Echo)) return; // Echo uses a fixed 1500 Hz audio frequency.
  bool const vhf_dial_adjustment = !ui->TxFreqSpinBox->isEnabled ()
    && m_config.enable_VHF_features ()
    && (Qt::ControlModifier & QApplication::keyboardModifiers ());
  if (!vhf_dial_adjustment && ui->RxFreqSpinBox->isEnabled ()
      && !(SpecOp::HOUND==m_specOp && m_config.superFox() &&
      (rxFreq < 700 or rxFreq > 800))) ui->RxFreqSpinBox->setValue(rxFreq);
  if(m_mode=="WSPR" or m_mode=="FST4W") {
    ui->WSPRfreqSpinBox->setValue(txFreq);
  } else {
    if (ui->TxFreqSpinBox->isEnabled ()) {
      auto const previousTxFreq = ui->TxFreqSpinBox->value ();
      ui->TxFreqSpinBox->setValue(txFreq);
      if (m_transmitting && ui->TxFreqSpinBox->value () != previousTxFreq
          && ("FT8" == m_mode || "FT4" == m_mode || m_mode=="FST4"))
        {
          m_restart = true;
        }
    }
    else if (vhf_dial_adjustment) {
      // for VHF & up we adjust Tx dial frequency to equalize Tx to Rx
      // when user CTRL+clicks on waterfall
      auto temp = ui->TxFreqSpinBox->value ();
      if (requestNominalFrequencyChange (
            m_operatingFrequency.rx () + txFreq - temp, FrequencyRequestOrigin::User))
        {
          ui->RxFreqSpinBox->setValue (temp);
          setXIT (ui->TxFreqSpinBox->value ());
        }
    }
  }
}

void MainWindow::updateRigMeters (Transceiver::TransceiverState const& s)
{
  bool const enabled = m_config.PWR_and_SWR ();
  swr_label.setVisible (enabled && m_mode != "Echo");

  if (enabled && s.online () && s.power () && (s.ptt () || m_transmitting || m_tune))
    {
      // NBMODES: la potenza va nel riquadro Stato, non accanto a Vol TX
      m_nbmPowerW = round (s.power () / 1000.);
    }
  ui->label->setText (m_mode == "WSPR" ? tr ("Pwr TX") : tr ("Vol TX"));

  auto const swr = enabled && s.online () ? s.swr () : 0;
  if (swr) m_nbmSwr = swr;   // in RX resta l'ultimo valore letto in TX
  QString style;
  if (swr > 200)
    {
      style = "QLabel{color: #ffffff; background-color: #ff0000}";
    }
  else if (swr > 150)
    {
      style = "QLabel{color: #000000; background-color: #ffff00}";
    }
  if (swr_label.styleSheet () != style) swr_label.setStyleSheet (style);
  swr_label.setText (swr ? tr ("SWR: %1").arg (swr / 100., 0, 'f', swr < 1000 ? 2 : 1)
                        : QString {});
  nbmPowerWarnFeed (s);   // IC8TEM-Claude (11/12, voce 224): avvisi ALC e potenza
  nbmStationFeed (s);     // IC8TEM-Claude (16/12, voce 428): finestra «Stazione», solo se aperta
}

bool MainWindow::stopForHighSWR (Transceiver::TransceiverState const& s, bool fresh)
{
  // NBMODES (R4): soglia scelta dall'utente (Strumenti › ROS), controllo spento con il
  // transverter: il ROS letto dalla radio e' quello dell'uscita verso il transverter
  auto const limit = m_settings->value ("NBM/SwrLimit", 250).toUInt ();
  // (30/11) una sola lettura alta all'inizio della TX e' un transitorio (ROS 3,65 e poi 0 nel registro).
  // IC8TEM-Claude (10/12, voce 184, idea di VU3EXH dal firmware sBITX): la TX si ferma se il ROS resta sopra la
  // soglia per NBM/SwrHoldS secondi (Impostazioni › Radio, 2 s di serie; 0 = due letture alte di fila come prima).
  // Decisione in nbm::SwrGuard (NbmSwrGuard.hpp, test_nbm_sbitx_ideas). Hamlib manda solo i cambiamenti: un ROS
  // fermo arriva una volta sola, quindi un timer ricontrolla allo scadere del tempo (nbmSwrGuardRecheck).
  // IC8TEM-Claude (11/12, voce 184, revisione): con il polling CAT lento (2 s o piu') una lettura alta isolata non
  // veniva smentita prima dello scadere del tempo: il tempo vale almeno un polling e mezzo secondo
  int const holdMs = nbm::SwrGuard::effectiveHoldMs (qBound (0, m_settings->value ("NBM/SwrHoldS", 2).toInt (), 10) * 1000,
                                                     m_settings->value ("Polling", 0).toInt () & 0x7fff);
  bool const txOn = s.ptt () || g_iptt == 1 || m_transmitting || m_tune || m_tx_when_ready || ptt1Timer.isActive ();
  bool const guardOn = m_config.PWR_and_SWR () && m_config.check_SWR () && s.online ();
  // in RX la lettura non conta (la radio puo' ridare l'ultimo valore letto in TX)
  bool const stop = m_nbmSwrGuard.feed (nbm::SwrGuard::monoMs (), guardOn ? s.swr () : 0u, txOn && s.ptt (), limit, holdMs, fresh);
  nbmSwrGuardArm (holdMs);
  if (!stop) return false;
  if (m_config.stations () && m_config.stations ()->tx_offset (m_operatingFrequency.rx ()) != 0)
    {
      static bool told {false};
      if (!told) LOG_INFO ("ROS " << s.swr () / 100. << " ignorato: banda con transverter");
      told = true;
      return false;
    }

  LOG_WARN ("TX fermata per ROS " << s.swr () / 100. << " oltre il limite " << limit / 100.
            << (holdMs > 0 ? " per " + std::to_string (holdMs / 1000) + " s di fila" : std::string {" (due letture di fila)"}));
  requestTxStop (TxEvidence::TxStopReason::Error);
  nbmCallArmHalt ();   // voce 396: l'Aggancio armato non riaccende la TX quando il DX ricompare
  // IC8TEM-Claude (12/12, voce 396, registri di IW2DNI del 5-6/12): dopo lo stop per ROS un programma esterno
  // (Reply UDP con «QuickCall») riaccendeva la TX al periodo dopo, fino a 14 TX di fila in ROS 3,2. Ora la TX resta
  // spenta per i comandi automatici (Reply UDP, Aggancio, Wait…: canEnableAutoTx) finche' l'operatore non riaccende Abilita TX a mano (setAutoTxEnabled, origine Local)
  if (!nbmSwrTxBlocked ())
    LOG_WARN ("TX: bloccata per ROS alta, i comandi UDP non la riaccendono finche' l'operatore non preme Abilita TX");
  nbmSetSwrTxBlocked (true);
  return true;
}

void MainWindow::showHighSWRWarning (unsigned swr)
{
  if (m_swrWarning) return;

  auto * warning = new MessageBox {MessageBox::Warning,
    tr ("SWR > %1 !!!\n\n"
        "Transmission was stopped\n\n"
        "Check your antenna").arg (m_settings->value ("NBM/SwrLimit", 250).toUInt () / 100., 0, 'f', 1), MessageBox::Ok, this};
  warning->setInformativeText (tr ("SWR: %1").arg (swr / 100., 0, 'f', 2));
  m_swrWarning = warning;
  warning->setDefaultButton (MessageBox::Ok);
  warning->setWindowModality (Qt::ApplicationModal);
  connect (warning, &QDialog::finished, this, [this, warning] {
      m_swrWarning.clear ();
      warning->deleteLater ();
    });
  warning->show ();
}

// IC8TEM-Claude (12/12, log di IZ7NLJ): ora in cui la radio e' passata in linea (per il nuovo tentativo silenzioso
// della frequenza rifiutata subito dopo il collegamento, rigFailure)
static qint64 s_nbmRigOnlineMs = 0;

void MainWindow::handle_transceiver_update (Transceiver::TransceiverState const& s)
{
  if (!m_startup_rig_reported)
    {
      m_startup_rig_reported = true;
      PerformanceTrace::milestone (
        m_startup_trace_run, "rig.first_update",
        QString {"online=%1"}.arg (s.online () ? "true" : "false"));
    }
  Transceiver::TransceiverState old_state {m_rigState};
  if (!old_state.online () && s.online ()) s_nbmRigOnlineMs = QDateTime::currentMSecsSinceEpoch ();   // voce IZ7NLJ 12/12
  // IC8TEM-Claude (9/12, voce 31): la radio risponde di nuovo dopo i tentativi automatici ogni 5 s
  if (s.online () && m_nbmCatReconnect.retrying ())
    {
      nbmCatReconnectDone ();
      if (m_nbmOfflineBand) nbmApplyOfflineBand ("radio di nuovo collegata");   // voce 479
    }
  // IC8TEM-Claude (17/12, voce 479, IK0LYL): banda scelta mentre il CAT era in riconnessione: appena la radio risponde
  // diventa un cambio di banda normale (con le sue guardie: mai in TX). Un attimo dopo il collegamento, cosi' la prima
  // lettura della radio e il modo sono gia' arrivati; se l'operatore nel frattempo ha cambiato banda vale l'ultima.
  else if (s.online () && !old_state.online () && m_nbmOfflineBand) nbmApplyOfflineBand ("radio di nuovo collegata");
  bool const high_swr = stopForHighSWR (s);
  // IC8TEM-Claude (5/12, B2): crossband, PTT premuto da qualunque percorso (anche JTTY, beacon)
  // con la radio non sul dial TX della coppia: TX fermata subito, prima di far partire l'audio
  bool const xband_refused = s.ptt () && !high_swr && m_nbmXbandOn && !nbmCrossbandTxOk (false);
  if (s.ptt () && !high_swr && !xband_refused)
    {
      startTxAudioAfterPttDelay ();
    }

  m_rigState = s;
  m_operatingFrequency.setConnectionGeneration (m_config.frequency_generation (), s.online ());
  auto const transition = m_operatingFrequency.reconcile (
    {old_state.online (), old_state.ptt (), m_splitMode, old_state.frequency (), old_state.tx_frequency ()},
    {s.online (), s.ptt (), s.split (), s.frequency (), s.tx_frequency ()},
    operatingFrequencyContext (), [this] (RigFrequency::Request const& request) {
      return dispatchNominalFrequency (request, FrequencyRequestOrigin::User, true);
    }, m_config.is_transceiver_online ());
  m_splitMode = s.split ();
  if (transition.restorationAccepted || (!old_state.online () && s.online ()))
    m_pendingModeRetune.follow (m_operatingFrequency.snapshot ().rx);
  synchronizeOperatingBandState ();
  if (transition.monitor)
    {
      applyMonitorEffects (*transition.monitor, transition.restorationAccepted);
    }
  else if (!old_state.online () && s.online ())
    {
      ui->monitorButton->setChecked (false);
    }
  if (s.online () && s.frequency () && !s.ptt ()
      && s.frequency () != old_state.frequency () && !transition.restorationAccepted)
    {
      setXIT (ui->TxFreqSpinBox->value ());
    }
  // ensure frequency display is correct
  if (s.online () && (!old_state.online () || old_state.ptt () != s.ptt ()))
    {
      reapplyCurrentRigFrequencyCorrection ();
      if (!s.ptt ()) setXIT (ui->TxFreqSpinBox->value ());
    }

  bool const recoveryRequired = m_operatingFrequency.recoveryRequired ();
  update_dynamic_property (ui->readFreq, "state", recoveryRequired ? "warning" : "ok");
  ui->readFreq->setEnabled (recoveryRequired);
  ui->readFreq->setText (s.split () ? "S" : "");
  updateRigMeters (s);
  nbmAlcSyncBand ();   // voce 457: il tetto dei 6 dB della banda giusta, dal .ini
  {
    // voce 457 (revisione): il Vol TX messo dalla guardia ha la sua causa, cosi' non sembra mai un gesto
    // dell'operatore (nemmeno col tasto del mouse tenuto giu' su un altro cursore di volume)
    nbm::VolumeCauseScope const why {"ALC automatico"};
    nbmAlc (s);
  }
  nbmAlcSaveDrop ();
  if (high_swr) showHighSWRWarning (s.swr ());
  // IC8TEM-Claude (16/12, voce 448, IC8TEM: «ricorda sempre l'ultima qrg usata quando ti chiudi», IU1MJS): senza
  // CAT (radio None) si riparte dall'ultima QRG salvata, non dalla 145 MHz della radio finta. Prima di
  // resumeModeRetune: il cambio di modo dell'avvio, rinviato fin qui, portava la 145 sulla 144,174 (FT8 in 2 m)
  if (!old_state.online () && s.online ()) nbmQrgNoCatStart ();
  // IC8TEM-Claude (17/12, voce 485, revisione): un «collegamento TCI perso» arrivato dal thread della radio dopo la
  // chiusura (gia' in coda) non deve fermare la TX della radio riaperta, che non dira' mai «tornato» al primo avvio
  if (!old_state.online () && s.online () && m_nbmTciLink.isDown ())
    {
      m_nbmTciLink.reset ();
      m_nbmTciLinkTimer.stop ();
    }
  resumeModeRetune ();
}

void MainWindow::handle_transceiver_closing (bool failed)
{
  // voce 485: radio chiusa, i tentativi del TCI sono finiti (se e' un guasto riprova la riconnessione del CAT, voce 31)
  if (m_nbmTciLink.isDown ())
    {
      m_nbmTciLink.reset ();
      m_nbmTciLinkTimer.stop ();
    }
  m_operatingFrequency.disconnect ();
  m_cloudlog.updateRadio ({});
  if (m_tci_audio)
    {
      m_receiveConsumer.invalidate ();
      m_receiveQueue.clear ();
    }
  if (!m_jttyTxLifecycle.active ()
      || m_jttyTxLifecycle.backend () != JttyTxLifecycle::Backend::Tci)
    {
      return;
    }

  noteTxStopReason (failed ? TxEvidence::TxStopReason::Error
                           : TxEvidence::TxStopReason::UserHalt);
  rejectPendingJttyMessages (JttyTxRejectReason::NotAvailable);
  m_jttyTxLifecycle.failAll ();
  m_pendingJttyMessages.clear ();
  m_jttyEnqueueWatchdog.stop ();
  stopTx ();
#ifdef WIN32
  finalizeMmttyExternalAbort ();
#endif
}

void MainWindow::handle_transceiver_failure (QString const& reason)
{
  if (m_operatingFrequency.recoveryRequired ()) m_first_error = false;
  noteTxStopReason (TxEvidence::TxStopReason::Error);
  // IC8TEM-Claude (4/12, revisione): guasto del rig/audio con TX in corso o abilitata: Caccia e MA non riaccendono
  if (m_auto || m_transmitting) m_nbmHuntTxBlocked = m_nbmMaHalt = true;
  if (m_jttyTxLifecycle.active () || !m_jttyTransmitQueue.empty ()) {
    stopTx ();
    m_jttyQueueNotice = tr ("The audio backend stopped: %1").arg (reason);
    updateJttySendButton ();
  }
  m_beaconTxController.setAutoEnabled (false);
  if (m_beaconTxController.txLifecycle () == BeaconTx::TxLifecycle::Decided
      || m_beaconTxController.txLifecycle () == BeaconTx::TxLifecycle::StartRequested)
    {
      m_tx_when_ready = false;
      ptt1Timer.stop ();
      processBeaconActions (m_beaconTxController.transmitWindowEnded ());
    }
  if (m_beaconTxController.tuneKind () != BeaconTx::TuneKind::None)
    {
      processBeaconActions (m_beaconTxController.tuneCompleted (
        m_beaconTxController.tunePlanId ()));
    }
  update_dynamic_property (ui->readFreq, "state", "error");
  ui->readFreq->setEnabled (true);
  // tune carrier isn't gated by m_btxok, so stop it explicitly; messages self-stop via guiUpdate
  if (m_tune) Q_EMIT tune (false);
  endQsoRepeat (QsoRepeatEnd::Fault);
  m_auto = false;
  reset_transmit_controls_after_stop ();
  rigFailure (reason);
  rigFailed = true;
#ifdef WIN32
  finalizeMmttyExternalAbort ();
#endif
}

void MainWindow::rigFailure (QString const& reason)
{
  if (m_nbmFreqFailurePending)
    {
      // IC8TEM-Claude (12/12, log di IZ7NLJ, IC8TEM: «tutte»): con Ham Radio Deluxe la radio si e' collegata alle
      // 20:04:22 e alle 20:04:24 ha rifiutato 144,174 MHz («Non è stato possibile impostare la frequenza», riquadro
      // rosso e avviso), poi la stessa banda e' andata bene. Subito dopo il collegamento (entro 10 s) un rifiuto della
      // frequenza RX si riprova una volta in silenzio dopo 2 s; se rifiuta ancora, l'avviso di sempre. Al piu' un nuovo
      // tentativo ogni 30 s (ogni tentativo ricollega la radio: senza limite sarebbe un giro senza fine). Non col TCI,
      // che ha la sua strada (frequency_failure).
      static qint64 lastSilentRetryMs = 0;
      qint64 const nowMs = QDateTime::currentMSecsSinceEpoch ();
      Frequency const dial = m_nbmFailedDial ? m_nbmFailedDial : m_operatingFrequency.rx ();
      if (!m_config.is_tci () && !m_nbmFailedTxPath && dial && !m_transmitting
          && s_nbmRigOnlineMs > 0 && nowMs - s_nbmRigOnlineMs < 10000 && nowMs - lastSilentRetryMs > 30000)
        {
          lastSilentRetryMs = nowMs;
          m_nbmFreqFailurePending = false;
          m_first_error = true;
          m_nbmFailedDial = 0;
          m_nbmFailedTxPath = false;
          LOG_INFO ("CAT: la radio ha rifiutato " << dial << " Hz subito dopo il collegamento (" << reason.simplified ().toStdString ()
                    << "): nuovo tentativo fra 2 s, senza avviso");
          // revisione: se nei 2 s l'operatore cambia banda vale la sua scelta (ha gia' fatto ripartire la radio); se il
          // tentativo non puo' partire, l'avviso di sempre invece di una radio chiusa senza dirlo
          Frequency const nominal = m_operatingFrequency.rx ();
          QTimer::singleShot (2000, this, [this, dial, nominal, reason] {
              if (m_closing) return;
              if (m_operatingFrequency.rx () != nominal)
                {
                  LOG_INFO ("CAT: frequenza cambiata dall'operatore nel frattempo, niente nuovo tentativo silenzioso");
                  return;
                }
              if (!nbmRecoverWithFrequency (dial))
                {
                  nbmShowError (tr ("Rig Control Error"), reason);
                  nbmRigBandWarning (dial, false, false);
                }
            });
          return;
        }
      // IC8TEM-Claude (4/12): la radio non ha accettato la frequenza (banda che non ha, o CAT che
      // non risponde su quella banda). Niente finestra bloccante: avviso, e la banda resta libera
      // di essere cambiata; la nuova frequenza fa ripartire il controllo della radio da sola.
      m_nbmFreqFailurePending = false;
      m_first_error = true;
      if (m_splash && m_splash->isVisible ()) m_splash->hide ();
      nbmShowError (tr ("Rig Control Error"), reason);
      nbmRigBandWarning (m_nbmFailedDial ? m_nbmFailedDial : m_operatingFrequency.rx (), false, m_nbmFailedTxPath);
      m_nbmFailedDial = 0;
      m_nbmFailedTxPath = false;
      return;
    }
  if (m_first_error)
    {
      // one automatic retry
      QTimer::singleShot (0, this, SLOT (rigOpen ()));
      m_first_error = false;
    }
  else
    {
      // IC8TEM-Claude (9/12, voce 31 «V5 riconnessione ogni 5 s»): niente finestra bloccante. Riquadro rosso
      // (con il collegamento alle Impostazioni), stato nel riquadro Stato e nel registro, e un nuovo tentativo
      // ogni 5 s finche' la radio non risponde (nbmReconnectTick). m_first_error resta false fino ad allora.
      if (m_splash && m_splash->isVisible ()) m_splash->hide ();
      nbmCatReconnectStart (reason);
    }
}

void MainWindow::dispatchTxRequest (TxEvidence::TxRequest const& request)
{
  bool const useTciAudio = request.mode == QStringLiteral ("JTTY") && !request.tuning
    ? m_jttyTxLifecycle.backend () == JttyTxLifecycle::Backend::Tci
    : m_tci_tx_audio;
  if (useTciAudio)
    {
      if (!request.tuning && rigTuneTimer.isActive ())
        {
          rigTuneTimer.stop ();
          m_config.transceiver_tune (false);
          ui->tuneButton->setChecked (false);
          ui->tuneButton->setText (tr ("Tune")); // IC8TEM-Claude (5/12, Tune tr): testo traducibile
        }
      Q_EMIT m_config.transceiver_modulator_start (request);
    }
  else if (request.mode == QStringLiteral ("JTTY") && !request.tuning)
    {
      Q_EMIT startJttyStream (request, m_soundOutput);
    }
  else
    {
      auto localRequest = request;
      // The local modulator historically receives an integer period; TCI retains the full value.
      localRequest.tr_period_s = static_cast<int> (localRequest.tr_period_s);
      Q_EMIT sendMessage (localRequest, m_soundOutput);
    }
}

void MainWindow::transmit (double snr)
{
  bool const jttyTx = m_jttyTxLifecycle.active () && !m_tune
    && jttyTxCommittedSamples () > 0;
  qint64 const jttyCommittedSamples = jttyTxCommittedSamples ();
  beginTxEvidenceGeneration (jttyTx
                               ? jttyCommittedSamples - 1 : -1,
                             false);
  auto const txSessionId = m_txEvidenceSourceSession;
  auto const txGeneration = m_txEvidenceGeneration;
  TxEvidence::TxRequest request;
  request.mode = jttyTx ? QStringLiteral ("JTTY") : m_mode;
  request.channel = m_config.audio_output_channel ();
  request.snr_db = snr;
  request.tr_period_s = m_TRperiod;
  request.session_id = txSessionId;
  request.generation = txGeneration;
  request.queue_epoch = jttyTx ? m_jttyTxLifecycle.epoch ()
                               : TxAudioQueueEpoch::invalid ();
  request.tuning = m_tune;
  request.silent = m_tune && m_footswitchTune;
  int const cwSymbols = qBound (0, int (icw[0]), NUM_CW_SYMBOLS - 1);
  request.cw_id.reserve (cwSymbols);
  for (int i = 1; i <= cwSymbols; ++i) request.cw_id.append (int (icw[i]));
#if defined (WSJT_ENABLE_LIVE_AUDIO_TEST)
  request.start_window_open_ms = m_liveAudioTestFt8StartWindowOpenMs;
  request.start_window_close_ms = m_liveAudioTestFt8StartWindowCloseMs;
  if (request.start_window_open_ms >= 0)
    {
      m_liveAudioTestFt8StartSessionId = txSessionId.value ();
      m_liveAudioTestFt8StartGeneration = txGeneration.value ();
    }
#endif
  double toneSpacing=0.0;
  if (m_mode == "JT65") {
    if(m_nSubMode==0) toneSpacing=11025.0/4096.0;
    if(m_nSubMode==1) toneSpacing=2*11025.0/4096.0;
    if(m_nSubMode==2) toneSpacing=4*11025.0/4096.0;
    request.symbols_length = NUM_JT65_SYMBOLS;
    request.frames_per_symbol = 4096.0*12000.0/11025.0;
    request.frequency_hz = ui->TxFreqSpinBox->value () - m_operatingFrequency.audioOffset ();
    request.tone_spacing = toneSpacing;
    dispatchTxRequest (request);
  }

  if((m_mode=="FT4" or m_mode=="FT8") and m_maxPoints>0 and SpecOp::ARRL_DIGI==m_specOp) {
    setDXInfo(m_deCall, m_deGrid);
    genStdMsgs("-10");
  }

  if (m_mode == "FT8") {
//    toneSpacing=12000.0/1920.0;
    toneSpacing=-3;
    if(m_config.x2ToneSpacing()) toneSpacing=2*12000.0/1920.0;
    if(m_config.x4ToneSpacing()) toneSpacing=4*12000.0/1920.0;
    if(SpecOp::FOX==m_specOp and !m_tune) toneSpacing=-1;
    if(SpecOp::FOX==m_specOp and m_config.superFox()) {
      request.symbols_length = NUM_SUPERFOX_SYMBOLS;
      request.frames_per_symbol = 1024.0;
    } else {
      request.symbols_length = NUM_FT8_SYMBOLS;
      request.frames_per_symbol = 1920.0;
    }
    request.frequency_hz = ui->TxFreqSpinBox->value () - m_operatingFrequency.audioOffset ();
    request.tone_spacing = toneSpacing;
    dispatchTxRequest (request);
  }

  if (m_mode == "FT4") {
    m_dateTimeSentTx3=QDateTime::currentDateTimeUtc();
    toneSpacing=-2.0;                     //Transmit a pre-computed, filtered waveform.
    request.symbols_length = NUM_FT4_SYMBOLS;
    request.frames_per_symbol = 576.0;
    request.frequency_hz = ui->TxFreqSpinBox->value() - m_operatingFrequency.audioOffset ();
    request.tone_spacing = toneSpacing;
    dispatchTxRequest (request);
  }

  if (request.mode == "JTTY") {
    m_jttyTxLifecycle.markTransmitting ();
    m_dateTimeSentTx3=QDateTime::currentDateTimeUtc();
    toneSpacing=-2.0;                     //Transmit a pre-computed, filtered waveform.
    double txt=m_nsym_jtty*384.0/12000.0;
    request.symbols_length = m_nsym_jtty;
    request.frames_per_symbol = 384.0;
    request.frequency_hz = ui->TxFreqSpinBox_2->value () - m_operatingFrequency.audioOffset ();
    request.tone_spacing = toneSpacing;
    request.synchronize = false;
    request.tr_period_s = txt;
    dispatchTxRequest (request);
  }

  if (m_mode == "FST4" or m_mode == "FST4W") {
    m_dateTimeSentTx3=QDateTime::currentDateTimeUtc();
    toneSpacing=-2.0;                     //Transmit a pre-computed, filtered waveform.
    int nsps=720;
    if(m_TRperiod==30) nsps=1680;
    if(m_TRperiod==60) nsps=3888;
    if(m_TRperiod==120) nsps=8200;
    if(m_TRperiod==300) nsps=21504;
    if(m_TRperiod==900) nsps=66560;
    if(m_TRperiod==1800) nsps=134400;
    int hmod=1;
    if(m_config.x2ToneSpacing()) hmod=2;
    if(m_config.x4ToneSpacing()) hmod=4;
    double dfreq=hmod*12000.0/nsps;
    double f0=ui->WSPRfreqSpinBox->value() - m_operatingFrequency.audioOffset ();
    if(m_mode=="FST4") f0=ui->TxFreqSpinBox->value() - m_operatingFrequency.audioOffset ();
    if(!m_tune) f0 += 1.5*dfreq;
    request.symbols_length = NUM_FST4_SYMBOLS;
    request.frames_per_symbol = double(nsps);
    request.frequency_hz = f0;
    request.tone_spacing = toneSpacing;
    dispatchTxRequest (request);
  }

  if (m_mode == "Q65") {
    int nsps=1800;
    if(m_TRperiod==30) nsps=3600;
    if(m_TRperiod==60) nsps=7200;
    if(m_TRperiod==120) nsps=16000;
    if(m_TRperiod==300) nsps=41472;
    int mode65=pow(2.0,double(m_nSubMode));
    toneSpacing=mode65*12000.0/nsps;
//    toneSpacing=-4.0;
    request.symbols_length = NUM_Q65_SYMBOLS;
    request.frames_per_symbol = double(nsps);
    request.frequency_hz = ui->TxFreqSpinBox->value () - m_operatingFrequency.audioOffset ();
    request.tone_spacing = toneSpacing;
    dispatchTxRequest (request);
  }

  if (m_mode == "JT9") {
    int nsub=pow(2,m_nSubMode);
    int nsps[]={480,240,120,60};
    double sps=m_nsps;
    m_toneSpacing=nsub*12000.0/6912.0;
    if(m_config.x2ToneSpacing()) m_toneSpacing=2.0*m_toneSpacing;
    if(m_config.x4ToneSpacing()) m_toneSpacing=4.0*m_toneSpacing;
    bool fastmode=false;
    if(m_bFast9 and (m_nSubMode>=4)) {
      fastmode=true;
      sps=nsps[m_nSubMode-4];
      m_toneSpacing=12000.0/sps;
    }
    request.symbols_length = NUM_JT9_SYMBOLS;
    request.frames_per_symbol = sps;
    request.frequency_hz = ui->TxFreqSpinBox->value() - m_operatingFrequency.audioOffset ();
    request.tone_spacing = m_toneSpacing;
    request.fast_mode = fastmode;
    dispatchTxRequest (request);
  }

  if (m_mode == "MSK144") {
    m_nsps=6;
    double f0=1000.0;
    if(!m_bFastMode) {
      m_nsps=192;
      f0=ui->TxFreqSpinBox->value () - m_operatingFrequency.audioOffset () - 0.5*m_toneSpacing;
    }
    m_toneSpacing=6000.0/m_nsps;
    m_FFTSize = 7 * 512;
    if (m_tci_audio) Q_EMIT m_config.transceiver_blocksize (m_FFTSize);
    else Q_EMIT FFTSize (m_FFTSize);
    int nsym;
    nsym=NUM_MSK144_SYMBOLS;
    if(itone[40] < 0) nsym=40;
    request.symbols_length = nsym;
    request.frames_per_symbol = double(m_nsps);
    request.frequency_hz = f0;
    request.tone_spacing = m_toneSpacing;
    request.fast_mode = true;
    if (nbmMsTxModeId () > 0 && !m_tune) request.tone_spacing = -5.0;   // D5: onda precalcolata in nbm_foxwave ()
    dispatchTxRequest (request);
  }

  if (m_mode == "JT4") {
    if(m_nSubMode==0) toneSpacing=4.375;
    if(m_nSubMode==1) toneSpacing=2*4.375;
    if(m_nSubMode==2) toneSpacing=4*4.375;
    if(m_nSubMode==3) toneSpacing=9*4.375;
    if(m_nSubMode==4) toneSpacing=18*4.375;
    if(m_nSubMode==5) toneSpacing=36*4.375;
    if(m_nSubMode==6) toneSpacing=72*4.375;
    request.symbols_length = NUM_JT4_SYMBOLS;
    request.frames_per_symbol = 2520.0*12000.0/11025.0;
    request.frequency_hz = ui->TxFreqSpinBox->value () - m_operatingFrequency.audioOffset ();
    request.tone_spacing = toneSpacing;
    dispatchTxRequest (request);
  }

  if (m_mode=="WSPR") {
    int nToneSpacing=1;
    if(m_config.x2ToneSpacing()) nToneSpacing=2;
    if(m_config.x4ToneSpacing()) nToneSpacing=4;
    request.symbols_length = NUM_WSPR_SYMBOLS;
    request.frames_per_symbol = 8192.0;
    request.frequency_hz = ui->TxFreqSpinBox->value() - 1.5 * 12000 / 8192;
    request.tone_spacing = m_toneSpacing*nToneSpacing;
    dispatchTxRequest (request);
  }

  if(m_mode=="Echo") {
    m_fDither=0.;
#if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
    if(m_astroWidget && m_astroWidget->bDither()) m_fDither = QRandomGenerator::global()->bounded(20.0) - 10.0; //Dither by +/- 10 Hz
#else
    if(m_astroWidget && m_astroWidget->bDither()) m_fDither = 20.0*(double(qrand())/RAND_MAX) - 10.0; //Dither by +/- 10 Hz
#endif

    unsigned int numEchoSymbols=6;
    double framesPerSymbol=4096;
    double freq=1500.0+m_fDither;
    double toneSpacing=0.0;

    if(ui->rbEchoMessage->isChecked() or ui->rbEchoCW->isChecked()) {

      if(ui->rbEchoCW->isChecked()) {
        freq=1500.0;
        int ifreq=freq;
        auto const message = ui->leEchoMessage->text().toLatin1();
        gen_cw_wave_(message.constData(), &ifreq, nbm_foxwave (), (FCL)message.size());
      } else {
        toneSpacing=ui->sbToneSpacing->value();
        int nsps4=4*framesPerSymbol;                           //48000 Hz sampling
        int nsym=numEchoSymbols;
        float fsample=48000.0;
        int nwave=nsym*nsps4;
        int icmplx=0;
        float f0=freq;
        genwave_(const_cast<int *>(itone),&nsym,&nsps4,&nwave,
             &fsample,&toneSpacing,&f0,&icmplx,nbm_foxwave (),nbm_foxwave ());
      }
      toneSpacing=-5.0;  //Flag Modulator to use precomputed nbm_foxwave ()[].
    }

    m_msEchoTxStart=QDateTime::currentMSecsSinceEpoch();
    request.symbols_length = numEchoSymbols;
    request.frames_per_symbol = framesPerSymbol;
    request.frequency_hz = freq;
    request.tone_spacing = toneSpacing;
    request.synchronize = false;
    dispatchTxRequest (request);
  }

// In auto-sequencing mode, stop after 5 transmissions of "73" message.
  if (m_bFastMode || m_bFast9) {
    if (nbm::shown (ui->cbAutoSeq) && ui->cbAutoSeq->isEnabled () && ui->cbAutoSeq->isChecked ()) {
      if(m_ntx==5) {
        m_nTx73 += 1;
      } else {
        m_nTx73=0;
      }
    }
  }
}

void MainWindow::on_outAttenuation_valueChanged (int a)
{
  QString tt_str;
  qreal dBAttn {a / 10.};
  // Footswitch TX runs at the transmit drive, so slider moves during it
  // must not change the saved Tune power.
  bool const tuneDrive = m_tune && !m_footswitchPowerBypass;
  if (tuneDrive && m_config.pwrBandTuneMemory()) {
    tt_str = tr ("Tune drive ");
  } else {
    tt_str = tr ("Transmit drive ");
  }
  tt_str += (a ? QString::number (-dBAttn, 'f', 1) : "0.0") + " dB";
  if (ui->outAttenuation->hasFocus() && !m_block_pwr_tooltip) {
    QToolTip::showText (QCursor::pos (), tt_str, ui->outAttenuation);
  }
  auto const curBand = operatingBandName ();
  // IC8TEM-Claude (17/12, voce 457, verifica 451 punto 4: «il limite di 6 dB sotto il Vol TX dell'operatore scende un
  // po' a ogni riavvio, Tune o cambio di banda. Deve restare fermo»): solo un gesto dell'operatore su Vol TX gli
  // ridà i 6 dB; i valori rimessi dal programma (memoria per banda, Tune, riavvio) e quelli della guardia no
  if (nbm::AlcGuard::operatorGesture (nbm::volumeChangeCause ()))
    {
      nbmAlcSyncBand ();
      if (m_nbmAlcGuard.dropped ())
        LOG_INFO ("ALC: Vol TX spostato dall'operatore (" << nbm::volumeChangeCause () << ") a " << a / 10.
                  << " dB, di nuovo 6 dB a disposizione della regolazione automatica per "
                  << m_nbmAlcGuard.band ().toStdString ());
      m_nbmAlcGuard.operatorMoved ();
      nbmAlcSaveDrop ();
    }
  if (m_PwrBandSetOK && !tuneDrive && m_config.pwrBandTxMemory ()) {
    m_pwrBandTxMemory[curBand] = a; // remember our Tx pwr
  }
  if (m_PwrBandSetOK && tuneDrive && m_config.pwrBandTuneMemory()) {
    m_pwrBandTuneMemory[curBand] = a; // remember our Tune pwr
  }
  // Updating attenuation for tuning is done in stop_tuning
  if (m_tci_tx_audio) {
    sync_tci_tx_volume ();
  } else {
    Q_EMIT outAttenuationChanged (dBAttn);
  }
}

// IC8TEM-Claude (17/12, voce 459, verifica 451 punto 2; IC8TEM: «Cambia e spegni TX»): QSY da uno spot (ascolto largo,
// Telnet, tabella cluster). Con Abilita TX acceso si va sulla banda dello spot e Abilita TX si spegne (prima al periodo
// dopo partiva il messaggio vecchio sulla banda nuova); con un messaggio in aria Abilita TX si spegne, il periodo finisce
// e lo spot si prende appena il PTT e' giu' (se nel frattempo l'operatore non riaccende Abilita TX o il Tune); col Tune
// niente. Barra di stato e registro verboso dicono cosa e' successo. «apply» fa il QSY e scrive DX call, nota e il resto.
// Revisione avversaria: la TX in corso e' la stessa regola che rifiuta il QSY (nominal_qsy_locked: anche coda del PTT,
// PTT della radio non ancora giu', TX JTTY), altrimenti il QSY veniva rifiutato e nominativo e messaggi cambiavano
// lo stesso; Abilita TX si spegne come un Halt (m_nbmMaHalt), se no la Multi Answer lo riaccendeva sulla banda nuova;
// uno spot nuovo prende il posto di quello in attesa.
void MainWindow::nbmSpotQsy (QString const& source, QString const& what, std::function<void()> apply)
{
  using nbm::spotqsy::Action;
  if (m_nbmSpotTimer) m_nbmSpotTimer->stop ();
  m_nbmSpotPending = nullptr;
  auto const activity = rigFrequencyActivity ();
  bool const tuning = m_tune || activity.rigTune;
  bool const busy = RigFrequencyChangePolicy::nominal_qsy_locked (activity);
  auto const halt = [this] {if (m_auto) {auto_tx_mode (false); m_nbmHuntTxBlocked = m_nbmMaHalt = true;}};
  switch (nbm::spotqsy::decide (m_auto, busy, tuning))
    {
    case Action::Refuse:
      LOG_INFO (source.toStdString () << ": spot " << what.toStdString () << " non preso, Tune acceso");
      showStatusMessage (tr ("Spot %1 not taken: Tune is on").arg (what));
      return;
    case Action::Qsy:
      if (apply) apply ();
      return;
    case Action::QsyTxOff:
      halt ();
      LOG_INFO (source.toStdString () << ": spot " << what.toStdString () << " con Abilita TX acceso: Abilita TX spento, QSY");
      showStatusMessage (tr ("Spot %1: Enable Tx turned off before the QSY").arg (what));
      if (apply) apply ();
      return;
    case Action::AfterTx:
      break;
    }
  halt ();
  m_nbmSpotPending = std::move (apply);
  m_nbmSpotPendingWhat = what;
  m_nbmSpotPendingSinceMs = QDateTime::currentMSecsSinceEpoch ();
  LOG_INFO (source.toStdString () << ": spot " << what.toStdString ()
            << " con un messaggio in aria: Abilita TX spento, il periodo finisce, poi QSY");
  showStatusMessage (tr ("Spot %1: Enable Tx turned off; the message on air ends its period, then QSY").arg (what));
  if (!m_nbmSpotTimer)
    {
      m_nbmSpotTimer = new QTimer {this};
      m_nbmSpotTimer->setInterval (250);
      connect (m_nbmSpotTimer, &QTimer::timeout, this, [this] {
          using nbm::spotqsy::Pending;
          auto const now = rigFrequencyActivity ();
          bool const busy = RigFrequencyChangePolicy::nominal_qsy_locked (now);
          // il periodo piu' lungo dei modi con Abilita TX e' 300 s (FST4/FST4W): oltre, la TX non e' finita come doveva
          bool const timedOut = QDateTime::currentMSecsSinceEpoch () - m_nbmSpotPendingSinceMs > 330000;
          auto const step = nbm::spotqsy::pendingStep (m_auto, m_tune || now.rigTune, busy, timedOut);
          if (step == Pending::Wait) return;
          m_nbmSpotTimer->stop ();
          auto apply = std::move (m_nbmSpotPending);
          m_nbmSpotPending = nullptr;
          if (step == Pending::Drop)
            {
              LOG_INFO ("Spot " << m_nbmSpotPendingWhat.toStdString () << " lasciato: Abilita TX o Tune riaccesi, o TX non finita");
              return;
            }
          LOG_INFO ("Spot " << m_nbmSpotPendingWhat.toStdString () << ": TX finita, QSY");
          if (apply) apply ();
        });
    }
  m_nbmSpotTimer->start ();
}

// IC8TEM-Claude (17/12, voce 457): la guardia ALC (NbmAlcGuard.hpp) conta quanto ha abbassato Vol TX; il conto sta
// nel .ini (NBM/AlcDrop/<chiave>), cosi' riavvio, Tune e cambio di banda non le ridanno altri 6 dB. Un conto per ogni
// Vol TX che il programma tiene da parte (revisione): per banda solo con la memoria potenza TX per banda (senza, Vol TX
// e' uno solo e anche il conto: «tutte»), e a parte il Tune con la sua memoria potenza Tune («<banda>-Tune»).
void MainWindow::nbmAlcSyncBand ()
{
  auto band = operatingBandName ();
  if (band.isEmpty ()) band = QStringLiteral ("oob");
  if (m_tune && !m_footswitchPowerBypass && m_config.pwrBandTuneMemory ()) band += QStringLiteral ("-Tune");
  else if (!m_config.pwrBandTxMemory ()) band = QStringLiteral ("tutte");
  if (band == m_nbmAlcGuard.band ()) return;
  int const dropped = m_settings->value (QStringLiteral ("NBM/AlcDrop/") + band, 0).toInt ();
  m_nbmAlcGuard.setBand (band, dropped);
  m_nbmAlcDropSaved = m_nbmAlcGuard.dropped ();
}

void MainWindow::nbmAlcSaveDrop ()
{
  if (m_nbmAlcGuard.band ().isEmpty () || m_nbmAlcGuard.dropped () == m_nbmAlcDropSaved) return;
  m_nbmAlcDropSaved = m_nbmAlcGuard.dropped ();
  m_settings->setValue (QStringLiteral ("NBM/AlcDrop/") + m_nbmAlcGuard.band (), m_nbmAlcDropSaved);
}

void MainWindow::sync_tci_tx_volume (bool force)
{
  if (m_tci_tx_audio) {
    Q_EMIT m_config.transceiver_txvolume (ui->outAttenuation->value () / 10., force);
  }
}

void MainWindow::on_actionShort_list_of_add_on_prefixes_and_suffixes_triggered()
{
  if (!m_prefixes) {
    m_prefixes.reset (new HelpTextWindow {tr ("Prefixes")
                                            // IC8TEM-Claude (12/12, revisione delle unioni 1.10.0): con FreeType
                                            // "Courier" resta il font a punti COURE.FON (GDI lo cambiava in "Courier New")
                                            , Radio::HelpText::prefixes(), {"Courier New", 10}});
  }
  m_prefixes->showNormal();
  m_prefixes->raise ();
}

bool MainWindow::shortList(QString callsign) const
{
  int n=callsign.length();
  int i1=callsign.indexOf("/");
  Q_ASSERT(i1>0 and i1<n);
  QString t1=callsign.mid(0,i1);
  QString t2=callsign.mid(i1+1,n-i1-1);
  bool b=(m_pfx.contains(t1) or m_sfx.contains(t2));
  return b;
}

void MainWindow::pskSetLocal (QString const& rx_band)
{
  if (!m_config.spot_to_psk_reporter ()) return;

  // find the station row, if any, that matches the band we are on
  auto stations = m_config.stations ();
  auto matches = stations->match (stations->index (0, StationList::band_column)
                                  , Qt::DisplayRole
                                  , rx_band
                                  , 1
                                  , Qt::MatchExactly);
  QString antenna_description;
  if (!matches.isEmpty ()) {
    antenna_description = stations->index (matches.first ().row ()
                                           , StationList::description_column).data ().toString ();
  }
  // qDebug() << "To PSKreporter: local station details";
  QString rig_information = m_config.rig_name();
  if (rig_information == "None") rig_information = "No CAT control";
  if (rig_information == "Ham Radio Deluxe") rig_information = "N/A (HRD)";
  if (rig_information == "DX Lab Suite Commander") rig_information = "N/A (DXLab)";
  if (rig_information.contains("OmniRig")) rig_information = "N/A (OmniRig)";
  if (rig_information == "FLRig") rig_information = "N/A (FLRig)";
  if (rig_information.startsWith("TCI-client", Qt::CaseInsensitive) || rig_information.contains("TCI Cli")) rig_information = "N/A (TCI)";
  m_psk_Reporter.setLocalStation(m_config.my_callsign (), m_config.my_grid (), antenna_description, rig_information);
}

void MainWindow::transmitDisplay (bool transmitting)
{
  if (transmitting == m_transmitting) {
    if (transmitting) {
      ui->signal_meter_widget->setValue(0,0);
      if (m_monitoring && !ui->actionFull_Duplex_Mode->isChecked()) monitor (false);
      m_txing=true;
      QTimer::singleShot ((int(1000.0*m_TRperiod)), this, [=] {m_txing=false;});
      m_btxok=true;
    }

    auto QSY_allowed = !transmitting or m_config.tx_frequency_corrections_allowed () or
      !m_config.split_mode ();
    if (ui->cbHoldTxFreq->isChecked ()) {
      ui->TxFreqSpinBox->setEnabled (QSY_allowed);
      ui->pbT2R->setEnabled (QSY_allowed);
    }

    if (m_mode!="WSPR" and m_mode!="FST4W") {
      if(m_config.enable_VHF_features ()) {
        ui->TxFreqSpinBox->setEnabled (true);
      } else {
        ui->TxFreqSpinBox->setEnabled (QSY_allowed and !m_bFastMode);
        ui->pbR2T->setEnabled (QSY_allowed);
        ui->cbHoldTxFreq->setEnabled (QSY_allowed);
      }
    }

    // the following are always disallowed in transmit
    updateModeControlLock ();
  }
}

void MainWindow::on_sbFtol_valueChanged(int value)
{
  if (m_config.superFox() && m_specOp==SpecOp::HOUND && ui->sbFtol->value() > 100) {
    ui->sbFtol->setValue(100);
    return;
  }
  m_wideGraph->setTol (value);
  statusUpdate ();
  // save last used parameters
  QTimer::singleShot (200, this, [=] {
    if (m_mode=="FT8") m_settings->setValue ("Ftol_SF", ui->sbFtol->value());
    if (m_mode=="Q65") m_settings->setValue ("Ftol_Q65", ui->sbFtol->value());
    if (m_mode=="MSK144") m_settings->setValue ("Ftol_MSK144", ui->sbFtol->value());
    if (m_mode=="JT65") m_settings->setValue ("Ftol_JT65", ui->sbFtol->value ());
    if (m_mode=="JT4") m_settings->setValue ("Ftol_JT4", ui->sbFtol->value());
    if (m_mode=="JT9") m_settings->setValue ("Ftol_JT9", ui->sbFtol->value ());
  });
}

void::MainWindow::VHF_features_enabled(bool b)
{
  if(m_mode!="JT4" and m_mode!="JT65" and m_mode!="Q65") b=false;
  if(b and m_mode!="Q65" and (ui->actionInclude_averaging->isChecked() or
             ui->actionInclude_correlation->isChecked())) {
    ui->actionDeepestDecode->setChecked (true);
  }
  ui->actionInclude_averaging->setVisible (b);
  ui->actionInclude_correlation->setVisible (b && m_mode!="Q65");
  ui->actionMessage_averaging->setEnabled(b && (m_mode=="JT4" or m_mode=="JT65"));
  ui->actionEnable_AP_JT65->setVisible (b && m_mode=="JT65");

  if(!b && m_msgAvgWidget and (SpecOp::FOX != m_specOp) and !m_config.autoLog()) {
    if(m_msgAvgWidget->isVisible() and m_mode!="JT4" and m_mode!="JT9" and m_mode!="JT65") {
      m_msgAvgWidget->close();
    }
  }
}

// IC8TEM-Claude (10/12, voce 110 = resto della voce 10): periodo T/R proprio di FSK441 (15 o 30 s, per banda, chiavi
// TRPeriod_FSK441_2m / _6m / TRPeriod_FSK441), separato da MSK144. La radio resta in MSK144 e la casella T/R e' la stessa:
// passando a FSK441 si mette il periodo FSK441 della banda, tornando a MSK144 quello MSK144 della banda.
// IC8TEM-Claude (11/12, voce 178, difetto della voce 110: «Cambio banda coi tasti di banda: se la casella T/R cambia prima
// della frequenza, resta il periodo FSK441 della banda di prima»). Verificato nel codice: requestBandButtonFrequency mette
// il periodo MSK144 della banda nuova nella casella PRIMA di cambiare frequenza, on_sbTR_valueChanged lo riporta al
// periodo FSK441 della banda vecchia, e il ripristino MSK144 dopo 750 ms non corregge se il valore non cambia (es. 2 m
// FSK441 15 s -> 6 m FSK441 30 s: restava 15). Qui, a banda cambiata davvero, il periodo FSK441 della banda nuova
void MainWindow::nbmFsk441BandChanged (QString const& band)
{
  if (m_mode != "MSK144" || !m_nbmPing || m_nbmPing->msMode () != "FSK441") return;
  int const s = m_nbmFskTr.onBand (band);
  if (s <= 0) return;
  LOG_INFO ("FSK441: banda " << (band.isEmpty () ? QStringLiteral ("ignota") : band) << ", periodo T/R " << s << " s"
            << (ui->sbTR->value () != s ? QStringLiteral (" (la casella era a %1 s)").arg (ui->sbTR->value ()) : QString {}));
  if (ui->sbTR->value () != s) ui->sbTR->setValue (s);
}

void MainWindow::nbmFsk441TrModeChanged (QString const& msMode)
{
  nbmFsk441ModeQsy (msMode);   // IC8TEM-Claude (11/12, voce 178, proposta 7): 144,370 random di serie
  auto const band = nominalRxBand ();
  if (m_mode == "MSK144" && msMode == "FSK441")
    {
      if (m_nbmFskTr.active ()) return;
      for (auto const b : {"2m", "6m", "70cm"})
        m_nbmFskTr.setSaved (b, m_settings->value (nbm::fsk441rx::periodKey (b), 0).toInt ());
      int const s = m_nbmFskTr.enter (band);
      LOG_INFO ("FSK441: periodo T/R " << s << " s (" << (band.isEmpty () ? QStringLiteral ("banda ignota") : band)
                << ", MSK144 era " << ui->sbTR->value () << " s)");
      if (ui->sbTR->value () != s) ui->sbTR->setValue (s);
      return;
    }
  if (!m_nbmFskTr.active ()) return;
  m_nbmFskTr.leave ();
  if (m_mode != "MSK144") return;
  int const s = band == "2m" ? m_msk144_tr2 : (band == "6m" || band == "4m") ? m_msk144_tr6 : m_msk144_tr;
  LOG_INFO ("FSK441 lasciato per " << msMode << ": periodo T/R di MSK144 " << s << " s");
  if (ui->sbTR->value () != s) ui->sbTR->setValue (s);
}

void MainWindow::on_sbTR_valueChanged(int value)
{
  // IC8TEM-Claude (10/12, voce 110): in FSK441 la casella T/R la cambia solo l'operatore (15 o 30 s); i periodi MSK144
  // messi dal programma (cambio banda, ripristino del modo, tasti di banda) tornano al periodo FSK441 della banda
  if (m_nbmFskTr.active () && m_mode == "MSK144" && m_nbmPing && m_nbmPing->msMode () == "FSK441")
    {
      bool const user = ui->sbTR->hasFocus ();
      int const want = m_nbmFskTr.onValue (value, nominalRxBand (), user);
      if (want != value)
        {
          LOG_INFO ("FSK441: periodo T/R " << value << " s " << (user ? "scelto" : "messo dal programma")
                    << " -> " << want << " s");
          ui->sbTR->setValue (want);
          return;
        }
    }
  if (value != m_TRperiod) endQsoRepeat (QsoRepeatEnd::Superseded);
  //  if(!m_bFastMode and n>m_nSubMode) m_MinW=m_nSubMode;
  if(m_bFastMode or m_mode=="FreqCal" or m_mode=="FST4" or m_mode=="FST4W" or m_mode=="Q65") {
    m_TRperiod = value;
    if (m_mode == "FST4" || m_mode == "FST4W" || m_mode=="Q65")
      {
        if (m_TRperiod < 60)
          {
            ui->lh_decodes_headings_label->setText("  UTC   dB   DT Freq    " + tr ("Message"));
            if (m_mode != "FST4W")
              {
                ui->rh_decodes_headings_label->setText("  UTC   dB   DT Freq    " + tr ("Message"));
              }
          }
        else
          {
            ui->lh_decodes_headings_label->setText("UTC   dB   DT Freq    " + tr ("Message"));
            if (m_mode != "FST4W")
              {
                ui->rh_decodes_headings_label->setText("UTC   dB   DT Freq    " + tr ("Message"));
              }
          }

       if ("Q65" == m_mode)
         {
         switch (value)
             {
              case 15: ui->sbSubmode->setMaximum (2); break;
              case 30: ui->sbSubmode->setMaximum (3); break;
              case 120: ui->sbSubmode->setMaximum (5); break;
              default: ui->sbSubmode->setMaximum (4); break;
              }
          }
       }
    m_fastGraph->setTRPeriod (value);
    if (!m_modeSetupActive && (m_tci_audio || m_tci_tx_audio) && !operatingBand ().isEmpty ())
      Q_EMIT m_config.transceiver_period(m_TRperiod);
    if (!m_tci_tx_audio) m_modulator->setTRPeriod(m_TRperiod); // TODO - not thread safe
    if (!m_tci_audio) m_detector->setTRPeriod(m_TRperiod); // marshals to the audio thread
    m_wideGraph->setPeriod (value, m_nsps);
    progressBar.setMaximum (value);
  }
  //  if(m_transmitting) on_stopTxButton_clicked();      //### Is this needed or desirable? ###
  if (m_mode=="FST4") chk_FST4_freq_range();
  on_sbSubmode_valueChanged(ui->sbSubmode->value());
  if (!m_modeSetupActive) synchronizeOperatingBandState (FrequencyChangeIntent::Observation);
  statusUpdate ();
  check_button_color();
  if (!programStart) QTimer::singleShot (1000, this, [=] {
    if (m_mode=="Q65") m_settings->setValue ("TRPeriod_Q65", ui->sbTR->value ());
    if (m_mode=="MSK144" && m_nbmFskTr.active () && m_nbmPing && m_nbmPing->msMode () == "FSK441") {
      // IC8TEM-Claude (10/12, voce 110): in FSK441 si salva il periodo FSK441 e non si tocca quello MSK144
      auto const band = nominalRxBand ();
      m_settings->setValue (nbm::fsk441rx::periodKey (band), m_nbmFskTr.saved (band));
    } else if (m_mode=="MSK144") {
      if (nominalRxBand ()=="2m") {
        m_msk144_tr2=ui->sbTR->value ();
        m_settings->setValue ("TRPeriod_MSK144_2m", ui->sbTR->value ());
      } else if (nominalRxBand ()=="6m" or nominalRxBand ()=="4m") {
        m_msk144_tr6=ui->sbTR->value ();
        m_settings->setValue ("TRPeriod_MSK144_6m", ui->sbTR->value ());
      } else {
        m_msk144_tr=ui->sbTR->value ();
        m_settings->setValue ("TRPeriod_MSK144", ui->sbTR->value ());
      }
    }
    if (m_mode=="FST4") m_settings->setValue ("TRPeriod_FST4", ui->sbTR->value ());
    if (m_mode=="JT9") m_settings->setValue ("TRPeriod", ui->sbTR->value ());
  });
}

void MainWindow::on_sbTR_FST4W_valueChanged(int value)
{
  on_sbTR_valueChanged(value);
  if (m_mode == "FST4W")
    {
      if (m_beaconTxController.active ())
        {
          processBeaconActions (m_beaconTxController.setPeriod (
            qRound64 (1000.0 * m_TRperiod)));
        }
      else
        {
          enterBeaconMode ();
        }
    }
}

QChar MainWindow::current_submode () const
{
  QChar submode {0};
  if (m_mode.contains (QRegularExpression {R"(^(JT65|JT9|JT4|Q65)$)"})
      && (nbmJt65Vhf () || "JT4" == m_mode || "Q65" == m_mode))   // voce 148: JT65 B/C anche senza VHF
    {
      submode = m_nSubMode + 65;
    }
  return submode;
}

void MainWindow::on_sbSubmode_valueChanged(int n)
{
  m_nSubMode=n;
  m_wideGraph->setSubMode(m_nSubMode);
  auto submode = current_submode ();
  if (submode != QChar::Null) {
    QString t{m_mode + " " + submode};
    if(m_mode=="Q65") t=m_mode + "-" + QString::number(m_TRperiod) + submode;
    mode_label.setText (t);
  } else {
    mode_label.setText (m_mode);
  }
  if(m_mode=="Q65") {
    if(((m_nSubMode==5 && m_TRperiod==120.0) || (m_nSubMode==4 && m_TRperiod==60.0) || (m_nSubMode==3 && m_TRperiod==30.0) ||
        (m_nSubMode==2 && m_TRperiod==15.0)) && abs(ui->TxFreqSpinBox->value() - 700) > 15) {
      ui->TxFreqSpinBox->setStyleSheet("QSpinBox{background-color:red; color:white}");
    } else {
      ui->TxFreqSpinBox->setStyleSheet("");
    }
  }
  if(m_mode=="JT9") {
    if(m_nSubMode<4) {
      ui->cbFast9->setChecked(false);
      on_cbFast9_clicked(false);
      ui->cbFast9->setEnabled(false);
      setTrPeriodVisible(false);
      m_TRperiod=60.0;
    } else {
      if(!blocked) ui->cbFast9->setEnabled(true);
    }
    setTrPeriodVisible(m_bFast9);
    if(m_bFast9) ui->TxFreqSpinBox->setValue(700);
  }
  if(m_transmitting and m_bFast9 and m_nSubMode>=4) transmit (99.0);
  if (m_mode == "JT65") VHF_features_enabled (nbmJt65Vhf ());   // voce 148: medie e AP del JT65 VHF anche con B/C
  if (m_mode !="Q65") ui->TxFreqSpinBox->setStyleSheet("");
  statusUpdate ();
  check_button_color();
  // save last used parameters
  QTimer::singleShot (200, this, [=] {
    if (m_mode=="Q65") m_settings->setValue("SubMode_Q65",ui->sbSubmode->value());
    if (m_mode=="JT65") m_settings->setValue("SubMode_JT65",ui->sbSubmode->value());
    if (m_mode=="JT4") m_settings->setValue("SubMode_JT4",ui->sbSubmode->value());
    if (m_mode=="JT9") m_settings->setValue("SubMode",ui->sbSubmode->value());
  });
}


void MainWindow::on_cbSendMsg_toggled(bool b)
{
  if (!(m_config.superFox() && m_specOp==SpecOp::FOX))
    return; // don't do anything with slot values unless SuperFox mode
  if(b) {
    ui->sbNslots->setValue(2);
    m_Nslots=2;
  } else {
    ui->sbNslots->setValue(5);
    m_Nslots=5;
  }
}

void MainWindow::on_cbShMsgs_toggled(bool b)
{
  ui->cbTx6->setEnabled(b);
  m_bShMsgs=b;
  if (m_mode == "JT65") VHF_features_enabled (nbmJt65Vhf ());   // voce 148
  if(b) ui->cbSWL->setChecked(false);
  if(m_bShMsgs and (m_mode=="MSK144")) ui->rptSpinBox->setValue(1);
  int it0=itone[0];
  int ntx=m_ntx;
  m_lastCallsign.clear ();      // ensure Tx5 gets updated
  genStdMsgs(m_rpt);
  itone[0]=it0;
  if(ntx==1) ui->txrb1->setChecked(true);
  if(ntx==2) ui->txrb2->setChecked(true);
  if(ntx==3) ui->txrb3->setChecked(true);
  if(ntx==4) ui->txrb4->setChecked(true);
  if(ntx==5) ui->txrb5->setChecked(true);
  if(ntx==6) ui->txrb6->setChecked(true);
  QTimer::singleShot (200, this, [=] {
    if(m_mode=="MSK144") m_settings->setValue("ShMsgs_MSK144",m_bShMsgs);
    if(m_mode=="Q65") m_settings->setValue("ShMsgs_Q65",m_bShMsgs);
    if(m_mode=="JT65") m_settings->setValue("ShMsgs_JT65",m_bShMsgs);
    if(m_mode=="JT4") m_settings->setValue("ShMsgs_JT4",m_bShMsgs);
  });
}

void MainWindow::on_cbSWL_toggled(bool b)
{
  if(b) ui->cbShMsgs->setChecked(false);
}

void MainWindow::on_cbTx6_toggled(bool)
{
  genCQMsg ();
}

void MainWindow::on_rbFixedTone_toggled(bool b)
{
  ui->leEchoMessage->setEnabled(!b);
  ui->sbToneSpacing->setEnabled(!b);
}

void MainWindow::on_rbEchoMessage_toggled(bool b)
{
  ui->sbToneSpacing->setEnabled(b);
}

void MainWindow::on_rbEchoCW_toggled(bool b)
{
  ui->sbToneSpacing->setEnabled(!b);
}

void MainWindow::on_leEchoMessage_textChanged()
{
  QString t=ui->leEchoMessage->text().toUpper();
  ui->leEchoMessage->setText(t);
}


// Takes a decoded CQ line and sets it up for reply
void MainWindow::replyToCQ (QTime time, qint32 snr, float delta_time, quint32 delta_frequency
                            , QString const& mode, QString const& message_text
                            , bool low_confidence, quint8 modifiers)
{
  QScopedValueRollback<bool> selectionContext {m_bDoubleClicked, false};
  auto const& time_string = time.toString ("~" == mode || "&" == mode || "+" == mode
                                           || (m_TRperiod < 60. && ("`" == mode || ":" == mode))
                                           ? "hhmmss" : "hhmm");
  // IC8TEM-Claude (16/12, voce 450, IC8TEM: «Segnale remoto nell'UDP»): Reply su una riga «solo S» di un ricevitore
  // lontano fermato come la risposta automatica
  if (nbmDivRefuseUdpReply (time_string, message_text)) return;
  auto message_line = QString {"%1 %2 %3 %4 %5 %6"}
    .arg (time_string)
    .arg (snr, 3)
    .arg (delta_time, 4, 'f', 1)
    .arg (delta_frequency, 4)
    .arg (mode, -2)
    .arg (message_text);
  if (m_config.udpWindowToFront ())
    {
      show ();
      raise ();
      activateWindow ();
    }
  if (m_config.udpWindowRestore () && isMinimized ())
    {
      showNormal ();
      raise ();
    }
  auto const fields = parseDecodedMessage(message_text);
  if (fields.cq || fields.destination == "QRZ" || fields.exchange == "73"
      || fields.exchange == "RR73" || ui->cbHoldTxFreq->isChecked ()) {
    // a message we are willing to accept and auto reply to
    m_bDoubleClicked = true;
    }
  DecodedText message {message_line};
  Qt::KeyboardModifiers kbmod {modifiers << 24};
  auto const snapshot = qsoReactionSnapshot (kbmod, DecodedMessageReaction::SelectionOrigin::Udp);
  auto const plan = DecodedMessageReaction::planProcessMessage (message, snapshot);
  if (plan.disposition == DecodedMessageReaction::ReactionDisposition::Reacted)
    setBestSPArmed (false);
  // IC8TEM-Claude (12/12, voce 396, revisione della sera): dopo uno stop per ROS alta un programma esterno non riaccende
  // la TX (la rifiuta canEnableAutoTx, origine Automatic), ma il nominativo si seleziona lo stesso: il testo lo dice e
  // compare solo quando il Reply viene davvero eseguito
  if (nbmSwrTxBlocked () && plan.disposition == DecodedMessageReaction::ReactionDisposition::Reacted)
    {
      LOG_WARN ("UDP Reply: nominativo selezionato, TX bloccata per ROS alta, resta spenta finche' l'operatore non preme"
                " Abilita TX (messaggio \"" << message_text.trimmed () << "\")");
      showStatusMessage (tr ("UDP reply: call selected, TX stays off (stopped for high SWR), press Enable Tx to resume"));
    }
  if (plan.disposition != DecodedMessageReaction::ReactionDisposition::Reacted)
    {
      LOG_DEBUG ("UDP Reply refused: " << plan.reason
                 << " time: " << time.toString ("hh:mm:ss.zzz") << " snr: " << snr
                 << " dt: " << delta_time << " df: " << delta_frequency
                 << " mode: " << mode << " message: \"" << message_text << '"'
                 << " low confidence: " << low_confidence << " modifiers: " << unsigned (modifiers));
    }
  applyQsoReactionPlan (plan, message);
  tx_watchdog (false);
  QApplication::alert (this);
}

void MainWindow::locationChange (QString const& location)
{
  QString grid {location.trimmed ()};
  int len;

  // string 6 chars or fewer, interpret as a grid, or use with a 'GRID:' prefix
  if (grid.size () > 6) {
    if (grid.toUpper ().startsWith ("GRID:")) {
      grid = grid.mid (5).trimmed ();
    }
    else {
      // TODO - support any other formats, e.g. latlong? Or have that conversion done external to wsjtx
      return;
    }
  }
  if (MaidenheadLocatorValidator::Acceptable == MaidenheadLocatorValidator ().validate (grid, len)) {
//    qDebug() << "locationChange: Grid supplied is " << grid;
    if (m_config.my_grid () != grid) {
      m_config.set_location (grid);
      genStdMsgs (m_rpt, false);
      pskSetLocal (nominalRxBand ());
      statusUpdate ();
    }
  } else {
    qDebug() << "locationChange: Invalid grid " << grid;
  }
}

void MainWindow::replayDecodes ()
{
  // we accept this request even if the setting to accept UDP requests
  // is not checked

  if (!m_messageClient->begin_replay ())
    {
      return;
    }

  // attempt to parse the decoded text
  for (QTextBlock block = ui->decodedTextBrowser->document ()->firstBlock (); block.isValid (); block = block.next ())
    {
      auto message = block.text ();
      message = message.left (message.indexOf (QChar::Nbsp)); // discard
                                                              // any
                                                              // appended info
      if (message.size() >= 4 && message.left (4) != "----")
        {
          auto const& parts = message.split (' ', SkipEmptyParts);
          if (parts.size () >= 5 && parts[3].contains ('.')) {
            postWSPRDecode (false, parts);
          } else {
            postDecode (false, message);
          }
      }
  }
  statusChanged ();
  m_messageClient->end_replay ();
}

void MainWindow::postDecode (bool is_new, QString const& message)
{
  if (no_decodes_to_UDP) return;  // Don't send decoded messages to messageClient after a band change
  if (filtered) return;           // Don't send filtered messages to messageClient
  if (message.contains("$VERIFY$")) return;   // Don't send SuperFox OTP messages to messageClient
  // IC8TEM-Claude (4/12, da JTDX): filtri sulle decodifiche mandate agli altri programmi
  if (m_config.udp_no_low_confidence () || m_config.udp_cq_and_me_only ())
    {
      DecodedText const d {message};
      if (m_config.udp_no_low_confidence () && d.isLowConfidence ()) return;
      if (m_config.udp_cq_and_me_only ())
        {
          auto const words = d.message ().split (' ', SkipEmptyParts);
          auto const my = m_config.my_callsign ();
          bool const cq = !words.isEmpty () && (words.front ().startsWith ("CQ") || words.front () == "QRZ");
          bool const toMe = !my.isEmpty () && (' ' + d.message () + ' ').contains (' ' + my + ' ');
          if (!cq && !toMe) return;
        }
    }
  auto const& decode = message.trimmed ();
  auto const& parts = decode.left (22).split (' ', SkipEmptyParts);
  if (parts.size () >= 5)
    {
      auto has_seconds = parts[0].size () > 4;
      m_messageClient->decode (is_new
                               , QTime::fromString (parts[0], has_seconds ? "hhmmss" : "hhmm")
                               , parts[1].toInt ()
                               , parts[2].toFloat (), parts[3].toUInt (), parts[4]
                               , decode.mid (has_seconds ? 24 : 22)
                               , QChar {'?'} == decode.mid (has_seconds ? 24 + 36 : 22 + 36, 1)
                               , m_diskData);
    }
}

void MainWindow::postWSPRDecode (bool is_new, QStringList parts)
{
  if (parts.size () < 8)
    {
      parts.insert (6, "");
    }
  m_messageClient->WSPR_decode (is_new, QTime::fromString (parts[0], "hhmm"), parts[1].toInt ()
                                , parts[2].toFloat (), Radio::frequency (parts[3].toFloat (), 6)
                                , parts[4].toInt (), parts[5], parts[6], parts[7].toInt ()
                                , m_diskData);
}

void MainWindow::networkError (QString const& e)
{
  // IC8TEM-Claude (7/12, voce 30, IC8TEM: «errori di rete nel riquadro Stato … mai un popup a ogni invio»):
  // prima una finestra modale Riprova/Annulla a ogni errore UDP; ora la riga Rete del riquadro Stato, con
  // «Riconnetti» (stessa ricerca del server di prima)
  nbmNetProblem (QStringLiteral ("UDP %1:%2").arg (m_config.udp_server_name ()).arg (m_config.udp_server_port ()), e);
}

void MainWindow::on_syncSpinBox_valueChanged(int n)
{
  m_minSync=n;
}

void MainWindow::p1ReadFromStdout()                        //p1readFromStdout
{
  QString t1;
  while(p1.canReadLine()) {
    QString t(p1.readLine());
    if(ui->cbNoOwnCall->isChecked()) {
      if(t.contains(" " + m_config.my_callsign() + " ")) continue;
      if(t.contains(" <" + m_config.my_callsign() + "> ")) continue;
    }
    if(t.indexOf("<DecodeFinished>") >= 0) {
      m_bDecoded = m_nWSPRdecodes > 0;
      if(!m_diskData) {
        WSPR_history(m_dialFreqRxWSPR, m_nWSPRdecodes);
        if(m_nWSPRdecodes==0 and ui->band_hopping_group_box->isChecked()) {
          t = " " + tr ("Receiving") + " " + m_mode + " ----------------------- " +
              m_config.bands ()->find (m_dialFreqRxWSPR);
          t=beacon_start_time (-m_TRperiod / 2) + ' ' + t.rightJustified (66, '-');
          ui->decodedTextBrowser->insertText(t);
        }
        killFileTimer.start (45*1000); //Kill in 45s (for slow modes)
      }
      ndecodes_label.setText(QString::number(m_nWSPRdecodes));
      m_nWSPRdecodes=0;
      ui->DecodeButton->setChecked (false);
      if(m_uploadWSPRSpots && m_config.is_transceiver_online()) { // need working rig control
#if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
        uploadTimer.start(QRandomGenerator::global ()->bounded (0, 20000)); // Upload delay
#else
        uploadTimer.start(20000 * qrand()/((double)RAND_MAX + 1.0)); // Upload delay
#endif
      } else {
        QFile f {QDir::toNativeSeparators (m_config.writeable_data_dir ().absoluteFilePath ("wspr_spots.txt"))};
        if (f.exists ()) f.remove ();
      }
      m_RxLog=0;
      m_startAnother=m_loopall;
      endDecode (DecodeOwner::Wsprd);
    } else {
      int n=t.length();
      t=t.mid(0,n-2) + "                                                  ";
      t.remove(QRegExp("\\s+$"));
      QStringList rxFields = t.split(QRegExp("\\s+"));
      QString rxLine;
      QString grid="";
      if ( rxFields.count() == 8 ) {
          rxLine = QString("%1 %2 %3 %4 %5   %6  %7  %8")
                  .arg(rxFields.at(0), 4)
                  .arg(rxFields.at(1), 4)
                  .arg(rxFields.at(2), 5)
                  .arg(rxFields.at(3), 11)
                  .arg(rxFields.at(4), 4)
                  .arg(rxFields.at(5).leftJustified (12))
                  .arg(rxFields.at(6), -6)
                  .arg(rxFields.at(7), 3);
          postWSPRDecode (true, rxFields);
          grid = rxFields.at(6);
      } else if ( rxFields.count() == 7 ) { // Type 2 message
          rxLine = QString("%1 %2 %3 %4 %5   %6  %7  %8")
                  .arg(rxFields.at(0), 4)
                  .arg(rxFields.at(1), 4)
                  .arg(rxFields.at(2), 5)
                  .arg(rxFields.at(3), 11)
                  .arg(rxFields.at(4), 4)
                  .arg(rxFields.at(5).leftJustified (12))
                  .arg("", -6)
                  .arg(rxFields.at(6), 3);
          postWSPRDecode (true, rxFields);
      } else {
          rxLine = t;
      }
      if(grid!="") {
        double utch=0.0;
        int nAz,nEl,nDmiles,nDkm,nHotAz,nHotABetter;
        azdist_(const_cast <char *> ((m_config.my_grid () + "      ").left (6).toLatin1 ().constData ()),
                const_cast <char *> ((grid + "      ").left (6).toLatin1 ().constData ()),&utch,
                &nAz,&nEl,&nDmiles,&nDkm,&nHotAz,&nHotABetter,(FCL)6,(FCL)6);
        QString t1;
        if(m_config.miles()) {
          t1 = t1.asprintf("%7d",nDmiles);
        } else {
          t1 = t1.asprintf("%7d",nDkm);
        }
        rxLine += t1;
        rxLine += QString {"%1"}.arg (nAz, 5);   // NBMODES: azimut, come nel bozzetto WSPR
      }

      if (rxLine.left (4) != m_tBlankLine) {
        ui->decodedTextBrowser->new_period ();
        if (m_config.insert_blank ()) {
          QString band;
          Frequency f=1000000.0*rxFields.at(3).toDouble()+0.5;
          band = ' ' + m_config.bands ()->find (f);
          m_dateTimeSeqStart = qt_truncate_date_time_to (QDateTime::currentDateTimeUtc (), m_TRperiod * 1.e3);
          if (ui->actionUse_Dark_Style->isChecked()) {
            if (m_config.detailed_blank()) {
              if (m_config.DXCC()) {
                ui->decodedTextBrowser->insertText(("------------ " + m_dateTimeSeqStart.toString("yyyy-MM-dd - hh:mm:ss' UTC - '") + band + " - " + m_mode + " --------------"), "#a2a2a2", "#000000");
              } else {
                ui->decodedTextBrowser->insertText(("------------ " + m_dateTimeSeqStart.toString("yyyy-MM-dd - hh:mm:ss' UTC - '") + band + " - " + m_mode), "#a2a2a2", "#000000");
              }
            } else {
              ui->decodedTextBrowser->insertText(band.rightJustified(71, '-'), "#a2a2a2", "#000000");
            }
          } else {
            if (m_config.detailed_blank()) {
              if (m_config.DXCC()) {
                ui->decodedTextBrowser->insertLineSpacer ("------------ " + m_dateTimeSeqStart.toString("yyyy-MM-dd - hh:mm:ss' UTC - '") + band + " - " + m_mode + " --------------");
              } else {
                ui->decodedTextBrowser->insertLineSpacer ("------------ " + m_dateTimeSeqStart.toString("yyyy-MM-dd - hh:mm:ss' UTC - '") + band + " - " + m_mode);
              }
            } else {
              ui->decodedTextBrowser->insertLineSpacer (band.rightJustified  (71, '-'));
            }
          }
        }
        m_tBlankLine = rxLine.left(4);
      }
      m_nWSPRdecodes += 1;
      {
        // NBMODES (bozzetto WSPR): nuovo quadrato, nuovo DXCC, record di distanza, gia' ricevuto
        QColor bg, fg;
        bool strike {false}, bold {false};
        rxLine = nbmWsprSpotLine (rxFields, rxLine, &bg, &fg, &strike, &bold);
        ui->decodedTextBrowser->nbmNextLineStyle (strike, bold);
        ui->decodedTextBrowser->insertText(rxLine, bg, fg);
      }
    }
  if(m_position != 0) ui->decodedTextBrowser->horizontalScrollBar()->setValue(m_position);
  }
}

QString MainWindow::beacon_start_time (int n)
{
  auto bt = qt_truncate_date_time_to (QDateTime::currentDateTimeUtc ().addSecs (n), m_TRperiod * 1.e3);
  if (m_TRperiod < 60.)
    {
      return bt.toString ("HHmmss");
    }
  else
    {
      return bt.toString ("HHmm");
    }
}

void MainWindow::WSPR_history(Frequency dialFreq, int ndecodes)
{
  QDateTime t=QDateTime::currentDateTimeUtc().addSecs(-60);
  QString t1=t.toString("yyMMdd");
  QString t2=beacon_start_time (-m_TRperiod / 2);
  QString t3;
  t3 = t3.asprintf("%13.6f",0.000001*dialFreq);
  if(ndecodes<0) {
    t1=t1 + " " + t2 + t3 + "  T";
  } else {
    QString t4;
    t4 = t4.asprintf("%4d",ndecodes);
    t1=t1 + " " + t2 + t3 + "  R" + t4;
  }
  QFile f {m_config.writeable_data_dir ().absoluteFilePath ("WSPR_history.txt")};
  if (f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append)) {
    QTextStream out(&f);
    out << t1
#if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
        << Qt::endl
#else
        << endl
#endif
      ;
    f.close();
  } else {
    MessageBox::warning_message (this, tr ("File Error")
                                 , tr ("Cannot open \"%1\" for append: %2")
                                 .arg (f.fileName ()).arg (f.errorString ()));
  }
}

void MainWindow::uploadWSPRSpots (bool direct_post, QString const& decode_text)
{
  // do not spot if disabled, replays, or if rig control not working
  if(!m_uploadWSPRSpots || m_diskData || !m_config.is_transceiver_online ()) return;
  QString rfreq = QString("%1").arg((m_dialFreqRxWSPR + 1500) / 1e6, 0, 'f', 6);
  QString tfreq = QString("%1").arg((m_dialFreqRxWSPR +
                        ui->TxFreqSpinBox->value()) / 1e6, 0, 'f', 6);
  auto pct = QString::number (ui->autoButton->isChecked () ? ui->sbTxPercent->value () : 0);
  if (direct_post)
    {
      // Queue an FST4W spot, or flush queued FST4W spots after the decode cycle.
      wsprNet->post (m_config.my_callsign (), m_config.my_grid (), rfreq, tfreq,
                     m_mode, m_TRperiod, pct,
                     QString::number (m_dBm), version (), decode_text);
    }
  else
    {
      // queues spots for each decode in wspr_spots.txt
      wsprNet->upload (m_config.my_callsign (), m_config.my_grid (), rfreq, tfreq,
                       m_mode, m_TRperiod, pct,
                       QString::number (m_dBm), version (),
                       m_config.writeable_data_dir ().absoluteFilePath ("wspr_spots.txt"));
    }
}

void MainWindow::uploadResponse(QString const& response)
{
  if (response != "done") {
    qDebug () << "WSPRnet.org status:" << response;
  }
}

void MainWindow::on_TxPowerComboBox_currentIndexChanged(int index)
{
  m_dBm = ui->TxPowerComboBox->itemData (index).toInt ();
}

void MainWindow::on_cbUploadWSPR_Spots_toggled(bool b)
{
  m_uploadWSPRSpots=b;
}

void MainWindow::on_WSPRfreqSpinBox_valueChanged(int n)
{
  ui->TxFreqSpinBox->setValue(n);
}

void MainWindow::on_sbFST4W_RxFreq_valueChanged(int n)
{
  m_wideGraph->setRxFreq(n);
  statusUpdate ();
}

void MainWindow::on_sbFST4W_FTol_valueChanged(int n)
{
  ui->sbFST4W_RxFreq->setSingleStep(n);
  m_wideGraph->setTol(n);
  statusUpdate ();
}


BeaconTx::RoundRobinPolicy MainWindow::beaconRoundRobinPolicy () const
{
  if (m_mode != "FST4W") return BeaconTx::RoundRobinPolicy::random ();
  return configuredRoundRobinPolicy ();
}

BeaconTx::RoundRobinPolicy MainWindow::configuredRoundRobinPolicy () const
{
  return RoundRobinSelection::policy (*ui->RoundRobin);
}

void MainWindow::enterBeaconMode ()
{
  processBeaconActions (m_beaconTxController.enterMode (
    qRound64 (1000.0 * m_TRperiod), beaconRoundRobinPolicy ()));
  m_beaconTxController.setAutoEnabled (m_auto, false);
  processBeaconActions (m_beaconTxController.setTxNext (
    ui->pbTxNext->isEnabled () && ui->pbTxNext->isChecked ()));
}

BeaconTx::ScheduleProposal MainWindow::beaconScheduleProposal ()
{
  auto const bandHopping = m_config.is_transceiver_online ()
    && !m_config.is_dummy_rig () && ui->band_hopping_group_box->isChecked ();
  if (bandHopping)
    {
      BeaconTx::ScheduleProposal proposal;
      auto const hop = m_WSPR_band_hopping.next_hop (m_auto);
      proposal.disposition = hop.tx_next_
        ? BeaconTx::Disposition::Transmit : BeaconTx::Disposition::Receive;
      proposal.source = BeaconTx::PlanSource::BandHop;
      proposal.hasHoppingProposal = true;
      proposal.hopping.frequenciesIndex = hop.frequencies_index_;
      proposal.hopping.tuneRequired = hop.tune_required_;
      proposal.hopping.periodName = hop.period_name_.toStdString ();
      return proposal;
    }
  BeaconTx::ScheduleProposal proposal;
  proposal.disposition = m_WSPR_band_hopping.next_is_tx (m_mode=="FST4W")
    ? BeaconTx::Disposition::Transmit : BeaconTx::Disposition::Receive;
  proposal.source = BeaconTx::PlanSource::Percentage;
  return proposal;
}

bool MainWindow::applyBeaconBandChange (BeaconTx::HoppingProposal const& proposal)
{
  band_hopping_label.setText (QString::fromStdString (proposal.periodName));
  if (proposal.frequenciesIndex < 0) return true;
  if (!nominalFrequencyChangeAllowed (FrequencyRequestOrigin::Automatic)) return false;

  Frequency frequency;
  if (!workingFrequencyAt (proposal.frequenciesIndex, frequency)) return false;
  ui->bandComboBox->setCurrentIndex (proposal.frequenciesIndex);
  if (!requestBandChange (frequency, FrequencyRequestOrigin::Automatic)) return false;

  setXIT (ui->TxFreqSpinBox->value ());
  m_wideGraph->setRxBand (m_config.bands ()->find (frequency));
  auto band = m_config.bands ()->find (m_operatingFrequency.rx ()).remove ('m');
#if defined(Q_OS_WIN)
  p3.start("CMD", QStringList {"/C", "user_hardware", band});
#else
  p3.start("/bin/sh", QStringList {"-c", "user_hardware \"$1\"", "sh", band});
#endif
  return true;
}

// Applies controller intents at the UI/rig boundary. Follow-up actions are
// appended so each external result re-enters the controller before another
// effect is applied.
void MainWindow::processBeaconActions (BeaconTx::Controller::Actions actions)
{
  for (std::size_t index = 0; index < actions.size (); ++index)
    {
      auto const action = actions[index];
      BeaconTx::Controller::Actions followup;
      switch (action.kind)
        {
        case BeaconTx::ActionKind::SetTransmitWindow:
          m_bTxTime = action.enabled;
          break;
        case BeaconTx::ActionKind::RequestScheduleProposal:
          followup = m_beaconTxController.proposalDelivered (
            action.planId, beaconScheduleProposal ());
          break;
        case BeaconTx::ActionKind::ApplyBandChange:
          followup = m_beaconTxController.bandChangeOutcome (
            action.planId, applyBeaconBandChange (action.hopping));
          break;
        case BeaconTx::ActionKind::StartAutomaticTune:
          if (m_config.radio_mode_yielded ()) break;
          followup = m_beaconTxController.tuneStarted (
            BeaconTx::TuneKind::Automatic, action.planId);
          if (m_beaconTxController.tuneKind () == BeaconTx::TuneKind::Automatic
              && m_beaconTxController.tunePlanId () == action.planId)
            {
              setTuneEnabled (true, TxControlOrigin::Automatic);
              tuneATU_Timer.start (2500);
            }
          break;
        case BeaconTx::ActionKind::RestoreAuto:
          {
            if (m_config.radio_mode_yielded ()) break;
            if (m_config.rig_listen_only ()) break;   // voce 485: radio di un altro NBMODES, Abilita TX resta spento
            QSignalBlocker const blocker {ui->autoButton};
            ui->autoButton->setChecked (true);
            m_auto = true;
          }
          break;
        case BeaconTx::ActionKind::ClearTxNextUi:
          {
            QSignalBlocker const blocker {ui->pbTxNext};
            ui->pbTxNext->setChecked (false);
          }
          break;
        case BeaconTx::ActionKind::RecordBeaconTransmission:
          WSPR_history (m_operatingFrequency.rx (), -1);
          m_wideGraph->setWSPRtransmitted ();
          break;
        }
      actions.insert (actions.end (), followup.begin (), followup.end ());
    }
}

void MainWindow::astroUpdate ()
{
  if (m_astroWidget) {
    // no Doppler correction while CTRL pressed allows manual tuning
    if (Qt::ControlModifier & QApplication::queryKeyboardModifiers ()) return;
    if (m_tci && (operatingBand ().isEmpty ())) {
      qDebug() << "TCI Mode and OOB so rig-frequency correction is skipped\n";
      return;
    }

    auto correction = m_astroWidget->astroUpdate(QDateTime::currentDateTimeUtc (),
         m_config.my_grid(), m_hisGrid, m_config.has_precise_home_coordinates (),
         m_config.home_latitude (), m_config.home_longitude (),
         m_operatingFrequency.rx (),"Echo" == m_mode,
         m_transmitting,m_auto,!m_config.tx_frequency_corrections_allowed (),m_TRperiod);
    m_fDop=correction.dop;
    m_fSpread=correction.width;
    m_tEcho=correction.techo;

    bool const audioCorrectionAllowed = !m_transmitting || m_config.tx_frequency_corrections_allowed ();
    if (!m_astroWidget->doppler_tracking() or m_astroWidget->DopplerMethod()==0) {
      // We are not using RF Doppler correction
      if (audioCorrectionAllowed) m_fAudioShift=m_fDop;
      if (audioCorrectionAllowed) m_echoAudioOffset = qRound (correction.dop00);
      m_nbmDopplerHold.reset ();
      nbmSetDesiredCorrection (0, 0);
      reapplyCurrentRigFrequencyCorrection ();
      return;
    } else if (m_astroWidget->DopplerMethod()==10) {  // else if added for enableShift fx
      // We are not using RF Doppler correction
      if (audioCorrectionAllowed) m_fAudioShift=m_fDop;
    }

    if ((m_monitoring || m_transmitting)
        && m_operatingFrequency.rx () >= 21000000          // No Doppler correction below 15m
        && m_config.split_mode ())            // Doppler correcion needs split mode
      {
        // adjust for rig resolution (voce 27: negativi arrotondati al piu' vicino, non verso zero;
        // voce 107: niente avanti e indietro di un passo per un tremolio di 1 Hz fra un giro e l'altro)
        auto const sent = m_nbmDopplerHold.update (correction.rx, correction.tx,
                                                   m_config.transceiver_resolution (),
                                                   m_astroWidget->DopplerMethod (), correction.shift);
        correction.rx = sent.rx;
        correction.tx = sent.tx;
        auto desired = correction;
        if (m_reverse_Doppler) desired.reverse ();
        nbmSetDesiredCorrection (desired.rx, desired.tx);
        // voce 27: dove torna davvero la propria eco con le correzioni date alla radio
        if (audioCorrectionAllowed)
          m_echoAudioOffset = Astro::echoAudioOffset (correction.dop00, correction.rx, correction.tx, correction.shift);
      } else {
        m_nbmDopplerHold.reset ();
        nbmSetDesiredCorrection (0, 0);
        if (audioCorrectionAllowed) m_echoAudioOffset = qRound (correction.dop00);
      }
    if(!(m_tci && inSettings)) reapplyCurrentRigFrequencyCorrection ();
    if (audioCorrectionAllowed) m_fAudioShift=m_fDop - correction.rx;
  }
}

RigFrequencyChangePolicy::Activity MainWindow::rigFrequencyActivity () const
{
  return {
    g_iptt == 1,
    m_tx_when_ready,
    m_transmitting,
    m_tune,
    m_jttyTxLifecycle.active (),
    ptt1Timer.isActive (),
    ptt0Timer.isActive (),
    m_rigState.ptt (),
    m_rigState.tune ()
  };
}

RigFrequencyChangePolicy::Decision MainWindow::rigFrequencyChangeDecision (
  RigFrequencyChangePolicy::ChangeKind kind) const
{
  return RigFrequencyChangePolicy::evaluate (
    kind, rigFrequencyActivity (), m_config.tx_frequency_corrections_allowed ());
}

bool MainWindow::nominalFrequencyChangeAllowed (FrequencyRequestOrigin origin)
{
  auto const decision = rigFrequencyChangeDecision (
    RigFrequencyChangePolicy::ChangeKind::NominalQsy);
  if (!decision.allowed && origin == FrequencyRequestOrigin::User)
    {
      statusBar ()->showMessage (
        tr ("Stop transmitting or tuning before changing the dial frequency."), 5000);
    }
  return decision.allowed;
}

OperatingFrequency::Context MainWindow::operatingFrequencyContext () const
{
  return {m_monitoring, !m_transmitting && !m_wav_load_coordinator.isLoading (),
          !m_config.monitor_off_at_startup (), m_config.monitor_last_used (), m_mode == "Echo",
          m_rigState.ptt (), m_rigState.split ()};
}

bool MainWindow::dispatchNominalFrequency (RigFrequency::Request const& request,
                                           FrequencyRequestOrigin origin,
                                           bool monitoring)
{
  if (!nominalFrequencyChangeAllowed (origin)) return false;
  auto const accepted = !((monitoring || m_transmitting) && m_config.transceiver_online ())
    || m_config.request_frequency (request, RigFrequencyChangePolicy::ChangeKind::NominalQsy);
  if (!accepted && origin == FrequencyRequestOrigin::User)
    {
      statusBar ()->showMessage (
        tr ("Stop transmitting or tuning before changing the dial frequency."), 5000);
    }
  return accepted;
}

bool MainWindow::requestNominalFrequencyChange (Frequency frequency,
                                                FrequencyRequestOrigin origin)
{
  if (!tryRequestNominalFrequencyChange (frequency, origin, m_monitoring)) return false;
  m_pendingModeRetune.cancel ();
  synchronizeOperatingBandState (FrequencyChangeIntent::NominalRequest);
  return true;
}

void MainWindow::nbmApplyOfflineBand (char const * why)
{
  QTimer::singleShot (1500, this, [this, why] {
      Frequency const f = m_nbmOfflineBand;
      if (!f || m_closing || !m_rigState.online () || m_config.cat_thread_stuck ()) return;
      bool const ok = !m_transmitting && requestNominalFrequencyChange (f, FrequencyRequestOrigin::User);
      LOG_INFO ("BANDA: " << why << ", " << f << " Hz scelti mentre la radio non rispondeva "
                << (ok ? "chiesti alla radio" : "NON mandati (radio che rifiuta: vedi sopra); TX ferma finche' non si "
                                                 "sceglie di nuovo la banda"));
      // se non parte, m_nbmOfflineBand resta: la TX resta ferma (nbmOfflineBandBlocksTx) finche' l'operatore non
      // sceglie di nuovo una banda, che passa dalla strada normale e lo azzera
      if (ok)
        {
          m_nbmOfflineBand = 0;
          setXIT (ui->TxFreqSpinBox->value ());
        }
    });
}

// IC8TEM-Claude (17/12, voce 479, revisione): con una banda scelta a radio scollegata o ferma la finestra mostra la
// banda nuova e la radio e' ancora sulla vecchia. Con PTT via VOX o RTS su un'altra porta si trasmetterebbe sulla banda
// vecchia credendo di essere sulla nuova: la TX non parte finche' la banda non e' arrivata alla radio.
// IC8TEM-Claude (17/12, voce 485): avviso nella barra, rinnovato a ogni tentativo (ogni 5 s) finche' il TCI e' giu'
void MainWindow::nbmTciLinkNote ()
{
  if (!m_nbmTciLink.isDown ()) {m_nbmTciLinkTimer.stop (); return;}
  statusBar ()->showMessage (tr ("TCI: no connection with the SDR program for %1 s. NBMODES reconnects by itself every 5 s; "
                                 "no transmission until it is back.").arg (m_nbmTciLink.downMs (QDateTime::currentMSecsSinceEpoch ()) / 1000),
                             int (nbm::TciLinkStatus::kNoteEveryMs) + 1000);
}

// IC8TEM-Claude (17/12, voce 485, generale: «Abilita TX e Tune restano spenti e grigi per tutta la sessione, con il
// motivo nel tooltip»): come per l'ascolto a rotazione (nbmRxHopApplyLock), stato e suggerimento di prima rimessi solo
// se l'operatore sceglie un'altra radio. Chiamata da check_button_color: un cambio di modo che li riaccende si annulla
// al giro dopo.
QString MainWindow::nbmListenOnlyWhy () const
{
  return tr ("Listen only: the radio is controlled by another NBMODES, no transmission.");
}

void MainWindow::nbmListenOnlyApplyLock ()
{
  bool const lock = m_config.rig_listen_only ();
  if (lock == m_nbmListenOnlyLocked && !lock) return;
  QWidget * const buttons[3] {ui->autoButton, ui->tuneButton, ui->txb6};
  if (lock)
    {
      if (!m_nbmListenOnlyLocked)
        {
          m_nbmListenOnlyLocked = true;
          m_nbmListenOnlySaved.clear ();
          for (auto * w : buttons) m_nbmListenOnlySaved << qMakePair (w->isEnabled (), w->toolTip ());
          if (ui->autoButton->isChecked ()) auto_tx_mode (false);
          if (ui->tuneButton->isChecked ()) setTuneEnabled (false, TxControlOrigin::Local);
        }
      auto const why = nbmListenOnlyWhy ();
      for (auto * w : buttons)
        {
          if (w->isEnabled ()) w->setEnabled (false);
          if (w != ui->autoButton && w->toolTip () != why) w->setToolTip (why);   // Abilita TX: check_button_color
        }
      return;
    }
  m_nbmListenOnlyLocked = false;
  // revisione: con l'ascolto a rotazione acceso i pulsanti li governa lui (nbmRxHopApplyLock), non lo stato salvato
  if (nbm::rxhop::txBlocked (m_nbmRxHopOn)) m_nbmListenOnlySaved.clear ();
  for (int i = 0; i < 3 && i < m_nbmListenOnlySaved.size (); ++i)
    {
      buttons[i]->setEnabled (m_nbmListenOnlySaved[i].first);
      buttons[i]->setToolTip (m_nbmListenOnlySaved[i].second);
    }
  m_nbmListenOnlySaved.clear ();
}

// IC8TEM-Claude (17/12, voce 485): radio comandata da un altro NBMODES -> questa copia non trasmette (anche col VOX)
bool MainWindow::nbmListenOnlyBlocksTx ()
{
  if (!m_config.rig_listen_only ()) return false;
  static qint64 lastNoteMs = 0;
  qint64 const nowMs = QDateTime::currentMSecsSinceEpoch ();
  if (nowMs - lastNoteMs > 30000)
    {
      lastNoteMs = nowMs;
      LOG_WARN ("TX non avviata: la radio e' comandata da un altro NBMODES, questa copia e' in solo ascolto");
      statusBar ()->showMessage (nbmListenOnlyWhy (), 15000);
    }
  return true;
}

bool MainWindow::nbmTciLinkBlocksTx ()
{
  if (!m_nbmTciLink.blocksTx ()) return false;
  static qint64 lastNoteMs = 0;
  qint64 const nowMs = QDateTime::currentMSecsSinceEpoch ();
  if (nowMs - lastNoteMs > 30000)
    {
      lastNoteMs = nowMs;
      LOG_WARN ("TX non avviata: collegamento TCI con il programma SDR giu' da "
                << m_nbmTciLink.downMs (nowMs) / 1000 << " s, si aspetta che torni");
    }
  return true;
}

bool MainWindow::nbmOfflineBandBlocksTx ()
{
  if (!m_nbmOfflineBand) return false;
  static qint64 lastNoteMs = 0;
  qint64 const nowMs = QDateTime::currentMSecsSinceEpoch ();
  if (nowMs - lastNoteMs > 30000)
    {
      lastNoteMs = nowMs;
      LOG_WARN ("TX non avviata: " << m_nbmOfflineBand << " Hz scelti mentre la radio non rispondeva non sono ancora "
                "arrivati alla radio");
      statusBar ()->showMessage (tr ("TX not started: the band you chose has not reached the radio yet. Wait for the "
                                     "radio to answer, or choose the band again."), 15000);
    }
  return true;
}

bool MainWindow::tryRequestNominalFrequencyChange (Frequency frequency,
                                                   FrequencyRequestOrigin origin, bool monitoring)
{
  if (!nominalFrequencyChangeAllowed (origin)) return false;
  if (origin == FrequencyRequestOrigin::User && !m_config.rig_ranges_pending ()
      && m_config.rig_cannot_tune (frequency))
    {
      // IC8TEM-Claude (4/12): la radio, via CAT, dichiara di non avere questa frequenza
      LOG_INFO ("CAT: " << frequency << " Hz fuori dalle gamme dichiarate dalla radio, non inviata");
      nbmRigBandWarning (frequency, true);
      return false;
    }
  // IC8TEM-Claude (17/12, voce 479, tester IK0LYL, FTDX-10, IC8TEM: «cercavo di cambiare la banda con i pulsanti che sono
  // sopra [...] però vivo che non rispondeva»): col CAT in riconnessione (tentativo 35) il clic su una banda veniva
  // scartato in silenzio. Dopo il primo giro fallito il modo radio resta «ceduto» e prepare_radio_mode non puo'
  // ripartire senza una frequenza letta dalla radio; oppure la richiesta precedente resta in sospeso. La riga del
  // perche' andava solo nella barra di stato, che nella disposizione NBM e' nascosta: sembrava che il programma non
  // rispondesse. (Revisione: dopo un guasto m_rigState resta «online», perche' lo stato offline arriva con la generazione
  // vecchia e Configuration lo scarta: conta is_transceiver_online, che close_rig azzera.) Ora la banda si sceglie lo stesso (finestra, decoder, messaggi), lo si dice accanto al puntatore e la
  // radio ci va appena risponde (handle_transceiver_update). Niente CAT qui: la riconnessione resta al suo ritmo.
  // Stessa strada se il thread della radio e' fermo nel driver (Configuration::cat_thread_stuck): la radio e'
  // «collegata» ma nessun comando parte, e il cambio di banda resterebbe in coda dietro la chiamata ferma.
  bool const nbm_cat_stuck = !m_config.is_tci () && m_config.cat_thread_stuck ();
  if (origin == FrequencyRequestOrigin::User && !m_config.is_tci ()
      && ((m_nbmCatReconnect.retrying () && !m_config.is_transceiver_online ()) || nbm_cat_stuck))
    {
      if (m_transmitting) return false;
      m_operatingFrequency.requestNominal (frequency, [] (RigFrequency::Request const&) { return true; }, false);
      m_nbmOfflineBand = frequency;
      ++m_nbmBandPillSeq;
      QString const band = m_config.bands ()->find (frequency);
      LOG_INFO ("BANDA: " << frequency << " Hz (" << band.toStdString () << ") scelta "
                << (nbm_cat_stuck ? "col thread della radio fermo" : "col CAT in riconnessione") << " (tentativo "
                << m_nbmCatReconnect.attempts () << "): la radio ci andra' appena risponde");
      QString const where = band.isEmpty () ? QString::number (frequency / 1.e6, 'f', 3) + " MHz" : band;
      QString const text = nbm_cat_stuck
        ? tr ("The radio does not answer (its port is blocked): %1 is selected and the radio will be moved there as soon "
              "as it answers.").arg (where)
        : tr ("The radio is not connected (NBMODES is reconnecting): %1 is selected and the radio will be "
              "moved there as soon as it answers.").arg (where);
      statusBar ()->showMessage (text, 10000);
      QToolTip::showText (QCursor::pos (), text, this, {}, 8000);
      m_pendingModeRetune.cancel ();
      synchronizeOperatingBandState (FrequencyChangeIntent::NominalRequest);
      genCQMsg ();
      return true;
    }
  if (origin == FrequencyRequestOrigin::User && m_operatingFrequency.recoveryRequired ())
    {
      if (!nbmRecoverWithFrequency (frequency)) return false;
      genCQMsg ();
      return true;
    }
  if (origin == FrequencyRequestOrigin::User && m_config.radio_mode_yielded ()
      && !m_config.prepare_radio_mode ()) return false;
  auto const dispatch = (monitoring || m_transmitting) && m_config.transceiver_online ();
  m_operatingFrequency.setConnectionGeneration (m_config.frequency_generation (), dispatch);
  // IC8TEM-Claude (5/12, B2): correzione RX della coppia crossband (deriva LNB) gia' giusta per la
  // frequenza nuova, cosi' entrando o uscendo dalla finestra della coppia non parte un comando sbagliato
  if (m_nbmXbandOn)
    {
      bool const xb = nbm::crossband::engaged (m_nbmXband, qint64 (frequency));
      m_operatingFrequency.setDesiredCorrection (xb ? m_nbmXbandRxCorr : m_nbmDopplerRx, xb ? 0 : m_nbmDopplerTx);
    }
  if (!m_operatingFrequency.requestNominal (frequency,
        [this, origin, monitoring] (RigFrequency::Request const& request) {
          return dispatchNominalFrequency (request, origin, monitoring);
        }, dispatch))
    {
      if (m_nbmXbandOn) nbmSetDesiredCorrection (m_nbmDopplerRx, m_nbmDopplerTx);   // B2: come prima
      return false;
    }
  ++m_nbmBandPillSeq;   // IC8TEM-Claude (16/12, voce 453): una richiesta nuova annulla il controllo della pillola di prima
  m_nbmOfflineBand = 0; // voce 479: una richiesta partita davvero vale piu' della banda scelta a radio scollegata

  genCQMsg ();
  return true;
}

bool MainWindow::reapplyCurrentRigFrequencyCorrection ()
{
  if (m_config.radio_mode_yielded ()) return false;
  auto const kind = RigFrequencyChangePolicy::ChangeKind::TxPathCorrection;
  auto const activity = rigFrequencyActivity ();
  if (!RigFrequencyChangePolicy::evaluate (
        kind, activity, m_config.tx_frequency_corrections_allowed ()).allowed) return false;
  if ((m_monitoring || m_transmitting || m_nbmRecoverDispatch) && m_config.transceiver_online ()) {
    m_operatingFrequency.setConnectionGeneration (m_config.frequency_generation ());
    auto const path = m_transmitting && m_config.split_mode ()
      && !(m_config.superFox () && m_specOp == SpecOp::FOX)
      ? RigFrequency::Path::Tx : RigFrequency::Path::Rx;
    auto const sent = m_operatingFrequency.applyCorrection (
      path, activity, m_config.tx_frequency_corrections_allowed (),
      [this] (RigFrequency::Request const& request) {
        return m_config.request_frequency (request, kind);
      });
    if (sent) m_nbmRecoverDispatch = false;
    return sent;
  }
  return true;
}

void MainWindow::fastPick(int x0, int x1, int y)
{
  float pixPerSecond=12000.0/512.0;
  if(m_TRperiod<30.0) pixPerSecond=12000.0/256.0;
  if(m_mode!="MSK144") return;
  if(!decoderBusy ()) {
    dec_data.params.newdat=0;
    dec_data.params.nagain=1;
    m_nPick=1;
    if(y > 120) m_nPick=2;
    m_t0Pick=x0/pixPerSecond;
    m_t1Pick=x1/pixPerSecond;
    m_dataAvailable=true;
    decode();
  }
}

void MainWindow::on_actionMeasure_reference_spectrum_triggered()
{
  if(!m_monitoring) on_monitorButton_clicked (true);
  m_bRefSpec=true;
  m_refSpecSecondsRemaining=ReferenceSpectrumMeasureSeconds;
  statusBar()->showMessage(tr("Measuring reference spectrum: %1 s remaining")
                           .arg(m_refSpecSecondsRemaining));
  m_refSpecTimer.start();
}

void MainWindow::finishReferenceSpectrumMeasurement(bool notify)
{
  if(!m_bRefSpec) return;

  m_refSpecTimer.stop();
  m_refSpecSecondsRemaining=0;
  bool const refspec_available {
    QFile::exists(m_config.writeable_data_dir ().absoluteFilePath ("refspec.dat"))};
  m_wideGraph->setReferenceSpectrumAvailable(refspec_available);
  m_bRefSpec=false;

  QString const message {
    refspec_available
      ? (notify
          ? tr("Reference spectrum measurement stopped; Ref Spec is available")
          : tr("Reference spectrum saved; Ref Spec is available"))
      : tr("Reference spectrum measurement stopped; no reference spectrum is available")};
  statusBar()->showMessage(message, 5000);

  if(notify) {
    MessageBox::information_message (this, message);
  }
}

void MainWindow::updateReferenceSpectrumCountdown()
{
  if(!m_bRefSpec) {
    m_refSpecTimer.stop();
    m_refSpecSecondsRemaining=0;
    return;
  }

  --m_refSpecSecondsRemaining;
  if(m_refSpecSecondsRemaining <= 0) {
    finishReferenceSpectrumMeasurement(false);
    return;
  }

  statusBar()->showMessage(tr("Measuring reference spectrum: %1 s remaining")
                           .arg(m_refSpecSecondsRemaining));
}

void MainWindow::on_actionMeasure_phase_response_triggered()
{
  if(m_bTrain) {
    m_bTrain=false;
    MessageBox::information_message (this, tr ("Phase Training Disabled"));
  } else {
    m_bTrain=true;
    MessageBox::information_message (this, tr ("Phase Training Enabled"));
  }
}

void MainWindow::on_actionErase_reference_spectrum_triggered()
{
  QFile refspec_file {m_config.writeable_data_dir ().absoluteFilePath ("refspec.dat")};
  bool refspec_available {false};
  if (refspec_file.exists () and !refspec_file.remove ()) {
    refspec_available = refspec_file.exists ();
    MessageBox::warning_message (this, tr ("File Error"),
                                 tr ("Cannot remove \"%1\": %2")
                                 .arg (refspec_file.fileName (), refspec_file.errorString ()));
  }
  if (m_wideGraph) m_wideGraph->clearReferenceSpectrum (refspec_available);
  m_bUseRef=false;
  m_bClearRefSpec=true;
}

void MainWindow::freqCalStep()
{
  auto const frequencies = m_config.frequencies ();
  auto const audio = ui->RxFreqSpinBox->value ();
  // At most one pass over the list, so out-of-range references cannot loop.
  int entries = 0;
  for (auto entry = frequencies->begin (); entry != frequencies->end (); ++entry) ++entries;

  auto next = m_frequency_list_fcal_iter;
  for (; entries > 0; --entries) {
    if (next == frequencies->end () || ++next == frequencies->end ()) {
      next = frequencies->begin ();
    }
    auto const dial = OperatingBand::calibrationDial (next->frequency_, audio);
    if (!dial || m_config.rig_cannot_tune (*dial)) continue;
    if (requestNominalFrequencyChange (*dial, FrequencyRequestOrigin::Automatic)) {
      m_frequency_list_fcal_iter = next;
    }
    return;
  }
  if (next != frequencies->end ()) {
    statusBar ()->showMessage (tr ("No FreqCal reference is within the radio's range (check Ignore range to use them)."), 10000);
  }
}

void MainWindow::on_sbCQTxFreq_valueChanged(int)
{
  setXIT (ui->TxFreqSpinBox->value ());
}

void MainWindow::on_cbCQTx_toggled(bool b)
{
  ui->sbCQTxFreq->setEnabled(b);
  genCQMsg();
  if(b) {
    ui->txrb6->setChecked(true);
    m_ntx=6;
    m_QSOProgress = CALLING;
  }
  reapplyCurrentRigFrequencyCorrection ();
  setXIT (ui->TxFreqSpinBox->value ());
}

void MainWindow::statusUpdate () const
{
  if (!ui || m_block_udp_status_updates) return;
  auto submode = current_submode ();
  auto ftol = ui->sbFtol->value ();
  if ("FST4W" == m_mode)
    {
      ftol = ui->sbFST4W_FTol->value ();
    }
  else if (!(nbm::shown (ui->sbFtol) && ui->sbFtol->isEnabled ()))
    {
      ftol = quint32_max;
    }
  auto tr_period = ui->sbTR->value ();
  auto rx_frequency = ui->RxFreqSpinBox->value ();
  if ("FST4W" == m_mode)
    {
      tr_period = ui->sbTR_FST4W->value ();
      rx_frequency = ui->sbFST4W_RxFreq->value ();
    }
  else if (!(nbm::shown (ui->sbTR) && ui->sbTR->isEnabled ()))
    {
      tr_period = quint32_max;
    }
  m_messageClient->status_update (m_operatingFrequency.rx (), m_mode, m_hisCall,
                                  QString::number (ui->rptSpinBox->value ()),
                                  m_mode, ui->autoButton->isChecked (),
                                  m_transmitting, decoderBusy (),
                                  rx_frequency, ui->TxFreqSpinBox->value (),
                                  m_config.my_callsign (), m_config.my_grid (),
                                  m_hisGrid, m_tx_watchdog,
                                  submode != QChar::Null ? QString {submode} : QString {}, m_bFastMode,
                                  static_cast<quint8> (m_specOp),
                                  ftol, tr_period, m_multi_settings->configuration_name (),
                                  m_currentMessage);
}

void MainWindow::childEvent (QChildEvent * e)
{
  if (e->child ()->isWidgetType ())
    {
      switch (e->type ())
        {
        case QEvent::ChildAdded: add_child_to_event_filter (e->child ()); break;
        case QEvent::ChildRemoved: remove_child_from_event_filter (e->child ()); break;
        default: break;
        }
    }
  QMainWindow::childEvent (e);
}

// add widget and any child widgets to our event filter so that we can
// take action on key press ad mouse press events anywhere in the main window
void MainWindow::add_child_to_event_filter (QObject * target)
{
  if (target && target->isWidgetType ())
    {
      target->installEventFilter (this);
    }
  auto const& children = target->children ();
  for (auto iter = children.begin (); iter != children.end (); ++iter)
    {
      add_child_to_event_filter (*iter);
    }
}

// recursively remove widget and any child widgets from our event filter
void MainWindow::remove_child_from_event_filter (QObject * target)
{
  auto const& children = target->children ();
  for (auto iter = children.begin (); iter != children.end (); ++iter)
    {
      remove_child_from_event_filter (*iter);
    }
  if (target && target->isWidgetType ())
    {
      target->removeEventFilter (this);
    }
}

void MainWindow::tx_watchdog (bool triggered)
{
  auto prior = m_tx_watchdog;
  m_tx_watchdog = triggered;
  if (triggered)
    {
      LOG_WARN ("WATCHDOG: TX fermata dopo " << m_idleMinutes << " min con lo stesso messaggio \""
                << m_msgSent0.trimmed ().toStdString () << "\" (limite " << m_config.watchdog () << " min)");
      noteTxStopReason (TxEvidence::TxStopReason::Watchdog);
      m_nbmHuntTxBlocked = m_nbmMaHalt = true;   // IC8TEM-Claude (4/12, revisione): Caccia e MA non riaccendono dopo il watchdog
      m_bTxTime=false;
      if (m_tune) stop_tuning ();
      if (m_auto) auto_tx_mode (false);
      // Highlight watchdog label red when watchdog stops TXing, and keep the value
      if ((m_config.watchdog () && m_mode!="WSPR" && m_mode!="FST4W") && !m_config.button_coloring_disabled()) {
        watchdog_label.setStyleSheet ("QLabel{color: #ffffff; background-color: #ff0000}");
        watchdog_label.setText (tr (" WD:0m "));
      }
      tx_status_label.setStyleSheet ("QLabel{color: #ffffff; background-color: #ff0000}");
      tx_status_label.setText (tr (" Runaway Tx watchdog "));
      QApplication::alert (this);
      if (SpecOp::HOUND == m_specOp) selectTxNextMessage(1);
      if (m_jttyTxLifecycle.active ()) stopTx ();
#ifdef WIN32
      finalizeMmttyExternalAbort ();
#endif
    }
  else
    {
      m_idleMinutes = 0;
      update_watchdog_label ();
    }
  if (prior != triggered) statusUpdate ();
}

void MainWindow::update_watchdog_label ()
{
  if (!m_auto) m_idleMinutes = 0;   // No countdown unless Enable Tx is active (important for Wait & Call)
  if (m_config.watchdog () && m_mode!="WSPR" && m_mode!="FST4W")
    {
      watchdog_label.setText (tr (" WD:%1m ").arg (m_config.watchdog () - m_idleMinutes));
      watchdog_label.setVisible (true);
      // Highlight watchdog label yellow when there is less than one minute left
      if (normalWatchdogWarningActive ())
        watchdog_label.setStyleSheet ("QLabel{color: #000000; background-color: #ffff00}");
      if (m_config.watchdog() - m_idleMinutes > 1) watchdog_label.setStyleSheet ("");
    }
  else
    {
      watchdog_label.setText (QString {});
      watchdog_label.setVisible (false);
    }
}

bool MainWindow::normalWatchdogWarningActive () const
{
  return m_config.watchdog () && m_mode != "WSPR" && m_mode != "FST4W"
    && m_config.watchdog () - m_idleMinutes == 1 && (m_auto || m_tune);
}

bool MainWindow::isHoundOperation () const
{
  return SpecOp::HOUND == m_specOp;
}

bool MainWindow::isSuperHoundOperation () const
{
  return isHoundOperation () && m_config.superFox ();
}

void MainWindow::updateHoundVerificationStyle ()
{
  if (isHoundOperation () && m_houndVerified)
    {
      ui->labDXped->setStyleSheet ("QLabel {background-color: #00ff00; color: black;}");
    }
  else
    {
      ui->labDXped->setStyleSheet ("QLabel {background-color: red; color: white;}");
    }
}

void MainWindow::on_cbMenus_toggled(bool b)
{
  select_geometry (!b ? 2 : ui->actionSWL_Mode->isChecked () ? 1 : 0);
}

void MainWindow::on_cbAutoSeq_toggled(bool b)
{
  if (!b) m_autoRespondPeriodState.disarm();
  ui->respondComboBox->setVisible((m_mode=="FT8" or m_mode=="FT4" or m_mode=="FST4"
      or m_mode=="Q65" or m_mode=="MSK144" or m_mode=="JT65" or m_mode=="JT9") and b);
  check_button_color();
  cancelBestSPForCQSelection ();
}

void MainWindow::on_measure_check_box_stateChanged (int state)
{
  if (!nominalFrequencyChangeAllowed (FrequencyRequestOrigin::User))
    {
      QSignalBlocker const blocker {ui->measure_check_box};
      ui->measure_check_box->setCheckState (
        Qt::Checked == state ? Qt::Unchecked : Qt::Checked);
      return;
    }
  m_config.enable_calibration (Qt::Checked != state);
}

void MainWindow::write_transmit_entry (QString const& file_name)
{
  QFile f {m_config.writeable_data_dir ().absoluteFilePath (file_name)};
  if (f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append))
    {
      QTextStream out(&f);
      auto time = QDateTime::currentDateTimeUtc ();
      time = time.addSecs (-fmod(double(time.time().second()),m_TRperiod));
      out << time.toString("yyMMdd_hhmmss")
          << "  Transmitting " << qSetRealNumberPrecision (12) << (m_operatingFrequency.rx () / 1.e6)
          << " MHz  " << m_mode
          << ":  " << m_currentMessage
#if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
          << Qt::endl
#else
          << endl
#endif
        ;
      f.close();
    }
  else
    {
      auto const& message = tr ("Cannot open \"%1\" for append: %2")
        .arg (f.fileName ()).arg (f.errorString ());
      // IC8TEM-Claude (17/12, voce 487): un solo avviso aperto alla volta (vedi write_all)
      LOG_WARN ("Registro: " << message.toStdString ());
      if (!nbm_tx_box_open)
        {
          nbm_tx_box_open = true;
          QTimer::singleShot (0, this, [=] {                   // don't block guiUpdate
              MessageBox::warning_message (this, tr ("Log File Error"), message);
              nbm_tx_box_open = false;
            });
        }
    }
}

void MainWindow::readWidebandDecodes()
{
  auto const nowUtc = QDateTime::currentDateTimeUtc();
  int nsnr=0;
  int const max_qmap_decodes = sizeof qmapcom.result / sizeof qmapcom.result[0];
  int const qmap_decodes = qBound(0, qmapcom.ndecodes, max_qmap_decodes);
  while(m_fetched < qmap_decodes) {
    // Recover and parse each decoded line.
    auto const& row=qmapcom.result[m_fetched];
    QString line=QString::fromLatin1(row,
      static_cast<int>(qmap_decode_ipc::text_length(row)));
    m_fetched++;
    auto const record = parseQMapDecodeRecord (
      QByteArray {row, static_cast<int> (QMapDecodeRowSize)});
    if (!record) continue;
    auto const qSpotTime = DecodedTime::spotTime(
      line.left(6), nowUtc, record->submode.startsWith("30") ? 30 : 60);
    if (!qSpotTime.isValid()) continue;
    double frx=record->receiveFrequencyKHz;
    double fsked=record->scheduledFrequencyKHz;
    QString const& submode=record->submode;
    QString const& dxcall=record->callsign;
    if(stdCall (dxcall)) {
      nsnr=record->snr;
      m_EMECall[dxcall].frx=frx;
      m_EMECall[dxcall].fsked=fsked;
      m_EMECall[dxcall].nsnr=nsnr;
      m_EMECall[dxcall].lastHeard=qSpotTime;
      m_EMECall[dxcall].submode=submode;
      if(!record->grid.isEmpty ()) m_EMECall[dxcall].grid4=record->grid;
      bool bCQ=record->cq;
//      m_EMECall[dxcall].ready2call=(bCQ or line.contains(" 73") or line.contains(" RR73"));
      m_EMECall[dxcall].ready2call=(bCQ);
      Frequency frequency = (m_operatingFrequency.rx ()/1000000) * 1000000 + int(fsked*1000.0);
      bool bFromDisk=qmapcom.nQDecoderDone==2;
      if(!bFromDisk && m_config.spot_to_psk_reporter ()
          && (m_EMECall[dxcall].grid4.contains(MainWindow::grid_regexp)  or bCQ)) {
        qDebug() << "To PSKreporter:" << dxcall << m_EMECall[dxcall].grid4 << frequency << m_mode << nsnr;
        if (!m_psk_Reporter.addRemoteStation (dxcall, m_EMECall[dxcall].grid4, frequency, m_mode, nsnr, qSpotTime)) {
          showStatusMessage (tr ("PSK Reporter spot queue full; oldest spot dropped"));
        }
      }
    }
  }

  if (m_config.spot_to_psk_reporter ()) {
    m_psk_Reporter.sendReport();                // Upload any queued spots
  }

  auto displayTime = nowUtc;
  if (qmapcom.nQDecoderDone == 2 && qmap_decodes > 0) {
    // File playback uses the recording clock, even if its rows were already consumed.
    auto const recordedTime = DecodedTime::spotTime(
      QString::fromLatin1(qmapcom.result[qmap_decodes - 1], 6), nowUtc, 60);
    if (recordedTime.isValid()) displayTime = recordedTime;
  }
  m_qmapDisplayTime = displayTime;
  refreshQmapActiveStations(displayTime);
}

// Redraw only; rereading qmapcom here would leave m_fetched past the next batch.
void MainWindow::refreshQmapActiveStations(QDateTime const& nowUtc)
{
  if (!m_ActiveStationsWidget) return;

// Displayed row numbers index m_ready2call, so the rendered QMAP list must
// stay within the same capacity as its click-target storage.
  // Worked = in the ADIF log (and history sources) on the current band, any
  // mode, and only on the chosen days (UTC) if any. With no known band,
  // nothing counts as worked (an empty band would match every band).
  QString const band = activeStationsBand ();
  auto const days = m_ActiveStationsWidget->wantedDays ();
  auto const worked = [&] (QString const& call) {
    return !band.isEmpty () && m_logBook.call_worked_on_band (call, band, days);
  };

  QVector<Q65ActiveStation> stations;
  for(auto i=m_EMECall.cbegin(); i!=m_EMECall.cend(); ++i) {
    stations.append({i.key(), i->grid4, i->frx, i->fsked, i->nsnr, i->lastHeard,
                     i->submode, i->ready2call, worked(i.key())});
  }
  Q65ActiveStationFilter const filter {nowUtc,
                                       m_ActiveStationsWidget->maxAge(),
                                       m_ActiveStationsWidget->wantedOnly(),
                                       m_ActiveStationsWidget->readyOnly()};

  m_ActiveStationsWidget->setClickOK(false);
  auto const rows=sorted_limited_active_station_items(
    q65_active_station_items(stations, filter), MaxActiveStationRows, false);
  std::fill(m_ready2call.begin(), m_ready2call.end(), QString {});
  QString t;
  for(int k=0; k<rows.size(); k++) {
    m_ready2call[k]=rows[k].text;
    t+=QString::asprintf("%2d. ",k+1) + rows[k].text;
  }

  m_ActiveStationsWidget->erase();
  m_ActiveStationsWidget->displayRecentStations(ActiveStations::DisplayMode::Q65,t);
  m_ActiveStationsWidget->setClickOK(true);
  showQ65QsoCount();
}

// Redraw only, without rereading qmapcom (so m_fetched isn't disturbed and the
// batch's PSK Reporter spots aren't queued again). File playback's stations
// are timestamped on the recording's clock, so reuse readWidebandDecodes()'s
// last "now" rather than the real current time, or every station reads as
// hours old and the list goes blank.
void MainWindow::displayQ65ActiveStations()
{
  refreshQmapActiveStations(qmapcom.nQDecoderDone==2 ? m_qmapDisplayTime : QDateTime::currentDateTimeUtc());
}

// Use the nominal RX band for Q65 Active Stations worked checks.
QString MainWindow::activeStationsBand() const
{
  return nominalRxBand ();
}

// Q65 "QSOs:" = different stations worked on this band (ADIF log and history
// sources, any mode), only on the Active Stations' chosen days if any; 0 with
// no known band.
void MainWindow::showQ65QsoCount()
{
  if (!m_ActiveStationsWidget || m_mode != "Q65") return;
  auto const band = activeStationsBand ();
  m_ActiveStationsWidget->setRate (band.isEmpty () ? 0
    : m_logBook.calls_worked_on_band (band, m_ActiveStationsWidget->wantedDays ()));
}

// -------------------------- Code for FT8 DXpedition Mode ---------------------------

void MainWindow::hound_reply (int foxFrequency)
{
  HoundTransmissionPolicy::ReplyInput input;
  input.protocol = m_config.superFox () ? HoundTransmissionPolicy::Protocol::SuperFox
    : HoundTransmissionPolicy::Protocol::Classic;
  input.tune = m_tune;
  input.autoEnabled = m_auto;
  input.sentReport = m_rptSent.toInt ();
  input.decodedFoxFrequency = foxFrequency;
  input.trPeriod = m_TRperiod;
  auto const plan = HoundTransmissionPolicy::planFoxReportReply (
    m_houndTransmissionState, input);
  if (!plan.applyReply)
    {
      m_houndTransmissionState = plan.nextState;
      return;
    }

  if (HoundTransmissionPolicy::TxMessage::Tx3 == plan.txMessage)
    {
      ui->txrb3->setChecked (true);
    }
  m_houndTransmissionState = plan.nextState;
  ui->rptSpinBox->setValue (plan.report);
  if (plan.enableAuto) auto_tx_mode (true);
  if (HoundTransmissionPolicy::FrequencyAction::Set == plan.frequencyDecision.action)
    {
      ui->TxFreqSpinBox->setValue (plan.frequencyDecision.frequency);
    }
  startWaitRetry(true, plan.timeoutMilliseconds, m_dateTimeSeqStart, false);
}

void MainWindow::on_sbNlist_valueChanged(int n)
{
  m_Nlist=n;
}

void MainWindow::on_sbNslots_valueChanged(int n)
{
  if(m_specOp!=SpecOp::FOX) return;
  if(m_config.superFox()) return;  // Don't allow setting m_Nslots manually in SF mode
  m_Nslots=n;
  if(m_specOp!=SpecOp::FOX) return;
  QString t;
  t = t.asprintf(" NSlots %d",m_Nslots);
  writeFoxQSO(t);
  if(!m_config.superFox()) m_Nslots0=n;
}

void MainWindow::FoxReset(QString reason="")
{
  QFile f(m_config.temp_dir().absoluteFilePath("houndcallers.txt"));
  f.remove();
  ui->decodedTextBrowser->clear();
  ui->houndQueueTextBrowser->clear();
  ui->foxTxListTextBrowser->clear();

  m_houndQueue.clear();
  m_foxQSO.clear();
  m_foxQSOinProgress.clear();
  m_discard_decoded_hounds_this_cycle = true;     // discard decoded messages until the next cycle
  if (reason != "") writeFoxQSO(" " + reason);
  writeFoxQSO(" Reset");
}



void MainWindow::on_comboBoxHoundSort_activated(int index)
{
  if(index!=-99) houndCallers();            //Silence compiler warning
}

void MainWindow::on_comboBoxCQ_activated()
{
  if(m_config.superFox()) {
    ui->comboBoxCQ->setCurrentIndex(0);    // No directional calls supported yet for SuperFox mode
    QTimer::singleShot (0, this, [=] {           // don't block guiUpdate
      MessageBox::information_message(this, tr ("Directional calls not yet supported in SuperFox mode"));
    });
  }
}

#ifdef FOX_OTP
QString MainWindow::foxOTPcode()
{
  QString code;
  if (!m_config.OTPSeed().isEmpty())
  {

    OTPGenerator totp;
    QDateTime dateTime = dateTime.currentDateTime();
    code = totp.generateTOTP(m_config.OTPSeed(), dateTime, 6);
    LOG_INFO(QString("foxOTPcode: code is %1").arg(code));
  } else
  {
    code = "000000";
    showStatusMessage(tr("TOTP: No seed entered in fox configuration to generate verification code."));
    LOG_INFO(QString("foxOTPcode: No seed entered in fox configuration to generate verification code."));
  }
  return code;
}
#endif

//------------------------------------------------------------------------------
QString MainWindow::sortHoundCalls(QString t, int isort, int max_dB)
{
/* Called from "houndCallers()" to sort the list of calling stations by
 * specified criteria.
 *
 * QString "t" contains a list of Hound callers read from file "houndcallers.txt".
 *    isort=0: random    (shuffled order)
 *          1: Call
 *          2: Grid
 *          3: SNR       (reverse order)
 *          4: Distance  (reverse order)
 *          5: Age       (reverse order)
 *          6: Continent
 *          7: User defined (reverse order)
 *
*/

  QMap<QString,QString> map;
  QStringList lines,lines2;
  QString msg,houndCall,t1;
  QString ABC{"ABCDEFGHIJKLMNOPQRSTUVWXYZ _"};
  QList<int> reverse_sorted{3,4,5,6};
  QString Continents{" AF AN AS EU NA OC SA UN "}; // matches what we get from AD1C's country list
  QList<int> list;
  int i,j,k,n,nlines;
  bool bReverse = reverse_sorted.contains(isort);

  isort=qAbs(isort);
// Save only the most recent transmission from each caller.
  lines = t.split("\n");
  nlines=lines.length()-1;
  for(i=0; i<nlines; i++) {
    msg=lines.at(i);                        //key = callsign
    if(msg.mid(13,1)==" ") msg=msg.mid(0,13) + "...." + msg.mid(17);
    houndCall=msg.split(" ").at(0);         //value = "call grid snr freq dist age continent user-defined
    map[houndCall]=msg;
  }

  j=0;
  t="";
  for(auto a: map.keys()) {
    t1=map[a].split(" ",SkipEmptyParts).at(2);
    // add the user-defined value to the end of the line. Example:
    // JJ0NCC       PM97   15  2724   7580  2  AS        67
    // PY7ZZ        HI21  -13  1673  10549  1  SA        -

    QString annotated_value_s{"   -  "}; // default
    qint32 annotated_value = 0;

    if (m_annotated_callsigns.contains(a)) {
      annotated_value = m_annotated_callsigns.value(a);
      annotated_value_s = QString::number(annotated_value);
    }

    map[a] += QString(" %1").arg(annotated_value_s, 8);
    int nsnr=t1.toInt();                         // get snr
    if(nsnr <= max_dB) {                         // keep only if snr in specified range
      if(isort==1) t += map[a] + "\n";
      if (isort==3 or isort==4 or isort==5) {     // numeric ones: snr, distance, age
        if (isort==3)
          i=2;                                   // sort Hound calls by snr
        else
          i=isort;                               // part of the line that we want
        t1=map[a].split(" ",SkipEmptyParts).at(i);
        int isort_value = t1.toInt();
        if (isort==5) {                           // sort by age ascending
          isort_value = (100 < isort_value ? 100 : 100-isort_value);
        }
        n=1000*(isort_value+100) + j;                   // pack (snr or dist or age) and index j into n
        list.insert(j,n);                              // add n to list at [j]
      }
      if (isort == 6) { //  sort by continent
        i = 6;
        QStringList parts = map[a].split(" ", SkipEmptyParts);
        if (parts.size() <= i + 1) {
          n = j;
        } else {
          QString cont = map[a].split(" ", SkipEmptyParts).at(i);
          int cont_n = Continents.indexOf(" " + cont + " ");
          n = 1000 + 1000 * cont_n + j; // index may return -1, so add 1000 to make it positive
        }
        list.insert(j, n);
      }

      if(isort==2) {                                   // sort Hound calls by grid
        t1=map[a].split(" ",SkipEmptyParts).at(1);
        if(t1=="....") t1="ZZ99";
        int i1=ABC.indexOf(t1.mid(0,1));
        int i2=ABC.indexOf(t1.mid(1,1));
        n=100*(26*i1+i2)+t1.mid(2,2).toInt();
        n=1000*n + j;                                 // pack ngrid and index j into n
        list.insert(j,n);                             // add n to list at [j]
      }

      if(isort==7) {                                   // annotated value provided by external app
        n = 1000 + 1000 * std::max((qint32) 0, annotated_value) + j;
        list.insert(j, n);
      }

      lines2.insert(j,map[a]);                        // add map[a] to lines2 at [j]
      j++;
    }
  }

  if(isort>1) {
    if(bReverse) {
      std::sort (list.begin (), list.end (), std::greater<int> ());
    } else {
      std::sort (list.begin (), list.end ());
    }
  }

  if(isort>1) {
    for(i=0; i<j; i++) {
      k=list[i]%1000;
      n=list[i]/1000 - 100;
      t += lines2.at(k) + "\n";
    }
  }

  int nn=lines2.length();
  if(isort==0) {                                      // shuffle Hound calls to random order
    int *a = new int[nn];
    for(i=0; i<nn; i++) {
      a[i]=i;
    }
    for(i=nn-1; i>-1; i--) {
#if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
      j = (i + 1) * QRandomGenerator::global ()->generateDouble ();
#else
      j=(i+1)*double(qrand())/RAND_MAX;
#endif
      std::swap (a[j], a[i]);
      t += lines2.at(a[i]) + "\n";
    }
    delete [] a;
    a = NULL;
  }

  int i0=t.indexOf("\n") + 1;
  m_nSortedHounds=0;
  if(i0 > 0) {
    m_nSortedHounds=qMin(t.length(),m_Nlist*i0)/i0; // Number of sorted & displayed Hounds
  }
  m_houndCallers=t.mid(0,m_Nlist*i0);

  return m_houndCallers;
}

void MainWindow::removeHoundFromCallingList(QString callsign)
{
  QString text = m_houndCallers;
  QRegularExpression re = QRegularExpression("^" + callsign + "[^\\n]+\\n", QRegularExpression::MultilineOption);
  text.remove(re);
  if (text != m_houndCallers) {
    m_nSortedHounds--;
    m_houndCallers = text;
    ui->decodedTextBrowser->setHighlightedHoundText(m_houndCallers);
  }
}
//------------------------------------------------------------------------------
void MainWindow::selectHound(QString line, bool bTopQueue)
{
/* Called from doubleClickOnCall() in DXpedition Fox mode.
 * QString "line" is a user-selected line from left text window.
 * The line may be selected by double-clicking; alternatively, hitting
 * <Enter> is equivalent to double-clicking on the top-most line.
*/
  if(line.simplified().isEmpty()) return;
  if(line.length() < 6) return;
  QStringList houndFields = line.split(" ",SkipEmptyParts);
  if(houndFields.size() < 3) return;
  QString houndCall=houndFields.at(0);

// Don't add a call already enqueued or in QSO
  if(ui->houndQueueTextBrowser->toPlainText().indexOf(houndCall) >= 0) return;

  QString houndGrid=houndFields.at(1);  // Hound caller's grid
  QString rpt=houndFields.at(2);        // Hound SNR
  QString t1=houndCall + "          ";
  QString t2=m_config.superFox() ? superFoxTxReport(rpt) : rpt;
  QString t1_with_grid;
  if(!m_config.superFox()) {
    bool ok=false;
    int snr=rpt.toInt(&ok);
    if(ok) {
      snr=qBound(-30,snr,32);
      snr=2*((snr+30)/2)-30;
      t2=QString::asprintf("%+03d",snr);
    } else {
      if(t2.mid(0,1) != "-" and t2.mid(0,1) != "+") t2="+" + t2;
      if(t2.length()==2) t2=t2.mid(0,1) + "0" + t2.mid(1,1);
    }
  }
  if(m_config.superFox() && !superFoxQueueableHound(m_baseCall,houndCall,t2))
  {
    removeHoundFromCallingList(houndCall);
    showStatusMessage(tr("SuperFox cannot queue %1: unsupported callsign.")
                      .arg(houndCall));
    writeFoxQSO(" Reject: " + houndCall + " unsupported SuperFox callsign");
    return;
  }

  m_houndCallers=m_houndCallers.remove(line+"\n");      // Remove t from sorted Hound list
  m_nSortedHounds--;
  ui->decodedTextBrowser->setHighlightedHoundText(m_houndCallers); // Populate left window with Hound callers
  t1=t1.mid(0,12) + t2;
  // display the callers, highlighting calls if necessary
  ui->houndQueueTextBrowser->insertText(bTopQueue ? t1 + "\n" : t1, QColor{}, QColor{}, houndCall, "", bTopQueue ? QTextCursor::Start : QTextCursor::End);
  t1_with_grid=t1 + " " + houndGrid;                    // Append the grid
  if (bTopQueue) {
    m_houndQueue.prepend(t1_with_grid);     // Put this hound into the queue at the top
  } else {
    m_houndQueue.enqueue(t1_with_grid);      // Put this hound into the queue
  }
  writeFoxQSO(" Sel:  " + t1_with_grid);
  QTextCursor cursor = ui->houndQueueTextBrowser->textCursor();
  cursor.setPosition(0);                                 // Scroll to top of list
  ui->houndQueueTextBrowser->setTextCursor(cursor);
  cursor = ui->decodedTextBrowser->textCursor();
  cursor.setPosition(0);                                 // Highlighting happens in the forward direction
  ui->decodedTextBrowser->setTextCursor(cursor);
}

//------------------------------------------------------------------------------
void MainWindow::houndCallers()
{
/* Called from finishDecodeUi(), in DXpedition Fox mode.  Reads decodes from file
 * "houndcallers.txt", ignoring any that are not addressed to MyCall, are already
 * in the stack, or with whom a QSO has been started.  Others are considered to
 * be Hounds eager for a QSO.  We add caller information (Call, Grid, SNR, Freq,
 * Distance, Age, and Continent) to a list, sort the list by specified criteria,
 * and display the top N_Hounds entries in the left text window.
*/
  //  if frequency was changed in the middle of an interval, there's a flag set to ignore the decodes. Reset it here
  //

  if (m_discard_decoded_hounds_this_cycle)
  {
    m_discard_decoded_hounds_this_cycle = false;             //
    return; // don't use these decodes
  }

// Read decodes of the current period
  QFile d(m_config.temp_dir().absoluteFilePath("decoded.txt"));
  QTextStream ds(&d);
  QString decoded="";
  if(d.open(QIODevice::ReadOnly | QIODevice::Text)) {
    while (!ds.atEnd()) {
      decoded = ds.readAll();
    }
    ds.flush();
    d.close();
  }

  QFile f(m_config.temp_dir().absoluteFilePath("houndcallers.txt"));
  if(f.open(QIODevice::ReadOnly | QIODevice::Text)) {
    QTextStream s(&f);
    QString t="";
    QString line,houndCall,paddedHoundCall;
    m_nHoundsCalling=0;
    int nTotal=0;  //Total number of decoded Hounds calling Fox in 4 most recent Rx sequences

// Read and process the file of Hound callers.
    while(!s.atEnd()) {
      line=s.readLine();
      nTotal++;
      int i0=line.indexOf(" ");
      houndCall=line.mid(0,i0);
      paddedHoundCall=houndCall + " ";
      //Don't list a hound already in the queue
      if(!ui->houndQueueTextBrowser->toPlainText().contains(paddedHoundCall)) {
        if(ui->cbWorkDupes->isChecked()) {
           if(m_loggedByFox[houndCall].contains(processedOperatingBand ())
              and !decoded.contains(paddedHoundCall)) continue;        // don't display old messages again of stations already logged
        }
        if(m_foxQSOinProgress.contains(houndCall) || m_foxQSO.contains(houndCall))
        {
          continue;
        }                      // still in the QSO map, or was (very) recently worked

        if(m_foxQSO.contains(houndCall) && !ui->cbRxAll->isChecked()) {
          continue;
        }                      // already worked
        auto const& entity = m_logBook.countries ()->lookup (houndCall);
        auto const& continent = AD1CCty::continent (entity.continent);

// If we are using a directed CQ, ignore Hound calls that do not comply.
        QString CQtext=ui->comboBoxCQ->currentText();
        if(CQtext.length()==5 and (continent!=CQtext.mid(3,2))) continue;
        int nCallArea=-1;
        if(CQtext.length()==4) {
          for(int i=houndCall.length()-1; i>0; i--) {
            if(houndCall.mid(i,1).toInt() > 0) nCallArea=houndCall.mid(i,1).toInt();
            if(houndCall.mid(i,1)=="0") nCallArea=0;
            if(nCallArea>=0) break;
          }
          if(nCallArea!=CQtext.mid(3,1).toInt()) continue;
        }
// This houndCall passes all tests, add it to the list.
        t = t + line + "  " + continent + "\n";
        m_nHoundsCalling++;                // Number of accepted Hounds to be sorted
      }
    }
    if(m_foxLogWindow) m_foxLogWindow->callers (nTotal);

// Sort and display accumulated list of Hound callers
    if(t.length()>30) {
      m_isort=ui->comboBoxHoundSort->currentIndex();
      QString t1=sortHoundCalls(t,m_isort,m_max_dB);
      ui->decodedTextBrowser->setHighlightedHoundText(t1);
    }
    QTextCursor cursor = ui->decodedTextBrowser->textCursor();
    cursor.setPosition(0);                                 // Set scroll at top, in preparation for highlighting messages
    ui->decodedTextBrowser->setTextCursor(cursor);
    f.close();
  }
}

void MainWindow::foxRxSequencer(QString msg, QString houndCall, QString rptRcvd)
{
/* Called from "readFromStdOut()" to process decoded messages of the form
 * "myCall houndCall R+rpt".
 *
 * If houndCall matches a callsign in one of our active QSO slots, we
 * prepare to send "houndCall RR73" to that caller.
*/
  if(m_foxQSO.contains(houndCall)) {
    m_foxQSO[houndCall].rcvd=rptRcvd.mid(1);  //Save report Rcvd, for the log
    m_foxQSO[houndCall].tFoxRrpt=m_tFoxTx;    //Save time R+rpt was received
    writeFoxQSO(" Rx:   " + msg.trimmed());
  } else {
    for(QString hc: m_foxQSO.keys()) {        //Check for a matching compound call
      if(hc.contains("/"+houndCall) or hc.contains(houndCall+"/")) {
        m_foxQSO[hc].rcvd=rptRcvd.mid(1);  //Save report Rcvd, for the log
        m_foxQSO[hc].tFoxRrpt=m_tFoxTx;    //Save time R+rpt was received
        writeFoxQSO(" Rx:   " + msg.trimmed());
      }
    }
  }
}

void MainWindow::updateFoxQSOsInProgressDisplay()
{

  ui->foxTxListTextBrowser->clear();
  for (int i = 0; i < m_foxQSOinProgress.count(); i++)
    {
      //First do those for QSOs in progress
      QString hc = m_foxQSOinProgress.at(i);
      QString status = m_foxQSO[hc].ncall > m_maxStrikes ? QString(" (rx) ") : QString(" ");
      QString str = (hc + "             ").left(13) + QString::number(m_foxQSO[hc].ncall) + status;
      ui->foxTxListTextBrowser->insertText(str, QColor{}, QColor{}, hc, "", QTextCursor::End);
    }
}

void MainWindow::clearSuperFoxPreparedTx()
{
  clearFoxTxMessages();
  if (float * w = nbm_foxwave_if_allocated ()) std::memset (w, 0, NBM_FOXWAVE_N * sizeof (float));   // voce 89: mai chiesta = gia' a zero
}

void MainWindow::abortSuperFoxTxStart()
{
  clearSuperFoxPreparedTx();
  m_btxok = false;
  m_tx_when_ready = false;
  if (g_iptt == 1 || m_transmitting) stopTx();
  auto_tx_mode(false);
}

bool MainWindow::foxTxSequencer()
{
/* Called from guiUpdate at the point where an FT8 Fox-mode transmission
 * is to be started.
 *
 * Determine what the Tx message(s) will be for each active slot, call
 * foxgen() to generate and accumulate the corresponding waveform.
*/

  qint64 now=QDateTime::currentMSecsSinceEpoch()/1000;
  QStringList list1;                        //Up to NSlots Hound calls to be sent RR73
  QStringList list2;                        //Up to NSlots Hound calls to be sent a report
  QString fm;                               //Fox message to be transmitted
  QString hc,hc1,hc2;                       //Hound calls
  QString t,rpt;
  qint32  islot=0;
  qint32  ncalls_sent=0;
  qint32  n1,n2,n3;
  int nMaxRemainingSlots=0;
  static unsigned int m_tFoxTxSinceOTP=99;

  m_tFoxTxSinceOTP++;
  m_tFoxTx++;                               //Increment Fox Tx cycle counter
  clearFoxTxMessages();

  if (m_config.superFox()) {
    qint32 const previousFoxTx0 = m_tFoxTx0;
    qint32 const previousFoxTxSinceCQ = m_tFoxTxSinceCQ;
    qint64 const previousFullFoxCallTime = m_fullFoxCallTime;
    QString const previousFirstMessage = m_fm1;
    bool const sendFreeText = ui->cbSendMsg->isChecked();
    QVector<SuperFoxTxPlanner::QsoState> qsos;
    qsos.reserve(m_foxQSO.size());
    for (auto it = m_foxQSO.constBegin(); it != m_foxQSO.constEnd(); ++it) {
      auto const& call = it.key();
      auto const& foxQSO = it.value();
      SuperFoxTxPlanner::QsoState qso;
      qso.call = call;
      qso.grid = foxQSO.grid;
      qso.sent = foxQSO.sent;
      qso.rcvd = foxQSO.rcvd;
      qso.ncall = foxQSO.ncall;
      qso.nRR73 = foxQSO.nRR73;
      qso.tFoxRrpt = foxQSO.tFoxRrpt;
      qso.tFoxTxRR73 = foxQSO.tFoxTxRR73;
      qsos.push_back(qso);
    }

    QVector<SuperFoxTxPlanner::QueuedHound> queuedHounds;
    queuedHounds.reserve(m_houndQueue.size());
    for (auto const& line : m_houndQueue) {
      queuedHounds.push_back(SuperFoxTxPlanner::parseQueuedHound(line));
    }

    auto const plan = SuperFoxTxPlanner::plan(qsos, m_foxQSOinProgress,
                                              queuedHounds, m_maxStrikes,
                                              sendFreeText);
    QVector<SuperFoxTxPlanner::Record> rr73Records;
    QVector<SuperFoxTxPlanner::Record> reportRecords;
    for (auto const& record : plan.records) {
      if (record.kind == SuperFoxTxPlanner::RecordKind::RR73) {
        rr73Records.push_back(record);
      } else {
        reportRecords.push_back(record);
      }
    }

    auto logCompletedQSO = [this] (QString const& houndCall) {
      auto alreadyLogged = m_loggedByFox[houndCall].contains(processedOperatingBand () + " ");
      auto const& qso = m_foxQSO[houndCall];
      if (!alreadyLogged) {
        auto QSO_time = QDateTime::currentDateTimeUtc();
        m_hisCall = houndCall;
        m_hisGrid = qso.grid;
        m_rptSent = qso.sent;
        m_rptRcvd = qso.rcvd;
        if (!m_foxLogWindow) on_fox_log_action_triggered();
        if (m_logBook.fox_log()->add_QSO(QSO_time, m_hisCall, m_hisGrid,
                                         m_rptSent, m_rptRcvd, processedOperatingBand ())) {
          writeFoxQSO(QString {" Log:  %1 %2 %3 %4 %5"}.arg(m_hisCall).arg(m_hisGrid)
                      .arg(m_rptSent).arg(m_rptRcvd).arg(processedOperatingBand ()));
          on_logQSOButton_clicked();
          QTimer::singleShot(13000, [=] {
            m_foxQSOinProgress.removeOne(houndCall);
            updateFoxQSOsInProgressDisplay();
          });
        }
        m_loggedByFox[houndCall] += (processedOperatingBand () + " ");
      } else {
        writeFoxQSO(QString {" Dup:  %1 %2 %3 %4 %5"}.arg(houndCall)
                    .arg(qso.grid).arg(qso.sent)
                    .arg(qso.rcvd).arg(processedOperatingBand ()));
      }
    };

    auto commitPlan = [this, &rr73Records, &reportRecords, &logCompletedQSO] {
      for (auto const& record : rr73Records) {
        auto& qso = m_foxQSO[record.call];
        qso.tFoxTxRR73 = m_tFoxTx;
        qso.nRR73++;
        logCompletedQSO(record.call);
      }

      int queuedReportsToRemove = 0;
      for (auto const& record : reportRecords) {
        auto& qso = m_foxQSO[record.call];
        if (record.fromQueue) {
          m_foxQSOinProgress.enqueue(record.call);
          qso.grid = record.grid;
          qso.sent = record.report;
          qso.ncall = 0;
          qso.nRR73 = 0;
          qso.rcvd = -99;
          qso.tFoxRrpt = -1;
          qso.tFoxTxRR73 = -1;
          queuedReportsToRemove++;
        }
        qso.ncall++;
      }

      for (int i = 0; i < queuedReportsToRemove && !m_houndQueue.isEmpty(); ++i) {
        m_houndQueue.dequeue();
      }
      if (queuedReportsToRemove > 0) refreshHoundQueueDisplay();
    };

    int const maxRows = sendFreeText ? 4 : 5;
    int const rowCount = qMin(maxRows, qMax(rr73Records.size(), reportRecords.size()));
    for (int i = 0; i < rowCount; ++i) {
      bool const hasRR73 = i < rr73Records.size();
      bool const hasReport = i < reportRecords.size();
      fm.clear();
      if (hasRR73 && hasReport) {
        auto const& rr73 = rr73Records.at(i);
        auto const& report = reportRecords.at(i);
        fm = Radio::base_callsign(rr73.call) + " RR73; " +
            Radio::base_callsign(report.call) + " <" + m_config.my_callsign() + "> " +
            report.report;
      } else if (hasRR73) {
        auto const& rr73 = rr73Records.at(i);
        fm = Radio::base_callsign(rr73.call) + " " + m_baseCall + " RR73";
      } else if (hasReport) {
        auto const& report = reportRecords.at(i);
        fm = Radio::base_callsign(report.call) + " " + m_baseCall + " " + report.report;
      }
      islot++;
      foxGenWaveform(islot - 1, fm);
    }

    if (islot == 0) {
      fm = ui->comboBoxCQ->currentText() + " " + m_config.my_callsign();
      if (!fm.contains("/")) {
        fm += " " + m_config.my_grid().mid(0, 4);
        m_fullFoxCallTime = now;
      }
      m_tFoxTx0 = m_tFoxTx;
      islot++;
      foxGenWaveform(islot - 1, fm);
    }

    foxcom_.nslots = islot;
    foxcom_.nfreq = ui->TxFreqSpinBox->value();
    if (m_config.split_mode()) foxcom_.nfreq = foxcom_.nfreq - m_operatingFrequency.audioOffset ();
    QString foxCall = m_config.my_callsign() + "         ";
    ::memcpy(foxcom_.mycall, foxCall.toLatin1(), sizeof foxcom_.mycall);
    bool bSuperFox = true;
    foxcom_.bMoreCQs = ui->cbMoreCQs->isChecked();
    foxcom_.bSendMsg = sendFreeText;
    ::memcpy(foxcom_.textMsg, m_freeTextMsg0.leftJustified(26, ' ').toLatin1(), 26);
    auto fname {QDir::toNativeSeparators(m_config.writeable_data_dir().absoluteFilePath("sfox_1.dat")).toLocal8Bit()};
    foxgen_(&bSuperFox, fname.constData(), (FCL)fname.size());
    if (!sfox_tx()) {
      --m_tFoxTx;
      --m_tFoxTxSinceOTP;
      m_tFoxTx0 = previousFoxTx0;
      m_tFoxTxSinceCQ = previousFoxTxSinceCQ;
      m_fullFoxCallTime = previousFullFoxCallTime;
      m_fm1 = previousFirstMessage;
      abortSuperFoxTxStart();
      return false;
    }

    commitPlan();
    displayFoxTxMsgs();
    writeFoxTxMsgs();
    m_tFoxTxSinceCQ++;

    for (QString houndCall: m_foxQSO.keys()) {
      auto& qso = m_foxQSO[houndCall];
      if (qso.ncall >= m_maxStrikes) qso.ncall++;
      bool b1 = ((m_tFoxTx - qso.tFoxRrpt) > 2 * m_maxFoxWait) &&
          (qso.tFoxRrpt > 0);
      bool b2 = ((m_tFoxTx - qso.tFoxTxRR73) > m_maxFoxWait) &&
          (qso.tFoxTxRR73 > 0);
      bool b3 = (qso.ncall >= m_maxStrikes + m_maxFoxWait);
      bool b4 = (qso.nRR73 >= m_maxStrikes);
      if (b1 or b2 or b3 or b4) {
        m_foxQSO.remove(houndCall);
        m_foxQSOinProgress.removeOne(houndCall);
      }
    }

    if (m_foxLogWindow) {
      update_foxLogWindow_rate();
      m_foxLogWindow->queued(m_foxQSOinProgress.count());
    }
    updateFoxQSOsInProgressDisplay();
    return true;
  }

  // Is it time for a stand-alone CQ?
  if(m_tFoxTxSinceCQ >= m_foxCQtime and ui->cbMoreCQs->isChecked()) {
    fm=ui->comboBoxCQ->currentText() + " " + m_config.my_callsign();
    if(!fm.contains("/")) {
      //If Fox is not a compound callsign, add grid to the CQ message.
      fm += " " + m_config.my_grid().mid(0,4);
      m_fullFoxCallTime=now;
    }
    m_tFoxTx0=m_tFoxTx;                     //Remember when we sent a CQ
    islot++;
    foxGenWaveform(islot-1,fm);
    goto Transmit;
  }

  // Maybe send out the freetext message?
  if (!m_config.superFox() && ui->cbSendMsg->isChecked() && (islot < m_Nslots)) {
    fm = m_freeTextMsg;
    islot++;
    foxGenWaveform(islot - 1, fm);
  }

#ifdef FOX_OTP
  // Send OTP message maybe for regular fox mode
  if (!m_config.superFox() && m_config.OTPEnabled() && (islot < m_Nslots) && (m_tFoxTxSinceOTP >= m_config.OTPinterval()))
  {
      // truncated callsign + OTP code (to be under 13 character limit of free text)
      QString trunc_call=m_config.my_callsign().left(6).split("/").at(0); // truncate callsign to 6 characters
      fm = trunc_call + "." + foxOTPcode(); // N5J-> N5J.123456, W1AW/7 -> W1AW.123456, 4U1IARU -> 4U1IAR.123456
      m_tFoxTxSinceOTP = 0;                     //Remember when we sent a Tx5
      islot++;
      foxGenWaveform(islot - 1, fm);
  }
#endif

//Compile list1: up to NSLots Hound calls to be sent RR73
  for(QString hc: m_foxQSO.keys()) {           //Check all Hound calls: First priority
    if(m_foxQSO[hc].tFoxRrpt<0) continue;
    if(m_foxQSO[hc].tFoxRrpt - m_foxQSO[hc].tFoxTxRR73 > 3) {
      //Has been a long time since we sent RR73
      if(list1.size()>=(m_Nslots - islot)) goto list1Done;
      list1 << hc;                          //Add to list1
      m_foxQSO[hc].tFoxTxRR73 = m_tFoxTx;   //Time RR73 is sent
      m_foxQSO[hc].nRR73++;                 //Increment RR73 counter
    }
  }

  for(QString hc: m_foxQSO.keys()) {           //Check all Hound calls: Second priority
    if(m_foxQSO[hc].tFoxRrpt<0) continue;
    if(m_foxQSO[hc].tFoxTxRR73 < 0) {
      //Have not yet sent RR73
      if(list1.size()>=(m_Nslots - islot)) goto list1Done;
      list1 << hc;                          //Add to list1
      m_foxQSO[hc].tFoxTxRR73 = m_tFoxTx;   //Time RR73 is sent
      m_foxQSO[hc].nRR73++;                 //Increment RR73 counter
    }
  }

  for(QString hc: m_foxQSO.keys()) {           //Check all Hound calls: Third priority
    if(m_foxQSO[hc].tFoxRrpt<0) continue;
    if(m_foxQSO[hc].tFoxTxRR73 <= m_foxQSO[hc].tFoxRrpt) {
      //We received R+rpt more recently than we sent RR73
      if(list1.size()>=(m_Nslots - islot)) goto list1Done;
      list1 << hc;                          //Add to list1
      m_foxQSO[hc].tFoxTxRR73 = m_tFoxTx;   //Time RR73 is sent
      m_foxQSO[hc].nRR73++;                 //Increment RR73 counter
    }
  }

list1Done:
//Compile list2: Up to Nslots Hound calls to be sent a report.
// For Superfox, up to 5 RR73, but only 4 callsigns with reports. m_NSlots should be 5 for SF.
  nMaxRemainingSlots = (m_config.superFox()) ? m_Nslots - 1 : m_Nslots;
  if(m_config.superFox() and ui->cbSendMsg->isChecked()) nMaxRemainingSlots=4;
  for(int i=0; i<m_foxQSOinProgress.count(); i++) {
    //First do those for QSOs in progress
    hc=m_foxQSOinProgress.at(i);
    if((m_foxQSO[hc].tFoxRrpt < 0) and (m_foxQSO[hc].ncall < m_maxStrikes)) {
      //Sent him a report and have not received R+rpt: call him again
      if(list2.size()>=(nMaxRemainingSlots - islot)) goto list2Done;
      list2 << hc;                          //Add to list2
      if(list2.size() == nMaxRemainingSlots) goto list2Done;
    }
  }

  while(!m_houndQueue.isEmpty()) {
    //Start QSO with a new Hound
    if (list2.size() == (nMaxRemainingSlots - islot))
    {
      break;
    }
    t=m_houndQueue.dequeue();             //Fetch new hound from queue
    int i0=t.indexOf(" ");
    hc=t.mid(0,i0);                       //hound call
    list2 << hc;                          //Add new Hound to list2
    m_foxQSOinProgress.enqueue(hc);       //Put him in the QSO queue
    m_foxQSO[hc].grid=t.mid(16,4);        //Hound grid
    rpt=t.mid(12,3);                      //report to send Hound
    m_foxQSO[hc].sent=rpt;                //Report to send him
    m_foxQSO[hc].ncall=0;                 //Start a new Hound
    m_foxQSO[hc].nRR73 = 0;               //Have not sent RR73
    m_foxQSO[hc].rcvd = -99;              //Have not received R+rpt
    m_foxQSO[hc].tFoxRrpt = -1;           //Have not received R+rpt
    m_foxQSO[hc].tFoxTxRR73 = -1;         //Have not sent RR73
    refreshHoundQueueDisplay();
  }

list2Done:

  n1=list1.size();
  n2=list2.size();
  n3=qMax(n1,n2);
  if(n3>m_Nslots) n3=m_Nslots;
  for(int i=0; i<n3; i++) {
    hc1="";
    fm="";
    if(i<n1 and i<n2) {
      hc1=list1.at(i);
      hc2=list2.at(i);
      m_foxQSO[hc2].ncall++;
      fm = Radio::base_callsign(hc1) + " RR73; " + Radio::base_callsign(hc2) +
          " <" + m_config.my_callsign() + "> " + m_foxQSO[hc2].sent;
    }
    if(i<n1 and i>=n2) {
      hc1=list1.at(i);
      fm = Radio::base_callsign(hc1) + " " + m_baseCall + " RR73";                 //Standard FT8 message
    }

    if(hc1!="") {
      auto already_logged = m_loggedByFox[hc1].contains(processedOperatingBand () + " ");   // already logged this call on this band?

      if (!already_logged) { // Log this QSO!
        auto QSO_time = QDateTime::currentDateTimeUtc ();
        m_hisCall=hc1;
        m_hisGrid=m_foxQSO[hc1].grid;
        m_rptSent=m_foxQSO[hc1].sent;
        m_rptRcvd=m_foxQSO[hc1].rcvd;
        if (!m_foxLogWindow) on_fox_log_action_triggered ();
        if (m_logBook.fox_log ()->add_QSO (QSO_time, m_hisCall, m_hisGrid, m_rptSent, m_rptRcvd, processedOperatingBand ()))
          {
            writeFoxQSO (QString {" Log:  %1 %2 %3 %4 %5"}.arg (m_hisCall).arg (m_hisGrid)
                         .arg (m_rptSent).arg (m_rptRcvd).arg (processedOperatingBand ()));
            on_logQSOButton_clicked ();
            QTimer::singleShot (13000, this, [=] {
                m_foxQSOinProgress.removeOne(hc1); //Remove from In Progress window
                updateFoxQSOsInProgressDisplay();  //Update InProgress display after Tx is complete
            });
          }
          m_loggedByFox[hc1] += (processedOperatingBand () + " ");
        }
      else
        {
          // note that this is a duplicate
          writeFoxQSO(QString{" Dup:  %1 %2 %3 %4 %5"}.arg(m_hisCall).arg(m_hisGrid)
                              .arg(m_rptSent).arg(m_rptRcvd).arg(processedOperatingBand ()));
        }
    }

    if(i<n2 and fm=="") {
      hc2=list2.at(i);
      m_foxQSO[hc2].ncall++;
      fm = Radio::base_callsign(hc2) + " " + m_baseCall + " " + m_foxQSO[hc2].sent; //Standard FT8 message
    }
    islot++;
    ncalls_sent++;
    foxGenWaveform(islot-1,fm);                             //Generate tx waveform
  }

  if(islot < m_Nslots) {
    //At least one slot is still open
    if(ncalls_sent==0 or ((m_tFoxTx-m_tFoxTx0>=4) and ui->cbMoreCQs->isChecked())) {
      //Roughly every 4th Tx sequence, put a CQ message in an otherwise empty slot
      fm=ui->comboBoxCQ->currentText() + " " + m_config.my_callsign();
      if(!fm.contains("/")) {
        fm += " " + m_config.my_grid().mid(0,4);
        m_tFoxTx0=m_tFoxTx;                                //Remember when we send a CQ
        m_fullFoxCallTime=now;
      }
      islot++;
      foxGenWaveform(islot-1,fm);
    }
  }

Transmit:
  foxcom_.nslots=islot;
  foxcom_.nfreq=ui->TxFreqSpinBox->value();
  if(m_config.split_mode()) foxcom_.nfreq = foxcom_.nfreq - m_operatingFrequency.audioOffset ();  //Fox Tx freq
  QString foxCall=m_config.my_callsign() + "         ";
  ::memcpy(foxcom_.mycall, foxCall.toLatin1(),sizeof foxcom_.mycall);   //Copy Fox callsign into foxcom_
  bool bSuperFox=m_config.superFox();
  foxcom_.bMoreCQs=ui->cbMoreCQs->isChecked();
  foxcom_.bSendMsg=ui->cbSendMsg->isChecked();
  ::memcpy(foxcom_.textMsg, m_freeTextMsg0.leftJustified(26,' ').toLatin1(),26);
  auto fname {QDir::toNativeSeparators(m_config.writeable_data_dir().absoluteFilePath("sfox_1.dat")).toLocal8Bit()};
  foxgen_(&bSuperFox, fname.constData(), (FCL)fname.size());
  if(bSuperFox) {
    if(sfox_tx()) {
      displayFoxTxMsgs();
      writeFoxTxMsgs();
    }
  }
  m_tFoxTxSinceCQ++;

  for(QString hc: m_foxQSO.keys()) {               //Check for strikeout or timeout
    if(m_foxQSO[hc].ncall>=m_maxStrikes) m_foxQSO[hc].ncall++;
    bool b1=((m_tFoxTx - m_foxQSO[hc].tFoxRrpt) > 2*m_maxFoxWait) and
        (m_foxQSO[hc].tFoxRrpt > 0);
    bool b2=((m_tFoxTx - m_foxQSO[hc].tFoxTxRR73) > m_maxFoxWait) and
        (m_foxQSO[hc].tFoxTxRR73>0);
    bool b3=(m_foxQSO[hc].ncall >= m_maxStrikes+m_maxFoxWait);
    bool b4=(m_foxQSO[hc].nRR73 >= m_maxStrikes);
    if(b1 or b2 or b3 or b4) {
      m_foxQSO.remove(hc);
      m_foxQSOinProgress.removeOne(hc);
    }
  }

  if (m_foxLogWindow)
    {
      update_foxLogWindow_rate();
      m_foxLogWindow->queued (m_foxQSOinProgress.count ());
    }
  updateFoxQSOsInProgressDisplay();
  return true;
}

void MainWindow::update_foxLogWindow_rate()
{
  if (m_foxLogWindow) {
    m_foxLogWindow->rate(m_logBook.fox_log()->rate());
  }
}

void MainWindow::refreshHoundQueueDisplay()
{
  ui->houndQueueTextBrowser->clear();
  for (QString line: m_houndQueue) {
    auto hc = line.mid(0, 12).trimmed();
    ui->houndQueueTextBrowser->insertText(line, QColor{}, QColor{}, hc, "", QTextCursor::End);
  }
}

void MainWindow::doubleClickOnFoxQueue(QString const& houndLine, QString const&, Qt::KeyboardModifiers modifiers)
{
  QString houndCall=houndLine.mid(0,12).trimmed();

  if (modifiers == (Qt::AltModifier))
    {
      //Alt-click on a Fox queue entry - put on top of queue
      if (FoxOperatorActions::moveQueuedHoundToFront (m_houndQueue, houndLine))
        {
          refreshHoundQueueDisplay();
        }
    } else
    {
      if (FoxOperatorActions::removeQueuedHound (m_houndQueue, houndLine))
        {
          writeFoxQSO(" Del:  " + houndCall);
          refreshHoundQueueDisplay();
        }
    }
}

void MainWindow::doubleClickOnFoxInProgress(QString const& houndLine, QString const&, Qt::KeyboardModifiers modifiers)
{
  if (modifiers == 0)
    {
      if (FoxOperatorActions::timeoutIfActive (m_foxQSOinProgress, m_foxQSO, houndLine,
                                                m_maxStrikes + 1))
        {
          updateFoxQSOsInProgressDisplay();
        }
    }
}

void MainWindow::foxQueueTopCallCommand()
{
  if(SpecOp::FOX==m_specOp && m_houndQueue.count() < MAX_HOUNDS_IN_QUEUE)
    {

      QTextCursor cursor = ui->decodedTextBrowser->textCursor();
      cursor.setPosition(cursor.selectionStart());
      QString houndCallLine = cursor.block().text();

      writeFoxQSO(" QTop:  " + houndCallLine);
      selectHound(houndCallLine, true);  // alt double-click gets put at top of queue
    }
}

void MainWindow::foxGenWaveform(int i,QString fm)
{
//Generate and accumulate the Tx waveform
  fm += "                                        ";
  fm=fm.mid(0,40);
  if(fm.mid(0,3)=="CQ ") m_tFoxTxSinceCQ=-1;

  QString txModeArg;
  txModeArg = txModeArg.asprintf("FT8fox %d",i+1);
  int nfreq=ui->TxFreqSpinBox->value()+60*i;
  bool const superFoxTx = m_config.superFox() && SpecOp::FOX==m_specOp;

  foxcom_.i3bit[i]=0;
  if(fm.indexOf("<")>0) foxcom_.i3bit[i]=1;
  strncpy(&foxcom_.cmsg[i][0],fm.toLatin1(),40);   //Copy this message into cmsg[i]
  if(i==0) m_fm1=fm;

  if(superFoxTx) return;

  ui->decodedTextBrowser2->displayTransmittedText(fm.trimmed(), txModeArg,
        nfreq,m_bFastMode,m_TRperiod,m_config.superFox());
  QString t;
  t = t.asprintf(" Tx%d:  ",i+1);
  writeFoxQSO(t + fm.trimmed());
}

void MainWindow::displayFoxTxMsgs()
{
  for(auto const& message: superFoxTxMessages()) {
    QString txModeArg;
    txModeArg = txModeArg.asprintf("FT8fox %d",message.slot);
    if(message.slot==1 && foxcom_.bSendMsg) {
      QString const freeText = QString::fromLatin1(foxcom_.textMsg,
          sizeof foxcom_.textMsg).trimmed();
      ui->decodedTextBrowser2->displayTransmittedText(freeText, txModeArg,
             750,m_bFastMode,m_TRperiod,m_config.superFox());
    }
    ui->decodedTextBrowser2->displayTransmittedText(message.text, txModeArg,
          750,m_bFastMode,m_TRperiod,m_config.superFox());

    QString prefix;
    prefix = prefix.asprintf(" Tx%d:  ",message.slot);
    writeFoxQSO(prefix + message.text);
  }
}

void MainWindow::writeFoxTxMsgs() {
  for(auto const& message: superFoxTxMessages()) {
    write_all("Tx", message.text);
  }
  QString const t = QString::fromLatin1(foxcom_.textMsg, sizeof foxcom_.textMsg).trimmed();
  if (foxcom_.bSendMsg) {
    write_all("Tx", "-Free Text- "+t);
  }
  if (foxcom_.bMoreCQs) {
    write_all("Tx", "-MoreCQs- ");
  }
}
  void MainWindow::writeFoxQSO(QString const& msg)
{
  QString t;
  t = t.asprintf("%3d%3d%3d",m_houndQueue.count(),m_foxQSOinProgress.count(),m_foxQSO.count());
  QFile f {m_config.writeable_data_dir ().absoluteFilePath ("FoxQSO.txt")};
  if (f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append)) {
    QTextStream out(&f);
    out << QDateTime::currentDateTimeUtc().toString("yyyy-MM-dd hh:mm:ss") << "  "
#if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
        << Qt::fixed
#else
        << fixed
#endif
        << qSetRealNumberPrecision (3) << (m_operatingFrequency.rx ()/1.e6)
        << t << msg
#if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
        << Qt::endl
#else
        << endl
#endif
      ;
    f.close();
  } else {
    MessageBox::warning_message (this, tr("File Open Error"),
      tr("Cannot open \"%1\" for append: %2").arg(f.fileName()).arg(f.errorString()));
  }
}

/*################################################################################### */
void MainWindow::foxTest()
{
  QString curdir = QDir::currentPath();
  bool b_hounds_written = false;

  QFile fdiag(m_config.writeable_data_dir ().absoluteFilePath("diag.txt"));
  if(!fdiag.open(QIODevice::WriteOnly | QIODevice::Text)) return;

  QFile f(m_config.writeable_data_dir ().absoluteFilePath("steps.txt"));
  if(!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
    fdiag.write("Cannot open steps.txt");
    return;
  }

  QTextStream s(&f);
  QTextStream sdiag(&fdiag);

  QFile fhounds(m_config.temp_dir().absoluteFilePath("houndcallers.txt"));
  if(!fhounds.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
    {
      sdiag << "can't write to houndcallers.txt";
      return;
    }
  QTextStream houndstream(&fhounds);

  QString line;
  QString t;
  QString msg;
  QString hc1;
  QString rptRcvd;
  qint32 n=0;

  while(!s.atEnd()) {
    line=s.readLine();
    if(line.length()==0) continue;
    if(line.mid(0,4).toInt()==0) line="                                     " + line;
    if(line.contains("NSlots")) {
      n=line.mid(44,1).toInt();
      ui->sbNslots->setValue(n);
    }
    if(line.contains("Sel:")) {
      t=line.mid(43,6) + "       " + line.mid(54,4) + "   " + line.mid(50,3);
      selectHound(t, false);
    }
    auto line_trimmed = line.trimmed();
    if(line_trimmed.startsWith("Hound:")) {
      t=line_trimmed.mid(6,-1).trimmed();
      b_hounds_written = true;
      houndstream << t
#if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
        << Qt::endl
#else
        << endl
#endif
      ;
    }

    if(line.contains("Del:")) {
      int i0=line.indexOf("Del:");
      hc1=line.mid(i0+6);
      int i1=hc1.indexOf(" ");
      hc1=hc1.mid(0,i1);

      writeFoxQSO(" Del:  " + hc1);
      QQueue<QString> tmpQueue;
      while(!m_houndQueue.isEmpty()) {
        t=m_houndQueue.dequeue();
        QString hc=t.mid(0,6).trimmed();
        if(hc != hc1) tmpQueue.enqueue(t);
      }
      m_houndQueue.swap(tmpQueue);
      refreshHoundQueueDisplay();
    }
    if(line.contains("Rx:"))  {
      msg=line.mid(37+6);
      t=msg.mid(24);
      int i0=t.indexOf(" ");
      hc1=t.mid(i0+1);
      int i1=hc1.indexOf(" ");
      hc1=hc1.mid(0,i1);
      int i2=qMax(msg.indexOf("R+"),msg.indexOf("R-"));
      if(i2>10) {
        rptRcvd=msg.mid(i2,4);
        foxRxSequencer(msg,hc1,rptRcvd);
      }
    }
    if(line.contains("Tx1:")) {
      if (!foxTxSequencer()) return;
    } else {
      t = t.asprintf("%3d %3d %3d %3d %5d   ",m_houndQueue.count(),
                m_foxQSOinProgress.count(),m_foxQSO.count(),
                m_loggedByFox.count(),m_tFoxTx);
      sdiag << t << line.mid(37).trimmed() << "\n";
    }
  }
  if (b_hounds_written)
    {
      fhounds.close();
      houndCallers();
    }
}

void MainWindow::write_all(QString txRx, QString message,
                           DecodeOperatingContext const * context)
{
  if (!(ui->actionDisable_writing_of_ALL_TXT->isChecked())) {
  QString line;
  QString t;
  QString msg;
  QString mode_string;
  QString file_name="ALL.TXT";
  // D5: le righe dei modi MS di MSHV portano il nome del loro modo, non MSK144
  QString const fastMode = !m_nbmFastModeLabel.isEmpty () ? m_nbmFastModeLabel
    : (txRx.startsWith ("Tx") && nbmMsTxModeId () > 0 && m_nbmPing ? m_nbmPing->msMode () : m_mode);
  auto const mode = context ? context->mode : fastMode;
  auto const specOp = context ? context->specOp : m_specOp;
  auto const superFox = context ? context->superFox : m_config.superFox ();
  auto const diskData = context ? context->diskData : m_diskData;
  auto const periodFrequency = context ? context->periodFrequency
    : (m_nbmFastFreqOverride ? m_nbmFastFreqOverride : m_freqNominalPeriod);   // D5/S: secondo canale SDR
  auto const sequenceStart = context ? context->sequenceStart : m_dateTimeSeqStart;
  QRegularExpression verified_call_regex {"[A-Z0-9/]+\\sverified\\s*"};

  if(mode!="Echo") {
    if (message.size () > 5 && message[4]==' ') {
      msg=message.mid(4,-1);
    } else {
      msg=message.mid(6,-1);
    }

    if (message.size () > 19 && message[19]=='#') {
      mode_string="JT65  ";
    } else if (message.size () > 19 && message[19]=='@') {
      mode_string="JT9   ";
    } else if(mode=="Q65") {
      auto const period = context ? context->trPeriod : m_TRperiod;
      auto const submode = context ? context->submode : m_nSubMode;
      mode_string = "Q65-" + QString::number(period) + QChar('A' + submode);
    } else {
      mode_string=mode.leftJustified(6,' ');
    }

    if(mode_string=="FT8   " and txRx=="Tx" and superFox and
       specOp==SpecOp::FOX) mode_string="FT8_SF";

    if(mode_string=="FT8   " and superFox and
       specOp==SpecOp::HOUND) mode_string="FT8_SH";

    if (mode_string == "FT8_SH" && verified_call_regex.match(message).hasMatch()) {
      msg = "               "+message;
    } else {
      msg = msg.mid(0, 15) + msg.mid(18, -1);
    }

    int const txFrequency = mode=="JTTY"
      ? ui->TxFreqSpinBox_2->value() : ui->TxFreqSpinBox->value();
    t = t.asprintf("%5d",txFrequency);
    if (txRx=="Tx") msg="   0  0.0" + t + " " + message;
    if (mode=="JTTY" and txRx=="Rx") {
      auto const decoded = Jtty::parseDecodeLine(message, true);
      int const frequency = decoded.valid
        ? decoded.frequency : ui->RxFreqSpinBox_2->value();
      t = t.asprintf("%5d", frequency);
      msg=QStringLiteral("%1  0.0").arg(decoded.snr, 4) + t + " " + decoded.message;
    }
    auto time = QDateTime::currentDateTimeUtc ();
    if( (txRx=="Rx" || txRx=="Ck") && (context || !m_bFastMode) ) time=sequenceStart;

  if (txRx=="Rx") {
     t = t.asprintf("%10.3f ",periodFrequency/1.e6);
  } else {
     t = t.asprintf("%10.3f ",m_operatingFrequency.rx ()/1.e6);
  }
    if (diskData and !(mode=="JTTY" and txRx=="Tx")) {
      if (m_fileDateTime.size()==11) {
        line=m_fileDateTime + "  " + t + txRx + " " + mode_string + msg;
      } else {
        line=m_fileDateTime + t + txRx + " " + mode_string + msg;
      }
    } else {
      line=time.toString("yyMMdd_hhmmss") + t + txRx + " " + mode_string + msg;
    }

    if (ui->actionSplit_ALL_TXT_yearly->isChecked()) file_name=(time.toString("yyyy") + "-" + "ALL.TXT");
    if (ui->actionSplit_ALL_TXT_monthly->isChecked()) file_name=(time.toString("yyyy-MM") + "-" + "ALL.TXT");
    if (mode=="WSPR") file_name="ALL_WSPR.TXT";
  } else {
    file_name="all_echo.txt";
    line=message;
  }

  // IC8TEM-Claude (12/12, voce 390 C1, IC8TEM: «C1 C2 C3 C4 D1 D3»): prima ALL.TXT si apriva e chiudeva a ogni
  // riga (20-80 volte a periodo nel thread della GUI; su Win7 con l'antivirus ogni chiusura costa 0,3-2 ms). Ora il
  // file resta aperto per la raffica di righe di una passata del decoder e si chiude 1 s dopo la prima riga
  // (m_allTxtClose), cosi' resta libero quasi sempre (cancellazione, programmi esterni). Si riapre se cambia il nome
  // (divisione per anno/mese, ALL_WSPR, all_echo, cartella dei dati). Flush a ogni riga: chi legge vede sempre righe
  // intere. Revisione: prima di scrivere si va alla fine vera del file, perche' su Windows l'Append di QFile e' solo
  // un seek all'apertura e un altro scrittore (wsprd su ALL_WSPR.TXT) avrebbe visto le sue righe sovrascritte.
  auto const allPath = m_config.writeable_data_dir().absoluteFilePath(file_name);
  if (m_allTxtFile.isOpen () && m_allTxtFile.fileName () != allPath) m_allTxtFile.close ();
  if (!m_allTxtFile.isOpen ())
    {
      m_allTxtFile.setFileName (allPath);
      if (m_allTxtFile.open (QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append))
        {
          if (!m_allTxtClose)
            {
              m_allTxtClose = new QTimer {this};
              m_allTxtClose->setSingleShot (true);
              connect (m_allTxtClose, &QTimer::timeout, this, [this] {m_allTxtFile.close ();});
            }
          m_allTxtClose->start (1000);
        }
    }
  auto& f = m_allTxtFile;
  if (f.isOpen ()) {
    f.seek (f.size ());
    QTextStream out(&f);
    out << line.trimmed()
#if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
        << Qt::endl
#else
        << endl
#endif
      ;
    out.flush ();
    f.flush ();
  } else {
    auto const& message2 = tr ("Cannot open \"%1\" for append: %2")
        .arg (f.fileName ()).arg (f.errorString ());
    // IC8TEM-Claude (17/12, voce 487, IC8TEM: «cerca prima eventuali fonti di blocco del programma»): write_all si
    // chiama per ogni riga decodificata; con ALL.TXT bloccato (antivirus, editor) partiva un avviso modale per riga,
    // uno sopra l'altro (ogni exec annidato fa partire il singleShot seguente): decine di finestre per periodo e un
    // programma che sembra fermo. Ora un solo avviso aperto alla volta; gli altri casi vanno nel registro.
    LOG_WARN ("ALL.TXT: " << message2.toStdString ());
    if (!nbm_all_box_open)
      {
        nbm_all_box_open = true;
        QTimer::singleShot (0, this, [=] {                   // don't block guiUpdate
          MessageBox::warning_message(this, tr ("Log File Error"), message2);
          nbm_all_box_open = false; });
      }
  }
 }
}

void MainWindow::chkFT4()
{
  if(m_mode!="FT4") return;
  ui->cbAutoSeq->setEnabled(true);
  ui->respondComboBox->setVisible(true);
  ui->respondComboBox->setEnabled(true);
  ui->labDXped->setVisible(m_specOp!=SpecOp::NONE);
  ui->respondComboBox->setVisible(ui->cbAutoSeq->isChecked());

  m_specOp=m_config.special_op_id();
  if(m_specOp!=SpecOp::NONE and m_specOp!=SpecOp::FOX and m_specOp!=SpecOp::HOUND) {
    QString t0 = specOpLabel();
    if(t0.isEmpty()) {
      ui->labDXped->setVisible(false);
    } else {
      ui->labDXped->setVisible(true);
      ui->labDXped->setText(t0);
    }
    if(m_specOp!=SpecOp::Q65_PILEUP) on_contest_log_action_triggered();
  }
  if (SpecOp::HOUND == m_specOp or SpecOp::FOX == m_specOp) {
    ui->labDXped->setVisible(false);
  }

}


void MainWindow::set_mode (QString const& mode, ModeEntry::RetunePolicy policy)
{
  requestModeChange ({mode, policy});
}

void MainWindow::configActiveStations()
{
  if (m_ActiveStationsWidget) {
    auto displayMode = ActiveStations::DisplayMode::Standard;
    if (m_mode == "Q65") {
      displayMode = m_specOp == SpecOp::Q65_PILEUP
        ? ActiveStations::DisplayMode::Q65Pileup : ActiveStations::DisplayMode::Q65;
    } else if (m_mode == "FT8" && m_specOp == SpecOp::FOX) {
      displayMode = ActiveStations::DisplayMode::Fox;
    }
    m_ActiveStationsWidget->displayRecentStations(displayMode, "");
  }
}

void MainWindow::remote_configure (QString const& mode, quint32 frequency_tolerance
                                   , QString const& submode, bool fast_mode, quint32 tr_period, quint32 rx_df
                                   , QString const& dx_call, QString const& dx_grid, bool generate_messages)
{
  auto apply = [this, frequency_tolerance, submode, fast_mode, tr_period, rx_df,
                dx_call, dx_grid, generate_messages] {
    applyRemoteConfiguration (frequency_tolerance, submode, fast_mode, tr_period,
                              rx_df, dx_call, dx_grid, generate_messages);
  };
  if (m_modeEntries.active () || (!mode.isEmpty () && mode != m_mode))
    {
      auto const target = mode.isEmpty () ? m_mode : mode;
      auto const policy = mode.isEmpty () ? ModeEntry::RetunePolicy::Preserve : ModeEntry::RetunePolicy::Working;
      // IC8TEM-Claude (11/12, voce 270): un programma via UDP non apre il popup di Q65/JT65 bloccati (barra di stato)
      ++m_nbmExpQuiet;
      requestModeChange ({target, policy}, std::move (apply));
      --m_nbmExpQuiet;
      return;
    }
  apply ();
}

void MainWindow::applyRemoteConfiguration (quint32 frequency_tolerance
                                   , QString const& submode, bool fast_mode, quint32 tr_period, quint32 rx_df
                                   , QString const& dx_call, QString const& dx_grid, bool generate_messages)
{
  auto is_FST4W = "FST4W" == m_mode;
  if (frequency_tolerance != quint32_max && (nbm::shown (ui->sbFtol) || is_FST4W))
    {
      m_block_udp_status_updates = true;
      if (is_FST4W)
        {
          ui->sbFST4W_FTol->setValue (frequency_tolerance);
        }
      else
        {
          ui->sbFtol->setValue (frequency_tolerance);
        }
      m_block_udp_status_updates = false;
    }
  if (submode.size () && nbm::shown (ui->sbSubmode))
    {
      ui->sbSubmode->setValue (submode.toUpper ().at (0).toLatin1 () - 'A');
    }
  if (nbm::shown (ui->cbFast9) && ui->cbFast9->isChecked () != fast_mode)
    {
      if (m_modeSetupActive && m_mode == "JT9")
        {
          ui->cbFast9->setChecked (fast_mode);
          m_bFast9 = fast_mode;
          QScopedValueRollback<bool> const preserve_parameters {blocked, true};
          setupJT9 ();
        }
      else ui->cbFast9->click ();
    }
  if (tr_period != quint32_max && nbm::shown (ui->sbTR))
    {
      if (is_FST4W)
        {
          ui->sbTR_FST4W->setValue (tr_period);
          ui->sbTR_FST4W->interpretText ();
        }
      else
        {
          ui->sbTR->setValue (tr_period);
          ui->sbTR->interpretText ();
        }
    }
  // IC8TEM-Claude (16/12, voce 445 (1.7), bozzetti approvati da IC8TEM: «Tutto»): nella vista compatta la casella sta
  // nella scheda dei comandi nascosta dalla vista e isVisible () diceva no: l'Rx DF mandato da JTAlert via UDP era
  // ignorato solo li'. Come F Tol qui sopra: conta se e' nascosta per il modo, non per la vista (voce 420). In FST4W
  // ora si applica anche alla sua casella sbFST4W_RxFreq (prima ramo mai raggiunto: RxFreqSpinBox nascosta per il modo)
  if (rx_df != quint32_max && (nbm::shown (ui->RxFreqSpinBox) || is_FST4W))
    {
      m_block_udp_status_updates = true;
      if (is_FST4W)
        {
          ui->sbFST4W_RxFreq->setValue (rx_df);
          ui->sbFST4W_RxFreq->interpretText ();
        }
      else
        {
          ui->RxFreqSpinBox->setValue (rx_df);
          ui->RxFreqSpinBox->interpretText ();
        }
      m_block_udp_status_updates = false;
    }
  // IC8TEM-Claude (16/12, voce 450, IC8TEM: «Segnale remoto nell'UDP»): DX call di una stazione sentita solo da un
  // ricevitore lontano non applicato (con la TX accesa partirebbe la chiamata); il resto di Configure vale
  bool const nbmDivRemoteDx = dx_call.size () && nbmDivRefuseUdpDxCall (dx_call);
  if (dx_call.size () && !nbmDivRemoteDx && nbm::shown (ui->dxCallEntry))
    {
      ui->dxCallEntry->setText (dx_call);
    }
  if (dx_grid.size () && !nbmDivRemoteDx && nbm::shown (ui->dxGridEntry))
    {
      ui->dxGridEntry->setText (dx_grid);
    }
  if (generate_messages && !nbmDivRemoteDx && nbm::shown (ui->genStdMsgsPushButton))
    {
      ui->genStdMsgsPushButton->click ();
    }
  if (m_config.udpWindowToFront ())
    {
      show ();
      raise ();
      activateWindow ();
    }
  if (m_config.udpWindowRestore () && isMinimized ())
    {
      showNormal ();
      raise ();
    }
  tx_watchdog (false);
  QApplication::alert (this);
}

// AnnotationInfo from a UDP server: a value per Hound callsign, shown in the Score column of the Fox
// "Stations calling" list and used by its "User defined" sort. A sort_order of 0xFFFFFFFF removes the
// callsign's value; the callsign "CLEARALL!" removes them all.
void MainWindow::annotate_callsign(QString const &callsign, bool sort_order_provided, quint32 sort_order) {
  // if callsign is CLEARALL! clear the list
  if (callsign == "CLEARALL!") {
    m_annotated_callsigns.clear();
    return;
  }
  if (sort_order_provided) {
    if (sort_order == quint32_max)
      m_annotated_callsigns.remove(callsign);
    else
      m_annotated_callsigns[callsign] = sort_order;
  }
}

QString MainWindow::WSPR_message()
{
  QString sdBm,msg0,msg1,msg2;
  sdBm = sdBm.asprintf(" %d",m_dBm);
  m_tx=1-m_tx;
  int i2=m_config.my_callsign().indexOf("/");
  if(i2>0
     || (6 == m_config.my_grid ().size ()
         && !ui->WSPR_prefer_type_1_check_box->isChecked ())) {
    if(i2<0) {                                                 // "Type 2" WSPR message
      msg1=m_config.my_callsign() + " " + m_config.my_grid().mid(0,4) + sdBm;
    } else {
      msg1=m_config.my_callsign() + sdBm;
    }
    msg0="<" + m_config.my_callsign() + "> " + m_config.my_grid();
    if(m_mode=="WSPR") msg0 += sdBm;
    if(m_tx==0) msg2=msg0;
    if(m_tx==1) msg2=msg1;
  } else {
    msg2=m_config.my_callsign() + " " + m_config.my_grid().mid(0,4) + sdBm; // Normal WSPR message
  }
  return msg2;
}









bool MainWindow::sfox_tx() {
  auto fname{QDir::toNativeSeparators(m_config.writeable_data_dir().absoluteFilePath("sfox_1.dat")).toLocal8Bit()};
  QString ckey{"OTP:000000"};
  int pack_error {0};
  LOG_INFO(QString("sfox_tx: OTP code is %1").arg(foxOTPcode()));
#ifdef FOX_OTP
  qint32 otp_key = 0;
  if (m_config.OTPEnabled())
  {
    // IC8TEM-Claude (10/12, voce 153, revisione): il seme OTP non si scrive nel registro (va nel pacchetto per l'assistenza)
    LOG_INFO(QString("TOTP: Generating OTP key (seed of %1 characters)").arg(m_config.OTPSeed().length()));
      if (m_config.OTPSeed().length() == 16) {
        QString output=foxOTPcode();
        if (6 == output.length())
        {
          otp_key = QString(output).toInt();
          LOG_INFO(QString("TOTP SF: %1 [%2]").arg(output).arg(otp_key).toStdString());
        } else
        {
          otp_key = 0;
          LOG_INFO(QString("TOTP SF: Incorrect length"));
        }
        ckey=(QString("OTP:%1").arg(otp_key));
      } else
      {
        showStatusMessage (tr ("TOTP SF: seed not long enough."));
        LOG_INFO(QString("TOTP SF: seed not long enough"));
      }
  }
#endif
  sftx_sub_(ckey.toLatin1().constData(), &pack_error, (FCL)ckey.size());
  if(pack_error != 0) {
    QString message;
    switch(pack_error) {
    case SuperFoxPackBadToken:
      message = tr ("SuperFox Tx stopped: invalid message tokens.");
      break;
    case SuperFoxPackBadOtp:
      message = tr ("SuperFox Tx stopped: invalid verification code.");
      break;
    case SuperFoxPackBadCq:
      message = tr ("SuperFox Tx stopped: invalid CQ call or grid.");
      break;
    case SuperFoxPackBadCall:
      message = tr ("SuperFox Tx stopped: invalid callsign.");
      break;
    case SuperFoxPackBadReport:
      message = tr ("SuperFox Tx stopped: report is outside the "
                    "SuperFox range.");
      break;
    case SuperFoxPackBadFreeText:
      message = tr ("SuperFox Tx stopped: free text contains unsupported "
                    "characters.");
      break;
    default:
      message = tr ("SuperFox Tx stopped: message could not be packed.");
      break;
    }
    showStatusMessage (message);
    LOG_WARN(QString("%1 Error code: %2").arg(message).arg(pack_error));
    return false;
  }
  sfox_wave_gfsk_();
  return true;
}








void MainWindow::on_actionDefault_event_logging_triggered()
{
#if defined(Q_OS_WIN)
    QFile::remove (QDir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)}.absoluteFilePath ("wsjtx_log_config.ini"));
#else
    QFile::remove (QDir {QStandardPaths::writableLocation (QStandardPaths::ConfigLocation)}.absoluteFilePath ("wsjtx_log_config.ini"));
#endif
}

void MainWindow::on_actionDiagnostic_mode_triggered()
{
#if defined(Q_OS_WIN)
    static QFile f {QDir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)}.absoluteFilePath ("wsjtx_log_config.ini")};
#else
    static QFile f {QDir {QStandardPaths::writableLocation (QStandardPaths::ConfigLocation)}.absoluteFilePath ("wsjtx_log_config.ini")};
#endif
    if(!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      QMessageBox mb;
      mb.setText("Cannot write wsjtx_log_config.ini file");
      mb.exec();
      return;
    }
    QString instance = "";
    QString path = QStandardPaths::writableLocation (QStandardPaths::DataLocation);
    QStringList tw;
    if (path.contains("/WSJT-X")) tw=path.split("/WSJT-X");
    if (tw.size () > 1 && tw[1].remove(" - ") != "") instance = tw[1].remove(" - ") + "/";
    QString EventConfig = (
            "\[Sinks.SYSLOG]\n"
            "Destination=TextFile\n"
            "Asynchronous=true\n"
            "AutoFlush=true\n"
            "FileName=\"${DesktopLocation}/logs/" + instance + "wsjtx_syslog.log\"\n"
            "Append=true\n"
            "Format=\"[%Channel%][%TimeStamp(format=\\\"%Y-%m-%d %H:%M:%S.%f\\\")%][%Uptime(format=\\\"%O:%M:%S.%f\\\")%][%Severity%] %Message%\"\n"
            "Filter=\"%Channel% matches \\\"SYSLOG\\\" & %Severity% >= info\"\n"
            "\n"
            "\[Sinks.RIGCTRL]\n"
            "Destination=TextFile\n"
            "Asynchronous=true\n"
            "AutoFlush=true\n"
            "FileName=\"${DesktopLocation}/logs/" + instance + "WSJT-X_RigControl.log\"\n"
            "Append=true\n"
            "Format=\"[%TimeStamp(format=\\\"%Y-%m-%d %H:%M:%S.%f\\\")%][%Uptime(format=\\\"%O:%M:%S.%f\\\")%][%Channel%:%Severity%] %Message%\"\n"
            "Filter=\"%Channel% matches \\\"RIGCTRL\\\" & %Severity% >= info\""
            );
    QTextStream out(&f);
    out << EventConfig;
    f.close();
    MessageBox::critical_message (this,
            "                                     DIAGNOSTIC MODE\n"
            "\n"
            "You have switched to diagnostic mode. It allows you to collect data to\n"
            "troubleshoot problems with WSJT-X, or its communication with your rig.\n"
            "\n"
            "The diagnostic mode is active after closing and restarting WSJT-X,\n"
            "and is then automatically deactivated when the program is next closed.\n"
            "In the diagnostic mode a new \"logs\" folder appears on your screen, and\n"
            "in it two files are created: \"wsjtx_syslog.log\" and \"WSJT-X_RigControl.log\".\n"
            "Open these files with a text editor and look for error messages,\n"
            "or send these files to the development team for further analysis.\n"
            "\n"
            "In dagnostic mode, you should close the program as soon as the fault\n"
            "has appeared, because the two log files grow to large sizes quickly.\n"
            "\n"
            "If you have accidentally switched to diagnostic mode, simply click\n"
            "\"Default event logging\" again.");
}

void MainWindow::on_actionDisable_event_logging_triggered()
{
#if defined(Q_OS_WIN)
    static QFile f {QDir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)}.absoluteFilePath ("wsjtx_log_config.ini")};
#else
    static QFile f {QDir {QStandardPaths::writableLocation (QStandardPaths::ConfigLocation)}.absoluteFilePath ("wsjtx_log_config.ini")};
#endif
    if(!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
      QMessageBox mb;
      mb.setText("Cannot write wsjtx_log_config.ini file");
      mb.exec();
      return;
    }
    QString EventConfig = (
            "\[Core]\n"
            "DisableLogging=\"true\""
            );
    QTextStream out(&f);
    out << EventConfig;
    f.close();
    QFile::remove (QDir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)}.absoluteFilePath ("wsjtx_syslog.log"));
}

void MainWindow::on_actionUse_Dark_Style_triggered (bool checked)
{
    // 1/12 (IC8TEM: «non sta inserendo il tema scuro»): con i temi NBMODES lo stile scuro di WSJT-X era ignorato.
    // Ora la casella sceglie il tema: acceso = Notte, spento = Chiaro (tranne con «WSJT-X classico»)
    {
      auto const cur = m_settings->value ("NBM/Theme", nbm::defaultThemeName ()).toString ();
      if (!nbm::themeStyleSheet (cur).isEmpty ())
        {
          bool const curDark = cur == "Notte" || cur == "Nero" || cur == "Scia meteorica";
          if (checked != curDark)
            {
              QString const name = checked ? QStringLiteral ("Notte") : QStringLiteral ("Chiaro");
              m_settings->setValue ("NBM/Theme", name);
              for (auto * a : ui->menuView->findChildren<QAction *> ())
                if (a->isCheckable () && nbm::themeNames ().contains (a->data ().toString ())) a->setChecked (a->data ().toString () == name);
              nbmApplyDecodeColors (name);
              nbmApplyWorkedStyle ();
              LOG_INFO ("Tema " << name.toStdString () << " dallo stile scuro");
            }
        }
    }
    applyApplicationStyle (m_config.text_font (), checked);
    statusChanged();
    guiUpdate();
}

void MainWindow:: on_actionBand_Buttons_triggered ()
{
  if (ui->actionBand_Buttons->isChecked()) {
    ui->actionVHF_UHF_Buttons->setVisible(true);
  } else {
    ui->actionVHF_UHF_Buttons->setVisible(false);
  }
}

void MainWindow:: on_actionVHF_UHF_Buttons_triggered ()
{
  check_button_color();
}

void MainWindow::refreshWaitFeatureControls()
{
  check_button_color();
}

void MainWindow::check_button_color()
{
    WaitFeatureContext const waitContext {
      m_mode,
      m_specOp,
      m_config.Wait_features_enabled(),
      ui->cbAutoSeq->isChecked(),
      !m_hisCall.isEmpty(),
      m_config.NCCC_Sprint()
    };
    auto const waitAndCallEligible = wait_and_call_arming_eligible (waitContext);
    auto const enableTxWarning = enable_tx_warning (waitContext);
    auto expiredContext = [this] (std::optional<WaitRetryContext> const& attempt) {
      return attempt && (attempt->call != Radio::base_callsign(m_hisCall)
        || attempt->mode != m_mode || attempt->band != nominalRxBand () || attempt->period != m_TRperiod);
    };
    if (expiredContext(m_waitReplyAttempt)) cancelWaitRetry(true);
    if (expiredContext(m_waitCallAttempt)
        || (m_waitCallTimeoutOwner == WaitCallTimeoutOwner::WaitAndCall
            && m_config.Wait_features_enabled() && !waitAndCallEligible))
      cancelWaitRetry(false);

    if (!m_config.Wait_features_enabled()) {
      pounce = false;
      m_pounceSelectionTimer.stop();
      m_autoRespondSelectionLatch.clear();
    }
    if (!waitAndCallEligible) {
      ui->DX_Call_Button->setChecked (false);
      wait_and_call = false;
    } else if (!ui->DX_Call_Button->isChecked()) {
      wait_and_call = false;
    }

    static QString const dx_call_button_style {
      "QPushButton {border: 1px solid #32414B; border-radius: 4px; padding: 3px; "
#ifdef Q_OS_MAC
      "margin-left: 6px; margin-right: 6px; "
#endif
      "outline: none;}"
      "QPushButton[wsjtxState=\"active\"] {background-color: #ff0000; color: #ffffff;}"
      "QPushButton[wsjtxState=\"warning\"] {background-color: #ffff00; color: #000000;}"
      "QPushButton[wsjtxState=\"dark\"] {background-color: #505F69; color: #F0F0F0;}"};
    // IC8TEM-Claude (5/12, tema scuro): lo stato «a riposo» prende i colori dal tema (g_nbmDxCallIdle):
    // grigio chiaro come prima sui temi chiari, colori del tema sui temi scuri NBMODES
    set_style_sheet_if_changed(ui->DX_Call_Button, dx_call_button_style
                               + QStringLiteral ("QPushButton[wsjtxState=\"idle\"] {") + g_nbmDxCallIdle + QLatin1Char ('}'));

    if (wait_and_call) {
      set_button_style_state_if_changed(ui->DX_Call_Button, "active");
    } else if (wait_and_call_warning_eligible (waitContext)) {
      set_button_style_state_if_changed(ui->DX_Call_Button, "warning");
    } else if (m_useDarkStyle && !g_nbmDarkTheme) {
      set_button_style_state_if_changed(ui->DX_Call_Button, "dark");
    } else {
      set_button_style_state_if_changed(ui->DX_Call_Button, "idle");
    }

    if (m_auto) {
      set_style_sheet_if_changed(ui->autoButton, "QPushButton {background-color: #ff0000; color: #ffffff; border: 1px solid #32414B; border-radius: 5px; padding: 3px; outline: none;}");
    } else if (EnableTxWarning::NONE != enableTxWarning) {
      set_style_sheet_if_changed(ui->autoButton, "QPushButton {background-color: #ffff00; color: #000000; border: 1px solid #32414B; border-radius: 4px; padding: 3px; outline: none;}");
    } else if (m_useDarkStyle) {
      set_style_sheet_if_changed(ui->autoButton, "QPushButton {background-color: #505F69; color: #ffffff; border: 1px solid #32414B; color: #F0F0F0; border-radius: 5px; padding: 3px; outline: none;}");
    } else {
      set_style_sheet_if_changed(ui->autoButton, "");
    }

    auto const respondMode = ui->respondComboBox->currentText();
    auto const respondPolicy = autoRespondPolicy ();
    if (m_config.Wait_features_enabled()) {
        if (waitAndCallEligible) {
            ui->DX_Call_Button->setToolTip("Toggle Wait & Call On/Off.\n"
                                           "Right-click to clear the DX Call box.");
        } else if (!ui->cbAutoSeq->isChecked()) {
            ui->DX_Call_Button->setToolTip("Wait & Call requires Auto-Seq.\n"
                                           "Right-click to clear the DX Call box.");
        } else if (!wait_and_call_mode_supported (m_mode)
                   || (SpecOp::HOUND == m_specOp && "FT8" != m_mode)) {
            ui->DX_Call_Button->setToolTip("Wait & Call is unavailable in this mode.\n"
                                           "Right-click to clear the DX Call box.");
        } else if (SpecOp::NONE != m_specOp && SpecOp::HOUND != m_specOp) {
            ui->DX_Call_Button->setToolTip("Wait & Call is unavailable for this special operation.\n"
                                           "Right-click to clear the DX Call box.");
        } else {
            ui->DX_Call_Button->setToolTip("Enter a DX call to enable Wait & Call.\n"
                                           "Right-click to clear the DX Call box.");
        }
    } else {
        ui->DX_Call_Button->setToolTip("Right-click to clear the DX Call box");
    }

    QString autoButtonToolTip {"Toggle Auto-Tx On/Off"};
    if (pounce) {
        autoButtonToolTip = "Toggle Auto-Tx On/Off.\n"
                            "Wait & Pounce is On.\n"
                            "Use the W&P button to turn Wait & Pounce Off.";
    } else if (!m_auto && EnableTxWarning::HOUND_AUTO_REPLY == enableTxWarning) {
        autoButtonToolTip = "Toggle Auto-Tx On/Off.\n"
                            "Hound mode can enable Auto-Tx when the selected Fox replies.";
    } else if (!m_auto && EnableTxWarning::NCCC_SPRINT == enableTxWarning) {
        autoButtonToolTip = "Toggle Auto-Tx On/Off.\n"
                            "NCCC Sprint can enable Auto-Tx when the selected station replies.";
    } else if (!m_auto && EnableTxWarning::WAIT_AND_REPLY == enableTxWarning) {
        autoButtonToolTip = "Toggle Auto-Tx On/Off.\n"
                            "Wait & Reply can enable Auto-Tx when the selected station replies.";
    } else if (m_config.Wait_features_enabled()) {
        if (respondPolicy == AutoRespondPolicy::None) {
            autoButtonToolTip = "Toggle Auto-Tx On/Off.\n"
                                "Wait & Pounce requires a CQ response mode.\n"
                                "Change CQ: None to another option.";
        } else if (m_auto) {
            autoButtonToolTip = "Toggle Auto-Tx On/Off.\n"
                                "Turn Auto-Tx Off before enabling Wait & Pounce.";
        } else if (SpecOp::FOX==m_specOp) {
            autoButtonToolTip = "Toggle Auto-Tx On/Off.\n"
                                "Wait & Pounce is unavailable in Fox mode.";
        } else {
            autoButtonToolTip = QString {"Toggle Auto-Tx On/Off.\n"
                                         "W&P button: enable Wait & Pounce using %1."}.arg(respondMode);
        }
    }
    if (ui->cbAutoSeq->isChecked()
        && AutoRespondPolicy::None != autoRespondPolicy()) {
        autoButtonToolTip += "\nA direct caller may replace a pending CQ or QRZ.";
    }
    // IC8TEM-Claude (9/12, voce 89): il fumetto ha gia' in coda quello dell'aggancio (voce 90): un solo setToolTip,
    // e solo se cambia (prima due per giro di guiUpdate, ogni 100 ms); la descrizione accessibile resta quella base
    // IC8TEM-Claude (11/12, voce 202, prova nell'app): con l'ascolto a rotazione il fumetto dice perche' e' spento
    if (nbm::rxhop::txBlocked (m_nbmRxHopOn))
      autoButtonToolTip = tr ("Band rotation listening (RX only): transmission blocked");
    // IC8TEM-Claude (17/12, voce 485): solo ascolto, radio di un altro NBMODES: pulsanti grigi col motivo
    nbmListenOnlyApplyLock ();
    if (m_config.rig_listen_only ())
      autoButtonToolTip = nbmListenOnlyWhy ();
    if (ui->autoButton->toolTip() != autoButtonToolTip + m_nbmCallArmTexts.tipSuffix ())
      ui->autoButton->setToolTip(autoButtonToolTip + m_nbmCallArmTexts.tipSuffix ());
    ui->DX_Call_Button->setAccessibleDescription(ui->DX_Call_Button->toolTip());
    ui->autoButton->setAccessibleDescription(autoButtonToolTip);
    if (m_config.alternate_erase_button()) {
        ui->EraseButton->setToolTip("Left-click to erase left window.\n"
                                    "Right-click to erase right window.");
    } else {
        ui->EraseButton->setToolTip("Erase right window.\n"
                                    "Double-click to erase both windows.");
    }
    if (pounce && !m_auto) {
        set_style_sheet_if_changed(ui->autoButton, "QPushButton {background-color: #ff7a05; border: 1px solid #32414B; border-radius: 5px; padding: 3px; outline: none;}");
        ui->autoButton->setChecked(false);  // ensure auoButton is unchecked
    }
    if (m_config.Territory1()=="") {
      ui->actionHideTerritory1->setText(tr("Hide stations from Territory 1"));
      ui->actionHighlightTerritory1->setText(tr("Highlight stations from Territory 1"));
    } else {
      ui->actionHideTerritory1->setText(tr("Hide stations from %1").arg(m_config.Territory1()));
      ui->actionHighlightTerritory1->setText(tr("Highlight stations from %1").arg(m_config.Territory1()));
    }
    if (m_config.Territory2()=="") {
      ui->actionHideTerritory2->setText(tr("Hide stations from Territory 2"));
      ui->actionHighlightTerritory2->setText(tr("Highlight stations from Territory 2"));
    } else {
      ui->actionHideTerritory2->setText(tr("Hide stations from %1").arg(m_config.Territory2()));
      ui->actionHighlightTerritory2->setText(tr("Highlight stations from %1").arg(m_config.Territory2()));
    }
    if (m_config.Territory3()=="") {
      ui->actionHideTerritory3->setText(tr("Hide stations from Territory 3"));
      ui->actionHighlightTerritory3->setText(tr("Highlight stations from Territory 3"));
    } else {
      ui->actionHideTerritory3->setText(tr("Hide stations from %1").arg(m_config.Territory3()));
      ui->actionHighlightTerritory3->setText(tr("Highlight stations from %1").arg(m_config.Territory3()));
    }
    if (m_config.Territory4()=="") {
      ui->actionHideTerritory4->setText(tr("Hide stations from Territory 4"));
      ui->actionHighlightTerritory4->setText(tr("Highlight stations from Territory 4"));
    } else {
      ui->actionHideTerritory4->setText(tr("Hide stations from %1").arg(m_config.Territory4()));
      ui->actionHighlightTerritory4->setText(tr("Highlight stations from %1").arg(m_config.Territory4()));
    }

    if (m_config.twoDays()) {
      ui->actionHideToday->setText(tr("Hide stations worked today or yesterday"));
      ui->actionIgnoreToday->setText(tr("Ignore stations worked today or yesterday"));
      ui->actionHighlightToday->setText(tr("Highlight callsigns worked today or yesterday"));
    } else {
      ui->actionHideToday->setText(tr("Hide stations worked today"));
      ui->actionIgnoreToday->setText(tr("Ignore stations worked today"));
      ui->actionHighlightToday->setText(tr("Highlight callsigns worked today"));
    }

    if (!m_config.button_coloring_disabled()) {
      if (m_mode=="Q65" && m_config.enable_VHF_features() && m_TRperiod==15 && m_nSubMode==0) {
          set_style_sheet_if_changed(ui->pb15A, g_nbmSel);
      } else {
          if (m_useDarkStyle) {
              set_style_sheet_if_changed(ui->pb15A, g_nbmIdleDark);
          } else {
              set_style_sheet_if_changed(ui->pb15A, g_nbmIdle);
          }
      }
      if (m_mode=="Q65" && m_config.enable_VHF_features() && m_TRperiod==15 && m_nSubMode==2) {
          set_style_sheet_if_changed(ui->pb15C, g_nbmSel);
      } else {
          if (m_useDarkStyle) {
              set_style_sheet_if_changed(ui->pb15C, g_nbmIdleDark);
          } else {
              set_style_sheet_if_changed(ui->pb15C, g_nbmIdle);
          }
      }
      if (m_mode=="Q65" && m_config.enable_VHF_features() && m_TRperiod==30 && m_nSubMode==1) {
          set_style_sheet_if_changed(ui->pb30B, g_nbmSel);
      } else {
          if (m_useDarkStyle) {
              set_style_sheet_if_changed(ui->pb30B, g_nbmIdleDark);
          } else {
              set_style_sheet_if_changed(ui->pb30B, g_nbmIdle);
          }
      }
      if (m_mode=="Q65" && m_config.enable_VHF_features() && m_TRperiod==60 && m_nSubMode==2) {
          set_style_sheet_if_changed(ui->pb60C, g_nbmSel);
      } else {
          if (m_useDarkStyle) {
             set_style_sheet_if_changed(ui->pb60C, g_nbmIdleDark);
          } else {
             set_style_sheet_if_changed(ui->pb60C, g_nbmIdle);
          }
      }
      if (m_mode=="Q65" && m_config.enable_VHF_features() && m_TRperiod==60 && m_nSubMode==3) {
          set_style_sheet_if_changed(ui->pb60D, g_nbmSel);
      } else {
          if (m_useDarkStyle) {
              set_style_sheet_if_changed(ui->pb60D, g_nbmIdleDark);
          } else {
              set_style_sheet_if_changed(ui->pb60D, g_nbmIdle);
          }
      }
      if (m_mode=="Q65" && m_config.enable_VHF_features() && m_TRperiod==60 && m_nSubMode==4) {
          set_style_sheet_if_changed(ui->pb60E, g_nbmSel);
      } else {
          if (m_useDarkStyle) {
             set_style_sheet_if_changed(ui->pb60E, g_nbmIdleDark);
          } else {
             set_style_sheet_if_changed(ui->pb60E, g_nbmIdle);
          }
      }
      if (ui->houndButton->isChecked() && !m_config.button_coloring_disabled()) {
          set_style_sheet_if_changed(ui->houndButton, "QPushButton {background-color: #ff0000; color: #ffffff; border: 1px solid #32414B; border-radius: 5px; padding: 3px; outline: none;}");
      } else {
        if (SpecOp::FOX==m_specOp && !m_config.button_coloring_disabled()) {
          set_style_sheet_if_changed(ui->houndButton, "QPushButton {background-color: #ffff00; color: #000000; border: 1px solid #32414B; border-radius: 5px; padding: 3px; outline: none;}");
        } else {
          if (m_useDarkStyle) {
             set_style_sheet_if_changed(ui->houndButton, g_nbmIdleDark);
          } else {
             set_style_sheet_if_changed(ui->houndButton, g_nbmIdle);
          }
        }
      }
      if (m_mode=="FT8") {
          set_style_sheet_if_changed(ui->ft8Button, g_nbmSel);
      } else {
          if (m_useDarkStyle) {
             set_style_sheet_if_changed(ui->ft8Button, g_nbmIdleDark);
          } else {
             set_style_sheet_if_changed(ui->ft8Button, g_nbmIdle);
          }
      }
      if (m_mode=="FT4") {
          set_style_sheet_if_changed(ui->ft4Button, g_nbmSel);
      } else {
          if (m_useDarkStyle) {
             set_style_sheet_if_changed(ui->ft4Button, g_nbmIdleDark);
          } else {
             set_style_sheet_if_changed(ui->ft4Button, g_nbmIdle);
          }
      }
      if (m_mode=="MSK144") {
          set_style_sheet_if_changed(ui->msk144Button, g_nbmSel);
      } else {
          if (m_useDarkStyle) {
             set_style_sheet_if_changed(ui->msk144Button, g_nbmIdleDark);
          } else {
             set_style_sheet_if_changed(ui->msk144Button, g_nbmIdle);
          }
      }
      // IC8TEM-Claude (11/12, voce 270, IC8TEM: «q65 jt65, questi modi restano spenti, e si avvisa con fumetto»):
      // bloccati = scritta grigia e bordo tratteggiato sopra lo stile a riposo; il clic resta (porta al popup).
      // Revisione 11/12: un solo setStyleSheet per pulsante. Prima si metteva lo stile a riposo e subito dopo
      // quello bloccato: stringhe diverse, quindi 4 setStyleSheet (analisi CSS + polish) a ogni guiUpdate,
      // 40 al secondo di serie, un carico fisso nel thread dell'interfaccia sui PC Win7 a 2 core.
      {
        QString const& idle = m_useDarkStyle ? g_nbmIdleDark : g_nbmIdle;
        static QString lockedCss[2];            // [0] chiaro, [1] scuro: rifatti solo se cambia il tema
        static QString lockedBase[2];
        int const t = m_useDarkStyle ? 1 : 0;
        if (lockedBase[t] != idle)
          {
            lockedBase[t] = idle;
            lockedCss[t] = idle + QStringLiteral (" QPushButton {color: #8c8c8c; border-style: dashed;}");
          }
        for (auto const& b : {qMakePair (QStringLiteral ("Q65"), ui->q65Button),
                              qMakePair (QStringLiteral ("JT65"), ui->jt65Button)})
          set_style_sheet_if_changed (b.second, m_mode == b.first ? g_nbmSel
                                      : nbmExpLocked (b.first) ? lockedCss[t] : idle);
      }
      if (m_mode=="Echo" && nbm::shown (ui->echoButton)) {
          set_style_sheet_if_changed(ui->echoButton, g_nbmSel);
      } else {
          if (m_useDarkStyle) {
             set_style_sheet_if_changed(ui->echoButton, g_nbmIdleDark);
          } else {
             set_style_sheet_if_changed(ui->echoButton, g_nbmIdle);
          }
      }
    }
    if (m_config.enable_VHF_features() && m_config.decode_at_52s()) {
        ui->echoButton->setVisible (true);
    } else {
        ui->echoButton->setVisible (false);
    }
    if (m_mode=="JT65" && nbmJt65Vhf () && ui->cbShMsgs->isChecked()) {   // voce 148
        set_style_sheet_if_changed(ui->tx3, "color: #000000; background-color: #66ffff");
        set_style_sheet_if_changed(ui->tx4, "color: #000000; background-color: #66ffff");
        if (!keepTx5) set_style_sheet_if_changed(ui->tx5, "color: #000000; background-color: #66ffff");
    } else {
        set_style_sheet_if_changed(ui->tx3, "");
        set_style_sheet_if_changed(ui->tx4, "");
        if (!keepTx5) set_style_sheet_if_changed(ui->tx5, "");
    }
    // IC8TEM-Claude (10/12, voce 160, IC8TEM: «una nuova ottimizzazione delle risorse cpu e ram»): qui, ogni 100 ms, i
    // pulsanti del gruppo di bande attivo si mostravano tutti e quelli nascosti dall'operatore venivano rinascosti subito
    // dopo (TopBars::setHiddenBands in fondo e la rete di sicurezza di TopBars::eventFilter): per ogni banda nascosta
    // 10 ridisposizioni della finestra al secondo, invisibili ma pagate (IC8TEM ne nasconde 14). Ora una banda nascosta
    // non si mostra proprio; a schermo non cambia nulla. La rete di sicurezza resta.
    QStringList const nbmHiddenBands = [this] {
        auto * tb = qobject_cast<nbm::TopBars *> (m_nbmBars.data ());
        return tb ? tb->hiddenBands () : QStringList {};
      } ();
    auto const nbmShowBand = [&nbmHiddenBands] (QPushButton * b, bool on) {
        b->setVisible (on && !nbmHiddenBands.contains (b->objectName ()));
      };
    if (ui->actionBand_Buttons->isChecked()) {
      QString band=m_config.bands()->find(m_operatingFrequency.rx ());
      if (ui->actionVHF_UHF_Buttons->isChecked()) {
          nbmShowBand (ui->pb160, false);
          nbmShowBand (ui->pb80, false);
          nbmShowBand (ui->pb60, false);
          nbmShowBand (ui->pb40, false);
          nbmShowBand (ui->pb30, false);
          nbmShowBand (ui->pb20, false);
          nbmShowBand (ui->pb17, false);
          nbmShowBand (ui->pb15, false);
          nbmShowBand (ui->pb12, false);
          nbmShowBand (ui->pb10, false);
          nbmShowBand (ui->pb8, true);
          nbmShowBand (ui->pb6, false);
          nbmShowBand (ui->pb2, false);
          nbmShowBand (ui->pb70, false);
          nbmShowBand (ui->pb50, true);
          nbmShowBand (ui->pb4, true);
          nbmShowBand (ui->pb144, true);
          nbmShowBand (ui->pb220, true);
          nbmShowBand (ui->pb432, true);
          nbmShowBand (ui->pb902, true);
          nbmShowBand (ui->pb23, true);
          nbmShowBand (ui->pb13, true);
          nbmShowBand (ui->pbQO100, true);   // IC8TEM-Claude (9/12, QO-100)
          nbmShowBand (ui->pb9, true);
          nbmShowBand (ui->pb5G, true);
          nbmShowBand (ui->pb10G, true);
          nbmShowBand (ui->pb24G, true);
          if (band=="8m") {
            set_style_sheet_if_changed(ui->pb8, g_nbmSel);
          } else {
              if (m_useDarkStyle) {
                 set_style_sheet_if_changed(ui->pb8, g_nbmIdleDark);
              } else {
                 set_style_sheet_if_changed(ui->pb8, g_nbmIdle);
              }
          }
          if (band=="6m") {
              set_style_sheet_if_changed(ui->pb50, g_nbmSel);
          } else {
              if (m_useDarkStyle) {
                 set_style_sheet_if_changed(ui->pb50, g_nbmIdleDark);
              } else {
                 set_style_sheet_if_changed(ui->pb50, g_nbmIdle);
              }
          }
          if (band=="4m") {
              set_style_sheet_if_changed(ui->pb4, g_nbmSel);
          } else {
              if (m_useDarkStyle) {
                 set_style_sheet_if_changed(ui->pb4, g_nbmIdleDark);
              } else {
                 set_style_sheet_if_changed(ui->pb4, g_nbmIdle);
              }
          }
          if (band=="2m") {
              set_style_sheet_if_changed(ui->pb144, g_nbmSel);
          } else {
              if (m_useDarkStyle) {
                 set_style_sheet_if_changed(ui->pb144, g_nbmIdleDark);
              } else {
                 set_style_sheet_if_changed(ui->pb144, g_nbmIdle);
              }
          }
          if (band=="1.25m") {
              set_style_sheet_if_changed(ui->pb220, g_nbmSel);
          } else {
              if (m_useDarkStyle) {
                 set_style_sheet_if_changed(ui->pb220, g_nbmIdleDark);
              } else {
                 set_style_sheet_if_changed(ui->pb220, g_nbmIdle);
              }
          }
          if (band=="70cm") {
              set_style_sheet_if_changed(ui->pb432, g_nbmSel);
          } else {
              if (m_useDarkStyle) {
                 set_style_sheet_if_changed(ui->pb432, g_nbmIdleDark);
              } else {
                 set_style_sheet_if_changed(ui->pb432, g_nbmIdle);
              }
          }
          if (band=="33cm") {
            set_style_sheet_if_changed(ui->pb902, g_nbmSel);
          } else {
              if (m_useDarkStyle) {
                 set_style_sheet_if_changed(ui->pb902, g_nbmIdleDark);
              } else {
                 set_style_sheet_if_changed(ui->pb902, g_nbmIdle);
              }
          }
          if (band=="23cm") {
            set_style_sheet_if_changed(ui->pb23, g_nbmSel);
          } else {
              if (m_useDarkStyle) {
                 set_style_sheet_if_changed(ui->pb23, g_nbmIdleDark);
              } else {
                 set_style_sheet_if_changed(ui->pb23, g_nbmIdle);
              }
          }
          if (band=="13cm") {
            set_style_sheet_if_changed(ui->pb13, g_nbmSel);
          } else {
              if (m_useDarkStyle) {
                 set_style_sheet_if_changed(ui->pb13, g_nbmIdleDark);
              } else {
                 set_style_sheet_if_changed(ui->pb13, g_nbmIdle);
              }
          }
          // IC8TEM-Claude (9/12, QO-100): pillola della banda QO-100 (Bands: 10489,500-10490,000)
          set_style_sheet_if_changed(ui->pbQO100, band=="QO-100" ? g_nbmSel : (m_useDarkStyle ? g_nbmIdleDark : g_nbmIdle));
          if (band=="9cm") {
            set_style_sheet_if_changed(ui->pb9, g_nbmSel);
          } else {
              if (m_useDarkStyle) {
                 set_style_sheet_if_changed(ui->pb9, g_nbmIdleDark);
              } else {
                 set_style_sheet_if_changed(ui->pb9, g_nbmIdle);
              }
          }
          if (band=="6cm") {
            set_style_sheet_if_changed(ui->pb5G, g_nbmSel);
          } else {
              if (m_useDarkStyle) {
                 set_style_sheet_if_changed(ui->pb5G, g_nbmIdleDark);
              } else {
                 set_style_sheet_if_changed(ui->pb5G, g_nbmIdle);
              }
          }
          if (band=="3cm") {
            set_style_sheet_if_changed(ui->pb10G, g_nbmSel);
          } else {
              if (m_useDarkStyle) {
                 set_style_sheet_if_changed(ui->pb10G, g_nbmIdleDark);
              } else {
                 set_style_sheet_if_changed(ui->pb10G, g_nbmIdle);
              }
          }
          if (band=="1.25cm") {
            set_style_sheet_if_changed(ui->pb24G, g_nbmSel);
          } else {
              if (m_useDarkStyle) {
                 set_style_sheet_if_changed(ui->pb24G, g_nbmIdleDark);
              } else {
                 set_style_sheet_if_changed(ui->pb24G, g_nbmIdle);
              }
          }
      } else {
        nbmShowBand (ui->pb160, true);
        nbmShowBand (ui->pb80, true);
        nbmShowBand (ui->pb60, true);
        nbmShowBand (ui->pb40, true);
        nbmShowBand (ui->pb30, true);
        nbmShowBand (ui->pb20, true);
        nbmShowBand (ui->pb17, true);
        nbmShowBand (ui->pb15, true);
        nbmShowBand (ui->pb12, true);
        nbmShowBand (ui->pb10, true);
        nbmShowBand (ui->pb8, true);   // NBMODES (1/12): 8 m anche con i pulsanti HF
        nbmShowBand (ui->pb6, true);
        nbmShowBand (ui->pb2, true);
        nbmShowBand (ui->pb70, true);
        nbmShowBand (ui->pb50, false);
        nbmShowBand (ui->pb4, true);   // NBMODES (1/12): 4 m anche con i pulsanti HF
        nbmShowBand (ui->pb144, false);
        nbmShowBand (ui->pb220, false);
        nbmShowBand (ui->pb432, false);
        nbmShowBand (ui->pb902, false);
        nbmShowBand (ui->pb23, false);
        nbmShowBand (ui->pb13, false);
        nbmShowBand (ui->pbQO100, nbmQo100Enabled () && !m_settings->value ("NBM/HiddenBands").toStringList ().contains ("pbQO100"));   // IC8TEM-Claude (9/12, QO-100): con la QO-100 accesa anche fra le bande HF
        set_style_sheet_if_changed(ui->pbQO100, m_config.bands ()->find (m_operatingFrequency.rx ()) == "QO-100" ? g_nbmSel : (m_useDarkStyle ? g_nbmIdleDark : g_nbmIdle));
        nbmShowBand (ui->pb9, false);
        nbmShowBand (ui->pb5G, false);
        nbmShowBand (ui->pb10G, false);
        nbmShowBand (ui->pb24G, false);
        // IC8TEM-Claude (9/12, QO-100): con i pulsanti HF le bande solo VHF/UHF (1,25 m, 33 cm, 23 cm, 13 cm ... 1,25 cm)
        // restavano sempre nascoste, anche se accese in Vista › Pulsanti dei modi e delle bande. Ora compaiono
        // quando la scelta delle bande e' stata fatta (NBM/HiddenBands salvata) e le include; di serie come prima
        {
          auto const chosen = m_settings->value ("NBM/HiddenBands");
          if (chosen.isValid ())
            {
              auto const hidden = chosen.toStringList ();
              struct V {QPushButton * b; char const * band;};
              for (auto const& v : {V {ui->pb220, "1.25m"}, V {ui->pb902, "33cm"}, V {ui->pb23, "23cm"}, V {ui->pb13, "13cm"},
                                    V {ui->pb9, "9cm"}, V {ui->pb5G, "6cm"}, V {ui->pbQO100, "QO-100"}, V {ui->pb10G, "3cm"}, V {ui->pb24G, "1.25cm"}})
                {
                  if (hidden.contains (v.b->objectName ())) continue;
                  nbmShowBand (v.b, true);
                  set_style_sheet_if_changed (v.b, band == QLatin1String {v.band} ? g_nbmSel
                                              : (m_useDarkStyle ? g_nbmIdleDark : g_nbmIdle));
                }
            }
        }
        if (band=="160m") {
            set_style_sheet_if_changed(ui->pb160, g_nbmSel);
        } else {
            if (m_useDarkStyle) {
               set_style_sheet_if_changed(ui->pb160, g_nbmIdleDark);
            } else {
               set_style_sheet_if_changed(ui->pb160, g_nbmIdle);
            }
        }
        if (band=="80m") {
            set_style_sheet_if_changed(ui->pb80, g_nbmSel);
        } else {
            if (m_useDarkStyle) {
               set_style_sheet_if_changed(ui->pb80, g_nbmIdleDark);
            } else {
               set_style_sheet_if_changed(ui->pb80, g_nbmIdle);
            }
        }
        if (band=="60m") {
            set_style_sheet_if_changed(ui->pb60, g_nbmSel);
        } else {
            if (m_useDarkStyle) {
               set_style_sheet_if_changed(ui->pb60, g_nbmIdleDark);
            } else {
               set_style_sheet_if_changed(ui->pb60, g_nbmIdle);
            }
        }
        if (band=="40m") {
            set_style_sheet_if_changed(ui->pb40, g_nbmSel);
        } else {
            if (m_useDarkStyle) {
               set_style_sheet_if_changed(ui->pb40, g_nbmIdleDark);
            } else {
               set_style_sheet_if_changed(ui->pb40, g_nbmIdle);
            }
        }
        if (band=="30m") {
            set_style_sheet_if_changed(ui->pb30, g_nbmSel);
        } else {
            if (m_useDarkStyle) {
               set_style_sheet_if_changed(ui->pb30, g_nbmIdleDark);
            } else {
               set_style_sheet_if_changed(ui->pb30, g_nbmIdle);
            }
        }
        if (band=="20m") {
            set_style_sheet_if_changed(ui->pb20, g_nbmSel);
        } else {
            if (m_useDarkStyle) {
               set_style_sheet_if_changed(ui->pb20, g_nbmIdleDark);
            } else {
               set_style_sheet_if_changed(ui->pb20, g_nbmIdle);
            }
        }
        if (band=="17m") {
            set_style_sheet_if_changed(ui->pb17, g_nbmSel);
        } else {
            if (m_useDarkStyle) {
               set_style_sheet_if_changed(ui->pb17, g_nbmIdleDark);
            } else {
               set_style_sheet_if_changed(ui->pb17, g_nbmIdle);
            }
        }
        if (band=="15m") {
            set_style_sheet_if_changed(ui->pb15, g_nbmSel);
        } else {
            if (m_useDarkStyle) {
               set_style_sheet_if_changed(ui->pb15, g_nbmIdleDark);
            } else {
               set_style_sheet_if_changed(ui->pb15, g_nbmIdle);
            }
        }
        if (band=="12m") {
            set_style_sheet_if_changed(ui->pb12, g_nbmSel);
        } else {
            if (m_useDarkStyle) {
               set_style_sheet_if_changed(ui->pb12, g_nbmIdleDark);
            } else {
               set_style_sheet_if_changed(ui->pb12, g_nbmIdle);
            }
        }
        if (band=="10m") {
            set_style_sheet_if_changed(ui->pb10, g_nbmSel);
        } else {
            if (m_useDarkStyle) {
               set_style_sheet_if_changed(ui->pb10, g_nbmIdleDark);
            } else {
               set_style_sheet_if_changed(ui->pb10, g_nbmIdle);
            }
        }
        if (band=="6m") {
            set_style_sheet_if_changed(ui->pb6, g_nbmSel);
        } else {
            if (m_useDarkStyle) {
               set_style_sheet_if_changed(ui->pb6, g_nbmIdleDark);
            } else {
               set_style_sheet_if_changed(ui->pb6, g_nbmIdle);
            }
        }
        for (auto const& pb : {qMakePair (ui->pb8, QString {"8m"}), qMakePair (ui->pb4, QString {"4m"})})
          set_style_sheet_if_changed (pb.first, band == pb.second ? g_nbmSel : (m_useDarkStyle ? g_nbmIdleDark : g_nbmIdle));
        if (band=="4m" or band=="1.25m" ) {
            set_style_sheet_if_changed(ui->pb2, "QPushButton {background-color: #ffff00; color: #000000; border: 1px solid #32414B; border-radius: 5px; padding: 3px; outline: none;}");
        } else {
          if (band=="2m") {
              set_style_sheet_if_changed(ui->pb2, g_nbmSel);
          } else {
              if (m_useDarkStyle) {
                 set_style_sheet_if_changed(ui->pb2, g_nbmIdleDark);
              } else {
                 set_style_sheet_if_changed(ui->pb2, g_nbmIdle);
              }
          }
        }
        if (band=="23cm") {
            set_style_sheet_if_changed(ui->pb70, "QPushButton {background-color: #ffff00; color: #000000; border: 1px solid #32414B; border-radius: 5px; padding: 3px; outline: none;}");
        } else {
          if (band=="70cm") {
              set_style_sheet_if_changed(ui->pb70, g_nbmSel);
          } else {
              if (m_useDarkStyle) {
                 set_style_sheet_if_changed(ui->pb70, g_nbmIdleDark);
              } else {
                 set_style_sheet_if_changed(ui->pb70, g_nbmIdle);
              }
          }
        }
      }
    } else {
      nbmShowBand (ui->pb160, false);
      nbmShowBand (ui->pb80, false);
      nbmShowBand (ui->pb60, false);
      nbmShowBand (ui->pb40, false);
      nbmShowBand (ui->pb30, false);
      nbmShowBand (ui->pb20, false);
      nbmShowBand (ui->pb17, false);
      nbmShowBand (ui->pb15, false);
      nbmShowBand (ui->pb12, false);
      nbmShowBand (ui->pb10, false);
      nbmShowBand (ui->pb8, false);
      nbmShowBand (ui->pb6, false);
      nbmShowBand (ui->pb2, false);
      nbmShowBand (ui->pb70, false);
      nbmShowBand (ui->pb50, false);
      nbmShowBand (ui->pb4, false);
      nbmShowBand (ui->pb144, false);
      nbmShowBand (ui->pb220, false);
      nbmShowBand (ui->pb432, false);
      nbmShowBand (ui->pb902, false);
      nbmShowBand (ui->pb23, false);
      nbmShowBand (ui->pb13, false);
      nbmShowBand (ui->pbQO100, nbmQo100Enabled () && !m_settings->value ("NBM/HiddenBands").toStringList ().contains ("pbQO100"));   // IC8TEM-Claude (9/12, QO-100): con la QO-100 accesa anche fra le bande HF
      set_style_sheet_if_changed(ui->pbQO100, m_config.bands ()->find (m_operatingFrequency.rx ()) == "QO-100" ? g_nbmSel : (m_useDarkStyle ? g_nbmIdleDark : g_nbmIdle));
      nbmShowBand (ui->pb9, false);
      nbmShowBand (ui->pb5G, false);
      nbmShowBand (ui->pb10G, false);
      nbmShowBand (ui->pb24G, false);
    }
    static QString const monitor_button_style {
      "QPushButton {border: 1px solid palette(mid); border-radius: 5px; padding: 3px; "
      "background-color: palette(button); color: palette(button-text);}"
      "QPushButton[wsjtxState=\"active\"] {background-color: #00ff00; color: #000000; border-color: black;}"
      "QPushButton[wsjtxState=\"saving\"] {background-color: #ffff00; color: #000000; border-color: black;}"
      "QPushButton[wsjtxState=\"dark\"] {background-color: #505F69; color: #F0F0F0; border-color: #32414B;}"
      "QPushButton:focus {border-color: palette(highlight);}"
      "QPushButton:pressed {background-color: palette(midlight);}"
      "QPushButton:disabled {color: palette(mid);}"};
    set_style_sheet_if_changed(ui->monitorButton, monitor_button_style);
    set_button_style_state_if_changed(ui->monitorButton,
      // NBMODES (30/11): Monitor acceso sempre verde, anche quando si salvano i WAV (prima giallo)
      ui->monitorButton->isChecked() ? "active"
                                     : (m_useDarkStyle ? "dark" : "idle"));
    if (ui->pbBandHopping->isChecked()) {
      keep_last_tx_label = false;
      set_style_sheet_if_changed(ui->pbBandHopping, "QPushButton {background-color: #ff0000; color: #ffffff; border-style: outset; border-width: 1px; border-radius: 5px; border-color: black; padding: 3px;}");
      last_tx_label.setText(" Band Hopping On ");
      set_style_sheet_if_changed(last_tx_label, "QLabel{color: #ffffff; background-color: #ff0000}");
      set_style_sheet_if_changed(ui->genStdMsgsPushButton, "QPushButton {background-color: #ffff00; color: #000000; border-style: outset; border-width: 1px; border-radius: 5px; border-color: black; padding: 3px;}");
    } else {
      set_style_sheet_if_changed(ui->pbBandHopping, "");
      if (!keep_last_tx_label) last_tx_label.setText ("");
      set_style_sheet_if_changed(last_tx_label, "");
      set_style_sheet_if_changed(ui->genStdMsgsPushButton, "");
    }
  // IC8TEM-Claude (4/12): i pulsanti delle bande spenti dall'operatore restano nascosti, subito, senza
  // il lampo del mostra-e-nascondi (la rete di sicurezza in TopBars::eventFilter resta)
  if (auto * tb = qobject_cast<nbm::TopBars *> (m_nbmBars.data ())) tb->setHiddenBands (tb->hiddenBands ());
  nbmCallArmDecorate ();   // voce 90: bordo e fumetto dell aggancio sopra lo stile di Abilita TX
}



























void MainWindow::read_txLog()
{
    QFile logfile {writable_file_path (m_config.writeable_data_dir (), "wsjtx.log")};
    QTextStream logstream(&logfile);
    if(logfile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        while (!logstream.atEnd()) {
            txLog = logstream.readAll();
        }
        logstream.flush();
        logfile.close();
    }
}

void MainWindow::on_actionErase_Tx_Log_triggered()
{
  int ret = MessageBox::query_message (this, tr ("Confirm Erase"),
          tr ("Are you sure you want to erase the Tx Log?"));
  if(ret==MessageBox::Yes) {
    QFile logFile {writable_file_path (m_config.writeable_data_dir (), "wsjtx.log")};
    logFile.remove();
    txLog = "";
  }
}

void MainWindow::addCallsignToignoreList()
{
  if (m_hisCall!="") {
    QFile ignoreFile {writable_file_path (m_config.writeable_data_dir (), "ignore.list")};
    ensure_parent_directory (ignoreFile.fileName ());
    if(ignoreFile.open(QIODevice::Text | QIODevice::Append)) {
      QString ignoreEntry= (m_hisCall + ",");
      QTextStream out(&ignoreFile);
      out << ignoreEntry <<
  #if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                   endl
  #else
                   Qt::endl
  #endif
                   ;
      ignoreFile.close();
      QTimer::singleShot (2000, this, [=] {read_ignoreList();});
      QTimer::singleShot (7000, this, [=] {read_ignoreList();});
      MessageBox::information_message (this, tr ("\"%1\" added to Ignore List").arg (m_hisCall));
    }
  }
}

void MainWindow::read_ignoreList()
{
    QFile ignoreFile {writable_file_path (m_config.writeable_data_dir (), "ignore.list")};
    QTextStream ignoreStream(&ignoreFile);
    if(ignoreFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        while (!ignoreStream.atEnd()) {
            ignoreList = ignoreStream.readAll();
        }
        ignoreStream.flush();
        ignoreFile.close();
    }
}

void MainWindow::on_actionErase_Ignore_List_triggered()
{
  int ret = MessageBox::query_message (this, tr ("Confirm Erase"),
          tr ("Are you sure you want to erase the Ignore List?"));
  if(ret==MessageBox::Yes) {
    QFile ignoreFile {writable_file_path (m_config.writeable_data_dir (), "ignore.list")};
    ignoreFile.remove();
    ignoreList = "";
  }
}

void MainWindow::read_ALLCALL7()
{
  static QFile AllCall7File {m_decoderDataDir.absoluteFilePath ("ALLCALL7.TXT")};
  QTextStream AllCall7Stream(&AllCall7File);
  if(AllCall7File.open(QIODevice::ReadOnly | QIODevice::Text)) {
    while (!AllCall7Stream.atEnd()) {
      ALLCALL7 = AllCall7Stream.readAll();
    }
    AllCall7Stream.flush();
    AllCall7File.close();
  }
}

// IC8TEM-Claude (17/12, voce 458, segnalata dalla 412: «Remove saved files after 30 days cancella TUTTI i file piu'
// vecchi di 30 giorni nella cartella di salvataggio, non solo i *.wav e i *.c2. È un rischio di perdita di dati»):
// solo i *.wav e *.c2 col nome che il programma stesso da' (NbmSavedFiles.hpp); il resto non si tocca mai. Una riga
// nel registro verboso con quanti file sono stati cancellati.
void MainWindow::remove_old_files(const QString &directoryPath, int daysOld)
{
    QDir dir(directoryPath);
    if (!dir.exists()) {
        qWarning() << "Directory does not exist:" << directoryPath;
        return;
    }
    auto const now = QDateTime::currentDateTime ();
    auto const threshold = now.addDays (-daysOld);
    int removed = 0, failed = 0, kept = 0;
    qint64 bytes = 0;
    // revisione: niente ordinamento (con «Salva tutto» decine di migliaia di file, PC vecchi), solo file scrivibili
    // (un archivio messo in sola lettura non si tocca e non riempie il registro), prima la data e poi il nome
    dir.setSorting (QDir::Unsorted);
    for (auto const& fileInfo : dir.entryInfoList ({"*.wav", "*.c2"}, QDir::Files | QDir::NoSymLinks | QDir::Writable)) {
        auto const modified = fileInfo.lastModified ();
        if (!modified.isValid () || !(modified < threshold)) continue;
        if (!nbm::savedfiles::removable (fileInfo.fileName (), modified, now, daysOld)) {
            ++kept;   // vecchio ma col nome non del programma
            continue;
        }
        auto const size = fileInfo.size ();
        if (QFile::remove (fileInfo.absoluteFilePath ())) {
            ++removed;
            bytes += size;
        } else {
            ++failed;
            LOG_WARN ("File salvati: non riesco a cancellare " << QDir::toNativeSeparators (fileInfo.absoluteFilePath ()).toStdString ());
        }
    }
    LOG_INFO ("File salvati piu' vecchi di " << daysOld << " giorni: cancellati " << removed << " (" << bytes / 1048576
              << " MB), non cancellati per errore " << failed << ", lasciati " << kept
              << " *.wav/*.c2 vecchi con un nome non del programma, in " << QDir::toNativeSeparators (dir.absolutePath ()).toStdString ());
}

void MainWindow::alertQSYmessage ()
{
  // IC8TEM-Claude (5/12 notte, IC8TEM: «avvisi sonori mai»): nessun suono, qualunque impostazione ereditata
  LOG_DEBUG ("avviso sonoro QSY non suonato (avvisi sonori mai)");
  if ((true)) return;
#ifdef WIN32
  QAudioOutput info(QAudioDeviceInfo::defaultOutputDevice());
  QAudioFormat format;
  format.setCodec("audio/pcm");
  format.setSampleRate (48000);
  format.setChannelCount (1);
  format.setSampleSize (16);
  format.setSampleType(QAudioFormat::SignedInt);
  QAudioOutput* audio;
  audio = new QAudioOutput(format, this);
  connect(audio, SIGNAL(stateChanged(QAudio::State)), this, SLOT(handleStateChanged(QAudio::State)));
  QFile *effect1 = new QFile(this);
  effect1->setFileName (app_sounds_directory ().absoluteFilePath ("Message.wav"));
  effect1->open(QIODevice::ReadOnly);
  audio->start(effect1);
#else
  QSound::play (app_sounds_directory ().absoluteFilePath ("Message.wav"));  // for Linux and macOS
#endif
}

void MainWindow::applyExperimentalFT8Filter(const DecodedText& decodedtext, bool& filtered)
{
  DecodeOutputPlan::ExperimentalFilterContext context;
  context.mode = m_mode;
  context.multithreadFt8 = m_multithreadFT8;
  context.reduceFalseDecodes = ui->actionReduce_false_decodes->isChecked();
  // voce 397 D4: stesse condizioni con cui decideExperimentalFilter guarda la lista; la prima volta si legge il file
  static bool allcallRead = false;
  if (!allcallRead && context.mode == "FT8" && !context.multithreadFt8 && context.reduceFalseDecodes
      && decodedtext.snr () < -20)
    {
      allcallRead = true;
      read_ALLCALL7 ();
    }
  context.allCallsigns = ALLCALL7;
  context.alreadyFiltered = filtered;
  filtered = DecodeOutputPlan::decideExperimentalFilter(decodedtext, context).filtered;
}

void MainWindow::processFoxSignals(const DecodedText& decodedtext)
{
  if(m_mode=="FT8" and SpecOp::FOX == m_specOp and
     (decodedtext.string().contains("R+") or decodedtext.string().contains("R-"))) {
    auto for_us  = decodedtext.string().contains(" " + m_config.my_callsign() + " ") or
        decodedtext.string().contains(" "+m_baseCall) or
        decodedtext.string().contains(m_baseCall+" ") or
        decodedtext.string().contains(" <" + m_config.my_callsign() + "> ");
    if(decodedtext.string().contains(" DE ")) for_us=true;
    if(for_us) {
      QString houndCall,houndGrid;
      decodedtext.deCallAndGrid(/*out*/houndCall,houndGrid);
      foxRxSequencer(decodedtext.string(),houndCall,houndGrid);
    }
  }
}

void MainWindow::processSFoxVerification(const DecodedText& decodedtext0, bool& filtered)
{
#ifdef FOX_OTP
          if (SpecOp::HOUND == m_specOp)
          {
            // Payload formats (from column 24 onward):
            //   Standard:  CALL.OTP        e.g. "K8R.920749"
            //   SuperFox:  $VERIFY$ CALL OTP  e.g. "$VERIFY$ VP2X/K1JT 920749"
            // Callsigns may include '/' and decoder output may contain variable spacing.
            static const QRegularExpression stdPayloadRe{
                QStringLiteral("^([A-Z0-9]{2,6})\\.([0-9]{6})$")};
            static const QRegularExpression verifyPayloadRe{
                QStringLiteral("^\\$VERIFY\\$\\s+([A-Z0-9/]{2,13})\\s+([0-9]{6})$")};

            QString const payload = decodedtext0.mid(24, -1).trimmed();
            QString callsign, otp;
            unsigned int hz = 0;

            QRegularExpressionMatch payloadMatch = stdPayloadRe.match(payload);
            if (payloadMatch.hasMatch()) {
              callsign = payloadMatch.captured(1);
              otp = payloadMatch.captured(2);
              hz = static_cast<unsigned int>(decodedtext0.frequencyOffset());
            } else if (m_config.superFox() &&
                       (payloadMatch = verifyPayloadRe.match(payload)).hasMatch()) {
              callsign = payloadMatch.captured(1);
              otp = payloadMatch.captured(2);
              hz = 750;
            }

            if (!callsign.isEmpty()) {
              if (!m_config.ShowOTP() || otp == QLatin1String("000000"))
                filtered = true;

              QDateTime verifyDateTime;
              if (m_diskData) {
                verifyDateTime = m_UTCdiskDateTime;
              } else {
                verifyDateTime = QDateTime(QDateTime::currentDateTimeUtc().date(),
                                           QTime::fromString(decodedtext0.left(6), "hhmmss"));
              }
              if (otp != QLatin1String("000000")) {
                FoxVerifier *fv = new FoxVerifier(http_user_agent (),
                                                  &m_network_manager,
                                                  m_config.OTPUrl(),
                                                  callsign,
                                                  verifyDateTime,
                                                  otp,
                                                  hz);
                connect(fv, &FoxVerifier::verifyComplete, this, &MainWindow::handleVerifyMsg);
                m_verifications << fv;
              }
            }
          }
#endif
}

DecodedMessageReaction::ReactionDisposition MainWindow::processWaitReplyCall(
  DecodedText const& message, DecodedMessageReaction::WaitDecodeSource source,
  bool * block_right_display)
{
  if (m_hisCall.isEmpty() || m_diskData) return DecodedMessageReaction::ReactionDisposition::NoReaction;
  auto const receivedPeriod = source == DecodedMessageReaction::WaitDecodeSource::SlowDecoder
    ? m_activeJt9Decode.context.sequenceStart : m_dateTimeSeqStart;
  auto stale = [this] (std::optional<WaitRetryContext> const& attempt) {
    return attempt && (attempt->call != Radio::base_callsign(m_hisCall)
      || attempt->mode != m_mode || attempt->band != nominalRxBand () || attempt->period != m_TRperiod);
  };
  if (stale(m_waitReplyAttempt)) cancelWaitRetry(true);
  if (stale(m_waitCallAttempt)) cancelWaitRetry(false);
  acknowledgeWaitReply(message, receivedPeriod);

  bool const waitFeaturesEnabled = m_config.Wait_features_enabled();
  WaitFeatureContext const waitContext {
    m_mode,
    m_specOp,
    waitFeaturesEnabled,
    ui->cbAutoSeq->isChecked(),
    !m_hisCall.isEmpty(),
    m_config.NCCC_Sprint()
  };
  bool eligible = false;
  if (source == DecodedMessageReaction::WaitDecodeSource::SlowDecoder) {
    bool const slowMode = slow_wait_feature_mode_supported (m_mode);
    bool const nccc = nccc_sprint_auto_reply (waitContext);
    bool const waitReply = waitFeaturesEnabled && !ui->autoButton->isChecked();
    bool const waitCall = wait_and_call && wait_and_call_arming_eligible (waitContext)
      && !no_wait_and_call;
    eligible = slowMode && (nccc || waitReply || waitCall);
  } else {
    bool const waitReply = waitFeaturesEnabled && !ui->autoButton->isChecked();
    bool const waitCall = wait_and_call && wait_and_call_arming_eligible (waitContext);
    eligible = m_mode == "MSK144"
      && (waitReply || waitCall || ui->DX_Call_Button->isChecked());
  }
  if (!eligible) return DecodedMessageReaction::ReactionDisposition::NoReaction;

  auto snapshot = qsoReactionSnapshot();
  auto const sender = parseDecodedMessage(message.message()).sender;
  if (ui->actionIgnoreIgnored->isChecked()) {
    for (auto const& entry : ignoreList.split(',', SkipEmptyParts)) {
      auto const call = entry.trimmed();
      if (!call.isEmpty() && Radio::base_callsign(call) == Radio::base_callsign(sender)) {
        snapshot.waitStationIgnored = true;
        break;
      }
    }
  }
  auto const plan = DecodedMessageReaction::planWaitReplyCall(message, snapshot, source);
  if (!applyWaitReactionPlan(plan, message, block_right_display))
    return DecodedMessageReaction::ReactionDisposition::NoReaction;
  return plan.disposition;
}
bool MainWindow::applyFiltering(const DecodedText& decodedtext, bool& filtered,
                                 DecodeClassification const * classification)
{
  if (m_nbmG7 && !m_diskData)        // NBMODES-IC8TEM: locatori mancanti da G7VRD
    {
      QString deCall, deGrid;
      decodedtext.deCallAndGrid (deCall, deGrid);
      m_nbmG7->request (deCall);
      // 1/12: locatori cambiati imparati dalle decodifiche (stazioni spostate, portatili)
      if (!deGrid.isEmpty ())
        m_nbmG7->observe (deCall, deGrid, decodedtext.string ().left (6).trimmed (), decodedtext.snr (), decodedtext.isLowConfidence ());
      // IC8TEM-Claude (8/12, Attivita' del mercoledi'): locatore sentito in aria, prima fonte del confronto
      if (!deGrid.isEmpty () && !decodedtext.isLowConfidence ())
        nbm::locatorVote ().note (nbm::LocatorVote::Decode, deCall, deGrid);
    }
  auto const decision = decodeFilterDecision (decodedtext, filtered, classification);
  filtered = decision.filtered;
  if (decision.resetPounceScores) m_autoRespondScores.reset ();
  return decision.continueProcessing;
}

DecodeOutputPlan::KeywordFilterDecision MainWindow::decodeFilterDecision (
  DecodedText const& decodedtext, bool initiallyFiltered, DecodeClassification const * classification) const
{
  DecodeOutputPlan::KeywordFilterContext keywordContext;
  keywordContext.mode = m_mode;
  keywordContext.specOp = m_specOp;
  keywordContext.alreadyFiltered = initiallyFiltered;
  keywordContext.filterBySecondWord = m_config.filters_for_word2();
  keywordContext.alwaysPass = m_config.AlwaysPass();
  keywordContext.passKeywords = m_config.pass_keywords();
  keywordContext.blacklistEnabled = m_config.Blacklisted();
  keywordContext.blacklistKeywords = m_config.blacklist_keywords();
  keywordContext.whitelistEnabled = m_config.Whitelisted();
  keywordContext.whitelistKeywords = m_config.whitelist_keywords();
  keywordContext.waitAndPounceOnly = m_config.filters_for_Wait_and_Pounce_only();
  keywordContext.bypass = ui->cbBypass->isChecked();
  keywordContext.pounce = pounce;
  keywordContext.respondPolicy = autoRespondPolicy ();
  auto keywordDecision = DecodeOutputPlan::decideKeywordFilter(decodedtext, keywordContext);
  if (!keywordDecision.continueProcessing) return keywordDecision;

  DecodeOutputPlan::VisibilityFilterContext visibilityContext;
  visibilityContext.alreadyFiltered = keywordDecision.filtered;
  visibilityContext.alwaysPassed = keywordDecision.alwaysPassed;
  visibilityContext.bypass = keywordContext.bypass;
  visibilityContext.hideTerritory1 = ui->actionHideTerritory1->isChecked();
  visibilityContext.hideTerritory2 = ui->actionHideTerritory2->isChecked();
  visibilityContext.hideTerritory3 = ui->actionHideTerritory3->isChecked();
  visibilityContext.hideTerritory4 = ui->actionHideTerritory4->isChecked();
  visibilityContext.territory1 = m_config.Territory1();
  visibilityContext.territory2 = m_config.Territory2();
  visibilityContext.territory3 = m_config.Territory3();
  visibilityContext.territory4 = m_config.Territory4();
  // IC8TEM-Claude (10/12, voce 133): con «rispondi a tutti» la risposta al mio CQ resta anche se gia' a log
  bool const nbmAnswerAll = nbmAnswerAllCaller (decodedtext);
  visibilityContext.hideWorkedBefore = ui->actionHideB4->isChecked() && !nbmAnswerAll;
  visibilityContext.hideEurope = ui->actionHideEU->isChecked();
  visibilityContext.hideAsia = ui->actionHideAS->isChecked();
  visibilityContext.hideNorthAmerica = ui->actionHideNA->isChecked();
  visibilityContext.hideSouthAmerica = ui->actionHideSA->isChecked();
  visibilityContext.hideAfrica = ui->actionHideAF->isChecked();
  visibilityContext.hideOceania = ui->actionHideOC->isChecked();
  visibilityContext.hideAntarctica = ui->actionHideAN->isChecked();
  visibilityContext.hideIgnored = ui->actionHideIgnored->isChecked();
  visibilityContext.ignoreList = ignoreList;
  visibilityContext.hideNonLotw = m_nbmHideNonLotw && m_nbmHideNonLotw->isChecked ();
  if (m_mode == "FT8" || m_mode == "FT4")
    {
      visibilityContext.hideFreeText = m_nbmHideFreeText && m_nbmHideFreeText->isChecked ();
      visibilityContext.hideContest = m_nbmHideContest && m_nbmHideContest->isChecked ();
      visibilityContext.hideTelemetry = m_nbmHideTelemetry && m_nbmHideTelemetry->isChecked ();
    }
  visibilityContext.hideHashCall = m_nbmHideHashCall && m_nbmHideHashCall->isChecked ();
  visibilityContext.hideUnknownDxcc = m_nbmHideUnknownDxcc && m_nbmHideUnknownDxcc->isChecked ();
  visibilityContext.onlyCqAndEnds = m_nbmOnlyCqEnds && m_nbmOnlyCqEnds->isChecked ();
  if (visibilityContext.hideHashCall || visibilityContext.hideUnknownDxcc || visibilityContext.onlyCqAndEnds)
    {
      auto const baseOf = [] (QString const& c) {return Radio::base_callsign (c);};
      visibilityContext.involvesCurrentDx = nbm::involvesCurrentDx (
          decodedtext.message (), {Radio::base_callsign (ui->dxCallEntry->text ().trimmed ()),
                                   Radio::base_callsign (m_hisCall)}, +baseOf);
    }
  visibilityContext.myCall = m_config.my_callsign ();
  visibilityContext.isLotwUser = [this] (QString const& call) { return nbmIsLotwUser (call); };
  visibilityContext.hideWorkedToday = ui->actionHideToday->isChecked() && !nbmAnswerAll;
  visibilityContext.includeYesterday = m_config.twoDays();
  visibilityContext.txLog = txLog;
  if (visibilityContext.hideWorkedToday) {
    visibilityContext.today = QDateTime::currentDateTimeUtc().toString("yyyy-MM-dd");
    visibilityContext.yesterday = QDateTime::currentDateTimeUtc().addDays(-1).toString("yyyy-MM-dd");
  }
  visibilityContext.countryName = [this, classification] (QString const& deCall) {
    auto const entity_view = m_config.include_WAE_entities () ? AD1CCty::EntityView::WAE : AD1CCty::EntityView::DXCC;
    if (classification && classification->sender == deCall && classification->entity)
      return classification->entity->identity (entity_view).abbreviated_name;
    return m_logBook.countries()->lookup(deCall).identity(entity_view).abbreviated_name;
  };
  visibilityContext.continent = [this, classification] (QString const& deCall) {
    if (classification && classification->sender == deCall && classification->entity)
      return AD1CCty::continent (classification->entity->continent);
    return AD1CCty::continent(m_logBook.countries()->lookup(deCall).continent);
  };
  visibilityContext.workedBeforeOnBand = [this, classification] (QString const& deCall, QString const& deGrid) {
    if (classification && classification->sender == deCall)
      return classification->workedOnBand && classification->workedOnBand->call;
    bool callWorked {false};
    bool countryWorked;
    bool gridWorked;
    bool continentWorked;
    bool cqZoneWorked;
    bool ituZoneWorked;
    auto const& lookedUp = m_logBook.countries()->lookup(deCall);
    m_logBook.match(deCall, m_mode, deGrid, lookedUp, callWorked, countryWorked,
                    gridWorked, continentWorked, cqZoneWorked, ituZoneWorked, nominalRxBand ());
    return callWorked;
  };
  keywordDecision.filtered = DecodeOutputPlan::decideVisibilityFilter(decodedtext, visibilityContext).filtered;
  return keywordDecision;
}

void MainWindow::completeBestSP (quint64 backendRequest)
{
  auto const now = QDateTime::currentDateTimeUtc ();
  if (m_bestSP.timeout (now))
    {
      setBestSPArmed (false, tr ("Best S+P timed out."));
      return;
    }
  if (m_bestSP.armed () && (m_mode != "FT4" || CALLING != m_QSOProgress
      || m_transmitting || m_txing || g_iptt || m_tx_when_ready || ptt1Timer.isActive ()
      || !activeDecodeOperatingContextMatchesCurrent ()))
    {
      setBestSPArmed (false);
      return;
    }
  auto const& context = m_activeJt9Decode.context;
  BestSPController::Policy const policy {m_config.best_sp_new_dxcc (), m_config.best_sp_new_call_on_band ()};
  auto const selected = m_bestSP.complete (
    {m_decodeCycleGeneration, backendRequest, context}, now, policy,
    [this, &context, &now] (DecodedText const& message, BestSPController::Policy const& currentPolicy)
      -> std::optional<BestSPController::Reason> {
      auto const facts = classifyDecode (message, context.mode, context.band, m_logBook);
      if (!facts.worked || facts.sender == m_config.my_callsign ()) return {};
      auto const filters = decodeFilterDecision (message, false, &facts);
      if (!filters.continueProcessing || filters.filtered) return {};
      // IC8TEM-Claude (12/12, revisione delle voci 250-251, JTDX rc9 «CQ direzionali»): la scelta differita di Best
      // S+P in FT4 (deferCQSelection) saltava il controllo dei CQ diretti: un «CQ NA» o un «CQ DX» dal mio continente
      // poteva essere scelto e chiamato, mentre il W&P normale (updateRespondTarget) li scarta. Ora come il W&P.
      if (nbmDirectedCqNotForMe (message.message (), false)) return {};
      if (ui->actionIgnoreIgnored->isChecked () && nbm_ignore_has (ignoreList, facts.sender)) return {};
      if (ui->actionIgnoreB4->isChecked () && !ui->cbBypass->isChecked ()
          && facts.workedOnBand && facts.workedOnBand->call) return {};
      if (ui->actionIgnoreToday->isChecked ())
        {
          auto workedOnDate = [&] (QDate const& date) {
            // IC8TEM-Claude (11/12, voce 180 = T1 #21): indice al posto della regex nuova a ogni riga
            return nbm::txLogWorkedOn (txLog, date.toString ("yyyy-MM-dd"), facts.sender);
          };
          if (workedOnDate (now.date ()) || (m_config.twoDays () && workedOnDate (now.date ().addDays (-1)))) return {};
        }
      if (currentPolicy.newDxcc && !facts.worked->entity) return BestSPController::Reason::NewDXCC;
      if (currentPolicy.newCallOnBand && facts.workedOnBand && !facts.workedOnBand->call)
        return BestSPController::Reason::CallBand;
      return {};
    });
  if (!selected) return;
  auto const reason = selected->reason == BestSPController::Reason::NewDXCC
    ? tr ("new DXCC entity") : tr ("callsign not worked on this band");
  setBestSPArmed (false, tr ("Best S+P selected %1: %2.")
    .arg (parseDecodedMessage (selected->message.message ()).sender, reason));
  QScopedValueRollback<bool> selectionContext {m_bDoubleClicked, true};
  processSyntheticMessage (selected->message, DecodedMessageReaction::SelectionOrigin::AutomaticSelection);
}

void MainWindow::applyHighlighting(const DecodedText& decodedtext, DisplayText * decodePane, bool updateAlertState,
                                   bool& play_Wanted, bool& play_DXcall, DecodeClassification const * classification)
{
  if (!decodePane) return;

  QString text = decodedtext.string().replace("<","").replace(">","");
  if(ui->actionHighlightB4->isChecked() or ui->actionHighlightToday->isChecked() or ui->actionHighlightIgnored->isChecked()
     or ui->actionHighlightTerritory1->isChecked() or ui->actionHighlightTerritory2->isChecked()
     or ui->actionHighlightTerritory3->isChecked() or ui->actionHighlightTerritory4->isChecked()) {
      QString today = QDateTime::currentDateTimeUtc().toString ("yyyy-MM-dd");
      QString yesterday = QDateTime::currentDateTimeUtc().addDays(-1).toString ("yyyy-MM-dd");
      QString deCall;
      QString deGrid;
      decodedtext.deCallAndGrid(/*out*/deCall,deGrid);
      if (ui->actionHighlightB4->isChecked()) {
          auto const ownClassification = classification ? DecodeClassification {}
            : classifyDecode (decodedtext, m_mode, nominalRxBand (), m_logBook);
          auto const& facts = classification ? *classification : ownClassification;
          if (facts.workedOnBand && facts.workedOnBand->call)
            decodePane->highlight_callsign(deCall, QColor(195,195,195), QColor(0,0,0), true);
      }
      if (ui->actionHighlightToday->isChecked() && (
          nbm::txLogWorkedOn (txLog, today, deCall)
          or (m_config.twoDays() && nbm::txLogWorkedOn (txLog, yesterday, deCall)))) {
        decodePane->highlight_callsign(deCall, QColor(100,100,100), QColor(255,255,0), true);
      }
      if (ui->actionHighlightIgnored->isChecked() && nbm_ignore_has(ignoreList, deCall)) {
        decodePane->highlight_callsign(deCall, QColor(85,0,0), QColor(255,255,0), true);
      }
      if (ui->actionHighlightTerritory1->isChecked() or ui->actionHighlightTerritory2->isChecked() or
          ui->actionHighlightTerritory3->isChecked() or ui->actionHighlightTerritory4->isChecked()) {
        auto const looked_up = classification && classification->entity
          ? *classification->entity : m_logBook.countries ()->lookup (deCall);
        auto const entity_view = m_config.include_WAE_entities () ? AD1CCty::EntityView::WAE : AD1CCty::EntityView::DXCC;
        auto const& countryName = looked_up.identity (entity_view).abbreviated_name;
        if (ui->actionHighlightTerritory1->isChecked() && countryName.contains(m_config.Territory1())
            && (m_config.Territory1()!="") && !ui->cbBypass->isChecked()) decodePane->highlight_callsign(deCall, QColor(115,43,245), QColor(255,255,255), true);
        if (ui->actionHighlightTerritory2->isChecked() && countryName.contains(m_config.Territory2())
            && (m_config.Territory2()!="") && !ui->cbBypass->isChecked()) decodePane->highlight_callsign(deCall, QColor(115,43,245), QColor(255,255,255), true);
        if (ui->actionHighlightTerritory3->isChecked() && countryName.contains(m_config.Territory3())
            && (m_config.Territory3()!="") && !ui->cbBypass->isChecked()) decodePane->highlight_callsign(deCall, QColor(115,43,245), QColor(255,255,255), true);
        if (ui->actionHighlightTerritory4->isChecked() && countryName.contains(m_config.Territory4())
            && (m_config.Territory4()!="") && !ui->cbBypass->isChecked()) decodePane->highlight_callsign(deCall, QColor(115,43,245), QColor(255,255,255), true);
      }
  }

  // highlight orange and blue callsigns
  if (m_config.highlight_orange() or (m_config.highlight_blue()) or ui->actionHighlight_Whitelist_entries->isChecked()) {
    QString deCall;
    QString deGrid;
    decodedtext.deCallAndGrid(/*out*/deCall,deGrid);
    if (m_config.highlight_orange() && deCall.size()>2
        && HighlightingRules::matchesCallsignPrefix(m_config.highlight_orange_callsigns(), deCall)) {
      decodePane->highlight_callsign(deCall, QColor(225,75,0), QColor(255,255,255), true);
      if (updateAlertState && m_config.alert_Enabled() && m_config.alert_Wanted() && !m_muted) play_Wanted = true;
    }
    if (m_config.highlight_orange() && deGrid.size()>3 && m_config.highlight_orange_callsigns().contains(deGrid)) {
      decodePane->highlight_callsign(deGrid, QColor(225,75,0), QColor(255,255,255), true);
      if (updateAlertState && m_config.alert_Enabled() && m_config.alert_Wanted() && !m_muted) play_Wanted = true;
    }
    if (m_config.highlight_blue() && deCall.size()>2
        && HighlightingRules::matchesCallsignPrefix(m_config.highlight_blue_callsigns(), deCall)) {
      decodePane->highlight_callsign(deCall, QColor(0,100,255), QColor(255,255,255), true);
      if (updateAlertState && m_config.alert_Enabled() && m_config.alert_Wanted() && !m_muted) play_Wanted = true;
    }
    if (m_config.highlight_blue() && deGrid.size()>3 && m_config.highlight_blue_callsigns().contains(deGrid)) {
      decodePane->highlight_callsign(deGrid, QColor(0,100,255), QColor(255,255,255), true);
      if (updateAlertState && m_config.alert_Enabled() && m_config.alert_Wanted() && !m_muted) play_Wanted = true;
    }
    // highlight directional calls
    QStringList tw;
    if (m_mode == "FT8" or m_mode == "FT4" or m_mode == "Q65" or m_mode == "FST4") {
      tw=text.mid(24).split(" ",SkipEmptyParts);
    } else {
      tw=text.mid(22).split(" ",SkipEmptyParts);
    }
    if (tw.size() > 2) {
      if (m_config.highlight_orange() && tw[0]=="CQ"
          && HighlightingRules::matchesDirectionalCall(m_config.highlight_orange_callsigns(), tw[1])) {
        decodePane->highlight_callsign(tw[1], QColor(225,75,0), QColor(255,255,255), true);
        if (updateAlertState && m_config.alert_Enabled() && m_config.alert_Wanted() && !m_muted && tw[1]!="") play_Wanted = true;
      }
      if (m_config.highlight_blue() && tw[0]=="CQ"
          && HighlightingRules::matchesDirectionalCall(m_config.highlight_blue_callsigns(), tw[1])) {
        decodePane->highlight_callsign(tw[1], QColor(0,100,255), QColor(255,255,255), true);
        if (updateAlertState && m_config.alert_Enabled() && m_config.alert_Wanted() && !m_muted && tw[1]!="") play_Wanted = true;
      }
    }
    // highlight Whitelist entries
    if (ui->actionHighlight_Whitelist_entries->isChecked() && deCall.size()>2 &&
        MessageFilter::containsAny(deCall, m_config.whitelist_keywords())) {
      decodePane->highlight_callsign(deCall, QColor(170,0,127), QColor(255,255,255), true);
      if (updateAlertState && m_config.alert_Enabled() && m_config.alert_Wanted() && !m_muted) play_Wanted = true;
    }
  }

  // Highlight DX Call/Grid
  if (!pounce && (m_config.highlight_DXcall() or (updateAlertState && m_config.alert_Enabled())) && (m_hisCall != "") &&
      ((decodedtext.string().contains(nbmDxCallRegex (m_hisCall)[0]))
       || (decodedtext.string().contains(nbmDxCallRegex (m_hisCall)[1]))
       || (decodedtext.string().contains(nbmDxCallRegex (m_hisCall)[2]))
       || (decodedtext.string().contains(nbmDxCallRegex (m_hisCall)[3])))) {
    if (updateAlertState && m_config.alert_Enabled() && m_config.alert_DXcall() && !m_muted) play_DXcall = true;
    if (m_config.highlight_DXcall()) {
      decodePane->highlight_callsign(m_hisCall, QColor(255,0,0), QColor(255,255,255), true);
      if (updateAlertState) {
        auto pane = QPointer<DisplayText> {decodePane};
        auto call = m_hisCall;
        // Repeated highlighting keeps the Band Activity marking visible when external clients update it.
        QTimer::singleShot (500, this, [pane, call] {if (pane) pane->highlight_callsign(call, QColor(255,0,0), QColor(255,255,255), true);});
        QTimer::singleShot (1000, this, [pane, call] {if (pane) pane->highlight_callsign(call, QColor(255,0,0), QColor(255,255,255), true);});
        QTimer::singleShot (2500, this, [pane, call] {if (pane) pane->highlight_callsign(call, QColor(255,0,0), QColor(255,255,255), true);});
      }
    }
  }
  if (!pounce && (m_config.highlight_DXgrid () or (updateAlertState && m_config.alert_Enabled())) && (m_hisGrid!="") &&
      (decodedtext.string().contains(m_hisGrid.left(4))))  {
    if (m_config.highlight_DXgrid()) decodePane->highlight_callsign(m_hisGrid.left(4), QColor(0,0,200), QColor(255,255,255), true);
    if (updateAlertState && m_config.alert_Enabled() && m_config.alert_DXcall() && !m_muted) play_DXcall = true;
  }
}

// IC8TEM-Claude (12/12, voce 397 C5, IC8TEM: «Decodifica più leggera»): le 4 regex del nominativo DX si
// costruivano e compilavano per ogni riga decodificata, in entrambi i pannelli; ora una volta per nominativo.
// Stessi testi di prima e nominativo non protetto come prima (stessi risultati anche con caratteri speciali).
// Solo thread della GUI.
std::array<QRegularExpression, 4> const& MainWindow::nbmDxCallRegex (QString const& call)
{
  static QString cached;
  static bool built = false;
  static std::array<QRegularExpression, 4> re;
  if (!built || call != cached)
    {
      built = true;
      cached = call;
      re = {QRegularExpression {"(\\w+) " + call}, QRegularExpression {"(\\w+) <" + call + ">"},
            QRegularExpression {"<(\\w+)> " + call}, QRegularExpression {"<...> " + call}};
    }
  return re;
}

void MainWindow::playDecodeAlertSound(bool play_Wanted, bool play_DXcall)
{
  QTimer::singleShot (100, this, [this, play_Wanted, play_DXcall] {
    auto const sound = selectDecodeAlertSound(m_config.alert_Enabled(), m_config.alert_DXcall(), m_config.alert_Wanted(),
                                              play_Wanted, play_DXcall, !m_hisCall.isEmpty());
    playDecodeAlertSound(sound);
  });
}

void MainWindow::playDecodeAlertSound(DecodeAlertSound sound)
{
  if (sound == DecodeAlertSound::None) return;
  // IC8TEM-Claude (5/12 notte, IC8TEM: «avvisi sonori mai»): DXcall.wav/Wanted.wav non suonano piu',
  // qualunque impostazione ereditata (JTDX)
  LOG_DEBUG ("avviso sonoro DX/Wanted non suonato (avvisi sonori mai)");
  if ((true)) return;

#ifdef WIN32
  QAudioOutput info(QAudioDeviceInfo::defaultOutputDevice());
  QString audioPath = m_config.voice_directory ().absolutePath ();
  QAudioFormat format;
  format.setCodec("audio/pcm");
  format.setSampleRate (48000);
  format.setChannelCount (1);
  format.setSampleSize (16);
  format.setSampleType(QAudioFormat::SignedInt);
  QAudioOutput* audio;
  audio = new QAudioOutput(format, this);
  connect(audio, SIGNAL(stateChanged(QAudio::State)), this, SLOT(handleStateChanged(QAudio::State)));
  QFile *effect1 = new QFile(this);
  if (sound == DecodeAlertSound::DXcall) effect1->setFileName(QString("%1/%2").arg(audioPath, "DXcall.wav"));
  else if (sound == DecodeAlertSound::Wanted) effect1->setFileName(QString("%1/%2").arg(audioPath, "Wanted.wav"));
  effect1->open(QIODevice::ReadOnly);
  audio->start(effect1);
#else
  if (sound == DecodeAlertSound::DXcall) QSound::play (m_config.voice_directory ().absoluteFilePath ("DXcall.wav"));  // for Linux and macOS
  else if (sound == DecodeAlertSound::Wanted) QSound::play (m_config.voice_directory ().absoluteFilePath ("Wanted.wav"));  // for Linux and macOS
#endif
}

MainWindow::DecodeAlertSound MainWindow::selectDecodeAlertSound(bool alertsEnabled, bool dxCallAlertEnabled,
                                                                bool wantedAlertEnabled, bool play_Wanted,
                                                                bool play_DXcall, bool hasDXCall)
{
  if (!alertsEnabled) return DecodeAlertSound::None;
  if (dxCallAlertEnabled && play_DXcall && hasDXCall) return DecodeAlertSound::DXcall;
  if (wantedAlertEnabled && play_Wanted) return DecodeAlertSound::Wanted;
  return DecodeAlertSound::None;
}

bool MainWindow::tryAutomaticSelection(DecodedText const& message, bool * block_right_display)
{
  auto snapshot = qsoReactionSnapshot(Qt::NoModifier, DecodedMessageReaction::SelectionOrigin::AutomaticSelection);
  snapshot.doubleClicked = true;
  snapshot.quickCall = false;
  auto const selection = DecodedMessageReaction::planProcessMessage(message, snapshot);
  if (selection.disposition != DecodedMessageReaction::ReactionDisposition::Reacted
      || !prepareAutoTxEnable(TxControlOrigin::Automatic, TxEnableIntent::DecodedSelection)) return false;
  {
    QScopedValueRollback<bool> selectionContext {m_bDoubleClicked, true};
    if (!applyQsoReactionPlan(selection, message, block_right_display)) return false;
  }
  if (!canEnableAutoTx(TxControlOrigin::Automatic, TxEnableIntent::DecodedSelection)) return false;
  return installAutoTxEnabled(true);
}

void MainWindow::updateRespondTarget(const DecodedText& decodedtext, const QString& text, bool pounce,
                                     QDateTime const& decodePeriodStart, bool diskData,
                                     DecodeClassification const * known)
{
  bool const fullDuplexBlocked = ui->actionFull_Duplex_Mode->isChecked() && m_txing;
  bool const currentPeriodCaller = !diskData
    && !filtered
    && !ignored
    && !fullDuplexBlocked
    && m_autoRespondPeriodState.accepts(decodePeriodStart)
    && isDirectAutoRespondCandidate(decodedtext, m_config.my_callsign());
  // voce 4: con la Multi Answer accesa «DXCC+Dist» vale come «First» (tutto come prima)
  auto const periodPolicy = nbm::respond::effectivePolicy (m_autoRespondPeriodState.policy(), m_nbmMaOn);
  auto const pouncePolicy = nbm::respond::effectivePolicy (autoRespondPolicy (), m_nbmMaOn);
  bool const pounceCq = pounce
    && text.contains(" CQ ")
    && m_config.Wait_features_enabled()
    && !nbmDirectedCqNotForMe (decodedtext.message ());   // voce 251: «CQ NA», «CQ DX» dal mio continente, «CQ 145»

  bool const selectPounceFirst = pounceCq
    && !filtered
    && !ignored
    && !fullDuplexBlocked
    && !m_autoRespondSelectionLatch.isSelected()
    && nbm::wp::respondAvailable (ui->respondComboBox, ui->actionSWL_Mode->isChecked ())
    && pouncePolicy == AutoRespondPolicy::First;
  bool const selectCurrentFirst = currentPeriodCaller
    && AutoRespondPolicy::First == periodPolicy
    && m_autoRespondPeriodState.canClaimFirst(decodePeriodStart);
  if (selectPounceFirst || selectCurrentFirst) {
    if (!tryAutomaticSelection(decodedtext)) return;
    if (selectPounceFirst) m_autoRespondSelectionLatch.selectFor();
    if (selectCurrentFirst) m_autoRespondPeriodState.claimFirst(decodePeriodStart);
    auto now = QDateTime::currentDateTimeUtc();
    m_dateTimeQSOOn = now.addSecs (-(m_ntx - 1) * int(m_TRperiod) - int(fmod(double(now.time().second()),m_TRperiod)));
    m_nbmQsoMyCall = m_config.my_callsign (); m_nbmQsoMyGrid = m_config.my_grid ();   // sottoprofili
    if (pounce) {
      startWaitRetry(false, int(6200.0*m_TRperiod), decodePeriodStart, true, WaitCallTimeoutOwner::Pounce);
    }
  }

  QString deCall;
  QString deGrid;
  decodedtext.deCallAndGrid(/*out*/deCall,deGrid);

  bool const selectPounceDistance = pounceCq
    && pouncePolicy == AutoRespondPolicy::MaxDistance
    // IC8TEM-Claude (12/12, voce 390 C4, IC8TEM: «C1 C2 C3 C4 D1 D3»): la politica prima di txLog.contains, che
    // scorre tutto wsjtx.log; prima le 4 ricerche giravano per ogni riga CQ in Caccia qualunque fosse la politica
    && !filtered
    && !ignored
    && !fullDuplexBlocked
    && !txLog.contains(deCall)
    && deGrid.contains(MainWindow::grid_regexp)
    && nbm::wp::respondAvailable (ui->respondComboBox, ui->actionSWL_Mode->isChecked ());
  bool const selectCurrentDistance = currentPeriodCaller
    && AutoRespondPolicy::MaxDistance == periodPolicy;
  if (selectPounceDistance || selectCurrentDistance) {
    double utch=0.0;
    int nAz,nEl,nDmiles,nDkm,nHotAz,nHotABetter;
    azdist_(const_cast <char *> ((m_config.my_grid () + "      ").left (6).toLatin1().constData()),
            const_cast <char *> ((deGrid + "      ").left (6).toLatin1().constData()),&utch,
            &nAz,&nEl,&nDmiles,&nDkm,&nHotAz,&nHotABetter,6,6);
    int distancePoints=nDkm;
    if (!deGrid.contains(MainWindow::grid_regexp)) distancePoints=1;
    if(m_autoRespondScores.wouldImproveDistance(distancePoints)) {
      if (!tryAutomaticSelection(decodedtext)) return;
      m_autoRespondScores.considerDistance(distancePoints);
      m_deCall=deCall;
      if (pounce) {
        startWaitRetry(false, int(6200.0*m_TRperiod), decodePeriodStart, true, WaitCallTimeoutOwner::Pounce);
      }
      ui->dxCallEntry->setText(deCall);
      genStdMsgs(QString::number(decodedtext.snr()));
      ui->RxFreqSpinBox->setValue(decodedtext.frequencyOffset());
      setTxMsg(m_ntx);
      m_currentMessageType=m_ntx;
      auto now = QDateTime::currentDateTimeUtc();
      m_dateTimeQSOOn = now.addSecs (-(m_ntx - 1) * int(m_TRperiod) - int(fmod(double(now.time().second()),m_TRperiod)));
      m_nbmQsoMyCall = m_config.my_callsign (); m_nbmQsoMyGrid = m_config.my_grid ();   // sottoprofili
    }
  }

  // IC8TEM-Claude (9/12, voce 4): «CQ: DXCC+Dist», prima DXCC nuovo / nuovo in banda / nominativo nuovo in
  // banda, poi il piu' lontano. Come Max Dist la scelta migliora riga per riga nello stesso periodo.
  bool const selectPouncePriority = pounceCq
    && pouncePolicy == AutoRespondPolicy::NewDxccThenDistance
    && !filtered
    && !ignored
    && !fullDuplexBlocked
    && !txLog.contains(deCall)
    && nbm::wp::respondAvailable (ui->respondComboBox, ui->actionSWL_Mode->isChecked ());
  bool const selectCurrentPriority = currentPeriodCaller
    && AutoRespondPolicy::NewDxccThenDistance == periodPolicy;
  if (selectPouncePriority || selectCurrentPriority) {
    // IC8TEM-Claude (9/12, voce 89): readFromStdout ha gia' classificato la stessa riga con lo stesso modo e la
    // stessa banda (known); la LotW in piu' aggiunge solo Highlight::LotW, che qui non conta
    DecodeClassification computed;
    if (!known) computed = classifyDecode (decodedtext, m_mode, nominalRxBand (), m_logBook);
    auto const& facts = known ? *known : computed;
    auto const has = [&facts] (DecodeHighlightingModel::Highlight h) {
      return std::find (facts.highlights.begin (), facts.highlights.end (), h) != facts.highlights.end ();
    };
    nbm::respond::Facts candidate;
    candidate.newDxcc = has (DecodeHighlightingModel::Highlight::DXCC);
    candidate.newDxccOnBand = has (DecodeHighlightingModel::Highlight::DXCCBand);
    candidate.newCallOnBand = has (DecodeHighlightingModel::Highlight::CallBand);
    candidate.distanceKm = facts.grid.isEmpty () ? 0 : nbm::gridDistanceKm (m_config.my_grid (), facts.grid);
    auto const rank = nbm::respond::rankOf (candidate);
    if (m_autoRespondScores.wouldImprovePriority(rank)) {
      if (!tryAutomaticSelection(decodedtext)) return;
      m_autoRespondScores.considerPriority(rank);
      LOG_INFO ("CQ DXCC+Dist: scelto " << deCall.toStdString () << " (novita' " << rank.novelty << ", "
                << rank.distanceKm << " km)");
      m_deCall=deCall;
      if (pounce) {
        startWaitRetry(false, int(6200.0*m_TRperiod), decodePeriodStart, true, WaitCallTimeoutOwner::Pounce);
      }
      ui->dxCallEntry->setText(deCall);
      genStdMsgs(QString::number(decodedtext.snr()));
      ui->RxFreqSpinBox->setValue(decodedtext.frequencyOffset());
      setTxMsg(m_ntx);
      m_currentMessageType=m_ntx;
      auto now = QDateTime::currentDateTimeUtc();
      m_dateTimeQSOOn = now.addSecs (-(m_ntx - 1) * int(m_TRperiod) - int(fmod(double(now.time().second()),m_TRperiod)));
      m_nbmQsoMyCall = m_config.my_callsign (); m_nbmQsoMyGrid = m_config.my_grid ();   // sottoprofili
    }
  }

  bool const selectPounceMaximum = pounceCq
    && pouncePolicy == AutoRespondPolicy::MaxSignal
    && !filtered
    && !ignored
    && !fullDuplexBlocked
    && !txLog.contains(deCall)
    && nbm::wp::respondAvailable (ui->respondComboBox, ui->actionSWL_Mode->isChecked ());
  bool const selectCurrentMaximum = currentPeriodCaller
    && AutoRespondPolicy::MaxSignal == periodPolicy;
  if ((selectPounceMaximum || selectCurrentMaximum)
      && m_autoRespondScores.wouldImproveMaximumDb(decodedtext.snr())) {
    if (!tryAutomaticSelection(decodedtext)) return;
    m_autoRespondScores.considerMaximumDb(decodedtext.snr());
    m_deCall=deCall;
    if (pounce) {
      startWaitRetry(false, int(6200.0*m_TRperiod), decodePeriodStart, true, WaitCallTimeoutOwner::Pounce);
    }
    ui->dxCallEntry->setText(deCall);
    genStdMsgs(QString::number(decodedtext.snr()));
    ui->RxFreqSpinBox->setValue(decodedtext.frequencyOffset());
    setTxMsg(m_ntx);
    m_currentMessageType=m_ntx;
    auto now = QDateTime::currentDateTimeUtc();
    m_dateTimeQSOOn = now.addSecs (-(m_ntx - 1) * int(m_TRperiod) - int(fmod(double(now.time().second()),m_TRperiod)));
    m_nbmQsoMyCall = m_config.my_callsign (); m_nbmQsoMyGrid = m_config.my_grid ();   // sottoprofili
  }

  bool const selectPounceMinimum = pounceCq
    && pouncePolicy == AutoRespondPolicy::MinSignal
    && !filtered
    && !ignored
    && !fullDuplexBlocked
    && !txLog.contains(deCall)
    && nbm::wp::respondAvailable (ui->respondComboBox, ui->actionSWL_Mode->isChecked ());
  bool const selectCurrentMinimum = currentPeriodCaller
    && AutoRespondPolicy::MinSignal == periodPolicy;
  if ((selectPounceMinimum || selectCurrentMinimum)
      && m_autoRespondScores.wouldImproveMinimumDb(decodedtext.snr())) {
    if (!tryAutomaticSelection(decodedtext)) return;
    m_autoRespondScores.considerMinimumDb(decodedtext.snr());
    m_deCall=deCall;
    if (pounce) {
      startWaitRetry(false, int(6200.0*m_TRperiod), decodePeriodStart, true, WaitCallTimeoutOwner::Pounce);
    }
    ui->dxCallEntry->setText(deCall);
    genStdMsgs(QString::number(decodedtext.snr()));
    ui->RxFreqSpinBox->setValue(decodedtext.frequencyOffset());
    setTxMsg(m_ntx);
    m_currentMessageType=m_ntx;
    auto now = QDateTime::currentDateTimeUtc();
    m_dateTimeQSOOn = now.addSecs (-(m_ntx - 1) * int(m_TRperiod) - int(fmod(double(now.time().second()),m_TRperiod)));
    m_nbmQsoMyCall = m_config.my_callsign (); m_nbmQsoMyGrid = m_config.my_grid ();   // sottoprofili
  }
}

void MainWindow::processSuperHoundVerification(const DecodedText& decodedtext0)
{
  if (isHoundOperation () && decodedtext0.mid(3,18).contains(" verified")) {
    m_houndVerified = true;
    write_all("Vf",decodedtext0.string());
  } else {
#ifndef FOX_OTP
    if (isSuperHoundOperation () && (decodedtext0.mid(4,2).contains("00") or decodedtext0.mid(4,2).contains("30"))) m_houndVerified = false;
#endif
  }
  updateHoundVerificationStyle ();
}

QString MainWindow::calculateDistanceAndBearing(const DecodedText& decodedtext)
{
  QString distance;
  QString deCall;
  QString deGrid;
  decodedtext.deCallAndGrid(deCall,deGrid);
  if ((m_config.showDistance() || m_config.showAzimuth()) && deGrid.contains(MainWindow::grid_regexp)) {
    double utch=0.0;
    int nAz,nEl,nDmiles,nDkm,nHotAz,nHotABetter;
    QString my_Grid = m_config.my_grid();
    if (my_Grid.length() < 5) my_Grid = m_config.my_grid().left(4)+"mm";
    QString de_Grid= deGrid.left(4)+"mm";
    azdist_(const_cast <char *> (my_Grid.toLatin1().constData()),
            const_cast <char *> (de_Grid.toLatin1().constData()),&utch,
            &nAz,&nEl,&nDmiles,&nDkm,&nHotAz,&nHotABetter,(FCL)6,(FCL)6);
    if (m_config.showDistance()) {
        int nd=nDkm;
        if(m_config.miles()) nd=nDmiles;
        distance = QString::number(nd);
        if(m_config.miles()) distance += " mi";
        if(!m_config.miles()) distance += " km";
    }
    if (m_config.showAzimuth()) {
        if (distance.length()) distance += " / ";
        distance += QString::number(nAz) + "°";
    }
  }
  return distance;
}

void MainWindow::displayDecodedTextLine(const DecodedText& decodedtext, const QByteArray& line_read, const QString& distance,
                                       bool haveFSpread, float fSpread, bool bDisplayPoints,
                                       DecodeClassification const& classification)
{
  if (m_mode == "FT8" || m_mode == "FT4") nbmLateNoteDecode (decodedtext.message ());   // D9: righe gia' viste e storico dei nominativi
  // G4 popup 13: righe filtrate (DXCC, quadrati, continenti) solo in ALL.TXT
  // IC8TEM-Claude (10/12, voce 145, IC8TEM: «l'esclusione dei filtri, ad esempio DL, OK, HB9 ecc., credo che non funzioni
  // in MSK: da me le stazioni passano comunque»): l'8/12 («deve scrivere tutto nella finestra principale») qui i modi
  // meteor scatter saltavano anche la finestra Filtri, che l'operatore accende apposta (di serie e' spenta). Ora vale
  // anche in MSK144/FSK441/...; le righe per me e quelle del DX in corso passano sempre (nbmFilterAccepts) e «solo
  // nuovi» resta spento nei modi MS, come «nascondi gia' lavorati».
  if (m_nbmFilter.enabled && m_nbmFilter.forDecodes && !nbmFilterAccepts (decodedtext)) return;
  bool displayed;
  if ((m_mode == "JT65" or m_mode == "JT9" or m_mode == "JT4") && m_config.DXCC()) {
    DecodedText decodedtextJT {((QString::fromUtf8(line_read.left(44).constData())) + (QString::fromUtf8(line_read.mid(62, 2).constData())))};
    // IC8TEM-Claude (11/12, voce 192, revisione): la riga accorciata perde le sigle a/d del JT65, il «DT?» guarda
    // quella intera
    QString const fullJtLine {QString::fromUtf8 (line_read.constData ())};
    displayed = ui->decodedTextBrowser->displayDecodedText (
      decodedtextJT, m_config.my_callsign (), m_mode, m_config.DXCC (),
      m_logBook, m_currentBandPeriod, m_config.ppfx (),
      nbmCqOnlyFilters (),
      haveFSpread, fSpread, bDisplayPoints, m_points, distance, m_muted, &classification, &fullJtLine);
  } else {
    if (ui->actionHide_AP_info->isVisible() && ui->actionHide_AP_info->isChecked()) {
      // Hide FT8 AP information
      QByteArray line = line_read;
      DecodedText decodedtext2 {(QString::fromUtf8(line.replace("a1","").replace("a2","").replace("a3","").replace("a4","")
                                 .replace("a5","").replace("a6","").replace("a7","").replace("a8","").replace("a9","").replace("?","")))};
      displayed = ui->decodedTextBrowser->displayDecodedText (
        decodedtext2, m_config.my_callsign (), m_mode, m_config.DXCC (),
        m_logBook, m_currentBandPeriod, m_config.ppfx (),
        nbmCqOnlyFilters (),
        haveFSpread, fSpread, bDisplayPoints, m_points, distance, m_muted, &classification);
    } else {
      displayed = ui->decodedTextBrowser->displayDecodedText (
        decodedtext, m_config.my_callsign (), m_mode, m_config.DXCC (),
        m_logBook, m_currentBandPeriod, m_config.ppfx (),
        nbmCqOnlyFilters (),
        haveFSpread, fSpread, bDisplayPoints, m_points, distance, m_muted, &classification);
    }
  }
  if (displayed)
    {
      ++m_nbmStatShown;
      Q_EMIT decodedMessageDisplayed (decodedtext.message ().simplified ());
    }
}

void MainWindow::set_mode_from_command_line(const QString& mode, bool lock_mode)
{
    QString m = mode.toLower();
    if (m == "ft8") {
        on_actionFT8_triggered();
    } else if (m == "ft4") {
        on_actionFT4_triggered();
    } else if (m == "jtty" && QStandardPaths::isTestModeEnabled ()) {
        on_actionJTTY_triggered();
    } else {
        LOG_INFO("Invalid or unsupported mode specified via command line: " << mode);
    }
    
    if (lock_mode) {
        m_modeLocked = true;
        updateModeControlLock ();
    }
}

// ---------------------------------------------------------------------------------------------
// NBMODES-IC8TEM: esclusioni, LoTW e CALL3.TXT

bool MainWindow::nbmIsLotwUser (QString const& call) const
{
  auto const& lotw = m_config.lotw_users ();
  if (!lotw.size ()) return true;            // elenco non ancora caricato: non nascondere nessuno
  return lotw.user (call) || lotw.user (Radio::base_callsign (call));
}

void MainWindow::nbmEditIgnoreList ()
{
  read_ignoreList ();
  QStringList calls;
  for (auto const& e : ignoreList.split (QRegularExpression {"[,\\s]+"}, SkipEmptyParts)) calls << e.trimmed ().toUpper ();
  calls.removeDuplicates ();
  QDialog dlg {this};
  dlg.setWindowTitle (tr ("Ignore list"));
  auto * lay = new QVBoxLayout {&dlg};
  auto * info = new QLabel {tr ("One callsign per line. You can add, remove or paste a list: commas and spaces also work as separators. Matching is exact (ignoring K1ABC does not hide WK1ABC). No length limit. Portable callsigns are allowed: IC8TEM also hides IC8TEM/P and F/IC8TEM, IC8TEM/P hides only IC8TEM/P."), &dlg};
  info->setWordWrap (true);
  auto * ed = new QPlainTextEdit {&dlg};
  ed->setPlainText (calls.join ('\n'));
  ed->setFont (QFont {"Courier New", font ().pointSize ()});
  auto * bb = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg};
  bb->button (QDialogButtonBox::Ok)->setText (tr ("Save"));
  bb->button (QDialogButtonBox::Cancel)->setText (tr ("Cancel"));
  connect (bb, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
  connect (bb, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
  lay->addWidget (info);
  lay->addWidget (ed, 1);
  lay->addWidget (bb);
  dlg.resize (360, 420);
  if (dlg.exec () != QDialog::Accepted) return;
  QStringList out;
  for (auto const& e : ed->toPlainText ().split (QRegularExpression {"[,;\\s]+"}, SkipEmptyParts))
    {
      auto const c = e.trimmed ().toUpper ();
      if (!c.isEmpty () && !out.contains (c)) out << c;
    }
  QFile f {writable_file_path (m_config.writeable_data_dir (), "ignore.list")};
  ensure_parent_directory (f.fileName ());
  if (f.open (QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
    {
      QTextStream ts {&f};
      for (auto const& c : out) ts << c << ",\n";
      f.close ();
    }
  ignoreList.clear ();
  read_ignoreList ();
  showStatusMessage (tr ("Ignore list: %1 callsigns").arg (out.size ()));
}

void MainWindow::nbmUpdateCall3 (bool interactive)
{
  // IC8TEM-Claude (18/12, voce 492 secondo punto, IC8TEM: «Sì, niente download in prova»): anche dal menu e dalle
  // Impostazioni, in --test-mode CALL3.TXT non si scarica
  if (nbm::testnet::call3Update (QStandardPaths::isTestModeEnabled ()) == nbm::testnet::Net::Blocked)
    {
      LOG_INFO ("CALL3.TXT: --test-mode, niente scaricamento dalle fonti (" << (interactive ? "chiesto a mano" : "automatico")
                << "; prove senza internet)");
      return;
    }
  if (!m_nbmCall3)
    {
      QDir data {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
      m_nbmCall3 = new nbm::Call3Updater {&m_network_manager, data.absoluteFilePath ("CALL3.TXT"), this};
      m_nbmCall3->setInstalledPath (m_config.data_dir ().absoluteFilePath ("CALL3.TXT"));   // IC8TEM-Claude (8/12)
      connect (m_nbmCall3, &nbm::Call3Updater::finished, this, [this] (bool ok, QString const& summary) {
          if (ok) m_settings->setValue ("NBM/Call3Last", QDateTime::currentDateTimeUtc ());
          if (ok) m_settings->setValue ("NBM/Call3FixedRev", nbm::Call3Updater::fixedRevision ());
          if (ok && m_nbmG7) m_nbmG7->reloadIndex ();
          m_config.read_CALL3_version ();
          showStatusMessage ((ok ? tr ("CALL3.TXT updated: ") : tr ("CALL3.TXT not updated: ")) + summary);
          if (m_nbmCall3Interactive)
            {
              if (ok) MessageBox::information_message (this, tr ("CALL3.TXT updated"), summary);
              else MessageBox::warning_message (this, tr ("CALL3.TXT not updated"), summary);
            }
        });
    }
  if (m_nbmCall3->busy ()) return;
  if (m_nbmG7 && m_nbmG7->writing ())     // G7VRD sta scrivendo CALL3.TXT: si riprova fra poco
    {
      QTimer::singleShot (30000, this, [this, interactive] { nbmUpdateCall3 (interactive); });
      return;
    }
  m_nbmCall3Interactive = interactive;
  showStatusMessage (tr ("Updating CALL3.TXT..."));
  m_nbmCall3->start ();
}

void MainWindow::nbmDailyUpdates ()
{
  nbmDxcalAuto ();   // voce 235: elenco DXpedition del giorno (e DXCAL scaricato, se l'opzione e' accesa)
  // nelle prove automatiche niente rete. IC8TEM-Claude (18/12, voce 492 secondo punto, IC8TEM: «Sì, niente download in
  // prova»): prima si saltava senza dirlo, ora una riga nel registro
  if (nbm::testnet::call3Update (QStandardPaths::isTestModeEnabled ()) == nbm::testnet::Net::Blocked)
    {
      LOG_INFO ("CALL3.TXT: --test-mode, niente aggiornamento quotidiano dalle fonti (prove senza internet)");
      return;
    }
  // IC8TEM-Claude (8/12, IC8TEM: «procedi all'aggiornamento»): CALL3.TXT nuovo installato col programma ->
  // CALL3.TXT si riscrive una volta, anche con l'aggiornamento automatico spento
  bool const newFixed = m_settings->value ("NBM/Call3FixedRev").toString () != nbm::Call3Updater::fixedRevision ();
  if (newFixed && (!m_nbmCall3Auto || !m_nbmCall3Auto->isChecked ())) {nbmUpdateCall3 (false); return;}
  if (!m_nbmCall3Auto || !m_nbmCall3Auto->isChecked ()) return;
  m_config.refresh_lotw_if_stale (24);
  auto const last = m_settings->value ("NBM/Call3Last").toDateTime ();
  if (newFixed || !last.isValid () || last.secsTo (QDateTime::currentDateTimeUtc ()) > 24 * 3600) nbmUpdateCall3 (false);
}

// NBMODES-IC8TEM: adattamento del decoder alla potenza del PC

bool MainWindow::nbmAdaptActive () const
{
  return m_nbmAdaptLoad && m_nbmAdaptLoad->isChecked () && !m_diskData;
}

bool MainWindow::nbmUsesFt8Mtd () const
{
  return "FT8" == m_mode && m_multithreadFT8;
}

void MainWindow::nbmObserveDecodeTime (QString const& mode, qint64 elapsedMs, double trPeriod)
{
  if (!m_nbmAdaptLoad || !m_nbmAdaptLoad->isChecked ()) return;
  if (mode != m_mode || !nbm::adapt_mode (mode)) return;   // voce 191: anche Q65
  // IC8TEM-Claude (12/12, revisione IU1DOF): decodifica partita prima dell'azzeramento all'accensione del motore
  // sensibile: girava col livello vecchio e senza motore, non dice niente sul livello 0
  if (m_nbmLoadResetAtMs && QDateTime::currentMSecsSinceEpoch () - elapsedMs < m_nbmLoadResetAtMs) return;
  m_nbmLoadResetAtMs = 0;
  bool const mtd = nbmUsesFt8Mtd ();
  // IC8TEM-Claude (5/12, D11): gradini dei candidati solo con la riduzione Automatica
  int const thinSteps = nbm::ft8_thin_steps (m_settings->value ("NBM/CandThin", 0).toInt ());
  bool const q65 = "Q65" == mode;
  // IC8TEM-Claude (11/12, voce 191, revisione): Q65 con tempo per rispondere puntuale e niente riduzioni in EME
  int const maxLevel = mtd ? nbm::ft8_max_level (m_nFT8Cycles, m_ft8Sensitivity, thinSteps)
                     : q65 ? nbm::q65_max_level (m_ndepth & 7, nbmQ65Eme ())
                           : nbm::depth_max_level (m_ndepth & 7);
  auto const budget = q65 ? nbm::q65_budget_ms (trPeriod) : nbm::decode_budget_ms (trPeriod);
  int const before = m_nbmLoad.level ();
  if (!m_nbmLoad.observe (elapsedMs, budget, maxLevel, mtd ? thinSteps : 0)) return;
  int const level = m_nbmLoad.level ();
  QString what;
  if (mtd)
    {
      auto const w = nbm::ft8_work_at (m_nFT8Cycles, m_ft8Sensitivity, level, thinSteps);
      what = tr ("cycles %1, sensitivity %2").arg (w.cycles).arg (w.sensitivity);
      if (w.candthin < 100) what += tr (", candidates %1%").arg (w.candthin);
    }
  else
    {
      static char const * const names[] = {"", "Quick", "Medium", "Deep"};
      what = tr ("depth %1").arg (names[nbm::depth_at (m_ndepth & 7, level)]);
    }
  auto const secs = QLocale {}.toString (elapsedMs / 1000., 'f', 1);
  QString msg;
  if (level == 0) msg = tr ("Decoder back to your settings (last decode %1 s)").arg (secs);
  else if (level > before) msg = tr ("PC at its limit (decode %1 s of %2 s available): decoder reduced to %3")
                                   .arg (secs, QLocale {}.toString (budget / 1000., 'f', 1), what);
  else msg = tr ("Headroom available (decode %1 s): decoder raised to %2").arg (secs, what);
  // IC8TEM-Claude (12/12, registro di IU1DOF: il menu restava spuntato e il motore non girava mai): dal livello 1 in su
  // l'adattamento sospende il motore sensibile (nbmSensOn); lo si dice nello stesso messaggio
  if (before == 0 && level > 0 && nbmSensWanted ()) msg += tr (" · sensitive engine paused");
  // IC8TEM-Claude (11/12, voce 191): in Q65 il regolatore toglie solo profondita'; se il PC resta al limite conviene
  // che l'operatore guardi F Tol e Max Drift, che costano di piu' e che il regolatore non tocca mai
  if (q65 && level > before)
    {
      int const hints = nbm::q65_hints (ui->sbFtol->value (), ui->sbMaxDrift->value ());
      if (hints & nbm::Q65HintFtol) msg += tr (" · F Tol %1 Hz: 100 Hz decodes faster").arg (ui->sbFtol->value ());
      if (hints & nbm::Q65HintDrift) msg += tr (" · Max Drift %1: use 0 unless the signal drifts (aircraft scatter)").arg (ui->sbMaxDrift->value ());
    }
  qInfo () << "NBM decode load level" << before << "->" << level << "elapsedMs:" << elapsedMs << "budgetMs:" << budget;
  showStatusMessage (msg);
}

// NBMODES-IC8TEM: GPU per waterfall e spettro, e riduzioni automatiche con poca RAM libera

void MainWindow::nbmApplyGpuWaterfall ()
{
  if (!m_wideGraph) return;
  QString why;
  bool const wanted = nbm::gpuWaterfallWanted (m_settings, &why)
    && (!QStandardPaths::isTestModeEnabled () || qEnvironmentVariableIsSet ("NBM_TEST_GPU"));
  bool const want = wanted && m_nbmLowRam < 1 && !m_nbmGpuLeakSeen;
  // memoria impegnata letta prima di spegnere la GPU: distruggere la vista OpenGL la libera (prova al rilascio)
  double const commitBefore = m_nbmGpuLeak.running () && !want ? nbm::ownCommitMB () : -1.;
  m_wideGraph->setGpuRendering (want);
  // IC8TEM-Claude (17/12, voce 481, IC8TEM: «abbiamo troppa ram consumata»): con la cascata su GPU si sorveglia la
  // memoria impegnata (NbmGpuLeakGuard.hpp); la guardia riparte da capo a ogni accensione della GPU. Se la GPU la
  // spegne il cane da guardia della RAM, la guardia guarda se la memoria scende (prova al rilascio)
  if (want) {if (!m_nbmGpuLeak.running ()) m_nbmGpuLeak.start (nbm::monoMs ());}
  else if (wanted && m_nbmLowRam >= 1 && !m_nbmGpuLeakSeen)
    {if (m_nbmGpuLeak.running ()) m_nbmGpuLeak.pause (nbm::monoMs (), commitBefore);}
  else m_nbmGpuLeak.stop ();
  if (wanted && m_nbmGpuLeakSeen) why = tr ("drawn by the CPU: with the GPU the memory kept growing (until the program is closed)");
  qInfo () << "NBM waterfall:" << why << "->" << (want ? "GPU" : "CPU");
}

void MainWindow::nbmRamWatchdog ()
{
  // IC8TEM-Claude (17/12, voce 481, IC8TEM: «abbiamo troppa ram consumata»): nel registro di IK0LYL la cascata su GPU
  // faceva crescere la memoria di ~35 MB a periodo fino a 5,8 GB impegnati; qui sotto (RAM libera < 500 MB) la si
  // fermava solo per 60 s e poi si tornava alla GPU. Se la guardia vede la crescita (o il calo dopo lo spegnimento), la
  // cascata va alla CPU fino alla chiusura del programma e, in «Auto», per 7 giorni con la stessa scheda
  // (NBM/GpuLeakCard = «scheda|data», letto da gpuWaterfallWanted; «Sempre con la GPU» dal menu lo toglie)

  // solo per le prove (--test-mode con NBM_TEST_GPU e NBM_TEST_GPU_LEAK=<MB ogni 10 s>): la perdita del driver di
  // IK0LYL simulata con memoria impegnata e scritta finche' la cascata e' su GPU; la si libera quando torna alla CPU
  static std::vector<std::unique_ptr<char[]>> testLeak;
  if (QStandardPaths::isTestModeEnabled () && qEnvironmentVariableIsSet ("NBM_TEST_GPU_LEAK"))
    {
      if (m_nbmGpuLeak.running ())
        {
          auto const mb = qBound (1, qEnvironmentVariableIntValue ("NBM_TEST_GPU_LEAK"), 200);
          testLeak.emplace_back (new char[size_t (mb) << 20]);
          std::memset (testLeak.back ().get (), 1, size_t (mb) << 20);
        }
      else testLeak.clear ();
    }
  if (m_nbmGpuLeak.watching () && m_nbmGpuLeak.sample (nbm::monoMs (), nbm::ownCommitMB ()))
    {
      m_nbmGpuLeakSeen = true;
      auto const card = nbm::gpuName ();
      bool const autoSet = nbm::gpuWaterfallSetting (m_settings) == nbm::GpuWaterfall::Auto;
      if (autoSet && !card.isEmpty ())
        m_settings->setValue ("NBM/GpuLeakCard", card + '|' + QDate::currentDate ().toString (Qt::ISODate));
      auto const mb = qRound (m_nbmGpuLeak.grownMB ());
      LOG_WARN (QString {"NBM waterfall: %1 con la cascata su GPU (%2): cascata alla CPU fino alla chiusura%3"}
                .arg (m_nbmGpuLeak.byRelease ()
                      ? QString {"memoria impegnata scesa di %1 MB allo spegnimento per poca RAM"}.arg (mb)
                      : QString {"memoria impegnata cresciuta di %1 MB in meno di 10 minuti"}.arg (mb))
                .arg (card)
                .arg (autoSet ? QString {" e, in Auto, per 7 giorni"} : QString {}));
      nbmApplyGpuWaterfall ();
      showStatusMessage (tr ("With the GPU the waterfall kept taking memory (%1 MB more): now drawn by the CPU").arg (mb));
    }
  auto const free = nbm::availableRamMB ();
  if (free < 0) return;
  auto const now = QDateTime::currentMSecsSinceEpoch ();
  int const before = m_nbmLowRam;
  if (free < 500 && m_nbmLowRam < 3) ++m_nbmLowRam;
  else if (free > 800 && m_nbmLowRam > 0 && now - m_nbmLowRamChanged > 60000) --m_nbmLowRam;
  if (m_nbmLowRam == before) return;
  m_nbmLowRamChanged = now;
  nbmApplyGpuWaterfall ();
  if (m_nbmG7) m_nbmG7->setEnabled (m_nbmLowRam < 3 && m_settings->value ("NBM/G7VRD", true).toBool ()
                                   && !QStandardPaths::isTestModeEnabled ());
  static char const * const steps[] = {
    QT_TR_NOOP ("enough memory again: everything as before"),
    QT_TR_NOOP ("waterfall drawn by the CPU"),
    QT_TR_NOOP ("waterfall by the CPU and single-thread FT8 decoder"),
    QT_TR_NOOP ("waterfall by the CPU, single-thread FT8 decoder, G7VRD paused")};
  showStatusMessage (tr ("Free RAM %1 MB: %2").arg (free).arg (tr (steps[m_nbmLowRam])));
}
