// SPDX-License-Identifier: GPL-3.0-or-later
#include "widgets/NbmWideWatch.hpp"
#include "widgets/NbmMshvEngine.hpp"

#include <QComboBox>
#include <QDateTime>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QTableWidget>
#include <QMenu>
#include <QVBoxLayout>
#include <QSettings>
#include <algorithm>
#include <cmath>
#include <complex>
#include "Logger.hpp"
#include "qt_helpers.hpp"

#include "moc_NbmWideWatch.cpp"

namespace nbm
{
  QList<double> WideWatch::defaultDialsMHz ()
  {
    // FT8 standard e frequenze F/H usate dalle spedizioni (HF), come punto di partenza modificabile
    return {7.074, 7.056, 10.136, 10.131, 14.074, 14.090, 18.100, 18.095, 21.074, 21.091, 24.915, 24.911, 28.074, 28.091};
  }

  WideWatch::WideWatch (QWidget * parent)
    : QWidget {parent, Qt::Window}
  {
    setWindowTitle (tr ("HF wide listening (FT8/FT4 from the SDR)"));
    resize (900, 520);
    {
      auto const w = QSettings {}.value ("NBM/N6/w").toStringList ();
      if (w.size () == 4) for (int i = 0; i < 4; ++i) w6_[i] = w[i].toDouble ();
    }
    auto * v = new QVBoxLayout {this};
    auto * row = new QHBoxLayout;
    row->addWidget (new QLabel {tr ("Frequencies (MHz)"), this});
    edit_ = new QLineEdit {this};
    edit_->setToolTip (tr ("Comma separated dial frequencies in MHz; all must fall inside the SDR band"));
    row->addWidget (edit_, 1);
    modeBox_ = new QComboBox {this};
    modeBox_->addItems ({"FT8", "FT4", "FT2"});
    row->addWidget (modeBox_);
    auto * apply = new QPushButton {tr ("Apply"), this};
    row->addWidget (apply);
    v->addLayout (row);
    // T2 (30/11): un intero segmento di banda a passi di 2,8 kHz (l'audio 200-3000 Hz di ogni canale
    // copre il passo), per scoprire le spedizioni fuori dalle frequenze standard
    auto * segRow = new QHBoxLayout;
    segRow->addWidget (new QLabel {tr ("Whole segment"), this});
    auto * segBox = new QComboBox {this};
    struct Seg {char const * name; double lo, hi;};
    static Seg const segs[] = {{"40 m  7.040-7.080", 7.040, 7.080}, {"30 m  10.130-10.145", 10.130, 10.145},
                               {"20 m  14.070-14.100", 14.070, 14.100}, {"17 m  18.090-18.110", 18.090, 18.110},
                               {"15 m  21.070-21.100", 21.070, 21.100}, {"12 m  24.905-24.925", 24.905, 24.925},
                               {"10 m  28.060-28.100", 28.060, 28.100}};
    for (auto const& g : segs) segBox->addItem (QString::fromLatin1 (g.name));
    segRow->addWidget (segBox);
    auto * fill = new QPushButton {tr ("Fill"), this};
    fill->setToolTip (tr ("Puts in the list one channel every 2.8 kHz over the whole segment; then press Apply. Channels the decoder cannot follow in time are skipped, the status line says how many"));
    segRow->addWidget (fill);
    segRow->addStretch (1);
    v->addLayout (segRow);
    connect (fill, &QPushButton::clicked, this, [this, segBox] {
        auto const& g = segs[qBound (0, segBox->currentIndex (), int (sizeof segs / sizeof segs[0]) - 1)];
        QStringList t;
        for (double f = g.lo; f < g.hi - 0.0005; f += 0.0028) t << QString::number (f, 'f', 4);
        edit_->setText (t.join (", "));
        LOG_INFO ("Ascolto a banda larga: segmento " << g.name << ", " << t.size () << " canali");
      });
    table_ = new QTableWidget {0, 6, this};
    table_->setHorizontalHeaderLabels ({tr ("UTC"), tr ("MHz"), tr ("dB"), tr ("Audio Hz"), tr ("Message"), tr ("DXCC")});
    table_->horizontalHeader ()->setSectionResizeMode (4, QHeaderView::Stretch);
    table_->verticalHeader ()->hide ();
    table_->verticalHeader ()->setDefaultSectionSize (fontMetrics ().height () + 6);
    table_->setShowGrid (false);
    table_->setEditTriggers (QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior (QAbstractItemView::SelectRows);
    table_->setToolTip (tr ("Double click: tune the radio there and put the call in DX Call · right click: spot to the DX cluster"));
    table_->setContextMenuPolicy (Qt::CustomContextMenu);
    connect (table_, &QWidget::customContextMenuRequested, this, [this] (QPoint const& p) {
        int const r = table_->rowAt (p.y ());
        if (r < 0) return;
        double const mhz = table_->item (r, 1)->text ().toDouble ();
        int const audio = table_->item (r, 3)->text ().toInt ();
        int const db = table_->item (r, 2)->text ().toInt ();
        auto const msg = table_->item (r, 4)->text ();
        auto const words = msg.split (' ', SkipEmptyParts);
        QString call;
        if (words.size () >= 2) call = words[0] == "CQ" ? words.value (words.size () >= 3 && words[1].size () <= 3 ? 2 : 1) : words[1];
        if (call.isEmpty () || call.startsWith ('<')) return;
        QMenu m;
        auto * spot = m.addAction (tr ("Spot %1 to the DX cluster…").arg (call));
        auto * tune = m.addAction (tr ("Tune the radio there"));
        auto * got = m.exec (table_->viewport ()->mapToGlobal (p));
        if (got == spot) Q_EMIT spotRequested (mhz * 1e6 + audio, call, msg, db);
        else if (got == tune) Q_EMIT tuneRequested (mhz * 1e6, audio, call);
      });
    v->addWidget (table_, 1);
    status_ = new QLabel {this};
    status_->setObjectName ("nbmMuted");
    v->addWidget (status_);
    connect (apply, &QPushButton::clicked, this, [this] {
        QList<double> d;
        for (auto const& t : edit_->text ().split (QRegularExpression {"[,; ]+"}, SkipEmptyParts))
          {
            bool ok = false;
            double const mhz = QString {t}.replace (',', '.').toDouble (&ok);
            if (ok && mhz > 0.1) d << mhz * 1e6;
          }
        mode_ = modeBox_->currentText ();
        setDialsHz (d);
        Q_EMIT dialsChanged (dials_, mode_);
      });
    connect (table_, &QTableWidget::cellDoubleClicked, this, [this] (int r, int) {
        double const mhz = table_->item (r, 1)->text ().toDouble ();
        int const audio = table_->item (r, 3)->text ().toInt ();
        auto const words = table_->item (r, 4)->text ().split (' ', SkipEmptyParts);
        QString call;
        if (words.size () >= 2) call = words[0] == "CQ" ? words.value (words.size () >= 3 && words[1].size () <= 3 ? 2 : 1) : words[1];
        Q_EMIT tuneRequested (mhz * 1e6, audio, call);
      });
  }

  WideWatch::~WideWatch () = default;

  void WideWatch::setDialsHz (QList<double> const& d)
  {
    dials_ = d;
    QStringList t;
    for (double hz : d) t << QString::number (hz / 1e6, 'f', 3);
    edit_->setText (t.join (", "));
    modeBox_->setCurrentText (mode_);
    bufs_.fill ({}, d.size ());
    periods_.fill (-1, d.size ());
    jobs_.clear ();
    skipped_ = 0;
    status_->setText (tr ("%1 channels, %2").arg (d.size ()).arg (mode_));
  }

  void WideWatch::addSamples (int index, QVector<short> const& x, qint64 utcMs)
  {
    if (index < 0 || index >= bufs_.size ()) return;
    qint64 const per = mode_ == "FT4" ? 7500 : mode_ == "FT2" ? 3750 : 15000;
    qint64 const idx = utcMs / per;
    auto& b = bufs_[index];
    if (periods_[index] >= 0 && idx != periods_[index])
      {
        if (b.size () > int (per * 12 * 0.8))   // 80% del periodo a 12 kHz
          {
            Job job;
            job.index = index;
            job.utc = QDateTime::fromMSecsSinceEpoch (periods_[index] * per, Qt::UTC).toString ("hhmmss");
            job.samples = b;
            n6Features (job);
            job.p = n6Score (job.x);
            jobs_.enqueue (job);
            if (jobs_.size () > 2 * bufs_.size ())   // il decoder non sta al passo: si salta quello con meno probabilita' di segnale (N6)
              {
                int worst = 0;
                for (int i = 1; i < jobs_.size (); ++i) if (jobs_[i].p < jobs_[worst].p) worst = i;
                jobs_.removeAt (worst);
                ++skipped_;
                status_->setText (tr ("%1 channels, %2 - %3 periods skipped: too many channels for this PC").arg (dials_.size ()).arg (mode_).arg (skipped_));
              }
          }
        b.clear ();
      }
    periods_[index] = idx;
    b += x;
    if (current_ < 0) decodeNext ();
  }

  void WideWatch::decodeNext ()
  {
    if (jobs_.isEmpty ()) {current_ = -1; return;}
    if (!engine_)
      {
        engine_ = new MshvEngine {this};
        connect (engine_.data (), &MshvEngine::decoded, this,
                 [this] (QString const& utc, double, int, int db, int df, QString const& msg, bool) {onDecoded (utc, db, df, msg);});
        connect (engine_.data (), &MshvEngine::finished, this, [this] {if (current_ >= 0) n6Learn (cur_, curDecodes_); decodeNext ();});
      }
    if (engine_->mode () != mode_) engine_->setMode (mode_);
    // N6: prima i canali con piu' probabilita' di segnale; quelli quasi certamente vuoti si saltano se c'e' coda,
    // ma uno ogni cinque si decodifica lo stesso perche' la rete continui a imparare
    int best = 0;
    for (int i = 1; i < jobs_.size (); ++i) if (jobs_[i].p > jobs_[best].p) best = i;
    for (int i = jobs_.size () - 1; i >= 0 && jobs_.size () > bufs_.size (); --i)
      if (i != best && jobs_[i].p < 0.1 && (++n6Explore_ % 5) != 0)
        {
          jobs_.removeAt (i);
          if (i < best) --best;
          ++n6Dropped_;
        }
    cur_ = jobs_.takeAt (best);
    curDecodes_ = 0;
    current_ = cur_.index;
    engine_->decodePeriod (cur_.samples.constData (), cur_.samples.size (), cur_.utc);
  }

  void WideWatch::n6Features (Job& job) const
  {
    // spettro medio a 5.86 Hz (FFT 2048 a 12 kHz) e persistenza nel tempo delle bande da 50 Hz tra 200 e 3000 Hz
    int const N = 2048;
    auto const& s = job.samples;
    int const frames = s.size () / N;
    job.x[0] = 1; job.x[1] = job.x[2] = job.x[3] = 0;
    if (frames < 8) return;
    int const b0 = 200 * N / 12000, b1 = 3000 * N / 12000;
    int const bandBins = 9;                                  // ~50 Hz, la larghezza di un segnale FT8
    int const nb = (b1 - b0) / bandBins;
    std::vector<double> avg (nb, 0.0);
    std::vector<std::vector<float>> perFrame (frames, std::vector<float> (nb, 0.f));
    std::vector<std::complex<double>> a (N);
    for (int f = 0; f < frames; ++f)
      {
        for (int i = 0; i < N; ++i)
          {
            double const win = 0.5 - 0.5 * std::cos (2 * M_PI * i / (N - 1));
            a[i] = {s[f * N + i] * win, 0.0};
          }
        // FFT radix-2 in loco
        for (int i = 1, j = 0; i < N; ++i)
          {
            int bit = N >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) std::swap (a[i], a[j]);
          }
        for (int len = 2; len <= N; len <<= 1)
          {
            std::complex<double> const wl {std::cos (-2 * M_PI / len), std::sin (-2 * M_PI / len)};
            for (int i = 0; i < N; i += len)
              {
                std::complex<double> w {1, 0};
                for (int k = 0; k < len / 2; ++k, w *= wl)
                  {
                    auto const u = a[i + k], v = a[i + k + len / 2] * w;
                    a[i + k] = u + v;
                    a[i + k + len / 2] = u - v;
                  }
              }
          }
        for (int b = 0; b < nb; ++b)
          {
            double e = 0;
            for (int k = 0; k < bandBins; ++k) e += std::norm (a[b0 + b * bandBins + k]);
            perFrame[f][b] = float (e);
            avg[b] += e;
          }
      }
    std::vector<double> sorted = avg;
    std::nth_element (sorted.begin (), sorted.begin () + nb / 2, sorted.end ());
    double const med = std::max (1e-9, sorted[nb / 2]);
    int occupied = 0, top = 0;
    double maxDb = 0;
    for (int b = 0; b < nb; ++b)
      {
        double const db = 10 * std::log10 (std::max (1e-9, avg[b]) / med);
        if (db > 2) ++occupied;
        if (db > maxDb) {maxDb = db; top = b;}
      }
    // persistenza: in quante finestre la banda piu' forte resta sopra il fondo (FT8 ~85%, un disturbo impulsivo poche)
    double const frameMed = med / frames;
    int on = 0;
    for (int f = 0; f < frames; ++f) if (perFrame[f][top] > 1.6 * frameMed) ++on;
    job.x[1] = float (occupied) / nb;
    job.x[2] = float (std::min (30.0, maxDb));
    job.x[3] = float (on) / frames;
  }

  double WideWatch::n6Score (float const * x) const
  {
    double z = 0;
    for (int i = 0; i < 4; ++i) z += w6_[i] * x[i];
    return 1.0 / (1.0 + std::exp (-z));
  }

  void WideWatch::n6Learn (Job const& job, int decodes)
  {
    double const t = decodes > 0 ? 1.0 : 0.0;
    double const p = n6Score (job.x);
    double const lr = 0.05;
    for (int i = 0; i < 4; ++i) w6_[i] += lr * (t - p) * job.x[i];
    QSettings st;
    st.setValue ("NBM/N6/w", QStringList {QString::number (w6_[0]), QString::number (w6_[1]), QString::number (w6_[2]), QString::number (w6_[3])});
    LOG_INFO ("N6 canale " << job.index << " p=" << p << " decodifiche=" << decodes << " occ=" << job.x[1] << " picco=" << job.x[2] << "dB pers=" << job.x[3]
               << " saltati=" << n6Dropped_);
  }

  void WideWatch::onDecoded (QString const& utc, int db, int df, QString const& message)
  {
    if (current_ < 0 || current_ >= dials_.size ()) return;
    double const rf = dials_[current_];
    bool isNew = false;
    QString const words = message.simplified ();
    auto const w = words.split (' ');
    QString call = w.value (0) == "CQ" ? (w.size () >= 3 && w[1].size () <= 3 && w.size () >= 4 ? w[2] : w.value (1)) : w.value (1);
    QString const country = countryOf ? countryOf (call, &isNew) : QString {};
    table_->insertRow (0);
    QStringList const cols {utc.left (6), QString::number (rf / 1e6, 'f', 3), QString::number (db), QString::number (df), words, country};
    for (int c = 0; c < cols.size (); ++c)
      {
        auto * it = new QTableWidgetItem {cols[c]};
        if (isNew) it->setBackground (QColor {0xc0, 0x00, 0xc0, 60});            // DXCC nuovo, come i colori delle decodifiche
        if (w.value (0) == "CQ") {QFont f = it->font (); f.setBold (true); it->setFont (f);}
        table_->setItem (0, c, it);
      }
    while (table_->rowCount () > 500) table_->removeRow (table_->rowCount () - 1);
    ++decodes_;
    ++curDecodes_;
    status_->setText (tr ("%1 channels, %2 · %3 decodes · last %4 on %5 MHz").arg (dials_.size ()).arg (mode_).arg (decodes_)
                      .arg (call).arg (rf / 1e6, 0, 'f', 3));
    Q_EMIT spotted (utc, rf, db, words);
  }
}
