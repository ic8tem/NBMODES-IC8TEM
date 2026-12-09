// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM - voce 0 (IC8TEM 6/12 «in testa», 8/12 «Cambiare la TX in aria»): quando la fase tardiva trova la
// risposta del DX mentre la mia TX e' gia' in aria, il messaggio in corso cambia subito invece di ripetere il vecchio
// per un periodo intero, ma solo finche' chi ascolta lo decodifica ancora. Decisioni pure in widgets/NbmTxSwitch.hpp,
// misure in docs/TX-IN-ARIA-MISURE.md.
//
// Regole di IC8TEM (8/12 sera):
//  - QSO singolo: «Finche' si decodifica» (esatto fino a ~4,4 s in FT8 e ~2,1 s in FT4, poi pochi simboli sbagliati);
//  - Multi Answer: «puoi cambiare entro 4,4 sec in ft8 e 2,1 sec in ft4 se non hai attivi SMSG per quella stazione»;
//  - registrazione del QSO «A fine periodo di TX» (un Halt prima della fine la annulla);
//  - CQ -> risposta entro 3 s dalla coda vuota (1.3.31): «stessa regola» (nbmMaServeInPeriod, crossLimitS).
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QDateTime>
#include <QStatusBar>

#include <cstring>

#include "Logger.hpp"
#include "Radio.hpp"
#include "widgets/NbmMaLogic.hpp"
#include "widgets/NbmTxSwitch.hpp"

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
  qint64 const ms = QDateTime::currentDateTimeUtc ().toMSecsSinceEpoch () % 86400000;   // come guiUpdate
  return (ms % per) / 1000.0 + nbm::txswitch::latencyS ();
}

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
  if (m_mode == "FT8" && nbmMaSlotsEffective () > 1 && !m_nbmMaWaveMsgs.isEmpty ()) return;
  QString txText;
  if (m_ntx == 1) txText = ui->tx1->text ();
  if (m_ntx == 2) txText = ui->tx2->text ();
  if (m_ntx == 3) txText = ui->tx3->text ();
  if (m_ntx == 4) txText = ui->tx4->text ();
  if (m_ntx == 5) txText = ui->tx5->currentText ();
  if (m_ntx == 6) txText = ui->tx6->text ();
  auto const next = expandTxMacros (txText).simplified ();
  auto const old = before.simplified ();
  int a[103] {}, b[103] {};
  if (!nbmTxTones (old, a) || !nbmTxTones (next, b))
    {
      LOG_INFO ("CAMBIO TX IN ARIA: «" << old.toStdString () << "» -> «" << next.toStdString ()
                << "» non codificabile, resta il comportamento di WSJT-X (onda rifatta subito)");
      return;
    }
  bool const ma = m_nbmMaOn;
  bool const smsg = old.contains (';') || next.contains (';');
  double const t = nbmTxSwitchNowS ();
  auto const d = nbm::txswitch::decide (m_mode, a, b, t, ma, smsg);
  LOG_INFO ("CAMBIO TX IN ARIA" << (ma ? " (Multi Answer)" : "") << ": «" << old.toStdString () << "» -> «"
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
      statusBar ()->showMessage (tr ("Tx message not changed: %1 s into the period the new message would no longer decode; it goes out in the next Tx period")
                                 .arg (t, 0, 'f', 1), 8000);
      break;
    default:
      m_nbmTxSwitchInAir = true;   // guiUpdate: un RR73/73 cosi' si registra a fine periodo di TX
      break;
    }
}

// MA a slot simultanei: la fase tardiva ha appena fatto passare lo slot di call all'RR73 (nbm::ma::lateLine ->
// Rr73Next). Se l'onda in aria e' proprio quella degli slot del periodo, il suo messaggio diventa subito l'RR73: gli
// altri slot restano identici (stesse onde sommate). Solo cambi esatti entro 4,4 s (FT4 2,1 s), mai con un messaggio
// composto SMSG per quella stazione (IC8TEM 8/12). Altrimenti tutto come prima: RR73 al prossimo periodo.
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
  auto const d = nbm::txswitch::decide (m_mode, a, b, t, true, smsg);
  LOG_INFO ("CAMBIO TX IN ARIA (Multi Answer, slot " << (s + 1) << "): «" << old.toStdString () << "» -> «"
            << next.toStdString () << "» a " << QString::number (t, 'f', 2).toStdString () << " s, primo simbolo diverso "
            << d.diff << (smsg ? ", SMSG per questa stazione" : "") << ": "
            << (d.kind == nbm::txswitch::Kind::Exact ? "cambiato subito" : "RR73 al prossimo periodo"));
  if (d.kind != nbm::txswitch::Kind::Exact) return;
  m_nbmMaTxMsgs[m].first = next;
  sl.state = 2;                  // come composeTx: RR73 deciso (e in aria) per il periodo della MA
  sl.rr73At = m_nbmMaPeriod;
  if (!sl.logged)
    {
      m_nbmTxSwitchMaLogs << sl;   // si registra a fine periodo di TX (un Halt lo annulla)
      sl.logged = true;
    }
  m_nbmTxSwitchInAir = true;
  m_restart = true;
  nbmMaRefresh ();
}

// fine del periodo di TX (stopTx) o Halt/errore (requestTxStop): i QSO il cui RR73/73 e' andato in aria con un cambio
// a periodo iniziato si registrano adesso; dopo un Halt no (l'RR73 non e' andato in aria fino in fondo)
void MainWindow::nbmTxSwitchTxEnded (bool halted)
{
  if (!m_nbmTxSwitchLogPending && m_nbmTxSwitchMaLogs.isEmpty ()) return;
  bool const single = m_nbmTxSwitchLogPending;
  auto const pending = m_nbmTxSwitchMaLogs;
  m_nbmTxSwitchLogPending = false;
  m_nbmTxSwitchMaLogs.clear ();
  if (halted)
    {
      LOG_INFO ("CAMBIO TX IN ARIA: TX fermata prima della fine del periodo, registrazione annullata"
                << (single ? " (QSO " + m_hisCall.toStdString () + ")" : std::string {})
                << (pending.isEmpty () ? std::string {} : " (" + std::to_string (pending.size ()) + " slot MA)"));
      for (auto const& sl : pending)
        for (auto& x : m_nbmMaSlots)
          if (x.call == sl.call) x.logged = false;
      return;
    }
  if (single)
    {
      LOG_INFO ("CAMBIO TX IN ARIA: fine del periodo di TX, registro il QSO con " << m_hisCall.toStdString ());
      scheduleLogQso ();
    }
  for (auto const& sl : pending) nbmMaLogSlot (sl);
}
