// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 632, MAP65 e QMAP con SDRplay): sdrplay_api.dll FINTA per test_nbm_sdrplay: le funzioni che cerca
// Audio/NbmSdrPlay.cpp, un RSP sintetico (una portante ferma a 144,146 MHz; campioni ed eventi da un thread suo, come l'API
// vera) e i comandi FAKE_* per la prova. Delle strutture c'e' solo la disposizione dei campi. Non si installa.
#include <windows.h>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#define API extern "C" __declspec (dllexport)

namespace
{
  struct Device {char serial[64]; unsigned char hwVer; int tuner, duoMode; unsigned char valid; double duoFs; void * handle;};
  struct DevParams {double ppm, fsHz; unsigned char sync, reCal; char others[256];};
  struct Gain {int gRdB; unsigned char lna, sync; int minGr; float values[3];};
  struct Rf {double hz; unsigned char sync;};
  struct DcTuner {unsigned char cal, speedUp; int track, refresh;};
  struct Tuner {int bw, ifKHz, lo; Gain gain; Rf rf; DcTuner dc;};
  struct Correction {unsigned char dc, iq;};
  struct Decimation {unsigned char on, factor, wide;};
  struct Agc {int mode, setPoint; unsigned short attack, decay, delay, threshold; int sync;};
  struct Control {Correction correction; Decimation decimation; Agc agc; int adsb;};
  struct Channel {Tuner tuner; Control control; char others[256];};
  struct Params {DevParams * dev; Channel * a; Channel * b;};
  struct StreamInfo {unsigned int first; int gr, rf, fs; unsigned int count;};
  struct Callbacks
  {
    void (* stream) (short *, short *, StreamInfo *, unsigned int, unsigned int, void *);
    void * streamB;
    void (* event) (int, int, void *, void *);
  };

  double constexpr ToneRf = 144146000.0;
  int constexpr Fail = 1, TunerA = 1, SingleTuner = 1, RspDuo = 3, Removed = 2, Failure = 4, UpdateRf = 0x20000;

  std::mutex mutex;                         // per i due qui sotto
  std::map<std::string, double> values;     // chiamate contate, parametri trovati da Init, comandi della prova
  std::vector<int> events;                  // ancora da consegnare
  std::atomic<double> tunedHz {0};
  std::atomic<bool> stopping {false};
  std::atomic<DWORD> threadId {0};
  HANDLE thread = nullptr;
  bool isOpen = false, locked = false, selected = false;
  int handle = 0;
  DevParams dev;
  Channel rx;
  Params params {&dev, &rx, nullptr};
  Callbacks callbacks {};
  void * context = nullptr;

  // ogni chiamata si conta. right falso: fuori posto (API chiusa, RSP non rilasciato...). Dal thread dell'API il motore non ne
  // deve fare nessuna: con quella vera si resterebbe bloccati
  bool call (char const * name, bool right)
  {
    std::lock_guard<std::mutex> l {mutex};
    values[name] += 1;
    if (!right) values["misuse"] += 1;
    if (GetCurrentThreadId () == threadId) values["fromApiThread"] += 1;
    return right;
  }

  double value (char const * name)
  {
    std::lock_guard<std::mutex> l {mutex};
    auto const v = values.find (name);
    return v == values.end () ? std::nan ("") : v->second;
  }

  // comando slowMs: aprire, chiudere e risintonizzare durano tanto cosi' ognuno, come l'API vera su un PC vecchio. slowCalls:
  // quante chiamate lo sono state, contate quando cominciano
  void slow ()
  {
    double const ms = value ("slowMs");
    if (!(ms > 0)) return;
    {
      std::lock_guard<std::mutex> l {mutex};
      values["slowCalls"] += 1;
    }
    Sleep (DWORD (ms));
  }

  double nowMs ()
  {
    LARGE_INTEGER f, t;
    QueryPerformanceFrequency (&f);
    QueryPerformanceCounter (&t);
    return 1000.0 * double (t.QuadPart) / double (f.QuadPart);
  }

  // Il thread dell'API: 5 ms di campioni alla volta, in tempo reale (su un PC carico si recupera, fino a mezzo secondo). Un
  // evento chiesto prima di Uninit arriva comunque, col motore che si sta gia' chiudendo: e' il momento peggiore
  DWORD WINAPI run (void *)
  {
    threadId = GetCurrentThreadId ();
    double const rate = dev.fsHz / (rx.control.decimation.on ? rx.control.decimation.factor : 1);
    unsigned int const n = unsigned (rate / 200);
    std::vector<short> xi (n), xq (n);
    std::complex<double> z {1, 0};
    StreamInfo info {0, 0, 0, 0, n};
    bool flowing = true;
    double due = nowMs ();
    for (;;)
      {
        bool const last = stopping;
        std::vector<int> now;
        {
          std::lock_guard<std::mutex> l {mutex};
          now.swap (events);
        }
        for (int id : now)
          {
            char eventParams[16] {};
            callbacks.event (id, TunerA, eventParams, context);
            if (id == Removed || id == Failure) flowing = false;
            std::lock_guard<std::mutex> l {mutex};
            values["events"] += 1;
          }
        if (last) return 0;
        if (flowing)
          {
            double const hz = ToneRf - tunedHz;
            double const level = std::abs (hz) < rate / 2 ? 8000 : 0;
            auto const step = std::polar (1.0, 2 * 3.14159265358979323846 * hz / rate);
            for (unsigned int i = 0; i < n; ++i)
              {
                z *= step;
                xi[i] = short (level * z.real ());
                xq[i] = short (level * z.imag ());
              }
            z /= std::abs (z);
            callbacks.stream (xi.data (), xq.data (), &info, n, info.first == 0, context);
            info.first += n;
          }
        due += 5;
        double const ahead = due - nowMs ();
        if (ahead < -500) due = nowMs ();
        else if (ahead >= 1) Sleep (DWORD (ahead));
      }
  }
}

// un RSP di quel tipo appena collegato, e i conti da capo
API void FAKE_Reset (int hwVer)
{
  std::lock_guard<std::mutex> l {mutex};
  values.clear ();
  for (auto name : {"Open", "Close", "SelectDevice", "ReleaseDevice", "Init", "Uninit", "events", "misuse", "fromApiThread",
                    "failInit", "failUpdate", "slowCalls"})
    values[name] = 0;
  values["hwVer"] = hwVer;
  values["plugged"] = 1;
}
API void FAKE_Set (char const * name, double v) {std::lock_guard<std::mutex> l {mutex}; values[name] = v;}   // plugged, failInit, failUpdate, slowMs
API double FAKE_Get (char const * name) {return value (name);}
// evento mandato dal thread dell'API; staccato (2) e guasto (4) fermano anche i campioni
API void FAKE_Event (int id) {std::lock_guard<std::mutex> l {mutex}; events.push_back (id);}

API int sdrplay_api_Open () {slow (); call ("Open", !isOpen); isOpen = true; return 0;}
API int sdrplay_api_Close () {slow (); call ("Close", isOpen && !selected && !thread); isOpen = false; return 0;}
API int sdrplay_api_ApiVersion (float * version) {call ("ApiVersion", isOpen); *version = 3.15f; return 0;}
API int sdrplay_api_LockDeviceApi () {call ("LockDeviceApi", isOpen && !locked); locked = true; return 0;}
API int sdrplay_api_UnlockDeviceApi () {call ("UnlockDeviceApi", locked); locked = false; return 0;}
API int sdrplay_api_GetDevices (Device * d, unsigned int * n, unsigned int max)
{
  call ("GetDevices", locked);
  *n = max && value ("plugged") ? 1 : 0;
  if (!*n) return 0;
  std::memset (d, 0, sizeof *d);
  std::strcpy (d->serial, "FINTO00001");
  d->hwVer = (unsigned char) value ("hwVer");
  d->tuner = d->hwVer == RspDuo ? 3 : TunerA;    // l'RSPduo offre tutti e due i sintonizzatori e tutti i modi
  d->duoMode = d->hwVer == RspDuo ? 7 : 0;
  d->valid = 1;
  return 0;
}
API int sdrplay_api_SelectDevice (Device * d)
{
  slow ();
  if (!call ("SelectDevice", locked && !selected) || !value ("plugged")) return Fail;
  if (d->hwVer == RspDuo && (d->tuner != TunerA || d->duoMode != SingleTuner)) return Fail;
  d->handle = &handle;
  selected = true;
  // non i valori di serie: un campo dimenticato dal motore si deve vedere
  std::memset (&dev, 0x5a, sizeof dev);
  std::memset (&rx, 0x5a, sizeof rx);
  return 0;
}
API int sdrplay_api_ReleaseDevice (Device * d)
{
  slow ();
  call ("ReleaseDevice", selected && !thread && d->handle == &handle);
  selected = false;
  return 0;
}
API int sdrplay_api_GetDeviceParams (void * h, Params ** p)
{
  if (!call ("GetDeviceParams", selected && h == &handle)) return Fail;
  *p = &params;
  return 0;
}
API int sdrplay_api_Init (void * h, Callbacks * c, void * ctx)
{
  slow ();
  if (!call ("Init", selected && !thread && h == &handle) || value ("failInit")) return Fail;
  auto const& t = rx.tuner;
  auto const& k = rx.control;
  {
    std::lock_guard<std::mutex> l {mutex};
    for (auto const& v : std::map<std::string, double> {
        {"fsHz", dev.fsHz}, {"rfHz", t.rf.hz}, {"tunedHz", t.rf.hz}, {"bwType", t.bw}, {"ifType", t.ifKHz},
        {"gRdB", t.gain.gRdB}, {"LNAstate", t.gain.lna}, {"agc", k.agc.mode}, {"decimation", k.decimation.on},
        {"decimationFactor", k.decimation.factor}, {"wideBandSignal", k.decimation.wide}, {"DCenable", k.correction.dc},
        {"IQenable", k.correction.iq}})
      values[v.first] = v.second;
    events.clear ();
  }
  tunedHz = t.rf.hz;
  callbacks = *c;
  context = ctx;
  stopping = false;
  thread = CreateThread (nullptr, 0, run, nullptr, 0, nullptr);
  return 0;
}
API int sdrplay_api_Uninit (void * h)
{
  slow ();
  if (!call ("Uninit", thread && h == &handle) || GetCurrentThreadId () == threadId) return Fail;
  stopping = true;
  WaitForSingleObject (thread, INFINITE);
  CloseHandle (thread);
  thread = nullptr;
  threadId = 0;
  return 0;
}
API int sdrplay_api_Update (void * h, int tuner, int why, int)
{
  slow ();
  if (!call ("Update", thread && h == &handle && tuner == TunerA) || !value ("plugged") || value ("failUpdate")) return Fail;
  if (why & UpdateRf) tunedHz = rx.tuner.rf.hz;
  FAKE_Set ("tunedHz", tunedHz);
  return 0;
}
