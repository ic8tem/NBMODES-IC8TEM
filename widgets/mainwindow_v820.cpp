// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 820, IC8TEM: «un esecutivo a parte per msk144 che sia simile ad un map65 o al qmap, e che quindi mi
// mostri le decodifiche sulle altre frequenze fuori dalla freq di chiamata»): il doppio clic di MSKMAP porta la radio su quella
// frequenza, in MSK144 (Network/NbmQsyLink.hpp). Mai in trasmissione e mai con Abilita TX acceso: la prossima chiamata partirebbe su
// una frequenza scelta da un altro programma. Qui non si accende mai niente.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Configuration.hpp"
#include "Logger.hpp"
#include "Network/NbmQsyLink.hpp"
#include "Radio.hpp"
#include "models/Bands.hpp"
#include "models/FrequencyList.hpp"
#include "widgets/NbmPingDisplay.hpp"

#include <QCoreApplication>
#include <QFile>
#include <QLocalServer>
#include <QLocalSocket>
#include <QPointer>
#include <QScopedValueRollback>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTimer>
#include <memory>

extern qint32 g_iptt;                 // widgets/mainwindow.cpp: PTT acceso
extern bool keep_msk144_frequency;    // tornando al CQ si torna alla frequenza di chiamata, come col Ctrl+doppio clic
extern bool msk144qsy;
extern bool wait_and_call;            // «Attendi e chiama» e W&P: a TX spenta la accendono da soli alla prima decodifica
extern bool pounce;

QString MainWindow::nbmQsyServerName () const
{
  return nbm::qsylink::serverName (QCoreApplication::applicationName () == QLatin1String ("NBMODES-IC8TEM") ? QString {} : QCoreApplication::applicationName (),
                                   QStandardPaths::isTestModeEnabled ());
}

void MainWindow::nbmQsyServerSetup ()
{
  m_nbmQsyServer = new QLocalServer {this};
  m_nbmQsyServer->setSocketOptions (QLocalServer::UserAccessOption);
  auto const name = nbmQsyServerName ();
#if !defined (Q_OS_WIN)
  QLocalServer::removeServer (name);           // il file di un NBMODES caduto
#endif
  if (!m_nbmQsyServer->listen (name)) LOG_WARN ("MSKMAP: collegamento non aperto (" << m_nbmQsyServer->errorString () << ")");
  connect (m_nbmQsyServer, &QLocalServer::newConnection, this, [this] {
      while (auto * c = m_nbmQsyServer->nextPendingConnection ())
        {
          connect (c, &QLocalSocket::disconnected, c, &QObject::deleteLater);
          auto const obey = [this, c] {
              if (c->bytesAvailable () > 4096) return c->abort ();
              if (!c->canReadLine ()) return;
              auto const o = nbm::qsylink::parse (c->readLine ());
              if (o.heard) return nbmHeardByMskmap (o.hz, o.df, o.db, o.call, o.grid);
              QPointer<QLocalSocket> const alive {c};
              auto const why = o.hz ? nbmQsyFromMskmap (o.hz, o.call, o.grid) : tr ("This frequency is not valid");
              if (!alive) return;              // un avviso aperto dal cambio di modo ha fatto girare gli eventi, e MSKMAP se n'e' andato
              c->write (nbm::qsylink::line ({{"what", "qsy"}, {"ok", why.isEmpty ()}, {"text", why}}));
              c->flush ();
            };
          connect (c, &QLocalSocket::readyRead, this, obey);
          if (c->canReadLine ()) obey ();
        }
    });
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_QSY_CHECK"))
    QTimer::singleShot (6000, this, [this] {nbmQsyCheck (qEnvironmentVariable ("NBM_QSY_CHECK"));});
}

// voce 851 (30/12, IC8TEM: un avviso per «Tutte le stazioni» che MSKMAP sente fuori dalla frequenza): nel posto degli avvisi brevi,
// e resta in Aiuto › Ultimi avvisi. Quella sulla frequenza dell'operatore si decodifica gia' qui
void MainWindow::nbmHeardByMskmap (qint64 hz, int df, int db, QString const& call, QString const& grid)
{
  if (m_closing || !hz || Radio::base_callsign (call) == Radio::base_callsign (m_config.my_callsign ())) return;
  if (m_mode == "MSK144" && qAbs (hz - qint64 (m_operatingFrequency.rx ())) < 500) return;
  auto const text = QStringLiteral ("MSKMAP: %1 %2 MHz, DF %3%4, %5 dB").arg (grid.isEmpty () ? call : call + ' ' + grid)
    .arg (hz / 1e6, 0, 'f', 3).arg (df > 0 ? QStringLiteral ("+") : QString {}).arg (df).arg (db);
  LOG_INFO (text.toStdString ());
  showStatusMessage (text);
}

QString MainWindow::nbmQsyFromMskmap (qint64 hz, QString const& call, QString const& grid)
{
  if (m_closing) return tr ("NBMODES is closing");
  if (m_transmitting || m_tune || g_iptt == 1 || m_auto || ui->autoButton->isChecked () || m_tx_when_ready)
    {
      LOG_INFO ("MSKMAP: " << hz << " Hz non fatto, trasmissione in corso o Abilita TX acceso");
      return tr ("NBMODES is transmitting or has Enable Tx on: turn it off first");
    }
  // chi e' armato per chiamare da solo lo farebbe la', sulla prima stazione sentita: lo spegne l'operatore, non un clic in MSKMAP
  if (pounce || wait_and_call || ui->DX_Call_Button->isChecked () || m_nbmCallArm.armed () || m_nbmHuntOn || m_nbmMaOn)
    {
      LOG_INFO ("MSKMAP: " << hz << " Hz non fatto, una chiamata automatica e' armata");
      return tr ("NBMODES is set to call by itself: turn that off first");
    }
  // come setupMSK144, che pero' lo dice con una finestra da chiudere
  if (SpecOp::EU_VHF < m_specOp && SpecOp::FOX != m_specOp && SpecOp::HOUND != m_specOp) return tr ("MSK144 is not available with the contest chosen in NBMODES");
  if (m_mode != "MSK144") ui->actionMSK144->trigger ();
  if (m_mode != "MSK144") return tr ("NBMODES cannot change mode now");
  if (m_nbmPing && m_nbmPing->msMode () != "MSK144") m_nbmPing->setMode ("MSK144");   // era in FSK441 o in un altro modo MS
  monitor (true);                              // col Monitor spento la frequenza cambia solo a video
  ui->RxFreqSpinBox->setValue (1500);
  if (Frequency (hz) != m_operatingFrequency.rx () || m_operatingFrequency.snapshot ().pendingRx)
    {
      QScopedValueRollback<bool> const keep {keep_msk144_frequency, true};
      QScopedValueRollback<bool> qsy {msk144qsy, true};
      if (!nominalFrequencyChangeAllowed (FrequencyRequestOrigin::User) || !requestNominalFrequencyChange (Frequency (hz), FrequencyRequestOrigin::User))
        {
          LOG_INFO ("MSKMAP: " << hz << " Hz rifiutato dalla radio");
          return tr ("The radio did not accept the frequency");
        }
      qsy.commit ();
    }
  // la frequenza a cui si torna per il CQ: e' quella di chiamata di questa banda, non quella della banda di prima
  auto const * bands = m_config.bands ();
  if (!hasMsk144BaseFrequency () || bands->find (m_msk144basefreq) != bands->find (Frequency (hz)))
    {
      auto const * list = m_config.frequencies ();
      auto const row = list->best_working_frequency (Frequency (hz));
      m_msk144basefreq = row >= 0 ? list->index (row, FrequencyList_v2_101::frequency_column).data (Qt::EditRole).value<Frequency> () : Frequency (hz);
      if (!m_msk144basefreq) m_msk144basefreq = Frequency (hz);
    }
  LOG_INFO ("MSKMAP: radio su " << hz << " Hz" << (call.isEmpty () ? std::string {} : ", DX " + (call + ' ' + grid).toStdString ()));
  // voce 851 (30/12, IC8TEM: «Frequenza e nominativo»): il DX pronto, coi messaggi da Tx1. Abilita TX resta spento: lo accende lui.
  // Senza locatore dal ping, quello di CALL3.TXT
  if (!call.isEmpty ())
    {
      if (ui->dxCallEntry->text () != call) ui->dxCallEntry->setText (call);
      if (!grid.isEmpty () && !ui->dxGridEntry->text ().startsWith (grid)) ui->dxGridEntry->setText (grid);
      lookup ();
      genStdMsgs (m_rpt);
      m_ntx = 1;
      m_QSOProgress = REPLYING;
      ui->txrb1->setChecked (true);
    }
  return {};
}

// Prova nel programma vero, senza schermo e con la radio finta: solo con NBM_TEST_GUI
void MainWindow::nbmQsyCheck (QString const& file)
{
  auto lines = std::make_shared<QStringList> ();
  auto errors = std::make_shared<int> (0);
  auto check = [lines, errors] (QString const& what, bool ok) {
      if (!ok) ++*errors;
      lines->append ((ok ? QStringLiteral ("OK     ") : QStringLiteral ("ERRORE ")) + what);
    };
  constexpr Frequency start = 14074000, wanted = 144362000;
  auto answer = std::make_shared<QByteArray> ();
  auto ask = [this, answer] (QByteArray const& order) {
      answer->clear ();
      auto * s = new QLocalSocket {this};
      connect (s, &QLocalSocket::connected, s, [s, order] {s->write (order);});
      connect (s, &QLocalSocket::readyRead, s, [s, answer] {
          *answer += s->readAll ();
          if (answer->endsWith ('\n')) s->disconnectFromServer ();
        });
      connect (s, &QLocalSocket::disconnected, s, &QObject::deleteLater);
      s->connectToServer (nbmQsyServerName ());
    };
  auto const order = [] (double hz) {return nbm::qsylink::line ({{"cmd", "qsy"}, {"hz", hz}});};
  auto const ok = [answer] {return QJsonDocument::fromJson (*answer).object ()["ok"].toBool ();};
  auto const steps = [=] {
      ask ("non e' una richiesta\n");
      QTimer::singleShot (1500, this, [=] {
          check (QStringLiteral ("una riga sbagliata si rifiuta"), !answer->isEmpty () && !ok () && m_operatingFrequency.rx () == start);
          ask (nbm::qsylink::line ({{"cmd", "qsy"}, {"hz", double (wanted)}, {"call", "I1ABC"}, {"grid", "JN45"}}));
        });
      QTimer::singleShot (6000, this, [=] {
          // voce 851: nominativo e locatore scritti, Tx1 pronto, TX spenta
          check (QStringLiteral ("il DX e' scritto: ") + ui->dxCallEntry->text () + ' ' + ui->dxGridEntry->text () + ", " + ui->tx1->text (),
                 ui->dxCallEntry->text () == "I1ABC" && ui->dxGridEntry->text ().startsWith ("JN45") && ui->tx1->text ().contains ("I1ABC")
                 && ui->txrb1->isChecked () && m_ntx == 1 && !m_auto && !ui->autoButton->isChecked () && !m_transmitting);
          nbmHeardByMskmap (wanted, 0, 3, "I2DEF", "JN45");
          bool const quiet = !statusBar ()->currentMessage ().contains ("I2DEF");
          nbmHeardByMskmap (wanted + 8000, -120, 3, "I2DEF", "JN45");
          check (QStringLiteral ("l'avviso c'e' solo per le altre frequenze: ") + statusBar ()->currentMessage (),
                 quiet && statusBar ()->currentMessage () == "MSKMAP: I2DEF JN45 144.370 MHz, DF -120, 3 dB");
          check (QStringLiteral ("radio su 144,362 in MSK144"), ok () && m_mode == "MSK144" && m_operatingFrequency.rx () == wanted);
          check (QStringLiteral ("Abilita TX resta spento"), !m_auto && !m_transmitting && !m_tune && g_iptt != 1);
          check (QStringLiteral ("il CQ torna sulla chiamata dei 2 m, non sui 20 m: %1").arg (m_msk144basefreq), m_msk144basefreq / 1000000 == 144);
          pounce = true;                       // W&P armato: ad Abilita TX spento la accenderebbe lui
          ask (order (144370000.));
        });
      QTimer::singleShot (7500, this, [=] {
          check (QStringLiteral ("con W&P armato la radio non si sposta"), !answer->isEmpty () && !ok () && m_operatingFrequency.rx () == wanted);
          pounce = false;
          wait_and_call = true;
          ask (order (144370000.));
        });
      QTimer::singleShot (9000, this, [=] {
          check (QStringLiteral ("nemmeno con Attendi e chiama"), !answer->isEmpty () && !ok () && m_operatingFrequency.rx () == wanted);
          wait_and_call = false;
          // nello stesso istante: senza messaggi da mandare NBMODES spegne Abilita TX da solo dopo un attimo
          m_auto = true;
          auto const why = nbmQsyFromMskmap (144370000);
          m_auto = false;
          ui->autoButton->setChecked (true);
          auto const why2 = nbmQsyFromMskmap (144370000);
          ui->autoButton->setChecked (false);
          check (QStringLiteral ("con Abilita TX acceso la radio non si sposta: ") + why, !why.isEmpty () && why2 == why && m_operatingFrequency.rx () == wanted);
        });
      QTimer::singleShot (10500, this, [=] {
          check (QStringLiteral ("e non si sposta nemmeno dopo"), m_operatingFrequency.rx () == wanted && !m_auto && !m_transmitting);
          ask (order (wanted));
        });
      QTimer::singleShot (12500, this, [=] {
          check (QStringLiteral ("gia' sulla frequenza: va bene lo stesso"), ok () && m_operatingFrequency.rx () == wanted);
          QFile out {file};
          if (out.open (QIODevice::WriteOnly | QIODevice::Text)) out.write ((lines->join ('\n') + '\n').toUtf8 ());
          QCoreApplication::exit (*errors ? 1 : 0);
        });
    };
  // come nella voce 810: si comincia quando la radio finta e' collegata e ferma da due secondi
  requestNominalFrequencyChange (start, FrequencyRequestOrigin::User);
  auto * poll = new QTimer {this};
  auto ticks = std::make_shared<int> (0), still = std::make_shared<int> (0);
  connect (poll, &QTimer::timeout, this, [=] {
      ++*ticks;
      *still = m_config.is_transceiver_online () && m_operatingFrequency.rx () == start ? *still + 1 : 0;
      if (*still < 8 && *ticks < 120)
        {
          if (!*still && !(*ticks % 8)) requestNominalFrequencyChange (start, FrequencyRequestOrigin::User);
          return;
        }
      poll->stop ();
      steps ();
    });
  poll->start (250);
}
