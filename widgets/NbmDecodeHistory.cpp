// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 234: storico delle decodifiche da ALL.TXT. Vedi NbmDecodeHistory.hpp.
#include "NbmDecodeHistory.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDateEdit>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QTableWidget>
#include <QTextStream>
#include <QThread>
#include <QVBoxLayout>

#include <deque>

#include "Logger.hpp"
#include "lib/nbm_qt_thread_stack.hpp"   // IC8TEM-Claude (22/12, voce 551)
#include "widgets/NbmSafeResult.hpp"
#include "widgets/NbmAllTxtFiles.hpp"   // voce 497: anche i file mensili ALL-AAAA-MM.TXT

namespace nbm
{
  namespace
  {
    constexpr int kMaxShown = 5000;
  }

  DecodeHistoryDialog::DecodeHistoryDialog (QString const& dataDir, QWidget * parent)
    : QDialog {parent}
    , dataDir_ {dataDir}
  {
    setObjectName (QStringLiteral ("nbmDecodeHistory"));
    setWindowTitle (tr ("Decode history (ALL.TXT)"));
    setAttribute (Qt::WA_DeleteOnClose);
    auto * v = new QVBoxLayout {this};
    auto * g = new QGridLayout;
    text_ = new QLineEdit {this};
    text_->setPlaceholderText (tr ("callsign (whole word) or words of the message"));
    text_->setClearButtonEnabled (true);
    g->addWidget (new QLabel {tr ("Callsign or text:"), this}, 0, 0);
    g->addWidget (text_, 0, 1, 1, 3);
    band_ = new QComboBox {this};
    band_->addItem (tr ("All bands"), QString {});
    for (auto const* b : {"2200m", "630m", "160m", "80m", "60m", "40m", "30m", "20m", "17m", "15m", "12m", "10m", "8m",
                          "6m", "4m", "2m", "1.25m", "70cm", "33cm", "23cm", "13cm", "9cm", "6cm", "3cm"})
      band_->addItem (QString::fromLatin1 (b), QString::fromLatin1 (b));
    g->addWidget (new QLabel {tr ("Band:"), this}, 1, 0);
    g->addWidget (band_, 1, 1);
    mode_ = new QComboBox {this};
    mode_->setEditable (true);
    mode_->addItem (QString {});
    for (auto const* m : {"FT8", "FT4", "FT2", "Q65", "MSK144", "FSK441", "JT65", "JT9", "JT4", "FST4", "JTMS", "ISCAT", "JT6M"})
      mode_->addItem (QString::fromLatin1 (m));
    mode_->setToolTip (tr ("Empty = all modes. «Q65» also finds Q65-60A, Q65-30B..."));
    g->addWidget (new QLabel {tr ("Mode:"), this}, 1, 2);
    g->addWidget (mode_, 1, 3);
    useDates_ = new QCheckBox {tr ("From (UTC):"), this};
    from_ = new QDateEdit {QDate::currentDate ().addDays (-30), this};
    to_ = new QDateEdit {QDateTime::currentDateTimeUtc ().date (), this};
    for (auto * d : {from_, to_}) {d->setCalendarPopup (true); d->setDisplayFormat (QStringLiteral ("yyyy-MM-dd"));}
    g->addWidget (useDates_, 2, 0);
    g->addWidget (from_, 2, 1);
    g->addWidget (new QLabel {tr ("to:"), this}, 2, 2);
    g->addWidget (to_, 2, 3);
    connect (useDates_, &QCheckBox::toggled, from_, &QWidget::setEnabled);
    connect (useDates_, &QCheckBox::toggled, to_, &QWidget::setEnabled);
    from_->setEnabled (false);
    to_->setEnabled (false);
    rxOnly_ = new QCheckBox {tr ("Only received lines"), this};
    g->addWidget (rxOnly_, 3, 1);
    v->addLayout (g);

    auto * row = new QHBoxLayout;
    search_ = new QPushButton {tr ("Search"), this};
    search_->setDefault (true);
    export_ = new QPushButton {tr ("Export CSV…"), this};
    export_->setEnabled (false);
    summary_ = new QLabel {tr ("Reads ALL.TXT only when you press Search."), this};
    summary_->setWordWrap (true);
    row->addWidget (search_);
    row->addWidget (export_);
    row->addWidget (summary_, 1);
    v->addLayout (row);

    table_ = new QTableWidget {0, 8, this};
    table_->setHorizontalHeaderLabels ({tr ("UTC"), tr ("MHz"), tr ("Band"), tr ("Rx/Tx"), tr ("Mode"), tr ("dB"),
                                        tr ("Hz"), tr ("Message")});
    table_->setEditTriggers (QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior (QAbstractItemView::SelectRows);
    table_->verticalHeader ()->hide ();
    table_->horizontalHeader ()->setStretchLastSection (true);
    table_->setSortingEnabled (false);
    v->addWidget (table_, 1);

    connect (search_, &QPushButton::clicked, this, [this] {worker_ ? stopSearch () : startSearch ();});
    // revisione: niente returnPressed, Invio arriva gia' al pulsante predefinito Cerca (prima partiva e si fermava subito)
    connect (export_, &QPushButton::clicked, this, &DecodeHistoryDialog::exportCsv);
    resize (820, 520);
  }

  DecodeHistoryDialog::~DecodeHistoryDialog ()
  {
    if (cancel_) cancel_->store (true);
    if (worker_)
      {
        worker_->wait (3000);   // il thread controlla l'annullamento ogni 2000 righe
      }
  }

  void DecodeHistoryDialog::setCall (QString const& call) {text_->setText (call);}

  void DecodeHistoryDialog::stopSearch ()
  {
    if (cancel_) cancel_->store (true);
  }

  void DecodeHistoryDialog::startSearch ()
  {
    history::Filter f;
    f.text = text_->text ().trimmed ();
    f.band = band_->currentData ().toString ();
    f.mode = mode_->currentText ().trimmed ();
    if (useDates_->isChecked ())
      {
        f.from = from_->date ();
        f.to = to_->date ();
      }
    f.rxOnly = rxOnly_->isChecked ();
    // ALL.TXT e i file divisi per anno («2026-ALL.TXT») o per mese («2026-12-ALL.TXT»), in ordine di tempo.
    // IC8TEM-Claude (18/12, voce 497, IC8TEM: «Un file al mese»): anche i mesi passati di ALL.TXT (ALL-2026-11.TXT)
    QDir dir {dataDir_};
    QStringList const files = nbm::alltxt::historyFiles (dir);
    if (files.isEmpty ())
      {
        summary_->setText (tr ("No ALL.TXT in %1").arg (QDir::toNativeSeparators (dataDir_)));
        return;
      }
    LOG_INFO ("Storico delle decodifiche (voce 234): ricerca «" << f.text.toStdString () << "» banda «"
              << f.band.toStdString () << "» modo «" << f.mode.toStdString () << "» in " << files.size () << " file");
    cancel_ = std::make_shared<std::atomic<bool>> (false);
    auto cancel = cancel_;
    QPointer<DecodeHistoryDialog> self {this};
    search_->setText (tr ("Stop"));
    export_->setEnabled (false);
    summary_->setText (tr ("Searching…"));
    worker_ = QThread::create ([self, files, f, cancel] {
        auto r = std::make_shared<Result> ();
        // IC8TEM-Claude (22/12, voce 551): un'eccezione che esce da un QThread (memoria finita) chiude il programma; cosi'
        // la ricerca risulta solo interrotta
        try
          {
            std::deque<history::Line> last;
            for (auto const& path : files)
              {
                QFile file {path};
                if (!file.open (QIODevice::ReadOnly)) continue;
                ++r->files;
                while (!file.atEnd ())
                  {
                    auto const raw = QString::fromUtf8 (file.readLine ());
                    if ((++r->scanned & 2047) == 0 && cancel->load ()) {r->cancelled = true; break;}
                    if (history::quickReject (f, raw)) continue;
                    auto const l = history::parse (raw.trimmed ());
                    if (!history::accept (f, l)) continue;
                    ++r->matched;
                    last.push_back (l);
                    if (last.size () > size_t (kMaxShown)) last.pop_front ();
                  }
                if (r->cancelled) break;
              }
            r->lines = QVector<history::Line> (last.begin (), last.end ());
          }
        catch (...)
          {
            r->lines.clear ();
            r->matched = 0;
            r->noMemory = true;
            LOG_WARN ("Storico delle decodifiche: ricerca interrotta, memoria non sufficiente");
          }
        QMetaObject::invokeMethod (QCoreApplication::instance (), [self, r] {if (self) self->showResult (r);}, Qt::QueuedConnection);
      });
    connect (worker_, &QThread::finished, worker_, &QObject::deleteLater);
    connect (worker_, &QThread::finished, this, [this] {worker_ = nullptr; search_->setText (tr ("Search"));});
    applySafeStack (worker_);   // voce 551: 16 MB anche sul Mac (512 KB di serie), su Windows invariata
    worker_->start (QThread::LowPriority);   // PC vecchi: la decodifica viene prima
  }

  void DecodeHistoryDialog::showResult (std::shared_ptr<Result> r)
  {
    shown_ = r->lines;
    table_->setRowCount (0);
    table_->setUpdatesEnabled (false);
    table_->setRowCount (shown_.size ());
    // le piu' recenti in alto
    int best = -99;
    QDateTime first, lastSeen;
    for (int i = 0; i < shown_.size (); ++i)
      {
        auto const& l = shown_.at (shown_.size () - 1 - i);
        auto put = [this, i] (int c, QString const& t, bool right = false) {
            auto * it = new QTableWidgetItem {t};
            if (right) it->setTextAlignment (Qt::AlignRight | Qt::AlignVCenter);
            table_->setItem (i, c, it);
          };
        put (0, l.utc.toString (QStringLiteral ("yyyy-MM-dd hh:mm:ss")));
        put (1, QString::number (l.mhz, 'f', 3), true);
        put (2, history::band (l.mhz));
        put (3, l.tx ? QStringLiteral ("Tx") : QStringLiteral ("Rx"));
        put (4, l.mode);
        put (5, l.tx ? QString {} : QString::number (l.snr), true);
        put (6, QString::number (l.hz), true);
        put (7, l.message);
        if (!l.tx) best = std::max (best, l.snr);
        if (!first.isValid () || l.utc < first) first = l.utc;
        if (!lastSeen.isValid () || l.utc > lastSeen) lastSeen = l.utc;
      }
    table_->setUpdatesEnabled (true);
    table_->resizeColumnsToContents ();
    export_->setEnabled (!shown_.isEmpty ());
    QString s = tr ("%1 lines found in %2 file(s), %3 lines read").arg (r->matched).arg (r->files).arg (r->scanned);
    if (r->matched > shown_.size ()) s += tr (" — shown: the latest %1").arg (shown_.size ());
    if (!shown_.isEmpty ())
      {
        s += tr (" — from %1 to %2").arg (first.toString (QStringLiteral ("yyyy-MM-dd hh:mm")),
                                          lastSeen.toString (QStringLiteral ("yyyy-MM-dd hh:mm")));
        if (best > -99) s += tr (" — best signal %1 dB").arg (best);
      }
    if (r->cancelled) s += tr (" (stopped)");
    if (r->noMemory) s = nbm::noMemoryText ();   // voce 551
    summary_->setText (s);
  }

  void DecodeHistoryDialog::exportCsv ()
  {
    auto const path = QFileDialog::getSaveFileName (this, tr ("Export CSV"),
                                                    QDir {QStandardPaths::writableLocation (QStandardPaths::DocumentsLocation)}
                                                      .absoluteFilePath (QStringLiteral ("decode-history.csv")),
                                                    tr ("CSV files (*.csv)"));
    if (path.isEmpty ()) return;
    QFile f {path};
    if (!f.open (QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
      {
        summary_->setText (tr ("Cannot write %1").arg (QDir::toNativeSeparators (path)));
        return;
      }
    QTextStream out {&f};
    out.setCodec ("UTF-8");
    out << "utc,mhz,band,rxtx,mode,snr,dt,hz,message\n";
    for (auto const& l : shown_)
      {
        auto msg = l.message;
        msg.replace (QLatin1Char ('"'), QStringLiteral ("\"\""));
        out << l.utc.toString (Qt::ISODate) << ',' << QString::number (l.mhz, 'f', 6) << ',' << history::band (l.mhz) << ','
            << (l.tx ? "Tx" : "Rx") << ',' << l.mode << ',' << l.snr << ',' << QString::number (l.dt, 'f', 1) << ','
            << l.hz << ",\"" << msg << "\"\n";
      }
    summary_->setText (tr ("%1 lines written to %2").arg (shown_.size ()).arg (QDir::toNativeSeparators (path)));
  }
}
