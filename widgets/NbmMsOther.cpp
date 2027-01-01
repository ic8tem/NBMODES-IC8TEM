// SPDX-License-Identifier: GPL-3.0-or-later
#include "widgets/NbmMsOther.hpp"
#include <algorithm>
#include "Logger.hpp"
#include "qt_helpers.hpp"
#include "widgets/NbmMsPriori.hpp"
#include "widgets/NbmMshvEngine.hpp"

namespace nbm
{
  namespace msother
  {
    QStringList modesFor (QString const& current)
    {
      auto const c = current.toUpper ();
      QStringList r;
      for (auto const& m : {"MSK144", "FSK441", "JTMS", "ISCAT-A", "JT6M"})
        {
          QString const n = QLatin1String (m);
          if (c == n || (c.startsWith ("ISCAT") && n.startsWith ("ISCAT")) || (c == "MSKMS" && n == "MSK144") || (c == "FSK315" && n == "FSK441")) continue;
          r << n;
        }
      return r;
    }

    QVector<PingSeg> strong (QVector<PingSeg> const& unread)
    {
      QVector<PingSeg> r;
      for (auto const& s : unread) if (s.peakDb >= kStrongDb && s.t1 - s.t0 >= kMinS) r << s;
      std::sort (r.begin (), r.end (), [] (PingSeg const& a, PingSeg const& b) {return a.peakDb > b.peakDb;});
      if (r.size () > kPerPeriod) r.resize (kPerPeriod);
      return r;
    }

    bool believable (QString const& mode, QString const& text)
    {
      if (text.trimmed ().isEmpty ()) return false;
      if (mode == "MSK144") return true;
      QStringList calls;
      bool cq = false;
      for (auto const& w : text.toUpper ().simplified ().split (' '))
        {
          if (w == "CQ") cq = true;
          else if (msLooksLikeCall (w) && !calls.contains (w)) calls << w;
        }
      return calls.size () >= 2 || (cq && calls.size () == 1);
    }
  }

  MsOtherModes::MsOtherModes (QObject * parent) : QObject {parent}
  {
    timer_.setSingleShot (true);
    timer_.setInterval (200);
    connect (&timer_, &QTimer::timeout, this, &MsOtherModes::next);
    free_.setSingleShot (true);
    free_.setInterval (60000);   // un minuto senza ping: la memoria del decoder torna libera
    connect (&free_, &QTimer::timeout, this, [this] {if (!running_ && jobs_.isEmpty () && engine_) engine_->release ();});
    guard_.setSingleShot (true);
    guard_.setInterval (15000);   // il motore non ha detto di aver finito: si va avanti lo stesso
    connect (&guard_, &QTimer::timeout, this, [this] {running_ = false; timer_.start ();});
  }

  MsOtherModes::~MsOtherModes () = default;

  void MsOtherModes::clear ()
  {
    jobs_.clear ();
    timer_.stop ();
    if (engine_ && !running_) engine_->release ();
  }

  void MsOtherModes::add (QVector<short> const& samples, QString const& utc, PingSeg const& seg, double trPeriod, QString const& currentMode)
  {
    for (auto const& m : msother::modesFor (currentMode))
      jobs_ << Job {samples, utc, m, std::max (0.0, seg.t0 - 0.1), std::min (trPeriod, seg.t1 + 0.1)};
    while (jobs_.size () > msother::kQueue) jobs_.removeFirst ();   // PC lento: contano gli ultimi
    if (!running_ && !timer_.isActive ()) timer_.start ();
  }

  void MsOtherModes::next ()
  {
    if (running_) return;
    if (jobs_.isEmpty ()) {free_.start (); Q_EMIT idle (); return;}
    if (busy && busy ()) {timer_.start (); return;}
    free_.stop ();
    if (!engine_)
      {
        engine_ = new MshvEngine {this};
        engine_->setAllowMsk144 (true);
        connect (engine_, &MshvEngine::decoded, this,
                 [this] (QString const& utc, double t, int ms, int db, int df, QString const& text) {
            if (!running_ || !msother::believable (mode_, text)) return;
            LOG_INFO ("Ping forte non letto, trovato in " << mode_ << ": " << utc << ' ' << t << " s " << text);
            Q_EMIT found (mode_, utc, t, ms, db, df, text.trimmed ());
          });
        connect (engine_, &MshvEngine::finished, this, [this] {
            if (!running_) return;
            running_ = false;
            guard_.stop ();
            timer_.start ();
          });
      }
    auto const j = jobs_.takeFirst ();
    mode_ = j.mode;
    if (!engine_->setMode (j.mode)) {timer_.start (); return;}
    running_ = true;
    guard_.start ();
    engine_->decodePick (j.samples.constData (), j.samples.size (), j.t0, j.t1, false, j.utc);
  }
}
