// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, QO-100): banda QO-100 nella finestra principale (bozzetto docs/bozzetti/QO100-proposta.html).
//  - linguetta «QO-100» delle Impostazioni (NbmQo100Page): stato dal vivo e pulsanti
//  - inseguitore del beacon PSK nell'SDR (SdrAudioInput::qo100Update) e finestra «Vista larga QO-100»
//  - coppia crossband qo100-ft8/qo100-ft4: ricezione dall'SDR sull'illuminatore, TX via CAT sulla radio
//  - due liste sulla stessa frequenza 10489,540: FT8 (sempre a sinistra) e FT4; il modo della TX ha la lista
//    principale (motore WSJT-X), l'altro modo si decodifica in parallelo con il decoder di MSHV. Doppio clic su una
//    riga dell'altra lista: si passa a quel modo (il dial resta, a TX finita) e si risponde come sempre
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "Audio/NbmSdrInput.hpp"
#include "Decoder/decodedtext.h"
#include "Detector/Detector.hpp"
#include "Logger.hpp"
#include "NbmQo100.hpp"
#include "NbmMshvEngine.hpp"
#include "NbmDecodeBand.hpp"   // voce 483 seguito
#include "widegraph.h"   // voce 483 seguito: Fmax () dello spettro
#include "models/Bands.hpp"
#include "models/StationList.hpp"
#include "widgets/NbmQo100View.hpp"
#include "widgets/NbmQo100Page.hpp"

#include <QBoxLayout>
#include <QButtonGroup>
#include <QDateTime>
#include <QFrame>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QSettings>
#include <QTimer>
#include <cmath>

extern qint32 g_iptt;

namespace
{
  // «2400,040»: MHz con tre decimali, virgola del sistema, senza separatore delle migliaia (come il bozzetto)
  QString mhz3 (qint64 hz) {return QString::number (hz / 1e6, 'f', 3).replace (QLatin1Char {'.'}, QLocale {}.decimalPoint ());}

  QString hzSigned (double hz)
  {
    QLocale const loc;
    QString const n = loc.toString (qint64 (std::llround (std::abs (hz)))).replace (loc.groupSeparator (), QStringLiteral (" "));
    return (hz < 0 ? QStringLiteral ("−") : QStringLiteral ("+")) + n + QStringLiteral (" Hz");
  }

  // il layout (anche annidato) che contiene direttamente il widget
  QBoxLayout * boxOf (QLayout * l, QWidget * w)
  {
    if (!l) return nullptr;
    if (l->indexOf (w) >= 0) return qobject_cast<QBoxLayout *> (l);
    for (int i = 0; i < l->count (); ++i)
      if (auto * sub = l->itemAt (i)->layout ())
        if (auto * found = boxOf (sub, w)) return found;
    return nullptr;
  }

  QString const kPillCss = QStringLiteral (
    "QPushButton {border: 1px solid palette(mid); border-radius: 9px; padding: 1px 7px;} "
    "QPushButton:checked {background: #2563eb; color: white; border-color: #2563eb;}");
}

bool MainWindow::nbmQo100Enabled () const
{
  return m_settings->value ("NBM/Qo100/Enabled", false).toBool ();
}

bool MainWindow::nbmQo100SdrRx () const
{
  // voce 659: la domanda e' «sul QO-100 riceve l'SDR?», anche da un'altra banda (dove con l'LNB riceve la radio)
  return nbmQo100Enabled () && nbmSdrMainRx (nbm::qo100::kDigital);
}

// le due liste: QO-100 accesa, dial nella banda QO-100, modo FT8 o FT4 e decodifica «FT8 + FT4»
bool MainWindow::nbmQo100ListsWanted () const
{
  return nbmQo100Enabled () && nbm::qo100::inDownlink (qint64 (m_operatingFrequency.rx ()))
    && (m_mode == "FT8" || m_mode == "FT4")
    && m_settings->value ("NBM/Qo100/Decode", "FT8+FT4").toString () == QLatin1String {"FT8+FT4"};
}

void MainWindow::nbmQo100Setup ()
{
  qRegisterMetaType<QVector<float>> ("QVector<float>");   // spettro dal thread dell'audio
  connect (&m_config, &Configuration::qo100_changed, this, [this] {nbmQo100Apply (true);});
  connect (&m_config, &Configuration::qo100_wide_view_requested, this, &MainWindow::nbmQo100OpenView);
  connect (&m_config, &Configuration::qo100_reset_drift_requested, this, &MainWindow::nbmQo100ResetDrift);
  connect (m_detector, &Detector::audioBlock, this, [this] (ReceiveAudio audio) {nbmQo100Audio (audio);});
  nbmQo100Apply (false);
  // solo per le prove (configurazione di --test-mode): NBM_QO100_GRAB=<cartella> accende la QO-100, va a 10489,540
  // in FT8, mette uno spettro finto nella vista larga e salva main.png, view.png e page.png
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_QO100_GRAB"))
    {
      m_settings->setValue ("NBM/Qo100/Enabled", true);
      m_settings->setValue ("NBM/Qo100/Decode", "FT8+FT4");
      QTimer::singleShot (3000, this, [this] {
          set_mode ("FT8", ModeEntry::RetunePolicy::Preserve);
          nbmQo100Apply (false);
          requestNominalFrequencyChange (Frequency (nbm::qo100::kDigital), FrequencyRequestOrigin::User);
        });
      QTimer::singleShot (7000, this, [this] {
          nbmQo100OpenView ();
          QVector<float> db (16384);
          double const bin = 192000.0 / 16384, f0 = 10489750000.0 - 96000.0;
          for (int i = 0; i < db.size (); ++i)
            {
              double const fhz = f0 + i * bin, d = (fhz - 10489751240.0) / 300.0;
              db[i] = float (-100 + 3 * std::sin (i * 0.7) + 25 * std::exp (-d * d)
                             + 12 * std::exp (-std::pow ((fhz - 10489541240.0 - 1200) / 25.0, 2)));
            }
          for (int k = 0; k < 40; ++k)
            nbmQo100Update (db, f0 + 1240, bin, true, 1240, 21, true, true, 1240);
          m_nbmQo100Comp->displayDecodedText (DecodedText {QStringLiteral ("120007 -11  0.3 1480 +  CQ DL1ABC JO62")},
                                              m_config.my_callsign (), "FT4", m_config.DXCC (), m_logBook, "QO-100", false);
        });
      QTimer::singleShot (10000, this, [this] {
          auto const dir = qEnvironmentVariable ("NBM_QO100_GRAB");
          grab ().save (dir + "/main.png");
          if (m_nbmQo100View) m_nbmQo100View->grab ().save (dir + "/view.png");
          auto * page = new nbm::Qo100Page {m_settings};
          page->txOffsetFor = [this] (qint64 hz) {return qint64 (m_config.stations ()->tx_offset (Frequency (hz)));};
          page->setStatus (m_nbmQo100Status);
          page->resize (1000, 760);
          page->grab ().save (dir + "/page.png");
          page->deleteLater ();
          LOG_INFO ("Prova NBM_QO100_GRAB: immagini in " << dir.toStdString () << ", liste " << (m_nbmQo100ListsOn ? "si" : "no")
                    << ", banda " << m_config.bands ()->find (m_operatingFrequency.rx ()).toStdString ());
        });
    }
}

// dalle Impostazioni (o all'avvio): coppia crossband, SDR, liste
void MainWindow::nbmQo100Apply (bool fromSettings)
{
  nbmApplyHiddenBands ();   // pillola QO-100, in ogni vista (voce 656)
  bool const on = nbmQo100Enabled ();
  auto const decode = m_settings->value ("NBM/Qo100/Decode", "FT8+FT4").toString ();
  auto const profile = m_settings->value ("NBM/Crossband/Profile").toString ();
  bool const wasOurs = m_settings->value ("NBM/Qo100/OwnsProfile", false).toBool ();
  bool goToRx = false;
  if (on)
    {
      QString const want = decode == QLatin1String {"FT4"} ? QStringLiteral ("qo100-ft4") : QStringLiteral ("qo100-ft8");
      // voce 659: una coppia diversa scelta dall'operatore (160 m Asia) resta sua; sul QO-100 arriva quella giusta da
      // nbmSatPairFor (). Prima accendere la QO-100 la cancellava
      if (profile.isEmpty () || (wasOurs && profile != want))
        {
          goToRx = fromSettings && !nbm::qo100::inDownlink (qint64 (m_operatingFrequency.rx ()));
          m_settings->setValue ("NBM/Crossband/Profile", want);
          m_settings->setValue ("NBM/Qo100/OwnsProfile", true);
        }
    }
  else if (wasOurs && profile.startsWith (QLatin1String {"qo100-"}))
    {
      m_settings->setValue ("NBM/Crossband/Profile", QString {});
      m_settings->setValue ("NBM/Qo100/OwnsProfile", false);
    }
  LOG_INFO ("QO-100: " << (on ? "accesa" : "spenta") << ", decodifica " << decode.toStdString () << ", ricezione "
            << (nbmQo100SdrRx () ? "dall'SDR (radio sulla salita)" : "dalla radio") << ", LO LNB "
            << qint64 (m_settings->value ("NBM/Sdr/LoOffsetHz", 0.0).toDouble ()) << " Hz, aggancio al beacon "
            << (m_settings->value ("NBM/Qo100/Track", true).toBool () ? "si'" : "no"));
  nbmCrossbandReload (false, goToRx);
  if (fromSettings) nbmApplySdrConfig (true, true);
  nbmQo100Tick ();
}

void MainWindow::nbmQo100SdrConfig (QVariantMap& c)
{
  bool const on = nbmQo100Enabled () && !nbmRs44Dial (qint64 (m_operatingFrequency.rx ()));   // voce 660: su RS-44 niente LNB
  c["qo100"] = on && c.value ("enabled").toBool ();
  c["qo100Track"] = m_settings->value ("NBM/Qo100/Track", true).toBool ();
  c["qo100SearchHz"] = m_settings->value ("NBM/Qo100/SearchHz", 25000).toDouble ();
  c["qo100BeaconHz"] = double (nbm::qo100::kBeaconPsk);
  c["qo100DriftHz"] = m_settings->value ("NBM/Qo100/DriftHz", 0.0).toDouble ();
  c["qo100Spectrum"] = bool (m_nbmQo100View && m_nbmQo100View->isVisible ());
  if (on && c.value ("loOffsetHz").toDouble () == 0.0) c["loOffsetHz"] = nbm::qo100::kDefaultLnbLoHz;
  if (auto * sdr = qobject_cast<nbm::SdrAudioInput *> (m_soundInput))
    connect (sdr, &nbm::SdrAudioInput::qo100Update, this, &MainWindow::nbmQo100Update, Qt::UniqueConnection);
}

void MainWindow::nbmQo100Update (QVector<float> spectrumDb, double freq0Rf, double binHz, bool found, double offsetHz,
                                 double snrDb, bool locked, bool inBand, double driftApplied)
{
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  m_nbmQo100Status["found"] = found;
  m_nbmQo100Status["locked"] = locked;
  m_nbmQo100Status["inBand"] = inBand;
  m_nbmQo100Status["snrDb"] = snrDb;
  if (found) m_nbmQo100Status["offsetHz"] = offsetHz;
  m_nbmQo100Status["driftHz"] = driftApplied;
  if (found) m_nbmQo100LastSeenMs = now;
  // la correzione si salva (al massimo ogni 10 s): alla prossima accensione si riparte da li'
  if (std::abs (driftApplied - m_settings->value ("NBM/Qo100/DriftHz", 0.0).toDouble ()) >= 1.0 && now - m_nbmQo100SavedMs > 10000)
    {
      m_settings->setValue ("NBM/Qo100/DriftHz", driftApplied);
      m_nbmQo100SavedMs = now;
    }
  // «Senza beacon: torna a zero» dopo un minuto senza beacon
  if (!found && driftApplied != 0.0 && m_nbmQo100LastSeenMs && now - m_nbmQo100LastSeenMs > 60000
      && m_settings->value ("NBM/Qo100/NoBeacon", "keep").toString () == QLatin1String {"zero"})
    {
      LOG_INFO ("QO-100: beacon assente da un minuto, correzione azzerata (Senza beacon: torna a zero)");
      m_nbmQo100LastSeenMs = 0;
      nbmQo100ResetDrift ();
    }
  if (m_nbmQo100View) m_nbmQo100View->showFix (spectrumDb, freq0Rf, binHz, found, offsetHz, snrDb, locked, inBand, driftApplied);
}

void MainWindow::nbmQo100ResetDrift ()
{
  m_settings->setValue ("NBM/Qo100/DriftHz", 0.0);
  m_nbmQo100Status["driftHz"] = 0.0;
  if (auto * sdr = qobject_cast<nbm::SdrAudioInput *> (m_soundInput))
    QMetaObject::invokeMethod (sdr, "resetQo100Drift", Qt::QueuedConnection);
}

void MainWindow::nbmQo100OpenView ()
{
  if (!m_nbmQo100View)
    {
      m_nbmQo100View = new nbm::Qo100View {this};
      m_nbmQo100View->setAttribute (Qt::WA_DeleteOnClose, false);
      m_nbmQo100View->setTrack (m_settings->value ("NBM/Qo100/Track", true).toBool ());
      connect (m_nbmQo100View.data (), &nbm::Qo100View::dialRequested, this, [this] (qint64 hz) {
          if (m_transmitting || m_tune || g_iptt) return;
          LOG_INFO ("QO-100, vista larga: dial RX a " << hz << " Hz");
          requestNominalFrequencyChange (Frequency (hz), FrequencyRequestOrigin::User);
        });
      connect (m_nbmQo100View.data (), &nbm::Qo100View::resetDrift, this, &MainWindow::nbmQo100ResetDrift);
      connect (m_nbmQo100View.data (), &nbm::Qo100View::trackToggled, this, [this] (bool on) {
          m_settings->setValue ("NBM/Qo100/Track", on);
          nbmApplySdrConfig (false);
        });
      // lo spettro si calcola e si manda solo con la finestra aperta
      connect (m_nbmQo100View.data (), &nbm::Qo100View::visibilityChanged, this, [this] (bool) {nbmApplySdrConfig (false);});
    }
  if (!nbmQo100SdrRx ())
    nbmShowError (tr ("QO-100 wide view"),
                  tr ("The wide view needs the reception from the SDR: tick «Use QO-100» and «Receive from the SDR» "
                      "in Settings › QO-100."));
  m_nbmQo100View->setDial (qint64 (m_operatingFrequency.rx ()));
  m_nbmQo100View->show ();
  m_nbmQo100View->raise ();
  m_nbmQo100View->activateWindow ();
}

// dal timer da 500 ms: stato per la linguetta, dial della vista, liste, riga TX sotto la frequenza
void MainWindow::nbmQo100Tick ()
{
  qint64 const rx = qint64 (m_operatingFrequency.rx ());
  if (nbmQo100Enabled ())
    {
      m_nbmQo100Status["dialHz"] = rx;
      m_nbmQo100Status["txAudioHz"] = ui->TxFreqSpinBox->value ();
      m_nbmQo100Status["rigName"] = m_config.rig_name ();
      m_nbmQo100Status["splitText"] = m_config.split_mode () ? tr ("split") : tr ("split off");
      m_nbmQo100Status["sdrLabel"] = m_settings->value ("NBM/Sdr/Backend").toString ();
      m_config.nbm_qo100_status (m_nbmQo100Status);
      if (m_nbmQo100View) m_nbmQo100View->setDial (rx);
    }
  // cambio di modo in attesa (doppio clic sull'altra lista durante la TX)
  if (!m_nbmQo100PendingLine.isEmpty () && !m_transmitting && !m_tune && !g_iptt)
    {
      auto const line = m_nbmQo100PendingLine;
      m_nbmQo100PendingLine.clear ();
      nbmQo100Answer (line, m_nbmQo100PendingWord, m_nbmQo100PendingMods, m_nbmQo100PendingToken);
    }
  nbmQo100Lists (nbmQo100ListsWanted ());
}

// ---------------------------------------------------------------- due liste FT8 / FT4

void MainWindow::nbmQo100BuildLists ()
{
  if (m_nbmQo100Box) return;
  m_nbmQo100Box = new QWidget;
  m_nbmQo100Box->setObjectName ("nbmQo100Lists");
  auto * v = new QVBoxLayout {m_nbmQo100Box};
  v->setContentsMargins (0, 0, 0, 0);
  v->setSpacing (4);
  // barra: decodifica e motore TX
  auto * bar = new QHBoxLayout;
  bar->setContentsMargins (6, 2, 6, 2);
  bar->addWidget (new QLabel {tr ("Decoding:")});
  auto * dg = new QButtonGroup {m_nbmQo100Box};
  struct D {char const * text; char const * key;};
  for (auto const& d : {D {QT_TR_NOOP ("FT8 + FT4"), "FT8+FT4"}, D {QT_TR_NOOP ("FT8 only"), "FT8"}, D {QT_TR_NOOP ("FT4 only"), "FT4"}})
    {
      auto * b = new QPushButton {tr (d.text)};
      b->setCheckable (true);
      b->setStyleSheet (kPillCss);
      b->setMinimumWidth (b->fontMetrics ().horizontalAdvance (b->text ()) + 34);   // mai tagliate
      b->setProperty ("nbmKey", QString::fromLatin1 (d.key));
      b->setChecked (m_settings->value ("NBM/Qo100/Decode", "FT8+FT4").toString () == QLatin1String {d.key});
      dg->addButton (b);
      bar->addWidget (b);
      QString const key = QString::fromLatin1 (d.key);
      connect (b, &QPushButton::clicked, this, [this, key] {
          m_settings->setValue ("NBM/Qo100/Decode", key);
          LOG_INFO ("QO-100: decodifica " << key.toStdString ());
          if (key != QLatin1String {"FT8+FT4"} && m_mode != key) nbmQo100SwitchMode (key);
          nbmQo100Tick ();
        });
    }
  bar->setSpacing (6);
  bar->addStretch ();
  v->addLayout (bar);
  // motore TX su una riga sua: nella colonna stretta della finestra le pillole non si sovrappongono
  bar = new QHBoxLayout;
  bar->setContentsMargins (6, 0, 6, 2);
  bar->addWidget (new QLabel {tr ("TX engine:")});
  auto * tg = new QButtonGroup {m_nbmQo100Box};
  for (auto const* m : {"FT8", "FT4"})
    {
      auto * b = new QPushButton {QString::fromLatin1 (m)};
      b->setCheckable (true);
      b->setStyleSheet (kPillCss);
      b->setObjectName (QStringLiteral ("nbmQo100Tx") + m);
      tg->addButton (b);
      bar->addWidget (b);
      QString const mode = QString::fromLatin1 (m);
      connect (b, &QPushButton::clicked, this, [this, mode] {if (m_mode != mode) nbmQo100SwitchMode (mode);});
    }
  bar->setSpacing (6);
  bar->addStretch ();
  v->addLayout (bar);
  auto * cols = new QHBoxLayout;
  cols->setContentsMargins (0, 0, 0, 0);
  cols->setSpacing (6);
  for (int i = 0; i < 2; ++i)
    {
      auto * col = new QFrame;
      col->setObjectName (QStringLiteral ("nbmQo100Col%1").arg (i));
      auto * cl = new QVBoxLayout {col};
      cl->setContentsMargins (2, 2, 2, 2);
      cl->setSpacing (2);
      auto * head = new QLabel;
      head->setObjectName ("nbmQo100Head");
      head->setTextFormat (Qt::RichText);
      head->setContentsMargins (8, 4, 8, 4);
      head->setWordWrap (true);   // colonna stretta: la testata va a capo invece di essere tagliata
      cl->addWidget (head);
      m_nbmQo100Col[i] = col;
      m_nbmQo100Head[i] = head;
      cols->addWidget (col, 1);
    }
  v->addLayout (cols, 1);
  m_nbmQo100Comp = new DisplayText;
  m_nbmQo100Comp->setObjectName ("nbmQo100Companion");
  m_nbmQo100Comp->set_configuration (&m_config, true);
  m_nbmQo100Comp->setContentFont (ui->decodedTextBrowser->contentFont ());
  connect (m_nbmQo100Comp.data (), &DisplayText::selectCallsign, this, &MainWindow::nbmQo100CompanionClicked);
}

void MainWindow::nbmQo100Lists (bool on)
{
  if (!on && !m_nbmQo100ListsOn) return;
  auto * main = ui->decodedTextBrowser;
  if (on && !m_nbmQo100ListsOn)
    {
      auto * box = boxOf (ui->verticalLayout_3, main);
      if (!box) box = boxOf (main->parentWidget () ? main->parentWidget ()->layout () : nullptr, main);
      if (!box) return;
      nbmQo100BuildLists ();
      m_nbmQo100Host = box;
      m_nbmQo100HostIndex = box->indexOf (main);
      m_nbmQo100HostStretch = box->stretch (m_nbmQo100HostIndex);
      box->removeWidget (main);
      box->insertWidget (m_nbmQo100HostIndex, m_nbmQo100Box, qMax (1, m_nbmQo100HostStretch));
      m_nbmQo100RhWasHidden = ui->rh_decodes_widget->isHidden ();
      ui->rh_decodes_widget->hide ();
      m_nbmQo100Box->show ();
      m_nbmQo100ListsOn = true;
      m_nbmQo100MainMode.clear ();   // le colonne si dispongono qui sotto
      LOG_INFO ("QO-100: due liste FT8 e FT4 (motore TX " << m_mode.toStdString () << ")");
    }
  else if (!on && m_nbmQo100ListsOn)
    {
      m_nbmQo100ListsOn = false;
      auto * box = m_nbmQo100Host.data ();
      if (box)
        {
          box->removeWidget (m_nbmQo100Box);
          m_nbmQo100Box->hide ();
          m_nbmQo100Box->setParent (nullptr);
          box->insertWidget (m_nbmQo100HostIndex, main, m_nbmQo100HostStretch);
        }
      main->show ();
      ui->rh_decodes_widget->setVisible (!m_nbmQo100RhWasHidden);
      m_nbmQo100Buf.clear ();
      m_nbmQo100Period = -1;
      LOG_INFO ("QO-100: lista unica");
      return;
    }
  // modo cambiato: la lista principale passa all'altra colonna (FT8 resta sempre a sinistra) e i contenuti si
  // scambiano, cosi' ogni lista resta col suo modo
  if (m_nbmQo100MainMode != m_mode)
    {
      bool const swapContents = !m_nbmQo100MainMode.isEmpty ();
      m_nbmQo100MainMode = m_mode;
      m_nbmQo100CompMode = m_mode == "FT8" ? QStringLiteral ("FT4") : QStringLiteral ("FT8");
      if (swapContents)
        {
          auto const a = main->toHtml (), b = m_nbmQo100Comp->toHtml ();
          main->setHtml (b);
          m_nbmQo100Comp->setHtml (a);
          main->moveCursor (QTextCursor::End);
          m_nbmQo100Comp->moveCursor (QTextCursor::End);
        }
      int const mainCol = m_mode == "FT8" ? 0 : 1;
      for (int i = 0; i < 2; ++i)
        {
          QWidget * w = i == mainCol ? static_cast<QWidget *> (main) : static_cast<QWidget *> (m_nbmQo100Comp.data ());
          auto * cl = static_cast<QVBoxLayout *> (m_nbmQo100Col[i]->layout ());
          cl->addWidget (w, 1);
          w->show ();
          m_nbmQo100Col[i]->setStyleSheet (i == mainCol
            ? QStringLiteral ("QFrame#nbmQo100Col%1 {border: 2px solid #dc2626; border-radius: 6px;}").arg (i)
            : QStringLiteral ("QFrame#nbmQo100Col%1 {border: 1px solid palette(mid); border-radius: 6px;}").arg (i));
        }
      m_nbmQo100Buf.clear ();
      m_nbmQo100Period = -1;
      for (auto * b : m_nbmQo100Box->findChildren<QPushButton *> ())
        if (b->objectName ().startsWith ("nbmQo100Tx")) b->setChecked (b->objectName () == "nbmQo100Tx" + m_mode);
      LOG_INFO ("QO-100: lista principale " << m_mode.toStdString () << ", lista d'ascolto " << m_nbmQo100CompMode.toStdString ());
    }
  // testate: modo, periodo, frequenza; la colonna del motore TX porta «TX qui»
  QString const f = mhz3 (qint64 (m_operatingFrequency.rx ()));
  for (int i = 0; i < 2; ++i)
    {
      bool const ft8 = i == 0;
      bool const isMain = (m_mode == "FT8") == ft8;
      QString const name = ft8 ? QStringLiteral ("FT8") : QStringLiteral ("FT4");
      QString const period = ft8 ? tr ("15 s") : tr ("7,5 s");
      QString const tail = isMain
        ? QStringLiteral ("&nbsp;&nbsp;<span style=\"background:#dc2626;color:white;border-radius:6px;\">&nbsp;%1&nbsp;</span>").arg (tr ("TX here"))
        : QStringLiteral ("&nbsp;&nbsp;<span style=\"color:gray;\">%1</span>").arg (tr ("listen only · double-click to transmit in %1").arg (name));
      auto const text = QStringLiteral ("<b>%1</b> · %2 · %3%4").arg (name, period, f, tail);
      if (m_nbmQo100Head[i]->text () != text) m_nbmQo100Head[i]->setText (text);
    }
}

// audio a 12 kHz del ricevitore (lo stesso del decoder principale): periodi dell'altro modo al decoder di MSHV
void MainWindow::nbmQo100Audio (ReceiveAudio const& audio)
{
  if (!m_nbmQo100ListsOn || !audio || audio->samples.empty () || m_nbmQo100CompMode.isEmpty ()) return;
  qint64 const per = m_nbmQo100CompMode == "FT4" ? 7500 : 15000;
  qint64 const blockMs = qint64 (audio->samples.size ()) * 1000 / 12000;
  qint64 const startMs = QDateTime::currentMSecsSinceEpoch () - blockMs;
  qint64 const idx = (startMs + blockMs / 2) / per;
  if (m_nbmQo100Period >= 0 && idx != m_nbmQo100Period)
    {
      int const need = int (per * 12 * 0.8);   // almeno l'80% del periodo
      if (m_nbmQo100Buf.size () >= need && (!m_transmitting || nbmFullDuplex ()))   // voce 659: anche mentre trasmetto
        {
          if (!m_nbmQo100Engine)
            {
              m_nbmQo100Engine = new nbm::MshvEngine {this};
              m_nbmQo100Engine->setApGated (true);   // righe a priori solo se confermate, come la banda larga
              m_nbmQo100Engine->setApScope (QStringLiteral ("qo100"));
              connect (m_nbmQo100Engine.data (), &nbm::MshvEngine::decoded, this,
                       [this] (QString const& utc, double t, int, int db, int df, QString const& msg, bool, QString const& ap) {
                  if (msg.trimmed ().isEmpty () || !m_nbmQo100Comp) return;
                  // IC8TEM-Claude (22/12, voce 551): il modo della decodifica partita, non quello scelto intanto
                  QChar const mark = m_nbmQo100Engine->rowMode () == "FT4" ? QChar {'+'} : QChar {'~'};
                  auto const line = QString::asprintf ("%06d%4d%5.1f%5d ", utc.left (6).toInt (), qBound (-99, db, 99), t, df)
                    + mark + QStringLiteral ("  ") + msg.trimmed ().left (37).leftJustified (37) + (ap.isEmpty () ? QString {} : ' ' + ap);
                  auto const band = m_config.bands ()->find (m_operatingFrequency.rx ());
                  m_nbmQo100Comp->displayDecodedText (DecodedText {line}, m_config.my_callsign (), m_nbmQo100Engine->rowMode (),
                                                       m_config.DXCC (), m_logBook, band, m_config.ppfx ());
                  LOG_INFO ("QO-100, lista " << m_nbmQo100Engine->rowMode ().toStdString () << ": " << line.toStdString ());
                });
            }
          if (m_nbmQo100Engine->mode () != m_nbmQo100CompMode) m_nbmQo100Engine->setMode (m_nbmQo100CompMode);
          m_nbmQo100Engine->setApDialHz (qint64 (m_operatingFrequency.rx ()));
          // voce 483 seguito (IC8TEM: «Decodifica sempre fino a 4000 Hz»): come il decoder principale, non 3200 Hz
          m_nbmQo100Engine->setDecodeHighHz (nbmDecodeHighHz ());
          auto const utc = QDateTime::fromMSecsSinceEpoch (m_nbmQo100Period * per, Qt::UTC).toString ("hhmmss");
          m_nbmQo100Comp->new_period ();
          m_nbmQo100Engine->decodePeriod (m_nbmQo100Buf.constData (), m_nbmQo100Buf.size (), utc, m_nbmQo100CompMode);
        }
      m_nbmQo100Buf.clear ();
    }
  else if (idx != m_nbmQo100Period)
    m_nbmQo100Buf.clear ();
  m_nbmQo100Period = idx;
  m_nbmQo100Buf.reserve (int (per * 12));
  for (short s : audio->samples) m_nbmQo100Buf.append (s);
  int const cap = int (per * 12);
  if (m_nbmQo100Buf.size () > cap) m_nbmQo100Buf.remove (0, m_nbmQo100Buf.size () - cap);
}

void MainWindow::nbmQo100SwitchMode (QString const& mode)
{
  if (m_transmitting || m_tune || g_iptt)
    {
      LOG_INFO ("QO-100: passaggio a " << mode.toStdString () << " a TX finita");
      m_nbmQo100PendingLine = QStringLiteral ("\x01") + mode;   // solo cambio di modo
      return;
    }
  LOG_INFO ("QO-100: motore TX " << mode.toStdString () << " (il dial resta " << m_operatingFrequency.rx () << " Hz)");
  set_mode (mode, ModeEntry::RetunePolicy::Preserve);
  nbmQo100Lists (nbmQo100ListsWanted ());
}

// doppio clic su una riga dell'altra lista: passa a quel modo e risponde (a TX finita se si sta trasmettendo)
void MainWindow::nbmQo100CompanionClicked (QString const& line, QString const& word, Qt::KeyboardModifiers mods,
                                           QString const& token)
{
  if (m_transmitting || m_tune || g_iptt)
    {
      LOG_INFO ("QO-100: doppio clic sulla lista " << m_nbmQo100CompMode.toStdString () << ", cambio a TX finita");
      m_nbmQo100PendingLine = line;
      m_nbmQo100PendingWord = word;
      m_nbmQo100PendingMods = mods;
      m_nbmQo100PendingToken = token;
      return;
    }
  nbmQo100Answer (line, word, mods, token);
}

void MainWindow::nbmQo100Answer (QString const& line, QString const& word, Qt::KeyboardModifiers mods, QString const& token)
{
  if (line.startsWith (QChar {1}))
    {
      nbmQo100SwitchMode (line.mid (1));
      return;
    }
  QString const mode = m_nbmQo100CompMode;
  if (mode.isEmpty ()) return;
  set_mode (mode, ModeEntry::RetunePolicy::Preserve);
  nbmQo100Lists (nbmQo100ListsWanted ());
  LOG_INFO ("QO-100: risposta in " << mode.toStdString () << " a: " << line.trimmed ().toStdString ());
  doubleClickOnCall2 (line, word, mods, token);
}

// riga sotto la frequenza (dalla coppia crossband): TX, radio e beacon
QString MainWindow::nbmQo100TxLine (qint64 up) const
{
  if (!nbmQo100Enabled () || up <= 0) return {};
  up = nbm::qo100::uplinkOf (qint64 (m_operatingFrequency.rx ()));   // dial TX = ricezione - 8089,5 MHz (senza audio)
  qint64 const radio = up + qint64 (m_config.stations ()->tx_offset (Frequency (up)));
  QString s = tr ("TX %1 · radio %2").arg (mhz3 (up), mhz3 (radio));
  if (nbmQo100SdrRx ())
    s += tr (" · beacon %1").arg (hzSigned (m_nbmQo100Status.value ("driftHz").toDouble ()));
  return s;
}
