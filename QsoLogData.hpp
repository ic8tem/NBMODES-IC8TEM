#ifndef QSOLOGDATA_HPP
#define QSOLOGDATA_HPP

#include <QDateTime>
#include <QString>

#include "Radio.hpp"
#include "SpecialOperatingActivity.hpp"

struct QsoLogData
{
  QString call;
  QString grid;
  QString mode;
  QString rptSent;
  QString rptRcvd;
  QDateTime dateTimeOn;
  QDateTime dateTimeOff;
  Radio::Frequency dialFreq {0};
  Radio::Frequency nbmDialRx {0};   // voce 838: dial RX alla richiesta di log, senza audio
  bool noSuffix {false};
  QString xSent;
  QString xRcvd;
  SpecialOperatingActivity specOp {SpecialOperatingActivity::NONE};
  QString myCall;
  QString myGrid;
  QString operatorCall;
  QString contestName;
  bool individualContestName {false};
  bool superFox {false};
  // IC8TEM-Claude (9/12, voce 5): registrazione all'RR73, la finestra di log non si mostra (accept subito)
  bool nbmNoDialog {false};
  // IC8TEM-Claude (5/12, V9): coppia crossband attiva: dialFreq e' la salita (TX), freqRx la
  // discesa (RX) e satName il satellite (vuoto per lo split 160 m); 0 = QSO normale
  Radio::Frequency freqRx {0};
  QString satName;
  // IC8TEM-Claude (22/12, voce 553, DK5EW e IC8TEM): QSO chiesto con la Multi Answer accesa (nbmMa) e, deciso quando la
  // richiesta si apre, da scrivere solo nel file della MA col log diviso (nbmSplit: niente log di sempre, wsjtx.log, UDP,
  // log in rete). Vedi logbook/NbmMaLogFile.hpp
  bool nbmMa {false};
  bool nbmSplit {false};
};

#endif
