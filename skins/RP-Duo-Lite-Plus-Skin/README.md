# RP Duo Lite+ Android Emulator Skin

This custom Android Emulator skin uses the supplied `device.svg` artwork as its editable vector source. `background_port.png` and `background_land.png` are raster exports used by the Emulator skin. The two PNG backgrounds are currently identical bytes: the same front-view artwork is used for both portrait and landscape layouts.

`compare.png` is a side-by-side comparison render of the skin artwork kept for reference; it is not loaded by the Emulator.

## Display specification

| Display | Physical size | Aspect ratio | Emulator resolution | Density |
| --- | ---: | ---: | ---: | ---: |
| Upper, primary | 5.5 in | 16:9 | 1920 x 1080 | 400 dpi |
| Lower, secondary | 4.2 in | 4:3 | 1280 x 960 | 381 dpi |

The display sizes are matched to the apertures in the supplied vector artwork. Physical sizes and densities are approximations for the concept device.

## Install

1. Copy the `RP-Duo-Lite-Plus-Skin` folder to a stable location.
2. In Android Studio, open **Device Manager** and create or edit an AVD.
3. Select **Additional Settings** (or **Show Advanced Settings**) and set **Skin** to this folder.
4. Start the AVD. The upper screen is the primary display; the lower screen is configured as secondary display 1.

If the Android Emulator version or AVD image does not honor `hw.display1.*` from the skin hardware file, enable multi-display in the AVD configuration or add those values to the AVD's `config.ini`. Emulator multi-display support depends on the selected system image.

The skin artwork shows the device open from the front. It supplies the physical appearance; the Android displays remain independently rendered by the emulator.
