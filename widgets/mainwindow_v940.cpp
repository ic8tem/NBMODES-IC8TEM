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
#include "NbmQsoFix.hpp"
#include "NbmWavelogQueue.hpp"

#include <QMessageBox>
#include <QSettings>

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

  // le code degli altri profili completi stanno nelle impostazioni (mainwindow_profili.cpp, holdQueues)
  QList<int> fixHeldQueues (QSettings& s, nbm::qsofix::Pairs const& pairs)
  {
    using namespace nbm::fullprof;
    QList<int> found;
    auto const current = currentName (s);
    for (auto const& n : names (s))
      for (char const * held : {"/NBM/Held/Uploads", "/NBM/Held/Wavelog"})
        {
          if (n == current) continue;
          auto const key = groupOf (n) + QLatin1String {held};
          auto const text = s.value (key).toByteArray ();
          if (text.isEmpty ()) continue;
          QStringList where;
          auto const fixed = nbm::qsofix::fixHeld (text, pairs, &where);
          if (where.isEmpty ()) continue;
          s.setValue (key, fixed);
          for (auto const& w : where) found << (w == QLatin1String {"QRZ"} ? Qrz : w == QLatin1String {"CLUB"} ? ClubLog : w == QLatin1String {"EQSL"} ? Eqsl : Wavelog);
        }
    return found;
  }
}

void MainWindow::nbmQsosCorrected (nbm::qsofix::Pairs const& pairs, bool group)
{
  if (pairs.isEmpty ()) return;
  if (!m_nbmFixBox) m_nbmFixAsk.clear ();   // la domanda di prima non c'e' piu'
  QMap<int, nbm::qsofix::Pairs> missing;
  int queued = 0;
  for (auto const& p : pairs)
    {
      auto const held = fixHeldQueues (*m_settings, {p});
      bool here = !held.isEmpty ();
      auto const note = [&] (int target, bool on, bool inQueue) {
          here = here || inQueue;
          if (on && !inQueue && !held.contains (target)) missing[target] << p;
        };
      if (m_nbmLogUpload)
        {
          auto const without = m_nbmLogUpload->correct (p.first, p.second);
          for (auto s : {Service::Qrz, Service::ClubLog, Service::Eqsl}) note (targetOf (s), m_nbmLogUpload->enabled (s), m_nbmLogUpload->enabled (s) && !without.contains (s));
        }
      if (m_nbmLotwAuto) {bool const on = m_nbmLotwAuto->enabled (); note (Lotw, on, m_nbmLotwAuto->correct (p.first, p.second));}
      if (m_nbmWavelogQueue) note (Wavelog, m_config.cloudlog_enabled (), m_nbmWavelogQueue->correct (p.first, p.second));
      if (here) ++queued;
    }
  LOG_INFO ("Log: " << pairs.size () << " QSO corretti, " << queued << " ancora in una coda di invio e corretti anche li'");
  if (queued) showStatusMessage (tr ("Corrected in the upload queue too: %1").arg (queued));
  if (missing.isEmpty ()) return;

  for (auto it = missing.constBegin (); it != missing.constEnd (); ++it) nbm::qsofix::ask (m_nbmFixAsk[it.key ()], it.value ());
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
      QMessageBox::Yes | QMessageBox::No, m_nbmLogWindow ? static_cast<QWidget *> (m_nbmLogWindow.data ()) : this};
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
      for (auto it = ask.constBegin (); it != ask.constEnd (); ++it) nbmResend (it.key (), it.value ());
    });
  box->show ();
}

// lo ha chiesto l'operatore; un servizio spento nel frattempo non manda niente
void MainWindow::nbmResend (int target, QStringList const& records)
{
  if (target == Lotw)
    {
      if (m_nbmLotwAuto && m_nbmLotwAuto->enabled ()) for (auto const& r : records) nbmLotwSubmit (nbm::qsofix::closed (r), {});
    }
  else if (target == Wavelog)
    {
      if (m_nbmWavelogQueue && m_config.cloudlog_enabled ()) for (auto const& r : records) m_nbmWavelogQueue->submit (nbm::qsofix::closed (r).toUtf8 ());
    }
  else if (m_nbmLogUpload) m_nbmLogUpload->resend (serviceOf (target), records);
}
