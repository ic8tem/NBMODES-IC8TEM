// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 90): aggancio di un nominativo col tasto destro su «Abilita TX» (vedi NbmCallArm.hpp)
#include "NbmCallArm.hpp"

#include <QRegularExpression>
#include <QStringList>
#include <QtGlobal>

namespace nbm
{
  bool CallArm::toggle (QString const& dxCallField)
  {
    if (armed ())
      {
        disarm ();
        return false;
      }
    return arm (dxCallField);
  }

  bool CallArm::arm (QString const& call)
  {
    auto const n = normalized (call);
    if (!looksLikeCall (n)) return false;
    m_state = CallArmState::Waiting;
    m_call = n;
    m_candidate = -1;
    m_candidateToMe = false;
    m_cycles = 0;
    m_fires = 0;
    m_shortCalls = 0;
    m_totalCycles = 0;
    m_firedPeriod = m_lastCountedPeriod = -1;
    return true;
  }

  void CallArm::disarm ()
  {
    m_state = CallArmState::Off;
    m_call.clear ();
    m_candidate = -1;
    m_candidateToMe = false;
    m_cycles = 0;
    m_firedPeriod = m_lastCountedPeriod = -1;
  }

  bool CallArm::offerDecode (QString const& message, QString const& myCall, int index)
  {
    if (!armed ()) return false;
    if (!sameCall (senderOf (message), m_call)) return false;
    if (m_state != CallArmState::Waiting) return true;
    auto const words = message.simplified ().split (QLatin1Char (' '), Qt::SkipEmptyParts);
    bool const toMe = !words.isEmpty () && !myCall.isEmpty () && sameCall (words.front (), myCall);
    // una riga diretta a me vince su un CQ; a pari merito vale la piu' recente
    if (m_candidate < 0 || toMe || !m_candidateToMe)
      {
        m_candidate = index;
        m_candidateToMe = toMe;
      }
    return true;
  }

  CallArmAction CallArm::onDecodeComplete (CallArmContext const& ctx)
  {
    bool const had = m_candidate >= 0;
    m_candidate = -1;
    m_candidateToMe = false;
    qint64 const idx = periodIndex (ctx.nowMs, ctx.trPeriod);
    switch (m_state)
      {
      case CallArmState::Off:
        return CallArmAction::None;
      case CallArmState::Waiting:
        if (!had || ctx.blocked || ctx.busyOtherQso) return CallArmAction::None;
        m_state = CallArmState::Calling;
        m_cycles = 0;
        m_firedPeriod = m_lastCountedPeriod = idx;
        ++m_fires;
        return CallArmAction::Fire;
      case CallArmState::Calling:
        if (ctx.qsoAdvanced)
          {
            m_state = CallArmState::InQso;   // da qui la sequenza automatica normale (e il watchdog di sempre)
            return CallArmAction::None;
          }
        if (!ctx.txEnabled)
          {
            m_state = CallArmState::Waiting;   // TX spenta da altri (watchdog, operatore): di nuovo in attesa
            return CallArmAction::Resume;
          }
        if (idx != m_lastCountedPeriod)
          {
            ++m_cycles;   // un periodo di RX dopo una TX: un ciclo fatto
            ++m_totalCycles;
            m_lastCountedPeriod = idx;
          }
        if (m_cycles >= maxCycles (ctx.watchdogMinutes, ctx.trPeriod))
          {
            m_state = CallArmState::Waiting;
            return CallArmAction::GiveUp;
          }
        return CallArmAction::None;
      case CallArmState::InQso:
        if (!ctx.txEnabled && !ctx.logPending)
          {
            m_state = CallArmState::Waiting;   // QSO finito senza log (o fermato): si riprende ad attendere
            return CallArmAction::Resume;
          }
        return CallArmAction::None;
      }
    return CallArmAction::None;
  }

  void CallArm::fireFailed ()
  {
    if (m_state == CallArmState::Calling) m_state = CallArmState::Waiting;
  }

  bool CallArm::notHeard ()
  {
    if (m_state != CallArmState::Calling) return false;
    m_state = CallArmState::Waiting;
    ++m_shortCalls;
    return true;
  }

  bool CallArm::qsoLogged (QString const& call)
  {
    if (!armed () || !sameCall (call, m_call)) return false;
    disarm ();
    return true;
  }

  bool CallArm::halt ()
  {
    bool const was = armed ();
    disarm ();
    return was;
  }

  int CallArm::maxCycles (int watchdogMinutes, double trPeriod)
  {
    // watchdog spento: come il valore piu' comune (6 minuti), mai all'infinito
    double const minutes = watchdogMinutes > 0 ? watchdogMinutes : 6;
    double const tr = trPeriod > 0 ? trPeriod : 15.0;
    return qMax (1, int (minutes * 60.0 / (2.0 * tr) + 1e-9));
  }

  QString CallArm::normalized (QString const& call)
  {
    QString c = call.trimmed ().toUpper ();
    c.remove (QLatin1Char ('<'));
    c.remove (QLatin1Char ('>'));
    return c;
  }

  bool CallArm::looksLikeCall (QString const& word)
  {
    static QRegularExpression const re {QStringLiteral ("^[A-Z0-9/]{3,15}$")};
    static QRegularExpression const digit {QStringLiteral ("[0-9]")};
    static QRegularExpression const letter {QStringLiteral ("[A-Z]")};
    auto const w = normalized (word);
    return re.match (w).hasMatch () && w.contains (digit) && w.contains (letter);
  }

  namespace
  {
    QString baseCall (QString const& c)
    {
      QString best;
      for (auto const& p : c.split (QLatin1Char ('/'), Qt::SkipEmptyParts))
        if (p.size () > best.size ()) best = p;
      return best;
    }
  }

  bool CallArm::sameCall (QString const& a, QString const& b)
  {
    auto const na = normalized (a), nb = normalized (b);
    if (na.isEmpty () || nb.isEmpty ()) return false;
    return na == nb || baseCall (na) == baseCall (nb);
  }

  QString CallArm::senderOf (QString const& message)
  {
    auto words = message.simplified ().toUpper ().split (QLatin1Char (' '), Qt::SkipEmptyParts);
    if (!words.isEmpty () && words.front () == QLatin1String ("TU;")) words.removeFirst ();
    if (words.size () < 2) return {};
    QString w;
    auto const first = words.front ();
    if (first == QLatin1String ("CQ") || first == QLatin1String ("QRZ") || first == QLatin1String ("DE"))
      {
        int i = 1;
        if (words.size () > 2 && !looksLikeCall (words[1])) i = 2;   // «CQ DX», «CQ NA», «CQ 123»
        w = words[i];
      }
    else
      w = words[1];
    w = normalized (w);
    return looksLikeCall (w) ? w : QString {};
  }

  qint64 CallArm::periodIndex (qint64 nowMs, double trPeriod)
  {
    qint64 const p = qMax<qint64> (1000, qint64 ((trPeriod > 0 ? trPeriod : 15.0) * 1000.0));
    return (nowMs + p / 2) / p;
  }
}
