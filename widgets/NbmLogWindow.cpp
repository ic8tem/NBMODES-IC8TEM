// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (7/12, bozzetto approvato): finestra Log come MSHV-IC8TEM. Vedi NbmLogWindow.hpp.
#include "NbmLogWindow.hpp"
#include "NbmMenuTips.hpp"
#include "NbmLogBook.hpp"
#include "NbmLogOrder.hpp"
#include "NbmAircraft.hpp"
#include "NbmImport.hpp"
#include "NbmResources.hpp"   // voce 522: nbm::MemoryStep
#include "logbook/WorkedBefore.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QFontDatabase>
#include <QPlainTextEdit>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QLockFile>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QRadioButton>
#include <QSaveFile>
#include <QSettings>
#include <QSpinBox>
#include <QTableWidget>
#include <QTextStream>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include "Logger.hpp"
#include "NbmLogStates.hpp"

namespace
{
  using nbm::logbook::field;
  // colonne della tabella (come il bozzetto): titolo, campo ADIF (vuoto = calcolato)
  struct Col {char const * title; char const * adif;};
  Col const kCols[] = {
    {QT_TRANSLATE_NOOP ("nbm::LogWindow", "Date"), "QSO_DATE"}, {QT_TRANSLATE_NOOP ("nbm::LogWindow", "Start"), "TIME_ON"},
    {QT_TRANSLATE_NOOP ("nbm::LogWindow", "End"), "TIME_OFF"}, {QT_TRANSLATE_NOOP ("nbm::LogWindow", "Callsign"), "CALL"},
    {QT_TRANSLATE_NOOP ("nbm::LogWindow", "Locator"), "GRIDSQUARE"}, {QT_TRANSLATE_NOOP ("nbm::LogWindow", "Sent"), "RST_SENT"},
    {QT_TRANSLATE_NOOP ("nbm::LogWindow", "Rcvd"), "RST_RCVD"}, {QT_TRANSLATE_NOOP ("nbm::LogWindow", "Mode"), "MODE"},
    {QT_TRANSLATE_NOOP ("nbm::LogWindow", "Band"), "BAND"}, {QT_TRANSLATE_NOOP ("nbm::LogWindow", "Freq kHz"), "FREQ"},
    {QT_TRANSLATE_NOOP ("nbm::LogWindow", "Prop"), "PROP_MODE"}, {QT_TRANSLATE_NOOP ("nbm::LogWindow", "Distance"), ""},
    {QT_TRANSLATE_NOOP ("nbm::LogWindow", "Comment"), "COMMENT"}};
  int const kNCols = int (sizeof kCols / sizeof kCols[0]);
  int const kRecordRole = Qt::UserRole + 1;

  // voce 837: celle di Data, Inizio e Fine. Si confrontano data e ora insieme, a parita' l'ordine del file; mai il testo
  class WhenItem final : public QTableWidgetItem
  {
  public:
    WhenItem (QString const& text, qint64 when, int record) : QTableWidgetItem {text}, when_ {when}, record_ {record} {}
    bool operator< (QTableWidgetItem const& other) const override
    {
      auto const * o = dynamic_cast<WhenItem const *> (&other);
      if (!o) return QTableWidgetItem::operator< (other);
      return when_ != o->when_ ? when_ < o->when_ : record_ < o->record_;
    }
  private:
    qint64 when_;
    int record_;
  };

  QString niceDate (QString const& d) {return d.size () == 8 ? d.left (4) + '-' + d.mid (4, 2) + '-' + d.mid (6, 2) : d;}
  QString niceTime (QString const& t) {return t.size () >= 4 ? t.left (2) + ':' + t.mid (2, 2) + (t.size () >= 6 ? ':' + t.mid (4, 2) : QString {}) : t;}
}

namespace nbm
{
  LogWindow::LogWindow (QString const& adifPath, QSettings * settings, Hooks hooks, QWidget * parent)
    : QDialog {parent}
    , path_ {adifPath}
    , settings_ {settings}
    , hooks_ {std::move (hooks)}
  {
    setWindowTitle (tr ("NBMODES-IC8TEM log"));
    setAttribute (Qt::WA_DeleteOnClose);
    resize (1100, 640);
    auto * v = new QVBoxLayout {this};

    auto * head = new QHBoxLayout;
    auto * menuBtn = new QToolButton {this};
    menuBtn->setText (tr ("☰ Menu"));
    menuBtn->setPopupMode (QToolButton::InstantPopup);
    auto * menu = new QMenu {menuBtn};
    connect (nbm::named (menu->addAction (tr ("Create new log (with a copy of the old one)")), "nbmActLogNew"), &QAction::triggered, this, [this] {newLog (true);});
    connect (nbm::named (menu->addAction (tr ("Create a copy of the log")), "nbmActLogCopy"), &QAction::triggered, this, [this] {
        auto const copy = path_ + QDateTime::currentDateTimeUtc ().toString (QStringLiteral ("'.copia-'yyyyMMdd-HHmmss"));
        if (QFile::copy (path_, copy))
          QMessageBox::information (this, windowTitle (), tr ("Copy saved:\n%1").arg (QDir::toNativeSeparators (copy)));
      });
    menu->addSeparator ();
    connect (nbm::named (menu->addAction (tr ("Add ADIF to the log (without duplicates)…")), "nbmActLogAddAdif"), &QAction::triggered, this, [this] {
        auto const src = QFileDialog::getOpenFileName (this, tr ("Add ADIF to the log"), QDir::homePath (), tr ("ADIF (*.adi *.adif)"));
        if (src.isEmpty ()) return;
        // IC8TEM-Claude (22/12, voce 517): nel thread della finestra un ADIF grande fermava decodifica e TX; ora lo fa
        // MainWindow in un thread a parte (riepilogo e «gia' lavorato» a fine lavoro)
        if (hooks_.importAdif)
          {
            // a fine lavoro MainWindow chiama refreshIfIdle: niente reload qui, cancellerebbe le modifiche fatte intanto
            hooks_.importAdif (src, {});
            return;
          }
        auto const r = nbm::importQsos (nbm::ImportKind::Adif, src, path_);
        if (!r.error.isEmpty ()) {QMessageBox::warning (this, windowTitle (), r.error); return;}
        reload ();
        if (hooks_.logChanged) hooks_.logChanged ();
        QMessageBox::information (this, windowTitle (), tr ("QSOs read: %1\nadded: %2\nalready in the log: %3\nwithout callsign or date: %4")
                                  .arg (r.read).arg (r.written).arg (r.duplicates).arg (r.skipped));
      });
    if (hooks_.importOther)
      connect (nbm::named (menu->addAction (tr ("Add from QLog / Log4OM / CQRLOG / KLog…")), "nbmActLogAddOther"), &QAction::triggered, this, [this] {
          hooks_.importOther (0);
          reload ();
        });
    menu->addSeparator ();
    connect (nbm::named (menu->addAction (tr ("Export selected in ADIF…")), "nbmActLogExportSel"), &QAction::triggered, this, [this] {exportAdif (true);});
    connect (nbm::named (menu->addAction (tr ("Export all in ADIF…")), "nbmActLogExportAll"), &QAction::triggered, this, [this] {exportAdif (false);});
    connect (nbm::named (menu->addAction (tr ("Export in Cabrillo…")), "nbmActLogCabrillo"), &QAction::triggered, this, [this] {exportCabrillo ();});
    connect (nbm::named (menu->addAction (tr ("Export in EDI (VHF/UHF contests)…")), "nbmActLogEdi"), &QAction::triggered, this, [this] {exportEdi ();});
    connect (nbm::named (menu->addAction (tr ("Extract for one station (OQRS)…")), "nbmActLogOqrs"), &QAction::triggered, this, [this] {oqrsExtract ();});
    // IC8TEM-Claude (7/12, voce 57, IC8TEM: «invio a Club Log, LoTW ed eQSL dalla finestra Log … ok inserisci»):
    // i QSO selezionati (o tutti, dopo conferma) al servizio scelto
    if (hooks_.upload)
      {
        menu->addSeparator ();
        auto * send = menu->addMenu (tr ("Send selected QSOs to"));
        send->setObjectName (QStringLiteral ("nbmMenuLogSend"));   // voce 412
        int target = 0;
        for (auto const& t : {QStringLiteral ("Club Log"), QStringLiteral ("QRZ Logbook"), QStringLiteral ("eQSL"),
                              QStringLiteral ("LoTW (TQSL)")})
          {
            connect (send->addAction (t), &QAction::triggered, this, [this, target, t] {
                QStringList recs;
                for (int i : selectedRecords ()) recs << records_.value (i);
                if (recs.isEmpty ())
                  {
                    if (QMessageBox::question (this, windowTitle (), tr ("No QSO selected: send all %1 QSOs of the log to %2?")
                                               .arg (records_.size ()).arg (t)) != QMessageBox::Yes) return;
                    recs = records_;
                  }
                hooks_.upload (target, recs);
              });
            ++target;
          }
      }
    if (hooks_.notSent)   // voce 941
      connect (nbm::named (menu->addAction (tr ("QSOs not sent…")), "nbmActLogNotSent"), &QAction::triggered, this, [this] {hooks_.notSent ();});
    menu->addSeparator ();
    connect (menu->addAction (tr ("Find and delete duplicate QSOs…")), &QAction::triggered, this, [this] {findDuplicates ();});
    if (hooks_.isUsa && hooks_.usState)
      connect (nbm::named (menu->addAction (tr ("Fill in the missing US states…")), "nbmActLogStates"), &QAction::triggered, this, [this] {fillStates ();});
    connect (nbm::named (menu->addAction (tr ("US states by band…")), "nbmActLogStatesTable"), &QAction::triggered, this, [this] {showStates ();});   // voce 867
    connect (menu->addAction (tr ("Log statistics by band and mode")), &QAction::triggered, this, [this] {showStatistics ();});
    menuBtn->setMenu (menu);
    head->addWidget (menuBtn);
    head->addWidget (new QLabel {tr ("Find:"), this});
    find_ = new QLineEdit {this};
    find_->setPlaceholderText (tr ("callsign, locator, comment…"));
    find_->setClearButtonEnabled (true);
    head->addWidget (find_, 1);
    fictOn_ = new QCheckBox {tr ("Fictitious log reset (UTC):"), this};
    // IC8TEM-Claude (7/12, IC8TEM: «deve valere anche per il gia' lavorato? si soprattutto»)
    fictOn_->setToolTip (tr ("Show and count as worked only the QSOs from this UTC date and time (YYYYMMDDHHmmSS): older QSOs are shown as new again in the decodes. The log itself is not changed"));
    fictWhen_ = new QLineEdit {this};
    fictWhen_->setObjectName (QStringLiteral ("nbmFictWhen"));   // per NBM_LOGWIN_TIP (prova a vista)
    fictWhen_->setPlaceholderText (QStringLiteral ("YYYYMMDDHHmmSS"));
    fictWhen_->setMaximumWidth (130);
    // IC8TEM-Claude (9/12, voce 56): come si scrive la data; in rosso se non e' valida (allora non filtra niente)
    fictWhen_->setToolTip (tr ("UTC date YYYYMMDD, optionally followed by hhmmss; separators are ignored.\nShown in red when it is not a valid date: then nothing is filtered"));
    fictOn_->setChecked (settings_->value ("NBM/Log/FictOn", false).toBool ());
    fictWhen_->setText (settings_->value ("NBM/Log/FictWhen").toString ());
    head->addWidget (fictOn_);
    head->addWidget (fictWhen_);
    count_ = new QLabel {this};
    head->addWidget (count_);
    v->addLayout (head);

    table_ = new QTableWidget {this};
    table_->setColumnCount (kNCols);
    QStringList titles;
    for (auto const& c : kCols) titles << tr (c.title);
    table_->setHorizontalHeaderLabels (titles);
    table_->setSelectionBehavior (QAbstractItemView::SelectRows);
    table_->setEditTriggers (QAbstractItemView::NoEditTriggers);
    table_->verticalHeader ()->setVisible (false);
    // IC8TEM-Claude (16/12, voce 447 A1, IC8TEM: «Sì, tutte e sei»): la larghezza delle colonne si misura sulle prime 200
    // righe (le piu' recenti, in cima) e non su ogni cella: con 10.000 QSO erano 130.000 misure dopo ogni QSO a log
    table_->horizontalHeader ()->setResizeContentsPrecision (200);
    table_->setSortingEnabled (true);
    v->addWidget (table_, 1);
    connect (table_, &QTableWidget::cellDoubleClicked, this, [this] (int row, int) {
        if (auto * it = table_->item (row, 0)) editQso (it->data (kRecordRole).toInt (), false);
      });

    auto * buttons = new QHBoxLayout;
    auto * edit = new QPushButton {tr ("Edit QSO"), this};
    auto * add = new QPushButton {tr ("Add QSO manually"), this};
    auto * del = new QPushButton {tr ("Delete selected"), this};
    auto * sort = new QPushButton {tr ("Default sort"), this};
    auto * close = new QPushButton {tr ("Close"), this};
    for (auto * b : {edit, add, del, sort}) buttons->addWidget (b);
    if (hooks_.notSent)   // voce 941
      {
        notSent_ = new QPushButton {this};
        notSent_->setObjectName (QStringLiteral ("nbmLogNotSent"));
        buttons->addWidget (notSent_);
        connect (notSent_, &QPushButton::clicked, this, [this] {hooks_.notSent ();});
        refreshNotSent ();
      }
    buttons->addStretch (1);
    buttons->addWidget (close);
    v->addLayout (buttons);
    connect (edit, &QPushButton::clicked, this, [this] {
        auto const sel = selectedRecords ();
        if (sel.size () != 1) {QMessageBox::information (this, windowTitle (), tr ("Select one QSO to edit.")); return;}
        editQso (sel.first (), false);
      });
    connect (add, &QPushButton::clicked, this, [this] {editQso (-1, true);});
    connect (del, &QPushButton::clicked, this, [this] {deleteSelected ();});
    connect (sort, &QPushButton::clicked, this, [this] {table_->sortItems (0, Qt::DescendingOrder);});
    connect (close, &QPushButton::clicked, this, &QDialog::close);
    connect (find_, &QLineEdit::textChanged, this, [this] {fill ();});
    connect (fictOn_, &QCheckBox::toggled, this, [this] (bool on) {
        settings_->setValue ("NBM/Log/FictOn", on);
        fill ();
        if (hooks_.fictChanged) hooks_.fictChanged ();
      });
    connect (fictWhen_, &QLineEdit::editingFinished, this, [this] {
        settings_->setValue ("NBM/Log/FictWhen", fictWhen_->text ().trimmed ());
        fill ();
        if (hooks_.fictChanged) hooks_.fictChanged ();
      });
    reload ();
  }

  void LogWindow::refreshNotSent ()
  {
    if (notSent_) notSent_->setText (tr ("Not sent (%1)").arg (hooks_.notSentCount ? hooks_.notSentCount () : 0));
  }

  void LogWindow::reload ()
  {
    QFileInfo const info {path_};   // prima della lettura: un QSO che arriva intanto si vede al salvataggio
    loadedSize_ = info.exists () ? info.size () : -1;
    loadedTime_ = info.lastModified ();
    QFile f {path_};
    // IC8TEM-Claude (22/12, voce 522, log di IW2DNI del 19/12): 4 s dopo ogni QSO, con un log grande decine di MB insieme
    nbm::MemoryStep memory {"rilettura della finestra Log"};
    QString text;
    if (f.open (QIODevice::ReadOnly)) text = QString::fromUtf8 (f.readAll ());
    auto const b = nbm::logbook::parse (text);
    memory.sample ();
    header_ = b.header;
    records_ = b.records;
    loaded_ = records_;
    fill ();
  }

  void LogWindow::refreshIfIdle ()
  {
    // revisione: non con un dialogo aperto (esportazione Cabrillo/EDI legge la selezione dopo il dialogo)
    if (!isVisible () || records_ != loaded_) return;
    // IC8TEM-Claude (16/12, voce 447 A1, revisione): la rilettura ora arriva 4 s dopo il log e una finestra di dialogo
    // aperta in quei secondi e' piu' probabile: si riprova ogni 2 s finche' si chiude (prima il QSO restava nascosto
    // fino al QSO dopo)
    if (QApplication::activeModalWidget ())
      {
        if (!retryQueued_)
          {
            retryQueued_ = true;
            QTimer::singleShot (2000, this, [this] {retryQueued_ = false; refreshIfIdle ();});
          }
        return;
      }
    QFileInfo const info {path_};
    if (info.exists () && info.size () == loadedSize_ && info.lastModified () == loadedTime_) return;
    reload ();
  }

  void LogWindow::fill ()
  {
    auto const my = hooks_.myGrid ? nbm::GeoPoint::fromLocator (hooks_.myGrid ()) : nbm::GeoPoint {};
    auto const needle = find_->text ().trimmed ();
    // IC8TEM-Claude (9/12, voce 56): stessa data del «gia' lavorato» (nbm::parseLogResetUtc): prima si confrontava
    // il testo, cosi' «2026-12-01» o una data impossibile filtravano la vista ma non il «gia' lavorato»
    auto const fictText = fictWhen_->text ().trimmed ();
    QDateTime const fromUtc = fictOn_->isChecked () ? nbm::parseLogResetUtc (fictText) : QDateTime {};
    QString const from = fromUtc.isValid () ? fromUtc.toString (QStringLiteral ("yyyyMMddHHmmss")) : QString {};
    fictWhen_->setStyleSheet (fictOn_->isChecked () && !fictText.isEmpty () && !fromUtc.isValid ()
                              ? QStringLiteral ("QLineEdit {color: #c0392b;}") : QString {});
    // IC8TEM-Claude (16/12, voce 447 A1, IC8TEM: «Sì, tutte e sei»): prima le righe da mostrare, poi la tabella in un
    // colpo solo (setRowCount) a disegno spento; prima insertRow riga per riga col disegno acceso, a ogni QSO a log
    // (voce 405) e a ogni tasto nella ricerca. Stesse celle, stesso ordine
    QVector<int> rows;
    rows.reserve (records_.size ());
    for (int i = 0; i < records_.size (); ++i)
      {
        auto const& r = records_[i];
        if (!needle.isEmpty () && !r.contains (needle, Qt::CaseInsensitive)) continue;
        if (!from.isEmpty ())
          {
            auto const when = field (r, QStringLiteral ("QSO_DATE")) + field (r, QStringLiteral ("TIME_ON")).leftJustified (6, '0');
            if (when < from) continue;
          }
        rows << i;
      }
    table_->setUpdatesEnabled (false);
    table_->setSortingEnabled (false);
    table_->setRowCount (0);
    table_->setRowCount (rows.size ());
    int const shown = rows.size ();
    for (int row = 0; row < rows.size (); ++row)
      {
        int const i = rows[row];
        auto const& r = records_[i];
        for (int c = 0; c < kNCols; ++c)
          {
            QString t;
            QString const name = QLatin1String (kCols[c].adif);
            if (name == QLatin1String ("QSO_DATE")) t = niceDate (field (r, name));
            else if (name == QLatin1String ("TIME_ON") || name == QLatin1String ("TIME_OFF")) t = niceTime (field (r, name));
            else if (name == QLatin1String ("MODE"))
              {
                t = field (r, QStringLiteral ("SUBMODE"));
                if (t.isEmpty ()) t = field (r, name);
              }
            else if (name == QLatin1String ("FREQ"))
              {
                double const mhz = field (r, name).toDouble ();
                t = mhz > 0 ? QString::number (mhz * 1000.0, 'f', 1) : QString {};
              }
            else if (name.isEmpty ())
              {
                auto const g = nbm::GeoPoint::fromLocator (field (r, QStringLiteral ("GRIDSQUARE")));
                if (my.valid && g.valid) t = QStringLiteral ("%1 km").arg (qRound (nbm::aircraft::distanceKm (my, g)));
              }
            else t = field (r, name);
            QTableWidgetItem * it;
            if (c < 3)   // voce 837: Data e Inizio valgono l'inizio del QSO, Fine la fine
              {
                auto const date = field (r, QStringLiteral ("QSO_DATE")), on = field (r, QStringLiteral ("TIME_ON"));
                it = new WhenItem {t, c < 2 ? nbm::logorder::when (date, on)
                                            : nbm::logorder::end (date, on, field (r, QStringLiteral ("QSO_DATE_OFF")), field (r, name)), i};
              }
            else it = new QTableWidgetItem {t};
            if (c == 0) it->setData (kRecordRole, i);
            table_->setItem (row, c, it);
          }
      }
    table_->setSortingEnabled (true);
    table_->sortItems (0, Qt::DescendingOrder);
    table_->resizeColumnsToContents ();
    table_->setUpdatesEnabled (true);
    count_->setText (tr ("QSOs in the log: %1").arg (records_.size ()) + (shown != records_.size () ? tr (" (shown %1)").arg (shown) : QString {}));
  }

  bool LogWindow::save (QString const& why)
  {
    // qualunque cosa vada storta il log resta com'e' e la tabella torna quella del file (revisione: dopo una scrittura
    // non riuscita gli indici della selezione erano vecchi e un secondo «Elimina» toglieva altri QSO)
    auto failed = [this] (QString const& text) {
        reload ();
        QMessageBox::warning (this, windowTitle (), text);
        return false;
      };
    // lo stesso blocco di WorkedBefore::add: nessuno accoda un QSO mentre si riscrive il file
    QLockFile lock {path_ + QStringLiteral (".lock")};
    lock.setStaleLockTime (30000);
    if (!lock.tryLock (3000)) return failed (tr ("The log is in use by another program: nothing has been changed, try again."));
    QFileInfo const now {path_};
    if (now.exists () && (now.size () != loadedSize_ || now.lastModified () != loadedTime_))
      {
        QFile f {path_};
        if (!f.open (QIODevice::ReadOnly)) return failed (f.errorString ());
        auto const disk = nbm::logbook::parse (QString::fromUtf8 (f.readAll ()));
        int const before = records_.size ();
        records_ = nbm::logbook::rebase (loaded_, records_, disk.records);
        if (!disk.header.isEmpty ()) header_ = disk.header;
        LOG_INFO ("Log: il file e' cambiato a finestra aperta (" << loaded_.size () << " -> " << disk.records.size ()
                  << " QSO): modifica riportata sul file di adesso, " << before << " -> " << records_.size ());
        loaded_ = disk.records;
      }
    // copia del log prima di ogni scrittura (come MSHV: «Create Log Backup»)
    // IC8TEM-Claude (13/12, log 05:20:48 e 05:21:13: doppi tolti, poi 55973 QSO eliminati e log completo reimportato):
    // la copia era una sola e ogni modifica cancellava la precedente; nel log reimportato mancavano 434 QSO, salvi solo
    // perche' dopo non c'erano state altre modifiche. Ora ogni copia ha la data e ne restano 5; quelle fatte prima di
    // togliere almeno 10 QSO stanno a parte (altre 5), cosi' le correzioni di tutti i giorni non le buttano via. Se la
    // copia non riesce (disco pieno) il log non si tocca
    QString copyName = QStringLiteral ("nessuna, il log era vuoto");
    if (QFileInfo {path_}.size () > 0)
      {
        auto const prefix = path_ + (loaded_.size () - records_.size () >= 10 ? QStringLiteral (".prima-di-eliminare-")
                                                                              : QStringLiteral (".prima-di-modifica-"));
        auto const copy = prefix + QDateTime::currentDateTimeUtc ().toString (QStringLiteral ("yyyyMMdd-HHmmss-zzz"));
        copyName = QFileInfo {copy}.fileName ();
        if (!QFile::copy (path_, copy))
          {
            LOG_WARN ("Log: copia " << copyName.toStdString () << " non riuscita, il log resta com'era");
            QFile::remove (copy);   // un pezzo di copia non serve
            return failed (tr ("The safety copy of the log could not be written (disk full?): the log has not been changed."));
          }
        auto const old = QFileInfo {path_}.absoluteDir ().entryInfoList ({QFileInfo {prefix}.fileName () + QLatin1Char ('*')},
                                                                       QDir::Files, QDir::Name | QDir::Reversed);
        for (int i = 5; i < old.size (); ++i)
          if (old[i].fileName () != copyName) QFile::remove (old[i].absoluteFilePath ());   // mai quella appena fatta (orologio indietro)
      }
    QSaveFile out {path_};
    if (!out.open (QIODevice::WriteOnly | QIODevice::Text)) return failed (out.errorString ());
    if (out.write (nbm::logbook::serialize ({header_, records_}).toUtf8 ()) < 0 || !out.commit ()) return failed (out.errorString ());
    LOG_INFO ("Log: " << why.toStdString () << " (" << records_.size () << " QSO; copia: " << copyName.toStdString () << ")");
    loaded_ = records_;
    QFileInfo const written {path_};
    loadedSize_ = written.size ();
    loadedTime_ = written.lastModified ();
    lock.unlock ();
    fill ();
    if (hooks_.logChanged) hooks_.logChanged ();
    return true;
  }

  QList<int> LogWindow::selectedRecords () const
  {
    QList<int> out;
    for (auto const& idx : table_->selectionModel ()->selectedRows ())
      if (auto * it = table_->item (idx.row (), 0)) out << it->data (kRecordRole).toInt ();
    return out;
  }

  void LogWindow::exportAdif (bool selectedOnly)
  {
    QStringList recs;
    if (selectedOnly) {for (int i : selectedRecords ()) recs << records_.value (i);}
    else recs = records_;
    if (recs.isEmpty ()) {QMessageBox::information (this, windowTitle (), tr ("No QSO selected.")); return;}
    auto const dst = QFileDialog::getSaveFileName (this, tr ("Export in ADIF"), QDir::homePath () + "/nbmodes-export.adi", tr ("ADIF (*.adi)"));
    if (dst.isEmpty () || refuseLogPath (dst, this)) return;
    QSaveFile out {dst};
    if (out.open (QIODevice::WriteOnly | QIODevice::Text))
      {
        out.write (nbm::logbook::serialize ({QString {}, recs}).toUtf8 ());
        if (out.commit ()) QMessageBox::information (this, windowTitle (), tr ("%1 QSOs exported.").arg (recs.size ()));
      }
  }

  // IC8TEM-Claude (12/12, IZ7NLJ via IC8TEM: «chiede anche l'estratto di log per stazioni che vengono collegate in
  // ft8/ft4 o altri modi per fare oqrs sui siti diversi da clublog»): tutti i QSO con una stazione (ogni modo e banda,
  // anche /P), da copiare nel modulo OQRS o da salvare in ADIF/CSV. Il nominativo proposto e' quello della riga scelta
  // o della ricerca. La logica e' in nbm::logbook (stationQsos, oqrsText, oqrsCsv; prova test_nbm_logbook)
  void LogWindow::oqrsExtract ()
  {
    QString call;
    auto const sel = selectedRecords ();
    if (!sel.isEmpty ()) call = field (records_.value (sel.first ()), QStringLiteral ("CALL"));
    if (call.isEmpty ()) call = find_->text ().trimmed ();
    bool ok = false;
    call = QInputDialog::getText (this, tr ("Extract for OQRS"),
                                  tr ("Callsign of the station (/P, /M and /QRP included; with another prefix or suffix only that callsign):"),
                                  QLineEdit::Normal, call.toUpper (), &ok).trimmed ().toUpper ();
    if (!ok || call.isEmpty ()) return;
    QStringList recs;
    for (int i : nbm::logbook::stationQsos (records_, call)) recs << records_.value (i);
    // revisione: nel titolo e nel nome del file il nominativo scritto (EA8/OZ7UV non e' OZ7UV), / -> _ nel file
    QString const base = call;
    QString const fileBase = QString {call}.replace (QLatin1Char ('/'), QLatin1Char ('_'));
    if (recs.isEmpty ())
      {
        QMessageBox::information (this, windowTitle (), tr ("No QSO with %1 in the log.").arg (base));
        return;
      }
    LOG_INFO ("Log: estratto per l'OQRS di " << base.toStdString () << ", " << recs.size () << " QSO");
    QDialog dlg {this};
    dlg.setWindowTitle (tr ("QSOs with %1 (for OQRS)").arg (base));
    dlg.resize (760, 420);
    auto * v = new QVBoxLayout {&dlg};
    auto * info = new QLabel {tr ("%1 QSOs with %2. Copy the lines into the OQRS form of the station (or of its QSL manager), "
                                  "or save them in ADIF or CSV to upload them.").arg (recs.size ()).arg (base), &dlg};
    info->setWordWrap (true);
    v->addWidget (info);
    auto * text = new QPlainTextEdit {&dlg};
    text->setReadOnly (true);
    text->setLineWrapMode (QPlainTextEdit::NoWrap);
    text->setFont (QFontDatabase::systemFont (QFontDatabase::FixedFont));
    text->setPlainText (nbm::logbook::oqrsText (recs));
    v->addWidget (text, 1);
    auto * row = new QHBoxLayout;
    auto * copy = new QPushButton {tr ("Copy"), &dlg};
    auto * adif = new QPushButton {tr ("Save ADIF…"), &dlg};
    auto * csv = new QPushButton {tr ("Save CSV…"), &dlg};
    auto * close = new QPushButton {tr ("Close"), &dlg};
    for (auto * b : {copy, adif, csv}) row->addWidget (b);
    row->addStretch (1);
    row->addWidget (close);
    v->addLayout (row);
    connect (copy, &QPushButton::clicked, &dlg, [text] {QApplication::clipboard ()->setText (text->toPlainText ());});
    auto saveAs = [this, &dlg, fileBase] (QString const& title, QString const& ext, QString const& filter, QString const& content) {
        auto const dst = QFileDialog::getSaveFileName (&dlg, title, QDir::homePath () + '/' + fileBase + QStringLiteral ("-qso.") + ext, filter);
        if (dst.isEmpty () || refuseLogPath (dst, &dlg)) return;
        QSaveFile out {dst};
        if (!out.open (QIODevice::WriteOnly) || out.write (content.toUtf8 ()) < 0 || !out.commit ())
          QMessageBox::warning (&dlg, windowTitle (), out.errorString ());
      };
    connect (adif, &QPushButton::clicked, &dlg, [saveAs, recs, this] {
        saveAs (tr ("Save ADIF"), QStringLiteral ("adi"), tr ("ADIF (*.adi)"), nbm::logbook::serialize ({QString {}, recs}));
      });
    connect (csv, &QPushButton::clicked, &dlg, [saveAs, recs, this] {
        saveAs (tr ("Save CSV"), QStringLiteral ("csv"), tr ("CSV (*.csv)"), nbm::logbook::oqrsCsv (recs));
      });
    connect (close, &QPushButton::clicked, &dlg, &QDialog::accept);
    dlg.exec ();
  }

  // IC8TEM-Claude (12/12, revisione dell'estratto OQRS, sessione generale): un'esportazione scelta col nome del log
  // (wsjtx_log.adi) lo sostituiva con l'estratto. Ora si rifiuta con un avviso (su Windows senza maiuscole/minuscole)
  bool LogWindow::refuseLogPath (QString const& dst, QWidget * parent)
  {
    QString const a = QFileInfo {dst}.canonicalFilePath ();
    QString const b = QFileInfo {path_}.canonicalFilePath ();
#ifdef Q_OS_WIN
    Qt::CaseSensitivity const cs = Qt::CaseInsensitive;
#else
    Qt::CaseSensitivity const cs = Qt::CaseSensitive;
#endif
    if (a.isEmpty () || b.isEmpty () || a.compare (b, cs) != 0) return false;
    QMessageBox::warning (parent, windowTitle (), tr ("This is the log file itself: choose another file name."));
    return true;
  }

  void LogWindow::exportCabrillo ()
  {
    bool ok = false;
    auto const contest = QInputDialog::getText (this, tr ("Export in Cabrillo"), tr ("Contest name:"), QLineEdit::Normal, QString {}, &ok);
    if (!ok) return;
    auto recs = records_;
    if (!selectedRecords ().isEmpty ()) {recs.clear (); for (int i : selectedRecords ()) recs << records_.value (i);}
    auto const dst = QFileDialog::getSaveFileName (this, tr ("Export in Cabrillo"), QDir::homePath () + "/nbmodes.log", tr ("Cabrillo (*.log *.cbr)"));
    if (dst.isEmpty () || refuseLogPath (dst, this)) return;
    QSaveFile out {dst};
    if (out.open (QIODevice::WriteOnly))
      {
        out.write (nbm::logbook::cabrillo (recs, hooks_.myCall ? hooks_.myCall () : QString {}, contest).toUtf8 ());
        out.commit ();
      }
  }

  void LogWindow::exportEdi ()
  {
    bool ok = false;
    auto const band = QInputDialog::getItem (this, tr ("Export in EDI"), tr ("Band:"),
                                             {QStringLiteral ("2m"), QStringLiteral ("70cm"), QStringLiteral ("23cm"), QStringLiteral ("6m"), QStringLiteral ("4m")}, 0, false, &ok);
    if (!ok) return;
    auto const contest = QInputDialog::getText (this, tr ("Export in EDI"), tr ("Contest name:"), QLineEdit::Normal, QString {}, &ok);
    if (!ok) return;
    auto recs = records_;
    if (!selectedRecords ().isEmpty ()) {recs.clear (); for (int i : selectedRecords ()) recs << records_.value (i);}
    auto const myGrid = hooks_.myGrid ? hooks_.myGrid () : QString {};
    auto const my = nbm::GeoPoint::fromLocator (myGrid);
    auto const dst = QFileDialog::getSaveFileName (this, tr ("Export in EDI"), QDir::homePath () + "/nbmodes-" + band + ".edi", tr ("EDI (*.edi)"));
    if (dst.isEmpty () || refuseLogPath (dst, this)) return;
    QSaveFile out {dst};
    if (out.open (QIODevice::WriteOnly))
      {
        out.write (nbm::logbook::edi (recs, hooks_.myCall ? hooks_.myCall () : QString {}, myGrid, band, contest,
                                      [my] (QString const& g) {
                                        auto const p = nbm::GeoPoint::fromLocator (g);
                                        return my.valid && p.valid ? qRound (nbm::aircraft::distanceKm (my, p)) : 0;
                                      }).toLatin1 ());
        out.commit ();
      }
  }

  void LogWindow::findDuplicates ()
  {
    QDialog d {this};
    d.setWindowTitle (tr ("Duplicate QSOs"));
    auto * v = new QVBoxLayout {&d};
    v->addWidget (new QLabel {tr ("Duplicates are QSOs with the same callsign, band and mode, and:"), &d});
    auto * same = new QRadioButton {tr ("the same start time (identical QSOs)"), &d};
    auto * win = new QRadioButton {tr ("start within (minutes):"), &d};
    auto * mins = new QSpinBox {&d};
    mins->setRange (1, 240);
    mins->setValue (10);
    auto * day = new QRadioButton {tr ("the same UTC day"), &d};
    same->setChecked (true);
    v->addWidget (same);
    auto * h = new QHBoxLayout;
    h->addWidget (win);
    h->addWidget (mins);
    h->addStretch (1);
    v->addLayout (h);
    v->addWidget (day);
    auto * note = new QLabel {tr ("In every group the most complete QSO is kept (locator, reports, comment); the others are deleted after confirmation."), &d};
    note->setWordWrap (true);
    v->addWidget (note);
    auto * bb = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &d};
    v->addWidget (bb);
    connect (bb, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    connect (bb, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    if (d.exec () != QDialog::Accepted) return;
    int const mode = same->isChecked () ? 0 : win->isChecked () ? 1 : 2;
    auto const groups = nbm::logbook::duplicateGroups (records_, mode, mins->value ());
    QList<int> drop;
    for (auto const& g : groups) drop << g.mid (1);
    if (drop.isEmpty ()) {QMessageBox::information (this, windowTitle (), tr ("No duplicate QSOs found.")); return;}
    if (QMessageBox::question (this, windowTitle (), tr ("%1 duplicate QSOs in %2 groups: delete them from the log?\nA copy of the log is kept.")
                               .arg (drop.size ()).arg (groups.size ())) != QMessageBox::Yes) return;
    std::sort (drop.begin (), drop.end (), std::greater<int> ());
    for (int i : drop) records_.removeAt (i);
    save (QStringLiteral ("%1 QSO doppi tolti").arg (drop.size ()));
  }

  // IC8TEM-Claude (30/12, voce 858): prima i numeri, poi la conferma; la copia del log la fa save ()
  void LogWindow::fillStates ()
  {
    QApplication::setOverrideCursor (Qt::WaitCursor);
    auto const r = nbm::logbook::fillUsStates (records_, hooks_.isUsa, hooks_.usState);
    QApplication::restoreOverrideCursor ();
    LOG_INFO ("Log, stati USA mancanti: trovati " << r.filled << ", incerti " << r.unsure << ", senza locatore " << r.noGrid);
    QString const rest = tr ("Left empty: %1 (square across more than one state), %2 (no locator).").arg (r.unsure).arg (r.noGrid);
    if (!r.filled)
      {
        QMessageBox::information (this, windowTitle (), tr ("No missing US state can be filled in.") + QLatin1Char ('\n') + rest);
        return;
      }
    if (QMessageBox::question (this, windowTitle (), tr ("US state found for %1 QSOs that have none: write it in the log?\n\n%2\n\n%3\nStates already in the log are not changed. A copy of the log is kept.")
                               .arg (r.filled).arg (r.sample.join (QLatin1Char ('\n')) + (r.filled > r.sample.size () ? QStringLiteral ("\n…") : QString {}), rest))
        != QMessageBox::Yes) return;
    nbm::qsofix::Pairs pairs;
    for (int i = 0; i < records_.size () && i < r.records.size (); ++i)
      if (records_[i] != r.records[i]) pairs << qMakePair (records_[i], r.records[i]);
    records_ = r.records;
    if (save (QStringLiteral ("stato USA scritto in %1 QSO").arg (r.filled)) && hooks_.corrected) hooks_.corrected (pairs, true);   // voce 940
  }

  // IC8TEM-Claude (31/12, voce 867, IC8TEM: «Solo stati USA»): i 50 stati per banda. Si legge e basta, il log non cambia
  void LogWindow::showStates ()
  {
    QApplication::setOverrideCursor (Qt::WaitCursor);
    auto const s = nbm::logbook::usStatesByBand (records_, hooks_.isUsa, hooks_.usState);
    QApplication::restoreOverrideCursor ();
    QDialog d {this};
    d.setObjectName (QStringLiteral ("nbmStatesDialog"));
    d.setWindowTitle (tr ("US states by band"));
    auto * v = new QVBoxLayout {&d};
    auto * head = new QLabel {tr ("Worked: %1 of 50 · confirmed: %2 of 50").arg (s.count ({}, 1)).arg (s.count ({}, 2)), &d};
    head->setObjectName (QStringLiteral ("nbmStatesHead"));
    v->addWidget (head);
    auto * t = new QTableWidget {s.states.size () + 1, s.bands.size () + 1, &d};
    t->setObjectName (QStringLiteral ("nbmStatesTable"));
    t->setHorizontalHeaderLabels (QStringList {tr ("All")} + s.bands);
    t->setVerticalHeaderLabels (QStringList {tr ("Total")} + s.states);
    t->setEditTriggers (QAbstractItemView::NoEditTriggers);
    t->setSelectionMode (QAbstractItemView::NoSelection);
    // lettera e colore insieme: si legge anche senza distinguere i colori
    auto const put = [this, t] (int row, int column, int level) {
        if (!level) return;
        auto * it = new QTableWidgetItem {level > 1 ? tr ("C", "state confirmed") : tr ("W", "state worked")};
        it->setTextAlignment (Qt::AlignCenter);
        it->setBackground (level > 1 ? QColor {0x1e, 0x8e, 0x3e} : QColor {0xff, 0xd9, 0x66});
        it->setForeground (level > 1 ? QColor {Qt::white} : QColor {Qt::black});
        it->setToolTip (level > 1 ? tr ("Confirmed (LoTW or card)") : tr ("Worked, not confirmed yet"));
        t->setItem (row, column, it);
      };
    for (int c = 0; c <= s.bands.size (); ++c)
      {
        auto const band = c ? s.bands[c - 1] : QString {};
        auto * sum = new QTableWidgetItem {QStringLiteral ("%1 / %2").arg (s.count (band, 1)).arg (s.count (band, 2))};
        sum->setTextAlignment (Qt::AlignCenter);
        sum->setToolTip (tr ("Worked / confirmed"));
        t->setItem (0, c, sum);
        for (int r = 0; r < s.states.size (); ++r) put (r + 1, c, c ? s.at (s.states[r], band) : s.any (s.states[r]));
      }
    t->resizeColumnsToContents ();
    v->addWidget (t, 1);
    auto * note = new QLabel {tr ("W = worked, C = confirmed by LoTW or card. DC counts as Maryland, as in the ARRL WAS award."), &d};
    note->setWordWrap (true);
    v->addWidget (note);
    if (s.unknown)
      {
        auto * rest = new QLabel {tr ("QSOs with US stations without a sure state: %1.").arg (s.unknown), &d};
        rest->setObjectName (QStringLiteral ("nbmStatesUnknown"));
        rest->setWordWrap (true);
        v->addWidget (rest);
      }
    d.resize (620, 560);
    d.exec ();
  }

  void LogWindow::showStatistics ()
  {
    auto const s = nbm::logbook::statistics (records_);
    QStringList modes;
    for (auto const& m : s) for (auto const& k : m.keys ()) if (!modes.contains (k)) modes << k;
    modes.sort ();
    QDialog d {this};
    d.setWindowTitle (tr ("Log statistics"));
    auto * v = new QVBoxLayout {&d};
    auto * t = new QTableWidget {s.size () + 1, modes.size () + 2, &d};
    QStringList heads {tr ("Band")};
    heads << modes << tr ("Total");
    t->setHorizontalHeaderLabels (heads);
    t->verticalHeader ()->setVisible (false);
    t->setEditTriggers (QAbstractItemView::NoEditTriggers);
    int row = 0;
    QMap<QString, int> colTotal;
    int grand = 0;
    for (auto b = s.constBegin (); b != s.constEnd (); ++b, ++row)
      {
        t->setItem (row, 0, new QTableWidgetItem {b.key ()});
        int sum = 0;
        for (int c = 0; c < modes.size (); ++c)
          {
            int const n = b.value ().value (modes[c]);
            sum += n;
            colTotal[modes[c]] += n;
            if (n) t->setItem (row, c + 1, new QTableWidgetItem {QString::number (n)});
          }
        grand += sum;
        t->setItem (row, modes.size () + 1, new QTableWidgetItem {QString::number (sum)});
      }
    t->setItem (row, 0, new QTableWidgetItem {tr ("Total")});
    for (int c = 0; c < modes.size (); ++c) t->setItem (row, c + 1, new QTableWidgetItem {QString::number (colTotal[modes[c]])});
    t->setItem (row, modes.size () + 1, new QTableWidgetItem {QString::number (grand)});
    t->resizeColumnsToContents ();
    v->addWidget (t);
    d.resize (640, 360);
    d.exec ();
  }

  void LogWindow::editQso (int record, bool isNew)
  {
    QString rec = isNew ? QString {} : records_.value (record);
    if (isNew)
      {
        auto const now = QDateTime::currentDateTimeUtc ();
        rec = nbm::logbook::setField (rec, QStringLiteral ("QSO_DATE"), now.toString (QStringLiteral ("yyyyMMdd")));
        rec = nbm::logbook::setField (rec, QStringLiteral ("TIME_ON"), now.toString (QStringLiteral ("HHmmss")));
      }
    QDialog d {this};
    d.setWindowTitle (isNew ? tr ("Add QSO manually") : tr ("Edit QSO"));
    auto * form = new QFormLayout {&d};
    QList<QPair<QString, QLineEdit *>> edits;
    for (char const * f : {"CALL", "QSO_DATE", "TIME_ON", "TIME_OFF", "GRIDSQUARE", "RST_SENT", "RST_RCVD", "MODE", "SUBMODE",
                           "BAND", "FREQ", "PROP_MODE", "STX", "SRX", "COMMENT"})
      {
        auto * e = new QLineEdit {field (rec, QLatin1String (f)), &d};
        form->addRow (QLatin1String (f), e);
        edits << qMakePair (QString {QLatin1String (f)}, e);
      }
    auto * bb = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &d};
    form->addRow (bb);
    connect (bb, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    connect (bb, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    if (d.exec () != QDialog::Accepted) return;
    for (auto const& e : edits)
      {
        auto value = e.second->text ().trimmed ();
        if (e.first != QLatin1String ("COMMENT") && e.first != QLatin1String ("BAND")) value = value.toUpper ();
        rec = nbm::logbook::setField (rec, e.first, value);
      }
    if (field (rec, QStringLiteral ("CALL")).isEmpty () || field (rec, QStringLiteral ("QSO_DATE")).size () != 8)
      {
        QMessageBox::warning (this, windowTitle (), tr ("Callsign and date (YYYYMMDD) are needed."));
        return;
      }
    auto const before = isNew ? QString {} : records_.value (record);
    if (!isNew && !nbm::qsofix::changed (before, rec)) return;   // niente di cambiato
    if (isNew) records_ << rec; else records_[record] = rec;
    bool const saved = save (isNew ? QStringLiteral ("QSO aggiunto a mano: %1").arg (field (rec, QStringLiteral ("CALL")))
                : QStringLiteral ("QSO modificato: %1").arg (field (rec, QStringLiteral ("CALL"))));
    if (saved && !isNew && hooks_.corrected) hooks_.corrected ({qMakePair (before, rec)}, false);   // voce 940
  }

  void LogWindow::deleteSelected ()
  {
    auto sel = selectedRecords ();
    if (sel.isEmpty ()) {QMessageBox::information (this, windowTitle (), tr ("No QSO selected.")); return;}
    QStringList calls;
    for (int i : sel.mid (0, 8)) calls << field (records_.value (i), QStringLiteral ("CALL"));
    if (QMessageBox::question (this, windowTitle (), tr ("Delete %1 QSOs from the log?\n%2\nA copy of the log is kept.")
                               .arg (sel.size ()).arg (calls.join (QStringLiteral (", ")) + (sel.size () > 8 ? QStringLiteral ("…") : QString {})))
        != QMessageBox::Yes) return;
    std::sort (sel.begin (), sel.end (), std::greater<int> ());
    for (int i : sel) records_.removeAt (i);
    save (QStringLiteral ("%1 QSO eliminati").arg (sel.size ()));
  }

  void LogWindow::newLog (bool keepOld)
  {
    if (QMessageBox::question (this, windowTitle (), tr ("Start a new empty log? The current one is kept as a copy next to it.")) != QMessageBox::Yes) return;
    if (keepOld)
      {
        auto const copy = path_ + QDateTime::currentDateTimeUtc ().toString (QStringLiteral ("'.vecchio-'yyyyMMdd-HHmmss"));
        if (!QFile::copy (path_, copy)) {QMessageBox::warning (this, windowTitle (), tr ("Could not copy the old log: nothing changed.")); return;}
      }
    reload ();   // il log nuovo e' vuoto davvero, anche dei QSO fatti a finestra aperta (stanno nella copia)
    records_.clear ();
    save (QStringLiteral ("log nuovo (il vecchio resta come copia)"));
  }
}
