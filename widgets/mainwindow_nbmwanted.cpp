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

#include <QApplication>
#include <QCheckBox>
#include <QDateTime>
#include <QDialog>
#include <QHash>
#include <QScopedValueRollback>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>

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
  if (msg.startsWith (QStringLiteral ("CQ ")) && !d.isLowConfidence () && !nbmGridDoubtHolds (d)) m_nbmWantedCands.push_back (d);   // voce 840
}

// IC8TEM-Claude (28/12, voce 794, IK4ICZ: «ancora meglio farli slittare nella finestra RX»): la riga resta in Attivita' di
// banda e si copia in Frequenza RX. Solo a video: niente suoni (gia' dati a sinistra), DX, frequenze, sequenza, log o UDP.
// 'shown' e' la riga da scrivere, 'logic' quella che il programma interpreta (senza i segni in piu')
void MainWindow::nbmWantedToRight (nbm::WantedCopy c, DecodedText const& shown, DecodedText const& logic
                                   , DecodeClassification const * classification)
{
  c.rightClosed = nbmRightClosed ();
  c.fox = m_specOp == SpecOp::FOX;
  DecodeClassification own;
  bool const copy = nbm::wantedCopyRight (c, [&] {
      if (nbm::wantedList ().entries.isEmpty ()) return false;
      if (!classification)
        {
          own = classifyDecode (logic, m_mode, nominalRxBand (), m_logBook, &m_config.lotw_users ());
          classification = &own;
        }
      auto const& h = classification->highlights;
      return std::find (h.begin (), h.end (), DecodeHighlightingModel::Highlight::Wanted) != h.end ();
    });
  if (!copy) return;
  nbmRightBandSeparator (false);
  ui->decodedTextBrowser2->displayDecodedText (shown, m_config.my_callsign (), m_mode, m_config.DXCC (), m_logBook, nominalRxBand (),
                                               m_config.ppfx (), false, false, 0.0, false, -99, "", true, classification);
  bool wantedSound {false}, dxSound {false};   // buttati: gli avvisi li da' la riga di sinistra
  applyHighlighting (logic, ui->decodedTextBrowser2, false, wantedSound, dxSound, classification);
}

void MainWindow::nbmWantedComplete ()
{
  if (nbm::rxhop::txBlocked (m_nbmRxHopOn)) return;   // voce 202: solo ascolto
  if (m_config.rig_listen_only ()) return;            // voce 485: radio di un altro NBMODES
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
      if (tryPeriod != st.tryPeriod)
        {
          st.tryPeriod = tryPeriod;
          // IC8TEM-Claude (11/12, revisione 1.9.0): un periodo di TX in pausa per la voce 251 (il ricercato lavorava
          // un'altra stazione) non e' un tentativo: conta solo la TX partita davvero
          if (nbmTxHeldByDxBusy (now))
            LOG_INFO ("RICERCATI auto: " << st.target.toStdString () << " lavora un'altra stazione, TX in pausa: il periodo non conta come tentativo (voce 251)");
          else
            ++st.tries;
        }
    }

  // IC8TEM-Claude (9/12, voce 89): i CQ del periodo si classificano (cty, log, WPX, LotW) solo se servono al passo 3:
  // prima si classificavano tutti a ogni passata del decoder anche con un bersaglio in corso, TX spenta o QSO
  nbm::WantedDecision dec;
  QVector<nbm::WantedCq> cqs;
  bool const decided = nbm::decideWantedWithoutCqs (ctx, st, nbm::wantedList (), dec);
  if (!decided)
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

  if (!decided) dec = nbm::decideWantedCall (ctx, st, cqs, nbm::wantedList ());
  switch (dec.action)
    {
    case nbm::WantedAction::None:
      // m_nbmWantedCands ha la stessa dimensione che avrebbe avuto cqs (un CQ classificato per candidato)
      if (!dec.reason.isEmpty () && !m_nbmWantedCands.empty () && logDue (QStringLiteral ("none|") + dec.reason))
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
        nbmTxSwitchAutoCq (st.wasCq);   // voce 555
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

// IC8TEM-Claude (9/12, voce 6): prova a vista senza schermo, sul modello di NBM_LOGWIN_TIP (voce 56).
// Solo con --test-mode e NBM_TEST_GUI=1; NBM_WANTED_TEST=<prefisso> (NBM_WANTED_CALL=<nominativo>, predefinito
// K1ABC). Mette il nominativo nei Ricercati solo in memoria, apre la finestra Ricercati con la casella accesa
// (foto <prefisso>-finestra.png, poi Annulla: niente salvato), finge un CQ del Ricercato con Abilita TX acceso e
// fotografa la finestra principale con la chiamata (<prefisso>-chiamata.png); poi Abilita TX si spegne e
// NBM/WantedAutoCall torna com'era.
void MainWindow::nbmWantedGuiTest ()
{
  if (!QStandardPaths::isTestModeEnabled () || !qEnvironmentVariableIsSet ("NBM_TEST_GUI")
      || !qEnvironmentVariableIsSet ("NBM_WANTED_TEST")) return;
  auto const prefix = qEnvironmentVariable ("NBM_WANTED_TEST");
  auto const call = qEnvironmentVariable ("NBM_WANTED_CALL", QStringLiteral ("K1ABC")).toUpper ();
  QTimer::singleShot (4000, this, [this, prefix, call] {
      if (!nbm::wantedList ().entries.contains (call)) nbm::wantedList ().entries << call;   // solo in memoria
      bool const wasOn = m_settings->value ("NBM/WantedAutoCall", false).toBool ();
      QAction * open = nullptr;
      for (auto * a : findChildren<QAction *> ())
        if (a->text () == tr ("Wanted (W&P) and DXpedition lists…")) open = a;
      LOG_INFO ("Prova RICERCATI: finestra " << (open ? "trovata" : "NON trovata") << ", nominativo " << call.toStdString ());
      // la finestra e' modale (exec): la foto la scatta un timer che parte prima
      QTimer::singleShot (1500, this, [prefix] {
          auto * dlg = QApplication::activeModalWidget ();
          if (!dlg) {LOG_INFO ("Prova RICERCATI: finestra Ricercati non aperta"); return;}
          if (auto * cb = dlg->findChild<QCheckBox *> (QStringLiteral ("nbmWantedAutoCall"))) cb->setChecked (true);
          bool const ok = dlg->grab ().save (prefix + QStringLiteral ("-finestra.png"));
          LOG_INFO ("Prova RICERCATI: foto finestra " << (ok ? "salvata" : "NON salvata"));
          if (auto * d = qobject_cast<QDialog *> (dlg)) d->reject ();   // Annulla: niente salvato
        });
      if (open) open->trigger ();
      // la casella accesa per la prova (rimessa com'era alla fine)
      m_settings->setValue ("NBM/WantedAutoCall", true);
      QTimer::singleShot (1000, this, [this, prefix, call, wasOn] {
          if (m_mode != "FT8") ui->actionFT8->trigger ();
          ui->dxCallEntry->clear ();
          ui->dxGridEntry->clear ();
          genStdMsgs (m_rpt);
          selectTx6Message ();
          if (!m_auto) auto_tx_mode (true);   // --test-mode: nessuna radio ne' scheda audio
          DecodedText const cq {QStringLiteral ("120000 -08  0.2 1500 ~  CQ ") + call + QStringLiteral (" FN42")};
          nbmWantedCollect (cq);
          nbmWantedComplete ();
          LOG_INFO ("Prova RICERCATI: dopo il CQ finto, DX " << m_hisCall.toStdString () << ", Tx" << m_ntx);
          QTimer::singleShot (1200, this, [this, prefix, wasOn] {
              bool const ok = grab ().save (prefix + QStringLiteral ("-chiamata.png"));
              LOG_INFO ("Prova RICERCATI: foto chiamata " << (ok ? "salvata" : "NON salvata"));
              if (m_auto) auto_tx_mode (false);
              m_settings->setValue ("NBM/WantedAutoCall", wasOn);
            });
        });
    });
}
