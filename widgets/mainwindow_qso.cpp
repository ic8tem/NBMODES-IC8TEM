#include "mainwindow.h"
#include "logbook/NbmMaLogFile.hpp"   // IC8TEM-Claude (22/12, voce 553)
#include "logbook/NbmLogTail.hpp"     // IC8TEM-Claude (22/12, voce 512)
#include "logbook/NbmAdifReserve.hpp"
#include <QDir>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>
#include "NbmLocatorVote.hpp"
#include "NbmFsk441Seq.hpp"   // IC8TEM-Claude (10/12, voce 148)
#include "ui_mainwindow.h"
#include "logqso.h"
#include "MessageBox.hpp"
#include "DecodedMessageReaction.hpp"
#include "qt_helpers.hpp"
#include "Logger.hpp"
#include "NbmLogGuard.hpp"   // IC8TEM-Claude (9/12, voce 5 + V11)
#include "NbmSafeResult.hpp"   // voce 625
#include "models/Bands.hpp"

#include <cmath>
#include <algorithm>
#include <QScopedValueRollback>
#include <QGuiApplication>
#include <QScreen>
#include <QWindow>
#include "widgets/NbmWaitPounce.hpp"   // IC8TEM-Claude (10/12, voce 101): nbm::wp::selfShown
#include "widgets/NbmPingDisplay.hpp"   // IC8TEM-Claude (10/12, voce 146): modo del display MS nel log

extern bool pounce;
extern bool filtered;
extern bool blocked;

namespace
{
  bool signoffPayload (QStringList const& words, QString const& hisCall, QString const& myCall,
                       QString const& signoff = "RR73")
  {
    auto baseCall = [] (QString call) {
      return Radio::base_callsign (call.remove ('<').remove ('>'));
    };
    return words.size () == 3 && words.at (2) == signoff
      && !hisCall.isEmpty () && !myCall.isEmpty ()
      && baseCall (words.at (0)) == baseCall (hisCall)
      && baseCall (words.at (1)) == baseCall (myCall);
  }
}

std::shared_ptr<QsoCompletion> MainWindow::currentQsoCompletion ()
{
  if (m_qsoCompletion && !m_qsoCompletion->matches (
        m_hisCall, m_mode, nominalRxBand (), m_TRperiod)) endQsoRepeat (QsoRepeatEnd::Superseded);
  if (!m_qsoCompletion) {
    m_qsoCompletion = std::make_shared<QsoCompletion> ();
    m_qsoCompletion->call = m_hisCall;
    m_qsoCompletion->mode = m_mode;
    m_qsoCompletion->band = nominalRxBand ();
    m_qsoCompletion->trPeriod = m_TRperiod;
  }
  return m_qsoCompletion;
}

bool MainWindow::repeatIsCurrent (std::shared_ptr<QsoCompletion> const& context) const
{
  return m_auto && repeatContextIsCurrent (context);
}

bool MainWindow::repeatContextIsCurrent (std::shared_ptr<QsoCompletion> const& context) const
{
  auto const signoff = m_mode == "Q65" && !send_rr73_for_tx4 () ? "RRR" : "RR73";
  return context && context == m_qsoCompletion
    && context->matches (m_hisCall, m_mode, nominalRxBand (), m_TRperiod)
    && !m_tune && nbmRepeatTx () && m_ntx == 4
    && signoffPayload (m_currentMessage.split (' ', SkipEmptyParts), m_hisCall, m_baseCall, signoff)
    && signoffPayload (ui->tx4->text ().split (' ', SkipEmptyParts), m_hisCall, m_baseCall, signoff);
}

bool MainWindow::updateRepeatTransmission (QStringList const& words)
{
  bool const eligible = (m_mode == "MSK144" || m_mode == "Q65")
    && nbmRepeatTx () && m_auto && !m_tune && !m_hisCall.isEmpty ()
    && m_ntx == 4 && signoffPayload (words, m_hisCall, m_baseCall);
  if (m_qsoCompletion && (!m_qsoCompletion->matches (
        m_hisCall, m_mode, nominalRxBand (), m_TRperiod)
      || (!eligible && (m_qsoCompletion->phase != QsoCompletion::Phase::Ordinary
          || (m_ntx <= 3 && (m_qsoCompletion->logState != QsoCompletion::LogState::None
                             || m_qsoCompletion->nbmDeclined))))))   // voce 649: QSO nuovo, il «no» era per quello di prima
    endQsoRepeat (QsoRepeatEnd::Superseded);
  if (!eligible) return false;

  if (m_qsoCompletion && !m_qsoCompletion->defersClear ()) endQsoRepeat (QsoRepeatEnd::Superseded);
  auto const context = currentQsoCompletion ();
  if (context->waiting ()) return true;
  context->phase = QsoCompletion::Phase::AwaitingFinal73;
  m_repeatDeadline.start (int (20000.0 * m_TRperiod));
  return true;
}

void MainWindow::recordFinalConfirmation ()
{
  auto const context = currentQsoCompletion ();
  if (!repeatContextIsCurrent (context) || context->phase == QsoCompletion::Phase::Cancelled
      || context->confirmedAt.isValid ()) return;
  context->confirmedAt = QDateTime::currentDateTimeUtc ();
  for (auto& request : m_pendingLogQsos) {
    if (request.context == context)
      request.data.dateTimeOff = qMax (request.data.dateTimeOn, context->confirmedAt);
  }
}

void MainWindow::applyPendingQsoClear (std::shared_ptr<QsoCompletion> const& context)
{
  if (context != m_qsoCompletion || context->defersClear ()
      || context->phase == QsoCompletion::Phase::Cancelled
      || context->logState != QsoCompletion::LogState::Accepted
      || !context->matches (m_hisCall, m_mode, nominalRxBand (), m_TRperiod)) return;
  // IC8TEM-Claude (11/12, voce 237): durante gli RR73 in piu' al corrispondente debole la pulizia del DX call
  // (che spegne la TX e cambia i messaggi) aspetta la fine della ripetizione (nbmWeakRr73PendingClear la rifa')
  if (m_nbmWeakRr73.left > 0 && (context->clearDxPending || context->clearGridPending)) {
    LOG_INFO ("RR73 AI DEBOLI (voce 237): pulizia del DX call rimandata a fine ripetizione");
    return;
  }
  bool const clearCall = context->clearDxPending;
  bool const clearGrid = context->clearGridPending;
  context->clearDxPending = false;
  context->clearGridPending = false;
  if (clearGrid) ui->dxGridEntry->clear ();
  if (clearCall) {
    // A logged-call clear must respect the independent grid-clear preference.
    QScopedValueRollback<bool> clearingLoggedContact {blocked, true};
    // IC8TEM-Claude (6/12, IC8TEM: «sta funzionando male multianswer», log 13:11:59 DL3VLL e 11:33:00 DD6IO): con la MA
    // a slot che guida la TX, la pulizia del DX call dopo la registrazione spegneva la TX (clearDX fa auto_tx_mode(false)
    // se il QSO normale non e' in CALLING) e il periodo dopo andava perso finche' l'operatore non premeva Abilita TX.
    // clearDX mette comunque CALLING alla fine: qui lo si mette prima, solo per non spegnere la TX della MA.
    if (m_nbmMaOn && nbmMaSlotsEffective () > 1 && !m_nbmMaTxMsgs.isEmpty ()) m_QSOProgress = CALLING;
    clearDX ();
  }
}

void MainWindow::endQsoRepeat (QsoRepeatEnd reason, std::shared_ptr<QsoCompletion> context)
{
  if (!context) context = m_qsoCompletion;
  if (!context) return;
  bool const current = context == m_qsoCompletion;
  switch (reason) {
  case QsoRepeatEnd::Superseded:
    context->cancel ();
    if (current) {
      m_repeatDeadline.stop ();
      m_qsoCompletion.reset ();
    }
    return;
  case QsoRepeatEnd::ActivityChanged:
  case QsoRepeatEnd::Fault:
  case QsoRepeatEnd::AutoDisabled:
    if (context->defersClear ()) {
      context->cancel ();
      if (current) m_repeatDeadline.stop ();
    }
    return;
  case QsoRepeatEnd::FinalReply:
  case QsoRepeatEnd::Deadline:
  case QsoRepeatEnd::OperatorStop:
    break;
  }
  bool const q65Rrr = reason == QsoRepeatEnd::FinalReply
    && context->phase == QsoCompletion::Phase::Ordinary && m_mode == "Q65"
    && !send_rr73_for_tx4 () && context->confirmedAt.isValid ();
  if (!context->defersClear () && !q65Rrr) return;
  bool const timedOut = context->phase == QsoCompletion::Phase::TimedOut;
  if (!(timedOut ? repeatContextIsCurrent (context) : repeatIsCurrent (context))) {
    context->cancel ();
    if (current) m_repeatDeadline.stop ();
    return;
  }
  m_repeatDeadline.stop ();
  context->phase = QsoCompletion::Phase::Finished;
  if (reason != QsoRepeatEnd::OperatorStop) auto_tx_mode (false);
  if (context != m_qsoCompletion) return;
  if (reason == QsoRepeatEnd::Deadline && !context->confirmedAt.isValid ()) {
    context->phase = QsoCompletion::Phase::TimedOut;
    return;
  }
  if (context->confirmedAt.isValid () && reason != QsoRepeatEnd::OperatorStop
      && nbm::shown (ui->cbAutoSeq) && ui->cbAutoSeq->isEnabled () && ui->cbAutoSeq->isChecked ()) {
    m_ntx = 6;
    ui->txrb6->setChecked (true);
    m_QSOProgress = CALLING;
  }
  applyPendingQsoClear (context);
}

QsoLogData MainWindow::captureLogQso ()
{
  if (!m_dateTimeQSOOn.isValid ()) {
    auto const now = QDateTime::currentDateTimeUtc ();
    m_dateTimeQSOOn = now.addSecs (-(m_ntx - 2) * int (m_TRperiod)
      - int (std::fmod (double (now.time ().second ()), m_TRperiod)));
    m_nbmQsoMyCall = m_config.my_callsign (); m_nbmQsoMyGrid = m_config.my_grid ();   // sottoprofili
  }
  auto grid = m_hisGrid == "...." ? QString {} : m_hisGrid;
  if (m_config.ZZ00 () && m_hisGrid.isEmpty () && m_specOp != SpecOp::NONE
      && m_specOp != SpecOp::FOX && m_specOp != SpecOp::HOUND) m_hisGrid = "ZZ00";
  switch (m_specOp) {
  case SpecOp::NA_VHF:
  case SpecOp::WW_DIGI:
  case SpecOp::ARRL_DIGI:
    m_xSent = m_config.my_grid ().left (4);
    m_xRcvd = m_hisGrid.left (4);
    break;
  case SpecOp::EU_VHF: {
    m_rptSent = m_xSent.section (' ', 0, 0).left (2);
    m_rptRcvd = m_xRcvd.section (' ', 0, 0).left (2);
    auto const fields = m_xRcvd.split (' ', SkipEmptyParts);
    if (fields.size () >= 2) m_hisGrid = fields.at (1);
    grid = m_hisGrid;
    ui->dxGridEntry->setText (grid);
    break;
  }
  case SpecOp::FIELD_DAY:
  case SpecOp::RTTY:
    m_rptSent = m_xSent.section (' ', 0, 0);
    m_rptRcvd = m_xRcvd.section (' ', 0, 0);
    break;
  case SpecOp::Q65_PILEUP:
    m_xSent = m_config.my_grid ().left (4);
    m_xRcvd = m_hisGrid;
    break;
  default: break;
  }
  QsoLogData data;
  data.call = m_hisCall;
  data.grid = grid;
  // IC8TEM-Claude (8/12, voce 10): ADIF MODE FSK441; 10/12, voce 146: anche JT6M (il modo del display MS)
  // 10/12, voce 148: ISCAT-A/B e MSKMS non sono modi ADIF; vanno come ISCAT e MSK144 (nbm::fsk441::adifMode)
  data.mode = nbmLogModeNow ();
  data.rptSent = m_rptSent;
  data.rptRcvd = m_rptRcvd;
  data.dateTimeOn = m_dateTimeQSOOn;
  data.dateTimeOff = qMax (data.dateTimeOn, QDateTime::currentDateTimeUtc ());
  // IC8TEM-Claude (5/12, V9): coppia crossband attiva: FREQ/BAND = salita (come vuole LoTW per
  // QO-100: 2400 MHz, 13cm), FREQ_RX/BAND_RX = discesa, SAT_NAME/PROP_MODE SAT per i satelliti.
  // 11/12, voce 300 (IT9FTP, QSO QO-100 finiti a 70cm): anche con la coppia spenta, se il dial e' sulla
  // discesa o sulla salita QO-100 (nbm::crossband::logFrequencies)
  // 16/12, voce 443 (idea di PA1HD): FREQ_RX con l'audio del cursore RX, non quello TX. Con gli slot simultanei
  // della Multi Answer il cursore RX non e' sulla stazione registrata (nbmMaLogSlot): li' resta l'audio TX di prima
  {
    auto const lf = nbmLogFrequencies ();
    data.dialFreq = Frequency (lf.freq);
    data.freqRx = Frequency (lf.freqRx);
    data.satName = lf.satName;
    data.nbmDialRx = m_operatingFrequency.rx ();   // voce 838: lo spot automatico solo se la radio e' ancora li'
  }
  data.noSuffix = m_noSuffix;
  data.xSent = m_xSent;
  data.xRcvd = m_xRcvd;
  data.specOp = m_specOp;
  // sottoprofili: registrazione a mano dopo un cambio di profilo = nominativo e locatore di quando il QSO e' cominciato
  bool const sameQso = !m_nbmQsoMyCall.isEmpty () && m_dateTimeQSOOn.isValid ();
  data.myCall = sameQso ? m_nbmQsoMyCall : m_config.my_callsign ();
  data.myGrid = sameQso ? m_nbmQsoMyGrid : m_config.my_grid ();
  data.operatorCall = m_config.opCall ();
  data.contestName = m_config.Contest_Name ();
  data.individualContestName = m_config.Individual_Contest_Name ();
  data.superFox = m_config.superFox ();
  // IC8TEM-Claude (22/12, voce 586): il segno della Multi Answer si prende con i dati, cosi' vale anche per i QSO che la
  // voce 555 registra piu' tardi (fine TX, in sospeso) e per quelli chiusi con la MA spenta nel frattempo
  // voce 667: non quelli fatti nei modi dove la MA non lavora (MSK144, JT65...): vanno nel log di sempre e nei log in rete
  data.nbmMa = nbm::malog::maQsoAtCapture (nbmMaServing (), m_nbmMaSlotLogging);
  return data;
}

// voce 553 (DK5EW): con «Registra la frequenza del dial» FREQ = dial RX (144,174 e non 144,1762); lo stesso valore va
// nell'ADIF, in UDP e nei log in rete, che partono tutti da questo dialFreq (LogQSO::accept, MainWindow::acceptQSO).
// IC8TEM-Claude (22/12, voce 624): in una funzione sola perche' la usa anche la guardia della Multi Answer
// (nbmMaRecentlyLogged), che deve calcolare la banda come il log (QO-100: salita, non il dial)
nbm::crossband::LogFrequencies MainWindow::nbmLogFrequencies () const
{
  bool const maSlots = m_nbmMaOn && nbmMaSlotsEffective () > 1;
  return nbm::crossband::dialOnly (
    nbm::crossband::logFrequencies (nbmCrossbandEngaged () ? &m_nbmXband : nullptr,
                                    qint64 (m_operatingFrequency.rx ()),
                                    ui->TxFreqSpinBox->value (),
                                    maSlots ? -1 : ui->RxFreqSpinBox->value ()),
    qint64 (m_operatingFrequency.rx ()), m_config.log_dial_frequency ());
}

// IC8TEM-Claude (22/12, voce 624): banda e modo che avrebbe nel log un QSO preso adesso (come captureLogQso)
QString MainWindow::nbmLogBandNow () const
{
  return m_config.bands ()->find (Frequency (nbmLogFrequencies ().freq));
}

QString MainWindow::nbmLogModeNow () const
{
  return nbmFsk441Active () ? nbm::fsk441::adifMode (m_nbmPing->msMode ()) : m_mode;
}

void MainWindow::scheduleLogQso (bool automatic, bool noDialog)
{
  auto const context = currentQsoCompletion ();
  if (automatic && context->phase != QsoCompletion::Phase::Ordinary
      && context->logState != QsoCompletion::LogState::None) return;
  // IC8TEM-Claude (6/12, revisione): con gli slot simultanei della MA la stazione del campo DX call puo' entrare in
  // uno slot mentre l'auto-sequenza normale la segue in parallelo (senza trasmettere): al suo 73 finale la sequenza
  // normale chiederebbe una seconda registrazione del QSO che la MA ha gia' registrato all'RR73 (o, con m_hisCall
  // spostato da nbmMaLogSlot, di un altro slot). Le registrazioni automatiche di chi la MA ha appena registrato no.
  if (automatic && m_nbmMaOn && nbmMaSlotsEffective () > 1 && nbmMaRecentlyLogged (m_hisCall))
    {
      LOG_INFO ("MULTI ANSWER: " << m_hisCall.toStdString () << " gia' registrato dalla MA, niente seconda registrazione"
                " dall'auto-sequenza normale");
      return;
    }
  if (!automatic && m_openLogQso && m_openLogQso->context == context) {
    nbmShowLogDlgHere ();
    return;
  }
  // IC8TEM-Claude (16/12, voce 405, IK3BNO: «se clicco su log qso non parte», PC con 4 schermi): la richiesta che
  // aspetta un'altra finestra Log QSO ancora aperta (magari dietro o su un altro schermo) non diceva niente. Ora la
  // finestra aperta viene davanti, sullo schermo di NBMODES, e lo si dice nella barra e nel registro verboso
  auto const waitingFor = [this] {
      if (!m_openLogQso) return;
      LOG_INFO ("LOG QSO " << m_hisCall.toStdString () << ": in attesa, prima va confermata o annullata la finestra Log QSO di "
                << m_openLogQso->data.call.toStdString ());
      showStatusRefusal (tr ("Log QSO: first confirm or cancel the open Log QSO window of %1").arg (m_openLogQso->data.call));
      if (m_logDlg->isVisible ()) nbmShowLogDlgHere ();
    };
  if (context->logState == QsoCompletion::LogState::Pending) {
    if (!automatic) {
      LOG_INFO ("LOG QSO " << m_hisCall.toStdString () << ": registrazione gia' in corso per questo QSO");
      if (m_openLogQso) waitingFor (); else showStatusRefusal (tr ("Log QSO: this QSO is already being logged"));
    }
    return;
  }
  if (std::any_of (m_pendingLogQsos.begin (), m_pendingLogQsos.end (),
      [&context] (QsoLogRequest const& request) {return request.context == context;})) {
    if (!automatic) waitingFor ();
    return;
  }
  if (m_hisCall.isEmpty ()) {
    MessageBox::warning_message (this, tr ("Warning:  DX Call field is empty."));
    if ((m_specOp == SpecOp::NA_VHF || m_specOp == SpecOp::WW_DIGI) && m_config.autoLog ()) return;
  }
  // voce 649: l'operatore ha gia' annullato la finestra aperta senza il mio 73: adesso il 73 parte, non si richiede
  if (automatic && context->nbmAloneDeclined) {
    LOG_INFO ("LOG QSO " << m_hisCall.toStdString () << ": finestra gia' annullata dall'operatore, non si riapre");
    nbmMaQsoClosed (m_hisCall, context.get (), true);   // per la MA a uno slot il QSO e' finito
    return;
  }
  // voce 649: registrato a mano, il QSO confermato non aspetta piu' (se non e' un altro QSO con la stessa stazione)
  if (auto const * const w = m_nbmTxSwitchConfirmedQso.waiting ())
    if (!automatic && Radio::base_callsign (m_hisCall) == m_nbmTxSwitchConfirmedQso.base ()
        && !nbmTxSwitchAnotherQso (*w->context, nbmTxSwitchPlace ()))
      m_nbmTxSwitchConfirmedQso.settle ();
  auto data = captureLogQso ();
  // IC8TEM-Claude (9/12, V11, IC8TEM: «lo stesso nominativo, banda e modo entro 10 minuti si registra una volta sola;
  // il pulsante Log QSO registra sempre»): le registrazioni automatiche (RR73 mio, 73 dell'altro, Hound, ...) di un
  // QSO gia' nel log da meno di 10 minuti non si fanno; quella a mano si
  {
    auto const band = m_config.bands ()->find (data.dialFreq);
    if (!nbm::logguard::allowLog (m_nbmLogGuard, automatic, data.call, band, data.mode,
                                  QDateTime::currentMSecsSinceEpoch ()))
      {
        LOG_INFO ("LOG QSO " << data.call.toStdString () << " " << band.toStdString () << " " << data.mode.toStdString ()
                  << " gia' registrato da meno di 10 minuti: niente seconda registrazione automatica");
        // IC8TEM-Claude (22/12, voce 553, revisione): il QSO e' finito lo stesso: per la MA a uno slot si chiude (come il
        // ramo senza registrazione in guiUpdate), se no restava sul bersaglio fino al limite delle prove. Una volta sola
        // per QSO (segno nbmMaClosed nel QsoCompletion). Voce 857 (revisione, 30/12): e' gia' nel log, quindi gia' contato
        nbmMaQsoClosed (data.call, context.get (), true, false);
        return;
      }
    // IC8TEM-Claude (22/12, voce 589, controllo incrociato): lo stesso QSO e' gia' in coda per il log con un altro contesto
    // (era in sospeso dopo un cambio in corsa e lo stesso «73» del corrispondente lo ha confermato un attimo fa)
    auto const same = [&] (QsoLogRequest const& r) {
        return nbm::logguard::sameQso (nbm::logguard::key (r.data.call, m_config.bands ()->find (r.data.dialFreq), r.data.mode),
                                       r.data.dateTimeOff.toMSecsSinceEpoch (),
                                       nbm::logguard::key (data.call, band, data.mode), data.dateTimeOff.toMSecsSinceEpoch ());
      };
    if (automatic && ((m_openLogQso && same (*m_openLogQso))
                      || std::any_of (m_pendingLogQsos.begin (), m_pendingLogQsos.end (), same)))
      {
        LOG_INFO ("LOG QSO " << data.call.toStdString () << " " << band.toStdString () << " " << data.mode.toStdString ()
                  << " gia' in coda per il log: niente seconda registrazione automatica");
        // il QSO e' finito lo stesso: come dopo la registrazione la TX automatica si ferma (se no partiva un CQ) e la Multi
        // Answer va avanti; dopo la reazione in corso, come processLogRequests
        QsoLogRequest done;
        done.data = std::move (data);
        done.context = context;
        done.automatic = true;
        QTimer::singleShot (0, this, [this, done] {applyLogCompletionEffects (done);});
        return;
      }
    // IC8TEM-Claude (22/12, voce 649): il QSO confermato si e' registrato da solo (o la sua finestra Log QSO e' aperta) e
    // l'operatore preme Log QSO per lo stesso: niente doppione. Premendo di nuovo si registra lo stesso (V11, voce 497)
    auto const alone = [&same] (QsoLogRequest const& r) {return r.nbmAlone && same (r);};
    if (!automatic && ((m_openLogQso && alone (*m_openLogQso))
                       || std::any_of (m_pendingLogQsos.begin (), m_pendingLogQsos.end (), alone)))
      {
        LOG_INFO ("LOG QSO " << data.call.toStdString () << ": registrazione gia' in corso, era confermato senza il mio 73");
        if (m_openLogQso) waitingFor (); else showStatusRefusal (tr ("Log QSO: this QSO is already being logged"));
        return;
      }
    if (!automatic && nbm::logguard::alreadyLoggedAlone (m_nbmLogGuard, m_nbmLoggedAlone, data.call, band, data.mode,
                                                         QDateTime::currentMSecsSinceEpoch ()))
      {
        m_nbmLoggedAlone.remove (nbm::logguard::key (data.call, band, data.mode));
        LOG_INFO ("LOG QSO " << data.call.toStdString () << " " << band.toStdString () << " " << data.mode.toStdString ()
                  << ": pulsante Log QSO, ma il QSO confermato e' gia' nel log da solo: non si registra due volte (di nuovo il pulsante = si')");
        showStatusRefusal (tr ("Log QSO: the confirmed QSO with %1 is already in the log. Press again to log it anyway").arg (data.call));
        return;
      }
  }
  // IC8TEM-Claude (22/12, voce 553, DK5EW: «automatic logging for not confirming each single QSO in Multi?»): con la MA
  // accesa e «Registra in automatico i QSO della Multi Answer» le sue registrazioni (fine QSO dell'auto-sequenza, slot che
  // chiude) non aprono la finestra Log QSO. Doppioni: restano le guardie di sopra (10 minuti, gia' registrato dalla MA)
  // voce 586: data.nbmMa e' gia' segnato da captureLogQso (qui un istante fa, stesso valore)
  data.nbmNoDialog = nbm::malog::noDialog (automatic, noDialog, data.nbmMa, automatic || m_nbmMaSlotLogging, m_nbmMa.autoLog);
  if (data.nbmNoDialog && !(automatic && noDialog))
    LOG_INFO ("LOG QSO " << data.call.toStdString () << ": Multi Answer, registrazione automatica senza finestra");
  if (context->confirmedAt.isValid ())
    data.dateTimeOff = qMax (data.dateTimeOn, context->confirmedAt);
  if (context->logState != QsoCompletion::LogState::Accepted)
    context->logState = QsoCompletion::LogState::Pending;
  QsoLogRequest request;
  request.data = std::move (data);
  request.context = context;
  request.automatic = automatic;
  m_pendingLogQsos.push_back (std::move (request));
  if (!automatic) {
    LOG_INFO ("LOG QSO " << m_hisCall.toStdString () << ": pulsante Log QSO");
    if (m_openLogQso) waitingFor ();
  }
  logQSOTimer.start (0);
}

void MainWindow::nbmShowLogDlgHere ()
{
  if (!m_logDlg) return;
  m_logDlg->showNormal ();
  // la finestra Log QSO non ha genitore e riapre dove stava: se non e' sullo schermo di NBMODES la si porta al centro
  auto * const here = window ()->windowHandle () ? window ()->windowHandle ()->screen () : nullptr;
  auto * const there = QGuiApplication::screenAt (m_logDlg->frameGeometry ().center ());
  if (here && there != here) {
    auto g = m_logDlg->frameGeometry ();
    g.moveCenter (geometry ().center ());
    m_logDlg->move (g.topLeft ());
    LOG_INFO ("Finestra Log QSO riportata sullo schermo di NBMODES");
  }
  m_logDlg->raise ();
  m_logDlg->activateWindow ();
}

bool MainWindow::ownsQsoContact (QsoLogRequest const& request) const
{
  auto const& context = request.context;
  return context == m_qsoCompletion
    && context->matches (m_hisCall, m_mode, nominalRxBand (), m_TRperiod)
    && (!request.automatic || context->phase != QsoCompletion::Phase::Cancelled);
}

void MainWindow::applyLogCompletionEffects (QsoLogRequest const& request)
{
  auto const context = request.context;
  if (ownsQsoContact (request)) {
    // IC8TEM-Claude (4/12, collaudo passi 4 e 13): con il Multi Answer a slot la registrazione la fa
    // nbmMaMultiStep all'RR73 e la TX resta sua: niente «ferma la TX dopo il log» (prima a coda vuota
    // la TX restava spenta e il CQ non ripartiva; con altri in coda ripartiva solo a periodo iniziato)
    bool const nbmMaSlots = m_nbmMaOn && nbmMaSlotsEffective () > 1;
    // IC8TEM-Claude (22/12, voce 649): QSO registrato senza il mio 73 (scelto il CQ, passati 2 minuti): la TX di adesso e' gia'
    // un'altra cosa e non si spegne; la Multi Answer va avanti solo se era ancora il suo
    if (request.nbmAlone) {
      if (!m_nbmMaTarget.isEmpty () && Radio::base_callsign (m_nbmMaTarget) == Radio::base_callsign (request.data.call))
        {
          nbmMaQsoClosed (request.data.call, context.get (), request.automatic);
          m_nbmMaCqAfterQso = nbm::ma::cqAfterLog (m_nbmMaCqAfterQso, true, m_auto);   // voce 697
        }
      return;
    }
    if (!context->defersClear () && !nbmMaSlots) {
      DecodedMessageReaction::applyAutoTxStopAfterLogging (
        m_mode, nbmRepeatTx (), send_rr73_for_tx4 (), [this] {
          if (m_specOp == SpecOp::NA_VHF && m_mode == "FT4" && m_config.NCCC_Sprint ())
            QTimer::singleShot (int (850.0 * m_TRperiod), this, [this] {cease_auto_Tx_after_QSO ();});
          else cease_auto_Tx_after_QSO ();
        });
    }
    // IC8TEM-Claude (19/12, voce 538, DK5EW): la richiesta di log automatica (73/RR73) chiude il QSO per la MA a uno slot,
    // anche se la finestra Log QSO resta aperta (o si annulla): prima la MA aspettava l'OK (8 minuti nel log di DK5EW)
    nbmMaQsoClosed (request.data.call, context.get (), request.automatic);
    m_inQSOwith.clear ();
    if (nbm::wp::respondAvailable (ui->respondComboBox, ui->actionSWL_Mode->isChecked ()) && autoRespondPolicy () != AutoRespondPolicy::None)
      m_autoRespondScores.reset ();
    invalidateWaitRetries ();
  }
}

void MainWindow::processLogRequests ()
{
  if (m_processingLogRequests) return;
  {
    QScopedValueRollback<bool> processing {m_processingLogRequests, true};
    for (;;) {
      auto request = std::find_if (m_pendingLogQsos.begin (), m_pendingLogQsos.end (),
        [] (QsoLogRequest const& item) {return item.stage == QsoLogRequest::Stage::Queued;});
      if (request == m_pendingLogQsos.end ()) break;
      request->stage = QsoLogRequest::Stage::ReadyToDisplay;
      auto const captured = *request;
      applyLogCompletionEffects (captured);
    }
  }
  // Dialog initialization can enter a nested event loop that completes another QSO.
  showNextLogQso ();
}

void MainWindow::showNextLogQso ()
{
  if (m_openLogQso || m_pendingLogQsos.empty ()) return;
  Q_ASSERT (m_pendingLogQsos.front ().stage == QsoLogRequest::Stage::ReadyToDisplay);
  m_openLogQso = std::move (m_pendingLogQsos.front ());
  m_pendingLogQsos.pop_front ();
  auto const context = m_openLogQso->context;
  // IC8TEM-Claude (8/12, IC8TEM: «per l'attività del mercoledì il locatore giusto lo ricavi prima dalle decodifiche, poi
  // dalla chat on4kst, poi da pskreporter, poi dal cluster dm4x. tutto viene confrontato»): con il tabellone FT8 Activity
  // acceso il locatore del QSO viene dal confronto delle fonti; il confronto va nel registro verboso
  if (m_nbmActActive)
    {
      QString detail;
      auto const g = nbm::locatorVote ().resolve (m_openLogQso->data.call, m_openLogQso->data.grid, &detail);
      LOG_INFO ("FT8 Activity, locatore " << detail.toStdString ());
      if (!g.isEmpty ()) m_openLogQso->data.grid = g;
    }
  // voce 553: log diviso della MA, deciso qui una volta per QSO (LogQSO::accept salta wsjtx.log, acceptQSO il resto)
  m_openLogQso->data.nbmSplit = nbm::malog::toSplitFile (m_nbmMa.splitLog, m_openLogQso->data.nbmMa);
  m_logDlg->initLogQSO (m_openLogQso->data);
  // voce 405: riportata sullo schermo di NBMODES solo se e' finita fuori da tutti gli schermi (chi la tiene su un altro
  // monitor apposta se la lascia li'); col pulsante Log QSO invece viene sempre qui (nbmShowLogDlgHere)
  if (m_logDlg->isVisible () && !QGuiApplication::screenAt (m_logDlg->frameGeometry ().center ())) nbmShowLogDlgHere ();
  // IC8TEM-Claude (19/12, voce 538, DK5EW, 5 schermi: OK premuto 8 minuti dopo il 73): si scrive su quale schermo si apre
  // la finestra Log QSO, cosi' un'attesa lunga si capisce dal registro verboso
  if (m_openLogQso && m_logDlg->isVisible ())
    {
      auto const screens = QGuiApplication::screens ();
      auto * const dlgScreen = QGuiApplication::screenAt (m_logDlg->frameGeometry ().center ());
      auto * const mainScreen = window ()->windowHandle () ? window ()->windowHandle ()->screen () : nullptr;
      LOG_INFO ("Finestra Log QSO aperta per " << m_openLogQso->data.call.toStdString () << " sullo schermo "
                << (screens.indexOf (dlgScreen) + 1) << " (NBMODES sullo schermo " << (screens.indexOf (mainScreen) + 1)
                << ", " << screens.size () << " schermi)");
    }
  m_nbmWpStay.qsoDone (Radio::base_callsign (m_openLogQso ? m_openLogQso->data.call : m_hisCall));   // voce 859
  if (context == m_qsoCompletion && pounce && !m_nbmWpStay.on
      && (!m_pounceSelectionTimer.isActive () || m_pounceSelectionTimer.remainingTime () > 2000))
    m_pounceSelectionTimer.start (2000);
  QTimer::singleShot (2000, this, [this, context] {
    if (context == m_qsoCompletion) {
      filtered = false;
      check_button_color ();
    }
    read_txLog ();
  });
  QTimer::singleShot (7000, this, [this] {read_txLog ();});
}

void MainWindow::on_logQSOButton_clicked ()
{
  scheduleLogQso (false);
}

// IC8TEM-Claude (22/12, voce 512, zone oscure del 18/12, IC8TEM: «QSO doppio dopo un riavvio»): le guardie dei doppioni
// (10 minuti, dalla voce 624 anche per la Multi Answer) stanno solo in memoria e si svuotavano a ogni avvio: chi richiudeva e riapriva NBMODES subito
// dopo un QSO lo registrava di nuovo al 73 o all'RR73 ripetuto dall'altro. All'avvio si leggono, in un thread a parte, solo
// le code (256 KiB) del log ADIF, del file di riserva (voce 496) e dell'ultimo file della Multi Answer col log diviso
// (voce 553): i QSO degli ultimi 10 minuti tornano nelle guardie. Log da centinaia di MB: mai il file intero
void MainWindow::nbmLogGuardFromTail ()
{
  auto const log = m_config.adif_log_file_path ();
  auto const ma = nbm::malog::folder (log);
  auto const reserve = nbm::adifreserve::reservePath (log);
  using Qsos = QVector<nbm::logtail::RecentQso>;
  auto * watch = new QFutureWatcher<Qsos> {this};
  connect (watch, &QFutureWatcherBase::finished, this, [this, watch] {
      auto const qsos = nbm::safeResult (*watch, Qsos {}, "Guardia dei doppioni");   // voce 625
      watch->deleteLater ();
      if (qsos.isEmpty ()) return;
      auto const mine = m_nbmProfGuardCall.isEmpty () ? m_config.my_callsign () : m_nbmProfGuardCall;
      // banda come in scheduleLogQso (Bands::find della frequenza), cosi' la chiave e' la stessa. Voce 624: una guardia
      // sola, con banda e modo, anche per la Multi Answer
      int const n = nbm::logtail::seedGuards (qsos, mine, [this] (nbm::logtail::RecentQso const& q) {
          return q.freqMHz > 0 ? m_config.bands ()->find (Frequency (std::llround (q.freqMHz * 1e6))) : QString {};
        }, m_nbmLogGuard);
      if (n) LOG_INFO ("Guardia dei doppioni dopo l'avvio: " << n << " QSO degli ultimi 10 minuti ritrovati in fondo al log");
    });
  watch->setFuture (QtConcurrent::run ([log, ma, reserve] {
      Qsos all;
      QStringList files {log, reserve};
      auto const split = QDir {ma}.entryList ({QStringLiteral ("multianswer_*.adi")}, QDir::Files, QDir::Name);
      if (!split.isEmpty ()) files << QDir {ma}.filePath (split.last ());   // il nome ha l'ora d'inizio: l'ultimo e' il piu' nuovo
      auto const now = QDateTime::currentMSecsSinceEpoch ();
      for (auto const& file : files)
        {
          bool fromStart = false;
          auto const tail = nbm::logtail::readTail (file, nbm::logtail::kTailBytes, &fromStart);
          if (!tail.isEmpty ()) all += nbm::logtail::recentQsos (tail, fromStart, now, nbm::logguard::kWindowMs);
        }
      return all;
    }));
}
