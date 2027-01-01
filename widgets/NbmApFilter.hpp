// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (5/12, filtro a priori): richiesta IC8TEM. Una decodifica a priori (FT8/FT4/FST4/JT65 "a1".."a9",
// Q65 "q1".."q3") prima di essere mostrata deve essere confermata: il mittente e' attivo su PSKReporter negli
// ultimi 5 minuti (una sola richiesta per tutta la banda, non una per nominativo), oppure lo stesso messaggio torna
// in un altro periodo entro i due successivi (anche decodificato normalmente). Fino ad allora la riga resta
// "in attesa" (solo ALL.TXT); poi viene mostrata con la marca della conferma oppure resta "dubbia".
// Esenti: i messaggi del corrispondente del QSO in corso indirizzati a me (l'auto-sequenza non si ritarda).
// Questo file e' solo logica (QtCore, orologio passato dal chiamante): niente rete ne' finestre, si prova a parte.
#ifndef NBM_AP_FILTER_HPP
#define NBM_AP_FILTER_HPP

#include <functional>

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QMap>
#include <QMultiHash>
#include <QSet>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QXmlStreamReader>

namespace nbm
{
  // IC8TEM-Claude (5/12, filtro a priori): marca AP della riga del decoder ("a1".."a9", "a13" JT65 con media,
  // "q1".."q3" Q65 anche con media e '#'); vuota se la decodifica non e' a priori ("q0", "d", nessuna marca)
  QString apTagOf (QString const& rawLine);
  // chiave della statistica: "a1".."a9", "q1".."q3" (senza cifra della media ne' '#')
  QString apTagKey (QString const& tag);

  // nominativo base (senza prefisso/suffisso con la barra): EA8/DL1ABC -> DL1ABC, K1ABC/P -> K1ABC
  QString apBaseCall (QString const& call);

  struct ApParties
  {
    QString sender;          // chi trasmette (vuoto se il messaggio non lo dice)
    QStringList to;          // a chi e' indirizzato (1 o 2 nominativi; "CQ"/"QRZ"/"DE" non contano)
    bool cq {false};
    bool hashed {false};     // mittente "<...>" non risolto: non si puo' verificare su PSKReporter
    bool verifiable () const {return !sender.isEmpty () && !hashed;}
  };
  // mittente e destinatari dal testo del messaggio (senza marca AP)
  ApParties apPartiesOf (QString const& message);

  // messaggio normalizzato per riconoscere la ripetizione (senza marca AP, '?', parentesi angolari, spazi doppi)
  QString apMessageKey (QString const& message);

  // IC8TEM-Claude (5/12, filtro a priori): lettura a pezzi della risposta XML di retrieve.pskreporter.info
  // (la risposta puo' essere grande: si legge mentre arriva e si tiene solo l'insieme dei mittenti)
  class ApPskParser
  {
  public:
    void reset ();                           // nuova risposta (QXmlStreamReader non si copia)
    void feed (QByteArray const& chunk);
    void finish ();                          // fine dei dati: errori veri restano, "documento incompleto" no
    bool ok () const {return !error_ && root_;}
    QString errorText () const {return errorText_;}
    QSet<QString> const& senders () const {return senders_;}   // nominativi completi e base, maiuscoli
    int reports () const {return reports_;}
    qint64 oldestFlowS () const {return oldest_;}
    qint64 newestFlowS () const {return newest_;}
    // IC8TEM-Claude (5/12, filtro a priori, revisione): <maxFlowStartSeconds> del server (il suo "adesso"); 0 se manca
    qint64 maxFlowS () const {return maxFlow_;}
  private:
    void pump ();
    QXmlStreamReader r_;
    QSet<QString> senders_;
    int reports_ {0};
    qint64 oldest_ {0};
    qint64 newest_ {0};
    qint64 maxFlow_ {0};
    bool root_ {false};
    bool error_ {false};
    QString errorText_;
  };

  enum class ApOutcome
  {
    Waiting,          // trattenuta, aspetta PSKReporter o la ripetizione
    ShownActive,      // mostrata subito: mittente gia' nell'elenco PSKReporter fresco
    ConfirmedPsk,     // mostrata dopo: confermata da una risposta PSKReporter arrivata dopo
    ConfirmedRepeat,  // mostrata: stesso messaggio in un altro periodo
    QsoExempt,        // mostrata subito: corrispondente del QSO in corso che scrive a me
    Trusted,          // mostrata subito: nominativo fidato per questa sessione
    FilterOff,        // mostrata: filtro spento
    Doubtful,         // mai confermata: non mostrata
    ReleasedByHand    // mostrata a mano dalla finestra Benchmark
  };
  QString apOutcomeName (ApOutcome);         // nome italiano per il registro
  // IC8TEM-Claude (22/12, voce 522, registri di IW2DNI e IK0NHT): «filtro spento» vuol dire che il filtro non si e'
  // occupato della riga (spento, o segnale sopra la soglia): 3550 righe su 5140 del filtro, che non dicono niente
  inline bool apWorthALine (ApOutcome o) {return ApOutcome::FilterOff != o;}

  struct ApDecode
  {
    QString line;           // riga del decoder com'e' (con la marca AP)
    QString utc;            // periodo (hhmmss o hhmm)
    QString mode;
    QString tag;            // da apTagOf
    QString message;        // testo del messaggio senza marca
    QString band;           // banda e modo correnti, per sapere se l'elenco PSKReporter vale ancora
    int freq {0};
    int snr {0};
    int periodS {15};
    qint64 dialHz {0};      // IC8TEM-Claude (6/12): frequenza del periodo della riga (filtro dai 50 MHz in su)
    bool mtdFt8 {false};    // voce 895, seguito: dB del multithread FT8, dal 31/12 quelli di WSJT-X
  };

  constexpr int kApHoldDefaultDb = -22;
  constexpr int kApHoldMtdFt8Db = -25;   // il minimo che il multithread mostra (lib/ft8var/nbm_ft8_snr.f90)

  // IC8TEM-Claude (31/12, voce 895 seguito, regola di IC8TEM «solo aggiunte, mai righe perse»): coi dB di WSJT-X i segnali
  // deboli del multithread segnano fino a 6 dB in meno e la soglia di serie ne tratteneva 11 su 36 invece di 3. Fra i dB di
  // prima e quelli nuovi non c'e' una corrispondenza fissa: solo col minimo non se ne trattiene mai piu' di prima. Una soglia
  // scelta a mano resta quella
  inline int apHoldThreshold (int chosen, ApDecode const& d)
  {
    return chosen == kApHoldDefaultDb && d.mtdFt8 ? kApHoldMtdFt8Db : chosen;
  }

  struct ApContext
  {
    QString myCall;
    QString dxCall;         // corrispondente del QSO in corso (vuoto se nessun QSO)
    // IC8TEM-Claude (5/12, filtro a priori, revisione): altri QSO in corso (stazioni negli slot di Multi Answer,
    // bersaglio della MA): anche le loro risposte indirizzate a me non si trattengono
    QStringList qsoCalls;
    bool filterOn {true};
    // IC8TEM-Claude (5/12, soglia a priori): si trattengono solo le a priori piu' deboli di questa soglia (dB);
    // 100 = tutte (prove automatiche). Il programma usa NBM/ApFilter/HoldBelowSnr, predefinito -22.
    int holdBelowSnr {100};
    // IC8TEM-Claude (22/12, voce 646, IC8TEM: «bypass supera tutte le filtrazioni a prescindere»): con Bypass la riga
    // trattenuta si vede subito, in grigio con la marca [BYP]. Per tutto il resto resta trattenuta: niente sequenza,
    // risposte e spot finche' non e' confermata
    bool bypass {false};
    // IC8TEM-Claude (1/1, voce 938): senza un elenco PSKReporter fresco le trattenute indirizzate a me si vedono; in Fox no
    bool showUnverified {true};
  };

  // marche delle righe che si vedono ma restano trattenute: [BYP] per il Bypass (voce 646), [?] indirizzata a me senza un
  // elenco PSKReporter fresco (voce 938): grigia, e non e' un «ti chiama» (niente avvisi, risposte, Multi Answer, log)
  inline QString apUnverifiedMark () {return QStringLiteral ("[?]");}
  inline bool apHeldMark (QString const& mark) {return mark == QLatin1String ("[BYP]") || mark == apUnverifiedMark ();}

  // voce 646: la stessa soglia nella finestra Benchmark e nel pannello «Altro» (li' andava da -24 a 0)
  constexpr int kApHoldMinDb = -30;
  constexpr int kApHoldMaxDb = 30;

  struct ApEntry
  {
    quint64 id {0};
    qint64 heldMs {0};
    qint64 decidedMs {0};
    ApDecode d;
    QString key;
    ApParties parties;
    ApOutcome outcome {ApOutcome::Waiting};
    QString reason;
    bool pskChecked {false};   // una risposta (o un errore) di PSKReporter posteriore alla decodifica e' gia' arrivata
    bool seen {false};         // voce 646: mandata a schermo, in grigio, per il Bypass (o voce 938)
    bool toMe {false};         // voce 938: indirizzata a me
    // voce 597, seguito: puo' essere la prima riga che si vede del suo periodo. Confermata dopo piu' di un minuto no: con «Nuovo
    // periodo in alto» la vista ripartirebbe da lei, e il periodo in corso sparirebbe
    bool startsPeriod (qint64 nowMs) const {return nowMs - heldMs < 60000;}
  };

  struct ApCounts
  {
    int total {0}, shownActive {0}, confirmedPsk {0}, confirmedRepeat {0}, qsoExempt {0}, trusted {0},
      filterOff {0}, waiting {0}, doubtful {0}, releasedByHand {0};
  };

  struct ApResult
  {
    enum class Action {Pass, Show, Hold} action {Action::Pass};
    ApOutcome outcome {ApOutcome::Waiting};
    QString reason;
    quint64 id {0};
    bool unverified {false};   // voce 938: trattenuta, indirizzata a me, senza un elenco PSKReporter fresco: da mostrare con [?]
    QList<ApEntry> released;   // trattenute che questa decodifica conferma (ripetizione): da mostrare
    QList<ApEntry> closed;     // trattenute chiuse senza ristamparle (decodificate normalmente nello stesso periodo)
  };

  class ApFilterCore
  {
  public:
    static constexpr qint64 kFreshMs = 5 * 60 * 1000;        // elenco PSKReporter valido 5 minuti
    static constexpr qint64 kMaxPskWaitMs = 330 * 1000;      // al massimo 5,5 minuti di attesa della risposta
    static constexpr int kRepeatHz = 100;                     // ripetizione: stessa frequenza entro 100 Hz
    static constexpr int kMaxListed = 300;                    // righe tenute per la tabella

    // ogni decodifica (anche non AP: serve per la ripetizione). Costo O(1) a parte le trattenute confermate.
    ApResult onDecode (ApDecode const&, ApContext const&, qint64 nowMs);
    // risposta PSKReporter per la banda "band" chiesta a queryMs: conferma le trattenute il cui mittente c'e'.
    // IC8TEM-Claude (5/12, filtro a priori, revisione): complete=false quando il server ha troncato l'elenco (bande
    // affollate: ~1500 rapporti coprono solo gli ultimi coverS secondi) o l'ha tagliato il nostro tetto: chi c'e' e'
    // confermato, ma chi manca NON e' una prova che non sia attivo (si aspetta la ripetizione o la richiesta dopo)
    QList<ApEntry> onPskAnswer (QSet<QString> const& active, QString const& band, qint64 queryMs, qint64 nowMs,
                                bool complete = true, int coverS = 300);
    // richiesta fallita (rete, limite, risposta non valida): le trattenute non aspettano oltre PSKReporter
    void onPskFailed (qint64 queryMs);
    // trattenute che diventano dubbie (finestra della ripetizione chiusa e PSKReporter gia' sentito o scaduto)
    QList<ApEntry> expire (qint64 nowMs);
    bool wantsQuery (QString const& band) const;               // c'e' una trattenuta da verificare su questa banda
    int waitingCount () const {return waitingIds_.size ();}
    bool activeFresh (QString const& band, qint64 nowMs) const;
    bool isActive (QString const& call) const;
    // IC8TEM-Claude (8/12, voce 23): l'ultimo elenco PSKReporter della banda, fonte di candidati del riconoscitore MS
    QSet<QString> const& activeCalls () const {return active_;}
    // a mano dalla finestra: mostra le righe scelte (dubbie o in attesa)
    QList<ApEntry> releaseByHand (QList<quint64> const& ids, qint64 nowMs);
    // nominativo fidato per la sessione: le sue trattenute in attesa si mostrano subito
    QList<ApEntry> trust (QString const& call, qint64 nowMs);
    bool trusted (QString const& call) const;
    QStringList trustedCalls () const;
    // IC8TEM-Claude (5/12, filtro a priori, revisione): filtro spento dalla finestra: tutte le trattenute si mostrano
    // 6/12 (revisione): con «only» solo le trattenute che lo soddisfano (es. dai 50 MHz in su)
    QList<ApEntry> releaseAll (ApOutcome to, QString const& reason, qint64 nowMs,
                               std::function<bool (ApDecode const&)> const& only = {});
    void clearStats ();

    ApCounts totals () const {return totals_;}
    QMap<QString, ApCounts> perTag () const {return perTag_;}   // "FT8 a1" -> conteggi
    QList<ApEntry> listed () const;                               // in attesa, dubbie e mostrate a mano (recenti prima)
    ApEntry const * entry (quint64 id) const;
    // voce 646: la trattenuta va a schermo per il Bypass. Vero solo la prima volta (Bypass si puo' accendere fra due passate)
    bool markSeen (quint64 id);
    quint64 revision () const {return rev_;}                    // cambia a ogni riga trattenuta o decisa
    static qint64 repeatWindowMs (int periodS) {return qint64 (periodS) * 2500;}   // due periodi e mezzo

  private:
    void count (ApEntry const&, ApOutcome from, ApOutcome to);
    void decide (ApEntry& e, ApOutcome to, QString const& reason, qint64 nowMs);
    void remember (QString const& key, QString const& utc, int freq, qint64 nowMs);
    void list (quint64 id);
    QHash<quint64, ApEntry> entries_;
    QList<quint64> order_;                    // per la tabella, il piu' recente in fondo
    QSet<quint64> waitingIds_;
    QMultiHash<QString, quint64> waitingByKey_;
    struct Seen {QString utc; int freq; qint64 ms;};
    QHash<QString, Seen> recent_;             // messaggi mostrati di recente (anche non AP), per la ripetizione
    qint64 recentPruneMs_ {0};
    QSet<QString> active_;
    QString activeBand_;
    qint64 activeMs_ {0};
    bool activeComplete_ {true};
    int activeCoverS_ {300};
    QSet<QString> trusted_;
    ApCounts totals_;
    QMap<QString, ApCounts> perTag_;
    quint64 nextId_ {1};
    quint64 rev_ {0};
  };

  // IC8TEM-Claude (5/12, filtro a priori, revisione): righe a priori del decoder FT8/FT4 di MSHV dove non c'e' una
  // riga da trattenere e mostrare dopo (ascolto a banda larga, secondo canale SDR): una a priori passa solo se lo
  // stesso messaggio, nello stesso "ambito" (canale), e' gia' stato decodificato in un altro periodo entro due
  // periodi e mezzo; la prima volta si scarta e si ricorda. Le "a7" (ipotesi costruite proprio dai messaggi del
  // periodo prima) non passano mai: una decodifica precedente non le conferma, e la conferma vera (la decodifica
  // dopo) arriva da sola. Solo logica, orologio passato dal chiamante.
  class ApRepeatGate
  {
  public:
    bool pass (QString const& scope, QString const& message, QString const& tag, QString const& utc, int periodS, qint64 nowMs);
  private:
    struct Seen {QString utc; qint64 ms;};
    QHash<QString, Seen> seen_;
    qint64 pruneMs_ {0};
  };

  // IC8TEM-Claude (5/12, filtro a priori, revisione): stato dell'interruttore (NBM/ApFilter/Enabled) per chi non
  // passa dal servizio del filtro (decoder MSHV); thread della GUI
  bool apFilterEnabled ();
  void setApFilterEnabled (bool on);
  // IC8TEM-Claude (6/12, IC8TEM: «il blocco delle decodifiche apriori e' disattivato di default dai 50mhz a salire»):
  // dai 50 MHz in su il filtro agisce solo con NBM/ApFilter/Vhf (spento di serie). Lo stato vale per la frequenza
  // di ogni canale (radio, secondo canale, banda larga), non per la sola radio: 0 = frequenza non nota, vale l'interruttore
  constexpr qint64 kApFilterVhfHz = 50000000;
  bool apFilterVhf ();
  void setApFilterVhf (bool on);
  bool apFilterActiveAt (qint64 dialHz);

  // IC8TEM-Claude (5/12, filtro a priori, revisione): risposta PSKReporter da considerare parziale (tagliata dal
  // nostro tetto, o tanti rapporti che coprono meno di 240 s dei 300 chiesti: il server tronca le bande affollate)
  bool apPskAnswerPartial (bool tooBig, int reports, int coverS);

  // marca a priori della colonna di MSHV ("AP7", "? AP1", "AP3s") nella forma di jt9 ("a7"); vuota se non e' a priori
  QString apTagFromMshv (QString const& column);

  // IC8TEM-Claude (19/12, voce 541): AP col tuo nominativo del decoder FT8 multithread (lapmyc, come JTDX).
  // Si accende a ogni trasmissione FT8 (non col Tune); il timer del minuto la spegne quando non trasmetti e
  // l'ultima trasmissione e' finita da piu' di 2 minuti (quindi resta accesa 2-3 minuti).
  constexpr qint64 kApMyCallHoldMs = 120000;
  // IC8TEM-Claude (20/12, voce 541, IC8TEM: «Scelta A»): «Abilita AP» FT8 (chiave FT8AP) comanda anche il multithread;
  // accesa di serie per chi non ha ancora la chiave salvata (prima il multithread faceva le AP sempre)
  constexpr bool kFt8ApDefault = true;
  // IC8TEM-Claude (20/12, voce 541, IC8TEM: «Sì, accendila»): all'aggiornamento alla 1.12.0 «Abilita AP» FT8 si accende
  // una volta sola per tutti, anche per chi l'aveva salvata spenta (prima era spenta di serie e si salvava all'uscita,
  // quindi quasi tutti l'hanno spenta senza averla mai toccata). La marca FT8APMigrated1120 dice che il passaggio e'
  // fatto: dopo, se l'operatore la rispegne, vale la sua scelta. FT8AP e la marca si scrivono subito, insieme.
  inline QString const& ft8ApMigrationKey () {static QString const key {QStringLiteral ("FT8APMigrated1120")}; return key;}
  inline bool loadFt8ApSetting (QSettings& settings)
  {
    if (settings.value (ft8ApMigrationKey (), false).toBool ())
      return settings.value (QStringLiteral ("FT8AP"), kFt8ApDefault).toBool ();
    settings.setValue (QStringLiteral ("FT8AP"), true);
    settings.setValue (ft8ApMigrationKey (), true);
    return true;
  }
  // IC8TEM-Claude (22/12, voce 577): «AP storico» (NBM/ApHistory) fino alla 1.12.0 non aveva effetto e il passaggio si
  // faceva sempre. Ora comanda davvero: chi l'aveva spenta perderebbe circa il 6% delle righe FT8 senza guadagnare CPU,
  // quindi si riaccende una volta sola per profilo, come «Abilita AP» qui sopra. Dopo vale la scelta dell'operatore.
  inline QString const& apHistoryKey () {static QString const key {QStringLiteral ("NBM/ApHistory")}; return key;}
  inline QString const& apHistoryMigrationKey () {static QString const key {QStringLiteral ("NBM/ApHistoryMigrated1130")}; return key;}
  inline bool loadApHistorySetting (QSettings& settings)
  {
    if (settings.value (apHistoryMigrationKey (), false).toBool ())
      return settings.value (apHistoryKey (), true).toBool ();
    settings.setValue (apHistoryKey (), true);
    settings.setValue (apHistoryMigrationKey (), true);
    return true;
  }
  inline bool apMyCallStarts (bool tune, QString const& mode) {return !tune && mode == QLatin1String ("FT8");}
  inline bool apMyCallExpired (bool transmitting, qint64 nowMs, qint64 lastTxMs)
  {
    // orologio del PC portato indietro (nowMs < lastTxMs): si spegne, non resta acceso per ore
    return !transmitting && (nowMs - lastTxMs > kApMyCallHoldMs || nowMs < lastTxMs);
  }
}

#endif
