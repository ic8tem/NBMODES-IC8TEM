// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (24/12, voce 768, DK5EW in Q65: «A station calls me but software is not taking station automatically»). La
// risposta automatica in Q65 funziona, ma solo con la tendina «CQ:» diversa da «CQ: nessuno», come in ogni altro modo e in
// WSJT-X. «Auto Seq» acceso da solo non basta, e il programma non lo diceva. Qui l'avviso e la prova nel programma vero.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "NbmCheckReport.hpp"
#include "NbmPowerEvents.hpp"
#include "NbmWaitPounce.hpp"
#include "Logger.hpp"
#include "AutoRespondPeriod.hpp"
#include "Decoder/decodedtext.h"
#include "qt_helpers.hpp"

#include <QAction>
#include <QLabel>
#include <QScopedValueRollback>

#include <functional>
#include <memory>

extern bool filtered;
extern bool ignored;

// chiamo CQ, mi rispondono e la scelta e' «CQ: nessuno»: si dice perche' il programma non parte
bool MainWindow::nbmCqNoneWaits () const
{
  return m_auto && m_ntx == 6 && CALLING == m_QSOProgress && !m_nbmMaOn
    && SpecOp::FOX != m_specOp && SpecOp::HOUND != m_specOp && AutoRespondPolicy::None == autoRespondPolicy ()
    && nbm::shown (ui->cbAutoSeq) && ui->cbAutoSeq->isEnabled () && ui->cbAutoSeq->isChecked ()
    && nbm::wp::respondAvailable (ui->respondComboBox, ui->actionSWL_Mode->isChecked ());
}

// IC8TEM-Claude (31/12, voce 921, IZ0BTV: «chiamo CQ JA, mi rispondono ma lui continua a chiamare»; 30/12, 21:59 UTC, JG1INC):
// l'avviso durava 10 secondi e tornava al massimo ogni 10 minuti. Ora sta nel riquadro degli avvisi finche' qualcuno chiama
void MainWindow::nbmCqNoneNote (DecodedText const& decode, bool diskData)
{
  if (diskData || filtered || ignored || !nbmCqNoneWaits () || !isDirectAutoRespondCandidate (decode, m_config.my_callsign ())) return;
  QString call, grid;
  decode.deCallAndGrid (call, grid);
  LOG_INFO ("CQ: " << call.toStdString () << " mi chiama, ma la scelta e' «CQ: nessuno»: risponde l'operatore");
  m_nbmCqCallers.heard (call, nbm::power::uptimeMs ());
  nbmCqNoneTick ();
}

// a ogni chiamata e ogni 500 ms: sparisce quando rispondo, cambio la scelta, fermo la TX o non chiama piu' nessuno
void MainWindow::nbmCqNoneTick ()
{
  if (m_nbmCqCallers.empty () && m_nbmCqNoneText.isEmpty ()) return;
  if (!nbmCqNoneWaits ()) m_nbmCqCallers.clear ();
  m_nbmCqCallers.expire (nbm::power::uptimeMs (), nbm::cqnone::windowMs (m_TRperiod));
  auto const who = m_nbmCqCallers.text ();
  if (who == m_nbmCqNoneText) return;
  bool const fewer = !m_nbmCqNoneText.isEmpty () && who.size () <= m_nbmCqNoneText.size ();
  m_nbmCqNoneText = who;
  if (who.isEmpty ())
    {
      nbmClearAlert (QStringLiteral ("cqnone"));
      return;
    }
  auto const item = [this] (AutoRespondPolicy p) {return ui->respondComboBox->itemText (ui->respondComboBox->findData (static_cast<int> (p)));};
  nbmShowAlert (QStringLiteral ("cqnone"), nbm::alerts::Rank::Info, nbm::alerts::Kind::State, item (AutoRespondPolicy::None),
                tr ("%1 is calling you: double-click to answer, or choose «%2» to have NBMODES answer by itself").arg (who, item (AutoRespondPolicy::First)),
                fewer ? 0 : nbm::alerts::kFrontMs);
}

// NBM_Q65_CHECK=<file> (ctest test_wsjtx_q65_qso): QSO in Q65 con righe come le scrive il decoder, senza mai trasmettere
// (NBM_TEST_NO_TX). Scrive OK/ERRORE nel file ed esce con 1 se c'e' un errore
void MainWindow::nbmQ65Check (QString const& file)
{
  struct State {QStringList lines; int errors {0}; QDateTime since;};
  auto st = std::make_shared<State> ();
  auto check = [this, st] (QString const& what, bool ok) {
      if (!ok) ++st->errors;
      st->lines << (ok ? QStringLiteral ("OK     ") : QStringLiteral ("ERRORE ")) + what
        + QStringLiteral (": %1-%2, DX «%3» %4, Tx%5 «%6», Abilita TX %7").arg (m_mode).arg (m_TRperiod)
          .arg (ui->dxCallEntry->text (), ui->dxGridEntry->text ()).arg (m_ntx).arg (selectedTxMessage (), m_auto ? "acceso" : "spento");
    };
  auto start = [this] {
      return qt_truncate_date_time_to (QDateTime::fromMSecsSinceEpoch (nbmDecodeClockMs (), Qt::UTC), m_TRperiod * 1.e3);
    };
  auto line = [start] (QString const& message) {
      return DecodedText {start ().toString (QStringLiteral ("hhmmss")) + QStringLiteral ("  -9  0.0 1500 :  ") + message.leftJustified (37) + QStringLiteral (" q0 ")};
    };
  auto policy = [this] (AutoRespondPolicy p) {ui->respondComboBox->setCurrentIndex (ui->respondComboBox->findData (static_cast<int> (p)));};
  auto cq = [this] {
      ui->cbAutoSeq->setChecked (true);
      auto_tx_mode (false);
      clearDX ();
      ui->dxGridEntry->clear ();
      selectTx6Message ();
      auto_tx_mode (true);
    };
  auto calls = [this, line, start] (QString const& message) {
      filtered = ignored = false;
      auto const d = line (message);
      nbmCqNoneNote (d, false);
      updateRespondTarget (d, d.string (), false, start (), false);
    };
  struct Step {std::function<bool ()> ready; std::function<void ()> run;};
  auto steps = std::make_shared<QList<Step>> ();
  auto now = [] {return true;};
  // il prossimo periodo in cui si ascolta, col programma che lo ha gia' visto cominciare
  auto listening = [this] {
      double const s = std::fmod (nbmDecodeClockMs () / 1000.0, 2.0 * m_TRperiod);
      return s > (m_txFirst ? m_TRperiod : 0.0) + 1.0 && s < (m_txFirst ? 2.0 : 1.0) * m_TRperiod - 2.0;
    };
  *steps << Step {now, [=] {
        nbmDropAlerts (true);
        m_config.set_my_station (QStringLiteral ("IC8TEM"), QStringLiteral ("JN70"));
        nbmProfApplyStation ();
        if (m_nbmMaAct && m_nbmMaAct->isChecked ()) m_nbmMaAct->setChecked (false);
        ui->actionQ65->trigger ();
      }}
         << Step {now, [=] {ui->sbTR->setValue (15);}}
         << Step {now, [=] {policy (AutoRespondPolicy::None);}}
         << Step {listening, [=] {cq ();}}   // a modo e periodo gia' cambiati: il cambio spegne la TX
         << Step {listening, [=] {
        check (QStringLiteral ("Q65, si chiama CQ"), m_mode == "Q65" && m_TRperiod == 15 && m_auto && m_ntx == 6 && selectedTxMessage ().startsWith ("CQ "));
        nbmDropAlerts (false);
        calls (QStringLiteral ("IC8TEM DK5EW JN48"));
        check (QStringLiteral ("«CQ: nessuno»: non risponde da solo"), m_auto && m_ntx == 6 && m_hisCall.isEmpty ());
        auto const * banner = findChild<QLabel *> (QStringLiteral ("nbmErrorBanner"));
        check (QStringLiteral ("«CQ: nessuno»: e lo dice nel riquadro"), banner && !banner->isHidden () && banner->text ().contains (QStringLiteral ("DK5EW")));
        nbmCqNoneTick ();
        check (QStringLiteral ("«CQ: nessuno»: e resta"), !banner->isHidden () && !m_nbmCqCallers.empty ());
        // voce 874: un altro avviso insieme: si contano
        nbmShowAlert (QStringLiteral ("prova-due"), nbm::alerts::Rank::Sdr, nbm::alerts::Kind::State, QStringLiteral ("Prova"), QStringLiteral ("due"));
        check (QStringLiteral ("due avvisi: «2» nel riquadro"), banner->text ().contains (tr ("%1 of %2").arg (1).arg (2)));
        nbmClearAlert (QStringLiteral ("prova-due"));
        auto_tx_mode (false);
        nbmCqNoneTick ();
        check (QStringLiteral ("TX fermata: l'avviso sparisce"), m_nbmCqCallers.empty () && banner->isHidden ());
        cq ();
        calls (QStringLiteral ("IC8TEM DK5EW JN48"));
        check (QStringLiteral ("di nuovo CQ e di nuovo chiama: torna"), !banner->isHidden ());
        policy (AutoRespondPolicy::First);
        nbmCqNoneTick ();
        check (QStringLiteral ("scelta cambiata: l'avviso sparisce"), banner->isHidden ());
        nbmDropAlerts (true);
        cq ();
      }}
         << Step {listening, [=] {
        calls (QStringLiteral ("IK0NHT DK5EW JN48"));
        check (QStringLiteral ("«CQ: primo»: chi chiama un altro non conta"), m_ntx == 6 && m_hisCall.isEmpty ());
        calls (QStringLiteral ("IC8TEM DK5EW JN48"));
        check (QStringLiteral ("«CQ: primo»: risponde da solo"), m_auto && m_hisCall == "DK5EW" && m_hisGrid == "JN48" && m_ntx == 2
               && selectedTxMessage ().startsWith ("DK5EW IC8TEM ") && m_nbmCqCallers.empty ());
        auto_sequence (line (QStringLiteral ("IC8TEM DK5EW R-12")), 25, 50);
        check (QStringLiteral ("al suo R+rapporto"), m_auto && m_ntx == 4);
      }};
  // voce 769: QSO arrivato al mio RR73, TX spenta dall'auto-sequenza come in guiUpdate
  auto closed = [this] (bool logged, double periodsAgo) {
      auto_tx_mode (false);
      m_nbmDone = {};
      ui->dxCallEntry->setText (QStringLiteral ("DK5EW"));
      ui->dxGridEntry->setText (QStringLiteral ("JN48"));
      genStdMsgs (QStringLiteral ("-10"));
      nbmQsoDoneFinalSent ({QStringLiteral ("DK5EW"), QStringLiteral ("IC8TEM"), QStringLiteral ("RR73")});
      m_nbmDone.startMs -= qint64 (periodsAgo * m_TRperiod * 1000.0);
      m_ntx = 6;
      ui->txrb6->setChecked (true);
      m_QSOProgress = CALLING;
      currentQsoCompletion ()->logState = logged ? QsoCompletion::LogState::Accepted : QsoCompletion::LogState::Pending;
    };
  auto empty = [this] {
      return ui->dxCallEntry->text ().isEmpty () && ui->dxGridEntry->text ().isEmpty () && ui->tx1->text ().isEmpty () && ui->tx2->text ().isEmpty ()
        && ui->tx3->text ().isEmpty () && ui->tx4->text ().isEmpty () && ui->tx5->currentText ().isEmpty () && ui->tx6->text ().startsWith ("CQ IC8TEM");
    };
  auto full = [this] {return m_hisCall == "DK5EW" && ui->tx4->text ().startsWith ("DK5EW IC8TEM RR");};
  *steps << Step {now, [=] {
        closed (false, 0);
        nbmQsoDoneHeard (QStringLiteral ("IC8TEM DK5EW 73"));
        nbmQsoDoneTick ();
        check (QStringLiteral ("73 ricevuto, finestra Log QSO aperta: resta"), full ());
        closed (true, 0);
        nbmQsoDoneTick ();
        check (QStringLiteral ("il mio RR73 e' appena partito: resta"), full ());
        nbmQsoDoneHeard (QStringLiteral ("IC8TEM DK5EW 73"));
        {
          QScopedValueRollback<bool> const onAir {m_transmitting, true};
          nbmQsoDoneTick ();
          check (QStringLiteral ("73 ricevuto col mio messaggio ancora in aria: resta"), full ());
        }
        nbmQsoDoneTick ();
        check (QStringLiteral ("73 ricevuto e QSO nel log: tutto vuoto, Tx6 resta"), empty () && !m_auto && m_ntx == 6);
        closed (true, 0);   // voce 788: il QSO entra nel log a CQ gia' in aria
        nbmQsoDoneHeard (QStringLiteral ("IC8TEM DK5EW 73"));
        {
          QScopedValueRollback<bool> const onAir {m_transmitting, true};
          QScopedValueRollback<bool> const enabled {m_auto, true};
          QScopedValueRollback<QString> const message {m_currentMessage, ui->tx6->text ()};
          nbmQsoDoneTick ();
          check (QStringLiteral ("73 ricevuto e CQ gia' in aria: tutto vuoto subito, il CQ va avanti"), empty () && m_auto && m_ntx == 6);
        }
        closed (true, 2.5);
        nbmQsoDoneHeard (QStringLiteral ("IC8TEM DK5EW R-12"));
        nbmQsoDoneTick ();
        check (QStringLiteral ("ripete R+rapporto: il messaggio finale si puo' ripetere"), full ());
        closed (true, 2.5);
        nbmQsoDoneTick ();
        check (QStringLiteral ("nessuna risposta per un periodo: tutto vuoto"), empty () && !m_auto);
        closed (true, 2.5);
        nbmClearAfterQsoAction ()->setChecked (false);
        nbmQsoDoneTick ();
        check (QStringLiteral ("scelta tolta: resta"), full ());
        nbmClearAfterQsoAction ()->setChecked (true);
        m_nbmDone = {};
      }};
  // voce 770: chiamavo CQ, QSO finito
  auto fromCq = [=] (bool wanted) {
      nbmCqAfterQsoAction ()->setChecked (wanted);
      cq ();
      m_nbmMaHalt = false;   // Abilita TX premuto dall'operatore
      nbmQsoDoneCqSent ();
      bool const run = m_nbmCqRun;
      auto_tx_mode (false);
      closed (true, 0);
      m_nbmDone.cq = run;    // closed () rifa' il segno da capo e la TX intanto si e' spenta
      nbmQsoDoneHeard (QStringLiteral ("IC8TEM DK5EW 73"));
    };
  *steps << Step {now, [=] {
        fromCq (false);
        nbmQsoDoneTick ();
        check (QStringLiteral ("«torna al CQ» spento, com'e' di serie: la TX resta spenta"), !m_auto && empty ());
        fromCq (true);
        nbmQsoDoneTick ();
        check (QStringLiteral ("«torna al CQ» acceso: Abilita TX sul CQ"), m_auto && m_ntx == 6 && selectedTxMessage ().startsWith ("CQ ") && empty ());
        fromCq (true);
        on_stopTxButton_clicked ();
        nbmQsoDoneTick ();
        check (QStringLiteral ("Halt TX dopo il QSO: la TX resta spenta"), !m_auto);
        fromCq (true);
        tx_watchdog (true);
        nbmQsoDoneTick ();
        check (QStringLiteral ("watchdog: la TX resta spenta"), !m_auto);
        tx_watchdog (false);
        fromCq (true);
        m_nbmCqRunDial += 20000;
        nbmQsoDoneTick ();
        check (QStringLiteral ("frequenza cambiata: la TX resta spenta"), !m_auto);
        nbmCqAfterQsoAction ()->setChecked (false);
        m_nbmDone = {};
      }};
  auto next = std::make_shared<std::function<void (int)>> ();
  auto waits = std::make_shared<int> (0);
  *next = [this, file, steps, next, st, waits, check] (int i) {
      // senza scheda audio la sicurezza «Audio fermo da 5 s» spegneva la TX a meta' prova, secondo il secondo di partenza (come voce 843)
      short sound[512];
      for (int k = 0; k < 512; ++k) sound[k] = k % 2 ? 1000 : -1000;
      nbmRxAudioSeen (sound, 512);
      if (i < steps->size ())
        {
          if ((nbmSpotSettling () || !steps->at (i).ready ()) && ++*waits < 600)
            {
              QTimer::singleShot (100, this, [next, i] {(*next) (i);});
              return;
            }
          if (*waits >= 600) check (QStringLiteral ("passo %1 mai pronto").arg (i), false);
          *waits = 0;
          steps->at (i).run ();
          QTimer::singleShot (1300, this, [next, i] {(*next) (i + 1);});
          return;
        }
      auto_tx_mode (false);
      nbm::writeCheckReport (file, st->lines, st->errors);
      QCoreApplication::exit (st->errors ? 1 : 0);
    };
  (*next) (0);
}
