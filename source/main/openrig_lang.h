/*
 The texts of the OpenRig UI.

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

#ifndef _OPENRIG_LANG_H
#define _OPENRIG_LANG_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Stored in flash: only append
enum OpenRigLanguage
{
    OPENRIG_LANG_EN,
    OPENRIG_LANG_PL,
    OPENRIG_LANG_DE,
    OPENRIG_LANG_ES,
    OPENRIG_LANG_FR,
    OPENRIG_LANG_IT,
    OPENRIG_LANG_COUNT
};

enum OpenRigText
{
    TR_NAV_STAGE,
    TR_NAV_PRESETS,
    TR_NAV_BLOCKS,
    TR_NAV_TONE,
    TR_NAV_LOOPER,
    TR_NAV_PEDAL,
    TR_WAITING,
    TR_CONNECTING,
    TR_INCOMPATIBLE,
    TR_NO_REPLY,
    TR_UNNAMED,
    TR_HOLD_PICTURE,
    TR_BYPASS_BADGE,
    TR_LOADING_PRESETS,
    TR_NO_PRESETS,
    TR_LOADING_BLOCKS,
    TR_BLOCK_HINT,
    TR_ON,
    TR_OFF,
    TR_BACK,
    TR_MORE,
    TR_TUNER,
    TR_BUTTONS,
    TR_LANGUAGE,
    TR_INPUT_TRIM,
    TR_PHONES_BOOST,
    TR_LIMITER_CEILING,
    TR_T_BYPASS,
    TR_BYPASSED,
    TR_ACTIVE,
    TR_VOLUME_SOURCE,
    TR_KNOB,
    TR_PRESET,
    TR_TRAILS,
    TR_TUNER_MUTE,
    TR_KILL_DRY,
    TR_LIMITER,
    TR_C_FOOTSWITCH,
    TR_C_PRESET_A,
    TR_C_PRESET_B,
    TR_C_HOLD,
    TR_C_PHONES,
    TR_C_USB,
    TR_C_COLOUR,
    TR_V_CYCLE,
    TR_V_STEREO_AMP,
    TR_V_AMP_DRY,
    TR_V_STEREO_DRY,
    TR_V_OFF,
    TR_NOT_AVAILABLE,
    TR_A_NEXT,
    TR_A_PREVIOUS,
    TR_A_TUNER,
    TR_A_LOOPER_TAP,
    TR_A_LOOPER_STOP,
    TR_A_LOOPER_CLEAR,
    TR_A_NONE,
    TR_E_ON_OFF,
    TR_E_MODULATION,
    TR_E_COMPRESSOR,
    TR_E_FILTER,
    TR_E_GATE,
    TR_E_ACOUSTIC,
    TR_E_AMP,
    TR_E_CAB,
    TR_TAB_COMMANDS,
    TR_LEFT_PRESS,
    TR_LEFT_HOLD,
    TR_RIGHT_PRESS,
    TR_RIGHT_HOLD,
    TR_FIND_BUTTON,
    TR_CHOCOLATE,
    TR_DEFAULTS,
    TR_SWAP,
    TR_HOLD_TIME,
    TR_LOOP,
    TR_LEVEL,
    TR_HOLD_CLEAR,
    TR_STOP_ALL,
    TR_L_EMPTY,
    TR_L_RECORDING,
    TR_L_PLAYING,
    TR_L_MUTED,
    TR_L_RECORD,
    TR_L_PLAY,
    TR_L_MUTE,
    TR_L_UNMUTE,
    TR_MEMORY,
    TR_LOADING_LOOPER,
    TR_NO_LOOPER,
    TR_NO_PICTURE,
    TR_LOCKED,
    TR_CLIP_IN,
    TR_CLIP_OUT,
    TR_CLIP_BOTH,
    TR_FLAT,
    TR_SHARP,
    TR_TUNER_EXIT,
    TR_PLAY_STRING,
    TR_CENTS,
    TR_MASTER_VOLUME,
    TR_BPM,
    TR_CAB_SIM,
    TR_DIRECT_MONITOR,
    TR_TEMPO_SOURCE,
    TR_GLOBAL,
    TR_WIFI,
    TR_COUNT
};

// In the language of the settings
const char* openrig_tr(uint8_t text);
// "English", "Polski"...
const char* openrig_lang_name(uint8_t language);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif
