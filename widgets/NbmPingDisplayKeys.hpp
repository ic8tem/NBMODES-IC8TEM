#ifndef NBM_PING_DISPLAY_KEYS_HPP
#define NBM_PING_DISPLAY_KEYS_HPP

// IC8TEM-Claude (18/12, voce 491, IC8TEM: i pezzi «per dopo la 1.11.0» si fanno ora; nota della 461, secondo giro):
// il display MS del secondo canale SDR leggeva e scriveva le chiavi del primo (NBM/PingDisplay/...): spostando tono,
// contrasto, livello, velocita', inizio e larghezza del secondo cambiavano quelli salvati del primo. Ora il secondo ha
// il suo gruppo NBM/PingDisplay2. Al primo avvio con il gruppo nuovo si copiano una volta i valori del primo, cosi'
// chi li aveva regolati li ritrova uguali (decisione: «se ci sono valori vecchi, al primo avvio copia quelli del
// primo»). «S Limit» resta comune (chiave del motore MSHV, uno solo per i due canali: nbm::mshvset::sLimitKey).
// Funzioni pure, provate in tests/unit/common/test_nbm_ping_display.cpp (second_channel_has_own_keys).

#include <QSet>
#include <QString>
#include <QStringList>

namespace nbm
{
  namespace pingkeys
  {
    enum class Channel {First, Second};

    inline QString group (Channel c)
    {
      return c == Channel::Second ? QStringLiteral ("NBM/PingDisplay2") : QStringLiteral ("NBM/PingDisplay");
    }

    inline QString key (Channel c, QString const& name) {return group (c) + QLatin1Char {'/'} + name;}

    // chiave (dentro NBM/PingDisplay2) che dice che la copia dal primo e' gia' stata fatta
    inline QString copiedMarker () {return QStringLiteral ("CopiedFromFirst");}

    // Chiavi (relative al gruppo) da copiare dal primo display al secondo.
    //  firstKeys: chiavi del gruppo NBM/PingDisplay; secondKeys: quelle gia' nel gruppo NBM/PingDisplay2
    // Una volta sola (marcatore); una chiave che il secondo ha gia' non si tocca.
    inline QStringList keysToCopy (QStringList const& firstKeys, QStringList const& secondKeys)
    {
      if (secondKeys.contains (copiedMarker ())) return {};
      QSet<QString> const have {secondKeys.cbegin (), secondKeys.cend ()};
      QStringList out;
      for (auto const& k : firstKeys)
        if (!have.contains (k) && k != copiedMarker ()) out << k;
      return out;
    }
  }
}

#endif
