// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (18/12, voce 497): comportamenti anomali, terzo giro (decisioni di IC8TEM in docs/REQUISITI-IC8TEM.md,
// «Comportamenti anomali, terzo giro del 18/12 mattina»). Le decisioni sono in funzioni pure:
//  - memoria della versione a 32 bit, «Libera e avvisa»: widgets/NbmMemGuard.hpp (test_nbm_mem_guard);
//  - modo sbagliato della radio, «Rimetto io il modo giusto»: widgets/NbmRigModeFix.hpp (test_nbm_rig_mode_fix);
//  - ALL.TXT, «Un file al mese»: widgets/NbmAllTxtFiles.hpp (test_nbm_alltxt_files);
//  - QSO doppi, «Lo registra e avvisa»: nbm::logguard::duplicateAgeMs in widgets/NbmLogGuard.hpp (test_nbm_log_guard).
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QDateTime>
#include <QStatusBar>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTimer>
#include <QToolTip>

#include <cstdlib>
#if defined (Q_OS_WIN)
#include <malloc.h>   // _heapmin
#endif

#include "Logger.hpp"
#include "NbmResources.hpp"          // nbm::ownCommitMB
#include "widgets/NbmMemGuard.hpp"
#include "widgets/NbmPanelLines.hpp"  // nbm::kBuild32Bit
#include "widgets/NbmRigModeFix.hpp"
#include "widgets/NbmAllTxtFiles.hpp"
#include "widgets/NbmLogGuard.hpp"
#include "widgets/displaytext.h"

extern qint32 g_iptt;

namespace
{
  nbm::rigmode::Mode rigMode (Transceiver::MODE m)
  {
    using M = nbm::rigmode::Mode;
    switch (m)
      {
      case Transceiver::USB: return M::Usb;
      case Transceiver::DIG_U: return M::Data;
      case Transceiver::LSB: return M::Lsb;
      case Transceiver::DIG_L: return M::DataLsb;
      case Transceiver::CW: return M::Cw;
      case Transceiver::CW_R: return M::CwR;
      case Transceiver::FSK: return M::Fsk;
      case Transceiver::FSK_R: return M::FskR;
      case Transceiver::AM: return M::Am;
      case Transceiver::FM: return M::Fm;
      case Transceiver::DIG_FM: return M::DataFm;
      default: return M::Unknown;
      }
  }

  // soglia per le prove (--test-mode, anche nella x64): NBM_MEMGUARD_LIMIT_MB=<MB>; 0 o assente = guardia normale
  qint64 testLimitMB ()
  {
    bool ok = false;
    auto const v = qEnvironmentVariableIntValue ("NBM_MEMGUARD_LIMIT_MB", &ok);
    return ok && v > 0 ? v : 0;
  }

  // tiene le ultime 'keep' righe di un pannello delle decodifiche. Revisione: DisplayText aggiunge sempre in fondo
  // (insertText, QTextCursor::End), anche con «decodifiche dall'alto», che sposta solo la vista: le righe piu' vecchie
  // sono sempre all'inizio del documento (come in DisplayText::new_period con setMaximumBlockCount)
  int trimPanel (DisplayText * panel, int keep)
  {
    if (!panel) return 0;
    auto * const doc = panel->document ();
    int const count = doc->blockCount ();
    if (count <= keep) return 0;
    QTextCursor c {doc};
    c.movePosition (QTextCursor::Start);
    c.setPosition (doc->findBlockByNumber (count - keep).position (), QTextCursor::KeepAnchor);
    c.removeSelectedText ();
    return count - doc->blockCount ();
  }
}

// avviso leggero: barra di stato e fumetto accanto a un pulsante visibile (niente finestra da chiudere)
void MainWindow::nbmV497Tip (QString const& text, QWidget * anchor)
{
  showStatusMessage (text);
  if (!anchor || !anchor->isVisible ()) anchor = ui->autoButton;
  if (!anchor || !anchor->isVisible () || isMinimized ()) return;
  QToolTip::showText (anchor->mapToGlobal (QPoint {0, anchor->height ()}), text, anchor, {}, 10000);
}

// ogni minuto (on_the_minute)
void MainWindow::nbmV497Minute ()
{
  nbmMemGuardCheck ();
}

// IC8TEM-Claude (18/12, voce 497, IC8TEM: «Libera e avvisa»): solo nella versione a 32 bit (o con la soglia di prova)
void MainWindow::nbmMemGuardCheck ()
{
  qint64 const testLimit = testLimitMB ();
  if (!nbm::kBuild32Bit && !testLimit) return;
  double const used = nbm::ownCommitMB ();   // una chiamata leggera: GetProcessMemoryInfo del solo programma
  if (!nbm::memguard::check (m_nbmMemGuard, qint64 (used), testLimit ? testLimit : nbm::memguard::kLimitMB)) return;

  // 1) storico dei pannelli: restano le ultime 200 righe (quelle che l'operatore sta guardando)
  int const band = trimPanel (ui->decodedTextBrowser, 200);
  int const rx = trimPanel (ui->decodedTextBrowser2, 200);
  // 2) cache della fase tardiva: righe gia' viste oltre il minuto e nominativi sentiti oltre 15 minuti (la fase tardiva
  // le ricostruisce da sola; il database dei nominativi resta: ricaricarlo costerebbe di piu')
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  int const seenBefore = m_nbmLateSeen.size ();
  int const callsBefore = m_nbmLateCalls.size ();
  for (auto it = m_nbmLateSeen.begin (); it != m_nbmLateSeen.end ();)
    if (now - it.value () > 60000) it = m_nbmLateSeen.erase (it); else ++it;
  for (auto it = m_nbmLateCalls.begin (); it != m_nbmLateCalls.end ();)
    if (now - it.value () > 15 * 60000) it = m_nbmLateCalls.erase (it); else ++it;
  m_nbmLateSeen.squeeze ();
  m_nbmLateCalls.squeeze ();
  if (!m_nbmLatePending)
    {
      m_nbmLateBuf.clear ();
      m_nbmLateBuf.squeeze ();
    }
#if defined (Q_OS_WIN)
  _heapmin ();   // restituisce a Windows i blocchi liberi dello heap
#endif
  double const after = nbm::ownCommitMB ();
  LOG_WARN ("MEMORIA: " << qint64 (used) << " MB impegnati (soglia "
            << (testLimit ? testLimit : nbm::memguard::kLimitMB) << " MB, versione a "
            << (nbm::kBuild32Bit ? "32" : "64") << " bit): liberati storico dei pannelli (" << band << " + " << rx
            << " righe) e cache della fase tardiva (" << seenBefore - m_nbmLateSeen.size () << " righe, "
            << callsBefore - m_nbmLateCalls.size () << " nominativi); ora " << qint64 (after) << " MB (volta "
            << m_nbmMemGuard.times << ")");
  nbmV497Tip (tr ("NBMODES was using a lot of memory (%1 MB): older lines of the decode panels and the late decoding "
                  "cache were cleared. Everything keeps working.").arg (qint64 (used)));
}

// TX in corso o che sta partendo/finendo: niente cambi di modo (stesso criterio di prepare_radio_mode)
bool MainWindow::nbmRigBusy () const
{
  return m_transmitting || g_iptt == 1 || m_tune || m_jttyTxLifecycle.active ()
    || RigFrequencyChangePolicy::nominal_qsy_locked (rigFrequencyActivity ());
}

// IC8TEM-Claude (18/12, voce 497, IC8TEM: «Rimetto io il modo giusto»): chiamata quando il controllo del modo della radio
// viene ceduto (il CAT legge un modo diverso da quello impostato). true = gestito qui (modo rimandato in ricezione,
// Abilita TX resta acceso); false = si fa come prima (TX fermata, Abilita TX spento). Decisione in nbm::rigmode::decide
bool MainWindow::nbmRigModeFix ()
{
  using namespace nbm::rigmode;
  Situation s;
  s.catControlsMode = m_config.rig_mode_controlled ();
  s.enableTx = m_auto;
  // revisione: lo stesso criterio di prepare_radio_mode (RigFrequencyChangePolicy::nominal_qsy_locked: anche PTT in
  // partenza o in chiusura, PTT e Tune letti dalla radio), cosi' un rifiuto di prepare_radio_mode non brucia un tentativo
  s.transmitting = nbmRigBusy ();
  s.observed = rigMode (m_config.radio_mode_observed ());
  s.wanted = rigMode (m_config.radio_mode_configured ());   // voce 510: con DATA anche USB si rimette a posto
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  auto const action = decide (s, m_nbmRigModeAttempts, now);
  if (action == Action::None) return false;
  QString const wanted = name (s.wanted);
  if (action == Action::GiveUp)
    {
      LOG_WARN ("MODO RADIO: la radio e' ancora in " << name (s.observed).toStdString () << " dopo " << kMaxAttempts
                << " tentativi in 10 minuti di riportarla in " << wanted.toStdString ()
                << ": niente altri tentativi, TX fermata e Abilita TX spento");
      // voce 510: puo' essere una radio che non distingue USB da DATA
      nbmV497Tip (usbForData (s.wanted, s.observed)
                  ? tr ("The radio stays in USB and does not accept DATA: transmission stopped. If your radio has no DATA "
                        "mode, choose USB in Settings, Radio, then press Enable Tx.")
                  : tr ("The radio stays in %1 and does not accept %2: transmission stopped. Check the mode on the radio, "
                        "then press Enable Tx.").arg (name (s.observed), wanted));
      return false;
    }
  noteAttempt (m_nbmRigModeAttempts, now);
  int const attempt = recentAttempts (m_nbmRigModeAttempts, now);
  if (action == Action::StopThenRestore)
    {
      // mai un cambio di modo durante una TX: prima si ferma (lo fa il chiamante, come prima), poi a PTT abbassato
      LOG_WARN ("MODO RADIO: la radio e' in " << name (s.observed).toStdString () << " durante una TX: fermo la TX e poi la "
                << "riporto in " << wanted.toStdString () << " (tentativo " << attempt << " di " << kMaxAttempts << ")");
      QTimer::singleShot (1000, this, [this] {nbmRigModeRestoreAfterTx (0);});
      return false;
    }
  LOG_WARN ("MODO RADIO: la radio e' in " << name (s.observed).toStdString () << " con Abilita TX acceso: la riporto in "
            << wanted.toStdString () << " via CAT (tentativo " << attempt << " di " << kMaxAttempts
            << "); la TX parte solo a modo confermato");
  // revisione: prepare_radio_mode puo' dire true lasciando il controllo «ceduto» (radio finta, PTT letto alzato): allora
  // come prima, TX ferma, invece di restare con Abilita TX acceso e la TX bloccata senza fine
  if (!m_config.prepare_radio_mode () || m_config.radio_mode_yielded ())
    {
      LOG_WARN ("MODO RADIO: comando del modo non inviato (radio non pronta): TX fermata come prima");
      QTimer::singleShot (1000, this, [this] {nbmRigModeRestoreAfterTx (0);});
      return false;
    }
  nbmV497Tip (tr ("The radio was in %1: NBMODES put it back in %2.").arg (name (s.observed), wanted));
  return true;
}

// IC8TEM-Claude (29/12, voce 842, IK0NHT): QLog aveva messo la radio a 7077 in LSB; il clic su FT8 o FT4 cambiava solo la
// finestra. Col modo «ceduto» Configuration::request_frequency rifiuta ogni richiesta, e il cambio di modo e' una
// richiesta automatica: non riprende il controllo come fanno i pulsanti di banda (tryRequestNominalFrequencyChange).
// Il clic e' una scelta dell'operatore: si riprende qui, prima del cambio, cosi' passa anche la frequenza di lavoro
void MainWindow::nbmModeClickRigMode ()
{
  using namespace nbm::rigmode;
  if (jttyDrainInProgress () || !m_config.is_transceiver_online ()) return;   // mai aprire il CAT da qui
  Situation s;
  s.catControlsMode = m_config.rig_mode_controlled ();
  s.transmitting = nbmRigBusy ();
  s.observed = rigMode (m_config.radio_mode_observed ());
  s.wanted = rigMode (m_config.radio_mode_configured ());
  if (!clickRestores (s, m_config.radio_mode_yielded ())) return;
  bool const sent = m_config.prepare_radio_mode ();
  LOG_INFO ("MODO RADIO: clic su un modo con la radio in " << name (s.observed).toStdString () << ": "
            << name (s.wanted).toStdString () << (sent ? " mandato alla radio" : " non inviato (radio non pronta)"));
}

// modo rimandato dopo una TX fermata: si aspetta il PTT abbassato (al massimo 10 s), poi un solo invio
void MainWindow::nbmRigModeRestoreAfterTx (int tries)
{
  if (!m_config.radio_mode_yielded ()) return;   // gia' a posto (l'operatore o la radio)
  if (nbmRigBusy ())
    {
      if (tries < 10) QTimer::singleShot (1000, this, [this, tries] {nbmRigModeRestoreAfterTx (tries + 1);});
      else LOG_WARN ("MODO RADIO: PTT ancora alzato dopo 10 s, il modo non si cambia");
      return;
    }
  bool const sent = m_config.prepare_radio_mode ();
  LOG_WARN ("MODO RADIO: TX ferma, modo impostato " << (sent ? "rimandato alla radio" : "non inviato (radio non pronta)")
            << "; Abilita TX resta spento");
  if (sent) nbmV497Tip (tr ("The radio was in a mode not suited to digital modes: transmission stopped and the radio "
                            "put back in its digital mode. Press Enable Tx to go on."));
}

// IC8TEM-Claude (18/12, voce 497, IC8TEM: «Un file al mese»): da write_all, solo con «ALL.TXT unico». Una volta al mese
// (e alla prima riga dopo l'avvio) si guarda se ALL.TXT e' di un mese passato e lo si rinomina ALL-AAAA-MM.TXT; dopo un
// rifiuto si riprova al minuto dopo e intanto si continua a scrivere in ALL.TXT
// revisione: decide l'ora della riga (inizio del periodo), non quella del PC: le decodifiche del periodo 23:59:45 scritte
// dopo la mezzanotte restano nel file del mese vecchio
void MainWindow::nbmAllTxtMonthly (QDateTime const& lineUtc)
{
  auto const now = lineUtc.isValid () ? lineUtc.toUTC () : QDateTime::currentDateTimeUtc ();
  int const month = now.date ().year () * 12 + now.date ().month ();
  if (month == m_nbmAllTxtMonth) return;
  qint64 const ms = QDateTime::currentMSecsSinceEpoch ();
  if (m_nbmAllTxtRetryMs && ms - m_nbmAllTxtRetryMs < 60000) return;
  m_nbmAllTxtRetryMs = ms;
  auto const dir = m_config.writeable_data_dir ();
  // il nostro ALL.TXT aperto (raffica del periodo) si chiude prima: Windows non rinomina un file aperto
  if (m_allTxtFile.isOpen ()
      && QFileInfo {m_allTxtFile.fileName ()}.fileName ().compare (QStringLiteral ("ALL.TXT"), Qt::CaseInsensitive) == 0)
    m_allTxtFile.close ();
  auto const r = nbm::alltxt::rotate (dir, now);
  using R = nbm::alltxt::Rotation::Result;
  if (r.result == R::Done)
    LOG_INFO ("ALL.TXT: mese nuovo (UTC), il file vecchio ora e' " << r.target.toStdString () << ", si riparte da vuoto");
  if (r.result == R::Busy || r.result == R::Failed)
    {
      LOG_WARN ("ALL.TXT: non rinominato a inizio mese (" << r.error.toStdString () << "), riprovo fra un minuto");
      return;
    }
  m_nbmAllTxtMonth = month;
  m_nbmAllTxtRetryMs = 0;
}

// IC8TEM-Claude (18/12, voce 497, IC8TEM: «Lo registra e avvisa»): da acceptQSO, prima che il QSO nuovo sia segnato nella
// guardia dei 10 minuti. Non registra e non toglie niente: il QSO va nel log come sempre. La guardia V11 (registrazioni
// automatiche dello stesso QSO, RR73 mio e 73 dell'altro) resta com'era: qui arrivano le registrazioni a mano, quelle
// degli slot della Multi Answer (nbmMaLogSlot, con il loro nominativo e non m_hisCall) e gli altri percorsi
void MainWindow::nbmQsoDuplicateCheck (QString const& call, QString const& band, QString const& mode)
{
  qint64 const age = nbm::logguard::duplicateAgeMs (m_nbmLogGuard, call, band, mode, QDateTime::currentMSecsSinceEpoch ());
  if (age < 0) return;
  int const minutes = int ((age + 30000) / 60000);
  LOG_WARN ("LOG QSO " << call.toStdString () << " doppio: stesso nominativo, banda " << band.toStdString () << " e modo "
            << mode.toStdString () << " gia' nel log da " << age / 1000 << " s; registrato lo stesso");
  // revisione: a ciclo d'eventi successivo, dopo la riga «QSO with ... logged» che acceptQSO scrive nella barra
  auto const text = tr ("Duplicate: %1 is already in the log on %2 %3 (%4 min ago). The QSO was logged anyway.")
                      .arg (call, band, mode).arg (minutes);
  QTimer::singleShot (0, this, [this, text] {nbmV497Tip (text, ui->logQSOButton);});
}
