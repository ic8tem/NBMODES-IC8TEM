// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (6/12): benchmark dei decoder FT8 (vedi NbmDecoderBench.hpp).
// Testi con QCoreApplication::translate («nbm::DecoderBench») scritti per intero, cosi' lupdate li vede.
#include "NbmDecoderBench.hpp"

#include <QColor>
#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QScrollBar>
#include <QTableWidget>
#include <QTextStream>
#include <QTimer>
#include <QUrl>
#include <QVector>
#include <QVBoxLayout>

#include <memory>

#include "Logger.hpp"

namespace
{
  // colonne numeriche del CSV dalla 7 (indice 6) in poi
  int const kFirstNumber = 6;
}

namespace nbm
{
  namespace decoderBench
  {
    QString csvPath (QString const& dataDir)
    {
      return QDir {dataDir}.absoluteFilePath (QStringLiteral ("NBMODES-decoder-benchmark.csv"));
    }

    void record (QString const& tempDir, QString const& dataDir, QString const& mode, QString const& band, double dialMHz,
                 int finalHsym)
    {
      if (mode != QLatin1String ("FT8")) return;   // il decoder scrive il file solo in FT8
      QFileInfo const info {QDir {tempDir}.absoluteFilePath (QStringLiteral ("nbm_ft8_sources.txt"))};
      if (!info.exists ()) return;
      // file vecchio (decoder di un altro periodo o fermo): non si registra
      if (info.lastModified ().secsTo (QDateTime::currentDateTime ()) > 20) return;
      QFile in {info.absoluteFilePath ()};
      if (!in.open (QIODevice::ReadOnly | QIODevice::Text)) return;
      Sources s;
      if (!parse (QString::fromLatin1 (in.readLine ()), &s)) return;
      // decodifica anticipata: si aspetta la finale del periodo. IC8TEM-Claude (6/12, revisione): col multithread
      // la finale arriva a nzhsym 49 (avvio 0/3, di serie) o 48 (avvio 2), non a 50: con «< 50» non si registrava mai
      if (s.nzhsym < qMin (finalHsym > 0 ? finalHsym : 50, 50)) return;

      // una riga per periodo (una seconda decodifica dello stesso periodo non si ripete)
      auto const nowUtc = QDateTime::currentDateTimeUtc ();
      auto date = nowUtc.date ();
      int const secOfDay = s.nutc / 10000 * 3600 + s.nutc / 100 % 100 * 60 + s.nutc % 100;
      if (secOfDay > nowUtc.time ().msecsSinceStartOfDay () / 1000 + 600) date = date.addDays (-1);   // a cavallo della mezzanotte
      auto const key = date.toString (Qt::ISODate) + QString::number (s.nutc);
      static QString lastKey;
      if (key == lastKey) return;
      lastKey = key;

      auto const line = csvLine (date.toString (Qt::ISODate), band, dialMHz, mode, s);
      QFile out {csvPath (dataDir)};
      bool const fresh = !out.exists () || out.size () == 0;
      if (out.open (QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
        {
          QTextStream ts {&out};
          if (fresh) ts << csvHeader ().join (';') << '\n';
          ts << line << '\n';
        }
      LOG_INFO ("BENCHMARK DECODER " << line.toStdString ());
    }

    void showWindow (QWidget * parent, QString const& dataDir)
    {
      auto * dlg = new QDialog {parent};
      dlg->setAttribute (Qt::WA_DeleteOnClose);
      dlg->setWindowTitle (QCoreApplication::translate ("nbm::DecoderBench", "FT8 decoder benchmark"));
      dlg->resize (1000, 560);
      auto * v = new QVBoxLayout {dlg};
      auto * note = new QLabel {QCoreApplication::translate ("nbm::DecoderBench", "One row per FT8 period: where each decode came from. The three WSJT-X 3.3.0-beta8 passes "
                                    "exist only with the single-thread decoder; SD, superldpc, BP+OSD and FT8S only with the "
                                    "multithreaded decoder. «Other» = drift recovery, NB2, a7, a8.")
                                // IC8TEM-Claude (12/12, IU1DOF): le righe del motore sensibile (voce 391) prendono la strada di superldpc
                                + QStringLiteral (" ") + QCoreApplication::translate ("nbm::DecoderBench", "Lines of the sensitive engine («?») are counted in superldpc."), dlg};
      note->setWordWrap (true);
      v->addWidget (note);
      // IC8TEM-Claude (7/12): l'ordine in cui intervengono i decoder, spiegato come nel menu Decodifica
      auto * orderNote = new QLabel {QCoreApplication::translate ("nbm::DecoderBench", "Columns follow the order in which the decoders step in (1°, 2°…): multithread = BP+OSD (JTDX), then superldpc (Decodium) when BP and OSD fail, then SD (MSHV), then FT8S (JTDX, only in a QSO). In a QSO, SD and FT8S also take a quick first look at the DX signal. Columns of the decoder not in use are on the right, with «—»."), dlg};
      orderNote->setWordWrap (true);
      orderNote->setObjectName (QStringLiteral ("nbmMuted"));
      v->addWidget (orderNote);
      auto * table = new QTableWidget {dlg};
      table->setEditTriggers (QAbstractItemView::NoEditTriggers);
      table->setSelectionBehavior (QAbstractItemView::SelectRows);
      table->verticalHeader ()->setVisible (false);
      QStringList const heads {QCoreApplication::translate ("nbm::DecoderBench", "Date UTC"), QCoreApplication::translate ("nbm::DecoderBench", "Time UTC"), QCoreApplication::translate ("nbm::DecoderBench", "Band"), QCoreApplication::translate ("nbm::DecoderBench", "MHz"), QCoreApplication::translate ("nbm::DecoderBench", "Mode"), QCoreApplication::translate ("nbm::DecoderBench", "Decoder"),
                               QCoreApplication::translate ("nbm::DecoderBench", "Total"), QCoreApplication::translate ("nbm::DecoderBench", "b8 pass 1"), QCoreApplication::translate ("nbm::DecoderBench", "b8 pass 2"), QCoreApplication::translate ("nbm::DecoderBench", "b8 pass 3"), QCoreApplication::translate ("nbm::DecoderBench", "b8 total"),
                               QCoreApplication::translate ("nbm::DecoderBench", "SD"), QCoreApplication::translate ("nbm::DecoderBench", "superldpc"), QCoreApplication::translate ("nbm::DecoderBench", "BP+OSD"), QCoreApplication::translate ("nbm::DecoderBench", "FT8S"), QCoreApplication::translate ("nbm::DecoderBench", "Other")};
      table->setColumnCount (heads.size ());
      table->setHorizontalHeaderLabels (heads);
      v->addWidget (table, 1);
      auto * summary = new QLabel {dlg};
      v->addWidget (summary);
      auto * buttons = new QHBoxLayout;
      auto * refresh = new QPushButton {QCoreApplication::translate ("nbm::DecoderBench", "Refresh"), dlg};
      auto * openCsv = new QPushButton {QCoreApplication::translate ("nbm::DecoderBench", "Open CSV"), dlg};
      auto * close = new QPushButton {QCoreApplication::translate ("nbm::DecoderBench", "Close"), dlg};
      buttons->addWidget (refresh);
      buttons->addWidget (openCsv);
      buttons->addStretch (1);
      buttons->addWidget (close);
      v->addLayout (buttons);

      auto const path = csvPath (dataDir);
      auto load = [table, summary, path, heads] {
          table->setRowCount (0);
          QFile f {path};
          QStringList rows;
          if (f.open (QIODevice::ReadOnly | QIODevice::Text))
            {
              QTextStream ts {&f};
              while (!ts.atEnd ())
                {
                  auto const l = ts.readLine ().trimmed ();
                  if (!l.isEmpty () && !l.startsWith (QLatin1String ("data_utc"))) rows << l;
                }
            }
          int const keep = 500;   // ultime righe: il file puo' crescere molto
          if (rows.size () > keep) rows = rows.mid (rows.size () - keep);
          // IC8TEM-Claude (7/12): l'ordine delle colonne segue il decoder del periodo piu' recente (displayOrder);
          // sopra il nome il software di provenienza e il posto nell'ordine; «—» dove il decoder della riga non c'e'
          bool beta8 = false;
          for (int r = rows.size () - 1; r >= 0; --r)
            {
              auto const d = rows[r].section (';', DecoderCol, DecoderCol);
              if (d == QLatin1String ("beta8") || d.startsWith (QLatin1String ("multithread"))) {beta8 = d == QLatin1String ("beta8"); break;}
            }
          auto const order = displayOrder (beta8);
          QStringList labels;
          for (int c : order)
            {
              auto const o = origin (c, beta8);
              labels << (o.isEmpty () ? heads.value (c) : o + QLatin1Char ('\n') + heads.value (c));
            }
          table->setColumnCount (order.size ());
          table->setHorizontalHeaderLabels (labels);
          QVector<qint64> sums (heads.size (), 0);
          table->setRowCount (rows.size ());
          for (int r = 0; r < rows.size (); ++r)
            {
              int const row = rows.size () - 1 - r;   // il periodo piu' recente in alto
              auto const cols = rows[r].split (';');
              auto const rowDecoder = cols.value (DecoderCol);
              for (int k = 0; k < order.size (); ++k)
                {
                  int const c = order[k];
                  if (c >= cols.size () || c >= heads.size ()) continue;
                  bool const absent = notInDecoder (c, rowDecoder);
                  auto * item = new QTableWidgetItem {absent ? QStringLiteral ("—") : cols[c]};
                  if (c >= kFirstNumber)
                    {
                      item->setTextAlignment ((absent ? Qt::AlignHCenter : Qt::AlignRight) | Qt::AlignVCenter);
                      if (!absent) sums[c] += cols[c].toLongLong ();
                    }
                  if (absent) item->setForeground (QColor {0x9a, 0xa0, 0xa6});
                  table->setItem (row, k, item);
                }
            }
          table->resizeColumnsToContents ();
          QStringList parts;
          for (int c : order) if (c >= kFirstNumber) parts << QStringLiteral ("%1 %2").arg (heads.value (c)).arg (sums[c]);
          summary->setText (QCoreApplication::translate ("nbm::DecoderBench", "%1 periods · %2").arg (rows.size ()).arg (parts.join (QStringLiteral (" · "))));
        };
      load ();
      // IC8TEM-Claude (7/12, IC8TEM: «deve avere aggiornamento automatico»): ogni 2 s, se il CSV e' cambiato
      // (dimensione o ora), la tabella si ricarica; la riga scelta e lo scorrimento restano dove sono
      {
        auto * timer = new QTimer {dlg};
        auto stamp = std::make_shared<QPair<qint64, QDateTime>> ();
        auto readStamp = [path] {QFileInfo const i {path}; return qMakePair (i.exists () ? i.size () : -1, i.lastModified ());};
        *stamp = readStamp ();
        QObject::connect (timer, &QTimer::timeout, dlg, [table, load, stamp, readStamp] {
            auto const now = readStamp ();
            if (now == *stamp) return;
            *stamp = now;
            int const selected = table->currentRow ();
            int const shown = table->rowCount ();
            int const scroll = table->verticalScrollBar ()->value ();
            load ();
            int const added = table->rowCount () - shown;   // le nuove entrano in alto
            if (selected >= 0 && added >= 0) table->selectRow (selected + added);
            if (scroll > 0 && added >= 0) table->verticalScrollBar ()->setValue (scroll + added * table->verticalHeader ()->defaultSectionSize ());
          });
        timer->start (2000);
      }
      QObject::connect (refresh, &QPushButton::clicked, dlg, load);
      QObject::connect (openCsv, &QPushButton::clicked, dlg, [path] {QDesktopServices::openUrl (QUrl::fromLocalFile (path));});
      QObject::connect (close, &QPushButton::clicked, dlg, &QDialog::close);
      dlg->show ();
    }
  }
}
