/*
 The texts of the OpenRig UI. The fonts have the letters of these languages only: see
 tools/gen_openrig_note_font.py before adding one.

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
*/

#include "openrig_lang.h"

#include "openrig_skins.h"

// English, Polish, German, Spanish, French, Italian
static const char* const text_table[TR_COUNT][OPENRIG_LANG_COUNT] =
{
    [TR_NAV_STAGE] =
    {
        "STAGE",
        "SCENA",
        "BÜHNE",
        "ESCENA",
        "SCÈNE",
        "PALCO"
    },
    [TR_NAV_PRESETS] =
    {
        "PRESETS",
        "PRESETY",
        "PRESETS",
        "PRESETS",
        "PRESETS",
        "PRESET"
    },
    [TR_NAV_BLOCKS] =
    {
        "BLOCKS",
        "EFEKTY",
        "EFFEKTE",
        "EFECTOS",
        "EFFETS",
        "EFFETTI"
    },
    [TR_NAV_TONE] =
    {
        "TONE",
        "BRZMIENIE",
        "KLANG",
        "TONO",
        "SON",
        "SUONO"
    },
    [TR_NAV_LOOPER] =
    {
        "LOOPER",
        "LOOPER",
        "LOOPER",
        "LOOPER",
        "LOOPER",
        "LOOPER"
    },
    [TR_NAV_PEDAL] =
    {
        "PEDAL",
        "PEDAŁ",
        "PEDAL",
        "PEDAL",
        "PÉDALE",
        "PEDALE"
    },
    [TR_WAITING] =
    {
        "Waiting for the pedal",
        "Czekam na pedał",
        "Warte auf das Pedal",
        "Esperando el pedal",
        "En attente de la pédale",
        "In attesa del pedale"
    },
    [TR_CONNECTING] =
    {
        "Connecting...",
        "Łączę...",
        "Verbinde...",
        "Conectando...",
        "Connexion...",
        "Connessione..."
    },
    [TR_INCOMPATIBLE] =
    {
        "Incompatible OpenRig version",
        "Niezgodna wersja OpenRig",
        "OpenRig-Version passt nicht",
        "Versión de OpenRig incompatible",
        "Version d’OpenRig incompatible",
        "Versione di OpenRig incompatibile"
    },
    [TR_NO_REPLY] =
    {
        "No reply: update OpenRig",
        "Brak odpowiedzi: zaktualizuj OpenRig",
        "Keine Antwort: OpenRig aktualisieren",
        "Sin respuesta: actualiza OpenRig",
        "Pas de réponse : mettez OpenRig à jour",
        "Nessuna risposta: aggiorna OpenRig"
    },
    [TR_UNNAMED] =
    {
        "(unnamed)",
        "(bez nazwy)",
        "(ohne Namen)",
        "(sin nombre)",
        "(sans nom)",
        "(senza nome)"
    },
    [TR_HOLD_PICTURE] =
    {
        "Hold to choose a picture",
        "Przytrzymaj, by wybrać grafikę",
        "Halten: Bild auswählen",
        "Mantén para elegir imagen",
        "Maintenir : choisir une image",
        "Tieni premuto: scegli immagine"
    },
    [TR_BYPASS_BADGE] =
    {
        "BYPASS",
        "BYPASS",
        "BYPASS",
        "BYPASS",
        "BYPASS",
        "BYPASS"
    },
    [TR_LOADING_PRESETS] =
    {
        "Loading presets...",
        "Wczytuję presety...",
        "Presets werden geladen...",
        "Cargando presets...",
        "Chargement des presets...",
        "Carico i preset..."
    },
    [TR_NO_PRESETS] =
    {
        "No presets on the pedal",
        "Brak presetów w pedale",
        "Keine Presets auf dem Pedal",
        "No hay presets en el pedal",
        "Aucun preset sur la pédale",
        "Nessun preset sul pedale"
    },
    [TR_LOADING_BLOCKS] =
    {
        "Loading effects...",
        "Wczytuję efekty...",
        "Effekte werden geladen...",
        "Cargando efectos...",
        "Chargement des effets...",
        "Carico gli effetti..."
    },
    [TR_BLOCK_HINT] =
    {
        "Tap: on / off      Hold: settings",
        "Dotknij: wł. / wył.      Przytrzymaj: ustawienia",
        "Tippen: ein / aus      Halten: Einstellungen",
        "Toca: sí / no      Mantén: ajustes",
        "Toucher : oui / non      Maintenir : réglages",
        "Tocca: sì / no      Tieni premuto: impostazioni"
    },
    [TR_ON] =
    {
        "ON",
        "WŁ.",
        "EIN",
        "SÍ",
        "OUI",
        "SÌ"
    },
    [TR_OFF] =
    {
        "OFF",
        "WYŁ.",
        "AUS",
        "NO",
        "NON",
        "NO"
    },
    [TR_BACK] =
    {
        "BACK",
        "WRÓĆ",
        "ZURÜCK",
        "ATRÁS",
        "RETOUR",
        "INDIETRO"
    },
    [TR_MORE] =
    {
        "MORE",
        "WIĘCEJ",
        "MEHR",
        "MÁS",
        "PLUS",
        "ALTRO"
    },
    [TR_TUNER] =
    {
        "TUNER",
        "TUNER",
        "TUNER",
        "AFINADOR",
        "ACCORDEUR",
        "ACCORDATORE"
    },
    [TR_BUTTONS] =
    {
        "BUTTONS",
        "PRZYCISKI",
        "TASTEN",
        "BOTONES",
        "BOUTONS",
        "PULSANTI"
    },
    [TR_LANGUAGE] =
    {
        "LANGUAGE",
        "JĘZYK",
        "SPRACHE",
        "IDIOMA",
        "LANGUE",
        "LINGUA"
    },
    [TR_INPUT_TRIM] =
    {
        "Input Trim",
        "Poziom wejścia",
        "Input-Pegel",
        "Nivel de entrada",
        "Niveau d’entrée",
        "Livello ingresso"
    },
    [TR_PHONES_BOOST] =
    {
        "Phones Boost",
        "Głośność słuchawek",
        "Kopfhörer +",
        "Refuerzo auriculares",
        "Boost casque",
        "Boost cuffie"
    },
    [TR_LIMITER_CEILING] =
    {
        "Limiter Ceiling",
        "Próg limitera",
        "Limiter Maximum",
        "Techo del limitador",
        "Plafond limiteur",
        "Soglia limiter"
    },
    [TR_T_BYPASS] =
    {
        "Bypass",
        "Bypass",
        "Bypass",
        "Bypass",
        "Bypass",
        "Bypass"
    },
    [TR_BYPASSED] =
    {
        "BYPASSED",
        "BYPASS",
        "BYPASS",
        "BYPASS",
        "BYPASS",
        "BYPASS"
    },
    [TR_ACTIVE] =
    {
        "ACTIVE",
        "AKTYWNY",
        "AKTIV",
        "ACTIVO",
        "ACTIF",
        "ATTIVO"
    },
    [TR_VOLUME_SOURCE] =
    {
        "Volume Source",
        "Źródło głośności",
        "Lautstärke aus",
        "Volumen según",
        "Source du volume",
        "Volume da"
    },
    [TR_KNOB] =
    {
        "KNOB",
        "GAŁKA",
        "REGLER",
        "MANDO",
        "BOUTON",
        "PEDALE"
    },
    [TR_PRESET] =
    {
        "PRESET",
        "PRESET",
        "PRESET",
        "PRESET",
        "PRESET",
        "PRESET"
    },
    [TR_TRAILS] =
    {
        "Trails",
        "Trails",
        "Ausklingen",
        "Colas",
        "Trails",
        "Code"
    },
    [TR_TUNER_MUTE] =
    {
        "Tuner Mute",
        "Cisza przy strojeniu",
        "Stumm beim Stimmen",
        "Silencio al afinar",
        "Muet à l’accordage",
        "Muto in accordatura"
    },
    [TR_KILL_DRY] =
    {
        "Delay Kill Dry",
        "Delay bez czystego",
        "Delay ohne Direkt",
        "Delay sin directo",
        "Delay sans direct",
        "Delay senza diretto"
    },
    [TR_LIMITER] =
    {
        "Limiter",
        "Limiter",
        "Limiter",
        "Limitador",
        "Limiteur",
        "Limiter"
    },
    [TR_C_FOOTSWITCH] =
    {
        "Pedal footswitch",
        "Przełącznik pedału",
        "Fußschalter am Pedal",
        "Pulsador del pedal",
        "Footswitch de la pédale",
        "Footswitch del pedale"
    },
    [TR_C_PRESET_A] =
    {
        "A/B: preset A",
        "A/B: preset A",
        "A/B: Preset A",
        "A/B: preset A",
        "A/B : preset A",
        "A/B: preset A"
    },
    [TR_C_PRESET_B] =
    {
        "A/B: preset B",
        "A/B: preset B",
        "A/B: Preset B",
        "A/B: preset B",
        "A/B : preset B",
        "A/B: preset B"
    },
    [TR_C_HOLD] =
    {
        "Pedal 3 s hold",
        "Przytrzymanie pedału 3 s",
        "Pedal 3 s halten",
        "Mantener 3 s el pedal",
        "Maintien 3 s (pédale)",
        "Pedale premuto 3 s"
    },
    [TR_C_PHONES] =
    {
        "Phones / line out",
        "Słuchawki / wyjście",
        "Kopfhörer / Line-Out",
        "Auriculares / salida",
        "Casque / sortie ligne",
        "Cuffie / uscita"
    },
    [TR_C_USB] =
    {
        "USB output",
        "Wyjście USB",
        "USB-Ausgang",
        "Salida USB",
        "Sortie USB",
        "Uscita USB"
    },
    [TR_C_COLOUR] =
    {
        "Preset colour",
        "Kolor presetu",
        "Preset-Farbe",
        "Color del preset",
        "Couleur du preset",
        "Colore del preset"
    },
    [TR_V_CYCLE] =
    {
        "Cycle",
        "Po kolei",
        "Reihum",
        "En ciclo",
        "Cycle",
        "In ciclo"
    },
    [TR_V_STEREO_AMP] =
    {
        "Stereo amp",
        "Stereo, wzmacniacz",
        "Stereo, Amp",
        "Estéreo, ampli",
        "Stéréo, ampli",
        "Stereo, ampli"
    },
    [TR_V_AMP_DRY] =
    {
        "L amp, R dry",
        "L wzm., P czysty",
        "L Amp, R direkt",
        "I ampli, D directo",
        "G ampli, D direct",
        "S ampli, D diretto"
    },
    [TR_V_STEREO_DRY] =
    {
        "Stereo dry",
        "Stereo, czysty",
        "Stereo, direkt",
        "Estéreo, directo",
        "Stéréo, direct",
        "Stereo, diretto"
    },
    [TR_V_OFF] =
    {
        "Off",
        "Wyłączone",
        "Aus",
        "Apagado",
        "Désactivé",
        "Spento"
    },
    [TR_NOT_AVAILABLE] =
    {
        "N/A",
        "brak",
        "n. v.",
        "n/d",
        "n/d",
        "n/d"
    },
    [TR_A_NEXT] =
    {
        "Next preset",
        "Następny preset",
        "Nächstes Preset",
        "Preset siguiente",
        "Preset suivant",
        "Preset successivo"
    },
    [TR_A_PREVIOUS] =
    {
        "Previous preset",
        "Poprzedni preset",
        "Voriges Preset",
        "Preset anterior",
        "Preset précédent",
        "Preset precedente"
    },
    [TR_A_TUNER] =
    {
        "Tuner",
        "Tuner",
        "Tuner",
        "Afinador",
        "Accordeur",
        "Accordatore"
    },
    [TR_A_LOOPER_TAP] =
    {
        "Looper rec / play",
        "Looper nagraj",
        "Looper Aufnahme",
        "Looper grabar",
        "Looper enregistrer",
        "Looper registra"
    },
    [TR_A_LOOPER_STOP] =
    {
        "Looper stop all",
        "Looper stop",
        "Looper Stopp",
        "Looper parar",
        "Looper arrêt",
        "Looper stop"
    },
    [TR_A_LOOPER_CLEAR] =
    {
        "Looper clear",
        "Looper wyczyść",
        "Looper löschen",
        "Looper borrar",
        "Looper effacer",
        "Looper cancella"
    },
    [TR_A_NONE] =
    {
        "No action",
        "Nic",
        "Keine Funktion",
        "Nada",
        "Rien",
        "Nessuna azione"
    },
    [TR_E_ON_OFF] =
    {
        "%s on/off",
        "%s wł./wył.",
        "%s ein/aus",
        "%s on/off",
        "%s on/off",
        "%s on/off"
    },
    [TR_E_MODULATION] =
    {
        "Modulation",
        "Modulacja",
        "Modulation",
        "Modulación",
        "Modulation",
        "Modulazione"
    },
    [TR_E_COMPRESSOR] =
    {
        "Compressor",
        "Kompresor",
        "Kompressor",
        "Compresor",
        "Compresseur",
        "Compressore"
    },
    [TR_E_FILTER] =
    {
        "Filter / Wah",
        "Filtr / Wah",
        "Filter / Wah",
        "Filtro / Wah",
        "Filtre / Wah",
        "Filtro / Wah"
    },
    [TR_E_GATE] =
    {
        "Gate",
        "Bramka",
        "Gate",
        "Puerta",
        "Gate",
        "Gate"
    },
    [TR_E_ACOUSTIC] =
    {
        "Acoustic Sim",
        "Akustyk",
        "Akustik-Sim",
        "Acústica",
        "Acoustique",
        "Acustica"
    },
    [TR_E_AMP] =
    {
        "Amp",
        "Wzmacniacz",
        "Amp",
        "Ampli",
        "Ampli",
        "Ampli"
    },
    [TR_E_CAB] =
    {
        "Cab",
        "Kolumna",
        "Box",
        "Pantalla",
        "Baffle",
        "Cassa"
    },
    [TR_TAB_COMMANDS] =
    {
        "COMMANDS",
        "POLECENIA",
        "BEFEHLE",
        "ÓRDENES",
        "COMMANDES",
        "COMANDI"
    },
    [TR_LEFT_PRESS] =
    {
        "LEFT: press",
        "LEWY: wciśnij",
        "LINKS: drücken",
        "IZQ.: pulsar",
        "GAUCHE : appui",
        "SIN.: premi"
    },
    [TR_LEFT_HOLD] =
    {
        "LEFT: hold",
        "LEWY: trzymaj",
        "LINKS: halten",
        "IZQ.: mantener",
        "GAUCHE : maintien",
        "SIN.: tieni"
    },
    [TR_RIGHT_PRESS] =
    {
        "RIGHT: press",
        "PRAWY: wciśnij",
        "RECHTS: drücken",
        "DER.: pulsar",
        "DROITE : appui",
        "DES.: premi"
    },
    [TR_RIGHT_HOLD] =
    {
        "RIGHT: hold",
        "PRAWY: trzymaj",
        "RECHTS: halten",
        "DER.: mantener",
        "DROITE : maintien",
        "DES.: tieni"
    },
    [TR_FIND_BUTTON] =
    {
        "Press a button to find it in the list",
        "Naciśnij przycisk, aby go znaleźć",
        "Taste drücken, um sie zu finden",
        "Pulsa un botón para encontrarlo",
        "Appuyez sur un bouton pour le trouver",
        "Premi un pulsante per trovarlo"
    },
    [TR_CHOCOLATE] =
    {
        "CHOCOLATE (program change 1-16)",
        "CHOCOLATE (program change 1-16)",
        "CHOCOLATE (Program Change 1-16)",
        "CHOCOLATE (program change 1-16)",
        "CHOCOLATE (program change 1-16)",
        "CHOCOLATE (program change 1-16)"
    },
    [TR_DEFAULTS] =
    {
        "Defaults (hold)",
        "Domyślne (przytrzymaj)",
        "Standard (halten)",
        "Por defecto (mantén)",
        "Par défaut (maintenir)",
        "Predefiniti (tieni)"
    },
    [TR_SWAP] =
    {
        "Swap left / right: %s",
        "Zamień L / P: %s",
        "Links / rechts: %s",
        "Cambiar izq. / der.: %s",
        "Inverser G / D : %s",
        "Scambia sin. / des.: %s"
    },
    [TR_HOLD_TIME] =
    {
        "Hold: %u s",
        "Trzymaj: %u s",
        "Halten: %u s",
        "Mantener: %u s",
        "Maintien : %u s",
        "Tieni: %u s"
    },
    [TR_LOOP] =
    {
        "LOOP %u",
        "PĘTLA %u",
        "LOOP %u",
        "LOOP %u",
        "LOOP %u",
        "LOOP %u"
    },
    [TR_LEVEL] =
    {
        "Level",
        "Poziom",
        "Pegel",
        "Nivel",
        "Niveau",
        "Livello"
    },
    [TR_HOLD_CLEAR] =
    {
        "Hold to\nclear",
        "Trzymaj:\nwyczyść",
        "Halten:\nlöschen",
        "Mantén:\nborrar",
        "Maintenir :\neffacer",
        "Tieni:\ncancella"
    },
    [TR_STOP_ALL] =
    {
        "STOP ALL",
        "STOP",
        "ALLE STOPP",
        "PARAR TODO",
        "TOUT ARRÊTER",
        "FERMA TUTTO"
    },
    [TR_L_EMPTY] =
    {
        "EMPTY",
        "PUSTA",
        "LEER",
        "VACÍO",
        "VIDE",
        "VUOTO"
    },
    [TR_L_RECORDING] =
    {
        "RECORDING",
        "NAGRYWA",
        "AUFNAHME",
        "GRABANDO",
        "ENREGISTRE",
        "REGISTRA"
    },
    [TR_L_PLAYING] =
    {
        "PLAYING",
        "GRA",
        "SPIELT",
        "SUENA",
        "JOUE",
        "SUONA"
    },
    [TR_L_MUTED] =
    {
        "MUTED",
        "WYCISZONA",
        "STUMM",
        "EN SILENCIO",
        "MUET",
        "MUTO"
    },
    [TR_L_RECORD] =
    {
        "RECORD",
        "NAGRAJ",
        "AUFNAHME",
        "GRABAR",
        "ENREGISTRER",
        "REGISTRA"
    },
    [TR_L_PLAY] =
    {
        "PLAY",
        "GRAJ",
        "SPIELEN",
        "TOCAR",
        "JOUER",
        "SUONA"
    },
    [TR_L_MUTE] =
    {
        "MUTE",
        "WYCISZ",
        "STUMM",
        "SILENCIAR",
        "COUPER",
        "SILENZIA"
    },
    [TR_L_UNMUTE] =
    {
        "UNMUTE",
        "WŁĄCZ",
        "LAUT",
        "ACTIVAR",
        "REMETTRE",
        "RIATTIVA"
    },
    [TR_MEMORY] =
    {
        "Memory used: %u%%",
        "Zajęta pamięć: %u%%",
        "Speicher belegt: %u%%",
        "Memoria usada: %u%%",
        "Mémoire utilisée : %u%%",
        "Memoria usata: %u%%"
    },
    [TR_LOADING_LOOPER] =
    {
        "Loading looper...",
        "Wczytuję looper...",
        "Looper wird geladen...",
        "Cargando looper...",
        "Chargement du looper...",
        "Carico il looper..."
    },
    [TR_NO_LOOPER] =
    {
        "This OpenRig version has no looper",
        "Ta wersja OpenRig nie ma loopera",
        "Diese OpenRig-Version hat keinen Looper",
        "Esta versión de OpenRig no tiene looper",
        "Cette version d’OpenRig n’a pas de looper",
        "Questa versione di OpenRig non ha il looper"
    },
    [TR_NO_PICTURE] =
    {
        "NO PICTURE",
        "BEZ GRAFIKI",
        "KEIN BILD",
        "SIN IMAGEN",
        "SANS IMAGE",
        "NESSUNA"
    },
    [TR_LOCKED] =
    {
        "Screen locked. Hold the padlock to unlock",
        "Ekran zablokowany. Przytrzymaj kłódkę, by odblokować",
        "Bildschirm gesperrt. Schloss halten zum Entsperren",
        "Pantalla bloqueada. Mantén el candado para abrir",
        "Écran verrouillé. Maintenez le cadenas pour ouvrir",
        "Schermo bloccato. Tieni premuto il lucchetto"
    },
    [TR_CLIP_IN] =
    {
        "CLIP IN",
        "CLIP IN",
        "CLIP IN",
        "CLIP IN",
        "CLIP IN",
        "CLIP IN"
    },
    [TR_CLIP_OUT] =
    {
        "CLIP OUT",
        "CLIP OUT",
        "CLIP OUT",
        "CLIP OUT",
        "CLIP OUT",
        "CLIP OUT"
    },
    [TR_CLIP_BOTH] =
    {
        "CLIP IN+OUT",
        "CLIP IN+OUT",
        "CLIP IN+OUT",
        "CLIP IN+OUT",
        "CLIP IN+OUT",
        "CLIP IN+OUT"
    },
    [TR_FLAT] =
    {
        "FLAT",
        "ZA NISKO",
        "ZU TIEF",
        "BAJO",
        "TROP BAS",
        "CALANTE"
    },
    [TR_SHARP] =
    {
        "SHARP",
        "ZA WYSOKO",
        "ZU HOCH",
        "ALTO",
        "TROP HAUT",
        "CRESCENTE"
    },
    [TR_TUNER_EXIT] =
    {
        "Press either footswitch or tap the screen to exit",
        "Naciśnij przycisk albo dotknij ekranu, aby wyjść",
        "Taste drücken oder Bildschirm antippen zum Beenden",
        "Pulsa un botón o toca la pantalla para salir",
        "Appuyez sur un bouton ou touchez l’écran pour sortir",
        "Premi un pulsante o tocca lo schermo per uscire"
    },
    [TR_PLAY_STRING] =
    {
        "Play a string",
        "Zagraj strunę",
        "Saite anschlagen",
        "Toca una cuerda",
        "Jouez une corde",
        "Suona una corda"
    },
    [TR_CENTS] =
    {
        "%+d cents",
        "%+d centów",
        "%+d Cent",
        "%+d cents",
        "%+d cents",
        "%+d cent"
    },
    [TR_MASTER_VOLUME] =
    {
        "Master volume",
        "Głośność główna",
        "Gesamtpegel",
        "Volumen general",
        "Volume général",
        "Volume generale"
    },
    [TR_BPM] =
    {
        "Tempo (BPM)",
        "Tempo (BPM)",
        "Tempo (BPM)",
        "Tempo (BPM)",
        "Tempo (BPM)",
        "Tempo (BPM)"
    },
    [TR_CAB_SIM] =
    {
        "Cabinet",
        "Kolumna",
        "Box",
        "Pantalla",
        "Baffle",
        "Cassa"
    },
    [TR_DIRECT_MONITOR] =
    {
        "Direct monitoring",
        "Odsłuch bezpośredni",
        "Direktes Mithören",
        "Monitorización directa",
        "Écoute directe",
        "Monitoraggio diretto"
    },
    [TR_TEMPO_SOURCE] =
    {
        "Tempo",
        "Tempo",
        "Tempo",
        "Tempo",
        "Tempo",
        "Tempo"
    },
    [TR_GLOBAL] =
    {
        "SHARED",
        "WSPÓLNE",
        "GEMEINSAM",
        "GLOBAL",
        "COMMUN",
        "COMUNE"
    },
    [TR_WIFI] =
    {
        "Wi-Fi",
        "Wi-Fi",
        "WLAN",
        "Wi-Fi",
        "Wi-Fi",
        "Wi-Fi"
    },
};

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
