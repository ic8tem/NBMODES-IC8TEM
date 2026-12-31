// NBMODES-IC8TEM - registrazione del QSO all'RR73 e guardia contro il doppio log (GPLv3)
// IC8TEM-Claude (9/12, voce 5 + V11): decisioni pure, senza finestra, registro ne' orologio, provate da
// tests/unit/common/test_nbm_log_guard.cpp. Il chiamante (MainWindow::guiUpdate, scheduleLogQso, acceptQSO)
// passa l'ora e scrive le righe del log verboso.
//  - voce 5 (IC8TEM: «Registrazione del QSO quando parte il mio RR73 (come il Fox)»): quando parte la MIA
//    trasmissione con RR73 il QSO va nel log subito, senza aspettare il 73 dell'altro e senza la finestra di
//    conferma, anche con «Chiedi di registrare» e «Registra in automatico» spenti;
//  - V11: lo stesso nominativo, banda e modo entro 10 minuti si registra una volta sola; il pulsante Log QSO
//    (registrazione a mano) registra sempre.
#ifndef NBM_LOG_GUARD_HPP
#define NBM_LOG_GUARD_HPP

#include <QHash>
#include <QSet>
#include <QString>
#include <QStringList>
#include <iterator>

#include "Radio.hpp"

namespace nbm
{
  namespace logguard
  {
    // 10 minuti; dalla voce 624 (22/12) e' anche la guardia della Multi Answer (nominativo, banda e modo)
    constexpr qint64 kWindowMs = 600000;

    // chiave nominativo base + banda + modo: «IK0ABC/P» e «IK0ABC» contano come lo stesso nominativo
    inline QString key (QString const& call, QString const& band, QString const& mode)
    {
      return Radio::base_callsign (call.trimmed ().toUpper ()) + QLatin1Char ('|')
        + band.trimmed ().toLower () + QLatin1Char ('|') + mode.trimmed ().toUpper ();
    }

    // QSO con lo stesso nominativo, banda e modo gia' registrato negli ultimi 10 minuti
    inline bool recentlyLogged (QHash<QString, qint64> const& logged, QString const& call, QString const& band,
                                QString const& mode, qint64 nowMs)
    {
      if (call.trimmed ().isEmpty ()) return false;
      auto const it = logged.constFind (key (call, band, mode));
      return it != logged.cend () && nowMs - it.value () < kWindowMs;
    }

    // IC8TEM-Claude (18/12, voce 497, IC8TEM: «Lo registra e avvisa»): QSO doppio = stesso nominativo (base), banda e modo
    // gia' nel log da meno di 10 minuti (la stessa finestra della guardia V11 e della Multi Answer). Da quanti ms e'
    // nel log; -1 = non e' un doppio. Va chiesto PRIMA di noteLogged (che segna il QSO nuovo)
    inline qint64 duplicateAgeMs (QHash<QString, qint64> const& logged, QString const& call, QString const& band,
                                  QString const& mode, qint64 nowMs)
    {
      if (!recentlyLogged (logged, call, band, mode, nowMs)) return -1;
      return qMax (qint64 (0), nowMs - logged.value (key (call, band, mode)));
    }

    // QSO registrato (a mano o in automatico): si tolgono le voci scadute e si ricorda questo
    inline void noteLogged (QHash<QString, qint64>& logged, QString const& call, QString const& band,
                            QString const& mode, qint64 nowMs)
    {
      for (auto it = logged.begin (); it != logged.end ();)
        it = nowMs - it.value () >= kWindowMs ? logged.erase (it) : std::next (it);
      if (!call.trimmed ().isEmpty ()) logged.insert (key (call, band, mode), nowMs);
    }

    // V11: una registrazione si fa? Quella a mano (pulsante Log QSO) sempre; quella automatica no se lo
    // stesso QSO e' gia' nel log da meno di 10 minuti
    inline bool allowLog (QHash<QString, qint64> const& logged, bool automatic, QString const& call,
                          QString const& band, QString const& mode, qint64 nowMs)
    {
      return !automatic || !recentlyLogged (logged, call, band, mode, nowMs);
    }

    // voce 589: due richieste di log (chiave e ora di fine) sono lo stesso QSO? recentlyLogged vede solo i QSO gia' scritti
    // nel log: una richiesta ancora in coda, o con la finestra Log QSO aperta, sfuggiva e il QSO si registrava due volte
    inline bool sameQso (QString const& keyA, qint64 endMsA, QString const& keyB, qint64 endMsB)
    {
      return keyA == keyB && qAbs (endMsA - endMsB) < kWindowMs;
    }

    // Voce 649: il QSO confermato si e' appena registrato da solo (alone = le chiavi dei QSO registrati cosi') e l'operatore preme Log
    // QSO per lo stesso: e' il doppione che non vuole. Il chiamante ferma solo la prima pressione e lo dice: il pulsante
    // continua a registrare sempre (V11, voce 497), basta premerlo di nuovo
    inline bool alreadyLoggedAlone (QHash<QString, qint64> const& logged, QSet<QString> const& alone, QString const& call,
                                    QString const& band, QString const& mode, qint64 nowMs)
    {
      return alone.contains (key (call, band, mode)) && recentlyLogged (logged, call, band, mode, nowMs);
    }

    // il messaggio che parte contiene il mio RR73 (non «73» da solo, non «RRR»)
    inline bool carriesRr73 (QStringList const& msgParts)
    {
      return msgParts.contains (QStringLiteral ("RR73"));
    }

    // voce 843: due messaggi «LUI IO ...» di fila a stazioni diverse. L'RR73 subito dopo l'RR73 a un altro (Multi Answer: chi
    // ripete R+rapporto) e' il primo per questa stazione: non lo sembrava, il QSO non andava nel log e la MA si fermava
    inline bool otherPartner (QStringList const& before, QStringList const& now)
    {
      if (before.size () < 3 || now.size () < 3) return false;
      auto const base = [] (QString call) {return Radio::base_callsign (call.remove ('<').remove ('>'));};
      auto const a = base (before[0]), b = base (now[0]);
      return !a.isEmpty () && !b.isEmpty () && a != b && base (before[1]) == base (now[1]);
    }

    // cosa fa guiUpdate quando parte un messaggio di fine QSO (il blocco «firstRepeat || m_sentFirst73 ||
    // (is_73 && CALLING)» di WSJT-X; i rami Upstream e CeaseTx sono quelli di prima, senza cambiamenti)
    enum class EndLog
    {
      NotEnd,        // il messaggio che parte non chiude un QSO
      MaHandles,     // Multi Answer a slot: registra nbmMaLogSlot, qui niente
      AutoAtRr73,    // voce 5: registra subito, senza finestra di conferma
      Upstream,      // WSJT-X: registra con «Chiedi di registrare» o «Registra in automatico»
      CeaseTx,       // WSJT-X: nessuna registrazione, si spegne la TX automatica
    };

    struct EndOfQso
    {
      bool endMessage {false};     // firstRepeat || m_sentFirst73 || (is_73 && CALLING)
      bool rr73 {false};           // il messaggio che parte contiene RR73
      bool tune {false};           // accordo in corso
      bool calling {false};        // m_QSOProgress == CALLING (CQ con 73: niente QSO)
      bool maDriving {false};      // Multi Answer a slot
      bool ownLogPath {false};     // Fox, Hound, NA VHF FT4 NCCC Sprint: hanno i loro percorsi di log
      bool loggingEnabled {false}; // «Chiedi di registrare» o «Registra in automatico»
      bool hasDxCall {true};       // campo DX Call pieno (vuoto: RR73 scritto a mano, si resta come WSJT-X)
    };

    inline EndLog endLog (EndOfQso const& s)
    {
      if (!s.endMessage) return EndLog::NotEnd;
      if (s.maDriving) return EndLog::MaHandles;
      if (s.tune || s.calling) return EndLog::CeaseTx;
      if (s.rr73 && s.hasDxCall && !s.ownLogPath) return EndLog::AutoAtRr73;
      return s.loggingEnabled ? EndLog::Upstream : EndLog::CeaseTx;
    }
  }
}

#endif
