// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_MSKMAP_WINDOW_HPP
#define NBM_MSKMAP_WINDOW_HPP
// IC8TEM-Claude (29/12, voce 820): la finestra di MSKMAP. In alto la banda che scorre coi nominativi sulla loro frequenza, sotto i
// ping e le stazioni. Il doppio clic porta NBMODES sulla frequenza (Network/NbmQsyLink.hpp), non trasmette mai.
#include <QDateTime>
#include <QHash>
#include <QImage>
#include <QLocalSocket>
#include <QMainWindow>
#include <QPair>
#include <QRect>
#include <QSettings>
#include <QTimer>
#include <QVector>
#include "mskmap/receiver.hpp"

class QCheckBox;
class QDoubleSpinBox;
class QLabel;
class QPushButton;
class QTableWidget;

namespace nbm
{
  namespace mskmap
  {
    // chi trasmette, dal messaggio: «CQ I1ABC JN45», «IC8TEM I1ABC +05», anche col nominativo fra < >
    struct Sender {QString call, grid; bool cq {false};};
    Sender senderOf (QString const& message);

    class Band final : public QWidget
    {
      Q_OBJECT
    public:
      explicit Band (QWidget * parent = nullptr);
      void add (QVector<float> const& power, double centerMHz);
      void setRange (double lowMHz, double highMHz);           // il tratto decodificato: il resto e' velato
      void mark (QString const& call, double mhz);
      double mhzAt (int x) const;
      int xOf (double mhz) const;
      void clear ();
      Q_SIGNAL void picked (double mhz, QString const& call);

    protected:
      void paintEvent (QPaintEvent *) override;
      void mouseDoubleClickEvent (QMouseEvent *) override;
      void mouseMoveEvent (QMouseEvent *) override;
      QSize sizeHint () const override {return {900, 230};}

    private:
      struct Mark {QString call; double mhz; qint64 ms;};
      QImage fall_;
      int row_ {0};
      double center_ {0}, low_ {0}, high_ {0};
      float floor_ {0};
      QVector<Mark> marks_;
      QVector<QPair<QRect, Mark>> drawn_;      // i nominativi a video, per il doppio clic
    };

    class Window final : public QMainWindow
    {
      Q_OBJECT
    public:
      // port 0 = nessuna rete (prove); onlyHere: i pacchetti arrivano da questo PC; qsyServer: il NBMODES da spostare
      Window (QString const& settingsFile, QString const& logFile, int port, bool onlyHere, QString const& qsyServer, QWidget * parent = nullptr);
      ~Window () override;

      Q_SLOT void addLine (nbm::mskmap::Line line, bool isNew);
      Q_SLOT void setState (nbm::mskmap::State state);
      Q_SLOT void addSpectrum (QVector<float> power, double centerMHz);
      // call vuoto = solo la frequenza (clic sulla banda dove non c'e' un nominativo)
      void tune (double mhz, QString const& call = {}, QString const& grid = {});

    private:
      struct Station {QString grid; double mhz {0}; int best {-99}, pings {0}; qint64 last {0}; int row {-1};};
      void applyRange ();
      void refreshAges ();
      void refreshStations ();
      void clearAll ();
      void say (QString const&, bool bad = false);
      void tellHeard (QString const& call, QString const& grid, Line const&);
      void writeLog (Line const&);
      void flushLog (bool all);

      QSettings settings_;
      QString logFile_, qsyServer_;
      Decoder decoder_;
      std::unique_ptr<Port> port_;
      Band * band_;
      QLabel * status_, * answer_;
      QDoubleSpinBox * low_, * high_;
      QCheckBox * onlyCq_;
      QTableWidget * pings_, * stations_;
      QHash<int, int> rowOf_;                  // id del ping -> riga
      int firstRow_ {0};                       // righe tolte dall'inizio
      QHash<QString, Station> heard_;
      struct Told {qint64 hz {0}, ms {0};};
      QHash<QString, Told> told_;              // voce 851: stazioni gia' dette a NBMODES
      struct Open {Line line; qint64 at;};
      QVector<Open> pending_;                  // ping ancora aperti: nel file si scrivono quando non cambiano piu'
      double center_ {0};
      QLocalSocket socket_;
      QByteArray order_;
      QTimer ages_, noAnswer_;
      bool loading_ {false};
    };
  }
}

#endif
