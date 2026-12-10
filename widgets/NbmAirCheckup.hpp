// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 135: collaudo in aria RX/TX guidato (IC-7300 + microHAM USB Interface III), solo nella
// build NBMODES-COLLAUDO-ARIA. Logica pura, senza interfaccia e senza radio: passi, misure raccolte durante ogni
// passo, valutazione automatica, verdetto, rapporto, e i filtri per lo zip (ini senza credenziali, ADIF e
// ALL.TXT della sola sessione, livello dei WAV). Provata da test_nbm_air_checkup.
//
// Regola: il collaudo non comanda mai la radio e non trasmette mai. Ogni passo in TX nomina il pulsante della
// finestra principale che preme l'OPERATORE; il programma legge soltanto (stato CAT, potenza/ROS/ALC che Hamlib
// legge gia' durante la TX, ALL.TXT, ADIF, WAV salvati).
//
// Testi in italiano nel codice: la build di collaudo e' solo per IC8TEM (come la vecchia NbmCollaudo).
#ifndef NBM_AIR_CHECKUP_HPP
#define NBM_AIR_CHECKUP_HPP

#include <QByteArray>
#include <QDateTime>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QtGlobal>

#include <algorithm>
#include <cmath>

namespace nbm
{
  namespace aircheck
  {
    enum class Outcome {Pending, Passed, Failed, Skipped};
    enum class Kind {Cat, Ptt, Audio, Rx, TxLow, TxHigh, Qso};

    // stessi numeri di Transceiver::MODE (Transceiver.hpp): qui servono solo USB e DIG_U (USB-D)
    constexpr int kModeUsb = 3;
    constexpr int kModeDigU = 7;

    struct Step
    {
      QString id;          // chiave fissa (impostazioni, registro, rapporto, prove)
      Kind kind {Kind::Cat};
      int band {0};        // metri (40, 30, 20, 15, 10); 0 = passo comune
      QString mode;        // "FT8" / "FT4" per i passi di ricezione e QSO
      double dialMHz {0.}; // frequenza del modo su questa banda
      QString title;
      QString action;      // cosa fa l'operatore
      QString expected;    // esito atteso
      QString txButton;    // vuoto = niente TX; altrimenti il pulsante che preme l'operatore
      bool optional {false};   // saltato = va bene (30 m, 10 m senza attivita', QSO)
      QStringList dependsOn;
      Outcome outcome {Outcome::Pending};
      QString note;
      // valutazione del programma (proposta, l'esito lo decide l'operatore)
      Outcome autoOutcome {Outcome::Pending};
      QString autoText;
      QDateTime startedUtc;

      bool needsTx () const {return !txButton.isEmpty ();}
    };

    // --------------------------------------------------------------- bande
    struct BandEdges {int metres; double lowMHz; double highMHz;};
    inline QVector<BandEdges> const& bandEdges ()
    {
      static QVector<BandEdges> const b {{40, 7.0, 7.3}, {30, 10.1, 10.15}, {20, 14.0, 14.35},
                                         {15, 21.0, 21.45}, {10, 28.0, 29.7}};
      return b;
    }

    inline int bandOf (double hz)
    {
      double const mhz = hz / 1e6;
      for (auto const& b : bandEdges ()) if (mhz >= b.lowMHz && mhz <= b.highMHz) return b.metres;
      return 0;
    }

    inline double ft8Dial (int band)
    {
      switch (band) {case 40: return 7.074; case 30: return 10.136; case 20: return 14.074;
                     case 15: return 21.074; case 10: return 28.074; default: return 0.;}
    }

    inline double ft4Dial (int band)
    {
      switch (band) {case 40: return 7.0475; case 30: return 10.140; case 20: return 14.080;
                     case 15: return 21.140; case 10: return 28.180; default: return 0.;}
    }

    inline QString mhzText (double mhz) {return QString::number (mhz, 'f', qRound (mhz * 10000.) % 10 ? 4 : 3).replace ('.', ',');}

    // --------------------------------------------------------------- passi
    // Collaudo compatto (richiesta di IC8TEM, 10/12): 3 passi comuni, poi per banda ricezione FT8, Accorda a
    // bassa e ad alta potenza, un QSO facoltativo; FT4 solo su 40 e 20 m. 30 m tutti facoltativi; 10 m
    // ricezione facoltativa (spesso senza attivita').
    inline QVector<Step> defaultSteps ()
    {
      QVector<Step> s;
      auto add = [&s] (QString id, Kind kind, int band, QString mode, double dial, QString title, QString action,
                       QString expected, QString tx = {}, bool optional = false, QStringList deps = {}) {
        Step st;
        st.id = id; st.kind = kind; st.band = band; st.mode = mode; st.dialMHz = dial; st.title = title;
        st.action = action; st.expected = expected; st.txButton = tx; st.optional = optional; st.dependsOn = deps;
        s.append (st);
      };
      add (QStringLiteral ("cat"), Kind::Cat, 0, {}, 0., QStringLiteral ("CAT dal router microHAM"),
           QStringLiteral ("Router microHAM aperto e collegato. In NBMODES: Impostazioni › Radio: «Icom IC-7300», "
                           "porta = la porta CAT virtuale del router microHAM (NON la COM USB dell'IC-7300), "
                           "velocità = quella del CI-V della radio (Menu › Imposta › Connettori › CI-V › "
                           "CI-V Baud Rate), indirizzo 94h. Sulla radio: CI-V USB Port = «Unlink from [REMOTE]». "
                           "Spunta «Leggere e visualizzare PWR e SWR». Premi «Test CAT», poi OK."),
           QStringLiteral ("«Test CAT» diventa verde, la finestra principale mostra la frequenza della radio "
                           "e nessun errore della radio compare durante il passo."));
      add (QStringLiteral ("ptt"), Kind::Ptt, 0, {}, 0., QStringLiteral ("PTT via RTS"),
           QStringLiteral ("Antenna collegata, potenza 10 % (cursore Potenza accanto a Vol TX o RF POWER della "
                           "radio), frequenza libera. Impostazioni › Radio › Metodo PTT: «RTS», porta: quella PTT "
                           "del router (o la stessa del CAT, se nel router il PTT è su RTS della porta CAT). "
                           "Premi tu «Prova PTT», aspetta 2-3 secondi, premilo di nuovo."),
           QStringLiteral ("La radio va in TX (luce TX rossa) e torna in RX al secondo clic. Il programma legge una "
                           "potenza maggiore di 0 W durante la TX."),
           QStringLiteral ("Prova PTT"), false, {QStringLiteral ("cat")});
      add (QStringLiteral ("audio"), Kind::Audio, 0, {}, 0., QStringLiteral ("Scheda audio microHAM e USB-D"),
           QStringLiteral ("Impostazioni › Audio: ingresso e uscita = «USB Audio CODEC» della microHAM. Attenzione: "
                           "anche l'IC-7300 ha una scheda con lo stesso nome; quella giusta sparisce dall'elenco "
                           "se scolleghi la microHAM. Impostazioni › Radio › Modo: «Data/Pkt». Sulla radio: "
                           "Menu › Imposta › Connettori › MOD Input › DATA MOD = «ACC». Cambia banda una volta."),
           QStringLiteral ("La radio mostra USB-D (non USB semplice): il programma la legge come DATA-USB."),
           {}, false, {QStringLiteral ("cat")});

      for (int band : {40, 30, 20, 15, 10})
        {
          QString const b = QString::number (band);
          bool const opt30 = band == 30;
          QString const rxId = QStringLiteral ("b%1_rx_ft8").arg (band);
          QString const lowId = QStringLiteral ("b%1_tx_low").arg (band);
          add (rxId, Kind::Rx, band, QStringLiteral ("FT8"), ft8Dial (band),
               QStringLiteral ("%1 m: ricezione FT8").arg (b),
               QStringLiteral ("Scegli %1 m dall'elenco delle bande, modo FT8 (%2 MHz), F Tol al massimo. "
                               "Ascolta 2 minuti (8 periodi) senza trasmettere.").arg (b, mhzText (ft8Dial (band))),
               QStringLiteral ("La radio è su %1 MHz in USB-D; almeno 3 decodifiche; DT in mezzo fra -0,5 e +0,5 s; "
                               "livello RX fra 30 e 60 dB senza saturazione.").arg (mhzText (ft8Dial (band))),
               {}, opt30 || band == 10, {QStringLiteral ("audio")});
          add (lowId, Kind::TxLow, band, {}, ft8Dial (band),
               QStringLiteral ("%1 m: Accorda a bassa potenza").arg (b),
               QStringLiteral ("Potenza 10 %. Controlla che la frequenza sia libera. Premi tu «Accorda», tieni circa "
                               "5 secondi guardando il ROS sulla radio, premi di nuovo «Accorda»."),
               QStringLiteral ("Circa 10 W letti, ROS sotto 2, ALC basso (sotto il 30 %). Con ROS alto qui, salta "
                               "l'alta potenza su questa banda."),
               QStringLiteral ("Accorda"), opt30, {QStringLiteral ("ptt")});
          add (QStringLiteral ("b%1_tx_high").arg (band), Kind::TxHigh, band, {}, ft8Dial (band),
               QStringLiteral ("%1 m: Accorda ad alta potenza").arg (b),
               QStringLiteral ("Solo se la bassa potenza è riuscita. Potenza 50-60 %. Premi tu «Accorda» per circa "
                               "5 secondi e poi di nuovo. Se vuoi provare i 100 W: un'altra volta, solo 5 secondi."),
               QStringLiteral ("Almeno 40 W letti; ROS uguale a quello della bassa potenza (al massimo +0,3) e sotto 2; "
                               "ALC ancora basso. Se l'ALC sale o il ROS cambia, la RF rientra nei cavi o "
                               "nella microHAM."),
               QStringLiteral ("Accorda"), opt30, {lowId});
          add (QStringLiteral ("b%1_qso_ft8").arg (band), Kind::Qso, band, QStringLiteral ("FT8"), ft8Dial (band),
               QStringLiteral ("%1 m: QSO FT8").arg (b),
               QStringLiteral ("Auto Seq acceso, potenza come preferisci (50-60 W consigliati, 100 W solo per pochi "
                               "periodi). Fai un CQ o rispondi a un CQ premendo tu «Abilita TX»; registra il QSO."),
               QStringLiteral ("La sequenza arriva a RR73/73 e il QSO entra nel log (ADIF del collaudo)."),
               QStringLiteral ("Abilita TX"), true, {lowId, rxId});
          if (band == 40 || band == 20)
            add (QStringLiteral ("b%1_rx_ft4").arg (band), Kind::Rx, band, QStringLiteral ("FT4"), ft4Dial (band),
                 QStringLiteral ("%1 m: FT4").arg (b),
                 QStringLiteral ("Modo FT4 (%1 MHz). Ascolta 1 minuto (8 periodi). Se vuoi, un CQ con «Abilita TX» "
                                 "premuto da te.").arg (mhzText (ft4Dial (band))),
                 QStringLiteral ("Almeno una decodifica FT4; DT in mezzo fra -0,5 e +0,5 s; in TX il segnale parte e "
                                 "finisce dentro il periodo di 7,5 s (lo controllo io dal registro)."),
                 {}, false, {QStringLiteral ("audio")});
        }
      return s;
    }

    // --------------------------------------------------------------- misure di un passo
    struct Evidence
    {
      bool online {false};
      double lastFreqHz {0.};
      int lastMode {-1};
      int catFailures {0};
      QString lastFailure;
      bool pttSeen {false};
      bool pttReleased {false};
      // TX: Hamlib legge durante la TX potenza (mW), ROS (x100) e ALC (per mille); 0 = non letto
      int txSamples {0};
      int powerSamples {0};
      double maxPowerW {0.};
      double sumPowerW {0.};
      int swrSamples {0};
      double maxSwr {0.};
      int alcSamples {0};
      int maxAlc {0};
      // ricezione (ALL.TXT)
      QVector<double> dt;
      QVector<int> snr;
      int txLines {0};
      // livello RX dai WAV salvati (stessa scala dei dB del misuratore: 20*log10 dell'RMS in campioni a 16 bit)
      int wavCount {0};
      double sumWavDb {0.};
      int clipped {0};
      // QSO registrati durante il passo
      int qsoLogged {0};
      QString lastQso;

      void rig (bool isOnline, double freqHz, int mode, bool ptt, unsigned powerMw, unsigned swr100, unsigned alc)
      {
        online = isOnline;
        if (freqHz > 0) lastFreqHz = freqHz;
        if (mode > 0) lastMode = mode;
        if (ptt)
          {
            pttSeen = true;
            ++txSamples;
            if (powerMw > 0) {++powerSamples; double const w = powerMw / 1000.; sumPowerW += w; maxPowerW = std::max (maxPowerW, w);}
            if (swr100 >= 100) {++swrSamples; maxSwr = std::max (maxSwr, swr100 / 100.);}
            if (alc > 0) {++alcSamples; maxAlc = std::max (maxAlc, static_cast<int> (alc));}
          }
        else if (pttSeen) pttReleased = true;
      }

      void failure (QString const& why) {++catFailures; lastFailure = why.simplified ();}

      void wav (double db, int clippedSamples)
      {
        if (db < 5.) return;   // periodo muto (TX o audio spento): non conta per il livello
        ++wavCount; sumWavDb += db; clipped += clippedSamples;
      }

      double meanWavDb () const {return wavCount ? sumWavDb / wavCount : 0.;}
      double meanPowerW () const {return powerSamples ? sumPowerW / powerSamples : 0.;}

      double medianDt () const
      {
        if (dt.isEmpty ()) return 0.;
        auto v = dt;
        std::sort (v.begin (), v.end ());
        return v.size () % 2 ? v[v.size () / 2] : (v[v.size () / 2 - 1] + v[v.size () / 2]) / 2.;
      }
    };

    // --------------------------------------------------------------- righe di ALL.TXT
    // «251210_120015    14.074 Rx FT8    -12  0.2 1234 CQ IC8TEM JN70» (mainwindow.cpp, write_all)
    struct AllLine
    {
      bool valid {false};
      QDateTime utc;
      double mhz {0.};
      bool rx {true};
      QString mode;
      int snr {0};
      double dt {0.};
      QString message;
    };

    inline AllLine parseAllLine (QString const& line)
    {
      AllLine a;
      auto const t = line.simplified ().split (QLatin1Char (' '));
      if (t.size () < 7) return a;
      a.utc = QDateTime::fromString (QStringLiteral ("20") + t[0], QStringLiteral ("yyyyMMdd_hhmmss"));
      if (!a.utc.isValid ()) return a;
      a.utc.setTimeSpec (Qt::UTC);
      bool ok1 = false, ok2 = false, ok3 = false;
      a.mhz = t[1].toDouble (&ok1);
      a.rx = t[2] == QLatin1String ("Rx");
      if (!a.rx && t[2] != QLatin1String ("Tx")) return a;
      a.mode = t[3];
      a.snr = t[4].toInt (&ok2);
      a.dt = t[5].toDouble (&ok3);
      a.message = t.mid (7).join (QLatin1Char (' '));
      a.valid = ok1 && ok2 && ok3;
      return a;
    }

    // una riga di ALL.TXT che appartiene al passo (stesso modo, stessa banda)
    inline void addAllLine (Evidence& e, Step const& st, AllLine const& a)
    {
      if (!a.valid || st.mode.isEmpty () || a.mode != st.mode || bandOf (a.mhz * 1e6) != st.band) return;
      if (!a.rx) {++e.txLines; return;}
      e.dt << a.dt;
      e.snr << a.snr;
    }

    // --------------------------------------------------------------- livello di un WAV a 16 bit
    struct WavLevel {bool valid {false}; double db {0.}; int clipped {0}; int samples {0};};

    inline WavLevel wavLevel (QByteArray const& wav)
    {
      WavLevel w;
      if (wav.size () < 44 || !wav.startsWith ("RIFF") || wav.mid (8, 4) != "WAVE") return w;
      auto u16 = [&wav] (int at) {return static_cast<quint16> (static_cast<quint8> (wav[at]) | (static_cast<quint8> (wav[at + 1]) << 8));};
      auto u32 = [&wav, &u16] (int at) {return static_cast<quint32> (u16 (at)) | (static_cast<quint32> (u16 (at + 2)) << 16);};
      int pos = 12, bits = 0;
      while (pos + 8 <= wav.size ())
        {
          auto const id = wav.mid (pos, 4);
          qint64 const len = u32 (pos + 4);
          int const body = pos + 8;
          if (id == "fmt " && body + 16 <= wav.size ()) bits = u16 (body + 14);
          if (id == "data")
            {
              if (bits != 16) return w;
              qint64 const end = std::min<qint64> (wav.size (), body + len);
              double sum = 0.;
              for (qint64 i = body; i + 1 < end; i += 2)
                {
                  auto const v = static_cast<qint16> (u16 (static_cast<int> (i)));
                  sum += double (v) * v;
                  if (v >= 32767 || v <= -32767) ++w.clipped;
                  ++w.samples;
                }
              if (!w.samples) return w;
              double const rms = std::sqrt (sum / w.samples);
              w.db = rms > 0. ? 20. * std::log10 (rms) : 0.;
              w.valid = true;
              return w;
            }
          pos = body + static_cast<int> (len + (len & 1));
        }
      return w;
    }

    // --------------------------------------------------------------- valutazione automatica
    struct AutoResult {Outcome outcome {Outcome::Pending}; QString text;};

    inline QString num (double v, int dec = 1) {return QString::number (v, 'f', dec).replace ('.', ',');}

    inline QString txSummary (Evidence const& e)
    {
      QStringList p;
      p << (e.powerSamples ? QStringLiteral ("potenza max %1 W (media %2 W)").arg (num (e.maxPowerW, 0), num (e.meanPowerW (), 0))
                           : QStringLiteral ("potenza non letta"));
      p << (e.swrSamples ? QStringLiteral ("ROS max %1").arg (num (e.maxSwr, 2)) : QStringLiteral ("ROS non letto"));
      p << (e.alcSamples ? QStringLiteral ("ALC max %1 %").arg (e.maxAlc / 10) : QStringLiteral ("ALC 0 o non letto"));
      return p.join (QStringLiteral (", "));
    }

    // lowRef: misure del passo a bassa potenza della stessa banda (solo per TxHigh)
    inline AutoResult evaluate (Step const& st, Evidence const& e, Evidence const* lowRef = nullptr)
    {
      AutoResult r;
      auto fail = [&r] (QString const& t) {r.outcome = Outcome::Failed; r.text = t;};
      auto pass = [&r] (QString const& t) {r.outcome = Outcome::Passed; r.text = t;};
      switch (st.kind)
        {
        case Kind::Cat:
          if (e.catFailures) fail (QStringLiteral ("%1 errori della radio; ultimo: %2").arg (e.catFailures).arg (e.lastFailure));
          else if (e.online && e.lastFreqHz > 0) pass (QStringLiteral ("radio collegata, frequenza letta %1 MHz").arg (num (e.lastFreqHz / 1e6, 3)));
          else r.text = QStringLiteral ("radio non ancora collegata");
          break;
        case Kind::Ptt:
          if (!e.pttSeen) r.text = QStringLiteral ("nessuna TX vista: premi «Prova PTT»");
          else if (!e.pttReleased) r.text = QStringLiteral ("TX in corso: premi di nuovo «Prova PTT»");
          else if (e.powerSamples && e.maxPowerW > 0.) pass (QStringLiteral ("PTT acceso e spento; %1").arg (txSummary (e)));
          else if (e.txSamples > 2 && !e.powerSamples && e.swrSamples)
            fail (QStringLiteral ("PTT acceso dal programma ma la radio non ha dato potenza: controlla RTS nel router"));
          else r.text = QStringLiteral ("PTT acceso e spento; potenza non letta: conferma tu che la radio è andata in TX");
          break;
        case Kind::Audio:
          if (e.lastMode == kModeDigU) pass (QStringLiteral ("radio in USB-D (DATA-USB)"));
          else if (e.lastMode == kModeUsb) fail (QStringLiteral ("radio in USB semplice: serve USB-D (Modo «Data/Pkt»), "
                                                                 "altrimenti l'audio arriva dal microfono"));
          else if (e.lastMode > 0) fail (QStringLiteral ("modo della radio non USB-D (codice %1)").arg (e.lastMode));
          else r.text = QStringLiteral ("modo della radio non ancora letto");
          break;
        case Kind::Rx:
          {
            QStringList bad, info;
            int const band = bandOf (e.lastFreqHz);
            if (e.lastFreqHz > 0 && band != st.band) bad << QStringLiteral ("la radio è su %1 MHz, non sui %2 m").arg (num (e.lastFreqHz / 1e6, 3)).arg (st.band);
            else if (e.lastFreqHz > 0 && std::abs (e.lastFreqHz / 1e6 - st.dialMHz) > 0.0005)
              info << QStringLiteral ("frequenza %1 MHz invece di %2").arg (num (e.lastFreqHz / 1e6, 4), mhzText (st.dialMHz));
            if (e.lastMode > 0 && e.lastMode != kModeDigU) bad << QStringLiteral ("radio non in USB-D");
            int const need = st.mode == QLatin1String ("FT4") ? 1 : 3;
            info << QStringLiteral ("%1 decodifiche %2").arg (e.dt.size ()).arg (st.mode);
            if (!e.dt.isEmpty ())
              {
                double const m = e.medianDt ();
                info << QStringLiteral ("DT in mezzo %1 s").arg (num (m, 2));
                if (std::abs (m) > 0.5) bad << QStringLiteral ("DT %1 s: sincronizza l'orologio del PC").arg (num (m, 2));
              }
            if (e.wavCount)
              {
                double const db = e.meanWavDb ();
                info << QStringLiteral ("livello RX %1 dB su %2 WAV").arg (num (db, 0)).arg (e.wavCount);
                if (db < 15. || db > 80.) bad << QStringLiteral ("livello RX %1 dB fuori misura (30-60)").arg (num (db, 0));
                else if (db < 30. || db > 60.) info << QStringLiteral ("livello da regolare (30-60 dB)");
                if (e.clipped > 100) bad << QStringLiteral ("audio saturato (%1 campioni al massimo)").arg (e.clipped);
              }
            if (!bad.isEmpty ()) fail (bad.join (QStringLiteral ("; ")) + QStringLiteral (" — ") + info.join (QStringLiteral (", ")));
            else if (e.dt.size () >= need) pass (info.join (QStringLiteral (", ")));
            else if (e.dt.isEmpty () && st.optional)
              {r.outcome = Outcome::Skipped; r.text = QStringLiteral ("nessuna decodifica: banda forse chiusa, si può saltare");}
            else r.text = info.join (QStringLiteral (", ")) + QStringLiteral (" (ne servono %1)").arg (need);
          }
          break;
        case Kind::TxLow:
        case Kind::TxHigh:
          {
            if (!e.txSamples) {r.text = QStringLiteral ("nessuna TX vista: premi «Accorda»"); break;}
            if (!e.pttReleased) {r.text = QStringLiteral ("TX in corso: premi di nuovo «Accorda»"); break;}
            if (e.lastFreqHz > 0 && bandOf (e.lastFreqHz) != st.band)
              {fail (QStringLiteral ("TX su %1 MHz, non sui %2 m").arg (num (e.lastFreqHz / 1e6, 3)).arg (st.band)); break;}
            QStringList bad;
            QString const sum = txSummary (e);
            if (e.swrSamples && e.maxSwr >= 2.0) bad << QStringLiteral ("ROS alto");
            if (e.alcSamples && e.maxAlc > 300) bad << QStringLiteral ("ALC alto: abbassa Vol TX o il livello della microHAM");
            if (st.kind == Kind::TxLow)
              {
                if (e.powerSamples && e.maxPowerW > 25.) bad << QStringLiteral ("potenza troppo alta per la prova bassa (10 %)");
              }
            else
              {
                if (e.powerSamples && e.maxPowerW < 40.) bad << QStringLiteral ("potenza sotto 40 W");
                if (lowRef && lowRef->swrSamples && e.swrSamples && e.maxSwr - lowRef->maxSwr > 0.3)
                  bad << QStringLiteral ("ROS cambiato rispetto alla bassa potenza (%1 → %2): antenna o cavi")
                    .arg (num (lowRef->maxSwr, 2), num (e.maxSwr, 2));
                if (lowRef && e.alcSamples && e.maxAlc > (lowRef->alcSamples ? lowRef->maxAlc : 0) + 200)
                  bad << QStringLiteral ("ALC salito rispetto alla bassa potenza: RF che rientra?");
              }
            if (!bad.isEmpty ()) fail (bad.join (QStringLiteral ("; ")) + QStringLiteral (" — ") + sum);
            else if (!e.powerSamples && !e.swrSamples)
              r.text = QStringLiteral ("TX vista ma niente letture: è spuntato «Leggere e visualizzare PWR e SWR»? Conferma tu");
            else pass (sum);
          }
          break;
        case Kind::Qso:
          if (e.qsoLogged) pass (QStringLiteral ("%1 QSO registrati (ultimo: %2)").arg (e.qsoLogged).arg (e.lastQso));
          else if (e.txLines) r.text = QStringLiteral ("%1 trasmissioni %2, nessun QSO registrato ancora").arg (e.txLines).arg (st.mode);
          else r.text = QStringLiteral ("nessuna trasmissione %1 ancora").arg (st.mode);
          break;
        }
      return r;
    }

    // --------------------------------------------------------------- verdetto
    enum class Verdict {Passed, Failed, Incomplete};

    struct VerdictInfo {Verdict verdict {Verdict::Incomplete}; QStringList failed; QStringList missing; QStringList disagree;};

    inline VerdictInfo verdict (QVector<Step> const& steps)
    {
      VerdictInfo v;
      for (auto const& s : steps)
        {
          if (s.outcome == Outcome::Failed && !s.optional) v.failed << s.title;
          if (!s.optional && (s.outcome == Outcome::Pending || s.outcome == Outcome::Skipped)) v.missing << s.title;
          bool const opOk = s.outcome == Outcome::Passed;
          if ((opOk && s.autoOutcome == Outcome::Failed) || (s.outcome == Outcome::Failed && s.autoOutcome == Outcome::Passed))
            v.disagree << s.title;
        }
      v.verdict = !v.failed.isEmpty () ? Verdict::Failed : !v.missing.isEmpty () ? Verdict::Incomplete : Verdict::Passed;
      return v;
    }

    inline QString outcomeWord (Outcome o)
    {
      switch (o)
        {
        case Outcome::Passed: return QStringLiteral ("RIUSCITO");
        case Outcome::Failed: return QStringLiteral ("NON RIUSCITO");
        case Outcome::Skipped: return QStringLiteral ("SALTATO");
        default: return QStringLiteral ("DA FARE");
        }
    }

    inline QString outcomeKey (Outcome o)
    {
      switch (o)
        {
        case Outcome::Passed: return QStringLiteral ("ok");
        case Outcome::Failed: return QStringLiteral ("ko");
        case Outcome::Skipped: return QStringLiteral ("salta");
        default: return {};
        }
    }

    inline Outcome outcomeFromKey (QString const& k)
    {
      if (k == QLatin1String ("ok")) return Outcome::Passed;
      if (k == QLatin1String ("ko")) return Outcome::Failed;
      if (k == QLatin1String ("salta")) return Outcome::Skipped;
      return Outcome::Pending;
    }

    inline QString verdictWord (Verdict v)
    {
      switch (v)
        {
        case Verdict::Passed: return QStringLiteral ("COLLAUDO RIUSCITO");
        case Verdict::Failed: return QStringLiteral ("COLLAUDO NON RIUSCITO");
        default: return QStringLiteral ("COLLAUDO NON COMPLETO");
        }
    }

    // --------------------------------------------------------------- rapporto
    inline QString report (QVector<Step> const& steps, QString const& header, QDateTime const& startUtc, QDateTime const& nowUtc)
    {
      QString r;
      auto const v = verdict (steps);
      r += QStringLiteral ("NBMODES-IC8TEM — collaudo in aria RX/TX (IC-7300 + microHAM)\n");
      r += header.trimmed () + QLatin1Char ('\n');
      r += QStringLiteral ("Inizio: %1 UTC — rapporto: %2 UTC\n")
        .arg (startUtc.toString (QStringLiteral ("yyyy-MM-dd HH:mm:ss")), nowUtc.toString (QStringLiteral ("yyyy-MM-dd HH:mm:ss")));
      r += QStringLiteral ("Il collaudo non comanda la radio e non trasmette: ogni TX l'ha avviata l'operatore.\n\n");
      r += verdictWord (v.verdict) + QLatin1Char ('\n');
      if (!v.failed.isEmpty ()) r += QStringLiteral ("Non riusciti: ") + v.failed.join (QStringLiteral ("; ")) + QLatin1Char ('\n');
      if (!v.missing.isEmpty ()) r += QStringLiteral ("Mancano (obbligatori): ") + v.missing.join (QStringLiteral ("; ")) + QLatin1Char ('\n');
      if (!v.disagree.isEmpty ()) r += QStringLiteral ("Da verificare (operatore e programma non d'accordo): ")
                                     + v.disagree.join (QStringLiteral ("; ")) + QLatin1Char ('\n');
      int n = 0;
      for (auto const& s : steps)
        {
          ++n;
          r += QLatin1Char ('\n');
          r += QStringLiteral ("%1. [%2] %3 (%4)%5\n").arg (n).arg (outcomeWord (s.outcome), s.title, s.id,
                                                                     s.optional ? QStringLiteral (", facoltativo") : QString {});
          if (s.startedUtc.isValid ()) r += QStringLiteral ("   Ora: %1 UTC\n").arg (s.startedUtc.toString (QStringLiteral ("yyyy-MM-dd HH:mm:ss")));
          r += QStringLiteral ("   Atteso: %1\n").arg (s.expected);
          if (!s.autoText.isEmpty () || s.autoOutcome != Outcome::Pending)
            r += QStringLiteral ("   Programma: [%1] %2\n").arg (outcomeWord (s.autoOutcome), s.autoText);
          if (!s.note.isEmpty ())
            {
              QString note = s.note;
              note.replace (QLatin1String ("\r\n"), QLatin1String ("\n"));
              note.replace (QLatin1Char ('\n'), QLatin1String ("\n         "));
              r += QStringLiteral ("   Nota: %1\n").arg (note);
            }
        }
      return r;
    }

    // --------------------------------------------------------------- ini senza credenziali
    // Chiavi con password, chiavi API, utenti o segreti (EQSLPasswd, EQSLUser, CloudLogApiKey, IcomLanUser,
    // NBM/QrzXml/User, NBM/Dm4x/Login, NBM/Sdr/AngelApi, access_token…): il valore diventa «(tolto)».
    // Le chiavi di QRZ/Club Log stanno nel portachiavi di Windows, non nell'ini. Nell'ini di QSettings i gruppi
    // annidati sono separati da «\» (Upload\QrzKey), nei nomi passati dal codice da «/».
    inline bool isSecretKey (QString const& key)
    {
      static QRegularExpression const re {QStringLiteral ("(passw(or)?d|api_?key|secret|token|credential|login|e?mail|"
                                                          "angelapi|cookie|session_?id|(^|[/\\\\])key$|user$)"),
                                          QRegularExpression::CaseInsensitiveOption};
      return re.match (key).hasMatch ();
    }

    inline QString sanitizeIni (QString const& ini, int * removed = nullptr)
    {
      QStringList out;
      int n = 0;
      for (auto const& line : ini.split (QLatin1Char ('\n')))
        {
          auto const eq = line.indexOf (QLatin1Char ('='));
          auto const t = line.trimmed ();
          if (eq > 0 && !t.startsWith (QLatin1Char ('[')) && !t.startsWith (QLatin1Char (';')) && isSecretKey (line.left (eq).trimmed ()))
            {
              out << line.left (eq + 1) + QStringLiteral ("(tolto)");
              ++n;
            }
          else out << line;
        }
      if (removed) *removed = n;
      return out.join (QLatin1Char ('\n'));
    }

    // --------------------------------------------------------------- ADIF della sola sessione
    // Tiene l'intestazione (fino a <EOH>) e i record con QSO_DATE+TIME_ON da «fromUtc» in poi.
    inline QString adifField (QString const& rec, QString const& name)
    {
      QRegularExpression const re {QStringLiteral ("<%1:(\\d+)(:[^>]*)?>").arg (name), QRegularExpression::CaseInsensitiveOption};
      auto const m = re.match (rec);
      if (!m.hasMatch ()) return {};
      return rec.mid (m.capturedEnd (), m.captured (1).toInt ());
    }

    inline QDateTime adifTime (QString const& rec)
    {
      auto const d = adifField (rec, QStringLiteral ("QSO_DATE"));
      auto t = adifField (rec, QStringLiteral ("TIME_ON"));
      if (t.size () == 4) t += QStringLiteral ("00");
      auto dt = QDateTime::fromString (d + t, QStringLiteral ("yyyyMMddHHmmss"));
      dt.setTimeSpec (Qt::UTC);
      return dt;
    }

    inline QString adifSince (QString const& adif, QDateTime const& fromUtc, int * count = nullptr)
    {
      QString head;
      QString body = adif;
      int const eoh = adif.indexOf (QLatin1String ("<EOH>"), 0, Qt::CaseInsensitive);
      if (eoh >= 0) {head = adif.left (eoh + 5); body = adif.mid (eoh + 5);}
      else head = QStringLiteral ("NBMODES-IC8TEM collaudo in aria\n<EOH>");
      QString out = head + QLatin1Char ('\n');
      int n = 0, pos = 0;
      while (true)
        {
          int const end = body.indexOf (QLatin1String ("<EOR>"), pos, Qt::CaseInsensitive);
          if (end < 0) break;
          QString const rec = body.mid (pos, end + 5 - pos).trimmed ();
          pos = end + 5;
          auto const t = adifTime (rec);
          if (t.isValid () && t >= fromUtc) {out += rec + QLatin1Char ('\n'); ++n;}
        }
      if (count) *count = n;
      return out;
    }

    // righe di ALL.TXT da «fromUtc» in poi
    inline QString allSince (QString const& all, QDateTime const& fromUtc, int * count = nullptr)
    {
      QStringList out;
      for (auto const& line : all.split (QLatin1Char ('\n')))
        {
          auto const a = parseAllLine (line);
          if (a.utc.isValid () && a.utc >= fromUtc.addSecs (-60)) out << line;
        }
      if (count) *count = out.size ();
      return out.join (QLatin1Char ('\n')) + (out.isEmpty () ? QString {} : QStringLiteral ("\n"));
    }
  }
}

#endif
