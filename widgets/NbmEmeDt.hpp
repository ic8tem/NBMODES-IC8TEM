// NBMODES-IC8TEM - DT sospetto in EME (GPLv3)
// IC8TEM-Claude (10/12, voce 192 = proposta Q12 di studi/PROPOSTE-Q65.md, IC8TEM: «Q12 mi interessa (Q12 lo estendi
// anche al JT65)»): il Primer Q65 per l'EME a microonde (p.13) mostra una decodifica nata da un falso picco della
// curva rossa: il DT era sbagliato, mentre un segnale EME vero arriva con ~2,5 s di ritardo. Una decodifica aiutata
// (a priori del Q65 «q1».. «q4», del JT65 «a..», Deep Search del JT65 «d..») con un DT lontano da quel ritardo e'
// quindi da guardare con attenzione: si segna con «DT?» e non si nasconde mai. Funzioni pure: test_nbm_eme_dt.
#ifndef NBM_EME_DT_HPP
#define NBM_EME_DT_HPP

#include <QRegularExpression>
#include <QString>

#include <cmath>

namespace nbm
{
  namespace emedt
  {
    // ritardo Terra-Luna-Terra (2,4-2,7 s secondo la distanza della Luna) e quanto ci si puo' scostare prima di
    // chiamarlo sospetto: orologi a +-0,5 s e scatti del DT del decoder non bastano a uscire dalla finestra
    constexpr double expectedDt {2.5};
    constexpr double tolerance {1.2};

    // vale solo in Q65 e JT65 con le funzioni VHF e «Decode after EME delay» (cioe' quando si lavora in EME)
    inline bool active (QString const& mode, bool vhfFeatures, bool emeDelay)
    {
      return (mode == QLatin1String ("Q65") || mode == QLatin1String ("JT65")) && vhfFeatures && emeDelay;
    }

    // la riga del decoder ha una marca di decodifica aiutata: Q65 «q1»..«q4» (anche con media e «#»), JT65 «a1»..
    // (AP) e «d..» (Deep Search); «q0» e «f» (decodifica senza aiuti) non contano
    inline bool assisted (QString const& rawLine)
    {
      static QRegularExpression const re {R"((?:^|\s)(?:a[1-9][0-9*]?|q[1-9][0-9*]?#?|d[0-9*][0-9*]?)(?=\s|$))"};
      return re.match (rawLine).hasMatch ();
    }

    // IC8TEM-Claude (22/12, voce 558, DK5EW): con le funzioni VHF il JT65 scrive a ogni periodo anche il solo
    // sincronismo trovato, senza messaggio («1747 -30  4.9 1606 ##», come WSJT-X e MSHV). La riga resta a video ma
    // non e' una decodifica: non va nel conto ne' nel DT medio (la foto di DK5EW mostrava «1 Decodes · DT Ø +4.90»)
    inline bool syncOnly (QString const& mode, QString const& message)
    {
      return mode == QLatin1String ("JT65") && message.trimmed ().isEmpty ();
    }

    inline bool suspicious (bool emeActive, QString const& rawLine, double dt)
    {
      return emeActive && std::isfinite (dt) && std::fabs (dt - expectedDt) > tolerance && assisted (rawLine);
    }
  }
}

#endif
