// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 233 (11/12, idea da Decodium 4 di IU8LMC, «Settings search»): casella «Cerca nelle
// impostazioni» sopra le schede. Scrivi «ptt» e scegli: si apre la scheda giusta, la casella si vede e lampeggia.
// La logica di confronto e' in NbmDecodiumIdeas.hpp (nbm::search), provata da test_nbm_decodium.
#pragma once

#include <QPointer>
#include <QVector>
#include <QWidget>

class QTabWidget;
class QLineEdit;
class QCompleter;
class QStandardItemModel;

namespace nbm
{
  class SettingsSearch : public QWidget
  {
    Q_OBJECT

  public:
    explicit SettingsSearch (QTabWidget * tabs, QWidget * parent = nullptr);

    // indice da rifare (finestra riaperta: caselle mostrate o nascoste secondo la radio e il modo)
    void invalidate () {dirty_ = true;}

  protected:
    bool eventFilter (QObject * o, QEvent * e) override;

  private:
    struct Entry
    {
      QPointer<QWidget> target;   // cosa mostrare e far lampeggiare
      QPointer<QWidget> focus;    // dove mettere il cursore (il campo accanto all'etichetta)
      QString shown;              // «Radio › Porta seriale»
      QString norm;               // testo normalizzato su cui si cerca
      QString tipNorm;            // fumetto normalizzato (vale meno)
    };

    void rebuild ();
    void refresh (QString const& text);
    void go (int entry);
    void flash (QWidget * w);

    QTabWidget * tabs_;
    QLineEdit * edit_;
    QCompleter * completer_;
    QStandardItemModel * model_;
    QVector<Entry> entries_;
    bool dirty_ {true};
  };

  // voce 855: apre le linguette interne (QTabWidget dentro una scheda) che contengono target, fino a stop escluso
  void showInnerTabs (QWidget * target, QWidget const * stop);

  // la mette sopra le schede (layout verticale della finestra delle impostazioni)
  SettingsSearch * installSettingsSearch (QTabWidget * tabs);
}
