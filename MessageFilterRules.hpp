#ifndef MESSAGEFILTERRULES_HPP
#define MESSAGEFILTERRULES_HPP

#include "MessageFilterLogic.hpp"

#include <QString>

namespace MessageFilterRules
{
  struct Evaluation
  {
    MessageFilterLogic::FilterResult result;
    bool filtersApplied {false};
  };

  // caller: il mittente letto da DecodedText; serve solo con «guarda solo il nominativo di chi chiama» (voce 617)
  Evaluation evaluateMSK144Text(QString text, QString const& caller, MessageFilterLogic::FilterContext const& ctx);
}

#endif // MESSAGEFILTERRULES_HPP
