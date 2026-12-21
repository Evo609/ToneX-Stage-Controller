# Polityka prywatności / Privacy Policy: ToneX Stage

Ostatnia aktualizacja / Last updated: 2026-12-21

## Polski

**ToneX Stage** to aplikacja, która steruje sprzętowym kontrolerem ToneX Stage Controller (Waveshare ESP32-S3 4.3B) przez Wi-Fi.

**Jakie dane zbieramy.** Żadnych. Aplikacja nie ma kont, reklam, analityki ani własnych serwerów i niczego nie wysyła do autora. Jedyne połączenie z internetem to sprawdzanie nowych wydań na GitHubie, opisane niżej.

**Co robi aplikacja.**
- Łączy telefon z siecią Wi-Fi kontrolera (domyślnie „TonexConfig") i komunikuje się z nim lokalnie pod adresem 192.168.4.1. Ruch ze sterownikiem nie wychodzi poza tę sieć.
- Raz na dobę albo na Twoje żądanie pyta github.com o listę wydań projektu i, gdy o to poprosisz, pobiera z GitHuba plik firmware lub nowy plik APK, sprawdzając jego sumę SHA-256. Dla GitHuba jest to zwykłe zapytanie z Twojego adresu IP; aplikacja nie przesyła żadnych danych o Tobie ani o sterowniku.
- Zapisuje na telefonie ustawienia: nazwę i hasło sieci kontrolera, setlistę i opcje wyglądu. Dane te zostają w pamięci aplikacji, są wyłączone z kopii zapasowej Androida i znikają po odinstalowaniu aplikacji.
- Kopię ustawień kontrolera i plik firmware zapisuje lub wczytuje wyłącznie przez systemowy wybór plików, w miejscu, które wskażesz.

**Uprawnienia.**
- *Urządzenia Wi-Fi w pobliżu* (Android 13+) lub *Lokalizacja* (Android 10–12): wymagane przez Androida, żeby połączyć się z siecią Wi-Fi kontrolera. Aplikacja nie odczytuje ani nie zapisuje Twojej lokalizacji.
- *Dostęp do sieci lokalnej* (Android 17+): komunikacja z kontrolerem.
- *Internet, stan sieci, zmiana stanu sieci i Wi-Fi, wibracje*: obsługa połączenia i reakcja na dotyk. Internet służy też do sprawdzania nowych wydań na github.com/Evo609/ToneX-Stage-Controller i pobierania ich plików (firmware sterownika i aplikacji). Nic o Tobie nie jest wysyłane, GitHub widzi tylko zwykłe zapytanie z adresu IP.
- *Instalowanie pakietów*: instalacja nowej wersji tej aplikacji pobranej z GitHuba, po Twojej zgodzie w systemie.

**Dzieci.** Aplikacja nie zbiera danych od nikogo, także od dzieci.

**Kontakt.** [adres e-mail autora]

## English

**ToneX Stage** is an app that controls the ToneX Stage Controller hardware (Waveshare ESP32-S3 4.3B) over Wi-Fi.

**Data we collect.** None. The app has no accounts, ads, analytics or servers of its own, and sends nothing to the author. Its only internet connection is the check for new releases on GitHub, described below.

**What the app does.**
- It connects the phone to the controller's Wi-Fi network (by default "TonexConfig") and talks to it locally at 192.168.4.1. The traffic with the controller never leaves that network.
- Once a day, or when you ask, it asks github.com for the list of releases of the project and, when you ask for it, fetches a firmware file or a new APK from GitHub and checks its SHA-256. For GitHub this is an ordinary request from your IP address; the app sends no data about you or the controller.
- It stores settings on the phone: the controller's network name and password, the setlist and display options. They stay in the app's private storage, are excluded from Android backup, and are deleted when the app is uninstalled.
- Controller settings backups and firmware files are read or saved only through the system file picker, in the place you choose.

**Permissions.**
- *Nearby Wi-Fi devices* (Android 13+) or *Location* (Android 10–12): required by Android to join the controller's Wi-Fi network. The app does not read or store your location.
- *Local network access* (Android 17+): communication with the controller.
- *Internet, network state, change network/Wi-Fi state, vibration*: the connection and touch feedback. The internet is also used to look for new releases on github.com/Evo609/ToneX-Stage-Controller and to fetch their files (the firmware of the controller and of this app). Nothing about you is sent; GitHub sees an ordinary request from your IP address.
- *Install packages*: installing a new version of this app fetched from GitHub, after your consent in the system.

**Children.** The app collects no data from anyone, including children.

**Contact.** [author's e-mail address]
