#include "HoundAutoTracker.hpp"

#include <QRegularExpression>
#include <QStringList>
#include <cmath>
#include <iterator>

// IC8TEM-Claude (9/12, voce 7): vedi HoundAutoTracker.hpp

namespace HoundAuto
{
  QString Tracker::baseCall (QString const& call)
  {
    // come Radio::base_callsign, senza dipendere da Radio: il pezzo piu' lungo tra le barre, senza <>
    auto c = call.trimmed ().toUpper ();
    c.remove ('<').remove ('>');
    if (!c.contains ('/')) return c;
    QString best;
    for (auto const& p : c.split ('/', Qt::SkipEmptyParts))
      if (p.size () > best.size ()) best = p;
    return best;
  }

  void Tracker::reset ()
  {
    *this = Tracker {};
  }

  void Tracker::foxHeard (QString const& call, int frequency, qint64 period)
  {
    Q_UNUSED (call);
    if (m_foxFirst <= 0 || period < m_foxFirst) m_foxFirst = period;
    if (period > m_foxLast) m_foxLast = period;
    if (frequency > 0) m_foxFrequency = frequency;
  }

  void Tracker::houndWorked (QString const& call, qint64 period)
  {
    m_callers.remove (baseCall (call));
    m_qsoPeriods << period;
    while (!m_qsoPeriods.isEmpty () && period - m_qsoPeriods.first () >= rateWindow) m_qsoPeriods.removeFirst ();
    ++m_worked;
  }

  void Tracker::noteCaller (QString const& call, qint64 period)
  {
    auto const b = baseCall (call);
    if (b.isEmpty () || b == m_foxCall) return;
    auto it = m_callers.find (b);
    if (it == m_callers.end ()) m_callers.insert (b, Caller {period, period});
    else
      {
        // chi torna dopo una pausa lunga riparte dal fondo della coda
        if (period - it->last >= callerWindow) it->first = period;
        it->last = period;
      }
  }

  Action Tracker::observe (Decode const& d, Context const& ctx)
  {
    static QRegularExpression const compound {R"(^(\S+) RR73; (\S+) <([^>]+)>(?:\s+([+-]\d+))?)"};
    auto const msg = d.message.simplified ().toUpper ();
    auto const me = baseCall (ctx.myCall);
    bool qsoDone = false;

    auto const cm = compound.match (msg);
    if (cm.hasMatch ())
      {
        auto const fox = baseCall (cm.captured (3));
        if (m_foxCall.isEmpty ())
          {
            if (fox != m_candidate)
              {
                m_candidate = fox;
                m_candidatePeriods.clear ();
              }
            if (!m_candidatePeriods.contains (d.period)) m_candidatePeriods << d.period;
            if (m_candidatePeriods.size () >= confirmPeriods)
              {
                m_foxCall = fox;
                m_foxFirst = m_candidatePeriods.first ();
              }
          }
        if (fox == m_foxCall)
          {
            foxHeard (fox, d.frequency, d.period);
            houndWorked (cm.captured (1), d.period);
            m_callers.remove (baseCall (cm.captured (2)));   // in QSO col Fox: non e' piu' in coda
            if (!me.isEmpty () && baseCall (cm.captured (1)) == me) qsoDone = true;
          }
      }
    else if (!m_foxCall.isEmpty ())
      {
        auto const w = msg.split (' ', Qt::SkipEmptyParts);
        if (w.size () >= 2 && baseCall (w.at (1)) == m_foxCall)
          {
            // il Fox trasmette: «CQ FOX GRID», «HOUND FOX -10», «HOUND FOX RR73»
            foxHeard (m_foxCall, d.frequency, d.period);
            if (w.at (0) != "CQ" && w.at (0) != "QRZ")
              {
                if (w.size () >= 3 && (w.at (2) == "RR73" || w.at (2) == "73"))
                  {
                    houndWorked (w.at (0), d.period);
                    if (!me.isEmpty () && baseCall (w.at (0)) == me) qsoDone = true;
                  }
                else m_callers.remove (baseCall (w.at (0)));
              }
          }
        else if (w.size () >= 2 && baseCall (w.at (0)) == m_foxCall)
          {
            noteCaller (w.at (1), d.period);   // un Hound chiama il Fox
          }
      }

    if (m_autoActive)
      {
        if (qsoDone && m_returnAt < 0)
          {
            m_returnAt = d.period + 1;   // un periodo per il log del QSO
            m_reason = ReturnReason::QsoComplete;
          }
        return Action::None;
      }

    if (m_foxCall.isEmpty () || !ctx.enabled || !ctx.normalFt8 || ctx.txEnabled || ctx.houndActive) return Action::None;
    auto const dx = baseCall (ctx.dxCall);
    if (!dx.isEmpty () && dx != m_foxCall) return Action::None;   // sto lavorando un'altra stazione
    if (m_suppressedFox == m_foxCall && (m_suppressedUntil < 0 || d.period < m_suppressedUntil) && dx != m_foxCall)
      return Action::None;
    return Action::SwitchToHound;
  }

  Action Tracker::tick (qint64 period, Context const& ctx)
  {
    // IC8TEM-Claude (9/12, voce 89): chi non chiama da callerWindow periodi si toglie. Per queue () non contava
    // gia' piu', e se torna noteCaller lo rimetteva a {period, period} come uno nuovo: stesso esito, senza che
    // l'elenco cresca per ore (DXpedition) e senza scorrerlo tutto a ogni riga
    for (auto it = m_callers.begin (); it != m_callers.end ();)
      it = period - it->last >= callerWindow ? m_callers.erase (it) : std::next (it);
    if (ctx.houndActive && ctx.txEnabled)
      {
        if (m_myFirstCall < 0) m_myFirstCall = period;
      }
    else m_myFirstCall = -1;

    if (!m_autoActive)
      {
        // un Fox che non si sente piu' si dimentica (cambio banda, fine DXpedition)
        if (!m_foxCall.isEmpty () && period - m_foxLast >= silentPeriods)
          {
            auto const suppressedFox = m_suppressedFox;
            auto const suppressedUntil = m_suppressedUntil;
            reset ();
            m_suppressedFox = suppressedFox;
            m_suppressedUntil = suppressedUntil;
          }
        return Action::None;
      }
    if (!ctx.houndActive) return Action::None;   // uscita a mano: ci pensa manualExit
    if (m_returnAt >= 0 && period >= m_returnAt) return Action::ReturnToNormal;
    if (!m_foxCall.isEmpty () && period - m_foxLast >= silentPeriods)
      {
        m_reason = ReturnReason::FoxSilent;
        return Action::ReturnToNormal;
      }
    return Action::None;
  }

  void Tracker::switchedToHound (qint64 period)
  {
    m_autoActive = true;
    m_returnAt = -1;
    m_reason = ReturnReason::None;
    if (period > m_foxLast) m_foxLast = period;
  }

  void Tracker::returnedToNormal ()
  {
    auto const reason = m_reason;
    auto const fox = m_foxCall;
    m_autoActive = false;
    m_returnAt = -1;
    m_myFirstCall = -1;
    if (reason == ReturnReason::QsoComplete)
      {
        m_suppressedFox = fox;      // gia' collegato: non ripassare in Hound per lo stesso Fox
        m_suppressedUntil = -1;     // fino al riavvio (o a un doppio clic sul Fox)
      }
    else if (reason == ReturnReason::FoxSilent)
      {
        auto const suppressedFox = m_suppressedFox;
        auto const suppressedUntil = m_suppressedUntil;
        reset ();
        m_suppressedFox = suppressedFox;
        m_suppressedUntil = suppressedUntil;
        m_reason = ReturnReason::FoxSilent;
      }
  }

  void Tracker::manualExit (qint64 period)
  {
    m_autoActive = false;
    m_returnAt = -1;
    m_myFirstCall = -1;
    m_reason = ReturnReason::None;
    m_suppressedFox = m_foxCall;
    m_suppressedUntil = period + suppressPeriods;
  }

  QueueEstimate Tracker::queue (qint64 period) const
  {
    QueueEstimate q;
    if (m_foxCall.isEmpty ()) return q;
    q.valid = true;
    q.foxCall = m_foxCall;
    q.worked = m_worked;
    int ahead = 0;
    for (auto it = m_callers.cbegin (); it != m_callers.cend (); ++it)
      {
        if (period - it->last >= callerWindow) continue;
        ++q.callers;
        if (m_myFirstCall >= 0 && it->first < m_myFirstCall) ++ahead;
      }
    if (m_myFirstCall >= 0) q.myPosition = ahead + 1;
    int qsos = 0;
    for (auto p : m_qsoPeriods)
      if (period - p < rateWindow) ++qsos;
    qint64 span = period - m_foxFirst + 1;
    if (span > rateWindow) span = rateWindow;
    if (qsos > 0 && span >= 4)   // almeno un minuto di ascolto
      {
        q.qsoPerMinute = qsos / (span * 15.0 / 60.0);
        int const before = q.myPosition > 0 ? q.myPosition : q.callers + 1;
        q.waitMinutes = int (std::ceil (before / q.qsoPerMinute));
      }
    return q;
  }
}
