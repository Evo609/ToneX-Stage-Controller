# ToneX Stage Controller 1.1.7

Released 25 December 2026, for the Waveshare ESP32-S3 4.3B. [Polska wersja niżej](#polski).

A do-it-yourself touch controller for a ToneX One, a ToneX One+ or the big TONEX Pedal with the **original IK
Multimedia firmware**. Nothing has to be installed on the pedal. Unofficial, not made or endorsed by IK Multimedia.

## What is new in 1.1.7

- **Three pedals, one firmware.** The controller recognises the pedal on its own and changes the screen to match:

  | Pedal | Presets on the screen | Tested |
  |---|---|---|
  | ToneX One | 20, numbered 1 to 20 | the pedal this project is made for |
  | **ToneX One+** (new) | 20, numbered 1 to 20, no banks | **not yet confirmed on a real pedal**, please report |
  | **TONEX Pedal** (new) | 150 in banks, 00A to 49C | on a real pedal, by a user |

- **SYNC for both delays and all five modulations.** Hold the effect and tap **SYNC**: the first bar then chooses a note
  from 1/32 to 1/1 that follows the tempo. D is dotted, T is a triplet.
- **The numbers of the pedal.** 58 BPM is shown as 58, Gain as 0.0 to 10.0, and the effects show dB, ms, Hz and %.
  Plus and minus move by 0.1. Tap tempo sends whole BPM.
- **PRE / POST** for the gate, compressor, modulation, delay and reverb, next to the ON button.
- **Fixed: Tempo** had its two choices the wrong way round. It now says **GLOBAL** (one tempo for all presets) or
  **PRESET**.
- **"Global Cab Bypass" in place of "Cabinet"** on the settings page. **ON now means that the cabinet is bypassed**,
  the opposite of before.
- The button on the Tone page is **FREQ** and its page is **EQ FREQ**. BIG view: a larger tempo that is not cut off. An
  effect opens without a flash of the last one.
- **The name of the preset is as large as it fits**, in eight sizes instead of three.
- **The phone panel** (http://tonex.local/stage) shows the same numbers as the screen, the banks of a TONEX Pedal and all of
  its 150 presets, SYNC with the note, PRE / POST and the name of the pedal.

Good to know:

- **TONEX Pedal:** changes are not saved by themselves. To save, press MODEL and PRESET together on the pedal. Bypass and
  direct monitoring cannot be switched from the controller. The names of 150 presets take a moment to load after the start.
- The Android app (1.0.10) works as before with a ToneX One, but still shows 0 to 100 and may show the tempo 1 BPM off. It
  does not know the banks of a TONEX Pedal yet: it numbers its presets 1 to 150. It has not been checked with a ToneX One+.
- If a preset does not change on a ToneX One+, or something else looks wrong, please write which mode the pedal is in
  (Dual or Stomp).

**Thank you** to [bee_eom](https://www.instagram.com/bee_eom/) (Instagram) for testing on a real TONEX Pedal and for the very
accurate suggestions. Much of this version comes from them.

## What was new in 1.1.6

- **EQ is back, on the Tone page.** The **EQ** button opens **Bass Freq, Mid Q, Mid Freq and Treble Freq**, with a
  **PRE/POST** button and **DEFAULT**, which sets 300 Hz, 0.7, 750 Hz and 1900 Hz (the start values of the firmware,
  not the ones saved in your preset).
- **Bypass is shown only when it is on**: the ACTIVE button is gone, a red **BYPASSED** lies over the preset name
  while the pedal is bypassed. Tap it to end the bypass.

## What was new in 1.1.5

- **Fixed: values jumping back** when you press + or - fast in the panel, or drag a value. The screen showed an
  older value of the pedal for a moment and the next presses started from it. Now it keeps what you set for a
  moment, and **the small bar under the panel follows the panel**.
- **Fixed: changes lost on the way to the pedal.** The queue to the pedal holds 10 messages and dropped the newest
  one when full, and a tap back to the old value was taken for "no change". A change now waits for room in the
  queue, so **the last value always reaches the pedal**.
- **The EQ is no longer a block.** The ToneX has no switch for its EQ, so the tile with an ON that did nothing is
  gone from the Stage and the Blocks page. Bass, Mid and Treble stay on the Stage and Tone pages. The frequencies
  and Mid Q of the EQ are not offered any more.

## What was new in 1.1.4

- **Two Stage views, chosen in the settings (the cog)**: **PEDALS** is the Stage as before. **BIG** shows a huge
  preset number, the **name of the preset** where the amp was, the **tempo with a dot that lights on every beat**
  and the five bars of Gain, Bass, Mid, Treble and Volume. It is made to be read from a distance on a dark stage.
  Swiping left or right changes the preset in both views. The choice is kept after a restart.
- **Smoother preset changes**: the slide and the flash of the name were the heaviest drawing the display did.
  They are gone, the new preset is drawn at once, and fast scrolling through the presets feels much lighter.
  In the simulator a preset change in PEDALS draws about 8 times fewer pixels than before; on the controller it is clearly
  smoother.
- **The Pedal page is now the Settings page (a cog)**, and the four other tabs have bigger names.
  The page itself is unchanged, with the new choice of the Stage view.
- **A new screen while there is no pedal**: a USB symbol with "Waiting for the pedal" or "Connecting...", and the
  Wi-Fi and Bluetooth icons below, in place of the half empty Stage.

## What was new in 1.1.3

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
- **Presets**: the 20 presets of a ToneX One or One+, or the 150 presets of a TONEX Pedal.
- **Blocks**: Gate, Comp, Amp, Cab, Mod, Delay and Reverb. Tap to switch on or off, hold to change the
  model and its settings.
- **Tone**: Gain, Bass, Mid, Treble, Volume, Presence and Depth, and the FREQ button for the EQ frequencies.
- **Settings (the cog)**: the Stage view (PEDALS or BIG), input level, master volume, tempo, bypass, global cab
  bypass, direct monitoring, global or preset tempo, button assignments (footswitches and M-Vave Chocolate), the Wi-Fi
  and the language.

Phone panel: join the Wi-Fi "TonexConfig" (password 12345678) within 3 minutes of
starting the controller and open http://tonex.local/stage. The pins of external footswitches are set there.

## The display stays on

The backlight chip is checked every second: after a dip of the supply voltage the
display is switched on again within a second. Phone panel, Pedal page, Power and display shows how often that
happened. Use a separate 9 V supply with at least 1 A.

## What the IK firmware does not offer

- No looper or freeze: the original firmware has no commands for them. The tuner is not shown either; the ToneX One+ has
  its own.
- The pedal does not send the names of the tone models, so the Stage shows the preset names and the amp picture
  that you choose.

## Installing

- Over other firmware: choose **Full install**. Settings and button assignments start
  from the defaults.
- Later versions of ToneX Stage Controller: **Update** keeps the settings.

To go back to other firmware, install it with its own tool.

The new parts of 1.1.7 were tried as a test build with a TONEX Pedal before the release. The ToneX One+ is untested. Please
report what you find.

---

# Polski

Wydanie z 25 grudnia 2026 dla Waveshare ESP32-S3 4.3B.

## Co nowego w 1.1.7

- **Trzy pedały, jedno firmware.** Sterownik sam rozpoznaje pedał i dopasowuje ekran:

  | Pedał | Presety na ekranie | Sprawdzone |
  |---|---|---|
  | ToneX One | 20, numery od 1 do 20 | pedał, dla którego powstał ten projekt |
  | **ToneX One+** (nowość) | 20, numery od 1 do 20, bez banków | **jeszcze niepotwierdzone na prawdziwym pedale**, daj znać |
  | **TONEX Pedal** (nowość) | 150 w bankach, od 00A do 49C | na prawdziwym pedale, przez użytkownika |

- **SYNC w obu delayach i wszystkich pięciu modulacjach.** Przytrzymaj efekt i dotknij **SYNC**: pierwszy suwak wybiera
  wtedy nutę od 1/32 do 1/1, która idzie za tempem. D to nuta z kropką, T to triola.
- **Liczby takie jak w pedale.** 58 BPM to 58, Gain jest od 0,0 do 10,0, a efekty pokazują dB, ms, Hz i %. Plus i minus
  zmieniają o 0,1. Tap tempo wysyła pełne BPM.
- **PRE / POST** dla bramki, kompresora, modulacji, delaya i reverbu, obok przycisku ON.
- **Poprawka: Tempo** miało zamienione dwa ustawienia. Teraz jest **GLOBALNE** (jedno tempo dla wszystkich presetów)
  albo **PRESET**.
- **„Globalny bypass kolumny” zamiast „Kolumna”** w ustawieniach. **ON oznacza teraz, że kolumna jest wyłączona**,
  odwrotnie niż dotąd.
- Przycisk na stronie Brzmienie to **FREQ**, a jego strona to **EQ FREQ**. Widok BIG: większe tempo, które nie jest ucięte.
  Efekt otwiera się bez mignięcia poprzedniego.
- **Nazwa presetu jest tak duża, jak się mieści**, w ośmiu rozmiarach zamiast trzech.
- **Panel w telefonie** (http://tonex.local/stage) pokazuje te same liczby co ekran, banki TONEX Pedal i wszystkie jego 150
  presetów, SYNC z wyborem nuty, PRE / POST i nazwę pedału.

Warto wiedzieć:

- **TONEX Pedal:** zmiany nie zapisują się same. Żeby zapisać, naciśnij na pedale razem MODEL i PRESET. Bypassu i odsłuchu
  bezpośredniego nie przełączysz ze sterownika. Nazwy 150 presetów wczytują się przez chwilę po starcie.
- Aplikacja na Androida (1.0.10) działa z ToneX One jak dotąd, ale nadal pokazuje 0–100 i może różnić się o 1 BPM. Nie zna
  jeszcze banków TONEX Pedal: numeruje jego presety od 1 do 150. Z ToneX One+ nie była sprawdzana.
- Jeśli na ToneX One+ preset się nie zmienia albo coś innego nie działa, napisz, w jakim trybie jest pedał (Dual czy Stomp).

**Dziękuję** [bee_eom](https://www.instagram.com/bee_eom/) (Instagram) za testy na prawdziwym TONEX Pedal i bardzo trafne
poprawki. Duża część tej wersji powstała dzięki nim.

## Co nowego w 1.1.6 (poprzednio)

- **EQ wraca, na stronie Brzmienie.** Przycisk **EQ** otwiera **Bass Freq, Mid Q, Mid Freq i Treble Freq**, z
  przyciskiem **PRE/POST** i **DEFAULT**, który ustawia 300 Hz, 0,7, 750 Hz i 1900 Hz (wartości startowe firmware,
  nie te zapisane w presecie).
- **Bypass widać tylko wtedy, gdy jest włączony**: przycisk ACTIVE zniknął, czerwony napis **BYPASSED** leży na
  nazwie presetu, dopóki pedał jest w bypassie. Stuknięcie go wyłącza.

## Co nowego w 1.1.5 (poprzednio)

- **Poprawione: wartości skaczące wstecz** przy szybkim naciskaniu + i - w panelu albo przeciąganiu wartości. Ekran
  na chwilę pokazywał starszą wartość z pedału, a kolejne naciśnięcia liczyły się od niej. Teraz przez chwilę
  trzyma to, co ustawiłeś, a **mały pasek pod panelem idzie za panelem**.
- **Poprawione: zmiany ginące w drodze do pedału.** Kolejka do pedału mieści 10 wiadomości i przy zapełnieniu gubiła
  najnowszą, a powrót do starej wartości był brany za „bez zmiany”. Zmiana czeka teraz na miejsce w kolejce, więc
  **ostatnia wartość zawsze dochodzi do pedału**.
- **EQ nie jest już blokiem.** ToneX nie ma przełącznika swojego EQ, więc kafelek z ON, który nic nie robił, zniknął
  ze Sceny i ze strony Efekty. Bass, Mid i Treble zostają na Scenie i na stronie Brzmienie. Częstotliwości i Mid Q
  EQ nie są już oferowane.

## Co nowego w 1.1.4 (poprzednio)

- **Dwa widoki Sceny, wybierane w ustawieniach (koło zębate)**: **PEDALS** to Scena jak dotąd. **BIG** pokazuje
  ogromny numer presetu, **nazwę presetu** w miejscu wzmacniacza, **tempo z kropką, która zapala się na każde
  uderzenie** oraz pięć pasków Gain, Bass, Mid, Treble i Volume. Jest zrobiony do odczytu z daleka na ciemnej
  scenie. Przesunięcie w lewo lub w prawo zmienia preset w obu widokach. Wybór zostaje po restarcie.
- **Płynniejsza zmiana presetu**: przesuwanie i błysk nazwy były najcięższym rysowaniem na wyświetlaczu.
  Zniknęły, nowy preset pojawia się od razu, a szybkie przewijanie presetów jest dużo lżejsze.
  W symulatorze zmiana presetu w PEDALS rysuje około 8 razy mniej pikseli niż wcześniej, na sterowniku jest wyraźnie płynniej.
- **Strona Pedał to teraz Ustawienia (koło zębate)**, a cztery pozostałe zakładki mają większe nazwy.
  Sama strona bez zmian, doszedł wybór widoku Sceny.
- **Nowy ekran, gdy nie ma pedału**: symbol USB z napisem „Czekam na pedał” lub „Łączę...” oraz ikonki Wi-Fi
  i Bluetooth, zamiast na wpół pustej Sceny.

## Co nowego w 1.1.3 (poprzednio)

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

Dotykowy sterownik do samodzielnego zbudowania, dla ToneX One, ToneX One+ i TONEX Pedal z **oryginalnym firmware IK
Multimedia**. Na pedale nie trzeba
niczego instalować.

## Strony

- **Scena**: numer i nazwa presetu, obrazek wzmacniacza, Gain, Bass, Mid, Treble i Volume oraz efekty jako
  obrazki w kolejności sygnału. Przesunięcie w lewo lub w prawo zmienia preset.
  Dotknięcie wartości otwiera duży suwak z - i +, dotknięcie efektu włącza go lub wyłącza.
  Przytrzymanie wzmacniacza pozwala wybrać jego obrazek dla tego presetu, spośród 28 wzmacniaczy z oryginalnego
  TonexOneController.
- **Presety**: 20 presetów ToneX One lub One+ albo 150 presetów TONEX Pedal.
- **Efekty**: Gate, Comp, Amp, Cab, Mod, Delay i Reverb. Dotknięcie włącza lub wyłącza, przytrzymanie
  otwiera model i jego ustawienia.
- **Brzmienie**: Gain, Bass, Mid, Treble, Volume, Presence i Depth oraz przycisk FREQ dla częstotliwości EQ.
- **Ustawienia (koło zębate)**: widok Sceny (PEDALS lub BIG), poziom wejścia, głośność główna, tempo, bypass,
  globalny bypass kolumny, odsłuch bezpośredni, tempo globalne lub z presetu, przypisanie przycisków (footswitche i M-Vave Chocolate),
  Wi-Fi oraz język.

Panel w telefonie: w ciągu 3 minut od włączenia sterownika połącz się z Wi-Fi
"TonexConfig" (hasło 12345678) i otwórz http://tonex.local/stage. Tam ustawia się piny zewnętrznych footswitchy.

## Ekran nie gaśnie

Sterownik co sekundę sprawdza układ podświetlenia: po spadku napięcia zasilania ekran włącza się
z powrotem w ciągu sekundy. Panel w telefonie, strona Pedał, Zasilanie i ekran pokazuje, ile razy to nastąpiło.
Użyj osobnego zasilacza 9 V, minimum 1 A.

## Czego nie ma w firmware IK

- Brak loopera i freeze: oryginalny firmware nie ma do nich komend. Tunera też tu nie ma; ToneX One+ ma własny.
- Pedał nie wysyła nazw modeli brzmień, więc Scena pokazuje nazwy presetów i wybrany przez Ciebie obrazek
  wzmacniacza.

## Instalacja

- Na inny firmware: wybierz **Pełne wgranie**. Ustawienia i przypisania przycisków
  wracają do domyślnych.
- Kolejne wersje ToneX Stage Controller: **Aktualizuj** zostawia ustawienia.

Powrót do innego firmware: wgraj go jego własnym narzędziem.

Nowe rzeczy z 1.1.7 sprawdzono przed wydaniem jako wersję testową z TONEX Pedal. ToneX One+ jest niesprawdzony. Daj znać,
co zauważysz.
