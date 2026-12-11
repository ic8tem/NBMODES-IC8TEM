// NBMODES-IC8TEM - controllo della stazione (GPLv3)
// IC8TEM-Claude (10/12, voce 211): raccolta dei dati e finestra del «Controllo della stazione». Idea da
// Shack-Doctor di KF0OZX (github.com/BlueKF0OZX/Shack-Doctor), codice scritto da zero. Le decisioni sono in
// NbmStationCheckLogic.hpp. Tutto qui legge soltanto: niente porte aperte, niente programmi chiusi, nessuna
// impostazione scritta. L'unico file che si scrive e' l'impronta di riferimento (nbm-station-reference.ini nella
// cartella dati dell'istanza), alla prima chiusura regolare o col pulsante apposito. Costo nullo se non si apre.
#ifndef NBM_STATION_CHECK_HPP
#define NBM_STATION_CHECK_HPP

#include <QString>
#include <functional>
#include "NbmStationCheckLogic.hpp"

class QSettings;
class QWidget;

namespace nbm
{
  namespace station
  {
    struct Context
    {
      QString appName;                    // nome dell'applicazione di questa istanza («NBMODES-IC8TEM - prova-b - test»)
      QString iniPath;                    // vuoto = <ConfigLocation>/<appName>.ini
      QString dataDir;                    // vuoto = AppLocalDataLocation
      int catPortType {-1};               // da Configuration (programma aperto), -1 = non noto (--check)
      bool inApp {false};                 // false = avviato con --check
      std::function<bool (double *)> ntp; // scarto NTP misurato da NBMODES (solo programma aperto)
      std::function<void (QString const&)> log;   // riga nel registro verboso (solo programma aperto)
      QSettings const * settings {nullptr};       // programma aperto: le sue impostazioni (mai un secondo QSettings)
      std::function<bool ()> busy;                // programma aperto: true = sta trasmettendo, niente raccolta
    };

    QString iniPathFor (QString const& appName);
    Fields readFields (QString const& iniPath, bool * found);   // solo le chiavi ammesse
    Fields readFields (QSettings const& settings);
    Fields currentFields (Context const& ctx, bool * found);    // di questa istanza (ctx.settings se c'e')
    Inputs collect (Context const& ctx);

    QString referencePath (Context const& ctx);
    // un'impronta per configurazione (MultiSettings/CurrentName): passare da «HF» a «QO-100» non e' un cambiamento
    bool loadReference (Context const& ctx, QString const& config, Fields * fields, QString * when);
    bool saveReference (Context const& ctx, Fields const& fields);
    // alla chiusura regolare: salva l'impronta solo se per questa configurazione non c'e' ancora (la prima sessione
    // chiusa bene)
    bool saveReferenceIfMissing (Context const& ctx);

    // finestra del controllo: col programma aperto non modale (una sola), con --check modale
    void showWindow (QWidget * parent, Context const& ctx);
  }
}

#endif
