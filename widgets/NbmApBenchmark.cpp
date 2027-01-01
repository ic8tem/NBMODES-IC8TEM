// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (5/12, filtro a priori): finestra «Benchmark a priori» e servizio del filtro (vedi NbmApBenchmark.hpp)
#include "NbmApBenchmark.hpp"
#include "NbmPskConfirm.hpp"

#include <QCheckBox>
#include <QColor>
#include <QDateTime>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

#include "Logger.hpp"
#include "qt_helpers.hpp"

namespace
{
  QString hms (qint64 ms)
  {
    if (ms <= 0) return QStringLiteral ("--:--:--");
    return QDateTime::fromMSecsSinceEpoch (ms, Qt::UTC).toString (QStringLiteral ("hh:mm:ss"));
  }

  QString pct (int n, int total)
  {
    return total > 0 ? QStringLiteral ("%1 (%2%)").arg (n).arg (100.0 * n / total, 0, 'f', 0) : QString::number (n);
  }

  QTableWidgetItem * cell (QString const& text, bool right = false)
  {
    auto * it = new QTableWidgetItem {text};
    it->setFlags (Qt::ItemIsSelectable | Qt::ItemIsEnabled);
    if (right) it->setTextAlignment (Qt::AlignRight | Qt::AlignVCenter);
    return it;
  }
}

namespace nbm
{
  // ---------------------------------------------------------------- finestra

  ApBenchmark::ApBenchmark (QWidget * parent)
    : QDialog {parent}
    , enabled_ {new QCheckBox {tr ("Hold weak unconfirmed AP decodes"), this}}
    , onlyOpen_ {new QCheckBox {tr ("Only waiting and doubtful"), this}}
    , totals_ {new QLabel {this}}
    , psk_ {new QLabel {this}}
    , trusted_ {new QLabel {this}}
    , perTag_ {new QTableWidget {this}}
    , list_ {new QTableWidget {this}}
    , show_ {new QPushButton {tr ("Show selected in Band Activity"), this}}
    , trust_ {new QPushButton {tr ("Always trust the sender (this session)"), this}}
    , timer_ {new QTimer {this}}
  {
    setWindowTitle (tr ("A-priori benchmark"));
    // IC8TEM-Claude (5/12, filtro a priori): QDialog (non modale, show) per avere lo sfondo del tema come le altre finestre
    setWindowFlags ((windowFlags () | Qt::WindowMinMaxButtonsHint) & ~Qt::WindowContextHelpButtonHint);
    setModal (false);
    setObjectName (QStringLiteral ("nbmApBenchmark"));
    auto * v = new QVBoxLayout {this};
    enabled_->setToolTip (tr ("When on, an a-priori decode (a1…a9, q1…q3) is only written to ALL.TXT until its sender is "
                              "active on PSKReporter or the same message is decoded again; it is then shown with a mark "
                              "([PSK], [BIS]). Messages from the station you are in QSO with, addressed to you, are always shown at once.")
                          + QLatin1Char (' ') + tr ("With Bypass on, a held decode is shown at once with the mark [BYP].")   // voce 646
                          + QLatin1Char (' ')   // voce 938
                          + tr ("Without a recent PSKReporter list, a held decode addressed to you is shown at once in grey with the mark [?]: no automatic reply and no alert."));
    v->addWidget (enabled_);
    {
      // IC8TEM-Claude (5/12, soglia a priori): si trattengono solo le a priori piu' deboli della soglia (predefinita -22 dB)
      auto * row = new QHBoxLayout;
      auto * lab = new QLabel {tr ("Hold only AP decodes weaker than"), this};
      holdBelow_ = new QSpinBox {this};
      holdBelow_->setRange (kApHoldMinDb, kApHoldMaxDb);
      holdBelow_->setSuffix (QStringLiteral (" dB"));
      holdBelow_->setValue (-22);
      holdBelow_->setToolTip (tr ("A-priori decodes at this level or stronger are shown at once; weaker ones wait for "
                                  "PSKReporter or the repeat. 30 dB = hold them all."));
      row->addWidget (lab);
      row->addWidget (holdBelow_);
      row->addStretch (1);
      v->addLayout (row);
      connect (holdBelow_, QOverload<int>::of (&QSpinBox::valueChanged), this, &ApBenchmark::thresholdChanged);
    }
    // IC8TEM-Claude (6/12, IC8TEM: «il blocco delle decodifiche apriori e' disattivato di default dai 50mhz a salire»)
    vhf_ = new QCheckBox {tr ("Also from 50 MHz up (6 m, 4 m, 2 m and above)"), this};
    vhf_->setToolTip (tr ("Off by default: from 50 MHz up a-priori decodes are shown at once, as without the filter."));
    v->addWidget (vhf_);
    connect (vhf_, &QCheckBox::toggled, this, &ApBenchmark::vhfToggled);

    auto * statsBox = new QGroupBox {tr ("Statistics since start"), this};
    auto * sv = new QVBoxLayout {statsBox};
    totals_->setTextFormat (Qt::RichText);
    sv->addWidget (totals_);
    perTag_->setColumnCount (9);
    perTag_->setHorizontalHeaderLabels ({tr ("Mode / AP"), tr ("Total"), tr ("PSK at once"), tr ("PSK later"), tr ("Repeated"),
                                         tr ("QSO"), tr ("Waiting"), tr ("Doubtful"), tr ("By hand")});
    perTag_->verticalHeader ()->hide ();
    perTag_->setEditTriggers (QAbstractItemView::NoEditTriggers);
    perTag_->setSelectionMode (QAbstractItemView::NoSelection);
    perTag_->horizontalHeader ()->setSectionResizeMode (QHeaderView::ResizeToContents);
    // IC8TEM-Claude (5/12, filtro a priori, revisione): senza, nei temi scuri restava un blocco bianco a destra dell'intestazione
    perTag_->horizontalHeader ()->setStretchLastSection (true);
    perTag_->setMaximumHeight (115);
    sv->addWidget (perTag_);
    psk_->setWordWrap (true);
    sv->addWidget (psk_);
    v->addWidget (statsBox);

    auto * listBox = new QGroupBox {tr ("Held and doubtful decodes"), this};
    auto * lv = new QVBoxLayout {listBox};
    list_->setColumnCount (8);
    list_->setHorizontalHeaderLabels ({tr ("UTC"), tr ("Freq"), tr ("Mode"), tr ("AP"), tr ("Message"), tr ("Sender"),
                                       tr ("State"), tr ("Reason")});
    list_->verticalHeader ()->hide ();
    list_->setEditTriggers (QAbstractItemView::NoEditTriggers);
    list_->setSelectionBehavior (QAbstractItemView::SelectRows);
    list_->setSelectionMode (QAbstractItemView::ExtendedSelection);
    list_->horizontalHeader ()->setStretchLastSection (true);
    lv->addWidget (list_, 1);
    auto * buttons = new QHBoxLayout;
    onlyOpen_->setChecked (true);
    buttons->addWidget (onlyOpen_);
    buttons->addStretch ();
    show_->setToolTip (tr ("The selected lines are printed in Band Activity with the mark [MAN]; they are not passed to auto-sequence, Auto CQ or Multi Answer"));
    trust_->setToolTip (tr ("The selected lines are shown and the a-priori decodes of their senders are shown at once until the program is closed"));
    buttons->addWidget (show_);
    buttons->addWidget (trust_);
    auto * clear = new QPushButton {tr ("Clear statistics"), this};
    buttons->addWidget (clear);
    lv->addLayout (buttons);
    trusted_->setWordWrap (true);
    lv->addWidget (trusted_);
    v->addWidget (listBox, 1);

    connect (enabled_, &QCheckBox::toggled, this, &ApBenchmark::filterToggled);
    connect (onlyOpen_, &QCheckBox::toggled, this, [this] {listRev_ = ~quint64 (0); Q_EMIT refreshRequested ();});
    connect (show_, &QPushButton::clicked, this, [this] {
        auto const ids = selectedIds ();
        if (!ids.isEmpty ()) Q_EMIT showRequested (ids);
      });
    connect (trust_, &QPushButton::clicked, this, [this] {
        auto const ids = selectedIds ();
        if (!ids.isEmpty ()) Q_EMIT trustRequested (ids);
      });
    connect (clear, &QPushButton::clicked, this, &ApBenchmark::clearRequested);
    // aggiornamento ogni 2 s solo mentre la finestra e' aperta (nessun lavoro a finestra chiusa)
    timer_->setInterval (2000);
    connect (timer_, &QTimer::timeout, this, [this] {if (isVisible ()) Q_EMIT refreshRequested (); else timer_->stop ();});
    timer_->start ();
    resize (920, 660);
  }

  QList<quint64> ApBenchmark::selectedIds () const
  {
    QList<quint64> out;
    for (auto const& idx : list_->selectionModel ()->selectedRows ())
      if (auto * it = list_->item (idx.row (), 0)) out << it->data (Qt::UserRole).toULongLong ();
    return out;
  }

  void ApBenchmark::setVhf (bool on)
  {
    QSignalBlocker b {vhf_};
    vhf_->setChecked (on);
  }

  void ApBenchmark::setThreshold (int db)
  {
    // voce 646: a finestra aperta passa di qui ogni 2 s, anche mentre si scrive il numero
    if (qBound (kApHoldMinDb, db, kApHoldMaxDb) == holdBelow_->value ()) return;
    QSignalBlocker b {holdBelow_};
    holdBelow_->setValue (db);
  }

  void ApBenchmark::refresh (ApFilterCore const& core, ApPskStatus const& psk, bool filterOn, qint64 nowMs)
  {
    if (!timer_->isActive ()) timer_->start ();
    {
      QSignalBlocker b {enabled_};
      enabled_->setChecked (filterOn);
    }
    auto const t = core.totals ();
    int const pskAll = t.shownActive + t.confirmedPsk;
    auto row = [] (QString const& a, QString const& b, QString const& c, QString const& d) {
        return QStringLiteral ("<tr><td>%1</td><td width='10'></td><td align='right'>%2</td><td width='28'></td><td>%3</td><td width='10'></td><td align='right'>%4</td></tr>")
          .arg (a.toHtmlEscaped (), b, c.toHtmlEscaped (), d);
      };
    QString html = QStringLiteral ("<table cellspacing='2' cellpadding='1'>");
    html += row (tr ("A-priori decodes"), QStringLiteral ("<b>%1</b>").arg (t.total),
                 tr ("Confirmed by PSKReporter (at once + later)"),
                 pct (pskAll, t.total) + QStringLiteral (" = %1 + %2").arg (t.shownActive).arg (t.confirmedPsk));
    html += row (tr ("Confirmed by repetition"), pct (t.confirmedRepeat, t.total),
                 tr ("QSO in progress (not held)"), pct (t.qsoExempt, t.total));
    html += row (tr ("Still waiting"), QString::number (t.waiting),
                 tr ("Doubtful (never confirmed)"), QStringLiteral ("<b>%1</b>").arg (pct (t.doubtful, t.total)));
    html += row (tr ("Shown by hand"), QString::number (t.releasedByHand),
                 tr ("Trusted calls"), pct (t.trusted, t.total));
    html += row (tr ("Shown at once (filter off or above the level)"), QString::number (t.filterOff), QString {}, QString {});
    html += QStringLiteral ("</table>");
    totals_->setText (html);

    auto const tags = core.perTag ();
    perTag_->setRowCount (tags.size ());
    int r = 0;
    for (auto it = tags.constBegin (); it != tags.constEnd (); ++it, ++r)
      {
        auto const& c = it.value ();
        QStringList const cols {it.key (), QString::number (c.total), QString::number (c.shownActive), QString::number (c.confirmedPsk),
                                QString::number (c.confirmedRepeat), QString::number (c.qsoExempt), QString::number (c.waiting),
                                QString::number (c.doubtful), QString::number (c.releasedByHand)};
        for (int k = 0; k < cols.size (); ++k) perTag_->setItem (r, k, cell (cols[k], k > 0));
      }

    QString p;
    if (!psk.lastQueryMs)
      p = tr ("PSKReporter: not queried yet (a query starts only when an a-priori decode is waiting).");
    else
      {
        // IC8TEM-Claude (5/12, filtro a priori, revisione): "prossima richiesta" in due frasi intere (prima in italiano
        // usciva «dalle adesso UTC»); elenco parziale (server che tronca) detto chiaramente
        QString note;
        if (psk.truncated) note = tr (" (answer cut at 4 MB)");
        else if (psk.partial) note = tr (" (partial list: a missing call is not taken as inactive)");
        p = tr ("PSKReporter: last query %1 UTC (%2), %3 calls from %4 reports covering %5 s%6 · queries %7, errors %8%9")
          .arg (hms (psk.lastQueryMs), psk.band.isEmpty () ? QStringLiteral ("-") : psk.band)
          .arg (psk.setSize).arg (psk.reports).arg (psk.coverageS)
          .arg (note)
          .arg (psk.queries).arg (psk.errors)
          .arg (psk.lastError.isEmpty () ? QString {} : QStringLiteral (" (") + psk.lastError + ')');
        p += psk.nextAllowedMs > nowMs ? tr (" · next query allowed from %1 UTC").arg (hms (psk.nextAllowedMs))
          : tr (" · next query allowed now");
      }
    if (psk.busy) p += tr (" · query in progress");
    psk_->setText (p);

    auto const calls = core.trustedCalls ();
    trusted_->setText (calls.isEmpty () ? QString {} : tr ("Trusted for this session: %1").arg (calls.join (QStringLiteral (", "))));

    // la tabella si ricostruisce solo se qualcosa e' cambiato (la selezione non si perde ogni 2 s)
    if (core.revision () == listRev_ && onlyOpen_->isChecked () == listOnlyOpen_) return;
    listRev_ = core.revision ();
    listOnlyOpen_ = onlyOpen_->isChecked ();
    auto const keep = selectedIds ();
    QList<ApEntry> rows;
    for (auto const& e : core.listed ())
      if (!listOnlyOpen_ || e.outcome == ApOutcome::Waiting || e.outcome == ApOutcome::Doubtful) rows << e;
    list_->setUpdatesEnabled (false);
    list_->clearContents ();
    list_->setRowCount (rows.size ());
    for (int i = 0; i < rows.size (); ++i)
      {
        auto const& e = rows[i];
        auto * first = cell (e.d.utc);
        first->setData (Qt::UserRole, e.id);
        list_->setItem (i, 0, first);
        list_->setItem (i, 1, cell (QString::number (e.d.freq), true));
        list_->setItem (i, 2, cell (e.d.mode));
        list_->setItem (i, 3, cell (e.d.tag));
        list_->setItem (i, 4, cell (e.d.message));
        list_->setItem (i, 5, cell (e.parties.sender));
        auto * state = cell (apOutcomeName (e.outcome));
        if (e.outcome == ApOutcome::Doubtful) state->setForeground (QColor {0xc0, 0x30, 0x30});
        else if (e.outcome == ApOutcome::Waiting) state->setForeground (QColor {0xc0, 0x80, 0x00});
        list_->setItem (i, 6, state);
        list_->setItem (i, 7, cell (e.reason));
        if (keep.contains (e.id)) list_->selectRow (i);
      }
    list_->resizeColumnsToContents ();
    list_->horizontalHeader ()->setStretchLastSection (true);
    list_->setUpdatesEnabled (true);
  }

  // ---------------------------------------------------------------- servizio

  ApFilterService::ApFilterService (QNetworkAccessManager * nam, QSettings * settings, QWidget * windowParent, QObject * parent)
    : QObject {parent}
    , query_ {new ApPskQuery {nam, this}}
    , settings_ {settings}
    , windowParent_ {windowParent}
    , tick_ {new QTimer {this}}
    , refresh_ {new QTimer {this}}
  {
    enabled_ = !settings_ || settings_->value (QStringLiteral ("NBM/ApFilter/Enabled"), true).toBool ();
    holdBelow_ = settings_ ? settings_->value (QStringLiteral ("NBM/ApFilter/HoldBelowSnr"), -22).toInt () : -22;
    vhf_ = settings_ && settings_->value (QStringLiteral ("NBM/ApFilter/Vhf"), false).toBool ();
    setApFilterEnabled (enabled_);
    setApFilterVhf (vhf_);
    refresh_->setSingleShot (true);
    refresh_->setInterval (400);
    connect (refresh_, &QTimer::timeout, this, &ApFilterService::refreshWindow);
    // il controllo periodico (scadenze, nuova richiesta quando il limite lo permette) gira solo con righe in attesa
    tick_->setInterval (2000);
    connect (tick_, &QTimer::timeout, this, &ApFilterService::tick);
    connect (query_, &ApPskQuery::answered, this, [this] (QSet<QString> senders, QString band, qint64 queryMs, bool complete, int coverS) {
        auto const now = QDateTime::currentMSecsSinceEpoch ();
        // IC8TEM-Claude (9/12, voce 12): la stessa risposta conferma anche banda larga e fase tardiva
        pskConfirmCache ().noteAnswer (band, senders, queryMs, complete);
        emitReleased (core_.onPskAnswer (senders, band, queryMs, now, complete, coverS), QStringLiteral ("[PSK]"),
                      QStringLiteral ("confermata da PSKReporter"));
        tick ();
      });
    connect (query_, &ApPskQuery::failed, this, [this] (QString, qint64 queryMs) {
        core_.onPskFailed (queryMs);
        pskConfirmCache ().noteFailed (band_, queryMs);   // IC8TEM-Claude (9/12, voce 12)
        tick ();
      });
    LOG_INFO ("AP-filtro: filtro delle decodifiche a priori " << (enabled_ ? "acceso" : "spento")
              << ", dai 50 MHz in su " << (vhf_ ? "acceso" : "spento")
              << ", si trattengono solo le a priori sotto " << holdBelow_ << " dB");   // voce 522: le altre non hanno piu' la riga
  }

  // revisione 6/12: lo stato «dai 50 MHz» si decide riga per riga con la frequenza del suo periodo (e per ogni
  // canale MSHV con la sua): un cambio di banda della radio non svuota piu' le righe trattenute della banda di prima
  // (scadono come dubbie, come prima) e non spegne il filtro dei canali HF della banda larga
  void ApFilterService::setVhf (bool on)
  {
    if (on == vhf_) return;
    vhf_ = on;
    setApFilterVhf (on);
    if (settings_) settings_->setValue (QStringLiteral ("NBM/ApFilter/Vhf"), on);
    LOG_INFO ("AP-filtro: dai 50 MHz in su " << (on ? "acceso" : "spento") << " dall'operatore");
    // spento dall'operatore: come l'interruttore spento, ma solo per le trattenute dai 50 MHz in su (revisione:
    // quelle HF ancora in attesa dopo un cambio di banda restano trattenute)
    if (!on && enabled_)
      emitReleased (core_.releaseAll (ApOutcome::FilterOff, QStringLiteral ("filtro spento dai 50 MHz in su"),
                                      QDateTime::currentMSecsSinceEpoch (),
                                      [] (ApDecode const& x) {return x.dialHz >= kApFilterVhfHz;}),
                    QStringLiteral ("[OFF]"), QStringLiteral ("filtro spento dai 50 MHz in su"));
    refreshWindow ();
    Q_EMIT settingsChanged ();   // voce 646: nel pannello «Altro» la riga e' grigia dove il filtro non vale
  }

  void ApFilterService::setEnabled (bool on)
  {
    if (on == enabled_) return;
    enabled_ = on;
    setApFilterEnabled (on);
    if (settings_) settings_->setValue (QStringLiteral ("NBM/ApFilter/Enabled"), on);
    LOG_INFO ("AP-filtro: filtro " << (on ? "acceso" : "spento") << " dalla finestra Benchmark a priori");
    if (!on)
      {
        // IC8TEM-Claude (5/12, filtro a priori, revisione): spento = come senza filtro anche per le righe gia'
        // trattenute (si mostrano subito, marca [OFF]) e nessuna altra richiesta a PSKReporter
        emitReleased (core_.releaseAll (ApOutcome::FilterOff, QStringLiteral ("filtro spento mentre era trattenuta"),
                                        QDateTime::currentMSecsSinceEpoch ()),
                      QStringLiteral ("[OFF]"), QStringLiteral ("filtro spento"));
        tick_->stop ();
      }
    refreshWindow ();
    Q_EMIT settingsChanged ();
  }

  void ApFilterService::setHoldBelow (int db)
  {
    if (db == holdBelow_) return;
    holdBelow_ = db;
    if (settings_) settings_->setValue (QStringLiteral ("NBM/ApFilter/HoldBelowSnr"), db);
    LOG_INFO ("AP-filtro: si trattengono solo le a priori sotto " << db << " dB");
    refreshWindow ();
    Q_EMIT settingsChanged ();
  }

  void ApFilterService::emitReleased (QList<ApEntry> const& list, QString const& mark, QString const& why)
  {
    for (auto const& e : list)
      {
        LOG_INFO ("AP-filtro: " << why << ", mostrata ora " << mark << (e.seen ? " al posto di quella grigia" : "")
                  << ": " << e.d.line.simplified () << " · " << e.reason);
        Q_EMIT released (e, mark);
      }
    if (!list.isEmpty ()) refreshSoon ();
  }

  bool ApFilterService::check (ApDecode const& d, qint64 dialHz, bool late)
  {
    auto ctx = context ? context () : ApContext {};
    ctx.filterOn = apFilterActiveAt (dialHz);   // 6/12: dai 50 MHz in su spento di serie (NBM/ApFilter/Vhf)
    ctx.holdBelowSnr = apHoldThreshold (holdBelow_, d);
    qint64 const now = QDateTime::currentMSecsSinceEpoch ();
    dialHz_ = dialHz;
    mode_ = d.mode;
    band_ = d.band;
    ApDecode withDial {d};
    withDial.dialHz = dialHz;
    auto const r = core_.onDecode (withDial, ctx, now);
    lastDuplicate_ = false;
    emitReleased (r.released, QStringLiteral ("[BIS]"), QStringLiteral ("confermata dalla ripetizione"));
    for (auto const& e : r.closed)
      {
        LOG_INFO ("AP-filtro: confermata, gia' mostrata come decodifica normale dello stesso periodo: " << e.d.line.simplified ());
        if (e.seen) Q_EMIT closed (e.id);   // voce 646
      }
    if (!r.closed.isEmpty ()) refreshSoon ();
    if (d.tag.isEmpty ()) return false;
    QString const where = late ? QStringLiteral (" (fase tardiva)") : QString {};
    if (r.action == ApResult::Action::Show)
      {
        if (apWorthALine (r.outcome))   // voce 522
          LOG_INFO ("AP-filtro: " << d.tag << " " << apOutcomeName (r.outcome) << where << ": " << d.line.simplified ()
                    << " · " << r.reason);
        refreshSoon ();
        return false;
      }
    if (r.action != ApResult::Action::Hold) return false;
    lastDuplicate_ = r.reason == QLatin1String ("doppione dello stesso periodo");
    if (!lastDuplicate_)
      LOG_INFO ("AP-filtro: " << d.tag << " trattenuta" << (ctx.bypass ? ", a schermo per il Bypass" : r.unverified ? ", per me e senza elenco PSKReporter: a schermo con [?]" : "") << where << ": "
                << d.line.simplified () << " · " << r.reason);
    // voce 646: solo la vista, chi chiama la crede ancora trattenuta
    // voce 938 (IC8TEM: «In grigio col ?»): senza rete o senza un elenco recente chi mi chiama debole non resta nascosto
    if ((ctx.bypass || r.unverified) && core_.markSeen (r.id))
      Q_EMIT released (*core_.entry (r.id), ctx.bypass ? QStringLiteral ("[BYP]") : apUnverifiedMark ());
    maybeQuery (now);
    if (!tick_->isActive ()) tick_->start ();
    refreshSoon ();
    return true;
  }

  void ApFilterService::maybeQuery (qint64 nowMs)
  {
    if (!enabled_ || band_.isEmpty () || !core_.wantsQuery (band_)) return;
    query_->requestIfAllowed (dialHz_, mode_, band_, nowMs);
  }

  void ApFilterService::tick ()
  {
    qint64 const now = QDateTime::currentMSecsSinceEpoch ();
    for (auto const& e : core_.expire (now))
      LOG_INFO ("AP-filtro: dubbia, " << (e.seen ? "resta a schermo in grigio" : "non mostrata") << ": " << e.d.line.simplified () << " · " << e.reason);
    maybeQuery (now);
    if (!core_.waitingCount () || !enabled_) tick_->stop ();
    refreshSoon ();
  }

  void ApFilterService::refreshSoon ()
  {
    if (window_ && window_->isVisible () && !refresh_->isActive ()) refresh_->start ();
  }

  void ApFilterService::refreshWindow ()
  {
    if (!window_ || !window_->isVisible ()) return;
    window_->setVhf (vhf_);   // voce 567: cambiata dal menu AP o dal pannello «Altro»
    window_->setThreshold (holdBelow_);   // voce 646: cambiata dal pannello «Altro» a finestra gia' creata
    window_->refresh (core_, fakeStatus_ ? fake_ : query_->status (), enabled_, QDateTime::currentMSecsSinceEpoch ());
  }

  void ApFilterService::openWindow ()
  {
    if (!window_)
      {
        window_ = new ApBenchmark {windowParent_};
        connect (window_.data (), &ApBenchmark::filterToggled, this, &ApFilterService::setEnabled);
        connect (window_.data (), &ApBenchmark::thresholdChanged, this, &ApFilterService::setHoldBelow);
        connect (window_.data (), &ApBenchmark::vhfToggled, this, &ApFilterService::setVhf);
        window_->setThreshold (holdBelow_);
        window_->setVhf (vhf_);
        connect (window_.data (), &ApBenchmark::refreshRequested, this, &ApFilterService::refreshWindow);
        connect (window_.data (), &ApBenchmark::clearRequested, this, [this] {
            core_.clearStats ();
            LOG_INFO ("AP-filtro: statistiche azzerate");
            refreshWindow ();
          });
        connect (window_.data (), &ApBenchmark::showRequested, this, [this] (QList<quint64> ids) {
            emitReleased (core_.releaseByHand (ids, QDateTime::currentMSecsSinceEpoch ()), QStringLiteral ("[MAN]"),
                          QStringLiteral ("mostrata a mano dalla finestra Benchmark"));
          });
        connect (window_.data (), &ApBenchmark::trustRequested, this, [this] (QList<quint64> ids) {
            qint64 const now = QDateTime::currentMSecsSinceEpoch ();
            QStringList calls;
            for (auto const id : ids)
              if (auto const * e = core_.entry (id))
                if (e->parties.verifiable () && !calls.contains (e->parties.sender)) calls << e->parties.sender;
            // prima le righe scelte (a mano), poi le altre in attesa degli stessi mittenti (fidate)
            emitReleased (core_.releaseByHand (ids, now), QStringLiteral ("[MAN]"), QStringLiteral ("mostrata a mano dalla finestra Benchmark"));
            for (auto const& c : calls)
              {
                LOG_INFO ("AP-filtro: " << c << " fidato per questa sessione");
                emitReleased (core_.trust (c, now), QStringLiteral ("[FID]"), QStringLiteral ("nominativo fidato"));
              }
            refreshWindow ();
          });
      }
    window_->show ();
    window_->raise ();
    window_->activateWindow ();
    refreshWindow ();
  }

  bool ApFilterService::grabWindow (QString const& png)
  {
    if (!window_) return false;
    return window_->grab ().save (png);
  }

  void ApFilterService::fillTestData (qint64 nowMs)
  {
    // prova (NBM_TEST_APBENCH): decodifiche finte con l'orologio spostato all'indietro di 10 minuti
    ApContext ctx;
    ctx.myCall = QStringLiteral ("IC8TEM");
    ctx.dxCall = QStringLiteral ("JA1XYZ");
    qint64 t = nowMs - 10 * 60 * 1000;
    QString const band = QStringLiteral ("FT8 14074");
    auto dec = [&] (QString const& utc, int snr, int freq, QString const& msg, QString const& tag) {
        ApDecode d;
        d.utc = utc;
        d.mode = QStringLiteral ("FT8");
        d.tag = tag;
        d.message = msg;
        d.band = band;
        d.freq = freq;
        d.snr = snr;
        d.periodS = 15;
        d.line = QString::asprintf ("%s%4d%5.1f%5d ~  ", utc.toLatin1 ().constData (), snr, 0.2, freq)
          + msg.leftJustified (37) + ' ' + tag;
        return core_.onDecode (d, ctx, t);
      };
    dec ("120000", -12, 1200, "CQ DL1ABC JO62", {});
    dec ("120015", -21, 640, "CQ VK9ZZZ QH70", "a1");          // trattenuta, poi dubbia
    dec ("120015", -18, 2210, "IC8TEM JA1XYZ R-15", "a3");     // QSO in corso
    dec ("120030", -20, 1201, "CQ DL1ABC JO62", "a1");         // ripetizione di una normale
    dec ("120030", -23, 1530, "CQ 3Y0Z JD15", "a1");           // trattenuta, poi dubbia
    t += 2000;
    core_.onPskAnswer ({QStringLiteral ("EA8ZZ"), QStringLiteral ("K1ABC")}, band, t, t, false, 91);   // elenco troncato
    dec ("120045", -19, 880, "CQ EA8ZZ IL18", "a1");           // attivo su PSKReporter
    dec ("120045", -22, 1990, "W1AW <...> -12", "a2");         // non verificabile
    dec ("120100", -24, 300, "CQ P5ABC PM38", "a1");           // poi a mano
    dec ("120115", -16, 2400, "CQ K9XX EN52", "a1");           // ripetuta piu' avanti
    t += 30000;
    dec ("120145", -15, 2402, "CQ K9XX EN52", {});
    for (int i = 0; i < 6; ++i)
      dec (QString::asprintf ("12%02d%02d", 2 + i / 4, (i % 4) * 15), -20 + i, 400 + 300 * i, QStringLiteral ("CQ ZL%1QQ RF80").arg (i), i % 2 ? "a1" : "a2");
    t += 6 * 60 * 1000;
    core_.expire (t);
    for (auto const& e : core_.listed ())
      if (e.parties.sender == QLatin1String ("P5ABC")) core_.releaseByHand ({e.id}, t);
    dec ("120700", -21, 700, "CQ VK9ZZZ QH70", "a1");          // ancora in attesa
    fakeStatus_ = true;
    fake_.lastQueryMs = nowMs - 70 * 1000;
    fake_.lastOkMs = fake_.lastQueryMs;
    fake_.setSize = 225;
    fake_.reports = 1505;
    fake_.coverageS = 91;
    fake_.partial = ApPskQuery::isPartial (false, fake_.reports, fake_.coverageS);
    fake_.queries = 3;
    fake_.errors = 0;
    fake_.band = band;
    fake_.nextAllowedMs = fake_.lastQueryMs + ApPskQuery::kMinIntervalMs;
    LOG_INFO ("AP-filtro: prova NBM_TEST_APBENCH, dati finti caricati");
  }
}
