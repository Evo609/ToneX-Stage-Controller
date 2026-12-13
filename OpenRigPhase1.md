# OpenRig Phase 1: Pirate43B / Polar Max V1

This milestone implements an OpenRig ToneX One **controller-role** firmware for the
Waveshare ESP32-S3 4.3B board in the DIY Pirate/Polar Max V1 enclosure. The target
uses the existing `sdkconfig.pirate43B` board, RGB 800x480 display, GT911 touch,
CH422G footswitch inputs, USB host MIDI, LVGL 8.3, 16 MB flash layout, and the
retained GPIO43/44 TRS MIDI UART. It is based on Builty commit `0a9a0fe`
(V2.5.0.2 state).

## Public OpenRig protocol

The controller accepts only the public OpenRig SysEx controller profile:

- USB `1209:A201`
- frame `F0 7D 4E 32 ... F7`
- `HELLO` role 0, `SUBSCRIBE`, state reads, preset selection, supported parameters,
  block enable, and four block parameters
- pedal replies `HELLO_REPLY`, `PRESETS`, `PARAMS`, `BLOCKS`, `BLOCK`, `PRESET`,
  `PARAM`, `TUNER`, and `ERROR`

It does not send `PING`, declare editor role 1, save presets, rename presets,
switch models/categories, send tap-tempo commands, or use private firmware,
capture, looper, or model-selection commands. OpenRig controller edits use the
pedal's normal autosave behavior.

Catalog labels come from the public `tonex-one/nam-a2/docs/sysex-catalog.json`
at OpenRig commit `2f80f2abd657311d6053be460985f0a1cd26b74e`. The generated
catalog source retains the OpenRig MIT copyright and permission notice. Builty
source files retain their existing Apache-2.0 notices.

## Stage controls

- CH422G footswitch 1 short press: previous filled preset.
- CH422G footswitch 2 short press: next filled preset.
- CH422G footswitch 2 long press: toggle tuner.
- Touch next/previous buttons, a full-screen tuner, 14 block enable buttons, and
  each block's four-parameter editor.
- TRS MIDI IN PC selects the configured preset; CC 14-41 maps directly to the
  documented supported OpenRig parameters.

The Stage screen shows preset number/name, bank, all 14 OpenRig block states,
catalog category/model labels, current block parameter values, and tuner status.
The diagnostics panel shows USB state and VID/PID, HELLO state, firmware/features,
last protocol error, last sent/received SysEx, counters, heap, PSRAM, and reset
reason.

## Power warning

**Power the Polar from 9 V only. Do not connect a second USB/VBUS power source.
The Polar USB-C host port supplies VBUS to ToneX One. GPIO43/44 are reserved for
the TRS MIDI/console path; the firmware does not depend on UART debug output.**

## Build artifacts

ESP-IDF v6.0.2 Pirate43B build:

| File | Offset | Size |
|---|---:|---:|
| `bootloader.bin` | `0x0` | 22,976 bytes |
| `partition-table.bin` | `0x8000` | 3,072 bytes |
| `ota_data_initial.bin` | `0xd000` | 8,192 bytes |
| `TonexController.bin` | `0x10000` | 3,114,624 bytes |
| `skins.bin` | `0x4f2000` | existing 16 MB Builty skin image |

The application partition has 2,005,376 bytes (39%) free. The flash layout is the
same rollback-compatible layout documented in `FirmwareUploading.md`.

Generated files are in
`source/build_pirate43B/openrig-phase1/` after the local build/package step.
No device was flashed by the implementation.

## First board-only hardware test

1. Leave the ToneX One disconnected. Hold **Boot**, connect the Waveshare USB-C
   port to the host PC only, then release Boot.
2. Flash the five files in the table using the offsets shown. Do not select
   **Erase** for the normal update.
3. Disconnect USB and power-cycle the Polar from 9 V only. Confirm the 800x480
   OpenRig Stage screen appears without the pedal.
4. Confirm the power warning and `USB disconnected` diagnostics. Open and close
   **Params**, **Diagnostics**, and each block editor without a device connected.
5. With the board still pedal-free, verify touch remains responsive and repeated
   diagnostics/parameter panel navigation does not reset the board. Record heap,
   PSRAM, and reset reason from the diagnostics panel.
6. Power off before changing USB connections.

## Live OpenRig validation

1. Keep OpenRig ToneX One firmware at v1.3.46 or newer. Power the Polar from
   9 V only and connect Polar USB-C to ToneX One USB-C. Do not attach a computer
   or other VBUS source simultaneously.
2. In diagnostics, require `1209:A201`, `HELLO OK`, controller role 0, firmware
   version/features, 16 slots, 14 blocks, and no major-version mismatch.
3. Verify the 16 preset names and active number. Select a preset by touch, then
   verify the pedal's `PARAMS` and `BLOCKS` refresh locally.
4. Toggle every represented block once and back. Confirm pedal state and local
   state match; test an Amp/Cab loaded-state record if applicable.
5. Edit all four values on one supported block, including a three-band EQ block.
   Drag rapidly, stop on an exact value, and verify the final value arrives.
6. Edit each supported pedal parameter that is safe for the rig. In particular,
   test Tuner, Gain/Bass/Mid/Treble, Volume, and output modes only after
   confirming the user's monitoring setup.
7. Short-press footswitch 1 and 2 to move previous/next among filled slots.
   Long-press footswitch 2 for about 0.8 s to toggle tuner. Verify tuner note,
   cents, locked state, the full-screen view, and an off transition.
8. Feed the UART TRS MIDI IN path: a configured-channel PC selects the expected
   zero-based mapped slot; CC 14-41 changes the matching OpenRig parameter.
9. Power-cycle the rig and verify pedal autosave retained the edited values.
   Unplug/replug USB and verify session state resets, HELLO is retried, state is
   reloaded, and subscription keep-alive resumes.
10. Leave the diagnostics panel open while exercising the above. There must be
    no growing protocol/transport error counters, truncated SysEx, overflow, or
    unexpected protocol error codes.

Global pedal-parameter browsing has been intentionally deferred to the follow-on
UX phase. Phase 1 exposes and edits the four public parameters of each block;
the protocol layer still parses/holds all supported global parameter state, and
TRS MIDI CC 14-41 continues to translate into `SET_PARAM`.

## Flash rollback

The normal rollback is to reflash the existing Builty
`V2.5.0.2_PirateMidi_PolarMax` image with the same five offsets in
`FirmwareUploading.md`, without selecting **Erase**, so the current NVS settings
remain available.

Using the packaged files from `source/build_pirate43B/openrig-phase1/`:

```text
cd source\build_pirate43B\openrig-phase1
python -m esptool --chip esp32s3 -b 460800 --before default-reset --after hard-reset write-flash --flash-mode dio --flash-size 16MB --flash-freq 80m 0x0 bootloader.bin 0x8000 partition-table.bin 0xd000 ota_data_initial.bin 0x10000 TonexController.bin 0x4f2000 skins.bin
```

Exact rollback with the checked-in Builty release:

```text
cd Releases\V2.5.0.2\TonexController_V2.5.0.2_PirateMidi_PolarMax
python -m esptool --chip esp32s3 -b 460800 --before default-reset --after hard-reset write-flash --flash-mode dio --flash-size 16MB --flash-freq 80m 0x0 bootloader.bin 0x8000 partition-table.bin 0xd000 ota_data_initial.bin 0x10000 TonexController.bin 0x4f2000 skins.bin
```

Keep offsets unchanged and do not select **Erase** for the normal rollback. If
the original settings are not compatible after rollback, the last-resort Builty
**Erase** flow deletes all NVS and skin data and then requires a full reflash.
