// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmPingDisplay.hpp"
#include "lib/nbm_pingfeatures.hpp"

#include <algorithm>
#include <cmath>
#include <complex>
#include <QCheckBox>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QListWidget>
#include <QScrollBar>
#include <QColor>
#include <QPointF>
#include <QMenu>
#include <QPushButton>
#include <QRegularExpression>
#include <QSignalBlocker>
#include <QSettings>
#include <QSlider>
#include <QVBoxLayout>

namespace nbm
{
  namespace
  {
    void fft (std::vector<std::complex<float>> & a)
    {
      int const n = int (a.size ());
      for (int i = 1, j = 0; i < n; ++i)
        {
          int bit = n >> 1;
          for (; j & bit; bit >>= 1) j ^= bit;
          j ^= bit;
          if (i < j) std::swap (a[i], a[j]);
        }
      for (int len = 2; len <= n; len <<= 1)
        {
          float const ang = -2.f * float (M_PI) / len;
          std::complex<float> const wl {std::cos (ang), std::sin (ang)};
          for (int i = 0; i < n; i += len)
            {
              std::complex<float> w {1.f, 0.f};
              for (int j = 0; j < len / 2; ++j)
                {
                  auto const u = a[i + j], v = a[i + j + len / 2] * w;
                  a[i + j] = u + v;
                  a[i + j + len / 2] = u - v;
                  w *= wl;
                }
            }
        }
    }

    QRgb colour (float v)   // 0 = rumore (blu del bozzetto), 1 = segnale forte (giallo)
    {
      v = std::max (0.f, std::min (1.f, v));
      QColor const a {0x22, 0x34, 0xa8}, b {0x5c, 0xb8, 0x7a}, c {0xf6, 0xe0, 0x5a};
      auto mix = [] (QColor const& x, QColor const& y, float t) {
          return qRgb (int (x.red () + (y.red () - x.red ()) * t), int (x.green () + (y.green () - x.green ()) * t),
                       int (x.blue () + (y.blue () - x.blue ()) * t));
        };
      return v < 0.5f ? mix (a, b, v * 2) : mix (b, c, (v - 0.5f) * 2);
    }
  }

  void PingPeriod::clear ()
  {
    samples.clear ();
    waterfall = QImage {};
    power.clear ();
    columns = 0;
    decodes.clear ();
    noiseDb = 0.f;
    segs.clear ();
    segColumns = -1;
  }

  // ---------------------------------------------------------------- pannello (ingrandimento o periodo intero)
  class PingPanel final : public QWidget
  {
  public:
    PingPanel (PingDisplay * owner, bool zoom, bool prev = false)
      : QWidget {owner}
      , owner_ {owner}
      , zoom_ {zoom}
      , prev_ {prev}
    {
      setMinimumHeight (zoom ? 190 : 190);
      setMouseTracking (true);
      setCursor (zoom ? Qt::ArrowCursor : Qt::CrossCursor);
    }

  protected:
    void paintEvent (QPaintEvent *) override
    {
      QPainter p {this};
      p.fillRect (rect (), QColor {0x0c, 0x10, 0x1c});
      auto const& per = prev_ ? owner_->previous_ : owner_->shown ();
      double const T = per.trPeriod > 0 ? per.trPeriod : 30.0;
      double a = 0, b = T;
      if (zoom_)
        {
          if (owner_->selT0_ < 0) {a = 0; b = std::min (3.0, T);}
          else
            {
              double const c = (owner_->selT0_ + owner_->selT1_) / 2, half = std::max (1.5, (owner_->selT1_ - owner_->selT0_) / 2 + 0.6);
              a = std::max (0.0, c - half);
              b = std::min (T, c + half);
            }
        }
      int const left = 44, right = width () - 14, axisH = 18, wfTop = axisH + 2;
      int const wfH = int ((height () - wfTop) * 0.58), pwTop = wfTop + wfH, pwH = height () - pwTop - 4;
      auto X = [&] (double t) {return left + (t - a) / (b - a) * (right - left);};
      // asse dei tempi
      p.setPen (QColor {0xc8, 0xd0, 0xe0});
      QFont f = font ();
      f.setPointSizeF (f.pointSizeF () * 0.85);
      p.setFont (f);
      double const step = (b - a) > 10 ? 1.0 : (b - a) > 4 ? 0.5 : 1.0;
      for (double t = std::ceil (a / step) * step; t <= b + 1e-6; t += step)
        {
          int const x = int (X (t));
          p.drawLine (x, axisH - 5, x, axisH);
          if (zoom_ || std::fabs (t - std::round (t)) < 1e-6)
            p.drawText (QRect {x - 20, 0, 40, axisH - 5}, Qt::AlignCenter, QString::number (t, 'g', 3));
        }
      QRect const wf {left, wfTop, right - left, wfH};
      p.fillRect (wf, QColor {0x22, 0x34, 0xa8});
      if (per.columns > 0 && !per.waterfall.isNull ())
        {
          int const c0 = std::max (0, int (a * 100)), c1 = std::min (per.columns, int (b * 100));
          if (c1 > c0)
            {
              QRect src {c0, 0, c1 - c0, per.waterfall.height ()};
              QRectF dst {X (c0 / 100.0), double (wfTop), X (c1 / 100.0) - X (c0 / 100.0), double (wfH)};
              p.drawImage (dst, per.waterfall, src);
            }
          // curva di potenza
          QRect const pw {left, pwTop, right - left, pwH};
          p.fillRect (pw, Qt::black);
          QPainterPath path;
          QPainterPath fill;
          float const lo = per.noiseDb - 2.f - float (owner_->curveLevelDb_), hi = per.noiseDb + 24.f - float (owner_->curveLevelDb_);
          bool first = true;
          for (int c = c0; c < c1; ++c)
            {
              double const y = pwTop + pwH - (std::max (lo, std::min (hi, per.power[c])) - lo) / (hi - lo) * (pwH - 4);
              double const x = X (c / 100.0);
              if (first) {path.moveTo (x, y); fill.moveTo (x, pwTop + pwH); first = false;}
              path.lineTo (x, y);
              fill.lineTo (x, y);
            }
          if (!first)
            {
              fill.lineTo (X ((c1 - 1) / 100.0), pwTop + pwH);
              fill.closeSubpath ();
              p.fillPath (fill, QColor {0x1e, 0x3a, 0x8a, 200});
              p.setPen (QPen {Qt::white, 1.2});
              p.drawPath (path);
            }
        }
      // decodifiche: linee rosse tratteggiate e "Dec N"
      for (auto const& d : per.decodes)
        {
          if (d.t < a || d.t > b) continue;
          int const x = int (X (d.t));
          p.setPen (QPen {QColor {0xff, 0x4d, 0x4d}, 1, Qt::DashLine});
          p.drawLine (x, wfTop, x, height () - 4);
          p.setPen (Qt::white);
          QFont bf = f;
          bf.setBold (true);
          p.setFont (bf);
          p.drawText (x + 3, wfTop + 12, QString {"Dec %1"}.arg (d.number));
          p.setFont (f);
        }
      // N1: zone trovate dalla rete (arancio: meteora, viola: aereo)
      for (auto const& z : per.autoZones)
        {
          if (z.t1 < a || z.t0 > b) continue;
          p.setPen (QPen {z.cls == Meteor ? QColor {0xff, 0x9f, 0x1c} : QColor {0xc0, 0x84, 0xfc}, 1, Qt::DotLine});
          p.setBrush (Qt::NoBrush);
          p.drawRect (QRectF {X (z.t0), double (wfTop) + 2, std::max (3.0, X (z.t1) - X (z.t0)), double (wfH) - 4});
          if (!zoom_)
            p.drawText (QPointF {X (z.t0), double (wfTop + wfH - 4)},
                        QString {"%1 %2"}.arg (z.cls == Meteor ? QObject::tr ("met.") : QObject::tr ("air.")).arg (z.p, 0, 'f', 2));
        }
      // finestra scelta: verde = stretta (clic sinistro), azzurra tratteggiata = doppia (clic destro)
      double const s0 = prev_ ? owner_->prevSelT0_ : owner_->selT0_, s1 = prev_ ? owner_->prevSelT1_ : owner_->selT1_;
      bool const sw = prev_ ? owner_->prevSelWide_ : owner_->selWide_;
      if (!zoom_ && s0 >= 0)
        {
          QRectF const r {X (s0), double (wfTop), X (s1) - X (s0), double (height () - wfTop - 3)};
          p.setPen (sw ? QPen {QColor {0xb4, 0xc8, 0xff}, 2, Qt::DashLine} : QPen {QColor {0x3c, 0xd0, 0x6e}, 2});
          p.setBrush (Qt::NoBrush);
          p.drawRect (r);
        }
      if (per.columns == 0)
        {
          p.setPen (QColor {0xc8, 0xd0, 0xe0});
          p.drawText (wf, Qt::AlignCenter, prev_ ? QObject::tr ("no previous period yet")
                                                 : QObject::tr ("waiting for audio (MSK144, monitor on)"));
        }
    }

    void mousePressEvent (QMouseEvent * e) override
    {
      if (zoom_) return;
      auto const& per = prev_ ? owner_->previous_ : owner_->shown ();
      if (per.columns == 0) return;
      int const left = 44, right = width () - 14;
      double const T = per.trPeriod > 0 ? per.trPeriod : 30.0;
      double const t = (e->pos ().x () - left) / double (right - left) * T;
      if (t < 0 || t > T) return;
      bool const wide = e->button () == Qt::RightButton;
      double const half = wide ? 2.4 : 0.6;   // stretta ~1,2 s, doppia ~4,8 s come nel bozzetto
      double const t0 = std::max (0.0, t - half * (wide ? 0.3 : 0.4)), t1 = std::min (T, t + half * (wide ? 1.7 : 1.6));
      if (prev_) owner_->selectPrevious (t0, t1, wide);
      else owner_->select (t0, t1, wide);
    }

  private:
    PingDisplay * owner_;
    bool zoom_;
    bool prev_;
  };

  // ---------------------------------------------------------------- finestra
  PingDisplay::PingDisplay (QWidget * parent)
    : QWidget {parent, Qt::Window}
  {
    setWindowTitle (tr ("Meteor scatter display"));
    // IC8TEM-Claude (6/12, IC8TEM: «la finestra dei ping, pure con la schermata scura, rimane a sfondo chiaro»):
    // una QWidget finestra non e' QDialog/QMainWindow, il tema la riconosce da questa proprieta'
    setProperty ("nbmWindow", true);
    // IC8TEM-Claude (6/12, tema scuro): finestra a se' (QWidget, non QDialog): senza nome e fondo con stile
    // restava grigio chiaro di sistema con le scritte chiare del tema scuro (illeggibili); ora prende @back@
    setObjectName ("nbmPingDisplay");
    setAttribute (Qt::WA_StyledBackground);
    resize (1240, 880);
    auto * v = new QVBoxLayout {this};
    v->setSpacing (8);
    auto * head = new QHBoxLayout;
    auto * title = new QLabel {tr ("Meteor scatter display"), this};
    title->setObjectName ("nbmCardTitle");
    head->addWidget (title);
    for (auto const m : {"MSK144", "MSKMS", "FSK441", "JTMS", "ISCAT", "JT6M"})
      {
        auto * b = new QPushButton {m, this};
        b->setObjectName (QString {"nbmPingMode_"} + m);
        b->setCheckable (true);
        b->setChecked (QString {m} == "MSK144");
        b->setAutoExclusive (true);
        bool const mshv = QString {m} != "MSK144";
        if (mshv) b->setToolTip (tr ("Reception and transmission with the MSHV decoder and generator (LZ2HV); the radio stays on the MSK144 frequency settings"));
        connect (b, &QPushButton::toggled, this, [this, m] (bool on) {
            if (!on) return;
            msMode_ = QString {m} == "ISCAT" ? QString {"ISCAT-B"} : QString {m};
            Q_EMIT msModeChanged (msMode_);
          });
        // IC8TEM-Claude (6/12): pillole dei modi con i colori del tema (come la striscia dei modi), non piu' blu fisso
        b->setProperty ("nbmPill", true);
        head->addWidget (b);
      }
    auto * note = new QLabel {tr ("same view for all MS modes, as in MSHV"), this};
    note->setObjectName ("nbmMuted");
    head->addWidget (note);
    head->addStretch (1);
    zap_ = new QCheckBox {tr ("ZAP carriers"), this};
    zap_->setToolTip (tr ("Fixed carriers (birdies, spurs) inside the audio band are found from the average spectrum "
                          "and removed with narrow notches before the decoder (MSK144)."));
    nb_ = new QCheckBox {tr ("NB2 (spares the pings)"), this};
    nb_->setToolTip (tr ("Only short impulses (up to about 8 ms) far above the noise are blanked; "
                         "a longer rise like a ping is left untouched (MSK144)."));
    for (auto * c : {zap_, nb_})
      {
        head->addWidget (c);
        connect (c, &QCheckBox::toggled, this, [this] {Q_EMIT cleaningChanged (zap_->isChecked (), nb_->isChecked ());});
      }
    auto_ = new QCheckBox {tr ("Auto (neural network)"), this};
    auto_->setToolTip (tr ("N1: at the end of each period a small neural network finds meteor and aircraft pings "
                           "(not sparks or carriers) and decodes those areas by itself, as with a left click."));
    head->addWidget (auto_);
    connect (auto_, &QCheckBox::toggled, this, [this] (bool on) {Q_EMIT autoChanged (on);});
    periodBtn_ = new QPushButton {tr ("Previous period"), this};
    periodBtn_->setCheckable (true);
    connect (periodBtn_, &QPushButton::toggled, this, [this] (bool on) {
        showPrevious_ = on;
        selT0_ = selT1_ = -1;
        refreshList ();
        update ();
      });
    head->addWidget (periodBtn_);
    auto * mainBtn = new QPushButton {tr ("Main window"), this};
    connect (mainBtn, &QPushButton::clicked, this, &PingDisplay::mainWindowRequested);
    head->addWidget (mainBtn);
    v->addLayout (head);

    auto section = [this, v] (QLabel *& titleOut, QString const& right) {
        auto * h = new QHBoxLayout;
        titleOut = new QLabel {this};
        titleOut->setTextFormat (Qt::RichText);
        h->addWidget (titleOut);
        h->addStretch (1);
        auto * r = new QLabel {right, this};
        r->setTextFormat (Qt::RichText);
        r->setObjectName ("nbmMuted");
        h->addWidget (r);
        v->addLayout (h);
      };
    // IC8TEM-Claude (8/12, IC8TEM: «lo spettrogramma del ping selezionato non lo voglio vedere»): l'ingrandimento resta
    // come oggetto (titolo e aggiornamenti) ma non si mostra; al suo posto il livello della riga bianca
    zoomTitle_ = new QLabel {this};
    zoomTitle_->hide ();
    zoom_ = new PingPanel {this, true};
    zoom_->hide ();
    {
      auto * lv = new QHBoxLayout;
      auto * ll = new QLabel {QString {"<b>%1</b>"}.arg (tr ("White line level")), this};
      ll->setToolTip (tr ("Raises or lowers only the drawing of the white power curve; decoding does not change. The «0 dB» button resets it."));
      lv->addWidget (ll);
      auto * sl = new QSlider {Qt::Horizontal, this};
      sl->setRange (-20, 20);
      sl->setPageStep (2);
      sl->setFixedWidth (260);
      sl->setToolTip (ll->toolTip ());
      curveLevelDb_ = QSettings {}.value ("NBM/PingDisplay/CurveLevelDb", 0).toInt ();
      sl->setValue (int (curveLevelDb_));
      auto * val = new QLabel {this};
      val->setMinimumWidth (54);
      auto show = [val] (int db) {val->setText (QString {"%1%2 dB"}.arg (db > 0 ? "+" : "").arg (db));};
      show (sl->value ());
      connect (sl, &QSlider::valueChanged, this, [this, show] (int db) {
          curveLevelDb_ = db;
          show (db);
          QSettings {}.setValue ("NBM/PingDisplay/CurveLevelDb", db);
          if (full_) full_->update ();
          if (prev_) prev_->update ();
        });
      auto * zero = new QPushButton {QStringLiteral ("0 dB"), this};
      zero->setToolTip (tr ("Back to 0 dB"));
      connect (zero, &QPushButton::clicked, sl, [sl] {sl->setValue (0);});
      lv->addWidget (sl);
      lv->addWidget (val);
      lv->addWidget (zero);
      lv->addStretch (1);
      v->addLayout (lv);
    }
    section (fullTitle_, QString {"<span style='color:#3cd06e'>▭ %1</span> · <span style='color:#7f9cf5'>⬚ %2</span>"}
             .arg (tr ("left click: narrow window"), tr ("right click: double window")));
    full_ = new PingPanel {this, false};
    v->addWidget (full_, 1);
    // IC8TEM-Claude (7/12, IC8TEM: «oltre al periodo corrente anche lo spettrogramma del periodo precedente, cosi' posso
    // verificare pure sul periodo precedente se ci siano delle decodifiche»): sempre visibile, clic come sopra
    section (prevTitle_, QString {"<span style='color:#3cd06e'>▭ %1</span> · <span style='color:#7f9cf5'>⬚ %2</span>"}
             .arg (tr ("left click: narrow window"), tr ("right click: double window")));
    prev_ = new PingPanel {this, false, true};
    v->addWidget (prev_, 1);
    auto * lh = new QHBoxLayout;
    auto * lt = new QLabel {QString {"<b>%1</b>"}.arg (tr ("Ping decodes")), this};
    lh->addWidget (lt);
    lh->addStretch (1);
    auto * cols = new QLabel {tr ("Dec · UTC · t (s) · dB · ms · DF · Message"), this};
    cols->setObjectName ("nbmMuted");
    lh->addWidget (cols);
    v->addLayout (lh);
    // IC8TEM-Claude (6/12, voce 9d): elenco di tutti i ping del periodo, decodificati e no. Doppio clic = decodifica
    // la zona (finestra stretta), tasto destro = finestra stretta o doppia; sulle righe decodificate il doppio
    // clic ingrandisce il ping
    list_ = new QListWidget {this};
    list_->setFont (QFontDatabase::systemFont (QFontDatabase::FixedFont));
    list_->setMaximumHeight (150);
    list_->setToolTip (tr ("Double click: decode this ping (narrow window) · right click: narrow or double window"));
    list_->setContextMenuPolicy (Qt::CustomContextMenu);
    connect (list_, &QListWidget::itemDoubleClicked, this, [this] (QListWidgetItem * it) {listPick (it, false, false);});
    connect (list_, &QWidget::customContextMenuRequested, this, [this] (QPoint const& pos) {
        auto * it = list_->itemAt (pos);
        if (!it || it->data (Qt::UserRole).isNull ()) return;
        QMenu m {this};
        auto * narrow = m.addAction (tr ("Decode this ping (narrow window)"));
        auto * wide = m.addAction (tr ("Decode this ping (double window)"));
        auto * chosen = m.exec (list_->viewport ()->mapToGlobal (pos));
        if (chosen == narrow) listPick (it, false, true);
        else if (chosen == wide) listPick (it, true, true);
      });
    v->addWidget (list_);
    // IC8TEM-Claude (8/12, IC8TEM: «il pannello decodifiche dei ping non mi serve più»): titolo ed elenco nascosti (l'elenco
    // resta come oggetto: lo usano la decodifica automatica e i conteggi); resta la riga della statistica di sessione
    lt->hide ();
    cols->hide ();
    list_->hide ();
    stats_ = new QLabel {this};
    stats_->setObjectName ("nbmMuted");
    stats_->setWordWrap (true);
    v->addWidget (stats_);
    refreshList ();
  }

  void PingDisplay::setCleaning (bool zap, bool nb)
  {
    QSignalBlocker b1 {zap_}, b2 {nb_};
    zap_->setChecked (zap);
    nb_->setChecked (nb);
  }

  void PingDisplay::setAuto (bool on)
  {
    QSignalBlocker b {auto_};
    auto_->setChecked (on);
  }

  bool PingDisplay::autoOn () const {return auto_->isChecked ();}

  void PingDisplay::runAuto (PingPeriod & p)
  {
    // N1 (30/11 sera): la prima rete dice che cos'e' ogni zona (meteora, aereo, scintilla, portante),
    // la seconda quanto e' probabile che si decodifichi; si provano le 4 zone piu' promettenti.
    // Misura su 60 periodi simulati con ZAP+NB2: 48/60 decodificati come il periodo intero in Deep
    // (prima 44/60 con la sola classe), in 30 s di CPU invece di 686 s.
    p.autoZones.clear ();
    autoPeriod_ = &p;
    struct Cand {double q; PingSegment seg; int cls; float prob;};
    QVector<Cand> cands;
    for (auto const& seg : pingSegments (p.samples.constData (), p.samples.size (), 1.5))
      {
        float prob[kPingClasses];
        pingClassify (seg, prob);
        int best = 0;
        for (int i = 1; i < kPingClasses; ++i) if (prob[i] > prob[best]) best = i;
        float const q = pingDecodability (seg, prob);
        if (q < 0.05f) continue;
        cands << Cand {q, seg, best, prob[best]};
      }
    std::sort (cands.begin (), cands.end (), [] (Cand const& a, Cand const& b) {return a.q > b.q;});
    int picks = 0;
    for (auto const& c : cands)
      {
        if (picks >= 4) break;
        p.autoZones << PingPeriod::Auto {c.seg.t0, c.seg.t1, c.cls, c.prob};
        bool decoded = false;
        for (auto const& d : p.decodes) decoded = decoded || (d.t > c.seg.t0 - 0.5 && d.t < c.seg.t1 + 0.5);
        if (decoded) continue;
        ++picks;
        Q_EMIT pick (std::max (0.0, c.seg.t0 - 0.1), std::min (p.trPeriod, c.seg.t1 + 0.1), false);
      }
    autoPeriod_ = nullptr;
  }

  PingPeriod const& PingDisplay::shown () const {return showPrevious_ ? previous_ : current_;}

  void PingDisplay::addDecode (PingDecode d)
  {
    auto & per = (current_.utc == d.utc || previous_.utc != d.utc) ? current_ : previous_;
    for (auto const& e : per.decodes)
      if (e.message == d.message && std::fabs (e.t - d.t) < 0.3) return;
    d.number = per.decodes.size () + 1;
    if (!d.durationMs) d.durationMs = pingDurationMs (per, d.t);
    per.decodes << d;
    refreshList ();
    zoom_->update ();
    full_->update ();
    prev_->update ();
  }

  void PingDisplay::setMode (QString const& mode)
  {
    if (auto * b = findChild<QPushButton *> ("nbmPingMode_MSK144")) b->setChecked (mode == "MSK144");
  }

  void PingDisplay::feed (short const * d2, int k, QString const& utc, double trPeriod)
  {
    if (!d2 || k <= 0) return;
    if (k < lastK_ || utc != current_.utc)
      {
        if (current_.columns > 0)
          {
            if (auto_->isChecked ()) runAuto (current_);
            Q_EMIT periodCompleted (current_);
            // IC8TEM-Claude (6/12, voce 9d): il periodo che esce del tutto (le righe della doppia passata e dei
            // clic arrivano anche dopo la sua fine) entra nella statistica della sessione
            accountPeriod (previous_);
            previous_ = current_;
            if (!showPrevious_) selT0_ = selT1_ = -1;
            prevSelT0_ = prevSelT1_ = -1;
            prev_->update ();
            refreshList ();
          }
        current_.clear ();
        liveTried_.clear ();
        liveCols_ = 0;
        current_.utc = utc;
        current_.trPeriod = trPeriod;
        lastK_ = 0;
      }
    int const n = std::min (k, int (trPeriod * 12000));
    if (current_.samples.size () < n)
      {
        int const from = current_.samples.size ();
        current_.samples.resize (n);
        std::copy (d2 + from, d2 + n, current_.samples.begin () + from);
      }
    lastK_ = k;
    compute (current_, n);
    if (!showPrevious_ && isVisible ()) {zoom_->update (); full_->update ();}
    // IC8TEM-Claude (6/12, voce 9d): i ping nuovi del periodo compaiono nell'elenco (al piu' una volta al secondo)
    if (isVisible () && current_.columns - current_.segColumns >= 100) refreshList ();
    // IC8TEM-Claude (7/12): ogni secondo, i ping appena finiti si decodificano subito come col clic
    if (current_.columns - liveCols_ >= 100) {liveCols_ = current_.columns; runLive ();}
  }

  // IC8TEM-Claude (7/12, IC8TEM: «in msk144 i ping che rilevi col metodo wsjt-x li voglio vedere subito»; dal registro
  // del 7/12: il ping a 6,1 s del periodo 194730 l'ha trovato solo il clic destro alle 19:47:43, il decoder in tempo
  // reale no, e le righe di fine periodo sono arrivate alle 19:48:01). Un ping sopra il rumore, appena finito, si
  // decodifica col metodo del clic (WSJT-X, msk144 sul tratto): prima la finestra stretta del clic sinistro, poi, se
  // non e' uscito niente, la finestra doppia del clic destro appena l'audio la copre. Al piu' 12 ping per periodo.
  void PingDisplay::runLive ()
  {
    auto & p = current_;
    if (msMode_ != "MSK144" || p.samples.size () < 7168) return;
    double const now = p.samples.size () / 12000.0;
    double const T = p.trPeriod > 0 ? p.trPeriod : 30.0;
    for (auto const& g : pingSegments (p.samples.constData (), p.samples.size (), 4.0))
      {
        if (g.t1 > now - 0.3) continue;   // ping ancora in corso
        bool decoded = false;
        for (auto const& d : p.decodes) decoded = decoded || (d.t > g.t0 - 0.5 && d.t < g.t1 + 0.5);
        if (decoded) continue;
        LiveTry * lt = nullptr;
        for (auto & l : liveTried_) if (std::fabs (l.t0 - g.t0) < 0.3) lt = &l;
        if (!lt)
          {
            if (liveTried_.size () >= 12) continue;
            liveTried_ << LiveTry {g.t0, 0};
            lt = &liveTried_.last ();
          }
        double t0 = 0, t1 = 0;
        bool wide = false;
        if (lt->stage == 0)
          {
            t0 = std::max (0.0, g.t0 - 0.24);
            t1 = std::min (T, std::max (g.t1 + 0.1, g.t0 + 0.96));
          }
        else if (lt->stage == 1 && now >= std::min (T, g.t0 + 4.08))
          {
            t0 = std::max (0.0, g.t0 - 0.72);
            t1 = std::min (T, g.t0 + 4.08);
            wide = true;
          }
        else continue;
        if (t1 > now) t1 = now;
        ++lt->stage;
        autoPeriod_ = &p;
        livePicking_ = true;
        Q_EMIT pick (t0, t1, wide);
        livePicking_ = false;
        autoPeriod_ = nullptr;
      }
  }

  void PingDisplay::compute (PingPeriod & p, int upTo)
  {
    int const total = int (p.trPeriod * 100);
    if (p.waterfall.isNull ())
      {
        p.waterfall = QImage {total, kBins, QImage::Format_RGB32};
        p.waterfall.fill (colour (0.f));
        p.power.fill (-200.f, total);
      }
    std::vector<std::complex<float>> buf (kFft);
    static std::vector<float> window;
    if (window.empty ())
      for (int i = 0; i < kFft; ++i) window.push_back (0.5f - 0.5f * std::cos (2 * float (M_PI) * i / (kFft - 1)));
    std::vector<float> col (kBins);
    while (p.columns < total && p.columns * kHop + kFft <= upTo)
      {
        int const s0 = p.columns * kHop;
        for (int i = 0; i < kFft; ++i) buf[i] = {p.samples[s0 + i] * window[i], 0.f};
        fft (buf);
        double sum = 0;
        for (int b = 0; b < kBins; ++b)
          {
            float const pw = std::norm (buf[b]) + 1e-3f;
            col[b] = 10.f * std::log10 (pw);
            if (b >= 9 && b <= 119) sum += pw;   // 200-2800 Hz
          }
        p.power[p.columns] = float (10.0 * std::log10 (sum + 1e-3));
        // rumore: mediana delle colonne e dei bin gia' calcolati (aggiornata ogni secondo)
        if (p.columns % 100 == 0 || p.noiseDb == 0.f)
          {
            std::vector<float> pv (p.power.begin (), p.power.begin () + p.columns + 1);
            std::nth_element (pv.begin (), pv.begin () + pv.size () / 2, pv.end ());
            p.noiseDb = pv[pv.size () / 2];
          }
        float const binNoise = p.noiseDb - 10.f * std::log10 (111.f);
        for (int b = 0; b < kBins; ++b)
          p.waterfall.setPixel (p.columns, kBins - 1 - b, colour ((col[b] - binNoise - 3.f) / 22.f));
        ++p.columns;
      }
  }

  int PingDisplay::pingDurationMs (PingPeriod const& p, double t) const
  {
    if (p.columns == 0) return 0;
    int c = std::max (0, std::min (p.columns - 1, int (t * 100)));
    // il picco vicino al tempo della decodifica, poi quanto resta sopra il rumore + 3 dB
    int best = c;
    for (int i = std::max (0, c - 30); i < std::min (p.columns, c + 60); ++i) if (p.power[i] > p.power[best]) best = i;
    float const thr = p.noiseDb + 3.f;
    if (p.power[best] < thr) return 0;
    int a = best, b = best;
    while (a > 0 && p.power[a - 1] >= thr) --a;
    while (b < p.columns - 1 && p.power[b + 1] >= thr) ++b;
    return (b - a + 1) * 10;
  }

  void PingDisplay::addDecodeLine (QString const& line, bool picked)
  {
    // (i6,i4,f5.1,i5,a4,a37): utc, dB, t, DF, simbolo, messaggio
    QString const l = QString {line}.remove (QChar {0}).replace ('\n', ' ');
    if (l.size () < 28) return;
    PingDecode d;
    d.utc = l.left (6).trimmed ();
    d.snr = l.mid (6, 4).trimmed ().toInt ();
    d.t = l.mid (10, 5).trimmed ().toDouble ();
    d.df = l.mid (15, 5).trimmed ().toInt ();
    d.message = l.mid (24).trimmed ();
    d.picked = picked;
    if (d.message.isEmpty ()) return;
    auto & per = (current_.utc == d.utc || previous_.utc != d.utc) ? current_ : previous_;
    for (auto const& e : per.decodes)
      if (e.message == d.message && std::fabs (e.t - d.t) < 0.3) return;
    d.number = per.decodes.size () + 1;
    d.durationMs = pingDurationMs (per, d.t);
    per.decodes << d;
    refreshList ();
    zoom_->update ();
    full_->update ();
    prev_->update ();
  }

  // IC8TEM-Claude (7/12): clic sullo spettrogramma del periodo precedente: si decodifica quel periodo, la vista sopra resta
  void PingDisplay::selectPrevious (double t0, double t1, bool wide)
  {
    if (previous_.columns == 0) return;
    prevSelT0_ = t0;
    prevSelT1_ = t1;
    prevSelWide_ = wide;
    prev_->update ();
    autoPeriod_ = &previous_;
    Q_EMIT pick (t0, t1, wide);
    autoPeriod_ = nullptr;
    prev_->update ();
  }

  void PingDisplay::select (double t0, double t1, bool wide)
  {
    selT0_ = t0;
    selT1_ = t1;
    selWide_ = wide;
    refreshList ();
    zoom_->update ();
    full_->update ();
    prev_->update ();
    Q_EMIT pick (t0, t1, wide);
  }

  void PingDisplay::refreshList ()
  {
    auto const& per = shown ();
    double const T = per.trPeriod > 0 ? per.trPeriod : 30.0;
    if (selT0_ >= 0)
      zoomTitle_->setText (QString {"<b>%1</b> · %2"}.arg (tr ("Selected ping"),
                             tr ("zoom of the area clicked below (%1–%2 s)").arg (selT0_, 0, 'f', 1).arg (selT1_, 0, 'f', 1)));
    else
      zoomTitle_->setText (QString {"<b>%1</b> · %2"}.arg (tr ("Selected ping"), tr ("click on a ping below")));
    prevTitle_->setText (QString {"<b>%1</b> · %2"}.arg (tr ("Previous period"), previous_.utc.isEmpty () ? "—" : previous_.utc));
    fullTitle_->setText (QString {"<b>%1</b> · %2 · 0–%3 s%4"}.arg (tr ("Whole period"), per.utc.isEmpty () ? "—" : per.utc)
                         .arg (T, 0, 'f', 0).arg (showPrevious_ ? QString {" · "} + tr ("previous") : QString {}));
    // IC8TEM-Claude (6/12, voce 9d): righe in ordine di tempo, decodifiche e ping non decodificati insieme
    updateSegs (const_cast<PingPeriod &> (per));
    struct Row {double t; QString text; double t0; double t1; bool decoded;};
    QVector<Row> rows;
    QVector<double> times;
    for (auto const& d : per.decodes) times << d.t;
    for (auto const& d : per.decodes)
      rows << Row {d.t, QString {"%1  %2  %3  %4  %5  %6  %7%8"}.arg (d.number, -2).arg (d.utc).arg (d.t, 5, 'f', 1)
                         .arg (QString::asprintf ("%+d", d.snr), 4).arg (d.durationMs, 5).arg (d.df, 5).arg (d.message)
                         .arg (d.picked ? QString {"   ← "} + tr ("click") : QString {}),
                   std::max (0.0, d.t - 0.6), std::min (T, d.t + 1.2), true};
    for (auto const& g : per.segs)
      if (!pingDecoded (g, times))
        rows << Row {g.t0, QString {"%1  %2  %3  %4  %5  %6  %7"}.arg (QStringLiteral ("—"), -2).arg (per.utc)
                             .arg (g.t0, 5, 'f', 1).arg (QString::asprintf ("%+.0f", g.peakDb), 4)
                             .arg (int ((g.t1 - g.t0) * 1000.0 + 0.5), 5).arg (int (g.freqHz + 0.5), 5)
                             .arg (tr ("(not decoded) · double click to decode")),
                     std::max (0.0, g.t0 - 0.1), std::min (T, g.t1 + 0.1), false};
    std::stable_sort (rows.begin (), rows.end (), [] (Row const& a, Row const& b) {return a.t < b.t;});
    // si rifa' l'elenco solo se cambia (si aggiorna ogni secondo: non deve perdere la riga scelta)
    QString sig;
    for (auto const& r : rows) sig += r.text + '\n';
    if (sig == listSig_) {refreshStats (); return;}
    listSig_ = sig;
    int const keep = list_->verticalScrollBar () ? list_->verticalScrollBar ()->value () : 0;
    list_->clear ();
    for (auto const& r : rows)
      {
        auto * it = new QListWidgetItem {r.text, list_};
        it->setData (Qt::UserRole, QPointF {r.t0, r.t1});
        it->setData (Qt::UserRole + 1, r.decoded);
        if (!r.decoded) it->setForeground (QColor {0x9a, 0xa4, 0xb4});
      }
    auto * hint = new QListWidgetItem {tr ("the Dec number matches the red line on the spectrum; the ms column is the ping length; — = ping not decoded"), list_};
    hint->setForeground (QColor {0x9a, 0xa4, 0xb4});
    if (list_->verticalScrollBar ()) list_->verticalScrollBar ()->setValue (keep);
    refreshStats ();
  }

  // IC8TEM-Claude (6/12, voce 9d): ping del periodo sopra il rumore (stessa ricerca della rete N1, soglia 4 dB);
  // mentre il periodo cresce si rifa' al piu' una volta al secondo (100 colonne da 10 ms)
  void PingDisplay::updateSegs (PingPeriod & p) const
  {
    if (p.samples.isEmpty ()) {p.segs.clear (); return;}
    if (p.segColumns >= 0 && p.columns - p.segColumns < 100) return;
    p.segs.clear ();
    for (auto const& g : pingSegments (p.samples.constData (), p.samples.size (), 4.0))
      p.segs << PingSeg {g.t0, g.t1, g.peakDb, g.freqHz};
    p.segColumns = p.columns;
  }

  void PingDisplay::accountPeriod (PingPeriod & p)
  {
    if (p.samples.isEmpty ()) return;
    p.segColumns = -1;   // il periodo e' completo: ricerca definitiva
    updateSegs (p);
    QVector<double> times;
    for (auto const& d : p.decodes) times << d.t;
    session_.addPeriod (p.segs, times);
  }

  void PingDisplay::listPick (QListWidgetItem * it, bool wide, bool force)
  {
    if (!it) return;
    auto const v = it->data (Qt::UserRole);
    if (v.isNull ()) return;
    QPointF const r = v.toPointF ();
    // sulle righe gia' decodificate il doppio clic ingrandisce soltanto; il menu del tasto destro decodifica sempre
    if (it->data (Qt::UserRole + 1).toBool () && !force)
      {
        selT0_ = r.x ();
        selT1_ = r.y ();
        selWide_ = false;
        refreshList ();
        zoom_->update ();
        full_->update ();
        prev_->update ();
        return;
      }
    select (r.x (), r.y (), wide);
  }

  void PingDisplay::refreshStats ()
  {
    if (!stats_) return;
    // la sessione chiusa piu' il periodo mostrato sotto (ancora aperto)
    PingSessionStats st = session_;
    {
      auto & cur = const_cast<PingPeriod &> (current_);
      updateSegs (cur);
      QVector<double> times;
      for (auto const& d : cur.decodes) times << d.t;
      st.addPeriod (cur.segs, times);
    }
    {
      auto & prev = const_cast<PingPeriod &> (previous_);
      updateSegs (prev);
      QVector<double> times;
      for (auto const& d : prev.decodes) times << d.t;
      st.addPeriod (prev.segs, times);
    }
    stats_->setText (tr ("Session: %1 periods with pings · %2 pings, %3 decoded (%4%) · %5 lines · average %6 ms, longest %7 ms · best +%8 dB")
                     .arg (st.periods).arg (st.pings).arg (st.decodedPings).arg (st.percentDecoded ())
                     .arg (st.decodes).arg (st.averageMs ()).arg (st.longestMs).arg (st.bestDb, 0, 'f', 0));
  }
}
