#ifndef NBM_GRID_WINDOW_HPP
#define NBM_GRID_WINDOW_HPP

// NBMODES-IC8TEM: finestra «Locatori e DXCC» (bozzetto Locatori approvato il 30/11), come quella di JTDX:
// dati della stazione scelta, QSO per banda divisi in FT8, FT4, Altri e Totale, righe verdi dove la
// stazione sarebbe quadrato nuovo sulla banda, viola dove sarebbe DXCC nuovo, banda in uso col bordo blu.

#include <QDialog>
#include <QString>
#include <QColor>

class LogBook;
class QLabel;
class QComboBox;
class QCheckBox;
class QTableWidget;

namespace nbm
{
  class GridWindow final : public QDialog
  {
    Q_OBJECT
  public:
    GridWindow (LogBook const& log, QWidget * parent = nullptr);
    void setStation (QString const& call, QString const& grid);
    void setBand (QString const& adifBand);   // es. "40M"
    // NBMODES-IC8TEM: i colori "quadrato nuovo" e "DXCC nuovo" seguono quelli delle righe di
    // decodifica (evidenziazione GridBand/DXCCBand), impostati dal main window.
    void setHighlightColors (QColor const& newGrid, QColor const& newDxcc);
    void refresh ();
  private:
    void fillCombo ();
    LogBook const& log_;
    QColor newGridColor_ {0xc8, 0xf2, 0xcf};   // default (bozzetto); sovrascritto dai colori decodifiche
    QColor newDxccColor_ {0xe9, 0xc8, 0xf5};
    QLabel * grid_swatch_ {nullptr};           // caselline di legenda, aggiornate col colore
    QLabel * dxcc_swatch_ {nullptr};
    QString call_;
    QString grid_;
    QString band_;
    QLabel * call_label_;
    QLabel * grid_label_;
    QLabel * dxcc_label_;
    QLabel * cont_label_;
    QLabel * cq_label_;
    QLabel * itu_label_;
    QComboBox * what_;
    QCheckBox * confirmed_;
    QLabel * hint_;
    QTableWidget * table_;
  };
}

#endif
