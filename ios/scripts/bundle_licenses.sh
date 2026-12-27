#!/bin/bash
# Called by Xcode with the built iOS app. Copies every license text Settings → Licenses
# shows into Licenses/ (LicenseCatalog.swift lists them; make test-licenses compares both).
# Texts of vendored code come straight from third_party, so an update can't leave an old copy.
# The Omarchy display files bring their own (tools/omarchy/bundle.sh).
set -euo pipefail
app=${1:?Expected the built .app directory}
[[ -d "$app" ]] || exit 1
root=$(cd "$(dirname "$0")/../.." && pwd)
dst="$app/Licenses"
rm -rf "$dst"
mkdir -p "$dst"
cp "$root/LICENSE" "$dst/GPL-2.0.txt"
cp "$root/third_party/usbmuxd/COPYING.GPLv3" "$dst/GPL-3.0.txt"
cp "$root/third_party/libplist/COPYING.LESSER" "$dst/LGPL-2.1.txt"
cp "$root/third_party/idevicerestore/COPYING" "$dst/LGPL-3.0.txt"
cp "$root/third_party/libzip/LICENSE" "$dst/libzip.txt"
cp "$root/third_party/mbedtls/LICENSE" "$dst/mbedtls.txt"
cp "$root"/ios/Henge/Resources/legal/*.txt "$dst/"
