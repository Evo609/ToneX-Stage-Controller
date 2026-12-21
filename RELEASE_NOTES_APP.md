## ToneX Stage for Android 1.0.9

This release is only the Android app (APK). The controller firmware (4.3B and 1.69″) is in separate releases on the Releases page.

Android 10 or newer. [Polska wersja niżej](#polski).

The app of the ToneX Stage Controller (Waveshare ESP32-S3 4.3B and the 1.69 inch edition). It needs the
controller firmware **1.1.0 or newer**; the effect editor needs **1.1.2 or newer**, and switching the controller's
Wi-Fi off from the app needs **1.1.3**.

**New since 1.0.8**

- **Connect button works while searching.** The big *Connect* button stays active during the search; a tap opens the
  list of networks of Android with only the controller's network and the saved password.
- **Searching repeats by itself.** When the network is not found, the app tries again on its own (the screen shows
  *try 2 of 4*), as a tap would, instead of waiting a full minute.
- **Reconnects after a loss.** If a working connection drops, the app joins again by itself, up to 3 times, also
  after you come back to it from another app. It uses the *Connect when opened* option.
- **Connection log.** *Copy log* (connect screen and Tools) puts the steps of the last connections on the clipboard,
  to paste in a message when something does not connect. It stays in the phone's memory and holds no password.
- **Lock on the Stage.** Hold the big preset number for about a second to lock taps and swipes; hold it again to
  unlock.
- The chain on the Stage follows the blocks the controller sends: no empty tile with firmware that has no EQ block.

Install: download `ToneX-Stage-1.0.9.apk` and allow installation from this source when Android asks. If Play Protect
warns, open *More details* and choose *Install anyway*. Earlier versions were signed with the same key, so it
installs over them. Check the file against `SHA256SUMS-app-1.0.9.txt`.

The only internet address the app contacts is github.com, to look for new releases and fetch their files; it sends
nothing about you to the author or to anyone else. See [PRIVACY.md](android/ToneXStage/PRIVACY.md).
Independent project, not affiliated with IK Multimedia. TONEX is a trademark of IK Multimedia Production Srl; the
amp and pedal pictures in the app belong to IK Multimedia.

## Polski

Aplikacja do ToneX Stage Controller (Waveshare ESP32-S3 4.3B i wersja 1,69″). To wydanie zawiera tylko aplikację na
Androida (APK); firmware sterownika (4.3B i 1,69″) jest w osobnych wydaniach na stronie Releases. Wymaga Androida 10
lub nowszego oraz firmware sterownika **1.1.0 lub nowszego**; edytor efektów wymaga **1.1.2 lub nowszego**, a
wyłączanie Wi-Fi sterownika z aplikacji **1.1.3**.

**Nowe względem 1.0.8**

- **Przycisk Połącz działa podczas szukania.** Duży przycisk *Połącz* nie jest już wyłączony w trakcie szukania;
  stuknięcie otwiera listę sieci Androida tylko z siecią sterownika i zapisanym hasłem.
- **Szukanie ponawia się samo.** Gdy sieci nie widać, aplikacja sama próbuje ponownie (na ekranie *próba 2 z 4*),
  tak jak stuknięcie, zamiast czekać całą minutę.
- **Powrót połączenia po utracie.** Jeśli działające połączenie zniknie, aplikacja sama łączy się ponownie, do 3 razy,
  także po powrocie do niej z innej aplikacji. Korzysta z opcji *Łącz automatycznie po otwarciu*.
- **Log połączenia.** *Kopiuj log* (ekran łączenia i Narzędzia) kopiuje do schowka kroki ostatnich połączeń, do
  wklejenia w wiadomości, gdy coś się nie łączy. Log zostaje w pamięci telefonu i nie zawiera hasła.
- **Blokada na Scenie.** Przytrzymaj duży numer presetu przez około sekundę, żeby zablokować dotyk i przesuwanie;
  przytrzymaj ponownie, żeby odblokować.
- Łańcuch na Scenie pokazuje tyle bloków, ile wysyła sterownik: bez pustego kafelka przy firmware bez bloku EQ.

Instalacja: pobierz `ToneX-Stage-1.0.9.apk` i zezwól na instalację z tego źródła. Jeśli Play Protect ostrzeże, wybierz
*Więcej szczegółów*, *Zainstaluj mimo to*. Wcześniejsze wersje były podpisane tym samym kluczem, więc instaluje się na
nie bez odinstalowywania. Sprawdź plik z `SHA256SUMS-app-1.0.9.txt`.

Jedyny adres internetowy, z którym łączy się aplikacja, to github.com (szukanie nowych wydań i pobieranie ich
plików); nic o Tobie nie wysyła autorowi ani nikomu innemu. Zobacz [PRIVACY.md](android/ToneXStage/PRIVACY.md).
Projekt niezależny od IK Multimedia. TONEX jest znakiem towarowym IK Multimedia Production Srl; obrazy wzmacniaczy i
pedałów w aplikacji należą do IK Multimedia.
