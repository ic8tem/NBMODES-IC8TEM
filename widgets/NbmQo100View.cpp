// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, QO-100): finestra «Vista larga QO-100 (dall'SDR)» (bozzetto QO100-proposta, parte 3)
#include "widgets/NbmQo100View.hpp"

#include "NbmQo100.hpp"

#include <QCheckBox>
#include <QDateTime>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>

namespace
{
  QString mhzN (double hz, int dec) {return QString::number (hz / 1e6, 'f', dec).replace (QLatin1Char {'.'}, QLocale {}.decimalPoint ());}
  QString mhz3 (double hz) {return mhzN (hz, 3);}

  QString hzSigned (double hz)
  {
    QLocale const loc;
    QString const n = loc.toString (qint64 (std::llround (std::abs (hz)))).replace (loc.groupSeparator (), QStringLiteral (" "));
    return (hz < 0 ? QStringLiteral ("−") : QStringLiteral ("+")) + n + QStringLiteral (" Hz");
  }

  // scala della cascata: blu notte -> azzurro -> giallo -> rosso
  QRgb heat (double t)
  {
    t = std::max (0.0, std::min (1.0, t));
    struct S {double t; int r, g, b;};
    static S const stops[] {{0.0, 8, 12, 40}, {0.35, 20, 70, 160}, {0.6, 40, 190, 220}, {0.8, 240, 220, 60}, {1.0, 240, 60, 40}};
    for (int i = 1; i < 5; ++i)
      if (t <= stops[i].t)
        {
          double const u = (t - stops[i - 1].t) / (stops[i].t - stops[i - 1].t);
          return qRgb (int (stops[i - 1].r + u * (stops[i].r - stops[i - 1].r)),
                       int (stops[i - 1].g + u * (stops[i].g - stops[i - 1].g)),
                       int (stops[i - 1].b + u * (stops[i].b - stops[i - 1].b)));
        }
    return qRgb (240, 60, 40);
  }

  constexpr int kRows = 240;   // 60 s a ~4 righe al secondo
}

namespace nbm
{
  // ------------------------------------------------------------------ Qo100Plot
  Qo100Plot::Qo100Plot (QWidget * parent)
    : QWidget {parent}
    , low_ {double (qo100::kDownLow)}
    , high_ {double (qo100::kDownHigh)}
  {
    setMinimumSize (640, 420);
    setMouseTracking (true);
    setAttribute (Qt::WA_OpaquePaintEvent);
  }

  QRectF Qo100Plot::specRect () const
  {
    return QRectF {50, 34, width () - 60.0, (height () - 60) * 0.45};
  }

  QRectF Qo100Plot::fallRect () const
  {
    auto const s = specRect ();
    return QRectF {s.left (), s.bottom () + 42, s.width (), height () - s.bottom () - 50};
  }

  double Qo100Plot::xToHz (double x) const
  {
    auto const r = specRect ();
    return low_ + (x - r.left ()) / r.width () * (high_ - low_);
  }

  double Qo100Plot::hzToX (double hz) const
  {
    auto const r = specRect ();
    return r.left () + (hz - low_) / (high_ - low_) * r.width ();
  }

  void Qo100Plot::setSpan (double lowHz, double highHz)
  {
    if (highHz - lowHz < 1000) return;
    low_ = lowHz;
    high_ = highHz;
    addFallLine ();
    QWidget::update ();
  }

  void Qo100Plot::push (QVector<float> const& db, double freq0Rf, double binHz, double drift, double beaconMeasuredRf, bool found)
  {
    if (db.isEmpty () || binHz <= 0) return;
    db_ = db;
    f0_ = freq0Rf - drift;   // frequenza vera = RF misurata col LO grezzo - deriva dell'LNB
    bin_ = binHz;
    beaconRf_ = beaconMeasuredRf;   // dove l'SDR vede il beacon prima della correzione
    found_ = found;
    rows_.prepend (db);
    rowsF0_.prepend (f0_);
    rowsBin_.prepend (bin_);
    while (rows_.size () > kRows) {rows_.removeLast (); rowsF0_.removeLast (); rowsBin_.removeLast ();}
    addFallLine ();
    QWidget::update ();
  }

  // ricostruisce l'immagine della cascata per la finestra mostrata (righe con il loro f0 e bin)
  void Qo100Plot::addFallLine ()
  {
    auto const r = fallRect ();
    int const w = std::max (1, int (r.width ())), h = kRows;
    if (fall_.size () != QSize {w, h}) fall_ = QImage {w, h, QImage::Format_RGB32};
    fall_.fill (qRgb (8, 12, 40));
    // scala: fondo (mediana) .. fondo + 40 dB, dalla riga piu' recente
    float floorDb = -100, topDb = -60;
    if (!rows_.isEmpty ())
      {
        auto v = rows_.first ();
        std::nth_element (v.begin (), v.begin () + v.size () / 2, v.end ());
        floorDb = v[v.size () / 2];
        topDb = floorDb + 40;
      }
    for (int y = 0; y < rows_.size () && y < h; ++y)
      {
        auto const& row = rows_[y];
        auto * line = reinterpret_cast<QRgb *> (fall_.scanLine (y));
        for (int x = 0; x < w; ++x)
          {
            double const hz0 = low_ + double (x) / w * (high_ - low_);
            double const hz1 = low_ + double (x + 1) / w * (high_ - low_);
            int b0 = int ((hz0 - rowsF0_[y]) / rowsBin_[y]);
            int b1 = std::max (b0, int ((hz1 - rowsF0_[y]) / rowsBin_[y]));
            if (b1 < 0 || b0 >= row.size ()) continue;
            b0 = std::max (0, b0);
            b1 = std::min (row.size () - 1, b1);
            float m = row[b0];
            for (int b = b0 + 1; b <= b1; ++b) m = std::max (m, row[b]);
            line[x] = heat ((m - floorDb) / (topDb - floorDb));
          }
      }
  }

  void Qo100Plot::resizeEvent (QResizeEvent *)
  {
    addFallLine ();
  }

  void Qo100Plot::paintEvent (QPaintEvent *)
  {
    QPainter p {this};
    p.fillRect (rect (), QColor {16, 20, 30});
    p.setRenderHint (QPainter::Antialiasing);
    auto const s = specRect ();
    auto const f = fallRect ();
    p.fillRect (s, QColor {10, 14, 24});
    // segmento digitale
    {
      double const x0 = hzToX (qo100::kDigitalLow), x1 = hzToX (qo100::kDigitalHigh);
      QRectF seg {std::max (s.left (), x0), s.top (), std::min (s.right (), x1) - std::max (s.left (), x0), s.height ()};
      if (seg.width () > 0)
        {
          p.fillRect (seg, QColor {40, 120, 255, 28});
          p.setPen (QColor {120, 170, 255});
          p.drawText (QRectF {seg.left (), s.top () + 2, std::max (140.0, seg.width ()), 14}, Qt::AlignLeft,
                      tr ("digital segment"));
        }
    }
    // griglia e scala delle frequenze
    p.setPen (QColor {40, 48, 64});
    double step = 50000;
    for (double st : {100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0, 20000.0, 50000.0, 100000.0})
      if ((high_ - low_) / st <= 10) {step = st; break;}
    QFont small = font ();
    small.setPointSizeF (small.pointSizeF () * 0.85);
    p.setFont (small);
    for (double hz = std::ceil (low_ / step) * step; hz <= high_; hz += step)
      {
        double const x = hzToX (hz);
        p.setPen (QColor {40, 48, 64});
        p.drawLine (QPointF {x, s.top ()}, QPointF {x, s.bottom ()});
        p.setPen (QColor {150, 160, 180});
        p.drawText (QRectF {std::min (std::max (x - 50, 0.0), width () - 100.0), s.bottom () + 3, 100, 16}, Qt::AlignHCenter,
                    mhzN (hz, step < 1000 ? 4 : 3));
      }
    // traccia dello spettro
    if (!db_.isEmpty ())
      {
        auto v = db_;
        std::nth_element (v.begin (), v.begin () + v.size () / 2, v.end ());
        float const floorDb = v[v.size () / 2];
        double const lo = floorDb - 10, hi = floorDb + 50;
        QPainterPath path;
        bool first = true;
        int const w = int (s.width ());
        for (int x = 0; x < w; ++x)
          {
            double const hz0 = low_ + double (x) / w * (high_ - low_);
            double const hz1 = low_ + double (x + 1) / w * (high_ - low_);
            int b0 = int ((hz0 - f0_) / bin_), b1 = std::max (b0, int ((hz1 - f0_) / bin_));
            if (b1 < 0 || b0 >= db_.size ()) {first = true; continue;}
            b0 = std::max (0, b0);
            b1 = std::min (db_.size () - 1, b1);
            float m = db_[b0];
            for (int b = b0 + 1; b <= b1; ++b) m = std::max (m, db_[b]);
            double const y = s.bottom () - (m - lo) / (hi - lo) * s.height ();
            QPointF const pt {s.left () + x, std::max (s.top (), std::min (s.bottom (), y))};
            if (first) path.moveTo (pt); else path.lineTo (pt);
            first = false;
          }
        p.setPen (QPen {QColor {120, 220, 255}, 1.2});
        p.drawPath (path);
      }
    // marcatori dei beacon
    auto marker = [&] (double hz, QColor const& c, QString const& text, bool dashed) {
        double const x = hzToX (hz);
        if (x < s.left () - 1 || x > s.right () + 1) return;
        QPen pen {c, 1.3};
        if (dashed) pen.setStyle (Qt::DashLine);
        p.setPen (pen);
        p.drawLine (QPointF {x, s.top ()}, QPointF {x, f.bottom ()});
        p.drawText (QRectF {std::min (x + 3, s.right () - 220), s.top () - 30, 220, 14}, Qt::AlignLeft, text);
      };
    marker (qo100::kBeaconLow, QColor {170, 170, 190}, tr ("CW beacon %1").arg (mhz3 (qo100::kBeaconLow)), true);
    marker (qo100::kBeaconHigh, QColor {170, 170, 190}, tr ("beacon %1").arg (mhz3 (qo100::kBeaconHigh)), true);
    marker (qo100::kBeaconPsk, QColor {250, 204, 21}, tr ("PSK beacon %1").arg (mhz3 (qo100::kBeaconPsk)), false);
    if (found_)
      {
        double const x = hzToX (double (qo100::kBeaconPsk));
        if (x >= s.left () && x <= s.right ())
          {
            p.setPen (QColor {250, 204, 21});
            p.drawText (QRectF {std::min (x + 3, s.right () - 260), s.top () - 16, 260, 14}, Qt::AlignLeft,
                        tr ("measured %1 → %2").arg (mhzN (beaconRf_, 6),
                                                     hzSigned (beaconRf_ - qo100::kBeaconPsk)));
          }
      }
    if (dial_ > 0)
      {
        double const x = hzToX (double (dial_));
        if (x >= s.left () && x <= s.right ())
          {
            p.setPen (QPen {QColor {239, 68, 68}, 1.6});
            p.drawLine (QPointF {x, s.top ()}, QPointF {x, f.bottom ()});
            p.drawText (QRectF {x + 3, s.bottom () - 16, 200, 14}, Qt::AlignLeft,
                        tr ("RX dial %1").arg (mhz3 (double (dial_))));
          }
      }
    // cascata
    p.setRenderHint (QPainter::SmoothPixmapTransform, false);
    if (!fall_.isNull ()) p.drawImage (f, fall_);
    p.setPen (QColor {150, 160, 180});
    p.drawText (QRectF {f.left (), f.top () - 18, 300, 16}, Qt::AlignLeft, tr ("waterfall · last 60 s"));
    p.setPen (QColor {60, 70, 90});
    p.drawRect (s);
    p.drawRect (f);
  }

  void Qo100Plot::wheelEvent (QWheelEvent * e)
  {
#if QT_VERSION >= QT_VERSION_CHECK (5, 14, 0)
    double const x = e->position ().x ();
#else
    double const x = e->pos ().x ();
#endif
    double const at = xToHz (x);
    double const k = e->angleDelta ().y () > 0 ? 0.8 : 1.25;
    double lo = at - (at - low_) * k, hi = at + (high_ - at) * k;
    if (hi - lo > 2e6) return;
    setSpan (lo, hi);
  }

  void Qo100Plot::mousePressEvent (QMouseEvent * e)
  {
    if (e->button () != Qt::LeftButton) return;
    dragging_ = true;
    moved_ = false;
    dragX_ = e->pos ().x ();
  }

  void Qo100Plot::mouseMoveEvent (QMouseEvent * e)
  {
    if (!dragging_) return;
    double const dx = e->pos ().x () - dragX_;
    if (std::abs (dx) < 3 && !moved_) return;
    moved_ = true;
    double const dHz = dx / specRect ().width () * (high_ - low_);
    dragX_ = e->pos ().x ();
    setSpan (low_ - dHz, high_ - dHz);
  }

  void Qo100Plot::mouseReleaseEvent (QMouseEvent * e)
  {
    if (!dragging_) return;
    dragging_ = false;
    if (moved_) return;
    // clic = dial RX li', solo nel segmento digitale (a 100 Hz), e solo dentro lo spettro o la cascata
    if (!specRect ().united (fallRect ()).contains (e->pos ())) return;
    qint64 const hz = qint64 (std::llround (xToHz (e->pos ().x ()) / 100.0)) * 100;
    if (hz < qo100::kDigitalLow || hz > qo100::kDigitalHigh) return;
    Q_EMIT clicked (hz);
  }

  // ------------------------------------------------------------------ Qo100View
  Qo100View::Qo100View (QWidget * parent)
    : QWidget {parent, Qt::Window}
  {
    setWindowTitle (tr ("QO-100 wide view (from the SDR)"));
    setObjectName ("nbmQo100View");
    setStyleSheet ("QWidget#nbmQo100View {background: #10141e; color: #dbe2ee;} "
                   "QLabel {color: #dbe2ee;} QCheckBox {color: #dbe2ee;} "
                   "QPushButton {background: #1c2333; color: #dbe2ee; border: 1px solid #36405a; border-radius: 10px; padding: 3px 10px;} "
                   "QPushButton:checked {background: #2563eb; border-color: #2563eb;}");
    auto * v = new QVBoxLayout {this};
    auto * bar = new QHBoxLayout;
    pill_ = new QLabel {this};
    pill_->setStyleSheet ("border-radius: 10px; padding: 3px 10px; font-weight: 600;");
    offset_ = new QLabel {this};
    snr_ = new QLabel {this};
    updated_ = new QLabel {this};
    updated_->setStyleSheet ("color: #8a94a8;");
    bar->addWidget (pill_);
    bar->addWidget (offset_);
    bar->addWidget (snr_);
    bar->addWidget (updated_);
    bar->addStretch ();
    plot_ = new Qo100Plot {this};
    struct Span {char const * text; double lo, hi;};
    QList<Span> const spans {
      {QT_TR_NOOP ("Whole transponder"), double (qo100::kDownLow) - 5000, double (qo100::kDownHigh) + 5000},
      {QT_TR_NOOP ("Digital segment"), double (qo100::kDigitalLow) - 5000, double (qo100::kDigitalHigh) + 5000},
      {QT_TR_NOOP ("Around the beacon"), double (qo100::kBeaconPsk) - 12000, double (qo100::kBeaconPsk) + 12000}};
    for (auto const& sp : spans)
      {
        auto * b = new QPushButton {tr (sp.text), this};
        b->setCheckable (true);
        b->setAutoExclusive (true);
        double const lo = sp.lo, hi = sp.hi;
        connect (b, &QPushButton::clicked, this, [this, lo, hi] {plot_->setSpan (lo, hi);});
        bar->addWidget (b);
        spans_ << b;
      }
    spans_.first ()->setChecked (true);
    auto * zero = new QPushButton {tr ("Reset"), this};
    zero->setToolTip (tr ("Reset the LNB correction"));
    connect (zero, &QPushButton::clicked, this, &Qo100View::resetDrift);
    bar->addWidget (zero);
    v->addLayout (bar);
    v->addWidget (plot_, 1);
    auto * foot = new QHBoxLayout;
    auto * help = new QLabel {tr ("Click in the spectrum = move the RX dial there (only in the digital segment) · "
                                  "wheel = zoom · drag = scroll"), this};
    help->setStyleSheet ("color: #8a94a8;");
    track_ = new QCheckBox {tr ("Automatic lock to the beacon"), this};
    track_->setChecked (true);
    connect (track_, &QCheckBox::toggled, this, &Qo100View::trackToggled);
    foot->addWidget (help, 1);
    foot->addWidget (track_);
    v->addLayout (foot);
    connect (plot_, &Qo100Plot::clicked, this, &Qo100View::dialRequested);
    resize (1100, 680);
    showFix ({}, 0, 0, false, 0, 0, false, false, 0);
  }

  void Qo100View::showEvent (QShowEvent *) {Q_EMIT visibilityChanged (true);}
  void Qo100View::hideEvent (QHideEvent *) {Q_EMIT visibilityChanged (false);}

  void Qo100View::setDial (qint64 rxHz) {plot_->setDial (rxHz);}

  void Qo100View::setTrack (bool on)
  {
    QSignalBlocker b {track_};
    track_->setChecked (on);
  }

  void Qo100View::showFix (QVector<float> const& spectrumDb, double freq0Rf, double binHz, bool found, double offsetHz,
                          double snrDb, bool locked, bool inBand, double driftApplied)
  {
    if (locked)
      {
        pill_->setText (QStringLiteral ("● ") + tr ("Beacon locked"));
        pill_->setStyleSheet ("border-radius: 10px; padding: 3px 10px; font-weight: 600; background: #14532d; color: #86efac;");
      }
    else
      {
        pill_->setText (binHz <= 0 ? tr ("Waiting for the SDR") : !inBand ? tr ("Beacon outside the SDR band") : tr ("Searching for the beacon"));
        pill_->setStyleSheet ("border-radius: 10px; padding: 3px 10px; font-weight: 600; background: #713f12; color: #fde68a;");
      }
    offset_->setText (tr ("LNB offset %1").arg (hzSigned (found ? offsetHz : driftApplied)));
    snr_->setText (found ? tr ("S/N %1 dB").arg (qRound (snrDb)) : tr ("S/N —"));
    if (binHz > 0) updated_->setText (tr ("updated %1").arg (QDateTime::currentDateTimeUtc ().toString ("hh:mm:ss")));
    if (!spectrumDb.isEmpty ())
      plot_->push (spectrumDb, freq0Rf, binHz, driftApplied, double (qo100::kBeaconPsk) + offsetHz, found);
  }
}
