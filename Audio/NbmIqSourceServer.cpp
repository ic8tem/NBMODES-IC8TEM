// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 813: il ricevitore di MAP65 e QMAP aperti da soli, vedi NbmIqSourceLink.hpp
#include "Audio/NbmIqSourceServer.hpp"

#include <QCoreApplication>
#include <QJsonArray>
#include <QLocalSocket>
#include <QLockFile>
#include <QStandardPaths>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <boost/log/core.hpp>
#include "Audio/NbmIqSourceLink.hpp"
#include "Audio/NbmIqSources.hpp"
#include "Audio/NbmSdrClosings.hpp"
#include "widgets/NbmCloseOrder.hpp"

namespace nbm
{
  IqSourceServer::IqSourceServer (QObject * parent)
    : QObject {parent}
  {
    idle_.setSingleShot (true);
    connect (&idle_, &QTimer::timeout, this, &IqSourceServer::idle);
    connect (&server_, &QLocalServer::newConnection, this, &IqSourceServer::accept);
  }

  IqSourceServer::~IqSourceServer ()
  {
    for (auto * c : clients_.keys ()) c->disconnect (this);
    // chiudendosi il ricevitore dice ancora qualcosa: qui sotto stato e programmi collegati non ci sarebbero gia' piu'
    if (sdr_) sdr_->disconnect (this);
    sdr_.reset ();
  }

  bool IqSourceServer::listen (QString const& name)
  {
    server_.setSocketOptions (QLocalServer::UserAccessOption);
    QLocalServer::removeServer (name);         // resto di uno caduto (Linux e Mac); che sia uno solo lo garantisce il QLockFile
    idle_.start (20000);                       // chi l'ha avviato si collega subito
    return server_.listen (name);
  }

  void IqSourceServer::accept ()
  {
    while (auto * c = server_.nextPendingConnection ())
      {
        idle_.stop ();
        clients_.insert (c, false);
        connect (c, &QLocalSocket::disconnected, this, [this, c] {leave (c);});
        connect (c, &QLocalSocket::readyRead, this, [this, c] {
            while (c->canReadLine ()) obey (c, iqlink::parse (c->readLine ()));
            if (c->bytesAvailable () > iqlink::LongestLine) c->abort ();
          });
        c->write (iqlink::line ({{"what", "running"}, {"config", QJsonObject::fromVariantMap (applied_)}}));
        for (auto const& o : {status_, controls_, error_}) if (!o.isEmpty ()) c->write (iqlink::line (o));
        if (c->canReadLine ()) Q_EMIT c->readyRead ();
      }
  }

  void IqSourceServer::leave (QLocalSocket * who)
  {
    if (!clients_.remove (who)) return;
    who->deleteLater ();
    if (clients_.isEmpty ())
      {
        // chi chiude MAP65 e lo riapre subito non aspetta due volte il ricevitore
        idle_.start (3000);
        return;
      }
    if (!applied_.isEmpty ()) apply (false);   // se n'e' andato chi voleva le due antenne
  }

  void IqSourceServer::obey (QLocalSocket * from, QJsonObject const& order)
  {
    auto const cmd = order["cmd"].toString ();
    if (cmd == QLatin1String ("open"))
      {
        auto c = order["config"].toObject ().toVariantMap ();
        clients_[from] = c.take ("dualPol").toBool ();
        wanted_ = c;
        apply (true);
      }
    else if (cmd == QLatin1String ("control") && sdr_)
      {
        auto const id = order["id"].toString ();
        int const option = order["option"].toInt (-1);
        // se il ricevitore si riapre da solo (se ne va chi voleva due antenne) deve ritrovare questa, non quella dell'apertura
        for (auto const& v : controls_["list"].toArray ())
          if (v.toObject ()["id"].toString () == id)
            {
              auto kept = wanted_["controls"].toMap ();
              kept[id] = v.toObject ()["options"].toArray ().at (option).toString ();
              wanted_["controls"] = kept;
            }
        sdr_->setControl (id, option);
      }
  }

  void IqSourceServer::apply (bool again)
  {
    auto c = wanted_;
    // un programma con due antenne le tiene anche se l'altro ne chiede una: QMAP sceglie poi quale ricevere
    bool two = false;
    for (bool wants : clients_) two = two || wants;
    c["dualPol"] = two;
    c["enabled"] = false;                      // solo l'uscita I/Q: niente audio, niente ricezione di NBMODES
    c["iqOut"] = true;
    if (c["backend"].toString () == QLatin1String ("extio")) c["extioSettings"] = iqsources::extioSettingsFile (c["device"].toString ());
    if (c["iqOutIfHz"].toDouble () > 0 && iqsources::movesTheRadio (c["device"].toString ())) c["extioHoldCenter"] = true;   // voce 821
    c["iqOutHost"] = QStringLiteral ("127.0.0.1");
    c["iqOutPort"] = int (iqlink::QmapPort);
    c["iqOutPort2"] = int (iqlink::Map65Port);
    c["iqOutPort3"] = int (iqlink::MskmapPort);
    if (!sdr_)
      {
        sdr_.reset (new SdrAudioInput);
        auto * s = sdr_.get ();
        connect (s, &SdrAudioInput::iqOutStatus, this,
                 [this] (int state, QString receiver, double rate, double center, double out, double noise, int packets) {
            status_ = {{"what", "status"}, {"state", state}, {"receiver", receiver}, {"rate", rate}, {"center", center},
                       {"out", out}, {"noise", std::isfinite (noise) ? noise : 0.0}, {"packets", packets}};
            if (state == SdrAudioInput::IqOutSending) error_ = {};
            if (!tap_.isEmpty ()) status_["tap"] = tap_;
            tell (status_);
          });
        connect (s, &SdrAudioInput::iqOutTap, this, [this] (QList<int> items) {   // voce 821: esce subito dopo lo stato
            tap_ = {};
            for (int i : items) tap_ << i;
            if (status_.isEmpty ()) return;
            status_["tap"] = tap_;
            tell (status_);
          });
        connect (s, &SdrAudioInput::sdrError, this, [this] (QString text) {
            error_ = {{"what", "error"}, {"text", text}};
            tell (error_);
          });
        connect (s, &SdrAudioInput::sdrWarning, this, [this] (QString text) {tell ({{"what", "warning"}, {"text", text}});});
        connect (s, &SdrAudioInput::controls, this, [this] (IqControls list) {
            QJsonArray a;
            for (auto const& k : list)
              a << QJsonObject {{"id", k.id}, {"label", k.label}, {"options", QJsonArray::fromStringList (k.options)}, {"current", k.current}};
            controls_ = {{"what", "controls"}, {"list", a}};
            tell (controls_);
          });
      }
    else if (again && !error_.isEmpty ())      // non si era aperto: lo stesso ricevitore si riprova solo se si e' prima spento
      {
        auto off = applied_;
        off["iqOut"] = false;
        sdr_->setConfig (off);
      }
    error_ = {};
    applied_ = c;
    if (again) c["operatorRetry"] = true;      // voce 830: lo ha chiesto MAP65 o QMAP
    sdr_->setConfig (c);
    sdr_->startSecondOnly ();
    tell ({{"what", "running"}, {"config", QJsonObject::fromVariantMap (applied_)}});
  }

  void IqSourceServer::tell (QJsonObject const& what)
  {
    auto const l = iqlink::line (what);
    for (auto i = clients_.cbegin (); i != clients_.cend (); ++i) i.key ()->write (l);
  }

  int iqSourceMain (int argc, char * argv[])
  {
    bool test = false;
    for (int i = 1; i < argc; ++i) test = test || !std::strcmp (argv[i], "--test-mode");
    if (test) QStandardPaths::setTestModeEnabled (true);
    QCoreApplication a {argc, argv};
    a.setApplicationName (QStringLiteral ("NBMODES IQ source"));
    // il registro di NBMODES e' di NBMODES: qui gli avvisi vanno al programma che ha chiesto il ricevitore
    boost::log::core::get ()->set_logging_enabled (false);
    auto const name = iqlink::serverName (test);
    // su Windows due processi possono aprire lo stesso nome di QLocalServer: che sia uno solo lo dice il file
    QLockFile only {QDir {QDir::tempPath ()}.filePath (name + QStringLiteral (".lock"))};
    only.setStaleLockTime (0);
    if (!only.tryLock (0)) return 0;
    int result = 0;
    {
      IqSourceServer server;
      if (!server.listen (name)) return 1;
      QObject::connect (&server, &IqSourceServer::idle, &a, &QCoreApplication::quit);
      result = a.exec ();
    }
    SdrClosings::wait (SdrClosings::last (), SdrClosings::WaitMs);
    // la DLL del ricevitore e' piantata: come NBMODES (voci 652 e 707) si esce diretti, se no si resterebbe qui a bloccare il prossimo
    if (closing::abandonedThreads () > 0 || !SdrClosings::running ().isEmpty ())
      {
        only.unlock ();
        std::_Exit (result);
      }
    return result;
  }
}

#include "moc_NbmIqSourceServer.cpp"
