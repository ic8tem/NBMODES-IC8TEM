// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (T2): ascolto FT8/FT4 a banda larga in HF dall'SDR, per scoprire dove lavorano
// le spedizioni (anche in F/H fuori dalle frequenze standard). Ogni frequenza dell'elenco e' un
// canale I/Q a 12 kHz; a fine periodo i canali vanno in fila al decoder FT8 di MSHV (uno solo,
// per non moltiplicare la RAM). Le stazioni nuove (DXCC) e chi chiama CQ con prefisso raro sono
// in evidenza; doppio clic = porta la radio su quella frequenza.
// IC8TEM-Claude (5/12, T3 multimodo): ogni canale puo' avere piu' modi (FT8+FT4, anche FT2); ogni coppia
// canale/modo ha la sua corsia con il suo periodo, i periodi finiti vanno nella stessa coda e il motore
// cambia modo in MSHV a ogni periodo. Costo = somma dei canali per modo (misura T3 in REQUISITI).
#ifndef NBM_WIDE_WATCH_HPP
#define NBM_WIDE_WATCH_HPP

#include <QHash>
#include <QPointer>
#include <QQueue>
#include <QStringList>
#include <QVector>
#include <QWidget>
#include <functional>
#include "widgets/NbmWideModes.hpp"   // IC8TEM-Claude (7/12): wide::DupFilter
#include "widgets/NbmWideUse.hpp"     // voce 829: linguette
#include "widgets/NbmDxAlertLogic.hpp"  // IC8TEM-Claude (16/12, voce 62 / T3): scheda Segnalazioni DX

class QTableWidget;
class QLineEdit;
class QLabel;
class QComboBox;
class QCheckBox;
class QSpinBox;
class QPoint;
class QTabWidget;
class QTimer;

namespace nbm
{
  class MshvEngine;
  class WideTabs;

  class WideWatch final : public QWidget
  {
    Q_OBJECT
  public:
    explicit WideWatch (QWidget * parent = nullptr);
    ~WideWatch () override;
    static QList<double> defaultDialsMHz ();             // frequenze FT8 standard e F/H delle spedizioni
    QList<double> dialsHz () const {return dials_;}
    void setDialsHz (QList<double> const&);
    // IC8TEM-Claude (29/12, voce 829, IK0NHT: «inserire linguette diverse per vari modi e bande»): canali, modi e transverter sono
    // della linguetta aperta (chiavi NBM/Wide/Hf e NBM/Wide/Vhf); le altre non ascoltano. L'elenco unico di prima lo divide
    // wide::migrate, prima che nasca la finestra
    wide::Use use () const;
    double loHz () const {return loHz_;}
    WideTabs * tabs () const {return uses_;}
    void setClash (QString const& text);     // il ricevitore serve a un altro uso: perche' qui non si riceve
    Q_SIGNAL void openMap65 ();
    // IC8TEM-Claude (10/12, voce 115): canali che l'SDR non riceve (SdrAudioInput::wideBand): riquadro rosso con
    // quali e perche', invece di saltarli in silenzio
    // voce 380: tciCenter = sorgente TCI (il centro e' il DDS della radio): il consiglio dice di spostare il DDS
    void setBandCheck (QList<int> const& outOfBand, double loRfHz, double hiRfHz, int centre = 0, int gen = -1);   // centre: nbm::wide::CentreBy
    int generation () const {return gen_;}   // voce 829: numero dell'elenco, da mandare con lui (wideGen)
    QString bandWarning () const;
    // IC8TEM-Claude (11/12, voce 13): stato del flusso I/Q (SdrAudioInput::streamHealth, codici nbm::tciiq::Cause):
    // riga gialla sotto le frequenze finche' la correzione automatica lavora, rossa se ha finito i tentativi
    void setStreamHealth (int code, int otherRx);
    QString streamHealthText () const;
    QString mode () const {return mode_;}
    // IC8TEM-Claude (5/12, T3 multimodo): modi di ogni canale (stesso ordine di dialsHz), es. {"FT8","FT4"}
    QList<QStringList> channelModes () const {return chanModes_;}
    // (lettura e scrittura dell'elenco, periodi per modo: NbmWideModes.hpp)
    // audio a 12 kHz del canale index (stesso ordine di dialsHz)
    void addSamples (int index, QVector<short> const& samples12k, qint64 utcMs);
    // DXCC e "nuovo" per un nominativo (dal logbook della finestra principale)
    // IC8TEM-Claude (4/12, T2): con la banda (dalla frequenza del segnale) e il modo della finestra:
    // newDxcc = DXCC mai lavorato, newBand = DXCC lavorato ma non su questa banda
    // IC8TEM-Claude (16/12, voce 62 / T3): newMode = DXCC lavorato sulla banda ma non in questo modo; newDxcc e newBand
    // ora contano tutti i modi (prima seguivano «evidenzia per modo»: un DXCC lavorato solo in SSB era «nuovo» in FT8)
    std::function<QString (QString const& call, double rfHz, QString const& mode, QString * band, bool * newDxcc, bool * newBand,
                           bool * newMode)> countryOf;
    // IC8TEM-Claude (4/12, T2): la voce "Spot a DXSummit" c'e' solo se l'operatore l'ha abilitata (NBM/DxSummit/Enabled)
    std::function<bool ()> dxSummitEnabled;
    // IC8TEM-Claude (4/12, T2): casella "Segnala a PSK Reporter" (spenta di serie, la salva la finestra principale)
    void setPskReporting (bool on);
    bool pskReporting () const;
    // IC8TEM-Claude (12/12, voce 392, IC8TEM: «1 2 3» sulle funzioni di JTSkimmer): casella «Avvisi» (DXCC nuovi e
    // Ricercati, accesa di serie; gli avvisi li da' la finestra principale), il mio nominativo e l'elenco dei Ricercati
    // per colorare le righe come Attivita' di banda
    void setAlerts (bool on);
    bool alerts () const;
    std::function<QString ()> myCall;
    std::function<bool (QString const& call, QString const& country, QString const& grid)> wanted;
    // IC8TEM-Claude (16/12, voce 62 / T3): spedizione o stazione rara = elenco DXpedition (a mano + calendario della voce 235),
    // solo se il nominativo non e' gia' a log su quella banda e in quel modo
    std::function<bool (QString const& call, QString const& country, QString const& grid, QString const& band,
                        QString const& mode)> dxpedition;
    // dopo un QSO a log: la scheda Segnalazioni DX ricontrolla i suoi DX (chi non e' piu' nuovo esce)
    void reclassifyDx ();
    Q_SIGNAL void alertsChanged (bool on);
    // IC8TEM-Claude (12/12, voce 393, gruppo 2 di JTSkimmer): uscite verso gli altri programmi (UDP, file ALL_WIDE,
    // server cluster); le fa nbm::WideFeeds della finestra principale, qui solo le caselle
    struct Feeds {bool udp {false}; bool allWide {false}; bool server {false}; bool lan {false}; int port {7300};};
    void setFeeds (Feeds const&);
    Feeds feeds () const;
    Q_SIGNAL void feedsChanged ();
    // ogni riga decodificata, con la dial del canale e la nota separate (per UDP, ALL_WIDE e cluster)
    Q_SIGNAL void decodedRow (QString utc, double dialHz, int audioHz, int db, QString message, QString mode);
    // IC8TEM-Claude (4/12, T2): nome, locatore (solo se e' un locatore vero) dal testo del messaggio
    static void callGridOf (QString const& message, QString& call, QString& grid);
    Q_SIGNAL void dialsChanged (QList<double> dialsHz, QString mode);
    // IC8TEM-Claude (16/12, voce 62 / T3): con il modo del segnale (FT8/FT4/FT2), cosi' la radio cambia anche modo
    Q_SIGNAL void tuneRequested (double rfHz, int audioHz, QString call, QString mode);
    // T2: spot a mano, sempre con la finestra di conferma; rfHz = dial + audio (la frequenza vera del segnale)
    Q_SIGNAL void spotRequested (double rfHz, QString call, QString grid, QString mode, int db, bool dxSummit);
    Q_SIGNAL void spotted (QString utc, double rfHz, int db, QString message, QString mode);   // rfHz = dial + audio
    Q_SIGNAL void pskReportingChanged (bool on);

  protected:
    // IC8TEM-Claude (16/12, voce 62 / T3, revisione): righe scadute mentre la finestra era nascosta, ridisegno alla riapertura
    void showEvent (QShowEvent *) override;

  private:
    void decodeNext ();
    void onDecoded (QString const& utc, int db, int df, QString const& message);
    // IC8TEM-Claude (4/12, T2): elenco dei DX sentiti (un rigo per nominativo e banda) e menu dello spot
    struct RowInfo {double dialHz {0}; int audio {0}; int db {0}; QString call, grid, mode;};
    wide::DupFilter dups_;   // IC8TEM-Claude (7/12, voce 22): righe doppie fra canali vicini
    bool rowInfo (QTableWidget * t, int r, RowInfo& out) const;
    void contextMenu (QTableWidget * t, QPoint const& p);
    void updateHeard (QString const& call, QString const& grid, QString const& band, QString const& country,
                      bool newDxcc, bool newBand, bool newMode, QString const& utc, double dialHz, int audio, int db, QString const& mode);
    // IC8TEM-Claude (16/12, voce 62 / T3): scheda Segnalazioni DX, ridisegnata al massimo ogni 2 s e solo se si vede
    void scheduleDxRefresh ();
    void refreshDx ();
    void expireDx ();
    // IC8TEM-Claude (4/12, T2): la dial e il modo del canale si fissano quando il periodo entra in coda; un Apply
    // durante la decodifica cambia dials_ e mode_, ma le decodifiche in corso restano del canale e del modo veri
    struct Job {int index; QString utc; QVector<short> samples; float x[4] {1, 0, 0, 0}; double p {0.5}; double dialHz {0}; QString mode;
                qint64 queuedMs {0};   // IC8TEM-Claude (5/12, T3 multimodo): quando e' entrato in coda
                bool n6 {false};};     // IC8TEM-Claude (11/12, voce 11): valutato dalla N6 (non spenta dal tetto di CPU)
    // IC8TEM-Claude (5/12, T3 multimodo): una corsia per canale e modo, ognuna con il suo periodo (15/7,5/3,75 s)
    struct Lane {int ch {0}; QString mode; QVector<short> buf; qint64 period {-1};};
    void setChannels (QList<double> const& dialsHz, QList<QStringList> const& explicitModes);
    void loadUse ();                         // voce 829: i canali della linguetta aperta
    void useChosen ();
    QString modesText () const;              // modi in uso su tutti i canali, es. "FT8+FT4"
    QStringList modesToSave (QList<double> const& dialsHz, QList<QStringList> const& explicitModes) const;
    // N6: rete leggera (un neurone, apprendimento in linea) che guarda lo spettro del canale e da' la precedenza a quelli con segnale
    void n6Features (Job& job) const;
    double n6Score (float const * x) const;
    void n6Learn (Job const& job, int decodes);
    Job cur_;
    int curDecodes_ {0};
    int n6Dropped_ {0};
    int n6Explore_ {0};
    QList<double> dials_;
    QString mode_ {"FT8"};
    // voce 829
    double loHz_ {0};
    int gen_ {0};
    bool stale_ {false};                     // canali nuovi: finche' l'SDR non li conferma l'audio che arriva e' di quelli di prima
    wide::Use shown_ {wide::Use::Hf};
    struct Draft {QString text, mode; double loHz;};
    QHash<int, Draft> drafts_;               // quello scritto in una linguetta e non ancora applicato
    WideTabs * uses_ {nullptr};
    QWidget * freqRow_ {nullptr};
    QWidget * segRow_ {nullptr};
    QWidget * segPart_ {nullptr};
    QComboBox * ft2Box_ {nullptr};
    QList<QStringList> chanModes_;          // IC8TEM-Claude (5/12, T3 multimodo): modi di ogni canale
    QList<QStringList> explicit_;           // modi scritti nell'elenco (vuoti = modo della finestra)
    QVector<Lane> lanes_;
    QQueue<Job> jobs_;
    bool curLost_ {false};   // voce 713: periodo in corso non decodificato da MSHV
    int skipped_ {0};
    int current_ {-1};
    QPointer<MshvEngine> engine_;
    QTableWidget * table_;
    QTableWidget * heard_;
    QTableWidget * dx_ {nullptr};           // voce 62 / T3
    QTabWidget * tabs_ {nullptr};
    QTimer * dxExpire_ {nullptr};
    dx::Board board_;
    bool dxDirty_ {false};
    bool dxRefreshQueued_ {false};
    QCheckBox * psk_;
    QCheckBox * alerts_ {nullptr};          // voce 392
    QCheckBox * feedUdp_ {nullptr};         // voce 393
    QCheckBox * feedAll_ {nullptr};
    QCheckBox * feedServer_ {nullptr};
    QCheckBox * feedLan_ {nullptr};
    QSpinBox * feedPort_ {nullptr};
    QLineEdit * edit_;
    QComboBox * modeBox_;
    QLabel * status_;
    QLabel * bandWarn_;                     // voce 115: canali fuori dalla banda dell'SDR
    QLabel * streamWarn_ {nullptr};         // voce 13: flusso I/Q fermo o in correzione
    int decodes_ {0};
  };
}

#endif
