// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 310, IC8TEM: «comandi testuali», poi l'elenco dei parametri di YA-ROT: «--view-cfg: dove
// stanno le cose (cartella del programma e dei dati, file delle impostazioni, log giornalieri, errori, CALL3.TXT).
// Mostra anche il rotore configurato, i dati della stazione, se la prima configurazione è fatta e le porte seriali
// trovate»): il testo di --view-cfg. La voce 147 mostrava solo i percorsi principali, in inglese; qui si aggiungono le
// copie giornaliere del registro verboso, i rapporti di errore, CALL3.TXT, la radio configurata (al posto del rotore
// di YA-ROT), nominativo e locatore, il primo avvio e le porte COM, con le frasi in tr() per la traduzione.
// Funzione pura (legge il .ini in sola lettura e guarda se i file esistono, non crea niente) per la prova
// test_nbm_view_cfg; l'elenco delle porte lo passa chi chiama (main.cpp, con QSerialPortInfo).
#ifndef NBM_VIEW_CFG_HPP
#define NBM_VIEW_CFG_HPP

#include <QString>
#include <QStringList>

namespace nbm
{
  namespace viewcfg
  {
    struct Inputs
    {
      QString label;          // nome del programma da mostrare (NBM_APP_LABEL)
      QString version;        // per esempio 1.9.0
      QString instance;       // nome dell'applicazione, con « - <radio>» per le istanze con -r
      QString iniPath;        // file delle impostazioni dell'istanza
      QString dataDir;        // cartella dei dati (ALL.TXT, cty.dat, CALL3.TXT, registro verboso)
      QString tempDir;        // cartella temporanea dell'istanza (solo mentre il programma e' aperto)
      QString programDir;     // cartella dell'eseguibile
      QString configAsked;    // valore di --config, vuoto se non dato
      QStringList serialPorts;  // porte COM trovate (nomi), gia' lette da chi chiama
    };

    // righe del testo, nell'ordine in cui si mostrano
    QStringList lines (Inputs const&);
    // le righe unite con a capo
    QString text (Inputs const&);
  }
}

#endif
