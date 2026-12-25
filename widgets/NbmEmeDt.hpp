// NBMODES-IC8TEM - segnali arrivati dalla Luna, riconosciuti dal DT (GPLv3)
// IC8TEM-Claude (25/12, voce 787, IC8TEM: «per il DT potremmo non mettere avviso. al massimo possiamo scrivere EME? se il DT è
// lungo»): fino alla 1.15 (voce 192) una decodifica aiutata col DT lontano dai 2,5 s della Luna prendeva «DT?». Ma con le
// preimpostazioni EME si lavora anche in tropo, dove il DT vicino a zero e' giusto (DK5EW, QSO Q65 in 2 m: tutte le righe
// segnate). Ora nessun avviso: solo «EME» accanto alle righe col ritardo della Luna. Funzioni pure: test_nbm_eme_dt.
#ifndef NBM_EME_DT_HPP
#define NBM_EME_DT_HPP

#include <QString>

#include <cmath>

namespace nbm
{
  namespace emedt
  {
    // ritardo Terra-Luna-Terra (2,4-2,7 s secondo la distanza della Luna) e quanto ci si puo' scostare: orologi a
    // +-0,5 s e scatti del DT del decoder non bastano a uscire dalla finestra
    constexpr double expectedDt {2.5};
    constexpr double tolerance {1.2};

    // vale solo in Q65 e JT65 con le funzioni VHF e «Decode after EME delay» (cioe' quando si lavora in EME)
    inline bool active (QString const& mode, bool vhfFeatures, bool emeDelay)
    {
      return (mode == QLatin1String ("Q65") || mode == QLatin1String ("JT65")) && vhfFeatures && emeDelay;
    }

    // IC8TEM-Claude (22/12, voce 558, DK5EW): con le funzioni VHF il JT65 scrive a ogni periodo anche il solo
    // sincronismo trovato, senza messaggio («1747 -30  4.9 1606 ##», come WSJT-X e MSHV). La riga resta a video ma
    // non e' una decodifica: non va nel conto ne' nel DT medio (la foto di DK5EW mostrava «1 Decodes · DT Ø +4.90»)
    inline bool syncOnly (QString const& mode, QString const& message)
    {
      return mode == QLatin1String ("JT65") && message.trimmed ().isEmpty ();
    }

    inline bool moonDelay (bool emeActive, double dt)
    {
      return emeActive && std::isfinite (dt) && std::fabs (dt - expectedDt) <= tolerance;
    }
  }
}

#endif
