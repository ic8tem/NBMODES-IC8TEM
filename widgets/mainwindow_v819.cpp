// IC8TEM-Claude (29/12, voce 819, IC8TEM: «verifica se tutte le GUI rispettano le regole delle percentuali»): prova generale
// senza schermo, solo con NBM_TEST_GUI (ctest test_wsjtx_percent_*). Per una vista e piu' modi la finestra si stringe e poi si
// allarga; a ogni misura nessun comando esce, si copre, si taglia o perde un pezzo di scritta, i comandi TX (e H e SH in FT8 e
// FT4) si vedono interi, e tornando alla stessa misura ogni comando e' dov'era. Niente radio e niente TX
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QAbstractScrollArea>
#include <QAction>
#include <QCoreApplication>
#include <QFile>
#include <QHash>
#include <QScrollBar>
#include <QStyleOptionButton>
#include <QTabBar>
#include <QTextStream>
#include <QTimer>

#include <functional>
#include <memory>

#include "Logger.hpp"
#include "widgets/NbmShrinkButton.hpp"

namespace
{
  QList<QWidget *> controls (QMainWindow * win)
  {
    QList<QWidget *> out;
    for (auto * w : win->findChildren<QWidget *> ())
      {
        bool const mine = qobject_cast<QAbstractButton *> (w) || qobject_cast<QComboBox *> (w) || qobject_cast<QAbstractSpinBox *> (w)
            || qobject_cast<QLineEdit *> (w) || (qobject_cast<QAbstractSlider *> (w) && !qobject_cast<QScrollBar *> (w));
        if (!mine || !w->isVisible () || w->window () != win) continue;
        auto * p = w->parentWidget ();
        if (qobject_cast<QAbstractSpinBox *> (p) || qobject_cast<QComboBox *> (p) || qobject_cast<QTabBar *> (p)) continue;
        // il pulsante di serie dei menu che non entrano, e la «×» dentro la casella del nominativo
        if (w->objectName () == QLatin1String ("qt_menubar_ext_button") || w->objectName () == QLatin1String ("nbmClearDx")) continue;
        out << w;
      }
    return out;
  }

  QRect rectIn (QWidget * w, QWidget * win) {return {w->mapTo (win, QPoint {}), w->size ()};}

  QString nameOf (QWidget * w)
  {
    if (!w->objectName ().isEmpty ()) return w->objectName ();
    auto * b = qobject_cast<QAbstractButton *> (w);
    return QString::fromLatin1 (w->metaObject ()->className ()) + (b ? QLatin1Char (':') + b->text () : QString {});
  }

  bool scrolls (QWidget * w)
  {
    for (auto * p = w->parentWidget (); p; p = p->parentWidget ()) if (qobject_cast<QAbstractScrollArea *> (p)) return true;
    return false;
  }

  // la scritta di un pulsante non ci sta: quanto le serve e quanto ha
  bool textCut (QWidget * w, int * need, int * have)
  {
    auto * b = qobject_cast<QPushButton *> (w);
    if (!b || b->text ().isEmpty () || b->sizePolicy ().horizontalPolicy () == QSizePolicy::Ignored) return false;
    if (b->property ("nbmShrink").toBool ())
      {
        *need = nbm::shrink::minWidth (b, b->text ());
        *have = b->width ();
      }
    else
      {
        QStyleOptionButton o;
        o.initFrom (b);
        o.text = b->text ();
        *have = b->style ()->subElementRect (QStyle::SE_PushButtonContents, &o, b).width ();
        *need = b->fontMetrics ().horizontalAdvance (QString {b->text ()}.remove (QLatin1Char ('&')));
      }
    return *need > *have + 1;
  }
}

void MainWindow::nbmPercentCheck (QString const& file)
{
  struct State
  {
    QStringList lines;
    int errors {0};
    QHash<QString, QHash<QString, QRect>> seen;   // modo e misura -> dov'era ogni comando scendendo
  };
  auto st = std::make_shared<State> ();
  auto bad = [st] (QString const& what) {st->lines << QStringLiteral ("ERRORE ") + what; ++st->errors;};
  auto const view = qEnvironmentVariable ("NBM_V819_VIEW", "Normal");
  auto const modes = qEnvironmentVariable ("NBM_V819_MODES", "FT8").split (QLatin1Char (','));
  auto const sizes = qEnvironmentVariable ("NBM_V819_SIZES", "1920x1080,1366x705,1024x705,800x640").split (QLatin1Char (','));
  auto act = [this, bad] (QString const& name) {
      auto * a = findChild<QAction *> (name);
      if (!a) bad (QStringLiteral ("manca l'azione ") + name);
      else if (!a->isChecked ()) a->trigger ();
    };

  auto look = [this, st, bad, view] (QString const& mode, QString const& size, bool back) {
      QString const at = view + QLatin1Char (' ') + mode + QLatin1Char (' ') + size + (back ? QStringLiteral (" allargando") : QStringLiteral (" stringendo"));
      int const before = st->errors;
      // la finestra non deve rifiutare la misura (il minimo del programma e' 750 px di larghezza)
      if (QSize const want {size.section (QLatin1Char ('x'), 0, 0).toInt (), size.section (QLatin1Char ('x'), 1, 1).toInt ()}; want != this->size ())
        bad (at + QStringLiteral (": la finestra resta %1x%2").arg (width ()).arg (height ()));
      auto const all = controls (this);
      QHash<QString, QRect> now;
      QHash<QString, int> twins;
      auto const panes = ui->decodes_splitter->sizes ();
      now.insert (QStringLiteral ("divisore"), {0, 0, panes.value (0), panes.value (1)});
      QList<QRect> shown;
      for (auto * w : all)
        {
          QRect const r = rectIn (w, this);
          QRect const v = w->visibleRegion ().boundingRect ();
          QString const n = nameOf (w);
          now.insert (n + QLatin1Char ('#') + QString::number (twins[n]++), r);
          bool const inScroll = scrolls (w);
          if (!inScroll && !rect ().contains (r)) bad (at + QStringLiteral (": esce ") + n);
          else if (!inScroll && (v.width () < w->width () - 1 || v.height () < w->height () - 1)) bad (at + QStringLiteral (": tagliato ") + n);
          int need = 0, have = 0;
          if (textCut (w, &need, &have)) bad (at + QStringLiteral (": scritta tagliata %1 (%2 px, ne ha %3)").arg (n).arg (need).arg (have));
          QRect const seen = v.isEmpty () ? QRect {} : v.translated (r.topLeft ());
          for (int i = 0; i < shown.size (); ++i)
            {
              QRect const x = shown[i] & seen;
              if (x.width () > 1 && x.height () > 1 && !all[i]->isAncestorOf (w) && !w->isAncestorOf (all[i]))
                bad (at + QStringLiteral (": si coprono %1 e %2").arg (nameOf (all[i]), n));
            }
          shown << seen;
        }
      // comandi TX sempre a vista (Accorda nella 1024 sta nella tendina «Altro…», scelta della voce 528)
      auto whole = [this] (QWidget * w) {
          return w && w->isVisible () && w->window () == this && w->visibleRegion ().boundingRect ().size () == w->size ();
        };
      if (ui->autoButton->window () == this)
        for (QPushButton * b : std::initializer_list<QPushButton *> {ui->autoButton, ui->stopTxButton, ui->monitorButton, ui->tuneButton})
          if (!(b == ui->tuneButton && view == QLatin1String ("1024")) && !whole (b)) bad (at + QStringLiteral (": non si vede intero ") + b->objectName ());
      if (mode == QLatin1String ("FT8") || mode == QLatin1String ("FT4"))
        {
          bool pair = false;
          for (auto * p : findChildren<QWidget *> ())
            if (p->objectName ().startsWith (QLatin1String ("nbmDxpedPair")) && p->isVisible () && p->window () == this)
              {
                auto const bs = p->findChildren<QAbstractButton *> ();
                bool ok = bs.size () >= 2;
                for (auto * b : bs) ok = ok && whole (b);
                pair = pair || ok;
              }
          if (!pair) bad (at + QStringLiteral (": H e SH non si vedono interi"));
        }
      QString const key = mode + QLatin1Char ('|') + size;
      if (!back) st->seen.insert (key, now);
      else
        {
          auto const& was = st->seen[key];
          int moved = 0;
          QString first;
          for (auto it = now.cbegin (); it != now.cend (); ++it)
            {
              QRect const a = was.value (it.key ()), d = it.value ();
              if (was.contains (it.key ()) && qAbs (a.x () - d.x ()) <= 1 && qAbs (a.y () - d.y ()) <= 1
                  && qAbs (a.width () - d.width ()) <= 1 && qAbs (a.height () - d.height ()) <= 1) continue;
              if (!moved++) first = QStringLiteral ("%1 %2,%3 %4x%5 -> %6,%7 %8x%9").arg (it.key ()).arg (a.x ()).arg (a.y ()).arg (a.width ()).arg (a.height ())
                                        .arg (d.x ()).arg (d.y ()).arg (d.width ()).arg (d.height ());
            }
          // i nomi di chi c'e' solo in uno dei due stati: di solito e' lui che ha spostato gli altri
          for (auto it = now.cbegin (); it != now.cend (); ++it) if (!was.contains (it.key ())) first += QStringLiteral ("; in piu' ") + it.key ();
          for (auto it = was.cbegin (); it != was.cend (); ++it) if (!now.contains (it.key ())) first += QStringLiteral ("; in meno ") + it.key ();
          if (moved || was.size () != now.size ()) bad (at + QStringLiteral (": non torna uguale, %1 comandi su %2; %3").arg (moved).arg (now.size ()).arg (first));
        }
      // voce 852: chi tiene larga la colonna a destra del divisore
      if (view == QLatin1String ("Jtdx"))
        {
          // voce 880: il livello audio c'e' sempre, uno solo: lo strumento, il livello sottile o la barretta dei modi MS
          if (mode != QLatin1String ("MSK144"))
            {
              auto * thin = findChild<QWidget *> (QStringLiteral ("nbmJtdxLevel"));
              bool const full = whole (ui->signal_meter_widget), small = whole (thin);
              if (full == small) bad (at + (full ? QStringLiteral (": due livelli audio") : QStringLiteral (": manca il livello audio")));
              if (small && thin->height () < 30) bad (at + QStringLiteral (": livello audio alto %1 px").arg (thin->height ()));
            }
          QString s = QStringLiteral ("MISURE %1: banda %2, destra %3, minimo destra %4;").arg (at).arg (panes.value (0)).arg (panes.value (1))
                        .arg (ui->decodes_splitter->widget (1)->minimumSizeHint ().width ());
          if (auto * l = ui->decodes_splitter->widget (1)->layout ())
            for (int i = 0; i < l->count (); ++i)
              if (auto * w = l->itemAt (i)->widget (); w && !w->isHidden ())
                {
                  s += QStringLiteral (" %1 %2x%3").arg (nameOf (w)).arg (l->itemAt (i)->minimumSize ().width ()).arg (l->itemAt (i)->minimumSize ().height ());   // l'altezza dice chi alza la finestra
                  if (w->layout () && w->objectName ().startsWith (QLatin1String ("nbmJtdx")))
                    {
                      s += QLatin1String (" (");
                      for (int k = 0; k < w->layout ()->count (); ++k)
                        if (auto * c = w->layout ()->itemAt (k)->widget (); c && !c->isHidden ())
                          s += QStringLiteral ("%1 %2x%3, ").arg (nameOf (c)).arg (w->layout ()->itemAt (k)->minimumSize ().width ()).arg (w->layout ()->itemAt (k)->minimumSize ().height ());
                      s += QLatin1Char (')');
                    }
                }
          st->lines << s;
          // la barra tirata tutta a destra deve passare i 569 px dove si fermava prima (586 in tedesco)
          if (qEnvironmentVariableIntValue ("NBM_V852_SHARE") >= 800 && panes.value (1) > 510)
            bad (at + QStringLiteral (": la barra si ferma presto, a destra restano %1 px").arg (panes.value (1)));
        }
      if (st->errors == before) st->lines << QStringLiteral ("OK     %1 (finestra %2x%3, %4 comandi)").arg (at).arg (width ()).arg (height ()).arg (all.size ());
    };

  // si aspetta che niente si muova: dopo l'ultima misura passano 150 ms (ridimensionamento) e 250 (ultima passata)
  auto settle = [this, bad] (int still, std::function<void ()> const& then) {
      auto last = std::make_shared<uint> (0);
      auto same = std::make_shared<int> (0), turns = std::make_shared<int> (0);
      auto * t = new QTimer {this};
      connect (t, &QTimer::timeout, this, [this, bad, still, t, last, same, turns, then] {
          uint h = 0;
          for (int const s : ui->decodes_splitter->sizes ()) h = h * 31 + uint (s);
          for (auto * w : controls (this))
            {
              QRect const r = rectIn (w, this);
              h = h * 31 + uint (r.x () * 3 + r.y () * 5 + r.width () * 7 + r.height () * 11);
            }
          if (h == *last) ++*same; else *same = 0;
          *last = h;
          if (*same < still && ++*turns < 160) return;
          if (*same < still) bad (QStringLiteral ("%1x%2: i comandi continuano a muoversi").arg (width ()).arg (height ()));
          t->stop ();
          t->deleteLater ();
          then ();
        });
      t->start (70);
    };

  // gli avvisi veri del PC di prova (radio finta, orologio) compaiono quando vogliono loro: restano fuori, entra solo quello della prova
  nbmDropAlerts (true);

  auto steps = std::make_shared<QList<QPair<std::function<void ()>, std::function<void ()>>>> ();
  auto to = [this] (QString const& s) {
      return [this, s] {
          if (isMaximized ()) showNormal ();
          resize (s.section (QLatin1Char ('x'), 0, 0).toInt (), s.section (QLatin1Char ('x'), 1, 1).toInt ());
        };
    };
  std::function<void ()> const nothing = [] {};
  for (auto const& mode : modes)
    {
      // 30/12: col primo modo si parte come capita (con la configurazione salvata gia' nella vista giusta), poi si entra sempre
      // dalla normale: certe misure restavano quelle della vista di prima e la prova cadeva solo la prima volta
      if (mode != modes.first ())
        *steps << qMakePair (std::function<void ()> {[act] {act (QStringLiteral ("nbmActViewNormal"));}}, nothing);
      *steps << qMakePair (std::function<void ()> {to (sizes.first ())}, nothing);
      *steps << qMakePair (std::function<void ()> {[act, view] {
          bool const arranged = view == QLatin1String ("Band") || view == QLatin1String ("Classic");
          act (arranged || view == QLatin1String ("Normal") ? QStringLiteral ("nbmActViewNormal") : QStringLiteral ("nbmActView") + view);
          if (arranged || view == QLatin1String ("Normal"))
            act (view == QLatin1String ("Band") ? QStringLiteral ("nbmActArr_band") : arranged ? QStringLiteral ("nbmActArr_classic") : QStringLiteral ("nbmActArr_auto"));
        }}, nothing);
      *steps << qMakePair (std::function<void ()> {[act, mode] {act (QStringLiteral ("action") + mode);}}, nothing);
      // voce 852: la maniglia tirata tutta a destra, come fa l'operatore; poi valgono le stesse regole a ogni misura
      if (int const pulled = qEnvironmentVariableIntValue ("NBM_V852_SHARE"); pulled > 0 && view == QLatin1String ("Jtdx"))
        *steps << qMakePair (std::function<void ()> {[this, pulled] {
            ui->decodes_splitter->setProperty ("nbmJtdxUserShare", pulled);
            nbmFitMainArrangementSoon ();
          }}, nothing);
      // un giro a vuoto fino in fondo: certe misure (la scheda, la riga dei volumi) si conoscono solo dopo averle viste una volta
      if (sizes.size () > 1)
        for (auto const& s : sizes) *steps << qMakePair (std::function<void ()> {to (s)}, nothing);
      // la misura si chiede due volte: da una finestra grande a una piccola in un colpo solo Qt ferma la finestra al minimo della
      // disposizione vecchia, e appena si e' rimodellata la misura piccola va bene (col mouse succede da se', trascinando)
      for (auto const& s : sizes)
        *steps << qMakePair (std::function<void ()> {to (s)}, nothing)
               << qMakePair (std::function<void ()> {to (s)}, std::function<void ()> {[look, mode, s] {look (mode, s, false);}});
      for (int i = sizes.size () - 2; i >= 0; --i)
        *steps << qMakePair (std::function<void ()> {to (sizes[i])}, nothing)
               << qMakePair (std::function<void ()> {to (sizes[i])}, std::function<void ()> {[look, mode, s = sizes[i]] {look (mode, s, true);}});
      // un avviso che va e viene: la finestra e i comandi tornano com'erano
      if (sizes.size () > 1)
        {
          auto const s = sizes[1];
          *steps << qMakePair (std::function<void ()> {to (s)}, nothing)
                 << qMakePair (std::function<void ()> {to (s)}, nothing)
                 << qMakePair (std::function<void ()> {[this] {
                        nbmShowAlert (QStringLiteral ("prova-819"), nbm::alerts::Rank::Cat, nbm::alerts::Kind::State, QStringLiteral ("Avviso"), QStringLiteral ("prova"));
                      }}, nothing)
                 << qMakePair (std::function<void ()> {[] {}}, nothing)
                 << qMakePair (std::function<void ()> {[this] {nbmClearAlert (QStringLiteral ("prova-819"));}}, nothing)
                 << qMakePair (std::function<void ()> {[] {}}, std::function<void ()> {[look, mode, s] {look (mode, s, true);}});
        }
    }
  auto next = std::make_shared<std::function<void (int)>> ();
  *next = [this, file, steps, next, st, settle] (int i) {
      if (i < steps->size ())
        {
          (*steps)[i].first ();
          // 3 secondi ogni tanto: la disposizione si ricontrolla ogni 2 anche a finestra ferma
          settle (i % 5 ? 10 : 43, [steps, next, i] {(*steps)[i].second (); (*next) (i + 1);});
          return;
        }
      st->lines << QStringLiteral ("errori: %1").arg (st->errors);
      QFile f {file};
      if (f.open (QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
        {
          QTextStream ts {&f};
          ts.setCodec ("UTF-8");
          for (auto const& l : st->lines) ts << l << '\n';
        }
      LOG_INFO ("Prova voce 819 (viste a percentuali) scritta in " << file.toStdString ());
      QCoreApplication::exit (st->errors ? 1 : 0);
    };
  (*next) (0);
}
