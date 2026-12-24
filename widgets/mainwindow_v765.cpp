// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (24/12, voce 765): uno spot che dice FT4 preso mentre si e' in FT8 (o il contrario). Nella tabella del DX
// cluster, dove stanno anche i POTA, il doppio clic spostava solo la frequenza e accendeva Abilita TX: si chiamava in FT8 sul
// segmento FT4. La finestra Telnet spostava anche lei solo la frequenza. Ora frequenza e modo cambiano insieme per la strada
// di nbmDxTune (mainwindow_v748.cpp). Le regole sono in NbmFt4Alert.hpp (test_nbm_ft4_alert); in fondo la prova nel programma.
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QMouseEvent>
#include <QTableWidget>
#include <QTimer>

#include "Logger.hpp"
#include "Configuration.hpp"
#include "RigFrequencyChangePolicy.hpp"
#include "NbmCheckReport.hpp"
#include "NbmCluster.hpp"
#include "NbmFt4Alert.hpp"
#include "NbmPota.hpp"
#include "NbmTelnetWindow.hpp"

// Mai la TX: dopo il cambio di modo la accende l'operatore, i messaggi sono gia' quelli del DX nuovo
bool MainWindow::nbmSpotOtherMode (QString const& source, double kHz, QString const& dx, QString const& grid, QString const& mode)
{
  if (nbm::ft4alert::take (mode, m_mode) != nbm::ft4alert::Take::ChangeMode) return false;
  if (m_config.rig_listen_only ()) return false;   // la radio la comanda un altro NBMODES: anche il modo resta il suo
  double dial = 0;
  int audio = 0;
  nbmClusterDial (kHz, mode == QLatin1String ("FT4") ? "FT4" : "FT8", dial, audio);
  nbmDxTune (source, dial, audio, dx, mode, grid);
  return true;
}

// IC8TEM-Claude (24/12, voce 766): spot FT8 o FT4 nel modo gia' giusto. La radio andava sulla frequenza dello spot (14081,2) e
// il DX finiva a 0 Hz audio, dove non si decodifica. Ora dial di lavoro e nota RX sul DX, come cambiando modo. La nota TX non
// si tocca. In Fox/Hound dial e note hanno le loro regole: li', e negli altri modi, resta tutto come prima
auto MainWindow::nbmSpotDial (double kHz, QString const& mode, int& audio) const -> Frequency
{
  audio = 0;
  if (mode != m_mode || (mode != QLatin1String ("FT8") && mode != QLatin1String ("FT4"))
      || m_specOp == SpecOp::FOX || m_specOp == SpecOp::HOUND) return Frequency (qRound64 (kHz * 1000.0));
  double dial = 0;
  nbmClusterDial (kHz, mode == QLatin1String ("FT4") ? "FT4" : "FT8", dial, audio);
  return Frequency (qRound64 (dial));
}

// Il doppio clic e' arrivato prima della conferma del CAT. La TX si accende solo a radio arrivata, come sempre. Si lascia
// perdere se intanto cambiano frequenza, modo o nominativo, se parte altro, con Halt TX, o dopo 5 s senza conferma
void MainWindow::nbmSpotCallWhenTuned (Frequency dial, QString const& dx, std::function<void ()> call)
{
  nbmSpotCallCancel ();
  auto * timer = new QTimer {this};
  timer->setObjectName (QStringLiteral ("nbmSpotCallWait"));
  auto const mode = m_mode;
  auto const since = QDateTime::currentMSecsSinceEpoch ();
  connect (timer, &QTimer::timeout, this, [this, dial, dx, call, mode, since, timer] {
      auto const drop = [&] (char const * why) {
          LOG_INFO ("DX cluster: chiamata a " << dx << " lasciata: " << why);
          nbmSpotCallCancel ();
        };
      if (m_operatingFrequency.rx () != dial || m_mode != mode || ui->dxCallEntry->text () != dx) return drop ("frequenza, modo o DX cambiati");
      if (m_auto || RigFrequencyChangePolicy::nominal_qsy_locked (rigFrequencyActivity ())) return drop ("TX o Tune accesi nel frattempo");
      if (!m_operatingFrequency.snapshot ().pendingRx)
        {
          LOG_INFO ("DX cluster: radio arrivata, chiamo " << dx);
          auto const go = call;   // cancel toglie il timer, e con lui questa funzione
          nbmSpotCallCancel ();
          go ();
          return;
        }
      if (QDateTime::currentMSecsSinceEpoch () - since > 5000) drop ("la radio non ha confermato la frequenza in 5 s");
    });
  timer->start (50);
}

void MainWindow::nbmSpotCallCancel ()
{
  if (auto * timer = findChild<QTimer *> (QStringLiteral ("nbmSpotCallWait"), Qt::FindDirectChildrenOnly))
    {
      timer->stop ();
      timer->setObjectName (QString {});
      timer->deleteLater ();
    }
}

bool MainWindow::nbmSpotSettling () const
{
  auto const f = m_operatingFrequency.snapshot ();
  return f.pendingRx || f.pendingTx || findChild<QTimer *> (QStringLiteral ("nbmSpotCallWait"), Qt::FindDirectChildrenOnly);
}

// NBM_SPOT_CHECK=<file> (ctest test_wsjtx_spot_mode): spot finti nella tabella del cluster, clic veri. Scrive OK/ERRORE nel
// file ed esce con 1 se c'e' un errore. Con NBM_TEST_NO_TX la TX non parte; se Abilita TX si accende si legge subito dopo il clic
void MainWindow::nbmSpotCheck (QString const& file)
{
  struct State {QStringList lines; int errors {0}; bool tx {false}; int txNote {0};};
  auto st = std::make_shared<State> ();
  auto now = [this, st] {
      return QStringLiteral ("modo %1, %2 Hz, nota %3 (TX %8), DX «%4» %5, Abilita TX %6, Tx1 «%7»").arg (m_mode)
        .arg (qint64 (displayedDialFrequency ())).arg (ui->RxFreqSpinBox->value ()).arg (ui->dxCallEntry->text (), ui->dxGridEntry->text (),
             st->tx ? QStringLiteral ("acceso dal clic") : QStringLiteral ("spento"), ui->tx1->text ()).arg (ui->TxFreqSpinBox->value ());
    };
  auto check = [st, now] (QString const& what, bool ok) {
      if (!ok) ++st->errors;
      st->lines << (ok ? QStringLiteral ("OK     ") : QStringLiteral ("ERRORE ")) + what + QStringLiteral (": ") + now ();
    };
  auto at = [this] (char const * mode, qint64 dial, char const * dx) {
      return m_mode == QLatin1String (mode) && qint64 (displayedDialFrequency ()) == dial && ui->dxCallEntry->text () == QLatin1String (dx);
    };
  auto spot = [this] (char const * dx, double kHz, char const * comment, char const * grid) {
      nbm::ClusterSpot s;
      s.utc = QDateTime::currentDateTimeUtc ();
      s.kHz = kHz;
      s.dx = QString::fromLatin1 (dx);
      s.grid = QString::fromLatin1 (grid);
      s.comment = QString::fromLatin1 (comment);
      s.spotter = QStringLiteral ("IZ0AAA");
      return s;
    };
  // clic vero sulla riga: premi e rilascia; il doppio clic arriva 250 ms dopo, come da un mouse
  auto send = [this, st, check] (char const * dx, QList<QEvent::Type> const& types) {
      auto * t = m_nbmClusterWin ? m_nbmClusterWin->findChild<QTableWidget *> ("nbmClusterTable") : nullptr;
      for (int r = 0; t && r < t->rowCount (); ++r)
        if (t->item (r, 2)->text () == QLatin1String (dx))
          {
            t->scrollToItem (t->item (r, 2));
            QPoint const c = t->visualItemRect (t->item (r, 2)).center ();
            for (auto type : types)
              {
                QMouseEvent e {type, c, t->viewport ()->mapToGlobal (c), Qt::LeftButton,
                               type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton, Qt::NoModifier};
                QCoreApplication::sendEvent (t->viewport (), &e);
              }
            return;
          }
      check (QStringLiteral ("riga di %1 nella tabella").arg (dx), false);
    };
  auto click = [this, st, send] (char const * dx) {
      st->tx = false;
      st->txNote = ui->TxFreqSpinBox->value ();
      send (dx, {QEvent::MouseButtonPress, QEvent::MouseButtonRelease});
    };
  auto twice = [this, click, send] (char const * dx) {
      click (dx);
      QTimer::singleShot (250, this, [send, dx] {send (dx, {QEvent::MouseButtonDblClick, QEvent::MouseButtonRelease});});
    };
  // il doppio clic intero subito, con la radio che non ha certo ancora risposto
  auto fast = [click, send] (char const * dx) {
      click (dx);
      send (dx, {QEvent::MouseButtonDblClick, QEvent::MouseButtonRelease});
    };
  // Abilita TX acceso anche per un momento: poi la prova senza TX lo spegne da sola
  connect (ui->autoButton, &QPushButton::toggled, this, [st] (bool on) {st->tx = st->tx || on;});
  // voce 766: la nota RX giusta e la nota TX ferma dov'era prima del clic
  auto notes = [this, st] (int rx) {return ui->RxFreqSpinBox->value () == rx && ui->TxFreqSpinBox->value () == st->txNote;};
  auto quiet = [this] {if (m_auto) auto_tx_mode (false);};
  QList<std::function<void ()>> steps;
  steps << [this] {
        nbmDropAlerts (true);
        m_settings->setValue ("NBM/Cluster/Bands", QStringList {"HF", "6m"});
        m_settings->setValue ("NBM/Cluster/Modes", QStringList {"FT8", "MSK144", "Q65", "CW/SSB"});
        m_settings->setValue ("NBM/Cluster/OnlyNew", false);
        m_settings->setValue ("NBM/Cluster/Pota", true);
        QTimer::singleShot (0, this, [this] {ui->actionFT8->trigger ();});
      }
        << [this] {requestNominalFrequencyChange (Frequency (14074000), FrequencyRequestOrigin::User);}
        << [=] {
        nbmClusterWindow ();
        nbmTelnetWindow ();
        for (auto const& s : {spot ("3Y0J", 14081.2, "FT4 -10 dB", "JD15"), spot ("VP8LP", 14074.9, "FT8 -12 dB", "GD18"),
                              spot ("P5DX", 14075.3, "FT8 -15 dB", ""), spot ("ZL9A", 50319.5, "FT4", ""), spot ("KH8Q", 50305.0, "Q65-30A", ""),
                              spot ("T31EU", 14020.0, "CW", ""),
                              // voce 766
                              spot ("VK0AI", 14074.0, "FT8", ""), spot ("FT4GL", 28075.8, "FT8", ""), spot ("TX5S", 18091.2, "FT8", ""),
                              spot ("CY9C", 18091.7, "FT8", ""), spot ("ZS8Z", 21085.5, "FT8", ""), spot ("9U4WX", 21088.0, "FT8", ""), spot ("BS7H", 50280.7, "MSK144", "")})
          Q_EMIT m_nbmCluster->spot (s);
        if (auto * feed = m_nbmClusterWin->findChild<nbm::PotaFeed *> ("nbmPotaFeed"))
          {
            nbm::pota::Spot p;
            p.spot = spot ("K4SWL", 7048.7, "US-0001", "EM85");
            p.mode = QStringLiteral ("FT4");
            Q_EMIT feed->spots ({p});
          }
        nbmClusterRefresh ();
      }
        << [=] {check (QStringLiteral ("partenza"), m_mode == "FT8" && qint64 (displayedDialFrequency ()) == 14074000); twice ("3Y0J");}
        << [] {}
        << [=] {
        check (QStringLiteral ("FT8, doppio clic su FT4: modo e frequenza insieme, niente TX"), at ("FT4", 14080000, "3Y0J") && !st->tx
               && ui->RxFreqSpinBox->value () == 1200 && ui->dxGridEntry->text () == "JD15" && ui->tx1->text ().contains ("3Y0J"));
        twice ("3Y0J");
      }
        << [] {}
        << [=] {
        check (QStringLiteral ("gia' in FT4, doppio clic su FT4: dial di lavoro, nota sul DX e chiamata"), at ("FT4", 14080000, "3Y0J") && notes (1200) && st->tx && ui->txrb1->isChecked ());
        quiet ();
        twice ("VP8LP");
      }
        << [] {}
        << [=] {
        check (QStringLiteral ("FT4, doppio clic su FT8: modo e frequenza insieme, niente TX"), at ("FT8", 14074000, "VP8LP") && !st->tx
               && ui->RxFreqSpinBox->value () == 900 && ui->tx1->text ().contains ("VP8LP"));
        twice ("P5DX");
      }
        << [] {}
        << [=] {
        check (QStringLiteral ("gia' in FT8, doppio clic su FT8: dial di lavoro, nota sul DX e chiamata"), at ("FT8", 14074000, "P5DX") && notes (1300) && st->tx && ui->txrb1->isChecked ());
        quiet ();
        click ("FT4GL");
      }
        << [=] {
        check (QStringLiteral ("FT8, un clic su un'altra banda: dial di lavoro e nota sul DX"), at ("FT8", 28074000, "FT4GL") && notes (1800) && !st->tx);
        click ("VK0AI");
      }
        << [=] {
        check (QStringLiteral ("spot con la sola dial: la nota resta com'era"), at ("FT8", 14074000, "VK0AI") && notes (1800));
        click ("TX5S");
      }
        << [=] {
        check (QStringLiteral ("fuori dalle frequenze di lavoro: dial al kHz sotto, DX udibile"), at ("FT8", 18090000, "TX5S") && notes (1200));
        click ("CY9C");
      }
        << [=] {
        check (QStringLiteral ("fuori lista ma gia' in banda audio: la radio non si muove"), at ("FT8", 18090000, "CY9C") && notes (1700));
        click ("ZS8Z");
      }
        << [=] {
        check (QStringLiteral ("fuori lista a mezzo kHz: udibile, sia dial sia segnale"), at ("FT8", 21085000, "ZS8Z") && notes (500));
        click ("9U4WX");
      }
        << [=] {
        check (QStringLiteral ("fuori lista a kHz tondo: e' una dial, come prima"), at ("FT8", 21088000, "9U4WX") && notes (500));
        m_specOp = SpecOp::HOUND;
        click ("P5DX");
        m_specOp = SpecOp::NONE;
      }
        << [=] {
        check (QStringLiteral ("Hound: come prima, le note non si toccano"), at ("FT8", 14075300, "P5DX") && notes (500));
        if (auto * w = findChild<nbm::TelnetWindow *> ()) Q_EMIT w->spotActivated (spot ("VP8LP", 14074.9, "FT8", "GD18"));
      }
        << [=] {
        check (QStringLiteral ("Telnet, gia' in FT8: dial di lavoro e nota sul DX"), at ("FT8", 14074000, "VP8LP") && notes (900) && !m_auto);
        fast ("FT4GL");
      }
        << [=] {
        check (QStringLiteral ("doppio clic con la radio ancora in viaggio: si chiama appena arriva"), at ("FT8", 28074000, "FT4GL") && notes (1800) && st->tx);
        quiet ();
        click ("P5DX");
        nbmClusterRefresh ();   // uno spot nuovo fra i due clic
        QTimer::singleShot (100, this, [send] {send ("P5DX", {QEvent::MouseButtonDblClick, QEvent::MouseButtonRelease});});
      }
        << [=] {
        check (QStringLiteral ("tabella rifatta fra i due clic: il doppio clic resta"), at ("FT8", 14074000, "P5DX") && st->tx);
        quiet ();
        fast ("FT4GL");
        on_stopTxButton_clicked ();
      }
        << [=] {
        check (QStringLiteral ("Halt TX mentre si aspetta la radio: niente chiamata"), at ("FT8", 28074000, "FT4GL") && !st->tx);
        fast ("P5DX");
        ui->dxCallEntry->setText (QStringLiteral ("K1ABC"));
      }
        << [=] {
        check (QStringLiteral ("altro DX mentre si aspetta la radio: niente chiamata"), at ("FT8", 14074000, "K1ABC") && !st->tx);
        click ("ZL9A");
      }
        << [] {}
        << [=] {
        check (QStringLiteral ("FT8, un clic su FT4: modo e frequenza insieme, niente TX"), at ("FT4", 50318000, "ZL9A") && !st->tx
               && ui->RxFreqSpinBox->value () == 1500);
        twice ("KH8Q");
      }
        << [=] {
        check (QStringLiteral ("FT4, doppio clic su Q65: solo la frequenza, niente TX nel modo sbagliato"), at ("FT4", 50305000, "KH8Q") && !st->tx);
        quiet ();
        twice ("T31EU");
      }
        << [=] {
        check (QStringLiteral ("doppio clic su CW: solo la frequenza, niente TX, come prima"), at ("FT4", 14020000, "T31EU") && !st->tx);
        QTimer::singleShot (0, this, [this] {ui->actionFT8->trigger ();});
      }
        << [=] {twice ("K4SWL");}
        << [] {}
        << [=] {
        check (QStringLiteral ("FT8, doppio clic su un POTA in FT4: modo cambiato, niente TX"), m_mode == "FT4" && ui->dxCallEntry->text () == "K4SWL" && !st->tx);
        nbmTelnetWindow ();
      }
        << [=] {
        st->tx = false;
        if (auto * w = findChild<nbm::TelnetWindow *> ()) Q_EMIT w->spotActivated (spot ("VP8LP", 14074.9, "FT8", "GD18"));
      }
        << [] {}
        << [=] {
        check (QStringLiteral ("Telnet, FT4 e spot FT8: modo e frequenza insieme, niente TX"), at ("FT8", 14074000, "VP8LP") && !st->tx
               && ui->dxGridEntry->text () == "GD18");
        // Abilita TX acceso su un'altra stazione: si spegne prima di cambiare modo
        m_auto = true;
        click ("ZL9A");
      }
        << [] {}
        << [=] {check (QStringLiteral ("con Abilita TX acceso: si spegne e si va"), at ("FT4", 50318000, "ZL9A") && !st->tx && !m_auto);};
  steps << [this] {QTimer::singleShot (0, this, [this] {ui->actionMSK144->trigger ();});}
        << [] {}
        << [=] {twice ("BS7H");}
        << [=] {
        check (QStringLiteral ("MSK144, doppio clic su MSK144: come prima"), at ("MSK144", 50280700, "BS7H") && st->tx && ui->RxFreqSpinBox->value () == 1500);
        quiet ();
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
      if (i < steps.size ())
        {
          steps[i] ();
          QTimer::singleShot (1000, this, [next, i] {(*next) (i + 1);});
          return;
        }
      nbm::writeCheckReport (file, st->lines, st->errors);
      LOG_INFO ("Prova voce 765 scritta in " << file.toStdString ());
      QCoreApplication::exit (st->errors ? 1 : 0);
    };
  (*next) (0);
}
