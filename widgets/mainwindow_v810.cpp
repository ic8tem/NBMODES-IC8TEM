// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (28/12, voce 810, IC8TEM: «non tollero un comportamento del genere, ho bisogno di una routine che eventualmente
// blocchi questo comportamento, apra un popup di segnalazione dell'accaduto e provveda alla segnalazione - insomma un paracadute
// ulteriore»; IK0NHT: la radio va per conto suo). Quando scatta lo decide NbmRadioGuard.hpp; qui cosa si fa:
//  - la muove il nostro SDR: a quella DLL non si chiede piu' nessun centro, nemmeno al prossimo avvio, e la radio torna dov'era;
//  - non si sa chi la muove: si ferma solo la TX. Riportarla indietro lo decide l'operatore, se no si litiga con chi la comanda;
//  - in tutti e due i casi avviso, riga nel registro e pacchetto per l'assistenza gia' pronto. La mail la manda l'operatore: da
//    sola non parte niente.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Configuration.hpp"
#include "Logger.hpp"
#include "Audio/NbmSdrInput.hpp"
#include "NbmSupportBundle.hpp"

#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>
#include <QtConcurrent/QtConcurrentRun>

#include "NbmPowerEvents.hpp"

extern qint32 g_iptt;          // widgets/mainwindow.cpp: PTT acceso

namespace
{
  QString mhz (qint64 hz) {return QString::number (hz / 1e6, 'f', 6);}
}

void MainWindow::nbmRadioGuardSetup ()
{
  connect (&m_config, &Configuration::transceiver_commanded, this, [this] (qint64 hz, bool tx, qint64 rx) {
      auto const now = nbm::power::uptimeMs ();
      if (tx) m_nbmRadioGuard.commandedTx (now, hz, rx);
      else m_nbmRadioGuard.commanded (now, hz);
    });
  connect (&m_config, &Configuration::transceiver_read, this, &MainWindow::nbmRadioGuardRead);
  if (auto * sdr = qobject_cast<nbm::SdrAudioInput *> (m_soundInput))
    connect (sdr, &nbm::SdrAudioInput::centerAsked, this, [this] (double hz) {
        m_nbmRadioGuard.sdrAsked (nbm::power::uptimeMs (), qRound64 (hz));
      }, Qt::QueuedConnection);
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_GUARD_CHECK"))
    QTimer::singleShot (6000, this, [this] {nbmRadioGuardCheck (qEnvironmentVariable ("NBM_GUARD_CHECK"));});
}

void MainWindow::nbmRadioGuardRead (qint64 hz, bool tx)
{
  if (m_closing || hz <= 0) return;
  auto const e = m_nbmRadioGuard.reading (nbm::power::uptimeMs (), hz, tx || m_transmitting || m_tune || g_iptt == 1);
  if (!e) return;
  // la finestra non sa ancora di questa lettura: rx () e' la frequenza di prima, o quella chiesta che si aspettava
  Frequency const back = m_operatingFrequency.snapshot ().pendingRx && m_nbmGuardAsked ? m_nbmGuardAsked : m_operatingFrequency.rx ();
  QTimer::singleShot (0, this, [this, e, back] {if (!m_closing) nbmRadioGuardAct (e, back);});
}

void MainWindow::nbmRadioGuardAct (nbm::RadioGuard::Event const& e, Frequency back)
{
  bool const sdr = e.kind == nbm::RadioGuard::Kind::SdrMoved;
  // i centri gia' partiti possono spostarla ancora: si torna sempre alla frequenza di prima della prima fuga, ma non all'infinito
  bool returning = false;
  if (sdr && back)
    {
      auto const now = nbm::power::uptimeMs ();
      if (!m_nbmGuardBackTo)
        {
          if (now - m_nbmGuardBackMs > 60000) m_nbmGuardBacks = 0;
          if (++m_nbmGuardBacks <= 3) m_nbmGuardBackTo = back;
          m_nbmGuardBackMs = now;
        }
      else back = m_nbmGuardBackTo;
      returning = m_nbmGuardBackTo;
      m_nbmGuardAway = m_operatingFrequency.rx ();
    }
  LOG_WARN ("PARACADUTE RADIO: la radio si e' spostata da sola da " << e.from << " a " << e.to << " Hz, "
            << (sdr ? "dove NBMODES aveva mandato l'SDR (" + m_nbmSdrDevice.toStdString () + "): non lo sposto piu', TX ferma"
                        + (returning ? " e la radio torna su " + std::to_string (back) + " Hz" : std::string {", la radio resta li'"})
                    : m_nbmGuardIgnore ? std::string {"l'operatore ha scelto di non fermarsi"}
                                       : std::string {"e non so chi la comanda: TX ferma"}));
  if (!sdr && m_nbmGuardIgnore) return;

  if (sdr)
    {
      if (auto * source = qobject_cast<nbm::SdrAudioInput *> (m_soundInput))
        QMetaObject::invokeMethod (source, "holdCenter", Qt::QueuedConnection);
      auto dlls = m_settings->value ("NBM/Sdr/HoldCenterDlls").toStringList ();
      auto const dll = QFileInfo {m_nbmSdrDevice}.completeBaseName ();
      if (!dll.isEmpty () && !dlls.contains (dll, Qt::CaseInsensitive))
        m_settings->setValue ("NBM/Sdr/HoldCenterDlls", dlls << dll);
    }
  // come dopo un guasto (voce 651): la riaccende l'operatore, non l'Aggancio, Wait & Reply o l'Hound
  if (nbmTxOnOrStarting ()) nbmFaultTxHold ();
  else nbmCallArmHalt ();
  nbmMaHuntStop (tr ("the radio moved by itself"));
  if (returning) nbmRadioGuardBack (++m_nbmGuardSeq, 0);

  if (m_nbmRadioGuardBox) return;   // gia' aperto
  auto const what = tr ("The radio moved by itself from %1 to %2 MHz.").arg (mhz (e.from), mhz (e.to));
  auto * box = new QMessageBox (this);
  m_nbmRadioGuardBox = box;
  box->setObjectName (QStringLiteral ("nbmRadioGuardBox"));
  box->setIcon (QMessageBox::Warning);
  box->setWindowModality (Qt::NonModal);
  box->setAttribute (Qt::WA_DeleteOnClose);
  box->setWindowTitle (tr ("The radio moved by itself"));
  box->setText (what);
  box->setInformativeText (
    (returning ? tr ("The SDR driver was moving it. NBMODES has stopped the transmission, no longer moves the SDR and brings the radio back to %1 MHz. "
                     "If the second channel stays silent, turn off dual listening.").arg (mhz (back))
         : sdr ? tr ("The SDR driver was moving it. NBMODES has stopped the transmission and no longer moves the SDR.")
         : tr ("NBMODES did not ask for it, and has stopped the transmission. Check whether another program is controlling the radio."))
    + QStringLiteral ("\n\n")
    + tr ("The support package is being saved in:\n%1\n«Report…» opens an e-mail to IC8TEM: attach the package and send it.")
        .arg (QDir::toNativeSeparators (nbmRadioGuardZip ())));
  auto * report = box->addButton (tr ("Report…"), QMessageBox::ActionRole);
  nbmRadioGuardPackage (report);
  QPushButton * go = returning || !back ? nullptr : box->addButton (tr ("Back to %1 MHz").arg (mhz (back)), QMessageBox::ActionRole);
  QPushButton * ignore = sdr ? nullptr : box->addButton (tr ("Do not stop me again"), QMessageBox::ActionRole);
  if (ignore) ignore->setToolTip (tr ("Until NBMODES is closed"));
  box->setEscapeButton (box->addButton (QMessageBox::Close));
  connect (box, &QMessageBox::buttonClicked, this, [this, report, go, ignore, back, what] (QAbstractButton * b) {
      if (b == report) nbmRadioGuardMail (what);
      else if (go && b == go) requestNominalFrequencyChange (back, FrequencyRequestOrigin::User);
      else if (ignore && b == ignore)
        {
          m_nbmGuardIgnore = true;
          LOG_INFO ("PARACADUTE RADIO: spento dall'operatore fino alla chiusura (resta il blocco dell'SDR)");
        }
    });
  box->show ();
}

// Appena la TX e' giu' la radio torna dov'era; se intanto l'operatore ha scelto un'altra frequenza vale la sua
void MainWindow::nbmRadioGuardBack (unsigned seq, int attempt)
{
  QTimer::singleShot (attempt ? 500 : 1500, this, [this, seq, attempt] {
      if (m_closing || seq != m_nbmGuardSeq) return;   // spostata di nuovo: c'e' un ritorno piu' recente
      Frequency const back = m_nbmGuardBackTo;
      bool const chosen = m_operatingFrequency.rx () != m_nbmGuardAway || m_operatingFrequency.snapshot ().pendingRx;
      if (!chosen && (m_transmitting || g_iptt == 1 || !requestNominalFrequencyChange (back, FrequencyRequestOrigin::User)))
        {
          if (attempt < 20) return nbmRadioGuardBack (seq, attempt + 1);
          LOG_WARN ("PARACADUTE RADIO: la radio non ha accettato il ritorno su " << back << " Hz");
        }
      else if (chosen) LOG_INFO ("PARACADUTE RADIO: intanto e' stata scelta un'altra frequenza, vale quella");
      else LOG_INFO ("PARACADUTE RADIO: radio rimandata su " << back << " Hz");
      m_nbmGuardBackTo = 0;
    });
}

// Lo stesso pacchetto che prepara il cane da guardia della finestra: senza password e senza copia della memoria
QString MainWindow::nbmRadioGuardZip ()
{
  if (m_nbmGuardZip.isEmpty ())
    {
      auto dir = qEnvironmentVariable ("NBM_SUPPORT_BUNDLE_DIR");
      if (dir.isEmpty ())
        dir = QStandardPaths::isTestModeEnabled () ? m_config.temp_dir ().absolutePath () : nbm::support::defaultFolder ();
      m_nbmGuardZip = QDir {dir}.filePath (nbm::support::fileName (QDateTime::currentDateTimeUtc ()));
    }
  return m_nbmGuardZip;
}

void MainWindow::nbmRadioGuardPackage (QPushButton * report)
{
  if (m_nbmGuardZipDone) return;   // uno per sessione
  report->setEnabled (false);      // finche' non c'e' il file da allegare
  m_settings->sync ();
  nbm::support::Inputs in;
  in.iniPath = m_settings->fileName ();
  in.dataDir = QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation);
  in.homeDir = QDir::homePath ();
  in.instance = QCoreApplication::applicationName ();
  in.testMode = QStandardPaths::isTestModeEnabled ();
  in.screens = nbm::support::screensText ();
  auto const zip = nbmRadioGuardZip ();
  // qualche secondo dopo: nel registro ci sono anche il blocco e il ritorno
  QTimer::singleShot (5000, this, [this, in, zip, report = QPointer<QPushButton> {report}] {
      auto * watch = new QFutureWatcher<void> {this};
      connect (watch, &QFutureWatcher<void>::finished, this, [this, watch, report] {
          m_nbmGuardZipDone = true;
          if (report) report->setEnabled (true);
          watch->deleteLater ();
        });
      watch->setFuture (QtConcurrent::run ([in, zip] {
          QString error;
          if (nbm::support::create (zip, in, nbm::support::plan (in), &error)) LOG_INFO ("PARACADUTE RADIO: pacchetto per l'assistenza pronto");
          else LOG_WARN ("PARACADUTE RADIO: pacchetto per l'assistenza non scritto (" << error.toStdString () << ")");
        }));
    });
}

void MainWindow::nbmRadioGuardMail (QString const& what)
{
  QUrl mail {QStringLiteral ("mailto:ic8tem@gmail.com")};
  QUrlQuery q;
  auto const text = [] (QString const& s) {return QString::fromLatin1 (QUrl::toPercentEncoding (s));};
  q.addQueryItem (QStringLiteral ("subject"), text (QStringLiteral ("NBMODES %1: ").arg (QCoreApplication::applicationVersion ()) + tr ("The radio moved by itself")));
  q.addQueryItem (QStringLiteral ("body"), text (what + QStringLiteral ("\r\n\r\n") + tr ("Attach this file: %1").arg (QFileInfo {m_nbmGuardZip}.fileName ())
                                                 + QStringLiteral ("\r\n\r\n") + m_config.my_callsign ()));
  mail.setQuery (q);
  LOG_INFO ("PARACADUTE RADIO: l'operatore apre la mail di segnalazione");
  QDesktopServices::openUrl (QUrl::fromLocalFile (QFileInfo {m_nbmGuardZip}.absolutePath ()));
  if (!QDesktopServices::openUrl (mail))
    nbmRefuse (tr ("No e-mail program: send the package to ic8tem@gmail.com"), 15000);
}

// Prova nel programma vero, senza schermo e con la radio finta: solo con NBM_TEST_GUI
void MainWindow::nbmRadioGuardCheck (QString const& file)
{
  auto lines = std::make_shared<QStringList> ();
  auto errors = std::make_shared<int> (0);
  auto check = [lines, errors] (QString const& what, bool ok) {
      if (!ok) ++*errors;
      lines->append ((ok ? QStringLiteral ("OK     ") : QStringLiteral ("ERRORE ")) + what);
    };
  auto buttons = [this] {return m_nbmRadioGuardBox ? m_nbmRadioGuardBox->buttons ().size () : 0;};
  constexpr Frequency good = 7074000, bad = 7044000;
  // IC8TEM-Claude (29/12): su un PC carico la radio finta ci mette piu' di 5 s a collegarsi e i passi partivano prima. Si
  // comincia quando sta su 7,074 da 2 secondi di fila; dopo 30 s si comincia lo stesso e la prova dice che cosa manca
  auto const steps = [=] {
    QTimer::singleShot (0, this, [=] {
        check (QStringLiteral ("un cambio chiesto da NBMODES non fa scattare niente"), !m_nbmRadioGuardBox && m_operatingFrequency.rx () == good);
        m_nbmSdrDevice = QStringLiteral ("C:/prova/ExtIO_PROVA.dll");
        requestNominalFrequencyChange (bad, FrequencyRequestOrigin::User);   // la DLL sposta la radio
      });
    QTimer::singleShot (2000, this, [=] {
        m_auto = true;
        nbmRadioGuardAct ({nbm::RadioGuard::Kind::SdrMoved, qint64 (good), qint64 (bad)}, good);
        check (QStringLiteral ("SDR: avviso aperto"), m_nbmRadioGuardBox && m_nbmRadioGuardBox->isVisible () && !m_nbmRadioGuardBox->isModal () && buttons () == 2);
        check (QStringLiteral ("SDR: DLL ricordata"), m_settings->value ("NBM/Sdr/HoldCenterDlls").toStringList ().contains (QStringLiteral ("ExtIO_PROVA")));
        check (QStringLiteral ("SDR: TX ferma"), !m_auto && !m_transmitting);
      });
    QTimer::singleShot (10000, this, [=] {
        check (QStringLiteral ("SDR: radio di nuovo su 7,074"), m_operatingFrequency.rx () == good);
        if (m_nbmRadioGuardBox) m_nbmRadioGuardBox->close ();
      });
    QTimer::singleShot (12000, this, [=] {
        m_auto = true;
        requestNominalFrequencyChange (bad, FrequencyRequestOrigin::User);
        nbmRadioGuardAct ({nbm::RadioGuard::Kind::Alone, qint64 (good), qint64 (bad)}, good);
        check (QStringLiteral ("da sola: avviso con le sue scelte e TX ferma"), buttons () == 4 && !m_auto);
      });
    QTimer::singleShot (16000, this, [=] {
        check (QStringLiteral ("da sola: la radio non si tocca"), m_operatingFrequency.rx () == bad);
        if (m_nbmRadioGuardBox)
          for (auto * b : m_nbmRadioGuardBox->buttons ()) if (b->text () == tr ("Do not stop me again")) b->click ();
      });
    QTimer::singleShot (18000, this, [=] {
        nbmRadioGuardAct ({nbm::RadioGuard::Kind::Alone, qint64 (good), qint64 (bad)}, good);
        check (QStringLiteral ("da sola: scelto di non fermarsi, niente avviso"), !m_nbmRadioGuardBox);
        check (QStringLiteral ("pacchetto scritto"), QFileInfo {m_nbmGuardZip}.size () > 0);
        m_settings->remove ("NBM/Sdr/HoldCenterDlls");
        QFile::remove (m_nbmGuardZip);
        QFile out {file};
        if (out.open (QIODevice::WriteOnly | QIODevice::Text)) out.write ((lines->join ('\n') + '\n').toUtf8 ());
        QCoreApplication::exit (*errors ? 1 : 0);
      });
  };
  requestNominalFrequencyChange (good, FrequencyRequestOrigin::User);
  auto * poll = new QTimer {this};
  auto ticks = std::make_shared<int> (0);
  auto still = std::make_shared<int> (0);
  connect (poll, &QTimer::timeout, this, [=] {
      ++*ticks;
      *still = m_config.is_transceiver_online () && m_operatingFrequency.rx () == good ? *still + 1 : 0;
      if (*still < 8 && *ticks < 120)
        {
          if (!*still && !(*ticks % 8)) requestNominalFrequencyChange (good, FrequencyRequestOrigin::User);
          return;
        }
      poll->stop ();
      steps ();
    });
  poll->start (250);
}
