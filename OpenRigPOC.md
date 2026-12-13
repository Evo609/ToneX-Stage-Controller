# OpenRig proof of concept: Pirate43B / Polar Max V1

Minimal OpenRig ToneX One **controller-role** firmware for the Waveshare ESP32-S3
4.3B board in the DIY Pirate/Polar Max V1 enclosure, based on Builty commit
`0a9a0fe` (V2.5.0.2). It intentionally does only four things:

1. Show the current preset number and name.
2. FS1 (left) = previous filled preset, FS2 (right) = next filled preset.
3. Hold FS2 for 3 seconds = tuner on/off, shown full screen.
4. A clean single screen; nothing else.

Blocks, parameter editing, diagnostics, and TRS MIDI control of the pedal are
removed from this baseline. The previous full Phase 1 source is preserved at git
tag `openrig-snapshot-pre-poc`.

## Controls

| Action | Result |
|---|---|
| FS1 short press | Previous filled preset (fires after ~30 ms, no release needed) |
| FS2 short press | Next filled preset (fires on release) |
| FS2 held 3 s | Toggle tuner |
| Either FS, or tap screen, while tuner is open | Close tuner (no preset change) |
| Both switches together | Ignored |

## USB traffic

Per the public OpenRig protocol v1, `PRESET`, `PARAMS` and `BLOCKS` are pushed by
the pedal on its own preset changes without any subscription; `SUBSCRIBE` and its
2-second keep-alive only matter for streams such as the tuner. The controller
therefore sends only:

| When | Sent |
|---|---|
| USB connect, until the pedal replies | `HELLO` role 0, streams 0 (retried every 1 s) |
| Once after a compatible `HELLO_REPLY` | `PRESETS_GET` (names and filled slots) |
| Each footswitch preset step | `SELECT_PRESET` |
| Tuner on/off | `SET_PARAM 30` and `SUBSCRIBE` |
| Only while the tuner is open | `SUBSCRIBE` keep-alive every 1.5 s |

Nothing received from the pedal causes a request, except that a tuner turned on or
off on the pedal itself is mirrored with one `SUBSCRIBE`. Requests queued by the
Builty control task, Wi-Fi config, or the TRS MIDI input are discarded while an
OpenRig pedal is connected. It never sends `PING`, editor role 1, or any private
command.

The previous build re-requested `PRESETS`, `BLOCKS` and `PARAMS` after **every**
received message while the tuner stream was always subscribed, producing a
continuous request/reply storm. TRS MIDI Program Change input was also forwarded
as `SELECT_PRESET`. Both paths are removed here.

## Power warning

**Power the Polar from 9 V only. Do not connect a second USB/VBUS power source.
The Polar USB-C host port supplies VBUS to the ToneX One.**

## Build

ESP-IDF v6.0.2, `sdkconfig.pirate43B`, build directory `C:\t\p43` (a short path
avoids a Windows command-length failure). Host tests:

```text
gcc -std=c11 -Wall -Wextra -o session_test tests/openrig_session_test.c source/main/openrig_session.c source/main/openrig_protocol.c
gcc -std=c11 -Wall -Wextra -o protocol_test tests/openrig_protocol_test.c source/main/openrig_protocol.c source/main/openrig_catalog.c
```

Each flashed application is archived under
`source/build_pirate43B/openrig-poc-<commit>/` with a `SHA256SUMS.txt`; never
overwrite an archived build.

## Flashing (application only)

The bootloader, partition table, OTA data and skins are unchanged from the
existing Builty `V2.5.0.2_PirateMidi_PolarMax` layout in `FirmwareUploading.md`,
so only the application needs writing:

```text
python -m esptool --chip esp32s3 -b 460800 --before default-reset --after hard-reset write-flash --flash-mode dio --flash-size 16MB --flash-freq 80m 0x10000 TonexController.bin
```

## Validation checklist

1. Power from 9 V only, ToneX One connected. The screen shows `OpenRig x.y.z
   connected`, the preset number, and its name.
2. The ToneX One LED shows a steady preset colour; no flashing.
3. FS1 / FS2 step previous / next through filled presets, 10 presses each.
4. Press the ToneX One's own footswitch: the pedal changes preset and stays there;
   the screen follows.
5. Hold FS2 for 3 s: full-screen tuner. Close it with either footswitch or a tap.

## Rollback to stock Builty

```text
cd Releases\V2.5.0.2\TonexController_V2.5.0.2_PirateMidi_PolarMax
python -m esptool --chip esp32s3 -b 460800 --before default-reset --after hard-reset write-flash --flash-mode dio --flash-size 16MB --flash-freq 80m 0x0 bootloader.bin 0x8000 partition-table.bin 0xd000 ota_data_initial.bin 0x10000 TonexController.bin 0x4f2000 skins.bin
```

Stock application SHA-256:
`9EEDB1E3B15ABA5883E5FC79E945C531588752A926D60C2AA6C9A8F1D36462AC`. Do not select
**Erase** for a normal rollback.

## Attribution

Builty source files retain their Apache-2.0 notices. `openrig_catalog.c` retains
the OpenRig MIT notice for catalog labels taken from the public
`sysex-catalog.json` (OpenRig commit `2f80f2abd657311d6053be460985f0a1cd26b74e`).
