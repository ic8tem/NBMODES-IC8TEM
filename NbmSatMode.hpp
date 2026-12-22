#ifndef NBM_SAT_MODE_HPP
#define NBM_SAT_MODE_HPP

// IC8TEM-Claude (22/12, voce 660, IV3DXW: «per RS44 FT4 direi che servono due cose: il full duplex [...] la scrittura della
// frequenza TX, RX, il modo SAT e il nome SAT nei campi»): SAT_MODE del log dalle due frequenze del QSO. RS-44 = VU (salita 2 m,
// discesa 70 cm), QO-100 = SX (13 cm, 3 cm). Le sigle sono quelle dell'elenco della finestra Log QSO, le stesse di eQSL; per
// LoTW il campo non conta. Funzione pura, prove in tests/unit/common/test_nbm_crossband.cpp.

#include <QString>
#include <QtGlobal>

namespace nbm
{
  namespace satmode
  {
    // lettera AMSAT della banda; 0 = banda senza lettera nelle sigle dell'elenco
    inline char band (qint64 hz)
    {
      struct Range {qint64 low; qint64 high; char letter;};
      static constexpr Range ranges[] {
        {21000000LL, 21450000LL, 'H'}, {28000000LL, 29700000LL, 'A'}, {144000000LL, 148000000LL, 'V'},
        {420000000LL, 450000000LL, 'U'}, {1240000000LL, 1300000000LL, 'L'}, {2300000000LL, 2450000000LL, 'S'},
        {10000000000LL, 10500000000LL, 'X'}};
      for (auto const& r : ranges) if (hz >= r.low && hz <= r.high) return r.letter;
      return 0;
    }

    // sigla dalla salita e dalla discesa (Hz); vuota se questa coppia di bande non ne ha una nell'elenco
    inline QString code (qint64 uplink, qint64 downlink)
    {
      struct Name {char up; char down; char const * code;};
      static constexpr Name names[] {
        {'V', 'U', "VU"}, {'U', 'V', "UV"}, {'V', 'S', "VS"}, {'U', 'S', "US"},
        {'L', 'U', "LU"}, {'L', 'S', "LS"}, {'L', 'X', "LX"}, {'S', 'X', "SX"},
        {'V', 'A', "A"}, {'H', 'A', "K"}, {'H', 'V', "T"}};   // 10 e 15 m: nell'elenco hanno solo il nome di una volta
      char const up = band (uplink), down = band (downlink);
      for (auto const& n : names) if (n.up == up && n.down == down) return QString::fromLatin1 (n.code);
      return {};
    }
  }
}

#endif
