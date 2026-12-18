#!/usr/bin/env python3
"""Writes source/main/openrig_lang.h and .c from the table below. Run it in source/main.
Columns: id | English | Polish | German | Spanish | French | Italian. Only append rows."""
# id | en | pl | de | es | fr | it
R='''
NAV_STAGE|STAGE|SCENA|BÜHNE|ESCENA|SCÈNE|PALCO
NAV_PRESETS|PRESETS|PRESETY|PRESETS|PRESETS|PRESETS|PRESET
NAV_BLOCKS|BLOCKS|EFEKTY|EFFEKTE|EFECTOS|EFFETS|EFFETTI
NAV_TONE|TONE|BRZMIENIE|KLANG|TONO|SON|SUONO
NAV_LOOPER|LOOPER|LOOPER|LOOPER|LOOPER|LOOPER|LOOPER
NAV_PEDAL|PEDAL|PEDAŁ|PEDAL|PEDAL|PÉDALE|PEDALE
WAITING|Waiting for the pedal|Czekam na pedał|Warte auf das Pedal|Esperando el pedal|En attente de la pédale|In attesa del pedale
CONNECTING|Connecting...|Łączę...|Verbinde...|Conectando...|Connexion...|Connessione...
INCOMPATIBLE|Incompatible OpenRig version|Niezgodna wersja OpenRig|OpenRig-Version passt nicht|Versión de OpenRig incompatible|Version d’OpenRig incompatible|Versione di OpenRig incompatibile
NO_REPLY|No reply: update OpenRig|Brak odpowiedzi: zaktualizuj OpenRig|Keine Antwort: OpenRig aktualisieren|Sin respuesta: actualiza OpenRig|Pas de réponse : mettez OpenRig à jour|Nessuna risposta: aggiorna OpenRig
UNNAMED|(unnamed)|(bez nazwy)|(ohne Namen)|(sin nombre)|(sans nom)|(senza nome)
HOLD_PICTURE|Hold to choose a picture|Przytrzymaj, by wybrać grafikę|Halten: Bild auswählen|Mantén para elegir imagen|Maintenir : choisir une image|Tieni premuto: scegli immagine
BYPASS_BADGE|BYPASS|BYPASS|BYPASS|BYPASS|BYPASS|BYPASS
LOADING_PRESETS|Loading presets...|Wczytuję presety...|Presets werden geladen...|Cargando presets...|Chargement des presets...|Carico i preset...
NO_PRESETS|No presets on the pedal|Brak presetów w pedale|Keine Presets auf dem Pedal|No hay presets en el pedal|Aucun preset sur la pédale|Nessun preset sul pedale
LOADING_BLOCKS|Loading effects...|Wczytuję efekty...|Effekte werden geladen...|Cargando efectos...|Chargement des effets...|Carico gli effetti...
BLOCK_HINT|Tap: on / off      Hold: settings|Dotknij: wł. / wył.      Przytrzymaj: ustawienia|Tippen: ein / aus      Halten: Einstellungen|Toca: sí / no      Mantén: ajustes|Toucher : oui / non      Maintenir : réglages|Tocca: sì / no      Tieni premuto: impostazioni
ON|ON|WŁ.|EIN|SÍ|OUI|SÌ
OFF|OFF|WYŁ.|AUS|NO|NON|NO
BACK|BACK|WRÓĆ|ZURÜCK|ATRÁS|RETOUR|INDIETRO
MORE|MORE|WIĘCEJ|MEHR|MÁS|PLUS|ALTRO
TUNER|TUNER|TUNER|TUNER|AFINADOR|ACCORDEUR|ACCORDATORE
BUTTONS|BUTTONS|PRZYCISKI|TASTEN|BOTONES|BOUTONS|PULSANTI
LANGUAGE|LANGUAGE|JĘZYK|SPRACHE|IDIOMA|LANGUE|LINGUA
INPUT_TRIM|Input Trim|Poziom wejścia|Input-Pegel|Nivel de entrada|Niveau d’entrée|Livello ingresso
PHONES_BOOST|Phones Boost|Głośność słuchawek|Kopfhörer +|Refuerzo auriculares|Boost casque|Boost cuffie
LIMITER_CEILING|Limiter Ceiling|Próg limitera|Limiter Maximum|Techo del limitador|Plafond limiteur|Soglia limiter
T_BYPASS|Bypass|Bypass|Bypass|Bypass|Bypass|Bypass
BYPASSED|BYPASSED|BYPASS|BYPASS|BYPASS|BYPASS|BYPASS
ACTIVE|ACTIVE|AKTYWNY|AKTIV|ACTIVO|ACTIF|ATTIVO
VOLUME_SOURCE|Volume Source|Źródło głośności|Lautstärke aus|Volumen según|Source du volume|Volume da
KNOB|KNOB|GAŁKA|REGLER|MANDO|BOUTON|PEDALE
PRESET|PRESET|PRESET|PRESET|PRESET|PRESET|PRESET
TRAILS|Trails|Trails|Ausklingen|Colas|Trails|Code
TUNER_MUTE|Tuner Mute|Cisza przy strojeniu|Stumm beim Stimmen|Silencio al afinar|Muet à l’accordage|Muto in accordatura
KILL_DRY|Delay Kill Dry|Delay bez czystego|Delay ohne Direkt|Delay sin directo|Delay sans direct|Delay senza diretto
LIMITER|Limiter|Limiter|Limiter|Limitador|Limiteur|Limiter
C_FOOTSWITCH|Pedal footswitch|Przełącznik pedału|Fußschalter am Pedal|Pulsador del pedal|Footswitch de la pédale|Footswitch del pedale
C_PRESET_A|A/B: preset A|A/B: preset A|A/B: Preset A|A/B: preset A|A/B : preset A|A/B: preset A
C_PRESET_B|A/B: preset B|A/B: preset B|A/B: Preset B|A/B: preset B|A/B : preset B|A/B: preset B
C_HOLD|Pedal 3 s hold|Przytrzymanie pedału 3 s|Pedal 3 s halten|Mantener 3 s el pedal|Maintien 3 s (pédale)|Pedale premuto 3 s
C_PHONES|Phones / line out|Słuchawki / wyjście|Kopfhörer / Line-Out|Auriculares / salida|Casque / sortie ligne|Cuffie / uscita
C_USB|USB output|Wyjście USB|USB-Ausgang|Salida USB|Sortie USB|Uscita USB
C_COLOUR|Preset colour|Kolor presetu|Preset-Farbe|Color del preset|Couleur du preset|Colore del preset
V_CYCLE|Cycle|Po kolei|Reihum|En ciclo|Cycle|In ciclo
V_STEREO_AMP|Stereo amp|Stereo, wzmacniacz|Stereo, Amp|Estéreo, ampli|Stéréo, ampli|Stereo, ampli
V_AMP_DRY|L amp, R dry|L wzm., P czysty|L Amp, R direkt|I ampli, D directo|G ampli, D direct|S ampli, D diretto
V_STEREO_DRY|Stereo dry|Stereo, czysty|Stereo, direkt|Estéreo, directo|Stéréo, direct|Stereo, diretto
V_OFF|Off|Wyłączone|Aus|Apagado|Désactivé|Spento
NOT_AVAILABLE|N/A|brak|n. v.|n/d|n/d|n/d
A_NEXT|Next preset|Następny preset|Nächstes Preset|Preset siguiente|Preset suivant|Preset successivo
A_PREVIOUS|Previous preset|Poprzedni preset|Voriges Preset|Preset anterior|Preset précédent|Preset precedente
A_TUNER|Tuner|Tuner|Tuner|Afinador|Accordeur|Accordatore
A_LOOPER_TAP|Looper rec / play|Looper nagraj|Looper Aufnahme|Looper grabar|Looper enregistrer|Looper registra
A_LOOPER_STOP|Looper stop all|Looper stop|Looper Stopp|Looper parar|Looper arrêt|Looper stop
A_LOOPER_CLEAR|Looper clear|Looper wyczyść|Looper löschen|Looper borrar|Looper effacer|Looper cancella
A_NONE|No action|Nic|Keine Funktion|Nada|Rien|Nessuna azione
E_ON_OFF|%s on/off|%s wł./wył.|%s ein/aus|%s on/off|%s on/off|%s on/off
E_MODULATION|Modulation|Modulacja|Modulation|Modulación|Modulation|Modulazione
E_COMPRESSOR|Compressor|Kompresor|Kompressor|Compresor|Compresseur|Compressore
E_FILTER|Filter / Wah|Filtr / Wah|Filter / Wah|Filtro / Wah|Filtre / Wah|Filtro / Wah
E_GATE|Gate|Bramka|Gate|Puerta|Gate|Gate
E_ACOUSTIC|Acoustic Sim|Akustyk|Akustik-Sim|Acústica|Acoustique|Acustica
E_AMP|Amp|Wzmacniacz|Amp|Ampli|Ampli|Ampli
E_CAB|Cab|Kolumna|Box|Pantalla|Baffle|Cassa
TAB_COMMANDS|COMMANDS|POLECENIA|BEFEHLE|ÓRDENES|COMMANDES|COMANDI
LEFT_PRESS|LEFT: press|LEWY: wciśnij|LINKS: drücken|IZQ.: pulsar|GAUCHE : appui|SIN.: premi
LEFT_HOLD|LEFT: hold|LEWY: trzymaj|LINKS: halten|IZQ.: mantener|GAUCHE : maintien|SIN.: tieni
RIGHT_PRESS|RIGHT: press|PRAWY: wciśnij|RECHTS: drücken|DER.: pulsar|DROITE : appui|DES.: premi
RIGHT_HOLD|RIGHT: hold|PRAWY: trzymaj|RECHTS: halten|DER.: mantener|DROITE : maintien|DES.: tieni
FIND_BUTTON|Press a button to find it in the list|Naciśnij przycisk, aby go znaleźć|Taste drücken, um sie zu finden|Pulsa un botón para encontrarlo|Appuyez sur un bouton pour le trouver|Premi un pulsante per trovarlo
CHOCOLATE|CHOCOLATE (program change 1-16)|CHOCOLATE (program change 1-16)|CHOCOLATE (Program Change 1-16)|CHOCOLATE (program change 1-16)|CHOCOLATE (program change 1-16)|CHOCOLATE (program change 1-16)
DEFAULTS|Defaults (hold)|Domyślne (przytrzymaj)|Standard (halten)|Por defecto (mantén)|Par défaut (maintenir)|Predefiniti (tieni)
SWAP|Swap left / right: %s|Zamień L / P: %s|Links / rechts: %s|Cambiar izq. / der.: %s|Inverser G / D : %s|Scambia sin. / des.: %s
HOLD_TIME|Hold: %u s|Trzymaj: %u s|Halten: %u s|Mantener: %u s|Maintien : %u s|Tieni: %u s
LOOP|LOOP %u|PĘTLA %u|LOOP %u|LOOP %u|LOOP %u|LOOP %u
LEVEL|Level|Poziom|Pegel|Nivel|Niveau|Livello
HOLD_CLEAR|Hold to\\nclear|Trzymaj:\\nwyczyść|Halten:\\nlöschen|Mantén:\\nborrar|Maintenir :\\neffacer|Tieni:\\ncancella
STOP_ALL|STOP ALL|STOP|ALLE STOPP|PARAR TODO|TOUT ARRÊTER|FERMA TUTTO
L_EMPTY|EMPTY|PUSTA|LEER|VACÍO|VIDE|VUOTO
L_RECORDING|RECORDING|NAGRYWA|AUFNAHME|GRABANDO|ENREGISTRE|REGISTRA
L_PLAYING|PLAYING|GRA|SPIELT|SUENA|JOUE|SUONA
L_MUTED|MUTED|WYCISZONA|STUMM|EN SILENCIO|MUET|MUTO
L_RECORD|RECORD|NAGRAJ|AUFNAHME|GRABAR|ENREGISTRER|REGISTRA
L_PLAY|PLAY|GRAJ|SPIELEN|TOCAR|JOUER|SUONA
L_MUTE|MUTE|WYCISZ|STUMM|SILENCIAR|COUPER|SILENZIA
L_UNMUTE|UNMUTE|WŁĄCZ|LAUT|ACTIVAR|REMETTRE|RIATTIVA
MEMORY|Memory used: %u%%|Zajęta pamięć: %u%%|Speicher belegt: %u%%|Memoria usada: %u%%|Mémoire utilisée : %u%%|Memoria usata: %u%%
LOADING_LOOPER|Loading looper...|Wczytuję looper...|Looper wird geladen...|Cargando looper...|Chargement du looper...|Carico il looper...
NO_LOOPER|This OpenRig version has no looper|Ta wersja OpenRig nie ma loopera|Diese OpenRig-Version hat keinen Looper|Esta versión de OpenRig no tiene looper|Cette version d’OpenRig n’a pas de looper|Questa versione di OpenRig non ha il looper
NO_PICTURE|NO PICTURE|BEZ GRAFIKI|KEIN BILD|SIN IMAGEN|SANS IMAGE|NESSUNA
LOCKED|Screen locked. Hold the padlock to unlock|Ekran zablokowany. Przytrzymaj kłódkę, by odblokować|Bildschirm gesperrt. Schloss halten zum Entsperren|Pantalla bloqueada. Mantén el candado para abrir|Écran verrouillé. Maintenez le cadenas pour ouvrir|Schermo bloccato. Tieni premuto il lucchetto
CLIP_IN|CLIP IN|CLIP IN|CLIP IN|CLIP IN|CLIP IN|CLIP IN
CLIP_OUT|CLIP OUT|CLIP OUT|CLIP OUT|CLIP OUT|CLIP OUT|CLIP OUT
CLIP_BOTH|CLIP IN+OUT|CLIP IN+OUT|CLIP IN+OUT|CLIP IN+OUT|CLIP IN+OUT|CLIP IN+OUT
FLAT|FLAT|ZA NISKO|ZU TIEF|BAJO|TROP BAS|CALANTE
SHARP|SHARP|ZA WYSOKO|ZU HOCH|ALTO|TROP HAUT|CRESCENTE
TUNER_EXIT|Press either footswitch or tap the screen to exit|Naciśnij przycisk albo dotknij ekranu, aby wyjść|Taste drücken oder Bildschirm antippen zum Beenden|Pulsa un botón o toca la pantalla para salir|Appuyez sur un bouton ou touchez l’écran pour sortir|Premi un pulsante o tocca lo schermo per uscire
PLAY_STRING|Play a string|Zagraj strunę|Saite anschlagen|Toca una cuerda|Jouez une corde|Suona una corda
CENTS|%+d cents|%+d centów|%+d Cent|%+d cents|%+d cents|%+d cent
MASTER_VOLUME|Master volume|Głośność główna|Gesamtpegel|Volumen general|Volume général|Volume generale
BPM|Tempo (BPM)|Tempo (BPM)|Tempo (BPM)|Tempo (BPM)|Tempo (BPM)|Tempo (BPM)
CAB_SIM|Cabinet|Kolumna|Box|Pantalla|Baffle|Cassa
DIRECT_MONITOR|Direct monitoring|Odsłuch bezpośredni|Direktes Mithören|Monitorización directa|Écoute directe|Monitoraggio diretto
TEMPO_SOURCE|Tempo|Tempo|Tempo|Tempo|Tempo|Tempo
GLOBAL|SHARED|WSPÓLNE|GEMEINSAM|GLOBAL|COMMUN|COMUNE
'''
rows=[l.split('|') for l in R.strip().split('\n')]
for r in rows: assert len(r)==7,r
import re
for r in rows:
    f=[re.findall(r'%[+]?[usd%]',x) for x in r[1:]]; assert all(x==f[0] for x in f),r
lic=open('openrig_buttons.h').read().split('*/')[0].split('\n',2)[2]
open('openrig_lang.h','w').write('/*\n The texts of the OpenRig UI.\n'+lic.split(' What')[-1].split('\n',0)[0]+'*/\n\n#ifndef _OPENRIG_LANG_H\n#define _OPENRIG_LANG_H\n\n#include <stdint.h>\n\n#ifdef __cplusplus\nextern "C" {\n#endif\n\n// Stored in flash: only append\nenum OpenRigLanguage\n{\n    OPENRIG_LANG_EN,\n    OPENRIG_LANG_PL,\n    OPENRIG_LANG_DE,\n    OPENRIG_LANG_ES,\n    OPENRIG_LANG_FR,\n    OPENRIG_LANG_IT,\n    OPENRIG_LANG_COUNT\n};\n\nenum OpenRigText\n{\n'+''.join(f'    TR_{r[0]},\n' for r in rows)+'    TR_COUNT\n};\n\n// In the language of the settings\nconst char* openrig_tr(uint8_t text);\n// "English", "Polski"...\nconst char* openrig_lang_name(uint8_t language);\n\n#ifdef __cplusplus\n} /*extern "C"*/\n#endif\n\n#endif\n')
q=lambda x:'"'+x.replace('"','\\"')+'"'
open('openrig_lang.c','w').write('/*\n The texts of the OpenRig UI. The fonts have the letters of these languages only: see\n tools/gen_openrig_note_font.py before adding one.\n'+lic+'*/\n\n#include "openrig_lang.h"\n\n#include "openrig_skins.h"\n\n// English, Polish, German, Spanish, French, Italian\nstatic const char* const text_table[TR_COUNT][OPENRIG_LANG_COUNT] =\n{\n'+''.join(f'    [TR_{r[0]}] =\n    {{\n        '+',\n        '.join(q(x) for x in r[1:])+'\n    },\n' for r in rows)+'''};

static const char* const language_name[OPENRIG_LANG_COUNT] =
{
    "English", "Polski", "Deutsch", "Español", "Français", "Italiano"
};

const char* openrig_tr(uint8_t text)
{
    return (text < TR_COUNT) ? text_table[text][openrig_settings_language()] : "";
}

const char* openrig_lang_name(uint8_t language)
{
    return (language < OPENRIG_LANG_COUNT) ? language_name[language] : "";
}
''')
print(len(rows),sorted(set(c for r in rows for x in r[1:] for c in x if ord(c)>126)))
