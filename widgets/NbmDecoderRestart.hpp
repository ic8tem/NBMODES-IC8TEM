// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (18/12, voce 496, IC8TEM: «Riavvio da solo»): il decoder (nbmodes-decoder / jt9) che si chiude da solo
// dopo l'avvio. Prima: messaggio «Subprocess failed» e chiusura di NBMODES (decodifica ferma finche' l'operatore non
// riapriva il programma). Ora NBMODES lo riavvia subito, scrive una riga nel registro verboso e salva il WAV del periodo
// per l'assistenza; l'avviso all'operatore compare solo se succede 3 volte in 10 minuti.
// Qui la decisione, pura (test_nbm_decoder_restart); i collegamenti con la finestra in widgets/mainwindow_v496.cpp.
#ifndef NBM_DECODER_RESTART_HPP
#define NBM_DECODER_RESTART_HPP

#include <QRegularExpression>
#include <QStringList>
#include <QtGlobal>
#include <QVector>

namespace nbm
{
  namespace decrestart
  {
    static constexpr qint64 kWindowMs = 600000;   // 10 minuti
    static constexpr int kWarnCount = 3;          // avviso dalla terza uscita nella finestra
    static constexpr int kKeepWavs = 5;           // WAV per l'assistenza tenuti nella cartella (gli ultimi)

    struct State
    {
      QVector<qint64> times;    // ore (orologio monotono, ms) delle uscite negli ultimi 10 minuti
      qint64 lastWarnMs {-1};   // ora dell'ultimo avviso (-1 = mai)
    };

    struct Decision
    {
      bool restart {false};   // riavviare il decoder (sempre, salvo chiusura del programma in corso)
      bool warn {false};      // mostrare l'avviso all'operatore
      bool saveWav {false};   // salvare il WAV del periodo per l'assistenza
      int inWindow {0};       // uscite negli ultimi 10 minuti, questa compresa
      int delayMs {0};        // attesa prima del riavvio (freno se esce di continuo, revisione)
    };

    // una uscita del decoder all'ora nowMs (orologio monotono). closing: il programma si sta chiudendo (niente).
    // L'avviso esce alla terza uscita in 10 minuti e poi non piu' di una volta ogni 10 minuti, anche se il decoder
    // continua a uscire a ogni periodo (il riavvio continua comunque: la decodifica non si ferma mai da sola).
    inline Decision onExit (State& s, qint64 nowMs, bool closing)
    {
      Decision d;
      if (closing) return d;
      // tolte le uscite piu' vecchie di 10 minuti; un orologio che torna indietro (non dovrebbe: e' monotono) azzera
      QVector<qint64> kept;
      for (auto t : s.times)
        if (t <= nowMs && nowMs - t < kWindowMs) kept << t;
      kept << nowMs;
      s.times = kept;
      d.inWindow = kept.size ();
      d.restart = true;
      // revisione: freno. Un decoder che esce di continuo (es. subito dopo l'avvio) non si rilancia a raffica: sui PC
      // lenti ogni avvio costa processo, piani FFTW e memoria. Uscite nell'ultimo minuto: 1-2 subito, 3 dopo 5 s,
      // 4 dopo 15 s, da 5 in su dopo 60 s
      int lastMinute = 0;
      for (auto t : kept)
        if (nowMs - t < 60000) ++lastMinute;
      d.delayMs = lastMinute <= 2 ? 0 : lastMinute == 3 ? 5000 : lastMinute == 4 ? 15000 : 60000;
      if (d.inWindow >= kWarnCount
          && (s.lastWarnMs < 0 || s.lastWarnMs > nowMs || nowMs - s.lastWarnMs >= kWindowMs))
        {
          d.warn = true;
          s.lastWarnMs = nowMs;
        }
      d.saveWav = true;   // i piu' vecchi si cancellano dopo (wavsToDelete)
      return d;
    }

    // sessione generale (18/12): se il decoder si chiude spesso i WAV sul Desktop si accumulano. Si tengono gli ultimi
    // kKeepWavs; fra i nomi della cartella contano solo quelli scritti da NBMODES (NBMODES-decoder-aaaammgg-hhmmssZ.wav,
    // l'ora nel nome li mette in ordine), ogni altro file resta. Restituisce i nomi da cancellare, i piu' vecchi
    inline QStringList wavsToDelete (QStringList const& names, int keep = kKeepWavs)
    {
      static QRegularExpression const ours {QStringLiteral ("^NBMODES-decoder-\\d{8}-\\d{6}Z\\.wav$")};
      QStringList mine;
      for (auto const& n : names)
        if (ours.match (n).hasMatch ()) mine << n;
      mine.sort ();
      return keep >= 0 && mine.size () > keep ? mine.mid (0, mine.size () - keep) : QStringList {};
    }

    // revisione: il decoder nuovo che non riesce a partire (esce o non risponde durante l'avvio) dopo un'uscita da solo.
    // Prima era la chiusura di NBMODES col messaggio sull'avvio; ora altri tentativi dopo 5, 15 e 60 s. Restituisce
    // l'attesa prima del tentativo n (1, 2, 3); 0 = basta tentativi: NBMODES resta aperto, TX ferma e «Riprova» (voce 929)
    static constexpr int kStartRetries = 3;
    inline int startRetryDelayMs (int attempt)
    {
      switch (attempt)
        {
        case 1: return 5000;
        case 2: return 15000;
        case 3: return 60000;
        default: return 0;
        }
    }

    // IC8TEM-Claude (20/12, voce 551, IC8TEM: «più programmi aperti sul mac mandino in crisi nbmodes»): le riprove qui
    // sopra valevano solo per il decoder uscito da solo. Con la CPU presa da altre app (browser, RUMlog) il decoder
    // bloccato (10 s senza progressi in FT8, 6 s in FT4) si riavvia da solo; se il sostituto non finiva l'avvio in 30 s
    // NBMODES si chiudeva col messaggio sull'avvio. Ora fuori da Windows ogni riavvio automatico arma le stesse
    // riprove (5, 15, 60 s). Il contatore si azzera solo al primo riavvio: le riprove passano di nuovo da qui e non
    // devono ripartire da capo (revisione avversaria).
    // IC8TEM-Claude (1/1/2027, voce 929, IC8TEM: «riprove a 5, 15 e 60 s come su Mac e Linux»): anche su Windows
    inline void armOnAutomaticRestart (bool& pending, int& retries)
    {
      if (pending) return;
      pending = true;
      retries = 0;
    }

    // IC8TEM-Claude (22/12, voce 551, seconda revisione): attesa del decoder nuovo, dopo tanti avvii di fila scaduti.
    // Con lo stesso limite ogni volta (30 s), un Mac dove l'avvio ne chiede 35 falliva anche le tre riprove, e NBMODES
    // si chiudeva lo stesso. Raddoppia: 30, 60, 120 s (voce 929: anche su Windows). Da capo quando il decoder e' pronto
    inline int startLimitMs (int baseMs, int timeouts)
    {
      if (timeouts <= 0) return baseMs;
      return timeouts == 1 ? 2 * baseMs : 4 * baseMs;
    }

    // IC8TEM-Claude (1/1/2027, voce 929, IC8TEM: «Sì, in MSK144 resta»): decoder fermo dopo le riprove, la TX resta ferma solo
    // dove senza quel processo si chiamerebbe alla cieca. MSK144 (e i modi del display MS, che girano con m_mode MSK144)
    // decodifica dentro NBMODES: li' si riceve e si trasmette come sempre
    inline bool txBlocked (bool decoderDown, QString const& mode)
    {
      return decoderDown && mode != QLatin1String ("MSK144");
    }

    // Avvio rifiutato dal sistema durante un riavvio automatico, con l'eseguibile al suo posto: con troppi processi o
    // senza memoria il sistema da' lo stesso errore di un file bloccato dall'antivirus. Prima le riprove, poi il popup del
    // file mancante. Al primo avvio o se il file manca davvero: subito il popup
    inline bool retryBeforeMissingPopup (bool automaticRestart, bool startError, bool exeExists)
    {
      return automaticRestart && startError && exeExists;
    }
  }
}

#endif
