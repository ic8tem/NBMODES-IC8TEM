// IC8TEM-Claude (16/12, voce 448, IC8TEM: «se non viene individuata la radio come CAT, quindi sia al primo avvio,
// sia per il futuro, ricorda sempre l'ultima qrg usata quando ti chiudi», IU1MJS): senza CAT si riparte
// dall'ultima QRG usata. La regola sta in widgets/NbmQrgNoCat.hpp (test_nbm_qrg_no_cat); qui solo lettura e
// scrittura del .ini, la richiesta della frequenza e la riga nel registro verboso.
//
// Perche' serve: con la radio «None» Hamlib usa la radio finta, che parte da 145,000 MHz; il cambio di modo
// dell'avvio la portava sulla frequenza standard del modo in 2 m (144,174 in FT8) e alla chiusura Common/DialFreq
// diventava quella. Chi lavora senza CAT (radio sintonizzata a mano, solo audio e VOX) ritrovava ogni volta
// la frequenza, la banda e quindi il log sbagliati.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Configuration.hpp"
#include "Logger.hpp"
#include "models/Bands.hpp"
#include "models/FrequencyList.hpp"
#include "NbmQrgNoCat.hpp"
#include <QSettings>
#include <QTimer>

namespace
{
  QString mhz (qint64 hz)
  {
    return QString::number (double (hz) / 1e6, 'f', 6);
  }

  // chiavi nel .ini dell'istanza (ogni --rig-name ha il suo file)
  char const * const keyFreq = "NBM/QrgNoCat/Freq";
  char const * const keyMode = "NBM/QrgNoCat/Mode";
  char const * const keyBand = "NBM/QrgNoCat/Band";
}

// Al primo collegamento della radio dopo l'avvio (handle_transceiver_update). Con una radio in CAT non fa nulla.
void MainWindow::nbmQrgNoCatStart ()
{
  if (m_nbmQrgNoCatStarted) return;
  m_nbmQrgNoCatStarted = true;
  using namespace nbm::qrgnocat;
  Input in;
  in.catRig = !m_config.is_dummy_rig ();
  in.saved = {m_settings->value (keyFreq, 0).toLongLong (), m_settings->value (keyMode).toString ()};
  // primo avvio dopo l'aggiornamento: la frequenza che le versioni precedenti salvavano alla chiusura (nel
  // .ini non cambia fino alla prossima chiusura)
  in.legacy = {m_settings->value ("Common/DialFreq", 0).toLongLong (), m_settings->value ("Common/Mode").toString ()};
  in.mode = m_mode;
  Lookup look;
  look.inBand = [this] (Hz f) {return !m_config.bands ()->find (Frequency (f)).isEmpty ();};
  // la tabella delle frequenze e' gia' filtrata sul modo di adesso: per un altro modo non si sa
  look.standard = [this] (Hz f, QString const& mode) -> Hz {
    if (mode != m_mode) return 0;
    Frequency standard {0};
    return workingFrequencyAt (m_config.frequencies ()->best_working_frequency (Frequency (f)), standard)
      ? Hz (standard) : 0;
  };
  auto const choice = decide (in, look);
  if (in.catRig)
    {
      LOG_INFO ("QRG senza CAT (voce 448): " << causeText (choice.cause) << ", nessun cambio");
      return;
    }
  LOG_INFO ("QRG senza CAT (voce 448): letta " << mhz (choice.from) << " MHz (modo salvato "
            << (choice.oldKey ? in.legacy.mode : in.saved.mode) << ", modo " << m_mode << "), "
            << (choice.target ? "riprendo " + mhz (choice.target) + " MHz" : QStringLiteral ("nessun cambio"))
            << ", causa: " << causeText (choice.cause));
  if (!choice.target) return;
  // il Monitor riacceso dopo riprende questa e non la 145 della radio finta (la radio riaperta dalle
  // Impostazioni invece non passa di qui: la ripresa vale una volta sola, dopo l'avvio)
  m_operatingFrequency.loadRemembered (Frequency (choice.target));
  m_nbmQrgNoCatMode = m_mode;
  nbmQrgNoCatApply (Frequency (choice.target), 0);
}

// La radio finta puo' avere ancora in corso la prima richiesta dell'avvio: si riprova per qualche secondo.
// Non basta guardare la frequenza del programma: col Monitor acceso prima che la radio risponda, il programma
// ha gia' la QRG ricordata mentre la radio finta e' ancora a 145 MHz; conta quella che dice la radio.
void MainWindow::nbmQrgNoCatApply (Frequency target, int attempt)
{
  // revisione 16/12: se nel frattempo l'operatore (o un comando UDP) ha cambiato modo, vince la sua scelta
  if (m_mode != m_nbmQrgNoCatMode)
    {
      LOG_INFO ("QRG senza CAT (voce 448): modo cambiato in " << m_mode << " durante la ripresa, " << mhz (target)
                << " MHz lasciata stare");
      return;
    }
  m_pendingModeRetune.cancel ();   // niente salto alla frequenza standard della banda della 145 MHz
  if (m_rigState.online () && m_rigState.frequency () == target && m_operatingFrequency.rx () == target
      && !m_operatingFrequency.snapshot ().pendingRx)
    return;
  if (!m_transmitting && !m_operatingFrequency.snapshot ().pendingRx
      && requestNominalFrequencyChange (target, FrequencyRequestOrigin::Automatic))
    {
      setXIT (ui->TxFreqSpinBox->value ());
      return;
    }
  if (attempt >= 20)
    {
      LOG_WARN ("QRG senza CAT (voce 448): " << mhz (target) << " MHz non applicata dopo 20 tentativi, resta "
                << mhz (m_operatingFrequency.rx ()) << " MHz");
      return;
    }
  QTimer::singleShot (250, this, [this, target, attempt] {nbmQrgNoCatApply (target, attempt + 1);});
}

// Alla chiusura (writeSettings; anche al cambio di configurazione, ognuna nel suo .ini). Si salva la frequenza
// di adesso anche con il CAT: se la volta dopo la radio non c'e' si riparte dall'ultima QRG usata davvero. Con la
// radio mai collegata in questa sessione (es. CAT non trovato) si tiene la precedente.
void MainWindow::nbmQrgNoCatSave ()
{
  auto const rx = nbm::qrgnocat::frequencyToSave (qint64 (m_operatingFrequency.rx ()), m_mode,
                                                  hasMsk144BaseFrequency () ? qint64 (m_msk144basefreq) : 0);
  // m_nbmQrgNoCatStarted: la radio (anche quella finta) e' andata online in questa sessione
  if (!nbm::qrgnocat::shouldSave (rx, m_nbmQrgNoCatStarted))
    {
      LOG_INFO ("QRG senza CAT (voce 448): nessuna QRG in questa sessione (radio mai collegata), resta "
                << mhz (m_settings->value (keyFreq, 0).toLongLong ()) << " MHz");
      return;
    }
  auto const band = m_config.bands ()->find (Frequency (rx));
  m_settings->setValue (keyFreq, rx);
  m_settings->setValue (keyMode, m_mode);
  m_settings->setValue (keyBand, band);
  LOG_INFO ("QRG senza CAT (voce 448): salvata " << mhz (rx) << " MHz " << band << ' ' << m_mode
            << (m_config.is_dummy_rig () ? " (radio None)" : " (radio in CAT)"));
}
