// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 310, IC8TEM: «i comandi come ti ho scritto sopra mi servono per test se l'installatore è
// ok», poi «Sì, fallo» alla proposta di scriverli su file): su Windows nbmodes.exe non ha console (WinMain), quindi
// --version, --help e --view-cfg rispondevano solo con una finestra da leggere a occhio. Se l'uscita e' rediretta
// (nbmodes.exe --version > versione.txt, oppure | findstr, oppure uno script) il testo va li' e la finestra non si
// apre: la prova dell'installatore si puo' fare da uno script. Senza redirezione resta la finestra di sempre.
// Su file si scrive in UTF-8 (lo legge il Blocco note di Windows 7), su pipe nella codepage OEM, quella con cui
// cmd e PowerShell leggono di serie i programmi esterni. Solo API di Windows XP (GetStdHandle, GetFileType,
// WriteFile, WideCharToMultiByte). Prova: test_nbm_console_out.
#ifndef NBM_CONSOLE_OUT_HPP
#define NBM_CONSOLE_OUT_HPP

#include <QByteArray>
#include <QString>

namespace nbm
{
  namespace console
  {
    enum class Target {None, File, Pipe, Null};

    // dove porta una maniglia di Windows (HANDLE): file, pipe, NUL (> nul: si butta via) oppure nessuna redirezione
    // (console, maniglia nulla)
    Target targetOf (void * handle);
    // i byte da scrivere: a capo CR LF in fondo a ogni riga, UTF-8 su file, codepage OEM su pipe
    QByteArray encode (QString const& text, Target target);
    // scrive il testo sulla maniglia se e' rediretta. true = rediretta, quindi niente finestra, anche se il lettore
    // della pipe ha chiuso prima della fine («| head -5», «| Select-Object -First 3»): altrimenti in uno script si
    // aprirebbe una finestra modale senza nessuno davanti (revisione della voce 310). false = non rediretta.
    bool writeTo (void * handle, QString const& text);
    // come writeTo sull'uscita standard (errorStream = false) o di errore del processo; fuori da Windows: false
    bool writeIfRedirected (QString const& text, bool errorStream = false);
  }
}

#endif
