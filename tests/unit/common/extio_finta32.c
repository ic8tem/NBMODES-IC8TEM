// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 565): DLL ExtIO finta per test_nbm_extio_bridge, niente radio. Simula una portante a frequenza
// fissa (FINTA_RF): nell'I/Q sta a FINTA_RF meno il centro, che la DLL arrotonda al kHz come una radio vera a passi.
// Un sorgente per tre DLL: a 32 bit coi nomi semplici, a 32 bit coi nomi decorati e le sole funzioni obbligatorie
// (FINTA_POVERA, che importa anche una funzione dalla prima: una DLL che ne ha un'altra accanto) e a 64 bit, per il motore
// dentro NBMODES. A 32 bit niente libreria C, come il ponte (CMake/NbmExtIoBridge.cmake).
//
// Variabili d'ambiente: NBM_FINTA_RATE, NBM_FINTA_TIPO (tipo dei campioni), NBM_FINTA_CNT (cnt della callback, 0 = coppie),
// NBM_FINTA_GUASTO (vedi enum), NBM_FINTA_NOME (1 = InitHW carica per nome per_nome.dll, che sta accanto), NBM_FINTA_ORDINE
// (un ordine eseguito dal thread dei dati dopo 0,3 s: le DLL vere chiamano da thread loro), NBM_FINTA_LENTA (ms che ci mettono
// InitHW e StopHW). Voce 833: NBM_FINTA_NOME=2 carica per nome FTD3XX.dll, NBM_FINTA_MUTA=1 si apre ma non manda campioni.
// Voce 813: NBM_FINTA_REGOLE (regolazioni: 1 = buone, 2 = senza fine e senza terminatore, 3 = errore a meta'),
// NBM_FINTA_GUADAGNI (1 = attenuatore, guadagno e AGC; 2 = in piu' ogni lettura annuncia un cambio), NBM_FINTA_DICE (1 = OpenHW
// manda come avviso quello che ha ricevuto prima di InitHW).
// Un centro sotto i 100 Hz e' un ordine per la DLL (vedi enum) e non sposta la sintonia.
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>

#define FINTA_RF 7074000

enum {GuastoInit = 1, GuastoOpen, GuastoStart, CrashInit, BloccoInit, BloccoStop, CrashStop, EsceInit};
enum
{
  OrdineRate = 1,            // campionamento doppio, blocco di un'altra lunghezza
  OrdineCentro,              // la DLL sposta da sola il centro di 25 kHz
  OrdineCrash,               // errore nel thread dei dati
  OrdineBlocco,              // SetHWLO non torna piu'
  OrdineStop,
  OrdineStart,
  OrdineFloat,               // campioni in virgola mobile da qui in poi
  OrdineScambio,             // I e Q scambiati da qui in poi, dichiarato con lo stato 116
  OrdineTimer,               // centro spostato di 5 kHz da un timer di Windows: serve il ciclo dei messaggi dell'ospite
  OrdineBlocchi,             // blocchi otto volte piu' lunghi di quelli detti in StartHW, come «Buffer Size» delle DLL SDRplay
  OrdineRegola,              // una regolazione cambia, dichiarata con lo stato 142
  OrdineAtt,                 // attenuatore al massimo, stato 125
  OrdineAgc,                 // AGC acceso, stato 140
  OrdineMessaggi             // stati da 148 a 152, e poi una raffica
};

#define API(type) __declspec (dllexport) type __stdcall
typedef int (__cdecl * Callback) (int, int, float, void *);

static Callback callback;
static HANDLE thread;
static HINSTANCE library;
static HWND window;
static int volatile rate = 96000, type = 3, running, lo = 7000000, dirty, swapped;
static int guasto, muta, cntOut, misaligned, order, slow;
static int shift;                                               // Hz in piu' al prossimo StartHW, senza dirlo
static int volatile longer = 1;                                 // blocchi piu' lunghi
static int block;                                               // coppie per blocco nella tabella di adesso
static unsigned char table[(10000 + 8 * 4096) * 8] __attribute__ ((aligned (16)));

#if defined (__i386__)
int _fltused;
__attribute__ ((used)) void * memcpy (void * to, void const * from, size_t n)
{
  void * d = to;
  __asm__ volatile ("rep movsb" : "+D" (d), "+S" (from), "+c" (n) : : "memory");
  return to;
}
__attribute__ ((used)) void * memset (void * to, int value, size_t n)
{
  void * d = to;
  __asm__ volatile ("rep stosb" : "+D" (d), "+c" (n) : "a" (value) : "memory");
  return to;
}
// le DLL fatte con gcc vogliono la pila allineata a 16 byte, come la da' HDSDR: si guarda all'entrata delle funzioni esportate
#define CHECK_STACK() do {if ((uintptr_t) __builtin_dwarf_cfa () & 15) misaligned = 1;} while (0)
#else
#define CHECK_STACK() do {} while (0)
#endif

static int regola = 7, att = 2, agc;
#ifndef FINTA_POVERA
static int regole, guadagni, mgc = 1;
#endif
static char told[600];                                          // SDRInfo e SetSetting ricevute

static void say (char const * s)
{
  unsigned i = 0;
  while (told[i]) ++i;
  while (*s && i < sizeof told - 1) told[i++] = *s++;
}

__attribute__ ((unused)) static void sayNumber (int v)
{
  char s[12];
  int i = sizeof s - 1;
  s[i] = 0;
  if (v < 0) say ("-");
  if (v < 0) v = -v;
  do s[--i] = (char) ('0' + v % 10); while (v /= 10);
  say (s + i);
}

static int number (char const * name, int other)
{
  char s[16];
  int v = 0, i;
  if (!GetEnvironmentVariableA (name, s, sizeof s)) return other;
  for (i = 0; s[i] >= '0' && s[i] <= '9'; ++i) v = 10 * v + s[i] - '0';
  return v;
}

static void crash (void)
{
  int * volatile nowhere = 0;
  *nowhere = 1;
}

static int realLo (void)
{
  if (misaligned) return 1;                                     // la prova se ne accorge dal centro
  return lo - lo % 1000;
}

static int blockPairs (void) {return (rate >= 1000000 ? 4096 : 512) * longer;}

// un periodo di 1 ms (tutto e' multiplo di 1 kHz) piu' un blocco: il thread dei dati passa solo puntatori e non costa CPU
static void fill (void)
{
  int const period = rate / 1000, offset = FINTA_RF - realLo ();
  double const amplitude = 2 * (offset < 0 ? -offset : offset) < rate ? 0.5 : 0;
  double const step = 6.283185307179586 * (offset / 1000) / period;
  int i, k, n;
  dirty = 0;
  block = blockPairs ();
  n = period + block;
  for (i = 0; i < n; ++i)
    {
      double v[2], angle = step * (i % period);
      __asm__ ("fsincos" : "=t" (v[0]), "=u" (v[1]) : "0" (angle));
      if (swapped)
        {
          double const w = v[0];
          v[0] = v[1];
          v[1] = w;
        }
      for (k = 0; k < 2; ++k)
        {
          double const x = amplitude * v[k];
          int const at = 2 * i + k, x24 = (int) (x * 8388608.0);
          switch (type)
            {
            case 3: ((int16_t *) table)[at] = (int16_t) (x * 32768.0); break;
            case 5: case 8:
              table[3 * at] = (unsigned char) x24;
              table[3 * at + 1] = (unsigned char) (x24 >> 8);
              table[3 * at + 2] = (unsigned char) (x24 >> 16);
              break;
            case 6: ((int32_t *) table)[at] = x24; break;
            case 7: ((float *) table)[at] = (float) x; break;
            case 9: table[at] = (unsigned char) (int) (127.5 + x * 128.0 + 0.5); break;
            case 10: ((signed char *) table)[at] = (signed char) (int) (x * 128.0); break;
            case 66:                                            // 32 bit pieni dichiarati come tipo 6
            case 11: ((int32_t *) table)[at] = (int32_t) (x * 2147483648.0); break;
            }
        }
    }
}

static int pairBytes (void)
{
  return type == 3 ? 4 : type == 5 || type == 8 ? 6 : type == 9 || type == 10 ? 2 : 8;
}

static void obey (int hz)
{
  switch (hz)
    {
    case OrdineRate: rate *= 2; shift = 1000; callback (-1, 100, 0, 0); break;
    case OrdineCentro: lo += 25000; callback (-1, 101, 0, 0); break;
    case OrdineCrash: running = 2; break;
    case OrdineBlocco: Sleep (INFINITE); break;
    case OrdineStop: callback (-1, 108, 0, 0); break;
    case OrdineStart: callback (-1, 107, 0, 0); break;
    case OrdineFloat: type = 7; callback (-1, 130, 0, 0); break;
    case OrdineScambio: swapped = 1; callback (-1, 116, 0, 0); break;
    case OrdineTimer: SetTimer (window, 1, 20, 0); break;
    case OrdineBlocchi: longer = 8; callback (-1, 100, 0, 0); break;
    case OrdineRegola: ++regola; callback (-1, 142, 0, 0); break;
    case OrdineAtt: att = 0; callback (-1, 125, 0, 0); break;
    case OrdineAgc: agc = 1; callback (-1, 140, 0, 0); break;
    case OrdineMessaggi:
      {
        char text[3] = "a";                                     // vale solo dentro la callback
        int i;
        for (i = 148; i <= 152; ++i)
          {
            text[0] = (char) ('a' + i - 148);
            callback (-1, i, 0, text);
          }
        callback (-1, 150, 0, 0);
        for (i = 0; i < 1000; ++i) callback (-1, 151, 0, text);
        text[0] = 'z';
        for (i = 0; i < 1000; ++i) callback (-1, 150, 0, text);
      }
      break;
    }
  dirty = 1;
}

static DWORD WINAPI data (void * unused)
{
  LARGE_INTEGER f, t0, t;
  double sent = 0;
  int phase = 0;
  (void) unused;
  QueryPerformanceFrequency (&f);
  QueryPerformanceCounter (&t0);
  fill ();
  while (running)
    {
      int n;
      QueryPerformanceCounter (&t);
      if (dirty) fill ();
      n = block;
      while (running && sent + n <= (double) (t.QuadPart - t0.QuadPart) / (double) f.QuadPart * rate)
        {
          if (!muta) callback (cntOut ? cntOut : n, 0, 0, table + phase * pairBytes ());
          phase = (phase + n) % (rate / 1000);
          sent += n;
        }
      if (running == 2) crash ();
      if (order && sent > 0.3 * rate)
        {
          int const o = order;
          order = 0;
          obey (o);
        }
      Sleep (2);
    }
  return 0;
}

static LRESULT CALLBACK windowProc (HWND w, UINT m, WPARAM a, LPARAM b)
{
  if (m == WM_TIMER)
    {
      KillTimer (w, a);
      lo += 5000;
      dirty = 1;
      callback (-1, 101, 0, 0);
      return 0;
    }
  return DefWindowProcW (w, m, a, b);
}

static int start (int hz)
{
  if (guasto == GuastoStart) return 0;
  if (hz >= 100) lo = hz + shift;
  shift = 0;
  dirty = running = 1;
  thread = CreateThread (0, 0, data, 0, 0, 0);
  return blockPairs ();
}

static int tune (int hz)
{
  if (hz >= 100)
    {
      if (hz > 30000000) return 30000000;                       // fuori dai limiti: resta dov'era
      lo = hz;
      dirty = 1;
      return 0;
    }
  obey (hz);
  return 0;
}

// ---- API ExtIO ----

#ifdef FINTA_POVERA
__declspec (dllimport) int vicina (void);
#else
__declspec (dllexport) int vicina (void) {return 32;}
#endif

API (unsigned char) InitHW (char * name, char * model, int * hwType)
{
  static char const n[] = "Finta", m[] = "a 32 bit", m64[] = "a 64 bit";
  WNDCLASSW wc;
  unsigned i;
  CHECK_STACK ();
  guasto = number ("NBM_FINTA_GUASTO", 0);
  if (guasto == GuastoInit) return 0;
  if (guasto == CrashInit) crash ();
  if (guasto == EsceInit) ExitProcess (5);
  if (guasto == BloccoInit) Sleep (INFINITE);
  slow = number ("NBM_FINTA_LENTA", 0);
  Sleep (slow);
  rate = number ("NBM_FINTA_RATE", 96000);
  type = number ("NBM_FINTA_TIPO", 3);
  cntOut = number ("NBM_FINTA_CNT", 0);
  order = number ("NBM_FINTA_ORDINE", 0);
  if (number ("NBM_FINTA_NOME", 0) == 1 && !LoadLibraryW (L"per_nome.dll")) return 0;
  if (number ("NBM_FINTA_NOME", 0) == 2 && !LoadLibraryW (L"FTD3XX.dll")) return 0;   // voce 833: la DLL di Icom
  muta = number ("NBM_FINTA_MUTA", 0);
#ifdef FINTA_POVERA
  if (vicina () != 32) return 0;
#endif
  for (i = 0; i < sizeof n; ++i) name[i] = n[i];
  for (i = 0; i < sizeof m; ++i) model[i] = sizeof (void *) == 8 ? m64[i] : m[i];
  *hwType = type == 66 ? 6 : type;
  for (i = 0; i < sizeof wc; ++i) ((char *) &wc)[i] = 0;
  wc.lpfnWndProc = windowProc;
  wc.hInstance = library;
  wc.lpszClassName = L"ExtIoFinta";
  RegisterClassW (&wc);
  window = CreateWindowExW (0, L"ExtIoFinta", 0, 0, 0, 0, 0, 0, HWND_MESSAGE, 0, wc.hInstance, 0);
  return 1;
}

API (unsigned char) OpenHW (void)
{
  CHECK_STACK ();
  if (number ("NBM_FINTA_DICE", 0)) callback (-1, 150, 0, told);
  return guasto != GuastoOpen;
}
API (int) StartHW (long hz) {CHECK_STACK (); return start ((int) hz);}

API (void) StopHW (void)
{
  if (guasto == BloccoStop) Sleep (INFINITE);
  if (guasto == CrashStop) crash ();
  Sleep (slow);
  running = 0;
  WaitForSingleObject (thread, INFINITE);                       // come fanno le DLL vere: aspetta la callback in corso
  CloseHandle (thread);
}

API (void) CloseHW (void)
{
  DestroyWindow (window);
  UnregisterClassW (L"ExtIoFinta", library);                    // Windows non lo fa da se' quando la DLL se ne va
}
API (void) SetCallback (Callback f) {callback = f;}
API (int) SetHWLO (long hz) {CHECK_STACK (); return tune ((int) hz);}

#ifndef FINTA_POVERA
API (int) StartHW64 (int64_t hz) {CHECK_STACK (); return start ((int) hz);}
API (int64_t) SetHWLO64 (int64_t hz) {CHECK_STACK (); return tune ((int) hz);}
API (int64_t) GetHWLO64 (void) {return realLo ();}
API (long) GetHWSR (void) {return rate;}
static void move (int hz)                                       // la finestra non c'e': si vede dal centro
{
  if (!running)
    {
      shift = hz;
      return;
    }
  lo += hz;
  dirty = 1;
  callback (-1, 101, 0, 0);
}

// voce 813
API (void) ExtIoSDRInfo (int info, int value, void * data)
{
  CHECK_STACK ();
  (void) data;
  say (value ? "?" : "i");
  sayNumber (info);
  say (" ");
}
static char const identifier[] = "Finta 813";
API (void) ExtIoSetSetting (int i, char const * value)
{
  CHECK_STACK ();
  sayNumber (i);
  say ("=");
  if (i < 2) say (value);
  else if ((unsigned char) value[0] == 0xff && !value[1]) say ("ff");
  say (" ");
  if (i == 1) for (regola = 0; *value >= '0' && *value <= '9'; ++value) regola = 10 * regola + *value - '0';
}
API (int) ExtIoGetSetting (int i, char * description, char * value)
{
  int k;
  CHECK_STACK ();
  if (!i) regole = number ("NBM_FINTA_REGOLE", 0);
  if (!regole || (regole != 2 && i > (regole == 4 ? 4 : 3))) return 1;
  if (regole == 3 && i == 2) crash ();
  description[0] = 'd';
  description[1] = 0;
  if (regole == 2)
    {
      for (k = 0; k < 1500; ++k) value[k] = description[k] = 'x';   // e nessuno zero in fondo
      return 0;
    }
  switch (i)
    {
    case 0: for (k = 0; k < (int) sizeof identifier; ++k) value[k] = identifier[k]; break;
    case 1:
      value[0] = (char) ('0' + regola / 10);
      value[1] = (char) ('0' + regola % 10);
      value[2] = 0;
      break;
    case 2: value[0] = (char) 0xff; value[1] = 0; break;
    case 3: value[0] = 0; break;
    case 4:                                                      // l'alimentazione dell'antenna, accesa
      for (k = 0; "Bias-T enable"[k]; ++k) description[k] = "Bias-T enable"[k];
      description[k] = 0;
      value[0] = '1';
      value[1] = 0;
      break;
    }
  return 0;
}

static float const atts[] = {-20, -10, 0, 10}, mgcs[] = {0, 14.5f, 29.7f};
API (int) GetAttenuators (int i, float * db)
{
  CHECK_STACK ();
  if (!i) guadagni = number ("NBM_FINTA_GUADAGNI", 0);
  if (guadagni == 2) callback (-1, 125, 0, 0);
  if (!guadagni || i > 3) return 1;
  *db = atts[i];
  return 0;
}
API (int) GetActualAttIdx (void) {return att;}
API (int) SetAttenuator (int i)
{
  if (i < 0 || i > 2) return 1;                                 // il preamplificatore lo rifiuta
  att = i;
  return 0;
}
API (int) ExtIoGetMGCs (int i, float * db)
{
  if (!guadagni || i > 2) return 1;
  *db = mgcs[i];
  return 0;
}
API (int) ExtIoGetActualMgcIdx (void) {return mgc;}
API (int) ExtIoSetMGC (int i) {mgc = i; return 0;}
API (int) ExtIoGetAGCs (int i, char * text)
{
  static char const names[2][8] = {"Manuale", "Lento"};
  int k;
  if (!guadagni || i > 1) return 1;
  for (k = 0; k < 8; ++k) text[k] = names[i][k];
  return 0;
}
API (int) ExtIoGetActualAGCidx (void) {return agc;}
API (int) ExtIoSetAGC (int i) {agc = i; return 0;}
API (int) ExtIoShowMGC (int i) {return !i;}
API (void) ShowGUI (void) {move (3000);}
API (void) HideGUI (void) {move (-3000);}

static int const rates[] = {48000, 250000, 192000, 2000000};     // non in ordine
API (int) ExtIoGetSrates (int i, double * hz)
{
  if (i < 0 || i > 3) return 1;
  *hz = rates[i];
  return 0;
}
API (int) ExtIoGetActualSrateIdx (void) {return -1;}
API (int) ExtIoSetSrate (int i)
{
  if (i < 0 || i > 3) return 1;
  rate = rates[i];
  return 0;
}
#endif

BOOL WINAPI DllMain (HINSTANCE self, DWORD why, void * reserved)
{
  (void) why;
  (void) reserved;
  library = self;
  return TRUE;
}
