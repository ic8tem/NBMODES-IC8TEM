// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 531 (19/12, IT9SVJ: «una linguetta o pillola che si chiami CPU LOAD»): linguetta delle
// Impostazioni con tutte le opzioni che pesano su CPU e RAM (catalogo e classi in NbmCpuLoad.hpp).
//
// Ogni riga e' agganciata al suo posto originale (bind): all'apertura delle Impostazioni la casella mostra lo stato
// vero di quel posto, e all'OK le scelte cambiate tornano li' (per le azioni dei menu della finestra principale con
// trigger (), come un clic dell'operatore, cosi' parte anche quello che il clic fa: salvataggio, riavvio del decoder).
// Le righe agganciate a caselle della finestra Impostazioni stessa (live) cambiano subito la casella originale, e
// viceversa (sourceChanged). In alto la stima del totale e la misura vera di adesso, dalla stessa fonte della finestra
// Aiuto › Risorse (RAM e CPU) (probe, messa dalla finestra principale). Si misura solo a linguetta visibile.
#ifndef NBM_CPU_LOAD_PAGE_HPP
#define NBM_CPU_LOAD_PAGE_HPP

#include <QHash>
#include <QVector>
#include <QWidget>
#include <functional>

class QAbstractButton;
class QCheckBox;
class QComboBox;
class QLabel;
class QPushButton;
class QTimer;

namespace nbm
{
  class CpuLoadPage final : public QWidget
  {
    Q_OBJECT

  public:
    // misura di adesso, come Aiuto › Risorse: totale di NBMODES e dei suoi decoder; < 0 = non nota
    struct Usage
    {
      double ramMB {-1};
      double ramPct {-1};      // % della RAM del PC
      double commitMB {-1};
      double cpuPct {-1};      // % di tutto il PC (tutti i core)
    };
    // aggancio al posto originale: get = stato attuale (casella 0/1, scelta = indice; < 0 = non noto),
    // set = applica (vuoto: riga in sola lettura); live = casella della finestra Impostazioni (si applica subito, non all'OK)
    struct Binding
    {
      std::function<int ()> get;
      std::function<void (int)> set;
      bool live {false};
      // IC8TEM-Claude (19/12, voce 531, IT9SVJ, revisione): falso = il posto originale ora non si puo' cambiare (azione spenta in
      // questo modo, casella nascosta): la riga resta in sola lettura e il profilo leggero non la tocca
      std::function<bool ()> enabled {};
    };

    explicit CpuLoadPage (QWidget * parent = nullptr);

    void bind (QString const& id, Binding const& b);
    // restart = prima lettura dopo l'apertura: la CPU riparte da adesso (non la media del tempo a linguetta chiusa)
    void setProbe (std::function<Usage (bool restart)> probe);
    void setPcInfo (int cores, double totalRamMB);

    void load ();   // all'apertura delle Impostazioni
    bool save ();   // all'OK: true = qualcosa e' cambiato

    // la casella originale (live) e' cambiata: la riga la segue
    void sourceChanged (QString const& id);

    // per i test e per il pulsante
    int value (QString const& id) const;
    void setValue (QString const& id, int v);   // come un clic dell'operatore sulla riga
    int applyLightProfile ();                   // senza conferma; ritorna quante opzioni ha cambiato
    QString estimateText () const;
    QString usageText () const;
    bool isBound (QString const& id) const {return bindings_.contains (id);}

  protected:
    void showEvent (QShowEvent *) override;
    void hideEvent (QHideEvent *) override;

  private:
    struct Row
    {
      int index {-1};                 // nel catalogo
      QCheckBox * check {nullptr};    // casella
      QComboBox * combo {nullptr};    // scelta
      QLabel * load {nullptr};
      QLabel * cpu {nullptr};
      QLabel * ram {nullptr};
      QLabel * oldPc {nullptr};
      QLabel * thisPc {nullptr};
      int loaded {-1};                // valore all'apertura (per save)
    };

    int rowValue (Row const& r) const;
    QVector<int> editableValues () const;
    void setRowValue (Row& r, int v);
    void refreshRow (Row& r);
    void refreshTotals ();
    void measure (bool restart = false);
    bool canEdit (Row const& r) const;
    void updateEnabled (Row& r);
    void askLightProfile ();

    QVector<Row> rows_;
    QHash<QString, int> rowOf_;
    QHash<QString, Binding> bindings_;
    std::function<Usage (bool restart)> probe_;
    int cores_ {0};
    double totalRamMB_ {0};
    bool loading_ {false};
    QLabel * pcInfo_ {nullptr};
    QLabel * estimate_ {nullptr};
    QLabel * usage_ {nullptr};
    QPushButton * light_ {nullptr};
    QTimer * timer_ {nullptr};
    Usage last_;
  };
}

#endif
