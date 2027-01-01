// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (G3): display meteor scatter stile MSHV, dal bozzetto PingMS approvato.
// In alto l'ingrandimento della zona cliccata, al centro il periodo intero (waterfall e curva di
// potenza, linee rosse = decodifiche), in basso le decodifiche dei ping con la durata del ping.
// Clic sinistro = finestra stretta, clic destro = finestra doppia: la zona viene decodificata.
#ifndef NBM_PING_DISPLAY_HPP
#define NBM_PING_DISPLAY_HPP

#include "NbmPingDisplayKeys.hpp"   // IC8TEM-Claude (18/12, voce 491)
#include <QSpinBox>
#include <QPushButton>
#include <QLabel>
#include <functional>
#include <QCheckBox>
#include <QByteArray>
#include <QElapsedTimer>
#include <QImage>
#include <QLabel>
#include <QList>
#include <QPointer>
#include <QPushButton>
#include <QSpinBox>
#include <QVector>
#include <QSize>
#include <QWidget>
#include "widgets/NbmPingSize.hpp"   // IC8TEM-Claude (17/12, voce 464)
#include "widgets/NbmPingStats.hpp"   // IC8TEM-Claude (6/12, voce 9d)
#include "lib/nbm_pingcolumn.hpp"   // voce 160: PingColumn

class QLabel;
class QMenu;
class QTimer;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QCheckBox;
class QSpinBox;
class QSlider;
class QVBoxLayout;
class QHBoxLayout;

namespace nbm
{
  struct PingDecode
  {
    int number {0};
    QString utc;
    double t {0.0};       // secondi dall'inizio del periodo
    int snr {0};
    int df {0};
    int durationMs {0};
    QString message;
    bool picked {false};  // trovata con il clic
    bool realTime {false};  // IC8TEM-Claude (17/12, voce 473): riga di mskrtd in tempo reale (fastSink)
    bool mobile {false};    // IC8TEM-Claude (29/12, voce 828): riga in piu' della fase mobile: non ferma le altre letture del ping
  };

  struct PingPeriod
  {
    QVector<short> samples;      // 12000 Hz
    QImage waterfall;            // una colonna ogni 10 ms, 0-6000 Hz (kBinsAll righe; se ne mostra Inizio..Inizio+Banda)
    QVector<float> rel;          // voce 67: dB sopra il rumore, columns x kBinsAll (per ridisegnare con Tono/Contrasto)
    QVector<float> power;        // dB per colonna
    int columns {0};
    QString utc;
    double trPeriod {30.0};
    QList<PingDecode> decodes;
    // IC8TEM-Claude (11/12, voce 11): z = logit di serie della seconda rete, picked = zona fatta decodificare
    struct Auto {double t0, t1; int cls; float p; double z {0}; bool picked {false};};
    QList<Auto> autoZones;       // N1: zone riconosciute dalla rete
    float noiseDb {0.f};
    // IC8TEM-Claude (6/12, voce 9d): tutti i ping del periodo sopra il rumore (anche non decodificati),
    // ricalcolati al piu' una volta al secondo mentre il periodo cresce
    QVector<PingSeg> segs;
    int segColumns {-1};
    // IC8TEM-Claude (10/12, voce 160): colonne di pingSegments gia' calcolate (24 byte l'una, 72 KB a 30 s), allungate
    // man mano che arrivano i campioni: la ricerca dei ping non rifa' piu' la FFT di tutto il periodo a ogni chiamata
    QVector<PingColumn> pingCols;
    void clear ();
  };

  class PingPanel;

  class PingDisplay final : public QWidget
  {
    Q_OBJECT
  public:
    // IC8TEM-Claude (18/12, voce 491): il display del secondo canale SDR salva le sue scelte in NBM/PingDisplay2
    using Channel = pingkeys::Channel;
    explicit PingDisplay (QWidget * parent = nullptr, Channel channel = Channel::First);
    Channel channel () const {return channel_;}
    // IC8TEM-Claude (17/12, voce 464, IC8TEM: «rimpicciolire questa schermata almeno del 33% mantenendo inalterata la
    // grandezza delle scritte»): misura di partenza della finestra a parte (820x570, era 1240x880), per chi non ha una
    // misura salvata in NBM/PingDisplayGeometry
    static QSize defaultWindowSize () {return {pingsize::kDefaultWidth, pingsize::kDefaultHeight};}
    // IC8TEM-Claude (11/12, voce 11): la zona chiesta da runAuto non e' stata decodificata (non conta per la N1)
    void pickRefused (double t0, double t1);
    // dal fastSink: campioni del periodo in corso fino a k
    void feed (short const * d2, int k, QString const& utc, double trPeriod);
    // IC8TEM-Claude (9/12, voce 10): fine del file aperto con File › Apri: il periodo va subito a MSHV (periodCompleted)
    // senza aspettare il periodo dopo, che da un file non arriva; il display resta com'e'
    void finishPeriod ();
    // riga di mskrtd "(i6,i4,f5.1,i5,a4,a37)"
    void addDecodeLine (QString const& line, bool picked = false, bool realTime = false, bool mobile = false);   // realTime: voce 473; mobile: voce 828
    void addDecode (PingDecode d);
    // IC8TEM-Claude (16/12, voce 447 A3): libera i due periodi (display del secondo canale chiuso). Mai sul display
    // principale: i suoi campioni vanno a MSHV con periodCompleted anche quando non si vede
    void releasePeriods ();
    // IC8TEM-Claude (11/12, voce 210): il periodo e' ancora nel display (corrente o precedente)
    bool holdsPeriod (QString const& utc) const {return current_.utc == utc || previous_.utc == utc;}
    // IC8TEM-Claude (30/12, voce 908, IC8TEM): gli ultimi 20 ping non letti, col loro audio, da rileggere con un clic (menu
    // «Non letti»). Solo il display principale. L'audio e' quello del periodo, condiviso fra i ping dello stesso periodo
    struct LostPing
    {
      PingSeg seg;
      QString utc, mode;
      double trPeriod {30.0};
      QVector<short> samples;
      bool tried {false};     // riletto dall'operatore
      QString read;           // cosa e' uscito
    };
    static int constexpr kLostMax {20};
    QList<LostPing> const& lostPings () const {return lost_;}   // il piu' recente per primo
    void rereadLost (int index);
    // riga di un periodo gia' uscito dal display, uscita da una rilettura: va accanto al suo ping e non nell'elenco del
    // periodo in corso. false = non e' di una rilettura
    bool takeLost (QString const& utc, double t, QString const& message);
    QString msMode () const {return msMode_;}   // MSK144 o un modo di MSHV
    // IC8TEM-Claude (11/12, voce 160): il decoder MSK144 di WSJT-X (mskrtd) gira anche nel modo MS scelto? MSK144 e
    // MSKMS si'; JT6M mai; FSK441/FSK315, JTMS e ISCAT solo con la casella «Anche MSK144» (salvata per modo, di serie no)
    bool msk144Also () const;
    Q_SIGNAL void msModeChanged (QString const& mode);
    // IC8TEM-Claude (10/12, voce 110): FSK441/FSK315, soglia dei ping (dB, come «S dB» di MSHV) e testo parziale dei ping
    // corti. I comandi stanno nella riga del modo e si vedono solo nei modi FSK
    void setFskRx (int thresholdDb, bool partial);
    Q_SIGNAL void fskRxChanged (int thresholdDb, bool partial);
    // IC8TEM-Claude (11/12, voce 210): secondo motore FSK441 «N» (solo FSK441), spento di serie
    void setFskEngineN (bool on);
    void applyFskEngineN (bool on);   // voce 210: come un clic (emette fskEngineNChanged se cambia)
    void setFskNoClicks (bool on);
    void applyFskNoClicks (bool on);   // voce 410: come un clic (emette fskNoClicksChanged se cambia)
    void setCleaningShown (bool on);   // voce 410: nella vista MSHV ZAP e NB2 stanno nel blocco di ascolto
    Q_SIGNAL void fskEngineNChanged (bool on);
    // IC8TEM-Claude (11/12, voce 178, proposta 8): pulsante «Sked» (1st/2nd fisso, fine dopo N minuti) e minuti che restano
    void setSked (bool on, int minutes, int minutesLeft);
    Q_SIGNAL void skedChanged (bool on, int minutes);
    Q_SIGNAL void fskNoClicksChanged (bool on);   // voce 210: scarto degli impulsi
    // IC8TEM-Claude (11/12, voce 220): «S Limit» di MSHV per JTMS, ISCAT e JT6M (nella riga del modo, salvato per modo in
    // NBM/MsSLimit/<modo>); la finestra principale lo passa al motore di MSHV
    Q_SIGNAL void sLimitChanged (QString const& mode, int db);
    // IC8TEM-Claude (11/12, voce MSHV 234): frequenze Rx e Tx (Hz audio) per le righe sul display; -1 = non mostrare
    void setRxTxHz (int rxHz, int txHz);
    void setMode (QString const& mode);
    void setCleaning (bool zap, bool nb);
    void setAuto (bool on);
    bool autoOn () const;
    Q_SIGNAL void cleaningChanged (bool zap, bool nb);
    Q_SIGNAL void autoChanged (bool on);
    PingPeriod const& shown () const;
    PingPeriod const& pickSource () const {return autoPeriod_ ? *autoPeriod_ : shown ();}
    bool livePicking () const {return livePicking_;}   // IC8TEM-Claude (7/12): decodifica automatica del ping appena finito
    // IC8TEM-Claude (9/12, voce 97): pick emesso da un clic dell'operatore (spettrogramma, periodo precedente, elenco),
    // non dalla decodifica automatica: decodifica anche un periodo escluso dalla ricezione
    bool manualPicking () const {return manualPick_;}
    // voce 97: periodo (hhmmss) escluso dalla ricezione: il display lo vela di grigio con «RX escluso»
    std::function<bool (QString const& utc)> rxExcluded;
    static constexpr int kHop = 120;      // 10 ms
    static constexpr int kFft = 512;
    static constexpr int kBins = 128;     // 0-3000 Hz
    static constexpr int kBinsAll = 256;  // voce 67: 0-6000 Hz (Inizio e Banda come MSHV)
    // IC8TEM-Claude (8/12, voce 67, disposizione MSHV): display dentro la finestra principale. Spariscono la riga
    // dei modi e il titolo; a destra Tono/Contrasto, 2D/1D, D1/D2; sotto Velocita', Inizio, Banda, Salva 1/2, livello
    // della riga bianca, ZAP e NB2; poi la riga del modo con Decodifica tutto, Tempo reale, TX e livello audio
    void setEmbedded (bool on);
    bool embedded () const {return embedded_;}
    // IC8TEM-Claude (29/12, voce 815): i comandi del modo nella riga «TX:», per copiarli nelle viste dove il display non sta
    // nella finestra. Valgono adesso se il modo non li nasconde (updateFskBox, updateMskAlso), anche col display chiuso
    static int constexpr modeCommandCount {10};
    QWidget * modeCommand (int i) const
    {
      QWidget * const all[] {fskThreshold_, fskPartial_, fskEngineN_, skedBtn_, skedMin_, fskNoClicks_, sLimitSpin_, mskAlso_, decodeAll_, live_};
      return i >= 0 && i < modeCommandCount ? all[i] : nullptr;
    }
    QString modeCommandLabel (int i) const {return i == 0 ? tr ("Threshold") : i == 6 && sLimitLab_ ? sLimitLab_->text () : QString {};}
    bool modeCommandApplies (int i) const
    {
      auto * w = modeCommand (i);
      for (auto * p = w; p && p != status_; p = p->parentWidget ())
        if (p->testAttribute (Qt::WA_WState_ExplicitShowHide) && p->isHidden ()) return false;
      return w;
    }
    // IC8TEM-Claude (9/12, voce 95): altezza di ciascuno dei due pannelli dentro la finestra (2D; 1D = il doppio).
    // La sceglie la finestra principale dalla sua altezza (nbm::mshvMsPanelHeight)
    void setEmbeddedPanelHeight (int h);
    // IC8TEM-Claude (16/12, voce 406): il pannello piu' basso possibile dentro la finestra, e l'altezza che il display
    // chiede con quel pannello (la colonna Tono/Contrasto a destra ha una sua altezza minima). Non cambia niente
    static constexpr int minEmbeddedPanelHeight = 60;
    int embeddedHeightFor (int panelH) const;
    void setStatusInfo (QString const& txMessage, QString const& levelHtml, QString const& levelTip);
    // file WAV per Salva 1 (periodo corrente) e Salva 2 (precedente): percorso completo, vuoto = niente
    std::function<QString (PingPeriod const&)> savePath;
    std::function<QString ()> myCall;   // voce 442: i ping indirizzati a me in rosso
    // IC8TEM-Claude (17/12, voce 464): la finestra a parte chiama questa con saveGeometry () dopo che l'operatore l'ha spostata
    // o ridimensionata e alla chiusura; la finestra principale la scrive in NBM/PingDisplayGeometry. Vuota = non si salva
    // (secondo canale: lo salva la finestra principale a modo suo)
    std::function<void (QByteArray const&)> persistGeometry;
    void flushGeometry ();   // salva subito se l'operatore ha cambiato misura o posizione (uscita dal programma)
    Q_SIGNAL void saved (QString const& path, bool ok);
    Q_SIGNAL void liveChanged (bool on);

    Q_SIGNAL void pick (double t0, double t1, bool wide);
    Q_SIGNAL void mainWindowRequested ();
    // voce 903: periodo uscito dal display, coi ping che nessuno ha letto
    Q_SIGNAL void unreadPings (QVector<nbm::PingSeg> const& segs, QVector<short> const& samples, QString const& utc, double trPeriod);
    Q_SIGNAL void periodCompleted (nbm::PingPeriod const& period);

  protected:
    bool eventFilter (QObject * o, QEvent * e) override;   // la riga del modo si accorcia prima di tagliare (fitStatus)
    void resizeEvent (QResizeEvent * e) override;   // voce 464: altezza minima della finestra a parte secondo la larghezza
    bool event (QEvent * e) override;
    void moveEvent (QMoveEvent * e) override;
    void showEvent (QShowEvent * e) override;
    void closeEvent (QCloseEvent * e) override;

  private:
    void followLayoutMinimum ();   // voce 464
    void userMovedOrResized (bool spontaneous);
    QTimer * geomTimer_ {nullptr};
    QElapsedTimer shownAt_;
    bool geometryTouched_ {false};
    void compute (PingPeriod & p, int upTo);
    void select (double t0, double t1, bool wide);
    void refreshList ();
    int pingDurationMs (PingPeriod const& p, double t) const;
    PingPeriod current_;
    PingPeriod previous_;
    bool showPrevious_ {false};
    int lastK_ {0};
    bool completedSent_ {false};   // periodCompleted gia' mandato per current_ (finishPeriod)
    double selT0_ {-1}, selT1_ {-1};
    bool selWide_ {false};
    PingPanel * zoom_;
    // IC8TEM-Claude (8/12, IC8TEM: «mi serve il comando di controllo del livello, che deve essere solo riferito alla visione
    // della riga bianca, che si deve poter alzare o abbassare»): dB di cui si alza (+) o abbassa (-) la curva di potenza
    // bianca; cambia solo il disegno, non la decodifica (NBM/PingDisplay/CurveLevelDb)
    double curveLevelDb_ {0.0};
    PingPanel * full_;
    PingPanel * prev_;   // IC8TEM-Claude (7/12): spettrogramma del periodo precedente, sempre visibile
    QLabel * prevTitle_;
    double prevSelT0_ {-1}, prevSelT1_ {-1};
    bool prevSelWide_ {false};
    void selectPrevious (double t0, double t1, bool wide);
    QLabel * fullTitle_;
    QLabel * zoomTitle_;
    QListWidget * list_;
    QLabel * stats_;
    // IC8TEM-Claude (6/12, voce 9d): statistica della sessione (periodi gia' chiusi) e ping del periodo
    PingSessionStats session_;
    void updateSegs (PingPeriod & p) const;
    void accountPeriod (PingPeriod & p);
    void listPick (QListWidgetItem * it, bool wide, bool force);
    QString listSig_;
    void refreshStats ();
    QPushButton * periodBtn_;
    QCheckBox * zap_;
    QCheckBox * nb_;
    QCheckBox * auto_;
    QString msMode_ {"MSK144"};
    Channel channel_ {Channel::First};   // voce 491: gruppo delle chiavi salvate (primo o secondo canale)
    QString pkey (QString const& name) const {return pingkeys::key (channel_, name);}
    void runAuto (PingPeriod & p);
    // IC8TEM-Claude (7/12, IC8TEM: «i ping che rilevi … li voglio vedere subito»): ping del periodo in corso
    // decodificati appena finiti (finestra stretta), poi con la finestra doppia appena c'e' l'audio, senza clic
    struct LiveTry {double t0; int stage;};
    QList<LiveTry> liveTried_;
    int liveCols_ {0};
    bool livePicking_ {false};
    bool manualPick_ {false};
    void runLive ();
    PingPeriod const * autoPeriod_ {nullptr};
    // ---- voce 908
    QList<LostPing> lost_;
    QPushButton * lostHead_ {nullptr};   // nella finestra a parte
    QPushButton * lostRow_ {nullptr};    // nella riga sotto il display, dentro la finestra principale
    void refreshLost ();
    void fillLostMenu (QMenu * menu);
    // ---- voce 67 (disposizione MSHV)
    bool embedded_ {false};
    int embeddedPanelH_ {112};
    QWidget * display_ {nullptr};   // voce 406: colonna dei periodi e colonna di destra
    QWidget * panelsW_ {nullptr};
    QVBoxLayout * v_ {nullptr};
    QWidget * head_ {nullptr};
    QWidget * levelW_ {nullptr};
    // IC8TEM-Claude (12/12, vista MSHV a 1024x768): pezzi del livello della riga bianca che nella riga sotto il display
    // si stringono (setLevelCompact)
    QLabel * levelLabel_ {nullptr};
    QSlider * levelSlider_ {nullptr};
    QLabel * levelVal_ {nullptr};
    QPushButton * levelZero_ {nullptr};
    bool levelCompact_ {false};
    void setLevelCompact (bool on);
    void showLevel (int db);
    QWidget * side_ {nullptr};
    QWidget * controls_ {nullptr};
    QHBoxLayout * controlsL_ {nullptr};
    QWidget * status_ {nullptr};
    QWidget * fullRow_ {nullptr};
    QWidget * prevRow_ {nullptr};
    QPushButton * b2D_ {nullptr};
    QPushButton * b1D_ {nullptr};
    QPushButton * bD1_ {nullptr};
    QPushButton * bD2_ {nullptr};
    QPushButton * save1_ {nullptr};
    QPushButton * save2_ {nullptr};
    QPushButton * decodeAll_ {nullptr};
    QPushButton * live_ {nullptr};
    QLabel * modeLab_ {nullptr};
    QWidget * fskBox_ {nullptr};   // voce 110: soglia e parziali (solo FSK441/FSK315)
    QCheckBox * mskAlso_ {nullptr};   // voce 160: «Anche MSK144» (FSK441/FSK315, JTMS, ISCAT)
    void updateMskAlso ();
    QSpinBox * fskThreshold_ {nullptr};
    QPushButton * fskPartial_ {nullptr};
    QCheckBox * fskEngineN_ {nullptr};   // voce 210: motore N
    QPushButton * fskNoClicks_ {nullptr};  // voce 210: scarto degli impulsi corti a larga banda
    QPushButton * skedBtn_ {nullptr};   // voce 178
    QSpinBox * skedMin_ {nullptr};
    void updateFskBox ();
    QWidget * sLimitBox_ {nullptr};   // voce 220
    QLabel * sLimitLab_ {nullptr};
    QSpinBox * sLimitSpin_ {nullptr};
    int palette_ {0};                 // voce MSHV 234: 0 blu (di serie), 1 grigi, 2 classica
    bool rxTxLines_ {true};           // voce MSHV 234: righe della frequenza Rx (verde) e Tx (rossa)
    int rxHz_ {-1}, txHz_ {-1};
    QLabel * txLab_ {nullptr};
    QLabel * levelLab_ {nullptr};
    // IC8TEM-Claude (1/1, foto della 1.19: FSK441 nella vista MSHV a 1366 e 1024): quanto e' accorciata la riga del modo, 0-4
    QLabel * fskThresholdLab_ {nullptr};
    int statusLevel_ {0};
    int txFullW_ {0};
    int statusSaved (int level) const;
    void setStatusLevel (int level);
    void fitStatus ();
    // lo stesso per la riga sotto il display (Velocita', livello della riga bianca...), 0-2
    QLabel * speedLab_ {nullptr};
    int controlsLevel_ {0};
    int controlsSaved (int level) const;
    void setControlsLevel (int level);
    void fitControls ();
    int tone_ {50};
    int contrast_ {50};
    int startHz_ {0};
    int bandHz_ {3000};
    int speed_ {9};
    int feedN_ {0};
    bool liveOn_ {true};
    void rebuildImage (PingPeriod & p) const;
    void applyPanels ();
    void savePeriod (PingPeriod const& p, QPushButton * button);
    // IC8TEM-Claude (10/12, voce 160): durante il periodo si ridisegna solo la striscia delle colonne nuove del pannello
    // del periodo corrente. Stato all'ultimo update () chiesto: colonne, rumore (scala della curva), velo «RX escluso»
    void updateCurrentPanel ();
    int stripCols_ {-1};
    float stripNoise_ {0.f};
    bool stripExcluded_ {false};
    QString stripUtc_;
    friend class PingPanel;
  };
}

#endif
