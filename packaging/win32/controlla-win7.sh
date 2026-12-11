#!/bin/bash
# IC8TEM-Claude (11/12, voce 290, IC8TEM: «mi servono almeno due pacchetti per mac, pacchetti win 7, win 32-64,
# pacchetti linux»): i pacchetti Windows devono girare su Windows 7. controlla-win7.sh <cartella installata>
# fallisce se un .exe/.dll importa API o DLL che Windows 7 non ha. OBJDUMP sceglie objdump (es. quello di MXE).
set -uo pipefail
D="${1:?cartella}"; OD="${OBJDUMP:-objdump}"
BAD='GetSystemTimePreciseAsFileTime|CreateFile2|CopyFile2|SetThreadDescription|GetThreadDescription|WaitOnAddress|WakeByAddress|PathCch|GetOverlappedResultEx|CreateFileMappingFromApp|MapViewOfFileFromApp|VirtualAlloc2|DiscardVirtualMemory|OfferVirtualMemory|PrefetchVirtualMemory|GetFirmwareType|SetProcessMitigationPolicy|GetProcessMitigationPolicy|GetDpiForWindow|GetDpiForSystem|SetProcessDpiAwarenessContext|GetSystemCpuSetInformation|SetThreadInformation|GetCurrentPackage|RoInitialize|GetCurrentThreadStackLimits'
rc=0
while IFS= read -r -d '' f; do
  out=$("$OD" -p "$f" 2>/dev/null)
  dlls=$(printf '%s\n' "$out" | sed -n 's/^\s*DLL Name: //p' | grep -iE '^api-ms-win-(core|shcore|eventing)-.*-l[0-9]-[2-9]-|^(shcore|api-ms-win-core-winrt)' )
  funcs=$(printf '%s\n' "$out" | grep -oE "\b($BAD)\w*\b" | sort -u)
  if [ -n "$dlls$funcs" ]; then echo "NO Win7: ${f#$D/}: $dlls $funcs"; rc=1; fi
done < <(find "$D" -type f \( -iname '*.dll' -o -iname '*.exe' \) -print0)
[ $rc = 0 ] && echo "OK: nessuna API di Windows 8+ importata in $D"
exit $rc
