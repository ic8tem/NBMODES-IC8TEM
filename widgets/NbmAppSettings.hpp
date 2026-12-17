#ifndef NBM_APP_SETTINGS_HPP
#define NBM_APP_SETTINGS_HPP

// IC8TEM-Claude (17/12, voce 461 secondo giro): impostazioni del programma per chi non ha il QSettings della finestra
// principale (display MS, finestra della banda larga). NBMODES non imposta l'organizzazione dell'applicazione, e su
// Windows un QSettings {} senza organizzazione non legge e non scrive niente (stato AccessError, nessuna chiave nel
// registro): le scelte del display MS e della banda larga si perdevano a ogni riavvio, e «S Limit» del display non
// arrivava mai al motore (che lo legge dall'.ini). Qui si apre lo stesso file .ini di MultiSettings, che il programma
// registra all'avvio; i test che non usano MultiSettings restano su QSettings {} (con la loro organizzazione e il loro
// percorso). Due QSettings sullo stesso file nello stesso processo condividono i dati: niente valori persi fra i due.

#include <memory>

#include <QSettings>
#include <QString>

namespace nbm
{
  // file .ini aperto da MultiSettings; vuoto finche' MultiSettings non c'e' (test)
  inline QString& appSettingsFile ()
  {
    static QString file;
    return file;
  }

  inline std::unique_ptr<QSettings> appSettings ()
  {
    auto const& file = appSettingsFile ();
    if (file.isEmpty ()) return std::make_unique<QSettings> ();
    return std::make_unique<QSettings> (file, QSettings::IniFormat);
  }
}

#endif
