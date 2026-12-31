#ifndef NBM_G7_HPP_
#define NBM_G7_HPP_
// NBMODES-IC8TEM: ultima fonte di locatori, l'API pubblica di G7VRD "locator by callsign", come in LIVETROPOVHF.
// Si chiede solo per i nominativi decodificati che in CALL3.TXT mancano o hanno un locatore a 4 caratteri.
// Si accetta solo un locatore a 6 caratteri valido che non sia il centro del quadrato (LL/MM).
// Al massimo 40 nominativi al minuto, ogni nominativo una volta ogni 24 ore (servizio hobbistico, senza garanzie).
// Il locatore trovato entra in CALL3.TXT (blocco // [LIVETROPOVHF-FONTI]) se il nominativo non c'è o ha
// solo 4 caratteri dello stesso quadrato; non cambia mai una voce a 6 caratteri, le voci a mano né quelle
// del cluster. CALL3.TXT si riscrive al massimo una volta l'ora e alla chiusura (voce 486); quelli che alla chiusura
// non fanno in tempo restano in CALL3-in-attesa.txt ed entrano al prossimo avvio (voce 492, NbmCall3Pending.hpp).
#include <QObject>
#include <QDateTime>
#include <QElapsedTimer>   // voce 486
#include <QFutureWatcher>
#include <QHash>
#include <QSet>
#include <QString>
#include <QStringList>
#include <functional>
#include <memory>
#include <utility>   // IC8TEM-Claude T1 (4/12): std::pair per Call3Index::patch
#include <vector>

class QNetworkAccessManager;
class QTimer;

namespace nbm
{
  // Indice compatto di CALL3.TXT: hash a 64 bit del nominativo e locatore (12 byte a voce).
  class Call3Index
  {
  public:
    // IC8TEM-Claude (31/12, voce 887): locatore (gia' valido, maiuscolo), lunghezza e fissata in un numero solo: 12 byte a
    // voce invece di 16, cioe' 5 MB in meno col CALL3.TXT di serie
#pragma pack (push, 4)
    struct Entry
    {
      Entry () = default;
      Entry (quint64 k, char const * g, int n, bool pinned);
      int len () const {return info & 1u ? 6 : 4;}
      bool pinned () const {return info & 2u;}
      QString grid () const;
      quint64 key;
      quint32 info;
    };
#pragma pack (pop)
    static_assert (sizeof (Entry) == 12, "12 byte a voce");
    static quint64 hash (QString const& call);
    static std::shared_ptr<Call3Index> load (QString const& path);
    // 0 = assente, altrimenti 4 o 6; pinned = voce a mano, fissa (NBMODES-FISSI) o dal cluster
    int lookup (QString const& call, QString * grid = nullptr, bool * pinned = nullptr) const;
    int size () const {return int (entries_.size ());}
    // IC8TEM-Claude (17/12, voce 486, IC8TEM: «stanotte»): nominativo presente in CALL3.TXT, anche in una riga senza
    // locatore valido («2E0AJS,,,,»: 56.737 nel CALL3 di serie). Serve al filtro anti-falsi della fase tardiva, che prima
    // rileggeva tutto CALL3.TXT nel thread della finestra in un suo indice (+10 MB); stessa regola di nbm::late::callOfLine
    bool known (QString const& call) const;
    // C15: locatore a 6 caratteri dato a moltissimi nominativi (es. PM86TF a 447 JA): e' un segnaposto
    // di qualche fonte, non la posizione vera della stazione
    bool placeholder (QString const& grid) const {return grid.size () == 6 && placeholders_.contains (grid);}
    // IC8TEM-Claude T1 (4/12): dopo una scrittura dei locatori G7VRD/C15 l'indice si aggiorna solo nelle voci
    // cambiate (nominativo, locatore come lo leggerebbe load) e nei segnaposto toccati (locatore -> nuovo conteggio),
    // invece di rileggere tutto CALL3.TXT ogni 10 minuti: il risultato e' lo stesso indice che darebbe load
    void patch (std::vector<std::pair<QString, QString>> const& changes, QHash<QString, int> const& gridCounts);
    // IC8TEM-Claude (16/12, voce 419, IC8TEM: «la ricerca quadrati in msk144 con vista mshv non funziona», «ancora qua
    // non va»): lo stesso risultato di load + lookup leggendo CALL3.TXT riga per riga fino in fondo, senza tenerlo in
    // memoria (prima voce valida vince, maiuscole e minuscole uguali, commenti e ZZZZ saltati). Serve a «Ricerca»
    // finche' l'indice non e' pronto o non corrisponde piu' al file; 0 = assente o file illeggibile, altrimenti 4 o 6
    static int scan (QString const& path, QString const& call, QString * grid = nullptr);
    // dimensione e ora di modifica (ms) del file, -1 se non c'e': l'indice ricorda quelle del file da cui e' fatto
    static void fileStamp (QString const& path, qint64 * size, qint64 * mtimeMs);
    qint64 stampSize {-1};
    qint64 stampMs {-1};
  private:
    std::vector<Entry> entries_;
    std::vector<quint64> noGrid_;   // voce 486: hash (come hash ()) dei nominativi senza locatore valido, ordinati
    QSet<QString> placeholders_;
  };

  // IC8TEM-Claude (18/12, voce 486, IC8TEM: «Ogni ora e alla chiusura»): CALL3.TXT coi locatori imparati si riscrive al piu'
  // una volta l'ora (il timer gira ogni 10 minuti per il neurone); alla chiusura sempre (G7Locator::flushAtClose)
  // Un minuto di margine: il timer di 10 minuti non e' preciso al millisecondo e al sesto giro (59:59,999) si
  // scriverebbe solo al settimo, dopo 70 minuti
  constexpr qint64 kCall3SaveMs = 60 * 60 * 1000;
  constexpr qint64 kCall3SaveSlackMs = 60 * 1000;
  inline bool call3SaveDue (bool pending, qint64 msSinceLastSave)
  {
    return pending && msSinceLastSave >= kCall3SaveMs - kCall3SaveSlackMs;
  }
  // IC8TEM-Claude (18/12, voce 492, IC8TEM: «File a parte»): i locatori ripresi all'avvio da CALL3-in-attesa.txt si
  // scrivono appena si puo', senza aspettare l'ora (il file si cancella solo dopo)
  inline bool call3SaveDue (bool pending, qint64 msSinceLastSave, bool leftovers)
  {
    return pending && (leftovers || call3SaveDue (pending, msSinceLastSave));
  }

  // IC8TEM-Claude (5/12, C15): il neurone dei locatori cambiati che si addestra da solo sugli esiti veri.
  // Ogni caso (cambio fatto o prove scartate) resta «in attesa»; l'esito arriva da una decodifica successiva
  // dello stesso nominativo: torna il locatore di CALL3 = cambio sbagliato (o prove scartate giustamente),
  // torna il locatore nuovo un altro giorno UTC (almeno 20 ore dopo) = cambio giusto (o cambio mancato); un cambio confermato resta
  // sorvegliato fino a 30 giorni e se torna il locatore di prima diventa sbagliato. Ogni esito sposta un poco
  // i pesi (discesa del gradiente con richiamo verso i pesi a mano, un errore pesa 4 volte un cambio giusto),
  // sempre dentro limiti stretti: mai meno di 3 periodi in 2 minuti diversi (2 se in CALL3 c'e' un segnaposto)
  // e deve dire si' anche il neurone coi pesi a mano: quello che impara puo' solo rendere la rete piu' severa.
  // I pesi imparati si usano solo dopo kMinEsiti esiti; prima decide il neurone coi pesi a mano.
  // Tutto in un file di poche righe accanto a CALL3.TXT (C15-rete-locatori.txt), letto e scritto nel thread
  // della finestra (qualche kB): nessun costo per i PC vecchi.
  class LocatorNeuron
  {
  public:
    static int const kN = 6;            // 1, periodi, minuti, incerte, segnaposto, SNR buono
    static int const kMinEsiti = 40;
    static int const kMaxAttesa = 3000; // casi in attesa di esito al massimo (poi si scartano i piu' vecchi)
    struct Watch {QString old4; QString new4; QString period; float x[kN]; qint64 t; bool changed; bool confirmed {false};};
    LocatorNeuron ();
    static void features (int periods, int minutes, int low, bool placeholder, bool snrGood, float x[kN]);
    static double prob (double const w[kN], float const x[kN]);
    static double const prior[kN];
    double probInUse (float const x[kN]) const {return prob (inUse () ? w_ : prior, x);}
    double probLearned (float const x[kN]) const {return prob (w_, x);}
    bool inUse () const {return nPos_ + nNeg_ >= kMinEsiti;}
    void learn (float const x[kN], int y);
    QString weightsText () const;
    QString countsText () const;
    void load (QString const& file);
    bool save (QString const& file);
    void expire (qint64 now);
    QHash<QString, Watch> watch;        // per nominativo
    bool dirty {false};
    int nPos_ {0}, nNeg_ {0}, nOk_ {0}, nWrong_ {0}, nMissed_ {0}, nRejectedOk_ {0};
  private:
    double w_[kN];
  };

  class G7Locator : public QObject
  {
    Q_OBJECT
  public:
    G7Locator (QNetworkAccessManager *, QString const& call3_path, QObject * parent = nullptr);
    ~G7Locator ();   // IC8TEM-Claude (5/12, C15): salva il neurone dei locatori alla chiusura
    void resetNeuron ();   // IC8TEM-Claude (11/12, voce 11): azzera il neurone imparato e il suo file
    void setEnabled (bool on) {enabled_ = on;}
    bool enabled () const {return enabled_;}
    void reloadIndex ();          // dopo un aggiornamento di CALL3.TXT
    void request (QString const& call);
    void flush ();                // scrive in CALL3.TXT i locatori trovati (in un thread a parte)
    // voce 487: alla chiusura, scrittura in sottofondo (la finestra non resta ferma). voce 486 (sessione generale, IC8TEM
    // vuole tutto nella 1.11.0): 'update' e' la riscrittura dell'aggiornamento quotidiano di CALL3.TXT in corso (vuoto se
    // non c'e'): la chiusura la aspetta nel suo thread e scrive il suo lotto subito dopo, invece di saltare
    void flushAtClose (QFuture<void> update = {});
    // il thread di flushAtClose: aspetta 'waitFor' (salvataggio orario, aggiornamento quotidiano) e poi scrive 'learned'
    static QFuture<void> writeAfter (QString const& path, QHash<QString, QString> const& learned,
                                     QList<QFuture<void>> const& waitFor);
    // voce 487 (revisione): aspetta al massimo ms la scrittura di flushAtClose. Prima di togliere il blocco dell'istanza
    // (main.cpp), nell'uscita forzata (beforeForcedExit) e nel G7Locator della finestra nuova (cambio di configurazione)
    static bool waitCloseWrite (int ms);   // vero = scrittura finita (o nessuna)
    static QFuture<void>& closeWrite ();   // la scrittura di chiusura in corso (una per processo)
    // IC8TEM-Claude (18/12, voce 492, IC8TEM: «File a parte»): CALL3-in-attesa.txt accanto a 'call3Path'. savePending
    // aggiunge il lotto a quello che il file ha gia' (subito, alla chiusura); settlePending, dopo una scrittura riuscita
    // di CALL3.TXT, toglie dal file i nominativi scritti e lo cancella se non resta niente (se non si legge, non lo tocca);
    // loadPending lo legge all'avvio. Tutti e tre uno alla volta nel processo
    static bool savePending (QString const& call3Path, QHash<QString, QString> const& batch);
    static void settlePending (QString const& call3Path, QHash<QString, QString> const& written,
                               QHash<QString, QString> const& resumed = {});
    static QHash<QString, QString> loadPending (QString const& call3Path);
    bool leftovers () const {return leftovers_;}   // voce 492: locatori ripresi all'avvio non ancora in CALL3.TXT
    bool writing () const {return writing_;}
    QString lastStatus () const {return status_;}
    std::function<bool ()> canWrite;   // falso mentre l'aggiornamento quotidiano riscrive CALL3.TXT
    Q_SIGNAL void statusChanged (QString const&);
    // IC8TEM-Claude (18/12, voce 486, d'accordo con la 487 per «Preparo l'elenco dei nominativi…» nella barra di stato):
    // true quando parte la rilettura da capo dell'indice di CALL3.TXT, false quando e' pronta. Tutti e due dal thread
    // della finestra. La prima rilettura parte nel costruttore, prima di ogni connect: per quella c'e' indexBuildingNow
    Q_SIGNAL void indexBuilding (bool busy);
    bool indexBuildingNow () const {return loader_.isRunning ();}
    // scrive in CALL3.TXT i locatori, con le regole di LIVETROPOVHF; restituisce quanti sono entrati
    static int applyLearned (QString const& path, QHash<QString, QString> const& learned);
    static QString pick (QString const& json_value_or_text);
    // 1/12: locatore noto (scritti o in attesa, poi l'indice di CALL3.TXT); vuoto se non c'e'
    QString known (QString const& call) const;
    // IC8TEM-Claude (16/12, voce 419): locatore che CALL3.TXT ha per 'call' (4 o 6 caratteri, vuoto se assente), preso
    // dall'indice in memoria, senza limite di righe. false se l'indice non e' ancora pronto o se il file e' cambiato
    // dopo il caricamento (tasto «Aggiungi», scaricamento dalle Impostazioni, modifica a mano): allora l'indice si
    // rilegge in sottofondo e chi chiama legge il file con Call3Index::scan
    bool call3Grid (QString const& call, QString * grid);
    // IC8TEM-Claude (18/12, voce 486, IC8TEM: «Sì, nella 1.11.0» per un solo indice per CALL3 e fase tardiva): la fase
    // tardiva chiede qui se un nominativo e' in CALL3.TXT (anche senza locatore) invece di leggersi il file in un secondo
    // indice. L'indice si costruisce in un thread e passa qui nel thread della finestra (finished del loader); da li' lo
    // usano solo il thread della finestra (questa funzione, lookup, patch) e nessun altro thread: niente blocchi da
    // condividere. false finche' l'indice non e' pronto; se l'ultima lettura del file non e' riuscita (antivirus,
    // sostituzione in corso: timbro -2) si rilegge in sottofondo, al massimo ogni 60 s
    bool call3Known (QString const& call);
    // voce 486 (sessione generale): indice pronto dal file (anche vuoto se CALL3.TXT non c'e'), oppure ultima lettura non
    // riuscita e nessuna rilettura in corso: allora la fase tardiva legge CALL3.TXT da se', in sottofondo
    bool call3Ready () const {return index_ && index_->stampSize != -2;}
    bool call3Failed () const {return index_ && index_->stampSize == -2 && !loader_.isRunning ();}
    // rilettura dopo una lettura non riuscita, al massimo ogni 60 s (anche dentro call3Known). La fase tardiva la chiama
    // prima di guardare call3Failed: il primo tentativo e' dell'indice, cosi' le due letture non partono insieme
    void call3RetryIfFailed ();
    // 1/12: impara dai locatori decodificati in aria. Nominativo assente: entra. Locatore diverso da CALL3.TXT
    // (stazione spostata o portatile): entra solo se sentito in almeno 3 periodi diversi, in 2 minuti diversi,
    // mai con una decodifica incerta; le voci a mano e del cluster non si toccano. Ogni caso nel registro.
    void observe (QString const& call, QString const& grid, QString const& period, int snr, bool lowConfidence);
    void rememberLearned (QString const& call, QString const& grid);
    // IC8TEM-Claude (8/12, da LIVETROPOVHF CallDb.SetCluster): locatore a 6 caratteri dichiarato dalla stazione stessa negli
    // spot automatici (DM4X): se e' diverso da quello noto lo sostituisce in CALL3.TXT. true = cambiato
    bool clusterCorrection (QString const& call, QString const& grid6);
  private:
    void tick ();
    // IC8TEM-Claude (5/12, C15): esito di un caso in attesa dalla decodifica appena arrivata
    void outcome (QString const& call, QString const& grid4, QString const& period);
    QString neuronFile () const;
    LocatorNeuron neuron_;
    QNetworkAccessManager * nam_;
    QString path_;
    bool enabled_ {true};
    bool busy_ {false};
    bool writing_ {false};
    // IC8TEM-Claude (16/12, voce 447 A6): CALL3.TXT cambiato dal salvataggio di G7 (non da fuori): call3Grid risponde
    // dall'indice di prima, salvo i nominativi salvati, finche' la rilettura in sottofondo non e' pronta
    Call3Index const * flushIndex_ {nullptr};   // indice da cui e' partito l'ultimo salvataggio (solo confronto)
    QSet<QString> flushKeys_;                   // nominativi dell'ultimo salvataggio
    // voce 486 (revisione): salvataggio orario in corso, per la scrittura di chiusura (lo aspetta e ripete il suo lotto)
    QHash<QString, QString> flushBatch_;
    QFuture<void> flushFuture_;
    qint64 ownSize_ {-2};
    qint64 ownMs_ {-2};
    std::shared_ptr<Call3Index> index_;
    QFutureWatcher<std::shared_ptr<Call3Index>> loader_;
    bool loadFailed_ {false};   // IC8TEM-Claude (22/12, voce 551): l'ultimo caricamento e' caduto (memoria): vedi tick ()
    QHash<QString, QDateTime> asked_;
    QStringList queue_;
    QHash<QString, QString> learned_;      // in attesa di scrittura
    QHash<QString, QString> overlay_;      // già scritti o in attesa: valgono sopra l'indice
    struct Moved {QString grid; QSet<QString> periods; QSet<QString> minutes; int low {0}; int snrSum {0};};
    QHash<QString, Moved> moved_;
    QHash<QString, QString> heard_;        // sentiti in aria, assenti da CALL3.TXT (solo per questa sessione)          // prove di locatore cambiato, per nominativo
    QTimer * tick_;
    QTimer * flushTimer_;
    QElapsedTimer call3Retry_;   // voce 486: ultima rilettura dopo una lettura non riuscita (call3Known)
    QElapsedTimer call3Saved_;   // voce 486: ultima scrittura di CALL3.TXT coi locatori imparati (ogni ora)
    // IC8TEM-Claude (17/12, voce 487): righe di CALL3-imparati.txt in attesa (nominativo -> riga), scritte insieme in
    // sottofondo 20 s dopo la prima (writeLearnedFile) invece che una riscrittura del file per ogni locatore
    QHash<QString, QString> learnedFile_;
    QTimer * learnedTimer_ {nullptr};
    void writeLearnedFile ();
    // voce 492: locatori ripresi da CALL3-in-attesa.txt (stanno in learned_) finche' un salvataggio non li scrive
    bool leftovers_ {false};
    QHash<QString, QString> resumed_;   // voce 492 (revisione): i locatori come erano nel file all'avvio
    QTimer * leftoversTimer_ {nullptr};
    void applyLeftovers ();
    QString status_;
  };
}
#endif
