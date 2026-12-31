// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 829, IK0NHT: «l'ascolto banda larga in ft8 hf-50 non deve poter confondere eventuale ascolto con
// transverter o ascolto utile a qmap o map65»): i canali della linguetta aperta entrano nella configurazione dell'SDR solo se il
// ricevitore, che e' uno, puo' servire anche loro. Se no non si riceve e la finestra dice chi lo usa: niente si sposta di
// nascosto. Le regole stanno in NbmWideUse.hpp.
#include "mainwindow.h"
#include <QDir>
#include "ui_mainwindow.h"
#include "Configuration.hpp"
#include "Logger.hpp"
#include "Audio/NbmIc7610Auto.hpp"
#include "Audio/NbmIqSources.hpp"
#include "Audio/NbmSdrInput.hpp"
#include "NbmIqReceivers.hpp"
#include "NbmWideTabs.hpp"
#include "NbmWideUse.hpp"
#include "NbmWideWatch.hpp"

void MainWindow::nbmWideMigrate ()
{
  // con l'LNB del QO-100 i canali oltre i 60 MHz si ascoltavano a 9750 MHz anche se nella sorgente SDR c'era scritto 0
  bool vhf = false;
  for (auto const& v : m_settings->value ("NBM/Wide/DialsMHz").toList ()) vhf |= v.toDouble () * 1e6 > nbm::wide::HfTopHz;
  if (nbm::wide::migrate (*m_settings, vhf ? nbmSdrLoHz (0) : nbmWideSourceLo (0), nbm::WideWatch::defaultDialsMHz ()))
    LOG_INFO ("Ascolto a banda larga: elenco unico diviso fra HF e VHF (voce 829)");
}

// L'oscillatore davanti al ricevitore di «Sorgente SDR in ricezione». Con niente di scritto l'LNB del QO-100 conta solo se l'SDR
// riceve: chi il QO-100 lo sente dalla radio puo' avere l'SDR sull'antenna HF
double MainWindow::nbmWideSourceLo (qint64 rxDial) const
{
  return m_settings->value ("NBM/Sdr/Enabled", false).toBool () ? nbmSdrLoHz (rxDial)
    : m_settings->value ("NBM/Sdr/LoOffsetHz", 0.0).toDouble ();
}

void MainWindow::nbmWideConnect ()
{
  connect (m_nbmWide.data (), &nbm::WideWatch::openMap65, this, [this] {nbmShowMap65Window ();});
  connect (m_nbmWide.data (), &nbm::WideWatch::dialsChanged, this, [this] (QList<double> d, QString mode) {
      LOG_INFO ("Ascolto a banda larga: " << d.size () << " frequenze in " << mode);
      nbmWideStart ();
    });
}

void MainWindow::nbmWideStart ()
{
  nbmClearAlert (QStringLiteral ("sdr"), true);   // voce 594: l'operatore riprova, un errore che c'e' ancora si rivede
  m_nbmWideApply = m_nbmWideRetry = true;
  nbmWideTick ();
}

int MainWindow::nbmWideCentre () const
{
  // il nome della DLL ExtIO, o quello che la DLL ha detto di se' da aperta. Si ricorda anche a DLL chiusa: se no la linguetta la
  // chiudeva, il motivo spariva, e la riapriva ogni pochi secondi
  bool const said = m_nbmSdrBackend == QLatin1String ("extio") && !m_nbmWideRadioDll.isEmpty () && m_nbmWideRadioDll == m_nbmSdrDevice;
  return nbm::wide::centreBy (m_nbmSdrBackend, said ? QStringLiteral ("7610") : m_nbmSdrDevice, m_nbmWideNow.map65, m_nbmWideNow.reception);
}

void MainWindow::nbmWideSdrConfig (QVariantMap& c)
{
  using namespace nbm::wide;
  if (!m_nbmWide) return;
  if (!nbmIqOutMayChange ())
    {
      // configurazione rifatta da altri durante la TX: per la banda larga il ricevitore resta com'e', il resto a fine TX
      for (auto i = m_nbmWideSent.cbegin (); i != m_nbmWideSent.cend (); ++i) c[i.key ()] = i.value ();
      m_nbmWideApply = true;
      return;
    }
  m_nbmWideSent.clear ();
  if (!m_nbmWide->isVisible ()) return;
  Situation s;
  s.use = m_nbmWide->use ();
  s.tabLoHz = m_nbmWide->loHz ();
  s.sourceLoHz = nbmWideSourceLo (qint64 (m_operatingFrequency.rx ()));
  s.reception = (c["enabled"].toBool () && !m_tci_audio) || c["ch2Enabled"].toBool ();
  if (s.reception) s.sourceLoHz = c["loOffsetHz"].toDouble ();   // quello che usa davvero, anche con l'LNB del QO-100
  s.map65 = c["iqOut"].toBool () && c["iqOutCenterHz"].toDouble () > 0;
  // con la voce 833 «IC-7610 diretto» col file della DLL ExtIO diventa automatico, e c lo dice gia'
  auto const backend = nbm::ic7610::effectiveBackend (m_settings->value ("NBM/Sdr/Backend", "file").toString (),
                                                      m_settings->value ("NBM/Sdr/Device").toString ());
  auto const device = nbm::iqreceivers::deviceFor (backend, m_settings->value ("NBM/Sdr/Device").toString (), c["rate"].toInt ());
  // i percorsi delle DLL si scrivono anche a mano: C:/x.dll e c:/X.DLL sono la stessa
  auto const plain = [] (QString const& d) {return QDir::cleanPath (QDir::fromNativeSeparators (d.trimmed ())).toLower ();};
  s.map65SameReceiver = c["backend"].toString () == backend
    && plain (nbm::iqreceivers::deviceFor (backend, c["device"].toString (), c["rate"].toInt ())) == plain (device);
  // unione con la voce 821: con l'SDR fermo sulla IF della radio il ricevitore e' tutto di MAP65 e QMAP (onlyTheIf toglie i canali).
  // Senza dirlo qui la finestra si mostrava in ascolto e non riceveva niente
  if (nbm::SdrAudioInput::iqOutOnTheIf (c)) s.map65SameReceiver = false;
  s.map65LoHz = c.value ("iqOutLoHz", c["loOffsetHz"]).toDouble ();
  m_nbmWideNow = s;
  m_nbmWideNow.dialCentred = m_nbmSdrBackend.startsWith (QLatin1String ("ic7610"));   // anche l'automatica (voce 833)
  m_nbmWideNow.radioCentred = nbmWideCentre () == CentreByIc7610;
  m_nbmWideNow.radioHz = nbmRigDialTrue () ? double (m_operatingFrequency.rx ()) : 0.0;
  if (!s.map65) m_nbmWideIqSending = false;
  m_nbmWideMap65Name = nbm::iqsources::label (c["backend"].toString ());
  m_nbmWideMap65Hz = c["iqOutCenterHz"].toDouble ();
  m_nbmWide->tabs ()->setMap65Status (s.map65, m_nbmWideIqSending, m_nbmWideMap65Name, m_nbmWideMap65Hz);

  auto const why = clash (m_nbmWideNow);
  if (why != m_nbmWideClash)
    LOG_INFO ("Ascolto a banda larga, linguetta " << useKey (s.use) << ": "
              << (why == Clash::None ? QStringLiteral ("il ricevitore e' libero") : clashText (why, m_nbmWideNow)));
  m_nbmWideClash = why;
  m_nbmWide->setClash (clashText (why, m_nbmWideNow));
  if (why != Clash::None || !listens (s.use)) return;
  QVariantList dials;
  for (double hz : m_nbmWide->dialsHz ()) dials << hz;
  m_nbmWideSent = {{"wideDials", dials}, {"wideLoHz", listenLo (m_nbmWideNow)}, {"wideGen", m_nbmWide->generation ()}};
  for (auto i = m_nbmWideSent.cbegin (); i != m_nbmWideSent.cend (); ++i) c[i.key ()] = i.value ();
}

// Dal giro di mezzo secondo. Con la IC-7610 decide la frequenza della radio, che cambia senza passare dalle impostazioni. Il
// ricevitore non si apre e non si chiude durante la TX (voce 634): quello che si e' chiesto intanto si fa appena finisce
void MainWindow::nbmWideTick ()
{
  if (!m_nbmWide || m_closing) return;
  m_nbmWide->tabs ()->setWaiting (m_nbmWideApply && !nbmIqOutMayChange ());   // voce 883
  if (!nbmIqOutMayChange ()) return;
  if (m_nbmSdrBackend == QLatin1String ("extio") && nbm::extioCenterIsRadio (m_nbmSdrStat.label)) m_nbmWideRadioDll = m_nbmSdrDevice;
  if (m_nbmWide->isVisible ())
    {
      m_nbmWide->tabs ()->setMap65Status (m_nbmWideNow.map65, m_nbmWideIqSending, m_nbmWideMap65Name, m_nbmWideMap65Hz);
      auto now = m_nbmWideNow;
      now.radioCentred = nbmWideCentre () == nbm::wide::CentreByIc7610;   // il nome della DLL si sa dopo che si e' aperta
      now.radioHz = nbmRigDialTrue () ? double (m_operatingFrequency.rx ()) : 0.0;
      if (nbm::wide::clash (now) != m_nbmWideClash) m_nbmWideApply = true;
    }
  if (!m_nbmWideApply) return;
  m_nbmWideApply = false;
  // senza riavviare la scheda audio: il periodo che si riceve dalla radio resta intero
  // Se la ricezione e' dall'SDR e l'SDR e' chiuso (non si era aperto) non c'e' niente da rovinare: Applica lo riprova
  bool const again = m_nbmWideRetry && m_nbmWideNow.reception && m_settings->value ("NBM/Sdr/Enabled", false).toBool ()
    && m_nbmSdrStat.label.isEmpty ();
  m_nbmWideRetry = false;
  nbmApplySdrConfig (again);
}
