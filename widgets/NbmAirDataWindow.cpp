// SPDX-License-Identifier: GPL-3.0-or-later
#include "NbmAirDataWindow.hpp"
#include "NbmTheme.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QCloseEvent>
#include <QEvent>
#include <QShowEvent>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

#include "Logger.hpp"
#include "qt_helpers.hpp"
#include "NbmKeychain.hpp"

namespace nbm
{
  namespace
  {
    QString const kVrsService {QStringLiteral ("NBMODES-IC8TEM/VRS")};

    QString hidden () {return AirDataWindow::tr ("(hidden)");}
  }

  namespace airdata
  {
    QString serviceName (Service s)
    {
      switch (s)
        {
        case Service::AdsbFi: return QStringLiteral ("adsb.fi");
        case Service::OpenSky: return QStringLiteral ("OpenSky");
        case Service::OpenSkyToken: return QStringLiteral ("OpenSky (token)");
        case Service::Vrs: return QStringLiteral ("VHF e Superiori");
        }
      return {};
    }

    AirExchange fromReply (QNetworkReply * reply, Service service, qint64 startedMs, QByteArray const& body,
                           QByteArray const& sentBody, QStringList const& secrets)
    {
      AirExchange x;
      x.utc = QDateTime::currentDateTimeUtc ();
      x.service = service;
      x.ms = qMax<qint64> (0, x.utc.toMSecsSinceEpoch () - startedMs);
      x.bytes = body.size ();
      if (!reply) return x;
      auto const h = hidden ();
      QUrl url = reply->request ().url ();
      url.setUserInfo ({});
      x.request = (reply->operation () == QNetworkAccessManager::PostOperation ? QStringLiteral ("POST ") : QStringLiteral ("GET "))
        + hide (url.toString (QUrl::FullyEncoded), secrets, h);
      for (auto const& name : reply->request ().rawHeaderList ())
        x.headers << hide (headerLine (name, reply->request ().rawHeader (name), h), secrets, h);
      if (!sentBody.isEmpty ()) x.sentBody = hide (hideFormSecrets (QString::fromUtf8 (sentBody), h), secrets, h);
      x.http = reply->attribute (QNetworkRequest::HttpStatusCodeAttribute).toInt ();
      x.limit = rateLimit (reply->rawHeaderPairs ());
      if (reply->error () != QNetworkReply::NoError) x.error = hide (reply->errorString (), secrets, h);
      if (service == Service::OpenSkyToken)
        x.body = hide (hideJsonSecrets (QString::fromUtf8 (body), h), secrets, h).toUtf8 ();
      else
        x.body = body;   // revisione: le risposte degli aerei non portano segreti; oscurarle rovinerebbe il JSON (password corte)
      return x;
    }

    VrsAccess vrsAccess (QSettings * settings)
    {
      VrsAccess a;
      if (!settings) return a;
      a.url = settings->value ("NBM/AS/VrsUrl").toString ().trimmed ();
      a.geoAlt = settings->value ("NBM/AS/VrsGeoAlt", true).toBool ();
      if (a.url.isEmpty ()) return a;
      a.user = qApp->property ("nbmVrsUser").toString ();
      a.password = qApp->property ("nbmVrsPassword").toString ();
      // revisione: il portachiavi si legge una volta e poi si tiene in memoria (su Linux e macOS ogni lettura lancia un
      // programma); importazione e «Togli» svuotano questa copia
      if (a.user.isEmpty () && a.password.isEmpty ())
        {
          a.user = keychain::load (kVrsService, QStringLiteral ("username"));
          a.password = keychain::load (kVrsService, QStringLiteral ("password"));
          qApp->setProperty ("nbmVrsUser", a.user);
          qApp->setProperty ("nbmVrsPassword", a.password);
        }
      return a;
    }
  }

  AirDataWindow::AirDataWindow (QSettings * settings, QWidget * parent)
    : QWidget {parent, Qt::Window}
    , settings_ {settings}
  {
    setObjectName (QStringLiteral ("nbmAirDataWindow"));
    setProperty ("nbmWindow", true);   // foto della 1.19 (1/1/2027): sfondo del tema, se no nei temi scuri restava chiara
    setAttribute (Qt::WA_StyledBackground);
    setAttribute (Qt::WA_DeleteOnClose);
    setWindowTitle (tr ("Aircraft data"));
    auto * v = new QVBoxLayout {this};
    auto * title = new QLabel {QString {"✈ "} + tr ("Aircraft data: exchange with adsb.fi, VHF e Superiori and OpenSky"), this};
    title->setObjectName ("nbmCardTitle");
    v->addWidget (title);
    status_ = new QLabel {this};
    status_->setObjectName ("nbmMuted");
    status_->setWordWrap (true);
    status_->setTextFormat (Qt::PlainText);   // revisione: testo del server mai come HTML
    v->addWidget (status_);

    list_ = new QTableWidget {0, 8, this};
    list_->setObjectName ("nbmAirDataList");
    list_->setHorizontalHeaderLabels ({"UTC", tr ("Service"), tr ("Request"), "HTTP", tr ("Time"), tr ("Bytes"), tr ("Limit left"), tr ("Error")});
    list_->horizontalHeader ()->setSectionResizeMode (2, QHeaderView::Stretch);
    // colonne strette alla misura del testo (fisse: nessun ricalcolo a ogni scambio, PC vecchi)
    auto const fm = fontMetrics ();
    auto const w = [&fm] (char const* s) {return fm.horizontalAdvance (QString::fromUtf8 (s)) + 18;};
    for (auto const& [c, s] : std::initializer_list<std::pair<int, char const*>> {{0, "00:00:00"}, {1, "VHF e Superiori"}, {3, "HTTP"}, {4, "99999 ms"}, {5, "999999"}, {6, "Limite rimasto"}, {7, "nessuna risposta in 20 s"}})
      list_->setColumnWidth (c, w (s));
    list_->verticalHeader ()->hide ();
    list_->setEditTriggers (QAbstractItemView::NoEditTriggers);
    list_->setSelectionBehavior (QAbstractItemView::SelectRows);
    list_->setMaximumHeight (150);
    v->addWidget (list_);

    tabs_ = new QTabWidget {this};
    auto * tablePage = new QWidget {this};
    auto * tv = new QVBoxLayout {tablePage};
    tv->setContentsMargins (0, 4, 0, 0);
    summary_ = new QLabel {tablePage};
    summary_->setObjectName ("nbmMuted");
    summary_->setTextFormat (Qt::PlainText);
    tv->addWidget (summary_);
    table_ = new QTableWidget {0, 9, tablePage};
    table_->setObjectName ("nbmAirDataTable");
    table_->setHorizontalHeaderLabels ({tr ("Code"), tr ("Flight"), tr ("Type"), tr ("Position"), tr ("Altitude ft"),
                                        tr ("Speed kt"), tr ("Track"), tr ("Age"), tr ("Result")});
    table_->horizontalHeader ()->setSectionResizeMode (8, QHeaderView::Stretch);
    for (auto const& [c, s] : std::initializer_list<std::pair<int, char const*>> {{0, "4CA123"}, {1, "TST1234"}, {2, "B738"}, {3, "41.520N 14.250E"}, {4, "Quota ft"}, {5, "Vel. nodi"}, {6, "Rotta"}, {7, "999 s"}})
      table_->setColumnWidth (c, w (s));
    table_->verticalHeader ()->hide ();
    table_->setEditTriggers (QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior (QAbstractItemView::SelectRows);
    tv->addWidget (table_, 1);
    tabs_->addTab (tablePage, tr ("Control table"));
    auto mono = QFontDatabase::systemFont (QFontDatabase::FixedFont);
    raw_ = new QPlainTextEdit {this};
    raw_->setReadOnly (true);
    raw_->setUndoRedoEnabled (false);
    raw_->setFont (mono);
    tabs_->addTab (raw_, tr ("Received text"));
    request_ = new QPlainTextEdit {this};
    request_->setReadOnly (true);
    request_->setFont (mono);
    tabs_->addTab (request_, tr ("Request"));
    v->addWidget (tabs_, 1);

    auto * note = new QLabel {tr ("adsb.fi and OpenSky use HTTPS: the data travel encrypted, but the program reads them in clear "
                                  "(plain JSON). VHF e Superiori uses HTTP: nothing is encrypted. The only unreadable item is the OpenSky "
                                  "access token; tokens, passwords and secrets are always hidden here."), this};
    note->setObjectName ("nbmMuted");
    note->setWordWrap (true);
    v->addWidget (note);
    // IC8TEM-Claude (24/12, IC8TEM: «Sì, metti adsb.fi»): le condizioni di adsb.fi chiedono di citarlo col collegamento
    auto * credit = new QLabel {nbm::themeLinks (QStringLiteral ("<a href=\"https://adsb.fi/\">adsb.fi</a>")), this};
    credit->setObjectName (QStringLiteral ("nbmAdsbFiCredit"));
    credit->setTextFormat (Qt::RichText);
    credit->setOpenExternalLinks (true);
    v->addWidget (credit);

    auto * bottom = new QHBoxLayout;
    onlyUsed_ = new QCheckBox {tr ("Only used"), this};
    onlyUsed_->setChecked (settings_ && settings_->value ("NBM/AsData/OnlyUsed", false).toBool ());
    pause_ = new QCheckBox {tr ("Stop"), this};
    pause_->setToolTip (tr ("Keep what is shown; new exchanges are not added"));
    auto * copy = new QPushButton {tr ("Copy"), this};
    auto * clear = new QPushButton {tr ("Clear"), this};
    auto * feed = new QPushButton {tr ("VHF e Superiori (.feed)…"), this};
    auto * close = new QPushButton {tr ("Close"), this};
    bottom->addWidget (onlyUsed_);
    bottom->addWidget (pause_);
    bottom->addStretch (1);
    bottom->addWidget (feed);
    bottom->addWidget (copy);
    bottom->addWidget (clear);
    bottom->addWidget (close);
    v->addLayout (bottom);

    connect (onlyUsed_, &QCheckBox::toggled, this, [this] (bool on) {
        if (settings_) settings_->setValue ("NBM/AsData/OnlyUsed", on);
        showTable ();
      });
    connect (copy, &QPushButton::clicked, this, [this] {
        QString text;
        if (tabs_->currentIndex () == 0)
          {
            flushTable (true);   // voce 447 A5 (revisione): la tabella aggiornata anche se il suo turno e' ancora in coda
            QStringList head;
            for (int c = 0; c < table_->columnCount (); ++c) head << table_->horizontalHeaderItem (c)->text ();
            text = head.join ('\t') + '\n';
            for (int r = 0; r < table_->rowCount (); ++r)
              {
                QStringList cells;
                for (int c = 0; c < table_->columnCount (); ++c) cells << (table_->item (r, c) ? table_->item (r, c)->text () : QString {});
                text += cells.join ('\t') + '\n';
              }
          }
        else
          {
            if (tabs_->currentIndex () == 1) fillRaw (true);   // voce 447 A4
            text = (tabs_->currentIndex () == 1 ? raw_ : request_)->toPlainText ();
          }
        QApplication::clipboard ()->setText (text);   // solo quello che si vede: i segreti sono gia' nascosti
      });
    connect (clear, &QPushButton::clicked, this, [this] {
        list_->setRowCount (0);
        table_->setRowCount (0);
        raw_->clear ();
        rawBody_.clear ();
        rawDirty_ = false;
        request_->clear ();
        last_ = {};
        windows_.clear ();
        tableDirty_ = false;
        summary_->clear ();
      });
    connect (feed, &QPushButton::clicked, this, [this] {importVrsFeed (this, settings_);});
    connect (tabs_, &QTabWidget::currentChanged, this, [this] {fillRaw (false);});   // voce 447 A4
    connect (close, &QPushButton::clicked, this, &QWidget::close);

    auto * tick = new QTimer {this};
    tick->setInterval (5000);
    connect (tick, &QTimer::timeout, this, [this] {if (provider_) status_->setText (provider_ ());});
    tick->start ();
    status_->setText (tr ("Waiting for the next exchange (every 30 s while Aircraft scatter is on)."));

    auto const g = settings_ ? settings_->value ("NBM/AsData/Geometry").toByteArray () : QByteArray {};
    if (g.isEmpty () || !restoreGeometry (g)) resize (900, 620);
  }

  AirDataWindow * AirDataWindow::find (QObject * parent)
  {
    return parent ? parent->findChild<AirDataWindow *> (QStringLiteral ("nbmAirDataWindow"), Qt::FindDirectChildrenOnly) : nullptr;
  }

  void AirDataWindow::setStatusProvider (std::function<QString ()> provider)
  {
    provider_ = std::move (provider);
    if (provider_) status_->setText (provider_ ());
  }

  void AirDataWindow::add (AirExchange const& x)
  {
    if (pause_->isChecked ()) return;
    list_->insertRow (0);
    QStringList const cells {x.utc.toString ("hh:mm:ss"), airdata::serviceName (x.service), x.request,
                             x.http ? QString::number (x.http) : QStringLiteral ("–"), QStringLiteral ("%1 ms").arg (x.ms),
                             QString::number (x.bytes), x.limit.isEmpty () ? QStringLiteral ("–") : x.limit, x.error};
    for (int c = 0; c < cells.size (); ++c)
      {
        auto * it = new QTableWidgetItem {cells.at (c)};
        if (c == 2 || c == 7) it->setToolTip (cells.at (c));   // richiesta ed errore interi al passaggio del mouse
        list_->setItem (0, c, it);
      }
    while (list_->rowCount () > kMaxExchanges) list_->removeRow (list_->rowCount () - 1);

    QString req = x.request + '\n';
    for (auto const& h : x.headers) req += h + '\n';
    if (!x.sentBody.isEmpty ()) req += '\n' + x.sentBody + '\n';
    request_->setPlainText (req);
    // IC8TEM-Claude (16/12, voce 447 A4, IC8TEM: «Sì, tutte e sei»): il testo ricevuto (JSON riletto e riscritto, fino a
    // 256 KB) si prepara solo quando la scheda «Testo ricevuto» si vede; prima a ogni scambio (30 s) anche nascosta
    rawBody_ = x.body;
    rawDirty_ = true;
    fillRaw (false);
    if (x.service == airdata::Service::OpenSkyToken) return;   // il token non porta aerei: la tabella resta quella di prima
    bool const geoAlt = !settings_ || settings_->value ("NBM/AS/VrsGeoAlt", true).toBool ();
    last_ = airdata::controlTable (x.service, x.body, x.utc, geoAlt);
    if (!last_.error.isEmpty () && !x.error.isEmpty ()) last_.error = x.error;
    windows_.clear ();
    scheduleTable ();
  }

  // voce 447 A4: testo ricevuto nella sua scheda (force: per Copia e per le prove, anche se non si vede)
  void AirDataWindow::fillRaw (bool force)
  {
    if (!rawDirty_) return;
    if (!force && (tabs_->currentWidget () != raw_ || !isVisible () || isMinimized ())) return;
    rawDirty_ = false;
    bool cut = false;
    auto text = airdata::displayText (rawBody_, 256 * 1024, &cut);
    if (text.isEmpty ()) text = tr ("(empty answer)");
    if (cut) text += '\n' + tr ("… cut at 256 KB");
    raw_->setPlainText (text);
  }

  // IC8TEM-Claude (16/12, voce 447 A5, IC8TEM: «Sì, tutte e sei»): add () e setWindows () arrivano uno dopo l'altro a ogni
  // scambio e ognuno rifaceva la tabella (fino a 500 aerei, 9 celle l'uno): ora una volta sola, dopo tutti e due, e
  // niente mentre la finestra e' ridotta a icona (si rifa' quando torna)
  void AirDataWindow::scheduleTable ()
  {
    tableDirty_ = true;
    if (tableQueued_) return;
    tableQueued_ = true;
    QTimer::singleShot (0, this, [this] {tableQueued_ = false; flushTable (false);});
  }

  void AirDataWindow::flushTable (bool force)
  {
    if (!tableDirty_) return;
    if (!force && (!isVisible () || isMinimized ())) return;
    tableDirty_ = false;
    showTable ();
  }

  void AirDataWindow::changeEvent (QEvent * event)
  {
    QWidget::changeEvent (event);
    if (event->type () == QEvent::WindowStateChange && !isMinimized ()) {flushTable (false); fillRaw (false);}
  }

  void AirDataWindow::showEvent (QShowEvent * event)
  {
    QWidget::showEvent (event);
    flushTable (false);
    fillRaw (false);
  }

  void AirDataWindow::setWindows (QHash<QString, QDateTime> const& byHex)
  {
    if (pause_->isChecked ()) return;
    windows_.clear ();
    for (auto it = byHex.constBegin (); it != byHex.constEnd (); ++it) windows_.insert (it.key ().toLower (), it.value ());
    scheduleTable ();   // voce 447 A5
  }

  QString AirDataWindow::reasonText (airdata::Row const& r) const
  {
    using airdata::Reason;
    switch (r.reason)
      {
      case Reason::Used:
        {
          auto const it = windows_.constFind (r.hex.toLower ());
          return it == windows_.constEnd () ? tr ("used") : tr ("used: window at %1").arg (it.value ().toUTC ().toString ("hh:mm:ss"));
        }
      case Reason::NoPosition: return tr ("discarded: no position");
      case Reason::OnGround: return tr ("discarded: on the ground");
      case Reason::NoAltitude: return tr ("discarded: no altitude");
      case Reason::LowAltitude: return tr ("discarded: below 5000 ft");
      case Reason::Slow: return tr ("discarded: below 60 kt");
      }
    return {};
  }

  void AirDataWindow::showTable ()
  {
    tableDirty_ = false;
    table_->setUpdatesEnabled (false);
    table_->setRowCount (0);
    bool const only = onlyUsed_->isChecked ();
    // voce 447 A5: tutte le righe in un colpo (setRowCount) e non insertRow una per una
    int n = 0;
    for (auto const& r : last_.rows) if (!only || r.reason == airdata::Reason::Used) ++n;
    table_->setRowCount (n);
    int row = 0;
    for (auto const& r : last_.rows)
      {
        if (only && r.reason != airdata::Reason::Used) continue;
        auto pos = r.hasPos ? QString {"%1%2 %3%4"}.arg (qAbs (r.lat), 0, 'f', 3).arg (r.lat >= 0 ? 'N' : 'S')
                                .arg (qAbs (r.lon), 0, 'f', 3).arg (r.lon >= 0 ? 'E' : 'W')
                            : QStringLiteral ("–");
        QStringList const cells {r.hex.toUpper (), r.flight, r.type, pos,
                                 r.hasAlt ? QString::number (qRound (r.altFt)) : QStringLiteral ("–"),
                                 QString::number (qRound (r.gsKt)), QStringLiteral ("%1°").arg (qRound (r.trackDeg)),
                                 r.ageS < 0 ? QStringLiteral ("–") : QStringLiteral ("%1 s").arg (r.ageS), reasonText (r)};
        for (int c = 0; c < cells.size (); ++c)
          {
            auto * it = new QTableWidgetItem {cells.at (c)};
            if (c == 8) it->setToolTip (cells.at (c));
            table_->setItem (row, c, it);
          }
        ++row;
      }
    table_->setUpdatesEnabled (true);
    if (!last_.error.isEmpty ())
      summary_->setText (last_.error == QLatin1String {"empty"} ? tr ("No aircraft: empty answer")
                                                               : tr ("No aircraft: the answer cannot be read (%1)").arg (last_.error));
    else
      summary_->setText (tr ("%1 aircraft in the answer, %2 used for the windows%3").arg (last_.total).arg (last_.used)
                         .arg (last_.rows.size () < last_.total ? tr (" (first %1 shown)").arg (last_.rows.size ()) : QString {}));
  }

  int AirDataWindow::exchanges () const {return list_->rowCount ();}

  QString AirDataWindow::cell (int row, int column) const
  {
    const_cast<AirDataWindow *> (this)->flushTable (true);   // voce 447 A5: la tabella rimandata, per le prove
    auto * it = table_->item (row, column);
    return it ? it->text () : QString {};
  }

  QString AirDataWindow::rawText () const
  {
    const_cast<AirDataWindow *> (this)->fillRaw (true);   // voce 447 A4
    return raw_->toPlainText ();
  }
  QString AirDataWindow::requestText () const {return request_->toPlainText ();}

  void AirDataWindow::closeEvent (QCloseEvent * event)
  {
    if (settings_) settings_->setValue ("NBM/AsData/Geometry", saveGeometry ());
    QWidget::closeEvent (event);
  }

  bool AirDataWindow::importVrsFeed (QWidget * parent, QSettings * settings)
  {
    if (!settings) return false;
    auto const current = airdata::vrsAccess (settings);
    QDialog dlg {parent};
    dlg.setWindowTitle (tr ("VHF e Superiori: aircraft source"));
    auto * v = new QVBoxLayout {&dlg};
    auto * title = new QLabel {QString {"✈ "} + tr ("VHF e Superiori: aircraft source (.feed file of AirScout)"), &dlg};
    title->setObjectName ("nbmCardTitle");
    v->addWidget (title);
    auto * state = new QLabel {current.url.isEmpty () ? tr ("Not imported.")
                                                      : tr ("Imported: server %1, user %2, password %3.")
                                                          .arg (QUrl {current.url}.host (), current.user.isEmpty () ? tr ("missing") : current.user,
                                                                current.password.isEmpty () ? tr ("missing") : hidden ()), &dlg};
    state->setWordWrap (true);
    state->setTextFormat (Qt::PlainText);   // l'utente viene dal file: mai HTML
    v->addWidget (state);
    auto * info = new QLabel {tr ("Used only as a reserve: when adsb.fi has not answered for 2 minutes, then OpenSky. "
                                  "The password is kept only in the system keychain, never in the settings or in the log.<br>"
                                  "<b>Warning:</b> this server uses HTTP without encryption, so the password travels readable on the "
                                  "network. Do not use a password that you use elsewhere."), &dlg};
    info->setWordWrap (true);
    info->setTextFormat (Qt::RichText);
    v->addWidget (info);
    auto * row = new QHBoxLayout;
    auto * pick = new QPushButton {tr ("Import .feed file…"), &dlg};
    auto * remove = new QPushButton {tr ("Remove"), &dlg};
    remove->setEnabled (!current.url.isEmpty ());
    auto * close = new QPushButton {tr ("Close"), &dlg};
    row->addWidget (pick);
    row->addWidget (remove);
    row->addStretch (1);
    row->addWidget (close);
    v->addLayout (row);
    bool imported = false;
    connect (close, &QPushButton::clicked, &dlg, &QDialog::reject);
    connect (remove, &QPushButton::clicked, &dlg, [&] {
        settings->remove ("NBM/AS/VrsUrl");
        settings->remove ("NBM/AS/VrsGeoAlt");
        keychain::remove (kVrsService, QStringLiteral ("username"));
        keychain::remove (kVrsService, QStringLiteral ("password"));
        qApp->setProperty ("nbmVrsUser", QVariant {});
        qApp->setProperty ("nbmVrsPassword", QVariant {});
        LOG_INFO ("Aircraft scatter: fonte VHF e Superiori tolta");
        dlg.accept ();
      });
    connect (pick, &QPushButton::clicked, &dlg, [&] {
        auto const dir = QStandardPaths::writableLocation (QStandardPaths::DownloadLocation);
        auto const path = QFileDialog::getOpenFileName (&dlg, tr ("VHF e Superiori feed file"), dir,
                                                        tr ("AirScout feed (*.feed);;All files (*)"));
        if (path.isEmpty ()) return;
        QFile f {path};
        if (!f.open (QIODevice::ReadOnly) || f.size () > 65536)
          {
            QMessageBox::warning (&dlg, dlg.windowTitle (), tr ("The file cannot be read."));
            return;
          }
        auto const feed = airdata::parseVrsFeed (f.readAll ());
        if (!feed.ok () || feed.user.isEmpty ())
          {
            QMessageBox::warning (&dlg, dlg.windowTitle (), tr ("This is not a valid .feed file of Virtual Radar Server (%1).")
                                  .arg (feed.ok () ? tr ("user missing") : feed.error));
            return;
          }
        QUrl clean {feed.url};
        clean.setUserInfo ({});   // revisione: mai credenziali dentro l'indirizzo salvato nelle impostazioni
        settings->setValue ("NBM/AS/VrsUrl", clean.userInfo ().isEmpty () && QUrl {feed.url}.userInfo ().isEmpty () ? feed.url : clean.toString ());
        settings->setValue ("NBM/AS/VrsGeoAlt", feed.geoAlt);
        bool const kept = keychain::store (kVrsService, QStringLiteral ("username"), feed.user)
          && keychain::store (kVrsService, QStringLiteral ("password"), feed.password);
        qApp->setProperty ("nbmVrsUser", kept ? QVariant {} : QVariant {feed.user});
        qApp->setProperty ("nbmVrsPassword", kept ? QVariant {} : QVariant {feed.password});
        LOG_INFO ("Aircraft scatter: fonte VHF e Superiori importata (server " << QUrl {feed.url}.host () << ", credenziali "
                  << (kept ? "nel portachiavi" : "solo per questa sessione") << ")");
        QMessageBox::information (&dlg, dlg.windowTitle (),
                                  kept ? tr ("Imported. The .feed file is not needed any more by NBMODES; keep it private.")
                                       : tr ("Imported for this session only: there is no system keychain."));
        imported = true;
        dlg.accept ();
      });
    dlg.exec ();
    return imported;
  }
}
