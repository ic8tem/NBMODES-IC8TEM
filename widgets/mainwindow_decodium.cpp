// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voci 230-237 (11/12, IC8TEM: «235 236 237 233 234 232 231 230, procedi»): idee da Decodium 4.0
// Core Shannon di IU8LMC (GPLv3), studio in memoria/studio-decodium.md. Collegamento alla finestra principale;
// la logica pura e' in widgets/NbmDecodiumIdeas.hpp (test_nbm_decodium).
//  230 taratura automatica dell'ALC col Tune (Strumenti), 231 Vol RX automatico e avviso di ingresso saturo,
//  232 priorita' dei processi, 234 storico delle decodifiche (File), 235 DXpedition in corso da DXCAL/NG3K,
//  236 destinatari UDP in piu', 237 RR73 ripetuto al corrispondente debole.
//  (233, «Cerca nelle impostazioni», e' tutta in Configuration: widgets/NbmSettingsSearch.*)
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QDir>
#include <QFile>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSet>
#include <QSettings>
#include <QSlider>
#include <QStandardPaths>
#include <QScopedValueRollback>
#include <QTimer>

#ifdef Q_OS_WIN
#include <windows.h>
#include <tlhelp32.h>
#endif

#include "Audio/RxGain.hpp"
#include "Logger.hpp"
#include "Network/MessageClient.hpp"
#include "Radio.hpp"
#include "logbook/NbmLists.hpp"
#include "widgets/NbmDecodeHistory.hpp"
#include "widgets/NbmDecodiumIdeas.hpp"

extern qint32 g_iptt;   // widgets/mainwindow.cpp (PTT acceso)
extern bool blocked;   // widgets/mainwindow.cpp (log appena accettato: 50 ms)

namespace
{
  QString const kDxcalUrl {QStringLiteral ("https://www.danplanet.com/dxcal.ics")};   // DXCAL di KK7DS, da NG3K ADXO
  QString const kDxcalFile {QStringLiteral ("dxcal.ics")};
}

void MainWindow::nbmDecodiumSetup ()
{
  // 230: Strumenti › Taratura dell'ALC col Tune
  {
    auto * act = new QAction {tr ("Calibrate ALC with Tune…"), this};
    act->setObjectName (QStringLiteral ("nbmActAlcCal"));
    act->setToolTip (tr ("Transmits a carrier (Tune) for at most 25 s and moves Vol TX until the radio's ALC reads the "
                         "target of Settings › Extras. Needs a radio that reports the ALC via CAT."));
    connect (act, &QAction::triggered, this, [this] {nbmAlcCalStart ();});
    ui->menuTools->addAction (act);
    m_nbmAlcCalTimer = new QTimer {this};
    m_nbmAlcCalTimer->setInterval (500);
    connect (m_nbmAlcCalTimer, &QTimer::timeout, this, [this] {
        if (!m_nbmAlcCal.active) {m_nbmAlcCalTimer->stop (); return;}
        if (!m_tune) {nbmAlcCalFinish (-1); return;}   // Tune fermato dall'operatore o dal watchdog
        auto const r = nbm::alccal::tick (m_nbmAlcCal, m_nbmAlcCalParams, QDateTime::currentMSecsSinceEpoch ());
        if (r != nbm::alccal::Result::Running) {nbmAlcCalFinish (int (r)); return;}
        nbmAlcCalProcess ();   // revisione: l'ultima lettura vale anche se la radio non manda stati nuovi
      });
  }

  // 234: File › Storico delle decodifiche
  {
    auto * act = new QAction {tr ("Decode history (ALL.TXT)…"), this};
    act->setObjectName (QStringLiteral ("nbmActDecodeHistory"));
    act->setToolTip (tr ("Search the decodes saved in ALL.TXT by callsign, band, mode and UTC dates"));
    connect (act, &QAction::triggered, this, [this] {
        auto * dlg = new nbm::DecodeHistoryDialog {m_config.writeable_data_dir ().absolutePath (), this};
        auto const dx = ui->dxCallEntry->text ().trimmed ();
        if (!dx.isEmpty ()) dlg->setCall (Radio::base_callsign (dx));
        dlg->show ();
      });
    ui->menuFile->insertAction (ui->menuFile->actions ().value (2), act);
  }

  // 232: priorita' controllata ogni 10 s (il decoder puo' ripartire con un pid nuovo)
  m_nbmPrioTimer = new QTimer {this};
  m_nbmPrioTimer->setInterval (10000);
  connect (m_nbmPrioTimer, &QTimer::timeout, this, &MainWindow::nbmPriorityApply);

  connect (&m_config, &Configuration::extras_changed, this, &MainWindow::nbmDecodiumApply);
  nbmDecodiumApply ();
  nbmDxcalApply ();   // 235: dal file salvato l'ultima volta, senza rete
}

// opzioni della scheda «Varie», all'avvio e a ogni OK delle Impostazioni
void MainWindow::nbmDecodiumApply ()
{
  // 232
  bool const prio = m_settings->value ("NBM/ProcPriority", false).toBool ();
  if (prio) m_nbmPrioTimer->start (); else m_nbmPrioTimer->stop ();
  nbmPriorityApply ();
  // 231
  m_nbmRxAutoOn = m_settings->value ("NBM/RxAutoLevel", false).toBool ();
  m_nbmRxClipOn = m_settings->value ("NBM/RxClipWarn", true).toBool ();
  if (!m_nbmRxAutoOn) nbm::tciagc::reset (m_nbmRxAuto);
  // 230
  m_nbmAlcCalParams.targetPct = qBound (5, m_settings->value ("NBM/AlcTarget", 20).toInt (), 25);
  // 236
  QStringList bad;
  QList<QPair<QString, quint16>> dests;
  for (auto const& d : nbm::udpx::parse (m_settings->value ("NBM/UdpExtra").toString (), 3, &bad))
    dests << qMakePair (d.host, d.port);
  m_messageClient->set_extra_destinations (dests);
  // 237
  m_nbmWeakRr73Params.enabled = m_settings->value ("NBM/WeakRr73", false).toBool ();
  m_nbmWeakRr73Params.snrDb = qBound (-24, m_settings->value ("NBM/WeakRr73Snr", -17).toInt (), -10);
  m_nbmWeakRr73Params.extra = qBound (1, m_settings->value ("NBM/WeakRr73Extra", 1).toInt (), 3);
  if (!m_nbmWeakRr73Params.enabled) nbmWeakRr73Reset ("opzione spenta");
  LOG_INFO ("Varie (voci 230-237): priorita' " << (prio ? "alta" : "normale") << ", Vol RX automatico "
            << (m_nbmRxAutoOn ? "acceso" : "spento") << ", avviso saturazione " << (m_nbmRxClipOn ? "acceso" : "spento")
            << ", ALC voluto " << m_nbmAlcCalParams.targetPct << " %, UDP in piu' " << dests.size ()
            << (bad.isEmpty () ? "" : " (alcuni scartati)") << ", RR73 ai deboli "
            << (m_nbmWeakRr73Params.enabled ? "acceso" : "spento") << " (" << m_nbmWeakRr73Params.snrDb << " dB, +"
            << m_nbmWeakRr73Params.extra << ")");
}

// ---------------------------------------------------------------- 232 priorita'
void MainWindow::nbmPriorityApply ()
{
  bool const on = m_settings->value ("NBM/ProcPriority", false).toBool ();
  if (!on && !m_nbmPrioWasOn) return;   // mai acceso: niente da rimettere a posto
#ifdef Q_OS_WIN
  DWORD const mainClass = on ? ABOVE_NORMAL_PRIORITY_CLASS : NORMAL_PRIORITY_CLASS;
  DWORD const lateClass = on ? BELOW_NORMAL_PRIORITY_CLASS : NORMAL_PRIORITY_CLASS;
  SetPriorityClass (GetCurrentProcess (), mainClass);
  QSet<DWORD> late;   // fase tardiva (beta8/MSHV e Decodium): sotto il normale, la decodifica del periodo viene prima
  for (QProcess * p : {m_nbmLateProc.data (), m_nbmLateDecProc.data ()})
    if (p && p->state () != QProcess::NotRunning) late.insert (DWORD (p->processId ()));
  int changed = 0;
  HANDLE snap = CreateToolhelp32Snapshot (TH32CS_SNAPPROCESS, 0);
  if (snap != INVALID_HANDLE_VALUE)
    {
      PROCESSENTRY32W pe;
      pe.dwSize = sizeof pe;
      DWORD const me = GetCurrentProcessId ();
      if (Process32FirstW (snap, &pe))
        do
          {
            if (pe.th32ParentProcessID != me) continue;
            auto const name = QString::fromWCharArray (pe.szExeFile).toLower ();
            DWORD cls;
            if (late.contains (pe.th32ProcessID)) cls = lateClass;
            else if (name == QLatin1String ("jt9.exe") || name.startsWith (QLatin1String ("nbmodes-decoder"))
                     || name.startsWith (QLatin1String ("nbmodes-wsprd")) || name == QLatin1String ("wsprd.exe"))
              cls = mainClass;
            else continue;
            if (HANDLE h = OpenProcess (PROCESS_SET_INFORMATION | PROCESS_QUERY_INFORMATION, FALSE, pe.th32ProcessID))
              {
                if (GetPriorityClass (h) != cls && SetPriorityClass (h, cls)) ++changed;
                CloseHandle (h);
              }
          }
        while (Process32NextW (snap, &pe));
      CloseHandle (snap);
    }
  if (changed || on != m_nbmPrioWasOn)
    LOG_INFO ("Priorita' (voce 232): NBMODES e decoder " << (on ? "sopra il normale" : "normali") << ", fase tardiva "
              << (on ? "sotto il normale" : "normale") << ", processi cambiati " << changed);
#endif
  m_nbmPrioWasOn = on;
}

// revisione: la fase tardiva parte a ogni periodo e vive pochi secondi (il timer di 10 s non la vedeva): sotto il
// normale subito dopo start ()
void MainWindow::nbmPriorityLateChild (QProcess * p)
{
#ifdef Q_OS_WIN
  if (!p || !m_settings->value ("NBM/ProcPriority", false).toBool ()) return;
  auto const pid = DWORD (p->processId ());
  if (!pid) return;
  if (HANDLE h = OpenProcess (PROCESS_SET_INFORMATION, FALSE, pid))
    {
      SetPriorityClass (h, BELOW_NORMAL_PRIORITY_CLASS);
      CloseHandle (h);
    }
#else
  Q_UNUSED (p);
#endif
}

// ---------------------------------------------------------------- 231 Vol RX automatico e ingresso saturo
// chiamata a ogni mezzo simbolo da dataSink, accanto all'AGC TCI (voce 91), con lo stesso regolatore lento
void MainWindow::nbmRxAutoFeed (float db, float peakDb)
{
  bool const tx = m_transmitting || m_tune || g_iptt == 1;
  if (tx) m_nbmRxPeriodTx = true;
  if (m_ihsym < m_nbmRxAutoIhsym)   // m_ihsym riparte: e' finito un periodo
    {
      auto const now = QDateTime::currentMSecsSinceEpoch ();
      // revisione: dopo MSK144/JTTY (qui non si passa) il conto conteneva tutta la sessione: vale solo se la fine
      // del periodo precedente e' recente
      bool const fresh = m_nbmRxPeriodEndMs >= 0 && now - m_nbmRxPeriodEndMs < qint64 (m_TRperiod * 1500.) + 2000;
      m_nbmRxPeriodEndMs = now;
      int const counted = nbm::g_rx_clip.exchange (0, std::memory_order_relaxed);
      int const clipped = fresh ? counted : 0;
      bool const transmitted = m_nbmRxPeriodTx;
      m_nbmRxPeriodTx = tx;
      if (m_nbmRxClipOn && !m_diskData && nbm::rxclip::endPeriod (m_nbmRxClip, nbm::rxclip::Params {}, clipped, transmitted, now))
        {
          showStatusMessage (tr ("Sound card input saturated (%1 samples at full scale): lower the USB/AF level of the "
                                 "radio or the Windows recording level").arg (clipped));
          LOG_INFO ("INGRESSO SATURO (voce 231): " << clipped << " campioni a fondo scala nel periodo");
        }
      // NbmMockup non e' completa qui: il cursore del guadagno RX si cerca per nome (una volta a periodo)
      QSlider * slider = m_nbmMock ? findChild<QSlider *> (QStringLiteral ("nbmRxGainSlider")) : nullptr;
      bool const enabled = m_nbmRxAutoOn && slider && !m_config.tci_auto_agc () && !m_diskData;
      int const step = nbm::tciagc::endPeriod (m_nbmRxAuto, nbm::tciagc::Params {}, enabled);
      if (step && slider)
        {
          int const cur = slider->value ();
          int const v = nbm::tciagc::applyStep (cur, step, slider->minimum (), slider->maximum ());
          if (v != cur)
            {
              slider->setValue (v);   // stesso percorso del cursore: guadagno e NBM/RxGainDb
              LOG_INFO ("Vol RX automatico (voce 231): livello medio fuori fascia, " << cur << " -> " << v << " dB");
            }
        }
    }
  m_nbmRxAutoIhsym = m_ihsym;
  if (m_nbmRxAutoOn) nbm::tciagc::feed (m_nbmRxAuto, db, peakDb, tx);
}

// ---------------------------------------------------------------- 230 taratura dell'ALC
void MainWindow::nbmAlcCalStart ()
{
  if (m_nbmAlcCal.active) {nbmAlcCalFinish (-1); return;}
  auto info = [this] (QString const& t) {QMessageBox::information (this, tr ("ALC calibration"), t);};
  if (!m_config.is_transceiver_online ()) {info (tr ("The radio is not connected via CAT.")); return;}
  if (m_transmitting || m_tune || g_iptt == 1 || m_auto)
    {
      info (tr ("Stop the transmission and turn off Enable Tx first."));
      return;
    }
  if (m_mode == "WSPR" || m_mode == "FST4W" || m_mode == "Echo")
    {
      info (tr ("Not in WSPR, FST4W or Echo: choose FT8 (or another mode) first."));
      return;
    }
  auto const ok = QMessageBox::question (this, tr ("ALC calibration"),
    tr ("NBMODES will transmit a carrier (Tune) on %1 Hz for at most 25 seconds and move Vol TX until the radio's ALC "
        "reads %2 %.\n\nThe antenna or a dummy load must be connected. You can stop at any time with Tune or Halt Tx.\n\n"
        "The ALC is read only with Settings › Radio › Read and display PWR and SWR.\n\nStart?")
      .arg (ui->TxFreqSpinBox->value ()).arg (m_nbmAlcCalParams.targetPct),
    QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
  if (ok != QMessageBox::Yes) return;
  m_nbmAlcCalTxAtt = ui->outAttenuation->value ();
  {
    QScopedValueRollback<bool> unblock {blocked, false};   // revisione: un log appena accettato non deve fermare il clic
    ui->tuneButton->click ();
  }
  if (!ui->tuneButton->isChecked ())
    {
      info (tr ("Tune did not start."));
      return;
    }
  m_nbmAlcCalTuneAtt = ui->outAttenuation->value ();   // con la memoria di potenza del Tune puo' essere diverso
  nbm::alccal::start (m_nbmAlcCal, QDateTime::currentMSecsSinceEpoch ());
  m_nbmAlcCalLastStepMs = 0;
  m_nbmAlcCalLatest = -1;
  m_nbmAlcCalHaveNew = false;
  m_nbmAlcCalTimer->start ();
  LOG_INFO ("TARATURA ALC (voce 230): inizio, ALC voluto " << m_nbmAlcCalParams.targetPct << " %, Vol TX "
            << m_nbmAlcCalTuneAtt / 10. << " dB di attenuazione");
  showStatusMessage (tr ("ALC calibration running: Tune on, Vol TX moves by itself"));
}

// una lettura di stato della radio durante la taratura (da nbmAlc).
// Revisione: la radio manda lo stato solo quando qualcosa cambia, e all'accensione del PTT porta ancora l'ALC della
// TX precedente. Quindi: niente letture nel primo 1,2 s, si tiene sempre l'ultima, e la si usa (anche dal timer)
// non prima di 0,7 s dal passo precedente; senza letture nuove dopo 1,5 s vale ancora l'ultima (contatore fermo).
void MainWindow::nbmAlcCalFeed (unsigned alcPermille)
{
  auto const now = QDateTime::currentMSecsSinceEpoch ();
  if (now - m_nbmAlcCal.startMs < 1200) return;
  m_nbmAlcCalLatest = int (alcPermille);
  m_nbmAlcCalHaveNew = true;
  nbmAlcCalProcess ();
}

void MainWindow::nbmAlcCalProcess ()
{
  if (!m_nbmAlcCal.active || m_nbmAlcCalLatest < 0) return;
  auto const now = QDateTime::currentMSecsSinceEpoch ();
  if (now - m_nbmAlcCalLastStepMs < 700) return;
  if (!m_nbmAlcCalHaveNew && now - m_nbmAlcCalLastStepMs < 1500) return;
  m_nbmAlcCalLastStepMs = now;
  m_nbmAlcCalHaveNew = false;
  int const cur = ui->outAttenuation->value ();
  int next = cur;
  auto const r = nbm::alccal::step (m_nbmAlcCal, m_nbmAlcCalParams, m_nbmAlcCalLatest, cur, &next, now);
  LOG_INFO ("TARATURA ALC: ALC " << m_nbmAlcCalLatest / 10. << " %, Vol TX " << cur / 10. << " -> " << next / 10. << " dB");
  if (next != cur) ui->outAttenuation->setValue (next);
  if (r != nbm::alccal::Result::Running) nbmAlcCalFinish (int (r));
}

void MainWindow::nbmAlcCalFinish (int result)
{
  if (!m_nbmAlcCal.active) return;
  m_nbmAlcCal.active = false;
  m_nbmAlcCalTimer->stop ();
  using R = nbm::alccal::Result;
  bool const keep = result == int (R::Done) || result == int (R::MaxDrive) || result == int (R::MinDrive);
  int const calibrated = ui->outAttenuation->value ();
  // revisione: sempre, prima di spegnere il Tune, Vol TX torna quello del Tune: la memoria di potenza del Tune per
  // banda (accordatore, lineare) resta com'era e non prende il pilotaggio della taratura
  ui->outAttenuation->setValue (m_nbmAlcCalTuneAtt);
  if (ui->tuneButton->isChecked ())
    {
      QScopedValueRollback<bool> unblock {blocked, false};   // revisione: col log appena accettato il Tune restava acceso
      ui->tuneButton->click ();
    }
  int const finalAtt = keep ? calibrated : m_nbmAlcCalTxAtt;
  // dopo lo stop del Tune la memoria di potenza rimette il valore della TX: si mette quello giusto (e la memoria
  // della TX per banda, se accesa, prende il valore tarato)
  QTimer::singleShot (300, this, [this, finalAtt] {if (!m_tune) ui->outAttenuation->setValue (finalAtt);});
  QString text;
  switch (result)
    {
    case int (R::Done): text = tr ("Done: ALC %1 % with Vol TX %2 dB.").arg (m_nbmAlcCal.lastAlcPct).arg (-calibrated / 10., 0, 'f', 1); break;
    case int (R::MaxDrive): text = tr ("Vol TX is at maximum but the ALC is still below the target: raise the USB/ACC "
                                       "input level of the radio, or lower the target."); break;
    case int (R::MinDrive): text = tr ("Vol TX is at minimum but the ALC is still above the target: lower the USB/ACC "
                                       "input level of the radio, or raise the target."); break;
    case int (R::Timeout): text = tr ("Not finished within 25 seconds: Vol TX restored."); break;
    case int (R::NoAlc): text = tr ("No ALC reading from the radio: check Settings › Radio › Read and display PWR and SWR and that the radio "
                                    "reports the ALC via CAT. Vol TX restored."); break;
    default: text = tr ("Stopped: Vol TX restored."); break;
    }
  LOG_INFO ("TARATURA ALC: fine (" << result << "), Vol TX " << finalAtt / 10. << " dB di attenuazione");
  showStatusMessage (tr ("ALC calibration: %1").arg (text));
  if (result != -1) QMessageBox::information (this, tr ("ALC calibration"), text);
}

// ---------------------------------------------------------------- 237 RR73 ripetuto al corrispondente debole
// all'inizio di una TX di 73/RR73 (guiUpdate). true = la TX resta accesa e si ripete l'RR73.
// Revisione: il conto si fa solo all'accensione del PTT (txStart); quando il blocco di guiUpdate rigira a TX partita
// (cambio di messaggio, m_restart) vale la decisione gia' presa (prima: orologio del PC diverso da quello della TX).
bool MainWindow::nbmWeakRr73Hold (bool firstSignoff, bool rr73, bool txStart)
{
  if (!txStart) return m_nbmWeakRr73LastHold;
  nbm::weakrr73::Context c;
  c.mode = m_mode;
  c.multiAnswer = m_nbmMaOn;
  c.specialOperation = m_specOp == SpecOp::FOX || m_specOp == SpecOp::HOUND;
  c.autoTx = m_auto;
  c.hisCall = Radio::base_callsign (m_hisCall);
  c.reportSent = m_rptSent;
  c.rr73 = rr73 && m_ntx == 4;   // solo il Tx4 con RR73/RRR, mai il 73 semplice del Tx5
  int const before = m_nbmWeakRr73.left;
  m_nbmWeakRr73LastHold = nbm::weakrr73::holdOnSignoff (m_nbmWeakRr73, m_nbmWeakRr73Params, c, firstSignoff);
  if (m_nbmWeakRr73LastHold)
    LOG_INFO ("RR73 AI DEBOLI (voce 237): " << c.hisCall.toStdString () << " rapporto " << m_rptSent.toStdString ()
              << ", TX resta accesa, RR73 in piu' ancora " << m_nbmWeakRr73.left);
  else if (before > 0)
    {
      LOG_INFO ("RR73 AI DEBOLI (voce 237): ultimo RR73 in piu' a " << c.hisCall.toStdString () << ", chiusura normale");
      nbmWeakRr73PendingClear ();
    }
  return m_nbmWeakRr73LastHold;
}

// fine della ripetizione per altre vie (messaggio cambiato, Abilita TX spento, Halt, opzione spenta): stato azzerato e
// pulizia del DX call rimandata fatta adesso (revisione: prima restava in sospeso per sempre)
void MainWindow::nbmWeakRr73Reset (char const * why)
{
  if (m_nbmWeakRr73.left <= 0 && !m_nbmWeakRr73LastHold) return;
  bool const wasActive = m_nbmWeakRr73.left > 0;
  m_nbmWeakRr73.reset ();
  m_nbmWeakRr73LastHold = false;
  if (wasActive)
    {
      LOG_INFO ("RR73 AI DEBOLI (voce 237): ripetizione finita (" << why << ")");
      nbmWeakRr73PendingClear ();
    }
}

// pulizia del DX call rimandata da applyPendingQsoClear (opzione «Cancella il DX call dopo il log»): fatta ora,
// dopo il blocco di guiUpdate che ha appena chiuso
void MainWindow::nbmWeakRr73PendingClear ()
{
  QTimer::singleShot (0, this, [this] {
      if (m_qsoCompletion && m_nbmWeakRr73.left <= 0) applyPendingQsoClear (m_qsoCompletion);
    });
}

// una riga decodificata (anche dalla fase tardiva): il corrispondente ha chiuso (73/RR73), chiama un altro o fa CQ
// -> niente RR73 in piu'. Revisione: Abilita TX si spegne SEMPRE e subito (la TX in aria finisce il suo periodo, come
// alla partenza dell'RR73 normale); prima, a TX in corso, restava acceso e il periodo dopo l'auto-sequenza mandava il CQ.
void MainWindow::nbmWeakRr73Collect (DecodedText const& d)
{
  if (m_nbmWeakRr73.left <= 0) return;
  if (!nbm::weakrr73::stopOnDecode (m_nbmWeakRr73, m_baseCall, d.message ().simplified ().split (QLatin1Char (' '), Qt::SkipEmptyParts)))
    return;
  LOG_INFO ("RR73 AI DEBOLI (voce 237): «" << d.message ().simplified ().toStdString () << "», niente RR73 in piu'");
  m_nbmWeakRr73.reset ();
  m_nbmWeakRr73LastHold = false;
  nbmWeakRr73PendingClear ();
  if (!m_auto) return;
  bool const b = ("FT8" == m_mode || "FT4" == m_mode || "FT2" == m_mode) && nbm::shown (ui->cbAutoSeq)
    && ui->cbAutoSeq->isEnabled () && ui->cbAutoSeq->isChecked ();
  {
    QScopedValueRollback<bool> qsoEnd {m_nbmHuntTxBlocked};   // come la fine normale del QSO in guiUpdate
    auto_tx_mode (false);
  }
  // a TX ferma si torna anche al CQ come alla fine normale; in aria il messaggio non si tocca
  if (b && !m_transmitting && g_iptt != 1)
    {
      m_ntx = 6;
      ui->txrb6->setChecked (true);
      m_QSOProgress = CALLING;
    }
}

// ---------------------------------------------------------------- 235 DXpedition in corso (DXCAL / NG3K)
void MainWindow::nbmDxcalApply ()
{
  QFile f {m_config.writeable_data_dir ().absoluteFilePath (kDxcalFile)};
  QStringList calls;
  if (f.open (QIODevice::ReadOnly) && f.size () < 2000000)
    calls = nbm::dxcal::activeCalls (nbm::dxcal::parse (QString::fromUtf8 (f.readAll ())), QDateTime::currentDateTimeUtc ().date ());
  m_nbmDxcalCalls = m_settings->value ("NBM/Ng3kUse", false).toBool () ? calls : QStringList {};
  // elenco DXpedition = quelle scritte a mano + quelle in corso dal calendario (queste non si salvano in NBM/DXpeditions)
  auto entries = m_settings->value ("NBM/DXpeditions").toStringList ();
  for (auto const& c : m_nbmDxcalCalls)
    if (!entries.contains (c, Qt::CaseInsensitive)) entries << c;
  nbm::dxpeditionList ().entries = entries;
}

void MainWindow::nbmDxcalDownload (bool manual)
{
  if (m_nbmDxcalReply) return;
  QNetworkRequest req {QUrl {kDxcalUrl}};
  req.setHeader (QNetworkRequest::UserAgentHeader, QStringLiteral ("NBMODES-IC8TEM"));
  req.setAttribute (QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
  m_nbmDxcalReply = m_network_manager.get (req);
  QPointer<QNetworkReply> reply {m_nbmDxcalReply};
  QTimer::singleShot (30000, this, [reply] {if (reply && reply->isRunning ()) reply->abort ();});
  connect (m_nbmDxcalReply, &QNetworkReply::finished, this, [this, manual] {
      auto * r = m_nbmDxcalReply.data ();
      m_nbmDxcalReply.clear ();
      if (!r) return;
      r->deleteLater ();
      QString msg;
      auto const data = r->error () == QNetworkReply::NoError ? r->read (2000001) : QByteArray {};
      auto const events = data.size () <= 2000000 ? nbm::dxcal::parse (QString::fromUtf8 (data)) : QVector<nbm::dxcal::Event> {};
      if (events.isEmpty ())
        msg = tr ("DXpedition calendar not updated: %1").arg (r->error () == QNetworkReply::NoError ? tr ("no events in the file")
                                                                                                   : r->errorString ());
      else
        {
          QFile f {m_config.writeable_data_dir ().absoluteFilePath (kDxcalFile)};
          if (f.open (QIODevice::WriteOnly | QIODevice::Truncate)) f.write (data);
          m_settings->setValue ("NBM/Ng3kLast", QDateTime::currentDateTimeUtc ());
          nbmDxcalApply ();
          msg = tr ("DXpedition calendar: %1 operations, %2 callsigns active today").arg (events.size ())
            .arg (nbm::dxcal::activeCalls (events, QDateTime::currentDateTimeUtc ().date ()).size ());
        }
      LOG_INFO ("Calendario DXpedition (voce 235): " << msg.toStdString ());
      showStatusMessage (msg);
      Q_UNUSED (manual);
      Q_EMIT nbmDxcalUpdated (msg);   // revisione: anche dopo quello automatico (pulsante «Aggiorna ora» bloccato)
    });
}

// ogni ora (nbmDailyUpdates): il giorno cambia -> elenco rifatto; scaricato al massimo una volta ogni 20 ore
void MainWindow::nbmDxcalAuto ()
{
  nbmDxcalApply ();
  if (QStandardPaths::isTestModeEnabled ()) return;   // nelle prove niente rete
  if (!m_settings->value ("NBM/Ng3kUse", false).toBool () || !m_settings->value ("NBM/Ng3kAuto", false).toBool ()) return;
  auto const last = m_settings->value ("NBM/Ng3kLast").toDateTime ();
  if (last.isValid () && last.secsTo (QDateTime::currentDateTimeUtc ()) < 20 * 3600) return;
  nbmDxcalDownload (false);
}
