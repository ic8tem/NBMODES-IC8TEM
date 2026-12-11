// Provenienza: MSHV 2.76.7 di Hrisimir Hristov LZ2HV (GPLv3), da MSHV-IC8TEM 34 di IC8TEM.
// Vedi mshv/LEGGIMI.md, mshv/COPYING-MSHV.txt e docs/PROVENIENZA.md (voce 155, 10/12/2026).
#ifndef NHASH_H_
#define NHASH_H_

//#ifdef Win32
//#include "win_stdint.h"	/* defines uint32_t etc */
//#else
#include <stddef.h>
#include <stdint.h>	/* defines uint32_t etc */
//#endif

#ifdef __cplusplus
extern "C" {
#endif

uint32_t nhash( const void * key, size_t length, uint32_t initval);
uint32_t nhash2( const void * key, uint64_t length, uint32_t initval);

#ifdef __cplusplus
}
#endif

#endif
