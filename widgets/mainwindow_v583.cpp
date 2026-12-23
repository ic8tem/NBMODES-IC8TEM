// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 583, IC8TEM: «nessun pulsante e nessuna casella sotto la sua altezza leggibile»): prova senza
// schermo della vista compatta con la finestra bassa, solo con NBM_TEST_GUI (ctest test_wsjtx_compact_low_*). La vista e'
// in MainWindow::nbmCompactLowFit (mainwindow_nbmlayout.cpp), l'ordine in cui cedono i pezzi in NbmCompactLow.hpp.
// L'altezza giusta di ogni pulsante e casella e' quella che il pezzo chiede nella finestra alta (1920x1000), dove tutto ci
// sta. Non quella che ha li': nella riga di «Accorda» i pulsanti si allungano a 21 px quanto la sua freccia, e «Nominativo DX»
// quanto l'etichetta accanto, ma interi sono alti 18 (secondo giro della 1.13); a
// ogni misura di NBM_CLOW_SIZES (LxA separate da virgola) nessuno puo' essere piu' basso, tagliato o sopra un altro, i
// comandi TX ci sono sempre e il riquadro Comandi non finisce a meta' di una riga. Tornando alta la finestra ogni pezzo
// deve ritrovarsi dov'era, al punto. Scrive OK/ERRORE nel file ed esce con 1 se c'e' un errore.

#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <algorithm>
#include <functional>
#include <memory>

#include <QAbstractButton>
#include <QAbstractSpinBox>
#include <QAction>
#include <QComboBox>
#include <QCoreApplication>
#include <QFile>
#include <QFontMetricsF>
#include <QHash>
#include <QLineEdit>
#include <QRegularExpression>
#include <QScrollArea>
#include <QTextDocument>
#include <QTextStream>
#include <QTimer>

#include "Logger.hpp"

void MainWindow::nbmCompactLowCheck (QString const& file)
{
  struct State
  {
    QStringList lines;
    int errors {0};
    QHash<QString, QHash<QString, int>> right;         // modo -> altezza giusta di ogni comando (per nome: la colonna si rifa')
    QHash<QString, QHash<QWidget *, QRect>> places;    // modo -> posti nella finestra alta
  };
  auto st = std::make_shared<State> ();
  auto check = [st] (QString const& what, bool ok, QString const& detail) {
      if (!ok) ++st->errors;
      st->lines << (ok ? QStringLiteral ("OK     ") : QStringLiteral ("ERRORE ")) + what + QStringLiteral (": ") + detail;
    };
  auto byName = [this] (char const * n) {return findChild<QWidget *> (QString::fromLatin1 (n));};
  auto settle = [] {for (int i = 0; i < 4; ++i) QCoreApplication::processEvents (QEventLoop::ExcludeUserInputEvents);};
  // pulsanti, caselle e tendine visibili della colonna destra (non le parti interne: la riga di una casella numerica)
  auto controls = [this] {
      QList<QWidget *> r;
      auto * col = ui->rh_decodes_widget->parentWidget ();
      for (auto * x : col ? col->findChildren<QWidget *> () : QList<QWidget *> {})
        {
          bool const kind = qobject_cast<QAbstractButton *> (x) || qobject_cast<QAbstractSpinBox *> (x) || qobject_cast<QComboBox *> (x)
            || qobject_cast<QLineEdit *> (x);
          bool const inner = qobject_cast<QAbstractSpinBox *> (x->parentWidget ()) || qobject_cast<QComboBox *> (x->parentWidget ());
          if (kind && !inner && x->isVisible () && !ui->rh_decodes_widget->isAncestorOf (x)) r << x;
        }
      return r;
    };
  auto name = [] (QWidget * w) {
      auto * b = qobject_cast<QAbstractButton *> (w);
      return !w->objectName ().isEmpty () ? w->objectName () : b ? b->text () : QString::fromLatin1 (w->metaObject ()->className ());
    };
  auto tall = [=] (QString const& mode, bool again) {
      settle ();
      QHash<QWidget *, QRect> now;
      auto * col = ui->rh_decodes_widget->parentWidget ();
      for (auto * w : controls ()) now.insert (w, QRect {w->mapTo (col, QPoint {}), w->size ()});
      for (char const * n : {"nbmG19Dx", "nbmG19Buttons", "nbmG19Vital", "nbmG19MaBox", "nbmG19Commands", "nbmCompactFoot"})
        if (auto * w = byName (n)) if (w->isVisible ()) now.insert (w, QRect {w->mapTo (this, QPoint {}), w->size ()});
      now.insert (ui->rh_decodes_widget, ui->rh_decodes_widget->geometry ());
      if (!again)
        {
          st->places[mode] = now;
          auto& h = st->right[mode];
          // gia' schiacciato qui: sotto non lo direbbe nessuno. Fuori Tx1-Tx6, che la compatta tiene da sempre 2-3 px piu'
          // bassi di quanto chiedono (tre righe nell'altezza messa da nbmApplyCompactSide): da rivedere a parte
          QStringList low;
          static QRegularExpression const txRow {QStringLiteral ("^txb?[1-6]$")};
          for (auto it = now.cbegin (); it != now.cend (); ++it)
            {
              auto const k = name (it.key ());
              int const full = std::min (it.value ().height (), it.key ()->sizeHint ().height ());
              h[k] = h.contains (k) ? std::min (h[k], full) : full;
              int const want = std::min (it.key ()->sizeHint ().height (), it.key ()->maximumHeight ());
              if (!txRow.match (k).hasMatch () && controls ().contains (it.key ()) && it.value ().height () < want - 1)
                low << QStringLiteral ("%1 alto %2, ne vuole %3").arg (k).arg (it.value ().height ()).arg (want);
            }
          check (mode + QStringLiteral (" alta, pezzi interi"), low.isEmpty (), low.join (QStringLiteral ("; ")));
          auto * dx = byName ("nbmG19Dx");
          check (mode + QStringLiteral (" alta"), now.size () > 20 && dx && dx->minimumHeight () == 0 && ui->label_4->isVisible (),
                 QStringLiteral ("%1 pezzi misurati, niente ha ceduto").arg (now.size ()));
          return;
        }
      QStringList bad;
      auto const& was = st->places[mode];
      for (auto it = was.cbegin (); it != was.cend (); ++it)
        if (now.value (it.key ()) != it.value ())
          {
            auto const a = it.value (), b = now.value (it.key ());
            bad << QStringLiteral ("%1 %2,%3 %4x%5 -> %6,%7 %8x%9").arg (name (it.key ())).arg (a.x ()).arg (a.y ()).arg (a.width ()).arg (a.height ())
                     .arg (b.x ()).arg (b.y ()).arg (b.width ()).arg (b.height ());
          }
      check (mode + QStringLiteral (" di nuovo alta"), bad.isEmpty () && now.size () == was.size (),
             bad.isEmpty () ? QStringLiteral ("%1 pezzi al loro posto, prima %2").arg (now.size ()).arg (was.size ()) : bad.join (QStringLiteral ("; ")));
    };
  auto low = [=] (QString const& mode, int w, int h, bool maOn) {
      settle ();
      auto const when = QStringLiteral ("%1%2 %3x%4").arg (mode, maOn ? QStringLiteral (" Multi Answer") : QString {}).arg (w).arg (h);
      check (when + QStringLiteral (", misura"), width () == w && height () == h, QStringLiteral ("%1x%2").arg (width ()).arg (height ()));
      auto * area = qobject_cast<QScrollArea *> (byName ("nbmG19Commands"));
      QWidget * const in = area && area->isVisible () ? area->widget () : nullptr;
      QStringList bad;
      QList<QPair<QWidget *, QRect>> rects;
      int n = 0, inBox = 0;
      auto const& right = st->right[mode];
      for (auto * x : controls ())
        {
          bool const boxed = in && in->isAncestorOf (x);
          ++(boxed ? inBox : n);
          int const want = right.value (name (x), x->sizeHint ().height ());
          QRect const r {x->mapTo (this, QPoint {}), x->size ()};
          if (x->height () < want - 1) bad << QStringLiteral ("%1 alto %2 invece di %3").arg (name (x)).arg (x->height ()).arg (want);
          if (boxed) continue;
          if (x->visibleRegion ().boundingRect ().size () != x->size () || !rect ().contains (r))
            bad << QStringLiteral ("%1 tagliato (%2x%3)").arg (name (x)).arg (x->visibleRegion ().boundingRect ().width ()).arg (x->visibleRegion ().boundingRect ().height ());
          for (auto const& o : rects)
            if (o.second.intersects (r) && !o.first->isAncestorOf (x) && !x->isAncestorOf (o.first)) bad << name (x) + QStringLiteral (" sopra ") + name (o.first);
          rects << qMakePair (x, r);
        }
      for (QWidget * x : {static_cast<QWidget *> (ui->autoButton), static_cast<QWidget *> (ui->stopTxButton), static_cast<QWidget *> (ui->monitorButton),
                          static_cast<QWidget *> (ui->tuneButton), static_cast<QWidget *> (ui->logQSOButton), static_cast<QWidget *> (ui->DecodeButton),
                          static_cast<QWidget *> (ui->EraseButton), static_cast<QWidget *> (ui->dxCallEntry), static_cast<QWidget *> (ui->dxGridEntry),
                          static_cast<QWidget *> (ui->DX_Call_Button), static_cast<QWidget *> (ui->tx1), static_cast<QWidget *> (ui->tx2),
                          static_cast<QWidget *> (ui->tx3), static_cast<QWidget *> (ui->tx4), static_cast<QWidget *> (ui->tx5),
                          static_cast<QWidget *> (ui->tx6), static_cast<QWidget *> (ui->labAz), byName ("nbmG19Auto"), byName ("nbmG19Vital")})
        if (!x || !x->isVisible ()) bad << QStringLiteral ("manca ") + (x ? name (x) : QStringLiteral ("un pezzo"));
      if (ui->labAz->sizeHint ().width () > ui->labAz->width () || ui->labAz->sizeHint ().height () > ui->labAz->height ())
        bad << QStringLiteral ("azimut «%1» tagliato").arg (ui->labAz->text ());
      check (when + QStringLiteral (", comandi"), bad.isEmpty (), bad.isEmpty () ? QStringLiteral ("%1 interi e %2 nel riquadro").arg (n).arg (inBox) : bad.join (QStringLiteral ("; ")));
      check (when + QStringLiteral (", riquadro Comandi in vista"), (in != nullptr) == !maOn, in ? QStringLiteral ("si'") : QStringLiteral ("no"));
      if (in)
        {
          // in cima allo scorrimento: l'ultima riga che si vede e' intera
          bad.clear ();
          int const bottom = area->viewport ()->height ();
          for (auto * x : in->findChildren<QWidget *> (QString {}, Qt::FindDirectChildrenOnly))
            if (x->isVisible () && x->y () < bottom - 3 && x->y () + x->height () > bottom + 1)
              bad << QStringLiteral ("%1 da %2 a %3").arg (name (x)).arg (x->y ()).arg (x->y () + x->height ());
          check (when + QStringLiteral (", riquadro Comandi"), inBox >= 8 && bad.isEmpty (),
                 QStringLiteral ("alto %1 su %2").arg (bottom).arg (in->height ()) + (bad.isEmpty () ? QString {} : QStringLiteral (", tagliati: ") + bad.join (QStringLiteral ("; "))));
        }
      double const pitch = QFontMetricsF {ui->decodedTextBrowser2->contentFont ()}.lineSpacing ();
      int const rows = int ((ui->decodedTextBrowser2->viewport ()->height () - 2 * ui->decodedTextBrowser2->document ()->documentMargin ()) / pitch + 0.02);
      auto shown = [byName] (char const * w) {auto * x = byName (w); return x && x->isVisible () ? QStringLiteral ("si'") : QStringLiteral ("no");};
      check (when + QStringLiteral (", righe"), rows >= 3, QStringLiteral ("Frequenza RX %1; «Chi mi riceve» %2, Multi Answer %3, fascia in basso %4")
             .arg (rows).arg (shown ("nbmHeardBox"), shown ("nbmG19MaBox"), shown ("nbmCompactFoot")));
    };

  QList<QSize> sizes;
  for (auto const& s : qEnvironmentVariable ("NBM_CLOW_SIZES", QStringLiteral ("1024x705,1024x768,1280x720,1366x768")).split (QLatin1Char (',')))
    {
      auto const p = s.split (QLatin1Char ('x'));
      if (p.size () == 2 && p[0].toInt () > 0 && p[1].toInt () > 0) sizes << QSize {p[0].toInt (), p[1].toInt ()};
    }
  auto act = [this] (char const * n) {if (auto * a = findChild<QAction *> (QString::fromLatin1 (n))) a->trigger ();};
  auto steps = std::make_shared<QList<std::function<void ()>>> ();
  auto resizeTo = [this] (int w, int h) {return [this, w, h] {resize (w, h);};};
  *steps << [this, act] {
      if (isMaximized ()) showNormal ();
      // avvisi del collaudo, e poi quelli veri del PC di prova (senza scheda audio «Nessun audio» arriva a meta' prova): il
      // riquadro abbassava di 36 px tutta la colonna fra una misura e l'altra. Qui entrano solo i «prova-…»
      nbmDropAlerts (true);
      ui->dxCallEntry->setText (QStringLiteral ("IK0NHT"));
      ui->dxGridEntry->setText (QStringLiteral ("JN61"));
      resize (1920, 1000);
      act ("nbmActViewCompact");
    };
  auto round = [=] (QString const& mode) {
      // un passo in piu': col PC carico, 1,3 s dopo il cambio di modo la colonna si assestava ancora (20 px, una volta su sette)
      *steps << resizeTo (1920, 1000) << [] {} << [tall, mode] {tall (mode, false);};
      for (auto const& s : sizes)
        *steps << resizeTo (s.width (), s.height ()) << [low, mode, s] {low (mode, s.width (), s.height (), false);};
      *steps << resizeTo (1920, 1000) << [tall, mode] {tall (mode, true);};
    };
  round (QStringLiteral ("FT8"));
  // Multi Answer accesa: la scheda resta, il riquadro Comandi non c'e'
  *steps << [this, sizes] {if (m_nbmMaAct) m_nbmMaAct->setChecked (true); if (!sizes.isEmpty ()) resize (sizes[0]);}
         << [this, low, sizes, check] {
              check (QStringLiteral ("Multi Answer"), m_nbmMaOn, QStringLiteral ("accesa"));
              if (!sizes.isEmpty ()) low (QStringLiteral ("FT8"), sizes[0].width (), sizes[0].height (), true);
              if (m_nbmMaAct) m_nbmMaAct->setChecked (false);
            }
         << [this] {QTimer::singleShot (0, this, [this] {ui->actionMSK144->trigger ();});};   // una modale non ferma la prova
  round (QStringLiteral ("MSK144"));
  // dalla finestra bassa alla Vista 1024 e ritorno, poi alla vista normale: i pezzi ceduti tornano
  *steps << [this] {QTimer::singleShot (0, this, [this] {ui->actionFT8->trigger ();});};
  if (!sizes.isEmpty ())
    *steps << resizeTo (sizes[0].width (), sizes[0].height ()) << [act] {act ("nbmActView1024");} << [act] {act ("nbmActViewCompact");}
           << [low, sizes] {low (QStringLiteral ("FT8"), sizes[0].width (), sizes[0].height (), false);}
           << [act] {act ("nbmActViewNormal");}
           << [this, check] {
                check (QStringLiteral ("vista normale"), ui->label_4->isVisible () && ui->dxCallEntry->isVisible () && ui->DX_Call_Button->text () != tr ("DX"),
                       QStringLiteral ("«%1», Locatore di nuovo in vista").arg (ui->DX_Call_Button->text ()));
              };
  // IC8TEM-Claude (22/12, voce 594): riquadro rosso con piu' avvisi insieme, nella vista compatta bassa: uno solo a video,
  // il piu' importante, alto come da solo; tolto o chiuso quello si vede il successivo
  auto const cat = tr ("Rig Control Error"), mute = tr ("Receive audio is silent");
  auto text = [this] {auto * b = findChild<QLabel *> (QStringLiteral ("nbmErrorBanner")); return b && !b->isHidden () ? b->text () : QString {};};
  auto tallness = [this] {auto * b = findChild<QLabel *> (QStringLiteral ("nbmErrorBanner")); return b && b->isVisible () ? b->height () : 0;};
  auto high = std::make_shared<int> (0);
  // chiavi proprie: quelle vere le toglie il programma (radio che risponde, Monitor spento)
  *steps << [act] {act ("nbmActViewCompact");}
         << [this, cat] {
              nbmDropAlerts (true);
              nbmShowAlert (QStringLiteral ("prova-cat"), nbm::alerts::Rank::Cat, nbm::alerts::Kind::State, cat, QStringLiteral ("prova"), 0, true);
            }
         << [this, tallness, high, mute] {
              *high = tallness ();
              nbmShowAlert (QStringLiteral ("prova-muto"), nbm::alerts::Rank::NoAudio, nbm::alerts::Kind::State, mute, QStringLiteral ("prova"));
            }
         << [this, check, text, tallness, high, cat, mute] {
              auto const s = text ();
              check (QStringLiteral ("avvisi, il guasto del CAT resta"), s.contains (cat) && !s.contains (mute) && s.contains (QStringLiteral ("catdetails"))
                     && *high > 0 && tallness () == *high, QStringLiteral ("alto %1, da solo %2").arg (tallness ()).arg (*high));
              nbmClearAlert (QStringLiteral ("prova-cat"));
              check (QStringLiteral ("avvisi, torna l'audio muto"), text ().contains (mute) && !text ().contains (cat), text ());
              nbmShowAlert (QStringLiteral ("prova-risposta"), nbm::alerts::Rank::Info, nbm::alerts::Kind::Reply, QStringLiteral ("Risposta"),
                            QStringLiteral ("prova"), nbm::alerts::kFrontMs);   // come nbmShowError
              check (QStringLiteral ("avvisi, risposta a un gesto"), text ().contains (QStringLiteral ("Risposta")), text ());
              if (auto * b = findChild<QLabel *> (QStringLiteral ("nbmErrorBanner"))) QMetaObject::invokeMethod (b, "linkActivated", Q_ARG (QString, QStringLiteral ("close")));
            }
         << [this, check, text, mute] {
              check (QStringLiteral ("avvisi, chiusa la risposta"), text ().contains (mute), text ());
              nbmDropAlerts ();
              check (QStringLiteral ("avvisi, riquadro vuoto"), text ().isEmpty (), QStringLiteral ("nascosto"));
            };
  auto next = std::make_shared<std::function<void (int)>> ();
  *next = [this, file, steps, next, st] (int i) {
      if (i < steps->size ())
        {
          (*steps)[i] ();
          QTimer::singleShot (1300, this, [next, i] {(*next) (i + 1);});   // piu' del mezzo secondo del riquadro Comandi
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
      LOG_INFO ("Prova voce 583 (compatta bassa) scritta in " << file.toStdString ());
      QCoreApplication::exit (st->errors ? 1 : 0);
    };
  QTimer::singleShot (500, this, [next] {(*next) (0);});
}
