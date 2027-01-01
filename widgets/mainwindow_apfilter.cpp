// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (5/12, filtro a priori): richiesta IC8TEM. Le decodifiche a priori (a1..a9, q1..q3) prima di essere
// mostrate devono essere confermate da PSKReporter (mittente attivo negli ultimi 5 minuti nella banda) o dalla
// ripetizione dello stesso messaggio in un periodo successivo; fino ad allora vanno solo in ALL.TXT e non
// arrivano ad Attivita' di banda, Frequenza Rx, auto-sequenza, Auto CQ, Multi Answer, elenchi dei DX sentiti e spot.
// Esenti: i messaggi del corrispondente del QSO in corso indirizzati a me. Voce di menu Vista «Benchmark a priori».
// Ogni decisione nel registro dettagliato (righe "AP-filtro").
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "widgets/NbmApBenchmark.hpp"
#include "widgets/NbmApPskQuery.hpp"

#include <QAction>
#include <QDateTime>
#include <QMenu>
#include <QTimer>

void MainWindow::nbmApFilterSetup ()
{
  if (m_nbmApf) return;
  m_nbmApf = new nbm::ApFilterService {&m_network_manager, m_settings, this, this};
  m_nbmApf->context = [this] {
      nbm::ApContext c;
      c.myCall = m_config.my_callsign ();
      c.dxCall = m_hisCall;
      // IC8TEM-Claude (5/12, filtro a priori, revisione): con Multi Answer i QSO in corso sono gli slot (e il
      // bersaglio): la risposta di uno slot decodificata a priori non si trattiene, altrimenti lo slot non avanza
      if (!m_nbmMaTarget.isEmpty ()) c.qsoCalls << m_nbmMaTarget;
      for (auto const& sl : m_nbmMaSlots)
        if (!sl.call.isEmpty ()) c.qsoCalls << sl.call;
      // IC8TEM-Claude (22/12, voce 588): anche chi ha un QSO in sospeso (il mio RR73 o 73 interrotto): la sua conferma lo chiude
      if (m_nbmTxSwitchPending.active ()) c.qsoCalls << m_nbmTxSwitchPending.call;
      c.qsoCalls << m_nbmTxSwitchOwed.bases ();
      // IC8TEM-Claude (23/12, voce 701): in Fox i QSO in corso sono quelli dei suoi slot. Il «R-12» di un Hound decodificato
      // a priori si tratteneva e la Fox lo riceveva solo quando lui lo ripeteva, 30 s dopo
      if (SpecOp::FOX == m_specOp) c.qsoCalls << m_foxQSO.keys () << m_foxQSOinProgress;
      c.bypass = ui->cbBypass->isChecked () && SpecOp::FOX != m_specOp;   // voce 646: in Fox a sinistra c'e' la coda di chi chiama
      c.showUnverified = SpecOp::FOX != m_specOp;   // voce 938: come sopra
      return c;
    };
  connect (m_nbmApf, &nbm::ApFilterService::released, this, [this] (nbm::ApEntry e, QString mark) {
      // voce 646: la riga che si vede per il Bypass arriva in mezzo al suo periodo: si scrive dopo quelle gia' lette, cosi'
      // sta sotto il separatore del periodo. Se intanto e' stata confermata, quella buona c'e' gia'
      // voce 938: lo stesso per la riga per me mostrata con [?]
      if (nbm::apHeldMark (mark))
        QTimer::singleShot (0, this, [this, e, mark] {
            auto const * const now = m_nbmApf->core ().entry (e.id);
            if (now && now->outcome == nbm::ApOutcome::Waiting) nbmApShowReleased (e, mark);
          });
      else nbmApShowReleased (e, mark);
    });
  connect (m_nbmApf, &nbm::ApFilterService::closed, this, [this] (quint64 id) {
      ui->decodedTextBrowser->nbmRemoveHeldRow (id);
      ui->decodedTextBrowser2->nbmRemoveHeldRow (id);
    });
  auto * act = new QAction {tr ("A-priori benchmark"), this};
  act->setObjectName (QStringLiteral ("nbmApBenchmarkAction"));
  act->setToolTip (tr ("Statistics of the a-priori decodes (a1…a9, q1…q3), doubtful decodes and the a-priori filter switch"));
  connect (act, &QAction::triggered, this, [this] {m_nbmApf->openWindow ();});
  ui->menuView->addSeparator ();
  ui->menuView->addAction (act);

  // prova (NBM_TEST_GUI + NBM_TEST_APBENCH=<png>): dati finti, finestra aperta e fotografata; alcune righe
  // confermate finte vanno in Attivita' di banda per vedere le marche
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_TEST_APBENCH"))
    {
      QTimer::singleShot (6000, this, [this] {
          m_nbmApf->fillTestData (QDateTime::currentMSecsSinceEpoch ());
          for (auto const& e : m_nbmApf->core ().listed ())
            {
              if (e.outcome == nbm::ApOutcome::ConfirmedRepeat) nbmApShowReleased (e, QStringLiteral ("[BIS]"));
              if (e.outcome == nbm::ApOutcome::ReleasedByHand) nbmApShowReleased (e, QStringLiteral ("[MAN]"));
            }
          m_nbmApf->openWindow ();
          QTimer::singleShot (1500, this, [this] {
              auto const png = qEnvironmentVariable ("NBM_TEST_APBENCH");
              bool const ok = m_nbmApf->grabWindow (png);
              LOG_INFO ("AP-filtro: prova NBM_TEST_APBENCH, finestra fotografata in " << png << (ok ? "" : " (ERRORE)"));
              for (auto const& l : ui->decodedTextBrowser->toPlainText ().split ('\n').mid (0, 6))
                LOG_INFO ("AP-filtro: prova NBM_TEST_APBENCH, Attivita' di banda: " << l);
            });
        });
    }
}

bool MainWindow::nbmApFilterHold (QString const& line, DecodedText const& dt, DecodeOperatingContext const& ctx, bool late)
{
  if (!m_nbmApf || ctx.diskData) return false;   // i file .wav riletti non passano dal filtro
  auto l = line;
  while (l.endsWith ('\n') || l.endsWith ('\r') || l.endsWith (' ')) l.chop (1);
  nbm::ApDecode d;
  d.line = l;
  d.tag = nbm::apTagOf (l);
  d.utc = l.section (' ', 0, 0, QString::SectionSkipEmpty);
  d.mode = ctx.mode;
  d.message = dt.message ();
  d.freq = dt.frequencyOffset ();
  d.snr = dt.snr ();
  // a7 e a8 non sono del multithread: hanno un conto loro, che la 895 non ha cambiato
  d.mtdFt8 = !late && ctx.mode == QLatin1String ("FT8") && ctx.multithreadFt8 && d.tag != QLatin1String ("a7") && d.tag != QLatin1String ("a8");
  d.periodS = qMax (1, int (ctx.trPeriod + 0.5));
  d.band = nbm::ApPskQuery::bandKey (ctx.periodFrequency, ctx.mode);
  return m_nbmApf->check (d, ctx.periodFrequency, late);
}

void MainWindow::nbmApShowReleased (nbm::ApEntry const& e, QString const& mark)
{
  bool const held = nbm::apHeldMark (mark);   // voci 646 e 938: ancora trattenuta, si vede solo per il Bypass o perche' manca l'elenco
  char const * const what = held ? "AP-filtro: trattenuta (in grigio)" : "AP-filtro: confermata";
  if (e.d.mode != m_mode)
    {
      LOG_INFO (what << " ma non mostrata, il modo e' cambiato: " << e.d.line.simplified ());
      return;
    }
  // la riga originale (ora del suo periodo, marca AP visibile) con la marca della conferma in fondo
  DecodedText const dt {e.d.line + QStringLiteral ("  ") + mark};
  // gli stessi filtri delle righe normali (lista nera/bianca, continenti, gia' lavorati, Filtri)
  // IC8TEM-Claude (22/12, voce 576): come le righe tardive (nbm::lineView). Prima una scelta «Nascondi» toglieva anche la
  // riga che chiama me: ora va in Frequenza RX, come nel percorso normale
  auto const view = nbmLineView (dt);
  if (view == nbm::LineView::Nowhere)
    {
      LOG_INFO (what << " ma nascosta dai filtri: " << e.d.line.simplified ());
      return;
    }
  if (view == nbm::LineView::RxFrequencyOnly)
    LOG_INFO (what << ", per me o del DX, nascosta dai filtri "
              << (nbmLateShowRight (dt) ? "solo in Attivita' di banda: " : "(Frequenza RX non la scrive): ") << e.d.line.simplified ());
  // IC8TEM-Claude (5/12, filtro a priori, revisione): ora e' mostrata: la fase tardiva non la ripresenta come nuova
  // voce 646: quella del Bypass no, la fase tardiva la deve poter confermare
  if (!held) nbmLateNoteDecode (e.d.message);
  // IC8TEM-Claude (17/12, voce 460, IC8TEM: «Filtrare davvero»): anche la riga AP confermata passa da «Solo CQ/73»,
  // come le righe normali (prima il valore di serie false la mostrava sempre)
  // voce 646: quella del Bypass e' grigia e porta il suo numero; la confermata prende il suo posto, con i colori giusti
  bool const right = nbmLateShowRight (dt) && !nbmRxFrequencyHides (dt, false, false, nbmLateRouting (dt).forUs);   // voce 561
  if (e.seen && !held)
    {
      bool const left = view == nbm::LineView::Everywhere && !nbmCqOnlyHides (dt);
      if (left) ui->decodedTextBrowser->nbmRemoveHeldRow (e.id);
      // a destra se ne va anche se intanto e' cambiata la frequenza RX: la confermata e' a sinistra
      if (left || right) ui->decodedTextBrowser2->nbmRemoveHeldRow (e.id);
    }
  if (nbmFoxQueueLeft () && !right) LOG_INFO (what << ", in Fox non si scrive nella coda di chi chiama: " << e.d.line.simplified ());
  for (auto * const pane : {ui->decodedTextBrowser, ui->decodedTextBrowser2}) pane->setNbmHeldRow (held ? e.id : 0);
  // voce 701: in Fox a sinistra c'e' la coda di chi chiama, la riga confermata non ci va (a destra vanno i rapporti dei Hound)
  if (view == nbm::LineView::Everywhere && !nbmFoxQueueLeft ())
    {
      if (!nbmCqOnlyHides (dt) && e.startsPeriod (QDateTime::currentMSecsSinceEpoch ()))
        ui->decodedTextBrowser->nbmPeriodLine (e.d.line, m_TRperiod);   // voce 597: come le tardive
      ui->decodedTextBrowser->displayDecodedText (dt, m_config.my_callsign (), m_mode, m_config.DXCC (),
                                                  m_logBook, m_currentBandPeriod, m_config.ppfx (), nbmCqOnlyFilters ());
    }
  if (right)
    ui->decodedTextBrowser2->displayDecodedText (dt, m_config.my_callsign (), m_mode, m_config.DXCC (),
                                                 m_logBook, nominalRxBand (), m_config.ppfx ());
  else
    {
      // voce 794: l'a priori confermata di un Ricercato, come le righe normali (quella del Bypass e' ancora dubbia)
      nbm::WantedCopy c;
      c.enabled = m_nbmWantedCopyRx;
      c.writtenLeft = view == nbm::LineView::Everywhere && !nbmFoxQueueLeft () && !nbmCqOnlyHides (dt);
      c.goesRight = nbmLateRouting (dt).displayRight;
      c.doubtful = held;
      nbmWantedToRight (c, dt, dt);
    }
  for (auto * const pane : {ui->decodedTextBrowser, ui->decodedTextBrowser2}) pane->setNbmHeldRow (0);
}
