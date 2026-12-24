// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (24/12, voce 748, IC8TEM: «Avvisa, cambio con un clic»): un DX che interessa sentito in FT4 mentre si e' in
// FT8. C'era gia' la scheda «Segnalazioni DX» (voce 62), dove il doppio clic cambia frequenza e modo, ma: si vedeva solo con
// quella finestra davanti, voleva un SDR, e a meta' QSO il doppio clic lasciava il QSO. Qui si aggiunge solo questo: una riga
// sopra le decodifiche, in ogni vista (quella del satellite, voce 659), che prende i DX anche dal DX cluster; un clic e la
// radio va li' in FT4 per la stessa strada del doppio clic (nbmDxTune). La TX non parte mai da qui e «Abilita TX» non si
// accende. Le regole sono in NbmFt4Alert.hpp (test_nbm_ft4_alert); la prova nel programma e' nbmFt4Check, in fondo.
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QAction>
#include <QCoreApplication>
#include <QDateTime>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QTimer>

#include "Logger.hpp"
#include "NbmBandVisibility.hpp"
#include "NbmCheckReport.hpp"
#include "NbmCluster.hpp"
#include "Configuration.hpp"
#include "NbmFt4Alert.hpp"
#include "NbmSatStrip.hpp"
#include "NbmPota.hpp"
#include "NbmWideWatch.hpp"
#include "Radio.hpp"
#include "RigFrequencyChangePolicy.hpp"
#include "logbook/NbmLists.hpp"
#include "models/Bands.hpp"
#include "models/Modes.hpp"
#include "models/FrequencyList.hpp"

// DXCC del nominativo e se e' nuovo (mai lavorato), nuovo sulla banda o nuovo nel modo. Era dentro nbmWideWatch (voci 62 e
// T2): conta tutti i modi (match_exact col modo vuoto), mai «evidenzia per modo»
QString MainWindow::nbmDxCountry (QString const& call, double rfHz, QString const& mode, QString * band, bool * newDxcc,
                                  bool * newBand, bool * newMode) const
{
  if (band) *band = m_config.bands ()->find (Frequency (qRound64 (rfHz)));
  if (call.isEmpty () || call.startsWith ('<')) return QString {};
  auto const looked = m_logBook.countries ()->lookup (call);
  auto const view = m_config.include_WAE_entities () ? AD1CCty::EntityView::WAE : AD1CCty::EntityView::DXCC;
  auto const name = looked.identity (view).name;
  bool callB4 = false, countryB4 = false, gridB4 = false, contB4 = false, cqB4 = false, ituB4 = false;
  m_logBook.match_exact (call, QString {}, QString {}, looked, callB4, countryB4, gridB4, contB4, cqB4, ituB4, QString {});
  bool const anyBand = countryB4;
  bool onBand = anyBand, onBandMode = anyBand;
  if (anyBand && band && !band->isEmpty ())
    {
      m_logBook.match_exact (call, QString {}, QString {}, looked, callB4, countryB4, gridB4, contB4, cqB4, ituB4, *band);
      onBand = onBandMode = countryB4;
      if (onBand)
        {
          m_logBook.match_exact (call, mode, QString {}, looked, callB4, countryB4, gridB4, contB4, cqB4, ituB4, *band);
          onBandMode = countryB4;
        }
    }
  int const f = nbm::dx::workedFlags (!name.isEmpty (), anyBand, onBand, onBandMode,
                                      mode == QLatin1String ("FT8") || mode == QLatin1String ("FT4"));
  if (newDxcc) *newDxcc = f == nbm::dx::NewDxcc;
  if (newBand) *newBand = f == nbm::dx::NewBand;
  if (newMode) *newMode = f == nbm::dx::NewMode;
  return name;
}

// voce 392: come classifyDecode (nome DXCC e anche WAE), cosi' colore e avviso coincidono
bool MainWindow::nbmDxWanted (QString const& call, QString const& grid) const
{
  auto const& list = nbm::wantedList ();
  if (list.entries.isEmpty () || !m_logBook.countries ()) return false;
  auto const e = m_logBook.countries ()->lookup (call);
  return list.matches (call, e.dxcc.name, grid) || (e.wae.name != e.dxcc.name && list.matches (call, e.wae.name, grid));
}

// voce 62 / T3: «spedizione o stazione rara», finche' non e' a log su quella banda e in quel modo
bool MainWindow::nbmDxExpedition (QString const& call, QString const& grid, QString const& band, QString const& mode) const
{
  auto const& list = nbm::dxpeditionList ();
  if (list.entries.isEmpty () || !m_logBook.countries ()) return false;
  auto const e = m_logBook.countries ()->lookup (call);
  if (!list.matches (call, e.dxcc.name, grid) && !(e.wae.name != e.dxcc.name && list.matches (call, e.wae.name, grid))) return false;
  bool callB4 = false, countryB4 = false, gridB4 = false, contB4 = false, cqB4 = false, ituB4 = false;
  m_logBook.match_exact (call, mode, QString {}, e, callB4, countryB4, gridB4, contB4, cqB4, ituB4, band);
  return !callB4;
}

// La radio su un DX, col suo modo: doppio clic dell'ascolto a banda larga e clic sulla riga FT4
void MainWindow::nbmDxTune (QString const& source, double rf, int audio, QString const& call, QString const& mode,
                            QString const& grid)
{
  LOG_INFO (source.toStdString () << ": QSY " << qint64 (rf) << " Hz, " << call << " " << mode);
  // IC8TEM-Claude (16/12, voce 62 / T3): un DX sentito in FT4 mentre la radio e' in FT8 (o il contrario): si cambia
  // anche il modo, con la frequenza del DX (stessa via del band hopping, RetunePolicy::Explicit: niente salto alla
  // frequenza di lavoro del modo). Revisione avversaria:
  //  - setupFT4/setupFT8 rimettono RX e TX a RxFreq_old/TxFreq_old 50 ms dopo il cambio: nota audio e DX call si
  //    scrivono dopo (150 ms), altrimenti il DX restava a 1500 Hz;
  //  - setupFT4 spegne Hound nella configurazione: in Fox/Hound niente cambio di modo;
  //  - con TX in corso o Abilita TX acceso la radio non si muove affatto (prima andava sul segmento FT4 restando in
  //    FT8 con la TX armata) e lo si dice.
  // FT2 e MSK144 non sono modi della finestra principale (o non da qui): solo la frequenza, e lo si dice
  bool const mainMode = mode == QLatin1String ("FT8") || mode == QLatin1String ("FT4");
  // IC8TEM-Claude (17/12, voce 459, IC8TEM: «Cambia e spegni TX»): con Abilita TX acceso si va sullo spot e
  // Abilita TX si spegne, con un messaggio in aria lo spot si prende a fine periodo (nbmSpotQsy, mainwindow.cpp);
  // prima nello stesso modo la radio si spostava con la TX armata e partiva il messaggio vecchio sulla banda nuova
  auto const what = call + QStringLiteral (" ") + QString::number (rf / 1e6, 'f', 4) + QStringLiteral (" MHz");
  if (mainMode && mode != m_mode)
    {
      if (m_specOp == SpecOp::FOX || m_specOp == SpecOp::HOUND)
        {
          LOG_INFO (source.toStdString () << ": niente QSY verso " << call << " in " << mode << " (Fox/Hound)");
          showStatusRefusal (tr ("%1 is in %2: the radio does not move in Fox/Hound mode").arg (call, mode));
          return;
        }
      nbmSpotQsy (source, what, [this, source, rf, audio, call, mode, grid] {
          if (m_specOp == SpecOp::FOX || m_specOp == SpecOp::HOUND) return;
          if (RigFrequencyChangePolicy::nominal_qsy_locked (rigFrequencyActivity ()))
            {
              LOG_INFO (source.toStdString () << ": cambio di modo per " << call << " rifiutato (TX o Tune)");
              return;
            }
          LOG_INFO (source.toStdString () << ": cambio di modo " << m_mode << " -> " << mode << " per " << call);
          requestModeChange ({mode, ModeEntry::RetunePolicy::Explicit, Frequency (qRound64 (rf)), false, true});
          QTimer::singleShot (150, this, [this, audio, call, mode, grid] {
              if (m_mode != mode) return;
              if (audio > 0) ui->RxFreqSpinBox->setValue (audio);
              if (call.isEmpty ()) return;
              ui->dxCallEntry->setText (call);
              // voce 765: locatore dello spot, e messaggi per questo DX (se no restavano quelli della stazione di prima)
              if (!grid.isEmpty ()) ui->dxGridEntry->setText (grid);
              genStdMsgs (m_rpt);
            });
        });
      activateWindow ();
      return;
    }
  nbmSpotQsy (source, what, [this, source, rf, audio, call, mode, mainMode] {
      if (!requestNominalFrequencyChange (Frequency (qRound64 (rf)), FrequencyRequestOrigin::User))
        {
          LOG_INFO (source.toStdString () << ": QSY verso " << call << " rifiutato, nota e nominativo non cambiati");
          return;
        }
      if (!mainMode && !mode.isEmpty () && mode != m_mode)
        showStatusMessage (tr ("%1 is in %2: only the frequency was set").arg (call, mode));
      if (audio > 0) ui->RxFreqSpinBox->setValue (audio);
      if (!call.isEmpty ()) ui->dxCallEntry->setText (call);
    });
  activateWindow ();
}

// ---------------------------------------------------------------- la riga «DX in FT4»

int MainWindow::nbmDxFlags (QString const& call, QString const& grid, double rfHz, QString const& mode, QString * band,
                            QString * country) const
{
  bool newDxcc = false, newBand = false, newMode = false;
  QString b;
  auto const name = nbmDxCountry (call, rfHz, mode, &b, &newDxcc, &newBand, &newMode);
  if (band) *band = b;
  if (country) *country = name;
  if (b.isEmpty ()) return 0;   // un Ricercato vale anche se il paese non si riconosce (cty.dat manca o nominativo strano)
  return (newDxcc ? nbm::dx::NewDxcc : 0) | (newBand ? nbm::dx::NewBand : 0) | (newMode ? nbm::dx::NewMode : 0)
    | (nbmDxWanted (call, grid) ? nbm::dx::Wanted : 0) | (nbmDxExpedition (call, grid, b, mode) ? nbm::dx::Dxpedition : 0);
}

void MainWindow::nbmFt4Setup ()
{
  m_nbmFt4 = std::make_shared<nbm::ft4alert::Watch> ();
  auto * on = new QAction {tr ("DX in FT4 while in FT8"), this};
  on->setObjectName (QStringLiteral ("nbmActFt4Alert"));
  on->setCheckable (true);
  on->setChecked (m_settings->value ("NBM/Ft4Alert", true).toBool ());
  connect (on, &QAction::toggled, this, [this] (bool v) {
      m_settings->setValue ("NBM/Ft4Alert", v);
      LOG_INFO ("Avviso DX in FT4: " << (v ? "acceso" : "spento") << " dall'operatore");
      m_nbmFt4->clear ();
      nbmFt4Refresh ();
    });
  m_nbmChatMenu->addAction (on);   // Accessori > Chat & Cluster
  // un giro al secondo, solo finche' c'e' qualcosa da mostrare: la riga sparisce subito se si cambia modo o scade
  auto * timer = new QTimer {this};
  timer->setObjectName (QStringLiteral ("nbmFt4Timer"));
  timer->setInterval (1000);
  connect (timer, &QTimer::timeout, this, &MainWindow::nbmFt4Refresh);
}

bool MainWindow::nbmFt4Place () const
{
  nbm::ft4alert::Place p;
  p.on = m_settings->value ("NBM/Ft4Alert", true).toBool ();
  p.mode = m_mode;
  p.foxHound = m_specOp == SpecOp::FOX || m_specOp == SpecOp::HOUND;
  p.listenOnly = m_config.rig_listen_only ();
  p.satellite = nbmSatBand () != nbm::satband::Band::None;
  return nbm::ft4alert::canShow (p);
}

// Ascolto a banda larga (SDR): ha gia' dial e nota
void MainWindow::nbmFt4FromWide (QString, double dialHz, int audioHz, int, QString message, QString mode)
{
  if (!m_nbmFt4 || mode != QLatin1String ("FT4") || !nbmFt4Place () || !nbm::dx::sureLine (message)) return;
  if (!m_nbmWide || !m_nbmWide->alerts () || !nbmWideDialTrue ()) return;   // casella «Avvisi»; voce 596
  nbm::ft4alert::Dx d;
  nbm::WideWatch::callGridOf (message, d.call, d.grid);
  if (d.call.isEmpty () || Radio::base_callsign (d.call) == Radio::base_callsign (m_config.my_callsign ())) return;
  d.flags = nbmDxFlags (d.call, d.grid, dialHz + audioHz, mode, &d.band, &d.country);
  d.dialHz = dialHz;
  d.audio = audioHz;
  d.atMs = QDateTime::currentMSecsSinceEpoch ();
  m_nbmFt4->offer (d, d.atMs);
  nbmFt4Refresh ();
}

// Frequenza di uno spot del cluster -> dial e nota, con le frequenze di lavoro di FT8 o FT4
void MainWindow::nbmClusterDial (double kHz, char const * mode, double& dialHz, int& audio) const
{
  auto const wanted = qstrcmp (mode, "FT4") ? Modes::FT8 : Modes::FT4;
  QList<double> dials;
  // frequency_list (), non il modello: quello e' filtrato sul modo in corso e le frequenze dell'altro non ci sono
  for (auto const& item : m_config.frequencies ()->frequency_list ())
    if (item.mode_ == wanted) dials << double (item.frequency_);
  nbm::ft4alert::spotDial (kHz * 1000., dials, double (m_operatingFrequency.rx ()), dialHz, audio);
}

// DX cluster: solo gli spot che dicono FT4, solo le bande scelte nella finestra del cluster e non tolte dalle pillole
void MainWindow::nbmFt4FromCluster (nbm::ClusterSpot const& s)
{
  if (!m_nbmFt4 || s.mode () != QLatin1String ("FT4") || !nbmFt4Place ()) return;
  if (s.dx.isEmpty () || Radio::base_callsign (s.dx) == Radio::base_callsign (m_config.my_callsign ())) return;
  auto const band = s.band ();
  auto const wanted = m_settings->value ("NBM/Cluster/Bands", QStringList {"6m", "4m", "2m", "70cm", "23cm"}).toStringList ().replaceInStrings (" ", "");
  if (!wanted.contains (nbm::pota::isHf (band) ? QStringLiteral ("HF") : band)) return;
  if (nbm::hiddenBandsFromButtons (nbm::unwantedBandButtons (nbm::bandChoice (*m_settings))).contains (band, Qt::CaseInsensitive)) return;
  nbm::ft4alert::Dx d;
  d.call = s.dx;
  d.grid = s.grid;
  d.spotter = s.spotter.isEmpty () ? QStringLiteral ("?") : s.spotter;
  d.flags = nbmDxFlags (d.call, d.grid, s.kHz * 1000., QStringLiteral ("FT4"), &d.band, &d.country);
  nbmClusterDial (s.kHz, "FT4", d.dialHz, d.audio);
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  d.atMs = s.utc.isValid () ? qMin (now, s.utc.toMSecsSinceEpoch ()) : now;
  m_nbmFt4->offer (d, now);
  nbmFt4Refresh ();
}

void MainWindow::nbmFt4Refresh ()
{
  if (!m_nbmFt4 || !m_nbmFt4Strip) return;
  auto * strip = m_nbmFt4Strip.data ();
  auto * timer = findChild<QTimer *> (QStringLiteral ("nbmFt4Timer"));
  if (!nbmFt4Place ()) m_nbmFt4->clear ();   // tornando in FT8 contano solo i DX sentiti da allora
  auto const * d = m_nbmFt4->pick (QDateTime::currentMSecsSinceEpoch (), !strip->isHidden () && strip->underMouse ());
  if (d)
    {
      // lavorato nel frattempo (o tolto dai Ricercati): esce
      auto const key = d->key ();
      m_nbmFt4->setFlags (key, nbmDxFlags (d->call, d->grid, d->dialHz + d->audio, QStringLiteral ("FT4"), nullptr, nullptr));
      d = m_nbmFt4->shown ();
      if (!d) d = m_nbmFt4->pick (QDateTime::currentMSecsSinceEpoch (), false);
    }
  if (timer)
    {
      if (d && !timer->isActive ()) timer->start ();
      else if (!d) timer->stop ();
    }
  if (!d)
    {
      if (!strip->isHidden ()) strip->hide ();
      return;
    }
  if (!strip->onClick)
    {
      strip->setCursor (Qt::PointingHandCursor);
      strip->onClick = [this] {QTimer::singleShot (0, this, [this] {nbmFt4Click ();});};
      strip->onRightClick = [this] {
          if (auto const * s = m_nbmFt4->shown ())
            {
              LOG_INFO ("Avviso DX in FT4: " << s->call.toStdString () << " tolto dall'operatore");
              m_nbmFt4->quiet (s->key (), QDateTime::currentMSecsSinceEpoch ());
            }
          nbmFt4Refresh ();
        };
    }
  // le stesse parole della scheda «Segnalazioni DX»
  auto const word = [] (char const * s) {return QCoreApplication::translate ("nbm::WideWatch", s);};
  QStringList why;
  if (d->flags & nbm::dx::NewDxcc) why << word ("new DXCC");
  if (d->flags & nbm::dx::NewBand) why << word ("new band");
  if (d->flags & nbm::dx::Dxpedition) why << word ("DXpedition");
  if (d->flags & nbm::dx::Wanted) why << word ("Wanted");
  auto const sep = QStringLiteral (" · ");
  auto const reason = why.join (QStringLiteral (", "));
  auto const brief = d->call + QStringLiteral (" FT4 ") + d->band;
  auto const where = d->call + (d->country.isEmpty () ? QString {} : QStringLiteral (" (") + d->country + ')')
    + QStringLiteral (" FT4 ") + d->band + sep + reason;
  QStringList const texts {where + sep + tr ("click: go there in FT4"), where, brief + sep + why.value (0), brief};
  auto const tip = where + '\n' + QString::number (d->dialHz / 1e6, 'f', 4) + QStringLiteral (" MHz")
    + (d->audio > 0 ? QStringLiteral (" + %1 Hz").arg (d->audio) : QString {})
    + (d->spotter.isEmpty () ? QString {} : QStringLiteral (" · DX cluster, ") + d->spotter) + '\n'
    + tr ("One click changes frequency and mode together; Enable Tx is never turned on. Right click: hide this station for 30 minutes.");
  bool const fresh = strip->isHidden () || strip->property ("nbmDx").toString () != d->key ();
  strip->setVariants (texts, false, tip);
  if (!fresh) return;
  strip->setProperty ("nbmDx", d->key ());
  strip->show ();
  LOG_INFO ("Avviso DX in FT4: " << texts.value (1).toStdString () << ", " << qint64 (d->dialHz) << " Hz + " << d->audio
            << (d->spotter.isEmpty () ? " (banda larga)" : " (cluster)"));
}

void MainWindow::nbmFt4Click ()
{
  if (!m_nbmFt4) return;
  auto const * s = m_nbmFt4->shown ();
  nbm::ft4alert::Qso qso;
  qso.txOn = m_auto || nbmRigBusy ();
  qso.pastCall = m_QSOProgress != CALLING && m_QSOProgress != REPLYING;
  qso.hasDx = !m_hisCall.isEmpty ();
  qso.multiAnswer = m_nbmMaOn && !m_nbmMaSlots.isEmpty ();
  switch (nbm::ft4alert::click (s != nullptr, nbmFt4Place (), qso))
    {
    case nbm::ft4alert::Click::Gone:
      nbmFt4Refresh ();
      return;
    case nbm::ft4alert::Click::InQso:
      LOG_INFO ("Avviso DX in FT4: clic su " << s->call.toStdString () << " a meta' QSO, niente cambio");
      showStatusRefusal (tr ("%1 in FT4: finish the QSO in progress first").arg (s->call));
      return;
    case nbm::ft4alert::Click::Go:
      break;
    }
  auto const d = *s;
  LOG_INFO ("Avviso DX in FT4: clic su " << d.call.toStdString () << ", " << d.band.toStdString ());
  // col Tune acceso nbmDxTune rifiuta e lo dice: la riga resta, si puo' riprovare
  if (!m_tune && !rigFrequencyActivity ().rigTune) m_nbmFt4->quiet (d.key (), QDateTime::currentMSecsSinceEpoch ());
  nbmDxTune (QStringLiteral ("Avviso DX in FT4"), d.dialHz, d.audio, d.call, QStringLiteral ("FT4"));
  nbmFt4Refresh ();
}

// ---------------------------------------------------------------- prova senza schermo

// NBM_FT4_CHECK=<file> (ctest test_wsjtx_ft4_alert): spot finti, la riga in ogni vista, i clic. Scrive OK/ERRORE nel file ed
// esce con 1 se c'e' un errore. NBM_FT4_GRAB=<cartella>: salva anche le foto (solo di notte)
void MainWindow::nbmFt4Check (QString const& file)
{
  struct State {QStringList lines; int errors {0};};
  auto st = std::make_shared<State> ();
  auto check = [st] (QString const& what, bool ok, QString const& detail) {
      if (!ok) ++st->errors;
      st->lines << (ok ? QStringLiteral ("OK     ") : QStringLiteral ("ERRORE ")) + what + QStringLiteral (": ") + detail;
    };
  auto spot = [this] (QString const& dx, double kHz, QString const& mode) {
      nbm::ClusterSpot s;
      s.utc = QDateTime::currentDateTimeUtc ();
      s.kHz = kHz;
      s.dx = dx;
      s.comment = mode + QStringLiteral (" -10 dB");
      s.spotter = QStringLiteral ("IZ0AAA");
      nbmFt4FromCluster (s);
    };
  auto press = [this] (Qt::MouseButton b) {
      if (!m_nbmFt4Strip) return;
      QPoint const c = m_nbmFt4Strip->rect ().center ();
      QMouseEvent e {QEvent::MouseButtonPress, c, m_nbmFt4Strip->mapToGlobal (c), b, b, Qt::NoModifier};
      QCoreApplication::sendEvent (m_nbmFt4Strip, &e);
    };
  auto shown = [this] {return m_nbmFt4Strip && !m_nbmFt4Strip->isHidden ();};
  auto dial = [this] {return qint64 (displayedDialFrequency ());};
  auto now = [this, dial] {return QStringLiteral ("modo %1, %2 Hz, DX «%3», Abilita TX %4").arg (m_mode).arg (dial ()).arg (ui->dxCallEntry->text (), m_auto ? "acceso" : "spento");};
  auto steps = std::make_shared<QList<std::function<void ()>>> ();
  auto start = std::make_shared<qint64> (0);
  *steps << [this] {
        nbmDropAlerts (true);
        // solo in memoria: la prova non dipende da cty.dat, che nelle cartelle di compilazione puo' mancare
        nbm::wantedList ().entries = QStringList {"3Y0J", "VP8LP", "P5DX"};
        m_settings->setValue ("NBM/Cluster/Bands", QStringList {"HF", "6m"});
        QTimer::singleShot (0, this, [this] {ui->actionFT8->trigger ();});
      }
         << [this] {requestNominalFrequencyChange (Frequency (14074000), FrequencyRequestOrigin::User);}
         << [=] {
        *start = dial ();
        check (QStringLiteral ("partenza"), m_mode == "FT8" && *start == 14074000 && !shown (), now ());
        spot (QStringLiteral ("3Y0J"), 14074.9, QStringLiteral ("FT8"));
        spot (QStringLiteral ("3Y0J"), 144170.0, QStringLiteral ("FT4"));
        check (QStringLiteral ("spot FT8 o banda non scelta: niente riga"), !shown (), now ());
        spot (QStringLiteral ("3Y0J"), 14081.2, QStringLiteral ("FT4"));
        check (QStringLiteral ("spot FT4 di un DX che interessa"), shown () && m_nbmFt4Strip->text ().contains (QStringLiteral ("3Y0J")),
               m_nbmFt4Strip ? m_nbmFt4Strip->text () : QString {});
      };
  for (char const * view : {"nbmActViewNormal", "nbmActViewCompact", "nbmActView1024", "nbmActViewJtdx", "nbmActViewMshv", "nbmActViewNormal"})
    *steps << [=] {
          if (auto * a = findChild<QAction *> (QString::fromLatin1 (view))) a->trigger ();
          else check (QString::fromLatin1 (view), false, QStringLiteral ("vista non trovata"));
        }
           << [=] {
          auto * s = m_nbmFt4Strip.data ();
          QRect const r {s->mapTo (this, QPoint {}), s->size ()};
          int const text = s->fontMetrics ().horizontalAdvance (s->text ());
          check (QString::fromLatin1 (view), s->isVisible () && rect ().contains (r) && text <= s->contentsRect ().width (),
                 QStringLiteral ("«%1», %2 px in %3x%4 a %5,%6, finestra %7x%8").arg (s->text ()).arg (text).arg (r.width ()).arg (r.height ())
                 .arg (r.x ()).arg (r.y ()).arg (width ()).arg (height ()));
          auto const dir = qEnvironmentVariable ("NBM_FT4_GRAB");
          if (!dir.isEmpty ()) grab ().save (dir + '/' + QString::fromLatin1 (view) + QStringLiteral (".png"));
        };
  *steps << [=] {
        // a meta' QSO con Abilita TX acceso: non cambia niente
        ui->dxCallEntry->setText (QStringLiteral ("K1ABC"));
        m_QSOProgress = ROGER_REPORT;
        m_auto = true;
        // il clic si chiama qui, senza passare dal mouse: fra il mouse e la sua risposta la prova senza TX a volte spegneva
        // m_auto da sola, il QSO non risultava in corso e la prova falliva a caso (voce 766)
        nbmFt4Click ();
        check (QStringLiteral ("clic a meta' QSO: Abilita TX e modo come prima"), m_mode == "FT8" && m_auto, now ());
      }
         << [=] {
        check (QStringLiteral ("clic a meta' QSO: resta tutto fermo"), m_mode == "FT8" && dial () == *start && m_hisCall == "K1ABC" && shown (), now ());
        m_auto = false;
        m_QSOProgress = CALLING;
        press (Qt::RightButton);
        check (QStringLiteral ("tasto destro toglie la stazione"), !shown () && m_mode == "FT8", now ());
        spot (QStringLiteral ("3Y0J"), 14081.2, QStringLiteral ("FT4"));
        check (QStringLiteral ("tolta: lo spot dopo non la riporta"), !shown (), now ());
        spot (QStringLiteral ("VP8LP"), 50319.5, QStringLiteral ("FT4"));
        check (QStringLiteral ("un altro DX"), shown (), m_nbmFt4Strip->text ());
        press (Qt::LeftButton);
      }
         << [=] {}   // la nota e il nominativo si scrivono dopo il cambio di modo
         << [=] {
        check (QStringLiteral ("un clic: modo, frequenza, nota e nominativo"), m_mode == "FT4" && dial () == 50318000
               && ui->RxFreqSpinBox->value () == 1500 && ui->dxCallEntry->text () == "VP8LP", now () + QStringLiteral (", nota %1").arg (ui->RxFreqSpinBox->value ()));
        check (QStringLiteral ("Abilita TX spento, niente PTT"), !m_auto && !m_transmitting && !ui->autoButton->isChecked (), now ());
        check (QStringLiteral ("in FT4 la riga non c'e'"), !shown (), now ());
        spot (QStringLiteral ("P5DX"), 14081.2, QStringLiteral ("FT4"));
        check (QStringLiteral ("in FT4 niente avvisi"), !shown (), now ());
      };
  auto next = std::make_shared<std::function<void (int)>> ();
  // ogni passo parte a radio ferma, non solo a tempo: a PC carico la conferma del CAT finto arriva anche dopo piu' di un secondo
  auto waits = std::make_shared<int> (0);
  *next = [this, file, steps, next, st, waits] (int i) {
      if (nbmSpotSettling () && ++*waits < 200)
        {
          QTimer::singleShot (100, this, [next, i] {(*next) (i);});
          return;
        }
      *waits = 0;
      if (i < steps->size ())
        {
          (*steps)[i] ();
          QTimer::singleShot (1300, this, [next, i] {(*next) (i + 1);});
          return;
        }
      nbm::writeCheckReport (file, st->lines, st->errors);
      LOG_INFO ("Prova voce 748 scritta in " << file.toStdString ());
      QCoreApplication::exit (st->errors ? 1 : 0);
    };
  (*next) (0);
}
