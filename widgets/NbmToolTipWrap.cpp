// IC8TEM-Claude (9/12, voce 88): fumetti su piu' righe in tutto il programma (vedi NbmToolTipWrap.hpp)
#include "NbmToolTipWrap.hpp"
#include "NbmMenuTips.hpp"

#include <QAction>
#include <QApplication>
#include <QCursor>
#include <QDir>
#include <QEvent>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QHelpEvent>
#include <QLabel>
#include <QMenu>
#include <QPainter>
#include <QPixmap>
#include <QPointer>
#include <QRegularExpression>
#include <QScreen>
#include <QSet>
#include <QStringList>
#include <QTextDocument>
#include <QTimer>
#include <QToolTip>
#include <QVector>
#include <QWidget>

#include <algorithm>

#include "Logger.hpp"

namespace
{
  char const * const doneProperty {"_nbm_tip_wrap_done"};

  int widestLine (QString const& text, QFontMetrics const& fm)
  {
    int widest {0};
    for (auto const& line : text.split (QLatin1Char {'\n'}))
      {
        widest = std::max (widest, fm.horizontalAdvance (line));
      }
    return widest;
  }

  // l'etichetta e' il fumetto di Qt (QTipLabel), non una QLabel qualsiasi
  bool isTipLabel (QObject * o)
  {
    return o->isWidgetType () && o->inherits ("QTipLabel");
  }

  void keepOnScreen (QWidget * tip)
  {
    QPoint const cursor = QCursor::pos ();
    QScreen * screen = QGuiApplication::screenAt (tip->geometry ().center ());
    if (!screen) screen = QGuiApplication::screenAt (cursor);
    if (!screen) screen = QGuiApplication::primaryScreen ();
    if (!screen) return;
    QRect const av = screen->availableGeometry ();
    QRect const g = tip->geometry ();
    int x = g.x ();
    int y = g.y ();
    if (x + g.width () > av.right ()) x = std::max (av.left (), av.right () - g.width ());
    if (y + g.height () > av.bottom ())
      {
        // come Qt: se sotto non c'e' posto il fumetto va sopra il puntatore
        y = cursor.y () - g.height () - 4;
        if (y < av.top ()) y = std::max (av.top (), av.bottom () - g.height ());
      }
    if (x != g.x () || y != g.y ()) tip->move (x, y);
  }

  class ToolTipWrapFilter final
    : public QObject
  {
  public:
    ToolTipWrapFilter (bool wrap, QObject * parent) : QObject {parent}, wrap_ {wrap} {}

    bool eventFilter (QObject * o, QEvent * e) override
    {
      auto const type = e->type ();
      // voce 412: i fumetti di tutti i menu passano da qui
      if (type == QEvent::ToolTip)
        {
          auto * menu = qobject_cast<QMenu *> (o);
          return menu && nbm::showMenuToolTip (menu, static_cast<QHelpEvent *> (e));
        }
      if (wrap_ && (type == QEvent::Show || type == QEvent::Resize) && !busy_ && isTipLabel (o))
        {
          auto * label = static_cast<QLabel *> (o);
          // Resize di un fumetto gia' visibile = Qt riusa il fumetto con un testo nuovo
          // (QTipLabel::reuseTip); al primo giro ci pensa lo Show, quando il testo c'e' gia'
          if (type == QEvent::Show || label->isVisible ())
            {
              busy_ = true;
              bool const changed = nbm::applyToolTipWrap (label);
              // nel riuso Qt rimette a posto il fumetto subito dopo (placeTip); allo Show no
              if (changed && type == QEvent::Show) keepOnScreen (label);
              busy_ = false;
            }
        }
      return false;
    }

  private:
    bool wrap_ {true};
    bool busy_ {false};
  };

  // ---- aggancio di prova (NBM_TEST_GUI + NBM_TIP_SHOTS): fotografa fumetti aperti ----

  QWidget * visibleTip ()
  {
    for (auto * w : QApplication::topLevelWidgets ())
      if (isTipLabel (w) && w->isVisible ()) return w;
    return nullptr;
  }

  QString fileSafe (QString s)
  {
    s.replace (QRegularExpression {QStringLiteral ("[^A-Za-z0-9_-]+")}, QStringLiteral ("_"));
    return s.left (40);
  }

  class TipShots final
    : public QObject
  {
  public:
    explicit TipShots (QObject * parent)
      : QObject {parent}
      , dir_ {qEnvironmentVariable ("NBM_TIP_SHOTS")}
    {
      QDir {}.mkpath (dir_);
      bool ok {false};
      int const delay = qEnvironmentVariableIntValue ("NBM_TIP_DELAY", &ok);
      QTimer::singleShot (ok ? delay : 7000, this, [this] {start ();});
    }

  private:
    void start ()
    {
      for (auto * w : QApplication::topLevelWidgets ())
        if (w->isVisible ()) before_.insert (w);
      auto const action = qEnvironmentVariable ("NBM_TIP_ACTION");
      if (!action.isEmpty ())
        {
          QAction * found = nullptr;
          for (auto * w : QApplication::topLevelWidgets ())
            if (!found) found = w->findChild<QAction *> (action);
          LOG_INFO ("Fumetti, prova: azione " << action.toStdString () << (found ? " avviata" : " NON trovata"));
          if (found)
            {
              found->trigger ();
              onlyNew_ = true;
            }
        }
      QTimer::singleShot (1500, this, [this] {pick ();});
    }

    void pick ()
    {
      auto const names = qEnvironmentVariable ("NBM_TIP_NAMES").split (QLatin1Char {','}, Qt::SkipEmptyParts);
      bool ok {false};
      int count = qEnvironmentVariableIntValue ("NBM_TIP_COUNT", &ok);
      if (!ok || count < 1) count = 3;
      QVector<QPair<int, QWidget *>> found;
      for (auto * top : QApplication::topLevelWidgets ())
        {
          if (!top->isVisible () || isTipLabel (top)) continue;
          if (onlyNew_ && before_.contains (top)) continue;
          auto all = top->findChildren<QWidget *> ();
          all.prepend (top);
          for (auto * w : all)
            {
              if (!w->isVisible () || w->toolTip ().isEmpty ()) continue;
              if (!names.isEmpty ())
                {
                  int const at = names.indexOf (w->objectName ());
                  if (at >= 0) found.append ({-at, w});
                  continue;
                }
              if (Qt::mightBeRichText (w->toolTip ())) continue;
              found.append ({widestLine (w->toolTip (), QFontMetrics {QToolTip::font ()}), w});
            }
        }
      std::stable_sort (found.begin (), found.end (), [] (auto const& a, auto const& b) {return a.first > b.first;});
      // stesso testo una volta sola (p. es. etichetta e campo accanto)
      QSet<QString> seen;
      for (auto const& f : found)
        if (queue_.size () < count && !seen.contains (f.second->toolTip ()))
          {
            seen.insert (f.second->toolTip ());
            queue_.append (f.second);
          }
      LOG_INFO ("Fumetti, prova: " << queue_.size () << " fumetti da fotografare in " << dir_.toStdString ());
      next ();
    }

    void next ()
    {
      while (!queue_.isEmpty () && !queue_.first ()) queue_.removeFirst ();
      if (queue_.isEmpty ())
        {
          LOG_INFO ("Fumetti, prova: finito");
          if (qEnvironmentVariableIsSet ("NBM_TIP_QUIT")) QTimer::singleShot (300, qApp, &QCoreApplication::quit);
          return;
        }
      QPointer<QWidget> w = queue_.takeFirst ();
      ++index_;
      w->window ()->raise ();
      w->window ()->activateWindow ();
      QPoint const local {w->width () / 2, w->height () / 2};
      // lo stesso evento che manda Qt quando il puntatore si ferma: passa dal filtro come nell'uso vero
      QHelpEvent help {QEvent::ToolTip, local, w->mapToGlobal (local)};
      QApplication::sendEvent (w, &help);
      QTimer::singleShot (1000, this, [this, w] {
          if (w) shoot (w);
          QToolTip::hideText ();
          QTimer::singleShot (500, this, [this] {next ();});
        });
    }

    void shoot (QWidget * w)
    {
      QWidget * win = w->window ();
      QPixmap const winShot = win->grab ();
      QWidget * tip = visibleTip ();
      QPoint const winAt = win->mapToGlobal (QPoint {0, 0});
      QRect all {winAt, winShot.size () / winShot.devicePixelRatio ()};
      if (tip) all = all.united (tip->geometry ());
      QPixmap shot {all.size ()};
      shot.fill (Qt::white);
      QPainter p {&shot};
      p.drawPixmap (winAt - all.topLeft (), winShot);
      if (tip) p.drawPixmap (tip->geometry ().topLeft () - all.topLeft (), tip->grab ());
      p.end ();
      auto const name = w->objectName ().isEmpty () ? QString::fromLatin1 (w->metaObject ()->className ()) : w->objectName ();
      auto const file = QDir {dir_}.filePath (QStringLiteral ("tip-%1-%2.png").arg (index_).arg (fileSafe (name)));
      bool const ok = shot.save (file);
      LOG_INFO ("Fumetti, prova: " << name.toStdString () << " fumetto "
                << (tip ? QStringLiteral ("%1x%2").arg (tip->width ()).arg (tip->height ()).toStdString () : std::string {"NON aperto"})
                << (ok ? ", foto " : ", foto NON salvata ") << file.toStdString ());
    }

    QString dir_;
    QSet<QWidget *> before_;
    bool onlyNew_ {false};
    QList<QPointer<QWidget>> queue_;
    int index_ {0};
  };
}

namespace nbm
{
  QString toolTipRichText (QString const& plain)
  {
    QString text = plain;
    text.replace (QStringLiteral ("\r\n"), QStringLiteral ("\n"));
    while (text.endsWith (QLatin1Char {'\n'})) text.chop (1);
    return QStringLiteral ("<p style='white-space:pre-wrap'>") + text.toHtmlEscaped () + QStringLiteral ("</p>");
  }

  ToolTipWrap toolTipWrapDecision (QString const& text, QFontMetrics const& fm, int maxWidth, QString * wrapped)
  {
    if (text.trimmed ().isEmpty ()) return ToolTipWrap::Unchanged;
    if (Qt::mightBeRichText (text))
      {
        // HTML: il testo resta com'e'; solo una larghezza massima, ma non per tabelle,
        // testo preformattato o «nowrap», dove chi l'ha scritto vuole le righe intere
        static QRegularExpression const keepAsIs {QStringLiteral ("<\\s*(table|pre)\\b|nowrap|white-space\\s*:\\s*pre\\s*[;'\"]"),
                                                   QRegularExpression::CaseInsensitiveOption};
        return text.contains (keepAsIs) ? ToolTipWrap::Unchanged : ToolTipWrap::CapHtml;
      }
    QString plain = text;
    plain.replace (QStringLiteral ("\r\n"), QStringLiteral ("\n"));
    if (widestLine (plain, fm) <= maxWidth) return ToolTipWrap::Unchanged;
    if (wrapped) *wrapped = toolTipRichText (plain);
    return ToolTipWrap::WrapPlain;
  }

  bool applyToolTipWrap (QLabel * label, int maxWidth)
  {
    if (!label) return false;
    QString const text = label->text ();
    if (text.isEmpty () || label->property (doneProperty).toString () == text) return false;
    QString wrapped;
    auto const decision = toolTipWrapDecision (text, QFontMetrics {label->font ()}, maxWidth, &wrapped);
    if (decision == ToolTipWrap::Unchanged) return false;
    label->setWordWrap (true);
    if (decision == ToolTipWrap::WrapPlain) label->setText (wrapped);
    label->setProperty (doneProperty, label->text ());
    // larghezza dell'etichetta = testo al massimo maxWidth + bordi; altezza di conseguenza
    QMargins const m = label->contentsMargins ();
    int const frame = m.left () + m.right () + 2 * label->margin () + 2 * std::max (0, label->indent ());
    QSize size = label->sizeHint ();
    // testo semplice: la riga era piu' larga di maxWidth, quindi si usa tutta la larghezza
    // (Qt da solo lo stringerebbe a circa 250 px, troppe righe corte)
    if (decision == ToolTipWrap::WrapPlain || size.width () > maxWidth + frame)
      {
        int const w = maxWidth + frame;
        size = QSize {w, label->heightForWidth (w)};
      }
    else if (decision == ToolTipWrap::CapHtml)
      {
        return false;   // HTML gia' stretto: Qt l'ha gia' misurato, nulla da fare
      }
    label->resize (size + QSize {1, 0});   // +1 come QTipLabel::updateSize
    return true;
  }

  void installToolTipWrap (QApplication * app)
  {
    if (!app) return;
    bool const wrap = qEnvironmentVariable ("NBM_TIP_WRAP") != QLatin1String {"0"};
    if (!wrap) LOG_INFO ("Fumetti: a capo automatico spento (NBM_TIP_WRAP=0)");
    app->installEventFilter (new ToolTipWrapFilter {wrap, app});
    if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_TIP_SHOTS"))
      {
        new TipShots {app};
      }
  }
}
