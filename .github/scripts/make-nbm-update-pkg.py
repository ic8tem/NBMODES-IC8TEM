#!/usr/bin/env python3
# NBMODES-IC8TEM: pacchetto per gli aggiornamenti silenziosi (.nbmpkg).
# Formato: b"NBMPKG1\n", poi per ogni file: uint32 BE lunghezza del percorso, percorso UTF-8 con "/",
# uint32 BE lunghezza dei dati, dati nel formato di qCompress (uint32 BE lunghezza originale + zlib);
# un percorso di lunghezza 0 chiude. Lo legge nbm::Updater::unpack.
import os, struct, sys, zlib

def main(src, out):
    files = []
    for root, _, names in os.walk(src):
        for n in names:
            full = os.path.join(root, n)
            rel = os.path.relpath(full, src).replace(os.sep, "/")
            if rel.lower() == "uninstall.exe":
                continue
            files.append((rel, full))
    files.sort()
    if not any(r.lower() == "bin/nbmodes.exe" for r, _ in files):
        sys.exit("manca bin/nbmodes.exe in " + src)
    with open(out, "wb") as f:
        f.write(b"NBMPKG1\n")
        for rel, full in files:
            raw = open(full, "rb").read()
            data = struct.pack(">I", len(raw)) + zlib.compress(raw, 9)
            p = rel.encode("utf-8")
            f.write(struct.pack(">I", len(p)) + p + struct.pack(">I", len(data)) + data)
        f.write(struct.pack(">I", 0))
    print(f"{out}: {len(files)} file, {os.path.getsize(out)} byte")

if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
