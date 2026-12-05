// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (5/12, T4): ruolo della stazione dal messaggio FT8/FT4, idea presa da VKVSkimmer (F5VKV).
// VKVSkimmer distingue chi chiama (CQ, TEST, UP) da chi e' solo in QSO e tiene valido il ruolo di chi
// chiama per 10 minuti: una stazione che ha chiamato CQ e ora sta facendo un QSO resta «CQ» (sta facendo
// il run, rispondera' di nuovo), chi e' stato sentito solo rispondere resta «QSO» (cerca anche lui).
// In FT8/FT4 il ruolo si legge direttamente dal messaggio, senza indovinare. Logica pura, senza GUI.
#ifndef NBM_STATION_ROLE_HPP
#define NBM_STATION_ROLE_HPP

#include <QHash>
#include <QString>
#include <QStringList>

namespace nbm
{
  enum class StationRole {None, Qso, Cq, Test, Up};

  // ruolo di chi trasmette il messaggio
  //   "CQ K1ABC FN42", "CQ DX K1ABC FN42", "CQ POTA K1ABC", "QRZ K1ABC", "DE K1ABC FN42" -> Cq
  //   "CQ TEST K1ABC FN42", "CQ WW ...", "CQ RU ...", "CQ FD ..."        -> Test (contest)
  //   "CQ 290 K1ABC FN42" (risponde su un'altra frequenza, xx.290 MHz)  -> Up
  //   "K1ABC W9XYZ -12", "K1ABC W9XYZ RR73" ...                          -> Qso
  inline StationRole roleOfMessage (QString const& message)
  {
    auto const w = message.simplified ().toUpper ().split (' ', Qt::SkipEmptyParts);
    if (w.isEmpty ()) return StationRole::None;
    if (w[0] == "QRZ" || w[0] == "DE") return StationRole::Cq;
    if (w[0] == "CQ")
      {
        if (w.size () >= 3)
          {
            auto const& m = w[1];
            bool digits = m.size () == 3;
            for (auto const ch : m) digits = digits && ch.isDigit ();
            if (digits) return StationRole::Up;
            if (m == "TEST" || m == "WW" || m == "RU" || m == "FD") return StationRole::Test;
          }
        return StationRole::Cq;
      }
    if (message.contains (';')) return StationRole::None;   // messaggi multipli della Fox: nessun nominativo unico
    return w.size () >= 2 ? StationRole::Qso : StationRole::None;
  }

  inline bool isCalling (StationRole r) {return r == StationRole::Cq || r == StationRole::Test || r == StationRole::Up;}

  // abbreviazioni da radioamatore, uguali in tutte le lingue
  inline QString roleText (StationRole r)
  {
    switch (r)
      {
      case StationRole::Cq: return QStringLiteral ("CQ");
      case StationRole::Test: return QStringLiteral ("TEST");
      case StationRole::Up: return QStringLiteral ("UP");
      case StationRole::Qso: return QStringLiteral ("QSO");
      default: return {};
      }
  }

  // ruolo per stazione (chiave: nominativo e banda) con la regola dei 10 minuti di VKVSkimmer
  class StationRoleTracker
  {
  public:
    static qint64 constexpr CallingValidMs = 10 * 60 * 1000;
    static int constexpr PruneAbove = 2000;              // si puliscono le voci vecchie oltre 2000 stazioni

    // registra il ruolo sentito ora e restituisce quello da mostrare
    StationRole heard (QString const& key, StationRole role, qint64 nowMs)
    {
      if (role != StationRole::None)
        {
          auto& e = map_[key];
          e.last = role;
          e.lastMs = nowMs;
          if (isCalling (role)) {e.calling = role; e.callingMs = nowMs;}
        }
      // al massimo una pulizia al minuto: con piu' di 2000 stazioni recenti (contest) non si scorre tutto a ogni decodifica
      if (map_.size () > PruneAbove && (lastPruneMs_ < 0 || nowMs - lastPruneMs_ >= 60000)) prune (nowMs);
      return roleOf (key, nowMs);
    }

    StationRole roleOf (QString const& key, qint64 nowMs) const
    {
      auto const it = map_.constFind (key);
      if (it == map_.cend ()) return StationRole::None;
      if (it->calling != StationRole::None && nowMs - it->callingMs <= CallingValidMs) return it->calling;
      return it->last;
    }

    int size () const {return map_.size ();}

  private:
    struct Entry {StationRole last {StationRole::None}; qint64 lastMs {0}; StationRole calling {StationRole::None}; qint64 callingMs {0};};

    void prune (qint64 nowMs)
    {
      lastPruneMs_ = nowMs;
      for (auto it = map_.begin (); it != map_.end ();)
        if (nowMs - it->lastMs > CallingValidMs) it = map_.erase (it);
        else ++it;
      if (map_.size () > 10 * PruneAbove) map_.clear ();   // limite assoluto per i PC con poca RAM
    }

    QHash<QString, Entry> map_;
    qint64 lastPruneMs_ {-1};
  };
}

#endif
