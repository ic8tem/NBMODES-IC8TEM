#!/usr/bin/env python3
# NBMODES-IC8TEM (2/12, D10): prepara il programma jt9 di Decodium 4.0 Core Shannon (IU8LMC, GPLv3,
# commit 94c6f44) per la fase tardiva FT8. Modifiche minime, lasciando i fine riga del sorgente:
#  - jt9 usa ancora symspec_ (Fortran tolto da Decodium): sostituito da symspec_update (C++)
#  - decodedtext.cpp aggiunto al bersaglio jt9
import re, sys
root = sys.argv[1]
def edit(rel, fn):
    p = root + '/' + rel
    s = open(p, newline='', encoding='utf-8', errors='surrogateescape').read()
    t = fn(s)
    if t == s: sys.exit('patch Decodium: nessun cambio in ' + rel)
    open(p, 'w', newline='', encoding='utf-8', errors='surrogateescape').write(t)
def jt9(s):
    m = re.search(r'extern "C"\s*\{\s*void symspec_.*?\}\s*\r?\n', s, re.S)
    if not m: sys.exit('patch Decodium: symspec_ non trovato')
    nl = '\r\n' if '\r\n' in m.group(0) else '\n'
    new = nl.join(['#include "Detector/LegacyDspIoHelpers.hpp"',
        'static void symspec_ (dec_data_t* shared_data, int* k, double*, int* nsps,',
        '                 int* ingain, signed char* low_sidelobes, int* nminw,',
        '                 float* pxdb, float* spectrum, float* df3, int* ihsym,',
        '                 int* npts8, float* pxdbmax, float* npct)',
        '{',
        '  *npct = 0.f;',
        '  decodium::legacy::symspec_update (shared_data, *k, *nsps, *ingain, *low_sidelobes != 0, *nminw,',
        '                                    pxdb, spectrum, df3, ihsym, npts8, pxdbmax);',
        '}', ''])
    return s[:m.start()] + new + s[m.end():]
edit('utils/jt9.cpp', jt9)
edit('CMakeLists.txt', lambda s: s.replace('    Detector/Q65DecodeWorker.cpp', '    Detector/Q65DecodeWorker.cpp\n    Decoder/decodedtext.cpp', 1))
print('patch Decodium applicata')
