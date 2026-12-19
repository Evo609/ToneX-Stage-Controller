# Changelog

ToneX Stage Controller for the Waveshare ESP32-S3 LCD 1.69 in landscape, for a ToneX One with the original IK
Multimedia firmware. Versions follow the ToneX Stage Controller for the 4.3B, built from the same source.

## [1.1.3] - 2026-12-19

### Added
- Wi-Fi state icon beside the Bluetooth one: grey off, white on, green with a phone connected.
- The Wi-Fi switched on or off without a restart (wifi_config_set_enabled): both footswitches held 3 s,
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

### Changed (from the 4.3B 1.1.0)
- The access point stays on while a phone is connected and 90 s after the last one left.
- Settings backup and restore endpoints; panel arrows and swipe. No OTA: the 8 MB layout has one app slot.

## [1.0.8] - 2026-12-18

### Added
- Phone panel: the last MIDI message received, with its channel and the channel the controller listens on.

## [1.0.7] - 2026-12-18

### Fixed
- The settings were saved but never read at start on the small display: the screen now loads them.
- The onboard switches were the other way round from the 4.3B: the second input is now the left switch.
  The settings use a new key, so the reversed ones saved by 1.0.6 are not read.

## [1.0.6] - 2026-12-18

### Changed
- The access point of the controller stays on for 3 minutes after start (was 1).
- Phone panel: the global cab setting is shown as "Cab bypass, all presets", as on the settings page.
- The two onboard switches have the assignable actions of the 4.3B (press and hold); the effect switches of the
  settings page stay as they are.
- Effects that are off: lighter grey icon and a frame; on: a frame of their colour.

### Fixed
- Phone panel: the page stopped updating at the inputs of the external board, which this board does not show;
  the Bypass button stayed empty.

## [1.0.5] - 2026-12-18

### Changed
- http://tonex.local redirects to the phone panel at /stage; the settings page of TonexOneController is at
  /index.html and linked from the panel.

## [1.0.4] - 2026-12-18

### Added
- First version for the 1.69: the layout of the official screen (preset number, name card, tempo with a beat dot,
  row of effects, bypass, Bluetooth) in the colours and fonts of the 4.3B Stage.
- Phone panel at /stage with the M-Vave Chocolate buttons; the switches of the board follow the main page.

### Fixed
- Settings changed in the phone panel are saved on the small display too.
