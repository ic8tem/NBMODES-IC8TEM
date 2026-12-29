// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 824, IC8TEM: «Tutte e due»): finestra «LiveCQ», chi si sta sentendo sulla banda in uso secondo il
// sito di N6NU. La lettura e' spenta di serie (casella nella finestra) e gira solo con la finestra a schermo.
#ifndef NBM_LIVECQ_WINDOW_HPP
#define NBM_LIVECQ_WINDOW_HPP

#include <QVector>
#include <QWidget>

#include "Network/NbmLiveCqRead.hpp"

class QCheckBox;
class QLabel;
class QSettings;
class QTableWidget;

namespace nbm
{
  class LiveCqWindow final : public QWidget
  {
    Q_OBJECT
  public:
    LiveCqWindow (livecq::Reader * reader, QSettings * settings, QWidget * parent);   // reader resta di chi lo crea
    ~LiveCqWindow () override;
    static LiveCqWindow * find (QObject * parent);   // la finestra aperta, se c'e'

    Q_SIGNAL void activated (nbm::livecq::Report const&);   // doppio clic: nominativo, locatore e frequenza, mai la TX

  protected:
    void showEvent (QShowEvent *) override;
    void hideEvent (QHideEvent *) override;
    void changeEvent (QEvent *) override;
    void closeEvent (QCloseEvent *) override;

  private:
    void updateActive ();
    void updateState ();
    void fill (QVector<livecq::Report> const& rows);

    QPointer<livecq::Reader> reader_;
    QSettings * settings_;
    QCheckBox * read_;
    QLabel * status_;
    QTableWidget * table_;
    QVector<livecq::Report> rows_;
    QString updated_;
  };
}

#endif
