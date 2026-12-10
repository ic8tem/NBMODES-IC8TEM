// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 135: finestra del collaudo in aria RX/TX guidato (solo build NBMODES-COLLAUDO-ARIA).
// Una sola finestra non modale: passi a sinistra, a destra cosa fare, esito atteso, le misure del programma
// (aggiornate ogni 3 s) e Riuscito / Non riuscito / Salta. Righe INIZIO/FINE di ogni passo nel registro
// verboso; «Salva tutto» acceso mentre la finestra e' aperta; «Prepara zip» mette insieme rapporto, registro
// e ALL.TXT della sessione, WAV, ini senza credenziali, ADIF dei QSO del collaudo e dati del PC.
// Non manda comandi alla radio e non trasmette mai. Logica in NbmAirCheckup.hpp.
#ifndef NBM_AIR_CHECKUP_WINDOW_HPP
#define NBM_AIR_CHECKUP_WINDOW_HPP

#include <QString>
#include <functional>

class QSettings;
class QWidget;

namespace nbm
{
  // cio' che la finestra legge dalla finestra principale (niente puntatori a MainWindow: si prova da sola)
  struct AirCheckupHooks
  {
    QString version;                          // etichetta e versione del programma
    std::function<QString ()> header;         // nominativo, radio, modo, frequenza (per il rapporto)
    QString verboseDir;                       // cartella di NBMODES-verbose.log
    std::function<QString ()> logDir;         // cartella di ALL.TXT
    std::function<QString ()> saveDir;        // cartella dei WAV
    std::function<QString ()> adifPath;       // log ADIF in uso
    std::function<QString ()> iniPath;        // file delle impostazioni
    std::function<QString ()> saveMode;       // "none" / "decoded" / "all"
    std::function<void (QString const&)> setSaveMode;
  };

  class AirCheckup
  {
  public:
    // crea la finestra (nascosta); parent = finestra principale
    static AirCheckup * create (QSettings * settings, AirCheckupHooks hooks, QWidget * parent);
    virtual ~AirCheckup () = default;
    virtual QWidget * widget () = 0;
    virtual void open () = 0;
    // stato della radio (Configuration::transceiver_update): solo lettura
    virtual void rig (bool online, double freqHz, int mode, bool ptt, unsigned powerMw, unsigned swr100, unsigned alc) = 0;
    virtual void failure (QString const& why) = 0;
  };
}

#endif
