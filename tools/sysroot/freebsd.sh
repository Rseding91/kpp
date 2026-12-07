#!/bin/sh
# FreeBSD x86-64's sysroot for kpp --target freebsd on a Linux host (freebsd.ps1 is Windows'; kpp for
# Linux comes without one): the C headers, the C runtime's start files and libraries of FreeBSD
# 14.3-RELEASE, the release kpp.net's host runs, from that release's base.txz, the same file and SHA-256
# as freebsd.ps1's. Downloads it once, checks its SHA-256, unpacks lib/, usr/include/ and usr/lib/
# (FreeBSD's debug files left out) with the licences a copy carries (FreeBSD's COPYRIGHT, LLVM's for
# libc++, libcxxrt and compiler-rt) into the output directory, and prints the sysroot, which kpp takes as
# --sysroot DIR, or without it at sysroots/freebsd-x86_64 beside kpp. Links stay links (an absolute one
# made relative, to the sysroot's own file), and the objects keep their debug sections, which the
# system's lld reads (freebsd.ps1 strips them for Windows' lld, built without zlib).
#   sh tools/sysroot/freebsd.sh [OUT]   (OUT: compiler/build/sysroots/freebsd-x86_64 in the repository)
set -e
here=$(cd "$(dirname "$0")" && pwd)
out=${1:-$here/../../compiler/build/sysroots/freebsd-x86_64}
release=14.3-RELEASE
url=http://ftp-archive.freebsd.org/pub/FreeBSD-Archive/old-releases/amd64/$release/base.txz
size=210362720
sha256=e38b5cf756d60086a6c2f736eff19cc7685f7e2313e31d14342fc8df57200a92
stamp="FreeBSD $release $(echo $sha256 | tr a-f A-F)" # (freebsd.ps1's, which writes the SHA-256 in capitals)
mkdir -p "$out"
out=$(cd "$out" && pwd)
if [ -f "$out/kpp-sysroot.txt" ] && [ "$(cat "$out/kpp-sysroot.txt")" = "$stamp" ]; then echo "$out"; exit 0; fi
# (Only a directory this script made, or an empty one, is cleared: a wrong OUT is refused.)
if [ ! -f "$out/kpp-sysroot.txt" ] && [ -n "$(ls -A "$out")" ]; then
  echo "$out is not empty and is no sysroot this script made" >&2
  exit 1
fi
archive=$(dirname "$out")/freebsd-$release-base.txz
if [ ! -f "$archive" ] || [ "$(wc -c < "$archive")" -ne $size ] || [ "$(sha256sum "$archive" | cut -d' ' -f1)" != "$sha256" ]; then
  # (FreeBSD's archive is one server, at times slow and at times stalling, and curl waits for a stalled
  # transfer forever: one slower than 20 kB/s for half a minute is given up and taken up again where it
  # stopped, ten tries in all; a server that cannot take one up again, curl's exit code 33, starts over.)
  rm -f "$archive" "$archive.part"
  tries=1
  until curl -fsSL --connect-timeout 30 --speed-limit 20000 --speed-time 30 -C - -o "$archive.part" "$url"; do
    code=$?
    if [ $code -eq 33 ]; then rm -f "$archive.part"; fi
    if [ $tries -ge 10 ]; then echo "could not download $url: curl's exit code $code, $tries tries" >&2; exit 1; fi
    tries=$((tries + 1))
    echo "the download of $url stopped (curl's exit code $code): try $tries" >&2
    sleep 5
  done
  mv "$archive.part" "$archive"
fi
got=$(sha256sum "$archive" | cut -d' ' -f1)
if [ "$got" != "$sha256" ]; then echo "$archive has SHA-256 $got, not the pinned $sha256" >&2; exit 1; fi
find "$out" -mindepth 1 -delete
# (GNU tar finds a member only as the archive spells it: FreeBSD's begin with ./. The listing stops at
# its first line, and FreeBSD's tar writes its file flags in pax headers GNU tar does not know: both
# would only print warnings.)
dot=
case $(tar -tJf "$archive" 2>/dev/null | head -n 1) in ./*) dot=./ ;; esac
tar -xJf "$archive" -C "$out" --warning=no-unknown-keyword --exclude 'usr/lib/debug/*' "${dot}lib" "${dot}usr/include" \
  "${dot}usr/lib" "${dot}COPYRIGHT" "${dot}usr/share/doc/llvm/LICENSE.TXT"
rm "$archive"
# A link to an absolute path means the FreeBSD system's own file: the same file in the sysroot.
find "$out" -type l | while read -r link; do
  target=$(readlink "$link")
  case $target in
    /*) ln -sfn "$(realpath -m --relative-to="$(dirname "$link")" "$out$target")" "$link" ;;
  esac
done
for need in usr/lib/crt1.o usr/lib/crti.o usr/lib/crtbeginT.o usr/lib/libc.a usr/lib/libthr.a usr/lib/libm.a usr/lib/libgcc.a \
            usr/include/stdio.h usr/include/stdint.h lib/libc.so.7 COPYRIGHT usr/share/doc/llvm/LICENSE.TXT; do
  if [ ! -s "$out/$need" ]; then echo "the sysroot has no $need" >&2; exit 1; fi
done
echo "$stamp" > "$out/kpp-sysroot.txt"
echo "$out"
