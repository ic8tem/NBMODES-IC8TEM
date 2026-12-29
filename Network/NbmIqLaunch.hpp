// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 565, IC8TEM: «poi ho ancora sempre da inserire sdrplay, le extio, ic7610 per uso di map65 e
// qmap»): opzioni di avvio di MAP65 e QMAP, per aprirli da NBMODES gia' impostati.
//   --nbmodes-iq=PORTA  l'I/Q lo manda NBMODES a questa porta UDP: rete, 96 kHz, nessuno scarto di frequenza o di livello
//                       (NBMODES manda gia' la frequenza vera: un Fadd rimasto da Linrad la sposterebbe)
//   --nbmodes-source=NOME, --nbmodes-channels=1|2   (voce 813) il ricevitore che NBMODES sta usando e quante polarizzazioni
//                       manda: per il popup d'avvio (widgets/NbmIqSource.hpp)
//   --no-popup          (voce 813) senza il popup d'avvio, per le prove: vale l'ultima scelta
//   --nbmodes-qsy=NOME  (voce 820) MSKMAP: il NBMODES da spostare sulla frequenza cliccata (Network/NbmQsyLink.hpp)
//   --test-mode         file nelle cartelle di prova di Qt, come nbmodes.exe: le prove non toccano i dati veri
// Valgono solo per quell'avvio: nel .ini restano i valori dell'operatore (NbmIqOperatorSettings). Gli altri argomenti si
// ignorano, come prima.
#ifndef NBM_IQ_LAUNCH_HPP
#define NBM_IQ_LAUNCH_HPP

#include <QMap>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QVariant>

struct NbmIqLaunch
{
  int port {0};                 // 0 = avvio normale
  bool testMode {false};
  // IC8TEM-Claude (29/12, voce 813, IC8TEM: «sia in map65, sia in qmap deve partire un popup con la fonte scelta»): l'I/Q lo
  // manda NBMODES, o un ricevitore scelto nel popup (own). In tutti e due i casi arriva qui, a 96 kHz, nel formato di Linrad
  QString source;
  int channels {1};
  bool quiet {false};
  bool own {false};
  bool twoAntennas {false};     // MAP65: decodifica con le due polarizzazioni (Xpol), scelto nel popup
  bool crossed {false};         // MAP65: antenne a 45 gradi (XpolX)
  QString qsyServer;            // MSKMAP; vuoto = il NBMODES di serie

  bool active () const {return port > 0;}

  // per il titolo della finestra
  QString title () const
  {
    return own ? QString {"I/Q from %1"}.arg (source) : QString {"I/Q from NBMODES-IC8TEM, port %1"}.arg (port);
  }

  static NbmIqLaunch parse (int argc, char const * const * argv)
  {
    NbmIqLaunch launch;
    QString const iq {"--nbmodes-iq="}, source {"--nbmodes-source="}, qsy {"--nbmodes-qsy="};
    for (int i = 1; i < argc; ++i)
      {
        QString const argument {QString::fromLocal8Bit (argv[i])};
        if (argument == "--test-mode") launch.testMode = true;
        else if (argument == "--no-popup") launch.quiet = true;
        else if (argument.startsWith (source)) launch.source = argument.mid (source.size ()).left (80);
        else if (argument.startsWith (qsy)) launch.qsyServer = argument.mid (qsy.size ()).left (80);
        else if (argument == "--nbmodes-channels=2") launch.channels = 2;
        else if (argument.startsWith (iq))
          {
            bool ok {false};
            int const port = argument.mid (iq.size ()).toInt (&ok);
            if (ok && port > 0 && port <= 65535) launch.port = port;
          }
      }
    return launch;
  }

  // com'e' partito questo programma: lo scrive main (), lo leggono le finestre
  static NbmIqLaunch& current ()
  {
    static NbmIqLaunch launch;
    return launch;
  }
};

// Le voci del .ini che questo avvio non usa: si ricordano com'erano, anche quelle che mancavano, e si rimettono dopo ogni
// salvataggio. Cosi' chi apre poi il programma da solo ritrova le sue.
class NbmIqOperatorSettings
{
public:
  void remember (QSettings const& settings, QStringList const& keys)
  {
    for (auto const& key : keys) values_.insert (key, settings.value (key));
  }

  void putBack (QSettings& settings) const
  {
    for (auto value = values_.cbegin (); value != values_.cend (); ++value)
      {
        if (value.value ().isValid ()) settings.setValue (value.key (), value.value ());
        else settings.remove (value.key ());
      }
  }

private:
  QMap<QString, QVariant> values_;   // non valido = voce che nel .ini non c'era
};

#endif
