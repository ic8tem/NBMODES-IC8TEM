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
    // tolleranza in frequenza passata insieme alla soglia: la massima di MSHV per FSK441 (memoria: F Tol sempre al massimo)
    int const kDfTolMax = 400;

    // --- testo parziale ---
    // ping "corto" per i parziali: fino a 120 ms (circa 50 dit, 17 caratteri FSK441)
    double const kPartialMaxS = 0.12;
    int const kPartialMinWidthMs = 20;   // un passo del rivelatore di MSHV (221 campioni a 11025 Hz)
    int const kMshvMinWidthMs = 40;
  }
}

#endif
