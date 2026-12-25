// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (25/12, voce 789, IC8TEM: «aggiungi su prossima versione l'ingresso di stringhe udp per messa a log. questo poi
// deve riguardare una uscita di udp, che è somma dei log, magari sulla udp secondaria (tipicamente la 2333)»).
// Un altro programma manda i suoi QSO (ADIF in chiaro o LoggedADIF di WSJT-X) a una porta di NBMODES: vanno nel log ADIF e
// fra i «gia' lavorati», e ripartono dall'«Uscita ADIF (UDP)», che cosi' porta la somma dei due log. Spento di serie.
// I QSO ricevuti non vanno a QRZ, Club Log, Cloudlog ed eQSL ne' al server UDP principale: di solito ce li manda gia' il
// programma che li ha fatti, e partirebbero due volte. Regole e lettura in widgets/NbmUdpLogIn.hpp.
#include "mainwindow.h"
#include "Configuration.hpp"
#include "Logger.hpp"
#include "models/Bands.hpp"
#include "NbmLogWindow.hpp"
#include "NbmUdpLogIn.hpp"
#include "NbmUdpPorts.hpp"
#include "NbmWideWatch.hpp"

#include <QFile>
#include <QFileInfo>
#include <QHostAddress>
#include <QSettings>
#include <QTimer>
#include <QTextStream>
#include <QUdpSocket>
#include <QApplication>

struct MainWindow::NbmUdpLog
{
  QUdpSocket socket;
  QTimer retry;               // porta occupata: si riprova ogni minuto
  nbm::udplog::Seen file;     // coda del log ADIF
  nbm::udplog::Seen session;  // QSO di questa sessione (anche quelli ancora nel file di riserva)
  QString path;               // log a cui si riferisce «file»
  qint64 size {-1};           // sua dimensione all'ultima lettura
  bool whole {true};          // «file» e' tutto il log, non solo la coda
  bool on {false};
  bool forward {true};
};

namespace
{
  QString const kSource {QStringLiteral ("QSO UDP")};
}

// opzioni, all'avvio e a ogni OK delle Impostazioni
void MainWindow::nbmUdpLogApply ()
{
  bool const on = m_settings->value ("NBM/UdpLogIn", false).toBool ();
  if (!on && !m_nbmUdpLog) return;   // mai acceso: niente socket e niente memoria
  if (!m_nbmUdpLog)
    {
      m_nbmUdpLog = std::make_shared<NbmUdpLog> ();
      m_nbmUdpLog->retry.setInterval (60000);
      connect (&m_nbmUdpLog->retry, &QTimer::timeout, this, &MainWindow::nbmUdpLogApply);
      connect (&m_nbmUdpLog->socket, &QUdpSocket::readyRead, this, &MainWindow::nbmUdpLogRead);
    }
  auto& u = *m_nbmUdpLog;
  u.retry.stop ();
  u.socket.close ();
  u.on = on;
  u.forward = m_settings->value ("NBM/UdpLogForward", true).toBool ();
  if (!on) {nbmNetOk (kSource); LOG_INFO ("QSO via UDP: ingresso spento"); return;}
  auto const port = quint16 (qBound (1024, m_settings->value ("NBM/UdpLogPort", nbm::udplog::kDefaultPort).toInt (), 65535));
  bool const lan = m_settings->value ("NBM/UdpLogLan", false).toBool ();
  // la mia uscita ADIF o il mio server UDP su questa stessa porta: mi rimanderei i miei messaggi
  for (auto const& use : nbmUdpPortsMine ())
    if (use.port == port && nbm::udpports::normHost (use.host) == QLatin1String ("127.0.0.1"))
      {
        nbmNetProblem (kSource, tr ("port %1 is the one NBMODES sends to: choose another one in Settings › Reporting").arg (port));
        return;
      }
  if (!u.socket.bind (lan ? QHostAddress {QHostAddress::AnyIPv4} : QHostAddress {QHostAddress::LocalHost}, port, QUdpSocket::DontShareAddress))
    {
      nbmNetProblem (kSource, tr ("port %1 is used by another program (%2)").arg (port).arg (u.socket.errorString ()));
      u.retry.start ();
      return;
    }
  nbmNetOk (kSource);
  LOG_INFO ("QSO via UDP: ascolto sulla porta " << port << (lan ? ", anche dagli altri PC della rete" : ", solo da questo PC")
            << ", uscita ADIF anche per i QSO ricevuti " << (u.forward ? "si" : "no"));
}

void MainWindow::nbmUdpLogRead ()
{
  if (!m_nbmUdpLog || !m_nbmUdpLog->on) return;
  auto& socket = m_nbmUdpLog->socket;
  // pochi per volta: ogni QSO si scrive su disco, e un'importazione non deve fermare la finestra durante la TX
  for (int budget = 8; budget && socket.hasPendingDatagrams (); --budget)
    {
      QByteArray d;
      d.resize (int (qMax (qint64 (0), socket.pendingDatagramSize ())));
      QHostAddress from;
      auto const n = socket.readDatagram (d.data (), d.size (), &from);
      if (n > 0) nbmUdpLogDatagram (d.left (int (n)), from.toString ());
    }
  if (socket.hasPendingDatagrams ()) QTimer::singleShot (20, this, &MainWindow::nbmUdpLogRead);
}

void MainWindow::nbmUdpLogDatagram (QByteArray const& datagram, QString const& from)
{
  auto& u = *m_nbmUdpLog;
  nbm::udplog::BandOf const bandOf = [this] (double mhz) {
      auto const band = m_config.bands ()->find (Frequency (mhz * 1.e6 + 0.5));
      // «QO-100» e «RS-44» non sono bande ADIF (come in AdifQso.cpp); «OOB» = fuori banda
      return band == QLatin1String {"OOB"} ? QString {} : band == QLatin1String {"QO-100"} ? QStringLiteral ("3cm")
        : band == QLatin1String {"RS-44"} ? QStringLiteral ("70cm") : band;
    };
  auto const r = nbm::udplog::parse (datagram, bandOf);
  if (r.bad) LOG_WARN ("QSO via UDP da " << from.toStdString () << ": " << r.bad << " record scartati (" << r.why.toStdString () << ")");
  for (auto const& q : r.qsos)
    {
      // il log puo' essere cambiato (altra copia di NBMODES, log cancellato): si rilegge la coda solo se la dimensione non torna
      auto const path = m_logBook.path ();
      if (path != u.path || QFileInfo {path}.size () != u.size)
        {
          u.file.clear ();
          u.path = path;
          u.size = QFileInfo {path}.size ();
          QFile f {path};
          if (f.open (QIODevice::ReadOnly))
            {
              qint64 const want = 256 * 1024;
              bool const all = u.whole = f.size () <= want;
              if (!all) f.seek (f.size () - want);
              nbm::udplog::addLog (u.file, f.readAll (), all, bandOf);
            }
        }
      auto const what = q.call + QChar {' '} + q.band + QChar {' '} + q.mode + QChar {' '} + q.on.toString (QStringLiteral ("yyyy-MM-dd hh:mm:ss"));
      // piu' vecchio della coda letta: basta lo stesso nominativo, banda e modo in quel giorno (indice dei lavorati)
      bool const old = !u.whole && u.file.oldest ().isValid () && q.on < u.file.oldest ()
        && m_logBook.worked_before ().call_worked_on_days (q.call, q.mode, q.band, {q.on.date ()});
      if (u.session.has (q) || u.file.has (q) || old)
        {
          LOG_INFO ("QSO via UDP da " << from.toStdString () << ": " << what.toStdString () << " e' gia' nel log");
          continue;
        }
      auto const done = nbmAdifLog (q.call, q.grid, q.band, q.mode, q.record);
      if (done == 2)
        {
          LOG_WARN ("QSO via UDP, riga ADIF da aggiungere a mano: " << q.record.toStdString ());
          nbmNetProblem (kSource, tr ("QSO with %1 is NOT in the log: cannot write to \"%2\"").arg (q.call, path));
          continue;
        }
      u.session.add (q);
      if (done == 0)
        {
          u.file.add (q);
          u.size = QFileInfo {path}.size ();
          showStatusMessage (tr ("QSO with %1 received over UDP and logged (%2 %3)").arg (q.call, q.band, q.mode));
        }
      LOG_INFO ("QSO via UDP da " << from.toStdString () << ": " << what.toStdString () << (done ? " nel file di riserva" : " nel log"));
      nbmWantedQsoLogged (q.call, q.grid);
      if (u.forward) nbmAdifOut (q.record);
      m_nbmUdpLogRefresh = true;
    }
  // la finestra Log e le segnalazioni DX una volta sola, anche per cento QSO
  if (m_nbmUdpLogRefresh)
    {
      m_nbmUdpLogRefresh = false;
      if (!m_nbmUdpLogTimer)
        {
          m_nbmUdpLogTimer = new QTimer {this};
          m_nbmUdpLogTimer->setSingleShot (true);
          m_nbmUdpLogTimer->setInterval (4000);
          connect (m_nbmUdpLogTimer, &QTimer::timeout, this, [this] {
              if (m_nbmLogWindow) m_nbmLogWindow->refreshIfIdle ();
              if (m_nbmWide) m_nbmWide->reclassifyDx ();
            });
        }
      if (!m_nbmUdpLogTimer->isActive ()) m_nbmUdpLogTimer->start ();
    }
}

// QSO fatto con NBMODES: se il programma di log ce lo rimanda non si registra due volte (anche se e' ancora in riserva)
void MainWindow::nbmUdpLogOwn (QByteArray const& adif)
{
  if (!m_nbmUdpLog || !m_nbmUdpLog->on) return;
  for (auto const& q : nbm::udplog::parse (adif).qsos) m_nbmUdpLog->session.add (q);
}

// «Uscita ADIF (UDP)» delle Impostazioni, di serie 127.0.0.1:2333: i miei QSO e quelli ricevuti
void MainWindow::nbmAdifOut (QByteArray const& adif)
{
  if (!m_config.broadcast_to_n1mm () || !m_config.valid_n1mm_info ()) return;
  QUdpSocket sock;
  if (-1 == sock.writeDatagram (adif + " <eor>", QHostAddress {m_config.n1mm_server_name ()}, m_config.n1mm_server_port ()))
    // IC8TEM-Claude (7/12, voce 30): niente popup a ogni QSO, riga Rete del riquadro Stato
    nbmNetProblem (QStringLiteral ("N1MM"), sock.errorString ());
  else nbmNetOk (QStringLiteral ("N1MM"));
}

// NBM_UDPLOG_CHECK=<file> (ctest test_wsjtx_udp_log): pacchetti veri su 127.0.0.1, log della cartella di prova, uscita ADIF
void MainWindow::nbmUdpLogCheck (QString const& file)
{
  struct State {QStringList lines; int errors {0}; QUdpSocket out; QUdpSocket in; QList<QByteArray> got; qint64 size {0};};
  auto st = std::make_shared<State> ();
  auto check = [st] (QString const& what, bool ok) {
      if (!ok) ++st->errors;
      st->lines << (ok ? QStringLiteral ("OK     ") : QStringLiteral ("ERRORE ")) + what;
    };
  auto log = [this] {QFile f {m_logBook.path ()}; return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {};};
  auto drain = [st] {while (st->out.hasPendingDatagrams ()) {QByteArray d (int (st->out.pendingDatagramSize ()), 0); st->out.readDatagram (d.data (), d.size ()); st->got << d;}};
  // nominativo e ora nuovi a ogni prova: il log della cartella di prova resta fra una prova e l'altra
  auto const now = QDateTime::currentDateTimeUtc ();
  auto const call = QStringLiteral ("DK%1Z%2").arg (now.time ().second () % 10)
    .arg (QString {QChar {'A' + now.time ().minute () % 26}} + QChar {'A' + now.time ().hour ()} );
  QByteArray const adif = QStringLiteral ("<call:%1>%2 <mode:3>FT8 <qso_date:8>%3 <time_on:6>%4 <band:3>20m <freq:9>14.075500 <gridsquare:4>JN48")
    .arg (call.size ()).arg (call, now.toString (QStringLiteral ("yyyyMMdd")), now.toString (QStringLiteral ("hhmmss"))).toLatin1 ();
  check (QStringLiteral ("uscita in ascolto"), st->out.bind (QHostAddress {QHostAddress::LocalHost}, 0));
  // una porta libera per l'ingresso
  st->in.bind (QHostAddress {QHostAddress::LocalHost}, 0);
  auto const port = st->in.localPort ();
  st->in.close ();
  m_config.set_n1mm_output (true, QStringLiteral ("127.0.0.1"), st->out.localPort ());
  m_settings->setValue ("NBM/UdpLogIn", true);
  m_settings->setValue ("NBM/UdpLogPort", port);
  m_settings->setValue ("NBM/UdpLogLan", false);
  m_settings->setValue ("NBM/UdpLogForward", true);
  nbmUdpLogApply ();
  check (QStringLiteral ("ingresso in ascolto"), m_nbmUdpLog && m_nbmUdpLog->socket.state () == QAbstractSocket::BoundState);
  auto send = [st, port] (QByteArray const& d) {st->in.writeDatagram (d, QHostAddress {QHostAddress::LocalHost}, port);};
  st->size = log ().size ();
  send (adif + " <eor>");
  QTimer::singleShot (1500, this, [=] {
      drain ();
      check (QStringLiteral ("QSO ricevuto nel log"), log ().contains (adif.left (20)) && log ().size () > st->size);
      check (QStringLiteral ("QSO ricevuto nei lavorati"), m_logBook.worked_before ().call_worked (call, QStringLiteral ("FT8"), QStringLiteral ("20m")));
      check (QStringLiteral ("QSO ricevuto nell'uscita ADIF, una volta"), st->got.size () == 1 && st->got.at (0).contains (call.toLatin1 ()) && st->got.at (0).endsWith (" <eor>"));
      st->size = log ().size ();
      st->got.clear ();
      send (adif + " <eor>");          // di nuovo lo stesso
      send ("roba <call:99>K1ABC");    // rotto
      auto mine = adif;                // un QSO mio, che il programma di log ci rimanda
      mine.replace (call.toLatin1 (), QByteArray (call.toLatin1 ()).replace ("DK", "DL"));
      nbmAdifOut (mine);
      nbmUdpLogOwn (mine);
      send (mine + " <eor>");
      QTimer::singleShot (1500, this, [=] {
          drain ();
          check (QStringLiteral ("doppio, rotto e mio rimandato: log uguale"), log ().size () == st->size);
          check (QStringLiteral ("uscita ADIF: solo il QSO mio"), st->got.size () == 1 && st->got.at (0).contains ("DL"));
          m_config.set_n1mm_output (true, QStringLiteral ("127.0.0.1"), port);
          nbmUdpLogApply ();
          check (QStringLiteral ("stessa porta dell'uscita: ingresso fermo"), m_nbmUdpLog->socket.state () != QAbstractSocket::BoundState);
          m_config.set_n1mm_output (false, QStringLiteral ("127.0.0.1"), 2333);
          m_settings->setValue ("NBM/UdpLogIn", false);
          nbmUdpLogApply ();
          check (QStringLiteral ("spento: porta chiusa"), m_nbmUdpLog->socket.state () != QAbstractSocket::BoundState);
          QFile f {file};
          if (f.open (QIODevice::WriteOnly | QIODevice::Text))
            QTextStream {&f} << st->lines.join (QChar {'\n'}) << "\nerrori: " << st->errors << "\n";
          f.close ();
          QApplication::exit (st->errors ? 1 : 0);
        });
    });
}
