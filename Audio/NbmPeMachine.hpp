// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (17/12, voce 461): architettura di una DLL Windows (campo Machine dell'intestazione PE), per rifiutare
// con un messaggio chiaro le DLL ExtIO che l'eseguibile non puo' caricare. Prima il controllo stava in NbmSdrExtIo.cpp e
// rifiutava sempre le DLL a 32 bit, anche nella build a 32 bit, dove sono le sole caricabili.
#ifndef NBM_PE_MACHINE_HPP
#define NBM_PE_MACHINE_HPP

#include <QByteArray>
#include <QtGlobal>
#include <cstring>

namespace nbm
{
  quint16 constexpr PeMachineI386 = 0x14c;
  quint16 constexpr PeMachineAmd64 = 0x8664;

  // campo Machine dall'inizio del file (bastano i primi 4 KB); 0 se non e' un'intestazione PE leggibile
  inline quint16 peMachine (QByteArray const& head)
  {
    if (head.size () <= 0x40) return 0;
    quint32 pe = 0;
    std::memcpy (&pe, head.constData () + 0x3c, 4);
    if (pe > quint32 (head.size ()) - 6) return 0;   // senza somme: un pe vicino a 2^32 non deve tornare piccolo
    if (std::memcmp (head.constData () + pe, "PE\0\0", 4) != 0) return 0;
    quint16 machine = 0;
    std::memcpy (&machine, head.constData () + pe + 4, 2);
    return machine;
  }

  // Machine di questo eseguibile: una DLL si carica solo se e' uguale; 0 fuori da Windows
  constexpr quint16 peMachineOfThisBuild ()
  {
#if defined (_WIN64)
    return PeMachineAmd64;
#elif defined (_WIN32)
    return PeMachineI386;
#else
    return 0;
#endif
  }
}

#endif
