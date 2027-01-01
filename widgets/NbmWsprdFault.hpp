// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (31/12, voce 928, IC8TEM: «Resta aperto»): decoder WSPR (nbmodes-wsprd) guasto o mancante. Prima un messaggio e
// NBMODES si chiudeva, anche per un solo periodo andato male. Ora ferma TX e beacon, avvisa una volta e riprova al periodo dopo.
// Regole pure (test_nbm_wsprd_fault); i collegamenti in widgets/mainwindow_v928.cpp. Il decoder principale non passa di qui.
#ifndef NBM_WSPRD_FAULT_HPP
#define NBM_WSPRD_FAULT_HPP

#include "NbmDecoderMissing.hpp"

namespace nbm
{
  namespace wsprdfault
  {
    enum class Outcome
    {
      Fine,        // decodifica finita
      FineButExit, // righe gia' arrivate tutte, poi uscito male: solo nel registro
      Failed
    };

    // finished: ha scritto <DecodeFinished>. Uscito con 0 ma senza scriverlo non ha decodificato: prima la decodifica restava
    // «in corso» per sempre, in ogni modo
    inline Outcome outcome (bool finished, int exitCode, bool crashed)
    {
      if (!finished) return Outcome::Failed;
      return exitCode || crashed ? Outcome::FineButExit : Outcome::Fine;
    }

    // Una serie di guasti: TX ferma e avviso solo al primo. Se intanto l'operatore riaccende il beacon sa gia' che il decoder non
    // va: non glielo si spegne a ogni periodo
    class Series
    {
    public:
      bool failed () {return 1 == ++count_;}   // vero = il primo
      bool worked () {bool const was = count_ > 0; count_ = 0; return was;}   // vero = era guasto
      int count () const {return count_;}
    private:
      int count_ {0};
    };
  }
}

#endif
