// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 632, MAP65 e QMAP con SDRplay): sdrplay_api.dll FINTA per test_nbm_sdrplay: le funzioni che cerca
// Audio/NbmSdrPlay.cpp, un RSP sintetico (una portante ferma a 144,146 MHz; campioni ed eventi da un thread suo, come l'API
// vera) e i comandi FAKE_* per la prova. Delle strutture c'e' solo la disposizione dei campi. Non si installa.
//
// Voce 813: l'RSPduo in Dual Tuner (due flussi, il secondo sfasato di DuoPhase e a meta' ampiezza), consegnati in disordine se si
// chiede (comando messy), due ricevitori collegati (second = hwVer dell'altro), stadi dell'LNA rifiutati oltre maxLna, antenne.
#include <windows.h>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#define API extern "C" __declspec (dllexport)

namespace
{
  struct Device {char serial[64]; unsigned char hwVer; int tuner, duoMode; unsigned char valid; double duoFs; void * handle;};
  struct DxParams {unsigned char hdr, biasT; int antenna; unsigned char notch, dab;};
  struct DevParams
  {
    double ppm;
    struct {double hz; unsigned char sync, reCal;} fs;     // a parte, coi suoi byte di riempimento: 24 fin qui
    unsigned int syncSample, syncPeriod;
    unsigned char resets[3];
    int mode;
    unsigned int perPacket;
    unsigned char rsp1a[2], rsp2;
    int duoRef;
    DxParams dx;
    char others[256];
  };
  struct Rsp2Tuner {unsigned char biasT; int amPort, antenna; unsigned char notch;};
  struct DuoTuner {unsigned char biasT; int amPort; unsigned char notches[3], resets[2];};
  struct Gain {int gRdB; unsigned char lna, sync; int minGr; float values[3];};
  struct Rf {double hz; unsigned char sync;};
  struct DcTuner {unsigned char cal, speedUp; int track, refresh;};
  struct Tuner {int bw, ifKHz, lo; Gain gain; Rf rf; DcTuner dc;};
  struct Correction {unsigned char dc, iq;};
  struct Decimation {unsigned char on, factor, wide;};
  struct Agc {int mode, setPoint; unsigned short attack, decay, delay, threshold; int sync;};
  struct Control {Correction correction; Decimation decimation; Agc agc; int adsb;};
  struct Channel {Tuner tuner; Control control; unsigned char rsp1aBiasT; Rsp2Tuner rsp2; DuoTuner duo; char others[256];};
  struct Params {DevParams * dev; Channel * a; Channel * b;};
  struct StreamInfo {unsigned int first; int gr, rf, fs; unsigned int count;};
  struct Callbacks
  {
    void (* stream) (short *, short *, StreamInfo *, unsigned int, unsigned int, void *);
    void (* streamB) (short *, short *, StreamInfo *, unsigned int, unsigned int, void *);
    void (* event) (int, int, void *, void *);
  };

  double constexpr ToneRf = 144146000.0;
  int constexpr Fail = 1, TunerA = 1, SingleTuner = 1, RspDuo = 3, Removed = 2, Failure = 4, UpdateRf = 0x20000, UpdateGr = 0x8000,
    TunerBoth = 3, DualTuner = 2;
  double constexpr DuoPhase = 1.0;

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
  Channel rx, rxB;
  Params params {&dev, &rx, nullptr};
  int tuners = TunerA;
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

  // ---- voce 813: Dual Tuner ----

  // Un campione vale per il suo istante (t), qualunque sia il blocco che lo porta. L'ampiezza cambia a caso da un campione all'altro:
  // due canali sfasati anche di uno solo si vedono
  void sample (long long t, double hz, double rate, bool second, short * i, short * q)
  {
    unsigned int const h = unsigned (t) * 2654435761u;
    double const level = (std::abs (hz) < rate / 2 ? 4000 + 2 * (h >> 20) : 0) * (second ? 0.5 : 1);
    double const turns = std::fmod (hz / rate * double (t % 100000000), 1.0) + (second ? DuoPhase / 6.283185307179586 : 0);
    *i = short (std::lround (level * std::cos (6.283185307179586 * turns)));
    *q = short (std::lround (level * std::sin (6.283185307179586 * turns)));
  }

  struct Duo
  {
    double rate;
    unsigned int decimation;
    long long base[2] {0, 0};                    // dove comincia il conteggio di ognuno
    std::vector<short> xi, xq;

    // i campioni [from, from + n) del canale
    void give (int channel, long long from, int n, bool reset = false)
    {
      if (n <= 0) return;
      xi.resize (size_t (n));
      xq.resize (size_t (n));
      double const hz = ToneRf - tunedHz;
      for (int k = 0; k < n; ++k) sample (from + k, hz, rate, channel == 1, &xi[size_t (k)], &xq[size_t (k)]);
      unsigned int const units = value ("rawUnits") > 0 ? decimation : 1;
      StreamInfo info {unsigned (from - base[channel]) * units, 0, 0, 0, unsigned (n)};
      (channel ? callbacks.streamB : callbacks.stream) (xi.data (), xq.data (), &info, unsigned (n), reset, context);
    }

    // un giro di n campioni da t. messy: ordine scambiato, blocchi spezzati, B in ritardo di un giro, un blocco perso ora in A ora in
    // B, e una volta il conteggio che riparte, prima in A e con un blocco vecchio di B ancora in viaggio
    void round (long long tick, long long t, int n)
    {
      if (!(value ("messy") > 0)) {give (0, t, n, !tick); give (1, t, n, !tick); return;}
      int const turn = int (tick % 40);
      if (tick == 220)
        {
          base[0] = t;
          give (0, t, n, true);
          give (1, t - n, n);
          base[1] = t;
          give (1, t, n, true);
          return;
        }
      if (tick == 219) {give (0, t, n); return;}               // il blocco di B arriva dopo, vedi sopra
      if (turn == 7) {give (0, t, n); return;}                 // B in ritardo di un giro
      if (turn == 8) {give (1, t - n, 2 * n); give (0, t, n); return;}
      if (turn == 17) {give (1, t, n); lose (n); return;}      // perso in A
      if (turn == 29) {give (0, t, n); lose (n); return;}      // perso in B
      if (turn & 1) {give (1, t, n / 3); give (0, t, n); give (1, t + n / 3, n - n / 3); return;}
      give (0, t, n / 5);
      give (1, t, n);
      give (0, t + n / 5, n - n / 5);
    }

    static void lose (int n)
    {
      std::lock_guard<std::mutex> l {mutex};
      values["lostSamples"] += n;
    }
  };

  // Il thread dell'API: 5 ms di campioni alla volta, in tempo reale (su un PC carico si recupera, fino a mezzo secondo). Un
  // evento chiesto prima di Uninit arriva comunque, col motore che si sta gia' chiudendo: e' il momento peggiore
  DWORD WINAPI run (void *)
  {
    threadId = GetCurrentThreadId ();
    bool const dual = tuners == TunerBoth;
    // in Dual Tuner i convertitori vanno a 6 MHz e l'API consegna 2 MS/s
    double const rate = (dual ? dev.fs.hz / 3 : dev.fs.hz) / (rx.control.decimation.on ? rx.control.decimation.factor : 1);
    Duo duo {rate, unsigned (rx.control.decimation.on ? rx.control.decimation.factor : 1), {0, 0}, {}, {}};
    long long tick = 0;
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
        if (flowing && dual)
          {
            duo.round (tick, tick * n + 5 * int (n), int (n));
            ++tick;
          }
        else if (flowing)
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
                    "failInit", "failUpdate", "slowCalls", "lostSamples"})
    values[name] = 0;
  values["hwVer"] = hwVer;
  values["plugged"] = 1;
  values["maxLna"] = 255;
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
  if (max > 1 && value ("second") > 0) *n = 2;    // voce 813: un altro RSP, di quel tipo
  for (unsigned int i = 0; i < *n; ++i, ++d)
    {
      std::memset (d, 0, sizeof *d);
      std::strcpy (d->serial, i ? "FINTO00002" : "FINTO00001");
      d->hwVer = (unsigned char) value (i ? "second" : "hwVer");
      d->tuner = d->hwVer == RspDuo ? 3 : TunerA;    // l'RSPduo offre tutti e due i sintonizzatori e tutti i modi
      d->duoMode = d->hwVer == RspDuo ? 7 : 0;
      if (d->hwVer == RspDuo && value ("duoTaken") > 0) {d->tuner = 2; d->duoMode = 8;}   // l'altra meta' ce l'ha un altro programma
      d->valid = 1;
    }
  return 0;
}
API int sdrplay_api_SelectDevice (Device * d)
{
  slow ();
  if (!call ("SelectDevice", locked && !selected) || !value ("plugged")) return Fail;
  bool const dual = d->hwVer == RspDuo && d->tuner == TunerBoth && d->duoMode == DualTuner && d->duoFs == 6.0e6;
  if (d->hwVer == RspDuo && !dual && (d->tuner != TunerA || d->duoMode != SingleTuner)) return Fail;
  d->handle = &handle;
  tuners = d->tuner;
  params.b = dual ? &rxB : nullptr;
  FAKE_Set ("serial", std::atof (d->serial + 5));
  selected = true;
  // non i valori di serie: un campo dimenticato dal motore si deve vedere
  std::memset (&dev, 0x5a, sizeof dev);
  std::memset (&rx, 0x5a, sizeof rx);
  std::memset (&rxB, 0x5a, sizeof rxB);
  // le antenne invece si leggono: quelle di serie
  rx.rsp2 = {0, 0, 5, 0};
  rx.duo.amPort = 0;
  dev.dx.antenna = 0;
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
  if (rx.tuner.gain.lna > value ("maxLna")) return Fail;
  if (tuners == TunerBoth)
    {
      // tutti e due uguali prima di partire, e poi i parametri di A vanno su B come nell'API vera
      call ("dualInit", c->streamB && dev.fs.hz == 6.0e6 && rxB.tuner.rf.hz == rx.tuner.rf.hz && rxB.tuner.gain.gRdB == rx.tuner.gain.gRdB
                        && rxB.tuner.ifKHz == rx.tuner.ifKHz && rxB.tuner.bw == rx.tuner.bw && rxB.control.decimation.factor == rx.control.decimation.factor);
      rxB = rx;
    }
  else call ("singleInit", !c->streamB);
  auto const& t = rx.tuner;
  auto const& k = rx.control;
  {
    std::lock_guard<std::mutex> l {mutex};
    for (auto const& v : std::map<std::string, double> {
        {"fsHz", dev.fs.hz}, {"rfHz", t.rf.hz}, {"tunedHz", t.rf.hz}, {"bwType", t.bw}, {"ifType", t.ifKHz},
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
API int sdrplay_api_Update (void * h, int tuner, int why, int whyDx)
{
  slow ();
  if (!call ("Update", thread && h == &handle && tuner == tuners) || !value ("plugged") || value ("failUpdate")) return Fail;
  if ((why & UpdateGr) && rx.tuner.gain.lna > value ("maxLna")) return Fail;
  if (why & UpdateRf) tunedHz = rx.tuner.rf.hz;
  for (auto const& v : std::map<char const *, double> {
      {"gRdB", rx.tuner.gain.gRdB}, {"LNAstate", rx.tuner.gain.lna}, {"agc", rx.control.agc.mode}, {"rsp2AmPort", rx.rsp2.amPort},
      {"rsp2Antenna", rx.rsp2.antenna}, {"duoAmPort", rx.duo.amPort}, {"dxAntenna", dev.dx.antenna}, {"why", why}, {"whyDx", whyDx}})
    FAKE_Set (v.first, v.second);
  if (tuner == TunerBoth && (rxB.tuner.rf.hz != rx.tuner.rf.hz || rxB.tuner.gain.gRdB != rx.tuner.gain.gRdB || rxB.tuner.gain.lna != rx.tuner.gain.lna
                             || rxB.control.agc.mode != rx.control.agc.mode))
    call ("differentTuners", false);
  FAKE_Set ("tunedHz", tunedHz);
  return 0;
}
