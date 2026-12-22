// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 660, IC8TEM: banda satellite RS-44 con la correzione Doppler): propagatore SGP4 per le
// orbite basse (periodo sotto 225 minuti). Dai numeri di un TLE da' posizione e velocita' del satellite nel
// riferimento TEME (equatore vero, equinozio medio). C++ puro: niente Qt, niente stati globali, niente eccezioni.
//
// Algoritmo: D. A. Vallado, P. Crawford, R. Hujsak, T. S. Kelso, «Revisiting Spacetrack Report #3», AIAA 2006-6753,
// https://celestrak.org/publications/AIAA/2006-6753/ (codice di riferimento sgp4unit: si puo' usare per qualunque
// scopo, gli autori chiedono solo di citarlo). Qui e' riscritto e ridotto alle orbite basse: manca SDP4 (Luna, Sole e
// risonanze), che serve solo sopra i 225 minuti. I nomi dei coefficienti sono quelli dell'articolo, per confrontarli.
// Prove con i vettori pubblicati: tests/unit/common/test_nbm_sgp4.cpp
#ifndef NBM_SGP4_HPP
#define NBM_SGP4_HPP

#include <cmath>

namespace nbm
{
  namespace sgp4
  {
    constexpr double kPi = 3.14159265358979323846;
    constexpr double kTwoPi = 2.0 * kPi;

    // costanti WGS72: sono quelle con cui vengono calcolati i TLE, con altre il risultato peggiora
    constexpr double kMu = 398600.8;              // km^3/s^2
    constexpr double kRadiusKm = 6378.135;        // raggio equatoriale
    constexpr double kJ2 = 0.001082616;
    constexpr double kJ3 = -0.00000253881;
    constexpr double kJ4 = -0.00000165597;
    constexpr double kDeepSpaceMinutes = 225.0;   // da questo periodo in su serve SDP4

    struct Elements
    {
      int norad {0};
      double epochJd {0};      // giorno giuliano UTC, parte intera (…,5)
      double epochFrac {0};    // frazione di giorno, tenuta a parte per la precisione
      double bstar {0};
      double inclo {0}, nodeo {0}, ecco {0}, argpo {0}, mo {0};   // radianti (ecco senza unita')
      double noKozai {0};      // radianti al minuto
    };

    class Propagator
    {
    public:
      Propagator () = default;              // non valido
      explicit Propagator (Elements const& e)
        : el_ (e)
      {
        double r[3] {0, 0, 0};
        double v[3] {0, 0, 0};
        valid_ = init () && run (0.0, r, v);   // all'epoca la posizione deve esserci
      }

      // falso: dati insensati o orbita con periodo >= 225 minuti
      bool valid () const {return valid_;}
      Elements const& elements () const {return el_;}

      // posizione (km) e velocita' (km/s) TEME a tanti minuti dall'epoca. Falso = errore SGP4 (satellite decaduto,
      // eccentricita' fuori campo) o propagatore non valido: allora r e v sono a zero
      bool at (double minutesSinceEpoch, double r[3], double v[3]) const
      {
        for (int i = 0; i < 3; ++i) r[i] = v[i] = 0.0;
        return valid_ && run (minutesSinceEpoch, r, v);
      }

    private:
      bool init ();
      bool run (double t, double r[3], double v[3]) const;

      Elements el_;
      bool valid_ {false};
      bool simple_ {false};          // perigeo sotto 220 km: attrito in forma ridotta
      double xke_ {0};               // moto medio a un raggio terrestre, radianti al minuto
      double no_ {0}, ao_ {0};       // moto medio e semiasse senza la correzione di Kozai
      double cosio_ {0}, sinio_ {0}, con41_ {0}, x1mth2_ {0}, x7thm1_ {0};
      double mdot_ {0}, argpdot_ {0}, nodedot_ {0}, nodecf_ {0};
      double eta_ {0}, cc1_ {0}, cc4_ {0}, cc5_ {0}, d2_ {0}, d3_ {0}, d4_ {0};
      double omgcof_ {0}, xmcof_ {0}, delmo_ {0}, sinmao_ {0};
      double t2cof_ {0}, t3cof_ {0}, t4cof_ {0}, t5cof_ {0};
      double xlcof_ {0}, aycof_ {0};
    };

    // coefficienti che non dipendono dal tempo
    inline bool Propagator::init ()
    {
      double const ecco = el_.ecco;
      double const bstar = el_.bstar;
      if (!std::isfinite (el_.epochJd + el_.epochFrac + bstar + el_.nodeo + el_.argpo + el_.mo)) return false;
      if (!(ecco >= 0.0 && ecco < 1.0)) return false;
      if (!(el_.inclo >= 0.0 && el_.inclo <= kPi)) return false;
      if (!(el_.noKozai > 0.0 && std::isfinite (el_.noKozai))) return false;

      double const j3oj2 = kJ3 / kJ2;
      double const eccsq = ecco * ecco;
      double const omeosq = 1.0 - eccsq;
      double const rteosq = std::sqrt (omeosq);
      cosio_ = std::cos (el_.inclo);
      sinio_ = std::sin (el_.inclo);
      double const cosio2 = cosio_ * cosio_;
      double const cosio4 = cosio2 * cosio2;

      // moto medio del TLE (Kozai) -> moto medio di Brouwer
      xke_ = 60.0 / std::sqrt (kRadiusKm * kRadiusKm * kRadiusKm / kMu);
      double const ak = std::pow (xke_ / el_.noKozai, 2.0 / 3.0);
      double const d1 = 0.75 * kJ2 * (3.0 * cosio2 - 1.0) / (rteosq * omeosq);
      double del = d1 / (ak * ak);
      double const adel = ak * (1.0 - del * del - del * (1.0 / 3.0 + 134.0 * del * del / 81.0));
      del = d1 / (adel * adel);
      no_ = el_.noKozai / (1.0 + del);
      if (!(no_ > 0.0) || kTwoPi / no_ >= kDeepSpaceMinutes) return false;
      ao_ = std::pow (xke_ / no_, 2.0 / 3.0);

      double const con42 = 1.0 - 5.0 * cosio2;
      con41_ = 3.0 * cosio2 - 1.0;
      x1mth2_ = 1.0 - cosio2;
      x7thm1_ = 7.0 * cosio2 - 1.0;
      double const po = ao_ * omeosq;
      double const pinvsq = 1.0 / (po * po);
      double const rp = ao_ * (1.0 - ecco);
      simple_ = rp < 220.0 / kRadiusKm + 1.0;

      // densita' dell'aria: con il perigeo sotto 156 km cambiano s e (q0 - s)^4
      double const perige = (rp - 1.0) * kRadiusKm;
      double sKm = 78.0;
      if (perige < 98.0) sKm = 20.0;
      else if (perige < 156.0) sKm = perige - 78.0;
      double const sfour = sKm / kRadiusKm + 1.0;
      double const q = (120.0 - sKm) / kRadiusKm;
      double const qzms24 = q * q * q * q;
      if (!(ao_ > sfour)) return false;     // orbita dentro la Terra

      double const tsi = 1.0 / (ao_ - sfour);
      eta_ = ao_ * ecco * tsi;
      double const etasq = eta_ * eta_;
      double const eeta = ecco * eta_;
      double const psisq = std::fabs (1.0 - etasq);
      double const coef = qzms24 * tsi * tsi * tsi * tsi;
      double const coef1 = coef / std::pow (psisq, 3.5);
      double const cc2 = coef1 * no_ * (ao_ * (1.0 + 1.5 * etasq + eeta * (4.0 + etasq))
                                        + 0.375 * kJ2 * tsi / psisq * con41_ * (8.0 + 3.0 * etasq * (8.0 + etasq)));
      cc1_ = bstar * cc2;
      double const cc3 = ecco > 1.0e-4 ? -2.0 * coef * tsi * j3oj2 * no_ * sinio_ / ecco : 0.0;
      cc4_ = 2.0 * no_ * coef1 * ao_ * omeosq
        * (eta_ * (2.0 + 0.5 * etasq) + ecco * (0.5 + 2.0 * etasq)
           - kJ2 * tsi / (ao_ * psisq)
             * (-3.0 * con41_ * (1.0 - 2.0 * eeta + etasq * (1.5 - 0.5 * eeta))
                + 0.75 * x1mth2_ * (2.0 * etasq - eeta * (1.0 + etasq)) * std::cos (2.0 * el_.argpo)));
      cc5_ = 2.0 * coef1 * ao_ * omeosq * (1.0 + 2.75 * (etasq + eeta) + eeta * etasq);

      // variazioni secolari dovute allo schiacciamento della Terra
      double const temp1 = 1.5 * kJ2 * pinvsq * no_;
      double const temp2 = 0.5 * temp1 * kJ2 * pinvsq;
      double const temp3 = -0.46875 * kJ4 * pinvsq * pinvsq * no_;
      mdot_ = no_ + 0.5 * temp1 * rteosq * con41_
        + 0.0625 * temp2 * rteosq * (13.0 - 78.0 * cosio2 + 137.0 * cosio4);
      argpdot_ = -0.5 * temp1 * con42 + 0.0625 * temp2 * (7.0 - 114.0 * cosio2 + 395.0 * cosio4)
        + temp3 * (3.0 - 36.0 * cosio2 + 49.0 * cosio4);
      double const xhdot1 = -temp1 * cosio_;
      nodedot_ = xhdot1 + (0.5 * temp2 * (4.0 - 19.0 * cosio2) + 2.0 * temp3 * (3.0 - 7.0 * cosio2)) * cosio_;
      nodecf_ = 3.5 * omeosq * xhdot1 * cc1_;

      omgcof_ = bstar * cc3 * std::cos (el_.argpo);
      xmcof_ = ecco > 1.0e-4 ? -2.0 / 3.0 * coef * bstar / eeta : 0.0;
      double const dm = 1.0 + eta_ * std::cos (el_.mo);
      delmo_ = dm * dm * dm;
      sinmao_ = std::sin (el_.mo);

      // termini a lungo periodo; con inclinazione 180 gradi si evita la divisione per zero
      double const onePlusCos = std::fabs (cosio_ + 1.0) > 1.5e-12 ? 1.0 + cosio_ : 1.5e-12;
      xlcof_ = -0.25 * j3oj2 * sinio_ * (3.0 + 5.0 * cosio_) / onePlusCos;
      aycof_ = -0.5 * j3oj2 * sinio_;

      t2cof_ = 1.5 * cc1_;
      if (!simple_)
        {
          double const cc1sq = cc1_ * cc1_;
          d2_ = 4.0 * ao_ * tsi * cc1sq;
          double const temp = d2_ * tsi * cc1_ / 3.0;
          d3_ = (17.0 * ao_ + sfour) * temp;
          d4_ = 0.5 * temp * ao_ * tsi * (221.0 * ao_ + 31.0 * sfour) * cc1_;
          t3cof_ = d2_ + 2.0 * cc1sq;
          t4cof_ = 0.25 * (3.0 * d3_ + cc1_ * (12.0 * d2_ + 10.0 * cc1sq));
          t5cof_ = 0.2 * (3.0 * d4_ + 12.0 * cc1_ * d3_ + 6.0 * d2_ * d2_ + 15.0 * cc1sq * (2.0 * d2_ + cc1sq));
        }
      return true;
    }

    // r e v si scrivono solo se il risultato e' buono
    inline bool Propagator::run (double t, double r[3], double v[3]) const
    {
      if (!std::isfinite (t)) return false;

      // variazioni secolari: schiacciamento della Terra e attrito
      double const xmdf = el_.mo + mdot_ * t;
      double const argpdf = el_.argpo + argpdot_ * t;
      double const t2 = t * t;
      double const nodem = std::fmod (el_.nodeo + nodedot_ * t + nodecf_ * t2, kTwoPi);
      double argpm = argpdf;
      double mm = xmdf;
      double tempa = 1.0 - cc1_ * t;
      double tempe = el_.bstar * cc4_ * t;
      double templ = t2cof_ * t2;
      if (!simple_)
        {
          double const dm = 1.0 + eta_ * std::cos (xmdf);
          double const temp = omgcof_ * t + xmcof_ * (dm * dm * dm - delmo_);
          mm = xmdf + temp;
          argpm = argpdf - temp;
          double const t3 = t2 * t;
          double const t4 = t3 * t;
          tempa -= d2_ * t2 + d3_ * t3 + d4_ * t4;
          tempe += el_.bstar * cc5_ * (std::sin (mm) - sinmao_);
          templ += t3cof_ * t3 + t4 * (t4cof_ + t * t5cof_);
        }
      double const am = ao_ * tempa * tempa;
      // semiasse consumato dall'attrito: il satellite e' caduto. Il codice di riferimento ha questo controllo (am < 0,95)
      // ma spento; senza, ore dopo il rientro le formule tornano a dare per qualche minuto posizioni senza senso
      if (!(tempa > 0.0 && am >= 0.95)) return false;
      double const nm = xke_ / (am * std::sqrt (am));
      double em = el_.ecco - tempe;
      if (!(em < 1.0 && em >= -0.001)) return false;       // eccentricita' fuori campo
      if (em < 1.0e-6) em = 1.0e-6;
      mm += no_ * templ;

      // termini a lungo periodo
      double const axnl = em * std::cos (argpm);
      double const templ2 = 1.0 / (am * (1.0 - em * em));
      double const aynl = em * std::sin (argpm) + templ2 * aycof_;
      double const u = std::fmod (mm + argpm + templ2 * xlcof_ * axnl, kTwoPi);

      // equazione di Keplero (correzione limitata, al massimo dieci giri)
      double eo1 = u;
      double sineo1 = 0.0;
      double coseo1 = 1.0;
      double step = 1.0;
      for (int k = 0; k < 10 && std::fabs (step) >= 1.0e-12; ++k)
        {
          sineo1 = std::sin (eo1);
          coseo1 = std::cos (eo1);
          step = (u - aynl * coseo1 + axnl * sineo1 - eo1) / (1.0 - coseo1 * axnl - sineo1 * aynl);
          if (std::fabs (step) >= 0.95) step = step > 0.0 ? 0.95 : -0.95;
          eo1 += step;
        }

      double const ecose = axnl * coseo1 + aynl * sineo1;
      double const esine = axnl * sineo1 - aynl * coseo1;
      double const el2 = axnl * axnl + aynl * aynl;
      double const pl = am * (1.0 - el2);
      if (!(pl > 0.0)) return false;                       // semilato retto negativo
      double const rl = am * (1.0 - ecose);
      double const rdotl = std::sqrt (am) * esine / rl;
      double const rvdotl = std::sqrt (pl) / rl;
      double const betal = std::sqrt (1.0 - el2);
      double const temp = esine / (1.0 + betal);
      double const sinu = am / rl * (sineo1 - aynl - axnl * temp);
      double const cosu = am / rl * (coseo1 - axnl + aynl * temp);
      double const sin2u = 2.0 * cosu * sinu;
      double const cos2u = 1.0 - 2.0 * sinu * sinu;
      double const temp1 = 0.5 * kJ2 / pl;
      double const temp2 = temp1 / pl;

      // termini a breve periodo
      double const mrt = rl * (1.0 - 1.5 * temp2 * betal * con41_) + 0.5 * temp1 * x1mth2_ * cos2u;
      if (!(mrt >= 1.0)) return false;                     // sotto il suolo: satellite decaduto
      double const su = std::atan2 (sinu, cosu) - 0.25 * temp2 * x7thm1_ * sin2u;
      double const xnode = nodem + 1.5 * temp2 * cosio_ * sin2u;
      double const xinc = el_.inclo + 1.5 * temp2 * cosio_ * sinio_ * cos2u;
      double const mvt = rdotl - nm * temp1 * x1mth2_ * sin2u / xke_;
      double const rvdot = rvdotl + nm * temp1 * (x1mth2_ * cos2u + 1.5 * con41_) / xke_;

      // versori: raggio (ux..) e direzione del moto (vx..)
      double const sinsu = std::sin (su);
      double const cossu = std::cos (su);
      double const snod = std::sin (xnode);
      double const cnod = std::cos (xnode);
      double const sini = std::sin (xinc);
      double const cosi = std::cos (xinc);
      double const ux = -snod * cosi * sinsu + cnod * cossu;
      double const uy = cnod * cosi * sinsu + snod * cossu;
      double const uz = sini * sinsu;
      double const vx = -snod * cosi * cossu - cnod * sinsu;
      double const vy = cnod * cosi * cossu - snod * sinsu;
      double const vz = sini * cossu;
      if (!std::isfinite (mrt + mvt + rvdot + ux + uy + uz + vx + vy + vz)) return false;

      double const vKmS = kRadiusKm * xke_ / 60.0;
      r[0] = mrt * ux * kRadiusKm;
      r[1] = mrt * uy * kRadiusKm;
      r[2] = mrt * uz * kRadiusKm;
      v[0] = (mvt * ux + rvdot * vx) * vKmS;
      v[1] = (mvt * uy + rvdot * vy) * vKmS;
      v[2] = (mvt * uz + rvdot * vz) * vKmS;
      return true;
    }
  }
}

#endif
