# Building henge-ngx

You need an Apple silicon Mac with Xcode 27 or later and an Apple Developer
account. A free account works with [fewer entitlements](#sign-with-a-free-account).

## 1. Install the tools

```bash
brew install xcodegen meson ninja pkg-config cmake rustup
export PATH="$(brew --prefix rustup)/bin:$HOME/.cargo/bin:$PATH"
rustup default stable
rustup target add aarch64-apple-ios
```

## 2. Build the libraries from Husk

henge-ngx takes on-device pairing, libslirp and glib from
[Husk](https://github.com/Leviidev/Husk). The build looks for it in
`~/Documents/Coding/Husk`.

```bash
git clone https://github.com/Leviidev/Husk.git ~/Documents/Coding/Husk
cd ~/Documents/Coding/Husk
git checkout afe83d45b31194c4cc9f7b3db7ec2c757db8346e
scripts/fetch_sources.sh
scripts/build_ios.sh libffi glib libslirp
scripts/build_rppairing_ios.sh
```

To keep Husk somewhere else, set both variables in the shell that runs the
remaining steps:

```bash
export HUSK=/path/to/Husk
export IOS_DEPS="$HUSK/build/ios-arm64/sysroot"
```

## 3. Prepare henge-ngx

Run the remaining commands from the root of this repository.

```bash
ios/scripts/fetch_deps.sh
bash ci/build-stikjit.sh ../StikJIT
rm -rf ios/deps/StikJIT.xcframework
ditto ../StikJIT/StikJIT.xcframework ios/deps/StikJIT.xcframework
tools/build_ios_restore.sh
make ios-lib
```

The StikJIT step matters on iPad. The stock version shortens JIT addresses above
`0xfffffffff`, so this builds a [patched copy](../ci/stikjit-high-address.patch)
in `../StikJIT`. That folder must not exist yet. Repeat the two copy commands
whenever you run `fetch_deps.sh` again.

## 4. Include Omarchy (optional)

Without this step you get a macOS-only app. You need Docker with an arm64 Linux
builder.

```bash
bash tools/arch/build.sh
```

This builds the [display support](omarchy.md#building-and-testing) that the app
bundles. The app downloads the Omarchy installer itself when you choose it.

## 5. Install the app

### From Xcode

```bash
cd ios
xcodegen generate
open Henge.xcodeproj
```

1. Select your development team for the **Henge** and **HengeJITHelper** targets.
2. Set `HENGE_BUNDLE_IDENTIFIER` to a unique identifier in the project's build settings.
3. Run the **Henge** scheme on your device.

Running `xcodegen generate` again resets these settings.

### As a package for sideloading

```bash
ios/scripts/package_ipa.sh
```

This writes `~/Desktop/henge-ngx.ipa` for SideStore or AltStore, which sign it
with your certificate. Pass `--trollstore` to write `henge-ngx.tipa` for
TrollStore and TrollStore Lite.

### Sign with a free account

A free account can't sign every entitlement. Use the reduced set:

- **Xcode:** set `HENGE_ENTITLEMENTS` to `Henge/Henge.personal.entitlements` in
  the project's build settings.
- **Package:** run `HENGE_ENTITLEMENTS=Henge/Henge.personal.entitlements ios/scripts/package_ipa.sh`.

If your certificate has the increased memory limit entitlement, keep it. It
gives the app more room for the Mac.

## Build the engine for the Mac

The same engine runs on a Mac as `build/hengevm`, which is useful for
development and testing.

```bash
brew install libslirp libimobiledevice libtatsu libzip
make
make test
```
