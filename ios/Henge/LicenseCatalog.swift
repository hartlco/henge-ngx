import Foundation

/// The software in the app and the license texts it ships, for Settings → Licenses.
/// ios/scripts/bundle_licenses.sh and tools/omarchy/bundle.sh put the files in place.
/// docs/licensing.md explains how the licenses fit together.
enum LicenseCatalog {
    struct Entry: Hashable, Identifiable {
        let name: String
        let license: String
        /// The license text, relative to the app's resources.
        let file: String
        let link: String
        /// What it's for, or what a reader needs to know about this copy.
        let note: String
        var id: String { name }
    }

    struct Group: Identifiable {
        let title: String
        let entries: [Entry]
        var id: String { title }
    }

    static let source = "https://github.com/hartlco/henge-ngx"
    static let upstream = "https://github.com/Leviidev/Henge"

    static let own = Group(title: "henge-ngx", entries: [
        Entry(name: "GNU General Public License 2.0", license: "The source code, this version or any later one",
              file: "Licenses/GPL-2.0.txt", link: source,
              note: "Covers the source code of henge-ngx. You can also use any later version of the license."),
        Entry(name: "GNU General Public License 3.0", license: "The app as a whole",
              file: "Licenses/GPL-3.0.txt", link: source,
              note: "Covers the app as a whole, because some of the software in it can't be combined under version 2."),
    ])

    private static let engine = Group(title: "Emulator", entries: [
        Entry(name: "glib", license: "LGPL-2.1-or-later", file: "Licenses/LGPL-2.1.txt",
              link: "https://gitlab.gnome.org/GNOME/glib", note: "Used by libslirp."),
        Entry(name: "libslirp", license: "BSD-3-Clause", file: "Licenses/LICENSE-libslirp.txt",
              link: "https://gitlab.freedesktop.org/slirp/libslirp", note: "The virtual machine's network. Built with Husk's patch."),
        Entry(name: "PCRE2", license: "BSD-3-Clause", file: "Licenses/LICENSE-pcre2.txt",
              link: "https://github.com/PCRE2Project/pcre2", note: "Used by glib."),
        Entry(name: "proxy-libintl", license: "LGPL-2.0-or-later", file: "Licenses/LGPL-2.1.txt",
              link: "https://github.com/frida/proxy-libintl", note: "Used by glib. Copyright © 2008 Tor Lillqvist."),
    ])

    private static let installer = Group(title: "macOS Installer", entries: [
        Entry(name: "idevicerestore", license: "LGPL-3.0", file: "Licenses/LGPL-3.0.txt",
              link: "https://github.com/libimobiledevice/idevicerestore",
              note: "Its source files allow version 2.1 or any later version."),
        Entry(name: "jsmn and time64", license: "MIT", file: "Licenses/LICENSE-jsmn-time64-MIT.txt",
              link: "https://github.com/libimobiledevice/libplist", note: "Part of libplist."),
        Entry(name: "libimobiledevice", license: "LGPL-2.1-or-later", file: "Licenses/LGPL-2.1.txt",
              link: "https://github.com/libimobiledevice/libimobiledevice", note: "Talks to the virtual Mac during a restore."),
        Entry(name: "libimobiledevice-glue", license: "LGPL-2.1-or-later", file: "Licenses/LGPL-2.1.txt",
              link: "https://github.com/libimobiledevice/libimobiledevice-glue", note: "Shared code of the libimobiledevice projects."),
        Entry(name: "libirecovery", license: "LGPL-2.1", file: "Licenses/LGPL-2.1.txt",
              link: "https://github.com/libimobiledevice/libirecovery", note: "Talks to the virtual Mac's recovery mode."),
        Entry(name: "libplist", license: "LGPL-2.1-or-later", file: "Licenses/LGPL-2.1.txt",
              link: "https://github.com/libimobiledevice/libplist", note: "Reads and writes property lists."),
        Entry(name: "libtatsu", license: "LGPL-2.1-or-later", file: "Licenses/LGPL-2.1.txt",
              link: "https://github.com/libimobiledevice/libtatsu", note: "Asks Apple to sign an install."),
        Entry(name: "libusb", license: "LGPL-2.1-or-later", file: "Licenses/LGPL-2.1.txt",
              link: "https://libusb.info", note: "Only its interface. henge-ngx has its own implementation."),
        Entry(name: "libusbmuxd", license: "LGPL-2.1-or-later", file: "Licenses/LGPL-2.1.txt",
              link: "https://github.com/libimobiledevice/libusbmuxd", note: "Connects to usbmuxd."),
        Entry(name: "libzip", license: "BSD-3-Clause", file: "Licenses/libzip.txt",
              link: "https://libzip.org", note: "Reads Apple's restore images."),
        Entry(name: "Mbed TLS", license: "Apache-2.0 or GPL-2.0-or-later", file: "Licenses/mbedtls.txt",
              link: "https://github.com/Mbed-TLS/mbedtls", note: "Used by libimobiledevice."),
        Entry(name: "usbmuxd", license: "GPL-2.0 or GPL-3.0", file: "Licenses/GPL-3.0.txt",
              link: "https://github.com/libimobiledevice/usbmuxd", note: "Carries the connection to the virtual Mac."),
    ])

    private static let jit = Group(title: "JIT and Pairing", entries: [
        Entry(name: "Husk", license: "GPL-2.0-or-later", file: "Licenses/GPL-2.0.txt",
              link: "https://github.com/Leviidev/Husk", note: "The JIT setup, its helper and pairing on the device."),
        Entry(name: "idevice", license: "MIT", file: "Licenses/LICENSE-idevice-MIT.txt",
              link: "https://github.com/jkcoxson/idevice", note: "Used by StikJIT and for pairing."),
        Entry(name: "Pairing library's Rust crates", license: "Listed per crate", file: "Licenses/LICENSES-rppairing-crates.txt",
              link: "https://github.com/Leviidev/Husk", note: "Every crate in the pairing library."),
        Entry(name: "QEMU", license: "LGPL-2.1-or-later", file: "Licenses/LGPL-2.1.txt",
              link: "https://www.qemu.org", note: "One header for JIT memory. Copyright © 2020 osy."),
        Entry(name: "shadPS4 and AetherPS4", license: "GPL-2.0-or-later", file: "Licenses/GPL-2.0.txt",
              link: "https://github.com/shadps4-emu/shadPS4", note: "The JIT memory allocator is based on theirs."),
        Entry(name: "StikJIT", license: "MPL-2.0", file: "Licenses/LICENSE-StikJIT-MPL-2.0.txt",
              link: "https://github.com/StikDebug/StikJIT",
              note: "Version 1.9.0. Builds for iPad change it with ci/stikjit-high-address.patch, which is in the henge-ngx source code."),
        Entry(name: "StikJIT's Rust crates", license: "Listed per crate", file: "Licenses/LICENSES-stikjit-crates.txt",
              link: "https://github.com/StikDebug/StikJIT", note: "Every crate in StikJIT's idevice library."),
    ])

    private static let omarchy = Group(title: "Omarchy", entries: [
        Entry(name: "cereal", license: "BSD-3-Clause", file: "Licenses/LICENSE-cereal.txt",
              link: "https://github.com/USCiLab/cereal", note: "Part of MoltenVK."),
        Entry(name: "glibc", license: "LGPL-2.1-or-later", file: "Licenses/LGPL-2.1.txt",
              link: "https://www.gnu.org/software/libc/", note: "Linked into the program that starts the display."),
        Entry(name: "labwc", license: "GPL-2.0", file: "Omarchy/display/labwc.LICENSE",
              link: "https://github.com/labwc/labwc",
              note: "The recovery desktop, changed for henge-ngx. The app contains its complete source code in Omarchy/display/labwc-source.tar.gz."),
        Entry(name: "Mesa", license: "MIT and others", file: "Omarchy/display/mesa.LICENSE",
              link: "https://www.mesa3d.org", note: "OpenGL for Linux apps, changed for henge-ngx."),
        Entry(name: "MoltenVK", license: "Apache-2.0", file: moltenVK,
              link: "https://github.com/KhronosGroup/MoltenVK", note: "Runs Linux graphics on Metal."),
        Entry(name: "Omarchy", license: "MIT", file: "Licenses/LICENSE-Omarchy-MIT.txt",
              link: "https://omarchy.org", note: "The app contains display fixes for it. The Linux system itself is a separate download."),
        Entry(name: "SPIRV-Cross", license: "Apache-2.0", file: moltenVK,
              link: "https://github.com/KhronosGroup/SPIRV-Cross", note: "Part of MoltenVK."),
        Entry(name: "wlroots", license: "MIT", file: "Omarchy/display/wlroots.LICENSE",
              link: "https://gitlab.freedesktop.org/wlroots/wlroots", note: "The recovery desktop's display library, changed for henge-ngx."),
    ])
    private static let moltenVK = "Omarchy/MoltenVK-LICENSE.txt"

    /// Everything in the app at `resources`. A Mac-only build has no Omarchy files and no MoltenVK.
    static func groups(in resources: URL) -> [Group] {
        let hasOmarchy = FileManager.default.fileExists(atPath: resources.appendingPathComponent(moltenVK).path)
        return [engine, installer, jit] + (hasOmarchy ? [omarchy] : [])
    }
}
