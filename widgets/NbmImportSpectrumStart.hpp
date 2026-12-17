#ifndef NBM_IMPORT_SPECTRUM_START_HPP_
#define NBM_IMPORT_SPECTRUM_START_HPP_

#include <QString>
#include <QVariant>
#include <QVariantMap>

// IC8TEM-Claude (17/12, voce 483, IU8MHG; sessione generale: «se il file porta StartFreq sopra 0, importalo pure, ma
// scrivi nel riepilogo dell'import che lo spettro e la decodifica partono da quella frequenza»). Gianni aveva importato
// WideGraph/StartFreq=500 dal suo WSJT-X.ini senza saperlo: lo spettro e il decodificatore (nfa) partivano da 500 Hz.
// Qui solo il conto: chi importa scrive l'avviso
namespace nbm
{
  namespace importSpectrum
  {
    inline QString key () {return QStringLiteral ("WideGraph/StartFreq");}

    // partenza dello spettro (Hz) portata dai valori importati, 0 se non c'e', non e' un numero o e' 0
    inline int startHz (QVariantMap const& values)
    {
      auto const v = values.value (key ());
      if (!v.isValid ()) return 0;
      bool ok = false;
      int const hz = v.toString ().trimmed ().toInt (&ok);
      return ok && hz > 0 ? hz : 0;
    }
  }
}

#endif
