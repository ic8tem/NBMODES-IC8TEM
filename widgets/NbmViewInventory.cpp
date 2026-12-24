// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (24/12, voci 740 e 741, IC8TEM: «viste JTDX, MSHV e compatta: portarci i comandi che oggi si trovano solo
// nella vista normale», «schermi piccoli: più righe di decodifica»): strumento di prova. Passa per le viste e i modi chiesti
// e scrive i comandi che si vedono e quante righe di decodifica entrano; con una cartella salva anche le foto. Gira solo
// con NBM_TEST_GUI e --test-mode (nbm1024Setup): NBM_INV=<file.txt>, NBM_INV_SIZES, NBM_INV_VIEWS, NBM_INV_MODES, NBM_INV_MENU, NBM_INV_GRAB.
#include "NbmViewInventory.hpp"

#include <memory>

#include <QAbstractButton>
#include <QAbstractSlider>
#include <QAbstractSpinBox>
#include <QAbstractTextDocumentLayout>
#include <QAction>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFontInfo>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextEdit>
#include <QTimer>
#include <QToolButton>

namespace
{
  QStringList list (char const * env, char const * def)
  {
    return qEnvironmentVariable (env, QString::fromLatin1 (def)).split (QLatin1Char {','}, Qt::SkipEmptyParts);
  }

  QString one (QString s)
  {
    return s.replace (QLatin1Char {'\n'}, QLatin1Char {' '}).replace (QLatin1Char {'\t'}, QLatin1Char {' '}).simplified ();
  }

  // righe intere: altezza del pannello diviso quella di una riga vera (la prima col testo)
  QString rows (QTextEdit * e)
  {
    if (!e || !e->isVisible ()) return QStringLiteral ("nascosto");
    qreal line = e->fontMetrics ().lineSpacing ();
    for (auto b = e->document ()->begin (); b.isValid (); b = b.next ())
      if (b.text ().size () > 10 && b.layout () && b.layout ()->lineCount () == 1)
        {
          auto * dl = e->document ()->documentLayout ();
          line = dl->blockBoundingRect (b).height ();
          // il passo vero fra due righe: con l'altezza fissa (voce 740) e' meno dell'altezza del blocco
          if (auto const next = b.next (); next.isValid ()) line = dl->blockBoundingRect (next).top () - dl->blockBoundingRect (b).top ();
          break;
        }
    return QStringLiteral ("%1 righe, %2 caratteri (%3x%4 px, riga %5 px, %6 %7 pt)").arg (int (e->viewport ()->height () / std::max (1., line)))
      .arg (e->viewport ()->width () / std::max (1, e->fontMetrics ().horizontalAdvance (QLatin1Char {'0'})))
      .arg (e->viewport ()->width ()).arg (e->viewport ()->height ()).arg (line).arg (QFontInfo {e->font ()}.family ()).arg (e->font ().pointSize ());
  }

  QString value (QWidget * w)
  {
    if (auto * b = qobject_cast<QAbstractButton *> (w)) return b->text ();
    if (auto * c = qobject_cast<QComboBox *> (w)) return c->currentText ();
    if (auto * s = qobject_cast<QAbstractSpinBox *> (w)) return s->text ();
    if (auto * e = qobject_cast<QLineEdit *> (w)) return e->placeholderText ().isEmpty () ? e->text () : e->placeholderText ();
    if (auto * l = qobject_cast<QLabel *> (w)) return l->text ();
    return {};
  }

  // i comandi che l'operatore vede davvero, uno per riga: vista, modo, nome, tipo, scritta, posto, fumetto
  void dump (QWidget * win, QString const& head, QStringList& out)
  {
    for (auto * w : win->findChildren<QWidget *> ())
      {
        bool const label = qobject_cast<QLabel *> (w) && (w->cursor ().shape () == Qt::PointingHandCursor || w->objectName () == QLatin1String ("nbmClock"));
        bool const kind = qobject_cast<QAbstractButton *> (w) || qobject_cast<QComboBox *> (w) || qobject_cast<QAbstractSpinBox *> (w)
          || qobject_cast<QLineEdit *> (w) || (qobject_cast<QAbstractSlider *> (w) && !qobject_cast<QScrollBar *> (w)) || label;
        if (!kind || !w->isVisible () || w->window () != win) continue;
        auto * up = w->parentWidget ();
        if (qobject_cast<QAbstractSpinBox *> (up) || qobject_cast<QComboBox *> (up)) continue;   // pezzi di un altro comando
        auto const part = w->visibleRegion ().boundingRect ();
        QRect const r {w->mapTo (win, QPoint {}), w->size ()};
        out << QStringList {head, w->objectName (), QString::fromLatin1 (w->metaObject ()->className ()), one (value (w)),
                            QStringLiteral ("%1,%2 %3x%4").arg (r.x ()).arg (r.y ()).arg (r.width ()).arg (r.height ()),
                            part.isEmpty () ? QStringLiteral ("fuori") : part.size () == w->size () ? QStringLiteral ("intero") : QStringLiteral ("a meta'"),
                            w->isEnabled () ? QStringLiteral ("si'") : QStringLiteral ("grigio"), up ? up->objectName () : QString {}, one (w->toolTip ()).left (160)}
                 .join (QLatin1Char {'\t'});
      }
  }

  // le voci dei menu di quella vista, coi sottomenu riempiti come quando si aprono
  void dumpMenu (QMenu * m, QString const& path, QString const& head, QStringList& out, int depth = 0)
  {
    if (!m || depth > 5) return;
    QMetaObject::invokeMethod (m, "aboutToShow", Qt::DirectConnection);
    for (auto * a : m->actions ())
      if (a->isVisible () && !a->isSeparator ())
        {
          auto const p = path + QStringLiteral (" > ") + one (QString {a->text ()}.remove (QLatin1Char {'&'}));
          out << QStringLiteral ("M\t%1\t%2\t%3").arg (head, a->objectName (), p);
          if (a->menu ()) dumpMenu (a->menu (), p, head, out, depth + 1);
        }
  }
}

void nbmViewInventory (QMainWindow * win, QString const& file, std::function<void ()> const& quiet)
{
  struct Step {QString size, view, mode;};
  auto steps = std::make_shared<QList<Step>> ();
  for (auto const& s : list ("NBM_INV_SIZES", "1366x768"))
    for (auto const& v : list ("NBM_INV_VIEWS", "Normal,Compact,1024,Jtdx,Mshv"))
      for (auto const& m : list ("NBM_INV_MODES", "FT8")) *steps << Step {s, v, m};
  auto out = std::make_shared<QStringList> ();
  auto run = std::make_shared<std::function<void (int)>> ();
  *run = [=] (int i) {
      if (i >= steps->size ())
        {
          QFile f {file};
          if (f.open (QIODevice::WriteOnly | QIODevice::Truncate)) f.write (out->join (QLatin1Char {'\n'}).toUtf8 () + '\n');
          QCoreApplication::exit (0);
          return;
        }
      auto const st = steps->at (i);
      auto trigger = [win] (QString const& name) {
          auto * a = win->findChild<QAction *> (name);
          if (a && !a->isChecked ()) a->trigger ();
          return a != nullptr;
        };
      auto size = [win, st] {
          auto const wh = st.size.split (QLatin1Char {'x'});
          if (win->isMaximized ()) win->showNormal ();
          win->resize (wh.value (0).toInt (), wh.value (1).toInt ());
        };
      quiet ();
      size ();
      bool const known = trigger (QStringLiteral ("nbmActView") + st.view);
      // il cambio di modo puo' aprire una finestra modale: parte da solo, la prova va avanti
      QTimer::singleShot (1500, win, [trigger, st] {trigger (QStringLiteral ("action") + st.mode);});
      QTimer::singleShot (4000, win, [quiet, size] {quiet (); size ();});
      QTimer::singleShot (7500, win, [=] {
          quiet ();
          auto const head = QStringLiteral ("%1\t%2\t%3").arg (st.size, st.view, st.mode);
          *out << QStringLiteral ("#\t%1\tfinestra %2x%3%4\tbanda %5\tRX %6").arg (head).arg (win->width ()).arg (win->height ())
            .arg (known ? QString {} : QStringLiteral (" VISTA SCONOSCIUTA"))
            .arg (rows (win->findChild<QTextEdit *> (QStringLiteral ("decodedTextBrowser"))), rows (win->findChild<QTextEdit *> (QStringLiteral ("decodedTextBrowser2"))));
          dump (win, head, *out);
          if (qEnvironmentVariableIsSet ("NBM_INV_MENU"))
            {
              auto * burger = win->findChild<QToolButton *> (QStringLiteral ("nbmHamburger"));
              if (burger && burger->isVisible ()) dumpMenu (burger->menu (), QStringLiteral ("menu"), head, *out);
              else if (auto * bar = win->menuBar ())
                for (auto * a : bar->actions ())
                  if (a->isVisible ()) dumpMenu (a->menu (), one (QString {a->text ()}.remove (QLatin1Char {'&'})), head, *out);
            }
          auto const dir = qEnvironmentVariable ("NBM_INV_GRAB");
          if (!dir.isEmpty () && QDir {}.mkpath (dir)) win->grab ().save (QDir {dir}.filePath (QStringLiteral ("%1-%2-%3.png").arg (st.view, st.mode, st.size)));
          (*run) (i + 1);
        });
    };
  (*run) (0);
}
