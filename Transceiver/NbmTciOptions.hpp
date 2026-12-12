// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 254, IC8TEM: «da 250 a 255», JTDX 2.2.160 rc4): ritardo dell'audio TX TCI scritto dalle
// Impostazioni (Radio) e letto dal thread della radio all'avvio dell'audio.
// - txBufferMs: «tx_stream_audio_buffering» in ms (0 = non si manda, vale quello del programma SDR).
// IC8TEM-Claude (12/12, IC8TEM: «Rimasti JTDX», JTDX 2.2.160 rc8 «TCI a 12000 Hz»): audio TCI a 12000 Hz, scelta delle
// Impostazioni, spenta di serie. Il decoder lavora a 12000 Hz: chiedendo il flusso a 12000 il PC vecchio non deve
// ricevere e filtrare 48000 campioni al secondo (4 volte meno dati sulla rete e niente filtro di decimazione).
// La prima prova (11/12) era stata tolta: il generatore TX del TCI e' scritto per 48000 Hz in molti punti (simboli,
// rampe, onda SuperFox precalcolata, CW ID, JTTY) e a 12000 la TX usciva 4 volte piu' lenta. Ora il generatore resta
// a 48000 e si manda un campione ogni 4: i toni FT8/FT4/Q65/CW/JTTY stanno sotto i 6000 Hz (meta' di 12000), quindi
// l'onda campionata a 12000 e' la stessa, senza toccare rampe e tempi.
// Limiti noti (revisione 12/12): senza filtro anti-alias un tono oltre 6000 Hz (solo Q65 largo, es. Q65-15E con TX alta)
// ricadrebbe in banda, e il rumore aggiunto della funzione di prova («Test frame») esce 6 dB piu' forte. Con l'opzione
// spenta (di serie) nulla cambia.
// La frequenza vera si legge dall'intestazione di ogni pacchetto (RX e TX_CHRONO): se il programma SDR non accetta
// «audio_samplerate:12000» e resta a 48000, NBMODES lavora come prima.
#pragma once

#include <QtGlobal>
#include <atomic>

namespace nbm
{
  namespace tciopt
  {
    inline std::atomic<int> txBufferMs {0};
    inline std::atomic<bool> audio12k {false};
    // vero se all'SDR e' stato chiesto 12000 e non ancora riportato a 48000. Si salva in NBM/TciAudio12kSent
    // (Configuration), cosi' anche dopo una chiusura brusca il primo avvio dell'audio riporta l'SDR a 48000.
    // Revisione della sessione generale (12/12): la spunta vale al riavvio, e prima il 48000 non partiva mai, quindi
    // ExpertSDR (che tiene la frequenza) restava a 12000 anche con l'opzione spenta.
    inline std::atomic<bool> sent12k {false};

    // frequenza da chiedere con «audio_samplerate» all'avvio dell'audio: 12000 se scelto, 48000 per riportare
    // indietro un SDR lasciato a 12000, 0 = non mandare niente (chi non ha mai usato l'opzione non vede comandi nuovi)
    inline unsigned rateOnStart (std::atomic<bool>& sent, bool want12k)
    {
      unsigned const r = want12k ? 12000u : (sent ? 48000u : 0u);
      if (r) sent = r == 12000u;
      return r;
    }

    // alla chiusura normale della radio l'SDR torna a 48000 (pulito anche se il server TCI e' condiviso con JTDX).
    // Revisione 2 (12/12): solo se l'audio TCI era partito in questa connessione; col TCI usato solo per il CAT
    // (audio dalla scheda o da un VAC) 12000 non e' mai partito e non si manda niente: il segno resta per il primo
    // avvio vero dell'audio.
    inline unsigned rateOnStop (std::atomic<bool>& sent, bool audioStarted)
    {
      if (!sent || !audioStarted) return 0u;
      sent = false;
      return 48000u;
    }

    // lettura del segno salvato (NBM/TciAudio12kSent) UNA volta per sessione, prima del thread della radio.
    // Revisione 2 (12/12): initialize_models gira anche a ogni apertura e Annulla delle Impostazioni, e rileggendo la
    // chiave (vera per tutta la sessione) riarmava il segno: il 48000 ripartiva a ogni riapertura della radio.
    inline bool loadSentOnce (bool& loaded, std::atomic<bool>& sent, bool want12k, bool savedKey)
    {
      if (loaded) return false;
      loaded = true;
      sent = want12k || savedKey;
      return true;
    }

    // quante volte 48000 sta nella frequenza del flusso: 4 a 12000, 1 a 48000, 0 per le altre (si lascia com'era)
    inline unsigned factorFor (quint32 rate)
    {
      return rate == 12000u ? 4u : (rate == 48000u ? 1u : 0u);
    }

    // da un'onda mono a 48000 Hz (factor * outFrames campioni) all'uscita a 12000 (o 48000) con 1 o 2 canali
    inline void decimate (float const * mono48, qint64 outFrames, unsigned factor, quint32 channels, float * out)
    {
      for (qint64 i = 0; i < outFrames; ++i)
        {
          float const v = mono48[i * factor];
          for (quint32 c = 0; c < channels; ++c) *out++ = v;
        }
    }
  }
}
