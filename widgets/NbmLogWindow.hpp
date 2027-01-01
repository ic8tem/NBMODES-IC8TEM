// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (7/12, bozzetto approvato): finestra Log come quella di MSHV-IC8TEM (HvLogW), sul file ADIF di
// NBMODES. Menu (log nuovo, copia, aggiungi ADIF/altri log senza doppioni, esporta selezionati/tutto in ADIF,
// Cabrillo, EDI, doppi, statistica), ricerca, azzeramento fittizio (vista dalla data scelta), tabella ordinabile,
// modifica, aggiunta a mano, eliminazione con conferma. Ogni scrittura fa prima una copia del log.
#ifndef NBM_LOG_WINDOW_HPP
#define NBM_LOG_WINDOW_HPP

#include <QDateTime>
#include <QDialog>
#include <QStringList>
#include <functional>

#include "widgets/NbmQsoFix.hpp"

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSettings;
class QTableWidget;

namespace nbm
{
  class LogWindow final : public QDialog
  {
    Q_OBJECT
  public:
    struct Hooks
    {
      std::function<void ()> logChanged;                 // dopo ogni scrittura (il programma rilegge «gia' lavorato»)
      std::function<void (int kind)> importOther;        // Aggiungi da QLog/Log4OM/CQRLOG/KLog (kind come nbmImportQsosDialog)
      // IC8TEM-Claude (22/12, voce 517): «Aggiungi ADIF» in un thread a parte (MainWindow::nbmImportQsosFrom); done dopo
      std::function<void (QString const& path, std::function<void ()> done)> importAdif;
      std::function<QString ()> myCall;
      std::function<QString ()> myGrid;
      std::function<void (int target, QStringList records)> upload;   // 0 Club Log, 1 QRZ, 2 eQSL, 3 LoTW (voce 57)
      std::function<bool (QString const& call)> isUsa;                                   // voce 858: stazione dei 50 stati
      std::function<QString (QString const& call, QString const& grid)> usState;         // stato sicuro oppure vuoto
      // voce 940: QSO appena corretti (com'erano, come sono). group = tanti insieme: una domanda sola
      std::function<void (qsofix::Pairs const& pairs, bool group)> corrected;
      // voce 941: QSO non inviati, quanti e finestra con l'elenco
      std::function<int ()> notSentCount;
      std::function<void ()> notSent;
      std::function<void ()> fictChanged;                // azzeramento fittizio cambiato (vale anche per il «gia' lavorato»)
    };
    LogWindow (QString const& adifPath, QSettings * settings, Hooks hooks, QWidget * parent = nullptr);
    void reload ();
    // IC8TEM-Claude (16/12, voce 405, IK3BNO: «non mette a log»): un QSO appena registrato si vede subito, se la
    // finestra e' aperta e non ha modifiche a meta' (prima bisognava richiuderla e riaprirla dal menu)
    void refreshIfIdle ();
    QString path () const {return path_;}
    void refreshNotSent ();   // voce 941: il numero sul pulsante

  private:
    void fill ();
    bool save (QString const& why);
    QList<int> selectedRecords () const;
    void exportAdif (bool selectedOnly);
    void exportCabrillo ();
    void exportEdi ();
    void oqrsExtract ();   // IC8TEM-Claude (12/12, IZ7NLJ): QSO con una stazione per l'OQRS
    bool refuseLogPath (QString const& dst, QWidget * parent);   // vero (e avviso) se dst e' il file del log
    void findDuplicates ();
    void showStatistics ();
    void fillStates ();   // voce 858
    void showStates ();   // voce 867
    void editQso (int record, bool isNew);
    void deleteSelected ();
    void newLog (bool keepOld);

    QString path_;
    QSettings * settings_;
    Hooks hooks_;
    QString header_;
    QStringList records_;
    QStringList loaded_;      // com'erano sul disco all'ultima lettura (nbm::logbook::rebase)
    qint64 loadedSize_ {-1};
    QDateTime loadedTime_;
    bool retryQueued_ {false};   // voce 447 A1: rilettura da riprovare dopo una finestra di dialogo
    QTableWidget * table_;
    QLineEdit * find_;
    QCheckBox * fictOn_;
    QLineEdit * fictWhen_;
    QLabel * count_;
    QPushButton * notSent_ {nullptr};
  };
}

#endif
