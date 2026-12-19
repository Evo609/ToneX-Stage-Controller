# OpenRig Controller (the other edition in this repository)

A touchscreen controller for the IK Multimedia ToneX One running the
[OpenRig](https://github.com/askitcommv-bit/openrig-tonex-one) firmware. It runs on the
Waveshare ESP32-S3 4.3B, takes two footswitches and can also be driven by an M-Vave Chocolate over Bluetooth.

![Stage page](docs/controller/stage.png)

Current version: **1.1.1**. See the [release notes](RELEASE_NOTES.md) and the [changelog](CHANGELOG.md).

> This firmware talks only to a ToneX One with OpenRig on it. For a pedal with the original IK Multimedia
> firmware use the **ToneX Stage Controller** edition below, or
> [Builty's TonexOneController](https://github.com/Builty/TonexOneController).

## Features

- **Stage page** readable from standing height: preset number and name, amp picture, tone values, and a tile for
  every effect in use. Tap a tile to switch the effect, hold it for its settings, swipe to change the preset.
- **Presets, Blocks, Tone, Looper and Pedal pages**, and a full-screen **tuner**.
- **Buttons you assign yourself**: press and hold for both footswitches, and 16 program changes from a MIDI pedal.
  Actions: any preset, previous, next, tuner, bypass, freeze, looper, or one effect on and off.
- **Amp pictures**, one per preset.
- **Screen lock** for the stage: touch is off, footswitches still work.
- **Clip warning** for the input and the output.
- **Phone panel** over Wi-Fi with the same settings.
- **Six languages**: English, Polish, German, Spanish, French, Italian.

| | |
|---|---|
| ![Presets](docs/controller/presets.png) | ![Blocks](docs/controller/blocks.png) |
| ![Tone](docs/controller/tone.png) | ![Looper](docs/controller/looper.png) |
| ![Pedal](docs/controller/pedal.png) | ![Tuner](docs/controller/tuner.png) |
| ![Effect settings](docs/controller/effect.png) | ![Buttons](docs/controller/buttons.png) |
| ![Tone slider on the Stage page](docs/controller/stage-slider.png) | ![Language](docs/controller/language.png) |

The pictures are drawn by the firmware's own interface code on a computer, with sample presets.

## Hardware

| Part | Notes |
|---|---|
| Waveshare ESP32-S3-Touch-LCD-4.3B | The **B** version, 16 MB flash, 8 MB PSRAM |
| IK Multimedia ToneX One with OpenRig | Connected to the USB-C port of the board |
| Two momentary footswitches | Optional, through an SX1509 expander board |
| M-Vave Chocolate | Optional, connects over Bluetooth by itself |

Wiring, power supply and the SX1509 address: [HardwarePlatform_Waveshare4.3B.md](HardwarePlatform_Waveshare4.3B.md).
The switches go to SX1509 inputs 0 (left) and 1 (right). Other inputs can be chosen in the phone panel.

## Install

Download the package for your computer from the releases page and unpack it.

1. Start **OpenRig Controller Uploader**. It works without the internet and has the firmware inside.
2. Hold **BOOT** on the board, plug its USB cable into the computer, release **BOOT**. The screen stays dark.
3. Click **Connect**. The uploader checks the board and highlights the right choice:
   **Update** keeps your settings, **Full install** erases them.
4. After "Done!" unplug the cable and start the controller as usual.

![Uploader](docs/controller/uploader.png)

The programs are not signed by a registered publisher. On Windows choose *More info*, *Run anyway*.
On macOS open *System Settings*, *Privacy & Security* and choose *Open Anyway*.

<details>
<summary>Without the uploader</summary>

The `firmware` folder of the package holds two files for esptool or any other ESP32 flashing tool. Use one of them:

| File | Address | Settings |
|---|---|---|
| `openrig-controller-ws43b-v1.1.1-full.bin` | `0x0` | erased |
| `openrig-controller-ws43b-v1.1.1-update-0x10000.bin` | `0x10000` | kept; only over an earlier version of this firmware |

```text
python -m esptool --chip esp32s3 write-flash 0x0 openrig-controller-ws43b-v1.1.1-full.bin
```
</details>

To go back to another firmware, install that firmware's full image in the same BOOT mode.

## Use

| Do this | To |
|---|---|
| Press the left or right footswitch | Previous or next preset |
| Hold the right footswitch | Open the tuner |
| Swipe the Stage page | Previous or next preset |
| Tap a tone value (Gain, Bass, Mid, Treble, Volume) | Open its large slider. Tap it again to close |
| Tap / hold an effect tile | Switch it / open its settings |
| Hold the amp picture on the Stage page | Choose another picture |
| Touch the padlock | Lock or unlock the screen |
| Pedal page, Buttons | Change what the footswitches and the Chocolate do |
| Pedal page, Language | Change the language |

**Phone panel:** within a minute of starting the controller join the Wi-Fi network `TonexConfig` (password
`12345678`) and open <http://tonex.local/openrig>. The password is the same on every controller, so change it or
turn Wi-Fi off in the controller settings if that matters where you play.

## Build

ESP-IDF 6.0.2:

```text
cd source
idf.py -B build -DSDKCONFIG=build/sdkconfig "-DSDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.ws43B_openrig" set-target esp32s3 build
```

Uploader and release packages (Node.js 22 or newer, Python 3 with `esptool` and `pillow`):

```text
cd uploader && npm ci && (cd desk && npm ci) && cd ..
python3 uploader/build.py windows
python3 uploader/build.py macos
```

The macOS app needs at least an ad-hoc signature, otherwise macOS refuses to open it. On a Mac the script makes one with
`codesign`. Elsewhere set `RCODESIGN` to the `rcodesign` program of
[apple-codesign](https://github.com/indygreg/apple-platform-rs).

| Where | What |
|---|---|
| `source/main/openrig_ui.c` | Touchscreen pages |
| `source/main/openrig_lang.c` | Texts in six languages |
| `source/main/openrig_session.c`, `openrig_protocol.c`, `openrig_usb.c` | Connection with the pedal |
| `source/main/openrig_buttons.c` | Button actions |
| `source/main/openrig_skins.c` | Amp pictures and saved settings |
| `source/main/openrig_web.c`, `web/openrig.html` | Phone panel |
| `uploader/` | Uploader for Windows and macOS |

## Credits

- [Greg Smith (Builty)](https://github.com/Builty/TonexOneController): the original TonexOneController, its board
  support and the amp pictures. His README: [README-Builty.md](README-Builty.md).
- [buzzyc](https://github.com/buzzyc/TonexOneController-OpenRig): the OpenRig port this project started from.
  Its README: [README-buzzyc.md](README-buzzyc.md).
- [OpenRig](https://github.com/askitcommv-bit/openrig-tonex-one): the pedal firmware and its public protocol.
  The catalog labels are used under the MIT licence.
- [LVGL](https://lvgl.io), [esptool-js](https://github.com/espressif/esptool-js), [Electron](https://www.electronjs.org),
  Montserrat font.

## Licence

[Apache License 2.0](LICENSE). Files from the original projects keep their notices.

Independent project, not affiliated with or endorsed by IK Multimedia, Waveshare, M-Vave or OpenRig.
TONEX is a trademark of IK Multimedia.

## ToneX Stage Controller: the edition for the original IK firmware

The same touch interface for a ToneX One with the original IK Multimedia firmware, built from the same source with
`sdkconfig.ws43B_tonex`. Current version: **1.0.0**, see its [release notes](RELEASE_NOTES_TONEX.md) and
[changelog](CHANGELOG_TONEX.md).

| | |
|---|---|
| ![Stage](docs/tonex-stage/stage.png) | ![Blocks](docs/tonex-stage/blocks.png) |
| ![Tone](docs/tonex-stage/tone.png) | ![Pedal](docs/tonex-stage/pedal.png) |

The IK firmware has no tuner, looper or freeze and does not report the names of the tone models.

    idf.py -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.ws43B_tonex" build
    EDITION=tonex BUILD=source/build python3 uploader/build.py windows macos

