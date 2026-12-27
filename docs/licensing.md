# Licensing

The source code of henge-ngx is GPL-2.0-or-later ([LICENSE](../LICENSE)), like
[Henge](https://github.com/Leviidev/Henge), the project it's a fork of.

The app as a whole is covered by GPL-3.0. It combines the source with code whose
licenses don't all fit version 2:

- MoltenVK, SPIRV-Cross and the ring crate use Apache-2.0. The Free Software Foundation
  considers that license [compatible with GPLv3 but not with GPLv2](https://www.gnu.org/licenses/license-list.html#apache2).
- idevicerestore's `COPYING` file is LGPL-3.0, while its source headers say LGPL-2.1
  or later.
- usbmuxd allows version 2 or 3 of the GPL, but no later version.

As a GPL work, the app can't go on the App Store.

## In the app

**Settings → Licenses** lists the software below with the full license texts, and
**Settings → About** shows the commit the build was made from and links to the source.

| Code | License | Where |
| --- | --- | --- |
| henge-ngx | GPL-2.0-or-later | `core/`, `devices/`, `host/`, `ios/`, `tools/` |
| Code from Husk | GPL-2.0-or-later | `ios/Henge/JIT/`, `HengeLog.swift`, `Native/henge-ios-jit.*`, `henge-brk.S`, `HengeJITHelper/` |
| The JIT memory allocator of shadPS4 and AetherPS4, ported to C | GPL-2.0-or-later | `ios/Henge/Native/henge-ios-jit.*` |
| Code ported from [iDream](https://github.com/JacobSalih/iDream), itself an aggregation of the community forks of Henge; per-file provenance is in commit `262e5ba` | GPL-2.0-or-later (see below) | `devices/platform.*`, `devices/serial.*`, `host/legacy_vmm*`, `host/dt_fixup.*` |
| QEMU's vmapple AES device, as a reference | GPL-2.0-or-later | `devices/aes.c` |
| QEMU's `tcg-apple-jit.h` | LGPL-2.1-or-later | `ios/Henge/Native/` |
| usbmuxd | GPL-2.0 or GPL-3.0 | `third_party/usbmuxd` |
| idevicerestore | LGPL (see above) | `third_party/idevicerestore` |
| libimobiledevice, libimobiledevice-glue, libplist, libtatsu, libusbmuxd | LGPL-2.1-or-later | `third_party/` |
| libirecovery | LGPL-2.1 | `third_party/libirecovery` |
| libusb's header | LGPL-2.1-or-later | `third_party/libusb-1.0` |
| jsmn, time64 | MIT | `third_party/libplist/src` |
| libzip | BSD-3-Clause | `third_party/libzip` |
| Mbed TLS | Apache-2.0 or GPL-2.0-or-later | `third_party/mbedtls` |
| glib | LGPL-2.1-or-later | Prebuilt from Husk |
| proxy-libintl | LGPL-2.0-or-later | Prebuilt from Husk |
| libslirp, PCRE2 | BSD-3-Clause | Prebuilt from Husk |
| StikJIT, which iPad builds change with `ci/stikjit-high-address.patch` | MPL-2.0 | `ci/build-stikjit.sh` |
| idevice | MIT | In StikJIT and the pairing library |
| Rust crates in the pairing library and in StikJIT | Listed per crate | `ios/Henge/Resources/legal/LICENSES-*.txt` |

iDream was GPL-2.0-or-later when that code was ported. It changed to GPL-3.0-or-later
on 2026-12-12 and now also asks for credit inside the app, so those terms apply to
anything taken from it since.

### Builds with Omarchy

| Code | License | Where |
| --- | --- | --- |
| MoltenVK, with SPIRV-Cross | Apache-2.0 | Downloaded by `tools/arch/vulkan/deps.sh` |
| cereal, in MoltenVK | BSD-3-Clause | In MoltenVK |
| Mesa, patched | MIT and others | Built by `tools/arch/vulkan/build.sh` |
| wlroots, patched | MIT | Built by `tools/arch/build-wlroots.sh` |
| labwc, patched | GPL-2.0 | Built by `tools/arch/build-labwc.sh` |
| glibc, in the program that starts the display | LGPL-2.1-or-later | `tools/arch/pack-display.sh` |
| Omarchy, as the context of the display fixes | MIT | `tools/arch/omarchy.patch` |

Mesa, wlroots, labwc and glibc run inside the Linux guest as separate programs. They
aren't linked into the app. The app contains labwc's complete source code in
`Omarchy/display/labwc-source.tar.gz`, along with the scripts and patches that build
all the display files.

The Omarchy system is a separate download from
[henge-omarchy](https://github.com/hartlco/henge-omarchy), which has its own license
files.

## Changing the bundled software

`ios/scripts/bundle_licenses.sh` copies the texts into the app and
`ios/Henge/LicenseCatalog.swift` lists them. When you add a library, update both and
the tables above. When you update StikJIT, run `ci/stikjit-notices.py` again. Then
check the result:

```sh
make test-licenses
```

If you share a build, push the commit it was made from first. The GPL requires that
everyone who gets the app can also get its source.

## Not covered

These are Apple's, and none of the licenses above apply to them:

- **macOS**, which henge-ngx downloads from Apple when you install it.
- **The boot ROM**, `AVPBooter.vmapple2.bin`. henge-ngx fetches it on the device, from Apple's
  macOS 14.6.1 restore image, when you install. It isn't in this repository or in the app.

An exported Mac is a copy of that Mac, so its folder contains macOS and the ROM, as does
one made by `tools/export_ios.sh`. Those folders are for your own devices, not for sharing.
