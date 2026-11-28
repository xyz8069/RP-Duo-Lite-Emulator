# RP Duo Lite Emulator

RP Duo Lite Emulator is an unofficial custom build of the Android Emulator that provides a standalone emulator implementation for the RP Duo Lite dual-screen shell and gamepad input. It installs separately from the Emulator bundled with Android Studio.

> This project is not affiliated with Google, Android, or the RP Duo Lite vendor. The "RP Duo Lite" name belongs to its respective owner and is used here only to describe the target device. The current prebuilt build targets Apple Silicon Macs (macOS arm64) and is experimental software.

中文文档：[README.md](README.md)

<p align="center">
  <img width="640" alt="RP Duo Lite Emulator concept render" src="docs/images/hero-banner.png"><br>
  <sub>Concept render (AI-generated; screen contents are illustrative, not real captures)</sub>
</p>

## Repository vs. Releases

- **End users** do not need the source tree: download the macOS arm64 prebuilt package from [GitHub Releases](../../releases) and follow [Installation](#installation).
- **This repository** is the full AOSP `external/qemu` source tree (upstream branch emu-master-dev, Emulator baseline 35.6.3 Canary, baseline merge commit `ae9d18d2`) with this project's changes applied on top (about 28 files, concentrated under `android-qemu2-glue/` and `android/`).
- To keep the tree lean, upstream QEMU roms and other git submodules unrelated to this build have been removed (see commit `a5c955ab`).

## Images

<p align="center">
  <img width="400" alt="Device concept render" src="docs/images/device-showcase.png"><br>
  <sub>Device concept render (AI-generated, not a real capture)</sub>
</p>

<p align="center">
  <img width="560" alt="Hinge shoulder buttons concept render" src="docs/images/device-perspective.png"><br>
  <sub>Concept render of the L1/L2/R2/R1 shoulder buttons on the hinge (AI-generated, not a real capture)</sub>
</p>

<p align="center">
  <img width="480" alt="RP Duo Lite dual-screen device skin preview" src="docs/images/device-overview.png"><br>
  <sub>Static skin overview: the screen apertures show placeholder colors (see Known limitations) — this does not mean the second screen is off</sub>
</p>

<p align="center">
  <img width="360" alt="Skin controller layout" src="docs/images/controller-layout.png"><br>
  <sub>Controller layout: D-pad and left stick on the left, ABXY and right stick on the right — all clickable regions on the skin</sub>
</p>

<p align="center">
  <img width="640" alt="Android main display screenshot" src="docs/images/android-main-display.png"><br>
  <sub>Android main display captured on an RP Duo Lite AVD</sub>
</p>

## Features

- Embeds the 1920 x 1080 main display and the 1280 x 960 secondary display into a device skin.
- Click ABXY, D-pad, L1/L2, R1/R2 with the mouse; drag the analog sticks to send axis input, recentering on release.
- Reads compatible USB or Bluetooth gamepads through HID on macOS and forwards button, d-pad and stick input.
- Exposes a dedicated VirtIO gamepad input device to Android (`rp-duo-gamepad-pci`).
- Restores the main display OpenGL context after secondary display drawing, so the main display rendering is unaffected by secondary display drawing.

## Compatibility

- Host: macOS Apple Silicon (arm64)
- System image: Android 15 / API 35, arm64-v8a
- AVD name: RP_duo_lite
- Android SDK: requires Emulator, Platform-Tools, and the API 35 arm64 system image
- GPU: uses the macOS Host GPU by default
- Source baseline: AOSP Android Emulator emu-master-dev branch (35.6.3 Canary)
- Intel Macs, Linux, and Windows are currently unverified

## Skin

The skin is included in the repository at [skins/RP-Duo-Lite-Plus-Skin](skins/RP-Duo-Lite-Plus-Skin). The SVG (`device.svg`) is the editable vector source; the PNGs are the skin backgrounds actually loaded by the Emulator. The directory keeps the historical "Plus" naming and refers to the same device artwork as "RP Duo Lite" elsewhere in the docs.

## Installation

1. Install Android Studio and the Android SDK, and download the Android 15 / API 35 arm64 system image.
2. In Device Manager, create an API 35 arm64 AVD named RP_duo_lite.
3. Add the following to the AVD's config.ini, and point skin.path at the skin directory's absolute path (`RP-Duo-Lite-Emulator` is the example directory name, i.e. the folder name after cloning this repository):

```ini
hw.lcd.width=1920
hw.lcd.height=1080
hw.lcd.density=400
hw.display1.width=1280
hw.display1.height=960
hw.display1.density=381
hw.display1.xOffset=581
hw.display1.yOffset=1631
hw.display1.flag=1739
hw.multi_display_window=yes
skin.dynamic=yes
skin.path=/absolute/path/to/RP-Duo-Lite-Emulator/skins/RP-Duo-Lite-Plus-Skin
```

> The skin's own [hardware.ini](skins/RP-Duo-Lite-Plus-Skin/hardware.ini) only provides conservative defaults; same-name settings in the AVD config.ini override it. Treat the config.ini values in this section as authoritative.

4. Use the macOS arm64 release package from GitHub Releases and keep the libraries and resources inside the Emulator directory intact. Then run the launch script (in the repository at [launcher/Launch RP Duo Lite Emulator.command](launcher/Launch%20RP%20Duo%20Lite%20Emulator.command); in the release package at the top level of `RP Duo Lite Emulator/`):

```sh
"./RP Duo Lite Emulator/Launch RP Duo Lite Emulator.command" -avd RP_duo_lite -no-snapshot
```

The script reads ANDROID_SDK_ROOT, then ANDROID_HOME, and finally falls back to the macOS default SDK path ~/Library/Android/sdk. You can also add the script in Android Studio's External Tools with `-avd RP_duo_lite`.

### Environment variables

| Variable | Purpose | Default |
| --- | --- | --- |
| `RP_DUO_LITE_GPU` | Override GPU mode (e.g. `swiftshader_indirect`) | `host` |
| `RP_DUO_LITE_GAMEPAD` | When set to any non-empty value, expose the VirtIO gamepad device to the guest | enabled by the script |
| `ANDROID_SDK_ROOT` / `ANDROID_HOME` | Android SDK path, probed in this order | `~/Library/Android/sdk` |

The script also exports `ANDROID_EMULATOR_FEATURES=-Vulkan` to pin the Emulator's graphics backend feature flag.

## Gamepad input

The mouse operates the control graphics on the skin: buttons stay highlighted while pressed, and the sticks show their offset while dragged and recenter on release. Physical gamepads are forwarded from macOS HID input to the virtual gamepad device on Android.

HID button indices and axis ranges differ between gamepad models, so the mapping may need per-device adjustment. Games must also support Android Gamepad input themselves. The virtual device has been confirmed to register as GAMEPAD / JOYSTICK on the Android side; an end-to-end verification with the target gamepad is recommended before relying on it.

## Known limitations

- The second display's content cannot yet be captured individually via `adb screencap` or the Emulator screenshot interface; the screen apertures in the documentation images show placeholder colors.
- HID gamepad mapping has not been tested across all devices; some gamepads may require adjusting the button/axis mapping and rebuilding.
- Only Apple Silicon Macs have been verified; Intel Mac, Linux, and Windows need separate physical gamepad input bridges (the current implementation uses macOS IOKit HID).
- The prebuilt package is based on a specific Emulator baseline; upgrading the upstream branch requires re-verification.

## Troubleshooting

- **The launch script reports "Set ANDROID_SDK_ROOT"**: the SDK was not found. Explicitly run `export ANDROID_SDK_ROOT=$HOME/Library/Android/sdk` and retry.
- **The second display does not appear**: confirm `hw.display1.*` and `hw.multi_display_window=yes` are all present in the AVD config.ini and that the system image is API 35 arm64; multi-display support depends on the system image.
- **Rendering glitches or poor performance**: try `RP_DUO_LITE_GPU=swiftshader_indirect` (software rendering) or `RP_DUO_LITE_GPU=angle_indirect` before launching.
- **Using a different AVD**: pass `-avd <name>`; the resolution and secondary display settings in that AVD's config.ini must match.

## Building from source

Source builds require the full AOSP Emulator multi-repository development environment. First follow the [Android Emulator macOS build instructions](android/docs/DARWIN-DEV.md) to install Xcode and dependencies, and place this repository at external/qemu inside the full source tree.

Build inside the repository directory:

```sh
android/rebuild.sh
```

Once configured, use Ninja for incremental builds:

```sh
ninja -C objs-direct emulator
```

This project's physical gamepad support uses macOS IOKit HID; other host platforms need a separately implemented physical gamepad input bridge.

## GitHub Release

Each release ships a standalone macOS arm64 archive containing:

- The complete Emulator runtime (emulator, qemu, lib64, resources and other directories kept intact)
- The launch script (`RP Duo Lite Emulator/Launch RP Duo Lite Emulator.command`)
- `skins/RP-Duo-Lite-Plus-Skin`
- `LICENSE`, `NOTICE.txt`, and `NOTICE.csv` (all three are committed at the repository root)

Do not ship only emulator or qemu-system-aarch64, because they depend on the dynamic libraries, plugins, and resources in the same directory.

Before publishing, verify on a clean Apple Silicon Mac:

- The launch script locates the Android SDK and the API 35 arm64 system image.
- A cold start of the AVD completes, and the Android display manager lists the main and secondary displays.
- Mouse mappings for ABXY, D-pad, shoulder buttons, and sticks work.
- At least one actually connected HID gamepad passes button and stick verification.
- The release package retains all upstream licenses and NOTICE files.

## Contributing

Feedback on compatibility (gamepad model + macOS version + behavior) is welcome via Issues, as are fixes for HID mapping and multi-display behavior. Because the source tree is large, please open an Issue describing the scope of a change before submitting a PR.

## Roadmap

- Configurable HID gamepad mappings (adapt to different gamepads without rebuilding).
- Input bridge implementations for Intel Macs and Linux.
- Research into capturing the secondary display's content.

## Upstream and licensing

This project is based on [AOSP platform/external/qemu](https://android.googlesource.com/platform/external/qemu/) and includes upstream code and dependencies from the Android Emulator and QEMU. Components carry different licenses:

- Upstream code: the Android Emulator parts are Apache License 2.0; the QEMU parts are GPLv2 (see the root [LICENSE](LICENSE), [NOTICE](NOTICE), and the [LICENSES/](LICENSES) directory).
- Code added or modified by this project (VirtIO gamepad device, macOS HID forwarding, skin, launch script) is likewise provided under Apache License 2.0.
- The third-party component inventory for the prebuilt runtime is in [NOTICE.txt](NOTICE.txt) and [NOTICE.csv](NOTICE.csv). Retain the corresponding LICENSE and NOTICE files when redistributing source or binaries.

- [Android Emulator documentation](https://developer.android.com/studio/run/emulator)
- [macOS Emulator build guide](android/docs/DARWIN-DEV.md)
