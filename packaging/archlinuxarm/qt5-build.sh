#!/usr/bin/env bash
# NBMODES-IC8TEM - Qt 5.15 (raccolta di correzioni KDE, rami kde/5.15) compilata dentro il pacchetto Linux.
# IC8TEM-Claude (7/12, IC8TEM: «ok vai così adesso» sulla strada 1): Arch non ha piu' i pacchetti qt5-*, quindi
# NBMODES porta con se' la sua Qt5 in /opt/nbmodes-ic8tem/qt5 (vale per l'installatore e per l'archivio portatile).
# Moduli: qtbase, qtserialport, qtmultimedia (PulseAudio/ALSA, senza GStreamer), qtwebsockets, qttools (lrelease).
# Uso: qt5-build.sh PREFISSO CARTELLA_DI_LAVORO   (JOBS=n per i processi paralleli; DESTDIR facoltativo)
set -euo pipefail

prefix="$1"
work="$2"
jobs="${JOBS:-$(nproc)}"
mkdir -p "$work"
cd "$work"

for m in qtbase qtserialport qtmultimedia qtwebsockets qttools; do
  [ -d "$m" ] || git clone --depth 1 --branch kde/5.15 "https://invent.kde.org/qt/qt/$m.git" "$m"
done

# compilatori recenti: alcune intestazioni standard non arrivano piu' per via indiretta
cat > "$work/nbm-qt5-compat.h" <<'EOF'
#ifdef __cplusplus
#include <cstdint>
#include <cstddef>
#include <limits>
#include <stdexcept>
#endif
EOF

cd "$work/qtbase"
./configure -prefix "$prefix" -opensource -confirm-license -release -shared -strip \
  -nomake examples -nomake tests \
  -no-icu -no-cups -no-opengl -no-gtk -no-feature-vulkan \
  -openssl-runtime -dbus-runtime \
  -qt-pcre -qt-harfbuzz -qt-libpng -qt-libjpeg -system-zlib -qt-sqlite \
  -xcb -bundled-xcb-xinput -fontconfig -system-freetype \
  "QMAKE_CXXFLAGS+=-include $work/nbm-qt5-compat.h" \
  "QMAKE_CXXFLAGS+=-Wno-deprecated-declarations"
make -j"$jobs"
make install

for m in qtserialport qtwebsockets; do
  cd "$work/$m"
  "$prefix/bin/qmake"
  make -j"$jobs"
  make install
done

cd "$work/qtmultimedia"
"$prefix/bin/qmake" -- -no-gstreamer
make -j"$jobs"
make install

cd "$work/qttools"
"$prefix/bin/qmake"
make -j"$jobs"
make install

"$prefix/bin/qmake" -query QT_VERSION
ls "$prefix/lib/cmake"
