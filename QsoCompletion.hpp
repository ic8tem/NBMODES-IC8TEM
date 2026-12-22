#ifndef QSOCOMPLETION_HPP
#define QSOCOMPLETION_HPP

#include <memory>
#include <QString>
#include "QsoCompletionPhase.hpp"
#include "QsoLogData.hpp"

struct QsoCompletion
{
  using Phase = QsoCompletionPhase;
  enum class LogState {None, Pending, Accepted, Declined};

  QString call;
  QString mode;
  QString band;
  double trPeriod {0};
  Phase phase {Phase::Ordinary};
  LogState logState {LogState::None};
  bool clearDxPending {false};
  bool clearGridPending {false};
  QDateTime confirmedAt;
  // IC8TEM-Claude (19/12, voce 538, DK5EW): la Multi Answer a uno slot ha gia' chiuso questo QSO in aria (73/RR73) ed
  // e' andata avanti; la registrazione che arriva dopo (OK nella finestra Log QSO) non la fa avanzare di nuovo
  bool nbmMaClosed {false};
  bool nbmDeclined {false};   // voce 587: finestra Log QSO annullata dall'operatore
  bool nbmAloneDeclined {false};   // voce 649: annullata quella aperta senza il mio 73: non si riapre quando il 73 parte

  bool waiting () const
  {
    return phase == Phase::AwaitingFinal73 || phase == Phase::FinalReplyPending;
  }

  bool defersClear () const {return waiting () || phase == Phase::TimedOut;}

  bool matches (QString const& otherCall, QString const& otherMode,
                QString const& otherBand, double otherPeriod) const
  {
    return call == otherCall && mode == otherMode && band == otherBand
      && trPeriod == otherPeriod;
  }

  void cancel ()
  {
    phase = Phase::Cancelled;
    clearDxPending = false;
    clearGridPending = false;
  }
};

struct QsoLogRequest
{
  enum class Stage {Queued, ReadyToDisplay};
  QsoLogData data;
  std::shared_ptr<QsoCompletion> context;
  bool automatic {true};
  Stage stage {Stage::Queued};
  bool nbmAlone {false};   // voce 649: confermato da lui, registrato senza il mio 73: la TX di adesso non si tocca
};

enum class QsoRepeatEnd
{
  FinalReply,
  Deadline,
  OperatorStop,
  ActivityChanged,
  AutoDisabled,
  Fault,
  Superseded
};

#endif
