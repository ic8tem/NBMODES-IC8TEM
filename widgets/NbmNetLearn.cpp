// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 11): tetto comune di CPU e correzioni apprese delle reti (vedi NbmNetLearn.hpp)
#include "NbmNetLearn.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <QMutexLocker>
#include <QThread>

namespace nbm
{
  char const * netName (Net n)
  {
    switch (n)
      {
      case Net::N1: return "N1";
      case Net::N2: return "N2";
      case Net::N5: return "N5";
      case Net::N6: return "N6";
      case Net::C15: return "C15";
      default: return "?";
      }
  }

  bool NetBudget::switchable (Net n) {return n != Net::N6;}

  NetBudget::NetBudget (int cores, Clock clockNs)
    : cores_ {std::max (1, cores)}
    , clock_ {std::move (clockNs)}
  {
    if (!clock_)
      clock_ = [] {
          return qint64 (std::chrono::duration_cast<std::chrono::nanoseconds> (
                           std::chrono::steady_clock::now ().time_since_epoch ()).count ());
        };
  }

  void NetBudget::setCores (int cores) {QMutexLocker l {&m_}; cores_ = std::max (1, cores);}

  void NetBudget::setLogSink (std::function<void (QString const&)> sink) {QMutexLocker l {&m_}; sink_ = std::move (sink);}

  qint64 NetBudget::nowNs () const {return clock_ ();}

  void NetBudget::roll (State& s, qint64 sec) const
  {
    int const i = int (((sec % kSlots) + kSlots) % kSlots);
    if (s.sec[i] != sec) {s.sec[i] = sec; s.ns[i] = 0;}
  }

  qint64 NetBudget::sumLocked (State const& s, qint64 nowSec) const
  {
    qint64 t = 0;
    for (int i = 0; i < kSlots; ++i)
      if (s.sec[i] > nowSec - kSlots && s.sec[i] <= nowSec) t += s.ns[i];
    return t;
  }

  double NetBudget::pctLocked (qint64 ns) const
  {
    return 100. * double (ns) / (double (kWindowMs) * 1e6 * cores_);
  }

  void NetBudget::log (QString const& line)
  {
    // chiamata con m_ preso: il sink scrive soltanto nel registro
    if (sink_) sink_ (line);
  }

  bool NetBudget::allowed (Net n)
  {
    if (n == Net::kCount) return false;
    QMutexLocker l {&m_};
    auto& s = st_[int (n)];
    if (s.offUntil == 0) return true;
    if (s.offUntil < 0) return false;
    qint64 const now = clock_ ();
    if (now < s.offUntil) return false;
    s.offUntil = 0;
    for (int i = 0; i < kSlots; ++i) s.ns[i] = 0;
    log (QStringLiteral ("RETI CPU: %1 riaccesa dopo %2 minuti").arg (netName (n)).arg (kOffMs / 60000));
    return true;
  }

  void NetBudget::add (Net n, qint64 ns)
  {
    if (n == Net::kCount || ns <= 0) return;
    QMutexLocker l {&m_};
    qint64 const now = clock_ ();
    qint64 const sec = now / 1000000000;
    auto& s = st_[int (n)];
    if (s.offUntil != 0) return;          // spenta nel frattempo (il blocco era gia' partito)
    roll (s, sec);
    s.ns[int (((sec % kSlots) + kSlots) % kSlots)] += ns;
    qint64 total = 0;
    int worst = -1;
    qint64 worstNs = 0;
    for (int k = 0; k < int (Net::kCount); ++k)
      {
        if (st_[k].offUntil != 0 || !switchable (Net (k))) continue;
        qint64 const t = sumLocked (st_[k], sec);
        total += t;
        if (t > worstNs) {worstNs = t; worst = k;}
      }
    if (worst < 0 || pctLocked (total) <= kLimitPct) return;
    QStringList parts;
    for (int k = 0; k < int (Net::kCount); ++k)
      {
        if (st_[k].offUntil != 0 || !switchable (Net (k))) continue;
        qint64 const t = sumLocked (st_[k], sec);
        if (t > 0) parts << QStringLiteral ("%1 %2%").arg (netName (Net (k))).arg (pctLocked (t), 0, 'f', 2);
      }
    auto& w = st_[worst];
    ++w.offs;
    bool const permanent = w.offs >= kMaxOffs;
    w.offUntil = permanent ? -1 : std::max<qint64> (1, now + kOffMs * 1000000);
    for (int i = 0; i < kSlots; ++i) w.ns[i] = 0;
    log (QStringLiteral ("RETI CPU: %1 spenta %2: le reti insieme %3% della CPU nell'ultimo minuto (%4), tetto %5% "
                         "su %6 nuclei; finche' e' spenta non segna e non salta nulla")
         .arg (netName (Net (worst)))
         .arg (permanent ? QStringLiteral ("fino al riavvio (terza volta)") : QStringLiteral ("per %1 minuti").arg (kOffMs / 60000))
         .arg (pctLocked (total), 0, 'f', 2).arg (parts.join (QStringLiteral (", ")))
         .arg (kLimitPct, 0, 'f', 0).arg (cores_));
  }

  double NetBudget::sharePct (Net n) const
  {
    if (n == Net::kCount) return 0;
    QMutexLocker l {&m_};
    return pctLocked (sumLocked (st_[int (n)], clock_ () / 1000000000));
  }

  double NetBudget::totalPct () const
  {
    QMutexLocker l {&m_};
    qint64 const sec = clock_ () / 1000000000;
    qint64 t = 0;
    for (int k = 0; k < int (Net::kCount); ++k) if (st_[k].offUntil == 0 && switchable (Net (k))) t += sumLocked (st_[k], sec);
    return pctLocked (t);
  }

  int NetBudget::offs (Net n) const
  {
    if (n == Net::kCount) return 0;
    QMutexLocker l {&m_};
    return st_[int (n)].offs;
  }

  NetBudget::Scope::Scope (Net n, NetBudget * b)
    : b_ {b ? b : &netBudget ()}
    , n_ {n}
    , on_ {b_->allowed (n)}
  {
    if (on_) t0_ = b_->nowNs ();
  }

  NetBudget::Scope::~Scope ()
  {
    if (on_) b_->add (n_, b_->nowNs () - t0_);
  }

  NetBudget& netBudget ()
  {
    static NetBudget b {QThread::idealThreadCount ()};
    return b;
  }

  // ------------------------------------------------------------------ correzione appresa
  double sigmoid (double z)
  {
    z = std::max (-40., std::min (40., z));
    return 1. / (1. + std::exp (-z));
  }

  double logit (double p)
  {
    if (!(p == p)) p = 0.5;   // NaN
    p = std::max (1e-6, std::min (1. - 1e-6, p));
    return std::log (p / (1. - p));
  }

  double LearnedCalib::pInUse (double zBase) const {return sigmoid (zInUse (zBase));}

  double LearnedCalib::pLearned (double zBase) const {return sigmoid (a_ * zBase + b_);}

  void LearnedCalib::learn (double zBase, int y)
  {
    if (!std::isfinite (zBase)) return;
    zBase = std::max (-20., std::min (20., zBase));
    double const t = y ? 1. : 0.;
    double const p = pLearned (zBase);
    double const g = t - p;
    a_ += lim_.rate * g * zBase - lim_.pull * (a_ - 1.);
    b_ += lim_.rate * g - lim_.pull * b_;
    a_ = std::max (lim_.aLo, std::min (lim_.aHi, a_));
    b_ = std::max (lim_.bLo, std::min (lim_.bHi, b_));
    if (y) {if (pos_ < 1000000000) ++pos_;}
    else if (neg_ < 1000000000) ++neg_;
  }

  QString LearnedCalib::save () const
  {
    return QStringLiteral ("%1 %2 %3 %4").arg (a_, 0, 'g', 8).arg (b_, 0, 'g', 8).arg (pos_).arg (neg_);
  }

  bool LearnedCalib::load (QString const& text)
  {
    auto const w = text.split (' ', Qt::SkipEmptyParts);
    if (w.size () != 4) return false;
    bool ok[4];
    double const a = w[0].toDouble (&ok[0]);
    double const b = w[1].toDouble (&ok[1]);
    int const pos = w[2].toInt (&ok[2]);
    int const neg = w[3].toInt (&ok[3]);
    if (!ok[0] || !ok[1] || !ok[2] || !ok[3]) return false;
    if (!std::isfinite (a) || !std::isfinite (b)) return false;
    if (a < lim_.aLo || a > lim_.aHi || b < lim_.bLo || b > lim_.bHi) return false;
    if (pos < 0 || neg < 0 || pos > 1000000000 || neg > 1000000000) return false;
    a_ = a; b_ = b; pos_ = pos; neg_ = neg;
    return true;
  }

  LearnedCalib& n1Calib ()
  {
    // pochi periodi MS a sera: si usa dopo 60 zone provate
    static LearnedCalib c {LearnedCalib::Limits {0.5, 2.0, -2.0, 2.0, 60, 0.02, 0.002}};
    return c;
  }

  int n1Learn (LearnedCalib& c, QList<N1Zone> const& zones, QList<double> const& decodeTimes)
  {
    int n = 0;
    for (auto const& z : zones)
      {
        if (!z.picked) continue;
        bool hit = false;
        for (double const t : decodeTimes) hit = hit || (t > z.t0 - 0.5 && t < z.t1 + 0.5);
        c.learn (z.z, hit ? 1 : 0);
        ++n;
      }
    return n;
  }

  // ------------------------------------------------------------------ N6
  double const N6Neuron::prior[N6Neuron::kN] {-5.0, 8.0, 0.12, 5.0};
  double const N6Neuron::lo[N6Neuron::kN] {-12.0, -4.0, -0.5, -4.0};
  double const N6Neuron::hi[N6Neuron::kN] {2.0, 20.0, 0.8, 15.0};

  double N6Neuron::score (double const wt[kN], float const x[kN])
  {
    double z = 0;
    for (int i = 0; i < kN; ++i) z += wt[i] * x[i];
    return sigmoid (z);
  }

  void N6Neuron::learn (float const x[kN], int decodes)
  {
    for (int i = 0; i < kN; ++i) if (!std::isfinite (x[i])) return;
    double const t = decodes > 0 ? 1.0 : 0.0;
    double const p = scoreLearned (x);
    // passo per ingresso (revisione): il picco arriva a 30 dB, con lo stesso passo degli altri il suo peso saltava da un
    // limite all'altro a ogni esito
    double const lr[kN] {0.05, 0.05, 0.05 / 30, 0.05};
    for (int i = 0; i < kN; ++i) w[i] = std::max (lo[i], std::min (hi[i], w[i] + lr[i] * (t - p) * x[i]));
    if (outcomes < 1000000000) ++outcomes;
  }

  void N6Neuron::reset ()
  {
    for (int i = 0; i < kN; ++i) w[i] = prior[i];
    outcomes = 0;
  }

  QString N6Neuron::save () const
  {
    return QStringLiteral ("%1 %2 %3 %4 %5").arg (w[0], 0, 'g', 8).arg (w[1], 0, 'g', 8).arg (w[2], 0, 'g', 8)
      .arg (w[3], 0, 'g', 8).arg (outcomes);
  }

  bool N6Neuron::load (QString const& text)
  {
    auto const p = text.split (' ', Qt::SkipEmptyParts);
    if (p.size () != kN && p.size () != kN + 1) return false;   // 4 numeri = vecchi pesi di QSettings
    bool const legacy = p.size () == kN;
    double v[kN];
    for (int i = 0; i < kN; ++i)
      {
        bool ok = false;
        v[i] = p[i].toDouble (&ok);
        if (!ok || !std::isfinite (v[i])) return false;
        // i vecchi pesi (QSettings, imparati senza limiti) si portano dentro i limiti; nel file nuovo fuori = rovinato
        if (legacy) v[i] = std::max (lo[i], std::min (hi[i], v[i]));
        else if (v[i] < lo[i] || v[i] > hi[i]) return false;
      }
    int n = 0;
    if (p.size () == kN + 1)
      {
        bool ok = false;
        n = p[kN].toInt (&ok);
        if (!ok || n < 0) return false;
      }
    for (int i = 0; i < kN; ++i) w[i] = v[i];
    outcomes = n;
    return true;
  }

  N6Neuron& n6Neuron () {static N6Neuron n; return n;}

  // ------------------------------------------------------------------ file
  QMap<QString, QString> NetLearnFile::parse (QString const& text)
  {
    QMap<QString, QString> out;
    for (auto line : text.split ('\n'))
      {
        line = line.trimmed ();
        if (line.isEmpty () || line.startsWith ('#')) continue;
        int const sp = line.indexOf (' ');
        if (sp <= 0 || sp > 16) continue;
        QString const key = line.left (sp);
        bool good = true;
        for (auto c : key) if (!(c.isLetterOrNumber () && c.unicode () < 128)) good = false;
        if (good) out.insert (key, line.mid (sp + 1).trimmed ());
      }
    return out;
  }

  QString NetLearnFile::compose (QMap<QString, QString> const& entries)
  {
    QString t = QStringLiteral ("# NBMODES, reti neurali (voce 11): quello che le reti hanno imparato in questa stazione.\n"
                                "# Si azzera dal menu Aiuto (Azzera l'apprendimento delle reti) o cancellando il file.\n");
    for (auto it = entries.cbegin (); it != entries.cend (); ++it) t += it.key () + ' ' + it.value () + '\n';
    return t;
  }
}
