#ifndef NBM_G7_HPP_
#define NBM_G7_HPP_
// NBMODES-IC8TEM: ultima fonte di locatori, l'API pubblica di G7VRD "locator by callsign", come in LIVETROPOVHF.
// Si chiede solo per i nominativi decodificati che in CALL3.TXT mancano o hanno un locatore a 4 caratteri.
// Si accetta solo un locatore a 6 caratteri valido che non sia il centro del quadrato (LL/MM).
// Al massimo 40 nominativi al minuto, ogni nominativo una volta ogni 24 ore (servizio hobbistico, senza garanzie).
// Il locatore trovato entra in CALL3.TXT (blocco // [LIVETROPOVHF-FONTI]) se il nominativo non c'è o ha
// solo 4 caratteri dello stesso quadrato; non cambia mai una voce a 6 caratteri, le voci a mano né quelle
// del cluster. Nessun file a parte: CALL3.TXT si riscrive al massimo ogni 10 minuti e alla chiusura.
#include <QObject>
#include <QDateTime>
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
  // Indice compatto di CALL3.TXT: hash a 64 bit del nominativo e locatore (circa 16 byte a voce).
  class Call3Index
  {
  public:
    struct Entry { quint64 key; char grid[6]; quint8 len; quint8 pinned; };
    static quint64 hash (QString const& call);
    static std::shared_ptr<Call3Index> load (QString const& path);
    // 0 = assente, altrimenti 4 o 6; pinned = voce a mano o dal cluster
    int lookup (QString const& call, QString * grid = nullptr, bool * pinned = nullptr) const;
    int size () const {return int (entries_.size ());}
    // C15: locatore a 6 caratteri dato a moltissimi nominativi (es. PM86TF a 447 JA): e' un segnaposto
    // di qualche fonte, non la posizione vera della stazione
    bool placeholder (QString const& grid) const {return grid.size () == 6 && placeholders_.contains (grid);}
    // IC8TEM-Claude T1 (4/12): dopo una scrittura dei locatori G7VRD/C15 l'indice si aggiorna solo nelle voci
    // cambiate (nominativo, locatore come lo leggerebbe load) e nei segnaposto toccati (locatore -> nuovo conteggio),
    // invece di rileggere tutto CALL3.TXT ogni 10 minuti: il risultato e' lo stesso indice che darebbe load
    void patch (std::vector<std::pair<QString, QString>> const& changes, QHash<QString, int> const& gridCounts);
  private:
    std::vector<Entry> entries_;
    QSet<QString> placeholders_;
  };

  class G7Locator : public QObject
  {
    Q_OBJECT
  public:
    G7Locator (QNetworkAccessManager *, QString const& call3_path, QObject * parent = nullptr);
    void setEnabled (bool on) {enabled_ = on;}
    bool enabled () const {return enabled_;}
    void reloadIndex ();          // dopo un aggiornamento di CALL3.TXT
    void request (QString const& call);
    void flush ();                // scrive in CALL3.TXT i locatori trovati (in un thread a parte)
    void flushNow ();             // alla chiusura: scrive subito
    bool writing () const {return writing_;}
    QString lastStatus () const {return status_;}
    std::function<bool ()> canWrite;   // falso mentre l'aggiornamento quotidiano riscrive CALL3.TXT
    Q_SIGNAL void statusChanged (QString const&);
    // scrive in CALL3.TXT i locatori, con le regole di LIVETROPOVHF; restituisce quanti sono entrati
    static int applyLearned (QString const& path, QHash<QString, QString> const& learned);
    static QString pick (QString const& json_value_or_text);
    // 1/12: locatore noto (scritti o in attesa, poi l'indice di CALL3.TXT); vuoto se non c'e'
    QString known (QString const& call) const;
    // 1/12: impara dai locatori decodificati in aria. Nominativo assente: entra. Locatore diverso da CALL3.TXT
    // (stazione spostata o portatile): entra solo se sentito in almeno 3 periodi diversi, in 2 minuti diversi,
    // mai con una decodifica incerta; le voci a mano e del cluster non si toccano. Ogni caso nel registro.
    void observe (QString const& call, QString const& grid, QString const& period, int snr, bool lowConfidence);
    void rememberLearned (QString const& call, QString const& grid);
  private:
    void tick ();
    QNetworkAccessManager * nam_;
    QString path_;
    bool enabled_ {true};
    bool busy_ {false};
    bool writing_ {false};
    std::shared_ptr<Call3Index> index_;
    QFutureWatcher<std::shared_ptr<Call3Index>> loader_;
    QHash<QString, QDateTime> asked_;
    QStringList queue_;
    QHash<QString, QString> learned_;      // in attesa di scrittura
    QHash<QString, QString> overlay_;      // già scritti o in attesa: valgono sopra l'indice
    struct Moved {QString grid; QSet<QString> periods; QSet<QString> minutes; int low {0}; int snrSum {0};};
    QHash<QString, Moved> moved_;
    QHash<QString, QString> heard_;        // sentiti in aria, assenti da CALL3.TXT (solo per questa sessione)          // prove di locatore cambiato, per nominativo
    QTimer * tick_;
    QTimer * flushTimer_;
    QString status_;
  };
}
#endif
