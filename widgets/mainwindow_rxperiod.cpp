// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 97 (IC8TEM, 9/12 sera: «in msk144 e fsk441 se non sto trasmettendo, devi permettere di
// disabilitare la ricezione in uno dei due periodi a scelta dell'utente: nelle aree affollate ci sono problemi di
// ricezione di segnali forti non desiderati»).
//
// Scelta «RX: entrambi i periodi / solo 1° (dispari) / solo 2° (pari)», salvata per modo in NBM/RxPeriod/MSK144 e
// NBM/RxPeriod/FSK441, di serie «entrambi» (nulla cambia). Nel periodo escluso non girano il decoder in tempo reale
// (mskrtd in fastSink), la decodifica automatica dei ping del display MS (nbmPingPick), la decodifica di fine periodo
// di MSHV (periodCompleted); in piu' nbmFastDecodeLine scarta le righe di quel periodo, cosi' nulla arriva ad
// Attivita' di banda, all'auto-sequenza, ad ALL.TXT o a PSK Reporter. Il clic dell'operatore sul display MS decodifica
// lo stesso. Con Abilita TX acceso la scelta non vale (decide la sequenza). Decisione: nbm::rxperiod::shouldDecode.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "widgets/NbmRxPeriod.hpp"
#include "widgets/NbmPingDisplay.hpp"

#include <QComboBox>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>

QString MainWindow::nbmRxPeriodMode () const
{
  if (m_mode != QLatin1String ("MSK144")) return {};
  if (!m_nbmPing) return QStringLiteral ("MSK144");
  auto const ms = m_nbmPing->msMode ();
  return nbm::rxperiod::applies (ms) ? ms : QString {};   // JTMS, ISCAT, JT6M dal display: la scelta non vale
}

int MainWindow::nbmRxPeriodChoice () const
{
  auto const mode = nbmRxPeriodMode ();
  if (mode.isEmpty ()) return nbm::rxperiod::Both;
  return nbm::rxperiod::fromInt (m_settings->value (QStringLiteral ("NBM/RxPeriod/") + mode, 0).toInt ());
}

bool MainWindow::nbmRxPeriodDecodes (int hhmmss, bool manual) const
{
  auto const mode = nbmRxPeriodMode ();
  if (mode.isEmpty ()) return true;
  return nbm::rxperiod::shouldDecode (mode, nbm::rxperiod::fromInt (nbmRxPeriodChoice ()),
                                      nbm::rxperiod::isFirstPeriod (hhmmss, m_TRperiod), m_auto, m_txFirst, manual);
}

bool MainWindow::nbmRxPeriodOk (int hhmmss, bool manual, char const * where, bool sink)
{
  if (nbmRxPeriodDecodes (hhmmss, false)) return true;
  auto const utc = QString::asprintf ("%06d", hhmmss);
  auto const choice = nbm::rxperiod::logName (nbm::rxperiod::fromInt (nbmRxPeriodChoice ()));
  if (manual)
    {
      // clic dell'operatore: il periodo si apre, anche per le righe che arrivano dopo (thread del clic, MSHV)
      if (m_nbmRxManualUtc.size () > 64) m_nbmRxManualUtc.clear ();
      m_nbmRxManualUtc.insert (hhmmss);
      LOG_INFO ("RX periodo escluso (" << choice << ", " << nbmRxPeriodMode () << "): periodo " << utc
                << " decodificato lo stesso, " << where);
      return true;
    }
  if (sink && m_nbmRxManualUtc.contains (hhmmss)) return true;
  auto const key = utc + QLatin1Char ('|') + QLatin1String (where);
  if (!m_nbmRxPeriodLogged.contains (key))
    {
      if (m_nbmRxPeriodLogged.size () > 200) m_nbmRxPeriodLogged.clear ();
      m_nbmRxPeriodLogged.insert (key);
      LOG_INFO ("RX periodo escluso (" << choice << ", " << nbmRxPeriodMode () << ", TX spento): periodo " << utc
                << " saltato, " << where);
    }
  return false;
}

QComboBox * MainWindow::nbmMakeRxPeriodCombo (QWidget * parent)
{
  auto * cb = new QComboBox {parent};
  cb->setObjectName (QStringLiteral ("nbmRxPeriod"));
  cb->addItem (tr ("RX: both periods"), int (nbm::rxperiod::Both));
  cb->addItem (tr ("RX: 1st (odd) only"), int (nbm::rxperiod::FirstOnly));
  cb->addItem (tr ("RX: 2nd (even) only"), int (nbm::rxperiod::SecondOnly));
  cb->setSizeAdjustPolicy (QComboBox::AdjustToContents);
  cb->setFocusPolicy (Qt::NoFocus);
  cb->setToolTip (tr ("MSK144 and FSK441: receive only in one T/R period when not transmitting (crowded areas, strong "
                      "unwanted stations). In the excluded period nothing is decoded and the MS display shows it greyed "
                      "out; a click on the MS display decodes it anyway. With Enable Tx on the sequence decides and the "
                      "other station's period is always received. Saved for each mode."));
  connect (cb, QOverload<int>::of (&QComboBox::activated), this, [this, cb] (int i) {
      auto const mode = nbmRxPeriodMode ();
      if (mode.isEmpty ()) return;
      int const v = cb->itemData (i).toInt ();
      m_settings->setValue (QStringLiteral ("NBM/RxPeriod/") + mode, v);
      m_nbmRxPeriodLogged.clear ();
      LOG_INFO ("RX periodo: " << mode << " " << nbm::rxperiod::logName (nbm::rxperiod::fromInt (v))
                << (m_auto ? " (Abilita TX acceso: decide la sequenza)" : ""));
      nbmSyncRxPeriodCombos ();
    });
  m_nbmRxPeriodCombos << QPointer<QComboBox> {cb};
  // un solo controllo periodico per tutti i combo: visibili solo in MSK144 e FSK441, valore del modo corrente
  if (m_nbmRxPeriodCombos.size () == 1)
    {
      auto * t = new QTimer {this};
      connect (t, &QTimer::timeout, this, [this] {nbmSyncRxPeriodCombos ();});
      t->start (1000);
      // display MS: velo grigio sul periodo escluso
      QTimer::singleShot (0, this, [this] {
          if (m_nbmPing && !m_nbmPing->rxExcluded)
            m_nbmPing->rxExcluded = [this] (QString const& utc) {return !nbmRxPeriodDecodes (utc.left (6).toInt (), false);};
        });
      // prova senza mani (solo --test-mode): NBM_TEST_RXPERIOD=0|1|2 mette MSK144, F Tol 500 e la scelta
      if (QStandardPaths::isTestModeEnabled () && qEnvironmentVariableIsSet ("NBM_TEST_RXPERIOD"))
        QTimer::singleShot (2000, this, [this] {
            if (m_mode != "MSK144") on_actionMSK144_triggered ();
            ui->sbFtol->setValue (500);
            ui->sbTR->setValue (30);   // i WAV di prova sono nominati a :00 e :30
            int const v = qEnvironmentVariableIntValue ("NBM_TEST_RXPERIOD");
            m_settings->setValue (QStringLiteral ("NBM/RxPeriod/MSK144"), v);
            LOG_INFO ("voce 97, prova: MSK144, F Tol " << ui->sbFtol->value () << ", T/R " << m_TRperiod << " s, RX periodo "
                      << nbm::rxperiod::logName (nbm::rxperiod::fromInt (v)));
            nbmSyncRxPeriodCombos ();
          });
    }
  nbmSyncRxPeriodCombos ();
  return cb;
}

void MainWindow::nbmSyncRxPeriodCombos ()
{
  if (m_nbmPing && !m_nbmPing->rxExcluded)
    m_nbmPing->rxExcluded = [this] (QString const& utc) {return !nbmRxPeriodDecodes (utc.left (6).toInt (), false);};
  auto const mode = nbmRxPeriodMode ();
  int const v = nbmRxPeriodChoice ();
  // IC8TEM-Claude (17/12, voce 445, bozzetti approvati da IC8TEM: «Tutto»): nella vista MSHV «RX: periodi» compariva due
  // volte, nella fascia in alto e nella riga sotto Tx1-Tx6. Quello della fascia si nasconde quando la riga sotto Tx1-Tx6
  // e' sullo schermo (il contenitore dove sta adesso, che le viste spostano); nella compatta resta quello della fascia
  bool rowShown {false};
  for (auto const& cb : m_nbmRxPeriodCombos)
    if (cb && !cb->property ("nbmRxPeriodInBar").toBool () && cb->parentWidget () && cb->parentWidget ()->isVisible ())
      rowShown = true;
  for (auto const& cb : m_nbmRxPeriodCombos)
    {
      if (!cb) continue;
      // IC8TEM-Claude (22/12, voce 562): nella fascia della vista 1024 scritte corte. Al 125% in MSK144 mancavano 31 px e «TX
      // 2nd/even» e questa si tagliavano; le scritte intere restano nelle altre viste, la spiegazione nel suggerimento
      bool const shortText = (nbm1024On () && cb->property ("nbmRxPeriodInBar").toBool ())
        || cb->property ("nbmRxPeriodNarrow").toBool ();   // voce 741: colonna dei pulsanti della JTDX
      if (cb->property ("nbmRxPeriodShort").toBool () != shortText)
        {
          cb->setProperty ("nbmRxPeriodShort", shortText);
          cb->setItemText (cb->findData (int (nbm::rxperiod::Both)), shortText ? tr ("RX: both") : tr ("RX: both periods"));
          cb->setItemText (cb->findData (int (nbm::rxperiod::FirstOnly)), shortText ? tr ("RX: 1st") : tr ("RX: 1st (odd) only"));
          cb->setItemText (cb->findData (int (nbm::rxperiod::SecondOnly)), shortText ? tr ("RX: 2nd") : tr ("RX: 2nd (even) only"));
        }
      int const i = cb->findData (v);
      if (i >= 0 && cb->currentIndex () != i) {QSignalBlocker b {cb.data ()}; cb->setCurrentIndex (i);}
      // scelta attiva: sfondo ambra, cosi' si vede che un periodo non si riceve
      auto const css = v != nbm::rxperiod::Both ? QStringLiteral ("QComboBox#nbmRxPeriod {background: #f3c969; color: #1d2a1d; font-weight: 700;}")
                                                : QString {};
      if (cb->styleSheet () != css) cb->setStyleSheet (css);
      bool const want = !mode.isEmpty () && !(rowShown && cb->property ("nbmRxPeriodInBar").toBool ());
      if (cb->isVisibleTo (cb->parentWidget ()) != want) cb->setVisible (want);
    }
}
