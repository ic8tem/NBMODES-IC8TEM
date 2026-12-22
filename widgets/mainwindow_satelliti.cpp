// NBMODES-IC8TEM - bande satellite: QO-100 e RS-44 (GPLv3)
// IC8TEM-Claude (22/12, voce 659, IC8TEM: «qo-100 deve essere trattato come una banda (perché tutta la compilazione comunque
// deve ricondurre all'uso delle due modalità: radio e sdr, ma di fatto interagisci in una sorta di split). quindi se puoi
// addirittura ripristinare da wsjt-x il full duplex per qo-100 allora andiamo bene»). Le regole sono in NbmSatBand.hpp
// (prova test_nbm_sat_band), qui c'e' l'aggancio alla finestra:
//  - un clic sulla pillola mette a posto coppia di frequenze e ricezione (SDR o radio), senza toccare la coppia scelta in
//    Strumenti › Crossband: cambiando banda torna quella;
//  - in FT8 e FT4 si riceve anche mentre si trasmette, qualunque sia la voce «Full Duplex Mode» del menu, che non cambia;
//  - la mia eco dal satellite si vede, segnata, e non fa partire niente; le righe degli altri nei periodi in cui trasmetto si
//    vedono e si segnalano, ma non guidano le funzioni automatiche.
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "Configuration.hpp"
#include "Decoder/decodedtext.h"
#include "Logger.hpp"
#include "NbmCrossbandDialog.hpp"
#include "NbmQo100.hpp"
#include "NbmSatStrip.hpp"
#include "Radio.hpp"
#include "models/Bands.hpp"
#include "models/StationList.hpp"

#include <QScrollBar>
#include <QSettings>

extern qint32 g_iptt;

nbm::satband::Band MainWindow::nbmSatBand () const
{
  return nbm::satband::bandOf (nbmCrossbandEngaged (), m_nbmXband.satName, qint64 (m_operatingFrequency.rx ()));
}

bool MainWindow::nbmFullDuplex () const
{
  return nbm::satband::fullDuplex (ui->actionFull_Duplex_Mode->isChecked (), nbmSatBand (), m_mode);
}

// ---------------------------------------------------------------- coppia di frequenze della banda

// La coppia che serve su questo dial: vuota = quella scelta dall'operatore in Strumenti › Crossband (o nessuna)
QString MainWindow::nbmSatPairWanted (qint64 rxDial) const
{
  if (rxDial <= 0) return m_nbmSatPair;   // frequenza non ancora nota
  nbm::crossband::Profile own;
  if (nbmCrossbandLoad (m_settings, &own, nullptr) && nbm::crossband::engaged (own, rxDial)) return {};
  if (nbmQo100Enabled () && nbm::qo100::inDownlink (rxDial))
    return m_settings->value ("NBM/Qo100/Decode", "FT8+FT4").toString () == QLatin1String ("FT4")
      ? QStringLiteral ("qo100-ft4") : QStringLiteral ("qo100-ft8");
  // voce 660: la pillola RS-44 l'ha accesa, si spegne dalla finestra del satellite
  if (nbmRs44Enabled () && rxDial >= 435610000 && rxDial <= 435670000) return QStringLiteral ("rs44");
  return {};
}

bool MainWindow::nbmRs44Enabled () const
{
  return m_settings->value ("NBM/Rs44/Enabled", false).toBool ();
}

// 435,610-435,670 MHz si chiama «RS-44» solo per chi la usa (pillola, o coppia scelta in Crossband); per gli altri resta 70cm
void MainWindow::nbmRs44BandName ()
{
  nbm::crossband::Profile own;
  bool const on = nbmRs44Enabled ()
    || (nbmCrossbandLoad (m_settings, &own, nullptr) && nbm::satband::bandOfName (own.satName) == nbm::satband::Band::Rs44);
  if (on == Bands::rs44 ()) return;
  Bands::rs44 (on);
  LOG_INFO ("Banda RS-44 " << (on ? "accesa: 435,610-435,670 MHz" : "spenta: 435,610-435,670 MHz torna 70cm"));
}

// Solo i dati della coppia: la correzione la mette chi cambia la frequenza, dial TX e riga nbmCrossbandUpdateLabel ()
void MainWindow::nbmSatPairFor (qint64 rxDial)
{
  if (rxDial == m_nbmSatPairDial) return;
  m_nbmSatPairDial = rxDial;
  auto const want = nbmSatPairWanted (rxDial);
  if (want != m_nbmSatPair)
    {
      m_nbmSatPair = want;
      nbmCrossbandLoadPair ();
      LOG_INFO ("Banda satellite: per " << rxDial << " Hz la coppia RX/TX e' "
                << (want.isEmpty () ? m_nbmXbandOn ? "quella scelta in Crossband" : "nessuna" : want.toStdString ()));
    }
  nbmSatRigFor (rxDial);
  nbmRs44Aim (rxDial);   // voce 660: il Doppler parte insieme alla frequenza
}

// voce 660: modi e split della radio con questo dial sulla banda satellite, al posto delle Impostazioni (NbmSatBand.hpp)
nbm::satband::RigSetup MainWindow::nbmSatRigSetup (qint64 rxDial) const
{
  bool const pair = m_nbmXbandOn && !m_nbmXbandFree && nbm::crossband::engaged (m_nbmXband, rxDial);
  // dove sta davvero la radio, tolti LNB, transverter e up-converter
  auto const radio = [this] (qint64 hz, bool tx) {
      auto const * s = m_config.stations ();
      return !s || hz <= 0 ? hz : hz + qint64 (tx ? s->tx_offset (Frequency (hz)) : s->offset (Frequency (hz)));
    };
  bool const two = pair && nbm::satband::twoBands (radio (rxDial, false), radio (nbm::crossband::map (m_nbmXband, rxDial), true));
  return nbm::satband::rigSetup (pair ? nbm::satband::bandOfName (m_nbmXband.satName) : nbm::satband::Band::None,
                                 m_nbmXband.kind == nbm::crossband::Kind::Inverting, nbmSdrMainRx (rxDial),
                                 m_config.settings_split (), m_config.rig_sets_tx_mode (), two);
}

// Alla radio vanno col comando di frequenza che segue. Mai in trasmissione: chi chiama lo ha gia' guardato
void MainWindow::nbmSatRigFor (qint64 rxDial)
{
  using nbm::satband::Side;
  auto const setup = nbmSatRigSetup (rxDial);
  // Modo «USB» nelle Impostazioni = radio in fonia (audio dal microfono); negli altri casi il modo dati (LSB-D, DATA-REV), che il
  // CAT cambia in fonia se la radio non ce l'ha
  bool const voice = m_config.settings_mode () == Transceiver::USB;
  auto const mode = [voice] (Side s) {
      return s == Side::Usb ? (voice ? Transceiver::USB : Transceiver::DIG_U)
        : s == Side::Lsb ? (voice ? Transceiver::LSB : Transceiver::DIG_L) : Transceiver::UNK;
    };
  Configuration::SatelliteRig rig;
  rig.active = setup.active;
  rig.rx = mode (setup.rx);
  rig.tx = mode (setup.tx);
  rig.split = setup.split;
  rig.duplex = setup.duplex;
  m_config.satellite_rig (rig);
}

// riceve l'SDR: la radio serve solo a trasmettere e sta sulla salita, anche col VFO di ricezione
bool MainWindow::nbmRadioOnUplink (qint64 rxDial) const
{
  return m_nbmXbandOn && !m_nbmXbandFree && nbm::satband::bandOfName (m_nbmXband.satName) != nbm::satband::Band::None
    && nbmSdrMainRx (rxDial);
}

// Con la coppia attiva RX e TX vanno mandate alla radio separatamente. Non in split libero (la regola l'operatore) e non se riceve
// l'SDR (la radio sta gia' sulla salita)
bool MainWindow::nbmSplitMissing () const
{
  return nbmCrossbandEngaged () && !m_config.split_mode () && !m_nbmXbandFree
    && !nbmRadioOnUplink (qint64 (m_operatingFrequency.rx ()));
}

// correzione del dial di ricezione della radio con la coppia attiva: quella dell'LNB, o tutta la strada fino alla salita; in piu'
// il Doppler di RS-44 (voce 660), di ricezione o di trasmissione
qint64 MainWindow::nbmPairRxCorrection (qint64 rxDial) const
{
  return nbmRadioOnUplink (rxDial) ? nbm::satband::radioOnUplink (m_nbmXband, rxDial) + m_nbmSatDopTx
    : m_nbmXbandRxCorr + m_nbmSatDopRx;
}

MainWindow::Frequency MainWindow::nbmRigDialFor (Frequency rxDial) const
{
  auto const rx = qint64 (rxDial);
  bool const pair = m_nbmXbandOn && nbm::crossband::engaged (m_nbmXband, rx);
  return pair && nbmRadioOnUplink (rx) ? Frequency (rx + nbmPairRxCorrection (rx)) : rxDial;
}

// ---------------------------------------------------------------- SDR o radio in ricezione

// La ricezione principale su questo dial viene dall'SDR? Prima bastava «Ricevi dall'SDR»: con l'SDR sull'LNB del QO-100
// (oscillatore 9750 MHz), tornando in HF non si sentiva piu' niente finche' non lo si spegneva a mano
bool MainWindow::nbmSdrMainRx (qint64 rxDial) const
{
  return !m_tci_audio && m_settings->value ("NBM/Sdr/Enabled", false).toBool ()
    && !m_settings->value ("NBM/Sdr/SameFreq", false).toBool () && nbm::satband::sdrReaches (double (rxDial), nbmSdrLoHz (rxDial))
    && !(nbmRs44Dial (rxDial) && m_settings->value ("NBM/Rs44/Sdr").toString () == QLatin1String ("radio"));
}

// questo dial e' la discesa di RS-44, con RS-44 accesa (dalla pillola o dalla coppia scelta in Crossband)
bool MainWindow::nbmRs44Dial (qint64 rxDial) const
{
  return Bands::rs44 () && nbm::satband::bandOfDownlink (rxDial) == nbm::satband::Band::Rs44;
}

bool MainWindow::nbmSdrMainRx () const
{
  return nbmSdrMainRx (qint64 (m_operatingFrequency.rx ()));
}

// oscillatore del convertitore davanti all'SDR; col QO-100 acceso e niente di scritto, quello di un LNB (nbmQo100SdrConfig)
// voce 660: chi ha un SDR solo e ci attacca l'antenna dei 70 cm per RS-44 lo dice nella finestra del satellite («direct»)
double MainWindow::nbmSdrLoHz (qint64 rxDial) const
{
  if (nbmRs44Dial (rxDial) && m_settings->value ("NBM/Rs44/Sdr").toString () == QLatin1String ("direct")) return 0.0;
  double const lo = m_settings->value ("NBM/Sdr/LoOffsetHz", 0.0).toDouble ();
  return lo == 0.0 && nbmQo100Enabled () ? nbm::qo100::kDefaultLnbLoHz : lo;
}

// ---------------------------------------------------------------- un clic sulla pillola

void MainWindow::nbmSatPrepare (nbm::satband::Band band)
{
  if (m_transmitting || m_tune || g_iptt) return;   // in TX il cambio di banda e' rifiutato, e scritto, da chi viene dopo
  if (band == nbm::satband::Band::Rs44)
    {
      if (!nbmRs44Enabled ()) LOG_INFO ("RS-44: accesa dalla pillola di banda");
      m_settings->setValue ("NBM/Rs44/Enabled", true);
      nbmRs44BandName ();
      m_nbmSatPairDial = -1;   // la coppia si sceglie di nuovo, anche se il dial e' gia' quello
      if (m_mode != "FT4") set_mode ("FT4", ModeEntry::RetunePolicy::Preserve);
      return;
    }
  if (band != nbm::satband::Band::Qo100 || nbmQo100Enabled ()) return;
  // chi ci arriva con un offset TX suo nella riga di stazione (senza la coppia) ha gia' regolato tutto cosi'
  auto const * stations = m_config.stations ();
  Frequency const f {nbm::qo100::kDigital};
  if (stations->tx_offset (f) != stations->offset (f))
    {
      LOG_INFO ("QO-100: spenta in Impostazioni › QO-100 e con un offset TX suo nella stazione, resta com'e' regolata");
      return;
    }
  LOG_INFO ("QO-100: accesa dalla pillola di banda");
  m_settings->setValue ("NBM/Qo100/Enabled", true);
  nbmQo100Apply (false);
}

// ---------------------------------------------------------------- riga del satellite, in tutte le viste

// Dove sotto la frequenza si legge gia' «⇄ TX ...» (scheda della vista normale) col QO-100 non si ripete
void MainWindow::nbmSatStripUpdate ()
{
  if (!m_nbmSatStrip) return;
  auto const band = nbmSatBand ();
  if (band == nbm::satband::Band::Rs44)   // voce 660: orizzonte, passaggio e Doppler si leggono sempre
    {
      bool warn {false};
      QString tip;
      auto const texts = nbmRs44StripTexts (&warn, &tip);
      m_nbmSatStrip->setVariants (texts, warn, tip);
      m_nbmSatStrip->setCursor (Qt::PointingHandCursor);
      if (m_nbmSatStrip->isHidden ())
        {
          m_nbmSatStrip->show ();
          LOG_INFO ("Riga del satellite: " << texts.value (0).toStdString ());
        }
      return;
    }
  if (band == nbm::satband::Band::None || (m_nbmXbandLabel && m_nbmXbandLabel->isVisible ()))
    {
      if (!m_nbmSatStrip->isHidden ()) m_nbmSatStrip->hide ();
      return;
    }
  m_nbmSatStrip->unsetCursor ();
  auto const name = QStringLiteral ("QO-100");
  auto const duplex = nbmFullDuplex () ? QStringLiteral (" · ") + tr ("full duplex") : QString {};
  // senza coppia (offset TX nella riga di stazione) la salita la sa la radio, non il programma
  bool const pair = nbmCrossbandEngaged () && m_nbmXbandLabel;
  auto const line = pair ? QStringLiteral ("  ") + m_nbmXbandLabel->text () : QString {};
  auto const up = pair ? nbm::crossband::uplink (m_nbmXband, qint64 (m_operatingFrequency.rx ()), ui->TxFreqSpinBox->value ()) : 0;
  QStringList v {name + line + duplex, name + line};
  if (up > 0) v << name + QStringLiteral ("  ⇄ TX ") + Radio::pretty_frequency_MHz_string (Frequency (up));
  v << name;
  m_nbmSatStrip->setVariants (v, pair && (up <= 0 || !nbmCrossbandRefusal (1000).isEmpty ()),
                              pair ? m_nbmXbandLabel->toolTip () : QString {});
  if (m_nbmSatStrip->isHidden ())
    {
      m_nbmSatStrip->show ();
      LOG_INFO ("Riga del satellite: " << m_nbmSatStrip->text ().toStdString () << " (larga " << m_nbmSatStrip->width () << " px)");
    }
}

// ---------------------------------------------------------------- dal giro da 100 ms della finestra

void MainWindow::nbmSatTick ()
{
  auto const rx = qint64 (m_operatingFrequency.rx ());
  bool const pair = nbmCrossbandEngaged ();
  if (!(m_transmitting || m_tune || g_iptt))
    {
      if (rx != m_nbmSatDialSeen || rx != m_nbmSatPairDial)   // il secondo: una richiesta rifiutata aveva gia' scelto la coppia
        {
          m_nbmSatDialSeen = rx;
          auto const before = m_nbmSatPair;
          nbmSatPairFor (rx);   // dial girato a mano sulla radio
          if (before != m_nbmSatPair)
            {
              m_nbmXbandWasEngaged = pair && !nbmCrossbandEngaged ();   // correzione e dial TX si riapplicano comunque
              nbmCrossbandUpdateLabel ();
            }
          // SDR o radio in ricezione: cambia passando da una banda che l'SDR sente a una che non sente
          if (m_nbmSdrMain >= 0 && !m_tci_audio
              && (bool (m_nbmSdrMain) != nbmSdrMainRx () || (m_nbmSdrMain && m_nbmSdrMainLo != nbmSdrLoHz (rx))))
            {
              bool const toRadio = m_nbmSdrMain;
              LOG_INFO ("Ricezione " << (toRadio ? "dalla radio: l'SDR non arriva a " : "dall'SDR a ") << rx
                        << " Hz (oscillatore del convertitore " << qint64 (nbmSdrLoHz (rx)) << " Hz)");
              showStatusMessage (toRadio ? tr ("The SDR does not cover this band: receiving from the radio")
                                         : tr ("Receiving from the SDR"));
              nbmApplySdrConfig (true);
            }
        }
      nbmRs44Tick ();
      // SDR acceso o spento dalle Impostazioni, dial cambiato con un trasponder invertente, Doppler di RS-44: la radio va sul dial
      // giusto. Se il comando non e' partito (radio occupata con quello di prima) si riprova dopo mezzo secondo
      if (pair && nbmCrossbandEngaged ())
        {
          bool const moved = nbmPairRxCorrection (rx) != m_operatingFrequency.desiredRxCorrection ()
            || nbmPairTxCorrection () != m_operatingFrequency.desiredTxCorrection ();
          if (moved) nbmPairCorrection (rx);
          auto const f = m_operatingFrequency.snapshot ();
          auto const ms = QDateTime::currentMSecsSinceEpoch ();
          // dopo un guasto la radio la riapre rigFailure, rimettendo tutto a posto: un comando mandato da qui la riaprirebbe e basta
          bool const ready = m_config.is_transceiver_online () && !f.recoveryRequired;
          bool const missing = nbmMonitorForRig ()
            && ((!f.pendingRx && qint64 (f.correctedRx) - rx != m_operatingFrequency.desiredRxCorrection ())
                || (m_config.split_mode () && !f.pendingTx && !m_operatingFrequency.deferred (RigFrequency::Path::Tx)
                    && qint64 (f.correctedTx) - qint64 (f.tx) != m_operatingFrequency.desiredTxCorrection ()));
          if (ready && (moved || (missing && qAbs (ms - m_nbmSatRetryMs) >= 500)))
            {
              m_nbmSatRetryMs = ms;
              reapplyCurrentRigFrequencyCorrection ();
              setXIT (ui->TxFreqSpinBox->value ());
            }
        }
    }
  else nbmRs44Tick ();   // in full duplex l'audio ricevuto va corretto anche mentre trasmetto; i dial restano fermi
  // cambiando vista la riga compare o sparisce entro un secondo
  if (++m_nbmSatSlow >= 10)
    {
      m_nbmSatSlow = 0;
      // la radio si e' aperta dopo (solo allora si sa se il CAT sa mettere il modo sul VFO TX) o le Impostazioni sono cambiate
      if (pair && !(m_transmitting || m_tune || g_iptt)) nbmSatRigFor (rx);
      nbmSatStripUpdate ();
    }
  bool const duplex = nbmFullDuplex ();
  if (duplex != m_nbmDuplexWas)
    {
      m_nbmDuplexWas = duplex;
      if (!ui->actionFull_Duplex_Mode->isChecked ())
        LOG_INFO ("Full duplex " << (duplex ? "acceso: banda satellite, si riceve e si decodifica anche in trasmissione"
                                            : "spento: fuori dalla banda satellite"));
      if (nbmRxFromCard ()) applyRxAudioBufferSize ();   // in TX lo rimanda da solo
      m_nbmTxPeriods.clear ();
      m_nbmSent.clear ();
    }
  if (!duplex || !m_transmitting || (m_mode != "FT8" && m_mode != "FT4")) return;
  auto const now = nbm::clockfix::nowMs ();
  m_nbmTxPeriods.transmitting (now, m_TRperiod);
  if (m_tune) return;
  // messaggi in aria, alla frequenza a cui tornano: quella dell'onda piu' lo spostamento dello split
  auto const note = [&] (QString const& message, double waveHz) {
      nbm::satband::noteSent (m_nbmSent, nbm::satband::plainText (message),
                              qRound (waveHz) + int (m_operatingFrequency.audioOffset ()), now, qint64 (3000 * m_TRperiod));
    };
  if (m_mode == "FT8" && !m_nbmMaWaveMsgs.isEmpty ())
    for (auto const& m : m_nbmMaWaveMsgs) note (m.first, m.second);
  else note (m_currentMessage, m_nbmTxWaveHz);
}

// ---------------------------------------------------------------- righe decodificate mentre trasmetto

// Il periodo di questa decodifica e' uno in cui ho trasmesso: la riga si vede e si segnala, ma non guida niente
bool MainWindow::nbmTxPeriodOnly (DecodeOperatingContext const& context) const
{
  return !context.diskData && (context.mode == "FT8" || context.mode == "FT4") && context.sequenceStart.isValid ()
    && m_nbmTxPeriods.contains (context.sequenceStart.toMSecsSinceEpoch (), context.trPeriod);
}

bool MainWindow::nbmTxPeriodOnly (DecodedText const& line) const
{
  return !m_diskData && (m_mode == "FT8" || m_mode == "FT4")
    && m_nbmTxPeriods.contains (nbm::satband::lineMs (line.string ().left (6), nbm::clockfix::nowMs ()), m_TRperiod);
}

bool MainWindow::nbmOwnEcho (DecodedText const& line, DecodeOperatingContext const& context) const
{
  return !context.diskData && (context.mode == "FT8" || context.mode == "FT4") && nbmOwnEcho (line, nbmTxPeriodOnly (context));
}

bool MainWindow::nbmOwnEcho (DecodedText const& line) const
{
  return !m_diskData && (m_mode == "FT8" || m_mode == "FT4") && nbmOwnEcho (line, nbmTxPeriodOnly (line));
}

bool MainWindow::nbmOwnEcho (DecodedText const& line, bool txPeriod) const
{
  if (!nbmFullDuplex ()) return false;
  QString call, grid;
  line.deCallAndGrid (call, grid);
  return nbm::satband::ownEcho (true, Radio::base_callsign (call.remove ('<').remove ('>')),
                                Radio::base_callsign (m_config.my_callsign ()), line.message (),
                                txPeriod ? m_nbmSent : nbm::satband::Sent {});
}

// «my echo +12 Hz»: quanto torna lontana da dove l'ho mandata, cioe' l'errore di frequenza di tutta la catena
QString MainWindow::nbmEchoTag (DecodedText const& line) const
{
  int offset = 0;
  if (!nbm::satband::echoOffset (line.message (), line.frequencyOffset (), m_nbmSent, &offset)) return tr ("my echo");
  return tr ("my echo %1 Hz").arg (QString::asprintf ("%+d", offset));
}

// Eco: solo in Attivita' di banda, mai nascosta dai filtri e senza suoni (in Frequenza RX c'e' gia' la riga trasmessa)
void MainWindow::nbmShowEcho (DecodedText const& line, QString const& band)
{
  auto const tag = nbmEchoTag (line);
  ui->decodedTextBrowser->displayDecodedText (line, m_config.my_callsign (), m_mode, false, m_logBook, band,
                                              m_config.ppfx (), false, false, 0.0, false, 0, tag, true);
  if (m_position != 0) ui->decodedTextBrowser->horizontalScrollBar ()->setValue (m_position);
  LOG_INFO ("Mia eco dal satellite: " << line.string ().trimmed ().toStdString () << " [" << tag.toStdString () << "]");
}
