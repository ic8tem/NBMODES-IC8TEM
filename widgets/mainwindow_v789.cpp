// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (25/12, voce 789, IC8TEM: «aggiungi su prossima versione l'ingresso di stringhe udp per messa a log. questo poi
// deve riguardare una uscita di udp, che è somma dei log, magari sulla udp secondaria (tipicamente la 2333)»).
// Un altro programma manda i suoi QSO (ADIF in chiaro o LoggedADIF di WSJT-X) a una porta di NBMODES: vanno nel log ADIF e
// fra i «gia' lavorati», e ripartono dall'«Uscita ADIF (UDP)», che cosi' porta la somma dei due log. Spento di serie.
// I QSO ricevuti non vanno al server UDP principale; a QRZ, Club Log, Cloudlog ed eQSL solo con la casella accesa (IC8TEM, 25/12:
// «Casella, spenta di serie»): di solito ce li manda gia' il programma che li ha fatti, e partirebbero due volte. Regole e lettura in widgets/NbmUdpLogIn.hpp.
#include "mainwindow.h"
#include "Configuration.hpp"
#include "Logger.hpp"
#include "models/Bands.hpp"
#include "Network/Cloudlog.hpp"
#include "Network/eqsl.h"
#include "NbmLogUpload.hpp"
#include "NbmLogWindow.hpp"
#include "NbmUdpLogIn.hpp"
#include "NbmUdpPorts.hpp"
#include "NbmWavelogQueue.hpp"
#include "NbmWideWatch.hpp"

#include <QFile>
#include <QFileInfo>
#include <QHostAddress>
#include <QSettings>
#include <QTimer>
#include <QTextStream>
#include <QUdpSocket>
#include <QApplication>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>

#include <deque>
#include <memory>

struct MainWindow::NbmUdpLog
{
  // risultato della lettura del log, fatta in un altro thread
  struct Read
  {
    nbm::udplog::Seen seen;
    qint64 size {0};
    bool ok {false};
  };
  struct Waiting
  {
    nbm::udplog::Qso qso;
    QString from;
  };
  QUdpSocket socket;
  QTimer retry;                 // porta occupata o in conflitto: si riprova ogni minuto
  QTimer work;                  // pochi QSO per giro: ogni QSO si scrive su disco, la finestra non deve fermarsi in TX
  std::deque<Waiting> queue;    // ricevuti, ancora da registrare
  nbm::udplog::Seen file;       // tutto il log ADIF
  nbm::udplog::Seen session;    // QSO finiti nel file di riserva: non sono ancora nel log
  QString path;                 // log a cui si riferisce «file»
  qint64 size {-1};             // fin dove e' letto; -1 = da leggere
  bool reading {false};
  bool on {false};
  bool forward {true};
  bool upload {false};
  quint16 port {0};
  bool lan {false};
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
      m_nbmUdpLog->work.setInterval (50);
      connect (&m_nbmUdpLog->retry, &QTimer::timeout, this, &MainWindow::nbmUdpLogApply);
      connect (&m_nbmUdpLog->work, &QTimer::timeout, this, [this] {nbmUdpLogWork (3);});
      connect (&m_nbmUdpLog->socket, &QUdpSocket::readyRead, this, &MainWindow::nbmUdpLogRead);
    }
  auto& u = *m_nbmUdpLog;
  u.retry.stop ();
  u.forward = m_settings->value ("NBM/UdpLogForward", true).toBool ();
  u.upload = m_settings->value ("NBM/UdpLogUpload", false).toBool ();
  auto const port = quint16 (qBound (1024, m_settings->value ("NBM/UdpLogPort", nbm::udplog::kDefaultPort).toInt (), 65535));
  bool const lan = m_settings->value ("NBM/UdpLogLan", false).toBool ();
  if (!on)
    {
      if (u.on) LOG_INFO ("QSO via UDP: ingresso spento");
      u.on = false;
      u.socket.close ();
      nbmNetOk (kSource);
      return;
    }
  u.on = true;
  // la mia uscita ADIF o il mio server UDP su questa stessa porta: mi rimanderei i miei messaggi
  for (auto const& use : nbmUdpPortsMine ())
    if (use.port == port && nbm::udpports::normHost (use.host) == QLatin1String ("127.0.0.1"))
      {
        u.socket.close ();
        nbmNetProblem (kSource, tr ("port %1 is the one NBMODES sends to: choose another one in Settings › Reporting").arg (port));
        u.retry.start ();   // la porta dell'uscita puo' cambiare senza passare di qui (voce 495)
        return;
      }
  if (u.socket.state () == QAbstractSocket::BoundState && u.port == port && u.lan == lan) return;   // niente di cambiato
  u.socket.close ();
  if (!u.socket.bind (lan ? QHostAddress {QHostAddress::AnyIPv4} : QHostAddress {QHostAddress::LocalHost}, port, QUdpSocket::DontShareAddress))
    {
      nbmNetProblem (kSource, tr ("port %1 is used by another program (%2)").arg (port).arg (u.socket.errorString ()));
      u.retry.start ();
      return;
    }
  u.port = port;
  u.lan = lan;
  u.socket.setSocketOption (QAbstractSocket::ReceiveBufferSizeSocketOption, 1 << 20);   // tanti QSO di fila, uno per pacchetto
  nbmNetOk (kSource);
  LOG_INFO ("QSO via UDP: ascolto sulla porta " << port << (lan ? ", anche dagli altri PC della rete" : ", solo da questo PC")
            << ", uscita ADIF anche per i QSO ricevuti " << (u.forward ? "si" : "no")
            << ", invio ai log in rete " << (u.upload ? "si" : "no"));
}

void MainWindow::nbmUdpLogRead ()
{
  if (!m_nbmUdpLog || !m_nbmUdpLog->on) return;
  auto& u = *m_nbmUdpLog;
  while (u.socket.hasPendingDatagrams ())
    {
      QByteArray d;
      d.resize (int (qMax (qint64 (0), u.socket.pendingDatagramSize ())));
      QHostAddress from;
      auto const n = u.socket.readDatagram (d.data (), d.size (), &from);
      if (n < 0) break;
      auto const r = nbm::udplog::parse (d.left (int (n)), [this] (double mhz) {
          auto const band = m_config.bands ()->find (Frequency (mhz * 1.e6 + 0.5));
          // «QO-100» e «RS-44» non sono bande ADIF (come in AdifQso.cpp); «OOB» = fuori banda
          return band == QLatin1String {"OOB"} ? QString {} : band == QLatin1String {"QO-100"} ? QStringLiteral ("3cm")
            : band == QLatin1String {"RS-44"} ? QStringLiteral ("70cm") : band;
        });
      if (r.bad) LOG_WARN ("QSO via UDP da " << from.toString ().toStdString () << ": " << r.bad << " record scartati ("
                           << r.why.toStdString () << ")");
      for (auto const& q : r.qsos) u.queue.push_back ({q, from.toString ()});
    }
  if (!u.queue.empty () && !u.work.isActive ()) {nbmUdpLogWork (3); if (!u.queue.empty ()) u.work.start ();}
}

// «file» e' aggiornato? Altrimenti fa partire la lettura. Aggiunte in fondo (i miei QSO, un'altra copia): si legge solo il
// pezzo nuovo; log piu' corto o cambiato (QSO cancellato, altro log): si rilegge tutto
bool MainWindow::nbmUdpLogReady ()
{
  auto& u = *m_nbmUdpLog;
  if (u.reading) return false;
  auto const path = m_logBook.path ();
  QFileInfo const info {path};
  auto const size = info.exists () ? info.size () : 0;
  if (path == u.path && size == u.size) return true;
  bool const more = path == u.path && u.size >= 0 && size > u.size;
  if (more && size - u.size <= 64 * 1024)   // un QSO o pochi: subito
    {
      if (nbm::udplog::readLog (path, u.size, u.file, u.size)) return true;
      u.size = -1;
      return false;
    }
  u.reading = true;
  if (path != u.path) u.path = path;
  std::weak_ptr<NbmUdpLog> const weak {m_nbmUdpLog};
  auto * watcher = new QFutureWatcher<std::shared_ptr<NbmUdpLog::Read>> {this};
  connect (watcher, &QFutureWatcherBase::finished, this, [weak, watcher] {
      watcher->deleteLater ();
      auto const u = weak.lock ();
      if (!u) return;
      auto const r = watcher->result ();
      u->size = r->ok ? r->size : -1;
      // log non leggibile adesso: si riprova fra due secondi, non a ogni giro
      if (r->ok) u->reading = false;
      else QTimer::singleShot (2000, &u->work, [weak] {if (auto const u = weak.lock ()) u->reading = false;});
      if (r->ok) u->file = std::move (r->seen);
      LOG_INFO ("QSO via UDP: " << (r->ok ? "letti " + std::to_string (u->file.size ()) + " QSO del log" : std::string {"log non leggibile, si riprova"}));
    });
  watcher->setFuture (QtConcurrent::run ([path] {
      auto r = std::make_shared<NbmUdpLog::Read> ();
      r->ok = nbm::udplog::readLog (path, 0, r->seen, r->size);
      return r;
    }));
  return false;
}

// registra al piu' «count» QSO della coda
void MainWindow::nbmUdpLogWork (int count)
{
  auto& u = *m_nbmUdpLog;
  bool logged = false;
  for (; count > 0 && !u.queue.empty (); --count)
    {
      if (!nbmUdpLogReady ()) break;   // il log si sta leggendo: i QSO aspettano in coda
      auto const w = u.queue.front ();
      u.queue.pop_front ();
      auto const& q = w.qso;
      auto const what = "QSO via UDP da " + w.from.toStdString () + ": " + q.call.toStdString () + ' ' + q.band.toStdString () + ' '
        + q.mode.toStdString () + ' ' + q.on.toString (QStringLiteral ("yyyy-MM-dd hh:mm:ss")).toStdString ();
      if (u.session.has (q) || u.file.has (q)) {LOG_INFO (what << " e' gia' nel log"); continue;}
      auto const done = nbmAdifLog (q.call, q.grid, q.band, q.mode, q.record);
      if (done == 2)
        {
          LOG_WARN ("QSO via UDP, riga ADIF da aggiungere a mano: " << q.record.toStdString ());
          nbmNetProblem (kSource, tr ("QSO with %1 is NOT in the log: cannot write to \"%2\"").arg (q.call, m_logBook.path ()));
          continue;
        }
      if (done == 1) u.session.add (q);   // altrimenti lo si rilegge dal log
      else showStatusMessage (tr ("QSO with %1 received over UDP and logged (%2 %3)").arg (q.call, q.band, q.mode));
      LOG_INFO (what << (done ? " nel file di riserva" : " nel log"));
      nbmWantedQsoLogged (q.call, q.grid);
      if (u.forward) nbmAdifOut (q.record);
      if (u.upload) nbmUdpLogUpload (q);
      logged = true;
    }
  if (u.queue.empty ()) u.work.stop ();
  // la finestra Log e le segnalazioni DX una volta sola, anche per cento QSO
  if (logged)
    {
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

// ai log in rete accesi per i miei QSO, con le loro code (come acceptQSO)
void MainWindow::nbmUdpLogUpload (nbm::udplog::Qso const& q)
{
  if (m_nbmLogUpload)
    {
      m_nbmLogUpload->setMyCall (m_config.my_callsign ());
      m_nbmLogUpload->submit (QString::fromLatin1 (q.record));
    }
  nbmLotwSubmit (QString::fromLatin1 (q.record), {});   // voce 797
  if (m_config.cloudlog_enabled ())
    {
      if (m_nbmWavelogQueue) m_nbmWavelogQueue->submit (q.record);
      else m_cloudlog.logQso (q.record);
    }
  if (m_config.send_to_eqsl ())
    Eqsl->upload (m_config.eqsl_username (), m_config.eqsl_passwd (), m_config.eqsl_nickname (), q.call, q.mode, q.on, q.sent, q.band, q.comment);
}

// chiusura: i QSO ancora in coda si registrano; se il log si sta ancora leggendo restano nel registro verboso
void MainWindow::nbmUdpLogClose ()
{
  if (!m_nbmUdpLog) return;
  auto& u = *m_nbmUdpLog;
  u.on = false;
  u.socket.close ();
  u.retry.stop ();
  nbmUdpLogWork (int (u.queue.size ()));
  u.work.stop ();
  for (auto const& w : u.queue)
    LOG_WARN ("QSO via UDP ricevuto alla chiusura, riga ADIF da aggiungere a mano: " << w.qso.record.toStdString ());
  u.queue.clear ();
}

// QSO fatto con NBMODES e finito nel file di riserva: se il programma di log ce lo rimanda non si registra due volte
// (quelli nel log si rileggono da li')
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
      nbmAdifLog (QByteArray (call.toLatin1 ()).replace ("DK", "DL"), QStringLiteral ("JN48"), QStringLiteral ("20m"), QStringLiteral ("FT8"), mine);
      st->size = log ().size ();
      nbmAdifOut (mine);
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
