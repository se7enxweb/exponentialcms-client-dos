#!/usr/bin/env bash
# Cross-compiles the DOS client on a Linux x86_64 host: scripts/ci-build.sh [tls|plain]
# (tls, the default: Mbed TLS; plain: http:// only). Fetches the toolchain first (scripts/fetch-deps.sh). Nothing is
# run, only compiled. The output is in build/dos/ (tls) or build/dos-plain/ (plain).
set -euo pipefail
cd "$(dirname "$0")/.."
variant=${1:-tls}
scripts/fetch-deps.sh
D=$PWD/build/deps
export PATH="$D/djgpp/bin:$D/djgpp/i586-pc-msdosdjgpp/bin:$PATH"
export DJDIR="$D/djgpp"
case $variant in
    tls)   make -j4 TARGET=dos WATT="$D/watt" MBEDTLS="$D/mbedtls" ;;
    plain) make -j4 TARGET=dos OUT=build/dos-plain WATT="$D/watt" NO_TLS=1 ;;
    *) echo "FAIL unknown variant $variant (tls or plain)" >&2; exit 1 ;;
esac
out=build/dos; [ "$variant" = plain ] && out=build/dos-plain
ls -l "$out"/*.EXE
file "$out"/EXPCAT.EXE || true
echo "PASS DOS ($variant) built"
