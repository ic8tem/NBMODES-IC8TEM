// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 6): chiamata automatica dei Ricercati quando fanno CQ, come l'autocall di JTDX.
// La decisione e' in widgets/NbmWantedCall.hpp (provata da test_nbm_wanted_call); qui solo la raccolta
// dei CQ del periodo (readFromStdout, accanto alla Caccia) e l'azione a fine decodifica (accanto a
// nbmHuntComplete). Non accende mai la TX: agisce solo con Abilita TX gia' acceso. Ogni scelta lascia una
// riga «RICERCATI auto» nel registro (al massimo una ogni 5 minuti per motivo).
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "Decoder/decodedtext.h"
#include "DecodeClassification.hpp"
#include "DecodedMessageReaction.hpp"
#include "logbook/AD1CCty.hpp"
#include "logbook/NbmLists.hpp"
#include "widgets/NbmWantedCall.hpp"

#include <QDateTime>
#include <QHash>
#include <QScopedValueRollback>
#include <QSettings>

void MainWindow::nbmWantedCollect (DecodedText const& d)
{
  if (nbm::wantedList ().entries.isEmpty () || !m_settings->value ("NBM/WantedAutoCall", false).toBool ()) return;
  auto const period = d.string ().left (6).trimmed ();
  if (period != m_nbmWanted.period)
    {
      m_nbmWanted.period = period;
      m_nbmWantedCands.clear ();
      m_nbmWanted.targetBusy = false;
    }
  auto const msg = d.message ().trimmed ();
  if (nbm::wantedTargetBusy (msg, m_nbmWanted.target, m_config.my_callsign ())) m_nbmWanted.targetBusy = true;
  if (msg.startsWith (QStringLiteral ("CQ ")) && !d.isLowConfidence ()) m_nbmWantedCands.push_back (d);
}

void MainWindow::nbmWantedComplete ()
{
  auto & st = m_nbmWanted;
  bool const enabled = m_settings->value ("NBM/WantedAutoCall", false).toBool ();
  if (st.target.isEmpty () && (!enabled || nbm::wantedList ().entries.isEmpty () || !m_auto)) return;
  auto const now = QDateTime::currentMSecsSinceEpoch ();
  static QHash<QString, qint64> logLast;
  auto const logDue = [now] (QString const& key) {
      auto it = logLast.find (key);
      if (it != logLast.end () && now - it.value () < 5 * 60000) return false;
      logLast.insert (key, now);
      return true;
  };

  nbm::WantedCallContext ctx;
  ctx.enabled = enabled;
  ctx.modeOk = m_mode == "FT8" || m_mode == "FT4";
  ctx.txEnabled = m_auto && !m_tx_watchdog;
  ctx.huntOn = m_nbmHuntOn;
  ctx.maOn = m_nbmMaOn;
  ctx.qsoInProgress = m_QSOProgress != CALLING && m_QSOProgress != REPLYING;
  ctx.sendingFinal = m_transmitting && (m_ntx == 4 || m_ntx == 5);
  ctx.callingCq = m_ntx == 6;
  ctx.finalPass = m_nbmDecodeFinalPass;
  ctx.hisCall = m_hisCall;
  ctx.myCall = m_config.my_callsign ();
  ctx.now = now;
  if (m_logBook.countries ())
    ctx.myContinent = AD1CCty::continent (m_logBook.countries ()->lookup (ctx.myCall).continent);
  // come la Caccia: le chiamate a vuoto finiscono un periodo prima del watchdog
  double const trp = m_TRperiod > 0 ? m_TRperiod : 15.0;
  if (m_config.watchdog () > 0)
    ctx.maxTries = qMax (1, qMin (ctx.maxTries, int (m_config.watchdog () * 60.0 / (2.0 * trp)) - 1));

  // una chiamata per periodo (le passate anticipate e la finale cadono nello stesso periodo)
  if (!st.target.isEmpty () && m_hisCall == st.target && !ctx.qsoInProgress)
    {
      qint64 const periodMs = qint64 (trp * 1000.0);
      qint64 const tryPeriod = (now + periodMs / 2) / periodMs;
      if (tryPeriod != st.tryPeriod) {st.tryPeriod = tryPeriod; ++st.tries;}
    }

  QVector<nbm::WantedCq> cqs;
  for (auto const& d : m_nbmWantedCands)
    {
      auto const facts = classifyDecode (d, m_mode, m_currentBandPeriod, m_logBook, &m_config.lotw_users ());
      nbm::WantedCq c;
      c.call = facts.sender;
      c.grid = facts.grid;
      if (facts.entity)
        {
          c.entity = facts.entity->dxcc.name;
          c.continent = AD1CCty::continent (facts.entity->continent);
        }
      c.modifier = nbm::wantedCqModifier (d.message (), c.call);
      c.workedOnBand = facts.workedOnBand && facts.workedOnBand->call;
      c.lowConfidence = d.isLowConfidence ();
      c.snr = d.snr ();
      cqs << c;
    }

  auto const dec = nbm::decideWantedCall (ctx, st, cqs, nbm::wantedList ());
  switch (dec.action)
    {
    case nbm::WantedAction::None:
      if (!dec.reason.isEmpty () && !cqs.isEmpty () && logDue (QStringLiteral ("none|") + dec.reason))
        LOG_INFO ("RICERCATI auto: non chiamo (" << dec.reason.toStdString () << ")");
      return;
    case nbm::WantedAction::Keep:
      if (!ctx.qsoInProgress) st.targetBusy = false;
      else st.tries = 0;
      return;
    case nbm::WantedAction::Forget:
      LOG_INFO ("RICERCATI auto: dimentico " << st.target.toStdString () << " (" << dec.reason.toStdString () << ")");
      if (dec.drop) st.dropped.insert (st.target, now);
      st.target.clear ();
      st.tries = 0;
      st.targetBusy = false;
      return;
    case nbm::WantedAction::GiveUp:
      {
        LOG_INFO ("RICERCATI auto: lascio " << st.target.toStdString () << " (" << dec.reason.toStdString ()
                  << "), non lo richiamo per 10 minuti");
        st.dropped.insert (st.target, now);
        st.target.clear ();
        st.tries = 0;
        st.targetBusy = false;
        ui->dxCallEntry->clear ();
        ui->dxGridEntry->clear ();
        genStdMsgs (m_rpt);
        selectTx6Message ();
        // prima si faceva CQ: si torna al CQ con la TX accesa; altrimenti la TX si spegne (non si inventa un CQ)
        if (!st.wasCq && m_auto) auto_tx_mode (false);
        statusBar ()->showMessage (st.wasCq ? tr ("Wanted auto-call: no answer, back to CQ")
                                            : tr ("Wanted auto-call: no answer, Tx off"), 5000);
        return;
      }
    case nbm::WantedAction::Call:
      break;
    }
  if (dec.index < 0 || dec.index >= int (m_nbmWantedCands.size ())) return;
  auto const chosen = m_nbmWantedCands[dec.index];   // copia: processSyntheticMessage puo' toccare l'elenco
  st.wasCq = ctx.callingCq;
  st.target = cqs[dec.index].call;
  st.tries = 0;
  st.targetBusy = false;
  {
    qint64 const periodMs = qint64 (trp * 1000.0);
    st.tryPeriod = (now + periodMs / 2) / periodMs;   // il periodo della scelta non e' una chiamata
  }
  LOG_INFO ("RICERCATI auto: chiamo " << st.target.toStdString () << " (" << dec.reason.toStdString ()
            << ", " << chosen.message ().trimmed ().toStdString () << ")");
  {
    QScopedValueRollback<bool> selectionContext {m_bDoubleClicked, true};
    processSyntheticMessage (chosen, DecodedMessageReaction::SelectionOrigin::AutomaticSelection);
  }
  // la TX resta com'era: se nel frattempo si e' spenta non la si riaccende
  if (m_hisCall != st.target)
    {
      LOG_INFO ("RICERCATI auto: la chiamata a " << st.target.toStdString () << " non e' partita, lascio perdere");
      st.target.clear ();
      return;
    }
  statusBar ()->showMessage (tr ("Wanted auto-call: calling %1").arg (st.target), 5000);
}
