#!/usr/bin/env bash
# IC8TEM-Claude (29/12, voce 816, IC8TEM: «per la 1.18 voglio queste distribuzioni»): pacchetti Linux ricavati tutti dalla
# stessa compilazione, senza ricompilare. Si parte dall'albero dell'AppImage dopo linuxdeploy (Qt, Hamlib, Boost, FFTW e
# gfortran gia' dentro, percorsi relativi): cosi' lo stesso contenuto va su distribuzioni con librerie diverse.
#   tar  NBMODES-IC8TEM-<v>-linux-<x64|arm64>.tar.gz          senza installazione (./nbmodes.sh)
#   rpm  nbmodes-ic8tem-<v>-1.<x86_64|aarch64>.rpm            Fedora, openSUSE
#   txz  nbmodes-ic8tem-<v>-<x86_64|aarch64>-1_ic8tem.txz     Slackware
#   deb  nbmodes-ic8tem_<v>_<amd64|arm64>.deb                 Debian, Raspberry Pi OS (il .deb amd64 lo fa nbmodes-linux.yml
#                                                             con le librerie della distribuzione, come sempre)
# Tutto in /opt/nbmodes-ic8tem, come il .deb e il pacchetto Arch. Dal sistema servono solo le librerie che linuxdeploy
# lascia fuori apposta (glibc, libstdc++, X11, OpenGL, ALSA, fontconfig...): diventano le dipendenze del pacchetto.
# Limite: glibc della macchina che compila (Ubuntu 22.04: 2.35).
#
# Uso: crea-pacchetti.sh <albero (AppDir/usr)> <x86_64|aarch64> <versione> <uscita> <formati...>
set -euo pipefail

ALBERO=$(cd "${1:?albero}" && pwd); ARCH=${2:?architettura}; VER=${3:?versione}; USCITA=${4:?uscita}; shift 4
[ $# -gt 0 ] || { echo "uso: crea-pacchetti.sh <albero> <arch> <versione> <uscita> <formati...>" >&2; exit 2; }
QUI=$(cd "$(dirname "$0")" && pwd)
RADICE=$(cd "$QUI/../.." && pwd)
mkdir -p "$USCITA"; USCITA=$(cd "$USCITA" && pwd)
OPT=opt/nbmodes-ic8tem
case "$ARCH" in
  x86_64)  DEB=amd64; CORTA=x64 ;;
  aarch64) DEB=arm64; CORTA=arm64 ;;
  *) echo "architettura non prevista: $ARCH" >&2; exit 2 ;;
esac
LAVORO=$(mktemp -d); trap 'rm -rf "$LAVORO"' EXIT
errore () { echo "::error::pacchetti Linux: $*" >&2; exit 1; }

[ -x "$ALBERO/bin/nbmodes" ] || errore "manca bin/nbmodes in $ALBERO"
[ -f "$ALBERO/plugins/platforms/libqxcb.so" ] || errore "manca il plugin xcb: linuxdeploy non ha finito"

# ---------------------------------------------------------------- albero comune
R="$LAVORO/radice"; P="$R/$OPT"
mkdir -p "$P" "$R/usr/share/applications" "$R/usr/share/pixmaps"
cp -a "$ALBERO/." "$P/"
install -m755 "$QUI/nbmodes.sh" "$P/nbmodes.sh"
install -m644 "$RADICE/icons/Unix/wsjtx_icon.png" "$R/usr/share/pixmaps/nbmodes-ic8tem.png"
cat > "$R/usr/share/applications/nbmodes-ic8tem.desktop" <<EOF
[Desktop Entry]
Version=1.0
Name=NBMODES-IC8TEM
Comment=Narrow band digital modes for Amateur Radio (based on WSJT-X)
Exec=/$OPT/nbmodes.sh
Icon=nbmodes-ic8tem
Terminal=false
Type=Application
Categories=AudioVideo;Audio;HamRadio;
StartupNotify=true
EOF

elf () { find "$1" -type f \( -perm -100 -o -name '*.so' -o -name '*.so.*' \) -print0 | while IFS= read -r -d '' f; do
  if [ "$(head -c 4 "$f" | od -An -tx1 | tr -d ' \n')" = 7f454c46 ]; then printf '%s\n' "$f"; fi; done; }
servono () { objdump -p "$1" | awk '$1 == "NEEDED" {print $2}'; }

# librerie chieste al sistema: quelle che nessun file del pacchetto porta con se'
elf "$P" > "$LAVORO/elf"
[ -s "$LAVORO/elf" ] || errore "nessun programma nell'albero"
while IFS= read -r f; do servono "$f"; done < "$LAVORO/elf" | sort -u > "$LAVORO/servono"
find "$P/lib" "$P/plugins" \( -type f -o -type l \) -printf '%f\n' | sort -u > "$LAVORO/dentro"
comm -23 "$LAVORO/servono" "$LAVORO/dentro" | grep -v '^ld-linux' > "$LAVORO/sistema"
echo "librerie chieste al sistema:"; sed 's/^/  /' "$LAVORO/sistema"
# mai dal sistema: una Qt, una Boost o una Hamlib rimaste fuori vogliono dire un pacchetto che altrove non parte
if grep -E '^lib(Qt5|boost_|hamlib|fftw3|gfortran|portaudio)' "$LAVORO/sistema"; then errore "librerie rimaste fuori dal pacchetto (qui sopra)"; fi

# JACK: PortAudio di Ubuntu la chiede sempre e linuxdeploy la lascia fuori. Copia di riserva (vedi nbmodes.sh)
if grep -qx libjack.so.0 "$LAVORO/sistema"; then
  mkdir -p "$P/lib/riserva"
  coda=(libjack.so.0)
  while [ ${#coda[@]} -gt 0 ]; do
    l=${coda[0]}; coda=("${coda[@]:1}")
    [ -e "$P/lib/riserva/$l" ] && continue
    da=$(ldconfig -p | awk -v l="$l" '$1 == l && !v {print $NF; v = 1}')   # senza «exit»: con pipefail ldconfig morirebbe di SIGPIPE
    [ -n "$da" ] || errore "$l non trovata per la riserva"
    cp -L "$da" "$P/lib/riserva/$l"
    # quello che serve a JACK e non c'e' ne' nel pacchetto ne' in ogni sistema
    while IFS= read -r n; do
      case "$n" in ld-linux*|libc.so.*|libm.so.*|libdl.so.*|libpthread.so.*|librt.so.*|libstdc++.so.*|libgcc_s.so.*) continue ;; esac
      coda+=("$n")
    done < <(servono "$da")
  done
  ls -l "$P/lib/riserva"
fi

# regola udev dell'IC-7610 (voce 557): solo dove c'e' la libreria FTDI (su ARM non c'e')
REGOLA=
if [ -f "$P/lib/libftd3xx.so" ]; then REGOLA="$RADICE/contrib/drivers/ftdi-d3xx/99-icom-ic7610-d3xx.rules"; fi

# versione piu' alta di un simbolo chiesto al sistema (GLIBC, GLIBCXX)
massima () { while IFS= read -r f; do objdump -p "$f"; done < "$LAVORO/elf" | grep -oE "\b$1_[0-9]+(\.[0-9]+)+" | sort -uV | tail -n 1 || true; }
GLIBC=$(massima GLIBC); GLIBCXX=$(massima GLIBCXX)
echo "serve almeno: $GLIBC, $GLIBCXX"

# ---------------------------------------------------------------- formati
fai_tar () {
  local d="$LAVORO/tar"
  mkdir -p "$d"
  cp -a "$P" "$d/nbmodes-ic8tem"
  install -m644 "$QUI/LEGGIMI.txt" "$d/nbmodes-ic8tem/LEGGIMI-READ-ME.txt"
  if [ -n "$REGOLA" ]; then install -m644 "$REGOLA" "$d/nbmodes-ic8tem/"; fi
  tar -C "$d" --owner=0 --group=0 --numeric-owner --sort=name -czf "$USCITA/NBMODES-IC8TEM-$VER-linux-$CORTA.tar.gz" nbmodes-ic8tem
}

fai_rpm () {
  local d="$LAVORO/rpm" v
  # nella versione di un rpm il trattino e' vietato: 1.18.0-prova diventa 1.18.0~prova, che viene prima della 1.18.0
  v=$(printf '%s' "$VER" | sed 's/-/~/; s/-/./g')
  mkdir -p "$d/SPECS" "$d/radice"
  cp -a "$R/." "$d/radice/"
  mkdir -p "$d/radice/usr/bin"
  ln -s "../../$OPT/nbmodes.sh" "$d/radice/usr/bin/nbmodes"
  if [ -n "$REGOLA" ]; then install -Dm644 "$REGOLA" "$d/radice/usr/lib/udev/rules.d/99-icom-ic7610-d3xx.rules"; fi
  {
    cat <<EOF
%global debug_package %{nil}
%global __os_install_post %{nil}
%global _build_id_links none
%global _binary_payload w6.xzdio
Name: nbmodes-ic8tem
Version: $v
Release: 1
Summary: Narrow band digital modes for amateur radio, based on WSJT-X
License: GPL-3.0-or-later
URL: https://github.com/ic8tem/NBMODES-IC8TEM
AutoReqProv: no
EOF
    # le stesse capacita' che rpm calcola da solo su Fedora e openSUSE: valgono con nomi di pacchetto diversi.
    # JACK no: c'e' la riserva
    grep -vx libjack.so.0 "$LAVORO/sistema" | sed 's/.*/Requires: &()(64bit)/'
    echo "Requires: libc.so.6($GLIBC)(64bit)"
    if [ -n "$GLIBCXX" ]; then echo "Requires: libstdc++.so.6($GLIBCXX)(64bit)"; fi
    cat <<EOF

%description
NBMODES-IC8TEM is a modified version of WSJT-X 3.3: FT8, FT4, MSK144, FSK441, Q65 and
more, with Multi Answer, late decoding and VHF/UHF/meteor scatter tools.
Qt and the other libraries are included. Installed in /$OPT.

%install
mkdir -p %{buildroot}
cp -a $d/radice/. %{buildroot}/

%files
%defattr(-,root,root,-)
/$OPT
/usr/bin/nbmodes
/usr/share/applications/nbmodes-ic8tem.desktop
/usr/share/pixmaps/nbmodes-ic8tem.png
EOF
    if [ -n "$REGOLA" ]; then echo /usr/lib/udev/rules.d/99-icom-ic7610-d3xx.rules; fi
  } > "$d/SPECS/nbmodes-ic8tem.spec"
  cat "$d/SPECS/nbmodes-ic8tem.spec"
  rpmbuild -bb --target "$ARCH" --define "_topdir $d" "$d/SPECS/nbmodes-ic8tem.spec"
  cp "$d/RPMS/$ARCH/"*.rpm "$USCITA/nbmodes-ic8tem-$VER-1.$ARCH.rpm"
  rpm -qp --info --requires "$USCITA/nbmodes-ic8tem-$VER-1.$ARCH.rpm"
}

fai_txz () {
  local d="$LAVORO/txz" v
  v=${VER//-/_}   # il trattino separa nome, versione, architettura e numero
  mkdir -p "$d/install"
  cp -a "$R/." "$d/"
  if [ -n "$REGOLA" ]; then install -Dm644 "$REGOLA" "$d/lib/udev/rules.d/99-icom-ic7610-d3xx.rules"; fi
  mkdir -p "$d/usr/bin"
  ln -s "../../$OPT/nbmodes.sh" "$d/usr/bin/nbmodes"
  # come makepkg di Slackware: niente collegamenti simbolici nell'archivio, li rifa' install/doinst.sh
  ( cd "$d"; find . -type l -printf '%P\n' | LC_ALL=C sort | while IFS= read -r l; do
      printf '( cd "%s" ; rm -rf "%s" )\n( cd "%s" ; ln -sf "%s" "%s" )\n' \
        "$(dirname "$l")" "$(basename "$l")" "$(dirname "$l")" "$(readlink "$l")" "$(basename "$l")"
      rm "$l"
    done > install/doinst.sh )
  # undici righe, ciascuna col nome del pacchetto davanti
  cat > "$d/install/slack-desc" <<'EOF'
nbmodes-ic8tem: nbmodes-ic8tem (digital modes for amateur radio)
nbmodes-ic8tem:
nbmodes-ic8tem: NBMODES-IC8TEM is a modified version of WSJT-X 3.3: FT8, FT4, MSK144,
nbmodes-ic8tem: FSK441, Q65 and more, with Multi Answer, late decoding and
nbmodes-ic8tem: VHF/UHF/meteor scatter tools.
nbmodes-ic8tem:
nbmodes-ic8tem: Qt and the other libraries are included. Installed in
nbmodes-ic8tem: /opt/nbmodes-ic8tem. It needs glibc 2.35 or later (Slackware-current).
nbmodes-ic8tem:
nbmodes-ic8tem: https://github.com/ic8tem/NBMODES-IC8TEM
nbmodes-ic8tem:
EOF
  # stesso ordine e stessi nomi di makepkg: «./» e poi i file senza «./» davanti
  ( cd "$d"; find ./ | LC_ALL=C sort | sed '2,$s,^\./,,' \
      | tar --no-recursion --owner=0 --group=0 --numeric-owner -T - -cJf "$USCITA/nbmodes-ic8tem-$v-$ARCH-1_ic8tem.txz" )
}

fai_deb () {
  local d="$LAVORO/deb" deps
  mkdir -p "$d/DEBIAN" "$d/usr/bin" "$LAVORO/shlib/debian"
  cp -a "$R/." "$d/"
  ln -s "/$OPT/nbmodes.sh" "$d/usr/bin/nbmodes"
  if [ -n "$REGOLA" ]; then install -Dm644 "$REGOLA" "$d/usr/lib/udev/rules.d/99-icom-ic7610-d3xx.rules"; fi
  printf 'Source: nbmodes-ic8tem\n\nPackage: nbmodes-ic8tem\nArchitecture: %s\n' "$DEB" > "$LAVORO/shlib/debian/control"
  # -l: le librerie del pacchetto vincono su quelle del sistema e non diventano dipendenze; di quelle del sistema si
  # chiede il pacchetto. --ignore-missing-info: le nostre non appartengono a nessun pacchetto
  deps=$(cd "$LAVORO/shlib"; elf "$d" | grep -v /riserva/ | tr '\n' '\0' \
    | xargs -0 dpkg-shlibdeps -O -l"$d/$OPT/lib" --ignore-missing-info 2> avvisi | sed -n 's/^shlibs:Depends=//p') || true
  [ -n "$deps" ] || { cat "$LAVORO/shlib/avvisi" >&2; errore "dpkg-shlibdeps non ha dato dipendenze"; }
  # JACK c'e' gia' di riserva. Qt e' dentro il pacchetto (controllato sopra), ma i suoi plugin portano la richiesta della Qt di
  # Ubuntu (qtbase-abi-5-15-3): su Debian non c'e' e il pacchetto non si installava (29/12, prova su GitHub)
  deps=$(printf '%s' "$deps" | sed 's/, */\n/g' | grep -vE '^(libjack-|libqt5|qtbase-abi)' | paste -sd, | sed 's/,/, /g')
  # una versione di prova viene prima di quella vera
  cat > "$d/DEBIAN/control" <<EOF
Package: nbmodes-ic8tem
Version: $(printf '%s' "$VER" | sed 's/-/~/')
Section: hamradio
Priority: optional
Architecture: $DEB
Maintainer: IC8TEM <https://github.com/ic8tem/NBMODES-IC8TEM>
Depends: $deps
Recommends: ca-certificates
Homepage: https://github.com/ic8tem/NBMODES-IC8TEM
Description: NBMODES-IC8TEM, narrow band digital modes for amateur radio
 Based on WSJT-X 3.3: FT8, FT4, MSK144, FSK441, Q65 and more, with Multi Answer,
 late decoding and VHF/UHF/meteor scatter tools. Qt and the other libraries are
 included. Installed in /$OPT.
EOF
  cat "$d/DEBIAN/control"
  echo "::notice title=Dipendenze del deb $DEB::$deps"
  fakeroot dpkg-deb --build -Zxz "$d" "$USCITA/nbmodes-ic8tem_${VER}_$DEB.deb"
}

# un formato che non riesce non ferma gli altri: si segna e alla fine si esce con errore
male=
for formato in "$@"; do
  echo "=== $formato"
  case "$formato" in tar|rpm|txz|deb) ;; *) errore "formato non previsto: $formato" ;; esac
  # in un processo a parte, cosi' «set -e» vale anche dentro la funzione
  set +e
  ( set -e; "fai_$formato" )
  rc=$?
  set -e
  if [ "$rc" -ne 0 ]; then echo "::error::pacchetto $formato ($ARCH) non riuscito"; male="$male $formato"; fi
done
ls -l "$USCITA"
[ -z "$male" ] || exit 1
