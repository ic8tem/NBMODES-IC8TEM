// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (1/1/2027, voce 940): QSO corretto nella finestra Log. Dove aspetta ancora in coda si corregge senza chiedere e la
// versione vecchia non parte; per gli altri servizi accesi una domanda sola, che non blocca il programma (si puo' essere in aria).
#include "mainwindow.h"
#include "Configuration.hpp"
#include "Logger.hpp"
#include "NbmFullProfiles.hpp"
#include "NbmLogUpload.hpp"
#include "NbmLogWindow.hpp"
#include "NbmLotwAuto.hpp"
#include "NbmNotSentWindow.hpp"
#include "NbmQsoFix.hpp"
#include "NbmWavelogQueue.hpp"

#include <QMessageBox>
#include <QSettings>
#include <QStandardPaths>

namespace
{
  using Service = nbm::LogUpload::Service;
  enum Target {Qrz, ClubLog, Eqsl, Lotw, Wavelog, Targets};
  Target targetOf (Service s) {return s == Service::Qrz ? Qrz : s == Service::ClubLog ? ClubLog : Eqsl;}
  Service serviceOf (int t) {return t == Qrz ? Service::Qrz : t == ClubLog ? Service::ClubLog : Service::Eqsl;}
  QString nameOf (int t)
  {
    return t == Lotw ? QStringLiteral ("LoTW") : t == Wavelog ? QStringLiteral ("Wavelog/Cloudlog") : nbm::LogUpload::name (serviceOf (t));
  }

  // «Non inviati» e' uno solo per tutti i profili completi, gli accessi ai servizi no: un QSO fatto con un altro nominativo finirebbe nel
  // log sbagliato. A LoTW ci pensa LotwAuto
  bool confirmCall (QWidget * parent, QStringList const& records, QString const& mine)
  {
    QStringList others;
    for (auto const& r : records)
      {
        auto const call = nbm::logbook::field (r, QStringLiteral ("STATION_CALLSIGN")).trimmed ().toUpper ();
        if (!call.isEmpty () && Radio::base_callsign (call) != Radio::base_callsign (mine.toUpper ()) && !others.contains (call)) others << call;
      }
    return others.isEmpty ()
      || QMessageBox::Yes == QMessageBox::question (parent, MainWindow::tr ("Log upload")
           , MainWindow::tr ("Some of these QSOs were made by %1, but the accounts set now are those of %2. Send them anyway?")
               .arg (others.join (QStringLiteral (", ")), mine), QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
  }

  nbm::notsent::Store notSentStore () {return nbm::notsent::Store {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};}

  // le code degli altri profili completi stanno nelle impostazioni (mainwindow_profili.cpp, holdQueues). In done le chiavi corrette
  void fixHeldQueues (QSettings& s, nbm::qsofix::Fixes const& fixes, QMap<int, QSet<QString>>& done)
  {
    using namespace nbm::fullprof;
    auto const current = currentName (s);
    for (auto const& n : names (s))
      for (char const * held : {"/NBM/Held/Uploads", "/NBM/Held/Wavelog"})
        {
          if (n == current) continue;
          auto const key = groupOf (n) + QLatin1String {held};
          auto const text = s.value (key).toByteArray ();
          if (text.isEmpty ()) continue;
          QMap<QString, QSet<QString>> where;
          auto const fixed = nbm::qsofix::fixHeld (text, fixes, &where);
          if (where.isEmpty ()) continue;
          s.setValue (key, fixed);
          for (auto it = where.constBegin (); it != where.constEnd (); ++it)
            done[it.key () == QLatin1String {"QRZ"} ? Qrz : it.key () == QLatin1String {"CLUB"} ? ClubLog : it.key () == QLatin1String {"EQSL"} ? Eqsl : Wavelog] += it.value ();
        }
  }
}

void MainWindow::nbmQsosCorrected (nbm::qsofix::Pairs const& pairs, bool group)
{
  if (pairs.isEmpty ()) return;
  if (!m_nbmFixBox) m_nbmFixAsk.clear ();   // la domanda di prima non c'e' piu'
  auto const fixes = nbm::qsofix::fixes (pairs);
  notSentStore ().correct (fixes);          // voce 941
  nbmNotSentRefresh ();
  QMap<int, QSet<QString>> done;            // servizio, QSO corretti in coda
  fixHeldQueues (*m_settings, fixes, done);
  QList<int> on;
  if (m_nbmLogUpload)
    {
      auto const here = m_nbmLogUpload->correct (fixes);
      for (auto s : {Service::Qrz, Service::ClubLog, Service::Eqsl})
        {
          done[targetOf (s)] += here.value (int (s));
          if (m_nbmLogUpload->enabled (s)) on << targetOf (s);
        }
    }
  if (m_nbmLotwAuto) {done[Lotw] += m_nbmLotwAuto->correct (fixes); if (m_nbmLotwAuto->enabled ()) on << Lotw;}
  if (m_nbmWavelogQueue) {done[Wavelog] += m_nbmWavelogQueue->correct (fixes); if (m_config.cloudlog_enabled ()) on << Wavelog;}
  // foto della 1.19 (1/1/2027): in prova nessun servizio e' acceso e la domanda non si aprirebbe; non parte niente lo stesso
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariable ("NBM_BOX_DEMO").startsWith (QLatin1String ("corretto"))) on << Lotw << Wavelog;
  QMap<int, nbm::qsofix::Pairs> missing;
  QSet<QString> queued;
  for (auto const& keys : done) queued += keys;
  for (int target : on)
    for (auto const& p : pairs) if (!done[target].contains (nbm::qsofix::key (p.first))) missing[target] << p;
  LOG_INFO ("Log: " << pairs.size () << " QSO corretti, " << queued.size () << " ancora in una coda di invio e corretti anche li'");
  if (!queued.isEmpty ()) showStatusMessage (tr ("Corrected in the upload queue too: %1").arg (queued.size ()));
  for (auto it = missing.constBegin (); it != missing.constEnd (); ++it) nbm::qsofix::ask (m_nbmFixAsk[it.key ()], it.value ());
  for (auto& pending : m_nbmFixAsk) nbm::qsofix::refresh (pending, fixes);
  if (missing.isEmpty ()) return;

  delete m_nbmFixBox;   // una domanda sola, anche per la correzione di prima
  QStringList where;
  QStringList all;
  for (auto it = m_nbmFixAsk.constBegin (); it != m_nbmFixAsk.constEnd (); ++it)
    {
      where << nameOf (it.key ());
      if (it.value ().size () > all.size ()) all = it.value ();
    }
  auto const what = all.size () == 1 ? nbm::logbook::field (all.first (), QStringLiteral ("CALL")) : tr ("%1 QSOs").arg (all.size ());
  auto * box = new QMessageBox {QMessageBox::Question, tr ("Corrected QSO"),
      tr ("Corrected in the log: %1.\n\nSend again to %2?\n\nIf the wrong version is already online, first delete it by hand on the site: "
          "otherwise it stays there, or the site takes the correct one for a duplicate.").arg (what, where.join (QStringLiteral (", "))),
      QMessageBox::Yes | QMessageBox::No, this};   // non della finestra Log: chiudendola la domanda sparirebbe
  box->setObjectName (QStringLiteral ("nbmFixBox"));
  box->setAttribute (Qt::WA_DeleteOnClose);
  box->setDefaultButton (group ? QMessageBox::No : QMessageBox::Yes);
  box->setModal (false);
  m_nbmFixBox = box;
  connect (box, &QMessageBox::finished, this, [this] (int answer) {
      auto const ask = m_nbmFixAsk;
      m_nbmFixAsk.clear ();
      LOG_INFO ("Log: QSO corretti, rimandati: " << (answer == QMessageBox::Yes ? "si'" : "no"));
      if (answer != QMessageBox::Yes) return;
      QStringList all;
      for (auto it = ask.constBegin (); it != ask.constEnd (); ++it) if (it.key () != Lotw) all += it.value ();
      if (!confirmCall (this, all, m_config.my_callsign ())) return;
      for (auto it = ask.constBegin (); it != ask.constEnd (); ++it) nbmResend (it.key (), it.value ());
    });
  box->show ();
  box->raise ();
}

// lo ha chiesto l'operatore; un servizio spento nel frattempo non manda niente
void MainWindow::nbmResend (int target, QStringList const& records)
{
  if (target == Lotw)
    {
      if (!m_nbmLotwAuto || !m_nbmLotwAuto->enabled ()) return;
      // la posizione puo' averla cambiata l'invio a mano; e lo chiede l'operatore: si prova anche dopo uno stop
      if (m_nbmLotwAuto->stopped ()
          || m_settings->value ("NBM/Upload/TqslCallLocation").toString () != m_settings->value ("NBM/Upload/TqslLocation").toString ()) nbmLotwSetup ();
      m_nbmLotwAuto->resend (records, m_config.my_callsign ());
    }
  else if (target == Wavelog)
    {
      if (m_nbmWavelogQueue && m_config.cloudlog_enabled ()) m_nbmWavelogQueue->resend (records);
    }
  else if (m_nbmLogUpload) m_nbmLogUpload->resend (serviceOf (target), records);
}

// ---- voce 941
int MainWindow::nbmNotSentCount () const {return notSentStore ().load ().size ();}

void MainWindow::nbmNotSentRefresh ()
{
  if (m_nbmLogWindow) m_nbmLogWindow->refreshNotSent ();
  if (m_nbmNotSent) m_nbmNotSent->refresh ();
}

void MainWindow::nbmNotSentWindow ()
{
  if (m_nbmNotSent) {m_nbmNotSent->refresh (); m_nbmNotSent->show (); m_nbmNotSent->raise (); m_nbmNotSent->activateWindow (); return;}
  using nbm::notsent::Entry;
  using nbm::notsent::Kind;
  auto const queued = [this] {
      QSet<QString> keys;
      auto const add = [&keys] (Kind kind, QSet<QString> const& held) {for (auto const& k : held) keys << nbm::notsent::key (kind, k);};
      if (m_nbmLogUpload) for (auto s : {Service::Qrz, Service::ClubLog, Service::Eqsl}) add (Kind (int (s)), m_nbmLogUpload->held (s));
      if (m_nbmLotwAuto) add (Kind::Lotw, m_nbmLotwAuto->held ());
      return keys;
    };
  nbm::NotSentWindow::Hooks h;
  h.load = [] {return notSentStore ().load ();};
  h.queued = queued;
  h.resend = [this, queued] (nbm::NotSentWindow::Entries const& entries) {
      QMap<int, QStringList> go;
      QStringList off, all;
      auto const waiting = queued ();
      for (auto const& e : entries)
        {
          int const target = e.kind == Kind::Lotw ? int (Lotw) : int (targetOf (Service (int (e.kind))));
          bool const on = e.kind == Kind::Lotw ? m_nbmLotwAuto && m_nbmLotwAuto->enabled () : m_nbmLogUpload && m_nbmLogUpload->enabled (Service (int (e.kind)));
          if (!on) {if (!off.contains (nameOf (target))) off << nameOf (target);}
          else if (!waiting.contains (nbm::notsent::key (e))) {go[target] << e.record; if (target != Lotw) all << e.record;}
        }
      if (!confirmCall (m_nbmNotSent, all, m_config.my_callsign ())) return off;
      for (auto it = go.constBegin (); it != go.constEnd (); ++it)
        {
          LOG_INFO ("Non inviati: " << it.value ().size () << " QSO di nuovo a " << nameOf (it.key ()).toStdString ());
          nbmResend (it.key (), it.value ());
        }
      return off;
    };
  h.remove = [this] (nbm::NotSentWindow::Entries const& entries) {
      LOG_INFO ("Non inviati: " << entries.size () << " QSO tolti dall'elenco");
      notSentStore ().remove (entries);
      if (m_nbmLogWindow) m_nbmLogWindow->refreshNotSent ();
    };
  m_nbmNotSent = new nbm::NotSentWindow {h, m_nbmLogWindow ? static_cast<QWidget *> (m_nbmLogWindow.data ()) : this};
  m_nbmNotSent->show ();
}
