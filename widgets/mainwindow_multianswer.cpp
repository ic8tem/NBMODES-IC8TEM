// NBMODES-IC8TEM - Multi Answer (M1, M2, M4; bozzetto M4 approvato il 1/12) e W2 (auto-sequenza
// che segue chi risponde dopo un cambio di chiamata, come JTDX). Protocollo studiato da MSHV (LZ2HV, GPLv3).
// In questa versione gli slot trasmettono uno alla volta: la coda di chi mi chiama viene servita in ordine,
// senza CQ in mezzo; gli slot simultanei (come il Fox) arrivano con la rc6b.
#include "mainwindow.h"
#include "NbmMenuTips.hpp"
#include "widgets/NbmClockFix.hpp"
#include "widgets/widegraph.h"
#include "ui_mainwindow.h"

#include <QAction>
#include <QDateTime>
#include <QLabel>
#include <QToolButton>
#include <QListWidget>
#include <QScopedValueRollback>
#include <QSettings>
#include <QRegularExpression>
#include <QPair>
#include <QDesktopServices>
#include <QDir>
#include <QFutureWatcher>
#include <QFileInfo>
#include <QMessageBox>
#include <QPushButton>
#include <QUrl>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <vector>

extern "C" {
  void genft8_(char* msg, int* i3, int* n3, char* msgsent, char ft8msgbits[],
               int itone[], fortran_charlen_t, fortran_charlen_t);
  void gen_ft8wave_(int itone[], int* nsym, int* nsps, float* bt, float* fsample, float* f0,
                    float xjunk[], float wave[], int* icmplx, int* nwave);
  void genft4_(char* msg, int* ichk, char* msgsent, char ft4msgbits[], int itone[],
               fortran_charlen_t, fortran_charlen_t);
  void gen_ft4wave_(int itone[], int* nsym, int* nsps, float* fsample, float* f0,
                    float xjunk[], float wave[], int* icmplx, int* nwave);
}

#include "Logger.hpp"
#include "MultiSettings.hpp"   // voce 584
#include "Radio.hpp"
#include "DecodeClassification.hpp"
#include "DecodedMessageReaction.hpp"
#include "Decoder/decodedtext.h"
#include "logbook/AD1CCty.hpp"
#include "logbook/NbmMaLogFile.hpp"   // IC8TEM-Claude (22/12, voce 553): log della MA unito o diviso
#include "widgets/NbmMaLogRead.hpp"   // IC8TEM-Claude (22/12, voce 595)
#include "widgets/NbmSafeResult.hpp"
#include "MultiSettings.hpp"
#include "widgets/NbmCloseOrder.hpp"    // voce 584
#include "widgets/NbmHostDialogs.hpp"   // voce 584: interactiveSession
#include "widgets/NbmHunt.hpp"
#include "widgets/NbmMaLogic.hpp"   // IC8TEM-Claude (5/12, prove simulate): decisioni pure della coda e degli slot
#include "widgets/NbmNoRigTx.hpp"   // voce 591
#include "widgets/NbmTx1Choice.hpp"   // voce 658
#include "widgets/NbmTxSwitch.hpp"  // IC8TEM-Claude (8/12, voce 0): cambio della TX gia' in aria
#include "widgets/NbmAddressedToMe.hpp"   // voce 643: dualLineForMe
#include "widgets/NbmDxped.hpp"     // IC8TEM-Claude (16/12, voce 445): Multi Answer spenta col Fox
#include "widgets/NbmLogGuard.hpp"   // IC8TEM-Claude (22/12, voce 624): guardia della MA con banda e modo

extern qint32 g_iptt;   // widgets/mainwindow.cpp: PTT acceso (voce 553, diagnosi allo stop della MA)
extern QString txLog;    // widgets/mainwindow.cpp: testo di wsjtx.log (voce 595)

namespace
{
  bool isSignoff (QString const& w) {return w == QLatin1String ("73") || w == QLatin1String ("RR73") || w == QLatin1String ("RRR");}
  QString stripBrackets (QString c) {return c.remove ('<').remove ('>');}
}

// IC8TEM-Claude (16/12, voce 445, IC8TEM: «C: MA spenta col Fox»): col Fox o col SuperFox le chiamate le mette in
// coda e le trasmette il Fox di WSJT-X; con la Multi Answer accesa la TX la decidevano due logiche insieme
// (nbmMaComplete non guarda il Fox)
bool MainWindow::nbmMaFoxBlocks () const
{
  return nbm::dxped::isFox (nbmDxpedCurrent ());
}

void MainWindow::nbmMaSet (bool on)
{
  // voce 445: col Fox la Multi Answer non si accende; si ricorda che l'operatore la vuole (voce 933: non al riavvio) e torna
  // accesa da sola quando si torna all'FT8 normale (nbmDxpedSync)
  if (on && nbmMaFoxBlocks ())
    {
      m_nbmMaOffByFox = true;
      if (m_nbmMaAct && m_nbmMaAct->isChecked ()) {QSignalBlocker b {m_nbmMaAct}; m_nbmMaAct->setChecked (false);}
      LOG_INFO ("MULTI ANSWER non acceso: Fox/SuperFox attivo, torna con l'FT8 normale");
      showStatusRefusal (tr ("Multi Answer does not work with Fox or SuperFox: it comes back on with normal FT8."));
      nbmMaRefresh ();
      return;
    }
  if (!on) m_nbmMaOffByFox = false;   // spenta dall'operatore: col ritorno all'FT8 normale resta spenta
  if (on == m_nbmMaOn) return;
  // IC8TEM-Claude (22/12, voce 553, IC8TEM: «quando diviso, a fine sessione mostriamo l'adif dove sia»): spenta la MA si
  // dice dov'e' il file della sessione; accesa, la sessione nuova avra' il suo file al primo QSO
  if (!on)
    {
      // voce 553 (DK5EW, RIG failure solo allo stop della MA): solo diagnosi, com'erano TX, PTT e split in quel momento
      LOG_INFO ("MULTI ANSWER spenta dall'operatore o dal programma: trasmissione " << (m_transmitting ? "in corso" : "ferma")
                << ", g_iptt " << g_iptt << ", Abilita TX " << (m_auto ? "acceso" : "spento")
                << ", PTT letto " << (m_rigState.ptt () ? "acceso" : "spento")
                << ", split " << (m_config.split_mode () ? "si" : "no") << ", slot " << m_nbmMaSlots.size ());
      // IC8TEM-Claude (22/12, voce 586, revisione incrociata): gli RR73 della MA decisi troppo tardi per l'onda aspettano la
      // TX dopo (voce 555); gli slot qui sotto si svuotano e alla TX dopo non si troverebbero piu': chi aveva gia'
      // confermato si registra adesso (coi dati presi allora, nel file della sessione), come per Halt e watchdog. Non la
      // stazione a cui la TX sta ancora mandando il 73 (revisione: registrarla adesso spegnerebbe la TX a meta'): quella la
      // registra il timer della voce 555, come in nbmTxSwitchCancelHeld
      nbmTxSwitchMaDrop ();
      nbmTxSwitchFlushOwed (m_hisCall);
      nbmMaSplitSessionEnd (false);
    }
  else
    {
      m_nbmMaSplitFile.clear ();
      m_nbmMaSplitTally = {};
    }
  m_nbmMaOn = on;
  if (on) QTimer::singleShot (0, this, [this] {nbmOutOfBandCheck ();});   // voce 511: radio gia' fuori da tutte le bande
  if (on && m_nbmHuntOn) nbmHuntSet (false, tr ("Multi Answer on"));   // #4 (IC8TEM 3/12): Caccia W&P+ e Multi Answer non attivi insieme
  if (m_nbmMaAct && m_nbmMaAct->isChecked () != on) {QSignalBlocker b {m_nbmMaAct}; m_nbmMaAct->setChecked (on);}
  m_nbmMaQueue.clear ();
  m_nbmMaTarget.clear ();
  nbmMaForgetChosen ();   // voce 694
  m_nbmMaTries = 0;
  m_nbmMaTxTo.clear ();    // IC8TEM-Claude (4/12, log IK0NHT): si riparte da zero anche con prove e lasciati
  m_nbmMaLeft.clear ();
  m_nbmMaIgnored.clear ();
  m_nbmMaPrevDriving = false;
  if (on) m_nbmHuntTxBlocked = m_nbmMaHalt = false;   // IC8TEM-Claude (4/12, revisione): accendere MA autorizza la sua TX
  m_nbmMaSlots.clear ();
  m_nbmMaTxMsgs.clear ();
  m_nbmMaCqAfterQso = false;
  if (on) m_nbmMaQsos = 0;
  LOG_INFO ("MULTI ANSWER " << (on ? "acceso" : "spento") << ": slot " << m_nbmMa.maxSlots << ", SMSG " << m_nbmMa.smsg
            << ", sblocco " << m_nbmMa.unlock << ", prove " << m_nbmMa.tries);
  nbmMaRefresh ();
}

// stale (6/12, IC8TEM: «le decodifiche lente puoi inserirle in coda sempre»): riga tardiva di un periodo che la MA ha
// gia' superato (fonte lenta finita dopo la decodifica del periodo seguente). Prima si scartava; ora va solo in coda:
// non cambia il periodo della MA, ne' gli slot, ne' le risposte del periodo (m_nbmMaSlotRx, m_nbmMaToMe)
void MainWindow::nbmMaCollect (DecodedText const& line, bool stale)
{
  // IC8TEM-Claude (22/12, voce 643): riga doppia, «IC8TEM RR73; SP9IML <EA8XYZ> -06». Prima chi chiamava era la seconda parola, e
  // in coda andava la stazione «RR73;»; l'RR73 e il rapporto di EA8XYZ non arrivavano mai allo slot
  auto const dual = nbm::dualLineForMe (line.string (), m_config.my_callsign ());
  DecodedText const d {dual.isEmpty () ? line : DecodedText {dual}};
  auto const period = nbm::ma::periodKey (d.string ());   // voce 196: anche «hhmm» del Q65-60/120/300
  if (!stale) m_nbmMaPeriodHasLines = true;   // voce 677
  if (!stale && period != m_nbmMaPeriod)
    {
      m_nbmMaPeriod = period;
      m_nbmMaToMe.clear ();
      m_nbmMaSlotRx.clear ();
      m_nbmMaHeardTarget = false;
    }
  // IC8TEM-Claude (4/12, collaudo 15 m: «IC8TEM KP3H +13 ?» ignorato, poi risposto dall'auto-sequenza normale):
  // le decodifiche a bassa fiducia indirizzate esattamente al mio nominativo si accettano con la MA attiva
  // (l'auto-sequenza standard le usa gia'); senza MA restano fuori come prima
  if (d.isLowConfidence () && (!m_nbmMaOn || stale)) return;
  auto const w = d.message ().trimmed ().split (' ', Qt::SkipEmptyParts);
  if (w.size () < 2) return;
  auto const my = m_config.my_callsign ();
  auto const to = stripBrackets (w[0]);
  if (to != my && to != Radio::base_callsign (my)) return;
  auto const sender = stripBrackets (w[1]);
  // 6/12 (revisione): «<...>» = nominativo non ancora risolto (hash): non e' una stazione da mettere in coda (come
  // l'auto-sequenza normale); quando arriva il nominativo vero la sua chiamata entra normalmente
  if (sender.isEmpty () || sender == my || sender == QLatin1String ("...")) return;
  if (isLocatorWord (sender) || (w.size () == 2 && isLocatorOf (my, sender))) return;   // voci 844 e 873: «IC8TEM JN61», «IC8TEM JN61FW» o «IC8TEM RR73»: non c'e' una stazione da servire
  // IC8TEM-Claude (4/12, log 12:25 G3TKT): la risposta del periodo si tiene per chiunque mi chiami, non solo
  // per chi e' gia' in uno slot: chi entra in uno slot proprio in questo periodo (es. il DX di un QSO avviato
  // a mano prima di accendere la MA, che mi ha appena mandato R+10) deve ripartire dal punto giusto
  // revisione 4/12: una decodifica incerta vale solo per chi e' gia' in uno slot (come prima): non deve far
  // partire ne' scartare dalla coda una stazione con un «RR73» o un «R+xx» forse sbagliato
  bool inSlot = false;
  for (auto const& sl : m_nbmMaSlots)
    if (sl.call == sender) inSlot = true;
  if (inSlot && stale) return;   // uno slot avanza solo con le righe del periodo in corso
  if (!d.isLowConfidence () || (inSlot && !m_nbmMaSlotRx.contains (sender))) m_nbmMaSlotRx.insert (sender, w.value (2));
  // IC8TEM-Claude (4/12, log 12:48:49 «IC8TEM WB3BBG R-04» trovato solo dalla fase tardiva, 4,9 s dopo l'inizio
  // della mia TX: lo slot ripeteva -08 un periodo in piu'). Una riga tardiva sicura per uno slot lo fa avanzare
  // subito: al periodo dopo parte l'RR73. La TX gia' in aria non si tocca (ripartire a 5 s e' indecodificabile).
  // 8/12 (voce 0): se il cambio e' ancora esatto l'RR73 entra subito nell'onda in aria (nbmTxSwitchMaSlot)
  if (inSlot && m_nbmLateLine && !d.isLowConfidence () && m_nbmMaOn)
    {
      auto const w2 = w.value (2);
      bool rr73Now = false;
      for (auto& sl : m_nbmMaSlots)
        {
          if (sl.call != sender) continue;
          bool const wasTx1 = sl.tx1;
          // IC8TEM-Claude (5/12, prove simulate): decisione in nbm::ma::lateLine (NbmMaLogic.hpp), invariata
          auto const step = nbm::ma::lateLine (sl, w2, m_nbmMaPeriod, nbmMaRecentlyLogged (sl.call));
          if (wasTx1 && !sl.tx1)   // 6/12: risposta al Tx1 trovata dalla fase tardiva
            {
              LOG_INFO ("MULTI ANSWER fase tardiva: " << sender.toStdString () << " " << w2.toStdString ()
                        << " risponde al Tx1, al prossimo periodo il passo seguente");
              nbmMaRefresh ();
            }
          if (step != nbm::ma::LateStep::None)
            {
              bool const repeat = step == nbm::ma::LateStep::RepeatRr73;
              LOG_INFO ("MULTI ANSWER fase tardiva: " << sender.toStdString () << " " << w2.toStdString ()
                        << (repeat ? ", ripeto l'RR73" : ", al prossimo periodo " + nbm::ma::finalWord (sl).toStdString ()));
              nbmMaRefresh ();
              rr73Now = !repeat;   // un RR73 da ripetere non e' nell'onda in aria: si aggiunge al periodo dopo
            }
        }
      // IC8TEM-Claude (8/12, voce 0, IC8TEM: «puoi cambiare entro 4,4sec in ft8 e 2,1sec in ft4 se non hai attivi
      // SMSG per quella stazione»; 22/12, voce 555: tolto il tetto dei 4,4 s): con gli slot simultanei l'RR73 entra subito
      // nell'onda in aria finche' si decodifica; altrimenti resta «al prossimo periodo RR73»
      if (rr73Now) nbmTxSwitchMaSlot (sender);
    }
  if (inSlot) return;
  // IC8TEM-Claude (6/12, IC8TEM: «decod tardiva non ha messo in lista on4ya», log 10:09:02): ON4YA era nel campo
  // DX call (m_hisCall) ma la MA trasmetteva solo allo slot di SP2EWQ, quindi nessuno gli rispondeva e la sua chiamata
  // restava fuori dalla coda. Con gli slot simultanei il DX call non e' un bersaglio seriale: chi mi chiama va in coda
  // (o nello slot) come tutti; se l'avevo gia' registrato ci pensa nbmMaMultiStep (riparte dall'RR73).
  // IC8TEM-Claude (30/12, voce 857, IC8TEM: «Ripeti subito l'RR73»): a uno slot, QSO appena nel log e lui ripete R+rapporto:
  // non ha ricevuto l'RR73. Con «CQ:» spento la MA tornava al CQ, e con «salta chi e' gia' lavorato» non gli rispondeva piu'
  // Revisione: se la prima passata ha gia' preso un altro, chi ripete va in coda lo stesso e passa avanti a fine QSO
  bool const missedRr73 = m_nbmMaOn && !stale && nbmMaSlotsEffective () <= 1
    && !d.isLowConfidence () && w.size () >= 3 && !isSignoff (w[2]) && nbm::ma::qsoInProgressWords (w) && nbmMaRecentlyLogged (sender);
  if (!(missedRr73 && m_nbmMaTarget.isEmpty ()) && (sender == m_hisCall || sender == m_nbmMaTarget))
    {
      if (!stale) m_nbmMaHeardTarget = true;
      // IC8TEM-Claude (18/12, voce 499, revisione): «mi ha risposto» del bersaglio seriale si decide qui, riga per riga,
      // anche per la risposta trovata solo dalla fase tardiva (dopo la passata finale nbmMaComplete non gira piu')
      if (!stale && sender == m_nbmMaTarget
          && nbm::ma::answeredNow (w.value (2), m_QSOProgress >= ROGER_REPORT ? 1 : 0, m_QSOProgress == REPLYING,
                                   m_nbmMaPeriod, m_nbmMaTargetSince))
        m_nbmMaTargetAnswered = true;
      if (nbmMaSlotsEffective () <= 1) return;
    }
  if (m_nbmMaIgnored.contains (Radio::base_callsign (sender))) return;   // tolto dall'operatore (tasto destro)
  if (w.size () >= 3 && isSignoff (w[2])) return;   // chi chiude un QSO non va seguito ne' messo in coda
  // IC8TEM-Claude (29/12, voce 840): «IC8TEM JI0WLI JL08»: locatore fuori dal paese, non si mette in coda ne' si segue da
  // soli; il clic dell'operatore vale come sempre
  if (nbmGridDoubtHolds (d)) return;
  if (!stale) m_nbmMaToMe.insert (sender, d.string ());
  if (!m_nbmMaOn) return;
  // in coda: chi mi chiama (locatore o rapporto), con le novita' e la distanza
  NbmMaEntry e;
  e.call = sender;
  e.line = d.string ();
  e.snr = d.snr ();
  e.hz = d.frequencyOffset ();
  e.ms = QDateTime::currentMSecsSinceEpoch ();
  e.first = m_TRperiod > 0 ? int (std::fmod (double (d.timeInSeconds ()), 2.0 * m_TRperiod) < 0.5) : -1;
  e.qso = !d.isLowConfidence () && nbm::ma::qsoInProgressWords (w);   // voce 196: anche «R FN42» (Pile-up)
  e.calledMe = true;
  auto const facts = classifyDecode (d, m_mode, m_currentBandPeriod, m_logBook, &m_config.lotw_users ());
  bool const workedBand = facts.workedOnBand && facts.workedOnBand->call;
  if (missedRr73) LOG_INFO ("MULTI ANSWER " << sender.toStdString () << " ripete " << w[2].toStdString () << ": non ha ricevuto l'RR73, glielo rimando");
  else if (m_nbmMa.skipWorked && workedBand)
    {
      LOG_INFO ("MULTI ANSWER " << sender.toStdString () << " gia' lavorato sulla banda: non in coda");
      return;
    }
  QString hisGrid;
  {
    QString dc, dg;
    d.deCallAndGrid (dc, dg);
    hisGrid = facts.grid.isEmpty () ? dg : facts.grid;
    e.km = nbm::gridDistanceKm (m_config.my_grid (), hisGrid);
  }
  if (facts.worked && !facts.worked->entity) {e.tag = tr ("new DXCC"); e.score = 3000;}
  else if (facts.workedOnBand && !facts.workedOnBand->entity) {e.tag = tr ("new DXCC on the band"); e.score = 2500;}
  else if (facts.workedOnBand && !facts.workedOnBand->grid && !facts.grid.isEmpty ()) {e.tag = tr ("new grid"); e.score = 2000;}
  else if (workedBand) e.tag = tr ("worked");
  switch (m_nbmMa.order)
    {
    case 0: e.score += qBound (0, e.km, 20000) / 50; break;
    case 1: e.score = e.snr; break;
    default: e.score = 0; break;
    }
  // IC8TEM-Claude (10/12, voce 200, idea di F4NJU/FT8-Autopilot): a pari punteggio va prima la tratta piu' aperta
  // IC8TEM-Claude (11/12, revisione dell'unione 1.8.0): con l'ordine d'arrivo (2) la tratta non fa da spareggio, come l'SNR della voce 182
  if (m_nbmMa.pathTieBreak && m_nbmMa.order != 2) e.path = nbmPathScoreNow (hisGrid);
  // IC8TEM-Claude (10/12, voce 201, idea di F4NJU/FT8-Autopilot): DXCC non confermato su LoTW avanti in coda e
  // scritto nella coda; solo priorita', mai una TX in piu'
  if (m_nbmMa.lotwUnconfirmed && nbmDxccUnconfirmed (facts))
    {
      e.score += nbm::ma::kLotwUnconfirmedBonus;
      e.tag = e.tag.isEmpty () ? tr ("not confirmed on LoTW") : e.tag + QStringLiteral (", ") + tr ("not confirmed on LoTW");
    }
  e.trendAdj = nbmMaTrendAdj (sender);   // IC8TEM-Claude (10/12, voce 182)
  // ripete la chiamata: resta al suo posto e vale il messaggio nuovo (revisione 4/12; nbm::ma::queueRefresh)
  if (nbm::ma::queueRefresh (m_nbmMaQueue, e))
    {
      for (auto& q : m_nbmMaQueue) if (q.call == e.call) q.calledMe = true;   // voce 695: cliccato su un CQ, ora chiama me
      nbmMaRefresh ();
      return;
    }
  bool const queueWasEmpty = m_nbmMaQueue.isEmpty ();
  m_nbmMaQueue << e;
  LOG_INFO ("MULTI ANSWER in coda " << sender.toStdString () << " " << e.snr << " dB " << e.hz << " Hz "
            << e.km << " km " << e.tag.toStdString () << " (" << m_nbmMaQueue.size () << ")"
            << (m_nbmMa.pathTieBreak ? " tratta " + std::to_string (e.path) : std::string {})
            << (stale ? " (riga lenta di un periodo gia' passato)" : ""));
  nbmMaRefresh ();
  // le righe delle passate normali le serve nbmMaComplete a fine passata; quelle della fase tardiva arrivano dopo
  if (queueWasEmpty && m_nbmLateLine && !stale) nbmMaServeInPeriod (period, sender);
}

// IC8TEM-Claude (6/12, IC8TEM: «se entro 3 secondi prelevi una decodifica in multianswer la puoi inserire in chiamata
// sul periodo, se hai la coda vuota»; log 11:30:02 DK1ZB: trovato dalla fase tardiva a 2,2 s, servito un periodo dopo).
// Coda vuota e nessun QSO in corso (la MA sta facendo CQ): finche' chi ascolta la decodifica (nbm::txswitch::crossLimitS a
// TX in corso, voce 555; 3 s, FT4 1,8 s, a TX ferma) la chiamata si serve subito; la TX gia' in aria riparte col messaggio nuovo (Modulator: salta la
// parte gia' passata). Stesse regole di «rispondi subito»: mai dopo Halt, watchdog o errore.
void MainWindow::nbmMaServeInPeriod (QString const& linePeriod, QString const& call)
{
  if (!m_nbmMaOn || (m_mode != "FT8" && m_mode != "FT4")) return;
  if (!m_auto && (m_tx_watchdog || m_nbmMaHalt)) return;
  // IC8TEM-Claude (8/12, voce 0, IC8TEM: «Si', stessa regola»): col CQ gia' in aria la parte trasmessa non manca ma e'
  // SBAGLIATA (i nominativi cambiano dal primo simbolo dati): il limite e' quello dei simboli sbagliati misurati con
  // ft8sim/ft4sim (nbm::txswitch::crossLimitS), meno il ritardo del buffer audio. A TX ferma vale come prima la
  // partenza tardiva (simboli mancanti, nbmTxLateLimitS).
  double const limitS = m_transmitting
    ? std::max (0.0, nbm::txswitch::crossLimitS (m_mode) - nbm::txswitch::latencyS ())
    : std::min (3.0, nbmTxLateLimitS ());
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  qint64 const clock = nbm::clockfix::nowMs ();   // voce 590: orologio corretto, come l'ora delle righe
  // voce 611: riga del periodo ancora in corso (in FT4 quasi sempre): la mia TX deve ancora partire. A TX accesa no (ascolto
  // e trasmissione insieme, QO-100): non e' il suo turno e l'onda in aria non si cambia a fine periodo
  bool const open = !m_transmitting && nbm::ma::linePeriodOpen (clock, m_TRperiod, linePeriod);
  if (!open && !nbm::ma::answerInPeriod (clock, m_TRperiod, linePeriod, limitS)) return;
  auto const found = open ? std::string {" trovato prima della fine del suo periodo, coda vuota: "}
    : " trovato a " + QString::number ((clock % qint64 (m_TRperiod * 1000.0)) / 1000.0, 'f', 1).toStdString () + " s dall'inizio del periodo, coda vuota: ";
  if (nbmMaSlotsEffective () > 1)
    {
      // nessuno slot occupato (si fa CQ): niente da chiudere o da contare, il passo si puo' fare anche se la passata
      // normale del periodo non aveva trovato niente (banda tranquilla)
      if (nbm::ma::busySlots (m_nbmMaSlots, m_nbmMaPeriod) > 0) return;
      LOG_INFO ("MULTI ANSWER " << call.toStdString () << found << "lo servo " << (open ? "nel prossimo" : "in questo periodo"));
      nbmMaMultiStep ();
      return;
    }
  if (!m_nbmMaTarget.isEmpty () || m_QSOProgress != CALLING) return;   // seriale: solo dal CQ
  LOG_INFO ("MULTI ANSWER " << call.toStdString () << found << "gli rispondo " << (open ? "nel prossimo" : "in questo periodo"));
  nbmMaComplete ();
  // revisione: la TX ripartita a meta' (m_restart) non passa da nbmMaTxStarted: la si conta qui come prova verso il
  // bersaglio (inizio del periodo), altrimenti il bersaglio avrebbe una TX in piu' e W2 non vedrebbe la chiamata
  // (stesse condizioni di nbmMaTxStarted: niente Tune, Tx1..Tx3 davvero verso il bersaglio)
  if (m_transmitting)
    {
      qint64 const per = qint64 (m_TRperiod * 1000.0 + 0.5);
      nbmMaTxStarted (per > 0 ? now / per * per : now);
    }
}

// IC8TEM-Claude (3/12, richiesto da IC8TEM: "consentito anche in mshv"): clic manuale per la coda.
// L'operatore fa doppio clic su un segnale (anche uno che NON lo sta chiamando, tipicamente un CQ)
// e lo mette in coda Multi Answer; il MAP lo serve in uno slot. Ritorna true se l'ha preso in carico
// (il doppio clic non deve allora avviare il QSO singolo normale). Dedup/priorita' come nbmMaCollect.
bool MainWindow::nbmMaEnqueueClicked (DecodedText const& d)
{
  // voce 196 (revisione): anche nel Q65 Pile-up il doppio clic mette in coda
  if (!m_nbmMaOn || !nbm::ma::modeServed (m_mode, SpecOp::Q65_PILEUP == m_specOp)) return false;
  auto const my = m_config.my_callsign ();
  QString call, grid;
  d.deCallAndGrid (call, grid);
  call = call.trimmed ();
  if (call.isEmpty () || call == my || call == Radio::base_callsign (my)) return false;   // non riconosciuto: clic normale
  m_nbmMaIgnored.remove (Radio::base_callsign (call));   // 4/12: il clic dell'operatore lo riammette
  // IC8TEM-Claude (4/12, 12:31 RA1AIO: «non mi ha permesso di cliccare per avviare»): con la TX ferma il doppio
  // clic dell'operatore su chi chiama vale come Abilita TX, cosi' la MA lo serve davvero (prima restava in coda)
  // IC8TEM-Claude (4/12, IC8TEM: «se dopo minuti io clicco su un call, azzera il timer watchdog e riprendi a
  // trasmettere multi answer»): il clic dell'operatore e' presenza alla radio, come cambiare messaggio.
  // Senza azzerarlo il watchdog scattato (o quasi scaduto) fermava di nuovo la TX al minuto dopo.
  if (!m_tune && (m_tx_watchdog || m_idleMinutes > 0))
    {
      LOG_INFO ("MULTI ANSWER clic su " << call.toStdString () << ": watchdog azzerato (era " << m_idleMinutes
                << " min" << (m_tx_watchdog ? ", scattato" : "") << ")");
      tx_watchdog (false);
    }
  bool const txWasOff = !m_auto;
  // voce 693: si chiama quando la stazione e' gia' in coda come scelta dall'operatore: con piu' slot Abilita TX prepara subito i
  // messaggi, e prima gli slot andavano a chi aspettava gia'
  auto const enableTx = [this, &call] {
      if (m_auto || m_tune) return;
      LOG_INFO ("MULTI ANSWER clic su " << call.toStdString () << " con la TX ferma: riabilito la TX");
      m_nbmHuntTxBlocked = m_nbmMaHalt = false;   // come Abilita TX: l'operatore autorizza la ripresa
      setAutoTxEnabled (true, TxControlOrigin::Local, TxEnableIntent::DecodedSelection);
      if (!m_auto) LOG_WARN ("MULTI ANSWER: la TX non si e' riabilitata (limiti di banda, Tune o modo radio)");
    };
  auto const chosen = [this, &call] (bool callsMe) {
      for (auto& q : m_nbmMaQueue) if (q.call == call) {q.clicked = true; q.calledMe = q.calledMe || callsMe;}
    };
  // voce 694: la sto gia' chiamando: diventa una scelta dell'operatore e le ripetizioni partono da capo. Prima finiva anche in
  // coda, e lasciata una volta si richiamava una seconda
  if (!txWasOff && nbmMaSlotsEffective () <= 1 && !m_nbmMaTarget.isEmpty ()
      && Radio::base_callsign (m_nbmMaTarget) == Radio::base_callsign (call))
    {
      LOG_INFO ("MULTI ANSWER clic: " << call.toStdString () << " e' gia' la stazione che sto lavorando");
      m_nbmMaChosen = Radio::base_callsign (call);
      m_nbmMaYield = false;
      m_nbmMaTries = 0;
      nbmRepeatReset ();
      nbmMaRefresh ();
      return true;
    }
  // gia' servito in uno slot: niente da fare, ma il clic e' "consumato" (non avvia un QSO singolo)
  for (auto const& sl : m_nbmMaSlots)
    if (sl.call == call) {LOG_INFO ("MULTI ANSWER clic: " << call.toStdString () << " gia' in uno slot"); enableTx (); nbmMaRefresh (); return true;}
  NbmMaEntry e;
  e.call = call;
  e.line = d.string ();
  e.snr = d.snr ();
  e.hz = d.frequencyOffset ();
  e.ms = QDateTime::currentMSecsSinceEpoch ();
  e.first = m_TRperiod > 0 ? int (std::fmod (double (d.timeInSeconds ()), 2.0 * m_TRperiod) < 0.5) : -1;
  // IC8TEM-Claude (6/12, IC8TEM: «nel multi answer se io clicco ed aggiungo un call, devi partire dal messaggio
  // tx1 e non dal tx2»): chi viene cliccato (un CQ, o in QSO con altri) non mi ha chiamato: si parte dal Tx1.
  // Se invece la riga cliccata e' indirizzata a me, mi sta gia' chiamando: si risponde come sempre.
  // Nei contest (NA VHF, Field Day, RTTY, WW Digi, ARRL Digi, Q65 pileup) il Tx1 e' spento apposta: si resta
  // allo scambio del contest, come «Chiama con il locatore (Tx1)» dal menu che li' non si puo' scegliere.
  // IC8TEM-Claude (22/12, voce 658, CE3SX): lo stesso con Tx1 saltato dall'operatore, si parte dal rapporto anche qui; prima
  // la Multi Answer mandava il Tx1 a chi si cliccava, «in realtà ritorna l'uso di tx1».
  {
    auto msg = d.message ().trimmed ();
    auto const semi = msg.indexOf (QLatin1String ("; "));   // messaggio composto «X RR73; IO <LUI> -12»: vale la seconda parte
    if (semi >= 0) msg = msg.mid (semi + 2);
    auto const cw = msg.split (' ', Qt::SkipEmptyParts);
    auto const to = cw.isEmpty () ? QString {} : stripBrackets (cw[0]);
    bool const callsMe = to == my || to == Radio::base_callsign (my);
    e.tx1 = !callsMe && nbm::tx1::used (nbmTx1Facts ());
    e.qso = callsMe && cw.size () >= 3 && nbm::ma::qsoInProgressWords (cw);
    e.calledMe = callsMe;
  }
  auto const facts = classifyDecode (d, m_mode, m_currentBandPeriod, m_logBook, &m_config.lotw_users ());
  auto const hisGrid = facts.grid.isEmpty () ? (grid.contains (Radio::decoded_grid_pattern ()) ? grid : QString {}) : facts.grid;
  e.km = nbm::gridDistanceKm (m_config.my_grid (), hisGrid);
  if (facts.worked && !facts.worked->entity) {e.tag = tr ("new DXCC"); e.score = 3000;}
  else if (facts.workedOnBand && !facts.workedOnBand->entity) {e.tag = tr ("new DXCC on the band"); e.score = 2500;}
  else if (facts.workedOnBand && !facts.workedOnBand->grid && !facts.grid.isEmpty ()) {e.tag = tr ("new grid"); e.score = 2000;}
  else if (facts.workedOnBand && facts.workedOnBand->call) e.tag = tr ("worked");
  switch (m_nbmMa.order)
    {
    case 0: e.score += qBound (0, e.km, 20000) / 50; break;
    case 1: e.score = e.snr; break;
    default: e.score = 0; break;
    }
  if (m_nbmMa.pathTieBreak && m_nbmMa.order != 2) e.path = nbmPathScoreNow (hisGrid);   // voce 200: spareggio della tratta (non con l'ordine d'arrivo)
  if (m_nbmMa.lotwUnconfirmed && nbmDxccUnconfirmed (facts))      // voce 201: DXCC non confermato su LoTW
    {
      e.score += nbm::ma::kLotwUnconfirmedBonus;
      e.tag = e.tag.isEmpty () ? tr ("not confirmed on LoTW") : e.tag + QStringLiteral (", ") + tr ("not confirmed on LoTW");
    }
  e.trendAdj = nbmMaTrendAdj (call);   // IC8TEM-Claude (10/12, voce 182)
  // gia' in coda: aggiorno i dati volatili e lo lascio al suo posto (come nbmMaCollect)
  if (nbm::ma::queueRefresh (m_nbmMaQueue, e))
    {
      LOG_INFO ("MULTI ANSWER clic: " << call.toStdString () << " gia' in coda, aggiornato");
      chosen (e.calledMe);
      enableTx ();
      nbmMaClickServe (call, txWasOff);
      return true;
    }
  m_nbmMaQueue << e;
  LOG_INFO ("MULTI ANSWER clic: in coda " << call.toStdString () << " " << e.snr << " dB "
            << e.km << " km " << e.tag.toStdString () << " (" << m_nbmMaQueue.size () << ")"
            << (m_nbmMa.pathTieBreak ? " tratta " + std::to_string (e.path) : std::string {})
            << (e.tx1 ? ", partira' dal Tx1" : ""));
  chosen (e.calledMe);
  enableTx ();
  nbmMaClickServe (call, txWasOff);
  return true;
}

// Voci 693, 694 e 695 (dal registro di IU1DOF, 22/12, IC8TEM: «Sì, tutte e quattro»): la stazione appena cliccata e' in coda.
// Prima ci restava fino alla decodifica dopo: a TX ferma la TX accesa dal clic partiva col CQ, e con la MA che chiamava
// uno che non rispondeva il clic non faceva niente per due minuti. Decisione in nbm::ma::clickStep (NbmMaLogic.hpp)
void MainWindow::nbmMaClickServe (QString const& call, bool txWasOff)
{
  int row = -1;
  for (int i = 0; i < m_nbmMaQueue.size (); ++i)
    if (m_nbmMaQueue[i].call == call) row = i;
  if (row < 0)   // piu' slot: e' gia' nel suo, preso all'accensione della TX
    {
      nbmMaRefresh ();
      return;
    }
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  bool const hearsMe = nbm::ma::answerable (m_nbmMaQueue[row].first, ui->txFirstCheckBox->isChecked ());
  if (!m_auto)   // Tune, o la TX non si e' accesa: resta in coda, come prima
    {
      nbmMaRefresh ();
      return;
    }
  if (!nbmExitAtEndAllows (call))   // voce 935: resta in coda e nessuno di quelli che si aspettano le lascia il posto
    {
      LOG_INFO ("MULTI ANSWER clic: " << call.toStdString () << " resta in coda, NBMODES si chiude a fine QSO");
      nbmMaRefresh ();
      return;
    }
  if (nbmMaSlotsEffective () > 1)
    {
      if (hearsMe && nbm::ma::busySlots (m_nbmMaSlots, m_nbmMaPeriod) >= nbmMaSlotsEffective ())
        {
          int const out = nbm::ma::slotToYield (m_nbmMaSlots);
          if (out >= 0)
            {
              auto const sl = m_nbmMaSlots.takeAt (out);
              LOG_INFO ("MULTI ANSWER " << sl.call.toStdString () << " non mi ha mai risposto: lascia lo slot a " << call.toStdString ()
                        << " cliccato dall'operatore" << (sl.entry.calledMe ? ", torna in coda" : ""));
              if (sl.entry.calledMe) m_nbmMaQueue << nbm::ma::backToQueue (sl.entry);
            }
        }
      if (nbm::ma::busySlots (m_nbmMaSlots, m_nbmMaPeriod) < nbmMaSlotsEffective ()) nbmMaAnswerNow (row, QStringLiteral ("clic"));
      nbmMaRefresh ();
      return;
    }
  nbm::ma::ClickFacts f;
  f.ft = m_mode == "FT8" || m_mode == "FT4";
  f.txWasOff = txWasOff;
  f.onAir = m_transmitting;
  f.cqOnAir = m_transmitting && m_currentMessage.startsWith (QLatin1String ("CQ "));
  f.finishing = (now < m_nbmMaHoldUntil && !(txWasOff && !m_transmitting)) || (m_transmitting && (m_ntx == 4 || m_ntx == 5 || m_nbmTxSwitchPending.active ()))
    || (!txWasOff && ((m_ntx == 4 && m_QSOProgress >= ROGERS) || (m_ntx == 5 && m_QSOProgress == SIGNOFF)));
  f.busy = !m_nbmMaTarget.isEmpty () || (m_QSOProgress != CALLING && m_QSOProgress != SIGNOFF);
  f.answered = m_nbmMaTarget.isEmpty () ? m_QSOProgress >= REPORT : m_nbmMaTargetAnswered;
  f.hearsMe = hearsMe;
  switch (nbm::ma::clickStep (f))
    {
    case nbm::ma::ClickStep::Now:
      nbmMaAnswerNow (row, txWasOff ? QStringLiteral ("clic a TX ferma") : QStringLiteral ("clic"));
      if (txWasOff && m_nbmMaTarget != call && m_auto)
        {
          LOG_WARN ("MULTI ANSWER clic: " << call.toStdString () << " non si puo' chiamare da questa riga, la TX torna ferma");
          auto_tx_mode (false);
          m_nbmMaHalt = true;
        }
      break;
    case nbm::ma::ClickStep::AtNextDecode:
      LOG_INFO ("MULTI ANSWER clic: " << call.toStdString () << " trasmette nel mio stesso periodo, prende il posto alla prossima decodifica");
      m_nbmMaYield = true;
      nbm::ma::promoteToTop (m_nbmMaQueue, row, now);
      nbmMaRefresh ();
      break;
    case nbm::ma::ClickStep::Queue:
      nbmMaRefresh ();
      nbmTxSwitchMaClicked (call);   // voce 555: col CQ in aria e nessun QSO in corso si risponde gia' in questa TX
      break;
    }
}

void MainWindow::nbmMaForgetChosen ()
{
  m_nbmMaChosen.clear ();
  m_nbmMaYield = false;
  m_nbmMaTargetEntry = {};
}

bool MainWindow::nbmMaChosenWaits (bool withQso) const
{
  auto const target = Radio::base_callsign (m_nbmMaTarget);
  return std::any_of (m_nbmMaQueue.cbegin (), m_nbmMaQueue.cend (), [&] (NbmMaEntry const& q) {
      return (withQso ? nbm::ma::waitsForMe (q) : q.clicked) && !q.line.isEmpty () && Radio::base_callsign (q.call) != target;
    });
}

void MainWindow::nbmMaTargetYields (QString const& forCall)
{
  m_nbmMaYield = false;
  if (m_nbmMaTarget.isEmpty () || m_nbmMaTargetAnswered || Radio::base_callsign (m_nbmMaTarget) == Radio::base_callsign (forCall)) return;
  auto const e = nbm::ma::backToQueue (m_nbmMaTargetEntry);
  bool const back = e.calledMe && Radio::base_callsign (e.call) == Radio::base_callsign (m_nbmMaTarget)
    && std::none_of (m_nbmMaQueue.cbegin (), m_nbmMaQueue.cend (), [&e] (NbmMaEntry const& q) {return q.call == e.call;});
  LOG_INFO ("MULTI ANSWER " << m_nbmMaTarget.toStdString () << " non mi ha mai risposto: lascia il posto a chi ha cliccato l'operatore"
            << (back ? ", torna in coda" : ""));
  if (back) m_nbmMaQueue << e;
  m_nbmMaTarget.clear ();
  m_nbmMaTries = 0;
  m_nbmMaTxTo.clear ();
}

// voce 694: il bersaglio l'ha scelto l'operatore. Qui le prove della MA (3 o 4, poi CQ) non valgono: si contano le ripetizioni
// delle Impostazioni con la regola di sempre (NbmAutoSeqRepeat.hpp), poi la TX si ferma o, con «poi CQ», si torna al CQ.
// Dove quella regola non lavora (Q65, contest, Auto Seq spento) restano le prove della MA
bool MainWindow::nbmMaChosenActive () const
{
  if (!m_nbmMaOn || m_nbmMaChosen.isEmpty () || m_nbmMaTarget.isEmpty () || SpecOp::NONE != m_specOp) return false;
  if (m_mode != "FT8" && m_mode != "FT4") return false;
  if (!nbm::shown (ui->cbAutoSeq) || !ui->cbAutoSeq->isEnabled () || !ui->cbAutoSeq->isChecked ()) return false;
  return Radio::base_callsign (m_nbmMaTarget) == m_nbmMaChosen && nbmMaSlotsEffective () <= 1
    && Radio::base_callsign (ui->dxCallEntry->text ().trimmed ()) == m_nbmMaChosen;
}

void MainWindow::nbmMaChosenLeft ()
{
  LOG_INFO ("MULTI ANSWER " << m_nbmMaTarget.toStdString () << " (cliccato dall'operatore) non risponde, ripetizioni finite: lo lascio");
  m_nbmMaLeft.insert (Radio::base_callsign (m_nbmMaTarget), QDateTime::currentMSecsSinceEpoch ());
  m_nbmMaTarget.clear ();
  nbmMaForgetChosen ();
  m_nbmMaTries = 0;
  m_nbmMaTxTo.clear ();
}

bool MainWindow::nbmMaNextChosen ()
{
  if (!nbmMaChosenActive ()) return false;
  int const row = nbm::ma::pickNext (m_nbmMaQueue, [this] (NbmMaEntry const& q) {
      return nbmExitAtEndAllows (q.call) && nbm::ma::waitsForMe (q) && !q.line.isEmpty () && Radio::base_callsign (q.call) != Radio::base_callsign (m_nbmMaTarget);
    });
  if (row < 0) return false;
  auto const next = m_nbmMaQueue[row].call;
  bool const clicked = m_nbmMaQueue[row].clicked;
  nbmMaChosenLeft ();
  nbmMaAnswerNow (row, clicked ? QStringLiteral ("cliccato prima") : QStringLiteral ("QSO a meta'"));
  if (!clicked) m_nbmMaChosen.clear ();   // mi chiama lui: valgono le prove della MA
  return m_nbmMaTarget == next;
}

// quante chiamate si fanno al massimo a chi ha scelto l'operatore, solo da mostrare: senza limite di ripetizioni (0) il
// tetto e' il watchdog
int MainWindow::nbmMaRepeatsShown () const
{
  int const repeats = m_settings->value ("NBM/AutoSeqRepeats", 4).toInt ();
  if (repeats > 0) return repeats;
  return m_config.watchdog () > 0 ? qMax (1, int (m_config.watchdog () * 60 / (2.0 * (m_TRperiod > 0 ? m_TRperiod : 15.0)))) : 99;
}

QPair<int, int> MainWindow::nbmMaTargetTries () const
{
  if (!nbmMaChosenActive ()) return {m_nbmMaTries, nbm::ma::triesLimit (m_nbmMa.tries, m_nbmMaTargetAnswered)};
  int const limit = nbmMaRepeatsShown ();
  return {qBound (0, m_nbmRepeatCount - 1, limit - 1), limit};
}

int MainWindow::nbmMaSlotLimit (NbmMaSlot const& sl) const
{
  return sl.clicked && SpecOp::NONE == m_specOp ? nbmMaRepeatsShown () : nbm::ma::triesLimit (m_nbmMa.tries, nbm::ma::slotAnswered (sl));
}

// «rispondi subito» a una stazione della coda (tacca del waterfall o doppio clic nell'elenco MA).
// IC8TEM-Claude (4/12, IC8TEM: «rispondi subito non fa salire dalla coda la stazione ma la cancella»): con
// gli slot simultanei il bersaglio seriale m_nbmMaTarget non lo usa nessuno e la stazione spariva. Ora con
// gli slot va in cima alla coda e prende il primo slot libero (subito, se ce n'e' uno); in seriale si
// risponde come dalla coda (TX accesa, mai dopo Halt, watchdog o errore). Senza riga decodificata
// (rimessa in coda dalla tacca) anche in seriale va in cima alla coda.
// 6/12 (revisione): stessa strada anche per il doppio clic nell'elenco MA (prima con gli slot la stazione spariva).
void MainWindow::nbmMaAnswerNow (int row, QString const& how)
{
  if (row < 0 || row >= m_nbmMaQueue.size ()) return;
  if (!nbmExitAtEndAllows (m_nbmMaQueue[row].call)) return;   // voce 935: si chiude a fine QSO, nessuno di nuovo
  m_nbmMaQueue[row].clicked = true;   // voce 694: anche dall'elenco e dalla tacca e' una scelta dell'operatore
  if (nbmMaSlotsEffective () > 1 || m_nbmMaQueue[row].line.isEmpty ())
    {
      auto const call = m_nbmMaQueue[row].call;
      // revisione: ora attuale, con 0 la pulizia della coda (>16 periodi) la cancellava (nbm::ma::promoteToTop)
      nbm::ma::promoteToTop (m_nbmMaQueue, row, QDateTime::currentMSecsSinceEpoch ());
      LOG_INFO ("MULTI ANSWER rispondo subito a " << call.toStdString () << " (" << how.toStdString ()
                << "): in cima alla coda (se trasmette nel mio stesso periodo aspetta che si liberino gli slot)");
      int const busy = nbm::ma::busySlots (m_nbmMaSlots, m_nbmMaPeriod);
      // slot libero e niente TX in corso: entra subito nei messaggi. Voce 555 (22/12, IC8TEM: «mi serve cambio in corsa»):
      // a TX in corso si cambia subito solo se in aria c'e' il CQ (nbmTxSwitchMaClicked); con altri QSO in aria l'onda
      // non si tocca (la potenza e i messaggi degli altri cambierebbero a meta') ed entra al prossimo periodo. Solo se il
      // periodo in decodifica e' gia' stato elaborato: a meta' della prima passata di un periodo nuovo
      // (m_nbmDecodeFinalPass ancora del periodo prima) chiuderebbe slot prima di leggere le risposte.
      if (m_transmitting) nbmTxSwitchMaClicked (call);
      else if (nbmMaSlotsEffective () > 1 && busy < nbmMaSlotsEffective ()
          && m_nbmMaMultiPeriod == m_nbmMaPeriod
          && !(!m_auto && (m_tx_watchdog || m_nbmMaHalt)))
        nbmMaMultiStep ();
      nbmMaRefresh ();
      return;
    }
  nbmTxSwitchOweConfirmed ();   // voce 587: il QSO di prima, se lui ha gia' chiuso e il mio 73 non e' partito
  auto const e = m_nbmMaQueue.takeAt (row);
  nbmMaTargetYields (e.call);   // voce 695
  m_nbmMaTargetEntry = e;
  m_nbmMaChosen = Radio::base_callsign (e.call);   // voce 694
  m_nbmMaTarget = e.call;
  m_nbmMaTries = 0;
  // voce 499: a meta' del suo periodo la sua chiamata gia' in aria col rapporto contera' come risposta (4 prove
  // invece di 3): caso raro lasciato apposta, vedi nbm::ma::answeredNow
  m_nbmMaTargetSince = m_nbmMaPeriod;
  m_nbmMaTargetAnswered = e.qso || e.answered;
  m_nbmMaTxTo.clear ();
  bool const cqAfterQso = m_nbmMaCqAfterQso;
  m_nbmMaCqAfterQso = false;
  LOG_INFO ("MULTI ANSWER rispondo subito a " << e.call.toStdString () << " (" << how.toStdString () << ")");
  {
    QScopedValueRollback<bool> op {m_nbmMaOperatorStep, true};   // voce 555: scelta dell'operatore, in aria subito
    if (!nbmMaReplyTo (e))
      {
        m_nbmMaTarget.clear ();
        nbmMaForgetChosen ();   // voce 694
        m_nbmMaCqAfterQso = cqAfterQso;
        nbmMaRefresh ();
        return;   // voce 589: niente TX col messaggio di prima
      }
  }
  if (!m_auto && !m_tx_watchdog && !m_nbmMaHalt) auto_tx_mode (true);
  nbmMaRefresh ();
}

// percorso seriale (uno slot): risposta alla stazione della coda come un doppio clic sulla sua riga.
// IC8TEM-Claude (6/12, IC8TEM: «devi partire dal messaggio tx1 e non dal tx2»): cliccata dall'operatore e non mi
// chiamava: Tx1, se l'operatore non lo salta (voce 658: prima partiva dal Tx1 anche con Tx1 saltato).
// Voce 589: la riga entrata in coda col «?» del Motore sensibile si legge come sicura (chi mi chiama si accetta con la MA
// accesa, 4/12); prima si scartava e partiva il messaggio vecchio. Falso = la stazione non e' diventata il DX.
bool MainWindow::nbmMaReplyTo (NbmMaEntry const& e)
{
  QScopedValueRollback<bool> selectionContext {m_bDoubleClicked, true};
  // 6/12 (revisione): un «Chiama col rapporto (Tx2)» di un QSO precedente non vale per la stazione nuova
  // (il controllo guarda ancora il DX di prima: con la MA nessuna scelta manuale lo azzerava)
  m_nbmQsoReportFirstCall.clear ();
  if (e.tx1) LOG_INFO ("MULTI ANSWER " << e.call.toStdString () << " cliccato dall'operatore: parto dal Tx1");
  processSyntheticMessage (DecodedMessageReaction::withoutDoubtMark (DecodedText {e.line}), DecodedMessageReaction::SelectionOrigin::AutomaticSelection);
  bool const taken = Radio::base_callsign (ui->dxCallEntry->text ().trimmed ()) == Radio::base_callsign (e.call);
  if (!taken) LOG_WARN ("MULTI ANSWER " << e.call.toStdString () << ": la sua riga non si puo' seguire, lo salto («" << e.line.trimmed ().toStdString () << "»)");
  return taken;
}

// voce 658: Tx1 appena saltato: chi e' in coda e chi aspetta ancora il Tx1 passa al rapporto
void MainWindow::nbmMaSkipTx1 ()
{
  bool changed = false;
  for (auto& e : m_nbmMaQueue) if (e.tx1) {e.tx1 = false; changed = true;}
  for (auto& sl : m_nbmMaSlots) if (sl.tx1 && sl.state == 0) {sl.tx1 = false; changed = true;}
  if (changed) nbmMaRefresh ();
}

// voce 655 (CE3SX), «Pulisci DX»: a uno slot il bersaglio e' il DX del campo. Svuotato il campo la MA restava legata a lui: se
// richiamava non entrava in coda e nessuno gli rispondeva. Ora lo lascia, va avanti con la coda, e se richiama rientra come
// tutti. Vero = ci sono piu' slot al lavoro, che non dipendono dal campo del DX
bool MainWindow::nbmMaReleaseDx (QString const& call)
{
  if (!m_nbmMaOn) return false;
  if (nbmMaSlotsEffective () > 1) return !m_nbmMaSlots.isEmpty () || !m_nbmMaTxMsgs.isEmpty ();
  if (m_nbmMaTarget.isEmpty () || Radio::base_callsign (m_nbmMaTarget) != Radio::base_callsign (call)) return false;
  LOG_INFO ("MULTI ANSWER " << m_nbmMaTarget.toStdString () << " tolto dal campo del DX: lo lascio, in coda " << m_nbmMaQueue.size ());
  m_nbmMaTarget.clear ();
  nbmMaForgetChosen ();   // voce 694
  m_nbmMaTries = 0;
  m_nbmMaTxTo.clear ();
  nbmMaRefresh ();
  return false;
}

void MainWindow::nbmMaTxStarted (qint64 atMs)
{
  // atMs: inizio della TX quando non e' adesso (TX ripartita a periodo iniziato da nbmMaServeInPeriod)
  if (!m_tune && !m_hisCall.isEmpty () && m_ntx >= 1 && m_ntx <= 3)
    m_nbmMaRecent.insert (m_hisCall, QDateTime::currentMSecsSinceEpoch ());
  // IC8TEM-Claude (4/12, log IK0NHT): una prova = una TX (Tx1..Tx3) partita davvero verso il bersaglio,
  // non un periodo di decodifica: con la TX ferma o l'auto spento non si consumano prove.
  // Il bersaglio si confronta con il dxCallEntry (m_hisCall puo' restare indietro nel percorso sintetico).
  if (m_nbmMaOn && !m_tune && !m_nbmMaTarget.isEmpty () && m_ntx >= 1 && m_ntx <= 3
      && Radio::base_callsign (ui->dxCallEntry->text ().trimmed ()) == Radio::base_callsign (m_nbmMaTarget))
    {
      // IC8TEM-Claude (4/12, revisione): si ricordano prima e ultima TX non contate, cosi' una TX si conta
      // solo dopo che il periodo della risposta e' stato decodificato (sui PC lenti la decodifica del
      // periodo precedente finisce DOPO l'inizio della TX successiva)
      auto const t = atMs >= 0 ? atMs : QDateTime::currentMSecsSinceEpoch ();
      if (m_nbmMaTxTo != m_nbmMaTarget) m_nbmMaTxFirstMs = t;
      m_nbmMaTxLastMs = t;
      m_nbmMaTxTo = m_nbmMaTarget;
    }
}

bool MainWindow::nbmMaRecentlyLogged (QString const& call) const
{
  // IC8TEM-Claude (4/12, log 13:00-13:01 G4NSO: «rispondi subito» 56 s dopo la registrazione = doppione nella
  // 1.3.5; con 4 periodi la 1.3.7 lo evitava per 4 s): 10 minuti, come la pulizia dell'elenco
  // IC8TEM-Claude (22/12, voce 624, seconda revisione delle voci unite): nominativo, banda e modo, la guardia dei 10
  // minuti (m_nbmLogGuard, riempita in acceptQSO per ogni QSO nel log). Prima solo il nominativo: K1ABC fatto in 20 m e,
  // entro 10 minuti, di nuovo in 15 m con la MA a slot = RR73 in aria e QSO non registrato, senza avviso; con la voce 512
  // la guardia si riempie anche dopo un riavvio o un cambio di configurazione, e il caso diventava piu' facile
  return nbm::logguard::recentlyLogged (m_nbmLogGuard, call, nbmLogBandNow (), nbmLogModeNow (),
                                        QDateTime::currentMSecsSinceEpoch ());
}

void MainWindow::nbmMaQsoLogged (QString const& loggedCall, bool closedBefore, bool alone)
{
  // voce 624: il QSO registrato (nominativo davvero registrato, banda e modo) entra nella guardia dei 10 minuti in
  // acceptQSO, ed e' quella che nbmMaRecentlyLogged legge: la guardia a parte della MA (solo nominativo) non c'e' piu'
  if (!m_nbmMaOn) return;
  if (nbmMaSlotsEffective () > 1)   // slot simultanei: li gestisce nbmMaMultiStep
    {
      ++m_nbmMaQsos;
      // revisione 4/12: chi e' stato registrato (anche dall'auto-sequenza normale) esce dalla coda
      for (int i = m_nbmMaQueue.size () - 1; i >= 0; --i)
        if (Radio::base_callsign (m_nbmMaQueue[i].call) == Radio::base_callsign (loggedCall)) m_nbmMaQueue.removeAt (i);
      nbmMaRefresh ();
      return;
    }
  // voce 538: QSO gia' chiuso in aria al 73/RR73 (nbmMaQsoClosed, segno nel suo QsoCompletion): la MA e' gia' andata avanti
  // (magari con un altro QSO), l'OK nella finestra Log QSO arrivato dopo non tocca bersaglio, coda e attesa. E una
  // registrazione di un altro nominativo (finestra vecchia, nominativo corretto a mano) non fa avanzare il QSO in corso
  switch (nbm::ma::loggedStep (closedBefore, loggedCall, m_nbmMaTarget, m_hisCall, alone))   // voce 697
    {
    case nbm::ma::LoggedStep::AlreadyClosed:
      LOG_INFO ("MULTI ANSWER QSO con " << loggedCall.toStdString () << " registrato (chiuso in aria prima: la MA era gia' andata avanti)");
      return;
    case nbm::ma::LoggedStep::Other:
      LOG_INFO ("MULTI ANSWER QSO con " << loggedCall.toStdString () << " registrato: non e' il QSO in corso ("
                << (m_nbmMaTarget.isEmpty () ? m_hisCall : m_nbmMaTarget).toStdString () << "), la MA non cambia");
      return;
    case nbm::ma::LoggedStep::Advance:
      break;
    }
  nbmMaQsoAdvance (m_hisCall.isEmpty () ? m_nbmMaTarget : m_hisCall);
  m_nbmMaCqAfterQso = nbm::ma::cqAfterLog (m_nbmMaCqAfterQso, alone, m_auto);   // voce 697
  // voce 665: OK dato nella finestra Log QSO dopo un cambio di modo: il ritorno in CQ riguarda il modo del QSO, non quello di adesso
  if (m_openLogQso && (m_openLogQso->data.mode != nbmLogModeNow ()
                       || !nbm::ma::modeServed (m_openLogQso->data.mode, SpecOp::Q65_PILEUP == m_openLogQso->data.specOp)))
    m_nbmMaCqAfterQso = false;
}

// IC8TEM-Claude (22/12, voce 595): «lavorate oggi/ieri» (W&P, Best S+P, Nascondi, Evidenzia) e le scelte del W&P che saltano
// chi e' gia' nel log (distanza massima, dB, DXCC+Dist) guardano il testo di wsjtx.log, dove i QSO del log
// diviso non vanno. Le loro righe si tengono a parte e si riattaccano a ogni lettura
void MainWindow::nbmMaTxLogAttach (bool fresh)
{
  nbm::malog::attachLines (txLog, m_nbmMaTxAttached, m_nbmMaTxLines, fresh);
}

// All'avvio: i QSO divisi delle sessioni di prima. In un thread: il log puo' stare su un disco di rete
void MainWindow::nbmMaTxLogLoad ()
{
  QDateTime since {QDate {1970, 1, 1}, QTime {0, 0}, Qt::UTC};
  auto const erased = m_multi_settings
    ? QDateTime::fromString (m_multi_settings->common_value ("NbmMaTxLogErasedUtc").toString (), Qt::ISODate) : QDateTime {};
  if (erased.isValid ()) since = erased;   // «Cancella il log TX»: quelli di prima non contano piu'
  auto * const watcher = new QFutureWatcher<QString> {this};
  connect (watcher, &QFutureWatcher<QString>::finished, this, [this, watcher, generation = m_nbmMaTxErased] {
      auto const lines = nbm::safeResult (*watcher, QString {}, "log diviso della Multi Answer");
      watcher->deleteLater ();
      if (lines.isEmpty () || generation != m_nbmMaTxErased) return;
      m_nbmMaTxLines = lines + m_nbmMaTxLines;   // un QSO fatto intanto puo' esserci due volte: per «lavorate oggi» e' uguale
      nbmMaTxLogAttach (false);
      LOG_INFO ("MULTI ANSWER log diviso: " << lines.count ('\n') << " QSO delle sessioni di prima aggiunti a quelli di wsjtx.log");
    });
  watcher->setFuture (QtConcurrent::run ([path = m_logBook.path (), since] {return nbm::malog::earlierTxLogLines (path, since);}));
}

// IC8TEM-Claude (22/12, voce 553): log diviso della Multi Answer. Il QSO va nel file della sessione (creato al primo QSO,
// cartella MultiAnswer accanto al log) con lo stesso blocco e la stessa intestazione del log, e conta come lavorato.
// Falso se non si scrive: allora acceptQSO lo mette nel log di sempre (nessun QSO perso)
bool MainWindow::nbmMaSplitWrite (QString const& call, QString const& grid, QString const& band, QString const& mode,
                                  QByteArray const& adif)
{
  // voce 595: LogQSO non l'ha scritto in wsjtx.log, quindi conta qui (anche se poi il file a parte non si scrive e il QSO va
  // nel log di sempre: in quel caso fino alla chiusura del programma). Poco dopo la lettura dei 2 s di scheduleLogQso, che di
  // solito ci ha gia' pensato: serve quando l'operatore conferma tardi la finestra Log QSO
  m_nbmMaTxLines += nbm::malog::txLogLines (QString::fromUtf8 (adif) + QStringLiteral (" <eor>")
                                            , QDateTime {QDate {1970, 1, 1}, QTime {0, 0}, Qt::UTC});
  QTimer::singleShot (2500, this, [this] {nbmMaTxLogAttach (false);});
  if (m_nbmMaSplitFile.isEmpty ())
    {
      auto const dir = nbm::malog::folder (m_logBook.path ());
      if (!QDir {}.mkpath (dir))
        {
          LOG_WARN ("MULTI ANSWER log diviso: cartella \"" << QDir::toNativeSeparators (dir).toStdString () << "\" non creata");
          return false;
        }
      m_nbmMaSplitFile = QDir {dir}.absoluteFilePath (nbm::malog::fileName (QDateTime::currentDateTimeUtc ()));
      m_nbmMaSplitTally = {};
      LOG_INFO ("MULTI ANSWER log diviso: file della sessione \"" << QDir::toNativeSeparators (m_nbmMaSplitFile).toStdString () << "\"");
    }
  if (!m_logBook.add (call, grid, band, mode, adif, m_nbmMaSplitFile)) return false;
  ++m_nbmMaSplitTally.qsos;
  LOG_INFO ("MULTI ANSWER log diviso: " << call.toStdString () << " nel file della sessione (" << m_nbmMaSplitTally.qsos << " QSO)");
  // revisione: QSO della sessione confermato dopo lo spegnimento della MA (finestra Log QSO rimasta aperta): l'avviso di
  // fine sessione e' gia' stato dato, si ridice subito dov'e' il file, se no l'operatore non sa dove sta quel QSO
  if (!m_nbmMaOn && !m_nbmLogAtClose) nbmMaSplitSessionEnd (false);   // voce 584: alla chiusura lo dice closeEvent
  return true;
}

// fine della sessione MA col log diviso: dove sta il file e quanti QSO ci sono, con un pulsante per aprire la cartella.
// closing (voce 584): il programma si chiude e qui non si apre niente. Prima, dopo il «Si'», una finestra modale fermava
// closeEvent con TX, Multi Answer e radio ancora attive. Il file si scrive fra quelli da dire: main.cpp lo dice a chi ha
// risposto «Si'» appena la finestra non c'e' piu', se no lo dice il prossimo avvio (nbmMaSplitTellPrevious)
void MainWindow::nbmMaSplitSessionEnd (bool closing)
{
  if (m_nbmMaSplitFile.isEmpty () || !m_nbmMaSplitTally.news ()) return;
  auto const file = QDir::toNativeSeparators (m_nbmMaSplitFile);
  auto const dir = QFileInfo {m_nbmMaSplitFile}.absolutePath ();
  LOG_INFO ("MULTI ANSWER fine sessione, log diviso: " << m_nbmMaSplitTally.qsos << " QSO nel file \"" << file.toStdString () << "\"");
  // detto una volta sola; un QSO confermato dopo va ancora nello stesso file, e si ridice il totale (voce 668)
  auto const text = nbmMaSplitText (m_nbmMaSplitTally.qsos, file);
  if (closing)
    {
      auto const notice = nbm::malog::noticePath (m_config.writeable_data_dir ().absolutePath ());
      if (!nbm::malog::addNotice (notice, m_nbmMaSplitFile, m_nbmMaSplitTally.notice ()))
        LOG_WARN ("MULTI ANSWER fine sessione: avviso per il prossimo avvio non scritto in \""
                  << QDir::toNativeSeparators (notice).toStdString () << "\"");
      if (nbm::closing::tellAtExit (m_nbmUserExit, m_multi_settings && m_multi_settings->restarting ()))
        nbm::malog::farewell () = {tr ("Multi Answer log"), text, tr ("Open folder"), tr ("Close"), dir, notice};
      return;
    }
  m_nbmMaSplitTally.tell ();
  if (m_closing) return;
  // voce 668: la finestra dello stesso file ancora aperta si aggiorna, non se ne apre un'altra sopra
  if (m_nbmMaSplitEnd && m_nbmMaSplitEnd->property ("nbmFile").toString () == file)
    {
      m_nbmMaSplitEnd->setText (text);
      m_nbmMaSplitEnd->raise ();
      return;
    }
  m_nbmMaSplitEnd = nbmMaSplitBox (text, dir);
  m_nbmMaSplitEnd->setProperty ("nbmFile", file);
}

QString MainWindow::nbmMaSplitText (int qsos, QString const& nativeFile)
{
  return tr ("Multi Answer session ended: %1 QSOs are in the separate ADIF file\n%2\n\n"
             "They are not in the main log: import the file into your logging program when you want.")
    .arg (qsos).arg (nativeFile);
}

// voce 584: sessioni finite con una chiusura senza operatore (altro programma, aggiornamento, cambio di configurazione,
// Windows spento): il file si dice adesso, una volta sola
void MainWindow::nbmMaSplitTellPrevious ()
{
  if (m_closing || !nbm::interactiveSession ()) return;
  auto const path = nbm::malog::noticePath (m_config.writeable_data_dir ().absolutePath ());
  auto const list = nbm::malog::readNotices (path);
  if (list.isEmpty ()) return;
  QStringList texts;
  for (auto const& n : list)
    {
      auto const file = QDir::toNativeSeparators (n.file);
      LOG_INFO ("MULTI ANSWER, sessione di prima della chiusura: " << n.qsos << " QSO nel file \"" << file.toStdString () << "\"");
      texts << nbmMaSplitText (n.qsos, file);
    }
  nbmMaSplitBox (texts.join (QStringLiteral ("\n\n")), QFileInfo {list.last ().file}.absolutePath ());
  QFile::remove (path);
}

QMessageBox * MainWindow::nbmMaSplitBox (QString const& text, QString const& dir)
{
  auto * box = new QMessageBox {QMessageBox::Information, tr ("Multi Answer log"), text, QMessageBox::NoButton, this};
  auto * open = box->addButton (tr ("Open folder"), QMessageBox::ActionRole);
  box->addButton (QMessageBox::Close);
  box->setTextInteractionFlags (Qt::TextSelectableByMouse);
  connect (open, &QPushButton::clicked, this, [dir] {QDesktopServices::openUrl (QUrl::fromLocalFile (dir));});
  box->setAttribute (Qt::WA_DeleteOnClose);
  box->setModal (false);
  box->show ();
  return box;
}

// IC8TEM-Claude (19/12, voce 538, DK5EW): richiesta di log automatica (73/RR73 dell'auto-sequenza) con la MA a uno slot:
// il QSO e' finito in aria e la MA va avanti subito, senza aspettare l'OK della finestra Log QSO (vedi NbmMaLogic.hpp)
void MainWindow::nbmMaQsoClosed (QString const& call, QsoCompletion * context, bool automatic, bool count)
{
  if (!context || !nbm::ma::closeOnLogRequest (m_nbmMaOn, nbmMaSlotsEffective (), automatic, call, context->nbmMaClosed)) return;
  context->nbmMaClosed = true;
  LOG_INFO ("MULTI ANSWER QSO con " << call.toStdString () << " chiuso in aria (73/RR73): vado avanti senza aspettare"
            " la finestra Log QSO");
  nbmMaQsoAdvance (call, count);
}

// IC8TEM-Claude (30/12, voce 843, IZ0BTV: «in multianswer dopo qualche cq e risposta devo riabilitare la TX»): l'altro non ha
// copiato il mio RR73, ripete R+rapporto e l'RR73 riparte. Il QSO era gia' chiuso (nbmMaClosed): nessuno diceva alla MA che
// era finito di nuovo, e con la TX spenta dall'RR73 il CQ non ripartiva. Qui si libera il bersaglio senza contare un altro QSO.
// Si chiama solo per un finale ripetuto alla stessa stazione. Il CQ scelto dalla prima passata vuota il DX e con lui
// m_qsoCompletion: contesto nullo = QSO gia' chiuso; presente e non chiuso = il log deve ancora arrivare, si aspetta
// voce 857 (IZ0BTV, log 30/12 19:10:30 EA5ASM): il segno «torna al CQ» acceso non basta per uscire. Resta dal primo RR73 quando
// la scelta automatica «First» riprende la stazione, e col bersaglio occupato il CQ non ripartiva
void MainWindow::nbmMaFinalAgain ()
{
  auto const& c = m_qsoCompletion;
  if (!nbmMaServing () || nbmMaSlotsEffective () > 1 || m_nbmMaTarget.isEmpty ()
      || m_nbmTxSwitchPending.active ()
      || (c && !c->nbmMaClosed && c->matches (m_hisCall, m_mode, nominalRxBand (), m_TRperiod))
      || Radio::base_callsign (m_nbmMaTarget) != Radio::base_callsign (m_hisCall)) return;
  LOG_INFO ("MULTI ANSWER " << m_hisCall.toStdString () << ": messaggio finale ripetuto, il QSO era gia' chiuso: poi vado avanti");
  nbmMaQsoAdvance (m_hisCall, false);
}

// voce 843: dopo ogni decodifica. Con la MA accesa e la TX spenta si scrive perche', una volta per stop
void MainWindow::nbmMaTxOffNote ()
{
  if (!nbmMaServing () || m_auto) {m_nbmMaTxOffNoted = !m_auto; return;}   // solo se la TX era stata accesa
  if (m_nbmMaTxOffNoted || m_tune || QDateTime::currentMSecsSinceEpoch () < m_nbmMaHoldUntil) return;
  m_nbmMaTxOffNoted = true;
  LOG_INFO ("MULTI ANSWER TX SPENTA, causa: "
            << (m_tx_watchdog ? std::string {"tempo massimo della TX (watchdog)"}
                : m_nbmMaHalt && !m_nbmTxOffWhy.empty () ? m_nbmTxOffWhy   // senza blocco: un errore solo segnalato non c'entra
                : m_nbmMaHalt ? std::string {"fermata dal programma, vedi le righe prima"} : std::string {"spenta da sola e non riaccesa"})
            << " · " << (m_nbmMaHalt || m_tx_watchdog ? "la riabilita l'operatore" : "nessun blocco") << " · Tx" << m_ntx << ", passo " << int (m_QSOProgress)
            << ", DX «" << m_hisCall.toStdString () << "», bersaglio «" << m_nbmMaTarget.toStdString () << "», slot " << m_nbmMaSlots.size ()
            << ", in coda " << m_nbmMaQueue.size ());
}

// voce 677: il 73 del DX ha fermato l'RRR ripetuto (Q65). Il QSO e' finito: si va avanti gia' in questo periodo, e anche con
// la registrazione spenta, dove nessuno lo diceva alla MA e il CQ non ripartiva
void MainWindow::nbmMaPartner73 (QString const& call, QsoCompletion * context)
{
  if (!nbmMaServing () || nbmMaSlotsEffective () > 1 || m_mode != "Q65") return;
  nbmMaQsoClosed (call, context, true);
  if (!context->nbmMaClosed) return;
  m_nbmMaHoldUntil = 0;
  LOG_INFO ("MULTI ANSWER " << call.toStdString () << " ha mandato il 73: QSO finito, vado avanti");
}

// voce 677: prima di nbmMaComplete. Solo in Q65: in FT8/FT4 un periodo vuoto e' raro e c'e' la fase tardiva
void MainWindow::nbmMaPeriodDone (QDateTime const& start)
{
  bool const lines = m_nbmMaPeriodHasLines;
  m_nbmMaPeriodHasLines = false;
  if (lines || m_mode != "Q65" || m_diskData || !nbmMaServing () || !start.isValid ()) return;
  auto const period = nbm::ma::emptyPeriodKey (start, m_TRperiod);
  if (period == m_nbmMaPeriod) return;   // lo stesso periodo decodificato di nuovo
  m_nbmMaPeriod = period;
  m_nbmMaToMe.clear ();
  m_nbmMaSlotRx.clear ();
  m_nbmMaHeardTarget = false;
}

void MainWindow::nbmMaQsoAdvance (QString const& call, bool count)
{
  if (count) ++m_nbmMaQsos;
  for (int i = m_nbmMaQueue.size () - 1; i >= 0; --i)
    if (Radio::base_callsign (m_nbmMaQueue[i].call) == Radio::base_callsign (call)) m_nbmMaQueue.removeAt (i);
  m_nbmMaTarget.clear ();
  nbmMaForgetChosen ();   // voce 694
  m_nbmMaTries = 0;
  m_nbmMaTxTo.clear ();   // IC8TEM-Claude (4/12, log IK0NHT): la TX al QSO chiuso non e' una prova
  // voce 665: solo dove la MA lavora. In Q65 senza Pile-up e in JT65 il segno restava acceso e, tornati in FT8 sulla stessa
  // frequenza, la TX si accendeva da sola e chiamava CQ, anche ore dopo
  m_nbmMaCqAfterQso = nbmMaServing ();
  m_nbmMaCqDial = m_operatingFrequency.rx ();
  // l'RR73 (o il 73) resta in aria per tutto il periodo, poi si risponde al prossimo della coda
  // voce 196 (revisione): in Q65 EME l'RRR si ripete (voce 190) finche' arriva il 73: si aspettano le prove scelte (voce 677:
  // solo se si sta ripetendo davvero)
  m_nbmMaHoldUntil = QDateTime::currentMSecsSinceEpoch ()
    + nbm::ma::holdAfterLogMs (qint64 ((m_TRperiod > 0 ? m_TRperiod : 15.0) * 1000.0), m_mode == "Q65" && m_qsoCompletion && m_qsoCompletion->waiting (), m_nbmMa.tries);
  LOG_INFO ("MULTI ANSWER QSO " << m_nbmMaQsos << " con " << call.toStdString () << ", in coda " << m_nbmMaQueue.size ());
  nbmMaRefresh ();
}

bool MainWindow::nbmMaComplete ()
{
  if (!nbm::ma::modeServed (m_mode, SpecOp::Q65_PILEUP == m_specOp))   // voce 196: anche Q65 Pile-up (seriale)
    {
      m_nbmMaCqAfterQso = false;   // voce 665
      return false;
    }
  if (m_mode == "Q65" && !m_nbmMaOn) return false;   // voce 196 (revisione): in Q65 niente W2 (prima non girava mai)
  if (nbm::rxhop::txBlocked (m_nbmRxHopOn)) return false;   // voce 202: solo ascolto, niente coda ne' slot
  if (m_config.rig_listen_only ()) return false;            // voce 485: radio di un altro NBMODES
  auto const now = QDateTime::currentMSecsSinceEpoch ();
  qint64 const period = qint64 ((m_TRperiod > 0 ? m_TRperiod : 15.0) * 1000.0);
  for (auto it = m_nbmMaRecent.begin (); it != m_nbmMaRecent.end ();)
    it = now - it.value () > 8 * period ? m_nbmMaRecent.erase (it) : std::next (it);
  for (int i = m_nbmMaQueue.size () - 1; i >= 0; --i)
    if (now - m_nbmMaQueue[i].ms > nbm::ma::queueExpiryMs (period)) m_nbmMaQueue.removeAt (i);   // non chiama da 16 periodi (max 30 min)
  // IC8TEM-Claude (4/12, log IK0NHT): dopo 10 minuti chi era stato lasciato si puo' di nuovo adottare
  for (auto it = m_nbmMaLeft.begin (); it != m_nbmMaLeft.end ();)
    if (now - it.value () > 10 * 60 * 1000)
      {
        LOG_INFO ("MULTI ANSWER " << it.key ().toStdString () << ": passati 10 minuti da quando l'ho lasciato, si puo' riadottare");
        it = m_nbmMaLeft.erase (it);
      }
    else ++it;

  // W2 (come JTDX): stavo chiamando qualcuno che non risponde, ma risponde una stazione che avevo chiamato
  // poco prima: l'auto-sequenza segue chi ha risposto
  // 6/12 (log 13:12:30 «DH3KR non risponde, risponde DL5EAG ...: lo seguo»): con gli slot simultanei la TX e' della
  // MA e chi risponde va negli slot dalla coda; W2 cambiava il QSO dell'auto-sequenza normale sotto la MA
  if (m_nbmMa.followAnswer && m_auto && !m_hisCall.isEmpty () && !m_nbmMaHeardTarget && m_mode != "Q65"
      && !(m_nbmMaOn && nbmMaSlotsEffective () > 1)
      && !m_nbmExitAtEnd.waiting ()   // voce 935: si chiude a fine QSO, nessuno di nuovo
      && !nbmMaChosenActive ()   // voce 694: chi ha scelto l'operatore non si lascia per un altro (A33AA e DJ1FH, 22/12)
      && (m_QSOProgress == REPLYING || m_QSOProgress == REPORT))
    {
      QString best;
      qint64 bestMs = 0;
      for (auto it = m_nbmMaToMe.cbegin (); it != m_nbmMaToMe.cend (); ++it)
        {
          auto const r = m_nbmMaRecent.constFind (it.key ());
          if (r != m_nbmMaRecent.cend () && it.key () != m_hisCall && r.value () > bestMs) {best = it.key (); bestMs = r.value ();}
        }
      if (!best.isEmpty ())
        {
          LOG_INFO ("W2 auto-sequenza: " << m_hisCall.toStdString () << " non risponde, risponde " << best.toStdString ()
                    << " che avevo chiamato prima: lo seguo");
          if (m_nbmMaOn)
            {
              m_nbmMaTarget = best; m_nbmMaTries = 0; m_nbmMaTxTo.clear ();
              nbmMaForgetChosen ();   // voce 694
              m_nbmMaTargetSince = m_nbmMaPeriod; m_nbmMaTargetAnswered = true;   // voce 499: mi ha risposto
            }
          QScopedValueRollback<bool> selectionContext {m_bDoubleClicked, true};
          processSyntheticMessage (DecodedMessageReaction::withoutDoubtMark (DecodedText {m_nbmMaToMe.value (best)}), DecodedMessageReaction::SelectionOrigin::AutomaticSelection);
          nbmMaRefresh ();
          return true;
        }
    }

  if (!m_nbmMaOn || nbmMaSlotsEffective () > 1) m_nbmMaWait73Ms = 0;   // voce 587: l'attesa vale solo a uno slot
  if (!m_nbmMaOn) return false;
  if (nbmMaSlotsEffective () > 1) return nbmMaMultiStep ();
  // voce 677: QSO chiuso col mio RRR che si ripete. Se il DX si fa ancora sentire l'attesa riparte, se no finite le prove si
  // lascia e tocca al prossimo della coda o al CQ
  auto rrr = nbm::ma::RrrWait::None;
  if (m_mode == "Q65" && m_qsoCompletion && m_qsoCompletion->matches (m_hisCall, m_mode, nominalRxBand (), m_TRperiod))
    {
      bool const repeats = m_qsoCompletion->waiting ();
      if (m_qsoCompletion->nbmMaClosed && repeats && m_nbmMaHeardTarget)
        m_nbmMaHoldUntil = now + nbm::ma::holdAfterLogMs (period, true, m_nbmMa.tries);
      rrr = nbm::ma::rrrWait (m_qsoCompletion->nbmMaClosed, repeats
                              , m_qsoCompletion->phase == QsoCompletion::Phase::TimedOut, now, m_nbmMaHoldUntil);
    }
  bool const rrrOver = rrr == nbm::ma::RrrWait::Over;
  // voce 555: anche mentre un RR73/73 entrato in aria a periodo iniziato aspetta la fine della TX per registrarsi
  if (!rrrOver && (now < m_nbmMaHoldUntil || (m_transmitting && (m_ntx == 4 || m_ntx == 5 || m_nbmTxSwitchPending.active ()))))
    {
      LOG_INFO ("MULTI ANSWER attendo la fine dell'RR73/73");
      return true;
    }
  // #1 (IC8TEM 3/12 "Sempre Multi Answer"): quando MA e' attivo prende in carico e conta
  // OGNI QSO. Se c'e' un QSO in corso (progressione oltre la chiamata) e MA non ha ancora
  // un target, lo adotta dal dxCallEntry: cosi' lo gestisce e lo conta (nbmMaQsoLogged)
  // anche quando la risposta al CQ l'ha avviata l'auto-sequenza normale.
  // IC8TEM-Claude (4/12, log IK0NHT): si adotta solo se il DX ci ha davvero risposto (REPORT o oltre).
  // Prima bastava REPLYING (Tx1 dopo un doppio clic su un CQ): MA "adottava" una semplice chiamata
  // dell'operatore (3A2LF). E chi MA ha appena lasciato non si riadotta per 10 minuti.
  // IC8TEM-Claude (4/12, revisione): un lasciato che risponde di nuovo si riprende (altrimenti la coda o il
  // CQ lo scavalcherebbero a meta' QSO e il QSO andrebbe perso)
  if (m_nbmMaHeardTarget && !m_nbmMaLeft.isEmpty ())
    {
      auto const b = Radio::base_callsign (ui->dxCallEntry->text ().trimmed ());
      if (!b.isEmpty () && Radio::base_callsign (m_hisCall) == b && m_nbmMaLeft.remove (b))
        LOG_INFO ("MULTI ANSWER " << b.toStdString () << " risponde dopo che l'avevo lasciato: lo riprendo");
    }
  bool const dxAnswered = m_QSOProgress == REPORT || m_QSOProgress == ROGER_REPORT || m_QSOProgress == ROGERS;
  if (rrrOver) LOG_INFO ("MULTI ANSWER " << m_hisCall.toStdString () << ": nessun 73 dopo le prove dell'RRR, vado avanti");
  if (m_nbmMaTarget.isEmpty () && dxAnswered && !rrrOver)
    {
      auto const dc = ui->dxCallEntry->text ().trimmed ();
      if (!dc.isEmpty () && !m_nbmMaLeft.contains (Radio::base_callsign (dc)))
        {
          m_nbmMaTarget = dc;
          nbmMaForgetChosen ();   // voce 694
          m_nbmMaTries = 0;
          m_nbmMaTargetSince = m_nbmMaPeriod;   // voce 499: il DX mi ha gia' risposto (REPORT o oltre)
          m_nbmMaTargetAnswered = true;
          m_nbmMaTxTo.clear ();
          LOG_INFO ("MULTI ANSWER adotto il QSO in corso (sempre MA): " << dc.toStdString ());
        }
    }
  // NBMODES-IC8TEM (3/12): fix "in W&P+ l'auto-sequenza si sballa dopo l'aggancio".
  // L'aggancio al target va rilevato dal dxCallEntry (che l'iniezione sintetica imposta
  // sempre, via effetto SetDxCall), NON da m_hisCall (che il percorso sintetico puo'
  // lasciare indietro, perche' viene scritto solo dal lookup/log). Con m_hisCall la
  // guardia falliva, si rientrava nel ramo "ri-seleziona" e si re-iniettava la riga
  // vecchia del target: la sequenza si azzerava a Tx1 a ogni periodo. L'auto-sequenza
  // standard, invece, aggancia gia' il partner su dxCallEntry, quindi avanza da sola:
  // qui basta NON interferire finche' il QSO del target e' in corso.
  bool const workingTarget = !m_nbmMaTarget.isEmpty ()
    && Radio::base_callsign (ui->dxCallEntry->text ()) == Radio::base_callsign (m_nbmMaTarget);
  bool gaveUpNow = false;   // IC8TEM-Claude (4/12, revisione): bersaglio lasciato in questo passaggio
  // voce 587: il corrispondente ha chiuso e il mio 73 deve ancora partire (dopo, l'auto-sequenza e' gia' al Tx6 o il
  // bersaglio e' chiuso da nbmMaQsoClosed): prima il 73, poi il prossimo della coda
  bool my73Due = m_QSOProgress == SIGNOFF && m_ntx == 5 && workingTarget;
  if (m_QSOProgress == SIGNOFF && m_ntx == 5 && m_nbmMaTarget.isEmpty () && nbmTxSwitchConfirmed (m_hisCall))
    {
      auto const context = currentQsoCompletion ();   // QSO cominciato prima di accendere la MA: mai adottato
      my73Due = context->logState == QsoCompletion::LogState::None && !context->nbmMaClosed;
    }
  bool const waited73 = m_nbmMaWait73Ms > 0;
  if (nbm::ma::waitForMy73 (my73Due, m_auto, m_nbmMaWait73Ms, now, period))
    {
      if (!waited73) LOG_INFO ("MULTI ANSWER " << m_hisCall.toStdString () << " ha chiuso: prima parte il mio 73, poi il prossimo della coda (" << m_nbmMaQueue.size () << ")");
      nbmMaRefresh ();
      return true;
    }
  // QSO in corso con il bersaglio: prove senza risposta (senza re-iniettare nulla)
  if (workingTarget && m_QSOProgress != CALLING && m_QSOProgress != SIGNOFF)
    {
      auto const yield = m_nbmMaYield ? nbm::ma::yieldStep (m_nbmMaTargetAnswered, nbmMaChosenWaits (false), m_auto) : nbm::ma::Yield::Never;
      if (yield == nbm::ma::Yield::Never) m_nbmMaYield = false;   // voce 695
      if (yield == nbm::ma::Yield::Now)
        {
          nbmMaTargetYields ({});
          gaveUpNow = true;
        }
      else {
      if (m_nbmMaHeardTarget) {m_nbmMaTries = 0; return true;}
      if (nbmMaChosenActive ()) {nbmMaRefresh (); return true;}   // voce 694: contano le ripetizioni delle Impostazioni
      // voce 499 (IC8TEM: «3 solo se non ha mai risposto»): chi non mi ha mai risposto si lascia dopo 3 prove
      int const maxTries = nbm::ma::triesLimit (m_nbmMa.tries, m_nbmMaTargetAnswered);
      // IC8TEM-Claude (4/12, log IK0NHT): si conta una prova solo se dall'ultimo conteggio e' partita
      // una TX verso il bersaglio (nbmMaTxStarted), al massimo una per periodo decodificato
      qint64 const decodedStart = (now - period / 2) / period * period;   // inizio del periodo appena decodificato
      // IC8TEM-Claude (4/12, revisione): una prova per periodo (il decoder FT8 finisce a piu' passate), ma si
      // lascia solo all'ultima passata: la risposta debole arriva spesso solo nella finale (~15,5 s)
      if (m_nbmMaTriedPeriod == m_nbmMaPeriod)
        {
          if (m_nbmMaTries < maxTries || (m_nbmMaTries == maxTries && !m_nbmDecodeFinalPass)) return true;
        }
      else
        {
          if (m_nbmMaTxTo != m_nbmMaTarget || m_nbmMaTxFirstMs >= decodedStart) return true;   // nessuna TX, o risposta non ancora decodificabile
          m_nbmMaTriedPeriod = m_nbmMaPeriod;
          if (m_nbmMaTxLastMs > m_nbmMaTxFirstMs) m_nbmMaTxFirstMs = m_nbmMaTxLastMs; else m_nbmMaTxTo.clear ();
          // se la finale non arriva (decoder occupato) si lascia al periodo dopo
          ++m_nbmMaTries;
          if (m_nbmMaTries < maxTries || (m_nbmMaTries == maxTries && !m_nbmDecodeFinalPass)) {nbmMaRefresh (); return true;}
        }
      LOG_INFO ("MULTI ANSWER " << m_nbmMaTarget.toStdString () << " non risponde dopo " << m_nbmMaTries << " prove"
                << (m_nbmMaTargetAnswered ? "" : " (non mi ha mai risposto)") << ": lo lascio"
                << " (non lo riadotto per 10 minuti; se mi richiama torna in coda)");
      m_nbmMaLeft.insert (Radio::base_callsign (m_nbmMaTarget), now);   // IC8TEM-Claude (4/12, log IK0NHT)
      gaveUpNow = true;
      m_nbmMaTarget.clear ();
      nbmMaForgetChosen ();   // voce 694
      m_nbmMaTries = 0;
      }
    }
  // IC8TEM-Claude (4/12, log IK0NHT): un QSO lasciato da MA (ancora nel dxCallEntry) non e' "dell'operatore":
  // la coda deve poter avanzare al prossimo che chiama, come prima faceva il giro adotto/lascio
  else if (!rrrOver && !workingTarget && m_QSOProgress != CALLING && m_QSOProgress != SIGNOFF
           && (!m_hisCall.isEmpty () || !ui->dxCallEntry->text ().trimmed ().isEmpty ())
           && !(dxAnswered && m_nbmMaLeft.contains (Radio::base_callsign (ui->dxCallEntry->text ().trimmed ()))))
    return false;   // QSO in corso ma non del target (scelto dall'operatore): non si interviene
  // IC8TEM-Claude (4/12, revisione): dopo Halt, watchdog o errore MA non riaccende la TX per il prossimo della coda
  // (prima lo faceva: stessa regola della Caccia, la riabilita solo l'operatore)
  if (!m_auto && (m_tx_watchdog || m_nbmMaHalt))
    {
      nbmMaRefresh ();
      return false;
    }
  // voce 927: tempo senza operatore scaduto, si chiude il QSO in corso e basta
  if (m_nbmAway.finishing ())
    {
      nbmMaRefresh ();
      return false;
    }
  // il prossimo della coda
  nbmMaTrendRefresh ();   // IC8TEM-Claude (10/12, voce 182): andamento dell'SNR aggiornato prima della scelta
  int const best = nbm::ma::pickNext (m_nbmMaQueue, [this] (NbmMaEntry const& q) {   // voce 694: prima chi ha scelto l'operatore
      return nbmExitAtEndAllows (q.call) && !(q.call == m_hisCall && !m_nbmMaTarget.isEmpty ());
    });
  if (best >= 0)
    {
      if (my73Due) nbmTxSwitchOweConfirmed ();   // voce 587: 73 mai partito, il QSO confermato va nel log lo stesso
      auto const e = m_nbmMaQueue.takeAt (best);
      m_nbmMaTargetEntry = e;
      m_nbmMaChosen = e.clicked ? Radio::base_callsign (e.call) : QString {};   // voce 694
      m_nbmMaYield = false;
      m_nbmMaTarget = e.call;
      m_nbmMaTries = 0;
      m_nbmMaTargetSince = m_nbmMaPeriod;            // voce 499
      m_nbmMaTargetAnswered = e.qso || e.answered;   // a meta' QSO (R+rapporto/RRR): vale l'impostazione
      m_nbmMaTxTo.clear ();
      bool const cqAfterQso = m_nbmMaCqAfterQso;
      m_nbmMaCqAfterQso = false;
      LOG_INFO ("MULTI ANSWER rispondo a " << e.call.toStdString () << " (" << e.snr << " dB, " << e.km << " km"
                << (e.tag.isEmpty () ? std::string {} : ", " + e.tag.toStdString ()) << "), in coda " << m_nbmMaQueue.size ());
      if (!nbmMaReplyTo (e))
        {
          // voce 589: resta com'era, alla prossima passata tocca al prossimo della coda (o al CQ)
          m_nbmMaTarget.clear ();
          nbmMaForgetChosen ();   // voce 694
          m_nbmMaCqAfterQso = cqAfterQso;
          nbmMaRefresh ();
          return true;
        }
      if (!m_auto) auto_tx_mode (true);
      nbmMaRefresh ();
      return true;
    }
  // coda vuota dopo un QSO: si torna al CQ
  // IC8TEM-Claude (4/12, revisione): anche dopo aver lasciato chi non risponde (di solito in REPORT/ROGER_REPORT):
  // prima l'auto-sequenza continuava a chiamarlo fino al watchdog, senza piu' contare le prove
  // (in qualunque stato, anche REPLYING, ma solo nel passaggio in cui MA lo lascia: un QSO avviato dopo
  // dall'operatore con la stessa stazione non viene toccato)
  bool const leftInDx = gaveUpNow || rrrOver;   // voce 677
  // IC8TEM-Claude (4/12, collaudo passo 4 «coda vuota: torna in CQ (seriale)» NON VA, 07:52z): dopo l'RR73 la
  // sequenza standard spegne la TX e seleziona gia' Tx6 (m_ntx == 6), quindi qui non si entrava e la TX restava
  // spenta fino a un clic dell'operatore. Dopo un QSO chiuso dalla MA si torna in CQ con la TX accesa
  // (Halt, watchdog o errore sono gia' esclusi sopra: li' la riaccende solo l'operatore)
  // (revisione: cambiata banda o frequenza dopo il QSO, la TX non si riaccende da sola sulla nuova)
  if (m_nbmMaCqAfterQso)
    {
      auto const dial = m_operatingFrequency.rx ();
      auto const moved = dial > m_nbmMaCqDial ? dial - m_nbmMaCqDial : m_nbmMaCqDial - dial;
      if (moved > 10000)
        {
          m_nbmMaCqAfterQso = false;
          LOG_INFO ("MULTI ANSWER frequenza cambiata dopo l'ultimo QSO: niente CQ automatico");
        }
    }
  bool const afterQso = m_nbmMaCqAfterQso && m_nbmMaTarget.isEmpty ();
  if (m_nbmMaTarget.isEmpty () && (m_ntx != 6 || afterQso)
      && (m_QSOProgress == CALLING || m_QSOProgress == SIGNOFF || m_QSOProgress == ROGERS || leftInDx || afterQso))
    {
      ui->dxCallEntry->clear ();
      ui->dxGridEntry->clear ();
      genStdMsgs (m_rpt);
      nbmTxSwitchAutoCq (true);   // voce 555
      m_nbmMaCqAfterQso = false;
      if (afterQso && !m_auto) auto_tx_mode (true);
      LOG_INFO ("MULTI ANSWER coda vuota: torno al CQ" << (afterQso ? " (TX accesa)" : ""));
    }
  nbmMaRefresh ();
  return false;
}

void MainWindow::nbmMaRefresh ()
{
  // bozzetto Multi Answer 4 (approvato 1/12 20:11): tacche sul waterfall. Colore = passo del QSO:
  // blu rapporto, verde RR73/73, arancio nessuna risposta (2a prova o piu'), grigio attesa di un periodo;
  // chi e' in coda: tacca tratteggiata grigia
  if (m_wideGraph)
    {
      QVector<CPlotter::NbmMark> marks;
      if (m_nbmMaOn && nbm::ma::modeServed (m_mode, SpecOp::Q65_PILEUP == m_specOp))   // voce 196: tacche anche nel Q65 Pile-up
        {
          auto mark = [this] (int k, QString const& call, int state, int tries, int maxTries, int hz, bool tx1 = false, bool bye = false) {
              CPlotter::NbmMark m;
              m.hz = hz;
              QColor const blue {0x1F, 0x6F, 0xD1}, green {0x13, 0x96, 0x50}, orange {0xd9, 0x8a, 0x00}, grey {0x8a, 0x94, 0xa6};
              m.color = state == 2 ? grey : state == 1 ? green : tries > 0 ? orange : blue;
              QString const step = state == 2 ? tr ("wait") : state == 1 ? (bye ? QStringLiteral ("73") : QStringLiteral ("RR73"))
                : tx1 ? QStringLiteral ("Tx1") : tr ("report");
              m.text = QStringLiteral ("%1 %2 · %3 · %4/%5").arg (k).arg (call, step).arg (tries + 1).arg (maxTries);
              m.key = QStringLiteral ("slot:") + call;
              QString last;
              for (auto const& t : m_nbmMaTxMsgs)
                if (t.first.contains (Radio::base_callsign (call))) {last = t.first; break;}
              QString grid;
              for (auto const& sl : m_nbmMaSlots) if (sl.call == call) grid = sl.grid;
              m.tip = tr ("Slot %1: %2%3\nStep: %4 · try %5 of %6\nLast message sent: %7\nClick: select · right click: close, repeat, back to queue")
                .arg (k).arg (call).arg (grid.isEmpty () ? QString {} : QStringLiteral ("  ") + grid)
                .arg (step).arg (tries + 1).arg (maxTries).arg (last.isEmpty () ? QStringLiteral ("—") : last);
              return m;
            };
          int const txHz = ui->TxFreqSpinBox->value ();
          if (!m_nbmMaSlots.isEmpty ())
            {
              int k = 0;
              for (auto const& sl : m_nbmMaSlots)
                {
                  ++k;
                  int hz = txHz + nbm::ma::slotStepHz (m_mode) * (k - 1);
                  for (auto const& t : m_nbmMaTxMsgs)
                    {
                      auto const tm = QString {t.first}.remove ('<').remove ('>');   // 6/12: Tx1 «<SUO> MIO ...»
                      if (tm.startsWith (sl.call + ' ') || tm.contains (' ' + Radio::base_callsign (sl.call) + ' ')
                          || tm.startsWith (Radio::base_callsign (sl.call) + ' '))
                        {hz = t.second + m_operatingFrequency.audioOffset (); break;}
                    }
                  marks << mark (k, sl.call, sl.state, sl.tries, nbmMaSlotLimit (sl), hz, sl.tx1, sl.bye);
                }
            }
          else if (!m_nbmMaTarget.isEmpty ())
            {
              auto const t = nbmMaTargetTries ();
              marks << mark (1, m_nbmMaTarget, 0, t.first, t.second, txHz);
            }
          int n = 0;
          for (auto const& e : m_nbmMaQueue)
            {
              if (++n > 6) break;
              CPlotter::NbmMark m;
              m.hz = e.hz;
              m.dashed = true;
              m.color = QColor {0x8a, 0x94, 0xa6};
              m.text = tr ("queue %1 · %2").arg (n).arg (e.call);
              m.key = QStringLiteral ("queue:") + e.call;
              m.tip = tr ("In queue, position %1: %2\n%3 dB · %4 Hz%5%6\nClick: select · right click: answer now, remove")
                .arg (n).arg (e.call).arg (e.snr).arg (e.hz)
                .arg (e.km >= 0 ? QStringLiteral (" · %1 km").arg (e.km) : QString {})
                .arg (e.tag.isEmpty () ? QString {} : QStringLiteral (" · ") + e.tag);
              marks << m;
            }
        }
      m_wideGraph->setNbmMarks (marks);
    }
  if (m_nbmMaList)
    {
      QStringList rows, keys;   // keys: come le tacche del waterfall ("slot:CALL" / "queue:CALL"), per il tasto destro
      if (!m_nbmMaSlots.isEmpty ())
        {
          int k = 0;
          for (auto const& sl : m_nbmMaSlots)
            {
              rows << tr ("▶ slot %1 %2 %3 · try %4/%5").arg (++k).arg (sl.call, -10)
                        .arg (sl.state == 0 ? (sl.tx1 ? QStringLiteral ("Tx1") : tr ("report"))
                             : sl.state == 1 ? nbm::ma::finalWord (sl) : tr ("closing"))
                        .arg (sl.tries + 1).arg (nbmMaSlotLimit (sl));
              keys << QStringLiteral ("slot:") + sl.call;
            }
        }
      else if (!m_nbmMaTarget.isEmpty ())
        {
          auto const t = nbmMaTargetTries ();
          rows << tr ("▶ %1  slot 1 · try %2/%3").arg (m_nbmMaTarget).arg (t.first + 1).arg (t.second);
          keys << QStringLiteral ("slot:") + m_nbmMaTarget;
        }
      int n = 0;
      for (auto const& e : m_nbmMaQueue)
        {
          rows << QStringLiteral ("%1 %2 %3 %4 %5 %6").arg (++n, 2).arg (e.call, -10).arg (e.snr, 3).arg (e.hz, 4)
                    .arg (e.km >= 0 ? QString::number (e.km) + " km" : QString {}, 8).arg (e.tag);
          keys << QStringLiteral ("queue:") + e.call;
        }
      QStringList now;
      for (int i = 0; i < m_nbmMaList->count (); ++i) now << m_nbmMaList->item (i)->data (Qt::UserRole).toString () + '\n' + m_nbmMaList->item (i)->text ();
      QStringList want;
      for (int i = 0; i < rows.size (); ++i) want << keys[i] + '\n' + rows[i];
      if (now != want)
        {
          m_nbmMaList->clear ();
          for (int i = 0; i < rows.size (); ++i)
            {
              auto * it = new QListWidgetItem {rows[i], m_nbmMaList};
              it->setData (Qt::UserRole, keys[i]);
            }
        }
      m_nbmMaList->setVisible (m_nbmMaOn);
    }
  if (m_nbmMaOptBtn) m_nbmMaOptBtn->setVisible (m_nbmMaOn);   // pillola opzioni visibile con Multi Answer attivo
  if (m_nbmMaStatus)
    {
      m_nbmMaStatus->setVisible (m_nbmMaOn);
      int const eff = nbmMaSlotsEffective ();
      m_nbmMaStatus->setText (eff > 1
          ? tr ("<b style='color:#1F6FD1'>Multi Answer active</b> · %1 slots of %2 in use · in queue <b>%3</b> · QSOs in this session %4 · power per slot %5 dB")
              .arg (m_nbmMaSlots.size ()).arg (eff).arg (m_nbmMaQueue.size ()).arg (m_nbmMaQsos)
              .arg (QString::number (20.0 * std::log10 (1.0 / qMax (1, int (qMax (m_nbmMaSlots.size (), m_nbmMaTxMsgs.size ())))), 'f', 1))
          : tr ("<b style='color:#1F6FD1'>Multi Answer active</b> · in queue <b>%1</b> · QSOs in this session %2 · 1 slot (LZ2HV limits, FT8 Activity or 1 chosen)")
              .arg (m_nbmMaQueue.size ()).arg (m_nbmMaQsos));
      // IC8TEM-Claude (4/12, revisione): durante l'RR73 il pulsante TX e' gia' spento, ma a coda vuota si torna in CQ:
      // si dice, e come fermarlo
      if (m_nbmMaCqAfterQso && eff <= 1 && m_nbmMaQueue.isEmpty () && m_nbmMaTarget.isEmpty () && !m_nbmMaHalt)
        m_nbmMaStatus->setText (m_nbmMaStatus->text () + QStringLiteral ("<br>") + tr ("Queue empty: CQ follows after the RR73 (Halt to stop)").toHtmlEscaped ());
      // IC8TEM-Claude (4/12, collaudo): dopo Halt, watchdog o errore la MA aspetta; prima non si vedeva
      // e si continuava a mettere in coda stazioni che non partivano mai
      if (!m_auto && (m_tx_watchdog || m_nbmMaHalt))
        m_nbmMaStatus->setText (QStringLiteral ("<b style='color:#d93025'>%1</b><br>").arg (
            tr ("TX stopped (Halt, watchdog or error): press Enable TX to restart from CQ").toHtmlEscaped ())
                                + m_nbmMaStatus->text ());
    }
  nbmRefreshCompactMa ();   // IC8TEM-Claude (8/12, voce 60): scheda Multi Answer della vista compatta G19
}

// ------------------------------------------------------------------------------------------------
// Slot simultanei (M1/M2): come il Fox di WSJT-X, piu' QSO nello stesso periodo, ognuno sulla sua frequenza
// audio (60 Hz l'uno dall'altro, 100 in FT4), in un'onda sola. Senza sblocco valgono i limiti di LZ2HV.

// voce 884: con gli slot appena portati a uno e QSO ancora aperti negli slot vale ancora il passo a slot (2), finche' gli RR73
// sono partiti; quanti segnali vanno in aria lo dice nbmMaSlotsAllowed
int MainWindow::nbmMaSlotsEffective () const
{
  int const n = nbmMaSlotsAllowed ();
  return nbmMaDraining (n) ? 2 : n;
}

bool MainWindow::nbmMaDraining (int allowed) const
{
  return m_nbmMaOn && (m_mode == "FT8" || m_mode == "FT4")
    && nbm::ma::slotsDraining (allowed, m_nbmMaSlots.size (), m_operatingFrequency.rx (), m_nbmMaMultiDial);
}

int MainWindow::nbmMaSlotsAllowed () const
{
  if (!m_nbmMaOn || (m_mode != "FT8" && !(m_mode == "FT4" && m_nbmMa.ft4Slots))) return 1;   // voce 860
  if (m_nbmFt8Activity && m_nbmFt8Activity->isChecked ()) return 1;          // FT8 Activity: un solo slot
  int const n = qBound (1, m_nbmMa.maxSlots, 5);
  if (n <= 1 || m_nbmMa.unlock) return n;
  // limiti di LZ2HV: VHF e oltre (Europa) e sottobande HF standard (entro 4 kHz da una frequenza dell'elenco)
  auto const dial = m_operatingFrequency.rx ();
  if (dial >= 50000000ull) return 1;
  for (auto const& f : m_config.frequencies ()->frequency_list ())
    {
      auto const d = f.frequency_ > dial ? f.frequency_ - dial : dial - f.frequency_;
      if (d < 4000) return 1;
    }
  return n;
}

void MainWindow::nbmMaLogSlot (NbmMaSlot const& sl)
{
  m_nbmTxSwitchOwed.take (Radio::base_callsign (sl.call));   // voce 555: registrato qui, niente piu' in sospeso
  // come il Fox: si registra quando parte l'RR73
  m_hisCall = sl.call;
  m_hisGrid = sl.grid;
  m_rptSent = sl.sent;
  m_rptRcvd = sl.rcvd;
  LOG_INFO ("MULTI ANSWER registro " << sl.call.toStdString () << " " << sl.grid.toStdString () << " mandato " << sl.sent.toStdString ()
            << " ricevuto " << sl.rcvd.toStdString ());
  // voce 553: la richiesta viene dalla MA, non dal pulsante (log automatico della MA, NbmMaLogFile.hpp)
  QScopedValueRollback<bool> fromMa {m_nbmMaSlotLogging, true};
  on_logQSOButton_clicked ();
}

bool MainWindow::nbmMaMultiStep ()
{
  // IC8TEM-Claude (4/12, collaudo 15 m: «si e' bloccato», R-16 di JF4GRK e R-13 di IQ4JO non visti): prima il passo
  // girava solo alla prima passata del decoder e le risposte arrivate nelle passate dopo (spesso le deboli) si
  // perdevano: si ripeteva il rapporto e lo slot veniva lasciato. Ora le passate successive dello stesso periodo
  // rivalutano gli slot: le prove si contano solo alla prima, uno slot si lascia solo alla passata finale.
  bool const firstRun = m_nbmMaPeriod != m_nbmMaMultiPeriod;
  m_nbmMaMultiPeriod = m_nbmMaPeriod;
  // IC8TEM-Claude (4/12, revisione): TX ferma da Halt, watchdog o errore: il MAP resta fermo del tutto
  // (prima avanzava gli slot, prendeva chiamanti dalla coda e registrava QSO il cui RR73 non era mai andato in aria)
  if (!m_auto && (m_tx_watchdog || m_nbmMaHalt))
    {
      // niente messaggi vecchi alla ripresa: gli slot in corso si lasciano, alla riabilitazione si riparte dal CQ
      if (!m_nbmMaSlots.isEmpty () || !m_nbmMaTxMsgs.isEmpty ())
        LOG_INFO ("MULTI ANSWER (MAP) TX ferma (Halt, watchdog o errore): lascio " << m_nbmMaSlots.size ()
                  << " slot, alla riabilitazione si riparte dal CQ");
      nbmTxSwitchMaDrop ();   // voce 555: chi aveva gia' confermato va nel registro (il watchdog non passa da requestTxStop)
      nbmTxSwitchFlushOwed ({});
      m_nbmMaSlots.clear ();
      m_nbmMaTxMsgs.clear ();
      nbmMaRefresh ();
      return true;
    }
  int const nmax = nbmMaSlotsAllowed ();
  bool const draining = nbmMaDraining (nmax);   // voce 884
  if (!draining) m_nbmMaMultiDial = m_operatingFrequency.rx ();
  auto const my = m_config.my_callsign ();
  nbmTxSwitchMaNotSent ();   // voce 555
  // 1) avanzamento degli slot con quello che e' arrivato nel periodo
  // IC8TEM-Claude (5/12, prove simulate): la decisione per ogni slot e' in nbm::ma::slotStep (NbmMaLogic.hpp),
  // spostata senza cambiarla: passata successiva o prima passata, RR73 da ripetere, R+rapporto (anche dopo il
  // rapporto mandato per primo, 20 m 075715 RN6MA), prove finite solo alla passata finale (revisione 4/12)
  int const repeats = m_settings->value ("NBM/AutoSeqRepeats", 4).toInt ();
  QString chosenGone;   // voce 694: scelto dall'operatore e lasciato in questo passo, ripetizioni finite
  for (int i = m_nbmMaSlots.size () - 1; i >= 0; --i)
    {
      auto& sl = m_nbmMaSlots[i];
      bool const chosen = sl.clicked && SpecOp::NONE == m_specOp;
      auto const it = m_nbmMaSlotRx.constFind (sl.call);
      QString const w = it == m_nbmMaSlotRx.cend () ? QString {} : it.value ();
      switch (nbm::ma::slotStep (sl, w, firstRun, m_nbmDecodeFinalPass, m_nbmMaPeriod, chosen ? repeats : m_nbmMa.tries,
                                 nbmMaRecentlyLogged (sl.call), chosen))
        {
        case nbm::ma::SlotStep::Keep: break;
        case nbm::ma::SlotStep::RogerLaterPass:
          LOG_INFO ("MULTI ANSWER " << sl.call.toStdString () << " " << w.toStdString () << " in una passata successiva: " << nbm::ma::finalWord (sl).toStdString ());
          break;
        case nbm::ma::SlotStep::Closed:
          LOG_INFO ("MULTI ANSWER chiuso " << sl.call.toStdString ());
          m_nbmMaSlots.removeAt (i);
          break;
        case nbm::ma::SlotStep::NoAnswer:
          LOG_INFO ("MULTI ANSWER " << sl.call.toStdString () << " non risponde dopo " << sl.tries << " prove"
                    << (nbm::ma::slotAnswered (sl) ? "" : " (non mi ha mai risposto)") << ": slot libero (se mi richiama torna in coda)");
          if (chosen) chosenGone = sl.call;
          m_nbmMaSlots.removeAt (i);
          break;
        }
    }
  if (draining)   // voce 884
    {
      int const moved = nbm::ma::drainReports (m_nbmMaSlots, m_nbmMaQueue);
      if (firstRun || moved)
        LOG_INFO ("MULTI ANSWER slot portati a uno: " << moved << " al rapporto tornati in coda, " << m_nbmMaSlots.size ()
                  << " da chiudere con l'RR73, poi si risponde in fila");
    }
  // voce 694: finite le ripetizioni a chi ha cliccato l'operatore, senza altri QSO in corso ne' altre stazioni cliccate, la TX
  // si ferma come a Multi Answer spenta; con «poi CQ» si va avanti con la coda e il CQ
  if (!chosenGone.isEmpty () && m_nbmMaSlots.isEmpty () && !m_settings->value ("NBM/AutoSeqRepeatsCq", false).toBool ()
      && std::none_of (m_nbmMaQueue.cbegin (), m_nbmMaQueue.cend (), [] (NbmMaEntry const& q) {return nbm::ma::waitsForMe (q);}))
    {
      m_nbmMaTxMsgs.clear ();
      if (m_transmitting && m_auto)   // decodifica finita a TX gia' partita: quella TX finisce, non si taglia a meta'
        {
          LOG_INFO ("MULTI ANSWER " << chosenGone.toStdString () << ": ripetizioni finite (" << repeats << "), la TX si ferma dopo questo periodo");
          auto_tx_mode (false);
          m_nbmMaHalt = true;
        }
      else nbmRepeatLimitStop (chosenGone, repeats);
      nbmMaRefresh ();
      return true;
    }
  // 2) slot liberi: i primi della coda
  // IC8TEM-Claude (4/12, IC8TEM: «multi answer deve poter lavorare di secondo periodo»): tutti gli slot
  // vanno nella stessa onda, quindi nel MIO periodo; si serve solo chi trasmette nel periodo opposto
  // (prima si prendeva anche chi trasmetteva insieme a me: non mi sentiva). Chi e' nello stesso periodo
  // resta in coda; se non c'e' nessun QSO in corso e in coda c'e' solo gente del mio periodo (tipico:
  // doppio clic su un CQ dello stesso periodo), si passa all'altro periodo come fa il doppio clic normale.
  auto const answerable = [this] (NbmMaEntry const& q) {
      return nbmExitAtEndAllows (q.call) && nbm::ma::answerable (q.first, ui->txFirstCheckBox->isChecked ());   // voce 935: nessuno di nuovo
    };
  nbmMaTrendRefresh ();   // IC8TEM-Claude (10/12, voce 182): andamento dell'SNR aggiornato prima della scelta
  // voce 693: anche quando il prossimo e' una stazione cliccata, se no la prima TX andava a chi chiama
  bool const finishing = m_nbmAway.finishing ();   // voce 927: gli slot aperti si chiudono, dalla coda non si prende nessuno
  int const best = !finishing && m_nbmMaSlots.isEmpty () ? nbm::ma::pickNext (m_nbmMaQueue, [this] (NbmMaEntry const& q) {return nbmExitAtEndAllows (q.call);}) : -1;   // voce 935
  if (best >= 0 && !answerable (m_nbmMaQueue[best])
      && (m_nbmMaQueue[best].clicked || std::none_of (m_nbmMaQueue.cbegin (), m_nbmMaQueue.cend (), answerable)))
    {
      bool const txFirst = m_nbmMaQueue[best].first != 1;
      LOG_INFO ("MULTI ANSWER " << m_nbmMaQueue[best].call.toStdString () << " trasmette nel mio stesso periodo: passo a TX "
                << (txFirst ? "1o (pari)" : "2o (dispari)") << " periodo");
      m_txFirst = txFirst;
      ui->txFirstCheckBox->setChecked (txFirst);
    }
  // revisione 4/12: chi ha gia' avuto l'RR73 e aspetta solo la chiusura (alla passata finale) non trasmette
  // piu' nulla: non occupa posto, cosi' il prossimo della coda parte gia' dalla prima passata
  while (!draining && !finishing && nbm::ma::busySlots (m_nbmMaSlots, m_nbmMaPeriod) < nmax && !m_nbmMaQueue.isEmpty ())
    {
      int const best = nbm::ma::pickNext (m_nbmMaQueue, answerable);   // voce 694: prima chi ha scelto l'operatore
      if (best < 0) break;   // in coda resta solo chi trasmette nel mio periodo
      auto const e = m_nbmMaQueue.takeAt (best);
      NbmMaSlot sl;
      sl.call = e.call;
      sl.since = m_nbmMaPeriod;     // voce 499: da qui in poi cio' che mi manda e' una risposta
      sl.clicked = e.clicked;       // voce 694
      sl.entry = e;                 // voce 695
      sl.answered = e.answered;     // rimesso in coda dalla tacca dopo avermi gia' risposto
      sl.tx1 = e.tx1;   // 6/12: cliccato dall'operatore (o rimesso dalla tacca mentre era ancora al Tx1): Tx1
      {
        DecodedText const d {e.line};
        QString dc, dg;
        d.deCallAndGrid (dc, dg);
        if (dg.contains (Radio::decoded_grid_pattern ())) sl.grid = dg;
        // IC8TEM-Claude (4/12, 20 m 075715 «IC8TEM RN6MA -18»): chi risponde al CQ direttamente col rapporto
        // ha saltato il locatore: il passo giusto e' R+rapporto (come l'auto-sequenza normale, che era gia'
        // partita con «R-06» ed era stata sovrascritta con «-06»)
        auto const dw = d.message ().trimmed ().split (' ', Qt::SkipEmptyParts);
        if (dw.size () >= 3 && !dw[2].startsWith ('R') && nbm::ma::isReport (dw[2])
            && (stripBrackets (dw[0]) == my || stripBrackets (dw[0]) == Radio::base_callsign (my)))
          {
            sl.rcvd = dw[2];
            sl.rFirst = true;
          }
      }
      int const r = qBound (-30, e.snr, 49);
      sl.sent = QStringLiteral ("%1%2").arg (r < 0 ? '-' : '+').arg (qAbs (r), 2, 10, QChar ('0'));
      if (!e.sent.isEmpty ())   // rimesso in coda dalla tacca: si riparte da dove era
        {
          sl.sent = e.sent;
          if (sl.grid.isEmpty ()) sl.grid = e.grid;
          if (!e.rcvd.isEmpty ()) sl.rcvd = e.rcvd;
          sl.rFirst = sl.rFirst || e.rFirst;
        }
      {
        // IC8TEM-Claude (4/12, log 12:25 G3TKT: QSO avviato a mano, MA accesa a QSO in corso, G3TKT messo in
        // coda; arrivato il suo R+10 la MA lo riprendeva da capo con «+01» invece dell'RR73, e lo registrava
        // due volte). Lo slot nuovo parte da quello che la stazione mi ha mandato in questo periodo.
        auto rx = m_nbmMaSlotRx.value (sl.call);
        // 6/12 (revisione): chi e' passato davanti perche' a meta' QSO (R+rapporto o RRR in coda) ma in questo periodo non
        // e' stato decodificato (QSB, o la sua riga era della fase tardiva di un periodo passato) parte lo stesso dall'RR73
        if (rx.isEmpty () && e.qso)
          {
            auto msg = DecodedText {e.line}.message ().trimmed ();
            auto const semi = msg.indexOf (QLatin1String ("; "));
            if (semi >= 0) msg = msg.mid (semi + 2);
            auto const qw = msg.split (' ', Qt::SkipEmptyParts);
            if (qw.size () >= 3 && nbm::ma::qsoInProgress (qw[2])) rx = qw[2];
          }
        static QRegularExpression const sentRe {R"(^[+-]\d\d$)"};
        bool const isDx = Radio::base_callsign (ui->dxCallEntry->text ().trimmed ()) == Radio::base_callsign (sl.call);
        // revisione 4/12: m_rptSent e' il rapporto del QSO in corso solo se il rapporto e' gia' partito
        // 6/12 (revisione, log 10:09:30 ON4YA): con gli slot m_rptSent e' spesso il rapporto di un altro slot (l'onda
        // della MA «SP2EWQ IC8TEM -03»): vale solo se l'ultimo messaggio in aria era per questa stazione
        // (revisione) e se quel messaggio portava proprio quel rapporto (un Tx1 col locatore lascia m_rptSent vecchio)
        auto const lastTxW = m_currentMessage.split (' ', Qt::SkipEmptyParts);
        auto lastTxRpt = lastTxW.value (2);
        if (lastTxRpt.startsWith ('R')) lastTxRpt.remove (0, 1);
        bool const lastTxToDx = lastTxW.size () >= 3
          && Radio::base_callsign (stripBrackets (lastTxW[0])) == Radio::base_callsign (sl.call)
          && lastTxRpt == m_rptSent;
        if (isDx && lastTxToDx && e.sent.isEmpty () && m_QSOProgress >= REPORT && sentRe.match (m_rptSent).hasMatch ())
          {
            sl.sent = m_rptSent;   // il rapporto gia' mandato nel QSO in corso
            sl.answered = true;    // voce 499 (revisione): QSO avviato a mano, il DX mi ha gia' risposto
          }
        // IC8TEM-Claude (5/12, prove simulate): stato iniziale in nbm::ma::slotStart (NbmMaLogic.hpp), invariato
        switch (nbm::ma::slotStart (sl, rx, nbmMaRecentlyLogged (sl.call)))
          {
          case nbm::ma::SlotStart::SkipClosedLogged:
            LOG_INFO ("MULTI ANSWER " << sl.call.toStdString () << " ha gia' chiuso (" << rx.toStdString () << ") ed e' registrato: non entra in uno slot");
            continue;
          case nbm::ma::SlotStart::ClosedNotLogged:   // revisione 4/12: ha chiuso ma il QSO non e' registrato: un RR73 e lo si registra
            LOG_INFO ("MULTI ANSWER " << sl.call.toStdString () << " ha chiuso (" << rx.toStdString () << ") senza registrazione: 73 e registro");
            break;
          case nbm::ma::SlotStart::FromRoger:
            LOG_INFO ("MULTI ANSWER " << sl.call.toStdString () << " mi ha gia' mandato " << rx.toStdString ()
                      << ": lo slot parte dal " << nbm::ma::finalWord (sl).toStdString () << (sl.logged ? " (QSO gia' registrato)" : ""));
            break;
          case nbm::ma::SlotStart::Normal: break;
          }
      }
      m_nbmMaSlots << sl;
      LOG_INFO ("MULTI ANSWER slot " << m_nbmMaSlots.size () << "/" << nmax << ": " << sl.call.toStdString () << " "
                << (sl.tx1 ? std::string {"Tx1 (cliccato, poi "} : std::string {}) << (sl.rFirst ? "R" : "") << sl.sent.toStdString ()
                << (sl.tx1 ? ")" : "")
                << (sl.rFirst ? " (mi ha chiamato col rapporto " + sl.rcvd.toStdString () + ")" : std::string {}));
    }
  // 3) messaggi del prossimo periodo (SMSG: un RR73 e un rapporto nuovo nello stesso messaggio)
  if (firstRun) m_nbmMaPrevDriving = !m_nbmMaTxMsgs.isEmpty ();
  auto const before = m_nbmMaTxMsgs;
  // la MA trasmetteva nel periodo prima, o una passata prima di questa aveva gia' deciso dei messaggi
  bool const wasDriving = m_nbmMaPrevDriving || !before.isEmpty ();
  m_nbmMaTxMsgs.clear ();
  int const base = ui->TxFreqSpinBox->value () - m_operatingFrequency.audioOffset ();
  // IC8TEM-Claude (5/12, prove simulate): composizione in nbm::ma::composeTx (NbmMaLogic.hpp), invariata: SMSG
  // con il rapporto pari (collaudo 15 m 071130), registrazione una volta sola quando parte l'RR73 (come il Fox)
  // voce 555: a TX in corso (decodifica finita a periodo iniziato, riga tardiva, clic) un RR73 nuovo si registra a fine
  // periodo di TX, e solo se si decodifica: oltre il limite dei nominativi diversi l'RR73 parte intero, e si registra,
  // alla TX dopo (nbmTxSwitchMaFreshTx)
  bool const inAir = m_transmitting && !m_tune && (m_mode == "FT8" || m_mode == "FT4");
  int const step = nbm::ma::slotStepHz (m_mode);
  bool const inAirLate = inAir && nbmTxSwitchNowS () > nbm::txswitch::crossLimitS (m_mode);
  // voce 591: con la TX spenta (la si chiede qui sotto, e puo' essere rifiutata) o la radio che non ha ancora risposto l'RR73
  // non e' detto che parta: il QSO si registra quando parte davvero, come l'RR73 deciso tardi
  bool const whenSent = !inAir && nbm::norigtx::logWhenSent (m_auto, m_config.rig_awaits_frequency ());
  QStringList const msgs = nbm::ma::composeTx (m_nbmMaSlots, m_nbmMa.smsg && m_mode == "FT8", my, m_nbmMaPeriod,
      [this, inAir, inAirLate, whenSent] (NbmMaSlot const& sl) {
        if (inAir || whenSent) nbmTxSwitchMaCapture (sl);
        if (inAirLate || whenSent) m_nbmTxSwitchMaNext << sl;
        else if (inAir)
          {
            m_nbmTxSwitchMaLogs << sl;
            m_nbmTxSwitchPeriodMs = nbmPeriodStartMs (nbm::clockfix::nowMs (), m_TRperiod);
          }
        else nbmMaLogSlot (sl);
      },
      [] (NbmMaSlot const& nx, QString const& even) {
        LOG_INFO ("MULTI ANSWER SMSG: rapporto per " << nx.call.toStdString () << " " << nx.sent.toStdString ()
                  << " -> " << even.toStdString () << " (nel messaggio composto solo valori pari)");
      }, m_config.my_grid (), nmax);   // voce 49 (8/12): registra solo gli RR73 che vanno in aria
  for (int i = 0; i < msgs.size () && i < nmax; ++i) m_nbmMaTxMsgs << qMakePair (msgs[i], base + step * i);
  // IC8TEM-Claude (5/12, IC8TEM: «nel multi answer l'opzione del CQ sul free slot, come avviene per MSHV»):
  // con almeno un QSO in corso e uno slot libero, un CQ va nell'onda sulla frequenza dello slot libero
  // (uno solo, in coda agli altri). Senza QSO in corso resta il CQ normale qui sotto.
  // revisione: si contano gli slot (con SMSG due QSO stanno in un messaggio solo)
  if (m_nbmMa.cqFreeSlot && !m_nbmExitAtEnd.waiting () && !finishing && nmax > 1 && !m_nbmMaTxMsgs.isEmpty () && m_nbmMaSlots.size () < nmax)
    {
      auto cq = ui->tx6->text ().simplified ();
      if (!cq.startsWith (QLatin1String ("CQ ")))
        cq = QStringLiteral ("CQ %1 %2").arg (my, m_config.my_grid ().left (4)).simplified ();
      if (nbm::ma::addCqFreeSlot (m_nbmMaTxMsgs, true, nmax, int (m_nbmMaSlots.size ()), cq, base, step))
        LOG_INFO ("MULTI ANSWER slot libero: «" << cq.toStdString () << "» a " << m_nbmMaTxMsgs.last ().second << " Hz");
    }
  if (inAir && !m_nbmMaWaveMsgs.isEmpty () && (!inAirLate || m_nbmMaOperatorStep))
    nbm::ma::keepFrequencies (m_nbmMaTxMsgs, m_nbmMaWaveMsgs, base, step);   // voce 555: chi e' in aria non si sposta
  // cambio automatico troppo tardi: in aria resta quello che c'e', i messaggi nuovi partono al prossimo periodo di TX
  bool const keepOnAir = inAirLate && !m_nbmMaOperatorStep;
  if (!firstRun && m_nbmMaTxMsgs == before)   // passata successiva senza novita': niente da rifare
    {
      nbmMaRefresh ();
      return !m_nbmMaTxMsgs.isEmpty ();
    }
  if (m_nbmMaTxMsgs.isEmpty ())
    {
      // voce 927: tempo scaduto e QSO chiusi: niente CQ, a cui poi nessuno risponderebbe. Se il DX ripete, la riaccende il passo dopo
      if (wasDriving && finishing)
        {
          if (m_auto && !m_transmitting) auto_tx_mode (false);
          nbmMaRefresh ();
          return false;
        }
      // niente QSO in corso: si torna al CQ normale; solo se trasmetteva la MA (4/12, revisione): un QSO
      // avviato a mano dall'operatore (Ctrl+doppio clic, Tx1) a coda vuota non va cancellato a ogni periodo
      if (m_ntx != 6 && wasDriving)
        {
          ui->dxCallEntry->clear ();
          ui->dxGridEntry->clear ();
          genStdMsgs (m_rpt);
          bool const restartBefore = m_restart;
          selectTx6Message ();
          if (keepOnAir) m_restart = restartBefore;   // voce 555: troppo tardi, il CQ parte al prossimo periodo di TX
        }
      // IC8TEM-Claude (4/12, collaudo passo 13): l'ultimo QSO e' chiuso e la coda e' vuota: si torna in CQ
      // davvero, con la TX accesa se la stava usando la MA (mai dopo Halt, watchdog o errore)
      if (wasDriving)
        {
          if (!m_auto)
            {
              if (m_tx_watchdog || m_nbmMaHalt)
                LOG_INFO ("MULTI ANSWER coda vuota ma TX ferma (Halt, watchdog o errore): niente CQ finche' non la riabilita l'operatore");
              else auto_tx_mode (true);
            }
          if (m_auto) LOG_INFO ("MULTI ANSWER coda vuota: torno in CQ");
          if (m_transmitting && !keepOnAir) m_restart = true;   // TX gia' partita con l'ultimo RR73: si passa subito al CQ
        }
      nbmMaRefresh ();
      return false;
    }
  QStringList logLine;
  for (auto const& m : m_nbmMaTxMsgs) logLine << QStringLiteral ("%1 Hz «%2»").arg (m.second).arg (m.first);
  LOG_INFO ("MULTI ANSWER prossimo periodo, " << m_nbmMaTxMsgs.size () << " slot: " << logLine.join (QStringLiteral (" · ")).toStdString ());
  // IC8TEM-Claude (4/12, revisione): dopo Halt, watchdog o errore il MAP non riaccende la TX da solo
  if (!m_auto)
    {
      if (m_tx_watchdog || m_nbmMaHalt)
        LOG_INFO ("MULTI ANSWER TX ferma (Halt, watchdog o errore): non la riaccendo, la riabilita l'operatore");
      else auto_tx_mode (true);
    }
  // il decoder finisce a TX gia' partita: l'onda si rigenera subito, ma solo se i messaggi sono cambiati
  // (4/12, collaudo IC8TEM: «ripete il passaggio daccapo dopo il primo secondo» con lo stesso messaggio)
  // IC8TEM-Claude (4/12, 20 m 075730): se in aria c'e' gia' lo stesso messaggio partito dall'auto-sequenza
  // normale (un solo slot, stessa frequenza), non si ricomincia la trasmissione a meta'
  // (revisione: i nominativi composti tornano da genft8 tra < >, si confrontano senza)
  auto const bare = [] (QString s) {return s.remove ('<').remove ('>').simplified ();};
  // revisione (CQ nello slot libero): il CQ aggiunto non fa ripartire a meta' un QSO gia' in aria; entra dal periodo dopo
  bool const sameAsNormal = m_nbmMaWaveMsgs.isEmpty () && nbm::ma::qsoMessages (m_nbmMaTxMsgs) == 1
    && bare (m_nbmMaTxMsgs[0].first) == bare (m_currentMessage);
  auto const texts = [] (QList<QPair<QString, int>> const& l) {QStringList t; for (auto const& m : l) t << m.first; t.sort (); return t;};
  if (m_transmitting && keepOnAir)
    {
      if (!sameAsNormal && texts (m_nbmMaTxMsgs) != texts (m_nbmMaWaveMsgs))
        LOG_INFO ("MULTI ANSWER messaggi pronti a " << QString::number (nbmTxSwitchNowS (), 'f', 1).toStdString ()
                  << " s, troppo tardi perche' si decodifichino: vanno in aria al prossimo periodo di TX");
    }
  else if (m_transmitting && m_nbmMaTxMsgs != m_nbmMaWaveMsgs && !sameAsNormal) m_restart = true;
  else if (m_transmitting && sameAsNormal)
    LOG_INFO ("MULTI ANSWER «" << m_currentMessage.simplified ().toStdString () << "» gia' in aria: la TX continua");
  nbmMaRefresh ();
  return true;
}

bool MainWindow::nbmMaEchoTx ()
{
  // con piu' slot nella stessa onda: una riga per messaggio, sulla sua frequenza (come il Fox),
  // invece di «primo messaggio +1» (collaudo 4/12: «non ha scritto che ho cliccato su VE6CV»)
  if ((m_mode != "FT8" && m_mode != "FT4") || m_tune || m_nbmMaWaveMsgs.isEmpty () || m_nbmMaWaveOnAir.size () < 2
      || nbmMaSlotsEffective () <= 1) return false;
  for (auto const& m : m_nbmMaWaveOnAir)
    {
      write_all ("Tx", m.first);
      if (m_config.TX_messages ())
        ui->decodedTextBrowser2->displayTransmittedText (m.first, m_mode, m.second + m_operatingFrequency.audioOffset (),
                                                         m_bFastMode, m_TRperiod, m_config.superFox ());
    }
  return true;
}

// onda dei slot simultanei: ogni messaggio sulla sua frequenza, sommati e riportati al picco di uno
bool MainWindow::nbmMaMultiWave (char * msgsent, int * itone)
{
  if (m_nbmMaTxMsgs.isEmpty () || nbmMaSlotsEffective () <= 1 || m_tune)
    {
      m_nbmMaWaveMsgs.clear ();   // in aria va il messaggio normale, non l'onda MA
      return false;
    }
  bool const ft4 = m_mode == "FT4";   // voce 860
  int nsym = ft4 ? 103 : 79, nsps = 4 * (ft4 ? 576 : 1920), icmplx = 0;
  float fsample = 48000.0f, bt = 2.0f;
  int nwave = (ft4 ? nsym + 2 : nsym) * nsps;   // l'FT4 ha un simbolo di salita e uno di discesa
  std::vector<float> one (size_t (nwave) + 16, 0.0f), sum (size_t (nwave) + 16, 0.0f);
  QStringList sent;
  QList<QPair<QString, int>> onAir;   // revisione 4/12: per l'eco solo i messaggi davvero nell'onda
  int first[103] {};
  for (int i = 0; i < m_nbmMaTxMsgs.size (); ++i)
    {
      char msg[38], ms[38], bits[77];
      auto const txt = m_nbmMaTxMsgs[i].first.leftJustified (37, ' ', true).toLatin1 ();
      std::memcpy (msg, txt.constData (), 37);
      msg[37] = 0;
      int i3 = 0, n3 = 0;
      int tones[103] {};
      if (ft4) genft4_ (msg, &i3, ms, bits, tones, (fortran_charlen_t)37, (fortran_charlen_t)37);
      else genft8_ (msg, &i3, &n3, ms, bits, tones, (fortran_charlen_t)37, (fortran_charlen_t)37);
      ms[37] = 0;
      // 4/12: un messaggio che non si codifica non va nell'onda (prima si sommava un'onda di toni a zero)
      if (i3 < 0 || QString::fromLatin1 (ms).startsWith (QLatin1String ("***")))
        {
          LOG_WARN ("MULTI ANSWER messaggio non codificabile, escluso dall'onda: «" << m_nbmMaTxMsgs[i].first.toStdString () << "»");
          continue;
        }
      if (sent.isEmpty ()) std::memcpy (first, tones, sizeof first);
      float f0 = float (m_nbmMaTxMsgs[i].second);
      std::fill (one.begin (), one.end (), 0.0f);
      auto const wave = [&] (float * c, float * r, int cplx) {
          if (ft4) gen_ft4wave_ (tones, &nsym, &nsps, &fsample, &f0, c, r, &cplx, &nwave);
          else gen_ft8wave_ (tones, &nsym, &nsps, &bt, &fsample, &f0, c, r, &cplx, &nwave);
        };
      if (!nbmRs44TxWave (one.data (), nwave, [&] (float * c, float * r) {wave (c, r, 1);}))   // voce 660: Doppler di RS-44, slot per slot
        wave (one.data (), one.data (), icmplx);
      for (int k = 0; k < nwave; ++k) sum[size_t (k)] += one[size_t (k)];
      sent << QString::fromLatin1 (ms).trimmed ();
      onAir << m_nbmMaTxMsgs[i];
    }
  m_nbmMaWaveOnAir = onAir;
  if (sent.isEmpty ())
    {
      m_nbmMaWaveMsgs.clear ();
      return false;   // nessun messaggio valido: va in aria il messaggio normale
    }
  float peak = 0.0f;
  for (int k = 0; k < nwave; ++k) peak = std::max (peak, std::abs (sum[size_t (k)]));
  float const g = peak > 0.0f ? 1.0f / peak : 1.0f;
  for (int k = 0; k < nwave; ++k) nbm_foxwave ()[k] = sum[size_t (k)] * g;
  std::memcpy (itone, first, size_t (nsym) * sizeof first[0]);
  m_nbmMaWaveMsgs = m_nbmMaTxMsgs;
  m_nbmTxWaveHz = m_nbmMaTxMsgs[0].second;   // voce 555
  auto const shown = (sent.value (0) + (sent.size () > 1 ? QStringLiteral (" +%1").arg (sent.size () - 1) : QString {}))
      .leftJustified (37, ' ', true).toLatin1 ();
  std::memcpy (msgsent, shown.constData (), 37);
  msgsent[37] = 0;
  LOG_INFO ("MULTI ANSWER TX " << sent.size () << " slot: " << sent.join (QStringLiteral (" | ")).toStdString ()
            << " · potenza per slot " << QString::number (20.0 * std::log10 (1.0 / sent.size ()), 'f', 1).toStdString () << " dB");
  return true;
}

// bozzetto Multi Answer 4: clic sulle tacche del waterfall
// IC8TEM-Claude (4/12, 12:44 W3FAY, IC8TEM: «con coda eliminata non cambia in cq»): chiuso lo slot dalla tacca,
// i messaggi gia' decisi per il periodo restavano e l'onda «W3FAY IC8TEM -01» ripartiva. Ora i messaggi per
// quel nominativo si tolgono subito; se non resta niente si torna al CQ, anche a TX gia' partita.
void MainWindow::nbmMaDropFromTx (QString const& call)
{
  auto const base = Radio::base_callsign (call);
  if (base.isEmpty ()) return;
  auto const mentions = [&base] (QString const& msg) {
      for (auto w : msg.split (' ', Qt::SkipEmptyParts))
        {
          w.remove ('<').remove ('>').remove (';');
          if (Radio::base_callsign (w) == base) return true;
        }
      return false;
    };
  int const before = m_nbmMaTxMsgs.size ();
  for (int i = m_nbmMaTxMsgs.size () - 1; i >= 0; --i)
    if (mentions (m_nbmMaTxMsgs[i].first)) m_nbmMaTxMsgs.removeAt (i);
  bool const dropped = m_nbmMaTxMsgs.size () != before;
  // revisione (CQ nello slot libero): se resta solo il CQ dello slot libero, non c'e' piu' nessun QSO: si torna al CQ normale
  if (dropped && nbm::ma::qsoMessages (m_nbmMaTxMsgs) == 0) m_nbmMaTxMsgs.clear ();
  bool const isDx = Radio::base_callsign (ui->dxCallEntry->text ().trimmed ()) == base;
  bool onAir = mentions (m_currentMessage);   // onda normale o onda MA gia' in aria con lui
  for (auto const& m : m_nbmMaWaveMsgs)
    if (mentions (m.first)) onAir = true;
  if (!dropped && !isDx && !onAir) return;
  if (m_nbmMaTxMsgs.isEmpty () && (isDx || (m_nbmMaSlots.isEmpty () && m_nbmMaTarget.isEmpty ())))
    {
      ui->dxCallEntry->clear ();
      ui->dxGridEntry->clear ();
      genStdMsgs (m_rpt);
      selectTx6Message ();
      LOG_INFO ("MULTI ANSWER " << call.toStdString () << " tolto e nessun altro QSO: torno in CQ"
                << (m_transmitting ? " (la TX in corso riparte col CQ)" : ""));
    }
  else
    LOG_INFO ("MULTI ANSWER " << call.toStdString () << " tolto dai messaggi del periodo, restano " << m_nbmMaTxMsgs.size ());
  if (m_transmitting && (onAir || dropped)) m_restart = true;
}

void MainWindow::nbmMaMarkClicked (QString const& key, bool right, QPoint const& globalPos)
{
  auto const kind = key.section (':', 0, 0);
  auto const call = key.section (':', 1);
  if (m_nbmMaList)
    for (int i = 0; i < m_nbmMaList->count (); ++i)
      if (m_nbmMaList->item (i)->text ().contains (call)) {m_nbmMaList->setCurrentRow (i); break;}
  if (!right) return;
  QMenu menu;
  if (kind == "slot")
    {
      int idx = -1;
      for (int i = 0; i < m_nbmMaSlots.size (); ++i) if (m_nbmMaSlots[i].call == call) idx = i;
      bool const single = idx < 0 && m_nbmMaTarget == call;
      auto * close = nbm::named (menu.addAction (tr ("Close the slot of %1").arg (call)), "nbmActMaClose");
      auto * repeat = nbm::named (menu.addAction (tr ("Repeat (tries start again)")), "nbmActMaRepeat");
      auto * back = nbm::named (menu.addAction (tr ("Back to the queue")), "nbmActMaBack");
      auto * got = menu.exec (globalPos);
      if (!got) return;
      // revisione 4/12: il menu ha un suo ciclo di eventi, nel frattempo una passata del decoder puo' aver
      // cambiato gli slot: si ricerca per nominativo
      idx = -1;
      for (int i = 0; i < m_nbmMaSlots.size (); ++i) if (m_nbmMaSlots[i].call == call) idx = i;
      bool const singleNow = idx < 0 && m_nbmMaTarget == call;
      if (single && !singleNow) {nbmMaRefresh (); return;}
      NbmMaEntry e;
      e.call = call;
      e.ms = QDateTime::currentMSecsSinceEpoch ();
      if (idx >= 0)
        {
          auto const sl = m_nbmMaSlots[idx];
          e.sent = sl.sent;
          e.rcvd = sl.rcvd;
          e.grid = sl.grid;
          e.rFirst = sl.rFirst && sl.state == 0;
          e.tx1 = sl.tx1 && sl.state == 0;   // 6/12: ancora al Tx1, riparte dal Tx1
          e.answered = nbm::ma::slotAnswered (sl);   // voce 499
          e.clicked = sl.clicked;                    // voce 694
          e.calledMe = sl.entry.calledMe;
          if (got == repeat) {m_nbmMaSlots[idx].tries = 0; LOG_INFO ("MULTI ANSWER slot " << call.toStdString () << ": ripeti (tacca)");}
          else
            {
              m_nbmMaSlots.removeAt (idx);
              if (got == back) m_nbmMaQueue.prepend (e);
              else m_nbmMaIgnored.insert (Radio::base_callsign (call));   // 4/12: chiuso a mano, se richiama non rientra
              LOG_INFO ("MULTI ANSWER slot " << call.toStdString () << (got == back ? ": in coda" : ": chiuso") << " (tacca)");
              nbmMaDropFromTx (call);
            }
        }
      else if (singleNow)
        {
          e.answered = m_nbmMaTargetAnswered;   // voce 499
          e.clicked = nbmMaChosenActive ();      // voce 694
          e.calledMe = m_nbmMaTargetEntry.calledMe;
          if (got == repeat)
            {
              m_nbmMaTries = 0;
              if (nbmMaChosenActive ()) nbmRepeatReset ();   // voce 694
            }
          else
            {
              m_nbmMaTarget.clear ();
              nbmMaForgetChosen ();   // voce 694
              m_nbmMaTries = 0;
              if (got == back) m_nbmMaQueue.prepend (e);
              else m_nbmMaIgnored.insert (Radio::base_callsign (call));   // 4/12: chiuso a mano, se richiama non rientra
            }
          LOG_INFO ("MULTI ANSWER " << call.toStdString () << ": " << (got == repeat ? "ripeti" : got == back ? "in coda" : "chiuso") << " (tacca)");
          if (got != repeat) nbmMaDropFromTx (call);
        }
      (void) close;
    }
  else
    {
      int row = -1;
      for (int i = 0; i < m_nbmMaQueue.size (); ++i) if (m_nbmMaQueue[i].call == call) row = i;
      if (row < 0) return;
      auto * now = menu.addAction (tr ("Answer %1 now").arg (call));
      auto * remove = menu.addAction (tr ("Remove from the queue"));
      auto * got = menu.exec (globalPos);
      row = -1;   // revisione 4/12: ricerca dopo il menu (la coda puo' essere cambiata nel frattempo)
      for (int i = 0; i < m_nbmMaQueue.size (); ++i) if (m_nbmMaQueue[i].call == call) row = i;
      if (row < 0) {nbmMaRefresh (); return;}
      // IC8TEM-Claude (4/12, IC8TEM: «rispondi subito non fa salire dalla coda la stazione ma la cancella»): con
      // gli slot simultanei il bersaglio seriale m_nbmMaTarget non lo usa nessuno e la stazione spariva. Ora con
      // gli slot va in cima alla coda e prende il primo slot libero (subito, se ce n'e' uno); in seriale si
      // risponde come dalla coda (TX accesa, mai dopo Halt, watchdog o errore). Senza riga decodificata
      // (rimessa in coda dalla tacca) anche in seriale va in cima alla coda.
      if (got == now) nbmMaAnswerNow (row, QStringLiteral ("tacca"));
      else if (got == remove) nbmMaRemoveQueued (row, QStringLiteral ("tacca"));
    }
  nbmMaRefresh ();
}

// IC8TEM-Claude (17/12, voce 445 1.2, bozzetti approvati da IC8TEM: «Tutto»): «togli dalla coda» per il tasto destro
// sulla tacca e per il Ctrl+clic nella coda (vista normale e compatta). Prima il Ctrl+clic aveva una logica sua senza
// nbmMaDropFromTx: se la TX era gia' per quella stazione continuava a chiamarla invece di tornare al CQ
void MainWindow::nbmMaRemoveQueued (int row, QString const& how)
{
  if (row < 0 || row >= m_nbmMaQueue.size ()) return;
  auto const call = m_nbmMaQueue[row].call;
  LOG_INFO ("MULTI ANSWER tolto dalla coda " << call.toStdString () << " (" << how.toStdString ()
            << "): non torna in coda finche' la MA resta accesa");
  m_nbmMaQueue.removeAt (row);
  m_nbmMaIgnored.insert (Radio::base_callsign (call));   // 4/12: se richiama non rientra
  nbmMaDropFromTx (call);   // se la TX era gia' per lui (auto-sequenza), si torna al CQ
  nbmMaRefresh ();
}

// IC8TEM-Claude (10/12, voce 200, idea di F4NJU/FT8-Autopilot, GPL-3, codice riscritto): tratta aperta adesso
// fra il mio locatore e hisGrid sulla frequenza di ricezione (0-100, 50 = non si sa). SFI e Kp NBMODES non li ha:
// non si scaricano (niente rete nuova), la stima usa solo ora UTC, banda, distanza e sole ai due capi.
int MainWindow::nbmPathScoreNow (QString const& hisGrid) const
{
  return nbm::ma::pathScore (QDateTime::currentMSecsSinceEpoch (), double (m_operatingFrequency.rx ()) / 1e6,
                             m_config.my_grid (), hisGrid);
}

// IC8TEM-Claude (10/12, voce 201, idea di F4NJU/FT8-Autopilot, GPL-3, codice riscritto): DXCC confermati su LoTW
// letti dal log che NBMODES ha gia' (LOTW_QSL_RCVD=Y o rapporto LoTW), una scansione sola fino al prossimo
// caricamento del log (finished_loading la azzera): niente lavoro per ogni riga decodificata sui PC lenti.
QSet<QString> const& MainWindow::nbmLotwConfirmedDxcc ()
{
  if (!m_nbmLotwConfirmedValid)
    {
      m_nbmLotwConfirmed = m_logBook.worked_before ().confirmed_dxcc ();
      m_nbmLotwConfirmedValid = true;
      LOG_INFO ("LOTW: " << m_nbmLotwConfirmed.size () << " DXCC confermati nel log"
                << (m_nbmLotwConfirmed.isEmpty () ? " (nessuna conferma: il filtro «non confermati» non vale)" : ""));
    }
  return m_nbmLotwConfirmed;
}

bool MainWindow::nbmDxccUnconfirmed (DecodeClassification const& facts)
{
  if (!facts.entity) return false;
  return nbm::ma::dxccUnconfirmed (facts.entity->identity (AD1CCty::EntityView::DXCC).name, nbmLotwConfirmedDxcc ());
}
