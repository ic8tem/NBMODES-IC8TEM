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
            jobs_.enqueue ({index, QDateTime::fromMSecsSinceEpoch (periods_[index] * per, Qt::UTC).toString ("hhmmss"), b});
            if (jobs_.size () > 2 * bufs_.size ())   // il decoder non sta al passo: si salta il piu' vecchio
              {
                jobs_.dequeue ();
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
        connect (engine_.data (), &MshvEngine::finished, this, [this] {decodeNext ();});
      }
    if (engine_->mode () != mode_) engine_->setMode (mode_);
    auto const job = jobs_.dequeue ();
    current_ = job.index;
    engine_->decodePeriod (job.samples.constData (), job.samples.size (), job.utc);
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
    status_->setText (tr ("%1 channels, %2 · %3 decodes · last %4 on %5 MHz").arg (dials_.size ()).arg (mode_).arg (decodes_)
                      .arg (call).arg (rf / 1e6, 0, 'f', 3));
    Q_EMIT spotted (utc, rf, db, words);
  }
}
