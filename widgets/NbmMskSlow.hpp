// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (30/12, voce 904, IC8TEM: sui PC lenti solo un avviso che suggerisce di stringere F Tol): il decoder MSK144
// in tempo reale (mskrtd) lavora a ogni mezzo blocco, 299 ms, e il suo tempo cresce con F Tol. Se per una dozzina di secondi
// prende piu' di meta' del tempo, una volta sola si dice; F Tol non si tocca mai.
// Prova: test_nbm_msk_slow.
#pragma once
namespace nbm
{
  class MskSlow
  {
  public:
    static int constexpr kBlockMs = 299;
    static int constexpr kLimitMs = kBlockMs / 2;
    static int constexpr kBlocks = 40;       // circa 12 s
    static int constexpr kSlowPct = 60;      // blocchi oltre il limite
    static int constexpr kAdviceHz = 100;    // sotto non c'e' piu' niente da suggerire
    // ms del decoder nel blocco. true = da avvisare adesso (una volta per ogni valore di F Tol, mai due per lo stesso)
    bool observe (double ms, int ftolHz)
    {
      if (ftolHz != ftol_) {ftol_ = ftolHz; blocks_ = slow_ = 0; sum_ = 0;}
      if (ftolHz <= kAdviceHz || ftolHz >= told_) return false;
      ++blocks_;
      sum_ += ms;
      if (ms > kLimitMs) ++slow_;
      if (blocks_ < kBlocks) return false;
      bool const tell = slow_ * 100 >= kSlowPct * blocks_;
      mean_ = int (sum_ / blocks_ + 0.5);
      blocks_ = slow_ = 0;
      sum_ = 0;
      if (tell) told_ = ftolHz;
      return tell;
    }
    int meanMs () const {return mean_;}
  private:
    int ftol_ {-1}, blocks_ {0}, slow_ {0}, mean_ {0};
    int told_ {1 << 30};    // gia' avvisato con questo F Tol: si riparla solo se resta lento con uno piu' stretto
    double sum_ {0};
  };
}
