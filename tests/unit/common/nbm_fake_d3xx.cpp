// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 557, IK0NHT, IC-7610): FTD3XX.dll FINTA per test_nbm_icom_d3xx: le stesse funzioni FT_*,
// un'IC-7610 sintetica (tono a +1500 Hz dal centro, risposte CI-V della guida Icom) e i comandi FAKE_* per la prova
// (cavo staccato, risposta NG, altro dispositivo). Non si installa.
#include <windows.h>
#include <algorithm>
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
  std::atomic<int> plugged {1}, answer {0xfb}, foreign {0}, iqOn {0}, opened {0}, misuse {0}, slowMs {0};
  std::mutex mutex;
  std::vector<unsigned char> commands;     // tutto quello scritto sulla pipe 0x02
  bool replyPending = false;
  int handle = 0;
  uint32_t constexpr IoError = 4, Timeout = 19;

  // I/Q in tempo reale: 1,92 MS/s di 4 byte. Un periodo del tono (1500 Hz) sono 1280 campioni, e si copia da li': il
  // dispositivo finto non costa CPU
  double constexpr BytesPerMs = 7680;
  uint32_t constexpr Period = 1280 * 4;
  uint64_t sent = 0;                       // byte dati dall'apertura
  double clockMs = 0, clockSent = 0;       // orologio e byte da cui si contano i tempi

  unsigned char const * tone ()
  {
    static std::vector<unsigned char> const bytes = [] {
        std::vector<unsigned char> b;
        for (int i = 0; i < 1280; ++i)
          {
            double const phase = 2 * 3.14159265358979323846 * (i + 1) / 1280;
            for (double v : {std::cos (phase), std::sin (phase)})
              {
                int const s = int (v * 8000);
                b.push_back (s & 0xff);
                b.push_back ((s >> 8) & 0xff);
              }
          }
        return b;
      } ();
    return bytes.data ();
  }

  double nowMs ()
  {
    LARGE_INTEGER f, t;
    QueryPerformanceFrequency (&f);
    QueryPerformanceCounter (&t);
    return 1000.0 * double (t.QuadPart) / double (f.QuadPart);
  }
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
API void FAKE_Slow (int ms) {slowMs = ms;}       // quanto durano aprire la porta, chiuderla e una risposta della radio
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
  Sleep (DWORD (slowMs));
  if (!plugged || arg || flags != 0x10 || opened) return 3;
  opened = 1;
  sent = 0;                                // da capo, se no l'apertura dopo scambierebbe I e Q
  clockMs = 0;
  *h = &handle;
  return 0;
}
API uint32_t __stdcall FT_Close (void * h)
{
  Sleep (DWORD (slowMs));
  if (h != &handle || !opened) ++misuse;
  opened = 0;
  return 0;
}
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
      Sleep (DWORD (slowMs));
      std::lock_guard<std::mutex> l {mutex};
      if (!replyPending || !answer) return Timeout;
      replyPending = false;
      unsigned char const r[8] {0xfe, 0xfe, 0xe0, 0x98, (unsigned char) answer.load (), 0xfd, 0xff, 0xff};
      std::memcpy (p, r, 8);
      *done = 8;
      return 0;
    }
  if (!iqOn) {Sleep (50); return Timeout;}
  // una lettura ogni volta 3 byte piu' corta, cosi' i gruppi I/Q si spezzano. Su un PC carico si recupera, fino a mezzo secondo
  uint32_t const want = n - 3;
  double ahead = clockMs + (double (sent + want) - clockSent) / BytesPerMs - nowMs ();
  if (ahead < -500)
    {
      clockMs = nowMs ();
      clockSent = double (sent);
      ahead = want / BytesPerMs;
    }
  if (ahead >= 1) Sleep (DWORD (ahead));
  for (uint32_t i = 0; i < want;)
    {
      uint32_t const at = uint32_t ((sent + i) % Period), k = std::min (Period - at, want - i);
      std::memcpy (p + i, tone () + at, k);
      i += k;
    }
  sent += want;
  *done = want;
  return 0;
}
