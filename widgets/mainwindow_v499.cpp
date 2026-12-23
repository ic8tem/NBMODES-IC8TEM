// NBMODES-IC8TEM - comportamenti anomali, quarto giro (GPLv3)
// IC8TEM-Claude (18/12, voce 499): decisioni di IC8TEM del 18/12 mattina (docs/REQUISITI-IC8TEM.md, «Comportamenti
// anomali, quarto giro»). Le decisioni stanno in funzioni pure (widgets/Nbm*.hpp), provate dai test_nbm_* della voce.
#include "Logger.hpp"
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Configuration.hpp"
#include "models/Bands.hpp"
#include "models/StationList.hpp"

#include <functional>
#include <memory>

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QFileInfo>
#include <QPointer>
#include <QStandardPaths>
#include <QSerialPortInfo>
#include <QStringList>
#include <QTimer>

extern qint32 g_iptt;   // widgets/mainwindow.cpp: PTT acceso

#ifdef Q_OS_WIN
#include <QAbstractNativeEventFilter>
#include <QByteArray>
#include <windows.h>
#include <dbt.h>
#endif

namespace
{
#ifdef Q_OS_WIN
  // WM_DEVICECHANGE: Windows lo manda a ogni finestra di primo livello quando si attacca o si stacca un dispositivo
  // (DBT_DEVICEARRIVAL / DBT_DEVICEREMOVECOMPLETE per le porte COM, DBT_DEVNODES_CHANGED per tutto), da Windows 2000:
  // va bene per Windows 7. Il filtro guarda soltanto; la finestra principale fa un controllo dell'elenco delle porte
  // poco dopo (le copie dello stesso messaggio, una per finestra, diventano un controllo solo).
  class DeviceFilter final : public QAbstractNativeEventFilter
  {
  public:
    std::function<void ()> onChange;
    bool nativeEventFilter (QByteArray const& type, void * message, long *) override
    {
      if (type != "windows_generic_MSG" || !message || !onChange) return false;
      auto const * msg = static_cast<MSG const *> (message);
      if (msg->message != WM_DEVICECHANGE) return false;
      if (msg->wParam == DBT_DEVICEARRIVAL || msg->wParam == DBT_DEVICEREMOVECOMPLETE
          || msg->wParam == DBT_DEVNODES_CHANGED)
        onChange ();
      return false;
    }
  };
#endif
}

// IC8TEM-Claude (18/12, voce 499, IC8TEM: «Riconnette da solo»): porta COM del CAT che sparisce (cavo USB-seriale
// staccato) e ricompare. Vedi widgets/NbmCatPortWatch.hpp. In pratica:
//  - porta sparita col CAT aperto (messaggio di Windows, o guasto di Hamlib): CAT chiuso come per un guasto, TX ferma
//    e «Abilita TX» spento, Multi Answer e Caccia non la riaccendono; niente tentativi d'apertura a vuoto;
//  - finche' manca: un controllo dell'elenco delle porte ogni 5 s (e subito ai messaggi di Windows);
//  - ricompare: dopo 1,5 s (il driver USB si assesta) riparte la riconnessione della voce 31, che riapre il CAT e
//    toglie l'avviso quando la radio risponde. La TX la riaccende l'operatore.
// Costo: nessuno a porta presente (niente controlli a tempo); l'elenco delle porte si legge solo ai messaggi di
// Windows dei dispositivi e, a porta mancante, ogni 5 s.
void MainWindow::nbmCatPortSetup ()
{
  m_nbmCatPortPoll.setInterval (int (nbm::catport::kPollMs));
  connect (&m_nbmCatPortPoll, &QTimer::timeout, this, [this] {nbmCatPortCheck ("controllo ogni 5 s");});
  m_nbmCatPortSettle.setSingleShot (true);
  m_nbmCatPortSettle.setInterval (700);
  connect (&m_nbmCatPortSettle, &QTimer::timeout, this, [this] {nbmCatPortCheck ("dispositivi di Windows cambiati");});
#ifdef Q_OS_WIN
  static DeviceFilter filter;
  static bool installed = false;
  QPointer<MainWindow> self {this};
  // una sola finestra principale per volta (cambio di configurazione: quella nuova sostituisce la vecchia)
  filter.onChange = [self] {if (self && !self->m_nbmCatPortSettle.isActive ()) self->m_nbmCatPortSettle.start ();};
  if (!installed)
    if (auto * app = QCoreApplication::instance ())
      {
        app->installNativeEventFilter (&filter);
        installed = true;
      }
#endif
}

bool MainWindow::nbmCatPortPresent (QString const& port) const
{
  QString const want = nbm::catport::normalized (port);
  // Linux e macOS: il percorso (anche /dev/serial/by-id/...) c'e' o non c'e'
  if (want.startsWith (QLatin1Char ('/'))) return QFileInfo::exists (want);
  QStringList names;
  for (auto const& info : QSerialPortInfo::availablePorts ())
    names << info.portName () << info.systemLocation ();
  return nbm::catport::listed (names, port);
}

// why = da dove arriva il controllo (registro); failing = chiamata dal guasto del CAT (rigFailure). Vero se la porta
// manca: allora rigFailure non avvia i tentativi d'apertura della voce 31
bool MainWindow::nbmCatPortCheck (char const * why, bool failing)
{
  if (m_closing) return false;
  QString const port = m_config.cat_serial_port ();   // vuota: CAT non seriale, TCI, solo ascolto (voce 485)
  if (!nbm::catport::watchable (port))
    {
      if (m_nbmCatPort.missing ())
        {
          LOG_INFO ("CAT: porta da guardare tolta (radio cambiata o solo ascolto), fine attesa");
          nbmClearAlert (QStringLiteral ("cat"));   // voce 594: «porta sparita» non vale piu'
        }
      m_nbmCatPort.reset ();
      m_nbmCatPortPoll.stop ();
      return false;
    }
  // con le Impostazioni aperte decide l'operatore (le riapplica lei); al guasto si guarda comunque
  if (inSettings && !failing) return m_nbmCatPort.missing ();
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  bool const present = nbmCatPortPresent (port);
  bool const inUse = failing || m_config.is_transceiver_online () || m_nbmCatReconnect.retrying ();
  bool const wasMissing = m_nbmCatPort.missing ();
  switch (m_nbmCatPort.check (now, port, present, inUse))
    {
    case nbm::catport::Act::Lost:
      {
        bool const txOn = m_auto || m_transmitting || m_tune;
        LOG_WARN ("CAT: la porta " << port.toStdString () << " della radio non c'e' piu' fra quelle del sistema ("
                  << why << "; cavo USB staccato o radio spenta?): CAT chiuso, "
                  << (txOn ? "TX fermata e «Abilita TX» spento" : "TX gia' spenta")
                  << ", nessun tentativo d'apertura finche' manca, controllo ogni 5 s");
        m_nbmHuntTxBlocked = m_nbmMaHalt = true;   // Multi Answer e Caccia non riaccendono la TX da sole
        m_nbmCatReconnect.reset ();                // niente aperture a vuoto (voce 31): ci pensa questo controllo
        QString const text = tr ("The radio's port %1 has disappeared (USB cable unplugged, or radio switched off?). "
                                 "NBMODES checks every 5 s and reconnects by itself as soon as the port is back; "
                                 "transmission stays off until you enable it again.").arg (port);
        if (!failing && m_config.is_transceiver_online ())
          {
            // CAT ancora aperto (Hamlib non ha ancora visto niente, o e' fermo nel driver): si chiude come per un
            // guasto, cosi' TX, Multi Answer, Caccia e beacon si fermano per la strada di sempre
            // (handle_transceiver_failure -> rigFailure, che qui trova la porta gia' segnata come mancante)
            m_config.cat_port_lost (tr ("The radio's port %1 has disappeared.").arg (port));
          }
        nbmShowAlert (QStringLiteral ("cat"), nbm::alerts::Rank::Cat, nbm::alerts::Kind::State, tr ("Rig Control Error"), text);
        m_nbmCatPortPoll.start ();
        return true;
      }
    case nbm::catport::Act::Back:
      LOG_INFO ("CAT: la porta " << port.toStdString () << " e' tornata dopo "
                << m_nbmCatPort.lastDownMs () / 1000 << " s (" << why << "): CAT riaperto fra "
                << nbm::catport::kSettleMs / 1000.0 << " s, la TX resta spenta finche' non la riaccende l'operatore");
      m_nbmCatPortPoll.stop ();
      if (m_config.is_transceiver_online ())   // CAT gia' riaperto (Impostazioni): niente da fare
        {
          // voce 551: si toglie anche «porta sparita», che restava sullo schermo; voce 594: anche su Windows, se no
          // terrebbe nascosti gli avvisi dell'audio
          nbmClearAlert (QStringLiteral ("cat"));
          return false;
        }
      // la riconnessione della voce 31 (nbmReconnectTick) riapre la radio, riprova se il driver non e' ancora pronto
      // e toglie l'avviso quando risponde (nbmCatReconnectDone)
      m_nbmCatReconnect.reset ();
      m_nbmCatReconnect.setSlowAfter (60000);
      // IC8TEM-Claude (18/12, revisione avversaria della generale prima della 1.11.0): la serie di riconnessione (voce 31) dopo la patch
      // v495-orologio conta col tempo dall'avvio del PC (nbmReconnectTick usa uptimeMs): con l'ora di Windows qui il
      // tentativo non arrivava mai e il CAT non si riapriva da solo quando la porta tornava
      m_nbmCatReconnect.failed (nbm::power::uptimeMs (), nbm::catport::kSettleMs);
      m_first_error = false;   // i guasti dei tentativi restano nella serie (niente secondo tentativo immediato)
      // nel riquadro rosso al posto di «porta sparita»; lo toglie nbmCatReconnectDone quando la radio risponde
      nbmShowAlert (QStringLiteral ("cat"), nbm::alerts::Rank::Cat, nbm::alerts::Kind::State, tr ("Rig Control Error"),
                    tr ("The radio's port %1 is back: reconnecting. Transmission stays off until you enable it again.")
                    .arg (port));
      return false;
    case nbm::catport::Act::Nothing:
      // voce 594: scelta un'altra porta COM, «porta sparita» parla di quella di prima
      if (wasMissing && !m_nbmCatPort.missing ()) nbmClearAlert (QStringLiteral ("cat"));
      break;
    }
  if (!m_nbmCatPort.missing ()) m_nbmCatPortPoll.stop ();
  return m_nbmCatPort.missing ();
}

// IC8TEM-Claude (18/12, voce 499, IC8TEM: «Ferma MA e Caccia»): banda cambiata dalla manopola della radio con la Multi
// Answer o la Caccia W&P+ accese. La regola (Fake It, crossband, QO-100, letture fuori banda, cambi chiesti da NBMODES,
// conferma dopo 1,5 s) e' in nbm::ma::BandKnobGuard (widgets/NbmMaLogic.hpp, prova test_nbm_multianswer_sim).
// Chiamata da synchronizeOperatingBandState a ogni lettura della radio e a ogni cambio chiesto da NBMODES.
void MainWindow::nbmBandKnobObserve (bool nbmodesRequest)
{
  if (!m_nbmBandKnobTimer.interval ())
    {
      m_nbmBandKnobTimer.setSingleShot (true);
      m_nbmBandKnobTimer.setInterval (int (nbm::ma::BandKnobGuard::kConfirmMs) + 100);
      connect (&m_nbmBandKnobTimer, &QTimer::timeout, this, [this] {nbmBandKnobConfirm ();});
    }
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  QString const band = nominalRxBand ();
  QString const txBand = m_config.bands ()->find (m_operatingFrequency.tx ());   // vuota senza TX nota
  if (nbmodesRequest)
    {
      // Solo un cambio di RX mandato davvero alla radio (dispatchNominalFrequency, nbmRecoverWithFrequency) sposta la
      // banda di lavoro. setXIT passa di qui anche subito dopo una lettura della manopola (tx = rx nuova + xit, con lo
      // split acceso) e alla fine di ogni TX: se spostasse la banda di lavoro lo stop non arriverebbe mai.
      bool const asked = m_nbmBandKnobAskedMs && now - m_nbmBandKnobAskedMs >= 0 && now - m_nbmBandKnobAskedMs < 2000;
      if (asked)
        {
          m_nbmBandKnobAskedMs = 0;
          m_nbmBandKnob.moved (now, band, txBand);
        }
      return;   // voce 511: se la frequenza chiesta e' fuori da tutte le bande lo dice la lettura della radio che segue
    }
  // senza CAT (radio None, solo ascolto, radio non in linea) nessuna manopola: la banda di lavoro segue e basta
  bool const cat = m_config.is_transceiver_online () && !m_config.is_dummy_rig () && m_rigState.online ();
  bool const active = cat && (m_nbmMaOn || m_nbmHuntOn);
  using Act = nbm::ma::BandKnobGuard::Act;
  if (m_nbmBandKnob.observe (now, band, txBand, active) == Act::Wait && !m_nbmBandKnobTimer.isActive ())
    m_nbmBandKnobTimer.start ();
  nbmOutOfBandCheck ();
}

// IC8TEM-Claude (22/12, voce 511): a ogni lettura della radio, e una volta al secondo finche' resta fuori da tutte le bande
void MainWindow::nbmOutOfBandCheck ()
{
  bool const active = !m_closing && (m_nbmMaOn || m_nbmHuntOn) && m_config.is_transceiver_online ()
    && !m_config.is_dummy_rig () && m_rigState.online ();
  auto const& dial = m_operatingFrequency.snapshot ();
  bool const freqCal = m_mode == QLatin1String ("FreqCal");   // voce 629
  bool outside = false;
  // quasi sempre la radio e' su una banda: gli offset si guardano solo se non lo e'
  if (active && dial.rx && m_config.bands ()->find (dial.rx).isEmpty ())
    {
      nbm::oob::Offsets offsets;
      for (auto const& s : m_config.stations ()->station_list ()) offsets << qMakePair (s.band_name_, qint64 (s.offset_));
      outside = nbm::oob::outside (dial.rx, nbm::oob::settled (dial.pendingRx, dial.recoveryRequired, freqCal),
                                   m_nbmXbandOn, offsets,
                                   [this] (quint64 f) {return m_config.bands ()->find (Frequency (f));});
    }
  using Act = nbm::oob::Guard::Act;
  auto const act = m_nbmOutOfBand.check (QDateTime::currentMSecsSinceEpoch (), active, outside, nbmRigBusy (),
                                         m_nbmRxReadings, m_config.cat_reports_changes_only (), freqCal);
  if (act != Act::Wait && act != Act::StopTx) m_nbmOutOfBandTimer.stop ();
  else if (!m_nbmOutOfBandTimer.isActive ())
    {
      if (!m_nbmOutOfBandTimer.interval ())
        {
          m_nbmOutOfBandTimer.setInterval (1000);
          connect (&m_nbmOutOfBandTimer, &QTimer::timeout, this, [this] {nbmOutOfBandCheck ();});
        }
      m_nbmOutOfBandTimer.start ();
    }
  if (act == Act::Nothing || act == Act::Wait) return;
  QString const mhz = QString::number (double (dial.rx) / 1.e6, 'f', 3);
  // voce 629: in FreqCal la radio e' fuori banda di proposito. Si ferma la TX; Multi Answer e Caccia restano accese (anche
  // nel .ini) ma, come dopo un Halt, la TX la riabilita l'operatore
  if (act == Act::StopTx)
    {
      bool const txOn = m_auto || m_transmitting || m_tune || g_iptt == 1;
      if (!txOn && m_nbmHuntTxBlocked && m_nbmMaHalt) return;   // gia' detto
      LOG_INFO ("BANDA: FreqCal su " << mhz.toStdString () << " MHz, fuori da tutte le bande: "
                << (txOn ? "TX fermata, " : "") << (m_nbmMaOn ? "Multi Answer" : "Caccia W&P+")
                << " resta accesa ma non riaccende la TX da sola");
      m_nbmHuntTxBlocked = m_nbmMaHalt = true;
      if (txOn) requestTxStop (TxEvidence::TxStopReason::UserHalt);
      if (m_nbmMaOn) nbmMaRefresh ();
      nbmV497Tip (tr ("FreqCal outside the amateur bands: transmission stopped. Multi Answer and Hunt stay as they are: "
                      "choose a band, then press Enable Tx to go on."));
      return;
    }
  LOG_WARN ("BANDA: la radio e' da " << nbm::oob::Guard::kStopMs / 1000 << " s su " << mhz.toStdString ()
            << " MHz, fuori da tutte le bande, con " << (m_nbmMaOn ? "Multi Answer" : "")
            << (m_nbmMaOn && m_nbmHuntOn ? " e " : "") << (m_nbmHuntOn ? "Caccia W&P+" : "")
            << " accese: TX fermata, Multi Answer e Caccia spente");
  nbmMaHuntStop (tr ("radio outside every band"));
  nbmV497Tip (tr ("The radio is on %1 MHz, outside every amateur band: transmission, Multi Answer and Hunt stopped. "
                  "Go back to a band and turn them on again.").arg (mhz));
}

void MainWindow::nbmBandKnobConfirm ()
{
  if (m_closing) return;
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  bool const cat = m_config.is_transceiver_online () && !m_config.is_dummy_rig () && m_rigState.online ();
  using Act = nbm::ma::BandKnobGuard::Act;
  QString const band = nominalRxBand ();
  switch (m_nbmBandKnob.confirm (now, band, cat && (m_nbmMaOn || m_nbmHuntOn)))
    {
    case Act::Wait: m_nbmBandKnobTimer.start (); break;
    case Act::Stop: nbmBandKnobStop (m_nbmBandKnob.stoppedFrom (), band); break;
    case Act::Nothing: break;
    }
}

void MainWindow::nbmBandKnobStop (QString const& from, QString const& to)
{
  bool const ma = m_nbmMaOn;
  bool const hunt = m_nbmHuntOn;
  bool const txOn = m_auto || m_transmitting || m_tune || g_iptt == 1;
  int const queued = m_nbmMaQueue.size () + m_nbmMaSlots.size ();
  LOG_WARN ("BANDA: la radio e' passata da " << from.toStdString () << " a " << to.toStdString ()
            << " (manopola o comando della radio) con " << (ma ? "Multi Answer" : "") << (ma && hunt ? " e " : "")
            << (hunt ? "Caccia W&P+" : "") << " accese: " << (txOn ? "TX fermata, " : "")
            << (ma ? "Multi Answer spenta" : "") << (ma && hunt ? ", " : "") << (hunt ? "Caccia spenta" : "")
            << ", coda della banda vecchia svuotata (" << queued << " chiamate e slot)");
  nbmMaHuntStop (tr ("band changed on the radio"));
  showStatusMessage (tr ("The radio moved from %1 to %2: transmission, Multi Answer and Hunt stopped, the calls of "
                         "the old band cleared. Turn them on again on the new band.").arg (from, to));
}

// TX, Multi Answer e Caccia fermate e coda svuotata: banda cambiata dalla manopola (voce 499) o radio fuori da tutte le
// bande (voce 511)
void MainWindow::nbmMaHuntStop (QString const& huntWhy)
{
  bool const ma = m_nbmMaOn;
  bool const hunt = m_nbmHuntOn;
  bool const txOn = m_auto || m_transmitting || m_tune || g_iptt == 1;
  m_nbmHuntTxBlocked = m_nbmMaHalt = true;
  if (txOn) requestTxStop (TxEvidence::TxStopReason::UserHalt);
  // nbmMaSet (false) svuota coda, slot, bersaglio, prove, lasciati, ignorati e messaggi della TX; qui anche le
  // risposte del periodo e chi ho chiamato (W2): erano tutte della banda vecchia
  if (ma) nbmMaSet (false);
  m_nbmMaQueue.clear ();
  m_nbmMaSlots.clear ();
  m_nbmMaSlotRx.clear ();
  m_nbmMaToMe.clear ();
  m_nbmMaRecent.clear ();
  m_nbmMaTxMsgs.clear ();
  m_nbmMaWaveMsgs.clear ();
  nbmTxSwitchMaDrop ();           // voce 555
  m_nbmMaTarget.clear ();
  nbmMaForgetChosen ();   // voce 694
  m_nbmMaTxTo.clear ();
  m_nbmMaHeardTarget = false;
  m_nbmMaCqAfterQso = false;
  m_nbmMaPrevDriving = false;
  if (hunt) nbmHuntSet (false, huntWhy);
  m_nbmHuntCallers.clear ();
  if (ma) nbmMaRefresh ();
}

// IC8TEM-Claude (18/12, voce 499, IC8TEM: «Copia di sicurezza»): copia dell'ultimo .ini buono (widgets/NbmIniBackup.hpp).
// QSettings scrive il .ini da solo poco dopo ogni modifica; qui, una volta al minuto, se il file e' cambiato ed e' sano
// diventa la copia di sicurezza. All'avvio la rimette main.cpp, alla chiusura la aggiorna main.cpp dopo l'ultimo sync.
// Costo: un'occhiata alla data del file al minuto; la lettura (decine di kB) solo quando e' cambiato.
void MainWindow::nbmIniBackupSetup ()
{
  auto * t = new QTimer {this};
  connect (t, &QTimer::timeout, this, [this] {nbmIniBackupTick ();});
  t->start (60000);
  QTimer::singleShot (15000, this, [this] {nbmIniBackupTick ();});   // la prima subito dopo l'avvio
}

void MainWindow::nbmIniBackupTick ()
{
  QString const ini = m_settings->fileName ();
  if (ini.isEmpty () || !m_nbmIniWatch.changed (ini)) return;
  if (nbm::inibackup::keepDaily (ini))   // voce 739: la prima del giorno resta per 7 giorni
    LOG_INFO ("Impostazioni: copia di oggi tenuta (" << nbm::inibackup::dailyPath (ini, QDate::currentDate ()).toStdString () << ")");
  static auto lastBad = nbm::inibackup::Health::Good;   // nel registro una volta per guasto, non ogni minuto
  nbm::inibackup::Health health {nbm::inibackup::Health::Good};
  if (nbm::inibackup::keep (ini, &health))
    LOG_INFO ("Impostazioni: copia di sicurezza aggiornata (" << nbm::inibackup::backupPath (ini).toStdString () << ")");
  else if (health != nbm::inibackup::Health::Good)
    {
      // mai copiare un file rovinato sopra la copia buona; si riguarda al giro dopo (puo' essere a meta' scrittura)
      m_nbmIniWatch.forget ();
      if (health != lastBad)
        LOG_WARN ("Impostazioni: il .ini ora e' " << nbm::inibackup::healthText (health)
                  << ": copia di sicurezza NON aggiornata (resta quella di prima)");
    }
  lastBad = health;
}

// IC8TEM-Claude (18/12, voce 499, IC8TEM: «Mostro prima le importanti»): riga «PILE-UP GUI» a fine periodo (passata
// finale), dai 40 righe in su (o sempre nelle prove). Dice quanto la finestra ha lavorato per le righe del decoder e
// quanto e' rimasta occupata di fila al massimo (widgets/NbmPileup.hpp)
void MainWindow::nbmPileupPeriodEnd (QString const& mode)
{
  auto const s = m_nbmPileup.periodEnd ();
  if (s.lines < 40 && !(QStandardPaths::isTestModeEnabled () && s.lines > 0)) return;
  LOG_INFO ("PILE-UP GUI " << mode.toStdString () << ": " << s.lines << " righe, finestra occupata "
            << s.totalUs / 1000 << " ms in tutto (" << (s.lines ? s.totalUs / s.lines : 0) << " us per riga, la piu' lenta "
            << s.maxLineUs / 1000 << " ms); " << s.bursts << " gruppi, il piu' lungo " << s.maxBurstUs / 1000
            << " ms di fila per " << s.maxBurstLines << " righe");
}

// solo --test-mode, per la misura: NBM_PILEUP_WAV=<file FT8 da 15 s> decodificato ogni NBM_PILEUP_EVERY s (di serie
// 25) per NBM_PILEUP_REPEAT volte (di serie 6), come «File > Apri». Mai fuori dalle prove
void MainWindow::nbmPileupTestSetup ()
{
  if (!QStandardPaths::isTestModeEnabled ()) return;
  QString const wav = qEnvironmentVariable ("NBM_PILEUP_WAV");
  if (wav.isEmpty () || !QFileInfo::exists (wav)) return;
  int const every = qBound (10, qEnvironmentVariableIsSet ("NBM_PILEUP_EVERY") ? qEnvironmentVariableIntValue ("NBM_PILEUP_EVERY") : 25, 300);
  int const repeat = qBound (1, qEnvironmentVariableIsSet ("NBM_PILEUP_REPEAT") ? qEnvironmentVariableIntValue ("NBM_PILEUP_REPEAT") : 6, 100);
  auto * t = new QTimer {this};
  auto const left = std::make_shared<int> (repeat);
  connect (t, &QTimer::timeout, this, [this, t, wav, left] {
      if (decoderBusy () || !ui->actionOpen->isEnabled () || m_wav_load_coordinator.isLoading ()) return;
      if (*left <= 0) {t->stop (); LOG_INFO ("PILE-UP prova: finita"); return;}
      --*left;
      LOG_INFO ("PILE-UP prova: decodifica di " << wav.toStdString () << " in " << m_mode.toStdString ()
                << " (ne restano " << *left << ")");
      monitor (false);
      m_path = wav;
      m_diskData = true;
      on_stopButton_clicked ();
      read_wav_file (wav);
    });
  t->start (every * 1000);
  LOG_INFO ("PILE-UP prova: " << wav.toStdString () << " ogni " << every << " s, " << repeat << " volte");
}
