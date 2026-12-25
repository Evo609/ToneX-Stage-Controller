## ToneX Stage for Android 1.0.11

This release is only the Android app (APK). The controller firmware (4.3B and 1.69″) is in separate releases on the Releases page.

Android 10 or newer. [Polska wersja niżej](#polski).

The app of the ToneX Stage Controller (Waveshare ESP32-S3 4.3B and the 1.69 inch edition). It needs the
controller firmware **1.1.0 or newer**; the effect editor needs **1.1.2 or newer**, and switching the controller's
Wi-Fi off from the app needs **1.1.3**.

**New since 1.0.10**

For the controller firmware **1.1.7** (4.3B). With older firmware, and with the 1.69″ edition, the app works exactly as before.

- **Numbers like on the pedal.** Gain, Bass, Mid, Treble, Volume, Presence and Depth show 0.0-10.0 on the Stage bars,
  in the big slider and in the amp editor. *-* and *+* move by 0.1. The tempo comes from the pedal.
- **Name of the pedal.** The Stage shows the name sent by the controller (ToneX One, ToneX One+ or ToneX Pedal).
- **ToneX Pedal with 150 presets.** Presets are shown as bank and letter (00A-49C) on the Stage, in the setlist,
  in the preset list and in the picture picker. The list scrolls fast and opens at the current preset. The app hints
  that saving on the pedal is done with MODEL + PRESET, and hides the bypass and direct monitoring that this pedal
  does not have. ToneX One and One+ keep numbers 1-20.
- **Effect editor.** Delay and modulation have a SYNC button; when it is on you choose a note (1/32 to 1/1, with
  dotted and triplet) instead of Time, Rate or Speed. Blocks that can be placed before or after the amp have PRE and
  POST buttons.

Install: download `ToneX-Stage-1.0.11.apk` and allow installation from this source when Android asks. If Play Protect
warns, open *More details* and choose *Install anyway*. Earlier versions were signed with the same key, so it
installs over them. Check the file against `SHA256SUMS-app-1.0.11.txt`.

The only internet address the app contacts is github.com, to look for new releases and fetch their files; it sends
nothing about you to the author or to anyone else. See [PRIVACY.md](android/ToneXStage/PRIVACY.md).
Independent project, not affiliated with IK Multimedia. TONEX is a trademark of IK Multimedia Production Srl; the
amp and pedal pictures in the app belong to IK Multimedia.

## Polski

Aplikacja do ToneX Stage Controller (Waveshare ESP32-S3 4.3B i wersja 1,69″). To wydanie zawiera tylko aplikację na
Androida (APK); firmware sterownika (4.3B i 1,69″) jest w osobnych wydaniach na stronie Releases. Wymaga Androida 10
lub nowszego oraz firmware sterownika **1.1.0 lub nowszego**; edytor efektów wymaga **1.1.2 lub nowszego**, a
wyłączanie Wi-Fi sterownika z aplikacji **1.1.3**.

**Nowe względem 1.0.10**

Dla firmware sterownika **1.1.7** (4.3B). Ze starszym firmware i z wersją 1,69″ aplikacja działa dokładnie jak dotąd.

- **Liczby jak na pedale.** Gain, Bass, Mid, Treble, Volume, Presence i Depth pokazują 0.0-10.0 na paskach Sceny,
  w dużym suwaku i w edytorze wzmacniacza. *-* i *+* zmieniają o 0.1. Tempo bierze się z pedału.
- **Nazwa pedału.** Scena pokazuje nazwę podaną przez sterownik (ToneX One, ToneX One+ lub ToneX Pedal).
- **ToneX Pedal ze 150 presetami.** Presety są pokazane jako bank i litera (00A-49C) na Scenie, w setliście, na
  liście presetów i w oknie wyboru obrazka. Lista szybko się przewija i otwiera na bieżącym presecie. Aplikacja
  podpowiada, że zapis na pedale robi się przez MODEL + PRESET, i ukrywa bypass oraz odsłuch bezpośredni, których ten
  pedał nie ma. ToneX One i One+ zostają przy numerach 1-20.
- **Edytor efektów.** Delay i modulacje mają przycisk SYNC; gdy jest włączony, zamiast Time, Rate lub Speed wybierasz
  nutę (od 1/32 do 1/1, także z kropką i triolą). Bloki, które można ustawić przed wzmacniaczem lub za nim, mają
  przyciski PRE i POST.

Instalacja: pobierz `ToneX-Stage-1.0.11.apk` i zezwól na instalację z tego źródła. Jeśli Play Protect ostrzeże, wybierz
*Więcej szczegółów*, *Zainstaluj mimo to*. Wcześniejsze wersje były podpisane tym samym kluczem, więc instaluje się na
nie bez odinstalowywania. Sprawdź plik z `SHA256SUMS-app-1.0.11.txt`.

Jedyny adres internetowy, z którym łączy się aplikacja, to github.com (szukanie nowych wydań i pobieranie ich
plików); nic o Tobie nie wysyła autorowi ani nikomu innemu. Zobacz [PRIVACY.md](android/ToneXStage/PRIVACY.md).
Projekt niezależny od IK Multimedia. TONEX jest znakiem towarowym IK Multimedia Production Srl; obrazy wzmacniaczy i
pedałów w aplikacji należą do IK Multimedia.
