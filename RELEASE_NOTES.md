# OpenRig Controller 1.1.1

Released 16 December 2026, for the Waveshare ESP32-S3 4.3B. [Polska wersja niżej](#polski).

## The display comes back by itself

The backlight is switched by a separate chip that resets at a higher voltage than the processor. After a short dip
of the supply the footswitches and the sound could go on working while the display stayed dark until the next start.
The controller now checks that chip every second and switches the display on again.

This was found by reading the code and reproduced in a simulation, not yet confirmed on the hardware.

## Is the power supply strong enough?

Phone panel, **Pedal** page, **Power and display**:

- **Display switched back on**: more than 0 points to dips of the supply voltage.
- **Restarts from low voltage**: the voltage fell so far that the controller started again.
- **Errors on the display chip**: failed transfers since the start. A few do no harm.

The first two counts stay after switching off and can be cleared. The controller and the pedal together need roughly
450-500 mA at 9 V, so use a separate 9 V supply with at least 1 A.

A display that still goes dark with a strong supply and counts of 0 points to the board or the display cable.

## Updating

- From 1.x or a development build 0.2 to 0.5: choose **Update** in the uploader. Settings, pictures and button
  assignments stay.
- From 0.1 or other firmware: choose **Full install**. It erases the settings.

New in 1.1.0: tap Gain, Bass, Mid, Treble or Volume on the Stage page to change it with a large slider.

All changes: CHANGELOG.md

---

# Polski

Wydanie z 16 grudnia 2026 dla Waveshare ESP32-S3 4.3B.

## Ekran sam się włącza z powrotem

Podświetlenie włącza osobny układ, który resetuje się przy wyższym napięciu niż procesor. Po krótkim spadku napięcia
przyciski i dźwięk mogły działać dalej, a ekran zostawał ciemny do następnego włączenia. Sterownik sprawdza teraz ten
układ co sekundę i włącza ekran z powrotem.

Przyczyna wynika z analizy kodu i symulacji, nie została jeszcze potwierdzona na sprzęcie.

## Czy zasilacz wystarcza?

Panel w telefonie, strona **Pedał**, **Zasilanie i ekran**:

- **Ekran włączony ponownie**: więcej niż 0 wskazuje na spadki napięcia zasilania.
- **Restarty od zbyt niskiego napięcia**: napięcie spadło tak, że sterownik uruchomił się od nowa.
- **Błędy układu ekranu**: nieudane transmisje od włączenia. Kilka nie szkodzi.

Dwa pierwsze liczniki zostają po wyłączeniu i można je wyzerować. Sterownik z pedałem potrzebuje około 450-500 mA
przy 9 V, więc użyj osobnego zasilacza 9 V, minimum 1 A.

Jeśli ekran gaśnie także na mocnym zasilaczu, a liczniki mają 0, przyczyną jest raczej płytka albo taśma ekranu.

## Aktualizacja

- Z 1.x albo wersji roboczych 0.2-0.5: wybierz w uploaderze **Aktualizuj**. Ustawienia, grafiki i przypisania
  przycisków zostają.
- Z 0.1 albo innego oprogramowania: wybierz **Pełne wgranie**. Kasuje ustawienia.

Nowość w 1.1.0: dotknij Gain, Bass, Mid, Treble albo Volume na stronie STAGE, żeby zmienić wartość dużym suwakiem.

Wszystkie zmiany (po angielsku): CHANGELOG.md
