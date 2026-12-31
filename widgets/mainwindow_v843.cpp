// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (30/12, voce 843, IZ0BTV: «in multianswer dopo qualche cq e risposta devo riabilitare la TX»). Prova nel
// programma vero, Multi Answer a uno slot in FT8.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "NbmCheckReport.hpp"
#include "Logger.hpp"
#include "Decoder/decodedtext.h"

#include <QAction>
#include <QDateTime>

#include <functional>
#include <memory>

// NBM_MATX_CHECK=<file> (ctest test_wsjtx_ma_tx): righe come le scrive il decoder, senza mai trasmettere (NBM_TEST_NO_TX).
// Scrive OK/ERRORE nel file ed esce con 1 se c'e' un errore
void MainWindow::nbmMaTxCheck (QString const& file)
{
  struct State {QStringList lines; int errors {0}; int period {0};};
  auto st = std::make_shared<State> ();
  auto check = [this, st] (QString const& what, bool ok) {
      if (!ok) ++st->errors;
      st->lines << (ok ? QStringLiteral ("OK     ") : QStringLiteral ("ERRORE ")) + what
        + QStringLiteral (": Abilita TX %1, Tx%2 «%3», DX «%4», bersaglio «%5», in coda %6, blocco %7, passo %8")
          .arg (m_auto ? "acceso" : "spento").arg (m_ntx).arg (selectedTxMessage (), ui->dxCallEntry->text (), m_nbmMaTarget)
          .arg (m_nbmMaQueue.size ()).arg (m_nbmMaHalt ? "si" : "no").arg (int (m_QSOProgress));
    };
  // una passata del decoder: prima la Multi Answer e poi l'auto-sequenza per ogni riga, poi nbmMaComplete
  auto const first = std::make_shared<bool> (false);   // voce 857: scelta automatica «First»
  auto pass = [this, st, first] (QStringList const& messages, bool final) {
      m_nbmDecodeFinalPass = final;
      for (auto const& m : messages)
        {
          DecodedText const d {QTime {12, 0}.addSecs (30 * st->period + 15).toString (QStringLiteral ("hhmmss"))
                               + QStringLiteral (" -10  0.2 1500 ~  ") + m.leftJustified (37)};
          nbmMaCollect (d);
          if (*first) tryAutomaticSelection (d);
          auto_sequence (d, 25, 50);
        }
      nbmMaComplete ();
      nbmMaTxOffNote ();
    };
  auto period = [st, pass] (QStringList const& messages) {++st->period; pass (messages, true);};
  // parte la mia TX: guiUpdate rifa' il messaggio come a inizio periodo, senza PTT
  auto send = [this] {m_restart = true; guiUpdate ();};
  auto heldOver = [this] {m_nbmMaHoldUntil = 0;};   // il periodo dell'RR73 e' passato
  auto cq = [this] {
      on_stopTxButton_clicked ();
      m_nbmMaQueue.clear ();
      m_nbmMaTarget.clear ();
      m_nbmMaLeft.clear ();
      m_nbmMaRecent.clear ();
      nbmMaForgetChosen ();
      m_nbmMaCqAfterQso = false;
      m_nbmMaHoldUntil = 0;
      clearDX ();
      ui->dxGridEntry->clear ();
      selectTx6Message ();
      ui->tx1->setEnabled (true);
      ui->TxFreqSpinBox->setValue (1500);
      ui->RxFreqSpinBox->setValue (1500);
      on_autoButton_clicked (true);
    };
  auto onCq = [this] {return m_auto && m_ntx == 6 && selectedTxMessage ().startsWith ("CQ ") && m_nbmMaTarget.isEmpty ();};
  auto steps = std::make_shared<QList<std::function<void ()>>> ();
  // un QSO intero fino al mio RR73 in aria
  auto qso = [=] (QString const& call, QString const& grid) {
      *steps << [=] {
          period ({QStringLiteral ("IC8TEM %1 %2").arg (call, grid)});
          check (call + QStringLiteral (" chiama: rispondo"), m_auto && m_ntx == 2 && m_nbmMaTarget == call);
          send ();
        }
             << [=] {
          period ({QStringLiteral ("IC8TEM %1 R-09").arg (call)});
          check (call + QStringLiteral (" manda R-09: RR73"), m_auto && m_ntx == 4);
          send ();
        }
             << [=] {check (call + QStringLiteral (": dopo l'RR73 la TX si spegne da sola"), !m_auto && !m_nbmMaHalt); heldOver ();};
    };
  auto backToCq = [=] (QString const& what) {
      *steps << [=] {period ({QStringLiteral ("CQ DL1ABC JO31")}); check (what, onCq ()); send ();};
    };

  *steps << [=] {
        nbmDropAlerts (true);
        m_config.set_my_station (QStringLiteral ("IC8TEM"), QStringLiteral ("JN70"));
        nbmProfApplyStation ();
        ui->actionFT8->trigger ();
      }
         << [=] {
        ui->cbAutoSeq->setChecked (true);
        if (m_nbmMaAct) m_nbmMaAct->setChecked (true);
        m_nbmMa.maxSlots = 1;
        m_nbmLogGuard.clear ();   // rilanciata entro 10 minuti
        m_nbmMa.skipWorked = false;
        m_nbmMa.autoLog = true;
        m_send_RR73 = true;   // il Tx4 di serie e' RRR
        m_settings->setValue ("NBM/AutoSeqRepeatsCq", false);
        cq ();
        check (QStringLiteral ("Multi Answer a uno slot, chiamo CQ"), m_nbmMaOn && nbmMaSlotsEffective () == 1 && onCq ());
        send ();
      };
  qso (QStringLiteral ("JR5MJS"), QStringLiteral ("PM74"));
  backToCq (QStringLiteral ("QSO finito: torno al CQ"));

  // l'RR73 non e' arrivato: ripete R-09, e lo si trova solo nella seconda passata, col CQ gia' scelto dalla prima
  auto again = [=] (QString const& call) {
      *steps << [=] {cq (); send ();};
      qso (call, QStringLiteral ("PM85"));
      *steps << [=] {
          ++st->period;
          pass ({QStringLiteral ("CQ DL1ABC JO31")}, false);
          check (QStringLiteral ("prima passata senza %1: CQ").arg (call), onCq ());
          pass ({QStringLiteral ("IC8TEM %1 R-09").arg (call)}, true);
          check (QStringLiteral ("seconda passata, %1 ripete R-09").arg (call), m_auto && m_ntx == 4);   // voce 857: anche saltando chi e' gia' nel log
          send ();
        };
    };
  auto const qsos = std::make_shared<int> (0);
  again (QStringLiteral ("JA9BXN"));
  *steps << [=] {*qsos = m_nbmMaQsos; heldOver ();};
  backToCq (QStringLiteral ("dopo l'RR73 ripetuto torno al CQ"));
  *steps << [=] {
        check (QStringLiteral ("l'RR73 ripetuto non conta un altro QSO"), m_nbmMaQsos == 2 && *qsos == 2);
        m_nbmMa.skipWorked = true;   // di serie: chi e' appena nel log non rientra in coda
      };
  // nominativo diverso a ogni lancio: il log di prova resta fra un lancio e l'altro, e chi c'e' gia' si salta
  auto const n = QDateTime::currentSecsSinceEpoch () / 7;
  again (QStringLiteral ("JA5") + QChar ('A' + int (n / 676 % 26)) + QChar ('A' + int (n / 26 % 26)) + QChar ('A' + int (n % 26)));
  *steps << [=] {heldOver ();};
  backToCq (QStringLiteral ("lo stesso saltando chi e' gia' nel log: torno al CQ"));
  *steps << [=] {m_nbmMa.skipWorked = false;};
  again (QStringLiteral ("JA6XYZ"));
  *steps << [=] {
        on_stopTxButton_clicked ();
        heldOver ();
        period ({QStringLiteral ("IC8TEM JR1AAA PM95")});
        check (QStringLiteral ("Arresta TX durante l'RR73 ripetuto: resta spenta"), !m_auto && m_nbmMaHalt);
        check (QStringLiteral ("causa nel registro: Arresta TX"), m_nbmMaTxOffNoted && m_nbmTxOffWhy.find ("Arresta TX") == 0);
      };

  // voce 857 (IZ0BTV, 1.17.0, 30/12 dalle 19:10:00: RR73 a EA5ASM, lui ripete R-11, RR73 di nuovo, lui 73): la TX restava
  // spenta. Con una passata sola non e' la MA a riprenderlo: la scelta automatica «First» (updateRespondTarget) riaccende la
  // TX prima dell'auto-sequenza, e la MA lo adotta col segno «torna al CQ» del primo RR73 ancora acceso
  for (int k = 0; k < 8; ++k)   // voce 857, da 4 in poi: scelta automatica «CQ:» spenta
    {
      bool const with73 = k % 2 == 0;
      QString const call = QStringLiteral ("EA5AS") + QChar ('M' + k);
      *steps << [=] {m_nbmMa.skipWorked = false; cq (); send ();};
      qso (call, QStringLiteral ("IM98"));
      *steps << [=] {
            m_nbmMa.skipWorked = k % 4 > 1;
            *qsos = m_nbmMaQsos;
            *first = k < 4;
            period ({QStringLiteral ("IC8TEM %1 R-09").arg (call)});
            *first = false;
            check (call + QStringLiteral (" ripete R-09: RR73 di nuovo"), m_auto && m_ntx == 4 && m_nbmMaTarget == call);
            send ();
          }
             << [=] {
            heldOver ();
            period ({with73 ? QStringLiteral ("IC8TEM %1 73").arg (call) : QStringLiteral ("CQ DL1ABC JO31")});
            check (call + (with73 ? QStringLiteral (" manda 73: torno al CQ") : QStringLiteral (" non si sente piu': torno al CQ"))
                   , onCq () && m_nbmMaQsos == *qsos);
            m_nbmMa.skipWorked = false;
            send ();
          };
    }

  // voce 857, revisione: la prima passata ha gia' preso DL1ABC, la seconda trova chi ripete R-09: in coda, non «gia' lavorato»
  *steps << [=] {m_nbmMa.skipWorked = false; cq (); send ();};
  qso (QStringLiteral ("EA5ATZ"), QStringLiteral ("IM98"));
  *steps << [=] {
        m_nbmMa.skipWorked = true;
        ++st->period;
        pass ({QStringLiteral ("IC8TEM DL1ABC JO31")}, false);
        check (QStringLiteral ("prima passata: rispondo a DL1ABC"), m_auto && m_nbmMaTarget == "DL1ABC");
        pass ({QStringLiteral ("IC8TEM EA5ATZ R-09")}, true);
        bool queued = false;
        for (auto const& e : m_nbmMaQueue) if (e.call == "EA5ATZ") queued = e.qso;
        check (QStringLiteral ("seconda passata: EA5ATZ che ripete R-09 resta in coda"), m_nbmMaTarget == "DL1ABC" && queued);
        m_nbmMa.skipWorked = false;
      };

  // due RR73 di fila a stazioni diverse: la seconda era a meta' QSO
  *steps << [=] {cq (); send ();};
  qso (QStringLiteral ("JA2ORW"), QStringLiteral ("PM85"));
  *steps << [=] {
        period ({QStringLiteral ("IC8TEM JH1HEJ R-12")});
        check (QStringLiteral ("JH1HEJ a meta' QSO: subito RR73"), m_auto && m_ntx == 4 && m_nbmMaTarget == "JH1HEJ");
        send ();
      }
         << [=] {
        check (QStringLiteral ("JH1HEJ nel log"), nbmMaRecentlyLogged (QStringLiteral ("JH1HEJ")));
        heldOver ();
      };
  backToCq (QStringLiteral ("dopo due RR73 di fila torno al CQ"));

  // il DX lavora un altro sulla mia frequenza (Tx1 saltato): torno al CQ, e anche dopo il QSO seguente
  *steps << [=] {cq (); ui->tx1->setEnabled (false); send ();}
         << [=] {
        period ({QStringLiteral ("IC8TEM JE1CCD PM95")});
        check (QStringLiteral ("JE1CCD chiama: rispondo"), m_auto && m_ntx == 2);
        send ();
      }
         << [=] {
        period ({QStringLiteral ("R6FY JE1CCD -07")});
        check (QStringLiteral ("JE1CCD lavora un altro: torno al CQ, senza blocco"), onCq () && !m_nbmMaHalt);
        send ();
      };
  qso (QStringLiteral ("JA9CHI"), QStringLiteral ("PM86"));
  backToCq (QStringLiteral ("QSO dopo il DX occupato: torno al CQ"));

  // sicurezze: dopo Arresta TX o il watchdog la TX resta spenta
  *steps << [=] {cq (); send ();};
  qso (QStringLiteral ("JA3OSA"), QStringLiteral ("PM74"));
  *steps << [=] {
        on_stopTxButton_clicked ();
        period ({QStringLiteral ("IC8TEM JA3OSA R-09"), QStringLiteral ("IC8TEM JR1AAA PM95")});
        check (QStringLiteral ("Arresta TX dopo l'RR73: resta spenta, anche se chiamano"), !m_auto && m_nbmMaHalt);
      }
         << [=] {
        cq ();
        on_autoButton_clicked (false);
        period ({QStringLiteral ("IC8TEM JR1AAA PM95")});
        check (QStringLiteral ("Abilita TX tolto: resta spenta"), !m_auto && m_nbmMaHalt);
      }
         << [=] {cq (); ui->tx1->setEnabled (false); send ();}
         << [=] {
        period ({QStringLiteral ("IC8TEM JE2XYZ PM95")});
        m_nbmMaChosen = QStringLiteral ("JE2XYZ");   // cliccato dall'operatore (voce 694)
        send ();
      }
         << [=] {
        period ({QStringLiteral ("R6FY JE2XYZ -07")});
        check (QStringLiteral ("stazione cliccata che lavora un altro: TX ferma"), !m_auto && m_nbmMaHalt);
        cq ();
        send ();
      };
  qso (QStringLiteral ("JA8XYZ"), QStringLiteral ("QN03"));
  *steps << [=] {
        m_nbmMaCqDial += 20000;   // come se la banda fosse cambiata dopo l'RR73
        period ({QStringLiteral ("CQ DL1ABC JO31")});
        check (QStringLiteral ("frequenza cambiata dopo il QSO: niente CQ da solo"), !m_auto);
      }
         << [=] {
        cq ();
        tx_watchdog (true);
        period ({QStringLiteral ("IC8TEM JR1AAA PM95")});
        check (QStringLiteral ("watchdog: resta spenta"), !m_auto && m_nbmMaHalt);
        tx_watchdog (false);
      };

  auto next = std::make_shared<std::function<void (int)>> ();
  *next = [this, file, steps, next, st] (int i) {
      if (i < steps->size ())
        {
          // senza scheda audio la sicurezza «Audio fermo da 5 s» (voce 495) spegnerebbe la TX a meta' prova
          short sound[512];
          for (int k = 0; k < 512; ++k) sound[k] = k % 2 ? 1000 : -1000;
          nbmRxAudioSeen (sound, 512);
          steps->at (i) ();
          QTimer::singleShot (700, this, [next, i] {(*next) (i + 1);});
          return;
        }
      on_stopTxButton_clicked ();
      nbm::writeCheckReport (file, st->lines, st->errors);
      QCoreApplication::exit (st->errors ? 1 : 0);
    };
  (*next) (0);
}
