# ToneX Stage Controller

<p align="center"><img src="docs/tonex-stage/interface.gif" alt="The controller interface in 5 seconds: Stage, Presets, Blocks, Tone" width="640"></p>

**English** · [Polski](#polski)

> [!TIP]
> **New here?** ToneX Stage Controller is a small touchscreen and footswitch box that you plug into an IK Multimedia ToneX One by USB to switch presets and effects without touching the pedal; you build it from a ready-made Waveshare ESP32-S3 board and the firmware from [Releases](https://github.com/Evo609/ToneX-Stage-Controller/releases), and the supported boards and wiring are described in the original project: [Multiple hardware devices](https://github.com/Builty/TonexOneController#multiple-hardware-devices-) · [Hardware platforms and wiring](https://github.com/Builty/TonexOneController#hardware-platforms-and-wiring-).
>
> **Nowy tutaj?** ToneX Stage Controller to mały sterownik z ekranem dotykowym i przyciskami nożnymi, który podłączasz przez USB do IK Multimedia ToneX One, żeby zmieniać presety i efekty bez dotykania pedału; budujesz go z gotowej płytki Waveshare ESP32-S3 i firmware z [wydań](https://github.com/Evo609/ToneX-Stage-Controller/releases), a obsługiwane płytki i okablowanie opisuje oryginalny projekt: [Multiple hardware devices](https://github.com/Builty/TonexOneController#multiple-hardware-devices-) · [Hardware platforms and wiring](https://github.com/Builty/TonexOneController#hardware-platforms-and-wiring-).

A touch and footswitch controller for the **IK Multimedia ToneX One** with its **original firmware**. Nothing is
installed on the pedal: a small ESP32-S3 board sits between you and the pedal, shows what is going on and switches
presets and effects. An Android app and a phone panel control it over Wi-Fi.

**Download:** [Android app (APK)](https://github.com/Evo609/ToneX-Stage-Controller/releases/tag/app-v1.0.7) · [Controller 4.3B](https://github.com/Evo609/ToneX-Stage-Controller/releases/tag/tonex-ws43b-v1.1.3) · [Controller 1.69″](https://github.com/Evo609/ToneX-Stage-Controller/releases/tag/tonex-ws169l-v1.1.3) · [Project page](https://evo609.github.io/ToneX-Stage-Controller/)

![Stage page](docs/tonex-stage/stage.png)

![The 4.3B controller on a pedalboard](docs/tonex-stage/controller-photo.jpg)

> **Based on [Tonex Controller by Greg Smith (Builty)](https://github.com/Builty/TonexOneController)**, Apache License 2.0.
> The hardware support, the connection with the pedal and much of the base come from his project, through the
> [OpenRig port by buzzyc](https://github.com/buzzyc/TonexOneController-OpenRig). Thank you. See [Credits](#credits).

Current version: **1.1.3**. Release notes: [4.3B](RELEASE_NOTES_TONEX.md), [1.69″](RELEASE_NOTES_TONEX169.md).
Project page: <https://evo609.github.io/ToneX-Stage-Controller/>. All downloads: [Releases](https://github.com/Evo609/ToneX-Stage-Controller/releases).

## Two editions

| | **4.3B** | **1.69″** |
|---|---|---|
| Board | Waveshare ESP32-S3-Touch-LCD-4.3B | Waveshare ESP32-S3 LCD 1.69, landscape |
| Screen | 800 × 480, touch | 280 × 240, no touch |
| Control | touch + 2 footswitches | 2 footswitches |
| Stage page, presets, effects on/off | yes | yes (Stage page only) |
| Blocks, tone, pedal pages, effect editor | yes | through the app or the phone panel |
| Phone panel and app | yes | yes |
| Settings backup and restore | yes | yes |
| Firmware update over Wi-Fi | **yes** | no (8 MB flash has room for one firmware) |

| 4.3B | 1.69″ |
|---|---|
| ![4.3B Stage](docs/tonex-stage/stage.png) | ![1.69 Stage](docs/tonex-stage/169-stage.png) |

## What it does

- **Stage page for playing live.** A big preset number, the preset name on two lines, the amp picture, five tone
  bars (Gain, Bass, Mid, Treble, Volume) and a tile for every effect in the chain with its model name under it.
  A dot blinks on the tempo. The preset change is animated.
- **Footswitches.** Left = previous preset, right = next. The two can be swapped in the settings.
- **Presets page** with the amp picture of each preset, **Blocks page** (tap to switch an effect, hold for its
  settings), **Tone page** with large bars, **Pedal page** (input trim, master volume, tempo, bypass, cabinet,
  direct monitoring, tempo source, Wi-Fi, buttons, language).
- **Effect editor.** Hold an effect: choose its model (for example Spring 1–4, Room, Plate for the reverb) and set
  every parameter.
- **Screen lock** for the stage, with the footswitches still working.
- **Six languages**: English, Polish, German, Spanish, French, Italian.
- **Bluetooth footswitches** such as the M-Vave Chocolate and the other features of the original project.

| | |
|---|---|
| ![Presets](docs/tonex-stage/presets.png) | ![Blocks](docs/tonex-stage/blocks.png) |
| ![Effect editor](docs/tonex-stage/editor.png) | ![Tone](docs/tonex-stage/tone.png) |

## Wi-Fi, the phone panel and the Android app

The controller makes its own network **`TonexConfig`** (password `12345678`, change it if that matters where you
play). It is on for 3 minutes after start, and **stays on while a phone is connected**. An icon beside the
Bluetooth one shows it: grey when it is off, white when it waits for a phone, **green when a phone is connected**.
Switch it off or on without a restart on the Pedal page (4.3B), or by holding **both footswitches for 3 seconds**.

- **Phone panel:** join the network and open <http://tonex.local/stage>. It is the Stage page, with arrows and a
  swipe for the preset.
- **ToneX Stage for Android** (version 1.0.7, from the [releases](../../releases); source in [android/ToneXStage](android/ToneXStage)): joins the controller's network by itself and keeps mobile
  data on. It has the Stage page in portrait and landscape, a setlist, the effect and amp editors, the phone panel,
  backup and restore of the settings, firmware update over Wi-Fi (4.3B) and a quick-settings tile. Android 10 or
  newer. It is not on Google Play: allow installation from this source, and if Play Protect warns, choose
  *More details*, *Install anyway*.

| | | |
|---|---|---|
| <img src="docs/app/stage.png" width="200" alt="Stage"> | <img src="docs/app/setlist.png" width="200" alt="Setlist"> | <img src="docs/app/effect.png" width="200" alt="Effect editor"> |
| <img src="docs/app/amp.png" width="200" alt="Amp editor"> | <img src="docs/app/presets.png" width="200" alt="Panel, presets"> | <img src="docs/app/effects.png" width="200" alt="Panel, effects"> |

The app and the controller talk through a small HTTP interface (`/stage/state`, `/stage/set`, `/stage/catalog`,
`/stage/backup`, `/stage/restore`, `/stage/ota`). It is open to anyone on the controller's network, so treat the
network name and password like a key to the pedal.

## Install

Take the package for your computer from the [releases](../../releases) page: Windows (`.rar`) or macOS (`.zip`, Apple
Silicon or Intel). The **uploader** inside works offline and has the firmware in it.

1. Hold **BOOT** on the board, plug the USB cable into the computer, release **BOOT**.
2. Start the uploader and click **Connect**. It recognizes the board.
3. **Update** keeps your settings, **Full install** erases them. After "Done!" unplug the cable.

The programs are not signed by a registered publisher: on Windows choose *More info*, *Run anyway*; on macOS open
*System Settings*, *Privacy & Security*, *Open Anyway*. Each release has a `SHA256SUMS.txt`.

Without the uploader: the packages also hold the raw `.bin` files for esptool (`full` at `0x0`, `update` at
`0x10000`). The first time you move to 1.1.x on the 4.3B use the uploader once (the flash layout changed);
after that updates can come over Wi-Fi from the app.

## Hardware

Wiring, power and footswitch connection: [4.3B](HardwarePlatform_Waveshare4.3B.md), [1.69″](HardwarePlatform_Waveshare_1.69.md).
The board is connected to the ToneX One by USB, as in the original project.

## Build

ESP-IDF 6.0.2.

```text
cd source
# 4.3B
idf.py -B build -DSDKCONFIG=build/sdkconfig "-DSDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.ws43B_tonex" set-target esp32s3 build
```

```text
# 1.69 inch, landscape
idf.py -B build -DSDKCONFIG=build/sdkconfig "-DSDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.ws169land_tonex" set-target esp32s3 build
```

Packages with the uploader: `EDITION=tonex BOARDID=ws43b BUILD=source/build python3 uploader/build.py windows macos`
(`BOARDID=ws169l` for the 1.69″). Needs Node.js 22 or newer,
Python 3 with `esptool` and `pillow`; on Linux set `RCODESIGN` to [rcodesign](https://github.com/indygreg/apple-platform-rs)
to sign the macOS app.

## Status

A hobby project, made for my own pedal. It is used with a ToneX One on the 4.3B and the 1.69″ board; the screens in
this page are drawn by the firmware's own interface code on a computer. **No warranty**: flashing firmware can
make a board unusable until you flash it again (the BOOT procedure above always works). Keep the original
firmware image of your board at hand.

## Credits

- **[Greg Smith (Builty)](https://github.com/Builty/TonexOneController)**: the original Tonex Controller, Apache License 2.0.
  Its README: [README-Builty.md](README-Builty.md). He asks that products based on his work say so and link to it; this one does.
- **[buzzyc](https://github.com/buzzyc/TonexOneController-OpenRig)**: the OpenRig port this repository was made from
  ([README-buzzyc.md](README-buzzyc.md)). The OpenRig edition is still in this source tree: [README-OpenRig.md](README-OpenRig.md).
- [LVGL](https://lvgl.io), [ESP-IDF](https://github.com/espressif/esp-idf), [esptool-js](https://github.com/espressif/esptool-js),
  [Electron](https://www.electronjs.org), Montserrat font.

See [NOTICE](NOTICE) for what was changed.

## Licence and trademarks

[Apache License 2.0](LICENSE), like the original. Files taken from the original projects keep their notices.

This is an independent project. It is **not affiliated with or endorsed by IK Multimedia, Waveshare, M-Vave or Valeton**.
TONEX is a registered trademark of IK Multimedia Production Srl. As the original project states, the copyright of
the amplifier skin images is owned by IK Multimedia; they are not covered by this licence.

---

## Polski

Sterownik dotykowy i nożny do **IK Multimedia ToneX One** z **oryginalnym firmware**. Na pedale nic się nie instaluje:
mała płytka ESP32-S3 pokazuje, co się dzieje, i przełącza presety i efekty. Aplikacja na Androida i panel w
telefonie sterują nim przez Wi-Fi.

**Pobierz:** [Aplikacja na Androida (APK)](https://github.com/Evo609/ToneX-Stage-Controller/releases/tag/app-v1.0.7) · [Sterownik 4.3B](https://github.com/Evo609/ToneX-Stage-Controller/releases/tag/tonex-ws43b-v1.1.3) · [Sterownik 1,69″](https://github.com/Evo609/ToneX-Stage-Controller/releases/tag/tonex-ws169l-v1.1.3) · [Strona projektu](https://evo609.github.io/ToneX-Stage-Controller/)

> **Projekt oparty na [Tonex Controller Grega Smitha (Builty)](https://github.com/Builty/TonexOneController)**, licencja
> Apache 2.0. Obsługa sprzętu i połączenie z pedałem pochodzą z jego projektu, przez
> [port OpenRig autorstwa buzzyc](https://github.com/buzzyc/TonexOneController-OpenRig). Dziękuję.

- **Dwie wersje:** 4.3B (dotyk, 800 × 480) i 1,69″ (poziomo, bez dotyku, dwa przyciski nożne). Aktualizacja przez Wi-Fi
  jest tylko w 4.3B: 1,69″ ma 8 MB flasha, na jeden program.
- **Scena do grania na żywo:** duży numer presetu, nazwa w dwóch liniach, obraz wzmacniacza, pięć gałek tonu i kafelek
  każdego efektu z nazwą modelu. Lewy przycisk nożny to poprzedni preset, prawy następny (można je zamienić).
- **Edytor efektów:** przytrzymaj efekt, wybierz model i ustaw wszystkie parametry. Presety, bloki, ton, strona Pedał,
  blokada ekranu, sześć języków.
- **Wi-Fi:** sieć `TonexConfig` (hasło `12345678`) działa 3 minuty od startu i nie gaśnie, gdy telefon jest połączony.
  Ikona obok Bluetooth: szara – wyłączone, biała – czeka na telefon, **zielona – telefon połączony**. Wi-Fi włączysz
  lub wyłączysz bez restartu na stronie Pedał (4.3B) albo przytrzymując **oba przyciski nożne przez 3 s**.
- **Panel w telefonie:** <http://tonex.local/stage>. **Aplikacja ToneX Stage na Androida** (z [wydań](https://github.com/Evo609/ToneX-Stage-Controller/releases)):
  Scena, setlista, edytory efektów i wzmacniacza, kopia i przywracanie ustawień, aktualizacja firmware przez Wi-Fi (4.3B).
- **Instalacja:** pobierz paczkę z [wydań](../../releases), uruchom uploader, przytrzymaj **BOOT**, podłącz USB, kliknij
  **Połącz**. *Aktualizuj* zachowuje ustawienia, *Pełna instalacja* je kasuje.
- **Bez gwarancji.** Projekt hobbystyczny. Niezależny od IK Multimedia, Waveshare, M-Vave i Valeton. TONEX jest znakiem
  towarowym IK Multimedia Production Srl; prawa do obrazów wzmacniaczy należą do IK Multimedia (jak zaznacza oryginalny
  projekt) i nie są objęte licencją tego repozytorium.
