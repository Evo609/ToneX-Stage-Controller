# ToneX Stage Controller 1.1.3

Released 19 December 2026, for the Waveshare ESP32-S3 4.3B. [Polska wersja niżej](#polski).

A touch controller for a ToneX One with the **original IK Multimedia firmware**.
Nothing has to be installed on the pedal.

## What is new in 1.1.3

- **Wi-Fi icon on the Stage**, beside the Bluetooth one: grey when the Wi-Fi is off, white when it is on and waits
  for a phone, **green when a phone is connected**.
- **Wi-Fi switch on the Pedal page** (fifth switch, beside Tempo): switches the Wi-Fi of the controller on or off at
  once, without a restart. Switched on again, it stays on for 3 minutes for a phone to connect, as after start.
- **Both footswitches held for 3 seconds** also switch the Wi-Fi on or off.
- For the app: the command "n 0" (POST /stage/set) switches the Wi-Fi off, "n 1" on.

## What was new in 1.1.2

- **Fixed: the effect editor of the app said the firmware has no /stage/catalog.** The catalog of 1.1.1 did not
  follow the format the app reads (CATALOG.md of the app, version 1): categories by name, ids up to 127. It does
  now. The parameters of the editor have the ids 28 to 121 in /stage/state and in "p id value"; Pre/Post, Sync
  and Ping-pong come as buttons.

## What was new in 1.1.1

- **Effect editor for the ToneX Stage app**: GET /stage/catalog lists, for every block (gate, comp, eq, mod,
  delay, reverb, amp, cab), its models and all of their parameters: id, name, type, range and unit, and the id of
  the parameter that chooses the model. /stage/state now also carries every parameter of the editor, and "p id value" sets them: a range 0 to 127, a switch 0 or 1, a list (model, time signature) its number.
  Holding an effect tile in the app opens its editor.

## What was new in 1.1.0

This version prepares the controller for the **ToneX Stage app for Android**.

- **The Wi-Fi of the controller stays on while a phone is connected**, and for 90 seconds after the last phone
  left. Before, it went off as soon as the phone dropped off for a moment, which Android does when it scans.
- **Firmware updates over Wi-Fi**: the flash now holds two places for the firmware. The app sends a new firmware,
  the controller writes it next to the running one, checks it and starts it. Only a firmware for this board is
  taken.
- **Backup of the settings**: the app saves all settings (Wi-Fi, MIDI, buttons and M-Vave Chocolate, amp pictures
  of the presets, language) to a file on the phone and writes them back.
- **Phone panel: arrows next to the preset name, and a swipe left or right changes the preset**, as on the
  display. Empty preset slots are skipped.
- **Installing this version once from the computer**: because of the new flash layout, use the uploader once.
  "Update" keeps the settings. After that, updates can come over Wi-Fi.

## What was new in 1.0.11

- Fixed: preset 04 showed only "0". The 4 is the widest digit and the number wrapped to a hidden second line.
- A smoother preset change: the number, the name and the line under it come in one after another, land with a
  slight overshoot, and the number flashes a bright orange that fades back.
- The amp sits a little lower again, and the name a little further from the number.

## What was new in 1.0.10

- Stage: the preset number now spans from the top of the name to the tempo line, level with the text beside it.
- The Cab tile shows a drawn 2x12 cabinet (piping, grille cloth, two speakers) instead of a plain square.
- The amp sits a little lower.

## What was new in 1.0.9

- **New Stage layout**: a large preset number low on the left, the name on up to two lines beside it, under it
  "ToneX One  n / 20" and the tempo of the pedal with a dot that lights on every beat. The amp is larger, top
  right, without a frame. The five values are one bar row, and the effects are larger tiles in one row.
- **A preset change is visible at a glance**: the number and the name slide in from the side of the change
  (about 150 ms) and the number flashes light orange for a moment. The animation only moves and colours the text,
  it takes no extra picture memory.
- **The model under each effect**: "Plate", "Spring 2", "Chorus", "Tremolo", "Tape", "Digital", "VIR Cab"
  instead of only "Reverb" or "Mod". A switched on effect has a frame in its own colour.
- Phone panel, Pedal page: **the last MIDI message received** (channel, Program or Control Change, value), to
  check the M-Vave Chocolate or another MIDI controller (as in the 1.69 edition 1.0.8).
- Versions 1.0.7 and 1.0.8 were releases of the Waveshare 1.69 edition only; the 4.3B went from 1.0.6 to 1.0.9.

## What was new in 1.0.6

- **The Wi-Fi of the controller stays on for 3 minutes** after starting, instead of 1, to find the phone panel.
- Phone panel, Pedal page: **"Cab bypass, all presets"** instead of "Cabinet". It is the global cab bypass of the
  pedal (the "Cab Bypass" of the settings page), now shown the same way: On means the cab is left out.

## What was new in 1.0.5

- **http://tonex.local opens the phone panel at once.** The settings page of TonexOneController (Wi-Fi, MIDI,
  switches) is at http://tonex.local/index.html, and the panel links to it at the bottom of the Pedal page.

## What was new in 1.0.4

- **Fewer lost messages from the pedal**: the display is now started on the second processor core. On the first
  core its interrupts took time from the USB connection to the ToneX, and fast preset changes could lose messages
  (found by a contributor of TonexOneController, issue #475 there). This also helps the stability of the display.
- **New address of the phone panel: http://tonex.local/stage** (or http://192.168.4.1/stage).

## What was new in 1.0.3

- **Fixed: the memory for pictures ran out.** Every one of the 20 presets kept its own copy of the large amp
  picture, about 3 MB in all. Once the memory was full the amp choice stayed empty, the effect editor lost its
  texts, the display showed artefacts and froze, and the controller could restart. The pictures are now kept once
  per amp, and the large one only for the preset shown and its two neighbours, about 1 MB at most.
- Phone panel: it asks the controller again at once when you come back to it with the Back button.
- Uploader: the title no longer runs into the instructions.

## What was new in 1.0.2

- **Diagnostics for the pictures and the memory**: phone panel, Pedal page, Power and display now also shows how
  many pictures could not be loaded and why, and how much memory is free. If the amp choice is empty or the
  controller restarts, these lines and "Last start" say where to look.
- A switched off cab is dimmed with colours instead of transparency, which is lighter for the display.

## What was new in 1.0.1

- **Start is faster**: the controller reads the current preset first and is ready after one answer. The names of
  the other presets follow in the background.
- **Changing the preset is quicker to see**: the screen shows the new preset at once and fast taps are not lost.
- **Choosing the model**: hold an effect and a row of buttons above the settings picks Chorus, Tremolo, Phaser,
  Flanger or Rotary (Mod), the Spring 1 to 4, Room or Plate (Reverb), Digital or Tape (Delay) and the cabinet.
- Phone panel and screen: Master volume now rounds as the pedal does.

## The pages

- **Stage**: preset number and name, the picture of the amp, Gain, Bass, Mid, Treble and Volume, and the effects
  as pictures in the order of the signal. Swipe left or right for the next or previous preset.
  Tap a value for a large slider with - and +, tap an effect to switch it on or off.
  Hold the amp to choose its picture for this preset, from the 28 amps of the original TonexOneController.
- **Presets**: the 20 presets of the pedal.
- **Blocks**: Gate, Comp, EQ, Amp, Cab, Mod, Delay and Reverb. Tap to switch on or off, hold to change the
  model and its settings.
- **Tone**: Gain, Bass, Mid, Treble, Volume, Presence and Depth.
- **Pedal**: input level, master volume, tempo, bypass, cabinet, direct monitoring, shared or preset tempo,
  button assignments (footswitches and M-Vave Chocolate) and the language.

Phone panel: join the Wi-Fi "TonexConfig" (password 12345678) within 3 minutes of
starting the controller and open http://tonex.local/stage. The pins of external footswitches are set there.

## The display stays on

The backlight chip is checked every second: after a dip of the supply voltage the
display is switched on again within a second. Phone panel, Pedal page, Power and display shows how often that
happened. Use a separate 9 V supply with at least 1 A.

## What the IK firmware does not offer

- No tuner, looper or freeze: the original firmware has no commands for them.
- The pedal does not send the names of the tone models, so the Stage shows the preset names and the amp picture
  that you choose.

## Installing

- Over other firmware: choose **Full install**. Settings and button assignments start
  from the defaults.
- Later versions of ToneX Stage Controller: **Update** keeps the settings.

To go back to other firmware, install it with its own tool.

This version was tested in a simulator with a model of the pedal, not yet on the hardware. Please report what you
find.

---

# Polski

Wydanie z 19 grudnia 2026 dla Waveshare ESP32-S3 4.3B.

## Co nowego w 1.1.3

- **Ikonka Wi-Fi na Scenie** obok Bluetooth: szara, gdy Wi-Fi jest wyłączone, biała, gdy jest włączone i czeka
  na telefon, **zielona, gdy telefon jest połączony**.
- **Przełącznik Wi-Fi na stronie Pedał** (piąty, obok Tempo): od razu włącza lub wyłącza Wi-Fi sterownika, bez
  restartu. Po ponownym włączeniu czeka 3 minuty na telefon, tak jak po starcie.
- **Przytrzymanie obu przycisków nożnych przez 3 sekundy** też włącza lub wyłącza Wi-Fi.
- Dla aplikacji: komenda „n 0” (POST /stage/set) wyłącza Wi-Fi, „n 1” włącza.

## Co nowego w 1.1.2 (poprzednio)

- **Poprawione: edytor efektów w aplikacji pisał, że firmware nie ma /stage/catalog.** Katalog z 1.1.1 nie miał
  formatu, który czyta aplikacja (CATALOG.md aplikacji, wersja 1): kategorie po nazwie, numery do 127. Teraz ma.
  Parametry edytora mają numery 28–121 w /stage/state i w „p numer wartość”; Pre/Post, Sync i Ping-pong są
  przyciskami.

## Co nowego w 1.1.1 (poprzednio)

- **Edytor efektów dla aplikacji ToneX Stage**: GET /stage/catalog podaje dla każdego bloku (gate, comp, eq, mod,
  delay, reverb, amp, cab) jego modele i wszystkie ich parametry: numer, nazwę, typ, zakres i jednostkę, oraz numer
  parametru, który wybiera model. /stage/state zwraca teraz wszystkie parametry edytora, a „p numer
  wartość” je ustawia: suwak 0–127, przełącznik 0 lub 1, lista (model, metrum) jej numer. Przytrzymanie kafelka
  efektu w aplikacji otwiera jego edytor.

## Co nowego w 1.1.0 (poprzednio)

Ta wersja przygotowuje sterownik do **aplikacji ToneX Stage na Androida**.

- **Wi-Fi sterownika działa, dopóki telefon jest połączony**, i jeszcze 90 sekund po odłączeniu ostatniego
  telefonu. Wcześniej gasło, gdy telefon na chwilę się rozłączył, co Android robi przy skanowaniu sieci.
- **Aktualizacja firmware przez Wi-Fi**: flash ma teraz dwa miejsca na firmware. Aplikacja wysyła nową wersję,
  sterownik zapisuje ją obok działającej, sprawdza i uruchamia. Przyjmuje tylko firmware dla tej płytki.
- **Kopia ustawień**: aplikacja zapisuje wszystkie ustawienia (Wi-Fi, MIDI, przyciski i M-Vave Chocolate, obrazki
  wzmacniaczy presetów, język) do pliku w telefonie i potrafi je przywrócić.
- **Panel w telefonie: strzałki przy nazwie presetu, a przesunięcie palcem w lewo lub w prawo zmienia preset**,
  jak na ekranie. Puste miejsca są pomijane.
- **Tę wersję trzeba raz wgrać z komputera**: przez nowy układ flasha użyj programu do wgrywania.
  „Aktualizuj” zachowuje ustawienia. Kolejne wersje można już wgrywać przez Wi-Fi.

## Co nowego w 1.0.11 (poprzednio)

- Poprawione: przy presecie 04 było widać samo „0”. Czwórka jest najszerszą cyfrą i numer zawijał się do
  niewidocznej drugiej linii.
- Płynniejsza zmiana presetu: numer, nazwa i linia pod nią wjeżdżają jedno po drugim, z lekkim dobiciem, a numer
  rozbłyska jasnym pomarańczem, który wraca do zwykłego koloru.
- Wzmacniacz jest jeszcze odrobinę niżej, a nazwa odrobinę dalej od numeru.

## Co nowego w 1.0.10 (poprzednio)

- Scena: numer presetu sięga od góry nazwy do linii tempa, równo z tekstem obok.
- Kafelek Cab pokazuje narysowaną kolumnę 2x12 (obszycie, maskownica, dwa głośniki) zamiast pustego kwadratu.
- Wzmacniacz jest odrobinę niżej.

## Co nowego w 1.0.9 (poprzednio)

- **Nowy układ Sceny**: duży numer presetu nisko po lewej, obok nazwa w maksymalnie dwóch liniach, pod nią
  „ToneX One  n / 20” oraz tempo pedału z kropką, która zapala się na każde uderzenie. Wzmacniacz jest większy,
  w prawym górnym rogu, bez ramki. Pięć wartości tworzy jeden rząd pasków, a efekty to większe kafelki w jednym
  rzędzie.
- **Zmianę presetu widać kątem oka**: numer i nazwa wjeżdżają od strony zmiany (około 150 ms), a numer na chwilę
  rozbłyska jasnym pomarańczem. Animacja tylko przesuwa i koloruje tekst, nie zajmuje dodatkowej pamięci na obrazki.
- **Model pod każdym efektem**: „Plate”, „Spring 2”, „Chorus”, „Tremolo”, „Tape”, „Digital”, „VIR Cab” zamiast
  samego „Reverb” czy „Mod”. Włączony efekt ma ramkę w swoim kolorze.
- Panel w telefonie, strona Pedał: **ostatni odebrany komunikat MIDI** (kanał, Program lub Control Change,
  wartość), do sprawdzenia M-Vave Chocolate lub innego kontrolera MIDI (jak w wersji 1.69, wydanie 1.0.8).
- Wersje 1.0.7 i 1.0.8 były wydaniami tylko dla Waveshare 1.69; 4.3B przeszło z 1.0.6 na 1.0.9.

## Co nowego w 1.0.6 (poprzednio)

- **Wi-Fi sterownika działa 3 minuty** od włączenia zamiast 1, żeby zdążyć otworzyć panel w telefonie.
- Panel w telefonie, strona Pedał: **„Pomiń kolumnę we wszystkich presetach”** zamiast „Kolumna”. To globalne
  pomijanie kolumny w pedale („Cab Bypass” na stronie ustawień), teraz pokazane tak samo: Wł. znaczy, że kolumna
  jest pomijana.

## Co nowego w 1.0.5 (poprzednio)

- **http://tonex.local od razu otwiera panel w telefonie.** Strona ustawień TonexOneController (Wi-Fi, MIDI,
  przyciski) jest pod http://tonex.local/index.html, a panel ma do niej link na dole strony Pedał.

## Co nowego w 1.0.4 (poprzednio)

- **Mniej zgubionych wiadomości z pedału**: ekran działa teraz na drugim rdzeniu procesora. Na pierwszym jego
  przerwania zabierały czas połączeniu USB z ToneX, a przy szybkim przełączaniu presetów wiadomości mogły ginąć
  (odkryte w projekcie TonexOneController, zgłoszenie #475). Pomaga to też stabilności ekranu.
- **Nowy adres panelu w telefonie: http://tonex.local/stage** (albo http://192.168.4.1/stage).

## Co nowego w 1.0.3

- **Naprawione: kończyła się pamięć na obrazki.** Każdy z 20 presetów trzymał własną kopię dużego obrazka
  wzmacniacza, razem około 3 MB. Gdy pamięć się zapełniła, okno wyboru wzmacniacza było puste, edytor efektu tracił
  napisy, na ekranie pojawiały się artefakty, ekran zamarzał, a sterownik mógł się zrestartować. Teraz każdy
  wzmacniacz jest w pamięci raz, a duży obrazek tylko dla bieżącego presetu i dwóch sąsiednich, najwyżej około 1 MB.
- Panel w telefonie: po powrocie przyciskiem Wstecz od razu łączy się ze sterownikiem.
- Uploader: tytuł nie nachodzi już na instrukcję.

## Co nowego w 1.0.2

- **Diagnostyka obrazków i pamięci**: panel w telefonie, strona Pedał, Zasilanie i ekran pokazuje teraz także, ile
  obrazków nie udało się wczytać i dlaczego, oraz ile pamięci jest wolnej. Gdy wybór wzmacniacza jest pusty albo
  sterownik się restartuje, te wiersze i „Ostatni start” wskazują, gdzie szukać.
- Wyłączona kolumna jest przyciemniana kolorami zamiast przezroczystością, co mniej obciąża ekran.

## Co nowego w 1.0.1

- **Szybszy start**: sterownik czyta najpierw bieżący preset i jest gotowy po jednej odpowiedzi. Nazwy pozostałych
  presetów dochodzą w tle.
- **Szybsza zmiana presetu**: ekran od razu pokazuje nowy preset, a szybkie dotknięcia nie giną.
- **Wybór modelu**: przytrzymaj efekt, a rząd przycisków nad ustawieniami wybierze Chorus, Tremolo, Phaser,
  Flanger lub Rotary (Mod), Spring 1 do 4, Room lub Plate (Reverb), Digital lub Tape (Delay) oraz kolumnę.
- Panel w telefonie i ekran: głośność główna zaokrągla się tak jak w pedale.

Dotykowy sterownik dla ToneX One z **oryginalnym firmware IK Multimedia**. Na pedale nie trzeba
niczego instalować.

## Strony

- **Scena**: numer i nazwa presetu, obrazek wzmacniacza, Gain, Bass, Mid, Treble i Volume oraz efekty jako
  obrazki w kolejności sygnału. Przesunięcie w lewo lub w prawo zmienia preset.
  Dotknięcie wartości otwiera duży suwak z - i +, dotknięcie efektu włącza go lub wyłącza.
  Przytrzymanie wzmacniacza pozwala wybrać jego obrazek dla tego presetu, spośród 28 wzmacniaczy z oryginalnego
  TonexOneController.
- **Presety**: 20 presetów pedału.
- **Efekty**: Gate, Comp, EQ, Amp, Cab, Mod, Delay i Reverb. Dotknięcie włącza lub wyłącza, przytrzymanie
  otwiera model i jego ustawienia.
- **Brzmienie**: Gain, Bass, Mid, Treble, Volume, Presence i Depth.
- **Pedał**: poziom wejścia, głośność główna, tempo, bypass, kolumna, odsłuch bezpośredni, tempo wspólne lub
  z presetu, przypisanie przycisków (footswitche i M-Vave Chocolate) oraz język.

Panel w telefonie: w ciągu 3 minut od włączenia sterownika połącz się z Wi-Fi
"TonexConfig" (hasło 12345678) i otwórz http://tonex.local/stage. Tam ustawia się piny zewnętrznych footswitchy.

## Ekran nie gaśnie

Sterownik co sekundę sprawdza układ podświetlenia: po spadku napięcia zasilania ekran włącza się
z powrotem w ciągu sekundy. Panel w telefonie, strona Pedał, Zasilanie i ekran pokazuje, ile razy to nastąpiło.
Użyj osobnego zasilacza 9 V, minimum 1 A.

## Czego nie ma w firmware IK

- Brak tunera, loopera i freeze: oryginalny firmware nie ma do nich komend.
- Pedał nie wysyła nazw modeli brzmień, więc Scena pokazuje nazwy presetów i wybrany przez Ciebie obrazek
  wzmacniacza.

## Instalacja

- Na inny firmware: wybierz **Pełne wgranie**. Ustawienia i przypisania przycisków
  wracają do domyślnych.
- Kolejne wersje ToneX Stage Controller: **Aktualizuj** zostawia ustawienia.

Powrót do innego firmware: wgraj go jego własnym narzędziem.

Ta wersja była testowana w symulatorze z modelem pedału, jeszcze nie na sprzęcie. Daj znać, co zauważysz.
