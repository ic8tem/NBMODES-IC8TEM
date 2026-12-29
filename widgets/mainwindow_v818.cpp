// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 818, IC8TEM: «Sì, mettilo»; idea dal WSJT-X QO-100 di PA1HD): contatore dei QSO e dei quadrati
// del modo in uso, da una data scelta. I conti sono in logbook/NbmQsoCount.hpp, fatti dal filo che legge il log; la scritta e
// la finestra in NbmQsoCounter.hpp. Di serie acceso: usa solo spazio gia' vuoto.
#include "mainwindow.h"

#include <QAction>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QSettings>
#include <QStatusBar>

#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "NbmClockFix.hpp"
#include "NbmQsoCounter.hpp"
#include "logbook/NbmQsoCount.hpp"

namespace
{
  char const * const kShow = "NBM/QsoCount/Show";
  char const * const kFrom = "NBM/QsoCount/From";   // aaaaMMgghhmm UTC, vuoto = tutto il log

  // «FT8: 36 QSO · 21 quadrati», tutti i modi, partenza
  QStringList countLines (WorkedBefore const& log, QString const& mode, QDateTime const& from)
  {
    auto const now = log.qso_count (mode);
    auto const all = log.qso_count ();
    return {now.grids == 1 ? MainWindow::tr ("%1: %2 QSO · 1 grid").arg (mode).arg (now.qsos)
              : MainWindow::tr ("%1: %2 QSO · %3 grids").arg (mode).arg (now.qsos).arg (now.grids),
            MainWindow::tr ("All modes: %1 QSO, %2 grids").arg (all.qsos).arg (all.grids),
            from.isValid () ? MainWindow::tr ("Since %1 UTC").arg (from.toString (QStringLiteral ("yyyy-MM-dd HH:mm"))) : MainWindow::tr ("Whole log")};
  }
}

// una volta, a finestra costruita (createStatusBar la mette in coda)
void MainWindow::nbmQsoCountSetup ()
{
  if (m_nbmQsoCount) return;
  auto * counter = new nbm::qsocount::Counter {this};
  m_nbmQsoCount = counter;
  counter->addPlace (statusBar ());                 // vista JTDX
  nbmQsoCountAddFoot ();                            // compatta, se il programma parte li'
  for (auto * legend : findChildren<QWidget *> (QStringLiteral ("nbmLegend"))) counter->addPlace (legend);
  counter->addPlace (menuBar ());
  // MSHV e 1024 (barra dei menu nascosta): il vuoto della fascia in alto, quando c'e'; se no i conti si leggono nella finestra
  counter->addPlace (findChild<QWidget *> (QStringLiteral ("nbmCompactBar")));
  connect (counter, &nbm::qsocount::Counter::clicked, this, &MainWindow::nbmQsoCountWindow);

  auto * act = new QAction {tr ("QSO and grid counter…"), this};
  act->setObjectName (QStringLiteral ("nbmActQsoCount"));
  connect (act, &QAction::triggered, this, &MainWindow::nbmQsoCountWindow);
  bool placed {false};
  for (auto * menu : findChildren<QMenu *> ())   // File > Log, sotto la finestra Log
    {
      auto const list = menu->actions ();
      for (int i = 0; i < list.size () && !placed; ++i)
        if (list.at (i)->objectName () == QLatin1String ("nbmActLogWindow"))
          {
            menu->insertAction (i + 1 < list.size () ? list.at (i + 1) : nullptr, act);
            placed = true;
          }
    }
  if (!placed) ui->menuFile->addAction (act);

  connect (&m_logBook.worked_before (), &WorkedBefore::qso_count_changed, this, &MainWindow::nbmQsoCountShow);
  m_logBook.set_qso_count_start (nbm::qsocount::startSeconds (nbm::parseLogResetUtc (m_settings->value (kFrom).toString ())));
  nbmQsoCountShow ();
}

// la riga in basso della compatta nasce la prima volta che si apre quella vista
void MainWindow::nbmQsoCountAddFoot ()
{
  if (auto * counter = qobject_cast<nbm::qsocount::Counter *> (m_nbmQsoCount.data ()))
    if (auto * foot = findChild<QWidget *> (QStringLiteral ("nbmCompactFoot"))) counter->addPlace (foot, true);
}

// dopo un QSO, una lettura del log, un cambio di modo o di scelta
void MainWindow::nbmQsoCountShow ()
{
  auto * counter = qobject_cast<nbm::qsocount::Counter *> (m_nbmQsoCount.data ());
  if (!counter) return;
  auto const& log = m_logBook.worked_before ();
  // niente «0 QSO» mentre il log si legge ancora, e niente nei modi senza QSO
  bool const noQsos = m_mode == QLatin1String ("WSPR") || m_mode == QLatin1String ("FST4W") || m_mode == QLatin1String ("Echo")
    || m_mode == QLatin1String ("FreqCal");
  if (!m_settings->value (kShow, true).toBool () || !log.qso_count_ready () || noQsos)
    {
      counter->present ({}, {}, {});
      return;
    }
  auto const mode = nbmLogModeNow ();   // il nome che va nel log: nei modi MS non e' m_mode
  auto const now = log.qso_count (mode);
  auto tip = countLines (log, mode, nbm::parseLogResetUtc (m_settings->value (kFrom).toString ()));
  auto const full = tip.first ();
  tip << tr ("Grids are counted by their first 4 characters: JO32cg and JO32 are the same grid.");
  tip << tr ("Click: starting date, on or off");
  counter->present (full, QStringLiteral ("%1 · %2").arg (now.qsos).arg (now.grids), tip.join (QLatin1Char ('\n')));
}

void MainWindow::nbmQsoCountWindow ()
{
  auto const& log = m_logBook.worked_before ();
  auto const from = nbm::parseLogResetUtc (m_settings->value (kFrom).toString ());
  nbm::qsocount::Window d {{m_settings->value (kShow, true).toBool (), from}, nbm::clockfix::nowUtc (), this,
                           log.qso_count_ready () ? countLines (log, nbmLogModeNow (), from).join (QLatin1Char ('\n')) : QString {}};
  if (QDialog::Accepted != d.exec ()) return;
  auto const c = d.choice ();
  m_settings->setValue (kShow, c.on);
  m_settings->setValue (kFrom, c.from.isValid () ? c.from.toString (QStringLiteral ("yyyyMMddHHmm")) : QString {});
  LOG_INFO ("Contatore QSO: " << (c.on ? "acceso" : "spento") << ", da "
            << (c.from.isValid () ? c.from.toString (Qt::ISODate).toStdString () : std::string {"tutto il log"}));
  m_logBook.set_qso_count_start (nbm::qsocount::startSeconds (c.from));
  nbmQsoCountShow ();
}

bool MainWindow::nbmQsoCountCheck (QString * where) const
{
  int shown {0};
  bool ok {true};
  *where = QStringLiteral ("nascosto");
  for (auto * label : findChildren<QLabel *> (QStringLiteral ("nbmQsoCount")))
    {
      if (!label->isVisibleTo (this)) continue;
      ++shown;
      auto * host = label->parentWidget ();
      *where = QStringLiteral ("«%1» in %2, da %3 a %4 di %5").arg (label->text (), host->objectName ().isEmpty ()
                 ? QString::fromLatin1 (host->metaObject ()->className ()) : host->objectName ())
        .arg (label->x ()).arg (label->geometry ().right ()).arg (host->width ());
      ok = ok && host->rect ().contains (label->geometry ());
      for (auto * child : host->children ())
        if (auto * w = qobject_cast<QWidget *> (child))
          if (w != label && !w->isWindow () && w->isVisibleTo (host) && w->objectName () != QLatin1String ("nbmNotice")
              && w->geometry ().intersects (label->geometry ()))
            {
              ok = false;
              *where += QStringLiteral (", copre %1 %2").arg (QString::fromLatin1 (w->metaObject ()->className ()), w->objectName ());
            }
      if (auto * menu = qobject_cast<QMenuBar *> (host))
        for (auto * a : menu->actions ())
          if (a->isVisible () && menu->actionGeometry (a).intersects (label->geometry ()))
            {
              ok = false;
              *where += QStringLiteral (", copre il menu %1").arg (a->text ());
            }
    }
  return ok && shown <= 1;
}
