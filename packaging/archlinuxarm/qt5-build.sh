#!/usr/bin/env bash
# NBMODES-IC8TEM - Qt 5.15 (raccolta di correzioni KDE, rami kde/5.15) compilata dentro il pacchetto Linux.
# IC8TEM-Claude (7/12, IC8TEM: «ok vai così adesso» sulla strada 1): Arch non ha piu' i pacchetti qt5-*, quindi
# NBMODES porta con se' la sua Qt5 in /opt/nbmodes-ic8tem/qt5 (vale per l'installatore e per l'archivio portatile).
# Moduli: OpenSSL 3.5 (per HTTPS), qtbase, qtserialport, qtmultimedia (PulseAudio/ALSA, senza GStreamer), qtwebsockets, qttools (lrelease).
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

# OpenSSL 3.5 propria: con l'OpenSSL di Arch (4.x, strutture opache) la parte TLS di Qt 5.15 non compila.
# Serve per HTTPS (aggiornamenti, PSK Reporter, QRZ, Club Log...). Va in $prefix/lib accanto a Qt.
if [ ! -d openssl ]; then
  git clone --depth 1 --branch openssl-3.5 https://github.com/openssl/openssl.git openssl
fi
(
  cd openssl
  ./Configure --prefix="$prefix" --openssldir=/etc/ssl --libdir=lib shared no-tests no-docs   # certificati del sistema
  make -j"$jobs"
  make install_sw
)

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
  -openssl-linked -dbus-runtime \
  -qt-pcre -qt-harfbuzz -qt-libpng -qt-libjpeg -system-zlib -qt-sqlite \
  -xcb -bundled-xcb-xinput -fontconfig -system-freetype \
  "QMAKE_CXXFLAGS+=-include $work/nbm-qt5-compat.h" \
  "QMAKE_CXXFLAGS+=-Wno-deprecated-declarations" \
  OPENSSL_PREFIX="$prefix"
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
