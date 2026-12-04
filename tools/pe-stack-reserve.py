#!/usr/bin/env python3
"""Legge o imposta SizeOfStackReserve di un eseguibile PE (Windows).

IC8TEM-Claude (4/12): il nbmodes-decodium.exe installato prima della correzione della CI
(-Wl,--stack,67108864) ha la riserva di stack di default di MinGW (2 MB) e nei periodi
affollati esce con 0xC00000FD (stack overflow). Lo stesso effetto del flag del linker si
ottiene cambiando il campo nell'intestazione: e' solo spazio di indirizzi riservato.

  pe-stack-reserve.py <exe>            mostra il valore
  pe-stack-reserve.py <exe> <byte>     lo imposta (copia di sicurezza <exe>.bak-stack)
"""
import shutil
import struct
import sys


def locate(data):
    if data[:2] != b"MZ":
        raise SystemExit("non e' un eseguibile PE")
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0":
        raise SystemExit("firma PE mancante")
    opt = pe + 24
    magic = struct.unpack_from("<H", data, opt)[0]
    if magic == 0x20B:  # PE32+
        return opt + 72, "<Q"
    if magic == 0x10B:  # PE32
        return opt + 72, "<I"
    raise SystemExit("intestazione opzionale sconosciuta: 0x%X" % magic)


def main():
    if len(sys.argv) not in (2, 3):
        raise SystemExit(__doc__)
    path = sys.argv[1]
    with open(path, "rb") as f:
        data = bytearray(f.read())
    off, fmt = locate(data)
    cur = struct.unpack_from(fmt, data, off)[0]
    print("%s: SizeOfStackReserve = %d (0x%X)" % (path, cur, cur))
    if len(sys.argv) == 3:
        new = int(sys.argv[2], 0)
        if new == cur:
            print("gia' impostato")
            return
        shutil.copy2(path, path + ".bak-stack")
        struct.pack_into(fmt, data, off, new)
        with open(path, "r+b") as f:
            f.write(data)
        print("impostato a %d (0x%X), copia in %s.bak-stack" % (new, new, path))


if __name__ == "__main__":
    main()
