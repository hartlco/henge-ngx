<p align="center">
  <img src="docs/icon.png" width="120" height="120" alt="henge-ngx icon">
</p>

<h1 align="center">henge-ngx</h1>

<p align="center">Run macOS on iPhone and iPad, or an Omarchy Linux desktop on iPad.</p>

<p align="center">
  <a href="#requirements">Requirements</a>
  ·
  <a href="#build-and-install">Build and install</a>
  ·
  <a href="docs/macos.md">macOS guide</a>
  ·
  <a href="docs/omarchy.md">Omarchy guide</a>
  ·
  <a href="docs/README.md">Docs</a>
  ·
  <a href="CHANGELOG.md">Changelog</a>
</p>

<p align="center">
  <a href="LICENSE"><img src="https://img.shields.io/github/license/hartlco/henge-ngx?style=flat-square&color=2E6BFF&labelColor=111111" alt="GPL-2.0-or-later"></a>
</p>

<p align="center">
  <img src="Screenshots/ipad.jpg" width="720" alt="macOS running Discord in the iPad app">
  <br>
  <sub>The iPad layout, captured on a Mac with sample data.</sub>
</p>

henge-ngx runs Apple silicon macOS in its own emulator. It downloads Apple's
restore image and installs macOS directly on your device. iOS gives apps no
hypervisor, so the Mac's code runs through a just-in-time (JIT) translator.
[How it works](docs/architecture.md) covers the design.

This is a fork of [Leviidev's Henge](https://github.com/Leviidev/Henge),
optimized for iPad and tested on an M5 iPad Pro with a Magic Keyboard. I test
mainly on macOS Sequoia, which I use every day. Other macOS versions get less testing.

> [!IMPORTANT]
> **No prebuilt app is available.** You need a Mac with Xcode to
> [build and sign it](#build-and-install) for your own device.

> [!WARNING]
> henge-ngx is experimental. Emulated macOS is slower than a real Mac, and
> iPadOS can close the app when memory runs low. Keep copies of important files
> outside the virtual Mac.

## Features

- **macOS on the device.** Install Ventura, Sonoma, Sequoia, Tahoe or macOS 27.
  Graphics go through Metal, and Safari, Chrome, Firefox, VS Code and Discord run.
- **[Omarchy on iPad](docs/omarchy.md).** A lighter Linux desktop with Hyprland
  on Wayland. It starts with 2 GB of memory and two virtual CPUs.
- **iPad display and input.** Run at the panel's native pixels or with a larger
  desktop. Use touch, a Magic Keyboard, or a Bluetooth keyboard and mouse.
- **[Shared folders](docs/macos.md#shared-folders).** Open folders from Files,
  iCloud Drive or an external drive in Finder.
- **[Menu bar helper](docs/macos.md#henge-ngx-helper).** Sync the clipboard,
  pause the Mac and reduce background work from inside macOS.
- **[Sleep and resume](docs/macos.md#sleep-and-resume).** An idle Mac sleeps to
  save power. A recovery copy lets you resume if iPadOS closes the app.
- **[External displays](docs/macos.md#external-display).** Show the Mac on a
  monitor and use the iPhone or iPad as its trackpad and keyboard.

This fork adds Omarchy, the More Space display mode, shared folders from Files,
the menu bar helper, sleep with a recovery copy, keyboard shortcut mapping,
hardware video encoding and Tailscale reconnection.

<p align="center">
  <img src="tools/omarchy/desktop.jpg" width="720" alt="The Omarchy desktop">
  <br>
  <sub>Omarchy</sub>
</p>

## Requirements

| | |
|---|---|
| **Device** | A14 or M1 chip or newer |
| **System** | iOS or iPadOS 17 or later |
| **JIT** | StikDebug, the built-in StikJIT helper (iOS 26 or later), TrollStore, or a jailbreak |
| **Mac memory** | 1–16 GB. The app suggests 4 GB on an 8 GB device, 6 GB on 12 GB and 8 GB on 16 GB |
| **To build** | A Mac with Xcode 27 or later and an Apple Developer account |

Free storage depends on the system you install. The macOS figures include the
download, which you can delete afterwards.

| System | Free space | Notes |
|---|---|---|
| macOS Sequoia 15.6.1 | about 43 GB | Recommended and most tested |
| macOS Sonoma 14.6.1 | about 43 GB | Smaller download than Sequoia |
| macOS Ventura 13.6 | about 38 GB | Smallest macOS download |
| macOS Tahoe 26.6.2 | about 46 GB | Slow first setup |
| macOS 27.2 | about 52 GB | Slowest |
| Omarchy 4.6.3 | 10 GiB | iPad only |

## Build and install

1. Follow the [build guide](docs/building.md) to build the dependencies and the app.
2. Install it from Xcode, or sideload the resulting `henge-ngx.ipa` with
   SideStore or AltStore. TrollStore uses `henge-ngx.tipa`.
3. Open the app and enable JIT.
4. Open **Install**, choose macOS Sequoia 15.6.1 and keep the app open with the
   device plugged in. For Omarchy, follow [its guide](docs/omarchy.md#first-start).
5. After macOS installs, quit henge-ngx, open it again and tap **Start**.

> [!TIP]
> A coding agent can do the build for you. Open this repository on your Mac and
> ask it to follow `docs/building.md`, use your development team and a unique
> bundle identifier, and verify the signatures of the app and its JIT helper.

## Known limits

- Other apps than those listed above may draw incorrectly.
- Apps open more slowly for the first few minutes after login, while macOS
  finishes its startup work.
- Apple Account sign-in is off by default. An opt-in setting enables it, but
  **Apple may suspend the account you use**. See [Apple Account](docs/macos.md#apple-account).
- Quit and reopen henge-ngx after installing macOS, before you start a Mac.
- iPadOS keeps some keyboard shortcuts for itself, such as Command-Tab.
  You can [map alternatives](docs/macos.md#keyboard-and-mouse).
- Two-finger scrolling can occasionally jump. **Wheel steps**, the default, avoids this.
- On Sonoma, a dynamic wallpaper can stop the screen updating until you open an
  app. On Ventura, the Calendar icon in the Dock has no date.
- macOS Monterey isn't offered because its desktop never appears.

## Documentation

- [macOS guide](docs/macos.md): display, input, shared folders, the helper, sleep and Tailscale
- [Omarchy guide](docs/omarchy.md): setup, shortcuts, graphics and updates
- [Build guide](docs/building.md)
- [How it works](docs/architecture.md)
- [Research notes](docs/README.md#research-notes): measurements and experiments, including a [comparison with Henge 0.3](docs/research/performance-vs-0.3.md)

## Contributing

Bug reports and pull requests are welcome. In an
[issue](https://github.com/hartlco/henge-ngx/issues), include:

- your device and its iOS or iPadOS version
- the guest system and its version
- the commit you built
- the steps that lead to the problem
- `henge.log` from **Settings → Log**, after checking it for anything private

Run `make test` on an Apple silicon Mac before you open a pull request that
changes the engine. For performance changes, follow
[Measuring iPad efficiency](docs/research/ipad-efficiency.md).

## Credits

- [Leviidev](https://github.com/Leviidev) created [Henge](https://github.com/Leviidev/Henge)
  and [Husk](https://github.com/Leviidev/Husk), which provides the JIT and pairing code.
- The [changelog](CHANGELOG.md) credits community contributors, and the git
  history keeps every original author.
- [StikJIT](https://github.com/StikDebug/StikJIT), [QEMU](https://www.qemu.org),
  [libimobiledevice](https://libimobiledevice.org) and
  [Omarchy](https://omarchy.org) make key parts of the project possible.

## License

The source code is licensed under [GPL-2.0-or-later](LICENSE). The app combines it
with code under other licenses, so the app as a whole is covered by GPL-3.0 and
can't go on the App Store. **Settings → Licenses** in the app shows every license
text. See [Licensing](docs/licensing.md) for details.

macOS and the Mac's boot ROM belong to Apple and aren't part of this repository.
The app downloads both from Apple during installation. You're responsible for
following Apple's license terms.

henge-ngx is an independent project. It isn't affiliated with or endorsed by
Apple or Omarchy.
