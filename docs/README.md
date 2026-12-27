# Documentation

## Guides

- [macOS guide](macos.md): display, input, shared folders, the menu bar helper, sleep and Tailscale
- [Omarchy guide](omarchy.md): setup, shortcuts, graphics, video and updates
- [Build guide](building.md): build, sign and install the app
- [iOS app notes](../ios/README.md): how the app uses the engine
- [Licensing](licensing.md)

## How it works

- [Architecture](architecture.md): the translator, devices, graphics and installer
- [Guest shutdown and restart](guest-shutdown.md)
- [Guest sleep](guest-sleep.md)
- [Video encoding](native-video-encoding.md)
- [Color probe](agents/colorprobe.md): measuring the display path

## Research notes

These notes record experiments, including ones that didn't work out. Each
describes the build and system it was measured on. Later builds may differ.
Test harnesses that aren't in this repository are described but not linked.

**Performance**

- [Measuring iPad efficiency](research/ipad-efficiency.md): the test procedure and what earlier tests ruled out
- [Build 252 compared with Henge 0.3](research/performance-vs-0.3.md)
- [Hot ARM64 loops](research/hot-loops.md)
- [Paired TLB lookups](research/paired-tlb.md)
- [Interrupt delivery on an idle Mac](research/idle-interrupts.md)

**Library calls and image processing**

- [Which library calls are worth moving to iPadOS](research/frameworks.md)
- [Native zlib calls](research/native-library-calls.md)
- [Streaming compression](research/streaming-compression.md)
- [JPEG and channel permutations](research/image-paths.md)
- [Color table lookups](research/jit-gather.md)
- [vImage conversion workloads](research/vimage-convert.md)
- [vImage row conversions](research/vimage-rows.md)

**System Integrity Protection and boot**

- [Boots with SIP disabled](research/sip-off.md)
- [Boot-time SIP and the authenticated root](research/authenticated-root.md)
- [Boot arguments and AMFI](research/amfi-off.md)
