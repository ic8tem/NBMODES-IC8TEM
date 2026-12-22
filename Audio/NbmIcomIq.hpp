// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_ICOM_IQ_HPP
#define NBM_ICOM_IQ_HPP
// IC8TEM-Claude (22/12, voce 557, IK0NHT, IC-7610): formato dei comandi e dei campioni della porta [USB 2] I/Q
// dell'IC-7610, senza radio e senza DLL (provato in tests/unit/common/test_nbm_icom_iq.cpp). Fonte: Icom «IC-7610 I/Q
// OUTPUT REFERENCE GUIDE» A7380-10EX: pag. 5 (campioni), pagg. 6-7 (comandi e risposte), pag. 8 (1A 0B).
#include <complex>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace nbm
{
  namespace icomiq
  {
    using Bytes = std::vector<unsigned char>;
    unsigned char constexpr RadioAddress = 0x98, PcAddress = 0xe0;

    // pag. 6-7: FE FE 98 E0 <comando> FD, completato con FF a multipli di 4 byte
    inline Bytes frame (Bytes const& cmd)
    {
      Bytes b {0xfe, 0xfe, RadioAddress, PcAddress};
      b.insert (b.end (), cmd.begin (), cmd.end ());
      b.push_back (0xfd);
      while (b.size () % 4) b.push_back (0xff);
      return b;
    }

    enum class Reply {None, Ok, Ng, Data};

    // Cerca nella lettura la risposta della radio a questo programma (FE FE E0 98 ... FD). I FF di riempimento e le
    // trame per altri si saltano. FB = accettato, FA = rifiutato, altro = dati (messi in data, dal byte di comando).
    // Prima si guardava solo il quinto byte: una lettura che cominciava con altro passava per «accettato».
    inline Reply parseReply (unsigned char const * p, std::size_t n, Bytes * data = nullptr)
    {
      for (std::size_t i = 0; i + 5 < n; ++i)
        {
          if (p[i] != 0xfe || p[i + 1] != 0xfe || p[i + 2] == 0xfe) continue;
          std::size_t end = i + 4;
          while (end < n && p[end] != 0xfd) ++end;
          if (end >= n) return Reply::None;
          if (p[i + 2] == PcAddress && p[i + 3] == RadioAddress && end > i + 4)
            {
              if (end == i + 5 && p[i + 4] == 0xfb) return Reply::Ok;
              if (end == i + 5 && p[i + 4] == 0xfa) return Reply::Ng;
              if (data) data->assign (p + i + 4, p + end);
              return Reply::Data;
            }
          i = end;
        }
      return Reply::None;
    }

    // pag. 5: I a 16 bit e poi Q a 16 bit, con segno, little-endian, a gruppi di 4 byte. Una lettura che finisce a
    // meta' di un gruppo tiene i byte avanzati per la prossima: I e Q non si scambiano mai.
    class Unpacker
    {
    public:
      void reset () {carry_ = 0;}
      void process (unsigned char const * p, std::size_t n, std::vector<std::complex<float>>& out)
      {
        out.clear ();
        out.reserve ((n + carry_) / 4);
        while (carry_ && n)
          {
            rest_[carry_++ & 3] = *p++;   // carry_ va da 0 a 3: la maschera lo dice anche a GCC (-Werror=stringop-overflow)
            --n;
            if (carry_ == 4)
              {
                out.push_back (sample (rest_));
                carry_ = 0;
              }
          }
        for (; n >= 4; p += 4, n -= 4) out.push_back (sample (p));
        while (n--) rest_[carry_++ & 3] = *p++;
      }

    private:
      static float value (unsigned char const * p)
      {
        return static_cast<float> (static_cast<std::int16_t> (static_cast<std::uint16_t> (p[0] | p[1] << 8))) / 32768.f;
      }
      static std::complex<float> sample (unsigned char const * p) {return {value (p), value (p + 2)};}
      unsigned char rest_[4] {};
      std::size_t carry_ {0};
    };
  }
}

#endif
