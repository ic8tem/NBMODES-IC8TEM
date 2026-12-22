// IC8TEM-Claude (5/12, B2): coppie RX/TX crossband (QO-100, RS-44, 160 m Asia, personale).
//
// Come funziona: la coppia scelta in Strumenti › Crossband RX/TX vale solo mentre il dial RX e'
// nella sua finestra (es. 10489,500-10490,000 MHz). Allora setXIT () manda alla radio, sul percorso
// TX dello split (Rig o Fake It), il dial TX = f(dial RX + XIT) (NbmCrossband.hpp); l'offset del
// transverter/upconverter e' quello della banda di salita, quello dell'LNB della banda di discesa
// (Impostazioni › Frequenze › Stazione, separati per RX e TX da R5). La correzione RX (deriva
// LNB) passa per la correzione per percorso di OperatingFrequency, la stessa del Doppler.
// La TX parte solo dal solito percorso (Abilita TX / Tune) e viene rifiutata, con registro e
// riquadro rosso, se manca lo split o se la radio non e' sul dial TX calcolato.

#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "NbmCrossbandDialog.hpp"
#include "models/Bands.hpp"
#include "Logger.hpp"
#include "NbmTheme.hpp"

extern qint32 g_iptt;

#include <QDateTime>
#include <QSettings>

namespace
{
  // nome corto della coppia: satellite, oppure il nome fino alla parentesi ("160 m Asia")
  QString shortName (nbm::crossband::Profile const& p, QString const& customText)
  {
    if (!p.satName.isEmpty ()) return p.satName;
    if (p.id == QLatin1String {"custom"}) return customText;
    return p.name.section (QStringLiteral (" ("), 0, 0);
  }
}

// IC8TEM-Claude (22/12, voce 659): la coppia in uso: di solito quella scelta in Strumenti › Crossband, sulla banda satellite
// quella della banda (m_nbmSatPair), senza toccare la scelta dell'operatore. Qui solo i dati: correzione RX, dial TX e riga
// si riapplicano da nbmCrossbandUpdateLabel ()
void MainWindow::nbmCrossbandLoadPair ()
{
  nbm::crossband::Profile p;
  qint64 corr {0};
  bool free {false};
  m_nbmXbandOn = nbmCrossbandLoad (m_settings, &p, &corr, &free, m_nbmSatPair);
  m_nbmXbandFree = m_nbmXbandOn && free;   // IC8TEM-Claude (11/12, voce 300, IT9FTP): split libero
  m_nbmXband = m_nbmXbandOn ? p : nbm::crossband::Profile {};
  m_nbmXbandRxCorr = m_nbmXbandOn ? corr : 0;
  m_nbmXbandLastRefusal.clear ();
}

void MainWindow::nbmCrossbandReload (bool fromDialog, bool goToRx)
{
  bool const wasOn = m_nbmXbandOn;
  bool const wasEngaged = nbmCrossbandEngaged ();
  nbmRs44BandName ();   // voce 660
  m_nbmSatPairDial = qint64 (m_operatingFrequency.rx ());
  m_nbmSatPair = nbmSatPairWanted (m_nbmSatPairDial);
  nbmCrossbandLoadPair ();
  if (!m_transmitting && !m_tune && g_iptt == 0) nbmSatRigFor (m_nbmSatPairDial);   // se no al prossimo giro (nbmSatTick)
  bool const on = m_nbmXbandOn;
  auto const& p = m_nbmXband;
  nbmAircraftBandSync ();   // IC8TEM-Claude (22/12, voce 603): coppia QO-100 accesa o spenta senza cambiare frequenza
  if (!on && !wasOn)
    {
      // spento e prima spento (avvio normale): nessun effetto, nemmeno sul registro
      m_nbmXbandWasEngaged = false;
      if (m_nbmXbandLabel) m_nbmXbandLabel->hide ();
      return;
    }
  if (on)
    {
      LOG_INFO ("Crossband: coppia " << p.name.toStdString () << ", "
                << (p.kind == nbm::crossband::Kind::Inverting ? "invertente" : "non invertente")
                << ", valore " << p.value << " Hz, dial RX " << p.rxDial << " Hz (finestra "
                << p.rxLow << "-" << p.rxHigh << "), correzione RX " << m_nbmXbandRxCorr << " Hz, split "
                << (m_config.split_mode () ? "si'" : "NO") << ", modo via CAT "
                << (m_config.rig_mode_controlled () ? "si'" : "no")
                << (m_nbmXbandFree ? ", SPLIT LIBERO (la radio solo per il PTT, nessuna frequenza di TX inviata)" : "")
                << (m_config.is_dummy_rig () ? ", radio Nessuna" : ""));
      // avviso solo quando la coppia e' appena stata scelta, non a ogni avvio
      // revisione di rel1100 (11/12): split libero vuole la radio «None»; con una radio via CAT il programma
      // spegne lo split della radio (sync_transceiver) e la TX andrebbe sul VFO di RX, fuori trasponder
      if (fromDialog && m_nbmXbandFree && !m_config.is_dummy_rig ())
        nbmShowError (tr ("Crossband RX/TX"),
                      tr ("Free split: set Settings › Radio › Rig to “None” with PTT DTR or RTS on the rig's COM port (or VOX), otherwise transmission is refused (with CAT the program would switch the rig's split off and transmit on the RX frequency)."));
      else if (fromDialog && m_nbmXbandFree && m_config.split_mode ())   // revisione 11/12: split libero vuole lo split spento
        nbmShowError (tr ("Crossband RX/TX"),
                      tr ("Free split: set Settings › Radio › Split operation to “None”, otherwise transmission is refused (the program would still move the TX frequency)."));
      // voce 660: sulla banda satellite split e modi li mette il programma, appena il dial ci arriva
      auto const setup = nbmSatRigSetup (p.rxDial);
      // voce 659: con l'SDR in ricezione la radio sta sulla salita e lo split non serve
      if (fromDialog && !(setup.active ? setup.split : m_config.split_mode ()) && !m_nbmXbandFree && !nbmRadioOnUplink (p.rxDial))
        nbmShowError (tr ("Crossband RX/TX"),
                      tr ("Split operation is off (Settings › Radio): transmission will be refused while the crossband pair is active."));
      if (fromDialog && p.kind == nbm::crossband::Kind::Inverting && nbmCrossbandRigModeControlled ()
          && !(setup.active && (setup.tx == nbm::satband::Side::Lsb || m_config.is_dummy_rig ())))
        nbmShowError (tr ("Crossband RX/TX"),
                      tr ("Inverting transponder: set Settings › Radio › Mode to “None” and transmit the uplink in LSB, otherwise transmission is refused."));
      if (goToRx && !m_transmitting && !m_tune && g_iptt == 0)
        requestNominalFrequencyChange (Frequency (p.rxDial), FrequencyRequestOrigin::User);
    }
  else LOG_INFO ("Crossband: spento");
  // coppia cambiata: correzione RX, dial TX e banda degli avvisi si riapplicano qui sotto
  m_nbmXbandWasEngaged = wasEngaged;
  if (nbmCrossbandEngaged () && wasEngaged) m_nbmXbandWasEngaged = false;   // da una coppia all'altra
  nbmCrossbandUpdateLabel ();
}

// IC8TEM-Claude (11/12, voce 300): con la radio «Nessuna» il programma non mette nessun modo sulla radio, anche se
// nelle impostazioni ne resta uno scelto prima (il riquadro Modo e' spento ma configured_mode () lo ricorda):
// in split libero il controllo dell'invertente (salita in LSB) vale solo se il modo va davvero alla radio
bool MainWindow::nbmCrossbandRigModeControlled () const
{
  if (m_nbmXbandFree && m_config.is_dummy_rig ()) return false;
  // voce 660: sulla banda satellite la salita di un trasponder invertente il programma la mette in LSB (nbmSatRigFor): i toni
  // arrivano dritti e non serve piu' il Modo «Nessuno». Con la radio «Nessuna» i modi li mette l'operatore
  auto const& sat = m_config.satellite_rig ();
  if (sat.active && (sat.tx == Transceiver::LSB || sat.tx == Transceiver::DIG_L || m_config.is_dummy_rig ())) return false;
  return m_config.rig_mode_controlled ();
}

bool MainWindow::nbmCrossbandEngaged () const
{
  return m_nbmXbandOn && nbm::crossband::engaged (m_nbmXband, qint64 (m_operatingFrequency.rx ()));
}

QString MainWindow::nbmCrossbandRefusal (qint64 tolerance) const
{
  if (!nbmCrossbandEngaged ()) return {};
  auto const rx = qint64 (m_operatingFrequency.rx ());
  bool const split = m_config.split_mode ();
  // voce 659: a split spento con l'SDR in ricezione la radio trasmette dal suo dial di ricezione, che sta sulla salita
  bool const onUplink = nbmRadioOnUplink (rx);
  auto why = nbm::crossband::txRefusal (m_nbmXband, split, rx, qint64 (m_operatingFrequency.audioOffset ()),
                                        onUplink && !split ? rx + m_operatingFrequency.desiredRxCorrection () - nbmPairTxCorrection ()
                                                           : qint64 (m_operatingFrequency.tx ()),   // voce 660: senza Doppler
                                        ui->TxFreqSpinBox->value (), tolerance,
                                        nbmCrossbandRigModeControlled (), m_nbmXbandFree,
                                        !m_config.is_dummy_rig (), onUplink);
  // la radio ha rifiutato (o non ha confermato) una frequenza: il dial TX chiesto non e' detto
  // che sia quello vero (in split libero il dial TX non e' nostro: voce 300)
  // revisione 11/12: si salta solo con la radio «None»; con una radio via CAT che rifiuta la frequenza la TX
  // partirebbe su un VFO sconosciuto
  if (why.isEmpty () && !(m_nbmXbandFree && m_config.is_dummy_rig ()) && m_operatingFrequency.recoveryRequired ())
    why = QStringLiteral ("la radio non ha accettato l'ultima frequenza (serve il recupero del controllo)");
  return why;
}

bool MainWindow::nbmCrossbandTxOk (bool starting)
{
  // voce 660: frequenza cambiata mentre la radio confermava il Doppler. Fino alla conferma la radio e' ancora sul satellite: la TX
  // aspetta (si riprova al giro dopo), anche andando su una banda senza coppia
  if (starting && m_operatingFrequency.queued ()) return false;
  if (!nbmCrossbandEngaged ())
    {
      m_nbmXbandLastRefusal.clear ();
      return true;
    }
  // all'avvio la radio deve essere esattamente sul dial TX calcolato; se non lo e' ancora
  // (es. dial RX appena cambiato) si prova a mandarcela una volta prima di rifiutare
  auto why = nbmCrossbandRefusal (starting ? 0 : 1000);
  if (!why.isEmpty () && starting && !m_nbmXbandFree && m_config.split_mode () && !m_operatingFrequency.recoveryRequired ())
    {
      setXIT (ui->TxFreqSpinBox->value ());
      why = nbmCrossbandRefusal (0);
    }
  auto const now = QDateTime::currentMSecsSinceEpoch ();
  auto const pending = [this] {
      auto const s = m_operatingFrequency.snapshot ();
      if (s.pendingTx) return true;
      // voce 660: il dial TX della radio non ha ancora l'ultima correzione Doppler. Le radio che lo cambiano solo al PTT non la
      // confermano prima: basta che l'abbiano ricevuta
      if (m_config.split_mode () && qint64 (s.correctedTx) - qint64 (s.tx) != m_operatingFrequency.desiredTxCorrection ()
          && !m_operatingFrequency.deferred (RigFrequency::Path::Tx))
        {
          setXIT (ui->TxFreqSpinBox->value ());
          return true;
        }
      if (m_config.split_mode () || !nbmRadioOnUplink (qint64 (s.rx))) return false;
      // voce 659: a split spento si trasmette dal dial di ricezione, che deve essere arrivato sulla salita
      if (s.pendingRx) return true;
      if (qint64 (s.correctedRx) == qint64 (s.rx) + m_operatingFrequency.desiredRxCorrection ()) return false;
      reapplyCurrentRigFrequencyCorrection ();
      return true;
    };
  if (why.isEmpty () && starting && !(m_nbmXbandFree && m_config.is_dummy_rig ()) && pending ())
    {
      // dial TX mandato ma non ancora confermato dalla radio: la TX aspetta (si riprova al
      // giro successivo di guiUpdate), senza fermare nulla
      if (now - m_nbmXbandLastRefusalMs > 5000)
        LOG_INFO ("Crossband: TX in attesa della conferma del dial TX " << m_operatingFrequency.tx () << " Hz");
      m_nbmXbandLastRefusalMs = now;
      return false;
    }
  if (why.isEmpty ())
    {
      m_nbmXbandLastRefusal.clear ();
      return true;
    }
  // ogni nuovo tentativo si annota; lo stesso motivo a raffica (ogni 100 ms) una volta sola
  if (why != m_nbmXbandLastRefusal || now - m_nbmXbandLastRefusalMs > 5000)
    {
      LOG_WARN ("Crossband " << m_nbmXband.name.toStdString () << ": TX rifiutata "
                << (starting ? "all'avvio" : "durante la trasmissione") << ", " << why.toStdString ());
      auto const want = nbm::crossband::txDial (m_nbmXband, qint64 (m_operatingFrequency.rx ()),
                                                qint64 (m_operatingFrequency.audioOffset ()));
      QString text;
      if (m_nbmXbandFree && !m_config.is_dummy_rig ())   // revisione di rel1100 (11/12)
        text = tr ("Free split: set Settings › Radio › Rig to “None” with PTT DTR or RTS on the rig's COM port (or VOX), otherwise transmission is refused (with CAT the program would switch the rig's split off and transmit on the RX frequency).");
      else if (nbmSplitMissing ())
        text = tr ("Split operation is off (Settings › Radio): with a crossband pair RX and TX must be sent to the rig separately.");
      else if (m_config.split_mode () && m_nbmXbandFree)
        text = tr ("Free split: set Settings › Radio › Split operation to “None”, otherwise transmission is refused (the program would still move the TX frequency).");
      else if (m_nbmXband.kind == nbm::crossband::Kind::Inverting && nbmCrossbandRigModeControlled ())
        text = tr ("Inverting transponder: set Settings › Radio › Mode to “None” and transmit the uplink in LSB, otherwise transmission is refused.");
      else
        text = m_nbmXbandFree
          ? tr ("Free split: the uplink %1 MHz is outside the transponder. Move the TX audio frequency or the RX dial.")
            .arg (Radio::pretty_frequency_MHz_string (Frequency (qMax<qint64> (0, nbm::crossband::uplink (
              m_nbmXband, qint64 (m_operatingFrequency.rx ()), ui->TxFreqSpinBox->value ())))))
          : tr ("The rig is not on the TX frequency of the pair (%1 MHz) or the uplink is outside the transponder. "
                   "Check that the rig/CAT can transmit on a different band in split, the transverter offsets "
                   "and Tools › Crossband RX/TX.")
          .arg (want > 0 ? Radio::pretty_frequency_MHz_string (Frequency (want)) : QStringLiteral ("?"));
      nbmShowError (tr ("Crossband: transmission refused"), text);
    }
  m_nbmXbandLastRefusal = why;
  m_nbmXbandLastRefusalMs = now;
  requestTxStop (TxEvidence::TxStopReason::Error);
  return false;
}

void MainWindow::nbmSetDesiredCorrection (qint64 rx, qint64 tx)
{
  m_nbmDopplerRx = rx;
  m_nbmDopplerTx = tx;
  // con la coppia attiva niente Doppler della Luna (Astro): e' calcolato sulla banda di discesa
  // e sulla salita sarebbe sbagliato (e col trasponder invertente anche di segno); resta la
  // correzione RX della coppia (deriva LNB)
  nbmPairCorrection (qint64 (m_operatingFrequency.rx ()));
}

// IC8TEM-Claude (22/12, voce 659): la correzione giusta per questo dial RX, della coppia o di Astro
void MainWindow::nbmPairCorrection (qint64 rxDial)
{
  bool const pair = m_nbmXbandOn && nbm::crossband::engaged (m_nbmXband, rxDial);
  m_operatingFrequency.setDesiredCorrection (pair ? nbmPairRxCorrection (rxDial) : m_nbmDopplerRx,
                                             pair ? nbmPairTxCorrection () : m_nbmDopplerTx);   // voce 660: Doppler di RS-44
}

void MainWindow::nbmCrossbandUpdateLabel ()
{
  bool const engaged = nbmCrossbandEngaged ();
  if (engaged != m_nbmXbandWasEngaged)
    {
      // entrata/uscita dalla finestra della coppia: correzione RX, dial TX e banda degli avvisi
      m_nbmXbandWasEngaged = engaged;
      nbmSetDesiredCorrection (m_nbmDopplerRx, m_nbmDopplerTx);
      if (!m_transmitting && !m_tune && g_iptt == 0)
        {
          reapplyCurrentRigFrequencyCorrection ();
          setXIT (ui->TxFreqSpinBox->value ());
        }
      LOG_INFO ("Crossband " << m_nbmXband.name.toStdString () << (engaged ? ": attiva" : ": non attiva")
                << " (dial RX " << m_operatingFrequency.rx () << " Hz)");
    }
  // V9: gia' lavorati, nuova banda e colori sulla banda di salita, non su quella di discesa
  auto const rx = qint64 (m_operatingFrequency.rx ());
  auto const audio = ui->TxFreqSpinBox->value ();
  auto const up = engaged ? nbm::crossband::uplink (m_nbmXband, rx, audio) : 0;
  nbmSatBandAlias ();

  if (!m_nbmXbandLabel) return;
  if (!engaged)
    {
      // fuori dalla finestra della coppia (o spenta) tutto come sempre: niente riga in piu'
      if (!m_nbmXbandLabel->isHidden ()) m_nbmXbandLabel->hide ();
      nbmSatStripUpdate ();
      return;
    }
  auto const txDial = nbm::crossband::txDial (m_nbmXband, rx, qint64 (m_operatingFrequency.audioOffset ()));
  auto const name = shortName (m_nbmXband, tr ("Custom pair"));
  auto const qoLine = nbmQo100TxLine (up);   // IC8TEM-Claude (9/12, QO-100): «TX 2400,040 · radio 432,040 · beacon …»
  auto const text = QStringLiteral ("⇄ ") + (!qoLine.isEmpty () ? qoLine : tr ("TX %1 MHz  (%2)")
    .arg (up > 0 ? Radio::pretty_frequency_MHz_string (Frequency (up)) : QStringLiteral ("?"), name))
    + (m_nbmXbandFree ? tr (" · free split") : QString {});   // voce 300 (IT9FTP)
  if (m_nbmXbandLabel->text () != text) m_nbmXbandLabel->setText (text);
  bool const ok = nbmCrossbandRefusal (1000).isEmpty () && up > 0 && nbm::crossband::uplinkInRange (m_nbmXband, up);
  // rosso = la TX sarebbe rifiutata (manca lo split, modo, fuori trasponder...)
  auto const warn = nbm::themeColor (m_settings->value ("NBM/Theme", nbm::defaultThemeName ()).toString (), QStringLiteral ("orange"));
  auto const css = ok ? QString {} : QStringLiteral ("color: %1;").arg (warn.isEmpty () ? QStringLiteral ("#D97B00") : warn);
  if (m_nbmXbandLabel->styleSheet () != css) m_nbmXbandLabel->setStyleSheet (css);
  auto const tip = tr ("Crossband pair active.\nRX (downlink) at the audio offset: %1 MHz\nTX (uplink) at the audio offset: %2 MHz\nTX dial sent to the rig: %3 MHz%4%5")
    .arg (Radio::pretty_frequency_MHz_string (Frequency (rx + audio)),
          up > 0 ? Radio::pretty_frequency_MHz_string (Frequency (up)) : QStringLiteral ("?"),
          txDial > 0 ? Radio::pretty_frequency_MHz_string (Frequency (txDial)) : QStringLiteral ("?"),
          nbmRadioOnUplink (rx) ? tr ("\nThe SDR receives: the radio stays on the uplink")
          : m_nbmXbandRxCorr ? tr ("\nRX correction: %1 Hz").arg (m_nbmXbandRxCorr) : QString {},
          m_nbmXbandFree ? tr ("\nFree split: no TX frequency is sent to the rig, tune it by hand (rig dial = TX dial minus the up-converter oscillator)")
          : m_config.split_mode () || nbmRadioOnUplink (rx) ? QString {} : tr ("\nSplit operation is off: transmission refused"))
    + (nbmFullDuplex () ? tr ("\nFull duplex: reception and decoding go on while transmitting") : QString {});   // voce 659
  if (m_nbmXbandLabel->toolTip () != tip) m_nbmXbandLabel->setToolTip (tip);
  if (m_nbmXbandLabel->isHidden ()) m_nbmXbandLabel->show ();
  nbmSatStripUpdate ();   // voce 659: la stessa riga nelle viste dove questa non si vede
}

// IC8TEM-Claude (11/12, voce 300, revisione): banda di «gia' lavorato», nuova banda e colori = banda del log.
// Con la coppia attiva la salita (V9); con la coppia spenta ma il dial QO-100 il log ricava da solo la salita
// (logFrequencies): senza l'alias il QSO finiva nel log a 13cm e le ricerche guardavano «QO-100», cosi' chi era
// appena stato lavorato non risultava B4. Si chiama anche a coppia spenta (mainwindow.cpp, dial e setXIT).
void MainWindow::nbmSatBandAlias ()
{
  auto const rx = qint64 (m_operatingFrequency.rx ());
  auto const lf = nbm::crossband::logFrequencies (nbmCrossbandEngaged () ? &m_nbmXband : nullptr, rx,
                                                  ui->TxFreqSpinBox->value ());
  if (lf.freqRx > 0 && lf.freq > 0)
    m_logBook.set_band_alias (m_config.bands ()->find (Frequency (rx)), m_config.bands ()->find (Frequency (lf.freq)));
  else m_logBook.set_band_alias ({}, {});
}

void MainWindow::nbmCrossbandOpenDialog ()
{
  NbmCrossbandDialog dlg {m_settings, this};
  if (dlg.exec () != QDialog::Accepted) return;
  nbmCrossbandReload (true, dlg.goToRx ());
}
