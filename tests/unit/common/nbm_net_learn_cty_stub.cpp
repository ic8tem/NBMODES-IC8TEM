// IC8TEM-Claude (11/12, voce 11): test_nbm_net_learn non usa il cty.dat (le righe di prova passano cty = nullptr);
// questo sostituto evita di collegare wsjt_qt intero (che si porta dietro il decoder Fortran)
#include "logbook/AD1CCty.hpp"
#include <cmath>
AD1CCty::Record::Record () : continent {}, CQ_zone {0}, ITU_zone {0}, latitude {NAN}, longtitude {NAN}, UTC_offset {0} {}
AD1CCty::Record AD1CCty::lookup (QString const&) const {return Record {};}
