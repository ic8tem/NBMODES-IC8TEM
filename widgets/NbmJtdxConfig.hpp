// NBMODES-IC8TEM - copia della configurazione di JTDX per «JTDX in parallelo» (GPLv3)
// IC8TEM-Claude (7/12, voce 28 «V1 impostazioni che non perdono le chiavi che non conoscono»): la parte pura di
// JtdxCompanion::prepareConfig, perche' una prova (test_nbm_settings_keep_keys) confermi che ogni riga che NBMODES
// non conosce passa tale e quale; si tolgono solo CAT, PTT, UDP, PSKReporter e uscita audio nella sezione
// [Configuration], e si aggiungono le quattro righe di sicurezza.
#ifndef NBM_JTDX_CONFIG_HPP
#define NBM_JTDX_CONFIG_HPP

#include <QString>
#include <QStringList>

namespace nbm
{
  inline QStringList jtdxSafeConfig (QStringList const& lines)
  {
    static QStringList const drop {QStringLiteral ("Rig"), QStringLiteral ("PTTMethod"), QStringLiteral ("PTTport"),
        QStringLiteral ("CATSerialPort"), QStringLiteral ("CATNetworkPort"), QStringLiteral ("UDPServerPort"),
        QStringLiteral ("PSKReporter"), QStringLiteral ("MonitorOFF"), QStringLiteral ("SoundOutName")};
    QStringList out;
    bool inConf = false, written = false;
    auto writeOverrides = [&] {
      out << QStringLiteral ("Rig=None") << QStringLiteral ("UDPServerPort=0") << QStringLiteral ("PSKReporter=false")
          << QStringLiteral ("MonitorOFF=false");
      written = true;
    };
    for (auto const& l : lines)
      {
        if (l.startsWith ('['))
          {
            if (inConf && !written) writeOverrides ();
            inConf = l.trimmed () == QStringLiteral ("[Configuration]");
            out << l;
            continue;
          }
        if (inConf)
          {
            auto const key = l.section ('=', 0, 0).trimmed ();
            if (drop.contains (key)) continue;
          }
        out << l;
      }
    if (inConf && !written) writeOverrides ();
    if (!written)
      {
        out << QStringLiteral ("[Configuration]");
        writeOverrides ();
      }
    return out;
  }
}

#endif
