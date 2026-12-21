## ToneX Stage for Android 1.0.8

This release is only the Android app (APK). The controller firmware (4.3B and 1.69″) is in separate releases on the Releases page.

Android 10 or newer. [Polska wersja niżej](#polski).

The app of the ToneX Stage Controller (Waveshare ESP32-S3 4.3B and the 1.69 inch edition). It needs the
controller firmware **1.1.0 or newer**; the effect editor needs **1.1.2 or newer**, and switching the controller's
Wi-Fi off from the app needs **1.1.3**.

**New since 1.0.7**

- **Updates from GitHub.** Tools has a new *Updates* card, and the connect screen has a *Check for updates* button.
  The app looks for new releases of the controller firmware and of itself, once a day or on demand.
- **Firmware update from the app (4.3B).** Downloads the `…-update-0x10000.bin` file of a release, checks its
  SHA-256 and installs it on the controller. For the 1.69″ the app only tells you that a newer release exists and
  opens its page (that edition is updated over USB).
- **App update.** Downloads the new APK, checks its SHA-256 and hands it to the Android installer (Android asks once
  to allow installing from this app).
- If the Wi-Fi of the controller has no internet and mobile data is off, the app offers to let the controller go for
  the download: the phone returns to your home Wi-Fi, then joins the controller again.

Install: download `ToneX-Stage-1.0.8.apk` and allow installation from this source when Android asks. If Play Protect
warns, open *More details* and choose *Install anyway*. Earlier versions were signed with the same key, so it
installs over them. Check the file against `SHA256SUMS-app-1.0.8.txt`.

The only internet address the app contacts is github.com, to look for new releases and fetch their files; it sends
nothing about you to the author or to anyone else. See [PRIVACY.md](android/ToneXStage/PRIVACY.md).
Independent project, not affiliated with IK Multimedia. TONEX is a trademark of IK Multimedia Production Srl; the
amp and pedal pictures in the app belong to IK Multimedia.

## Polski

Aplikacja do ToneX Stage Controller (Waveshare ESP32-S3 4.3B i wersja 1,69″). To wydanie zawiera tylko aplikację na
Androida (APK); firmware sterownika (4.3B i 1,69″) jest w osobnych wydaniach na stronie Releases. Wymaga Androida 10
lub nowszego oraz firmware sterownika **1.1.0 lub nowszego**; edytor efektów wymaga **1.1.2 lub nowszego**, a
wyłączanie Wi-Fi sterownika z aplikacji **1.1.3**.

**Nowe względem 1.0.7**

- **Aktualizacje z GitHuba.** W Narzędziach jest karta *Aktualizacje*, a na ekranie łączenia przycisk *Sprawdź
  aktualizacje*. Aplikacja szuka nowych wydań firmware sterownika i samej siebie, raz na dobę albo na żądanie.
- **Aktualizacja firmware z aplikacji (4.3B).** Pobiera plik `…-update-0x10000.bin` z wydania, sprawdza jego sumę
  SHA-256 i wgrywa do sterownika. Dla 1,69″ aplikacja tylko informuje o nowszym wydaniu i otwiera jego stronę (ta
  wersja aktualizuje się przez USB).
- **Aktualizacja aplikacji.** Pobiera nowy APK, sprawdza SHA-256 i przekazuje go do instalatora Androida (Android
  raz poprosi o zgodę na instalację z tej aplikacji).
- Gdy Wi-Fi sterownika nie ma internetu, a dane komórkowe są wyłączone, aplikacja proponuje rozłączenie sterownika na
  czas pobierania: telefon wraca do domowego Wi-Fi, a potem sam łączy się ze sterownikiem.

Instalacja: pobierz `ToneX-Stage-1.0.8.apk` i zezwól na instalację z tego źródła. Jeśli Play Protect ostrzeże, wybierz
*Więcej szczegółów*, *Zainstaluj mimo to*. Wcześniejsze wersje były podpisane tym samym kluczem, więc instaluje się na
nie bez odinstalowywania. Sprawdź plik z `SHA256SUMS-app-1.0.8.txt`.

Jedyny adres internetowy, z którym łączy się aplikacja, to github.com (szukanie nowych wydań i pobieranie ich
plików); nic o Tobie nie wysyła autorowi ani nikomu innemu. Zobacz [PRIVACY.md](android/ToneXStage/PRIVACY.md).
Projekt niezależny od IK Multimedia. TONEX jest znakiem towarowym IK Multimedia Production Srl; obrazy wzmacniaczy i
pedałów w aplikacji należą do IK Multimedia.
