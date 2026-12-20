#ifndef NBM_EXPERIMENTAL_MODES_HPP
#define NBM_EXPERIMENTAL_MODES_HPP
// IC8TEM-Claude (11/12, voce 270, IC8TEM: «dato che non è mai avvenuto un collaudo in q65 jt65, questi modi restano
// spenti, e si avvisa con fumetto e popup se l'operatore li vuole abilitare»): prima release ufficiale 1.9.0. Q65 e
// JT65 si vedono ma sono bloccati finche' l'operatore non li sblocca (popup o Impostazioni); lo sblocco resta nel .ini
// in MultiSettings/NbmModoSperimentaleQ65 e MultiSettings/NbmModoSperimentaleJT65, separati (vedi settingsKey). Namespace nbm::expmodes (non nbm::exp: dentro
// namespace nbm nasconderebbe la funzione exp () della libreria matematica). Qui solo le decisioni, senza Qt Widgets, cosi'
// si provano in tests/unit/common/test_nbm_experimental_modes.cpp.
#include <QString>
#include <QStringList>

namespace nbm
{
  namespace expmodes
  {
    // modi non ancora collaudati in aria.
    // IC8TEM-Claude (20/12, voce 544, IC8TEM per IZ5MMT e I2SVA: «Sì, riaccendilo»): anche JTTY, tolto il 29/11 (D6)
    // e tornato come modo sperimentale: chiave MultiSettings/NbmModoSperimentaleJTTY
    inline QStringList modes () {return {QStringLiteral ("Q65"), QStringLiteral ("JT65"), QStringLiteral ("JTTY")};}

    inline bool isExperimental (QString const& mode)
    {
      return mode == QLatin1String ("Q65") || mode == QLatin1String ("JT65") || mode == QLatin1String ("JTTY");
    }

    // chiave del .ini: vera = sbloccato dall'operatore.
    // IC8TEM-Claude (11/12, voce 270, revisione): prima era NBM/ModiSperimentali/<modo> alla radice, ma MultiSettings,
    // al cambio di configurazione (tendina Profilo, menu Configurazioni, UDP SwitchConfiguration), salva le chiavi
    // della radice nella configurazione vecchia e carica quelle della nuova: lo sblocco valeva per un solo profilo,
    // mentre il popup promette «It stays enabled». Una chiave semplice dentro [MultiSettings] (come UiLanguage) resta
    // per tutto il programma: reposition non la tocca (contiene «MultiSettings») e non e' un sottogruppo, quindi non
    // compare tra le configurazioni.
    inline QString settingsKey (QString const& mode) {return QStringLiteral ("MultiSettings/NbmModoSperimentale") + mode;}

    // modo di ripiego (all'avvio o quando l'operatore rimette il blocco sul modo in uso)
    inline QString fallbackMode () {return QStringLiteral ("FT8");}

    struct Unlocked
    {
      bool q65 {false};    // di serie spenti
      bool jt65 {false};
      bool jtty {false};   // voce 544
    };

    inline bool isLocked (QString const& mode, Unlocked const& u)
    {
      if (mode == QLatin1String ("Q65")) return !u.q65;
      if (mode == QLatin1String ("JT65")) return !u.jt65;
      if (mode == QLatin1String ("JTTY")) return !u.jtty;
      return false;
    }

    inline Unlocked withUnlocked (Unlocked u, QString const& mode, bool on = true)
    {
      if (mode == QLatin1String ("Q65")) u.q65 = on;
      if (mode == QLatin1String ("JT65")) u.jt65 = on;
      if (mode == QLatin1String ("JTTY")) u.jtty = on;
      return u;
    }

    // modo con cui si parte: quello salvato nel .ini, FT8 se e' un modo ancora bloccato (niente popup all'avvio)
    inline QString startupMode (QString const& saved, Unlocked const& u)
    {
      return isLocked (saved, u) ? fallbackMode () : saved;
    }

    // richiesta di cambio modo:
    //  Allow  = si cambia (modo libero, gia' sbloccato, gia' in uso, oppure prove automatiche);
    //  Ask    = l'ha chiesto l'operatore: popup con «Abilita comunque (sperimentale)» / «Annulla»;
    //  Refuse = l'ha chiesto un programma o un automatismo (UDP, pillola EME all'avvio, Q65 Pile-up dalle
    //           impostazioni): niente popup, solo la barra di stato.
    enum class Change {Allow, Ask, Refuse};
    inline Change change (QString const& target, QString const& current, Unlocked const& u, bool interactive,
                          bool bypass = false)
    {
      if (bypass || !isLocked (target, u) || target == current) return Change::Allow;
      return interactive ? Change::Ask : Change::Refuse;
    }

    // dopo le Impostazioni: il modo in uso e' stato bloccato di nuovo -> si torna a FT8
    inline bool mustLeave (QString const& current, Unlocked const& u) {return isLocked (current, u);}
  }
}
#endif
