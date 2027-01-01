// NBMODES-IC8TEM - banda RS-44 col Doppler (GPLv3)
// IC8TEM-Claude (22/12, voce 660, IC8TEM: «poi introduci una nuova banda RS-44 FT4: in uplink siamo a 145993 LSB e downlink 435612
// USB [...] poi se trovi da internet i dati kepleriani puoi applicare anche il doppler per il passaggio»). La frequenza mostrata e
// scritta nel log e' quella del satellite e non cambia; si muovono la radio e l'SDR. Le regole sono in NbmSatDoppler.hpp e
// NbmSatStation.hpp (prova test_nbm_sat_doppler), l'orbita in NbmSatOrbit.hpp (prova test_nbm_sgp4). Qui l'aggancio:
//  - fra un periodo e l'altro il dial va sul valore di meta' del periodo dopo; dentro il periodo l'audio ricevuto si sposta in
//    continuo (ReceiveAudio.hpp) e l'onda da trasmettere nasce gia' corretta: alla radio niente comandi mentre riceve o trasmette;
//  - la TX resta tutta fra 145,935 e 145,995 MHz anche dopo la correzione;
//  - col satellite sotto l'orizzonte niente CQ, Multi Answer e Caccia; a mano si puo', con l'avviso;
//  - una riga in tutte le viste, e con un clic la finestra coi passaggi e i dati orbitali.
// Un conto al secondo, solo con RS-44 scelta.
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "Audio/NbmSdrInput.hpp"
#include "Configuration.hpp"
#include "Logger.hpp"
#include "NbmClockFix.hpp"
#include "NbmRs44.hpp"
#include "NbmSatStrip.hpp"
#include "Radio.hpp"
#include "models/Bands.hpp"
#include "nbm_doppler_step.hpp"

#include <QComboBox>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QSettings>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

extern qint32 g_iptt;

namespace
{
  using nbm::satdop::Sky;

  constexpr qint64 kUplinkLow = 145935000, kUplinkHigh = 145995000;
  constexpr double kOldDays = 14.0;      // oltre, l'errore dell'orbita arriva a un secondo: decine di Hz a meta' passaggio
  constexpr double kFarHz = 1500.0;      // dial cosi' lontano da quello giusto: spostare l'audio non serve

  QString hhmm (qint64 ms) {return QDateTime::fromMSecsSinceEpoch (ms, Qt::UTC).toString (QStringLiteral ("hh:mm"));}
  QString whole (double v) {return QString::number (qRound (v));}
  QString kHz (double hz) {return (hz < 0 ? QStringLiteral ("-") : QStringLiteral ("+")) + QLocale {}.toString (qAbs (hz) / 1000.0, 'f', 1);}
  QString mhz (double hz) {return Radio::pretty_frequency_MHz_string (Radio::Frequency (qMax (0.0, hz)));}
}

nbm::Rs44& MainWindow::nbmRs44State ()
{
  if (!m_nbmRs44)
    {
      m_nbmRs44 = std::make_shared<nbm::Rs44> ();
      m_nbmRs44->elements = new nbm::SatElements {m_settings, &m_network_manager, this};
      connect (m_nbmRs44->elements, &nbm::SatElements::changed, this, [this] {nbmRs44Orbit ();});
      nbmRs44Orbit ();
    }
  return *m_nbmRs44;
}

bool MainWindow::nbmRs44On () const
{
  return nbmSatBand () == nbm::satband::Band::Rs44;
}

// dati orbitali o locatore nuovi: l'orbita si rifa'
void MainWindow::nbmRs44Orbit ()
{
  if (!m_nbmRs44) return;
  auto& s = *m_nbmRs44;
  auto const grid = m_config.my_grid ().trimmed ();
  auto const epoch = s.elements->tle ().epochMs;
  if (grid == s.grid && epoch == s.epochMs) return;
  s.grid = grid;
  s.epochMs = epoch;
  s.secondMs = 0;   // posizione e dial subito, non fra un secondo
  nbm::sat::Observer here;
  s.gridOk = nbm::sat::observerFromGrid (grid, &here);
  s.station.clear ();
  if (s.gridOk && s.elements->valid ()) s.station.set (s.elements->tle (), here);
  LOG_INFO ("RS-44: orbita " << (s.station.known () ? "pronta" : s.gridOk ? "senza dati, niente Doppler" : "senza locatore, niente Doppler")
            << (s.station.known () && grid.size () < 6 ? " (locatore di 4 caratteri: posizione approssimata)" : ""));
}

// ---------------------------------------------------------------- dial della radio e dell'SDR

qint64 MainWindow::nbmRs44PeriodMs () const {return qMax (qint64 (1000), qRound64 (m_TRperiod * 1000.0));}

// fine dell'audio che serve al decoder, piu' un giro della finestra
qint64 MainWindow::nbmRs44DataMs () const
{
  qint64 const per = nbmRs44PeriodMs (), data = qint64 (m_hsymStop) * 288 + 60;
  return data > per / 2 && data < per - 300 ? data : per - 700;
}

// le due correzioni Doppler per questo dial; gap = la pausa fra un periodo e l'altro. Alla radio le manda nbmSatTick
void MainWindow::nbmRs44Dials (qint64 rxDial, qint64 now, bool gap)
{
  using namespace nbm::satdop;
  auto& s = nbmRs44State ();
  double const rr = s.station.rr (dialTime (now, nbmRs44PeriodMs (), nbmRs44DataMs (), s.station.pass (now)));
  double const uplink = double (nbm::crossband::map (m_nbmXband, rxDial));
  int const res = m_config.transceiver_resolution (), step = nbm::doppler::stepForResolution (res);
  bool const truncates = nbm::doppler::truncatesForResolution (res), none = m_config.is_dummy_rig (), sdr = nbmSdrMainRx (rxDial);
  auto const rx = nextDial (m_nbmSatDopRx, rxCorrection (double (rxDial), rr), gap, sdr ? 1 : step, truncates && !sdr,
                            none && !sdr ? kHandRxHz : 0.0);
  auto const tx = nextDial (m_nbmSatDopTx, txCorrection (uplink, rr), gap, step, truncates,
                            none || m_nbmXbandFree ? kHandTxHz : 0.0);
  if (rx == m_nbmSatDopRx && tx == m_nbmSatDopTx) return;
  LOG_INFO ("RS-44: Doppler RX " << rx << " Hz (prima " << m_nbmSatDopRx << "), TX " << tx << " Hz (prima " << m_nbmSatDopTx
            << "), elevazione " << qRound (s.look.elDeg) << ", velocita' radiale " << QString::number (rr, 'f', 3).toStdString () << " km/s");
  m_nbmSatDopRx = rx;
  m_nbmSatDopTx = tx;
}

// si entra in RS-44, o se ne esce, con questo dial: le correzioni partono insieme alla frequenza, non un comando dopo
void MainWindow::nbmRs44Aim (qint64 rxDial)
{
  bool const on = m_nbmXbandOn && nbm::crossband::engaged (m_nbmXband, rxDial)
    && nbm::satband::bandOfName (m_nbmXband.satName) == nbm::satband::Band::Rs44;
  if (on && nbmRs44State ().station.known ()) nbmRs44Dials (rxDial, nbm::clockfix::nowMs (), true);
  else m_nbmSatDopRx = m_nbmSatDopTx = 0;
}

// correzione Doppler del dial TX (in split libero la TX la regola l'operatore, col valore che legge)
qint64 MainWindow::nbmPairTxCorrection () const
{
  return m_nbmXbandFree ? 0 : m_nbmSatDopTx;
}

// l'SDR riceve dove arriva davvero il segnale: dial mostrato piu' Doppler
void MainWindow::nbmSdrDialSync ()
{
  double const rf = double (m_operatingFrequency.rx ()) + double (nbmRs44On () ? m_nbmSatDopRx : 0);
  if (rf <= 0 || rf == m_nbmSdrDial) return;
  m_nbmSdrDial = rf;
  if (auto * sdr = qobject_cast<nbm::SdrAudioInput *> (m_soundInput))
    QMetaObject::invokeMethod (sdr, "setDial", Qt::QueuedConnection, Q_ARG (double, rf));
}

// Quanto spostare l'audio ricevuto adesso e fra un secondo. La radio riceve dove ha confermato di essere, non dove le si e'
// appena chiesto
void MainWindow::nbmRs44Audio (qint64 rxDial, qint64 now, bool always)
{
  using namespace nbm::satdop;
  auto& s = *m_nbmRs44;
  double const have = nbmSdrMainRx (rxDial) ? double (m_nbmSatDopRx)
    : double (qint64 (m_operatingFrequency.correctedRx ()) - rxDial - m_nbmXbandRxCorr);
  if (!always && have == s.rampDial) return;
  s.rampDial = have;
  double const f = double (rxDial), want = rxCorrection (f, s.station.rr (now));
  if (!s.station.known () || s.look.elDeg < -2.0 || std::abs (have - want) > kFarHz) audioRamp ().set ({});
  else audioRamp ().set (ramp (f + have, f + want, f + rxCorrection (f, s.station.rr (now + 1000)), now));
}

// dal giro da 100 ms della finestra (nbmSatTick)
void MainWindow::nbmRs44Tick ()
{
  if (!nbmRs44On ())
    {
      if (!m_nbmRs44 || !m_nbmRs44->on) return;
      m_nbmRs44->on = false;
      m_nbmSatDopRx = m_nbmSatDopTx = 0;
      nbm::satdop::audioRamp ().set ({});
      nbmClearAlert (QStringLiteral ("rs44sky"));
      LOG_INFO ("RS-44: fuori dalla banda, Doppler spento");
      return;
    }
  auto& s = nbmRs44State ();
  auto const rx = qint64 (m_operatingFrequency.rx ());
  qint64 const now = nbm::clockfix::nowMs ();
  bool const second = !s.on || now - s.secondMs >= 1000 || now < s.secondMs;
  if (second)
    {
      s.elements->want (now);
      nbmRs44Orbit ();
      s.secondMs = now;
      s.look = s.station.look (now);
      auto const sky = nbm::satdop::sky (s.look.ok, s.look.elDeg);
      if (sky != s.sky || !s.on)
        LOG_INFO ("RS-44: " << (sky == Sky::Unknown ? "posizione sconosciuta" : sky == Sky::Below ? "sotto l'orizzonte" : "sopra l'orizzonte"));
      s.sky = sky;
      s.on = true;
      nbmRs44SkyCheck ();
    }
  if (!(m_transmitting || m_tune || g_iptt))
    {
      qint64 const per = nbmRs44PeriodMs ();
      bool const gap = nbm::satdop::inGap (now % per, per, nbmRs44DataMs ());
      if (!s.station.known ()) m_nbmSatDopRx = m_nbmSatDopTx = 0;
      else if (second || (gap && s.gapPeriod != now / per))
        {
          if (gap) s.gapPeriod = now / per;
          nbmRs44Dials (rx, now, gap);
        }
    }
  nbmRs44Audio (rx, now, second);
  nbmSdrDialSync ();
}

// ---------------------------------------------------------------- orizzonte e limiti della trasmissione

// la prossima TX partirebbe da sola: CQ, Multi Answer, Caccia
bool MainWindow::nbmRs44AutomaticTx () const
{
  return m_nbmMaOn || m_nbmHuntOn || 6 == m_ntx || (7 == m_ntx && m_gen_message_is_cq);
}

QString MainWindow::nbmRs44NextPass () const
{
  if (!m_nbmRs44) return {};
  auto const p = m_nbmRs44->station.pass (nbm::clockfix::nowMs ());
  return p.ok ? tr ("Next pass %1-%2 UTC, up to %3°.").arg (hhmm (p.aosMs), hhmm (p.losMs), whole (p.maxElDeg))
    : tr ("No pass in the next two days.");
}

// satellite tramontato: si spegne quello che trasmette da solo, a periodo finito. Alla prossima levata non riparte: lo riaccende
// l'operatore
void MainWindow::nbmRs44SkyCheck ()
{
  auto& s = *m_nbmRs44;
  if (nbm::satdop::automaticTxAllowed (s.sky))
    {
      nbmClearAlert (QStringLiteral ("rs44sky"));
      return;
    }
  if (m_transmitting || m_tune || g_iptt) return;
  bool const functions = m_nbmMaOn || m_nbmHuntOn;
  if (!functions && !(m_auto && nbmRs44AutomaticTx ())) return;
  LOG_WARN ("RS-44 sotto l'orizzonte: TX automatica fermata (" << (m_nbmMaOn ? "Multi Answer " : "") << (m_nbmHuntOn ? "Caccia " : "")
            << (functions ? "" : "CQ") << ")");
  if (functions) nbmMaHuntStop (tr ("RS-44 below the horizon"));
  else
    {
      auto_tx_mode (false);
      m_nbmHuntTxBlocked = m_nbmMaHalt = true;
    }
  nbmShowAlert (QStringLiteral ("rs44sky"), nbm::alerts::Rank::Info, nbm::alerts::Kind::State, tr ("RS-44 below the horizon"),
                tr ("Nobody would receive you: CQ, Multi Answer and Hunt are stopped. Turn them on again when the satellite rises. %1")
                .arg (nbmRs44NextPass ()), nbm::alerts::kFrontMs);
}

// Hz di audio in piu', in funzione del tempo (secondi dall'inizio dell'onda), perche' al satellite la mia frequenza resti ferma.
// Vuota fuori da RS-44, senza dati, sotto l'orizzonte e in Tune
std::function<double (double)> MainWindow::nbmRs44TxShift () const
{
  if (!m_nbmRs44 || !nbmRs44On () || m_tune || m_nbmRs44->sky != Sky::Above || (m_mode != "FT8" && m_mode != "FT4")) return {};
  qint64 const now = nbm::clockfix::nowMs (), per = nbmRs44PeriodMs ();
  qint64 const start = now - now % per + (m_mode == "FT4" ? 300 : 500);   // dove comincia l'onda (Modulator)
  double const uplink = double (nbm::crossband::map (m_nbmXband, qint64 (m_operatingFrequency.rx ())));
  double const dial = uplink + double (m_nbmSatDopTx);
  bool const lsb = m_nbmXband.kind == nbm::crossband::Kind::Inverting;
  auto const rs44 = m_nbmRs44;
  return [=] (double seconds) {
      double const rr = rs44->station.rr (start + qint64 (seconds * 1000.0));
      return nbm::satdop::txAudioShift (lsb, dial, uplink + nbm::satdop::txCorrection (uplink, rr));
    };
}

// L'onda di gen_ft8wave_ e gen_ft4wave_ corretta per il Doppler che cambia durante il messaggio. complexWave: la stessa chiamata
// con icmplx = 1. Falso = niente da correggere, si fa l'onda di sempre
bool MainWindow::nbmRs44TxWave (float * wave, int samples, std::function<void (float * complexOut, float * realOut)> const& complexWave) const
{
  auto const shift = nbmRs44TxShift ();
  if (!shift) return false;
  std::vector<std::complex<float>> c (size_t (samples) + 16);
  complexWave (reinterpret_cast<float *> (c.data ()), wave);
  nbm::satdop::shiftWave (c.data (), wave, samples, 48000.0, shift);
  LOG_INFO ("RS-44: onda corretta di " << QString::number (shift (0.0), 'f', 1).toStdString () << " Hz all'inizio e "
            << QString::number (shift (samples / 48000.0), 'f', 1).toStdString () << " Hz alla fine, dial TX con Doppler di "
            << m_nbmSatDopTx << " Hz");
  return true;
}

// Prima di ogni TX, dopo il controllo della coppia (nbmCrossbandTxOk)
bool MainWindow::nbmRs44TxOk ()
{
  if (!nbmRs44On ()) return true;
  auto& s = nbmRs44State ();
  auto const now = nbm::clockfix::nowMs ();
  bool const quiet = now - s.warnedMs < 30000 && now >= s.warnedMs;
  if (s.sky == Sky::Below)
    {
      if (!m_tune && nbmRs44AutomaticTx ())
        {
          nbmRs44SkyCheck ();
          return false;
        }
      if (!quiet)
        {
          s.warnedMs = now;
          nbmShowError (tr ("RS-44 below the horizon"),
                        tr ("You are transmitting, but nobody will receive you through the satellite. %1").arg (nbmRs44NextPass ()));
        }
    }
  // tutto il segnale dentro la salita, com'e' al satellite e com'e' in aria con la correzione dall'inizio alla fine del messaggio
  auto p = m_nbmXband;
  p.txLow = kUplinkLow;
  p.txHigh = kUplinkHigh;
  bool const ft4 = m_mode == "FT4", ft8 = m_mode == "FT8";
  double const width = ft4 ? 84.0 : ft8 ? 50.0 : 100.0, duration = ft4 ? 5.1 : 12.7;
  double first = double (m_nbmSatDopTx), last = first, least = 0.0;
  if (auto const shift = nbmRs44TxShift ())
    {
      double const a = shift (0.0), b = shift (duration);
      double const side = p.kind == nbm::crossband::Kind::Inverting ? -1.0 : 1.0;
      first += side * a;
      last += side * b;
      least = qMin (a, b);
    }
  auto const room = nbm::satdop::audioRoom (p, qint64 (m_operatingFrequency.rx ()), width, first, last);
  double const xit = double (m_operatingFrequency.audioOffset ());
  double const low = qMax (room.low, 100.0 + xit - least);   // l'onda corretta non deve scendere sotto i 100 Hz di audio
  QVector<double> audio;
  if ((ft8 || ft4) && !m_tune && nbmMaSlotsEffective () > 1)
    for (auto const& m : m_nbmMaTxMsgs) audio << m.second + xit;
  if (audio.isEmpty ()) audio << double (ui->TxFreqSpinBox->value ());
  for (double const a : audio)
    if (a < low || a > room.high)
      {
        if (!quiet)
          {
            s.warnedMs = now;
            LOG_WARN ("RS-44: TX rifiutata, audio " << a << " Hz fuori da " << qRound (low) << "-" << qRound (room.high)
                      << " Hz con Doppler TX da " << qRound (first) << " a " << qRound (last) << " Hz");
            nbmShowError (tr ("RS-44: transmission refused"),
                          tr ("With the Doppler correction your signal would leave the uplink of the satellite (145.935-145.995 MHz). "
                              "Use a TX audio frequency between %1 and %2 Hz, or move the RX dial.")
                          .arg (whole (std::ceil (qMax (low, 200.0) / 10.0) * 10.0), whole (qMin (room.high, 4000.0))));
          }
        requestTxStop (TxEvidence::TxStopReason::Error);
        return false;
      }
  return true;
}

// ---------------------------------------------------------------- riga in tutte le viste

QString MainWindow::nbmRs44DataAge () const
{
  if (!m_nbmRs44 || !m_nbmRs44->elements->valid ()) return tr ("no orbital data");
  int const days = qMax (0, int (nbm::satdop::ageDays (m_nbmRs44->epochMs, nbm::clockfix::nowMs ())));
  return days == 0 ? tr ("orbital data of today") : days == 1 ? tr ("orbital data 1 day old") : tr ("orbital data %1 days old").arg (days);
}

// dalla scritta piu' lunga alla piu' corta (NbmSatStrip.hpp sceglie quella che entra)
QStringList MainWindow::nbmRs44StripTexts (bool * warn, QString * tip)
{
  auto& s = nbmRs44State ();
  auto const now = nbm::clockfix::nowMs ();
  auto const rx = qint64 (m_operatingFrequency.rx ());
  double const age = s.elements->valid () ? nbm::satdop::ageDays (s.epochMs, now) : 0.0;
  auto const click = tr ("Click for the passes and the orbital data");
  *warn = s.sky != Sky::Above || age > kOldDays || !nbmCrossbandRefusal (1000).isEmpty ();
  if (s.sky == Sky::Unknown)
    {
      QString const none = tr ("RS-44 · no Doppler");
      QString const why = !s.gridOk ? tr ("write your locator in Settings › General")
        : s.elements->busy () ? tr ("asking for the orbital data…") : tr ("orbital data missing, click here");
      *tip = none + QStringLiteral (": ") + why + QLatin1Char ('\n') + click;
      return {none + QStringLiteral (": ") + why, none};
    }
  auto const pass = s.station.pass (now);
  QString const dot = QStringLiteral (" · ");
  QString const old = age >= 3.0 ? QString {dot + nbmRs44DataAge ()} : QString {};
  auto const el = whole (s.look.elDeg), az = whole (s.look.azDeg);
  QStringList tips {tr ("RS-44: elevation %1°, azimuth %2°, distance %3 km").arg (el, az, whole (s.look.rangeKm)),
                    tr ("Doppler applied: RX %1 Hz, TX %2 Hz").arg (m_nbmSatDopRx).arg (m_nbmSatDopTx),
                    s.sky == Sky::Above && pass.ok
                      ? tr ("This pass ends at %1 UTC, up to %2° at %3").arg (hhmm (pass.losMs), whole (pass.maxElDeg), hhmm (pass.maxMs))
                      : nbmRs44NextPass (),
                    nbmRs44DataAge () + (s.elements->source ().isEmpty () ? QString {} : QStringLiteral (" (%1)").arg (s.elements->source ()))};
  if (s.grid.size () < 6) tips << tr ("Your locator has only 4 characters: with 6 the Doppler is more accurate");
  if (nbmFullDuplex ()) tips << tr ("Full duplex: reception and decoding go on while transmitting");
  tips << click;
  *tip = tips.join (QLatin1Char ('\n'));
  if (s.sky == Sky::Below)
    {
      if (!pass.ok) return {tr ("RS-44 below the horizon, no pass in the next two days"), tr ("RS-44 below the horizon")};
      auto const from = hhmm (pass.aosMs), to = hhmm (pass.losMs), top = whole (pass.maxElDeg);
      return {tr ("RS-44 below the horizon · next pass %1-%2 UTC, up to %3°, from azimuth %4°").arg (from, to, top, whole (pass.aosAzDeg)) + old,
              tr ("RS-44 below the horizon · next pass %1-%2 UTC, up to %3°").arg (from, to, top),
              tr ("RS-44 below the horizon · %1-%2 UTC, %3°").arg (from, to, top),
              tr ("RS-44 at %1 UTC, %2°").arg (from, top)};
    }
  QString const sky = QStringLiteral ("RS-44 · el %1° az %2°").arg (el, az);
  QString const until = tr ("until %1 UTC").arg (hhmm (pass.losMs)), top = tr ("up to %1°").arg (whole (pass.maxElDeg));
  QString const doppler = QStringLiteral ("Doppler RX %1 TX %2 kHz").arg (kHz (double (m_nbmSatDopRx)), kHz (double (m_nbmSatDopTx)));
  QString const shortDoppler = QStringLiteral ("RX %1 TX %2").arg (kHz (double (m_nbmSatDopRx)), kHz (double (m_nbmSatDopTx)));
  QStringList v;
  bool const none = m_config.is_dummy_rig ();
  if (none || m_nbmXbandFree)   // i dial li gira l'operatore: si leggono per primi
    {
      auto const txDial = nbm::crossband::txDial (m_nbmXband, rx, qint64 (m_operatingFrequency.audioOffset ())) + m_nbmSatDopTx;
      QString dials = tr ("set TX %1").arg (mhz (double (txDial)));
      if (none && !nbmSdrMainRx (rx)) dials = tr ("set RX %1").arg (mhz (double (rx + m_nbmXbandRxCorr + m_nbmSatDopRx))) + dot + dials;
      v << sky + dot + dials + dot + until + dot + top + old << sky + dot + dials + dot + until << QStringLiteral ("RS-44 · ") + dials;
    }
  else
    {
      auto const up = nbm::crossband::uplink (m_nbmXband, rx, ui->TxFreqSpinBox->value ());
      QString const duplex = nbmFullDuplex () ? QString {dot + tr ("full duplex")} : QString {};
      v << sky + dot + doppler + dot + until + dot + top + dot + QStringLiteral ("TX ") + mhz (double (up)) + duplex + old
        << sky + dot + doppler + dot + until + dot + top + old << sky + dot + doppler + dot + until;
    }
  v << sky + dot + shortDoppler + dot + hhmm (pass.losMs) << sky + dot + shortDoppler << sky << QStringLiteral ("RS-44 %1°").arg (el);
  return v;
}

// ---------------------------------------------------------------- finestra del satellite

void MainWindow::nbmRs44Setup ()
{
  if (m_nbmSatStrip) m_nbmSatStrip->onClick = [this] {if (nbmRs44On ()) nbmRs44OpenDialog ();};
}

// Passaggi, dati orbitali, chi riceve, spegnimento. Si apre dalla riga del satellite e da Strumenti; non blocca niente
void MainWindow::nbmRs44OpenDialog ()
{
  auto& s = nbmRs44State ();
  if (s.dialog)
    {
      s.dialog->raise ();
      s.dialog->activateWindow ();
      return;
    }
  auto * d = new QDialog {this};
  s.dialog = d;
  d->setObjectName (QStringLiteral ("nbmRs44Dialog"));
  d->setAttribute (Qt::WA_DeleteOnClose);
  d->setWindowTitle (tr ("RS-44 satellite"));
  auto * v = new QVBoxLayout {d};
  auto * state = new QLabel;
  state->setWordWrap (true);
  v->addWidget (state);
  constexpr int rows = 6;
  auto * table = new QTableWidget {rows, 4};
  table->setHorizontalHeaderLabels ({tr ("Start (UTC)"), tr ("End"), tr ("Max elevation"), tr ("Azimuth")});
  table->verticalHeader ()->hide ();
  table->horizontalHeader ()->setSectionResizeMode (QHeaderView::Stretch);
  table->horizontalHeader ()->setSectionResizeMode (2, QHeaderView::ResizeToContents);   // «Elevazione massima» era tagliata
  table->setEditTriggers (QAbstractItemView::NoEditTriggers);
  table->setSelectionMode (QAbstractItemView::NoSelection);
  table->setFocusPolicy (Qt::NoFocus);
  for (int r = 0; r < rows; ++r)
    for (int c = 0; c < 4; ++c)
      {
        auto * item = new QTableWidgetItem;
        item->setTextAlignment (Qt::AlignCenter);
        table->setItem (r, c, item);
      }
  v->addWidget (table, 1);
  auto * data = new QLabel;
  data->setWordWrap (true);
  v->addWidget (data);
  auto * update = new QPushButton {tr ("Update now")};
  auto * paste = new QPushButton {tr ("Paste…")};
  auto * row = new QHBoxLayout;
  row->addWidget (update);
  row->addWidget (paste);
  row->addStretch (1);
  v->addLayout (row);
  auto * form = new QFormLayout;
  auto * who = new QComboBox;
  who->addItem (tr ("The SDR if it covers 435 MHz, otherwise the radio"), QString {});
  who->addItem (tr ("The SDR, with the 70 cm antenna straight on it (no converter)"), QStringLiteral ("direct"));
  who->addItem (tr ("The radio"), QStringLiteral ("radio"));
  who->setCurrentIndex (qMax (0, who->findData (m_settings->value ("NBM/Rs44/Sdr").toString ())));
  who->setSizeAdjustPolicy (QComboBox::AdjustToMinimumContentsLengthWithIcon);
  who->setMinimumContentsLength (28);
  form->addRow (tr ("RS-44 is received by"), who);
  v->addLayout (form);
  auto * box = new QDialogButtonBox {QDialogButtonBox::Close};
  auto * off = box->addButton (tr ("Leave RS-44"), QDialogButtonBox::ActionRole);
  off->setToolTip (tr ("435.610-435.670 MHz goes back to being an ordinary 70 cm frequency. The RS-44 band button turns it on again"));
  v->addWidget (box);
  connect (box, &QDialogButtonBox::rejected, d, &QDialog::close);

  struct Shown {qint64 ms {0}, epoch {-2};};   // passaggi gia' scritti nella tabella
  auto const shown = std::make_shared<Shown> ();
  auto const refresh = [=] {
      auto& st = nbmRs44State ();
      auto const now = nbm::clockfix::nowMs ();
      nbmRs44Orbit ();
      auto const look = st.station.look (now);
      QStringList lines;
      if (!look.ok) lines << (st.gridOk ? tr ("Without orbital data there is no Doppler correction and no pass list.")
                                        : tr ("Write your locator in Settings › General: without it there is no Doppler correction."));
      else
        {
          lines << (look.elDeg >= 0 ? tr ("Above the horizon: elevation %1°, azimuth %2°, distance %3 km")
                                    : tr ("Below the horizon: elevation %1°, azimuth %2°, distance %3 km"))
            .arg (whole (look.elDeg), whole (look.azDeg), whole (look.rangeKm));
          if (nbmRs44On ()) lines << tr ("Doppler applied: RX %1 Hz, TX %2 Hz").arg (m_nbmSatDopRx).arg (m_nbmSatDopTx);
          if (st.grid.size () < 6) lines << tr ("Your locator has only 4 characters: with 6 the Doppler is more accurate");
        }
      if (nbmRs44On () && !m_config.is_dummy_rig () && !nbmSdrHears () && !m_config.rig_sets_tx_mode ())
        lines << tr ("The CAT of this radio cannot set the mode of the transmit VFO: put it in LSB by hand and choose Settings › Radio › Mode “None”");
      state->setText (lines.join (QLatin1Char ('\n')));
      if (st.epochMs != shown->epoch || now - shown->ms > 60000 || now < shown->ms)
        {
          shown->ms = now;
          shown->epoch = st.epochMs;
          auto const list = st.station.passes (now, rows);
          for (int r = 0; r < rows; ++r)
            {
              QStringList cells {QString {}, QString {}, QString {}, QString {}};
              if (r < list.size ())
                {
                  auto const& p = list[r];
                  cells = QStringList {QDateTime::fromMSecsSinceEpoch (p.aosMs, Qt::UTC).toString (QStringLiteral ("dd/MM hh:mm")), hhmm (p.losMs),
                                       whole (p.maxElDeg) + QStringLiteral ("°"),
                                       QStringLiteral ("%1° → %2° → %3°").arg (whole (p.aosAzDeg), whole (p.maxAzDeg), whole (p.losAzDeg))};
                }
              for (int c = 0; c < 4; ++c) table->item (r, c)->setText (cells[c]);
            }
        }
      QString text = nbmRs44DataAge ();
      text = text.left (1).toUpper () + text.mid (1);
      if (st.elements->valid ())
        text += QStringLiteral (" (%1)").arg (st.elements->source ().isEmpty () ? tr ("pasted by hand") : st.elements->source ());
      if (st.elements->busy ()) text += QStringLiteral (". ") + tr ("asking for the orbital data…");
      else if (!st.elements->lastError ().isEmpty ()) text += QStringLiteral (". ") + tr ("The last update did not succeed");
      data->setText (text + QStringLiteral ("\n")
                     + tr ("They come from CelesTrak (or AMSAT), at most once a day and only with RS-44 chosen. Without the Internet the last ones are used."));
      update->setEnabled (st.elements->mayAsk (now));
      off->setEnabled (nbmRs44Enabled ());
    };
  auto * timer = new QTimer {d};
  connect (timer, &QTimer::timeout, d, refresh);
  timer->start (1000);
  connect (s.elements, &nbm::SatElements::changed, d, refresh);
  connect (update, &QPushButton::clicked, d, [this, update] {
      update->setEnabled (false);
      nbmRs44State ().elements->want (nbm::clockfix::nowMs (), true);
    });
  connect (paste, &QPushButton::clicked, d, [this, d] {
      bool ok {false};
      auto const text = QInputDialog::getMultiLineText (d, tr ("Paste the orbital data"),
                                                        tr ("The two lines of RS-44 (satellite 44909), with or without the name above:"), {}, &ok);
      if (!ok || text.trimmed ().isEmpty ()) return;
      QString why;
      if (nbmRs44State ().elements->paste (text, &why)) return;
      LOG_WARN ("RS-44: dati incollati non validi: " << why.toStdString ());
      nbmShowError (tr ("Orbital data not accepted"), tr ("The text pasted does not hold the two lines of RS-44 (satellite 44909)."));
    });
  connect (who, qOverload<int> (&QComboBox::activated), d, [this, who] (int) {
      m_settings->setValue ("NBM/Rs44/Sdr", who->currentData ().toString ());
      m_nbmSatDialSeen = -1;   // chi riceve si guarda di nuovo al prossimo giro
      LOG_INFO ("RS-44: ricezione da \"" << who->currentData ().toString ().toStdString () << "\" (vuoto = automatica)");
    });
  connect (off, &QPushButton::clicked, d, [this, d] {
      if (m_transmitting || m_tune || g_iptt) return;
      m_settings->setValue ("NBM/Rs44/Enabled", false);
      LOG_INFO ("RS-44: spenta dalla sua finestra");
      nbmCrossbandReload (false, false);
      d->close ();
    });
  refresh ();
  d->resize (520, 420);
  d->show ();
}
