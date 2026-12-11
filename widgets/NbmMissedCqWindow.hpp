// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM - voce 183: finestra «CQ persi» (idea di VU3EXH dal firmware sBITX, codice scritto da zero;
// vedi NbmMissedCq.hpp). Si crea al primo uso; raccoglie solo mentre e' aperta.
#ifndef NBM_MISSED_CQ_WINDOW_HPP
#define NBM_MISSED_CQ_WINDOW_HPP

#include <QWidget>

#include "widgets/NbmMissedCq.hpp"

class QTableWidget;
class QLabel;
class QTimer;

namespace nbm
{
  class MissedCqWindow : public QWidget
  {
    Q_OBJECT
  public:
    explicit MissedCqWindow (QWidget * parent);
    // un CQ decodificato (il chiamante ha gia' controllato che la finestra e' aperta)
    void noteCq (QString const& call, QString const& band, QString const& mode, int snr, QString const& line, bool worked);
    void noteWorked (QString const& call, QString const& band);
    int entries () const {return store_.size ();}

  Q_SIGNALS:
    void callRequested (QString const& line, QString const& mode, QString const& band);

  protected:
    void showEvent (QShowEvent *) override;
    void hideEvent (QHideEvent *) override;

  private:
    void refresh (bool full = true);
    missedcq::Store store_;
    QTableWidget * table_;
    QLabel * info_;
    QTimer * timer_;
    bool dirty_ {false};
  };
}

#endif
