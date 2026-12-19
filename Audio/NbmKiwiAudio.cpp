// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 44b S7): decodificatore IMA ADPCM del KiwiSDR in audio USB, vedi NbmKiwiAudio.hpp.
#include "Audio/NbmKiwiAudio.hpp"

#include <algorithm>

namespace nbm
{
  namespace kiwi
  {
    namespace
    {
      int const StepTable[89] = {
        7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
        107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
        876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871,
        5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623,
        27086, 29794, 32767};
      int const IndexTable[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};
    }

    int ImaAdpcm::decodeNibble (int code)
    {
      int const step = StepTable[index_];
      index_ = std::min (88, std::max (0, index_ + IndexTable[code & 15]));
      int diff = step >> 3;
      if (code & 1) diff += step >> 2;
      if (code & 2) diff += step >> 1;
      if (code & 4) diff += step;
      if (code & 8) diff = -diff;
      prev_ = std::min (32767, std::max (-32768, prev_ + diff));
      return prev_;
    }

    void ImaAdpcm::decode (unsigned char const * data, int bytes, std::vector<float>& out)
    {
      if (bytes <= 0) return;
      out.reserve (out.size () + size_t (2 * bytes));
      for (int i = 0; i < bytes; ++i)
        {
          int const b = data[i];
          out.push_back (float (decodeNibble (b & 15)) / 32768.0f);
          out.push_back (float (decodeNibble (b >> 4)) / 32768.0f);
        }
    }
  }
}
