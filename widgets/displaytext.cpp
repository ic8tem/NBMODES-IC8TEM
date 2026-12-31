#include "NbmAddressedToMe.hpp"
#include "NbmHashGuess.hpp"   // voce 799
#include "displaytext.h"
#include "NbmSmallMore.hpp"
#include "NbmJtdxLine.hpp"
#include "NbmJtdxHighlight.hpp"
#include "NbmBandLineFit.hpp"
#include "NbmEmeDt.hpp"
#include "NbmLogTally.hpp"
#include "NbmWantedRows.hpp"   // voce 794
#include "NbmListenOptions.hpp"
#include <QToolTip>
#include <QHelpEvent>
#include <QAbstractTextDocumentLayout>
#include <QPainter>

#include <vector>
#include <algorithm>
#include <cmath>

#include <QAudio>
#include <QAudioOutput>
#include <QSound>
#include <QDir>
#include <QCoreApplication>
#include <QApplication>
#include <QTimer>
#include <QMouseEvent>
#include <QDateTime>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextBlock>
#include <QTextDocumentFragment>
#include <QMenu>
#include <QAction>
#include <QListIterator>
#include <QRegularExpression>
#include <QScrollBar>
#include <QToolButton>
#include <QLabel>
#include <QSet>
#include <QFontMetrics>
#include <QtMath>
#include <QResizeEvent>
#include <QTextLayout>

#include "Configuration.hpp"
#include "Radio.hpp"
#include "Decoder/decodedtext.h"
#include "Network/LotWUsers.hpp"
#include "NbmPskHeard.hpp"
#include "NbmPskValidate.hpp"
#include "NbmNetLearn.hpp"
#include "NbmMsPriori.hpp"
#include "NbmFalseDecode.hpp"
#include "logbook/DirectedCq.hpp"
#include "models/DecodeHighlightingModel.hpp"
#include "logbook/logbook.h"
#include "Logger.hpp"
#include "widgets/NbmLineTime.hpp"   // IC8TEM-Claude (17/12, voce 457, R3-8): fine della ricerca dei segni
#include "widgets/NbmFullProfiles.hpp"      // IC8TEM-Claude (22/12, voce 650): righe del profilo di prima
#include "widgets/NbmJtdxLineOptions.hpp"   // IC8TEM-Claude (17/12, voce 465): TX interrotte, prefisso accanto al paese

#include "qt_helpers.hpp"
#include "moc_displaytext.cpp"

bool play_CQ = false;
bool play_MyCall = false;
bool play_DXCC = false;
bool play_DXCCOB = false;
bool play_Grid = false;
bool play_GridOB = false;
bool play_Continent = false;
bool play_ContinentOB = false;
bool play_CQZ = false;
bool play_CQZOB = false;
bool play_ITUZ = false;
bool play_ITUZOB = false;
bool muted = false;

namespace
{
  QRegularExpression const message_73_regexp {"^(73|RR73)$"};
  // Trailing #? matches Q65's "copied last Tx" flag marker (e.g. "q3#"),
  // appended after the usual AP-type/averaging-count qualifier.
  // IC8TEM-Claude (6/12): "(L)" della fase tardiva, da sola o dopo la sigla ("a7 (L)"), nella stessa colonna
  // IC8TEM-Claude (11/12, voce 210): anche "(N)" del secondo motore FSK441 (NbmFsk441N)
  // IC8TEM-Claude (19/12, voce 541): anche «a3 d» (drift trovato con un aiuto a priori): la sigla va nelle aggiunte
  // IC8TEM-Claude (23/12, voce 716): "(B)" = riga Q65 letta con la metrica di Bessel ("q0 (B)")
  QRegularExpression const ap_regexp {R"((?:\?\s)?(?:(?:a[0-9]|q[0-9][0-9*]?#?)(?:\sd)?(?:\s\([BLN]\))?|\([BLN]\))$)"};
  // IC8TEM-Claude (4/12, C13): colore del segno «altri messaggi standard» (bit 32 di userState);
  // il blocco di testo ne diventa proprietario
  struct NbmMarkData final : QTextBlockUserData
  {
    QColor color;
    explicit NbmMarkData (QColor c) : color {c} {}
  };
  // IC8TEM-Claude (12/12, revisione del fumetto sul ⚠): togliendo una riga insieme all'a capo davanti, Qt unisce i
  // blocchi e la riga sopra prende stato e dati della riga tolta (provato con Qt 5.15: 64 -> -1). Spariva cosi' il
  // fumetto del ⚠ della riga sopra, e con lui i segni JTDX (rosso/blu, «altri messaggi», rombo PSK, tratteggio Fox).
  // Si salvano prima e si rimettono dopo
  struct NbmBlockMarks
  {
    bool valid {false};
    int state {-1};
    QColor color;
  };
  NbmBlockMarks nbmSaveMarks (QTextBlock const& b)
  {
    NbmBlockMarks m;
    if (!b.isValid ()) return m;
    m.valid = true;
    m.state = b.userState ();
    if (auto * d = dynamic_cast<NbmMarkData *> (b.userData ())) m.color = d->color;
    return m;
  }
  void nbmRestoreMarks (QTextBlock b, NbmBlockMarks const& m)
  {
    if (!m.valid || !b.isValid ()) return;
    b.setUserState (m.state);
    b.setUserData (m.color.isValid () ? new NbmMarkData {m.color} : nullptr);
  }
  // IC8TEM-Claude (22/12, voce 650, revisione): righe rimesse dopo un cambio di profilo, sopra «=== profilo ===»: quella stazione
  // la riceveva un'altra radio. Un doppio clic l'avrebbe chiamata con la radio, la frequenza e il nominativo di adesso: se ne
  // prende solo il nominativo, senza TX, e il tasto destro non offre ne' la chiamata ne' lo spot
  bool nbmOfOtherProfile (QTextBlock b)
  {
    for (; b.isValid (); b = b.next ()) if (nbm::fullprof::isProfileLine (b.userState ())) return true;
    return false;
  }
  constexpr char const * kOtherProfile = "nbmOtherProfile";   // la riga premuta (captureClick) e' una di quelle
  // IC8TEM-Claude (9/12, voce 8): riga della striscia «chi mi chiama» nel documento (dal fondo, ultime 600)
  QTextBlock nbmFindLine (QTextDocument const * doc, QString const& text)
  {
    int n = 0;
    for (auto b = doc->lastBlock (); b.isValid () && n < 600; b = b.previous (), ++n)
      if (b.text ().trimmed () == text) return b;
    return {};
  }
  // IC8TEM-Claude (9/12, voce 8): testo di una riga della striscia nella larghezza data. Se la riga intera non
  // ci sta (Attivita' di banda stretta) restano segnale e messaggio, senza ora, DT e frequenza e con gli spazi
  // ridotti; se ancora non basta si taglia con «…»
  QString nbmCallsMeStripLine (QString const& arrow, QString const& line, QFontMetrics const& fm, int width)
  {
    QString shown {arrow + ' ' + line};
    if (fm.horizontalAdvance (shown) <= width) return shown;
    static QRegularExpression const separator {R"(\s[~+&#@$`:*]\s)"};
    auto const m = separator.match (line, 6);
    if (m.hasMatch ())
      {
        auto const head = line.left (m.capturedStart ()).simplified ().split (' ');
        shown = arrow + ' ' + (head.size () > 1 ? head.at (1) + ' ' : QString {})
          + line.mid (m.capturedEnd ()).simplified ();
      }
    else
      shown = arrow + ' ' + line.simplified ();
    return fm.elidedText (shown, Qt::ElideRight, width);
  }
}

using SpecOp = Configuration::SpecialOperatingActivity;

DisplayText::DisplayText(QWidget *parent)
  : QTextEdit(parent)
  , m_config {nullptr}
  , erase_action_ {new QAction {tr ("&Erase"), this}}
  , pressed_button_ {Qt::NoButton}
  , click_state_ {ClickState::None}
  , high_volume_ {false}
  , sticky_scroll_enabled_ {false}
  , following_live_activity_ {true}
  , modified_vertical_scrollbar_max_ {-1}
  , return_to_live_button_ {new QToolButton {viewport ()}}
  , live_scroll_position_ {0}
  , nbm_calls_me_strip_ {new QLabel {viewport ()}}
{
  setReadOnly (true);
  setUndoRedoEnabled (false);
  viewport ()->setCursor (Qt::ArrowCursor);
  setWordWrapMode (QTextOption::NoWrap);

  // max lines to limit heap usage (voce 481 A14: 2000 sui PC con 4 GB o meno, NbmPanelLines.hpp)
  document ()->setMaximumBlockCount (s_nbmMaxLines);

  // context menu erase action
  setContextMenuPolicy (Qt::CustomContextMenu);
  connect (this, &DisplayText::customContextMenuRequested, [this] (QPoint const& position) {
      auto * menu = createStandardContextMenu (position);
      // IC8TEM-Claude (5/12, Tx1 dal clic destro): prima le voci «Chiama con...», poi quelle del cluster
      bool const other = nbmOfOtherProfile (cursorForPosition (position).block ());   // voce 650
      if (nbm_call_menu_hook_ && !other)
        {
          auto const line = nbmLineText (cursorForPosition (position).block ());
          auto const before = menu->actions ().size ();
          auto * sep = menu->addSeparator ();
          nbm_call_menu_hook_ (menu, line);
          if (menu->actions ().size () == before + 1)   // nessuna voce aggiunta: via il separatore
            {
              menu->removeAction (sep);
              delete sep;
            }
        }
      if (nbm_context_hook_ && !other)
        {
          auto const line = nbmLineText (cursorForPosition (position).block ());
          menu->addSeparator ();
          nbm_context_hook_ (menu, line);
        }
      menu->addAction (erase_action_);
      menu->exec (mapToGlobal (position));
      delete menu;
    });
  erase_action_->setObjectName (QStringLiteral ("nbmActErase"));   // voce 412
  connect (erase_action_, &QAction::triggered, this, &DisplayText::erase);

  return_to_live_button_->setObjectName (QStringLiteral ("returnToLiveActivityButton"));
  return_to_live_button_->setText (tr ("Return to live activity"));
  return_to_live_button_->setToolButtonStyle (Qt::ToolButtonTextOnly);
  return_to_live_button_->setAutoRaise (false);
  return_to_live_button_->setFocusPolicy (Qt::StrongFocus);
  return_to_live_button_->setCursor (Qt::ArrowCursor);
  return_to_live_button_->setToolTip (tr ("Return to the live activity position"));
  return_to_live_button_->setAccessibleDescription (
      tr ("Live activity is paused while earlier entries are visible."));
  return_to_live_button_->hide ();
  connect (return_to_live_button_, &QToolButton::clicked, this, &DisplayText::scrollToLiveActivity);
  connect (verticalScrollBar (), &QScrollBar::sliderMoved, this, &DisplayText::userScrolledTo);
  connect (verticalScrollBar (), &QScrollBar::actionTriggered, this, [this] (int) {
      userScrolledTo (verticalScrollBar ()->sliderPosition ());
    });
  connect (verticalScrollBar (), &QScrollBar::valueChanged, this, [this] (int) {
      updateReturnToLiveButton ();
    });
  connect (verticalScrollBar (), &QScrollBar::rangeChanged, this, &DisplayText::scrollRangeChanged);
  // voce 109: con le righe tagliate niente scorrimento orizzontale (prima una riga lunga spostava la vista a destra e
  // l'inizio delle righe, ora e pallino, spariva)
  // IC8TEM-Claude (10/12, voce 132): QTextEdit::scrollContentsBy fa viewport ()->scroll (dx, dy), che sposta anche i
  // figli della vista. Con la barra orizzontale non a zero la striscia «mi chiamano» (cornice rossa) e il pulsante
  // «torna alle decodifiche» restavano spostati a sinistra: due linee fuori posto sopra e sotto una riga. Si rimettono
  // al loro posto anche quando cambia lo scorrimento orizzontale (senza il taglio della voce 109 la barra si puo'
  // ancora trascinare).
  connect (horizontalScrollBar (), &QScrollBar::valueChanged, this, [this] (int v) {
      if (m_nbmElide && v != 0)
        {
          horizontalScrollBar ()->setValue (0);   // richiama questo stesso collegamento con 0
          return;
        }
      updateReturnToLiveButton ();
    });

  // IC8TEM-Claude (9/12, voce 8): striscia «chi mi chiama» in cima, solo quando la riga non si vede
  nbm_calls_me_strip_->setObjectName (QStringLiteral ("nbmCallsMeStrip"));
  nbm_calls_me_strip_->setTextFormat (Qt::RichText);
  nbm_calls_me_strip_->setAlignment (Qt::AlignLeft | Qt::AlignTop);   // righe dall'alto: il clic sa quale riga
  nbm_calls_me_strip_->setAutoFillBackground (true);
  nbm_calls_me_strip_->setCursor (Qt::PointingHandCursor);
  nbm_calls_me_strip_->setToolTip (tr ("Stations calling me, kept in view while the list scrolls: click to show the line, double click to answer"));
  nbm_calls_me_strip_->installEventFilter (this);
  m_nbmCallsMeClick.setSingleShot (true);
  m_nbmCallsMeClick.setInterval (QApplication::doubleClickInterval ());
  connect (&m_nbmCallsMeClick, &QTimer::timeout, this, [this] {
      auto const found = nbmFindLine (document (), m_nbmCallsMeClicked.text);
      if (!found.isValid ()) return;
      auto const r = document ()->documentLayout ()->blockBoundingRect (found);
      auto * sb = verticalScrollBar ();
      int const target = qBound (sb->minimum (), int (r.top ()) - nbm_calls_me_strip_->height () - 6, sb->maximum ());
      sb->setValue (target);
      userScrolledTo (target);
      nbmUpdateCallsMeStrip ();
    });
  nbm_calls_me_strip_->hide ();
}

// IC8TEM-Claude (9/12, voce 8): una riga per mittente, la piu' recente in cima, al massimo kMaxLines
// voce 646: una a priori non confermata (held) non prende il posto di chi chiama davvero, ne' della stessa stazione ne' di
// un'altra: quando non c'e' posto la prima ad andarsene e' lei
void nbm::CallsMeList::add (QString const& text, QString const& sender, bool partner, int period, bool held)
{
  auto const key = sender.isEmpty () ? text : Radio::base_callsign (sender);
  for (auto it = m_entries.begin (); it != m_entries.end ();)
    {
      auto const k = it->sender.isEmpty () ? it->text : Radio::base_callsign (it->sender);
      if (k == key && held && !it->held) return;
      it = k == key ? m_entries.erase (it) : std::next (it);
    }
  m_entries.prepend ({text, sender, partner, period, held});
  while (m_entries.size () > kMaxLines)
    {
      int last = m_entries.size () - 1;
      while (last >= 0 && !m_entries[last].held) --last;
      m_entries.removeAt (last < 0 ? m_entries.size () - 1 : last);
    }
}

void nbm::CallsMeList::expire (int period)
{
  for (auto it = m_entries.begin (); it != m_entries.end ();)
    it = period - it->period >= kKeepPeriods ? m_entries.erase (it) : std::next (it);
}

void DisplayText::nbmNoteCallsMe (QString const& text, QString const& sender, bool partner)
{
  if (!high_volume_) return;   // solo Attivita' di banda
  m_nbmCallsMe.add (text, sender, partner, m_nbmPeriodCount, m_nbmHeldId);
  nbmUpdateCallsMeStrip ();
}

void DisplayText::nbmUpdateCallsMeStrip ()
{
  // IC8TEM-Claude (30/12, voce 834): scrivendo una riga la barra cambia intervallo e valore, e la striscia si rifaceva tre
  // volte (ogni volta le righe in vista e fino a 600 righe per chi chiama). La rifa' insertText alla fine, prima del ridisegno
  if (m_nbmStripHold) return;
  ++m_nbmStripUpdates;
  m_nbmCallsMeShown.clear ();
  auto const& all = m_nbmCallsMe.entries ();
  if (all.isEmpty () || !high_volume_)
    {
      nbm_calls_me_strip_->hide ();
      return;
    }
  QFont f {char_font_};
  f.setBold (true);
  nbm_calls_me_strip_->setFont (f);
  int const lineH = QFontMetrics {f}.lineSpacing ();
  int const margin = 3;
  // una riga gia' in vista non si ripete in cima (contano tutte le righe della vista: se la striscia la coprisse,
  // la riga in cima al documento non potrebbe mai tornare in vista)
  int const visibleTop {0};
  QSet<QString> visible;
  auto * layout = document ()->documentLayout ();
  int const dy = verticalScrollBar ()->value ();
  int firstVisibleBlock {-1}, lastVisibleBlock {-1};
  for (auto b = cursorForPosition (QPoint {0, visibleTop}).block (); b.isValid (); b = b.next ())
    {
      auto const r = layout->blockBoundingRect (b).translated (0, -dy);
      if (r.top () >= viewport ()->height ()) break;
      if (r.top () >= visibleTop && r.bottom () <= viewport ()->height ())
        {
          visible.insert (b.text ().trimmed ());
          if (firstVisibleBlock < 0) firstVisibleBlock = b.blockNumber ();
          lastVisibleBlock = b.blockNumber ();
        }
    }
  // schermi piccoli: la striscia non copre piu' di un terzo di Attivita' di banda (almeno una riga, la piu' recente)
  int const maxShown = qMax (1, viewport ()->height () / (3 * qMax (1, lineH)));
  // larghezza utile: tolti margini, bordo e spazio interno della striscia
  int const textWidth = qMax (0, viewport ()->width () - 2 * margin - 2 * (1 + 2) - 2);
  QFontMetrics const fm {f};
  QString html;
  for (auto const& e : all)
    {
      if (visible.contains (e.text)) continue;
      if (m_nbmCallsMeShown.size () >= maxShown) break;
      // freccia: la riga e' sopra o sotto la vista; «·» se non e' nell'elenco (filtro «solo CQ»)
      QString arrow {QStringLiteral ("·")};
      auto const b = nbmFindLine (document (), e.text);
      if (b.isValid ())
        arrow = lastVisibleBlock >= 0 && b.blockNumber () > lastVisibleBlock ? QStringLiteral ("↓") : QStringLiteral ("↑");
      QColor const c = e.partner ? QColor {0x20, 0x60, 0xe0} : QColor {0xe0, 0x20, 0x20};
      if (!html.isEmpty ()) html += QStringLiteral ("<br>");
      html += QStringLiteral ("<span style=\"color:%1; white-space:pre\">%2</span>")
        .arg (c.name (), nbmCallsMeStripLine (arrow, e.text, fm, textWidth).toHtmlEscaped ());
      m_nbmCallsMeShown << e;
    }
  if (m_nbmCallsMeShown.isEmpty ())
    {
      nbm_calls_me_strip_->hide ();
      return;
    }
  auto const sheet = QStringLiteral ("QLabel#nbmCallsMeStrip {background:%1; border:1px solid #e02020; padding:0px 2px;}")
    .arg (palette ().base ().color ().name ());
  if (nbm_calls_me_strip_->styleSheet () != sheet) nbm_calls_me_strip_->setStyleSheet (sheet);   // a ogni riga: solo se cambia
  if (nbm_calls_me_strip_->text () != html) nbm_calls_me_strip_->setText (html);
  // la striscia parte dal bordo alto e finisce sul fondo di una riga: nessuna riga resta tagliata a meta'
  // sopra o sotto (la riga parzialmente coperta viene coperta tutta)
  int h = m_nbmCallsMeShown.size () * lineH + 4;
  auto const under = cursorForPosition (QPoint {0, h - 1}).block ();
  if (under.isValid ())
    {
      auto const r = layout->blockBoundingRect (under).translated (0, -dy);
      if (r.top () < h - 1 && r.bottom () > h && r.bottom () < h + 2 * lineH) h = qCeil (r.bottom ());
    }
  nbm_calls_me_strip_->setGeometry (margin, 0, qMax (0, viewport ()->width () - 2 * margin), h);
  nbm_calls_me_strip_->raise ();
  nbm_calls_me_strip_->show ();
}

// clic sulla striscia: porta la riga in vista (dopo l'intervallo del doppio clic); doppio clic: come il doppio
// clic sul nominativo della riga
bool DisplayText::eventFilter (QObject * watched, QEvent * event)
{
  if (watched == nbm_calls_me_strip_
      && (event->type () == QEvent::MouseButtonPress || event->type () == QEvent::MouseButtonDblClick))
    {
      auto const * me = static_cast<QMouseEvent *> (event);
      if (event->type () == QEvent::MouseButtonPress)
        {
          if (me->button () != Qt::LeftButton || m_nbmCallsMeShown.isEmpty ()) return true;
          auto const cr = nbm_calls_me_strip_->contentsRect ();
          int const i = qBound (0, int ((me->pos ().y () - cr.top ()) / qMax (1, QFontMetrics {nbm_calls_me_strip_->font ()}.lineSpacing ()))
                                , int (m_nbmCallsMeShown.size ()) - 1);
          m_nbmCallsMeClicked = m_nbmCallsMeShown.value (i);
          m_nbmCallsMeClick.start ();
        }
      else
        {
          m_nbmCallsMeClick.stop ();
          nbmAnswerCallsMe (m_nbmCallsMeClicked, me->modifiers ());
        }
      return true;
    }
  return QTextEdit::eventFilter (watched, event);
}

void DisplayText::nbmAnswerCallsMe (nbm::CallsMeEntry const& e, Qt::KeyboardModifiers modifiers)
{
  if (e.text.isEmpty ()) return;
  auto const found = nbmFindLine (document (), e.text);
  Q_EMIT selectCallsign (found.isValid () ? nbmLineText (found) : e.text, e.sender, modifiers, e.sender);
}

// IC8TEM-Claude (9/12, voce 40)
int nbm::callsMeLineSecs (QString const& text)
{
  auto const t = text.trimmed ().section (QLatin1Char (' '), 0, 0);
  if ((t.size () != 6 && t.size () != 4) || !std::all_of (t.begin (), t.end (), [] (QChar c) {return c.isDigit ();}))
    return -1;
  int const h = t.left (2).toInt (), m = t.mid (2, 2).toInt (), s = t.size () == 6 ? t.mid (4, 2).toInt () : 0;
  if (h > 23 || m > 59 || s > 59) return -1;
  return h * 3600 + m * 60 + s;
}

static qint64 nbmPeriodMs (double trPeriod)
{
  return qMax<qint64> (1000, qint64 (std::lround (trPeriod * 1000.0)));
}

qint64 nbm::periodStartMs (int secs, double trPeriod)
{
  auto const tr = nbmPeriodMs (trPeriod);
  return (qint64 (secs) * 1000 + 999) / tr * tr;
}

QList<nbm::CallsMeEntry> nbm::callsMeLastPeriod (QList<CallsMeEntry> const& entries, int nowSecs, double trPeriod)
{
  auto const tr = nbmPeriodMs (trPeriod);
  auto const start = [trPeriod] (int secs) {return periodStartMs (secs, trPeriod);};
  auto const age = [nowSecs] (qint64 ms) {return ((qint64 (nowSecs) * 1000 - ms) % 86400000 + 86400000) % 86400000;};
  // inizio del periodo piu' recente fra le righe (vicino ad «adesso», anche a cavallo della mezzanotte)
  qint64 newest {-1};
  for (auto const& e : entries)
    {
      int const s = callsMeLineSecs (e.text);
      if (s >= 0 && (newest < 0 || age (start (s)) < age (newest))) newest = start (s);
    }
  QList<CallsMeEntry> out;
  if (newest < 0 || age (newest) > 3 * tr) return out;   // fine del periodo + 2 periodi
  for (auto const& e : entries)
    {
      int const s = callsMeLineSecs (e.text);
      if (s >= 0 && start (s) == newest) out << e;
    }
  return out;
}

QString nbm::callsMeShortLine (QString const& text)
{
  // «hhmmss snr dt freq segno messaggio...»: se la riga non ha questa forma resta com'e'
  auto const t = text.trimmed ().split (QLatin1Char (' '), Qt::SkipEmptyParts);
  bool num1 {false}, num3 {false};
  if (t.size () < 6 || callsMeLineSecs (text) < 0) return text.trimmed ();
  t.at (1).toInt (&num1);
  t.at (3).toInt (&num3);
  if (!num1 || !num3) return text.trimmed ();
  return t.at (1) + QLatin1Char (' ') + t.at (3) + QStringLiteral ("  ") + t.mid (5).join (QLatin1Char (' '));
}

void DisplayText::set_configuration (Configuration const * configuration, bool high_volume)
{
  disconnect (vertical_scroll_connection_);
  disconnect (configuration_connection_);
  m_config = configuration;
  high_volume_ = high_volume;
  sticky_scroll_enabled_ = true;
  following_live_activity_ = true;
  live_scroll_position_ = verticalScrollBar ()->value ();
  if (configuration)
    {
      configuration_connection_ = connect (configuration, &Configuration::decodes_from_top_changed,
                                            this, [this] (bool enabled) {
                                              if (high_volume_ && enabled)
                                                {
                                                  following_live_activity_ = true;
                                                  m_nbmParkedSince = -1;   // voce 533
                                                }
                                              updateReturnToLiveButton ();
                                            });
    }
  m_nbmParkedSince = -1;   // voce 533: la vista riparte in diretta
  updateReturnToLiveButton ();
}

// IC8TEM-Claude (19/12, voce 533): controlli e righe nel registro solo per il pannello Attivita' di banda della finestra
// principale (non per le liste QO-100, anche loro ad alto volume); timer di 15 s spento nelle prove
void DisplayText::setNbmBandActivityChecks (bool on, bool timer)
{
  m_nbmBandChecks = on;
  m_nbmCheckTimer.disconnect ();
  m_nbmCheckTimer.stop ();
  if (on && timer)
    {
      connect (&m_nbmCheckTimer, &QTimer::timeout, this, &DisplayText::nbmCheckBandActivity);
      m_nbmCheckTimer.start (15000);
    }
}

void DisplayText::clear ()
{
  m_nbmLastBySender.clear ();
  m_nbmCallsMe.clear ();   // voce 8
  if (click_state_ == ClickState::Captured)
    {
      click_state_ = ClickState::Canceled;
    }
  bool const wasFollowing = following_live_activity_;
  following_live_activity_ = true;
  live_scroll_position_ = 0;
  QTextEdit::clear ();
  nbmNoteFollowing (wasFollowing, "pannello svuotato");
  updateReturnToLiveButton ();
}

void DisplayText::erase ()
{
  // IC8TEM-Claude (19/12, voce 533): ogni svuotamento nel registro (Cancella, menu del tasto destro, cambio di banda o di
  // modo, «Cancella Attivita' di banda» delle impostazioni)
  if (m_nbmBandChecks) LOG_INFO ("Attivita' di banda: svuotata (" << document ()->blockCount () << " righe tolte)");
  clear ();
  Q_EMIT erased ();
}

bool DisplayText::decodesFromTop () const
{
  return high_volume_ && m_config && m_config->decodes_from_top ();
}

bool DisplayText::stickyScrollEnabled () const
{
  return sticky_scroll_enabled_ && !decodesFromTop ();
}

void DisplayText::userScrolledTo (int position)
{
  if (stickyScrollEnabled ())
    {
      bool const before = following_live_activity_;
      following_live_activity_ = position == live_scroll_position_;
      nbmNoteFollowing (before, "rotella, tastiera o barra di scorrimento");
      updateReturnToLiveButton ();
    }
}

void DisplayText::scrollRangeChanged (int, int maximum)
{
  if (stickyScrollEnabled ())
    {
      live_scroll_position_ = maximum;
      if (following_live_activity_)
        {
          verticalScrollBar ()->setValue (live_scroll_position_);
        }
    }
  updateReturnToLiveButton ();
}

void DisplayText::scrollToLiveActivity ()
{
  auto * vertical_scroll_bar = verticalScrollBar ();
  live_scroll_position_ = qBound (vertical_scroll_bar->minimum (), live_scroll_position_
                                  , vertical_scroll_bar->maximum ());
  bool const before = following_live_activity_;
  following_live_activity_ = true;
  nbmNoteFollowing (before, "pulsante «Torna all'attivita' in corso»");
  vertical_scroll_bar->setValue (live_scroll_position_);
  updateReturnToLiveButton ();
}

void DisplayText::updateReturnToLiveButton ()
{
  auto const * vertical_scroll_bar = verticalScrollBar ();
  auto const hint = return_to_live_button_->sizeHint ();
  auto const margin = 3;
  auto const available_width = qMax (0, viewport ()->width () - 2 * margin);
  auto const available_height = qMax (0, viewport ()->height () - 2 * margin);
  auto const button_height = qMin (qMax (hint.height (), qMax (20, vertical_scroll_bar->sizeHint ().width ()))
                                   , available_height);
  auto const button_width = qMin (hint.width () + 8, available_width);
  return_to_live_button_->resize (button_width, button_height);
  return_to_live_button_->move (qMax (margin, viewport ()->width () - button_width - margin)
                                , qMax (margin, viewport ()->height () - button_height - margin));
  auto const wanted = stickyScrollEnabled ()
    && vertical_scroll_bar->maximum () > vertical_scroll_bar->minimum ()
    && !following_live_activity_
    && button_width > 0
    && button_height > 0;
  if (wanted)
    {
      return_to_live_button_->raise ();
    }
  return_to_live_button_->setVisible (wanted);
  nbmUpdateCallsMeStrip ();   // voce 8: la striscia segue lo scorrimento
}

// IC8TEM-Claude (19/12, voce 533, IK0NHT 1.11.0, vista normale, FT8 su 80 m: «Attivita' di banda non scrive piu' le
// decodifiche»). Nel suo registro ogni periodo arrivava alla GUI (50-60 righe ogni 15 s), il tetto era di 5000 righe e
// nessun filtro era acceso: il registro pero' non diceva cosa mostrava il pannello. Ora Attivita' di banda scrive quando
// smette di seguire le righe nuove (e perche'), quando riprende, quando e' ferma da 5 minuti, e ogni 10 minuti lo stato.
void DisplayText::nbmNoteFollowing (bool before, char const * why)
{
  if (!m_nbmBandChecks || before == following_live_activity_) return;
  if (!following_live_activity_)
    {
      // la riga «vista ferma» la scrive il controllo successivo, se la vista e' ancora ferma: niente raffiche quando si
      // trascina la barra fino in fondo o si da' un colpo di rotella su e giu'
      m_nbmParkedSince = m_nbmCheckTicks;
      m_nbmParkedWhy = why;
      m_nbmParkedNoted = m_nbmParkedLogged = false;
    }
  else
    {
      if (m_nbmParkedNoted)
        LOG_INFO ("Attivita' di banda: di nuovo in diretta (" << why << "), era ferma da circa "
                  << 15 * (m_nbmCheckTicks - m_nbmParkedSince) << " s");
      m_nbmParkedSince = -1;
      m_nbmParkedNoted = false;
    }
}

// Ogni 15 s (anche senza «Inserisci riga vuota», con cui new_period non arriva):
//  - ridisegno spento: le disposizioni della finestra lo spengono sulla colonna di sinistra solo dentro una stessa
//    funzione e lo riaccendono subito; trovato spento qui (dal timer, fuori da ogni disposizione) e' rimasto spento per
//    sbaglio e il pannello non si ridisegnerebbe piu': si riaccende e si scrive nel registro;
//  - vista che segue le righe nuove ma ultima riga fuori vista: si riporta in fondo e si scrive (al massimo 5 volte);
//    non in Fox (lista dei Hound tenuta in cima dal programma);
//  - vista ferma da 5 minuti: una riga nel registro;
//  - ogni 10 minuti una riga di stato.
void DisplayText::nbmCheckBandActivity ()
{
  if (!m_nbmBandChecks) return;
  ++m_nbmCheckTicks;
  if (!updatesEnabled ())
    {
      QWidget * off = this;
      for (QWidget * w = parentWidget (); w && !w->updatesEnabled (); w = w->parentWidget ()) off = w;
      ++m_nbmRepaints;
      if (m_nbmRepaintLogs < 5)
        {
          ++m_nbmRepaintLogs;
          LOG_WARN ("Attivita' di banda: ridisegno spento (da «" << off->objectName ().toStdString () << "», "
                       << off->metaObject ()->className () << "): lo riaccendo");
        }
      off->setUpdatesEnabled (true);
    }
  auto * sb = verticalScrollBar ();
  bool lastInView = true;
  if (isVisible () && viewport ()->height () > 0)
    if (auto * docLayout = document ()->documentLayout ())
      {
        auto const r = docLayout->blockBoundingRect (document ()->lastBlock ()).translated (0, -sb->value ());
        lastInView = r.bottom () > 0 && r.top () < viewport ()->height ();
      }
  // in Fox il pannello e' la lista dei Hound e il programma lo porta apposta in cima (houndCallers, selectHound2)
  bool const fox = m_config && m_config->special_op_id () == SpecOp::FOX;
  if (stickyScrollEnabled () && following_live_activity_ && !fox && !lastInView && sb->value () != sb->maximum ())
    {
      if (m_nbmOutOfViewLogs < 5)
        {
          ++m_nbmOutOfViewLogs;
          LOG_WARN ("Attivita' di banda: in diretta ma l'ultima riga non si vede (barra " << sb->value () << " su "
                       << sb->maximum () << ", vista alta " << viewport ()->height () << " px): torno in fondo");
        }
      ++m_nbmRepairs;
      sb->setValue (sb->maximum ());
      live_scroll_position_ = sb->value ();
    }
  bool const parked = m_nbmParkedSince >= 0 && !following_live_activity_ && stickyScrollEnabled ();
  if (!parked) m_nbmParkedSince = -1;   // tornata in diretta senza passare dall'operatore (decodifiche dall'alto, Cancella)
  if (parked && !m_nbmParkedNoted)
    {
      m_nbmParkedNoted = true;
      LOG_INFO ("Attivita' di banda: vista ferma (" << m_nbmParkedWhy << "): le righe nuove arrivano sotto, in basso a "
                "destra c'e' «Torna all'attivita' in corso»");
    }
  if (parked && !m_nbmParkedLogged && m_nbmCheckTicks - m_nbmParkedSince >= 20)
    {
      m_nbmParkedLogged = true;
      LOG_INFO ("Attivita' di banda: vista ferma da 5 minuti, le righe nuove non si vedono finche' non si scende in "
                "fondo o si preme «Torna all'attivita' in corso»");
    }
  if (m_nbmCheckTicks % 40 == 0)
    LOG_INFO ("Attivita' di banda: " << document ()->blockCount () << " righe (tetto " << document ()->maximumBlockCount ()
              << "), " << (decodesFromTop () ? "dall'alto" : following_live_activity_ ? "in diretta" : "vista ferma")
              << ", barra " << sb->value () << " su " << sb->maximum () << ", vista " << viewport ()->width () << "x"
              << viewport ()->height () << " px, " << (isVisible () ? "visibile" : "nascosta")
              << ", ultima riga " << (lastInView ? "in vista" : "fuori vista") << ", riportata in fondo " << m_nbmRepairs
              << " volte, ridisegno riacceso " << m_nbmRepaints << " volte: "
              << document ()->lastBlock ().text ().left (48).trimmed ().toStdString ());
}

void DisplayText::resizeEvent (QResizeEvent * e)
{
  QTextEdit::resizeEvent (e);
  nbmFitWholeLines ();
  updateReturnToLiveButton ();
}

// IC8TEM-Claude (9/12, voce 98, IZ7NLJ): la zona visibile e' alta un numero intero di righe (piu' i margini del
// documento); l'avanzo diventa un margine sotto. Con lo scorrimento in fondo (le decodifiche nuove) la prima riga in
// alto non e' piu' tagliata a meta'. Non con «decodifiche dall'alto», dove il margine in alto lo mette
// extend_vertical_scrollbar.
void DisplayText::nbmFitWholeLines ()
{
  if (high_volume_ && m_config && m_config->decodes_from_top ()) return;
  int bottom = 0;
  if (m_nbmWholeLines)
    {
      // altezza vera di una riga: da un paragrafo di una riga sola fra gli ultimi (se no quella del carattere)
      int lh = QFontMetrics {char_font_}.lineSpacing ();
      // voce 740: con le righe fitte blockBoundingRect da' ancora l'altezza naturale della riga, non il passo vero
      if (s_nbmTightLines) lh = nbm::smallmore::tightLine (lh);
      else if (auto * dl = document ()->documentLayout ())
        {
          int n = 0;
          for (auto b = document ()->lastBlock (); b.isValid () && n < 8; b = b.previous (), ++n)
            if (b.layout () && b.layout ()->lineCount () == 1)
              {
                int const bh = qRound (dl->blockBoundingRect (b).height ());
                if (bh > lh / 2 && bh < 2 * lh) lh = bh;
                break;
              }
        }
      int const margin = 2 * int (document ()->documentMargin ());
      int const h = viewport ()->height () + viewportMargins ().bottom ();   // altezza utile senza l'avanzo di prima
      if (lh > 0 && h > margin + lh) bottom = (h - margin) % lh;
    }
  auto const vm = viewportMargins ();
  if (vm.bottom () != bottom) setViewportMargins (vm.left (), vm.top (), vm.right (), bottom);
}

// IC8TEM-Claude (10/12, voce 109, foto IU1TKT/IW1DQS): righe piu' larghe del pannello. Il pannello puo' essere piu'
// stretto di 49 caratteri (vista JTDX col carattere grande, mezzo schermo, vista normale col divisore spostato) e il
// paese puo' essere lungo: la riga usciva a destra, il pallino della colonna 42 restava fuori vista e una riga lunga
// poteva spostare tutta la vista a destra. Ora la riga si taglia con «…» e il pallino resta sempre dentro.
void DisplayText::setNbmElideLines (bool on)
{
  if (m_nbmElide == on) return;
  m_nbmElide = on;
  setHorizontalScrollBarPolicy (on ? Qt::ScrollBarAlwaysOff : Qt::ScrollBarAsNeeded);
  if (on) horizontalScrollBar ()->setValue (0);
  viewport ()->update ();
}

int DisplayText::nbmMarkerAt (QTextBlock const& b)
{
  if (!b.isValid ()) return -1;
  QString const t = b.text ();
  int marker = b.blockFormat ().hasProperty (kNbmMarkerProperty) ? b.blockFormat ().property (kNbmMarkerProperty).toInt () : -1;
  if (marker < 0) marker = t.lastIndexOf (QChar {0x25CF});   // fuori dallo stile JTDX: pallino LoTW in fondo
  return marker < t.size () ? marker : -1;
}

DisplayText::NbmRowFit DisplayText::nbmRowFit (QTextBlock const& b) const
{
  NbmRowFit f;
  if (!m_nbmElide || !b.isValid () || !b.layout () || b.layout ()->lineCount () != 1) return f;
  auto const line = b.layout ()->lineAt (0);
  QString const t = b.text ();
  if (t.isEmpty ()) return f;
  qreal const x0 = b.layout ()->position ().x () - horizontalScrollBar ()->value ();
  int const avail = viewport ()->width () - 2;
  // spazio dei segni di fine riga disegnati in paintEvent (rombo PSK, quadratini JTDX), con le stesse misure
  int marksW = 0;
  int const st = b.userState ();
  if (st > 0 && (st & (2 | 8 | 16 | 32)))
    {
      qreal const H = document ()->documentLayout ()->blockBoundingRect (b).height ();
      qreal w = 6 + ((st & 2) ? H * 0.6 + 6 : 0);
      int const n = ((st & 8) ? 1 : 0) + ((st & 16) ? 1 : 0) + (((st & 32) && dynamic_cast<NbmMarkData *> (b.userData ())) ? 1 : 0);
      w += n * (H * 0.7 * 0.6 + 4);
      marksW = qCeil (w);
    }
  QFont bold {char_font_};
  bold.setBold (true);
  // IC8TEM-Claude (22/12, voce 550): quasi tutte le righe stanno nel pannello. cursorToX rifa' la forma della riga
  // (glifi) a ogni ridisegno e la lascia in memoria: 2-3 KB per ogni riga passata dalla vista, 4-12 MB a pannello.
  // naturalTextWidth e' gia' calcolata (senza gli spazi in coda): con gli spazi al massimo della larghezza e' un limite
  // superiore della fine del testo, quindi se sta cosi' il piano sotto direbbe la stessa cosa. Con altri spazi o
  // tabulazioni in coda si fa il conto intero.
  {
    int trail = 0;
    while (trail < t.size () && t[t.size () - 1 - trail] == QLatin1Char (' ')) ++trail;
    if (trail == t.size () || !t[t.size () - 1 - trail].isSpace ())
      {
        qreal const spaceW = trail ? qMax (QFontMetricsF {char_font_}.horizontalAdvance (QLatin1Char (' '))
                                           , QFontMetricsF {bold}.horizontalAdvance (QLatin1Char (' '))) : 0.;
        if (x0 + line.x () + line.naturalTextWidth () + trail * spaceW + marksW + 1. <= avail) return f;
      }
  }
  int const marker = nbmMarkerAt (b);
  int markerX = -1, markerW = 0;
  if (marker >= 0)
    {
      qreal const a = line.cursorToX (marker), z = line.cursorToX (marker + 1);
      markerX = qRound (x0 + a);
      markerW = qMax (1, qRound (z - a));
    }
  int const ellW = QFontMetrics {bold}.horizontalAdvance (QChar {0x2026}) + 2;
  int const textEnd = qCeil (x0 + line.cursorToX (t.size ()));
  auto const p = nbm::bandLineFit::plan (textEnd, avail, markerX, markerW, ellW, marksW, qRound (x0 + line.cursorToX (0)));
  if (!p.elide) return f;
  // il taglio cade fra due caratteri, mai a meta'
  int cut = line.xToCursor (p.cutX - x0, QTextLine::CursorBetweenCharacters);
  while (cut > 0 && x0 + line.cursorToX (cut) > p.cutX + 0.5) --cut;
  int const cutX = qRound (x0 + line.cursorToX (cut));
  int const shift = p.cutX - cutX;
  f.elided = true;
  f.cutX = cutX;
  f.cutAt = cut;
  f.ellW = ellW;
  f.markerAt = marker;
  f.markerW = markerW;
  f.markerX = p.markerX >= 0 ? p.markerX - shift : -1;
  f.marksX = p.marksX - shift;
  return f;
}

bool DisplayText::viewportEvent (QEvent * e)
{
  if (e->type () == QEvent::ToolTip)
    {
      auto * he = static_cast<QHelpEvent *> (e);
      auto const b = cursorForPosition (he->pos ()).block ();
      // IC8TEM-Claude (11/12, IC8TEM: «puoi far comparire un fumetto quando metti questo simbolo nelle decodifiche?»,
      // segnalazione di IK0NHT con «CQ EO35UARL  UR ⚠» grigia): il triangolo delle reti N2 (FT8/FT4) e N5 (modi MS a
      // testo) non diceva cosa vuol dire. Il segno della riga (bit 64 = N2, 128 = N5 nello stato del blocco, scritto in
      // displayDecodedText) sceglie il fumetto; compare con il mouse sopra il ⚠ (o a destra, fino al bordo)
      int const st = b.userState ();
      int const warnAt = b.text ().lastIndexOf (QChar (0x26A0));
      QString warn;
      if (st > 0 && warnAt >= 0)
        {
          if (st & 64)
            warn = tr ("⚠ Doubtful decode: the false-decode check (N2) thinks this line is probably false "
                       "(signal, time offset, callsign, country or locator do not add up). It is only marked, never "
                       "removed: check it before answering. If the station is heard again, the check learns it was real.");
          else if (st & 128)
            warn = tr ("⚠ Suspect line: in the meteor scatter text modes (no error check) a line with fewer than two "
                       "callsigns is often noise. It is only marked, never removed: check it before answering.");
          // voce 840: puo' stare insieme al segno della N2
          if (st & 256)
            {
              if (!warn.isEmpty ()) warn += QStringLiteral ("\n\n");
              warn += tr ("⚠ locator?: this locator is far from the country of the callsign, so the line is probably a "
                          "false decode. It is only marked, never removed: it does not count as a new grid, it is not "
                          "sent to PSK Reporter and nothing answers it automatically. You can still answer with a "
                          "click. If the station is heard again with the same locator, the mark goes away.");
            }
        }
      // IC8TEM-Claude (28/12, voce 799, idea vista in Signal DX di K9CJS): sopra un mittente «<...>» il fumetto dice chi c'e' forse
      // dietro (NbmHashGuess.hpp). Solo testo del fumetto: riga, DX Call, messaggi e log non cambiano
      int const hashAt = nbm::hashguess::senderPosition (b.text ());
      if (hashAt >= 0)
        {
          QTextCursor c {b};
          c.setPosition (b.position () + hashAt);
          int const left = cursorRect (c).left ();
          c.setPosition (b.position () + hashAt + nbm::hashguess::unresolved ().size ());
          QRect const r = cursorRect (c);
          QRect const area {QPoint {left - 2, r.top ()}, QPoint {r.left () + 2, r.bottom ()}};
          if (area.contains (he->pos ()))
            {
              QStringList lines;
              auto first = b;
              int at = 0;
              while (at < nbm::hashguess::kMaxLines && first.previous ().isValid ()) {first = first.previous (); ++at;}
              for (auto x = first; x.isValid () && lines.size () <= at + nbm::hashguess::kMaxLines; x = x.next ()) lines << x.text ();
              auto const g = nbm::hashguess::guess (lines, at);
              auto const text = g.call.isEmpty ()
                ? tr ("<...> is a long callsign not heard in full yet. From the frequency it is not possible to say who it is.")
                : tr ("<...> may be %1, heard in full on %2 Hz at %3. Only a hint from the frequency: it is never used to call or to log.")
                    .arg (g.call).arg (g.hz).arg (QTime {0, 0}.addSecs (g.secs).toString (QStringLiteral ("HH:mm:ss")));
              QToolTip::showText (he->globalPos (), "<qt>" + text.toHtmlEscaped () + "</qt>", viewport (), area);
              return true;
            }
        }
      // voce 109: sopra una riga tagliata il fumetto mostra la riga intera (e la spiegazione del ⚠, che puo' essere
      // fuori dal taglio)
      if (m_nbmElide && nbmRowFit (b).elided)
        {
          QToolTip::showText (he->globalPos (), warn.isEmpty () ? b.text ().simplified ()
                              : "<qt><nobr>" + b.text ().simplified ().toHtmlEscaped () + "</nobr><br><br>" + warn.toHtmlEscaped () + "</qt>", viewport ());
          return true;
        }
      if (!warn.isEmpty ())
        {
          QTextCursor c {b};
          c.setPosition (b.position () + warnAt);
          QRect const r = cursorRect (c);
          QRect const area {QPoint {r.left () - 8, r.top ()}, QPoint {viewport ()->width (), r.bottom ()}};
          if (area.contains (he->pos ()))
            {
              // <qt>: testo ricco, cosi' il fumetto va a capo invece di essere una riga lunghissima
              QToolTip::showText (he->globalPos (), "<qt>" + warn.toHtmlEscaped () + "</qt>", viewport (), area);
              return true;
            }
        }
    }
  return QTextEdit::viewportEvent (e);
}

// IC8TEM-Claude (24/12, voce 740, idea D): altezza fissa della riga; lo spazio in meno e' quello fra una riga e l'altra
static QTextBlockFormat nbmTightFormat (QFont const& font)
{
  QTextBlockFormat f;
  f.setLineHeight (nbm::smallmore::tightLine (QFontMetrics {font}.lineSpacing ()), QTextBlockFormat::FixedHeight);
  return f;
}

// IC8TEM-Claude (30/12, voce 853, IZ7NLJ): i nominativi fra < > un punto piu' piccoli. Le righe che stanno nella colonna del pallino
// lo tengono li' (lo spazio risparmiato si rimette appena prima); in quelle piu' lunghe il pallino torna indietro e il paese si legge
// di piu'. Il testo della riga non cambia: doppio clic, log e replay leggono sempre lo stesso
void DisplayText::nbmSmallHashRow (QTextBlock const& block)
{
  QString const t = block.text ();
  int from = t.indexOf (QLatin1Char ('<'));
  if (from < 0) return;
  QFont small {char_font_};
  if (char_font_.pointSizeF () > 0) small.setPointSizeF (qMax (6., char_font_.pointSizeF () - 1.));
  else small.setPixelSize (qMax (8, char_font_.pixelSize () - 1));
  QTextCharFormat f;
  if (small.pointSizeF () > 0) f.setFontPointSize (small.pointSizeF ());
  else f.setProperty (QTextFormat::FontPixelSize, small.pixelSize ());
  QFontMetricsF const big {char_font_, viewport ()}, little {small, viewport ()};
  QTextCursor c {document ()};
  qreal saved = 0;
  while (from >= 0)
    {
      int const to = t.indexOf (QLatin1Char ('>'), from);
      if (to < 0) break;
      auto const call = t.mid (from, to + 1 - from);
      if (!call.contains (QLatin1Char (' ')))
        {
          c.setPosition (block.position () + from);
          c.setPosition (block.position () + to + 1, QTextCursor::KeepAnchor);
          c.mergeCharFormat (f);
          if (!document ()->property ("nbmSmallHash").toBool ()) document ()->setProperty ("nbmSmallHash", true);   // per nbmPutLines
          saved += big.horizontalAdvance (call) - little.horizontalAdvance (call);
        }
      from = t.indexOf (QLatin1Char ('<'), from + 1);
    }
  int const marker = block.blockFormat ().hasProperty (kNbmMarkerProperty) ? block.blockFormat ().property (kNbmMarkerProperty).toInt () : -1;
  if (marker < 1 || marker >= t.size ()) return;
  qreal const back = saved - qMax (0, marker - nbmMarkerColumn) * big.horizontalAdvance (QLatin1Char (' '));
  if (back < 0.5) return;
  QTextCharFormat gap;
  gap.setFontLetterSpacingType (QFont::AbsoluteSpacing);
  gap.setFontLetterSpacing (back);
  c.setPosition (block.position () + marker - 1);
  c.setPosition (block.position () + marker, QTextCursor::KeepAnchor);
  c.mergeCharFormat (gap);
}

void DisplayText::nbmSmallHashRows ()
{
  QTextCharFormat plain;
  if (char_font_.pointSizeF () > 0) plain.setFontPointSize (char_font_.pointSizeF ());
  else plain.setProperty (QTextFormat::FontPixelSize, char_font_.pixelSize ());
  plain.setFontLetterSpacingType (QFont::PercentageSpacing);
  plain.setFontLetterSpacing (100);
  QTextCursor c {document ()};
  c.beginEditBlock ();
  for (auto b = document ()->begin (); b.isValid (); b = b.next ())
    {
      if (!b.text ().contains (QLatin1Char ('<'))) continue;
      c.setPosition (b.position ());
      c.setPosition (b.position () + b.length () - 1, QTextCursor::KeepAnchor);
      c.mergeCharFormat (plain);
      if (s_nbmSmallHash) nbmSmallHashRow (b);
    }
  c.endEditBlock ();
  document ()->setProperty ("nbmSmallHash", s_nbmSmallHash);
}

void DisplayText::nbmLineHeights ()
{
  bool const live = !stickyScrollEnabled () || following_live_activity_;
  auto * const bar = verticalScrollBar ();
  auto const anchor = cursorForPosition (QPoint {1, 1});
  int const offset = cursorRect (anchor).top ();
  QTextCursor cursor {document ()};
  cursor.select (QTextCursor::Document);
  if (s_nbmTightLines) cursor.mergeBlockFormat (nbmTightFormat (char_font_));
  else
    {
      QTextBlockFormat f;
      f.setLineHeight (0, QTextBlockFormat::SingleHeight);
      cursor.mergeBlockFormat (f);
    }
  nbmFitWholeLines ();
  if (live) bar->setValue (decodesFromTop () ? bar->minimum () : bar->maximum ());
  else bar->setValue (bar->value () + cursorRect (anchor).top () - offset);   // chi rilegge resta sulla stessa riga
}

void DisplayText::setContentFont(QFont const& font)
{
  auto const preserve_view = stickyScrollEnabled () && !following_live_activity_;
  QTextCursor view_anchor;
  int anchor_offset {0};
  if (preserve_view)
    {
      view_anchor = cursorForPosition (QPoint {1, 1});
      anchor_offset = cursorRect (view_anchor).top ();
    }

  char_font_ = font;
  QTextCursor cursor {document ()};
  cursor.select (QTextCursor::Document);
  cursor.beginEditBlock ();
  // IC8TEM-Claude (23/12, voce 720): solo il carattere. Con cursor.charFormat () andava su tutto il testo anche il colore dell'ultima
  // riga: nel tema Notte, dopo una riga scritta in nero, un cambio di modo faceva nere su scuro tutte le altre
  QTextCharFormat char_format;
  char_format.setFont (char_font_);
  cursor.mergeCharFormat (char_format);
  if (s_nbmTightLines) cursor.mergeBlockFormat (nbmTightFormat (char_font_));   // voce 740: l'altezza segue il carattere
  if (s_nbmSmallHash) nbmSmallHashRows ();   // voce 853
  cursor.clearSelection ();
  cursor.movePosition (QTextCursor::End);

  // position so viewport scrolled to left
  cursor.movePosition (QTextCursor::Up);
  cursor.movePosition (QTextCursor::StartOfLine);
  cursor.endEditBlock ();

  auto * vertical_scroll_bar = verticalScrollBar ();
  if (!stickyScrollEnabled () || following_live_activity_)
    {
      if (!decodesFromTop ())
        {
          setTextCursor (cursor);
          ensureCursorVisible ();
        }
      if (stickyScrollEnabled ())
        {
          live_scroll_position_ = vertical_scroll_bar->value ();
        }
    }
  else
    {
      vertical_scroll_bar->setValue (vertical_scroll_bar->value ()
                                     + cursorRect (view_anchor).top () - anchor_offset);
      if (!decodesFromTop ())
        {
          live_scroll_position_ = vertical_scroll_bar->maximum ();
        }
    }
  nbmScrollLeft ();
  updateReturnToLiveButton ();
}

// IC8TEM-Claude (7/12, stile JTDX): le righe compattate (un solo spazio fra dB e DT e dopo il segno del modo) si
// rileggono nelle colonne di WSJT-X, cosi' doppio clic e menu del tasto destro le capiscono come prima
QString DisplayText::nbmLineText (QTextBlock const& block)
{
  auto const t = block.text ();
  return nbm::jtdxLine::expand (t, block.blockFormat ().property (kNbmCompactProperty).toInt ());
}

// IC8TEM-Claude (22/12, voce 646): la riga grigia della a priori «id» (due righi, se e' una riga doppia) esce dal pannello. I
// segni e il formato della riga accanto si salvano (vedi nbmSaveMarks) e, se l'operatore legge piu' in alto, la vista sta ferma
bool DisplayText::nbmRemoveHeldRow (quint64 id)
{
  auto last = document ()->lastBlock ();
  while (last.isValid () && nbmHeldRow (last) != id) last = last.previous ();
  if (!id || !last.isValid ()) return false;
  auto first = last;
  while (first.previous ().isValid () && nbmHeldRow (first.previous ()) == id) first = first.previous ();

  // con «Nuovo periodo in alto» la vista comincia dal periodo in corso: tolta una riga dei periodi prima, resta dov'e'
  auto const preserve_view = decodesFromTop () || (stickyScrollEnabled () && !following_live_activity_);
  QTextCursor view_anchor;
  int anchor_offset {0};
  if (preserve_view)
    {
      view_anchor = cursorForPosition (QPoint {1, 1});
      anchor_offset = cursorRect (view_anchor).top ();
    }

  auto const above = first.previous ();
  auto const kept = above.isValid () ? above : last.next ();   // la riga che resta quando Qt unisce i blocchi
  auto const marks = nbmSaveMarks (kept);
  auto const format = kept.isValid () ? kept.blockFormat () : QTextBlockFormat {};
  QTextCursor c {document ()};
  c.beginEditBlock ();
  c.setPosition (above.isValid () ? first.position () - 1 : first.position ());
  c.setPosition (!above.isValid () && kept.isValid () ? kept.position () : last.position () + last.length () - 1, QTextCursor::KeepAnchor);
  c.removeSelectedText ();
  c.setBlockFormat (format);
  c.endEditBlock ();
  if (marks.valid) nbmRestoreMarks (c.block (), marks);
  else c.block ().setUserState (-1);
  if (preserve_view)
    verticalScrollBar ()->setValue (verticalScrollBar ()->value () + cursorRect (view_anchor).top () - anchor_offset);
  return true;
}

// IC8TEM-Claude (7/12, IC8TEM: «in msk144 i ping che rilevi col metodo wsjt-x li voglio vedere subito»): le righe
// di WSJT-X si mostrano appena decodificate col segno (W); quando MSHV (che decodifica il periodo dopo) trova lo
// stesso ping, il segno della riga gia' scritta diventa (WM), senza una seconda riga. Si cercano le ultime e le
// prime righe (anche con le decodifiche dall'alto).
bool DisplayText::nbmUpgradeSourceMark (QString const& hms, QString const& msg)
{
  auto const tryBlock = [&] (QTextBlock const& b) {
      auto const t = b.text ();
      if (!t.startsWith (hms) || !t.contains (msg)) return false;
      // IC8TEM-Claude (8/12): anche (M) -> (WM), quando MSHV ha stampato per primo
      int const atW = t.lastIndexOf (QStringLiteral ("(W)"));
      int const at = atW >= 0 ? atW : t.lastIndexOf (QStringLiteral ("(M)"));
      if (at < 0) return false;
      QTextCursor c {b};
      c.setPosition (b.position () + at + 1);
      c.setPosition (b.position () + at + 2, QTextCursor::KeepAnchor);
      auto const before = t.trimmed ();
      c.insertText (QStringLiteral ("WM"));
      m_nbmCallsMe.retext (before, b.text ().trimmed ());   // voce 8: la striscia segue il segno (WM)
      return true;
    };
  int n = 0;
  for (auto b = document ()->lastBlock (); b.isValid () && n < 300; b = b.previous (), ++n)
    if (tryBlock (b)) return true;
  n = 0;
  for (auto b = document ()->firstBlock (); b.isValid () && n < 300; b = b.next (), ++n)
    if (tryBlock (b)) return true;
  return false;
}

// IC8TEM-Claude (16/12, voce 450, IC8TEM: «Strada 1 subito»): segno del doppio ascolto SDR + radio, a scelta
// (NBM/Sdr/DivMarks). Va in fondo alla riga della radio gia' scritta, dopo lo spazio non separabile: DecodedText
// scarta tutto quello che lo segue (`string_.left (indexOf (Nbsp))`), quindi doppio clic, risposta e log non cambiano.
// Una volta sola per riga.
// IC8TEM-Claude (17/12, voce 457, verifica 451 R3-8): si cerca solo dal fondo (al massimo 300 righe) e ci si ferma alla
// prima riga piu' vecchia di un minuto: prima anche le prime 300 righe, cioe' 600 copie di testo per segno e per
// finestra (nella finestra RX la riga quasi mai c'e'), e una riga vecchia di un altro giorno poteva prendere il segno.
bool DisplayText::nbmAppendLineMark (QString const& hms, QString const& msg, QString const& mark)
{
  if (hms.trimmed ().isEmpty () || msg.trimmed ().isEmpty () || mark.isEmpty ()) return false;
  auto const tag = QStringLiteral ("[") + mark + QStringLiteral ("]");
  auto const tryBlock = [&] (QTextBlock const& b) {
      auto const t = b.text ();
      if (!t.startsWith (hms) || !t.contains (msg)) return false;
      if (t.contains (QStringLiteral ("[S+R")) || t.endsWith (QStringLiteral ("[R]"))) return true;   // gia' segnata
      QTextCursor c {b};
      c.movePosition (QTextCursor::EndOfBlock);
      auto const before = t.trimmed ();
      c.insertText ((t.contains (QChar::Nbsp) ? QStringLiteral (" ") : QString {QChar::Nbsp}) + tag);
      m_nbmCallsMe.retext (before, b.text ().trimmed ());
      return true;
    };
  int n = 0;
  for (auto b = document ()->lastBlock (); b.isValid () && n < 300; b = b.previous (), ++n)
    {
      if (tryBlock (b)) return true;
      if (nbm::linetime::olderThan (b.text (), hms, 60)) return false;   // 60 s: righe tardive fuori ordine
    }
  return false;
}

void DisplayText::captureClick (QMouseEvent const * event)
{
  auto cursor = cursorForPosition (event->pos ());
  pressed_line_ = nbmLineText (cursor.block ());
  setProperty (kOtherProfile, nbmOfOtherProfile (cursor.block ()));
  auto click_position = cursor.position () - cursor.block ().position ();
  if (int const mask = cursor.block ().blockFormat ().property (kNbmCompactProperty).toInt ())
    {
      int const p = nbm::jtdxLine::padding (cursor.block ().text ());
      if ((mask & 1) && click_position >= 8 + p) ++click_position;    // spazio rimesso prima del DT
      if ((mask & 2) && click_position >= 21 + p) ++click_position;   // spazio rimesso dopo il segno del modo
      click_position = std::min (click_position, int (pressed_line_.size ()));
    }
  cursor.select (QTextCursor::WordUnderCursor);
  pressed_word_ = cursor.selectedText ();
  auto token_start = click_position;
  auto token_end = click_position;
  while (token_start > 0 && !pressed_line_.at (token_start - 1).isSpace ())
    {
      --token_start;
    }
  while (token_end < pressed_line_.size () && !pressed_line_.at (token_end).isSpace ())
    {
      ++token_end;
    }
  pressed_token_ = pressed_line_.mid (token_start, token_end - token_start);
  pressed_button_ = event->button ();
  click_state_ = ClickState::Captured;
}

void DisplayText::mousePressEvent (QMouseEvent * event)
{
  captureClick (event);
  QTextEdit::mousePressEvent (event);
  nbmScrollLeft ();   // voce 132: il cursore messo vicino al bordo destro faceva scorrere la vista
}

// voce 132: anche la selezione trascinata verso destra fa scorrere la vista; al rilascio torna a sinistra
void DisplayText::mouseReleaseEvent (QMouseEvent * event)
{
  QTextEdit::mouseReleaseEvent (event);
  nbmScrollLeft ();
}

void DisplayText::mouseDoubleClickEvent (QMouseEvent * event)
{
  if (click_state_ == ClickState::Canceled)
    {
      pressed_button_ = Qt::NoButton;
      click_state_ = ClickState::None;
      return;
    }

  if (click_state_ == ClickState::None || pressed_button_ != event->button ())
    {
      captureClick (event);
    }

  auto const line = pressed_line_;
  auto const word = pressed_word_;
  pressed_button_ = Qt::NoButton;
  click_state_ = ClickState::None;
  auto const token = pressed_token_;
  bool const other = property (kOtherProfile).toBool ();   // voce 650: Alt = solo il nominativo, TX spenta
  Q_EMIT selectCallsign (line, word, other ? Qt::KeyboardModifiers {Qt::AltModifier} : event->modifiers (), token);
  if (other)
    QToolTip::showText (event->globalPos ()
                        , tr ("This line is from the profile used before: only the callsign is taken, nothing is transmitted."), this);
  nbmScrollLeft ();   // voce 132: la selezione della parola poteva portare la vista a destra
}

void DisplayText::insertLineSpacer(QString const& line)
{
  insertText (line, "#d3d3d3");
}

// IC8TEM-Claude (22/12, voce 650): si passa il documento e non il testo: i segni di fine riga e il pallino stanno nello stato e
// nei dati dei blocchi, che una copia del testo perde; e mille righe si spostano in un istante anche su un PC vecchio
QTextDocument * DisplayText::nbmTakeLines (int maxLines)
{
  auto * lines = document ();
  if (lines->isEmpty ()) return nullptr;
  lines->setMaximumBlockCount (qMax (1, maxLines));   // via le piu' vecchie, in una volta
  m_nbmLastBySender.clear ();                         // cursori del documento ceduto
  m_nbmLastTxLines.clear ();
  lines->documentLayout ()->setPaintDevice (nullptr);  // era la vista di questo pannello, che sta per sparire
  lines->setProperty ("nbmBase", palette ().base ().color ());
  lines->setParent (nullptr);
  setDocument (new QTextDocument {this});
  document ()->setMaximumBlockCount (s_nbmMaxLines);
  return lines;
}

// profili con un tema diverso (scuro e chiaro): il testo senza sfondo colorato che sul fondo nuovo non si leggerebbe prende il
// colore del testo del pannello, con la stessa soglia di insertText
void DisplayText::nbmReadableOn (QColor const& oldBase)
{
  auto const base = palette ().base ().color ();
  if (!oldBase.isValid () || oldBase == base) return;
  auto const luma = [] (QColor const& c) {return 0.299 * c.redF () + 0.587 * c.greenF () + 0.114 * c.blueF ();};
  QTextCursor cursor {document ()};
  cursor.beginEditBlock ();
  for (auto b = document ()->begin (); b.isValid (); b = b.next ())
    {
      if (b.blockFormat ().hasProperty (QTextFormat::BackgroundBrush)) continue;
      QVector<QPair<int, int>> spans;   // prima si cercano, poi si cambiano: il cambio rifa' i frammenti
      for (auto i = b.begin (); !i.atEnd (); ++i)
        {
          auto const f = i.fragment ().charFormat ();
          if (f.hasProperty (QTextFormat::ForegroundBrush) && !f.hasProperty (QTextFormat::BackgroundBrush)
              && qAbs (luma (f.foreground ().color ()) - luma (base)) < 0.25)
            spans << qMakePair (i.fragment ().position (), i.fragment ().length ());
        }
      for (auto const& s : spans)
        {
          cursor.setPosition (s.first);
          cursor.setPosition (s.first + s.second, QTextCursor::KeepAnchor);
          QTextCharFormat f;
          f.setForeground (palette ().text ().color ());
          cursor.mergeCharFormat (f);
        }
    }
  cursor.endEditBlock ();
}

int DisplayText::nbmPutLines (QTextDocument * lines, QString const& separator)
{
  if (!lines) return 0;
  int const rows = lines->blockCount ();
  auto * mine = document ();
  if (!mine->isEmpty ())   // righe gia' scritte dalla finestra nuova: in fondo, sono le piu' nuove
    {
      QTextCursor from {mine};
      from.select (QTextCursor::Document);
      QTextCursor to {lines};
      to.movePosition (QTextCursor::End);
      to.insertBlock ();
      to.insertFragment (from.selection ());
    }
  auto const lastText = lines->lastBlock ().begin ();
  auto const before = lastText.atEnd () ? char_font_ : lastText.fragment ().charFormat ().font ();
  lines->setDefaultFont (mine->defaultFont ());
  lines->setDocumentMargin (mine->documentMargin ());
  lines->setParent (this);
  m_nbmLastBySender.clear ();
  setDocument (lines);   // elimina il documento vuoto di prima, se era del pannello
  lines->setUndoRedoEnabled (false);
  lines->documentLayout ()->setPaintDevice (viewport ());
  lines->setMaximumBlockCount (s_nbmMaxLines);
  // il profilo nuovo puo' avere un altro carattere; se e' lo stesso non si tocca (il grassetto delle righe resta)
  if (before.family () != char_font_.family () || before.pointSizeF () != char_font_.pointSizeF ()) setContentFont (char_font_);
  else if (s_nbmTightLines) nbmLineHeights ();   // voce 740
  if (lines->property ("nbmSmallHash").toBool () != s_nbmSmallHash) nbmSmallHashRows ();   // voce 853: altra scelta nel profilo nuovo
  nbmReadableOn (lines->property ("nbmBase").value<QColor> ());
  following_live_activity_ = true;
  if (!separator.isEmpty ())
    {
      insertLineSpacer (separator);
      document ()->lastBlock ().setUserState (nbm::fullprof::kProfileLine);
    }
  nbmFitWholeLines ();
  live_scroll_position_ = verticalScrollBar ()->maximum ();
  scrollToLiveActivity ();
  nbmScrollLeft ();
  return rows;
}

nbm::WorkedStyle& nbm::workedStyle ()
{
  static WorkedStyle style;
  return style;
}

QString& nbm::colourBand ()
{
  static QString band;
  return band;
}

QString& nbm::currentDxCall ()
{
  static QString call;
  return call;
}

namespace
{
  using Highlight = DecodeHighlightingModel::Highlight;
  using highlight_types = DecodeHighlightingModel::HighlightTypes;
  Highlight set_colours (Configuration const * config, QColor * bg, QColor * fg, highlight_types const& types)
  {
    if (config)
      {
        // NBMODES: l'utente LoTW non colora la riga (solo pallino a destra)
        highlight_types filtered;
        for (auto t : types) if (t != Highlight::LotW) filtered.push_back (t);
        auto const resolved = DecodeHighlightingModel::resolve_colors (
          config->decode_highlighting_for_band (nbm::colourBand ()).items (), filtered, *bg, *fg);
        *bg = resolved.background_;
        *fg = resolved.foreground_;
        return resolved.type_;
      }
    return Highlight::CQ;
  }
}

void DisplayText::insertText(QString const& text, QColor bg, QColor fg
                             , QString const& call1, QString const& call2, QTextCursor::MoveOperation location)
{
  m_nbmStripHold = true;   // voce 834: una volta sola, in fondo a questa funzione
  // IC8TEM-Claude (8/12, IC8TEM: schermo compatto con «32 decodifiche (0 mostrate)» e il pannello pieno di righe
  // grigie): il separatore del periodo si scrive prima di sapere se le righe saranno nascoste (CQ, gia' lavorati,
  // filtri). Se l'ultima riga e' gia' un separatore, cioe' il periodo prima non ha mostrato niente, il nuovo la sostituisce.
  if (location == QTextCursor::End && text.startsWith (QLatin1String ("---")))
    {
      auto const last = document ()->lastBlock ();
      if (last.text ().startsWith (QLatin1String ("---")))
        {
          auto const above = nbmSaveMarks (last.previous ());
          QTextCursor c {last};
          c.select (QTextCursor::BlockUnderCursor);   // con il ritorno a capo prima, se c'e'
          c.removeSelectedText ();
          if (above.valid) nbmRestoreMarks (document ()->lastBlock (), above);
        }
    }
  auto const preserve_view = stickyScrollEnabled () && !following_live_activity_;
  QTextCursor view_anchor;
  int anchor_offset {0};
  if (preserve_view)
    {
      view_anchor = cursorForPosition (QPoint {1, 1});
      anchor_offset = cursorRect (view_anchor).top ();
    }

  auto cursor = textCursor ();
  cursor.movePosition (location);
  auto block_format = cursor.blockFormat ();
  auto format = cursor.blockCharFormat ();
  format.setFont (char_font_);
  format.clearBackground ();
  block_format.clearBackground ();
  if (s_nbmTightLines) block_format.merge (nbmTightFormat (char_font_));   // voce 740
  // IC8TEM-Claude (8/12, IC8TEM: immagine di JTDX 2.2.160 rc9, «copia questo come impilaggio delle righe, dei
  // caratteri e dei colori»): nelle righe stile JTDX lo sfondo copre la riga solo fino al carattere di controllo;
  // carattere di controllo e paese restano sul fondo del pannello. Le altre righe colorano tutto il blocco.
  bool const nbmRowUpToMarker = m_nbmMarkerAt > 0 && bg.isValid ();
  if (bg.isValid () && !nbmRowUpToMarker)
    {
      block_format.setBackground (bg);
    }
  format.clearForeground ();
  auto const luma = [] (QColor const& c) {return 0.299 * c.redF () + 0.587 * c.greenF () + 0.114 * c.blueF ();};
  // IC8TEM-Claude (8/12, IC8TEM: «ho problemi a far vedere le decodifiche in testo nero quando ci sono i colori»):
  // riga con sfondo colorato. Senza un colore del testo proprio prendeva il testo del pannello, che dopo il
  // passaggio dal tema scuro al «Chiaro» poteva restare bianco: bianco su arancio o giallo. Ora, come JTDX, il
  // testo segue lo sfondo della riga: nero sugli sfondi chiari, bianco su quelli scuri. Un colore del testo
  // scelto (mio nominativo, CQ) resta se si legge bene sullo sfondo (differenza di luminosita' almeno 0.4).
  if (bg.isValid () && (!fg.isValid () || qAbs (luma (fg) - luma (bg)) < 0.4))
    {
      fg = luma (bg) < 0.5 ? QColor {Qt::white} : QColor {Qt::black};
    }
  // IC8TEM-Claude (4/12): testo mai invisibile. I colori scuri (Notte/Nero) hanno il testo bianco senza
  // sfondo per CQ/73; se il pannello e' chiaro (tema chiaro, o tema non ancora applicato al primo
  // avvio) la riga spariva bianco su bianco. Se il testo non si distingue dallo sfondo effettivo
  // si usa il colore del testo del pannello, o nero/bianco secondo lo sfondo.
  if (fg.isValid ())
    {
      QColor const back = bg.isValid () ? bg : palette ().base ().color ();
      if (qAbs (luma (fg) - luma (back)) < 0.25)
        {
          QColor const text = palette ().text ().color ();
          fg = qAbs (luma (text) - luma (back)) >= 0.25 ? text
             : (luma (back) < 0.5 ? QColor {Qt::white} : QColor {Qt::black});
        }
    }
  // IC8TEM-Claude (16/12, IC8TEM: «mi serve una evidenziazione in corsivo maiuscolo ed un colore a scelta dell'utente,
  // così come avviene nel listato di jtdx»): riga che corrisponde alle liste nominativi / locatori / paesi della vista
  // JTDX. Il colore scelto vale anche sulle righe con lo sfondo colorato (CQ), tranne quando sullo sfondo non si
  // leggerebbe: li' resta il colore di prima, e la riga e' comunque in corsivo maiuscolo
  // revisione: la riga rossa «mi chiama» (voce 442) vince e non si tocca; il colore scelto si usa solo se si legge
  // (differenza di luminosita' 0.4 sugli sfondi colorati, 0.25 sul fondo del pannello, come sopra)
  bool const nbmHlRow = m_nbmHlColor.isValid () && !m_nbmToMeRow;
  if (nbmHlRow)
    {
      QColor const back = bg.isValid () ? bg : palette ().base ().color ();
      double const need = bg.isValid () ? 0.4 : 0.25;
      // revisione 1: sui temi scuri (Notte, Nero) il viola di serie non arrivava alla soglia e si perdeva. Ora il colore
      // scelto si schiarisce sui fondi scuri (si scurisce sui chiari) finche' si legge: resta della stessa tinta
      QColor hc = m_nbmHlColor;
      for (int i = 0; i < 8 && qAbs (luma (hc) - luma (back)) < need; ++i)
        hc = luma (back) < 0.5 ? hc.lighter (125) : hc.darker (125);
      if (qAbs (luma (hc) - luma (back)) >= need) fg = hc;
      format.setFontItalic (true);
      format.setFontCapitalization (QFont::AllUppercase);
    }
  if (fg.isValid ())
    {
      format.setForeground (fg);
    }
  // NBMODES: barrato / sottolineato / grassetto decisi da displayDecodedText per questa riga
  format.setFontStrikeOut (m_nbmStrike);
  int const pskMark = nbm::workedStyle ().pskMark;
  if (m_nbmPskUnderline && pskMark == 1) m_nbmBlockMark |= 1;
  if (m_nbmPskUnderline && pskMark == 2) m_nbmBlockMark |= 2;
  if (m_nbmMarkColor.isValid ()) m_nbmBlockMark |= 32;   // IC8TEM-Claude (4/12, C13): segno «altri messaggi»
  bool const pskLine = m_nbmPskUnderline && pskMark == 0;
  format.setFontUnderline (m_nbmUnderline || pskLine);
  if (pskLine)
    {
      format.setUnderlineStyle (QTextCharFormat::SingleUnderline);
      format.setUnderlineColor (QColor {0xff, 0xc8, 0x00});   // giallo PSKReporter
    }
  format.setFontWeight (m_nbmBold ? QFont::Bold : char_font_.weight ());
  m_nbmStrike = m_nbmUnderline = m_nbmBold = m_nbmPskUnderline = false;
  m_nbmHlColor = QColor {};
  int const blockMark = m_nbmBlockMark;
  m_nbmBlockMark = 0;
  auto const markColor = m_nbmMarkColor;
  bool const toMeRow = m_nbmToMeRow;   // voce 442: sul rosso di «mi chiama» nessuna evidenza di nominativo
  m_nbmToMeRow = false;
  m_nbmMarkColor = QColor {};
  // IC8TEM-Claude (12/12, voce 390 C2, IC8TEM: «C1 C2 C3 C4 D1 D3»): una riga fa fino a 7 modifiche del documento
  // (blocco, testo a pezzi, colori del paese, dello sfondo e del pallino, proprieta' del blocco) e senza un blocco
  // di modifica ognuna ridisponeva subito la riga (misura dei caratteri, la parte piu' cara su Win7). Con
  // beginEditBlock/endEditBlock la riga si dispone una volta sola; endEditBlock sta prima di StartOfLine e dello
  // scorrimento, che hanno bisogno della disposizione gia' fatta. Il blocco vale per tutti i cursori del documento.
  cursor.beginEditBlock ();
  if (cursor.position ())
    {
      cursor.insertBlock (block_format, format);
    }
  else
    {
      cursor.setBlockFormat (block_format);
      cursor.setBlockCharFormat (format);
    }
  cursor.block ().setUserState (blockMark ? blockMark : -1);
  // nullptr toglie un colore rimasto sul primo blocco riusato (documento vuoto)
  cursor.block ().setUserData ((blockMark & 32) ? new NbmMarkData {markColor} : nullptr);

  int text_index {0};
  auto temp_format = format;
  if (call1.size ())
    {
      auto call_index = text.indexOf (call1);
      if (call_index != -1) // sanity check
        {
          auto pos = highlighted_calls_.find (call1);
          if (!toMeRow && pos != highlighted_calls_.end ())
            {
              cursor.insertText(text.left (call_index));
              if (pos.value ().first.isValid ())
                {
                  temp_format.setBackground (pos.value ().first);
                }
              if (pos.value ().second.isValid ())
                {
                  temp_format.setForeground (pos.value ().second);
                }
              cursor.insertText(text.mid (call_index, call1.size ()), temp_format);
              text_index = call_index + call1.size ();
            }
        }
    }
  if (call2.size ())
    {
      auto call_index = text.indexOf (call2, text_index);
      if (call_index != -1) // sanity check
        {
          auto pos = highlighted_calls_.find (call2);
          if (!toMeRow && pos != highlighted_calls_.end ())
            {
              temp_format = format;
              cursor.insertText(text.mid (text_index, call_index - text_index), format);
              if (pos.value ().first.isValid ())
                {
                  temp_format.setBackground (pos.value ().first);
                }
              if (pos.value ().second.isValid ())
                {
                  temp_format.setForeground (pos.value ().second);
                }
              cursor.insertText(text.mid (call_index, call2.size ()), temp_format);
              text_index = call_index + call2.size ();
            }
        }
    }
  cursor.insertText(text.mid (text_index), format);
  {
    auto bf = cursor.blockFormat ();
    if (toMeRow) bf.setProperty (kNbmToMeProperty, true);
    else bf.clearProperty (kNbmToMeProperty);
    if (m_nbmHeldId) bf.setProperty (kNbmHeldProperty, m_nbmHeldId);   // voce 646; altrimenti la erediterebbe dalla riga sopra
    else bf.clearProperty (kNbmHeldProperty);
    // idem: sotto una riga FT8 una WSPR, MSK144, SuperFox o doppia si rileggeva con uno spazio in piu' (replay UDP, doppio clic)
    if (!m_nbmCompact) bf.clearProperty (kNbmCompactProperty);
    if (bf != cursor.blockFormat ()) cursor.setBlockFormat (bf);
  }
  // IC8TEM-Claude (7/12, stile JTDX): carattere di controllo col colore della notifica e riga compattata
  if (m_nbmMarkerAt >= 0 || m_nbmCompact)
    {
      auto block = cursor.block ();
      if (m_nbmCompact)
        {
          QTextCursor bc {block};
          auto bf = block.blockFormat ();
          bf.setProperty (kNbmCompactProperty, m_nbmCompact);
          bc.setBlockFormat (bf);
        }
      // IC8TEM-Claude (23/12, voce 722): dopo il segno non c'e' lo sfondo della riga, ma il testo aveva ancora il colore scelto
      // per quello sfondo. Col tema Notte, nelle righe rosse «mi chiama», il paese era nero su blu scuro
      if (nbmRowUpToMarker && fg.isValid () && qAbs (luma (fg) - luma (palette ().base ().color ())) < 0.25)
        {
          int const from = m_nbmMarkerAt + (m_nbmMarkerBg.isValid () ? 1 : 0);
          if (from < block.length () - 1)
            {
              QTextCursor pc {block};
              pc.setPosition (block.position () + from);
              pc.setPosition (block.position () + block.length () - 1, QTextCursor::KeepAnchor);
              QTextCharFormat pf;
              pf.setForeground (palette ().text ().color ());
              pc.mergeCharFormat (pf);
            }
        }
      // IC8TEM-Claude (7/12, JTDX «Show DX»): paese/prefisso nel colore «mio nominativo nel messaggio»
      // voce 441, revisione: non sulla riga evidenziata, che resta tutta in un colore
      if (!nbmHlRow && m_nbmMarkerAt >= 0 && m_nbmShowDxEnd > m_nbmMarkerAt + 1 && m_nbmShowDxEnd <= block.length () - 1)
        {
          QTextCursor dc {block};
          dc.setPosition (block.position () + m_nbmMarkerAt + 1);
          dc.setPosition (block.position () + m_nbmShowDxEnd, QTextCursor::KeepAnchor);
          QTextCharFormat df;
          df.setForeground (nbm::workedStyle ().myCallColor);
          dc.mergeCharFormat (df);
        }
      if (nbmRowUpToMarker && m_nbmMarkerAt < block.length ())
        {
          QTextCursor rc {block};
          rc.setPosition (block.position ());
          rc.setPosition (block.position () + m_nbmMarkerAt, QTextCursor::KeepAnchor);
          QTextCharFormat rf;
          rf.setBackground (bg);
          rc.mergeCharFormat (rf);
        }
      if (m_nbmMarkerAt >= 0 && m_nbmMarkerAt < block.length () - 1 && m_nbmMarkerBg.isValid ())
        {
          QTextCursor mc {block};
          mc.setPosition (block.position () + m_nbmMarkerAt);
          mc.setPosition (block.position () + m_nbmMarkerAt + 1, QTextCursor::KeepAnchor);
          QTextCharFormat mf;
          mf.setBackground (m_nbmMarkerBg);
          mc.mergeCharFormat (mf);
        }
    }
  // voce 109: dove sta il pallino (per tenerlo in vista quando la riga e' piu' larga del pannello)
  {
    auto block = cursor.block ();
    bool const had = block.blockFormat ().hasProperty (kNbmMarkerProperty);
    if (m_nbmMarkerAt >= 0 || had)
      {
        QTextCursor pc {block};
        auto bf = block.blockFormat ();
        if (m_nbmMarkerAt >= 0) bf.setProperty (kNbmMarkerProperty, m_nbmMarkerAt);
        else bf.clearProperty (kNbmMarkerProperty);
        pc.setBlockFormat (bf);
      }
  }
  if (s_nbmSmallHash) nbmSmallHashRow (cursor.block ());   // voce 853
  cursor.endEditBlock ();
  if (location == QTextCursor::End) nbmTrimInChunks ();
  m_nbmMarkerAt = -1;
  m_nbmShowDxEnd = -1;
  m_nbmCompact = 0;
  m_nbmMarkerBg = QColor {};

  // position so viewport scrolled to left
  cursor.movePosition (QTextCursor::StartOfLine);
  if ((!stickyScrollEnabled () || following_live_activity_) && !decodesFromTop ())
    {
      setTextCursor (cursor);
      ensureCursorVisible ();
    }
  document ()->setMaximumBlockCount (document ()->maximumBlockCount ());
  auto * vertical_scroll_bar = verticalScrollBar ();
  if (preserve_view)
    {
      vertical_scroll_bar->setValue (vertical_scroll_bar->value ()
                                     + cursorRect (view_anchor).top () - anchor_offset);
    }
  if (stickyScrollEnabled ())
    {
      live_scroll_position_ = vertical_scroll_bar->maximum ();
    }
  nbmScrollLeft ();
  m_nbmStripHold = false;
  updateReturnToLiveButton ();
}

// IC8TEM-Claude (22/12, voce 550): al tetto delle righe (2000 sui PC fino a 4 GB e nella x86, 5000 sugli altri) Qt
// toglieva la prima riga a ogni riga nuova, e per una modifica in cima ridisponeva tutto il documento: misurati 2,0 ms a
// riga a pannello pieno contro 0,3 a pannello mezzo vuoto (i7, 2000 righe), nel thread della finestra e proprio mentre
// arrivano le decodifiche. Ora si tolgono 200 righe in una volta: una ridisposizione ogni 200 righe. Restano sempre fra
// tetto - 200 e tetto righe. Con le decodifiche dall'alto taglia gia' new_period; con la vista ferma su righe vecchie
// si toglie una riga alla volta come prima, cosi' quello che l'operatore sta leggendo non salta.
void DisplayText::nbmTrimInChunks ()
{
  if (decodesFromTop () || (stickyScrollEnabled () && !following_live_activity_)) return;
  int const cap = document ()->maximumBlockCount ();
  if (cap <= 400 || document ()->blockCount () < cap) return;
  document ()->setMaximumBlockCount (cap - 200);
  document ()->setMaximumBlockCount (cap);
}

// IC8TEM-Claude (10/12, voce 132, IC8TEM 1.7.0: righe di Attivita' di banda «partite da meta'», senza ora e dB, e
// separatore «26-12-10 ...»): la vista resta sempre a sinistra. Prima solo le righe nuove con la vista «in diretta»
// la riportavano a sinistra (ensureCursorVisible sull'inizio riga); con la vista ferma in alto, dopo un doppio clic
// su un nominativo vicino al bordo destro o con la rotella orizzontale restava spostata. Le righe lunghe si tagliano
// a destra, mai a sinistra.
void DisplayText::nbmScrollLeft ()
{
  auto * h = horizontalScrollBar ();
  if (h->value () != h->minimum ()) h->setValue (h->minimum ());
}

void DisplayText::extend_vertical_scrollbar (int min, int max)
{
  if (high_volume_ && m_config && m_config->decodes_from_top ())
    {
      if (max && max != modified_vertical_scrollbar_max_)
        {
          setViewportMargins (0,4,0,0);  // ensure first line is readable
          auto vp_margins = viewportMargins ();
          // add enough to vertical scroll bar range to allow last
          // decode to just scroll of the top of the view port
          max += viewport ()->height () - vp_margins.top () - vp_margins.bottom ();
          modified_vertical_scrollbar_max_ = max;
        }
      verticalScrollBar ()->setRange (min, max);
    }
}

void DisplayText::nbmPeriodHeard (QString const& line, double trPeriod)
{
  if (!m_nbmPeriodHeard (nbm::callsMeLineSecs (line), trPeriod)) return;
  int const before = m_nbmCallsMe.entries ().size ();
  m_nbmCallsMe.expire (++m_nbmPeriodCount);
  if (m_nbmCallsMe.entries ().size () != before) nbmUpdateCallsMeStrip ();   // se il periodo e' tutto nascosto non la ridisegna nessuno
}

void DisplayText::nbmPeriodLine (QString const& line, double trPeriod)
{
  if (m_nbmPeriodStart (nbm::callsMeLineSecs (line), trPeriod)) nbmPeriodView ();
}

void DisplayText::new_period ()
{
  m_nbmCallsMe.expire (++m_nbmPeriodCount);   // voce 8: chi mi chiama resta nella striscia per kKeepPeriods periodi
  nbmPeriodView ();
}

void DisplayText::nbmPeriodView ()
{
  auto const preserve_view = stickyScrollEnabled () && !following_live_activity_;
  QTextCursor view_anchor;
  int anchor_offset {0};
  if (preserve_view)
    {
      view_anchor = cursorForPosition (QPoint {0, 0});
      anchor_offset = cursorRect (view_anchor).top ();
    }

  if (m_config->decodes_from_top ()) {
    document ()->setMaximumBlockCount (s_nbmMaxLines - 200);
    document ()->setMaximumBlockCount (s_nbmMaxLines);
  }
  alertsTimer.stop ();
  disconnect (&alertsTimer, &QTimer::timeout, this, &DisplayText::AudioAlerts);
  if (m_config->alert_Enabled() && (m_config->alert_MyCall() || m_config->alert_DXCC() || m_config->alert_DXCCOB() ||
      m_config->alert_Grid() || m_config->alert_GridOB() || m_config->alert_Continent() || m_config->alert_ContinentOB() ||
      m_config->alert_CQZ() || m_config->alert_CQZOB() || m_config->alert_ITUZ() || m_config->alert_ITUZOB() ||
      m_config->alert_CQ())) {
      connect (&alertsTimer, &QTimer::timeout, this, &DisplayText::AudioAlerts);
      alertsTimer.setSingleShot (true);
      alertsTimer.start (1000);
  }

  extend_vertical_scrollbar (verticalScrollBar ()->minimum (), verticalScrollBar ()->maximum ());
  if (high_volume_ && m_config && m_config->decodes_from_top () && !vertical_scroll_connection_)
    {
      vertical_scroll_connection_ = connect (verticalScrollBar (), &QScrollBar::rangeChanged
                                             , [this] (int min, int max) {
                                               extend_vertical_scrollbar (min, max );
                                             });
    }
  auto * vertical_scroll_bar = verticalScrollBar ();
  if (stickyScrollEnabled ())
    {
      live_scroll_position_ = vertical_scroll_bar->maximum ();
    }
  if (!stickyScrollEnabled () || following_live_activity_)
    {
      vertical_scroll_bar->setSliderPosition (vertical_scroll_bar->maximum ());
      if (stickyScrollEnabled ())
        {
          live_scroll_position_ = vertical_scroll_bar->value ();
        }
    }
  else
    {
      vertical_scroll_bar->setValue (vertical_scroll_bar->value ()
                                     + cursorRect (view_anchor).top () - anchor_offset);
    }
  nbmScrollLeft ();
  updateReturnToLiveButton ();
}

QString DisplayText::appendWorkedB4 (QString message, DecodeClassification const& classification,
                                     QColor * bg, QColor * fg,
                                     QString extra, QString const& state, bool entityMismatch)
{
  auto const entity_view = m_config->include_WAE_entities () ? AD1CCty::EntityView::WAE : AD1CCty::EntityView::DXCC;
  // voce 646, revisione: col mittente non riconosciuto («IC8TEM <...> RR73») restano la marca [BYP] e la sigla a priori
  if (!classification.worked || !classification.entity) return m_bDisplayPoints ? message : leftJustifyAppendage (message, extra);
  auto const& looked_up = *classification.entity;
  if (classification.workedOnBand && classification.workedOnBand->call) m_points = 0;
  message = message.trimmed ();
  auto const& types = classification.highlights;
  auto alert = [&] (Highlight type, bool enabled, bool& pending) {
    if (!muted && enabled && std::find (types.begin (), types.end (), type) != types.end ()) pending = true;
  };
  alert (Highlight::DXCC, m_config->alert_DXCC (), play_DXCC);
  alert (Highlight::DXCCBand, m_config->alert_DXCCOB (), play_DXCCOB);
  alert (Highlight::Grid, m_config->alert_Grid (), play_Grid);
  alert (Highlight::GridBand, m_config->alert_GridOB (), play_GridOB);
  alert (Highlight::Continent, m_config->alert_Continent (), play_Continent);
  alert (Highlight::ContinentBand, m_config->alert_ContinentOB (), play_ContinentOB);
  alert (Highlight::CQZone, m_config->alert_CQZ (), play_CQZ);
  alert (Highlight::CQZoneBand, m_config->alert_CQZOB (), play_CQZOB);
  alert (Highlight::ITUZone, m_config->alert_ITUZ (), play_ITUZ);
  alert (Highlight::ITUZoneBand, m_config->alert_ITUZOB (), play_ITUZOB);
  auto top_highlight = set_colours (m_config, bg, fg, types);

  switch (top_highlight)
    {
    case Highlight::Continent:
    case Highlight::ContinentBand:
      extra += AD1CCty::continent (looked_up.continent);
      break;
    case Highlight::CQZone:
    case Highlight::CQZoneBand:
      extra += QString {"CQ Zone %1"}.arg (looked_up.CQ_zone);
      break;
    case Highlight::ITUZone:
    case Highlight::ITUZoneBand:
      extra += QString {"ITU Zone %1"}.arg (looked_up.ITU_zone);
      break;
    default:
      if (m_bPrincipalPrefix)
        {
          extra += looked_up.identity (entity_view).primary_prefix;
        }
      else if (!state.isEmpty () || entityMismatch)
        {
          // A grid-derived U.S. state overrides the callsign's own DXCC
          // entity name here: KL7YY operating from DM78 should be shown
          // with "U.S.A." (matching the state that follows when GridMap()
          // is on), not "Alaska" -- the entity his callsign happens to be
          // licensed under, not where he's actually transmitting from.
          // entityMismatch catches this even with GridMap() off (no state
          // code follows, but the entity name itself still shouldn't lie);
          // state alone catches it whenever GridMap() is on, including the
          // case where the call genuinely is in its home entity (KL7UW
          // really in Alaska still reads "U.S.A. AK", not "Alaska AK").
          // Worked-before/DXCC credit above is unaffected; this only
          // changes what's shown.
          extra += nbm::countryText ("U.S.A.", "K", nbm::prefixBesideCountry ());   // voce 465
        }
      else
        {
          extra += nbm::countryText (looked_up.display_name (entity_view), looked_up.identity (entity_view).primary_prefix,
                                     nbm::prefixBesideCountry ());   // voce 465: «IT9 Sicily»
        }
    }

    if(((m_points == 00) or (m_points == -1)) and m_bDisplayPoints) return message;
    return leftJustifyAppendage (message, extra);
}

QString DisplayText::leftJustifyAppendage (QString message, QString const& appendage0) const
{
  QString appendage=appendage0;
  if(m_bDisplayPoints and (m_points>0)) {
    appendage=" " + QString::number(m_points);
    if(m_points<10) appendage=" " + appendage;
  }
  if (appendage.size ())
    {
      // allow for seconds
      int padding {message.indexOf (" ") > 4 ? 2 : 0};

      // use a nbsp to save the start of appended text so we can find
      // it again later, align appended data at a fixed column if
      // there is space otherwise let it float to the right
      int space_count;
      space_count = (40 + m_config->align_steps() + padding - message.size ());
      if (space_count > 0) {
        message += QString {space_count, QChar {' '}};
      }
      message += QChar::Nbsp + appendage;
    }
  return message;
}

bool DisplayText::displayDecodedText(DecodedText const& decodedText, QString const& myCall,
                                     QString const& mode,
                                     bool displayDXCCEntity, LogBook const& logBook,
                                     QString const& currentBand, bool ppfx, bool bCQonly,
                                     bool haveFSpread, float fSpread, bool bDisplayPoints,
                                     int points, QString distance, bool alertsMuted,
                                     DecodeClassification const * classification)
{
  bool nbmGreyRow = false;   // voce 441: riga grigia (dubbia N2/N5/MS, CQ non per me): l'evidenza non la ricolora
  bool nbmDoubtRow = false;   // voce 794: solo le dubbie (N2/N5/MS/a priori non confermate), non i CQ per altri
  bool const nbmHeld = m_nbmHeldId != 0;   // voce 646: a priori non confermata, si vede solo per il Bypass
  nbm::colourBand () = logBook.alert_band (currentBand);   // C5; IC8TEM-Claude (5/12, V9): banda di salita col crossband
  auto const ownClassification = classification ? DecodeClassification {}
    : classifyDecode (decodedText, mode, currentBand, logBook, &m_config->lotw_users ());
  auto const& facts = classification ? *classification : ownClassification;
  auto const entity_view = m_config->include_WAE_entities () ? AD1CCty::EntityView::WAE : AD1CCty::EntityView::DXCC;
  m_points=points;
  m_bDisplayPoints=bDisplayPoints;
  m_bPrincipalPrefix=ppfx;
  muted=alertsMuted;
  QColor bg;
  QColor fg;
  bool CQcall = false;
  // IC8TEM-Claude (4/12, C13): segni JTDX di questa riga; locali, cosi' un'uscita anticipata
  // (return false) non li lascia alla riga dopo
  int nbmMark {0};
  QColor nbmMarkColor;
  bool nbmMyCallLine {false}, nbmTxLine {false};
  bool nbmCallsMePartner {false};
  // IC8TEM-Claude (11/12, voce 11, revisione): ogni riga FT8/FT4, anche quelle che «solo CQ» non scrive, dice alla N2
  // che il mittente e' tornato; se no chi chiama CQ e poi fa QSO contava come decodifica falsa
  qint64 const n2Now = QDateTime::currentMSecsSinceEpoch ();
  QString const n2Period = decodedText.string ().left (6).trimmed ();
  if ((mode == "FT8" || mode == "FT4") && !nbmHeld && nbm::netBudget ().allowed (nbm::Net::N2))
    nbm::n2Seen (facts.sender, n2Period, n2Now, mode + ' ' + currentBand);
  auto const messageWords = decodedText.messageWords ();
  auto is_73 = messageWords.filter (message_73_regexp).size();
  if (decodedText.string ().contains (" CQ ")) {
    if (m_config->alert_CQ()) {
      if (!muted) play_CQ = true;
    }
  }
  if (nbm::listen::keptByCqOnly (decodedText.string (), messageWords, m_config->highlight_73 ()))
    {
      CQcall = true;
    }
  else
    {
      if (bCQonly)
        {
          // IC8TEM-Claude (9/12, voce 8): con «solo CQ» la riga a me non si scrive, ma chi mi chiama resta in vista
          // nella striscia in cima
          if (myCall.size () && high_volume_)
            {
              auto const tw = decodedText.string ().mid (mode == "FT8" || mode == "FT4" || mode == "MSK144" ? 24 : 22)
                .split (' ', SkipEmptyParts);
              if (nbm::addressedToMe (tw.join (' '), myCall) || decodedText.clean_string ().contains ("; " + myCall))
                {
                  auto const& dx = nbm::currentDxCall ();
                  auto const raw = decodedText.string ();
                  nbmNoteCallsMe (raw.left (raw.indexOf (QChar::Nbsp) < 0 ? raw.size () : raw.indexOf (QChar::Nbsp)).trimmed (),
                                  facts.sender, dx.size () > 2 && !facts.sender.isEmpty ()
                                  && Radio::base_callsign (facts.sender) == Radio::base_callsign (dx));
                }
            }
          return false;
        }
    }
  auto message = decodedText.string();
  auto const& dxCall = facts.sender;
  auto const& dxGrid = facts.grid;
  message = message.left (message.indexOf (QChar::Nbsp)).trimmed (); // strip appended info
  QString extra;
  QString state;    // NJ0A -- populated only when GridMap() is enabled; drives
                     // both the entity-name override below and the trailing
                     // state code appended at the end of this function.

  // K (contiguous US), KL (Alaska), KH6 (Hawaii), KH0 (Mariana Is.),
  // KH2 (Guam), KH8 (American Samoa), KP2 (US Virgin Is.), KP4 (Puerto
  // Rico), and KG4 (Guantanamo Bay) are all separate DXCC entities that
  // license under the same K/N/W/A callsign blocks (e.g. a WP3 call
  // resolves to the KP4 entity via lookup() below, same as KP4 itself).
  // cty.dat already exact-matches ordinary stateside KG4-suffix calls back
  // to primary_prefix "K", so primary_prefix "KG4" here only ever means a
  // genuine Guantanamo Bay call. Any of these can genuinely be transmitting
  // from one of the 50 states (e.g. KL7YY portable from Colorado, or KP4
  // portable from Nebraska), so all are eligible for grid-based state
  // mapping, not just plain "K" calls. The remaining K/N/W/A-administered
  // entities (Baker & Howland, Palmyra & Jarvis, Wake, Navassa, Desecheo,
  // Swains, plus the deleted Johnston and Midway) are intentionally
  // omitted: they have no resident ham population, so they're never
  // genuinely "home" to a callsign the way the entities above are --
  // activations are DXpeditions using calls issued for the trip.
  static QStringList const us_family_prefixes {
    "K", "KL", "KH6", "KH0", "KH2", "KH8", "KP2", "KP4", "KG4"};
  // KL and KH6 are the only entities in that set with their own recognized
  // "state" code in grid.dat (Alaska and Hawaii are modelled there like
  // states). If a KL/KH6 call's grid resolves to exactly that code, the
  // call really is where its callsign says -- no entity-name mismatch, even
  // with GridMap() off. The other entities (KH0/KH2/KH8/KP2/KP4) have no
  // such code, since their home territories aren't in grid.dat at all,
  // so any resolved state for one of those always indicates the operator
  // is actually transmitting from the mainland.
  static QHash<QString, QString> const home_state_for_entity {
    {"KL", "AK"}, {"KH6", "HI"}};
  auto const dxRecord = facts.entity.value_or (AD1CCty::Record {});
  bool const usFamilyEntity = us_family_prefixes.contains (dxRecord.dxcc.primary_prefix);

  // entityMismatch answers "does this call's grid contradict its own DXCC
  // entity" independently of GridMap()/GridMapAll(), so the entity-name
  // choice below can be corrected (KL7YY operating from DM78 should not be
  // labelled "Alaska") even when the operator hasn't enabled the separate
  // "show the state code too" feature that state/GridMap() controls.
  QString rawState;
  bool entityMismatch = false;
  if (dxGrid.length() > 0 && usFamilyEntity) {
      rawState = facts.state;   // voce 841: quadrato e CALL3, lo stesso dei colori
      entityMismatch = !rawState.isEmpty ()
        && rawState != home_state_for_entity.value (dxRecord.dxcc.primary_prefix);
  }
  if (dxGrid.length() > 0 && usFamilyEntity && m_config->GridMap()) {
      if (CQcall || is_73 || m_config->GridMapAll()) {
        state = rawState;
      }
  }
  // IC8TEM-Claude (17/12, voce 465, IC8TEM su «Prefisso e stato»: «USA e Canada», come JTDX): la provincia canadese,
  // dal nominativo, alle stesse condizioni dello stato USA. Variabile a parte: «state» decide anche «U.S.A.»
  QString nbmProvince;
  if (dxRecord.dxcc.primary_prefix == QLatin1String ("VE") && m_config->GridMap ()
      && (CQcall || is_73 || m_config->GridMapAll ()))
    nbmProvince = nbm::canadaProvince (facts.sender);
  //NJ0A

  if (haveFSpread)
    {
      extra += QString {"%1"}.arg (fSpread, 5, 'f', fSpread < 0.95 ? 3 : 2) + QChar {' '};
    }
  // IC8TEM-Claude (22/12, voce 646, revisione): la marca delle a priori mostrate dopo ([PSK], [BIS], [BYP]...) va accanto al paese.
  // In fondo al messaggio finiva alla colonna 65, fuori dai 60 caratteri di serie del pannello
  static QRegularExpression const nbmApMarkRe {R"(\s+(\[(?:PSK|BIS|MAN|FID|OFF|BYP)\])$)"};
  auto const nbmApMarkAt = nbmApMarkRe.match (message);
  auto const nbmApMark = nbmApMarkAt.captured (1);
  if (!nbmApMark.isEmpty ()) message = message.left (nbmApMarkAt.capturedStart ());
  auto ap_pos = message.lastIndexOf (ap_regexp);
  // IC8TEM-Claude (6/12): «a7 (L)»: la ricerca dal fondo trova solo «(L)»; se prima c'e' la sigla AP la si prende insieme
  if (ap_pos > 0 && (message.mid (ap_pos).trimmed () == QLatin1String ("(L)") || message.mid (ap_pos).trimmed () == QLatin1String ("(N)")
                     || message.mid (ap_pos).trimmed () == QLatin1String ("(B)")))
    {
      static QRegularExpression const apBeforeLate {R"((?:\?\s)?(?:a[0-9]|q[0-9][0-9*]?#?)(?:\sd)?\s$)"};   // voce 541: «a1 d (L)»
      auto const apStart = message.left (ap_pos).lastIndexOf (apBeforeLate);
      if (apStart >= 0) ap_pos = apStart;
    }
  if (ap_pos >= 0)
    {
      auto const tag = message.mid (ap_pos);
      // IC8TEM-Claude (4/12, C13): JTDX «Hide hint char»: niente sigla AP; il "?" di decodifica incerta resta
      if (!nbm::workedStyle ().hideHint) extra += tag + QChar {' '};
      else
        {
          if (tag.startsWith ('?')) extra += QStringLiteral ("? ");
          // voce 541: la «d» del drift non e' una sigla AP: resta, come sulle righe con la sola «d»
          static QRegularExpression const driftMark {R"(\sd(?:\s|$))"};
          if (tag.contains (driftMark)) extra += QStringLiteral ("d ");
          if (tag.endsWith (QLatin1String ("(L)"))) extra += QStringLiteral ("(L) ");   // 6/12: la tardiva resta segnata
          if (tag.endsWith (QLatin1String ("(B)"))) extra += QStringLiteral ("(B) ");   // voce 716: metrica di Bessel
          if (tag.endsWith (QLatin1String ("(N)"))) extra += QStringLiteral ("(N) ");   // voce 210: secondo motore FSK441
        }
      message = message.left (ap_pos).trimmed ();
    }
  if (!nbmApMark.isEmpty ()) extra += nbmApMark + QChar {' '};
  // IC8TEM-Claude (25/12, voce 787, IC8TEM: «per il DT potremmo non mettere avviso. al massimo possiamo scrivere EME? se il
  // DT è lungo»): Q65 e JT65 con «Decode after EME delay», ritardo della Luna (~2,5 s): «EME». Con gli altri DT niente
  if (nbm::emedt::moonDelay (nbm::emedt::active (mode, m_config->enable_VHF_features (), m_config->decode_at_52s ()), decodedText.dt ())
      && !nbm::emedt::syncOnly (mode, decodedText.message ()))
    extra += QStringLiteral ("EME ");
  // IC8TEM-Claude (4/12, C13 revisione): riga colorata come CQ/73 (spunta RR73/73): non prende il
  // colore «altro messaggio standard» ne' la novita' delle altre righe
  bool const nbmCq73Line = CQcall || (is_73 && m_config->highlight_73()) || (mode == "FT4" && m_config->highlight_73() && m_config->NCCC_Sprint()
      && (SpecOp::NA_VHF == m_config->special_op_id()) && decodedText.string().contains(" R "));
  if (nbmCq73Line)
    {
      if (displayDXCCEntity)
        {
          // if enabled add the DXCC entity and B4 status to the end of the
          // preformated text line t1
          message = appendWorkedB4 (message, facts, &bg, &fg, extra, state, entityMismatch);
        }
      else
        {
          message = leftJustifyAppendage (message, extra);
          highlight_types types {Highlight::CQ};
          if (std::find (facts.highlights.begin (), facts.highlights.end (), Highlight::LotW)
              != facts.highlights.end ())
            {
              types.push_back (Highlight::LotW);
            }
          set_colours (m_config, &bg, &fg, types);
        }
    }
  else
    {
      // NBMODES-IC8TEM (30/11): l'entita' DXCC va scritta su ogni riga (anche rapporti R-xx/-xx),
      // non solo su CQ e 73, quando la visualizzazione DXCC e' attiva
      if ((m_config->show_country_names() || displayDXCCEntity) && facts.entity && !facts.sender.isEmpty ())
        {
          auto const& looked_up = dxRecord;
          if (m_bPrincipalPrefix) {
              extra += looked_up.identity (entity_view).primary_prefix;
          } else if (!state.isEmpty () || entityMismatch) {
              // Same reasoning as the CQ-line case above: a grid-derived
              // U.S. state overrides the callsign's own DXCC entity name.
              extra += nbm::countryText ("U.S.A.", "K", nbm::prefixBesideCountry ());   // voce 465
          } else {
              extra += nbm::countryText (looked_up.display_name (entity_view), looked_up.identity (entity_view).primary_prefix,
                                     nbm::prefixBesideCountry ());   // voce 465: «IT9 Sicily»
          }
          message = leftJustifyAppendage(message, extra);
        }
      else
        {
          message = leftJustifyAppendage (message, extra);
        }
    }

  // NBMODES-IC8TEM (stile JTDX): ogni riga prende un colore, qualunque sia il messaggio
  // (CQ, rapporti, RRR, 73). Novita' -> sfondo della novita' (priorita' scelte in Impostazioni ›
  // Colori) e grassetto; nessuna novita' -> "gia' lavorato" (verde e barrato, modificabile).
  // revisione C13: chi chiama me e le righe Tx tornano al colore di prima (lo schema classico non da'
  // il colore del testo a MyCall/Tx: restava il grigio «altro messaggio standard» sullo sfondo rosso)
  bool nbmOtherStdFg {false};
  QColor nbmFgBeforeOther;
  {
    auto const& style = nbm::workedStyle ();
    if (style.everyLine && displayDXCCEntity && facts.worked && facts.entity && !facts.sender.isEmpty ())
      {
        highlight_types news;
        for (auto t : facts.highlights)
          if (t != Highlight::CQ && t != Highlight::LotW && t != Highlight::Uncertain) news.push_back (t);
        // IC8TEM-Claude (4/12, C13): JTDX, colore «altro messaggio standard» (newPotential)
        if (!nbmCq73Line)
          {
            nbmFgBeforeOther = fg;
            fg = style.otherStd;
            nbmOtherStdFg = true;
          }
        if (!news.empty ())
          {
            if (!nbmCq73Line)   // le righe CQ/73 hanno gia' i colori calcolati da appendWorkedB4
              {
                QColor nbg, nfg;
                set_colours (m_config, &nbg, &nfg, news);
                // IC8TEM-Claude (8/12, IC8TEM: «bisogna colorare tutto il rigo»): il colore della novita' e' sempre
                // lo sfondo dell'intera riga (prima, con «segno altri messaggi standard», solo un segno a fine riga)
                if (nbg.isValid ()) bg = nbg;
                if (nfg.isValid ()) fg = nfg;
              }
            m_nbmBold = true;
          }
        else
          {
            if (style.background) bg = style.color;
            m_nbmStrike = style.strike;
            m_nbmUnderline = style.underline;
          }
        // C7: decodifica incerta (AP con "?"): testo grigio, il resto resta com'e'
        if (std::find (facts.highlights.begin (), facts.highlights.end (), Highlight::Uncertain) != facts.highlights.end ())
          {
            QColor ubg, ufg;
            set_colours (m_config, &ubg, &ufg, {Highlight::Uncertain});
            if (ufg.isValid ()) fg = ufg;
          }
      }
    // IC8TEM-Claude (23/12, voce 755, IK0NHT: «la barratura delle decodifiche di stazioni non avviene più»): con «colora
    // ogni riga» spento (di serie dal 1/12 alla 1.17.0) le scelte di «Già lavorato» (barrato, sottolineato, sfondo) non facevano
    // niente, neanche accese. Valgono sulle righe CQ e 73, come i colori, e solo col nominativo a log su questa banda:
    // «nessuna novità» non basta, perché «nuovo nominativo» di serie è spento e si barrava chi non è mai stato lavorato
    else if (!style.everyLine && nbmCq73Line)
      {
        bool const news = std::any_of (facts.highlights.begin (), facts.highlights.end (), [] (Highlight t) {
            return t != Highlight::CQ && t != Highlight::LotW && t != Highlight::Uncertain;
          });
        if (displayDXCCEntity && !news && facts.workedOnBand && facts.workedOnBand->call)
          {
            if (style.background) bg = style.color;
            m_nbmStrike = style.strike;
            m_nbmUnderline = style.underline;
          }
      }
    // IC8TEM-Claude (8/12, IC8TEM: «manca la visualizzazione dei colori», poi «bisogna colorare tutto il rigo»):
    // anche senza «colora ogni riga» le novita' delle righe non CQ/73 (rapporti, RR73...) colorano lo sfondo
    // dell'intera riga, in grassetto; prima il colore si calcolava solo con «colora ogni riga» acceso
    else if (!style.everyLine && style.markOther && !nbmCq73Line && displayDXCCEntity && facts.worked && facts.entity
             && !facts.sender.isEmpty ())
      {
        highlight_types news;
        for (auto t : facts.highlights)
          if (t != Highlight::CQ && t != Highlight::LotW && t != Highlight::Uncertain) news.push_back (t);
        if (!news.empty ())
          {
            QColor nbg, nfg;
            set_colours (m_config, &nbg, &nfg, news);
            if (nbg.isValid ()) bg = nbg;
            if (nfg.isValid ()) fg = nfg;
            m_nbmBold = true;
          }
      }
  }

  if (myCall.size ())
    {
      // IC8TEM-Claude (16/12, voce 442): anche con /P o un prefisso, miei o di chi mi scrive
      QString const regexp {"[ <](?:[A-Z0-9]+/)*" + QRegularExpression::escape (nbm::addressBase (myCall))
                            + "(?:/[A-Z0-9]+)*[ >]"};
      // IC8TEM-Claude (12/12, voce 397 C5, IC8TEM: «Decodifica più leggera»): la regex del mio nominativo si
      // compilava per ogni riga in entrambi i pannelli; ora si rifà solo quando cambia il testo (stesso schema)
      static QString cachedPattern;
      static QRegularExpression myCallRe;
      if (regexp != cachedPattern || myCallRe.pattern () != regexp)
        {
          cachedPattern = regexp;
          myCallRe = QRegularExpression {regexp};
        }
      if ((decodedText.clean_string () + " ").contains (myCallRe))
        {
        QStringList tw;
        if (mode == "FT8" or mode == "FT4" or mode == "MSK144") {
          tw=decodedText.string().mid(24).split(" ",SkipEmptyParts);
        } else {
          tw=decodedText.string().mid(22).split(" ",SkipEmptyParts);
        }
          if (nbm::addressedToMe (tw.join (' '), myCall) or decodedText.clean_string().contains("; " + myCall)) {
            highlight_types types {Highlight::MyCall};
            if (nbmOtherStdFg && fg == nbm::workedStyle ().otherStd) fg = nbmFgBeforeOther;
            set_colours (m_config, &bg, &fg, types);
            m_nbmStrike = m_nbmUnderline = false;   // NBMODES: chi chiama me non e' mai barrato
            m_nbmBold = true;                       // rosso grassetto come in JTDX
            nbmMyCallLine = true;
            {
              auto const& dx = nbm::currentDxCall ();   // voce 8: blu nella striscia se e' il DX del QSO
              nbmCallsMePartner = dx.size () > 2 && !facts.sender.isEmpty ()
                && Radio::base_callsign (facts.sender) == Radio::base_callsign (dx);
            }
            // IC8TEM-Claude (4/12, C13): segni JTDX a fine riga, rosso per chi mi chiama,
            // blu se e' il DX del QSO in corso
            auto const& ms = nbm::workedStyle ();
            if (ms.markMyCall)
              {
                auto const& dx = nbm::currentDxCall ();
                bool const partner = ms.markPartner && dx.size () > 2 && !facts.sender.isEmpty ()
                  && Radio::base_callsign (facts.sender) == Radio::base_callsign (dx);
                nbmMark |= partner ? 16 : 8;
              }
            if (m_config->alert_MyCall()) play_MyCall = true;
          } else {
            highlight_types types {Highlight::Tx};
            if (nbmOtherStdFg && fg == nbm::workedStyle ().otherStd) fg = nbmFgBeforeOther;
            set_colours (m_config, &bg, &fg, types);
            m_nbmStrike = m_nbmUnderline = false;
            nbmTxLine = true;
          }
        }
    }

  // NBMODES (C2): righe del mio DX con altre stazioni (non con me) in grigio
  {
    auto const& dx = nbm::currentDxCall ();
    if (dx.size () > 2 && myCall.size ())
      {
        auto const words = decodedText.messageWords ();
        bool const hasDx = words.contains (dx) || words.contains ("<" + dx + ">");
        bool const hasMe = decodedText.clean_string ().contains (myCall);
        if (hasDx && !hasMe && !nbmCq73Line)
          {
            fg = nbm::workedStyle ().otherStd;   // IC8TEM-Claude (4/12, C13): colore scelto nella scheda Notifiche
            m_nbmBold = false;
          }
      }
  }

  // IC8TEM-Claude (29/12, voce 840, IC8TEM: «Sì, falla»): locatore fuori dal paese del mittente («IZ7NLJ DG1DBO R PB21»,
  // un tedesco in Antartide): segno accanto al paese. La riga resta, col suo colore; il fumetto spiega il segno
  if (facts.gridDoubt)
    {
      message = message.trimmed () + (message.contains (QChar::Nbsp) ? QStringLiteral ("  ") : QString {QChar::Nbsp} + ' ')
        + QStringLiteral ("⚠ ") + tr ("locator?");
      nbmMark |= 256;
      nbmDoubtRow = true;   // il grassetto dei Ricercati resta alle righe sicure
    }
  bool nbmLotwDot {false};
  // NBMODES (C8, C9): sottolineatura gialla per chi mi ha ricevuto su PSKReporter e
  // segno LoTW a fine riga (facoltativo)
  {
    auto const& style = nbm::workedStyle ();
    if (style.pskUnderline && !facts.sender.isEmpty () && nbm::pskHeardMe ().contains (facts.sender))
      m_nbmPskUnderline = true;
    // #9: mittente confermato attivo su PSKReporter (validazione su richiesta) -> segno a fine riga
    if (!facts.sender.isEmpty () && nbm::pskValidated ().contains (facts.sender))
      message = message.trimmed () + QStringLiteral ("  ✓PSK");
    // doppia passata MSK144: marcatore di provenienza (W)=WSJT-X / (M)=MSHV / (WM)=entrambi, vicino
    // al pallino LoTW. 0 quando la doppia passata è spenta, quindi normalmente non cambia nulla.
    if (char const src = nbm::decodeSourceMark ())
      message = message.trimmed () + (src == 'B' ? QStringLiteral ("  (WM)")
                                                 : QStringLiteral ("  (%1)").arg (QChar {src}));
    // IC8TEM-Claude (11/12, voce 178, proposta 9, IC8TEM: «durata in ms e tipo di ping»): righe FSK441/JT6M di MSHV
    // (dopo lo spazio fisso, come i segni del riconoscitore a priori: il doppio clic legge il messaggio fino a li')
    if (!nbm::decodePingMark ().isEmpty ())
      message = message.trimmed () + (message.contains (QChar::Nbsp) ? QStringLiteral ("  ") : QString {QChar::Nbsp} + ' ') + nbm::decodePingMark ();
    // IC8TEM-Claude (8/12, voce 23, IC8TEM: «mostrata, segnata, no auto-seq»): riconoscitore MS a priori. I pezzi di
    // testo completati con un nominativo candidato vanno in fondo («?IC8TEM»); la riga dubbia resta, in grigio con «?»
    {
      auto const& ms = nbm::msPrioriMark ();
      if (!ms.text.isEmpty ())
        message = message.trimmed () + (message.contains (QChar::Nbsp) ? QStringLiteral ("  ") : QString {QChar::Nbsp} + ' ') + ms.text;
      if (ms.doubtful || nbmHeld)
        {
          nbmDoubtRow = true;
          fg = QColor {0x9a, 0x9a, 0x9a};
          bg = QColor {};
          m_nbmBold = false;
          nbmGreyRow = true;
        }
    }
    // LoTW: niente colore, solo il pallino in fondo a destra (aggiunto a fine riga)
    nbmLotwDot = style.lotwMark && std::find (facts.highlights.begin (), facts.highlights.end (), Highlight::LotW)
        != facts.highlights.end ();
    // C11: CQ diretti. Quelli non per me (CQ NA dall'Europa, CQ DX dallo stesso continente)
    // vanno in grigio con il segno; POTA/SOTA/WWFF/IOTA e contest hanno l'etichetta.
    auto const w = nbm::directedCq (decodedText.clean_string ());
    if (!w.isEmpty () && myCall.size ())
      {
        auto const mine = logBook.countries ()->lookup (myCall).continent;
        auto const theirs = facts.entity ? facts.entity->continent : AD1CCty::Continent::UN;
        if (!nbm::cqIsForMe (w, mine, theirs))
          {
            fg = QColor {0x90, 0x90, 0x90};
            m_nbmBold = false;
            nbmGreyRow = true;
            message = message.trimmed () + QStringLiteral ("  ⊘ CQ ") + w;
          }
        else if (nbm::isActivityCq (w))
          message = message.trimmed () + QStringLiteral ("  ▲ ") + w;
        else if (nbm::isContestCq (w))
          message = message.trimmed () + QStringLiteral ("  ⚑ ") + w;
      }
  }

  if (m_config->GridMap() && !m_bDisplayPoints) {
      if (ppfx) {               //NJ0A
          extra = " ";
      } else {
          extra = "      ";
      }
      message = leftJustifyAppendage(message, state.isEmpty () ? nbmProvince : state);    //NJ0A, voce 465: provincia
  }

  // display distance and azimuth
  if (distance.length() > 0) {
      if (m_config->align()) {
          if (!displayDXCCEntity) {
              message = leftJustifyAppendage (message, "[" + distance + "]");
          } else {
              QString space = " ";
              if (m_bPrincipalPrefix) {
                  if (message.length() < (49 + m_config->align_steps() + m_config->align_steps2())) {
                      message = leftJustifyAppendage ((message + (space.repeated(30))).left(48 + m_config->align_steps() + m_config->align_steps2()), "[" + distance + "]");
                  } else {
                      message = leftJustifyAppendage (message, " [" + distance + "]");
                  }
              } else {
                  if (message.length() < 59 + m_config->align_steps() + m_config->align_steps2()) {
                      message = leftJustifyAppendage ((message + (space.repeated(40))).left(59 + m_config->align_steps() + m_config->align_steps2()), "[" + distance + "]");
                  } else {
                      message = leftJustifyAppendage (message, "[" + distance + "]");
                  }
              }
          }
      } else {
         message = leftJustifyAppendage (message, "[" + distance + "]");
      }
  }

  // initialize audible alerts for MSK144 (still experimental)
  if(mode=="MSK144") {
    if ((m_config->alert_Enabled()) && ((m_config->alert_DXCC()) || (m_config->alert_DXCCOB()) || (m_config->alert_Grid()) ||
        (m_config->alert_GridOB()) || (m_config->alert_Continent()) || (m_config->alert_ContinentOB()) || (m_config->alert_CQZ()) ||
        (m_config->alert_CQZOB()) || (m_config->alert_ITUZ()) || (m_config->alert_ITUZOB()) || (m_config->alert_CQ()))) {
      alertsTimer.stop ();
      disconnect (&alertsTimer, &QTimer::timeout, this, &DisplayText::AudioAlerts);
      connect (&alertsTimer, &QTimer::timeout, this, &DisplayText::AudioAlerts);
      alertsTimer.setSingleShot (true);
      alertsTimer.start (1000);
    }
  }

  // Caccia W&P+ (bozzetto approvato 30/11): ▶ n per chi e' nella coda di priorita', 📶 per chi mi riceve
  {
    auto const& st = nbm::workedStyle ();
    if (st.huntOn && !facts.sender.isEmpty ())
      {
        QString mark;
        int const q = st.huntQueue.indexOf (facts.sender);
        if (q >= 0) mark += QStringLiteral ("▶ %1").arg (q + 1);
        if (st.huntPsk && nbm::pskHeardMe ().contains (facts.sender)) mark += (mark.isEmpty () ? "" : "  ") + QStringLiteral ("📶");
        if (!mark.isEmpty ())
          message = message.trimmed () + (message.contains (QChar::Nbsp) ? QStringLiteral ("  ") : QString {QChar::Nbsp} + ' ') + mark;
      }
  }
  // N2 (30/11): rete piccola che stima le decodifiche false; non cancella mai da sola, segna in grigio con ⚠ e
  // scrive nel registro. IC8TEM-Claude (11/12, voce 11, IC8TEM: «Decodifica giudicata falsa (N2/N5): SEGNARLA, NON
  // TOGLIERLA»): tolto il modo «nasconde» (n2Mode 2); la rete impara in locale dagli esiti veri (il mittente torna in
  // un altro periodo) e sta sotto il tetto comune del 5% di CPU delle reti: spenta, non segna nulla
  if ((mode == "FT8" || mode == "FT4") && !nbmHeld)
    {
      auto const raw = decodedText.string ();
      auto const line = raw.left (raw.indexOf (QChar::Nbsp) < 0 ? raw.size () : raw.indexOf (QChar::Nbsp));
      nbm::N2Verdict n2;
      bool n2On = false;
      {
        // si misura solo il calcolo della rete (revisione: non il registro)
        nbm::NetBudget::Scope n2Cpu {nbm::Net::N2};
        n2On = n2Cpu.on ();
        if (!n2On) nbm::n2DropPending ();
        else
          {
            bool const known = !facts.sender.isEmpty ()
              && ((facts.worked && facts.worked->call) || m_config->lotw_users ().user (facts.sender)
                  || (nbm::knownGridLookup () && !nbm::knownGridLookup () (facts.sender).isEmpty ()));
            n2 = nbm::n2Judge (line, logBook.countries (), myCall, facts.sender, n2Period, n2Now, known);
          }
      }
      if (n2On)
      {
      if (n2.doubtful)
        {
          LOG_INFO ("N2 DUBBIA (p=" << n2.p << ", di serie " << n2.pBase << (nbm::workedStyle ().n2Mode == 1 ? ", segnata" : ", solo registro")
                    << "): " << line.trimmed ().toStdString ());
          if (nbm::workedStyle ().n2Mode == 1)
            {
              nbmDoubtRow = true;
              fg = QColor {0x9a, 0x9a, 0x9a};
              bg = QColor {};
              m_nbmBold = false;
              nbmGreyRow = true;
              message = message.trimmed () + (message.contains (QChar::Nbsp) ? QStringLiteral ("  ⚠") : QString {QChar::Nbsp} + QStringLiteral (" ⚠"));
              nbmMark |= 64;   // fumetto N2 sopra il ⚠ (viewportEvent)
            }
        }
      }
    }
  // N5 (8/12, voce 24, IC8TEM): nei modi MS a testo (JTMS, FSK441, ISCAT, JT6M) la riga con meno di due nominativi
  // si segna grigia con ⚠ come la N2; non si toglie mai da Attivita' di banda (voce 74)
  // IC8TEM-Claude (11/12, voce 11): anche la N5 sta sotto il tetto comune di CPU delle reti (spenta = nessun segno)
  if (nbm::n5MsTextMode (mode == "MSK144" && !nbm::n5LineMode ().isEmpty () ? nbm::n5LineMode () : mode))
  {
    QString const lineMode = mode == "MSK144" && !nbm::n5LineMode ().isEmpty () ? nbm::n5LineMode () : mode;
    nbm::NetBudget::Scope n5Cpu {nbm::Net::N5};
    if (n5Cpu.on ()
        && nbm::n5MsSuspect (decodedText.message (), myCall, nbm::currentDxCall ()))
      {
        nbmDoubtRow = true;
        LOG_INFO ("N5 SOSPETTA (" << lineMode.toStdString () << ", segnata): " << decodedText.string ().trimmed ().toStdString ());
        fg = QColor {0x9a, 0x9a, 0x9a};
        bg = QColor {};
        m_nbmBold = false;
        nbmGreyRow = true;
        message = message.trimmed () + (message.contains (QChar::Nbsp) ? QStringLiteral ("  ⚠") : QString {QChar::Nbsp} + QStringLiteral (" ⚠"));
        nbmMark |= 128;   // fumetto N5 sopra il ⚠ (viewportEvent)
      }
  }
  // IC8TEM-Claude (7/12, IC8TEM: «la stampa delle decodifiche … secondo lo stile di jtdx»): il pallino LoTW sta
  // nel carattere di controllo (nbm::jtdxLine::style, piu' sotto); fuori dai modi di stile JTDX resta in fondo
  bool const nbmJtdxStyle = mode == "FT8" || mode == "FT4" || mode == "Q65" || mode == "JT65" || mode == "FST4";
  if (nbmLotwDot && !nbmJtdxStyle)
    {
      // pallino in fondo alla riga, dopo il separatore (nbsp) delle aggiunte (30/11)
      message = message.trimmed () + (message.contains (QChar::Nbsp) ? QStringLiteral ("  ●") : QString {QChar::Nbsp} + QStringLiteral (" ●"));
    }
  // stesso mittente nello stesso periodo e sulla stessa frequenza (±10 Hz): due decodifiche diverse
  // (spesso una a priori, a3/a9) non possono essere entrambe vere; resta solo l'ultima riga, cioe'
  // quella che il collega ha voluto trasmettere. Voce 646: le a priori mostrate dopo (con la marca) non tolgono quella gia'
  // scritta: di solito e' lei quella giusta (registri: «IC8TEM IW8ELR R-05» a -4 dB, poi «JY4CH IW8ELR JN70 a9» a -23 dB)
  QString const nbmPeriod = decodedText.string ().left (6).trimmed ();
  int const nbmFreq = decodedText.frequencyOffset ();
  bool nbmHasOther = false;
  if (!facts.sender.isEmpty ())
    {
      auto it = m_nbmLastBySender.find (facts.sender);
      nbmHasOther = it != m_nbmLastBySender.end () && it->period == nbmPeriod && qAbs (it->freq - nbmFreq) <= 10
          && !it->at.isNull () && it->at.block ().isValid ()
          && it->at.block ().text ().startsWith (nbmPeriod)
          && it->at.block ().text ().contains (facts.sender);
      if (nbmHasOther && nbmApMark.isEmpty ())
        {
          auto c = it->at;
          auto const above = nbmSaveMarks (c.block ().previous ());
          c.movePosition (QTextCursor::StartOfBlock);
          c.movePosition (QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
          c.removeSelectedText ();
          if (!c.atStart ())
            {
              c.deletePreviousChar ();   // toglie anche l'a capo
              nbmRestoreMarks (c.block (), above);
            }
          else c.deleteChar ();
          // IC8TEM-Claude (12/12, log di IZ7NLJ, IC8TEM: «tutte»): 745 righe in due sessioni (MSK144, ogni ping riletto).
          // Ora le prime 5, poi un riepilogo ogni 5 minuti (nbm::LogTally)
          static nbm::LogTally tally;
          switch (tally.note (QDateTime::currentMSecsSinceEpoch ()))
            {
            case nbm::LogTally::Say::Full:
              LOG_INFO ("Decodifica sostituita (stesso mittente, periodo e frequenza): " << facts.sender.toStdString ());
              break;
            case nbm::LogTally::Say::Summary:
              LOG_INFO ("Decodifica sostituita (stesso mittente, periodo e frequenza): " << tally.take () << " righe dalle "
                        << QDateTime::fromMSecsSinceEpoch (tally.sinceMs (), Qt::UTC).toString ("hh:mm").toStdString ()
                        << " UTC (ultima " << facts.sender.toStdString () << ")");
              break;
            case nbm::LogTally::Say::Quiet:
              break;
            }
        }
    }
  bool const nbmForget = facts.sender.isEmpty () || nbmHeld || (nbmHasOther && !nbmApMark.isEmpty ());
  auto const nbmRemember = [this, &facts, &nbmPeriod, nbmFreq, nbmForget] {
      if (nbmForget) return;
      QTextCursor c {document ()};
      c.movePosition (QTextCursor::End);
      c.movePosition (QTextCursor::StartOfBlock);
      m_nbmLastBySender[facts.sender] = {nbmPeriod, nbmFreq, c};
      if (m_nbmLastBySender.size () > 500) m_nbmLastBySender.clear ();
    };
  // IC8TEM-Claude (4/12, C13): JTDX «Inverse text/background color»: per CQ/73, righe a me e (con
  // «altri messaggi standard») tutte le ricevute; le righe senza colore restano come sono
  {
    auto const& is = nbm::workedStyle ();
    if (is.inverse && !nbmTxLine && (nbmCq73Line || nbmMyCallLine || is.everyLine) && (fg.isValid () || bg.isValid ()))
      {
        QColor const nbg = fg.isValid () ? fg : palette ().text ().color ();
        QColor const nfg = bg.isValid () ? bg : palette ().base ().color ();
        bg = nbg;
        fg = nfg;
      }
  }
  // IC8TEM-Claude (16/12, IC8TEM: «tutti i chiamanti verso la stazione che opera devono uscire sempre in rosso!», foto di
  // IW1DQS: «IU1TKT M0ZJB JO02» viola, «IU1TKT RA4HG -16» azzurra): il colore «mio nominativo» delle Notifiche poteva
  // avere solo il testo, e restava lo sfondo di nuovo/lavorato. Ora la riga indirizzata a me e' rossa, dopo ogni altro
  // colore (anche l'inversione)
  if (nbmMyCallLine)
    {
      bg = QColor {0xff, 0x66, 0x66};
      fg = QColor {Qt::black};
      m_nbmStrike = m_nbmUnderline = false;
    }
  m_nbmToMeRow = nbmMyCallLine;
  // IC8TEM-Claude (28/12, voce 794, IK4ICZ: «i nominativi ricercati a parte il cambio colore della stringa è possibile farli
  // visualizzare in grassetto»): la riga di un Ricercato e' in grassetto qualunque sia il messaggio; si decide qui e si
  // applica subito prima di scrivere, perche' lo stile JTDX toglie il grassetto alle righe che non sono CQ o 73
  bool nbmWantedBold = false;
  if (std::find (facts.highlights.begin (), facts.highlights.end (), Highlight::Wanted) != facts.highlights.end ())
    {
      auto const& items = m_config->decode_highlighting_for_band (nbm::colourBand ()).items ();
      bool const on = std::any_of (items.begin (), items.end (), [] (DecodeHighlightingModel::HighlightInfo const& i) {
          return i.type_ == Highlight::Wanted && i.enabled_;
        });
      nbmWantedBold = nbm::wantedBold (true, on, nbmDoubtRow, nbmTxLine);
    }
  if (nbmWantedBold) m_nbmBold = true;
  // IC8TEM-Claude (16/12, voce 441): liste della vista JTDX (vedi NbmJtdxHighlight.hpp). Il mittente o il destinatario,
  // il locatore scritto nel messaggio, il paese del mittente (DXCC o, se diverso, WAE); mai le righe trasmesse.
  // Revisione: il locatore e' quello del messaggio (facts.grid puo' venire dai locatori gia' noti, e la riga senza
  // locatore si sarebbe colorata lo stesso); il destinatario solo se e' un nominativo (non CQ, QRZ, DE); sulle righe
  // grigie solo corsivo maiuscolo, il grigio resta (nbmHl = fg). Le righe indirizzate a me (voce 442) le salta insertText
  // Revisione 2: nelle righe composte Fox/Hound («A RR73; B <FOX> -10») ogni riga ha il suo destinatario (A, B): la
  // decisione e' riga per riga (nbmHlFor), il mittente, il locatore e il paese valgono per tutte e due
  bool nbmHlCommon = false;
  bool const nbmHlOn = !nbmTxLine && nbm::jtdxHighlight ().any ();
  if (nbmHlOn)
    {
      auto const& hl = nbm::jtdxHighlight ();
      auto const country = [&hl] (AD1CCty::EntityIdentity const& id) {
          return (!id.name.isEmpty () || !id.primary_prefix.isEmpty ()) && hl.matchesCountry (id.name, id.primary_prefix, id.abbreviated_name);
        };
      QString hlSender, hlGrid;
      decodedText.deCallAndGrid (hlSender, hlGrid);
      if (!hlGrid.contains (Radio::decoded_grid_pattern ())) hlGrid.clear ();
      nbmHlCommon = hl.matchesCall (facts.sender) || (!facts.sender.isEmpty () && hl.matchesGrid (hlGrid))
          || (facts.entity && (country (facts.entity->dxcc) || country (facts.entity->wae)));
    }
  auto const nbmHlFor = [&] (QString const& to) {
      if (!nbmHlOn) return QColor {};
      auto const& hl = nbm::jtdxHighlight ();
      auto bare = to;
      bare.remove (QLatin1Char {'<'}).remove (QLatin1Char {'>'});
      if (!nbmHlCommon && !(Radio::is_callsign (bare) && hl.matchesCall (bare))) return QColor {};
      return nbmGreyRow && fg.isValid () ? fg : (hl.color.isValid () ? hl.color : nbm::JtdxHighlight::defaultColor ());
    };
  QColor const nbmHl = nbmHlFor (decodedText.call ());
  m_nbmBlockMark |= nbmMark;
  m_nbmMarkColor = nbmMarkColor;
  // messaggio composto della DXpedition (Fox/Hound): «A RR73; B <FOX> -10» su due righe come JTDX,
  // unite da una sottolineatura tratteggiata
  {
    static QRegularExpression const compound {R"(^(.*?)(\S+) RR73; (\S+) (<[^>]+>)\s*([+-]\d+)?(.*)$)"};
    auto const m = compound.match (message.trimmed ());
    if (m.hasMatch ())
      {
        auto const prefix = m.captured (1);
        auto const fox = m.captured (4);
        auto const keepPsk = m_nbmPskUnderline;
        auto const keepStrike = m_nbmStrike;
        auto const keepBold = m_nbmBold;
        auto const keepUnder = m_nbmUnderline;
        // revisione C13: il segno «mi chiama» (8/16) solo sul rigo indirizzato al mio nominativo
        auto const toMe = [&myCall] (QString const& call) {
            auto bare = call;
            bare.remove ('<').remove ('>');
            return myCall.size () && Radio::base_callsign (bare) == Radio::base_callsign (myCall);
          };
        if (!toMe (m.captured (2))) m_nbmBlockMark &= ~(8 | 16);
        m_nbmBlockMark |= 4;
        m_nbmToMeRow = nbmMyCallLine && toMe (m.captured (2));
        m_nbmHlColor = nbmHlFor (m.captured (2));
        // IC8TEM-Claude (30/12, voce 849, IZ7NLJ: «togliamo uno spazio dopo il tilde nel messaggio composto SMSG»): un solo
        // spazio dopo il segno del modo, come le altre righe. m_nbmCompact lo ricorda: il doppio clic rilegge le colonne intere
        auto const compactRow = [&] (QString row) {
            if (nbmJtdxStyle) m_nbmCompact = nbm::jtdxLine::compactHeader (&row);
            return row;
          };
        insertText (compactRow (prefix + m.captured (2) + ' ' + fox + " RR73" + (nbmApMark.isEmpty () ? QString {} : QString {QChar::Nbsp} + ' ' + nbmApMark)),
                    bg, fg, decodedText.call (), dxCall);   // voce 646, revisione: la marca su tutti e due i righi
        m_nbmPskUnderline = keepPsk;
        m_nbmStrike = keepStrike;
        m_nbmBold = keepBold;
        m_nbmUnderline = keepUnder;
        m_nbmBlockMark |= 4 | (toMe (m.captured (3)) ? nbmMark : (nbmMark & ~(8 | 16)));
        m_nbmMarkColor = nbmMarkColor;
        auto second = prefix + m.captured (3) + ' ' + fox;   // stessa intestazione (ora, dB, DT, DF) anche sul secondo rigo (30/11)
        if (m.captured (5).size ()) second += ' ' + m.captured (5);
        second += m.captured (6);
        m_nbmToMeRow = nbmMyCallLine && toMe (m.captured (3));
        m_nbmHlColor = nbmHlFor (m.captured (3));
        insertText (compactRow (second), bg, fg, decodedText.call (), dxCall);
        // voce 8: nella striscia «chi mi chiama» solo il rigo col mio nominativo
        if (nbmMyCallLine)
          {
            if (toMe (m.captured (2)))
              nbmNoteCallsMe (document ()->lastBlock ().previous ().text ().trimmed (), facts.sender, nbmCallsMePartner);
            else if (toMe (m.captured (3)))
              nbmNoteCallsMe (document ()->lastBlock ().text ().trimmed (), facts.sender, nbmCallsMePartner);
          }
        return true;
      }
  }
  if (nbmJtdxStyle)
    {
      // carattere di controllo dopo il messaggio: sfondo col colore della notifica, dentro il pallino LoTW;
      // poi paese DXCC e sigla a priori (a1..a9, (L)); un solo spazio fra dB e DT e dopo il segno del modo
      // IC8TEM-Claude (8/12, IC8TEM: «gli eccessivi spazi dopo la decodifica e prima del pallino ... a 42 caratteri in
      // tutte le viste. se la decodifica si allarga, metti pallino e altre info a seguire»): pallino e paese subito dopo
      // 42 caratteri, in tutte le viste (prima: dopo la riga grigia del periodo, lunga 50-52). Un messaggio piu' lungo
      // non va a capo (NoWrap) e non si taglia: pallino e paese lo seguono, solo nella sua riga (style non accorcia mai)
      auto const st = nbm::jtdxLine::style (message.trimmed (), nbmLotwDot, 44 + m_config->align_steps (), nbmMarkerColumn);
      message = st.text;
      m_nbmMarkerAt = st.marker;
      // IC8TEM-Claude (8/12, immagine di JTDX 2.2.160 rc9): un solo colore per riga, in due posti diversi.
      //  - CQ, 73, RR73: il colore riempie la riga fino al carattere di controllo, che resta bianco;
      //    grassetto se e' una novita' (nominativo nuovo grigio, quadrato nuovo su banda azzurro), normale sul
      //    verde del gia' lavorato;
      //  - gli altri messaggi (rapporti, locatori): riga bianca e carattere normale, il colore va solo nel
      //    carattere di controllo davanti al paese.
      // Le righe col mio nominativo e quelle trasmesse restano colorate per intero.
      m_nbmMarkerBg = QColor {};
      if (!nbmCq73Line && !nbmMyCallLine && !nbmTxLine)
        {
          m_nbmMarkerBg = bg.isValid () ? bg : m_nbmMarkColor;
          bg = QColor {};
          m_nbmMarkColor = QColor {};
          m_nbmBold = false;
          m_nbmStrike = m_nbmUnderline = false;
        }
      m_nbmCompact = st.compact;
      // Show DX: fino alla fine del paese (prima della sigla a priori, se c'e')
      if (nbm::workedStyle ().showDx && st.countryEnd > st.marker + 1) m_nbmShowDxEnd = st.countryEnd;
    }
  m_nbmHlColor = nbmHl;
  if (nbmWantedBold) m_nbmBold = true;   // voce 794
  insertText (nbmJtdxStyle ? message : message.trimmed (), bg, fg, decodedText.call (), dxCall);
  if (!decodesFromTop ()) nbmRemember ();
  // IC8TEM-Claude (9/12, voce 8): chi mi chiama resta in vista (striscia in cima) anche se la riga scorre via
  if (nbmMyCallLine) nbmNoteCallsMe (document ()->lastBlock ().text ().trimmed (), facts.sender, nbmCallsMePartner);
  return true;
}

void DisplayText::displayTransmittedText(QString text, QString modeTx, qint32 txFreq,
                                         bool bFastMode, double TRperiod,bool bSuperfox)
{
    QString t1=" @  ";
    if(modeTx=="FT4") t1=" +  ";
    if(modeTx.contains("FT8")) t1=" ~  ";
    if(modeTx=="JT4") t1=" $  ";
    if(modeTx=="Q65") t1=" :  ";
    if(modeTx=="JT65") t1=" #  ";
    if(modeTx=="MSK144") t1=" &  ";
    if(modeTx=="FST4") t1=" `  ";
    QString t2;
    t2 = t2.asprintf("%4d",txFreq);
    QString t;
    if(bFastMode or modeTx=="FT8" or modeTx=="FT4" or (TRperiod<60) or
       (modeTx=="Q65" and TRperiod==60)) {
      t = QDateTime::currentDateTimeUtc().toString("hhmmss") + \
        "  Tx      " + t2 + t1 + text;
    } else if(modeTx.mid(0,6)=="FT8fox") {
      t = QDateTime::currentDateTimeUtc().toString("hhmmss") + \
        " Tx" + modeTx.mid(7) + " " + text;
    } else {
      t = QDateTime::currentDateTimeUtc().toString("hhmm") + \
        "  Tx      " + t2 + t1 + text;
    }
    QColor bg;
    QColor fg;
    highlight_types types {Highlight::Tx};
    set_colours (m_config, &bg, &fg, types);
    // IC8TEM-Claude (17/12, voce 465, HideTxMessages di JTDX «Hide partially transmitted messages»): messaggio
    // cambiato entro 2 s dall'inizio della TX -> la riga TX di prima, se e' ancora l'ultima, si sostituisce
    qint64 const nbmNow = QDateTime::currentMSecsSinceEpoch ();
    // revisione: «TUNE» (Accorda premuto subito dopo) non prende il posto della riga TX
    bool const nbmFox = modeTx.startsWith (QLatin1String ("FT8fox")) || text.trimmed () == QLatin1String ("TUNE");
    if (!m_nbmLastTxLines.isEmpty ()
        && nbm::replacePreviousTx (nbm::hidePartialTx (), nbmNow - m_nbmLastTxMs,
                                   nbmLastBlockTexts (m_nbmLastTxLines.size ()) == m_nbmLastTxLines,
                                   txFreq == m_nbmLastTxFreq, nbmFox))
      {
        nbmRemoveLastBlocks (m_nbmLastTxLines.size ());
        LOG_INFO ("Riga TX interrotta sostituita (" << (nbmNow - m_nbmLastTxMs) << " ms): "
                  << m_nbmLastTxLines.join (" | ").toStdString ());
      }
    int nbmTxLines = 0;
    auto const insertText = [this, &nbmTxLines] (QString const& line, QColor bg_, QColor fg_) {
        ++nbmTxLines;
        DisplayText::insertText (line, bg_, fg_);
      };
    if(bSuperfox and t.contains(";")) {
      int i0=t.indexOf(";");
      int i1=t.indexOf("<");
      int i2=t.indexOf(">");
      QString foxcall=t.mid(i1+1,i2-i1-1);
      t2=t.left(i0).replace(" RR73", " " + foxcall + " RR73");
      QString t3=t.left(24) + t.mid(i0+2,-1).remove("<").remove(">");
      insertText (t2, bg, fg);
      insertText (t3, bg, fg);
    } else {
      // IC8TEM-Claude (4/12): SMSG della Multi Answer «A RR73; B <IC8TEM> -12»: nella finestra di
      // trasmissione su due righe come le decodifiche composte (una per corrispondente, unite dalla
      // sottolineatura tratteggiata) invece della riga grezza con «;» e «< >»
      static QRegularExpression const compound {R"(^(\S+) RR73; (\S+) <([^>]+)>\s*([+-]\d+)?\s*$)"};
      auto const header = t.left (t.size () - text.size ());
      auto const m = modeTx.startsWith (QLatin1String ("FT8fox")) ? QRegularExpressionMatch {}
                                                                  : compound.match (text.trimmed ());
      if (m.hasMatch ())
        {
          m_nbmBlockMark |= 4;
          insertText (header + m.captured (1) + ' ' + m.captured (3) + " RR73", bg, fg);
          m_nbmBlockMark |= 4;
          auto second = header + m.captured (2) + ' ' + m.captured (3);
          if (m.captured (4).size ()) second += ' ' + m.captured (4);
          insertText (second, bg, fg);
        }
      else
        insertText (t, bg, fg);
    }
    m_nbmLastTxLines = nbmLastBlockTexts (nbmTxLines);
    m_nbmLastTxMs = nbmNow;
    m_nbmLastTxFreq = txFreq;
}

// IC8TEM-Claude (17/12, voce 465): i testi delle ultime n righe del pannello, dalla piu' vecchia (vuoto se mancano)
QStringList DisplayText::nbmLastBlockTexts (int n) const
{
  QStringList out;
  auto b = document ()->lastBlock ();
  for (int i = 0; i < n && b.isValid (); ++i, b = b.previous ()) out.prepend (b.text ());
  return out.size () == n ? out : QStringList {};
}

// IC8TEM-Claude (17/12, voce 465): toglie le ultime n righe, con il ritorno a capo prima
void DisplayText::nbmRemoveLastBlocks (int n)
{
  if (n <= 0) return;
  auto b = document ()->lastBlock ();
  for (int i = 1; i < n && b.isValid (); ++i) b = b.previous ();
  if (!b.isValid ()) return;
  QTextCursor c {document ()};
  c.beginEditBlock ();   // revisione: una sola ridisposizione, come insertText
  c.setPosition (b.position () > 0 ? b.position () - 1 : 0);
  c.movePosition (QTextCursor::End, QTextCursor::KeepAnchor);
  c.removeSelectedText ();
  c.endEditBlock ();
}

void DisplayText::displayQSY(QString text)
{
  QString t = QDateTime::currentDateTimeUtc().toString("hhmmss") + "            " + text;
  insertText (t, "hotpink");
}

void DisplayText::displayHoundToBeCalled(QString t, bool bAtTop, QColor bg, QColor fg)
{
  if (bAtTop)  t = t + "\n"; // need a newline when insertion at top
  insertText(t, bg, fg, "", "", bAtTop ? QTextCursor::Start : QTextCursor::End);
}

void DisplayText::setHighlightedHoundText(QString t) {
  QColor bg=QColor{255,255,255};
  QColor fg=QColor{0,0,0};
  highlight_types types{Highlight::Call};
  set_colours(m_config, &bg, &fg, types);
  // t is multiple lines of text, each line is a hound calling
  // iterate through each line and highlight the callsign
  auto lines = t.split(QChar('\n'), SkipEmptyParts);
  clear();
  foreach (auto line, lines)
  {
    auto fields = line.split(QChar(' '), SkipEmptyParts);
    insertText(line, bg, fg, fields.first(), QString{});
  }
}

namespace
{
  void update_selection (QTextCursor& cursor, QColor const& bg, QColor const& fg)
  {
    QTextCharFormat format {cursor.charFormat ()};
    if (bg.isValid ())
      {
        format.setBackground (bg);
      }
    else
      {
        format.clearBackground ();
      }
    if (fg.isValid ())
      {
        format.setForeground (fg);
      }
    else
      {
        format.clearForeground ();
      }
    cursor.mergeCharFormat (format);
  }

  void reset_selection (QTextCursor& cursor)
  {
    // restore previous text format, we rely on the text
    // char format at he start of the selection being the
    // old one which should be the case
    auto c2 = cursor;
    c2.setPosition (c2.selectionStart ());
    cursor.setCharFormat (c2.charFormat ());
  }
}

namespace
{
  QString get_timestamp (QTextCursor& cursor)
  {
    QString timestamp;
    if (cursor.movePosition (QTextCursor::PreviousCharacter)
        && cursor.movePosition (QTextCursor::StartOfLine)
        && cursor.movePosition (QTextCursor::EndOfWord, QTextCursor::KeepAnchor)
        && cursor.hasSelection ())
      {
        timestamp = cursor.selectedText ();
        cursor.movePosition (QTextCursor::StartOfLine);
      }
    return timestamp;
  }
}

void DisplayText::highlight_callsign (QString const& callsign, QColor const& bg,
                                      QColor const& fg, bool last_period_only)
{
  auto regexp = callsign;
  if (!callsign.size () || callsign == "" || callsign == " " || callsign == "0")
    {
      return;
    }
  if (callsign == "CLEARALL!")  // programmatic means of clearing all highlighting
  {
    highlighted_calls_.clear();
    return;
  }
  // allow for hashed callsigns and escape any regexp metacharacters
  QRegularExpression target {QString {"<?"}
                             + regexp.replace (QLatin1Char {'+'}, QLatin1String {"\\+"})
                                 .replace (QLatin1Char {'.'}, QLatin1String {"\\."})
                                 .replace (QLatin1Char {'?'}, QLatin1String {"\\?"})
                             + QString {">?"}
                             , QRegularExpression::DontCaptureOption};
  QTextCharFormat old_format {currentCharFormat ()};
  QTextCursor cursor {document ()};
  if (last_period_only)
    {
      // highlight each instance of the given callsign (word) in the
      // current period
      cursor.movePosition (QTextCursor::End);
      QTextCursor period_start {cursor};
      QTextCursor prior {cursor};
      auto period_timestamp = get_timestamp (period_start);
      while (period_timestamp.size () && period_timestamp == get_timestamp (prior))
        {
          period_start = prior;
        }
      cursor = period_start;
      while (!cursor.isNull ())
        {
          cursor = document ()->find (target, cursor, QTextDocument::FindWholeWords);
          if (!cursor.isNull () && cursor.hasSelection () && !cursor.block ().blockFormat ().hasProperty (kNbmToMeProperty))
            {
              if (bg.isValid () || fg.isValid ())
                {
                  update_selection (cursor, bg, fg);
                }
              else
                {
                  reset_selection (cursor);
                }
            }
        }
    }
  else
    {
      auto pos = highlighted_calls_.find (callsign.toUpper ());
      if (bg.isValid () || fg.isValid ())
        {
          auto colours = qMakePair (bg, fg);
          if (pos == highlighted_calls_.end ())
            {
              pos = highlighted_calls_.insert (callsign.toUpper (), colours);
            }
          else
            {
              pos.value () = colours; // update colours
            }
          while (!cursor.isNull ())
            {
              cursor = document ()->find (target, cursor, QTextDocument::FindWholeWords);
              if (!cursor.isNull () && cursor.hasSelection () && !cursor.block ().blockFormat ().hasProperty (kNbmToMeProperty))
                {
                  update_selection (cursor, bg, fg);
                }
            }
        }
      else
        {
          if (pos != highlighted_calls_.end ())
            {
              highlighted_calls_.erase (pos);
            }
          QTextCursor cursor {document ()};
          while (!cursor.isNull ())
            {
              cursor = document ()->find (target, cursor, QTextDocument::FindWholeWords);
              if (!cursor.isNull () && cursor.hasSelection () && !cursor.block ().blockFormat ().hasProperty (kNbmToMeProperty))
                {
                  reset_selection (cursor);
                }
            }
        }
    }
  setCurrentCharFormat (old_format);
  nbmScrollLeft ();   // voce 132: dopo ricerche ed evidenze la vista resta a sinistra
}

void DisplayText::AudioAlerts()
{
  // IC8TEM-Claude (5/12 notte, IC8TEM: «avvisi sonori mai»): nessun avviso sonoro, qualunque sia l'impostazione
  // ereditata da JTDX; le evidenze restano solo a schermo
  return;
#ifdef WIN32
  if(m_config->alert_Enabled()) {
        QAudioOutput info(QAudioDeviceInfo::defaultOutputDevice());
        QString audioPath = m_config->voice_directory ().absolutePath () + QChar {'/'};
        QAudioFormat format;
        format.setCodec("audio/pcm");
        format.setSampleRate (48000);
        format.setChannelCount (1);
        format.setSampleSize (16);
        format.setSampleType(QAudioFormat::SignedInt);
        QAudioOutput* audio;
        audio = new QAudioOutput(format, this);
        connect(audio, SIGNAL(stateChanged(QAudio::State)), this, SLOT(handleStateChanged(QAudio::State)));
#else
  if(m_config->alert_Enabled()) {
        QString audioPath = m_config->voice_directory ().absolutePath () + QChar {'/'};
#endif
#ifdef WIN32
        QFile *effect2 = new QFile(this);
        QFile *effect3 = new QFile(this);
        QFile *effect4 = new QFile(this);
        QFile *effect5 = new QFile(this);
        QFile *effect6 = new QFile(this);
        QFile *effect7 = new QFile(this);
        QFile *effect8 = new QFile(this);
        QFile *effect9 = new QFile(this);
        QFile *effect10 = new QFile(this);
        QFile *effect11 = new QFile(this);
        QFile *effect12 = new QFile(this);
        QFile *effect13 = new QFile(this);
        effect2->setFileName(QString("%1/%2").arg(audioPath, "MyCall.wav"));
        effect3->setFileName(QString("%1/%2").arg(audioPath, "DXCC.wav"));
        effect4->setFileName(QString("%1/%2").arg(audioPath, "DXCCOnBand.wav"));
        effect5->setFileName(QString("%1/%2").arg(audioPath, "Continent.wav"));
        effect6->setFileName(QString("%1/%2").arg(audioPath, "ContinentOnBand.wav"));
        effect7->setFileName(QString("%1/%2").arg(audioPath, "CQZone.wav"));
        effect8->setFileName(QString("%1/%2").arg(audioPath, "CQZoneOnBand.wav"));
        effect9->setFileName(QString("%1/%2").arg(audioPath, "ITUZone.wav"));
        effect10->setFileName(QString("%1/%2").arg(audioPath, "ITUZoneOnBand.wav"));
        effect11->setFileName(QString("%1/%2").arg(audioPath, "Grid.wav"));
        effect12->setFileName(QString("%1/%2").arg(audioPath, "GridOnBand.wav"));
        effect13->setFileName(QString("%1/%2").arg(audioPath, "CQ.wav"));
#endif
        static int startIndex = 0;
        int nextStartIndex = startIndex +1;
        switch (startIndex) {
        case 0:
            if (play_MyCall) {
#ifdef WIN32
                effect2->open(QIODevice::ReadOnly);
                audio->start(effect2);
#else
                QSound::play(audioPath + "MyCall.wav");  // for Linux and macOS
#endif
                play_MyCall = false;
                alertsTimer.start (1000);
                startIndex = nextStartIndex;
                return;
            } else {
                nextStartIndex++;
            }
            Q_FALLTHROUGH();
        case 1:
            if (play_DXCC) {
#ifdef WIN32
                effect3->open(QIODevice::ReadOnly);
                audio->start(effect3);
#else
                QSound::play(audioPath + "DXCC.wav");  // for Linux and macOS
#endif
                play_DXCC = false;
                play_DXCCOB = false;
                alertsTimer.start (1200);
                startIndex = nextStartIndex;
                return;
            } else {
                nextStartIndex++;
            }
            Q_FALLTHROUGH();
        case 2:
            if (play_DXCCOB && !play_DXCC) {
#ifdef WIN32
                effect4->open(QIODevice::ReadOnly);
                audio->start(effect4);
#else
                QSound::play(audioPath + "DXCCOnBand.wav");  // for Linux and macOS
#endif
                play_DXCCOB = false;
                alertsTimer.start (1800);
                startIndex = nextStartIndex;
                return;
            } else {
                nextStartIndex++;
            }
            Q_FALLTHROUGH();
        case 3:
            if (play_Continent) {
#ifdef WIN32
                effect5->open(QIODevice::ReadOnly);
                audio->start(effect5);
#else
                QSound::play(audioPath + "Continent.wav");  // for Linux and macOS
#endif
                play_Continent = false;
                play_ContinentOB = false;
                play_GridOB = false;
                play_CQZOB = false;
                play_ITUZOB = false;
                alertsTimer.start (1000);
                startIndex = nextStartIndex;
                return;
            } else {
                nextStartIndex++;
            }
            Q_FALLTHROUGH();
        case 4:
            if (play_ContinentOB && !play_Continent) {
#ifdef WIN32
                effect6->open(QIODevice::ReadOnly);
                audio->start(effect6);
#else
                QSound::play(audioPath + "ContinentOnBand.wav");  // for Linux and macOS
#endif
                play_ContinentOB = false;
                play_GridOB = false;
                play_CQZOB = false;
                play_ITUZOB = false;
                alertsTimer.start (2000);
                startIndex = nextStartIndex;
                return;
            } else {
                nextStartIndex++;
            }
            Q_FALLTHROUGH();
        case 5:
            if (play_CQZ) {
#ifdef WIN32
                effect7->open(QIODevice::ReadOnly);
                audio->start(effect7);
#else
                QSound::play(audioPath + "CQZone.wav");  // for Linux and macOS
#endif
                play_CQZ = false;
                play_CQZOB = false;
                alertsTimer.start (1500);
                startIndex = nextStartIndex;
                return;
            } else {
                nextStartIndex++;
            }
            Q_FALLTHROUGH();
        case 6:
            if (play_CQZOB && !play_CQZ) {
#ifdef WIN32
                effect8->open(QIODevice::ReadOnly);
                audio->start(effect8);
#else
                QSound::play(audioPath + "CQZoneOnBand.wav");  // for Linux and macOS
#endif
                play_CQZOB = false;
                alertsTimer.start (1800);
                startIndex = nextStartIndex;
                return;
            } else {
                nextStartIndex++;
            }
            Q_FALLTHROUGH();
        case 7:
            if (play_ITUZ) {
#ifdef WIN32
                effect9->open(QIODevice::ReadOnly);
                audio->start(effect9);
#else
                QSound::play(audioPath + "ITUZone.wav");  // for Linux and macOS
#endif
                play_ITUZ = false;
                play_ITUZOB = false;
                play_GridOB = false;
                alertsTimer.start (1500);
                startIndex = nextStartIndex;
                return;
            } else {
                nextStartIndex++;
            }
            Q_FALLTHROUGH();
        case 8:
            if (play_ITUZOB && !(play_ITUZ)) {
#ifdef WIN32
                effect10->open(QIODevice::ReadOnly);
                audio->start(effect10);
#else
                QSound::play(audioPath + "ITUZoneOnBand.wav");  // for Linux and macOS
#endif
                play_ITUZOB = false;
                play_GridOB = false;
                alertsTimer.start (1900);
                startIndex = nextStartIndex;
                return;
            } else {
                nextStartIndex++;
            }
            Q_FALLTHROUGH();
        case 9:
            if (play_Grid) {
#ifdef WIN32
                effect11->open(QIODevice::ReadOnly);
                audio->start(effect11);
#else
                QSound::play(audioPath + "Grid.wav");  // for Linux and macOS
#endif
                play_Grid = false;
                play_GridOB = false;
                alertsTimer.start (1000);
                startIndex = nextStartIndex;
                return;
            } else {
                nextStartIndex++;
            }
            Q_FALLTHROUGH();
        case 10:
            if (play_GridOB && !play_Grid) {
#ifdef WIN32
                effect12->open(QIODevice::ReadOnly);
                audio->start(effect12);
#else
                QSound::play(audioPath + "GridOnBand.wav");  // for Linux and macOS
#endif
                play_GridOB = false;
                alertsTimer.start (1500);
                startIndex = nextStartIndex;
                return;
            } else {
                nextStartIndex++;
            }
            Q_FALLTHROUGH();
        case 11:
            if (play_CQ) {
#ifdef WIN32
                effect13->open(QIODevice::ReadOnly);
                audio->start(effect13);
#else
                QSound::play(audioPath + "CQ.wav");  // for Linux and macOS
#endif
                play_CQ = false;
                alertsTimer.start (1000);
                nextStartIndex++;
                return;
            } else {
                nextStartIndex++;
            }
            Q_FALLTHROUGH();
        case 12:
            // stop any running alerts timer, clear temp data, and restart alerts timer
            alertsTimer.stop ();
#ifdef WIN32
            effect2->close();
            effect2->deleteLater();
            effect3->close();
            effect3->deleteLater();
            effect4->close();
            effect4->deleteLater();
            effect5->close();
            effect5->deleteLater();
            effect6->close();
            effect6->deleteLater();
            effect7->close();
            effect7->deleteLater();
            effect8->close();
            effect8->deleteLater();
            effect9->close();
            effect9->deleteLater();
            effect10->close();
            effect10->deleteLater();
            effect11->close();
            effect11->deleteLater();
            effect12->close();
            effect12->deleteLater();
            effect13->close();
            effect13->deleteLater();
            audio->deleteLater();  // remove QAudioSink to avoid a memory leak
#endif
            alertsTimer.start (1250);
            startIndex = 0;
            return;
        }
  }
}

// voce 862: il fondo della riga alterna, un velo del colore del testo (7 parti su 100, 10 sui temi scuri)
QColor DisplayText::nbmStripeColor (QColor const& base, QColor const& text)
{
  double const k = base.lightnessF () < 0.5 ? 0.10 : 0.07;
  auto const mix = [k] (double b, double t) {return b + (t - b) * k;};
  return QColor {QColor::fromRgbF (mix (base.redF (), text.redF ()), mix (base.greenF (), text.greenF ()), mix (base.blueF (), text.blueF ())).rgb ()};
}

// si conta dall'alto: le righe nuove vanno sempre in fondo, anche con «periodo in alto», e le vecchie si tolgono 200 alla volta
// (voce 550). Cosi' quelle gia' scritte non cambiano fondo
bool DisplayText::nbmStriped (QTextBlock const& block) const
{
  return m_nbmStripes && block.blockNumber () % 2 == 1;
}

// voce 863: senza questo, QTextEdit con Ctrl e rotella ingrandiva il suo carattere e non quello delle righe
void DisplayText::wheelEvent (QWheelEvent * e)
{
  if (!(e->modifiers () & Qt::ControlModifier))
    {
      m_nbmZoomAngle = 0;
      QTextEdit::wheelEvent (e);
      return;
    }
  e->accept ();
  int const dy = e->angleDelta ().y ();
  if (dy && m_nbmZoomAngle && (dy > 0) != (m_nbmZoomAngle > 0)) m_nbmZoomAngle = 0;   // cambio di verso: si riparte
  m_nbmZoomAngle += dy;
  if (int const steps = m_nbmZoomAngle / 120)
    {
      m_nbmZoomAngle -= steps * 120;
      Q_EMIT nbmZoom (steps);
    }
}

// NBMODES: segni disegnati sopra il testo (Qt non ha sottolineature di spessore a scelta)
void DisplayText::paintEvent (QPaintEvent * e)
{
  auto const stripe = m_nbmStripes ? nbmStripeColor (palette ().base ().color (), palette ().text ().color ()) : QColor {};
  if (m_nbmStripes)   // voce 862: prima del testo e dei colori delle righe
    {
      QPainter p {viewport ()};
      int const dy = verticalScrollBar ()->value ();
      for (auto b = cursorForPosition (QPoint {0, 0}).block (); b.isValid (); b = b.next ())
        {
          auto const r = document ()->documentLayout ()->blockBoundingRect (b).translated (0, -dy);
          if (r.top () > e->rect ().bottom ()) break;
          if (r.bottom () >= e->rect ().top () && nbmStriped (b))
            p.fillRect (QRectF {0., r.top (), qreal (viewport ()->width ()), r.height ()}, stripe);
        }
    }
  QTextEdit::paintEvent (e);
  QPainter p {viewport ()};
  auto * layout = document ()->documentLayout ();
  int const dy = verticalScrollBar ()->value ();
  int const dx = horizontalScrollBar ()->value ();
  auto const top = cursorForPosition (QPoint {0, 0}).block ();
  for (auto b = top; b.isValid (); b = b.next ())
    {
      auto const r = layout->blockBoundingRect (b).translated (-dx, -dy);
      if (r.top () > viewport ()->height ()) break;
      // voce 550: fuori dalla zona da ridisegnare non si vede niente (4 px di margine per i segni sotto la riga)
      if (r.top () - 4 > e->rect ().bottom ()) break;
      int const st = b.userState ();
      if (r.bottom () + 4 < e->rect ().top ())
        {
          // rombo e quadratini accendono l'antialiasing anche per le righe sotto: resta cosi' pure se la riga si salta,
          // altrimenti un ridisegno parziale darebbe linee diverse da quello intero
          if (st > 0 && ((st & (2 | 8 | 16)) || ((st & 32) && dynamic_cast<NbmMarkData *> (b.userData ()))))
            p.setRenderHint (QPainter::Antialiasing);
          continue;
        }
      // voce 109: riga piu' larga del pannello: «…» al taglio e pallino riportato dentro la vista
      auto const fit = nbmRowFit (b);
      if (fit.elided)
        {
          auto const line = b.layout ()->lineAt (0);
          qreal const lineTop = b.layout ()->position ().y () - dy + line.y ();
          qreal const base = lineTop + line.ascent ();
          auto const backOf = [&b, &stripe, this] (QTextCharFormat const& cf) {
              if (cf.background ().style () != Qt::NoBrush) return cf.background ();
              if (b.blockFormat ().background ().style () != Qt::NoBrush) return b.blockFormat ().background ();
              if (nbmStriped (b)) return QBrush {stripe};   // voce 862
              return palette ().base ();
            };
          auto const formatAt = [&b] (int i) {
              QTextCursor c {b};
              c.setPosition (b.position () + qBound (1, i + 1, b.length () - 1));
              return c.charFormat ();
            };
          auto const cf = formatAt (fit.cutAt);
          p.fillRect (QRectF {qreal (fit.cutX), r.top (), qreal (viewport ()->width () - fit.cutX), r.height ()}, backOf (cf));
          p.setFont (cf.font ());
          p.setPen (cf.foreground ().style () != Qt::NoBrush ? cf.foreground ().color () : palette ().text ().color ());
          p.drawText (QPointF {fit.cutX + 1.0, base}, QString {QChar {0x2026}});
          if (fit.markerX >= 0 && fit.markerAt >= 0)
            {
              auto const mf = formatAt (fit.markerAt);
              p.fillRect (QRectF {qreal (fit.markerX), lineTop, qreal (fit.markerW), line.height ()}, backOf (mf));
              auto const ch = b.text ().at (fit.markerAt);
              if (!ch.isSpace ())
                {
                  p.setFont (mf.font ());
                  p.setPen (mf.foreground ().style () != Qt::NoBrush ? mf.foreground ().color () : palette ().text ().color ());
                  p.drawText (QPointF {qreal (fit.markerX), base}, QString {ch});
                }
            }
        }
      if (st <= 0) continue;
      // fine del testo per i segni dopo la riga (sulla riga tagliata: dopo «…» e il pallino)
      auto const textEndOf = [&] {
          if (fit.elided) return qreal (fit.marksX);
          qreal e = r.left () + document ()->documentMargin ();
          if (b.layout () && b.layout ()->lineCount ()) e += b.layout ()->lineAt (b.layout ()->lineCount () - 1).naturalTextWidth ();
          return e;
        };
      qreal const y = r.bottom () - 1.5;
      if (st & 1)
        {
          // gialla spessa: 3 volte la sottolineatura normale
          QFontMetricsF fm {char_font_};
          qreal const w = qMax (3.0, 3 * fm.lineWidth ());
          p.fillRect (QRectF {r.left () + 2, y - w + 1, r.width () - 4, w}, QColor {0xff, 0xc8, 0x00});
        }
      if (st & 2)
        {
          // rombo giallo subito dopo il testo della riga
          qreal const textEnd = textEndOf ();
          qreal const h = r.height () * 0.6, cx = textEnd + 6 + h / 2, cy = r.center ().y ();
          QPolygonF d;
          d << QPointF {cx, cy - h / 2} << QPointF {cx + h / 2, cy} << QPointF {cx, cy + h / 2} << QPointF {cx - h / 2, cy};
          p.setRenderHint (QPainter::Antialiasing);
          p.setPen (QPen {QColor {0x9a, 0x6a, 0x00}, 1});
          p.setBrush (QColor {0xff, 0xc8, 0x00});
          p.drawPolygon (d);
        }
      // IC8TEM-Claude (4/12, C13): segni JTDX a fine riga (rosso: mi chiamano; blu: il DX del QSO
      // in corso; colore della novita': altri messaggi standard), dopo il rombo se c'e'
      if (st & (8 | 16 | 32))
        {
          qreal const textEnd = textEndOf ();
          qreal const h = r.height () * 0.7;
          qreal x = textEnd + 6 + ((st & 2) ? r.height () * 0.6 + 6 : 0);
          auto box = [&] (QColor const& c) {
              p.setRenderHint (QPainter::Antialiasing);
              p.setPen (Qt::NoPen);
              p.setBrush (c);
              p.drawRoundedRect (QRectF {x, r.center ().y () - h / 2, h * 0.6, h}, 2, 2);
              x += h * 0.6 + 4;
            };
          if (st & 8) box (QColor {0xe0, 0x20, 0x20});
          if (st & 16) box (QColor {0x20, 0x60, 0xe0});
          if (st & 32)
            if (auto * d = dynamic_cast<NbmMarkData *> (b.userData ())) box (d->color);
        }
      if (st & 4)
        {
          QPen pen {QColor {0x50, 0x50, 0x50}, 1, Qt::DashLine};
          p.setPen (pen);
          p.drawLine (QPointF {r.left () + 2, y}, QPointF {r.right () - 2, y});
        }
    }
}
