// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): nbm-extio32.exe, il ponte
// per le DLL ExtIO a 32 bit. Lo avvia NBMODES a 64 bit (NbmSdrExtIoBridge.cpp) con tre handle ereditati sulla riga di
// comando: pipe dei comandi (da leggere), pipe dei dati (da scrivere), evento «ci sono dati». Il protocollo e' in
// NbmExtIoBridge.h, la DLL la tiene l'ospite di nbm-extio-host.h.
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «Sì, preparale»): da questo sorgente viene anche nbm-extio64.exe, per le DLL a 64 bit:
// ExtIO_sddc (RX888) e altre possono chiudere il programma che le usa, e quello non deve essere NBMODES.
//
// Thread: il principale fa l'ospite; uno legge i comandi, e quando NBMODES chiude o non c'e' piu' (pipe interrotta) fa
// chiudere la DLL e poi, se non basta, il processo; uno scrive i dati. La callback della DLL copia i campioni in una coda ad
// anello e torna subito: se NBMODES resta indietro i blocchi si perdono qui, contati, e la DLL non si ferma mai.
//
// Il compilatore di MSYS2 ucrt64 fa codice a 32 bit ma non ha la libreria C a 32 bit: qui ci sono solo kernel32 e user32
// (CMake/NbmExtIoBridge.cmake). Niente funzioni della libreria, niente divisioni a 64 bit, niente vettori grandi sulla pila.
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#define WIN32_LEAN_AND_MEAN
#include "nbm-extio-host.h"

enum
{
  QueueBytes = 8 << 20,                // 1 s a 2 MS/s con campioni a 16 bit
  EventBytes = 64 << 10,               // sempre liberi per i messaggi che non sono dati
  ChunkBytes = 128 << 10,              // al piu' per scrittura: la pipe ne tiene 8
  GroupMs = 8,                         // i blocchi della DLL durano anche 0,2 ms: si scrivono a gruppi
  CodeUsage = 2,                       // codici d'uscita
  CodeStuck = 3
};

static struct
{
  CRITICAL_SECTION lock;
  HANDLE ready;                        // primo messaggio in una coda vuota
  uint32_t head, tail, used;
  int idle;                            // chi scrive aspetta ready
  int volatile broken;                 // NBMODES non legge piu'
} queue;
static unsigned char queueData[QueueBytes] __attribute__ ((aligned (16)));

static NbmExtIoHost host;
static HANDLE commandPipe, dataPipe, dataReady, hostDone;
static DWORD closeMs = 3000;
static struct
{
  NbmExtIoOpen open;
  WCHAR dll[32768];
} request;
static char settings[NBM_EXTIO_MAX_SAVED] __attribute__ ((aligned (16)));   // vuoto non occupa RAM

// gcc le chiama da se' per copie e azzeramenti; in assembler, cosi' non le trasforma in chiamate a se stesse
__attribute__ ((used)) void * memcpy (void * to, void const * from, size_t n)
{
  void * d = to;
  size_t words = n >> 2, rest = n & 3;
  __asm__ volatile ("rep movsl" : "+D" (d), "+S" (from), "+c" (words) : : "memory");
  __asm__ volatile ("rep movsb" : "+D" (d), "+S" (from), "+c" (rest) : : "memory");
  return to;
}

__attribute__ ((used)) void * memset (void * to, int value, size_t n)
{
  void * d = to;
  __asm__ volatile ("rep stosb" : "+D" (d), "+c" (n) : "a" (value) : "memory");
  return to;
}

// ---- coda verso NBMODES ----

static void put (void const * from, uint32_t n)
{
  uint32_t const first = n < QueueBytes - queue.head ? n : QueueBytes - queue.head;
  memcpy (queueData + queue.head, from, first);
  memcpy (queueData, (unsigned char const *) from + first, n - first);
  queue.head += n;
  if (queue.head >= QueueBytes) queue.head -= QueueBytes;
  queue.used += n;
}

static int enqueue (NbmExtIoHost * h, NbmExtIoHeader const * head, void const * data)
{
  static unsigned char const zeros[16];
  uint32_t const padded = NBM_EXTIO_PAD (head->size);
  uint32_t const need = (uint32_t) sizeof *head + padded;
  int const isData = head->type == NbmExtIoMsgData || head->type == NbmExtIoMsgText;   // vengono dai thread della DLL
  int done = 0;
  (void) h;
  while (!done && !queue.broken)
    {
      EnterCriticalSection (&queue.lock);
      if (need + (isData ? EventBytes : 0) <= QueueBytes - queue.used)
        {
          put (head, sizeof *head);
          if (head->size) put (data, head->size);
          put (zeros, padded - head->size);
          if (queue.idle)
            {
              queue.idle = 0;
              SetEvent (queue.ready);
            }
          done = 1;
        }
      LeaveCriticalSection (&queue.lock);
      if (isData) break;
      if (!done) Sleep (10);           // solo il thread dell'ospite, con NBMODES fermo da un pezzo
    }
  return done;
}

static DWORD WINAPI writeData (void * unused)
{
  (void) unused;
  for (;;)
    {
      WaitForSingleObject (queue.ready, INFINITE);
      Sleep (GroupMs);
      for (;;)
        {
          DWORD n, written = 0;
          EnterCriticalSection (&queue.lock);
          if (!queue.used)
            {
              queue.head = queue.tail = 0;   // si riparte dall'inizio: di norma si toccano poche pagine della coda
              queue.idle = 1;
            }
          n = queue.used < QueueBytes - queue.tail ? queue.used : QueueBytes - queue.tail;
          LeaveCriticalSection (&queue.lock);
          if (!n) break;
          if (n > ChunkBytes) n = ChunkBytes;
          if (!WriteFile (dataPipe, queueData + queue.tail, n, &written, 0))
            {
              queue.broken = 1;        // NBMODES non c'e' piu': se ne accorge anche il thread dei comandi
              return 0;
            }
          EnterCriticalSection (&queue.lock);
          queue.tail += written;
          if (queue.tail >= QueueBytes) queue.tail -= QueueBytes;
          queue.used -= written;
          LeaveCriticalSection (&queue.lock);
          SetEvent (dataReady);
        }
    }
}

// ---- comandi da NBMODES ----

static int readAll (void * to, uint32_t n)
{
  while (n)
    {
      DWORD got = 0;
      if (!ReadFile (commandPipe, to, n, &got, 0) || !got) return 0;
      to = (unsigned char *) to + got;
      n -= got;
    }
  return 1;
}

// dati di un comando, al piu' max byte; 0 = pipe interrotta o comando non valido
static int readCommand (NbmExtIoHeader * head, void * data, uint32_t max)
{
  return readAll (head, sizeof *head) && head->magic == NBM_EXTIO_MAGIC && head->size <= max
    && NBM_EXTIO_PAD (head->size) <= max && readAll (data, NBM_EXTIO_PAD (head->size));
}

static DWORD WINAPI readCommands (void * unused)
{
  NbmExtIoHeader head;
  double data[2] = {0, 0};
  (void) unused;
  while (readCommand (&head, data, sizeof data) && head.type != NbmExtIoCmdClose)
    nbmExtIoHostPost (&host, head.type, head.value, data[0]);
  // NBMODES ha chiuso, o e' finito senza dirlo: la DLL deve comunque liberare la radio, ma non all'infinito
  nbmExtIoHostPost (&host, NbmExtIoCmdClose, 0, 0);
  if (WaitForSingleObject (hostDone, closeMs) != WAIT_OBJECT_0) TerminateProcess (GetCurrentProcess (), CodeStuck);
  return 0;
}

// un errore della DLL chiude subito il ponte col codice dell'errore, senza la finestra di Windows: lo dice NBMODES
static LONG WINAPI onCrash (EXCEPTION_POINTERS * e)
{
  TerminateProcess (GetCurrentProcess (), e->ExceptionRecord->ExceptionCode);
  return EXCEPTION_EXECUTE_HANDLER;
}

// i tre handle sulla riga di comando, dopo il nome del programma
static int readArguments (void)
{
  HANDLE * const out[3] = {&commandPipe, &dataPipe, &dataReady};
  WCHAR const * p = GetCommandLineW ();
  int i, quoted = 0;
  for (; *p && (quoted || *p != ' '); ++p) if (*p == '"') quoted = !quoted;
  for (i = 0; i < 3; ++i)
    {
      uintptr_t v = 0;
      while (*p == ' ') ++p;
      if (*p < '0' || *p > '9') return 0;
      for (; *p >= '0' && *p <= '9'; ++p) v = v * 10 + (uintptr_t) (*p - '0');
      *out[i] = (HANDLE) v;
      // i programmi avviati dalla DLL non devono ereditarli e tenerli aperti
      if (!SetHandleInformation (*out[i], HANDLE_FLAG_INHERIT, 0)) return 0;
    }
  return GetFileType (commandPipe) == FILE_TYPE_PIPE && GetFileType (dataPipe) == FILE_TYPE_PIPE;
}

void WINAPI start (void)
{
  NbmExtIoHeader head;
  WCHAR * slash = 0, * p;
  HANDLE writer;
  DWORD written;
  int i;
  // avviato a mano: niente da fare
  if (!readArguments () || !readCommand (&head, &request, sizeof request - sizeof (WCHAR)) || head.type != NbmExtIoCmdOpen
      || head.size < sizeof request.open)
    ExitProcess (CodeUsage);
  SetErrorMode (SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
  SetUnhandledExceptionFilter (onCrash);
  InitializeCriticalSection (&queue.lock);
  InitializeCriticalSection (&host.lock);
  queue.ready = CreateEventW (0, FALSE, FALSE, 0);
  queue.idle = 1;
  hostDone = CreateEventW (0, TRUE, FALSE, 0);
  // Voce 813: «ci sono», scritto subito e non in coda. Se la DLL pianta il ponte nei primi millisecondi la coda si perde: NBMODES
  // crederebbe che il ponte non sia partito, e aprirebbe dentro di se' proprio quella DLL
  head.type = NbmExtIoMsgStep;
  head.size = 0;
  head.value = NbmExtIoStepLoad;
  WriteFile (dataPipe, &head, sizeof head, &written, 0);
  writer = CreateThread (0, 0, writeData, 0, 0, 0);
  SetThreadPriority (writer, THREAD_PRIORITY_ABOVE_NORMAL);
  if (request.open.closeMs) closeMs = request.open.closeMs;
  host.deliver = enqueue;
  host.dll = request.dll;
  host.flags = request.open.flags;
  host.center = request.open.center;
  host.wantRate = request.open.rate;
  if (request.open.protocol != NBM_EXTIO_PROTOCOL)
    nbmExtIoSay (&host, NbmExtIoMsgError, NbmExtIoErrProtocol, NBM_EXTIO_PROTOCOL, 0, 0);
  else if (request.open.settingsSize && (!readCommand (&head, settings, sizeof settings) || head.type != NbmExtIoCmdSettings))
    ExitProcess (CodeUsage);           // NBMODES se n'e' gia' andato
  else
    {
      if (request.open.settingsSize)
        {
          host.settings = settings;
          host.settingsSize = head.size;
        }
      CreateThread (0, 0, readCommands, 0, 0, 0);
      // HDSDR sta nella cartella delle sue DLL: alcune cercano i loro file nella cartella corrente
      for (p = request.dll; *p; ++p) if (*p == '\\') slash = p;
      if (slash)
        {
          WCHAR const next = slash[1];
          slash[1] = 0;
          SetCurrentDirectoryW (request.dll);
          slash[1] = next;
        }
      nbmExtIoHostRun (&host);
    }
  SetEvent (hostDone);
  for (i = 0; i < 100 && queue.used && !queue.broken; ++i) Sleep (10);   // l'ultimo messaggio (un errore) deve partire
  TerminateProcess (GetCurrentProcess (), 0);
}
