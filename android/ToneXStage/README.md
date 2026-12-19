# ToneX Stage for Android

The app of the ToneX Stage Controller (Waveshare ESP32-S3 4.3B, firmware 1.1.0 or newer).

- **Connect**: one button. The app asks Android for the network of the controller (TonexConfig) as a local network:
  Android finds it and joins it, and mobile data stays on for everything else.
- **Stage**: the screen of the 4.3B, in portrait and landscape: number, name, amp, tone bars, effects with their
  model. Arrows and a swipe change the preset, a drag on a bar sets the value, a tap switches an effect, a hold on
  the amp chooses its picture. **Stage mode** fills the screen and keeps it on.
- **Setlist**: the presets in the order of the gig, previous and next song.
- **Panel**: the phone panel of the controller.
- **Tools**: settings backup and restore, firmware update over Wi-Fi, app settings.
- **Quick settings tile "ToneX"**: connects with one tap.

Android 10 or newer.

## Building

    python3 fetch_sdk.py     # the platform and build tools of the official Android SDK, from dl.google.com
    ./build.sh               # ToneX-Stage-<version>.apk

Or open the folder in Android Studio.
