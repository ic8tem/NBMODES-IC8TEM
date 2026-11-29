// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmMshvEngine.hpp"

#include <cmath>
#include "Logger.hpp"
#include "qt_helpers.hpp"
// per ultimo: l'intestazione di MSHV porta la macro I dei complessi C99
#include "HvDecoderMs/decoderms.h"
#undef I

namespace nbm
{
  MshvEngine::MshvEngine (QObject * parent) : QObject {parent} {}
  MshvEngine::~MshvEngine () {release ();}

  QStringList MshvEngine::modes () {return {"JTMS", "FSK441", "FSK315", "ISCAT-A", "ISCAT-B", "JT6M"};}

  int MshvEngine::mshvModeId (QString const& n)
  {
    // ordine di ModeStr in MSHV: MSK144, JTMS, FSK441, FSK315, ISCAT-A, ISCAT-B, JT6M
    static QStringList const ids {"MSK144", "JTMS", "FSK441", "FSK315", "ISCAT-A", "ISCAT-B", "JT6M"};
    return ids.indexOf (n.toUpper ());
  }

  void MshvEngine::ensure ()
  {
    if (dec_) return;
    dec_ = new DecoderMs {""};   // sul heap: l'oggetto ha buffer molto grandi
    connect (dec_, &DecoderMs::EmitDecodetText, this, [this] (QStringList l, bool, bool) {
        // MSHV: utc, t, durata ms, dB, rpt, ..., messaggio, DF
        if (l.size () < 7) return;
        auto const msg = l.value (6).trimmed ();
        if (msg.isEmpty ()) return;
        Q_EMIT decoded (l.value (0).trimmed (), l.value (1).toDouble (), l.value (2).toInt (), l.value (3).toInt (),
                        l.value (7).toInt (), msg, picking_);
      }, Qt::QueuedConnection);
    LOG_INFO ("Modi MS di MSHV: decoder creato");
  }

  bool MshvEngine::setMode (QString const& name)
  {
    int const id = mshvModeId (name);
    if (id < 0 || (id == 0 && !allowMsk144_)) return false;
    ensure ();
    dec_->setMode (id);
    mode_ = name.toUpper ();
    LOG_INFO ("Modi MS di MSHV: modo " << mode_);
    return true;
  }

  void MshvEngine::release ()
  {
    if (!dec_) return;
    delete dec_;
    dec_ = nullptr;
    mode_.clear ();
    LOG_INFO ("Modi MS di MSHV: decoder liberato");
  }

  std::vector<int> MshvEngine::resample12kTo11025 (short const * x, int n)
  {
    // filtro sinc finestrato (taglio 5 kHz, 32 coefficienti per lato)
    double const ratio = 12000.0 / 11025.0, fc = 5000.0 / 12000.0;
    int const m = int (n / ratio), half = 32;
    std::vector<int> y (m);
    for (int k = 0; k < m; ++k)
      {
        double const t = k * ratio;
        int const c = int (t);
        double s = 0, w = 0;
        for (int i = c - half + 1; i <= c + half; ++i)
          {
            if (i < 0 || i >= n) continue;
            double const d = t - i;
            double const sinc = std::fabs (d) < 1e-9 ? 2 * fc : std::sin (2 * M_PI * fc * d) / (M_PI * d);
            double const win = 0.5 + 0.5 * std::cos (M_PI * d / half);
            s += x[i] * sinc * win;
            w += sinc * win;
          }
        y[k] = int (std::lround (w != 0 ? s / w : 0));
      }
    return y;
  }

  void MshvEngine::decodePeriod (short const * x, int n, QString const& utc)
  {
    if (!dec_ || mode_.isEmpty () || n < 12000) return;
    if (mode_ == "MSK144") buf_.assign (x, x + n);       // MSK144 di MSHV lavora a 12000 Hz
    else buf_ = resample12kTo11025 (x, n);
    picking_ = false;
    dec_->SetDecode (buf_.data (), int (buf_.size ()), utc, 0, 0, false, false, false);
  }

  void MshvEngine::decodePick (short const * x, int n, double t0, double t1, bool wide, QString const& utc)
  {
    if (!dec_ || mode_.isEmpty ()) return;
    int const a = std::max (0, int (t0 * 12000)), b = std::min (n, int (t1 * 12000));
    if (b - a < 2400) return;
    buf_ = resample12kTo11025 (x + a, b - a);
    picking_ = true;
    // Left=1 Right=3, t_istart = inizio della zona in campioni a 11025 Hz
    dec_->SetDecode (buf_.data (), int (buf_.size ()), utc, int (a * 11025.0 / 12000.0), wide ? 3 : 1, false, false, false);
  }
}
