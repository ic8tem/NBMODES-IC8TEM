// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (voce 6, 9/12): chiamata automatica dei Ricercati, come l'autocall di JTDX.
// Decisione di IC8TEM: «quando una fa CQ NBMODES la chiama da sola (TX abilitata e nessun QSO in corso)».
// Qui solo la decisione, senza MainWindow: le prove (test_nbm_wanted_call) la usano con decodifiche finte.
// Regole di sicurezza: non accende MAI la TX (serve Abilita TX gia' acceso), mai con Caccia W&P+ o
// Multi Answer, niente con un QSO in corso o mentre l'operatore chiama qualcun altro; chi non risponde
// (o risponde a un altro) non si richiama per 10 minuti.
#ifndef NBM_WANTED_CALL_HPP
#define NBM_WANTED_CALL_HPP

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>

#include "logbook/NbmLists.hpp"

namespace nbm
{
  // un CQ sentito nel periodo
  struct WantedCq
  {
    QString call;              // mittente
    QString grid;              // locatore del CQ (anche vuoto)
    QString entity;            // nome DXCC (come in classifyDecode)
    QString continent;         // AF AN AS EU NA OC SA (vuoto se non noto)
    QString modifier;          // «CQ DX ...» -> DX, «CQ ...» -> vuoto
    bool workedOnBand {false}; // nominativo gia' lavorato su questa banda
    bool lowConfidence {false};
    int snr {-99};
  };

  // stato della chiamata automatica (un membro di MainWindow)
  struct WantedCallState
  {
    QString target;                 // Ricercato che stiamo chiamando
    bool wasCq {false};             // prima stavamo facendo CQ (alla rinuncia si torna al CQ)
    bool targetBusy {false};        // nel periodo il bersaglio ha risposto a un altro
    int tries {0};                  // periodi di chiamata senza risposta
    qint64 tryPeriod {-1};
    QString period;                 // periodo dei CQ raccolti
    QHash<QString, qint64> dropped; // lasciati e quando (10 minuti)
  };

  struct WantedCallContext
  {
    bool enabled {false};          // opzione accesa (finestra Ricercati)
    bool modeOk {false};           // FT8 o FT4
    bool txEnabled {false};        // Abilita TX acceso (m_auto): non si accende mai da qui
    bool huntOn {false};           // Caccia W&P+
    bool maOn {false};             // Multi Answer
    bool qsoInProgress {false};    // QSO avviato (dal rapporto in poi)
    bool sendingFinal {false};     // RR73/73 in aria
    bool callingCq {false};        // messaggio scelto = CQ (Tx6)
    bool finalPass {true};         // ultima passata del decoder nel periodo
    QString hisCall;               // nominativo DX attuale
    QString myCall;
    QString myContinent;
    int maxTries {3};
    qint64 now {0};
  };

  enum class WantedAction
  {
    None,     // niente da fare
    Call,     // chiamare cqs[index]
    Keep,     // si continua a chiamare il bersaglio
    Forget,   // si dimentica il bersaglio senza toccare TX e messaggi
    GiveUp,   // si lascia il bersaglio: via il nominativo, ritorno al CQ (o TX spenta)
  };

  struct WantedDecision
  {
    WantedAction action {WantedAction::None};
    int index {-1};
    bool drop {false};    // non richiamarlo per 10 minuti
    QString reason;       // per il log (in italiano)
  };

  qint64 constexpr wantedDropMs {10 * 60000};

  // «CQ DX K1ABC FN42» -> «DX»; «CQ K1ABC FN42» -> vuoto
  inline QString wantedCqModifier (QString const& message, QString const& call)
  {
    auto const w = message.trimmed ().split (' ', Qt::SkipEmptyParts);
    if (w.size () < 3 || w[0] != QLatin1String ("CQ")) return {};
    if (w[1] == call || w[1].contains ('/') || w[1].startsWith ('<')) return {};
    return w[1].toUpper ();
  }

  // CQ diretto: DX = solo da un altro continente; un continente = solo da quello;
  // attivazioni e QRP vanno bene; numeri (ascolto altrove), contest e il resto no.
  inline bool wantedCqForMe (QString const& modifier, QString const& myContinent
                             , QString const& hisContinent, QString * why = nullptr)
  {
    auto const set = [why] (QString const& s) {if (why) *why = s; return false;};
    if (modifier.isEmpty ()) return true;
    static QStringList const continents {"AF", "AN", "AS", "EU", "NA", "OC", "SA"};
    if (modifier == QLatin1String ("DX"))
      {
        if (myContinent.isEmpty () || hisContinent.isEmpty ()) return set (QStringLiteral ("CQ DX, continente non noto"));
        return myContinent != hisContinent ? true : set (QStringLiteral ("CQ DX dallo stesso continente"));
      }
    if (continents.contains (modifier))
      return modifier == myContinent ? true : set (QStringLiteral ("CQ %1, non per il mio continente").arg (modifier));
    static QStringList const ok {"POTA", "SOTA", "WWFF", "IOTA", "QRP"};
    if (ok.contains (modifier)) return true;
    return set (QStringLiteral ("CQ %1, chiamata diretta non per me").arg (modifier));
  }

  // il bersaglio risponde a un altro? («IK1ABC K1ABC -10» con K1ABC bersaglio e IK1ABC non io)
  inline bool wantedTargetBusy (QString const& message, QString const& target, QString const& myCall)
  {
    if (target.isEmpty ()) return false;
    auto const w = message.trimmed ().split (' ', Qt::SkipEmptyParts);
    if (w.size () < 2 || w[0] == QLatin1String ("CQ") || w[0] == QLatin1String ("QRZ")) return false;
    auto const strip = [] (QString s) {return s.remove ('<').remove ('>');};
    return strip (w[1]) == target && strip (w[0]) != myCall;
  }

  // IC8TEM-Claude (9/12, voce 89): passi 1 e 2 (bersaglio in corso, guardie), che non guardano i CQ. true = deciso
  // in d: chi chiama puo' evitare di classificare i CQ del periodo (nbmWantedComplete, a ogni passata del decoder)
  inline bool decideWantedWithoutCqs (WantedCallContext const& ctx, WantedCallState const& st, CallList const& list
                                      , WantedDecision & d)
  {
    auto const why = [&d] (WantedAction a, QString const& r, bool drop = false) {
      d.action = a; d.reason = r; d.drop = drop; return true;
    };
    // 1. un bersaglio gia' in corso
    if (!st.target.isEmpty ())
      {
        if (!ctx.enabled || !ctx.modeOk || ctx.huntOn || ctx.maOn)
          return why (WantedAction::Forget, QStringLiteral ("opzione spenta o Caccia/MA accese"));
        if (ctx.hisCall != st.target || ctx.callingCq)
          return why (WantedAction::Forget, QStringLiteral ("l'operatore ha cambiato chiamata"));
        if (ctx.qsoInProgress) return why (WantedAction::Keep, QStringLiteral ("QSO in corso"));
        if (!ctx.txEnabled) return why (WantedAction::Forget, QStringLiteral ("TX fermata"), true);
        if (st.targetBusy) return why (WantedAction::GiveUp, QStringLiteral ("risponde a un altro"), true);
        if (st.tries >= ctx.maxTries && ctx.finalPass)
          return why (WantedAction::GiveUp, QStringLiteral ("nessuna risposta dopo %1 chiamate").arg (st.tries), true);
        return why (WantedAction::Keep, QStringLiteral ("chiamata %1/%2").arg (st.tries).arg (ctx.maxTries));
      }
    // 2. guardie
    if (!ctx.enabled) return why (WantedAction::None, QStringLiteral ("opzione spenta"));
    if (list.entries.isEmpty ()) return why (WantedAction::None, QStringLiteral ("elenco vuoto"));
    if (!ctx.modeOk) return why (WantedAction::None, QStringLiteral ("solo FT8/FT4"));
    if (!ctx.txEnabled) return why (WantedAction::None, QStringLiteral ("Abilita TX spento"));
    if (ctx.huntOn || ctx.maOn) return why (WantedAction::None, QStringLiteral ("Caccia o Multi Answer accese"));
    if (ctx.qsoInProgress) return why (WantedAction::None, QStringLiteral ("QSO in corso con %1").arg (ctx.hisCall));
    if (ctx.sendingFinal) return why (WantedAction::None, QStringLiteral ("RR73/73 in aria"));
    if (!ctx.callingCq && !ctx.hisCall.isEmpty ())
      return why (WantedAction::None, QStringLiteral ("l'operatore chiama %1").arg (ctx.hisCall));
    return false;
  }

  inline WantedDecision decideWantedCall (WantedCallContext const& ctx, WantedCallState const& st
                                          , QVector<WantedCq> const& cqs, CallList const& list)
  {
    WantedDecision d;
    if (decideWantedWithoutCqs (ctx, st, list, d)) return d;
    auto const why = [&d] (WantedAction a, QString const& r) {d.action = a; d.reason = r; d.drop = false; return d;};
    // 3. il Ricercato piu' forte fra i CQ del periodo
    QStringList skipped;
    for (int i = 0; i < cqs.size (); ++i)
      {
        auto const& c = cqs[i];
        if (c.call.isEmpty () || c.call == ctx.myCall || c.lowConfidence) continue;
        if (!list.matches (c.call, c.entity, c.grid)) continue;
        if (c.workedOnBand) {skipped << c.call + QStringLiteral (" gia' lavorato"); continue;}
        auto const dr = st.dropped.constFind (c.call);
        if (dr != st.dropped.cend () && ctx.now - dr.value () < wantedDropMs)
          {skipped << c.call + QStringLiteral (" lasciato da poco"); continue;}
        QString no;
        if (!wantedCqForMe (c.modifier, ctx.myContinent, c.continent, &no)) {skipped << c.call + ": " + no; continue;}
        if (d.index < 0 || c.snr > cqs[d.index].snr) d.index = i;
      }
    if (d.index >= 0)
      return why (WantedAction::Call, QStringLiteral ("CQ di un Ricercato (%1 dB)").arg (cqs[d.index].snr));
    d.index = -1;
    return why (WantedAction::None, skipped.join (", "));
  }
}

#endif
