# Changelog

OpenRig Controller for the Waveshare ESP32-S3 4.3B. Versions follow [Semantic Versioning](https://semver.org/).

## [1.1.1] - 2026-12-16

### Added
- Phone panel, Pedal page: "Power and display" shows how often the display had to be switched on again, restarts
  from low voltage and errors on the chip that switches the backlight. The first two are kept after switching off.

### Fixed
- The display could stay dark while everything else worked, when a short dip of the supply voltage reset the chip
  that switches the backlight. It is now checked and set again every second.
- A failed transfer while reading the onboard switches could leave the backlight off until the next reading.

## [1.1.0] - 2026-12-16

### Added
- Stage page: tap Gain, Bass, Mid, Treble or Volume to change it there. A large slider with - and + buttons takes
  the place of the preset name. It closes with another tap on the same value, after 4 seconds without a touch,
  or when the preset changes.
- Release notes in the package.

## [1.0.0] - 2026-12-15

First public release.

### Added
- Interface in English, Polish, German, Spanish, French and Italian, on the touchscreen and in the phone panel.
- Stage view with a large preset number and name, amp picture, tone values and up to 14 effect tiles.
  Tap a tile to switch the effect, hold it for its settings. Swipe for the next or previous preset.
- Presets, Blocks, Tone, Looper and Pedal pages, and a full-screen tuner.
- Assignable amp pictures, one per preset.
- Assignable actions for both footswitches (press and hold) and for program changes 1-16 of a MIDI pedal such as
  the M-Vave Chocolate.
- Choice of the SX1509 inputs that the two footswitches are wired to (phone panel).
- Warning when the input or the output clips.
- Screen lock: touch off, footswitches on.
- Phone panel at `http://tonex.local/openrig`.
- Uploader for Windows and macOS that recognises what is on the board and keeps the settings when it can.

### Changed
- The tuner, the sliders and preset changes redraw only what changes on the screen.

### Fixed
- The "Waiting for the pedal" screen appeared only after the pedal had been connected once.
- Presets could be skipped when a footswitch was pressed quickly.
- The screen could show a preset that the pedal had refused.

## 0.1 - 0.5

Development builds, not published.
