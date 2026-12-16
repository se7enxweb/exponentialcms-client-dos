#!/usr/bin/env bash
# Packs the DOS builds into zip archives: scripts/package.sh  (after scripts/ci-build.sh tls and plain)
#   build/dist/expclient-<version>-dos.zip       EXPCLNT\ with 8.3 names: the programs, CWSDPMI, WATTCP.CFG,
#                                                 CACERT.PEM, README.TXT and the licenses (CR/LF text)
#   build/dist/expclient-<version>-dos-dev.zip   libexpclient.a, libexpmbedtls.a, the headers and the example sources
set -euo pipefail
cd "$(dirname "$0")/.."
version=$(cat VERSION)
D=build/deps
crlf() { sed 's/\r$//; s/$/\r/' "$1" > "$2"; }
stage=build/stage/EXPCLNT
rm -rf build/stage build/stage-dev
mkdir -p "$stage" build/dist
cp build/dos/EXPCAT.EXE build/dos/EXPREAD.EXE "$stage/"
cp build/dos-plain/EXPCAT.EXE "$stage/EXPCATP.EXE"
cp build/dos-plain/EXPREAD.EXE "$stage/EXPREADP.EXE"
cp "$D/cwsdpmi/bin/CWSDPMI.EXE" "$stage/CWSDPMI.EXE"
crlf "$D/cwsdpmi/bin/cwsdpmi.doc" "$stage/CWSDPMI.DOC"
crlf packaging/WATTCP.CFG "$stage/WATTCP.CFG"
crlf packaging/README.TXT "$stage/README.TXT"
crlf "$D/cacert.pem" "$stage/CACERT.PEM"
crlf LICENSE-MIT "$stage/LICENSE.TXT"
crlf LICENSE-LGPL-2.1-or-later "$stage/LICLGPL.TXT"
crlf LICENSE-GPL-2.0-or-later "$stage/LICGPL2.TXT"
crlf "$D/mbedtls/LICENSE" "$stage/MBEDTLS.TXT"
{ cat "$D/watt/contrib/Watt-2_2.d11/manual.txt"; echo; cat "$D/watt/inc/copying.bsd"; } > build/stage/watt.txt
crlf build/stage/watt.txt "$stage/WATT32.TXT"
rm build/stage/watt.txt
archive="$PWD/build/dist/expclient-$version-dos.zip"
rm -f "$archive"
(cd build/stage && zip -q -X -r "$archive" EXPCLNT)
dev=build/stage-dev/expclient-$version-dos-dev
mkdir -p "$dev/lib" "$dev/include/exponential" "$dev/config"
cp build/dos/libexpclient.a build/dos/libexpmbedtls.a "$dev/lib/"
cp include/exponential/*.h "$dev/include/exponential/"
cp config/exp_mbedtls_config.h "$dev/config/"
cp -r examples "$dev/"
cp README.md CHANGELOG.md LICENSING.md LICENSE-MIT LICENSE-LGPL-2.1-or-later LICENSE-GPL-2.0-or-later "$dev/"
devzip="$PWD/build/dist/expclient-$version-dos-dev.zip"
rm -f "$devzip"
(cd build/stage-dev && zip -q -X -r "$devzip" "expclient-$version-dos-dev")
unzip -l "$archive"
ls -l "$archive" "$devzip"
echo "PASS $archive $devzip"
