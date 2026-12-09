// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 12): archivio comune delle risposte PSKReporter, solo conferma (vedi NbmPskConfirm.hpp)
#include "NbmPskConfirm.hpp"

#include "NbmApFilter.hpp"

namespace nbm
{
  QString pskVerdictName (PskVerdict v)
  {
    switch (v)
      {
      case PskVerdict::Confirmed: return QStringLiteral ("attivo su PSKReporter");
      case PskVerdict::NotListed: return QStringLiteral ("non nell'elenco PSKReporter");
      case PskVerdict::Partial: return QStringLiteral ("non nell'elenco PSKReporter troncato");
      case PskVerdict::Stale: return QStringLiteral ("elenco PSKReporter vecchio");
      case PskVerdict::NoData: return QStringLiteral ("nessun elenco PSKReporter per la banda");
      case PskVerdict::NetworkDown: return QStringLiteral ("PSKReporter non raggiungibile");
      case PskVerdict::Unverifiable: return QStringLiteral ("mittente non verificabile");
      }
    return {};
  }

  void PskConfirmCache::noteAnswer (QString const& band, QSet<QString> const& senders, qint64 queryMs, bool complete)
  {
    if (band.isEmpty ()) return;
    auto& b = bands_[band];
    if (queryMs < b.ms) return;   // risposta piu' vecchia di quella gia' tenuta
    b.senders.clear ();
    for (auto const& s : senders)
      {
        auto const u = s.trimmed ().toUpper ();
        if (u.isEmpty ()) continue;
        b.senders.insert (u);
        b.senders.insert (apBaseCall (u));
      }
    b.ms = queryMs;
    b.failMs = 0;
    b.complete = complete;
  }

  void PskConfirmCache::noteFailed (QString const& band, qint64 failMs)
  {
    if (band.isEmpty ()) return;
    auto& b = bands_[band];
    if (failMs >= b.ms) b.failMs = failMs;
  }

  PskVerdict PskConfirmCache::verdict (QString const& call, QString const& band, qint64 nowMs) const
  {
    auto const c = call.trimmed ().toUpper ();
    if (c.isEmpty () || c.startsWith ('<')) return PskVerdict::Unverifiable;
    auto it = bands_.constFind (band);
    if (it == bands_.constEnd ())
      {
        // canale vicino (banda larga, passo 2,8 kHz): l'elenco del segmento dello stesso modo entro 5 kHz
        // (la richiesta copre dial..dial+5 kHz), il piu' recente
        auto const mode = band.section (QLatin1Char {32}, 0, 0);
        bool okK = false;
        qint64 const khz = band.section (QLatin1Char {32}, 1, 1).toLongLong (&okK);
        if (!okK || mode.isEmpty ()) return PskVerdict::NoData;
        for (auto j = bands_.constBegin (); j != bands_.constEnd (); ++j)
          {
            if (j.key ().section (QLatin1Char {32}, 0, 0) != mode) continue;
            bool okJ = false;
            qint64 const k = j.key ().section (QLatin1Char {32}, 1, 1).toLongLong (&okJ);
            if (!okJ || qAbs (k - khz) > 5) continue;
            if (it == bands_.constEnd () || j->ms > it->ms) it = j;
          }
        if (it == bands_.constEnd ()) return PskVerdict::NoData;
      }
    bool const fresh = it->ms > 0 && nowMs - it->ms <= kFreshMs && nowMs >= it->ms - 60 * 1000;
    if (fresh && (it->senders.contains (c) || it->senders.contains (apBaseCall (c)))) return PskVerdict::Confirmed;
    if (it->failMs > 0) return PskVerdict::NetworkDown;
    if (it->ms <= 0) return PskVerdict::NoData;
    if (!fresh) return PskVerdict::Stale;
    return it->complete ? PskVerdict::NotListed : PskVerdict::Partial;
  }

  PskConfirmCache& pskConfirmCache ()
  {
    static PskConfirmCache cache;
    return cache;
  }

  bool apWidePass (ApRepeatGate& gate, PskConfirmCache const& cache, QString const& scope, QString const& message,
                   QString const& tag, QString const& utc, int periodS, QString const& band, qint64 nowMs, QString * why)
  {
    if (gate.pass (scope, message, tag, utc, periodS, nowMs))
      {
        if (why) *why = tag.isEmpty () ? QString {} : QStringLiteral ("ripetuta da un periodo precedente");
        return true;
      }
    // le "a7" sono fantasmi di stazioni vere (ipotesi dal periodo prima): PSKReporter non le conferma
    if (tag.startsWith (QLatin1String ("a7")))
      {
        if (why) *why = QStringLiteral ("a7, mai");
        return false;
      }
    auto const p = apPartiesOf (message);
    auto const v = p.verifiable () ? cache.verdict (p.sender, band, nowMs) : PskVerdict::Unverifiable;
    if (why)
      *why = v == PskVerdict::Confirmed ? QStringLiteral ("%1 attivo su PSKReporter").arg (p.sender)
        : QStringLiteral ("non ripetuta, %1").arg (pskVerdictName (v));
    return v == PskVerdict::Confirmed;
  }
}
