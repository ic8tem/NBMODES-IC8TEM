// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM: credenziali solo nel portachiavi del sistema (regola del progetto), mai nel
// file delle impostazioni. Windows: Gestione credenziali (CredWrite/CredRead); macOS: comando
// "security" (Portachiavi); Linux: "secret-tool" (libsecret). Se il portachiavi non c'e',
// available() e' falso e la credenziale vale solo per la sessione.
#ifndef NBM_KEYCHAIN_HPP
#define NBM_KEYCHAIN_HPP

#include <QString>

namespace nbm
{
  namespace keychain
  {
    bool available ();
    // service = "NBMODES-IC8TEM/<uso>", account = nominativo o nome utente
    bool store (QString const& service, QString const& account, QString const& secret);
    QString load (QString const& service, QString const& account);   // vuoto se non c'e'
    bool remove (QString const& service, QString const& account);
  }
}

#endif
