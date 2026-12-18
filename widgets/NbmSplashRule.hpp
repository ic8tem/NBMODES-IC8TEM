#ifndef NBM_SPLASH_RULE_HPP___
#define NBM_SPLASH_RULE_HPP___

// IC8TEM-Claude (17/12, voce 489, decisione di IC8TEM riferita dalla sessione generale): dopo «Non mostrare più» la
// schermata d'avvio ricompare «una volta a ogni versione» nuova e poi si rispegne con la casella. Al posto della
// chiave fissa Splash_v1.7 (WSJT-X) si salva in [MultiSettings] la versione per cui e' stata spenta
// (NbmSplashOffForVersion) e si mostra solo se la versione e' cambiata. Il vecchio Splash_v1.7=false diventa
// OffForVersion=1.10.0 (l'ultima versione con la chiave vecchia): la 1.11.0 la mostra una volta, poi basta la casella.
// Decisioni pure, provate in tests/unit/common/test_nbm_splash_checkbox.cpp.

#include <QString>
#include <QStringList>

namespace nbm
{
  namespace splash
  {
    // chiavi nel gruppo comune di MultiSettings (MultiSettings::common_value). Senza «/»: un sottogruppo in
    // [MultiSettings] (Splash\OffForVersion) sarebbe letto da childGroups () come una configurazione «Splash» nel menu
    // Configurazioni (revisione avversaria della voce 489)
    inline QString offForVersionKey () {return QStringLiteral ("NbmSplashOffForVersion");}
    inline QString legacyKey () {return QStringLiteral ("Splash_v1.7");}
    // versione assegnata a chi l'aveva spenta con la chiave vecchia
    inline QString legacyOffVersion () {return QStringLiteral ("1.10.0");}

    // Versione per cui la schermata risulta spenta, dopo il passaggio dalla chiave vecchia.
    //  offFor: valore di NbmSplashOffForVersion (vuoto se manca)
    //  legacyPresent, legacyShow: se Splash_v1.7 c'e' e il suo valore (false = spenta con la casella)
    // Un OffForVersion gia' scritto vince sempre sulla chiave vecchia.
    inline QString migratedOffVersion (QString const& offFor, bool legacyPresent, bool legacyShow)
    {
      auto const v = offFor.trimmed ();
      if (!v.isEmpty ()) return v;
      if (legacyPresent && !legacyShow) return legacyOffVersion ();
      return QString {};
    }

    // Si mostra se non e' mai stata spenta o se e' stata spenta per un'altra versione.
    inline bool shouldShow (QString const& offForVersion, QString const& currentVersion)
    {
      auto const off = offForVersion.trimmed ();
      return off.isEmpty () || off != currentVersion.trimmed ();
    }

    // IC8TEM-Claude (18/12, voce 491, IC8TEM: i pezzi «per dopo la 1.11.0» si fanno ora): Aiuto › «Show the start
    // screen again» toglie queste chiavi dal gruppo comune di MultiSettings; senza nessuna delle due
    // migratedOffVersion da' vuoto e shouldShow vero, cioe' la schermata ricompare al prossimo avvio. Anche la chiave
    // vecchia, nel caso (raro) che main.cpp non l'abbia ancora convertita.
    inline QStringList keysToShowAgain () {return {offForVersionKey (), legacyKey ()};}
    // la schermata e' spenta adesso? (per il messaggio dopo la voce del menu)
    inline bool isOffNow (QString const& offFor, bool legacyPresent, bool legacyShow, QString const& currentVersion)
    {
      return !shouldShow (migratedOffVersion (offFor, legacyPresent, legacyShow), currentVersion);
    }
  }
}

#endif
