// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «voglio implementare quanti più sdr in map65 e qmap»): librerie FINTE dei ricevitori
// USB per test_nbm_sdr_native. Questo file si compila una volta per ognuna (FAKE_RTLSDR, FAKE_AIRSPY, FAKE_AIRSPYHF,
// FAKE_HACKRF, FAKE_SOAPY = 7 o 8) e da' le funzioni che cercano i motori di Audio/NbmSdr*.cpp, con una portante ferma a
// ToneRf e i comandi FAKE_*. Le funzioni di trasmissione ci sono apposta, e contano chi le chiama. Non si installa.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#if defined (_WIN32)
#define API extern "C" __declspec (dllexport)
#else
#define API extern "C" __attribute__ ((visibility ("default")))
#endif

namespace
{
  using Complex = std::complex<float>;
  double constexpr ToneRf = 144146000.0;

  std::mutex mutex;
  std::map<std::string, double> values;
  std::atomic<double> tunedHz {0}, rate {0};
  std::atomic<bool> running {false}, alive {false};
  std::thread thread;
  std::thread::id feeder;
  int handle = 0;
  bool isOpen = false;

  double value (char const * name)
  {
    std::lock_guard<std::mutex> l {mutex};
    auto const v = values.find (name);
    return v == values.end () ? 0 : v->second;
  }
  void note (char const * name, double v)
  {
    std::lock_guard<std::mutex> l {mutex};
    values[name] = v;
  }
  void add (char const * name)
  {
    std::lock_guard<std::mutex> l {mutex};
    values[name] += 1;
  }
  // right falso = chiamata fuori posto. Dal thread dei campioni il motore non ne deve fare nessuna
  bool call (char const * name, bool right)
  {
    add (name);
    if (!right) add ("misuse");
    if (running && std::this_thread::get_id () == feeder) add ("fromFeeder");
    return right;
  }
  bool plugged () {return value ("plugged") > 0;}

  // I campioni, in tempo reale a blocchi di 10 ms; deliver li da' al motore. Staccato: alive cade e non arriva piu' niente
  // (stalled: non arriva piu' niente e basta)
  template<typename F> void generate (F deliver)
  {
    feeder = std::this_thread::get_id ();
    std::vector<Complex> x;
    std::complex<double> z {1, 0};
    auto due = std::chrono::steady_clock::now ();
    while (running)
      {
        if (!plugged ()) break;
        if (!(value ("stalled") > 0))
          {
            double const hz = ToneRf - tunedHz, fs = rate;
            x.resize (size_t (fs / 100));
            auto const step = std::polar (1.0, 2 * 3.14159265358979323846 * hz / fs);
            float const level = std::abs (hz) < fs / 2 ? 0.5f : 0.f;
            for (auto& s : x)
              {
                z *= step;
                s = level * Complex (z);
              }
            z /= std::abs (z);
            deliver (x);
          }
        due += std::chrono::milliseconds (10);
        auto const now = std::chrono::steady_clock::now ();
        if (now - due > std::chrono::milliseconds (500)) due = now;
        std::this_thread::sleep_until (due);
      }
    alive = false;
  }
  template<typename F> void startThread (F deliver)
  {
    running = alive = true;
    thread = std::thread {[deliver] {generate (deliver);}};
  }
  [[maybe_unused]] void stopThread ()
  {
    running = false;
    if (thread.joinable ()) thread.join ();
  }

  int openIt (void ** dev, bool found)
  {
    if (!call ("open", !isOpen) || value ("busy") > 0) return -6;
    if (!found || !plugged ()) return -5;
    isOpen = true;
    *dev = &handle;
    return 0;
  }
  int closeIt (void * dev)
  {
    call ("close", isOpen && dev == &handle && !thread.joinable ());
    isOpen = false;
    return 0;
  }
  int tuneTo (void * dev, double hz)
  {
    if (!call ("tune", isOpen && dev == &handle) || value ("failTune") > 0) return -1;
    tunedHz = hz;
    note ("tunedHz", hz);
    return 0;
  }
  [[maybe_unused]] int setting (void * dev, char const * name, double v)
  {
    call (name, isOpen && dev == &handle);
    if (value ("failSettings") > 0) return -1;
    note ((std::string {name} + "=").c_str (), v);
    return 0;
  }
}

API void FAKE_Reset ()
{
  std::lock_guard<std::mutex> l {mutex};
  values.clear ();
  values["plugged"] = 1;
  values["devices"] = 2;
}
API void FAKE_Set (char const * name, double v) {note (name, v);}   // plugged, devices, stalled, busy, failTune, failSettings
API double FAKE_Get (char const * name) {return value (name);}      // «nome=» = ultimo valore dato a una regolazione

#if defined (FAKE_RTLSDR)
namespace
{
  std::atomic<int> direct {0};
  int const gains[] {0, 90, 207, 328, 496};
}
API uint32_t rtlsdr_get_device_count () {return plugged () ? uint32_t (value ("devices")) : 0;}
API int rtlsdr_get_device_usb_strings (uint32_t i, char * maker, char * product, char * serial)
{
  std::strcpy (maker, "Finta");
  std::strcpy (product, "RTL");
  std::strcpy (serial, i ? "00000077" : "00000001");
  return 0;
}
API int rtlsdr_open (void ** dev, uint32_t i) {note ("index", i); direct = 0; return openIt (dev, i < value ("devices"));}
API int rtlsdr_close (void * dev) {return closeIt (dev);}
API int rtlsdr_set_center_freq (void * dev, uint32_t hz)
{
  // il sintonizzatore non scende sotto i 24 MHz, l'ingresso diretto non sale sopra i 28,8
  if (direct ? hz > 28800000 : hz < 24000000) {add ("tune"); return -1;}
  return tuneTo (dev, hz);
}
API int rtlsdr_set_sample_rate (void * dev, uint32_t r)
{
  call ("rate", isOpen && dev == &handle);
  if (r < 225001 || (r > 300000 && r < 900001) || r > 3200000) return -22;
  rate = r;
  return 0;
}
API uint32_t rtlsdr_get_sample_rate (void *) {return uint32_t (rate);}
API int rtlsdr_get_tuner_type (void *) {return value ("tuner") > 0 ? int (value ("tuner")) : 5;}
API int rtlsdr_get_tuner_gains (void *, int * g)
{
  if (g) std::copy (std::begin (gains), std::end (gains), g);
  return 5;
}
API int rtlsdr_set_tuner_gain (void * dev, int g) {return setting (dev, "gain", g);}
API int rtlsdr_set_tuner_gain_mode (void * dev, int m) {return setting (dev, "manual", m);}
API int rtlsdr_set_agc_mode (void * dev, int m) {return setting (dev, "agc", m);}
API int rtlsdr_set_direct_sampling (void * dev, int m) {direct = m; return setting (dev, "direct", m);}
API int rtlsdr_set_bias_tee (void *, int) {add ("bias"); return 0;}
API int rtlsdr_reset_buffer (void * dev) {call ("reset", isOpen && dev == &handle); return 0;}
API int rtlsdr_read_async (void * dev, void (* cb) (unsigned char *, uint32_t, void *), void * ctx, uint32_t, uint32_t bytes)
{
  call ("read", isOpen && dev == &handle && bytes % 16384 == 0);
  std::vector<unsigned char> raw;
  startThread ([&raw, cb, ctx, bytes] (std::vector<Complex> const& x) {
      for (auto const& s : x)
        {
          raw.push_back ((unsigned char) (std::lround (127.5 + 128 * s.real ())));
          raw.push_back ((unsigned char) (std::lround (127.5 + 128 * s.imag ())));
        }
      size_t done = 0;
      for (; raw.size () - done >= bytes; done += bytes) cb (raw.data () + done, bytes, ctx);
      raw.erase (raw.begin (), raw.begin () + std::ptrdiff_t (done));
    });
  thread.join ();                      // come la vera: blocca finche' non la si ferma, o la chiavetta sparisce
  return plugged () ? 0 : -1;
}
API int rtlsdr_cancel_async (void *)
{
  if (!running) return -2;
  running = false;
  return 0;
}

#elif defined (FAKE_AIRSPY) || defined (FAKE_AIRSPYHF)
namespace
{
  struct Transfer
  {
    void * device;
    void * ctx;
    void * samples;
    int count;
    uint64_t dropped;
#if defined (FAKE_AIRSPY)
    int type;
#endif
  };
  uint64_t const serials[] {0x35AC63DC2D8C7A4FULL, 0x00AB12CD00000001ULL};
  int list (uint64_t * out, int max)
  {
    int const n = plugged () ? std::min (max, int (value ("devices"))) : 0;
    std::copy (serials, serials + n, out);
    return n;
  }
  int openSerial (void ** dev, uint64_t s)
  {
    auto const * const i = std::find (std::begin (serials), std::end (serials), s);
    note ("index", double (i - serials));
    return openIt (dev, i - serials < value ("devices"));
  }
  std::vector<uint32_t> rateList ()
  {
#if defined (FAKE_AIRSPY)
    if (value ("mini") > 0) return {6000000, 3000000};
    return {10000000, 2500000};
#else
    return {912000, 768000, 456000, 384000, 256000, 192000};
#endif
  }
  int getRates (uint32_t * out, uint32_t n)
  {
    auto const l = rateList ();
    if (!n) *out = uint32_t (l.size ());
    else if (n <= l.size ()) std::copy (l.begin (), l.begin () + n, out);
    else return -2;
    return 0;
  }
  int setRate (void * dev, uint32_t r)
  {
    auto const l = rateList ();
    if (!call ("rate", isOpen && dev == &handle && !running) || std::find (l.begin (), l.end (), r) == l.end ()) return -2;
    rate = r;
    return 0;
  }
  int start (void * dev, int (* cb) (Transfer *), void * ctx)
  {
    if (!call ("start", isOpen && dev == &handle && !thread.joinable ())) return -1;
    startThread ([cb, ctx] (std::vector<Complex> const& x) {
        Transfer t {};
        t.device = &handle;
        t.ctx = ctx;
        t.samples = const_cast<Complex *> (x.data ());
        t.count = int (x.size ());
        cb (&t);
      });
    return 0;
  }
  int stop (void * dev) {call ("stop", isOpen && dev == &handle && thread.joinable ()); stopThread (); return 0;}
}
#if defined (FAKE_AIRSPY)
API int airspy_list_devices (uint64_t * s, int n) {return list (s, n);}
API char const * airspy_error_name (int r) {return r == -5 ? "AIRSPY_ERROR_NOT_FOUND" : r == -6 ? "AIRSPY_ERROR_BUSY" : "AIRSPY_ERROR_OTHER";}
API int airspy_open (void ** dev) {return openIt (dev, value ("devices") > 0);}
API int airspy_open_sn (void ** dev, uint64_t s) {return openSerial (dev, s);}
API int airspy_close (void * dev) {return closeIt (dev);}
API int airspy_get_samplerates (void *, uint32_t * out, uint32_t n) {return getRates (out, n);}
API int airspy_set_samplerate (void * dev, uint32_t r) {return setRate (dev, r);}
API int airspy_start_rx (void * dev, int (* cb) (Transfer *), void * ctx) {return start (dev, cb, ctx);}
API int airspy_stop_rx (void * dev) {return stop (dev);}
API int airspy_is_streaming (void *) {return alive;}
API int airspy_set_sample_type (void * dev, int t) {return setting (dev, "type", t);}
API int airspy_set_freq (void * dev, uint32_t hz) {return tuneTo (dev, hz);}
API int airspy_set_linearity_gain (void * dev, uint8_t g) {return setting (dev, "gain", g);}
API int airspy_set_rf_bias (void *, uint8_t v) {if (v) add ("bias"); return 0;}
#else
API int airspyhf_list_devices (uint64_t * s, int n) {return list (s, n);}
API int airspyhf_open (void ** dev) {return openIt (dev, value ("devices") > 0);}
API int airspyhf_open_sn (void ** dev, uint64_t s) {return openSerial (dev, s);}
API int airspyhf_close (void * dev) {return closeIt (dev);}
API int airspyhf_get_samplerates (void *, uint32_t * out, uint32_t n) {return getRates (out, n);}
API int airspyhf_set_samplerate (void * dev, uint32_t r) {return setRate (dev, r);}
API int airspyhf_start (void * dev, int (* cb) (Transfer *), void * ctx) {return start (dev, cb, ctx);}
API int airspyhf_stop (void * dev) {return stop (dev);}
API int airspyhf_is_streaming (void *) {return alive;}
API int airspyhf_set_freq (void * dev, uint32_t hz) {return tuneTo (dev, hz);}
API int airspyhf_set_freq_double (void * dev, double hz) {return tuneTo (dev, hz);}
API int airspyhf_get_att_steps (void *, void * out, uint32_t n)
{
  float const steps[] {0, 6, 12, 18};
  if (n) std::memcpy (out, steps, std::min<uint32_t> (n, 4) * sizeof (float));
  else *static_cast<uint32_t *> (out) = 4;
  return 0;
}
API int airspyhf_set_att (void * dev, float v) {return setting (dev, "att", v);}
API int airspyhf_set_hf_att (void * dev, uint8_t) {return setting (dev, "oldAtt", 1);}
API int airspyhf_set_hf_agc (void * dev, uint8_t v) {return setting (dev, "agc", v);}
API int airspyhf_set_hf_lna (void * dev, uint8_t v) {return setting (dev, "lna", v);}
API int airspyhf_set_bias_tee (void *, int8_t v) {if (v) add ("bias"); return 0;}
#endif

#elif defined (FAKE_HACKRF)
namespace
{
  struct Transfer
  {
    void * device;
    uint8_t * buffer;
    int length, valid;
    void * rx, * tx;
  };
  struct List
  {
    char ** serials;
    int * boards;
    int * index;
    int count;
    void ** usb;
    int usbCount;
  };
  bool started = false;
  char first[] = "0000000000000000457863c82f1a2b3c", second[] = "0000000000000000457863c82f1a2b3d";
  char * serials[] {first, second};
}
API int hackrf_init () {call ("init", !started); started = true; return 0;}
API int hackrf_exit () {call ("exit", started && !isOpen); started = false; return 0;}
API char const * hackrf_error_name (int r) {return r == -5 ? "HACKRF_ERROR_NOT_FOUND" : r == -6 ? "HACKRF_ERROR_BUSY" : "HACKRF_ERROR_OTHER";}
API List * hackrf_device_list ()
{
  call ("list", started);
  return new List {serials, nullptr, nullptr, plugged () ? int (value ("devices")) : 0, nullptr, 0};
}
API void hackrf_device_list_free (List * l) {add ("freeList"); delete l;}
API int hackrf_device_list_open (List * l, int i, void ** dev) {note ("index", i); return openIt (dev, i < l->count);}
API int hackrf_close (void * dev) {return closeIt (dev);}
API int hackrf_start_rx (void * dev, int (* cb) (Transfer *), void * ctx)
{
  if (!call ("start", isOpen && dev == &handle && !thread.joinable ())) return -1;
  startThread ([cb, ctx] (std::vector<Complex> const& x) {
      static std::vector<uint8_t> raw;
      raw.clear ();
      for (auto const& s : x)
        {
          raw.push_back (uint8_t (int8_t (std::lround (128 * s.real ()))));
          raw.push_back (uint8_t (int8_t (std::lround (128 * s.imag ()))));
        }
      Transfer t {&handle, raw.data (), int (raw.size ()), int (raw.size ()), ctx, nullptr};
      cb (&t);
    });
  return 0;
}
API int hackrf_stop_rx (void * dev) {call ("stop", isOpen && dev == &handle && thread.joinable ()); stopThread (); return 0;}
API int hackrf_is_streaming (void *) {return alive ? 1 : -1003;}
API int hackrf_set_freq (void * dev, uint64_t hz) {return tuneTo (dev, double (hz));}
API int hackrf_set_sample_rate (void * dev, double r) {rate = r; return setting (dev, "rate", r);}
API uint32_t hackrf_compute_baseband_filter_bw (uint32_t hz) {return hz <= 1750000 ? 1750000 : 2500000;}
API int hackrf_set_baseband_filter_bandwidth (void * dev, uint32_t hz) {return setting (dev, "filter", hz);}
API int hackrf_set_amp_enable (void * dev, uint8_t v) {return setting (dev, "amp", v);}
API int hackrf_set_lna_gain (void * dev, uint32_t v) {return v > 40 ? -2 : setting (dev, "lna", v);}
API int hackrf_set_vga_gain (void * dev, uint32_t v) {return v > 62 ? -2 : setting (dev, "vga", v);}
API int hackrf_set_antenna_enable (void *, uint8_t v) {if (v) add ("bias"); return 0;}
API int hackrf_start_tx (void *, int (*) (Transfer *), void *) {add ("tx"); return 0;}
API int hackrf_stop_tx (void *) {add ("tx"); return 0;}
API int hackrf_set_txvga_gain (void *, uint32_t) {add ("tx"); return 0;}

#elif defined (FAKE_SOAPY)
namespace
{
  struct Range {double min, max, step;};
  struct Kwargs {size_t size; char ** keys; char ** vals;};
  int stream = 0;
  size_t streams = 0;
  char lastError[128] {};
  std::string antenna[2] {"NONE", "NONE"};
  std::vector<Complex> queue;          // campioni non ancora letti
  std::mutex queueMutex;

  char * copy (char const * s) {char * const p = static_cast<char *> (std::malloc (std::strlen (s) + 1)); std::strcpy (p, s); add ("allocated"); return p;}
  void drop (void * p) {if (p) add ("freed"); std::free (p);}
  // ogni chiamata dice la direzione: 0 e' la trasmissione
  bool rx (int direction, size_t channel)
  {
    if (direction != 1) add ("tx");
    return call ("calls", direction == 1 && isOpen && channel < value ("inputs"));
  }
  int error (char const * text) {std::strcpy (lastError, text); return -1;}
  void * makeIt (char const * driver, char const * serial)
  {
    note ("index", std::strcmp (serial, "B2") ? 0 : 1);
    void * dev = nullptr;
    if (std::strcmp (driver, "lime") || openIt (&dev, true)) {error ("no match"); return nullptr;}
    antenna[0] = antenna[1] = "NONE";
    return dev;
  }
}
#if FAKE_SOAPY == 7
API char const * SoapySDR_getABIVersion () {return value ("abi") > 0 ? "0.6" : "0.7";}
#else
API char const * SoapySDR_getABIVersion () {return value ("abi") > 1 ? "0.9" : value ("abi") > 0 ? "1.0" : "0.8";}
#endif
API void SoapySDRStrings_clear (char *** list, size_t n)
{
  for (size_t i = 0; i < n; ++i) drop ((*list)[i]);
  drop (*list);
  *list = nullptr;
}
API void SoapySDRKwargsList_clear (Kwargs * a, size_t n)
{
  for (size_t i = 0; i < n; ++i)
    {
      SoapySDRStrings_clear (&a[i].keys, a[i].size);
      SoapySDRStrings_clear (&a[i].vals, a[i].size);
    }
  drop (a);
}
API char const * SoapySDRDevice_lastError () {return lastError;}
API Kwargs * SoapySDRDevice_enumerateStrArgs (char const *, size_t * n)
{
  // una scheda audio (SoapyAudio) e due ricevitori
  char const * const found[][2] {{"audio", "A0"}, {"lime", "B1"}, {"lime", "B2"}};
  *n = plugged () ? 1 + size_t (value ("devices")) : 1;
  auto * const a = static_cast<Kwargs *> (std::malloc (*n * sizeof (Kwargs)));
  add ("allocated");
  for (size_t i = 0; i < *n; ++i)
    {
      a[i].size = 2;
      a[i].keys = static_cast<char **> (std::malloc (2 * sizeof (char *)));
      a[i].vals = static_cast<char **> (std::malloc (2 * sizeof (char *)));
      add ("allocated");
      add ("allocated");
      a[i].keys[0] = copy ("driver");
      a[i].keys[1] = copy ("serial");
      a[i].vals[0] = copy (found[i][0]);
      a[i].vals[1] = copy (found[i][1]);
    }
  return a;
}
API void * SoapySDRDevice_make (Kwargs const * a) {return makeIt (a->vals[0], a->vals[1]);}
API void * SoapySDRDevice_makeStrArgs (char const * s)
{
  std::string const args {s};
  return makeIt (args.find ("driver=lime") != std::string::npos ? "lime" : "?", args.find ("serial=B2") != std::string::npos ? "B2" : "B1");
}
API int SoapySDRDevice_unmake (void * dev) {call ("unmake", !streams); return closeIt (dev);}
API size_t SoapySDRDevice_getNumChannels (void *, int direction) {rx (direction, 0); return size_t (value ("inputs"));}
API char ** SoapySDRDevice_listAntennas (void *, int direction, size_t c, size_t * n)
{
  rx (direction, c);
  *n = 3;
  auto ** const a = static_cast<char **> (std::malloc (3 * sizeof (char *)));
  add ("allocated");
  a[0] = copy ("NONE");
  a[1] = copy ("LNAH");
  a[2] = copy ("LNAL");
  return a;
}
API int SoapySDRDevice_setAntenna (void *, int direction, size_t c, char const * name) {rx (direction, c); antenna[c] = name; note (c ? "ant1" : "ant0", name[3]); return 0;}
API char * SoapySDRDevice_getAntenna (void *, int direction, size_t c) {rx (direction, c); return copy (antenna[c].c_str ());}
API bool SoapySDRDevice_hasDCOffsetMode (void *, int direction, size_t c) {return rx (direction, c);}
API int SoapySDRDevice_setDCOffsetMode (void *, int direction, size_t c, bool on) {rx (direction, c); note ("dc", on); return 0;}
API bool SoapySDRDevice_hasGainMode (void *, int direction, size_t c) {return rx (direction, c);}
API int SoapySDRDevice_setGainMode (void *, int direction, size_t c, bool on) {rx (direction, c); note (c ? "agc1" : "agc0", on); return 0;}
API bool SoapySDRDevice_getGainMode (void *, int direction, size_t c) {rx (direction, c); return false;}
API int SoapySDRDevice_setGain (void *, int direction, size_t c, double g) {rx (direction, c); note (c ? "gain1" : "gain0", g); return 0;}
API double SoapySDRDevice_getGain (void *, int direction, size_t c) {rx (direction, c); return value ("startGain");}
API Range SoapySDRDevice_getGainRange (void *, int direction, size_t c) {rx (direction, c); return {-12, 61, 1};}
API int SoapySDRDevice_setFrequency (void * dev, int direction, size_t c, double hz, Kwargs const *)
{
  rx (direction, c);
  if (tuneTo (dev, hz + value ("offTune"))) return error ("out of range");
  note (c ? "hz1" : "hz0", hz);
  return 0;
}
API double SoapySDRDevice_getFrequency (void *, int direction, size_t c) {rx (direction, c); return tunedHz;}
API int SoapySDRDevice_setSampleRate (void *, int direction, size_t c, double r) {rx (direction, c); rate = r; add ("rates"); return 0;}
API double SoapySDRDevice_getSampleRate (void *, int direction, size_t c) {rx (direction, c); return rate;}
API Range * SoapySDRDevice_getSampleRateRange (void *, int direction, size_t c, size_t * n)
{
  rx (direction, c);
  auto * const r = static_cast<Range *> (std::malloc (2 * sizeof (Range)));
  add ("allocated");
  *n = 2;
  // continuo da 100 kS/s; oppure solo due valori, tutti e due alti
  if (value ("coarse") > 0) {r[0] = {4e6, 4e6, 0}; r[1] = {8e6, 8e6, 0};}
  else {r[0] = {100e3, 2e6, 0}; r[1] = {4e6, 4e6, 0};}
  return r;
}
API int SoapySDRDevice_setBandwidth (void *, int direction, size_t c, double) {rx (direction, c); return -1;}
namespace
{
  void * setup (int direction, char const * format, size_t const * channels, size_t n)
  {
    for (size_t i = 0; i < n; ++i) rx (direction, channels[i]);
    call ("setup", !streams && !std::strcmp (format, "CF32") && n && channels[0] == 0 && (n < 2 || channels[1] == 1));
    streams = n;
    return &stream;
  }
}
#if FAKE_SOAPY == 7
API int SoapySDRDevice_setupStream (void *, void ** out, int direction, char const * format, size_t const * channels, size_t n, Kwargs const *)
{
  *out = setup (direction, format, channels, n);
  return 0;
}
#else
API void * SoapySDRDevice_setupStream (void *, int direction, char const * format, size_t const * channels, size_t n, Kwargs const *)
{
  return setup (direction, format, channels, n);
}
#endif
API int SoapySDRDevice_closeStream (void *, void * s) {call ("closeStream", s == &stream && streams && !thread.joinable ()); streams = 0; return 0;}
API size_t SoapySDRDevice_getStreamMTU (void *, void *) {return 1360;}
API int SoapySDRDevice_activateStream (void *, void *, int, long long, size_t)
{
  call ("start", streams && !thread.joinable ());
  queue.clear ();
  startThread ([] (std::vector<Complex> const& x) {
      std::lock_guard<std::mutex> l {queueMutex};
      queue.insert (queue.end (), x.begin (), x.end ());
    });
  return 0;
}
API int SoapySDRDevice_deactivateStream (void *, void *, int, long long) {call ("stop", thread.joinable ()); stopThread (); return 0;}
// il canale 1 e' lo 0 girato di 90 gradi esatti e a meta': si', sono numeri che un float tiene precisi
API int SoapySDRDevice_readStream (void *, void *, void * const * to, size_t max, int *, long long *, long us)
{
  if (value ("overflow") > 0) {note ("overflow", value ("overflow") - 1); return -4;}
  if (!plugged ()) return -2;
  for (long waited = 0; waited < us; waited += 1000)
    {
      {
        std::lock_guard<std::mutex> l {queueMutex};
        size_t const n = std::min<size_t> ({max, queue.size (), 1360});
        if (n)
          {
            auto * const a = static_cast<Complex *> (to[0]);
            std::copy (queue.begin (), queue.begin () + std::ptrdiff_t (n), a);
            if (streams == 2)
              for (size_t i = 0; i < n; ++i) static_cast<Complex *> (to[1])[i] = {-0.5f * a[i].imag (), 0.5f * a[i].real ()};
            queue.erase (queue.begin (), queue.begin () + std::ptrdiff_t (n));
            return int (n);
          }
      }
      std::this_thread::sleep_for (std::chrono::milliseconds (1));
    }
  return -1;
}
API int SoapySDRDevice_writeStream (void *, void *, void const * const *, size_t, int *, long long, long) {add ("tx"); return -5;}
#endif
