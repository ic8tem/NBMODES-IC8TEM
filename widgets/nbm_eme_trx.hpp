// NBMODES-IC8TEM - temperatura di rumore di sistema (K) per banda per la Dgrd dell'EME (GPLv3)
// IC8TEM-Claude (22/12, voce 558): valori di serie e chiave in un posto solo per la finestra Dati astronomici e per il
// menu. Prima la finestra del menu proponeva 80 K dappertutto e il calcolo usava 60 K a 432 MHz e 40 K a 1296 MHz.
#ifndef NBM_EME_TRX_HPP
#define NBM_EME_TRX_HPP

#include <QSettings>
#include <QString>

namespace nbm
{
  namespace emetrx
  {
    inline QString key (QString const& band) {return QStringLiteral ("NBM/EME/Trx/") + band;}

    // 80 K come WSJT-X e MSHV; piu' bassa a 70 e 23 cm, dove il cielo e i preamplificatori sono piu' quieti
    inline double defaultK (QString const& band)
    {
      if (band == QLatin1String ("432")) return 60.0;
      if (band == QLatin1String ("1296")) return 40.0;
      return 80.0;
    }

    // il QSettings deve stare alla radice (nessun beginGroup aperto)
    inline double value (QSettings const * s, QString const& band)
    {
      return s ? s->value (key (band), defaultK (band)).toDouble () : defaultK (band);
    }
  }
}

#endif
