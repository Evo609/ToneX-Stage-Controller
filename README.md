# ToneX Stage Controller

<p align="center"><img src="docs/tonex-stage/interface.gif" alt="A short tour of the controller: Stage, Presets, Blocks, the effect editor with SYNC, Tone, the big view and a TONEX Pedal" width="640"></p>

**English** · [Polski](#polski)

> [!TIP]
> **New here?** This is a **do-it-yourself project, not a ready-made product you can buy**, and an **unofficial community project: it is not made, sold or endorsed by IK Multimedia**. ToneX is a trademark of IK Multimedia, used here only to say which pedal it works with. The project is a small touchscreen and footswitch box that you build yourself and plug by USB into a ToneX One, ToneX One+ or TONEX Pedal, to switch presets and effects without touching the pedal. To build it you first buy the parts (a Waveshare ESP32-S3 board, footswitches, cables and a power supply), connect and, depending on the board, solder them, and put everything in an enclosure, for example one printed on a 3D printer. The ready firmware comes from [Releases](https://github.com/Evo609/ToneX-Stage-Controller/releases), and the supported boards and wiring are described in the original project: [Multiple hardware devices](https://github.com/Builty/TonexOneController#multiple-hardware-devices-) · [Hardware platforms and wiring](https://github.com/Builty/TonexOneController#hardware-platforms-and-wiring-).
>
> **What about Pirate MIDI Polar (Pico, Mini, Plus, Max)?** Those are ready-made boxes sold by Pirate MIDI, with the open-source firmware of the original project by Builty already on board; the original project lists them as supported assembled devices. This project is a different, separate firmware built on the same original project for the DIY boards below. Pirate MIDI also publishes a free DIY build guide for the Polar controllers, with the 3D-printable enclosures, schematics and a parts list: [Polar DIY Build Guide](https://github.com/Pirate-MIDI/Polar/blob/main/BuildGuide.md). The Polar Max is built around the same Waveshare 4.3B board as the 4.3B edition here, but its footswitches go through Pirate MIDI's own circuit board, so **this firmware has not been tested on a Polar Max, and it is not known whether its footswitches would work. Try it only if you are ready to reflash the original firmware afterwards.**
>
> **For now it works with only two boards, the Waveshare 4.3B and the Waveshare 1.69″.** More boards may follow once it has been tested more by users.
>
> **Nowy tutaj?** To **projekt do samodzielnego zbudowania, a nie gotowy produkt do kupienia**, oraz **nieoficjalny projekt społeczności: nie jest tworzony, sprzedawany ani popierany przez IK Multimedia**. ToneX jest znakiem towarowym IK Multimedia, użytym tu tylko po to, żeby wskazać, z jakim pedałem działa. Projekt to mały sterownik z ekranem dotykowym i przyciskami nożnymi, który budujesz sam i podłączasz przez USB do ToneX One, ToneX One+ albo TONEX Pedal, żeby zmieniać presety i efekty bez dotykania pedału. Najpierw kupujesz części (płytkę Waveshare ESP32-S3, przyciski nożne, kable i zasilacz), łączysz je i, zależnie od płytki, lutujesz, a całość wkładasz w obudowę, na przykład wydrukowaną na drukarce 3D. Gotowe firmware pobierasz z [wydań](https://github.com/Evo609/ToneX-Stage-Controller/releases), a obsługiwane płytki i okablowanie opisuje oryginalny projekt: [Multiple hardware devices](https://github.com/Builty/TonexOneController#multiple-hardware-devices-) · [Hardware platforms and wiring](https://github.com/Builty/TonexOneController#hardware-platforms-and-wiring-).
>
> **A Pirate MIDI Polar (Pico, Mini, Plus, Max)?** To gotowe urządzenia sprzedawane przez Pirate MIDI, z otwartym firmware oryginalnego projektu Builty'ego już w środku; oryginalny projekt wymienia je jako obsługiwane gotowe urządzenia. Ten projekt to osobne, inne firmware zbudowane na tym samym oryginalnym projekcie dla płytek DIY opisanych niżej. Pirate MIDI publikuje też darmową instrukcję budowy własnego sterownika Polar, z plikami do wydruku obudów, schematami i listą części: [Polar DIY Build Guide](https://github.com/Pirate-MIDI/Polar/blob/main/BuildGuide.md). Polar Max jest zbudowany na tej samej płytce Waveshare 4.3B co wersja 4.3B tutaj, ale jego przyciski nożne idą przez własną płytkę drukowaną Pirate MIDI, więc **to firmware nie było testowane na Polar Max i nie wiadomo, czy jego przyciski nożne by działały. Próbuj tylko wtedy, gdy jesteś gotowy wgrać potem z powrotem oryginalne firmware.**
>
> **Na razie działa tylko z dwiema płytkami: Waveshare 4.3B i Waveshare 1,69″.** Kolejne płytki mogą dojść po dalszych testach z użytkownikami.

A touch and footswitch controller for the **IK Multimedia ToneX One, ToneX One+ and TONEX Pedal** with their **original
firmware**. Nothing is
installed on the pedal: a small ESP32-S3 board sits between you and the pedal, shows what is going on and switches
presets and effects. An Android app and a phone panel control it over Wi-Fi.

**Download:** [Android app (APK)](https://github.com/Evo609/ToneX-Stage-Controller/releases?q=app-v&expanded=true) · [Controller 4.3B](https://github.com/Evo609/ToneX-Stage-Controller/releases/tag/tonex-ws43b-v1.1.7) · [Controller 1.69″](https://github.com/Evo609/ToneX-Stage-Controller/releases/tag/tonex-ws169l-v1.1.3) · [Project page](https://evo609.github.io/ToneX-Stage-Controller/)

![Stage page](docs/tonex-stage/stage.png)

![The 4.3B controller on a pedalboard](docs/tonex-stage/controller-photo.jpg)

> **Based on [Tonex Controller by Greg Smith (Builty)](https://github.com/Builty/TonexOneController)**, Apache License 2.0.
> The hardware support, the connection with the pedal and much of the base come from his project, through the
> [OpenRig port by buzzyc](https://github.com/buzzyc/TonexOneController-OpenRig). Thank you. See [Credits](#credits).

Current version: **1.1.7** for the 4.3B, **1.1.3** for the 1.69″. Release notes: [4.3B](RELEASE_NOTES_TONEX.md), [1.69″](RELEASE_NOTES_TONEX169.md).
Project page: <https://evo609.github.io/ToneX-Stage-Controller/>. All downloads: [Releases](https://github.com/Evo609/ToneX-Stage-Controller/releases).

## Supported pedals

The same firmware recognises the pedal on its own (from version 1.1.7, 4.3B).

| Pedal | Presets | State |
|---|---|---|
| **ToneX One** | 20, numbered 1 to 20 | the pedal this project is made for |
| **ToneX One+** | 20, numbered 1 to 20 | new in 1.1.7, **not yet confirmed on a real pedal** |
| **TONEX Pedal** (large) | 150, in banks 00A to 49C | new in 1.1.7, tried on a real pedal by a user; save on the pedal (MODEL + PRESET) |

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
  bars (Gain, Bass, Mid, Treble, Volume, with the numbers of the pedal, 0.0 to 10.0) and a tile for every effect in the
  chain with its model name under it. A dot blinks on the tempo. A second view, **BIG**, is made to be read from a distance.
- **Footswitches.** Left = previous preset, right = next. The two can be swapped in the settings.
- **Everything is set on the controller itself** (4.3B touchscreen, no phone needed): tap an effect icon to switch the
  effect on or off, hold it to choose its model and set every parameter, tap a tone value for a large slider, swipe for
  the next or previous preset. On the settings page (the cog) you **assign the buttons** of the footswitches and of the
  **M-Vave Chocolate**, **switch the Wi-Fi on and off**, and **change the language**.
- **Presets page** with the amp picture of each preset, **Blocks page** (tap to switch an effect, hold for its
  settings), **Tone page** with large bars and the EQ frequencies (FREQ), **settings page** (input trim, master volume, tempo,
  bypass, global cab bypass, direct monitoring, global or preset tempo, Wi-Fi, buttons, language, the view of the Stage).
- **Effect editor.** Hold an effect: choose its model (for example Spring 1–4, Room, Plate for the reverb) and set
  every parameter in its own unit (ms, dB, %, Hz). **SYNC** lets a delay or a modulation follow the tempo with a note from 1/32
  to 1/1, **PRE / POST** moves an effect before or after the amp.
- **Screen lock** for the stage, with the footswitches still working.
- **Six languages**: English, Polish, German, Spanish, French, Italian.
- **Bluetooth footswitches** such as the M-Vave Chocolate and the other features of the original project.

### What it adds to the original project

This project is built on [Tonex Controller by Builty](https://github.com/Builty/TonexOneController) (through the
[OpenRig port by buzzyc](https://github.com/buzzyc/TonexOneController-OpenRig)). From the original it keeps the board
support, the display and touch, the footswitches, the Bluetooth footswitches, the USB host connection to the pedal and
the web configuration. What is new here:

- **A new touch interface** for playing live: the Stage page, Presets with amp pictures, Blocks with an effect editor,
  Tone and settings pages, screen lock. Everything is set **on the controller itself**, without a phone: tap an effect
  icon to switch it on or off, hold it to choose its model and set every parameter, and on the settings page **assign the
  buttons** of the footswitches and of the **M-Vave Chocolate**, **switch the Wi-Fi on and off** and **change the
  language** (six languages).
- **A second edition**, the Waveshare 1.69″ landscape board with two footswitches and no touch.
- **A phone panel** (`http://tonex.local/stage`) and **an Android app** (ToneX Stage): stage view, setlist, effect and
  amp editors for every parameter of the pedal, settings backup and restore.
- **Wi-Fi that is easier to live with**: a state icon (grey, white, green with a phone connected), a switch without a
  restart (settings page or both footswitches held for 3 s), and it stays on while a phone is connected.
- **Firmware update over Wi-Fi from the app** (4.3B) and **an uploader for Windows and macOS** with the firmware
  inside, which keeps your settings on an update.

**Scope.** Only the three pedals above with their original firmware, on the two boards above, are what this project builds
and documents. The other pedals and boards of the original (for example the Valeton GP5 and the other
Waveshare screens) are not covered here: use the [original project](https://github.com/Builty/TonexOneController) for them.

| | |
|---|---|
| ![Presets](docs/tonex-stage/presets.png) | ![Blocks](docs/tonex-stage/blocks.png) |
| ![Effect editor](docs/tonex-stage/editor.png) | ![Tone](docs/tonex-stage/tone.png) |
| ![Settings](docs/tonex-stage/pedal.png) | ![Buttons: footswitches and M-Vave Chocolate](docs/tonex-stage/buttons.png) |

The settings page (left) and its **Buttons** page (right): the actions of the footswitches, hold actions, swap left / right, and the 16 buttons of an M-Vave Chocolate, all set on the controller.

| BIG view of the Stage | TONEX Pedal: Stage | TONEX Pedal: 150 presets in banks |
|---|---|---|
| ![Big view](docs/tonex-stage/stage-big.png) | ![TONEX Pedal, Stage](docs/tonex-stage/tonex-pedal-stage.png) | ![TONEX Pedal, presets](docs/tonex-stage/tonex-pedal-presets.png) |

Pictures of version 1.1.7, drawn by the firmware's own interface code on a computer, with sample presets.

## Wi-Fi, the phone panel and the Android app

The controller makes its own network **`TonexConfig`** (password `12345678`, change it if that matters where you
play). It is on for 3 minutes after start, and **stays on while a phone is connected**. An icon beside the
Bluetooth one shows it: grey when it is off, white when it waits for a phone, **green when a phone is connected**.
Switch it off or on without a restart on the settings page (4.3B), or by holding **both footswitches for 3 seconds**.

- **Phone panel:** join the network and open <http://tonex.local/stage>. It is the Stage page, with arrows and a
  swipe for the preset, and it sets the tone, the effects and the settings with the same numbers as the screen.
- **ToneX Stage for Android** (the newest version is in the [releases](https://github.com/Evo609/ToneX-Stage-Controller/releases?q=app-v&expanded=true); source in [android/ToneXStage](android/ToneXStage)): joins the controller's network by itself and keeps mobile
  data on. It has the Stage page in portrait and landscape, a setlist, the effect and amp editors, the phone panel,
  backup and restore of the settings, firmware update over Wi-Fi (4.3B), a check for new firmware and app releases on GitHub (it contacts only github.com for this) and a quick-settings tile. Android 10 or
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

You need: the board (4.3B or 1.69″), a **USB cable that carries data** (many cables only charge), and a Windows or
macOS computer. The **uploader** that comes in the package works offline and has the firmware inside.

1. **Download the right package.** On the [Releases](https://github.com/Evo609/ToneX-Stage-Controller/releases) page
   open the release for **your board** (4.3B or 1.69″, they are not interchangeable) and take **Windows (`.rar`)** or
   **macOS (`.zip`, Apple Silicon or Intel)**, where the release has one. Unpack it. Recent Windows 11 opens `.rar`
   itself, otherwise use 7-Zip or WinRAR.
2. **Start the uploader.** Windows: open the folder `ToneX Stage Controller Uploader` and run
   `ToneX Stage Controller Uploader.exe`. macOS: open `ToneX Stage Controller Uploader.app`. The programs are not
   signed by a registered publisher: on Windows choose *More info*, *Run anyway*; on macOS open *System Settings*,
   *Privacy & Security*, *Open Anyway*.
3. **Put the board in BOOT mode.** Hold the **BOOT** button on the board, plug the USB cable into the computer,
   release **BOOT**. The screen stays dark, that is normal.
4. **Click CONNECT.** A window asks which port the board is on; pick the new one (if unsure, unplug the board and see
   which entry disappears). The uploader checks the chip and what is on it, and **highlights the right button**.
5. **Click the highlighted button.**

   | Button | What it does | When |
   |---|---|---|
   | **UPDATE** | writes the new firmware, **keeps your settings** | the board already runs ToneX Stage Controller |
   | **FULL INSTALL** | also **erases the settings** (asks "Sure? Click again") | a new board, or other firmware on it |

   Wait for the progress to reach 100 % and the check to finish. Do not unplug the cable while it writes.
6. **"Done!"** Unplug the cable and start the controller as usual. If something interrupts it, start again from step 3:
   BOOT mode always works.

After the first start: connect the board to the ToneX One as described under [Hardware](#hardware). The phone panel
and the app use the Wi-Fi `TonexConfig` (password `12345678`), which is on for 3 minutes after start.

**If it does not work**
- *"I cannot see the board"*: repeat step 3 with the cable plugged in while **BOOT** is held; try another USB port and
  another cable (it must carry data).
- *"The port is busy"*: close other programs that use the serial port (Arduino, PuTTY, another uploader).
- *Wrong board*: the uploader refuses a different chip or too little flash. Use the package for your board.
- *The uploader asks for a full install*: the board has other firmware, or a version too old for an update. Choose **FULL INSTALL**.

Moving to 1.1.x on the 4.3B needs the uploader once (the flash layout changed); after that updates can come over Wi-Fi
from the app. The 1.69″ is always updated with the uploader (8 MB flash, one program slot). Each release has a
`SHA256SUMS` file.

Without the uploader: the packages also hold the raw `.bin` files for esptool (`full` at `0x0`, `update` at
`0x10000`).

## Hardware

Wiring, power and footswitch connection: [4.3B](HardwarePlatform_Waveshare4.3B.md), [1.69″](HardwarePlatform_Waveshare_1.69.md).
The board is connected to the pedal by USB, as in the original project.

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

A hobby project, made for my own pedal. It is used with a ToneX One on the 4.3B and the 1.69″ board, and a user tried the
4.3B with a TONEX Pedal; the ToneX One+ is untested; the screens in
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

Sterownik dotykowy i nożny do **IK Multimedia ToneX One, ToneX One+ i TONEX Pedal** z **oryginalnym firmware**. Na pedale nic się nie instaluje:
mała płytka ESP32-S3 pokazuje, co się dzieje, i przełącza presety i efekty. Aplikacja na Androida i panel w
telefonie sterują nim przez Wi-Fi.

**Pobierz:** [Aplikacja na Androida (APK)](https://github.com/Evo609/ToneX-Stage-Controller/releases?q=app-v&expanded=true) · [Sterownik 4.3B](https://github.com/Evo609/ToneX-Stage-Controller/releases/tag/tonex-ws43b-v1.1.7) · [Sterownik 1,69″](https://github.com/Evo609/ToneX-Stage-Controller/releases/tag/tonex-ws169l-v1.1.3) · [Strona projektu](https://evo609.github.io/ToneX-Stage-Controller/)

> **Projekt oparty na [Tonex Controller Grega Smitha (Builty)](https://github.com/Builty/TonexOneController)**, licencja
> Apache 2.0. Obsługa sprzętu i połączenie z pedałem pochodzą z jego projektu, przez
> [port OpenRig autorstwa buzzyc](https://github.com/buzzyc/TonexOneController-OpenRig). Dziękuję.

- **Obsługiwane pedały (od 1.1.7, wersja 4.3B):** ToneX One (20 presetów), ToneX One+ (20 presetów, **jeszcze
  niepotwierdzony na prawdziwym pedale**) i duży TONEX Pedal (150 presetów w bankach 00A–49C, sprawdzony przez użytkownika;
  zapis na pedale: MODEL + PRESET). Sterownik sam rozpoznaje pedał.
- **Dwie wersje:** 4.3B (dotyk, 800 × 480) i 1,69″ (poziomo, bez dotyku, dwa przyciski nożne). Aktualizacja przez Wi-Fi
  jest tylko w 4.3B: 1,69″ ma 8 MB flasha, na jeden program.
- **Scena do grania na żywo:** duży numer presetu, nazwa w dwóch liniach, obraz wzmacniacza, pięć gałek tonu (liczby jak w pedale, 0,0–10,0) i kafelek
  każdego efektu z nazwą modelu. Drugi widok, **BIG**, jest do czytania z daleka. Lewy przycisk nożny to poprzedni preset, prawy następny (można je zamienić).
- **Edytor efektów:** przytrzymaj efekt, wybierz model i ustaw wszystkie parametry w ich jednostkach. **SYNC** łączy delay lub modulację
  z tempem (nuta od 1/32 do 1/1), a **PRE / POST** stawia efekt przed lub za wzmacniaczem. Presety, bloki, ton, ustawienia,
  blokada ekranu, sześć języków.
- **Wszystko ustawiasz na samym sterowniku** (ekran dotykowy 4.3B, bez telefonu): dotknij ikony efektu, żeby go
  włączyć lub wyłączyć, przytrzymaj, żeby wybrać model i ustawić każdy parametr, dotknij wartości tonu dla dużego
  suwaka, przesuń palcem na następny lub poprzedni preset. W ustawieniach (koło zębate) **przypisujesz przyciski** footswitchy i
  **M-Vave Chocolate**, **włączasz i wyłączasz Wi-Fi** i **zmieniasz język**.
- **Wi-Fi:** sieć `TonexConfig` (hasło `12345678`) działa 3 minuty od startu i nie gaśnie, gdy telefon jest połączony.
  Ikona obok Bluetooth: szara – wyłączone, biała – czeka na telefon, **zielona – telefon połączony**. Wi-Fi włączysz
  lub wyłączysz bez restartu w ustawieniach (4.3B) albo przytrzymując **oba przyciski nożne przez 3 s**.
- **Panel w telefonie:** <http://tonex.local/stage>. **Aplikacja ToneX Stage na Androida** (z [wydań](https://github.com/Evo609/ToneX-Stage-Controller/releases)):
  Scena, setlista, edytory efektów i wzmacniacza, kopia i przywracanie ustawień, aktualizacja firmware przez Wi-Fi (4.3B), sprawdzanie nowych wydań firmware i aplikacji na GitHubie (łączy się w tym celu tylko z github.com).
- **Czym różni się od oryginału:** projekt powstał na bazie [Tonex Controller Builty'ego](https://github.com/Builty/TonexOneController) (przez port OpenRig).
  Z oryginału zostały: obsługa płytek, ekranu i dotyku, przyciski nożne, przyciski Bluetooth, połączenie z pedałem
  przez USB i konfiguracja przez stronę. **Nowe tutaj:** nowy interfejs dotykowy do grania na żywo (Scena, Presety z
  obrazami wzmacniaczy, Efekty z edytorem, Ton, ustawienia, blokada ekranu), w którym wszystko ustawiasz na samym sterowniku,
  bez telefonu: dotknięcie ikony efektu włącza go lub wyłącza, przytrzymanie wybiera model i parametry, a w
  ustawieniach przypisujesz przyciski footswitchy i M-Vave Chocolate, włączasz i wyłączasz Wi-Fi i zmieniasz język (sześć języków); druga wersja, płytka 1,69″
  poziomo z dwoma przyciskami nożnymi; panel w telefonie i aplikacja na Androida (scena, setlista, edytory efektów i
  wzmacniacza, kopia i przywracanie ustawień); wygodniejsze Wi-Fi (ikona stanu, włączanie bez restartu, nie gaśnie przy
  połączonym telefonie); aktualizacja firmware przez Wi-Fi z aplikacji (4.3B) i uploader dla Windows i macOS, który przy
  aktualizacji zostawia ustawienia. **Zakres:** projekt buduje i opisuje tylko te trzy pedały z oryginalnym firmware na tych
  dwóch płytkach. Inne pedały i płytki z oryginału (np. Valeton GP5, inne ekrany Waveshare) nie są tu
  objęte: dla nich użyj [oryginalnego projektu](https://github.com/Builty/TonexOneController).
- **Instalacja:** opis krok po kroku jest niżej, w sekcji [Instalacja krok po kroku](#instalacja-krok-po-kroku).
- **Bez gwarancji.** Projekt hobbystyczny. Niezależny od IK Multimedia, Waveshare, M-Vave i Valeton. TONEX jest znakiem
  towarowym IK Multimedia Production Srl; prawa do obrazów wzmacniaczy należą do IK Multimedia (jak zaznacza oryginalny
  projekt) i nie są objęte licencją tego repozytorium.

### Instalacja krok po kroku

Potrzebujesz: płytki (4.3B albo 1,69″), **kabla USB, który przesyła dane** (wiele kabli tylko ładuje) i komputera z
Windows lub macOS. **Uploader** z paczki działa bez internetu i ma firmware w środku.

1. **Pobierz właściwą paczkę.** Na stronie [wydań](https://github.com/Evo609/ToneX-Stage-Controller/releases) otwórz
   wydanie **dla swojej płytki** (4.3B albo 1,69″, nie zamieniają się) i weź **Windows (`.rar`)** albo **macOS (`.zip`,
   Apple Silicon lub Intel)**, jeśli wydanie je ma. Rozpakuj. Nowszy Windows 11 otwiera `.rar` sam, w innym razie użyj
   7-Zip albo WinRAR.
2. **Uruchom uploader.** Windows: wejdź do folderu `ToneX Stage Controller Uploader` i uruchom
   `ToneX Stage Controller Uploader.exe`. macOS: otwórz `ToneX Stage Controller Uploader.app`. Programy nie są
   podpisane przez zarejestrowanego wydawcę: w Windows wybierz *Więcej informacji*, *Uruchom mimo to*; w macOS otwórz
   *Ustawienia systemowe*, *Prywatność i ochrona*, *Otwórz mimo to*.
3. **Wprowadź płytkę w tryb BOOT.** Przytrzymaj przycisk **BOOT** na płytce, podłącz kabel USB do komputera i puść
   **BOOT**. Ekran zostaje ciemny, to normalne.
4. **Kliknij POŁĄCZ.** Okno zapyta, na którym porcie jest płytka; wybierz nowy (jeśli nie wiesz który, odłącz płytkę i
   zobacz, który wpis znika). Uploader sprawdzi układ i to, co jest na płytce, i **podświetli właściwy przycisk**.
5. **Kliknij podświetlony przycisk.**

   | Przycisk | Co robi | Kiedy |
   |---|---|---|
   | **AKTUALIZUJ** | wgrywa nowy firmware, **zostawia ustawienia** | na płytce już jest ToneX Stage Controller |
   | **PEŁNE WGRANIE** | dodatkowo **kasuje ustawienia** (pyta „Na pewno? Kliknij”) | nowa płytka albo inny firmware |

   Poczekaj, aż postęp dojdzie do 100 % i skończy się kontrola. Nie odłączaj kabla podczas zapisu.
6. **„Gotowe!”** Odłącz kabel i włącz sterownik jak zwykle. Jeśli coś to przerwie, zacznij od punktu 3: tryb BOOT
   działa zawsze.

Po pierwszym uruchomieniu połącz płytkę z ToneX One według opisu w sekcji [Hardware](#hardware). Panel w telefonie i
aplikacja korzystają z Wi-Fi `TonexConfig` (hasło `12345678`), które działa przez 3 minuty od startu.

**Gdy nie działa**
- *„Nie widzę płytki”*: powtórz punkt 3, kabel podłącz, trzymając **BOOT**; spróbuj innego portu USB i innego kabla
  (musi przesyłać dane).
- *„Port jest zajęty”*: zamknij programy, które używają portu szeregowego (Arduino, PuTTY, inny uploader).
- *Uploader chce pełnego wgrania*: na płytce jest inny firmware albo wersja za stara na aktualizację. Wybierz **PEŁNE WGRANIE**.
- *Zła płytka*: uploader odmówi przy innym układzie albo za małej pamięci. Użyj paczki dla swojej płytki.

Przejście na 1.1.x w 4.3B wymaga jednorazowo uploadera (zmienił się układ pamięci flash); potem aktualizacje mogą
przychodzić przez Wi-Fi z aplikacji. 1,69″ aktualizujesz zawsze uploaderem (8 MB flasha, jeden slot na program).
