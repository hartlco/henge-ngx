#!/bin/bash
# In the Mac guest, run from the test kit or pass the directory containing
# bench_hot_loops and bench_daily as the first argument.
set -euo pipefail
export LC_ALL=C
bin=$(cd "${1:-$(dirname "$0")}" && pwd)
scratch=$(mktemp -d /tmp/HengeLoops.XXXXXX)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
echo "Checking RGB conversion and copies..."
"$bin/bench_hot_loops"
echo "Preparing a local 12-page PDF..."
"$bin/bench_daily" prepare >/dev/null
"$bin/bench_daily" pdf >/dev/null
for i in 1 2 3 4 5; do
    "$bin/bench_daily" pdf
done > times
median=$(awk '$1 == "pdf" && $2 == "ok" {print $3}' times | sort -n | sed -n '3p')
test -n "$median"
"$bin/bench_daily" pdf-check | grep '^pixels ' > pages
test "$(wc -l < pages)" -eq 18
printf 'PDF      %8.2f ms\n' "$median"
printf 'PDF image checksum  '
shasum -a 256 pages | cut -c1-16
echo "PASS | 12 thumbnails and 6 zooms. Compare checksums on the same Mac."
