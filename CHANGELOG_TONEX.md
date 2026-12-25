# Changelog

ToneX Stage Controller for the Waveshare ESP32-S3 4.3B, for a ToneX One, ToneX One+ or TONEX Pedal with the original IK
Multimedia firmware.
Versions follow [Semantic Versioning](https://semver.org/).

## [1.1.7] - 2026-12-25

### Added
- TONEX Pedal: 150 presets in banks 00A to 49C, loading progress, its settings written as one block and read back.
- ToneX One+: named on the screen, 20 presets. Uses the driver of TonexOneController; not confirmed on a real pedal.
- SYNC and note divisions for both delays and all five modulations.
- PRE / POST for gate, compressor, modulation, delay and reverb. Units in the effect editor.
- Phone panel: the numbers of the pedal, banks, SYNC, notes and PRE / POST. /stage/state has "pedal", "banks" and "num", in a
  block "post", "sync" and "note", in a knob "t", "u", "lo", "hi" and "d". New commands "o", "y" and "v".

### Changed
- Tempo, tone knobs and levels show the number of the pedal; the values of "params", the commands and MIDI stay 0 to 127.
- The name of the preset has eight sizes and takes the largest that fits.
- "Global Cab Bypass" in place of "Cabinet": ON means bypassed. Tempo says GLOBAL or PRESET. FREQ and EQ FREQ.
- Tap tempo sends whole BPM.

### Fixed
- The two choices of the tempo source were the wrong way round.
- TONEX Pedal: the cab bypass is stored as "cabinet active" and was read the wrong way round (screen, web page, MIDI CC 117).
- "s" and "g" of /stage/set refused presets above 128, and "g" refused 255 (no picture).
- The tempo of the BIG view was cut off; the effect editor flashed the last effect when it opened.

## [1.1.6] - 2026-12-22

### Added
- EQ button on the Tone page: a panel with Bass Freq, Mid Q, Mid Freq, Treble Freq, a Pre/Post button and DEFAULT
  (300 Hz, 0.7, 750 Hz, 1900 Hz, the start values of the parameter table).

### Changed
- The ACTIVE button of the Tone page is gone. A red BYPASSED over the preset name shows only while the pedal is
  bypassed; a tap ends the bypass.

## [1.1.5] - 2026-12-21

### Fixed
- Values changed fast (+ and - in the panel, or a drag) no longer jump back to an older value: for 1.5 s after a
  touch the screen keeps what was set, and the small bar under the panel follows the panel.
- Changes could be lost on the way to the pedal. The queue to the pedal holds 10 messages and dropped the newest
  when full, and a tap back to the old value was taken for "no change". Now a change waits for room in the queue,
  the last value always arrives, and what was asked for is remembered for 1.5 s.

### Changed
- The EQ is no longer a block in the chain or on the Blocks page: the ToneX has no switch for it, and its Bass, Mid
  and Treble are the tone knobs of the Stage and Tone pages. /stage/state does not send the empty place.

## [1.1.4] - 2026-12-21

### Added
- Stage view BIG (choice in the settings, kept in the NVS key "bigview"): a huge preset number, the name of the
  preset in place of the amp, the tempo with the beat dot, the five tone bars. Swipe changes the preset.
- A page for the time without a pedal: USB symbol, "Waiting for the pedal" or "Connecting...", Wi-Fi and
  Bluetooth icons.

### Changed
- The preset change no longer slides or flashes the number and the name (the heaviest drawing of the display).
- The Pedal tab is a cog (the settings page); the names of the other tabs are bigger.

### Fixed
- Without a pedal the number showed "--", which the new big font cannot draw (tall thin lines).

## [1.1.3] - 2026-12-19

### Added
- Wi-Fi state icon beside the Bluetooth one: grey off, white on, green with a phone connected.
- The Wi-Fi switched on or off without a restart (wifi_config_set_enabled): a switch on the Pedal page, both footswitches held 3 s,
  and the command "n 0|1" of /stage/set.

## [1.1.2] - 2026-12-19

### Fixed
- /stage/catalog follows CATALOG.md of the app (version 1): "category" by name as in /stage/state, "model" the id
  of the model parameter or -1, "value" per model, ids 0 to 127, lo/hi/decimals, options. The editor parameters
  have the ids 28 to 121 (TONEX_EDITOR_FIRST) in place of 100 and on.

## [1.1.1] - 2026-12-19

### Added
- GET /stage/catalog: the models of every block and all of their parameters (id, name, type, min, max, real
  range, unit), the ids of the enable, position and model parameters.
- /stage/state carries every parameter of the pedal, ids 100 + the number in tonex_params.h; "p id value" sets them.

## [1.1.0] - 2026-12-19

### Added
- Firmware update over Wi-Fi: POST /stage/ota, written to the other app slot, checked, then started.
- Settings backup and restore: GET /stage/backup, POST /stage/restore (NVS namespaces "storage" and "tonexstage").
- Phone panel: previous and next preset arrows, and a horizontal swipe changes the preset.

### Changed
- Flash layout: two app slots of 4 MB (ota_0, ota_1) and the pictures at 0x810000. Install once with the uploader;
  its Update keeps the settings when the layout of an earlier version differs.
- The access point stays on while a phone is connected and 90 s after the last one left (it stopped at once).

## [1.0.11] - 2026-12-19

### Fixed
- Preset 04 showed only "0": the number label wrapped. It is now clipped, never wrapped, and wider.

### Changed
- Preset change: staggered slide of the number, name and subtitle with a slight overshoot; orange flash.
- The amp picture is 4 px lower; the name 6 px further right.

## [1.0.10] - 2026-12-19

### Changed
- Stage: the preset number is aligned with the name and the tempo line.
- The cab tile is a drawn 2x12 cabinet.
- The amp picture is 10 px lower.

## [1.0.9] - 2026-12-19

### Added
- Stage: the model of each effect under its tile (Plate, Spring 2, Chorus, Tape, VIR Cab, ...).
- Stage: the tempo of the pedal with a beat dot.
- Stage: a preset change slides the number and the name in from its side (150 ms) and flashes the number.
- Phone panel: the last MIDI message received, on the Pedal page.

### Changed
- Stage layout: a large preset number (160 px), the name on two lines, a larger amp without a frame, one row of
  value bars, larger effect tiles with a frame in the colour of the effect when on.

## [1.0.6] - 2026-12-18

### Changed
- The access point of the controller stays on for 3 minutes after start (was 1).
- Phone panel: the global cab setting is shown as "Cab bypass, all presets", as on the settings page.

## [1.0.5] - 2026-12-18

### Changed
- http://tonex.local redirects to the phone panel at /stage; the settings page of TonexOneController is at
  /index.html and linked from the panel.

## [1.0.4] - 2026-12-18

### Changed
- The RGB panel is created from a task on core 1, so its bounce buffer interrupts no longer take time from the
  USB host on core 0 (as Builty/TonexOneController#475 found for the 7B).
- The phone panel is at /stage. The product texts no longer name another project.

## [1.0.3] - 2026-12-18

### Fixed
- The picture memory ran out: a large and a small amp picture were kept for every preset. They are now kept per
  picture, the large one only for the preset shown and its neighbours. This caused the empty amp choice, the
  effect editor without texts, artefacts, a frozen display and restarts.
- Phone panel: it polls again at once after the Back button or when it becomes visible.
- Uploader: a long title is set smaller so that it stays on one line.

## [1.0.2] - 2026-12-18

### Added
- Phone panel, Pedal page: the number of pictures, how many failed to load and why, and the free memory.

### Changed
- A switched off cab is dimmed with colours, not with opacity.

## [1.0.1] - 2026-12-18

### Added
- Block editor: a row of buttons chooses the model of a Mod, Delay, Reverb or Cab block.

### Changed
- Start: the current preset is read first and the names of the other presets after it, so the controller is ready
  after one answer instead of twenty.
- The screen shows a preset change at once, and a second tap goes on from it.

### Fixed
- The Master volume was one tenth of a dB off on the screen.

## [1.0.0] - 2026-12-18

### Added
- A touch controller for the original IK firmware of the ToneX One:
  Stage, Presets, Blocks, Tone and Pedal pages, six languages, lock.
- Stage: amp picture chosen per preset, effects as pictures of equal size in the order of the signal, large slider
  with - and + for Gain, Bass, Mid, Treble and Volume, swipe for the next or previous preset.
- Blocks: Gate, Comp, EQ, Amp, Cab, Mod, Delay and Reverb with their models and settings.
- Tone: Presence and Depth beside the five main values.
- Pedal: input level, master volume, tempo, bypass, cabinet, direct monitoring, shared or preset tempo.
- Footswitches and M-Vave Chocolate assignable to next, previous, bypass, a preset or an effect on or off.
- Phone panel at http://tonex.local/stage with the settings of the IK firmware and the diagnostics of the
  power supply.
- The backlight chip is checked every second.
