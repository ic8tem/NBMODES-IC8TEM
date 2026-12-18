// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (18/12, voce 497): comportamenti anomali, terzo giro (decisioni di IC8TEM in docs/REQUISITI-IC8TEM.md,
// «Comportamenti anomali, terzo giro del 18/12 mattina»). Le decisioni sono in funzioni pure:
//  - memoria della versione a 32 bit, «Libera e avvisa»: widgets/NbmMemGuard.hpp (test_nbm_mem_guard).
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QDateTime>
#include <QStatusBar>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QToolTip>

#include <cstdlib>
#if defined (Q_OS_WIN)
#include <malloc.h>   // _heapmin
#endif

#include "Logger.hpp"
#include "NbmResources.hpp"          // nbm::ownCommitMB
#include "widgets/NbmMemGuard.hpp"
#include "widgets/NbmPanelLines.hpp"  // nbm::kBuild32Bit
#include "widgets/displaytext.h"

namespace
{
  // soglia per le prove (--test-mode, anche nella x64): NBM_MEMGUARD_LIMIT_MB=<MB>; 0 o assente = guardia normale
  qint64 testLimitMB ()
  {
    bool ok = false;
    auto const v = qEnvironmentVariableIntValue ("NBM_MEMGUARD_LIMIT_MB", &ok);
    return ok && v > 0 ? v : 0;
  }

  // tiene le ultime 'keep' righe di un pannello delle decodifiche (le piu' nuove: in alto con «decodifiche dall'alto»)
  int trimPanel (DisplayText * panel, int keep, bool newestOnTop)
  {
    if (!panel) return 0;
    auto * const doc = panel->document ();
    int const count = doc->blockCount ();
    if (count <= keep) return 0;
    QTextCursor c {doc};
    if (newestOnTop)
      {
        c.setPosition (doc->findBlockByNumber (keep).position ());
        c.movePosition (QTextCursor::End, QTextCursor::KeepAnchor);
      }
    else
      {
        c.movePosition (QTextCursor::Start);
        c.setPosition (doc->findBlockByNumber (count - keep).position (), QTextCursor::KeepAnchor);
      }
    c.removeSelectedText ();
    return count - doc->blockCount ();
  }
}

// avviso leggero: barra di stato e fumetto accanto a un pulsante visibile (niente finestra da chiudere)
void MainWindow::nbmV497Tip (QString const& text, QWidget * near)
{
  showStatusMessage (text);
  if (!near || !near->isVisible ()) near = ui->autoButton;
  if (!near || !near->isVisible () || isMinimized ()) return;
  QToolTip::showText (near->mapToGlobal (QPoint {0, near->height ()}), text, near, {}, 10000);
}

// ogni minuto (on_the_minute)
void MainWindow::nbmV497Minute ()
{
  nbmMemGuardCheck ();
}

// IC8TEM-Claude (18/12, voce 497, IC8TEM: «Libera e avvisa»): solo nella versione a 32 bit (o con la soglia di prova)
void MainWindow::nbmMemGuardCheck ()
{
  qint64 const testLimit = testLimitMB ();
  if (!nbm::kBuild32Bit && !testLimit) return;
  double const used = nbm::ownCommitMB ();   // una chiamata leggera: GetProcessMemoryInfo del solo programma
  if (!nbm::memguard::check (m_nbmMemGuard, qint64 (used), testLimit ? testLimit : nbm::memguard::kLimitMB)) return;

  // 1) storico dei pannelli: restano le ultime 200 righe (quelle che l'operatore sta guardando)
  bool const top = m_config.decodes_from_top ();
  int const band = trimPanel (ui->decodedTextBrowser, 200, top);
  int const rx = trimPanel (ui->decodedTextBrowser2, 200, top);
  // 2) cache della fase tardiva: righe gia' viste oltre il minuto e nominativi sentiti oltre 15 minuti (la fase tardiva
  // le ricostruisce da sola; il database dei nominativi resta: ricaricarlo costerebbe di piu')
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  int const seenBefore = m_nbmLateSeen.size ();
  int const callsBefore = m_nbmLateCalls.size ();
  for (auto it = m_nbmLateSeen.begin (); it != m_nbmLateSeen.end ();)
    if (now - it.value () > 60000) it = m_nbmLateSeen.erase (it); else ++it;
  for (auto it = m_nbmLateCalls.begin (); it != m_nbmLateCalls.end ();)
    if (now - it.value () > 15 * 60000) it = m_nbmLateCalls.erase (it); else ++it;
  m_nbmLateSeen.squeeze ();
  m_nbmLateCalls.squeeze ();
  if (!m_nbmLatePending)
    {
      m_nbmLateBuf.clear ();
      m_nbmLateBuf.squeeze ();
    }
#if defined (Q_OS_WIN)
  _heapmin ();   // restituisce a Windows i blocchi liberi dello heap
#endif
  double const after = nbm::ownCommitMB ();
  LOG_WARN ("MEMORIA: " << qint64 (used) << " MB impegnati (soglia "
            << (testLimit ? testLimit : nbm::memguard::kLimitMB) << " MB, versione a "
            << (nbm::kBuild32Bit ? "32" : "64") << " bit): liberati storico dei pannelli (" << band << " + " << rx
            << " righe) e cache della fase tardiva (" << seenBefore - m_nbmLateSeen.size () << " righe, "
            << callsBefore - m_nbmLateCalls.size () << " nominativi); ora " << qint64 (after) << " MB (volta "
            << m_nbmMemGuard.times << ")");
  nbmV497Tip (tr ("NBMODES was using a lot of memory (%1 MB): older lines of the decode panels and the late decoding "
                  "cache were cleared. Everything keeps working.").arg (qint64 (used)));
}
