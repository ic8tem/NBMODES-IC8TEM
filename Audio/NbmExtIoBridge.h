// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): quasi tutte le DLL ExtIO
// (HDSDR, Winrad) sono a 32 bit e NBMODES a 64 bit non puo' caricarle. Il ponte nbm-extio32.exe, a 32 bit, carica la DLL e
// passa l'I/Q a NBMODES con due pipe anonime, sullo stesso PC: niente rete, niente nomi globali.
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «Sì, preparale»): protocollo 2. Passano dal ponte anche le DLL della stessa
// architettura di NBMODES (nbm-extio64.exe): una DLL che si pianta o chiama ExitProcess non chiude piu' NBMODES. In piu' ci sono
// le regolazioni della DLL (da rimettere all'apertura e da conservare), attenuatore, guadagno e AGC, e i messaggi di testo.
// Questo e' il protocollo: C semplice, lo includono il ponte (C senza libreria, 32 bit), l'ospite della DLL
// (extio32/nbm-extio-host.h) e NBMODES (C++, 64 bit). Gli stessi messaggi, senza pipe, arrivano al motore anche quando la
// DLL gira dentro NBMODES: il motore (NbmSdrExtIo.cpp) e' uno solo.
//
// Ogni messaggio e' NbmExtIoHeader (16 byte), poi size byte di dati, poi zeri fino al multiplo di 16, cosi' i campioni
// restano allineati. I numeri sono little-endian, come i due processi.
#ifndef NBM_EXTIO_BRIDGE_H
#define NBM_EXTIO_BRIDGE_H

#include <stdint.h>

#define NBM_EXTIO_PROTOCOL 2u              // cambia a ogni modifica di questo file: un ponte di un'altra versione si riconosce
#define NBM_EXTIO_MAGIC 0x4e42u            // primi due byte di ogni messaggio
#define NBM_EXTIO_MAX_SIZE (32u << 20)     // dati piu' lunghi di cosi': flusso rovinato
#define NBM_EXTIO_MAX_SETTINGS 1000        // regolazioni di una DLL: quante, e quanto lunga una (byte, senza lo zero)
#define NBM_EXTIO_MAX_SETTING 1024
#define NBM_EXTIO_SKIPPED '\1'               // al posto di una regolazione che NBMODES non rimette (bias-tee)
#define NBM_EXTIO_MAX_SAVED (1u << 20)     // tutte insieme, ognuna col suo zero: ci stanno anche al massimo
#define NBM_EXTIO_MAX_TEXT 1024            // messaggio della DLL
#define NBM_EXTIO_PAD(n) (((uint32_t) (n) + 15u) & ~15u)

enum
{
  // comandi, da NBMODES al ponte
  NbmExtIoCmdOpen = 1,       // NbmExtIoOpen e subito dopo il percorso della DLL in UTF-16, zero finale compreso
  NbmExtIoCmdCenter = 2,     // value: numero del comando; dati: double, il centro chiesto in Hz
  NbmExtIoCmdShow = 3,       // value: 1 mostra, 0 nasconde la finestra della DLL
  NbmExtIoCmdClose = 4,
  NbmExtIoCmdSettings = 5,   // subito dopo Open, solo se settingsSize non e' 0: i valori da rimettere, uno dopo l'altro con lo zero
  NbmExtIoCmdControl = 6,    // value: NbmExtIoAtt, …Mgc, …Agc; dati: double, l'indice scelto
  // dal ponte a NBMODES
  NbmExtIoMsgStep = 16,      // value: NbmExtIoStep…, la funzione della DLL che sta per partire (se si pianta si sa dove)
  NbmExtIoMsgHello = 17,     // NbmExtIoHello: la DLL e' partita, da qui arrivano i dati; value: 1 = il centro l'ha detto la DLL (voce 821)
  NbmExtIoMsgData = 18,      // campioni come li da' la DLL (format); value: coppie I/Q perse prima di questo blocco
  NbmExtIoMsgRate = 19,      // dati: double, il campionamento nuovo; i blocchi che seguono sono gia' a quello
  NbmExtIoMsgCenter = 20,    // dati: double, il centro vero; value: ultimo comando Center eseguito; detail: 1 = l'ha detto la DLL (voce 821)
  NbmExtIoMsgRun = 21,       // value: 0 la DLL ha fermato il flusso, 1 e' ripartito
  NbmExtIoMsgError = 22,     // value: NbmExtIoErr…; detail: codice di Windows o valore restituito dalla DLL
  NbmExtIoMsgSetting = 23,   // value: indice; dati: una regolazione della DLL, senza lo zero. Valgono solo con Settings
  NbmExtIoMsgSettings = 24,  // value: quante ne sono appena passate: sono tutte
  NbmExtIoMsgControls = 25,  // NbmExtIoControls
  NbmExtIoMsgText = 26       // value: stato ExtIO, 148-152; dati: testo della DLL, senza lo zero. Se la coda e' piena si perde
};

enum
{
  NbmExtIoStepLoad = 0,
  NbmExtIoStepInit = 1,
  NbmExtIoStepOpen = 2,
  NbmExtIoStepStart = 3
};

enum
{
  NbmExtIoErrProtocol = 1,   // ponte e NBMODES di versioni diverse
  NbmExtIoErrLoad = 2,       // detail: GetLastError di LoadLibrary
  NbmExtIoErrApi = 3,        // mancano funzioni obbligatorie
  NbmExtIoErrInit = 4,
  NbmExtIoErrFormat = 5,     // detail: tipo dichiarato dalla DLL
  NbmExtIoErrOpen = 6,
  NbmExtIoErrStart = 7       // detail: valore restituito da StartHW
};

// Tipi dei campioni, coi numeri che la DLL da' in InitHW. I significati sono quelli di HDSDR 2.81a (la sua tabella dei tipi):
// il 6 e' a 24 bit dentro 32 (piena scala 2^23), il 32 bit pieno e' l'11; l'8 (HPSDR) HDSDR lo tratta come il 5.
enum
{
  NbmExtIoPcm16 = 3,
  NbmExtIoPcm24 = 5,         // 24 bit in 3 byte
  NbmExtIoPcm24in32 = 6,
  NbmExtIoFloat32 = 7,
  NbmExtIoHpsdr = 8,         // arriva a NBMODES come 5
  NbmExtIoPcmU8 = 9,
  NbmExtIoPcmS8 = 10,
  NbmExtIoPcm32 = 11,
  NbmExtIoFormatMask = 0x3f,
  NbmExtIoSwapIq = 0x80      // nel campo format: I e Q sono scambiati
};

enum                         // NbmExtIoOpen::flags
{
  NbmExtIoOpenShow = 1,      // finestra della DLL aperta subito dopo OpenHW
  NbmExtIoOpenSetRate = 2,   // campionamento piu' basso della DLL che basti per rate
  NbmExtIoOpenSettings = 4   // NBMODES conserva le regolazioni della DLL
};

enum                         // NbmExtIoControls, e NbmExtIoCmdControl
{
  NbmExtIoAtt = 0,           // attenuatore, dB; positivi = preamplificatore
  NbmExtIoMgc = 1,           // guadagno manuale, dB
  NbmExtIoAgc = 2,
  NbmExtIoControlKinds = 3,
  NbmExtIoMaxGains = 256,
  NbmExtIoMaxAgcs = 64,
  NbmExtIoAgcText = 32
};

typedef struct
{
  uint16_t magic;
  uint8_t type;
  uint8_t format;
  uint32_t size;             // byte di dati, senza gli zeri di riempimento
  uint32_t value;
  uint32_t detail;
} NbmExtIoHeader;

typedef struct
{
  uint32_t protocol;
  uint32_t flags;
  double center;             // Hz
  double rate;               // Hz, solo con NbmExtIoOpenSetRate
  uint32_t closeMs;          // quanto puo' durare la chiusura della DLL prima che il ponte si chiuda da solo
  uint32_t settingsSize;     // byte di NbmExtIoCmdSettings, che arriva subito dopo; 0 = non arriva
} NbmExtIoOpen;

typedef struct
{
  double rate;               // Hz; 0 = la DLL non lo dice
  double center;             // Hz, quello vero
  uint32_t type;             // tipo dichiarato da InitHW
  uint32_t pairs;            // coppie I/Q per blocco (StartHW)
  char name[128];            // testi della DLL, nella codifica locale di Windows
  char model[128];
} NbmExtIoHello;

typedef struct
{
  int32_t count[NbmExtIoControlKinds];     // 0 = la DLL non ce l'ha, o adesso non serve (guadagno manuale con l'AGC che va)
  int32_t current[NbmExtIoControlKinds];   // indice; -1 = non si sa
  float att[NbmExtIoMaxGains], mgc[NbmExtIoMaxGains];
  char agc[NbmExtIoMaxAgcs][NbmExtIoAgcText];
} NbmExtIoControls;

#ifdef __cplusplus
static_assert (sizeof (NbmExtIoHeader) == 16 && sizeof (NbmExtIoOpen) == 32 && sizeof (NbmExtIoHello) == 280
               && sizeof (NbmExtIoControls) == 4120,
               "protocollo del ponte ExtIO: le strutture devono essere uguali a 32 e a 64 bit");
#else
_Static_assert (sizeof (NbmExtIoHeader) == 16 && sizeof (NbmExtIoOpen) == 32 && sizeof (NbmExtIoHello) == 280
                && sizeof (NbmExtIoControls) == 4120,
                "protocollo del ponte ExtIO: le strutture devono essere uguali a 32 e a 64 bit");
#endif

// byte di una coppia I/Q; 0 = tipo non gestito
static inline uint32_t nbmExtIoPairBytes (int format)
{
  switch (format)
    {
    case NbmExtIoPcmU8: case NbmExtIoPcmS8: return 2;
    case NbmExtIoPcm16: return 4;
    case NbmExtIoPcm24: return 6;
    case NbmExtIoPcm24in32: case NbmExtIoFloat32: case NbmExtIoPcm32: return 8;
    default: return 0;
    }
}

#endif
