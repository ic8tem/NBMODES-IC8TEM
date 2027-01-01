// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (5/12, filtro a priori): logica del filtro delle decodifiche a priori (vedi NbmApFilter.hpp)
#include "NbmApFilter.hpp"

#include <QRegularExpression>
#include <QtGlobal>

namespace
{
  // marca AP: parola minuscola dopo il messaggio (i messaggi sono sempre maiuscoli, quindi niente equivoci)
  QRegularExpression const apTagRe {R"((?:^|\s)(a[1-9][0-9*]?|q[1-9][0-9*]?#?)(?=\s|$))"};
  QRegularExpression const lowerTokenRe {R"((?:^|\s)(?:a[0-9][0-9*]?|q[0-9][0-9*]?#?(?:\s\(B\))?|d|\?)(?=\s|$))"};
  QRegularExpression const callRe {R"(^[A-Z0-9/]{3,13}$)"};
  QRegularExpression const digitRe {R"(\d)"};
  QRegularExpression const letterRe {R"([A-Z])"};
  QRegularExpression const modifierRe {R"(^(?:[A-Z]{1,4}|\d{3})$)"};

  bool looksLikeCall (QString const& w)
  {
    if (w == QLatin1String ("RR73") || w == QLatin1String ("RRR") || w == QLatin1String ("73")) return false;
    return callRe.match (w).hasMatch () && w.contains (digitRe) && w.contains (letterRe);
  }

  QString stripAngles (QString w)
  {
    w.remove ('<');
    w.remove ('>');
    return w;
  }

  // IC8TEM-Claude (5/12, filtro a priori, revisione): "a7" = ipotesi dai messaggi del periodo prima
  bool isA7 (QString const& tag)
  {
    return tag.startsWith (QLatin1String ("a7"));
  }

  int& bucket (nbm::ApCounts& c, nbm::ApOutcome o)
  {
    switch (o)
      {
      case nbm::ApOutcome::Waiting: return c.waiting;
      case nbm::ApOutcome::ShownActive: return c.shownActive;
      case nbm::ApOutcome::ConfirmedPsk: return c.confirmedPsk;
      case nbm::ApOutcome::ConfirmedRepeat: return c.confirmedRepeat;
      case nbm::ApOutcome::QsoExempt: return c.qsoExempt;
      case nbm::ApOutcome::Trusted: return c.trusted;
      case nbm::ApOutcome::FilterOff: return c.filterOff;
      case nbm::ApOutcome::Doubtful: return c.doubtful;
      case nbm::ApOutcome::ReleasedByHand: return c.releasedByHand;
      }
    return c.waiting;
  }
}

namespace nbm
{
  QString apTagOf (QString const& rawLine)
  {
    QString last;
    auto it = apTagRe.globalMatch (rawLine);
    while (it.hasNext ()) last = it.next ().captured (1);
    return last;
  }

  QString apTagKey (QString const& tag)
  {
    return tag.left (2);
  }

  QString apBaseCall (QString const& call)
  {
    auto const c = stripAngles (call.trimmed ().toUpper ());
    if (!c.contains ('/')) return c;
    // la parte piu' lunga con una cifra e' il nominativo (EA8/DL1ABC, K1ABC/P, VP2V/K1ABC/M); a pari lunghezza la seconda
    // (VP2V/WE9G, voce 702)
    QString best;
    for (auto const& p : c.split ('/', Qt::SkipEmptyParts))
      if (p.size () >= best.size () && p.contains (digitRe)) best = p;
    return best.isEmpty () ? c : best;
  }

  QString apMessageKey (QString const& message)
  {
    auto m = message;
    m.remove (lowerTokenRe);
    m = stripAngles (m).toUpper ().simplified ();
    if (m.endsWith ('?')) m = m.left (m.size () - 1).trimmed ();
    return m;
  }

  ApParties apPartiesOf (QString const& message)
  {
    ApParties p;
    auto m = message;
    m.remove (lowerTokenRe);
    m = m.toUpper ().simplified ();
    if (m.startsWith (QLatin1String ("TU; "))) m = m.mid (4);
    auto const w = m.split (' ', Qt::SkipEmptyParts);
    if (w.size () < 2) return p;
    auto takeSender = [&p] (QString const& raw) {
        if (raw.contains (QLatin1String ("..."))) {p.hashed = true; p.sender = QStringLiteral ("<...>"); return;}
        auto const s = stripAngles (raw);
        if (looksLikeCall (s)) p.sender = s;
      };
    auto addTo = [&p] (QString const& raw) {
        auto const s = stripAngles (raw);
        if (looksLikeCall (s)) p.to << s;
      };
    // DXpedition: «A RR73; B <FOX> -10»
    if (w.size () >= 4 && w[1] == QLatin1String ("RR73;"))
      {
        addTo (w[0]);
        addTo (w[2]);
        takeSender (w[3]);
        return p;
      }
    if (w[0] == QLatin1String ("CQ") || w[0] == QLatin1String ("QRZ") || w[0] == QLatin1String ("DE"))
      {
        p.cq = w[0] != QLatin1String ("DE");
        if (w.size () >= 3 && !looksLikeCall (stripAngles (w[1])) && !w[1].contains (QLatin1String ("..."))
            && modifierRe.match (w[1]).hasMatch ())
          takeSender (w[2]);             // CQ DX K1ABC, CQ POTA K1ABC, CQ 290 K1ABC
        else
          takeSender (w[1]);
        return p;
      }
    addTo (w[0]);
    takeSender (w[1]);
    return p;
  }

  // ---------------------------------------------------------------- risposta PSKReporter

  void ApPskParser::reset ()
  {
    r_.clear ();
    senders_.clear ();
    reports_ = 0;
    oldest_ = newest_ = maxFlow_ = 0;
    root_ = error_ = false;
    errorText_.clear ();
  }

  void ApPskParser::feed (QByteArray const& chunk)
  {
    if (error_ || chunk.isEmpty ()) return;
    r_.addData (chunk);
    pump ();
  }

  void ApPskParser::finish ()
  {
    pump ();
    if (!error_ && !root_)
      {
        error_ = true;
        errorText_ = QStringLiteral ("risposta senza receptionReports");
      }
  }

  void ApPskParser::pump ()
  {
    while (!r_.atEnd ())
      {
        auto const t = r_.readNext ();
        if (t == QXmlStreamReader::Invalid) break;
        if (t != QXmlStreamReader::StartElement) continue;
        if (!root_)
          {
            if (r_.name () != QLatin1String ("receptionReports"))
              {
                error_ = true;
                errorText_ = QStringLiteral ("radice inattesa: ") + r_.name ().toString ().left (40);
                return;
              }
            root_ = true;
            continue;
          }
        if (r_.name () == QLatin1String ("maxFlowStartSeconds"))
          {
            maxFlow_ = r_.attributes ().value (QLatin1String ("value")).toLongLong ();
            continue;
          }
        if (r_.name () != QLatin1String ("receptionReport")) continue;
        auto const a = r_.attributes ();
        auto const call = a.value (QLatin1String ("senderCallsign")).toString ().trimmed ().toUpper ();
        if (call.isEmpty ()) continue;
        ++reports_;
        senders_.insert (call);
        auto const base = apBaseCall (call);
        if (base != call) senders_.insert (base);
        bool okFlow = false;
        qint64 const f = a.value (QLatin1String ("flowStartSeconds")).toLongLong (&okFlow);
        if (okFlow && f > 0)
          {
            if (!oldest_ || f < oldest_) oldest_ = f;
            if (f > newest_) newest_ = f;
          }
      }
    if (r_.hasError () && r_.error () != QXmlStreamReader::PrematureEndOfDocumentError)
      {
        error_ = true;
        errorText_ = r_.errorString ().left (80);
      }
    // documento incompleto a fine dati (risposta tagliata dal nostro limite): vale quello che c'e'
  }

  // ---------------------------------------------------------------- stati

  QString apOutcomeName (ApOutcome o)
  {
    switch (o)
      {
      case ApOutcome::Waiting: return QStringLiteral ("in attesa");
      case ApOutcome::ShownActive: return QStringLiteral ("mostrata subito (attivo su PSKReporter)");
      case ApOutcome::ConfirmedPsk: return QStringLiteral ("confermata da PSKReporter");
      case ApOutcome::ConfirmedRepeat: return QStringLiteral ("confermata dalla ripetizione");
      case ApOutcome::QsoExempt: return QStringLiteral ("QSO in corso, mostrata subito");
      case ApOutcome::Trusted: return QStringLiteral ("nominativo fidato");
      case ApOutcome::FilterOff: return QStringLiteral ("filtro spento");
      case ApOutcome::Doubtful: return QStringLiteral ("dubbia");
      case ApOutcome::ReleasedByHand: return QStringLiteral ("mostrata a mano");
      }
    return {};
  }

  void ApFilterCore::count (ApEntry const& e, ApOutcome from, ApOutcome to)
  {
    auto& t = perTag_[e.d.mode + ' ' + apTagKey (e.d.tag)];
    --bucket (totals_, from);
    --bucket (t, from);
    ++bucket (totals_, to);
    ++bucket (t, to);
  }

  void ApFilterCore::decide (ApEntry& e, ApOutcome to, QString const& reason, qint64 nowMs)
  {
    if (e.outcome == ApOutcome::Waiting)
      {
        waitingIds_.remove (e.id);
        waitingByKey_.remove (e.key, e.id);
      }
    count (e, e.outcome, to);
    ++rev_;
    e.outcome = to;
    e.decidedMs = nowMs;
    if (!reason.isEmpty ()) e.reason = reason;
  }

  void ApFilterCore::remember (QString const& key, QString const& utc, int freq, qint64 nowMs)
  {
    if (key.isEmpty ()) return;
    recent_[key] = {utc, freq, nowMs};
  }

  void ApFilterCore::list (quint64 id)
  {
    order_.append (id);
    // tabella limitata: via le righe gia' decise piu' vecchie (le "in attesa" restano)
    for (int i = 0; order_.size () > kMaxListed && i < order_.size ();)
      {
        auto const old = order_[i];
        auto const it = entries_.constFind (old);
        if (it == entries_.constEnd () || it->outcome != ApOutcome::Waiting)
          {
            entries_.remove (old);
            order_.removeAt (i);
          }
        else
          ++i;
      }
  }

  bool ApFilterCore::activeFresh (QString const& band, qint64 nowMs) const
  {
    return activeMs_ > 0 && band == activeBand_ && nowMs - activeMs_ <= kFreshMs;
  }

  bool ApFilterCore::isActive (QString const& call) const
  {
    auto const c = stripAngles (call.toUpper ());
    return active_.contains (c) || active_.contains (apBaseCall (c));
  }

  bool ApFilterCore::trusted (QString const& call) const
  {
    if (call.isEmpty ()) return false;
    auto const c = stripAngles (call.toUpper ());
    return trusted_.contains (c) || trusted_.contains (apBaseCall (c));
  }

  QStringList ApFilterCore::trustedCalls () const
  {
    auto l = trusted_.values ();
    l.sort ();
    return l;
  }

  ApResult ApFilterCore::onDecode (ApDecode const& d, ApContext const& ctx, qint64 nowMs)
  {
    ApResult r;
    auto const key = apMessageKey (d.message);
    // pulizia dei messaggi recenti una volta al minuto (oltre la finestra della ripetizione non servono)
    if (nowMs - recentPruneMs_ > 60 * 1000 || recent_.size () > 4000)
      {
        recentPruneMs_ = nowMs;
        qint64 const keep = qMax (repeatWindowMs (d.periodS), qint64 (60 * 1000));
        for (auto it = recent_.begin (); it != recent_.end ();)
          if (nowMs - it->ms > keep) it = recent_.erase (it); else ++it;
      }

    // 1) ripetizione: lo stesso messaggio trattenuto in un altro periodo, entro due periodi e mezzo
    bool sameUtcDuplicate = false;
    quint64 duplicateId = 0;
    if (!key.isEmpty () && !waitingIds_.isEmpty ())
      {
        auto const ids = waitingByKey_.values (key);
        for (auto const id : ids)
          {
            auto it = entries_.find (id);
            if (it == entries_.end ()) continue;
            auto& e = it.value ();
            if (e.d.mode != d.mode || qAbs (e.d.freq - d.freq) > kRepeatHz) continue;
            // IC8TEM-Claude (5/12, filtro a priori, revisione): una "a7" e' costruita dai messaggi del periodo
            // prima (anche dalle "a7" stesse): una "a7" che ne segue un'altra non conferma niente
            if (e.d.utc != d.utc && isA7 (e.d.tag) && isA7 (d.tag)) continue;
            if (e.d.utc == d.utc)
              {
                // IC8TEM-Claude (5/12, filtro a priori): la passata finale dello stesso periodo la decodifica senza
                // a priori: e' vera e si vede gia' (riga normale), la trattenuta si chiude senza ristamparla
                if (d.tag.isEmpty ())
                  {
                    decide (e, ApOutcome::ConfirmedRepeat, QStringLiteral ("decodificata anche senza a priori nello stesso periodo"), nowMs);
                    r.closed << e;
                  }
                else
                  {
                    sameUtcDuplicate = true;
                    duplicateId = id;
                  }
                continue;
              }
            if (nowMs - e.heldMs > repeatWindowMs (e.d.periodS)) continue;
            decide (e, ApOutcome::ConfirmedRepeat,
                    QStringLiteral ("stesso messaggio ripetuto alle %1%2").arg (d.utc, d.tag.isEmpty () ? QStringLiteral (" (decodifica normale)") : QString {}),
                    nowMs);
            r.released << e;
          }
      }

    if (d.tag.isEmpty ())
      {
        remember (key, d.utc, d.freq, nowMs);
        r.action = ApResult::Action::Pass;
        return r;
      }

    // stessa decodifica AP gia' trattenuta in questo periodo (passate anticipate e finale): niente doppione
    if (sameUtcDuplicate && ctx.filterOn)
      {
        r.action = ApResult::Action::Hold;
        r.id = duplicateId;
        r.reason = QStringLiteral ("doppione dello stesso periodo");
        r.unverified = ctx.showUnverified && entries_.value (duplicateId).toMe && !activeFresh (d.band, nowMs);   // voce 938
        return r;
      }

    auto const parties = apPartiesOf (d.message);
    auto const tagKey = d.mode + ' ' + apTagKey (d.tag);
    auto shown = [&] (ApOutcome o, QString const& why) {
        ++totals_.total;
        ++bucket (totals_, o);
        auto& t = perTag_[tagKey];
        ++t.total;
        ++bucket (t, o);
        remember (key, d.utc, d.freq, nowMs);
        r.action = ApResult::Action::Show;
        r.outcome = o;
        r.reason = why;
        return r;
      };

    if (!ctx.filterOn) return shown (ApOutcome::FilterOff, QStringLiteral ("filtro spento"));
    // IC8TEM-Claude (5/12, soglia a priori): sopra la soglia la a priori si mostra subito, come col filtro spento
    if (d.snr >= ctx.holdBelowSnr)
      return shown (ApOutcome::FilterOff, QStringLiteral ("%1 dB, non piu' debole della soglia di %2 dB").arg (d.snr).arg (ctx.holdBelowSnr));

    auto const my = apBaseCall (ctx.myCall);
    auto const dx = apBaseCall (ctx.dxCall);
    bool toMe = false;
    for (auto const& t : parties.to) if (!my.isEmpty () && apBaseCall (t) == my) toMe = true;
    if (toMe && parties.verifiable ())
      {
        auto const s = apBaseCall (parties.sender);
        if (!dx.isEmpty () && s == dx)
          return shown (ApOutcome::QsoExempt, QStringLiteral ("QSO in corso con %1").arg (ctx.dxCall));
        // IC8TEM-Claude (5/12, filtro a priori, revisione): anche gli slot di Multi Answer e il suo bersaglio; voce 701: della Fox
        for (auto const& q : ctx.qsoCalls)
          if (!q.isEmpty () && apBaseCall (q) == s)
            return shown (ApOutcome::QsoExempt, QStringLiteral ("QSO in corso con %1 (Multi Answer o Fox)").arg (q));
      }
    if (parties.verifiable () && trusted (parties.sender))
      return shown (ApOutcome::Trusted, QStringLiteral ("%1 fidato per questa sessione").arg (parties.sender));
    if (!r.released.isEmpty ())
      return shown (ApOutcome::ConfirmedRepeat, QStringLiteral ("stesso messaggio trattenuto alle %1").arg (r.released.first ().d.utc));
    {
      auto const it = recent_.constFind (key);
      // anche nello stesso periodo: gia' mostrata (decodifica normale o a priori confermata), come senza filtro.
      // IC8TEM-Claude (5/12, filtro a priori, revisione): non per le "a7" di un altro periodo: la decodifica di
      // prima e' proprio l'ipotesi da cui nasce la "a7" (fantasma di una stazione che ha cambiato frequenza)
      if (it != recent_.constEnd () && qAbs (it->freq - d.freq) <= kRepeatHz && nowMs - it->ms <= repeatWindowMs (d.periodS)
          && (it->utc == d.utc || !isA7 (d.tag)))
        return shown (ApOutcome::ConfirmedRepeat, it->utc == d.utc ? QStringLiteral ("gia' mostrata in questo periodo")
                      : QStringLiteral ("gia' decodificata alle %1").arg (it->utc));
    }
    bool const fresh = activeFresh (d.band, nowMs);
    if (parties.verifiable () && fresh && isActive (parties.sender))
      return shown (ApOutcome::ShownActive, QStringLiteral ("%1 attivo su PSKReporter").arg (parties.sender));

    // 2) trattenuta
    ApEntry e;
    e.id = nextId_++;
    e.heldMs = nowMs;
    e.d = d;
    e.key = key;
    e.parties = parties;
    e.toMe = toMe;
    e.outcome = ApOutcome::Waiting;
    if (parties.hashed) e.reason = QStringLiteral ("mittente <...> non verificabile, si aspetta la ripetizione");
    else if (parties.sender.isEmpty ()) e.reason = QStringLiteral ("mittente non indicato, si aspetta la ripetizione");
    else if (fresh && activeComplete_) e.reason = QStringLiteral ("%1 non attivo su PSKReporter negli ultimi 5 minuti").arg (parties.sender);
    else if (fresh) e.reason = QStringLiteral ("%1 non nell'elenco PSKReporter, che copre solo gli ultimi %2 s (banda affollata)")
                      .arg (parties.sender).arg (activeCoverS_);
    else e.reason = QStringLiteral ("elenco PSKReporter da aggiornare");
    ++totals_.total;
    ++totals_.waiting;
    auto& t = perTag_[tagKey];
    ++t.total;
    ++t.waiting;
    entries_.insert (e.id, e);
    waitingIds_.insert (e.id);
    if (!key.isEmpty ()) waitingByKey_.insert (key, e.id);
    list (e.id);
    ++rev_;
    r.action = ApResult::Action::Hold;
    r.outcome = ApOutcome::Waiting;
    r.id = e.id;
    r.unverified = ctx.showUnverified && toMe && !fresh;   // voce 938
    r.reason = e.reason;
    return r;
  }

  bool ApFilterCore::markSeen (quint64 id)
  {
    auto const it = entries_.find (id);
    if (it == entries_.end () || it->seen) return false;
    it->seen = true;
    return true;
  }

  QList<ApEntry> ApFilterCore::onPskAnswer (QSet<QString> const& active, QString const& band, qint64 queryMs, qint64 nowMs,
                                            bool complete, int coverS)
  {
    active_ = active;
    activeBand_ = band;
    activeMs_ = queryMs;
    activeComplete_ = complete;
    activeCoverS_ = coverS;
    QList<ApEntry> out;
    auto const ids = waitingIds_.values ();
    for (auto const id : ids)
      {
        auto it = entries_.find (id);
        if (it == entries_.end ()) continue;
        auto& e = it.value ();
        if (e.d.band != band)
          {
            e.pskChecked = true;             // banda o modo cambiati: PSKReporter non puo' piu' confermarla
            continue;
          }
        if (e.parties.verifiable () && isActive (e.parties.sender))
          {
            decide (e, ApOutcome::ConfirmedPsk, QStringLiteral ("%1 attivo su PSKReporter").arg (e.parties.sender), nowMs);
            out << e;
          }
        else if (queryMs >= e.heldMs && complete)
          e.pskChecked = true;
        else if (queryMs >= e.heldMs && e.parties.verifiable ())
          {
            // IC8TEM-Claude (5/12, filtro a priori, revisione): elenco troncato: assenza non e' una prova, la riga
            // aspetta ancora (ripetizione o richiesta successiva, al massimo kMaxPskWaitMs)
            e.reason = QStringLiteral ("%1 non nell'elenco PSKReporter, che copre solo gli ultimi %2 s (banda affollata)")
              .arg (e.parties.sender).arg (coverS);
            ++rev_;
          }
      }
    return out;
  }

  QList<ApEntry> ApFilterCore::releaseAll (ApOutcome to, QString const& reason, qint64 nowMs,
                                           std::function<bool (ApDecode const&)> const& only)
  {
    QList<ApEntry> out;
    // in ordine di arrivo (la tabella order_ e' cronologica)
    for (auto const id : order_)
      {
        if (!waitingIds_.contains (id)) continue;
        auto it = entries_.find (id);
        if (it == entries_.end ()) continue;
        if (only && !only (it.value ().d)) continue;
        decide (it.value (), to, reason, nowMs);
        out << it.value ();
      }
    return out;
  }

  // ---------------------------------------------------------------- MSHV (banda larga, secondo canale)

  namespace {bool apFilterOn = true; bool apFilterVhfOn = false;}
  bool apFilterEnabled () {return apFilterOn;}
  void setApFilterEnabled (bool on) {apFilterOn = on;}
  bool apFilterVhf () {return apFilterVhfOn;}
  void setApFilterVhf (bool on) {apFilterVhfOn = on;}
  bool apFilterActiveAt (qint64 dialHz) {return apFilterOn && (dialHz < kApFilterVhfHz || apFilterVhfOn);}

  bool apPskAnswerPartial (bool tooBig, int reports, int coverS)
  {
    return tooBig || (reports >= 1000 && coverS < 240);
  }

  QString apTagFromMshv (QString const& column)
  {
    static QRegularExpression const re {R"(AP\s*(\d+))"};
    auto const m = re.match (column);
    if (!m.hasMatch ()) return {};
    int const n = m.captured (1).toInt ();
    return n > 0 ? QStringLiteral ("a%1").arg (qMin (n, 9)) : QString {};
  }

  bool ApRepeatGate::pass (QString const& scope, QString const& message, QString const& tag, QString const& utc, int periodS, qint64 nowMs)
  {
    qint64 const window = ApFilterCore::repeatWindowMs (qMax (1, periodS));
    if (nowMs - pruneMs_ > 60 * 1000 || seen_.size () > 4000)
      {
        pruneMs_ = nowMs;
        for (auto it = seen_.begin (); it != seen_.end ();)
          if (nowMs - it->ms > qMax (window, qint64 (60 * 1000))) it = seen_.erase (it); else ++it;
      }
    auto const key = scope + '|' + apMessageKey (message);
    if (tag.isEmpty ())
      {
        seen_[key] = {utc, nowMs};
        return true;
      }
    if (isA7 (tag)) return false;
    auto const it = seen_.constFind (key);
    bool const ok = it != seen_.constEnd () && it->utc != utc && nowMs - it->ms <= window;
    if (it == seen_.constEnd () || it->utc != utc) seen_[key] = {utc, nowMs};
    return ok;
  }

  void ApFilterCore::onPskFailed (qint64 queryMs)
  {
    for (auto const id : waitingIds_)
      {
        auto it = entries_.find (id);
        if (it != entries_.end () && queryMs >= it->heldMs) it->pskChecked = true;
      }
  }

  QList<ApEntry> ApFilterCore::expire (qint64 nowMs)
  {
    QList<ApEntry> out;
    auto const ids = waitingIds_.values ();
    for (auto const id : ids)
      {
        auto it = entries_.find (id);
        if (it == entries_.end ()) continue;
        auto& e = it.value ();
        qint64 const age = nowMs - e.heldMs;
        qint64 const window = repeatWindowMs (e.d.periodS);
        bool const repeatOver = age > window;
        bool const pskDone = !e.parties.verifiable () || e.pskChecked || age > qMax (kMaxPskWaitMs, window);
        if (repeatOver && pskDone)
          {
            decide (e, ApOutcome::Doubtful, e.reason + QStringLiteral ("; mai confermata"), nowMs);
            out << e;
          }
      }
    return out;
  }

  bool ApFilterCore::wantsQuery (QString const& band) const
  {
    for (auto const id : waitingIds_)
      {
        auto const it = entries_.constFind (id);
        if (it != entries_.constEnd () && it->parties.verifiable () && !it->pskChecked && it->d.band == band) return true;
      }
    return false;
  }

  QList<ApEntry> ApFilterCore::releaseByHand (QList<quint64> const& ids, qint64 nowMs)
  {
    QList<ApEntry> out;
    for (auto const id : ids)
      {
        auto it = entries_.find (id);
        if (it == entries_.end ()) continue;
        auto& e = it.value ();
        if (e.outcome != ApOutcome::Waiting && e.outcome != ApOutcome::Doubtful) continue;
        decide (e, ApOutcome::ReleasedByHand, QString {}, nowMs);
        out << e;
      }
    return out;
  }

  QList<ApEntry> ApFilterCore::trust (QString const& call, qint64 nowMs)
  {
    QList<ApEntry> out;
    auto const c = stripAngles (call.trimmed ().toUpper ());
    if (c.isEmpty () || c.contains (QLatin1String ("..."))) return out;
    trusted_.insert (c);
    trusted_.insert (apBaseCall (c));
    auto const ids = waitingIds_.values ();
    for (auto const id : ids)
      {
        auto it = entries_.find (id);
        if (it == entries_.end ()) continue;
        auto& e = it.value ();
        if (e.parties.verifiable () && trusted (e.parties.sender))
          {
            decide (e, ApOutcome::Trusted, QStringLiteral ("%1 fidato per questa sessione").arg (e.parties.sender), nowMs);
            out << e;
          }
      }
    return out;
  }

  void ApFilterCore::clearStats ()
  {
    totals_ = {};
    perTag_.clear ();
    QList<quint64> keep;
    for (auto const id : order_)
      {
        auto const it = entries_.constFind (id);
        if (it == entries_.constEnd ()) continue;
        if (it->outcome != ApOutcome::Waiting) {entries_.remove (id); continue;}
        keep << id;
        ++totals_.total;
        ++totals_.waiting;
        auto& t = perTag_[it->d.mode + ' ' + apTagKey (it->d.tag)];
        ++t.total;
        ++t.waiting;
      }
    order_ = keep;
    ++rev_;
  }

  QList<ApEntry> ApFilterCore::listed () const
  {
    QList<ApEntry> out;
    out.reserve (order_.size ());
    for (int i = order_.size () - 1; i >= 0; --i)
      {
        auto const it = entries_.constFind (order_[i]);
        if (it != entries_.constEnd ()) out << it.value ();
      }
    return out;
  }

  ApEntry const * ApFilterCore::entry (quint64 id) const
  {
    auto const it = entries_.constFind (id);
    return it == entries_.constEnd () ? nullptr : &it.value ();
  }
}
