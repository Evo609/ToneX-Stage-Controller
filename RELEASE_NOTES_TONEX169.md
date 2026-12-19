# ToneX Stage Controller 1.1.3

Released 19 December 2026, for the Waveshare ESP32-S3 LCD 1.69 in landscape, without touch.
[Polska wersja niżej](#polski).

A controller for a ToneX One with the **original IK Multimedia firmware**. Nothing has to be installed on the pedal.
The same firmware as the ToneX Stage Controller for the Waveshare 4.3B, with a screen made for 1.69 inches.

## What is new in 1.1.3

- **Wi-Fi icon** beside the Bluetooth one: grey when the Wi-Fi is off, white when it is on and waits for a phone,
  **green when a phone is connected**.
- **Both footswitches held for 3 seconds switch the Wi-Fi on or off**, without a restart. Switched on again, it
  stays on for 3 minutes for a phone to connect, as after start.
- For the app: the command "n 0" (POST /stage/set) switches the Wi-Fi off, "n 1" on.

## What was new in 1.1.2

- **Fixed: the effect editor of the app said the firmware has no /stage/catalog.** The catalog of 1.1.1 did not
  follow the format the app reads (CATALOG.md of the app, version 1): categories by name, ids up to 127. It does
  now. The parameters of the editor have the ids 28 to 121 in /stage/state and in "p id value"; Pre/Post, Sync
  and Ping-pong come as buttons.

## What was new in 1.1.1

The version number follows the 4.3B edition, built from the same source.

- **Effect editor for the ToneX Stage app**: GET /stage/catalog lists, for every block (gate, comp, eq, mod,
  delay, reverb, amp, cab), its models and all of their parameters: id, name, type, range and unit, and the id of
  the parameter that chooses the model. /stage/state now also carries every parameter of the editor, and "p id value" sets them: a range 0 to 127, a switch 0 or 1, a list (model, time signature) its number.
  Holding an effect tile in the app opens its editor.
- **The Wi-Fi of the controller stays on while a phone is connected**, and for 90 seconds after the last phone
  left. Before, it went off when the phone dropped off for a moment, which Android does when it scans.
- **Backup of the settings** for the app: GET /stage/backup and POST /stage/restore.
- Phone panel: arrows next to the preset name, and a swipe left or right changes the preset (on the first page).
- The firmware update over Wi-Fi of the 4.3B is not in this edition: its flash has no room for a second firmware.
  Update with the uploader, as before.

## What was new in 1.0.8

- Phone panel, Pedal page, Buttons: **the last MIDI message** the controller received (Program Change or CC, its
  number, the channel, and the channel the controller listens on). It shows what an M-Vave Chocolate really sends.

## What was new in 1.0.7

- **Settings are kept after switching off.** 1.0.6 saved the changes of the phone panel but did not read them at
  start, so the button actions went back to the defaults.
- **The switches of the board are the right way round**: left is the previous preset, right the next, as on the 4.3B.
  The settings start from the defaults once, because 1.0.6 kept them the other way round.

## What was new in 1.0.6

- **The Wi-Fi of the controller stays on for 3 minutes** after starting, instead of 1, to find the phone panel.
- Phone panel, Pedal page: **"Cab bypass, all presets"** instead of "Cabinet". It is the global cab bypass of the
  pedal (the "Cab Bypass" of the settings page), now shown the same way: On means the cab is left out.
- **The switches of the board are assignable**: Pedal page, Buttons. Left and right, press and hold, each with its
  own action, as on the 4.3B. By default left is the previous preset and right the next.
- Effects that are off are grey but still clear on the screen; those that are on have a frame of their colour.
- Phone panel: the Tone page had an empty grey button, and some values were not shown. Fixed.

## What was new in 1.0.5

- **http://tonex.local opens the phone panel at once.** The settings page of TonexOneController (Wi-Fi, MIDI,
  switches) is at http://tonex.local/index.html, and the panel links to it at the bottom of the Pedal page.

## The screen

The layout of the official TonexOneController screen for the 1.69, in the colours and fonts of the 4.3B Stage:

- the preset number, large and orange, with "/ 20",
- the preset name on a large card, in the largest font that shows all of it on two lines,
- the tempo of the pedal, with a dot that lights on every beat,
- the row of effects: Gate, Comp, Mod, Delay, Reverb, Amp and Cab, lit in their colours when on,
- BYPASS in red, and the Bluetooth sign when a MIDI controller is connected.

## Switches and MIDI

- The two switches of the board: previous and next preset, as set on the main page (http://tonex.local).
- M-Vave Chocolate: every one of its buttons can be set to next, previous, bypass, a preset or an effect on or off.

## Phone panel

Join the Wi-Fi "TonexConfig" (password 12345678) within 3 minutes of starting the controller and open
http://tonex.local/stage (or http://192.168.4.1/stage). Presets, tone, effects with their models, the settings of the pedal, the Chocolate buttons and the language of the panel.

## Fixes from the 4.3B edition that are in it

- The current preset is read first, so the controller is ready after one answer; the other names follow.
- A preset change shows at once and fast presses are not lost.

## What the IK firmware does not offer

- No tuner, looper or freeze: the original firmware has no commands for them.
- The pedal does not send the names of the tone models.

## Installing

Over other firmware choose **Full install**. Later versions of this firmware: **Update** keeps the settings.

This version was tested in a simulator with a model of the pedal, not yet on the hardware. Please report what you
find.

---

# Polski

Wydanie z 19 grudnia 2026 dla Waveshare ESP32-S3 LCD 1.69 w poziomie, bez dotyku.

Sterownik dla ToneX One z **oryginalnym firmware IK Multimedia**. Na pedale nie trzeba niczego instalować. Ten sam
firmware co ToneX Stage Controller dla Waveshare 4.3B, z ekranem zrobionym na 1,69 cala.

## Co nowego w 1.1.3

- **Ikonka Wi-Fi** obok Bluetooth: szara, gdy Wi-Fi jest wyłączone, biała, gdy jest włączone i czeka na
  telefon, **zielona, gdy telefon jest połączony**.
- **Przytrzymanie obu przycisków nożnych przez 3 sekundy włącza lub wyłącza Wi-Fi**, bez restartu. Po ponownym
  włączeniu czeka 3 minuty na telefon, tak jak po starcie.
- Dla aplikacji: komenda „n 0” (POST /stage/set) wyłącza Wi-Fi, „n 1” włącza.

## Co nowego w 1.1.2 (poprzednio)

- **Poprawione: edytor efektów w aplikacji pisał, że firmware nie ma /stage/catalog.** Katalog z 1.1.1 nie miał
  formatu, który czyta aplikacja (CATALOG.md aplikacji, wersja 1): kategorie po nazwie, numery do 127. Teraz ma.
  Parametry edytora mają numery 28–121 w /stage/state i w „p numer wartość”; Pre/Post, Sync i Ping-pong są
  przyciskami.

## Co nowego w 1.1.1 (poprzednio)

Numer wersji idzie za wydaniem dla 4.3B, zbudowanym z tego samego źródła.

- **Edytor efektów dla aplikacji ToneX Stage**: GET /stage/catalog podaje dla każdego bloku (gate, comp, eq, mod,
  delay, reverb, amp, cab) jego modele i wszystkie ich parametry: numer, nazwę, typ, zakres i jednostkę, oraz numer
  parametru, który wybiera model. /stage/state zwraca teraz wszystkie parametry edytora, a „p numer
  wartość” je ustawia: suwak 0–127, przełącznik 0 lub 1, lista (model, metrum) jej numer. Przytrzymanie kafelka
  efektu w aplikacji otwiera jego edytor.
- **Wi-Fi sterownika działa, dopóki telefon jest połączony**, i jeszcze 90 sekund po odłączeniu ostatniego
  telefonu. Wcześniej gasło, gdy telefon na chwilę się rozłączył, co Android robi przy skanowaniu sieci.
- **Kopia ustawień** dla aplikacji: GET /stage/backup i POST /stage/restore.
- Panel w telefonie: strzałki przy nazwie presetu, a przesunięcie palcem w lewo lub w prawo zmienia preset (na
  pierwszej stronie).
- Aktualizacji firmware przez Wi-Fi z wersji 4.3B nie ma w tym wydaniu: flash nie ma miejsca na drugi firmware.
  Aktualizuj programem do wgrywania, jak dotąd.

## Co nowego w 1.0.8 (poprzednio)

- Panel w telefonie, strona Pedał, Przyciski: **ostatni komunikat MIDI**, który dotarł do sterownika (Program Change
  albo CC, jego numer, kanał i kanał, na którym sterownik słucha). Widać w nim, co naprawdę wysyła M-Vave Chocolate.

## Co nowego w 1.0.7 (poprzednio)

- **Ustawienia zostają po wyłączeniu.** 1.0.6 zapisywał zmiany z panelu w telefonie, ale nie wczytywał ich przy
  starcie, więc akcje przycisków wracały do domyślnych.
- **Przyciski płytki działają we właściwą stronę**: lewy to poprzedni preset, prawy następny, tak jak na 4.3B.
  Ustawienia raz zaczynają od domyślnych, bo 1.0.6 zapamiętał je odwrotnie.

## Co nowego w 1.0.6 (poprzednio)

- **Wi-Fi sterownika działa 3 minuty** od włączenia zamiast 1, żeby zdążyć otworzyć panel w telefonie.
- Panel w telefonie, strona Pedał: **„Pomiń kolumnę we wszystkich presetach”** zamiast „Kolumna”. To globalne
  pomijanie kolumny w pedale („Cab Bypass” na stronie ustawień), teraz pokazane tak samo: Wł. znaczy, że kolumna
  jest pomijana.
- **Przyciski płytki można przypisać**: strona Pedał, Przyciski. Lewy i prawy, wciśnięcie i przytrzymanie, każde
  z własną akcją, jak na 4.3B. Domyślnie lewy to poprzedni preset, a prawy następny.
- Wyłączone efekty są na ekranie szare, ale wyraźne; włączone mają ramkę w swoim kolorze.
- Panel w telefonie: w zakładce Brzmienie był pusty szary przycisk, a część wartości się nie pokazywała. Poprawione.

## Co nowego w 1.0.5 (poprzednio)

- **http://tonex.local od razu otwiera panel w telefonie.** Strona ustawień TonexOneController (Wi-Fi, MIDI,
  przyciski) jest pod http://tonex.local/index.html, a panel ma do niej link na dole strony Pedał.

## Ekran

Układ oficjalnego ekranu TonexOneController dla 1,69, w kolorach i fontach Sceny z 4.3B:

- numer presetu, duży i pomarańczowy, z „/ 20”,
- nazwa presetu na dużej karcie, największym fontem, w którym mieści się cała w dwóch liniach,
- tempo pedału z kropką, która zapala się na każde uderzenie,
- rząd efektów: Gate, Comp, Mod, Delay, Reverb, Amp i Cab, podświetlone swoim kolorem, gdy są włączone,
- czerwone BYPASS i znak Bluetooth, gdy kontroler MIDI jest połączony.

## Przyciski i MIDI

- Dwa przyciski płytki: poprzedni i następny preset, według ustawień na stronie głównej (http://tonex.local).
- M-Vave Chocolate: każdy jego przycisk można ustawić na następny, poprzedni, bypass, preset albo włączanie efektu.

## Panel w telefonie

W ciągu 3 minut od włączenia sterownika połącz się z Wi-Fi "TonexConfig" (hasło 12345678) i otwórz
http://tonex.local/stage (albo http://192.168.4.1/stage). Presety, brzmienie, efekty z modelami, ustawienia pedału, przyciski Chocolate i język panelu.

## Poprawki z edycji 4.3B, które tu są

- Najpierw czytany jest bieżący preset, więc sterownik jest gotowy po jednej odpowiedzi; reszta nazw dochodzi w tle.
- Zmiana presetu pokazuje się od razu, a szybkie naciśnięcia nie giną.

## Czego nie ma w firmware IK

- Brak tunera, loopera i freeze: oryginalny firmware nie ma do nich komend.
- Pedał nie wysyła nazw modeli brzmień.

## Instalacja

Na inny firmware wybierz **Pełne wgranie**. Kolejne wersje tego firmware: **Aktualizuj** zostawia ustawienia.

Ta wersja była testowana w symulatorze z modelem pedału, jeszcze nie na sprzęcie. Daj znać, co zauważysz.
