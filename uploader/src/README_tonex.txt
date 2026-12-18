ToneX Stage Controller @VER@
For the @BOARD@ and a ToneX One with the original IK Multimedia firmware.
Do not install it on other boards.


ENGLISH

Installing
1. @HOW_EN@
2. Hold BOOT on the board, plug its USB cable into the computer, release BOOT.
   The screen stays dark, that is normal.
3. Click CONNECT. The uploader checks the board and highlights the right button:
   UPDATE        keeps the settings and pictures
   FULL INSTALL  erases the settings, needed over OpenRig Controller
4. After "Done!" unplug the cable and start the controller as usual.
If something interrupts it, start again from step 2. BOOT mode always works.

Language of the controller: PEDAL page, LANGUAGE.
Phone panel: join the Wi-Fi "TonexConfig" (password 12345678) within a minute of
starting the controller and open http://tonex.local/openrig

Without the uploader
The "firmware" folder has the same files for any ESP32 flashing tool:
   @FW@-full.bin             at 0x0      (erases the settings)
   @FW@-update-0x10000.bin   at 0x10000  (over ToneX Stage Controller)


POLSKI

Instalacja
1. @HOW_PL@
2. Przytrzymaj BOOT na płytce, podłącz ją kablem USB do komputera i puść BOOT.
   Ekran zostaje ciemny, to normalne.
3. Kliknij POŁĄCZ. Uploader sprawdzi płytkę i podświetli właściwy przycisk:
   AKTUALIZUJ     zostawia ustawienia i grafiki
   PEŁNE WGRANIE  kasuje ustawienia, potrzebne na OpenRig Controller
4. Po "Gotowe!" odłącz kabel i włącz sterownik normalnie.
Jeśli coś to przerwie, zacznij od punktu 2. Tryb BOOT działa zawsze.

Język sterownika: strona PEDAL, LANGUAGE.
Panel w telefonie: w ciągu minuty od włączenia sterownika połącz się z Wi-Fi
"TonexConfig" (hasło 12345678) i otwórz http://tonex.local/openrig


CREDITS
Based on TonexOneController by Greg Smith (Builty) and its OpenRig port by buzzyc,
Apache License 2.0. Amp and pedal pictures from TonexOneController.
Independent project, not affiliated with IK Multimedia, Waveshare or OpenRig.
ToneX is a trademark of IK Multimedia.
Licences of the parts are in the "licenses" folder.
