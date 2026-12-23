// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 234 (11/12, idea da Decodium 4 di IU8LMC, «Decode History»): ricerca nelle decodifiche
// salvate in ALL.TXT (e nei file divisi per anno o mese) per nominativo, banda, modo e date UTC, con esportazione CSV.
// Niente database: il file si legge solo quando l'operatore preme Cerca, in un thread a parte, riga per riga
// (poca RAM anche con ALL.TXT di decine di MB); al massimo 5000 righe mostrate, le piu' recenti.
#pragma once

#include <QDialog>
#include <QPointer>
#include <QVector>
#include <atomic>
#include <memory>

#include "NbmDecodiumIdeas.hpp"

class QLineEdit;
class QComboBox;
class QDateEdit;
class QCheckBox;
class QPushButton;
class QLabel;
class QTableWidget;
class QThread;

namespace nbm
{
  class DecodeHistoryDialog : public QDialog
  {
    Q_OBJECT

  public:
    DecodeHistoryDialog (QString const& dataDir, QWidget * parent = nullptr);
    ~DecodeHistoryDialog () override;
    void setCall (QString const& call);   // riempie il nominativo (es. il DX call attuale)

  private:
    struct Result
    {
      QVector<history::Line> lines;   // le piu' recenti, in ordine di tempo
      qint64 matched {0};
      qint64 scanned {0};
      int files {0};
      bool cancelled {false};
      bool noMemory {false};   // IC8TEM-Claude (22/12, voce 551)
    };

    void startSearch ();
    void stopSearch ();
    void showResult (std::shared_ptr<Result> r);
    void exportCsv ();

    QString dataDir_;
    QLineEdit * text_;
    QComboBox * band_;
    QComboBox * mode_;
    QDateEdit * from_;
    QDateEdit * to_;
    QCheckBox * useDates_;
    QCheckBox * rxOnly_;
    QPushButton * search_;
    QPushButton * export_;
    QLabel * summary_;
    QTableWidget * table_;
    QThread * worker_ {nullptr};
    std::shared_ptr<std::atomic<bool>> cancel_;
    QVector<history::Line> shown_;
  };
}
