// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM - voci 181-185 (10/12, IC8TEM: «ok apri sessione e compila»): cinque IDEE prese dal firmware
// sBITX di VU3EXH (FEATURES.md di github.com/vroOoms/sbitx-vu3exh). La licenza di quel repository non e' chiara:
// di la' si sono prese solo le idee, il codice qui e nelle funzioni pure (NbmTxGap.hpp, NbmMaLogic.hpp,
// NbmMissedCq.hpp, NbmSwrGuard.hpp, NbmCarrierMask.hpp) e' scritto da zero. La modalita' ROBO/HUNT (QSO senza
// operatore) NON e' stata presa: le condizioni di K1JT sul nome FT8 la vietano.
// Qui solo il collegamento con la finestra principale; le decisioni stanno nelle funzioni pure, provate nei test.
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QAction>
#include <QDateTime>
#include <QKeySequence>
#include <QMenu>
#include <QPushButton>
#include <QSettings>
#include <QStatusBar>
#include <QTimer>

#include "Logger.hpp"
#include "DecodeClassification.hpp"
#include "DecodedMessageReaction.hpp"
#include "Decoder/decodedtext.h"
#include "widgets/NbmMissedCqWindow.hpp"
#include "widgets/widegraph.h"

// ---------------------------------------------------------------------------------------------
// voce 182: andamento dell'SNR nella coda di Multi Answer e Caccia

qint64 MainWindow::nbmTrendPeriodNow () const
{
  auto const now = QDateTime::currentMSecsSinceEpoch ();
  return nbm::ma::periodIndex (now, int ((now / 1000) % 86400), m_TRperiod);
}

// ogni riga decodificata: SNR del mittente nel suo periodo. Solo con MA o Caccia accese e l'opzione accesa
// (PC vecchi: niente lavoro se non serve); memoria limitata dentro SnrTrend (4 passaggi, 1000 stazioni)
void MainWindow::nbmSnrTrendNote (DecodedText const& d)
{
  bool const wanted = (m_nbmMaOn && m_nbmMa.snrTrend && m_nbmMa.order != 2) || (m_nbmHuntOn && m_nbmHunt.snrTrend);
  if (!wanted)
    {
      if (m_nbmSnrTrend.size ()) m_nbmSnrTrend.clear ();
      return;
    }
  if (d.isLowConfidence () || m_TRperiod <= 0) return;
  // IC8TEM-Claude (11/12, voce 182, revisione): banda, modo o periodo nuovi: gli SNR vecchi non dicono piu' niente
  // (da FT4 a FT8 gli indici dei periodi si dimezzano e la pulizia si bloccava)
  auto const key = m_currentBandPeriod + QLatin1Char ('|') + m_mode + QLatin1Char ('|') + QString::number (m_TRperiod);
  if (key != m_nbmSnrTrendKey)
    {
      m_nbmSnrTrend.clear ();
      m_nbmSnrTrendKey = key;
    }
  QString call, grid;
  d.deCallAndGrid (call, grid);
  call = call.trimmed ().remove ('<').remove ('>');
  if (call.isEmpty ()) return;
  m_nbmSnrTrend.note (call, nbm::ma::periodIndex (QDateTime::currentMSecsSinceEpoch (), d.timeInSeconds (), m_TRperiod), d.snr ());
}

// bonus/malus in unita' del punteggio della coda MA: dB con «il piu' forte», km/50 con «novita' poi il piu'
// lontano»; niente con «in ordine di arrivo» (l'operatore ha scelto l'ordine d'arrivo)
int MainWindow::nbmMaTrendAdj (QString const& call) const
{
  if (!m_nbmMa.snrTrend || m_nbmMa.order == 2) return 0;
  return nbm::ma::trendAdjust (m_nbmSnrTrend.trend (call, nbmTrendPeriodNow ()), m_nbmMa.order == 0 ? 10 : 1);
}

void MainWindow::nbmMaTrendRefresh ()
{
  for (auto& e : m_nbmMaQueue)
    {
      int const adj = nbmMaTrendAdj (e.call);
      if (adj != e.trendAdj)
        LOG_INFO ("MULTI ANSWER andamento SNR " << e.call.toStdString () << ": " << (adj > 0 ? "sale" : adj < 0 ? "cala" : "stabile")
                  << " (" << adj << " sul punteggio " << e.score << ")");
      e.trendAdj = adj;
    }
}

// ---------------------------------------------------------------------------------------------
// voce 183: «CQ persi» (Accessori › Finestre). La finestra si crea al primo uso e raccoglie solo mentre e' aperta.

void MainWindow::nbmMissedCqOpen ()
{
  if (!m_nbmMissedCq)
    {
      m_nbmMissedCq = new nbm::MissedCqWindow {this};
      connect (m_nbmMissedCq.data (), &nbm::MissedCqWindow::callRequested, this, [this] (QString const& line, QString const& mode, QString const& band) {
          // stesso modo della riga, come il doppio clic su una riga vecchia dell'Attivita' di banda
          if (mode != m_mode)
            {
              statusBar ()->showMessage (tr ("Missed CQs: that CQ was heard in %1, now the mode is %2").arg (mode, m_mode), 5000);
              return;
            }
          // IC8TEM-Claude (11/12, voce 183, revisione): anche la banda (la finestra la mostra; il DX e il messaggio
          // verrebbero preparati come se la stazione fosse sulla banda di adesso)
          if (band != m_currentBandPeriod)
            {
              statusBar ()->showMessage (tr ("Missed CQs: that CQ was heard on %1, now the band is %2").arg (band, m_currentBandPeriod), 5000);
              return;
            }
          DecodedText const d {line};
          QString call, grid;
          d.deCallAndGrid (call, grid);
          LOG_INFO ("CQ PERSI: doppio clic dell'operatore su " << call.toStdString () << ", lo chiamo come dalla riga decodificata");
          nbmRepeatReset ();
          handleDecodeSelection (line, Qt::NoModifier, DecodedMessageReaction::SelectionOrigin::ManualLeftPane, call);
        });
      LOG_INFO ("CQ PERSI: finestra aperta (raccoglie solo mentre e' aperta, al massimo " << nbm::missedcq::kMaxEntries << " voci)");
    }
  m_nbmMissedCq->show ();
  m_nbmMissedCq->raise ();
  m_nbmMissedCq->activateWindow ();
}

void MainWindow::nbmMissedCqNote (DecodedText const& d)
{
  // solo a finestra aperta (qui e non in mainwindow.cpp, dove la classe della finestra non e' completa)
  if (!m_nbmMissedCq || !m_nbmMissedCq->isVisible () || d.isLowConfidence ()) return;
  auto const msg = d.message ().trimmed ();
  if (!msg.startsWith (QStringLiteral ("CQ "))) return;
  auto const facts = classifyDecode (d, m_mode, m_currentBandPeriod, m_logBook, &m_config.lotw_users ());
  if (facts.sender.isEmpty () || facts.sender == m_config.my_callsign ()) return;
  bool const worked = facts.workedOnBand && facts.workedOnBand->call;
  m_nbmMissedCq->noteCq (facts.sender, m_currentBandPeriod, m_mode, d.snr (), d.string (), worked);
}

void MainWindow::nbmMissedCqLogged (QString const& call, QString const& band)
{
  if (m_nbmMissedCq) m_nbmMissedCq->noteWorked (call, band);
}

// ---------------------------------------------------------------------------------------------
// voce 184: protezione SWR. La decisione e' in stopForHighSWR (mainwindow.cpp) con nbm::SwrGuard; qui il timer che
// ricontrolla allo scadere dei secondi quando la radio non manda letture nuove (Hamlib manda solo i cambiamenti).

void MainWindow::nbmSwrGuardArm (int holdMs)
{
  if (!m_nbmSwrGuard.high () || holdMs <= 0)
    {
      if (m_nbmSwrTimer) m_nbmSwrTimer->stop ();
      return;
    }
  if (!m_nbmSwrTimer)
    {
      m_nbmSwrTimer = new QTimer {this};
      m_nbmSwrTimer->setSingleShot (true);
      connect (m_nbmSwrTimer, &QTimer::timeout, this, [this] {
          // stesso controllo con l'ultimo stato della radio; non e' una lettura nuova
          if (stopForHighSWR (m_rigState, false)) showHighSWRWarning (m_rigState.swr ());
        });
    }
  if (m_nbmSwrTimer->isActive ()) return;   // gia' in attesa: il tempo conta dalla prima lettura alta
  auto const wait = m_nbmSwrGuard.pendingMs (nbm::SwrGuard::monoMs (), holdMs);
  m_nbmSwrTimer->start (int (qBound<qint64> (0, wait, 10000)) + 20);
}

// ---------------------------------------------------------------------------------------------
// voce 181: TX nel buco libero. Solo a richiesta dell'operatore (pulsante ◀▶ accanto a ▲▼, Strumenti, Ctrl+Maiusc+T):
// mai da sola, e mai cambia altro che la casella della frequenza TX (come ▲).

void MainWindow::nbmTxGapNote (DecodedText const& d)
{
  if (!nbm::txgap::signalWidthHz (m_mode)) return;
  // banda o modo nuovi: le frequenze vecchie non dicono piu' niente
  auto const key = m_currentBandPeriod + '|' + m_mode;
  if (key != m_nbmTxGapBand)
    {
      m_nbmTxGap.clear ();
      m_nbmTxGapBand = key;
    }
  m_nbmTxGap.add (d.string ().left (6).trimmed (), d.frequencyOffset ());
}

void MainWindow::nbmTxGapUpdateButton ()
{
  bool const ok = nbm::txgap::signalWidthHz (m_mode) > 0 && SpecOp::FOX != m_specOp;
  if (m_nbmTxGapBtn) m_nbmTxGapBtn->setVisible (ok && !ui->pbR2T->isHidden ());
  if (m_nbmTxGapAct) m_nbmTxGapAct->setEnabled (ok);
}

void MainWindow::nbmTxGapApply ()
{
  // IC8TEM-Claude (11/12, voce 181, revisione): non durante la TX ne' con la casella TX bloccata (split senza
  // correzioni): in simplex il segnale salterebbe di frequenza a meta' trasmissione
  if (m_transmitting || !ui->TxFreqSpinBox->isEnabled ())
    {
      statusBar ()->showMessage (tr ("TX in the free gap: not while transmitting"), 5000);
      return;
    }
  int const width = nbm::txgap::signalWidthHz (m_mode);
  if (!width || SpecOp::FOX == m_specOp)
    {
      statusBar ()->showMessage (tr ("TX in the free gap: only in FT8 and FT4 (not as Fox)"), 5000);
      return;
    }
  if (!m_nbmTxGap.periods ())
    {
      statusBar ()->showMessage (tr ("TX in the free gap: no decodes yet on this band"), 5000);
      return;
    }
  // Hound: si chiama il Fox sopra i 1000 Hz
  int const lo = SpecOp::HOUND == m_specOp ? 1000 : nbm::txgap::kLowHz;
  int const cur = ui->TxFreqSpinBox->value ();
  auto const p = nbm::txgap::pickFreeGap (m_nbmTxGap.offsets (), width, cur, lo, nbm::txgap::kHighHz);
  if (!p.ok)
    {
      LOG_INFO ("TX NEL BUCO LIBERO: nessun tratto libero largo almeno " << width << " Hz, la TX resta a " << cur << " Hz");
      statusBar ()->showMessage (tr ("TX in the free gap: no free gap of at least %1 Hz, Tx stays at %2 Hz").arg (width).arg (cur), 5000);
      return;
    }
  LOG_INFO ("TX NEL BUCO LIBERO (richiesta dell'operatore): TX da " << cur << " a " << p.txHz << " Hz, buco "
            << p.gapLo << "-" << p.gapHi << " Hz, " << m_nbmTxGap.offsets ().size () << " decodifiche in " << m_nbmTxGap.periods () << " periodi");
  ui->TxFreqSpinBox->setValue (p.txHz);
  statusBar ()->showMessage (tr ("Tx %1 Hz: middle of the free gap %2-%3 Hz (decodes of the last %4 periods)")
                             .arg (p.txHz).arg (p.gapLo).arg (p.gapHi).arg (m_nbmTxGap.periods ()), 6000);
}

// ---------------------------------------------------------------------------------------------
// voce 185: maschera delle portanti fisse (Vista › Aspetto › Disegno della cascata), spenta di serie

void MainWindow::nbmCarrierMaskSet (bool on)
{
  m_settings->setValue ("NBM/CarrierMask", on);
  auto * plot = m_wideGraph ? m_wideGraph->nbmPlotter () : nullptr;
  if (!plot) return;
  if (on && !plot->nbmCarrierMaskOn ())
    {
      m_nbmCarrierMaskSaved = m_settings->value ("NBM/CarrierMaskScores").toString ();
      plot->nbmCarrierMask ().restore (m_nbmCarrierMaskSaved);
      LOG_INFO ("MASCHERA PORTANTI accesa: " << plot->nbmCarrierMask ().maskedCount () << " tratti da 4 Hz gia' mascherati dall'avvio precedente");
    }
  if (!on && plot->nbmCarrierMaskOn ())
    {
      nbmCarrierMaskSave (true);
      LOG_INFO ("MASCHERA PORTANTI spenta");
    }
  plot->nbmSetCarrierMask (on);
  if (on)
    {
      if (!m_nbmCarrierMaskTimer)
        {
          m_nbmCarrierMaskTimer = new QTimer {this};
          connect (m_nbmCarrierMaskTimer, &QTimer::timeout, this, [this] {nbmCarrierMaskSave (false);});
        }
      m_nbmCarrierMaskTimer->start (60000);   // salvataggio ogni minuto, solo se e' cambiata
    }
  else if (m_nbmCarrierMaskTimer) m_nbmCarrierMaskTimer->stop ();
}

void MainWindow::nbmCarrierMaskSave (bool log)
{
  auto * plot = m_wideGraph ? m_wideGraph->nbmPlotter () : nullptr;
  if (!plot || !plot->nbmCarrierMaskOn ()) return;
  auto const st = plot->nbmCarrierMask ().save ();
  bool const changed = st != m_nbmCarrierMaskSaved;
  if (changed)
    {
      m_settings->setValue ("NBM/CarrierMaskScores", st);
      m_nbmCarrierMaskSaved = st;
    }
  if (log || changed)
    {
      qint64 lines = 0, ns = 0;
      plot->nbmTakeMaskCost (&lines, &ns);
      LOG_INFO ("MASCHERA PORTANTI: " << plot->nbmCarrierMask ().maskedCount () << " tratti da 4 Hz mascherati; costo "
                << (lines ? QString::number (ns / 1000.0 / lines, 'f', 1).toStdString () : std::string {"-"})
                << " us per riga (" << lines << " righe)");
    }
}

// ---------------------------------------------------------------------------------------------

void MainWindow::nbmSbitxSetup ()
{
  // voce 181: TX nel buco libero
  m_nbmTxGapAct = new QAction {tr ("TX in the widest free gap"), this};
  m_nbmTxGapAct->setObjectName (QStringLiteral ("nbmActTxGap"));
  m_nbmTxGapAct->setShortcut (QKeySequence {QStringLiteral ("Ctrl+Shift+T")});
  m_nbmTxGapAct->setToolTip (tr ("Moves the Tx frequency to the middle of the widest free stretch between 250 and 2950 Hz, "
                                 "looking at the decodes of the last 4 periods (FT8, FT4). Only when you ask: never by itself."));
  connect (m_nbmTxGapAct, &QAction::triggered, this, &MainWindow::nbmTxGapApply);
  addAction (m_nbmTxGapAct);   // la scorciatoia vale anche con la barra dei menu nascosta
  ui->menuTools->addAction (m_nbmTxGapAct);
  // 11/12, prova a vista: «↔» non c'e' nel carattere dell'interfaccia (usciva un trattino); ◀▶ e' nello stesso
  // blocco di ▲▼ e si vede
  m_nbmTxGapBtn = new QPushButton {QStringLiteral ("◀▶"), ui->pbT2R->parentWidget ()};
  m_nbmTxGapBtn->setObjectName (QStringLiteral ("nbmTxGapButton"));
  m_nbmTxGapBtn->setSizePolicy (ui->pbT2R->sizePolicy ());
  m_nbmTxGapBtn->setMinimumSize (ui->pbT2R->minimumSize ());
  m_nbmTxGapBtn->setMaximumSize (ui->pbT2R->maximumSize ());
  m_nbmTxGapBtn->setMaximumWidth (50);   // due simboli: con i 35 px di ▼ si vedeva solo «||»
  m_nbmTxGapBtn->setToolTip (tr ("Tx in the widest free gap (Ctrl+Shift+T)"));
  m_nbmTxGapBtn->setAccessibleName (tr ("Tx in the widest free gap"));
  m_nbmTxGapBtn->setFocusPolicy (Qt::NoFocus);
  connect (m_nbmTxGapBtn, &QPushButton::clicked, this, &MainWindow::nbmTxGapApply);
  ui->horizontalLayout_4->addWidget (m_nbmTxGapBtn);
  nbmTxGapUpdateButton ();

  // voce 183: CQ persi (Accessori › Finestre)
  {
    auto * a = new QAction {tr ("Missed CQs…"), this};
    a->setObjectName (QStringLiteral ("nbmActMissedCq"));
    a->setToolTip (tr ("Who called CQ and is not in the log on that band: call, band, last SNR, times heard, how long ago. "
                       "Collects only while the window is open."));
    connect (a, &QAction::triggered, this, &MainWindow::nbmMissedCqOpen);
    if (m_nbmWinMenu) m_nbmWinMenu->addAction (a);
    else ui->menuView->addAction (a);
  }

  // voce 184: il menu Strumenti › Ferma la TX sopra ROS segue la soglia scelta anche nelle Impostazioni
  if (auto * swr = findChild<QMenu *> (QStringLiteral ("nbmMenuSwr")))
    connect (swr, &QMenu::aboutToShow, this, [this, swr] {
        auto const cur = QString::number (m_settings->value ("NBM/SwrLimit", 250).toUInt () / 100., 'f', 1);
        bool listed = false;
        for (auto * a : swr->actions ())
          if (a->isCheckable ()) {a->setChecked (a->text () == cur); listed = listed || a->text () == cur;}
        // IC8TEM-Claude (20/12, voce 526): una soglia scelta nelle Impostazioni fuori elenco (es. 1.8) non lascia il menu
        // senza risposta: la nota dice la soglia vera e dove si cambia
        if (auto * note = swr->findChild<QAction *> (QStringLiteral ("nbmActSwrNote")))
          note->setText (listed ? tr ("(off on bands with a transverter; needs Settings › Radio › check SWR)")
                                : tr ("Now %1, set in Settings › Radio (off on bands with a transverter)").arg (cur));
      });

  // voce 185: maschera delle portanti fisse, spenta di serie
  {
    m_nbmCarrierMaskAct = new QAction {tr ("Hide fixed carriers (learned mask)"), this};
    m_nbmCarrierMaskAct->setObjectName (QStringLiteral ("nbmActCarrierMask"));
    m_nbmCarrierMaskAct->setCheckable (true);
    m_nbmCarrierMaskAct->setToolTip (tr ("Learns the audio frequencies with a fixed carrier (it stays when you change the radio frequency) "
                                         "and draws them at the noise level in the waterfall. Only the drawing: the decoders get the audio unchanged. "
                                         "The mask turns off by itself when the carrier goes away and is kept between starts."));
    m_nbmCarrierMaskAct->setChecked (m_settings->value ("NBM/CarrierMask", false).toBool ());
    connect (m_nbmCarrierMaskAct, &QAction::toggled, this, &MainWindow::nbmCarrierMaskSet);
    if (auto * wf = findChild<QMenu *> (QStringLiteral ("nbmMenuWfDraw"))) {wf->addSeparator (); wf->addAction (m_nbmCarrierMaskAct);}
    else ui->menuView->addAction (m_nbmCarrierMaskAct);
    if (m_nbmCarrierMaskAct->isChecked ()) nbmCarrierMaskSet (true);
  }
}
