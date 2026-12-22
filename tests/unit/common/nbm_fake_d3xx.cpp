// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 557, IK0NHT, IC-7610): FTD3XX.dll FINTA per test_nbm_icom_d3xx: le stesse funzioni FT_*,
// un'IC-7610 sintetica (tono a +1500 Hz dal centro, risposte CI-V della guida Icom) e i comandi FAKE_* per la prova
// (cavo staccato, risposta NG, altro dispositivo). Non si installa.
#include <windows.h>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <vector>

#define API extern "C" __declspec (dllexport)

namespace
{
  struct Node
  {
    uint32_t Flags, Type, ID, LocId;
    char SerialNumber[16];
    char Description[32];
    void * ftHandle;
  };
  std::atomic<int> plugged {1}, answer {0xfb}, foreign {0}, iqOn {0}, opened {0}, misuse {0};
  std::mutex mutex;
  std::vector<unsigned char> commands;     // tutto quello scritto sulla pipe 0x02
  std::vector<unsigned char> stream;       // byte I/Q non ancora letti
  bool replyPending = false;
  double phase = 0;
  int handle = 0;
  uint32_t constexpr IoError = 4, Timeout = 19;
}

API void FAKE_Set (int isPlugged, int answerByte, int isForeign)
{
  plugged = isPlugged;
  answer = answerByte;
  foreign = isForeign;
  if (!isPlugged) iqOn = 0;
}
API void FAKE_Clear () {std::lock_guard<std::mutex> l {mutex}; commands.clear (); misuse = 0;}
API int FAKE_Commands (unsigned char * out, int max)
{
  std::lock_guard<std::mutex> l {mutex};
  int const n = int (commands.size ()) < max ? int (commands.size ()) : max;
  if (n) std::memcpy (out, commands.data (), n);
  return n;
}
API int FAKE_Opened () {return opened;}
API int FAKE_Misuse () {return misuse;}      // chiamate con la porta chiusa

API uint32_t __stdcall FT_CreateDeviceInfoList (uint32_t * n) {*n = plugged ? 1 : 0; return 0;}
API uint32_t __stdcall FT_GetDeviceInfoList (Node * d, uint32_t * n)
{
  if (!plugged) {*n = 0; return 0;}
  std::memset (d, 0, sizeof *d);
  d->Flags = 4;
  std::strcpy (d->SerialNumber, "000000000001");
  std::strcpy (d->Description, foreign ? "FTDI FT601 Bridge" : "IC-7610 SuperSpeed-FIFO Bridge");
  *n = 1;
  return 0;
}
API uint32_t __stdcall FT_Create (void * arg, uint32_t flags, void ** h)
{
  if (!plugged || arg || flags != 0x10 || opened) return 3;
  opened = 1;
  *h = &handle;
  return 0;
}
API uint32_t __stdcall FT_Close (void * h) {if (h != &handle || !opened) ++misuse; opened = 0; return 0;}
API uint32_t __stdcall FT_SetPipeTimeout (void *, unsigned char, uint32_t) {return 0;}
API uint32_t __stdcall FT_AbortPipe (void *, unsigned char) {if (!opened) ++misuse; return 0;}
API uint32_t __stdcall FT_WritePipe (void * h, unsigned char pipe, unsigned char * p, uint32_t n, uint32_t * done, void *)
{
  *done = 0;
  if (h != &handle || !opened || pipe != 0x02) {++misuse; return 1;}
  if (!plugged) return IoError;
  std::lock_guard<std::mutex> l {mutex};
  commands.insert (commands.end (), p, p + n);
  if (n >= 8 && p[4] == 0x1a && p[5] == 0x0b && answer == 0xfb) iqOn = p[6];
  replyPending = true;
  *done = n;
  return 0;
}
API uint32_t __stdcall FT_ReadPipe (void * h, unsigned char pipe, unsigned char * p, uint32_t n, uint32_t * done, void *)
{
  *done = 0;
  if (h != &handle || !opened) {++misuse; return 1;}
  if (!plugged) return IoError;
  if (pipe == 0x82)
    {
      std::lock_guard<std::mutex> l {mutex};
      if (!replyPending || !answer) return Timeout;
      replyPending = false;
      unsigned char const r[8] {0xfe, 0xfe, 0xe0, 0x98, (unsigned char) answer.load (), 0xfd, 0xff, 0xff};
      std::memcpy (p, r, 8);
      *done = 8;
      return 0;
    }
  if (!iqOn) {Sleep (50); return Timeout;}
  // tempo reale: 1,92 MS/s per 4 byte; una lettura ogni volta 3 byte piu' corta, cosi' i gruppi I/Q si spezzano
  uint32_t const want = n - 3;
  Sleep (want / 7680);
  while (stream.size () < want)
    {
      phase += 2 * 3.14159265358979323846 * 1500.0 / 1920000.0;
      if (phase > 6.283185307179586) phase -= 6.283185307179586;
      for (double v : {std::cos (phase), std::sin (phase)})
        {
          int const s = int (v * 8000);
          stream.push_back (s & 0xff);
          stream.push_back ((s >> 8) & 0xff);
        }
    }
  std::memcpy (p, stream.data (), want);
  stream.erase (stream.begin (), stream.begin () + want);
  *done = want;
  return 0;
}
