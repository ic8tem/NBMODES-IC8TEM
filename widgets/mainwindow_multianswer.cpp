// NBMODES-IC8TEM - Multi Answer (M1, M2, M4; bozzetto M4 approvato il 1/12) e W2 (auto-sequenza
// che segue chi risponde dopo un cambio di chiamata, come JTDX). Protocollo studiato da MSHV (LZ2HV, GPLv3).
// In questa versione gli slot trasmettono uno alla volta: la coda di chi mi chiama viene servita in ordine,
// senza CQ in mezzo; gli slot simultanei (come il Fox) arrivano con la rc6b.
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QAction>
#include <QDateTime>
#include <QLabel>
#include <QListWidget>
#include <QScopedValueRollback>
#include <QSettings>

#include "Logger.hpp"
#include "Radio.hpp"
#include "DecodeClassification.hpp"
#include "DecodedMessageReaction.hpp"
#include "Decoder/decodedtext.h"
#include "logbook/AD1CCty.hpp"
#include "widgets/NbmHunt.hpp"

namespace
{
  bool isSignoff (QString const& w) {return w == QLatin1String ("73") || w == QLatin1String ("RR73") || w == QLatin1String ("RRR");}
  QString stripBrackets (QString c) {return c.remove ('<').remove ('>');}
}

void MainWindow::nbmMaSet (bool on)
{
  if (on == m_nbmMaOn) return;
  m_nbmMaOn = on;
  m_settings->setValue ("NBM/MultiAnswer/On", on);
  if (m_nbmMaAct && m_nbmMaAct->isChecked () != on) {QSignalBlocker b {m_nbmMaAct}; m_nbmMaAct->setChecked (on);}
  m_nbmMaQueue.clear ();
  m_nbmMaTarget.clear ();
  m_nbmMaTries = 0;
  if (on) m_nbmMaQsos = 0;
  LOG_INFO ("MULTI ANSWER " << (on ? "acceso" : "spento") << ": slot " << m_nbmMa.maxSlots << ", SMSG " << m_nbmMa.smsg
            << ", sblocco " << m_nbmMa.unlock << ", prove " << m_nbmMa.tries);
  nbmMaRefresh ();
}

void MainWindow::nbmMaCollect (DecodedText const& d)
{
  auto const period = d.string ().left (6).trimmed ();
  if (period != m_nbmMaPeriod)
    {
      m_nbmMaPeriod = period;
      m_nbmMaToMe.clear ();
      m_nbmMaHeardTarget = false;
    }
  if (d.isLowConfidence ()) return;
  auto const w = d.message ().trimmed ().split (' ', Qt::SkipEmptyParts);
  if (w.size () < 2) return;
  auto const my = m_config.my_callsign ();
  auto const to = stripBrackets (w[0]);
  if (to != my && to != Radio::base_callsign (my)) return;
  auto const sender = stripBrackets (w[1]);
  if (sender.isEmpty () || sender == my) return;
  if (sender == m_hisCall || sender == m_nbmMaTarget) {m_nbmMaHeardTarget = true; return;}
  if (w.size () >= 3 && isSignoff (w[2])) return;   // chi chiude un QSO non va seguito ne' messo in coda
  m_nbmMaToMe.insert (sender, d.string ());
  if (!m_nbmMaOn) return;
  // in coda: chi mi chiama (locatore o rapporto), con le novita' e la distanza
  NbmMaEntry e;
  e.call = sender;
  e.line = d.string ();
  e.snr = d.snr ();
  e.hz = d.frequencyOffset ();
  e.ms = QDateTime::currentMSecsSinceEpoch ();
  auto const facts = classifyDecode (d, m_mode, m_currentBandPeriod, m_logBook, &m_config.lotw_users ());
  bool const workedBand = facts.workedOnBand && facts.workedOnBand->call;
  if (m_nbmMa.skipWorked && workedBand)
    {
      LOG_INFO ("MULTI ANSWER " << sender.toStdString () << " gia' lavorato sulla banda: non in coda");
      return;
    }
  {
    QString dc, dg;
    d.deCallAndGrid (dc, dg);
    e.km = nbm::gridDistanceKm (m_config.my_grid (), facts.grid.isEmpty () ? dg : facts.grid);
  }
  if (facts.worked && !facts.worked->entity) {e.tag = tr ("new DXCC"); e.score = 3000;}
  else if (facts.workedOnBand && !facts.workedOnBand->entity) {e.tag = tr ("new DXCC on the band"); e.score = 2500;}
  else if (facts.workedOnBand && !facts.workedOnBand->grid && !facts.grid.isEmpty ()) {e.tag = tr ("new grid"); e.score = 2000;}
  else if (workedBand) e.tag = tr ("worked");
  switch (m_nbmMa.order)
    {
    case 0: e.score += qBound (0, e.km, 20000) / 50; break;
    case 1: e.score = e.snr; break;
    default: e.score = 0; break;
    }
  for (auto& q : m_nbmMaQueue)
    if (q.call == e.call)
      {
        q.line = e.line; q.snr = e.snr; q.hz = e.hz; q.ms = e.ms;   // ripete la chiamata: resta al suo posto
        nbmMaRefresh ();
        return;
      }
  m_nbmMaQueue << e;
  LOG_INFO ("MULTI ANSWER in coda " << sender.toStdString () << " " << e.snr << " dB " << e.hz << " Hz "
            << e.km << " km " << e.tag.toStdString () << " (" << m_nbmMaQueue.size () << ")");
  nbmMaRefresh ();
}

void MainWindow::nbmMaTxStarted ()
{
  if (!m_hisCall.isEmpty () && m_ntx >= 1 && m_ntx <= 3)
    m_nbmMaRecent.insert (m_hisCall, QDateTime::currentMSecsSinceEpoch ());
}

void MainWindow::nbmMaQsoLogged ()
{
  if (!m_nbmMaOn) return;
  ++m_nbmMaQsos;
  auto const call = m_hisCall.isEmpty () ? m_nbmMaTarget : m_hisCall;
  for (int i = m_nbmMaQueue.size () - 1; i >= 0; --i)
    if (m_nbmMaQueue[i].call == call) m_nbmMaQueue.removeAt (i);
  m_nbmMaTarget.clear ();
  m_nbmMaTries = 0;
  // l'RR73 (o il 73) resta in aria per tutto il periodo, poi si risponde al prossimo della coda
  m_nbmMaHoldUntil = QDateTime::currentMSecsSinceEpoch () + qint64 ((m_TRperiod > 0 ? m_TRperiod : 15.0) * 1000.0) + 500;
  LOG_INFO ("MULTI ANSWER QSO " << m_nbmMaQsos << " con " << call.toStdString () << ", in coda " << m_nbmMaQueue.size ());
  nbmMaRefresh ();
}

bool MainWindow::nbmMaComplete ()
{
  if (m_mode != "FT8" && m_mode != "FT4") return false;
  auto const now = QDateTime::currentMSecsSinceEpoch ();
  qint64 const period = qint64 ((m_TRperiod > 0 ? m_TRperiod : 15.0) * 1000.0);
  for (auto it = m_nbmMaRecent.begin (); it != m_nbmMaRecent.end ();)
    it = now - it.value () > 8 * period ? m_nbmMaRecent.erase (it) : std::next (it);
  for (int i = m_nbmMaQueue.size () - 1; i >= 0; --i)
    if (now - m_nbmMaQueue[i].ms > 16 * period) m_nbmMaQueue.removeAt (i);   // non chiama da 4 minuti (FT8)

  // W2 (come JTDX): stavo chiamando qualcuno che non risponde, ma risponde una stazione che avevo chiamato
  // poco prima: l'auto-sequenza segue chi ha risposto
  if (m_nbmMa.followAnswer && m_auto && !m_hisCall.isEmpty () && !m_nbmMaHeardTarget
      && (m_QSOProgress == REPLYING || m_QSOProgress == REPORT))
    {
      QString best;
      qint64 bestMs = 0;
      for (auto it = m_nbmMaToMe.cbegin (); it != m_nbmMaToMe.cend (); ++it)
        {
          auto const r = m_nbmMaRecent.constFind (it.key ());
          if (r != m_nbmMaRecent.cend () && it.key () != m_hisCall && r.value () > bestMs) {best = it.key (); bestMs = r.value ();}
        }
      if (!best.isEmpty ())
        {
          LOG_INFO ("W2 auto-sequenza: " << m_hisCall.toStdString () << " non risponde, risponde " << best.toStdString ()
                    << " che avevo chiamato prima: lo seguo");
          if (m_nbmMaOn) {m_nbmMaTarget = best; m_nbmMaTries = 0;}
          QScopedValueRollback<bool> selectionContext {m_bDoubleClicked, true};
          processSyntheticMessage (DecodedText {m_nbmMaToMe.value (best)}, DecodedMessageReaction::SelectionOrigin::AutomaticSelection);
          nbmMaRefresh ();
          return true;
        }
    }

  if (!m_nbmMaOn) return false;
  if (now < m_nbmMaHoldUntil || (m_transmitting && (m_ntx == 4 || m_ntx == 5)))
    {
      LOG_INFO ("MULTI ANSWER attendo la fine dell'RR73/73");
      return true;
    }
  // QSO in corso con il bersaglio: prove senza risposta
  if (!m_nbmMaTarget.isEmpty () && m_hisCall == m_nbmMaTarget && m_QSOProgress != CALLING && m_QSOProgress != SIGNOFF)
    {
      if (m_nbmMaHeardTarget) {m_nbmMaTries = 0; return true;}
      if (m_nbmMaTriedPeriod == m_nbmMaPeriod) return true;   // una prova per periodo (il decoder FT8 finisce a piu' passate)
      m_nbmMaTriedPeriod = m_nbmMaPeriod;
      if (++m_nbmMaTries < m_nbmMa.tries) {nbmMaRefresh (); return true;}
      LOG_INFO ("MULTI ANSWER " << m_nbmMaTarget.toStdString () << " non risponde dopo " << m_nbmMaTries << " prove: lo lascio");
      m_nbmMaTarget.clear ();
      m_nbmMaTries = 0;
    }
  else if (!m_hisCall.isEmpty () && m_hisCall != m_nbmMaTarget && m_QSOProgress != CALLING && m_QSOProgress != SIGNOFF)
    return false;   // QSO scelto dall'operatore: non si interviene
  // il prossimo della coda
  int best = -1;
  for (int i = 0; i < m_nbmMaQueue.size (); ++i)
    {
      if (m_nbmMaQueue[i].call == m_hisCall && !m_nbmMaTarget.isEmpty ()) continue;
      if (best < 0 || m_nbmMaQueue[i].score > m_nbmMaQueue[best].score
          || (m_nbmMaQueue[i].score == m_nbmMaQueue[best].score && m_nbmMaQueue[i].ms < m_nbmMaQueue[best].ms))
        best = i;
    }
  if (best >= 0)
    {
      auto const e = m_nbmMaQueue.takeAt (best);
      m_nbmMaTarget = e.call;
      m_nbmMaTries = 0;
      LOG_INFO ("MULTI ANSWER rispondo a " << e.call.toStdString () << " (" << e.snr << " dB, " << e.km << " km"
                << (e.tag.isEmpty () ? std::string {} : ", " + e.tag.toStdString ()) << "), in coda " << m_nbmMaQueue.size ());
      {
        QScopedValueRollback<bool> selectionContext {m_bDoubleClicked, true};
        processSyntheticMessage (DecodedText {e.line}, DecodedMessageReaction::SelectionOrigin::AutomaticSelection);
      }
      if (!m_auto) auto_tx_mode (true);
      nbmMaRefresh ();
      return true;
    }
  // coda vuota dopo un QSO: si torna al CQ
  if (m_nbmMaTarget.isEmpty () && m_ntx != 6 && (m_QSOProgress == CALLING || m_QSOProgress == SIGNOFF || m_QSOProgress == ROGERS))
    {
      ui->dxCallEntry->clear ();
      ui->dxGridEntry->clear ();
      genStdMsgs (m_rpt);
      selectTx6Message ();
      LOG_INFO ("MULTI ANSWER coda vuota: torno al CQ");
    }
  nbmMaRefresh ();
  return false;
}

void MainWindow::nbmMaRefresh ()
{
  if (m_nbmMaList)
    {
      QStringList rows;
      if (!m_nbmMaTarget.isEmpty ())
        rows << tr ("▶ %1  slot 1 · try %2/%3").arg (m_nbmMaTarget).arg (m_nbmMaTries + 1).arg (m_nbmMa.tries);
      int n = 0;
      for (auto const& e : m_nbmMaQueue)
        rows << QStringLiteral ("%1 %2 %3 %4 %5 %6").arg (++n, 2).arg (e.call, -10).arg (e.snr, 3).arg (e.hz, 4)
                  .arg (e.km >= 0 ? QString::number (e.km) + " km" : QString {}, 8).arg (e.tag);
      QStringList now;
      for (int i = 0; i < m_nbmMaList->count (); ++i) now << m_nbmMaList->item (i)->text ();
      if (now != rows) {m_nbmMaList->clear (); m_nbmMaList->addItems (rows);}
      m_nbmMaList->setVisible (m_nbmMaOn);
    }
  if (m_nbmMaStatus)
    {
      m_nbmMaStatus->setVisible (m_nbmMaOn);
      m_nbmMaStatus->setText (tr ("<b style='color:#1F6FD1'>Multi Answer active</b> · in queue <b>%1</b> · QSOs in this session %2 · slots %3 (one at a time)")
                              .arg (m_nbmMaQueue.size ()).arg (m_nbmMaQsos).arg (m_nbmMa.maxSlots));
    }
}
