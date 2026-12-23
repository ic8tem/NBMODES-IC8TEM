#ifndef NBM_CROSSBAND_HPP
#define NBM_CROSSBAND_HPP

// IC8TEM-Claude (5/12, B2): coppie RX/TX su bande diverse (satelliti QO-100 e RS-44, split
// 160 m Asia). Solo calcoli puri, senza radio ne' finestre: li usano MainWindow, il dialogo
// Crossband e i test (tests/unit/common/test_nbm_crossband.cpp).
//
// Idea: la frequenza di TX che il programma darebbe senza crossband (dial RX + XIT) passa per
// una funzione f():
//   - Offset (QO-100, 160 m Asia):  f(x) = x + valore          (non invertente)
//   - Inverting (RS-44):            f(x) = valore - x          (invertente, valore = somma up+down)
// La stessa f() da' la frequenza RF di salita: uplink = f(dial RX + audio TX).
// Con l'invertente la salita va in LSB (in USB i toni FT8 arriverebbero capovolti in discesa):
// con TX in LSB e dial TX = f(dial RX + XIT) il segnale scende proprio a dial RX + audio TX.

#include <QString>
#include <QVector>
#include <QtGlobal>

namespace nbm
{
  namespace crossband
  {
    enum class Kind { Offset, Inverting };

    struct Profile
    {
      QString id;           // chiave nelle impostazioni (NBM/Crossband/Profile)
      QString name;         // nome mostrato (non tradotto: sigle e frequenze)
      Kind kind {Kind::Offset};
      qint64 rxDial {0};    // dial RX tipico (Hz), dove porta «Vai»
      qint64 value {0};     // Offset: TX = x + value; Inverting: TX = value - x (Hz)
      qint64 rxLow {0};     // finestra del dial RX in cui la coppia e' attiva (Hz)
      qint64 rxHigh {0};
      qint64 txLow {0};     // salita ammessa (RF, Hz); 0 = nessun controllo
      qint64 txHigh {0};
      QString satName;      // SAT_NAME ADIF; vuoto = non e' un satellite (niente PROP_MODE SAT)
    };

    // f(): frequenza di TX corrispondente a una frequenza "lato RX" x (Hz)
    inline qint64 map (Profile const& p, qint64 x)
    {
      return p.kind == Kind::Inverting ? p.value - x : x + p.value;
    }

    // la coppia vale solo con il dial RX nella sua finestra (fuori, es. su 20 m, tutto normale)
    inline bool engaged (Profile const& p, qint64 rxDial)
    {
      return rxDial > 0 && p.rxLow > 0 && rxDial >= p.rxLow && rxDial <= p.rxHigh;
    }

    // dial TX da comandare alla radio: f(dial RX + XIT)
    inline qint64 txDial (Profile const& p, qint64 rxDial, qint64 xit)
    {
      return map (p, rxDial + xit);
    }

    // RF di salita del segnale con audio TX txAudio (Hz)
    inline qint64 uplink (Profile const& p, qint64 rxDial, int txAudio)
    {
      return map (p, rxDial + txAudio);
    }

    // RF di discesa (dove ci si sente): dial RX + audio
    inline qint64 downlink (qint64 rxDial, int audio) { return rxDial + audio; }

    // salita dentro il trasponder? (un FT8 largo ~50 Hz deve starci tutto)
    inline bool uplinkInRange (Profile const& p, qint64 rf, int width = 50)
    {
      if (rf <= 0) return false;
      if (!p.txLow && !p.txHigh) return true;
      return p.kind == Kind::Inverting
        ? rf - width >= p.txLow && rf <= p.txHigh      // in LSB il segnale sta sotto la portante
        : rf >= p.txLow && rf + width <= p.txHigh;
    }

    // perche' la TX e' rifiutata ("" = va bene). Testi per il registro (italiano).
    // splitMode: Split operation Rig o Fake It; txNominal: dial TX attuale del programma;
    // xit: scostamento audio in uso (m_operatingFrequency.audioOffset ()).
    // tolerance: scarto ammesso fra dial TX e quello calcolato (0 all'avvio; durante la TX la
    // rilettura dalla radio puo' arrotondare di qualche Hz, quel che conta e' la banda giusta)
    // IC8TEM-Claude (11/12, voce 300, IT9FTP: «una funzione sat con split libero in modo che l'rtx sia visto
    // solo come porta COM cui mandare il segnale di trasmissione e la qrg quella corretta dello split o del
    // transponder»): freeSplit = il programma non comanda la frequenza di TX (Radio «Nessuna» col PTT
    // DTR/RTS o VOX). Niente split richiesto e niente confronto col dial TX
    // (non e' nostro: rifiutare la TX per uno scarto di lettura faceva perdere il QSO a meta'); resta il
    // controllo della salita dentro il trasponder.
    // catRig: radio comandata via CAT (non «None»). Revisione di rel1100 (11/12): in split libero con una radio
    // CAT il programma comanda comunque lo split: spegnendo Monitor applyMonitorEffects -> sync_transceiver
    // (..., false) -> transceiver_tx_frequency (0) -> HamlibTransceiver::do_tx_frequency (0) manda
    // rig_set_split_vfo (RIG_SPLIT_OFF), annulla lo split fatto a mano sulla radio e la TX va sul VFO A (la
    // frequenza di RX), fuori trasponder e senza avviso. IT9FTP vuole la radio «solo come porta COM»: si chiede
    // Radio «None» (PTT DTR/RTS o VOX) invece di confrontare la frequenza letta dalla radio con la salita (quel
    // confronto riporterebbe i rifiuti per scarti di lettura che lo split libero toglie).
    // IC8TEM-Claude (22/12, voce 659, IC8TEM: «qo-100 deve essere trattato come una banda»): radioOnUplink = riceve l'SDR e
    // la radio sta sulla salita anche col VFO di ricezione. Lo split non serve (prima la TX era rifiutata finche' non lo si
    // accendeva nelle Impostazioni): a split spento txNominal e' il dial della radio, che deve essere la salita del dial RX
    inline QString txRefusal (Profile const& p, bool splitMode, qint64 rxDial, qint64 xit,
                              qint64 txNominal, int txAudio, qint64 tolerance = 0,
                              bool rigModeControlled = false, bool freeSplit = false,
                              bool catRig = false, bool radioOnUplink = false)
    {
      if (!engaged (p, rxDial)) return {};
      if (freeSplit)
        {
          if (catRig)
            return QStringLiteral ("split libero con una radio via CAT: serve Radio \"None\" in Impostazioni > Radio (PTT DTR/RTS o VOX)");
          // revisione 11/12: con lo split acceso (Rig o Fake It) il programma manderebbe comunque un dial TX
          // (RX + XIT, senza la coppia): con Fake It e una radio CAT la TX andrebbe sulla media frequenza di
          // discesa (es. 432,540 invece di 432,040), fuori trasponder, e col Rig il VFO B regolato a mano verrebbe
          // sovrascritto. In split libero lo split va spento (con la radio «None» lo e' sempre)
          if (splitMode)
            return QStringLiteral ("split libero con lo Split operation acceso: serve Split operation \"None\" in Impostazioni > Radio");
          // con l'invertente la salita va in LSB: se il programma mette USB sulla radio (Modo via CAT) i toni
          // arriverebbero capovolti anche in split libero
          if (p.kind == Kind::Inverting && rigModeControlled)
            return QStringLiteral ("trasponder invertente: serve Modo \"Nessuno\" in Impostazioni > Radio e la salita in LSB");
          auto const up = uplink (p, rxDial, txAudio);
          if (!uplinkInRange (p, up))
            return QStringLiteral ("la salita %1 Hz e' fuori dal trasponder (%2-%3 Hz)")
              .arg (up).arg (p.txLow).arg (p.txHigh);
          return {};
        }
      if (!splitMode && !radioOnUplink)
        return QStringLiteral ("manca lo Split operation (Rig o Fake It) in Impostazioni > Radio");
      // rigModeControlled: Impostazioni > Radio > Modo USB o Data/Pkt; Hamlib lo mette anche sul
      // VFO di TX dello split, cosi' la salita del trasponder invertente andrebbe in USB (toni capovolti)
      if (p.kind == Kind::Inverting && rigModeControlled)
        return QStringLiteral ("trasponder invertente: serve Modo \"Nessuno\" in Impostazioni > Radio e la salita in LSB");
      auto const want = txDial (p, rxDial, splitMode ? xit : 0);
      if (want <= 0) return QStringLiteral ("frequenza di TX calcolata non valida");
      if (txNominal - want > tolerance || want - txNominal > tolerance)
        return QStringLiteral ("la radio non e' ancora sulla frequenza di TX %1 Hz (ora %2 Hz)")
          .arg (want).arg (txNominal);
      if (!uplinkInRange (p, uplink (p, rxDial, txAudio)))
        return QStringLiteral ("la salita %1 Hz e' fuori dal trasponder (%2-%3 Hz)")
          .arg (uplink (p, rxDial, txAudio)).arg (p.txLow).arg (p.txHigh);
      return {};
    }

    // le coppie note (frequenze da docs/REQUISITI-IC8TEM.md, B2)
    inline QVector<Profile> builtIn ()
    {
      QVector<Profile> v;
      // QO-100 trasponder a banda stretta: salita 2400,000-2400,500, discesa 10489,500-10490,000
      // (non invertente, discesa = salita + 8089,500 MHz)
      v.append ({QStringLiteral ("qo100-ft8"), QStringLiteral ("QO-100 FT8 (TX 2400.040 / RX 10489.540)"),
                 Kind::Offset, 10489540000LL, -8089500000LL, 10489500000LL, 10490000000LL,
                 2400000000LL, 2400500000LL, QStringLiteral ("QO-100")});
      v.append ({QStringLiteral ("qo100-ft4"), QStringLiteral ("QO-100 FT4 (TX 2400.044 / RX 10489.544)"),
                 Kind::Offset, 10489544000LL, -8089500000LL, 10489500000LL, 10490000000LL,
                 2400000000LL, 2400500000LL, QStringLiteral ("QO-100")});
      // RS-44: salita 145,935-145,995, discesa 435,610-435,670, invertente:
      // il bordo basso della salita torna sul bordo alto della discesa -> somma 581,605 MHz
      v.append ({QStringLiteral ("rs44"), QStringLiteral ("RS-44 (TX 145.935-145.995 / RX 435.610-435.670, inverting)"),
                 Kind::Inverting, 435612000LL, 145935000LL + 435670000LL, 435610000LL, 435670000LL,   // voce 660: FT4, salita 145,993
                 145935000LL, 145995000LL, QStringLiteral ("RS-44")});
      // 160 m Asia/Corea: RX 1908, TX 1840 kHz (stessa banda, split di -68 kHz)
      v.append ({QStringLiteral ("160asia"), QStringLiteral ("160 m Asia (TX 1840 / RX 1908 kHz)"),
                 Kind::Offset, 1908000LL, -68000LL, 1905000LL, 1912000LL,
                 1810000LL, 2000000LL, QString {}});
      return v;
    }

    // frequenze del QSO per il log (ADIF FREQ/BAND = salita, FREQ_RX/BAND_RX = discesa, SAT_NAME)
    struct LogFrequencies
    {
      qint64 freq {0};      // FREQ: dove ho trasmesso (salita per i satelliti)
      qint64 freqRx {0};    // FREQ_RX: dove ho ricevuto; 0 = QSO normale (niente campi satellite)
      QString satName;      // SAT_NAME; vuoto = niente PROP_MODE SAT (split 160 m)
    };

    // IC8TEM-Claude (11/12, voce 300, IT9FTP: «il programma vede la frequenza dell rtx a 432 e quindi mi manda a
    // log un collegamento a 70cm piuttosto che a 13cm dei 2400»). Prima i campi satellite c'erano solo con la
    // coppia di Strumenti › Crossband attiva (e lo split acceso): con la coppia spenta un QSO sul dial di
    // discesa QO-100 (10489,500-10490,000) andava nel log come 3cm senza salita ne' SAT, e uno sul dial di
    // salita (2400,000-2400,500, offset TX del transverter) come 13cm senza discesa. Quei due tratti esistono
    // solo via QO-100 (il 13cm terrestre a banda stretta e' a 2320), quindi la coppia si ricava da sola.
    // engagedProfile: la coppia attiva (nullptr se spenta o fuori finestra); audio = audio TX.
    // IC8TEM-Claude (16/12, voce 443, IC8TEM: «Tutte e tre», idea dal WSJT-X QO-100 di PA1HD): audioRx = audio di
    // ricezione (cursore RX). FREQ_RX e' dove ho ricevuto: prima era dial + audio TX, sbagliato fino a 2-3 kHz quando
    // TX e RX sono separati (Hold Tx Freq, TX su un buco libero). FREQ resta dial + audio TX. audioRx < 0 = come
    // prima (audio TX), per chi non sa l'audio RX (slot della Multi Answer).
    inline LogFrequencies logFrequencies (Profile const * engagedProfile, qint64 rxDial, int audio, int audioRx = -1)
    {
      if (audioRx < 0) audioRx = audio;
      LogFrequencies r;
      r.freq = rxDial + audio;
      if (rxDial <= 0) return r;
      if (engagedProfile)
        {
          auto const up = uplink (*engagedProfile, rxDial, audio);
          if (up > 0)
            {
              r.freqRx = downlink (rxDial, audioRx);
              r.freq = up;
              r.satName = engagedProfile->satName;
            }
          return r;
        }
      for (auto const& q : builtIn ())
        {
          if (q.id != QLatin1String {"qo100-ft8"}) continue;
          if (engaged (q, rxDial))                                  // dial sulla discesa (RX)
            {
              r.freqRx = downlink (rxDial, audioRx);
              r.freq = uplink (q, rxDial, audio);
              r.satName = q.satName;
            }
          else if (rxDial >= q.txLow && rxDial <= q.txHigh)         // dial sulla salita (TX)
            {
              r.freqRx = rxDial + audioRx - q.value;                // non invertente: discesa = salita - valore
              r.satName = q.satName;
            }
          break;
        }
      return r;
    }

    // IC8TEM-Claude (22/12, voce 553, DK5EW: «QSO qrg RX=TX for logging. example: RX FT8 QRG 144.174 - logging 144.176.2.
    // Better allways log 144.174»): con l'opzione «Registra la frequenza del dial» FREQ e' la dial RX, senza l'audio TX.
    // Solo per i QSO senza coppia crossband ne' satellite (FREQ_RX vuota): li' FREQ e' la salita che LoTW vuole
    inline LogFrequencies dialOnly (LogFrequencies r, qint64 rxDial, bool on)
    {
      if (on && rxDial > 0 && !r.freqRx && r.satName.isEmpty ()) r.freq = rxDial;
      return r;
    }

    // coppia personale: finestra RX di +-250 kHz attorno al dial scelto
    inline Profile custom (Kind kind, qint64 rxDial, qint64 value, qint64 txLow, qint64 txHigh,
                           QString const& satName)
    {
      return {QStringLiteral ("custom"), QStringLiteral ("Custom"), kind, rxDial, value,
              rxDial - 250000, rxDial + 250000, txLow, txHigh, satName.trimmed ().toUpper ()};
    }
  }
}

#endif
