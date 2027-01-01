// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 110 = resto della voce 10): ricezione FSK441, senza finestre.
//  - periodo T/R proprio di FSK441 (15 o 30 s), separato da MSK144: la radio resta in MSK144 e la casella T/R e' la
//    stessa, ma passando a FSK441 si mette il periodo FSK441 della banda e tornando a MSK144 quello di MSK144;
//  - soglia dei ping regolabile verso il basso (DecoderMs::SetDfSdb, MSHV di serie +1 dB, minimo del decoder -2 dB);
//  - testo parziale dei ping corti (DecoderMs::nbm_fsk_partial).
#ifndef NBM_FSK441_RX_HPP
#define NBM_FSK441_RX_HPP

#include <QHash>
#include <QString>
#include <QtGlobal>
#include <algorithm>
#include <cmath>
#include <vector>

namespace nbm
{
  namespace fsk441rx
  {
    // --- periodo T/R ---
    inline bool validPeriod (int s) {return s == 15 || s == 30;}
    // la casella T/R di MSK144 offre 5, 10, 15, 30: in FSK441 5 e 10 diventano 15, il resto 30
    inline int snapPeriod (int s) {return s <= 22 ? 15 : 30;}
    // come MSK144 in NBMODES: 30 s su 2 m (IC8TEM: «30 s su 144») e sulle altre bande, 15 s su 6 m e 4 m
    inline int defaultPeriod (QString const& band) {return (band == "6m" || band == "4m") ? 15 : 30;}
    inline QString bandGroup (QString const& band)
    {
      if (band == "2m") return QStringLiteral ("2m");
      if (band == "6m" || band == "4m") return QStringLiteral ("6m");
      return QString {};
    }
    inline QString periodKey (QString const& band)
    {
      auto const g = bandGroup (band);
      return g.isEmpty () ? QStringLiteral ("TRPeriod_FSK441") : QStringLiteral ("TRPeriod_FSK441_") + g;
    }

    // Chi decide il periodo mentre il display MS e' su FSK441. Le chiamate che mettono il periodo MSK144 della banda
    // (cambio banda, ripristino del modo, tasti di banda) non devono cambiare il periodo FSK441: in FSK441 lo cambia
    // solo l'operatore dalla casella T/R; ogni altro valore torna al periodo FSK441 della banda.
    class PeriodPolicy
    {
    public:
      // periodo salvato (0 = mai scelto: quello di serie della banda)
      void setSaved (QString const& band, int s) {if (validPeriod (s)) saved_[bandGroup (band)] = s;}
      int saved (QString const& band) const
      {
        int const s = saved_.value (bandGroup (band), 0);
        return validPeriod (s) ? s : defaultPeriod (band);
      }
      bool active () const {return active_;}
      // passaggio a FSK441: il periodo da mettere nella casella
      int enter (QString const& band) {active_ = true; band_ = band; return saved (band);}
      void leave () {active_ = false;}
      // la casella T/R e' cambiata (value), banda attuale band, user = l'operatore sta usando la casella.
      // Ritorna il periodo giusto: se diverso da value, la casella va rimessa a quello.
      int onValue (int value, QString const& band, bool user)
      {
        if (!active_) return value;
        if (bandGroup (band) != bandGroup (band_))   // cambio di banda: periodo FSK441 della banda nuova
          {
            band_ = band;
            return saved (band);
          }
        band_ = band;
        if (!user) return saved (band);
        int const s = validPeriod (value) ? value : snapPeriod (value);
        setSaved (band, s);
        return s;
      }
      // IC8TEM-Claude (11/12, voce 178, difetto della voce 110 «Non verificato»): con i tasti di banda la casella T/R
      // cambia PRIMA della frequenza (requestBandButtonFrequency): onValue vede ancora la banda vecchia e rimette il
      // periodo FSK441 di quella; poi la frequenza cambia e nessuno corregge (il ripristino MSK144 dopo 750 ms non
      // emette niente se il valore e' gia' quello), e band_ restava vecchio: la prima scelta dell'operatore sulla banda
      // nuova veniva scartata. Al cambio di banda vero: periodo FSK441 della banda nuova (0 = FSK441 non attivo)
      int onBand (QString const& band)
      {
        if (!active_) return 0;
        band_ = band;
        return saved (band);
      }
    private:
      QHash<QString, int> saved_;
      QString band_;
      bool active_ {false};
    };

    // --- soglia dei ping (dB sopra il rumore, come «S dB» di MSHV) ---
    int const kThresholdMshv = 1;   // valore di serie di MSHV (G_MinSigdB)
    int const kThresholdMin = -2;   // sotto, il decoder di MSHV la riporta comunque a -2
    int const kThresholdMax = 6;
    // di serie in NBMODES (IC8TEM: «bassa fissa»): vedi la misura in test_nbm_fsk441_resto
    int const kThresholdDefault = -1;
    inline int clampThreshold (int db) {return db < kThresholdMin ? kThresholdMin : db > kThresholdMax ? kThresholdMax : db;}
    // --- IC8TEM-Claude (30/12, voce 906, IC8TEM: soglia «Auto» secondo il rumore, spenta di serie) ---
    // Il decoder misura i ping sopra la mediana del periodo: se il rumore «respira» (QSB del rumore, disturbi larghi, AGC) i suoi
    // stessi rigonfiamenti superano la soglia e danno righe false. Auto misura quanto respira e alza la soglia di quanto
    // serve; col rumore normale resta quella di serie, quindi i ping deboli non si perdono.
    int const kThresholdAuto = kThresholdMin - 1;   // valore della casella, sotto il minimo: «Auto»
    inline int savedThreshold (int db) {return db == kThresholdAuto ? kThresholdAuto : clampThreshold (db);}
    // dB fra la mediana e il 16% piu' basso della potenza a passi di 20 ms: la parte bassa, che i ping non toccano
    template <typename T> double noiseSpreadDb (T const * x, int n, int fs)
    {
      int const step = fs / 50, nb = step > 0 ? n / step : 0;
      if (!x || nb < 50) return 0;
      std::vector<double> p (nb), s (nb);
      for (int b = 0; b < nb; ++b)
        for (int i = 0; i < step; ++i) p[b] += double (x[b * step + i]) * x[b * step + i];
      for (int b = 0; b < nb; ++b) s[b] = 0.25 * p[std::max (0, b - 1)] + 0.5 * p[b] + 0.25 * p[std::min (nb - 1, b + 1)];
      std::sort (s.begin (), s.end ());
      double const lo = s[nb * 16 / 100], mid = s[nb / 2];
      return lo > 0 ? 10 * std::log10 (mid / lo) : 0;
    }
    double const kSpreadQuiet = 0.5;    // rumore di una radio in SSB che non respira (banco: 0,33-0,41)
    double const kSpreadGain = 2.8;     // dB di soglia per ogni dB di respiro in piu' (banco della voce 906)
    inline int autoThreshold (double spreadDb)
    {
      return clampThreshold (kThresholdDefault + int (std::lround (kSpreadGain * std::max (0.0, spreadDb - kSpreadQuiet))));
    }
    // tolleranza in frequenza passata insieme alla soglia: la massima di MSHV per FSK441 (memoria: F Tol sempre al massimo)
    int const kDfTolMax = 400;

    // --- testo parziale ---
    // ping "corto" per i parziali: fino a 120 ms (circa 50 dit, 17 caratteri FSK441)
    double const kPartialMaxS = 0.12;
    int const kPartialMinWidthMs = 20;   // un passo del rivelatore di MSHV (221 campioni a 11025 Hz)
    int const kMshvMinWidthMs = 40;

    // --- IC8TEM-Claude (11/12, voce 178, proposta 9, IC8TEM: «durata in ms e tipo di ping») ---
    // tipo del ping come nel meteor scatter: corto (scia sottodensa, sotto 1 s) o lungo («burst», scia sovradensa)
    int const kLongPingMs = 1000;
    inline bool longPing (int ms) {return ms >= kLongPingMs;}

    // --- proposta 15 (IC8TEM: «tolleranza DF massima di serie»): finestra del waterfall in FSK441 ---
    // i quattro toni di FSK441 (882, 1323, 1764, 2205 Hz, decoderfsk441.cpp) piu' e meno la tolleranza del decoder
    int const kToneLowHz = 882;
    int const kToneHighHz = 2205;
    struct DfWindow {int lowHz; int highHz;};
    inline DfWindow dfWindow (int tolHz) {return {kToneLowHz - tolHz, kToneHighHz + tolHz};}
    // frequenza audio media dei toni, per lo spot a PSK Reporter (dial + centro + DF)
    int const kCenterHz = (kToneLowHz + kToneHighHz + 1) / 2;

    // --- proposta 8 (IC8TEM: «1st/2nd fissati per tutto lo sked; fine sked a tempo») ---
    // Lo sked blocca il periodo di TX scelto all'inizio (nessun cambio, ne' automatico ne' per sbaglio) e finisce da solo
    // dopo N minuti (TX spenta), separato dalla rinuncia dei QSO random (NBM/MsGiveUpMin), che durante lo sked non vale
    int const kSkedMinDefault = 60;
    class SkedPolicy
    {
    public:
      void start (bool txFirst, qint64 nowMs, int minutes)
      {
        active_ = true;
        txFirst_ = txFirst;
        startMs_ = nowMs;
        minutes_ = minutes > 0 ? minutes : kSkedMinDefault;
      }
      void stop () {active_ = false;}
      bool active () const {return active_;}
      bool txFirst () const {return txFirst_;}
      int minutes () const {return minutes_;}
      // periodo che la casella 1st/2nd deve avere: durante lo sked quello dell'inizio
      bool lockTxFirst (bool value) const {return active_ ? txFirst_ : value;}
      bool expired (qint64 nowMs) const {return active_ && nowMs - startMs_ >= qint64 (minutes_) * 60000;}
      // minuti che restano, arrotondati in su (0 = finito)
      int minutesLeft (qint64 nowMs) const
      {
        if (!active_) return 0;
        qint64 const left = qint64 (minutes_) * 60000 - (nowMs - startMs_);
        return left <= 0 ? 0 : int ((left + 59999) / 60000);
      }
    private:
      bool active_ {false};
      bool txFirst_ {true};
      qint64 startMs_ {0};
      int minutes_ {kSkedMinDefault};
    };
  }
}

#endif
