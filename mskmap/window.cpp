// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 820: vedi window.hpp
#include "mskmap/window.hpp"

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMenuBar>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollBar>
#include <QSplitter>
#include <QTableWidget>
#include <QTextStream>
#include <QToolTip>
#include <QUrl>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <memory>
#include "Network/NbmQsyLink.hpp"

namespace nbm
{
  namespace mskmap
  {
    namespace
    {
      int constexpr Rows = 160;                // righe della cascata, 0,3 s l'una
      int constexpr MostPings = 3000;
      double constexpr Half = HalfBand / 1e6;  // MHz
      enum PingColumn {PUtc, PFreq, PDf, PDb, PMs, PMessage, PingColumns};
      enum StationColumn {SCall, SGrid, SFreq, SDf, SDb, SPings, SLast, StationColumns};

      // la frequenza della radio, sul kHz intero, e a parte lo scarto dai 1500 Hz audio (Doppler ed errore delle due radio)
      QString freq (double mhz) {return QString::number (qsylink::dialFor (mhz) / 1e6, 'f', 3);}
      QString shift (double mhz)
      {
        int const df = qsylink::dfOf (mhz);
        return (df > 0 ? QStringLiteral ("+") : QString {}) + QString::number (df);
      }

      // le colonne con numeri si ordinano come numeri
      class Cell final : public QTableWidgetItem
      {
      public:
        Cell (QString const& text, double order) : QTableWidgetItem {text}, order_ {order} {}
        void set (QString const& text, double order) {order_ = order; setText (text);}
        bool operator< (QTableWidgetItem const& other) const override
        {
          auto const * o = dynamic_cast<Cell const *> (&other);
          return o ? order_ < o->order_ : QTableWidgetItem::operator< (other);
        }
      private:
        double order_;
      };

      QTableWidget * table (char const * name, QStringList const& titles, QStringList const& widest, int stretch)
      {
        auto * t = new QTableWidget {0, titles.size ()};
        t->setObjectName (QLatin1String (name));
        t->setHorizontalHeaderLabels (titles);
        t->verticalHeader ()->hide ();
        t->verticalHeader ()->setDefaultSectionSize (t->fontMetrics ().height () + 6);
        // larghezze contate una volta: ResizeToContents rimisurerebbe fino a mille righe a ogni ping
        for (int c = 0; c < titles.size (); ++c)
          t->setColumnWidth (c, std::max (t->fontMetrics ().horizontalAdvance (widest[c]), t->horizontalHeader ()->fontMetrics ().horizontalAdvance (titles[c]) + 14) + 12);
        t->horizontalHeader ()->setSectionResizeMode (stretch, QHeaderView::Stretch);
        t->setSelectionBehavior (QAbstractItemView::SelectRows);
        t->setSelectionMode (QAbstractItemView::SingleSelection);
        t->setEditTriggers (QAbstractItemView::NoEditTriggers);
        t->setShowGrid (false);
        t->setAlternatingRowColors (true);
        return t;
      }

      QRgb colour (float x)                    // da 0 a 1: nero, blu, verde acqua, giallo, bianco
      {
        static float const at[] {0.f, 0.25f, 0.5f, 0.75f, 1.f};
        static int const c[][3] {{4, 6, 20}, {18, 40, 110}, {30, 140, 150}, {235, 205, 70}, {255, 255, 255}};
        x = std::min (1.f, std::max (0.f, x));
        int i = 0;
        while (i < 3 && x > at[i + 1]) ++i;
        float const f = (x - at[i]) / (at[i + 1] - at[i]);
        auto const mix = [&] (int k) {return int (c[i][k] + f * (c[i + 1][k] - c[i][k]));};
        return qRgb (mix (0), mix (1), mix (2));
      }
    }

    Sender senderOf (QString const& message)
    {
      static QRegularExpression const grid {QStringLiteral ("^[A-R]{2}[0-9]{2}$")}, callLike {QStringLiteral ("^(?=.*[0-9])(?=.*[A-Z])[A-Z0-9/]{3,}$")};
      Sender s;
      auto words = message.split (' ', Qt::SkipEmptyParts);
      for (auto& w : words) w.remove ('<').remove ('>');
      if (words.size () < 2) return s;
      s.cq = words[0] == QLatin1String ("CQ");
      int at = 1;
      // «CQ TEST I1ABC», «CQ 270 I1ABC», «CQ DX I1ABC»: la parola in mezzo non e' un nominativo
      if (s.cq && words.size () > 2 && !callLike.match (words[1]).hasMatch () && callLike.match (words[2]).hasMatch ()) at = 2;
      if (!callLike.match (words[at]).hasMatch () || grid.match (words[at]).hasMatch ()) return s;
      s.call = words[at];
      auto const last = words.last ();
      if (words.size () > at + 1 && last != QLatin1String ("RR73") && grid.match (last).hasMatch ()) s.grid = last;
      return s;
    }

    // ---------------------------------------------------------------- Band

    Band::Band (QWidget * parent)
      : QWidget {parent}
      , fall_ {Decoder::Columns, Rows, QImage::Format_RGB32}
    {
      setObjectName (QStringLiteral ("mskBand"));
      setMinimumSize (420, 130);
      setMouseTracking (true);
      setAttribute (Qt::WA_OpaquePaintEvent);
      fall_.fill (colour (0));
    }

    void Band::clear ()
    {
      fall_.fill (colour (0));
      marks_.clear ();
      drawn_.clear ();
      update ();
    }

    void Band::setRange (double lowMHz, double highMHz)
    {
      low_ = lowMHz;
      high_ = highMHz;
      update ();
    }

    void Band::add (QVector<float> const& power, double centerMHz)
    {
      if (power.size () != Decoder::Columns) return;
      if (centerMHz != center_)
        {
          center_ = centerMHz;
          clear ();
        }
      auto sorted = power;
      std::nth_element (sorted.begin (), sorted.begin () + sorted.size () / 2, sorted.end ());
      float const now = sorted[sorted.size () / 2];
      if (!(now > 0)) return;
      floor_ = floor_ > 0 && now < 4 * floor_ && now > floor_ / 4 ? 0.95f * floor_ + 0.05f * now : now;
      auto * line = reinterpret_cast<QRgb *> (fall_.scanLine (row_));
      for (int i = 0; i < Decoder::Columns; ++i)
        line[i] = colour ((10 * std::log10 (std::max (power[i], 1e-30f) / floor_) + 3) / 28);
      row_ = (row_ + 1) % Rows;
      update ();
    }

    void Band::mark (QString const& call, double mhz)
    {
      qint64 const now = QDateTime::currentMSecsSinceEpoch ();
      for (auto& m : marks_)
        if (m.call == call)
          {
            m.mhz = mhz;
            m.ms = now;
            return update ();
          }
      marks_.push_back ({call, mhz, now});
      update ();
    }

    double Band::mhzAt (int x) const {return center_ + (2.0 * x / std::max (1, width ()) - 1) * Half;}
    int Band::xOf (double mhz) const {return int (std::lround (((mhz - center_) / Half + 1) * width () / 2));}

    void Band::paintEvent (QPaintEvent *)
    {
      QPainter p {this};
      int const h = fontMetrics ().height (), top = h + 6;
      QRect const fall {0, top, width (), height () - top};
      p.fillRect (0, 0, width (), top, palette ().color (QPalette::Window));
      // la riga piu' nuova in alto: due pezzi dell'immagine a giro
      double const unit = double (fall.height ()) / Rows;
      for (int part = 0; part < 2; ++part)
        {
          int const from = part ? row_ : 0, count = part ? Rows - row_ : row_;
          if (!count) continue;
          int const newest = part ? row_ : 0;  // righe gia' disegnate sopra
          auto const piece = fall_.copy (0, from, fall_.width (), count).mirrored (false, true);
          p.drawImage (QRectF {0, top + newest * unit, double (width ()), count * unit}, piece);
        }
      if (center_ <= 0)
        {
          p.setPen (Qt::white);
          p.drawText (fall, Qt::AlignCenter, tr ("Waiting for the receiver"));
          return;
        }
      QColor const veil {0, 0, 0, 130};
      int const a = xOf (low_), b = xOf (high_);
      if (a > 0) p.fillRect (0, top, a, fall.height (), veil);
      if (b < width ()) p.fillRect (b, top, width () - b, fall.height (), veil);
      // scala: ogni 5 o 10 kHz
      p.setPen (palette ().color (QPalette::WindowText));
      int const step = width () > 11 * fontMetrics ().horizontalAdvance (QStringLiteral ("0000.0000")) ? 10 : 20;
      for (long k = long (std::ceil ((center_ - Half) * 1000 / 5)) * 5; k <= (center_ + Half) * 1000; k += 5)
        {
          int const x = xOf (k / 1000.0);
          bool const big = k % step == 0;
          p.drawLine (x, top - (big ? 5 : 3), x, top - 1);
          if (big) p.drawText (QRect {x - 60, 0, 120, h}, Qt::AlignCenter, QString::number (k / 1000.0, 'f', 3));
        }
      // nominativi: i piu' freschi, su piu' righe se si toccano; dopo due minuti sfumano, dopo dieci spariscono
      qint64 const now = QDateTime::currentMSecsSinceEpoch ();
      marks_.erase (std::remove_if (marks_.begin (), marks_.end (), [now] (Mark const& m) {return now - m.ms > 600000;}), marks_.end ());
      QVector<Mark> fresh = marks_;
      std::sort (fresh.begin (), fresh.end (), [] (Mark const& l, Mark const& r) {return l.ms > r.ms;});
      QVector<QRect> used;
      drawn_.clear ();
      for (auto const& m : fresh)
        {
          int const x = xOf (m.mhz), w = fontMetrics ().horizontalAdvance (m.call) + 8;
          if (x < 0 || x >= width ()) continue;
          QRect r {qBound (0, x - w / 2, std::max (0, width () - w)), top + 4, w, h + 2};
          auto const hit = [&used, &r] {return std::any_of (used.begin (), used.end (), [&r] (QRect const& u) {return u.intersects (r);});};
          while (hit () && r.bottom () < height ()) r.translate (0, h + 4);
          if (r.bottom () >= height ()) continue;
          used << r;
          drawn_.push_back ({r, m});
          p.setOpacity (now - m.ms < 120000 ? 1.0 : 0.55);
          p.setPen (QColor {255, 235, 120});
          p.drawLine (x, top, x, r.top ());
          p.fillRect (r, QColor {10, 14, 30, 215});
          p.drawText (r, Qt::AlignCenter, m.call);
        }
    }

    void Band::mouseDoubleClickEvent (QMouseEvent * e)
    {
      if (center_ <= 0 || e->button () != Qt::LeftButton) return;
      // sul nominativo vale la frequenza della stazione, non il punto della targhetta
      for (auto const& d : drawn_) if (d.first.contains (e->pos ())) return void (Q_EMIT picked (d.second.mhz - Audio / 1e6, d.second.call));
      Q_EMIT picked (mhzAt (e->pos ().x ()) - Audio / 1e6, {});
    }

    void Band::mouseMoveEvent (QMouseEvent * e)
    {
      // il segnale sta 1500 Hz sopra la frequenza della radio: la scala dice dove sta il segnale nell'etere
      if (center_ > 0) QToolTip::showText (e->globalPos (), tr ("radio on %1 MHz").arg (freq (mhzAt (e->pos ().x ()) - Audio / 1e6)), this);
    }

    // ---------------------------------------------------------------- Window

    Window::Window (QString const& settingsFile, QString const& logFile, int port, bool onlyHere, QString const& qsyServer, QWidget * parent)
      : QMainWindow {parent}
      , settings_ {settingsFile, QSettings::IniFormat}
      , logFile_ {logFile}
      , qsyServer_ {qsyServer}
    {
      setWindowTitle (QStringLiteral ("MSKMAP"));
      auto * all = new QWidget;
      setCentralWidget (all);
      auto * v = new QVBoxLayout {all};
      v->setContentsMargins (6, 4, 6, 4);

      auto * file = menuBar ()->addMenu (tr ("&File"));
      file->setObjectName (QStringLiteral ("menuFile"));       // qui IqSource::attach mette «Source and polarization»
      connect (file->addAction (tr ("Open the log folder")), &QAction::triggered, this, [this] {
          QDesktopServices::openUrl (QUrl::fromLocalFile (QFileInfo {logFile_}.absolutePath ()));
        });
      file->addSeparator ();
      connect (file->addAction (tr ("E&xit")), &QAction::triggered, this, &QWidget::close);
      connect (menuBar ()->addMenu (tr ("&View"))->addAction (tr ("Clear")), &QAction::triggered, this, &Window::clearAll);

      band_ = new Band;
      pings_ = table ("mskPings", {tr ("UTC"), tr ("Radio MHz"), tr ("DF"), tr ("dB"), tr ("ms"), tr ("Message")},
                      {"00:00:00", "00000.000", "+000", "-00", "0000", {}}, PMessage);
      stations_ = table ("mskStations", {tr ("Station"), tr ("Grid"), tr ("Radio MHz"), tr ("DF"), tr ("Best dB"), tr ("Pings"), tr ("Last heard")},
                         {"WW9/WW9WWW", "WW00", "00000.000", "+000", "-00", "0000", {}}, SLast);
      for (auto * i : {pings_->horizontalHeaderItem (PDf), stations_->horizontalHeaderItem (SDf)})
        i->setToolTip (tr ("Hz away from 1500 Hz audio: Doppler, plus the frequency error of the radios"));
      stations_->sortByColumn (SLast, Qt::AscendingOrder);
      stations_->setSortingEnabled (true);
      auto * tables = new QSplitter {Qt::Horizontal};
      tables->addWidget (pings_);
      tables->addWidget (stations_);
      tables->setStretchFactor (0, 1);
      tables->setStretchFactor (1, 1);
      tables->setChildrenCollapsible (false);
      auto * split = new QSplitter {Qt::Vertical};
      split->setObjectName (QStringLiteral ("mskSplit"));
      split->addWidget (band_);
      split->addWidget (tables);
      split->setStretchFactor (1, 1);
      split->setChildrenCollapsible (false);
      v->addWidget (split, 1);

      auto * h = new QHBoxLayout;
      v->addLayout (h);
      auto const edge = [this] (char const * name) {
          auto * s = new QDoubleSpinBox;
          s->setObjectName (QLatin1String (name));
          s->setDecimals (3);
          s->setSingleStep (0.005);
          s->setRange (0, 50000);
          s->setKeyboardTracking (false);
          s->setEnabled (false);
          s->setToolTip (tr ("Radio frequencies to decode, in MHz. A narrower range uses less CPU"));
          connect (s, QOverload<double>::of (&QDoubleSpinBox::valueChanged), this, [this] {
              if (loading_) return;
              settings_.setValue ("Range/Low", low_->value ());
              settings_.setValue ("Range/High", high_->value ());
              applyRange ();
            });
          return s;
        };
      low_ = edge ("mskLow");
      high_ = edge ("mskHigh");
      auto * whole = new QPushButton {tr ("All")};
      whole->setObjectName (QStringLiteral ("mskAll"));
      whole->setToolTip (tr ("Decodes the whole width of the receiver"));
      connect (whole, &QPushButton::clicked, this, [this] {
          settings_.remove ("Range");
          applyRange ();
        });
      onlyCq_ = new QCheckBox {tr ("Only CQ")};
      onlyCq_->setObjectName (QStringLiteral ("mskOnlyCq"));
      onlyCq_->setChecked (settings_.value ("OnlyCq", false).toBool ());
      connect (onlyCq_, &QCheckBox::toggled, this, [this] (bool on) {
          settings_.setValue ("OnlyCq", on);
          for (int r = 0; r < pings_->rowCount (); ++r) pings_->setRowHidden (r, on && !senderOf (pings_->item (r, PMessage)->text ()).cq);
        });
      h->addWidget (new QLabel {tr ("Decode from")});
      h->addWidget (low_);
      h->addWidget (new QLabel {tr ("to")});
      h->addWidget (high_);
      h->addWidget (whole);
      h->addSpacing (16);
      h->addWidget (onlyCq_);
      h->addStretch (1);
      answer_ = new QLabel {tr ("Double-click a station: NBMODES goes to its frequency with its callsign. It does not transmit")};
      answer_->setObjectName (QStringLiteral ("mskAnswer"));
      h->addWidget (answer_);
      status_ = new QLabel {tr ("Waiting for the receiver")};
      status_->setObjectName (QStringLiteral ("mskStatus"));
      v->addWidget (status_);

      connect (band_, &Band::picked, this, [this] (double mhz, QString const& call) {tune (mhz, call, heard_.value (call).grid);});
      connect (pings_, &QTableWidget::cellDoubleClicked, this, [this] (int row, int) {
          auto const call = senderOf (pings_->item (row, PMessage)->text ()).call;
          tune (pings_->item (row, PFreq)->data (Qt::UserRole).toDouble (), call, heard_.value (call).grid);
        });
      connect (stations_, &QTableWidget::cellDoubleClicked, this, [this] (int row, int) {
          tune (stations_->item (row, SFreq)->data (Qt::UserRole).toDouble (), stations_->item (row, SCall)->text (), stations_->item (row, SGrid)->text ());
        });

      connect (&socket_, &QLocalSocket::connected, this, [this] {
          socket_.write (order_);
          socket_.flush ();
        });
      connect (&socket_, &QLocalSocket::readyRead, this, [this] {
          if (!socket_.canReadLine ()) return;
          auto const o = QJsonDocument::fromJson (socket_.readLine ()).object ();
          noAnswer_.stop ();
          if (o["ok"].toBool ()) say (tr ("NBMODES is moving to %1 MHz").arg (freq (qsylink::wanted (order_) / 1e6)));
          else say (o["text"].toString (), true);
          socket_.disconnectFromServer ();
        });
      connect (&socket_, &QLocalSocket::errorOccurred, this, [this] (QLocalSocket::LocalSocketError) {
          if (!noAnswer_.isActive ()) return;  // risposta gia' arrivata: e' lui che chiude
          noAnswer_.stop ();
          say (tr ("NBMODES is not open"), true);
        });
      noAnswer_.setSingleShot (true);
      connect (&noAnswer_, &QTimer::timeout, this, [this] {
          socket_.abort ();
          say (tr ("NBMODES does not answer"), true);
        });

      connect (&decoder_, &Decoder::decoded, this, &Window::addLine);
      connect (&decoder_, &Decoder::state, this, &Window::setState);
      connect (&decoder_, &Decoder::spectrum, this, &Window::addSpectrum);
      ages_.setInterval (1000);
      connect (&ages_, &QTimer::timeout, this, [this] {
          refreshAges ();
          flushLog (false);
          band_->update ();
        });
      ages_.start ();

      if (settings_.contains ("Geometry")) restoreGeometry (settings_.value ("Geometry").toByteArray ());
      else resize (1000, 640);
      split->restoreState (settings_.value ("Split").toByteArray ());
      if (port > 0)
        {
          decoder_.start (QThread::LowPriority);   // NBMODES sullo stesso PC viene prima
          port_.reset (new Port {port, onlyHere, &decoder_});
          connect (port_.get (), &Port::failed, this, [this] (QString const& text) {status_->setText (text);});
          port_->start ();
        }
    }

    Window::~Window ()
    {
      port_.reset ();
      decoder_.stop ();
      flushLog (true);
      settings_.setValue ("Geometry", saveGeometry ());
      if (auto * split = findChild<QSplitter *> (QStringLiteral ("mskSplit"))) settings_.setValue ("Split", split->saveState ());
      socket_.disconnect (this);
      socket_.abort ();
    }

    void Window::say (QString const& text, bool bad)
    {
      answer_->setText (text);
      answer_->setStyleSheet (bad ? QStringLiteral ("color:#d04040") : QString {});
    }

    // voce 851 (30/12, IC8TEM: avviso in NBMODES per «Tutte le stazioni»): una volta per stazione, e di nuovo se cambia frequenza o
    // torna dopo dieci minuti di silenzio. A ogni ping sarebbe un avviso continuo. A NBMODES chiuso non succede niente
    void Window::tellHeard (QString const& call, QString const& grid, Line const& l)
    {
      auto& t = told_[call];
      qint64 const hz = qsylink::dialFor (l.mhz), before = t.ms;
      t.ms = std::max (t.ms, l.utcMs + l.ms);
      if (t.hz == hz && l.utcMs - before < 600000) return;
      t.hz = hz;
      QJsonObject o {{"cmd", "heard"}, {"hz", double (hz)}, {"df", qsylink::dfOf (l.mhz)}, {"db", l.db}, {"call", call}};
      if (!grid.isEmpty ()) o["grid"] = grid;
      auto * s = new QLocalSocket {this};
      connect (s, &QLocalSocket::connected, s, [s, o] {
          s->write (qsylink::line (o));
          s->flush ();
          s->disconnectFromServer ();
        });
      connect (s, &QLocalSocket::disconnected, s, &QObject::deleteLater);
      connect (s, &QLocalSocket::errorOccurred, s, &QObject::deleteLater);
      s->connectToServer (qsyServer_);
    }

    void Window::tune (double mhz, QString const& call, QString const& grid)
    {
      if (!(mhz > 0)) return;
      socket_.abort ();
      noAnswer_.start (4000);
      QJsonObject o {{"cmd", "qsy"}, {"hz", double (qsylink::dialFor (mhz))}};
      if (!call.isEmpty ()) o["call"] = call;
      if (!call.isEmpty () && !grid.isEmpty ()) o["grid"] = grid;
      order_ = qsylink::line (o);
      say (tr ("Asking NBMODES…"));
      socket_.connectToServer (qsyServer_);
    }

    // i limiti scritti valgono se cadono nella banda ricevuta; se no (altra banda, altro centro) si decodifica tutto
    void Window::applyRange ()
    {
      if (center_ <= 0) return;
      loading_ = true;
      double const from = center_ - Half - Audio / 1e6, to = center_ + Half - Audio / 1e6;
      double a = settings_.value ("Range/Low", 0.0).toDouble (), b = settings_.value ("Range/High", 0.0).toDouble ();
      if (!(b > a) || b <= from || a >= to)
        {
          a = from;
          b = to;
        }
      a = qBound (from, a, to - 0.001);
      b = qBound (a + 0.001, b, to);
      for (auto * s : {low_, high_})
        {
          s->setRange (from, to);
          s->setEnabled (true);
        }
      low_->setValue (a);
      high_->setValue (b);
      loading_ = false;
      decoder_.setRange ((a - center_) * 1e6, (b - center_) * 1e6);
      band_->setRange (a + Audio / 1e6, b + Audio / 1e6);
    }

    void Window::addSpectrum (QVector<float> power, double centerMHz)
    {
      if (centerMHz != center_)
        {
          center_ = centerMHz;
          applyRange ();
        }
      band_->add (power, centerMHz);
    }

    void Window::setState (State s)
    {
      if (!s.receiving) return status_->setText (tr ("No signal from the receiver"));
      if (s.silent) return status_->setText (tr ("The receiver is silent: NBMODES is transmitting"));
      auto t = tr ("Centre %1 MHz, decoder load %2% of one core").arg (QString::number (s.centerMHz, 'f', 3)).arg (s.load);
      if (s.slow) t += QStringLiteral (". ") + tr ("This PC is slow: only the short pings are decoded. Narrow the range to get the others too");
      if (s.lostBlocks) t += QStringLiteral (". ") + tr ("%1 blocks skipped").arg (s.lostBlocks);
      if (s.lostPackets) t += QStringLiteral (". ") + tr ("%1 packets lost").arg (s.lostPackets);
      status_->setText (t);
    }

    void Window::addLine (Line l, bool isNew)
    {
      auto const who = senderOf (l.message);
      int row = rowOf_.value (l.id, -1) - firstRow_;
      if (isNew || row < 0 || row >= pings_->rowCount ())
        {
          isNew = true;
          if (pings_->rowCount () >= MostPings)
            {
              pings_->removeRow (0);
              ++firstRow_;
            }
          auto * bar = pings_->verticalScrollBar ();
          bool const atEnd = bar->value () >= bar->maximum ();
          row = pings_->rowCount ();
          pings_->insertRow (row);
          for (int c = 0; c < PingColumns; ++c)
            {
              auto * i = new QTableWidgetItem;
              i->setTextAlignment (c == PMessage ? Qt::AlignLeft | Qt::AlignVCenter : Qt::AlignRight | Qt::AlignVCenter);
              pings_->setItem (row, c, i);
            }
          rowOf_[l.id] = row + firstRow_;
          pings_->setRowHidden (row, onlyCq_->isChecked () && !who.cq);
          if (atEnd) pings_->scrollToBottom ();
        }
      pings_->item (row, PUtc)->setText (QDateTime::fromMSecsSinceEpoch (l.utcMs, Qt::UTC).toString (QStringLiteral ("HH:mm:ss")));
      pings_->item (row, PFreq)->setText (freq (l.mhz));
      pings_->item (row, PFreq)->setData (Qt::UserRole, l.mhz);
      pings_->item (row, PDf)->setText (shift (l.mhz));
      pings_->item (row, PDb)->setText (QString::number (l.db));
      pings_->item (row, PMs)->setText (QString::number (l.ms));
      pings_->item (row, PMessage)->setText (l.message);
      if (who.cq)
        {
          auto f = pings_->font ();
          f.setBold (true);
          pings_->item (row, PMessage)->setFont (f);
        }

      auto const open = std::find_if (pending_.begin (), pending_.end (), [&l] (Open const& o) {return o.line.id == l.id;});
      qint64 const now = QDateTime::currentMSecsSinceEpoch ();
      if (open == pending_.end ()) pending_.push_back ({l, now}); else *open = {l, now};

      if (who.call.isEmpty ()) return;
      auto& s = heard_[who.call];
      if (!who.grid.isEmpty ()) s.grid = who.grid;
      s.mhz = l.mhz;
      s.best = std::max (s.best, l.db);
      s.pings += isNew;
      s.last = std::max (s.last, l.utcMs + l.ms);
      band_->mark (who.call, l.mhz + Audio / 1e6);
      tellHeard (who.call, s.grid, l);
      refreshStations ();
    }

    void Window::refreshStations ()
    {
      stations_->setSortingEnabled (false);
      QHash<QString, int> rows;
      for (int r = 0; r < stations_->rowCount (); ++r) rows[stations_->item (r, SCall)->text ()] = r;
      for (auto i = heard_.cbegin (); i != heard_.cend (); ++i)
        {
          int r = rows.value (i.key (), -1);
          if (r < 0)
            {
              r = stations_->rowCount ();
              stations_->insertRow (r);
              stations_->setItem (r, SCall, new QTableWidgetItem {i.key ()});
              stations_->setItem (r, SGrid, new QTableWidgetItem);
              for (int c : {SFreq, SDf, SDb, SPings, SLast})
                {
                  stations_->setItem (r, c, new Cell {{}, 0});
                  stations_->item (r, c)->setTextAlignment (Qt::AlignRight | Qt::AlignVCenter);
                }
            }
          auto const cell = [this, r] (int c) {return static_cast<Cell *> (stations_->item (r, c));};
          stations_->item (r, SGrid)->setText (i->grid);
          cell (SFreq)->set (freq (i->mhz), i->mhz);
          cell (SFreq)->setData (Qt::UserRole, i->mhz);
          cell (SDf)->set (shift (i->mhz), qsylink::dfOf (i->mhz));
          cell (SDb)->set (QString::number (i->best), i->best);
          cell (SPings)->set (QString::number (i->pings), i->pings);
        }
      refreshAges ();
      stations_->setSortingEnabled (true);
    }

    void Window::refreshAges ()
    {
      qint64 const now = QDateTime::currentMSecsSinceEpoch ();
      bool const sorting = stations_->isSortingEnabled ();
      stations_->setSortingEnabled (false);
      for (int r = 0; r < stations_->rowCount (); ++r)
        {
          qint64 const s = std::max<qint64> (0, (now - heard_.value (stations_->item (r, SCall)->text ()).last) / 1000);
          auto const t = s < 60 ? tr ("%1 s ago").arg (s) : s < 3600 ? tr ("%1 min ago").arg (s / 60) : tr ("%1 h ago").arg (s / 3600);
          static_cast<Cell *> (stations_->item (r, SLast))->set (t, double (s));
        }
      stations_->setSortingEnabled (sorting);
    }

    void Window::clearAll ()
    {
      pings_->setRowCount (0);
      stations_->setRowCount (0);
      rowOf_.clear ();
      firstRow_ = 0;
      heard_.clear ();
      told_.clear ();
      band_->clear ();
    }

    // un ping si allunga per qualche blocco: la riga nel file si scrive quando e' finito
    void Window::flushLog (bool all)
    {
      qint64 const now = QDateTime::currentMSecsSinceEpoch ();
      QVector<Open> open;
      // dall'ultimo aggiornamento, non dall'ora del ping: un PC lento decodifica anche con dieci secondi di ritardo
      for (auto const& o : pending_)
        if (all || now - o.at > 5000) writeLog (o.line); else open << o;
      pending_ = open;
    }

    void Window::writeLog (Line const& l)
    {
      if (logFile_.isEmpty ()) return;
      QFile f {logFile_};
      if (!f.open (QIODevice::Append | QIODevice::Text)) return;
      QTextStream {&f} << QDateTime::fromMSecsSinceEpoch (l.utcMs, Qt::UTC).toString (QStringLiteral ("yyMMdd_HHmmss.zzz")).left (15)
                       << QStringLiteral ("%1 MSK144 %2 %3 %4  ").arg (freq (l.mhz), 10).arg (l.db, 4).arg (l.ms, 5).arg (shift (l.mhz), 5) << l.message << '\n';
    }
  }
}

#include "moc_window.cpp"
