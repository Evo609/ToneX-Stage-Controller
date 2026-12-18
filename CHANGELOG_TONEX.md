# Changelog

ToneX Stage Controller for the Waveshare ESP32-S3 4.3B, for a ToneX One with the original IK Multimedia firmware.
Versions follow [Semantic Versioning](https://semver.org/).

## [1.0.0] - 2026-12-18

### Added
- The touch interface of OpenRig Controller 1.1.1 for the original IK firmware of the ToneX One:
  Stage, Presets, Blocks, Tone and Pedal pages, six languages, lock.
- Stage: amp picture chosen per preset, effects as pictures of equal size in the order of the signal, large slider
  with - and + for Gain, Bass, Mid, Treble and Volume, swipe for the next or previous preset.
- Blocks: Gate, Comp, EQ, Amp, Cab, Mod, Delay and Reverb with their models and settings.
- Tone: Presence and Depth beside the five main values.
- Pedal: input level, master volume, tempo, bypass, cabinet, direct monitoring, shared or preset tempo.
- Footswitches and M-Vave Chocolate assignable to next, previous, bypass, a preset or an effect on or off.
- Phone panel at http://tonex.local/openrig with the settings of the IK firmware and the diagnostics of the
  power supply.
- The backlight chip is checked every second, as in OpenRig Controller 1.1.1.
