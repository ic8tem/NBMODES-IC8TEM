// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (D5): ponte verso i decoder MS di MSHV (LZ2HV) – FSK441, FSK315, JTMS, ISCAT-A/B,
// JT6M. Il decoder (117 MB di buffer) si crea solo quando serve e si libera con release ().
// L'audio di NBMODES (12000 Hz) si ricampiona a 11025 Hz per i modi FSK/JTMS/ISCAT/JT6M di MSHV.
#ifndef NBM_MSHV_ENGINE_HPP
#define NBM_MSHV_ENGINE_HPP

#include <QObject>
#include "NbmFsk441Rx.hpp"   // voce 906
#include <QString>
#include <QStringList>
#include <QVector>
#include <vector>
#include "NbmApFilter.hpp"

class DecoderMs;

namespace nbm
{
  class MshvEngine final : public QObject
  {
    Q_OBJECT
  public:
    explicit MshvEngine (QObject * parent = nullptr);
    ~MshvEngine () override;
    static QStringList modes ();             // nomi dei modi disponibili
    static int mshvModeId (QString const&);  // id del modo in MSHV (-1 se non c'e')
    // NBMODES voce 9e: somma delle trame MSK144/MSK40 dentro lo stesso ping (false = solo trame singole)
    static void setMskFrameSum (bool on);
    bool setMode (QString const& name);
    QString mode () const {return mode_;}
    // IC8TEM-Claude (22/12, voce 551): modo delle righe che arrivano da "decoded", cioe' quello della decodifica partita.
    // Dopo un clic su un altro modo mode () e' gia' quello nuovo, ma le righe in arrivo sono ancora del vecchio
    QString rowMode () const {return runMode_.isEmpty () ? mode_ : runMode_;}
    // un periodo intero (fine periodo) o una zona cliccata (sinistro = stretta, destro = doppia)
    // IC8TEM-Claude (5/12, T3 multimodo): mode = modo di questo periodo (vuoto = quello attuale). Il motore cambia
    // modo in MSHV solo a thread fermo (DecoderMs::setMode distrugge i piani FFT che il thread potrebbe usare ancora)
    void decodePeriod (short const * samples12k, int n, QString const& utc, QString const& mode = {});
    void decodePick (short const * samples12k, int n, double t0, double t1, bool wide, QString const& utc, bool live = false);   // live: partita da sola, non un clic
    void setAllowMsk144 (bool on) {allowMsk144_ = on;}   // secondo canale SDR: anche MSK144 col decoder di MSHV
    // IC8TEM-Claude (5/12, filtro a priori, revisione): FT8/FT4/FT2 di MSHV stampano la marca a priori ("AP7") in una
    // colonna a parte che prima si perdeva. Ora va in "decoded" come "a7" e, con il filtro a priori acceso, un motore
    // "filtrato" (di serie: banda larga, secondo canale SDR) lascia passare una riga a priori solo se lo stesso
    // messaggio dello stesso ambito e' gia' stato decodificato in un altro periodo (ApRepeatGate; le "a7" mai).
    // La fase tardiva non e' filtrata qui: trattiene e mostra dopo con il filtro a priori completo.
    void setApGated (bool on) {apGated_ = on;}
    void setApScope (QString const& scope) {apScope_ = scope;}   // canale (banda larga: dial e modo del periodo)
    void setApDialHz (qint64 hz) {apDialHz_ = hz;}   // IC8TEM-Claude (6/12): filtro a priori spento di serie dai 50 MHz
    // IC8TEM-Claude (17/12, voce 483 seguito, IC8TEM: «Decodifica sempre fino a 4000 Hz»): limite alto in Hz di
    // FT8/FT4/FT2/Q65 di MSHV, dato al decoder a ogni periodo; 0 = quello di serie di MSHV (200-3200 Hz). La fase
    // tardiva e il secondo canale SDR prendono quello del decoder principale (almeno 4000 Hz)
    void setDecodeHighHz (int hz) {decodeHighHz_ = hz;}
    void release ();                          // libera il decoder (cambio a un modo non MSHV)
    // IC8TEM-Claude (10/12, voce 110): FSK441/FSK315, soglia dei ping (dB, -2..+6, MSHV +1) e testo parziale dei ping
    // corti. Vale da subito e a ogni cambio di modo; negli altri modi il decoder torna ai valori di MSHV. Le righe
    // parziali arrivano in decoded con apTag "p" (nei modi MS la marca a priori non c'e')
    void setFskRx (int thresholdDb, bool partial);
    // IC8TEM-Claude (10/12, voce 150): FSK441, somma dei ping deboli dello stesso periodo (accesa di serie, comune a
    // tutti i motori) e nominativi del QSO in corso per il vincolo (vuoti = nessun vincolo; solo il motore della radio).
    // Le righe sommate arrivano in decoded con apTag "a" e il messaggio che finisce con « ★»
    static void setFskAccum (bool on);
    void setFskQso (QString const& myCall, QString const& hisCall) {qsoMy_ = myCall; qsoHis_ = hisCall;}
    // IC8TEM-Claude (11/12, voce 210, IC8TEM: «idea interessante, manda a compilare»): FSK441, scarto dei ping corti,
    // piatti e senza i 4 toni (impulsi a larga banda) prima della decodifica (lib/nbm_impulse_reject.hpp). Statico di
    // DecoderMs letto dal thread del decoder: vale dal ping dopo
    static void setFskImpulseReject (bool on);
    static std::vector<int> resample12kTo11025 (short const * x, int n);
    // IC8TEM-Claude (11/12, voce 220, IC8TEM: «ti indico da 220 a 225»): «S Limit» di MSHV per JTMS, ISCAT e JT6M (dB,
    // limiti in NbmMshvSettings.hpp). Comune a tutti i motori; FSK441/FSK315 restano sulla loro soglia (setFskRx)
    static void setSLimit (QString const& mode, int db);
    static int sLimit (QString const& mode);
    // IC8TEM-Claude (11/12, voce MSHV 231): MSK144 col decoder di MSHV (doppia passata, solo MSHV, MSKMS, secondo canale):
    // le caselle «Sh» e «SWL» della scheda MSK144
    static void setMskRx (bool shortMsgs, bool swl);

    // IC8TEM-Claude (5/12, MS-dB): dB MSK144 di MSHV -> scala di WSJT-X, per la doppia passata.
    // MSHV (detectmsk144, decoder del periodo) da' il dB a passi di 2 tra -4 e +24: 6*log10(metrica)-9,
    // con la metrica di rivelazione divisa per il suo 25-esimo percentile sul periodo (il quarto piu'
    // quieto), oppure, se i candidati sono pochi, il rapporto picco/media dei toni nella finestra di 72 ms.
    // mskrtd di WSJT-X lo misura rispetto al rumore dei blocchi senza decodifica (-8..+24).
    // Tabella dalla misura offline nbm_msk144_dbcal (tools/mshv_ms/msk144_dbcal.cpp) su 244 ping in
    // comune: 242 periodi simulati con un solo ping (msk144sim, larghezze 0,02-0,15 s, SNR -8..+24 dB,
    // 3-13 posizioni nel periodo) e 2 periodi reali (samples/MSK144). Mediana del dB WSJT-X per ogni
    // dB MSHV, resa monotona: scarto rms 3,4 dB (8,7 dB senza correzione), 89% entro +-4 dB.
    // -4 (il minimo di MSHV) va a 0 e non alla mediana 2: una riga solo MSHV e' quasi sempre un ping al
    // limite per WSJT-X (sui ping singoli WSJT-X decodifica segnali 2-4 dB piu' deboli di MSHV).
    // Limite noto: se il segnale occupa quasi tutto il periodo (14 ping sovrapposti di msk144sim, cioe'
    // un segnale quasi continuo) MSHV sta solo 3-5 dB sotto WSJT-X e la tabella corregge ~2 dB di troppo
    // (scarto rms 4,8 dB contro 7,5 senza correzione): anche li' resta meglio che non correggere.
    static int msk144DbToWsjtx (int dbMshv)
    {
      static int const tab[] {0, 4, 9, 12, 15, 16, 17, 19, 20, 21, 22, 24, 24, 24, 24};   // MSHV -4, -2, ..., +24
      int const n = int (sizeof tab / sizeof tab[0]);
      if (dbMshv <= -4) return tab[0];
      if (dbMshv >= 24) return tab[n - 1];
      // il decoder del periodo da' solo valori pari; un dispari (non previsto) va a meta' tra i due gradini
      int const i = (dbMshv + 4) / 2;
      return (dbMshv % 2) ? (tab[i] + tab[i + 1] + 1) / 2 : tab[i];
    }
    static char const * msk144DbCalibrationText ()
    {
      return "tabella MSHV -4/-2/0/2/4/6/8/10/12/14/16/18/20+ -> 0/4/9/12/15/16/17/19/20/21/22/24/24 dB";
    }

    // utc, t (s), durata (ms), dB, DF (Hz), messaggio, marca a priori ("a7", vuota se non a priori; solo FT8/FT4/FT2)
    Q_SIGNAL void decoded (QString const& utc, double t, int ms, int db, int df, QString const& message, bool picked,
                           QString const& apTag);
    // voce 713: il periodo non e' stato decodificato (il sistema non da' il thread, errore interno); arriva subito prima di
    // finished: zero righe qui non vuol dire «niente segnali»
    Q_SIGNAL void periodSkipped (QString const& utc);
    Q_SIGNAL void finished ();               // fine di una decodifica (per mettere in fila piu' periodi o canali)
    bool busy () const {return busy_;}
    // IC8TEM-Claude (11/12, voce 210): l'ultima richiesta e' un clic sul display (decodePick), non un periodo intero
    bool picking () const {return picking_;}
    bool threadBusy () const;   // voce 210: il thread di MSHV sta ancora decodificando
    // IC8TEM-Claude (22/12, voce 551): thread di decodifica di MSHV ancora vivi in tutto il processo (per la chiusura)
    static int liveThreads ();
    QString runningUtc () const;   // voce 210: periodo che il thread sta decodificando (vuoto se fermo)

  private:
    void ensure ();
    void startDecode (QString const& utc, int istart, int side, int attempt, int gen);   // IC8TEM-Claude (5/12, T3): riprova se il thread non ha finito
    DecoderMs * dec_ {nullptr};
    QString mode_;
    bool picking_ {false};
    bool allowMsk144_ {false};
    bool busy_ {false};
    bool apGated_ {true};
    QString apScope_;
    qint64 apDialHz_ {0};   // frequenza del canale (0 = non nota: vale l'interruttore)
    int decodeHighHz_ {0};   // voce 483 (seguito): 0 = banda di serie di MSHV
    ApRepeatGate apGate_;
    // comuni a tutti i motori (radio e secondo canale SDR): i parziali sono statici di DecoderMs
    static int fskThresholdDb_;
    int fskAutoDb_ {fsk441rx::kThresholdDefault};   // voce 906: soglia «Auto» dell'ultimo periodo di questo motore
    static bool fskPartial_;
    static bool fskAccum_;
    static int sLimitJtms_, sLimitIscat_, sLimitJt6m_;   // voce 220
    static bool mskShort_, mskSwl_;                      // voce MSHV 231
    QString qsoMy_, qsoHis_;
    void applyFskRx ();
    int pendingEnds_ {0};   // voce 943: decodifiche partite di cui non e' ancora arrivata la fine
    int gen_ {0};   // IC8TEM-Claude (5/12, T3): richiesta in attesa del thread di MSHV
    QString reqMode_;   // IC8TEM-Claude (5/12, T3): modo con cui e' stato preparato buf_
    int modeSerial_ {0};   // IC8TEM-Claude (5/12, T3 multimodo): cresce a ogni setMode/release da fuori
    int reqSerial_ {0};    // modeSerial_ al momento della richiesta: se cambia durante l'attesa, la richiesta e' vecchia
    QString runUtc_;       // voce 210: utc dell'ultima decodifica partita davvero
    QString runMode_;      // voce 551: e il suo modo
    int runGen_ {-1};      // IC8TEM-Claude (5/12, T3 multimodo): gen_ della decodifica partita davvero in MSHV
    // IC8TEM-Claude (12/12, log di IZ7NLJ): clic arrivato mentre la decodifica del periodo aspettava il thread o
    // girava: parte dopo la fine del periodo, invece di sostituirlo
    struct PendingPick
    {
      std::vector<int> buf;
      QString utc;
      int istart {0};
      int side {0};
      int serial {-1};
      bool valid {false};
      bool live {false};   // voce 943: partita da sola, non un clic dell'operatore
    };
    PendingPick pendingPick_;
    // voce 943, seguito: il ping in decodifica, per farlo ripartire se il periodo gli passa avanti
    QString pickUtc_;
    int pickIstart_ {0};
    int pickSide_ {0};
    bool pickLive_ {false};
    bool pickResumed_ {false};
    bool averagingPick () const;
    void notePick (QString const& utc, int istart, int side, bool live, bool resumed);
    qint64 busySinceMs_ {0};
    void startPendingPick ();
    std::vector<int> buf_;
  };
}

#endif
