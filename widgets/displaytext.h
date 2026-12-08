// -*- Mode: C++ -*-
#ifndef DISPLAYTEXT_H
#define DISPLAYTEXT_H

#include <QTextEdit>
#include <QTextBlock>
#include <QTextFormat>
#include <QFont>
#include <QHash>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QTimer>
#include "DecodeClassification.hpp"

class QAction;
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
    QColor color {0x00, 0xff, 0x00}; // #00ff00 chiaro, #00bf00 nei temi scuri
    bool strike {true};              // barrato
    bool underline {false};          // sottolineato
    bool everyLine {true};           // colore su tutte le righe (CQ, rapporti, RRR, 73)
    bool pskUnderline {true};        // sottolineatura gialla: mi ha ricevuto (PSKReporter)
    bool lotwMark {false};           // segno ● a fine riga per gli utenti LoTW
    int pskMark {0};                 // segno «mi ha ricevuto»: 0 linea gialla, 1 linea spessa (3x), 2 rombo
    int n2Mode {1};                  // N2 decodifiche dubbie: 0 spento, 1 segna, 2 nasconde
    bool huntOn {false};             // Caccia W&P+: segni ▶ n (coda) e 📶 (mi riceve) a fine riga
    bool huntPsk {false};
    QStringList huntQueue;
    // IC8TEM-Claude (4/12, C13): voci della scheda Notifications di JTDX (scheda Notifiche)
    QColor otherStd {0x80, 0x80, 0x80}; // JTDX colorStandardCall: altri messaggi standard e righe del mio DX con altri (C2)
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
  // IC8TEM-Claude (8/12, vista JTDX, IC8TEM: «pallino + paese subito dopo 45 caratteri»): colonna fissa del pallino
  // nelle righe stile JTDX (0 = come prima: subito dopo la riga grigia del periodo)
  void setNbmMarkerColumn (int column) {m_nbmMarkerColumn = column;}

  explicit DisplayText(QWidget *parent = nullptr);
  void set_configuration (Configuration const * configuration, bool high_volume = false);
  void setContentFont (QFont const&);
  QFont contentFont () const {return char_font_;}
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
  qint32 m_points;
  bool m_bDisplayPoints;

  Q_SIGNAL void selectCallsign (QString const& line, QString const& word,
                                Qt::KeyboardModifiers, QString const& clicked_token);
  Q_SIGNAL void erased ();

  Q_SLOT void insertText (QString const& text, QColor bg = QColor {}, QColor fg = QColor {}
                          , QString const& call1 = QString {}, QString const& call2 = QString {}, QTextCursor::MoveOperation location=QTextCursor::End);
  Q_SLOT void clear ();
  Q_SLOT void erase ();
  Q_SLOT void scrollToLiveActivity ();
  Q_SLOT void highlight_callsign (QString const& callsign, QColor const& bg, QColor const& fg, bool last_period_only);

private:
  void AudioAlerts();
  QTimer alertsTimer;
  QString leftJustifyAppendage (QString message, QString const& appendage) const;
  void captureClick (QMouseEvent const *);
  void mousePressEvent (QMouseEvent *) override;
  void mouseDoubleClickEvent (QMouseEvent *) override;
  void resizeEvent (QResizeEvent *) override;
  void paintEvent (QPaintEvent *) override;   // NBMODES: linea spessa, rombo, tratteggio delle doppie righe

  bool decodesFromTop () const;
  bool stickyScrollEnabled () const;
  void extend_vertical_scrollbar (int min, int max);
  void scrollRangeChanged (int minimum, int maximum);
  void userScrolledTo (int position);
  void updateReturnToLiveButton ();

  Configuration const * m_config;
  bool m_bPrincipalPrefix;
  // stile della prossima riga inserita (NBMODES): consumato da insertText
  bool m_nbmStrike {false};
  bool m_nbmPskUnderline {false};
  bool m_nbmUnderline {false};
  bool m_nbmBold {false};
  int m_nbmBlockMark {0};
  // IC8TEM-Claude (7/12, stile JTDX): carattere di controllo della prossima riga e riga compattata
  int m_nbmMarkerAt {-1};
  int m_nbmMarkerColumn {0};   // vista JTDX: pallino sempre in questa colonna (0 = spento)
  int m_nbmSepLen {0};   // IC8TEM-Claude (8/12): lunghezza dell'ultima riga grigia «------ data ora UTC - banda - modo ------»
  QColor m_nbmMarkerBg;
  int m_nbmCompact {0};
  int m_nbmShowDxEnd {-1};   // fine del paese da colorare (Show DX)
  static constexpr int kNbmCompactProperty = QTextFormat::UserProperty + 71;
public:
  static QString nbmLineText (QTextBlock const& block);
  // IC8TEM-Claude (7/12): doppia passata MSK144, la riga (W) gia' mostrata diventa (WM) quando MSHV conferma il ping
  bool nbmUpgradeSourceMark (QString const& hms, QString const& msg);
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
};

#endif // DISPLAYTEXT_H
