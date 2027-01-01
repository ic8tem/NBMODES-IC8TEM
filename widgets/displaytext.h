// -*- Mode: C++ -*-
#ifndef DISPLAYTEXT_H
#define DISPLAYTEXT_H

#include <QTextEdit>
#include <QTextBlock>
#include <QTextFormat>
#include <QElapsedTimer>
#include <QFont>
#include <QHash>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QTimer>
#include "DecodeClassification.hpp"

class QAction;
class QLabel;
class QResizeEvent;
class QToolButton;
class Configuration;
class LogBook;
class DecodedText;

// NBMODES-IC8TEM: stile JTDX delle righe senza novita' ("gia' lavorato") e grassetto sulle novita'
namespace nbm
{
  struct WorkedStyle
  {
    bool background {true};          // sfondo colorato (verde JTDX)
    QColor color {0x00, 0xff, 0x00}; // #00ff00 chiaro, #1a441a nei temi scuri (voce 850)
    bool strike {true};              // barrato
    bool underline {false};          // sottolineato
    bool everyLine {true};           // colore su tutte le righe (CQ, rapporti, RRR, 73)
    bool pskUnderline {true};        // sottolineatura gialla: mi ha ricevuto (PSKReporter)
    bool lotwMark {false};           // segno ● a fine riga per gli utenti LoTW
    int pskMark {0};                 // segno «mi ha ricevuto»: 0 linea gialla, 1 linea spessa (3x), 2 rombo
    int n2Mode {1};                  // N2 decodifiche dubbie: 0 solo registro, 1 segna (11/12, voce 11: mai nascoste)
    bool huntOn {false};             // Caccia W&P+: segni ▶ n (coda) e 📶 (mi riceve) a fine riga
    bool huntPsk {false};
    QStringList huntQueue;
    // IC8TEM-Claude (4/12, C13): voci della scheda Notifications di JTDX (scheda Notifiche)
    QColor otherStd {0x80, 0x80, 0x80}; // JTDX colorStandardCall: altri messaggi standard e righe del mio DX con altri (C2)
    bool contrast {false};              // voce 864: tema ad alto contrasto, il testo di ogni riga si legge sempre
    bool inverse {false};               // JTDX txtColor: scambia testo e sfondo delle righe ricevute
    bool markMyCall {false};            // JTDX redMarker: segno rosso a fine riga se c'e' il mio nominativo
    bool markPartner {false};           // JTDX blueMarker: segno blu se chi mi chiama e' il DX del QSO in corso
    bool hideHint {false};              // JTDX hidehintMarker: niente sigla AP (a1..a9, q..) a fine riga; resta il "?"
    bool markOther {false};             // JTDX OtherStandardMessagesMarker: novita' sugli altri messaggi come segno, non sfondo
    bool showDx {false};                // IC8TEM-Claude (7/12): JTDX ShowDX: paese/prefisso del DX nel colore «mio nominativo nel messaggio»
    QColor myCallColor {0xc0, 0x00, 0x00};   // colore «mio nominativo nel messaggio» (testo di MyCall)
  };
  WorkedStyle& workedStyle ();
  QString& colourBand ();      // C5: banda della riga in corso (colori del suo gruppo)
  QString& currentDxCall ();   // C2: nominativo del QSO in corso (le sue righe con altri vanno in grigio)

  // IC8TEM-Claude (9/12, voce 8, IC8TEM: «chi chiama me (sempre visibile anche se scorre)»): le ultime righe
  // indirizzate a me, tenute 4 periodi come m_nbmHuntCallers; la piu' recente per prima, una sola per mittente
  struct CallsMeEntry
  {
    QString text;          // riga come scritta in Attivita' di banda
    QString sender;        // mittente (vuoto se non riconosciuto)
    bool partner {false};  // e' il DX del QSO in corso (blu), altrimenti rosso
    int period {0};        // numero del periodo in cui e' arrivata
    bool held {false};     // voce 646: a priori non confermata, si vede solo per il Bypass
  };
  class CallsMeList
  {
  public:
    static constexpr int kKeepPeriods {4};
    static constexpr int kMaxLines {3};
    void add (QString const& text, QString const& sender, bool partner, int period, bool held = false);
    void expire (int period);   // toglie le righe arrivate kKeepPeriods periodi fa o prima
    void retext (QString const& from, QString const& to) {for (auto& e : m_entries) if (e.text == from) e.text = to;}
    QList<CallsMeEntry> const& entries () const {return m_entries;}
    void clear () {m_entries.clear ();}
  private:
    QList<CallsMeEntry> m_entries;
  };

  // inizio, in millisecondi del giorno, del periodo in cui cade l'ora di una riga (callsMeLineSecs). L'ora e' troncata al secondo
  // (FT4: 074607 = 07:46:07,5), percio' si guarda la fine di quel secondo
  qint64 periodStartMs (int secs, double trPeriod);

  // IC8TEM-Claude (22/12, voce 597, seguito): la prima riga di ogni periodo, una volta sola. Prima il periodo lo contava la
  // riga vuota: mai con «Riga vuota tra i periodi di decodifica» spenta; una volta per ogni riga nascosta dai filtri, fino
  // alla prima visibile, con la scelta accesa (di serie). La striscia «chi mi chiama» restava ferma o spariva subito
  class PeriodStart
  {
  public:
    // secs: ora in testa alla riga (callsMeLineSecs). Conta il periodo della radio: il secondo canale puo' averne uno piu' corto, e i
    // suoi ping e clic portano l'ora di adesso
    bool operator () (int secs, double trPeriod) {return at (secs, trPeriod, m_since.isValid () ? m_since.elapsed () : 0);}
    // sinceMs: tempo vero passato dall'ultimo periodo contato. Una riga piu' vecchia, fino a lateMs, e' arrivata tardi e non comincia
    // un periodo. Se e' passato davvero piu' tempo si riparte da li': orologio rimesso indietro, ricevitore riacceso il giorno dopo
    bool at (int secs, double trPeriod, qint64 sinceMs)
    {
      if (secs < 0) return false;
      auto const start = periodStartMs (secs, trPeriod);
      if (m_now >= 0 && sinceMs < lateMs (trPeriod) && (m_now - start + kDayMs) % kDayMs < lateMs (trPeriod)) return false;
      m_now = start;
      m_since.start ();
      return true;
    }
    static qint64 lateMs (double trPeriod) {return qMax<qint64> (120000, qint64 (2000 * trPeriod));}   // almeno due periodi
  private:
    static constexpr qint64 kDayMs {86400000};
    qint64 m_now {-1};
    QElapsedTimer m_since;
  };

  // IC8TEM-Claude (9/12, voce 40, bozzetto MiChiama A): righe di chi mi chiama sotto il riquadro «TX 00/30»
  // secondi del giorno dell'ora in testa alla riga (hhmmss o hhmm), -1 se la riga non comincia con un'ora
  int callsMeLineSecs (QString const& text);
  // le righe dell'ultimo periodo decodificato (inizio periodo piu' recente fra le righe), finche' non sono
  // passati piu' di 2 periodi dalla sua fine; nowSecs = secondi UTC del giorno, trPeriod in secondi
  QList<CallsMeEntry> callsMeLastPeriod (QList<CallsMeEntry> const& entries, int nowSecs, double trPeriod);
  // riga accorciata per il riquadro stretto: senza ora e DT (uguali per tutto il periodo), «dB Hz messaggio»
  QString callsMeShortLine (QString const& text);
}

#include <functional>
class QMenu;
class DisplayText
  : public QTextEdit
{
  Q_OBJECT
public:
  // NBMODES (G4 popup 5): voci in piu' nel menu del tasto destro (testo della riga cliccata)
  void setNbmContextHook (std::function<void (QMenu *, QString const&)> hook) {nbm_context_hook_ = std::move (hook);}
  // IC8TEM-Claude (5/12, Tx1 dal clic destro): secondo aggancio, per le voci «Chiama con...» (il primo e' del cluster)
  void setNbmCallMenuHook (std::function<void (QMenu *, QString const&)> hook) {nbm_call_menu_hook_ = std::move (hook);}

  explicit DisplayText(QWidget *parent = nullptr);
  // IC8TEM-Claude (17/12, voce 481 A14): righe tenute dai pannelli, da nbm::panelMaxLines (RAM del PC); main () la
  // fissa prima di creare la finestra, vale per i pannelli creati dopo
  static void setNbmMaxLines (int lines) {s_nbmMaxLines = lines;}
  static int nbmMaxLines () {return s_nbmMaxLines;}
  // IC8TEM-Claude (24/12, voce 740, idea D): righe piu' fitte in tutti i pannelli (14 px invece di 16 col carattere di serie).
  // Dopo un cambio nbmLineHeights rifa' le righe gia' scritte
  static void setNbmTightLines (bool on) {s_nbmTightLines = on;}
  void nbmLineHeights ();
  // IC8TEM-Claude (30/12, voce 853, IZ7NLJ: «rendi opzionale il decremento di 1pt di carattere i nominativi composti che vengono
  // mostrati con le parentesi triangolari»): nominativi fra < > scritti un punto piu' piccoli, spento di serie. Dopo un cambio
  // nbmSmallHashRows rifa' le righe gia' scritte
  static void setNbmSmallHash (bool on) {s_nbmSmallHash = on;}
  void nbmSmallHashRows ();
  // IC8TEM-Claude (31/12, voce 862, IC8TEM: «righe alterne in Attività di banda, scelta spenta di serie»): una riga si' e una no
  // su un fondo appena diverso. Solo disegno (paintEvent), niente nel documento: i colori delle righe restano sopra
  void setNbmStripes (bool on) {if (on != m_nbmStripes) {m_nbmStripes = on; viewport ()->update ();}}
  static QColor nbmStripeColor (QColor const& base, QColor const& text);
  bool nbmStriped (QTextBlock const& block) const;
  // IC8TEM-Claude (31/12, voce 863, IC8TEM: «Ctrl e rotella cambiano la grandezza del carattere»): +1 o -1 a ogni scatto
  Q_SIGNAL void nbmZoom (int step);
  // IC8TEM-Claude (22/12, voce 650, Luca IZ5MMT, Maurizio IU1MJS e Carmelo IT9RWB; IC8TEM: «le decodifiche a video restano»):
  // il cambio di profilo completo ricrea la finestra; il documento delle righe (testo, colori, segni) passa intero a quella nuova.
  // nbmTakeLines: al massimo maxLines righe, le piu' nuove; nullptr = pannello vuoto; il documento diventa di chi chiama.
  // nbmPutLines: il documento diventa del pannello; in fondo la riga di separazione; torna le righe rimesse
  QTextDocument * nbmTakeLines (int maxLines);
  int nbmPutLines (QTextDocument * lines, QString const& separator);
  void set_configuration (Configuration const * configuration, bool high_volume = false);
  void setContentFont (QFont const&);
  QFont contentFont () const {return char_font_;}
  // IC8TEM-Claude (9/12, voce 98): solo righe intere nella zona visibile (vista JTDX); l'avanzo va in fondo, sotto l'ultima
  void setNbmWholeLines (bool on) {m_nbmWholeLines = on; nbmFitWholeLines ();}
  // IC8TEM-Claude (10/12, voce 109): righe piu' larghe del pannello tagliate con «…», pallino sempre in vista, niente
  // scorrimento orizzontale (Attivita' di banda e Frequenza RX, tutte le viste)
  void setNbmElideLines (bool on);
  bool nbmElideLines () const {return m_nbmElide;}
  // per le prove: la riga e' tagliata? dove sono il taglio e il pallino disegnato (coordinate della vista)
  // cutX: inizio della parte coperta da «…»; markerX: pallino disegnato (-1 = al suo posto nel testo o assente);
  // markerAt: posizione del pallino nella riga (-1 = nessuno); marksX: inizio dei segni di fine riga
  struct NbmRowFit {bool elided {false}; int cutX {-1}; int cutAt {-1}; int markerX {-1}; int markerW {0}; int markerAt {-1};
                    int marksX {-1}; int ellW {0};};
  NbmRowFit nbmRowFit (QTextBlock const& block) const;
  static int nbmMarkerAt (QTextBlock const& block);   // posizione del pallino nella riga (-1 = nessuno)
  void insertLineSpacer(QString const&);
  // NBMODES: barrato / grassetto per la prossima riga scritta con insertText (spot WSPR)
  void nbmNextLineStyle (bool strike, bool bold) {m_nbmStrike = strike; m_nbmBold = bold;}
  bool displayDecodedText(DecodedText const& decodedText, QString const& myCall, QString const& mode,
                          bool displayDXCCEntity, LogBook const& logBook,
                          QString const& currentBand=QString {}, bool ppfx=false, bool bCQonly=false,
                          bool haveFSpread = false, float fSpread = 0.0, bool bDisplayPoints=false,
                          int points=-99, QString distance = "", bool alertsMuted=false,
                          DecodeClassification const * classification = nullptr);
  void displayTransmittedText(QString text, QString modeTx, qint32 txFreq, bool bFastMode,
                              double TRperiod, bool bSuperfox);
  void displayQSY(QString text);
  void displayHoundToBeCalled(QString t, bool bAtTop=false, QColor bg = QColor {}, QColor fg = QColor {});
  void setHighlightedHoundText(QString text);
  void new_period ();
  // voce 597, seguito: la prima riga di un periodo, una volta sola. nbmPeriodHeard: di ogni riga ricevuta, anche se poi i filtri
  // la tolgono (la striscia «chi mi chiama» dura 4 periodi); nbmPeriodLine: di una riga che si vede (la vista si sposta)
  void nbmPeriodHeard (QString const& line, double trPeriod);
  void nbmPeriodLine (QString const& line, double trPeriod);
  // IC8TEM-Claude (19/12, voce 533): controllo di Attivita' di banda (ogni 15 s dal timer; pubblico per le prove)
  void nbmCheckBandActivity ();
  void setNbmBandActivityChecks (bool on, bool timer = true);
  qint32 m_points;
  bool m_bDisplayPoints;

  Q_SIGNAL void selectCallsign (QString const& line, QString const& word,
                                Qt::KeyboardModifiers, QString const& clicked_token);
  Q_SIGNAL void erased ();

  // IC8TEM-Claude (22/12, voce 646): le righe scritte adesso sono di una a priori non ancora confermata, che si vede solo per
  // il Bypass (id = il suo numero, 0 = righe normali): grigie, non prendono il posto di quella buona della stessa stazione e
  // la rete N2 non impara da loro
  void setNbmHeldRow (quint64 id) {m_nbmHeldId = id;}
  static quint64 nbmHeldRow (QTextBlock const& block) {return block.blockFormat ().property (kNbmHeldProperty).toULongLong ();}
  // arrivata la conferma, la riga grigia si toglie; falso se non c'e' piu' (pannello svuotato, tetto delle righe)
  bool nbmRemoveHeldRow (quint64 id);
  void nbmMarkNextRowToMe () {m_nbmToMeRow = true;}   // voce 442
  void nbmHighlightNextRow (QColor const& c) {m_nbmHlColor = c;}   // voce 441: righe scritte senza displayDecodedText (SuperFox)
  Q_SLOT void insertText (QString const& text, QColor bg = QColor {}, QColor fg = QColor {}
                          , QString const& call1 = QString {}, QString const& call2 = QString {}, QTextCursor::MoveOperation location=QTextCursor::End);
  Q_SLOT void clear ();
  Q_SLOT void erase ();
  Q_SLOT void scrollToLiveActivity ();
  Q_SLOT void highlight_callsign (QString const& callsign, QColor const& bg, QColor const& fg, bool last_period_only);

private:
  QString leftJustifyAppendage (QString message, QString const& appendage) const;
  void captureClick (QMouseEvent const *);
  void mousePressEvent (QMouseEvent *) override;
  void mouseDoubleClickEvent (QMouseEvent *) override;
  void mouseReleaseEvent (QMouseEvent *) override;
  void resizeEvent (QResizeEvent *) override;
  void nbmFitWholeLines ();
  void nbmReadableOn (QColor const& oldBase);   // voce 650
  bool m_nbmWholeLines {false};
  bool m_nbmElide {false};
  bool m_nbmStripes {false};   // voce 862
  int m_nbmZoomAngle {0};      // voce 863: frazioni di scatto (rotelle hi-res e touchpad)
  void wheelEvent (QWheelEvent *) override;
  bool viewportEvent (QEvent *) override;   // voce 109: fumetto con la riga intera sopra una riga tagliata
  void paintEvent (QPaintEvent *) override;   // NBMODES: linea spessa, rombo, tratteggio delle doppie righe

  bool decodesFromTop () const;
  bool stickyScrollEnabled () const;
  void extend_vertical_scrollbar (int min, int max);
  void scrollRangeChanged (int minimum, int maximum);
  void userScrolledTo (int position);
  void updateReturnToLiveButton ();
  void nbmTrimInChunks ();   // voce 550: righe vecchie tolte 200 alla volta
  void nbmScrollLeft ();   // voce 132: barra orizzontale sempre a sinistra

  Configuration const * m_config;
  bool m_bPrincipalPrefix;
  // IC8TEM-Claude (17/12, voce 465): ultima scrittura di displayTransmittedText, per «Nascondi le TX interrotte»
  // (righe scritte, in fondo al pannello, quando e su che frequenza)
  QStringList m_nbmLastTxLines;
  qint64 m_nbmLastTxMs {-1};
  qint32 m_nbmLastTxFreq {-1};
  QStringList nbmLastBlockTexts (int n) const;
  void nbmRemoveLastBlocks (int n);
  // stile della prossima riga inserita (NBMODES): consumato da insertText
  bool m_nbmStrike {false};
  bool m_nbmPskUnderline {false};
  bool m_nbmUnderline {false};
  bool m_nbmBold {false};
  // liste della vista JTDX (nominativi, locatori, paesi): riga in corsivo maiuscolo in questo colore; non valido = no
  QColor m_nbmHlColor;
  int m_nbmBlockMark {0};
  // IC8TEM-Claude (7/12, stile JTDX): carattere di controllo della prossima riga e riga compattata
  int m_nbmMarkerAt {-1};
  static inline int s_nbmMaxLines {5000};   // voce 481 A14
  static inline bool s_nbmTightLines {false};   // voce 740
  static inline bool s_nbmSmallHash {false};   // voce 853
  void nbmSmallHashRow (QTextBlock const& block);
  static constexpr int nbmMarkerColumn {42};   // IC8TEM-Claude (8/12): pallino delle righe stile JTDX dopo 42 caratteri
  QColor m_nbmMarkerBg;
  int m_nbmCompact {0};
  int m_nbmShowDxEnd {-1};   // fine del paese da colorare (Show DX)
  static constexpr int kNbmCompactProperty = QTextFormat::UserProperty + 71;
  static constexpr int kNbmToMeProperty = QTextFormat::UserProperty + 73;   // voce 442: riga indirizzata a me
  bool m_nbmToMeRow {false};
  static constexpr int kNbmHeldProperty = QTextFormat::UserProperty + 74;   // voce 646: numero della a priori non confermata
  quint64 m_nbmHeldId {0};
  static constexpr int kNbmMarkerProperty = QTextFormat::UserProperty + 72;   // voce 109: posizione del pallino nella riga
public:
  static QString nbmLineText (QTextBlock const& block);
  // IC8TEM-Claude (9/12, voce 8): striscia «chi mi chiama» in cima ad Attivita' di banda (per le prove)
  nbm::CallsMeList const& nbmCallsMe () const {return m_nbmCallsMe;}
  QLabel const * nbmCallsMeStrip () const {return nbm_calls_me_strip_;}
  int nbmStripUpdates () const {return m_nbmStripUpdates;}   // voce 834: prove
  // voce 40: rispondere a una riga di chi mi chiama come col doppio clic sulla riga (anche se e' scorsa via)
  void nbmAnswerCallsMe (nbm::CallsMeEntry const& e, Qt::KeyboardModifiers modifiers);
  // IC8TEM-Claude (7/12): doppia passata MSK144, la riga (W) gia' mostrata diventa (WM) quando MSHV conferma il ping
  bool nbmUpgradeSourceMark (QString const& hms, QString const& msg);
  // IC8TEM-Claude (16/12, voce 450): segno del doppio ascolto «[S+R]», «[R]» in fondo a una riga della radio gia' scritta
  bool nbmAppendLineMark (QString const& hms, QString const& msg, QString const& mark);
  // IC8TEM-Claude (31/12, voce 771): la radio ha trovato dopo una riga data come «solo S»: il suo «[S]» diventa «[S+R]»
  bool nbmUpgradeSdrMark (QString const& hms, QString const& msg, QString const& mark);
private:
  QColor m_nbmMarkColor;   // IC8TEM-Claude (4/12, C13): colore del segno «altri messaggi standard» (bit 32)
  // stesso mittente, stesso periodo, stessa frequenza: resta solo l'ultima decodifica (30/11)
  struct NbmLastLine {QString period; int freq; QTextCursor at;};
  QHash<QString, NbmLastLine> m_nbmLastBySender;   // bit 1 linea gialla spessa, 2 rombo giallo, 4 tratteggio (doppia riga Fox), 8 segno rosso, 16 segno blu, 32 segno «altri messaggi»
  QString appendWorkedB4(QString message, DecodeClassification const& classification
                         , QColor * bg, QColor * fg, QString extra
                         , QString const& state = QString {}
                         , bool entityMismatch = false);
  QFont char_font_;
  QAction * erase_action_;
  enum class ClickState
  {
    None,
    Captured,
    Canceled,
  };
  QString pressed_line_;
  QString pressed_word_;
  QString pressed_token_;
  Qt::MouseButton pressed_button_;
  ClickState click_state_;

  QHash<QString, QPair<QColor, QColor>> highlighted_calls_;
  bool high_volume_;
  bool sticky_scroll_enabled_;
  bool following_live_activity_;
  QMetaObject::Connection vertical_scroll_connection_;
  QMetaObject::Connection configuration_connection_;
  long long modified_vertical_scrollbar_max_;
  QToolButton * return_to_live_button_;
  int live_scroll_position_;
  std::function<void (QMenu *, QString const&)> nbm_context_hook_;
  std::function<void (QMenu *, QString const&)> nbm_call_menu_hook_;   // IC8TEM-Claude (5/12, Tx1 dal clic destro)
  // IC8TEM-Claude (9/12, voce 8): «chi mi chiama» sempre visibile
  nbm::CallsMeList m_nbmCallsMe;
  int m_nbmPeriodCount {0};
  nbm::PeriodStart m_nbmPeriodHeard;   // voce 597
  nbm::PeriodStart m_nbmPeriodStart;
  void nbmPeriodView ();
  // IC8TEM-Claude (19/12, voce 533, IK0NHT: «Attivita' di banda non scrive piu' le decodifiche»): controllo periodico
  // (ogni 15 s) e righe nel registro (solo Attivita' di banda). Il registro di IK0NHT non diceva se la vista era ferma, spostata o
  // non ridisegnata: ora si
  void nbmNoteFollowing (bool before, char const * why);
  int m_nbmParkedSince {-1};        // controllo (m_nbmCheckTicks) in cui la vista ha smesso di seguire (-1 = segue)
  bool m_nbmParkedLogged {false};   // «ferma da 5 minuti» scritto una volta per fermata
  bool m_nbmParkedNoted {false};    // «vista ferma» scritta (dal controllo dopo la fermata)
  char const * m_nbmParkedWhy {""};
  bool m_nbmBandChecks {false};     // solo Attivita' di banda della finestra principale
  int m_nbmRepairs {0};             // volte che la vista in diretta e' stata riportata in fondo
  int m_nbmRepaints {0};            // volte che il ridisegno e' stato riacceso
  int m_nbmOutOfViewLogs {0};       // ultima riga fuori vista: al massimo 5 righe nel registro per sessione
  int m_nbmRepaintLogs {0};         // ridisegno spento: al massimo 5 righe nel registro per sessione
  int m_nbmCheckTicks {0};          // controlli fatti (uno ogni 15 s)
  QTimer m_nbmCheckTimer;           // il controllo non dipende da «Inserisci riga vuota»: new_period non sempre arriva
  QLabel * nbm_calls_me_strip_;
  QList<nbm::CallsMeEntry> m_nbmCallsMeShown;   // righe nella striscia, nell'ordine (clic -> riga)
  QTimer m_nbmCallsMeClick;                     // clic singolo dopo l'intervallo del doppio clic
  nbm::CallsMeEntry m_nbmCallsMeClicked;
  void nbmNoteCallsMe (QString const& text, QString const& sender, bool partner);
  void nbmUpdateCallsMeStrip ();
  bool m_nbmStripHold {false};                  // voce 834: insertText in corso, la striscia si rifa' alla fine
  int m_nbmStripUpdates {0};                    // voce 834: rifacimenti della striscia (prove)
  bool eventFilter (QObject *, QEvent *) override;   // clic sulla striscia
};

#endif // DISPLAYTEXT_H
