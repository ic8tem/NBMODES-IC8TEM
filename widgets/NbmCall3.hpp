#ifndef NBM_CALL3_HPP_
#define NBM_CALL3_HPP_
// NBMODES-IC8TEM: aggiornamento di CALL3.TXT con le stesse regole di LIVETROPOVHF.
// Fonti, nell'ordine (la prima che ha un nominativo vince): CALL3.TXT di WSJT-X Improved,
// CALL3.TXT EME di W7GJ, grid_data.bin di JTDX. Le voci a mano // [LIVETROPOVHF-MANUALI] e le
// correzioni dal cluster // [LIVETROPOVHF-CLUSTER] restano in cima invariate; restano anche le voci
// del file precedente che le fonti non hanno, e un locatore a 6 caratteri dove una fonte ne ha 4
// dello stesso quadrato. Sotto i 50.000 nominativi il file non si tocca. Il vecchio va in CALL3.bak.
// Un solo file, nello stesso formato (CALL,LOCATORE,,,): vale anche per LIVETROPOVHF, JTDX e MSHV.
#include <QObject>
#include <QFuture>         // voce 486
#include <QNetworkReply>   // voce 486
#include <QPointer>        // voce 486
#include <QByteArray>
#include <QList>
#include <QPair>
#include <QString>
#include <QStringList>

class QNetworkAccessManager;
class QNetworkReply;

namespace nbm
{
  struct Call3Source { QString name; QString url; bool binary; };

  struct Call3MergeResult
  {
    bool ok {false};
    int count {0};
    QString summary;
    QByteArray text;
  };

  class Call3Updater : public QObject
  {
    Q_OBJECT
  public:
    Call3Updater (QNetworkAccessManager *, QString const& call3_path, QObject * parent = nullptr);
    static QList<Call3Source> sources ();
    static Call3MergeResult merge (QList<Call3Source> const& srcs, QList<QByteArray> const& data,
                                   QByteArray const& previous, QByteArray const& learned = {},
                                   QByteArray const& fixed = {}, QByteArray const& installed = {});
    // IC8TEM-Claude (20/12, voce 550, G1): la merge di prima (QHash e QList di QString, circa 540 MB di picco nella GUI
    // e 20-40 MB di memoria impegnata che restavano). merge () da' lo stesso testo con record compatti; questa resta
    // per le prove (stesso testo byte per byte) e per i nominativi che non stanno nel Latin-1 dopo toUpper (mai visti)
    static Call3MergeResult mergeReference (QList<Call3Source> const& srcs, QList<QByteArray> const& data,
                                            QByteArray const& previous, QByteArray const& learned = {},
                                            QByteArray const& fixed = {}, QByteArray const& installed = {});
    // IC8TEM-Claude (8/12): CALL3.TXT installato col programma (blocco // [NBMODES-FISSI] e ultima fonte)
    void setInstalledPath (QString const& p) {installed_ = p;}
    // IC8TEM-Claude (8/12): revisione dei locatori fissi (defaults/call3-fissi.txt): se cambia, CALL3.TXT si riscrive subito
    static QString fixedRevision () {return QStringLiteral ("NBMODES 2026-12-08");}
    bool busy () const {return busy_;}
    // IC8TEM-Claude (22/12, voce 566, sezione 3, punto 1): se le tre fonti sono le stesse dell'ultima fusione, il file resta
    // com'e': niente 187 MB di picco e 15-30 s di CPU per riscriverlo uguale. L'impronta comprende i locatori fissi e il
    // CALL3.TXT del programma, mai quello dell'utente: del suo si guarda la prima riga (l'ora dell'ultima fusione, che
    // G7VRD non tocca), cosi' una copia vecchia o un altro file rimesso al suo posto si rifa'. previousKey vuota =
    // fusione intera. previousSize: grandezza dopo l'ultima fusione, se il file si e' ristretto si rifa'
    void setLastMerge (QString const& previousKey, qint64 previousSize) {lastKey_ = previousKey; lastSize_ = previousSize;}
    static QString sourcesKey (QList<QByteArray> const& data, QString const& installed);   // vuota se manca una fonte
    static QString mergeKey (QString const& sources, QByteArray const& call3);            // con la prima riga del file
    static bool sameAsLast (QString const& key, QString const& lastKey, qint64 size, qint64 lastSize)
    {
      return !key.isEmpty () && key == lastKey && lastSize > 0 && size >= lastSize - lastSize / 10;
    }
    bool unchanged () const {return unchanged_;}      // l'ultimo aggiornamento non ha riscritto il file
    QString mergedKey () const {return mergedKey_;}
    qint64 mergedSize () const {return mergedSize_;}
    bool outOfMemory () const {return outOfMemory_;}   // IC8TEM-Claude (22/12, voce 551): l'ultima fusione e' caduta
    // il lavoro nel thread a parte: fonti scaricate -> CALL3.TXT. Anche per le prove (voce 673)
    struct Outcome
    {
      bool ok {false};
      QString text {};
      bool unchanged {false};   // voce 566
      QString key {};
      qint64 size {0};
    };
    // IC8TEM-Claude (23/12, voce 676): i nominativi della fonte EME (W7GJ) in CALL3-EME.txt accanto a CALL3.TXT. Nel file
    // unito non si distinguono piu', e la deep search JT65 ne carica 10.000 al massimo (lib/jt65_host_support.f90): questi
    // per primi. Fonte non scaricata o non valida: resta il file di prima. Vero se il file e' stato scritto
    static bool writeEmeList (QString const& path, QList<QByteArray> const& data);
    static Outcome mergeFiles (QString const& path, QString const& installed, QList<QByteArray> const& data,
                               QString const& lastKey = {}, qint64 lastSize = 0);
    void start ();
    // IC8TEM-Claude (18/12, voce 486, sessione generale): alla chiusura. Gli scaricamenti in corso si fermano (CALL3.TXT
    // non e' ancora toccato, si riprova al prossimo avvio); la riscrittura gia' partita no: writeFuture la da' a
    // G7Locator::flushAtClose, che la aspetta e scrive i locatori dell'ultima ora subito dopo
    void stopDownloads ();
    QFuture<void> writeFuture () const {return write_;}
    Q_SIGNAL void finished (bool ok, QString const& summary);
  private:
    void next ();
    void done ();
    QNetworkAccessManager * nam_;
    QString path_;
    QString installed_;
    bool busy_ {false};
    bool outOfMemory_ {false};
    QString lastKey_, mergedKey_;        // voce 566
    qint64 lastSize_ {0}, mergedSize_ {0};
    bool unchanged_ {false};
    bool stopped_ {false};               // voce 486: chiusura, niente piu' scaricamenti ne' riscrittura
    QPointer<QNetworkReply> reply_;      // voce 486: scaricamento in corso (per stopDownloads)
    QFuture<void> write_;                // voce 486: riscrittura di CALL3.TXT in corso (vuoto se non c'e')
    int index_ {0};
    QList<QByteArray> data_;
  };
}
#endif
