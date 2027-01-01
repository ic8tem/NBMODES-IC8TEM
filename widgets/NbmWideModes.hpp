// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (5/12, T3 multimodo): parti pure dell'ascolto a banda larga con piu' modi insieme (FT8+FT4, FT2),
// fuori da WideWatch per provarle senza MSHV (tests/unit/common/test_nbm_wide_modes.cpp).
#ifndef NBM_WIDE_MODES_HPP
#define NBM_WIDE_MODES_HPP

#include <QCoreApplication>
#include <QFileInfo>
#include <QList>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QVector>
#include <algorithm>
#include <cmath>
#include <functional>
#include "Audio/NbmRadioCenter.hpp"

namespace nbm
{
  namespace wide
  {
    // modi da testo ("FT8+FT4", "ft4", "FT8 FT4"): solo FT8/FT4/FT2, senza doppioni, sempre nell'ordine FT8, FT4, FT2
    inline QStringList parseModes (QString const& text)
    {
      QStringList out;
      QString const t = text.toUpper ();
      // IC8TEM-Claude (12/12, voce 394, IC8TEM: «1 2 3» sulle funzioni di JTSkimmer, F6): anche MSK144 (6 m e 2 m, es.
      // «50.260 MSK144»), col decoder MSK144 di MSHV gia' usato dal secondo canale. Q65 e JT65 in EME passano invece
      // dall'uscita I/Q verso QMAP/MAP65 (Audio/NbmIqOut.hpp): li' ci sono i loro decoder con la ricerca su 90 kHz.
      for (auto const& m : {QStringLiteral ("FT8"), QStringLiteral ("FT4"), QStringLiteral ("FT2"), QStringLiteral ("MSK144")})
        if (t.contains (QRegularExpression {"(^|[^A-Z0-9])" + m + "($|[^A-Z0-9])"})) out << m;
      return out;
    }

    // campo Frequenze: "14.074, 14.080 FT4, 14.090 FT8+FT4" (anche separati solo da spazi, come prima).
    // Un numero apre un canale, le parole con un modo che lo seguono sono i suoi modi (vuoti = modo della finestra).
    // IC8TEM-Claude (8/12, voce 22 «Applica 4 su 5»: nel log 5/12 5 frequenze scritte, «4 frequenze» accettate e
    // «fuori banda 0»: una frequenza scritta in un altro modo veniva scartata senza dirlo). Un pezzo di testo diventa
    // MHz anche se scritto «7.074.000» (punti delle migliaia: Hz), «7074000» (da 1 milione in su: Hz), «14074 kHz»,
    // «14.074MHz» o attaccato al modo («14.080FT4»: il resto va nei modi). false = non e' una frequenza.
    // IC8TEM-Claude (10/12, voce 115): un numero senza unita' tra 1800 e 54000 che, letto in kHz, cade in una banda
    // radioamatoriale HF/6 m («14074», «7074», «50313») e' in kHz: prima diventava un canale a 14 GHz, fuori dalla
    // banda dell'SDR, saltato senza dirlo («Applica» 4 su 5). Le frequenze vere in MHz sopra 1 GHz (1296, 2400,
    // 3400, 5760, 10368, 10489.5 del QO-100) non cadono in nessuna di queste bande e restano MHz.
    // Anche 4 m, 2 m e 70 cm scritti in kHz («70154», «144174», «432174»): letti in MHz sarebbero 70-440 GHz.
    // Unico caso ambiguo: 10100-10150 (30 m in kHz o 3 cm in MHz) vale 30 m; i 3 cm si scrivono 10368 o 10489.5.
    inline bool looksLikeHfKHz (double v)
    {
      static double const bands[][2] = {{1800, 2000}, {3500, 4000}, {5250, 5450}, {7000, 7300}, {10100, 10150},
                                        {14000, 14350}, {18068, 18168}, {21000, 21450}, {24890, 24990},
                                        {28000, 29700}, {50000, 54000}, {70000, 70500}, {144000, 148000},
                                        {430000, 440000}};
      for (auto const& b : bands) if (v >= b[0] && v <= b[1]) return true;
      return false;
    }

    inline bool parseMHz (QString const& token, double& mhz, QString& rest)
    {
      static QRegularExpression const re {R"(^(\d+(?:\.\d+)*)\s*(mhz|khz|hz)?(.*)$)", QRegularExpression::CaseInsensitiveOption};
      auto const m = re.match (token);
      if (!m.hasMatch ()) return false;
      QString num = m.captured (1);
      QString const unit = m.captured (2).toLower ();
      rest = m.captured (3);
      bool ok = false;
      double v;
      if (num.count ('.') > 1)
        {
          num.remove ('.');                 // punti delle migliaia: e' in Hz
          v = num.toDouble (&ok) / 1e6;
          if (unit == QLatin1String ("khz")) v *= 1e3;
          else if (unit == QLatin1String ("mhz")) v *= 1e6;
        }
      else
        {
          v = num.toDouble (&ok);
          if (unit == QLatin1String ("khz")) v /= 1e3;
          else if (unit == QLatin1String ("hz") || (unit.isEmpty () && v >= 1e6)) v /= 1e6;
          else if (unit.isEmpty () && looksLikeHfKHz (v)) v /= 1e3;   // voce 115: «14074» sono kHz, non 14 GHz
        }
      if (!ok) return false;
      mhz = v;
      return true;
    }

    // ignored (se c'e'): i pezzi che non sono ne' una frequenza ne' un modo, per dirlo a chi li ha scritti
    inline void parseDials (QString const& text, QList<double>& dialsHz, QList<QStringList>& modes,
                            QStringList * ignored = nullptr)
    {
      dialsHz.clear ();
      modes.clear ();
      if (ignored) ignored->clear ();
      bool open = false;   // i modi valgono solo dopo una frequenza accettata
      // virgola decimale all'italiana senza spazio dopo («14,074»): diventa un punto, non separa due frequenze
      QString t0 = text;
      t0.replace (QRegularExpression {R"((?<![\d.])(\d{1,4}),(\d{3})(?!\d))"}, QStringLiteral ("\\1.\\2"));
      // unita' staccata dal numero («14074 kHz»): si attacca, se no il numero varrebbe MHz
      t0.replace (QRegularExpression {R"((\d)\s+(mhz|khz|hz)\b)", QRegularExpression::CaseInsensitiveOption}, QStringLiteral ("\\1\\2"));
#if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
      auto const parts = t0.split (QRegularExpression {"[,; ]+"}, Qt::SkipEmptyParts);
#else
      auto const parts = t0.split (QRegularExpression {"[,; ]+"}, QString::SkipEmptyParts);
#endif
      for (auto const& t : parts)
        {
          double mhz = 0;
          QString rest;
          if (parseMHz (t, mhz, rest))
            {
              open = mhz > 0.1;
              // a passi di 100 Hz: il testo (4 decimali) e la chiave dei modi salvati restano gli stessi
              if (open) {dialsHz << qRound64 (mhz * 1e4) * 100.0; modes << QStringList {};}
              else if (ignored) *ignored << t;
              if (open && !rest.isEmpty ()) modes.last () << parseModes (rest);
              continue;
            }
          QStringList const pm = parseModes (t);
          if (open && !pm.isEmpty ()) modes.last () << pm;
          else if (pm.isEmpty () && ignored) *ignored << t;
        }
      for (auto& m : modes) m = parseModes (m.join ('+'));
    }

    // MHz con 4 decimali se servono (canali del segmento a passi di 2,8 kHz), almeno 3
    inline QString formatMHz (double hz)
    {
      QString f = QString::number (hz / 1e6, 'f', 4);
      if (f.endsWith ('0')) f.chop (1);
      return f;
    }

    // il testo del campo Frequenze dai canali; il modo si scrive solo dove e' stato scelto a mano
    inline QString formatDials (QList<double> const& dialsHz, QList<QStringList> const& explicitModes)
    {
      QStringList t;
      for (int i = 0; i < dialsHz.size (); ++i)
        {
          QStringList const m = explicitModes.value (i);
          t << (m.isEmpty () ? formatMHz (dialsHz[i]) : formatMHz (dialsHz[i]) + ' ' + m.join ('+'));
        }
      return t.join (", ");
    }

    // IC8TEM-Claude (20/12, IC8TEM: «con un subagente cerca le frequenze di ft2, unisci con 144,177 e 432,177 e 1296,177»):
    // frequenze di chiamata FT2 (dial USB) per l'ascolto a banda larga, l'unico posto dove NBMODES usa FT2. Nessun
    // band plan IARU le ha: sono quelle di serie dei programmi. Fonti lette il 20/12: Decodium 4 di IU8LMC
    // (models/FrequencyList.cpp, Modes::FT2), MSHV 2.76.8 rc032 di LZ2HV (src/config_band_all.h, 18/12), file
    // ft2-bands.qrg di HamPass, DXZone 18/2. Il 40 m ha due valori in uso: si offrono tutti e due. 6 m, 4 m e 1,25 m
    // come Decodium, coerenti con 144,177 / 432,177 / 1296,177 (Decodium; MSHV mette 70 cm e 23 cm sulla x,170 dell'FT4)
    struct Ft2Freq
    {
      char const * band;
      double mhz;
      char const * source;
    };

    // IC8TEM-Claude (31/12, voce 923, IK0NHT: «ancora non ci sono 80 e 160 per ascolto in banda larga»): segmenti della tendina
    // «Segmento intero». 160 m: FT8 1,840 e FT2 1,843; 80 m: spedizioni 3,567, FT4 3,568 e 3,575, FT8 3,573, FT2 3,578
    struct Segment {char const * name; double lo, hi;};
    inline QVector<Segment> const& segments ()
    {
      static QVector<Segment> const list {
        {"160 m  1.836-1.846", 1.836, 1.846}, {"80 m  3.567-3.581", 3.567, 3.581}, {"40 m  7.040-7.080", 7.040, 7.080},
        {"30 m  10.130-10.145", 10.130, 10.145}, {"20 m  14.070-14.100", 14.070, 14.100}, {"17 m  18.090-18.110", 18.090, 18.110},
        {"15 m  21.070-21.100", 21.070, 21.100}, {"12 m  24.905-24.925", 24.905, 24.925}, {"10 m  28.060-28.100", 28.060, 28.100}};
      return list;
    }

    // un canale ogni 2,8 kHz: l'audio 200-3000 Hz di ognuno copre il passo
    inline QStringList segmentDials (Segment const& g)
    {
      QStringList t;
      for (double f = g.lo; f < g.hi - 0.0005; f += 0.0028) t << QString::number (f, 'f', 4);
      return t;
    }

    inline QVector<Ft2Freq> const& ft2Frequencies ()
    {
      static QVector<Ft2Freq> const list {
        {"160 m", 1.843, "Decodium, MSHV"},
        {"80 m", 3.578, "MSHV, Decodium 3, HamPass"},
        {"60 m", 5.360, "Decodium, MSHV"},
        {"40 m", 7.052, "MSHV, HamPass"},
        {"40 m", 7.062, "Decodium"},
        {"30 m", 10.144, "Decodium, MSHV"},
        {"20 m", 14.084, "Decodium, MSHV"},
        {"17 m", 18.108, "Decodium, MSHV"},
        {"15 m", 21.144, "Decodium, MSHV"},
        {"12 m", 24.923, "Decodium, MSHV"},
        {"10 m", 28.184, "Decodium, MSHV"},
        {"6 m", 50.316, "Decodium"},
        {"4 m", 70.157, "Decodium"},
        {"2 m", 144.177, "Decodium, MSHV"},
        {"1.25 m", 222.177, "Decodium"},
        {"70 cm", 432.177, "Decodium"},
        {"23 cm", 1296.177, "Decodium"},
      };
      return list;
    }

    // aggiunge al campo Frequenze un canale con il suo modo («14.084 FT2»). Se la frequenza c'e' gia' (stessi 100 Hz)
    // le aggiunge solo il modo, se manca; il resto del testo resta com'e' quando non serve riscriverlo
    inline QString addChannel (QString const& text, double mhz, QString const& mode)
    {
      QList<double> dials;
      QList<QStringList> modes;
      parseDials (text, dials, modes);
      double const hz = qRound64 (mhz * 1e4) * 100.0;
      for (int i = 0; i < dials.size (); ++i)
        if (std::abs (dials[i] - hz) < 50.0)
          {
            if (modes[i].contains (mode)) return text;
            modes[i] = parseModes ((modes[i] + QStringList {mode}).join ('+'));
            return formatDials (dials, modes);
          }
      QString const item = formatMHz (hz) + ' ' + mode;
      return text.trimmed ().isEmpty () ? item : text.trimmed () + QStringLiteral (", ") + item;
    }

    // IC8TEM-Claude (10/12, voce 115): lo stesso criterio di IqChannel::inBand (lib/nbm_iqchan.cpp): l'audio
    // 100-4900 Hz del canale (centro 2500, +-2450) deve stare dentro +-fs/2 dal centro dell'SDR. Frequenze in FI
    // (RF meno l'LO del transverter), come i canali.
    inline bool channelInBand (double ifDialHz, double centerHz, double sampleRate)
    {
      return std::fabs (ifDialHz + 2500.0 - centerHz) + 2450.0 < 0.5 * sampleRate;
    }

    // indici dei canali che l'SDR centrato su centerHz non riceve
    inline QList<int> outOfBand (QList<double> const& ifDialsHz, double centerHz, double sampleRate)
    {
      QList<int> out;
      for (int i = 0; i < ifDialsHz.size (); ++i)
        if (!channelInBand (ifDialsHz[i], centerHz, sampleRate)) out << i;
      return out;
    }

    // centro che fa entrare tutti i canali, se la loro distesa ci sta; prima sotto o sopra tutti (la riga dello zero
    // dell'SDR fuori dall'audio dei canali), poi a meta'. false = non ci stanno tutti insieme
    inline bool wideCenter (QList<double> const& ifDialsHz, double sampleRate, double& centerHz)
    {
      if (ifDialsHz.isEmpty () || sampleRate <= 0) return false;
      double lo = ifDialsHz[0], hi = ifDialsHz[0];
      for (double f : ifDialsHz) {lo = std::min (lo, f); hi = std::max (hi, f);}
      auto const fits = [&] (double c) {return outOfBand (ifDialsHz, c, sampleRate).isEmpty ();};
      auto const dcFree = [&] (double c) {
          for (double f : ifDialsHz) if (c > f + 50.0 && c < f + 4950.0) return false;
          return true;
        };
      double const below = lo - 1000.0, above = hi + 6000.0, mid = (lo + hi) / 2.0 + 2500.0;
      for (double c : {below, above, mid})
        if (fits (c) && dcFree (c)) {centerHz = c; return true;}
      if (fits (mid)) {centerHz = mid; return true;}
      return false;
    }

    // IC8TEM-Claude (10/12, voce 115): l'avviso dei canali che l'SDR non riceve, in chiaro: quali (numero e frequenza),
    // perche' (la banda ricevuta) e cosa fare; vuoto se non ce ne sono. Al massimo 6 nomi, poi «e altri N».
    // IC8TEM-Claude (13/12, voce 380, IC8TEM: «per trattare il discorso di tci a 96khz»): col TCI il centro dell'SDR
    // e' il DDS della radio e NBMODES non lo sposta (wideCenter non vale): l'operatore deve saperlo, se no a 96 kHz
    // mette canali a 60 kHz dal DDS e non capisce perche' non decodificano. tciCenter = sorgente TCI.
    // IC8TEM-Claude (22/12, voce 557, IK0NHT, IC-7610): chi decide il centro. Con l'IC-7610 diretto e' il Main della
    // radio e il campionamento e' fisso: «sposta il centro o alza il campionamento» non si poteva fare.
    // IC8TEM-Claude (29/12, voce 829): anche con la DLL ExtIO dell'IC-7610 (device: il file della DLL, o quello che la DLL dice di
    // se'). map65, reception: il centro lo tengono MAP65 e QMAP, o la ricezione dallo stesso SDR
    enum CentreBy {CentreByProgram = 0, CentreByTci = 1, CentreByIc7610 = 2, CentreByMap65 = 3, CentreByReception = 4};
    inline int centreBy (QString const& backend, QString const& device = {}, bool map65 = false, bool reception = false)
    {
      if (backend == QLatin1String ("tci")) return CentreByTci;
      if (backend.startsWith (QLatin1String ("ic7610"))
          || (backend == QLatin1String ("extio") && extioCenterIsRadio (QFileInfo {device}.completeBaseName ()))) return CentreByIc7610;
      return map65 ? CentreByMap65 : reception ? CentreByReception : CentreByProgram;
    }

    inline QString outOfBandWarning (QList<double> const& dialsHz, QList<int> const& out, double loRfHz, double hiRfHz,
                                     int centre = CentreByProgram)
    {
      if (out.isEmpty ()) return {};
      bool const tciCenter = centre == CentreByTci;
      // chiamate letterali (non una lambda): cosi' lupdate le trova nel contesto nbm::WideWatch
      QStringList names;
      for (int k = 0; k < out.size () && k < 6; ++k)
        names << QCoreApplication::translate ("nbm::WideWatch", "channel %1 (%2 MHz)").arg (out[k] + 1).arg (formatMHz (dialsHz.value (out[k])));
      if (out.size () > 6) names << QCoreApplication::translate ("nbm::WideWatch", "and %1 more").arg (out.size () - 6);
      return QCoreApplication::translate ("nbm::WideWatch", "Outside the SDR band (%1-%2 MHz), not decoded: %3.").arg (loRfHz / 1e6, 0, 'f', 3)
               .arg (hiRfHz / 1e6, 0, 'f', 3).arg (names.join (QStringLiteral (", ")))
        + QLatin1Char (' ')
        // voce 380 (revisione): a 384000 S/s (il massimo del TCI) alzare il campionamento non serve piu'
        + (centre == CentreByIc7610
             ? QCoreApplication::translate ("nbm::WideWatch", "With the IC-7610 the centre is the Main band of the radio and the sample rate "
                                            "is fixed: tune the radio near them, or remove them from the list.")
           : centre == CentreByMap65
             ? QCoreApplication::translate ("nbm::WideWatch", "MAP65 or QMAP is using the receiver and keeps its centre: close them, or remove "
                                            "these channels from the list.")
           : centre == CentreByReception
             ? QCoreApplication::translate ("nbm::WideWatch", "The centre follows the reception: tune it near them, or remove them from the list.")
           : tciCenter && hiRfHz - loRfHz >= 383000.0
             ? QCoreApplication::translate ("nbm::WideWatch", "With TCI the centre is the radio's DDS and NBMODES cannot move it: "
                                            "move the DDS on the radio, or remove them from the list.")
           : tciCenter
             ? QCoreApplication::translate ("nbm::WideWatch", "With TCI the centre is the radio's DDS and NBMODES cannot move it: "
                                            "move the DDS on the radio or raise the TCI I/Q sample rate, or remove them from the list.")
             : QCoreApplication::translate ("nbm::WideWatch", "Move the SDR centre or raise its sample rate, or remove them from the list."));
    }

    // IC8TEM-Claude (13/12, voce 380, punti 2 e 6): nota della finestra Sorgente SDR per il TCI I/Q. tciRate = la
    // frequenza che si chiede davvero (tciiq::roundRate). Banda utile: un canale (centro = dial + 2500 Hz) a f dal DDS si
    // riceve se |f| + 2450 < fs/2 (stesso criterio di channelInBand), cioe' +-45,5 kHz a 96000 S/s. Revisione: l'operatore
    // ragiona sui dial, e in dial la banda non e' simmetrica (da DDS - (fs/2 + 50) a DDS + (fs/2 - 4950) Hz, esclusi, cioe'
    // da -48,0 a +43,0 kHz a 96000): si scrive cosi', arrotondato per difetto.
    inline QString tciRateNote (int chosenRate, int tciRate)
    {
      QString t;
      if (chosenRate != tciRate)
        t = QCoreApplication::translate ("nbm::WideWatch", "TCI I/Q only offers 48000, 96000, 192000 and 384000 S/s: %1 S/s will be requested.")
              .arg (tciRate) + QLatin1Char (' ');
      auto const kHz = [] (double hz) {return std::floor (hz / 100.0) / 10.0;};   // per difetto, a 0,1 kHz
      return t + QCoreApplication::translate ("nbm::WideWatch", "With TCI the centre is the radio's DDS (NBMODES cannot move it): at %1 S/s "
                                              "only the channels with a dial frequency from %2 kHz below to %3 kHz above the DDS are received.")
                   .arg (tciRate).arg (kHz (0.5 * tciRate + 50.0), 0, 'f', 1).arg (kHz (0.5 * tciRate - 4950.0), 0, 'f', 1);
    }

    inline qint64 periodMs (QString const& mode)
    {
      return mode == "FT4" ? 7500 : mode == "FT2" ? 3750 : 15000;   // FT8 e MSK144 (periodi da 15 s, voce 394)
    }

    // una corsia (canale e modo): aggiunge l'audio a 12 kHz e, quando cambia il periodo, consegna quello finito
    // se ha almeno l'80% dei campioni (il primo, preso a meta', di solito no)
    inline void laneAdd (QVector<short>& buf, qint64& period, QString const& mode, QVector<short> const& x, qint64 utcMs,
                         std::function<void (qint64 periodStartMs, QVector<short> const& samples)> const& onPeriod)
    {
      qint64 const per = periodMs (mode);
      qint64 const idx = utcMs / per;
      if (period >= 0 && idx != period)
        {
          if (buf.size () > int (per * 12 * 0.8)) onPeriod (period * per, buf);
          buf.clear ();
        }
      period = idx;
      buf += x;
    }

    // IC8TEM-Claude (13/12, voce 380, revisione del punto 5): utcMs = ora dell'ultimo campione del blocco (arrivo
    // dell'ultimo blocco I/Q). Il blocco e' tutto quello accumulato dall'ultimo giro della sorgente: con il giro in
    // ritardo puo' stare a cavallo di due periodi, e laneAdd lo dava tutto al periodo nuovo (DT spostato, il vecchio
    // perdeva la coda). Qui si taglia al confine: la parte prima va al periodo vecchio, il resto al nuovo (12 kHz).
    inline void laneAddTimed (QVector<short>& buf, qint64& period, QString const& mode, QVector<short> const& x, qint64 utcMs,
                              std::function<void (qint64 periodStartMs, QVector<short> const& samples)> const& onPeriod)
    {
      qint64 const per = periodMs (mode);
      qint64 const idx = utcMs / per;
      qint64 const after = (utcMs - idx * per) * 12;            // campioni del blocco che cadono nel periodo nuovo
      if (period < 0 || period == idx || after >= x.size ())
        {
          laneAdd (buf, period, mode, x, utcMs, onPeriod);
          return;
        }
      int const before = x.size () - int (after);
      laneAdd (buf, period, mode, x.mid (0, before), idx * per - 1, onPeriod);
      laneAdd (buf, period, mode, x.mid (before), utcMs, onPeriod);
    }

    // IC8TEM-Claude (12/12, voce 392, revisione): parte del periodo fatta di «silenzio digitale» (tratti di almeno
    // 10 ms di campioni esattamente zero). Durante la propria TX la sorgente SDR manda zeri al posto del canale (i tempi
    // del periodo restano giusti): un periodo soprattutto muto non va al decoder. L'audio vero non ha mai 120 zeri di fila.
    inline double digitalSilence (QVector<short> const& x, int minRun = 120)
    {
      if (x.isEmpty ()) return 0.0;
      qint64 silent = 0;
      int run = 0;
      for (short v : x)
        {
          if (v == 0) ++run;
          else
            {
              if (run >= minRun) silent += run;
              run = 0;
            }
        }
      if (run >= minRun) silent += run;
      return double (silent) / double (x.size ());
    }

    // IC8TEM-Claude (7/12, voce 22, IC8TEM: «con Riempi a passi di 2,8 kHz un segnale … si vede anche nel canale
    // sotto»): due canali vicini si sovrappongono (2,8 kHz di passo, 3 kHz di audio), quindi lo stesso segnale arriva
    // da tutti e due. Una riga e' doppia se nello stesso periodo c'e' gia' lo stesso messaggio a meno di 50 Hz di RF
    // (dial + DF): resta la prima, non si ripete nell'elenco ne' negli spot.
    class DupFilter
    {
    public:
      bool seen (QString const& utc, QString const& message, double rfHz, double toleranceHz = 50.0)
      {
        if (utc != utc_) {utc_ = utc; rows_.clear ();}
        for (auto const& r : rows_)
          if (r.message == message && std::abs (r.rfHz - rfHz) <= toleranceHz) return true;
        rows_.append ({message, rfHz});
        return false;
      }
    private:
      struct Row {QString message; double rfHz;};
      QString utc_;
      QVector<Row> rows_;
    };
  }
}

#endif
