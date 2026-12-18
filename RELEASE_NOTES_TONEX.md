# ToneX Stage Controller 1.0.3

Released 18 December 2026, for the Waveshare ESP32-S3 4.3B. [Polska wersja niżej](#polski).

The touch interface of the OpenRig Controller for a ToneX One with the **original IK Multimedia firmware**.
Nothing has to be installed on the pedal.

## What is new in 1.0.3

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
  Tap the amp to choose its picture for this preset, from the 28 amps of the original TonexOneController.
- **Presets**: the 20 presets of the pedal.
- **Blocks**: Gate, Comp, EQ, Amp, Cab, Mod, Delay and Reverb. Tap to switch on or off, hold to change the
  model and its settings.
- **Tone**: Gain, Bass, Mid, Treble, Volume, Presence and Depth.
- **Pedal**: input level, master volume, tempo, bypass, cabinet, direct monitoring, shared or preset tempo,
  button assignments (footswitches and M-Vave Chocolate) and the language.

The phone panel is the same as with OpenRig: join the Wi-Fi "TonexConfig" (password 12345678) within a minute of
starting the controller and open http://tonex.local/openrig. The pins of external footswitches are set there.

## The display stays on

The check of the backlight chip from OpenRig Controller 1.1.1 is included: after a dip of the supply voltage the
display is switched on again within a second. Phone panel, Pedal page, Power and display shows how often that
happened. Use a separate 9 V supply with at least 1 A.

## What the IK firmware does not offer

- No tuner, looper or freeze: the original firmware has no commands for them.
- The pedal does not send the names of the tone models, so the Stage shows the preset names and the amp picture
  that you choose.

## Installing

- Over OpenRig Controller or other firmware: choose **Full install**. Settings and button assignments start
  from the defaults.
- Later versions of ToneX Stage Controller: **Update** keeps the settings.

To go back to the OpenRig Controller install its uploader again, with Full install.

This version was tested in a simulator with a model of the pedal, not yet on the hardware. Please report what you
find.

---

# Polski

Wydanie z 18 grudnia 2026 dla Waveshare ESP32-S3 4.3B.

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

Dotykowy interfejs OpenRig Controller dla ToneX One z **oryginalnym firmware IK Multimedia**. Na pedale nie trzeba
niczego instalować.

## Strony

- **Scena**: numer i nazwa presetu, obrazek wzmacniacza, Gain, Bass, Mid, Treble i Volume oraz efekty jako
  obrazki w kolejności sygnału. Przesunięcie w lewo lub w prawo zmienia preset.
  Dotknięcie wartości otwiera duży suwak z - i +, dotknięcie efektu włącza go lub wyłącza.
  Dotknięcie wzmacniacza pozwala wybrać jego obrazek dla tego presetu, spośród 28 wzmacniaczy z oryginalnego
  TonexOneController.
- **Presety**: 20 presetów pedału.
- **Efekty**: Gate, Comp, EQ, Amp, Cab, Mod, Delay i Reverb. Dotknięcie włącza lub wyłącza, przytrzymanie
  otwiera model i jego ustawienia.
- **Brzmienie**: Gain, Bass, Mid, Treble, Volume, Presence i Depth.
- **Pedał**: poziom wejścia, głośność główna, tempo, bypass, kolumna, odsłuch bezpośredni, tempo wspólne lub
  z presetu, przypisanie przycisków (footswitche i M-Vave Chocolate) oraz język.

Panel w telefonie działa tak jak z OpenRig: w ciągu minuty od włączenia sterownika połącz się z Wi-Fi
"TonexConfig" (hasło 12345678) i otwórz http://tonex.local/openrig. Tam ustawia się piny zewnętrznych footswitchy.

## Ekran nie gaśnie

Zawiera kontrolę układu podświetlenia z OpenRig Controller 1.1.1: po spadku napięcia zasilania ekran włącza się
z powrotem w ciągu sekundy. Panel w telefonie, strona Pedał, Zasilanie i ekran pokazuje, ile razy to nastąpiło.
Użyj osobnego zasilacza 9 V, minimum 1 A.

## Czego nie ma w firmware IK

- Brak tunera, loopera i freeze: oryginalny firmware nie ma do nich komend.
- Pedał nie wysyła nazw modeli brzmień, więc Scena pokazuje nazwy presetów i wybrany przez Ciebie obrazek
  wzmacniacza.

## Instalacja

- Na OpenRig Controller lub inny firmware: wybierz **Pełne wgranie**. Ustawienia i przypisania przycisków
  wracają do domyślnych.
- Kolejne wersje ToneX Stage Controller: **Aktualizuj** zostawia ustawienia.

Powrót do OpenRig Controller: uruchom jego uploader i wybierz Pełne wgranie.

Ta wersja była testowana w symulatorze z modelem pedału, jeszcze nie na sprzęcie. Daj znać, co zauważysz.
