#ifndef NBM_ROW_CONFIDENCE_HPP
#define NBM_ROW_CONFIDENCE_HPP

// IC8TEM-Claude (31/12, voce 920, IC8TEM: «sicurezza della riga («sicura», «buona», «al limite») nel fumetto della riga»).
// Si legge dai segni che la riga porta gia', quindi vale per tutti i motori e non tocca ne' la riga ne' le scelte del programma.
// Solo FT8 e FT4 («~» e «+»): gli altri modi hanno altri segni, o nessun controllo di errore.

#include <QRegularExpression>
#include <QString>

namespace nbm { namespace rowconf {

enum class Level {None, Sure, Good, Edge};
enum class Why {None, Clean, Late, Priori, PrioriLate, Question, Warning};

struct Result
{
  Level level {Level::None};
  Why why {Why::None};
};

// row: la riga com'e' scritta in Attività di banda o Frequenza RX
inline Result of (QString const& row)
{
  static QRegularExpression const decode {R"(^\s*\d{4,6}\s+-?\d+\s+-?\d+\.\d+\s+\d+\s+[~+]\s+(\S.*)$)"};
  static QRegularExpression const question {R"(\s\?(\s|$))"};
  static QRegularExpression const priori {R"(\sa\d(\s|$))"};
  auto const m = decode.match (row);
  if (!m.hasMatch ()) return {};
  auto const text = m.captured (1);
  if (text.contains (QChar (0x26A0))) return {Level::Edge, Why::Warning};
  // voce 938: nella riga vera [?] segue uno spazio unificatore o il pallino, che \s non prende
  if (text.contains (QLatin1String ("[?]")) || question.match (text).hasMatch ()) return {Level::Edge, Why::Question};
  bool const late = text.contains (QLatin1String ("(L)"));
  if (priori.match (text).hasMatch ()) return {Level::Good, late ? Why::PrioriLate : Why::Priori};
  if (late) return {Level::Good, Why::Late};
  return {Level::Sure, Why::Clean};
}

}}

#endif
