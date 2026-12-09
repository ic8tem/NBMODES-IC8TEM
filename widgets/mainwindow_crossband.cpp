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

void MainWindow::nbmCrossbandReload (bool fromDialog, bool goToRx)
{
  bool const wasOn = m_nbmXbandOn;
  bool const wasEngaged = nbmCrossbandEngaged ();
  nbm::crossband::Profile p;
  qint64 corr {0};
  bool const on = nbmCrossbandLoad (m_settings, &p, &corr);
  m_nbmXbandOn = on;
  m_nbmXband = on ? p : nbm::crossband::Profile {};
  m_nbmXbandRxCorr = on ? nbmQo100RxCorrection (corr) : 0;   // IC8TEM-Claude (9/12, QO-100): radio sulla salita
  m_nbmXbandLastRefusal.clear ();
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
                << p.rxLow << "-" << p.rxHigh << "), correzione RX " << corr << " Hz, split "
                << (m_config.split_mode () ? "si'" : "NO") << ", modo via CAT "
                << (m_config.rig_mode_controlled () ? "si'" : "no"));
      // avviso solo quando la coppia e' appena stata scelta, non a ogni avvio
      if (fromDialog && !m_config.split_mode ())
        nbmShowError (tr ("Crossband RX/TX"),
                      tr ("Split operation is off (Settings › Radio): transmission will be refused while the crossband pair is active."));
      if (fromDialog && p.kind == nbm::crossband::Kind::Inverting && m_config.rig_mode_controlled ())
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

bool MainWindow::nbmCrossbandEngaged () const
{
  return m_nbmXbandOn && nbm::crossband::engaged (m_nbmXband, qint64 (m_operatingFrequency.rx ()));
}

QString MainWindow::nbmCrossbandRefusal (qint64 tolerance) const
{
  if (!nbmCrossbandEngaged ()) return {};
  auto why = nbm::crossband::txRefusal (m_nbmXband, m_config.split_mode (),
                                        qint64 (m_operatingFrequency.rx ()),
                                        qint64 (m_operatingFrequency.audioOffset ()),
                                        qint64 (m_operatingFrequency.tx ()),
                                        ui->TxFreqSpinBox->value (), tolerance,
                                        m_config.rig_mode_controlled ());
  // la radio ha rifiutato (o non ha confermato) una frequenza: il dial TX chiesto non e' detto
  // che sia quello vero
  if (why.isEmpty () && m_operatingFrequency.recoveryRequired ())
    why = QStringLiteral ("la radio non ha accettato l'ultima frequenza (serve il recupero del controllo)");
  return why;
}

bool MainWindow::nbmCrossbandTxOk (bool starting)
{
  if (!nbmCrossbandEngaged ())
    {
      m_nbmXbandLastRefusal.clear ();
      return true;
    }
  // all'avvio la radio deve essere esattamente sul dial TX calcolato; se non lo e' ancora
  // (es. dial RX appena cambiato) si prova a mandarcela una volta prima di rifiutare
  auto why = nbmCrossbandRefusal (starting ? 0 : 1000);
  if (!why.isEmpty () && starting && m_config.split_mode () && !m_operatingFrequency.recoveryRequired ())
    {
      setXIT (ui->TxFreqSpinBox->value ());
      why = nbmCrossbandRefusal (0);
    }
  auto const now = QDateTime::currentMSecsSinceEpoch ();
  if (why.isEmpty () && starting && m_operatingFrequency.snapshot ().pendingTx)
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
      if (!m_config.split_mode ())
        text = tr ("Split operation is off (Settings › Radio): with a crossband pair RX and TX must be sent to the rig separately.");
      else if (m_nbmXband.kind == nbm::crossband::Kind::Inverting && m_config.rig_mode_controlled ())
        text = tr ("Inverting transponder: set Settings › Radio › Mode to “None” and transmit the uplink in LSB, otherwise transmission is refused.");
      else
        text = tr ("The rig is not on the TX frequency of the pair (%1 MHz) or the uplink is outside the transponder. "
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
  if (nbmCrossbandEngaged ()) m_operatingFrequency.setDesiredCorrection (m_nbmXbandRxCorr, 0);
  else m_operatingFrequency.setDesiredCorrection (rx, tx);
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
  if (engaged && up > 0)
    m_logBook.set_band_alias (m_config.bands ()->find (Frequency (rx)), m_config.bands ()->find (Frequency (up)));
  else m_logBook.set_band_alias ({}, {});

  if (!m_nbmXbandLabel) return;
  if (!engaged)
    {
      // fuori dalla finestra della coppia (o spenta) tutto come sempre: niente riga in piu'
      if (!m_nbmXbandLabel->isHidden ()) m_nbmXbandLabel->hide ();
      return;
    }
  auto const txDial = nbm::crossband::txDial (m_nbmXband, rx, qint64 (m_operatingFrequency.audioOffset ()));
  auto const name = shortName (m_nbmXband, tr ("Custom pair"));
  auto const qoLine = nbmQo100TxLine (up);   // IC8TEM-Claude (9/12, QO-100): «TX 2400,040 · radio 432,040 · beacon …»
  auto const text = QStringLiteral ("⇄ ") + (!qoLine.isEmpty () ? qoLine : tr ("TX %1 MHz  (%2)")
    .arg (up > 0 ? Radio::pretty_frequency_MHz_string (Frequency (up)) : QStringLiteral ("?"), name));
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
          m_nbmXbandRxCorr ? tr ("\nRX correction: %1 Hz").arg (m_nbmXbandRxCorr) : QString {},
          m_config.split_mode () ? QString {} : tr ("\nSplit operation is off: transmission refused"));
  if (m_nbmXbandLabel->toolTip () != tip) m_nbmXbandLabel->setToolTip (tip);
  if (m_nbmXbandLabel->isHidden ()) m_nbmXbandLabel->show ();
}

void MainWindow::nbmCrossbandOpenDialog ()
{
  NbmCrossbandDialog dlg {m_settings, this};
  if (dlg.exec () != QDialog::Accepted) return;
  nbmCrossbandReload (true, dlg.goToRx ());
}
