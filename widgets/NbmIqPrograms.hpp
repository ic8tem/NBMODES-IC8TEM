// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_IQ_PROGRAMS_HPP
#define NBM_IQ_PROGRAMS_HPP
// IC8TEM-Claude (22/12, voci 639-641, revisione della voce 565): MAP65 e QMAP su questo PC visti da NBMODES. Di chi e' la porta
// UDP su cui aspettano l'I/Q, se un MAP65 e' gia' aperto, e come avviarli senza lasciargli la porta della radio e il registro.
// Provato in tests/unit/common/test_nbm_iq_programs.cpp.
#include <QString>
#include <QStringList>

namespace nbm
{
  namespace iqprograms
  {
    // porta UDP di questo PC occupata, da chiunque
    bool portBusy (int port);

    // porta UDP aperta da uno di quei programmi (nome del file senza cartella e senza .exe, maiuscole e minuscole uguali).
    // Dove non si puo' sapere di chi e' (Linux, Mac) vale portBusy
    bool portOwnedBy (int port, QStringList const& programs);

    // un MAP65 e' gia' aperto su questo PC, su qualunque porta. Solo Windows: il suo blocco di memoria (map65/mainwindow.cpp)
    // esiste finche' vive. Altrove falso: li' ogni copia ha il suo. Il nome si cambia solo nelle prove
    bool map65Running (wchar_t const * mapping = L"MAP65_STDOUT_MAPPING");

    // voce 813: MAP65 o QMAP e' fermo alla finestra della fonte: non ha ancora ne' porta ne' blocco di memoria, ma c'e'. Il file
    // lo tiene lui (widgets/NbmIqSource.cpp) finche' non apre la finestra principale
    QString startingFile (bool qmap);
    bool starting (bool qmap);
    QString startingFile (char const * program);   // voce 820: per nome, "mskmap"
    bool starting (char const * program);

    // avvia un programma che resta aperto anche dopo NBMODES, senza lasciargli le porte seriali e i file aperti di NBMODES
    bool launch (QString const& program, QStringList const& args);
  }
}

#endif
