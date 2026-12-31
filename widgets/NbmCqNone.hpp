// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (31/12, voce 921, IC8TEM: «Sì, nella 1.19»; IZ0BTV: «chiamo CQ JA, mi rispondono ma lui continua a
// chiamare»): chi mi sta chiamando mentre faccio CQ con «CQ: nessuno». L'avviso resta finche' questo elenco non e' vuoto.
// Funzioni pure, senza widget (test_nbm_alerts).
#ifndef NBM_CQ_NONE_HPP
#define NBM_CQ_NONE_HPP

#include <QList>
#include <QPair>
#include <QString>

namespace nbm
{
  namespace cqnone
  {
    // chi chiama ripete ogni due periodi: tre senza sentirlo (il terzo e' per la fase tardiva) e ha smesso
    inline qint64 windowMs (double trPeriod) {return qint64 (3000. * trPeriod);}

    class Callers
    {
    public:
      void heard (QString const& call, qint64 now)
      {
        if (call.isEmpty ()) return;
        for (auto& c : calls_)
          if (c.first == call) {c.second = now; return;}
        calls_.append (qMakePair (call, now));
      }

      void expire (qint64 now, qint64 window)
      {
        for (int i = calls_.size () - 1; i >= 0; --i)
          if (now - calls_.at (i).second > window) calls_.removeAt (i);
      }

      void clear () {calls_.clear ();}
      bool empty () const {return calls_.isEmpty ();}

      // il primo che ha chiamato, e quanti altri: «JG1INC (+1)». Non cambia finche' non cambia chi chiama
      QString text () const
      {
        if (calls_.isEmpty ()) return {};
        return calls_.size () > 1 ? QStringLiteral ("%1 (+%2)").arg (calls_.first ().first).arg (calls_.size () - 1) : calls_.first ().first;
      }

    private:
      QList<QPair<QString, qint64>> calls_;   // in ordine di arrivo
    };
  }
}

#endif
