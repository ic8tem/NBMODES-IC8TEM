// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): l'ospite di una DLL ExtIO.
// La carica, la avvia, fa girare il ciclo dei messaggi di Windows (le DLL hanno finestre loro) ed esegue i comandi.
// Un codice solo per i due casi: dentro il ponte a 32 o a 64 bit (nbm-extio32.c, C senza libreria) e dentro NBMODES quando il
// ponte della sua architettura manca (NbmSdrExtIo.cpp). Percio' e' C che si compila anche come C++, usa solo kernel32 e user32, non
// divide interi a 64 bit e non mette vettori grandi sulla pila. A 32 bit va compilato con le opzioni della pila di
// CMake/NbmExtIoBridge.cmake: le DLL fatte con gcc la vogliono allineata a 16 byte, come la da' HDSDR.
//
// Le chiamate alla DLL partono tutte dal thread di nbmExtIoHostRun; la callback arriva da un thread qualsiasi. L'ordine delle
// chiamate, le varianti preferite (dbl, 64, long), il numero di coppie per blocco (quello di StartHW, vedi nbmExtIoData) e
// StopHW piu' StartHW a un campionamento nuovo sono quelli di HDSDR 2.81a, con cui le DLL sono provate.
#ifndef NBM_EXTIO_HOST_H
#define NBM_EXTIO_HOST_H

#include <windows.h>
#include "../NbmExtIoBridge.h"

// Le funzioni della DLL sono __stdcall, la callback no (voce 461). Quelle che danno bool valgono solo nel byte basso.
typedef unsigned char (__stdcall * NbmExtIoInitHW) (char * name, char * model, int * type);
typedef unsigned char (__stdcall * NbmExtIoBool) (void);
typedef void (__stdcall * NbmExtIoVoid) (void);
typedef int (__stdcall * NbmExtIoInt) (void);
typedef long (__stdcall * NbmExtIoLong) (void);
typedef int64_t (__stdcall * NbmExtIoInt64) (void);
typedef double (__stdcall * NbmExtIoDouble) (void);
typedef int (__stdcall * NbmExtIoStartHW) (long);
typedef int (__stdcall * NbmExtIoStartHW64) (int64_t);
typedef int (__stdcall * NbmExtIoStartHWdbl) (double);
typedef int (__stdcall * NbmExtIoSetHWLO) (long);
typedef int64_t (__stdcall * NbmExtIoSetHWLO64) (int64_t);
typedef double (__stdcall * NbmExtIoSetHWLOdbl) (double);
typedef int (__cdecl * NbmExtIoCallback) (int cnt, int status, float offs, void * data);
typedef void (__stdcall * NbmExtIoSetCallback) (NbmExtIoCallback);
typedef void (__stdcall * NbmExtIoVersionInfo) (char const * program, int major, int minor);
typedef int (__stdcall * NbmExtIoGetSrates) (int index, double * rate);
typedef int (__stdcall * NbmExtIoSetSrate) (int index);
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «Sì, preparale»): funzioni facoltative delle DLL per HDSDR, dichiarate qui da noi.
// Gli elenchi si leggono con index 0, 1, 2... finche' non danno un valore diverso da 0
typedef int (__stdcall * NbmExtIoGetGains) (int index, float * db);
typedef int (__stdcall * NbmExtIoGetAgcs) (int index, char * text);
typedef int (__stdcall * NbmExtIoSetIndex) (int index);
typedef int (__stdcall * NbmExtIoGetSetting) (int index, char * description, char * value);
typedef void (__stdcall * NbmExtIoSetSetting) (int index, char const * value);
typedef void (__stdcall * NbmExtIoSdrInfo) (int info, int value, void * data);

typedef struct NbmExtIoHost
{
  // li riempie chi usa l'ospite, prima di nbmExtIoHostRun; il resto a zero
  WCHAR * dll;                         // percorso assoluto con le barre inverse
  uint32_t flags;                      // NbmExtIoOpen…
  double center, wantRate;             // Hz
  char const * settings;               // regolazioni da rimettere, ognuna col suo zero; 0 = nessuna
  uint32_t settingsSize;               // byte in tutto
  // i messaggi del protocollo: dal thread dell'ospite, i dati anche da quelli della DLL; 0 = dati scartati (coda piena)
  int (* deliver) (struct NbmExtIoHost * host, NbmExtIoHeader const * head, void const * data);
  void * user;
  CRITICAL_SECTION lock;               // gia' inizializzato: todo, wantCenter, wantSeq, wantIndex

  // interni
  uint32_t todo, wantSeq;
  double wantCenter;
  int wantIndex[NbmExtIoControlKinds];
  HWND volatile window;                // solo messaggi: i comandi passano anche dentro le finestre modali della DLL
  HMODULE lib;
  NbmExtIoInitHW initHW;
  NbmExtIoBool openHW;
  NbmExtIoStartHW startHW;
  NbmExtIoStartHW64 startHW64;
  NbmExtIoStartHWdbl startHWdbl;
  NbmExtIoVoid stopHW, closeHW, showGUI, hideGUI;
  NbmExtIoSetHWLO setHWLO;
  NbmExtIoSetHWLO64 setHWLO64;
  NbmExtIoSetHWLOdbl setHWLOdbl;
  NbmExtIoLong getHWLO, getHWSR;
  NbmExtIoInt64 getHWLO64;
  NbmExtIoDouble getHWLOdbl, getHWSRdbl;
  NbmExtIoSetCallback setCallback;
  NbmExtIoVersionInfo versionInfo;
  NbmExtIoGetSrates getSrates;
  NbmExtIoInt getSrateIdx;
  NbmExtIoSetSrate setSrate;
  NbmExtIoGetGains getGains[2];        // NbmExtIoAtt, NbmExtIoMgc
  NbmExtIoGetAgcs getAgcs;
  NbmExtIoInt getIndex[NbmExtIoControlKinds];
  NbmExtIoSetIndex setIndex[NbmExtIoControlKinds], showMgc;
  NbmExtIoGetSetting getSetting;
  NbmExtIoSetSetting setSetting;
  NbmExtIoSdrInfo sdrInfo;
  double rate;                         // quello detto a NBMODES (0 = la DLL non lo dice)
  uint32_t seq;                        // ultimo comando Center eseguito
  int working, opened, running, closed;
  int chosen[NbmExtIoControlKinds];    // indice chiesto e accettato, piu' 1: per le DLL che non dicono quello vero
  int saving;                          // il timer delle regolazioni va
  DWORD thread;                        // quello dell'ospite
  int volatile asking;                 // si stanno rileggendo regolazioni o elenchi (vedi nbmExtIoStatus)
  // li tocca la callback
  int volatile live;                   // saluto partito: i blocchi passano
  int volatile hold;                   // campionamento in cambio: i blocchi si saltano finche' non si sa quello nuovo
  int volatile pairs, format, swapped, reversed;
  int volatile exact;                  // cnt della callback sono davvero le coppie
  uint32_t volatile skipped;           // coppie saltate dall'ultimo blocco passato
  char name[1024], model[1024];        // le DLL scrivono qui; di norma 16 caratteri, ma nessuno le controlla
  char text[4096], value[4096];        // e qui: al piu' 1024, col posto per chi esagera
  NbmExtIoControls controls;
} NbmExtIoHost;

enum                                   // NbmExtIoHost::todo
{
  NbmExtIoTodoCenter = 1,
  NbmExtIoTodoShow = 2,
  NbmExtIoTodoHide = 4,
  NbmExtIoTodoClose = 8,
  NbmExtIoTodoRate = 16,
  NbmExtIoTodoLo = 32,
  NbmExtIoTodoStop = 64,
  NbmExtIoTodoStart = 128,
  NbmExtIoTodoControls = 256,          // rileggere attenuatore, guadagno e AGC
  NbmExtIoTodoLater = 512,             // regolazioni cambiate: si conservano fra poco
  NbmExtIoTodoSettings = 1024,         // adesso
  NbmExtIoTodoIndex = 2048             // e i due seguenti: NbmExtIoCmdControl, uno per regolazione
};

enum {NbmExtIoSaveMs = 2000};           // una manopola girata nella finestra della DLL annuncia ogni scatto: si salva una volta

// l'API ExtIO ha una callback sola, senza un dato di chi la installa: un ospite per processo
static NbmExtIoHost * volatile nbmExtIoActive;
static LONG volatile nbmExtIoInside;   // callback in corso

// da qualsiasi thread, senza aspettare la DLL
static void nbmExtIoAsk (NbmExtIoHost * h, uint32_t clear, uint32_t set)
{
  HWND window;
  EnterCriticalSection (&h->lock);
  h->todo = (h->todo & ~clear) | set;
  LeaveCriticalSection (&h->lock);
  window = h->window;
  if (window) PostMessageW (window, WM_APP, 0, 0);
}

static void nbmExtIoHostPost (NbmExtIoHost * h, int type, uint32_t value, double hz)
{
  switch (type)
    {
    case NbmExtIoCmdCenter:            // vale l'ultimo: girando la manopola non si accodano sintonie superate
      EnterCriticalSection (&h->lock);
      h->wantCenter = hz;
      h->wantSeq = value;
      LeaveCriticalSection (&h->lock);
      nbmExtIoAsk (h, 0, NbmExtIoTodoCenter);
      break;
    case NbmExtIoCmdShow:
      nbmExtIoAsk (h, NbmExtIoTodoShow | NbmExtIoTodoHide, value ? NbmExtIoTodoShow : NbmExtIoTodoHide);
      break;
    case NbmExtIoCmdControl:           // anche qui vale l'ultimo; hz e' l'indice
      if (value >= NbmExtIoControlKinds) break;
      EnterCriticalSection (&h->lock);
      h->wantIndex[value] = (int) hz;
      LeaveCriticalSection (&h->lock);
      nbmExtIoAsk (h, 0, (uint32_t) NbmExtIoTodoIndex << value);
      break;
    case NbmExtIoCmdClose:
      nbmExtIoAsk (h, 0, NbmExtIoTodoClose);
      break;
    }
}

static int nbmExtIoSay (NbmExtIoHost * h, int type, uint32_t value, uint32_t detail, void const * data, uint32_t size)
{
  NbmExtIoHeader m;
  m.magic = NBM_EXTIO_MAGIC;
  m.type = (uint8_t) type;
  m.format = 0;
  m.size = size;
  m.value = value;
  m.detail = detail;
  return h->deliver (h, &m, data);
}

// ---- callback ----

static void nbmExtIoData (NbmExtIoHost * h, int cnt, void const * data)
{
  int const format = h->format;
  NbmExtIoHeader m;
  int n;
  if (!h->live) return;
  // Le coppie sono quelle promesse da StartHW, come in HDSDR: certe DLL vecchie in cnt mettono altro (i byte, 0). Se pero' le due
  // cose sono state uguali anche una volta sola, cnt e' giusto e vale lui: le DLL SDRplay allungano i blocchi mentre vanno
  // («Buffer Size» nella loro finestra) senza ripartire, e il di piu' andava perso
  if (cnt == h->pairs) h->exact = 1;
  n = cnt > 0 && (h->exact || cnt < h->pairs) ? cnt : h->pairs;
  if (h->hold)
    {
      h->skipped += (uint32_t) n;
      return;
    }
  m.magic = NBM_EXTIO_MAGIC;
  m.type = NbmExtIoMsgData;
  m.format = (uint8_t) (format | (h->swapped != h->reversed ? NbmExtIoSwapIq : 0));
  m.size = (uint32_t) n * nbmExtIoPairBytes (format);
  m.value = h->skipped;
  m.detail = 0;
  if (h->deliver (h, &m, data)) h->skipped = 0;
  else h->skipped += (uint32_t) n;
}

// IC8TEM-Claude (29/12, voce 813, IC8TEM: «Sì, preparale»): testo della DLL. Dopo il ritorno non vale piu': deliver lo copia. Non
// puo' aspettare, perche' il thread e' della DLL: se la coda e' piena si perde
static void nbmExtIoText (NbmExtIoHost * h, int status, char const * text)
{
  uint32_t n = 0;
  if (!text) return;
  while (n < NBM_EXTIO_MAX_TEXT && text[n]) ++n;
  if (n) nbmExtIoSay (h, NbmExtIoMsgText, (uint32_t) status, 0, text, n);
}

// 0 = stato gestito, 1 = no (come HDSDR)
static int nbmExtIoStatus (NbmExtIoHost * h, int status, void const * data)
{
  // una DLL che annuncia un cambio dentro la funzione con cui lo leggiamo ci farebbe rileggere per sempre
  if (h->asking && (status == 125 || status == 136 || (status >= 140 && status <= 142) || status == 145)
      && GetCurrentThreadId () == h->thread) return 0;
  switch (status)
    {
    case 100: h->hold = 1; nbmExtIoAsk (h, 0, NbmExtIoTodoRate); return 0;      // campionamento cambiato
    case 101: nbmExtIoAsk (h, 0, NbmExtIoTodoLo); return 0;                     // centro cambiato
    case 107: nbmExtIoAsk (h, NbmExtIoTodoStop, NbmExtIoTodoStart); return 0;   // Start e Stop nella finestra della DLL
    case 108: nbmExtIoAsk (h, NbmExtIoTodoStart, NbmExtIoTodoStop); return 0;
    case 116: h->swapped = 1; return 0;                                         // I e Q scambiati, in due modi che si sommano
    case 117: h->swapped = 0; return 0;
    case 134: h->reversed = 0; return 0;
    case 135: h->reversed = 1; return 0;
    case 126: h->format = NbmExtIoPcmU8; return 0;                              // tipo dei campioni cambiato
    case 127: h->format = NbmExtIoPcm16; return 0;
    case 128: h->format = NbmExtIoPcm24; return 0;
    case 129: h->format = NbmExtIoPcm24in32; return 0;
    case 130: h->format = NbmExtIoFloat32; return 0;
    case 146: h->format = NbmExtIoPcmS8; return 0;
    case 147: h->format = NbmExtIoPcm32; return 0;
    case 125: case 136: case 140: case 141: case 145:                           // attenuatore, RF e IF, AGC, elenco AGC, guadagno
      nbmExtIoAsk (h, 0, NbmExtIoTodoControls); return 0;
    case 142: nbmExtIoAsk (h, 0, NbmExtIoTodoLater); return 0;                  // regolazioni cambiate
    case 148: case 149: case 150: case 151: case 152:                           // errore con finestra, errore, avviso, registro, prova
      nbmExtIoText (h, status, (char const *) data); return 0;
    default: return 1;
    }
}

static int __cdecl nbmExtIoCallback (int cnt, int status, float offs, void * data)
{
  NbmExtIoHost * h;
  int done = 0;
  (void) offs;
  InterlockedIncrement (&nbmExtIoInside);
  h = nbmExtIoActive;
  if (h)
    {
      if (cnt < 0) done = nbmExtIoStatus (h, status, data);
      else if (data) nbmExtIoData (h, cnt, data);
    }
  InterlockedDecrement (&nbmExtIoInside);
  return done;
}

// ---- thread dell'ospite ----

// nome semplice (quello che cerca HDSDR) o, a 32 bit, con la decorazione di __stdcall: _Nome@N, Nome@N
static FARPROC nbmExtIoSymbol (HMODULE lib, char const * name, int argBytes)
{
  FARPROC f = GetProcAddress (lib, name);
#if defined (__i386__) || defined (_M_IX86)
  if (!f)
    {
      char s[40];
      int i = 0;
      s[i++] = '_';
      while (*name && i < 32) s[i++] = *name++;
      s[i++] = '@';
      if (argBytes > 9) s[i++] = (char) ('0' + argBytes / 10);
      s[i++] = (char) ('0' + argBytes % 10);
      s[i] = 0;
      f = GetProcAddress (lib, s);
      if (!f) f = GetProcAddress (lib, s + 1);
    }
#else
  (void) argBytes;
#endif
  return f;
}

#define NBM_EXTIO_SYMBOL(type, name, argBytes) ((type) (void (*) (void)) nbmExtIoSymbol (h->lib, name, argBytes))

static double nbmExtIoReadRate (NbmExtIoHost * h)
{
  return h->getHWSRdbl ? h->getHWSRdbl () : h->getHWSR ? (double) h->getHWSR () : 0;
}

// centro vero dell'SDR; 0 = la DLL non lo dice
static double nbmExtIoReadCenter (NbmExtIoHost * h)
{
  double hz = 0;
  if (h->getHWLOdbl) hz = h->getHWLOdbl ();
  else if (h->getHWLO64) hz = (double) h->getHWLO64 ();
  else if (h->getHWLO)
    {
      hz = (double) h->getHWLO ();
      if (hz < 0 && h->center > 2147483647.0) hz += 4294967296.0;   // oltre 2,1 GHz un long a 32 bit diventa negativo
    }
  return hz > 0 ? hz : 0;
}

static int nbmExtIoStart (NbmExtIoHost * h)
{
  double const hz = h->center;
  int const n = h->startHWdbl ? h->startHWdbl (hz)
    : h->startHW64 ? h->startHW64 ((int64_t) hz) : h->startHW ((long) (int64_t) hz);
  h->running = n > 0;
  if (n > 0) h->pairs = n;
  return n;
}

static void nbmExtIoStop (NbmExtIoHost * h)
{
  if (!h->running) return;
  h->stopHW ();
  h->running = 0;
}

static void nbmExtIoTune (NbmExtIoHost * h, double hz, uint32_t seq)
{
  int refused = 1;                     // diverso da 0: fuori dai limiti della DLL, che resta dov'era
  uint32_t read;                       // voce 821: 1 = lo dice la DLL, 0 = e' solo quello chiesto
  double real;
  if (h->setHWLOdbl) refused = h->setHWLOdbl (hz) != 0;
  else if (h->setHWLO64) refused = h->setHWLO64 ((int64_t) hz) != 0;
  else if (h->setHWLO) refused = h->setHWLO ((long) (int64_t) hz) != 0;
  real = nbmExtIoReadCenter (h);
  read = real > 0;
  if (read) h->center = real;
  else if (!refused) h->center = hz;
  h->seq = seq;
  real = h->center;
  nbmExtIoSay (h, NbmExtIoMsgCenter, seq, read, &real, sizeof real);
}

static void nbmExtIoNewRate (NbmExtIoHost * h)
{
  double rate = nbmExtIoReadRate (h);
  if (rate > 0 && rate != h->rate)
    {
      if (h->running)                  // come HDSDR: la DLL si ferma e riparte, e il blocco puo' cambiare di lunghezza
        {
          nbmExtIoStop (h);
          if (nbmExtIoStart (h) <= 0) nbmExtIoSay (h, NbmExtIoMsgRun, 0, 0, 0, 0);
          else if (nbmExtIoReadRate (h) > 0) rate = nbmExtIoReadRate (h);
        }
      h->rate = rate;
      h->skipped = 0;
      nbmExtIoSay (h, NbmExtIoMsgRate, 0, 0, &rate, sizeof rate);
    }
  h->hold = 0;
}

// ---- regolazioni, voce 813 ----

static void nbmExtIoReadControls (NbmExtIoHost * h)
{
  NbmExtIoControls * const c = &h->controls;
  int k, i, j;
  if (!h->getGains[0] && !h->getGains[1] && !h->getAgcs) return;
  h->asking = 1;
  for (k = 0; k < NbmExtIoControlKinds; ++k)
    {
      c->count[k] = 0;
      c->current[k] = -1;
    }
  for (k = 0; k < 2; ++k)
    {
      float * const list = k == NbmExtIoAtt ? c->att : c->mgc;
      if (!h->getGains[k] || !h->setIndex[k]) continue;
      for (i = 0; i < NbmExtIoMaxGains; ++i)
        {
          float db = 0;
          if (h->getGains[k] (i, &db) != 0) break;
          list[i] = db;
        }
      c->count[k] = i;
    }
  if (h->getAgcs && h->setIndex[NbmExtIoAgc])
    {
      for (i = 0; i < NbmExtIoMaxAgcs; ++i)
        {
          h->text[0] = 0;
          if (h->getAgcs (i, h->text) != 0) break;
          for (j = 0; j < NbmExtIoAgcText - 1 && h->text[j]; ++j) c->agc[i][j] = h->text[j];
          for (; j < NbmExtIoAgcText; ++j) c->agc[i][j] = 0;
        }
      c->count[NbmExtIoAgc] = i;
    }
  for (k = 0; k < NbmExtIoControlKinds; ++k)
    {
      int const at = !c->count[k] ? -1 : h->getIndex[k] ? h->getIndex[k] () : h->chosen[k] - 1;
      if (at >= 0 && at < c->count[k]) c->current[k] = at;
    }
  // con certi AGC il guadagno manuale non fa niente, e lo dice la DLL
  if (c->current[NbmExtIoAgc] >= 0 && h->showMgc && !h->showMgc (c->current[NbmExtIoAgc])) c->count[NbmExtIoMgc] = 0;
  h->asking = 0;
  nbmExtIoSay (h, NbmExtIoMsgControls, 0, 0, c, sizeof *c);
}

static void nbmExtIoSetControl (NbmExtIoHost * h, int kind, int index)
{
  if (h->setIndex[kind] && index >= 0 && h->setIndex[kind] (index) == 0) h->chosen[kind] = index + 1;
}

// IC8TEM-Claude (29/12, voce 813, revisione): l'alimentazione dell'antenna (bias-tee) non la rimette mai NBMODES. Accesa per un preamplificatore e
// rimessa settimane dopo su un'altra antenna farebbe danni. Al suo posto si conserva un segnaposto, e quell'indice si salta
static int nbmExtIoPowersAntenna (char const * text)
{
  static char const * const words[] = {"bias", "phantom", "antenna power", "ant power", "antpower", "dc on ant"};
  unsigned w;
  int i, j;
  for (i = 0; i < NBM_EXTIO_MAX_TEXT && text[i]; ++i)
    for (w = 0; w < sizeof words / sizeof *words; ++w)
      {
        for (j = 0; words[w][j]; ++j)
          {
            char const c = text[i + j];
            if ((c >= 'A' && c <= 'Z' ? c + 32 : c) != words[w][j]) break;
          }
        if (!words[w][j]) return 1;
      }
  return 0;
}

// Le regolazioni passano una per volta, e l'ultimo messaggio dice che ci sono tutte: se la DLL si pianta a meta' non vale niente
static void nbmExtIoReadSettings (NbmExtIoHost * h)
{
  int i, n;
  if (!(h->flags & NbmExtIoOpenSettings) || !h->getSetting) return;
  h->asking = 1;
  for (i = 0; i < NBM_EXTIO_MAX_SETTINGS; ++i)
    {
      h->text[0] = h->value[0] = 0;
      if (h->getSetting (i, h->text, h->value) != 0) break;
      if (nbmExtIoPowersAntenna (h->text))
        {
          h->value[0] = NBM_EXTIO_SKIPPED;
          h->value[1] = 0;
        }
      for (n = 0; n < NBM_EXTIO_MAX_SETTING && h->value[n]; ++n) ;
      nbmExtIoSay (h, NbmExtIoMsgSetting, (uint32_t) i, 0, h->value, (uint32_t) n);
    }
  h->asking = 0;
  nbmExtIoSay (h, NbmExtIoMsgSettings, (uint32_t) i, 0, 0, 0);
}

// Prima di InitHW. L'indice -1 dice alla DLL di lasciar stare il suo file .ini: si chiama solo se c'e' qualcosa da rimettere,
// cosi' la prima volta la DLL parte da quello che l'operatore aveva gia' con HDSDR, e da li' lo conserviamo noi
static void nbmExtIoGiveSettings (NbmExtIoHost * h)
{
  char const * p = h->settings;
  char const * const end = p + h->settingsSize;
  int i;
  if (!p || !h->settingsSize || end[-1] || !h->setSetting) return;
  h->setSetting (-1, *p == NBM_EXTIO_SKIPPED ? "" : p);               // il primo valore, per convenzione, e' l'identificativo che la DLL riconosce
  for (i = 0; p < end && i < NBM_EXTIO_MAX_SETTINGS; ++i)
    {
      if (*p != NBM_EXTIO_SKIPPED) h->setSetting (i, p);
      while (*p) ++p;
      ++p;
    }
}

// che cosa sa fare chi la usa: le DLL accendono di conseguenza formati, guadagni e messaggi
static void nbmExtIoTellInfo (NbmExtIoHost * h)
{
  static unsigned char const can[] = {2, 5, 6, 7, 8, 9, 10, 11};   // ATT, AGC, MGC, 8 bit senza e con segno, 32 bit, testi, formati
  unsigned i;
  if (!h->sdrInfo) return;
  if (h->flags & NbmExtIoOpenSettings) h->sdrInfo (1, 0, 0);
  for (i = 0; i < sizeof can; ++i) h->sdrInfo (can[i], 0, 0);
}

// Esegue i comandi in attesa. Se la DLL gira un ciclo di messaggi suo dentro una nostra chiamata (una finestra di errore in
// SetHWLO) non si rientra: li riprende il ciclo che e' gia' in corso.
static void nbmExtIoHostWork (NbmExtIoHost * h)
{
  if (h->working) return;
  h->working = 1;
  while (!h->closed)
    {
      uint32_t todo, seq;
      double hz;
      int index[NbmExtIoControlKinds], k;
      EnterCriticalSection (&h->lock);
      todo = h->todo;
      hz = h->wantCenter;
      seq = h->wantSeq;
      for (k = 0; k < NbmExtIoControlKinds; ++k) index[k] = h->wantIndex[k];
      h->todo = 0;
      LeaveCriticalSection (&h->lock);
      if (!todo) break;
      if (todo & NbmExtIoTodoClose)
        {
          h->live = 0;
          nbmExtIoStop (h);
          nbmExtIoReadSettings (h);
          h->closeHW ();
          h->opened = 0;
          h->closed = 1;
          PostQuitMessage (0);         // chiude anche una finestra modale della DLL rimasta aperta
          break;
        }
      if ((todo & NbmExtIoTodoStop) && h->running)
        {
          nbmExtIoStop (h);
          nbmExtIoSay (h, NbmExtIoMsgRun, 0, 0, 0, 0);
        }
      if ((todo & NbmExtIoTodoStart) && !h->running && nbmExtIoStart (h) > 0)
        {
          nbmExtIoSay (h, NbmExtIoMsgRun, 1, 0, 0, 0);
          todo |= NbmExtIoTodoRate;
        }
      if (todo & NbmExtIoTodoRate)
        {
          nbmExtIoNewRate (h);
          todo |= NbmExtIoTodoLo;      // ripartendo la DLL puo' aver scelto un altro centro, e non tutte lo dicono
        }
      if (todo & NbmExtIoTodoCenter) nbmExtIoTune (h, hz, seq);
      else if (todo & NbmExtIoTodoLo)
        {
          double const real = nbmExtIoReadCenter (h);
          if (real > 0 && real != h->center)
            {
              h->center = real;
              nbmExtIoSay (h, NbmExtIoMsgCenter, h->seq, 1, &real, sizeof real);
            }
        }
      if ((todo & NbmExtIoTodoShow) && h->showGUI) h->showGUI ();
      if ((todo & NbmExtIoTodoHide) && h->hideGUI) h->hideGUI ();
      // prima l'AGC: decide lui se il guadagno manuale vale
      for (k = NbmExtIoControlKinds - 1; k >= 0; --k)
        if (todo & (uint32_t) NbmExtIoTodoIndex << k)
          {
            nbmExtIoSetControl (h, k, index[k]);
            todo |= NbmExtIoTodoControls;
          }
      if (todo & NbmExtIoTodoControls) nbmExtIoReadControls (h);
      if ((todo & NbmExtIoTodoLater) && !h->saving && (h->flags & NbmExtIoOpenSettings))
        h->saving = SetTimer (h->window, 1, NbmExtIoSaveMs, 0) != 0;
      if (todo & NbmExtIoTodoSettings) nbmExtIoReadSettings (h);
    }
  h->working = 0;
}

static LRESULT CALLBACK nbmExtIoWindowProc (HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
  NbmExtIoHost * h = nbmExtIoActive;
  if (message == WM_TIMER && h)
    {
      KillTimer (window, wParam);
      h->saving = 0;
      nbmExtIoAsk (h, 0, NbmExtIoTodoSettings);
      return 0;
    }
  if (message != WM_APP) return DefWindowProcW (window, message, wParam, lParam);
  if (h) nbmExtIoHostWork (h);
  return 0;
}

// il campionamento piu' basso della DLL che basti
static void nbmExtIoPickRate (NbmExtIoHost * h)
{
  double best = 0;
  int i, at = -1;
  if (!h->getSrates || !h->setSrate || !(h->wantRate > 0)) return;
  for (i = 0; i < 256; ++i)
    {
      double rate = 0;
      if (h->getSrates (i, &rate) != 0) break;
      if (rate >= h->wantRate - 0.5 && (at < 0 || rate < best))
        {
          best = rate;
          at = i;
        }
    }
  if (at >= 0 && !(h->getSrateIdx && h->getSrateIdx () == at)) h->setSrate (at);
}

// IC8TEM-Claude (29/12, voce 833, foto di IK0XBX): il pacchetto Icom mette ExtIO_IC7610.dll nella cartella di HDSDR e la sua
// FTD3XX.dll nella sottocartella ExtIO_IC7610, dove Windows non cerca. La si carica prima, da li': chi poi la chiede per nome trova
// quella. Se ce n'e' una accanto alla DLL vale quella
static HMODULE nbmExtIoLoadFtdi (WCHAR const * dll)
{
  static WCHAR const name[] = L"\\FTD3XX.dll";
  WCHAR path[520];
  int n = 0, slash = -1, dot = -1, i, k;
  for (; dll[n]; ++n)
    {
      if (n >= 500) return 0;
      path[n] = dll[n];
      if (dll[n] == L'\\') {slash = n; dot = -1;}
      else if (dll[n] == L'.') dot = n;
    }
  if (slash < 0 || dot < 0) return 0;
  for (k = 0; k < 2; ++k)
    {
      int const at = k ? dot : slash;
      for (i = 0; i < n; ++i) path[i] = dll[i];
      for (i = 0; i < (int) (sizeof name / sizeof name[0]); ++i) path[at + i] = name[i];
      if (GetFileAttributesW (path) != INVALID_FILE_ATTRIBUTES)
        return k ? LoadLibraryExW (path, 0, LOAD_WITH_ALTERED_SEARCH_PATH) : 0;
    }
  return 0;
}

// 0 = la DLL e' partita; altrimenti NbmExtIoErr…. Se intanto arriva Close si va avanti: lo esegue il ciclo dei comandi
static uint32_t nbmExtIoOpen (NbmExtIoHost * h, uint32_t * detail)
{
  int type = 0, n;
  nbmExtIoSay (h, NbmExtIoMsgStep, NbmExtIoStepLoad, 0, 0, 0);
  h->lib = LoadLibraryExW (h->dll, 0, LOAD_WITH_ALTERED_SEARCH_PATH);   // le DLL da cui dipende stanno accanto a lei
  if (!h->lib)
    {
      *detail = GetLastError ();
      return NbmExtIoErrLoad;
    }
  h->initHW = NBM_EXTIO_SYMBOL (NbmExtIoInitHW, "InitHW", 12);
  h->openHW = NBM_EXTIO_SYMBOL (NbmExtIoBool, "OpenHW", 0);
  h->startHW = NBM_EXTIO_SYMBOL (NbmExtIoStartHW, "StartHW", 4);
  h->startHW64 = NBM_EXTIO_SYMBOL (NbmExtIoStartHW64, "StartHW64", 8);
  h->startHWdbl = NBM_EXTIO_SYMBOL (NbmExtIoStartHWdbl, "StartHWdbl", 8);
  h->stopHW = NBM_EXTIO_SYMBOL (NbmExtIoVoid, "StopHW", 0);
  h->closeHW = NBM_EXTIO_SYMBOL (NbmExtIoVoid, "CloseHW", 0);
  h->setCallback = NBM_EXTIO_SYMBOL (NbmExtIoSetCallback, "SetCallback", 4);
  h->setHWLO = NBM_EXTIO_SYMBOL (NbmExtIoSetHWLO, "SetHWLO", 4);
  h->setHWLO64 = NBM_EXTIO_SYMBOL (NbmExtIoSetHWLO64, "SetHWLO64", 8);
  h->setHWLOdbl = NBM_EXTIO_SYMBOL (NbmExtIoSetHWLOdbl, "SetHWLOdbl", 8);
  h->getHWLO = NBM_EXTIO_SYMBOL (NbmExtIoLong, "GetHWLO", 0);
  h->getHWLO64 = NBM_EXTIO_SYMBOL (NbmExtIoInt64, "GetHWLO64", 0);
  h->getHWLOdbl = NBM_EXTIO_SYMBOL (NbmExtIoDouble, "GetHWLOdbl", 0);
  h->getHWSR = NBM_EXTIO_SYMBOL (NbmExtIoLong, "GetHWSR", 0);
  h->getHWSRdbl = NBM_EXTIO_SYMBOL (NbmExtIoDouble, "GetHWSRdbl", 0);
  h->showGUI = NBM_EXTIO_SYMBOL (NbmExtIoVoid, "ShowGUI", 0);
  h->hideGUI = NBM_EXTIO_SYMBOL (NbmExtIoVoid, "HideGUI", 0);
  h->versionInfo = NBM_EXTIO_SYMBOL (NbmExtIoVersionInfo, "VersionInfo", 12);
  h->getSrates = NBM_EXTIO_SYMBOL (NbmExtIoGetSrates, "ExtIoGetSrates", 8);
  h->getSrateIdx = NBM_EXTIO_SYMBOL (NbmExtIoInt, "ExtIoGetActualSrateIdx", 0);
  h->setSrate = NBM_EXTIO_SYMBOL (NbmExtIoSetSrate, "ExtIoSetSrate", 4);
  h->getGains[NbmExtIoAtt] = NBM_EXTIO_SYMBOL (NbmExtIoGetGains, "GetAttenuators", 8);
  h->getIndex[NbmExtIoAtt] = NBM_EXTIO_SYMBOL (NbmExtIoInt, "GetActualAttIdx", 0);
  h->setIndex[NbmExtIoAtt] = NBM_EXTIO_SYMBOL (NbmExtIoSetIndex, "SetAttenuator", 4);
  h->getGains[NbmExtIoMgc] = NBM_EXTIO_SYMBOL (NbmExtIoGetGains, "ExtIoGetMGCs", 8);
  h->getIndex[NbmExtIoMgc] = NBM_EXTIO_SYMBOL (NbmExtIoInt, "ExtIoGetActualMgcIdx", 0);
  h->setIndex[NbmExtIoMgc] = NBM_EXTIO_SYMBOL (NbmExtIoSetIndex, "ExtIoSetMGC", 4);
  h->getAgcs = NBM_EXTIO_SYMBOL (NbmExtIoGetAgcs, "ExtIoGetAGCs", 8);
  h->getIndex[NbmExtIoAgc] = NBM_EXTIO_SYMBOL (NbmExtIoInt, "ExtIoGetActualAGCidx", 0);
  h->setIndex[NbmExtIoAgc] = NBM_EXTIO_SYMBOL (NbmExtIoSetIndex, "ExtIoSetAGC", 4);
  h->showMgc = NBM_EXTIO_SYMBOL (NbmExtIoSetIndex, "ExtIoShowMGC", 4);
  h->getSetting = NBM_EXTIO_SYMBOL (NbmExtIoGetSetting, "ExtIoGetSetting", 12);
  h->setSetting = NBM_EXTIO_SYMBOL (NbmExtIoSetSetting, "ExtIoSetSetting", 8);
  h->sdrInfo = NBM_EXTIO_SYMBOL (NbmExtIoSdrInfo, "ExtIoSDRInfo", 12);
  if (!h->initHW || !h->openHW || !(h->startHW || h->startHW64 || h->startHWdbl) || !h->stopHW || !h->closeHW
      || !h->setCallback)
    return NbmExtIoErrApi;

  nbmExtIoSay (h, NbmExtIoMsgStep, NbmExtIoStepInit, 0, 0, 0);
  nbmExtIoTellInfo (h);
  nbmExtIoGiveSettings (h);
  if (!h->initHW (h->name, h->model, &type)) return NbmExtIoErrInit;
  h->format = type == NbmExtIoHpsdr ? NbmExtIoPcm24 : type;
  if (!nbmExtIoPairBytes (h->format))
    {
      *detail = (uint32_t) type;
      return NbmExtIoErrFormat;
    }
  h->setCallback (nbmExtIoCallback);
  if (h->versionInfo) h->versionInfo ("NBMODES", 1, 0);

  nbmExtIoSay (h, NbmExtIoMsgStep, NbmExtIoStepOpen, 0, 0, 0);
  if (!h->openHW ()) return NbmExtIoErrOpen;
  h->opened = 1;
  if (h->flags & NbmExtIoOpenSetRate) nbmExtIoPickRate (h);
  if ((h->flags & NbmExtIoOpenShow) && h->showGUI) h->showGUI ();

  nbmExtIoSay (h, NbmExtIoMsgStep, NbmExtIoStepStart, 0, 0, 0);
  n = nbmExtIoStart (h);
  if (n <= 0)
    {
      *detail = (uint32_t) n;
      return NbmExtIoErrStart;
    }
  h->rate = nbmExtIoReadRate (h);
  {
    double const real = nbmExtIoReadCenter (h);
    NbmExtIoHello hello;
    unsigned i;
    if (real > 0) h->center = real;
    hello.rate = h->rate;
    hello.center = h->center;
    hello.type = (uint32_t) type;
    hello.pairs = (uint32_t) n;
    for (i = 0; i < sizeof hello.name; ++i)
      {
        hello.name[i] = i + 1 < sizeof hello.name ? h->name[i] : 0;
        hello.model[i] = i + 1 < sizeof hello.model ? h->model[i] : 0;
      }
    nbmExtIoSay (h, NbmExtIoMsgHello, real > 0, 0, &hello, sizeof hello);
  }
  h->live = 1;
  nbmExtIoReadControls (h);
  return 0;
}

// Gira nel suo thread, che dopo e' libero: torna quando la DLL e' chiusa (NbmExtIoCmdClose) o non si e' aperta, e allora
// l'errore e' gia' partito. In NBMODES un ospite solo per volta: lo controlla chi lo usa.
static void nbmExtIoHostRun (NbmExtIoHost * h)
{
  static WCHAR const className[] = L"NbmExtIoHost";
  HINSTANCE const self = GetModuleHandleW (0);
  HMODULE const ole = LoadLibraryW (L"ole32.dll");
  HMODULE ftdi = 0;
  uint32_t code, detail = 0;
  WCHAR * slash = 0, * p;
  WNDCLASSW wc;
  unsigned i;

  // le DLL trovano COM gia' acceso nel thread principale di HDSDR: qui lo stesso
  if (ole)
    {
      typedef HRESULT (__stdcall * OleInit) (void *);
      OleInit const init = (OleInit) (void (*) (void)) GetProcAddress (ole, "OleInitialize");
      if (init) init (0);
    }
  for (i = 0; i < sizeof wc; ++i) ((char *) &wc)[i] = 0;
  wc.lpfnWndProc = nbmExtIoWindowProc;
  wc.hInstance = self;
  wc.lpszClassName = className;
  RegisterClassW (&wc);                // la seconda volta c'e' gia': va bene lo stesso
  h->working = 1;                      // niente comandi durante l'apertura
  h->thread = GetCurrentThreadId ();
  nbmExtIoActive = h;
  h->window = CreateWindowExW (0, className, 0, 0, 0, 0, 0, 0, HWND_MESSAGE, 0, self, 0);

  // molte DLL ne caricano altre per nome in InitHW e OpenHW: la loro cartella entra nella ricerca finche' non sono partite
  for (p = h->dll; *p; ++p) if (*p == L'\\') slash = p;
  if (slash)
    {
      *slash = 0;
      SetDllDirectoryW (h->dll);
      *slash = L'\\';
      ftdi = nbmExtIoLoadFtdi (h->dll);
    }
  code = nbmExtIoOpen (h, &detail);
  SetDllDirectoryW (0);

  if (code)
    {
      if (h->opened)
        {
          nbmExtIoReadSettings (h);
          h->closeHW ();
        }
      nbmExtIoSay (h, NbmExtIoMsgError, code, detail, 0, 0);
    }
  else
    {
      MSG m;
      h->working = 0;
      nbmExtIoHostWork (h);
      while (!h->closed)
        {
          if (GetMessageW (&m, 0, 0, 0) <= 0) continue;   // WM_QUIT mandato dalla DLL: chiude solo NBMODES
          TranslateMessage (&m);
          DispatchMessageW (&m);
          nbmExtIoHostWork (h);        // comandi arrivati mentre la DLL girava un ciclo suo
        }
    }

  nbmExtIoActive = 0;
  for (i = 0; nbmExtIoInside > 0 && i < 100; ++i) Sleep (1);
  {
    HWND const window = h->window;
    h->window = 0;
    if (window) DestroyWindow (window);
  }
  // con una callback ancora in corso la DLL resta: serve al suo ritorno
  if (h->lib && !nbmExtIoInside) FreeLibrary (h->lib);
  if (ftdi && !nbmExtIoInside) FreeLibrary (ftdi);
  if (ole)
    {
      typedef void (__stdcall * OleExit) (void);
      OleExit const finish = (OleExit) (void (*) (void)) GetProcAddress (ole, "OleUninitialize");
      if (finish) finish ();
      FreeLibrary (ole);
    }
}

#endif
