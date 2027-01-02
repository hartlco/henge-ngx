# Using macOS in henge-ngx

This guide covers a virtual Mac on iPhone and iPad. For Linux, see
[Omarchy on iPad](omarchy.md).

The first tab is called **Machines** when your build includes Omarchy and
**Macs** when it doesn't. This guide uses **Machines**.

- [Display](#display)
- [Microphone](#microphone)
- [Touch](#touch)
- [Keyboard and mouse](#keyboard-and-mouse)
- [External display](#external-display)
- [Shared folders](#shared-folders)
- [henge-ngx Helper](#henge-ngx-helper)
- [Sleep and resume](#sleep-and-resume)
- [Performance settings](#performance-settings)
- [Apple Account](#apple-account)
- [Reconnect Tailscale after JIT](#reconnect-tailscale-after-jit)

## Display

Shut down macOS, tap your Mac in **Machines** and open **Screen → Resolution**.
On iPad you can choose from these modes:

| Mode | Result |
|---|---|
| **Retina** | Uses the panel's native pixels |
| **More Space** | A 1408-point-wide desktop at 2×, with smaller text |
| **Fit this iPad** | Matches the shape of the screen with fewer pixels than Retina |
| **Performance** | About 30% fewer pixels than Fit this iPad |
| **16:9** | A widescreen desktop |

On an 11-inch iPad Pro with a 2420 × 1668 panel, More Space gives you 1408 × 970
points rendered at 2816 × 1940. Scaling that to the panel can soften fine
details. The modes work independently of iPadOS Display Zoom.

## Microphone

Leave **Mac audio output** enabled in the machine settings. If you resumed
a Mac saved before microphone support was available, shut down macOS and
start it again so the sound driver can discover the input.

1. Open **Details → Microphone → Share microphone with Mac**. On iPad
   you can also tap the crossed-out microphone in the session controls.
2. Allow microphone access when iOS or iPadOS asks. An app in macOS may
   also ask for microphone permission.
3. In macOS, open **System Settings → Sound → Input**, select
   **Microphone** and check the input level.

The switch starts off. With it off, macOS receives silence even when an
app opens the virtual input. With it on, henge-ngx starts the physical
microphone when the Mac requests audio. The mic icon turns orange during
capture. Sound settings can keep the input open while showing its meter.

Tap the mic again to mute it. Sharing also turns off when you leave the
session, put the app in the background, or pause or sleep the Mac. Use
headphones if the speaker sound feeds back into the mic.

## Touch

The screen acts as a Magic Trackpad 2, so macOS handles the gestures itself. Use
two fingers to scroll and three-finger swipes for Spaces and Mission Control. A
quick tap clicks, and a two-finger tap right-clicks. Tap, then hold to drag.

On iPhone, the volume buttons can act as mouse buttons. Choose this in
**Settings → Trackpad**. Up clicks, down right-clicks, and holding a button drags.

Esc, Tab, Control, Option and Command sit above the on-screen keyboard. Tap with
four fingers to bring back the session controls after you hide them.

## Keyboard and mouse

On iPad, a Magic Keyboard or a Bluetooth keyboard and mouse control the Mac
directly.

**Settings → Keyboard** has optional replacements for shortcuts that iPadOS
keeps. They use Control or Option in place of Command:

- Tab to switch Mac apps
- Q to quit the current Mac app
- Space for Spotlight

**Settings → Mouse and Trackpad → Hardware scrolling** offers **Wheel steps**,
the default, and two-finger scrolling. Two-finger scrolling can occasionally jump.

## External display

Start a Mac, then connect a display with a USB-C video cable or a USB-C/HDMI
dock. The monitor shows the Mac, and the iPhone or iPad keeps the trackpad and
keyboard controls. Disconnect it to bring the picture back. The Mac keeps its
resolution.

Outside a Mac session the display mirrors the device. USB-C video was tested on
an iPhone 17 Pro with iOS 27. iOS 17–26 use an older system interface that
hasn't been tested on hardware.

## Shared folders

In Finder, open **Locations → My Shared Files**. It shows the contents of
**Files → On My iPad → henge-ngx → Shared** and works before you install the
helper.

To share another folder while the Mac is running:

1. Open **Details → Shared Folders** in henge-ngx.
2. Tap **Share a Folder from Files**.
3. Pick a folder on your device, in iCloud Drive, or on a connected drive or SD card.

The folder appears inside **My Shared Files**. **Changes you make in macOS
change the original files.** henge-ngx remembers these folders between sessions.
After you reconnect a drive, open **Details** again. To stop sharing a folder,
swipe left on it there.

On macOS Sequoia, shared files keep their original creation dates when the
source provides them. An app that copies a file may give the copy a new date.

Omarchy sees only the default **Shared** folder.

## henge-ngx Helper

The helper is a menu bar app inside the Mac. Install it once per Mac:

1. In macOS, select the U.S. keyboard layout and open Terminal.
2. In henge-ngx, open **Details → henge-ngx Helper** and tap **Type the Set Up
   Command**. If you have the older clipboard helper, tap **Type the Update
   Command** instead.
3. Press Return in Terminal and choose **Allow** when macOS asks for local
   network access.

It updates automatically with henge-ngx. From its menu you can:

- **Open Shared Folder** to jump to your files. The helper also links `~/Henge`
  to **My Shared Files** when that path is free.
- **Sync Clipboard with iPad** to share text, links and images. To paste
  something you copied on the iPad, also turn on **Send iPad Copies to the Mac**
  in **Details**.
- **Pause Mac…** and show or hide the floating controls.
- Turn on **Lighter macOS** to reduce animations.
- Turn on **Quiet Mac** to stop automatic macOS and App Store downloads.
- Check the device's battery and temperature.

With System Integrity Protection (SIP) off, the helper can also turn off macOS
background services. SIP protects system files from tampering, so leave it on
unless you accept that risk. See
[Boots with SIP disabled](research/sip-off.md#what-it-unblocks).

## Sleep and resume

- **Pause** saves the whole Mac to storage. Use it before you leave important
  work, and wait for it to finish.
- **Resume where you left off** in **Settings → Instant Resume** saves the Mac
  when you switch apps.
- **Sleep** starts after five minutes without input on battery. The helper first
  checks whether an app needs the Mac awake. Change this in **Settings → Sleep**.

When macOS sleeps, henge-ngx also saves a recovery copy. Once that finishes, you
can resume even if iPadOS closes the app. [Guest sleep](guest-sleep.md) has the
technical details.

## Performance settings

**Settings → Performance** controls the refresh rate, disk writes, translator
options and code cache. The defaults suit most uses.

- A lower refresh rate leaves more processing power for apps.
- A larger code cache takes memory away from the Mac.
- More memory isn't always faster. If iPadOS closes the app, give the Mac less.

## Apple Account

By default you can't sign in to iCloud or the App Store inside the Mac, because
Apple's account services refuse virtual machines.

An opt-in setting in your Mac's settings, **Apple Account → Sign in to iCloud
inside this Mac**, makes the Mac answer those services as a real one. It works
only with the exact macOS 15.6.1, 26.6.2 and 27.2 builds that the app installs.

> [!WARNING]
> Apple may treat this as a breach of its terms and suspend or permanently
> disable the account. Don't use an account you can't afford to lose.

## Reconnect Tailscale after JIT

The built-in StikJIT helper uses LocalDevVPN, which disconnects Tailscale.
henge-ngx can reconnect it for you.

1. In Shortcuts, create a shortcut named **Henge Tailscale** with one action,
   **Tailscale → Connect**.
2. In henge-ngx, turn on **Settings → JIT → Reconnect Tailscale after JIT**.

After JIT starts, henge-ngx briefly opens Shortcuts and returns. It does this
only if Tailscale was connected when henge-ngx opened LocalDevVPN. If you
connect LocalDevVPN yourself first, there is no connection to restore.
