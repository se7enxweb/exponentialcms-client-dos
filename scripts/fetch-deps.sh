#!/usr/bin/env bash
# Fetches the DOS toolchain and libraries into build/deps/, each checked against its SHA-256:
#   djgpp/        the DJGPP cross compiler for Linux x86_64 (GCC 12.2.0, build-djgpp 3.4 by Andrew Wu)
#   watt/         Watt-32 2.2.11 as DJGPP builds it (wat3211b.zip: inc/, lib/libwatt.a, wattcp.cfg)
#   mbedtls/      Mbed TLS 3.6.8 LTS (Apache-2.0), built by the Makefile with config/exp_mbedtls_config.h
#   cwsdpmi/      CWSDPMI r7 (csdpmi7b.zip), the DPMI host shipped beside the programs
#   cacert.pem    the Mozilla root certificates as curl.se extracts them (MPL-2.0)
# Used by CI and the release workflow (Ubuntu runners): scripts/fetch-deps.sh. Needs curl, unzip, bzip2, and libfl2
# for the DJGPP binutils.
set -euo pipefail
cd "$(dirname "$0")/.."
D=build/deps
mkdir -p "$D"
fetch() {   # fetch <url> <file> <sha256>
    if [ ! -f "$D/$2" ]; then
        curl -fsSL -o "$D/$2.part" "$1"
        echo "$3  $D/$2.part" | sha256sum -c - >/dev/null || { echo "FAIL $2: checksum"; exit 1; }
        mv "$D/$2.part" "$D/$2"
    fi
}
fetch https://github.com/andrewwutw/build-djgpp/releases/download/v3.4/djgpp-linux64-gcc1220.tar.bz2 \
      djgpp.tar.bz2 8464f17017d6ab1b2bb2df4ed82357b5bf692e6e2b7fee37e315638f3d505f00
fetch http://www.delorie.com/pub/djgpp/current/v2tk/wat3211b.zip \
      wat3211b.zip faa2222ab5deb2c2aac229c760bf4d45aca5379f5af97865c308a0467046b67a
fetch https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-3.6.8/mbedtls-3.6.8.tar.bz2 \
      mbedtls.tar.bz2 bc54b818e87f49c0b3281dd85d24adaede0e63b4e822e3fbd49c005a38b9595b
fetch http://www.delorie.com/pub/djgpp/current/v2misc/csdpmi7b.zip \
      csdpmi7b.zip deacda0488e1cdd7c4a9f32fab45662b34c0ed6b2d7d4d13bc07041b62004a8c
fetch https://curl.se/ca/cacert-2026-12-03.pem \
      cacert.pem e356a5219f234da64b8589947e3a6f1ed9fc0906358c8d354d804bf3c0ff2f12
[ -x "$D/djgpp/bin/i586-pc-msdosdjgpp-gcc" ] || tar xjf "$D/djgpp.tar.bz2" -C "$D"
if [ ! -f "$D/watt/lib/libwatt.a" ]; then
    rm -rf "$D/watt-zip" && mkdir -p "$D/watt-zip" && unzip -q "$D/wat3211b.zip" -d "$D/watt-zip"
    mv "$D/watt-zip/net/watt" "$D/watt"
    cp "$D/watt-zip/etc/wattcp.cfg" "$D/watt/wattcp.cfg"
    cp -r "$D/watt-zip/contrib" "$D/watt/contrib"
fi
if [ ! -f "$D/mbedtls/include/mbedtls/ssl.h" ]; then
    mkdir -p "$D/mbedtls" && tar xjf "$D/mbedtls.tar.bz2" -C "$D/mbedtls" --strip-components=1
fi
[ -f "$D/cwsdpmi/bin/CWSDPMI.EXE" ] || { mkdir -p "$D/cwsdpmi" && unzip -q "$D/csdpmi7b.zip" -d "$D/cwsdpmi"; }
"$D/djgpp/bin/i586-pc-msdosdjgpp-gcc" --version | head -1
echo "PASS the DJGPP cross compiler, Watt-32, Mbed TLS, CWSDPMI and the root certificates are in $D"
