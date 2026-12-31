// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voci 655-658, CE3SX): prove senza schermo nel programma vero, solo con NBM_TEST_GUI e
// NBM_V655_CHECK=<file> (ctest test_wsjtx_tx1_*, test_wsjtx_clear_dx_*, test_wsjtx_waterfall_lines, test_wsjtx_band_pills).
// IC8TEM: «tutto deve essere visibile in tutte le gui»: ogni parte passa in rassegna vista normale, Classica, compatta, Vista
// 1024, JTDX e MSHV, in chiaro e in scuro. NBM_V655_PART dice quale (NBM_V655_SIZE=LxA: tutte le viste a questa misura):
//   bande    voce 656: una banda tolta con la sua pillola, QO-100 compresa, sparisce da pulsanti e tendine di ogni vista; messa
//            si vede
//   dx       voci 655 e 767: la «×» c'e' in ogni vista, intera e dentro la casella del nominativo; svuota nominativo, locatore,
//            rapporti e Tx1-Tx5 e lascia il CQ; non taglia una trasmissione, non ne fa partire e non confonde la Multi Answer
//   tx1      voce 658: il doppio clic salta Tx1 e la scelta resta dopo Esc, F4, un DX nuovo, Hound, Pile-up, cambio di modo e
//            nominativo composto; vale nella Multi Answer; si vede ovunque. Finisce con Tx1 saltato
//   riavvio  voce 658: al riavvio Tx1 e' ancora saltato (dopo tx1, stesse impostazioni)
//   hsh      voce 801: H e SH in ogni vista e misura, con le foto (solo a mano, di notte)
//   finestre voci 789-810: le finestre e gli avvisi nuovi della 1.17.0, con le foto, e la rotella (solo a mano, di notte)
//   cascata  voce 657: linee RX e TX e ora si scelgono da ☰ › Vista e dal pulsante «Linee e ora» dello Spettro, in ogni vista
// Scrive OK/ERRORE nel file ed esce con 1 se c'e' un errore. NBM_V655_GRAB=<cartella> salva anche le foto (solo di notte).

#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <cstdlib>
#include <functional>
#include <memory>

#include <QAbstractButton>
#include <QAction>
#include <QComboBox>
#include <QCoreApplication>
#include <QApplication>
#include <QDialog>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QKeyEvent>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QScopedValueRollback>
#include <QScrollArea>
#include <QTabWidget>
#include <QTextDocument>
#include <QTextStream>
#include <QTimer>

#include "Logger.hpp"
#include "widgets/NbmBoxClear.hpp"
#include "widegraph.h"
#include "NbmBandVisibility.hpp"
#include "NbmDxped.hpp"
#include "models/Bands.hpp"
#include "NbmCluster.hpp"
#include "logbook/NbmLists.hpp"
#include "Decoder/decodedtext.h"

extern bool keepTx5;

void MainWindow::nbmV655Check (QString const& file)
{
  struct State
  {
    QStringList lines;
    int errors {0};
  };
  auto st = std::make_shared<State> ();
  auto check = [st] (QString const& what, bool ok, QString const& detail) {
      if (!ok) ++st->errors;
      st->lines << (ok ? QStringLiteral ("OK     ") : QStringLiteral ("ERRORE ")) + what + QStringLiteral (": ") + detail;
    };
  auto act = [this] (QString const& n) {auto * a = findChild<QAction *> (n); if (a) a->trigger (); return a != nullptr;};
  auto theme = [this] (QString const& key) {
      if (auto * m = findChild<QMenu *> (QStringLiteral ("nbmMenuTheme")))
        for (auto * a : m->actions ()) if (a->data ().toString () == key && !a->isChecked ()) a->trigger ();
    };
  auto key = [this] (int k) {
      for (auto t : {QEvent::KeyPress, QEvent::KeyRelease})
        {
          QKeyEvent e {t, k, Qt::NoModifier};
          QCoreApplication::sendEvent (this, &e);
        }
    };
  auto twice = [] (QWidget * w) {   // doppio clic col mouse: clic, doppio clic, clic, come lo manda il sistema
      QPoint const c = w->rect ().center ();
      for (auto t : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease, QEvent::MouseButtonDblClick, QEvent::MouseButtonRelease})
        {
          QMouseEvent e {t, c, w->mapToGlobal (c), Qt::LeftButton, t == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier};
          QCoreApplication::sendEvent (w, &e);
        }
    };
  auto grabTo = [this] (QString const& name, QWidget * w = nullptr) {
      auto const dir = qEnvironmentVariable ("NBM_V655_GRAB");
      if (dir.isEmpty ()) return;
      QDir {}.mkpath (dir);
      (w ? w : this)->grab ().save (QDir {dir}.filePath (name + QStringLiteral (".png")));
    };
  // chi schiaccia un comando: altezza e altezza minima di lui e di chi lo contiene, fino alla finestra
  auto heights = [] (QWidget * w) {
      QStringList r;
      for (; w; w = w->isWindow () ? nullptr : w->parentWidget ())
        r << QStringLiteral ("%1 %2/%3").arg (w->objectName ().isEmpty () ? QString::fromLatin1 (w->metaObject ()->className ()) : w->objectName ())
               .arg (w->height ()).arg (std::max (w->minimumHeight (), w->minimumSizeHint ().height ()));
      return QStringLiteral (" [") + r.join (QStringLiteral (" < ")) + QLatin1Char (']');
    };
  // la finestra si dispone in piu' passate, piu' lente col PC carico: si guarda quando i comandi stanno fermi (al massimo 5 s)
  auto steady = [this] {
      auto places = [this] {
          QList<QRect> r;
          for (QWidget * w : {static_cast<QWidget *> (ui->txb1), static_cast<QWidget *> (ui->tx1), static_cast<QWidget *> (ui->dxCallEntry), static_cast<QWidget *> (ui->dxGridEntry)})
            for (; w; w = w->isWindow () ? nullptr : w->parentWidget ()) r << w->geometry ();
          return r;
        };
      auto was = places ();
      for (int i = 0, still = 0; i < 20 && still < 3; ++i)
        {
          QEventLoop loop;
          QTimer::singleShot (250, &loop, &QEventLoop::quit);
          loop.exec ();
          auto const now = places ();
          still = now == was ? still + 1 : 0;
          was = now;
        }
    };
  // Tx1 saltato (o usato) davvero, e si vede: pulsante e messaggio interi in finestra, «Tx1» barrato solo se saltato
  auto tx1Is = [=] (QString const& when, bool skipped) {
      bool const off = !ui->tx1->isEnabled (), struck = ui->txb1->font ().strikeOut ();
      bool const word = !skipped || !ui->tx1->text ().isEmpty () || !ui->tx1->placeholderText ().isEmpty ();
      bool seen = false, even = false, high = false;
      for (int i = 0; i < 2 && !(seen && even && high); ++i)
        {
          if (i) steady ();   // si stava ancora disponendo (cambio di modo)?
          auto whole = [] (QWidget * w) {return w->isVisible () && w->visibleRegion ().boundingRect ().size () == w->size ();};
          seen = whole (ui->txb1) && whole (ui->tx1);
          even = std::abs (ui->txb1->height () - ui->txb2->height ()) <= 1;   // righe divise a 1 px
          high = ui->txb1->height () >= ui->txb1->fontMetrics ().ascent () + 2;
        }
      check (when, off == skipped && struck == skipped && seen && even && word && high,
             QStringLiteral ("Tx1 %1, scritta %2, %3, pulsanti Tx1 %4x%5 e Tx2 %6x%7, campo «%8%9»")
               .arg (off ? QStringLiteral ("saltato") : QStringLiteral ("usato"), struck ? QStringLiteral ("barrata") : QStringLiteral ("normale"),
                     seen ? QStringLiteral ("in vista") : QStringLiteral ("NON in vista"))
               .arg (ui->txb1->width ()).arg (ui->txb1->height ()).arg (ui->txb2->width ()).arg (ui->txb2->height ())
               .arg (ui->tx1->text (), ui->tx1->text ().isEmpty () ? ui->tx1->placeholderText () : QString {})
             + (seen && high ? QString {} : heights (ui->txb1)));
    };
  auto next = [=] (QString const& when, int n) {
      check (when, (n == 1 ? ui->txrb1 : ui->txrb2)->isChecked (),
             QStringLiteral ("prossimo messaggio Tx%1").arg (ui->txrb1->isChecked () ? 1 : ui->txrb2->isChecked () ? 2 : ui->txrb6->isChecked () ? 6 : 0));
    };
  auto dx = [=] (QString const& call, QString const& grid) {
      ui->dxCallEntry->setText (call);
      ui->dxGridEntry->setText (grid);
      ui->genStdMsgsPushButton->click ();
    };
  auto mode = [this] (QAction * a) {QTimer::singleShot (0, this, [a] {a->trigger ();});};   // una modale non ferma la prova

  // voci 655 e 767: i pulsanti «Pulisci DX» in vista: la «×» nella casella e, nella JTDX, quello fra i comandi
  auto clearButtons = [this] {
      QList<QAbstractButton *> r;
      for (auto * b : findChildren<QAbstractButton *> ())
        if (b->isVisible () && (b->accessibleName () == tr ("Clear DX") || b->text () == tr ("Clear DX"))) r << b;
      return r;
    };
  auto clearX = [this] {return ui->dxCallEntry->findChild<QAbstractButton *> (QStringLiteral ("nbmClearDx"));};
  auto clearDxNow = [=] {   // prima della 655 fuori dalla vista JTDX c'era solo la tastiera
      if (auto * b = clearX ()) b->click (); else key (Qt::Key_F4);
    };
  auto dxText = [this] {
      return QStringLiteral ("nominativo «%1», locatore «%2», rapporti «%3» «%4», Tx2 «%5», Tx5 «%6», Tx6 «%7»")
        .arg (ui->dxCallEntry->text (), ui->dxGridEntry->text (), m_rptSent, m_rptRcvd, ui->tx2->text (), ui->tx5->currentText (), ui->tx6->text ());
    };
  auto dxEmpty = [this] {
      return ui->dxCallEntry->text ().isEmpty () && ui->dxGridEntry->text ().isEmpty () && m_hisCall.isEmpty () && m_hisGrid.isEmpty ()
        && m_rptSent.isEmpty () && m_rptRcvd.isEmpty () && ui->tx1->text ().isEmpty () && ui->tx2->text ().isEmpty ()
        && ui->tx3->text ().isEmpty () && ui->tx4->text ().isEmpty () && ui->tx5->currentText ().isEmpty ()
        && ui->tx6->text ().startsWith (QLatin1String ("CQ "));
    };
  auto clearDxLook = [=] (QString const& where, QString const& view) {
      auto const all = clearButtons ();
      auto * b = clearX ();
      int const wanted = view == QLatin1String ("JTDX") ? 2 : 1;
      check (where + QStringLiteral (", la «×» nella casella"), b && all.contains (b) && all.size () == wanted, QStringLiteral ("%1 in vista, finestra %2x%3").arg (all.size ()).arg (width ()).arg (height ()));
      if (!b) return;
      auto place = [this] (QWidget * w) {return QRect {w->mapTo (this, QPoint {}), w->size ()};};
      // IC8TEM-Claude (24/12, giri 41 e 42): col PC carico, dopo il cambio di tema, la vista JTDX sta ferma piu' di 0,75 s a meta'
      // della disposizione (campo di 81 px invece di 94). Si aspetta ancora, e si scrive quante volte: se resta stretto e' un errore
      auto wide = [] (QLineEdit * e, QString const& sample, int more) {return e->width () >= e->fontMetrics ().horizontalAdvance (sample) + 8 + more;};
      int waits = 0;
      for (; waits < 6 && !(wide (ui->dxCallEntry, QStringLiteral ("IK0NHT/PM"), nbm::BoxClear::room ()) && wide (ui->dxGridEntry, QStringLiteral ("JN61AB"), 0)); ++waits) steady ();
      auto const r = place (b);
      QStringList bad;
      if (b->visibleRegion ().boundingRect ().size () != b->size () || !rect ().contains (r)) bad << QStringLiteral ("non e' tutto in vista");
      if (b->width () != b->height () || b->height () < 12) bad << QStringLiteral ("troppo piccolo");
      if (!b->accessibleName ().contains (tr ("Clear DX"))) bad << QStringLiteral ("senza nome");
      if (!b->toolTip ().contains (tr ("Empty DX callsign and grid and the reports: the QSO starts over"))) bad << QStringLiteral ("fumetto «%1»").arg (b->toolTip ());
      // nessun comando, campo o scritta sotto di lui
      for (auto * w : findChildren<QWidget *> ())
        {
          auto * l = qobject_cast<QLabel *> (w);
          bool const kind = qobject_cast<QAbstractButton *> (w) || qobject_cast<QLineEdit *> (w) || qobject_cast<QAbstractSpinBox *> (w)
            || qobject_cast<QComboBox *> (w) || (l && !l->text ().isEmpty ());
          if (kind && w != b && w->isVisible () && !w->isAncestorOf (b) && !b->isAncestorOf (w) && w->window () == this && place (w).intersects (r))
            bad << QStringLiteral ("sopra %1").arg (w->objectName ());
        }
      // campi del DX interi, e il pulsante nella casella del nominativo
      for (auto * e : {ui->dxCallEntry, ui->dxGridEntry})
        {
          auto const& sample = e == ui->dxCallEntry ? QStringLiteral ("IK0NHT/PM") : QStringLiteral ("JN61AB");
          if (!e->isVisible () || e->visibleRegion ().boundingRect ().size () != e->size () || e->width () < e->fontMetrics ().horizontalAdvance (sample) + 8 + (e == ui->dxCallEntry ? nbm::BoxClear::room () : 0))
            bad << QStringLiteral ("%1 largo %2").arg (e->objectName ()).arg (e->width ());
        }
      if (!place (ui->dxCallEntry).contains (r)) bad << QStringLiteral ("fuori dalla casella del nominativo");
      check (where + QStringLiteral (", pulsante"), bad.isEmpty (),
             QStringLiteral ("«×» %1x%2 a %3,%4, campi %5 e %6 px").arg (r.width ()).arg (r.height ()).arg (r.x ()).arg (r.y ())
               .arg (ui->dxCallEntry->width ()).arg (ui->dxGridEntry->width ())
             + (waits ? QStringLiteral (" dopo %1 attese").arg (waits) : QString {})
             + (bad.isEmpty () ? QString {} : QStringLiteral (": ") + bad.join (QStringLiteral ("; ")) + heights (b)));
      // l'effetto
      dx (QStringLiteral ("LZ1XYZ"), QStringLiteral ("KN22"));
      m_rptSent = QStringLiteral ("-12");
      m_rptRcvd = QStringLiteral ("-07");
      auto const before = dxText ();
      // un clic vero col mouse, al centro della «×»: arriva a lei e non alla casella sotto
      QPoint const c = b->rect ().center ();
      auto * hit = childAt (b->mapTo (this, c));
      check (where + QStringLiteral (", il clic la prende"), hit == b, hit ? hit->objectName () : QStringLiteral ("niente"));
      for (auto t : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease})
        {
          QMouseEvent e {t, c, b->mapToGlobal (c), Qt::LeftButton, t == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier};
          QCoreApplication::sendEvent (b, &e);
        }
      check (where + QStringLiteral (", svuota"), dxEmpty () && ui->txrb6->isChecked () && !m_auto && !m_transmitting, before + QStringLiteral (" -> ") + dxText ());
      ui->dxGridEntry->setText (QStringLiteral ("KN22"));   // il locatore scritto da solo
      b->click ();
      check (where + QStringLiteral (", locatore da solo"), dxEmpty (), dxText ());
    };

  // voce 808: in ogni vista il pulsante «Chi mi riceve» della testata, intero e senza alzarla; un clic apre la finestra di sempre
  auto headRow = [] (QWidget * b) {   // la testata intera, per capire chi ha tolto il posto
      QString s = QStringLiteral (", chiesti %1; testata %2:").arg (b->sizeHint ().width ()).arg (b->parentWidget ()->width ());
      for (auto * w : b->parentWidget ()->findChildren<QWidget *> (QString {}, Qt::FindDirectChildrenOnly))
        if (w->isVisible ()) s += QStringLiteral (" %1 %2/%3").arg (w->objectName ()).arg (w->width ()).arg (w->sizeHint ().width ());
      return s;
    };
  auto heardLook = [=] (QString const& where, QString const&) {
      auto * b = findChild<QAbstractButton *> (QStringLiteral ("nbmPanelHeard"));
      auto * clr = b ? b->parentWidget ()->findChild<QAbstractButton *> (QStringLiteral ("nbmPanelErase")) : nullptr;
      bool const whole = b && clr && b->isVisible () && b->visibleRegion ().boundingRect ().size () == b->size ()
        && b->width () >= b->sizeHint ().width () && b->height () <= clr->height ();
      check (where + QStringLiteral (", «Chi mi riceve»"), whole,
             b ? QStringLiteral ("«%1» %2x%3").arg (b->text ()).arg (b->width ()).arg (b->height ()) + (whole ? QString {} : headRow (b)) : QStringLiteral ("manca"));
      if (!b) return;
      bool const before = m_nbmHeardWin && m_nbmHeardWin->isVisible ();
      b->click ();
      check (where + QStringLiteral (", finestra «Chi mi riceve»"), !before && m_nbmHeardWin && m_nbmHeardWin->isVisible (),
             before ? QStringLiteral ("era gia' aperta") : QStringLiteral ("aperta dal pulsante"));
      if (m_nbmHeardWin) m_nbmHeardWin->hide ();
    };

  auto steps = std::make_shared<QList<std::function<void ()>>> ();
  auto settle = [steps] {for (int i = 0; i < 6; ++i) *steps << [] {};};   // la vista normale si rimisura in piu' passate
  auto const part = qEnvironmentVariable ("NBM_V655_PART", QStringLiteral ("tx1"));
  auto const same = qEnvironmentVariable ("NBM_V655_SIZE").split (QLatin1Char ('x'));
  // ogni vista, in chiaro e in scuro
  struct View {char const * name; QStringList acts; int w, h;};
  QList<View> const views {
    {"normale", {QStringLiteral ("nbmActViewNormal"), QStringLiteral ("nbmActArr_auto")}, 1600, 900},
    {"Classica", {QStringLiteral ("nbmActViewNormal"), QStringLiteral ("nbmActArr_classic")}, 1600, 900},
    {"compatta", {QStringLiteral ("nbmActArr_auto"), QStringLiteral ("nbmActViewCompact")}, 1366, 768},
    {"1024", {QStringLiteral ("nbmActView1024")}, 1024, 705},
    {"JTDX", {QStringLiteral ("nbmActViewNormal"), QStringLiteral ("nbmActViewJtdx")}, 1366, 768},
    {"MSHV", {QStringLiteral ("nbmActViewNormal"), QStringLiteral ("nbmActViewMshv")}, 1366, 768}};
  auto everyView = [=] (std::function<void (QString const& where, QString const& view)> const& look) {
      // prima tutte le viste col tema chiaro, poi tutte con lo scuro: il cambio di tema e' il passo piu' lento (5 s e piu')
      for (bool const dark : {false, true})
        {
          auto const colour = dark ? QStringLiteral ("scuro") : QStringLiteral ("chiaro");
          *steps << [=] {theme (dark ? QStringLiteral ("Notte") : QStringLiteral ("Chiaro"));};
          for (auto const& v : views)
            {
              auto const name = QString::fromUtf8 (v.name);
              QSize const size = same.size () == 2 ? QSize {same[0].toInt (), same[1].toInt ()} : QSize {v.w, v.h};
              *steps << [=] {nbmDropAlerts (); for (auto const& a : v.acts) act (a); resize (size);}   // «Nessun audio» del PC di prova
                     << [=] {resize (size);}   // ora la vista e' disposta e il suo minimo e' quello vero
                     << [=] {steady ();
                             if (part == QLatin1String ("dx"))   // voce 767: la «×» non allarga la finestra
                               check (name + QStringLiteral (", ") + colour + QStringLiteral (", larghezza"), width () <= std::max (minimumSizeHint ().width (), size.width ()),
                                      QStringLiteral ("%1 px, chiesti %2").arg (width ()).arg (size.width ()));
                             look (name + QStringLiteral (", ") + colour, name); grabTo (part + '-' + name + '-' + colour);};
            }
        }
      *steps << [=] {act (QStringLiteral ("nbmActViewNormal")); act (QStringLiteral ("nbmActArr_auto")); resize (1600, 900);};
    };

  if (part == QLatin1String ("tx1"))
    {
      *steps << [=] {
          if (isMaximized ()) showNormal ();
          nbmDropAlerts ();   // avvisi del collaudo
          resize (1600, 900);
          m_config.set_my_station (QStringLiteral ("CE3SX"), QStringLiteral ("FF46"));
          nbmProfApplyStation ();
          if (m_nbmMaAct && m_nbmMaAct->isChecked ()) m_nbmMaAct->setChecked (false);
          act (QStringLiteral ("nbmActViewNormal"));
          theme (QStringLiteral ("Chiaro"));
          mode (ui->actionFT8);
        };
      settle ();
      *steps << [=] {if (!m_tx1_enabled_preference) twice (ui->txb1);}   // le impostazioni di una prova di prima
             << [=] {dx (QStringLiteral ("SP9ABC"), QStringLiteral ("JN99"));}
             << [=] {
                  tx1Is (QStringLiteral ("di serie"), false);
                  next (QStringLiteral ("di serie, DX nuovo"), 1);
                  twice (ui->txb1);
                }
             << [=] {
                  tx1Is (QStringLiteral ("doppio clic su Tx1"), true);
                  next (QStringLiteral ("doppio clic su Tx1, si passa al rapporto"), 2);
                  key (Qt::Key_Escape);
                }
             << [=] {
                  tx1Is (QStringLiteral ("dopo Esc"), true);
                  dx (QStringLiteral ("LZ1XYZ"), QStringLiteral ("KN22"));
                }
             << [=] {
                  tx1Is (QStringLiteral ("DX nuovo dopo Esc"), true);
                  next (QStringLiteral ("DX nuovo dopo Esc"), 2);
                  key (Qt::Key_F4);
                }
             << [=] {tx1Is (QStringLiteral ("Pulisci DX (F4)"), true); configureHound (true, ModeEntry::RetunePolicy::Preserve);}
             << [=] {tx1Is (QStringLiteral ("in Hound Tx1 serve"), false); configureHound (false, ModeEntry::RetunePolicy::Preserve);}
             << [=] {tx1Is (QStringLiteral ("tornato da Hound da solo"), true); configureHound (true, ModeEntry::RetunePolicy::Preserve);}
             << [=] {QMetaObject::invokeMethod (this, "on_ft8Button_clicked");}
             << [=] {tx1Is (QStringLiteral ("da Hound col pulsante FT8"), true); m_config.set_my_station (QStringLiteral ("CE3SX/QRP1"), QStringLiteral ("FF46")); nbmProfApplyStation ();}
             << [=] {tx1Is (QStringLiteral ("nominativo composto, Tx1 serve"), false); m_config.set_my_station (QStringLiteral ("CE3SX"), QStringLiteral ("FF46")); nbmProfApplyStation ();}
             << [=] {tx1Is (QStringLiteral ("di nuovo col nominativo semplice"), true); mode (ui->actionFT4);}
             << [=] {tx1Is (QStringLiteral ("in FT4"), true); mode (ui->actionQ65);}
             << [=] {
                  tx1Is (QStringLiteral ("in Q65"), true);
                  m_config.setSpecial_Q65_Pileup ();
                  mode (ui->actionQ65);
                }
             << [=] {
                  check (QStringLiteral ("Q65 Pile-up, si parte dal rapporto"), !ui->tx1->isEnabled () && !ui->txb1->isEnabled (),
                         QStringLiteral ("Tx1 %1").arg (ui->txb1->isEnabled () ? QStringLiteral ("usabile") : QStringLiteral ("spento")));
                  QMetaObject::invokeMethod (this, "on_q65Button_clicked");
                }
             << [=] {tx1Is (QStringLiteral ("finito il Pile-up"), true); mode (ui->actionFT8);}
             << [=] {
                  tx1Is (QStringLiteral ("di nuovo in FT8"), true);
                  // Multi Answer: una stazione cliccata, che non mi chiama
                  if (m_nbmMaAct) m_nbmMaAct->setChecked (true);
                  doubleClickOnCall (QStringLiteral ("120000 -10  0.2 1500 ~  CQ OK1ABC JN79"), QStringLiteral ("OK1ABC"), Qt::NoModifier, QStringLiteral ("OK1ABC"));
                  check (QStringLiteral ("Multi Answer, in coda"), m_nbmMaOn && (m_nbmMaQueue.size () == 1 || m_nbmMaTarget == QLatin1String ("OK1ABC")),   // voce 693: a TX ferma si serve subito
                         QStringLiteral ("%1 in coda").arg (m_nbmMaQueue.size ()));
                  nbmMaAnswerNow (0, QStringLiteral ("prova"));
                }
             << [=] {
                  check (QStringLiteral ("Multi Answer, risponde a chi si clicca"), ui->dxCallEntry->text () == QLatin1String ("OK1ABC"), ui->dxCallEntry->text ());
                  next (QStringLiteral ("Multi Answer, si parte dal rapporto"), 2);
                  if (m_nbmMaAct) m_nbmMaAct->setChecked (false);
                  key (Qt::Key_Escape);
                }
             << [=] {tx1Is (QStringLiteral ("dopo la Multi Answer"), true);};
      everyView ([=] (QString const& where, QString const& view) {
          tx1Is (where, true);
          if (view == QLatin1String ("JTDX"))
            {
              auto * box = findChild<QAbstractButton *> (QStringLiteral ("nbmJtdxSkipTx1"));
              check (where + QStringLiteral (", casella SkipTx1"), box && box->isVisible () && box->isChecked (), box && box->isChecked () ? QStringLiteral ("segnata") : QStringLiteral ("vuota"));
            }
          key (Qt::Key_Escape);
        });
      *steps << [=] {theme (QStringLiteral ("WSJT-X classico"));};
      settle ();
      *steps << [=] {
                  tx1Is (QStringLiteral ("tema WSJT-X classico"), true);
                  theme (QStringLiteral ("Chiaro"));
                  auto * a = findChild<QAction *> (QStringLiteral ("nbmActSkipTx1"));
                  check (QStringLiteral ("voce del menu Automatismi"), a && a->isChecked (), a ? a->text () : QStringLiteral ("manca"));
                  if (a) a->trigger ();
                }
             << [=] {tx1Is (QStringLiteral ("rimesso dal menu"), false); dx (QStringLiteral ("SP9ABC"), QStringLiteral ("JN99"));}
             << [=] {next (QStringLiteral ("rimesso, si parte dal locatore"), 1); twice (ui->txb1);}   // finisce saltato, per «riavvio»
             << [=] {tx1Is (QStringLiteral ("saltato di nuovo"), true); key (Qt::Key_Escape);};
    }
  else if (part == QLatin1String ("dx"))
    {
      *steps << [=] {
          if (isMaximized ()) showNormal ();
          nbmDropAlerts ();
          resize (1600, 900);
          m_config.set_my_station (QStringLiteral ("CE3SX"), QStringLiteral ("FF46"));
          nbmProfApplyStation ();
          if (m_nbmMaAct && m_nbmMaAct->isChecked ()) m_nbmMaAct->setChecked (false);
          act (QStringLiteral ("nbmActViewNormal"));
          mode (ui->actionFT8);
        };
      everyView ([=] (QString const& where, QString const& view) {clearDxLook (where, view); heardLook (where, view);});
      *steps << [=] {theme (QStringLiteral ("WSJT-X classico"));};
      settle ();
      *steps << [=] {clearDxLook (QStringLiteral ("tema WSJT-X classico"), QStringLiteral ("normale"));};
      // una trasmissione partita finisce. Le condizioni si mettono per un attimo, senza mai trasmettere (NBM_TEST_NO_TX)
      auto inTheAir = [=] (QString const& when) {
          dx (QStringLiteral ("LZ1XYZ"), QStringLiteral ("KN22"));
          QScopedValueRollback<bool> const transmitting {m_transmitting, true}, on {m_auto, true}, halt {m_nbmMaHalt, false}, hunt {m_nbmHuntTxBlocked, false};
          auto const progress = m_QSOProgress;
          m_QSOProgress = REPORT;
          clearDxNow ();
          bool const restart = m_restart, stillOn = m_auto;
          guiUpdate ();   // qui WSJT-X ferma la trasmissione se il messaggio scelto e' vuoto
          check (when, !m_nbmMaHalt && !restart && m_transmitting, QStringLiteral ("%1; %2").arg (m_nbmMaHalt ? QStringLiteral ("TAGLIATA") : restart ? QStringLiteral ("RIFATTA") : QStringLiteral ("finisce"), dxText ()));
          check (when + QStringLiteral (", poi Abilita TX spento"), !stillOn, stillOn ? QStringLiteral ("acceso") : QStringLiteral ("spento"));
          if (m_QSOProgress != CALLING) m_QSOProgress = progress;
        };
      *steps << [=] {inTheAir (QStringLiteral ("a trasmissione partita"));}
             << [=] {
                  // Tx5 tenuto dall'operatore (pulsante Tx5): via solo se nomina la stazione tolta
                  QScopedValueRollback<bool> const kept {keepTx5, true};
                  for (bool const names : {true, false})
                    {
                      dx (QStringLiteral ("LZ1XYZ"), QStringLiteral ("KN22"));
                      ui->tx5->setCurrentText (names ? QStringLiteral ("LZ1XYZ CE3SX 73") : QStringLiteral ("TNX QSO 73"));
                      clearDxNow ();
                      check (QStringLiteral ("Tx5 tenuto %1").arg (names ? QStringLiteral ("col nominativo") : QStringLiteral ("di testo libero")),
                             ui->dxCallEntry->text ().isEmpty () && ui->tx5->currentText ().isEmpty () == names, dxText ());
                      ui->tx5->setCurrentText (QString {});
                    }
                }
             << [=] {
                  // mentre si chiama CQ: Abilita TX resta com'era e il messaggio scelto resta il CQ
                  QScopedValueRollback<bool> const on {m_auto, true};
                  m_QSOProgress = CALLING;
                  ui->txrb6->setChecked (true);
                  clearDxNow ();
                  check (QStringLiteral ("mentre si chiama CQ"), m_auto && !m_restart && ui->txrb6->isChecked () && !m_transmitting, dxText ());
                }
             << [=] {configureHound (true, ModeEntry::RetunePolicy::Preserve);}
             << [=] {inTheAir (QStringLiteral ("a trasmissione partita, in Hound"));}
             << [=] {configureHound (false, ModeEntry::RetunePolicy::Preserve);}
             << [=] {
                  // Multi Answer a uno slot: chi si toglie dal campo si lascia, e se richiama rientra
                  if (m_nbmMaAct) m_nbmMaAct->setChecked (true);
                  m_nbmMa.maxSlots = 1;
                  m_nbmMaIgnored.clear ();
                  m_nbmMaLeft.clear ();
                  doubleClickOnCall (QStringLiteral ("120000 -10  0.2 1500 ~  CQ OK1ABC JN79"), QStringLiteral ("OK1ABC"), Qt::NoModifier, QStringLiteral ("OK1ABC"));
                  nbmMaAnswerNow (0, QStringLiteral ("prova"));
                }
             << [=] {
                  check (QStringLiteral ("Multi Answer, uno slot"), nbmMaSlotsEffective () == 1 && m_nbmMaTarget == QLatin1String ("OK1ABC") && ui->dxCallEntry->text () == QLatin1String ("OK1ABC"),
                         QStringLiteral ("risponde a «%1»").arg (m_nbmMaTarget));
                  clearDxNow ();
                  check (QStringLiteral ("Multi Answer, tolto dal campo"), m_nbmMaTarget.isEmpty () && dxEmpty (), QStringLiteral ("bersaglio «%1»").arg (m_nbmMaTarget));
                  nbmMaCollect (DecodedText {QStringLiteral ("120100 -10  0.2 1500 ~  CE3SX OK1ABC -08")});
                  check (QStringLiteral ("Multi Answer, se richiama rientra in coda"), m_nbmMaQueue.size () == 1 && m_nbmMaQueue.first ().call == QLatin1String ("OK1ABC"),
                         QStringLiteral ("%1 in coda").arg (m_nbmMaQueue.size ()));
                  m_nbmMaQueue.clear ();
                }
             << [=] {
                  // con piu' slot i QSO vanno avanti da soli: il pulsante svuota il campo e basta
                  m_nbmMa.maxSlots = 3;
                  m_nbmMa.unlock = true;
                  QStringList const calls {QStringLiteral ("OK1ABC"), QStringLiteral ("SP9XYZ")};
                  for (auto const& c : calls)
                    {
                      NbmMaSlot sl;
                      sl.call = c;
                      sl.sent = QStringLiteral ("-10");
                      m_nbmMaSlots << sl;
                      m_nbmMaTxMsgs << qMakePair (c + QStringLiteral (" CE3SX -10"), 1500 + 60 * m_nbmMaTxMsgs.size ());
                    }
                  auto const messages = m_nbmMaTxMsgs;
                  dx (calls.first (), QStringLiteral ("JN79"));
                  QScopedValueRollback<bool> const on {m_auto, true};
                  m_QSOProgress = REPORT;
                  clearDxNow ();
                  check (QStringLiteral ("Multi Answer, piu' slot"), nbmMaSlotsEffective () == 3 && m_nbmMaSlots.size () == 2 && m_nbmMaTxMsgs == messages && m_auto && dxEmpty (),
                         QStringLiteral ("%1 slot, %2 messaggi, Abilita TX %3; %4").arg (m_nbmMaSlots.size ()).arg (m_nbmMaTxMsgs.size ())
                           .arg (m_auto ? QStringLiteral ("acceso") : QStringLiteral ("SPENTO"), dxText ()));
                  m_nbmMaSlots.clear ();
                  m_nbmMaTxMsgs.clear ();
                }
             << [=] {if (m_nbmMaAct) m_nbmMaAct->setChecked (false); key (Qt::Key_Escape);};
    }
  else if (part == QLatin1String ("bande"))
    {
      // le bande che si vedono in questo momento, con la loro scritta: pulsanti e tendine (non l'elenco delle frequenze)
      auto seen = [this] {
          QStringList all, r;
          for (auto const& b : nbm::bandButtons ()) all << QString::fromLatin1 (b.label);
          auto note = [&all, &r] (QString text) {
              text.remove (QChar {0x200E}).remove (QLatin1Char ('&'));
              if (all.contains (text) && !r.contains (text)) r << text;
            };
          for (auto * b : findChildren<QPushButton *> ()) if (b->isVisible ()) note (b->text ());
          for (auto * c : findChildren<QComboBox *> ())
            if (c->isVisible () && c != ui->bandComboBox) for (int i = 0; i < c->count (); ++i) note (c->itemText (i));
          return r;
        };
      // come fa l'operatore: Vista › Pulsanti dei modi e delle bande…, le pillole, «Applica». La finestra e' modale
      auto pick = [this] (QList<QPair<QString, bool>> const& wanted) {
          bool done = false;
          QTimer::singleShot (0, this, [wanted, &done] {
              auto * dlg = qobject_cast<QDialog *> (QApplication::activeModalWidget ());
              if (!dlg) return;
              int found = 0;
              for (auto * b : dlg->findChildren<QPushButton *> ())
                for (auto const& w : wanted)
                  if (b->property ("nbmBand").toString () == w.first)
                    {
                      ++found;
                      if (b->isChecked () != w.second) b->click ();
                    }
              done = found == wanted.size ();
              if (done) dlg->accept (); else dlg->reject ();
            });
          auto * a = findChild<QAction *> (QStringLiteral ("nbmActModeBandButtons"));
          if (a) a->trigger ();
          return done;
        };
      QString const qo100 = QStringLiteral ("QO-100"), b40 = QStringLiteral ("40 m"), b20 = QStringLiteral ("20 m");
      *steps << [=] {
          if (isMaximized ()) showNormal ();
          nbmDropAlerts ();
          act (QStringLiteral ("nbmActViewNormal"));
          m_settings->remove (QStringLiteral ("NBM/HiddenBands"));   // le impostazioni di una prova di prima
          m_settings->remove (QStringLiteral ("NBM/ShownBands"));
          m_settings->setValue (QStringLiteral ("NBM/Qo100/Enabled"), false);
          nbmApplyHiddenBands ();
          mode (ui->actionFT8);
        };
      everyView ([=] (QString const& where, QString const& view) {
          bool const listOnly = view == QLatin1String ("JTDX");   // li' le bande sono solo nell'elenco delle frequenze
          bool ok = pick ({{QStringLiteral ("40m"), false}, {qo100, true}});
          auto r = seen ();
          check (where + QStringLiteral (", tolti i 40 m e messa QO-100"), ok && (listOnly ? r.isEmpty () : r.contains (b20) && !r.contains (b40) && r.contains (qo100)),
                 listOnly ? QStringLiteral ("nessun pulsante di banda ") + r.join (QStringLiteral (", ")) : r.join (QStringLiteral (", ")));
          ok = pick ({{QStringLiteral ("40m"), true}, {qo100, false}});
          r = seen ();
          check (where + QStringLiteral (", rimessi i 40 m e tolta QO-100"), ok && (listOnly ? r.isEmpty () : r.contains (b20) && r.contains (b40) && !r.contains (qo100)),
                 listOnly ? QStringLiteral ("nessun pulsante di banda ") + r.join (QStringLiteral (", ")) : r.join (QStringLiteral (", ")));
        });
      *steps << [=] {
          // coi pulsanti VHF / UHF QO-100 tornava da sola
          bool const vhf = ui->actionVHF_UHF_Buttons->isChecked ();
          if (!vhf) ui->actionVHF_UHF_Buttons->trigger ();
          auto const r = seen ();
          check (QStringLiteral ("pulsanti VHF / UHF, QO-100 tolta"), !r.isEmpty () && !r.contains (qo100), r.join (QStringLiteral (", ")));
          if (!vhf) ui->actionVHF_UHF_Buttons->trigger ();
        };
    }
  else if (part == QLatin1String ("cascata"))
    {
      // la riga verticale piu' lunga di un colore nella cascata: intera, o un segno in alto
      auto line = [this] (QColor const& colour) {
          auto const img = m_wideGraph->nbmPlotter ()->grab ().toImage ().convertToFormat (QImage::Format_RGB32);
          int best = 0;
          for (int x = 0; x < img.width (); ++x)
            for (int y = 0, run = 0; y < img.height (); ++y) best = qMax (best, run = img.pixel (x, y) == colour.rgb () ? run + 1 : 0);
          return best;
        };
      auto choose = [this] (char const * name) {   // dal menu ☰ › Vista, come fa l'operatore
          auto * m = findChild<QMenu *> (QStringLiteral ("nbmMenuWfLines"));
          if (m) for (auto * a : m->actions ()) if (a->objectName () == QLatin1String {name}) {a->trigger (); return a->isChecked ();}
          return false;
        };
      auto buttonLook = [this] {
          auto * b = m_wideGraph->findChild<QPushButton *> (QStringLiteral ("nbmSpectrumLook"));
          if (!b) return QStringLiteral ("manca");
          QStringList bad;
          if (!b->isVisible ()) bad << QStringLiteral ("non si vede");
          for (auto * w : b->parentWidget ()->findChildren<QWidget *> (QString {}, Qt::FindDirectChildrenOnly))   // e gli altri della testata
            if (w->isVisible () && w->visibleRegion ().boundingRect ().size () != w->size ())
              bad << QStringLiteral ("%1 a %2,%3 %4x%5 (ne chiede %6) tagliato in una testata di %7x%8").arg (w == b ? QStringLiteral ("il pulsante") : w->objectName ()).arg (w->x ()).arg (w->y ())
                       .arg (w->width ()).arg (w->height ()).arg (w->sizeHint ().height ()).arg (b->parentWidget ()->width ()).arg (b->parentWidget ()->height ());
          int others = 0;   // vista MSHV: la riga dei comandi resta sottile come prima
          for (auto * w : b->parentWidget ()->findChildren<QWidget *> (QString {}, Qt::FindDirectChildrenOnly)) if (w != b && w->isVisible ()) others = qMax (others, w->height ());
          if (m_wideGraph->nbmEmbedded () && b->parentWidget ()->height () > qMax (others, 23))
            bad << QStringLiteral ("riga alta %1 px, il pulsante %2, gli altri %3").arg (b->parentWidget ()->height ()).arg (b->height ()).arg (others);
          if (b->fontMetrics ().horizontalAdvance (b->text ()) + 4 > b->width () || b->fontMetrics ().ascent () + 2 > b->height ()) bad << QStringLiteral ("scritta tagliata");
          for (auto * w : b->parentWidget ()->findChildren<QWidget *> (QString {}, Qt::FindDirectChildrenOnly))
            if (w != b && w->isVisible () && w->geometry ().intersects (b->geometry ())) bad << QStringLiteral ("sopra %1").arg (w->objectName ());
          return bad.join (QStringLiteral ("; "));
        };
      *steps << [=] {
          if (isMaximized ()) showNormal ();
          nbmDropAlerts ();
          act (QStringLiteral ("nbmActViewNormal"));
          mode (ui->actionFT8);
          m_wideGraph->show ();
        }
             << [=] {
                  ui->RxFreqSpinBox->setValue (900);   // uguali, il rosso copre il verde
                  ui->TxFreqSpinBox->setValue (1900);
                };
      everyView ([=] (QString const& where, QString const&) {
          auto * m = findChild<QMenu *> (QStringLiteral ("nbmMenuWfLines"));
          int choices = 0;
          if (m) for (auto * a : m->actions ()) choices += a->isCheckable () && a->isVisible ();
          check (where + QStringLiteral (", ☰ › Vista"), m && choices == 8   /* 7 dalla voce 737: i nominativi; 8 dalla 848: la scala */ && m->menuAction ()->isVisible () && ui->menuView->actions ().contains (m->menuAction ()),
                 QStringLiteral ("%1 scelte in «%2»").arg (choices).arg (m ? m->title () : QString {}));
          auto * b = m_wideGraph->findChild<QPushButton *> (QStringLiteral ("nbmSpectrumLook"));
          auto const bad = buttonLook ();
          check (where + QStringLiteral (", pulsante"), bad.isEmpty (), QStringLiteral ("«%1», Spettro %2x%3%4 %5").arg (b ? b->text () : QString {}).arg (m_wideGraph->width ())
                   .arg (m_wideGraph->height ()).arg (m_wideGraph->nbmEmbedded () ? QStringLiteral (" nella finestra") : QString {}, bad));
          bool const top = choose ("nbmActWfLinesTop");
          int const green = line (Qt::green), red = line (Qt::red);
          check (where + QStringLiteral (", linee solo in alto"), top && green >= 20 && green <= 30 && red >= 20 && red <= 30, QStringLiteral ("RX %1 px, TX %2 px").arg (green).arg (red));
          grabTo (QStringLiteral ("cascata-spettro-") + QString {where}.replace (QStringLiteral (", "), QStringLiteral ("-")), m_wideGraph.data ());
          bool const full = choose ("nbmActWfLinesFull");
          int const greenFull = line (Qt::green), redFull = line (Qt::red);
          check (where + QStringLiteral (", linee intere"), full && greenFull > 40 && greenFull == redFull, QStringLiteral ("RX %1 px, TX %2 px").arg (greenFull).arg (redFull));
        });
      *steps << [=] {
          // la testata col tema NBMODES, a ogni larghezza (la prova unitaria la guarda senza tema, in tre lingue)
          int cut = 0;
          QString last;
          for (int w = 420; w <= 1700; w += 64)
            {
              m_wideGraph->resize (w, 400);
              for (int i = 0; i < 3; ++i) QCoreApplication::sendPostedEvents (nullptr, QEvent::LayoutRequest);
              auto const bad = buttonLook ();
              if (!bad.isEmpty ()) {++cut; last = QStringLiteral ("%1 px: %2").arg (m_wideGraph->width ()).arg (bad);}
            }
          check (QStringLiteral ("testata a ogni larghezza"), cut == 0, cut ? QStringLiteral ("%1 larghezze sbagliate, %2").arg (cut).arg (last) : QStringLiteral ("da 420 a 1700 px"));
          bool const right = choose ("nbmActWfTimeRight");
          auto * combo = m_wideGraph->findChild<QComboBox *> (QStringLiteral ("timestampComboBox"));
          check (QStringLiteral ("ora a destra"), right && combo && combo->currentIndex () == 2 && m_settings->value (QStringLiteral ("WideGraph/Timestamp")).toInt () == 2,
                 QStringLiteral ("salvato %1").arg (m_settings->value (QStringLiteral ("WideGraph/Timestamp")).toString ()));
        };
    }
  else if (part == QLatin1String ("hsh"))
    {
      // voce 801 (IU1TKT; IC8TEM: «molta attenzione ai test video della presenza del pulsante hound e superhound in tutte le gui»):
      // ogni vista a ogni misura di NBM_V655_SIZES, chiaro e scuro, con e senza barra dei menu; poi gli altri modi e l'SWL
      auto pairs = [=] (QString const& where) {
          int n = 0;
          for (auto const& p : m_nbmDxpedPairs)
            {
              if (!p || !p->isVisibleTo (this)) continue;
              ++n;
              auto * pair = static_cast<nbm::dxped::Pair *> (p.data ());
              for (auto * b : {pair->hound (), pair->superHound ()})
                {
                  int const text = b->fontMetrics ().horizontalAdvance (b->text ());
                  auto const in = b->visibleRegion ().boundingRect ();
                  QPoint const at = b->mapTo (this, b->rect ().center ());
                  bool const top = childAt (at) == b;   // nessuno sopra
                  check (where + QStringLiteral (", ") + b->text (), in.size () == b->size () && b->width () >= text + 4 && b->height () >= b->fontMetrics ().height () && top && rect ().contains (at),
                         QStringLiteral ("%1x%2 a %3,%4, in vista %5x%6, scritta %7%8").arg (b->width ()).arg (b->height ()).arg (at.x ()).arg (at.y ())
                           .arg (in.width ()).arg (in.height ()).arg (text).arg (top ? QString {} : QStringLiteral (", COPERTO")));
                }
            }
          check (where + QStringLiteral (", una coppia"), n == 1, QString::number (n));
        };
      auto shot = [=] (QString const& where) {
          steady ();
          nbmDropAlerts ();
          pairs (where + QStringLiteral (" [%1x%2]").arg (width ()).arg (height ()));
          grabTo (where);
        };
      auto all = views;
      all.insert (1, {"banda", {QStringLiteral ("nbmActViewNormal"), QStringLiteral ("nbmActArr_band")}, 1600, 900});
      QList<QSize> sizes;
      for (auto const& s : qEnvironmentVariable ("NBM_V655_SIZES", QStringLiteral ("1024x705,1366x705,1600x860,1900x980")).split (QLatin1Char (',')))
        sizes << QSize {s.section (QLatin1Char ('x'), 0, 0).toInt (), s.section (QLatin1Char ('x'), 1).toInt ()};
      for (bool const dark : {false, true})
        {
          *steps << [=] {theme (dark ? QStringLiteral ("Notte") : QStringLiteral ("Chiaro"));};
          for (auto const& v : all)
            for (auto const& size : sizes)
              {
                auto const where = QStringLiteral ("%1-%2-%3").arg (QString::fromUtf8 (v.name)).arg (size.width ()).arg (dark ? QStringLiteral ("scuro") : QStringLiteral ("chiaro"));
                *steps << [=] {mode (ui->actionFT8); nbmDropAlerts (); resize (size); for (auto const& a : v.acts) act (a); resize (size);}
                       << [=] {resize (size);} << [=] {shot (where + QStringLiteral ("-menu"));}
                       << [=] {ui->cbMenus->setChecked (false);} << [=] {resize (size);} << [=] {shot (where + QStringLiteral ("-senzamenu"));}
                       << [=] {ui->cbMenus->setChecked (true);};
                if (dark || (size.width () != 1024 && size.width () != 1366)) continue;
                for (auto * m : {ui->actionFT4, ui->actionQ65, ui->actionMSK144, ui->actionWSPR})
                  *steps << [=] {mode (m);} << [=] {resize (size);} << [=] {shot (where + QLatin1Char ('-') + m_mode);};
                *steps << [=] {mode (ui->actionFT8);} << [=] {ui->actionSWL_Mode->trigger ();} << [=] {resize (size);}
                       << [=] {shot (where + QStringLiteral ("-SWL")); ui->actionSWL_Mode->trigger ();};
              }
        }
    }
  else if (part == QLatin1String ("finestre"))
    {
      // foto della finestra aperta da un'azione, anche modale: la scatta un timer partito prima, che poi la chiude
      auto window = [=] (QString const& name, std::function<void ()> const& open) {
          auto const before = QApplication::topLevelWidgets ();
          // voce 839: le impostazioni del cluster stanno nella finestra Telnet, che non e' un QDialog
          auto isWindow = [] (QWidget * t) {return qobject_cast<QDialog *> (t) || t->objectName () == QLatin1String ("nbmTelnetWindow");};
          auto photo = [=] {
              QWidget * w = QApplication::activeModalWidget ();
              if (!w)
                for (auto * t : QApplication::topLevelWidgets ())
                  if (t != this && t != m_wideGraph.data () && t != m_nbmHeardWin && t->isVisible () && isWindow (t) && !before.contains (t)) w = t;
              if (!w)   // finestra che esisteva gia' ed e' tornata a vista
                for (auto * t : QApplication::topLevelWidgets ())
                  if (t != this && t != m_wideGraph.data () && t->isVisible () && isWindow (t)) w = t;
              check (name, w != nullptr, w ? QStringLiteral ("«%1» %2x%3, minimo %4x%5").arg (w->windowTitle ()).arg (w->width ()).arg (w->height ())
                                                 .arg (w->minimumSizeHint ().width ()).arg (w->minimumSizeHint ().height ()) : QStringLiteral ("non si e' aperta"));
              if (!w) return;
              grabTo (name, w);
              if (auto * d = qobject_cast<QDialog *> (w)) d->reject (); else w->close ();
            };
          QTimer::singleShot (2500, this, photo);
          open ();
        };
      auto settings = [=] (QString const& name, QString const& control) {
          window (name, [=] {
              QTimer::singleShot (1200, this, [=] {
                  auto * w = QApplication::activeModalWidget ();
                  auto * c = w ? w->findChild<QWidget *> (control) : nullptr;
                  check (name + QStringLiteral (", controllo"), c != nullptr, control);
                  for (QWidget * p = c, * q = c ? c->parentWidget () : nullptr; q; p = q, q = q->parentWidget ())
                    {
                      if (auto * t = qobject_cast<QTabWidget *> (q))
                        for (int i = 0; i < t->count (); ++i) if (t->widget (i) == p || t->widget (i)->isAncestorOf (c)) t->setCurrentIndex (i);
                    }
                  for (QWidget * q = c ? c->parentWidget () : nullptr; q; q = q->parentWidget ())
                    if (auto * a = qobject_cast<QScrollArea *> (q)) a->ensureWidgetVisible (c, 20, 160);
                });
              on_actionSettings_triggered ();
            });
        };
      auto rows = [=] {
          for (auto const& c : {QStringLiteral ("K1ABC"), QStringLiteral ("VK9XX")})
            if (!nbm::wantedList ().entries.contains (c)) nbm::wantedList ().entries << c;   // solo in memoria
          auto const band = m_config.bands ()->find (m_operatingFrequency.rx ());
          ui->decodedTextBrowser->new_period ();
          for (auto const * l : {"120000 -08  0.2 1500 ~  CQ K1ABC FN42", "120000 -12  0.1  820 ~  CQ SP9ABC KN09", "120000 -15  0.3 1130 ~  EA3XYZ VK9XX -10",
                                 "120000 -03  0.1 2210 ~  CQ IK4ZZZ JN54", "120000 -19  0.4  640 ~  <...> DL1XYZ R-12", "120000 -17  0.2 1890 ~  IZ0ZZZ <...> RR73"})
            ui->decodedTextBrowser->displayDecodedText (DecodedText {QString::fromLatin1 (l)}, m_config.my_callsign (), m_mode, m_config.DXCC (), m_logBook, band, m_config.ppfx ());
        };
      settle ();   // benvenuto e altre finestre dell'avvio
      settle ();
      *steps << [=] {
          for (auto * w : QApplication::topLevelWidgets ())
            if (auto * d = qobject_cast<QDialog *> (w))
              if (d != m_wideGraph.data () && d->isVisible ()) d->reject ();
        };
      for (bool const dark : {false, true})
        {
          auto const t = dark ? QStringLiteral ("-scuro") : QStringLiteral ("-chiaro");
          *steps << [=] {theme (dark ? QStringLiteral ("Notte") : QStringLiteral ("Chiaro"));} << [=] {mode (ui->actionFT8);};
          for (auto const& v : views)
            *steps << [=] {nbmDropAlerts (); for (auto const& a : v.acts) act (a); resize (1024, 705);} << [=] {resize (1024, 705);} << [=] {steady ();}
                   << [=] {
                        rows ();
                        // 794: solo i due Ricercati in grassetto
                        QStringList bold;
                        for (auto b = ui->decodedTextBrowser->document ()->begin (); b.isValid (); b = b.next ())
                          for (auto it = b.begin (); !it.atEnd (); ++it)
                            if (it.fragment ().charFormat ().fontWeight () > QFont::Normal) {bold << b.text ().mid (24, 18).trimmed (); break;}
                        check (QStringLiteral ("794 grassetto %1%2").arg (QString::fromUtf8 (v.name), t), true, bold.join (QStringLiteral (" | ")));
                      }
                   << [=] {nbmDropAlerts (); grabTo (QStringLiteral ("righe-") + QString::fromUtf8 (v.name) + t);};
          *steps << [=] {for (auto const& a : views[0].acts) act (a); resize (1366, 705);}
                 << [=] {window (QStringLiteral ("804-caccia") + t, [=] {act (QStringLiteral ("nbmActHuntOptions"));});}
                 << [] {} << [] {} << [] {} << [] {} << [] {}
                 << [=] {window (QStringLiteral ("805-altro-log") + t, [=] {act (QStringLiteral ("nbmActOtherAdif"));});}
                 << [] {} << [] {} << [] {} << [] {} << [] {}
                 << [=] {window (QStringLiteral ("792-cluster-impostazioni") + t, [=] {act (QStringLiteral ("nbmActClusterSettings"));});}
                 << [] {} << [] {} << [] {} << [] {} << [] {}
                 << [=] {window (QStringLiteral ("792-cluster") + t, [=] {act (QStringLiteral ("nbmActCluster"));});}
                 << [] {} << [] {} << [] {} << [] {} << [] {}
                 << [=] {
                      window (QStringLiteral ("805-log-jtdx") + t, [=] {
                          QTimer::singleShot (900, this, [=] {
                              for (auto * w : QApplication::topLevelWidgets ())
                                if (auto * files = w->isVisible () ? w->findChild<QComboBox *> (QStringLiteral ("nbmOtherAdifFiles")) : nullptr)
                                  {
                                    int const i = files->findText (QStringLiteral ("JTDX"), Qt::MatchContains);
                                    if (i >= 0) files->setCurrentIndex (i);
                                    auto * box = w->findChild<QWidget *> (QStringLiteral ("nbmOtherAdifAppend"));
                                    check (QStringLiteral ("805 casella nel log JTDX") + t, i < 0 || (box && box->isVisible ()), i < 0 ? QStringLiteral ("nessun JTDX su questo PC") : QStringLiteral ("in vista"));
                                  }
                            });
                          act (QStringLiteral ("nbmActOtherAdif"));
                        });
                    }
                 << [] {} << [] {} << [] {} << [] {} << [] {}
                 << [=] {act (QStringLiteral ("nbmActHeardList"));} << [] {} << [] {}
                 << [=] {
                      check (QStringLiteral ("808 Chi mi riceve") + t, m_nbmHeardWin && m_nbmHeardWin->isVisible (), {});
                      if (!m_nbmHeardWin) return;
                      grabTo (QStringLiteral ("808-chi-mi-riceve") + t, m_nbmHeardWin);
                      m_nbmHeardWin->hide ();
                    }
                 << [=] {
                      nbmDropAlerts ();
                      if (m_nbmDm4x) for (int i = 0; i < 2; ++i) emit m_nbmDm4x->problem (QStringLiteral ("prova"));
                      resize (1600, 860);
                    }
                 << [] {} << [] {}
                 << [=] {grabTo (QStringLiteral ("807-dm4x") + t);}
                 << [] {} << [] {} << [] {} << [] {} << [] {}
                 << [=] {settings (QStringLiteral ("789-udp") + t, QStringLiteral ("nbmUdpLogUpload"));}
                 << [] {} << [] {} << [] {} << [] {} << [] {};
          for (bool const sdr : {true, false})
            *steps << [=] {
                         m_nbmSdrDevice = QStringLiteral ("C:/prova/ExtIO_PROVA.dll");
                         window (QStringLiteral ("810-avviso-%1").arg (sdr ? QStringLiteral ("sdr") : QStringLiteral ("sola")) + t, [=] {
                             nbmRadioGuardAct ({sdr ? nbm::RadioGuard::Kind::SdrMoved : nbm::RadioGuard::Kind::Alone, 7074000, 7044000}, 7074000);
                           });
                       }
                   << [] {} << [] {} << [] {} << [] {} << [] {} << [] {} << [] {} << [] {}
                   << [=] {m_settings->remove ("NBM/Sdr/HoldCenterDlls"); QFile::remove (m_nbmGuardZip); m_nbmGuardZip.clear ();};
        }
      // 802: scatti fitti in su, poi in giu': la cifra a video non torna mai indietro e alla fine la frequenza e' quella
      for (int const dir : {1, -1})
        *steps << [=] {
          Frequency const from = m_operatingFrequency.rx ();
          double last = 0;
          int back = 0;
          for (int i = 0; i < 60; ++i)
            {
              if (i < 25) nbmWheelTurn (dir, 1000.);
              QEventLoop loop;
              QTimer::singleShot (i < 25 ? 60 : 50, &loop, &QEventLoop::quit);
              loop.exec ();
              double const now = ui->labDialFreq->text ().remove (QLatin1Char (' ')).replace (QLatin1Char (','), QLatin1Char ('.')).toDouble ();
              if (i && (now - last) * dir < 0) ++back;
              last = now;
            }
          qint64 const moved = qint64 (m_operatingFrequency.rx ()) - qint64 (from);
          check (QStringLiteral ("802 rotella, 25 scatti da 1 kHz %1").arg (dir > 0 ? QStringLiteral ("in su") : QStringLiteral ("in giu'")),
                 !back && moved == dir * 25000, QStringLiteral ("spostata di %1 Hz, passi indietro %2, a video %3").arg (moved).arg (back).arg (ui->labDialFreq->text ()));
        };
    }
  else if (part == QLatin1String ("riavvio"))
    {
      *steps << [=] {if (isMaximized ()) showNormal (); nbmDropAlerts (); resize (1600, 900);};
      settle ();
      *steps << [=] {tx1Is (QStringLiteral ("al riavvio"), true); dx (QStringLiteral ("SP9ABC"), QStringLiteral ("JN99"));}
             << [=] {next (QStringLiteral ("al riavvio si parte dal rapporto"), 2);};
    }

  auto * t = new QTimer {this};
  t->setInterval (500);
  connect (t, &QTimer::timeout, this, [st, steps, t, file] {
      if (!steps->isEmpty ())
        {
          auto const f = steps->takeFirst ();
          t->stop ();   // una finestra modale fa girare gli eventi: il passo dopo aspetta questo
          f ();
          t->start ();
          return;
        }
      t->stop ();
      QFile out {file};
      if (out.open (QIODevice::WriteOnly | QIODevice::Text))
        {
          QTextStream ts {&out};
          ts.setCodec ("UTF-8");
          ts << st->lines.join ('\n') << '\n' << (st->lines.size () - st->errors) << " controlli giusti, " << st->errors << " errori\n";
        }
      LOG_INFO ("Voci 655-658, prova: " << st->errors << " errori");
      QCoreApplication::exit (st->errors ? 1 : 0);
    });
  t->start ();
}
