// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM - voce 0 (IC8TEM 6/12 «in testa», 8/12 «Cambiare la TX in aria»): quando la fase tardiva trova la
// risposta del DX mentre la mia TX e' gia' in aria, il messaggio in corso cambia subito invece di ripetere il vecchio
// per un periodo intero, ma solo finche' chi ascolta lo decodifica ancora. Decisioni pure in widgets/NbmTxSwitch.hpp,
// misure in docs/TX-IN-ARIA-MISURE.md.
//
// Regole di IC8TEM (8/12 sera):
//  - fase tardiva e Multi Answer (cambi automatici): «Finche' si decodifica»; dal 22/12 (voce 555, «togliere la regola
//    dei 4,4sec») senza il tetto di 4,4/2,1 s; mai con un SMSG per quella stazione;
//  - scelta dell'operatore (voce 555, «mi serve cambio in corsa»): in aria subito, a qualunque secondo (nbmTxSwitchInAir);
//  - registrazione del QSO «A fine periodo di TX»; se il messaggio si interrompe decide la conferma del corrispondente
//    (regola del 22/12, come la voce 225: nbm::txswitch::OwedLogs);
//  - CQ -> risposta dalla coda vuota (1.3.31): «stessa regola» (nbmMaServeInPeriod, crossLimitS).
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QDateTime>
#include <QScopedValueRollback>
#include <QStatusBar>

#include <cstring>

#include "Logger.hpp"
#include "models/Bands.hpp"
#include "DecodedMessageReaction.hpp"
#include "Radio.hpp"
#include "logbook/NbmMaLogFile.hpp"   // IC8TEM-Claude (22/12, voce 586): regola file/finestra dei QSO MA rimandati
#include "widgets/NbmClockFix.hpp"
#include "widgets/NbmLogGuard.hpp"
#include "widgets/NbmMaLogic.hpp"
#include "widgets/NbmTxSwitch.hpp"
#include "widgets/logqso.h"   // voce 585

extern qint32 g_iptt;   // widgets/mainwindow.cpp: PTT acceso

extern "C" {
  void genft8_(char* msg, int* i3, int* n3, char* msgsent, char ft8msgbits[],
               int itone[], fortran_charlen_t, fortran_charlen_t);
  void genft4_(char* msg, int* ichk, char* msgsent, char ft4msgbits[], int itone[],
               fortran_charlen_t, fortran_charlen_t);
}

namespace
{
  QString bare (QString s) {return s.remove ('<').remove ('>').simplified ();}
}

int MainWindow::nbmTxTones (QString const& text, int * tones) const
{
  if (text.trimmed ().isEmpty ()) return 0;
  char msg[38], sent[38], bits[77];
  auto const txt = text.leftJustified (37, ' ', true).toLatin1 ();
  std::memcpy (msg, txt.constData (), 37);
  msg[37] = 0;
  std::memset (sent, ' ', sizeof sent);
  sent[37] = 0;
  if (m_mode == "FT8")
    {
      int i3 = 0, n3 = 0;
      genft8_ (msg, &i3, &n3, sent, bits, tones, (fortran_charlen_t)37, (fortran_charlen_t)37);
      if (i3 < 0 || QString::fromLatin1 (sent, 37).startsWith (QLatin1String ("***"))) return 0;
      return 79;
    }
  if (m_mode == "FT4")
    {
      int ichk = 0;
      genft4_ (msg, &ichk, sent, bits, tones, (fortran_charlen_t)37, (fortran_charlen_t)37);
      if (QString::fromLatin1 (sent, 37).startsWith (QLatin1String ("***"))) return 0;
      return 103;
    }
  return 0;
}

double MainWindow::nbmTxSwitchNowS () const
{
  qint64 const per = qint64 (m_TRperiod * 1000.0 + 0.5);
  if (per <= 0) return 1e9;
  qint64 const ms = nbm::clockfix::nowMs () % 86400000;   // come guiUpdate e Modulator (orologio corretto)
  return (ms % per) / 1000.0 + nbm::txswitch::latencyS ();
}

// Voce 555: dal 22/12 passa di qui ogni cambio dell'auto-sequenza a TX in corso, non solo quelli della fase tardiva: sui PC
// lenti la decodifica normale finisce a TX gia' partita e cambiava il messaggio a qualunque secondo.
// QSO singolo e MA seriale: la riga tardiva del DX e' passata da auto_sequence, che a TX in corso chiede il ricalcolo
// dell'onda (m_restart, come fa WSJT-X quando si clicca un altro messaggio). Qui si decide se il cambio va davvero in
// aria adesso; altrimenti m_restart si toglie: il vecchio finisce intero e il messaggio nuovo (gia' scelto) parte al
// prossimo periodo di TX. before = messaggio in aria prima della riga tardiva.
void MainWindow::nbmTxSwitchLate (QString const& before)
{
  if (!m_restart || !m_transmitting || m_tune || (m_mode != "FT8" && m_mode != "FT4") || SpecOp::FOX == m_specOp
      || SpecOp::HOUND == m_specOp)
    return;
  // MA a slot simultanei con la sua onda in aria: l'onda si rifa' dai messaggi degli slot (nbmTxSwitchMaSlot)
  if (m_mode == "FT8" && nbmMaSlotsEffective () > 1 && !m_nbmMaWaveMsgs.isEmpty ())
    {
      m_restart = false;   // voce 555: quando e' ora la chiede nbmMaMultiStep, non l'auto-sequenza del campo DX
      return;
    }
  QString txText;
  if (m_ntx == 1) txText = ui->tx1->text ();
  if (m_ntx == 2) txText = ui->tx2->text ();
  if (m_ntx == 3) txText = ui->tx3->text ();
  if (m_ntx == 4) txText = ui->tx4->text ();
  if (m_ntx == 5) txText = ui->tx5->currentText ();
  if (m_ntx == 6) txText = ui->tx6->text ();
  auto const next = expandTxMacros (txText).simplified ();
  auto const old = before.simplified ();
  // voce 555: in aria c'e' l'RR73/73 di un QSO che aspetta la fine della TX per il registro: nessuna scelta automatica lo
  // toglie per un'altra stazione o per il CQ (dopo un RR73 la TX automatica e' spenta e il programma sembra libero)
  if (m_nbmTxSwitchPending.active ()
      && Radio::base_callsign (bare (next).section (' ', 0, 0)) != Radio::base_callsign (m_nbmTxSwitchPending.call))
    {
      m_restart = false;
      LOG_INFO ("CAMBIO TX IN ARIA: «" << next.toStdString () << "» aspetta, sta finendo il messaggio che chiude il QSO con "
                << m_nbmTxSwitchPending.call.toStdString ());
      return;
    }
  int a[103] {}, b[103] {};
  if (!nbmTxTones (old, a) || !nbmTxTones (next, b))
    {
      LOG_INFO ("CAMBIO TX IN ARIA: «" << old.toStdString () << "» -> «" << next.toStdString ()
                << "» non codificabile, resta il comportamento di WSJT-X (onda rifatta subito)");
      return;
    }
  bool const smsg = old.contains (';') || next.contains (';');
  double const t = nbmTxSwitchNowS ();
  auto const d = nbm::txswitch::decide (m_mode, a, b, t, nbm::txswitch::Who::Automatic, smsg);
  LOG_INFO ("CAMBIO TX IN ARIA" << (m_nbmMaOn ? " (Multi Answer)" : "") << ": «" << old.toStdString () << "» -> «"
            << next.toStdString () << "» a " << QString::number (t, 'f', 2).toStdString () << " s (buffer audio compreso), "
            << "primo simbolo diverso " << d.diff << ", simboli dati sbagliati " << d.wrong << ", limite "
            << QString::number (d.limitS, 'f', 2).toStdString () << " s: " << nbm::txswitch::kindName (d.kind));
  switch (d.kind)
    {
    case nbm::txswitch::Kind::Same:
      m_restart = false;   // in aria c'e' gia' lo stesso messaggio
      break;
    case nbm::txswitch::Kind::TooLate:
      m_restart = false;
      nbmTxSwitchOweConfirmed ();   // voce 587: il 73 aspetta il prossimo periodo, il QSO confermato non si perde
      nbmRefuse (tr ("Tx message not changed: %1 s into the period the new message would no longer decode; it goes out in the next Tx period")
                                 .arg (t, 0, 'f', 1), 8000);
      break;
    default:
      m_nbmTxSwitchInAir = true;   // guiUpdate: un RR73/73 cosi' si registra a fine periodo di TX
      break;
    }
}

// MA a slot simultanei: la fase tardiva ha appena fatto passare lo slot di call all'RR73 (nbm::ma::lateLine ->
// Rr73Next). Se l'onda in aria e' proprio quella degli slot del periodo, il suo messaggio diventa subito l'RR73: gli
// altri slot restano identici (stesse onde sommate). Solo finche' chi ascolta lo decodifica ancora (voce 555: senza il
// tetto di 4,4 s), mai con un messaggio composto SMSG per quella stazione (IC8TEM 8/12). Altrimenti tutto come prima:
// RR73 al prossimo periodo.
void MainWindow::nbmTxSwitchMaSlot (QString const& call)
{
  if (!m_transmitting || m_tune || m_mode != "FT8" || nbmMaSlotsEffective () <= 1 || m_nbmMaWaveMsgs.isEmpty ()
      || m_nbmMaTxMsgs != m_nbmMaWaveMsgs || SpecOp::FOX == m_specOp)
    return;
  int s = -1;
  for (int i = 0; i < m_nbmMaSlots.size (); ++i)
    if (m_nbmMaSlots[i].call == call) s = i;
  if (s < 0 || m_nbmMaSlots[s].state != 1) return;
  auto const base = Radio::base_callsign (call);
  int m = -1;
  bool smsg = false;
  for (int i = 0; i < m_nbmMaTxMsgs.size (); ++i)
    for (auto const& w : bare (m_nbmMaTxMsgs[i].first).remove (';').split (' ', Qt::SkipEmptyParts))
      if (Radio::base_callsign (w) == base)
        {
          if (m < 0) m = i;
          if (m_nbmMaTxMsgs[i].first.contains (';')) smsg = true;
        }
  if (m < 0) return;   // non e' nell'onda di questo periodo
  auto& sl = m_nbmMaSlots[s];
  auto const old = m_nbmMaTxMsgs[m].first;
  auto const next = nbm::ma::calls77 (sl.call, m_config.my_callsign (), true) + QStringLiteral (" RR73");
  int a[103] {}, b[103] {};
  if (!nbmTxTones (old, a) || !nbmTxTones (next, b)) return;
  double const t = nbmTxSwitchNowS ();
  auto const d = nbm::txswitch::decide (m_mode, a, b, t, nbm::txswitch::Who::Automatic, smsg);
  bool const now = d.kind == nbm::txswitch::Kind::Exact || d.kind == nbm::txswitch::Kind::Mixed;
  LOG_INFO ("CAMBIO TX IN ARIA (Multi Answer, slot " << (s + 1) << "): «" << old.toStdString () << "» -> «"
            << next.toStdString () << "» a " << QString::number (t, 'f', 2).toStdString () << " s, primo simbolo diverso "
            << d.diff << (smsg ? ", SMSG per questa stazione" : "") << ": "
            << (now ? "cambiato subito" : "RR73 al prossimo periodo"));
  if (!now) return;
  m_nbmMaTxMsgs[m].first = next;
  sl.state = 2;                  // come composeTx: RR73 deciso (e in aria) per il periodo della MA
  sl.rr73At = m_nbmMaPeriod;
  if (!sl.logged)
    {
      m_nbmTxSwitchMaLogs << sl;   // si registra a fine periodo di TX (un Halt lo annulla)
      nbmTxSwitchMaCapture (sl);
      m_nbmTxSwitchPeriodMs = nbmPeriodStartMs (nbm::clockfix::nowMs (), m_TRperiod);
      sl.logged = true;
    }
  m_nbmTxSwitchInAir = true;
  m_restart = true;
  nbmMaRefresh ();
}

// Voce 555 (IC8TEM 22/12: «iu1dof segnala che non è reattivo il programma nel cambio di call da chiamare in ft8: in
// effetti accade anche a me. mi serve cambio in corsa»). guiUpdate ha appena rifatto l'onda con la TX gia' in aria e il
// messaggio e' diverso: il cambio e' gia' in aria (il Modulator continua dal campione in corso con l'onda nuova). Qui
// si dice SUBITO all'operatore che e' avvenuto, si scrive nel registro verboso e si annulla la registrazione che
// aspettava la fine di un RR73/73 ormai sostituito. Ritorna quanto e' decodificabile il messaggio nuovo.
nbm::txswitch::Kind MainWindow::nbmTxSwitchInAir (QString const& previous, int const * oldTones, int const * newTones)
{
  auto const next = m_currentMessage.simplified ();
  auto const old = previous.simplified ();
  double const t = nbmTxSwitchNowS ();
  auto d = nbm::txswitch::decide (m_mode, oldTones, newTones, t, nbm::txswitch::Who::Operator);
  if (d.kind == nbm::txswitch::Kind::Same) return d.kind;
  if (m_nbmTxStartedLate || m_nbmTxStartedCut) d.kind = nbm::txswitch::Kind::Late;   // TX partita tardi (clic, casella FT4): l'inizio manca comunque
  if (!m_nbmTxSwitchInAir)   // i cambi della fase tardiva hanno gia' la loro riga (nbmTxSwitchLate)
    LOG_INFO ("CAMBIO TX IN CORSA: «" << old.toStdString () << "» -> «" << next.toStdString () << "» a "
              << QString::number (t, 'f', 2).toStdString () << " s (buffer audio compreso), primo simbolo diverso " << d.diff
              << ", simboli dati sbagliati " << d.wrong << ", si decodifica fino a "
              << QString::number (d.limitS, 'f', 2).toStdString () << " s: " << nbm::txswitch::kindName (d.kind));
  if (m_nbmTxSwitchPending.active ())
    {
      // stesso DX (RR73 -> 73, o un altro messaggio): il QSO non e' ancora registrato, il prossimo RR73/73 vale come
      // primo; e se quello di adesso e' troppo tardi la TX, spenta dall'RR73 di prima, si riaccende per ripeterlo intero
      if (m_nbmTxSwitchPending.call == m_hisCall)
        {
          m_nbmTxSwitchSignoffCut = true;
          auto const nw = bare (next).split (' ', Qt::SkipEmptyParts);
          bool const signoff = nw.size () >= 3 && (nw[2] == QLatin1String ("RR73") || nw[2] == QLatin1String ("RRR") || nw[2] == QLatin1String ("73"));
          if (signoff && d.kind == nbm::txswitch::Kind::Late && !m_auto) auto_tx_mode (true);
        }
      nbmTxSwitchCancelHeld ();
    }
  else
    {
      auto const w = bare (old).split (' ', Qt::SkipEmptyParts);
      // RR73 partito a inizio periodo: per la decisione di IC8TEM del 9/12 (voce 5) il QSO e' gia' nel registro
      if (w.size () >= 3 && (w[2] == QLatin1String ("RR73") || w[2] == QLatin1String ("73") || w[2] == QLatin1String ("RRR"))
          && w[0] != bare (next).section (' ', 0, 0))
        LOG_INFO ("CAMBIO TX IN CORSA: «" << w[2].toStdString () << "» a " << w[0].toStdString ()
                  << " interrotto; era partito a inizio periodo, se registrato il QSO resta nel registro");
    }
  if (!m_bTxTime)   // la stazione scelta trasmette nel mio stesso periodo: ora la TX si ferma
    statusBar ()->showMessage (tr ("The station chosen transmits in this same period: Tx stops now, \"%1\" goes out in the next Tx period")
                               .arg (next), 10000);
  else if (d.kind == nbm::txswitch::Kind::Late && m_auto)
    statusBar ()->showMessage (tr ("Tx changed on air: now sending \"%1\". Too late in this period to be decoded: the whole message goes out in the next Tx period")
                               .arg (next), 10000);
  else
    statusBar ()->showMessage (tr ("Tx changed on air: now sending \"%1\"").arg (next), 8000);
  return d.kind;
}

// Voce 555: l'operatore ha scelto un'altra stazione con la TX in aria: il QSO nuovo non eredita i rapporti del vecchio
// (il rapporto ricevuto vale solo se la riga cliccata lo portava a me; quello mandato lo riscrive guiUpdate)
void MainWindow::nbmTxSwitchNewStation (QString const& previousCall, DecodedText const& clicked)
{
  if (SpecOp::FOX == m_specOp || SpecOp::HOUND == m_specOp) return;
  auto const base = Radio::base_callsign (m_hisCall);
  if (base.isEmpty () || Radio::base_callsign (previousCall) == base) return;
  // voce 674: col campo DX call il rapporto della stazione di prima e' gia' andato via; se la riga cliccata porta il suo a me, e'
  // quello del QSO nuovo (quando e' arrivata, nel campo c'era un altro e non e' stato preso). In tutti i modi
  if (!previousCall.isEmpty ())
    {
      auto const report = nbm::txswitch::reportFromDx (clicked.message (), m_config.my_callsign (),
                                                       Radio::base_callsign (m_config.my_callsign ()), base);
      if (!report.isEmpty ()) m_rptRcvd = report;
    }
  if (m_tune || (m_mode != "FT8" && m_mode != "FT4")) return;
  auto const now = QDateTime::currentMSecsSinceEpoch ();
  // si torna su una stazione lasciata poco fa: il rapporto che le avevo mandato (se ne mando un altro lo riscrive guiUpdate)
  auto const back = m_nbmTxSwitchSentRpt.value (base).forCall (base, now);
  // la riga cliccata e' la sua conferma, arrivata quando nel campo DX call c'era gia' un altro
  auto const c = nbm::txswitch::confirmation (clicked.message ());
  bool confirmed = false;
  if (!back.isEmpty () && Radio::base_callsign (c.from) == base
      && Radio::base_callsign (c.to) == Radio::base_callsign (m_config.my_callsign ()))
    confirmed = true;
  if (confirmed) m_nbmTxSwitchHeard.insert (base, now);
  if (!m_transmitting || previousCall.isEmpty ())
    {
      if (!back.isEmpty ()) m_rptSent = back;
      if (confirmed) nbmTxSwitchKeepConfirmed (base, false, {});   // voce 621
      return;
    }
  m_rptSent = back;
  m_rptRcvd = nbm::txswitch::reportToMe (clicked.message (), m_config.my_callsign (), Radio::base_callsign (m_config.my_callsign ()));
  if (confirmed) nbmTxSwitchKeepConfirmed (base, false, {});   // voce 621
}

void MainWindow::nbmTxSwitchNoteReport (QString const& call)
{
  auto const base = Radio::base_callsign (bare (call));
  if (base.isEmpty ()) return;
  if (m_nbmTxSwitchSentRpt.size () > 200) m_nbmTxSwitchSentRpt.clear ();
  m_nbmTxSwitchSentRpt.insert (base, {base, m_rptSent, QDateTime::currentMSecsSinceEpoch (), nbmTxSwitchPlace ()});
}

// Voce 555 (IC8TEM 22/12, limite dei 4,5 s a TX ferma: «Toglierlo del tutto»): l'operatore ha cliccato una stazione, un
// messaggio o Abilita TX: se siamo nel mio periodo di TX in FT8 la TX parte subito, a qualunque secondo (guiUpdate). Il
// permesso vale solo per questo periodo: le partenze automatiche tengono il loro limite.
void MainWindow::nbmTxNoteClick (char const * what)
{
  m_nbmTxDefer.operatorChose ();   // voce 521
  m_nbmTxClickPeriod = -1;
  if (m_mode != "FT8" || m_tune || m_transmitting || SpecOp::FOX == m_specOp || SpecOp::HOUND == m_specOp) return;
  qint64 const per = qint64 (m_TRperiod * 1000.0 + 0.5);
  if (per <= 0) return;
  // stesso orologio e stesso conto di guiUpdate
  qint64 const ms = nbm::clockfix::nowMs () % 86400000;
  m_nbmTxClickPeriod = ms / per;
  if (nbmTxTooLate (double (ms % per) / per))
    LOG_INFO ("CLIC DELL'OPERATORE (" << what << ") a " << QString::number ((ms % per) / 1000.0, 'f', 1).toStdString ()
              << " s: se e' il mio periodo di TX parto subito");
}

// IC8TEM-Claude (22/12, voce 521): TX rimandata da un doppio clic tardivo (regole in NbmTxDefer.hpp). Niente qui decide
// quando parte la TX: si mostra solo quanto manca, e lo stesso doppio clic ripetuto nell'attesa si ignora.
nbm::txdefer::Context MainWindow::nbmTxDeferContext () const
{
  nbm::txdefer::Context now;
  now.autoTx = m_auto;
  now.transmitting = m_transmitting || g_iptt == 1;
  now.tune = m_tune;
  now.multiAnswer = m_nbmMaOn;
  now.hunt = m_nbmHuntOn;
  now.txFirst = m_txFirst;
  now.mode = m_mode;
  now.band = operatingBand ();
  now.dx = Radio::base_callsign (ui->dxCallEntry->text ().trimmed ().toUpper ());
  return now;
}

void MainWindow::nbmTxDeferClicked (QString const& line, Qt::KeyboardModifiers modifiers)
{
  nbmTxDeferEnd ("altro doppio clic");
  qint64 const per = qint64 (m_TRperiod * 1000.0 + 0.5);
  if ((m_mode != "FT8" && m_mode != "FT4") || per <= 0) return;
  // stesso orologio e stesso conto di guiUpdate
  qint64 const ms = nbm::clockfix::nowMs () % 86400000;
  qint64 const period = ms / per;
  auto const now = nbmTxDeferContext ();
  m_nbmTxDefer.click (line, int (modifiers), now, period);
  // si guarda gia' qui: guiUpdate non prova piu' a partire a fine messaggio (FT4 dopo circa 5,6 s, FT8 13,6 s)
  if (!nbmTxTooLate (double (ms % per) / per)) return;
  auto const start = nbm::txswitch::startDecision (m_mode, (ms % per) / 1000.0, nbmTxLateLimitS (), m_nbmTxClickPeriod == period,
                                                   m_config.txDelay () + nbm::txswitch::latencyS ());
  if (nbm::txdefer::deferred (nbm::txdefer::myPeriod (period, now.txFirst), start)) nbmTxDeferLate (period);
}

void MainWindow::nbmTxDeferLate (qint64 period)
{
  if (!m_nbmTxDefer.defer (period)) return;
  LOG_INFO ("TX RIMANDATA dopo il doppio clic su " << ui->dxCallEntry->text ().toStdString () << ": parte fra "
            << nbm::txdefer::secondsToStart (nbm::clockfix::nowMs () % 86400000, qint64 (m_TRperiod * 1000.0 + 0.5), m_txFirst)
            << " s, conto alla rovescia su Abilita TX");
  nbmTxDeferTick ();
}

bool MainWindow::nbmTxDeferRepeated (QString const& line, Qt::KeyboardModifiers modifiers)
{
  // dal menu («Chiama con il locatore / col rapporto») l'operatore sceglie il messaggio: vale sempre
  if (!m_nbmTxDefer.waiting () || m_nbmFirstTxForce) return false;
  qint64 const per = qint64 (m_TRperiod * 1000.0 + 0.5);
  if (per <= 0 || !m_nbmTxDefer.repeated (line, int (modifiers), nbmTxDeferContext (), (nbm::clockfix::nowMs () % 86400000) / per)) return false;
  LOG_INFO ("DOPPIO CLIC ripetuto sulla stessa riga mentre la TX rimandata aspetta: ignorato (\"" << line.trimmed ().left (61).toStdString () << "\")");
  return true;
}

void MainWindow::nbmTxDeferTick ()
{
  if (!m_nbmTxDefer.waiting ()) return;
  qint64 const per = qint64 (m_TRperiod * 1000.0 + 0.5);
  if (per <= 0) {nbmTxDeferEnd ("periodo non valido"); return;}
  qint64 const ms = nbm::clockfix::nowMs () % 86400000;
  auto const end = m_nbmTxDefer.check (nbmTxDeferContext (), ms / per);
  if (end != nbm::txdefer::End::None) {nbmTxDeferEnd (nbm::txdefer::text (end)); return;}
  int const left = nbm::txdefer::secondsToStart (ms, per, m_txFirst);
  ui->autoButton->setWaitText (tr ("TX in %1 s").arg (left), QStringLiteral ("TX %1 s").arg (left));
}

void MainWindow::nbmTxDeferEnd (char const * why)
{
  if (m_nbmTxDefer.waiting ()) LOG_INFO ("TX RIMANDATA: attesa finita, " << why);
  m_nbmTxDefer.clear ();
  ui->autoButton->clearWaitText ();
}

// Voce 555: clic dell'operatore in Multi Answer mentre va in aria il CQ e non c'e' nessun QSO in corso: la stazione si
// serve subito, nella TX in corso, senza aspettare la prossima decodifica. Con un QSO in corso resta in coda (la MA non
// abbandona chi sta servendo). Chi trasmette nel mio stesso periodo aspetta: non mi sentirebbe.
void MainWindow::nbmTxSwitchMaClicked (QString const& call)
{
  if (!m_nbmMaOn || !m_transmitting || m_tune || (m_mode != "FT8" && m_mode != "FT4")) return;
  // in aria dev'esserci davvero il CQ: mai al posto dell'RR73 o del rapporto di un altro
  if (!m_nbmMaWaveMsgs.isEmpty () || !m_currentMessage.startsWith (QLatin1String ("CQ "))) return;
  if (!m_auto && (m_tx_watchdog || m_nbmMaHalt)) return;
  int row = -1;
  for (int i = 0; i < m_nbmMaQueue.size (); ++i)
    if (m_nbmMaQueue[i].call == call) row = i;
  if (row < 0 || !nbm::ma::answerable (m_nbmMaQueue[row].first, ui->txFirstCheckBox->isChecked ())) return;
  bool const multi = nbmMaSlotsEffective () > 1;
  if (multi ? (nbm::ma::busySlots (m_nbmMaSlots, m_nbmMaPeriod) > 0 || m_nbmMaMultiPeriod != m_nbmMaPeriod)
            : (!m_nbmMaTarget.isEmpty () || m_QSOProgress != CALLING))
    return;
  LOG_INFO ("MULTI ANSWER clic su " << call.toStdString () << " con il CQ in aria: gli rispondo in questo periodo");
  nbm::ma::promoteToTop (m_nbmMaQueue, row, QDateTime::currentMSecsSinceEpoch ());
  QScopedValueRollback<bool> op {m_nbmMaOperatorStep, true};
  if (multi) {nbmMaMultiStep (); return;}
  nbmMaComplete ();
  // come nbmMaServeInPeriod: la TX ripartita a meta' si conta come prova verso il bersaglio
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  qint64 const per = qint64 (m_TRperiod * 1000.0 + 0.5);
  nbmMaTxStarted (per > 0 ? now / per * per : now);
}

// Voce 555: RR73/73 entrato in aria a periodo iniziato: i dati del QSO si prendono adesso, si registra a fine TX
void MainWindow::nbmTxSwitchHoldLog (bool noDialog)
{
  m_nbmTxSwitchPending = {m_hisCall, true, noDialog};
  if (!m_nbmTxSwitchPending.active ()) return;
  if (auto const owed = m_nbmTxSwitchOwed.take (Radio::base_callsign (m_hisCall))) m_nbmTxSwitchPending.noDialog = noDialog || owed->noDialog;
  m_nbmTxSwitchPeriodMs = nbmPeriodStartMs (nbm::clockfix::nowMs (), m_TRperiod);
  m_nbmTxSwitchData = captureLogQso ();
  m_nbmTxSwitchData.nbmMa = nbmMaServing ();   // voce 586: vale com'era adesso, non a fine TX (667: solo dove la MA lavora)
  m_nbmTxSwitchContext = currentQsoCompletion ();
  LOG_INFO ("CAMBIO TX IN ARIA: «" << m_currentMessage.simplified ().toStdString () << "» in aria, il QSO con "
            << m_hisCall.toStdString () << " si registra a fine periodo di TX" << (noDialog ? " senza finestra di conferma" : ""));
}

qint64 MainWindow::nbmPeriodStartMs (qint64 nowMs, double trPeriod)
{
  qint64 const per = qint64 (trPeriod * 1000.0 + 0.5);
  return per > 0 ? nowMs / per * per : nowMs;
}

// l'RR73 per call e' in quello che sta andando in aria? (onda della MA, anche composta SMSG, o messaggio singolo)
bool MainWindow::nbmTxSwitchRr73InWave (QString const& call) const
{
  auto const base = Radio::base_callsign (call);
  auto onAir = QStringList {m_currentMessage};
  if (m_mode == "FT8") for (auto const& m : m_nbmMaWaveMsgs) onAir << m.first;
  for (auto const& msg : onAir)
    {
      auto const w = bare (msg.section (';', 0, 0)).split (' ', Qt::SkipEmptyParts);   // SMSG: «X RR73; Y <io> -08»
      if (w.size () >= 2 && Radio::base_callsign (w.first ()) == base && w.last () == QLatin1String ("RR73")) return true;
    }
  return false;
}

// Voce 555, MA a slot sui PC lenti: la decodifica finisce a TX partita e troppo tardi per cambiare l'onda. L'RR73 deciso
// li' parte intero alla TX dopo: si registra adesso che parte (come sempre all'RR73), non prima.
void MainWindow::nbmTxSwitchMaFreshTx ()
{
  auto const next = m_nbmTxSwitchMaNext;
  m_nbmTxSwitchMaNext.clear ();
  for (auto const& sl : next)
    if (nbmTxSwitchRr73InWave (sl.call))
      nbmMaLogSlot (sl);
    else
      for (auto& x : m_nbmMaSlots)
        if (x.call == sl.call) {x.logged = false; if (x.state == 2) x.state = 1;}
}

// Un nuovo passo della MA prima di quella TX (decodifica finita in tempo): l'RR73 non e' ancora partito, lo slot torna
// «da chiudere» e la composizione lo rimette nei messaggi e lo registra come sempre
void MainWindow::nbmTxSwitchMaNotSent ()
{
  if (m_nbmTxSwitchMaNext.isEmpty () || m_transmitting) return;
  for (auto const& sl : m_nbmTxSwitchMaNext)
    for (auto& x : m_nbmMaSlots)
      if (x.call == sl.call) {x.logged = false; if (x.state == 2) x.state = 1;}
  m_nbmTxSwitchMaNext.clear ();
}

// Voce 555: Multi Answer, Caccia e Ricercati tornano al CQ da soli (coda vuota, prove esaurite). Sui PC lenti la decodifica
// finisce a TX partita: il CQ non deve tagliare a meta' il messaggio in aria. Come ogni cambio automatico entra solo finche'
// si decodifica; onAir false (la TX si sta spegnendo) mai: il messaggio in aria finisce intero.
void MainWindow::nbmTxSwitchAutoCq (bool onAir)
{
  bool const restartBefore = m_restart;
  QString const before = m_currentMessage;
  selectTx6Message ();
  if (restartBefore || m_nbmMaOperatorStep) return;
  if (!onAir && (m_mode == "FT8" || m_mode == "FT4")) m_restart = false;
  nbmTxSwitchLate (before);
}

// Voce 555, regola del 22/12 (come la voce 225, IC8TEM: il QSO e' completo all'RR73 ricevuto dopo il mio R+rapporto): il
// mio 73 interrotto non fa perdere un QSO che lui ha gia' confermato. Decisioni in nbm::txswitch::OwedLogs.
bool MainWindow::nbmTxSwitchConfirmed (QString const& call) const
{
  auto const it = m_nbmTxSwitchHeard.constFind (Radio::base_callsign (call));
  return it != m_nbmTxSwitchHeard.cend () && QDateTime::currentMSecsSinceEpoch () - it.value () < 120000;
}

void MainWindow::nbmTxSwitchHeard (DecodedText const& decode, QString const& linePlace)
{
  // voce 575: una riga dubbia («?» del Motore sensibile) conferma solo se e' del mio DX, o di uno slot della MA, per me
  bool doubt = DecodedMessageReaction::isDoubtfulForeignSignoff (decode, m_config.my_callsign (), m_hisCall);
  for (auto const& sl : m_nbmMaSlots) doubt = doubt && DecodedMessageReaction::isDoubtfulForeignSignoff (decode, m_config.my_callsign (), sl.call);
  if (doubt) return;
  auto const message = decode.message ();
  if ((m_mode != "FT8" && m_mode != "FT4") || SpecOp::FOX == m_specOp || SpecOp::HOUND == m_specOp) return;
  auto const c = nbm::txswitch::confirmation (message);
  if (c.from.isEmpty () || Radio::base_callsign (c.to) != Radio::base_callsign (m_config.my_callsign ())) return;
  auto const base = Radio::base_callsign (c.from);
  auto const now = QDateTime::currentMSecsSinceEpoch ();
  // dopo il mio R+rapporto (o RR73): prima la sua non e' una conferma del nostro QSO
  bool mine = base == Radio::base_callsign (m_hisCall) && m_QSOProgress >= ROGER_REPORT;
  // voce 621: i dati del QSO si prendono adesso, non al clic su un altro (la banda puo' cambiare prima)
  if (mine) nbmTxSwitchKeepConfirmed (base, m_QSOProgress == SIGNOFF, linePlace);
  for (auto const& sl : m_nbmMaSlots)
    if (Radio::base_callsign (sl.call) == base && (sl.rFirst || sl.state >= 1)) mine = true;
  if (mine)
    {
      if (m_nbmTxSwitchHeard.size () > 200) m_nbmTxSwitchHeard.clear ();
      m_nbmTxSwitchHeard.insert (base, now);
    }
  if (auto const e = m_nbmTxSwitchOwed.heard (base, now, m_auto && base == Radio::base_callsign (m_hisCall)))
    {
      LOG_INFO ("QSO IN SOSPESO: " << c.from.toStdString () << " ha confermato («" << message.simplified ().toStdString ()
                << "»), registro il QSO");
      for (auto& sl : m_nbmMaSlots) if (Radio::base_callsign (sl.call) == base) sl.logged = true;
      nbmTxSwitchLogHeld (e->data, true, e->noDialog);
    }
}

// Voce 621: base (campo DX call) ha confermato: si tengono i suoi dati di adesso. linePlace = modo e banda della riga decodificata
bool MainWindow::nbmTxSwitchKeepConfirmed (QString const& base, bool signoff, QString const& linePlace)
{
  auto const now = QDateTime::currentMSecsSinceEpoch ();
  auto const here = nbmTxSwitchPlace ();
  // voce 649: il QSO di prima (altra stazione, o la stessa su un'altra banda) aspettava ancora il mio 73: non si butta
  std::optional<NbmHeldQso> before;
  if (auto const * const w = m_nbmTxSwitchConfirmedQso.waiting ()) before = *w;
  auto const saveBefore = [this, &before] {
      auto const * const w = m_nbmTxSwitchConfirmedQso.waiting ();
      if (before && (!w || w->context != before->context) && !nbmTxSwitchLogAsked (before->context))
        nbmTxSwitchLogAlone (*before, nbm::txswitch::LeftBehind::Replaced);
    };
  bool const same = (linePlace.isEmpty () || linePlace == here) && m_nbmTxSwitchSentRpt.value (base).samePlace (base, here, now);
  if (m_nbmTxSwitchConfirmedQso.heard (base, now, signoff, same, [this] {return nbmTxSwitchCaptureDx ();}))
    {
      // la Multi Answer a slot registra da se' chi e' in uno slot, all'RR73; un QSO cominciato a mano no
      bool const inSlot = std::any_of (m_nbmMaSlots.cbegin (), m_nbmMaSlots.cend (),
                                       [&base] (NbmMaSlot const& sl) {return Radio::base_callsign (sl.call) == base;});
      if (m_nbmMaOn && nbmMaSlotsEffective () > 1 && (inSlot || nbmMaRecentlyLogged (m_hisCall))) m_nbmTxSwitchConfirmedQso.settle ();
      saveBefore ();
      return true;
    }
  saveBefore ();
  LOG_INFO ("QSO IN SOSPESO: " << m_hisCall.toStdString () << " ha confermato, ma banda o modo sono gia' cambiati: se non e' nel"
            " registro va registrato a mano");
  return false;
}

// Voce 621: guiUpdate, parte il mio 73. Se la banda o il modo sono cambiati dopo la sua conferma il QSO va nel log con quelli di
// allora (scheduleLogQso leggerebbe quelli di adesso) e la TX si ferma come dopo ogni registrazione. Falso = tutto come sempre
bool MainWindow::nbmTxSwitchLogElsewhere ()
{
  auto const base = Radio::base_callsign (m_hisCall);
  auto const now = QDateTime::currentMSecsSinceEpoch ();
  // voce 649: anche oltre i 2 minuti, finche' il rapporto mandato di la' vale (10 minuti)
  auto const * const held = m_nbmTxSwitchConfirmedQso.of (base, now, 600000);
  if (!held || !held->context) return false;
  auto const report = m_nbmTxSwitchSentRpt.value (base);
  if (!nbm::txswitch::closesElsewhere (held->context->mode + '|' + held->context->band, nbmTxSwitchPlace ()
                                       , report.forCall (base, now).isEmpty () ? QString {} : report.place)) return false;
  auto const qso = *held;
  LOG_INFO ("QSO " << m_hisCall.toStdString () << ": confermato in " << qso.context->mode.toStdString () << " "
            << qso.context->band.toStdString () << ", il mio 73 parte dopo il cambio di banda o di modo: nel log coi dati di allora");
  nbmTxSwitchSettle ();
  if (!nbmTxSwitchLogAsked (qso.context)) nbmTxSwitchLogHeld (qso, true, false);
  nbmMaQsoClosed (m_hisCall, qso.context.get (), true);
  cease_auto_Tx_after_QSO ();
  return true;
}

// il log di questo QSO e' gia' stato chiesto, col contesto di allora o a mano dopo il cambio di banda (contesto nuovo, stessa
// stazione)? O l'operatore l'ha rifiutato, o la Multi Answer l'ha chiuso
bool MainWindow::nbmTxSwitchLogAsked (std::shared_ptr<QsoCompletion> const& context) const
{
  auto const asked = [] (std::shared_ptr<QsoCompletion> const& c) {
      return c && (c->logState != QsoCompletion::LogState::None || c->nbmMaClosed || c->nbmDeclined);
    };
  return asked (context) || (m_qsoCompletion && context
                             && Radio::base_callsign (m_qsoCompletion->call) == Radio::base_callsign (context->call) && asked (m_qsoCompletion)
                             && !nbmTxSwitchAnotherQso (*context, m_qsoCompletion->mode + '|' + m_qsoCompletion->band));   // voce 649
}

// Voce 649: stessa stazione, ma in place (modo e banda) ho cominciato un altro QSO dopo quello confermato (held)?
bool MainWindow::nbmTxSwitchAnotherQso (QsoCompletion const& held, QString const& place) const
{
  auto const base = Radio::base_callsign (held.call);
  auto const report = m_nbmTxSwitchSentRpt.value (base);
  return nbm::txswitch::anotherQsoHere (held.mode + '|' + held.band, place
                                        , report.forCall (base, QDateTime::currentMSecsSinceEpoch ()).isEmpty () ? QString {} : report.place);
}

// Voce 649: guiUpdate, parte il mio messaggio finale: il log di questo QSO lo decide lei. Se pero' il QSO confermato era un altro
// (stessa stazione, altra banda) va nel log adesso; con un'altra stazione ci pensa nbmTxSwitchLeftBehind
void MainWindow::nbmTxSwitchMyFinal ()
{
  auto const * const held = m_nbmTxSwitchConfirmedQso.waiting ();
  if (!held || m_nbmTxSwitchConfirmedQso.base () != Radio::base_callsign (m_hisCall)) return;
  auto const qso = *held;
  m_nbmTxSwitchConfirmedQso.settle ();
  if (nbmTxSwitchAnotherQso (*qso.context, nbmTxSwitchPlace ()) && !nbmTxSwitchLogAsked (qso.context))
    nbmTxSwitchLogAlone (qso, nbm::txswitch::LeftBehind::Replaced);
}

// Voce 621: captureLogQso e' fatta per il momento della registrazione e ritocca il QSO in corso (ora di inizio, rapporti dei
// contest, ZZ00): qui il QSO va ancora avanti e deve restare com'e'
MainWindow::NbmHeldQso MainWindow::nbmTxSwitchCaptureDx ()
{
  QScopedValueRollback<QDateTime> on {m_dateTimeQSOOn};
  QScopedValueRollback<QString> myCall {m_nbmQsoMyCall};
  QScopedValueRollback<QString> myGrid {m_nbmQsoMyGrid};
  QScopedValueRollback<QString> rptSent {m_rptSent};
  QScopedValueRollback<QString> rptRcvd {m_rptRcvd};
  QScopedValueRollback<QString> xSent {m_xSent};
  QScopedValueRollback<QString> xRcvd {m_xRcvd};
  QScopedValueRollback<QString> grid {m_hisGrid};
  auto const data = captureLogQso ();
  if (SpecOp::EU_VHF == m_specOp) grid.commit ();   // li' il locatore va anche nel campo a video: devono restare uguali
  return {data, currentQsoCompletion (), true};
}

// Voce 649 (22/12, dalla sessione generale: «un QSO gia' confermato dal corrispondente non si perde mai in silenzio»). Da
// guiUpdate, 10 volte al secondo: guardando lo stato si vedono tutte le strade (CQ dal pulsante o da solo, DX cancellato o
// scritto a mano, cambio di modo...), non solo i clic. Senza un QSO che aspetta non costa niente
void MainWindow::nbmTxSwitchLeftBehind (bool closing)
{
  auto const * const held = m_nbmTxSwitchConfirmedQso.waiting ();
  if (!held || (m_tune && !closing)) return;
  if (nbmTxSwitchLogAsked (held->context))   // registrato a mano o da solo, rifiutato, o chiuso dalla Multi Answer
    {
      LOG_INFO ("QSO IN SOSPESO: " << held->data.call.toStdString () << " aveva confermato, niente da registrare senza il mio 73: "
                << (held->context->nbmDeclined ? "finestra Log QSO annullata dall'operatore" : "gia' registrato, in registrazione o chiuso"));
      m_nbmTxSwitchConfirmedQso.settle ();
      return;
    }
  nbm::txswitch::Waiting73 s;
  s.base = m_nbmTxSwitchConfirmedQso.base ();
  s.dxBase = m_hisCall.isEmpty () ? QString {} : Radio::base_callsign (m_hisCall);
  s.cq = m_ntx == 6 || m_QSOProgress == CALLING;
  s.covered = m_nbmTxSwitchOwed.contains (s.base)
    || (m_nbmTxSwitchPending.active () && Radio::base_callsign (m_nbmTxSwitchPending.call) == s.base);
  s.closing = closing;
  s.ageMs = m_nbmTxSwitchConfirmedQso.ageMs (QDateTime::currentMSecsSinceEpoch ());
  auto const why = nbm::txswitch::leftBehind (s);
  if (why == nbm::txswitch::LeftBehind::No) return;
  auto const qso = *held;
  m_nbmTxSwitchConfirmedQso.settle ();
  nbmTxSwitchLogAlone (qso, why);
}

void MainWindow::nbmTxSwitchLogAlone (NbmHeldQso const& qso, nbm::txswitch::LeftBehind why)
{
  if (!qso.context) return;
  auto const& data = qso.data;
  auto const what = data.call + " " + qso.context->band + " " + data.mode + ", confermato alle " + data.dateTimeOff.toString ("HH:mm:ss");
  bool const sprint = data.mode == "FT4" && SpecOp::NA_VHF == data.specOp && m_config.NCCC_Sprint ();
  bool const logging = m_config.prompt_to_log () || m_config.autoLog () || ((nbmMaServing () || data.nbmMa) && m_nbmMa.autoLog);
  LOG_INFO ("QSO IN SOSPESO: " << what.toStdString () << ", il mio 73 non e' partito (" << nbm::txswitch::leftBehindName (why) << "): "
            << (sprint ? "non lo registro qui, lo Sprint ha il suo registro"
                : logging ? "lo registro coi dati della conferma" : "NON registrato, la registrazione e' spenta nelle Impostazioni"));
  if (!sprint && logging) nbmTxSwitchLogHeld (qso, true, false);
}

// Voce 587 (controllo incrociato, 22/12): ha gia' mandato RR73 (o 73) e il mio 73 deve ancora partire. Il QSO si registra alla
// partenza del 73: messo in sospeso adesso, coi suoi dati, va nel log anche se intanto si passa a un'altra stazione.
// Quando il 73 parte intero nbmTxSwitchSettle lo toglie e la registrazione e' quella di sempre. Voce 621: i dati sono quelli
// presi all'arrivo della conferma, cosi' il modo e la banda di adesso non contano
void MainWindow::nbmTxSwitchOweConfirmed ()
{
  if (m_tune || m_ntx != 5 || m_QSOProgress != SIGNOFF || m_hisCall.isEmpty () || (m_nbmMaOn && nbmMaSlotsEffective () > 1)) return;
  auto const base = Radio::base_callsign (m_hisCall);
  auto const * const held = m_nbmTxSwitchConfirmedQso.of (base, QDateTime::currentMSecsSinceEpoch ());
  // Fox e Hound non arrivano mai fin qui (nbmTxSwitchHeard); lo Sprint ha il suo registro
  if (!held || (held->data.mode == "FT4" && SpecOp::NA_VHF == held->data.specOp && m_config.NCCC_Sprint ())) return;
  nbm::txswitch::Before73 s;
  s.my73Due = true;
  s.confirmed = true;
  s.logging = m_config.prompt_to_log () || m_config.autoLog () || ((nbmMaServing () || held->data.nbmMa) && m_nbmMa.autoLog);
  s.logAsked = nbmTxSwitchLogAsked (held->context);
  // anche se il mio 73 e' gia' in aria, entrato a periodo iniziato: lo registra la fine della TX
  s.owed = nbmTxSwitchOwed () || (m_nbmTxSwitchPending.active () && Radio::base_callsign (m_nbmTxSwitchPending.call) == base);
  if (!nbm::txswitch::oweBefore73 (s)) return;
  LOG_INFO ("QSO IN SOSPESO: " << m_hisCall.toStdString () << " ha gia' chiuso, il mio 73 deve ancora partire");
  nbmTxSwitchOweQso (m_hisCall, false, *held);
}

void MainWindow::nbmTxSwitchOwe (bool rr73)
{
  if (!m_hisCall.isEmpty ()) nbmTxSwitchOweQso (m_hisCall, rr73, {captureLogQso (), currentQsoCompletion ()});
}

void MainWindow::nbmTxSwitchOweQso (QString const& call, bool rr73, NbmHeldQso const& qso)
{
  m_nbmTxSwitchOwed.add ({Radio::base_callsign (call), rr73, nbmTxSwitchConfirmed (call), QDateTime::currentMSecsSinceEpoch (), qso, !rr73});
  // il 73 intero parte entro due periodi; se non parte piu' (TX spenta, altro in aria) il QSO confermato va nel log lo stesso
  int const wait = int (2000.0 * (qso.context && qso.context->trPeriod > 0 ? qso.context->trPeriod : m_TRperiod));   // voce 621: periodo del QSO
  QTimer::singleShot (wait + 5000, this, [this, wait] {nbmTxSwitchFlushOwed ({}, wait);});
}

bool MainWindow::nbmTxSwitchOwed () const
{
  return !m_hisCall.isEmpty () && m_nbmTxSwitchOwed.contains (Radio::base_callsign (m_hisCall));
}

void MainWindow::nbmTxSwitchSettle ()
{
  if (!m_hisCall.isEmpty ()) m_nbmTxSwitchOwed.take (Radio::base_callsign (m_hisCall));
}

void MainWindow::nbmTxSwitchFlushOwed (QString const& keepCall, qint64 minAgeMs)
{
  auto const keep = keepCall.isEmpty () ? QString {} : Radio::base_callsign (keepCall);
  for (auto const& e : m_nbmTxSwitchOwed.ready (keep, QDateTime::currentMSecsSinceEpoch (), minAgeMs))
    {
      LOG_INFO ("QSO IN SOSPESO: " << e.data.data.call.toStdString () << " l'aveva gia' confermato, si registra anche se il mio"
                " messaggio finale si e' interrotto");
      nbmTxSwitchLogHeld (e.data, true, e.noDialog);
    }
}

// registra coi dati presi allora, qualunque sia adesso il campo DX call (come scheduleLogQso)
void MainWindow::nbmTxSwitchLogHeld (NbmHeldQso const& qso, bool automatic, bool noDialog)
{
  auto data = qso.data;
  auto const& context = qso.context;
  if (data.call.isEmpty () || !context) return;
  auto const key = nbm::logguard::key (data.call, m_config.bands ()->find (data.dialFreq), data.mode);
  // voce 649: anche lo stesso QSO chiesto con un altro contesto (a mano, nominativo riscritto): come in scheduleLogQso
  auto const same = [&] (QsoLogRequest const& r) {
      return r.context == context
        || (automatic && nbm::logguard::sameQso (nbm::logguard::key (r.data.call, m_config.bands ()->find (r.data.dialFreq), r.data.mode),
                                                 r.data.dateTimeOff.toMSecsSinceEpoch (), key, data.dateTimeOff.toMSecsSinceEpoch ()));
    };
  bool const queued = std::any_of (m_pendingLogQsos.begin (), m_pendingLogQsos.end (), same) || (m_openLogQso && same (*m_openLogQso));
  if (queued || context->logState == QsoCompletion::LogState::Pending
      || !nbm::logguard::allowLog (m_nbmLogGuard, automatic, data.call, m_config.bands ()->find (data.dialFreq), data.mode,
                                   QDateTime::currentMSecsSinceEpoch ()))
    {
      LOG_INFO ("LOG QSO " << data.call.toStdString () << " gia' registrato da meno di 10 minuti o in registrazione");
      // IC8TEM-Claude (22/12, voce 586, revisione incrociata): come scheduleLogQso, il QSO della MA a uno slot si chiude lo
      // stesso, ma solo se e' ancora la stazione in corso (nbmMaQsoAdvance svuota il bersaglio senza confrontarlo)
      if (data.nbmMa && !m_nbmMaTarget.isEmpty () && Radio::base_callsign (m_nbmMaTarget) == Radio::base_callsign (data.call))
        nbmMaQsoClosed (data.call, context.get (), automatic);
      return;
    }
  // IC8TEM-Claude (22/12, voce 586): coi dati presi allora (segno della MA in captureLogQso) e la stessa regola di
  // scheduleLogQso: col log automatico della MA niente finestra Log QSO, col log diviso nel file della sessione
  data.nbmNoDialog = nbm::malog::heldLog (data.nbmMa, m_nbmMa.splitLog, automatic, noDialog, automatic || m_nbmMaSlotLogging,
                                          m_nbmMa.autoLog).noDialog;
  data.dateTimeOff = qMax (data.dateTimeOn, qso.atConfirmation ? data.dateTimeOff : QDateTime::currentDateTimeUtc ());
  if (context->logState != QsoCompletion::LogState::Accepted) context->logState = QsoCompletion::LogState::Pending;
  QsoLogRequest request;
  request.nbmAlone = qso.atConfirmation;
  if (qso.atConfirmation)
    {
      if (m_nbmLoggedAlone.size () > 200) m_nbmLoggedAlone.clear ();
      m_nbmLoggedAlone.insert (key);
    }
  request.data = std::move (data);
  request.context = context;
  request.automatic = automatic;
  m_pendingLogQsos.push_back (std::move (request));
  logQSOTimer.start (0);
}

// slot MA: i dati si prendono quando il suo RR73 e' deciso, senza toccare il QSO del campo DX call
void MainWindow::nbmTxSwitchMaCapture (NbmMaSlot const& sl)
{
  QScopedValueRollback<QString> call {m_hisCall, sl.call};
  QScopedValueRollback<QString> grid {m_hisGrid, sl.grid};
  QScopedValueRollback<QString> sent {m_rptSent, sl.sent};
  QScopedValueRollback<QString> rcvd {m_rptRcvd, sl.rcvd};
  // voce 589: captureLogQso fissa l'ora di inizio; se restava, il QSO dopo la prendeva per sua
  QScopedValueRollback<QDateTime> on {m_dateTimeQSOOn};
  QScopedValueRollback<QString> myCall {m_nbmQsoMyCall};
  QScopedValueRollback<QString> myGrid {m_nbmQsoMyGrid};
  auto context = std::make_shared<QsoCompletion> ();
  context->call = sl.call;
  context->mode = m_mode;
  context->band = nominalRxBand ();
  context->trPeriod = m_TRperiod;
  m_nbmTxSwitchMaData.insert (sl.call, {captureLogQso (), context});
}

// il suo RR73 non e' arrivato in fondo: come il QSO singolo, confermato si registra subito, se no aspetta la sua conferma
void MainWindow::nbmTxSwitchMaOwe (NbmMaSlot const& sl, bool sent)
{
  auto const it = m_nbmTxSwitchMaData.constFind (sl.call);
  if (it == m_nbmTxSwitchMaData.cend ()) return;
  bool const confirmed = nbmTxSwitchConfirmed (sl.call);
  if (!sent && !confirmed)
    {
      // l'RR73 non e' mai partito: resta da mandare, e si registra quando parte
      for (auto& x : m_nbmMaSlots) if (x.call == sl.call) {x.logged = false; if (x.state == 2) x.state = 1;}
      return;
    }
  if (confirmed) for (auto& x : m_nbmMaSlots) if (x.call == sl.call) x.logged = true;   // lo registro qui, non al prossimo RR73
  nbmTxSwitchOweQso (sl.call, true, it.value ());
}

void MainWindow::nbmTxSwitchMaDrop ()
{
  auto const next = m_nbmTxSwitchMaNext;
  m_nbmTxSwitchMaNext.clear ();
  for (auto const& sl : next) nbmTxSwitchMaOwe (sl, false);
  if (m_nbmTxSwitchMaLogs.isEmpty ()) m_nbmTxSwitchMaData.clear ();
}

void MainWindow::nbmTxSwitchCancelHeld ()
{
  if (!m_nbmTxSwitchPending.active ()) return;
  auto const p = m_nbmTxSwitchPending;
  m_nbmTxSwitchPending = {};
  LOG_INFO ("CAMBIO TX IN CORSA: il messaggio che chiudeva il QSO con " << p.call.toStdString ()
            << " non e' andato in aria fino in fondo, registrazione in sospeso");
  nbmTxSwitchOweQso (p.call, p.noDialog, {m_nbmTxSwitchData, m_nbmTxSwitchContext});
  // alla stessa stazione il messaggio finale si sta ancora mandando; con un'altra il QSO confermato si registra adesso
  nbmTxSwitchFlushOwed (m_hisCall);
}

// fine del periodo di TX (stopTx) o Halt/errore (requestTxStop): i QSO il cui RR73/73 e' andato in aria con un cambio
// a periodo iniziato si registrano adesso; dopo un Halt no (l'RR73 non e' andato in aria fino in fondo)
void MainWindow::nbmTxSwitchTxEnded (bool halted)
{
  if (!m_nbmTxSwitchPending.active () && m_nbmTxSwitchMaLogs.isEmpty ()) return;
  auto const single = m_nbmTxSwitchPending;
  auto const pending = m_nbmTxSwitchMaLogs;
  m_nbmTxSwitchPending = {};
  m_nbmTxSwitchMaLogs.clear ();
  auto const undo = [this] (NbmMaSlot const& sl) {
      for (auto& x : m_nbmMaSlots)
        if (x.call == sl.call)
          {
            x.logged = false;
            if (x.state == 2) x.state = 1;   // voce 555: l'RR73 non e' arrivato, resta da mandare
          }
      nbmTxSwitchMaOwe (sl, true);
    };
  // voce 555: TX tagliata prima della fine dei simboli dati (Tx 1° cambiato, watchdog): come un Halt
  bool const complete = nbm::txswitch::txComplete (m_mode, (nbm::clockfix::nowMs () - m_nbmTxSwitchPeriodMs) / 1000.0);
  if (halted || !complete)
    {
      LOG_INFO ("CAMBIO TX IN ARIA: TX fermata prima della fine del periodo, si registra solo se il corrispondente ha confermato"
                << (single.active () ? " (QSO " + single.call.toStdString () + ")" : std::string {})
                << (pending.isEmpty () ? std::string {} : " (" + std::to_string (pending.size ()) + " slot MA)"));
      if (single.active ()) nbmTxSwitchOweQso (single.call, single.noDialog, {m_nbmTxSwitchData, m_nbmTxSwitchContext});
      for (auto const& sl : pending) undo (sl);
      if (m_nbmTxSwitchMaNext.isEmpty ()) m_nbmTxSwitchMaData.clear ();
      nbmTxSwitchFlushOwed ({});   // il messaggio finale non continua: i QSO gia' confermati si registrano
      return;
    }
  if (nbm::txswitch::logAtTxEnd (single, halted, complete))
    {
      LOG_INFO ("CAMBIO TX IN ARIA: fine del periodo di TX, registro il QSO con " << single.call.toStdString ());
      // voce 621: banda cambiata con la manopola mentre il 73 era in aria: non e' piu' il QSO in corso
      bool const sameDx = m_hisCall == single.call
        && (!m_nbmTxSwitchContext || m_nbmTxSwitchContext->matches (m_hisCall, m_mode, nominalRxBand (), m_TRperiod));
      if (nbm::txswitch::logAsCurrentQso (sameDx, m_nbmTxSwitchData.nbmMa, m_nbmMaOn))
        scheduleLogQso (single.automatic, single.noDialog);
      else
        {
          // il campo DX call e' cambiato (o la MA si e' spenta o accesa, voce 586) ma l'RR73 e' finito intero: si registra coi dati di quel QSO (come scheduleLogQso)
          nbmTxSwitchLogHeld ({m_nbmTxSwitchData, m_nbmTxSwitchContext}, single.automatic, single.noDialog);
        }
    }
  for (auto const& sl : pending)
    {
      // voce 555: solo se il suo RR73 e' rimasto nell'onda fino alla fine (non tolto o sostituito dopo)
      if (nbmTxSwitchRr73InWave (sl.call))
        nbmMaLogSlot (sl);
      else
        {
          LOG_INFO ("CAMBIO TX IN CORSA: l'RR73 a " << sl.call.toStdString () << " non e' rimasto in aria, non si registra");
          undo (sl);
        }
    }
  if (m_nbmTxSwitchMaNext.isEmpty ()) m_nbmTxSwitchMaData.clear ();
  nbmTxSwitchFlushOwed (m_hisCall);
}

// IC8TEM-Claude (22/12, voce 585): il programma si chiude (operatore, UDP, aggiornamento, cambio di configurazione, Windows
// che si spegne): i QSO finiti vanno nel log adesso, uno dopo l'altro e senza finestre. Prima si perdevano in silenzio
// quelli che aspettavano la fine della TX, quelli in coda e quello della finestra Log QSO aperta (chiusa come «Annulla»).
// Da closeEvent, a finestra ancora intera; la regola resta quella della voce 555: un messaggio finale tagliato vale solo
// se il corrispondente ha confermato.
void MainWindow::nbmLogHeldQsosNow ()
{
  QScopedValueRollback<bool> atClose {m_nbmLogAtClose, true};
  // voce 622: lui ha gia' mandato RR73 e il mio 73 non partira' piu': il QSO e' finito (voce 587) e va nel log. Prima di
  // TxEnded: se il 73 e' gia' in aria, entrato a periodo iniziato, ci pensa quella
  nbmTxSwitchOweConfirmed ();
  // la TX si interrompe qui: false = se i simboli dati erano gia' tutti in aria il messaggio vale come arrivato
  nbmTxSwitchTxEnded (false);
  nbmTxSwitchMaDrop ();
  nbmTxSwitchFlushOwed ({});
  nbmTxSwitchLeftBehind (true);   // voce 649: confermato, ma il 73 non era ancora scelto
  auto const waiting = m_nbmTxSwitchOwed.waiting ();
  if (!waiting.isEmpty ())
    LOG_INFO ("QSO IN SOSPESO: il programma si chiude, non registrati perche' il corrispondente non ha confermato: "
              << waiting.join (QStringLiteral (", ")).toStdString ());
  if (!m_logDlg) return;
  if (m_openLogQso && m_logDlg->isVisible ())
    {
      LOG_INFO ("LOG QSO " << m_openLogQso->data.call.toStdString () << ": finestra ancora aperta alla chiusura, si registra");
      m_logDlg->acceptAtClose ();
    }
  // ogni giro ne registra uno; il limite e' solo una cintura se la finestra fosse occupata
  for (int left = 200; left > 0 && !m_pendingLogQsos.empty () && !m_openLogQso && !m_processingLogRequests; --left)
    {
      for (auto& r : m_pendingLogQsos) r.data.nbmNoDialog = true;
      LOG_INFO ("LOG QSO " << m_pendingLogQsos.front ().data.call.toStdString () << ": in coda alla chiusura, si registra adesso");
      m_logDlg->setAtClose (true);
      processLogRequests ();
      m_logDlg->setAtClose (false);
    }
  for (auto const& r : m_pendingLogQsos)
    LOG_WARN ("LOG QSO " << r.data.call.toStdString () << ": NON registrato alla chiusura, finestra Log QSO occupata");
  logQSOTimer.stop ();
}
